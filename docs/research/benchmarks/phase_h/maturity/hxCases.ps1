param([ValidateSet("A","B","C")][string]$Case,[string]$tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$env:PROBE_RUN=$tag
$board=[IO.File]::ReadAllText("$m/interaction/BoardB.ps1")
function Expand-ResultEvidence([string]$inputText){
 $inputText=$inputText -replace 'foreach\(int id in \(method==[^\r\n]+','for(int id=1;id<(int)SendMessageW(view,0x146,0,z);id++){'
 $inputText=$inputText -replace 'if\(.*method==.*id==.*\)\{','if(id==2){'
 $inputText=$inputText -replace 'string png=dest\+.+;','string png=dest+"-"+method+"-export.png";'
 return $inputText
}
$board=Expand-ResultEvidence $board
if($Case -eq 'B'){& ([scriptblock]::Create($board));return}
$text=[IO.File]::ReadAllText("$m/$Case.ps1")
$head=$board.LastIndexOf('Command(main,40104);Thread.Sleep(900);')
$end=$board.IndexOf('Command(main,40979);',$head)
$save=$board.IndexOf('file=dest+"-with-board.bspj";',$end)
$tail=$board.IndexOf('"@+$s.Substring(',$save)
$src=if($Case -eq 'A'){'OLS - '}else{'Epi - '}
$extra=$board.Substring($head,$end-$head).Replace('"Cox"','"'+$src+'"').Replace('Missing Cox','Missing result')+$board.Substring($save,$tail-$save)
$extra=$extra.Replace('var source=','var boardSrc=').Replace('(source,','(boardSrc,').Replace('65536,source);','65536,boardSrc);')
$extra=$extra.Replace('var pairs=','var newPairs=').Replace('(pairs,','(newPairs,').Replace('65536,pairs);','65536,newPairs);')
$extra=$extra.Replace('Command(main,40505);','if((int)SendMessageW(newPairs,0x18b,0,z)<1)throw new Exception("No numeric pairs");Command(main,40505);')
$text=Expand-ResultEvidence $text
$text=$text.Insert($text.LastIndexOf('"@+$s.Substring('),$extra)
& ([scriptblock]::Create($text))
