                      
  
                                               

     
                                                        
                                                               

     
                                                                
                                                                    
                                                     
                                                            
                                                        
                             

       
                                        
                                          
                                            
                                             

                                       
  
[CmdletBinding()]
param(
  [Parameter(Mandatory, Position = 0)][string]$Tower,
  [string]$Knives = (Join-Path $PSScriptRoot '刀集.json'),
  [int]$Max = 0,
  [string]$Out = '',
  [string]$Repo = (Split-Path -Parent $PSScriptRoot),
  [string]$WorkRoot = (Join-Path $env:TEMP 'flc-matrix')
)

$ErrorActionPreference = 'Stop'
$UTF8 = New-Object System.Text.UTF8Encoding($false)

function Git-Lines {
  param([string[]]$GitArgs)
  $r = & git -C $Repo @GitArgs 2>$null
  $code = $LASTEXITCODE
  return @{ Code = $code; Lines = @($r) }
}

function Read-Lines {
  param([string]$Path)
  if (-not (Test-Path -LiteralPath $Path)) { return $null }
  $t = [System.IO.File]::ReadAllText($Path)
  if ($t.Length -eq 0) { return @() }
  $arr = $t -split "`n"
  for ($i = 0; $i -lt $arr.Count; $i++) { $arr[$i] = $arr[$i].TrimEnd("`r") }
                        
  if ($arr.Count -gt 0 -and $arr[$arr.Count - 1] -eq '') { $arr = $arr[0..($arr.Count - 2)] }
  return $arr
}

function Write-Lines {
  param([string]$Path, [string[]]$Lines)
  $dir = Split-Path -Parent $Path
  if (-not (Test-Path -LiteralPath $dir)) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
  [System.IO.File]::WriteAllText($Path, (($Lines -join "`n") + "`n"), $UTF8)
}

                  
$script:blobCache = @{}
function Get-BlobLines {
  param([string]$Rev, [string]$Path)
  $key = $Rev + '|' + $Path
  if ($script:blobCache.ContainsKey($key)) { $v = $script:blobCache[$key] }
  else {
    $r = Git-Lines @('show', ($Rev + ':' + $Path))
    $v = $null
    if ($r.Code -eq 0) {
      $lines = @()
      if (@($r.Lines).Count -gt 0) {
        $lines = @($r.Lines)
        for ($i = 0; $i -lt $lines.Count; $i++) { $lines[$i] = [string]$lines[$i] }
                                                        
                                                   
      }
      $v = $lines
    }
    $script:blobCache[$key] = $v
  }
  if ($null -eq $v) { return $null }
  return , $v
}

function Find-Block {
  param([string[]]$Hay, [string[]]$Needle)
  $hits = New-Object System.Collections.Generic.List[int]
  $n = $Needle.Count
  if ($n -eq 0) { return , $hits }
  $lim = $Hay.Count - $n
  for ($i = 0; $i -le $lim; $i++) {
    if ($Hay[$i] -cne $Needle[0]) { continue }
    $ok = $true
    for ($j = 1; $j -lt $n; $j++) {
      if ($Hay[$i + $j] -cne $Needle[$j]) { $ok = $false; break }
    }
    if ($ok) { $hits.Add($i); if ($hits.Count -ge 50) { break } }
  }
  return , $hits
}

function Get-Bitset {
  param([int]$Mask, [int]$Bits)
  $s = ''
  for ($i = 0; $i -lt $Bits; $i++) { $s += $(if (($Mask -band (1 -shl $i)) -ne 0) { '1' } else { '0' }) }
  return $s
}

function Get-ClearedBits {
  param([int]$BaseMask, [int]$Mask, [int]$Bits)
  $out = @()
  for ($i = 0; $i -lt $Bits; $i++) {
    $b = ($BaseMask -band (1 -shl $i)) -ne 0
    $m = ($Mask -band (1 -shl $i)) -ne 0
    if ($b -and -not $m) { $out += $i }
  }
  return $out
}

                                                                    
$tracked = (Git-Lines @('ls-tree', '-r', '--name-only', 'HEAD', '--', 'src', 'lib', 'boot')).Lines | Where-Object { $_ }
$guarded = @()
foreach ($p in $tracked) { $guarded += $p }
$guarded += 'hlc.exe'

