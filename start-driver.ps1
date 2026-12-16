                                                           
                                                                
                                                                        
                                                          
                                                                       
                                                                                        
$ErrorActionPreference = "Stop"
$dll = "E:\HardwareMonitor\bin\Debug\net8.0-windows\LibreHardwareMonitorLib.dll"
if (-not (Test-Path $dll)) { Write-Output "LHM dll not found: $dll"; exit 1 }
                             
$img = (sc.exe qc WinRing0_1_2_0 | Select-String "BINARY_PATH_NAME" | ForEach-Object { ($_ -split ":", 2)[1].Trim() })
$sys = $img -replace '^\\\\\?\?\\', ''               
if (-not $sys) { Write-Output "cannot read service ImagePath"; exit 1 }
$dir = Split-Path $sys
New-Item -ItemType Directory -Path $dir -Force | Out-Null
$asm = [System.Reflection.Assembly]::LoadFrom($dll)
$s = $asm.GetManifestResourceStream("LibreHardwareMonitor.Resources.WinRing0x64.gz")
$len = [int]$s.Length
$raw = [byte[]]::new($len)
[void]$s.Read($raw, 0, $len)
$s.Dispose()
$ms = [System.IO.MemoryStream]::new($raw, 1, $len - 1)             
$gz = [System.IO.Compression.GZipStream]::new($ms, [System.IO.Compression.CompressionMode]::Decompress)
$fs = [System.IO.File]::Create($sys)
$gz.CopyTo($fs)
$fs.Dispose(); $gz.Dispose(); $ms.Dispose()
Write-Output ("driver extracted: " + (Get-Item $sys).Length + " bytes -> " + $sys)
                    
Start-Process -FilePath "sc.exe" -ArgumentList "start", "WinRing0_1_2_0" -Verb RunAs -Wait
Start-Sleep -Milliseconds 800
$st = (sc.exe query WinRing0_1_2_0 | Select-String "STATE").ToString()
Write-Output ("service state: " + $st)
if ($st -match "RUNNING") { Write-Output "OK: driver running, FLINT hardware reads ready" } else { Write-Output "NOT RUNNING - check UAC / signature" }
