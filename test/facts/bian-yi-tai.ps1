# bian-yi-tai.ps1 (mutation bench) -- ASCII only, no BOM.
#
# WHAT IT DOES: applies one literal source mutation at a time to a COPY of a lib file,
# inside a throw-away mirror of the repo, and runs an EXISTING tower (<Probe>) against it
# with test\facts\facts-run.ps1.  The real repo is never touched: the mirror is
# %TEMP%\mist-mut\<probe>_<mutant-id>\ and is rebuilt for every mutant.
#
# WHY A MIRROR AND NOT THE REAL FILE: a tower must be measured against a bad implementation
# while the good implementation stays available.  Mirror = zero restore risk, and the SHA256 of
# the real lib file is printed before/after so "I never touched it" is evidence, not a promise.
#
# WHY THE APPLY STEP FAILS LOUDLY: the classic false conclusion is "mutant not detected" when in
# truth the replacement never applied (upstream text drifted).  A mutant whose literal body is
# found 0 times or >1 times is reported SKIP-STALE and the run is marked failed, never green.
#
# USAGE:
#   powershell -NoProfile -ExecutionPolicy Bypass -File test\facts\bian-yi-tai.ps1 `
#       -Probe f154_memlib -LibFile mem_lib.fl -Mutants test\facts\mu-memlib.json -ExpectExit 42
#
# -Mutants is a JSON array: [{"id":"m1","from":"<literal>","to":"<literal>","note":"..."}]
# Exit code: 0 = every mutant applied AND the probe went RED for it; 1 = something did not hold
#            (stale mutant, or a mutant the tower did not detect -> that is a finding, not a pass).
#
# NOTE ON SHARED SCRATCH: facts-run.ps1 uses %TEMP%\dsh-assert\work\<probe>_<compiler> for BOTH
# the real probe and any mirror with the same probe name, so this bench must NOT run at the same
# time as a real gate over the same probe.  Run it alone.

param(
    [Parameter(Mandatory = $true)][string]$Probe,
    [Parameter(Mandatory = $true)][string]$LibFile,
    [Parameter(Mandatory = $true)][string]$Mutants,
    [int]$ExpectExit = 42
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.Encoding]::UTF8

$factsDir = $PSScriptRoot
$lab      = Split-Path (Split-Path $factsDir -Parent) -Parent
$libDir   = Join-Path $lab 'lib'
$tmpRoot  = Join-Path $env:TEMP 'mist-mut'
$scratch  = Join-Path $env:TEMP 'dsh-assert'

function Say([string]$m) { [Console]::Out.WriteLine($m) }

if (-not (Test-Path (Join-Path $libDir $LibFile))) { Say ("FATAL lib not found: " + (Join-Path $libDir $LibFile)); exit 2 }
if (-not (Test-Path (Join-Path $factsDir ($Probe + '.fl')))) { Say ("FATAL probe not found: " + $Probe); exit 2 }
$mutPath = $Mutants
if (-not (Test-Path $mutPath)) { $mutPath = Join-Path $factsDir $Mutants }
if (-not (Test-Path $mutPath)) { Say ("FATAL mutants file not found: " + $Mutants); exit 2 }

$libPath = Join-Path $libDir $LibFile
$sha0 = (Get-FileHash $libPath -Algorithm SHA256).Hash
$pristine = [IO.File]::ReadAllText($libPath, [Text.Encoding]::UTF8)
$list = Get-Content $mutPath -Raw -Encoding UTF8 | ConvertFrom-Json

Say ("bench probe=" + $Probe + " lib=" + $LibFile + " mutants=" + $list.Count + " expect_exit=" + $ExpectExit)
Say ("bench lib_sha256_before=" + $sha0.Substring(0, 16))

function New-Mirror([string]$mutId) {
    $m = Join-Path $tmpRoot ($Probe + '_' + $mutId)
    if (Test-Path $m) { Remove-Item $m -Recurse -Force }
    New-Item -ItemType Directory -Force -Path (Join-Path $m 'lib'), (Join-Path $m 'test\facts') | Out-Null
    Copy-Item (Join-Path $lab 'hlc.exe') (Join-Path $m 'hlc.exe') -Force
    Get-ChildItem $libDir -File -Filter '*.fl' | Copy-Item -Destination (Join-Path $m 'lib') -Force
    Copy-Item (Join-Path $factsDir ($Probe + '.fl')) (Join-Path $m 'test\facts') -Force
    Copy-Item (Join-Path $factsDir 'facts-run.ps1') (Join-Path $m 'test\facts') -Force
    return $m
}

