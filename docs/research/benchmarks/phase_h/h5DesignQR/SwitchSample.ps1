$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$s=[IO.File]::ReadAllText("$d\StudySmoke.cs")
if($env:H5_FIXTURE -eq 'balanced'){$s=$s.Replace('life?3:100000','life?3:36')}
$s=$s.Replace('static Process app;','[DllImport("user32.dll")] static extern uint GetGuiResources(IntPtr h,int which);
    static Process app;
    static void Resources(string tag){
        app.Refresh();
        Console.WriteLine("resource,"+tag+","+app.TotalProcessorTime.TotalMilliseconds+","+app.WorkingSet64+","+app.PeakWorkingSet64+","+app.HandleCount+","+GetGuiResources(app.Handle,0));
    }')
$a=$s.IndexOf('            if(life){',$s.IndexOf('var stats=Find'))
$b=$s.IndexOf('            SendMessageW(Control(stats,315)', $a)
$csv="$HOME\Downloads\Basic_S_Test_100000.csv"
$env:H5_MAX='12'
if($env:H5_FIXTURE -eq 'balanced'){$csv="$d\balanced.csv";$env:H5_MAX='15'}
$s=$s.Substring(0,$a)+@"
for(int method=8;method<=($env:H5_MAX);method++){
    var box=Control(stats,301);
    if((int)SendMessageW(box,0x14e,method,z)!=method)throw new Exception("Missing method");
    SendMessageW(stats,273,301+65536,box);
    var measures=Control(stats,303);
    SendMessageW(measures,0x185,0,new IntPtr(-1));
    foreach(int j in (method==15?new[]{1,2,3,4,5,6,7}:method==8?new[]{2,3}:new[]{2}))SendMessageW(measures,0x185,1,new IntPtr(j));
    SendMessageW(Control(stats,304),0x14e,method==15?1:method==8?7:5,z);
    if(method==13)SendMessageW(Control(stats,343),0x14e,10,z);
    SendMessageW(Control(stats,305),0x14e,1,z);
    var button=Control(stats,315);
    var timer=Stopwatch.StartNew();
    SendMessageW(button,0xf5,0,z);
    Console.WriteLine("submit,"+method+","+timer.Elapsed.TotalMilliseconds);
    for(int j=0;j<2000 && (int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z)!=method-7;j++){
        var t=Stopwatch.StartNew();
        SendMessageW(main,0,0,z);
        Console.WriteLine("ping,"+method+","+t.Elapsed.TotalMilliseconds);
        Thread.Sleep(5);
    }
    Console.WriteLine("published,"+method+","+timer.Elapsed.TotalMilliseconds);
    Thread.Sleep(350);
    Shot(main,dest+"-"+method);
    int n=(int)SendMessageW(GetDlgItem(stats,317),0x1004,0,z);
    Console.WriteLine("method,"+method+",rows,"+n);
    if(n<1 || (int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z)!=method-7)throw new Exception("Missing analysis");
}
if($env:H5_MAX==12){
    int previous=(int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z);
    SendMessageW(Control(stats,315),0xf5,0,z);
    SendMessageW(GetDlgItem(stats,316),0xf5,0,z);
    for(int j=0;j<400 && !IsWindowEnabled(GetDlgItem(stats,315));j++)Thread.Sleep(10);
    if(!IsWindowEnabled(GetDlgItem(stats,315)) || previous!=(int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z))
        throw new Exception("Cancelled analysis published or still busy");
    Console.WriteLine("cancel,history-preserved");
    Resources("start");
    for(int j=0;j<300;j++){
        var target=j%2==0?workspace:stats;
        var t=Stopwatch.StartNew();
        Command(main,j%2==0?40100:40102);
        while(!IsWindowVisible(target) && t.ElapsedMilliseconds<4000)Thread.Sleep(1);
        if(!IsWindowVisible(target))throw new Exception("Switch timeout");
        SendMessageW(target,0,0,z);
        Console.WriteLine("switch,"+(j%2==0?"data":"stats")+","+t.Elapsed.TotalMilliseconds);
        Thread.Sleep(120);
        if(j%30==29)Resources("switch"+(j+1));
    }
    Resources("end");
    Thread.Sleep(2000);Resources("idle");
}
for(int i=0;i<2;i++){
    Command(main,40006+i);Thread.Sleep(650);
    int n=(int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z);
    Console.WriteLine("history,"+n);
    if(n!=$env:H5_MAX-8+i)throw new Exception("History");
}
"@+$s.Substring($s.LastIndexOf('        }finally{'))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$dest="$d\h5DesignQR\soak-$env:PROBE_RUN"
if(Test-Path "$dest.txt"){throw 'Use fresh suffix'}
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,$csv,$dest,$false)
}finally{[Console]::SetOut($prev);$log.Dispose()}
