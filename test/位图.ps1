                                                        
 
                                       
                              
                                    
 
     
                                                                   
                                                               
                                                            
 
                                            

param(
    [string]$Zone = '',
    [switch]$Json,
    [switch]$Report,
    [int]$Bit = -1,
    [switch]$ReportAll,
    [switch]$Change
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.Encoding]::UTF8

$lab = Split-Path $PSScriptRoot -Parent
$factsDir = Join-Path $PSScriptRoot 'facts'
$mapPath = Join-Path $PSScriptRoot '位图.json'
$logPath = Join-Path $PSScriptRoot '位域修改日志.json'

function Say([string]$m) { [Console]::Out.WriteLine($m) }

                                                        
function Get-Fnv([string]$text) {
    $s = ($text -replace '(?m)//.*$', '') -replace '\s+', ' '
    $s = $s.Trim()
    [uint32]$h = 2166136261
    foreach ($ch in $s.ToCharArray()) {
        $h = [uint32](((([uint64]$h -bxor [uint64][int]$ch) * 16777619) % 4294967296))
    }
    return ('{0:X8}' -f $h)
}

function Find-Body([string]$path, [string]$name) {
    if (-not (Test-Path $path)) { return $null }
    $arr = [IO.File]::ReadAllLines($path, [Text.Encoding]::UTF8)
    $pat = '^\s*(static\s+)?(inline\s+)?(const\s+)?[A-Za-z_][\w:]*(\s+[A-Za-z_][\w:]*)?\s*\*?\s*' + [regex]::Escape($name) + '\s*\('
    $start = -1
    for ($i = 0; $i -lt $arr.Count; $i++) { if ($arr[$i] -match $pat) { $start = $i; break } }
    if ($start -lt 0) { return $null }
    $depth = 0; $seen = $false
    for ($i = $start; $i -lt $arr.Count; $i++) {
        $code = ($arr[$i] -replace '(?m)//.*$', '')
        foreach ($ch in $code.ToCharArray()) {
            if ($ch -eq '{') { $depth++; $seen = $true }
            elseif ($ch -eq '}') { $depth-- }
        }
        if ($seen -and $depth -le 0) {
            return @{ start = $start + 1; end = $i + 1; fp = (Get-Fnv (($arr[$start..$i]) -join "`n")) }
        }
    }
    return @{ start = $start + 1; end = $arr.Count; fp = (Get-Fnv (($arr[$start..($arr.Count - 1)]) -join "`n")) }
}


