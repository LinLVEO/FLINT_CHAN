                                                                                    
                                                                                          
                                                                                                   
 
                             
                                                                                  
                                                                                           
                                                                   
                                                                                   
                                                                                                      
                                                                                                       
                                                                                                      
                                                                                        
 
                                                                                                    
                                                                                            
                                                                                                     
                                                                                                 
                                                                                                      
                                                                                                       
                                                                                                    
                                                                                                       
                                                
 
                                  
                                                                                                
                                                                                               
                                                                                              
                                                                                          
                                                                                             
                                                                                              
                                                                  
 
        
                                                                             
                                                                                               
                                                                                       
                                                                                                  
                                                                                               
                                                                                             
                                                            
param(
  [string[]]$Samples = @('ctrl1.fl','comp1.fl','st1.fl','arr1.fl','api2.fl','dbgcond.fl'),
  [string]$BaselineExe = '',
  [string]$Objdump = 'E:\mingw64\bin\objdump.exe',
  [string]$Addr2line = 'E:\mingw64\bin\addr2line.exe'
)
$ErrorActionPreference = 'Continue'
$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$flint = Join-Path $root 'hlc.exe'
$tmp = Join-Path $root 'tmp\debug-gate'
New-Item -ItemType Directory -Force -Path $tmp | Out-Null

$pass = 0; $fail = 0
function Ok($m) { Write-Host "  OK   $m"; $script:pass++ }
function Bad($m) { Write-Host "  FAIL $m"; $script:fail++ }

                                                                                
function Get-SecInfo($exe) {
  $b = [IO.File]::ReadAllBytes($exe)
  $lf = [BitConverter]::ToUInt32($b, 0x3C)
  $coff = $lf + 4
  $nsec = [BitConverter]::ToUInt16($b, $coff + 2)
  $optsz = [BitConverter]::ToUInt16($b, $coff + 16)
  $sec = $coff + 20 + $optsz
  $out = @()
  for ($i = 0; $i -lt $nsec; $i++) {
    $o = $sec + $i * 40
    $out += [pscustomobject]@{
      Name  = [Text.Encoding]::ASCII.GetString($b, $o, 8).TrimEnd([char]0)
      VA    = [BitConverter]::ToUInt32($b, $o + 12)
      Chars = [BitConverter]::ToUInt32($b, $o + 36)
    }
  }
  return $out
}

function Parse-DecodedLine($exe) {
  $out = & $Objdump --dwarf=decodedline $exe 2>$null
  $rows = @()
  foreach ($l in $out) {
    if ($l -match '^\s*(\S.*?)\s+(\d+)\s+0x([0-9a-fA-F]+)\s') {
      $rows += [pscustomobject]@{
        file = [IO.Path]::GetFileName($matches[1])
        line = [int]$matches[2]
        addr = [Convert]::ToUInt64($matches[3], 16)
      }
    }
  }
  return $rows
}

function Parse-Tsv($path) {
  $rows = @()
  foreach ($l in (Get-Content $path -Encoding UTF8)) {
    if ($l.StartsWith('#')) { continue }
    if ($l.StartsWith('src_file')) { continue }
    if ([string]::IsNullOrWhiteSpace($l)) { continue }
    $f = $l -split "`t"
    if ($f.Count -lt 7) { continue }
    $rows += [pscustomobject]@{
      file = [IO.Path]::GetFileName($f[0])
      line = [int]$f[1]
      addr = [Convert]::ToUInt64(($f[4] -replace '^0x', ''), 16)
      llen = [int]$f[6]
    }
  }
  return $rows
}

                                                                                      
                                                                                               
