param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$t=[IO.File]::ReadAllText("$m/hxVersion.ps1")
$t=$t.Replace('Command(main,40100);Thread.Sleep(700);',@'
var previousCount=(int)SendMessageW(Control(stats,302),0x18b,0,z);
SendMessageW(Control(stats,315),0xf5,0,z);
SendMessageW(GetDlgItem(stats,316),0xf5,0,z);
Thread.Sleep(700);
var status0=new StringBuilder(512);Read(GetDlgItem(stats,321),13,512,status0);
Console.WriteLine("stop,"+status0+","+previousCount);
if((int)SendMessageW(Control(stats,302),0x18b,0,z)!=previousCount||!status0.ToString().Contains("Cancelled"))throw new Exception("Not cancelled");
Shot(main,dest+"-cancelled");
Command(main,40100);Thread.Sleep(700);
'@)
$t=$t.Replace('$t=$t.Substring(0,','$t=$t.Replace("314),0xf1,1,z","314),0xf1,0,z");$t=$t.Substring(0,')
$t=$t.Replace('SendMessageW(Control(stats,314),0xf1,1,z);','SendMessageW(Control(stats,314),0xf1,0,z);')
$t=$t.Replace('Shot(main,id);',@'
if(j==0){
 var title=new StringBuilder(512);Read(GetDlgItem(stats,325),13,512,title);
 Console.WriteLine("title,"+cycle+","+h+","+title);
 if(h==0&&!title.ToString().Contains("Historical"))throw new Exception("Missing stale indication");
}
Shot(main,id);
'@)
$t=$t.Replace('if(cycle==1&&j==2)','if(cycle==1&&j==2&&h==1)')
$t=$t.Replace('app.Refresh();', 'app.Refresh();')
$t=$t.Replace('if(cycle==1&&j==6)','if(cycle==1&&j==6&&h==1)')
& ([scriptblock]::Create($t)) $Tag