function Get-GuardHash {
  $h = [ordered]@{}
  foreach ($p in $guarded) {
    $fp = Join-Path $Repo $p
    if (Test-Path -LiteralPath $fp) { $h[$p] = (Get-FileHash -Algorithm SHA256 -LiteralPath $fp).Hash }
    else { $h[$p] = '(缺失)' }
  }
  return $h
}
$statusBefore = @((Git-Lines @('status', '--porcelain')).Lines | Where-Object { $_ })
$hashBefore = Get-GuardHash

                                                                      
$towerPath = $null
if (Test-Path -LiteralPath $Tower) { $towerPath = (Resolve-Path -LiteralPath $Tower).Path }
else {
  $cand = Join-Path $PSScriptRoot ("facts\" + $Tower + '.fl')
  if (Test-Path -LiteralPath $cand) { $towerPath = $cand }
  else {
    $hit = Get-ChildItem -LiteralPath $Repo -Recurse -Filter ($Tower + '.fl') -File -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($hit) { $towerPath = $hit.FullName }
  }
}
if (-not $towerPath) { Write-Host ("[基线不成立] 找不到塔：{0}" -f $Tower) -ForegroundColor Red; exit 2 }
$towerRel = [System.IO.Path]::GetRelativePath($Repo, $towerPath) -replace '\\', '/'
$towerName = [System.IO.Path]::GetFileNameWithoutExtension($towerPath)
$towerLines = Read-Lines $towerPath
$towerText = ($towerLines -join "`n")

                  
$scopeMap = @{}
$scopeRaw = $null
foreach ($l in $towerLines) {
  $m = [regex]::Match($l, '^\s*//\s*scope:\s*(.+)$')
  if ($m.Success) {
    $scopeRaw = $m.Groups[1].Value.Trim()
    foreach ($t in ($scopeRaw -split '\s+')) {
      $mm = [regex]::Match($t, '^(.+?):([0-9,\-]+)$')
      if (-not $mm.Success) { continue }
      $p = $mm.Groups[1].Value.Trim() -replace '\\', '/'
      $nums = New-Object System.Collections.Generic.List[int]
      foreach ($seg in ($mm.Groups[2].Value -split ',')) {
        if ($seg -match '^(\d+)-(\d+)$') {
          for ($x = [int]$Matches[1]; $x -le [int]$Matches[2]; $x++) { $nums.Add($x) }
        }
        elseif ($seg -match '^\d+$') { $nums.Add([int]$seg) }
      }
      if (-not $scopeMap.ContainsKey($p)) { $scopeMap[$p] = New-Object System.Collections.Generic.List[int] }
      foreach ($x in $nums) { $scopeMap[$p].Add($x) }
    }
    break
  }
}
$scopeDeclared = ($null -ne $scopeRaw)

                               
$towerDir = Split-Path -Parent $towerPath
$readSet = [ordered]@{}
$todo = New-Object System.Collections.Generic.List[string]

function Add-Candidate {
  param([string]$raw)
  $c = $raw.Trim().Trim('"').Trim("'") -replace '\\', '/'
  if ($c.Length -eq 0) { return $null }
  $cands = @()
  if ($c.StartsWith('./') -or $c.StartsWith('../')) { $cands += [System.IO.Path]::GetFullPath((Join-Path $towerDir $c)) }
  else {
    $cands += [System.IO.Path]::GetFullPath((Join-Path $Repo $c))
    $cands += [System.IO.Path]::GetFullPath((Join-Path $towerDir $c))
  }
  foreach ($f in $cands) {
    if (-not (Test-Path -LiteralPath $f)) { continue }
    $rel = [System.IO.Path]::GetRelativePath($Repo, $f) -replace '\\', '/'
    if ($rel.StartsWith('..')) { continue }
    return $rel
  }
  return $null
}

foreach ($m in [regex]::Matches($towerText, '[A-Za-z0-9_][A-Za-z0-9_./\\-]*\.(?:c|h|fl)\b')) {
  $rel = Add-Candidate $m.Value
  if ($rel -and -not $readSet.Contains($rel)) { $readSet[$rel] = '塔文本'; $todo.Add($rel) }
}
foreach ($m in [regex]::Matches($towerText, '^\s*include\s+"([^"]+)"', 'Multiline')) {
  $rel = Add-Candidate $m.Groups[1].Value
  if ($rel -and -not $readSet.Contains($rel)) { $readSet[$rel] = 'include'; $todo.Add($rel) }
}
$guardN = 0
while ($todo.Count -gt 0 -and $guardN -lt 400) {
  $guardN++
  $cur = $todo[0]; $todo.RemoveAt(0)
  $p = Join-Path $Repo $cur
  if (-not (Test-Path -LiteralPath $p)) { continue }
  $txt = [System.IO.File]::ReadAllText($p)
  foreach ($m in [regex]::Matches($txt, '(?m)^\s*include\s+"([^"]+)"')) {
    $rel = Add-Candidate (Join-Path (Split-Path -Parent $p) $m.Groups[1].Value)
    if ($rel -and -not $readSet.Contains($rel)) { $readSet[$rel] = 'include'; $todo.Add($rel) }
  }
}

                                                                  
$stage = Join-Path $WorkRoot $towerName
if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
New-Item -ItemType Directory -Force -Path $stage | Out-Null
Copy-Item -LiteralPath (Join-Path $Repo 'hlc.exe') -Destination (Join-Path $stage 'hlc.exe')

$tarPath = Join-Path $WorkRoot ($towerName + '.lib.tar')
& git -C $Repo archive --format=tar -o $tarPath HEAD lib 2>$null | Out-Null
if ((Test-Path -LiteralPath $tarPath) -and $LASTEXITCODE -eq 0) {
  & tar -x -f $tarPath -C $stage 2>$null | Out-Null
  Remove-Item -LiteralPath $tarPath -Force -ErrorAction SilentlyContinue
}
$libOk = Test-Path -LiteralPath (Join-Path $stage 'lib')
if (-not $libOk) {
                 
  $libFiles = (Git-Lines @('ls-tree', '-r', '--name-only', 'HEAD', '--', 'lib')).Lines | Where-Object { $_ }
  foreach ($p in $libFiles) {
    $bl = Get-BlobLines 'HEAD' $p
    if ($null -eq $bl) { continue }
    Write-Lines (Join-Path $stage $p) $bl
  }
  $libOk = Test-Path -LiteralPath (Join-Path $stage 'lib')
}
if (-not $libOk) { Write-Host '[基线不成立] lib 铺不进去' -ForegroundColor Red; exit 2 }

                   
$towerDst = Join-Path $stage $towerRel
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $towerDst) | Out-Null
Copy-Item -LiteralPath $towerPath -Destination $towerDst -Force

                               
foreach ($rel in @($readSet.Keys)) {
  if ($rel -eq $towerRel) { continue }
  $bl = Get-BlobLines 'HEAD' $rel
  if ($null -eq $bl) {
    $src = Join-Path $Repo $rel
    if (Test-Path -LiteralPath $src) { Copy-Item -LiteralPath $src -Destination (Join-Path $stage $rel) -Force }
    continue
  }
  Write-Lines (Join-Path $stage $rel) $bl
}

