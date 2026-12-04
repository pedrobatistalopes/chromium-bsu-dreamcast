param([string]$ScreenshotPath,[switch]$Serial)
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$exe = Join-Path $root 'build\flycast-sandbox\flycast.exe'
$process = Get-Process flycast -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe } | Select-Object -First 1
if (-not $process) { throw 'No running Flycast from this project sandbox' }
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public class CaptureOwnWindow {
 [StructLayout(LayoutKind.Sequential)] public struct Rect {public int Left,Top,Right,Bottom;}
 public delegate bool EnumProc(IntPtr h,IntPtr l);
 [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb,IntPtr l);
 [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h,out uint pid);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h,System.Text.StringBuilder s,int n);
 [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
 [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
 [DllImport("user32.dll")] public static extern bool BringWindowToTop(IntPtr h);
 [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h,int command);
 [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint attach,uint attachTo,bool attachState);
 [DllImport("kernel32.dll")] public static extern uint GetCurrentThreadId();
 [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h,IntPtr dc,uint flags);
}
'@
$windows = New-Object 'System.Collections.Generic.List[object]'
$enum = [CaptureOwnWindow+EnumProc]{param($h,$l) [uint32]$owner=0;[CaptureOwnWindow]::GetWindowThreadProcessId($h,[ref]$owner)|Out-Null;if($owner -eq $process.Id -and [CaptureOwnWindow]::IsWindowVisible($h)){$title=New-Object System.Text.StringBuilder 256;[CaptureOwnWindow]::GetWindowText($h,$title,$title.Capacity)|Out-Null;$windows.Add([pscustomobject]@{Handle=$h;Title=$title.ToString()})};return $true}
[CaptureOwnWindow]::EnumWindows($enum,[IntPtr]::Zero)|Out-Null
$gameWindow=$windows|Where-Object {if($Serial){$_.Title -eq 'Flycast Serial Output'}else{$_.Title -like 'Flycast - *'}}|Select-Object -First 1
$h=if($gameWindow){$gameWindow.Handle}else{$process.MainWindowHandle}
if ($h -eq [IntPtr]::Zero) {throw 'Flycast has no visible main window'}
$r = New-Object CaptureOwnWindow+Rect
[CaptureOwnWindow]::GetWindowRect($h,[ref]$r) | Out-Null
$foreground=[CaptureOwnWindow]::GetForegroundWindow()
[uint32]$foregroundPid=0
$foregroundThread=[CaptureOwnWindow]::GetWindowThreadProcessId($foreground,[ref]$foregroundPid)
$currentThread=[CaptureOwnWindow]::GetCurrentThreadId()
$attached=$false
if($foregroundThread -and $foregroundThread -ne $currentThread) {$attached=[CaptureOwnWindow]::AttachThreadInput($currentThread,$foregroundThread,$true)}
[CaptureOwnWindow]::ShowWindow($h,9) | Out-Null
[CaptureOwnWindow]::BringWindowToTop($h) | Out-Null
[CaptureOwnWindow]::SetForegroundWindow($h) | Out-Null
Start-Sleep -Milliseconds 250
if($attached) {[CaptureOwnWindow]::AttachThreadInput($currentThread,$foregroundThread,$false) | Out-Null}
$bitmap = New-Object Drawing.Bitmap ($r.Right-$r.Left),($r.Bottom-$r.Top)
$graphics = [Drawing.Graphics]::FromImage($bitmap)
if ([CaptureOwnWindow]::GetForegroundWindow() -eq $h) {
 $graphics.CopyFromScreen($r.Left,$r.Top,0,0,$bitmap.Size)
 $method="CopyFromScreen foreground window"
} else {
 $method="PrintWindow fallback"
 $dc = $graphics.GetHdc()
 [CaptureOwnWindow]::PrintWindow($h,$dc,2) | Out-Null
 $graphics.ReleaseHdc($dc)
}
$path = if($ScreenshotPath){[IO.Path]::GetFullPath($ScreenshotPath)}else{Join-Path $root 'docs\etapa-2.3\flycast-first-window.png'}
$bitmap.Save($path,[Drawing.Imaging.ImageFormat]::Png)
$graphics.Dispose();$bitmap.Dispose()
@{pid=$process.Id;title=$(if($gameWindow){$gameWindow.Title}else{$process.MainWindowTitle});all_windows=@($windows|ForEach-Object {$_.Title});path=$process.Path;screenshot=$path;capture_method=$method} | ConvertTo-Json
