                                                
                                  
 
                                                     
                                                       
                                                   
                                                          
                                                                         
 
           
                                                 
                                                          
                                                                              
                                
 
         
                                                                     
                                                        
 
                                                                          
                                                                       
param(
  [switch]$WriteBaseline,
  [switch]$UpdateFingerprint,
  [string]$Reason = "",
  [string]$Only = "",
  [string]$Baseline = ""
)
$ErrorActionPreference = 'Continue'
if (-not $PSScriptRoot) { $PSScriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path }
if (-not $PSScriptRoot) { throw '等价门: 拿不到脚本所在目录' }
$root    = Split-Path $PSScriptRoot -Parent
$samples = Join-Path $PSScriptRoot 'samples'
$flint   = Join-Path $root 'hlc.exe'
$work    = Join-Path $PSScriptRoot 'tmp\eqgate'
if (-not $Baseline) { $Baseline = Join-Path $PSScriptRoot '等价门-指纹.txt' }

                                           
$SKIP = @('demo1','m1_float','m2_float','ui_seg','ui_text','ui_widgets','stack1','stack2')

Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Path (Join-Path $work 'A') -Force | Out-Null
New-Item -ItemType Directory -Path (Join-Path $work 'B') -Force | Out-Null
                                                                
foreach ($d in 'A','B') {
  $link = Join-Path $work "$d\lib"
  cmd /c mklink /J "$link" "$root\lib" | Out-Null
}

$names = @()
if ($Only) { foreach ($x in ($Only -split ',')) { $t = $x.Trim(); if ($t) { $names += $t } } }
else { $names = @(Get-ChildItem $samples -Filter *.fl | Sort-Object Name | ForEach-Object { $_.BaseName }) }

$results = @()
$i = 0
foreach ($n in $names) {
  $i++
  Write-Progress -Activity '等价门' -Status "$n ($i/$($names.Count))" -PercentComplete (100 * $i / [Math]::Max(1, $names.Count))
  $src = Join-Path $samples "$n.fl"
  if (-not (Test-Path $src)) { continue }
  if ($SKIP -contains $n) { $results += [pscustomobject]@{ name=$n; verdict='SKIP'; sha='' }; continue }
  $a = Join-Path $work "A\$n.exe"
  $b = Join-Path $work "B\$n.exe"
  Remove-Item $a, $b -ErrorAction SilentlyContinue
  $o1 = (& $flint $src -o $a 2>&1 | Out-String)
  $c1 = $LASTEXITCODE
  $o2 = (& $flint $src -o $b 2>&1 | Out-String)
  $c2 = $LASTEXITCODE
  if ($c1 -ne 0 -or $c2 -ne 0 -or -not (Test-Path $a) -or -not (Test-Path $b)) {
                                 
    $results += [pscustomobject]@{ name=$n; verdict='COMPILE_FAIL'; sha='' }
    continue
  }
  $ha = (Get-FileHash $a -Algorithm SHA256).Hash
  $hb = (Get-FileHash $b -Algorithm SHA256).Hash
  $results += [pscustomobject]@{ name=$n; verdict=$(if ($ha -eq $hb) { 'DET' } else { 'NONDET' }); sha=$ha.Substring(0,16) }
}
Write-Progress -Activity '等价门' -Completed
Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue

