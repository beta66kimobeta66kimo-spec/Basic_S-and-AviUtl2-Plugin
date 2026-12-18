$ErrorActionPreference='Stop'
$env:H5_FIXTURE='balanced'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$s=[IO.File]::ReadAllText("$d\StudySmoke.cs")
if($env:H5_FIXTURE -eq 'balanced'){$s=$s.Replace('life?3:100000','life?3:120')}
$s=$s.Replace('static Process app;','[DllImport("user32.dll")] static extern uint GetGuiResources(IntPtr h,int which);
    [DllImport("dwmapi.dll")] static extern int DwmFlush();
    [DllImport("user32.dll")] static extern bool UpdateWindow(IntPtr window);
    static Process app;
    static void Resources(string tag){
        app.Refresh();
        Console.WriteLine("resource,"+tag+","+app.TotalProcessorTime.TotalMilliseconds+","+app.WorkingSet64+","+app.PeakWorkingSet64+","+app.HandleCount+","+GetGuiResources(app.Handle,0));
    }')
$a=$s.IndexOf('            if(life){',$s.IndexOf('var stats=Find'))
$b=$s.IndexOf('            SendMessageW(Control(stats,315)', $a)
$csv=$null
$env:H5_MAX='12'
if($env:H5_FIXTURE -eq 'balanced'){$csv="$d\maturity\A.csv";$env:H5_MAX='21'}
$s=$s.Replace('            Command(main,40102);',@"
            SendMessageW(workspace,273,138,z);Thread.Sleep(150);
            if((int)SendMessageW(grid,0x1032,0,z)!=120)throw new Exception("Select all");
            Shot(main,dest+"-selected");
            Command(workspace,140);
            var preview=Find("#32770",z);Thread.Sleep(200);Shot(preview,dest+"-clean");
            Command(preview,6);Thread.Sleep(800);
            Command(main,40102);
"@)
$a=$s.IndexOf('            if(life){',$s.IndexOf('var stats=Find'))
$s=$s.Substring(0,$a)+@"
int countOut=0;
foreach(int method in new[]{0,2,5,9,22}){
    countOut++;
    var box=Control(stats,301);
    if((int)SendMessageW(box,0x14e,method,z)!=method)throw new Exception("Missing method");
    SendMessageW(stats,273,301+65536,box);
    var measures=Control(stats,303);
    SendMessageW(measures,0x185,0,new IntPtr(-1));
    SendMessageW(measures,0x185,1,new IntPtr(method==22?0:3));
    if(method==5)SendMessageW(measures,0x185,1,z);
    if(method==2)SetText(Control(stats,340),12,0,"4");
    if(method==9||method==22)SendMessageW(Control(stats,304),0x14e,method==9?3:5,z);
    SendMessageW(Control(stats,305),0x14e,0,z);
    var button=Control(stats,315);
    var timer=Stopwatch.StartNew();
    SendMessageW(button,0xf5,0,z);
    Console.WriteLine("submit,"+method+","+timer.Elapsed.TotalMilliseconds);
    for(int j=0;j<350 && (int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z)!=countOut;j++){
        var t=Stopwatch.StartNew();
        SendMessageW(main,0,0,z);
        Console.WriteLine("ping,"+method+","+t.Elapsed.TotalMilliseconds);
        Thread.Sleep(5);
    }
    Console.WriteLine("published,"+method+","+timer.Elapsed.TotalMilliseconds);
    UpdateWindow(Control(stats,317));
    int hr=DwmFlush();
    Console.WriteLine("paintFence,"+method+","+timer.Elapsed.TotalMilliseconds+","+hr);
    Thread.Sleep(350);
    Resources("method"+method);
    Shot(main,dest+"-"+method);
    var view=Control(stats,334);
    foreach(int id in (method==22?new[]{1,2,5}:method==5||method==9?new[]{1,2}:new[]{1})){
        if((int)SendMessageW(view,0x14e,id,z)!=id)throw new Exception("Missing result view");
        SendMessageW(stats,273,334+65536,view);
        Thread.Sleep(220);
        Shot(main,dest+"-"+method+"-view"+id);
        if(method==22 && id==5){
            string png=dest+"-export.png";
            if(System.IO.File.Exists(png))throw new Exception("PNG exists");
            PostMessageW(Control(stats,335),0xf5,0,z);
            var save=Find("#32770",z);
            Thread.Sleep(450);
            var field=GetDlgItem(save,1148);
            var path=Find("Edit",field==z?save:field);
            if(SetText(path,12,0,png)==z)throw new Exception("PNG path");
            Command(save,1);
            for(int t=0;t<80&&!System.IO.File.Exists(png);t++)Thread.Sleep(100);
            Console.WriteLine("export,"+System.IO.File.Exists(png));
            if(IsWindowVisible(save)&&!System.IO.File.Exists(png))Command(save,2);
        }
    }
    SendMessageW(view,0x14e,0,z);SendMessageW(stats,273,334+65536,view);
    int n=(int)SendMessageW(GetDlgItem(stats,317),0x1004,0,z);
    Console.WriteLine("method,"+method+",rows,"+n);
    if(n<1 || (int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z)!=countOut)throw new Exception("Missing analysis");
}
for(int i=0;i<2;i++){
    Command(main,40006+i);Thread.Sleep(650);
    int n=(int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z);
    Resources("history"+i);
    Console.WriteLine("history,"+n);
    if(n!=countOut-1+i)throw new Exception("History");
}
Command(main,40009);Command(main,40011);Thread.Sleep(700);
Shot(main,dest+"-light");
var file=dest+"-roundtrip.bspj";
if(System.IO.File.Exists(file))throw new Exception("No overwrite");
foreach(int command in new[]{40004,40002}){
    Command(main,command);
    var box=Find("#32770",z);
    Thread.Sleep(450);
    var field=GetDlgItem(box,1148);
    var path=Find("Edit",field==z?box:field);
    if(SetText(path,12,0,file)==z)throw new Exception("project path");
    Command(box,1);
    Thread.Sleep(1000);
    if(IsWindowVisible(box)||!System.IO.File.Exists(file))throw new Exception("Project dialog");
    Console.WriteLine("project,"+command+","+new System.IO.FileInfo(file).Length);
}
Command(main,40102);Thread.Sleep(600);
stats=Find("BasicSStatistics",main);
var history=GetDlgItem(stats,302);
if((int)SendMessageW(history,0x18b,0,z)!=5)throw new Exception("Reopen history");
SendMessageW(history,0x186,4,z);SendMessageW(stats,273,302+65536,history);
Thread.Sleep(500);Shot(main,dest+"-reopened");
"@+$s.Substring($s.LastIndexOf('        }finally{'))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$dest="$d\maturity\design-$env:PROBE_RUN"
if(Test-Path "$dest.txt"){throw 'Use fresh suffix'}
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,$csv,$dest,$false)
}finally{[Console]::SetOut($prev);$log.Dispose()}
