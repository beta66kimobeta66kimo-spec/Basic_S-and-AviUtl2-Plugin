#define WIN32_LEAN_AND_MEAN
#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/StandaloneDatasetTableEditorDialog.h"

#include "DatasetInspection.h"
#include "Application/DataTaskExecutor.h"
#include "DatasetStatistics.h"
#include "DelimitedTextParser.h"
#include "UIStrings.h"
#include "Workflow/WorkflowControlLayout.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <commctrl.h>
#include <uxtheme.h>
#include <objbase.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <limits>
#include <string>

namespace
{
constexpr wchar_t kClassName[] = L"BasicSDatasetTableEditor";
enum : int { IdTable=10, IdColumn, IdValue, IdSet, IdMissing, IdAdd,
    IdDelete, IdRename, IdStatus, IdApply, IdCancel, IdSummary,IdAddColumn,IdDeleteColumn,IdUnit,IdPaste };
constexpr UINT_PTR kSummaryTimer=0x4753;
struct SummaryJob
{
    std::stop_source cancellation;
    std::atomic<bool> done=false;
    std::atomic<unsigned> progress=0;
    std::uint64_t generation=0;
    DataModel::DescriptiveStatisticsResult result;
    std::string failure;
};

constexpr UINT_PTR kPasteTimer=0x4754;
struct PasteJob{
    std::stop_source cancellation;
    std::atomic<bool> done=false;
    std::atomic<unsigned> progress=0;
    std::optional<Application::DatasetTableDraft> draft;
    Application::DatasetTableEditResult result;
    std::uint64_t generation=0;
};
struct Session
{
    explicit Session(const Application::DatasetRecord& record) : draft(record) {}
    Application::DatasetTableDraft draft;
    std::optional<Application::DatasetTableDraft> accepted;
    HWND window{},table{},column{},value{},status{};
    bool done=false;
    bool validateOnRegistryApply=false;
    std::uint64_t generation=0;
    std::shared_ptr<SummaryJob> summary;
    std::shared_ptr<PasteJob> paste;
};

Session* State(HWND window) noexcept
{ return reinterpret_cast<Session*>(GetWindowLongPtrW(window,GWLP_USERDATA)); }

int Scale(HWND window,int value)
{const UINT dpi=window?GetDpiForWindow(window):96;return Workflow::WorkspaceUI::Scale(value,dpi?static_cast<int>(dpi):96);}

std::wstring Wide(std::string_view text)
{if(text.empty())return{};const int size=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),nullptr,0);if(size<=0)return{};std::wstring value(static_cast<std::size_t>(size),L'\0');MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),value.data(),size);return value;}

std::string Narrow(std::wstring_view text)
{if(text.empty())return{};const int size=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),nullptr,0,nullptr,nullptr);if(size<=0)return{};std::string value(static_cast<std::size_t>(size),'\0');WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),value.data(),size,nullptr,nullptr);return value;}

std::string Text(HWND control)
{const int length=GetWindowTextLengthW(control);std::wstring value(static_cast<std::size_t>(length)+1,L'\0');if(length)GetWindowTextW(control,value.data(),length+1);value.resize(static_cast<std::size_t>(length));return Narrow(value);}

HWND Add(HWND parent,const wchar_t* kind,const wchar_t* text,DWORD style,int id)
{const DWORD tab=std::wcscmp(kind,L"STATIC")==0?0:WS_TABSTOP;HWND result=CreateWindowExW(0,kind,text,WS_CHILD|WS_VISIBLE|tab|style,0,0,1,1,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);Workflow::WorkspaceUI::Native::ApplyControl(result);SetWindowTheme(result,Workflow::WorkspaceUI::Native::ThemeName(),nullptr);return result;}

