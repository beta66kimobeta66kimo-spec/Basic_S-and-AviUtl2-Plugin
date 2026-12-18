param([string]$CsvPath,[string]$Tag="bridgePlot")
$ErrorActionPreference="Stop"
$m=$PSScriptRoot
$s=[IO.File]::ReadAllText("$m/PcaSmoke.cs").Replace("Command(main,40006);",([IO.File]::ReadAllText("$m/Bridge.inc")+"Command(main,40006);")).Replace("undo!=0||redo!=1","undo!=1||redo!=2")
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
[PcaSmoke]::Measure((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path $CsvPath).Path,"$m/$Tag",1000,5)
