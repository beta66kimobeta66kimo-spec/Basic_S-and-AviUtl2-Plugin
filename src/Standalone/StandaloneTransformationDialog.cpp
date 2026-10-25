#define WIN32_LEAN_AND_MEAN
#include "Standalone/StandaloneTransformationDialog.h"
#include "Standalone/TransformationDialogLayout.h"

#include "UIStrings.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <commctrl.h>
#include <uxtheme.h>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <sstream>

namespace
{
constexpr wchar_t kClassName[]=L"BasicSStandaloneTransformationDialog";
enum:int{IdSource=10,IdOutputName,IdKind,IdColumn,IdParameter,IdOutputColumn,
    IdAdd,IdUpdate,IdSteps,IdToggle,IdUp,IdDown,IdRemove,IdPreviewSummary,
    IdBeforeTable,IdAfterTable,IdDiagnostic,IdApply,IdCancel};
enum:int{IdSourceLabel=200,IdOutputLabel,IdKindLabel,IdColumnLabel,IdParameterLabel,
    IdOutputColumnLabel,IdPipelineHeader,IdEditorHeader,IdPreviewHeader,IdBeforeLabel,
    IdAfterLabel};
const wchar_t* Tr(const wchar_t* en,const wchar_t* zh) noexcept
{return GetUILanguage()==UILanguage::TraditionalChinese?zh:en;}
std::wstring Wide(std::string_view value)
{if(value.empty())return {};int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,
 value.data(),static_cast<int>(value.size()),nullptr,0);std::wstring result(n,L'\0');
 if(n)MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),
  static_cast<int>(value.size()),result.data(),n);return result;}
std::string Narrow(std::wstring_view value)
{if(value.empty())return {};int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,
 value.data(),static_cast<int>(value.size()),nullptr,0,nullptr,nullptr);
 std::string result(n,'\0');if(n)WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,
 value.data(),static_cast<int>(value.size()),result.data(),n,nullptr,nullptr);return result;}
std::wstring Text(HWND h){int n=GetWindowTextLengthW(h);std::wstring v(n+1,L'\0');
 GetWindowTextW(h,v.data(),n+1);v.resize(n);return v;}
int Scale(HWND h,int v){return Workflow::WorkspaceUI::Scale(v,
 static_cast<int>(GetDpiForWindow(h)));}
