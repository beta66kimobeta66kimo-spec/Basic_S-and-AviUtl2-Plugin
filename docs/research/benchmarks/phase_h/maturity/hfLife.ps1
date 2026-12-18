param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
Add-Type -TypeDefinition ([IO.File]::ReadAllText("$m/interaction/Lifecycle.cs")) -ReferencedAssemblies System.Drawing
[DashboardSmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path "$m/board.csv").Path,"$m/$Tag",$false)
