                                                                                                
                                                             
 
                                                                                                   
                                                                                              
                                                                                              
 
                                                            
                                                                                                 
                                                              
                                                                                                   
                                                                              
                                                                                                   
                                                                                          
                                                                                                  
                                                                   
 
                      
                                                                                                   
                                                             
                                                                                                   
                                                                                                 
                                                                                                     
                                                                                                  
                                                                                                    
                                                                                                  
                                                                                                     
                                                                                              
                                                    
                                                                                                 
                                                                                                    
                                                                                                 
                                                                                                    
                                                                                                    
                                                                                                
                                                                     
                                                                                                        
                                                                                                     
                                                                                                 
                                                                                             
                                                                                                       
                                                                     
 
        
                                                                            
                                                                         
                                                                                     
 
                                                                                                     
 
                                                                                                   
                                                                                                      
                                                                                                    
                                                                                                      
                                                                                                      
                                                                                                       
                                                                                                       
                                                                                                      
                                                                        
                                                                                                  
                                                                                                      
                                                               

param(
  [int]$TimeoutSec = 120,
  [int]$FlintRuns = 2,
  [int]$RunRetries = 1,
  [switch]$KeepWork
)

$ErrorActionPreference = 'Continue'
$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$flint   = Join-Path $root 'hlc.exe'
$boot    = Join-Path $root 'boot\b1_emit.exe'
$appSrc  = Join-Path $root 'apps\m2_float\main.fl'
$appDir  = Split-Path $appSrc -Parent
$work    = Join-Path $root 'tmp\loopcheck'
$scDir   = Join-Path $root 'tmp\row-probe\selfcheck'
$dumpPath = Join-Path $root 'tmp\row-probe\rows-dump.txt'
$bootOut = Join-Path $appDir 'main.exe'                                                          

$script:pass = 0
$script:total = 0
function Ok([string]$m)   { Write-Host "ok   $m"; $script:pass++; $script:total++ }
function Bad([string]$m)  { Write-Host "FAIL $m"; $script:total++ }
function Info([string]$m) { Write-Host "     $m" }

                                                                         
Write-Host '===== loop-verify: real application, both compilers, byte-compared dumps ====='
foreach ($p in @($flint, $boot, $appSrc)) {
  if (-not (Test-Path -LiteralPath $p)) { Write-Host "FAIL missing input: $p"; exit 2 }
}
Info ("hlc.exe   " + (Get-Item -LiteralPath $flint).LastWriteTime.ToString('yyyy-MM-dd HH:mm:ss') +
      "  sha256=" + (Get-FileHash -LiteralPath $flint -Algorithm SHA256).Hash.Substring(0, 16))
Info ("b1_emit.exe " + (Get-Item -LiteralPath $boot).LastWriteTime.ToString('yyyy-MM-dd HH:mm:ss') +
      "  sha256=" + (Get-FileHash -LiteralPath $boot -Algorithm SHA256).Hash.Substring(0, 16))
Info ("app source  " + $appSrc + "  (" + (Get-Item -LiteralPath $appSrc).Length + " bytes)")
Info ("boot product goes to " + $bootOut + " (deleted again at the end)")

New-Item -ItemType Directory -Force -Path $work | Out-Null
Get-ChildItem -LiteralPath $work -Force -ErrorAction SilentlyContinue | Remove-Item -Recurse -Force -ErrorAction SilentlyContinue

                                                                                             
foreach ($f in @('HwBridge.dll', 'config.json')) {
  $src = Join-Path $appDir $f
  if (-not (Test-Path -LiteralPath $src)) { Write-Host "FAIL missing $f in $appDir"; exit 2 }
  Copy-Item -LiteralPath $src -Destination (Join-Path $work $f) -Force
}

                                                                                      
$madeScDir = $false
if (-not (Test-Path -LiteralPath $scDir)) { New-Item -ItemType Directory -Force -Path $scDir | Out-Null; $madeScDir = $true }
$madeDumpOn = $false; $madeDemoOn = $false
if (-not (Test-Path -LiteralPath (Join-Path $scDir 'dump.on'))) {
  Set-Content -LiteralPath (Join-Path $scDir 'dump.on') -Value 'on' -Encoding ASCII; $madeDumpOn = $true
}
if (-not (Test-Path -LiteralPath (Join-Path $scDir 'demo.on'))) {
  Set-Content -LiteralPath (Join-Path $scDir 'demo.on') -Value 'on' -Encoding ASCII; $madeDemoOn = $true
}
Info ("self-check switches: dump.on=" + (-not $madeDumpOn) + " existed, demo.on=" + (-not $madeDemoOn) + " existed (created ones are removed again)")

