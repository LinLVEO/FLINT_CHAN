                                                                                      
 
                                                                                                    
                                                                                                   
                                                                                                     
                                                                                                  
                                                                                     
                                                                                                 
                                                                                                 
                                                                              
                                                                                                        
                                                                                
                                                                                               
                                         
                                               
                                                                                                     
                                                                                                     
                                                                                          
                                                                                                  
                                                                                       
param(
  [string]$Exe = "E:\FLINT-lab\apps\flgui_demo\flgui_demo.exe",
  [string]$Out = "E:\FLINT-lab\tmp\flgui\tab-stdout.txt"
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -MemberDefinition @'
[DllImport("user32.dll")] public static extern IntPtr FindWindowA(string cls, string win);
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern void mouse_event(uint f, uint dx, uint dy, int d, int e);
[DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
[DllImport("user32.dll")] public static extern uint MapVirtualKeyA(uint code, uint mapType);
public struct RECT { public int L; public int T; public int R; public int B; }
'@ -Name Kb -Namespace W32

function Get-Lines {
  if (-not (Test-Path $Out)) { return @() }
  return @(Get-Content -LiteralPath $Out -Encoding UTF8 -ErrorAction SilentlyContinue)
}
function Get-Last([string]$kind) {
  $ls = Get-Lines
  for ($i = $ls.Count - 1; $i -ge 0; $i--) { if ($ls[$i].StartsWith($kind)) { return $ls[$i] } }
  return ""
}
                                                                                                 
                                                                    
                                                                                                     
                                                                                               
                                                                                                 
                                                             
function Parse-Foc([string]$l) {
  if (-not $l.StartsWith("FOC ")) { return $null }
  $h = @{}
  foreach ($m in [regex]::Matches($l, '([A-Za-z]+)=(\S*)')) { $h[$m.Groups[1].Value] = $m.Groups[2].Value }
  foreach ($k in @('idx', 'cnt', 'id', 'edit')) {
    if (-not $h.ContainsKey($k)) { return $null }
    if ([string]::IsNullOrEmpty($h[$k])) { return $null }
  }
  return [pscustomobject]@{
    Raw = $l; Idx = [int]$h['idx']; Cnt = [int]$h['cnt']
    Id = [int]$h['id']; Edit = [int]$h['edit']
  }
}
function Parse-KbF([string]$l) {
  if (-not $l.StartsWith("KB ")) { return $null }
  $h = @{}
  foreach ($m in [regex]::Matches($l, '([A-Z])=(\S*)')) { $h[$m.Groups[1].Value] = $m.Groups[2].Value }
                                                                                                     
  foreach ($k in @('L', 'F', 'D')) {
    if (-not $h.ContainsKey($k)) { return $null }
    if ([string]::IsNullOrEmpty($h[$k])) { return $null }
  }
  return [int]$h['F']
}
                                                                                                      
                                                                                                       
                                                                                                       
                                                                                           
function Wait-Foc([int]$ms, [string]$notRaw, [scriptblock]$ok) {
  $deadline = (Get-Date).AddMilliseconds($ms)
  $last = $null
  while ((Get-Date) -lt $deadline) {
    $r = Parse-Foc (Get-Last "FOC ")
    if ($null -ne $r -and $r.Raw -ne $notRaw) { $last = $r; if (& $ok $r) { return $r } }
    Start-Sleep -Milliseconds 40
  }
  return $last
}
function Send-Key([int]$vk, [bool]$shift) {
                                                                                                    
                                                                                             
                                                                                                       
                                                                                                      
  $sc = [W32.Kb]::MapVirtualKeyA([uint32]$vk, 0)
  $scShift = [W32.Kb]::MapVirtualKeyA([uint32]16, 0)
  if ($shift) { [W32.Kb]::keybd_event([byte]16, [byte]$scShift, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 40 }
  [W32.Kb]::keybd_event([byte]$vk, [byte]$sc, 0, [UIntPtr]::Zero)
  Start-Sleep -Milliseconds 60
  [W32.Kb]::keybd_event([byte]$vk, [byte]$sc, 2, [UIntPtr]::Zero)
  if ($shift) { Start-Sleep -Milliseconds 40; [W32.Kb]::keybd_event([byte]16, [byte]$scShift, 2, [UIntPtr]::Zero) }
  Start-Sleep -Milliseconds 220
}

$pass = 0; $fail = 0
function Check([string]$n, [bool]$ok, [string]$d) {
  if ($ok) { Write-Output ("  OK   {0} ({1})" -f $n, $d); $script:pass++ }
  else { Write-Output ("  FAIL {0} ({1})" -f $n, $d); $script:fail++ }
}

Get-Process flgui_demo -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 300
Remove-Item $Out -ErrorAction SilentlyContinue
$p = Start-Process -FilePath $Exe -WorkingDirectory (Split-Path $Exe) -PassThru -RedirectStandardOutput $Out
Start-Sleep -Milliseconds 900
if ($p.HasExited) { Write-Output ("FAIL: app exited early (code {0})" -f $p.ExitCode); exit 1 }

$h = [IntPtr]::Zero
$find = (Get-Date).AddSeconds(6)
while ((Get-Date) -lt $find) {
  $h = [W32.Kb]::FindWindowA("FLGUIM2DEMO", $null)
  if ($h -ne [IntPtr]::Zero) { break }
  Start-Sleep -Milliseconds 150
}
if ($h -eq [IntPtr]::Zero) {
  Write-Output "FAIL: window class FLGUIM2DEMO not found"
  Stop-Process -Id $p.Id -Force; exit 1
}

                                                                         
$boxDeadline = (Get-Date).AddSeconds(6)
$box = $null
while ((Get-Date) -lt $boxDeadline -and $null -eq $box) {
  $l = Get-Last "BOX "
  if ($l -ne "") {
    $m = [regex]::Match($l, 'BOX (-?\d+) (-?\d+) (-?\d+) (-?\d+)')
    if ($m.Success) { $box = @([int]$m.Groups[1].Value, [int]$m.Groups[2].Value, [int]$m.Groups[3].Value, [int]$m.Groups[4].Value) }
  }
  if ($null -eq $box) { Start-Sleep -Milliseconds 100 }
}
if ($null -eq $box) { Write-Output "FAIL: no BOX line on stdout"; Stop-Process -Id $p.Id -Force; exit 1 }
$r = New-Object W32.Kb+RECT
[void][W32.Kb]::GetWindowRect($h, [ref]$r)
$cx = $r.L + $box[0] + [int]($box[2] / 2)
$cy = $r.T + $box[1] + [int]($box[3] / 2)
Write-Output ("window hwnd={0} rect={1},{2}-{3},{4} box={5} click={6},{7}" -f $h, $r.L, $r.T, $r.R, $r.B, ($box -join ","), $cx, $cy)

                                                                                            
[System.Windows.Forms.Cursor]::Position = New-Object System.Drawing.Point($cx, $cy)
Start-Sleep -Milliseconds 250
[W32.Kb]::mouse_event(0x0002, 0, 0, 0, 0)
Start-Sleep -Milliseconds 90
[W32.Kb]::mouse_event(0x0004, 0, 0, 0, 0)
$afterClick = Wait-Foc 4000 "" { param($x) $x.Edit -ge 0 }
if ($null -eq $afterClick) { Write-Output "FAIL: no FOC ledger line at all"; Stop-Process -Id $p.Id -Force; exit 1 }
Write-Output ("after click     : {0}" -f $afterClick.Raw)
$cnt = $afterClick.Cnt
Check "click into the editable field puts the focus chain on it (edit slot >= 0)" ($afterClick.Edit -ge 0) ("edit=" + $afterClick.Edit)
Check "focusable list is non-trivial (cnt >= 2)" ($cnt -ge 2) ("cnt=$cnt")
Check "the clicked field is the LAST focusable control (so forward Tab must wrap)" ($afterClick.Idx -eq ($cnt - 1)) ("idx=$($afterClick.Idx) cnt=$cnt")

                                                                                
$prevRaw = (Get-Last "FOC ")
Send-Key 9 $false
$wantF = ($afterClick.Idx + 1) % $cnt
$afterTab = Wait-Foc 4000 $prevRaw { param($x) $x.Idx -eq $wantF }
if ($null -eq $afterTab) { Write-Output "FAIL: Tab never produced the expected FOC line"; Stop-Process -Id $p.Id -Force; exit 1 }
Write-Output ("after Tab       : {0}" -f $afterTab.Raw)
Check "real VK_TAB steps the focus chain forward with wrap (recomputed)" ($afterTab.Idx -eq $wantF) ("idx=$($afterTab.Idx) want=$wantF")
Check "Tab moved the focus AWAY from the editable field -> edit slot released" ($afterTab.Edit -eq -1) ("edit=" + $afterTab.Edit)
$kbF = Parse-KbF (Get-Last "KB ")
Check "KB ledger agrees that the edit focus is gone (F=-1)" ($null -ne $kbF -and $kbF -eq -1) ("F=" + $kbF)

                                                                                               
$prevRaw = (Get-Last "FOC ")
Send-Key 9 $true
$wantB = (($afterTab.Idx - 1) + $cnt) % $cnt
$afterShift = Wait-Foc 4000 $prevRaw { param($x) $x.Idx -eq $wantB }
if ($null -eq $afterShift) { Write-Output "FAIL: Shift+Tab never produced the expected FOC line"; Stop-Process -Id $p.Id -Force; exit 1 }
Write-Output ("after Shift+Tab : {0}" -f $afterShift.Raw)
Check "real Shift+Tab steps BACKWARD with wrap (recomputed; forward would have failed)" ($afterShift.Idx -eq $wantB) ("idx=$($afterShift.Idx) want=$wantB")
Check "Shift+Tab landed on a different control than Tab did" ($afterShift.Idx -ne $afterTab.Idx) ("shift=$($afterShift.Idx) tab=$($afterTab.Idx)")

                                                                                                     
$seen = @{}
$okSeq = $true
$cur = $afterShift.Idx
for ($i = 0; $i -lt $cnt; $i++) {
  $prevRaw = (Get-Last "FOC ")
  Send-Key 9 $false
  $want = ($cur + 1) % $cnt
  $rec = Wait-Foc 4000 $prevRaw { param($x) $x.Idx -eq $want }
  if ($null -eq $rec -or $rec.Idx -ne $want) { $okSeq = $false; break }
  if ($seen.ContainsKey($rec.Idx)) { $okSeq = $false; break }
  $seen[$rec.Idx] = 1
  $cur = $rec.Idx
}
Check ("{0} real Tabs visit every focusable exactly once and wrap back to the start" -f $cnt) ($okSeq -and $cur -eq $afterShift.Idx) ("end=$cur start=$($afterShift.Idx) visited=" + $seen.Count)

Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
Write-Output ""
Write-Output ("tab-probe: {0}/{1} checks passed" -f $pass, ($pass + $fail))
if ($fail -eq 0) { Write-Output "M4o focus chain (real keyboard): GREEN"; exit 0 }
Write-Output "M4o focus chain (real keyboard): FAILED"; exit 1
