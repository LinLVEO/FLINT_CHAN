                                             
 
                                                                              
                                                                                
                                                                              
                                                                              
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class F {
  [DllImport("user32.dll", CharSet=CharSet.Auto)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  public struct RECT { public int Left, Top, Right, Bottom; }
  public struct POINT { public int X, Y; }
}
"@
$p = Start-Process -FilePath 'E:\FLINT-lab\apps\tov\main.exe' -WorkingDirectory 'E:\FLINT-lab\apps\tov' -PassThru
Start-Sleep -Milliseconds 1500
$h = [F]::FindWindow('TOV_MAIN', [NullString]::Value)
if ($h -eq [IntPtr]::Zero) { 'FAIL  no window'; $p.Kill(); exit 8 }

$r = New-Object F+RECT
[void][F]::GetClientRect($h, [ref]$r)
$org = New-Object F+POINT
$org.X = 0; $org.Y = 0
[void][F]::ClientToScreen($h, [ref]$org)
$cw = $r.Right - $r.Left
$ch = $r.Bottom - $r.Top
"client = ${cw}x${ch} at $($org.X),$($org.Y)"

                                                                    
$fx = @(0.50, 0.25, 0.75, 0.12, 0.88, 0.50)
$fy = @(0.50, 0.48, 0.30, 0.15, 0.85, 0.86)
$n = $fx.Count
$screen = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
$bmp = New-Object System.Drawing.Bitmap $screen.Width, $screen.Height
$g = [System.Drawing.Graphics]::FromImage($bmp)

$vals = New-Object System.Collections.Generic.List[int]
$sw = [System.Diagnostics.Stopwatch]::StartNew()
$frames = 0
while ($sw.ElapsedMilliseconds -lt 5000) {
  $g.CopyFromScreen($screen.Location, [System.Drawing.Point]::Empty, $screen.Size)
  $sum = 0
  for ($i = 0; $i -lt $n; $i++) {
    $x = $org.X + [int]($cw * $fx[$i])
    $y = $org.Y + [int]($ch * $fy[$i])
    $c = $bmp.GetPixel($x, $y)
    $sum += [int](($c.R + $c.G + $c.B) / 3)
  }
  $vals.Add([int]($sum / $n))
  $frames++
}
$g.Dispose(); $bmp.Dispose()

$sorted = $vals | Sort-Object
$median = $sorted[[int]($sorted.Count / 2)]
$min = $sorted[0]
$zeros = ($vals | Where-Object { $_ -lt ($median * 0.45) }).Count
"frames          = $frames"
"brightness min  = $min"
"brightness med  = $median"
"dark frames     = $zeros  (< 45% of median)"
if ($zeros -eq 0) { 'PASS  no black intermediate frame observed' } else { "FAIL  $zeros suspicious frames" }

[void][F]::PostMessage($h, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero)
[void]$p.WaitForExit(3000)