$hlc = Join-Path $stage 'hlc.exe'
$exe = Join-Path $stage 'tower.exe'

function Invoke-Tower {
  $o = & $hlc -o $exe $towerDst 2>&1
  $c = $LASTEXITCODE
  if ($c -ne 0 -or -not (Test-Path -LiteralPath $exe)) {
    return @{ ok = $false; why = ('编译失败 exit=' + $c + ' ' + (($o | Select-Object -Last 3) -join ' | ')); mask = $null; exit = $null }
  }
  Push-Location $stage
  try { $r = & $exe 2>&1; $rc = $LASTEXITCODE }
  finally { Pop-Location }
  $txt = ($r -join "`n")
  $m = [regex]::Match($txt, 'mask=(\d+)')
  if (-not $m.Success) { return @{ ok = $false; why = '运行未打出 mask'; mask = $null; exit = $rc } }
  return @{ ok = $true; why = ''; mask = [int]$m.Groups[1].Value; exit = $rc }
}

                                                                 
$swAll = [Diagnostics.Stopwatch]::StartNew()
$base = Invoke-Tower
if (-not $base.ok) {
  Write-Host ('[基线不成立] 塔 {0} 在未施加任何刀时编不过/跑不出 mask: {1}' -f $towerName, $base.why) -ForegroundColor Red
  exit 2
}
$baseMask = $base.mask
$bits = 1
for ($i = 0; $i -lt 32; $i++) { if (($baseMask -band (1 -shl $i)) -ne 0) { $bits = $i + 1 } }
Write-Host ('基线 mask={0} exit={1} bits={2} 位宽={3}' -f $baseMask, $base.exit, (Get-Bitset $baseMask $bits), $bits)

                                                                 
$doc = Get-Content -LiteralPath $Knives -Raw | ConvertFrom-Json
$allKnives = @($doc.刀)
if ($Max -gt 0 -and $allKnives.Count -gt $Max) { $allKnives = $allKnives[0..($Max - 1)] }

