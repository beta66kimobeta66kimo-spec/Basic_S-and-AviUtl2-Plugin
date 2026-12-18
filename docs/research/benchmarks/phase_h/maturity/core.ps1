$ErrorActionPreference='Stop'
$dir=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$log="$dir/core-$env:PROBE_RUN"
if(!$env:PROBE_RUN -or (Test-Path "$log.csv")){throw 'Set PROBE_RUN to a fresh suffix'}
'case,wallMs,lastSampleCpuMs,peakWS,maxHandles,exit'|Set-Content "$log.csv"
foreach($case in 'transfer','batch','large-model','cox','widths'){
    $exe=if($case -in 'transfer','batch'){'DatasetRegistryTests'}else{'StatisticalEngineTests'}
    $t=[Diagnostics.Stopwatch]::StartNew()
    $p=Start-Process "build_pr120/Release/$exe.exe" -WindowStyle Hidden -PassThru -ArgumentList "--$case" -RedirectStandardOutput "$log-$case.csv" -RedirectStandardError "$log-$case.err"
    $peak=$handles=$cpu=0
    while(!$p.WaitForExit(30)){
        $p.Refresh()
        if($p.HasExited){break}
        $peak=[math]::Max([long]$peak,[long]$p.PeakWorkingSet64)
        $handles=[math]::Max($handles,$p.HandleCount)
        $cpu=$p.TotalProcessorTime.TotalMilliseconds
        if($peak -gt 1600MB -or $t.Elapsed.TotalSeconds -gt 180){$p.Kill();throw "Limit $case"}
    }
    "$case,$($t.ElapsedMilliseconds),$cpu,$peak,$handles,$($p.ExitCode)"|Add-Content "$log.csv"
    if($p.ExitCode -ne 0){throw "Failed $case"}
}
