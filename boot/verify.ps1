                                                            
                                                                      
                                            
                                            
                                                    
                                  
                               
                                                 
                                                               
                                                       
                                                            
                                                                  
                                                       
                                            
                                                                
                                                                    
                                                          
                                                       
                                              
                                                                    
                                                                    
                                                 
                                                             
                                                      
                                                                     
                                                                      
                                                                 
                                                                                 
                                                                                
                                                                                  
                                                                    
                                                              
                                                                
                                                                                      
                                                                                 
                                                                                 
                                        
                                                                                      
                                                                   
                                                                       
                                                                 
                                                                                       
                                                                     
                                                                              
                                                                                   
                                                                                   
                                                                                   
                                                                     
                                                                  
                                                                                         
                                                                                  
                                                                               
                                                                                     
                                                                           
                                                                      
                                                                                       
                                                                           
                                                                                  
                                                                   
                                                                             
                                                                            
                                                                                
                                                                       
                                                                              
                                                               
                                                                            
                                                                
                                                               
                                                                                   
                                                             
                                                                    
                                                                                 
                                                                   
                                                                       
                                                                
                                                                          
                                              
                                                                             
                                                           
                                                         
                                                                
                                        
                                                                            
                                                                              
                                                                       
                                                                                    
                                                                              
                                                                             
                                                                                                
                                                                          
                                                                                         
                                                                            
                                                                                 
                                                                                 
                                                                 
                                                                          
                                                                   
                                                                        
                                                                         
                      

$ErrorActionPreference = 'Stop'
$bootDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$root = Split-Path -Parent $bootDir
$flint = Join-Path $root 'hlc.exe'
$boot = Join-Path $bootDir 'b1_emit.exe'
$parseExe = Join-Path $bootDir 'b1_parse.exe'
$samples = Join-Path $bootDir 'samples'
                                                              
New-Item -ItemType Directory -Force -Path (Join-Path $root 'test\tmp') | Out-Null