void Relocalize(Session& state)
{
    SetWindowTextW(state.window,GetString(UIStringKey::DataTableEditor).data());
    const std::array labels{std::pair{IdSet,UIStringKey::SetCell},std::pair{IdMissing,UIStringKey::SetMissing},std::pair{IdAdd,UIStringKey::AddRow},std::pair{IdDelete,UIStringKey::DeleteRow},std::pair{IdRename,UIStringKey::RenameColumn},std::pair{IdApply,UIStringKey::Apply},std::pair{IdCancel,UIStringKey::Cancel}};
    for(const auto& [id,key]:labels)SetWindowTextW(GetDlgItem(state.window,id),GetString(key).data());
    SetWindowTextW(GetDlgItem(state.window,IdSummary),GetUILanguage()==UILanguage::TraditionalChinese?
        L"\u6458\u8981 / \u53d6\u6d88":L"Summary / Cancel");
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    SetWindowTextW(GetDlgItem(state.window,IdAddColumn),zh?L"\u65b0\u589e\u6b04":L"Add column");
    SetWindowTextW(GetDlgItem(state.window,IdDeleteColumn),zh?L"\u522a\u9664\u6b04":L"Delete column");
    SetWindowTextW(GetDlgItem(state.window,IdUnit),zh?L"\u8a2d\u5b9a\u55ae\u4f4d":L"Set unit");
    SetWindowTextW(GetDlgItem(state.window,IdPaste),zh?L"\u6279\u6b21\u8cbc\u4e0a":L"Paste cells");
}

DataModel::DatasetPresentationTerms Terms()
{return {Narrow(GetString(UIStringKey::MissingValue)),Narrow(GetString(UIStringKey::AbsentValue)),Narrow(GetString(UIStringKey::UndefinedValue)),Narrow(GetString(UIStringKey::PositiveInfinityValue)),Narrow(GetString(UIStringKey::NegativeInfinityValue)),Narrow(GetString(UIStringKey::InvalidValue))};}

std::wstring CellText(const DataModel::TypedDataset& dataset,std::size_t row,std::size_t column)
{if(row>=dataset.rows.size()||column>=dataset.columns.size()||column>=dataset.rows[row].cells.size())return std::wstring(GetString(UIStringKey::AbsentValue));return Wide(DataModel::FormatDatasetCell(dataset.columns[column],dataset.rows[row].cells[column],Terms()));}

void Refresh(Session& state)
{ListView_SetItemCountEx(state.table,static_cast<int>(state.draft.Dataset().rows.size()),LVSICF_NOINVALIDATEALL|LVSICF_NOSCROLL);InvalidateRect(state.table,nullptr,FALSE);}

void Status(Session& state,std::wstring_view text)
{SetWindowTextW(state.status,std::wstring(text).c_str());}

void InitializeColumns(Session& state)
{
    while(ListView_DeleteColumn(state.table,0)){}
    SendMessageW(state.column,CB_RESETCONTENT,0,0);
    int index=0;
    for(const auto& column:state.draft.Dataset().columns)
    {
        const auto label=Wide(column.displayName.empty()?column.id:column.displayName)+L" ["+Wide(DataModel::DatasetValueTypeName(column.valueType))+L"]"+(column.unit?L" ("+Wide(*column.unit)+L")":L"");
        LVCOLUMNW native{};native.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_SUBITEM;
        native.cx=(std::clamp)(Scale(state.window,32+static_cast<int>(label.size())*8),Scale(state.window,130),Scale(state.window,360));
        native.pszText=const_cast<wchar_t*>(label.c_str());native.cchTextMax=static_cast<int>(label.size()+1);native.iSubItem=index;
        ListView_InsertColumn(state.table,index,&native);
        SendMessageW(state.column,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));++index;
    }
    if(index>0)SendMessageW(state.column,CB_SETCURSEL,0,0);
}

