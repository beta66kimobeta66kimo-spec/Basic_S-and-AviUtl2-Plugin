$d=$PSScriptRoot
$rows=foreach($n in 1..5){
    $log=Get-Content -Encoding UTF8 "$d/h34-probe-r$n.txt"
    if($log[-1] -ne 'completed'){throw 'Incomplete GUI run'}
    $metrics=@($log | Where-Object {$_ -match '^\w+_ms,'} | ForEach-Object {[double]($_.Split(',')[1])})
    if($metrics.Count -ne 7){throw 'Unexpected metrics'}
    for($i=0;$i -lt 7;$i++){
        [pscustomobject]@{run=$n;metric=@('BMI preview','BMI apply','Z preview','Z apply','WM_NULL','Live apply','Grid flush')[$i];ms=$metrics[$i]}
    }
}
$rows | Group-Object metric | ForEach-Object {
    $v=@($_.Group.ms|Sort-Object)
    [pscustomobject]@{metric=$_.Name;n=$v.Count;p50=$v[2];p95=$v[4]}
} | Export-Csv "$d/probe-summary.csv" -NoTypeInformation
