// Invoke via Add-Type -Path PcaSmoke.cs in a fresh PowerShell console.
// This driver owns only its new disposable process, never attaches to an open project.
using System;
using System.Diagnostics;
using System.Text;
using System.Runtime.InteropServices;
using System.Threading;

public static class PcaSmoke {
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
        for(int j=0;j<500 && !IsWindowEnabled(h);j++)Thread.Sleep(50);
        if(h==z||!IsWindowEnabled(h))throw new Exception("Unavailable "+id);
        return h;
    }
    [DllImport("dwmapi.dll")] static extern int DwmFlush();
    [DllImport("user32.dll")] static extern int GetGuiResources(IntPtr process,int flag);
    public static void Run(string exe,string csv,string dest,bool life){
        Measure(exe,csv,dest,100000,12);
    }
    public static void Measure(string exe,string csv,string dest,int expected,int cols){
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
            try{Control(import,6);}catch{Shot(import,dest+"-import");throw;}
            Command(import,6);
            var grid=GetDlgItem(workspace,114);
            Console.WriteLine("shape,"+expected+","+cols);
            int count=0;
            for(int i=0;i<250 && count!=expected;i++){
                Thread.Sleep(100);count=(int)SendMessageW(grid,0x1004,0,z);
            }
            Console.WriteLine("rows,"+count);
            if(count!=expected)throw new Exception("Wrong row count");
            Command(main,40102);
            var stats=Find("BasicSStatistics",main);
            Thread.Sleep(300);

            var box=Control(stats,301);
            int method=(int)SendMessageW(box,0x146,0,z)-2;
            SendMessageW(box,0x14e,method,z);SendMessageW(stats,273,301+65536,box);
            SendMessageW(Control(stats,303),0x185,1,new IntPtr(-1));
            SetText(Control(stats,306),12,0,"0");
            var watch=Stopwatch.StartNew();
            SendMessageW(Control(stats,315),0xf5,0,z);
            Console.WriteLine("dispatch_ms,"+watch.Elapsed.TotalMilliseconds);
            int n=0;
            for(int i=0;i<1200&&n!=cols;i++){
                Thread.Sleep(20);n=(int)SendMessageW(GetDlgItem(stats,317),0x1004,0,z);
            }
            Console.WriteLine("rows,"+n+",observed_ms,"+watch.Elapsed.TotalMilliseconds);
            int fence=DwmFlush();
            Console.WriteLine("table_fence,"+watch.Elapsed.TotalMilliseconds+","+fence);
            Shot(main,dest);
            if(n!=cols)throw new Exception("PCA table not ready");
            var views=Control(stats,334);
            if((int)SendMessageW(views,0x146,0,z)!=9)throw new Exception("Expected table, details, six PCA plots and interpretation");
            for(int j=1;j<=6;++j){
                watch.Restart();
                SendMessageW(views,0x14e,j,z);SendMessageW(stats,273,334+65536,views);
                SendMessageW(GetDlgItem(stats,336),15,0,z);
                double draw=watch.Elapsed.TotalMilliseconds;fence=DwmFlush();
                Console.WriteLine("view,"+j+","+draw+","+watch.Elapsed.TotalMilliseconds+","+fence);
                Thread.Sleep(200);Shot(main,dest+"-"+j);
            }
            app.Refresh();
            Console.WriteLine("peakWS,cpu_ms,gdi,handles,"+app.PeakWorkingSet64+","+app.TotalProcessorTime.TotalMilliseconds+","+GetGuiResources(app.Handle,0)+","+app.HandleCount);
            Command(main,40006);Thread.Sleep(800);
            var history=GetDlgItem(stats,302);
            int undo=(int)SendMessageW(history,0x18b,0,z);
            Command(main,40007);Thread.Sleep(800);
            int redo=(int)SendMessageW(history,0x18b,0,z);
            Console.WriteLine("undo,"+undo+",redo,"+redo);
            if(undo!=0||redo!=1)throw new Exception("History mismatch");
        }finally{
            // Disposable test document only. No File Save or recent-project writes.
            if(!app.HasExited)app.Kill();
            app.Dispose();
        }
    }
}
