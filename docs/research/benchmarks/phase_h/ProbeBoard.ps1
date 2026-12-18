$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$src=[IO.File]::ReadAllText("$d\DashboardSmoke.cs")
$src=$src.Substring(0,$src.IndexOf('foreach(int requested'))+@"
int prior=0;
foreach(int target in new[]{2,5,12,24,36,48,50}){
    SendMessageW(list,0x185,0,new IntPtr(-1));
    for(int i=0;i<target-prior;i++)SendMessageW(list,0x185,1,new IntPtr(i));
    SendMessageW(main,273,40502+65536,list);
    Command(main,40505);
    var popup=Find("#32770",z);
    if(GetDlgItem(popup,2)==z)throw new Exception("Unexpected popup");
    Command(popup,1);Thread.Sleep(1800);
    var cards=GetDlgItem(main,40510);
    if((int)SendMessageW(cards,0x18b,0,z)!=target)throw new Exception("Batch "+target);
    var cpu=app.TotalProcessorTime;Thread.Sleep(1400);app.Refresh();
    Console.WriteLine("cards,idleCPUms1400,peakWS,GDI,"+target+","+(app.TotalProcessorTime-cpu).TotalMilliseconds+","+app.PeakWorkingSet64+","+GetGuiResources(app.Handle,0));
    Shot(main,dest+"-"+target);
    Thread.Sleep(2500);app.Refresh();cpu=app.TotalProcessorTime;Thread.Sleep(1400);app.Refresh();
    Console.WriteLine("laterCPUms1400,"+target+","+(app.TotalProcessorTime-cpu).TotalMilliseconds);
    Command(main,40006);Thread.Sleep(400);
    if((int)SendMessageW(cards,0x18b,0,z)!=prior)throw new Exception("Undo");
    Command(main,40007);Thread.Sleep(400);
    if((int)SendMessageW(cards,0x18b,0,z)!=target)throw new Exception("Redo");
    Console.WriteLine("history,ok,"+target);
    prior=target;
}
var view=GetDlgItem(main,40510);
foreach(int row in new[]{0,12,24,48,0}){
    SendMessageW(view,0x185,0,new IntPtr(-1));
    SendMessageW(view,0x185,1,new IntPtr(row));
    SendMessageW(main,273,40510+65536,view);Thread.Sleep(700);
    Shot(main,dest+"-row"+row);
}
"@
$src+=$([IO.File]::ReadAllText("$d\DashboardSmoke.cs") -split '        }finally\{',2 | Select-Object -Last 1).Insert(0,'        }finally{')
Add-Type -TypeDefinition $src -ReferencedAssemblies System.Drawing
if(!$env:PROBE_RUN){$env:PROBE_RUN='latest'}
$dest="$d\probe-board-$env:PROBE_RUN"
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
$log.AutoFlush=$true
try {
    [Console]::SetOut($log)
    [DashboardSmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,"$HOME\Downloads\Basic_S_Test_100000.csv",$dest,$false)
    $log.WriteLine('completed')
} finally {
    [Console]::SetOut($prev)
    $log.Dispose()
}
