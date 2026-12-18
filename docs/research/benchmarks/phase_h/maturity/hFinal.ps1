param([string]$CsvPath,[string]$Tag)
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path

$s=[IO.File]::ReadAllText("$m/PcaSmoke.cs")
$s=$s.Replace('int method=(int)SendMessageW(box,0x146,0,z)-2;','int method=45;')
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
$s=$s.Substring(0,$s.LastIndexOf("        }finally{"))+'
            Action<string> pathDialog=(file)=>{
                var box2=Find("#32770",z);Thread.Sleep(1150);
                var field=GetDlgItem(box2,1148);var path=Find("Edit",field==z?box2:field);
                if(file.EndsWith(".png")){
                    SendMessageW(path,0xB1,0,new IntPtr(-1));
                    SetText(path,0xC2,1,file);
                    Shot(box2,dest+"-input");
                }else if(SetText(path,12,0,file)==z)throw new Exception("path");
                Thread.Sleep(400);
                Command(box2,1);
                for(int j=0;j<90&&IsWindowVisible(box2);j++)Thread.Sleep(100);
                if(IsWindowVisible(box2)&&!System.IO.File.Exists(file)&&IsWindowEnabled(box2)){
                    Command(box2,1);
                    Thread.Sleep(1600);
                }
                if(IsWindowVisible(box2)){Shot(box2,dest+"-error");throw new Exception("File dialog");}
                Thread.Sleep(850);
            };
            string project=dest+".bspj";
            if(System.IO.File.Exists(project))throw new Exception("No overwrite");
            foreach(int cmd in new[]{40004,40002,40002,40002}){
                Command(main,cmd);pathDialog(project);
                Command(main,40104);Thread.Sleep(900);app.Refresh();
                Console.WriteLine("project,"+cmd+","+new System.IO.FileInfo(project).Length+","+app.WorkingSet64+","+app.HandleCount+","+GetGuiResources(app.Handle,0));
                if((int)SendMessageW(GetDlgItem(main,40510),0x18b,0,z)!=1)throw new Exception("Board lost");
            }
            var cl=Control(main,40510);SendMessageW(cl,0x185,1,z);SendMessageW(main,273,40510+65536,cl);
            Thread.Sleep(750);Shot(main,dest+"-reopen");
            foreach(string mode in new[]{"viz","board"}){
                Command(main,mode=="viz"?40101:40104);Thread.Sleep(850);
                if(mode=="board"){SendMessageW(cl,0x185,1,z);SendMessageW(main,273,40510+65536,cl);Thread.Sleep(450);}
                if(mode=="board"){Command(main,40979);var probe=Find("#32770",z);Thread.Sleep(500);
                if(GetDlgItem(probe,700)==z)throw new Exception("No ICIA");
                SetText(GetDlgItem(probe,701),12,0,"-0.59675507317542076");
                Command(probe,703);Thread.Sleep(400);Shot(probe,dest+"-"+mode+"-hits");
                Console.WriteLine(mode+",hits,"+(int)SendMessageW(GetDlgItem(probe,705),0x18b,0,z));
                PostMessageW(probe,16,0,z);Thread.Sleep(500);}
                Command(main,303);var popup=Find("#32768",z);Thread.Sleep(150);Shot(popup,dest+"-"+mode+"-popup");
                for(int i=0;i<(mode=="viz"?1:5);i++){PostMessageW(main,256,40,z);Thread.Sleep(80);}
                PostMessageW(main,256,13,z);
                string png=System.IO.Path.Combine(System.IO.Path.GetTempPath(),System.IO.Path.GetFileName(dest)+"-"+mode+"-export.png");
                if(System.IO.File.Exists(png))throw new Exception("No overwrite");
                try{pathDialog(png);}catch{var blocked=Find("#32770",z);Shot(blocked,dest+"-"+mode+"-blocked");Command(blocked,2);Thread.Sleep(500);Console.WriteLine("blocked,"+mode);continue;}
                for(int j=0;j<60&&!System.IO.File.Exists(png);++j)Thread.Sleep(100);
                SendMessageW(main,0,0,z);Shot(main,dest+"-"+mode+"-post");
                if(!System.IO.File.Exists(png)){Console.WriteLine("missing,"+mode);continue;}
                System.IO.File.Copy(png,dest+"-"+mode+"-export.png");using(var b=new System.Drawing.Bitmap(png))Console.WriteLine(mode+",png,"+b.Width+","+b.Height);
            }
'+$s.Substring($s.LastIndexOf("        }finally{"))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
[PcaSmoke]::Measure((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path $CsvPath).Path,"$m\$Tag",1000,5)
