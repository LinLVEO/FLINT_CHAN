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

function Update-MHStatus([string]$Tower, [string]$Mode, [string]$Verdict, $Code, [int]$TimeoutMs = 2000) {
    if (-not (Enter-MHLock -Name 'State' -Op ('state:' + $Tower) -TimeoutMs $TimeoutMs)) { return $false }
    try {
        $mapPath = Join-Path $script:MH_Lab 'test\位图.json'
        if (-not (Test-Path $mapPath)) { return $false }
        $map = Get-Content $mapPath -Raw -Encoding UTF8 | ConvertFrom-Json
        if (-not ($map.PSObject.Properties.Name -contains '状态') -or $null -eq $map.状态) {
            $map | Add-Member -NotePropertyName 状态 -NotePropertyValue ([pscustomobject]@{}) -Force
        }
        $st = $map.状态
        $bits = @($map.条目 | Where-Object { $_.tower -eq $Tower -and $_.kind -ne 'special' })
        if ($bits.Count -eq 0) { return $false }
        $now = (Get-Date).ToString('o')
        $by = Get-MHBy
        foreach ($e in $bits) {
            $id = $e.id
            $cur = $null
            $prop = $st.PSObject.Properties[$id]
            if ($null -ne $prop) { $cur = $prop.Value }
            $hv = 'unknown'; $hc = $null; $ha = $null
            if ($cur -and $cur.health) { $hv = $cur.health.verdict; $hc = $cur.health.code; $ha = $cur.health.at }
            if ($Mode -eq 'start') {
                $obj = [pscustomobject]@{ occupy = [pscustomobject]@{ by = $by; since = $now }; health = [pscustomobject]@{ verdict = $hv; code = $hc; at = $ha } }
            } else {
                $obj = [pscustomobject]@{ occupy = [pscustomobject]@{ by = $null; since = $null }; health = [pscustomobject]@{ verdict = $Verdict; code = $Code; at = $now } }
            }
            $st | Add-Member -NotePropertyName $id -NotePropertyValue $obj -Force
        }
        Write-MHJsonAtomic $mapPath $map 8
        return $true
    } catch { return $false } finally { Exit-MHLock 'State' }
}
