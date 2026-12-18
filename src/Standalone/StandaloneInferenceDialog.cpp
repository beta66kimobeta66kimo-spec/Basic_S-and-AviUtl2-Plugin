#define WIN32_LEAN_AND_MEAN
#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/StandaloneInferenceDialog.h"

#include "DatasetInspection.h"
#include "ResolvedAnalysisData.h"
#include "ExploratoryStatistics.h"
#include "StatisticalInference.h"
#include "StatisticalRegression.h"
#include "UIStrings.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <uxtheme.h>
#include <commdlg.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <iomanip>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

namespace
{
constexpr wchar_t kClassName[]=L"BasicSStandaloneInferenceDialog";
enum : int { IdMethod=10,IdDataset,IdSource,IdFirst,IdSecond,IdAlternative,
    IdPredictors,IdLevel,IdNull,IdParameterA,IdParameterB,IdOperation,IdRun,IdReport,
    IdStatus,IdCopy,IdExport,IdClose,IdFirstLabel=100 };

using Method=StandaloneInferenceUI::Method;
enum class ProbabilityOperation : int { Pdf,Cdf,Survival,Quantile };

const wchar_t* Tr(const wchar_t* en,const wchar_t* zh) noexcept
{return GetUILanguage()==UILanguage::TraditionalChinese?zh:en;}

std::wstring Wide(std::string_view text)
{
    if(text.empty())return {};
    const int size=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),
        static_cast<int>(text.size()),nullptr,0);
    if(size<=0)return {};
    std::wstring result(static_cast<std::size_t>(size),L'\0');
    MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),
        static_cast<int>(text.size()),result.data(),size);return result;
}

std::wstring Text(HWND control)
{
    const int length=GetWindowTextLengthW(control);
    std::wstring value(static_cast<std::size_t>(length)+1,L'\0');
    if(length)GetWindowTextW(control,value.data(),length+1);
    value.resize(static_cast<std::size_t>(length));return value;
}

bool Number(HWND control,double& value)
{
    const auto text=Text(control);wchar_t* end=nullptr;
    value=std::wcstod(text.c_str(),&end);
    return end&&end!=text.c_str()&&*end==L'\0'&&std::isfinite(value);
}

int Scale(HWND window,int value)
{return Workflow::WorkspaceUI::Scale(value,static_cast<int>(GetDpiForWindow(window)));}

HWND Add(HWND parent,const wchar_t* kind,const wchar_t* text,DWORD style,int id)
{
    const DWORD tab=std::wcscmp(kind,L"STATIC")==0?0:WS_TABSTOP;
    HWND result=CreateWindowExW(0,kind,text,WS_CHILD|WS_VISIBLE|tab|style,
        0,0,1,1,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr),nullptr);
    Workflow::WorkspaceUI::Native::ApplyControl(result);
    SetWindowTheme(result,Workflow::WorkspaceUI::Native::ThemeName(),nullptr);return result;
}

void AddCombo(HWND combo,const wchar_t* text,LPARAM value)
{
    const auto index=SendMessageW(combo,CB_ADDSTRING,0,
        reinterpret_cast<LPARAM>(text));
    if(index>=0)SendMessageW(combo,CB_SETITEMDATA,index,value);
}
int Combo(HWND combo,int fallback=0)
{
    const auto index=SendMessageW(combo,CB_GETCURSEL,0,0);
    if(index<0)return fallback;const auto value=SendMessageW(combo,
        CB_GETITEMDATA,index,0);return value==CB_ERR?fallback:static_cast<int>(value);
}

struct Session
{
    const Application::EditorStateSession* document{};
    Application::EditorStateSession::DatasetChartState source;
    DataModel::TypedDataset resolved;
    HWND window{},method{},dataset{},sourceStage{},first{},second{},alternative{},level{},
        predictors{},nullValue{},parameterA{},parameterB{},operation{},run{},report{},status{},copy{},exportCsv{},close{};
    HWND methodLabel{},datasetLabel{},sourceLabel{},firstLabel{},secondLabel{},alternativeLabel{},
        predictorsLabel{},levelLabel{},nullLabel{},parameterALabel{},parameterBLabel{},operationLabel{};
    bool done=false,initialized=false;
};
Session* State(HWND window) noexcept
{return reinterpret_cast<Session*>(GetWindowLongPtrW(window,GWLP_USERDATA));}

using StandaloneInferenceUI::IsProbability;
using StandaloneInferenceUI::IsTest;

std::optional<std::string> ColumnId(const Session& state,HWND combo)
{
    const int index=Combo(combo,-1);
    if(index<0||static_cast<std::size_t>(index)>=state.resolved.columns.size())
        return std::nullopt;
    return state.resolved.columns[static_cast<std::size_t>(index)].id;
}

std::vector<std::string> PredictorIds(const Session& state)
{
 std::vector<std::string> result;const int count=static_cast<int>(SendMessageW(state.predictors,LB_GETCOUNT,0,0));
 for(int item=0;item<count;++item)if(SendMessageW(state.predictors,LB_GETSEL,item,0)>0)
 {const auto index=static_cast<std::size_t>(SendMessageW(state.predictors,LB_GETITEMDATA,item,0));
  if(index<state.resolved.columns.size())result.push_back(state.resolved.columns[index].id);}
 return result;
}

std::optional<std::size_t> ColumnIndex(const Session& state,const std::string& id)
{for(std::size_t i=0;i<state.resolved.columns.size();++i)if(state.resolved.columns[i].id==id)return i;return {};}

std::optional<std::string> CategoryKey(const DataModel::DatasetCell& cell)
{
 if(cell.HasCategoryValue()||cell.HasTextValue())return cell.textValue;
 if(auto n=cell.IntegerValue())return std::to_string(*n);
 if(auto b=cell.BooleanValue())return *b?"true":"false";
 if(cell.HasTemporalValue())return std::to_string(cell.temporalValue);
 if(cell.HasFiniteValue()){std::ostringstream out;out.precision(17);out<<cell.value;return out.str();}
 return {};
}

