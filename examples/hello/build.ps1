                                                                          
 
                                                                                
 
                                                                                   
 
                                                                                        
                                                                                          
                                                                                              
 
                                                                                            
                                                                                                          
$ErrorActionPreference = 'Stop'

$name    = 'hello'
$here    = $PSScriptRoot                                                    
$root    = Split-Path -Parent (Split-Path -Parent $here)                
$flint   = Join-Path $root 'hlc.exe'
$src     = Join-Path $here 'hello.fl'
$exe     = Join-Path $here 'hello.exe'
$outFile = Join-Path ([System.IO.Path]::GetTempPath()) ("${name}.stdout.bin")

if (-not (Test-Path $flint)) {
  Write-Host "FAIL: hlc.exe not found at $flint"
  Write-Host "      build it first: cmd /c `"gcc -O2 src\*.c -o hlc.exe`"   (run from the repo root)"
  exit 1
}

                                                                                           
& $flint $src
if ($LASTEXITCODE -ne 0) { Write-Host "FAIL: hlc.exe exit=$LASTEXITCODE"; exit 1 }
if (-not (Test-Path $exe)) { Write-Host "FAIL: no $exe produced"; exit 1 }
$exeSize = (Get-Item $exe).Length

                                                                                            
                                                                                           
                                                                            
$proc = Start-Process -FilePath $exe -NoNewWindow -RedirectStandardOutput $outFile -Wait -PassThru
$code = $proc.ExitCode
$got  = [System.IO.File]::ReadAllBytes($outFile)

                                                                                            
$expect = [System.Text.Encoding]::ASCII.GetBytes("hello, flint" + [char]10 + "2 + 3 = " + (2 + 3) + [char]10)
$same = ($got.Length -eq $expect.Length)
if ($same) { for ($i = 0; $i -lt $expect.Length; $i++) { if ($got[$i] -ne $expect[$i]) { $same = $false } } }

Write-Host ("[{0}] compiled      : exit=0, {1} bytes ({2})" -f $name, $exeSize, (Split-Path -Leaf $exe))
Write-Host ("[{0}] exit code     : {1} (want 0)" -f $name, $code)
Write-Host ("[{0}] stdout bytes  : {1} (want {2})" -f $name, $got.Length, $expect.Length)
Write-Host ("[{0}] stdout hex    : {1}" -f $name, (($got | ForEach-Object { $_.ToString('X2') }) -join ' '))
Write-Host ("[{0}] expected hex  : {1}" -f $name, (($expect | ForEach-Object { $_.ToString('X2') }) -join ' '))

if ($code -ne 0)  { Write-Host "FAIL: exit code $code != 0"; exit 1 }
if (-not $same)   { Write-Host "FAIL: stdout is not byte-identical to the expected bytes"; exit 1 }
Write-Host "[$name] OK"
exit 0
