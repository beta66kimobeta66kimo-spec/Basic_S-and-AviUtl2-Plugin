$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$base=[IO.File]::ReadAllText("$d\F1Native.ps1")
Invoke-Expression $base.Substring(0,$base.IndexOf('Add-Type -TypeDefinition'))
$s=$s.Replace('Inspect(main,dest+"-life","5",703,1);',@"
Inspect(main,dest+"-life","5",703,1);
var path=dest+".bspj";
if(System.IO.File.Exists(path))throw new Exception("New run ID required");
foreach(int action in new[]{40004,40002}){
    if(action==40002){Command(main,40001);Thread.Sleep(900);}
    Command(main,action);
    var picker=Find("#32770",z);Thread.Sleep(900);
    var parent=GetDlgItem(picker,1148);
    var box=Find("Edit",parent==z?picker:parent);
    SetText(box,12,0,path);Thread.Sleep(450);Command(picker,1);
    Thread.Sleep(1300);
    if(IsWindowVisible(picker)||!System.IO.File.Exists(path))throw new Exception("File operation "+action);
    Console.WriteLine("file,ok,"+action);
}
Command(main,40102);Thread.Sleep(700);
PostMessageW(main,256,119,z);var restored=Find("#32770",z);Thread.Sleep(500);
var markers=GetDlgItem(restored,713);
if(markers==z||(int)SendMessageW(markers,0x18b,0,z)!=1)throw new Exception("Restored marker list");
Shot(restored,dest+"-opened");Console.WriteLine("reopened,1");
"@)
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
$dest="$d\f1-$env:PROBE_RUN"
$prev=[Console]::Out
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
$log.AutoFlush=$true
try{
 [Console]::SetOut($log)
 [StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,"$d\F1-life.csv",$dest,$true)
}finally{[Console]::SetOut($prev);$log.Dispose()}
