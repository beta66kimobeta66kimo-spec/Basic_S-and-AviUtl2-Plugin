$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$base=[IO.File]::ReadAllText("$d\PadSmoke.ps1")
Invoke-Expression $base.Substring(0,$base.IndexOf('Add-Type -TypeDefinition'))
$src=$src.Replace('}finally{if(!app.HasExited)',@"
Sel(pad,523,2);SetText(Control(pad,507),12,0,"500");Command(pad,508);
for(int i=0;i<200&&Read(pad,516)=="";i++)Thread.Sleep(50);
Console.WriteLine(Read(pad,516));Shot(main,dest+"-variance");
if(!Read(pad,516).Contains("variance.chi2.v1"))throw new Exception("Variance "+Read(pad,517));
Sel(pad,501,1);
SetText(Control(pad,507),12,0,"sqrt(x^2)+abs(x)");SendMessageW(pad,273,508,z);
string displayed=Read(pad,516);
Console.WriteLine("formula,"+displayed);
if(!displayed.Contains("\u221a")||!displayed.Contains("\u00b2")||!displayed.Contains("|x|"))throw new Exception("AST display");
Shot(main,dest+"-ast");
SetText(Control(pad,507),12,0,"x+*5");SendMessageW(pad,273,508,z);
if(!Read(pad,517).Contains("3"))throw new Exception("Error position "+Read(pad,517));
Shot(main,dest+"-syntax");
SetText(Control(pad,507),12,0,"2+sq*2");
SendMessageW(Control(pad,507),177,4,new IntPtr(4));
Sel(pad,523,0);SendMessageW(pad,273,524,z);
if(Read(pad,507)!="2+sqrt(*2")throw new Exception("Completion "+Read(pad,507));
Console.WriteLine("syntax and insert,ok");
}finally{if(!app.HasExited)
"@)
Add-Type -TypeDefinition $src -ReferencedAssemblies System.Drawing
$dest="$d\pad29-$env:PROBE_RUN"
if(Test-Path "$dest.txt"){throw 'Use a fresh suffix'}
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
$log.AutoFlush=$true
try{
 [Console]::SetOut($log)
 [PadSmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,"$HOME\Downloads\Basic_S_Test_100000.csv",$dest,$false)
}finally{[Console]::SetOut($prev);$log.Dispose()}