$recs = New-Object System.Collections.Generic.List[object]
$script:seedCache = @{}
$nOut = 0; $nMiss = 0; $nCfail = 0; $nApplied = 0; $nSame = 0; $nDiff = 0; $nMulti = 0; $nBase = 0
$i = 0
foreach ($k in $allKnives) {
  $i++
  if ($i % 200 -eq 0) { Write-Host ("  ... {0}/{1}  已施加 {2}" -f $i, $allKnives.Count, $nApplied) }

  $rel = [string]$k.文件
  $fpath = Join-Path $stage $rel
  $fromLines = @()
  if ([string]$k.from -ne '') { $fromLines = ([string]$k.from) -split "`n" }
  $toLines = @()
  if ([string]$k.to -ne '') { $toLines = ([string]$k.to) -split "`n" }
  $blockN = [Math]::Max(1, $fromLines.Count)

            
  $inScope = $false
  if ($scopeDeclared) {
    if ($scopeMap.ContainsKey($rel)) {
      foreach ($ln in $scopeMap[$rel]) {
        if ($ln -ge ([int]$k.行) -and $ln -le (([int]$k.行) + $blockN - 1)) { $inScope = $true; break }
      }
    }
  }
  else { $inScope = $readSet.Contains($rel) }

  $rec = [ordered]@{
    id = [string]$k.id; 文件 = $rel; 行 = [int]$k.行; 来源 = [string]$k.来源
    op = ''; mask = $null; exit = $null; in_scope = $inScope; 结论 = ''; 熄灭位 = @(); 备注 = ''
  }

  if (-not (Test-Path -LiteralPath $fpath)) {
    $rec.op = '范围外'; $rec.结论 = '镜像里没有这个文件（塔读不到）'; $nOut++
    $recs.Add($rec); continue
  }

  $rev = 'HEAD'
  if (([string]$k.基底).StartsWith('commit:')) { $rev = ([string]$k.基底).Substring(7) }
  $baseLines = Get-BlobLines $rev $rel
  if ($null -eq $baseLines) {
    $rec.op = '基底缺失'; $rec.结论 = '该提交里没有这个文件'; $nBase++
    $recs.Add($rec); continue
  }

  $hits = Find-Block $baseLines $fromLines
  $at = -1
  $ambiguous = 0
  if ($hits.Count -eq 1) { $at = $hits[0] }
  elseif ($hits.Count -gt 1) {
                                               
    $exact = @($hits | Where-Object { ($_ + 1) -eq [int]$k.行 })
    if ($exact.Count -eq 1) { $at = $exact[0]; $rec.备注 = ('from 块命中 {0} 处，按 hunk 起始行 {1} 定位' -f $hits.Count, $k.行) }
    else { $ambiguous = $hits.Count }
  }
  if ($at -lt 0) {
    if ($ambiguous -gt 0) {
      $rec.op = '多处命中'; $rec.结论 = ('from 文本块在基底里命中 {0} 处，无法唯一定位' -f $ambiguous); $nMulti++
      $rec.备注 = ('命中 {0} 处' -f $ambiguous)
    }
    else {
      $rec.op = '未命中'; $rec.结论 = 'from 文本块在基底里不存在（该提交之后的改动把这段覆盖掉了）'; $nMiss++
      $rec.备注 = '命中 0 处'
    }
    $recs.Add($rec); continue
  }
  if (-not $script:seedCache.ContainsKey($rel)) { $script:seedCache[$rel] = Read-Lines $fpath }
  $mut = New-Object System.Collections.Generic.List[string]
  for ($x = 0; $x -lt $at; $x++) { $mut.Add($baseLines[$x]) }
  foreach ($t in $toLines) { $mut.Add($t) }
  for ($x = $at + $fromLines.Count; $x -lt $baseLines.Count; $x++) { $mut.Add($baseLines[$x]) }
  $mutArr = $mut.ToArray()
  Write-Lines $fpath $mutArr
  if ([string]$k.来源 -eq 'history') { $rec.op = '反向施加' }
  elseif ([string]$k.来源 -eq 'worktree') { $rec.op = '正向施加' }
  else { $rec.op = '施加' }

  $r = Invoke-Tower
                                     
  Write-Lines $fpath $script:seedCache[$rel]

  if (-not $r.ok) {
    $rec.op = '编译失败'; $rec.结论 = $r.why; $rec.exit = $r.exit; $nCfail++
    $recs.Add($rec); continue
  }

  $nApplied++
  $rec.mask = $r.mask; $rec.exit = $r.exit
  $clr = Get-ClearedBits $baseMask $r.mask $bits
  $rec.熄灭位 = @($clr)
  if ($r.mask -eq $baseMask) { $rec.结论 = '同基线（塔照不到）'; $nSame++ }
  else { $rec.结论 = ('变：mask {0}→{1}' -f $baseMask, $r.mask); $nDiff++ }
  $recs.Add($rec)
}

                                                                      
$reBase = Invoke-Tower
$reok = $reBase.ok -and $reBase.mask -eq $baseMask

