param([string]$Bundle="build\desktop\preview")
$ErrorActionPreference="Stop"
Set-Location -LiteralPath (Split-Path -LiteralPath $PSScriptRoot)
. .\scripts\toolchain.ps1

& cl.exe @flags /Ibuild\catalog /Itests /FIlab-focus.h tests\lab.cpp /Fe:tmp\WindowLab.exe user32.lib gdi32.lib psapi.lib ole32.lib oleaut32.lib uiautomationcore.lib
if($LASTEXITCODE -ne 0){exit 1}
$dir=Join-Path $PWD.Path 'tmp' ('lab-'+[guid]::NewGuid().ToString("N").Substring(0,7))
$null=New-Item -ItemType Directory -Path $dir
Copy-Item -LiteralPath (Join-Path $Bundle 'runtime') -Destination $dir -Recurse
$manifest=[ordered]@{name='org.shiling.window_garden';description='时令 · 共享窗沿牧场';type='stdio';path=(Join-Path $dir 'runtime\GardenLink.exe');allowed_origins=@('chrome-extension://abcdefghijklmnopabcdefghijklmnop/')}
[IO.File]::WriteAllText((Join-Path $dir '牧场连接.json'),($manifest | ConvertTo-Json -Compress),[Text.UTF8Encoding]::new($false))
$assetPath=Join-Path $dir '网页扩展/sprites'
$null=New-Item -ItemType Directory -Path $assetPath -Force
foreach($name in @('idle','wave','walk','sleep','doze','wake','carry','happy','say','cat','note','look','stretch','fish','giggle','cheer','think')){
    Copy-Item -LiteralPath (Join-Path $Bundle "网页扩展/sprites/$name.png") -Destination $assetPath
}
Write-Host "WindowLab $dir"
& cl.exe @flags /Itests /FIlab-focus.h /Ibuild\catalog desktop\main.cpp desktop\companion.cpp desktop\painter.cpp desktop\locator.cpp core\scene.cpp "/Fe:$dir\时令.exe" user32.lib shell32.lib gdi32.lib ole32.lib oleaut32.lib uiautomationcore.lib tmp\obj\program.res /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTINPUT:desktop\desktop.manifest /MANIFESTUAC:NO
if($LASTEXITCODE -ne 0){exit 2}
& .\tmp\WindowLab.exe launch (Resolve-Path $dir).Path
$result=$LASTEXITCODE
$report=Join-Path $dir 'lab.log'
if(Test-Path -LiteralPath $report){Get-Content -LiteralPath $report}
elseif($result -eq 0){throw 'WindowLab returned without a report'}
if($result -ne 0){throw "WindowLab failed ($result)"}
