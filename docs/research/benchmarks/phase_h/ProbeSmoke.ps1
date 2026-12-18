$ErrorActionPreference="Stop"
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$src=[IO.File]::ReadAllText("$d\StudySmoke.cs")
$src=$src.Substring(0,$src.IndexOf('            Command(main,40102);')).Replace('class StudySmoke','class PadSmoke')
$src+=@"
            for(int j=0;j<2;j++){
                Command(workspace,490);var p=Find("BasicSResearchPad",main);
                Col(p,503,"Weight_kg");Col(p,504,"Height_cm");Sel(p,523,j+1);
                var watch=Stopwatch.StartNew();Command(p,508);
                for(int i=0;i<200&&!IsWindowEnabled(GetDlgItem(p,509));i++)Thread.Sleep(20);
                Console.WriteLine("preview_ms,"+watch.ElapsedMilliseconds+","+Read(p,517));
                Console.WriteLine(Read(p,516));Shot(main,dest+j);
                if(!Read(p,517).Contains("100000")) throw new Exception("Preview incomplete");
                watch.Restart();Command(p,509);
                for(int i=0;i<400&&IsWindowVisible(p);i++)Thread.Sleep(10);
                if(IsWindowVisible(p))throw new Exception("Apply "+Read(p,517));
                Console.WriteLine("apply_ms,"+watch.ElapsedMilliseconds);Thread.Sleep(250);
            }
            int dx=0;for(int i=0;i<7;i++)dx+=(int)SendMessageW(grid,0x101d,i,z);
            SendMessageW(grid,0x1014,dx,z);
            Rect gr,hr;GetWindowRect(grid,out gr);GetWindowRect(SendMessageW(grid,0x101f,0,z),out hr);
            int x=hr.left-gr.left+dx+15,py=hr.bottom-gr.top+10;
            var pt=new IntPtr(x+(py<<16));
            PostMessageW(grid,513,1,pt);PostMessageW(grid,514,0,pt);PostMessageW(grid,515,1,pt);PostMessageW(grid,514,0,pt);
            Thread.Sleep(150);
            Console.WriteLine("before_weight,"+Read(workspace,128));
            if(Read(workspace,128)!="84.5")throw new Exception("Wrong source cell");
            SetText(Control(workspace,128),12,0,"81");SendMessageW(workspace,32768+71,1,z);
            var liveWatch=Stopwatch.StartNew();Command(workspace,129);
            Thread.Sleep(20);
            var ping=Stopwatch.StartNew();SendMessageW(workspace,0,0,z);
            Console.WriteLine("live_ping_ms,"+ping.Elapsed.TotalMilliseconds);
            for(int i=0;i<250&&IsWindowEnabled(GetDlgItem(workspace,129));i++)Thread.Sleep(20);
            if(IsWindowEnabled(GetDlgItem(workspace,129)))throw new Exception("Live timeout");
            Console.WriteLine("live_ms,"+liveWatch.ElapsedMilliseconds);
            UpdateWindow(grid);SendMessageW(grid,0,0,z);
            Console.WriteLine("live_grid_flush_ms,"+liveWatch.Elapsed.TotalMilliseconds);
            Command(workspace,490);var pad=Find("BasicSResearchPad",main);
            Col(pad,503,"BMI");Col(pad,504,"Z");
            Command(pad,508);Control(pad,509);
            Console.WriteLine("live_preview,"+Read(pad,516));
            if(!Read(pad,516).Contains("27.82"))throw new Exception("BMI refresh failed");
            Sel(pad,501,1);
            SetText(Control(pad,507),12,0,"x^2-1");
            Command(pad,564);Thread.Sleep(150);
            Console.WriteLine("roots,"+Read(pad,516));
            if(!Read(pad,517).StartsWith("2 "))throw new Exception("Roots");
            Sel(pad,501,2);Command(pad,508);Thread.Sleep(100);
            if(!Read(pad,516).Contains("0.5"))throw new Exception("Normal CDF");
            SetText(Control(pad,511),12,0,"8;2");SetText(Control(pad,507),12,0,"8");
            Command(pad,508);Thread.Sleep(100);
            if(!Read(pad,516).Contains("0.5"))throw new Exception("Shifted Normal");
            Sel(pad,523,4);SetText(Control(pad,511),12,0,"0.23");SetText(Control(pad,507),12,0,"1");
            Command(pad,508);Thread.Sleep(100);
            if(!Read(pad,516).Contains("0.23"))throw new Exception("Bernoulli");
            Console.WriteLine("normal_8_2_cdf8,0.5;bernoulli_pmf1,0.23");
            Sel(pad,501,3);Command(pad,508);Thread.Sleep(120);
            Console.WriteLine("matrix,"+Read(pad,516));
            if(!Read(pad,516).Contains("11"))throw new Exception("Matrix");
            Sel(pad,501,4);Command(pad,508);Thread.Sleep(200);
            Console.WriteLine("half,"+Read(pad,561)+","+Read(pad,562));
            if(!Read(pad,562).Contains("35.355339"))throw new Exception("Half X");
            foreach(var y in new[]{"10","1"}){
                SetText(Control(pad,562),12,0,y);Command(pad,564);Thread.Sleep(100);
                Console.WriteLine("inverse,"+Read(pad,517));
                if(!Read(pad,561).Contains(y=="10"?"3.321928":"6.643856"))throw new Exception("Half Y");
            }
            Command(pad,565);Thread.Sleep(150);Shot(main,dest+"-half");
            var markers=Control(pad,580);
            SendMessageW(pad,273,566,z);
            if((int)SendMessageW(markers,0x18b,0,z)!=4)throw new Exception("Pin");
            SendMessageW(pad,273,581,z);SendMessageW(pad,273,567,z);
            if((int)SendMessageW(markers,0x18b,0,z)!=4)throw new Exception("Lock");
            SendMessageW(pad,273,581,z);SendMessageW(pad,273,567,z);
            if((int)SendMessageW(markers,0x18b,0,z)!=3)throw new Exception("Delete");
            SendMessageW(pad,273,583,z);
            if((int)SendMessageW(markers,0x18b,0,z)!=4)throw new Exception("Undo pin");
            SendMessageW(pad,273,584,z);
            if((int)SendMessageW(markers,0x18b,0,z)!=3)throw new Exception("Redo pin");
            SendMessageW(pad,273,583,z);
            Console.WriteLine("markers,ok");
            SetText(Control(pad,511),12,0,"2");
            SetText(Control(pad,561),12,0,"2");
            Command(pad,508);Thread.Sleep(150);
            if(!Read(pad,562).StartsWith("50"))throw new Exception("Half parameter");
            Sel(pad,501,1);Sel(pad,501,4);
            if(Read(pad,511)!="2"||(int)SendMessageW(markers,0x18b,0,z)!=4)throw new Exception("Mode restore");
            Command(pad,563);Thread.Sleep(100);
            Shot(main,dest+"-updated");
            Sel(pad,501,5);Col(pad,503,"Age");Command(pad,508);
            for(int i=0;i<100&&Read(pad,516)=="";i++)Thread.Sleep(50);
            Console.WriteLine(Read(pad,516));Shot(main,dest+"-inference");
            if(!Read(pad,516).Contains("mean.z.v1"))throw new Exception("Inference "+Read(pad,517));
        }finally{if(!app.HasExited)app.Kill();app.Dispose();}
    }
    [DllImport("user32.dll",EntryPoint="SendMessageW",CharSet=CharSet.Unicode)]
    static extern IntPtr GetText(IntPtr h,int msg,int n,StringBuilder b);
    [DllImport("user32.dll")] static extern bool UpdateWindow(IntPtr h);
    static string Read(IntPtr p,int id){
        var buf=new StringBuilder(2000);GetText(GetDlgItem(p,id),13,2000,buf);return buf.ToString();
    }
    static void Sel(IntPtr p,int id,int index){
        var c=Control(p,id);SendMessageW(c,0x14e,index,z);SendMessageW(p,273,65536+id,c);
    }
    static void Col(IntPtr p,int id,string name){
        int n=(int)SendMessageW(Control(p,id),0x146,0,z);
        for(int k=0;k<n;k++){Sel(p,id,k);if(Read(p,id).EndsWith(name))return;}
        throw new Exception("Missing column "+name+" "+Read(p,id));
    }
}
"@
Add-Type -TypeDefinition $src -ReferencedAssemblies System.Drawing
if(!$env:PROBE_RUN){$env:PROBE_RUN='latest'}
$dest="$d\h34-probe-$env:PROBE_RUN"
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
$log.AutoFlush=$true
try {
    [Console]::SetOut($log)
    [PadSmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,"$HOME\Downloads\Basic_S_Test_100000.csv",$dest,$false)
    $log.WriteLine('completed')
} finally {
    [Console]::SetOut($prev)
    $log.Dispose()
}