void PopulateColumns(Session& state)
{
    const auto firstId=ColumnId(state,state.first),secondId=ColumnId(state,state.second);
    SendMessageW(state.first,CB_RESETCONTENT,0,0);
    SendMessageW(state.second,CB_RESETCONTENT,0,0);
    SendMessageW(state.predictors,LB_RESETCONTENT,0,0);
    int firstSelection=-1,secondSelection=-1,item=0,primary=-1,secondary=-1;
    const auto& map=state.source.mapping;
    constexpr const wchar_t* roles[]{L"Unknown",L"Identifier?",L"Quantitative?",L"Nominal",L"Ordinal",L"Binary",L"Temporal"};
    constexpr const wchar_t* zh[]{L"未定",L"識別碼？",L"量化？",L"名目",L"次序",L"二元",L"時間"};
    for(std::size_t index=0;index<state.resolved.columns.size();++index)
    {
        const auto& column=state.resolved.columns[index];
        const auto role=DataModel::SuggestRole(column);
        const auto k=static_cast<unsigned>(role);
        const bool mapped=map.xColumnId==column.id||map.yColumnId==column.id||
            map.categoryColumnId==column.id||map.seriesColumnId==column.id||
            map.groupColumnId==column.id||std::find(map.additionalValueColumnIds.begin(),
                map.additionalValueColumnIds.end(),column.id)!=map.additionalValueColumnIds.end();
        auto label=Wide(column.displayName.empty()?column.id:column.displayName);
        label+=L" · "+Wide(column.valueType==DataModel::DatasetValueType::Numeric?
            "Float64":DataModel::DatasetValueTypeName(column.valueType))+L" · "+Tr(roles[k],zh[k]);
        if(mapped)label+=Tr(L" · Chart",L" · 圖表");
        if(role==DataModel::SuggestedRole::Quantitative)
        {
            if(primary<0)primary=item;
            else if(secondary<0)secondary=item;
        }
        AddCombo(state.first,label.c_str(),static_cast<LPARAM>(index));
        AddCombo(state.second,label.c_str(),static_cast<LPARAM>(index));
        if(firstId&&*firstId==column.id)firstSelection=item;
        if(secondId&&*secondId==column.id)secondSelection=item;
        if(role==DataModel::SuggestedRole::Quantitative)
        {const auto predictor=SendMessageW(state.predictors,LB_ADDSTRING,0,
             reinterpret_cast<LPARAM>(label.c_str()));
         if(predictor>=0)SendMessageW(state.predictors,LB_SETITEMDATA,predictor,
             static_cast<LPARAM>(index));}
        ++item;
    }
    SendMessageW(state.first,CB_SETCURSEL,firstSelection>=0?firstSelection:primary,0);
    SendMessageW(state.second,CB_SETCURSEL,secondSelection>=0?secondSelection:secondary,0);
}

void ResolveSource(Session& state)
{
    SetWindowTextW(state.report,L"");
    const auto source=static_cast<DataModel::DatasetChartSource>(Combo(state.sourceStage));
    auto result=DataModel::ResolveAnalysisData(state.source.dataset,
        state.source.filter,state.source.grouping,state.source.operations,source);
    if(result.IsReady())state.resolved=std::move(result.dataset);
    else state.resolved={};
    PopulateColumns(state);
    SetWindowTextW(state.status,result.IsReady()?Tr(L"Source ready.",L"資料來源已就緒。"):
        Wide(result.diagnostic).c_str());
}

void SelectDataset(Session& state)
{
    const auto ids=state.document->Datasets().OrderedIds();
    const int index=Combo(state.dataset,-1);
    if(index<0||static_cast<std::size_t>(index)>=ids.size())
    {state.source={};state.resolved={};PopulateColumns(state);return;}
    const auto id=ids[static_cast<std::size_t>(index)];
    const auto* record=state.document->Datasets().Resolve(id);
    if(!record){state.source={};state.resolved={};PopulateColumns(state);return;}
    SendMessageW(state.first,CB_RESETCONTENT,0,0);
    SendMessageW(state.second,CB_RESETCONTENT,0,0);
    state.source={};state.source.dataset=record->dataset;
    const auto& bindings=state.document->DatasetBindings();
    if(bindings.mainChart&&*bindings.mainChart==id&&
        state.document->DatasetChart())
    {
        const auto& main=*state.document->DatasetChart();
        state.source.mapping=main.mapping;
        if(bindings.mainAnalysis==id)
        {
            state.source.filter=main.filter;
            state.source.grouping=main.grouping;
            state.source.operations=main.operations;
        }
        else state.source.mapping.source=DataModel::DatasetChartSource::Original;
    }
    else state.source.mapping.source=DataModel::DatasetChartSource::Original;
    SendMessageW(state.sourceStage,CB_SETCURSEL,
        static_cast<int>(state.source.mapping.source),0);
    ResolveSource(state);
}

std::wstring NumberText(double value)
{return StandaloneInferenceUI::FormatNumber(value);}

std::wstring PValueText(double value)
{return StandaloneInferenceUI::FormatNumber(value,true);}

std::wstring ProbabilityDiagnosticText(std::string_view diagnostic)
{
    if(diagnostic=="Distribution parameters are outside their mathematical domain.")
        return std::wstring(GetString(UIStringKey::DistributionDomainError));
    if(diagnostic=="Probability must be from 0 to 1.")
        return std::wstring(GetString(UIStringKey::ProbabilityRangeError));
    return Wide(diagnostic);
}

