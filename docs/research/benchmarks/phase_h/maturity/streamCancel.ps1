param([string]$CsvPath)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$s=[IO.File]::ReadAllText("$m/PcaSmoke.cs")
$s=$s.Substring(0,$s.IndexOf("try{Control(import,6);"))+'
            Thread.Sleep(100);
            if(IsWindowEnabled(GetDlgItem(import,6)))throw new Exception("Already ready");
            var elapsed=Stopwatch.StartNew();
            Command(import,7);
            while((IsWindowVisible(import)||!IsWindowEnabled(main))&&elapsed.ElapsedMilliseconds<5000)Thread.Sleep(1);
            if(IsWindowVisible(import)||!IsWindowEnabled(main))throw new Exception("Dialog did not close");
            SendMessageW(main,0,0,z);
            Console.WriteLine("cancel_to_main_response_ms,"+elapsed.Elapsed.TotalMilliseconds);
            Thread.Sleep(2100);
            var grid=GetDlgItem(workspace,114);
            if(grid==z||(int)SendMessageW(grid,0x1004,0,z)!=0)throw new Exception("Unexpected grid");
            Command(main,40102);
            var stats=Find("BasicSStatistics",main);
            Thread.Sleep(250);
            if((int)SendMessageW(Control(stats,300),0x146,0,z)!=0)throw new Exception("Unexpected dataset");
            Console.WriteLine("rows,0,sources,0");'+$s.Substring($s.LastIndexOf("        }finally{"))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
[PcaSmoke]::Measure((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path $CsvPath).Path,"$m/streamCancel",100000,32)
