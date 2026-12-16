                                                      
                                       
 
                                                     
                                                                      
                                                               
                                              
 
           
                                                            
                                                            
                                                   
                                                                 
                                                                         
                                                                                   
 
                   
                                                            
                                          
                                     
 
                                  
                                                                
                                                                      
param(
  [switch]$WriteBaseline,
  [string]$Only = "",
  [int]$TimeoutSec = 15,
  [int]$CompileTimeoutSec = 20,
  [string]$Baseline = "",
  [int]$MaxShow = 40
)
$ErrorActionPreference = 'Continue'
                                                                                  
                                             
if (-not $PSScriptRoot) { $PSScriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path }
if (-not $PSScriptRoot) { throw '差分门: 拿不到脚本所在目录（$PSScriptRoot 为空）' }
$root    = Split-Path $PSScriptRoot -Parent                        
$samples = Join-Path $PSScriptRoot 'samples'
$bootDir = Join-Path $root 'boot'
$flint   = Join-Path $root 'hlc.exe'
$boot    = Join-Path $bootDir 'b1_emit.exe'
                                                       
                                                                   
                                                    
                                                                    
$outDir  = Join-Path $PSScriptRoot 'tmp\diffgate'
if (-not $Baseline) { $Baseline = Join-Path $PSScriptRoot '差分门-baseline.txt' }

                                                           
$SKIP = @('demo1','m1_float','m2_float','ui_seg','ui_text','ui_widgets','stack1','stack2','console1','print1')
                                                           
                                                                               
                                                                
                        
                                                                       
                                                      
                                                                               
                                                                   
                                                         
$NONDET = @('sys_probe', 'msr_probe', 'rapl_probe', 'temp_probe')

                                                                      
                                                           
                                                             
Remove-Item $outDir -Recurse -Force -ErrorAction SilentlyContinue
$work = Join-Path $outDir 'samples'
New-Item -ItemType Directory -Path $work -Force | Out-Null
Copy-Item (Join-Path $samples '*') $work -Recurse -Force
New-Item -ItemType Directory -Path (Join-Path $outDir 'f') -Force | Out-Null
                                                               
                                                                                  
                                                                                                       
$libLink = Join-Path $root 'test\tmp\lib'
if (-not (Test-Path $libLink)) {
  New-Item -ItemType Directory -Path (Split-Path $libLink -Parent) -Force | Out-Null
  cmd /c mklink /J "$libLink" "$root\lib" | Out-Null
}

                                                                            
                                                                                   
                                                                                   
                                                                       
                                                                     
                                                                                     
                                                                     
                                                                      
                                                                           
                                                         
