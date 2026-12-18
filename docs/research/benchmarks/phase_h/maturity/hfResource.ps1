param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
Add-Type -TypeDefinition 'using System; using System.Runtime.InteropServices; public static class HandlesHF { [DllImport("user32.dll")]public static extern int GetGuiResources(IntPtr process,int flag); }'
$p=Start-Process -FilePath (Resolve-Path build_pr120/Release/StatisticalEngineTests.exe).Path -ArgumentList '--pca-project' -WindowStyle Hidden -PassThru -RedirectStandardOutput "$m/$Tag-out.log" -RedirectStandardError "$m/$Tag-err.log"
try{
  "ms,ws,peakWS,private,cpu_ms,handles,gdi"
  $clock=[Diagnostics.Stopwatch]::StartNew()
  while(!$p.HasExited){
    $p.Refresh()
    if(!$p.HasExited){
      $clock.ElapsedMilliseconds,$p.WorkingSet64,$p.PeakWorkingSet64,$p.PrivateMemorySize64,$p.TotalProcessorTime.TotalMilliseconds,$p.HandleCount,([HandlesHF]::GetGuiResources($p.Handle,0)) -join ','
    }
    Start-Sleep -Milliseconds 100
  }
  $p.WaitForExit()
  if($p.ExitCode -ne 0){throw "Exit $($p.ExitCode)"}
}finally{$p.Dispose()}
