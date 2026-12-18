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
    [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr h,IntPtr after,int x,int y,int w,int height,int flags);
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
            int toggle=309;
            if(GetDlgItem(main,toggle)==z)throw new Exception("no timeline");
            Action<IntPtr,int,string> measure=(window,cmd,name)=>{
                var sw=Stopwatch.StartNew();
                SendMessageW(window,273,cmd,GetDlgItem(window,cmd));SendMessageW(main,0,0,z);
                double a=sw.Elapsed.TotalMilliseconds;UpdateWindow(main);int hr=DwmFlush();sw.Stop();app.Refresh();
                Console.WriteLine("extra,"+name+","+a+","+sw.Elapsed.TotalMilliseconds+","+hr+","+app.TotalProcessorTime.TotalMilliseconds+","+app.WorkingSet64+","+GetGuiResources(app.Handle,0)+","+app.HandleCount);
            };
            measure(main,toggle,"expand");Thread.Sleep(600);Shot(main,dest+"-timeline");
            measure(main,toggle+1,"play");Thread.Sleep(450);measure(main,toggle+2,"pause");Thread.Sleep(350);Shot(main,dest+"-pause");
            measure(main,toggle+3,"stop");Thread.Sleep(300);measure(main,toggle,"collapse");Thread.Sleep(500);
            Rect orig;GetWindowRect(main,out orig);
            for(int i=0;i<20;i++){
                int size=(i%2)*100;var t=Stopwatch.StartNew();
                if(!SetWindowPos(main,z,0,0,orig.right-orig.left-size,orig.bottom-orig.top-size,22))throw new Exception("resize");
                UpdateWindow(main);DwmFlush();Rect r;GetWindowRect(main,out r);
                Console.WriteLine("resize,"+(r.right-r.left)+","+t.Elapsed.TotalMilliseconds);Thread.Sleep(150);
            }
            IntPtr cached=z;
            for(int i=0;i<41;i++){
                measure(main,40101,"board-vis");Thread.Sleep(120);
                measure(main,40100,"vis-data");Thread.Sleep(120);
                measure(workspace,490,"data-pad");Thread.Sleep(120);
                var pad=GetDlgItem(workspace,491);if(!IsWindowVisible(pad))throw new Exception("not visible");
                var expr=GetDlgItem(pad,507);
                if(i==0){
                    cached=pad;SetText(expr,12,0,"x + 17");SendMessageW(expr,177,2,new IntPtr(4));
                }else if(cached!=pad || (int)SendMessageW(expr,14,0,z)!=6 || (int)SendMessageW(expr,176,0,z)!=(2+4*65536))
                    throw new Exception("Lost pane, formula or caret");
                if(i==1)Shot(main,dest+"-math");
                measure(pad,500,"pad-data");Thread.Sleep(120);
                if(IsWindowVisible(GetDlgItem(workspace,491)))throw new Exception("still visible");
                measure(main,40104,"data-board");Thread.Sleep(150);
                if((int)SendMessageW(GetDlgItem(main,40510),0x18b,0,z)!=target)throw new Exception("lost cards");
            }
            Console.WriteLine("reuse,40");
            Shot(main,dest+"-return");
            Thread.Sleep(1700);SendMessageW(main,561,0,z);
            for(int j=0;j<30;j++){
                var w=Stopwatch.StartNew();
                SetWindowPos(main,z,0,0,orig.right-orig.left+3*j,orig.bottom-orig.top+2*j,22);
                UpdateWindow(main);DwmFlush();Console.WriteLine("sizing,"+j+","+w.Elapsed.TotalMilliseconds);
            }
            var finish=Stopwatch.StartNew();SendMessageW(main,562,0,z);UpdateWindow(main);DwmFlush();
            Console.WriteLine("finalSize,"+finish.Elapsed.TotalMilliseconds);Shot(main,dest+"-final");
        }finally{
            // Disposable test document only. No File Save or recent-project writes.
            if(!app.HasExited)app.Kill();
            app.Dispose();
        }
    }
}