. (Join-Path $PSScriptRoot 'mh_guard.ps1')
$mh_op = if ($Report -or $ReportAll) { '位图 -Report' } else { '位图' }
if (-not (Enter-MHLock -Name 'State' -Op $mh_op -TimeoutMs 600000)) { Say 'MH-LOCK-BUSY State: 另一场 位图/立塔 正在运行'; exit 2 }
try {

                                         
$actual = @()
foreach ($f in (Get-ChildItem $factsDir -File -Filter 'f*.fl')) {
    $lines = [IO.File]::ReadAllLines($f.FullName, [Text.Encoding]::UTF8)
    $towerZone = ''
    $towerDate = ''
    foreach ($l in $lines) {
        if ($l -match '^\s*//\s*zone:\s*(\S+)') { $towerZone = $Matches[1]; continue }
        if ($l -match '^\s*//\s*f\d+\s+.*?完\s+(\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2})') { $towerDate = $Matches[1]; continue }
        if ($l -match '^\s*//\s*f\d+\s+(\d{4}-\d{2}-\d{2})') { $towerDate = $Matches[1]; continue }
        if ($l -match '^\s*//\s*bit(\d+)\s+(\S+\.(?:fl|c|h))\s+(\S+)') {
            $actual += [pscustomobject]@{
                tower = $f.BaseName; bit = [int]$Matches[1]; zone = $towerZone
                file = ($Matches[2] -replace '\\', '/'); name = $Matches[3]
                towerDate = $towerDate
            }
        }
    }
}

                              
if (-not (Test-Path $mapPath)) { Say ('FATAL 位图不存在: ' + $mapPath); exit 1 }
$map = Get-Content $mapPath -Raw -Encoding UTF8 | ConvertFrom-Json
$entries = @($map.条目)
$specialEntries = @($entries | Where-Object { $_.kind -eq 'special' })
$towerEntries = @($entries | Where-Object { $_.kind -ne 'special' })
$textDrift = @($towerEntries | Where-Object { $_.does -ne $_.name })
$specialBad = @()
foreach ($e in $specialEntries) {
    $src = if ($e.file) { Join-Path $lab ($e.file -replace '/', '\') } else { '' }
    if (-not $e.file -or -not (Test-Path $src)) {
        $specialBad += [pscustomobject]@{ id = $e.id; file = $e.file; why = 'FILE-MISSING' }
    }
}

                             
$key = { param($e) ($e.tower + '#' + $e.bit) }
$actualByKey = @{}
foreach ($a in $actual) { $actualByKey[(& $key $a)] = $a }

$notRegistered = @()
foreach ($a in $actual) { if (-not $towerEntries.Where({ $_.tower -eq $a.tower -and $_.bit -eq $a.bit })) { $notRegistered += $a } }

$stale = @()                
$mismatch = @()                   
$anchorBad = @()                
foreach ($e in $towerEntries) {
    $k = & $key $e
    if (-not $actualByKey.ContainsKey($k)) { $stale += $e; continue }
    $a = $actualByKey[$k]
    if ($a.file -ne ($e.file -replace '\\', '/') -or $a.name -ne $e.name) { $mismatch += [pscustomobject]@{ entry = $e; head = $a } }

                                        
    $src = Join-Path $lab ($e.file -replace '/', '\')
    if (-not (Test-Path $src)) { $anchorBad += [pscustomobject]@{ tower = $e.tower; bit = $e.bit; why = 'FILE-MISSING' }; continue }
    $body = Find-Body $src $e.name
    if ($null -eq $body) { $anchorBad += [pscustomobject]@{ tower = $e.tower; bit = $e.bit; why = 'NO-DEF' } }
}

                                                 
if (-not (Test-Path $logPath)) {
    [IO.File]::WriteAllText($logPath, "{`"条目`":[]}", (New-Object Text.UTF8Encoding($false)))
}
$log = Get-Content $logPath -Raw -Encoding UTF8 | ConvertFrom-Json
$logRows = @()
if ($null -ne $log.条目) { $logRows = @($log.条目) }

function Get-CurrentFp($e) {
    $src = Join-Path $lab ($e.file -replace '/', '\')
    $body = Find-Body $src $e.name
    if ($null -eq $body) { return '' }
    return $body.fp
}

if ($Report -or $ReportAll) {
    $now = (Get-Date).ToString('o')
    $added = 0
    foreach ($e in $towerEntries) {
        if ($Bit -ge 0 -and $e.bit -ne $Bit) { continue }
        $fp = Get-CurrentFp $e
        if ($fp -eq '') { Say ('SKIP ' + $e.tower + ' bit' + $e.bit + ' 当前行读不到，无法报备'); continue }
        $logRows += [pscustomobject]@{
            tower = $e.tower; bit = $e.bit; file = $e.file; name = $e.name
            fp = $fp; at = $now; by = 'lead'
            kind = $(if ($Change) { 'change' } else { 'init' })
        }
        $added++
        Say ('REPORT ' + $e.tower + ' bit' + $e.bit + ' fp=' + $fp + '  ' + $e.file + ' ' + $e.name)
    }
    $dedup = @(); $idxByKey = @{}
    foreach ($r in $logRows) {
        $k = $r.tower + '#' + $r.bit
        if ($idxByKey.ContainsKey($k)) { $dedup[$idxByKey[$k]] = $r } else { $idxByKey[$k] = $dedup.Count; $dedup += $r }
    }
    $logRows = $dedup
    $log | Add-Member -NotePropertyName 条目 -NotePropertyValue $logRows -Force
    Write-MHJsonAtomic $logPath $log 6
    Say ('报备完成 ' + $added + ' 条 -> ' + $logPath)
    exit 0
}

$unreported = @()
$noReport = @()
foreach ($e in $towerEntries) {
    $fp = Get-CurrentFp $e
    $mine = @($logRows | Where-Object { $_.tower -eq $e.tower -and $_.bit -eq $e.bit })
    if ($mine.Count -eq 0) { $noReport += [pscustomobject]@{ tower = $e.tower; bit = $e.bit; fp = $fp }; continue }
    $latest = $mine[-1]
    if ($latest.fp -ne $fp) {
        $unreported += [pscustomobject]@{ tower = $e.tower; bit = $e.bit; reported = $latest.fp; now = $fp; at = $latest.at }
    }
}

                                        
$towerDateById = @{}
foreach ($a in $actual) { if ($a.towerDate -ne '') { $towerDateById[$a.tower] = $a.towerDate } }
$staleTower = @()
foreach ($e in $towerEntries) {
    $td = $towerDateById[$e.tower]
    if (-not $td) { continue }
    $mine = @($logRows | Where-Object { $_.tower -eq $e.tower -and $_.bit -eq $e.bit })
    if ($mine.Count -gt 1) { $mine = @($mine[-1]) }
    foreach ($m in $mine) {
        if ($m.kind -eq 'init') { continue }
        $at = [datetime]$m.at
        $bd = [datetime]$td
        if ($at -gt $bd) {
            $staleTower += [pscustomobject]@{
                tower = $e.tower; bit = $e.bit; tower_date = $td
                log_at = $at.ToString('yyyy-MM-dd HH:mm:ss')
            }
        }
    }
}

                                             
$unavailable = @{}
foreach ($x in @($unreported) + @($noReport) + @($staleTower)) { $unavailable[($x.tower + '#' + $x.bit)] = $true }
foreach ($x in $anchorBad) { $unavailable[($x.tower + '#' + $x.bit)] = $true }

                                             
$zoneDirs = [ordered]@{ core = @('src', 'boot'); sub = @('lib'); project = @('apps', 'games') }
$coveredFiles = @{}
foreach ($e in $entries) { $coveredFiles[($e.file -replace '\\', '/')] = $true }

$gaps = @()
foreach ($z in $zoneDirs.Keys) {
    if ($Zone -ne '' -and $z -ne $Zone) { continue }
    foreach ($d in $zoneDirs[$z]) {
        $p = Join-Path $lab $d
        if (-not (Test-Path $p)) { continue }
        foreach ($f in (Get-ChildItem $p -Recurse -File -Include '*.fl', '*.c', '*.h' -ErrorAction SilentlyContinue)) {
            $rel = $f.FullName.Substring($lab.Length + 1) -replace '\\', '/'
            if ($rel -match '/(samples|node_modules|archive|tmp)/') { continue }
            if ($f.Extension -in '.fl', '.c', '.h' -and -not $coveredFiles.ContainsKey($rel)) {
                $gaps += [pscustomobject]@{ zone = $z; file = $rel; line = (Get-Content $f.FullName | Measure-Object -Line).Lines }
            }
        }
    }
}
$gaps = @($gaps | Sort-Object zone, file)

                             
$result = [ordered]@{
    actual_bits = $actual.Count
    entries = $entries.Count
    tower_entries = $towerEntries.Count
    special_entries = $specialEntries.Count
    special_bad = @($specialBad)
    not_registered = @($notRegistered)
    stale_entries = @($stale)
    head_mismatch = @($mismatch)
    anchor_bad = @($anchorBad)
    text_drift = @($textDrift)
    unreported_changes = @($unreported)
    never_reported = @($noReport)
    stale_tower = @($staleTower)
    unavailable_assets = @($unavailable.Keys | Sort-Object)
    gap_files = @($gaps)
    verdict = $(if ($notRegistered.Count -eq 0 -and $stale.Count -eq 0 -and $mismatch.Count -eq 0 -and $anchorBad.Count -eq 0 -and $textDrift.Count -eq 0 -and $unreported.Count -eq 0 -and $noReport.Count -eq 0 -and $staleTower.Count -eq 0 -and $specialBad.Count -eq 0) { 'consistent' } else { 'inconsistent' })
}

if ($Zone -eq '') {
    $auditTowers = @($towerEntries | ForEach-Object { $_.tower } | Sort-Object -Unique).Count
    $audit = [ordered]@{ verdict = $result.verdict; at = (Get-Date).ToString('o'); bits = $result.actual_bits; entries = $result.entries; towers = $auditTowers; gaps = $result.gap_files.Count; by = (Get-MHBy) }
    try { Write-MHJsonAtomic (Join-Path $lab 'tmp\mh_audit.json') $audit 4 } catch { }
}

if ($Json) {
    $result | ConvertTo-Json -Depth 8
    if ($result.verdict -ne 'consistent') { exit 1 }
    exit 0
}

Say ('=== 位图校验 ===')
Say ('  塔头位域 ' + $actual.Count + ' 条 / 位图塔位 ' + $towerEntries.Count + ' 条 / 特别位 ' + $specialEntries.Count + ' 条')
Say ('  特别位失效: ' + $specialBad.Count)
foreach ($x in $specialBad) { Say ('    ? ' + $x.id + '  ' + $x.file + '  ' + $x.why) }
Say ('  未登记(塔有表无): ' + $notRegistered.Count)
foreach ($x in $notRegistered) { Say ('    + ' + $x.tower + ' bit' + $x.bit + '  ' + $x.file + ' ' + $x.name) }
Say ('  失效(表有塔无): ' + $stale.Count)
foreach ($x in $stale) { Say ('    - ' + $x.tower + ' bit' + $x.bit + '  ' + $x.file + ' ' + $x.name) }
Say ('  头不一致: ' + $mismatch.Count)
foreach ($x in $mismatch) { Say ('    ! ' + $x.entry.tower + ' bit' + $x.entry.bit + '  表=' + $x.entry.file + ' ' + $x.entry.name + '  头=' + $x.head.file + ' ' + $x.head.name) }
Say ('  锚点查不到: ' + $anchorBad.Count)
foreach ($x in $anchorBad) { Say ('    ? ' + $x.tower + ' bit' + $x.bit + '  ' + $x.why) }
Say ('  文字漂移: ' + $textDrift.Count)
foreach ($x in $textDrift) { Say ('    T ' + $x.tower + ' bit' + $x.bit + '  ' + $x.name + ' / ' + $x.does) }
Say ('  未报备的改动: ' + $unreported.Count)
foreach ($x in $unreported) { Say ('    X ' + $x.tower + ' bit' + $x.bit + '  报备=' + $x.reported + ' 现状=' + $x.now + '  上次报备=' + $x.at) }
Say ('  从未报备: ' + $noReport.Count)
foreach ($x in $noReport) { Say ('    O ' + $x.tower + ' bit' + $x.bit + '  现状fp=' + $x.fp + '  （用 -Report 报备）') }
Say ('  层2 完工后此地被改过: ' + $staleTower.Count)
foreach ($x in $staleTower) { Say ('    S ' + $x.tower + ' bit' + $x.bit + '  塔完工于 ' + $x.tower_date + '，日志 ' + $x.log_at + ' 有报备') }
Say ('  UNAVAILABLE 位域资产: ' + $unavailable.Count)
foreach ($k in ($unavailable.Keys | Sort-Object)) { Say ('    ! ' + $k + ' 修复前不可用') }
Say ('  VERDICT ' + $result.verdict)

Say ''
Say ('=== 空缺（无任何位域覆盖的文件）' + $(if ($Zone -ne '') { '  zone=' + $Zone } else { '' }) + ' ===')
$byZone = $gaps | Group-Object zone
foreach ($g in $byZone) {
    Say ('  [' + $g.Name + '] ' + $g.Count + ' 个文件')
    foreach ($x in $g.Group) { Say ('    ' + $x.file + '  (' + $x.line + ' 行)') }
}
Say ('  空缺合计 ' + $gaps.Count + ' 个文件')

if ($result.verdict -ne 'consistent') { exit 1 }
exit 0
} finally {
    Exit-MHLock 'State'
}
