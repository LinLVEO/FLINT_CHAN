                                                    
 
                                                     
                                                       
               
                                                          
                                                                               
                                                                       
                                                    
                                                                                         
 
                              
                     
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

$root = Split-Path -Parent $PSScriptRoot
$srcDir = Join-Path $root 'src'
$codegen = Join-Path $srcDir 'codegen.c'
$slotmapC = Join-Path $srcDir 'slotmap.c'
$slotmapH = Join-Path $srcDir 'slotmap.h'

$fail = 0
function Ok($msg)   { Write-Host "  OK   $msg" }
function Bad($msg)  { Write-Host "  FAIL $msg"; $script:fail++ }

Write-Host ''
Write-Host '===== 映射层审计（帧槽访问的唯一出口）====='
Write-Host ("文件: {0} / {1}" -f $slotmapC, $slotmapH)

                          
$encPat = '-off & 0xFF|\(uint32_t\)\(-off\)'
$cHits = @(Select-String -Path $codegen -Pattern $encPat)
$sHits = @(Select-String -Path $slotmapC -Pattern $encPat)
if ($cHits.Count -eq 0 -and $sHits.Count -gt 0) { Ok ("[1] 帧槽编码只在映射层（codegen.c 0 处，slotmap.c {0} 处）" -f $sHits.Count) }
else { Bad ("[1] 帧槽编码泄漏：codegen.c {0} 处、slotmap.c {1} 处（期望 0 / >0）" -f $cHits.Count, $sHits.Count) }

                               
$oldNames = @('emit_inc_byte_var','emit_dec_byte_var','emit_inc_mem(','emit_dec_mem(',
              'emit_store_rcx_var64','emit_store_rdx_var64','emit_store_r8_var64','emit_store_r9_var64',
              'emit_store_ecx_var','emit_store_edx_var','emit_store_r8d_var','emit_store_r9d_var',
              'emit_movsxd_rcx_var')
$left = @()
foreach ($n in $oldNames) {
    $h = @(Select-String -Path $codegen -Pattern ([regex]::Escape($n)) -CaseSensitive)
    if ($h.Count -gt 0) { $left += ("{0}({1})" -f $n, $h.Count) }
}
if ($left.Count -eq 0) { Ok ("[2] 旧发射器名无残留（查了 {0} 个）" -f $oldNames.Count) }
else { Bad ("[2] codegen.c 仍有旧发射器调用: " + ($left -join ', ')) }

                                                                        
                                              
                                                                                    
                                                              
                                                     
                                                           
                                                      
                                                                      
                                                       
$hText = Get-Content -Raw $slotmapH
$called = @(Select-String -Path $codegen -Pattern '[A-Za-z0-9_]*slot_[A-Za-z0-9_]*\s*\(' -AllMatches -CaseSensitive |
            ForEach-Object { $_.Matches } | ForEach-Object { ($_.Value -replace '\s*\($','') } |
            Sort-Object -Unique | Where-Object { $_ -ne 'slot_marked' })
$undeclared = @($called | Where-Object {
    $hText -notmatch ("(?<![A-Za-z0-9_]){0}(?![A-Za-z0-9_])" -f [regex]::Escape($_)) })
if ($undeclared.Count -eq 0) { Ok ("[3] codegen.c 调用的 slot_* 全部在 slotmap.h 声明（{0} 个）" -f $called.Count) }
else { Bad ("[3] 未声明就调用: " + ($undeclared -join ', ')) }

                 
                                                                               
                                                                   
$astHits = @(Select-String -Path $slotmapC -Pattern '\bNode\b|ND_[A-Z]' -CaseSensitive)
if ($astHits.Count -eq 0) { Ok '[4] 映射层不含 AST 字样（Node / ND_*；大小写敏感匹配）' }
else { Bad ("[4] 映射层出现 AST 字样 {0} 处（槽属性必须由生成层用 slotmap_declare 申报）" -f $astHits.Count) }

                   
$need = @('slotmap_begin_function(','slotmap_declare(','slotmap_note_call(','slotmap_bb_boundary(','slotmap_stats_access(')
$missing = @()
foreach ($n in $need) {
    $h = @(Select-String -Path $codegen -Pattern ([regex]::Escape($n)) -CaseSensitive)
    if ($h.Count -eq 0) { $missing += $n }
}
if ($missing.Count -eq 0) { Ok '[5] 申报接口五件套都在生成层被调用（begin / declare / note_call / bb_boundary / stats 桥）' }
else { Bad ("[5] 生成层未调用: " + ($missing -join ', ')) }

Write-Host ''
$total = 5
if ($fail -eq 0) { Write-Host ("AUDIT PASS -- 映射层纪律符合 {0} / {1}" -f $total, $total); exit 0 }
else { Write-Host ("映射层纪律不符合 {0} / {1}" -f ($total - $fail), $total); exit 1 }
