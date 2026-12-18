param([string]$Tag,[string]$file="hfD1.csv",[int]$rows=6,[int]$cols=1)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$s=[IO.File]::ReadAllText("$m/PcaSmoke.cs")
$helper=[IO.File]::ReadAllText("$m/hFinal.ps1")
$start=$helper.IndexOf("Action<string> pathDialog")
$s=$s.Replace('static void Shot(', '[DllImport("user32.dll",EntryPoint="SendMessageW",CharSet=CharSet.Unicode)]static extern IntPtr Read(IntPtr h,int msg,int a,StringBuilder str); static void Shot(')
$s=$s.Replace("var watch=Stopwatch.StartNew();","SendMessageW(Control(stats,314),0xf1,1,z); var watch=Stopwatch.StartNew();")
$s=$s.Substring(0,$s.IndexOf("if((int)SendMessageW(views")).Replace("int method=(int)SendMessageW(box,0x146,0,z)-2;","int method=0;SendMessageW(Control(stats,305),0x14e,1,z);").Replace('306),12,0,"0"','306),12,0,"0.5"')+$helper.Substring($start,$helper.IndexOf("string project=")-$start)+'
            int modes=(int)SendMessageW(views,0x146,0,z);
            Console.WriteLine("modes,"+modes);
            if(modes!=(cols>1?10:9))throw new Exception("Summary modes unavailable");
            Action<int> change=(j)=>{
                watch.Restart();
                SendMessageW(views,0x14e,j,z);SendMessageW(stats,273,334+65536,views);
                double dispatch=watch.Elapsed.TotalMilliseconds;
                SendMessageW(GetDlgItem(stats,336),15,0,z);
                double draw=watch.Elapsed.TotalMilliseconds;DwmFlush();
                Console.WriteLine("mode,"+j+","+dispatch+","+draw+","+watch.Elapsed.TotalMilliseconds);
            };
            int ecdf=cols>1?7:6;
            foreach(int j in new[]{2,3,4,5,6,ecdf,0}){
                change(j);Thread.Sleep(100);Shot(main,dest+"-"+j);
            }
            for(int k=0;k<30;k++){change(2);change(ecdf);change(0);}
            if(expected==6){
                change(2);
                var graph=GetDlgItem(stats,336);
                Rect gr;GetWindowRect(graph,out gr);
                int width=gr.right-gr.left,height=gr.bottom-gr.top;
                Action<int,int> click=(xx,yy)=>{
                    var point=new IntPtr(xx+(yy<<16));
                    SendMessageW(graph,513,1,point);SendMessageW(graph,514,0,point);DwmFlush();
                };
                click(3*width/4,7*height/10);
                Console.WriteLine("zoom,"+SendMessageW(views,0x147,0,z));
                if((int)SendMessageW(views,0x147,0,z)!=6)throw new Exception("ECDF zoom");
                click(width*3/10,height/2);
                var hint=new StringBuilder(512);Read(GetDlgItem(stats,321),13,512,hint);
                Console.WriteLine("point,"+hint);
                Shot(main,dest+"-query");
                click(width/2,7);
                if((int)SendMessageW(views,0x147,0,z)!=2)throw new Exception("Back");
                foreach(int j in new[]{2,6}){
                    change(j);
                    string png=System.IO.Path.Combine(System.IO.Path.GetTempPath(),System.IO.Path.GetFileName(dest)+"-"+j+".png");
                    if(System.IO.File.Exists(png))throw new Exception("No overwrite");
                    Command(stats,335);pathDialog(png);
                    System.IO.File.Copy(png,dest+"-"+j+"-export.png");
                }
                string project=dest+".bspj";
                if(System.IO.File.Exists(project))throw new Exception("No overwrite");
                Command(main,40004);pathDialog(project);Command(main,40002);pathDialog(project);
                Command(main,40102);Thread.Sleep(800);stats=Find("BasicSStatistics",main);
                var hist=Control(stats,302);
                SendMessageW(hist,0x186,0,z);SendMessageW(stats,273,302+65536,hist);
                views=Control(stats,334);change(2);Thread.Sleep(300);Shot(main,dest+"-reopened");
                if((int)SendMessageW(views,0x146,0,z)!=9)throw new Exception("Reopen");
            }
            app.Refresh();
            Console.WriteLine("peakWS,cpu_ms,gdi,handles,"+app.PeakWorkingSet64+","+app.TotalProcessorTime.TotalMilliseconds+","+GetGuiResources(app.Handle,0)+","+app.HandleCount);
'+$s.Substring($s.LastIndexOf("        }finally{"))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
if(!(Test-Path $file)){$file=Join-Path $m $file}
[PcaSmoke]::Measure((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path $file).Path,"$m\$Tag",$rows,$cols)