$hadBootOut = Test-Path -LiteralPath $bootOut
if ($hadBootOut) { Copy-Item -LiteralPath $bootOut -Destination (Join-Path $work 'main.exe.preexisting') -Force }

                                                                          
function Clear-Aslr([string]$path) {
  $b = [IO.File]::ReadAllBytes($path)
  if ($b.Length -lt 0x100) { throw "file too small: $path" }
  $lf = [BitConverter]::ToInt32($b, 0x3C)                    
  $opt = $lf + 24                                                        
  $dcOff = $opt + 0x46                                                                         
  $dcOld = [BitConverter]::ToUInt16($b, $dcOff)
  $dcNew = $dcOld -band (-bnot 0x60)                                                                 
  $b[$dcOff] = [byte]($dcNew -band 0xFF)
  $b[$dcOff + 1] = [byte](($dcNew -shr 8) -band 0xFF)
  [IO.File]::WriteAllBytes($path, $b)
  return [pscustomobject]@{ Off = $dcOff; Old = $dcOld; New = $dcNew }
}

$gbk = [Text.Encoding]::GetEncoding(936)
function Get-MaskedBytes([string]$path) {
  $t = $gbk.GetString([IO.File]::ReadAllBytes($path))
  $t = [regex]::Replace($t, 'tick=\d+', 'tick=<T>')
                                                                                              
                                                                                                  
                                                                                             
                                                                                                
                                                                                            
                                                                                  
  $t = [regex]::Replace($t, '(?m)^dp=(\S+)(\s+v=)(\S+)(\s+p=)\S+', 'dp=<S>${2}${3}${4}<P>')
  $t = [regex]::Replace($t, '(DISK\|)\d+(%\|)', '${1}<D>${2}')
  $t = [regex]::Replace($t, '(?m)^(\s*)d=(\d+)\s+u=(\d+)', '${1}d=<N> u=<N>')
  return ,$gbk.GetBytes($t)
}

