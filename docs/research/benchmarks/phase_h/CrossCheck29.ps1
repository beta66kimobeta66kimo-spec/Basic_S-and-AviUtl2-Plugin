$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$log=Get-Content -Encoding UTF8 "$d/board29-combo.txt"
function VerifyNumber($id,$actual,$reference,$tol){
    if(!$actual){throw "Missing $id"}
    $value=[double]$actual
    $err=[math]::Abs($value-$reference)
    if(!($err -le $tol)){throw "Mismatch $id"}
    "$id,$value,$reference,$err,$($err/[math]::Abs($reference)),$tol"
}
'case,actual,expected,absolute,relative,tolerance'
VerifyNumber forward (($log -match '^Pad forward,')[0].Split(',')[1]) (50/[math]::Sqrt(2)) 1e-8
VerifyNumber inverse10 (($log -match '^Pad inverse,')[0].Split(',')[1]) ([math]::Log(10)/[math]::Log(2)) 1e-8
VerifyNumber inverse1 (($log -match '^located,.*,1$')[0].Split(',')[1]) ([math]::Log(100)/[math]::Log(2)) 1e-12
VerifyNumber pdfLeft (($log -match '^located,.*,0\.2$')[0].Split(',')[1]) (-[math]::Sqrt(-[math]::Log(2*[math]::PI*0.04))) 1e-12
VerifyNumber expectation (($log -match '^E\[X\]')[0].Split('=')[1]) (3/4) 1e-12
VerifyNumber variance (($log -match '^Var\(')[0].Split('=')[1]) (3/16) 1e-12
if(!($log -contains 'invalid weights,Invalid weight total')){throw 'Missing rejection'}
