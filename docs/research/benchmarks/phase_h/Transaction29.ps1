foreach($tag in "base","opt"){
$t=Get-Content docs/research/benchmarks/phase_h/transaction29-$tag.csv | Where-Object { $_ -like "transaction,*" } | ConvertFrom-Csv -Header test,run,parse,queue,eval,stage,commit,live,project
foreach($group in $t|Group-Object { if($_.run -eq 0){"first"}else{"repeat"} }){
foreach($key in "eval","stage","commit","live","project"){
$v=@($group.Group|ForEach-Object {[double]$_.$key}|Sort-Object)
"$tag,$($group.Name),$key,$($v.Count),$(($v[$v.Count/2-1]+$v[$v.Count/2])/2),$($v[[math]::Ceiling($v.Count*.95)-1]),$($v[-1])"
}}}
