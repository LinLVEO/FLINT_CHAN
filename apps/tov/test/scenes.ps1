                                                                         
                                                                                
                                                                            
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class S {
  [DllImport("user32.dll", CharSet=CharSet.Auto)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll", CharSet=CharSet.Auto)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, int dx, int dy, int d, UIntPtr e);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  public struct RECT { public int Left, Top, Right, Bottom; }
  public struct POINT { public int X, Y; }
}
"@
function Title($h) {
  $sb = New-Object System.Text.StringBuilder 256
  [void][S]::GetWindowText($h, $sb, 256)
  return $sb.ToString()
}
function Tap($vk) {
  [S]::keybd_event([byte]$vk, 0, 0, [UIntPtr]::Zero)
  Start-Sleep -Milliseconds 110
  [S]::keybd_event([byte]$vk, 0, 2, [UIntPtr]::Zero)
  Start-Sleep -Milliseconds 260
}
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
function Expect($label, $got, $want) {
  if ($got -eq $want) { "PASS  $label  = $got" } else { "FAIL  $label  got '$got' want '$want'" }
}

$exe = 'E:\FLINT-lab\apps\tov\main.exe'
                                                                              
                                                                              
                      
[void][S]::SetCursorPos(5, 5)
$p = Start-Process -FilePath $exe -WorkingDirectory 'E:\FLINT-lab\apps\tov' -PassThru
Start-Sleep -Milliseconds 1400
$h = [S]::FindWindow('TOV_MAIN', [NullString]::Value)
if ($h -eq [IntPtr]::Zero) { 'FAIL  window not found'; $p.Kill(); exit 8 }

Expect 'boot scene' (Title $h) 'TOWER OF VANITY - TITLE'
$s1 = Shot 'tov-scene-01-title.png'
"shot  $s1"

Tap 0x0D                                                          
Expect 'enter -> play' (Title $h) 'TOWER OF VANITY - PLAY'
$s2 = Shot 'tov-scene-02-play.png'
"shot  $s2"

Tap 0x1B                                                    
Expect 'esc -> title' (Title $h) 'TOWER OF VANITY - TITLE'

Tap 0x28                                                
Tap 0x0D                                                             
Expect 'down+enter -> settings' (Title $h) 'TOWER OF VANITY - SETTINGS'
$s3 = Shot 'tov-scene-03-settings.png'
"shot  $s3"
Tap 0x1B
Expect 'esc -> title 2' (Title $h) 'TOWER OF VANITY - TITLE'

                                                                              
Tap 0x26                                                                              
$pt = New-Object S+POINT
$pt.X = 176; $pt.Y = 278
[void][S]::ClientToScreen($h, [ref]$pt)
[void][S]::SetCursorPos($pt.X, $pt.Y)
Start-Sleep -Milliseconds 200
[S]::mouse_event(2, 0, 0, 0, [UIntPtr]::Zero)               
Start-Sleep -Milliseconds 140
[S]::mouse_event(4, 0, 0, 0, [UIntPtr]::Zero)             
Start-Sleep -Milliseconds 320
Expect 'mouse click START -> play' (Title $h) 'TOWER OF VANITY - PLAY'
Tap 0x1B

                                               
Tap 0x28
Tap 0x28
Tap 0x0D
$closed = $p.WaitForExit(3000)
if ($closed) { "PASS  quit entry  exit=$($p.ExitCode)" } else { $p.Kill(); 'FAIL  quit entry (timeout)' }
