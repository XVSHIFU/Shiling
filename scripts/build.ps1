# UTF-8. Run under PowerShell 7 from any directory.
[CmdletBinding()]param([switch]$Release,[switch]$SkipTests)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath (Split-Path -LiteralPath $PSScriptRoot)
if($Release -and $SkipTests){ throw 'A release must run its tests.' }
. .\scripts\toolchain.ps1
$env:npm_config_cache=Join-Path $env:TEMP 'cache'
$fx = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319"
$target=if($Release){'build\desktop\stage'}else{'build\desktop\preview'}
# PowerShell's current location can differ from the process working directory
# used by System.IO, especially when building a second checkout in one session.
$target=Join-Path $PWD.Path $target
$version=if($Release){'1.0.1'}else{'dev'}
foreach($dir in @('build\catalog',"$target\runtime","$target\网页扩展","$target\开源许可")){
    $null=New-Item -ItemType Directory -Path $dir -Force
}
function Confirm-ExitCode([string]$Stage){if($LASTEXITCODE -ne 0){throw "$Stage failed ($LASTEXITCODE)"}}
if(!(Test-Path -LiteralPath node_modules/binaryen/bin/wasm2js) -or !(Test-Path -LiteralPath node_modules/typescript/bin/tsc) -or !(Test-Path -LiteralPath node_modules/lunar-javascript)){
    npm.cmd ci --ignore-scripts --no-audit --no-fund
    Confirm-ExitCode 'Build tools'
}
node scripts/catalog.mjs
Confirm-ExitCode 'Calendar'
if(!(Test-Path -LiteralPath 'tmp/bridge/assets.asar') -and !(Test-Path -LiteralPath 'build/friend/frames.json')){
    $inputZip=@('dist/dsh-pet-win-x64.zip','tmp/companion-source/portable.zip')|Where-Object {Test-Path -LiteralPath $_}|Select-Object -First 1
    if(!$inputZip -or (Get-FileHash -LiteralPath $inputZip -Algorithm SHA256).Hash -ne '87E3087142127CC234C3A30CE107B6AD8D13B5492184F8DCE4808246E3E74DA2'){
        throw 'Place dsh-pet v0.4.14 dsh-pet-win-x64.zip in dist. See README for attribution and SHA-256.'
    }
    $null=New-Item -ItemType Directory -Path 'tmp/bridge' -Force
    $source=[IO.Compression.ZipFile]::OpenRead((Resolve-Path $inputZip).Path)
    try{
        [IO.Compression.ZipFileExtensions]::ExtractToFile($source.GetEntry('dsh-pet-0.4.14-win-x64/resources/app.asar'),(Join-Path $PWD 'tmp/bridge/assets.asar'),$true)
    }finally{$source.Dispose()}
}
node scripts/friend-art.mjs
Confirm-ExitCode 'Companion assets'
$refs=@('/nologo','/utf8output','/optimize+','/platform:x64','/codepage:65001','/win32manifest:desktop\desktop.manifest','/r:System.Drawing.dll','/r:System.Windows.Forms.dll')
foreach ($generator in @("Brand","Landscapes")) {
    & "$fx\csc.exe" @refs /target:exe "/out:tmp\$generator.exe" "scripts\$generator.cs"
    Confirm-ExitCode "Compile $generator"
    & ".\tmp\$generator.exe" build\catalog
    Confirm-ExitCode $generator
}
node scripts/origins.mjs
Confirm-ExitCode 'Illustration credits'
$rc=@('/nologo','/c65001')
if($Release){$rc+='/dSTABLE';$refs+='/define:STABLE'}
& rc.exe @rc /fo tmp\obj\program.res desktop\brand.rc
Confirm-ExitCode 'Program resources'
& rc.exe @rc /dLIBRARY /fo tmp\obj\scene.res desktop\brand.rc
Confirm-ExitCode 'Scene resources'
$manifest=@('/MANIFEST:EMBED','/MANIFESTINPUT:desktop\desktop.manifest','/MANIFESTUAC:NO')
& cl.exe @flags /Ibuild\catalog desktop\main.cpp desktop\companion.cpp desktop\painter.cpp desktop\locator.cpp core\scene.cpp "/Fe:$target\时令.exe" user32.lib shell32.lib gdi32.lib ole32.lib oleaut32.lib uiautomationcore.lib tmp\obj\program.res /link /SUBSYSTEM:WINDOWS @manifest
Confirm-ExitCode 'Desktop'
& cl.exe @flags /DPAINT_LIBRARY /LD /Ibuild\catalog desktop\painter.cpp core\scene.cpp "/Fe:$target\runtime\Scene.dll" user32.lib gdi32.lib tmp\obj\scene.res /link /IMPLIB:tmp\obj\Scene.lib
Confirm-ExitCode 'Preview DLL'
& "$fx\csc.exe" @refs /target:exe "/out:$target\runtime\GardenLink.exe" /r:System.Web.Extensions.dll /win32icon:build\catalog\Shiling.ico panel\State.cs link\*.cs
Confirm-ExitCode 'Garden link'
$refs+=@("/r:$fx\WPF\WindowsBase.dll","/r:$fx\WPF\PresentationCore.dll","/r:$fx\WPF\PresentationFramework.dll","/r:System.Xaml.dll","/r:System.Web.Extensions.dll","/resource:panel\Controls.xaml,controls","/resource:shared\themes.txt,themes","/resource:shared\apps.txt,hosts","/resource:build\catalog\calendar.txt,calendar","/resource:build\catalog\mark96.png,mark","/win32icon:build\catalog\Shiling.ico")
$refs+='/r:System.IO.Compression.dll'
foreach($i in 0..9){$refs+="/resource:build\catalog\view$i.jpg,view$i"}
$refs+=@('/r:System.Net.Http.dll','/r:System.Security.dll','/resource:build\catalog\companion.json,companion')
& "$fx\csc.exe" @refs /target:winexe "/out:$target\runtime\Panel.exe" panel\*.cs link\PlotLink.cs
Confirm-ExitCode 'Panel'
& clang++.exe --target=wasm32 -Oz -ffreestanding -nostdlib -fno-exceptions -fno-rtti -Ibuild/catalog core/scene.cpp core/companion_web.cpp '-Wl,--no-entry,--export=sh_scene,--export=sh_touch,--export=sh_data,--export=sh_reset,--export=sh_life,--export=sh_grab,--export=sh_pull,--export=sh_drop,--export=sh_step,--export=sh_pose,--allow-undefined,--strip-all' -o tmp/scene.wasm
Confirm-ExitCode 'Web motion'
node node_modules/binaryen/bin/wasm2js tmp/scene.wasm --all-features -O3 -o tmp/engine.mjs
Confirm-ExitCode 'Offline conversion'
node node_modules/typescript/bin/tsc -p web
Confirm-ExitCode 'Extension controller'
node scripts/extension.mjs "$target/网页扩展" $version
Confirm-ExitCode 'Extension'
Copy-Item -LiteralPath 'node_modules/lunar-javascript/LICENSE' -Destination "$target/开源许可/lunar-javascript.txt"
Copy-Item -LiteralPath 'node_modules/binaryen/LICENSE' -Destination "$target/开源许可/Binaryen.txt"
Copy-Item -LiteralPath 'node_modules/typescript/LICENSE.txt' -Destination "$target/开源许可/TypeScript.txt"
Copy-Item -LiteralPath 'docs/dsh-pet-LICENSE.txt' -Destination "$target/开源许可/dsh-pet.txt"
Copy-Item -LiteralPath 'LICENSE' -Destination "$target/开源许可/Shiling.txt"
Copy-Item -LiteralPath 'docs/伙伴素材许可.txt' -Destination "$target/开源许可/小鲸角色.txt"
$content=[IO.File]::ReadAllText((Join-Path $PWD.Path 'docs/使用说明.txt')) -replace "\r?\n",[Environment]::NewLine
[IO.File]::WriteAllText("$target/使用说明.txt",$content,[Text.UTF8Encoding]::new($true))
if(!$SkipTests){
    node tests/engine.cjs
    Confirm-ExitCode 'Wasm scene tests'
    node tests/engine.cjs tmp/scene.wasm "$target/网页扩展/shared.js"
    Confirm-ExitCode 'Web scene tests'
    Copy-Item -LiteralPath "$target/runtime/Scene.dll" -Destination tmp/Scene.dll
    & "$fx\csc.exe" /platform:x64 /nologo /utf8output /codepage:65001 /define:QA /r:System.Web.Extensions.dll /target:exe /out:tmp\GardenLinkQA.exe panel\State.cs link\*.cs
    Confirm-ExitCode 'Garden link test build'
    & "$fx\csc.exe" @refs /define:QA /target:exe /out:tmp\PanelQA.exe panel\*.cs link\PlotLink.cs tests\PanelChecks.cs tests\ModelChecks.cs
    Confirm-ExitCode 'Panel QA build'
    & .\tmp\PanelQA.exe --qa build\review
    Confirm-ExitCode 'Panel captures and presets'
    & "$fx\csc.exe" @refs /target:exe /out:tmp\samples.exe tests\Preview.cs
    Confirm-ExitCode 'Motion kit'
    & .\tmp\samples.exe build\review
    Confirm-ExitCode 'Gallery'
    & cl.exe @flags /Ibuild\catalog tests\draw.cpp desktop\painter.cpp core\scene.cpp /Fe:tmp\draw.exe user32.lib gdi32.lib ole32.lib
    Confirm-ExitCode 'Draw harness'
    & .\tmp\draw.exe
    Confirm-ExitCode 'Draw tests'
}
Write-Host "Built $version in $target"
