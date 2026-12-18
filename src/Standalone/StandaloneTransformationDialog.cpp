#define WIN32_LEAN_AND_MEAN
#include "../OrderedFilterPolicy.h"
#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/StandaloneTransformationDialog.h"
#include "Standalone/TransformationDialogLayout.h"
#include "Workflow/WorkflowDatasetAnalysisDialog.h"

#include "UIStrings.h"
#include "DatasetInspection.h"
#include "Application/DataTaskExecutor.h"
#include <memory>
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
    IdBeforeTable,IdAfterTable,IdDiagnostic,IdApply,IdCancel,IdSecondarySource};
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
 Workflow::WorkspaceUI::Native::ApplyControl(h);
 SetWindowTheme(h,Workflow::WorkspaceUI::Native::ThemeName(),nullptr);return h;}
void AddCombo(HWND h,const wchar_t* text,LPARAM data){auto i=SendMessageW(h,CB_ADDSTRING,0,
 reinterpret_cast<LPARAM>(text));if(i>=0)SendMessageW(h,CB_SETITEMDATA,i,data);}
int ComboData(HWND h,int fallback=-1){auto i=SendMessageW(h,CB_GETCURSEL,0,0);
 if(i<0)return fallback;auto d=SendMessageW(h,CB_GETITEMDATA,i,0);
 return d==CB_ERR?fallback:static_cast<int>(d);}
bool ParseDouble(std::wstring_view text,double& value)
{std::string narrow=Narrow(text);const auto* first=narrow.data();const auto* last=first+narrow.size();
 auto parsed=std::from_chars(first,last,value);return parsed.ec==std::errc{}&&parsed.ptr==last&&std::isfinite(value);}

