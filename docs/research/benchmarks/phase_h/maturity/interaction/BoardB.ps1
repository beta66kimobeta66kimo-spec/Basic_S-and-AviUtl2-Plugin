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
$csv=$null
$env:H5_MAX='12'
if($env:H5_FIXTURE -eq 'balanced'){$csv="$d\maturity\B.csv";$env:H5_MAX='21'}
$s=$s.Substring(0,$a)+@"
int countOut=0;
foreach(int method in new[]{22,23,24,25,26,27}){
    countOut++;
    var box=Control(stats,301);
    if((int)SendMessageW(box,0x14e,method,z)!=method)throw new Exception("Missing method");
    SendMessageW(stats,273,301+65536,box);
    var measures=Control(stats,303);
    SendMessageW(measures,0x185,0,new IntPtr(-1));
    SendMessageW(measures,0x185,1,new IntPtr(method==26?2:0));
    SendMessageW(Control(stats,304),0x14e,(method==24||method==26)?2:method==27?4:5,z);
    if(method>=23){
        SendMessageW(Control(stats,344),0x14e,3,z);
        SetText(Control(stats,345),12,0,"A");
        SendMessageW(Control(stats,346),0x14e,method==23?1:0,z);
        SendMessageW(Control(stats,347),0x14e,method==23?3:1,z);
    }
    if(method==27)SendMessageW(Control(stats,352),0x14e,2,z);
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
    foreach(int id in (method==27?new[]{1,2,3,4,5,6,7}:method>=26?new[]{1,2}:method<=23?new[]{1,2,3,4,5,6}:new[]{1,2,3,4})){
        if((int)SendMessageW(view,0x14e,id,z)!=id)throw new Exception("Missing result view");
        SendMessageW(stats,273,334+65536,view);
        Thread.Sleep(220);
        if(id==1&&(method<=23||method>=26)){
            SetText(Control(stats,350),12,0,method==22?"1":method==26?"2":method==27?"2,1,1,1":"raw:1|category.1");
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
if((int)SendMessageW(history,0x18b,0,z)!=6)throw new Exception("Reopen history");
SendMessageW(history,0x186,5,z);SendMessageW(stats,273,302+65536,history);
Thread.Sleep(500);Shot(main,dest+"-reopened");
Command(stats,319);
var mapping=Find("BasicSStandaloneDatasetChartDialog",z);
Thread.Sleep(600);Shot(mapping,dest+"-mapping");
Command(mapping,28);Thread.Sleep(700);
if(IsWindowVisible(mapping))throw new Exception("Mapping rejected");
Command(main,40101);Thread.Sleep(600);
Shot(main,dest+"-visual");
for(int cycle=0;cycle<10;cycle++){
    Command(main,40100);Thread.Sleep(140);
    Command(main,40102);Thread.Sleep(140);
    Command(main,40101);Thread.Sleep(140);
    Resources("switch"+cycle);
}
Resources("idleStart");
Thread.Sleep(2000);
Resources("idleEnd");
Command(main,40104);Thread.Sleep(900);
var source=Control(main,40500);
int coxIndex=(int)SetText(source,0x14c,-1,"Cox");
if(coxIndex<0)throw new Exception("Missing Cox in Dashboard");
SendMessageW(source,0x14e,coxIndex,z);
SendMessageW(main,273,40500+65536,source);
var pairs=Control(main,40502);
SendMessageW(pairs,0x185,1,z);
SendMessageW(main,273,40502+65536,pairs);
Thread.Sleep(300);Shot(main,dest+"-pairs");
Command(main,40505);
var confirmation=Find("#32770",z);
Thread.Sleep(250);
Command(confirmation,1);
Thread.Sleep(750);
Shot(main,dest+"-dashboard");
var cards=Control(main,40510);
int cardCount=(int)SendMessageW(cards,0x18b,0,z);
Console.WriteLine("cards,"+cardCount);
if((int)SendMessageW(source,0x147,0,z)!=coxIndex)throw new Exception("Dashboard source changed");
if(cardCount<1)throw new Exception("No cards");
SendMessageW(cards,0x185,1,z);SendMessageW(main,273,40510+65536,cards);
Thread.Sleep(350);
Command(main,40979);
var probe=Find("#32770",z);Thread.Sleep(500);
Shot(probe,dest+"-icia");
if(GetDlgItem(probe,700)==z)throw new Exception("No ICIA");
SetText(GetDlgItem(probe,701),12,0,"0.28849343991707904");
Command(probe,703);Thread.Sleep(300);Shot(probe,dest+"-icia-query");
Console.WriteLine("probeHits,"+(int)SendMessageW(GetDlgItem(probe,705),0x18b,0,z));
PostMessageW(probe,16,0,z);Thread.Sleep(500);
file=dest+"-with-board.bspj";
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
Command(main,40104);Thread.Sleep(850);
if((int)SendMessageW(GetDlgItem(main,40510),0x18b,0,z)!=1)throw new Exception("No reopened board");
Shot(main,dest+"-board-open");Console.WriteLine("reopenBoard,1");
"@+$s.Substring($s.LastIndexOf('        }finally{'))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$dest="$d\maturity\interaction\design-$env:PROBE_RUN"
if(Test-Path "$dest.txt"){throw 'Use fresh suffix'}
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,$csv,$dest,$false)
}finally{[Console]::SetOut($prev);$log.Dispose()}
