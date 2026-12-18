param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$live=[IO.File]::ReadAllText("$m/hxLive.ps1")
$step=[IO.File]::ReadAllText("$m/hxStep.ps1")
$hook=$step.Substring($step.IndexOf('$t=$t.Replace('),$step.IndexOf('& ([scriptblock]')-$step.IndexOf('$t=$t.Replace('))
$live=$live.Insert($live.IndexOf('& ([scriptblock]'),$hook)
$live=$live.Replace('if(j==0){',@"
if(cycle==1&&h==0&&j==6){
 Command(main,40979);var warning=Find("#32770",z);Thread.Sleep(500);
 Shot(warning,dest+"-stale");
 if(GetDlgItem(warning,700)!=z)throw new Exception("Stale ICIA opened");
 var msg=new StringBuilder(4096);Read(GetDlgItem(warning,65535),13,4096,msg);
 Console.WriteLine("warning,"+msg);
 PostMessageW(warning,16,0,z);Thread.Sleep(500);
 if(IsWindowVisible(warning))throw new Exception("Warning still open");
 if(!msg.ToString().Contains("stale analysis"))throw new Exception("Expected stale result warning");
}
if(j==0){
"@)
& ([scriptblock]::Create($live)) $Tag
