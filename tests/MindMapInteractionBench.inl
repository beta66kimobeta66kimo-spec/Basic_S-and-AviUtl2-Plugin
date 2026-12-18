// Opt-in HWND study. Message dispatch through UpdateWindow, with a separate
// compositor fence. No system clipboard, injected hardware input or file I/O.
void MeasureMap()
{
    std::cout<<"nodes,operation,sample,dispatch_ms,paint_return_ms,fence_ms,cpu_ms,working_bytes,peak_bytes,gdi,handles,dwm_hr,paints,width,height,interval_ms\n";
    for(int count:{10,100,500,1000})
    {
        Application::EditorStateSession editor;
        Application::WorkflowDocumentController workflow{Workflow::WorkflowId{"mindmap.bench"}};
        Application::LiveDocumentController live{editor,workflow};
        MindMap::Document map;
        auto root=map.CreateRoot(L"Root",{90,60});assert(root);
        for(int i=1;i<count;++i)
        {
            auto node=map.CreateChild(*root,L"Item "+std::to_wstring(i));assert(node);
            map.nodes.at(*node).position={90.0+(i%8)*190,60.0+(i/8)*86};
        }
        assert(live.BeginTransaction("Synthetic canvas").Succeeded());
        assert(live.PrepareTransaction([&](auto& s,std::wstring&){s.mindMap=map;return true;}).Succeeded());
        assert(live.CommitTransaction().Succeeded());
        Standalone::ShowMindMapWindow(nullptr,live);
        auto window=FindWindowW(L"BasicS.MindMapWindow",nullptr);assert(window);
        SetWindowPos(window,nullptr,10,10,1200,820,SWP_NOZORDER);PumpMessages();
        using Clock=std::chrono::steady_clock;
        auto elapsed=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
        auto cpu=[](){
            FILETIME a,b,k,u;assert(GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u));
            auto ticks=[](FILETIME v){return (static_cast<unsigned long long>(v.dwHighDateTime)<<32)+v.dwLowDateTime;};
            return (ticks(k)+ticks(u))/10000.0;
        };
        Clock::time_point previous{};
        auto run=[&](const char* op,int sample,auto fn){
            PumpMessages();
            if(IsIconic(window)){ShowWindow(window,SW_RESTORE);PumpMessages();}
            Standalone::ResetMindMapRuntimeTestRenderingDiagnostics();
            auto c=cpu();auto start=Clock::now();fn();auto response=Clock::now();
            RedrawWindow(window,nullptr,nullptr,RDW_UPDATENOW|RDW_ALLCHILDREN);
            auto paint=Clock::now();auto hr=DwmFlush();auto fence=Clock::now();
            RECT client{};GetClientRect(window,&client);
            auto frames=Standalone::GetMindMapRuntimeTestRenderingDiagnostics().paintCalls;
            PROCESS_MEMORY_COUNTERS pm{sizeof(pm)};DWORD handles{};
            assert(GetProcessMemoryInfo(GetCurrentProcess(),&pm,sizeof(pm)));
            assert(GetProcessHandleCount(GetCurrentProcess(),&handles));
            std::cout<<count<<','<<op<<','<<sample<<','<<elapsed(start,response)<<','<<elapsed(start,paint)
                <<','<<elapsed(start,fence)<<','<<cpu()-c<<','<<pm.WorkingSetSize<<','<<pm.PeakWorkingSetSize
                <<','<<GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)<<','<<handles<<','<<hr<<','<<frames<<','<<client.right<<','<<client.bottom<<','
                <<(sample?elapsed(previous,fence):0)<<'\n';
            previous=fence;
        };
        auto send=[&](UINT msg,WPARAM w=0,LPARAM l=0){SendMessageW(window,msg,w,l);};
        const int y=60+Standalone::GetMindMapRuntimeTestToolbarHeight()+22;
        if(GetEnvironmentVariableW(L"BASICS_MAP_CONTINUOUS",nullptr,0))
        {
            POINT pt{410,310};ClientToScreen(window,&pt);
            send(WM_KEYDOWN,'H');send(WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(320,320));
            for(int i=0;i<=60;++i)run("panHeld",i,[&]{
                send(WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(320+i,320+i/3));});
            send(WM_LBUTTONUP,0,MAKELPARAM(380,340));send(WM_KEYDOWN,'V');
            send(WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(210,y+20));
            for(int i=0;i<=60;++i)run("dragHeld",i,[&]{
                send(WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(210+i,y+20+i/2));});
            send(WM_LBUTTONUP,0,MAKELPARAM(270,y+50));
            assert(live.Capture().mindMap->nodes.at(*root).position.x==150);
            for(int i=0;i<=60;++i)run("wheel",i,[&]{
                send(WM_MOUSEWHEEL,MAKEWPARAM(MK_CONTROL,(i%6<3)?120:-120),MAKELPARAM(pt.x,pt.y));});
            for(int i=0;i<=60;++i)run("tools",i,[&]{send(WM_KEYDOWN,(i%2)?'V':'H');});
        }
        else for(int i=0;i<=30;++i)
        {
            int dx=(i%2)?-8:8;
            run("pan",i,[&]{
                send(WM_KEYDOWN,'H');send(WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(320,320));
                send(WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(320+dx,320));
                send(WM_LBUTTONUP,0,MAKELPARAM(320+dx,320));send(WM_KEYDOWN,'V');
            });
            run("drag",i,[&]{
                send(WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(150,y));
                send(WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(150+dx,y));send(WM_LBUTTONUP,0,MAKELPARAM(150+dx,y));
            });
            run("dock",i,[&]{send(WM_COMMAND,85);});
            run("resize",i,[&]{SetWindowPos(window,nullptr,0,0,1200+dx,820,SWP_NOMOVE|SWP_NOZORDER);});
            run("selectAll",i,[&]{send(WM_COMMAND,84);});
            send(WM_KEYDOWN,VK_ESCAPE);
            run("zoomPair",i,[&]{
                POINT pt{410,310};ClientToScreen(window,&pt);
                for(int delta:{120,-120})send(WM_MOUSEWHEEL,MAKEWPARAM(MK_CONTROL,delta),MAKELPARAM(pt.x,pt.y));
            });
        }
        assert(live.Capture().mindMap->nodes.size()==static_cast<size_t>(count));
        assert(live.Capture().mindMap->nodes.at(*root).position.x!=90.0);
        DestroyWindow(window);PumpMessages();
    }
}