$det = @($results | Where-Object { $_.verdict -eq 'DET' })
$non = @($results | Where-Object { $_.verdict -eq 'NONDET' })
$cf  = @($results | Where-Object { $_.verdict -eq 'COMPILE_FAIL' })
$sk  = @($results | Where-Object { $_.verdict -eq 'SKIP' })
Write-Host ("样本 {0}：确定性 {1} ｜ 不确定 {2} ｜ 编译不过 {3} ｜ 跳过 {4}" -f $results.Count, $det.Count, $non.Count, $cf.Count, $sk.Count)
if ($non.Count -gt 0) {
  Write-Host "  [!] 不确定性样本（同一份源两次编译产物不同 —— 这是真问题，编译器输出必须确定）："
  $non | ForEach-Object { Write-Host ("      " + $_.name) }
}

                               
$base = @{}
$baseExists = Test-Path $Baseline
if ($baseExists) {
  foreach ($l in (Get-Content $Baseline -Encoding UTF8)) {
    if ($l -match '^([^\t#]+)\t([0-9A-Fa-f]+)$') { $base[$matches[1]] = $matches[2] }
  }
}

                                                 
if ($UpdateFingerprint) {
  if (-not $Reason) {
    Write-Host '[!] -UpdateFingerprint 必须同时给 -Reason "<理由>" —— 更新指纹 = 宣布"发射形状有意改变"，不写理由一律拒绝'
    exit 2
  }
  if ($non.Count -gt 0) {
    Write-Host '[!] 有不确定性样本，拒绝更新指纹（输出必须确定 —— 先修它，再来更新基线）'
    exit 1
  }
  $changed = @(); $added = @()
  foreach ($r in ($det | Sort-Object name)) {
    if (-not $base.ContainsKey($r.name)) { $added += $r.name }
    elseif ($base[$r.name] -ne $r.sha) { $changed += ("{0}`t{1} -> {2}" -f $r.name, $base[$r.name], $r.sha) }
  }
  $stamp = Get-Date -Format 'yyyy-MM-dd HH:mm'
  $hdr = @(
    "# 等价门指纹基线 —— 由 等价门.ps1 -WriteBaseline / -UpdateFingerprint 生成",
    "# 含义：每个样本「当前实现」编译出的产物 SHA256 前 16 位。**重构期本文件必须逐行不变**（否则说明发射形状变了）",
    ("# 生成时间：" + $stamp + " ｜ 确定性样本 " + $det.Count + " 个"),
    "#",
    "# ===== 变更记录（最近一次 -UpdateFingerprint）=====",
    ("# 时间：" + $stamp),
    ("# 理由：" + $Reason),
    ("# 变更样本 " + $changed.Count + " 个 ｜ 新增样本 " + $added.Count + " 个")
  )
  if ($changed.Count -gt 0) {
    $hdr += "# 变更清单（样本：旧前16 -> 新前16）"
    $hdr += @($changed | ForEach-Object { "#   " + $_ })
  }
  if ($added.Count -gt 0) { $hdr += ("# 新增：" + ($added -join ', ')) }
  $sig = @($det | Sort-Object name | ForEach-Object { "$($_.name)`t$($_.sha)" })
  ($hdr + $sig) | Out-File -FilePath $Baseline -Encoding UTF8
  Write-Host ""
  Write-Host ("指纹基线已更新：{0}（{1} 条；变更 {2} ／ 新增 {3}）" -f $Baseline, $sig.Count, $changed.Count, $added.Count)
  if ($changed.Count -gt 0) { $changed | Select-Object -First 20 | ForEach-Object { Write-Host ("        变更 " + $_) } }
  exit 0
}

if ($WriteBaseline) {
  $hdr = @(
    "# 等价门指纹基线 —— 由 等价门.ps1 -WriteBaseline 生成",
    "# 含义：每个样本「当前实现」编译出的产物 SHA256 前 16 位。**IR 重构后本文件必须逐行不变**（否则说明发射形状变了）",
    ("# 生成时间：" + (Get-Date -Format 'yyyy-MM-dd HH:mm') + " ｜ 确定性样本 " + $det.Count + " 个")
  )
  $sig = @($det | Sort-Object name | ForEach-Object { "$($_.name)`t$($_.sha)" })
  ($hdr + $sig) | Out-File -FilePath $Baseline -Encoding UTF8
  Write-Host ("指纹基线已写入：{0}（{1} 条）" -f $Baseline, $sig.Count)
  if ($non.Count -gt 0) { exit 1 } else { exit 0 }
}

if (-not $baseExists) { Write-Host ("[!] 没有指纹基线：先跑 -WriteBaseline（{0}）" -f $Baseline); exit 2 }
$mismatch = @(); $missing = @()
foreach ($r in $det) {
  if (-not $base.ContainsKey($r.name)) { $missing += $r.name; continue }
  if ($base[$r.name] -ne $r.sha) { $mismatch += ("{0} : 基线 {1} → 现在 {2}" -f $r.name, $base[$r.name], $r.sha) }
}
$gone = @($base.Keys | Where-Object { $_ -notin @($det.name) })
Write-Host ""
Write-Host "---- 与指纹基线比 ----"
if ($mismatch.Count -eq 0 -and $non.Count -eq 0) { Write-Host "  OK  产物逐字节与基线一致（发射形状未变）" }
if ($mismatch.Count -gt 0) {
  Write-Host ("  FAIL 产物形状变了 {0} 项：" -f $mismatch.Count)
  $mismatch | Select-Object -First 20 | ForEach-Object { Write-Host ("        " + $_) }
}
if ($missing.Count -gt 0) { Write-Host ("  新增样本 {0} 项（不在基线里）：{1}" -f $missing.Count, (($missing | Select-Object -First 8) -join ',')) }
if ($gone.Count -gt 0) { Write-Host ("  基线里有、本次没有 {0} 项（样本被删/改名？）" -f $gone.Count) }
if ($non.Count -gt 0) { Write-Host ("  FAIL 确定性破裂 {0} 项（同源两次编译产物不同）" -f $non.Count) }

                                                                                              
Write-Host ("等价门 确定性 {0} / 样本 {1}" -f $det.Count, $results.Count)
if ($mismatch.Count -gt 0 -or $non.Count -gt 0) { exit 1 }
exit 0
