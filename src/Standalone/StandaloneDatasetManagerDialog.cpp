#define WIN32_LEAN_AND_MEAN
#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/StandaloneDatasetManagerDialog.h"
#include "Standalone/StandaloneDataPipelineDialog.h"
#include "Standalone/DatasetManagerPresentation.h"
#include "Standalone/StandaloneImportDialog.h"
#include "Standalone/StandaloneDatasetTableEditorDialog.h"
#include "Workflow/WorkflowWorkspaceUI.h"
#include "UIStrings.h"
#include <windows.h>
#include <uxtheme.h>
#include <array>
#include <string>

namespace {
constexpr wchar_t kClassName[]=L"BasicSStandaloneDatasetManager";
enum:int{IdList=10,IdName,IdImport,IdActivate,IdBind,IdBindAnalysis,IdBindInference,IdRename,IdDuplicate,IdDelete,IdInspect,IdApply,IdCancel,IdStatus};
struct Session{Application::DatasetRegistry registry;Application::DatasetConsumerBindings bindings;
 std::optional<StandaloneDatasetManagerResult> result;std::optional<Application::DatasetId> selectedDatasetId;
 HWND window{},list{},name{},status{};bool done=false,chartRequested=false;};
Session* State(HWND w){return reinterpret_cast<Session*>(GetWindowLongPtrW(w,GWLP_USERDATA));}
const wchar_t* Tr(const wchar_t* en,const wchar_t* zh){return GetUILanguage()==UILanguage::TraditionalChinese?zh:en;}
int Scale(HWND w,int v){auto dpi=w?GetDpiForWindow(w):96;return Workflow::WorkspaceUI::Scale(v,dpi?dpi:96);}
HWND Add(HWND p,const wchar_t* c,const wchar_t* t,DWORD style,int id){auto h=CreateWindowExW(0,c,t,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,
 0,0,1,1,p,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
 Workflow::WorkspaceUI::Native::ApplyControl(h);SetWindowTheme(h,Workflow::WorkspaceUI::Native::ThemeName(),nullptr);return h;}
std::wstring Text(HWND h){int n=GetWindowTextLengthW(h);std::wstring s(n+1,L'\0');GetWindowTextW(h,s.data(),n+1);s.resize(n);return s;}
constexpr std::array<int,9> kActionIds={IdImport,IdActivate,IdBind,IdBindAnalysis,
 IdBindInference,IdRename,IdDuplicate,IdDelete,IdInspect};
std::optional<Application::DatasetId> Selected(Session& s){if(s.selectedDatasetId&&s.registry.Resolve(*s.selectedDatasetId))return s.selectedDatasetId;
 auto n=SendMessageW(s.list,LB_GETCURSEL,0,0);auto ids=s.registry.OrderedIds();
 if(n==LB_ERR||static_cast<std::size_t>(n)>=ids.size())return {};return ids[static_cast<std::size_t>(n)];}
void UpdateSelectionControls(Session& s){if(const auto selected=Selected(s)){if(const auto* record=s.registry.Resolve(*selected))SetWindowTextW(s.name,record->displayName.c_str());}
 else SetWindowTextW(s.name,L"");}
void Refresh(Session& s,std::optional<Application::DatasetId> preferred=std::nullopt){if(!preferred)preferred=s.selectedDatasetId;
 SendMessageW(s.list,LB_RESETCONTENT,0,0);auto ids=s.registry.OrderedIds();for(const auto& id:ids){auto* r=s.registry.Resolve(id);
  if(!r)continue;std::wstring label=(s.registry.ActiveId()==id?L"* ":L"  ")+r->displayName+L" ["+std::to_wstring(r->dataset.rows.size())+L" x "+
   std::to_wstring(r->dataset.columns.size())+L"]";if(s.bindings.mainChart==id)label+=L" -> Chart";if(s.bindings.mainAnalysis==id)label+=L" / Analysis";if(s.bindings.statisticalInference==id)label+=L" / Inference";SendMessageW(s.list,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));}
 s.selectedDatasetId=Standalone::DatasetManagerPresentation::ResolveSelection(ids,preferred,s.registry.ActiveId());
 if(s.selectedDatasetId){const auto found=std::find(ids.begin(),ids.end(),*s.selectedDatasetId);if(found!=ids.end())SendMessageW(s.list,LB_SETCURSEL,std::distance(ids.begin(),found),0);}
 UpdateSelectionControls(s);}
bool Place(HDWP& batch,HWND window,const Standalone::DatasetManagerPresentation::Rect& rect){if(!window)return true;
 if(!batch)return false;batch=DeferWindowPos(batch,window,nullptr,rect.left,rect.top,rect.Width(),rect.Height(),SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOOWNERZORDER);return batch!=nullptr;}
void PlaceNow(HWND window,const Standalone::DatasetManagerPresentation::Rect& rect){if(window)SetWindowPos(window,nullptr,rect.left,rect.top,rect.Width(),rect.Height(),SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOOWNERZORDER);}
void Layout(Session& s){RECT c{};GetClientRect(s.window,&c);const auto dpi=GetDpiForWindow(s.window);const auto layout=Standalone::DatasetManagerPresentation::ComputeLayout(c.right,c.bottom,dpi,kActionIds.size());
 HDWP batch=BeginDeferWindowPos(static_cast<int>(kActionIds.size()+5));bool positioned=Place(batch,s.list,layout.list)&&Place(batch,s.name,layout.name);
 for(std::size_t i=0;i<kActionIds.size();++i)positioned=Place(batch,GetDlgItem(s.window,kActionIds[i]),layout.actions[i])&&positioned;
 positioned=Place(batch,s.status,layout.status)&&Place(batch,GetDlgItem(s.window,IdApply),layout.apply)&&Place(batch,GetDlgItem(s.window,IdCancel),layout.cancel)&&positioned;
 if(!batch||!positioned||!EndDeferWindowPos(batch)){PlaceNow(s.list,layout.list);PlaceNow(s.name,layout.name);for(std::size_t i=0;i<kActionIds.size();++i)PlaceNow(GetDlgItem(s.window,kActionIds[i]),layout.actions[i]);PlaceNow(s.status,layout.status);PlaceNow(GetDlgItem(s.window,IdApply),layout.apply);PlaceNow(GetDlgItem(s.window,IdCancel),layout.cancel);}
 InvalidateRect(s.window,nullptr,TRUE);}
void Status(Session& s,const std::string& v){SetWindowTextA(s.status,v.c_str());}
LRESULT CALLBACK Proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){auto* s=State(w);if(msg==WM_CREATE){s=static_cast<Session*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
 s->window=w;SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));s->list=Add(w,L"LISTBOX",L"",LBS_NOTIFY|WS_BORDER|WS_VSCROLL,IdList);
 s->name=Add(w,L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL,IdName);for(auto b:{std::pair{IdImport,Tr(L"Import...",L"\u532f\u5165...")},{IdActivate,Tr(L"Set Active",L"\u8a2d\u70ba\u4f7f\u7528\u4e2d")},{IdBind,Tr(L"Bind Chart",L"\u7d81\u5b9a\u5716\u8868")},
 {IdBindAnalysis,Tr(L"Bind Analysis",L"\u7d81\u5b9a\u5206\u6790")},{IdBindInference,Tr(L"Bind Inference",L"\u7d81\u5b9a\u63a8\u8ad6")},{IdRename,Tr(L"Rename",L"\u91cd\u65b0\u547d\u540d")},{IdDuplicate,Tr(L"Duplicate",L"\u8907\u88fd")},{IdDelete,Tr(L"Delete",L"\u522a\u9664")},{IdInspect,Tr(L"Edit Data...",L"\u7de8\u8f2f\u8cc7\u6599...")},{IdApply,Tr(L"Apply",L"\u5957\u7528")},{IdCancel,Tr(L"Cancel",L"\u53d6\u6d88")}})Add(w,L"BUTTON",b.second,BS_PUSHBUTTON,b.first);
 s->status=Add(w,L"STATIC",L"",SS_LEFT,IdStatus);Refresh(*s);Layout(*s);return 0;}if(!s)return DefWindowProcW(w,msg,wp,lp);
 switch(msg){case WM_GETMINMAXINFO:{auto* info=reinterpret_cast<MINMAXINFO*>(lp);const auto dpi=GetDpiForWindow(w);RECT minimum{0,0,Scale(w,720),Scale(w,560)};AdjustWindowRectExForDpi(&minimum,static_cast<DWORD>(GetWindowLongPtrW(w,GWL_STYLE)),FALSE,static_cast<DWORD>(GetWindowLongPtrW(w,GWL_EXSTYLE)),dpi?dpi:96);info->ptMinTrackSize.x=minimum.right-minimum.left;info->ptMinTrackSize.y=minimum.bottom-minimum.top;return 0;}
 case WM_SIZE:Layout(*s);return 0;
 case WM_DPICHANGED:{if(const auto* suggested=reinterpret_cast<const RECT*>(lp))SetWindowPos(w,nullptr,suggested->left,suggested->top,suggested->right-suggested->left,suggested->bottom-suggested->top,SWP_NOACTIVATE|SWP_NOZORDER);Layout(*s);return 0;}
 case WM_COMMAND:{int id=LOWORD(wp);const int notification=HIWORD(wp);
  if(id==IdList&&notification==LBN_SELCHANGE){const auto index=SendMessageW(s->list,LB_GETCURSEL,0,0);const auto ids=s->registry.OrderedIds();
   if(index!=LB_ERR&&static_cast<std::size_t>(index)<ids.size())s->selectedDatasetId=ids[static_cast<std::size_t>(index)];UpdateSelectionControls(*s);return 0;}
  if(notification!=BN_CLICKED)return 0;if(id==IdCancel){s->done=true;DestroyWindow(w);return 0;}
  if(id==IdApply){s->result=StandaloneDatasetManagerResult{s->registry,s->bindings,s->chartRequested};s->done=true;DestroyWindow(w);return 0;}
  if(id==IdImport){auto imported=ShowStandaloneImportDialog(w,StandaloneImportMode::MainDataset);if(imported){Application::DatasetId did;for(std::uint64_t n=1;;++n){did={"dataset.import."+std::to_string(n)};if(!s->registry.Resolve(did))break;}
    const auto displayName=Standalone::DatasetManagerPresentation::UniqueDisplayName(s->registry,imported->suggestedDisplayName);auto dataset=std::move(imported->dataset);dataset.sourceId=did.value;
    auto result=s->registry.Create({did,displayName,1,std::move(dataset),{}});Status(*s,result.diagnostic);if(result.Succeeded())s->selectedDatasetId=did;Refresh(*s,s->selectedDatasetId);}return 0;}
  auto selected=Selected(*s);if(!selected){Status(*s,"Select a Dataset.");return 0;}if(id==IdActivate)(void)s->registry.SetActive(selected);else if(id==IdBind){s->chartRequested=true;s->bindings.mainChart=*selected;Application::SynchronizeDatasetDependencies(s->registry,s->bindings);}else if(id==IdBindAnalysis){s->bindings.mainAnalysis=*selected;Application::SynchronizeDatasetDependencies(s->registry,s->bindings);}else if(id==IdBindInference){s->bindings.statisticalInference=*selected;Application::SynchronizeDatasetDependencies(s->registry,s->bindings);}
  else if(id==IdRename)(void)s->registry.Rename(*selected,Text(s->name));else if(id==IdDuplicate){Application::DatasetId did;for(std::uint64_t n=1;;++n){did={selected->value+".copy."+std::to_string(n)};if(!s->registry.Resolve(did))break;}
   auto name=Text(s->name).empty()?L"Dataset Copy":Text(s->name);name=Standalone::DatasetManagerPresentation::UniqueDisplayName(s->registry,std::move(name));(void)s->registry.Duplicate(*selected,did,std::move(name));}else if(id==IdDelete){auto result=s->registry.Remove(*selected);Status(*s,result.diagnostic);}
  else if(id==IdInspect){auto* record=s->registry.Resolve(*selected);if(record){auto edited=ShowStandaloneDatasetTableEditorDialog(w,*record);if(edited){auto applied=edited->Apply(s->registry);Status(*s,applied.diagnostic);}}}Refresh(*s,selected);return 0;}
 case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:{auto dc=reinterpret_cast<HDC>(wp);SetTextColor(dc,Workflow::WorkspaceUI::Current::Text);SetBkColor(dc,Workflow::WorkspaceUI::Current::Panel);SetDCBrushColor(dc,Workflow::WorkspaceUI::Current::Panel);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
 case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:{auto dc=reinterpret_cast<HDC>(wp);SetTextColor(dc,Workflow::WorkspaceUI::Current::Text);SetBkColor(dc,Workflow::WorkspaceUI::Current::Input);SetDCBrushColor(dc,Workflow::WorkspaceUI::Current::Input);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
 case WM_ERASEBKGND:{RECT c{};GetClientRect(w,&c);auto b=CreateSolidBrush(Workflow::WorkspaceUI::Current::Panel);FillRect(reinterpret_cast<HDC>(wp),&c,b);DeleteObject(b);return 1;}
 case WM_CLOSE:s->done=true;DestroyWindow(w);return 0;}return DefWindowProcW(w,msg,wp,lp);}
}

std::optional<StandaloneDatasetManagerResult> ShowStandaloneDatasetManagerDialog(HWND owner,const Application::DatasetRegistry& registry,
 const Application::DatasetConsumerBindings& bindings){Session s;s.registry=registry;s.bindings=bindings;WNDCLASSW wc{};wc.lpfnWndProc=Proc;wc.hInstance=GetModuleHandleW(nullptr);
 wc.lpszClassName=kClassName;wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));RegisterClassW(&wc);auto w=CreateWindowExW(WS_EX_DLGMODALFRAME,kClassName,Tr(L"Dataset Manager",L"\u8cc7\u6599\u96c6\u7ba1\u7406\u54e1"),
 WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_THICKFRAME,CW_USEDEFAULT,CW_USEDEFAULT,Scale(owner,860),Scale(owner,620),owner,nullptr,GetModuleHandleW(nullptr),&s);
 if(!w)return {};EnableWindow(owner,FALSE);ShowWindow(w,SW_SHOW);MSG m{};while(!s.done&&GetMessageW(&m,nullptr,0,0)>0)if(!IsDialogMessageW(w,&m)){TranslateMessage(&m);DispatchMessageW(&m);}
 EnableWindow(owner,TRUE);SetForegroundWindow(owner);return s.result;}
