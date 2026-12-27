// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "DatasetRegistry.h"
#include <algorithm>
#include <array>
#include <optional>
#include <stop_token>
#include <string_view>
#include <vector>
#include <utility>

namespace Application::Assistant {
enum class Policy { OfflineOnly, OnDemand, AllowedServices };
enum class Service { Disabled, Rules, Mock, ChatGPT, Local, ApiKey };
enum class State { Disabled, Offline, Blocked, Connecting, SignedOut, AuthorizationRequired,
    Connected, Generating, Limit, Unavailable, LocalModel, Cancelled, Timeout, Denied, Draft, RateLimited };
struct Network {
    Policy policy=Policy::OnDemand;
    bool chatAllowed=false;
    bool permits(Service provider,bool userGesture) const noexcept {
        if(!userGesture)return false;
        if(provider==Service::Rules||provider==Service::Mock)return true; // in-process only
        return provider==Service::ChatGPT&&(policy==Policy::OnDemand||
            (policy==Policy::AllowedServices&&chatAllowed));
    }
};
enum class Kind { Help,Quality,Regression,Compare,Dashboard,Logistic,Explain,Fit,Grid,Derivative,Integral,Agreement,Spectrum,Line,Exp,LogisticFit,Michaelis,Peak,Map };
struct Action {
    Kind kind;
    const char* id;
    const wchar_t *zh,*en,*info,*details;
    bool executable=false;
    size_t maxRows=0;
    const char* schema="guide only";
};
inline constexpr Action registry[]{
 {Kind::Help,"help",L"功能引導",L"Guide",L"請指定研究目的。可詢問分布、迴歸、比較模型、儀表板、Logistic 或結果解讀。",L"Choose a goal: distribution, regression, model comparison, dashboard, logistic or interpretation."},
 {Kind::Quality,"quality",L"資料品質",L"Data quality",L"請指定量測欄與缺失碼。統計 → 描述統計，先查有效筆數、分布及盒鬚圖。離群候選不可自動刪除。",L"Identify measures and missing codes. Use Statistics → Descriptive statistics. Inspect counts and box plots before judging outliers."},
 {Kind::Regression,"regression",L"相關與迴歸",L"Correlation and regression",L"哪一欄是反應值？指定預測變數、樣本與缺失規則，先查相關矩陣與共線性。相關不代表因果。",L"Which response and predictors? Define a common sample and missing policy. Inspect correlations and collinearity. Association is not causation."},
 {Kind::Compare,"study.compare",L"比較線性與指數",L"Linear vs exponential",L"指定時間與反應值。同樣本、原尺度、無權重。將建立固定快照與比較節點，含殘差。殘差圖需另建。",L"Choose time and response. Same rows, original scale, unweighted. Add a fixed snapshot and comparison with residuals. Plot separately.",true,131072,"numeric X,Y -> paired predictions and residuals"},
 {Kind::Dashboard,"dashboard",L"三圖儀表板",L"Three-chart dashboard",L"先確認連續量、分組與時間順序。適用時建立直方圖、分組盒鬚圖及趨勢圖，再加入儀表板。",L"Identify measure, group and time. If appropriate add histogram, grouped box plot and time plot to Dashboard."},
 {Kind::Logistic,"logistic",L"Logistic 模擬",L"Logistic simulation",L"請指定初值、容量、成長率、時間範圍及採樣間隔。建模後輸出須標成模擬資料。",L"Specify initial value, capacity, rate, time range and interval. Label generated data as simulated."},
 {Kind::Explain,"explain",L"解讀與限制",L"Interpretation",L"請選擇研究結果，核對來源版本、樣本、估計量、假設及診斷。此示範不讀取未選取的結果。",L"Select a result. Check provenance, sample, estimate, assumptions and diagnostics. No unselected result is read."},
 {Kind::Fit,"study.fit",L"指數配適",L"Exponential fit",L"選擇時間與反應值。固定快照，原尺度無權重配適。請檢查殘差與可識別性。",L"Select time and response. Fixed snapshot, unweighted original-scale fit. Inspect residuals and identifiability.",true,131072,"numeric X,Y -> fitted values, residuals"},
 {Kind::Grid,"study.grid",L"局部誤差掃描",L"Local RMSE scan",L"指定時間與反應值。固定快照，掃描指數模型兩參數。網格最低點不保證全域最佳。",L"Select time and response. Fixed snapshot, two-parameter exponential grid. Grid minimum is not a global guarantee.",true,32000,"numeric X,Y -> local RMSE grid"},
 {Kind::Derivative,"study.derivative",L"數值微分",L"Derivative",L"X 嚴格遞增，Y 為量測。差分斜率對雜訊敏感。",L"Strictly increasing X and measured Y. Differences amplify noise.",true,131072,"numeric X,Y -> slope"},
 {Kind::Integral,"study.integral",L"累積積分",L"Cumulative integral",L"X 嚴格遞增，Y 為被積量。梯形法假設點間線性。",L"Increasing X and integrand Y. Trapezoids assume linear segments.",true,131072,"numeric X,Y -> cumulative trapezoids"},
 {Kind::Agreement,"study.agreement",L"配對差",L"Paired difference",L"同單位且逐列配對。輸出平均與 X−Y，不能據此認定等效。",L"Matched measurements with equal units. Mean and X minus Y do not prove equivalence.",true,131072,"numeric paired X,Y -> mean,difference"},
 {Kind::Spectrum,"study.spectrum",L"頻譜",L"Spectrum",L"X 為等間隔秒，Y 為訊號。矩形窗，注意頻譜洩漏。",L"Uniform seconds X and signal Y. Rectangular window. Check leakage.",true,131072,"numeric time,signal -> spectrum"},
 {Kind::Line,"fit.line",L"線性 · 預覽",L"Linear preview",L"y=A+B x，輸入 A B 初值",L"y=A+B x. Start A B",true,131072,"X,Y,A,B -> fit"},
 {Kind::Exp,"fit.exp",L"指數 · 預覽",L"Exponential preview",L"y=A exp(r x)，輸入 A r 初值",L"y=A exp(r x). Start A r",true,131072,"X,Y,A,r -> fit"},
 {Kind::LogisticFit,"fit.growth",L"Logistic · 預覽",L"Logistic preview",L"y=A/(1+exp(−r(x−c)))，輸入 A r c 初值",L"y=A/(1+exp(−r(x−c))). Start A r c",true,131072,"X,Y,A,r,c -> fit"},
 {Kind::Michaelis,"fit.mm",L"Michaelis–Menten · 預覽",L"Michaelis–Menten preview",L"v=V S/(K+S)，輸入 V K 正初值。限單一無抑制條件。",L"v=V S/(K+S). Positive V K. Only uninhibited data.",true,131072,"S,v,V,K -> fit"},
 {Kind::Peak,"fit.peak",L"高斯峰 · 預覽",L"Gaussian peak preview",L"y=A exp(−(x−c)²/(2s²))，輸入 A c s，s>0",L"y=A exp(−(x−c)²/(2s²)). Start A c s, s>0",true,131072,"X,Y,A,c,s -> fit"},
 {Kind::Map,"research.map",L"研究草稿",L"Research outline",L"新增獨立心智圖頁面，假設尚待驗證。",L"Append a new mind map page with unverified hypotheses.",false,0,"question -> draft page"}
};
inline const Action* lookup(Kind kind){
    for(auto& entry:registry)if(entry.kind==kind)return &entry;
    return nullptr;
}
inline bool previewFit(Kind k){return k>=Kind::Line&&k<=Kind::Peak;}
struct Proposal { State state;Kind kind=Kind::Help; };
struct Provider {
    virtual ~Provider()=default;
    virtual Proposal suggest(std::wstring_view question,std::stop_token stop) const=0;
};
struct Rules:Provider {

