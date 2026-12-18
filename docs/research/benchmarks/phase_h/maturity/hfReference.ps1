param([string]$Python,[string]$Tag)
$ErrorActionPreference='Stop'
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$out=New-Item -ItemType Directory -Path (Join-Path $m $Tag)
foreach($case in @(@('--pca','h9oracle','h9check'),@('--cluster','kmRef','clusterCheck'),@('--pca-reference','h9reference','h9large'),@('--cluster-large','hfLargeFixed','hfOracle'))){
    $stdout=Join-Path $out.FullName ($case[1]+'.log')
    & build_pr120/Release/StatisticalEngineTests.exe $case[0] | Set-Content -Encoding UTF8 $stdout
    if($LASTEXITCODE){throw $case[0]}
    $script=Join-Path $m ($case[2]+'.py')
    & $Python -c 'import sys,pathlib;exec(compile(pathlib.Path(sys.argv[1]).read_bytes(),sys.argv[1],"exec"),{"__file__":sys.argv[2]})' $script $stdout
    if($LASTEXITCODE){throw $case[2]}
}
