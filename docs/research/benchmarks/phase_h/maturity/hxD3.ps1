param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$t=[IO.File]::ReadAllText("$m/hxD3base.ps1")
$helper=[IO.File]::ReadAllText("$m/hFinal.ps1")
$path=$helper.Substring($helper.IndexOf("Action<string> pathDialog"),$helper.IndexOf("string project=")-$helper.IndexOf("Action<string> pathDialog"))
$t=$t.Substring(0,$t.IndexOf('            int results='))+$path+@"
for(int i=0;i<4;i++){
 var box=Control(stats,301);
 SendMessageW(box,0x14e,0,z);SendMessageW(stats,273,301+65536,box);
 var measures=Control(stats,303);
 SendMessageW(measures,0x185,0,new IntPtr(-1));
 if(i>=2)SendMessageW(measures,0x185,1,new IntPtr(i-2));
 SendMessageW(Control(stats,304),0x14e,i<2?1:0,z);
 SendMessageW(Control(stats,305),0x14e,1,z);
 SendMessageW(Control(stats,359),0xf1,i==1?1:0,z);
 SetText(Control(stats,306),12,0,"0.5");
 SendMessageW(Control(stats,315),0xf5,0,z);
 var hist=Control(stats,302);
 for(int j=0;j<60&&(int)SendMessageW(hist,0x18b,0,z)!=i+1;++j)Thread.Sleep(50);
 Shot(main,dest+"-table"+i);
 if((int)SendMessageW(hist,0x18b,0,z)!=i+1)throw new Exception("Role failed");
 var views=Control(stats,334);
 for(int j=1;j<(int)SendMessageW(views,0x146,0,z);j++){
 SendMessageW(views,0x14e,j,z);SendMessageW(stats,273,334+65536,views);Thread.Sleep(200);
 Shot(main,dest+"-"+i+"-"+j);
 if(j==2){Command(stats,335);pathDialog(dest+"-"+i+"-export.png");}
 }
 Console.WriteLine("role,"+i+",rows,"+SendMessageW(GetDlgItem(stats,317),0x1004,0,z));
}
string project=dest+".bspj";
if(System.IO.File.Exists(project))throw new Exception("No overwrite");
Command(main,40004);pathDialog(project);Command(main,40002);pathDialog(project);
Command(main,40102);Thread.Sleep(800);stats=Find("BasicSStatistics",main);
var archive=Control(stats,302);
if((int)SendMessageW(archive,0x18b,0,z)!=4)throw new Exception("Reopen failed");
SendMessageW(archive,0x186,3,z);SendMessageW(stats,273,302+65536,archive);
var restored=Control(stats,334);
if((int)SendMessageW(restored,0x14e,2,z)!=2)throw new Exception("Missing view");
SendMessageW(stats,273,334+65536,restored);
Thread.Sleep(300);Shot(main,dest+"-restored");Console.WriteLine("reopened,4");
"@+$t.Substring($t.LastIndexOf("'+"+'$s.Substring'))
& ([scriptblock]::Create($t)) $Tag
