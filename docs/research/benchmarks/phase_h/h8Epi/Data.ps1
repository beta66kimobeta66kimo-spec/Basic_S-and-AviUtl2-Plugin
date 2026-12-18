$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$s=[IO.File]::ReadAllText("$d\StudySmoke.cs")
$rows=[int]$env:BASIC_ROWS
if($rows -notin 1000,10000,100000){throw 'Unsupported scale'}
$s=$s.Replace('life?3:100000','life?3:'+$rows)
$s=$s.Replace('static Process app;','[DllImport("dwmapi.dll")] static extern int DwmFlush();
    [DllImport("user32.dll")] static extern bool UpdateWindow(IntPtr window);
    [DllImport("user32.dll")] static extern uint GetGuiResources(IntPtr h,int which);
    static Process app;')
$dest="$d\h8Epi\data-$env:PROBE_RUN"
if(Test-Path "$dest.txt"){throw 'Use fresh suffix'}
$s=$s.Substring(0,$s.IndexOf('            Command(main,40102);'))+@"
            Command(workspace,102);
            var editor=Find("BasicSDatasetTableEditor",z);
            Thread.Sleep(500);
            Command(editor,15);Thread.Sleep(350);
            if((int)SendMessageW(GetDlgItem(editor,10),0x1004,0,z)!=$($rows+1))throw new Exception("Add failed");
            Shot(editor,dest+"-draft");
            foreach(int action in new[]{19,40006,40007}){
                var t=Stopwatch.StartNew();
                Command(action==19?editor:main,action);
                int want=action==40006?$($rows):$($rows+1);
                int got=0;
                double worst=0;
                while(t.Elapsed.TotalSeconds<30){
                    var pulse=Stopwatch.StartNew();
                    got=(int)SendMessageW(grid,0x1004,0,z);
                    worst=Math.Max(worst,pulse.Elapsed.TotalMilliseconds);
                    if(got==want&&IsWindowEnabled(main)&&!IsWindowEnabled(GetDlgItem(workspace,129)))break;
                    Thread.Sleep(10);
                }
                double ready=t.Elapsed.TotalMilliseconds;
                UpdateWindow(grid);
                int hr=DwmFlush();
                t.Stop();app.Refresh();
                Console.WriteLine("ready,fence,hr,cpu,handles,gdi,"+ready+","+t.Elapsed.TotalMilliseconds+","+hr+","+app.TotalProcessorTime.TotalMilliseconds+","+app.HandleCount+","+GetGuiResources(app.Handle,0));
                Thread.Sleep(250);
                Console.WriteLine("command,"+action+","+got+","+t.Elapsed.TotalMilliseconds+","+worst+","+app.PeakWorkingSet64);
                Shot(main,dest+"-"+action);
                if(got!=want||IsWindowEnabled(GetDlgItem(workspace,129)))throw new Exception("Wrong history state");
            }
"@+$s.Substring($s.LastIndexOf('        }finally{'))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$csv=(Join-Path (Resolve-Path build_pr120) "batch-$env:PROBE_RUN.csv")
if(Test-Path $csv){throw 'Existing fixture'}
$line="1,2,3,4,5,6,7,8,9,10,11,12`r`n"
[IO.File]::WriteAllText($csv,"A,B,C,D,E,F,G,H,I,J,K,L`r`n"+($line*$rows))
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,$csv,$dest,$false)
}finally{[Console]::SetOut($prev);$log.Dispose()}