    Proposal suggest(std::wstring_view q,std::stop_token stop={}) const override {
        if(stop.stop_requested())return {State::Cancelled};

        if(q.empty()||q.size()>2048)return {State::Denied};
        std::wstring s(q);
        for(auto& c:s)if(c>=L'A'&&c<=L'Z')c+=32;
        auto has=[&](auto w){return s.find(w)!=std::wstring::npos;};
        Kind k=Kind::Help;
        if(has(L"解釋")||has(L"explain"))k=Kind::Explain;
        else if(has(L"gaussian")||has(L"高斯峰"))k=Kind::Peak;
        else if(has(L"michaelis"))k=Kind::Michaelis;
        else if(has(L"logistic")&&(has(L"fit")||has(L"配適")))k=Kind::LogisticFit;
        else if(has(L"logistic"))k=Kind::Logistic;
        else if(has(L"儀表")||has(L"dashboard"))k=Kind::Dashboard;
        else if(has(L"分布")||has(L"缺失")||has(L"異常")||has(L"missing")||has(L"distribution"))k=Kind::Quality;
        else if(has(L"迴歸")||has(L"相關")||has(L"regress")||has(L"correlation"))k=Kind::Regression;
        else if(has(L"比較")||has(L"compare"))k=Kind::Compare;
        else if(has(L"掃描")||has(L"grid")||has(L"rmse"))k=Kind::Grid;
        else if(has(L"微分")||has(L"derivative"))k=Kind::Derivative;
        else if(has(L"積分")||has(L"integral"))k=Kind::Integral;
        else if(has(L"配對差")||has(L"agreement"))k=Kind::Agreement;
        else if(has(L"頻譜")||has(L"spectrum"))k=Kind::Spectrum;
        else if(has(L"指數")||has(L"exponential"))k=Kind::Fit;
        return {State::Draft,k};
    }
};
struct Mock final:Provider {
    State scenario=State::Draft;
    Proposal suggest(std::wstring_view q,std::stop_token stop={})const override{
        if(stop.stop_requested())return {State::Cancelled};
        return scenario==State::Draft?Rules{}.suggest(q,stop):Proposal{scenario};
    }
};
struct Conversation {
    struct Turn { std::wstring question;Kind intent; };
    std::vector<Turn> turns;
    Kind ask(std::wstring q){
        Kind k=Rules{}.suggest(q).kind;
        if(!turns.empty()&&(q==L"繼續"||q==L"continue"))k=turns.back().intent;
        if(!q.empty()&&q.size()<=2048){
            if(turns.size()==8)turns.erase(turns.begin());
            turns.push_back({std::move(q),k});
        }
        return k;
    }
};
struct Outline {
    std::wstring question;
    std::uint64_t revision{};
    bool chinese{};
    bool operator==(const Outline&)const=default;
    std::vector<std::wstring> branches()const{
        return chinese?std::vector<std::wstring>{L"待驗證假設 · 哪些結果可反駁？",L"方法 · 樣本、變數及比較基準",L"證據 · 尚未連結正式結果",L"限制 · 偏差與不確定度"}:
            std::vector<std::wstring>{L"Hypothesis · What would refute it?",L"Methods · Sample, variables, baseline",L"Evidence · No result linked",L"Limits · Bias and uncertainty"};
    }
    bool valid()const{return question.size()<=120&&question.find_first_not_of(L" \t\r\n")!=question.npos&&
        std::none_of(question.begin(),question.end(),[](wchar_t c){return c<32||c==0x202e;});}
};
// No command, free-form arguments, path, credential or provider name crosses this boundary.
struct Draft {
    Kind kind=Kind::Help;
    std::string source,x,y;
    std::uint64_t revision{},document{};
    std::vector<double> initial;bool gaussian=false;
    bool operator==(const Draft&)const=default;
};
enum class Check { Ready,Guide,Unknown,Denied,Stale,Size,Mapping,Type,Review,Parameters,Units };
inline Check validate(const Draft& d,const DatasetRecord* rec,std::uint64_t document,bool canAppend){
    auto a=lookup(d.kind);
    if(!a)return Check::Unknown;
    if(!a->executable)return Check::Guide;
    if(!canAppend)return Check::Denied;
    if(!rec||d.source.empty()||rec->id.value!=d.source||rec->revision!=d.revision||d.document!=document)return Check::Stale;
    auto& table=rec->dataset;
    if(table.rows.size()<3||table.rows.size()>a->maxRows||table.columns.empty()||
       table.rows.size()>1000000/table.columns.size())return Check::Size;
    if(d.x==d.y||d.x.empty()||d.y.empty())return Check::Mapping;
    if(previewFit(d.kind)){
        if(d.initial.size()!=(d.kind==Kind::Peak||d.kind==Kind::LogisticFit?3:2)||
           !std::all_of(d.initial.begin(),d.initial.end(),[](double v){return std::isfinite(v);})||
           (d.kind==Kind::Peak&&d.initial[2]<=0)||(d.kind==Kind::Michaelis&&(d.initial[0]<=0||d.initial[1]<=0)))return Check::Parameters;
    }else if(!d.initial.empty()||d.gaussian)return Check::Parameters;
    std::string xu,yu;
    for(const auto* id:{&d.x,&d.y}){
        size_t count=0;
        for(auto& column:table.columns)if(column.id==*id){
            if(column.valueType!=DataModel::DatasetValueType::Numeric)return Check::Type;
            (id==&d.x?xu:yu)=column.unit.value_or("");
            ++count;
        }
        if(count!=1)return Check::Mapping;
    }
    if((d.kind==Kind::Agreement&&xu!=yu)||(d.kind==Kind::Spectrum&&!xu.empty()&&xu!="s"))return Check::Units;
    return Check::Ready;
}
class Review {
    std::optional<Draft> shown;
public:
    void cancel(){shown.reset();}
    Check preview(const Draft& d,const DatasetRecord* rec,std::uint64_t doc,bool permission){
        cancel();auto status=validate(d,rec,doc,permission);
        if(status==Check::Ready)shown=d;
        return status;
    }
    Check confirm(const Draft& d,const DatasetRecord* rec,std::uint64_t doc,bool permission,bool userConfirmed){
        auto before=std::exchange(shown,std::nullopt);
        if(!userConfirmed)return Check::Denied;
        if(!before||*before!=d)return Check::Review;
        return validate(d,rec,doc,permission);
    }
};
}