HWND Add(HWND p,const wchar_t* kind,const wchar_t* text,DWORD style,int id)
{HWND h=CreateWindowExW(0,kind,text,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,0,0,1,1,
 p,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
 SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
 SetWindowTheme(h,L"DarkMode_Explorer",nullptr);return h;}
void AddCombo(HWND h,const wchar_t* text,LPARAM data){auto i=SendMessageW(h,CB_ADDSTRING,0,
 reinterpret_cast<LPARAM>(text));if(i>=0)SendMessageW(h,CB_SETITEMDATA,i,data);}
int ComboData(HWND h,int fallback=-1){auto i=SendMessageW(h,CB_GETCURSEL,0,0);
 if(i<0)return fallback;auto d=SendMessageW(h,CB_GETITEMDATA,i,0);
 return d==CB_ERR?fallback:static_cast<int>(d);}
bool ParseDouble(std::wstring_view text,double& value)
{std::string narrow=Narrow(text);const auto* first=narrow.data();const auto* last=first+narrow.size();
 auto parsed=std::from_chars(first,last,value);return parsed.ec==std::errc{}&&parsed.ptr==last&&std::isfinite(value);}

struct Session
{
 const Application::DatasetRegistry* registry{};
 DataModel::TransformationPipeline pipeline;
 std::optional<DataModel::TransformationPipeline> accepted;
 HWND window{},source{},outputName{},kind{},column{},parameter{},outputColumn{},steps{},
     previewSummary{},beforeTable{},afterTable{},diagnostic{};
 HFONT headerFont{};
 DataModel::TypedDataset beforePreview,afterPreview;
 bool afterPreviewValid=false,done=false;std::size_t serial=1;
 std::vector<Application::DatasetId> sources;
};
void EnsureCandidateIdentity(Session& s)
{
 const int selected=ComboData(s.source);
 if(selected<0||static_cast<std::size_t>(selected)>=s.sources.size())return;
 const auto source=s.sources[static_cast<std::size_t>(selected)];
 s.pipeline.sourceDatasetId=source;
 if(s.pipeline.stableId.empty())for(std::uint64_t serial=1;;++serial)
 {const std::string id="pipeline."+source.value+"."+std::to_string(serial);
  if(!s.registry->ResolvePipeline(id)){s.pipeline.stableId=id;break;}}
 if(!s.pipeline.outputDatasetId.IsValid())for(std::uint64_t serial=1;;++serial)
 {Application::DatasetId id{"dataset.transformed."+std::to_string(serial)};
  if(!s.registry->Resolve(id)){s.pipeline.outputDatasetId=std::move(id);break;}}
 s.pipeline.outputDisplayName=Text(s.outputName);
}
Session* State(HWND h){return reinterpret_cast<Session*>(GetWindowLongPtrW(h,GWLP_USERDATA));}
const DataModel::TypedDataset* Source(const Session& s)
{int i=ComboData(s.source);if(i<0||static_cast<std::size_t>(i)>=s.sources.size())return nullptr;
 auto* r=s.registry->Resolve(s.sources[static_cast<std::size_t>(i)]);return r?&r->dataset:nullptr;}
std::optional<std::string> Column(const Session& s)
{const auto* d=Source(s);int i=ComboData(s.column);if(!d||i<0||static_cast<std::size_t>(i)>=d->columns.size())return {};
 return d->columns[static_cast<std::size_t>(i)].id;}
const wchar_t* KindName(DataModel::TransformationStepKind kind)
{using K=DataModel::TransformationStepKind;switch(kind){
 case K::MissingValues:return L"Missing values";case K::FilterRows:return L"Filter rows";
 case K::SortRows:return L"Sort rows";case K::RemoveDuplicates:return L"Remove duplicates";
 case K::ConvertType:return L"Convert type";case K::FlagOutliers:return L"Flag outliers";
 case K::ZScore:return L"Z-score";case K::MinMax:return L"Min-max";
 case K::Logarithm:return L"Logarithm";case K::CalculatedColumn:return L"Calculated column";
 case K::ScaleOffset:return L"Scale / offset";case K::BinNumeric:return L"Numeric bins";}return L"";}
void RefreshColumns(Session& s)
{SendMessageW(s.column,CB_RESETCONTENT,0,0);if(const auto* d=Source(s))
 for(std::size_t i=0;i<d->columns.size();++i){std::wstring label=Wide(d->columns[i].displayName);
  if(label.empty())label=Wide(d->columns[i].id);AddCombo(s.column,label.c_str(),static_cast<LPARAM>(i));}
 SendMessageW(s.column,CB_SETCURSEL,0,0);}
void RefreshSteps(Session& s)
{SendMessageW(s.steps,LB_RESETCONTENT,0,0);for(const auto& step:s.pipeline.steps){std::wstring label=step.enabled?L"[x] ":L"[ ] ";
 label+=KindName(step.kind);if(!step.columnIds.empty())label+=L" — "+Wide(step.columnIds.front());
 SendMessageW(s.steps,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));}}
