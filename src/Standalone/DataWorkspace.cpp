#define WIN32_LEAN_AND_MEAN
#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/DataWorkspace.h"
#include "Standalone/ScientificView.h"
#include "DatasetClipboard.h"
#include "DelimitedTextParser.h"
#include "Standalone/ImportDiagnostics.h"
#include "Application/EditorApplicationServices.h"
#include "Application/DataTaskExecutor.h"
#include "Application/PcaOutput.h"
#include "Standalone/KineticChart.h"
#include "Application/ResearchSnapshot.h"
#include "DatasetChartRecommendation.h"
#include "Standalone/ScientificLibrary.h"
#include "Application/PairAnalysis.h"
#include "Application/ScientificExperiment.h"
#include "Application/FormulaTransaction.h"
#include "ResearchInference.h"
#include "CoordinateQuery.h"
#include "Application/ChartProbe.h"
#include "VisibleRange.h"
#include "Application/RasterImageExport.h"
#include <commdlg.h>
#include <charconv>
#include <bit>
#include <sstream>
#include <iomanip>
#include "Application/DatasetTextCleanup.h"
#include "Standalone/StandaloneDatasetTableEditorDialog.h"
#include "Standalone/StandaloneDatasetManagerDialog.h"
#include "Standalone/StandaloneImportDialog.h"
#include "Standalone/StandaloneTransformationDialog.h"
#include "Standalone/DatasetManagerPresentation.h"
#include "DatasetInspection.h"
#include "DatasetStatistics.h"
#include "StatisticalEngine.h"
#include "DatasetPipelineWorkspace.h"
#include "Workflow/WorkflowWorkspaceUI.h"
#include "UIStrings.h"
#include <commctrl.h>
#include <commdlg.h>
#include <windowsx.h>
#include <array>
#include <climits>
#include <filesystem>
#include <cstring>
#include <map>
#include <charconv>
#include <tuple>

