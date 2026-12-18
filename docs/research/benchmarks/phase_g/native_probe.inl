#include "DataImportModel.h"
#include <fstream>
#include <psapi.h>
static int dialogStep=0;
static ULONGLONG cancelStart=0;
static void CALLBACK ProbeDialog(HWND,UINT,UINT_PTR timer,DWORD)
{
    HWND w=GetActiveWindow();
    wchar_t name[128]{};
    GetClassNameW(w,name,128);
    auto command=[&](int id,int notification=BN_CLICKED){
        SendMessageW(w,WM_COMMAND,MAKEWPARAM(id,notification),reinterpret_cast<LPARAM>(GetDlgItem(w,id)));
    };
    if(dialogStep==3 && !wcscmp(name,L"BasicSStandaloneDatasetChartDialog")){
        SendDlgItemMessageW(w,11,CB_SETCURSEL,5,0);
        command(11,CBN_SELCHANGE);
        ++dialogStep;command(29);
    }else if(!wcscmp(name,L"BasicSStandaloneImportDialog")){
        if(dialogStep==5){
            cancelStart=GetTickCount64();
            command(7);
            ++dialogStep;
        }else if(IsWindowEnabled(GetDlgItem(w,6))) command(6);
    }else if(dialogStep==0 && !wcscmp(name,L"BasicSStandaloneDatasetManager")){
        ++dialogStep;
        SendDlgItemMessageW(w,10,LB_SETCURSEL,0,0);
        command(10,LBN_SELCHANGE);command(14);command(21);
    }else if(dialogStep==1 && !wcscmp(name,L"BasicSStandaloneDatasetChartDialog")){
        ++dialogStep;
        for(int id:{10,11}){
            SendDlgItemMessageW(w,id,CB_SETCURSEL,id==10?0:3,0);
            command(id,CBN_SELCHANGE);
        }
        command(28);
        if(IsWindow(w)){dialogStep=-1;command(29);}
    }else if(dialogStep==2 && !wcscmp(name,L"BasicSStandaloneInferenceDialog")){
        if(SendDlgItemMessageW(w,13,CB_GETCOUNT,0,0)==12 &&
           SendDlgItemMessageW(w,13,CB_GETCURSEL,0,0)==3)++dialogStep;
        command(27);
    }
}
static bool FinishProjection(HWND window)
{
    const auto limit=GetTickCount64()+10000;
    while(awaitingProjection && GetTickCount64()<limit){
        MSG msg{};
        if(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }else Sleep(1);
    }
    UpdateWindow(window);
    return !awaitingProjection;
}
int NativeChartProbe(HWND window)
{
    using namespace Application;
    using namespace DataModel;
    using Clock=std::chrono::steady_clock;
    auto start=Clock::now();
    auto ms=[&]{return std::chrono::duration<double,std::milli>(Clock::now()-start).count();};
    std::ofstream out("probe.csv");
    std::ifstream file("Basic_S_Test_100000.csv",std::ios::binary);
    if(!file)return 3;
    SwitchWorkspace(true);
    if(!g_dataMode)return 4;
    std::string bytes{std::istreambuf_iterator<char>(file),{}};
    auto parsed=DataImport::ParseDelimitedText(bytes);
    auto imported=DataImport::BuildTypedDataset(parsed.table,{DataImport::HeaderMode::FirstRowHeader});
    if(!imported.Succeeded()||imported.dataset.rows.size()!=100000||imported.dataset.columns.size()!=12)return 5;
    DatasetRegistry registry;
    DatasetId source{"integration.source"};
    auto& session=g_app.session;
    if(!registry.Create({source,L"Imported",1,imported.dataset,{}}).Succeeded()||
        !session.CommitDatasetRegistry(registry,{}).Applied())return 6;
    SwitchWorkspace(false);
    DatasetConsumerBindings bindings;bindings.mainChart=source;
    EditorStateSession::DatasetChartState chart;chart.dataset=imported.dataset;
    chart.mapping.mode=DatasetChartMappingMode::Explicit;
    chart.mapping.xColumnId="column.1";chart.mapping.yColumnId="column.4";
    start=Clock::now();
    if(!session.CommitDocument(session.State(),chart,session.Dashboard(),registry,bindings).Applied())return 7;
    g_app.datasetCandidate=session.DatasetChart();
    g_app.datasetBindingsCandidate=session.DatasetBindings();
    RequestPreviewPresentation(true);
    PopulateControls();
    out<<"commit_controls_ms,"<<ms()<<std::endl;
    auto view=ResolveStandaloneDatasetPresentation();
    if(!view||view->series.size()!=1||view->series.front().alignedValues.size()!=100000)return 8;
    for(size_t i=0;i<100000;++i){
        const auto& v=view->series.front().alignedValues[i];
        const auto& row=std::as_const(imported.dataset).rows[i];
        if(v.sourceRowId!=row.stableId||v.value!=row.cells[3].IntegerValue())return 9;
    }
    out<<"index,start_ms,redraw_ms,peak_ws,gdi,calls,primitives_ms"<<std::endl;
    start=Clock::now();
    for(int i=0;i<24;++i){
        if(i==12)RequestPreviewPresentation(true);
        double t=ms();
        RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW|RDW_NOCHILDREN);
        double elapsed=ms()-t;
        PROCESS_MEMORY_COUNTERS counters{};
        GetProcessMemoryInfo(GetCurrentProcess(),&counters,sizeof(counters));
        out<<i<<','<<t<<','<<elapsed<<','<<counters.PeakWorkingSetSize<<','<<GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)<<','<<g_app.backend.Profile().drawCalls<<','<<g_app.backend.Profile().primitiveMilliseconds<<std::endl;
        if(!FinishProjection(window)||!g_app.previewBuild.IsReady())return 10;
    }
    const auto timer=SetTimer(nullptr,0,100,ProbeDialog);
    start=Clock::now();
    SendMessageW(window,WM_COMMAND,IdDatasetManager,0);
    out<<"manager_ms,"<<ms()<<","<<dialogStep<<std::endl;
    if(dialogStep!=2 || !session.DatasetChart())return 11;
    SendMessageW(window,WM_COMMAND,IdStatisticalInference,0);
    KillTimer(nullptr,timer);
    out<<"analysis_step,"<<dialogStep<<std::endl;
    if(dialogStep!=3)return 12;
    // Exercise a fresh, unbound import through the actual Workspace command.
    SwitchWorkspace(true);
    const auto driver=SetTimer(nullptr,0,100,ProbeDialog);
    const auto revision=g_app.liveDocument.Revision();
    OpenDatasetManager(source.value);
    if(dialogStep!=4||g_app.liveDocument.Revision()!=revision||
        session.DatasetChart()->mapping.yColumnId!="column.4")return 19;
    out<<"cancel_unchanged,1"<<std::endl;
    const auto count=session.Datasets().OrderedIds().size();
    start=Clock::now();
    SendMessageW(g_dataWorkspace,WM_COMMAND,101,0);
    out<<"import_ms,"<<ms()<<std::endl;
    if(session.Datasets().OrderedIds().size()!=count+1)return 13;
    const auto id=session.Datasets().OrderedIds().back();
    const auto* record=session.Datasets().Resolve(id);
    if(!record||record->dataset.rows.size()!=100000||record->dataset.columns.size()!=12)return 14;
    dialogStep=1;
    OpenDatasetManager(id.value);
    KillTimer(nullptr,driver);
    if(dialogStep!=2||g_dataMode||session.DatasetBindings().mainChart!=id)return 15;
    auto linked=ResolveStandaloneDatasetPresentation();
    if(!linked||linked->series.size()!=1||linked->series[0].alignedValues.size()!=100000)return 16;
    for(size_t i=0;i<100000;++i){
        const auto& v=linked->series[0].alignedValues[i];
        const auto& row=session.Datasets().Resolve(id)->dataset.rows[i];
        if(v.sourceRowId!=row.stableId||v.value!=row.cells[3].IntegerValue())return 17;
    }
    out<<"mapped_rows,100000"<<std::endl;
    SwitchWorkspace(true);
    const auto prior=linked->series[0].alignedValues[0].value;
    const int replacement=prior==25?26:25;
    NMITEMACTIVATE click{};
    click.hdr.hwndFrom=GetDlgItem(g_dataWorkspace,114);
    click.hdr.idFrom=114;click.hdr.code=NM_DBLCLK;
    click.iItem=0;click.iSubItem=4;
    SendMessageW(g_dataWorkspace,WM_NOTIFY,114,reinterpret_cast<LPARAM>(&click));
    SetDlgItemTextW(g_dataWorkspace,128,std::to_wstring(replacement).c_str());
    for(int command:{129,108,109}){
        start=Clock::now();
        SendMessageW(g_dataWorkspace,WM_COMMAND,command,0);
        SwitchWorkspace(false);
        auto updated=ResolveStandaloneDatasetPresentation();
        if(!updated||updated->series[0].alignedValues[0].value!=(command==108?prior:replacement))return 18;
        out<<"apply_history_"<<command<<"_ms,"<<ms()<<std::endl;
        SwitchWorkspace(true);
    }
    SwitchWorkspace(false);
    for(int type:{2,0}){
        auto editor=CurrentState();editor.chartType=type;
        if(!g_app.outputSink.Present(editor))return 20;
        RequestPreviewPresentation(true);
        start=Clock::now();
        RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW|RDW_NOCHILDREN);
        if(!FinishProjection(window)||!g_app.previewBuild.IsReady()||PreviewState().chartType!=type)return 21;
        out<<"chart_"<<type<<"_ms,"<<ms()<<","<<g_app.backend.Profile().drawCalls<<std::endl;
    }
    SendMessageW(window,WM_COMMAND,IdShellData,0);
    dialogStep=5;
    const auto cancelDriver=SetTimer(nullptr,0,100,ProbeDialog);
    const auto beforeCancel=g_app.liveDocument.Revision();
    SendMessageW(g_dataWorkspace,WM_COMMAND,101,0);
    KillTimer(nullptr,cancelDriver);
    if(dialogStep!=6||g_app.liveDocument.Revision()!=beforeCancel)return 22;
    out<<"cancel_dialog_return_ms,"<<GetTickCount64()-cancelStart<<std::endl;
    SendMessageW(window,WM_COMMAND,IdShellVisualization,0);
    if(g_dataMode)return 23;
    auto& live=g_app.liveDocument;
    DatasetTableDraft removed(*session.Datasets().Resolve(id));
    if(!removed.RemoveColumn(3).Succeeded())return 24;
    if(!live.BeginTransaction("Probe removed binding").Succeeded())return 25;
    const auto invalid=live.PrepareTransaction([&](BasicSDocumentSnapshot& candidate,std::wstring& error){
        auto input=candidate.datasets.Capture(id);
        if(!input||!candidate.datasets.Replace(*input,removed.Dataset()).Succeeded())return false;
        candidate.singleChartDataset->dataset=removed.Dataset();
        return true;
    });
    if(!invalid.Succeeded())return 26;
    const auto rejected=live.CommitTransaction();
    live.CancelTransaction();
    if(rejected.Succeeded()||rejected.error.empty()||live.Revision()!=beforeCancel||
        session.Datasets().Resolve(id)->dataset.columns.at(3).id!="column.4")return 26;
    out<<"invalid_rejected,1"<<std::endl;
    probeProjectPath=std::filesystem::temp_directory_path()/
        ("BasicS-ui-probe-"+std::to_string(Clock::now().time_since_epoch().count())+".bspj");
    if(std::filesystem::exists(probeProjectPath))return 27;
    struct Cleanup{~Cleanup(){std::error_code ec;std::filesystem::remove(probeProjectPath,ec);}} cleanup;
    start=Clock::now();
    SendMessageW(window,WM_COMMAND,IdProjectSaveAs,0);
    if(!std::filesystem::exists(probeProjectPath))return 28;
    out<<"save_ms,"<<ms()<<std::endl;
    SendMessageW(window,WM_COMMAND,IdProjectNew,0);
    if(session.DatasetChart())return 29;
    start=Clock::now();
    SendMessageW(window,WM_COMMAND,IdProjectOpen,0);
    const auto reopened=ResolveStandaloneDatasetPresentation();
    if(!reopened||session.DatasetBindings().mainChart!=id||
        reopened->series[0].alignedValues.size()!=100000||
        reopened->series[0].alignedValues[0].value!=replacement)return 30;
    out<<"open_project_and_resolve_ms,"<<ms()<<std::endl;
    return 0;
}
