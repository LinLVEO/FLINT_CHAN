param(
    [switch]$KeepExe
)

$ErrorActionPreference = 'Continue'
[Console]::OutputEncoding = [Text.Encoding]::UTF8
$root = Split-Path $PSScriptRoot -Parent
Set-Location $root
$hlc = Join-Path $root 'hlc.exe'
$mapPath = Join-Path $PSScriptRoot '位图.json'
$outDir = Join-Path $root 'tmp\tower-verify'

if (-not (Test-Path $hlc)) {
    Write-Output 'tower-verify: hlc.exe missing'
    exit 1
}
if (-not (Test-Path $mapPath)) {
    Write-Output 'tower-verify: bitmap missing'
    exit 1
}

New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$map = Get-Content -Raw -Encoding UTF8 $mapPath | ConvertFrom-Json
$towers = @($map.条目 | Where-Object { $_.tower } | ForEach-Object { $_.tower } | Sort-Object -Unique)
$ok = 0
$bad = 0

foreach ($t in $towers) {
    $src = Join-Path $PSScriptRoot ('facts\' + $t + '.fl')
    $exe = Join-Path $outDir ($t + '.exe')
    $log = Join-Path $outDir ($t + '.log')
    if (-not (Test-Path $src)) {
        $bad++
        Write-Output ('FAIL ' + $t + ' missing-source')
        continue
    }
    $co = & $hlc $src -o $exe 2>&1
    $ce = $LASTEXITCODE
    $ro = @()
    $re = -1
    if ($ce -eq 0 -and (Test-Path $exe)) {
        $ro = & $exe 2>&1
        $re = $LASTEXITCODE
    }
    if ($ce -eq 0 -and $re -eq 42) {
        $ok++
    } else {
        $bad++
        @($co) + @($ro) | Out-File -FilePath $log -Encoding UTF8
        Write-Output ('FAIL ' + $t + ' compile=' + $ce + ' run=' + $re)
    }
    if (-not $KeepExe -and (Test-Path $exe)) {
        Remove-Item -Force $exe -ErrorAction SilentlyContinue
    }
}

$total = $towers.Count
Write-Output ('towers total=' + $total + ' passed=' + $ok + ' failed=' + $bad)
Write-Output ('通过 ' + $ok + ' / 失败 ' + $bad)
if ($bad -gt 0 -or $total -eq 0) { exit 1 }
exit 0
