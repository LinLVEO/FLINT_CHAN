                             
 
     
                                                                                    
                                                             
 
      
                     
                                               
                                          
                                   
                              
 
                                                         

param(
    [Parameter(Mandatory = $true)][string]$Src,
    [Parameter(Mandatory = $true)][string]$Zone,
    [Parameter(Mandatory = $true)][int]$Num,
    [Parameter(Mandatory = $true)][string]$Slug,
    [string]$SampleFrom = '',
    [string]$Funcs = '',
    [switch]$Register
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.Encoding]::UTF8
$ltr_lab = Split-Path $PSScriptRoot -Parent
$ltr_enc = New-Object Text.UTF8Encoding($false)
$ltr_tpl = [IO.File]::ReadAllText("$ltr_lab\test\塔模板.fl", [Text.Encoding]::UTF8)
$ltr_srcPath = Join-Path $ltr_lab ($Src -replace '/', '\')
if (-not (Test-Path $ltr_srcPath)) { Write-Output "FATAL 没有 $Src"; exit 1 }
$ltr_arr = [IO.File]::ReadAllLines($ltr_srcPath, [Text.Encoding]::UTF8)

function Ltr-FindBody([string]$name) {
    $pat = '^\s*(static\s+)?(inline\s+)?(const\s+)?[A-Za-z_][\w:]*(\s+[A-Za-z_][\w:]*)?\s*\*?\s*' + [regex]::Escape($name) + '\s*\('
    $start = -1
    for ($i = 0; $i -lt $ltr_arr.Count; $i++) { if ($ltr_arr[$i] -match $pat) { $start = $i; break } }
    if ($start -lt 0) { return $null }
    $depth = 0; $seen = $false
    for ($i = $start; $i -lt $ltr_arr.Count; $i++) {
        $code = ($ltr_arr[$i] -replace '(?m)//.*$', '')
        foreach ($ch in $code.ToCharArray()) {
            if ($ch -eq '{') { $depth++; $seen = $true }
            elseif ($ch -eq '}') { $depth-- }
        }
        if ($seen -and $depth -le 0) { return @{ start = $start; end = $i } }
    }
    return @{ start = $start; end = $ltr_arr.Count - 1 }
}

. (Join-Path $PSScriptRoot 'mh_guard.ps1')
if (-not (Enter-MHLock -Name 'State' -Op ('立塔 f' + $Num) -TimeoutMs 15000)) { Write-Output 'MH-LOCK-BUSY State: 位图/立塔 正在运行'; exit 2 }
try {

                             
$ltr_names = @()
if ($Funcs -ne '') { $ltr_names = @($Funcs.Split(',') | ForEach-Object { $_.Trim() } | Where-Object { $_ -ne '' }) }
else {
    foreach ($l in $ltr_arr) {
        if ($l -match '^\s*(static\s+)?(inline\s+)?[A-Za-z_][\w:]*\s*\*?\s*([a-z_][\w]*)\s*\(') { $ltr_names += $Matches[3] }
        if ($ltr_names.Count -ge 8) { break }
    }
}
if ($ltr_names.Count -eq 0) { Write-Output "FATAL $Src 里找不到 std:: 函数"; exit 1 }
if ($ltr_names.Count -gt 8) { $ltr_names = $ltr_names[0..7] }

                   
$ltr_bits = @()
$ltr_bodies = ''
$ltr_idx = 0
foreach ($nm in $ltr_names) {
    $b = Ltr-FindBody $nm
    if ($null -eq $b) { Write-Output ("SKIP 找不到定义点: " + $nm); continue }
    $picked = ''
    for ($i = $b.start; $i -le $b.end; $i++) {
        $line = ($ltr_arr[$i] -replace '(?m)//.*$', '').Trim()
        if ($line.Length -le 12) { continue }
        $hitCount = 0
        foreach ($x in $ltr_arr) { if (($x -replace '(?m)//.*$', '').Trim() -eq $line) { $hitCount++ } }
        if ($hitCount -eq 1) { $picked = $line; break }
    }
    if ($picked -eq '') { Write-Output ("SKIP 找不到唯一行: " + $nm); continue }
    $esc = $picked -replace '\\', '\\' -replace '"', '\"'
    $bitNo = $ltr_idx
    $ltr_bits += ('// bit' + $bitNo + ' ' + $Src + ' ' + $nm)
    $ltr_bodies += ('int f' + $Num + '_b' + $bitNo + '() {' + "`n")
    $ltr_bodies += ('  if (f' + $Num + '_cnt("' + $esc + '") != 1) { return 0; }' + "`n")
    $ltr_bodies += ('  return 1;' + "`n}" + "`n`n")
    $ltr_idx++
    if ($ltr_idx -ge 8) { break }
}
if ($ltr_idx -eq 0) { Write-Output "FATAL 一条判据都没提出"; exit 1 }

    
$ltr_now = (Get-Date).ToString('yyyy-MM-ddTHH:mm:sszzz')
$ltr_head = ('// f' + $Num + ' 建 ' + $ltr_now + ' 完 ' + $ltr_now)
$ltr_head += "`n" + ('// zone: ' + $Zone)
$ltr_head += "`n" + ($ltr_bits -join "`n")

    
$ltr_sample = ''
if ($SampleFrom -ne '') {
    $sp = Join-Path $ltr_lab ($SampleFrom -replace '/', '\')
    if (-not (Test-Path $sp)) { Write-Output "FATAL 没有样本 $SampleFrom"; exit 1 }
    $sl = [IO.File]::ReadAllLines($sp, [Text.Encoding]::UTF8)
    $ltr_sample += ('int f' + $Num + '_sample() {' + "`n")
    $ltr_sample += ('  int n = 0;' + "`n  int rc = 0;" + "`n")
    $ltr_sample += ('  g' + $Num + '_smp[0] = 0;' + "`n")
    foreach ($line in $sl) {
        $e = $line -replace '\\', '\\' -replace '"', '\"'
        $ltr_sample += ('  f' + $Num + '_cat(g' + $Num + '_smp, "' + $e + '\n");' + "`n")
    }
    $ltr_sample += ('  n = f' + $Num + '_cat(g' + $Num + '_smp, "");' + "`n")
    $ltr_sample += ('  if (n < 20) { print(["TOWER-FAULT sample-empty\n"]); return 0; }' + "`n")
    $ltr_sample += ('  std::file_write("tmp/f' + $Num + '_sample.fl", g' + $Num + '_smp, n);' + "`n")
    $ltr_sample += ('  rc = std::proc_run_wait("hlc.exe -o tmp/f' + $Num + '_sample.exe tmp/f' + $Num + '_sample.fl");' + "`n")
    $ltr_sample += ('  if (rc != 0) { print(["TOWER-FAULT sample-compile rc=", rc, "\n"]); return 0; }' + "`n")
    $ltr_sample += ('  rc = std::proc_run_wait("tmp/f' + $Num + '_sample.exe");' + "`n")
    $ltr_sample += ('  if (rc != 42) { print(["TOWER-FAULT sample-run rc=", rc, "\n"]); return 0; }' + "`n")
    $ltr_sample += ('  return 1;' + "`n}" + "`n`n")
}

      
$ltr_judge = '  m = 0;' + "`n" + ('  if (f' + $Num + '_take("' + $Src + '") >= 0) {' + "`n")
for ($i = 0; $i -lt $ltr_idx; $i++) {
    $ltr_judge += ('    if (f' + $Num + '_b' + $i + '() == 1) { m = m | ' + [int][math]::Pow(2, $i) + '; }' + "`n")
}
$ltr_judge += ('  }' + "`n")
if ($ltr_sample -ne '') { $ltr_judge += ('  if (f' + $Num + '_sample() == 0) { return 255; }' + "`n") }

    
$ltr_out = $ltr_tpl
$ltr_out = $ltr_out.Replace('//@HEAD@', $ltr_head)
$ltr_out = $ltr_out.Replace('//@BODIES@', $ltr_bodies.TrimEnd())
$ltr_out = $ltr_out.Replace('//@SAMPLE@', $ltr_sample.TrimEnd())
$ltr_out = $ltr_out.Replace('//@JUDGE@', $ltr_judge.TrimEnd())
$ltr_out = $ltr_out -replace 'f180_io_lib', ('f' + $Num + '_' + $Slug)
$ltr_out = $ltr_out -replace 'f180_', ('f' + $Num + '_')
$ltr_out = $ltr_out -replace 'g180_', ('g' + $Num + '_')
$ltr_mask = [int]([math]::Pow(2, $ltr_idx) - 1)
$ltr_out = $ltr_out.Replace('if (m == 255) { return 42; }', ('if (m == ' + $ltr_mask + ') { return 42; }'))
$ltr_out = $ltr_out.Replace('test/facts/f180_io_lib.fl', ('test/facts/f' + $Num + '_' + $Slug + '.fl'))

$ltr_dst = Join-Path $ltr_lab ('test\facts\f' + $Num + '_' + $Slug + '.fl')
Write-MHTextAtomic $ltr_dst $ltr_out
Write-Output ('WROTE ' + $ltr_dst)
Write-Output ('BITS ' + $ltr_idx + ' MASK ' + $ltr_mask + ' SAMPLE ' + $(if ($ltr_sample -ne '') { 'yes' } else { 'none' }))

if ($Register) {
    $mp = Join-Path $ltr_lab 'test\位图.json'
    $map = Get-Content $mp -Raw -Encoding UTF8 | ConvertFrom-Json
    $add = @()
    for ($i = 0; $i -lt $ltr_idx; $i++) {
        $add += [pscustomobject]@{
            id = ('f' + $Num + '#' + $i); tower = ('f' + $Num + '_' + $Slug); bit = $i; zone = $Zone
            file = $Src; name = $ltr_names[$i]; does = $ltr_names[$i]; sample = ('test/facts/f' + $Num + '_' + $Slug + '.fl')
        }
    }
    $map.条目 = @($map.条目) + $add
    Write-MHJsonAtomic $mp $map 6
    Write-Output ('REGISTERED ' + $add.Count)
}
} finally {
    Exit-MHLock 'State'
}
