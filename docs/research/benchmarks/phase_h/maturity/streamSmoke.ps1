param([string]$Tag,[string]$CsvPath)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$env:BASICS_IMPORT_PROFILE_PATH="$m/$Tag-profile.csv"
$s=[IO.File]::ReadAllText("$m/PcaSmoke.cs").Replace("Command(dialog,1);","var elapsed=Stopwatch.StartNew();Command(dialog,1);")
$s=$s.Substring(0,$s.IndexOf("Command(main,40102);"))+'SendMessageW(grid,15,0,z);int fence=DwmFlush();elapsed.Stop();
            app.Refresh();
            Console.WriteLine("totalMs,hr,peakWS,cpu_ms,GDI,handles");
            Console.WriteLine(elapsed.Elapsed.TotalMilliseconds+","+fence+","+app.PeakWorkingSet64+","+app.TotalProcessorTime.TotalMilliseconds+","+GetGuiResources(app.Handle,0)+","+app.HandleCount);
            Shot(main,dest);'+$s.Substring($s.LastIndexOf("        }finally{"))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
[PcaSmoke]::Measure((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path $CsvPath).Path,"$m/$Tag",100000,3)
