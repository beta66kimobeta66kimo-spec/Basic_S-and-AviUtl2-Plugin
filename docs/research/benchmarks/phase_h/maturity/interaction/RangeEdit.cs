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
    [DllImport("user32.dll",EntryPoint="SendMessageW",CharSet=CharSet.Unicode)] static extern IntPtr Read(IntPtr h,int msg,int length,StringBuilder b);
    static void CheckStatus(IntPtr h,string expected){
        var b=new StringBuilder(512);Read(h,13,512,b);
        Console.WriteLine("status,"+b);
        if(!b.ToString().Contains(expected))throw new Exception(expected);
    }
    [DllImport("user32.dll")] static extern int GetScrollPos(IntPtr h,int bar);
    static void Drag(IntPtr h,int x,int y,int a,int b,int mod){
        SendMessageW(h,513,1+mod,new IntPtr(x+(y<<16)));
        SendMessageW(h,512,1+mod,new IntPtr(a+(b<<16)));
        SendMessageW(h,514,mod,new IntPtr(a+(b<<16)));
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
            Thread.Sleep(600);
            var status=GetDlgItem(workspace,117);
            int x=(int)SendMessageW(grid,0x101d,0,z)+10;
            int x2=x+(int)SendMessageW(grid,0x101d,1,z);
            int pitch=47;
            Rect rh,rg;GetWindowRect(SendMessageW(grid,0x101f,0,z),out rh);GetWindowRect(grid,out rg);
            int y=rh.bottom-rg.top+6;
            Console.WriteLine("origin,"+x+","+x2+","+y+","+pitch);
            for(int j=0;j<101;j++){
                var t=Stopwatch.StartNew();
                Drag(grid,x,y,x2,y+pitch*2,0);
                Drag(grid,x,y+pitch*4,x2,y+pitch*5,8);
                double dispatch=t.Elapsed.TotalMilliseconds;
                UpdateWindow(grid);int hr=DwmFlush();t.Stop();app.Refresh();
                Console.WriteLine("range,"+j+","+dispatch+","+t.Elapsed.TotalMilliseconds+","+hr+","+app.TotalProcessorTime.TotalMilliseconds+","+app.PeakWorkingSet64+","+GetGuiResources(app.Handle,0)+","+app.HandleCount);
            }
            Thread.Sleep(200);Shot(main,dest+"-multi");CheckStatus(status,"Cells: 10");
            Command(workspace,145);
            var dialog2=Find("#32770",z);Thread.Sleep(400);
            if(SetText(Control(dialog2,20),12,0,"2")==z || SetText(Control(dialog2,21),12,0,"-99")==z)throw new Exception("Input");
            Shot(dialog2,dest+"-replace");Command(dialog2,1);Thread.Sleep(900);
            var question=Find("#32770",z);Shot(question,dest+"-confirm");Command(question,6);
            Thread.Sleep(1300);CheckStatus(status,"Revision 2");Shot(main,dest+"-replaced");
            Drag(grid,x,y,x2,y+pitch*2,0);Drag(grid,x,y+pitch*4,x2,y+pitch*5,8);
            Command(workspace,146);Thread.Sleep(900);Command(Find("#32770",z),6);
            Thread.Sleep(1400);CheckStatus(status,"Revision 3");Shot(main,dest+"-positive");
            Command(main,40006);Thread.Sleep(1000);CheckStatus(status,"Revision 2");
            Command(main,40006);Thread.Sleep(1000);CheckStatus(status,"Revision 1");
            Drag(grid,x,y,x2,y+pitch*2,0);Drag(grid,x,y+pitch*4,x2,y+pitch*5,8);
            Command(workspace,141);
            var no=Find("#32770",z);Thread.Sleep(250);Command(no,7);Thread.Sleep(500);
            Shot(main,dest+"-discarded");
            Command(workspace,141);
            var yes=Find("#32770",z);Thread.Sleep(250);Command(yes,6);Thread.Sleep(1500);
            CheckStatus(status,"Revision 2");Shot(main,dest+"-cleared");
            Command(main,40006);Thread.Sleep(1200);CheckStatus(status,"Revision 1");
            Command(main,40007);Thread.Sleep(1200);CheckStatus(status,"Revision 2");
            Command(main,40006);Thread.Sleep(1200);CheckStatus(status,"Revision 1");
            Drag(grid,x,y,x2,y+pitch*2,0);
            Drag(grid,x,y+pitch*4,x2,y+pitch*5,8);
            Drag(grid,x,y+pitch*4,x2,y+pitch*5,8);Thread.Sleep(100);CheckStatus(status,"Cells: 6");
            Drag(grid,x,y,x,y,0);Drag(grid,x,y,x2,y+pitch*4,4);Thread.Sleep(100);CheckStatus(status,"Cells: 10");
            Command(workspace,142);var confirm=Find("#32770",z);Shot(confirm,dest+"-preview");
            Command(confirm,6);Thread.Sleep(1200);Shot(main,dest+"-edited");CheckStatus(status,"Revision 2");
            Command(main,40006);Thread.Sleep(1000);CheckStatus(status,"Revision 1");
            Command(main,40007);Thread.Sleep(1000);CheckStatus(status,"Revision 2");
            Drag(grid,12,y,12,y+pitch,0);Thread.Sleep(200);CheckStatus(status,"Cells: 24");
            var header=SendMessageW(grid,0x101f,0,z);
            SendMessageW(header,513,1,new IntPtr(x+(10<<16)));SendMessageW(header,514,0,new IntPtr(x+(10<<16)));
            Thread.Sleep(200);CheckStatus(status,"Cells: 100000 |");
            Command(workspace,143);Thread.Sleep(200);CheckStatus(status,"Cells: 1100000");
            SendMessageW(grid,513,1,new IntPtr(x+(y<<16)));
            SendMessageW(grid,512,1,new IntPtr((rg.right-rg.left+70)+((rg.bottom-rg.top+500)<<16)));
            Thread.Sleep(1200);
            SendMessageW(grid,514,0,new IntPtr((rg.right-rg.left+70)+((rg.bottom-rg.top+500)<<16)));
            Rect shifted;GetWindowRect(header,out shifted);
            Console.WriteLine("xScroll,"+(rh.left-shifted.left)+","+GetScrollPos(grid,0));if(shifted.left>=rh.left && GetScrollPos(grid,0)<=0)throw new Exception("No X scroll");
            Thread.Sleep(250);Shot(main,dest+"-scroll");CheckStatus(status,"Cells:");
            int top=(int)SendMessageW(grid,0x1027,0,z);
            if(top<10)throw new Exception("No autoscroll");
            Console.WriteLine("top,"+top);
            Command(workspace,138);Thread.Sleep(200);CheckStatus(status,"Cells: 1200000");
            Command(workspace,139);Thread.Sleep(150);CheckStatus(status,"Selected rows: 0");
            // Paired offsets in one process. Keep the same columns/rows across runs.
            for(int block=0;block<8;block++){
                bool away=(block%4==1||block%4==2);
                int sx=away?1050:0, row=away?1650:0;
                SendMessageW(grid,0x1014,sx-GetScrollPos(grid,0),new IntPtr((row-(int)SendMessageW(grid,0x1027,0,z))*pitch));
                Thread.Sleep(220);
                int actualRow=(int)SendMessageW(grid,0x1027,0,z),actualX=GetScrollPos(grid,0);
                Console.WriteLine("offset,"+block+","+actualRow+","+actualX);
                if(away?(actualRow<1000||actualX<300):(actualRow!=0||actualX!=0))throw new Exception("Offset mismatch");
                for(int j=0;j<=25;j++)for(int k=0;k<2;k++){
                var elapsed=Stopwatch.StartNew();
                SendMessageW(workspace,273,138+k,z);
                int n=(int)SendMessageW(grid,0x1032,0,z);
                if(n!=(k==0?100000:0))throw new Exception("all");
                double dispatch=elapsed.Elapsed.TotalMilliseconds;
                UpdateWindow(grid);int hr=DwmFlush();elapsed.Stop();app.Refresh();
                Console.WriteLine("paired,"+block+","+k+","+j+","+dispatch+","+elapsed.Elapsed.TotalMilliseconds+","+hr+","+app.TotalProcessorTime.TotalMilliseconds+","+app.PeakWorkingSet64+","+GetGuiResources(app.Handle,0)+","+app.HandleCount);
                }
            }
        }finally{
            // Disposable test document only. No File Save or recent-project writes.
            if(!app.HasExited)app.Kill();
            app.Dispose();
        }
    }
}
