$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$s=[IO.File]::ReadAllText("$d\StudySmoke.cs")
$a=$s.IndexOf('            Command(main,40102);')
$s=$s.Substring(0,$a)+'if(life){'+$s.Substring($a,$s.IndexOf('            Thread.Sleep(300);Shot(main,dest);')-$a)+@"
if(count!=3)throw new Exception("Life result");
Inspect(main,dest+"-life","5",703,1);
}else{
Command(workspace,490);var pad=Find("BasicSResearchPad",main);
Select(pad,501,4);
SendMessageW(pad,273,563,z);
Console.WriteLine("Pad forward,"+Read(pad,562));
if(Math.Abs(Double.Parse(Read(pad,562))-35.35533905932738)>1e-8)throw new Exception("Pad forward");
SendMessageW(pad,273,564,z);
SetText(Control(pad,562),12,0,"10");SendMessageW(pad,273,564,z);
if(Math.Abs(Double.Parse(Read(pad,561))-Math.Log(10,2))>1e-8)throw new Exception("Pad inverse");
Console.WriteLine("Pad inverse,"+Read(pad,561));
Inspect(main,dest+"-half","1",704,1);
Select(pad,501,2);Select(pad,523,1);Inspect(main,dest+"-pdf","0.2",704,2);
Command(pad,500);Thread.Sleep(400);
            Command(main,40101);Thread.Sleep(350);
            Command(main,101);Thread.Sleep(500);Select(main,200,2);Command(main,204);Thread.Sleep(500);Command(main,100);Thread.Sleep(300);Command(main,221);
            var manager=Find("BasicSStandaloneDatasetManager",z);
            var list=Control(manager,10);
            SendMessageW(list,0x186,0,z);
            SendMessageW(manager,273,65536+10,list);
            Command(manager,14);Command(manager,21);
            var mapping=Find("BasicSStandaloneDatasetChartDialog",z);
            foreach(int id in new int[]{10,11}){
                var box=Control(mapping,id);
                SendMessageW(box,0x14e,id==10?0:3,z);
                SendMessageW(mapping,273,id+65536,box);
            }
            Control(mapping,28);Command(mapping,28);
            Thread.Sleep(1600);
            if(IsWindowVisible(mapping)||!IsWindowEnabled(main))throw new Exception("Mapping did not close");

Command(main,204);Thread.Sleep(2800);Shot(main,dest+"-viz");Inspect(main,dest+"-scatter","1",703,1);
Command(main,101);Thread.Sleep(300);Select(main,200,1);Command(main,204);Thread.Sleep(2000);
Inspect(main,dest+"-line","1.5",703,1);
Command(main,40104);Thread.Sleep(500);
var pairs=Control(main,40502);
SendMessageW(pairs,0x185,1,new IntPtr(0));SendMessageW(pairs,0x185,1,new IntPtr(1));
SendMessageW(main,273,40502+65536,pairs);
Command(main,40505);var confirm=Find("#32770",z);Command(confirm,1);
Thread.Sleep(3000);var cards=Control(main,40510);
SendMessageW(cards,0x185,0,new IntPtr(-1));SendMessageW(cards,0x185,1,z);
SendMessageW(main,273,40510+65536,cards);Thread.Sleep(500);
Inspect(main,dest+"-board","45",703,-1);
}
}finally{if(!app.HasExited)app.Kill();app.Dispose();}
}
static void Select(IntPtr h,int id,int i){
SendMessageW(Control(h,id),0x14e,i,z);SendMessageW(h,273,id+65536,GetDlgItem(h,id));
}
[DllImport("user32.dll")] static extern IntPtr GetParent(IntPtr f);
[DllImport("user32.dll")] static extern int GetDlgCtrlID(IntPtr f);
[DllImport("user32.dll",EntryPoint="SendMessageW",CharSet=CharSet.Unicode)]
static extern IntPtr GetText(IntPtr h,int msg,int n,StringBuilder b);
static string Read(IntPtr dlg,int id){
    var buffer=new StringBuilder(256);GetText(GetDlgItem(dlg,id),13,256,buffer);return buffer.ToString();
}
static void Inspect(IntPtr main,string file,string value,int by,int expected){
Console.WriteLine("open,"+file);
PostMessageW(main,256,119,z);
var dlg=Find("#32770",z);Thread.Sleep(400);
if(GetDlgItem(dlg,700)==z){Shot(dlg,file+"-error");throw new Exception("ICIA unavailable");}
if(file.EndsWith("-line")){
    SetText(Control(dlg,701),12,0,value);SendMessageW(dlg,273,703,z);
    if((int)SendMessageW(Control(dlg,705),0x18b,0,z)!=0)throw new Exception("Implicit interpolation");
    Select(dlg,720,2);SendMessageW(dlg,273,703,z);
    SendMessageW(Control(dlg,705),0x186,0,z);SendMessageW(dlg,273,705+65536,z);
    if(Read(dlg,702)!="90")throw new Exception("Step");
    Console.WriteLine("step,90");Select(dlg,720,1);
}
SetText(Control(dlg,by==703?701:702),12,0,value);SendMessageW(dlg,273,by,z);
var count=(int)SendMessageW(Control(dlg,705),0x18b,0,z);
Console.WriteLine("intersections,"+count);
if(expected<0?count<2:count!=expected)throw new Exception("Result count");
SendMessageW(Control(dlg,705),0x186,0,z);SendMessageW(dlg,273,705+65536,z);
Console.WriteLine("located,"+Read(dlg,701)+","+Read(dlg,702));
if(file.EndsWith("-line")&&Read(dlg,702)!="88")throw new Exception("Interpolation");
if(file.EndsWith("-half")&&Math.Abs(Double.Parse(Read(dlg,701))-Math.Log(100,2))>1e-12)throw new Exception("Inverse location");
if(file.EndsWith("-life")&&Read(dlg,702)!="90")throw new Exception("Life age");
if(file.EndsWith("-board")){
    SendMessageW(Control(dlg,722),0xf5,0,z);
    Console.WriteLine("page2,"+Read(dlg,717));
    if(!Read(dlg,717).Contains("513"))throw new Exception("Paging");
}
SetText(Control(dlg,707),12,0,"R1");SendMessageW(dlg,273,708,z);
var list=Control(dlg,713);
if((int)SendMessageW(list,0x18b,0,z)!=1)throw new Exception("Pin");
SendMessageW(dlg,273,714,z);
if((int)SendMessageW(list,0x18b,0,z)!=0)throw new Exception("Undo");
SendMessageW(dlg,273,715,z);
if((int)SendMessageW(list,0x18b,0,z)!=1)throw new Exception("Redo");
if(file.EndsWith("-half")){
    Select(dlg,706,3);SetText(Control(dlg,702),12,0,"0.75");SetText(Control(dlg,707),12,0,"75%");
    SendMessageW(dlg,273,708,z);
    if((int)SendMessageW(list,0x18b,0,z)!=2)throw new Exception("Ratio");
    foreach(int op in new[]{710,712,710,711,711,709}){
        SendMessageW(list,0x186,1,z);SendMessageW(dlg,273,713+65536,z);
        if(op==709)SetText(Control(dlg,707),12,0,"ratio");
        SendMessageW(dlg,273,op,z);
        if((int)SendMessageW(list,0x18b,0,z)!=2)throw new Exception("Edit");
    }
    Console.WriteLine("ratio,locked_remove_rejected,visibility,edit");
}
var canvas=Control(dlg,700);
var times=new double[31];
for(int i=0;i<times.Length;i++){
var sw=Stopwatch.StartNew();SendMessageW(canvas,512,0,new IntPtr((120+i)+(130<<16)));
times[i]=sw.Elapsed.TotalMilliseconds;
}
Console.WriteLine("WM_MOUSEMOVE_ms,"+String.Join(",",times));
Thread.Sleep(450);app.Refresh();var cpu=app.TotalProcessorTime;
Thread.Sleep(1500);app.Refresh();
Console.WriteLine("idleCPUms1500,peakWS,"+(app.TotalProcessorTime-cpu).TotalMilliseconds+","+app.PeakWorkingSet64);
Thread.Sleep(200);Shot(dlg,file);
var path=file+"-export.png";
if(System.IO.File.Exists(path))throw new Exception("Choose new run name");
Command(dlg,716);Thread.Sleep(800);
var chooser=Find("#32770",z);
for(int k=0;k<45&&chooser==dlg;k++){Thread.Sleep(200);chooser=Find("#32770",z);}
if(chooser==dlg)throw new Exception("File dialog");
var combo=GetDlgItem(chooser,1148);
Thread.Sleep(900);
var box=Find("Edit",combo==z?chooser:combo);
var items=new StringBuilder(128);
WinEnum fields=delegate(IntPtr f,IntPtr unused){
GetClassName(f,items,128);
if(items.ToString()=="Edit"&&IsWindowVisible(f)){
var parent=GetParent(f);GetClassName(parent,items,128);
Console.WriteLine("Edit "+GetDlgCtrlID(f)+" parent "+items+" "+GetDlgCtrlID(parent));
if(items.ToString()=="ComboBox")box=f;
}
return true;};
EnumChildWindows(chooser,fields,z);
SetText(box,12,0,path);Thread.Sleep(500);Command(chooser,1);
for(int i=0;i<100&&!System.IO.File.Exists(path);i++)Thread.Sleep(50);
if(!System.IO.File.Exists(path))throw new Exception("Missing export chooser "+IsWindowVisible(chooser));
Thread.Sleep(250);Command(dlg,2);Thread.Sleep(350);
Console.WriteLine("history_export,ok");
}
}
"@
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$exe=(Resolve-Path build_pr120/Release/BasicS.exe).Path
$dest="$d\f1-$env:PROBE_RUN"
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
$log.AutoFlush=$true
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run($exe,"$HOME\Downloads\Basic_S_Test_100000.csv",$dest,$false)
 [StudySmoke]::Run($exe,"$d\F1-life.csv",$dest,$true)
}finally{[Console]::SetOut($prev);$log.Dispose()}