void Layout(Session& state)
{
    const std::array actionIds{IdSet,IdMissing,IdAdd,IdDelete,IdRename,IdSummary,IdAddColumn,IdDeleteColumn,IdUnit,IdPaste};
    RECT client{};GetClientRect(state.window,&client);const int margin=Scale(state.window,12),gap=Scale(state.window,8),row=Scale(state.window,Workflow::WorkspaceUI::Current::metrics.controlHeight);const int clientWidth=static_cast<int>(client.right-client.left),clientHeight=static_cast<int>(client.bottom-client.top);const int width=(std::max)(0,clientWidth-margin*2);
    const int actionColumns=(std::max)(1,(width+gap)/(Scale(state.window,110)+gap));
    const int actionRows=(int(actionIds.size())+actionColumns-1)/actionColumns;
    const int footerHeight=row*(2+actionRows)+gap*(1+actionRows);const int tableHeight=(std::max)(Scale(state.window,120),clientHeight-margin*2-footerHeight-gap);int y=margin;
    MoveWindow(state.table,margin,y,width,tableHeight,FALSE);y+=tableHeight+gap;
    const int selector=(std::min)(Scale(state.window,260),width*2/5);
    MoveWindow(state.column,margin,y,selector,Workflow::CalculateComboBoxWindowHeight(row,Scale(state.window,22),state.draft.Dataset().columns.size()),FALSE);
    MoveWindow(state.value,margin+selector+gap,y,(std::max)(0,width-selector-gap),row,FALSE);y+=row+gap;
    const int actionWidth=(std::max)(0,(width-gap*(actionColumns-1))/actionColumns);
    for(std::size_t i=0;i<actionIds.size();++i)MoveWindow(GetDlgItem(state.window,actionIds[i]),
        margin+int(i%actionColumns)*(actionWidth+gap),y+int(i/actionColumns)*(row+gap),actionWidth,row,FALSE);
    y+=actionRows*(row+gap);
    const int button=Scale(state.window,110);MoveWindow(state.status,margin,y,(std::max)(0,width-button*2-gap*2),row,FALSE);MoveWindow(GetDlgItem(state.window,IdApply),client.right-margin-button*2-gap,y,button,row,FALSE);MoveWindow(GetDlgItem(state.window,IdCancel),client.right-margin-button,y,button,row,FALSE);
    RedrawWindow(state.window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_NOERASE);
}

const wchar_t* TaskText(const wchar_t* en,const wchar_t* zh)
{return GetUILanguage()==UILanguage::TraditionalChinese?zh:en;}
std::wstring SummaryNumber(double value)
{
    char text[64];const auto converted=std::to_chars(text,text+sizeof(text),value,
        std::chars_format::general,std::numeric_limits<double>::max_digits10);
    return converted.ec==std::errc{}?Wide(std::string_view(text,converted.ptr)):L"?";
}
void StartSummary(Session& state)
{
    if(state.summary && !state.summary->done.load())
    {state.summary->cancellation.request_stop();return;}
    const auto column=static_cast<int>(SendMessageW(state.column,CB_GETCURSEL,0,0));
    const auto& data=state.draft.Dataset();
    if(column<0 || static_cast<std::size_t>(column)>=data.columns.size())return;
    MEMORYSTATUSEX memory{sizeof(memory)};GlobalMemoryStatusEx(&memory);
    const std::uint64_t perRow=sizeof(DataModel::DatasetRow)+
        data.columns.size()*sizeof(DataModel::DatasetCell)+64ULL;
    const std::uint64_t budget=512ULL*1024*1024;
    if(data.rows.size()>budget/perRow || memory.ullAvailPhys<budget)
    {Status(state,TaskText(L"Insufficient resource budget for analysis.",L"\u5206\u6790\u8cc7\u6e90\u9810\u7b97\u4e0d\u8db3\u3002"));return;}
    try
    {
        auto& executor=Application::SharedDataTaskExecutor();
        auto job=std::make_shared<SummaryJob>();job->generation=state.generation;
        Application::DatasetReadSnapshot snapshot({state.draft.Id(),L"",state.draft.BaseRevision(),data,{}});
        const auto columnId=data.columns[static_cast<std::size_t>(column)].id;
        const bool submitted=executor.Submit([job,snapshot=std::move(snapshot),columnId](std::stop_token stopping)
        {
            try
            {
                DataModel::StatisticsExecutionControl control;
                control.cancelled=[&]{return stopping.stop_requested() || job->cancellation.stop_requested();};
                control.progress=[&](std::size_t complete,std::size_t total)
                    {job->progress.store(total?static_cast<unsigned>(complete*100/total):100);};
                job->result=DataModel::ComputeDescriptiveStatistics(snapshot.Dataset(),columnId,
                    {0.25,0.5,0.75},DataModel::MissingValuePolicy::Exclude,nullptr,&control);
            }
            catch(const std::exception& error){job->failure=error.what();}
            catch(...){job->failure="Analysis failed.";}
            job->done.store(true,std::memory_order_release);
        },data.rows.size()*perRow,Application::DataTaskExecutor::Priority::Interactive);
        if(!submitted){Status(state,TaskText(L"Analysis queue or memory budget is full.",L"\u5206\u6790\u4f47\u5217\u6216\u8a18\u61b6\u9ad4\u9810\u7b97\u5df2\u6eff\u3002"));return;}
        state.summary=std::move(job);
        SetTimer(state.window,kSummaryTimer,50,nullptr);
        Status(state,TaskText(L"Analysis running...",L"\u5206\u6790\u4e2d..."));
    }
    catch(const std::exception& error){Status(state,Wide(error.what()));}
}

