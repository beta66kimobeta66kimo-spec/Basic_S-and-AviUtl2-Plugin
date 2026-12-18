# Fixture contains unquoted numeric fields in columns 1, 4 and 6.
$ErrorActionPreference='Stop'
Add-Type -TypeDefinition @"
using System;
using System.Globalization;
using System.IO;
public class RangeReference {
 public static string Count(string file,int colX,int colY,double lo,double hi,double bottom,double top){
  int n=0,l=0,r=0,b=0,t=0,outside=0; bool header=true;
  foreach(var line in File.ReadLines(file)){
   if(header){header=false;continue;}
   var a=line.Split(',');
   if(a.Length!=12)throw new FormatException();
   double x,y;
   if(!double.TryParse(a[colX],NumberStyles.Float,CultureInfo.InvariantCulture,out x)||
      !double.TryParse(a[colY],NumberStyles.Float,CultureInfo.InvariantCulture,out y))continue;
   n++; if(x<lo)l++; if(x>hi)r++; if(y<bottom)b++; if(y>top)t++;
   if(x<lo||x>hi||y<bottom||y>top)outside++;
  }
  return String.Join(",",n,outside,l,r,b,t);
 }
}
"@
$f="$HOME\Downloads\Basic_S_Test_100000.csv"
'chart,valid,outside,left,right,below,above'
'main,'+[RangeReference]::Count($f,0,3,100,500,35,70)
'board,'+[RangeReference]::Count($f,3,5,50,70,145,180)