function Run-WithTimeout([string]$exe, [string]$workdir, [int]$sec, [string]$stdoutPath) {
  $rcPath = $stdoutPath + '.rc'
  Remove-Item $rcPath -Force -ErrorAction SilentlyContinue
  $tag = [IO.Path]::GetFileNameWithoutExtension($stdoutPath)
                                                                                    
                                
  $line = ('"' + $exe + '" > "' + $stdoutPath + '" 2> "' + (Join-Path $workdir 'stderr.txt') + '"') +
          "`r`necho __RC=%errorlevel% > `"$rcPath`""
  $bat = Join-Path $work ("_run-$tag.bat")
  Set-Content -Path $bat -Value ("@echo off`r`n" + $line) -Encoding Ascii
  $p = Start-Process -FilePath $bat -WorkingDirectory $workdir -NoNewWindow -PassThru
  if (-not $p.WaitForExit($sec * 1000)) {
    try { & taskkill.exe /T /F /PID $p.Id 2>&1 | Out-Null } catch { }
    try { $p.Kill() } catch { }
    return @{ hang = $true; code = $null }
  }
  $ec = Get-SentinelRc $rcPath
  if ($null -eq $ec) { return @{ hang = $true; code = $null } }                      
  return @{ hang = $false; code = $ec }
}

                                             
                                                            
                                                  
                                                              
                  
                                                                            
                                                                       
                                                            
                                                                     
function Get-SentinelRc([string]$path) {
  if (-not (Test-Path $path)) { return $null }
  $m = Select-String -Path $path -Pattern '__RC=(-?\d+)' -Encoding UTF8 -ErrorAction SilentlyContinue | Select-Object -Last 1
  if (-not $m) { return $null }
  return [int]$m.Matches[0].Groups[1].Value
}
function Invoke-Compile([string]$exe, [string]$src, [string[]]$extra, [string]$tag, [int]$sec, [string]$outPath) {
  $parts = @('"' + $exe + '"', '"' + $src + '"')
  foreach ($x in $extra) { $parts += ('"' + $x + '"') }
  $line = ($parts -join ' ') + ' > "' + $outPath + '" 2>&1' + "`r`necho __RC=%errorlevel% >> `"$outPath`""
                                                                           
                                                            
                         
  $bat = Join-Path $work ("_compile-$tag.bat")
  Set-Content -Path $bat -Value ("@echo off`r`n" + $line) -Encoding Ascii
  $p = Start-Process -FilePath $bat -WorkingDirectory $work -NoNewWindow -PassThru
  if (-not $p.WaitForExit($sec * 1000)) {
    try { $p.Kill() } catch { }
    return @{ hang = $true; code = $null; text = "[$tag 编译超时 ${sec}s]" }
  }
  $ec = Get-SentinelRc $outPath
  if ($null -eq $ec) { return @{ hang = $true; code = $null; text = "[$tag 编译超时/无退出码] " + ((Get-Content $outPath -Raw -Encoding UTF8 -ErrorAction SilentlyContinue)) } }
  $txt = ''
                                                                      
                                                               
                                                                  
  if (Test-Path $outPath) { $txt = (Get-Content $outPath -Raw -Encoding UTF8 -ErrorAction SilentlyContinue) }
  if (Test-Path "$outPath.err") { $txt = $txt + (Get-Content "$outPath.err" -Raw -Encoding UTF8 -ErrorAction SilentlyContinue) }
  $txt = $txt -replace '__RC=-?\d+', ''                       
  return @{ hang = $false; code = $ec; text = ($txt -replace '\s+', ' ').Trim() }
}

$names = @()
if ($Only) { foreach ($x in ($Only -split ',')) { $t = $x.Trim(); if ($t) { $names += $t } } }
else { $names = @(Get-ChildItem $samples -Filter *.fl | Sort-Object Name | ForEach-Object { $_.BaseName }) }