void CopyReport(const Session& state)
{
 const auto text=Text(state.report);if(text.empty()||!OpenClipboard(state.window))return;
 EmptyClipboard();const SIZE_T bytes=(text.size()+1)*sizeof(wchar_t);
 HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,bytes);if(memory){void* target=GlobalLock(memory);
  if(target){std::memcpy(target,text.c_str(),bytes);GlobalUnlock(memory);
   if(SetClipboardData(CF_UNICODETEXT,memory))memory=nullptr;}}
 if(memory)GlobalFree(memory);CloseClipboard();
}
void ExportReport(const Session& state)
{
 wchar_t path[MAX_PATH]=L"statistical-analysis.csv";OPENFILENAMEW dialog{};
 dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=state.window;dialog.lpstrFilter=L"CSV files (*.csv)\0*.csv\0All files (*.*)\0*.*\0";
 dialog.lpstrFile=path;dialog.nMaxFile=MAX_PATH;dialog.lpstrDefExt=L"csv";
 dialog.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST;if(!GetSaveFileNameW(&dialog))return;
 const auto report=Text(state.report);int size=WideCharToMultiByte(CP_UTF8,0,report.data(),static_cast<int>(report.size()),nullptr,0,nullptr,nullptr);
 std::string utf8(static_cast<std::size_t>(size),'\0');if(size)WideCharToMultiByte(CP_UTF8,0,report.data(),static_cast<int>(report.size()),utf8.data(),size,nullptr,nullptr);
 std::ofstream output(path,std::ios::binary|std::ios::trunc);output<<"section,value\r\n\"report\",\"";
 for(char ch:utf8){if(ch=='\"')output<<"\"\"";else if(ch=='\r'){}else if(ch=='\n')output<<" | ";else output<<ch;}output<<"\"\r\n";
}

const wchar_t* MethodName(Statistics::InferenceMethod method)
{
    using M=Statistics::InferenceMethod;switch(method)
    {
    case M::OneSampleMeanInterval:return Tr(L"One-sample mean confidence interval",L"單樣本平均數信賴區間");
    case M::WelchMeanDifferenceInterval:return Tr(L"Welch mean-difference confidence interval",L"Welch 平均差信賴區間");
    case M::PairedMeanDifferenceInterval:return Tr(L"Paired mean-difference confidence interval",L"配對平均差信賴區間");
    case M::WilsonProportionInterval:return Tr(L"Wilson proportion confidence interval",L"Wilson 比例信賴區間");
    case M::OneSampleTTest:return Tr(L"One-sample Student t-test",L"單樣本 Student t 檢定");
    case M::WelchTTest:return Tr(L"Independent Welch t-test",L"獨立樣本 Welch t 檢定");
    case M::PairedTTest:return Tr(L"Paired t-test",L"配對 t 檢定");
    case M::PooledTTest:return Tr(L"Pooled two-sample t-test",L"等變異數雙樣本 t 檢定");
    case M::ChiSquareGoodnessOfFit:return Tr(L"Chi-square goodness-of-fit",L"卡方適合度檢定");
    case M::ChiSquareIndependence:return Tr(L"Chi-square independence",L"卡方獨立性檢定");
    }return L"";
}

std::wstring Report(const Statistics::StatisticalResult& value)
{
    std::wostringstream out;out<<MethodName(value.method)<<L"\r\n\r\n";
    out<<Tr(L"Data source: ",L"資料來源：")<<Wide(value.sourceDatasetId)<<L"\r\n";
    if(!value.sourceColumnIds.empty())
    {
        out<<Tr(L"Columns: ",L"欄位：");
        for(std::size_t index=0;index<value.sourceColumnIds.size();++index)
        {if(index)out<<L", ";out<<Wide(value.sourceColumnIds[index]);}
        out<<L"\r\n";
    }
    out<<Tr(L"Sample size: ",L"樣本數：")<<value.sampleSize;
    if(value.secondSampleSize)out<<L" / "<<value.secondSampleSize;
    out<<L"\r\n"<<Tr(L"Excluded observations: ",L"排除觀測值：")
        <<value.excludedObservations<<L"\r\n";
    for(const auto& estimate:value.estimates)
        out<<Wide(estimate.id)<<L": "<<NumberText(estimate.value)<<L"\r\n";
    if(value.standardError)out<<L"SE: "<<NumberText(*value.standardError)<<L"\r\n";
    if(value.confidenceInterval)out<<L"CI ("<<value.confidenceInterval->level*100.0
        <<L"%): ["<<NumberText(value.confidenceInterval->lower)<<L", "
        <<NumberText(value.confidenceInterval->upper)<<L"]\r\n";
    if(value.testStatistic)out<<(value.method==Statistics::InferenceMethod::ChiSquareGoodnessOfFit||
        value.method==Statistics::InferenceMethod::ChiSquareIndependence?L"chi-square: ":L"t: ")
        <<NumberText(*value.testStatistic)<<L"\r\n";
    if(value.degreesOfFreedom)out<<L"df: "<<NumberText(*value.degreesOfFreedom)<<L"\r\n";
    if(value.pValue)out<<L"p: "<<PValueText(*value.pValue)<<L"\r\n";
    if(value.testStatistic)out<<Tr(L"Null value: ",L"虛無值：")
        <<NumberText(value.nullValue)<<L"\r\n";
    if(value.effectSize)out<<Tr(L"Effect size: ",L"效果量：")
        <<NumberText(*value.effectSize)<<L"\r\n";
    for(const auto& warning:value.warnings)out<<Tr(L"Warning: ",L"警告：")
        <<Wide(warning)<<L"\r\n";
    for(const auto& diagnostic:value.diagnostics)out<<Tr(L"Diagnostic: ",L"診斷：")
        <<Wide(diagnostic)<<L"\r\n";
    if(!value.assumptions.empty())out<<L"\r\n"<<Tr(L"Assumptions",L"假設")<<L":\r\n";
    for(const auto& assumption:value.assumptions)out<<L"- "<<Wide(assumption)<<L"\r\n";
    if(value.IsReady())out<<L"\r\n"<<Tr(
        L"Interpretation: the interval and p-value quantify sampling uncertainty; they do not establish causation or practical significance.",
        L"解釋：信賴區間與 p 值表示抽樣不確定性，不代表因果關係或實務顯著性。");
    return out.str();
}

