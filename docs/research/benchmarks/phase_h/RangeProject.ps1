$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$body=[IO.File]::ReadAllText("$d\F1Project.ps1")
$body=$body.Replace('Add-Type -TypeDefinition $s',@"
`$s=`$s.Replace('var canvas=Control(dlg,700);','SetText(Control(dlg,723),12,0,"2");SendMessageW(dlg,273,727,z);var canvas=Control(dlg,700);')
`$s=`$s.Replace('var markers=GetDlgItem(restored,713);','if(Read(restored,723)!="2")throw new Exception("Range lost");Console.WriteLine("range restored,2");var markers=GetDlgItem(restored,713);')
Add-Type -TypeDefinition `$s
"@)
& ([scriptblock]::Create($body))
