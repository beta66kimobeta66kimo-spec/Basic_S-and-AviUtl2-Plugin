param([string]$Config="Release")
$ErrorActionPreference="Stop"
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$s=[IO.File]::ReadAllText("$m/PcaSmoke.cs")
$s=$s.Substring(0,$s.IndexOf("Command(main,40100);"))+'
            Command(main,40105);var w=Find("BasicS.MindMapWindow",z);
            Action<int> act=(id)=>{SendMessageW(w,273,id,z);Thread.Sleep(350);};
            Thread.Sleep(500);
            act(1);
            Command(w,31);
            var dialog=Find("#32770",z);
            Thread.Sleep(1200);
            var combo=GetDlgItem(dialog,1148);
            var edit=Find("Edit",combo==z?dialog:combo);
            if(SetText(edit,12,0,csv)==z)throw new Exception("Path");
            Command(dialog,1);
            for(int i=0;i<100&&IsWindowVisible(dialog);++i)Thread.Sleep(100);
            if(IsWindowVisible(dialog)){Shot(dialog,dest+"-error");throw new Exception("Import");}
            Thread.Sleep(650);
            act(27);act(7);Thread.Sleep(600);
            Shot(w,dest+"-fit");
            act(124);Thread.Sleep(450);Shot(w,dest+"-crop");
            act(28);Thread.Sleep(450);Shot(w,dest+"-ellipse");
            act(112);act(7);Thread.Sleep(600);Shot(w,dest+"-ellipseFit");
            act(111);
            IntPtr content=z;
            EnumChildWindows(w,delegate(IntPtr h,IntPtr unused){
                var name=new StringBuilder(64);GetClassName(h,name,64);
                if(name.ToString()=="ComboBox" && (int)SetText(h,0x14c,-1,"Table")==1){content=h;return false;}
                return true;
            },z);
            if(content==z)throw new Exception("Table control");
            SendMessageW(content,0x14e,1,z);SendMessageW(w,273,65536,content);
            act(100);act(27);act(112);act(7);Thread.Sleep(500);
            Shot(w,dest+"-tableFit");
            act(124);act(33);act(33);act(33);act(33);act(33);Thread.Sleep(500);
            Shot(w,dest+"-tableCrop");
            act(112);act(7);Thread.Sleep(500);Shot(w,dest+"-tableExtended");
            Console.WriteLine("capture_complete");'+$s.Substring($s.LastIndexOf("        }finally{"))
Add-Type -TypeDefinition $s -ReferencedAssemblies System.Drawing
[PcaSmoke]::Measure((Resolve-Path "build_pr120/$Config/BasicS.exe").Path,(Resolve-Path "$m/bridgePlot-scatter.png").Path,"$m/media$Config",1000,5)