void UpdateAvailability(Session& state)
{
    const auto method=static_cast<Method>(Combo(state.method));
    const bool probability=IsProbability(method);
    const bool expectedCounts=method==Method::ChiGoodness;
    const auto visible=StandaloneInferenceUI::VisibleFields(method);
    const std::array labels{state.methodLabel,state.datasetLabel,state.sourceLabel,
        state.firstLabel,state.secondLabel,state.predictorsLabel,
        state.alternativeLabel,state.levelLabel,state.nullLabel,
        state.operationLabel,state.parameterALabel,state.parameterBLabel};
    const std::array controls{state.method,state.dataset,state.sourceStage,
        state.first,state.second,state.predictors,state.alternative,state.level,
        state.nullValue,state.operation,state.parameterA,state.parameterB};
    for(std::size_t index=0;index<visible.size();++index)
    {
        const int command=visible[index]?SW_SHOW:SW_HIDE;
        ShowWindow(labels[index],command);ShowWindow(controls[index],command);
    }
    SetWindowTextW(state.nullLabel,probability?Tr(L"Evaluation x / probability p",L"評估 x／機率 p"):
        Tr(L"Null value",L"虛無值"));
    SetWindowTextW(state.parameterALabel,method==Method::Normal?
        Tr(L"Location",L"位置"):method==Method::FisherF?
        Tr(L"Numerator df",L"分子自由度"):
        expectedCounts?Tr(L"Expected counts (CSV; blank = equal)",L"期望次數（CSV；空白為等比例）"):
        Tr(L"Degrees of freedom",L"自由度"));
    SetWindowTextW(state.parameterBLabel,method==Method::Normal?
        Tr(L"Scale",L"尺度"):Tr(L"Denominator df",L"分母自由度"));
}

