// Invoke via Add-Type -Path ReleaseSmoke.cs in a fresh PowerShell console.
// This driver owns only its new disposable process, never attaches to an open project.
using System;
using System.Diagnostics;
using System.Text;
using System.Runtime.InteropServices;
using System.Threading;

public static class ReleaseSmoke {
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
    public static void Run(string exe,string csv){
        app=Process.Start(new ProcessStartInfo(exe){UseShellExecute=false,WorkingDirectory=System.IO.Path.GetDirectoryName(exe)});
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
            int count=0;
            for(int i=0;i<140 && count!=100000;i++){
                Thread.Sleep(100);count=(int)SendMessageW(grid,0x1004,0,z);
            }
            Console.WriteLine("rows,"+count);
            if(count!=100000)throw new Exception("Grid count");
            Command(main,40101);Thread.Sleep(350);
            Command(main,221);
            var manager=Find("BasicSStandaloneDatasetManager",z);
            var list=Control(manager,10);
            SendMessageW(list,0x186,0,z);
            SendMessageW(manager,273,65536+10,list);
            Command(manager,14);Command(manager,21);
            var mapping=Find("BasicSStandaloneDatasetChartDialog",z);
            foreach(int id in new int[]{10,11}){
                var box=Control(mapping,id);
                SendMessageW(box,0x14e,id==10?0:3,z);
                SendMessageW(mapping,273,id+65536,box);
            }
            Control(mapping,28);Command(mapping,28);
            Thread.Sleep(1600);
            if(IsWindowVisible(mapping)||!IsWindowEnabled(main))throw new Exception("Mapping did not close");
            for(int i=0;i<10;i++){
                var button=Control(main,100+i%2);
                var watch=Stopwatch.StartNew();
                SendMessageW(button,0xf5,0,z);
                Console.WriteLine("button_return_ms,"+watch.Elapsed.TotalMilliseconds.ToString("F3",System.Globalization.CultureInfo.InvariantCulture));
                Thread.Sleep(160);
            }
            Console.WriteLine("complete,1");
        }finally{
            // Disposable test document only. No File Save or recent-project writes.
            if(!app.HasExited)app.Kill();
            app.Dispose();
        }
    }
}
