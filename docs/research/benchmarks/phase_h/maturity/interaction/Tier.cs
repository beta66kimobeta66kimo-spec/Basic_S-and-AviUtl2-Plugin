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
            int target=int.Parse(Environment.GetEnvironmentVariable("BOARD_N"));
            for(int n=0;n<target;n++){
                if(n==12){
                    SendMessageW(main,273,40502+65536,list);
                    SendMessageW(main,273,40504,z);
                }
                SendMessageW(list,0x185,1,new IntPtr(n%12));
            }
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
            Thread.Sleep(1300);
            for(int kind=0;kind<3;kind++){
                for(int i=0;i<13;i++){
                    Console.WriteLine("begin,"+kind+","+i+","+Stopwatch.GetTimestamp()+","+Stopwatch.Frequency);var watch=Stopwatch.StartNew();
                    if(kind==0){
                        var box=GetDlgItem(main,40510);
                        SendMessageW(box,0x185,0,new IntPtr(-1));
                        double un=watch.Elapsed.TotalMilliseconds;SendMessageW(box,0x185,1,new IntPtr(i%Math.Min(target,4)));double sel=watch.Elapsed.TotalMilliseconds;
                        SendMessageW(main,273,40510+65536,box);Console.WriteLine("list,"+i+","+un+","+(sel-un)+","+(watch.Elapsed.TotalMilliseconds-sel));
                    }else if(kind==1)SendMessageW(GetDlgItem(main,40503+(i%2==0?1:0)),0xf5,0,z);
                    else {SendMessageW(main,273,40100,z);double data=watch.Elapsed.TotalMilliseconds;SendMessageW(main,273,40104,z);Console.WriteLine("directions,"+i+","+data+","+(watch.Elapsed.TotalMilliseconds-data));}
                    SendMessageW(main,0,0,z);
                    double dispatched=watch.Elapsed.TotalMilliseconds;
                    UpdateWindow(main);
                    int hr=DwmFlush();
                    watch.Stop();app.Refresh();
                    Console.WriteLine("sample,"+kind+","+i+","+dispatched+","+watch.Elapsed.TotalMilliseconds+","+hr+","+app.TotalProcessorTime.TotalMilliseconds+","+app.PeakWorkingSet64+","+GetGuiResources(app.Handle,0)+","+app.HandleCount);
                }
            }
            Thread.Sleep(1600);Shot(main,dest+"-after");
            var cardsList=GetDlgItem(main,40510);
            SendMessageW(cardsList,0x185,0,new IntPtr(-1));SendMessageW(cardsList,0x185,1,z);
            SendMessageW(main,273,40510+65536,cardsList);
            SendMessageW(main,273,40515,z);Thread.Sleep(300);
            int remainingCount=(int)SendMessageW(cardsList,0x18b,0,z);
            Console.WriteLine("removed,"+remainingCount);
            if(remainingCount!=target-1)throw new Exception("Remove");
            SendMessageW(main,273,40006,z);Thread.Sleep(400);
            if((int)SendMessageW(cardsList,0x18b,0,z)!=target)throw new Exception("Restore");
            Console.WriteLine("restored,"+target);
        }finally{
            // Disposable test document only. No File Save or recent-project writes.
            if(!app.HasExited)app.Kill();
            app.Dispose();
        }
    }
}