void Run(Session& state)
{
    const auto method=static_cast<Method>(Combo(state.method));
    double level=.95,nullValue=0.0,a=0.0,b=1.0;
    if(IsProbability(method))
    {
        const bool needsB=method==Method::Normal||method==Method::FisherF;
        if(!Number(state.parameterA,a)||(needsB&&!Number(state.parameterB,b))||
            !Number(state.nullValue,nullValue))
        {SetWindowTextW(state.status,Tr(L"Enter valid finite parameters.",L"請輸入有效有限參數。"));return;}
        Statistics::DistributionParameters parameters;
        parameters.kind=static_cast<Statistics::DistributionKind>(static_cast<int>(method));
        if(method==Method::Normal){parameters.location=a;parameters.scale=b;}
        else if(method==Method::StudentT||method==Method::ChiSquare)
            parameters.degreesOfFreedom=a;
        else {parameters.numeratorDegreesOfFreedom=a;parameters.denominatorDegreesOfFreedom=b;}
        const auto operation=static_cast<ProbabilityOperation>(Combo(state.operation));
        Statistics::ProbabilityResult result;
        if(operation==ProbabilityOperation::Pdf)result=Statistics::ProbabilityDensity(parameters,nullValue);
        else if(operation==ProbabilityOperation::Cdf)result=Statistics::CumulativeProbability(parameters,nullValue);
        else if(operation==ProbabilityOperation::Survival)result=Statistics::SurvivalProbability(parameters,nullValue);
        else result=Statistics::Quantile(parameters,nullValue);
        const std::wstring report=result.valid?
            std::wstring(Tr(L"Probability result\r\n\r\nValue: ",L"機率分佈結果\r\n\r\n數值："))+NumberText(result.value):
            std::wstring(GetString(UIStringKey::InvalidDistributionRequest))+
                ProbabilityDiagnosticText(result.diagnostic);
        SetWindowTextW(state.report,report.c_str());
        SetWindowTextW(state.status,result.valid?Tr(L"Analysis complete.",L"分析完成。"):
            Tr(L"Analysis failed validation.",L"分析驗證失敗。"));return;
    }
    if(method==Method::Descriptive||method==Method::Pearson||
        method==Method::Spearman||method==Method::LinearRegression||
        method==Method::ChiGoodness||method==Method::ChiIndependence)
    {
        const auto firstId=ColumnId(state,state.first);const auto secondId=ColumnId(state,state.second);
        if(!firstId){SetWindowTextW(state.status,Tr(L"Select a numeric column.",L"請選擇數值欄位。"));return;}
        std::wostringstream text;
        if(method==Method::Descriptive)
        {
            const auto value=DataModel::ComputeDescriptiveStatistics(state.resolved,*firstId);
            text<<Tr(L"Descriptive statistics",L"描述統計")<<L"\r\n\r\n";
            if(value.IsReady()){text<<L"n = "<<value.validCount<<L", missing = "<<value.missingCount
              <<L"\r\nmean = "<<NumberText(value.mean)<<L"\r\nmedian = "<<NumberText(value.median)
              <<L"\r\nmin / max = "<<NumberText(value.minimum)<<L" / "<<NumberText(value.maximum)
              <<L"\r\nrange = "<<NumberText(value.range);
              if(value.sampleVariance)text<<L"\r\nsample variance = "<<NumberText(*value.sampleVariance);
              if(value.sampleStandardDeviation)text<<L"\r\nsample SD = "<<NumberText(*value.sampleStandardDeviation);
              if(value.firstQuartile&&value.thirdQuartile)text<<L"\r\nQ1 / Q3 / IQR = "<<NumberText(*value.firstQuartile)<<L" / "<<NumberText(*value.thirdQuartile)<<L" / "<<NumberText(*value.interquartileRange);
              if(value.sampleSkewness)text<<L"\r\nadjusted skewness = "<<NumberText(*value.sampleSkewness);
              if(value.sampleExcessKurtosis)text<<L"\r\nadjusted excess kurtosis = "<<NumberText(*value.sampleExcessKurtosis);}
            else text<<Wide(value.diagnostic);
        }
        else if(method==Method::ChiGoodness)
        {
            const auto index=ColumnIndex(state,*firstId);std::map<std::string,double> counts;
            if(index)for(const auto& row:state.resolved.rows)if(auto key=CategoryKey(row.cells[*index]))counts[*key]+=1.0;
            std::vector<double> observed,expected;for(const auto& [key,count]:counts)observed.push_back(count);
            std::wstringstream input(Text(state.parameterA));std::wstring token;double parsed=0.0;
            while(std::getline(input,token,L','))if(!token.empty())
            {wchar_t* end=nullptr;parsed=std::wcstod(token.c_str(),&end);
             if(end&&end!=token.c_str()&&*end==L'\0'&&std::isfinite(parsed))expected.push_back(parsed);}
            if(expected.empty()&&!observed.empty()){double equal=0.0;for(double value:observed)equal+=value;equal/=observed.size();expected.assign(observed.size(),equal);}
            const auto value=Statistics::ChiSquareGoodnessOfFitTest(observed,expected);
            text<<MethodName(value.method)<<L"\r\n\r\n"<<Report(value);
        }
        else if(!secondId&&method!=Method::LinearRegression)text<<Tr(L"Select a second column.",L"請選擇第二個欄位。");
        else if(method==Method::ChiIndependence)
        {
            const auto a=ColumnIndex(state,*firstId),b=ColumnIndex(state,*secondId);
            std::map<std::string,std::size_t> rowKeys,columnKeys;
            if(a&&b)for(const auto& row:state.resolved.rows){auto x=CategoryKey(row.cells[*a]),y=CategoryKey(row.cells[*b]);if(x&&!rowKeys.contains(*x))rowKeys.emplace(*x,rowKeys.size());if(y&&!columnKeys.contains(*y))columnKeys.emplace(*y,columnKeys.size());}
            std::vector<std::vector<double>> table(rowKeys.size(),std::vector<double>(columnKeys.size()));
            if(a&&b)for(const auto& row:state.resolved.rows){auto x=CategoryKey(row.cells[*a]),y=CategoryKey(row.cells[*b]);if(x&&y)++table[rowKeys[*x]][columnKeys[*y]];}
            const auto value=Statistics::ChiSquareIndependenceTest(table);text<<Report(value);
        }
        else if(method==Method::Pearson||method==Method::Spearman)
        {
            const auto value=method==Method::Pearson?
                DataModel::ComputePearsonCorrelation(state.resolved,*firstId,*secondId):
                DataModel::ComputeSpearmanCorrelation(state.resolved,*firstId,*secondId);
            text<<(method==Method::Pearson?L"Pearson r":L"Spearman rho")<<L"\r\n\r\n";
            if(value.IsReady())text<<L"coefficient = "<<NumberText(value.coefficient)
              <<L"\r\npaired n = "<<value.provenance.validObservationCount
              <<L"\r\nexcluded = "<<value.provenance.excludedObservationCount;
            else text<<Wide(value.diagnostic);
        }
        else
        {
            const auto predictors=PredictorIds(state);
            const auto value=Statistics::FitLinearModel(state.resolved,*firstId,predictors,level);
            text<<Tr(L"Ordinary least squares (Householder QR)",L"普通最小平方法（Householder QR）")<<L"\r\n\r\n";
            if(value.IsReady()){text<<L"n = "<<value.observationCount<<L", df = "<<value.degreesOfFreedom
              <<L"\r\nR2 = "<<NumberText(value.rSquared)<<L", adjusted R2 = "<<NumberText(value.adjustedRSquared)
              <<L"\r\nresidual SE = "<<NumberText(value.residualStandardError)<<L"\r\n";
              for(const auto& coefficient:value.coefficients)text<<Wide(coefficient.columnId)<<L": beta="<<NumberText(coefficient.estimate)<<L", SE="<<NumberText(coefficient.standardError)<<L", t="<<NumberText(coefficient.tStatistic)<<L", p="<<PValueText(coefficient.pValue)<<L"\r\n";}
            else for(const auto& diagnostic:value.diagnostics)text<<Wide(diagnostic)<<L"\r\n";
        }
        SetWindowTextW(state.report,text.str().c_str());SetWindowTextW(state.status,
            Tr(L"Analysis complete or diagnostic shown.",L"分析完成，或已顯示診斷。"));return;
    }
    if(!Number(state.level,level)||level<=0.0||level>=1.0||
        (IsTest(method)&&!Number(state.nullValue,nullValue)))
    {SetWindowTextW(state.status,Tr(L"Confidence level and null value are invalid.",L"信賴水準或虛無值無效。"));return;}
    std::string diagnostic;const auto firstId=ColumnId(state,state.first);
    if(!firstId){SetWindowTextW(state.status,Tr(L"Select a numeric column.",L"請選擇數值欄位。"));return;}
    const auto first=Statistics::ExtractNumericSample(state.resolved,*firstId,diagnostic);
    Statistics::StatisticalResult result;
    const auto alternative=static_cast<Statistics::AlternativeHypothesis>(Combo(state.alternative));
    if(method==Method::OneMeanInterval&&first)result=Statistics::OneSampleMeanConfidenceInterval(*first,level);
    else if(method==Method::OneSampleTest&&first)result=Statistics::OneSampleTTest(*first,nullValue,alternative,level);
    else if(method==Method::WilsonInterval&&first)
    {
        if(std::any_of(first->values.begin(),first->values.end(),[](double value)
            {return value!=0.0&&value!=1.0;}))
        {
            result.method=Statistics::InferenceMethod::WilsonProportionInterval;
            result.status=Statistics::StatisticalResultStatus::IncompatibleType;
            result.diagnostics.push_back("Wilson proportion inference requires an explicitly binary 0/1 numeric column.");
        }
        else
        {
        const auto successes=static_cast<std::size_t>(std::count_if(first->values.begin(),first->values.end(),[](double v){return v!=0.0;}));
        result=Statistics::WilsonProportionConfidenceInterval(successes,first->values.size(),level);
        result.sourceDatasetId=first->sourceDatasetId;result.sourceColumnIds={first->sourceColumnId};
        result.excludedObservations=first->excludedObservations;
        }
    }
    else
    {
        const auto secondId=ColumnId(state,state.second);
        if(!secondId){diagnostic="Select a second numeric column.";}
        else if(method==Method::WelchInterval||method==Method::WelchTest||method==Method::PooledTest)
        {
            const auto second=Statistics::ExtractNumericSample(state.resolved,*secondId,diagnostic);
            if(first&&second)result=method==Method::WelchInterval?
                Statistics::WelchMeanDifferenceConfidenceInterval(*first,*second,level):
                method==Method::PooledTest?Statistics::PooledTTest(*first,*second,nullValue,alternative,level):
                Statistics::WelchTTest(*first,*second,nullValue,alternative,level);
        }
        else
        {
            const auto paired=Statistics::ExtractPairedNumericSample(state.resolved,*firstId,*secondId,diagnostic);
            if(paired)result=method==Method::PairedInterval?
                Statistics::PairedMeanDifferenceConfidenceInterval(*paired,level):
                Statistics::PairedTTest(*paired,nullValue,alternative,level);
        }
    }
    if(!diagnostic.empty()&&!result.IsReady())result.diagnostics.push_back(diagnostic);
    const auto report=Report(result);SetWindowTextW(state.report,report.c_str());
    SetWindowTextW(state.status,result.IsReady()?Tr(L"Analysis complete.",L"分析完成。"):
        Tr(L"Analysis failed validation; see diagnostics.",L"分析驗證失敗；請查看診斷。"));
}

