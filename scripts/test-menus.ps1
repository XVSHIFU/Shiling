$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -LiteralPath $PSScriptRoot)
. .\scripts\toolchain.ps1
$fx = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319"
$refs=@("/r:$fx\WPF\WindowsBase.dll","/r:$fx\WPF\PresentationCore.dll","/r:$fx\WPF\PresentationFramework.dll","/r:System.Xaml.dll","/r:$fx\WPF\UIAutomationTypes.dll")
& "$fx\csc.exe" @refs /nologo /codepage:65001 /target:winexe /platform:x64 /out:tmp\ComposerFixture.exe tests\ComposerFixture.cs
if($LASTEXITCODE -ne 0){throw 'Could not build the synthetic composer.'}
& cl.exe @flags /Ibuild\catalog tests\menu-lab.cpp desktop\locator.cpp /Fe:tmp\menu-lab.exe user32.lib gdi32.lib ole32.lib oleaut32.lib uiautomationcore.lib
if($LASTEXITCODE -ne 0){throw 'Could not build menu test.'}
& .\tmp\menu-lab.exe (Resolve-Path -LiteralPath 'tmp\ComposerFixture.exe').Path
if($LASTEXITCODE -ne 0){throw 'Menu tests failed.'}
