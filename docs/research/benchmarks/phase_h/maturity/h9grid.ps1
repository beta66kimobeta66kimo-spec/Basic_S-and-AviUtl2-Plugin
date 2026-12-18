$ErrorActionPreference="Stop";
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path;
$s=[IO.File]::ReadAllText("$m/interaction/RangeEdit.cs");
$s=$s.Substring(0,$s.IndexOf("for(int j=0;j<101;j++)"))+[IO.File]::ReadAllText("$m/h9grid.cs.inc")+$s.Substring($s.LastIndexOf("        }finally{"));Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing;[DashboardSmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path "$m/board.csv").Path,"$m/h9gridLocal",$false)