struct PreviewJob {
 std::atomic<bool> done{false};std::stop_source stop;
 DataModel::TransformationResult result;std::string error;
};
struct Session
{
 const Application::DatasetRegistry* registry{};
 std::shared_ptr<PreviewJob> job;bool pendingPreview=false;
 DataModel::TransformationPipeline pipeline;
 std::optional<DataModel::TransformationPipeline> accepted;
 HWND window{},source{},secondarySource{},outputName{},kind{},column{},parameter{},outputColumn{},steps{},
     previewSummary{},beforeTable{},afterTable{},diagnostic{};
 HFONT headerFont{};
 DataModel::TypedDataset beforePreview,afterPreview,editingInput;
 bool editingInputValid=false,afterPreviewValid=false,done=false;std::size_t serial=1;
 std::vector<Application::DatasetId> sources;
};
void EnsureCandidateIdentity(Session& s)
{
 const int selected=ComboData(s.source);
 if(selected<0||static_cast<std::size_t>(selected)>=s.sources.size())return;
 const auto source=s.sources[static_cast<std::size_t>(selected)];
 s.pipeline.sourceDatasetId=source;
 const bool needsSecondary=std::any_of(s.pipeline.steps.begin(),s.pipeline.steps.end(),
  [](const auto& step){return step.kind==DataModel::TransformationStepKind::JoinDatasets;});
 const int secondary=ComboData(s.secondarySource);
 if(needsSecondary&&secondary>=0&&static_cast<std::size_t>(secondary)<s.sources.size())
  s.pipeline.secondarySourceDatasetId=s.sources[static_cast<std::size_t>(secondary)];
 else if(!needsSecondary)s.pipeline.secondarySourceDatasetId.reset();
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
const DataModel::TypedDataset* SecondarySource(const Session& s)
{int i=ComboData(s.secondarySource);if(i<0||static_cast<std::size_t>(i)>=s.sources.size())return nullptr;
 auto* r=s.registry->Resolve(s.sources[static_cast<std::size_t>(i)]);return r?&r->dataset:nullptr;}
std::optional<std::string> Column(const Session& s)
{int i=ComboData(s.column);if(!s.editingInputValid||i<0||
 static_cast<std::size_t>(i)>=s.editingInput.columns.size())return {};
 return s.editingInput.columns[static_cast<std::size_t>(i)].id;}
const wchar_t* KindName(DataModel::TransformationStepKind kind)
{using K=DataModel::TransformationStepKind;switch(kind){
 case K::MissingValues:return Tr(L"Missing values",L"\u7f3a\u5931\u503c\u8655\u7406");case K::FilterRows:return Tr(L"Filter rows",L"\u7be9\u9078\u5217");
 case K::SortRows:return Tr(L"Sort rows",L"\u6392\u5e8f\u5217");case K::RemoveDuplicates:return Tr(L"Remove duplicates",L"\u79fb\u9664\u91cd\u8907\u5217");
 case K::ConvertType:return Tr(L"Convert type",L"\u8f49\u63db\u578b\u614b");case K::FlagOutliers:return Tr(L"Flag outliers",L"\u6a19\u8a18\u96e2\u7fa4\u503c");
 case K::ZScore:return Tr(L"Z-score",L"Z \u5206\u6578");case K::MinMax:return Tr(L"Min-max",L"\u6700\u5c0f\u6700\u5927\u6b63\u898f\u5316");
 case K::Logarithm:return Tr(L"Logarithm",L"\u5c0d\u6578");case K::CalculatedColumn:return Tr(L"Calculated column",L"\u8a08\u7b97\u6b04\u4f4d");
 case K::ScaleOffset:return Tr(L"Scale / offset",L"\u7e2e\u653e\uff0f\u4f4d\u79fb");case K::BinNumeric:return Tr(L"Numeric bins",L"\u6578\u503c\u5206\u7bb1");
 case K::JoinDatasets:return Tr(L"Join datasets (guided)",L"\u9023\u63a5\u8cc7\u6599\u96c6\uff08\u5f15\u5c0e\u8a2d\u5b9a\uff09");
 case K::GroupAggregate:return Tr(L"Group / aggregate (guided)",L"\u5206\u7d44\uff0f\u5f59\u7e3d\uff08\u5f15\u5c0e\u8a2d\u5b9a\uff09");
 case K::ParseTemporal:return Tr(L"Parse date / datetime (guided)",L"\u65e5\u671f\uff0f\u6642\u9593\u89e3\u6790\uff08\u5f15\u5c0e\u8a2d\u5b9a\uff09");
 case K::CumulativeSum:return Tr(L"Cumulative sum",L"\u7d2f\u7a4d\u548c");
 case K::CumulativeProduct:return Tr(L"Cumulative product",L"\u7d2f\u7a4d\u4e58\u7a4d");
 case K::ReverseCumulativeSum:return Tr(L"Reverse cumulative sum",L"\u53cd\u5411\u7d2f\u7a4d\u548c");}return L"";}
void SetDiagnostic(Session& s,std::wstring value){SetWindowTextW(s.diagnostic,value.c_str());}
bool RefreshColumns(Session& s,std::size_t prefixLength,
    std::string_view preferredColumnId={})
{SendMessageW(s.column,CB_RESETCONTENT,0,0);const auto* source=Source(s);
 if(!source){s.editingInputValid=false;return false;}EnsureCandidateIdentity(s);
 auto resolved=DataModel::EvaluateTransformationPipelinePrefix(*source,
  SecondarySource(s),s.pipeline,prefixLength);
 const bool requestedReady=resolved.IsReady();std::wstring failure;
 if(!resolved.IsReady()){failure=Tr(
   L"No valid input schema. Fix the earlier step: ",
   L"沒有有效的輸入結構。請先修正前置步驟：");
  if(!resolved.diagnostics.empty())failure+=Wide(resolved.diagnostics.front());
  while(prefixLength>0){--prefixLength;resolved=DataModel::EvaluateTransformationPipelinePrefix(
    *source,SecondarySource(s),s.pipeline,prefixLength);if(resolved.IsReady())break;}
  if(!resolved.IsReady()){s.editingInputValid=false;if(s.diagnostic)SetDiagnostic(s,
    std::move(failure));return false;}}
 s.editingInput=resolved.dataset;s.editingInputValid=true;int selection=0;
 for(std::size_t i=0;i<s.editingInput.columns.size();++i){const auto& column=s.editingInput.columns[i];
  std::wstring label=Wide(column.displayName.empty()?column.id:column.displayName);
  label+=L"  ["+Wide(column.id)+L"]";AddCombo(s.column,label.c_str(),static_cast<LPARAM>(i));
  if(!preferredColumnId.empty()&&column.id==preferredColumnId)selection=static_cast<int>(i);}
 SendMessageW(s.column,CB_SETCURSEL,s.editingInput.columns.empty()?-1:selection,0);
 std::wostringstream header;header<<Tr(L"Step configuration - input after ",
  L"步驟設定－前 ")<<prefixLength<<Tr(L" step(s): ",L" 個步驟後：")
  <<s.editingInput.rows.size()<<L" x "<<s.editingInput.columns.size();
 SetWindowTextW(GetDlgItem(s.window,IdEditorHeader),header.str().c_str());
 if(!failure.empty()&&s.diagnostic)SetDiagnostic(s,std::move(failure));return requestedReady;}
void RefreshSteps(Session& s)
{const int previous=static_cast<int>(SendMessageW(s.steps,LB_GETCURSEL,0,0));
 const std::string selectedId=previous>=0&&static_cast<std::size_t>(previous)<s.pipeline.steps.size()
  ?s.pipeline.steps[static_cast<std::size_t>(previous)].stableId:std::string{};
 SendMessageW(s.steps,LB_RESETCONTENT,0,0);const auto* source=Source(s);int restored=-1;
 for(std::size_t index=0;index<s.pipeline.steps.size();++index){const auto& step=s.pipeline.steps[index];
  std::wstring label=step.enabled?L"[x] ":L"[ ] ";label+=KindName(step.kind);
  if(!step.columnIds.empty())label+=L"  \u00b7  "+Wide(step.columnIds.front());
  SendMessageW(s.steps,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
  if(!selectedId.empty()&&step.stableId==selectedId)restored=static_cast<int>(index);}
 if(restored>=0)SendMessageW(s.steps,LB_SETCURSEL,restored,0);}
std::wstring CellText(const DataModel::DatasetColumn* column,
    const DataModel::DatasetCell& cell)
{
 return column?Wide(DataModel::FormatDatasetCell(*column,cell)):L"?";
}
void ConfigureTable(HWND table,const DataModel::TypedDataset& data,HWND owner)
{
 ListView_DeleteAllItems(table);while(ListView_DeleteColumn(table,0)){}
 const int dpi=static_cast<int>(GetDpiForWindow(owner));
 auto addColumn=[&](int index,std::wstring label,int width)
 {LVCOLUMNW item{};item.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_FMT;item.fmt=LVCFMT_LEFT;
  item.cx=width;item.pszText=label.data();SendMessageW(table,LVM_INSERTCOLUMNW,index,reinterpret_cast<LPARAM>(&item));};
 addColumn(0,L"#",Workflow::WorkspaceUI::Scale(52,dpi));
 for(std::size_t c=0;c<data.columns.size();++c)
 {const auto& column=data.columns[c];std::wstring label=Wide(column.displayName.empty()?column.id:column.displayName);
  std::size_t longest=label.size();for(std::size_t r=0;r<(std::min<std::size_t>)(data.rows.size(),200);++r)
   if(c<data.rows[r].cells.size())longest=(std::max)(longest,CellText(&column,data.rows[r].cells[c]).size());
  const int width=Workflow::WorkspaceUI::Scale(
   static_cast<int>((std::min<std::size_t>)(longest,180))*8+28,dpi);
  addColumn(static_cast<int>(c+1),std::move(label),
   (std::max)(Workflow::WorkspaceUI::Scale(90,dpi),width));}
 ListView_SetItemCountEx(table,static_cast<int>((std::min<std::size_t>)(data.rows.size(),INT_MAX)),
  LVSICF_NOINVALIDATEALL|LVSICF_NOSCROLL);InvalidateRect(table,nullptr,TRUE);
}
void Preview(Session& s)
{
 s.afterPreviewValid=false;EnableWindow(GetDlgItem(s.window,IdApply),FALSE);
 if(s.job){s.job->stop.request_stop();s.pendingPreview=true;return;}
 const auto* source=Source(s);if(!source)return;EnsureCandidateIdentity(s);
 s.beforePreview=*source;
 auto job=std::make_shared<PreviewJob>();auto input=*source;auto pipeline=s.pipeline;
 std::optional<DataModel::TypedDataset> secondary;if(auto value=SecondarySource(s))secondary=*value;
 const bool submitted=Application::SharedDataTaskExecutor().Submit(
 [job,input=std::move(input),pipeline=std::move(pipeline),secondary=std::move(secondary)](std::stop_token shutdown){
  try{if(!shutdown.stop_requested()&&!job->stop.stop_requested())
   job->result=DataModel::EvaluateTransformationPipeline(input,secondary?&*secondary:nullptr,pipeline);}
  catch(const std::exception& e){job->error=e.what();}catch(...){job->error="Transformation failed.";}
  job->done.store(true,std::memory_order_release);
 },512ULL*1024*1024,Application::DataTaskExecutor::Priority::Interactive);
 if(!submitted){s.pendingPreview=true;SetTimer(s.window,3,50,nullptr);return;}
 s.pendingPreview=false;s.job=std::move(job);SetTimer(s.window,3,50,nullptr);
 SetDiagnostic(s,Tr(L"Computing preview... Cancel leaves the project unchanged.",L"\u6b63\u5728\u8a08\u7b97\u9810\u89bd\uff0c\u53d6\u6d88\u4e0d\u6703\u8b8a\u66f4\u5c08\u6848\u3002"));
}
void FinishPreview(Session& s)
{
 if(!s.job){if(s.pendingPreview)Preview(s);return;}
 const auto job=s.job;if(!job->done.load(std::memory_order_acquire))return;
 KillTimer(s.window,3);s.job.reset();
 if(s.pendingPreview){Preview(s);return;}
 if(job->stop.stop_requested())return;
 auto& result=job->result;s.afterPreviewValid=job->error.empty()&&result.IsReady();
 s.afterPreview=s.afterPreviewValid?std::move(result.dataset):DataModel::TypedDataset{};
 ConfigureTable(s.beforeTable,s.beforePreview,s.window);ConfigureTable(s.afterTable,s.afterPreview,s.window);
 std::wstring summary=std::to_wstring(result.inputRows)+L" x "+std::to_wstring(result.inputColumns)+L" -> "+std::to_wstring(result.outputRows)+L" x "+std::to_wstring(result.outputColumns);
 SetWindowTextW(s.previewSummary,summary.c_str());
 EnableWindow(GetDlgItem(s.window,IdApply),s.afterPreviewValid);
 if(s.afterPreviewValid)SetDiagnostic(s,Tr(L"Candidate valid; source unchanged.",L"\u5019\u9078\u8f49\u63db\u6709\u6548\uff1b\u4f86\u6e90\u672a\u8b8a\u66f4\u3002"));
 else{std::wstring message=Wide(job->error);for(const auto& d:result.diagnostics)message+=L" "+Wide(d);SetDiagnostic(s,message);}
}
void SupplyTableText(Session& s,NMLVDISPINFOW& info)
{
 const DataModel::TypedDataset* data=info.hdr.idFrom==IdBeforeTable?&s.beforePreview:
  info.hdr.idFrom==IdAfterTable?&s.afterPreview:nullptr;
 if(!data||!(info.item.mask&LVIF_TEXT)||info.item.iItem<0||
  static_cast<std::size_t>(info.item.iItem)>=data->rows.size())return;
 const auto& row=data->rows[static_cast<std::size_t>(info.item.iItem)];
 std::wstring text;
 if(info.item.iSubItem==0)text=std::to_wstring(info.item.iItem+1);
 else {const std::size_t column=static_cast<std::size_t>(info.item.iSubItem-1);
  if(column<data->columns.size()&&column<row.cells.size())
   text=CellText(&data->columns[column],row.cells[column]);}
 if(info.item.pszText&&info.item.cchTextMax>0)
  wcsncpy_s(info.item.pszText,static_cast<std::size_t>(info.item.cchTextMax),text.c_str(),_TRUNCATE);
}
DataModel::TransformationStep MakeStep(Session& s)
{using K=DataModel::TransformationStepKind;DataModel::TransformationStep step;
 do{step.stableId="step."+std::to_string(s.serial++);}
 while(std::any_of(s.pipeline.steps.begin(),s.pipeline.steps.end(),[&](const auto& old){return old.stableId==step.stableId;}));
 step.kind=static_cast<K>(ComboData(s.kind,0));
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
  const int selected=ComboData(s.column);
  if(selected>=0 && static_cast<std::size_t>(selected)<s.editingInput.columns.size())
  {if(!Application::ParseDatasetCellText(s.editingInput.columns[selected],Narrow(operand),false,filter.operand).Succeeded())
      filter.operand=DataModel::DatasetCell::Invalid(Narrow(operand));}
  step.filters.push_back(std::move(filter));break;}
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
 case K::JoinDatasets:case K::GroupAggregate:case K::ParseTemporal:
 case K::CumulativeSum:case K::CumulativeProduct:case K::ReverseCumulativeSum:break;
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
 place(GetDlgItem(s.window,IdSourceLabel),layout.sourceLabel);
 {auto left=layout.sourceControl;auto right=layout.sourceControl;
  left.width=(std::max)(1,(layout.sourceControl.width-Scale(s.window,8))/2);
  right.x=left.x+left.width+Scale(s.window,8);right.width=(std::max)(1,
   layout.sourceControl.x+layout.sourceControl.width-right.x);
  const bool needsSecondary=std::any_of(s.pipeline.steps.begin(),s.pipeline.steps.end(),[](const auto& step){return step.kind==DataModel::TransformationStepKind::JoinDatasets;}) || ComboData(s.kind)==static_cast<int>(DataModel::TransformationStepKind::JoinDatasets);
  ShowWindow(s.secondarySource,needsSecondary?SW_SHOW:SW_HIDE);
  place(s.source,needsSecondary?left:layout.sourceControl,Scale(s.window,150));place(s.secondarySource,right,Scale(s.window,150));
  SendMessageW(s.source,CB_SETDROPPEDWIDTH,Scale(s.window,480),0);SendMessageW(s.secondarySource,CB_SETDROPPEDWIDTH,Scale(s.window,480),0);}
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
 constexpr DWORD combo=CBS_DROPDOWNLIST|WS_VSCROLL;s->source=Add(w,WC_COMBOBOXW,L"",combo,IdSource);
 s->secondarySource=Add(w,WC_COMBOBOXW,L"",combo,IdSecondarySource);
 s->outputName=Add(w,L"EDIT",Tr(L"Transformed Dataset",L"\u8f49\u63db\u5f8c\u8cc7\u6599\u96c6"),WS_BORDER,IdOutputName);
 s->kind=Add(w,WC_COMBOBOXW,L"",combo,IdKind);s->column=Add(w,WC_COMBOBOXW,L"",combo,IdColumn);s->parameter=Add(w,L"EDIT",L"",WS_BORDER,IdParameter);s->outputColumn=Add(w,L"EDIT",L"derived.value",WS_BORDER,IdOutputColumn);
 for(auto item:{std::pair{IdSourceLabel,Tr(L"Source",L"來源")},{IdOutputLabel,Tr(L"Output name",L"輸出名稱")},{IdKindLabel,Tr(L"Step",L"步驟")},{IdColumnLabel,Tr(L"Column",L"欄位")},{IdParameterLabel,Tr(L"Parameter",L"參數")},{IdOutputColumnLabel,Tr(L"Output column",L"輸出欄位")}})Add(w,L"STATIC",item.second,SS_LEFT|SS_CENTERIMAGE,item.first);
 Add(w,L"STATIC",Tr(L"Pipeline",L"轉換流程"),SS_LEFT|SS_CENTERIMAGE,IdPipelineHeader);
 Add(w,L"STATIC",Tr(L"Step configuration",L"步驟設定"),SS_LEFT|SS_CENTERIMAGE,IdEditorHeader);
 Add(w,L"STATIC",Tr(L"Before / After",L"轉換前／轉換後"),SS_LEFT|SS_CENTERIMAGE,IdPreviewHeader);
 SetWindowTextW(GetDlgItem(w,IdSourceLabel),Tr(L"Primary / secondary",
  L"\u4e3b\u8981\uff0f\u6b21\u8981\u8cc7\u6599\u96c6"));
 s->headerFont=CreateFontW(-Scale(w,14),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,
  DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
  DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");
 for(int id:{IdPipelineHeader,IdEditorHeader,IdPreviewHeader})
  SendMessageW(GetDlgItem(w,id),WM_SETFONT,reinterpret_cast<WPARAM>(s->headerFont),TRUE);
 Add(w,L"STATIC",Tr(L"Before",L"轉換前"),SS_LEFT|SS_CENTERIMAGE,IdBeforeLabel);
 Add(w,L"STATIC",Tr(L"After",L"轉換後"),SS_LEFT|SS_CENTERIMAGE,IdAfterLabel);
 for(const auto& id:s->registry->OrderedIds()){const auto* record=s->registry->Resolve(id);if(!record)continue;s->sources.push_back(id);const auto index=static_cast<LPARAM>(s->sources.size()-1);AddCombo(s->source,record->displayName.c_str(),index);AddCombo(s->secondarySource,record->displayName.c_str(),index);}
 using K=DataModel::TransformationStepKind;for(int k=0;k<=static_cast<int>(K::ReverseCumulativeSum);++k)AddCombo(s->kind,KindName(static_cast<K>(k)),k);
 const auto active=std::find(s->sources.begin(),s->sources.end(),s->registry->ActiveId().value_or(Application::DatasetId{}));
 SendMessageW(s->source,CB_SETCURSEL,active==s->sources.end()?0:std::distance(s->sources.begin(),active),0);SendMessageW(s->secondarySource,CB_SETCURSEL,s->sources.size()>1?1:0,0);SendMessageW(s->kind,CB_SETCURSEL,0,0);
 s->steps=Add(w,L"LISTBOX",L"",LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_BORDER|WS_VSCROLL,IdSteps);
 s->previewSummary=Add(w,L"STATIC",L"",SS_LEFT|SS_CENTERIMAGE,IdPreviewSummary);
 constexpr DWORD tableStyle=LVS_REPORT|LVS_OWNERDATA|LVS_SHOWSELALWAYS|WS_BORDER|WS_VSCROLL|WS_HSCROLL;
 s->beforeTable=Add(w,WC_LISTVIEWW,L"",tableStyle,IdBeforeTable);
 s->afterTable=Add(w,WC_LISTVIEWW,L"",tableStyle,IdAfterTable);
 for(HWND table:{s->beforeTable,s->afterTable}){SendMessageW(table,CCM_SETUNICODEFORMAT,TRUE,0);ListView_SetExtendedListViewStyle(table,
   LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES|LVS_EX_DOUBLEBUFFER|LVS_EX_INFOTIP);ListView_SetBkColor(table,Workflow::WorkspaceUI::Current::Input);
  ListView_SetTextBkColor(table,Workflow::WorkspaceUI::Current::Input);ListView_SetTextColor(table,Workflow::WorkspaceUI::Current::Text);
  SetWindowTheme(ListView_GetHeader(table),Workflow::WorkspaceUI::Native::ThemeName(),nullptr);}
 s->diagnostic=Add(w,L"STATIC",L"",SS_LEFT,IdDiagnostic);
 for(auto b:{std::pair{IdAdd,Tr(L"Add step",L"新增步驟")},{IdUpdate,Tr(L"Update",L"更新")},{IdToggle,Tr(L"Enable / Disable",L"啟用 / 停用")},{IdUp,Tr(L"Move up",L"上移")},{IdDown,Tr(L"Move down",L"下移")},{IdRemove,Tr(L"Remove",L"移除")},{IdApply,Tr(L"Apply",L"套用")},{IdCancel,Tr(L"Cancel",L"取消")}})Add(w,L"BUTTON",b.second,BS_PUSHBUTTON,b.first);
 if(!s->pipeline.stableId.empty()){
    auto select=[&](HWND box,const auto& id){
        const auto it=std::find(s->sources.begin(),s->sources.end(),id);
        SendMessageW(box,CB_SETCURSEL,std::distance(s->sources.begin(),it),0);
    };
    select(s->source,s->pipeline.sourceDatasetId);
    if(s->pipeline.secondarySourceDatasetId)select(s->secondarySource,*s->pipeline.secondarySourceDatasetId);
    const auto name=s->pipeline.outputDisplayName;
    SetWindowTextW(s->outputName,name.c_str());
    RefreshSteps(*s);
    RefreshColumns(*s,s->pipeline.steps.size());
 }else RefreshColumns(*s,0);
 Layout(*s);Preview(*s);return 0;}if(!s)return DefWindowProcW(w,msg,wp,lp);
 switch(msg){case WM_GETMINMAXINFO:{auto* info=reinterpret_cast<MINMAXINFO*>(lp);
  RECT minimum{0,0,Scale(w,680),Scale(w,560)};AdjustWindowRectExForDpi(&minimum,
   static_cast<DWORD>(GetWindowLongPtrW(w,GWL_STYLE)),FALSE,
   static_cast<DWORD>(GetWindowLongPtrW(w,GWL_EXSTYLE)),GetDpiForWindow(w));
  info->ptMinTrackSize={minimum.right-minimum.left,minimum.bottom-minimum.top};return 0;}
 case WM_TIMER:if(wp==3){FinishPreview(*s);return 0;}break;
 case WM_DESTROY:KillTimer(w,3);if(s->job)s->job->stop.request_stop();break;
 case WM_SIZE:Layout(*s);return 0;
 case WM_NOTIFY:{auto* header=reinterpret_cast<NMHDR*>(lp);
  if((header->idFrom==IdBeforeTable||header->idFrom==IdAfterTable)&&header->code==LVN_GETDISPINFOW)
   {SupplyTableText(*s,*reinterpret_cast<NMLVDISPINFOW*>(lp));return 0;}
  if((header->idFrom==IdBeforeTable||header->idFrom==IdAfterTable)&&header->code==LVN_GETINFOTIPW)
   {auto* info=reinterpret_cast<NMLVGETINFOTIPW*>(lp);const auto* data=header->idFrom==IdBeforeTable?&s->beforePreview:&s->afterPreview;
    if(info->iItem>=0&&static_cast<std::size_t>(info->iItem)<data->rows.size()){
     const std::wstring text=Tr(L"Stable row identity: ",L"\u7a69\u5b9a\u8cc7\u6599\u5217\u8b58\u5225\uff1a")+
      std::to_wstring(data->rows[static_cast<std::size_t>(info->iItem)].stableId);
     wcsncpy_s(info->pszText,static_cast<std::size_t>(info->cchTextMax),text.c_str(),_TRUNCATE);}return 0;}
  break;}
 case WM_COMMAND:{int id=LOWORD(wp);if(id==IdSource&&HIWORD(wp)==CBN_SELCHANGE){s->pipeline={};RefreshColumns(*s,0);RefreshSteps(*s);Preview(*s);return 0;}
 if(id==IdSecondarySource&&HIWORD(wp)==CBN_SELCHANGE){EnsureCandidateIdentity(*s);RefreshSteps(*s);RefreshColumns(*s,s->pipeline.steps.size());Preview(*s);return 0;}
 if(id==IdKind&&HIWORD(wp)==CBN_SELCHANGE){Layout(*s);SendMessageW(s->steps,LB_SETCURSEL,-1,0);RefreshColumns(*s,s->pipeline.steps.size());return 0;}
 if(id==IdSteps&&HIWORD(wp)==LBN_SELCHANGE){const int selected=static_cast<int>(SendMessageW(s->steps,LB_GETCURSEL,0,0));
  if(selected>=0&&static_cast<std::size_t>(selected)<s->pipeline.steps.size()){const auto& step=s->pipeline.steps[static_cast<std::size_t>(selected)];
   RefreshColumns(*s,static_cast<std::size_t>(selected),step.columnIds.empty()?std::string_view{}:std::string_view{step.columnIds.front()});}return 0;}
 if(id==IdOutputName&&HIWORD(wp)==EN_CHANGE){Preview(*s);return 0;}
 if(id==IdAdd){const auto selectedKind=static_cast<DataModel::TransformationStepKind>(ComboData(s->kind,0));
  if(selectedKind>=DataModel::TransformationStepKind::JoinDatasets){const auto* source=Source(*s);if(!source)return 0;EnsureCandidateIdentity(*s);
   const int secondary=ComboData(s->secondarySource);if(secondary>=0&&static_cast<std::size_t>(secondary)<s->sources.size())s->pipeline.secondarySourceDatasetId=s->sources[static_cast<std::size_t>(secondary)];
   const auto edited=Workflow::ShowWorkflowDatasetTransformationDialog(w,*source,s->pipeline,SecondarySource(*s),selectedKind);
   if(edited)s->pipeline=*edited;RefreshSteps(*s);SendMessageW(s->steps,LB_SETCURSEL,-1,0);RefreshColumns(*s,s->pipeline.steps.size());Preview(*s);return 0;}
  s->pipeline.steps.push_back(MakeStep(*s));RefreshSteps(*s);SendMessageW(s->steps,LB_SETCURSEL,-1,0);RefreshColumns(*s,s->pipeline.steps.size());Preview(*s);return 0;}
 int index=static_cast<int>(SendMessageW(s->steps,LB_GETCURSEL,0,0));if(id==IdToggle&&index>=0){s->pipeline.steps[index].enabled=!s->pipeline.steps[index].enabled;RefreshSteps(*s);SendMessageW(s->steps,LB_SETCURSEL,index,0);RefreshColumns(*s,static_cast<std::size_t>(index),s->pipeline.steps[index].columnIds.empty()?std::string_view{}:std::string_view{s->pipeline.steps[index].columnIds.front()});Preview(*s);return 0;}
 if(id==IdUpdate&&index>=0&&s->pipeline.steps[index].kind>=DataModel::TransformationStepKind::JoinDatasets){const auto* source=Source(*s);if(!source)return 0;const auto edited=Workflow::ShowWorkflowDatasetTransformationDialog(w,*source,s->pipeline,SecondarySource(*s));if(edited)s->pipeline=*edited;RefreshSteps(*s);SendMessageW(s->steps,LB_SETCURSEL,-1,0);RefreshColumns(*s,s->pipeline.steps.size());Preview(*s);return 0;}
 if(id==IdUpdate&&index>=0){auto replacement=MakeStep(*s);replacement.stableId=s->pipeline.steps[index].stableId;s->pipeline.steps[index]=std::move(replacement);RefreshSteps(*s);SendMessageW(s->steps,LB_SETCURSEL,index,0);RefreshColumns(*s,static_cast<std::size_t>(index),s->pipeline.steps[index].columnIds.empty()?std::string_view{}:std::string_view{s->pipeline.steps[index].columnIds.front()});Preview(*s);return 0;}
 if(id==IdRemove&&index>=0){s->pipeline.steps.erase(s->pipeline.steps.begin()+index);RefreshSteps(*s);SendMessageW(s->steps,LB_SETCURSEL,-1,0);RefreshColumns(*s,s->pipeline.steps.size());Preview(*s);return 0;}
 if(id==IdUp&&index>0){std::swap(s->pipeline.steps[index],s->pipeline.steps[index-1]);RefreshSteps(*s);SendMessageW(s->steps,LB_SETCURSEL,index-1,0);RefreshColumns(*s,static_cast<std::size_t>(index-1),s->pipeline.steps[index-1].columnIds.empty()?std::string_view{}:std::string_view{s->pipeline.steps[index-1].columnIds.front()});Preview(*s);return 0;}
 if(id==IdDown&&index>=0&&index+1<static_cast<int>(s->pipeline.steps.size())){std::swap(s->pipeline.steps[index],s->pipeline.steps[index+1]);RefreshSteps(*s);SendMessageW(s->steps,LB_SETCURSEL,index+1,0);RefreshColumns(*s,static_cast<std::size_t>(index+1),s->pipeline.steps[index+1].columnIds.empty()?std::string_view{}:std::string_view{s->pipeline.steps[index+1].columnIds.front()});Preview(*s);return 0;}
 if(id==IdCancel){s->done=true;DestroyWindow(w);return 0;}if(id==IdApply){const auto* source=Source(*s);if(!source){SetDiagnostic(*s,L"Select a source Dataset.");return 0;}
 EnsureCandidateIdentity(*s);
 if(!s->afterPreviewValid || s->job || s->pendingPreview)return 0;s->accepted=s->pipeline;s->done=true;DestroyWindow(w);return 0;}return 0;}
 case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:{auto dc=reinterpret_cast<HDC>(wp);SetTextColor(dc,Workflow::WorkspaceUI::Current::Text);SetBkColor(dc,Workflow::WorkspaceUI::Current::Panel);SetDCBrushColor(dc,Workflow::WorkspaceUI::Current::Panel);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
 case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:{auto dc=reinterpret_cast<HDC>(wp);SetTextColor(dc,Workflow::WorkspaceUI::Current::Text);SetBkColor(dc,Workflow::WorkspaceUI::Current::Input);SetDCBrushColor(dc,Workflow::WorkspaceUI::Current::Input);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
 case WM_ERASEBKGND:{RECT c{};GetClientRect(w,&c);auto b=CreateSolidBrush(Workflow::WorkspaceUI::Current::Panel);FillRect(reinterpret_cast<HDC>(wp),&c,b);DeleteObject(b);return 1;}
 case WM_CLOSE:s->done=true;DestroyWindow(w);return 0;
 case WM_NCDESTROY:if(s->headerFont){DeleteObject(s->headerFont);s->headerFont=nullptr;}break;}
 return DefWindowProcW(w,msg,wp,lp);}
}

std::optional<DataModel::TransformationPipeline> ShowStandaloneTransformationDialog(
    HWND owner,const Application::DatasetRegistry& registry)
{
 if(registry.Size()==0)return {};Session s;s.registry=&registry;
 if(const auto active=registry.ActiveId()){
    for(const auto& [_,pipeline]:registry.Pipelines()){
        if(pipeline.outputDatasetId!=*active)continue;
        const auto* saved=registry.Resolve(*active);
        if(!saved || !DataModel::NeedsOrderingReview(pipeline,saved->dataset))break;
        const int answer=MessageBoxW(owner,Tr(
            L"Review the saved category filter? Yes previews the declared order. Apply replaces this result. No starts a separate transformation.",
            L"要檢視舊版類別篩選嗎？選「是」可依宣告順序預覽，按「套用」才會取代原結果。選「否」則另建轉換。"),
            Tr(L"Review category order",L"檢視類別順序"),MB_YESNOCANCEL|MB_ICONWARNING|MB_DEFBUTTON3);
        if(answer==IDCANCEL || !answer)return {};
        if(answer==IDYES)s.pipeline=pipeline;
        break;
    }
 }
 WNDCLASSW wc{};wc.lpfnWndProc=Proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=kClassName;wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));RegisterClassW(&wc);
 const int dpi=owner?static_cast<int>(GetDpiForWindow(owner)):96;RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
 const int width=(std::min)(Workflow::WorkspaceUI::Scale(1080,dpi),static_cast<int>(work.right-work.left)-Workflow::WorkspaceUI::Scale(32,dpi));
 const int height=(std::min)(Workflow::WorkspaceUI::Scale(680,dpi),static_cast<int>(work.bottom-work.top)-Workflow::WorkspaceUI::Scale(32,dpi));
 HWND w=CreateWindowExW(WS_EX_DLGMODALFRAME,kClassName,Tr(L"Transform Dataset",L"轉換資料集"),WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_THICKFRAME,CW_USEDEFAULT,CW_USEDEFAULT,width,height,owner,nullptr,GetModuleHandleW(nullptr),&s);
 if(!w)return {};EnableWindow(owner,FALSE);ShowWindow(w,SW_SHOW);MSG msg{};while(!s.done&&GetMessageW(&msg,nullptr,0,0)>0)if(!IsDialogMessageW(w,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
 EnableWindow(owner,TRUE);SetForegroundWindow(owner);return s.accepted;
}