$results = @()
$i = 0
foreach ($n in $names) {
  $i++
  Write-Progress -Activity '差分门' -Status "$n ($i/$($names.Count))" -PercentComplete (100 * $i / [Math]::Max(1, $names.Count))
  $src = Join-Path $samples "$n.fl"
  if (-not (Test-Path $src)) { continue }
  if ($SKIP -contains $n) { $results += [pscustomobject]@{ name=$n; verdict='SKIP'; detail='排除清单' }; continue }

                                                      
  $csrc = Join-Path $work "$n.fl"
  $bexe = Join-Path $work "$n.exe"
  $fexe = Join-Path $outDir "f\$n.exe"

  Remove-Item $bexe -ErrorAction SilentlyContinue
  $br = Invoke-Compile $boot $csrc @() 'boot' $CompileTimeoutSec (Join-Path $outDir "boot-$n.compile.txt")
  $bc = $br.code
  $bo = $br.text
  $fr = Invoke-Compile $flint $csrc @('-o', $fexe) 'flint' $CompileTimeoutSec (Join-Path $outDir "flint-$n.compile.txt")
  $fc = $fr.code
  $fo = $fr.text

  if ($br.hang -or $fr.hang) {
    $who = @(); if ($br.hang) { $who += 'boot' }; if ($fr.hang) { $who += 'flint' }
    $results += [pscustomobject]@{ name=$n; verdict='HANG_COMPILE'; detail=(($who -join '+') + " 编译超时 ${CompileTimeoutSec}s") }
    continue
  }

  $bOk = ($bc -eq 0) -and (Test-Path $bexe)
  $fOk = ($fc -eq 0) -and (Test-Path $fexe)
  if (-not $fOk) { $results += [pscustomobject]@{ name=$n; verdict='FLINT_FAIL'; detail=("exit=$fc " + ($fo -replace '\s+',' ').Trim()) }; continue }
  if (-not $bOk) { $results += [pscustomobject]@{ name=$n; verdict='BOOT_FAIL'; detail=($bo -replace '\s+',' ').Trim() }; continue }

  $rb = Run-WithTimeout $bexe $work $TimeoutSec (Join-Path $outDir "b-$n.stdout.txt")
  $rf = Run-WithTimeout $fexe (Join-Path $outDir 'f') $TimeoutSec (Join-Path $outDir "f-$n.stdout.txt")
                                                              
                                                                      
                                                                              
                                                                       
                                                                  
                                                  
                                                                                                  
  if ($rb.hang) { $rb = Run-WithTimeout $bexe $work ($TimeoutSec * 4) (Join-Path $outDir "b-$n.stdout.txt") }
  if ($rf.hang) { $rf = Run-WithTimeout $fexe (Join-Path $outDir 'f') ($TimeoutSec * 4) (Join-Path $outDir "f-$n.stdout.txt") }
  if ($rb.hang -or $rf.hang) {
    $who = @(); if ($rb.hang) { $who += 'boot产物' }; if ($rf.hang) { $who += 'flint产物' }
    $results += [pscustomobject]@{ name=$n; verdict='HANG'; detail=(($who -join '+') + " 超过 ${TimeoutSec}s") }
    continue
  }
  $ob = (Get-Content (Join-Path $outDir "b-$n.stdout.txt") -Raw -ErrorAction SilentlyContinue)
  $of = (Get-Content (Join-Path $outDir "f-$n.stdout.txt") -Raw -ErrorAction SilentlyContinue)
  if ($null -eq $ob) { $ob = '' }
  if ($null -eq $of) { $of = '' }
  $exitCompared = -not ($NONDET -contains $n)
  if ((-not $exitCompared -or $rb.code -eq $rf.code) -and $ob -eq $of) {
    $detail = if ($exitCompared) { "exit=$($rf.code)" } else { "exit 不判（非确定样本）" }
    $results += [pscustomobject]@{ name=$n; verdict='OK'; detail=$detail }
  } else {
    $d = "exit boot=$($rb.code) flint=$($rf.code)"
    if ($ob -ne $of) { $d += (" | stdout 不同 boot='" + ($ob -replace '\s+',' ').Trim() + "' flint='" + ($of -replace '\s+',' ').Trim() + "'") }
    $results += [pscustomobject]@{ name=$n; verdict='DIFF'; detail=$d }
  }
}
Write-Progress -Activity '差分门' -Completed

$counts = $results | Group-Object verdict | Sort-Object Name | ForEach-Object { "$($_.Name)=$($_.Count)" }
Write-Host ("样本 {0} 个：{1}" -f $results.Count, ($counts -join '  '))
$sig = @($results | Sort-Object name | ForEach-Object { "$($_.name)`t$($_.verdict)`t$($_.detail)" })
                                        
Remove-Item $outDir -Recurse -Force -ErrorAction SilentlyContinue

