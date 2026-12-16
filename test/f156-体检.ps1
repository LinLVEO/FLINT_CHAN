                                           
 
                                                                                         
                                              
                                                            
                                                               
 
                                            
                                         
                                                              

$ErrorActionPreference = 'Stop'
$testDir = $PSScriptRoot
$root    = Split-Path -Parent $testDir
$mainC   = Join-Path $root 'src\main.c'
$judgeJs = Join-Path $testDir 'facts\f156_cli_contract.js'
$work    = Join-Path $root 'tmp\f156\bodycheck'
$prodHlc = Join-Path $root 'hlc.exe'
$env:PATH = "E:\mingw64\bin;$env:PATH"

$srcList = @('src\main.c','src\parse.c','src\codegen.c','src\pe.c','src\slotmap.c','src\tokenize.c','src\debug.c')

New-Item -ItemType Directory -Force -Path $work | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$backup = Join-Path $work "main.c.bak-$stamp"
Copy-Item $mainC $backup
$h0Main = (Get-FileHash $mainC -Algorithm SHA256).Hash
$h0Hlc  = (Get-FileHash $prodHlc -Algorithm SHA256).Hash
$h0Bak  = (Get-FileHash $backup -Algorithm SHA256).Hash

function Invoke-Tower([string]$hlc) {
  $env:F156_JUDGE = $judgeJs
  $env:F156_HLC   = $hlc
  $env:F156_TMP   = Join-Path $work 'probe'
  $txt = & node -e "const {judge}=require(process.env.F156_JUDGE);const r=judge(process.env.F156_HLC,{tmp:process.env.F156_TMP});console.log('MASK='+r.mask);console.log('DEAD='+r.bits.filter(b=>!b.on).map(b=>b.bit).join(','));" 2>&1
  $mask = -1
  foreach ($line in $txt) {
    if ($line -match '^MASK=(-?\d+)$') { $mask = [int]$Matches[1] }
    if ($line -match '^DEAD=(.*)$')    { $dead = $Matches[1] }
  }
  return [pscustomobject]@{ Mask = $mask; Dead = $dead; Raw = ($txt -join ' ') }
}

function Build-Mutant([string]$out) {
  if (Test-Path $out) { Remove-Item $out -Force }
  Push-Location $root
  try {
    $log = & gcc -O2 -w -o $out @srcList -Isrc 2>&1
    $code = $LASTEXITCODE
  } finally { Pop-Location }
  return [pscustomobject]@{ Code = $code; Log = (($log | Select-Object -First 6) -join ' / ') }
}

                                                    
                                                                   
$M = @(
  @{ name = 'M0 只改源码不重编（边界：塔判二进制不判文本）'
     from = 'if (tok_only) { print_tokens(all); return 0; }'
     to   = 'if (tok_only) { print_tokens(all); return 0; }  // f156 M0: 纯注释级改动，不重编'
     want = 127; rebuild = $false },
  @{ name = 'M1 吞掉 -t（改为继续全量编译，于是写产物）'
     from = 'if (tok_only) { print_tokens(all); return 0; }'
     to   = 'if (tok_only) { tok_only = false; }'
     want = 62; rebuild = $true },
  @{ name = 'M2 无参调用退出码 1 -> 0（"没给参数"变成成功）'
     from = 'if (argc < 2) { usage(); return 1; }'
     to   = 'if (argc < 2) { usage(); return 0; }'
     want = 125; rebuild = $true },
  @{ name = 'M3 -o 被吞（吃掉参数但不设 out_path）'
     from = 'else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) out_path = argv[++i];'
     to   = 'else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) { i++; }'
     want = 111; rebuild = $true },
  @{ name = 'M4 未知参数被静默丢弃（- 开头的被跳过）'
     from = "    else {`r`n      if (nfiles >= 32) { fprintf(stderr, ""hlc: 源文件最多 32 个\n""); return 1; }`r`n      files[nfiles++] = argv[i];`r`n    }"
     to   = "    else {`r`n      if (argv[i][0] != '-') { files[nfiles++] = argv[i]; }`r`n    }"
     want = 119; rebuild = $true }
)