void SetDiagnostic(Session& s,std::wstring value){SetWindowTextW(s.diagnostic,value.c_str());}
std::wstring CellText(const DataModel::DatasetColumn* column,
    const DataModel::DatasetCell& cell)
{
 using S=DataModel::DatasetCellStatus;
 if(cell.status!=S::Finite){if(cell.status==S::Missing)return L"\u2014";
  if(cell.status==S::Undefined)return L"undefined";
  if(cell.status==S::PositiveInfinity)return L"+∞";
  if(cell.status==S::NegativeInfinity)return L"-∞";return L"non-finite";}
 switch(cell.payloadKind){case DataModel::DatasetCellPayloadKind::Numeric:{
  std::wostringstream out;out.precision(8);out<<cell.value;return out.str();}
 case DataModel::DatasetCellPayloadKind::Temporal:return std::to_wstring(cell.temporalValue);
 case DataModel::DatasetCellPayloadKind::Category:
  if(column)for(const auto& category:column->categories)
   if(category.id==cell.textValue)return Wide(category.displayName.empty()?category.id:category.displayName);
  return Wide(cell.textValue);
 case DataModel::DatasetCellPayloadKind::Textual:return Wide(cell.textValue);}
 return L"";
}
void ConfigureTable(HWND table,const DataModel::TypedDataset& data,HWND owner)
{
 ListView_DeleteAllItems(table);while(ListView_DeleteColumn(table,0)){}
 const int dpi=static_cast<int>(GetDpiForWindow(owner));
 auto addColumn=[&](int index,std::wstring label,int width)
 {LVCOLUMNW item{};item.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_FMT;item.fmt=LVCFMT_LEFT;
  item.cx=width;item.pszText=label.data();ListView_InsertColumn(table,index,&item);};
 addColumn(0,Tr(L"Row",L"列"),Workflow::WorkspaceUI::Scale(72,dpi));
 for(std::size_t c=0;c<data.columns.size();++c)
 {const auto& column=data.columns[c];std::wstring label=Wide(column.displayName.empty()?column.id:column.displayName);
  std::size_t longest=label.size();for(const auto& row:data.rows)if(c<row.cells.size())
   longest=(std::max)(longest,CellText(&column,row.cells[c]).size());
  const int width=Workflow::WorkspaceUI::Scale(
   static_cast<int>((std::min<std::size_t>)(longest,180))*8+28,dpi);
  addColumn(static_cast<int>(c+1),std::move(label),
   (std::max)(Workflow::WorkspaceUI::Scale(90,dpi),width));}
 ListView_SetItemCountEx(table,static_cast<int>((std::min<std::size_t>)(data.rows.size(),INT_MAX)),
  LVSICF_NOINVALIDATEALL|LVSICF_NOSCROLL);InvalidateRect(table,nullptr,TRUE);
}
void Preview(Session& s)
{const auto* source=Source(s);if(!source){SetDiagnostic(s,L"Select a source Dataset.");return;}
 EnsureCandidateIdentity(s);auto result=DataModel::EvaluateTransformationPipeline(*source,s.pipeline);
 s.beforePreview=*source;s.afterPreviewValid=result.IsReady();
 s.afterPreview=result.IsReady()?std::move(result.dataset):DataModel::TypedDataset{};
 ConfigureTable(s.beforeTable,s.beforePreview,s.window);ConfigureTable(s.afterTable,s.afterPreview,s.window);
 std::wostringstream summary;summary<<result.inputRows<<L" × "<<result.inputColumns
  <<L"  →  "<<result.outputRows<<L" × "<<result.outputColumns;
 SetWindowTextW(s.previewSummary,summary.str().c_str());
 if(result.IsReady())SetDiagnostic(s,Tr(L"Candidate is valid. The source Dataset remains unchanged.",L"候選轉換有效；來源資料集保持不變。"));
 else {std::wstring diagnostic=Tr(L"Candidate is invalid; the live document is unchanged.",L"候選轉換無效；正式文件保持不變。");
  for(const auto& item:result.diagnostics)diagnostic+=L"  "+Wide(item);SetDiagnostic(s,std::move(diagnostic));}}
