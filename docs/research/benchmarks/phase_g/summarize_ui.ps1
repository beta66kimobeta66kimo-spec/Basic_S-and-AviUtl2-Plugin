# Read-only. Each input is a mixed event log, not a rectangular CSV.
param([string[]]$Runs=@('ui_before','ui_final'))
function Get-RankValue($Values,[double]$Rank) {
    $sorted=@($Values | Sort-Object)
    if ($sorted.Count) { [math]::Round($sorted[[math]::Ceiling($Rank*$sorted.Count)-1],3) }
}
foreach($run in $Runs){
    $events=foreach($line in Get-Content (Join-Path $PSScriptRoot "$run.csv")){
        $v=$line.Split(',')
        [pscustomobject]@{phase=$v[0]; event=$v[1]; start=[double]$v[2]; ms=[double]$v[3]; raw=$v}
    }
    $common=@('scroll','nav','style','resize','switch','menu')
    $phases=@($events | Where-Object event -eq 'summary' | Select-Object -ExpandProperty phase)
    foreach($phase in ($phases+@('controls'))){
        $selected=if($phase -eq 'controls'){$common}else{@($phase)}
        $group=@($events | Where-Object {$_.phase -in $selected})
        $summary=@($group | Where-Object event -eq 'summary')
        $metrics=[ordered]@{run=$run; phase=$phase}
        foreach($type in 'input','queue','paint','interval'){
            $samples=if($type -eq 'interval'){
                if($phase -eq 'animation'){
                    $starts=@($group | Where-Object event -eq 'paint' | Select-Object -ExpandProperty start)
                    for($i=1;$i -lt $starts.Count;$i++){$starts[$i]-$starts[$i-1]}
                }
            }else{$group | Where-Object event -eq $type | Select-Object -ExpandProperty ms}
            $metrics["${type}_n"]=($samples | Measure-Object).Count
            $metrics["${type}_p50"]=Get-RankValue $samples .50
            $metrics["${type}_p95"]=Get-RankValue $samples .95
            $metrics["${type}_max"]=Get-RankValue $samples 1
        }
        $wall=($summary | Measure-Object ms -Sum).Sum
        $cpu=($summary | ForEach-Object {[double]$_.raw[4]} | Measure-Object -Sum).Sum
        $metrics.cpu_pct=[math]::Round(100*$cpu/($wall*12),2)
        $metrics.peak_bytes=($summary | ForEach-Object {[long]$_.raw[5]} | Measure-Object -Maximum).Maximum
        $metrics.gdi=($summary | ForEach-Object {[int]$_.raw[6]} | Measure-Object -Maximum).Maximum
        $metrics.draw_calls_max=($group | Where-Object event -eq 'paint' | ForEach-Object {[int]$_.raw[4]} | Measure-Object -Maximum).Maximum
        $idx=7
        foreach($k in 'paints','timers','erase','invalidate','layout','layout_ms','controls','controls_ms','projection','projection_ms','assembly','assembly_ms','projection_hits'){
            $metrics[$k]=[math]::Round(($summary | ForEach-Object {[double]$_.raw[$idx]} | Measure-Object -Sum).Sum,3)
            $idx++
        }
        [pscustomobject]$metrics
    }
}