$applied = @($recs | Where-Object { $null -ne $_.mask })
$killBy = @{}
for ($b = 0; $b -lt $bits; $b++) { $killBy[$b] = 0 }
$pair = @{}
foreach ($r in $applied) {
  for ($b = 0; $b -lt $bits; $b++) {
    if (($r.mask -band (1 -shl $b)) -eq 0) { $killBy[$b] = $killBy[$b] + 1 }
  }
  if (-not $pair.ContainsKey([int]$r.mask)) { $pair[[int]$r.mask] = New-Object System.Collections.Generic.List[string] }
  $pair[[int]$r.mask].Add([string]$r.id)
}

                     
$vacuous = @()
for ($b = 0; $b -lt $bits; $b++) {
  if (($baseMask -band (1 -shl $b)) -ne 0 -and $killBy[$b] -eq 0) {
    $vacuous += [ordered]@{ bit = $b; killed_by = 0 }
  }
}

                         
$pseudo = @()
foreach ($mk in ($pair.Keys | Sort-Object)) {
  $ids = $pair[$mk]
  if ($ids.Count -lt 2) { continue }
  if ($mk -eq $baseMask) { continue }                       
  $pseudo += [ordered]@{
    mask = $mk; 刀数 = $ids.Count; 熄灭位 = @(Get-ClearedBits $baseMask $mk $bits)
    示例 = @($ids | Select-Object -First 5)
  }
}
$pseudo = @($pseudo | Sort-Object -Property @{ Expression = { $_.刀数 }; Descending = $true })
$pseudoGroups = @($pair.Keys | Where-Object { $pair[$_].Count -ge 2 -and $_ -ne $baseMask }).Count

                      
$blind = @($applied | Where-Object { $_.in_scope -and $_.mask -eq $baseMask })
                                
$outRe = @($applied | Where-Object { -not $_.in_scope -and $_.mask -ne $baseMask })

$outPath = $Out
if (-not $outPath) { $outPath = Join-Path $PSScriptRoot ('反应矩阵-' + $towerName + '.json') }

$summary = [ordered]@{
  刀数       = $recs.Count
  范围外     = $nOut
  未命中     = $nMiss
  多处命中   = $nMulti
  基底缺失   = $nBase
  编译失败   = $nCfail
  施加成功   = $nApplied
  同基线     = $nSame
  变         = $nDiff
  空转位     = $vacuous
  伪独立位   = [ordered]@{ 组数 = $pseudoGroups; 组 = $pseudo }
  盲区       = [ordered]@{ 刀数 = $blind.Count; id = @($blind | ForEach-Object { $_.id }) }
  域外反应   = [ordered]@{ 刀数 = $outRe.Count; id = @($outRe | ForEach-Object { $_.id }) }
}