void SupplyTableText(Session& s,NMLVDISPINFOW& info)
{
 const DataModel::TypedDataset* data=info.hdr.idFrom==IdBeforeTable?&s.beforePreview:
  info.hdr.idFrom==IdAfterTable?&s.afterPreview:nullptr;
 if(!data||!(info.item.mask&LVIF_TEXT)||info.item.iItem<0||
  static_cast<std::size_t>(info.item.iItem)>=data->rows.size())return;
 const auto& row=data->rows[static_cast<std::size_t>(info.item.iItem)];
 std::wstring text;
 if(info.item.iSubItem==0)text=std::to_wstring(row.stableId);
 else {const std::size_t column=static_cast<std::size_t>(info.item.iSubItem-1);
  if(column<data->columns.size()&&column<row.cells.size())
   text=CellText(&data->columns[column],row.cells[column]);}
 if(info.item.pszText&&info.item.cchTextMax>0)
  wcsncpy_s(info.item.pszText,static_cast<std::size_t>(info.item.cchTextMax),text.c_str(),_TRUNCATE);
}
DataModel::TransformationStep MakeStep(Session& s)
{using K=DataModel::TransformationStepKind;DataModel::TransformationStep step;
 step.stableId="step."+std::to_string(s.serial++);step.kind=static_cast<K>(ComboData(s.kind,0));
 if(auto column=Column(s))step.columnIds.push_back(*column);double number=0.0;const std::wstring parameter=Text(s.parameter);
 const std::string output=Narrow(Text(s.outputColumn));step.outputColumnId=output.empty()?"derived."+step.stableId:output;
 step.outputDisplayName=step.outputColumnId;
 switch(step.kind){
 case K::MissingValues:if(parameter==L"drop")step.missingMethod=DataModel::MissingValueMethod::DropRows;
  else if(parameter==L"mean")step.missingMethod=DataModel::MissingValueMethod::ReplaceMean;
  else if(parameter==L"median")step.missingMethod=DataModel::MissingValueMethod::ReplaceMedian;
  else if(ParseDouble(parameter,number)){step.missingMethod=DataModel::MissingValueMethod::ReplaceConstant;step.constant=number;}break;
 case K::FilterRows:{DataModel::DatasetFilterSpecification filter;filter.columnId=step.columnIds.empty()?"":step.columnIds.front();
  std::wstring operand=parameter;if(parameter.starts_with(L">=")){filter.comparison=DataModel::DatasetFilterComparison::GreaterOrEqual;operand=parameter.substr(2);}
  else if(parameter.starts_with(L"<=")){filter.comparison=DataModel::DatasetFilterComparison::LessOrEqual;operand=parameter.substr(2);}
  else if(parameter.starts_with(L">")){filter.comparison=DataModel::DatasetFilterComparison::Greater;operand=parameter.substr(1);}
  else if(parameter.starts_with(L"<")){filter.comparison=DataModel::DatasetFilterComparison::Less;operand=parameter.substr(1);}
  else filter.comparison=DataModel::DatasetFilterComparison::Equal;
  if(ParseDouble(operand,number))filter.operand=DataModel::DatasetCell::Finite(number);else filter.operand=DataModel::DatasetCell::Text(Narrow(operand));step.filters.push_back(std::move(filter));break;}
 case K::SortRows:step.sortKeys.push_back({step.columnIds.empty()?"":step.columnIds.front(),parameter==L"desc"?DataModel::SortDirection::Descending:DataModel::SortDirection::Ascending,DataModel::MissingSortOrder::Last});break;
 case K::RemoveDuplicates:step.duplicateKeep=parameter==L"last"?DataModel::DuplicateKeep::Last:DataModel::DuplicateKeep::First;break;
 case K::ConvertType:step.targetType=parameter==L"text"?DataModel::DatasetValueType::Textual:parameter==L"temporal"?DataModel::DatasetValueType::Temporal:DataModel::DatasetValueType::Numeric;break;
 case K::ZScore:step.standardDeviation=parameter==L"sample"?DataModel::StandardDeviationConvention::Sample:DataModel::StandardDeviationConvention::Population;break;
 case K::MinMax:{auto comma=parameter.find(L',');if(comma!=std::wstring::npos){ParseDouble(parameter.substr(0,comma),step.outputMinimum);ParseDouble(parameter.substr(comma+1),step.outputMaximum);}break;}
 case K::Logarithm:step.logarithmBase=parameter==L"10"?DataModel::LogarithmBase::Base10:DataModel::LogarithmBase::Natural;break;
 case K::CalculatedColumn:step.expression=Narrow(parameter);break;
 case K::ScaleOffset:{auto comma=parameter.find(L',');if(comma!=std::wstring::npos){ParseDouble(parameter.substr(0,comma),step.scale);ParseDouble(parameter.substr(comma+1),step.offset);}break;}
 case K::BinNumeric:{std::wstringstream values(parameter);std::wstring token;while(std::getline(values,token,L','))if(ParseDouble(token,number))step.binEdges.push_back(number);break;}
 case K::FlagOutliers:if(ParseDouble(parameter,number))step.threshold=number;break;
 }
 return step;}
