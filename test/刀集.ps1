                      
  
                                   

         
                                                                
                                                   
                                                                   
                                                          

                                     
                                                               

                                         
                                
                                
  
[CmdletBinding()]
param(
  [string]$Repo = (Split-Path -Parent $PSScriptRoot),
  [string]$Out  = (Join-Path $PSScriptRoot '刀集.json'),
  [int]$Max = 0,
  [string]$Rev = 'HEAD',
  [string[]]$Paths = @('src', 'lib', 'boot'),
  [int]$Context = 3
)

$ErrorActionPreference = 'Stop'

function New-Knife {
  param(
    [string]$Source, [string]$Sha, [string]$File,
    [int]$OldStart, [int]$NewStart, [int]$K,
    [System.Collections.Generic.List[string]]$Old,
    [System.Collections.Generic.List[string]]$New
  )
  $oldText = $Old -join "`n"
  $newText = $New -join "`n"
  if ($Source -eq 'history') {
                                
    $from = $newText; $to = $oldText
    $line = $NewStart
    $base = 'commit:' + $Sha.Substring(0, 12)
    $id = 'h-' + $Sha.Substring(0, 10) + '-' + $File + '-L' + $NewStart + '-N' + $K
  } else {
                                           
    $from = $oldText; $to = $newText
    $line = $OldStart
    $base = 'HEAD'
    $id = 'w-' + $File + '-L' + $OldStart + '-N' + $K
  }
  return [ordered]@{
    id       = $id
    来源     = $Source
    文件     = $File
    行       = $line
    from     = $from
    to       = $to
    提交号   = $(if ($Source -eq 'history') { $Sha } else { $null })
    路径     = $(if ($Source -eq 'worktree') { $File } else { $null })
    基底     = $base
    旧起始   = $OldStart
    新起始   = $NewStart
    from行数 = $New.Count
  }
}

