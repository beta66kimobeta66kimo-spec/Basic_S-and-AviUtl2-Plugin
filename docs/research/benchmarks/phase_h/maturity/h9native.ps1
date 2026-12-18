param([string]$Tag='h9desktop')
$ErrorActionPreference='Stop'
Add-Type -TypeDefinition ([IO.File]::ReadAllText("$PSScriptRoot/PcaSmoke.cs")) -ReferencedAssemblies System.Drawing
[PcaSmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path "$PSScriptRoot/board.csv").Path,"$PSScriptRoot/$Tag",$false)
