                                               
 
                                                        
                                                        
                                                                  
                           
 
     
                                                                           
                                                        
                                                                     
 
                            

param(
    [string]$Exe = "toh",
    [string]$Out = "",
    [double]$MinInk = 0.02,
    [int]$WaitMs = 0
)

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
Add-Type -Namespace ShotWin -Name Native -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
public struct RECT { public int L; public int T; public int R; public int B; }
'@

if ($WaitMs -gt 0) { Start-Sleep -Milliseconds $WaitMs }

$proc = Get-Process -Name $Exe -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowHandle -ne 0 } | Select-Object -First 1
if (-not $proc) {
    Write-Host "shot_window: no window for process '$Exe'" -ForegroundColor Red
    exit 1
}

$rect = New-Object ShotWin.Native+RECT
[ShotWin.Native]::GetWindowRect($proc.MainWindowHandle, [ref]$rect) | Out-Null
$w = $rect.R - $rect.L
$h = $rect.B - $rect.T
if ($w -le 0 -or $h -le 0) {
    Write-Host "shot_window: zero-size window" -ForegroundColor Red
    exit 1
}

if (-not $Out) {
    $Out = Join-Path (Split-Path -Parent $PSScriptRoot) "tmp\toh\window_shot.png"
}

$bmp = New-Object System.Drawing.Bitmap $w, $h
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen($rect.L, $rect.T, 0, 0, (New-Object System.Drawing.Size $w, $h))
$g.Dispose()

                     
                                                       
$rect2 = New-Object System.Drawing.Rectangle 0, 0, $w, $h
$data = $bmp.LockBits($rect2, [System.Drawing.Imaging.ImageLockMode]::ReadOnly, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
$stride = $data.Stride
$nbytes = $stride * $h
$bytes = New-Object byte[] $nbytes
[System.Runtime.InteropServices.Marshal]::Copy($data.Scan0, $bytes, 0, $bytes.Length)
$bmp.UnlockBits($data)

$ink = 0
$total = 0
                      
for ($y = 0; $y -lt $h; $y += 2) {
    $row = $y * $stride
    for ($x = 0; $x -lt $w; $x += 2) {
        $i = $row + $x * 3
        $b = $bytes[$i]; $gg = $bytes[$i + 1]; $r = $bytes[$i + 2]
        $total++
        if (($r + $gg + $b) -gt 24) { $ink++ }
    }
}
$ratio = if ($total -gt 0) { $ink / $total } else { 0 }

$dir = Split-Path -Parent $Out
if ($dir -and -not (Test-Path $dir)) { New-Item -ItemType Directory -Path $dir -Force | Out-Null }
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()

Write-Host ("window {0}x{1} pid={2}  ink={3:P1} (min {4:P1})  -> {5}" -f `
    $w, $h, $proc.Id, $ratio, $MinInk, $Out)

if ($ratio -lt $MinInk) {
    Write-Host "shot_window: BLANK (screen has almost no ink)" -ForegroundColor Red
    exit 1
}
Write-Host "shot_window: HAS CONTENT" -ForegroundColor Green
exit 0


