param([string]$OutputPath)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes
Add-Type -AssemblyName System.Windows.Forms
Add-Type @'
using System;
using System.Runtime.InteropServices;
public class SerialWindowEnum {
    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr l);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool BringWindowToTop(IntPtr h);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h,int command);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint attach,uint attachTo,bool attachState);
    [DllImport("kernel32.dll")] public static extern uint GetCurrentThreadId();
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, System.Text.StringBuilder s, int n);
}
'@
$process = Get-Process flycast -ErrorAction Stop | Where-Object { $_.Path -like '*flycast-sandbox*flycast.exe' } | Select-Object -First 1
if(-not $process) { throw 'No Flycast instance from this project sandbox is running' }
$found = New-Object 'System.Collections.Generic.List[object]'
$callback = [SerialWindowEnum+EnumProc]{ param($h,$l)
    [uint32]$ownerPid=0
    [SerialWindowEnum]::GetWindowThreadProcessId($h,[ref]$ownerPid) | Out-Null
    if($ownerPid -eq $process.Id -and [SerialWindowEnum]::IsWindowVisible($h)) {
        $title = New-Object System.Text.StringBuilder 256
        [SerialWindowEnum]::GetWindowText($h,$title,$title.Capacity) | Out-Null
        if($title.ToString() -eq 'Flycast Serial Output') { $found.Add($h) }
    }
    return $true
}
[SerialWindowEnum]::EnumWindows($callback,[IntPtr]::Zero) | Out-Null
if($found.Count -eq 0) { throw 'Flycast Serial Output window not found' }
$root = [System.Windows.Automation.AutomationElement]::FromHandle($found[0])
$serialWindow=$found[0]
$foreground=[SerialWindowEnum]::GetForegroundWindow()
[uint32]$foregroundPid=0
$foregroundThread=[SerialWindowEnum]::GetWindowThreadProcessId($foreground,[ref]$foregroundPid)
$currentThread=[SerialWindowEnum]::GetCurrentThreadId()
$attached=$false
if($foregroundThread -and $foregroundThread -ne $currentThread) { $attached=[SerialWindowEnum]::AttachThreadInput($currentThread,$foregroundThread,$true) }
[SerialWindowEnum]::ShowWindow($serialWindow,9) | Out-Null
[SerialWindowEnum]::BringWindowToTop($serialWindow) | Out-Null
[SerialWindowEnum]::SetForegroundWindow($serialWindow) | Out-Null
Start-Sleep -Milliseconds 250
if($attached) { [SerialWindowEnum]::AttachThreadInput($currentThread,$foregroundThread,$false) | Out-Null }
$foregroundConfirmed=([SerialWindowEnum]::GetForegroundWindow() -eq $serialWindow)
$all = $root.FindAll([System.Windows.Automation.TreeScope]::Descendants,[System.Windows.Automation.Condition]::TrueCondition)
$lines = New-Object 'System.Collections.Generic.List[string]'
$textArea=$null
for($i=0;$i -lt $all.Count;$i++) {
    $element=$all.Item($i)
    $name=$element.Current.Name
    if($name -eq 'Text Area') { $textArea=$element }
    if($name) { $lines.Add("[Name] $name") }
    $pattern=$null
    if($element.TryGetCurrentPattern([System.Windows.Automation.TextPattern]::Pattern,[ref]$pattern)) {
        $text=$pattern.DocumentRange.GetText(-1)
        if($text) { $lines.Add($text) }
    }
    $value=$null
    if($element.TryGetCurrentPattern([System.Windows.Automation.ValuePattern]::Pattern,[ref]$value)) {
        if($value.Current.Value) { $lines.Add("[Value] $($value.Current.Value)") }
    }
}
if($textArea -and $foregroundConfirmed) {
    try {
        $textArea.SetFocus()
        Start-Sleep -Milliseconds 150
        [System.Windows.Forms.SendKeys]::SendWait('^a')
        [System.Windows.Forms.SendKeys]::SendWait('^c')
        Start-Sleep -Milliseconds 150
        $clipboard=[System.Windows.Forms.Clipboard]::GetText()
        if($clipboard) { $lines.Add("[Clipboard]`r`n$clipboard") }
    } catch { $lines.Add("[Clipboard error] $($_.Exception.Message)") }
} elseif(-not $foregroundConfirmed) { $lines.Add('[Clipboard skipped] serial window did not become foreground') }
$output=($lines -join "`r`n")
if($OutputPath) { [IO.File]::WriteAllText([IO.Path]::GetFullPath($OutputPath),$output) }
if($output) { $output } else { 'UI Automation exposed no serial text.' }