function Compare-Masked([string]$pa, [string]$pb, [string]$label) {
  $a = Get-MaskedBytes $pa; $b = Get-MaskedBytes $pb
  if ($a.Length -ne $b.Length) {
    Bad ("$label : masked length differs (" + $a.Length + " vs " + $b.Length + ")")
    $la = $gbk.GetString($a).Split("`n"); $lb = $gbk.GetString($b).Split("`n")
    Compare-Object $la $lb | ForEach-Object { Info ("diff: " + $_.SideIndicator + " " + $_.InputObject) }
    return $false
  }
  for ($i = 0; $i -lt $a.Length; $i++) {
    if ($a[$i] -ne $b[$i]) {
      Bad ("$label : masked bytes differ at offset $i (" + $a[$i] + " vs " + $b[$i] + ")")
      $la = $gbk.GetString($a).Split("`n"); $lb = $gbk.GetString($b).Split("`n")
      Compare-Object $la $lb | ForEach-Object { Info ("diff: " + $_.SideIndicator + " " + $_.InputObject) }
      return $false
    }
  }
  Ok ("$label : " + $a.Length + " bytes byte-identical after masking")
  return $true
}

                                                                                                    
                                                                                                 
                                                                                                    
                                                                                                  
                                                                                            
                                                                                                    
                                                                                                  
                                                                                                   
                                              
function Invoke-ProductOnce([string]$exe, [string]$tag) {
  Remove-Item -LiteralPath $dumpPath -Force -ErrorAction SilentlyContinue
  $pidFile = Join-Path $work ("app-" + $tag + ".pid")
  $appOut  = Join-Path $work ("app-" + $tag + ".out.log")
  $appErr  = Join-Path $work ("app-" + $tag + ".err.log")
  Remove-Item -LiteralPath $pidFile, $appOut, $appErr -Force -ErrorAction SilentlyContinue
  $gate = Join-Path $root 'tools\silent-gate.ps1'
  $wrap = Start-Process -FilePath 'powershell.exe' -WindowStyle Hidden -PassThru -ArgumentList @(
    '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $gate,
    '-Exe', $exe, '-WorkDir', $work, '-OutFile', $appOut, '-ErrFile', $appErr,
    '-PidFile', $pidFile, '-TimeoutSec', ([int]$TimeoutSec + 30))
  $sw = [Diagnostics.Stopwatch]::StartNew()
  $seen = $false
  while ($sw.Elapsed.TotalSeconds -lt $TimeoutSec) {
    Start-Sleep -Milliseconds 200
    if (Test-Path -LiteralPath $dumpPath) {
      $l1 = (Get-Item -LiteralPath $dumpPath).Length
      Start-Sleep -Milliseconds 300
      $l2 = (Get-Item -LiteralPath $dumpPath).Length
      if ($l1 -gt 0 -and $l1 -eq $l2) { $seen = $true; break }
    }
  }
  $sw.Stop()
  $appPid = 0
  if (Test-Path -LiteralPath $pidFile) {
    try { $appPid = [int]((Get-Content -LiteralPath $pidFile -Raw).Trim()) } catch { $appPid = 0 }
  }
  $code = $null
  if ($appPid -gt 0) {
    Stop-Process -Id $appPid -Force -ErrorAction SilentlyContinue
    $code = 'stopped-after-dump'
    if (-not $wrap.HasExited) { if (-not $wrap.WaitForExit(20000)) { try { $wrap.Kill() } catch {} } }
  } else {
    if (-not $wrap.WaitForExit(20000)) { try { $wrap.Kill() } catch {} }
    if ($wrap.HasExited) { $code = $wrap.ExitCode }
  }
  $rc = if ($null -eq $code) { 'n/a' } else { "$code" }
  if (-not $seen) { return $null }
  $dst = Join-Path $work ("dump-$tag.txt")
  Copy-Item -LiteralPath $dumpPath -Destination $dst -Force
  return [pscustomobject]@{ Path = $dst; Sec = [Math]::Round($sw.Elapsed.TotalSeconds, 1); Exit = $rc }
}

                                                                                                      
                                                                                                     
                                                                                                       
                                                                                                     
                                                                                 
function Invoke-Product([string]$exe, [string]$tag) {
  $attempt = 0
  $secs = @()
  while ($attempt -le $RunRetries) {
    $attempt = $attempt + 1
    $r = Invoke-ProductOnce $exe $tag
    if ($r) {
      if ($attempt -gt 1) { Info ("$tag : got a stable dump on attempt $attempt (earlier attempts used " + ($secs -join '+') + " s)") }
      Ok ("$tag : dump written in " + $r.Sec + " s, " + (Get-Item -LiteralPath $r.Path).Length + " bytes, exit=" + $r.Exit)
      return $r.Path
    }
    $secs += $TimeoutSec
    Info ("$tag : attempt $attempt saw no stable dump within " + $TimeoutSec + " s -- retrying ($dumpPath)")
    Remove-Item -LiteralPath $dumpPath -Force -ErrorAction SilentlyContinue
  }
  Bad ("$tag : " + ($attempt) + " attempts (" + $TimeoutSec + " s each) saw no stable dump -- the product really never wrote it, or it hangs")
  return $null
}

                                                                                        
Push-Location $root
$flintExe = Join-Path $work 'app_hlc.exe'
& $flint $appSrc -o $flintExe 2>&1 | Out-Null
$cFlint = $LASTEXITCODE
if ($cFlint -eq 0 -and (Test-Path -LiteralPath $flintExe)) { Ok "flint compiled the app (exit=0)" }
else { Bad "flint could not compile the app (exit=$cFlint)" }

