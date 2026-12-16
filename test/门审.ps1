                                  
 
                                 
 
     
                                                               
                                                               
 
                                                           
                                  
 
                       

param(
    [Parameter(Mandatory = $true)][string]$Tower,
    [switch]$Keep
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.Encoding]::UTF8

$gos_lab = Split-Path $PSScriptRoot -Parent
Set-Location $gos_lab
$gos_towerPath = Join-Path $PSScriptRoot ('facts\' + $Tower + '.fl')
$gos_hlc = Join-Path $gos_lab 'hlc.exe'
$gos_out = Join-Path $gos_lab ('tmp\accept\' + $Tower + '_gate.exe')
New-Item -ItemType Directory -Force -Path (Split-Path $gos_out -Parent) | Out-Null
$gos_enc = New-Object Text.UTF8Encoding($false)
$gos_fail = @()
. (Join-Path $PSScriptRoot 'mh_guard.ps1')

function Say([string]$m) { [Console]::Out.WriteLine($m) }
function Check([string]$name, [bool]$ok, [string]$detail) {
    if ($ok) { Say ('  PASS  ' + $name + '  ' + $detail) }
    else { Say ('  FAIL  ' + $name + '  ' + $detail); $script:gos_fail += $name }
}

$mh_gateOp = '门审 ' + $Tower
if (-not (Enter-MHLock -Name 'Gate' -Op $mh_gateOp -TimeoutMs 600000)) {
    Say 'MH-LOCK-BUSY Gate: 另一场门审正在运行'
    Say 'GATE-SUMMARY 不过 1 项: 锁'
    exit 1
}
$gos_done = $false
$gos_tmpTower = ''

try {
    if (-not (Test-Path $gos_towerPath)) { Say ('FATAL 没有这盏塔: ' + $gos_towerPath); exit 1 }
    $gos_lines = [IO.File]::ReadAllLines($gos_towerPath, [Text.Encoding]::UTF8)
    $gos_orig = [IO.File]::ReadAllText($gos_towerPath, [Text.Encoding]::UTF8)
    $gos_sha0 = (Get-FileHash $gos_towerPath -Algorithm SHA256).Hash

    Say '=== 一、头四要素 ==='
    $gos_h1 = $gos_lines[0]
    Check '署名+建/完时间戳' ($gos_h1 -match '^//\s*f\d+\s+建\s+\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}\S*\s+完\s+\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}') $gos_h1
    $gos_zone = @($gos_lines | Where-Object { $_ -match '^\s*//\s*zone:\s*\S+' }).Count
    Check 'zone 声明' ($gos_zone -eq 1) ('zone 行数=' + $gos_zone)

    $gos_bits = @()
    foreach ($gos_l in $gos_lines) {
        if ($gos_l -match '^\s*//\s*bit(\d+)\s+(\S+\.(?:fl|c|h))\s+(\S+)') {
            $gos_bits += [pscustomobject]@{ bit = [int]$Matches[1]; file = ($Matches[2] -replace '\\', '/'); name = $Matches[3] }
        }
    }
    Check '位域声明' ($gos_bits.Count -ge 1) ('位域数=' + $gos_bits.Count)
    $gos_b0 = $gos_bits[0]
    $gos_src = Join-Path $gos_lab ($gos_b0.file -replace '/', '\')
    $gos_srcSha = if (Test-Path $gos_src) { (Get-FileHash $gos_src -Algorithm SHA256).Hash } else { '' }
    $gos_self = 'test/facts/' + $Tower + '.fl'
    if (-not $gos_orig.Contains($gos_self)) { Say ('FATAL 塔内找不到自引用: ' + $gos_self); exit 1 }
    $gos_tmpName = '_mhgate_' + $Tower + '_' + $PID + '_' + [Guid]::NewGuid().ToString('N').Substring(0, 8) + '.fl'
    $gos_tmpTower = Join-Path $PSScriptRoot ('facts\' + $gos_tmpName)
    $gos_tmpRel = 'test/facts/' + $gos_tmpName
    $gos_base = $gos_orig.Replace($gos_self, $gos_tmpRel)

    try { [void](Update-MHStatus -Tower $Tower -Mode 'start' -Verdict '' -Code $null -TimeoutMs 1500) } catch { }

    Say '=== 二、编译 ==='
    [IO.File]::WriteAllText($gos_tmpTower, $gos_base, $gos_enc)
    $gos_c = & $gos_hlc -o $gos_out $gos_tmpTower 2>&1
    Check 'hlc 编塔' ($LASTEXITCODE -eq 0 -and (Test-Path $gos_out)) ('exit=' + $LASTEXITCODE)

    function RunGate() {
        if (-not (Test-Path $gos_out)) { return @{ out = @(); code = -1 } }
        $gos_o = & $gos_out 2>&1
        return @{ out = @($gos_o); code = $LASTEXITCODE }
    }

    Say '=== 三、基线 ==='
    $gos_baseRun = RunGate
    $gos_maskLine = @($gos_baseRun.out | Where-Object { $_ -match '^MASK ' })
    Check '基线退 42' ($gos_baseRun.code -eq 42) ('exit=' + $gos_baseRun.code + '  ' + ($gos_maskLine -join ' | '))

    Say '=== 四、位域失效（改塔头第 1 个位域的名字）==='
    $gos_headOld = '// bit' + $gos_b0.bit + ' ' + $gos_b0.file + ' ' + $gos_b0.name
    $gos_headInv = '// bit' + $gos_b0.bit + ' ' + $gos_b0.file + ' ' + $gos_b0.name + 'X'
    $gos_t2 = $gos_base.Replace($gos_headOld, $gos_headInv)
    Check '替换生效' ($gos_t2 -ne $gos_base) '头行已改'
    [IO.File]::WriteAllText($gos_tmpTower, $gos_t2, $gos_enc)
    $gos_c2 = & $gos_hlc -o $gos_out $gos_tmpTower 2>&1
    $gos_r2 = RunGate
    $gos_inv = @($gos_r2.out | Where-Object { $_ -match 'BITFIELD-INVALID' })
    Check '报 INVALID' ($gos_inv.Count -ge 1) ($gos_inv -join ' | ')
    Check '退 255' ($gos_r2.code -eq 255) ('exit=' + $gos_r2.code)
    $gos_others = @($gos_r2.out | Where-Object { $_ -match '^BIT\d+ ' -and $_ -notmatch 'INVALID' })
    if ($gos_bits.Count -lt 2) { Say '  N/A   不早退（只有 1 个位域，无从检查）' } else { Check '不早退（其余位仍给结论）' ($gos_others.Count -ge 1) ('其余位结论数=' + $gos_others.Count) }

    Say '=== 五、文件失效（临时塔副本的位域文件指向不存在）==='
    $gos_headMiss = '// bit' + $gos_b0.bit + ' ' + $gos_b0.file + '.missing ' + $gos_b0.name
    $gos_t3 = $gos_base.Replace($gos_headOld, $gos_headMiss)
    Check '替换生效' ($gos_t3 -ne $gos_base) '文件已改'
    [IO.File]::WriteAllText($gos_tmpTower, $gos_t3, $gos_enc)
    $gos_c3 = & $gos_hlc -o $gos_out $gos_tmpTower 2>&1
    $gos_r3 = RunGate
    $gos_miss = @($gos_r3.out | Where-Object { $_ -match '^BITFIELD-INVALID' -and $_ -match 'FILE-MISSING' })
    Check '报 FILE-MISSING' ($gos_miss.Count -ge 1) ($gos_miss -join ' | ')
    Check '失效后仍退 255' ($gos_r3.code -eq 255) ('exit=' + $gos_r3.code)

    Say '=== 六、零残留 ==='
    Check '塔文件还原' ((Get-FileHash $gos_towerPath -Algorithm SHA256).Hash -eq $gos_sha0) ''
    if ($gos_srcSha -ne '') {
        Check '源码未触碰' ((Get-FileHash $gos_src -Algorithm SHA256).Hash -eq $gos_srcSha) $gos_b0.file
    }
    $gos_done = $true

    Say ''
    if ($gos_fail.Count -eq 0) { Say 'GATE-SUMMARY 七项全过'; exit 0 }
    Say ('GATE-SUMMARY 不过 ' + $gos_fail.Count + ' 项: ' + ($gos_fail -join ', ')); exit 1
} finally {
    if ($gos_tmpTower -ne '' -and (Test-Path $gos_tmpTower)) { Remove-Item $gos_tmpTower -Force -ErrorAction SilentlyContinue }
    if (-not $Keep -and (Test-Path $gos_out)) { try { Remove-Item $gos_out -Force -ErrorAction SilentlyContinue } catch { } }
    $mh_v = if ($gos_done -and $gos_fail.Count -eq 0) { 'green' } elseif ($gos_done) { 'red' } else { 'fault' }
    $mh_c = if ($mh_v -eq 'green') { 0 } else { 1 }
    try { [void](Update-MHStatus -Tower $Tower -Mode 'end' -Verdict $mh_v -Code $mh_c -TimeoutMs 2000) } catch { }
    Exit-MHLock 'Gate'
}
