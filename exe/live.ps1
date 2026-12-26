# live.ps1 PROGRAM [SECONDS]: runs the full-screen program for real, photographs the screen, and closes it with Esc
param($exe,$sec=12)
Add-Type -AssemblyName System.Drawing,System.Windows.Forms
Add-Type 'using System;using System.Runtime.InteropServices;public class U{[DllImport("user32.dll")]public static extern bool SetProcessDPIAware();[DllImport("user32.dll")]public static extern bool PostMessage(IntPtr w,uint m,IntPtr a,IntPtr b);}'
[void][U]::SetProcessDPIAware()
$p=Start-Process $exe -PassThru;$b=$null
foreach($at in 6,$sec){while(((Get-Date)-$p.StartTime).TotalSeconds -lt $at){Start-Sleep -m 50};$p.Refresh()
 "{0} s: running {1}, window '{2}', memory {3:n0} MB, processor {4:n1} s" -f $at,(!$p.HasExited),$p.MainWindowTitle,($p.WorkingSet64/1MB),$p.CPU
 $r=[Windows.Forms.Screen]::PrimaryScreen.Bounds;$i=New-Object Drawing.Bitmap $r.Width,$r.Height;$g=[Drawing.Graphics]::FromImage($i);$g.CopyFromScreen(0,0,0,0,$i.Size);$i.Save("$PSScriptRoot\ref\live_$at.png")}
if(!$p.HasExited){[void][U]::PostMessage($p.MainWindowHandle,0x100,[IntPtr]27,[IntPtr]0);if($p.WaitForExit(3000)){"closed by Esc, code $($p.ExitCode)"}else{"Esc did not close it";$p.Kill()}}else{"it had ended, code $($p.ExitCode)"}
