param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$t=[IO.File]::ReadAllText("$m/hcReopen.ps1")
$t=$t.Replace('new[]{"hxFinalTree","hxStepCheck","hxFinalTree"}','new[]{"hxFinalTree"}')
$from=$t.IndexOf('string copy=dest')
$until=$t.LastIndexOf('"@+[Environment]::NewLine+$driver.Substring')
if($from -lt 0 -or $until -le $from){throw 'Check reopen driver'}
$t=$t.Substring(0,$from)+@"
Command(main,40104);Thread.Sleep(900);
var srcBox=Control(main,40500);
int sourceIndex=(int)SetText(srcBox,0x14c,-1,"Hierarchy - analysis.4");
if(sourceIndex<0)throw new Exception("Missing Ward result");
SendMessageW(srcBox,0x14e,sourceIndex,z);SendMessageW(main,273,40500+65536,srcBox);
var pairs=Control(main,40502);
int pair=(int)SetText(pairs,0x1a2,-1,"Cluster \u00d7 Y");
Console.WriteLine("pair,"+pair);
if(pair<0){Shot(main,dest+"-missing");throw new Exception("Missing Cluster Y pair");}
SendMessageW(pairs,0x185,1,new IntPtr(pair));SendMessageW(main,273,40502+65536,pairs);
Thread.Sleep(350);Shot(main,dest+"-pairs");
Command(main,40505);
var ask=Find("#32770",z);Thread.Sleep(400);Command(ask,1);Thread.Sleep(1200);
string copy=dest+"-board.bspj";
if(System.IO.File.Exists(copy))throw new Exception("No overwrite");
for(int cycle=0;cycle<2;cycle++){
 if(cycle==1){
 Command(main,40004);pathDialog(copy);Command(main,40002);pathDialog(copy);
 Command(main,40104);Thread.Sleep(900);}
 var cards=Control(main,40510);
 if((int)SendMessageW(cards,0x18b,0,z)!=1)throw new Exception("Card count");
 SendMessageW(cards,0x185,1,z);SendMessageW(main,273,40510+65536,cards);
 Thread.Sleep(800);Shot(main,dest+"-card"+cycle);
 Command(main,40979);var dialogProbe=Find("#32770",z);Thread.Sleep(500);
 if(GetDlgItem(dialogProbe,700)==z){Shot(dialogProbe,dest+"-error");throw new Exception("No ICIA");}
 SetText(GetDlgItem(dialogProbe,701),12,0,"1");Command(dialogProbe,703);Thread.Sleep(400);
 Shot(dialogProbe,dest+"-probe"+cycle);
 var hits=GetDlgItem(dialogProbe,705);
 int nHits=(int)SendMessageW(hits,0x18b,0,z);
 Console.WriteLine("hits,"+cycle+","+nHits);
 if(nHits!=2||(int)SetText(hits,0x1a2,-1,"1 / 2")<0||(int)SetText(hits,0x1a2,-1,"1 / 6")<0)
    throw new Exception("Expected Y=2,6 from Ward group 1");
 PostMessageW(dialogProbe,16,0,z);Thread.Sleep(550);
}
"@+[Environment]::NewLine+$t.Substring($until)
& ([scriptblock]::Create($t)) $Tag
