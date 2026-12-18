// Invoke via Add-Type -Path DashboardSmoke.cs in a fresh PowerShell console.
// This driver owns only its new disposable process, never attaches to an open project.
using System;
using System.Diagnostics;
using System.Text;
using System.Runtime.InteropServices;
using System.Threading;

public static class DashboardSmoke {
    delegate bool WinEnum(IntPtr h,IntPtr p);
    [DllImport("user32.dll")] static extern bool EnumWindows(WinEnum cb,IntPtr p);
    [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr h,WinEnum cb,IntPtr p);
    [DllImport("user32.dll")] static extern int GetWindowThreadProcessId(IntPtr h,out int pid);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h,StringBuilder b,int size);
    [DllImport("user32.dll")] static extern IntPtr GetDlgItem(IntPtr h,int id);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] static extern bool IsWindowEnabled(IntPtr h);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr SendMessageW(IntPtr h,int msg,int a,IntPtr b);
    [DllImport("user32.dll",EntryPoint="SendMessageW",CharSet=CharSet.Unicode)] static extern IntPtr SetText(IntPtr h,int msg,int a,string text);
    [DllImport("user32.dll")] static extern bool PostMessageW(IntPtr h,int msg,int a,IntPtr b);
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr h,IntPtr dc,uint flags);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h,out Rect r);
    struct Rect{public int left,top,right,bottom;}
    static void Shot(IntPtr h,string name){
        Rect r; GetWindowRect(h,out r);
        using(var b=new System.Drawing.Bitmap(r.right-r.left,r.bottom-r.top)){
            using(var g=System.Drawing.Graphics.FromImage(b)){
                var dc=g.GetHdc();bool ok=PrintWindow(h,dc,2);g.ReleaseHdc(dc);if(!ok)return;
            }
            b.Save(name+".png",System.Drawing.Imaging.ImageFormat.Png);
        }
    }
