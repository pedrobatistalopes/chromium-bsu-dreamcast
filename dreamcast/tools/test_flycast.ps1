param([switch]$StopOnly,[switch]$GdbWait,[switch]$LeaveRunning,[switch]$CaptureSerial,[switch]$CaptureSerialText,[string]$GdiPath,[string]$ScreenshotPath,[int]$Seconds=15,[int]$CaptureCount=0,[int]$CaptureIntervalMs=1000)
$ErrorActionPreference = 'Stop'
$root=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$folder=Join-Path $root 'build\flycast-sandbox'
$exe=Join-Path $folder 'flycast.exe'
$gdi=if($GdiPath){[IO.Path]::GetFullPath($GdiPath)}else{Join-Path $root 'build\gdi\chromium-bsu.gdi'}
$screenshot=if($ScreenshotPath){[IO.Path]::GetFullPath($ScreenshotPath)}else{Join-Path $root 'docs\etapa-2.3\flycast-first-window.png'}
if($CaptureCount -gt 0) { New-Item -ItemType Directory -Force -Path (Split-Path $screenshot) | Out-Null }
# Close only the instance launched from this project, never another Flycast.
Get-Process flycast -ErrorAction SilentlyContinue | Where-Object {$_.Path -eq $exe} | ForEach-Object {
 $_.CloseMainWindow() | Out-Null
 if(-not $_.WaitForExit(3000)){Stop-Process -Id $_.Id}
}
if ($StopOnly) { return }
@"
[config]
Debug.SerialConsoleEnabled = yes
Debug.SerialPTY = no
Debug.GDBEnabled = $(if($GdbWait){'yes'}else{'no'})
Debug.GDBWaitForConnection = $(if($GdbWait){'yes'}else{'no'})
bios.UseReios = yes
pvr.rend = 0

[log]
LogToFile = yes

[window]
fullscreen = no
"@ | Set-Content -Encoding ASCII (Join-Path $folder 'emu.cfg')
$p=Start-Process -FilePath $exe -WorkingDirectory $folder -ArgumentList ('"'+$gdi+'"') -RedirectStandardOutput (Join-Path $folder 'guest-stdout.log') -RedirectStandardError (Join-Path $folder 'guest-stderr.log') -PassThru
if($CaptureCount -gt 0) {
 for($i=1;$i -le $CaptureCount;$i++) {
  Start-Sleep -Milliseconds $CaptureIntervalMs
  $base=[IO.Path]::Combine([IO.Path]::GetDirectoryName($screenshot),[IO.Path]::GetFileNameWithoutExtension($screenshot))
  & (Join-Path $PSScriptRoot 'inspect_flycast.ps1') -ScreenshotPath ("{0}-{1:D2}.png" -f $base,$i)
  if($CaptureSerial) { & (Join-Path $PSScriptRoot 'inspect_flycast.ps1') -Serial -ScreenshotPath ("{0}-serial-{1:D2}.png" -f $base,$i) }
  if($CaptureSerialText) {
   $serialLog=Join-Path (Join-Path $root 'docs\etapa-2.8') ("flycast-serial-{0:D2}.log" -f $i)
   New-Item -ItemType Directory -Force -Path (Split-Path $serialLog) | Out-Null
   try { & (Join-Path $PSScriptRoot 'read_flycast_serial.ps1') -OutputPath $serialLog }
   catch { [IO.File]::WriteAllText($serialLog,"Serial text capture failed: $($_.Exception.Message)") }
  }
 }
} else {
 Start-Sleep -Seconds $Seconds
}
$p.Refresh()
@{pid=$p.Id;exited=$p.HasExited;title=$p.MainWindowTitle;exe=$exe;gdi=$gdi} | ConvertTo-Json

if (-not $p.HasExited -and -not $LeaveRunning) {
 if($CaptureCount -eq 0) { & (Join-Path $PSScriptRoot 'inspect_flycast.ps1') -ScreenshotPath $screenshot }
 $p.CloseMainWindow() | Out-Null
 if(-not $p.WaitForExit(3000)){Stop-Process -Id $p.Id}
}
