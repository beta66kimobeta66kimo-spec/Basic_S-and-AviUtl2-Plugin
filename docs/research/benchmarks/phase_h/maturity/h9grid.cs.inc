            Command(workspace,106);
            var transform=Find("BasicSStandaloneTransformationDialog",z);
            Thread.Sleep(700);
            for(int k=1;k<=2;k++){
                var comboBox=Control(transform,12);
                SendMessageW(comboBox,0x14e,k,z);
                SendMessageW(transform,273,12+65536,comboBox);
                SendMessageW(Control(transform,13),0x14e,0,z);
                SetText(Control(transform,14),12,0,k==1?">=500":"desc");
                Command(transform,16);
                Thread.Sleep(1500);
                Shot(transform,dest+"-step"+k);
            }
            Control(transform,27);Command(transform,27);
            int m=expected;
            for(int i=0;i<120&&m==expected;i++){
                Thread.Sleep(100);m=(int)SendMessageW(grid,0x1004,0,z);
            }
            Thread.Sleep(400);Shot(main,dest+"-sorted");
            Console.WriteLine("filtered,"+m);
            if(m<10||m>=expected)throw new Exception("Filter");
            Command(workspace,138);Thread.Sleep(300);
            CheckStatus(status,"Cells: "+(12*m));
            Command(workspace,139);Thread.Sleep(200);
            Drag(grid,x,y,x2,y+pitch*2,0);Drag(grid,x,y+pitch*4,x2,y+pitch*5,8);
            Thread.Sleep(200);CheckStatus(status,"Cells: 10");
            Shot(main,dest+"-selected");
            Command(workspace,141);Thread.Sleep(450);CheckStatus(status,"Read-only transformation");
            Command(workspace,104);Thread.Sleep(1200);CheckStatus(status,"Revision 1");
            Drag(grid,x,y,x2,y+pitch*2,0);Drag(grid,x,y+pitch*4,x2,y+pitch*5,8);
            Thread.Sleep(300);CheckStatus(status,"Cells: 10");
            Command(workspace,141);var request=Find("#32770",z);Thread.Sleep(300);Command(request,6);
            Thread.Sleep(1400);CheckStatus(status,"Revision 2");Shot(main,dest+"-clear");
            Command(main,40006);Thread.Sleep(850);CheckStatus(status,"Revision 1");Shot(main,dest+"-undo");
            Command(main,40007);Thread.Sleep(850);CheckStatus(status,"Revision 2");Shot(main,dest+"-redo");
