$ErrorActionPreference="Stop"
$d=(Resolve-Path docs/research/benchmarks/phase_h).Path
$src=[IO.File]::ReadAllText("$d\StudySmoke.cs")
$src=$src.Substring(0,$src.IndexOf('            Command(main,40102);'))+@"
            Command(main,40102);var stats=Find("BasicSStatistics",main);
            var methods=Control(stats,301);
            SendMessageW(methods,0x14e,2,z);
            SendMessageW(stats,273,301+65536,methods);
            SendMessageW(Control(stats,303),0x185,0,new IntPtr(-1));
            SendMessageW(Control(stats,303),0x185,1,new IntPtr(2));
            SetText(Control(stats,306),12,0,"54");SetText(Control(stats,340),12,0,"20");
            SendMessageW(Control(stats,305),0x14e,1,z);
            SendMessageW(Control(stats,315),0xf5,0,z);
            var table=GetDlgItem(stats,317);
            for(int i=0;i<150&&(int)SendMessageW(table,0x1004,0,z)==0;i++)Thread.Sleep(50);
            Thread.Sleep(350);
            Shot(main,dest);
            var rows=(int)SendMessageW(table,0x1004,0,z);
            Console.WriteLine("inference_rows,"+rows);
            if(rows!=12)throw new Exception("Missing result");
            Command(main,40006);Thread.Sleep(500);
            if((int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z)!=0)throw new Exception("Undo");
            Command(main,40007);Thread.Sleep(600);
            if((int)SendMessageW(GetDlgItem(stats,302),0x18b,0,z)!=1)throw new Exception("Redo");
            Console.WriteLine("history,ok");
        }finally{if(!app.HasExited)app.Kill();app.Dispose();}
    }
}
"@
Add-Type -TypeDefinition $src -ReferencedAssemblies System.Drawing
[StudySmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,"$HOME\Downloads\Basic_S_Test_100000.csv","$d\pad-result-statistics",$false)
