                                                            
                                                                                             
                                                                                            
                                                                         
 
                                                                                              
                                                                                           
                                                                                                 
                                     
                                                                                               
                                                                                                
                                                              
                                                                                        
                                              
                                                                                            
                                                                                             
                                                                                      
                                                                                                
                               
 
                                                                       
                                                                                               
                                                                                                     
                                                                                             
                                                                                                  
                                                                                                          
                                                                                                
                                                                                                    
                                                                                       
                                                                                                     
                                                                                                    
                                   
                                                                                             
                                                                                                 
                                                                                                 
                                                                                 
                                                                                                 
                                                                                         
 
                                                                                                    
                                                                                                  
                                                                                                
                                                                                                    
                                                                                                
                                                                                                    
                                                                                               
                                                             
                                                                                      
                                                                                          
                                                                                                    
                                                                                                    
                                                                                   
 
                                                       
                                                                                             
                            
                                                                                          
                                                                                              
                                                                  
                                                                                           
                                                                                      
                                                                                             
                                                                                                
                                                                                                  
                                                                                                   
                                         
                                                                                              
                                                                                                    
                                                  
                                                                                                   
                                                                              
                                                                                                 
                                                                                                  
                                                             
                                                                                                   
                                                         
                                                                                                 
                                                           
                                                                                                  
                                                                                                  
 
                                                                                                        
                                                                                                       
                                                                                                
                                                                               
                                                                                                 
                                                                                              
                                               
 
                 
                                                                                                 
                                                                                                  
                                                        
                                                                                                  
                                                                                                   
                                                                                                    
                                                                                      
 
                                                                                                   
                                                                                              
                                               
             

