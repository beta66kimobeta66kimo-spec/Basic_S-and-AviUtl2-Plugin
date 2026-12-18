$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$base=[IO.File]::ReadAllText("$d\F1Native.ps1")
Invoke-Expression $base.Substring(0,$base.IndexOf('Add-Type -TypeDefinition'))
$s=$s.Replace('Select(pad,501,4);',@"
Select(pad,501,3);Select(pad,523,2);
SetText(Control(pad,507),12,0,"0 1");SetText(Control(pad,511),12,0,"0.25 0.75");
Command(pad,508);Thread.Sleep(400);Shot(main,dest+"-weights");
var weighted=Read(pad,516);Console.WriteLine(weighted);
if(!weighted.Contains("0.75")||!weighted.Contains("0.1875"))throw new Exception("Weighted");
SetText(Control(pad,511),12,0,"0.25 0.65");Command(pad,508);
if(Read(pad,516).Contains("0.1875"))throw new Exception("Stale weighted output");
Console.WriteLine("invalid weights,"+Read(pad,517));
Select(pad,501,4);
"@)
$s=$s.Replace('Command(main,101);Thread.Sleep(300);Select(main,200,1);','Thread.Sleep(750);Shot(main,dest+"-marked");Command(main,101);Thread.Sleep(300);Select(main,200,1);')
$s=$s.Replace('SendMessageW(main,273,40502+65536,pairs);','SendMessageW(pairs,0x185,1,new IntPtr(2));SendMessageW(pairs,0x185,1,new IntPtr(3));SendMessageW(main,273,40502+65536,pairs);')
$s=$s.Replace('Inspect(main,dest+"-board","45",703,-1);',@"
Inspect(main,dest+"-board","45",703,-1);
Thread.Sleep(1000);Shot(main,dest+"-board-marked");
if((int)SendMessageW(cards,0x18b,0,z)!=4)throw new Exception("Cards");
for(int i=1;i<=3;i++){
SendMessageW(cards,0x185,0,new IntPtr(-1));SendMessageW(cards,0x185,1,new IntPtr(i));
SendMessageW(main,273,40510+65536,cards);Thread.Sleep(400);
SendMessageW(main,273,40524+i,z);Thread.Sleep(500);
Console.WriteLine("item,"+i+","+Read(main,40511));
}
SetText(Control(main,40521),12,0,"BMI = weight / height\u00b2");
SendMessageW(main,273,40522,z);Thread.Sleep(1000);
Shot(main,dest+"-mixed");
Command(main,40006);Thread.Sleep(1300);Shot(main,dest+"-undo");
Command(main,40007);Thread.Sleep(1300);Shot(main,dest+"-redo");
Command(main,40516);Thread.Sleep(1300);Shot(main,dest+"-present");
Rect loc;GetWindowRect(main,out loc);
int cx=(loc.right+loc.left)/2,cy=(loc.top+loc.bottom)/2;
SendMessageW(main,522,(120<<16)+8,new IntPtr(cx+(cy<<16)));Thread.Sleep(800);
Shot(main,dest+"-zoom");Console.WriteLine("complete");
"@)
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$dest="$d\board29-$env:PROBE_RUN"
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
$log.AutoFlush=$true
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,"$HOME\Downloads\Basic_S_Test_100000.csv",$dest,$false)
}finally{[Console]::SetOut($prev);$log.Dispose()}
