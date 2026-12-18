param([Parameter(Mandatory=$true)][string]$Tag,[string]$Python='python')
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[a-zA-Z0-9_-]+$'){throw 'Use a fresh simple tag'}
$dest=Join-Path $PSScriptRoot $Tag
New-Item -ItemType Directory -Path $dest | Out-Null
$exe=(Resolve-Path build_pr120/Release/StatisticalEngineTests.exe).Path
$file=(Resolve-Path "$HOME/Downloads/Basic_S_Test_100000.csv").Path
Get-FileHash -Algorithm SHA256 $exe,$file,build_pr120/Release/BasicS.exe | Select-Object @{Name='File';Expression={Split-Path $_.Path -Leaf}},Hash | Export-Csv "$dest/hashes.csv" -NoTypeInformation
foreach($name in 'matrix','groups'){
    $stem=if($name -eq 'matrix'){'matrixV2'}else{'groupBench'}
    $proc=Start-Process -FilePath $exe -WindowStyle Hidden -ArgumentList "--$name",('"'+$file+'"') -PassThru -RedirectStandardOutput "$dest/$stem.csv" -RedirectStandardError "$dest/$stem-error.log"
    $peak=0
    while(!$proc.HasExited){
        $proc.Refresh()
        $peak=[Math]::Max([long]$peak,$proc.PeakWorkingSet64)
        Start-Sleep -Milliseconds 30
    }
    $proc.WaitForExit()
    "exit=$($proc.ExitCode),peak_sample=$peak,cpu_ms=$($proc.TotalProcessorTime.TotalMilliseconds)" | Set-Content "$dest/$stem-resource.txt" -Encoding ascii
    if($proc.ExitCode){throw $name}
}
& $exe | Select-String '^(partial|anova|two|kw|fried)'|ForEach-Object {$_.Line}|Set-Content -Encoding ascii "$dest/groupFixture.csv"
if($LASTEXITCODE){throw 'fixture'}
foreach($name in 'Association','Matrix','Groups'){
    $script=Join-Path $PSScriptRoot "Check$name.py"
    & $Python -c "import sys,pathlib; p=pathlib.Path(sys.argv[1]); d=sys.argv[2]; sys.argv=sys.argv[:1]; exec(compile(p.read_bytes(),str(p),'exec'),{'__file__':str(pathlib.Path(d)/p.name)})" $script $dest |Tee-Object "$dest/$name-check.log"
    if($LASTEXITCODE){throw $name}
}
