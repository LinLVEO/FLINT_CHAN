                                                                                                       
                                                      
 
                                                                                                       
                                                                                                    
                                                                                                  
                                                                                                       
                                                 
 
                                                                                                       
                                                                                           
                                                                                                        
                                                                                                         
                                                                                
                                                                           
 
                                                   
                                          
                                               
                                                                                                        
 
                                                                      
                                      
                                                                                          
                                                                                                    
                                                                                   
                                                                                                       
                                                                                       
param(
  [string]$Root = "",
  [switch]$RebuildOldLib
)
$ErrorActionPreference = 'Stop'
                                                                                    
                                                                                      
$here = $PSScriptRoot
if (-not $Root) { $Root = Split-Path (Split-Path $here -Parent) -Parent }
$old = Join-Path $here 'oldlib'
$flint = Join-Path $Root 'hlc.exe'
                                                                              
$work = Join-Path ([IO.Path]::GetTempPath()) ('flint-font-classic-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $work | Out-Null

$pass = 0
$fail = 0
function Ok($m) { Write-Output "  OK   $m"; $script:pass++ }
function Bad($m) { Write-Output "  FAIL $m"; $script:fail++ }

                                                                                                     
                                                                                              
                                                                                 
if ($RebuildOldLib) {
  New-Item -ItemType Directory -Force -Path $old | Out-Null
  Push-Location $Root
  foreach ($f in @('flgui.fl', 'flgui_widgets.fl', 'flgui_win32.fl', 'flgui_edit.fl')) {
    cmd /c "git show b610942:lib/$f > `"$old\$f`""
  }
  Copy-Item (Join-Path $Root 'lib\ui_lib.fl') (Join-Path $old 'ui_lib.fl') -Force
  Copy-Item (Join-Path $Root 'lib\num_lib.fl') (Join-Path $old 'num_lib.fl') -Force
  Pop-Location
  $bad = 0
  foreach ($f in @('flgui.fl', 'flgui_widgets.fl', 'flgui_win32.fl', 'flgui_edit.fl')) {
    $b = [IO.File]::ReadAllBytes((Join-Path $old $f))
    if ($b.Length -lt 2 -or ($b[0] -eq 239 -and $b[1] -eq 187)) { $bad++ }
  }
  if ($bad -eq 0) { Ok "oldlib rebuilt from b610942 (raw bytes, LF, no BOM)" }
  else { Bad "$bad oldlib file(s) have a BOM or are empty" }
}

                                       
foreach ($tag in @('old', 'new')) {
  $src = Join-Path $here "font-classic-$tag.fl"
  $exe = Join-Path $work "font-classic-$tag.exe"
  Remove-Item $exe -ErrorAction SilentlyContinue
  & $flint $src -o $exe | Out-Null
  if ($LASTEXITCODE -ne 0 -or -not (Test-Path $exe)) { Bad "compile failed: font-classic-$tag.fl"; return }
}
Ok "both wrappers compiled (old lib b610942 + new lib)"

                                                    
function Run-Probe([string]$tag) {
  $exe = Join-Path $work "font-classic-$tag.exe"
  $out = & $exe 2>&1
  $code = $LASTEXITCODE
  $t = @{}
  foreach ($l in $out) {
    $m = [regex]::Match([string]$l, 'FONTCLASSIC case=(\w+) h1=(-?\d+) h2=(-?\d+) cmdn=(\d+) px=(\d+)')
    if ($m.Success) {
      $t[$m.Groups[1].Value] = @{
        h1 = [int64]$m.Groups[2].Value; h2 = [int64]$m.Groups[3].Value
        cmdn = [int]$m.Groups[4].Value; px = [int]$m.Groups[5].Value
      }
    }
  }
  return @{ code = $code; cases = $t; out = $out }
}
$o = Run-Probe 'old'
$n = Run-Probe 'new'
Write-Output ""
Write-Output "old exit=$($o.code):"
$o.out | ForEach-Object { Write-Output "    $_" }
Write-Output "new exit=$($n.code):"
$n.out | ForEach-Object { Write-Output "    $_" }
Write-Output ""

               
if ($o.code -eq 42 -and $n.code -eq 42) { Ok "both products exit 42 (internal state checks green)" }
else { Bad "exit codes: old=$($o.code) new=$($n.code) (want 42/42)" }

$keys = @('base', 'light', 'small')
$missing = @($keys | Where-Object { -not $o.cases.ContainsKey($_) -or -not $n.cases.ContainsKey($_) })
if ($missing.Count -gt 0) { Bad "missing FONTCLASSIC lines: $($missing -join ',') -- cannot judge"; return }
Ok "both runs printed all three scene lines"

                                                           
foreach ($k in $keys) {
  $a = $o.cases[$k]; $b = $n.cases[$k]
  if (($a.h1 -eq $b.h1) -and ($a.h2 -eq $b.h2)) {
    Ok ("{0}: surface byte-identical old vs new (h1={1} h2={2})" -f $k, $a.h1, $a.h2)
  } else {
    Bad ("{0}: PIXELS DIFFER old(h1={1} h2={2}) new(h1={3} h2={4})" -f $k, $a.h1, $a.h2, $b.h1, $b.h2)
  }
}

                                                                                           
foreach ($r in @(@{ n = 'old'; t = $o.cases }, @{ n = 'new'; t = $n.cases })) {
  $ds = ($r.t['base'].h1 -ne $r.t['small'].h1) -and ($r.t['base'].h2 -ne $r.t['small'].h2)
  $dl = ($r.t['base'].h1 -ne $r.t['light'].h1) -and ($r.t['base'].h2 -ne $r.t['light'].h2)
  if ($ds -and $dl) { Ok "$($r.n): base != small and base != light -> the digest is sensitive" }
  else { Bad "$($r.n): digest blind somewhere (small=$ds light=$dl) -> identity checks prove nothing" }
}

                                                                                            
foreach ($s in $keys) {
  $counts = @($o.cases[$s].cmdn, $n.cases[$s].cmdn)
  if (($counts | Select-Object -Unique).Count -eq 1) {
    Ok ("scene {0}: command count identical old vs new ({1} commands)" -f $s, $counts[0])
  } else { Bad ("scene {0}: command counts differ: {1}" -f $s, ($counts -join ',')) }
}

Write-Output ""
Write-Output "----"
Write-Output ("font-classic pass {0} / fail {1}" -f $pass, $fail)
Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
if ($fail -gt 0) { exit 1 }
exit 0
