                                                          
 
                                                    
                                                
                                              
 
     
                                                                       
                                                             
                                                                                   
 
                      
                                                                   
                                    
                                            
                                       
                                                 
                      

param(
  [string]$Exe = '',
  [switch]$NoBuild
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
if ([string]::IsNullOrWhiteSpace($Exe)) { $Exe = Join-Path $root 'apps\panel2\panel2.exe' }
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class ShellNat {
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, int dx, int dy, uint d, IntPtr e);
  [DllImport("user32.dll")] public static extern int GetSystemMetrics(int i);
  public struct RECT { public int L; public int T; public int R; public int B; }
}
"@

function Get-WRect([IntPtr]$h) {
  $r = New-Object ShellNat+RECT
  [ShellNat]::GetWindowRect($h, [ref]$r) | Out-Null
  return [pscustomobject]@{ L = $r.L; T = $r.T; W = $r.R - $r.L; H = $r.B - $r.T }
}

function Invoke-Drag([int]$x1, [int]$y1, [int]$x2, [int]$y2) {
  [ShellNat]::SetCursorPos($x1, $y1) | Out-Null
  Start-Sleep -Milliseconds 220
  [ShellNat]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds 200
  for ($i = 1; $i -le 6; $i++) {
    [ShellNat]::SetCursorPos([int]($x1 + ($x2 - $x1) * $i / 6), [int]($y1 + ($y2 - $y1) * $i / 6)) | Out-Null
    Start-Sleep -Milliseconds 90
  }
  [ShellNat]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero)
  Start-Sleep -Milliseconds 400
}

function Invoke-DblClick([int]$x, [int]$y) {
  [ShellNat]::SetCursorPos($x, $y) | Out-Null
  Start-Sleep -Milliseconds 200
  [ShellNat]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 70
  [ShellNat]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 120
  [ShellNat]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 70
  [ShellNat]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 800
}

if (-not (Test-Path $Exe)) { Write-Host "找不到被测程序: $Exe" -ForegroundColor Red; exit 1 }
if (-not $NoBuild) {
                                              
  Write-Host "（不自动编译；改了源码请先手动 hlc）" -ForegroundColor DarkGray
}

Get-Process panel2 -ErrorAction SilentlyContinue | ForEach-Object { $_.Kill() }
Start-Sleep -Milliseconds 400
$proc = Start-Process -FilePath $Exe -PassThru
Start-Sleep -Milliseconds 2500
$proc.Refresh()
$hwnd = $proc.MainWindowHandle
if ($hwnd -eq [IntPtr]::Zero) { Write-Host "窗口没起来（hwnd=0）" -ForegroundColor Red; exit 1 }
[ShellNat]::SetForegroundWindow($hwnd) | Out-Null
Start-Sleep -Milliseconds 500

$results = New-Object System.Collections.ArrayList
function Add-Result([string]$name, [bool]$ok, [string]$expect, [string]$actual) {
  $tag = if ($ok) { "PASS" } else { "FAIL" }
  [void]$results.Add([pscustomobject]@{ Name = $name; Ok = $ok; Expect = $expect; Actual = $actual })
  $color = if ($ok) { "Green" } else { "Red" }
  Write-Host ("[{0}] {1,-12} 期望 {2,-26} 实测 {3}" -f $tag, $name, $expect, $actual) -ForegroundColor $color
}

