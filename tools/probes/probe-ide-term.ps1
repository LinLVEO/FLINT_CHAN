                                                                                                    
 
                                                      
 
                                                                                           
                                                                           
                                                                          
                                                                                             
                                                                                              
                                                                  
                                                                                             
                                                                             
                                                                                                  
 
                                                                                   
                                               
param(
    [string]$Root = (Split-Path (Split-Path $PSScriptRoot)),
    [int]$TimeoutSec = 180,
    [switch]$KeepOpen
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'IdeProbe\IdeProbe.ps1')

$sw = [System.Diagnostics.Stopwatch]::StartNew()
$Sand = Join-Path $Root 'tmp\ide-term'
$SrcDir = Join-Path $Sand 'apps\studio_native'
$Sub = Join-Path $Sand 'sub'
$Marker = Join-Path $Sub 'marker'
$State = Join-Path $Sand 'ai.state'

$script:Ok = $true
$script:Fails = @()

function Check([string]$Tag, [bool]$Cond, [string]$Detail) {
    $mark = if ($Cond) { 'ok  ' } else { 'FAIL' }
    Write-Check $Tag ("{0} {1}" -f $mark, $Detail)
    if (-not $Cond) { $script:Ok = $false; $script:Fails += $Tag }
}

                                                                              
function Read-StudiOScroll([string]$Dir) { }                          
function Read-StudioTerm([string]$Dir) {
    $p = Join-Path $Dir 'ai.state'
    if (-not (Test-Path $p)) { return $null }
    $last = $null
    try {
        $fs = [System.IO.File]::Open($p, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite)
        try {
            $sr = New-Object System.IO.StreamReader($fs, [System.Text.Encoding]::ASCII)
            while ($null -ne ($ln = $sr.ReadLine())) { if ($ln -like 'TS *') { $last = $ln } }
        }
        finally { $fs.Dispose() }
    }
    catch { return $null }
    if (-not $last) { return $null }
    $f = $last.Trim() -split '\s+'
    if ($f.Count -lt 4) { return $null }
    return @{ Raw = $last.Trim(); On = [int]$f[1]; Len = [int]$f[2]; CmdLen = [int]$f[3] }
}

function Wait-StudioTerm([string]$Dir, [scriptblock]$Cond, [int]$TimeoutMs = 8000) {
    $t = [System.Diagnostics.Stopwatch]::StartNew()
    $v = $null
    while ($t.ElapsedMilliseconds -lt $TimeoutMs) {
        $v = Read-StudioTerm $Dir
        if ($null -ne $v -and (& $Cond $v)) { return $v }
        Start-Sleep -Milliseconds 100
    }
    return $v
}

                                                                                               
                                                                                                
                                             
                                                                                                
                                                                
function Send-Key([IntPtr]$Hwnd, [int]$Vk) {
    [Ide]::KeyDownSc($Hwnd, $Vk, [Ide]::Scan($Vk))
    Start-Sleep -Milliseconds 110
}
function Send-Line([IntPtr]$Hwnd, [string]$Text) {
    foreach ($ch in $Text.ToCharArray()) {
        if ($ch -eq ' ') { Send-Key $Hwnd 0x20 }
        else { $vk = [int][char]([string]$ch).ToUpperInvariant(); Send-Key $Hwnd $vk }
    }
    Send-Key $Hwnd 0x0D
}