function Run-Probe([string]$mirror) {
    $out = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $mirror 'test\facts\facts-run.ps1') `
        -Probe $Probe -Compiler flint -ExpectExit $ExpectExit 2>&1 | Out-String
    $code = $LASTEXITCODE
    $mask = -1
    $m = [regex]::Match($out, 'mask=(\d+)')
    if ($m.Success) { $mask = [int]$m.Groups[1].Value }
    $pex = -1
    $p = [regex]::Match($out, 'program_exit=(\d+)')
    if ($p.Success) { $pex = [int]$p.Groups[1].Value }
    return @{ Runner = $code; Mask = $mask; ProgExit = $pex; Text = $out }
}

# control run: pristine copy must be GREEN, otherwise every red below proves nothing
$ctrl = New-Mirror 'control_pristine'
$rc = Run-Probe $ctrl
Say ("control pristine: runner_exit=" + $rc.Runner + " program_exit=" + $rc.ProgExit + " mask=" + $rc.Mask +
     " verdict=" + $(if ($rc.Runner -eq 0) { 'GREEN(as required)' } else { 'RED(!! bench invalid)' }))
if ($rc.Runner -ne 0) { Say 'FATAL control run is not green -- nothing measured below is meaningful'; exit 2 }

$rows = @()
$bad = 0
foreach ($mu in $list) {
    $from = [string]$mu.from
    $to = [string]$mu.to
    $n = ([regex]::Matches($pristine, [regex]::Escape($from))).Count
    if ($n -ne 1) {
        Say ("  " + $mu.id + ": SKIP-STALE literal found " + $n + " times (need exactly 1)")
        $rows += [pscustomobject]@{ id = $mu.id; status = 'SKIP-STALE'; hits = $n; mask = $null; dropped = $null; note = $mu.note }
        $bad++
        continue
    }
    $mirror = New-Mirror $mu.id
    $mp = Join-Path $mirror ('lib\' + $LibFile)
    $text = [IO.File]::ReadAllText($mp, [Text.Encoding]::UTF8)
    $new = $text.Replace($from, $to)
    [IO.File]::WriteAllText($mp, $new, (New-Object Text.UTF8Encoding($false)))
    $r = Run-Probe $mirror
    $status = 'MISSED'
    if ($r.Runner -ne 0) { $status = 'DETECTED' } else { $bad++ }
    $dropped = $null
    if ($r.Mask -ge 0) { $dropped = 255 - $r.Mask }
    $rows += [pscustomobject]@{ id = $mu.id; status = $status; hits = 1; mask = $r.Mask; dropped = $dropped; note = $mu.note }
    Say ("  " + $mu.id + ": " + $status + " runner_exit=" + $r.Runner + " program_exit=" + $r.ProgExit +
         " mask=" + $r.Mask + " bits_dropped=" + $dropped)
}

$sha1 = (Get-FileHash $libPath -Algorithm SHA256).Hash
Say ("bench lib_sha256_after =" + $sha1.Substring(0, 16) + " untouched=" + ($sha0 -eq $sha1))

Say ''
Say 'id            status        mask  dropped  note'
foreach ($r in $rows) {
    $dn = ''
    if ($null -ne $r.dropped) { $dn = $r.dropped }
    Say (('{0,-13} {1,-11} {2,5} {3,8}  {4}' -f $r.id, $r.status, $r.mask, $dn, $r.note))
}
$csv = Join-Path $tmpRoot ('result-' + $Probe + '.csv')
$rows | Export-Csv -NoTypeInformation -Encoding UTF8 $csv
Say ("result csv: " + $csv)
if ($scratch -and (Test-Path $scratch)) { Say ('note: facts-run scratch shared at ' + $scratch + ' -- do not run this bench concurrently with real gates') }
if ($bad -ne 0) { Say ('RESULT FAIL mutants_not_all_detected_or_stale=' + $bad); exit 1 }
Say 'RESULT OK every applied mutant was detected'
exit 0
