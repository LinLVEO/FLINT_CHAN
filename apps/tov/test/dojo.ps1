                                                
 
                                
                                          
                                                              
                                                            
                                                   
                              
 
                                                                              
                                                                                  
$ErrorActionPreference = 'Stop'
Add-Type @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class DJ {
  [DllImport("user32.dll", CharSet=CharSet.Auto)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll", CharSet=CharSet.Auto)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
}
"@
function Title($h) {
  $sb = New-Object System.Text.StringBuilder 256
  [void][DJ]::GetWindowText($h, $sb, 256)
  return $sb.ToString()
}
function Tap($vk) {
  [DJ]::keybd_event([byte]$vk, 0, 0, [UIntPtr]::Zero)
  Start-Sleep -Milliseconds 120
  [DJ]::keybd_event([byte]$vk, 0, 2, [UIntPtr]::Zero)
  Start-Sleep -Milliseconds 220
}
function Hold($vk, $ms) {
  [DJ]::keybd_event([byte]$vk, 0, 0, [UIntPtr]::Zero)
  Start-Sleep -Milliseconds $ms
  [DJ]::keybd_event([byte]$vk, 0, 2, [UIntPtr]::Zero)
  Start-Sleep -Milliseconds 150
}
function Expect($label, $cond, $detail) {
  if ($cond) { "PASS  $label  ($detail)" } else { "FAIL  $label  ($detail)" }
}
function LE($bytes, $off) {
  return [int]$bytes[$off] + ([int]$bytes[$off+1] -shl 8) + ([int]$bytes[$off+2] -shl 16) + ([int]$bytes[$off+3] -shl 24)
}

$dir = 'E:\FLINT-lab\apps\tov'
$exe = Join-Path $dir 'main.exe'
$cfg = Join-Path $dir 'settings.cfg'
$sav = Join-Path $dir 'save.dat'
Remove-Item $cfg -ErrorAction SilentlyContinue
Remove-Item $sav -ErrorAction SilentlyContinue

[void][DJ]::SetCursorPos(5, 5)
$p = Start-Process -FilePath $exe -WorkingDirectory $dir -PassThru
Start-Sleep -Milliseconds 1600
$h = [DJ]::FindWindow('TOV_MAIN', [NullString]::Value)
if ($h -eq [IntPtr]::Zero) { 'FAIL  window not found'; $p.Kill(); exit 8 }
[void][DJ]::SetForegroundWindow($h)
Start-Sleep -Milliseconds 300
Expect 'boot scene' ((Title $h) -eq 'TOWER OF VANITY - TITLE') (Title $h)

Tap 0x0D
Expect 'enter dojo' ((Title $h) -eq 'TOWER OF VANITY - PLAY') (Title $h)
Start-Sleep -Milliseconds 300

                                
Tap 0x74
Start-Sleep -Milliseconds 400
$x0 = -1; $hits0 = -1
if (Test-Path $sav) {
  $b = [System.IO.File]::ReadAllBytes($sav)
  Expect 'save.dat 36 bytes' ($b.Length -eq 36) "$($b.Length)"
  Expect 'save magic FS' (($b[0] -eq 70) -and ($b[1] -eq 83)) ("$($b[0]),$($b[1])")
  $x0 = LE $b 16
  $hits0 = LE $b 12
  Expect 'start x' ($x0 -lt 150) "$x0"
  Expect 'start hits' ($hits0 -eq 0) "$hits0"
} else { 'FAIL  save.dat missing' }

                                                           
Hold 0x44 950
Tap 0x74
Start-Sleep -Milliseconds 400
$b = [System.IO.File]::ReadAllBytes($sav)
$x1 = LE $b 16
Expect 'walking moves hero' ($x1 -gt ($x0 + 60)) "x $x0 -> $x1"

                                                 
Tap 0x4A; Start-Sleep -Milliseconds 250
Tap 0x4A; Start-Sleep -Milliseconds 250
Tap 0x4A; Start-Sleep -Milliseconds 400
Tap 0x74
Start-Sleep -Milliseconds 400
$b = [System.IO.File]::ReadAllBytes($sav)
$hits1 = LE $b 12
$atk0 = LE $b 32
Expect 'attacks connect' ($hits1 -gt $hits0) "hits $hits0 -> $hits1"
Expect 'atk default 20' ($atk0 -eq 20) "$atk0"

                                     
Tap 0x45; Start-Sleep -Milliseconds 120
Tap 0x45; Start-Sleep -Milliseconds 250
Tap 0x74
Start-Sleep -Milliseconds 400
$b = [System.IO.File]::ReadAllBytes($sav)
$atk1 = LE $b 32
Expect 'E raises ATK' ($atk1 -eq 30) "$atk0 -> $atk1"

               
Tap 0x1B
Start-Sleep -Milliseconds 300
Expect 'esc back' ((Title $h) -eq 'TOWER OF VANITY - TITLE') (Title $h)

[void][DJ]::PostMessage($h, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero)
$closed = $p.WaitForExit(3000)
Expect 'clean exit' ($closed -and ($p.ExitCode -eq 0)) "closed=$closed"



