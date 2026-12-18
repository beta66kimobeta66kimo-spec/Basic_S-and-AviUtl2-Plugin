$ErrorActionPreference='Stop'
$env:H5_FIXTURE='balanced'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$s=[IO.File]::ReadAllText("$d\StudySmoke.cs")
if($env:H5_FIXTURE -eq 'balanced'){$s=$s.Replace('life?3:100000','life?3:35')}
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
if($env:H5_FIXTURE -eq 'balanced'){$csv="$d\h5DesignQR\unbalanced.csv";$env:H5_MAX='21'}
$s=$s.Substring(0,$a)+@"
for(int method=16;method<=($env:H5_MAX);method++){
    var box=Control(stats,301);
    if((int)SendMessageW(box,0x14e,method,z)!=method)throw new Exception("Missing method");
    SendMessageW(stats,273,301+65536,box);
    var measures=Control(stats,303);
    SendMessageW(measures,0x185,0,new IntPtr(-1));
    foreach(int j in (method==16?new[]{1,3}:new[]{2}))SendMessageW(measures,0x185,1,new IntPtr(j));
    SendMessageW(Control(stats,304),0x14e,method==16?3:5,z);
    if(method<=19)SendMessageW(Control(stats,343),0x14e,method==16?7:10,z);
    SendMessageW(Control(stats,305),0x14e,1,z);
    var button=Control(stats,315);
    var timer=Stopwatch.StartNew();
    SendMessageW(button,0xf5,0,z);
    Console.WriteLine("submit,"+method+","+timer.Elapsed.TotalMilliseconds);
    for(int j=0;j<2000 && (int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z)!=method-15;j++){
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
    if(n<1 || (int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z)!=method-15)throw new Exception("Missing analysis");
}
for(int i=0;i<2;i++){
    Command(main,40006+i);Thread.Sleep(650);
    int n=(int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z);
    Console.WriteLine("history,"+n);
    if(n!=$env:H5_MAX-16+i)throw new Exception("History");
}
"@+$s.Substring($s.LastIndexOf('        }finally{'))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$dest="$d\h5DesignQR\design-$env:PROBE_RUN"
if(Test-Path "$dest.txt"){throw 'Use fresh suffix'}
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,$csv,$dest,$false)
}finally{[Console]::SetOut($prev);$log.Dispose()}
