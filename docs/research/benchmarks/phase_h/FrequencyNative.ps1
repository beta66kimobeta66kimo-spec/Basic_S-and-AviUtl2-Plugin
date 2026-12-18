$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$dest="$d\frequency-$env:PROBE_RUN"
if(Test-Path "$dest.csv"){throw "Use new suffix"}
[IO.File]::WriteAllText("$dest.csv","Code,Label`r`n001,North`r`n1,South`r`n001,North`r`n1,North`r`n001,South`r`n",[Text.UTF8Encoding]::new($false))
$s=[IO.File]::ReadAllText("$d\StudySmoke.cs").Replace('life?3:100000','5')
$a=$s.IndexOf('SendMessageW(Control(stats,303),0x185')
$s=$s.Substring(0,$a)+'SendMessageW(Control(stats,304),0x14e,1,z);'+$s.Substring($s.IndexOf('SendMessageW(Control(stats,305)'))
$s=$s.Substring(0,$s.IndexOf('            if(life){',$s.IndexOf('Wrong result count')))+@"
for(int n=0;n<2;n++){
    Command(main,40006+n);Thread.Sleep(600);
    int c=(int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z);
    Console.WriteLine("history,"+c);
    if(c!=n)throw new Exception("Expected history count "+n);
}
"@+$s.Substring($s.LastIndexOf('        }finally{'))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,"$dest.csv",$dest,$false)
}finally{[Console]::SetOut($prev);$log.Dispose()}
