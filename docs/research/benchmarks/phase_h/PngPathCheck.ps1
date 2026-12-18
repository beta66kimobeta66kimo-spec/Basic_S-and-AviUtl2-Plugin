$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$driver=[IO.File]::ReadAllText("$d\RangeNative.ps1")
Invoke-Expression $driver.Substring(0,$driver.LastIndexOf('Add-Type -TypeDefinition'))
$dest="$d\range30-$env:PROBE_RUN"
$env:BASIC_TEST_MAIN="$dest-main.png"
$env:BASIC_TEST_BOARD="$dest-entire.png"
foreach($f in $env:BASIC_TEST_MAIN,$env:BASIC_TEST_BOARD){if(Test-Path $f){throw "Choose new suffix"}}
$s=$s.Replace('var canvas=Control(dlg,700);',@"
SetText(Control(dlg,723),12,0,board?"40":"-50");
SetText(Control(dlg,726),12,0,board?"180":"95");
SendMessageW(dlg,273,727,z);
var canvas=Control(dlg,700);
"@)
$s=$s.Replace('Shot(main,dest+"-original");','Shot(main,dest+"-original");Command(main,40980);Thread.Sleep(2400);')
$s=$s.Replace('Shot(main,dest+"-dashboard");','Shot(main,dest+"-dashboard");Command(main,40980);Thread.Sleep(3000);')
if($env:CHECK_REOPEN -eq '1'){
 $env:BASIC_TEST_PROJECT=Join-Path $env:TEMP ("BasicS-"+[Guid]::NewGuid().ToString('N')+".bspj")
 $s=$s.Replace('static void Inspect(',@"
static void Reopen(IntPtr main,int mode){
    var path=Environment.GetEnvironmentVariable("BASIC_TEST_PROJECT");
    if(System.IO.File.Exists(path))throw new Exception("Project collision");
    foreach(int action in new[]{40004,40002}){
        if(action==40002){Command(main,40001);Thread.Sleep(1100);}
        Command(main,action);
        var picker=Find("#32770",z);Thread.Sleep(1100);
        var combo=GetDlgItem(picker,1148);
        var edit=Find("Edit",combo==z?picker:combo);
        SetText(edit,12,0,path);Thread.Sleep(550);Command(picker,1);
        Thread.Sleep(1200);
        for(int i=0;i<300&&(IsWindowVisible(picker)||!IsWindowEnabled(main));i++)Thread.Sleep(100);
        SendMessageW(main,0,0,z);
        if(IsWindowVisible(picker)||!System.IO.File.Exists(path))throw new Exception("Project action "+action);
        Console.WriteLine("project,"+mode+","+action+","+new System.IO.FileInfo(path).Length);
    }
    Command(main,mode);Thread.Sleep(2000);
    System.IO.File.Delete(path);
}
static void Inspect(
"@)
 $s=$s.Replace('Shot(main,dest+"-original");','Reopen(main,40101);Shot(main,dest+"-original");')
 $s=$s.Replace('Shot(main,dest+"-dashboard");','Reopen(main,40104);Shot(main,dest+"-dashboard");')
}
Invoke-Expression $driver.Substring($driver.LastIndexOf('Add-Type -TypeDefinition')).Replace('Release/BasicS.exe','Release/PngPathProbe.exe')
foreach($f in $env:BASIC_TEST_MAIN,$env:BASIC_TEST_BOARD){
 $im=[System.Drawing.Image]::FromFile($f)
 try{"$f $($im.Width)x$($im.Height)"}finally{$im.Dispose()}
}
