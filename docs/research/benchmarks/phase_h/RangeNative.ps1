$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$base=[IO.File]::ReadAllText("$d\F1Native.ps1")
Invoke-Expression $base.Substring(0,$base.IndexOf('Add-Type -TypeDefinition'))
$s=$s.Remove($s.IndexOf('Command(workspace,490);'),$s.IndexOf('Command(main,40101);')-$s.IndexOf('Command(workspace,490);'))
$s=$s.Replace('Command(main,101);Thread.Sleep(300);Select(main,200,1);','Thread.Sleep(800);Shot(main,dest+"-original");Command(main,101);Thread.Sleep(300);Select(main,200,1);')
$s=$s.Replace('if(file.EndsWith("-line")){',@"
bool board=file.EndsWith("-board");
var initial=Read(dlg,723);
string[] bounds=board?new[]{"50","70","145","180"}:new[]{"100","500","35","70"};
for(int i=0;i<4;i++)SetText(Control(dlg,723+i),12,0,bounds[i]);
SendMessageW(dlg,273,727,z);Thread.Sleep(300);Shot(dlg,file+"-local");
SendMessageW(dlg,273,714,z);if(Read(dlg,723)!=initial)throw new Exception("Undo range");
SendMessageW(dlg,273,715,z);if(Read(dlg,723)!=bounds[0])throw new Exception("Redo range");
Console.WriteLine("viewport history,ok");
if(file.EndsWith("-line")){
"@)
$s=$s.Replace('var canvas=Control(dlg,700);',@"
if(Read(dlg,723)!=initial)throw new Exception("Locate outside");
for(int i=0;i<4;i++)SetText(Control(dlg,723+i),12,0,bounds[i]);
SendMessageW(dlg,273,727,z);
SendMessageW(dlg,273,728,z);if(Read(dlg,723)!=initial)throw new Exception("Reset");
SendMessageW(dlg,273,714,z);if(Read(dlg,723)!=bounds[0])throw new Exception("Restore range");
Console.WriteLine("locate and reset,ok");
var canvas=Control(dlg,700);
"@)
$s=$s.Replace('Inspect(main,dest+"-board","45",703,-1);','Inspect(main,dest+"-board","45",703,-1);Thread.Sleep(900);Shot(main,dest+"-dashboard");')
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$dest="$d\range30-$env:PROBE_RUN"
if(Test-Path "$dest.txt"){throw 'Use fresh suffix'}
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
$log.AutoFlush=$true
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,"$HOME\Downloads\Basic_S_Test_100000.csv",$dest,$false)
}finally{[Console]::SetOut($prev);$log.Dispose()}
