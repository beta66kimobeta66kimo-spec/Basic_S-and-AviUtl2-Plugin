$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$s=[IO.File]::ReadAllText("$d\StudySmoke.cs")
$a=$s.IndexOf('            if(life){',$s.IndexOf('var stats=Find'))
$b=$s.IndexOf('            SendMessageW(Control(stats,315)', $a)
$s=$s.Substring(0,$a)+@"
for(int method=5;method<=7;method++){
    var box=Control(stats,301);
    if((int)SendMessageW(box,0x14e,method,z)!=method)throw new Exception("Missing method");
    SendMessageW(stats,273,301+65536,box);
    var measures=Control(stats,303);
    SendMessageW(measures,0x185,0,new IntPtr(-1));
    foreach(int j in new[]{2,3,4})SendMessageW(measures,0x185,1,new IntPtr(j));
    SendMessageW(Control(stats,305),0x14e,1,z);
    SendMessageW(Control(stats,315),0xf5,0,z);
    for(int j=0;j<200 && (int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z)!=method-4;j++)Thread.Sleep(100);
    Thread.Sleep(350);
    Shot(main,dest+"-"+method);
    var views=Control(stats,334);
    if((int)SendMessageW(views,0x14e,2,z)!=2)throw new Exception("Missing heatmap");
    SendMessageW(stats,273,334+65536,views);Thread.Sleep(300);
    Shot(main,dest+"-heat-"+method);
    SendMessageW(views,0x14e,0,z);
    SendMessageW(stats,273,334+65536,views);
    int n=(int)SendMessageW(GetDlgItem(stats,317),0x1004,0,z);
    Console.WriteLine("method,"+method+",pairs,"+n);
    if(n!=3 || (int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z)!=method-4)throw new Exception("Missing analysis");
}
for(int i=0;i<2;i++){
    Command(main,40006+i);Thread.Sleep(650);
    int n=(int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z);
    Console.WriteLine("history,"+n);
    if(n!=2+i)throw new Exception("History");
}
"@+$s.Substring($s.LastIndexOf('        }finally{'))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$dest="$d\association-$env:PROBE_RUN"
if(Test-Path "$dest.txt"){throw 'Use fresh suffix'}
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,"$HOME\Downloads\Basic_S_Test_100000.csv",$dest,$false)
}finally{[Console]::SetOut($prev);$log.Dispose()}