if ($WriteBaseline) {
  $hdr = @(
    "# 差分门基线（真 flint vs boot）—— 由 差分门.ps1 -WriteBaseline 生成",
    "# 格式：样本名 <TAB> 判定 <TAB> 说明；判定取值 OK / DIFF / BOOT_FAIL / FLINT_FAIL / HANG / SKIP",
    ("# 生成时间：" + (Get-Date -Format 'yyyy-MM-dd HH:mm') + " ｜ 样本数 " + $results.Count),
    "# 纪律：新增分岔（OK → DIFF/HANG）= 红；已列在此的 = 已知（boot 缺口，随开发逐条收敛）"
  )
  ($hdr + $sig) | Out-File -FilePath $Baseline -Encoding UTF8
  Write-Host ("基线已写入：{0}" -f $Baseline)
  return
}

if (-not (Test-Path $Baseline)) {
  Write-Host ("[!] 还没有基线：先跑一次 -WriteBaseline 建立基准（{0}）" -f $Baseline)
  exit 2
}
$base = @{}
foreach ($l in (Get-Content $Baseline -Encoding UTF8)) {
  if ($l -match '^([^\t#]+)\t([A-Z_]+)\t(.*)$') { $base[$matches[1]] = $matches[2] }
}
$newDiff = @(); $fixed = @(); $changed = @()
foreach ($r in $results) {
  if (-not $base.ContainsKey($r.name)) { $newDiff += $r; continue }
  $b = $base[$r.name]
  if ($b -ne $r.verdict) {
    if ($r.verdict -eq 'OK') { $fixed += "$($r.name) : $b -> OK" }
                                                                        
                                                                
                                                                
                                                              
    elseif ($r.verdict -eq 'HANG_COMPILE') { $newDiff += $r }
    elseif ($r.verdict -in @('DIFF','HANG') -and $b -eq 'OK') { $newDiff += $r }
    else { $changed += "$($r.name) : $b -> $($r.verdict) ($($r.detail))" }
  }
}
Write-Host ""
Write-Host "---- 与基线比 ----"
if ($newDiff.Count -eq 0) { Write-Host "  OK  没有新增分岔/新增挂住" }
else { Write-Host ("  FAIL 新增 {0} 项：" -f $newDiff.Count); $newDiff | ForEach-Object { Write-Host ("        {0} : {1} : {2}" -f $_.name, $_.verdict, $_.detail) } }
if ($fixed.Count -gt 0) { Write-Host ("  已收敛 {0} 项：" -f $fixed.Count); $fixed | Select-Object -First 15 | ForEach-Object { Write-Host ("        $_") } }
if ($changed.Count -gt 0) { Write-Host ("  状态变化 {0} 项（多为 boot 缺口分类变化）：" -f $changed.Count); $changed | Select-Object -First 15 | ForEach-Object { Write-Host ("        $_") } }

$diffNow = @($results | Where-Object { $_.verdict -eq 'DIFF' })
Write-Host ""
Write-Host ("当前分岔清单（{0} 项，最多显示 {1}）：" -f $diffNow.Count, $MaxShow)
$diffNow | Select-Object -First $MaxShow | ForEach-Object { Write-Host ("    {0,-14} {1}" -f $_.name, $_.detail) }
$bf = @($results | Where-Object { $_.verdict -eq 'BOOT_FAIL' })
Write-Host ("boot 编译失败 {0} 项，按报错聚类：" -f $bf.Count)
$bf | Group-Object { if ($_.detail -match 'err=(-?\d+)') { "err=$($matches[1])" } elseif ($_.detail -match '^([\w:]+)') { $matches[1] } else { 'other' } } |
  Sort-Object Count -Descending | Select-Object -First 10 | ForEach-Object { Write-Host ("    {0,4} 项  {1}" -f $_.Count, $_.Name) }

                                                                                              
Write-Host ("差分门 新增分歧 {0} / 样本 {1}" -f $newDiff.Count, $results.Count)
$sig | Out-File -FilePath (Join-Path $PSScriptRoot '差分门-最近一次.txt') -Encoding UTF8
if ($newDiff.Count -gt 0) { exit 1 }
exit 0
