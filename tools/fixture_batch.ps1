# PowerShell 7. Exact D47 allowlist only. No recursive operations.
[CmdletBinding()]
param([ValidateSet('DryRun','Verify','Cleanup','Restore')][string]$Action='DryRun',
      [string]$Approval,[string]$Log)
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath((Split-Path $PSScriptRoot -Parent))
$dir=Join-Path $root build_pr120
$hash='7b607a550e492151e5c0f6fd9d8e2b5b334bb1fca8382bffece0152eb1b9b760'
$bytes=[Text.Encoding]::ASCII.GetBytes("A,B,C,D,E,F,G,H,I,J,K,L`r`n"+("1,2,3,4,5,6,7,8,9,10,11,12`r`n"*100000))
function Assert-D47Plain([string]$Path){
 while($Path){
  $entry=Get-Item -LiteralPath $Path -Force
  if(($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $entry.LinkType){throw "Unexpected link $Path"}
  $Path=Split-Path $Path -Parent
 }
}
Assert-D47Plain $dir
if((Split-Path $root -Leaf) -cne 'Basic_S v2.0' -or !(Test-Path -LiteralPath "$root/CONSTITUTION.md") -or
   [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes)) -ne $hash){throw 'Wrong checkout or recipe'}
$top=git --no-optional-locks -C $root rev-parse --show-toplevel
if($LASTEXITCODE -or [IO.Path]::GetFullPath($top) -ne $root){throw 'Git root mismatch'}
function Test-D47File([string]$Path){
 Assert-D47Plain $Path
 if((Get-Item -LiteralPath $Path -Stream *).Count -ne 1){throw "Unexpected streams $Path"}
 $stream=[IO.File]::Open($Path,'Open','Read','None')
 try{
  if($stream.Length -ne $bytes.Length -or [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($stream)) -ne $hash){throw $Path}
 }finally{$stream.Dispose()}
}
Test-D47File (Join-Path $dir 'batch-h8-100000-r1.csv')
$names=1..4 | ForEach-Object {"batch-d0$_.csv"}
function Get-D47State([string]$Name){
 if($Name -cnotin $names){throw 'Outside batch'}
 $path=Join-Path $dir $Name
 $status=git --no-optional-locks -C $root status --porcelain=v1 --untracked-files=all --ignored -- "build_pr120/$Name"
 if($LASTEXITCODE){throw 'Git status failed'}
 $tracked=git --no-optional-locks -C $root ls-files -- "build_pr120/$Name"
 if($LASTEXITCODE -or $tracked){throw 'Tracked or unknown'}
 if([IO.Path]::Exists($path)){
  if($status -cne "?? build_pr120/$Name"){throw 'State changed'}
  Test-D47File $path
  return 'RESTORABLE'
 }
 if($status){throw 'Missing with Git changes'}
 return 'REGENERABLE'
}
foreach($name in $names){"$name $(Get-D47State $name) $hash"}
if($Action -in 'DryRun','Verify'){return}
if($Approval -cne "$Action-D47-$hash" -or !$Log){throw 'Require exact user-approved operation and new log'}
$logPath=[IO.Path]::GetFullPath($Log)
if(!$logPath.StartsWith([IO.Path]::GetFullPath($env:TEMP).TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase) -or
  $logPath -notmatch '\\D47-[a-zA-Z0-9-]+\.jsonl$'){throw 'Use new TEMP/D47-*.jsonl'}
Assert-D47Plain (Split-Path $logPath -Parent)
$journal=[IO.File]::Open($logPath,'CreateNew','Write','None')
function Write-D47Event($Path,$State){
 $line=ConvertTo-Json -Compress -InputObject @{time=[DateTime]::UtcNow;action=$Action;path=$Path;status=$State;sha256=$hash}
 $journal.Write([Text.Encoding]::UTF8.GetBytes($line+"`n"))
 $journal.Flush($true)
}
try{
 foreach($name in $names){
  $path=Join-Path $dir $name
  $state=Get-D47State $name
  if(($Action -eq 'Cleanup') -eq ($state -eq 'REGENERABLE')){Write-D47Event $path 'already in target state';continue}
  Write-D47Event $path 'start'
  if($Action -eq 'Cleanup'){
   Test-D47File $path
   Remove-Item -LiteralPath $path -ErrorAction Stop
   if([IO.Path]::Exists($path)){throw $path}
   Write-D47Event $path 'REMOVED'
  }else{
   $file=[IO.File]::Open($path,'CreateNew','Write','None')
   try{$file.Write($bytes)}finally{$file.Dispose()}
   Test-D47File $path
   Write-D47Event $path 'RESTORED'
  }
 }
}finally{$journal.Dispose()}
