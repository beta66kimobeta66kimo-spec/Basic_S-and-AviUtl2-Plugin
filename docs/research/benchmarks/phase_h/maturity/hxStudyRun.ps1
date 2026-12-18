param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$s=[IO.File]::ReadAllText("$m/PcaSmoke.cs")
$s=$s.Substring(0,$s.IndexOf("var box=Control(stats,301);"))+'
            int results=0;
            foreach(int method in new[]{2,33,5,44,43,45}){
                var box=Control(stats,301);
                SendMessageW(box,0x14e,method,z);SendMessageW(stats,273,301+65536,box);
                var measures=Control(stats,303);
                SendMessageW(measures,0x185,0,new IntPtr(-1));
                foreach(int col in method==2?new[]{2}:method==33?new[]{0}:new[]{3,4,5})
                    SendMessageW(measures,0x185,1,new IntPtr(col));
                SendMessageW(Control(stats,305),0x14e,1,z);
                if(method==33)SendMessageW(Control(stats,304),0x14e,2,z);
                if(method==2){SetText(Control(stats,340),12,0,"1");SendMessageW(Control(stats,342),0x14e,1,z);}
                SetText(Control(stats,306),12,0,method==2?"0":method==33?"0.5":method==43?"2":method==45?"0":"1");
                SendMessageW(Control(stats,315),0xf5,0,z);
                ++results;
                var hist=Control(stats,302);
                for(int j=0;j<100&&(int)SendMessageW(hist,0x18b,0,z)!=results;++j)Thread.Sleep(50);
                Shot(main,dest+"-"+method);
                if((int)SendMessageW(hist,0x18b,0,z)!=results)throw new Exception("Failed "+method);
                var views=Control(stats,334);
                int n=(int)SendMessageW(views,0x146,0,z);
                Console.WriteLine("method,"+method+",modes,"+n);
                for(int j=2;j<n;++j){
                    SendMessageW(views,0x14e,j,z);SendMessageW(stats,273,334+65536,views);
                    if(method==33&&j==2){
                        SetText(Control(stats,350),12,0,"0.75");
                        SendMessageW(Control(stats,351),0xf5,0,z);
                    }
                    Thread.Sleep(160);DwmFlush();Shot(main,dest+"-"+method+"-"+j);
                    if(j==2||method==43&&j>=4&&j<=6){
                        string file=dest+"-"+method+"-"+j+"-export.png";
                        if(System.IO.File.Exists(file))throw new Exception("Already exists");
                        Command(stats,335);var dialog2=Find("#32770",z);Thread.Sleep(900);
                        var f=GetDlgItem(dialog2,1148);var path=Find("Edit",f==z?dialog2:f);
                        SetText(path,12,0,file);Command(dialog2,1);
                        for(int a=0;a<60&&!System.IO.File.Exists(file);a++)Thread.Sleep(100);
                        Console.WriteLine("png,"+method+","+j+","+System.IO.File.Exists(file));
                        if(IsWindowVisible(dialog2)&&!System.IO.File.Exists(file))Command(dialog2,2);
                    }
                }
                if((int)SendMessageW(hist,0x18b,0,z)!=results)throw new Exception("History changed");
            }
'+$s.Substring($s.LastIndexOf("        }finally{"))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
[PcaSmoke]::Measure((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path "$m/hfStudy.csv").Path,"$m\$Tag",10,8)
