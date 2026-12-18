param([string]$CsvPath)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$s=[IO.File]::ReadAllText("$m/PcaSmoke.cs")
$menu=[IO.File]::ReadAllText("$m/Bridge.inc")
$s=$s.Substring(0,$s.IndexOf("for(int j=1;j<=6;"))+$menu.Substring(0,$menu.IndexOf("var src=")).Replace("stats,322","stats,319")+'
            var mapping=Find("BasicSStandaloneDatasetChartDialog",z);
            Shot(mapping,dest+"-mapping");
            Control(mapping,28);
            Command(mapping,28);
            Thread.Sleep(1200);
            if(IsWindowVisible(mapping))throw new Exception("Mapping dialog still visible");
            Command(main,40101);Thread.Sleep(1200);Shot(main,dest+"-viz");
            Command(main,40104);Thread.Sleep(1200);Shot(main,dest+"-dashboard");
            var comboBoard=Control(main,40500);
            int sourceIndex=(int)SetText(comboBoard,0x14c,-1,"PCA scores");
            Console.WriteLine("score_index,"+sourceIndex);
            if(sourceIndex<0)throw new Exception("Scores not found");
            SendMessageW(comboBoard,0x14e,sourceIndex,z);
            SendMessageW(main,273,40500+65536,comboBoard);
            Thread.Sleep(200);
            var list=Control(main,40502);
            if((int)SendMessageW(list,0x18b,0,z)!=10)throw new Exception("Expected 10 pairs");
            SendMessageW(list,0x185,1,z);
            SendMessageW(main,273,40502+65536,list);
            Command(main,40505);
            var confirmation=Find("#32770",z);
            if(GetDlgItem(confirmation,1)==z||GetDlgItem(confirmation,2)==z)throw new Exception("Unexpected dialog");
            Command(confirmation,1);
            Thread.Sleep(1600);
            Shot(main,dest+"-card");
            int cards=(int)SendMessageW(GetDlgItem(main,40510),0x18b,0,z);
            Console.WriteLine("cards,"+cards);
            if(cards!=1)throw new Exception("Invalid board");'+$s.Substring($s.LastIndexOf("        }finally{"))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
[PcaSmoke]::Measure((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path $CsvPath).Path,"$m/scoreBind",1000,5)
