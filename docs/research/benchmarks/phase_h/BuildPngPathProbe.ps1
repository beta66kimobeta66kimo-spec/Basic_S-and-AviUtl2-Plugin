# Run after the current Release BasicSStandalone incremental build.
$ErrorActionPreference='Stop'
$root=(Resolve-Path build_pr120).Path
$source=(Resolve-Path docs/research/benchmarks/phase_h/PngPathProbe.cpp).Path
[xml]$proj=[IO.File]::ReadAllText("$root/BasicSStandalone.vcxproj").Replace('BasicSStandalone.dir','PngPathProbe.dir').Replace('>BasicS</TargetName>','>PngPathProbe</TargetName>').Replace('/BasicS.pdb','/PngPathProbe.pdb').Replace('/BasicS.lib','/PngPathProbe.lib')
foreach($n in $proj.SelectNodes("//*[local-name()='ClCompile' and @Include]")){
 if($n.Include -like '*\BasicSMain.cpp'){$n.SetAttribute('Include',$source)}
 else{[void]$n.ParentNode.RemoveChild($n)}
}
foreach($n in $proj.SelectNodes("//*[local-name()='CustomBuild' or local-name()='ProjectReference']")){[void]$n.ParentNode.RemoveChild($n)}
$objects=Get-ChildItem "$root/BasicSStandalone.dir/Release/*.obj" | Where-Object Name -ne 'BasicSMain.obj'
foreach($link in $proj.SelectNodes("//*[local-name()='Link']/*[local-name()='AdditionalDependencies']")){
 $link.InnerText=($objects.FullName -join ';')+';'+$link.InnerText
}
$proj.Save("$root/PngPathProbe.vcxproj")
& 'C:/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/MSBuild/Current/Bin/MSBuild.exe' "$root/PngPathProbe.vcxproj" /p:Configuration=Release /p:Platform=x64 /v:minimal *> "$root/pngHarness.log"
Get-Content "$root/pngHarness.log" -Tail 4
exit $LASTEXITCODE
