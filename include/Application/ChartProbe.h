#pragma once
#include "Application/EditorApplicationServices.h"
#include "ChartType.h"
#include "CoordinateQuery.h"
#include <bit>

namespace Research::ICIA {
using namespace Application;
inline double decayValue(double initial,double period,double x){
    if(!(x>=0&&std::isfinite(x)))throw std::invalid_argument("Outside decay domain");
    return initial*std::exp2(-x/period);
}
enum class Kind { Discrete, Linear, Step, Normal, HalfLife };
struct View {
    ProbeSource key;
    uint64_t revision=0;
    Kind kind=Kind::Discrete;
    std::vector<Point> data;
    double a=0,b=1,peak=0;
    size_t missing=0;
    double analytic(double x)const{
        if(!std::isfinite(x))throw std::invalid_argument("Invalid coordinate");
        if(kind==Kind::HalfLife)return decayValue(a,b,x);
        if(kind==Kind::Normal){
            Statistics::DistributionParameters p;p.location=a;p.scale=b;
            return Probability::Model(p).pdf(x);
        }
        throw std::invalid_argument("Outside analytic domain");
    }
    std::vector<Hit> query(double v,bool inverse) const {
        if(!std::isfinite(v))throw std::invalid_argument("Nonfinite query");
        if(kind==Kind::Discrete||kind==Kind::Linear)return Query(data,v,inverse,kind==Kind::Linear);
        std::vector<Hit> out;
        if(kind==Kind::Step){
            for(size_t i=0;i<data.size();++i){
                auto p=data[i];
                if(inverse&&v==p.y){
                    Hit hit{p.x,p.y,Origin::Original};
                    if(i+1<data.size()){hit.origin=Origin::Overlap;hit.throughX=data[i+1].x;}
                    out.push_back(hit);
                }else if(!inverse&&p.x==v)out.push_back({v,p.y,Origin::Original});
                else if(!inverse&&i+1<data.size()&&p.x<v&&v<data[i+1].x)
                    out.push_back({v,p.y,Origin::Step});
            }
            return out;
        }
        if(!inverse)return {{v,analytic(v),Origin::Function}};
        if(v<=0||v>peak)return {};
        auto push=[&](double x){
            if(!std::isfinite(x))throw std::overflow_error("Inverse overflow");
            out.push_back({x,v,Origin::Function});
        };
        if(kind==Kind::HalfLife)push(b*(std::log2(a)-std::log2(v)));
        else{
            double delta=b*std::sqrt(2*(std::log(peak)-std::log(v)));
            push(a-delta);if(delta>0)push(a+delta);
        }
        return out;
    }
    std::vector<Hit> locate(const ChartProbe& m)const{
        if(m.source!=key)throw std::invalid_argument("Source changed");
        if(m.anchor=="fixed")return {{m.x,m.y,Origin::Fixed}};
        if(m.anchor=="ratio"&&peak<=0)throw std::invalid_argument("Ratio requires a positive maximum");
        return query(m.anchor=="ratio"?peak*m.y:m.anchor=="x"?m.x:m.y,m.anchor!="x");
    }
};
inline View model(bool normal,double a,double b){
    if(!std::isfinite(a)||!(b>0&&std::isfinite(8*b))||(!normal&&a<=0))
        throw std::invalid_argument("Invalid model parameters");
    View v;
    v.key=normal?ProbeSource{"normal","normal.pdf","x","density","normal.pdf"}:
        ProbeSource{"decay","half.life","time","amount","half.life"};
    if(normal)v.key.dataset+="."+std::to_string(std::bit_cast<uint64_t>(a))+"."+std::to_string(std::bit_cast<uint64_t>(b));
    v.revision=1;v.a=a;v.b=b;v.kind=normal?Kind::Normal:Kind::HalfLife;
    v.peak=v.analytic(normal?a:0);
    if(!(v.peak>0&&std::isfinite(v.peak)))throw std::overflow_error("Invalid peak");
    return v;
}
inline View samples(ProbeSource key,const DatasetRecord& r,Kind kind){
    if(key.dataset!=r.id.value||kind==Kind::HalfLife||kind==Kind::Normal)
        throw std::invalid_argument("Incompatible source");
    const auto& d=r.dataset;
    auto index=[&](const std::string& id){
        for(size_t i=0;i<d.columns.size();++i)if(d.columns[i].id==id)return i;
        throw std::invalid_argument("Missing source column");
    };
    auto x=index(key.x),y=index(key.y);
    auto real=[](const auto& c){
        if(auto i=c.IntegerValue()){
            if(*i>9007199254740992LL||*i< -9007199254740992LL)throw std::invalid_argument("Lossy Int64 coordinate");
            return double(*i);
        }
        if(!c.HasFiniteValue())throw std::invalid_argument("Invalid or unsupported coordinate");
        return c.value;
    };
    View v{key,r.revision,kind};v.data.reserve(d.rows.size());
    for(auto& row:d.rows){
        auto& u=row.cells[x];auto& w=row.cells[y];
        if(u.status==DataModel::DatasetCellStatus::Missing||w.status==DataModel::DatasetCellStatus::Missing){
            if(kind!=Kind::Discrete)throw std::invalid_argument("Cannot bridge missing observations");
            ++v.missing;continue;
        }
        Point p{real(u),real(w)};
        if(kind!=Kind::Discrete&&!v.data.empty()&&v.data.back().x>=p.x)
            throw std::invalid_argument("Requires strictly increasing X");
        if(v.data.empty()||p.y>v.peak)v.peak=p.y;
        v.data.push_back(p);
    }
    if(v.data.empty())throw std::invalid_argument("No observations");
    return v;
}
enum class Action { Add, Change, Lock, Visibility, Remove };
enum class Status { Applied, Denied, Stale, Invalid, Locked, Conflict };
enum class QueryStatus { Ok, NoHit, Denied, Stale, Invalid, Overflow };
struct QueryRequest {
    ProbeSource source;
    uint64_t revision;
    double coordinate;
    bool inverse;
};
struct QueryReply {
    QueryStatus status;
    std::vector<Hit> hits;
    size_t excludedPairs=0;
    bool density=false;
};
inline QueryReply inspect(const View& view,const QueryRequest& request,bool permitted){
    if(!permitted)return {QueryStatus::Denied};
    if(request.source!=view.key||request.revision!=view.revision)return {QueryStatus::Stale};
    try{
        auto hits=view.query(request.coordinate,request.inverse);
        return {hits.empty()?QueryStatus::NoHit:QueryStatus::Ok,std::move(hits),view.missing,view.kind==Kind::Normal};
    }catch(const std::overflow_error&){return {QueryStatus::Overflow};}
    catch(const std::invalid_argument&){return {QueryStatus::Invalid};}
}
struct Reply { Status status;uint32_t id=0;std::wstring detail; };
inline Reply edit(LiveDocumentController& doc,uint64_t epoch,const View& view,
                  Action action,ChartProbe m,bool permitted){
    if(!permitted)return {Status::Denied};
    if(doc.Revision()!=epoch)return {Status::Stale};
    if(m.source!=view.key||m.revision!=view.revision)return {Status::Stale};
    if(!doc.BeginTransaction("ICIA marker").Succeeded())return {Status::Conflict};
    struct Guard{LiveDocumentController& d;~Guard(){if(d.IsTransactionActive())d.CancelTransaction();}} guard{doc};
    Status failure=Status::Invalid;
    auto result=doc.PrepareTransaction([&](auto& candidate,std::wstring& error){
        auto& store=candidate.datasetBindings.probes;
        if(view.kind==Kind::HalfLife){
            const auto& source=candidate.datasetBindings.halfLife;
            if(view.key.chart!="decay"||view.a!=source.initial||view.b!=source.period){failure=Status::Stale;return false;}
        }else if(view.kind==Kind::Normal){
            if(view.key!=model(true,view.a,view.b).key)return false;
        }else{
            auto src=candidate.datasets.Resolve({view.key.dataset});
            if(!src||src->revision!=view.revision){failure=Status::Stale;return false;}
            const auto& key=view.key;
            auto matches=[&](const auto& mapping,int type){
                return mapping.xColumnId==key.x&&mapping.yColumnId==key.y&&
                    ((type==int(ChartType::Scatter)&&key.semantics=="scatter"&&view.kind==Kind::Discrete)||
                    (type==int(ChartType::Line)&&key.semantics==(view.kind==Kind::Linear?"line.linear":
                        view.kind==Kind::Step?"line.step":"line")));
            };
            const auto& refs=candidate.datasetBindings;
            bool valid=false;
            if(key.chart=="main")valid=refs.mainChart==src->id&&candidate.singleChartDataset&&
                matches(candidate.singleChartDataset->mapping,candidate.singleChart.chartType);
            else if(key.chart=="life:"+src->id.value)
                valid=!src->analysis.empty()&&key.semantics=="age/lx"&&src->dataset.columns.size()==11&&
                    key.x==src->dataset.columns[0].id&&key.y==src->dataset.columns[3].id&&view.kind==Kind::Discrete;
            else if(key.chart.starts_with("card:")&&candidate.dashboard){
                auto id=key.chart.substr(5);
                auto ref=refs.dashboardCards.find(id);
                if(ref!=refs.dashboardCards.end()&&ref->second==src->id)
                    for(auto& card:candidate.dashboard->cards)
                        if(card.stableId==id&&!card.boardFilter&&!card.localFilter&&card.multiDatasetSources.empty())
                            valid=matches(card.mapping,card.chart.chartType);
            }
            if(!valid){failure=Status::Stale;return false;}
        }
        if((action==Action::Add||action==Action::Change)&&view.kind==Kind::HalfLife&&
            (m.anchor=="x"||m.anchor=="fixed")&&m.x<0)return false;
        if(action==Action::Add){
            if(m.id)return false;
            m.id=store.next++;store.items.push_back(m);
        }else{
            auto it=std::find_if(store.items.begin(),store.items.end(),[&](auto& p){return p.id==m.id&&p.source==view.key;});
            if(it==store.items.end())return false;
            if(action==Action::Lock)it->locked=!it->locked;
            else if(action==Action::Visibility)it->visible=!it->visible;
            else if(it->locked){failure=Status::Locked;return false;}
            else if(action==Action::Remove)store.items.erase(it);
            else if(action==Action::Change)*it=m;
            else return false;
        }
        if(!store.valid())return false;
        if(action==Action::Add||action==Action::Change){
            auto hits=view.locate(m);
            if(hits.empty()||hits.size()>128){error=L"Condition requires 1..128 hits";return false;}
        }
        return true;
    });
    if(!result.Succeeded())return {failure,0,result.error};
    auto committed=doc.CommitTransaction();
    return {committed.Succeeded()?Status::Applied:Status::Conflict,m.id,committed.error};
}
}