$pass = 0; $fail = 0
function Ok($msg) { Write-Host "  OK   $msg"; $script:pass++ }
function Bad($msg) { Write-Host "  FAIL $msg"; $script:fail++ }

      
foreach ($src in @('b1_emit.fl', 'b1_parse.fl')) {
  & $flint (Join-Path $bootDir $src) | Out-Null
  if ($LASTEXITCODE -ne 0) { Bad "编译 $src"; } else { Ok "编译 $src" }
}
if ($fail -gt 0) { Write-Host "重建失败，中止"; exit 1 }

             
& $parseExe
if ($LASTEXITCODE -eq 0) { Ok 'parser 自测（全部断言通过）' } else { Bad "parser 自测 exit=$LASTEXITCODE" }

                                                                                             
$pos = [ordered]@{
  s1 = 42; s2 = 7; s3 = 9; s4 = 3; s5 = -3; s6 = 6
  s7 = 42; s8 = 12; s9 = 6; s10 = 15; s11 = 5; s12 = 10
  f1 = 42; f2 = 42; f3 = 42; f4 = 42; f5 = 42; f6 = 42; f7 = 42
  w1 = 45; w2 = 55; w3 = 42; w4 = 42; w5 = 15; w6 = 42; w7 = 42; w8 = 42; w9 = 42
  a1 = 42; a2 = 42; a3 = 42; a4 = 42; a5 = 42; a6 = 42; a7 = 55; a8 = 42; a9 = 42
  st1 = 42; st2 = 42; st3 = 42; st4 = 42; st5 = 42; st6 = 42; st7 = 42; st8 = 42
  inc1 = 42; ap1 = 42; pr1 = 42; real1 = 42
  real2 = 0; real3 = 42; api2 = 42
  t_bit = 23; t_addr = 42; t_callstmt = 42
  t_arr2 = 42; t_ptr2 = 42; t_str2 = 42
  b2j1 = 42; b2j2 = 42; b2j3 = 42; b2j4 = 42; b2j5 = 42; b2j6 = 42; b2j7 = 42
  b2k1 = 42; b2k2 = 42; b2k3 = 42; b2k4 = 42; b2k5 = 42
  b2l1 = 42; b2l2 = 42; b2l3 = 42; b2l4 = 42; b2l5 = 42; b2l6 = 42
  b2m1 = 42
  b2n1 = 42; b2n2 = 42
  b2o1 = 42
  b2p1 = 42
  b2q1 = 42
  b2q2 = 42
  b2r1 = 42
  b2s1 = 42
  b2v1 = 42
  b2x1 = 42
  b2y0 = 42
  b2y1 = 42
  b2y2 = 42
  b3a1 = 42; b3a2 = 42; b3b1 = 42
  b4a1 = 42; b4a2 = 42; b4a3 = 42; b4a4 = 42
  b4b1 = 42; b4b2 = 42; b4b3 = 42
  b5a1 = 42
  b5b1 = 42
  sarp1 = 18337                                                                                            
  b6b1 = 42; b6b2 = 42
                                                                      
                                          
  dir1a = 42; dir1b = 42
                                                                   
  dir2 = 42
                                            
  dir3 = 42
                                                                       
                                          
  reg1 = 42; reg2 = 42; reg3 = 42; reg4 = 42; reg5 = 42
                                                                           
                                                            
                                                    
  fus1 = 42; fus2 = 42
                                                            
                                                               
                                                
                                     
  fus3 = 42
                                                                            
                                                                                   
                                                           
                                                                      
  cmp1 = 42
                                                                  
                                                                    
                                                      
                                                      
  par1 = 42
                                                                   
                                                                       
                                                                         
                                                                 
                                                  
                                                        
                                
                                                         
                                                                            
                                                                          
  cmp2 = 42
                                                             
                                                                          
                                                                        
                                                              
                                                        
                                                                            
                                      
                                       
                                                                   
                                                                                                    
                                              
  div1 = 42
                                                                                      
                                                                                            
                                                                               
                                                                 
                                                                                     
                                                                    
                                                
                                                                 
                                                                                        
                                                                           
                                                                        
                                                         
  shf1 = 42
                                                                                  
                                                                                
                                                                   
                                                                     
                                                                       
                                                                
                                                                           
                                         
                                                                              
                                                                                                   
                                                                
  mem1 = 42
                                                                                     
                                                                                               
                                                                         
                                                                              
                                                                          
                                                
                                                                                                         
                                                                                      
                                                                               
                                                                         
  sib1 = 42
                                                                                                        
                                                                     
                                                                    
                                                                   
                                                                       
                                                                                      
                                                                   
                                                
                                                                                             
                                                    
  acc1 = 42
                                                                              
                                                                                      
                                                                           
                                                                            
                                                                                           
                                                                   
                                                                                    
                                                                     
                                                          
                                                                                     
                                                              
                                                                          
                                                                               
  acc2 = 42
  me1 = 42; me2 = 42; me3 = 42; me4 = 42                                              
                                                                           
                                                                                                  
                                                                     
                                                             
  b1c1 = 42
                                                                     
                                                                     
                                                    
  b1c2 = 42
}
                                                                 
                                                                      
                              
                                                  
                                                   
                                                                             
                                                            
                                                                               
                                                                                 
                                                                           
$samplesDir = Join-Path $root 'test\samples'
$posSamples = [ordered]@{
  ctrl4 = 5050; ctrl5 = 285; dbgcond = 6; fn9 = 10
  arr3 = 21; char7 = 8866; ptr2 = 99; st2 = 80; st7 = 5
  sarr1 = 59; sarr3 = 15
  sfield1 = 63
  decl1 = 6; multi_init = 6
                                                                          
                                                                             
                                                                           
                              
  global1 = 255
                                                                               
  loopctl1 = 255
                                                      
                                                          
                                                                     
                                                                       
  apimod2 = 42; bigarr1 = 42
                                                                       
                                                                      
                                                                              
  flgui1 = 42
                                                                      
                                             
  flgui2 = 42
                                                                             
  flgui3 = 42
}
Push-Location $bootDir
foreach ($k in $posSamples.Keys) {
  Remove-Item (Join-Path $samplesDir "$k.exe") -ErrorAction SilentlyContinue
  & $boot (Join-Path $samplesDir "$k.fl") | Out-Null
  if ($LASTEXITCODE -ne 0) { Bad "boot 编译 $k（exit=$LASTEXITCODE）"; continue }
  & (Join-Path $samplesDir "$k.exe")
  if ($LASTEXITCODE -eq $posSamples[$k]) { Ok "$k 产物退出码 $($posSamples[$k])" }
  else { Bad "$k 产物退出码 $LASTEXITCODE 期望 $($posSamples[$k])" }
}
Pop-Location
Push-Location $bootDir
foreach ($k in $pos.Keys) {
  & $boot "samples\$k.fl" | Out-Null
  if ($LASTEXITCODE -ne 0) { Bad "boot 编译 $k（exit=$LASTEXITCODE）"; continue }
  & "samples\$k.exe"
  if ($LASTEXITCODE -eq $pos[$k]) { Ok "$k 产物退出码 $($pos[$k])" }
  else { Bad "$k 产物退出码 $LASTEXITCODE 期望 $($pos[$k])" }
}

                   
foreach ($n in @('bad', 'nf1', 'nf2', 'nf3', 'nf4', 'nf5', 'nw1', 'nw2', 'nw3', 'nw4',
                 'na1', 'na2', 'na3', 'na4', 'na5',
                 'ns1', 'ns2', 'ns3', 'ns4', 'ns5', 'ns6', 'ns7',
                 'nb1', 'nb2', 'nb3', 'nb5', 'nb6', 'nb7', 'nb8', 'nb9',
                 'nb10', 'nb11', 'nb12', 'nb13', 'nb14', 'nb15', 'nb16', 'nb17', 'nb18', 'nb19', 'nb20', 'nb21',
                 'nb22', 'nb23', 'nb24', 'nb25', 'nb27', 'nb28',
                 'nb29', 'nb30', 'nb31', 'nb32', 'nb34', 'nb35', 'nb36', 'nb37', 'nb38', 'nb39')) {
  & $boot "samples\$n.fl" | Out-Null
  if ($LASTEXITCODE -ne 0) { Ok "负例 $n 正确报错（exit=$LASTEXITCODE）" }
  else { Bad "负例 $n 竟然编译成功" }
}
Pop-Location

                                                                   
                                                                                              
                                                                                           
                                                                                  
                                                                                   
                                                                                     
                                                        
foreach ($n in @('nb34', 'nb35', 'nb36', 'nb37', 'nb38', 'nb39')) {
  & $flint (Join-Path $bootDir "samples\$n.fl") | Out-Null
  if ($LASTEXITCODE -ne 0) { Ok "$n 真 flint 侧同样拒绝（双端口径一致）" }
  else { Bad "$n 真 flint 侧竟然编译通过 —— 口径不一致" }
}

                                                     
                                                                                
                                                                               
                                                                                 
