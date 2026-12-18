[CmdletBinding()]
param([ValidateSet('Plan','Archive','Restore','Check')][string]$Action='Plan',
      [string]$Inventory,[switch]$Apply)
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath((Split-Path $PSScriptRoot -Parent))
$parent=Split-Path $root -Parent
$archive=Join-Path $parent 'Basic_S_Archive'
$source=Join-Path $root 'build-pr118f'
$target=Join-Path $archive 'historical_builds/pr118f-h47r'
$manifest=Join-Path $archive 'manifests/pr118f-h47r.csv'
if((Split-Path $root -Leaf) -ne 'Basic_S v2.0' -or (Split-Path $parent -Leaf) -ne 'DataVisualization總集' -or !(Test-Path -LiteralPath "$root/CONSTITUTION.md")){throw 'Wrong project root'}
function Assert-PlainPath([string]$Path){
 $p=[IO.Path]::GetFullPath($Path)
 while($p){
  if(Test-Path -LiteralPath $p){
   if((Get-Item -Force -LiteralPath $p).Attributes -band [IO.FileAttributes]::ReparsePoint){throw "Unexpected link $p"}
  }
  $p=Split-Path $p -Parent
 }
}
function Read-Tree([string]$Path){
 foreach($f in Get-ChildItem -LiteralPath $Path -Force){
  if($f.Attributes -band [IO.FileAttributes]::ReparsePoint -or $f.Name -eq '.git'){throw "Unsafe entry $f"}
  if($f.PSIsContainer){Read-Tree $f.FullName}else{$f}
 }
}
foreach($p in $source,$target,$manifest,"$manifest.events"){Assert-PlainPath $p}
if([IO.Path]::GetPathRoot($source) -ne [IO.Path]::GetPathRoot($target)){throw 'Same volume required'}
$pattern='^(?:Debug|RelWithDebInfo|x64|[A-Za-z0-9_-]+\.dir)$'
if($Action -eq 'Plan'){
 if(!$Inventory -or (Test-Path -LiteralPath $manifest)){throw 'Provide baseline files.csv and fresh manifest path'}
 $rows=foreach($item in Import-Csv -LiteralPath $Inventory){
  if($item.path -notlike 'build-pr118f/*'){continue}
  $rel=$item.path.Substring(13)
  if($rel.Split('/')[0] -notmatch $pattern){continue}
  if($item.git -ne 'ignored'){throw $rel}
  [pscustomobject]@{from=$item.path;to="Basic_S_Archive/historical_builds/pr118f-h47r/$rel";bytes=$item.bytes;sha256=$item.sha256}
 }
 if(!$rows.Count){throw 'Empty plan'}
 if($Apply){
  [void][IO.Directory]::CreateDirectory((Split-Path $manifest -Parent))
  $rows|Export-Csv -NoTypeInformation -NoClobber -LiteralPath $manifest -Encoding utf8
 }else{$rows}
 $rows|Measure-Object bytes -Sum
 return
}
$rows=Import-Csv -LiteralPath $manifest
$index=@{}
foreach($item in $rows){
 if(!$item.from.StartsWith('build-pr118f/')){throw 'Invalid manifest'}
 $rel=$item.from.Substring(13)
 if($rel.Split('/')[0] -notmatch $pattern -or $rel.Contains('..') -or $rel -match '[:\\]' -or $item.to -cne "Basic_S_Archive/historical_builds/pr118f-h47r/$rel"){throw $rel}
 $index.Add($rel,$item)
}
if(!$index.Count){throw 'Empty manifest'}
$names=$index.Keys|ForEach-Object {$_.Split('/')[0]}|Sort-Object -Unique
$tracked=git -C $root ls-files -- build-pr118f
if($LASTEXITCODE -or $tracked){throw 'Git check failed'}
function Confirm-Tree([string]$BasePath,[string]$name){
 $path=Join-Path $BasePath $name
 Assert-PlainPath $path
 $files=@(Read-Tree $path)
 if($files.Count -ne @($index.Keys|Where-Object {$_.StartsWith("$name/")}).Count){throw "Count changed $name"}
 foreach($f in $files){
  $r=$f.FullName.Substring($BasePath.Length+1).Replace('\','/')
  $expected=$index[$r]
  if(!$expected -or $f.Length -ne [long]$expected.bytes -or (Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash -ne $expected.sha256){throw "Mismatch $r"}
 }
}
if($Action -eq 'Archive'){$a=$source;$b=$target}else{$a=$target;$b=$source}
$pending=@()
foreach($n in $names){
 $from=Join-Path $a $n
 $to=Join-Path $b $n
 if(Test-Path -LiteralPath $to){
  if((Test-Path -LiteralPath $from) -or $Action -eq 'Check'){throw "Collision $n"}
  Confirm-Tree $b $n
  continue
 }
 Confirm-Tree $a $n
 if($Action -ne 'Check'){$pending+=$n;"$Action $from -> $to"}
}
if($Apply -and $pending.Count){
 [void][IO.Directory]::CreateDirectory($b)
 foreach($n in $pending){
  $from=Join-Path $a $n
  $to=Join-Path $b $n
  Assert-PlainPath $from
  Assert-PlainPath $to
  if(Test-Path -LiteralPath $to){throw $to}
  [IO.Directory]::Move($from,$to)
  Confirm-Tree $b $n
  "$(Get-Date -Format o) $Action $n verified"|Add-Content -LiteralPath "$manifest.events"
 }
}
"Verified $($rows.Count) files, $($pending.Count) planned folders, apply=$Apply"
