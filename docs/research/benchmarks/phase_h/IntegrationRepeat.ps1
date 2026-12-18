$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$tmp=Join-Path $env:TEMP ("BasicS-"+[Guid]::NewGuid().ToString('N'))
$out="$d/transaction29-current.csv"
if(Test-Path $out){throw "Archive current input before rerunning"}
try{
 foreach($i in 1..10){
    $p=Start-Process build_pr120/Release/ProbabilityModelTests.exe -ArgumentList "$HOME/Downloads/Basic_S_Test_100000.csv" -PassThru -Wait -WindowStyle Hidden -RedirectStandardError "$tmp.err" -RedirectStandardOutput "$tmp.stdout"
    if($p.ExitCode){throw "Failure $i"}
    Add-Content $out "process,$i"
    Get-Content "$tmp.err"|Add-Content $out
 }
}finally{
 foreach($f in "$tmp.err","$tmp.stdout"){if(Test-Path -LiteralPath $f){Remove-Item -LiteralPath $f}}
}
$metrics=[IO.File]::ReadAllText("$d/Transaction29.ps1").Replace('"base","opt"','"current"')
& ([scriptblock]::Create($metrics))|Tee-Object -Variable rows
[IO.File]::WriteAllLines("$d/current-summary.csv",[string[]](@('build,group,stage,n,p50,p95,max')+$rows))