function Parse-Instructions($exe) {
  $ins = @()
  foreach ($l in (& $Objdump -d $exe 2>$null)) {
    if ($l -match '^\s*([0-9a-fA-F]+):\s+((?:[0-9a-fA-F]{2} )+)\s') {
      $bytes = ($matches[2].Trim() -split '\s+')
      $ins += [pscustomobject]@{
        addr = [Convert]::ToUInt64($matches[1], 16)
        len  = $bytes.Count
      }
    }
  }
  return $ins
}

                                                                                               
                                                                                                    
                                                                                                  
                                                                                                   
                                                              
                                                                                       
                                                                                          
                                                                                                

                                                            
function Get-TextSection($exe) {
  foreach ($l in (& $Objdump -h $exe 2>$null)) {
    if ($l -match '^\s*\d+\s+\.text\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s') {
      return [pscustomobject]@{
        Size = [Convert]::ToUInt64($matches[1], 16)
        VMA  = [Convert]::ToUInt64($matches[2], 16)
      }
    }
  }
  return $null
}

                                                                                                    
function Parse-Disasm($exe) {
  $rows = @()
  foreach ($l in (& $Objdump -d $exe 2>$null)) {
    if ($l -match '^\s*([0-9a-fA-F]+):\s+((?:[0-9a-fA-F]{2} )+)\s+([a-z][a-z0-9.]*)\s*(.*)$') {
      $rows += [pscustomobject]@{
        addr = [Convert]::ToUInt64($matches[1], 16)
        op   = $matches[3]
        arg  = $matches[4].Trim()
      }
    }
  }
  return $rows
}

                                                                                                
                                                                                                 
                                                                                      
function Get-SourceDecls($path, $func) {
  $txt = [IO.File]::ReadAllText($path)
  $typeRe = '(?:int_32|int_64|uint_8|uint_32|uint_64|int|char|double|struct\s+[A-Za-z_]\w*)'
  $sig = [regex]::Match($txt, '(?m)^\s*' + $typeRe + '\s*\*?\s*' + [regex]::Escape($func) + '\s*\(([^)]*)\)\s*\{')
  if (-not $sig.Success) { return $null }
  $bodyStart = $sig.Index + $sig.Length - 1
  $depth = 0; $end = -1
  for ($i = $bodyStart; $i -lt $txt.Length; $i++) {
    $ch = $txt[$i]
    if ($ch -eq '{') { $depth++ }
    elseif ($ch -eq '}') { $depth--; if ($depth -eq 0) { $end = $i; break } }
  }
  if ($end -lt 0) { return $null }
  $body = $txt.Substring($bodyStart, $end - $bodyStart + 1)
  $names = @()
  $params = $sig.Groups[1].Value
  if (-not [string]::IsNullOrWhiteSpace($params)) {
    foreach ($pdec in ($params -split ',')) {
      $pm = [regex]::Match($pdec, $typeRe + '\s*\*{0,2}\s*([A-Za-z_]\w*)')
      if ($pm.Success) { $names += $pm.Groups[1].Value }
    }
  }
  foreach ($m in [regex]::Matches($body, '(?m)(?:^|[({;,])\s*' + $typeRe + '\s*(\*{0,2})\s*([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*(?:=|;|,|\))')) {
    $names += $m.Groups[2].Value
  }
  return @($names)
}

                                                                                             
function Get-SourceFuncNames($path) {
  $txt = [IO.File]::ReadAllText($path)
  $typeRe = '(?:void|int_32|int_64|uint_8|uint_32|uint_64|int|char|double|struct\s+[A-Za-z_]\w*)'
  $out = @()
  foreach ($m in [regex]::Matches($txt, '(?m)^\s*' + $typeRe + '\s*\*?\s*([A-Za-z_]\w*)\s*\([^)]*\)\s*\{')) {
    $out += $m.Groups[1].Value
  }
  return @($out)
}

