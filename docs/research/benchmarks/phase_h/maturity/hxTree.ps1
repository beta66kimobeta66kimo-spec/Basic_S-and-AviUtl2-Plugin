param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$t=[IO.File]::ReadAllText("$m/hxAll.ps1")
$helper=[IO.File]::ReadAllText("$m/hFinal.ps1")
$path=$helper.Substring($helper.IndexOf("Action<string> pathDialog"),$helper.IndexOf("string project=")-$helper.IndexOf("Action<string> pathDialog"))
$t=$t.Substring(0,$t.IndexOf('            int results='))+$path+@"
for(int i=0;i<4;i++){
 var box=Control(stats,301);
 SendMessageW(box,0x14e,46,z);SendMessageW(stats,273,301+65536,box);
 var measures=Control(stats,303);
 SendMessageW(measures,0x185,0,new IntPtr(-1));
 for(int j=0;j<3;j++)SendMessageW(measures,0x185,1,new IntPtr(j));
 SendMessageW(Control(stats,357),0x14e,i,z);SendMessageW(Control(stats,358),0x14e,i%2,z);
 SetText(Control(stats,306),12,0,i%2==1?"8":"3");
 SendMessageW(Control(stats,315),0xf5,0,z);
 var hist=Control(stats,302);
 for(int j=0;j<60&&(int)SendMessageW(hist,0x18b,0,z)!=i+1;++j)Thread.Sleep(50);
 Shot(main,dest+"-table"+i);
 if((int)SendMessageW(hist,0x18b,0,z)!=i+1)throw new Exception("Tree failed");
 var views=Control(stats,334);
 for(int j=1;j<(int)SendMessageW(views,0x146,0,z);j++){
 SendMessageW(views,0x14e,j,z);SendMessageW(stats,273,334+65536,views);Thread.Sleep(200);
 Shot(main,dest+"-"+i+"-"+j);
 if(j==3){Command(stats,335);pathDialog(dest+"-"+i+"-tree.png");}
 }
 Console.WriteLine("tree,"+i+",rows,"+SendMessageW(GetDlgItem(stats,317),0x1004,0,z));
}
string project=dest+".bspj";
if(System.IO.File.Exists(project))throw new Exception("No overwrite");
Command(main,40004);pathDialog(project);Command(main,40002);pathDialog(project);
Command(main,40102);Thread.Sleep(800);stats=Find("BasicSStatistics",main);
var archive=Control(stats,302);
if((int)SendMessageW(archive,0x18b,0,z)!=4)throw new Exception("Reopen failed");
SendMessageW(archive,0x186,3,z);SendMessageW(stats,273,302+65536,archive);
var restored=Control(stats,334);
if((int)SendMessageW(restored,0x14e,3,z)!=3)throw new Exception("No tree");
SendMessageW(stats,273,334+65536,restored);
Thread.Sleep(300);Shot(main,dest+"-restored");Console.WriteLine("reopened,4");
"@+$t.Substring($t.LastIndexOf("'+"+'$s.Substring'))
& ([scriptblock]::Create($t)) $Tag
