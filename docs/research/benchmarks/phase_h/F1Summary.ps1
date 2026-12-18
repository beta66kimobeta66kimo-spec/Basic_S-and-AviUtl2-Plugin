param([string]$Run='accept')
$folder=(Resolve-Path docs/research/benchmarks/phase_h).Path
$rows=foreach($line in Get-Content -Encoding UTF8 "$folder/f1-$Run.txt"){
    if($line.StartsWith('open,')){$chart=$line.Split('-')[-1]}
    if($line.StartsWith('WM_MOUSEMOVE_ms,')){
        $v=$line.Split(',')
        if($v.Length -ne 32){throw "Expected first event + 30 samples"}
        $sorted=@($v[2..31]|ForEach-Object {[double]$_}|Sort-Object)
    }
    if($line.StartsWith('idleCPUms1500,')){
        $idle=$line.Split(',')
        [pscustomobject]@{chart=$chart;firstMs=$v[1];warmN=30;p50Ms=$sorted[14];p95Ms=$sorted[28];maxMs=$sorted[29];idleCpuMs1500=$idle[2];processPeakBytes=$idle[3]}
    }
}
if($rows.Count -ne 6){throw "Missing views"}
$rows | Export-Csv -NoTypeInformation "$folder/f1-$Run.csv"
