#include <thread>
static std::ofstream trace;
static const char* phase="init";
static UiClock::time_point origin;
static double tick(){return std::chrono::duration<double,std::milli>(UiClock::now()-origin).count();}
static constexpr UINT pulse=WM_APP+712;
static LRESULT CALLBACK InspectMessage(HWND w,UINT msg,WPARAM a,LPARAM b,UINT_PTR,DWORD_PTR)
{
    if(msg==pulse){trace<<phase<<",queue,"<<tick()<<","<<tick()-double(b)/1000<<"\n";return 0;}
    if(msg==WM_TIMER)++uiCounters.timers;
    if(msg==WM_ERASEBKGND)++uiCounters.erase;
    const auto t=tick();
    const auto result=DefSubclassProc(w,msg,a,b);
    const auto cost=tick()-t;
    if(msg==WM_PAINT)trace<<phase<<",paint,"<<t<<","<<cost<<","<<(g_dataMode?0:g_app.backend.Profile().drawCalls)<<"\n";
    else if(cost>10)trace<<phase<<",stall,"<<t<<","<<cost<<","<<msg<<"\n";
    return result;
}
static int ProbeResponsiveness(HWND w)
{
    origin=UiClock::now();
    trace.open("ui.csv");
    trace<<std::fixed<<std::setprecision(3);
    SetWindowSubclass(w,InspectMessage,811,0);
    std::jthread ticks([w](std::stop_token stop){
        while(!stop.stop_requested()){
            PostMessageW(w,pulse,0,static_cast<LPARAM>(tick()*1000));
            Sleep(25);
        }
    });
    auto pump=[](int duration){
        const auto until=tick()+duration;
        do {
            MSG m{};
            if(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
                TranslateMessage(&m);DispatchMessageW(&m);
            }else Sleep(1);
        }while(tick()<until);
    };
    auto cpu=[](){
        FILETIME a,b,k,u;
        GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u);
        auto ms=[](FILETIME v){return (double(v.dwHighDateTime)*4294967296.+v.dwLowDateTime)/10000.;};
        return ms(k)+ms(u);
    };
    auto test=[&](const char* label,auto action){
        phase=label;uiCounters={};const auto t=tick(),c=cpu();
        action();
        PROCESS_MEMORY_COUNTERS m{};GetProcessMemoryInfo(GetCurrentProcess(),&m,sizeof(m));
        auto& f=uiCounters;
        trace<<label<<",summary,"<<t<<","<<tick()-t<<","<<cpu()-c<<","<<m.PeakWorkingSetSize<<","
          <<GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)<<","<<f.paint.n<<","<<f.timers<<","<<f.erase<<","
          <<f.invalidations<<","<<f.layout.n<<","<<f.layout.ms<<","<<f.controls.n<<","<<f.controls.ms<<","
          <<f.projection.n<<","<<f.projection.ms<<","<<f.geometry.n<<","<<f.geometry.ms<<","<<f.hits<<std::endl;
    };
    auto input=[&](auto action){
        const auto t=tick();action();UpdateWindow(w);
        trace<<phase<<",input,"<<t<<","<<tick()-t<<"\n";
        pump(55);
    };
    auto cmd=[w](int id){SendMessageW(w,WM_COMMAND,id,0);};
    pump(350);
    test("empty",[&]{pump(1100);});
    cmd(IdShellData);pump(300);
    const auto driver=SetTimer(nullptr,0,100,ProbeDialog);
    test("import",[&]{SendMessageW(g_dataWorkspace,WM_COMMAND,101,0);pump(350);});
    auto& session=g_app.session;
    if(session.Datasets().OrderedIds().empty())return 41;
    test("unbound",[&]{pump(1100);});
    test("scroll",[&]{for(int i=0;i<10;i++)input([&]{
        auto grid=GetDlgItem(g_dataWorkspace,114);
        SendMessageW(grid,LVM_SCROLL,0,180);UpdateWindow(grid);});});
    cmd(IdShellVisualization);pump(300);
    test("bind",[&]{cmd(IdDatasetManager);pump(500);});
    KillTimer(nullptr,driver);
    if(dialogStep!=2||!session.DatasetChart())return 42;
    for(int i:{0,1,2}){
        test(i==0?"bar":i==1?"line":"scatter",[&]{
            auto s=CurrentState();s.chartType=i;
            PresentPreviewCandidate(s,true);pump(650);
            for(int j=0;j<6;j++)input([&]{InvalidateRect(w,nullptr,FALSE);});
        });
        if(!g_app.previewBuild.IsReady())return 43;
    }
    test("idle",[&]{pump(1100);});
    test("nav",[&]{for(int i=0;i<10;i++)input([&]{SendMessageW(g_app.navigation[i%2],BM_CLICK,0,0);});});
    test("style",[&]{for(int i=0;i<8;i++)input([&]{SendMessageW(g_app.grid,BM_CLICK,0,0);});});
    test("resize",[&]{for(int i=0;i<8;i++)input([&]{SetWindowPos(w,nullptr,0,0,1180+10*i,720+i*5,SWP_NOMOVE|SWP_NOZORDER);});});
    test("animation",[&]{cmd(IdNavAnimation);cmd(IdPlay);pump(1600);});
    test("hidden",[&]{cmd(IdShellData);pump(1150);});
    test("stop",[&]{cmd(IdShellVisualization);cmd(IdStop);pump(450);});
    test("switch",[&]{for(int i=0;i<8;i++)input([&]{cmd(i%2?IdShellVisualization:IdShellData);});});
    test("menu",[&]{for(int i=0;i<4;i++)input([&]{PostMessageW(w,WM_CANCELMODE,0,0);SendMessageW(w,WM_SYSCOMMAND,SC_KEYMENU,'F');});});
    test("move",[&]{RECT r{};GetWindowRect(w,&r);
        for(int i=0;i<6;++i)input([&]{SetWindowPos(w,nullptr,r.left+(i%2)*20,r.top,0,0,SWP_NOSIZE|SWP_NOZORDER);});
    });
    const auto id=*session.DatasetBindings().mainChart;
    auto read=[&](){return session.Datasets().Resolve(id)->dataset.rows.front().cells[3].IntegerValue().value();};
    const auto replacement=read()==25?26:25;
    cmd(IdShellData);pump(300);
    test("edit",[&]{
        auto grid=GetDlgItem(g_dataWorkspace,114);
        ListView_EnsureVisible(grid,0,FALSE);
        NMITEMACTIVATE click{};click.hdr={grid,114,NM_DBLCLK};
        click.iItem=0;click.iSubItem=4;
        SendMessageW(g_dataWorkspace,WM_NOTIFY,114,reinterpret_cast<LPARAM>(&click));
        SetDlgItemTextW(g_dataWorkspace,128,std::to_wstring(replacement).c_str());
        input([&]{SendMessageW(g_dataWorkspace,WM_COMMAND,129,0);});
    });
    if(read()!=replacement)return 44;
    test("sync",[&]{
        input([&]{cmd(IdShellVisualization);});
        input([&]{cmd(IdNavChart);});
        pump(650);
    });
    const auto current=[&]{
        return previewProjection.get(*PreviewDatasetChart(),session.Revision(),id,
            session.Datasets().Resolve(id)->revision);
    };
    const auto check=current();
    if(!check.hit||check.status!=Standalone::PreviewProjection::Status::Ready ||
        check.view->series.at(0).alignedValues.at(0).value!=replacement)return 45;
    // Supersede a same-revision draft mapping while its projection is running.
    test("supersede",[&]{
        g_app.datasetCandidate->mapping.yColumnId="column.6";
        RequestPreviewPresentation(true);UpdateWindow(w);
        g_app.datasetCandidate->mapping.yColumnId="column.4";
        RequestPreviewPresentation(true);UpdateWindow(w);
        pump(1100);
    });
    const auto newest=current();
    if(!newest.hit || newest.status!=Standalone::PreviewProjection::Status::Ready ||
        newest.view->series.at(0).alignedValues.at(0).value!=replacement)return 46;
    cmd(IdShellData);pump(200);
    test("cancel",[&]{
        SendMessageW(g_dataWorkspace,WM_COMMAND,132,0);
        input([&]{SendMessageW(g_dataWorkspace,WM_COMMAND,134,0);});
        pump(300);
    });
    trace<<"complete,pass,"<<tick()<<",1"<<std::endl;
    return 0;
}