$app = $null
$code = 1
try {
    $exe = Get-StudioExe $Root
    if (-not (Test-Path $exe)) { throw "PROBE_SKIP:missing exe $exe" }
    foreach ($d in @($SrcDir, $Sub, (Join-Path $Sand 'tmp'))) { New-Item -ItemType Directory -Force $d | Out-Null }
    [System.IO.File]::WriteAllText((Join-Path $SrcDir 'main.fl'), "int main() {`n  return 0;`n}`n", (New-Object System.Text.ASCIIEncoding))
    Get-ChildItem $Sub -File -ErrorAction SilentlyContinue | Remove-Item -Force -ErrorAction SilentlyContinue
    Remove-Item $State -ErrorAction SilentlyContinue
    Remove-Item (Join-Path $Sub 'marker') -Recurse -Force -ErrorAction SilentlyContinue
                                                                                                  
                                                                        
    $cfg = @(
        'font=Consolas', 'size=14', 'weight=400', 'cjk=Noto Sans SC Medium', 'cjksize=0', 'wrap=1', 'ui=16'
        ('ws=' + $Sand), 'winx=300', 'winy=120', 'winw=900', 'winh=620', 'winmax=0', 'tree=0', 'file=apps/studio_native/main.fl'
    ) -join "`n"
    [System.IO.File]::WriteAllText((Join-Path $Sand 'studio.cfg'), $cfg + "`n", (New-Object System.Text.UTF8Encoding($false)))

    $app = Start-StudioIn $Root $Sand
    if ($null -eq $app.Proc -or $app.Hwnd -eq [IntPtr]::Zero) { throw "PROBE_SKIP:window did not appear ($($app.Error))" }
    $img0 = Wait-Stable $app.Hwnd 900 40
    if ($null -eq $img0) { throw 'no frame captured' }
    Assert-Deadline $sw $TimeoutSec 'start'
    $W = $img0.W; $H = $img0.H

                                   
    if (-not (Grab-Focus $app.Hwnd 25)) { throw 'PROBE_SKIP:keyboard focus was stolen' }
    [Ide]::Key(0xC0, $true, $false)                    
    Start-Sleep -Milliseconds 800
    $img1 = [Ide]::Grab($app.Hwnd)
    $band0 = $img0.CountNear(220, $H - 200, $W - 20, $H - 30, 0x00C8C8C8, 90)
    $band1 = $img1.CountNear(220, $H - 200, $W - 20, $H - 30, 0x00C8C8C8, 90)
    $changed = $img1.Diff($img0, 220, $H - 200, $W - 20, $H - 30, 6)
    Check 'PANEL' ($changed -gt 4000) ("terminal band changed px={0} (ink {1} -> {2})" -f $changed, $band0, $band1)

                                                                                           
    Send-Line $app.Hwnd "cd sub"
    $t1 = Wait-StudioTerm $Sand { param($v) $v.On -eq 1 -and $v.Len -gt 0 } 8000
    Check 'SHELL' ($null -ne $t1 -and $t1.On -eq 1) ("first command started the persistent shell -> TS " + $(if ($t1) { $t1.Raw } else { 'missing' }))
    Start-Sleep -Milliseconds 600
    $before = Read-StudioTerm $Sand
    Send-Line $app.Hwnd "md marker"
    $t = [System.Diagnostics.Stopwatch]::StartNew()
    while ($t.ElapsedMilliseconds -lt 8000 -and -not (Test-Path $Marker)) { Start-Sleep -Milliseconds 100 }
    Check 'CD-KEPT' (Test-Path $Marker) ("'cd sub' then 'md marker' -> sub\marker " + $(if (Test-Path $Marker) { 'created' } else { 'MISSING (cwd did not stick)' }))
    if (Test-Path $Marker) {
        Check 'CD-CONTENT' (Test-Path $Marker -PathType Container) 'sub\marker is a directory (md ran inside sub)'
    }
    else { Check 'CD-CONTENT' $false 'no marker' }

                                                      
    $t2 = Wait-StudioTerm $Sand { param($v) $v.Len -gt $before.Len } 6000
    Check 'STREAM' ($null -ne $t2 -and $t2.Len -gt $before.Len) ("output grew {0} -> {1} bytes" -f $(if ($before) { $before.Len } else { 'NA' }), $(if ($t2) { $t2.Len } else { 'NA' }))

                                                                 
    $before2 = Read-StudioTerm $Sand
    if (Grab-Focus $app.Hwnd 20) {
        [Ide]::Key(0x26, $false, $false)                               
        Start-Sleep -Milliseconds 400
        Send-Key $app.Hwnd 0x0D                                 
        Start-Sleep -Milliseconds 900
        $t3 = Wait-StudioTerm $Sand { param($v) $v.Len -gt $before2.Len } 6000
        Check 'HISTORY' ($null -ne $t3 -and $t3.Len -gt $before2.Len) ("Up+Enter re-ran the last command (len {0} -> {1})" -f $(if ($before2) { $before2.Len } else { 'NA' }), $(if ($t3) { $t3.Len } else { 'NA' }))
    }
    else { Check 'HISTORY' $false 'keyboard focus was stolen' }

    $code = if ($script:Ok) { 0 } else { 1 }
    Write-Host ("RESULT     term={0} fails={1}" -f $(if ($script:Ok) { 'PASS' } else { 'FAIL' }), $(if ($script:Fails.Count -gt 0) { $script:Fails -join ',' } else { 'none' }))
}
catch {
    if ($_.Exception.Message -like 'PROBE_SKIP:*') {
        Write-Host ("START      {0}" -f $_.Exception.Message.Substring(11))
        Write-Host "RESULT     term=SKIP(env-contention)"
        $code = 2
    }
    elseif ($_.Exception.Message -like 'PROBE_TIMEOUT:*') {
        Write-Host ("TIMEOUT    {0}" -f $_.Exception.Message.Substring(14))
        Write-Host "RESULT     term=FAIL(timeout)"
        $code = 1
    }
    else {
        Write-Host ("ERROR      {0}" -f $_.Exception.Message)
        Write-Host ("RESULT     term=FAIL(error) message={0}" -f $_.Exception.Message)
        $code = 1
    }
}
finally {
    if (-not $KeepOpen) { Stop-Studio $app $Root }
    Write-Host ("ELAPSED    {0:N1}s" -f $sw.Elapsed.TotalSeconds)
}
exit $code