& $boot $appSrc 2>&1 | Out-Null
$cBoot = $LASTEXITCODE
Pop-Location
$bootExe = Join-Path $work 'app_boot.exe'
if ($cBoot -eq 0 -and (Test-Path -LiteralPath $bootOut)) {
  Copy-Item -LiteralPath $bootOut -Destination $bootExe -Force
  Ok ("boot compiled the app (exit=0), product " + (Get-Item -LiteralPath $bootExe).Length + " bytes")
} else {
  Bad "boot could not compile the app (exit=$cBoot, product present: $(Test-Path -LiteralPath $bootOut))"
}

try {
                                                                          
  $anyRan = $true
  if (Test-Path -LiteralPath $flintExe) {
    $r = Clear-Aslr $flintExe
    Info ("flint product DllCharacteristics 0x{0:X4} -> 0x{1:X4} (offset 0x{2:X})" -f $r.Old, $r.New, $r.Off)
    $script:total++
    if (($r.Old -band 0x60) -eq 0x60) { $script:pass++; Write-Host 'ok   flint product declared the ASLR form before the patch' }
    else { Write-Host ("FAIL flint product did not declare DYNAMIC_BASE|HIGH_ENTROPY_VA (0x{0:X4}) -- wrong product?" -f $r.Old) }
  } else { $anyRan = $false }
  if (Test-Path -LiteralPath $bootExe) {
    $r = Clear-Aslr $bootExe
    Info ("boot  product DllCharacteristics 0x{0:X4} -> 0x{1:X4} (offset 0x{2:X})" -f $r.Old, $r.New, $r.Off)
    $script:total++
    if (($r.Old -band 0x60) -eq 0x60) { $script:pass++; Write-Host 'ok   boot product declared the ASLR form before the patch' }
    else { Write-Host ("FAIL boot product did not declare DYNAMIC_BASE|HIGH_ENTROPY_VA (0x{0:X4}) -- wrong product?" -f $r.Old) }
  } else { $anyRan = $false }

                                                                    
  if ($anyRan) {
    $flintDumps = @()
    for ($i = 1; $i -le $FlintRuns; $i++) {
      $d = Invoke-Product $flintExe ("flint" + $i)
      if ($d) { $flintDumps += $d }
    }
    $bootDump = Invoke-Product $bootExe 'boot1'

    if ($flintDumps.Count -ge 2) {
                                                                                               
                                                                                                 
      Compare-Masked $flintDumps[0] $flintDumps[1] 'mask self-check (flint run1 vs run2)' | Out-Null
    } else {
      Info 'mask self-check skipped (only one flint run)'
    }
    if ($flintDumps.Count -ge 1 -and $bootDump) {
      Compare-Masked $flintDumps[0] $bootDump 'CRITERION boot vs flint' | Out-Null
    }
  } else {
    Bad 'nothing to run (a product is missing)'
  }
}
finally {
                                                                                           
  if ($madeDumpOn) { Remove-Item -LiteralPath (Join-Path $scDir 'dump.on') -Force -ErrorAction SilentlyContinue }
  if ($madeDemoOn) { Remove-Item -LiteralPath (Join-Path $scDir 'demo.on') -Force -ErrorAction SilentlyContinue }
  if ($madeScDir -and (Test-Path -LiteralPath $scDir)) {
    if (@(Get-ChildItem -LiteralPath $scDir -Force).Count -eq 0) { Remove-Item -LiteralPath $scDir -Force -ErrorAction SilentlyContinue }
  }
  Remove-Item -LiteralPath $bootOut -Force -ErrorAction SilentlyContinue
  if ($hadBootOut -and (Test-Path -LiteralPath (Join-Path $work 'main.exe.preexisting'))) {
    Copy-Item -LiteralPath (Join-Path $work 'main.exe.preexisting') -Destination $bootOut -Force
    Info 'restored the pre-existing apps\m2_float\main.exe'
  }
  if (-not $KeepWork) {
                                                                              
    Remove-Item -LiteralPath (Join-Path $work 'HwBridge.dll') -Force -ErrorAction SilentlyContinue
  }
  Info ("scratch: $work")
}

Write-Host ''
Write-Host '================ loop-verify summary ================'
Write-Host ("real-app smoke + dump byte compare: passed " + $script:pass + " / " + $script:total + " checks")
if ($script:pass -eq $script:total -and $script:total -gt 0) { exit 0 } else { exit 1 }
