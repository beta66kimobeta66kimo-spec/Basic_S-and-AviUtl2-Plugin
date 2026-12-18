// Invoke via Add-Type -Path StudySmoke.cs in a fresh PowerShell console.
// This driver owns only its new disposable process, never attaches to an open project.
using System;
using System.Diagnostics;
using System.Text;
using System.Runtime.InteropServices;
using System.Threading;

public static class StudySmoke {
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
            Thread.Sleep(350);
            var combo=GetDlgItem(dialog,1148);
            var edit=Find("Edit",combo==z?dialog:combo);
            if(SetText(edit,12,0,csv)==z)throw new Exception("Path");
            Command(dialog,1);
            var import=Find("BasicSStandaloneImportDialog",z);
            Control(import,6);Command(import,6);
            var grid=GetDlgItem(workspace,114);
            int expected=life?3:100000;
            int count=0;
            for(int i=0;i<250 && count!=expected;i++){
                Thread.Sleep(100);count=(int)SendMessageW(grid,0x1004,0,z);
            }
            Console.WriteLine("rows,"+count);
            if(count!=expected)throw new Exception("Wrong row count");
            Command(main,40102);
            var stats=Find("BasicSStatistics",main);
            Thread.Sleep(300);
            if(life){
                var box=Control(stats,301);
                SendMessageW(box,0x14e,1,z);SendMessageW(stats,273,301+65536,box);
                SendMessageW(Control(stats,313),0xf5,0,z);
                SetText(Control(stats,306),12,0,"100");
            }else{
                SendMessageW(Control(stats,303),0x185,1,new IntPtr(2));
                SendMessageW(Control(stats,303),0x185,1,new IntPtr(3));
                SendMessageW(Control(stats,305),0x14e,1,z);
            }
            SendMessageW(Control(stats,315),0xf5,0,z);
            count=0;
            for(int i=0;i<100 && count==0;i++){
                Thread.Sleep(100);count=(int)SendMessageW(GetDlgItem(stats,317),0x1004,0,z);
            }
            Thread.Sleep(300);Shot(main,dest);
            Console.WriteLine("result_rows,"+count);
            if(count!=(life?3:2))throw new Exception("Wrong result count");
            if(life){
                for(int n=1;n<=2;++n){
                    var mode=Control(stats,307);
                    SendMessageW(mode,0x14e,n,z);SendMessageW(stats,273,307+65536,mode);
                    SendMessageW(Control(stats,310),0x14e,n+2,z);
                    SendMessageW(Control(stats,315),0xf5,0,z);
                    Thread.Sleep(500);
                    var records=(int)SendMessageW(Control(stats,302),0x18b,0,z);
                    Console.WriteLine("life_records,"+records);
                    if(records!=n+1)throw new Exception("Life input mode failed");
                }
            }else{
                SendMessageW(Control(stats,304),0x14e,5,z);
                SendMessageW(Control(stats,315),0xf5,0,z);
                Thread.Sleep(1200);
                int grouped=(int)SendMessageW(GetDlgItem(stats,317),0x1004,0,z);
                Console.WriteLine("grouped_rows,"+grouped);
                if(grouped<=2)throw new Exception("Group by");
            }
            if(life){
                SendMessageW(Control(stats,314),0xf5,0,z);
                SendMessageW(Control(stats,315),0xf5,0,z);
                Thread.Sleep(550);
                if(IsWindowEnabled(GetDlgItem(stats,337)))throw new Exception("Fixed refresh enabled");
                if((int)SendMessageW(Control(stats,302),0x18b,0,z)!=4)throw new Exception("Fixed result missing");
                Console.WriteLine("fixed,ok");
                Command(main,40006);Thread.Sleep(500);
                if((int)SendMessageW(Control(stats,302),0x18b,0,z)!=3)throw new Exception("Statistics undo failed");
                Command(main,40007);Thread.Sleep(500);
                if((int)SendMessageW(Control(stats,302),0x18b,0,z)!=4)throw new Exception("Statistics redo failed");
                Console.WriteLine("history,ok");
            }
            Command(main,40101);Thread.Sleep(300);Command(main,40102);Thread.Sleep(300);
            if(!IsWindowVisible(stats))throw new Exception("Mode");
            Console.WriteLine("switch,ok");
        }finally{
            // Disposable test document only. No File Save or recent-project writes.
            if(!app.HasExited)app.Kill();
            app.Dispose();
        }
    }
}
