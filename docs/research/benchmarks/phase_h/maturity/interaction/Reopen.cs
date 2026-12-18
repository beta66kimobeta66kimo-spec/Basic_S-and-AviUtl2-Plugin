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
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr h,int cmd);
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
            ShowWindow(main,9);Thread.Sleep(350);
            Command(main,40002);var dialog=Find("#32770",z);Thread.Sleep(550);
            var field=GetDlgItem(dialog,1148);
            var path=Find("Edit",field==z?dialog:field);
            if(SetText(path,12,0,System.IO.Path.Combine(System.IO.Path.GetDirectoryName(dest),"design-B08-with-board.bspj"))==z)throw new Exception("path");
            Command(dialog,1);Thread.Sleep(1400);
            if(IsWindowVisible(dialog))throw new Exception("open");
            ShowWindow(main,9);Command(main,40104);Thread.Sleep(1500);
            if((int)SendMessageW(GetDlgItem(main,40510),0x18b,0,z)!=1)throw new Exception("missing card");
            ShowWindow(main,9);Thread.Sleep(500);UpdateWindow(main);DwmFlush();
            Shot(main,dest+"-opened");Console.WriteLine("cards,1");
        }finally{
            // Disposable test document only. No File Save or recent-project writes.
            if(!app.HasExited)app.Kill();
            app.Dispose();
        }
    }
}
