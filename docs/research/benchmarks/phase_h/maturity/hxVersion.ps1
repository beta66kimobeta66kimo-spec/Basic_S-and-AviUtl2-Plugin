param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$t=[IO.File]::ReadAllText("$m/hfViews.ps1")
$t=$t.Substring(0,$t.IndexOf("            int modes="))+@"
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
 if(val.ToString()=="9"){
 SetText(cell,12,0,"19");SendMessageW(cell,256,13,z);ok=true;break;}
 SendMessageW(cell,256,27,z);
}
Shot(main,dest+"-draft");
if(!ok)throw new Exception("Missing original value");
Command(workspace,129);Thread.Sleep(900);Shot(main,dest+"-applied");
Command(main,40102);Thread.Sleep(700);stats=Find("BasicSStatistics",main);
box=Control(stats,301);
SendMessageW(box,0x14e,0,z);SendMessageW(stats,273,301+65536,box);
SendMessageW(Control(stats,305),0x14e,1,z);
SendMessageW(Control(stats,303),0x185,1,new IntPtr(-1));
SetText(Control(stats,306),12,0,"0.5");
SendMessageW(Control(stats,314),0xf1,1,z);
SendMessageW(Control(stats,315),0xf5,0,z);Thread.Sleep(1200);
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
 views=Control(stats,334);
 foreach(int j in new[]{0,2,6}){
 SendMessageW(views,0x14e,j,z);SendMessageW(stats,273,334+65536,views);Thread.Sleep(200);
 string id=dest+"-"+cycle+"-"+h+"-"+j;
 if(cycle==1&&j==6){
 var graph=GetDlgItem(stats,336);Rect gr;GetWindowRect(graph,out gr);
 string tip="";
 for(int px=gr.right-gr.left-5;px>=20;px-=5){
  var point=new IntPtr(px+(((gr.bottom-gr.top)/2)<<16));
  SendMessageW(graph,513,1,point);SendMessageW(graph,514,0,point);
  var hint=new StringBuilder(512);Read(GetDlgItem(stats,321),13,512,hint);
  tip=hint.ToString();
  if(tip.Contains(h==0?"x = 9 ":"x = 19 "))break;
 }
 Console.WriteLine("query,"+h+","+tip);
 foreach(int probe in new[]{4,9}){
 SetText(Control(stats,350),12,0,probe.ToString());
 SendMessageW(Control(stats,351),0xf5,0,z);
 var status=new StringBuilder(512);Read(GetDlgItem(stats,321),13,512,status);
 string expectedText=probe==4?"0.6  ":h==0?"1  ":"0.8  ";
 Console.WriteLine("F,"+h+","+status);
 if(!status.ToString().StartsWith("F("+probe+") = "+expectedText))throw new Exception("Wrong F(x)");
}
 if(!tip.Contains(h==0?"x = 9 ":"x = 19 ")||!tip.Contains("Row ID 5"))throw new Exception("Wrong snapshot");
}
Shot(main,id);
 if(cycle==1&&j==2){Command(stats,335);pathDialog(id+"-export.png");}
 }
 }
}
"@+$t.Substring($t.IndexOf('            app.Refresh();'))
& ([scriptblock]::Create($t)) $Tag