LRESULT CALLBACK Procedure(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    auto* state=State(window);
    if(message==WM_CREATE)
    {
        state=static_cast<Session*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);state->window=window;SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(state));
        state->table=Add(window,WC_LISTVIEWW,L"",LVS_REPORT|LVS_OWNERDATA|LVS_SINGLESEL|WS_BORDER|WS_VSCROLL|WS_HSCROLL,IdTable);ListView_SetExtendedListViewStyle(state->table,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_HEADERDRAGDROP);ListView_SetBkColor(state->table,Workflow::WorkspaceUI::Current::Input);ListView_SetTextBkColor(state->table,Workflow::WorkspaceUI::Current::Input);ListView_SetTextColor(state->table,Workflow::WorkspaceUI::Current::Text);
        state->column=Add(window,WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|WS_VSCROLL,IdColumn);state->value=Add(window,L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL,IdValue);
        for(const int id:{IdSet,IdMissing,IdAdd,IdDelete,IdRename,IdApply,IdCancel,IdSummary,IdAddColumn,IdDeleteColumn,IdUnit,IdPaste})Add(window,L"BUTTON",L"",BS_PUSHBUTTON,id);
        state->status=Add(window,L"STATIC",L"",SS_LEFT|SS_CENTERIMAGE,IdStatus);InitializeColumns(*state);Relocalize(*state);Refresh(*state);Layout(*state);return 0;
    }
    if(!state)return DefWindowProcW(window,message,wParam,lParam);
    switch(message)
    {
    case WM_SIZE:Layout(*state);return 0;
    case WM_TIMER:
        if(wParam==kPasteTimer&&state->paste){
            auto job=state->paste;
            if(!job->done.load(std::memory_order_acquire)){
                auto progress=job->progress.load();
                Status(*state,progress<100?std::wstring(TaskText(L"Parsing TSV ",L"\u89e3\u6790\u8cbc\u4e0a\u8cc7\u6599 "))+std::to_wstring(progress)+L"%":
                    TaskText(L"Validating cells...",L"\u9a57\u8b49\u5132\u5b58\u683c\u4e2d\u2026"));
                return 0;
            }
            KillTimer(window,kPasteTimer);
            state->paste.reset();
            Relocalize(*state);
            if(job->cancellation.stop_requested()||state->generation!=job->generation)
                Status(*state,TaskText(L"Paste cancelled. Draft unchanged.",L"\u8cbc\u4e0a\u5df2\u53d6\u6d88\uff0c\u8349\u7a3f\u672a\u8b8a\u66f4\u3002"));
            else if(!job->result.Succeeded())Status(*state,Wide(job->result.diagnostic));
            else{
                state->draft=std::move(*job->draft);
                ++state->generation;
                Refresh(*state);
                Status(*state,TaskText(L"Pasted to draft. Apply to save.",L"\u5df2\u8cbc\u4e0a\u81f3\u8349\u7a3f\uff0c\u8acb\u5957\u7528\u4ee5\u5132\u5b58\u3002"));
            }
            return 0;
        }
        if(wParam==kSummaryTimer && state->summary)
        {
            auto job=state->summary;
            if(!job->done.load(std::memory_order_acquire))
            {Status(*state,std::wstring(TaskText(L"Analysis: ",L"\u5206\u6790\uff1a"))+std::to_wstring(job->progress.load())+L"%");return 0;}
            KillTimer(window,kSummaryTimer);state->summary.reset();
            if(job->generation!=state->generation || job->cancellation.stop_requested())
                Status(*state,TaskText(L"Analysis cancelled or draft changed; result discarded.",L"\u5206\u6790\u5df2\u53d6\u6d88\u6216\u8349\u7a3f\u5df2\u8b8a\u66f4\uff0c\u7d50\u679c\u4e0d\u63a1\u7528\u3002"));
            else if(!job->failure.empty())Status(*state,Wide(job->failure));
            else if(!job->result.IsReady())Status(*state,Wide(job->result.diagnostic));
            else Status(*state,L"N="+std::to_wstring(job->result.validCount)+L"  Mean="+
                SummaryNumber(job->result.mean)+L"  s\u00b2="+
                (job->result.sampleVariance?SummaryNumber(*job->result.sampleVariance):L"undefined"));
            return 0;
        }
        break;
    case WM_DESTROY:
        KillTimer(window,kPasteTimer);
        if(state->paste)state->paste->cancellation.request_stop();
        KillTimer(window,kSummaryTimer);
        if(state->summary)state->summary->cancellation.request_stop();
        return 0;
    case WM_DPICHANGED:if(const RECT* suggested=reinterpret_cast<const RECT*>(lParam))SetWindowPos(window,nullptr,suggested->left,suggested->top,suggested->right-suggested->left,suggested->bottom-suggested->top,SWP_NOACTIVATE|SWP_NOZORDER);Layout(*state);return 0;
    case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(lParam)->ptMinTrackSize={Scale(window,720),Scale(window,480)};return 0;
    case WM_NOTIFY:
    {const auto* note=reinterpret_cast<NMHDR*>(lParam);
     if(note->idFrom==IdTable && note->code==LVN_KEYDOWN &&
        reinterpret_cast<NMLVKEYDOWN*>(lParam)->wVKey=='V' && (GetKeyState(VK_CONTROL)&0x8000))
     {PostMessageW(window,WM_COMMAND,MAKEWPARAM(IdPaste,BN_CLICKED),0);return 0;}
     if(note->idFrom==IdTable&&note->code==NM_CUSTOMDRAW) {
        auto* draw=reinterpret_cast<NMLVCUSTOMDRAW*>(lParam);
        if(draw->nmcd.dwDrawStage==CDDS_PREPAINT)return CDRF_NOTIFYITEMDRAW;
        if(draw->nmcd.dwDrawStage==CDDS_ITEMPREPAINT)return CDRF_NOTIFYSUBITEMDRAW;
        if(draw->nmcd.dwDrawStage==(CDDS_ITEMPREPAINT|CDDS_SUBITEM)) {
            using namespace Workflow::WorkspaceUI;
            const auto row=static_cast<std::size_t>(draw->nmcd.dwItemSpec);
            const auto column=static_cast<std::size_t>(draw->iSubItem);
            const auto& data=state->draft.Dataset();
            const bool selected=(ListView_GetItemState(state->table,static_cast<int>(row),LVIS_SELECTED)&LVIS_SELECTED)!=0;
            draw->clrText=Current::Text;draw->clrTextBk=selected?Current::Selected:row%2?Current::Panel:Current::Input;
            if(row<data.rows.size()&&column<data.rows[row].cells.size()) {
                const auto status=data.rows[row].cells[column].status;
                if(status!=DataModel::DatasetCellStatus::Finite)draw->clrText=Current::SecondaryText;
            }
            return CDRF_NEWFONT;
        }
     }
     const auto* header=reinterpret_cast<NMHDR*>(lParam);if(header->idFrom==IdTable&&header->code==LVN_GETDISPINFOW){auto* display=reinterpret_cast<NMLVDISPINFOW*>(lParam);if((display->item.mask&LVIF_TEXT)!=0&&display->item.iItem>=0&&display->item.iSubItem>=0){static thread_local std::wstring text;text=CellText(state->draft.Dataset(),static_cast<std::size_t>(display->item.iItem),static_cast<std::size_t>(display->item.iSubItem));display->item.pszText=text.data();}}return 0;}
    case WM_COMMAND:
    {
        const int id=LOWORD(wParam);
        if(state->paste&&id!=IdCancel){
            if(id==IdPaste)state->paste->cancellation.request_stop();
            else if(HIWORD(wParam)==BN_CLICKED)Status(*state,TaskText(L"Finish or cancel paste first.",L"\u8acb\u5148\u5b8c\u6210\u6216\u53d6\u6d88\u8cbc\u4e0a\u3002"));
            return 0;
        }
        if(id==IdSummary){StartSummary(*state);return 0;}
        if(id==IdColumn && HIWORD(wParam)==CBN_SELCHANGE)
        {++state->generation;if(state->summary)state->summary->cancellation.request_stop();return 0;}
        if(id==IdCancel){state->done=true;DestroyWindow(window);return 0;}if(id==IdApply){if(!state->validateOnRegistryApply&&!state->draft.Dataset().IsValid()){Status(*state,GetString(UIStringKey::DatasetValidationFailed));return 0;}state->accepted=std::move(state->draft);state->done=true;DestroyWindow(window);return 0;}
        const int row=ListView_GetNextItem(state->table,-1,LVNI_SELECTED);const int column=static_cast<int>(SendMessageW(state->column,CB_GETCURSEL,0,0));Application::DatasetTableEditResult result;
        if(id==IdPaste)
        {
            if(column<0){Status(*state,GetString(UIStringKey::SelectRowAndColumn));return 0;}
            std::wstring clipboard;
            if(OpenClipboard(window))
            {
                const auto memory=GetClipboardData(CF_UNICODETEXT);
                const auto bytes=memory?GlobalSize(memory):0;
                if(bytes && bytes<=2u*(16u*1024*1024+32u))
                {
                    const auto* text=static_cast<const wchar_t*>(GlobalLock(memory));
                    if(text)
                    {
                        const auto capacity=bytes/sizeof(wchar_t);
                        const auto length=wcsnlen_s(text,capacity);
                        if(length<capacity)clipboard.assign(text,length);
                        GlobalUnlock(memory);
                    }
                }
                CloseClipboard();
            }
            if(clipboard.empty()){Status(*state,TaskText(L"Empty or oversized clipboard.",L"\u526a\u8cbc\u7c3f\u7a7a\u767d\u6216\u5167\u5bb9\u904e\u5927\u3002"));return 0;}
            const int missing=MessageBoxW(window,L"Treat empty fields and <missing> as Missing?\nYes: explicit Missing states.\nNo: preserve text literally; invalid numeric cells reject the entire paste.\nChanges remain in the draft until Apply.",
                L"Paste missing-value policy",MB_YESNOCANCEL|MB_ICONQUESTION);
            if(missing==IDCANCEL)return 0;
            try{
                const auto first=row<0?state->draft.Dataset().rows.size():std::size_t(row);
                const auto width=state->draft.Dataset().columns.size();
                auto job=std::make_shared<PasteJob>();
                job->generation=state->generation;
                job->draft.emplace(state->draft);
                // Upper estimate including input, parsed TSV, detached blocks and new rows.
                std::uint64_t lines=1,tabs=0;
                wchar_t previous=0;
                for(wchar_t ch:clipboard){
                    if(ch==L'\r'||(ch==L'\n'&&previous!=L'\r'))++lines;
                    if(ch==L'\t')++tabs;
                    previous=ch;
                }
                const auto fields=lines+tabs;
                const auto bytes=clipboard.size()*10ULL+fields*64ULL+lines*96ULL+
                    (lines+512)*width*sizeof(DataModel::DatasetCell);
                auto task=[job,first,column,missing,text=std::move(clipboard)](std::stop_token stopping){
                    try{
                        std::stop_callback onStop(stopping,[&]{job->cancellation.request_stop();});
                        DataImport::ParseControl ctrl;
                        ctrl.cancelled=[&]{return job->cancellation.stop_requested();};
                        ctrl.progress=[&](size_t n,size_t total){if(total)job->progress=unsigned(n*100/total);};
                        auto parsed=DataImport::ParseDelimitedText(Narrow(text),DataImport::DelimiterMode::Tab,{},&ctrl);
                        job->progress=100;
                        if(parsed.Succeeded())job->result=job->draft->PasteCells(first,size_t(column),
                            parsed.table.rows,missing==IDYES,job->cancellation.get_token());
                        else job->result.diagnostic="Invalid TSV or clipboard budget exceeded.";
                    }catch(...){job->result.diagnostic="Paste failed. Draft unchanged.";}
                    job->done.store(true,std::memory_order_release);
                };
                if(!Application::SharedDataTaskExecutor().Submit(std::move(task),bytes,Application::DataTaskExecutor::Priority::Interactive)){
                    Status(*state,TaskText(L"Paste budget exceeded. Split the selection.",L"\u8d85\u51fa\u8cbc\u4e0a\u9810\u7b97\uff0c\u8acb\u5206\u6279\u8cbc\u4e0a\u3002"));return 0;
                }
                if(!SetTimer(window,kPasteTimer,50,nullptr)){
                    job->cancellation.request_stop();Status(*state,L"Paste timer unavailable");return 0;
                }
                if(state->summary)state->summary->cancellation.request_stop();
                state->paste=job;
                SetWindowTextW(GetDlgItem(window,IdPaste),TaskText(L"Cancel paste",L"\u53d6\u6d88\u8cbc\u4e0a"));
            }catch(...){Status(*state,L"Insufficient paste resources.");}
            return 0;
        }
        if(id==IdAddColumn || id==IdDeleteColumn || id==IdUnit)
        {
            if(id==IdAddColumn)
            {
                const auto name=Text(state->value);
                if(name.empty()){Status(*state,L"Enter a column name in the value field first.");return 0;}
                const auto menu=CreatePopupMenu();
                const std::array names{L"Float64",L"Int64",L"Boolean",L"Text"};
                const std::array types{DataModel::DatasetValueType::Numeric,DataModel::DatasetValueType::Int64,
                    DataModel::DatasetValueType::Boolean,DataModel::DatasetValueType::Textual};
                for(std::size_t i=0;i<names.size();++i)AppendMenuW(menu,MF_STRING,i+1,names[i]);
                RECT button{};GetWindowRect(GetDlgItem(window,IdAddColumn),&button);
                const int choice=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,button.left,button.bottom,0,window,nullptr);
                DestroyMenu(menu);if(choice<1 || choice>int(types.size()))return 0;
                GUID identity{};wchar_t guid[40]{};
                if(FAILED(CoCreateGuid(&identity)) || !StringFromGUID2(identity,guid,40))
                {Status(*state,L"Could not allocate a stable column identity.");return 0;}
                result=state->draft.AddColumn({"column."+Narrow(guid),name,DataModel::DatasetColumnRole::Value,types[choice-1]});
            }
            else if(column<0){Status(*state,GetString(UIStringKey::SelectRowAndColumn));return 0;}
            else if(id==IdUnit)result=state->draft.SetColumnUnit(std::size_t(column),Text(state->value));
            else
            {
                if(MessageBoxW(window,L"Remove this column from the draft? Apply commits the change.",L"Delete column",MB_YESNO|MB_ICONWARNING)!=IDYES)return 0;
                result=state->draft.RemoveColumn(std::size_t(column));
            }
            Status(*state,Wide(result.diagnostic));
            if(result.Succeeded())
            {++state->generation;if(state->summary)state->summary->cancellation.request_stop();InitializeColumns(*state);Refresh(*state);Layout(*state);}
            return 0;
        }
        if(id==IdAdd)result=state->draft.AddRow();else if(id==IdDelete)result=row<0?Application::DatasetTableEditResult{Application::DatasetTableEditStatus::InvalidIndex,Narrow(GetString(UIStringKey::SelectRow))}:state->draft.RemoveRow(static_cast<std::size_t>(row));else if(id==IdSet||id==IdMissing)result=(row<0||column<0)?Application::DatasetTableEditResult{Application::DatasetTableEditStatus::InvalidIndex,Narrow(GetString(UIStringKey::SelectRowAndColumn))}:state->draft.SetCell(static_cast<std::size_t>(row),static_cast<std::size_t>(column),Text(state->value),id==IdMissing);else if(id==IdRename)result=column<0?Application::DatasetTableEditResult{Application::DatasetTableEditStatus::InvalidIndex,Narrow(GetString(UIStringKey::SelectRowAndColumn))}:state->draft.RenameColumn(static_cast<std::size_t>(column),Text(state->value));else return 0;
        Status(*state,Wide(result.diagnostic));if(result.Succeeded())
        {++state->generation;if(state->summary)state->summary->cancellation.request_stop();if(id==IdRename)InitializeColumns(*state);Refresh(*state);}return 0;
    }
    case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:{const HDC dc=reinterpret_cast<HDC>(wParam);SetTextColor(dc,Workflow::WorkspaceUI::Current::Text);SetBkColor(dc,Workflow::WorkspaceUI::Current::Panel);SetDCBrushColor(dc,Workflow::WorkspaceUI::Current::Panel);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
    case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:{const HDC dc=reinterpret_cast<HDC>(wParam);SetTextColor(dc,Workflow::WorkspaceUI::Current::Text);SetBkColor(dc,Workflow::WorkspaceUI::Current::Input);SetDCBrushColor(dc,Workflow::WorkspaceUI::Current::Input);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
    case WM_ERASEBKGND:{RECT client{};GetClientRect(window,&client);HBRUSH brush=CreateSolidBrush(Workflow::WorkspaceUI::Current::Panel);FillRect(reinterpret_cast<HDC>(wParam),&client,brush);DeleteObject(brush);return 1;}
    case WM_CLOSE:state->done=true;DestroyWindow(window);return 0;
    default:break;
    }
    return DefWindowProcW(window,message,wParam,lParam);
}
}