void Layout(Session& s)
{
 RECT c{};GetClientRect(s.window,&c);const auto layout=Standalone::ComputeTransformationDialogLayout(
  c.right,c.bottom,static_cast<int>(GetDpiForWindow(s.window)));
 auto place=[&](HWND h,Standalone::TransformationDialogRect r,int extraHeight=0)
 {MoveWindow(h,r.x,r.y,r.width,r.height+extraHeight,FALSE);};
 place(GetDlgItem(s.window,IdPipelineHeader),{layout.pipelineRegion.x,layout.pipelineRegion.y,
  layout.pipelineRegion.width,Scale(s.window,22)});
 place(GetDlgItem(s.window,IdEditorHeader),{layout.stepRegion.x,layout.stepRegion.y,
  layout.stepRegion.width,Scale(s.window,22)});
 place(GetDlgItem(s.window,IdPreviewHeader),{layout.previewRegion.x,layout.previewRegion.y,
  layout.previewRegion.width,Scale(s.window,22)});
 place(GetDlgItem(s.window,IdSourceLabel),layout.sourceLabel);place(s.source,layout.sourceControl,Scale(s.window,150));
 place(GetDlgItem(s.window,IdOutputLabel),layout.outputLabel);place(s.outputName,layout.outputControl);
 place(s.steps,layout.steps);
 const std::array<int,4> actionIds{IdToggle,IdUp,IdDown,IdRemove};
 for(std::size_t i=0;i<actionIds.size();++i)place(GetDlgItem(s.window,actionIds[i]),layout.stepActions[i]);
 const std::array<int,4> labelIds{IdKindLabel,IdColumnLabel,IdParameterLabel,IdOutputColumnLabel};
 const std::array<HWND,4> controls{s.kind,s.column,s.parameter,s.outputColumn};
 for(std::size_t i=0;i<controls.size();++i){place(GetDlgItem(s.window,labelIds[i]),layout.editorLabels[i]);
  place(controls[i],layout.editorControls[i],i<2?Scale(s.window,150):0);}
 place(GetDlgItem(s.window,IdAdd),layout.addStep);place(GetDlgItem(s.window,IdUpdate),layout.updateStep);
 place(s.previewSummary,layout.previewSummary);place(GetDlgItem(s.window,IdBeforeLabel),layout.beforeLabel);
 place(s.beforeTable,layout.beforeTable);place(GetDlgItem(s.window,IdAfterLabel),layout.afterLabel);
 place(s.afterTable,layout.afterTable);place(s.diagnostic,layout.diagnostic);
 place(GetDlgItem(s.window,IdApply),layout.apply);place(GetDlgItem(s.window,IdCancel),layout.cancel);
 RedrawWindow(s.window,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
LRESULT CALLBACK Proc(HWND w,UINT msg,WPARAM wp,LPARAM lp)
{Session* s=State(w);if(msg==WM_CREATE){s=static_cast<Session*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);s->window=w;SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));
 constexpr DWORD combo=CBS_DROPDOWNLIST|WS_VSCROLL;s->source=Add(w,WC_COMBOBOXW,L"",combo,IdSource);s->outputName=Add(w,L"EDIT",L"Transformed Dataset",WS_BORDER,IdOutputName);
 s->kind=Add(w,WC_COMBOBOXW,L"",combo,IdKind);s->column=Add(w,WC_COMBOBOXW,L"",combo,IdColumn);s->parameter=Add(w,L"EDIT",L"",WS_BORDER,IdParameter);s->outputColumn=Add(w,L"EDIT",L"derived.value",WS_BORDER,IdOutputColumn);
 for(auto item:{std::pair{IdSourceLabel,Tr(L"Source",L"來源")},{IdOutputLabel,Tr(L"Output name",L"輸出名稱")},{IdKindLabel,Tr(L"Step",L"步驟")},{IdColumnLabel,Tr(L"Column",L"欄位")},{IdParameterLabel,Tr(L"Parameter",L"參數")},{IdOutputColumnLabel,Tr(L"Output column",L"輸出欄位")}})Add(w,L"STATIC",item.second,SS_LEFT|SS_CENTERIMAGE,item.first);
 Add(w,L"STATIC",Tr(L"Pipeline",L"轉換流程"),SS_LEFT|SS_CENTERIMAGE,IdPipelineHeader);
 Add(w,L"STATIC",Tr(L"Step configuration",L"步驟設定"),SS_LEFT|SS_CENTERIMAGE,IdEditorHeader);
 Add(w,L"STATIC",Tr(L"Before / After",L"轉換前／轉換後"),SS_LEFT|SS_CENTERIMAGE,IdPreviewHeader);
 s->headerFont=CreateFontW(-Scale(w,14),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,
  DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
  DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");
 for(int id:{IdPipelineHeader,IdEditorHeader,IdPreviewHeader})
  SendMessageW(GetDlgItem(w,id),WM_SETFONT,reinterpret_cast<WPARAM>(s->headerFont),TRUE);
 Add(w,L"STATIC",Tr(L"Before",L"轉換前"),SS_LEFT|SS_CENTERIMAGE,IdBeforeLabel);
 Add(w,L"STATIC",Tr(L"After",L"轉換後"),SS_LEFT|SS_CENTERIMAGE,IdAfterLabel);
 for(const auto& id:s->registry->OrderedIds()){const auto* record=s->registry->Resolve(id);if(!record)continue;s->sources.push_back(id);AddCombo(s->source,record->displayName.c_str(),static_cast<LPARAM>(s->sources.size()-1));}
 using K=DataModel::TransformationStepKind;for(int k=0;k<=static_cast<int>(K::BinNumeric);++k)AddCombo(s->kind,KindName(static_cast<K>(k)),k);
 SendMessageW(s->source,CB_SETCURSEL,0,0);SendMessageW(s->kind,CB_SETCURSEL,0,0);RefreshColumns(*s);
 s->steps=Add(w,L"LISTBOX",L"",LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_BORDER|WS_VSCROLL,IdSteps);
 s->previewSummary=Add(w,L"STATIC",L"",SS_LEFT|SS_CENTERIMAGE,IdPreviewSummary);
 constexpr DWORD tableStyle=LVS_REPORT|LVS_OWNERDATA|LVS_SHOWSELALWAYS|WS_BORDER|WS_VSCROLL|WS_HSCROLL;
 s->beforeTable=Add(w,WC_LISTVIEWW,L"",tableStyle,IdBeforeTable);
 s->afterTable=Add(w,WC_LISTVIEWW,L"",tableStyle,IdAfterTable);
 for(HWND table:{s->beforeTable,s->afterTable}){ListView_SetExtendedListViewStyle(table,
   LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES|LVS_EX_DOUBLEBUFFER);ListView_SetBkColor(table,Workflow::WorkspaceUI::Input);
  ListView_SetTextBkColor(table,Workflow::WorkspaceUI::Input);ListView_SetTextColor(table,Workflow::WorkspaceUI::Text);
  SetWindowTheme(ListView_GetHeader(table),L"DarkMode_ItemsView",nullptr);}
 s->diagnostic=Add(w,L"STATIC",L"",SS_LEFT,IdDiagnostic);
 for(auto b:{std::pair{IdAdd,Tr(L"Add step",L"新增步驟")},{IdUpdate,Tr(L"Update",L"更新")},{IdToggle,Tr(L"Enable / Disable",L"啟用 / 停用")},{IdUp,Tr(L"Move up",L"上移")},{IdDown,Tr(L"Move down",L"下移")},{IdRemove,Tr(L"Remove",L"移除")},{IdApply,Tr(L"Apply",L"套用")},{IdCancel,Tr(L"Cancel",L"取消")}})Add(w,L"BUTTON",b.second,BS_PUSHBUTTON,b.first);
 Layout(*s);Preview(*s);return 0;}if(!s)return DefWindowProcW(w,msg,wp,lp);
 switch(msg){case WM_GETMINMAXINFO:{auto* info=reinterpret_cast<MINMAXINFO*>(lp);
  RECT minimum{0,0,Scale(w,680),Scale(w,560)};AdjustWindowRectExForDpi(&minimum,
   static_cast<DWORD>(GetWindowLongPtrW(w,GWL_STYLE)),FALSE,
   static_cast<DWORD>(GetWindowLongPtrW(w,GWL_EXSTYLE)),GetDpiForWindow(w));
  info->ptMinTrackSize={minimum.right-minimum.left,minimum.bottom-minimum.top};return 0;}
 case WM_SIZE:Layout(*s);return 0;
 case WM_NOTIFY:{auto* header=reinterpret_cast<NMHDR*>(lp);
  if((header->idFrom==IdBeforeTable||header->idFrom==IdAfterTable)&&header->code==LVN_GETDISPINFOW)
   {SupplyTableText(*s,*reinterpret_cast<NMLVDISPINFOW*>(lp));return 0;}break;}
 case WM_COMMAND:{int id=LOWORD(wp);if(id==IdSource&&HIWORD(wp)==CBN_SELCHANGE){s->pipeline={};RefreshColumns(*s);Preview(*s);return 0;}
 if(id==IdOutputName&&HIWORD(wp)==EN_CHANGE){Preview(*s);return 0;}
 if(id==IdAdd){s->pipeline.steps.push_back(MakeStep(*s));RefreshSteps(*s);Preview(*s);return 0;}
 int index=static_cast<int>(SendMessageW(s->steps,LB_GETCURSEL,0,0));if(id==IdToggle&&index>=0){s->pipeline.steps[index].enabled=!s->pipeline.steps[index].enabled;RefreshSteps(*s);Preview(*s);return 0;}
 if(id==IdUpdate&&index>=0){auto replacement=MakeStep(*s);replacement.stableId=s->pipeline.steps[index].stableId;s->pipeline.steps[index]=std::move(replacement);RefreshSteps(*s);SendMessageW(s->steps,LB_SETCURSEL,index,0);Preview(*s);return 0;}
 if(id==IdRemove&&index>=0){s->pipeline.steps.erase(s->pipeline.steps.begin()+index);RefreshSteps(*s);Preview(*s);return 0;}
 if(id==IdUp&&index>0){std::swap(s->pipeline.steps[index],s->pipeline.steps[index-1]);RefreshSteps(*s);SendMessageW(s->steps,LB_SETCURSEL,index-1,0);Preview(*s);return 0;}
 if(id==IdDown&&index>=0&&index+1<static_cast<int>(s->pipeline.steps.size())){std::swap(s->pipeline.steps[index],s->pipeline.steps[index+1]);RefreshSteps(*s);SendMessageW(s->steps,LB_SETCURSEL,index+1,0);Preview(*s);return 0;}
 if(id==IdCancel){s->done=true;DestroyWindow(w);return 0;}if(id==IdApply){const auto* source=Source(*s);if(!source){SetDiagnostic(*s,L"Select a source Dataset.");return 0;}
 EnsureCandidateIdentity(*s);
 auto result=DataModel::EvaluateTransformationPipeline(*source,s->pipeline);if(!result.IsReady()){Preview(*s);return 0;}s->accepted=s->pipeline;s->done=true;DestroyWindow(w);return 0;}return 0;}
 case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:{auto dc=reinterpret_cast<HDC>(wp);SetTextColor(dc,Workflow::WorkspaceUI::Text);SetBkColor(dc,Workflow::WorkspaceUI::Panel);SetDCBrushColor(dc,Workflow::WorkspaceUI::Panel);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
 case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:{auto dc=reinterpret_cast<HDC>(wp);SetTextColor(dc,Workflow::WorkspaceUI::Text);SetBkColor(dc,Workflow::WorkspaceUI::Input);SetDCBrushColor(dc,Workflow::WorkspaceUI::Input);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
 case WM_ERASEBKGND:{RECT c{};GetClientRect(w,&c);auto b=CreateSolidBrush(Workflow::WorkspaceUI::Panel);FillRect(reinterpret_cast<HDC>(wp),&c,b);DeleteObject(b);return 1;}
 case WM_CLOSE:s->done=true;DestroyWindow(w);return 0;
 case WM_NCDESTROY:if(s->headerFont){DeleteObject(s->headerFont);s->headerFont=nullptr;}break;}
 return DefWindowProcW(w,msg,wp,lp);}
}

std::optional<DataModel::TransformationPipeline> ShowStandaloneTransformationDialog(
    HWND owner,const Application::DatasetRegistry& registry)
{
 if(registry.Size()==0)return {};Session s;s.registry=&registry;WNDCLASSW wc{};wc.lpfnWndProc=Proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=kClassName;wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));RegisterClassW(&wc);
 const int dpi=owner?static_cast<int>(GetDpiForWindow(owner)):96;RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
 const int width=(std::min)(Workflow::WorkspaceUI::Scale(1080,dpi),static_cast<int>(work.right-work.left)-Workflow::WorkspaceUI::Scale(32,dpi));
 const int height=(std::min)(Workflow::WorkspaceUI::Scale(680,dpi),static_cast<int>(work.bottom-work.top)-Workflow::WorkspaceUI::Scale(32,dpi));
 HWND w=CreateWindowExW(WS_EX_DLGMODALFRAME,kClassName,Tr(L"Transform Dataset",L"轉換資料集"),WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_THICKFRAME,CW_USEDEFAULT,CW_USEDEFAULT,width,height,owner,nullptr,GetModuleHandleW(nullptr),&s);
 if(!w)return {};EnableWindow(owner,FALSE);ShowWindow(w,SW_SHOW);MSG msg{};while(!s.done&&GetMessageW(&msg,nullptr,0,0)>0)if(!IsDialogMessageW(w,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
 EnableWindow(owner,TRUE);SetForegroundWindow(owner);return s.accepted;
}
