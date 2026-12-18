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
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr w,int cmd);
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
            Command(main,40008);Thread.Sleep(350);
            Command(main,40105);var w=Find("BasicS.MindMapWindow",z);
            ShowWindow(w,9);SetWindowPos(w,z,12,12,1470,930,20);Thread.Sleep(450);
            Action<int> act=(id)=>{SendMessageW(w,273,id,z);Thread.Sleep(180);};
            act(1);act(2);act(8);act(8);act(2);act(8);act(6);if(life){act(32);Thread.Sleep(420);}act(7);
            Thread.Sleep(520);Shot(w,dest+"-dark");
            if(life){
                act(85);Thread.Sleep(350);Shot(w,dest+"-right");
                act(86);Thread.Sleep(350);Shot(w,dest+"-compact");
                act(86);act(85);
                PostMessageW(w,256,112,z);var keys=Find("#32770",z);Thread.Sleep(350);Shot(keys,dest+"-keys");
                Command(keys,2);Thread.Sleep(300);
            }
            Command(main,40009);Thread.Sleep(450);Shot(w,dest+"-light");
            if(life){
                var lang=GetDlgItem(main,302);
                if(lang!=z) {
                    var old=SendMessageW(lang,0x147,0,z).ToInt32();
                    SendMessageW(lang,0x14e,1,z);SendMessageW(main,273,302+(1<<16),lang);
                    Thread.Sleep(400);Shot(w,dest+"-zh");
                    PostMessageW(w,256,112,z);var zh=Find("#32770",z);Thread.Sleep(350);Shot(zh,dest+"-zh-keys");
                    PostMessageW(zh,256,27,z);Thread.Sleep(240);
                    if(IsWindowVisible(zh)){Command(zh,2);throw new Exception("Esc did not close");}
                    SendMessageW(lang,0x14e,old,z);SendMessageW(main,273,302+(1<<16),lang);
                }
                act(32);Thread.Sleep(320);
                SetWindowPos(w,z,12,12,1130,730,20);Thread.Sleep(300);act(7);Thread.Sleep(300);Shot(w,dest+"-small");
                Console.WriteLine("op,i,sendMs,fenceMs,ws,gdi,handles,cpuMs");
                Action<string,int,int> test=(op,i,id)=>{
                    var t=Stopwatch.StartNew();
                    SendMessageW(w,273,id,z);double m=t.Elapsed.TotalMilliseconds;
                    UpdateWindow(w);DwmFlush();double f=t.Elapsed.TotalMilliseconds;
                    app.Refresh();
                    Console.WriteLine(op+","+i+","+m+","+f+","+app.WorkingSet64+","+GetGuiResources(app.Handle,0)+","+app.HandleCount+","+app.TotalProcessorTime.TotalMilliseconds);
                };
                for(int i=0;i<31;i++){
                    test("panMode",i,65);test("select",i,80);
                    test("dock",i,85);test("fold",i,86);
                }
            }
            Command(main,40008);Thread.Sleep(200);
            Console.WriteLine("complete");
        }finally{
            // Disposable test document only. No File Save or recent-project writes.
            if(!app.HasExited)app.Kill();
            app.Dispose();
        }
    }
}
