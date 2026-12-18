$ErrorActionPreference='Stop'
$env:H5_FIXTURE='balanced'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$s=[IO.File]::ReadAllText("$d\StudySmoke.cs")
if($env:H5_FIXTURE -eq 'balanced'){$s=$s.Replace('life?3:100000','life?3:120')}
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
if($env:H5_FIXTURE -eq 'balanced'){$csv="$d\h6Model\model.csv";$env:H5_MAX='21'}
$s=$s.Substring(0,$a)+@"
int countOut=0;
foreach(int method in new[]{22,23,24,25,26}){
    countOut++;
    var box=Control(stats,301);
    if((int)SendMessageW(box,0x14e,method,z)!=method)throw new Exception("Missing method");
    SendMessageW(stats,273,301+65536,box);
    var measures=Control(stats,303);
    SendMessageW(measures,0x185,0,new IntPtr(-1));
    SendMessageW(measures,0x185,1,new IntPtr(method==26?2:0));
    SendMessageW(Control(stats,304),0x14e,(method==24||method==26)?2:5,z);
    if(method>=23){
        SendMessageW(Control(stats,344),0x14e,3,z);
        SetText(Control(stats,345),12,0,"A");
        SendMessageW(Control(stats,346),0x14e,method==23?1:0,z);
        SendMessageW(Control(stats,347),0x14e,method==23?3:1,z);
    }
    if(method==25){
        SendMessageW(Control(stats,348),0x14e,4,z);
        SendMessageW(Control(stats,349),0xf1,1,z);
    }
    SendMessageW(Control(stats,305),0x14e,1,z);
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
    Thread.Sleep(350);
    Resources("method"+method);
    Shot(main,dest+"-"+method);
    var view=Control(stats,334);
    foreach(int id in (method==26?new[]{1,2}:method<=23?new[]{1,2,3,4,5,6}:new[]{1,2,3,4})){
        if((int)SendMessageW(view,0x14e,id,z)!=id)throw new Exception("Missing result view");
        SendMessageW(stats,273,334+65536,view);
        Thread.Sleep(220);
        if(id==1&&method<=23){
            SetText(Control(stats,350),12,0,method==22?"1":"1,-1,-1,1");
            SendMessageW(Control(stats,351),0xf5,0,z);
            Thread.Sleep(200);
        }
        Shot(main,dest+"-"+method+"-view"+id);
        if((method==22 && id==5)||(method==26 && id==2)){
            string png=dest+(method==26?"-km.png":"-qq.png");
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
"@+$s.Substring($s.LastIndexOf('        }finally{'))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$dest="$d\h6Model\design-$env:PROBE_RUN"
if(Test-Path "$dest.txt"){throw 'Use fresh suffix'}
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,$csv,$dest,$false)
}finally{[Console]::SetOut($prev);$log.Dispose()}
