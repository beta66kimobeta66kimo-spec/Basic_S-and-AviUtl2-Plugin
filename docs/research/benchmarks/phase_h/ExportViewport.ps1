$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$driver=[IO.File]::ReadAllText("$d\RangeNative.ps1")
Invoke-Expression $driver.Substring(0,$driver.LastIndexOf('Add-Type -TypeDefinition'))
$s=$s.Replace('Shot(main,dest+"-original");','Shot(main,dest+"-original");ExportNative(main,dest+"-main.png",0);')
$s=$s.Replace('Shot(main,dest+"-dashboard");','Shot(main,dest+"-dashboard");ExportNative(main,dest+"-entire.png",4);')
$s=$s.Replace('static void Inspect(',@"
static void ExportNative(IntPtr main,string path,int item){
    if(System.IO.File.Exists(path))throw new Exception("New suffix required");
    Command(main,40980);Thread.Sleep(650);
    var picker=Find("#32770",z);
var chooser=picker;
var combo=GetDlgItem(chooser,1148);
Thread.Sleep(900);
var box=Find("Edit",combo==z?chooser:combo);
var items=new StringBuilder(128);
WinEnum fields=delegate(IntPtr f,IntPtr unused){
GetClassName(f,items,128);
if(items.ToString()=="Edit"&&IsWindowVisible(f)){
var parent=GetParent(f);GetClassName(parent,items,128);
Console.WriteLine("Edit "+GetDlgCtrlID(f)+" parent "+items+" "+GetDlgCtrlID(parent));
if(items.ToString()=="ComboBox")box=f;
}
return true;};
EnumChildWindows(chooser,fields,z);
string tmp=System.IO.Path.Combine(System.IO.Path.GetTempPath(),"BasicS-"+Guid.NewGuid().ToString("N")+".png");
for(int trial=0;trial<2&&IsWindowVisible(chooser);trial++){
    SetText(box,12,0,tmp);Thread.Sleep(350);
    var confirm=GetDlgItem(chooser,1);
    if(!IsWindowEnabled(confirm))throw new Exception("Disabled Save");
    PostMessageW(chooser,273,1,confirm);
    for(int i=0;i<35&&IsWindowVisible(chooser);i++)Thread.Sleep(100);
}
for(int i=0;i<120&&!System.IO.File.Exists(tmp);i++)Thread.Sleep(100);
Thread.Sleep(900);
if(!System.IO.File.Exists(tmp))throw new Exception("Save not completed");
System.IO.File.Copy(tmp,path,false);
System.IO.File.Delete(tmp);    using(var image=System.Drawing.Image.FromFile(path)){
        Console.WriteLine("official png,"+path+","+image.Width+","+image.Height);
    }
}
static void Inspect(
"@)
Invoke-Expression $driver.Substring($driver.LastIndexOf('Add-Type -TypeDefinition'))