namespace Standalone
{
namespace
{
constexpr wchar_t kClass[]=L"BasicSPureDataWorkspace";
constexpr int OpenMath=490;
HWND activeWindow{};
enum:int{New=100,Import,Edit,Rename,Duplicate,Delete,Transform,Export,Undo,Redo,Save,Open,Manage,
    Explorer,Grid,Name,Inspector,Status,Copy,TrimText,ExplorerTitle,ExplorerSearch,
    DatasetTabs,InspectorTitle,EmptyTitle,EmptyNew,EmptyImport,ToolbarTitle,CellEditor,ApplyDraft,DiscardDraft,SetMissing,
    RunSummary,SummaryText,CancelTask,EmptyIcon,BindDataset,PasteGrid,SelectRows,ClearRows,TrimRows,ClearCells,FillCells,InvertCells,ExportCells,ReplaceCells,AbsoluteCells};
struct InspectorJob
{
    std::atomic<bool> done=false;
    std::atomic<unsigned> progress=0;
    std::stop_source stop;
    std::uint64_t epoch=0;
    std::uint64_t documentRevision=0;
    std::wstring output;
};
struct WorkspaceDraft
{
    explicit WorkspaceDraft(const Application::DatasetRecord& record):input(record),draft(record){}
    Application::DatasetReadSnapshot input;
    Application::DatasetTableDraft draft;
    bool dirty=false;
    std::shared_ptr<const int> version=std::make_shared<int>(0);
};
constexpr std::array<int,15> commands{New,Import,Edit,Rename,Duplicate,Delete,Transform,Export,Undo,Redo,Save,Open,Manage,Copy,TrimText};
struct CleanupJob
{
    explicit CleanupJob(Application::DatasetReadSnapshot value):input(std::move(value)){}
    Application::DatasetReadSnapshot input;
    Application::DatasetTextCleanupResult result;
    std::vector<std::size_t> rows;
    Application::GridSelection cells;
    int operation=TrimText;
    std::wstring clipboard;
    std::string find,replacement;
    std::stop_source stop;
    std::atomic<bool> done=false;
    std::atomic<unsigned> progress=0;
    std::uint64_t documentRevision=0;
};
struct TransformJob
{
 std::shared_ptr<Numerical::Cartesian::RunControl> evolution;
 std::optional<DataModel::TypedDataset> pendingDraft;
 std::shared_ptr<const int> draftVersion;
 Application::DatasetRegistry registry;Application::DatasetId output;
 std::uint64_t revision{};std::atomic<bool> done{false};std::stop_source stop;
 bool success=false;std::string error;
};
struct State
{
    Application::LiveDocumentController* live{};
    HWND window{},owner{},explorer{},grid{},name{},inspector{},status{};
    UINT save{},open{};
    std::function<void()> changed;
    std::function<void(std::string)> manage;
    Application::DatasetRegistry view; // read-only presentation snapshot
    std::optional<Application::DatasetId> selected;
    std::uint64_t revision{};
    bool ownsLifetime=false;
    std::shared_ptr<CleanupJob> cleanup;
    std::shared_ptr<TransformJob> transform;
    HWND search{},tabs{},empty{};
    int fitMode{};
    std::uint64_t fitRevision{};
    std::vector<std::string> fitFields;
    std::vector<Application::DatasetId> visibleIds;
    std::map<Application::DatasetId,WorkspaceDraft> drafts;
    HWND cellEditor{};
    int editRow=-1,editColumn=-1;
    int selectedColumn=0;
    int activeRow=-1,inspected=-1;
    Application::GridSelection cells,dragBase;
    bool dragging=false,toggle=false,rowMode=false,columnMode=false;
    int anchorRow=0,anchorCol=0,cursorCol=0;
    POINT pointer{};
    std::uint64_t selectionEpoch=0;
    std::shared_ptr<InspectorJob> summary;
    HWND summaryText{};
    bool edgeTimer=false;
    bool showingSelectionStatus=false,selectionQueued=false;
    int appliedLanguage=-1;
    COLORREF appliedBackground=CLR_INVALID;
    UINT appliedDpi=0;
    int appliedRowHeight=0;
};
const wchar_t* Tr(const wchar_t* en,const wchar_t* zh)
{return GetUILanguage()==UILanguage::TraditionalChinese?zh:en;}
std::wstring Wide(std::string_view text)
{
    if(text.empty())return {};
    const auto count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),int(text.size()),nullptr,0);
    std::wstring result(count,L'\0');
    if(count)MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),int(text.size()),result.data(),count);
    return result;
}
std::wstring ReadText(HWND control)
{std::wstring text(GetWindowTextLengthW(control)+1,L'\0');const int n=GetWindowTextW(control,text.data(),int(text.size()));text.resize(n);return text;}
int Scale(HWND window,int value)
{return Workflow::WorkspaceUI::Scale(value,GetDpiForWindow(window));}
void Message(State& state,const std::wstring& text){state.showingSelectionStatus=false;SetWindowTextW(state.status,text.c_str());}
const DataModel::TypedDataset* SelectedData(const State& state)
{
    if(!state.selected)return nullptr;
    const auto draft=state.drafts.find(*state.selected);
    if(draft!=state.drafts.end())return &draft->second.draft.Dataset();
    const auto* record=state.view.Resolve(*state.selected);return record?&record->dataset:nullptr;
}
std::string Utf8(const std::wstring& text)
{
    if(text.empty())return {};
    const int size=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.data(),int(text.size()),nullptr,0,nullptr,nullptr);
    if(!size)throw std::runtime_error("Invalid Unicode input");
    std::string result(size,'\0');WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.data(),int(text.size()),result.data(),size,nullptr,nullptr);return result;
}
void UpdateStatus(State& state)
{
    const auto* record=state.selected?state.view.Resolve(*state.selected):nullptr;
    const auto* data=SelectedData(state);
    if(!record || !data){Message(state,Tr(L"Ready | No Dataset selected",L"\u5c31\u7dd2 | \u672a\u9078\u53d6\u8cc7\u6599\u96c6"));return;}
    const auto draft=state.drafts.find(*state.selected);
    const bool dirty=draft!=state.drafts.end() && draft->second.dirty;
    // Queued selection notifications must retain the geometry row identity.
    std::wstring identity;
    if(state.cells.parts().size()==1){
        const auto& area=state.cells.parts().front();
        if(area.top>=0&&area.bottom==area.top+1&&size_t(area.top)<data->rows.size())
            identity=L" | ID "+std::to_wstring(data->rows[area.top].stableId)+L" · #"+std::to_wstring(area.top+1);
    }
    Message(state,record->displayName+identity+L" | "+std::to_wstring(data->rows.size())+L" x "+std::to_wstring(data->columns.size())+
        (!state.cells.empty()?Tr(L" | Cells: ",L" | 儲存格: ")+std::to_wstring(state.cells.count()):
        Tr(L" | Selected rows: ",L" | \u9078\u53d6\u5217: ")+std::to_wstring(ListView_GetSelectedCount(state.grid)))+
        Tr(L" | Revision ",L" | \u7248\u672c ")+std::to_wstring(record->revision)+(dirty?Tr(L" | Draft",L" | \u8349\u7a3f"):Tr(L" | Ready",L" | \u5c31\u7dd2")));
    state.showingSelectionStatus=true;
}
bool FinishCell(State& state,bool accept)
{
    if(state.editRow<0)return true;
    if(accept && state.selected)
    {
        auto& entry=state.drafts.at(*state.selected);
        const auto result=entry.draft.SetCell(std::size_t(state.editRow),std::size_t(state.editColumn),Utf8(ReadText(state.cellEditor)));
        if(!result.Succeeded()){Message(state,Wide(result.diagnostic));SetFocus(state.cellEditor);return false;}
        entry.version=std::make_shared<int>(0);
        entry.dirty=true;EnableWindow(GetDlgItem(state.window,ApplyDraft),TRUE);
        ++state.selectionEpoch;if(state.summary)state.summary->stop.request_stop();
        EnableWindow(GetDlgItem(state.window,DiscardDraft),TRUE);
        UpdateStatus(state);
    }
    state.editRow=state.editColumn=-1;ShowWindow(state.cellEditor,SW_HIDE);InvalidateRect(state.grid,nullptr,FALSE);return true;
}
LRESULT CALLBACK CellProcedure(HWND window,UINT message,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR data)
{
    auto* state=reinterpret_cast<State*>(data);
    if(message==WM_GETDLGCODE)return DLGC_WANTALLKEYS;
    if(message==WM_KEYDOWN && (wp==VK_RETURN || wp==VK_ESCAPE))
    {SendMessageW(state->window,WM_APP+71,wp==VK_RETURN,0);return 0;}
    return DefSubclassProc(window,message,wp,lp);
}
LRESULT CALLBACK TabsProcedure(HWND window,UINT message,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR)
{
    using namespace Workflow::WorkspaceUI;
    if(message==WM_ERASEBKGND)return 1;
    if(message==WM_PAINT)
    {
        PAINTSTRUCT paint{};const auto dc=BeginPaint(window,&paint);RECT client{};GetClientRect(window,&client);
        SetDCBrushColor(dc,Current::Background);FillRect(dc,&client,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        const auto old=SelectObject(dc,reinterpret_cast<HFONT>(SendMessageW(window,WM_GETFONT,0,0)));
        for(int index=0;index<TabCtrl_GetItemCount(window);++index)
        {
            RECT rect{};TabCtrl_GetItemRect(window,index,&rect);if(rect.right<0 || rect.left>client.right)continue;
            const bool selected=index==TabCtrl_GetCurSel(window);
            Native::DrawRoundedSurface(dc,rect,GetDpiForWindow(window),selected?Current::Selected:Current::Panel,
                selected?Current::Accent:Current::ControlBorder);
            wchar_t text[512]{};TCITEMW item{};item.mask=TCIF_TEXT;item.pszText=text;item.cchTextMax=512;SendMessageW(window,TCM_GETITEMW,index,reinterpret_cast<LPARAM>(&item));
            InflateRect(&rect,-8,0);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,Current::Text);
            DrawTextW(dc,text,-1,&rect,DT_SINGLELINE|DT_VCENTER|DT_CENTER|DT_END_ELLIPSIS);
        }
        SelectObject(dc,old);EndPaint(window,&paint);return 0;
    }
    return DefSubclassProc(window,message,wp,lp);
}
LRESULT CALLBACK SearchProcedure(HWND window,UINT message,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR)
{
    const auto result=DefSubclassProc(window,message,wp,lp);
    if(message==WM_PAINT && GetWindowTextLengthW(window)==0 && GetFocus()!=window) {
        const HDC dc=GetDC(window);if(dc){const int saved=SaveDC(dc);RECT rect{};GetClientRect(window,&rect);InflateRect(&rect,-Scale(window,8),0);
            SelectObject(dc,reinterpret_cast<HFONT>(SendMessageW(window,WM_GETFONT,0,0)));SetBkMode(dc,TRANSPARENT);
            SetTextColor(dc,Workflow::WorkspaceUI::Current::SecondaryText);
            DrawTextW(dc,Tr(L"Search datasets...",L"\u641c\u5c0b\u8cc7\u6599\u96c6..."),-1,&rect,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
            RestoreDC(dc,saved);ReleaseDC(window,dc);}
    }
    if(message==WM_SETFOCUS || message==WM_KILLFOCUS)InvalidateRect(window,nullptr,FALSE);
    return result;
}
void BeginCell(State& state,int row,int column)
{
    if(!FinishCell(state,true) || !state.selected || row<0 || column<1)return;
    const auto* record=state.view.Resolve(*state.selected);if(!record)return;
    auto& entry=state.drafts.try_emplace(*state.selected,*record).first->second;
    const auto& data=entry.draft.Dataset();
    if(std::size_t(row)>=data.rows.size() || std::size_t(column)>data.columns.size())return;
    const auto& cell=data.rows[std::size_t(row)].cells[std::size_t(column-1)];
    std::string value;
    if(cell.HasFiniteValue())
    {char text[64];const auto converted=std::to_chars(text,text+sizeof(text),cell.value,std::chars_format::general,std::numeric_limits<double>::max_digits10);if(converted.ec==std::errc{})value.assign(text,converted.ptr);}
    else if(cell.status==DataModel::DatasetCellStatus::Missing)value="";
    else if(cell.HasCategoryValue() || cell.status==DataModel::DatasetCellStatus::Invalid)value=cell.textValue;
    else value=DataModel::FormatDatasetCell(data.columns[column-1],cell);
    RECT rect{};ListView_GetSubItemRect(state.grid,row,column,LVIR_BOUNDS,&rect);
    MapWindowPoints(state.grid,state.window,reinterpret_cast<POINT*>(&rect),2);
    state.editRow=row;state.editColumn=column-1;
    SetWindowTextW(state.cellEditor,Wide(value).c_str());
    SetWindowPos(state.cellEditor,HWND_TOP,rect.left,rect.top,rect.right-rect.left,rect.bottom-rect.top,SWP_SHOWWINDOW);
    SetFocus(state.cellEditor);SendMessageW(state.cellEditor,EM_SETSEL,0,-1);
}
HWND Control(State& state,const wchar_t* kind,const wchar_t* text,DWORD style,int id)
{
    if(std::wcscmp(kind,L"BUTTON")==0)style=(style&~BS_TYPEMASK)|BS_OWNERDRAW;
    auto window=CreateWindowExW(0,kind,text,WS_CHILD|WS_VISIBLE|(std::wcscmp(kind,L"STATIC")==0?0:WS_TABSTOP)|style,
        0,0,1,1,state.window,reinterpret_cast<HMENU>(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
    SendMessageW(window,CCM_SETUNICODEFORMAT,TRUE,0);
    Workflow::WorkspaceUI::Native::ApplyControl(window);return window;
}
const wchar_t* TypeLabel(DataModel::DatasetValueType type)
{
    switch(type) {
    case DataModel::DatasetValueType::Numeric:return L"Float64";
    case DataModel::DatasetValueType::Int64:return L"Int64";
    case DataModel::DatasetValueType::Boolean:return L"Boolean";
    default:return nullptr;
    }
}
std::wstring TypeText(DataModel::DatasetValueType type)
{return TypeLabel(type)?TypeLabel(type):Wide(DataModel::DatasetValueTypeName(type));}
void PropertyRows(HWND control,const std::wstring& text)
{
    SetWindowTextW(control,text.c_str());
    SendMessageW(control,WM_SETREDRAW,FALSE,0);ListView_DeleteAllItems(control);
    int row=0;std::size_t start=0;
    while(start<text.size()) {
        const auto end=text.find(L'\n',start);auto line=text.substr(start,end==std::wstring::npos?end:end-start);
        if(!line.empty() && line.back()==L'\r')line.pop_back();
        if(!line.empty()) {
            const auto colon=line.find(L':');auto label=line.substr(0,colon);
            std::wstring value=colon==std::wstring::npos?L"":line.substr(colon+1);
            while(!value.empty() && value.front()==L' ')value.erase(value.begin());
            if(GetUILanguage()==UILanguage::TraditionalChinese) {
                const std::pair<const wchar_t*,const wchar_t*> labels[]={
                    {L"Select a column",L"\u9078\u53d6\u6b04\u4f4d\u5f8c\u57f7\u884c\u6458\u8981\u3002"},
                    {L"Not computed",L"\u5c1a\u672a\u8a08\u7b97\u76ee\u524d\u6b04\u4f4d\u7684\u7d71\u8a08\u6458\u8981\u3002"},
                    {L"Computing...",L"\u6b63\u5728\u8a08\u7b97\u7d71\u8a08\u6458\u8981\u2026"},
                    {L"Dataset Information",L"\u8cc7\u6599\u96c6\u8cc7\u8a0a"},{L"Dataset ID",L"\u8cc7\u6599\u96c6 ID"},{L"Revision",L"\u7248\u672c"},
                    {L"Rows",L"\u5217\u6578"},{L"Columns",L"\u6b04\u6578"},{L"Column Properties",L"\u6b04\u4f4d\u5c6c\u6027"},
                    {L"Name",L"\u540d\u7a31"},{L"Type",L"\u8cc7\u6599\u578b\u614b"},{L"Unit",L"\u55ae\u4f4d"},{L"Source",L"\u4f86\u6e90"},
                    {L"Provenance",L"\u8f49\u63db\u6b77\u7a0b"},{L"Missing",L"\u7f3a\u5931"},{L"Invalid",L"\u7121\u6548"},
                    {L"Count",L"\u6709\u6548\u7b46\u6578"},{L"Mean",L"\u5e73\u5747"},{L"Std. deviation",L"\u6a19\u6e96\u5dee"},
                    {L"Minimum",L"\u6700\u5c0f\u503c"},{L"Maximum",L"\u6700\u5927\u503c"},{L"Column ID",L"\u6b04\u4f4d ID"}};
                for(const auto& entry:labels)if(label==entry.first){label=entry.second;break;}
            }
            LVITEMW item{};item.mask=LVIF_TEXT;item.iItem=row;item.pszText=label.data();
            SendMessageW(control,LVM_INSERTITEMW,0,reinterpret_cast<LPARAM>(&item));
            item.iSubItem=1;item.pszText=value.data();SendMessageW(control,LVM_SETITEMTEXTW,row,reinterpret_cast<LPARAM>(&item));++row;
        }
        if(end==std::wstring::npos)break;start=end+1;
    }
    SendMessageW(control,WM_SETREDRAW,TRUE,0);InvalidateRect(control,nullptr,FALSE);
}
void Relocalize(State& state)
{
    const std::tuple<int,const wchar_t*,const wchar_t*> labels[]={
        {Import,L"Import",L"\u532f\u5165"},{Edit,L"Edit...",L"\u7de8\u8f2f\u2026"},{TrimText,L"Clean text",L"\u6e05\u7406\u6587\u5b57"},
        {Transform,L"Transform",L"\u8f49\u63db"},{Export,L"Export",L"\u532f\u51fa"},{ExplorerTitle,L"Datasets",L"\u8cc7\u6599\u96c6"},
        {InspectorTitle,L"Inspector",L"\u5c6c\u6027\u6aa2\u8996"},{RunSummary,L"Statistical Summary",L"\u7d71\u8a08\u6458\u8981"},
        {CancelTask,L"Cancel task",L"\u53d6\u6d88\u5de5\u4f5c"},{ApplyDraft,L"Apply draft",L"\u5957\u7528\u8349\u7a3f"},{DiscardDraft,L"Discard",L"\u6368\u68c4\u8349\u7a3f"},
        {EmptyNew,L"Create Dataset",L"\u5efa\u7acb\u8cc7\u6599\u96c6"},{EmptyImport,L"Import CSV / TSV",L"\u532f\u5165 CSV / TSV"},
        {EmptyTitle,L"Start with your research data\r\n\r\nCreate a Dataset or import CSV / TSV.\r\nCharts are optional; data stays in this project.",
         L"\u5efa\u7acb\u8cc7\u6599\u96c6\u6216\u532f\u5165 CSV / TSV\u3002\r\n\u4e0d\u9700\u5716\u8868\u5373\u53ef\u7ba1\u7406\u8cc7\u6599\u3002"}};
    for(const auto& [id,en,zh]:labels)SetWindowTextW(GetDlgItem(state.window,id),Tr(en,zh));
    SendMessageW(state.search,EM_SETCUEBANNER,FALSE,reinterpret_cast<LPARAM>(L""));
    PropertyRows(state.inspector,ReadText(state.inspector));PropertyRows(state.summaryText,ReadText(state.summaryText));
    if(state.showingSelectionStatus)UpdateStatus(state);
}
void InitPropertyList(HWND control)
{
    ListView_SetExtendedListViewStyle(control,LVS_EX_DOUBLEBUFFER|LVS_EX_FULLROWSELECT|LVS_EX_LABELTIP);
    for(int i=0;i<2;++i){LVCOLUMNW column{};column.mask=LVCF_WIDTH;column.cx=100;SendMessageW(control,LVM_INSERTCOLUMNW,i,reinterpret_cast<LPARAM>(&column));}
}
enum { FitTitle=4580,FitTime,FitX,FitResponse,FitY,FitApply,FitCancel,FitToFlow,FitOnly,FitLive };
void CloseFit(State& s){
    if(!s.fitMode)return;
    s.fitMode=0;
    s.fitFields.clear();
    for(int id=FitTitle;id<=FitLive;++id)ShowWindow(GetDlgItem(s.window,id),SW_HIDE);
    for(HWND h:{s.inspector,s.summaryText,GetDlgItem(s.window,RunSummary)})ShowWindow(h,SW_SHOWNA);
}
void Layout(State& state)
{
    RECT client{};GetClientRect(state.window,&client);
    const int margin=Scale(state.window,12),gap=Scale(state.window,8);
    const int panelInset=Scale(state.window,Workflow::WorkspaceUI::Metrics.spacingLarge);
    const int row=Scale(state.window,Workflow::WorkspaceUI::Current::metrics.controlHeight);
    const int left=(std::min)(Scale(state.window,230),int(client.right)/4);
    const int right=(std::min)(Scale(state.window,270),int(client.right)/3);
    const int bottom=(std::max)(margin,int(client.bottom)-margin-row-gap);
    const int inspectorX=int(client.right)-margin-right;
    const int centerX=margin+left+gap,centerWidth=(std::max)(0,inspectorX-centerX-gap);
    MoveWindow(GetDlgItem(state.window,ExplorerTitle),margin+panelInset,margin,(std::max)(0,left-row-gap-panelInset),row,FALSE);
    MoveWindow(GetDlgItem(state.window,New),margin+left-row,margin,row,row,FALSE);
    MoveWindow(state.search,margin,margin+row+gap,left,row,FALSE);
    const int explorerTop=margin+2*(row+gap);
    SendMessageW(state.explorer,LB_SETITEMHEIGHT,0,Scale(state.window,Workflow::WorkspaceUI::Current::metrics.rowHeight+8));
    MoveWindow(state.explorer,margin,explorerTop,left,(std::max)(0,bottom-explorerTop),FALSE);
    constexpr std::array<int,6> toolbar{Import,Edit,TrimText,Transform,OpenMath,Export};
    if(auto pane=GetDlgItem(state.window,491))
        MoveWindow(pane,0,0,client.right,client.bottom,TRUE);
    const int columns=(std::max)(1,(centerWidth+gap)/(Scale(state.window,112)+gap));
    const int button=(std::max)(0,(centerWidth-gap*(columns-1))/columns);
    for(std::size_t i=0;i<toolbar.size();++i)MoveWindow(GetDlgItem(state.window,toolbar[i]),
        centerX+int(i%columns)*(button+gap),margin+int(i/columns)*(row+gap),button,row,FALSE);
    const int tabsTop=margin+int((toolbar.size()+columns-1)/columns)*(row+gap);
    MoveWindow(state.tabs,centerX,tabsTop,centerWidth,row+gap,FALSE);
    const int gridTop=tabsTop+row+gap*2;
    MoveWindow(state.grid,centerX,gridTop,centerWidth,(std::max)(0,bottom-gridTop),FALSE);
    MoveWindow(GetDlgItem(state.window,InspectorTitle),inspectorX+panelInset,margin,(std::max)(0,right-2*panelInset),row,FALSE);
    MoveWindow(state.name,inspectorX+panelInset,margin+row+gap,(std::max)(0,right-2*panelInset),row,FALSE);
    const int inspectorHeight=(std::max)(0,(bottom-explorerTop)/2);
    MoveWindow(state.inspector,inspectorX+panelInset,explorerTop,(std::max)(0,right-2*panelInset),inspectorHeight,FALSE);
    for(HWND properties:{state.inspector,state.summaryText}) {
        ListView_SetColumnWidth(properties,0,Scale(state.window,105));
        ListView_SetColumnWidth(properties,1,(std::max)(Scale(state.window,80),right-2*panelInset-Scale(state.window,125)));
    }
    if(state.fitMode){
        int pitch=(std::min)(row+gap,(std::max)(row,(bottom-explorerTop)/10));
        for(int id=FitTitle;id<=FitLive;++id)
            MoveWindow(GetDlgItem(state.window,id),inspectorX+panelInset,explorerTop+(id-FitTitle)*pitch,
                (std::max)(1,right-2*panelInset),id==FitX||id==FitY?8*row:row,TRUE);
    }
    const int summaryTop=explorerTop+inspectorHeight+gap;
    MoveWindow(GetDlgItem(state.window,RunSummary),inspectorX+panelInset,summaryTop,(std::max)(0,right-2*panelInset),row,FALSE);
    MoveWindow(state.summaryText,inspectorX+panelInset,summaryTop+row+gap,(std::max)(0,right-2*panelInset),(std::max)(0,bottom-summaryTop-row-gap),FALSE);
    const int emptyTop=gridTop+(std::max)(0,(bottom-gridTop)/3);
    MoveWindow(GetDlgItem(state.window,EmptyIcon),centerX+centerWidth/2-Scale(state.window,16),
        emptyTop-Scale(state.window,44),Scale(state.window,32),Scale(state.window,32),FALSE);
    MoveWindow(state.empty,centerX+gap,emptyTop,(std::max)(0,centerWidth-gap*2),Scale(state.window,100),FALSE);
    MoveWindow(GetDlgItem(state.window,EmptyNew),centerX+gap,emptyTop+Scale(state.window,110),
        (std::max)(0,(centerWidth-gap*3)/2),row,FALSE);
    MoveWindow(GetDlgItem(state.window,EmptyImport),centerX+gap*2+(std::max)(0,(centerWidth-gap*3)/2),
        emptyTop+Scale(state.window,110),(std::max)(0,(centerWidth-gap*3)/2),row,FALSE);
    const int action=Scale(state.window,90);
    MoveWindow(state.status,margin,int(client.bottom)-margin-row,(std::max)(0,int(client.right)-2*margin-3*(action+gap)),row,FALSE);
    MoveWindow(GetDlgItem(state.window,CancelTask),int(client.right)-margin-3*action-2*gap,int(client.bottom)-margin-row,action,row,FALSE);
    MoveWindow(GetDlgItem(state.window,ApplyDraft),int(client.right)-margin-2*action-gap,int(client.bottom)-margin-row,action,row,FALSE);
    MoveWindow(GetDlgItem(state.window,DiscardDraft),int(client.right)-margin-action,int(client.bottom)-margin-row,action,row,FALSE);
    if(state.editRow>=0)
    {
        RECT cell{};ListView_GetSubItemRect(state.grid,state.editRow,state.editColumn+1,LVIR_BOUNDS,&cell);
        MapWindowPoints(state.grid,state.window,reinterpret_cast<POINT*>(&cell),2);
        SetWindowPos(state.cellEditor,HWND_TOP,cell.left,cell.top,cell.right-cell.left,cell.bottom-cell.top,SWP_NOACTIVATE);
    }
    RedrawWindow(state.window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_NOERASE);
}
void AppendEvidence(std::wstring& detail,const Application::DatasetRecord* record)
{
    if(record){
        auto info=ScientificData::Models::evidence(*record);
        if(!info.reference.kind.empty()){
            detail+=L"\r\nSchema hint: "+Wide(info.reference.kind)+L"\r\nSource: Unconfirmed";
            detail+=L"\r\n"+Wide(info.reference.mappingVersion);
            for(auto& warning:info.reference.warnings)detail+=L"\r\n⚠ "+Wide(warning);
            for(auto& [role,id]:info.reference.roles)detail+=L"\r\n"+Wide(role)+L": "+(id.empty()?L"Ambiguous":Wide(id));
            detail+=Tr(L"\r\nPermit: Not proof of efficacy\r\nStrength: Not plasma concentration\r\nPayment: Not retail price\r\nReports: Not incidence\r\nSimulation: Not clinical prediction",
                       L"\r\n許可證: 不等於療效證明\r\n製劑含量: 不等於血中濃度\r\n給付價: 不等於零售價\r\n通報: 不等於發生率\r\n模擬: 不等於臨床預測");
        }
        if(!info.model.empty())detail+=L"\r\n"+Wide(info.model)+L" · "+Wide(info.limitations);
        detail+=Tr(L"\r\nUpdated / Privacy review: Unknown",L"\r\n更新日期／隱私審查：未確認");
        detail+=L"\r\nLicense: "+Wide(info.licenseReview)+
            Tr(L"\r\nSource: Unconfirmed · content not independently verified",L"\r\n來源: 未確認 · 內容未獨立驗證");
    }
}
std::wstring ResultInfo(const Application::DatasetRegistry& db,const Application::DatasetRecord& record){
    auto ref=Application::SnapshotHistory::describe(record);
    if(ref.method.empty())return {};
    auto state=Application::SnapshotHistory::status(db,record,ref);
    const wchar_t* labels[]={Tr(L"Unverified",L"待確認"),Tr(L"Source matches",L"來源版本相符"),
        Tr(L"Historical · source changed",L"歷史結果 · 來源變更"),Tr(L"Missing source",L"來源已遺失"),Tr(L"Edited result",L"結果已編輯"),
        Tr(L"Dependency cycle",L"來源循環相依"),Tr(L"Historical · upstream changed",L"歷史結果 · 上游已變更")};
    return Wide(ref.method)+L" · "+(ref.live?L"Live":L"Fixed")+L"\r\n"+Wide(ref.source.value)+L" @ "+
        std::to_wstring(ref.revision)+L"\r\n"+labels[int(state)];
}
void PopulateGrid(State& state)
{
    CloseFit(state);
    if(state.dragging){state.dragging=false;KillTimer(state.grid,91);if(GetCapture()==state.grid)ReleaseCapture();}
    state.cells.clear();state.dragBase.clear();state.cursorCol=0;
    state.activeRow=-1;state.inspected=-1;
    ++state.selectionEpoch;if(state.summary)state.summary->stop.request_stop();
    PropertyRows(state.summaryText,L"Select a column");
    ListView_SetBkColor(state.grid,Workflow::WorkspaceUI::Current::Input);
    ListView_SetTextBkColor(state.grid,Workflow::WorkspaceUI::Current::Input);
    ListView_SetTextColor(state.grid,Workflow::WorkspaceUI::Current::Text);
    ListView_SetItemCountEx(state.grid,0,LVSICF_NOSCROLL);
    while(ListView_DeleteColumn(state.grid,0)){}
    const auto* record=state.selected?state.view.Resolve(*state.selected):nullptr;
    const auto* selectedData=SelectedData(state);
    const bool dirty=state.selected && state.drafts.contains(*state.selected) && state.drafts.at(*state.selected).dirty;
    EnableWindow(GetDlgItem(state.window,ApplyDraft),dirty);EnableWindow(GetDlgItem(state.window,DiscardDraft),dirty);
    const bool populated=record!=nullptr;
    const bool editingMath=GetDlgItem(state.window,491)!=nullptr;
    ShowWindow(state.grid,populated&&!editingMath?SW_SHOW:SW_HIDE);
    for(HWND control:{state.empty,GetDlgItem(state.window,EmptyIcon),GetDlgItem(state.window,EmptyNew),GetDlgItem(state.window,EmptyImport)})ShowWindow(control,populated||editingMath?SW_HIDE:SW_SHOW);
    for(int id:{Edit,TrimText,Transform,Export,Copy,Rename,Duplicate,Delete,RunSummary})EnableWindow(GetDlgItem(state.window,id),populated);
    if(!record){SetWindowTextW(state.name,L"");PropertyRows(state.inspector,Tr(L"No selection\r\n\r\nChoose or import a Dataset to inspect its properties.",L"\u5c1a\u672a\u9078\u53d6\u8cc7\u6599\u96c6\u3002\r\n\u5efa\u7acb\u6216\u532f\u5165\u8cc7\u6599\u4ee5\u958b\u59cb\u3002"));Message(state,Tr(L"Ready | No Dataset selected",L"\u5c31\u7dd2 | \u672a\u9078\u53d6\u8cc7\u6599\u96c6"));return;}
    LVCOLUMNW column{};column.mask=LVCF_TEXT|LVCF_WIDTH;
    column.pszText=const_cast<wchar_t*>(L"Row ID");column.cx=Scale(state.window,90);
    SendMessageW(state.grid,LVM_INSERTCOLUMNW,0,reinterpret_cast<LPARAM>(&column));
    for(std::size_t i=0;i<selectedData->columns.size();++i)
    {
        const auto& metadata=selectedData->columns[i];
        auto label=Wide(metadata.displayName)+L" ["+TypeText(metadata.valueType)+L"]";
        column.pszText=label.data();column.cx=Scale(state.window,150);
        SendMessageW(state.grid,LVM_INSERTCOLUMNW,i+1,reinterpret_cast<LPARAM>(&column));
    }
    ListView_SetItemCountEx(state.grid,int((std::min)(selectedData->rows.size(),std::size_t(INT_MAX))),LVSICF_NOSCROLL);
    SetWindowTextW(state.name,record->displayName.c_str());
    auto details=L"Dataset Information\r\nDataset ID: "+Wide(record->id.value)+L"\r\nRevision: "+std::to_wstring(record->revision)+
        L"\r\nRows: "+std::to_wstring(record->dataset.rows.size())+L"\r\nColumns: "+std::to_wstring(record->dataset.columns.size())+
        L"\r\nSource: "+Wide(record->dataset.sourceId);
    if(auto info=ResultInfo(state.view,*record);!info.empty())details+=L"\r\n"+info;
    AppendEvidence(details,record);
    PropertyRows(state.inspector,details.c_str());
    UpdateStatus(state);
}
void FilterExplorer(State& state)
{
    const auto query=ReadText(state.search);state.visibleIds.clear();SendMessageW(state.explorer,LB_RESETCONTENT,0,0);
    for(const auto& id:state.view.OrderedIds())
    {
        const auto* record=state.view.Resolve(id);
        if(!query.empty() && record->displayName.find(query)==std::wstring::npos)continue;
        const auto label=record->displayName+L"  ("+std::to_wstring(record->dataset.rows.size())+L" x "+
            std::to_wstring(record->dataset.columns.size())+L")"+
            (record->dataset.origin==DataModel::DatasetOrigin::Derived?L" [Derived]":L"");
        SendMessageW(state.explorer,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
        if(state.selected==id)SendMessageW(state.explorer,LB_SETCURSEL,state.visibleIds.size(),0);
        state.visibleIds.push_back(id);
    }
}
void Refresh(State& state)
{
    std::erase_if(state.drafts,[&](const auto& item){return !item.second.dirty && !(state.editRow>=0 && state.selected==item.first);});
    const auto refreshBegin=ImportDiagnostics::Clock::now();
    if(state.revision!=state.live->Revision()){
        if(auto cached=GetDlgItem(state.window,492))DestroyWindow(cached);
        if(auto active=GetDlgItem(state.window,491))PostMessageW(active,WM_APP+74,0,0);
    }
    auto snapshot=state.live->Capture();state.view=std::move(snapshot.datasets);state.revision=state.live->Revision();
    const auto ids=state.view.OrderedIds();
    state.selected=DatasetManagerPresentation::ResolveSelection(ids,state.selected,state.view.ActiveId());
    FilterExplorer(state);TabCtrl_DeleteAllItems(state.tabs);
    const HDC tabDc=GetDC(state.tabs);const auto tabFont=SelectObject(tabDc,reinterpret_cast<HFONT>(SendMessageW(state.tabs,WM_GETFONT,0,0)));
    int tabWidth=Scale(state.window,90);
    for(const auto& id:ids){const auto* record=state.view.Resolve(id);SIZE extent{};
        GetTextExtentPoint32W(tabDc,record->displayName.data(),int(record->displayName.size()),&extent);
        tabWidth=(std::max)(tabWidth,int(extent.cx)+Scale(state.window,32));}
    SelectObject(tabDc,tabFont);ReleaseDC(state.tabs,tabDc);
    TabCtrl_SetItemSize(state.tabs,(std::min)(tabWidth,Scale(state.window,240)),Scale(state.window,Workflow::WorkspaceUI::Current::metrics.controlHeight));
    for(std::size_t i=0;i<ids.size();++i)
    {
        const auto* record=state.view.Resolve(ids[i]);
        TCITEMW tab{};tab.mask=TCIF_TEXT;tab.pszText=const_cast<wchar_t*>(record->displayName.c_str());
        SendMessageW(state.tabs,TCM_INSERTITEMW,i,reinterpret_cast<LPARAM>(&tab));
        if(state.selected==ids[i])TabCtrl_SetCurSel(state.tabs,int(i));
    }
    PopulateGrid(state);
    ImportDiagnostics::Record("workspace_snapshot_and_ui_refresh",refreshBegin);
}
bool Commit(State& state,const std::string& label,const Application::LiveDocumentController::Prepare& prepare)
{
    const auto transactionBegin=ImportDiagnostics::Clock::now();
    const auto selection=state.selected;
    const auto begun=state.live->BeginTransaction(label);
    if(!begun.Succeeded()){Message(state,begun.error);return false;}
    try
    {
        const auto prepared=state.live->PrepareTransaction([&](auto& candidate,std::wstring& error)
        {
            if(!prepare(candidate,error))return false;
            if(candidate.datasetBindings.mainChart && candidate.singleChartDataset)
            {
                const auto* record=candidate.datasets.Resolve(*candidate.datasetBindings.mainChart);
                if(!record){error=L"Main chart Dataset binding is unresolved.";return false;}
                candidate.singleChartDataset->dataset=record->dataset;
            }
            return true;
        });
        if(!prepared.Succeeded()){state.live->CancelTransaction();state.selected=selection;Message(state,prepared.error);return false;}
        const auto committed=state.live->CommitTransaction();
        if(!committed.Succeeded()){state.live->CancelTransaction();state.selected=selection;Message(state,committed.error);return false;}
    }
    catch(...){state.live->CancelTransaction();state.selected=selection;throw;}
    if(state.changed)state.changed();ImportDiagnostics::Record("registry_transaction_and_history",transactionBegin);Refresh(state);return true;
}
Application::DatasetId NextId(const Application::DatasetRegistry& registry)
{
    for(std::size_t i=1;;++i){Application::DatasetId id{"dataset.workspace."+std::to_string(i)};if(!registry.Resolve(id))return id;}
}
bool Accept(const Application::DatasetRegistryResult& result,std::wstring& error)
{error=Wide(result.diagnostic);return result.Succeeded() || result.status==Application::DatasetRegistryStatus::NoChange;}
void FinishCleanup(State& state)
{
    if(!state.cleanup || !state.cleanup->done.load(std::memory_order_acquire))return;
    KillTimer(state.window,1);
    if(!IsWindowVisible(state.window))return; // retain bounded candidate for review on return
    auto job=std::move(state.cleanup);
    EnableWindow(GetDlgItem(state.window,CancelTask),state.summary!=nullptr || state.transform!=nullptr);
    SetWindowTextW(GetDlgItem(state.window,TrimText),Tr(L"Trim text",L"\u6e05\u7406\u6587\u5b57"));
    if(job->stop.stop_requested() || job->result.cancelled){Message(state,Tr(L"Text cleanup cancelled; data unchanged.",L"\u6587\u5b57\u6e05\u7406\u5df2\u53d6\u6d88\uff0c\u8cc7\u6599\u672a\u8b8a\u66f4\u3002"));return;}
    if(!job->result.diagnostic.empty()){Message(state,Wide(job->result.diagnostic));return;}
    if(job->documentRevision!=state.live->Revision() ||
        std::any_of(state.drafts.begin(),state.drafts.end(),[](const auto& entry){return entry.second.dirty;}))
    {Message(state,Tr(L"Document changed; cleanup candidate was discarded. Run again on the current data.",L"\u6587\u4ef6\u6216\u8349\u7a3f\u5df2\u8b8a\u66f4\uff0c\u5df2\u6368\u68c4\u6e05\u7406\u7d50\u679c\uff0c\u8acb\u91cd\u65b0\u57f7\u884c\u3002"));return;}
    if(!job->result.modifiedCells){Message(state,Tr(L"No cells changed.",L"沒有儲存格變更。"));return;}
    if(!state.selected||*state.selected!=job->input.Id()||(!job->cells.empty()&&state.cells.parts()!=job->cells.parts())){Message(state,L"Dataset changed. Discarded.");return;}
    const auto question=std::wstring(job->operation==ClearCells?Tr(L"Set missing",L"設為缺失"):
        job->operation==FillCells?Tr(L"Fill from upper left",L"以左上角填值"):
        job->operation==ReplaceCells?Tr(L"Replace exact values",L"取代完全相符的值"):
        job->operation==AbsoluteCells?Tr(L"Convert to absolute values",L"轉換為絕對值"):
        job->operation==PasteGrid?Tr(L"Paste (empty and <missing> become missing)",L"貼上（空白及 <missing> 設為缺失）"):
        Tr(L"Trim text",L"清理文字"))+L" · "+std::to_wstring(job->result.modifiedCells)+Tr(L" cells. Apply?",L" 格。套用？");
    if(MessageBoxW(state.owner,question.c_str(),Tr(L"Preview",L"預覽"),MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)
    {Message(state,Tr(L"Cleanup candidate discarded; data unchanged.",L"\u5df2\u6368\u68c4\u6e05\u7406\u7d50\u679c\uff0c\u8cc7\u6599\u672a\u8b8a\u66f4\u3002"));return;}
    if(job->documentRevision!=state.live->Revision()||job->stop.stop_requested()){Message(state,L"Data changed. Retry.");return;}
    Commit(state,"Batch edit Dataset",[&](auto& candidate,std::wstring& error)
        {return Accept(candidate.datasets.Replace(job->input,std::move(job->result.dataset)),error);});
}
std::vector<std::size_t> SelectedIndices(HWND grid)
{
    const auto count=ListView_GetSelectedCount(grid);
    std::vector<std::size_t> result;
    result.reserve(count);
    if(count==UINT(ListView_GetItemCount(grid))){
        for(UINT i=0;i<count;++i)result.push_back(i);
    }else{
        for(int i=ListView_GetNextItem(grid,-1,LVNI_SELECTED);i>=0;i=ListView_GetNextItem(grid,i,LVNI_SELECTED))
            result.push_back(std::size_t(i));
    }
    return result;
}
// Modal, selection-scoped input only. Parsing and the second confirmation
// use the same typed candidate path as the other range operations.
INT_PTR CALLBACK ReplaceDialog(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    using namespace Workflow::WorkspaceUI;
    if(msg==WM_INITDIALOG){
        SetWindowLongPtrW(h,DWLP_USER,lp);
        SetWindowTextW(h,Tr(L"Exact cell values · same type",L"完全相符的儲存格值 · 同型別"));
        auto add=[&](int id,const wchar_t* cls,const wchar_t* text,int x,int y,int width,DWORD style){
            RECT r{x,y,x+width,y+16};MapDialogRect(h,&r);
            auto c=CreateWindowExW(0,cls,text,WS_VISIBLE|WS_CHILD|style,r.left,r.top,r.right-r.left,r.bottom-r.top,
                h,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
            if(c)Native::ApplyControl(c);return c;
        };
        add(10,L"STATIC",Tr(L"Find",L"尋找"),6,8,70,SS_CENTERIMAGE);
        add(11,L"STATIC",Tr(L"Replace with",L"取代為"),6,30,70,SS_CENTERIMAGE);
        for(int i=0;i<2;++i){
            auto c=add(20+i,L"EDIT",L"",78,8+22*i,166,WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL);
            if(!c){EndDialog(h,IDCANCEL);return TRUE;}
            SendMessageW(c,EM_SETLIMITTEXT,4096,0);
        }
        add(IDOK,L"BUTTON",Tr(L"Preview",L"預覽"),102,54,68,WS_TABSTOP|BS_DEFPUSHBUTTON);
        add(IDCANCEL,L"BUTTON",Tr(L"Cancel",L"取消"),176,54,68,WS_TABSTOP);
        SetFocus(GetDlgItem(h,20));return FALSE;
    }
    if(msg==WM_COMMAND && LOWORD(wp)==IDOK){
        auto job=reinterpret_cast<CleanupJob*>(GetWindowLongPtrW(h,DWLP_USER));
        try{
            job->find=Utf8(ReadText(GetDlgItem(h,20)));
            job->replacement=Utf8(ReadText(GetDlgItem(h,21)));
            EndDialog(h,IDOK);
        }catch(...){EndDialog(h,IDCANCEL);}
        return TRUE;
    }
    if(msg==WM_CLOSE || (msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){EndDialog(h,IDCANCEL);return TRUE;}
    if(msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORDLG){
        auto dc=reinterpret_cast<HDC>(wp);
        auto color=msg==WM_CTLCOLOREDIT?Current::Input:Current::Panel;
        SetBkColor(dc,color);SetTextColor(dc,Current::Text);SetDCBrushColor(dc,color);
        return INT_PTR(GetStockObject(DC_BRUSH));
    }
    return FALSE;
}
void StartCleanup(State& state,bool selectedOnly,int operation=TrimText)
{
    if(state.cleanup)
    {
        if(state.cleanup->done.load(std::memory_order_acquire))FinishCleanup(state);
        else {state.cleanup->stop.request_stop();Message(state,Tr(L"Cancelling text cleanup...",L"\u6b63\u5728\u53d6\u6d88\u6587\u5b57\u6e05\u7406\u2026"));}
        return;
    }
    if(!state.selected)return;
    const auto* record=state.view.Resolve(*state.selected);if(!record)return;
    const auto& pipelines=state.view.Pipelines();
    if(std::any_of(pipelines.begin(),pipelines.end(),[&](const auto& entry){
        return entry.second.outputDatasetId==*state.selected;
    })){
        Message(state,Tr(L"Read-only transformation. Duplicate this dataset, then select cells on the copy.",
                         L"轉換結果為唯讀。請先複製資料集，再於副本選取儲存格。"));return;
    }
    if(!record->analysis.empty()||Research::HasFormula(record->dataset)){
        Message(state,Tr(L"Duplicate the result or use the formula editor first.",L"請先複製分析結果或使用公式編輯器。"));return;
    }
    if(state.revision!=state.live->Revision()||state.transform){Message(state,L"Busy or stale data. Refresh and retry.");return;}
    constexpr std::uint64_t budget=256ULL*1024*1024;
    const auto perRow=sizeof(DataModel::DatasetRow)+record->dataset.columns.size()*sizeof(DataModel::DatasetCell)+128ULL;
    if(!selectedOnly && record->dataset.rows.size()>budget/perRow){Message(state,Tr(L"Text cleanup exceeds the task memory budget.",L"\u6587\u5b57\u6e05\u7406\u8d85\u51fa\u5de5\u4f5c\u8a18\u61b6\u9ad4\u9810\u7b97\u3002"));return;}
    MEMORYSTATUSEX memory{sizeof(memory)};GlobalMemoryStatusEx(&memory);
    if(memory.ullAvailPhys<512ULL*1024*1024){Message(state,Tr(L"Insufficient available memory for text cleanup.",L"\u53ef\u7528\u8a18\u61b6\u9ad4\u4e0d\u8db3\uff0c\u7121\u6cd5\u6e05\u7406\u6587\u5b57\u3002"));return;}
    auto job=std::make_shared<CleanupJob>(*state.view.Capture(*state.selected));
    job->operation=operation;
    if(selectedOnly&&!state.cells.empty()){
        job->cells=state.cells;
        if(operation==ReplaceCells){
            struct alignas(4) Template {DLGTEMPLATE dialog;WORD menu,cls,title;} t{};
            t.dialog.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
            t.dialog.cx=250;t.dialog.cy=78;
            const auto revision=state.live->Revision();
            if(DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,state.owner,ReplaceDialog,LPARAM(job.get()))!=IDOK)return;
            if(revision!=state.live->Revision()||job->cells.parts()!=state.cells.parts()||
               state.selected!=job->input.Id()){Message(state,L"Selection expired.");return;}
        }
        if((operation==FillCells||operation==PasteGrid)&&job->cells.parts().size()!=1){
            Message(state,Tr(L"Select one rectangle for fill or paste.",L"填值或貼上請選取單一矩形。"));return;
        }
        if(operation==PasteGrid){
            if(job->cells.count()>1200000){Message(state,L"Paste exceeds the selection budget.");return;}
            if(OpenClipboard(state.window)){
                HANDLE data=GetClipboardData(CF_UNICODETEXT);
                SIZE_T bytes=data?GlobalSize(data):0;
                if(bytes&&bytes<=32*1024*1024){
                    if(auto text=static_cast<const wchar_t*>(GlobalLock(data))){
                        auto n=wcsnlen_s(text,bytes/sizeof(wchar_t));
                        if(n<bytes/sizeof(wchar_t))job->clipboard.assign(text,n);
                        GlobalUnlock(data);
                    }
                }
                CloseClipboard();
            }
            if(job->clipboard.empty()){Message(state,L"Clipboard unavailable, empty or exceeds budget.");return;}
        }
    }else if(selectedOnly){
        if(operation!=TrimRows){Message(state,L"Select cells first.");return;}
        job->rows=SelectedIndices(state.grid);
        if(job->rows.empty()){Message(state,Tr(L"Select rows first.",L"\u8acb\u5148\u9078\u53d6\u5217"));return;}
    }
    job->documentRevision=state.live->Revision();
    const bool submitted=Application::SharedDataTaskExecutor().Submit([job](std::stop_token stopping)
    {
        try
        {
            if(job->operation==PasteGrid){
                const auto area=job->cells.parts().front();
                DataImport::ParseControl ctrl;
                ctrl.cancelled=[&]{return stopping.stop_requested()||job->stop.stop_requested();};
                auto parsed=DataImport::ParseDelimitedText(Utf8(job->clipboard),DataImport::DelimiterMode::Tab,{},&ctrl);
                const auto& rows=parsed.table.rows;
                if(!parsed.Succeeded()||rows.size()!=size_t(area.bottom-area.top)||
                    std::any_of(rows.begin(),rows.end(),[&](const auto& row){return row.size()!=size_t(area.right-area.left);}))
                    job->result.diagnostic="TSV dimensions must exactly match the selected rectangle.";
                else{
                    Application::DatasetTableDraft draft({job->input.Id(),L"Paste",job->input.Revision(),job->input.Dataset(),{}});
                    auto edited=draft.PasteCells(area.top,area.left,rows,true,job->stop.get_token());
                    if(!edited.Succeeded())job->result.diagnostic=edited.diagnostic;
                    else{job->result.dataset=draft.Dataset();job->result.modifiedCells=job->cells.count();}
                }
                job->result.cancelled=ctrl.cancelled();
            }else job->result=Application::TrimDatasetText(job->input.Dataset(),
                [&]{return stopping.stop_requested() || job->stop.stop_requested();},
                [&](std::size_t count,std::size_t total){job->progress.store(total?unsigned(count*100/total):100);},256u*1024*1024,job->rows.empty()?nullptr:&job->rows,
                job->cells.empty()?nullptr:&job->cells,
                job->operation==ReplaceCells?Application::SelectionEdit::ReplaceExact:
                job->operation==AbsoluteCells?Application::SelectionEdit::Absolute:
                job->operation==ClearCells?Application::SelectionEdit::Clear:
                job->operation==FillCells?Application::SelectionEdit::FillFromTopLeft:Application::SelectionEdit::Trim,job->find,job->replacement);
        }
        catch(const std::exception& error){job->result.diagnostic=error.what();}
        catch(...){job->result.diagnostic="Text cleanup failed.";}
        job->done.store(true,std::memory_order_release);
    },budget,Application::DataTaskExecutor::Priority::Background);
    if(!submitted){Message(state,Tr(L"Background task queue or memory budget is full.",L"\u80cc\u666f\u4f47\u5217\u6216\u8a18\u61b6\u9ad4\u9810\u7b97\u5df2\u6eff\u3002"));return;}
    state.cleanup=std::move(job);SetWindowTextW(GetDlgItem(state.window,TrimText),Tr(L"Cancel cleanup",L"\u53d6\u6d88\u6e05\u7406"));
    EnableWindow(GetDlgItem(state.window,CancelTask),TRUE);
    SetTimer(state.window,1,50,nullptr);Message(state,Tr(L"Preparing text cleanup in background...",L"\u6b63\u5728\u80cc\u666f\u6e96\u5099\u6587\u5b57\u6e05\u7406\u2026"));
}
void UpdateColumnInspector(State& state,int column)
{
    const auto* data=SelectedData(state);if(!data || data->columns.empty())return;
    state.selectedColumn=(std::clamp)(column,0,int(data->columns.size()-1));
    ++state.selectionEpoch;if(state.summary)state.summary->stop.request_stop();
    state.inspected=state.selectedColumn;
    const auto& field=data->columns[std::size_t(state.selectedColumn)];
    const auto* record=state.selected?state.view.Resolve(*state.selected):nullptr;
    std::wstring detail=L"Dataset Information\r\nRevision: "+std::to_wstring(record?record->revision:0)+L"\r\nName: "+(record?record->displayName:L"\u2014")+
        L"\r\nRows: "+std::to_wstring(data->rows.size())+L"\r\nColumns: "+std::to_wstring(data->columns.size())+
        L"\r\nColumn Properties\r\nName: "+Wide(field.displayName)+L"\r\nType: "+
        TypeText(field.valueType)+L"\r\nUnit: "+(field.unit?Wide(*field.unit):L"\u2014")+
        L"\r\nMissing: "+Tr(L"Run summary",L"\u8a08\u7b97\u6458\u8981\u5f8c\u986f\u793a")+L"\r\nInvalid: "+Tr(L"Run summary",L"\u8a08\u7b97\u6458\u8981\u5f8c\u986f\u793a")+L"\r\nColumn ID: "+Wide(field.id)+L"\r\n\r\nSource: "+Wide(data->sourceId)+L"\r\nProvenance:";
    for(const auto& entry:data->lineage)detail+=L"\r\n"+Wide(entry.sourceDatasetId)+L" / "+Wide(entry.transformationId);
    AppendEvidence(detail,record);
    PropertyRows(state.inspector,detail.c_str());
    PropertyRows(state.summaryText,L"Not computed");
}
void StartInspectorSummary(State& state)
{
    if(state.summary && !state.summary->done.load()){state.summary->stop.request_stop();return;}
    const auto* data=SelectedData(state);if(!data || !state.selected || data->columns.empty())return;
    const auto column=std::size_t((std::clamp)(state.selectedColumn,0,int(data->columns.size()-1)));
    const auto perRow=sizeof(DataModel::DatasetRow)+data->columns.size()*sizeof(DataModel::DatasetCell)+64ULL;
    constexpr std::uint64_t budget=512ULL*1024*1024;
    MEMORYSTATUSEX memory{sizeof(memory)};GlobalMemoryStatusEx(&memory);
    if(data->rows.size()>budget/perRow || memory.ullAvailPhys<budget){Message(state,Tr(L"Insufficient summary memory budget.",L"\u7d71\u8a08\u6458\u8981\u8a18\u61b6\u9ad4\u9810\u7b97\u4e0d\u8db3\u3002"));return;}
    const auto* record=state.view.Resolve(*state.selected);if(!record)return;
    Application::DatasetReadSnapshot input({record->id,record->displayName,record->revision,*data,{}});
    auto job=std::make_shared<InspectorJob>();job->epoch=state.selectionEpoch;job->documentRevision=state.live->Revision();
    const bool accepted=Application::SharedDataTaskExecutor().Submit([job,input=std::move(input),column](std::stop_token stopping)
    {
        try
        {
            const auto cancel=[&]{return stopping.stop_requested() || job->stop.stop_requested();};
            const auto& source=input.Dataset();const auto type=source.columns[column].valueType;
            if(type==DataModel::DatasetValueType::Numeric || type==DataModel::DatasetValueType::Int64)
            {
                DataModel::StatisticsExecutionControl execution{cancel,[&](std::size_t done,std::size_t total)
                    {job->progress.store(total?unsigned(done*100/total):100);}};
                const auto result=DataModel::ComputeDescriptiveStatistics(source,source.columns[column].id,
                    {0.25,0.5,0.75},DataModel::MissingValuePolicy::Exclude,nullptr,&execution);
                const auto number=[](double value){char text[64];const auto r=std::to_chars(text,text+sizeof(text),value,
                    std::chars_format::general,std::numeric_limits<double>::max_digits10);return r.ec==std::errc{}?Wide(std::string_view(text,r.ptr)):L"undefined";};
                job->output=L"Count: "+std::to_wstring(result.validCount)+L"\r\nMissing: "+std::to_wstring(result.missingCount)+
                    L"\r\nInvalid: "+std::to_wstring(result.invalidCount)+L"\r\nNon-finite: "+std::to_wstring(result.nonFiniteCount);
                if(result.IsReady())job->output+=L"\r\nMean: "+number(result.mean)+L"\r\nStd. deviation: "+
                    (result.sampleStandardDeviation?number(*result.sampleStandardDeviation):L"undefined")+
                    L"\r\nMinimum: "+number(result.minimum)+L"\r\nMaximum: "+number(result.maximum);
                else job->output+=L"\r\n"+Wide(result.diagnostic);
            }
            else
            {
                std::size_t valid=0,missing=0,invalid=0,other=0;
                for(std::size_t row=0;row<source.rows.size();++row)
                {
                    if(cancel())break;
                    switch(source.rows[row].cells[column].status)
                    {case DataModel::DatasetCellStatus::Finite:++valid;break;case DataModel::DatasetCellStatus::Missing:++missing;break;
                     case DataModel::DatasetCellStatus::Invalid:++invalid;break;default:++other;}
                    if(row%256==0)job->progress.store(unsigned((row+1)*100/source.rows.size()));
                }
                job->output=L"Count: "+std::to_wstring(valid)+L"\r\nMissing: "+std::to_wstring(missing)+L"\r\nInvalid: "+
                    std::to_wstring(invalid)+L"\r\nOther states: "+std::to_wstring(other)+L"\r\nNumeric summaries do not apply to this type.";
            }
            auto quality=ScientificData::Models::audit(source,cancel);
            if(quality.scanned)job->output+=L"\r\nDataset quality\r\nDuplicate rows: "+std::to_wstring(quality.duplicateRows)+
                L"\r\nMissing cells: "+std::to_wstring(quality.missing)+L"\r\nInvalid/nonfinite: "+std::to_wstring(quality.invalid);
            else job->output+=L"\r\nDataset quality: Not scanned (250k cell limit)";
            if(cancel())job->output=L"Cancelled; no result published.";
        }
        catch(const std::exception& error){job->output=Wide(error.what());}
        catch(...){job->output=L"Summary failed.";}
        job->done.store(true,std::memory_order_release);
    },data->rows.size()*perRow,Application::DataTaskExecutor::Priority::Interactive);
    if(!accepted){Message(state,Tr(L"Summary queue or memory budget is full.",L"\u7d71\u8a08\u6458\u8981\u4f47\u5217\u6216\u8a18\u61b6\u9ad4\u9810\u7b97\u5df2\u6eff\u3002"));return;}
    state.summary=std::move(job);EnableWindow(GetDlgItem(state.window,CancelTask),TRUE);
    PropertyRows(state.summaryText,L"Computing...");SetTimer(state.window,2,50,nullptr);
}
#include "GridSelection.inl"
#include "ResearchPad.inl"
#include "ScientificPlot.inl"
struct ModelChoice {
    const Application::DatasetRecord* source;
    ScientificData::Models::EnzymeBinding binding;
    bool competitive,restored=false,stale=false,confirmFilter=false;
};
INT_PTR CALLBACK ModelDialog(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    using namespace Workflow::WorkspaceUI;
    using namespace ScientificData::Models;
    if(msg==WM_INITDIALOG)SetWindowLongPtrW(h,DWLP_USER,lp);
    auto p=reinterpret_cast<ModelChoice*>(GetWindowLongPtrW(h,DWLP_USER));
    if(!p)return FALSE;
    try{
        auto& r=*p->source;
        auto& cols=r.dataset.columns;
        if(msg==WM_INITDIALOG){
            SetWindowTextW(h,p->competitive?Tr(L"Competitive inhibition",L"競爭性抑制"):L"Michaelis–Menten");
            auto add=[&](int id,const wchar_t* cls,const wchar_t* title,int x,int y,int w,int height,DWORD flags=0){
                RECT rect{x,y,x+w,y+height};MapDialogRect(h,&rect);
                auto control=CreateWindowExW(0,cls,title,WS_VISIBLE|WS_CHILD|flags,rect.left,rect.top,
                    rect.right-rect.left,rect.bottom-rect.top,h,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
                if(!control)throw std::runtime_error("Control");
                Native::ApplyControl(control);return control;
            };
            auto title=r.displayName+L"  @"+std::to_wstring(r.revision)+L"   ·   n = "+std::to_wstring(r.dataset.rows.size());
            add(10,L"STATIC",title.c_str(),10,7,340,15,SS_NOPREFIX|SS_ENDELLIPSIS);
            const wchar_t* roles[]={Tr(L"Substrate (S)",L"受質濃度 (S)"),Tr(L"Velocity (v)",L"反應速率 (v)"),
                p->competitive?Tr(L"Inhibitor (I)",L"抑制劑濃度 (I)"):Tr(L"Inhibitor (I)",L"抑制劑 (I)")};
            for(int k=0;k<3;k++){
                int y=26+25*k;
                add(11+k,L"STATIC",roles[k],10,y,92,16,SS_CENTERIMAGE);
                auto box=add(20+k,L"COMBOBOX",L"",106,y,244,134,CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP);
                int selected=0;
                auto item=[&](const std::wstring& text,int index){
                    auto n=SendMessageW(box,CB_ADDSTRING,0,LPARAM(text.c_str()));
                    if(n<0||SendMessageW(box,CB_SETITEMDATA,n,index)==CB_ERR)throw std::runtime_error("List");
                    return int(n);
                };
                item(Tr(L"Choose column…",L"請選擇欄位…"),-1);
                if(k==2&&!p->competitive){
                    int all=item(Tr(L"No filter · use all rows",L"不篩選，使用全部資料列"),-2);
                    // Never infer an optional filter. If the source looks inhibited,
                    // require a deliberate choice before pooling levels.
                    if(!p->confirmFilter&&!p->stale&&p->binding.ids[k].empty())selected=all;
                }
                for(int j=0;j<int(cols.size());j++){
                    auto& c=cols[j];if(!modelNumeric(c))continue;
                    auto text=Wide(c.displayName)+(c.valueType==DataModel::DatasetValueType::Int64?L" · Int64":L" · Float64");
                    auto unit=modelUnit(c);if(!unit.empty())text+=L" · "+Wide(unit);
                    int n=item(text+L"  ["+Wide(c.id)+L"]",j);
                    if(c.id==p->binding.ids[k])selected=n;
                }
                if(!selected&&!p->binding.ids[k].empty())p->stale=true;
                SendMessageW(box,CB_SETCURSEL,selected,0);
            }
            add(14,L"STATIC",p->competitive?Tr(L"All rows. Match S and I units. Missing or invalid values stop the run.",L"使用全部資料列。S 與 I 濃度單位須一致；缺失或無效值將中止運算。"):
                Tr(L"Choose I for I = 0 only. Without a filter, all rows are used. Do not pool inhibitor levels.",L"指定 I 時只使用 I＝0 的資料列。不篩選會使用全部資料，請勿混合不同抑制劑濃度。"),10,103,340,27);
            add(23,L"BUTTON",p->competitive?Tr(L"Predict · independent enzymes, competing ligands (no fit)",L"機制預測 · 獨立酵素、互斥競爭（不擬合）"):
                Tr(L"Compare apparent Km and Vmax at each I instead of filtering",L"依 I 分組比較表觀 Km、Vmax，取代 I＝0 篩選"),10,126,340,15,WS_TABSTOP|BS_AUTOCHECKBOX);
            bool advanced=p->binding.groups||!p->binding.spec.empty();
            CheckDlgButton(h,23,advanced?BST_CHECKED:BST_UNCHECKED);
            if(p->competitive){
                add(25,L"STATIC",Tr(L"One enzyme per line: dose S:Km:Vmax … | I:Ki …   Use column IDs for extra S or I. Same product, units and reference dose.",L"每行一種酵素：相對量 S:Km:Vmax … | I:Ki …　額外 S、I 請用欄位 ID。限共同產物、單位及參考酵素量。"),10,143,340,21);
                auto spec=add(24,L"EDIT",Wide(p->binding.spec).c_str(),10,164,340,28,WS_TABSTOP|WS_BORDER|ES_MULTILINE|WS_VSCROLL|ES_AUTOVSCROLL|ES_WANTRETURN);
                SendMessageW(spec,EM_SETLIMITTEXT,2048,0);EnableWindow(spec,advanced);
            }
            int y=p->competitive?194:144;
            add(15,L"STATIC",p->stale?Tr(L"Source or column changed. Map again.",L"來源或原本指定的欄位已變更，請重新選擇。"):
                p->restored?Tr(L"Saved mapping · confirm before running",L"已還原欄位對應，請確認後執行。"):
                Tr(L"Confirm numeric columns and units. Grid selection is ignored.",L"請確認數值欄位與單位。分析不採用表格選取範圍。"),10,y,340,38,SS_NOPREFIX);
            add(IDOK,L"BUTTON",Tr(L"Run",L"確認執行"),183,y+43,86,18,WS_TABSTOP|BS_DEFPUSHBUTTON);
            add(IDCANCEL,L"BUTTON",Tr(L"Cancel",L"取消"),276,y+43,74,18,WS_TABSTOP);
            SetFocus(GetDlgItem(h,20));return FALSE;
        }
        if(msg==WM_COMMAND&&GetDlgItem(h,15)&&
           ((LOWORD(wp)==24&&HIWORD(wp)==EN_CHANGE)||
            (LOWORD(wp)>=20&&LOWORD(wp)<=22&&HIWORD(wp)==CBN_SELCHANGE)||LOWORD(wp)==23))
            SetDlgItemTextW(h,15,Tr(L"Review columns, units and parameters before running.",L"執行前請核對欄位、單位與參數。"));
        if(msg==WM_COMMAND&&LOWORD(wp)==23){
            EnableWindow(GetDlgItem(h,24),IsDlgButtonChecked(h,23)==BST_CHECKED);return TRUE;
        }
        if(msg==WM_COMMAND&&LOWORD(wp)==IDOK){
            auto b=p->binding;
            bool advanced=IsDlgButtonChecked(h,23)==BST_CHECKED;
            b.groups=advanced&&!p->competitive;
            b.spec=advanced&&p->competitive?Utf8(ReadText(GetDlgItem(h,24))):"";
            if(advanced&&p->competitive&&b.spec.empty()){
                SetDlgItemTextW(h,15,Tr(L"Enter enzyme parameters.",L"請輸入酵素參數。"));return TRUE;
            }
            for(int k=0;k<3;k++){
                auto c=GetDlgItem(h,20+k);
                auto index=SendMessageW(c,CB_GETITEMDATA,SendMessageW(c,CB_GETCURSEL,0,0),0);
                if(index<0&&!(index==-2&&k==2&&!p->competitive)){
                    auto hint=k==0?Tr(L"Select a substrate column (S).",L"尚未指定受質濃度欄位（S），請選擇資料欄位。"):
                              k==1?Tr(L"Select a velocity column (v).",L"請指定反應速率欄位（v）。"):
                              Tr(L"Select inhibitor (I) or an available filter option.",L"請指定抑制劑欄位（I）或選擇可用的篩選方式。");
                    auto detail=std::wstring(hint)+(p->competitive?L" [MM.Competitive / ":L" [MM / ")+Wide(r.id.value)+L"]";
                    SetDlgItemTextW(h,15,detail.c_str());SetFocus(c);return TRUE;
                }
                b.ids[k]=index<0?"":cols.at(size_t(index)).id;
            }
            enzymeInput(r,p->competitive,b);
            p->binding=std::move(b);EndDialog(h,IDOK);return TRUE;
        }
        if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){EndDialog(h,IDCANCEL);return TRUE;}
        if(msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLORDLG||msg==WM_CTLCOLOREDIT)
            return ReplaceDialog(h,msg,wp,lp);
    }catch(const std::exception& e){
        if(msg==WM_INITDIALOG)EndDialog(h,IDCANCEL);
        else SetDlgItemTextW(h,15,Wide(e.what()).c_str());
        return TRUE;
    }
    return FALSE;
}
#include "PhaseBinding.inl"
#include "ExperimentDialog.inl"
HMENU ModelMenu(State* state,UINT flags)
{
    auto science=CreatePopupMenu();
    if(!science)return nullptr;
    auto source=state->selected?state->view.Resolve(*state->selected):nullptr;
    if(!source)flags|=MF_GRAYED;
    else{
        auto name=source->displayName;
        for(auto& ch:name)if(ch==L'&'||ch<L' ')ch=L' ';
        auto title=Tr(L"Data · ",L"資料 · ")+name+L"  @"+std::to_wstring(source->revision);
        AppendMenuW(science,MF_GRAYED,0,title.c_str());
    }
    AppendMenuW(science,MF_GRAYED,0,Tr(L"Confirm columns and sample → new snapshot",L"確認欄位與樣本 → 新快照"));
    AppendMenuW(science,flags,530,Tr(L"Browse scientific tools...",L"瀏覽科學工具庫..."));
    AppendMenuW(science,flags,529,Tr(L"Phase diagram · T / P...",L"相圖 · 溫度／壓力..."));
    AppendMenuW(science,flags,520,L"Michaelis–Menten · S, v");
    AppendMenuW(science,flags,521,Tr(L"Competitive inhibition · S, v, I",L"競爭性抑制 · S, v, I"));
    AppendMenuW(science,MF_GRAYED,0,L"Research / Educational Simulation Only");
    AppendMenuW(science,MF_GRAYED,0,L"Dose_mg, V_L, CL_L_s, End_s, Step_s");
    AppendMenuW(science,MF_GRAYED,0,Tr(L"Hours: use _h instead of _s throughout · output in seconds",L"小時輸入：全部 _s 改用 _h，輸出為秒"));
    AppendMenuW(science,flags,522,Tr(L"PK · IV bolus",L"PK · 靜脈快速給藥"));
    AppendMenuW(science,flags,523,Tr(L"PK · Oral (+ ka_s, F)",L"PK · 口服 (+ ka_s, F)"));
    AppendMenuW(science,MF_SEPARATOR,0,nullptr);
    AppendMenuW(science,flags,524,Tr(L"Ternary XY · A+B+C = 1",L"三元座標 · A+B+C = 1"));
    AppendMenuW(science,flags,525,Tr(L"Ternary XY · Normalize A, B, C",L"三元座標 · 正規化 A、B、C"));
    if(source&&CanPlotModel(*state)&&source->dataset.lineage.front().transformationId.starts_with("Signal.Spectrum."))
        AppendMenuW(science,flags,531,Tr(L"Export PSD (PNG)...",L"匯出功率譜密度圖 (PNG)..."));
    AppendMenuW(science,flags|(CanPlotModel(*state)?0:MF_GRAYED),526,Tr(L"Export model snapshot (PNG)...",L"匯出模型快照圖 (PNG)..."));
    if(CanPlotModel(*state)&&state->view.Resolve(*state->selected)->dataset.lineage.front().transformationId.starts_with("Ternary."))
        AppendMenuW(science,flags,527,Tr(L"Export ternary line in row order (PNG)...",L"\u4e09\u5143\u5716\u4f9d\u5217\u9806\u5e8f\u9023\u7dda (PNG)..."));
    return science;
}
void Command(State& state,int command)
{
    if(command!=DiscardDraft && !FinishCell(state,true))return;
    std::optional<ScientificData::Calculus::ExperimentSpec> experimentTask;
    std::optional<ScientificData::Models::PairBinding> pairTask;
    std::vector<std::string> frameIds;
    if(command==585||command==586||command>=FitApply&&command<=FitLive){
        using namespace ScientificData::Models;
        if(command==FitCancel){CloseFit(state);SetFocus(state.grid);return;}
        auto r=state.selected?state.view.Resolve(*state.selected):nullptr;
        if(!r||state.live->Revision()!=state.revision||state.transform||state.cleanup||
           (command>=FitApply&&(!state.fitMode||state.fitRevision!=state.revision))){
            CloseFit(state);
            Message(state,Tr(L"Select a current dataset after pending changes finish.",L"請待變更完成，再選取最新資料集。"));return;
        }
        if(command<FitApply){
            CloseFit(state);
            for(auto& col:r->dataset.columns)if(modelNumeric(col))state.fitFields.push_back(col.id);
            if(state.fitFields.size()<2){
                state.fitFields.clear();Message(state,Tr(L"Need two numeric columns.",L"需要兩個數值欄位。"));return;
            }
            state.fitMode=command;state.fitRevision=state.revision;
            for(HWND h:{state.inspector,state.summaryText,GetDlgItem(state.window,RunSummary)})ShowWindow(h,SW_HIDE);
            const wchar_t* captions[]={command==585?Tr(L"Compare models",L"比較模型"):Tr(L"Local RMSE grid",L"局部 RMSE 熱圖"),
                Tr(L"Increasing time (s)",L"遞增時間（秒）"),L"",Tr(L"Positive response",L"反應值（正數）"),L"",
                Tr(L"Create dataset",L"建立結果資料集"),Tr(L"Cancel",L"取消"),
                Tr(L"+ Workflow · fixed copy",L"＋ 工作流 · 固定快照"),
                Tr(L"+ Exponential fit · fixed",L"＋ 指數配適 · 固定快照"),Tr(L"+ Workflow · live source",L"＋ 工作流 · 即時來源")};
            for(int id=FitTitle;id<=FitLive;++id){
                bool combo=id==FitX||id==FitY;
                auto h=GetDlgItem(state.window,id);
                if(!h)h=Control(state,combo?L"COMBOBOX":id>=FitApply?L"BUTTON":L"STATIC",L"",
                    combo?CBS_DROPDOWNLIST|WS_VSCROLL:id>=FitApply?0:SS_NOPREFIX,id);
                SetWindowTextW(h,captions[id-FitTitle]);
                if(combo){
                    SendMessageW(h,CB_RESETCONTENT,0,0);
                    for(auto& col:r->dataset.columns)if(modelNumeric(col)){
                        auto text=Wide(col.displayName)+L" · "+Wide(col.id);
                        auto index=SendMessageW(h,CB_ADDSTRING,0,LPARAM(text.c_str()));
                        if(index<0){CloseFit(state);return;}
                    }
                    SendMessageW(h,CB_SETDROPPEDWIDTH,Scale(state.window,320),0);
                }
                ShowWindow(h,SW_SHOWNA);
            }
            Layout(state);SetFocus(GetDlgItem(state.window,FitX));
            Message(state,command==585?Tr(L"Linear vs exponential · same rows, unweighted",L"線性與指數模型 · 相同樣本，未加權"):
                Tr(L"A exp(r Δt) · local 25 × 25 grid only",L"A exp(r Δt) · 只比較局部 25 × 25 格點"));return;
        }
        auto x=size_t(SendDlgItemMessageW(state.window,FitX,CB_GETCURSEL,0,0));
        auto y=size_t(SendDlgItemMessageW(state.window,FitY,CB_GETCURSEL,0,0));
        if(x>=state.fitFields.size()||y>=state.fitFields.size()||x==y){
            Message(state,Tr(L"Select two different fields.",L"請選擇兩個不同欄位。"));return;
        }
        if(command==FitLive||command==FitToFlow||command==FitOnly){
            const auto action=command==FitOnly?StudyAction::Fit:
                state.fitMode==585?StudyAction::Compare:StudyAction::Grid;
            if(AddWorkflowStudy(*r,action,state.fitFields[x],state.fitFields[y],command==FitLive))CloseFit(state);
            else Message(state,Tr(L"Check revision or size (grid 32k, fit 131072 rows, fixed 1M cells).",L"請檢查版本及上限（掃描 32,000、配適 131072 列，固定 100 萬格）。"));
            return;
        }
        command=state.fitMode;
        pairTask=PairBinding{command==585?PairTool::CompareResponse:PairTool::ErrorGrid,state.fitFields[x],state.fitFields[y]};
        CloseFit(state);SetFocus(state.grid);
    }
    if(command==579){
        using namespace DataModel;
        auto r=state.selected?state.view.Resolve(*state.selected):nullptr;
        if(!r||state.revision!=state.live->Revision()||state.drafts.contains(*state.selected)){
            Message(state,Tr(L"Select a saved dataset without pending edits.",L"請選擇無待處理編輯的已存資料。"));return;}
        ScientificLibrary::Picker view{GetUILanguage()==UILanguage::TraditionalChinese,{}};
        view.caption=Tr(L"Compatibility · saved dataset",L"圖表相容性 · 已保存資料");view.accept=Tr(L"Close",L"關閉");
        const wchar_t* names[]={L"Bar · 長條",L"Line · 折線",L"Scatter · 散點",L"Pie · 圓餅",L"Rose · 玫瑰",L"Box · 盒鬚",L"Heatmap · 熱圖",L"Normal · 常態",L"KDE · 核密度",L"Histogram · 直方",L"Grouped bar · 分組",L"Stacked bar · 堆疊",L"Violin · 小提琴",L"Density · 密度",L"ECDF · 累積分布",L"Scatter matrix · 散點矩陣",L"Parallel · 平行座標"};
        const wchar_t* roles[]={L"X",L"Y",L"Value",L"Category",L"Group",L"Series",L"Time",L"Label",L"Facet",L"Matrix"};
        const wchar_t* grade[]={Tr(L"Direct",L"直接"),Tr(L"Map fields",L"待映射"),Tr(L"Transform",L"需轉換"),Tr(L"Incompatible",L"不適用")};
        auto rec=RecommendCharts(r->dataset);
        for(auto& req:ChartRequirementCatalog()){
            auto it=std::find_if(rec.begin(),rec.end(),[&](auto& q){return q.chart==req.chart;});
            std::wstring detail=r->displayName+L" · "+std::to_wstring(r->dataset.rows.size())+Tr(L" source rows",L" 來源列");
            for(auto& field:req.variables){
                detail+=field.optional?L"\r\n+ ":L"\r\n* ";detail+=roles[size_t(field.role)];
                if(it!=rec.end()&&!field.optional)for(auto& binding:it->suggestedMappings)
                    if(binding.role==field.role)for(auto& col:r->dataset.columns)if(binding.columnId==col.id)
                        detail+=L" → "+Wide(col.displayName)+L" "+Wide(col.unit.value_or(""));
            }
            if(it!=rec.end())detail+=L"\r\n"+Wide(it->explanation);
            detail+=Tr(L"\r\n* required   + optional (none). Check valid rows after mapping.",L"\r\n* 必填   + 選填（無）。映射後核對有效列。");
            view.items.push_back({100+int(req.chart),it==rec.end()?Tr(L"Planned",L"規劃中"):grade[int(it->compatibility)],names[size_t(req.chart)],detail,L""});
        }
        using namespace ScientificData::Models;
        auto scientific=[&](ResearchShape shape,const wchar_t* name,const wchar_t* roles,const wchar_t* limits){
            auto check=checkResearchShape(r->dataset,shape);
            std::wstring info=r->displayName+L" · r"+std::to_wstring(r->revision)+L"\r\n"+roles+L"\r\n"+limits;
            if(check==MappingCheck::Rows)info+=Tr(L"\r\nUnsupported row count.",L"\r\n列數不符。");
            if(check==MappingCheck::Columns)info+=Tr(L"\r\nNot enough numeric columns.",L"\r\n數值欄位不足。");
            if(check==MappingCheck::Units)info+=Tr(L"\r\nNo pair with matching units.",L"\r\n沒有相同單位的兩欄。");
            info+=Tr(L"\r\nSchema only. Confirm roles, units and valid rows. Numeric / Int64 candidates:",
                     L"\r\n僅檢查結構。請確認角色、單位及有效列。數值／Int64 候選欄位：");
            size_t shown=0;
            for(const auto& col:r->dataset.columns)if(modelNumeric(col)){
                if(++shown>8){info+=L" …";break;}
                info+=L"\r\n"+Wide(col.displayName.empty()?col.id:col.displayName)+L" ["+Wide(col.unit.value_or("?"))+L"]";
            }
            view.items.push_back({200+int(shape),check==MappingCheck::Confirm?grade[1]:grade[3],name,info,L""});
        };
        if(!Scientific3D::SupportsDataset(*r))
            view.items.push_back({200,grade[3],L"3D XYZ · 三維散點",
                Tr(L"Use the source dataset. This analysis is not an XYZ input.",L"請使用來源資料集，此分析結果不支援 XYZ 輸入。"),L""});
        else if(!r->analysis.empty())
            view.items.push_back({200,grade[1],L"3D PCA · 主成分",
                Tr(L"Uses PCA scores. Check source revision and available components.",L"使用主成分分數。請確認來源版本與可用成分。"),L""});
        else scientific(ResearchShape::XYZ,L"3D XYZ · 三維散點",L"X *   Y *   Z *",
            Tr(L"Confirm coordinate units and frame. Check excluded points.",L"確認座標單位與座標系，核對排除點數。"));
        scientific(ResearchShape::Grid,L"Grid frames · 動態格場",L"X *   Y *   Time *   Value *",
            Tr(L"8–131072 rows. Complete uniform square grid, 2–60 times, unique keys.",L"8–131072 列。完整等距方格，2–60 個時間點，時空鍵不可重複。"));
        scientific(ResearchShape::Wave,L"Wave frames · 波形",L"X *   Time *   Value *",
            Tr(L"4–131072 rows. Same X positions at 2–60 times.",L"4–131072 列。2–60 個時間點使用相同的 X 位置。"));
        scientific(ResearchShape::StaticGrid,L"Static grid · 靜態格場",L"X *   Y *   Value *",
            Tr(L"4–131072 rows. Complete uniform square grid.",L"4–131072 列。完整等距方格。"));
        scientific(ResearchShape::Time,L"Time series · 單系列",L"Time *   Y *",
            Tr(L"2–131072 rows. Ascending numeric time with nonzero span.",L"2–131072 列。數值時間遞增，跨度不可為零。"));
        scientific(ResearchShape::DualTime,L"Dual time · 雙系列",L"Time *   Y1 *   Y2 *",
            Tr(L"2–131072 rows. Ascending time, same Y units. Verify unknown units.",L"2–131072 列。時間遞增，兩數值系列同單位。未知單位須人工核對。"));
        view.open(state.owner);return;
    }
    std::optional<Application::DatasetId> replaySource;
    if(command==576||command==577||command==578){
        namespace R=Application::SnapshotHistory;
        auto epoch=state.revision;
        auto selected=state.selected;
        if(!selected||epoch!=state.live->Revision()||state.transform||state.cleanup||
            std::any_of(state.drafts.begin(),state.drafts.end(),[](auto& row){return row.second.dirty;})){
            Message(state,Tr(L"Select a saved dataset and finish edits first.",L"請先選取已保存資料並完成編輯。"));return;
        }
        bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
        ScientificLibrary::Picker list{zh,{}};
        if(command==576){
            list.caption=Tr(L"Research results · fixed and live",L"研究結果 · 固定與連動");
            list.accept=Tr(L"View",L"查看");
            std::vector<Application::DatasetId> ids;
            for(auto& id:state.view.OrderedIds()){
                auto r=state.view.Resolve(id);if(!r)continue;
                if(r->analysis.empty()&&r->dataset.origin!=DataModel::DatasetOrigin::Derived&&r->dataset.lineage.empty())continue;
                auto info=ResultInfo(state.view,*r);
                if(info.empty())info=Tr(L"Unverified lineage",L"來源待確認");
                info+=L"\r\n"+Wide(id.value)+L" · "+std::to_wstring(r->dataset.rows.size())+Tr(L" rows",L" 列");
                list.items.push_back({100+int(ids.size()),r->analysis.empty()?Tr(L"Derived",L"衍生資料"):Tr(L"Statistics",L"統計"),
                    r->displayName,info,L""});ids.push_back(id);
            }
            if(ids.empty()){Message(state,Tr(L"No results yet.",L"目前沒有結果。"));return;}
            int k=list.open(state.owner);
            if(k>=100&&size_t(k-100)<ids.size()&&epoch==state.live->Revision()&&state.selected==selected){
                state.selected=ids[k-100];Refresh(state);
            }
            return;
        }
        auto result=state.view.Resolve(*selected);if(!result)return;
        auto ref=R::describe(*result);
        auto source=state.view.Resolve(ref.source);
        if(!source||source==result){Message(state,Tr(L"Cannot identify the original source.",L"無法確認原始來源。"));return;}
        if(command==577){state.selected=source->id;Refresh(state);return;}
        auto freshness=R::status(state.view,*result,ref);
        if(freshness!=R::State::Current&&freshness!=R::State::Changed){
            Message(state,Tr(L"Check upstream history and rebuild the source first.",L"請檢查上游歷史，先重建來源。"));return;
        }
        if(!ref.replay||result->revision!=1||!ref.revision){
            Message(state,Tr(L"Reopen the original method and confirm its parameters.",L"請返回原方法確認參數並重新執行。"));return;
        }
        const auto prompt=ResultInfo(state.view,*result)+L"\r\n"+source->displayName+L" @ "+std::to_wstring(source->revision)+
            Tr(L"\r\nCreate a new snapshot from this version using the same column IDs?",L"\r\n使用相同欄位識別，從此版本另建結果？");
        replaySource=source->id;
        if(MessageBoxW(state.owner,prompt.c_str(),L"Basic_S",MB_OKCANCEL|MB_DEFBUTTON2)!=IDOK||
            epoch!=state.live->Revision()||selected!=state.selected)return;
        command=ref.replay;
        if(command<=568&&command!=565)frameIds=ref.columns;
        else {
            using namespace ScientificData::Models;
            int variant=command>=580?command-7:command;
            pairTask=PairBinding{command==585?PairTool::CompareResponse:command==586?PairTool::ErrorGrid:command==584?PairTool::WeightedExponential:command==583?PairTool::RawExponential:variant==565?PairTool::ExponentialFit:variant==573?PairTool::Reveal:
                variant==574?PairTool::Cursor:PairTool::Window,ref.columns.at(0),ref.columns.at(1)};
            if(command==584)pairTask->weightColumn=ref.columns.at(2);
            else if(command>=580&&command<=582)pairTask->secondSeries=ref.columns.at(2);
        }
    }
    if(command==530){
        if(!state.selected){
            Message(state,Tr(L"Import or select a dataset first. Results are added separately.",L"請先匯入或選取資料集，計算結果會另建資料集。"));return;
        }
        auto revision=state.revision;auto selected=state.selected;
        bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
        ScientificLibrary::Picker library{zh,{}};
        auto add=[&](int id,LPCWSTR group,LPCWSTR title,LPCWSTR en,LPCWSTR cn){
            library.items.push_back({id,group,title,zh?cn:en,std::wstring(en)+L" "+cn});
        };
        add(529,Tr(L"Scientific charts",L"科學圖表"),L"T–P · Phase diagram 相圖",L"Temperature and pressure. Select units and optional boundary ID. Observations only.",L"選擇溫度、壓力及單位，可依相界識別分組。只顯示觀測點。");
        add(524,Tr(L"Scientific charts",L"科學圖表"),L"Ternary · 三元圖",L"A, B, C fractions with sum 1",L"A、B、C 比例，總和須為 1");
        add(525,Tr(L"Scientific charts",L"科學圖表"),L"Ternary · 正規化",L"Normalize A, B, C by positive sum",L"以 A、B、C 的正總和正規化");
        add(520,Tr(L"Biochemistry",L"生物化學"),L"Michaelis–Menten",L"Substrate S, velocity v, optional I=0 filter",L"受質濃度 S、速率 v，可篩選 I＝0");
        add(521,Tr(L"Biochemistry",L"生物化學"),L"Competitive · 競爭抑制",L"Map S, v, inhibitor I in consistent units",L"指定 S、v、抑制劑 I，濃度單位須一致");
        for(int i=0;i<int(std::size(experimentTitles));i++)
            add(i>=13?570+i-13:550+i,i>=13?Tr(L"Simulation",L"科學模擬"):i<2||i>=11?Tr(L"Series",L"數列與級數"):Tr(L"Fields",L"場與積分"),experimentTitles[i],
                i>=13?L"Dimensionless unit square. Final cell-centred values. CG for Poisson, explicit steps for heat and waves.":i>=11?L"Compare an original function and the approximation using supplied coefficients.":i<2?L"Expression, initial term and stopping criterion. Optional reference and absolute error.":
                i==6?L"Trace one streamline at constant time.":i>=7?L"Midpoint rule. Cube or XY square at z=0, lower and upper bounds shared across axes.":
                i%2?L"Jacobian, magnitude, divergence and curl.":L"Gradient, Laplacian and Hessian.",
                i>=13?L"無因次單位正方形，輸出格心終值。Poisson 用共軛梯度，擴散與波動用顯式步進。":i>=11?L"以使用者提供的係數，對照原始函數與近似值。":i<2?L"公式、初值與停止條件。可指定參考值計算絕對誤差。":
                i==6?L"固定時間追蹤單條流線。":i>=7?L"立方區域或 z=0 正方形的中點法，各軸共用上下界。":
                i%2?L"雅可比矩陣、大小、散度與旋度。":L"梯度、拉普拉斯與海森矩陣。");
        add(540,Tr(L"Series",L"數列與級數"),L"Σ · Partial sums 部分和",L"Increasing index and signed terms. Plot partial sums. No convergence claim.",L"選取遞增序號與各項數值。輸出部分和，不判定收斂。");
        add(541,Tr(L"Signals",L"訊號分析"),L"FFT · Spectrum 頻譜",L"Uniform seconds and samples. One-sided amplitude and PSD through Nyquist. Use 4–2048 rows or powers of two up to 131072. Aliasing cannot be undone.",L"等間隔秒數與訊號值。輸出至奈奎斯特頻率的單側振幅與功率譜密度。4–2048 列或 2 的冪至 131072。無法消除既有混疊。");
        add(542,Tr(L"Biostatistics",L"生物統計"),L"Bland–Altman · 配對差",L"Paired A and B in matching units. Scatter pair mean vs A − B. No inferred agreement limits.",L"同單位 A 和 B。以配對平均和 A − B 繪製散點，不估計一致性界限。");
        add(543,Tr(L"Biostatistics",L"生物統計"),L"Volcano · 火山圖",L"Supply log2 fold change and 0 < p ≤ 1. Scatter vs −log10(p). No testing or adjustment.",L"指定 log2 倍數變化及 0 < p ≤ 1。輸出散點座標，不執行檢定或校正。");
        add(544,Tr(L"Calculus",L"微積分"),L"Derivative · 數值微分",L"Increasing X and Y(X). Three point interior, one-sided endpoints.",L"遞增 X 與 Y(X)。內部用三點差分，端點用單側差分。");
        add(545,Tr(L"Calculus",L"微積分"),L"Integral · 累積積分",L"Increasing X and Y(X). Trapezoid rule from first X.",L"遞增 X 與 Y(X)。由首個 X 開始以梯形法累積積分。");
        add(546,Tr(L"Signals",L"訊號分析"),L"STFT · 時頻譜",L"Uniform seconds. Frame length (power of two) and hop in samples. Full frames only. One-sided amplitude and PSD.",L"時間為等間隔秒。指定窗長（2 的冪）與步幅，以樣本計。僅完整窗，單側振幅及 PSD。");
        add(547,Tr(L"Signals",L"訊號分析"),L"Periodic band · 頻帶濾波與降採樣",L"Uniform seconds. Periodic spectral mask and inverse transform. May ring. Decimation removes bins at and above new Nyquist.",L"等間隔秒。週期假設，頻域遮罩及反轉換，可能振鈴。降採樣移除新奈奎斯特頻率以上（含）的頻率。");
        add(548,Tr(L"Biochemistry",L"生物化學"),L"Dose–Response · 劑量反應",L"Nonnegative dose and observed response. No model fit.",L"非負劑量與實測反應。僅呈現資料，不擬合模型。");
        add(549,Tr(L"Scientific charts",L"科學圖表"),L"Bifurcation · 分岔圖",L"Supplied parameter and state pairs. No branch or stability inference.",L"使用已提供的參數與狀態，不推算分支或穩定性。");
        add(563,Tr(L"Signals",L"訊號分析"),L"Spike raster · 放電點陣圖",L"One row per event. Time and nonnegative integer trial ID. No spike detection.",L"每列一事件。指定時間與非負整數試驗編號，不偵測放電。");
        add(564,Tr(L"Biostatistics",L"生物統計"),L"Funnel · 漏斗圖",L"Effect vs positive standard error, increasing downward. No pooled estimate or bias test.",L"效果量與正標準誤，向下遞增。不估計合併效果或檢定偏差。");
        add(583,Tr(L"Simulation",L"科學模擬"),L"Exponential NLS · 原尺度指數配適",
            L"Positive y, increasing seconds. Fit A exp(r·elapsed) by raw squared residuals. Interior local minimum only, |r·span| < 32. No inference.",
            L"正值反應、遞增秒數。A exp(r·經過秒數)，最小化原尺度殘差平方和。僅取 |r·跨度| < 32 內部局部極小值，不做推論。");
        add(584,Tr(L"Simulation",L"科學模擬"),L"Weighted exponential · 加權指數配適",
            L"Positive y, increasing seconds, positive relative weights. Minimize sum(w·residual²), |r·span| < 32. Local fit. RMSE/MAE unweighted. No inference.",
            L"正值反應、遞增秒數與正的相對權重。最小化 Σw·殘差²，|r·跨度| < 32。局部配適，RMSE/MAE 未加權，不做推論。");
        add(585,Tr(L"Model validation",L"模型驗證"),L"Compare response · 同樣本模型比較",
            L"Linear OLS and exponential NLS on identical positive observations, increasing seconds. Raw residuals, RMSE and MAE. No ranking.",
            L"遞增秒數，同一批正值反應，線性與指數模型無權重比較。原尺度殘差、RMSE、MAE，非樣本外評估。");
        add(586,Tr(L"Model validation",L"模型驗證"),L"Error grid · 參數誤差熱圖",
            L"25 by 25 exponential RMSE. Positive response and increasing seconds, max 32000 rows. A = 50–150% of local fit, rate ±1/span. No refit.",
            L"指數模型，正值反應、遞增秒數，最多 32000 列。局部配適 A 的 50–150%，速率 ±1/跨度，25×25 格點，不再最佳化。");
        add(565,Tr(L"Simulation",L"科學模擬"),L"Exponential fit · 指數配適",
            L"Positive y, increasing t (s). Log-scale least squares, original-scale errors. No inference.",
            L"正值 y、遞增時間（秒）。對數尺度最小平方法，原尺度誤差。不進行推論。");
        add(566,Tr(L"Time series",L"時間序列"),L"Grid frames · 動態熱圖",L"X, Y, time, scalar. Complete square grids, previous frame, fixed scale.",L"X、Y、時間、純量。等距方格，取前一完整幀，固定色階。");
        add(567,Tr(L"Time series",L"時間序列"),L"Wave frames · 動態波形",L"X, time, value. Same X at every time. No interpolation.",L"X、時間、數值。各幀須有相同 X，不內插時間。");
        add(568,Tr(L"Spatial fields",L"空間場"),L"Static grid · 靜態熱圖",L"X, Y, scalar. Complete uniform square grid, no time.",L"X、Y、純量。完整等距方格，不設定時間。");
        add(573,Tr(L"Time series",L"時間序列"),L"Time reveal · 逐步顯示",L"Sorted numeric time and measurement. Show through current time.",L"遞增數值時間及觀測值。顯示至目前時間。");
        add(574,Tr(L"Time series",L"時間序列"),L"Time cursor · 時間游標",L"Full plot, previous observation, no interpolation.",L"完整圖表，標示前一筆觀測值，不內插。");
        add(575,Tr(L"Time series",L"時間序列"),L"Moving window · 滑動視窗",L"Trailing 20% of the time span, fixed axes.",L"顯示最近 20% 時間跨度，固定座標。");
        for(int j=0;j<3;j++)add(580+j,Tr(L"Time series",L"時間序列"),
            j==0?L"Dual trace · 兩系列逐步顯示":j==1?L"Dual cursor · 兩系列游標":L"Dual window · 兩系列滑動視窗",
            L"Shared numeric time, two same-unit measures. No resampling.",L"同一數值時間欄，兩個同單位觀測欄。不重採樣。");
        command=library.open(state.owner);
        if(command>=566&&command<=568){
            if(!selected||selected!=state.selected||revision!=state.revision)return;
            auto snapshot=state.view;
            auto record=snapshot.Resolve(*selected);if(!record)return;
            const auto& cols=record->dataset.columns;
            for(auto role:{L"X",L"Y",L"Time 時間",L"Value 數值"}){
                if((command==567&&*role=='Y')||(command==568&&*role=='T'))continue;
                ScientificLibrary::Picker list{zh,{}};
                for(size_t i=0;i<cols.size();++i){
                    auto& c=cols[i];if(!ScientificData::Models::modelNumeric(c)||std::find(frameIds.begin(),frameIds.end(),c.id)!=frameIds.end())continue;
                    list.items.push_back({100+int(i),role,Wide(c.displayName),Wide(c.id)+L"  "+Wide(c.unit.value_or("")),L""});
                }
                if(list.items.empty()){Message(state,Tr(L"Missing numeric field",L"缺少數值欄位"));return;}
                int choice=list.open(state.owner);if(!choice||selected!=state.selected||revision!=state.revision)return;
                frameIds.push_back(cols.at(choice-100).id);
            }
        }
        if((command>=550&&command<=562)||(command>=570&&command<=572)){
            ScientificData::Calculus::ExperimentSpec spec;
            spec.mode=ScientificData::Calculus::Experiment(command>=570?command-570+13:command-550);
            struct alignas(4) Template {DLGTEMPLATE dialog;WORD menu,cls,title;} t{};
            t.dialog.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
            t.dialog.cx=360;t.dialog.cy=210;
            if(DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,state.owner,ExperimentDialog,LPARAM(&spec))!=IDOK)return;
            experimentTask=spec;
        }
        if((command>=540&&command<=549)||command==563||command==564||command==565||(command>=573&&command<=575)||(command>=580&&command<=586)){
            using namespace ScientificData::Models;
            if(!selected||selected!=state.selected||revision!=state.revision)return;
            auto snapshot=state.view;
            auto record=snapshot.Resolve(*selected);if(!record)return;
            auto& cols=record->dataset.columns;
            int slot=command>=583?12:command>=580?13+command-580:command>=573?13+command-573:command>=563?command-563+10:command-540;
            PairBinding b{command==585?PairTool::CompareResponse:command==586?PairTool::ErrorGrid:command==584?PairTool::WeightedExponential:command==583?PairTool::RawExponential:PairTool(slot)};
            auto& desc=*std::find_if(library.items.begin(),library.items.end(),[&](auto& entry){return entry.command==command;});
            const wchar_t* first[]={L"Index 序號",L"Time 秒 (s)",L"A",L"log2 FC",L"X",L"X",L"Time 秒 (s)",L"Time 秒 (s)",L"Dose 劑量",L"Parameter 參數",L"Event time 事件時間",L"Effect 效果量",L"Time 秒 (s)"};
            const wchar_t* second[]={L"Term 項",L"Signal 訊號",L"B",L"p",L"Y",L"Y",L"Signal 訊號",L"Signal 訊號",L"Response 反應",L"State 狀態",L"Trial 試驗",L"SE 標準誤",L"Positive response 正值反應"};
            for(int k=0;k<((command>=580&&command<=582)||command==584?3:2);k++){
                ScientificLibrary::Picker columns{zh,{}};
                auto role=k==2&&command==584?L"Weight 相對權重":k==2?L"Second 第二系列":slot>=13?(k?L"Value 觀測值":L"Time 數值時間"):(k?second:first)[slot];
                for(size_t i=0;i<cols.size();i++){
                    auto& col=cols[i];if(!modelNumeric(col)||col.id==b.x||col.id==b.y)continue;
                    columns.items.push_back({100+int(i),role,std::wstring(role)+L" · "+Wide(col.displayName),
                        Wide(col.id)+L"  "+Wide(col.unit.value_or(""))+L"\r\n"+desc.detail,L""});
                }
                if(columns.items.empty()){
                    Message(state,command==584?Tr(L"Select distinct time, response and weight fields.",L"請選擇不同的時間、反應與權重欄位。"):command>=580&&command<=582?Tr(L"Select time and two distinct numeric series.",L"請提供數值時間與兩個不同的數值系列。"):
                        Tr(L"Need two numeric columns.",L"需要兩個數值欄位。"));return;
                }
                int choice=columns.open(state.owner);if(!choice)return;
                (k==2&&command==584?b.weightColumn:k==2?b.secondSeries:k?b.y:b.x)=cols.at(choice-100).id;
            }
            if(command==541||command==546){
                ScientificLibrary::Picker windows{zh,{}};
                for(auto name:{L"Rectangular 矩形",L"Hann",L"Hamming"})
                    windows.items.push_back({100+int(windows.items.size()),L"Window 窗函數",name,desc.detail,L""});
                int choice=windows.open(state.owner);if(!choice)return;
                b.window=ScientificData::Signal::Window(choice-100);
            }
            if(command==546||command==547){
                struct alignas(4) Template {DLGTEMPLATE dialog;WORD menu,cls,title;} t{};
                t.dialog.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
                t.dialog.cx=335;t.dialog.cy=110;
                if(DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,state.owner,SignalOptions,LPARAM(&b))!=IDOK)return;
            }
            pairTask=b;
        }
        if(!command||revision!=state.revision||selected!=state.selected)return;
    }
    if(!frameIds.empty()||experimentTask||command==531||pairTask||command==529||(command>=520&&command<=527)){
        if(!state.selected||state.transform||state.cleanup||state.revision!=state.live->Revision()||
           std::any_of(state.drafts.begin(),state.drafts.end(),[](auto& e){return e.second.dirty;})){
            Message(state,Tr(L"Apply drafts first or wait for the active job.",L"請先套用草稿或等待工作結束。"));return;
        }
        if(command==531||(command>=526&&command<=527)){
            if(!CanPlotModel(state))return;
            try{ExportModelPlot(state,command==527,command==531);}catch(const std::exception& e){Message(state,Wide(e.what()));}
            return;
        }
        auto job=std::make_shared<TransformJob>();
        job->registry=state.view;job->revision=state.revision;job->output=NextId(job->registry);
        auto operation=ScientificData::Models::Operation(command>=529?0:command-520);
        std::optional<ScientificData::Models::PhaseBinding> phase;
        if(command==529){
            auto source=job->registry.Resolve(*state.selected);
            if(!source)return;
            PhaseChoice p{&*source,{}};
            struct alignas(4) Template {DLGTEMPLATE dialog;WORD menu,cls,title;} t{};
            t.dialog.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
            t.dialog.cx=360;t.dialog.cy=246;
            if(DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,state.owner,PhaseDialog,LPARAM(&p))!=IDOK)return;
            if(job->revision!=state.live->Revision()||state.selected!=source->id||state.transform||state.cleanup){
                Message(state,Tr(L"Source changed. Map again.",L"來源已變更，請重新指定。"));return;
            }
            phase=p.binding;
        }
        std::optional<ScientificData::Models::EnzymeBinding> binding;
        if(command<=521){
            using namespace ScientificData::Models;
            auto source=job->registry.Resolve(*state.selected);
            if(!source)return;
            ModelChoice p{source,suggestEnzyme(*source),command==521};
            auto ids=job->registry.OrderedIds();
            for(auto it=ids.rbegin();it!=ids.rend();++it){
                auto rec=job->registry.Resolve(*it);if(!rec||rec->dataset.lineage.empty())continue;
                auto& line=rec->dataset.lineage.front();
                if(line.sourceDatasetId!=source->id.value||
                    (!line.transformationId.starts_with(p.competitive?"MM.Competitive.v1@":"MM.v1@")&&
                     !line.transformationId.starts_with(p.competitive?"MM.Mechanism.v1@":"MM.Groups.v1@")))continue;
                if(auto saved=savedEnzyme(*rec,*source,p.competitive)){p.binding=*saved;p.restored=true;}
                else{p.binding.ids={};p.stale=true;}
                break;
            }
            if(!p.competitive&&!p.restored&&!p.binding.ids[2].empty()){
                p.binding.ids[2].clear();
                p.confirmFilter=true;
            }
            p.binding.zh=GetUILanguage()==UILanguage::TraditionalChinese;
            struct alignas(4) Template {DLGTEMPLATE dialog;WORD menu,cls,title;} t{};
            t.dialog.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
            t.dialog.cx=360;t.dialog.cy=p.competitive?265:215;
            if(DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.dialog,state.owner,ModelDialog,LPARAM(&p))!=IDOK){
                Message(state,Tr(L"Fit cancelled",L"已取消擬合"));return;
            }
            if(job->revision!=state.live->Revision()||state.selected!=source->id||state.transform||state.cleanup){
                Message(state,Tr(L"Source changed. Map columns again.",L"來源已變更，請重新指定欄位。"));return;
            }
            binding=p.binding;
        }
        if(experimentTask&&(experimentTask->mode==ScientificData::Calculus::Experiment::Heat||
            experimentTask->mode==ScientificData::Calculus::Experiment::Wave))
            job->evolution=std::make_shared<Numerical::Cartesian::RunControl>();
        bool accepted=Application::SharedDataTaskExecutor().Submit([job,operation,binding,phase,pairTask,experimentTask,frameIds,command,source=replaySource.value_or(*state.selected),zh=GetUILanguage()==UILanguage::TraditionalChinese](std::stop_token shutdown){
            std::stop_callback cancel(shutdown,[&]{job->stop.request_stop();});
            try{
                auto r=job->registry.Resolve(source);
                if(!r)throw std::invalid_argument("Unresolved source");
                auto d=!frameIds.empty()?ScientificData::Models::observations(*r,frameIds,command!=567,command!=568,job->output.value,job->stop.get_token()):
                    experimentTask?ScientificData::Calculus::experiment(*r,*experimentTask,job->output.value,job->stop.get_token(),job->evolution.get()):
                    pairTask?ScientificData::Models::pairSnapshot(*r,*pairTask,job->output.value,job->stop.get_token()):
                    phase?ScientificData::Models::phaseSnapshot(*r,*phase,job->output.value,job->stop.get_token()):
                    ScientificData::Models::derive(*r,operation,job->output.value,job->stop.get_token(),binding);
                auto method=d.lineage[0].transformationId;
                method.resize(method.find('@'));
                auto name=DatasetManagerPresentation::UniqueDisplayName(job->registry,
                    Wide(method)+(method.starts_with("PK.")?L" · Research/Educational Simulation Only":L" · Snapshot"));
                auto result=job->registry.Create({job->output,name,1,std::move(d),{}});
                job->success=result.Succeeded();job->error=result.diagnostic;
            }catch(const std::exception& ex){
                job->error=ex.what();
                if(zh&&(command==583||command==584))
                    job->error=std::string(command==584?"加權指數配適失敗。請確認時間遞增、正值反應與正權重。 [":"指數配適失敗。請確認時間遞增與正值反應。 [")+source.value+"] "+ex.what();
                if(binding&&binding->zh)job->error=std::string("模型運算失敗，請檢查濃度範圍與參數。 [")+source.value+"] "+ex.what();
            }
            catch(...){job->error="Scientific transformation failed";}
            job->done.store(true,std::memory_order_release);
        },512ULL*1024*1024,Application::DataTaskExecutor::Priority::Interactive);
        if(!accepted||!SetTimer(state.window,3,50,nullptr)){
            job->stop.request_stop();Message(state,L"Resource unavailable");return;
        }
        state.transform=job;EnableWindow(GetDlgItem(state.window,CancelTask),TRUE);
        Message(state,Tr(L"Preparing derived dataset…",L"正在準備衍生資料集…"));return;
    }
    if(command==OpenMath){Pad::Open(state);return;}
    if(command==RunSummary){StartInspectorSummary(state);return;}
    if(command==CancelTask)
    {if(state.transform)state.transform->stop.request_stop();if(state.summary)state.summary->stop.request_stop();if(state.cleanup)state.cleanup->stop.request_stop();Message(state,Tr(L"Cancellation requested.",L"\u5df2\u8981\u6c42\u53d6\u6d88\u5de5\u4f5c\u3002"));return;}
    if(command==ApplyDraft || command==DiscardDraft)
    {
        if(!state.selected)return;const auto found=state.drafts.find(*state.selected);if(found==state.drafts.end())return;
        if(command==DiscardDraft)
        {FinishCell(state,false);state.drafts.erase(found);PopulateGrid(state);return;}
        const auto& pending=found->second.draft.Dataset();
        if(pending.rows.size()>50000/(std::max)(size_t(1),pending.columns.size())||
           std::any_of(state.view.Records().begin(),state.view.Records().end(),
            [](const auto& pair){return Research::HasFormula(pair.second.dataset);})){
            if(state.transform||state.revision!=state.live->Revision()){
                Message(state,L"Busy or stale document. Retry Apply.");return;
            }
            auto job=std::make_shared<TransformJob>();
            job->registry=state.view;job->revision=state.revision;job->output=found->first;
            job->pendingDraft=pending;job->draftVersion=found->second.version;
            const bool queued=Application::SharedDataTaskExecutor().Submit(
                [job,input=found->second.input](std::stop_token shutdown){
                    try{
                        if(!shutdown.stop_requested()&&!job->stop.stop_requested()){
                            auto result=job->registry.Replace(input,*job->pendingDraft);
                            job->success=result.Succeeded()&&!shutdown.stop_requested();
                            job->error=result.diagnostic;
                        }
                    }catch(const std::exception& e){job->error=e.what();}
                    catch(...){job->error="Formula update failed";}
                    job->done.store(true,std::memory_order_release);
                },512ULL*1024*1024,Application::DataTaskExecutor::Priority::Interactive);
            if(!queued||!SetTimer(state.window,3,50,nullptr)){
                job->stop.request_stop();Message(state,L"Background Apply unavailable. Draft retained.");return;
            }
            state.transform=std::move(job);
            EnableWindow(GetDlgItem(state.window,CancelTask),TRUE);
            Message(state,Tr(L"Applying data...",L"\u6b63\u5728\u5957\u7528\u8cc7\u6599..."));return;
        }
        if(Commit(state,"Apply Data Workspace draft",[&](auto& candidate,std::wstring& error)
            {return Accept(candidate.datasets.Replace(found->second.input,found->second.draft.Dataset()),error);}))
        {state.drafts.erase(found);PopulateGrid(state);}
        return;
    }
    if((command==TrimText || command==TrimRows || command==Transform || command==Rename || command==Delete || command==Duplicate) && state.selected &&
        state.drafts.contains(*state.selected) && state.drafts.at(*state.selected).dirty)
    {Message(state,Tr(L"Apply or discard the selected Dataset draft before this operation.",L"\u8acb\u5148\u5957\u7528\u6216\u6368\u68c4\u76ee\u524d\u8cc7\u6599\u96c6\u8349\u7a3f\u3002"));return;}
    if(state.dragging)EndRange(state);
    if(command==InvertCells){
        auto d=SelectedData(state);if(!d)return;
        if(!state.cells.select({0,0,int(d->rows.size()),int(d->columns.size())},true)){
            Message(state,L"Selection too complex.");return;
        }
        ListView_SetItemState(state.grid,-1,0,LVIS_SELECTED);
        PaintRange(state);return;
    }
    if(command==TrimText||command==TrimRows||command==ClearCells||command==FillCells||command==ReplaceCells||command==AbsoluteCells||
        (command==PasteGrid&&state.cells.count()>1)){
        if(state.selected&&state.drafts.contains(*state.selected)&&state.drafts.at(*state.selected).dirty){
            Message(state,L"Apply or discard draft first.");return;
        }
        StartCleanup(state,command!=TrimText||!state.cells.empty(),command);return;
    }
    if(command==SelectRows||command==ClearRows){
        EndRange(state);state.cells.clear();state.activeRow=-1;
        if(auto d=SelectedData(state);d&&command==SelectRows){
            state.cells.select({0,0,int(d->rows.size()),int(d->columns.size())});
            state.anchorRow=state.anchorCol=state.cursorCol=0;
        }
        PaintRange(state);
        ListView_SetItemState(state.grid,-1,command==SelectRows?LVIS_SELECTED:0,LVIS_SELECTED);
        SetFocus(state.grid);return;
    }
    if(command==Save || command==Open)
    {SendMessageW(state.owner,WM_COMMAND,command==Save?state.save:state.open,0);Refresh(state);return;}
    if(command==Undo || command==Redo)
    {if(command==Undo)(void)state.live->Undo();else (void)state.live->Redo();if(state.changed)state.changed();Refresh(state);return;}
    if(command==New || command==Import)
    {
        DataModel::TypedDataset data;std::wstring name=Tr(L"New Dataset",L"\u65b0\u8cc7\u6599\u96c6");
        if(command==Import)
        {auto imported=ShowStandaloneImportDialog(state.owner,StandaloneImportMode::MainDataset);if(!imported)return;data=std::move(imported->dataset);name=imported->suggestedDisplayName;}
        else data.columns={{"value","Value",DataModel::DatasetColumnRole::Value,DataModel::DatasetValueType::Numeric}};
        Commit(state,"Create data workspace Dataset",[&](auto& candidate,std::wstring& error)
        {const auto id=NextId(candidate.datasets);const auto display=DatasetManagerPresentation::UniqueDisplayName(candidate.datasets,name);
         const auto result=candidate.datasets.Create({id,display,1,data,{}});if(result.Succeeded())state.selected=id;return Accept(result,error);});return;
    }
    if(command==Manage || command==BindDataset)
    {
        if(state.manage)
        {
            EnableWindow(state.window,FALSE);
            try{state.manage(command==BindDataset && state.selected?state.selected->value:std::string{});}catch(...){EnableWindow(state.window,TRUE);throw;}
            EnableWindow(state.window,TRUE);Refresh(state);
        }
        return;
    }
    if(command==Transform)
    {
        if(state.transform){state.transform->stop.request_stop();Message(state,L"Transformation cancelled; pending result will be discarded.");return;}
        auto input=state.view;if(state.selected)(void)input.SetActive(state.selected);
        const auto revision=state.live->Revision();auto pipeline=ShowStandaloneTransformationDialog(state.owner,input);if(!pipeline)return;
        if(revision!=state.live->Revision()){Message(state,Tr(L"Document changed; reopen the transformation.",L"\u6587\u4ef6\u5df2\u8b8a\u66f4\uff0c\u8acb\u91cd\u65b0\u958b\u555f\u8f49\u63db\u3002"));return;}
        auto job=std::make_shared<TransformJob>();job->registry=state.view;job->revision=revision;job->output=pipeline->outputDatasetId;
        const bool accepted=Application::SharedDataTaskExecutor().Submit([job,pipeline=*pipeline](std::stop_token shutdown){
            try{if(!shutdown.stop_requested()&&!job->stop.stop_requested()){
                const auto result=job->registry.UpsertPipeline(pipeline);job->success=result.Succeeded();job->error=result.diagnostic;}}
            catch(const std::exception& error){job->error=error.what();}catch(...){job->error="Transformation failed.";}
            job->done.store(true,std::memory_order_release);
        },512ULL*1024*1024,Application::DataTaskExecutor::Priority::Interactive);
        if(!accepted){Message(state,L"Background memory budget is busy. Retry transformation.");return;}
        state.transform=std::move(job);EnableWindow(GetDlgItem(state.window,CancelTask),TRUE);SetTimer(state.window,3,50,nullptr);
        Message(state,Tr(L"Applying transformation in background... Transform again to cancel.",L"\u80cc\u666f\u5957\u7528\u8f49\u63db\u4e2d\uff1b\u518d\u6309\u8f49\u63db\u53ef\u53d6\u6d88\u3002"));return;
    }
    if(!state.selected)return;
    const auto id=*state.selected;const auto* record=state.view.Resolve(id);if(!record)return;
    const auto input=state.view.Capture(id);
    if(command==Copy)
    {
        if(state.cells.empty()){Message(state,Tr(L"Select cells first.",L"請先選取儲存格。"));return;}
        const auto* sourceData=SelectedData(state);
        std::vector<size_t> indices;
        size_t first=0,width=sourceData->columns.size();
        if(!state.cells.empty()){
            if(state.cells.parts().size()!=1){Message(state,Tr(L"Copy requires one rectangle.",L"複製請選取單一矩形。"));return;}
            const auto rect=state.cells.parts().front();first=rect.left;width=rect.right-rect.left;
            indices.reserve(rect.bottom-rect.top);
            for(int r=rect.top;r<rect.bottom;++r)indices.push_back(r);
        }else indices=SelectedIndices(state.grid);
        std::string bytes;
        const auto result=DataModel::SerializeClipboardRows(*sourceData,indices,bytes,first,width);
        if(!result.IsSuccess()){Message(state,Wide(result.diagnostic));return;}
        const auto text=Wide(bytes);if(text.empty()){Message(state,L"Clipboard encoding failed.");return;}const auto size=(text.size()+1)*sizeof(wchar_t);
        const auto memory=GlobalAlloc(GMEM_MOVEABLE,size);
        if(!memory){Message(state,Tr(L"Clipboard allocation failed.",L"\u526a\u8cbc\u7c3f\u8a18\u61b6\u9ad4\u914d\u7f6e\u5931\u6557\u3002"));return;}
        auto* buffer=GlobalLock(memory);
        if(!buffer){GlobalFree(memory);Message(state,Tr(L"Clipboard allocation failed.",L"\u526a\u8cbc\u7c3f\u8a18\u61b6\u9ad4\u914d\u7f6e\u5931\u6557\u3002"));return;}
        std::memcpy(buffer,text.c_str(),size);GlobalUnlock(memory);
        bool copied=false;
        if(OpenClipboard(state.window))
        {if(EmptyClipboard())copied=SetClipboardData(CF_UNICODETEXT,memory)!=nullptr;CloseClipboard();}
        if(!copied)GlobalFree(memory);
        Message(state,copied?Tr(L"Selected rows copied as TSV (without headers).",L"\u5df2\u8907\u88fd\u9078\u53d6\u5217\u70ba TSV\uff08\u4e0d\u542b\u6a19\u984c\uff09\u3002"):Tr(L"Clipboard is unavailable.",L"\u526a\u8cbc\u7c3f\u76ee\u524d\u7121\u6cd5\u4f7f\u7528\u3002"));return;
    }
    if(command==Edit||command==PasteGrid)
    {
        if(state.transform||state.cleanup){Message(state,Tr(L"Finish or cancel the active task first.",L"\u8acb\u5148\u5b8c\u6210\u6216\u53d6\u6d88\u76ee\u524d\u7684\u5de5\u4f5c\u3002"));return;}
        auto editable=*record;const auto found=state.drafts.find(id);
        if(found!=state.drafts.end())editable.dataset=found->second.draft.Dataset();
        const auto before=state.live->Revision();
        const int row=state.cells.empty()?-1:state.cells.parts().front().top;
        if(command==PasteGrid&&row<0&&!editable.dataset.rows.empty()){
            Message(state,Tr(L"Select a starting cell.",L"\u8acb\u9078\u53d6\u8d77\u59cb\u5132\u5b58\u683c"));return;
        }
        auto draft=ShowStandaloneDatasetTableEditorDialog(state.owner,editable,row,
            command==PasteGrid?(state.cells.empty()?0:state.cells.parts().front().left):-1,true);
        if(!draft)return;
        if(before!=state.live->Revision()||state.selected!=id||!input||state.revision!=before){
            Message(state,L"Document changed. Paste not applied.");return;
        }
        auto& target=state.drafts.try_emplace(id,editable).first->second;
        target.draft=std::move(*draft);
        target.version=std::make_shared<int>(0);
        target.dirty=true;
        // Registry::Replace validates the complete candidate. Avoid a second full scan in the modal.
        Command(state,ApplyDraft);
        if(state.drafts.contains(id))PopulateGrid(state);
        return;
    }
    if(command==Export||command==ExportCells)
    {
        if(command==ExportCells&&state.cells.parts().size()!=1){
            Message(state,Tr(L"Export requires one rectangle.",L"範圍匯出請選取單一矩形。"));return;
        }
        const auto area=command==ExportCells?state.cells.parts().front():Application::GridRect{};
        const auto version=state.live->Revision();
        wchar_t path[32768]=L"dataset.csv";OPENFILENAMEW dialog{sizeof(dialog)};
        dialog.hwndOwner=state.owner;dialog.lpstrFile=path;dialog.nMaxFile=32768;
        dialog.lpstrFilter=L"CSV (*.csv)\0*.csv\0TSV (*.tsv)\0*.tsv\0";
        dialog.lpstrDefExt=L"csv";dialog.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
        if(!GetSaveFileNameW(&dialog))return;
        DataModel::DatasetDelimitedExportOptions options;options.includeUtf8Bom=true;
        // Use a token recognized by typed CSV/TSV import. Clipboard and
        // explicit diagnostic exports retain their separate conventions.
        options.missingToken="NA";
        if(dialog.nFilterIndex==2)options.format=DataModel::DatasetDelimitedFormat::Tsv;
        if(state.selected!=id||version!=state.live->Revision()||version!=state.revision){
            Message(state,L"Dataset changed. Retry export.");return;
        }
        const auto result=command==ExportCells?
            DataModel::WriteSelectedDelimitedFile(*SelectedData(state),options,std::filesystem::path(path),
                area.top,area.bottom,area.left,area.right):
            DataModel::WriteDatasetDelimitedFile(*SelectedData(state),options,std::filesystem::path(path),true);
        Message(state,result.IsSuccess()?Tr(L"Export complete.",L"\u532f\u51fa\u5b8c\u6210\u3002"):Wide(result.diagnostic));return;
    }
    if(command==Delete && MessageBoxW(state.window,Tr(L"Delete this Dataset? References will be checked.",L"\u522a\u9664\u6b64\u8cc7\u6599\u96c6\uff1f\u5c07\u6aa2\u67e5\u5f15\u7528\u95dc\u4fc2\u3002"),L"Basic_S",MB_YESNO|MB_ICONQUESTION)!=IDYES)return;
    const auto name=ReadText(state.name);
    Commit(state,"Manage workspace Dataset",[&](auto& candidate,std::wstring& error)
    {
        const auto* current=candidate.datasets.Resolve(id);
        if(!current || current->revision!=input->Revision() || current->dataset!=input->Dataset())
        {error=L"Dataset changed; refresh and retry.";return false;}
        if(command==Rename)return Accept(candidate.datasets.Rename(id,name),error);
        if(command==Delete){Application::SynchronizeDatasetDependencies(candidate.datasets,candidate.datasetBindings);return Accept(candidate.datasets.Remove(id),error);}
        if(command==Duplicate){const auto next=NextId(candidate.datasets);const auto result=candidate.datasets.Duplicate(id,next,DatasetManagerPresentation::UniqueDisplayName(candidate.datasets,name));if(result.Succeeded())state.selected=next;return Accept(result,error);}
        return false;
    });
}
LRESULT Dispatch(HWND window,UINT message,WPARAM wp,LPARAM lp)
{
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(window,GWLP_USERDATA));
    if(message==WM_CREATE)
    {
        state=static_cast<State*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);state->window=window;
        SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(state));
        const std::array<const wchar_t*,15> english{L"New",L"Import",L"Edit / Summary",L"Rename",L"Duplicate",L"Delete",L"Transform",L"Export",L"Undo",L"Redo",L"Save",L"Open",L"Manage / Bind",L"Copy rows",Tr(L"Trim text",L"\u6e05\u7406\u6587\u5b57")};
        const std::array<const wchar_t*,13> chinese{L"\u65b0\u589e",L"\u532f\u5165",L"\u7de8\u8f2f\uff0f\u6458\u8981",L"\u91cd\u65b0\u547d\u540d",L"\u8907\u88fd",L"\u522a\u9664",L"\u8f49\u63db",L"\u532f\u51fa",L"\u5fa9\u539f",L"\u91cd\u505a",L"\u5132\u5b58",L"\u958b\u555f",L"\u7ba1\u7406\uff0f\u7d81\u5b9a"};
        for(std::size_t i=0;i<commands.size();++i)Control(*state,L"BUTTON",i<chinese.size()?Tr(english[i],chinese[i]):
            Tr(english[i],i==13?L"\u8907\u88fd\u5217":L"\u4fee\u526a\u6587\u5b57"),BS_PUSHBUTTON,commands[i]);
        Control(*state,L"BUTTON",Tr(L"Math Pad",L"\u6578\u5b78\u7de8\u8f2f"),BS_PUSHBUTTON,OpenMath);
        state->explorer=Control(*state,L"LISTBOX",L"",LBS_NOTIFY|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS|WS_VSCROLL,Explorer);
        state->grid=Control(*state,WC_LISTVIEWW,L"",LVS_REPORT|LVS_OWNERDATA|LVS_SHOWSELALWAYS,Grid);
        SetWindowSubclass(state->grid,RangeProc,91,reinterpret_cast<DWORD_PTR>(state));
        ListView_SetExtendedListViewStyle(state->grid,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
        state->name=Control(*state,L"EDIT",L"",ES_AUTOHSCROLL,Name);
        state->inspector=Control(*state,WC_LISTVIEWW,L"",LVS_REPORT|LVS_NOCOLUMNHEADER|LVS_SINGLESEL,Inspector);InitPropertyList(state->inspector);
        state->status=Control(*state,L"STATIC",L"",SS_LEFT,Status);
        Control(*state,L"BUTTON",Tr(L"Run summary",L"\u8a08\u7b97\u7d71\u8a08\u6458\u8981"),BS_PUSHBUTTON,RunSummary);
        state->summaryText=Control(*state,WC_LISTVIEWW,L"",LVS_REPORT|LVS_NOCOLUMNHEADER|LVS_SINGLESEL,SummaryText);InitPropertyList(state->summaryText);
        Control(*state,L"BUTTON",Tr(L"Cancel task",L"\u53d6\u6d88\u4efb\u52d9"),BS_PUSHBUTTON,CancelTask);EnableWindow(GetDlgItem(window,CancelTask),FALSE);
        state->cellEditor=Control(*state,L"EDIT",L"",ES_AUTOHSCROLL,CellEditor);ShowWindow(state->cellEditor,SW_HIDE);
        SetWindowSubclass(state->cellEditor,CellProcedure,1,reinterpret_cast<DWORD_PTR>(state));
        Control(*state,L"BUTTON",Tr(L"Apply draft",L"\u5957\u7528\u8349\u7a3f"),BS_PUSHBUTTON,ApplyDraft);
        Control(*state,L"BUTTON",Tr(L"Discard",L"\u6368\u68c4\u8349\u7a3f"),BS_PUSHBUTTON,DiscardDraft);
        Control(*state,L"STATIC",Tr(L"Datasets",L"\u8cc7\u6599\u96c6"),SS_LEFT|SS_CENTERIMAGE,ExplorerTitle);
        state->search=Control(*state,L"EDIT",L"",ES_AUTOHSCROLL,ExplorerSearch);
        SetWindowSubclass(state->search,SearchProcedure,3,0);
        SendMessageW(state->search,EM_SETCUEBANNER,FALSE,reinterpret_cast<LPARAM>(L""));
        state->tabs=Control(*state,WC_TABCONTROLW,L"",TCS_SINGLELINE|TCS_FIXEDWIDTH|TCS_TOOLTIPS,DatasetTabs);
        SetWindowSubclass(state->tabs,TabsProcedure,2,0);
        SendMessageW(TabCtrl_GetToolTips(state->tabs),CCM_SETUNICODEFORMAT,TRUE,0);
        Control(*state,L"STATIC",L"",SS_OWNERDRAW,EmptyIcon);
        Control(*state,L"STATIC",Tr(L"Inspector / Dataset",L"\u5c6c\u6027 / \u8cc7\u6599\u96c6"),SS_LEFT|SS_CENTERIMAGE,InspectorTitle);
        state->empty=Control(*state,L"STATIC",Tr(L"Start with your research data\r\n\r\nCreate a Dataset or import CSV / TSV.\r\nCharts are optional; data stays in this project.",
            L"\u5f9e\u7814\u7a76\u8cc7\u6599\u958b\u59cb\r\n\r\n\u5efa\u7acb\u8cc7\u6599\u96c6\u6216\u532f\u5165 CSV / TSV\u3002\r\n\u4e0d\u9700\u5efa\u7acb\u5716\u8868\u5373\u53ef\u7ba1\u7406\u8cc7\u6599\u3002"),SS_CENTER,EmptyTitle);
        Control(*state,L"BUTTON",Tr(L"Create Dataset",L"\u5efa\u7acb\u8cc7\u6599\u96c6"),BS_PUSHBUTTON,EmptyNew);
        Control(*state,L"BUTTON",Tr(L"Import CSV / TSV",L"\u532f\u5165 CSV / TSV"),BS_PUSHBUTTON,EmptyImport);
        SetWindowTextW(GetDlgItem(window,New),L"+");
        SetWindowTextW(GetDlgItem(window,Edit),Tr(L"Edit...",L"\u7de8\u8f2f..."));
        SetWindowTextW(GetDlgItem(window,TrimText),Tr(L"Clean text",L"\u6e05\u7406\u6587\u5b57"));
        for(int id:{Rename,Duplicate,Delete,Undo,Redo,Save,Open,Manage,Copy})ShowWindow(GetDlgItem(window,id),SW_HIDE);
        Refresh(*state);Layout(*state);return 0;
    }
    if(!state)return DefWindowProcW(window,message,wp,lp);
    switch(message)
    {
    case WM_APP+71:if(FinishCell(*state,wp!=0))SetFocus(state->grid);return 0;
    case WM_APP+73:
        state->selectionQueued=false;
        if(!state->summary&&!state->cleanup&&!state->transform)UpdateStatus(*state);
        return 0;
    case WM_APP+72:BeginCell(*state,state->activeRow,state->cursorCol+1);return 0;
    case WM_SIZE:Layout(*state);return 0;
    case WM_SHOWWINDOW:if(wp && state->cleanup && state->cleanup->done.load())SetTimer(window,1,50,nullptr);break;
    case WM_TIMER:
        if(wp==3 && state->transform){
            const auto job=state->transform;if(!job->done.load(std::memory_order_acquire)){
                if(job->evolution&&!job->stop.stop_requested())
                    Message(*state,(job->evolution->isPaused()?std::wstring(Tr(L"Paused · ",L"已暫停 · ")):std::wstring{})+std::to_wstring(job->evolution->percent.load())+Tr(L"% · right-click Cancel task to pause/resume",L"% · 右鍵點取消工作可暫停／繼續"));
                return 0;
            }
            KillTimer(window,3);state->transform.reset();EnableWindow(GetDlgItem(window,CancelTask),state->summary!=nullptr || state->cleanup!=nullptr);
            if(job->stop.stop_requested())return 0;
            if(job->pendingDraft){
                auto draft=state->drafts.find(job->output);
                if(job->revision!=state->live->Revision()||draft==state->drafts.end()||
                    state->editRow>=0||draft->second.version!=job->draftVersion){
                    Message(*state,L"Document or draft changed. Retry Apply.");return 0;
                }
                if(!job->success){Message(*state,Wide(job->error));return 0;}
                if(Commit(*state,"Apply Data Workspace draft",[&](auto& candidate,std::wstring&){
                    candidate.datasets=std::move(job->registry);return true;})){
                    state->drafts.erase(job->output);PopulateGrid(*state);
                }
                return 0;
            }
            if(state->editRow>=0||job->revision!=state->live->Revision() || std::any_of(state->drafts.begin(),state->drafts.end(),[](const auto& entry){return entry.second.dirty;})){
                Message(*state,L"Document or draft changed; transformation result discarded. Retry.");return 0;}
            if(!job->success){Message(*state,Wide(job->error));return 0;}
            Commit(*state,"Transform workspace Dataset",[&](auto& candidate,std::wstring&){
                candidate.datasets=std::move(job->registry);state->selected=job->output;return true;});return 0;
        }
        if(wp==2 && state->summary)
        {
            const auto job=state->summary;
            if(!job->done.load(std::memory_order_acquire)){Message(*state,L"Computing summary: "+std::to_wstring(job->progress.load())+L"%");return 0;}
            KillTimer(window,2);state->summary.reset();
            const auto text=job->epoch==state->selectionEpoch && job->documentRevision==state->live->Revision() && !job->stop.stop_requested()?job->output:L"Cancelled or data/selection changed; result discarded.";
            if(text==job->output) {
                auto properties=ReadText(state->inspector);
                for(const auto key:{L"Missing: ",L"Invalid: "}) {
                    const auto from=text.find(key),to=properties.find(key);
                    if(from!=std::wstring::npos && to!=std::wstring::npos) {
                        const auto end=text.find(L'\r',from),oldEnd=properties.find(L'\r',to);
                        properties.replace(to,oldEnd==std::wstring::npos?oldEnd:oldEnd-to,text.substr(from,end==std::wstring::npos?end:end-from));
                    }
                }
                PropertyRows(state->inspector,properties);
            }
            PropertyRows(state->summaryText,text.c_str());Message(*state,Tr(L"Summary task finished.",L"\u7d71\u8a08\u6458\u8981\u5de5\u4f5c\u5df2\u7d50\u675f\u3002"));
            EnableWindow(GetDlgItem(window,CancelTask),state->cleanup!=nullptr || state->transform!=nullptr);return 0;
        }
        if(wp==1 && state->cleanup)
        {
            if(state->cleanup->done.load(std::memory_order_acquire))FinishCleanup(*state);
            else Message(*state,L"Text cleanup: "+std::to_wstring(state->cleanup->progress.load())+L"%");
            return 0;
        }
        break;
    case WM_DPICHANGED_AFTERPARENT:
        for(HWND child=GetWindow(window,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT))
            Workflow::WorkspaceUI::Native::ApplyControl(child);
        Layout(*state);return 0;
    case WM_GETMINMAXINFO:{auto* limits=reinterpret_cast<MINMAXINFO*>(lp);limits->ptMinTrackSize={Scale(window,900),Scale(window,560)};return 0;}
    case WM_DPICHANGED:{const auto* rect=reinterpret_cast<RECT*>(lp);SetWindowPos(window,nullptr,rect->left,rect->top,rect->right-rect->left,rect->bottom-rect->top,SWP_NOZORDER|SWP_NOACTIVATE);Layout(*state);return 0;}
    case WM_ACTIVATE:if(LOWORD(wp)!=WA_INACTIVE && state->revision!=state->live->Revision())Refresh(*state);break;
    case WM_COMMAND:
        if(state->fitMode&&(LOWORD(wp)==FitX||LOWORD(wp)==FitY)&&HIWORD(wp)==CBN_SELCHANGE){
            Message(*state,Tr(L"Check time and response, then create a new dataset.",L"確認時間與反應欄位後，另建結果資料集。"));return 0;
        }
        if(LOWORD(wp)==585||LOWORD(wp)==586||LOWORD(wp)>=FitApply&&LOWORD(wp)<=FitLive){
            Command(*state,LOWORD(wp));return 0;
        }
        if(LOWORD(wp)==528){
            if(!FinishCell(*state,true))return 0;
            if(state->revision!=state->live->Revision())Refresh(*state);
            auto selected=state->selected;
            auto revision=state->revision;
            if(!selected){Message(*state,Tr(L"Select a dataset first.",L"請先選取資料集。"));return 0;}
            auto menu=ModelMenu(state,state->transform||state->cleanup?MF_GRAYED:0);
            if(!menu)return 0;
            RECT area{};GetWindowRect(state->grid,&area);
            auto choice=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,area.left,area.top,0,window,nullptr);
            DestroyMenu(menu);
            if((choice==531||choice==530||choice==529||(choice>=520&&choice<=527))&&selected==state->selected&&revision==state->revision)
                Command(*state,choice);
            return 0;
        }
        if((LOWORD(wp)>=576&&LOWORD(wp)<=579)||LOWORD(wp)==OpenMath||LOWORD(wp)==531||LOWORD(wp)==530||LOWORD(wp)==529||(LOWORD(wp)>=520&&LOWORD(wp)<=527)){Command(*state,LOWORD(wp));return 0;}
        if(LOWORD(wp)==ApplyDraft || LOWORD(wp)==DiscardDraft || LOWORD(wp)==RunSummary || LOWORD(wp)==CancelTask){Command(*state,LOWORD(wp));return 0;}
        if(LOWORD(wp)==ExplorerSearch && HIWORD(wp)==EN_CHANGE){FilterExplorer(*state);return 0;}
        if(LOWORD(wp)==EmptyNew){Command(*state,New);return 0;}
        if(LOWORD(wp)==EmptyImport){Command(*state,Import);return 0;}
        if(LOWORD(wp)==Explorer && HIWORD(wp)==LBN_SELCHANGE)
        {const auto index=SendMessageW(state->explorer,LB_GETCURSEL,0,0);if(index>=0 && std::size_t(index)<state->visibleIds.size())
         {if(!FinishCell(*state,true)){FilterExplorer(*state);return 0;}state->selected=state->visibleIds[std::size_t(index)];const auto ids=state->view.OrderedIds();
          const auto found=std::find(ids.begin(),ids.end(),*state->selected);TabCtrl_SetCurSel(state->tabs,int(found-ids.begin()));PopulateGrid(*state);}return 0;}
        if(HIWORD(wp)==BN_CLICKED && ((LOWORD(wp)>=New && LOWORD(wp)<=Manage)||LOWORD(wp)==Copy||LOWORD(wp)==PasteGrid||LOWORD(wp)==TrimText||(LOWORD(wp)>=SelectRows&&LOWORD(wp)<=AbsoluteCells))){Command(*state,LOWORD(wp));return 0;}
        break;
    case WM_NOTIFY:
    {
        const auto* header=reinterpret_cast<NMHDR*>(lp);
        if((header->idFrom==Inspector || header->idFrom==SummaryText) && header->code==NM_CUSTOMDRAW)
        {
            auto* draw=reinterpret_cast<NMLVCUSTOMDRAW*>(lp);
            if(draw->nmcd.dwDrawStage==CDDS_PREPAINT)return CDRF_NOTIFYITEMDRAW;
            if(draw->nmcd.dwDrawStage==CDDS_ITEMPREPAINT) {
                wchar_t value[2]{};LVITEMW item{};item.iSubItem=1;item.pszText=value;item.cchTextMax=2;
                SendMessageW(header->hwndFrom,LVM_GETITEMTEXTW,draw->nmcd.dwItemSpec,reinterpret_cast<LPARAM>(&item));
                using namespace Workflow::WorkspaceUI;
                draw->clrText=value[0]?Current::Text:Current::Accent;
                draw->clrTextBk=value[0]?Current::Panel:Current::Header;
                if(!value[0]) {
                    wchar_t label[1024]{};item.iSubItem=0;item.pszText=label;item.cchTextMax=1024;
                    SendMessageW(header->hwndFrom,LVM_GETITEMTEXTW,draw->nmcd.dwItemSpec,reinterpret_cast<LPARAM>(&item));
                    RECT bounds=draw->nmcd.rc;const int saved=SaveDC(draw->nmcd.hdc);
                    SetDCBrushColor(draw->nmcd.hdc,Current::Header);FillRect(draw->nmcd.hdc,&bounds,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
                    InflateRect(&bounds,-Scale(window,8),0);SetTextColor(draw->nmcd.hdc,Current::Accent);SetBkMode(draw->nmcd.hdc,TRANSPARENT);
                    DrawTextW(draw->nmcd.hdc,label,-1,&bounds,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
                    RestoreDC(draw->nmcd.hdc,saved);return CDRF_SKIPDEFAULT;
                }
                return CDRF_NEWFONT;
            }
        }
        if(header->code==TTN_GETDISPINFOW && header->hwndFrom==TabCtrl_GetToolTips(state->tabs))
        {
            auto* tip=reinterpret_cast<NMTTDISPINFOW*>(lp);const auto ids=state->view.OrderedIds();
            if(header->idFrom<ids.size())tip->lpszText=const_cast<wchar_t*>(state->view.Resolve(ids[header->idFrom])->displayName.c_str());
            return 0;
        }
        if(header->idFrom==Grid && (header->code==LVN_ITEMCHANGED || header->code==LVN_ODSTATECHANGED))
        {if(!state->selectionQueued)state->selectionQueued=PostMessageW(window,WM_APP+73,0,0)!=FALSE;return 0;}
        if(header->idFrom==Grid && (header->code==NM_CLICK || header->code==LVN_COLUMNCLICK))
        {
            const int column=header->code==NM_CLICK?reinterpret_cast<NMITEMACTIVATE*>(lp)->iSubItem:reinterpret_cast<NMLISTVIEW*>(lp)->iSubItem;
            if(header->code==NM_CLICK)state->activeRow=reinterpret_cast<NMITEMACTIVATE*>(lp)->iItem;
            if(header->code==LVN_COLUMNCLICK){
                if(column==0)Command(*state,SelectRows);
                else StartRange(*state,0,column-1,false,true,GetKeyState(VK_SHIFT)<0,GetKeyState(VK_CONTROL)<0);
            }
            if(column>0)UpdateColumnInspector(*state,column-1);
            InvalidateRect(state->grid,nullptr,FALSE);return 0;
        }
        if(header->idFrom==DatasetTabs && header->code==TCN_SELCHANGE)
        {const int index=TabCtrl_GetCurSel(state->tabs);const auto ids=state->view.OrderedIds();
         if(!FinishCell(*state,true)){const auto old=state->selected?std::find(ids.begin(),ids.end(),*state->selected):ids.end();TabCtrl_SetCurSel(state->tabs,old==ids.end()?-1:int(old-ids.begin()));return 0;}
         if(index>=0 && std::size_t(index)<ids.size()){state->selected=ids[index];FilterExplorer(*state);PopulateGrid(*state);}return 0;}
        if(header->idFrom==Grid && header->code==NM_CUSTOMDRAW)
        {
            auto* draw=reinterpret_cast<NMLVCUSTOMDRAW*>(lp);
            if(draw->nmcd.dwDrawStage==CDDS_PREPAINT)return CDRF_NOTIFYITEMDRAW;
            if(draw->nmcd.dwDrawStage==CDDS_ITEMPREPAINT)return CDRF_NOTIFYSUBITEMDRAW;
            if(draw->nmcd.dwDrawStage==(CDDS_ITEMPREPAINT|CDDS_SUBITEM))
            {
                using namespace Workflow::WorkspaceUI;
                const auto row=static_cast<int>(draw->nmcd.dwItemSpec);
                const bool selected=state->cells.contains(row,draw->iSubItem-1);
                draw->clrText=Current::Text;
                draw->clrTextBk=selected?(row==state->activeRow && draw->iSubItem==state->cursorCol+1?Current::Pressed:Current::Selected):row%2?Current::Panel:Current::Input;
                return CDRF_NEWFONT;
            }
        }
        if(header->idFrom==Grid && header->code==NM_DBLCLK)
        {const auto* clicked=reinterpret_cast<NMITEMACTIVATE*>(lp);BeginCell(*state,clicked->iItem,clicked->iSubItem);return 0;}
        if(header->idFrom==Grid && header->code==LVN_GETDISPINFOW)
        {
            auto* display=reinterpret_cast<NMLVDISPINFOW*>(lp);
            const auto* data=SelectedData(*state);
            if((display->item.mask&LVIF_TEXT) && data && display->item.iItem>=0 && std::size_t(display->item.iItem)<data->rows.size())
            {
                static thread_local std::wstring text;const auto& row=data->rows[std::size_t(display->item.iItem)];
                const int column=display->item.iSubItem;
                text=column==0?std::to_wstring(row.stableId):column>0 && std::size_t(column)<=data->columns.size()?
                    Wide(DataModel::FormatDatasetCell(data->columns[std::size_t(column-1)],row.cells[std::size_t(column-1)])):L"";
                display->item.pszText=text.data();
            }
            return 0;
        }
        break;
    }
    case WM_CONTEXTMENU:
        if(state&&state->transform&&state->transform->evolution&&HWND(wp)==GetDlgItem(window,CancelTask)){
            state->transform->evolution->toggle();return 0;
        }
    {
        const auto target=reinterpret_cast<HWND>(wp);
        if(target!=state->explorer && target!=state->grid)break;
        if(target==state->explorer && lp!=-1)
        {
            POINT hit{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            ScreenToClient(target,&hit);
            const auto row=SendMessageW(target,LB_ITEMFROMPOINT,0,MAKELPARAM(hit.x,hit.y));
            if(!HIWORD(row) && LOWORD(row)<state->visibleIds.size())
            {
                if(!FinishCell(*state,true))return 0;
                SendMessageW(target,LB_SETCURSEL,LOWORD(row),0);
                SendMessageW(window,WM_COMMAND,MAKEWPARAM(Explorer,LBN_SELCHANGE),reinterpret_cast<LPARAM>(target));
            }
        }
        const auto menu=CreatePopupMenu();const bool available=state->selected.has_value();
        const UINT flags=MF_STRING|(available?0:MF_GRAYED);
        if(target==state->explorer)
        {
            AppendMenuW(menu,MF_STRING,New,Tr(L"New Dataset",L"\u65b0\u589e\u8cc7\u6599\u96c6"));
            AppendMenuW(menu,flags,Rename,Tr(L"Rename (Inspector name)",L"\u91cd\u65b0\u547d\u540d\uff08\u5c6c\u6027\u540d\u7a31\uff09"));
            AppendMenuW(menu,flags,BindDataset,Tr(L"Visualize / Bind existing Dataset...",L"\u8996\u89ba\u5316\uff0f\u7d81\u5b9a\u65e2\u6709\u8cc7\u6599\u96c6"));
            AppendMenuW(menu,flags,Duplicate,Tr(L"Duplicate",L"\u8907\u88fd"));
            AppendMenuW(menu,flags,Delete,Tr(L"Delete",L"\u522a\u9664"));
        }
        else
        {
            AppendMenuW(menu,flags,SelectRows,Tr(L"Select all rows\tCtrl+A",L"\u5168\u9078\u6240\u6709\u5217\tCtrl+A"));
            const auto selectedFlags=!state->cells.empty()?flags:MF_GRAYED;
            AppendMenuW(menu,flags,InvertCells,Tr(L"Invert selection",L"反向選取"));
            AppendMenuW(menu,selectedFlags,ExportCells,Tr(L"Export rectangle…",L"匯出選取矩形…"));
            AppendMenuW(menu,selectedFlags,ClearCells,Tr(L"Set selected cells missing",L"選取儲存格設為缺失"));
            AppendMenuW(menu,selectedFlags,FillCells,Tr(L"Fill from top left",L"以左上角填滿選取範圍"));
            AppendMenuW(menu,selectedFlags,ReplaceCells,Tr(L"Replace exact values in selection…",L"取代選取範圍內完全相符的值…"));
            AppendMenuW(menu,selectedFlags,AbsoluteCells,Tr(L"Absolute value (keep column type)…",L"轉為絕對值（保留欄位型別）…"));
            AppendMenuW(menu,selectedFlags,ClearRows,Tr(L"Clear selection",L"\u6e05\u9664\u9078\u53d6"));
            AppendMenuW(menu,selectedFlags,TrimRows,Tr(L"Trim selected cells...",L"清理選取儲存格..."));
            AppendMenuW(menu,selectedFlags,Copy,Tr(L"Copy cells\tCtrl+C",L"複製儲存格\tCtrl+C"));
            AppendMenuW(menu,flags,PasteGrid,Tr(L"Paste cells...\tCtrl+V",L"\u6279\u6b21\u8cbc\u4e0a...\tCtrl+V"));
            AppendMenuW(menu,flags,Edit,Tr(L"Advanced editor / Paste / Columns...",L"\u9032\u968e\u7de8\u8f2f\uff0f\u8cbc\u4e0a\uff0f\u6b04\u4f4d\u2026"));
            AppendMenuW(menu,flags,TrimText,Tr(L"Trim text / Cancel cleanup",L"\u6e05\u7406\u6587\u5b57\uff0f\u53d6\u6d88\u6e05\u7406"));
            if(state->selected&&state->selected->value.starts_with("simulation.v1.")){
                auto run=state->view.Resolve(*state->selected);
                if(run&&run->dataset.columns.size()==3)
                    AppendMenuW(menu,selectedFlags,Scientific3D::MotionMenu,Tr(L"3D motion · simulation timeline…",L"3D 運動 · 模擬時間軸…"));
            }
            if(state->selected&&(state->selected->value.starts_with("geometry-")||state->selected->value.starts_with("region.v1.")))
            {
                auto rec=state->view.Resolve(*state->selected);
                bool plane=rec&&rec->dataset.lineage.size()==1&&rec->dataset.lineage.front().transformationId.find(";validated;plane-sample/v1 ")!=std::string::npos;
                AppendMenuW(menu,selectedFlags,Scientific3D::RestoreMenu,plane?Tr(L"Reopen source slice in 3D…",L"回到 3D 來源切片…"):Tr(L"Return to 3D editor…",L"回到 3D 編輯…"));
                if(plane&&rec->revision==1&&rec->dataset.lineage.front().transformationId.find(";grid1 ")!=std::string::npos){
                    AppendMenuW(menu,selectedFlags,Scientific3D::StackMenu,Tr(L"Reconstruct from all unedited 16-bit slices of this source…",L"重建同來源全部未編輯 16 位元切片…"));
                    AppendMenuW(menu,selectedFlags,Scientific3D::MaskMenu,Tr(L"Complete binary stack → voxel surface (outside = 0)…",L"完整 0/1 切片 → 體素表面（外部視為 0）…"));
                }
            }
            auto science=ModelMenu(state,flags);
            AppendMenuW(menu,MF_POPUP|flags,UINT_PTR(science),Tr(L"Scientific models",L"科學模型"));
            AppendMenuW(menu,flags,Transform,Tr(L"Sort / Filter / Transform...",L"\u6392\u5e8f\uff0f\u7be9\u9078\uff0f\u8f49\u63db\u2026"));
        }
        POINT point{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        if(point.x==-1 && point.y==-1){RECT r{};GetWindowRect(target,&r);point={r.left+12,r.top+32};}
        const int chosen=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,0,window,nullptr);
        DestroyMenu(menu);
        if(chosen==Scientific3D::MaskMenu||chosen==Scientific3D::StackMenu||chosen==Scientific3D::RestoreMenu||chosen==Scientific3D::MotionMenu)PostMessageW(state->owner,WM_COMMAND,chosen,0);
        else if(chosen)Command(*state,chosen);
        return 0;
    }
    case WM_DRAWITEM:
    {
        auto* item=reinterpret_cast<DRAWITEMSTRUCT*>(lp);
        if(item->CtlID==Explorer && item->CtlType==ODT_LISTBOX)
        {
            using namespace Workflow::WorkspaceUI;
            SetDCBrushColor(item->hDC,item->itemState&ODS_SELECTED?Current::Selected:Current::Panel);
            FillRect(item->hDC,&item->rcItem,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
            if(item->itemID!=UINT(-1)) {
                const auto length=SendMessageW(item->hwndItem,LB_GETTEXTLEN,item->itemID,0);
                if(length>=0){std::wstring text(std::size_t(length)+1,L'\0');SendMessageW(item->hwndItem,LB_GETTEXT,item->itemID,reinterpret_cast<LPARAM>(text.data()));
                    RECT bounds=item->rcItem;InflateRect(&bounds,-Scale(window,Workflow::WorkspaceUI::Metrics.spacingLarge),0);SetBkMode(item->hDC,TRANSPARENT);SetTextColor(item->hDC,Current::Text);
                    const auto old=SelectObject(item->hDC,reinterpret_cast<HFONT>(SendMessageW(item->hwndItem,WM_GETFONT,0,0)));
                    DrawTextW(item->hDC,text.c_str(),int(length),&bounds,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);SelectObject(item->hDC,old);}
            }
            if(item->itemState&ODS_FOCUS)DrawFocusRect(item->hDC,&item->rcItem);return TRUE;
        }
        if(item->CtlID==EmptyIcon)
        {Workflow::WorkspaceUI::Native::DrawLineIcon(item->hDC,item->rcItem,Workflow::WorkspaceUI::Native::LineIcon::Data,Workflow::WorkspaceUI::Current::Accent);return TRUE;}
        if(item->CtlType!=ODT_BUTTON)break;
        using namespace Workflow::WorkspaceUI;
        const bool disabled=(item->itemState&ODS_DISABLED)!=0;
        Native::DrawRoundedSurface(item->hDC,item->rcItem,GetDpiForWindow(window),
            item->itemState&ODS_SELECTED?Current::Pressed:GetPropW(item->hwndItem,L"BasicS.Hover")?Current::Hover:Current::Panel,
            item->itemState&ODS_FOCUS?Current::Accent:Current::ControlBorder);
        const auto old=SelectObject(item->hDC,reinterpret_cast<HFONT>(SendMessageW(item->hwndItem,WM_GETFONT,0,0)));
        const auto caption=ReadText(item->hwndItem);auto text=item->rcItem;InflateRect(&text,-Scale(window,8),0);
        SetBkMode(item->hDC,TRANSPARENT);SetTextColor(item->hDC,disabled?Current::DisabledText:Current::Text);
        DrawTextW(item->hDC,caption.c_str(),-1,&text,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        if(item->itemState&ODS_FOCUS){InflateRect(&text,-2,-4);DrawFocusRect(item->hDC,&text);}SelectObject(item->hDC,old);return TRUE;
    }
    case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:
    {const auto dc=reinterpret_cast<HDC>(wp);SetTextColor(dc,Workflow::WorkspaceUI::Current::Text);SetBkColor(dc,Workflow::WorkspaceUI::Current::Panel);SetDCBrushColor(dc,Workflow::WorkspaceUI::Current::Panel);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
    case WM_ERASEBKGND:{RECT rect{};GetClientRect(window,&rect);const auto dc=reinterpret_cast<HDC>(wp);SetDCBrushColor(dc,Workflow::WorkspaceUI::Current::Background);FillRect(dc,&rect,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));return 1;}
    case WM_CLOSE:SendMessageW(state->owner,WM_CLOSE,0,0);return 0;
    case WM_DESTROY:KillTimer(window,3);if(state->transform)state->transform->stop.request_stop();KillTimer(window,1);KillTimer(window,2);if(state->cleanup)state->cleanup->stop.request_stop();if(state->summary)state->summary->stop.request_stop();return 0;
    case WM_NCDESTROY:SetWindowLongPtrW(window,GWLP_USERDATA,0);if(activeWindow==window)activeWindow=nullptr;if(state->ownsLifetime)delete state;return DefWindowProcW(window,message,wp,lp);
    }
    return DefWindowProcW(window,message,wp,lp);
}
LRESULT CALLBACK Procedure(HWND window,UINT message,WPARAM wp,LPARAM lp)
{
    try{return Dispatch(window,message,wp,lp);}
    catch(const std::exception& error)
    {auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(window,GWLP_USERDATA));if(state)Message(*state,Wide(error.what()));return message==WM_CREATE?-1:0;}
}
}
std::vector<uint32_t> ScientificSnapshotPixels(const Application::DatasetRecord& r,int width,int height,double progress){
    if(width<=0||height<=0||size_t(width)*height>64000000||r.revision!=1||
       r.dataset.lineage.size()!=1||!PairPlot(r.dataset.lineage[0].transformationId))
        throw std::invalid_argument("Invalid scientific preview");
    auto src=PlotSnapshot(r,false,false,progress);
    constexpr int w=1100,h=720;
    if(width==w&&height==h)return src;
    // Preserve aspect ratio. Only resample display pixels, never the registered data.
    std::vector<uint32_t> dst(size_t(width)*height,0xffffffffu);
    double scale=std::min(double(width)/w,double(height)/h);
    int targetW=std::max(1,int(w*scale)),targetH=std::max(1,int(h*scale));
    int offsetX=(width-targetW)/2,offsetY=(height-targetH)/2;
    for(int y=0;y<targetH;y++){
        double v=std::clamp((y+.5)*h/targetH-.5,0.,h-1.);
        int iy=int(v),jy=std::min(iy+1,h-1);
        for(int x=0;x<targetW;x++){
            double u=std::clamp((x+.5)*w/targetW-.5,0.,w-1.);
            int ix=int(u),jx=std::min(ix+1,w-1);
            uint32_t pixel=0xff000000;
            for(int shift:{0,8,16}){
                auto mix=[&](int row){return std::lerp(double((src[row*w+ix]>>shift)&255),
                    double((src[row*w+jx]>>shift)&255),u-ix);};
                pixel|=uint32_t(std::lerp(mix(iy),mix(jy),v-iy)+.5)<<shift;
            }
            dst[size_t(y+offsetY)*width+x+offsetX]=pixel;
        }
    }
    return dst;
}
HWND CreateDataWorkspace(HWND owner,Application::LiveDocumentController& document,UINT saveCommand,UINT openCommand,std::function<void()> changed,std::function<void(std::string)> manage)
{
    if(activeWindow && IsWindow(activeWindow))return activeWindow;
    WNDCLASSW wc{};wc.lpfnWndProc=Procedure;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=kClass;wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    if(!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return nullptr;
    auto state=std::make_unique<State>();state->live=&document;state->owner=owner;state->save=saveCommand;state->open=openCommand;state->changed=std::move(changed);state->manage=std::move(manage);
    activeWindow=CreateWindowExW(WS_EX_CONTROLPARENT,kClass,L"Data Workspace",WS_CHILD|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,
        0,0,1,1,owner,nullptr,GetModuleHandleW(nullptr),state.get());
    if(activeWindow){state->ownsLifetime=true;state.release();}
    return activeWindow;
}
bool SelectedStudyRow(HWND workspace,std::string& source,std::uint64_t& revision,std::uint64_t& row)
{
    if(!workspace||!IsWindowVisible(workspace))return false;
    auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(workspace,GWLP_USERDATA));
    if(!s||!s->selected||s->revision!=s->live->Revision()||s->editRow>=0||s->dragging||
       s->drafts.contains(*s->selected)||s->cells.empty()||s->activeRow<0)return false;
    auto r=s->view.Resolve(*s->selected);
    if(!r||size_t(s->activeRow)>=r->dataset.rows.size())return false;
    source=r->id.value;revision=r->revision;row=r->dataset.rows[s->activeRow].stableId;
    return true;
}
bool SelectDataSource(HWND workspace,const std::string& source,std::uint64_t revision){
    auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(workspace,GWLP_USERDATA));
    if(!s||s->revision!=s->live->Revision()||s->editRow>=0||s->dragging||s->transform||s->cleanup)return false;
    Application::DatasetId id{source};auto r=s->view.Resolve(id);
    if(!r||r->revision!=revision||s->drafts.contains(id))return false;
    if(s->selected==id)return true;
    if(!s->cells.empty()||ListView_GetSelectedCount(s->grid)||
        (s->selected&&s->drafts.contains(*s->selected)))return false;
    s->selected=id;Refresh(*s);return s->selected==id;
}
bool LocateStudyRow(HWND workspace,const std::string& source,std::uint64_t revision,std::uint64_t row,bool motion)
{
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(workspace,GWLP_USERDATA));
    if(!state||state->revision!=state->live->Revision()||state->editRow>=0||state->dragging)return false;
    Application::DatasetId id{source};
    auto record=state->view.Resolve(id);
    if(!record||record->revision!=revision||state->drafts.contains(id))return false;
    if(state->selected!=id){
        if((!state->cells.empty()||ListView_GetSelectedCount(state->grid))&&
           ((!motion&&!source.starts_with("geometry-"))||(state->selected&&state->drafts.contains(*state->selected))))return false;
        state->selected=id;Refresh(*state);
        record=state->view.Resolve(id);
    }
    if(!record||state->selected!=id||!IsWindowVisible(state->grid))return false;
    const auto& rows=record->dataset.rows;
    for(size_t i=0;i<rows.size();i++)if(rows[i].stableId==row){
        if(!ListView_EnsureVisible(state->grid,int(i),FALSE))return false;
        if((motion||source.starts_with("geometry-"))&&!StartRange(*state,int(i),0,true,false,false,false))return false;
        SetFocus(state->grid);
        SetWindowTextW(state->status,(L"3D · "+record->displayName+L" · ID "+std::to_wstring(row)+L" · #"+std::to_wstring(i+1)).c_str());
        return true;
    }
    return false;
}
void RefreshDataWorkspace(HWND workspace)
{
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(workspace,GWLP_USERDATA));
    if(!state)return;
    if(state->revision!=state->live->Revision())Refresh(*state);
    if(state->appliedLanguage!=int(GetUILanguage())){state->appliedLanguage=int(GetUILanguage());Relocalize(*state);}
    // Refresh native theme handles as well as client colors after Appearance changes.
    // A retained child workspace must not keep its previous light header/scrollbar theme.
    const auto dpi=GetDpiForWindow(workspace);
    const auto rowHeight=Workflow::WorkspaceUI::Current::metrics.rowHeight;
    if(state->appliedBackground!=Workflow::WorkspaceUI::Current::Background || state->appliedDpi!=dpi || state->appliedRowHeight!=rowHeight)
    {
        state->appliedBackground=Workflow::WorkspaceUI::Current::Background;
        state->appliedDpi=dpi;state->appliedRowHeight=rowHeight;
        for(HWND child=GetWindow(workspace,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT))
            Workflow::WorkspaceUI::Native::ApplyControl(child);
        RedrawWindow(workspace,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_FRAME);
    }
    Layout(*state);
}
void TransformDataWorkspace(HWND workspace)
{
 if(!workspace || !IsWindow(workspace))return;
 auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(workspace,GWLP_USERDATA));
 if(state)Command(*state,Transform);
}
bool CanChangeDataWorkspaceProject(HWND workspace)
{
    if(!workspace || !IsWindow(workspace))return true;
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(workspace,GWLP_USERDATA));
    if(!state || !FinishCell(*state,true))return state==nullptr;
    for(const auto& [id,draft]:state->drafts)if(draft.dirty)
    {
        state->selected=id;PopulateGrid(*state);
        MessageBoxW(state->owner,Tr(L"Apply or discard your Data Workspace drafts before saving, opening, creating or closing the project.",
            L"\u8acb\u5148\u5957\u7528\u6216\u6368\u68c4\u8cc7\u6599\u8349\u7a3f\uff0c\u518d\u5132\u5b58\u3001\u958b\u555f\u3001\u65b0\u5efa\u6216\u95dc\u9589\u5c08\u6848\u3002"),L"Data Workspace draft",MB_OK|MB_ICONINFORMATION);
        return false;
    }
    return true;
}
bool TranslateDataWorkspaceMessage(MSG& message)
{
    if(!activeWindow || (message.hwnd!=activeWindow && !IsChild(activeWindow,message.hwnd)))return false;
    if(message.message==WM_KEYDOWN)
    {
        const bool control=(GetKeyState(VK_CONTROL)&0x8000)!=0;
        wchar_t kind[32]{};GetClassNameW(message.hwnd,kind,32);
        const bool text=_wcsicmp(kind,L"Edit")==0;
        int command=0;
        if(control && message.wParam=='S')command=Save;
        if(control && message.wParam=='O')command=Open;
        if(control && !text && message.wParam=='Z')command=Undo;
        if(control && !text && message.wParam=='Y')command=Redo;
        if(control && message.hwnd==GetDlgItem(activeWindow,Grid)&&message.wParam=='A')command=SelectRows;
        if(control && !text && message.wParam=='C')command=Copy;
        if(control && message.hwnd==GetDlgItem(activeWindow,Grid)&&message.wParam=='V')command=PasteGrid;
        if(!control && !text && message.wParam==VK_F2){SendMessageW(activeWindow,WM_APP+72,0,0);return true;}
        if(command){SendMessageW(activeWindow,WM_COMMAND,MAKEWPARAM(command,BN_CLICKED),0);return true;}
    }
    return IsDialogMessageW(activeWindow,&message)!=FALSE;
}
// Statistics source handoff uses the same document revision and registry.
#include "StatisticsWorkspace.inl"
#include "ChartProbe.inl"
}