Push-Location $root
foreach ($s in $Samples) {
  $src = Join-Path $root "test\samples\$s"
  if (-not (Test-Path $src)) { Bad "$s (sample missing)"; continue }
  $plain = Join-Path $tmp "p_$s.exe"
  $dbg   = Join-Path $tmp "d_$s.exe"
  $tsv   = "$dbg.tsv"
  $map   = "$dbg.dbg.json"
  Remove-Item $plain, $dbg, $tsv, $map, "$plain.dbg.json" -ErrorAction SilentlyContinue

  & $flint $src -o $plain *>$null
  & $flint -debug $src -o $dbg *>$null
  if (-not (Test-Path $dbg)) { Bad "$s : -debug compile produced no exe"; continue }
  if (-not (Test-Path $tsv)) { Bad "$s : no TSV written"; continue }

  $od = Parse-DecodedLine $dbg
  $tv = Parse-Tsv $tsv
  if ($tv.Count -eq 0) { Bad "$s : TSV has no rows"; continue }

                                                                     
  $mismatch = 0
  if ($od.Count -ne $tv.Count) { $mismatch++ }
  $n = [Math]::Min($od.Count, $tv.Count)
  for ($i = 0; $i -lt $n; $i++) {
    if ($od[$i].addr -ne $tv[$i].addr -or $od[$i].line -ne $tv[$i].line -or $od[$i].file -ne $tv[$i].file) { $mismatch++ }
  }
  if ($mismatch -eq 0) { Ok "$s : objdump rows == TSV rows ($($tv.Count) rows, address+line+file)" }
  else { Bad "$s : objdump/TSV mismatch (objdump=$($od.Count) tsv=$($tv.Count) bad=$mismatch)" }

                                                      
  $bad = 0
  foreach ($r in $tv) {
    $hex = '0x{0:X}' -f $r.addr
    $a = & $Addr2line -f -C -e $dbg $hex 2>$null
    $loc = ($a | Select-Object -Last 1)
    if ($loc -notmatch ":(\d+)$" -or [int]$matches[1] -ne $r.line) { $bad++ }
  }
  if ($bad -eq 0) { Ok "$s : addr2line resolved all $($tv.Count) addresses to the recorded line" }
  else { Bad "$s : addr2line disagreed on $bad of $($tv.Count) addresses" }

                                                                                        
                                                                                     
  $ins = Parse-Instructions $dbg
  $splits = 0
  foreach ($r in $tv) {
    $end = $r.addr + $r.llen
    $cover = 0
    foreach ($i in $ins) {
      if ($i.addr -ge $r.addr -and $i.addr -lt $end) { $cover += $i.len }
    }
    if ($cover -ne $r.llen) { $splits++ }
  }
  if ($splits -eq 0) { Ok "$s : every TSV byte range is exactly whole instructions (vs objdump -d)" }
  else { Bad "$s : $splits TSV byte range(s) do not align with instruction boundaries" }

                                              
  $e1 = $null; $e2 = $null
  if (Test-Path $plain) {
    $p1 = Start-Process -FilePath $plain -PassThru -WindowStyle Hidden
    if ($p1.WaitForExit(8000)) { $e1 = $p1.ExitCode } else { try { $p1.Kill() } catch {}; $e1 = 'timeout' }
  }
  $p2 = Start-Process -FilePath $dbg -PassThru -WindowStyle Hidden
  if ($p2.WaitForExit(8000)) { $e2 = $p2.ExitCode } else { try { $p2.Kill() } catch {}; $e2 = 'timeout' }
  if ("$e1" -eq "$e2") { Ok "$s : exit code unchanged with -debug (both $e2)" }
  else { Bad "$s : exit differs plain=$e1 debug=$e2" }

                                                         
                                                     
  $stExe = Join-Path $tmp "s_$s.exe"
  Remove-Item $stExe -ErrorAction SilentlyContinue
  $stOut = (& $flint -debug -stats $src -o $stExe 2>&1) | Out-String
  $mrg = [regex]::Match($stOut, '寄存器槽\s*(\d+)')
  if (-not $mrg.Success) { Bad "$s : -debug -stats did not print the register-slot count" }
  elseif ([int]$mrg.Groups[1].Value -ne 0) { Bad "$s : -debug still keeps $($mrg.Groups[1].Value) register slot(s) (a debugger would read stale frame slots)" }
  else { Ok "$s : -debug disables register residency (0 register slots)" }
  Remove-Item $stExe -ErrorAction SilentlyContinue
                                                                                      
                                                                                                         
                                                                                                         
                                                                                                 
                                                                            
                                            
                                                 
                                                                                                       
                                                                                                  
                                                                                                      
                                                                                                  
                                                                                                       
                                                                                             
                                                                                                     
                                                                                                       
                                                                                                     
                                                                                                       
                                                                                                         
  if ($BaselineExe -and (Test-Path $BaselineExe)) {
    $base = Join-Path $tmp "b_$s.exe"
    Remove-Item $base -ErrorAction SilentlyContinue
    & $BaselineExe $src -o $base *>$null
    if ((Test-Path $base) -and (Test-Path $plain)) {
      $sn = Get-SecInfo $plain
      $longNames = @($sn | Where-Object { $_.Name -like '/*' })
      if ($longNames.Count -eq 0) { Ok "$s : -debug OFF emits no long-named (debug) section" }
      else { Bad "$s : -debug OFF still emits $($longNames.Count) long-named section(s)" }
      $sb = Get-SecInfo $base
      $sbLoaded = @($sb | Where-Object { $_.Name -notlike '/*' })
      $vaOk = $true
      foreach ($x in $sbLoaded) {
        if ($x.Chars -band 0x02000000) { continue }
        $y = $sn | Where-Object { $_.Name -eq $x.Name }
        if (-not $y -or $y.VA -ne $x.VA) { $vaOk = $false }
      }
      if ($vaOk) { Ok "$s : loaded sections keep their VA vs baseline" } else { Bad "$s : a loaded section moved" }
      $setNew = (@($sn | ForEach-Object { $_.Name }) | Sort-Object) -join ','
      $setOld = (@($sbLoaded | ForEach-Object { $_.Name }) | Sort-Object) -join ','
      if ($setNew -eq $setOld) { Ok "$s : loaded section set unchanged vs baseline ($setNew)" }
      else { Bad "$s : loaded section set changed new=$setNew base=$setOld" }
                                                                                                  
      $bn = [IO.File]::ReadAllBytes($plain); $bo = [IO.File]::ReadAllBytes($base)
      $dcNew = [BitConverter]::ToUInt16($bn, 0x9E); $dcOld = [BitConverter]::ToUInt16($bo, 0x9E)
      if ($dcNew -eq 0x0160) { Ok "$s : product declares the ASLR form (dllchars=0x0160)" }
      else { Bad "$s : dllchars is 0x$('{0:X4}' -f $dcNew), expected 0x0160" }
      if ($dcOld -ne $dcNew) { Ok "$s : baseline differs exactly there (baseline dllchars=0x$('{0:X4}' -f $dcOld))" }
      else { Bad "$s : baseline has the same DllCharacteristics (0x$('{0:X4}' -f $dcOld)) -- wrong baseline exe?" }
      $pb = Start-Process -FilePath $base -PassThru -WindowStyle Hidden
      if ($pb.WaitForExit(8000)) { $eb = $pb.ExitCode } else { try { $pb.Kill() } catch {}; $eb = 'timeout' }
      if ("$eb" -eq "$e1") { Ok "$s : baseline product exits the same ($eb)" }
      else { Bad "$s : baseline exit differs base=$eb plain=$e1" }
    }
  }

                                                                                     
                                                                                    
                                                                                 
  $j = $null
  $mapOk = $false
  if (-not (Test-Path $map)) {
    Bad "$s : [8.1] -debug wrote no .dbg.json beside the product"
  } else {
    try {
      $j = (Get-Content $map -Raw -Encoding UTF8) | ConvertFrom-Json
      $mapOk = $true
    } catch {
      Bad "$s : [8.1] .dbg.json is not valid JSON -- $($_.Exception.Message)"
    }
  }

  if ($mapOk) {
    $funcs = @($j.functions)

                                                       
    if ($j.version -eq 1 -and $funcs.Count -gt 0) {
      Ok "$s : dbg.json v1, $($funcs.Count) function(s)"
    } else {
      Bad "$s : [8.1] dbg.json version=$($j.version) functions=$($funcs.Count)"
    }

                                                                                                 
                                                                                      
    $ts = Get-TextSection $dbg
    $addrBad = 0
    if (-not $ts) { $addrBad++ }
    else {
      if ([uint64]$j.text.rva -ne [uint64]($ts.VMA - 0x140000000)) { $addrBad++ }
      $prev = [uint64]0
      foreach ($f in $funcs) {
        $st = [uint64]$f.start; $en = [uint64]$f.end
        if ($st -ge $en) { $addrBad++ }
        if ($st -lt $ts.VMA -or $en -gt ($ts.VMA + $ts.Size)) { $addrBad++ }
        if ($st -lt $prev) { $addrBad++ }
        $prev = $st
                                                                      
        if ([uint64]$f.frame.prologue.start -ne $st -or [int]$f.frame.prologue.len -le 0) { $addrBad++ }
        if ([uint64]$f.frame.epilogue.start -lt $st -or
            ([uint64]$f.frame.epilogue.start + [uint64]$f.frame.epilogue.len) -gt $en) { $addrBad++ }
      }
    }
    if ($addrBad -eq 0) {
      Ok "$s : every function range lies inside .text and ascends (vs objdump -h); prologue/epilogue inside"
    } else {
      Bad "$s : [8.2] $addrBad address/window problem(s) (text VMA=0x$('{0:X}' -f $ts.VMA) size=0x$('{0:X}' -f $ts.Size))"
    }

                                                                                              
                                                                                                       
                                                                                                    
    $dis = Parse-Disasm $dbg
    $frameBad = 0
    foreach ($f in $funcs) {
      $st = [uint64]$f.start
                                                                                                     
                                                                                                     
                                                                                 
      $win = $st + [uint64]$f.frame.prologue.len
      $sum = [uint64]0; $found = 0
      foreach ($i in $dis) {
        if ($i.addr -lt $st -or $i.addr -ge $win) { continue }
        if ($i.op -eq 'sub' -and $i.arg -match '^\$0x([0-9a-fA-F]+),%rsp$') {
          $sum += [Convert]::ToUInt64($matches[1], 16); $found++
        }
      }
      if ($found -eq 0) {
        if ([int]$f.frame.size -ne 0) { $frameBad++ }
      } elseif ([uint64]$sum -ne [uint64]$f.frame.size) {
        $frameBad++
      }
    }
    if ($frameBad -eq 0) { Ok "$s : frame.size matches objdump's sub rsp immediate (sum over multi-page prologues)" }
    else { Bad "$s : [8.3] $frameBad function(s) disagree with objdump on the stack-allocation immediate" }

                                                                                        
    $regBad = 0
    foreach ($f in $funcs) {
      $st = [uint64]$f.start
      $win = $st + [uint64]$f.frame.prologue.len
      $seen = @()
      foreach ($i in $dis) {
        if ($i.addr -lt $st -or $i.addr -ge $win) { continue }
        if ($i.op -eq 'push' -and $i.arg -match '^%(rbx|r12|r13|r14|r15)$') { $seen += $matches[1] }
      }
      $declared = @($f.frame.savedRegs | ForEach-Object { "$_" })
      if (($seen -join ',') -ne ($declared -join ',')) { $regBad++ }
      if ([int]$f.frame.pushBytes -ne 8 * $seen.Count) { $regBad++ }
    }
    if ($regBad -eq 0) { Ok "$s : frame.savedRegs + pushBytes match objdump's callee-saved push sequence" }
    else { Bad "$s : [8.4] $regBad saved-register mismatch(es) vs objdump" }

                                                                                                     
    $srcFuncs = Get-SourceFuncNames $src
    $declBad = 0
    if ($srcFuncs.Count -eq 0) { $declBad++ }
    foreach ($fn in $srcFuncs) {
      $jf = @($funcs | Where-Object { $_.name -eq $fn })
      if ($jf.Count -ne 1) { $declBad++; continue }
      $decl = Get-SourceDecls $src $fn
      if ($null -eq $decl) { $declBad++; continue }
      $jnames = @($jf[0].vars | ForEach-Object { "$($_.name)" })
      if ($decl.Count -ne $jnames.Count) { $declBad++; continue }
      $a = (($decl | Sort-Object -Unique) -join ',')
      $b = (($jnames | Sort-Object -Unique) -join ',')
      if ($a -ne $b) { $declBad++ }
    }
    if ($declBad -eq 0) {
      $tot = 0
      foreach ($fn in $srcFuncs) { $tot += @(@($funcs | Where-Object { $_.name -eq $fn })[0].vars).Count }
      Ok "$s : var count + name set match the source scan ($($srcFuncs.Count) function(s), $tot var(s))"
    } else {
      Bad "$s : [8.5] $declBad function(s) disagree with the source declaration scan"
    }

                                                                      
                                                                             
                                                   
    $slotBad = 0
    foreach ($f in $funcs) {
      $seen = @{}
      foreach ($v in @($f.vars)) {
        $sl = [int]$v.slot
        if ($sl -lt (-[int]$f.frame.size) -or $sl -ge 0) { $slotBad++ }
        if ($seen.ContainsKey($sl)) { $slotBad++ } else { $seen[$sl] = 1 }
      }
    }
    if ($slotBad -eq 0) { Ok "$s : every slot is inside the frame (-size..-1) and unique per function" }
    else { Bad "$s : [8.6] $slotBad slot problem(s) (out of frame or duplicated)" }

                                                                                               
    $tyBad = 0
    $tyRe = '^(?:struct\s+[A-Za-z_]\w*|int_32|int_64|uint_8|uint_32|uint_64|int|char|double)(?:\[[0-9]+\]|\*)?$'
    foreach ($f in $funcs) {
      foreach ($v in @($f.vars)) {
        if ("$($v.type)" -notmatch $tyRe) { $tyBad++ }
        if (@('local', 'param', 'aggregate') -notcontains "$($v.kind)") { $tyBad++ }
        if ([int]$v.line -lt 1) { $tyBad++ }
      }
    }
    if ($tyBad -eq 0) { Ok "$s : every variable type/kind/line is well-formed" }
    else { Bad "$s : [8.7] $tyBad malformed type/kind/line field(s)" }

                                                                                               
    $h1 = (Get-FileHash -Algorithm SHA256 -Path $map).Hash
    & $flint -debug $src -o $dbg *>$null
    $h2 = (Get-FileHash -Algorithm SHA256 -Path $map).Hash
    if ($h1 -eq $h2 -and (Test-Path $map)) {
      Ok "$s : dbg.json is deterministic (SHA256 $($h1.Substring(0, 16))...)"
    } else {
      Bad "$s : [8.8] recompiling produced a different dbg.json ($h1 vs $h2)"
    }

                                                                                  
    if (Test-Path "$plain.dbg.json") {
      Bad "$s : [8.9] -debug OFF still wrote a .dbg.json"
    } else {
      Ok "$s : -debug OFF writes no .dbg.json"
    }
  }
}
Pop-Location

                                                                                                  
                                                                                                      
                                                                                      
$condSrc = Join-Path $root 'test\samples\dbgcond.fl'
if (-not (Test-Path $condSrc)) {
  Bad 'condition attribution: sample test\samples\dbgcond.fl is missing'
} else {
  $d6 = Join-Path $tmp 'd_dbgcond.exe'
  Remove-Item $d6, "$d6.tsv" -ErrorAction SilentlyContinue
  & $flint -debug $condSrc -o $d6 *>$null
  if (-not (Test-Path $d6)) {
    Bad 'condition attribution: -debug compile produced no exe'
  } else {
                                                                                                        
    $exp = @()
    $n = 0
    foreach ($l in (Get-Content $condSrc -Encoding UTF8)) {
      $n++
      if ($l -match '^\s*(if|while|for)\s*\(') { $exp += $n }
    }
                                                                                                    
    $got = @()
    foreach ($l in (& $Objdump -d $d6 2>$null)) {
                                                                    
                                                                           
      if ($l -match '^\s*([0-9a-fA-F]+):\s+(?:[0-9a-fA-F]{2} )+\s*cmp[lwq]?\s') {
        $a = [Convert]::ToUInt64($matches[1], 16)
        $loc = (& $Addr2line -f -C -e $d6 ('0x{0:X}' -f $a) 2>$null | Select-Object -Last 1)
        if ($loc -match ':(\d+)$') { $got += [int]$matches[1] }
      }
    }
    if ($exp.Count -eq 0) {
      Bad 'condition attribution: no control statement found in dbgcond.fl (sample changed?)'
    } else {
                                                                
                                                             
                                                          
                                   
                                                                  
                                                                 
      $e = (($exp | Sort-Object -Unique) -join ',')
      $g = (($got | Sort-Object -Unique) -join ',')
      if ($e -eq $g) { Ok "dbgcond.fl : every condition cmp resolves to its own line (lines $g)" }
      else { Bad "dbgcond.fl : condition line mismatch -- expected=[$e] addr2line=[$g]" }
    }
  }
}

Write-Host '----'
Write-Host "passed $pass / failed $fail"
if ($fail -gt 0) { exit 1 }
exit 0
