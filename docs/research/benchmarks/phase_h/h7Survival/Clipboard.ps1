$ErrorActionPreference='Stop'
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$dest="$d\h7Survival\$env:BASIC_RUN"
$log=[IO.StreamWriter]::new("$dest.txt",$false,[Text.Encoding]::UTF8)
$log.AutoFlush=$true
$prev=[Console]::Out
try{
[Console]::SetOut($log)
Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
using System.Text;
public class Isolated {
[DllImport("user32.dll")] static extern IntPtr GetProcessWindowStation();
[DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern bool GetUserObjectInformationW(IntPtr h,int n,StringBuilder s,int len,out int need);
public static bool Check(){
    int need;var s=new StringBuilder(256);
    return GetUserObjectInformationW(GetProcessWindowStation(),2,s,512,out need)&&s.ToString().StartsWith("BasicSProbe")&&s.ToString()==Environment.GetEnvironmentVariable("BASIC_STATION");
}}
"@
if(![Isolated]::Check()){throw 'Refusing shared clipboard'}
$log.WriteLine("Private station confirmed")
$log.WriteLine("ISOLATED")
}catch{$log.WriteLine($_.Exception.ToString());exit 1}finally{[Console]::SetOut($prev);$log.Dispose()}
