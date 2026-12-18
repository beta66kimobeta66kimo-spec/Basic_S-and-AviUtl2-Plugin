param([string]$Exe,[string]$Destination,[string]$Fixture)
$ErrorActionPreference='Stop'
$dir=[IO.Path]::GetFullPath($Destination)
if(Test-Path $dir){throw 'Use a fresh folder'}
$src=[IO.File]::ReadAllText((Resolve-Path docs/research/benchmarks/phase_h/maturity/PcaSmoke.cs))
$src=$src.Substring(0,$src.IndexOf('public static void Run('))+'
static void PathInput(IntPtr box,string path){
    Thread.Sleep(1000);var field=GetDlgItem(box,1148);
    SetText(Find("Edit",field==z?box:field),12,0,path);Thread.Sleep(400);Command(box,1);
}
static void Check(IntPtr main,string dir,string name,bool expected){
    Shot(main,dir+"/"+name);
    int count=0;
    using(var img=new System.Drawing.Bitmap(dir+"/"+name+".png"))
        for(int x=0;x<img.Width;x+=4)for(int y=0;y<img.Height;y+=4){
            var c=img.GetPixel(x,y);if(c.R>235&&c.B>235&&c.G<20)count++;
        }
    Console.WriteLine(name+",magentaSamples,"+count);
    if(expected!=(count>0))throw new Exception(name);
}
public static void Paths(string exe,string dir,string fixture){
    SetThreadDpiAwarenessContext(new IntPtr(-4));
    string cwd=dir+"/empty";
    System.IO.Directory.CreateDirectory(cwd);
    app=Process.Start(new ProcessStartInfo(exe){UseShellExecute=false,WorkingDirectory=cwd});
    try{
        var main=Find("BasicSStandaloneWindow",z);
        var tags=new System.Collections.Generic.List<string>{"found","missing","invalid"};
        var fixtures=System.IO.Path.GetDirectoryName(System.IO.Path.GetDirectoryName(fixture));
        if(System.IO.File.Exists(fixtures+"/absolute/relative.bspj"))tags.AddRange(new[]{"absolute","multi","corrupt"});
        foreach(var tag in tags){
            var sub=System.IO.Path.Combine(dir,"搬移 副本",tag);
            System.IO.Directory.CreateDirectory(sub);
            string project=System.IO.Path.Combine(sub,"relative.bspj");
            if(tag=="invalid")System.IO.File.WriteAllText(project,"not a valid document");
            else System.IO.File.Copy((tag=="absolute"||tag=="multi")?fixtures+"/"+tag+"/relative.bspj":fixture,project);
            if(tag=="corrupt"){
                System.IO.Directory.CreateDirectory(sub+"/assets");
                System.IO.File.WriteAllText(sub+"/assets/reference.png","unreadable");
            }
            if(tag=="absolute"){
                System.IO.Directory.CreateDirectory(fixtures+"/absolute/assets");
                System.IO.File.Copy(dir+"/搬移 副本/found/assets/reference.png",fixtures+"/absolute/assets/reference.png");
            }
            System.IO.File.SetAttributes(project,System.IO.FileAttributes.ReadOnly);
            if(tag=="found"){
                System.IO.Directory.CreateDirectory(sub+"/assets");
                using(var bmp=new System.Drawing.Bitmap(160,120)){
                    using(var g=System.Drawing.Graphics.FromImage(bmp))g.Clear(System.Drawing.Color.Magenta);
                    bmp.Save(sub+"/assets/reference.png",System.Drawing.Imaging.ImageFormat.Png);
                }
            }
            Command(main,40002);var box=Find("#32770",z);Thread.Sleep(1200);
            var field=GetDlgItem(box,1148);var edit=Find("Edit",field==z?box:field);
            if(SetText(edit,12,0,project)==z)throw new Exception("path");
            Thread.Sleep(450);Command(box,1);Thread.Sleep(1600);
            if(IsWindowVisible(box))throw new Exception("Chooser remained open");
            if(!IsWindowEnabled(main)){
                var error=Find("#32770",z);Shot(error,dir+"/"+tag+"-error");
                var button=GetDlgItem(error,tag!="invalid"?7:1);
                if(tag!="invalid"&&button==z)throw new Exception("Unexpected dialog");
                if(button!=z)PostMessageW(button,245,0,z);else PostMessageW(error,16,0,z);
                for(int n=0;n<40&&!IsWindowEnabled(main);n++)Thread.Sleep(100);
                if(!IsWindowEnabled(main)&&IsWindowVisible(error))PostMessageW(error,16,0,z);
                Thread.Sleep(600);
            }
            Shot(main,dir+"/"+tag);
            if(!IsWindowEnabled(main))throw new Exception("Main disabled");
            int pixels=0;
            using(var img=new System.Drawing.Bitmap(dir+"/"+tag+".png")){
                for(int x=0;x<img.Width;x+=4)for(int y=0;y<img.Height;y+=4){
                    var c=img.GetPixel(x,y);if(c.R>235&&c.B>235&&c.G<20)pixels++;
                }
            }
            Console.WriteLine(tag+",magentaSamples,"+pixels);
            if((tag=="corrupt"||tag=="multi")&&!System.IO.File.Exists(dir+"/"+tag+"-error.png"))throw new Exception("Missed diagnostic");
            if((tag=="invalid"||tag=="found"||tag=="absolute")!=(pixels>0))throw new Exception("Unexpected resource content");
            if(tag=="missing"){
                if(!System.IO.File.Exists(dir+"/missing-error.png"))throw new Exception("No warning");
                foreach(bool cancel in new[]{true,false}){
                    Command(main,40978);var prompt=Find("#32770",z);
                    PostMessageW(GetDlgItem(prompt,6),245,0,z);Thread.Sleep(1200);
                    var chooser=Find("#32770",z);
                    if(cancel)Command(chooser,2);
                    else PathInput(chooser,System.IO.Path.GetFullPath(dir+"/搬移 副本/found/assets/reference.png"));
                    Thread.Sleep(900);
                    if(!IsWindowEnabled(main))throw new Exception("Relink modal");
                    Check(main,dir,cancel?"cancel":"linked",!cancel);
                }
                Command(main,40006);Thread.Sleep(650);Check(main,dir,"undo",false);
                Command(main,40007);Thread.Sleep(650);Check(main,dir,"redo",true);
                var saved=System.IO.Path.Combine(sub,"修復.bspj");
                Command(main,40004);PathInput(Find("#32770",z),saved);Thread.Sleep(1200);
                if(!System.IO.File.Exists(saved))throw new Exception("Save As failed");
                Command(main,40002);PathInput(Find("#32770",z),saved);Thread.Sleep(1400);
                Check(main,dir,"reopen",true);
                continue;
            }
            if(tag=="invalid"&&!System.IO.File.Exists(dir+"/invalid-error.png"))throw new Exception("No diagnostic");
        }
        PostMessageW(main,16,0,z);
        if(!app.WaitForExit(7000)||app.ExitCode!=0)throw new Exception("Normal exit failed");
        Console.WriteLine("exit,0");
    }finally{if(!app.HasExited)app.Kill();app.Dispose();}
}}'
Add-Type -TypeDefinition $src -ReferencedAssemblies System.Drawing
[PcaSmoke]::Paths((Resolve-Path $Exe).Path,$dir,(Resolve-Path $Fixture).Path)
