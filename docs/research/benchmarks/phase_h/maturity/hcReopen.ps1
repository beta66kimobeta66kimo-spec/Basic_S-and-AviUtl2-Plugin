param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$driver=[IO.File]::ReadAllText("$m/PcaSmoke.cs")
$helper=[IO.File]::ReadAllText("$m/hFinal.ps1")
$left=$driver.IndexOf("Command(main,40100);")
$right=$driver.LastIndexOf("        }finally{")
$dialog=$helper.IndexOf("Action<string> pathDialog")
$stop=$helper.IndexOf("string project=")
if($left -lt 0 -or $right -le $left -or $dialog -lt 0 -or $stop -le $dialog){throw "Unexpected native driver structure"}
# Begin without importing a CSV, otherwise the unsaved-data prompt precedes Open.
$source=$driver.Substring(0,$left)+"IntPtr stats=z;"+$helper.Substring($dialog,$stop-$dialog)+@"
int run=0;
foreach(string fixture in new[]{"hxFinalTree","hxStepCheck","hxFinalTree"}){
 string project=System.IO.Path.Combine(System.IO.Path.GetDirectoryName(dest),fixture+".bspj");
 if(!System.IO.File.Exists(project))throw new Exception("Missing test project");
 Command(main,40002);pathDialog(project);Command(main,40102);Thread.Sleep(900);
 stats=Find("BasicSStatistics",main);
 var archive=Control(stats,302);
 int expectedCount=fixture=="hxFinalTree"?4:2;
 if((int)SendMessageW(archive,0x18b,0,z)!=expectedCount)throw new Exception("History count");
 SendMessageW(archive,0x186,expectedCount-1,z);SendMessageW(stats,273,302+65536,archive);
 var views=Control(stats,334);
 int mode=fixture=="hxFinalTree"?3:6;
 if((int)SendMessageW(views,0x14e,mode,z)!=mode)throw new Exception("Missing mode");
 SendMessageW(stats,273,334+65536,views);Thread.Sleep(400);
 Shot(main,dest+"-archive"+run);app.Refresh();
 Console.WriteLine("old,"+fixture+","+expectedCount+","+mode+","+app.WorkingSet64+","+app.HandleCount+","+GetGuiResources(app.Handle,0));++run;
}
string copy=dest+"-copy.bspj";
if(System.IO.File.Exists(copy))throw new Exception("No overwrite");
Command(main,40004);pathDialog(copy);Command(main,40002);pathDialog(copy);
Command(main,40102);Thread.Sleep(900);stats=Find("BasicSStatistics",main);
if((int)SendMessageW(Control(stats,302),0x18b,0,z)!=4)throw new Exception("Round trip failed");
Shot(main,dest+"-copy");Console.WriteLine("roundtrip,4");
"@+[Environment]::NewLine+$driver.Substring($right)
Add-Type -TypeDefinition $source -ReferencedAssemblies System.Drawing
[PcaSmoke]::Measure((Resolve-Path build_pr120/Release/BasicS.exe).Path,"","$m\$Tag",0,0)
