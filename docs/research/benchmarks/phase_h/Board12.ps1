$ErrorActionPreference="Stop"
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$src=[IO.File]::ReadAllText("$d\DashboardSmoke.cs")
$src=$src.Substring(0,$src.IndexOf('foreach(int requested'))+'int target=12;'+$src.Substring($src.IndexOf('for(int n=0;n<target'))
$src=$src.Replace('Console.WriteLine("switch,ok");',@"
Console.WriteLine("switch,ok");
var cardsList=GetDlgItem(main,40510);
SendMessageW(cardsList,0x185,0,new IntPtr(-1));
SendMessageW(cardsList,0x185,1,new IntPtr(0));
SendMessageW(main,273,40510+65536,cardsList);Thread.Sleep(1700);
Shot(main,dest+"-first");
Rect loc;GetWindowRect(main,out loc);
int xx=(loc.right-loc.left)*28/100-8, yy=(loc.bottom-loc.top)*39/100-39;
SendMessageW(main,513,1,new IntPtr(xx+(yy<<16)));
SendMessageW(main,512,1,new IntPtr(xx+29+((yy+15)<<16)));
SendMessageW(main,514,0,new IntPtr(xx+29+((yy+15)<<16)));
Thread.Sleep(1000);Shot(main,dest+"-drag");
"@)
Add-Type -TypeDefinition $src -ReferencedAssemblies System.Drawing
[DashboardSmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,"$HOME\Downloads\Basic_S_Test_100000.csv","$d\board-final",$false)
