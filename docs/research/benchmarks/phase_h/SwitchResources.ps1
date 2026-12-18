$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$base=[IO.File]::ReadAllText("$d\F1Native.ps1")
Invoke-Expression $base.Substring(0,$base.IndexOf('Add-Type -TypeDefinition'))
$s=$s.Remove($s.IndexOf('Command(workspace,490);'),$s.IndexOf('Command(main,40101);')-$s.IndexOf('Command(workspace,490);'))
$s=$s.Remove($s.IndexOf('Inspect(main,dest+"-scatter"'),$s.IndexOf('Command(main,40104);')-$s.IndexOf('Inspect(main,dest+"-scatter"'))
$s=$s.Replace('static void Inspect(',@"
[DllImport("user32.dll")] static extern uint GetGuiResources(IntPtr process,int type);
static void Inspect(
"@)
$s=$s.Replace('Inspect(main,dest+"-board","45",703,-1);',@"
var elapsed=Stopwatch.StartNew();
Console.WriteLine("iteration,mode,elapsed_ms,command_ms,gdi,user,handles,working_set,private_bytes,cpu_ms");
for(int i=0;i<36;i++){
    foreach(int mode in new[]{40100,40101,40104}){
        var watch=Stopwatch.StartNew();
        SendMessageW(main,273,mode,z);
        double ms=watch.Elapsed.TotalMilliseconds;
        Thread.Sleep(650);
        app.Refresh();
        uint gd=GetGuiResources(app.Handle,0),us=GetGuiResources(app.Handle,1);
        if(gd==0||gd>4500||us>4500||app.PrivateMemorySize64>1600000000||elapsed.Elapsed.TotalMinutes>6)
           throw new Exception("Resource bound");
        if((mode==40100)!=IsWindowVisible(workspace)||(mode==40104)!=IsWindowVisible(cards))throw new Exception("Mode "+mode);
        Console.WriteLine(String.Join(",",i,mode,elapsed.ElapsedMilliseconds,ms,gd,us,app.HandleCount,app.WorkingSet64,app.PrivateMemorySize64,app.TotalProcessorTime.TotalMilliseconds));
        if(i==35)Shot(main,dest+"-"+mode);
    }
}
Thread.Sleep(2000);app.Refresh();double idle=app.TotalProcessorTime.TotalMilliseconds;Thread.Sleep(5000);app.Refresh();
Console.WriteLine("idle_5s_cpu_ms,"+(app.TotalProcessorTime.TotalMilliseconds-idle));
"@)
if($env:SWITCH_SOAK -eq '1'){
    $s=$s.Replace('i<36;','i<150;').Replace('if(i==35)','if(i==149)').Replace('TotalMinutes>6','TotalMinutes>8')
}
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$dest="$d\switch-$env:PROBE_RUN"
$prev=[Console]::Out
if(Test-Path "$dest.txt"){throw "Use a fresh suffix"}
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
$log.AutoFlush=$true
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,"$HOME\Downloads\Basic_S_Test_100000.csv",$dest,$false)
}finally{[Console]::SetOut($prev);$log.Dispose()}
