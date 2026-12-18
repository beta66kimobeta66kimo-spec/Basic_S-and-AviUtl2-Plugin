param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$t=[IO.File]::ReadAllText("$m/hxTree.ps1")
$anchor='Console.WriteLine("reopened,4");'
$t=$t.Replace($anchor,$anchor+@"
Command(stats,319);
var mapping=Find("BasicSStandaloneDatasetChartDialog",z);
Thread.Sleep(400);Shot(mapping,dest+"-map");
Command(mapping,28);Thread.Sleep(1200);
if(IsWindowVisible(mapping))throw new Exception("Mapping rejected");
Command(main,40101);Thread.Sleep(850);Shot(main,dest+"-viz");
Command(main,303);var popup=Find("#32768",z);Thread.Sleep(150);Shot(popup,dest+"-menu");
PostMessageW(main,256,40,z);Thread.Sleep(100);PostMessageW(main,256,13,z);
string png=System.IO.Path.Combine(System.IO.Path.GetTempPath(),System.IO.Path.GetFileName(dest)+"-viz-export.png");
if(System.IO.File.Exists(png))throw new Exception("No overwrite");
pathDialog(png);
for(int j=0;j<60&&!System.IO.File.Exists(png);++j)Thread.Sleep(100);
System.IO.File.Copy(png,dest+"-viz-export.png");
using(var bmp=new System.Drawing.Bitmap(png))Console.WriteLine("viz,png,"+bmp.Width+","+bmp.Height);
"@)
& ([scriptblock]::Create($t)) $Tag
