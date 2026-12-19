$script:MH_Held = @{}
$script:MH_Lab = Split-Path $PSScriptRoot -Parent
$script:MH_LockDir = Join-Path $script:MH_Lab 'tmp\mh_locks'
if (-not (Test-Path $script:MH_LockDir)) { New-Item -ItemType Directory -Force -Path $script:MH_LockDir | Out-Null }

function Get-MHBy {
    if ($env:DSH_SESSION_ID) { return $env:DSH_SESSION_ID }
    return ('pid:' + $PID)
}

function Write-MHTextAtomic([string]$Path, [string]$Text) {
    $dir = Split-Path $Path -Parent
    if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
    $tmp = $Path + '.mh-' + $PID + '-' + [Guid]::NewGuid().ToString('N').Substring(0, 8) + '.tmp'
    [IO.File]::WriteAllText($tmp, $Text, (New-Object Text.UTF8Encoding($false)))
    try {
        if (Test-Path $Path) { [IO.File]::Replace($tmp, $Path, $null) }
        else { [IO.File]::Move($tmp, $Path) }
    } catch {
        Move-Item -Force $tmp $Path
    }
}

function Write-MHJsonAtomic([string]$Path, $Obj, [int]$Depth = 8) {
    $txt = $Obj | ConvertTo-Json -Depth $Depth
    Write-MHTextAtomic $Path $txt
}

function Enter-MHLock([string]$Name, [string]$Op, [int]$TimeoutMs = 600000) {
    if ($script:MH_Held.ContainsKey($Name)) { return $true }
    $m = New-Object System.Threading.Mutex($false, ('Local\FLINT_MH_' + $Name))
    $ok = $false
    try { $ok = $m.WaitOne($TimeoutMs) }
    catch [System.Threading.AbandonedMutexException] { $ok = $true }
    if (-not $ok) { $m.Dispose(); return $false }
    $script:MH_Held[$Name] = $m
    try {
        $info = [ordered]@{ name = $Name; op = $Op; by = (Get-MHBy); pid = $PID; since = (Get-Date).ToString('o') }
        Write-MHTextAtomic (Join-Path $script:MH_LockDir ($Name + '.json')) ($info | ConvertTo-Json -Depth 4)
    } catch { }
    return $true
}

function Exit-MHLock([string]$Name) {
    if (-not $script:MH_Held.ContainsKey($Name)) { return }
    $m = $script:MH_Held[$Name]
    $script:MH_Held.Remove($Name)
    try { $m.ReleaseMutex() } catch { }
    try { $m.Dispose() } catch { }
    try { Remove-Item (Join-Path $script:MH_LockDir ($Name + '.json')) -Force -ErrorAction SilentlyContinue } catch { }
}