function Get-Knives {
  param([string[]]$Lines, [string]$Source)

  $out  = New-Object System.Collections.Generic.List[object]
  $skips = [ordered]@{ 新增文件 = 0; 删除文件 = 0 }
  $sha = $null; $file = $null; $oldNull = $false
  $inHunk = $false; $k = 0
  $old = New-Object System.Collections.Generic.List[string]
  $new = New-Object System.Collections.Generic.List[string]
  $oldStart = 0; $newStart = 0

  for ($i = 0; $i -lt $Lines.Count; $i++) {
    $l = $Lines[$i]
    $c0 = if ($l.Length -gt 0) { $l[0] } else { [char]0 }

                                                       
    if ($inHunk) {
      if ($c0 -ceq ' ') { $old.Add($l.Substring(1)); $new.Add($l.Substring(1)); continue }
      if ($c0 -ceq '-') { $old.Add($l.Substring(1)); continue }
      if ($c0 -ceq '+') { $new.Add($l.Substring(1)); continue }
      if ($c0 -ceq '\') { continue }
      if ($file -and ($old.Count -gt 0 -or $new.Count -gt 0)) {
        $out.Add((New-Knife -Source $Source -Sha $sha -File $file -OldStart $oldStart -NewStart $newStart -K $k -Old $old -New $new))
      }
      $inHunk = $false
    }
    if ($l.Length -eq 0) { continue }

    if ($c0 -ceq 'c' -and $l.StartsWith('commit ')) {
      $sha = $l.Substring(7).Trim(); $file = $null; $oldNull = $false; $k = 0; continue
    }
    if ($c0 -ceq 'd' -and $l.StartsWith('diff --git ')) {
      $file = $null; $oldNull = $false; $k = 0; continue
    }
    if ($c0 -ceq '-' -and $l.StartsWith('--- ')) {
      $oldNull = ($l.Substring(4) -eq '/dev/null'); continue
    }
    if ($c0 -ceq '+' -and $l.StartsWith('+++ ')) {
      $p = $l.Substring(4)
      if ($p -eq '/dev/null') { $skips.删除文件++; $file = $null }
      elseif ($oldNull) { $skips.新增文件++; $file = $null }
      else { $file = $(if ($p.StartsWith('b/')) { $p.Substring(2) } else { $p }) }
      $oldNull = $false; $k = 0; continue
    }
    if ($c0 -ceq '@' -and $l.StartsWith('@@ ')) {
      $m = [regex]::Match($l, '^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@')
      if (-not $m.Success) { continue }
      $oldStart = [int]$m.Groups[1].Value
      $newStart = [int]$m.Groups[3].Value
      $old = New-Object System.Collections.Generic.List[string]
      $new = New-Object System.Collections.Generic.List[string]
      $k++
      $inHunk = $true
      continue
    }
                                                
  }
  if ($inHunk -and $file -and ($old.Count -gt 0 -or $new.Count -gt 0)) {
    $out.Add((New-Knife -Source $Source -Sha $sha -File $file -OldStart $oldStart -NewStart $newStart -K $k -Old $old -New $new))
  }
  return @{ 刀 = $out; 跳过 = $skips }
}

                                       
Push-Location $Repo
try {
  $branch = (& git rev-parse --abbrev-ref HEAD).Trim()
  $head   = (& git rev-parse --verify ($Rev + '^{commit}')).Trim()
  $range  = @('--') + $Paths

  $logArgs = @('--no-pager', 'log', '-p', '--no-color', '--no-ext-diff', '--no-renames',
               ("--unified=$Context"), '--format=commit %H') + $range
  $histLines = & git @logArgs
  if ($LASTEXITCODE -ne 0) { throw "git log 失败 exit=$LASTEXITCODE" }

  $wtLines = & git --no-pager diff $Rev --no-color --no-ext-diff --no-renames ("--unified=$Context") @range
  if ($LASTEXITCODE -ne 0) { throw "git diff 失败 exit=$LASTEXITCODE" }
}
finally {
  Pop-Location
}

$hist = Get-Knives -Lines $histLines -Source 'history'
$wts  = Get-Knives -Lines $wtLines  -Source 'worktree'

$all = New-Object System.Collections.Generic.List[object]
foreach ($x in $hist.刀) { $all.Add($x) }
foreach ($x in $wts.刀)  { $all.Add($x) }

$sorted = @($all | Sort-Object -Property id)
$total = $sorted.Count
if ($Max -gt 0 -and $sorted.Count -gt $Max) { $sorted = $sorted[0..($Max - 1)] }

$histN = @($sorted | Where-Object { $_.来源 -eq 'history' }).Count
$wtN   = @($sorted | Where-Object { $_.来源 -eq 'worktree' }).Count

$doc = [ordered]@{
  仓           = $Repo
  分支         = $branch
  HEAD         = $head
  上下文行     = $Context
  路径         = @($Paths)
  命令         = [ordered]@{
    history  = 'git log -p --no-color --unified=' + $Context + ' --format="commit %H" -- src lib boot'
    worktree = 'git diff ' + $Rev + ' --no-color --unified=' + $Context + ' -- src lib boot'
  }
  总条数       = $total
  条数         = $sorted.Count
  来源分布     = [ordered]@{ history = $histN; worktree = $wtN }
  跳过         = [ordered]@{
    history_新增文件  = $hist.跳过.新增文件
    history_删除文件  = $hist.跳过.删除文件
    worktree_新增文件 = $wts.跳过.新增文件
    worktree_删除文件 = $wts.跳过.删除文件
  }
  刀           = $sorted
}

$json = $doc | ConvertTo-Json -Depth 8
[System.IO.File]::WriteAllText($Out, $json + "`n", (New-Object System.Text.UTF8Encoding($false)))

$sha256 = (Get-FileHash -Algorithm SHA256 -Path $Out).Hash
Write-Host ("刀集 → {0}" -f $Out)
Write-Host ("  分支 {0}  HEAD {1}" -f $branch, $head.Substring(0, 12))
Write-Host ("  条数 {0}（history {1} / worktree {2}）总条数 {3}" -f $sorted.Count, $histN, $wtN, $total)
Write-Host ("  跳过：history 新增文件 {0} / 删除文件 {1}；worktree 新增文件 {2} / 删除文件 {3}" -f `
  $hist.跳过.新增文件, $hist.跳过.删除文件, $wts.跳过.新增文件, $wts.跳过.删除文件)
Write-Host ("  SHA256 {0}" -f $sha256)
