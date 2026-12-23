# Only the Chromium instance in a disposable test profile on its own desktop.
$ErrorActionPreference='Stop'
[Console]::OutputEncoding=[Text.UTF8Encoding]::new($false)
if($env:SHILING_TEST_DESKTOP -notmatch '^Shiling_Test_[0-9a-f]{32}$'){throw 'Not an isolated test'}
Add-Type -AssemblyName UIAutomationTypes
Add-Type -AssemblyName UIAutomationClient
$root=[Windows.Automation.AutomationElement]::RootElement
$children=[Windows.Automation.TreeScope]::Children
$tree=[Windows.Automation.TreeScope]::Subtree
$condition=[Windows.Automation.Condition]::TrueCondition
$profile=$env:SHILING_TEST_PROFILE
$base=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\tmp')).Path
if(!$profile.StartsWith($base+'\web-') -or ![IO.File]::Exists((Join-Path $profile "shiling-qa"))){throw 'Unexpected profile'}
$ids=@(Get-CimInstance -ClassName Win32_Process -Filter "Name='chrome.exe' OR Name='chrome-for-testing.exe' OR Name='chromium.exe'" |
    Where-Object {$_.CommandLine -and $_.CommandLine.Contains($profile) -and !$_.CommandLine.Contains('--type=')} |
    ForEach-Object {$_.ProcessId})
if(!$ids.Count){throw 'No isolated test browser'}
foreach($window in $root.FindAll($children,$condition)){
    if($window.Current.ProcessId -notin $ids){continue}
    foreach($item in $window.FindAll($tree,$condition)){
        if($item.Current.ControlType -ne [Windows.Automation.ControlType]::Window -or $item.Current.Name -notmatch '时令 · 输入框动效.*请求获得更多权限'){continue}
        $choices=$item.FindAll($tree,$condition)
        $buttons=@($choices|Where-Object {$_.Current.ControlType -eq [Windows.Automation.ControlType]::Button -and $_.Current.Name -eq '允许' -and $_.Current.IsEnabled})
        $permission=@($choices|Where-Object {$_.Current.ControlType -eq [Windows.Automation.ControlType]::Text -and $_.Current.Name -eq '与协作的本机应用通信'})
        if($buttons.Count -ne 1 -or $permission.Count -ne 1 -or $buttons[0].Current.ProcessId -notin $ids){throw 'Unexpected permission prompt'}
        $buttons[0].GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern).Invoke()
        exit 0
    }
}
throw 'The test profile did not present the optional native messaging permission prompt.'