std::optional<Application::DatasetTableDraft> ShowStandaloneDatasetTableEditorDialog(HWND owner,const Application::DatasetRecord& record,int pasteRow,int pasteColumn,bool validateOnRegistryApply)
{
    Session session(record);
    session.validateOnRegistryApply=validateOnRegistryApply;
    WNDCLASSW windowClass{};windowClass.lpfnWndProc=Procedure;windowClass.hInstance=GetModuleHandleW(nullptr);windowClass.lpszClassName=kClassName;windowClass.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));RegisterClassW(&windowClass);
    HWND window=CreateWindowExW(WS_EX_DLGMODALFRAME,kClassName,GetString(UIStringKey::DataTableEditor).data(),WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_THICKFRAME|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,Scale(owner,900),Scale(owner,620),owner,nullptr,GetModuleHandleW(nullptr),&session);if(!window)return{};
    EnableWindow(owner,FALSE);ShowWindow(window,SW_SHOW);
    if(pasteColumn>=0&&size_t(pasteColumn)<record.dataset.columns.size()){
        SendMessageW(session.column,CB_SETCURSEL,pasteColumn,0);
        if(pasteRow>=0&&size_t(pasteRow)<record.dataset.rows.size()){
            ListView_SetItemState(session.table,pasteRow,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
            ListView_EnsureVisible(session.table,pasteRow,FALSE);
        }
        PostMessageW(window,WM_COMMAND,MAKEWPARAM(IdPaste,BN_CLICKED),0);
    }
    MSG message{};while(!session.done&&GetMessageW(&message,nullptr,0,0)>0)if(!IsDialogMessageW(window,&message)){TranslateMessage(&message);DispatchMessageW(&message);}EnableWindow(owner,TRUE);SetForegroundWindow(owner);return std::move(session.accepted);
}
