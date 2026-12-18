param([string]$Exe,[string]$Destination,[int]$Seconds=30,[switch]$WithData)
$ErrorActionPreference='Stop'
$Destination=[IO.Path]::GetFullPath($Destination)
if(Test-Path $Destination){throw "Fresh destination required"}
$src=[IO.File]::ReadAllText((Resolve-Path docs/research/benchmarks/phase_h/maturity/PcaSmoke.cs))
$src=$src.Substring(0,$src.IndexOf('public static void Run('))+'
[DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr h,IntPtr after,int x,int y,int w,int height,uint flags);
public static void Smoke(string exe,string dir,int seconds){
    SetThreadDpiAwarenessContext(new IntPtr(-4));
    var t=Stopwatch.StartNew();
    app=Process.Start(new ProcessStartInfo(exe){UseShellExecute=false,WorkingDirectory=dir});
    try{
        var main=Find("BasicSStandaloneWindow",z);
        using(var log=new System.IO.StreamWriter(dir+"/resources.csv")){
            log.AutoFlush=true;
            log.WriteLine("elapsed_ms,command,send_dwm_ms,private,working,peak_ws,gdi,user,handles,threads,cpu_ms");
            Action<int> measure=delegate(int id){
                var sw=Stopwatch.StartNew();
                IntPtr workspace=(id==490||id==500)?Find("BasicSPureDataWorkspace",main):z;
                sw.Restart();
                if(id==490||id==500){
                    var panel=GetDlgItem(workspace,491);
                    SendMessageW(id==490?workspace:panel,273,id,z);
                    if(IsWindowVisible(GetDlgItem(workspace,491))!=(id==490))throw new Exception("Math Pad visibility");
                }else if(id!=0)SendMessageW(main,273,id,z);
                DwmFlush();sw.Stop();app.Refresh();
                log.WriteLine(String.Format(System.Globalization.CultureInfo.InvariantCulture,"{0},{1},{2:F3},{3},{4},{5},{6},{7},{8},{9},{10}",t.ElapsedMilliseconds,id,sw.Elapsed.TotalMilliseconds,app.PrivateMemorySize64,app.WorkingSet64,app.PeakWorkingSet64,GetGuiResources(app.Handle,0),GetGuiResources(app.Handle,1),app.HandleCount,app.Threads.Count,app.TotalProcessorTime.TotalMilliseconds));
            };
            measure(0);
            var lang=GetDlgItem(main,302);
            int initial=(int)SendMessageW(lang,0x147,0,z);
            for(int i=0;i<2;i++){
                if(lang!=z){SendMessageW(lang,0x14e,i,z);SendMessageW(main,273,65536+302,lang);}
                measure(40008+i);Thread.Sleep(400);Shot(main,dir+"/theme"+i);
                Command(main,40105);var map=Find("BasicS.MindMapWindow",z);Thread.Sleep(600);
                Shot(map,dir+"/map"+i);PostMessageW(map,16,0,z);Thread.Sleep(500);
            }
            if(initial>=0 && lang!=z){SendMessageW(lang,0x14e,initial,z);SendMessageW(main,273,65536+302,lang);}
            Command(main,40103);var workflow=Find("DataVisualizationWorkflowWindow",z);
            Thread.Sleep(500);Shot(workflow,dir+"/workflow");PostMessageW(workflow,16,0,z);Thread.Sleep(500);
            /* import */
            var start=t.ElapsedMilliseconds;
            int round=0;
            do{
                if(seconds>=600 && ++round%20==0){
                    if(app.PrivateMemorySize64>1500L*1024*1024||GetGuiResources(app.Handle,0)>7000||app.HandleCount>4000||
                       new System.IO.DriveInfo(System.IO.Path.GetPathRoot(dir)).AvailableFreeSpace<3000000000L)
                       throw new Exception("Resource ceiling");
                    if(!SetWindowPos(main,z,0,0,round%40==0?1200:1120,735,22))throw new Exception("Resize");
                    measure(0);Thread.Sleep(3000);measure(0);
                    /* repeat open */
                    if(round%100==0){
                        Command(main,40105);var map=Find("BasicS.MindMapWindow",z);
                        Thread.Sleep(800);PostMessageW(map,16,0,z);Thread.Sleep(600);
                        Command(main,40103);var wf=Find("DataVisualizationWorkflowWindow",z);
                        Thread.Sleep(800);PostMessageW(wf,16,0,z);Thread.Sleep(600);
                    }
                }
                foreach(int id in new int[]{40100,490,500,40102,40101}){
                    measure(id);Thread.Sleep(seconds>=600?380:140);
                }
            }while(t.ElapsedMilliseconds-start<seconds*1000L);
            measure(0);Thread.Sleep(5000);measure(0);
        }
        Console.WriteLine("closing");
        PostMessageW(main,16,0,z);
        if(!app.WaitForExit(7000)||app.ExitCode!=0)throw new Exception("Normal exit failed");
        Console.WriteLine("exit,0");
    }finally{if(!app.HasExited)app.Kill();app.Dispose();}
}}'
if($WithData){
 $src=$src.Replace('/* repeat open */','
                    if(round%100==0){
                        Command(main,40002);pathDialog(project);Thread.Sleep(1300);
                        Command(main,40100);Thread.Sleep(600);
                        ws=Find("BasicSPureDataWorkspace",main);grid=GetDlgItem(ws,114);rows(3);
                    }')
 $src=$src.Replace('/* import */','
            string data=System.IO.Path.Combine(dir,"中文 mixed.tsv");
            System.IO.File.WriteAllText(data,"name\tvalue\r\n甲\t9\r\n乙\t19\r\n丙\t0\r\n",new UTF8Encoding(true));
            Action<string> pathDialog=delegate(string file){
                var box=Find("#32770",z);Thread.Sleep(1200);
                var field=GetDlgItem(box,1148);var edit=Find("Edit",field==z?box:field);
                if(SetText(edit,12,0,file)==z)throw new Exception("path");
                Thread.Sleep(400);Command(box,1);Thread.Sleep(700);
                if(IsWindowVisible(box)&&IsWindowEnabled(box)){Command(box,1);Thread.Sleep(1200);}
                if(IsWindowVisible(box))throw new Exception("File dialog still open");
            };
            Command(main,40100);var ws=Find("BasicSPureDataWorkspace",main);
            Command(ws,101);pathDialog(data);
            var import=Find("BasicSStandaloneImportDialog",z);
            Control(import,6);Command(import,6);Thread.Sleep(1300);
            var grid=GetDlgItem(ws,114);
            Action<int> rows=delegate(int n){
                int count=(int)SendMessageW(grid,0x1004,0,z);
                Console.WriteLine("rows,"+count);
                if(count!=n)throw new Exception("TSV data count");
            };
            Shot(main,dir+"/tsv");rows(3);
            Command(main,40006);Thread.Sleep(800);rows(0);
            Command(main,40007);Thread.Sleep(800);rows(3);
            string project=System.IO.Path.Combine(dir,"測試 save.bspj");
            Command(main,40004);pathDialog(project);Thread.Sleep(1000);
            if(!System.IO.File.Exists(project))throw new Exception("save");
            Command(main,40002);pathDialog(project);Thread.Sleep(1300);
            Command(main,40100);ws=Find("BasicSPureDataWorkspace",main);
            grid=GetDlgItem(ws,114);Thread.Sleep(500);rows(3);
            Shot(main,dir+"/reopened");
 ')
}
Add-Type -TypeDefinition $src -ReferencedAssemblies System.Drawing
[void][IO.Directory]::CreateDirectory($Destination)
[PcaSmoke]::Smoke((Resolve-Path $Exe).Path,$Destination,$Seconds)