[DllImport("user32.dll")] static extern IntPtr SetThreadDpiAwarenessContext(IntPtr value);
    [DllImport("user32.dll")] static extern int GetGuiResources(IntPtr h,int f);
    [DllImport("dwmapi.dll")] static extern int DwmFlush();
    [DllImport("user32.dll")] static extern bool UpdateWindow(IntPtr w);
    [DllImport("user32.dll",EntryPoint="SendMessageW",CharSet=CharSet.Unicode)] static extern IntPtr Read(IntPtr h,int msg,int n,StringBuilder b);
    static Process app;
    static readonly IntPtr z=IntPtr.Zero;
    static IntPtr Find(string cls,IntPtr parent){
        var timer=Stopwatch.StartNew();
        while(timer.ElapsedMilliseconds<12000 && !app.HasExited){
            IntPtr found=z;
            WinEnum search=delegate(IntPtr h,IntPtr ignored){
                int id;GetWindowThreadProcessId(h,out id);
                if(id!=app.Id||!IsWindowVisible(h))return true;
                var s=new StringBuilder(256);GetClassName(h,s,256);
                if(s.ToString()!=cls)return true;
                found=h;return false;
            };
            if(parent==z)EnumWindows(search,z);else EnumChildWindows(parent,search,z);
            if(found!=z){Console.WriteLine("visible,"+cls);return found;}
            Thread.Sleep(50);
        }
        throw new Exception("Missing "+cls);
    }
    static void Command(IntPtr h,int n){PostMessageW(h,273,n,GetDlgItem(h,n));}
    static IntPtr Control(IntPtr parent,int id){
        var h=GetDlgItem(parent,id);
        for(int j=0;j<160 && !IsWindowEnabled(h);j++)Thread.Sleep(50);
        if(h==z||!IsWindowEnabled(h))throw new Exception("Unavailable "+id);
        return h;
    }
    public static void Run(string exe,string csv,string dest,bool life){
        SetThreadDpiAwarenessContext(new IntPtr(-4));app=Process.Start(new ProcessStartInfo(exe){UseShellExecute=false,WorkingDirectory=System.IO.Path.GetDirectoryName(exe)});
        try{
            var main=Find("BasicSStandaloneWindow",z);
            Command(main,40100);
            var workspace=Find("BasicSPureDataWorkspace",main);
            Command(workspace,101);
            var dialog=Find("#32770",z);
            Thread.Sleep(1200);
            var combo=GetDlgItem(dialog,1148);
            var edit=Find("Edit",combo==z?dialog:combo);
            if(SetText(edit,12,0,csv)==z)throw new Exception("Path");
            Command(dialog,1);
            IntPtr import;try{import=Find("BasicSStandaloneImportDialog",z);}catch{Shot(Find("#32770",z),dest+"-error");throw;}
            Control(import,6);Command(import,6);
            var grid=GetDlgItem(workspace,114);
            int expected=life?3:100000;
            int count=0;
            for(int i=0;i<250 && count!=expected;i++){
                Thread.Sleep(100);count=(int)SendMessageW(grid,0x1004,0,z);
            }
            Console.WriteLine("rows,"+count);
            if(count!=expected)throw new Exception("Wrong row count");
            Command(main,40104);Thread.Sleep(500);
            var list=Control(main,40502);
            Console.WriteLine("page,"+SendMessageW(list,0x18b,0,z));
            int target=12;for(int n=0;n<target;n++)SendMessageW(list,0x185,1,new IntPtr(n));
            SendMessageW(main,273,40502+65536,list);
            Command(main,40505);
            var cancel=Find("#32770",z);Command(cancel,2);Thread.Sleep(240);
            if((int)SendMessageW(GetDlgItem(main,40510),0x18b,0,z)!=0)throw new Exception("Cancel changed board");
            Console.WriteLine("cancel_unchanged,1");Command(main,40505);
            var confirmation=Find("#32770",z);
            if(GetDlgItem(confirmation,1)==z||GetDlgItem(confirmation,2)==z)throw new Exception("Unexpected popup");
            var commit=Stopwatch.StartNew();Command(confirmation,1);
            for(int i=0;i<100;i++){
                Thread.Sleep(20);
                if((int)SendMessageW(GetDlgItem(main,40510),0x18b,0,z)==target)break;
            }
            Console.WriteLine("confirmation_to_list_ms,"+commit.Elapsed.TotalMilliseconds);
            Thread.Sleep(target==5?4000:1800);
            Shot(main,dest);
            int cards=(int)SendMessageW(GetDlgItem(main,40510),0x18b,0,z);
            Console.WriteLine("cards,"+cards);if(cards!=target)throw new Exception("Creation failed");

            var cpu=app.TotalProcessorTime;Thread.Sleep(1400);app.Refresh();
            Console.WriteLine("idle_cpu_ms_1400,"+(app.TotalProcessorTime-cpu).TotalMilliseconds);
            Console.WriteLine("peak_ws,"+app.PeakWorkingSet64);
            Console.WriteLine("gdi,"+GetGuiResources(app.Handle,0));
            for(int i=0;i<20;i++){
                var b=GetDlgItem(main,40503+(i%2==0?1:0));
                var timer=Stopwatch.StartNew();SendMessageW(b,0xf5,0,z);
                Console.WriteLine("page_return_ms,"+timer.Elapsed.TotalMilliseconds);
                Thread.Sleep(60);
            }
            var locked=Control(main,40501);
            SendMessageW(locked,0x14e,1,z);SendMessageW(main,273,40501+65536,locked);
            int remaining=(int)SendMessageW(list,0x18b,0,z);
            Console.WriteLine("locked_pairs,"+remaining);if(remaining!=11)throw new Exception("Lock");
            Command(main,40006);Thread.Sleep(600);
            if((int)SendMessageW(GetDlgItem(main,40510),0x18b,0,z)!=0)throw new Exception("Undo");
            Command(main,40007);Thread.Sleep(850);
            if((int)SendMessageW(GetDlgItem(main,40510),0x18b,0,z)!=target)throw new Exception("Redo");
            Console.WriteLine("history,ok");
            Command(main,40516);Thread.Sleep(350);Command(main,40518);Thread.Sleep(350);
            Command(main,40100);Thread.Sleep(400);Command(main,40104);Thread.Sleep(650);
            if((int)SendMessageW(GetDlgItem(main,40510),0x18b,0,z)!=target)throw new Exception("Switch");
            Console.WriteLine("switch,ok");
            Shot(main,dest+"-board");
            Thread.Sleep(1200);
            var trace=Environment.GetEnvironmentVariable("BASICS_BOARD_TRACE");
            using(var fs=new System.IO.FileStream(trace,System.IO.FileMode.Open,System.IO.FileAccess.Read,System.IO.FileShare.ReadWrite)){
            fs.Seek(0,System.IO.SeekOrigin.End);
            using(var read=new System.IO.StreamReader(fs)){
            int revisions=Environment.GetEnvironmentVariable("BASICS_BOARD_REVISIONS")=="30"?30:1;
            int previousTop=-1;
            for(int j=0;j<33+revisions;j++){
                int index=j%3*4;
                if(j>=33){
                    SendMessageW(main,273,40100,z);Thread.Sleep(600);
                    if(j>33){
                        SendMessageW(grid,0x1013,0,z);
                        SendMessageW(grid,0x1013,100*(j-33),z);
                        Thread.Sleep(120);
                    }
                    int top=(int)SendMessageW(grid,0x1027,0,z);
                    Console.WriteLine("editTop,"+top);
                    if(top<=previousTop)throw new Exception("Row not advanced");
                    previousTop=top;
                    var header=SendMessageW(grid,0x101f,0,z);
                    Rect rh,rg;GetWindowRect(header,out rh);GetWindowRect(grid,out rg);
                    int x=(int)SendMessageW(grid,0x101d,0,z)+10,y=rh.bottom-rg.top+6;
                    SendMessageW(grid,513,1,new IntPtr(x+(y<<16)));
                    SendMessageW(grid,514,0,new IntPtr(x+(y<<16)));
                    Thread.Sleep(180);Command(workspace,141);Thread.Sleep(500);Command(Find("#32770",z),6);Thread.Sleep(2400);
                    if(j==33)Shot(main,dest+"-revision");
                    var st=new StringBuilder(512);Read(GetDlgItem(workspace,117),13,512,st);
                    Console.WriteLine("updated,"+st);if(!System.Text.RegularExpressions.Regex.IsMatch(st.ToString(),@"Revision "+(j-31)+@"\b"))throw new Exception("No edit");
                }
                var box=GetDlgItem(main,40510);
                read.ReadToEnd();
                long tick=Stopwatch.GetTimestamp();
                var watch=Stopwatch.StartNew();
                if(j>=33)SendMessageW(main,273,40104,z);
                else{
                SendMessageW(box,0x185,0,new IntPtr(-1));
                SendMessageW(box,0x185,1,new IntPtr(index));
                SendMessageW(main,273,40510+65536,box);
                }
                double dispatch=watch.Elapsed.TotalMilliseconds;
                UpdateWindow(main);
                DwmFlush();Console.WriteLine("initial,"+j+","+watch.Elapsed.TotalMilliseconds);
                string lines="";
                do{
                    lines+=read.ReadToEnd();
                    if(lines.Contains(",ready,")&&lines.LastIndexOf(",paint,")>lines.IndexOf(",ready,"))break;
                    Thread.Sleep(4);
                }while(watch.ElapsedMilliseconds<8000);
                if(!lines.Contains(",ready,")||lines.LastIndexOf(",paint,")<lines.IndexOf(",ready,"))throw new Exception("No completed frame "+j);
                double done=watch.Elapsed.TotalMilliseconds;
                int hr=DwmFlush();watch.Stop();app.Refresh();
                if(j<33 && !lines.Contains(",pagePublish,"))throw new Exception("No page publication");
                if(j>=33 && !lines.Contains(",completed,") && !(lines.Contains(",refreshVisible,") && lines.Split(new string[]{",validatedHit,"},StringSplitOptions.None).Length>=5 && !lines.Contains(",surfaceHit,")))throw new Exception("No new projection");
                Console.WriteLine("cross,"+j+","+index+","+tick+","+dispatch+","+done+","+watch.Elapsed.TotalMilliseconds+","+lines.Contains(",surfaceHit,")+","+hr+","+app.TotalProcessorTime.TotalMilliseconds+","+app.PeakWorkingSet64+","+GetGuiResources(app.Handle,0)+","+app.HandleCount);
            }}}
            Shot(main,dest+"-settled");
            // Burst of alternating offscreen targets. End on another page.
            for(int i=0;i<25;i++){
                var pick=GetDlgItem(main,40510);
                SendMessageW(pick,0x185,0,new IntPtr(-1));
                SendMessageW(pick,0x185,1,new IntPtr(i%2==0?1:5));
                SendMessageW(main,273,40510+65536,pick);
            }
            Thread.Sleep(3500);
            var finalList=GetDlgItem(main,40510);
            var last=(int)SendMessageW(finalList,0x187,1,z);
            if(last!=1 || (int)SendMessageW(finalList,0x187,5,z)!=0)throw new Exception("Last selection not retained");
            Console.WriteLine("lastSelected,1");Shot(main,dest+"-burst");
        }finally{
            // Disposable test document only. No File Save or recent-project writes.
            if(!app.HasExited)app.Kill();
            app.Dispose();
        }
    }
}
