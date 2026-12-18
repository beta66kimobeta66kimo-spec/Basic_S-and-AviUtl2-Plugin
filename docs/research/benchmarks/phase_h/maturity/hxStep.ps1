param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$t=[IO.File]::ReadAllText("$m/hxVersion.ps1")
$t=$t.Replace('if(!tip.Contains(h==0?',@"
 Command(main,40979);var dlg=Find("#32770",z);Thread.Sleep(500);
 if(GetDlgItem(dlg,700)==z)throw new Exception("Missing ECDF probe");
 foreach(int x in new[]{4,5,9}){
 SetText(GetDlgItem(dlg,701),12,0,x.ToString());Command(dlg,703);Thread.Sleep(300);
 var list=GetDlgItem(dlg,705);var txt=new StringBuilder(4096);
 if((int)SendMessageW(list,0x18b,0,z)!=1)throw new Exception("Missing ICIA result");
 Read(list,0x189,0,txt);
 Console.WriteLine("ICIA,"+h+","+x+","+txt);
 string expectedHit=x==4?"4 / 0.6":x==5?"Step 5 / 0.6":h==0?"9 / 1":"Step 9 / 0.8";
 if(txt.ToString()!=expectedHit)throw new Exception("Wrong ICIA version or step");
 }
 Shot(dlg,dest+"-probe-"+h);PostMessageW(dlg,16,0,z);Thread.Sleep(400);
 if(!tip.Contains(h==0?
"@)
& ([scriptblock]::Create($t)) $Tag
