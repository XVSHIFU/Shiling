$ErrorActionPreference='Stop'
$vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$install = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$install){throw 'Visual Studio with Desktop Development with C++ is required.'}
$msvc=(Get-ChildItem -LiteralPath "$install\VC\Tools\MSVC" -Directory | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1).FullName
$winsdk=(Get-ItemProperty -LiteralPath 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots').KitsRoot10
$ver=(Get-ChildItem -LiteralPath "$winsdk\Include" -Directory | Where-Object {Test-Path -LiteralPath "$($_.FullName)\um\UIAutomation.h"} | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1).Name
$env:Path = "$msvc\bin\Hostx64\x64;$winsdk\bin\$ver\x64;$env:Path"
$env:INCLUDE = "$msvc\include;$winsdk\include\$ver\um;$winsdk\include\$ver\ucrt;$winsdk\include\$ver\shared;$winsdk\include\$ver\winrt"
$env:LIB = "$msvc\lib\x64;$winsdk\lib\$ver\um\x64;$winsdk\lib\$ver\ucrt\x64"
$null=New-Item -ItemType Directory -Path 'tmp\obj' -Force
$env:TMP = $env:TEMP = (Resolve-Path 'tmp').Path
$flags=@('/nologo','/utf-8','/std:c++17','/MT','/O2','/W3','/DNOMINMAX','/DUNICODE','/D_UNICODE','/D_WIN32_WINNT=0x0A00','/EHsc','/Fo:tmp\obj\')