Copy-Item (Join-Path $bootDir 'b1_emit.fl') (Join-Path $bootDir 'self1.fl') -Force
Copy-Item (Join-Path $bootDir 'b1_emit.fl') (Join-Path $bootDir 'self2.fl') -Force
Push-Location $bootDir
& $boot "self1.fl" | Out-Null
if ($LASTEXITCODE -ne 0) { Bad "boot 编译自身源码（self1.fl）" }
else {
  Ok 'boot 编译自身源码（self1.exe）'
  & ".\self1.exe" "samples\s1.fl" | Out-Null
  if ($LASTEXITCODE -ne 0) { Bad "自产编译器编译 s1.fl" }
  else {
    & "samples\s1.exe"
    if ($LASTEXITCODE -eq 42) { Ok '自产编译器产物 s1.exe 退出码 42' }
    else { Bad "自产编译器产物 s1.exe 退出码 $LASTEXITCODE" }
  }
  & ".\self1.exe" "self2.fl" | Out-Null
  if ($LASTEXITCODE -ne 0) { Bad "自产编译器编译自身（第二代）" }
  else {
    Ok '自产编译器编译自身（self2 第二代）'
                                                     
                                                           
    $h1 = (Get-FileHash (Join-Path $bootDir 'self1.exe') -Algorithm SHA256).Hash
    $h2 = (Get-FileHash (Join-Path $bootDir 'self2.exe') -Algorithm SHA256).Hash
    if ($h1 -eq $h2) { Ok "自举不动点：self1.exe 与 self2.exe 字节相同（SHA256 $($h1.Substring(0,16))…）" }
    else { Bad "自举不动点破裂：self1.exe=$h1 vs self2.exe=$h2（两代发射结果不一致）" }
  }
}
Pop-Location

                                                 
                                                
$diff = @('b2j1', 'b2j2', 'b2j3', 'b2j4', 'b2j5', 'b2j6', 'b2j7', 't_arr2', 't_ptr2', 'st6',
          'b2k1', 'b2k2', 'b2k3', 'b2k4', 'b2k5', 'b2l1', 'b2l2', 'b2l3', 'b2l4', 'b2l5', 'b2l6', 'b2m1',
          'b2n1', 'b2n2', 'b2o1', 'b2p1', 'b2q1', 'b2q2', 'b2r1', 'b2s1', 'b2v1', 'b2x1', 'b2y0', 'b2y1', 'b2y2',
          'b3a1', 'b3a2', 'b3b1',
          'b4a1', 'b4a2', 'b4a3', 'b4a4',
          'b4b1', 'b4b2', 'b4b3', 'rev5b',
          'b5b1',
                                                                               
                                                                           
                                                                                          
          'me1', 'me2', 'me3', 'me4',                                        
          'sarp1',                                                                                      
          'b6b2',                                                                                 
          'dir1a', 'dir1b', 'dir2', 'dir3',                                                     
          'reg1', 'reg2', 'reg3', 'reg4', 'reg5',                                      
          'fus1', 'fus2', 'fus3',                                                              
          'cmp1',                                                                               
          'par1',                                                                          
          'cmp2',                                                                                   
          'div1',                                                                                    
          'shf1',                                                                                   
          'mem1',                                                                                      
          'sib1',                                                                                   
          'acc1',                                                                                  
          'b1c1',                                                                                               
          'b1c2',                                                                                             
          'acc2')                                                                              