namespace Application::Assistant {
// Pure wire contract. It has no transport, browser or access to any credential store.
struct ChatGPT final:Provider {
    Proposal suggest(std::wstring_view,std::stop_token token) const override {
        return {token.stop_requested()?State::Cancelled:State::Unavailable};
    }
    static bool planGranted(std::string_view grants){
        auto has=[&](std::string_view required){
            auto rest=grants;
            while(!rest.empty()){
                auto n=rest.find(' ');
                if(rest.substr(0,n)==required)return true;
                if(n==std::string_view::npos)break;
                rest.remove_prefix(n+1);
            }
            return false;
        };
        return has("chatgpt.tokens.use.direct")&&has("resource.invoke");
    }
    static State callback(std::string_view expected,std::string_view received,std::string_view issued,
            std::string_view prior,bool denied){
        if(expected.empty()||expected!=received||denied||
           (prior.empty()&&issued.empty())||(!prior.empty()&&!issued.empty()&&prior!=issued))return State::Denied;
        return State::AuthorizationRequired; // ID token validation and granted scope check are still mandatory
    }
    static State failure(int http,bool offline,bool timeout,std::string_view code={}){
        if(http==401)return State::SignedOut;
        if(http==403)return State::AuthorizationRequired;
        if(http==429)return code=="subscription_sharing_usage_limit_exceeded"?State::Limit:State::RateLimited;
        if(offline)return State::Offline;
        if(timeout)return State::Timeout;
        return State::Unavailable;
    }
};
}
