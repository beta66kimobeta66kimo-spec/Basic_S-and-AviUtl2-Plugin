param([string]$Tag,[string]$Csv,[switch]$OneMeasure)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$t=[IO.File]::ReadAllText("$m/hfViews.ps1")
$setup=@"
`$s=`$s.Replace('Command(main,40100);','
 Action<string> mem=stage=>{
 app.Refresh();Console.WriteLine("mem,"+stage+","+app.WorkingSet64+","+app.PrivateMemorySize64+","+app.PeakWorkingSet64+","+app.TotalProcessorTime.TotalMilliseconds+","+app.HandleCount+","+GetGuiResources(app.Handle,0));};
 mem("main");Command(main,40100);')
`$s=`$s.Replace('Command(workspace,101);','mem("data");Command(workspace,101);')
`$s=`$s.Replace('Command(main,40102);','mem("import");Command(main,40102);')
`$s=`$s.Replace('var box=Control(stats,301);','mem("statistics");var box=Control(stats,301);')
`$s=`$s.Replace('var views=Control(stats,334);','mem("result");var views=Control(stats,334);')
`$s=`$s.Replace('change(ecdf);change(0);}', 'change(ecdf);change(0);if(k%5==4)mem("cycle"+(k+1));}')
`$s=`$s.Replace('if(expected==6){','mem("cycles");Thread.Sleep(3000);mem("idle");if(expected==6){')
"@
$t=$t.Insert($t.IndexOf('Add-Type -TypeDefinition'),$setup+[Environment]::NewLine)
$n=32
if($OneMeasure){
 $n=1
 $pick=@'
$s=$s.Replace('SendMessageW(Control(stats,303),0x185,1,new IntPtr(-1));','SendMessageW(Control(stats,303),0x185,0,new IntPtr(-1));SendMessageW(Control(stats,303),0x185,1,z);')
'@
 $t=$t.Insert($t.IndexOf('Add-Type -TypeDefinition'),$pick+[Environment]::NewLine)
}
& ([scriptblock]::Create($t)) $Tag $Csv 100000 $n
