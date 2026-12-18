$ErrorActionPreference="Stop"
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$driver=[IO.File]::ReadAllText("$d\SwitchResources.ps1")
Invoke-Expression $driver.Substring(0,$driver.LastIndexOf('Add-Type -TypeDefinition'))
$code=@"
Shot(main,dest+"-baseline");
Rect win;GetWindowRect(main,out win);
int x=(win.right-win.left)*50/100,y=(win.bottom-win.top)*40/100;
for(int i=0;i<=30;i++){
  var p=new IntPtr(x+(y<<16));
  var sw=Stopwatch.StartNew();
  SendMessageW(main,513,5,p);SendMessageW(main,514,4,p);
  Console.WriteLine("brush_ms,"+i+","+sw.Elapsed.TotalMilliseconds);
  Thread.Sleep(100);
}
Shot(main,dest+"-linked");
SendMessageW(main,256,27,z);
Thread.Sleep(300);Shot(main,dest+"-clear");
"@
$start=$s.IndexOf('var elapsed=Stopwatch.StartNew();')
$s=$s.Remove($start,$s.IndexOf('}finally{if(!app.HasExited)')-$start).Insert($start,$code+"}")
Invoke-Expression $driver.Substring($driver.LastIndexOf('Add-Type -TypeDefinition')).Replace('switch-','brush-')
