# live_run.ps1 [PROGRAM] [SECONDS]: runs the full-screen program for real, photographs the screen into
# build/shots/live_*.png, and closes it with Esc. Leave mouse and keyboard alone meanwhile.
param($program = "$PSScriptRoot\..\build\drive.exe", $seconds = 12)
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type @'
using System;
using System.Runtime.InteropServices;
public class User32 {
   [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
   [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr window, uint message, IntPtr a, IntPtr b);
}
'@
$keyDown = 0x100
$escape = 27
$shots = New-Item -ItemType Directory -Force "$PSScriptRoot\..\build\shots"

function Save-Screen($path) {
   $area = [Windows.Forms.Screen]::PrimaryScreen.Bounds
   $image = New-Object Drawing.Bitmap $area.Width, $area.Height
   [Drawing.Graphics]::FromImage($image).CopyFromScreen(0, 0, 0, 0, $image.Size)
   $image.Save($path)
}

[void][User32]::SetProcessDPIAware()
$process = Start-Process (Resolve-Path $program) -PassThru
foreach ($at in 6, $seconds) {
   while (((Get-Date) - $process.StartTime).TotalSeconds -lt $at) { Start-Sleep -Milliseconds 50 }
   $process.Refresh()
   "{0} s: running {1}, memory {2:n0} MB" -f $at, (!$process.HasExited), ($process.WorkingSet64 / 1MB)
   Save-Screen "$shots\live_$at.png"
}
if ($process.HasExited) { "FAILED: it ended by itself, code $($process.ExitCode)"; exit 1 }
[void][User32]::PostMessage($process.MainWindowHandle, $keyDown, [IntPtr]$escape, [IntPtr]0)
if (!$process.WaitForExit(3000)) { "FAILED: Esc did not close it"; $process.Kill(); exit 1 }
"closed by Esc, code $($process.ExitCode)"
