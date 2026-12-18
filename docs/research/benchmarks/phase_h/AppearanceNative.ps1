$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$s=[IO.File]::ReadAllText("$d\StudySmoke.cs")
$s=$s.Substring(0,$s.IndexOf('            Command(main,40102);'))+@"
var lang=Control(main,302);
Console.WriteLine("dpi,"+GetDpiForWindow(main));
for(int i=0;i<4;i++){
    int zh=i%2;
    SendMessageW(main,273,i<2?40008:40009,z);
    SendMessageW(main,273,i==0||i==3?40010:40011,z);
    if((int)SendMessageW(lang,0x14e,zh,z)!=zh)throw new Exception("Language");
    SendMessageW(main,273,65536+302,lang);
    foreach(int mode in new[]{40101,40100}){
        SendMessageW(main,273,mode,z);
        Thread.Sleep(550);
        if(IsWindowVisible(workspace)!=(mode==40100))throw new Exception("Mode");
        Shot(main,dest+"-"+i+"-"+mode);
    }
}
"@+$s.Substring($s.LastIndexOf('        }finally{'))
$s=$s.Replace('public static void Run','[DllImport("user32.dll")] static extern uint GetDpiForWindow(IntPtr h); public static void Run')
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$dest="$d\appearance-$env:PROBE_RUN"
if(Test-Path "$dest.txt"){throw "Use fresh suffix"}
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,"$HOME\Downloads\Basic_S_Test_100000.csv",$dest,$false)
}finally{[Console]::SetOut($prev);$log.Dispose()}