$docOut = [ordered]@{
  塔         = $towerName
  塔文件     = $towerRel
  刀集       = $Knives
  镜像根     = $stage
  基线       = [ordered]@{ mask = $baseMask; exit = $base.exit; 位宽 = $bits; 位串 = (Get-Bitset $baseMask $bits) }
  复检       = [ordered]@{ mask = $(if ($reBase.ok) { $reBase.mask } else { $null }); exit = $(if ($reBase.ok) { $reBase.exit } else { $null }); 回到基线 = $reok }
  域         = [ordered]@{
    来源 = $(if ($scopeDeclared) { 'scope行' } else { '未声明→回落塔读集合' })
    声明 = $scopeRaw
    读到 = @($readSet.Keys)
  }
  汇总       = $summary
  刀         = $recs
}

$json = $docOut | ConvertTo-Json -Depth 10
[System.IO.File]::WriteAllText($outPath, $json + "`n", $UTF8)

                                                                   
$statusAfter = @((Git-Lines @('status', '--porcelain')).Lines | Where-Object { $_ })
$hashAfter = Get-GuardHash
$hashDiff = @()
foreach ($p in $guarded) { if ($hashBefore[$p] -ne $hashAfter[$p]) { $hashDiff += $p } }
$mBefore = @($statusBefore | Where-Object { $_ -notmatch '^\?\?' })
$mAfter = @($statusAfter | Where-Object { $_ -notmatch '^\?\?' })
$statDiff = @(Compare-Object -ReferenceObject $mBefore -DifferenceObject $mAfter)
$untrackedNew = @($statusAfter | Where-Object { $_ -match '^\?\?' } | Where-Object { $statusBefore -notcontains $_ })

Write-Host ''
Write-Host ('== 汇总 {0} ==' -f $towerName)
Write-Host ('  刀 {0}：范围外 {1} / 施加 {2}（同基线 {3} / 变 {4}）/ 未命中 {5} / 多处命中 {6} / 基底缺失 {7} / 编译失败 {8}' -f `
    $recs.Count, $nOut, $nApplied, $nSame, $nDiff, $nMiss, $nMulti, $nBase, $nCfail)
Write-Host ('  空转位：{0}' -f $(if ($vacuous.Count) { ($vacuous | ForEach-Object { 'b' + $_.bit }) -join ',' } else { '无' }))
Write-Host ('  伪独立位：{0} 组' -f $pseudoGroups)
foreach ($g in $pseudo) { Write-Host ('    mask={0} 刀数={1} 熄灭位={2}' -f $g.mask, $g.刀数, (($g.熄灭位 | ForEach-Object { 'b' + $_ }) -join ',')) }
Write-Host ('  盲区：{0} 刀（域内却同基线）' -f $blind.Count)
Write-Host ('  域外反应：{0} 刀' -f $outRe.Count)
Write-Host ('  复检：还原后 mask={0} exit={1} 回到基线={2}' -f $reBase.mask, $reBase.exit, $reok)
Write-Host ''
Write-Host ('== 真仓取证 ==')
Write-Host ('  SHA256 受护文件 {0} 个（src/**, lib/**, boot/** 的已跟踪文件 + hlc.exe）：变化 {1} 个' -f $guarded.Count, $hashDiff.Count)
if ($hashDiff.Count) { Write-Host ('    ' + ($hashDiff -join ', ')) -ForegroundColor Red }
Write-Host ('  git status --porcelain 已跟踪条目：开工前 {0} 条 / 结束后 {1} 条 / 差异 {2} 条' -f $mBefore.Count, $mAfter.Count, $statDiff.Count)
if ($statDiff.Count) { $statDiff | ForEach-Object { Write-Host ('    ' + $_.SideIndicator + ' ' + $_.InputObject) } -ForegroundColor Red }
Write-Host ('  结束新增的未跟踪条目：{0} 条（不碰，仅报告）' -f $untrackedNew.Count)
foreach ($u in $untrackedNew) { Write-Host ('    ' + $u) }
Write-Host ('  产出：{0}' -f $outPath)
Write-Host ('  用时 {0:N1}s' -f ($swAll.Elapsed.TotalSeconds))

if ($hashDiff.Count -or $statDiff.Count -or -not $reok) { exit 3 }
exit 0
