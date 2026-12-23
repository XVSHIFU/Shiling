[CmdletBinding()]param([switch]$Preview,[switch]$Staging)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -LiteralPath $PSScriptRoot)
$base=(Resolve-Path -LiteralPath $(if($Preview){'build\desktop\preview'}else{'build\desktop\stage'})).Path
$version=if($Preview){'0.0.0'}else{'1.0.0'}
$title=if($Preview){'时令-伙伴一体版-开发预览'}else{"Shiling-v$version-Windows-x64"}
if($Staging -and !$Preview){throw 'Only development previews may be staged.'}
$folder=if($Staging){Join-Path 'tmp' ('preview-'+[guid]::NewGuid().ToString('N').Substring(0,8))}else{'dist'}
$dest=Join-Path $folder $title
$demoName="Shiling-v$version-Demo.html"
$sumsName="Shiling-v$version-SHA256SUMS.txt"
if((Test-Path -LiteralPath $dest) -or (Test-Path -LiteralPath "$dest.zip") -or
    (!$Preview -and ((Test-Path -LiteralPath "$folder/$demoName") -or (Test-Path -LiteralPath "$folder/$sumsName")))){
    throw "A release with this name already exists. Existing files were kept."
}
$allowed=@(
    '时令.exe','使用说明.txt','开源许可/Shiling.txt','开源许可/小鲸角色.txt',
    'runtime/Panel.exe','runtime/Scene.dll','runtime/GardenLink.exe',
    '开源许可/lunar-javascript.txt','开源许可/Binaryen.txt','开源许可/TypeScript.txt','开源许可/dsh-pet.txt'
)
foreach($f in @('manifest.json','popup.css','popup.html','common.js','shared.js','paint.js','content.js','catalog.js','popup.js','worker.js')){
    $allowed+="网页扩展/$f"
}
foreach($f in 0..9){$allowed+="网页扩展/view$f.jpg"}
foreach($f in 16,32,48,128){$allowed+="网页扩展/mark$f.png"}
$allowed+='网页扩展/credits.txt'
$allowed+='网页扩展/native.html'
$allowed+='网页扩展/native.js'
$allowed+='网页扩展/buddy.js'
$sheet=Get-Content -LiteralPath 'build/friend/frames.json' -Raw -Encoding utf8 | ConvertFrom-Json
if($sheet.frames.Count -ne 115){throw 'Incomplete companion catalog'}
foreach($clip in $sheet.frames){
    if($clip.key -cnotmatch '^[a-z]+[0-9]*$'){throw 'Unexpected sprite name'}
    $allowed+="网页扩展/sprites/$($clip.key).png"
    if((Get-FileHash -LiteralPath "$base/网页扩展/sprites/$($clip.key).png" -Algorithm SHA256).Hash -ne $clip.sha){throw "Changed sprite $($clip.key)"}
}
$files=Get-ChildItem -LiteralPath $base -Recurse -File -Force
$all=$files|ForEach-Object {[IO.Path]::GetRelativePath($base,$_.FullName).Replace('\','/')}
$diff=Compare-Object -ReferenceObject $allowed -DifferenceObject $all
if($diff){$diff|Format-Table;throw "Invalid stage file list"}
foreach($file in $files){
    if($file.Attributes -band [IO.FileAttributes]::ReparsePoint){throw "Links are not package inputs"}
    if(!$file.Length){throw "Empty file $($file.Name)"}
    $versions=@($version,"$version.0")
    if($Preview){$versions+="$version-dev"}
    if($file.Extension -in '.exe','.dll' -and $file.VersionInfo.FileVersion -notin $versions){throw "Incorrect version for $file"}
    $bytes=[IO.File]::ReadAllBytes($file.FullName)
    $payload=[Text.Encoding]::UTF8.GetString($bytes)+" "+[Text.Encoding]::Unicode.GetString($bytes)+" "+[Text.Encoding]::Unicode.GetString($bytes,1,$bytes.Length-1)
    if((!$Preview -and $payload -match '开发预览|0\.0\.0-dev') -or $payload -match '\.impeccable\\|WindowLab|qa-panel' -or
        $payload.Contains((Get-Location).Path) -or $payload.Contains([Environment]::GetFolderPath('UserProfile'))){
        throw "Local-only marker in $file"
    }
}
$manifest=Get-Content -LiteralPath "$base\网页扩展\manifest.json" -Raw -Encoding utf8 | ConvertFrom-Json
if($manifest.version -ne $version -or ([bool]$manifest.version_name -ne [bool]$Preview) -or $manifest.permissions.Count -ne 2 -or $manifest.host_permissions){throw "Invalid website permissions or version"}
if(Compare-Object @('https://chatgpt.com/*','https://gemini.google.com/*','https://claude.ai/*','https://chat.deepseek.com/*') $manifest.optional_host_permissions){throw 'Unexpected optional hosts'}
if((Compare-Object @('scripting','storage') $manifest.permissions) -or (Compare-Object @('nativeMessaging') $manifest.optional_permissions)){throw 'Unexpected extension permission'}
if($manifest.web_accessible_resources.Count -ne 1 -or
   (Compare-Object @('sprites/*.png','native.html') $manifest.web_accessible_resources[0].resources) -or
   (Compare-Object $manifest.optional_host_permissions $manifest.web_accessible_resources[0].matches)){throw 'Unexpected public resources'}
if(!$Preview){
    node scripts/showcase.mjs "$base/网页扩展"
    if($LASTEXITCODE -ne 0){throw 'Could not build the offline demo.'}
    $html=Get-Content -LiteralPath 'artifacts/时令-窗沿小剧场.html' -Encoding utf8 -Raw
    if(!$html.Contains('id="licenses"') -or $html.Contains('[[source]]') -or $html.Contains((Get-Location).Path) -or
        $html.Contains([Environment]::GetFolderPath('UserProfile'))){throw 'Invalid offline demo'}
}
$null=New-Item -ItemType Directory -Path $dest
foreach($name in $allowed){
    $output=Join-Path $dest $name
    $null=New-Item -ItemType Directory -Path (Split-Path -Parent $output) -Force
    Copy-Item -LiteralPath (Join-Path $base $name) -Destination $output
}
$dir=(Resolve-Path -LiteralPath $dest).Path
[IO.Compression.ZipFile]::CreateFromDirectory($dir,"$dir.zip",[IO.Compression.CompressionLevel]::Optimal,$true,[Text.Encoding]::UTF8)
$verification=Join-Path (Resolve-Path 'tmp').Path ('extract-'+[guid]::NewGuid().ToString('N').Substring(0,8))
[IO.Compression.ZipFile]::ExtractToDirectory("$dir.zip",$verification,[Text.Encoding]::UTF8)
foreach($name in $allowed){
    $a=(Get-FileHash -LiteralPath (Join-Path $base $name) -Algorithm SHA256).Hash
    $b=(Get-FileHash -LiteralPath (Join-Path $verification "$title/$name") -Algorithm SHA256).Hash
    if($a -ne $b){throw "Archive mismatch for $name"}
}
Write-Host "Verified $($allowed.Length) files in $dir.zip and extracted copy $verification\$title"
if(!$Preview){
    $dist=Split-Path -Parent $dir
    Copy-Item -LiteralPath 'artifacts/时令-窗沿小剧场.html' -Destination (Join-Path $dist $demoName)
    $sums=foreach($item in @("$title.zip",$demoName)){
        $sum=(Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $dist $item)).Hash.ToLowerInvariant()
        "$sum  $item"
    }
    [IO.File]::WriteAllLines((Join-Path $dist $sumsName),[string[]]$sums,[Text.Encoding]::ASCII)
}
