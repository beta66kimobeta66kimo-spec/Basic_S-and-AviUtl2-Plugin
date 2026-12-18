param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$t=[IO.File]::ReadAllText("$m/hxAll.ps1")
$helper=[IO.File]::ReadAllText("$m/hFinal.ps1")
$path=$helper.Substring($helper.IndexOf("Action<string> pathDialog"),$helper.IndexOf("string project=")-$helper.IndexOf("Action<string> pathDialog"))
$inject='static void Shot('; $reader='[DllImport("user32.dll",EntryPoint="SendMessageW",CharSet=CharSet.Unicode)]static extern IntPtr Read(IntPtr h,int msg,int a,StringBuilder str); static void Shot('
$t=$t.Replace('hx.csv','hxSurv.csv').Replace(',24,11)',',3,3)')
$t=$t.Replace('$s=$s.Substring',('$s=$s.Replace('+"'"+$inject+"','"+$reader+"')"+[Environment]::NewLine+'$s=$s.Substring'))
$t=$t.Substring(0,$t.IndexOf('            int results='))+$path+@"
var box=Control(stats,301);
SendMessageW(box,0x14e,1,z);SendMessageW(stats,273,301+65536,box);
SendMessageW(Control(stats,305),0x14e,0,z);
Action<int,int> pick=(id,i)=>SendMessageW(GetDlgItem(stats,id),0x14e,i,z);
pick(307,0);pick(308,1);pick(309,2);pick(310,0);pick(311,0);
SendMessageW(Control(stats,313),0xf1,1,z);
SetText(Control(stats,306),12,0,"100000");
SendMessageW(Control(stats,314),0xf1,1,z);
SendMessageW(Control(stats,315),0xf5,0,z);Thread.Sleep(1300);
Command(main,40100);Thread.Sleep(700);
workspace=Find("BasicSPureDataWorkspace",main);grid=Control(workspace,114);
var cell=GetDlgItem(workspace,128);
bool ok=false;
for(int y=45;y<300;y+=9){
 var pixel=new IntPtr(100+(y<<16));
 SendMessageW(grid,513,1,pixel);SendMessageW(grid,514,0,pixel);
 SendMessageW(workspace,0x8048,0,z);
 if(!IsWindowVisible(cell))continue;
 var val=new StringBuilder(256);Read(cell,13,256,val);
 Console.WriteLine("value,"+y+","+val);
 if(val.ToString().StartsWith("0.2")){
 SetText(cell,12,0,"0.4");SendMessageW(cell,256,13,z);ok=true;break;}
 SendMessageW(cell,256,27,z);
}
Shot(main,dest+"-draft");
if(!ok)throw new Exception("Missing original value");
Command(workspace,129);Thread.Sleep(900);Shot(main,dest+"-applied");
Command(main,40102);Thread.Sleep(700);stats=Find("BasicSStatistics",main);
box=Control(stats,301);
SendMessageW(box,0x14e,1,z);SendMessageW(stats,273,301+65536,box);
SendMessageW(Control(stats,305),0x14e,0,z);
pick=(id,i)=>SendMessageW(GetDlgItem(stats,id),0x14e,i,z);
pick(307,0);pick(308,1);pick(309,2);pick(310,0);pick(311,0);
SendMessageW(Control(stats,313),0xf1,1,z);
SetText(Control(stats,306),12,0,"100000");
SendMessageW(Control(stats,314),0xf1,1,z);
SendMessageW(Control(stats,315),0xf5,0,z);Thread.Sleep(1300);
string project=dest+".bspj";
if(System.IO.File.Exists(project))throw new Exception("No overwrite");
for(int cycle=0;cycle<2;cycle++){
 if(cycle==1){
 Command(main,40004);pathDialog(project);Command(main,40002);pathDialog(project);
 Command(main,40102);Thread.Sleep(800);stats=Find("BasicSStatistics",main);}
 var hist=Control(stats,302);
 int length=(int)SendMessageW(hist,0x18b,0,z);Console.WriteLine("history,"+length);
 if(length!=2){Shot(main,dest+"-history");throw new Exception("Expected two versions");}
 for(int h=0;h<2;h++){
 SendMessageW(hist,0x186,h,z);SendMessageW(stats,273,302+65536,hist);Thread.Sleep(300);

 Shot(main,dest+"-life-"+cycle+"-"+h);
 Command(main,40979);var probe=Find("#32770",z);Thread.Sleep(500);
 if(GetDlgItem(probe,700)==z)throw new Exception("No ICIA");
 SetText(GetDlgItem(probe,701),12,0,"1");Command(probe,703);Thread.Sleep(400);
 Shot(probe,dest+"-probe-"+cycle+"-"+h);
 var list=GetDlgItem(probe,705);
 var txt=new StringBuilder(4096);
 if((int)SendMessageW(list,0x18b,0,z)!=1)throw new Exception("Expected one match");
 Read(list,0x189,0,txt);Console.WriteLine("hit,"+cycle+","+h+","+txt);
 if(txt.ToString()!=(h==0?"1 / 80000":"1 / 60000"))throw new Exception("Wrong saved lx");
 PostMessageW(probe,16,0,z);Thread.Sleep(400);
 }
}
"@+$t.Substring($t.LastIndexOf("'+"+'$s.Substring'))
& ([scriptblock]::Create($t)) $Tag