param(
  [string]$Root = '',
  [string]$Baseline = '',
  [string]$Whitelist = '',
  [string[]]$Exe = @(),
  [switch]$UpdateBaseline,
  [string]$Reason = '',
  [switch]$Json
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

if ($Root -eq '') { $Root = Split-Path $PSScriptRoot -Parent }
$rootFull = [IO.Path]::GetFullPath($Root)

                                                                           
                                                                                          
                                                                                     
                                                                                            
$importTool = Join-Path $rootFull ('tools\' + [char]0x5BFC + [char]0x5165 + [char]0x9884 + [char]0x7B97 + '.ps1')
$bootTool = Join-Path $rootFull ('tools\boot' + [char]0x4F59 + [char]0x91CF + '.ps1')
if ($Baseline -eq '') { $Baseline = Join-Path $rootFull ('test\' + [char]0x9884 + [char]0x7B97 + [char]0x57FA + [char]0x7EBF + '.json') }
                                                                                               
if ($Whitelist -eq '') { $Whitelist = Join-Path $rootFull ('test\' + [char]0x9884 + [char]0x7B97 + [char]0x767D + [char]0x540D + [char]0x5355 + '.json') }
$psArgs = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File')

function Write-Line([string]$s) { Write-Host $s }

function Run-Instrument([string]$label, [string]$tool, [string[]]$extra = @()) {
  if (-not (Test-Path -LiteralPath $tool -PathType Leaf)) {
    return [pscustomobject]@{ Label = $label; Tool = $tool; Ran = $false; Exit = -1; Json = $null; Note = "missing instrument: $tool" }
  }
  $callArgs = @($tool, '-Json') + $extra
  $t = & powershell @psArgs @callArgs 2>&1
  $c = $LASTEXITCODE
  if ($null -eq $c) { $c = 1 }
  $text = (@($t) -join [string][char]10)
  $obj = $null
  if ($c -ne 2) {
    try { $obj = $text | ConvertFrom-Json } catch { }
  }
  return [pscustomobject]@{ Label = $label; Tool = $tool; Ran = $true; Exit = $c; Json = $obj; Note = $text }
}

$impExtra = @()
if ($Exe.Count -gt 0) { $impExtra = @('-Exe') + @($Exe) }
$imp = Run-Instrument 'import-budget' $importTool $impExtra
$boot = Run-Instrument 'boot-headroom' $bootTool
$fatal = New-Object System.Collections.ArrayList

if (-not $imp.Ran) { [void]$fatal.Add($imp.Note) }
elseif ($imp.Exit -eq 2) { [void]$fatal.Add('import-budget meter failed (exit 2); output: ' + $imp.Note) }
elseif ($null -eq $imp.Json) { [void]$fatal.Add('import-budget -Json output could not be parsed') }
if (-not $boot.Ran) { [void]$fatal.Add($boot.Note) }
elseif ($boot.Exit -eq 2) { [void]$fatal.Add('boot-headroom meter failed (exit 2); output: ' + $boot.Note) }
elseif ($null -eq $boot.Json) { [void]$fatal.Add('boot-headroom -Json output could not be parsed') }
elseif ($boot.Exit -eq 1) { [void]$fatal.Add(('boot function table is OVER its limit: occupied {0} > limit {1} (boot reports parse err=-85 on this app)' -f $boot.Json.Occupied, $boot.Json.Limit)) }

                                                                      
$maxImports = 0
$maxGroups = 0
$products = @()
$foreign = @()
if ($imp.Json -ne $null) {
  $maxImports = [int]$imp.Json.MaxImports
  $maxGroups = [int]$imp.Json.MaxGroups
  foreach ($r in @($imp.Json.Rows)) {
    if ($null -eq $r) { continue }
    if ([string]$r.Kind -notlike 'FLINT*') { $foreign += $r; continue }
    $products += [pscustomobject]@{
      Artifact = [string]$r.Artifact
      Imports = [int](([string]$r.Imports -split '/')[0])
      Groups = [int](([string]$r.Groups -split '/')[0])
      Modules = [string]$r.Modules
    }
  }
  $products = @($products | Sort-Object -Property Artifact)
}

                                                                                                   
$prodByArt = @{}
foreach ($p in $products) { $prodByArt[$p.Artifact] = $p }
$overNow = @()
if ($maxImports -gt 0) {
  $overNow = @($products | Where-Object { $_.Imports -gt $maxImports -or $_.Groups -gt $maxGroups })
}
$wlEntries = @()
$wlByArt = @{}
$wlPresent = Test-Path -LiteralPath $Whitelist -PathType Leaf
if ($wlPresent) {
  $wlRoot = $null
  try { $wlRoot = [IO.File]::ReadAllText($Whitelist, [Text.Encoding]::UTF8) | ConvertFrom-Json } catch { }
  if ($null -eq $wlRoot) {
    [void]$fatal.Add('whitelist file is not valid JSON: ' + $Whitelist)
  } elseif ($null -eq $wlRoot.Entries) {
    [void]$fatal.Add('whitelist file has no Entries array: ' + $Whitelist)
  } else {
    foreach ($e in @($wlRoot.Entries)) {
      if ($null -eq $e) { continue }
      $art = [string]$e.Artifact
      if ($art -eq '') { [void]$fatal.Add('whitelist has an entry with an empty Artifact'); continue }
      if ($wlByArt.ContainsKey($art)) { [void]$fatal.Add('whitelist has two entries for ' + $art); continue }
      $missing = @()
      if ([string]$e.Why -eq '') { $missing += 'Why' }
      if ([string]$e.Owner -eq '') { $missing += 'Owner' }
      if ([string]$e.Due -eq '') { $missing += 'Due' }
      if ($missing.Count -gt 0) {
        [void]$fatal.Add(('whitelist entry {0} is missing {1} -- an exception must say why it is over, who owns it and when it is paid back' -f $art, ($missing -join ' / ')))
        continue
      }
      if ($null -eq $e.Imports -or $null -eq $e.Modules) {
        [void]$fatal.Add(('whitelist entry {0} needs numeric Imports and Modules (the frozen ceiling it excuses)' -f $art))
        continue
      }
      $we = [pscustomobject]@{
        Artifact = $art
        Imports  = [int]$e.Imports
        Modules  = [int]$e.Modules
        Why      = [string]$e.Why
        Owner    = [string]$e.Owner
        Due      = [string]$e.Due
      }
      $wlEntries += $we
      $wlByArt[$art] = $we
    }
  }
}
$bootNow = $null
if ($boot.Json -ne $null) {
  $bootNow = [pscustomobject]@{
    App = [string]$boot.Json.App
    Occupied = [int]$boot.Json.Occupied
    Limit = [int]$boot.Json.Limit
    Headroom = [int]$boot.Json.Headroom
    Api = [int]$boot.Json.Api
    Func = [int]$boot.Json.Func
    LimitSource = [string]$boot.Json.LimitSource
  }
}

                                                                                        
$status = New-Object System.Collections.ArrayList
foreach ($p in $products) {
  $isOver = ($p.Imports -gt $maxImports -or $p.Groups -gt $maxGroups)
  $atCap = ($p.Imports -ge $maxImports -or $p.Groups -ge $maxGroups)
  $line = ('  {0,-42} imports {1,3}/{2}  modules {3}/{4}  {5}' -f $p.Artifact, $p.Imports, $maxImports, $p.Groups, $maxGroups, $p.Modules)
  [void]$status.Add($line)
  if ($isOver) {
    $we = $wlByArt[$p.Artifact]
    if ($null -ne $we) {
      [void]$status.Add(('WHITELISTED OVER BUDGET {0} {1}/{2} imports, {3}/{4} modules -- why: {5}' -f $p.Artifact, $p.Imports, $maxImports, $p.Groups, $maxGroups, $we.Why))
      [void]$status.Add(('  owner: {0}   due: {1}' -f $we.Owner, $we.Due))
    } else {
      [void]$status.Add(('OVER BUDGET {0} {1}/{2} imports, {3}/{4} modules -- no whitelist entry, this one is RED' -f $p.Artifact, $p.Imports, $maxImports, $p.Groups, $maxGroups))
    }
  } elseif ($atCap) {
    [void]$status.Add(('WARN {0} {1}/{2} imports, {3}/{4} modules -- AT LIMIT, needs attribution / budget re-layout' -f $p.Artifact, $p.Imports, $maxImports, $p.Groups, $maxGroups))
  }
}
foreach ($f in $foreign) {
  [void]$status.Add(('  {0,-42} foreign ({1}) -- listed, not counted against the cap' -f [string]$f.Artifact, [string]$f.Kind))
}
if ($bootNow -ne $null) {
  [void]$status.Add(('  boot table ({0}): occupied {1}/{2}  headroom {3}  api {4} + func {5}' -f $bootNow.App, $bootNow.Occupied, $bootNow.Limit, $bootNow.Headroom, $bootNow.Api, $bootNow.Func))
  if ($bootNow.Headroom -lt 0) {
    [void]$status.Add(('WARN boot table {0}/{1} (headroom {2}) -- OVER LIMIT' -f $bootNow.Occupied, $bootNow.Limit, $bootNow.Headroom))
  } elseif ($bootNow.Headroom -le 8) {
    [void]$status.Add(('WARN boot table {0}/{1} (headroom {2}) -- adding one library function fails with parse err=-85' -f $bootNow.Occupied, $bootNow.Limit, $bootNow.Headroom))
  }
}

function New-BaselineObject([string]$why) {
  $rec = [pscustomobject]@{
    Schema = 1
    Tool = 'budget-gate'
    Recorded = (Get-Date).ToString('yyyy-MM-dd HH:mm:ss')
    Reason = $why
    ImportCaps = [pscustomobject]@{ MaxImports = $maxImports; MaxGroups = $maxGroups; Source = 'src\pe.c' }
    Products = @($products | ForEach-Object { [pscustomobject]@{ Artifact = $_.Artifact; Imports = $_.Imports; Groups = $_.Groups; Modules = $_.Modules } })
    BootTable = $(if ($bootNow -eq $null) { $null } else { [pscustomobject]@{ App = $bootNow.App; Occupied = $bootNow.Occupied; Limit = $bootNow.Limit; Headroom = $bootNow.Headroom; Api = $bootNow.Api; Func = $bootNow.Func; LimitSource = $bootNow.LimitSource } })
  }
  return $rec
}

function ConvertTo-AsciiJson($obj) {
  $j = $obj | ConvertTo-Json -Depth 8
                                                                                      
  $j = [regex]::Replace($j, '[^\x00-\x7F]', { param($m) '\u' + ('{0:x4}' -f [int][char]$m.Value) })
  return $j
}

                       
if ($UpdateBaseline) {
  if ($fatal.Count -gt 0) {
    Write-Line ''
    Write-Line 'budget gate: REFUSING to record a baseline from a failed meter:'
    foreach ($f in $fatal) { Write-Line ('  !! ' + $f) }
    exit 1
  }
  if ($Reason -eq '') {
    Write-Line ''
    Write-Line 'budget gate: -UpdateBaseline needs -Reason "<why>" -- a re-record is a counting-rule change and must say why.'
    exit 2
  }
  $obj = New-BaselineObject $Reason
  $dir = Split-Path $Baseline -Parent
  if (-not (Test-Path -LiteralPath $dir -PathType Container)) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
  [IO.File]::WriteAllText($Baseline, (ConvertTo-AsciiJson $obj) + [string][char]10, (New-Object System.Text.UTF8Encoding($false)))
  Write-Line ''
  Write-Line ('budget gate: recorded baseline -> ' + $Baseline)
  Write-Line ('  products: {0}   boot table: {1}/{2} (headroom {3})   reason: {4}' -f $products.Count, $bootNow.Occupied, $bootNow.Limit, $bootNow.Headroom, $Reason)
  exit 0
}

                        
$diffs = New-Object System.Collections.ArrayList
$warns = New-Object System.Collections.ArrayList
if (-not (Test-Path -LiteralPath $Baseline -PathType Leaf)) {
  [void]$fatal.Add('baseline file not found: ' + $Baseline)
} else {
  $base = $null
  try { $base = [IO.File]::ReadAllText($Baseline, [Text.Encoding]::UTF8) | ConvertFrom-Json } catch { }
  if ($null -eq $base) {
    [void]$fatal.Add('baseline file unreadable/not JSON: ' + $Baseline)
  } else {
    if ([int]$base.ImportCaps.MaxImports -ne $maxImports) {
      [void]$diffs.Add(('ImportCaps.MaxImports {0} -> {1} (the cap moved; re-record)' -f [int]$base.ImportCaps.MaxImports, $maxImports))
    }
    if ([int]$base.ImportCaps.MaxGroups -ne $maxGroups) {
      [void]$diffs.Add(('ImportCaps.MaxGroups {0} -> {1} (the cap moved; re-record)' -f [int]$base.ImportCaps.MaxGroups, $maxGroups))
    }
    $baseProd = @{}
    foreach ($p in @($base.Products)) { if ($null -ne $p) { $baseProd[[string]$p.Artifact] = $p } }
    $curProd = @{}
    foreach ($p in $products) { $curProd[$p.Artifact] = $p }
    foreach ($k in @($baseProd.Keys | Sort-Object)) {
      $b = $baseProd[$k]
      if (-not $curProd.ContainsKey($k)) {
        [void]$warns.Add(('gone: {0} was recorded with {1} imports / {2} modules but is not present now (gitignored build product)' -f $k, [int]$b.Imports, [int]$b.Groups))
        continue
      }
      $c = $curProd[$k]
      if ([int]$b.Imports -ne $c.Imports) {
        [void]$diffs.Add(('{0}: imports {1} -> {2}' -f $k, [int]$b.Imports, $c.Imports))
      }
      if ([int]$b.Groups -ne $c.Groups) {
        [void]$diffs.Add(('{0}: modules {1} -> {2}' -f $k, [int]$b.Groups, $c.Groups))
      }
      if ([string]$b.Modules -ne $c.Modules) {
        [void]$warns.Add(('{0}: module NAME list changed ({1} -> {2}); the capped number is the count' -f $k, [string]$b.Modules, $c.Modules))
      }
    }
    foreach ($k in @($curProd.Keys | Sort-Object)) {
      if (-not $baseProd.ContainsKey($k)) {
        [void]$warns.Add(('new: {0} ({1} imports / {2} modules) is not in the baseline (gitignored build product)' -f $k, $curProd[$k].Imports, $curProd[$k].Groups))
      }
    }
    if ($null -eq $base.BootTable) {
      [void]$diffs.Add('baseline has no BootTable record (re-record)')
    } elseif ($bootNow -eq $null) {
      [void]$diffs.Add('boot table could not be measured (re-record after fixing the meter)')
    } else {
      $bb = $base.BootTable
      if ([int]$bb.Occupied -ne $bootNow.Occupied) { [void]$diffs.Add(('boot table occupied {0} -> {1}' -f [int]$bb.Occupied, $bootNow.Occupied)) }
      if ([int]$bb.Limit -ne $bootNow.Limit) { [void]$diffs.Add(('boot table limit {0} -> {1}' -f [int]$bb.Limit, $bootNow.Limit)) }
      if ([int]$bb.Headroom -ne $bootNow.Headroom) { [void]$diffs.Add(('boot table headroom {0} -> {1}' -f [int]$bb.Headroom, $bootNow.Headroom)) }
      if ([int]$bb.Api -ne $bootNow.Api) { [void]$diffs.Add(('boot table api entries {0} -> {1}' -f [int]$bb.Api, $bootNow.Api)) }
      if ([int]$bb.Func -ne $bootNow.Func) { [void]$diffs.Add(('boot table function definitions {0} -> {1}' -f [int]$bb.Func, $bootNow.Func)) }
      if ([string]$bb.App -ne $bootNow.App) { [void]$diffs.Add(('boot table target app {0} -> {1}' -f [string]$bb.App, $bootNow.App)) }
    }
    if (-not $Json) {
      Write-Line ''
      Write-Line ('baseline      : {0}' -f $Baseline)
      Write-Line ('  recorded    : {0}   reason: {1}' -f [string]$base.Recorded, [string]$base.Reason)
    }
  }
}

                                                                                                      
$wlUsed = @{}
if ($maxImports -gt 0) {
  foreach ($p in $overNow) {
    if ($wlByArt.ContainsKey($p.Artifact)) {
      $we = $wlByArt[$p.Artifact]
      $wlUsed[$p.Artifact] = $true
      if ($we.Imports -ne $p.Imports -or $we.Modules -ne $p.Groups) {
        [void]$diffs.Add(('{0}: {1} imports / {2} modules, but the whitelist excuses {3} / {4} -- re-justify the exception (more = regression, fewer = re-record)' -f $p.Artifact, $p.Imports, $p.Groups, $we.Imports, $we.Modules))
      }
    } else {
      [void]$diffs.Add(('{0}: {1}/{2} imports, {3}/{4} modules -- OVER the soft budget (caps read from src\pe.c) and no whitelist entry; add an attributed entry to {5} or shrink the product' -f $p.Artifact, $p.Imports, $maxImports, $p.Groups, $maxGroups, $Whitelist))
    }
  }
  foreach ($we in $wlEntries) {
    if ($wlUsed.ContainsKey($we.Artifact)) { continue }
    if (-not $prodByArt.ContainsKey($we.Artifact)) {
      [void]$warns.Add(('whitelist entry for {0} is unused: that artifact is not present now (gitignored build product)' -f $we.Artifact))
    } else {
      $cp = $prodByArt[$we.Artifact]
      [void]$diffs.Add(('{0}: the whitelist excuses {1} imports / {2} modules, but the product is now {3} imports / {4} modules -- it is not over the soft budget ({5}/{6} imports, {7}/{8} modules); delete the stale entry' -f $we.Artifact, $we.Imports, $we.Modules, $cp.Imports, $cp.Groups, $cp.Imports, $maxImports, $cp.Groups, $maxGroups))
    }
  }
}

$red = ($fatal.Count -gt 0 -or $diffs.Count -gt 0)

if ($Json) {
  [pscustomobject]@{
    Red = $red
    Fatal = @($fatal)
    Diffs = @($diffs)
    Warns = @($warns)
    Products = @($products)
    OverBudget = @($overNow)
    WhitelistedOverBudget = @($overNow | Where-Object { $wlByArt.ContainsKey($_.Artifact) } | ForEach-Object { $_.Artifact })
    Whitelist = $Whitelist
    WhitelistPresent = $wlPresent
    Foreign = @($foreign | ForEach-Object { [string]$_.Artifact })
    BootTable = $bootNow
    Baseline = $Baseline
    BaselinePresent = (Test-Path -LiteralPath $Baseline -PathType Leaf)
    Exits = [pscustomobject]@{ ImportBudget = $imp.Exit; BootHeadroom = $boot.Exit }
  } | ConvertTo-Json -Depth 8
  if ($red) { exit 1 }
  exit 0
}

Write-Line ''
Write-Line '===== budget gate (regression vs baseline + absolute over-soft-budget check) ====='
Write-Line ''
Write-Line 'current status (the OVER BUDGET lines below are the ones layer 2 acts on):'
foreach ($s in $status) { Write-Line $s }
Write-Line ''
Write-Line ('meter exits   : import-budget={0} boot-headroom={1}' -f $imp.Exit, $boot.Exit)
if ($base -ne $null) {
  Write-Line ('baseline      : {0}  (recorded {1}: {2})' -f $Baseline, [string]$base.Recorded, [string]$base.Reason)
} else {
  Write-Line ('baseline      : {0}  (MISSING or unreadable)' -f $Baseline)
}
Write-Line ('whitelist     : {0}  ({1} entries; over-cap total {2}, whitelisted {3})' -f $Whitelist, $wlEntries.Count, $overNow.Count, $wlUsed.Count)
if (-not $wlPresent) { Write-Line 'whitelist     : file absent -- nothing is excused; any over-budget product is RED' }
Write-Line ''
if ($warns.Count -gt 0) {
  foreach ($w in $warns) { Write-Line ('WARN ' + $w) }
  Write-Line ''
}
if ($fatal.Count -gt 0) {
  foreach ($f in $fatal) { Write-Line ('RED  ' + $f) }
}
if ($diffs.Count -gt 0) {
  Write-Line 'RED  the budget account is not acceptable (a baseline number changed, and/or a product is over the soft budget without an attributed exception):'
  foreach ($d in $diffs) { Write-Line ('       ' + $d) }
}
if ($red) {
  Write-Line ''
  Write-Line 'RED budget gate. If the change is intentional, re-record it and say why in the commit:'
  Write-Line ('  powershell -NoProfile -ExecutionPolicy Bypass -File tools\budget-gate.ps1 -UpdateBaseline -Reason "<why>"')
  Write-Line ('  baseline file: ' + $Baseline)
  Write-Line ('If a product is OVER the soft budget on purpose, add an ATTRIBUTED entry (Why / Owner / Due) to:')
  Write-Line ('  whitelist file: ' + $Whitelist)
  Write-Line ('budget gate: RED; boot table occupied {0} / {1}' -f $(if ($bootNow -eq $null) { '?' } else { $bootNow.Occupied }), $(if ($bootNow -eq $null) { '?' } else { $bootNow.Limit }))
  exit 1
}
Write-Line ('OK   budget gate: {0} products match the baseline; no un-whitelisted product is over the soft budget; boot table {1}/{2} (headroom {3}).' -f $products.Count, $bootNow.Occupied, $bootNow.Limit, $bootNow.Headroom)
Write-Line ('budget gate: GREEN; {0} products match the baseline, {1} whitelisted over-budget exception(s); boot table {2} / {3}' -f $products.Count, $wlUsed.Count, $bootNow.Occupied, $bootNow.Limit)
exit 0
