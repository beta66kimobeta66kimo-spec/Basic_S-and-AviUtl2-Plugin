param([Parameter(Mandatory=$true)][string]$Executable,
 [Parameter(Mandatory=$true)][string]$Destination,
 [Parameter(Mandatory=$true)][ValidateSet("Acceptance","Performance","Methods")][string]$Suite,
 [string]$LargeCsv,[string[]]$Only,[switch]$OneMeasure,
 [int]$SoakPid=0,[string]$SoakExecutable)
$ErrorActionPreference="Stop"
foreach($other in Get-Process BasicS -ErrorAction SilentlyContinue){
 # Explicitly identified disposable soak only. All drivers target their own new PID.
 if($Suite -eq 'Performance' -or $other.Id -ne $SoakPid -or !$SoakExecutable -or
    $other.Path -ne (Resolve-Path -LiteralPath $SoakExecutable).Path -or
    $other.Path -eq (Resolve-Path -LiteralPath $Executable).Path){
    throw 'Close existing BasicS sessions before native tests'
 }
}
$root=(Resolve-Path .).Path
$target=[IO.Path]::GetFullPath($Destination)
if($target.StartsWith($root+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $target)){throw 'Provide a fresh external directory'}
$exe=(Resolve-Path -LiteralPath $Executable).Path
$m="docs/research/benchmarks/phase_h/maturity"
$files=@("PcaSmoke.cs","hfViews.ps1","hfD1.csv","hxStep.ps1","hxVersion.ps1","hxStepLive.ps1","hxLive.ps1","hxAll.ps1","hxTree.ps1","hx.csv","hxTransfer.ps1","hFinal.ps1","hcReopen.ps1","hcBoardTree.ps1","hxStepCheck.bspj","hxFinalTree.bspj")
$jobs=@("hcBoardTree","hcReopen","hxStep","hxStepLive","hxTransfer")
if($Suite -eq 'Methods'){
 $files=$files | Where-Object {$_ -ne 'hxFinalTree.bspj'}
 $files+=@('../StudySmoke.cs','A.ps1','B.ps1','C.ps1','A.csv','B.csv','C.csv','interaction/BoardB.ps1','hxCases.ps1','hxStudyRun.ps1','hfStudy.csv')
 $jobs=@('hxAll','hxStudyRun','hxTree','A','B','C')
}
if($Suite -eq 'Performance'){
 $files=@("PcaSmoke.cs","hfViews.ps1","hcMemory.ps1","hFinal.ps1","hfLife.ps1","hfCross.ps1","board.csv","interaction/CrossFinal.cs","interaction/Lifecycle.cs")
 $jobs=@("hcMemory","hfCross","hfLife")
 $LargeCsv=(Resolve-Path -LiteralPath $LargeCsv).Path
 if((Get-Item -LiteralPath $LargeCsv).Length -ne 34470480){throw 'Use h9fixtures pca100000x32.csv'}
}
if($OneMeasure){
 if($Suite -ne 'Performance'){throw 'OneMeasure requires Performance'}
 $Only=@('hcMemory')
}
if($Only){
 foreach($name in $Only){if($name -notin $jobs){throw "Unknown job $name"}}
 $jobs=$jobs | Where-Object {$_ -in $Only}
}
$bin=Join-Path $target 'build_pr120/Release'
[void][IO.Directory]::CreateDirectory($bin)
[IO.File]::Copy($exe,(Join-Path $bin "BasicS.exe"))
foreach($f in $files){
 $path=Join-Path $target "$m/$f"
 [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path))
 [IO.File]::Copy((Resolve-Path "$m/$f").Path,$path)
}
Push-Location -LiteralPath $target
try{
 (Get-FileHash build_pr120/Release/BasicS.exe).Hash|Set-Content "$m/executable.txt" -Encoding ascii
 $failed=@()
 foreach($job in $jobs){
  $tag="hc"+$job
  # Keep native exports in a unique temp folder across successive runs.
  $tempPath=Join-Path $target "scratch"
  [void][IO.Directory]::CreateDirectory($tempPath)
  $code='$ErrorActionPreference="Stop";$m=(Resolve-Path '+$m+').Path;& ([scriptblock]::Create([IO.File]::ReadAllText("$m/'+$job+'.ps1"))) "'+$tag+'"'
  $log="$tag.txt"
  if($Suite -eq 'Methods'){
   if($job.Length -eq 1){
    $tag="hxCase$job"
    # StudySmoke writes its own design-*.txt. Keep stderr separate.
    $log="$tag.driver.txt"
    $code=$code.Replace("/$job.ps1","/hxCases.ps1").Replace('"hc'+$job+'"',"$job $tag")
   }else{
    $tag=@{hxAll='hxFinal26';hxStudyRun='hxFinalStudy';hxTree='hxFinalTree'}[$job]
    $log="$tag.log"
    $code=$code.Replace('"hc'+$job+'"','"'+$tag+'"')
   }
  }
  if($job -eq "hcMemory"){$code+=' "'+$LargeCsv.Replace('`','``').Replace('$','`$')+'"'}
  if($OneMeasure){$code+=' -OneMeasure'}
  $code='$env:TMP=$env:TEMP=(Resolve-Path scratch).Path;'+$code
  $encoded=[Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($code))
  $ErrorActionPreference="Continue"
  try {
   $lines=& powershell.exe -NoProfile -EncodedCommand $encoded 2>&1
   $exit=$LASTEXITCODE
  } finally { $ErrorActionPreference="Stop" }
  $lines|Out-File "$m/$log" -Encoding utf8
  $lines|Select-Object -Last 4
  if($exit){$failed+=$job}
 }
 if($failed){throw ($failed -join ',')}
}finally{Pop-Location}