void Layout(Session& state)
{
    RECT client{};GetClientRect(state.window,&client);
    const int dpi=static_cast<int>(GetDpiForWindow(state.window));
    const auto layout=StandaloneInferenceUI::CalculateWorkspaceLayout(
        static_cast<int>(client.right-client.left),
        static_cast<int>(client.bottom-client.top),dpi*100/96,
        static_cast<Method>(Combo(state.method)));
    const std::array labels{state.methodLabel,state.datasetLabel,state.sourceLabel,
        state.firstLabel,state.secondLabel,state.predictorsLabel,
        state.alternativeLabel,state.levelLabel,state.nullLabel,
        state.operationLabel,state.parameterALabel,state.parameterBLabel};
    const std::array controls{state.method,state.dataset,state.sourceStage,
        state.first,state.second,state.predictors,state.alternative,state.level,
        state.nullValue,state.operation,state.parameterA,state.parameterB};
    for(std::size_t index=0;index<layout.fields.size();++index)
    {
        if(!layout.fields[index].visible)continue;
        const auto& label=layout.fields[index].label;
        const auto& control=layout.fields[index].windowControl;
        MoveWindow(labels[index],label.x,label.y,label.width,label.height,FALSE);
        MoveWindow(controls[index],control.x,control.y,control.width,
            control.height,FALSE);
    }
    const auto move=[](HWND control,const StandaloneInferenceUI::Rect& value)
        {MoveWindow(control,value.x,value.y,value.width,value.height,FALSE);};
    move(state.run,layout.run);move(state.report,layout.report);
    move(state.status,layout.status);move(state.copy,layout.copy);
    move(state.exportCsv,layout.exportCsv);move(state.close,layout.close);
    RedrawWindow(state.window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
}

void Initialize(Session& state)
{
    constexpr DWORD combo=CBS_DROPDOWNLIST|WS_VSCROLL;
    state.methodLabel=Add(state.window,L"STATIC",Tr(L"Method",L"方法"),SS_LEFT|SS_CENTERIMAGE,IdFirstLabel);
    state.method=Add(state.window,WC_COMBOBOXW,L"",combo,IdMethod);
    const std::array<std::pair<const wchar_t*,Method>,18> methods{{
        {Tr(L"Normal distribution",L"常態分配"),Method::Normal},
        {Tr(L"Student t distribution",L"Student t 分配"),Method::StudentT},
        {Tr(L"Chi-square distribution",L"卡方分配"),Method::ChiSquare},
        {Tr(L"F distribution",L"F 分配"),Method::FisherF},
        {Tr(L"One-sample mean CI",L"單樣本平均數信賴區間"),Method::OneMeanInterval},
        {Tr(L"Welch mean-difference CI",L"Welch 平均差信賴區間"),Method::WelchInterval},
        {Tr(L"Paired mean-difference CI",L"配對平均差信賴區間"),Method::PairedInterval},
        {Tr(L"Wilson proportion CI",L"Wilson 比例信賴區間"),Method::WilsonInterval},
        {Tr(L"One-sample t-test",L"單樣本 t 檢定"),Method::OneSampleTest},
        {Tr(L"Welch t-test",L"Welch t 檢定"),Method::WelchTest},
        {Tr(L"Paired t-test",L"配對 t 檢定"),Method::PairedTest},
        {Tr(L"Pooled two-sample t-test",L"等變異數雙樣本 t 檢定"),Method::PooledTest},
        {Tr(L"Descriptive statistics",L"描述統計"),Method::Descriptive},
        {Tr(L"Pearson correlation",L"Pearson 相關"),Method::Pearson},
        {Tr(L"Spearman correlation",L"Spearman 等級相關"),Method::Spearman},
        {Tr(L"Multiple linear regression",L"多元線性迴歸"),Method::LinearRegression},
        {Tr(L"Chi-square goodness-of-fit",L"卡方適合度檢定"),Method::ChiGoodness},
        {Tr(L"Chi-square independence",L"卡方獨立性檢定"),Method::ChiIndependence}}};
    for(const auto& [label,value]:methods)AddCombo(state.method,label,static_cast<int>(value));
    SendMessageW(state.method,CB_SETCURSEL,4,0);
    state.datasetLabel=Add(state.window,L"STATIC",Tr(L"Dataset",L"\u8cc7\u6599\u96c6"),SS_LEFT|SS_CENTERIMAGE,IdFirstLabel+20);
    state.dataset=Add(state.window,WC_COMBOBOXW,L"",combo,IdDataset);
    const auto ids=state.document->Datasets().OrderedIds();int selected=0,item=0;
    for(const auto& id:ids){const auto* record=state.document->Datasets().Resolve(id);
        if(!record)continue;AddCombo(state.dataset,record->displayName.c_str(),item);
        if(state.document->DatasetBindings().statisticalInference==id||
            (!state.document->DatasetBindings().statisticalInference&&
             state.document->Datasets().ActiveId()==id))selected=item;++item;}
    SendMessageW(state.dataset,CB_SETCURSEL,selected,0);
    state.sourceLabel=Add(state.window,L"STATIC",Tr(L"Source stage",L"資料階段"),SS_LEFT|SS_CENTERIMAGE,IdFirstLabel+1);
    state.sourceStage=Add(state.window,WC_COMBOBOXW,L"",combo,IdSource);
    AddCombo(state.sourceStage,Tr(L"Original",L"原始"),static_cast<int>(DataModel::DatasetChartSource::Original));
    AddCombo(state.sourceStage,Tr(L"Filtered",L"篩選"),static_cast<int>(DataModel::DatasetChartSource::Filtered));
    AddCombo(state.sourceStage,Tr(L"Derived",L"衍生"),static_cast<int>(DataModel::DatasetChartSource::Derived));
    AddCombo(state.sourceStage,Tr(L"Grouped / aggregated",L"分組／彙總"),static_cast<int>(DataModel::DatasetChartSource::GroupedAggregated));
    SendMessageW(state.sourceStage,CB_SETCURSEL,0,0);
    state.firstLabel=Add(state.window,L"STATIC",Tr(L"First column",L"第一欄位"),SS_LEFT|SS_CENTERIMAGE,IdFirstLabel+2);
    state.first=Add(state.window,WC_COMBOBOXW,L"",combo,IdFirst);
    state.secondLabel=Add(state.window,L"STATIC",Tr(L"Second column",L"第二欄位"),SS_LEFT|SS_CENTERIMAGE,IdFirstLabel+3);
    state.second=Add(state.window,WC_COMBOBOXW,L"",combo,IdSecond);
    state.predictorsLabel=Add(state.window,L"STATIC",Tr(L"Predictors (multi-select)",L"預測變數（可複選）"),SS_LEFT|SS_CENTERIMAGE,IdFirstLabel+21);
    state.predictors=Add(state.window,L"LISTBOX",L"",LBS_EXTENDEDSEL|LBS_NOINTEGRALHEIGHT|WS_BORDER|WS_VSCROLL,IdPredictors);
    state.alternativeLabel=Add(state.window,L"STATIC",Tr(L"Alternative",L"對立假設"),SS_LEFT|SS_CENTERIMAGE,IdFirstLabel+4);
    state.alternative=Add(state.window,WC_COMBOBOXW,L"",combo,IdAlternative);
    AddCombo(state.alternative,Tr(L"Two-sided",L"雙尾"),static_cast<int>(Statistics::AlternativeHypothesis::TwoSided));
    AddCombo(state.alternative,Tr(L"Less",L"小於"),static_cast<int>(Statistics::AlternativeHypothesis::Less));
    AddCombo(state.alternative,Tr(L"Greater",L"大於"),static_cast<int>(Statistics::AlternativeHypothesis::Greater));
    SendMessageW(state.alternative,CB_SETCURSEL,0,0);
    state.levelLabel=Add(state.window,L"STATIC",Tr(L"Confidence level",L"信賴水準"),SS_LEFT|SS_CENTERIMAGE,IdFirstLabel+5);
    state.level=Add(state.window,L"EDIT",L"0.95",WS_BORDER,IdLevel);
    state.nullLabel=Add(state.window,L"STATIC",Tr(L"Null value / x / p",L"虛無值／x／p"),SS_LEFT|SS_CENTERIMAGE,IdFirstLabel+6);
    state.nullValue=Add(state.window,L"EDIT",L"0",WS_BORDER,IdNull);
    state.operationLabel=Add(state.window,L"STATIC",Tr(L"Operation",L"運算"),SS_LEFT|SS_CENTERIMAGE,IdFirstLabel+7);
    state.operation=Add(state.window,WC_COMBOBOXW,L"",combo,IdOperation);
    AddCombo(state.operation,L"PDF",0);AddCombo(state.operation,L"CDF",1);
    AddCombo(state.operation,L"SF",2);AddCombo(state.operation,Tr(L"Quantile",L"分位數"),3);
    SendMessageW(state.operation,CB_SETCURSEL,1,0);
    state.parameterALabel=Add(state.window,L"STATIC",Tr(L"Location / df1",L"位置／自由度 1"),SS_LEFT|SS_CENTERIMAGE,IdFirstLabel+8);
    state.parameterA=Add(state.window,L"EDIT",L"0",WS_BORDER,IdParameterA);
    state.parameterBLabel=Add(state.window,L"STATIC",Tr(L"Scale / df2",L"尺度／自由度 2"),SS_LEFT|SS_CENTERIMAGE,IdFirstLabel+9);
    state.parameterB=Add(state.window,L"EDIT",L"1",WS_BORDER,IdParameterB);
    state.run=Add(state.window,L"BUTTON",Tr(L"Run",L"執行"),BS_PUSHBUTTON,IdRun);
    state.status=Add(state.window,L"STATIC",L"",SS_LEFT|SS_CENTERIMAGE,IdStatus);
    state.report=Add(state.window,L"EDIT",L"",ES_MULTILINE|ES_AUTOVSCROLL|
        ES_READONLY|WS_VSCROLL|WS_BORDER,IdReport);
    state.copy=Add(state.window,L"BUTTON",Tr(L"Copy",L"複製"),BS_PUSHBUTTON,IdCopy);
    state.exportCsv=Add(state.window,L"BUTTON",Tr(L"Export CSV",L"匯出 CSV"),BS_PUSHBUTTON,IdExport);
    state.close=Add(state.window,L"BUTTON",Tr(L"Close",L"關閉"),BS_PUSHBUTTON,IdClose);
    SelectDataset(state);UpdateAvailability(state);state.initialized=true;
}

LRESULT CALLBACK Procedure(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    Session* state=State(window);switch(message)
    {
    case WM_CREATE:state=static_cast<Session*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);state->window=window;SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(state));Initialize(*state);return 0;
    case WM_SIZE:if(state)Layout(*state);return 0;
    case WM_DPICHANGED:
        if(const RECT* suggested=reinterpret_cast<const RECT*>(lParam))
            SetWindowPos(window,nullptr,suggested->left,suggested->top,
                suggested->right-suggested->left,
                suggested->bottom-suggested->top,SWP_NOACTIVATE|SWP_NOZORDER);
        if(state)Layout(*state);return 0;
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO*>(lParam)->ptMinTrackSize={
            Scale(window,700),Scale(window,560)};return 0;
    case WM_COMMAND:if(state){if(LOWORD(wParam)==IdClose){state->done=true;DestroyWindow(window);return 0;}if(LOWORD(wParam)==IdCopy){CopyReport(*state);return 0;}if(LOWORD(wParam)==IdExport){ExportReport(*state);return 0;}if(LOWORD(wParam)==IdRun){Run(*state);return 0;}if(LOWORD(wParam)==IdMethod&&HIWORD(wParam)==CBN_SELCHANGE){SetWindowTextW(state->report,L"");UpdateAvailability(*state);Layout(*state);return 0;}if(LOWORD(wParam)==IdDataset&&HIWORD(wParam)==CBN_SELCHANGE){SelectDataset(*state);return 0;}if(LOWORD(wParam)==IdSource&&HIWORD(wParam)==CBN_SELCHANGE){ResolveSource(*state);return 0;}}break;
    case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:{HDC dc=reinterpret_cast<HDC>(wParam);SetTextColor(dc,Workflow::WorkspaceUI::Current::Text);SetBkColor(dc,Workflow::WorkspaceUI::Current::Panel);SetDCBrushColor(dc,Workflow::WorkspaceUI::Current::Panel);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
    case WM_CTLCOLOREDIT:{HDC dc=reinterpret_cast<HDC>(wParam);SetTextColor(dc,Workflow::WorkspaceUI::Current::Text);SetBkColor(dc,Workflow::WorkspaceUI::Current::Input);SetDCBrushColor(dc,Workflow::WorkspaceUI::Current::Input);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
    case WM_ERASEBKGND:{RECT c{};GetClientRect(window,&c);HBRUSH brush=CreateSolidBrush(Workflow::WorkspaceUI::Current::Panel);FillRect(reinterpret_cast<HDC>(wParam),&c,brush);DeleteObject(brush);return 1;}
    case WM_CLOSE:if(state)state->done=true;DestroyWindow(window);return 0;
    case WM_DESTROY:if(state)state->window=nullptr;return 0;
    }return DefWindowProcW(window,message,wParam,lParam);
}
}

