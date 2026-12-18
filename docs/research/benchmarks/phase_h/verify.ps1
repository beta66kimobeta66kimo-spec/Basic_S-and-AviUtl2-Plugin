param([string]$Config="Release")
$ErrorActionPreference='Stop'
$root="docs/research/benchmarks/phase_h"
$actual=@{}
$lines=& "./build_pr120/$Config/StatisticalEngineTests.exe"
if($LASTEXITCODE){throw "Native integration failure"}
$lines | Set-Content "$root/$Config-raw.csv" -Encoding ASCII
foreach($line in $lines){
    $key,$value=$line.Split(',')
    $actual[$key]=[double]::Parse($value,[Globalization.CultureInfo]::InvariantCulture)
}
# Independent exact rational derivation. x = 1,2,2,5. Deviations doubled = -3,-1,-1,5.
$expected=@{
    'desc.count'=5;'desc.valid'=4;'desc.missing'=1;'desc.sum'=10;'desc.mean'=2.5
    'desc.median'=2;'desc.mode'=2;'desc.min'=1;'desc.max'=5;'desc.range'=4
    'desc.sampleVariance'=3;'desc.populationVariance'=2.25
    'desc.sampleSD'=[Math]::Sqrt(3);'desc.populationSD'=1.5
    'desc.quantile'=3.2;'desc.iqr'=1;'desc.cv'=([Math]::Sqrt(3)/2.5)
    'desc.skewness'=([decimal]8/9);'desc.excessKurtosis'=(-[decimal]22/27)
}
# Age-specific cohort person-years by trapezoid, remaining years by direct sum.
$labels='age','width','ax','lx','dx','qx','px','Lx','Tx','ex','Sx'
$life=@(
    @(0,5,2.5,100,10,.1,.9,475,1240,12.4,1),
    @(5,5,2.5,90,18,.2,.8,405,765,8.5,.9),
    @(10,10,5,72,72,1,0,360,360,5,.72)
)
for($i=0;$i -lt 3;$i++){
    for($j=0;$j -lt $labels.Length;$j++){$expected["life$i."+$labels[$j]]=$life[$i][$j]}
}
$rows=foreach($k in ($expected.Keys | Sort-Object)){
    if(!$actual.ContainsKey($k)){throw "Missing $k"}
    $e=[double]$expected[$k]
    $a=$actual[$k]
    $abs=[Math]::Abs($a-$e)
    $rel=if($e -ne 0){$abs/[Math]::Abs($e)}else{'NA'}
    if([double]::IsNaN($a) -or $abs -gt 1e-12*[Math]::Max(1.0,[Math]::Abs($e))){throw "Mismatch $k"}
    [pscustomobject]@{Field=$k;Expected=$e.ToString('R');Actual=$a.ToString('R');Absolute=$abs;Relative=$rel}
}
$rows | Export-Csv "$root/$Config-errors.csv" -NoTypeInformation -Encoding ASCII
$rows | Measure-Object Absolute -Maximum
"Background cancellation observed: "+$actual.cancelled
