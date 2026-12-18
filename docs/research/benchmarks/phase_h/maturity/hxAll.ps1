param([string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$s=[IO.File]::ReadAllText("$m/PcaSmoke.cs")
$s=$s.Substring(0,$s.IndexOf("var box=Control(stats,301);"))+'
            int results=0;
            foreach(int method in new[]{1,3,4,6,7,8,10,11,12,13,14,15,16,17,18,19,20,21,29,30,31,32,35,39,40,41}){
                var box=Control(stats,301);
                SendMessageW(box,0x14e,method,z);SendMessageW(stats,273,301+65536,box);
                var measures=Control(stats,303);
                SendMessageW(measures,0x185,0,new IntPtr(-1));
                foreach(int col in method==3||method>=39?new[]{4}:method==31||method==32?new[]{9}:method>=29?new[]{5}:method==15?new[]{0,1,2}:method==16?new[]{2,3}:method>=6&&method<=8?new[]{0,1}:new[]{0})
                    SendMessageW(measures,0x185,1,new IntPtr(col));
                SendMessageW(Control(stats,305),0x14e,0,z);
                Action<int,int> pick=(id,i)=>SendMessageW(GetDlgItem(stats,id),0x14e,i,z);
                pick(304,method==8?3:method==16?1:method==15||method>=39?14:method>=29?5:12);
                pick(343,method==16?2:method>=39?10:13);
                pick(344,method>=39?11:0);
                if(method==1){pick(307,0);pick(308,6);pick(309,7);pick(310,8);pick(311,0);SendMessageW(Control(stats,313),0xf1,1,z);}
                if(method==2){SetText(Control(stats,340),12,0,"1");SendMessageW(Control(stats,342),0x14e,1,z);}
                SetText(Control(stats,306),12,0,method==1?"100000":method==3?"0.5":"1");
                SendMessageW(Control(stats,315),0xf5,0,z);
                ++results;
                var hist=Control(stats,302);
                for(int j=0;j<40&&(int)SendMessageW(hist,0x18b,0,z)!=results;++j)Thread.Sleep(50);
                Shot(main,dest+"-"+method);
                if((int)SendMessageW(hist,0x18b,0,z)!=results){Console.WriteLine("FAILED,"+method);--results;continue;}
                var views=Control(stats,334);
                int n=(int)SendMessageW(views,0x146,0,z);
                Console.WriteLine("method,"+method+",modes,"+n);
                for(int j=1;j<n;++j){
                    SendMessageW(views,0x14e,j,z);SendMessageW(stats,273,334+65536,views);
                    if(method==33&&j==2){
                        SetText(Control(stats,350),12,0,"0.75");
                        SendMessageW(Control(stats,351),0xf5,0,z);
                    }
                    Thread.Sleep(90);DwmFlush();Shot(main,dest+"-"+method+"-"+j);
                    if(j==2&&IsWindowEnabled(GetDlgItem(stats,335))){
                        string file=dest+"-"+method+"-export.png";
                        if(System.IO.File.Exists(file))throw new Exception("No overwrite");
                        Command(stats,335);var dlg=Find("#32770",z);Thread.Sleep(1150);
                        var parent=GetDlgItem(dlg,1148);var path=Find("Edit",parent==z?dlg:parent);
                        SendMessageW(path,0xB1,0,new IntPtr(-1));SetText(path,0xC2,1,file);
                        Thread.Sleep(400);Command(dlg,1);
                        for(int q=0;q<60&&IsWindowVisible(dlg);q++)Thread.Sleep(100);
                        if(IsWindowVisible(dlg)&&IsWindowEnabled(dlg)&&!System.IO.File.Exists(file)){Command(dlg,1);Thread.Sleep(1600);}Thread.Sleep(850);if(!System.IO.File.Exists(file))throw new Exception("PNG missing "+method);
                        Console.WriteLine("png,"+method+","+new System.IO.FileInfo(file).Length);
                    }
                }
                if((int)SendMessageW(hist,0x18b,0,z)!=results)throw new Exception("History changed");
            }
'+$s.Substring($s.LastIndexOf("        }finally{"))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
[PcaSmoke]::Measure((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path "$m/hx.csv").Path,"$m\$Tag",24,11)