$init = Get-WRect $hwnd
$scrW = [ShellNat]::GetSystemMetrics(0)
$scrH = [ShellNat]::GetSystemMetrics(1)
Write-Host ("初始 {0},{1} {2}x{3}   屏幕 {4}x{5}" -f $init.L, $init.T, $init.W, $init.H, $scrW, $scrH) -ForegroundColor DarkGray

                 
Invoke-Drag ($init.L + 200) ($init.T + 18) ($init.L + 320) ($init.T + 98)
$a = Get-WRect $hwnd
$dx = $a.L - $init.L
$dy = $a.T - $init.T
$ok1 = ($dx -ge 100) -and ($dx -le 122) -and ($dy -ge 60) -and ($dy -le 82) -and ($a.W -eq $init.W) -and ($a.H -eq $init.H)
Add-Result "①拖标题栏" $ok1 "+120,+80 尺寸不变" ("dx=$dx dy=$dy " + "$($a.W)x$($a.H)")

                  
Invoke-Drag ($a.L + $a.W - 4) ($a.T + $a.H - 4) ($a.L + $a.W + 196) ($a.T + $a.H + 96)
$b = Get-WRect $hwnd
$dW = $b.W - $a.W
$dH = $b.H - $a.H
$ok2 = ([math]::Abs($dW - 200) -le 6) -and ([math]::Abs($dH - 100) -le 6) -and ($b.L -eq $a.L) -and ($b.T -eq $a.T)
Add-Result "②右下缩放" $ok2 "+200,+100 位置不动" ("dW=$dW dH=$dH at $($b.L),$($b.T)")

               
Invoke-DblClick ($b.L + 200) ($b.T + 18)
$c = Get-WRect $hwnd
$ok3 = ($c.L -eq 0) -and ($c.T -eq 0) -and ($c.W -eq $scrW) -and ($c.H -eq $scrH)
Add-Result "③双击最大化" $ok3 ("0,0 " + "${scrW}x${scrH}") ("$($c.L),$($c.T) $($c.W)x$($c.H)")

            
Invoke-DblClick ($c.L + 200) ($c.T + 18)
$d = Get-WRect $hwnd
$ok4 = ([math]::Abs($d.L - $b.L) -le 6) -and ([math]::Abs($d.T - $b.T) -le 6) -and ([math]::Abs($d.W - $b.W) -le 6) -and ([math]::Abs($d.H - $b.H) -le 6)
Add-Result "④双击还原" $ok4 ("$($b.L),$($b.T) $($b.W)x$($b.H)") ("$($d.L),$($d.T) $($d.W)x$($d.H)")

            
Invoke-Drag ($d.L + 2) ($d.T + [int]($d.H / 2)) ($d.L - 78) ($d.T + [int]($d.H / 2))
$e = Get-WRect $hwnd
$ok5 = ([math]::Abs(($e.L - $d.L) + 80) -le 6) -and ([math]::Abs(($e.W - $d.W) - 80) -le 6) -and ([math]::Abs($e.T - $d.T) -le 2)
Add-Result "⑤左边缘缩放" $ok5 "x-80 w+80 上下不动" ("x=$($e.L),$($e.T) $($e.W)x$($e.H)")

                                                       
                                                  
$e0 = Get-WRect $hwnd
Invoke-DblClick ($e0.L + 200) ($e0.T + 18)
Start-Sleep -Milliseconds 900
$e1 = Get-WRect $hwnd
$shot = New-Object System.Drawing.Bitmap $e1.W, $e1.H
$gg = [System.Drawing.Graphics]::FromImage($shot)
$gg.CopyFromScreen($e1.L, $e1.T, 0, 0, (New-Object System.Drawing.Size $e1.W, $e1.H))
                                      
$maxY = 0
for ($y = 40; $y -lt $e1.H; $y += 6) {
  $px = $shot.GetPixel([int]($e1.W * 0.6), $y)
  if ($px.R -gt 190 -and [math]::Abs($px.R - $px.G) -lt 16 -and [math]::Abs($px.G - $px.B) -lt 16) { $maxY = $y }
}
$gg.Dispose(); $shot.Dispose()
$need = [int]($e1.H * 0.9)
$ok6 = ($e1.L -eq 0) -and ($e1.T -eq 0) -and ($maxY -ge $need)
Add-Result "⑥全屏画面" $ok6 ("底色覆盖 >= $need / " + $e1.H) ("覆盖到 y=$maxY / " + $e1.H)

Get-Process panel2 -ErrorAction SilentlyContinue | ForEach-Object { $_.Kill() }

$fail = ($results | Where-Object { -not $_.Ok }).Count
Write-Host ""
if ($fail -eq 0) {
  Write-Host "六项全绿（6/6）" -ForegroundColor Green
  exit 0
} else {
  Write-Host ("有 $fail 项失败（{0}/6 通过）" -f (6 - $fail)) -ForegroundColor Red
  exit 1
}