void ShowStandaloneInferenceDialog(HWND owner,
    const Application::EditorStateSession& document)
{
    Session session;session.document=&document;WNDCLASSW type{};type.lpfnWndProc=Procedure;
    type.hInstance=GetModuleHandleW(nullptr);type.lpszClassName=kClassName;
    type.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));RegisterClassW(&type);
    const int dpi=owner?static_cast<int>(GetDpiForWindow(owner)):96;
    HWND window=CreateWindowExW(WS_EX_DLGMODALFRAME,kClassName,
        Tr(L"Statistical Analysis Workspace",L"統計分析工作區"),WS_OVERLAPPED|WS_CAPTION|
        WS_SYSMENU|WS_THICKFRAME,CW_USEDEFAULT,CW_USEDEFAULT,
        Workflow::WorkspaceUI::Scale(760,dpi),Workflow::WorkspaceUI::Scale(660,dpi),
        owner,nullptr,GetModuleHandleW(nullptr),&session);
    if(!window)return;EnableWindow(owner,FALSE);ShowWindow(window,SW_SHOW);UpdateWindow(window);
    MSG message{};while(!session.done&&GetMessageW(&message,nullptr,0,0)>0)
    {if(!IsDialogMessageW(window,&message)){TranslateMessage(&message);DispatchMessageW(&message);}}
    EnableWindow(owner,TRUE);SetForegroundWindow(owner);
}