$rows = @()
$fails = 0
try {
                                
  $base = Invoke-Tower $prodHlc
  $baseOk = ($base.Mask -eq 127)
  if (-not $baseOk) { $fails++ }
  $rows += [pscustomobject]@{ 变异 = '基线：生产 hlc.exe'; 期望 = 127; 实测 = $base.Mask; 灭的位 = $base.Dead; 结论 = $(if ($baseOk) { '绿（符合预期）' } else { '红 —— 基线不绿，体检作废' }) }

  $mi = -1
  foreach ($m in $M) {
    $mi++
    $txt = Get-Content -Raw -LiteralPath $mainC
    if (-not $txt.Contains($m.from)) {
      $rows += [pscustomobject]@{ 变异 = $m.name; 期望 = $m.want; 实测 = 'n/a'; 灭的位 = ''; 结论 = '补丁锚点没命中 —— 源码已漂，本行作废' }
      $fails++
      continue
    }
    [System.IO.File]::WriteAllText($mainC, $txt.Replace($m.from, $m.to), (New-Object System.Text.UTF8Encoding($false)))
    $exe = Join-Path $work ("mutant-$mi.exe")
    if ($m.rebuild) {
      $b = Build-Mutant $exe
      if ($b.Code -ne 0 -or -not (Test-Path $exe)) {
        $rows += [pscustomobject]@{ 变异 = $m.name; 期望 = $m.want; 实测 = 'n/a'; 灭的位 = ''; 结论 = "变异体编译失败：$($b.Log)" }
        $fails++
        Copy-Item $backup $mainC -Force
        continue
      }
      $r = Invoke-Tower $exe
    } else {
      $r = Invoke-Tower $prodHlc                     
    }
    $ok = ($r.Mask -eq $m.want)
    if (-not $ok) { $fails++ }
    $rows += [pscustomobject]@{ 变异 = $m.name; 期望 = $m.want; 实测 = $r.Mask; 灭的位 = $r.Dead; 结论 = $(if (-not $ok) { '与预期不符' } elseif ($m.want -eq 127) { '绿（基线/边界，符合预期）' } else { '红（符合预期）' }) }
    Copy-Item $backup $mainC -Force
  }
} finally {
  Copy-Item $backup $mainC -Force
  Remove-Item Env:F156_JUDGE, Env:F156_HLC, Env:F156_TMP -ErrorAction SilentlyContinue
}

            
$h1Main = (Get-FileHash $mainC -Algorithm SHA256).Hash
$h1Hlc  = (Get-FileHash $prodHlc -Algorithm SHA256).Hash
$restored = ($h1Main -eq $h0Main) -and ($h1Hlc -eq $h0Hlc) -and ($h0Main -eq $h0Bak)
if (-not $restored) { $fails++ }

                           
$final = Invoke-Tower $prodHlc
if ($final.Mask -ne 127) { $fails++ }

$rows | Format-Table -AutoSize | Out-String -Width 200 | Write-Host
$logPath = Join-Path $testDir 'facts\f156-体检.log'
$logLines = @()
$logLines += "# f156 体检实跑记录（本文件由 test\f156-体检.ps1 生成，勿手改）"
$logLines += ("# 时间: " + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + "  主机: " + $env:COMPUTERNAME)
$logLines += ("# 命令: pwsh -NoProfile -File test\f156-体检.ps1")
$logLines += ($rows | Format-Table -AutoSize | Out-String -Width 200)
$logLines += "---- SHA256 复原核对 ----"
$logLines += ("src\main.c 前 : " + $h0Main)
$logLines += ("src\main.c 后 : " + $h1Main)
$logLines += ("备份(改前)   : " + $h0Bak)
$logLines += ("hlc.exe  前 : " + $h0Hlc)
$logLines += ("hlc.exe  后 : " + $h1Hlc)
$logLines += ("复原一致     : " + $restored)
$logLines += ("复原后塔     : mask=" + $final.Mask + "（须 127）")
$logLines += ("体检结论     : " + $(if ($fails -eq 0) { '全部符合预期（基线绿 / 4 变体红且灭位精确 / M0 绿为已知边界 / 复原绿）' } else { "$fails 项不符预期" }))
$logLines = $logLines -join "`r`n"
Set-Content -LiteralPath $logPath -Value $logLines -Encoding utf8BOM
Write-Host "---- SHA256 复原核对 ----"
Write-Host ("src\main.c 前 : {0}" -f $h0Main)
Write-Host ("src\main.c 后 : {0}" -f $h1Main)
Write-Host ("备份(改前)   : {0}" -f $h0Bak)
Write-Host ("hlc.exe  前/后: {0} / {1}" -f $h0Hlc, $h1Hlc)
Write-Host ("复原一致     : {0}" -f $restored)
Write-Host ("复原后塔     : mask={0}（须 127）" -f $final.Mask)
Write-Host ("---- 体检结论：{0} ----" -f $(if ($fails -eq 0) { '全部符合预期（基线绿 / 4 变体红且灭位精确 / M0 绿为已知边界 / 复原绿）' } else { "$fails 项不符预期" }))
Write-Host ("备份留存: {0}" -f $backup)
exit $(if ($fails -eq 0) { 0 } else { 1 })
