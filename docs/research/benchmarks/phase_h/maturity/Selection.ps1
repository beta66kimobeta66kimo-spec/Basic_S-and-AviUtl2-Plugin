$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$s=[IO.File]::ReadAllText("$m/Board.cs")
$s=$s.Substring(0,$s.IndexOf('            Command(main,40104);'))+@"
            Thread.Sleep(600);
            for(int i=0;i<31;i++)for(int k=0;k<3;k++){
                var watch=Stopwatch.StartNew();
                if(k<2)SendMessageW(workspace,273,138+k,z);
                else SendMessageW(grid,0x1014,0,new IntPtr(i%2==0?400:-400));
                int countSelected=(int)SendMessageW(grid,0x1032,0,z);
                if(countSelected!=(k==0?expected:0))throw new Exception("Selection");
                double elapsed=watch.Elapsed.TotalMilliseconds;
                UpdateWindow(grid);
                int hr=DwmFlush();
                watch.Stop();app.Refresh();
                Console.WriteLine("sample,"+k+","+i+","+elapsed+","+watch.Elapsed.TotalMilliseconds+","+hr+","+app.TotalProcessorTime.TotalMilliseconds+","+app.PeakWorkingSet64+","+GetGuiResources(app.Handle,0)+","+app.HandleCount+","+countSelected+","+(int)SendMessageW(grid,0x1027,0,z));
                if(i==30&&k==0)Shot(main,dest);
            }
"@+$s.Substring($s.LastIndexOf('        }finally{'))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
[DashboardSmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path "$m/board.csv").Path,"$m/selection-$env:PROBE_RUN",$false)
