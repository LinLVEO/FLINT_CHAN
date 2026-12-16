                                                                  
 
                                                                              
                                      
                                                                  
                                                                          
                                           
                                                                          
                                   
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class CS {
  [DllImport("user32.dll", CharSet=CharSet.Auto)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll", CharSet=CharSet.Auto)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern int GetWindowLong(IntPtr h, int i);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  public struct RECT { public int Left, Top, Right, Bottom; }
  public struct POINT { public int X, Y; }
}
"@
function Title($h) {
  $sb = New-Object System.Text.StringBuilder 256
  [void][CS]::GetWindowText($h, $sb, 256)
  return $sb.ToString()
}
function Tap($vk) {
  [CS]::keybd_event([byte]$vk, 0, 0, [UIntPtr]::Zero)
  Start-Sleep -Milliseconds 160
  [CS]::keybd_event([byte]$vk, 0, 2, [UIntPtr]::Zero)
  Start-Sleep -Milliseconds 220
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
  if ("$got" -eq "$want") { "PASS  $label  = $got" } else { "FAIL  $label  got '$got' want '$want'" }
}
function CfgFields($path) {
  if (-not (Test-Path $path)) { return @() }
  return ((Get-Content $path -Raw).Trim() -split '\s+')
}
                                                                           
                                                                  
function HoverRow($h, $idx) {
  $pt = New-Object CS+POINT
  $pt.X = 2 * 148
  $pt.Y = 2 * (96 + $idx * 34 + 15)
  [void][CS]::ClientToScreen($h, [ref]$pt)
  [void][CS]::SetCursorPos($pt.X, $pt.Y)
  Start-Sleep -Milliseconds 150
}
                                                          
function SetField($h, $idx, $want) {
  for ($t = 0; $t -lt 5; $t++) {
    $f = CfgFields $cfg
    if ($f.Count -gt $idx) { if ("$($f[$idx])" -eq "$want") { return $true } }
    Tap 0x27
  }
  $f = CfgFields $cfg
  if ($f.Count -gt $idx) { if ("$($f[$idx])" -eq "$want") { return $true } }
  return $false
}

$dir = 'E:\FLINT-lab\apps\tov'
$exe = Join-Path $dir 'main.exe'
$cfg = Join-Path $dir 'settings.cfg'
$sav = Join-Path $dir 'save.dat'
Remove-Item $cfg -ErrorAction SilentlyContinue
Remove-Item $sav -ErrorAction SilentlyContinue

                             
$p = Start-Process -FilePath $exe -WorkingDirectory 'C:\Windows' -PassThru
Start-Sleep -Milliseconds 1500
$h = [CS]::FindWindow('TOV_MAIN', [NullString]::Value)
if ($h -eq [IntPtr]::Zero) { 'FAIL  window not found (run 1)'; $p.Kill(); exit 8 }
Expect 'boot scene' (Title $h) 'TOWER OF VANITY - TITLE'
$r = New-Object CS+RECT
[void][CS]::GetClientRect($h, [ref]$r)
Expect 'default client (cfg missing)' ("{0}x{1}" -f ($r.Right-$r.Left), ($r.Bottom-$r.Top)) '960x540'

Tap 0x0D
Expect 'scene play' (Title $h) 'TOWER OF VANITY - PLAY'
Tap 0x74
Start-Sleep -Milliseconds 400
if (Test-Path $sav) {
  $bytes = [System.IO.File]::ReadAllBytes($sav)
  Expect 'save.dat size' $bytes.Length 36
                                                                       
  $magic = (($bytes[0] -eq 70) -and ($bytes[1] -eq 83))
  Expect 'save.dat magic' $magic 'True'
  $hpv = [int]$bytes[8] + ([int]$bytes[9] -shl 8) + ([int]$bytes[10] -shl 16) + ([int]$bytes[11] -shl 24)
  Expect 'save.dat hp=100' $hpv 100
} else { 'FAIL  save.dat missing' }
Tap 0x78
$s1 = Shot 'tov-cfg-01-loaded.png'
"shot  $s1"
Tap 0x1B

Tap 0x28; Tap 0x0D
Expect 'scene settings' (Title $h) 'TOWER OF VANITY - SETTINGS'

HoverRow $h 0; Expect 'vol 80->90' (SetField $h 0 '90') 'True'
HoverRow $h 1; Expect 'fps 60->30' (SetField $h 1 '30') 'True'
HoverRow $h 2; Expect 'level auto->plain' (SetField $h 2 '0') 'True'
             ; Expect 'level plain->layer' (SetField $h 2 '1') 'True'
HoverRow $h 3; Expect 'alpha 255->224 (3 steps)' ((SetField $h 3 '96') -and (SetField $h 3 '160') -and (SetField $h 3 '224')) 'True'
$s2 = Shot 'tov-cfg-02-settings.png'
"shot  $s2"
Tap 0x1B
Start-Sleep -Milliseconds 400
Expect 'back to title' (Title $h) 'TOWER OF VANITY - TITLE'
$f = CfgFields $cfg
Expect 'settings.cfg content' ($f -join ' ') '90 30 1 224 960 540'

[void][CS]::PostMessage($h, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero)
[void]$p.WaitForExit(3000)

                             
$p2 = Start-Process -FilePath $exe -WorkingDirectory 'C:\Windows' -PassThru
Start-Sleep -Milliseconds 1600
$h2 = [CS]::FindWindow('TOV_MAIN', [NullString]::Value)
if ($h2 -eq [IntPtr]::Zero) { 'FAIL  window not found (run 2)'; $p2.Kill(); exit 8 }
$ex = [CS]::GetWindowLong($h2, -20)
if (($ex -band 0x00080000) -ne 0) { "PASS  restart applies level=1 -> layered  exstyle=0x{0:X8}" -f $ex } else { "FAIL  restart not layered  exstyle=0x{0:X8}" -f $ex }
$s3 = Shot 'tov-cfg-03-restart-layered.png'
"shot  $s3"
[void][CS]::PostMessage($h2, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero)
[void]$p2.WaitForExit(3000)
"done"
