                                                                     
$ErrorActionPreference = 'Stop'
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class W2 {
  [DllImport("user32.dll", CharSet=CharSet.Auto)] public static extern IntPtr FindWindow(string cls, string title);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h, int x, int y, int w, int t, bool repaint);
  [DllImport("user32.dll")] public static extern IntPtr GetSystemMenu(IntPtr h, bool revert);
  [DllImport("user32.dll")] public static extern int GetMenuItemCount(IntPtr m);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  public struct RECT { public int Left, Top, Right, Bottom; }
}
"@
$p = Start-Process -FilePath 'E:\FLINT-lab\apps\tov\main.exe' -WorkingDirectory 'E:\FLINT-lab\apps\tov' -PassThru
Start-Sleep -Milliseconds 1200
$h = [W2]::FindWindow('TOV_MAIN', [NullString]::Value)
if ($h -eq [IntPtr]::Zero) { 'FAIL: no window'; $p.Kill(); exit 8 }
$r = New-Object W2+RECT
[void][W2]::GetWindowRect($h, [ref]$r)
"start rect  = $(($r.Right-$r.Left))x$(($r.Bottom-$r.Top))"
[void][W2]::MoveWindow($h, 100, 80, 200, 150, $true)
Start-Sleep -Milliseconds 500
[void][W2]::GetWindowRect($h, [ref]$r)
$w = $r.Right-$r.Left; $hh = $r.Bottom-$r.Top
"after 200x150 request = ${w}x${hh}"
if ($w -ge 512 -and $hh -ge 320) { 'min-track   = ENFORCED' } else { 'min-track   = NOT enforced' }
$sm = [W2]::GetSystemMenu($h, $false)
"sysmenu     = 0x{0:X}  items = {1}" -f $sm.ToInt64(), ([W2]::GetMenuItemCount($sm))
[void][W2]::MoveWindow($h, 100, 80, 976, 579, $true)
Start-Sleep -Milliseconds 400
[void][W2]::PostMessage($h, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero)
$ok = $p.WaitForExit(3000)
"closed      = $ok  exit = $(if($ok){$p.ExitCode}else{'timeout'})"