Push-Location $bootDir
foreach ($k in $diff) {
  Remove-Item "samples\$k.exe" -ErrorAction SilentlyContinue
  & $boot "samples\$k.fl" | Out-Null
  if ($LASTEXITCODE -ne 0) { Bad "差分 $k：boot 编译失败（exit=$LASTEXITCODE）"; continue }
  & "samples\$k.exe" | Out-Null
  $rb = $LASTEXITCODE
  Remove-Item "samples\$k.exe" -ErrorAction SilentlyContinue
  & $flint "samples\$k.fl" | Out-Null
  if ($LASTEXITCODE -ne 0) { Bad "差分 $k：真 flint 编译失败（exit=$LASTEXITCODE）"; continue }
  & "samples\$k.exe" | Out-Null
  $rf = $LASTEXITCODE
  Remove-Item "samples\$k.exe" -ErrorAction SilentlyContinue
  if ($rb -eq $rf) { Ok "差分 $k boot=$rb flint=$rf" }
  else { Bad "差分 $k boot=$rb flint=$rf（双端必须一致）" }
}
Pop-Location

                                                                        
$bomdir = Join-Path $env:TEMP 'flint-bom'
New-Item -ItemType Directory -Force -Path $bomdir | Out-Null
$bomsrc = Join-Path $bomdir 'bom1.fl'
[IO.File]::WriteAllBytes($bomsrc, ([byte[]](0xEF, 0xBB, 0xBF) + [Text.Encoding]::UTF8.GetBytes("int main() { return 42; }`n")))
Push-Location $bootDir
& $boot $bomsrc | Out-Null
if ($LASTEXITCODE -ne 0) { Bad "BOM 样本 boot 编译失败（exit=$LASTEXITCODE）" }
else {
  & (Join-Path $bomdir 'bom1.exe') | Out-Null
  if ($LASTEXITCODE -eq 42) { Ok 'BOM 样本（EF BB BF 开头）编译并运行 42' }
  else { Bad "BOM 样本运行 $LASTEXITCODE" }
}
Pop-Location

                                                            
                                                                      
$spdir = Join-Path $env:TEMP 'flint b2u'
New-Item -ItemType Directory -Force -Path $spdir | Out-Null
Copy-Item (Join-Path $samples 's1.fl') (Join-Path $spdir 's1.fl') -Force
Copy-Item $boot (Join-Path $spdir 'b1_emit.exe') -Force
$spboot = Join-Path $spdir 'b1_emit.exe'
& $spboot (Join-Path $spdir 's1.fl') | Out-Null
if ($LASTEXITCODE -ne 0) { Bad "含空格路径 boot 编译失败（exit=$LASTEXITCODE）" }
else {
  & (Join-Path $spdir 's1.exe') | Out-Null
  if ($LASTEXITCODE -eq 42) { Ok 'B2u 含空格+引号路径（exe 与源文件同在 "flint b2u"）编译并运行 42' }
  else { Bad "B2u 含空格路径产物退出码 $LASTEXITCODE" }
}

                                        
                                          
Push-Location $bootDir
Remove-Item "samples\b4b2.exe" -ErrorAction SilentlyContinue
& $boot "samples\b4b2.fl" | Out-Null
if ($LASTEXITCODE -ne 0) { Bad "B4b b4b2 boot 编译失败（exit=$LASTEXITCODE）" }
else {
  $ob = (& "samples\b4b2.exe" 2>&1 | Out-String).Trim()
  $cb = $LASTEXITCODE
  Remove-Item "samples\b4b2.exe" -ErrorAction SilentlyContinue
  & $flint "samples\b4b2.fl" | Out-Null
  if ($LASTEXITCODE -ne 0) { Bad "B4b b4b2 真 flint 编译失败（exit=$LASTEXITCODE）" }
  else {
    $of = (& "samples\b4b2.exe" 2>&1 | Out-String).Trim()
    $cf = $LASTEXITCODE
    Remove-Item "samples\b4b2.exe" -ErrorAction SilentlyContinue
    if ($ob -eq $of -and $ob -eq 'AA' -and $cb -eq 42 -and $cf -eq 42) {
      Ok "B4b print char 段双端一致（stdout='AA'，exit=42）"
    } else {
      Bad "B4b print char 段不一致：boot stdout='$ob' exit=$cb / flint stdout='$of' exit=$cf"
    }
  }
}
Pop-Location

Write-Host "----"
Write-Host "通过 $pass / 失败 $fail"
if ($fail -gt 0) { exit 1 }
exit 0
