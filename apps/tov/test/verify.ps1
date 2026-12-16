                                                                                  
                                                                                 
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class W {
  [DllImport("user32.dll", CharSet=CharSet.Auto)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern int GetWindowLong(IntPtr h, int i);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  public struct RECT { public int Left, Top, Right, Bottom; }
}
"@

function Shot($name) {
  $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
  $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size)
  $p = Join-Path 'E:\FLINT-lab\tmp' $name
  $bmp.Save($p, [System.Drawing.Imaging.ImageFormat]::Png)
  $g.Dispose(); $bmp.Dispose()
  return $p
}

function Tap($vk) {
  [W]::keybd_event([byte]$vk, 0, 0, [UIntPtr]::Zero)
  Start-Sleep -Milliseconds 90
  [W]::keybd_event([byte]$vk, 0, 2, [UIntPtr]::Zero)
  Start-Sleep -Milliseconds 160
}

function Rect($h) {
  $r = New-Object W+RECT
  [void][W]::GetWindowRect($h, [ref]$r)
  return ('{0}x{1} @ {2},{3}' -f ($r.Right-$r.Left), ($r.Bottom-$r.Top), $r.Left, $r.Top)
}
function ClientRc($h) {
  $r = New-Object W+RECT
  [void][W]::GetClientRect($h, [ref]$r)
  return ('{0}x{1}' -f ($r.Right-$r.Left), ($r.Bottom-$r.Top))
}

$exe = 'E:\FLINT-lab\apps\tov\main.exe'
if (-not (Test-Path $exe)) { 'FAIL: exe missing'; exit 9 }
$p = Start-Process -FilePath $exe -WorkingDirectory 'E:\FLINT-lab\apps\tov' -PassThru
Start-Sleep -Milliseconds 1500

$h = [W]::FindWindow('TOV_MAIN', [NullString]::Value)
if ($h -eq [IntPtr]::Zero) { 'FAIL: window not found'; $p.Kill(); exit 8 }

$style  = [W]::GetWindowLong($h, -16)
$exst   = [W]::GetWindowLong($h, -20)
$vis    = [W]::IsWindowVisible($h)
"window      = 0x{0:X}" -f $h.ToInt64()
"visible     = $vis"
"style       = 0x{0:X8}  WS_OVERLAPPEDWINDOW match = {1}" -f $style, ((($style -band 0x00CF0000) -eq 0x00CF0000))
"exstyle     = 0x{0:X8}  layered = {1}" -f $exst, (($exst -band 0x00080000) -ne 0)
"rect        = $(Rect $h)"
"client      = $(ClientRc $h)"
"alive       = $(-not $p.HasExited)"
$s1 = Shot 'tov-01-plain.png'
"shot1       = $s1"

                                          
[void][W]::SetForegroundWindow($h); Start-Sleep -Milliseconds 250
[void][W]::PostMessage($h, 0x0112, [IntPtr]0xF030, [IntPtr]::Zero)                
Start-Sleep -Milliseconds 800
"maximized   = rect $(Rect $h) / client $(ClientRc $h) / iconic $([W]::IsIconic($h))"
$s2 = Shot 'tov-02-max.png'
"shot2       = $s2"
[void][W]::PostMessage($h, 0x0112, [IntPtr]0xF120, [IntPtr]::Zero)               
Start-Sleep -Milliseconds 700
"restored    = rect $(Rect $h)"
[void][W]::PostMessage($h, 0x0112, [IntPtr]0xF020, [IntPtr]::Zero)                
Start-Sleep -Milliseconds 600
"minimized   = iconic $([W]::IsIconic($h))"
[void][W]::PostMessage($h, 0x0112, [IntPtr]0xF120, [IntPtr]::Zero)               
Start-Sleep -Milliseconds 600
"restored2   = iconic $([W]::IsIconic($h))"

                                                                            
Tap 0x70
$ex1 = [W]::GetWindowLong($h, -20)
"F1 x1       = exstyle 0x{0:X8} layered = {1}" -f $ex1, (($ex1 -band 0x00080000) -ne 0)
$s3 = Shot 'tov-03-mode-plain.png'
"shot3       = $s3"
Tap 0x70
$ex2 = [W]::GetWindowLong($h, -20)
"F1 x2       = exstyle 0x{0:X8} layered = {1}" -f $ex2, (($ex2 -band 0x00080000) -ne 0)
$s4 = Shot 'tov-04-layered.png'
"shot4       = $s4"
Tap 0x71
$s5 = Shot 'tov-05-alpha160.png'
"shot5       = $s5"

Tap 0x1B
$s6 = Shot 'tov-06-paused.png'
"shot6       = $s6"
Tap 0x1B

                          
[void][W]::PostMessage($h, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero)
$closed = $p.WaitForExit(3000)
"closed      = $closed"
if ($closed) { "exitcode    = $($p.ExitCode)" } else { $p.Kill(); "exitcode    = killed(timeout)" }

