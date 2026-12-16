                                                                                
 
                 
                                              
                                                                   
 
     
                                                                            
                                                                                                  
                                                                               
 
                
                                                   
                                                    
                                               
                                                       
 
                                    
                                                 
 
                                                                            

param(
    [string]$Tower = '',
    [switch]$All,
    [int]$Shots = 12,
    [int]$Seed = 0,
    [int]$ExpectExit = -1,                                 
    [string]$Out = '',
    [string]$Work = ''
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.Encoding]::UTF8

$lab      = Split-Path $PSScriptRoot -Parent                                              
$factsDir = Join-Path $PSScriptRoot 'facts'                            
$libDir   = Join-Path $lab 'lib'
$hlc      = Join-Path $lab 'hlc.exe'
if ($Work -eq '') { $Work = Join-Path $env:TEMP 'range-lab' }

function Say([string]$m) { [Console]::Out.WriteLine($m) }

if (-not (Test-Path $hlc)) { Say ('FATAL hlc.exe not found: ' + $hlc); exit 2 }

                          
function New-Mirror([string]$tag) {
    $m = Join-Path $Work ('mirror_' + $tag)
    if (Test-Path $m) { Remove-Item $m -Recurse -Force }
    New-Item -ItemType Directory -Force -Path (Join-Path $m 'test\facts') | Out-Null
    Copy-Item $hlc (Join-Path $m 'hlc.exe') -Force
    Copy-Item $libDir (Join-Path $m 'lib') -Recurse -Force
    return $m
}

                                                         
function Complete-Mirror([string]$mirror, [string[]]$inc, [string[]]$dom) {
    foreach ($rel in $inc) {
        $norm = ($rel -replace '/', '\')
                                             
        $dst = Join-Path (Join-Path $mirror 'test\facts') $norm
        $full = [IO.Path]::GetFullPath($dst)
        $dir = Split-Path $full -Parent
        if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
        $srcRel = ($norm -replace '(\.\.\\)+', '')
        $src = Join-Path $lab $srcRel
        if (-not (Test-Path $src)) { $src = Join-Path $factsDir $srcRel }
        if (Test-Path $src) { Copy-Item $src $full -Force }
    }
                                           
    if ($null -ne $dom) {
        foreach ($rel in $dom) {
            $full = Join-Path $mirror $rel
            $dir = Split-Path $full -Parent
            if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
            $src = Join-Path $lab $rel
            if (Test-Path $src) { Copy-Item $src $full -Force }
        }
    }
}

function Get-Includes([string]$text) {
    $out = @()
    foreach ($m in [regex]::Matches($text, '(?m)^\s*include\s+"([^"]+)"')) { $out += $m.Groups[1].Value }
    return $out
}

function Invoke-Tower([string]$mirror, [string]$tower) {
    $mSrc = Join-Path $mirror ('test\facts\' + $tower + '.fl')
    $c = Start-Process -FilePath (Join-Path $mirror 'hlc.exe') -ArgumentList @($mSrc) -NoNewWindow -Wait -PassThru -WorkingDirectory $mirror `
         -RedirectStandardOutput (Join-Path $mirror 'c.out') -RedirectStandardError (Join-Path $mirror 'c.err')
    $ctext = ((Get-Content (Join-Path $mirror 'c.out') -Raw -Encoding UTF8) + (Get-Content (Join-Path $mirror 'c.err') -Raw -Encoding UTF8))
    if ($null -eq $ctext) { $ctext = '' }
    if ($c.ExitCode -ne 0) { return @{ Compile = $false; Text = $ctext.Trim() } }
    $mExe = Join-Path $mirror ('test\facts\' + $tower + '.exe')
    if (-not (Test-Path $mExe)) { return @{ Compile = $false; Text = 'compile=0 but no exe' } }
    $o = Start-Process -FilePath $mExe -NoNewWindow -Wait -PassThru -WorkingDirectory $mirror `
         -RedirectStandardOutput (Join-Path $mirror 'r.out') -RedirectStandardError (Join-Path $mirror 'r.err')
    $so = [IO.File]::ReadAllBytes((Join-Path $mirror 'r.out'))
    return @{ Compile = $true; Exit = $o.ExitCode; Stdout = $so; StdoutText = [Text.Encoding]::UTF8.GetString($so).TrimEnd("`r", "`n") }
}

                            
function Get-Token([string]$line) {
                                                      
    $code = $line
    $q = $line.IndexOf('"')
    $sl = $line.IndexOf('//')
    if ($sl -ge 0 -and ($q -lt 0 -or $sl -lt $q)) { $code = $line.Substring(0, $sl) }
    $cand = @()
    foreach ($m in [regex]::Matches($code, '(?<![A-Za-z0-9_.])\d+(?![A-Za-z0-9_.])')) {
        $cand += [pscustomobject]@{ idx = $m.Index; len = $m.Length; op = 'NUM'; text = $m.Value }
    }
    foreach ($m in [regex]::Matches($code, '<=|>=|==|!=')) {
        $cand += [pscustomobject]@{ idx = $m.Index; len = $m.Length; op = 'CMP'; text = $m.Value }
    }
    foreach ($m in [regex]::Matches($code, '&&|\|\|')) {
        $cand += [pscustomobject]@{ idx = $m.Index; len = $m.Length; op = 'LOG'; text = $m.Value }
    }
    foreach ($m in [regex]::Matches($code, ' \{|[\w\)\]] [-+] [\w\(]')) {
                                           
        $t = $m.Value
        if ($t -match '([-+])') {
            $chr = $Matches[1]
            $off = $t.IndexOf($chr)
            $cand += [pscustomobject]@{ idx = ($m.Index + $off); len = 1; op = 'ARI'; text = $chr }
        }
    }
    return $cand
}

function New-Mutation([string]$line, $tok) {
    switch ($tok.op) {
        'NUM' { $v = [int64]$tok.text; $to = [string]($v + 1); return $to }
        'CMP' { switch ($tok.text) { '<=' { return '<' } '>=' { return '>' } '==' { return '!=' } '!=' { return '==' } } }
        'LOG' { if ($tok.text -eq '&&') { return '||' } return '&&' }
        'ARI' { if ($tok.text -eq '+') { return '-' } return '+' }
    }
    return $null
}

                           
function Measure-Tower([string]$tower) {
    $towerFile = Join-Path $factsDir ($tower + '.fl')
    $isJs = $false
    if (-not (Test-Path $towerFile)) {
        $towerFile = Join-Path $factsDir ($tower + '.js')
        $isJs = $true
    }
    if (-not (Test-Path $towerFile)) { Say ('SKIP tower not found: ' + $tower); return $null }

    $res = [ordered]@{
        tower = $tower; gen_at = (Get-Date).ToString('o')
        tower_file = (Split-Path $towerFile -Leaf)
        tower_sha256 = (Get-FileHash $towerFile -Algorithm SHA256).Hash
        hlc_sha256 = (Get-FileHash $hlc -Algorithm SHA256).Hash
        kind = $(if ($isJs) { 'js' } else { 'fl' })
        baseline_exit = $null; baseline_ok = $false; baseline_is_42 = $false
        domain_mode = ''; domain = @(); shots_planned = $Shots; shots_applied = 0
        detected_exit = 0; detected_compile = 0; detected_stdout = 0; missed = 0; invalid = 0
        mutants = @()
        verdict = ''
    }

    if ($isJs) {
                                                        
        $res.verdict = 'not-measured-js'
        return $res
    }

    $text = [IO.File]::ReadAllText($towerFile, [Text.Encoding]::UTF8)
    $inc = Get-Includes $text

                                          

                         
                                                
                         
                             
    $dom = @()
    foreach ($m in [regex]::Matches($text, '"([^"\r\n]+)"')) {
        $lit = $m.Groups[1].Value
        if ($lit -match '^(src|boot|lib|apps|test)[/\\]') {
            $rel = ($lit -replace '/', '\')
            if (Test-Path (Join-Path $lab $rel)) { $dom += $rel }
        }
    }
    foreach ($rel in $inc) {
        $norm = ($rel -replace '/', '\')
        $srcRel = ($norm -replace '(\.\.\\)+', '')
        $p = Join-Path $lab $srcRel
        if (Test-Path $p) { $dom += $srcRel }
    }
    $dom = @($dom | Sort-Object -Unique)
    if ($dom.Count -eq 0) {
        $res.domain_mode = 'all-lib'
        $dom = @(Get-ChildItem $libDir -File -Filter '*.fl' | ForEach-Object { 'lib\' + $_.Name })
    } else {
        $res.domain_mode = 'include'
    }
    $res.domain = $dom

                                    
    $ctrl = New-Mirror ($tower + '_control')
    Complete-Mirror $ctrl $inc $dom
    Copy-Item $towerFile (Join-Path $ctrl ('test\facts\' + $tower + '.fl')) -Force
    $r0 = Invoke-Tower $ctrl $tower
    if (-not $r0.Compile) {
        $res.verdict = 'baseline-compile-fail'
        Say ('  control COMPILE FAIL: ' + $r0.Text.Substring(0, [Math]::Min(200, $r0.Text.Length)))
        return $res
    }
    $base = $r0.Exit
    if ($ExpectExit -ge 0) { $base = $ExpectExit }
    $res.baseline_exit = $base
    $res.baseline_is_42 = ($base -eq 42)
    $res.baseline_ok = $true
    $baseOut = $r0.Stdout
    Say ('  control: exit=' + $r0.Exit + ' stdout=[' + $r0.StdoutText + ']')

    $rng = [Random]::new($(if ($Seed -ne 0) { $Seed } else { [Environment]::TickCount }))
    $shotN = 0; $tryN = 0
    while ($shotN -lt $Shots -and $tryN -lt ($Shots * 8)) {
        $tryN++
        $rel = $dom[$rng.Next(0, $dom.Count)]
        $full = Join-Path $lab $rel
        if (-not (Test-Path $full)) { continue }
        $lines = [IO.File]::ReadAllLines($full, [Text.Encoding]::UTF8)
        if ($lines.Count -eq 0) { continue }
        $li = $rng.Next(0, $lines.Count)
        $line = $lines[$li]
        if ($line.TrimStart().StartsWith('//')) { continue }
        $cand = @(Get-Token $line)
        if ($cand.Count -eq 0) { continue }
        $tok = $cand[$rng.Next(0, $cand.Count)]
        $to = New-Mutation $line $tok
        if ($null -eq $to -or $to -eq $tok.text) { continue }

        $shotN++
        $newLine = $line.Substring(0, $tok.idx) + $to + $line.Substring($tok.idx + $tok.len)

        $mir = New-Mirror ($tower + '_m' + $shotN)
        Complete-Mirror $mir $inc $dom
        Copy-Item $towerFile (Join-Path $mir ('test\facts\' + $tower + '.fl')) -Force
        $mt = [string[]]$lines.Clone()
        $mt[$li] = $newLine
        [IO.File]::WriteAllText((Join-Path $mir $rel), (($mt -join "`n") + "`n"), (New-Object Text.UTF8Encoding($false)))

        $r = Invoke-Tower $mir $tower
        $v = 'MISSED'
        if (-not $r.Compile) { $v = 'DETECTED_COMPILE' }
        elseif ($r.Exit -ne $base) { $v = 'DETECTED_EXIT' }
        elseif ([Convert]::ToBase64String([byte[]]$r.Stdout) -ne [Convert]::ToBase64String([byte[]]$baseOut)) { $v = 'DETECTED_STDOUT' }

        switch ($v) {
            'DETECTED_EXIT' { $res.detected_exit++ }
            'DETECTED_COMPILE' { $res.detected_compile++ }
            'DETECTED_STDOUT' { $res.detected_stdout++ }
            default { $res.missed++ }
        }
        $res.mutants += [pscustomobject]@{
            id = $shotN; file = $rel; line = ($li + 1); op = $tok.op
            from = $tok.text; to = $to; verdict = $v
            exit_code = $(if ($r.Compile) { $r.Exit } else { $null })
        }
        Say ('  ' + ('{0:D2}' -f $shotN) + ' ' + $rel + ':' + ($li + 1) + ' ' + $tok.op + ' ' + $tok.text + '->' + $to + '  ' + $v)
        Remove-Item $mir -Recurse -Force -ErrorAction SilentlyContinue
    }
    $res.shots_applied = $shotN
    $hit = $res.detected_exit + $res.detected_compile + $res.detected_stdout
    $res.verdict = ('measured hit=' + $hit + '/' + $shotN)
    Remove-Item $ctrl -Recurse -Force -ErrorAction SilentlyContinue
    return $res
}

                         
if ($All) {
    $towers = @(Get-ChildItem $factsDir -File -Filter 'f*.fl' | ForEach-Object { $_.BaseName })
    $towers += @(Get-ChildItem $factsDir -File -Filter 'f*.js' | ForEach-Object { $_.BaseName })
    $towers = @($towers | Sort-Object -Unique)
} else {
    if ($Tower -eq '') { Say 'FATAL need -Tower <name> or -All'; exit 2 }
    $towers = @($Tower)
}

$libSha0 = (Get-FileHash (Join-Path $libDir 'mem_lib.fl') -Algorithm SHA256).Hash
$results = @()
foreach ($t in $towers) {
    Say ('== ' + $t + ' ==')
    $r = Measure-Tower $t
    if ($null -ne $r) {
        $results += $r
        if ($Out -ne '' -and -not $All) {
            $dir = Split-Path $Out -Parent
            if ($dir -and -not (Test-Path $dir)) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
            [IO.File]::WriteAllText($Out, ($r | ConvertTo-Json -Depth 8), (New-Object Text.UTF8Encoding($false)))
            Say ('  json -> ' + $Out)
        }
    }
}

if ($All) {
    $stamp = (Get-Date).ToString('yyyyMMdd-HHmmss')
    $outAll = Join-Path $Work ('range-all-' + $stamp + '.json')
    [IO.File]::WriteAllText($outAll, ($results | ConvertTo-Json -Depth 8), (New-Object Text.UTF8Encoding($false)))
    Say ('all -> ' + $outAll)
    $measured = @($results | Where-Object { $_.verdict -like 'measured*' })
    $hitTot = 0; $shotTot = 0; $missTot = 0
    foreach ($x in $measured) {
        $hitTot += ($x.detected_exit + $x.detected_compile + $x.detected_stdout)
        $shotTot += $x.shots_applied
        $missTot += $x.missed
    }
    Say ('TOTAL towers=' + $results.Count + ' measured=' + $measured.Count + ' other=' + ($results.Count - $measured.Count))
    Say ('TOTAL shots=' + $shotTot + ' detected=' + $hitTot + ' missed=' + $missTot)
}

$libSha1 = (Get-FileHash (Join-Path $libDir 'mem_lib.fl') -Algorithm SHA256).Hash
Say ('real-lib untouched=' + ($libSha0 -eq $libSha1))
exit 0
