#include "AverageRanks.h"
#include <bit>
#include <cstring>
#include "DesignQR.h"
#include "MultivariateMatrix.h"
#include "ResearchDistance.h"
#include "HierarchicalClustering.h"
#include "StatisticalRegression.h"
#include "StudentizedRange.h"
#include "MultipleComparisons.h"
#include <random>
#include "StatisticalEngine.h"
#include "ExploratoryStatistics.h"
#include "StatisticalInference.h"
#include "ResearchInference.h"
#include "Application/DataTaskExecutor.h"
#include "DatasetInspection.h"
#include "StatisticalQuantile.h"
#include <stdexcept>
#include <set>
#include <numeric>
#include <charconv>

namespace Statistics {
using namespace DataModel;
namespace {
using Check = const std::function<void(double)>&;
using Cell = DatasetCell;
struct Cancelled {};
// Avoid constructing a diagnostic string for every valid sample.
void Require(bool ok,const char* message)
{
    if(!ok) throw std::invalid_argument(message);
}
void Require(bool ok,const std::string& message)
{
    if(!ok) throw std::invalid_argument(message);
}
size_t Index(const TypedDataset& d,const std::string& id,bool numeric=true)
{
    for(size_t i=0;i<d.columns.size();++i)
        if(d.columns[i].id==id){
            Require(!numeric || IsMeasureCandidate(d.columns[i]),"Expected numeric column "+id);
            return i;
        }
    throw std::invalid_argument("Unknown column "+id);
}
double Read(const DatasetRow& row,size_t col)
{
    auto value=ExactNumericProjection(row.cells.at(col));
    if(!value || !std::isfinite(*value))
        throw std::invalid_argument("Missing, invalid, nonfinite or unsafe integer at row ID "+
            std::to_string(row.stableId)+", column index "+std::to_string(col));
    return *value;
}
void Columns(TypedDataset& t,std::initializer_list<const char*> ids)
{
    for(auto id:ids)t.columns.push_back({id,id,DatasetColumnRole::Value,DatasetValueType::Numeric});
}
Cell Number(double x)
{
    Require(std::isfinite(x),"Result outside binary64 range");
    return Cell::Finite(x);
}
struct Accumulator {
    double sum{}, residual{};
    void Add(double x){
        double next=sum+x;
        residual+=std::abs(sum)>=std::abs(x)?(sum-next)+x:(x-next)+sum;
        sum=next;
    }
    double Value() const { return sum+residual; }
};
struct Sample { std::vector<double> values; std::vector<uint64_t> rowIds; size_t missing{}; };
void Summarize(Result& r,DatasetRow& row,Sample& sample,double p,Check check)
{
    auto& c=row.cells;
    auto& v=sample.values;
    double n=static_cast<double>(v.size());
    c.push_back(Number(n+sample.missing));
    c.push_back(Number(n));
    c.push_back(Number(static_cast<double>(sample.missing)));
    if(v.empty()){
        r.warnings.push_back("No valid values in output row "+std::to_string(row.stableId));
        c.resize(r.table.columns.size(),Cell::Missing());
        return;
    }
    size_t comparisons=0;
    if(!sample.rowIds.empty()){
        // Preserve exact ties and row identity for frozen ECDF and outlier queries.
        std::vector<size_t> order(v.size());
        std::iota(order.begin(),order.end(),size_t{});
        std::sort(order.begin(),order.end(),[&](size_t i,size_t j){
            if(++comparisons%16384==0)check(-1);
            return v[i]==v[j]?sample.rowIds[i]<sample.rowIds[j]:v[i]<v[j];
        });
        Matrix sorted{v.size(),3,{}};
        sorted.values.reserve(3*v.size());
        for(auto i:order){
            if(sorted.values.size()%3072==0)check(-1);
            const auto id=sample.rowIds[i];
            sorted.values.insert(sorted.values.end(),{v[i],double(id>>32),double(uint32_t(id))});
        }
        for(size_t i=0;i<v.size();++i)v[i]=sorted.values[3*i];
        const auto key=std::to_string(row.stableId);
        r.outputs.emplace("ordered."+key,std::move(sorted));
        if(v.size()>1){
            const size_t m=(std::min)(size_t(256),v.size());
            Matrix qq{m,2,{}};
            for(size_t i=0;i<m;++i){
                const auto j=i*(v.size()-1)/(m-1);
                auto z=Quantile(DistributionParameters{DistributionKind::Normal},(j+.5)/n);
                Require(z.valid,"Normal quantile unavailable");
                qq.values.insert(qq.values.end(),{z.value,v[j]});
            }
            r.outputs.emplace("normal."+key,std::move(qq));
        }
    }else std::sort(v.begin(),v.end(),[&](double a,double b){
        if(++comparisons%16384==0)check(-1);
        return a<b;
    });
    auto q=[&](double probability){return QuantileType7(v,probability);};
    // Center in original units before scaling so adjacent large integers stay distinct.
    const double center=std::midpoint(v.front(),v.back());
    const double scale=std::max(center-v.front(),v.back()-center);
    Accumulator sum,offset;
    std::vector<double> modes;
    size_t best=1,run=0;
    for(size_t i=0;i<v.size();++i){
        if(i%4096==0)check(-1);
        sum.Add(v[i]);
        if(scale)offset.Add((v[i]-center)/scale);
        run=i && v[i]==v[i-1]?run+1:1;
        if(run>best){modes.clear();best=run;}
        if(run==best && best>1)modes.push_back(v[i]);
    }
    const double mean=sum.Value()/n;
    const double shift=offset.Value()/n;
    Accumulator second,third,fourth;
    if(scale)for(size_t i=0;i<v.size();++i){
        if(i%4096==0)check(-1);
        double z=(v[i]-center)/scale-shift, z2=z*z;
        second.Add(z2);third.Add(z2*z);fourth.Add(z2*z2);
    }
    const double m2=second.Value()/n, sd=scale*std::sqrt(m2);
    const double s=n>1?scale*std::sqrt(second.Value()/(n-1)):0;
    if(!scale || n<2 || mean<=0)r.warnings.push_back("Undefined statistics marked missing in row "+std::to_string(row.stableId));
    Require(!scale || sd*sd>0,"Variance underflow");
    c.insert(c.end(),{Number(sum.Value()),Number(mean),Number(q(.5)),
        modes.size()==1?Number(modes.front()):Cell::Missing(),Number(v.front()),Number(v.back()),
        Number(v.back()-v.front()),n>1?Number(s*s):Cell::Missing(),Number(sd*sd),
        n>1?Number(s):Cell::Missing(),Number(sd),Number(q(p)),Number(q(.75)-q(.25)),
        n>1 && mean>0?Number(s/mean):Cell::Missing(),
        m2?Number(third.Value()/n/std::pow(m2,1.5)):Cell::Missing(),
        m2?Number(fourth.Value()/n/(m2*m2)-3):Cell::Missing()});
    if(modes.size()>1)r.warnings.push_back("Multiple modes in modes."+std::to_string(row.stableId));
    r.outputs.emplace("modes."+std::to_string(row.stableId),std::move(modes));
}
// Tau-b via lexicographic sorting and strict inversion counts (H5-TAU).
#include "PrincipalComponents.inl"
#include "KMeans.inl"
#include "ClusterTree.inl"
#include "RankInference.inl"
#include "GroupInference.inl"
#include "DesignInference.inl"
#include "GeneralizedModel.inl"
#include "SurvivalInference.inl"
#include "CoxInference.inl"
#include "Epidemiology.inl"
PearsonCorrelationResult TauB(Observations pairs,double& z,const Check& check){
    PearsonCorrelationResult result;
    const size_t n=pairs.size();
    result.provenance.validObservationCount=n;
    if(n<2){result.status=StatisticalStatus::InsufficientSample;result.diagnostic="Too few pairs";return result;}
    Require(n<=UINT32_MAX,"Kendall pair count exceeds budget");
    const auto choose=[](uint64_t k){return k*(k-1)/2;};
    std::sort(pairs.begin(),pairs.end());
    check(-1);
    TieTotals xt,yt;
    auto ties=[&](const auto& items,auto same,TieTotals* totals=nullptr){
        uint64_t total=0;
        for(size_t i=0,j;i<n;i=j){
            for(j=i+1;j<n && same(items[i],items[j]);++j){}
            total+=choose(j-i);if(totals)totals->add(double(j-i));
        }
        return total;
    };
    const auto tx=ties(pairs,[](auto a,auto b){return a.first==b.first;},&xt);
    const auto joint=ties(pairs,[](auto a,auto b){return a==b;});
    std::vector<double> values,tmp(n);
    values.reserve(n);
    for(const auto& item:pairs)values.push_back(item.second);
    uint64_t discordant=0;
    // Within each equal-X block Y is already sorted. Equal Y never counts.
    for(size_t width=1;width<n;width*=2){
        check(-1);
        for(size_t begin=0;begin<n;begin+=2*width){
            const auto mid=(std::min)(n,begin+width),end=(std::min)(n,mid+width);
            size_t left=begin,right=mid;
            for(size_t k=begin;k<end;++k){
                if(right==end || (left<mid && values[left]<=values[right]))tmp[k]=values[left++];
                else{discordant+=mid-left;tmp[k]=values[right++];}
            }
        }
        values.swap(tmp);
    }
    const auto ty=ties(values,[](double a,double b){return a==b;},&yt);
    const auto all=choose(n);
    if(tx==all||ty==all){
        result.status=StatisticalStatus::InvalidParameter;result.diagnostic="Constant rank variable";return result;
    }
    const auto comparable=all-tx-(ty-joint);
    const auto score=int64_t(comparable-discordant)-int64_t(discordant);
    if(n>=50){const auto variance=KendallVariance(double(n),xt,yt);Require(variance>0,"Degenerate score variance");z=double(score)/std::sqrt(variance);}
    result.coefficient=std::clamp(double(score)/std::sqrt(double(all-tx)*double(all-ty)),-1.,1.);
    result.status=StatisticalStatus::Ready;
    return result;
}
bool AssociationMethod(const std::string& method){
    return method=="pearson.v1" || method=="spearman.v1" || method=="kendall.b.v1";
}
void CheckAssociation(const Descriptive& p){
    Require(p.group.empty() && p.measures.size()>=2 && p.measures.size()<=32,
        "Select 2 to 32 ungrouped measures");
    const std::set<std::string> ids(p.measures.begin(),p.measures.end());
    Require(!ids.contains("") && ids.size()==p.measures.size(),"Duplicate or empty measure ID");
}
void Association(Result& r,const Input& input,Check check){
    const auto& spec=r.provenance;
    const auto& p=std::get<Descriptive>(spec.parameters);
    CheckAssociation(p);
    const auto& d=input.Dataset();
    const bool extended=spec.algorithmVersion==2;
    Require(p.tail<=2 && (!p.listwise||spec.missing==Missing::Exclude) &&
            (extended||(!p.tail&&!p.listwise)),"Invalid correlation options");
    const bool tau=spec.method=="kendall.b.v1";
    const bool rank=tau || spec.method=="spearman.v1";
    auto& table=r.table;
    for(auto id:{"X","Y"})table.columns.push_back({id,id,DatasetColumnRole::Value,DatasetValueType::Textual});
    Columns(table,{"n","Excluded",tau?"tau_b":rank?"rho":"r"});
    if(extended||!rank)Columns(table,{p.tail==1?"pLower":p.tail==2?"pUpper":"pTwoSided"});
    if(!rank)Columns(table,{"lower95","upper95"});
    table.columns.push_back({"diagnostic","Diagnostic",DatasetColumnRole::Value,DatasetValueType::Textual});
    const auto k=p.measures.size();
    std::vector<size_t> columns;
    std::vector<bool> keep(d.rows.size(),true);
    for(const auto& id:p.measures){
        const auto j=Index(d,id);
        columns.push_back(j);
        for(size_t i=0;i<d.rows.size();++i){
            if(i%1024==0)check(-1);
            const auto& c=d.rows[i].cells.at(j);
            if(c.status==DatasetCellStatus::Missing && spec.missing==Missing::Exclude){if(p.listwise)keep[i]=false;continue;}
            (void)Read(d.rows[i],j);
        }
    }
    std::vector<size_t> counts(k);
    std::vector<bool> varying(k);
    if(extended){
        for(size_t j=0;j<k;++j){
            double first=0;
            for(size_t i=0;i<d.rows.size();++i)if(keep[i]){
                const auto v=ExactNumericProjection(d.rows[i].cells[columns[j]]);
                if(!v)continue;
                if(!counts[j]++)first=*v;
                if(*v!=first)varying[j]=true;
            }
        }
        r.warnings.push_back(p.listwise?"Listwise deletion":spec.missing==Missing::Fail?"Missing rejected":
            "Pairwise deletion: matrix may not be positive semidefinite.");
        r.warnings.push_back(rank?"Exchangeable pairs under independence. No rank CI.":
            "Independent bivariate normal pairs. Fisher CI always central 95%.");
    }else r.warnings.push_back(tau?"Kendall tau-b adjusted for ties. Coefficients only.":rank?"Average ranks for ties. Coefficients only, no rank test.":
        "Independent bivariate normal pairs. H0: rho=0. Unadjusted two-sided p. Approximate Fisher CI.");
    const double z95=1.959963984540054;
    const size_t retained=std::count(keep.begin(),keep.end(),true);
    // Only reuse ranks for exactly the full retained row set of this invocation.
    std::vector<std::vector<double>> commonRanks(k);
    size_t valid=0;
    for(size_t i=0;i<k;++i)for(size_t j=i+1;j<k;++j){
        check(double(table.rows.size())/(k*(k-1)/2));
        const auto& x=p.measures[i];const auto& y=p.measures[j];
        Observations values;
        const bool plotPair=extended&&k<=10;
        std::vector<uint64_t> pairIds;
        if(plotPair)pairIds.reserve(retained);
        values.reserve(d.rows.size());
        for(size_t row=0;row<d.rows.size();++row){
            if(row%2048==0)check(-1);
            if(!keep[row])continue;
            const auto& cells=d.rows[row].cells;
            auto u=ExactNumericProjection(cells[columns[i]]),v=ExactNumericProjection(cells[columns[j]]);
            if(u && v){values.emplace_back(*u,*v);if(plotPair)pairIds.push_back(d.rows[row].stableId);}
        }
        if(extended&&k<=10){
            // At most 256 evenly spaced observations per pair, before rank transforms.
            // Map to the complete pair's extrema, never feed this display layer into inference.
            const size_t count=(std::min)(size_t(256),values.size());
            Matrix xy{count,2,{}},observed{count,4,{}};
            if(count){
                auto lo=values.front(),hi=lo;
                for(auto [a,b]:values){
                    lo.first=(std::min)(lo.first,a);lo.second=(std::min)(lo.second,b);
                    hi.first=(std::max)(hi.first,a);hi.second=(std::max)(hi.second,b);
                }
                auto norm=[](double x,double l,double h){
                    if(l==h)return .5;
                    if(std::isfinite(h-l))return (x-l)/(h-l);
                    return (x*.5-l*.5)/(h*.5-l*.5);
                };
                for(size_t pos=0;pos<count;++pos){
                    const auto index=count==1?0:pos*(values.size()-1)/(count-1);
                    auto [a,b]=values[index];
                    const auto id=pairIds[index];
                    observed.values.insert(observed.values.end(),{double(id>>32),double(uint32_t(id)),a,b});
                    xy.values.push_back(norm(a,lo.first,hi.first));
                    xy.values.push_back(norm(b,lo.second,hi.second));
                }
            }
            if(count)r.outputs["observed."+std::to_string(table.rows.size())]=std::move(observed);
            r.outputs["scatter."+std::to_string(table.rows.size())]=std::move(xy);
        }
        if(rank&&!tau){
            std::vector<double> localX,localY;
            auto& a=values.size()==retained?commonRanks[i]:localX;
            auto& b=values.size()==retained?commonRanks[j]:localY;
            if(a.empty()||b.empty()){
                std::vector<double> scratch;
                scratch.reserve(values.size());
                if(a.empty()){
                    for(const auto& point:values)scratch.push_back(point.first);
                    a=AverageRanks(scratch);
                    check(-1);
                    scratch.clear();
                }
                if(b.empty()){
                    for(const auto& point:values)scratch.push_back(point.second);
                    b=AverageRanks(scratch);
                }
            }
            for(size_t h=0;h<values.size();++h)values[h]={a[h],b[h]};
        }
        double zScore=0;
        const auto pair=tau?TauB(values,zScore,check):ComputePearsonFromFinitePairs(values,d.rows.size());
        check(-1);
        const auto n=pair.provenance.validObservationCount;
        const double a=pair.coefficient;
        auto label=[&](size_t v){
            const auto& col=d.columns[columns[v]];
            if(col.displayName.empty())return Cell::Text(col.id);
            const auto duplicate=std::count_if(columns.begin(),columns.end(),[&](size_t other){
                return d.columns[other].displayName==col.displayName;
            })>1;
            return Cell::Text(duplicate?col.displayName+" ["+col.id+"]":col.displayName);
        };
        DatasetRow row{table.rows.size()+1,{label(i),label(j),Number(double(n)),
            Number(double(d.rows.size()-n)),pair.IsReady()?Number(a):Cell::Missing()}};
        std::string note=pair.diagnostic;
        if(pair.IsReady())++valid;
        if(rank && extended){
            auto prob=Cell::Missing();
            if(pair.IsReady()){
                double value=0;
                if(n<=8 || (tau?n<50:n<=500)){
                    if(n>8 && !r.provenance.seed)r.provenance.seed=5489;
                    auto seed=r.provenance.seed.value_or(0)+i*k+j;
                    value=PermutationP(values,tau,p.tail,seed,check);
                    note=n<=8?"Exact permutation":"MC permutation B=1999";
                }else if(tau){
                    value=TestTail(zScore,p.tail);
                    note="Tie-corrected normal approximation";
                }else{
                    if(1-std::abs(a)>8*std::numeric_limits<double>::epsilon()){
                        value=TestTail(a*std::sqrt((n-2)/((1-a)*(1+a))),p.tail,n-2);
                        note="Asymptotic t";
                    }else note="Boundary rank correlation";
                }
                if(value>0)prob=Number(value);
                else note+=": p unavailable";
            }
            row.cells.push_back(prob);
        }
        if(!rank){
            auto prob=Cell::Missing(),lo=Cell::Missing(),hi=Cell::Missing();
            if(pair.IsReady()){
                if(n<3)note="At least 3 pairs for test";
                else if(1-std::abs(a)<=8*std::numeric_limits<double>::epsilon())note="Boundary correlation. Inference withheld";
                else{
                    const double t=a*std::sqrt(double(n-2)/((1-a)*(1+a)));
                    const auto pv=TestTail(t,p.tail,double(n-2));
                    if(pv>0)prob=Number(pv);
                    else note="Tail below numeric range";
                    if(n>=4){
                        const double h=z95/std::sqrt(double(n-3)),z=std::atanh(a);
                        lo=Number(std::tanh(z-h));hi=Number(std::tanh(z+h));
                    }else note+=" CI requires 4 pairs";
                }
            }
            row.cells.insert(row.cells.end(),{prob,lo,hi});
        }
        row.cells.push_back(Cell::Text(note.empty()?"OK":note));
        table.rows.push_back(std::move(row));
    }
    if(extended)PublishMatrices(r,p,counts,varying);
    Require(valid>0,"No estimable pair. Check constant columns and complete observations.");
}
void Describe(Result& r,const Input& input,Check check)
{
    const auto& d=input.Dataset();
    const auto& p=std::get<Descriptive>(r.provenance.parameters);
    Require((!p.measures.empty() || !p.group.empty()) && p.probability>=0 && p.probability<=1,"Invalid measures or quantile");
    auto& t=r.table;
    const auto useGroup=[&](const Cell& key){
        if(key.status==DatasetCellStatus::Missing && r.provenance.missing==Missing::Exclude)return false;
        Require(key.status==DatasetCellStatus::Finite &&
                (key.payloadKind!=DatasetCellPayloadKind::Numeric || std::isfinite(key.value)),
                "Missing, invalid or nonfinite group");
        return true;
    };
    if(r.provenance.algorithmVersion==3){
        Require(p.measures.empty()&&!p.group.empty(),"Select only an ID column");
        auto j=Index(d,p.group,false);
        std::map<Cell,size_t> keys;
        size_t missing=0,singletons=0;
        Require(d.rows.size()<=100000,"Identifier audit supports at most 100000 rows");
        for(size_t i=0;i<d.rows.size();++i){
            if(i%512==0)check(double(i)/d.rows.size());
            auto& cell=d.rows[i].cells.at(j);
            if(!useGroup(cell)){++missing;continue;}
            Require(cell.textValue.size()<=512,"Identifier exceeds audit size limit");
            auto f=++keys[cell];
            if(f==1)++singletons;
            if(f==2)--singletons;
        }
        Columns(t,{"rows","valid","missing","distinct","singleton.keys","repeated.keys","excess.rows"});
        size_t valid=d.rows.size()-missing;
        t.rows.push_back({1,{Number(double(d.rows.size())),Number(double(valid)),Number(double(missing)),
            Number(double(keys.size())),Number(double(singletons)),Number(double(keys.size()-singletons)),Number(double(valid-keys.size()))}});
        return;
    }
    if(p.measures.empty()){
        const auto key=Index(d,p.group,false);
        auto column=d.columns[key];column.id="group";
        t.columns.push_back(std::move(column));
        t.columns.push_back({"count","Count",DatasetColumnRole::Value,DatasetValueType::Int64});
        std::map<Cell,std::int64_t> counts;
        size_t omitted=0;
        for(size_t i=0;i<d.rows.size();++i){
            if(i%1024==0)check(double(i)/d.rows.size());
            const auto& cell=d.rows[i].cells.at(key);
            if(!useGroup(cell)){++omitted;continue;}
            ++counts[cell];
            Require(counts.size()<=10000,"Group output budget exceeded");
        }
        if(d.columns[key].valueType==DatasetValueType::Ordinal){
            for(auto& level:d.columns[key].categories){
                auto it=counts.find(Cell::Category(level.id));
                if(it==counts.end())continue;
                t.rows.push_back({t.rows.size()+1,{it->first,Cell::Integer(it->second)}});
            }
            Require(t.rows.size()==counts.size(),"Unknown ordinal level");
        }else for(const auto& [cell,count]:counts){
            check(-1);
            t.rows.push_back({t.rows.size()+1,{cell,Cell::Integer(count)}});
        }
        r.outputs.emplace("frequency.missing",double(omitted));
        if(omitted)r.warnings.push_back("Excluded missing group rows: "+std::to_string(omitted));
        if(counts.empty())r.warnings.push_back("No groups");
        return;
    }
    t.columns.push_back({"measure","Measure",DatasetColumnRole::Value,DatasetValueType::Textual});
    const bool grouped=!p.group.empty();
    const size_t key=grouped?Index(d,p.group,false):0;
    if(grouped){
        auto column=d.columns[key]; column.id="group";t.columns.push_back(column);
    }
    Columns(t,{"count","valid","missing","sum","mean","median","mode","min","max","range",
        "sampleVariance","populationVariance","sampleSD","populationSD","quantile","iqr","cv","skewness","excessKurtosis"});
    std::set<std::string> seen;
    size_t excluded=0,missingGroups=0;
    // Match the PCA cell ceiling. Ordered records have three binary64 words
    // per valid observation. Bound both packed payload and temporary order indices.
    constexpr size_t maxOrderedBytes=96000000;
    constexpr size_t maxOrderedCells=maxOrderedBytes/(3*sizeof(double));
    const bool retain=d.rows.size()<=maxOrderedCells/p.measures.size();
    if(!retain)r.warnings.push_back("Distribution snapshot exceeds 4M cells. Select fewer measures for plots.");
    for(const auto& id:p.measures){
        Require(seen.insert(id).second,"Duplicate measure");
        size_t col=Index(d,id);
        std::map<Cell,Sample> groups;
        if(!grouped)groups[Cell::Missing()];
        for(size_t i=0;i<d.rows.size();++i){
            if(i%1024==0)check((seen.size()-1+0.7*i/d.rows.size())/p.measures.size());
            const auto& row=d.rows[i];
            static const auto ungrouped=Cell::Missing();
            const auto& group=grouped?row.cells[key]:ungrouped;
            if(grouped && !useGroup(group)){if(seen.size()==1)++missingGroups;continue;}
            auto& sample=groups[group];
            Require(groups.size()+t.rows.size()<=10000,"Group output budget exceeded");
            if(row.cells[col].status==DatasetCellStatus::Missing && r.provenance.missing==Missing::Exclude){
                ++sample.missing;++excluded;
            }else {
                sample.values.push_back(Read(row,col));
                if(retain)sample.rowIds.push_back(row.stableId);
            }
        }
        for(auto& [group,sample]:groups){
            check(-1);
            DatasetRow row{t.rows.size()+1,{Cell::Text(id)}};
            if(grouped)row.cells.push_back(group);
            Summarize(r,row,sample,p.probability,check);
            if(retain && d.columns[col].unit){
                const auto& unit=*d.columns[col].unit;
                r.outputs.emplace("unit."+std::to_string(row.stableId),std::vector<double>(unit.begin(),unit.end()));
            }
            t.rows.push_back(std::move(row));
        }
    }
    if(missingGroups)r.warnings.push_back("Excluded missing group rows: "+std::to_string(missingGroups));
    if(excluded)r.warnings.push_back("Excluded missing measure cells: "+std::to_string(excluded));
    if(t.rows.empty())r.warnings.push_back("No groups");
}
void LifeTable(Result& r,const Input& input,Check check)
{
    const auto& d=input.Dataset();
    const auto& p=std::get<Life>(r.provenance.parameters);
    const auto n=d.rows.size();
    Require(n && p.closed && p.width.empty()!=p.end.empty(),"Require closed intervals and either width or end");
    Require(p.uniform==p.ax.empty(),"Supply ax or explicitly request uniform deaths");
    Require(r.provenance.missing==Missing::Fail,"Life tables cannot exclude intervals");
    const auto age=Index(d,p.age), interval=Index(d,p.width.empty()?p.end:p.width);
    const auto value=Index(d,p.value), ax=p.uniform?0:Index(d,p.ax);
    double l=p.basis==Basis::Survivors?Read(d.rows[0],value):p.radix;
    Require(l>0 && std::isfinite(l),"Invalid radix");
    const double initial=l;
    auto& t=r.table;
    Columns(t,{"age","width","ax","lx","dx","qx","px","Lx","Tx","ex","Sx"});
    if(p.uniform)r.warnings.push_back("Uniform deaths assumed in every finite interval");
    double end=0;
    for(size_t i=0;i<n;++i){
        check(.75*i/n);
        const auto& row=d.rows[i];
        double x=Read(row,age), w=Read(row,interval);
        if(p.width.empty())w-=x;
        Require(x>=0 && w>0 && x+w>x && std::isfinite(x+w) &&
            (!i || std::abs(x-end)<=8*std::numeric_limits<double>::epsilon()*std::max(end,x)),
            "Invalid or discontinuous interval at row "+std::to_string(i+1));
        end=x+w;
        double a=p.uniform?w/2:Read(row,ax);
        Require(a>=0 && a<=w && l>0,"Invalid ax or extinct population");
        double v=Read(row,value), deaths=0,q=0,next=0;
        if(p.basis==Basis::Probability){
            Require(v>=0 && v<=1,"Invalid probability");
            q=v;deaths=l*q;next=l*(1-q);
        }else{
            if(p.basis==Basis::Survivors){
                next=i+1<n?Read(d.rows[i+1],value):0;
                Require(next>=0 && next<=l,"Increasing or negative survivors");
                deaths=l-next;
            }else{
                Require(v>=0 && v<=l,"Invalid death count");
                deaths=v;next=l-v;
            }
            q=deaths/l;
        }
        Require((i+1==n)?(q==1 && next==0):(q<1 && next>0),"Inconsistent terminal survivors");
        Require((q==0)==(deaths==0),"Probability or death count underflow");
        t.rows.push_back({row.stableId,{Number(x),Number(w),Number(a),Number(l),Number(deaths),
            Number(q),Number(1-q),Number(w*next+a*deaths),Cell::Missing(),Cell::Missing(),Number(l/initial)}});
        l=next;
    }
    Accumulator total;
    for(size_t i=n;i-->0;){
        check(1-.25*i/n);
        auto& c=t.rows[i].cells;
        total.Add(c[7].value);
        c[8]=Number(total.Value());c[9]=Number(total.Value()/c[3].value);
    }
    r.outputs["initialExpectancy"]=total.Value()/initial;
}
void Inference(Result& r,const Input& input,Check check){
    const auto& s=r.provenance;
    const auto& p=std::get<InferenceParameters>(s.parameters);
    Require(p.tail<=2,"Invalid test direction");
    auto test=s.method=="mean.z.v1"?Research::Test::KnownSigmaMean:
        s.method=="proportion.score.v1"?Research::Test::ProportionScore:Research::Test::NormalVariance;
    Research::Hypothesis h{test,s.source,s.revision,p.column,p.nullValue,p.level,p.knownSigma,
        AlternativeHypothesis(p.tail),s.missing};
    auto result=Research::Evaluate(input,h,{},check);
    Require(result.methodId==s.method,"Method mismatch");
    auto& table=r.table;
    table.columns={{"metric","Metric",DatasetColumnRole::Value,DatasetValueType::Textual},
                   {"value","Value",DatasetColumnRole::Value,DatasetValueType::Numeric}};
    auto emit=[&](std::string name,double x){
        Require(std::isfinite(x),"Nonfinite inference result");
        r.outputs[name]=x;
        table.rows.push_back({table.rows.size()+1,{Cell::Text(name),Cell::Finite(x)}});
    };
    emit("n",double(result.count));emit("Excluded",double(result.excluded));
    emit("Estimate",result.estimate);emit("Null",p.nullValue);
    if(result.standardError)emit("SE",*result.standardError);
    emit("Statistic",result.statistic);
    if(result.df)emit("df",*result.df);
    emit("p",result.p);emit("Level",p.level);
    emit("CI lower",result.central.lower);emit("CI upper",result.central.upper);
    if(result.leftCritical)emit("Left critical",*result.leftCritical);
    if(result.rightCritical)emit("Right critical",*result.rightCritical);
    if(result.p==0)r.warnings.push_back("Tail below numerical resolution; zero is not an exact probability.");
    r.warnings.push_back(result.assumption);
}
}
std::optional<StudySize> PlanStudy(const StudyPlan& plan){
    using D=PlanningDesign;
    auto [design,effect,sd,p,alpha,power,ratio,loss,tail]=plan;
    if(tail < -1 || tail>1 || (tail&&tail*effect<=0))return {};
    bool two=design==D::TwoMeans||design==D::TwoProportions;
    if(!(alpha>0&&alpha<.5&&power>.5&&power<1&&loss>=0&&loss<1&&
         ratio>0&&std::isfinite(ratio)&&(two||ratio==1)&&effect!=0&&std::isfinite(effect)))return {};
    auto crit=Quantile(DistributionParameters{DistributionKind::Normal},1-alpha/(tail?1.:2.));
    auto target=Quantile(DistributionParameters{DistributionKind::Normal},power);
    if(!crit.valid||!target.valid)return {};
    double nullSD,altSD;
    if(design==D::Proportion||design==D::TwoProportions){
        double q=p+effect;
        if(!(p>0&&p<1&&q>0&&q<1))return {};
        double pool=two?p+(q-p)*(ratio/(1+ratio)):p;
        nullSD=std::sqrt(pool*(1-pool)*(two?1+1/ratio:1));
        altSD=std::sqrt(two?p*(1-p)+q*(1-q)/ratio:q*(1-q));
    }else{
        if((design!=D::Mean&&design!=D::Paired&&design!=D::TwoMeans)||!(sd>0&&std::isfinite(sd)))return {};
        nullSD=altSD=sd*std::sqrt(two?1+1/ratio:1);
    }
    double root=(crit.value*nullSD+target.value*altSD)/std::abs(effect);
    double a=std::ceil(root*root),b=two?std::ceil(a*ratio):0;
    if(!(a>=2&&(!two||b>=2)&&std::max(a,b)/(1-loss)<=1.e12))return {};
    if(design==D::Proportion||design==D::TwoProportions){
        const double q=p+effect;
        if(a*std::min(p,1-p)<5||(two?b:a)*std::min(q,1-q)<5)return {};
    }
    // Evaluate power with actual integer allocation, not the requested ratio.
    if(two){
        ratio=b/a;
        if(design==D::TwoMeans)nullSD=altSD=sd*std::sqrt(1+1/ratio);
        else{
            double q=p+effect,pool=(p+ratio*q)/(1+ratio);
            nullSD=std::sqrt(pool*(1-pool)*(1+1/ratio));
            altSD=std::sqrt(p*(1-p)+q*(1-q)/ratio);
        }
    }
    const double shift=std::abs(effect)*std::sqrt(a);
    double achieved=.5*(std::erfc((crit.value*nullSD-shift)/(std::sqrt(2.)*altSD))+
                          (tail?0.:std::erfc((crit.value*nullSD+shift)/(std::sqrt(2.)*altSD))));
    if(!std::isfinite(achieved)||achieved+1e-12<power)return {};
    return StudySize{size_t(a),size_t(b),size_t(std::ceil(a/(1-loss))),size_t(std::ceil(b/(1-loss))),achieved};
}
const std::vector<Method>& Methods()
{
    static const std::vector<Method> methods{
        {"describe","Descriptive statistics","Summary","H-DESC-1",Describe},
        {"life","Closed abridged life table","Demography","H-LIFE-1",LifeTable},
        {"mean.z.v1","Known sigma Z","Inference","H34-NIST-22",Inference},
        {"proportion.score.v1","Proportion score","Inference","H34-NIST-24",Inference},
        {"variance.chi2.v1","Normal variance","Inference","H34-NIST-358",Inference},
        {"pearson.v1","Pearson correlation","Association","H5-PAIR",Association},
        {"spearman.v1","Spearman correlation","Association","H5-PAIR",Association},
        {"kendall.b.v1","Kendall tau-b","Association","H5-TAU",Association},
        {"partial.r1","Partial Pearson","Association","H5-PART",Partial},
        {"anova.one","One-way ANOVA","Group comparison","H5-ONE",OneWay},
        {"anova.welch","Welch ANOVA","Group comparison","H5-ONE",OneWay},
        {"anova.levene","Levene","Group comparison","H5-VAR",OneWay},
        {"anova.bf","Brown-Forsythe","Group comparison","H5-VAR",OneWay},
        {"anova.two","Balanced two-way ANOVA","Group comparison","H5-TWO",TwoWay},
        {"rank.kw","Kruskal-Wallis","Rank tests","H5-NP",RankGroups},
        {"rank.friedman","Friedman","Rank tests","H5-NP",RankGroups},
        {"partial.multi","Partial Pearson QR","Association","H5-QR",PartialMulti},
        {"anova.seq","Type I ANOVA","Group comparison","H5-QR",Factorial},
        {"anova.marginal","Type II ANOVA","Group comparison","H5-QR",Factorial},
        {"anova.adjusted","Type III ANOVA","Group comparison","H5-QR",Factorial},
        {"anova.tukey","Tukey HSD / Kramer","Post-hoc","H5-RANGE",OneWay},
        {"anova.games","Games-Howell","Post-hoc","H5-RANGE",OneWay},
        {"model.ols","Linear regression","Models","H6-OLS",Linear},
        {"model.linear","Linear with terms","Models","H6-TERMS",ExpandedLinear},
        {"model.logit","Binary logistic","Models","H6-GLM",Generalized},
        {"model.poisson","Poisson","Models","H6-GLM",Generalized},
        {"survival.km","Kaplan-Meier","Survival","H7-KM",KaplanMeier},
        {"model.cox","Cox proportional hazards","Survival","H7-COX",Cox},
        {"epi.cohort","Cohort - risk","Epidemiology","H8-EPI",Epidemiology},
        {"epi.cross","Cross-section - prevalence","Epidemiology","H8-EPI",Epidemiology},
        {"epi.casecontrol","Case-control - OR","Epidemiology","H8-EPI",Epidemiology},
        {"epi.incidence","Incidence per person-time","Epidemiology","H8-EPI",Epidemiology},
        {"epi.mortality","Mortality per person-time","Epidemiology","H8-EPI",Epidemiology},
        {"epi.diagnostic","Diagnostic - ROC","Epidemiology","H8-EPI",Epidemiology},
        {"epi.trial","Trial - adverse event","Epidemiology","H8-EPI2",Epidemiology},
        {"epi.population","Cohort - population AF","Epidemiology","H8-EPI2",Epidemiology},
        {"epi.rates","Incidence by exposure","Epidemiology","H8-EPI2",Epidemiology},
        {"epi.mh","Stratified cohort","Epidemiology","H8-EPI2",Epidemiology},
        {"epi.mhcc","Stratified case-control","Epidemiology","H8-EPI2",Epidemiology},
        {"epi.direct","Direct standardization","Epidemiology","H8-EPI2",Epidemiology},
        {"epi.smr","Mortality - SMR","Epidemiology","H8-EPI2",Epidemiology},
        {"epi.sir","Incidence - SIR","Epidemiology","H8-EPI2",Epidemiology},
        {"epi.low","Diagnostic - low positive","Epidemiology","H8-EPI2",Epidemiology},
        {"cluster.lloyd","K-means++","Multivariate","H9-KM",Lloyd},
        {"pca.cov","PCA covariance","Multivariate","H9-PCA",PrincipalComponents},
        {"pca.cor","PCA correlation","Multivariate","H9-PCA",PrincipalComponents},
        {"cluster.tree","Hierarchical clustering","Multivariate","H9-TREE",TreeCluster}};
    return methods;
}
bool Result::Current(const Application::DatasetRegistry& registry,std::uint64_t epoch) const
{
    const auto* record=registry.Resolve(provenance.source);
    return Ok() && epoch==provenance.documentEpoch && record && record->revision==provenance.revision;
}
Application::DatasetRegistryResult Result::Export(Application::DatasetRegistry& registry,
    std::uint64_t epoch,DatasetId target,std::wstring name) const
{
    if(!Ok() || (provenance.update==Update::Live && !Current(registry,epoch)))
        return {Application::DatasetRegistryStatus::RevisionConflict,"Incomplete or stale analysis"};
    if(provenance.update==Update::Fixed)
        name+=L" [fixed r"+std::to_wstring(provenance.revision)+L"]";
    return registry.Create({std::move(target),std::move(name),1,table,{}});
}
Result Run(Specification spec,const Input& input,Job* job,std::stop_token shutdown)
{
    Result r;
    r.provenance=std::move(spec);
    const auto& s=r.provenance;
    auto check=[&](double progress){
        if(shutdown.stop_requested() || (job && job->stop.stop_requested()))throw Cancelled{};
        if(job && progress>=0)job->progress.store(static_cast<int>(99*progress));
    };
    try{
        check(0);
        Require(!s.id.empty() && s.source==input.Id() && s.revision==input.Revision(),"Input identity mismatch");
        Require(s.methodVersion==1 && (s.algorithmVersion==1 || (s.algorithmVersion==2 && AssociationMethod(s.method)) || (s.algorithmVersion==3 && s.method=="describe")),"Unsupported version");
        auto method=std::find_if(Methods().begin(),Methods().end(),[&](auto& m){return m.id==s.method;});
        Require(method!=Methods().end(),"Unknown method");
        r.table.sourceId=s.id;
        r.table.origin=DatasetOrigin::Derived;
        r.table.lineage.push_back({s.source.value,s.method+".v"+std::to_string(s.algorithmVersion)+"."+s.id+".rev"+std::to_string(s.revision)});
        method->run(r,input,check);
        if(s.method.starts_with("cluster."))ClusterProjection(r,input,check);
        Require(r.table.IsValid(),"Invalid output table");
        check(1);
        if(job)job->progress=100;
        return r;
    }catch(Cancelled&){r.cancelled=true;}
    catch(const std::exception& e){r.error=e.what();}
    r.table={};r.outputs.clear();return r;
}
std::shared_ptr<Job> Submit(Specification s,Input input)
{
    auto job=std::make_shared<Job>();
    const auto n=input.Dataset().rows.size();
    const auto* p=std::get_if<Descriptive>(&s.parameters);
    const double bytes=1048576.0+(s.method=="describe"&&s.algorithmVersion==3?1048576.+n*768.:s.method=="cluster.tree"?16777216.:s.method=="cluster.lloyd"?16777216.+n*(128.+24.*(p?p->measures.size():0)):IsPca(s.method)?8388608.0+n*(64.0+32.0*(p?p->measures.size():0)):s.method.starts_with("epi.")?160.0*n+4194304.0:s.method=="survival.km"?2048.0*n+2097152.0:ExtendedModel(s.method)?3072.0*n+4194304.0:s.method=="model.ols"?1024.0*n+4194304.0:s.method=="partial.multi"?384.0*n+2097152.0:GroupMethod(s.method)?256.0*n+16777216.0:AssociationMethod(s.method)?(192.0+(p&&s.method.starts_with("spearman")?8.0*p->measures.size():0.0))*n+2097152.0:p?64.0*n+24.0*n*p->measures.size()+
        4096.0*std::min(10000.0,(p->group.empty()?1.0:double(n))*std::max<size_t>(1,p->measures.size())):2048.0*n);
    if(bytes>536870912 || !Application::SharedDataTaskExecutor().Submit(
        [job,s=std::move(s),input=std::move(input)](std::stop_token token){
            job->completed.store(std::make_shared<const Result>(Run(s,input,job.get(),token)));
        },static_cast<std::uint64_t>(bytes)))return {};
    return job;
}
}

namespace Statistics {
namespace {
struct Fields {
    std::vector<std::string> data;
    const std::vector<std::string>* input=nullptr;
    Fields()=default;
    explicit Fields(const Application::AnalysisPayload& stored):input(&stored.Fields()) {}
    size_t at=0;
    void Put(std::string value){data.push_back(std::move(value));}
    template<class T> void Num(T x){
        char buf[64];auto end=std::to_chars(buf,buf+64,x);
        Require(end.ec==std::errc{},"Invalid number");
        data.emplace_back(buf,end.ptr);
    }
    const std::string& Get(){return input->at(at++);}
    template<class T> T Read(){
        T x{};const auto& v=Get();
        auto end=std::from_chars(v.data(),v.data()+v.size(),x);
        Require(end.ec==std::errc{} && end.ptr==v.data()+v.size() && std::isfinite(double(x)),"Bad numeric field");
        return x;
    }
    size_t Count(){
        auto n=Read<size_t>();Require(n<=input->size()-at,"Invalid field count");return n;
    }
    bool Flag(){auto x=Read<unsigned>();Require(x<=1,"Bad flag");return x!=0;}
};
}
Application::DatasetRegistryResult Publish(Application::DatasetRegistry& registry,const Result& r,std::uint64_t epoch)
{
    const auto& s=r.provenance;
    if(!r.Current(registry,epoch) || s.id==s.source.value)
        return {Application::DatasetRegistryStatus::RevisionConflict,"Stale or invalid analysis"};
    Fields f;
    f.Put("H1");f.Put(s.id);f.Put(s.method);f.Num(s.methodVersion);f.Num(s.algorithmVersion);
    f.Put(s.source.value);f.Num(s.revision);f.Num(s.documentEpoch);
    f.Num(int(s.missing));f.Num(int(s.update));f.Num(int(s.seed.has_value()));if(s.seed)f.Num(*s.seed);
    if(auto p=std::get_if<Descriptive>(&s.parameters)){
        f.Num(p->measures.size());for(auto& id:p->measures)f.Put(id);
        f.Put(p->group);f.Num(p->probability);
        if(s.method=="cluster.lloyd"){
            const auto& c=p->clusters;
            f.Num(c.k);f.Num(c.starts);f.Num(c.limit);f.Num(c.tolerance);f.Num(int(c.standardize));
        }
        if(s.method=="cluster.tree"){
            f.Num(p->linkage);f.Num(p->clusters.k);f.Num(int(p->clusters.standardize));
            f.Num(int(p->cutHeight.has_value()));if(p->cutHeight)f.Num(*p->cutHeight);
        }
        if(IsPca(s.method))f.Num(p->components);
        if(ExtendedModel(s.method)){
            const auto& t=p->terms;
            if(s.method=="model.cox"){f.Put(t.event);f.Num(unsigned(t.breslow));}
            f.Put(t.factor);f.Put(t.reference);f.Put(t.offset);
            for(bool flag:{t.sumCoding,t.interaction,t.quadratic,t.exposure})f.Num(unsigned(flag));
        }
        if(s.algorithmVersion==2){f.Num(unsigned(p->listwise));f.Num(p->tail);}
    }else if(auto test=std::get_if<InferenceParameters>(&s.parameters)){
        f.Put(test->column);f.Num(test->nullValue);f.Num(test->knownSigma);f.Num(test->level);f.Num(test->tail);
    }else{
        auto& l=std::get<Life>(s.parameters);
        f.Num(int(l.basis));f.Put(l.age);f.Put(l.width);f.Put(l.end);f.Put(l.value);f.Put(l.ax);
        f.Num(l.radix);f.Num(int(l.uniform));f.Num(int(l.closed));
    }
    f.Num(r.warnings.size());for(auto& w:r.warnings)f.Put(w);
    f.Num(r.outputs.size());
    for(auto& [key,v]:r.outputs){
        f.Put(key);
        if(auto m=std::get_if<Matrix>(&v);m&&m->values.size()>128){
            // H1 extension: little-endian binary64, 256 KiB per string. Old scalar matrices remain readable.
            f.Num(4);f.Num(m->rows);f.Num(m->columns);
            constexpr size_t block=32768;
            f.Num((m->values.size()+block-1)/block);
            for(size_t first=0;first<m->values.size();first+=block){
                size_t len=(std::min)(block,m->values.size()-first);
                std::string bytes(len*8,'\0');
                for(size_t i=0;i<len;++i){
                    auto bits=std::bit_cast<uint64_t>(m->values[first+i]);
                    for(unsigned j=0;j<8;++j)bytes[8*i+j]=char((bits>>(8*j))&255);
                }
                f.Put(std::move(bytes));
            }
            continue;
        }
        f.Num(v.index());
        if(auto x=std::get_if<double>(&v))f.Num(*x);
        else if(auto vec=std::get_if<std::vector<double>>(&v)){
            f.Num(vec->size());for(auto x:*vec)f.Num(x);
        }else if(auto m=std::get_if<Matrix>(&v)){
            f.Num(m->rows);f.Num(m->columns);f.Num(m->values.size());for(auto x:m->values)f.Num(x);
        }else return {Application::DatasetRegistryStatus::InvalidDataset,"Extra table requires a separate derived dataset"};
    }
    auto name=(s.method=="cluster.tree"?L"Hierarchy - ":s.method=="cluster.lloyd"?L"K-means - ":IsPca(s.method)?L"PCA - ":s.method.starts_with("epi.")?L"Epi - ":s.method=="model.cox"?L"Cox - ":s.method=="survival.km"?L"KM - ":s.method=="life"?L"Life table - ":s.method=="describe"?L"Descriptives - ":
        s.method=="mean.z.v1"?L"Mean Z - ":s.method=="proportion.score.v1"?L"Proportion score - ":
        s.method=="model.logit"?L"Logit - ":s.method=="model.poisson"?L"Poisson - ":
        s.method=="model.linear"?L"Linear - ":s.method=="model.ols"?L"OLS - ":s.method=="anova.tukey"?L"Tukey - ":s.method=="anova.games"?L"Games-Howell - ":
        s.method=="partial.multi"?L"Partial QR - ":s.method=="anova.seq"?L"Type I - ":
        s.method=="anova.marginal"?L"Type II - ":s.method=="anova.adjusted"?L"Type III - ":
        s.method=="rank.kw"?L"Kruskal-Wallis - ":s.method=="rank.friedman"?L"Friedman - ":
        s.method=="anova.two"?L"A x B - ":s.method=="anova.levene"?L"Levene - ":s.method=="anova.bf"?L"Brown-Forsythe - ":
        s.method=="partial.r1"?L"Partial - ":s.method=="anova.one"?L"ANOVA - ":s.method=="anova.welch"?L"Welch - ":
        s.method=="kendall.b.v1"?L"Kendall - ":s.method=="pearson.v1"?L"Pearson - ":s.method=="spearman.v1"?L"Spearman - ":L"Variance - ")+std::wstring(s.id.begin(),s.id.end());
    Application::DatasetRecord record{{s.id},name,1,r.table,{},std::move(f.data)};
    if(auto old=registry.Resolve(record.id)){
        auto previous=Restore(*old);
        if(!previous.Ok() || previous.provenance.update!=Update::Live ||
            s.update!=Update::Live || previous.provenance.method!=s.method)
            return {Application::DatasetRegistryStatus::RevisionConflict,"Cannot replace fixed or unrelated result"};
        return registry.RefreshAnalysis(std::move(record));
    }
    return registry.Create(std::move(record));
}
Result Restore(const Application::DatasetRecord& record)
{
    Result r;
    try{
        Fields f{record.analysis};
        auto& s=r.provenance;
        Require(f.Get()=="H1","Unknown analysis format");s.id=f.Get();s.method=f.Get();
        s.methodVersion=f.Read<unsigned>();s.algorithmVersion=f.Read<unsigned>();
        Require(s.methodVersion==1 && (s.algorithmVersion==1 || (s.algorithmVersion==2 && AssociationMethod(s.method)) || (s.algorithmVersion==3 && s.method=="describe")) &&
            std::any_of(Methods().begin(),Methods().end(),[&](auto& m){return m.id==s.method;}),
            "Unsupported analysis version or method");
        s.source.value=f.Get();s.revision=f.Read<uint64_t>();s.documentEpoch=f.Read<uint64_t>();
        Require(s.id==record.id.value && record.dataset.sourceId==s.id && !record.dataset.lineage.empty() &&
            record.dataset.lineage.front().sourceDatasetId==s.source.value,"Invalid analysis lineage");
        s.missing=Missing(f.Flag());s.update=Update(f.Flag());if(f.Flag())s.seed=f.Read<uint64_t>();
        if(s.method.starts_with("epi.") || s.method=="survival.km" || s.method=="describe" || s.method=="cluster.lloyd" || s.method=="cluster.tree" || IsPca(s.method) || AssociationMethod(s.method) || GroupMethod(s.method)||ExtendedModel(s.method)){
            Descriptive d;
            for(auto n=f.Count();n;--n)d.measures.push_back(f.Get());
            d.group=f.Get();d.probability=f.Read<double>();
            if(s.method=="cluster.lloyd"){
                d.clusters={f.Read<unsigned>(),f.Read<unsigned>(),f.Read<unsigned>(),f.Read<double>(),f.Flag()};
                CheckClusters(s,d);
            }
            if(s.method=="cluster.tree"){
                d.linkage=f.Read<unsigned>();d.clusters.k=f.Read<unsigned>();d.clusters.standardize=f.Flag();
                if(f.Flag())d.cutHeight=f.Read<double>();
                CheckTree(d);
            }
            if(IsPca(s.method))d.components=f.Read<unsigned>();
            if(ExtendedModel(s.method)){
                auto& t=d.terms;
                if(s.method=="model.cox"){t.event=f.Get();t.breslow=f.Flag();}
                t.factor=f.Get();t.reference=f.Get();t.offset=f.Get();
                t.sumCoding=f.Flag();t.interaction=f.Flag();t.quadratic=f.Flag();t.exposure=f.Flag();
                ValidateModel(d,s.method);
            }
            if(s.algorithmVersion==2){
                d.listwise=f.Flag();d.tail=f.Read<unsigned>();
                Require(d.tail<=2&&(!d.listwise||s.missing==Missing::Exclude),"Invalid correlation policy");
            }
            if(s.method.starts_with("epi."))CheckEpi(d,s.method);
            if(s.method=="survival.km")CheckSurvival(d);
            if(AssociationMethod(s.method))CheckAssociation(d);
            if(s.method=="model.ols")CheckLinear(d);
            else if(FactorialQR(s.method)||s.method=="partial.multi")ValidateDesign(d,s.method=="partial.multi");
            else if(GroupMethod(s.method))CheckGroup(d,s.method=="partial.r1"||s.method=="anova.two",s.method=="rank.friedman");
            s.parameters=std::move(d);
        }else if(s.method!="life"){
            InferenceParameters p{f.Get(),f.Read<double>(),f.Read<double>(),f.Read<double>(),f.Read<unsigned>()};
            Require(!p.column.empty()&&p.tail<=2&&p.level>0&&p.level<1&&std::isfinite(p.nullValue)&&
                std::isfinite(p.knownSigma)&&(s.method!="mean.z.v1"||p.knownSigma>0)&&
                (s.method!="variance.chi2.v1"||p.nullValue>0)&&
                (s.method!="proportion.score.v1"||(p.nullValue>0&&p.nullValue<1)),"Invalid saved inference");
            s.parameters=p;
        }else{
            Life l;auto basis=f.Read<unsigned>();Require(basis<=2,"Invalid input mode");
            l.basis=Basis(basis);l.age=f.Get();l.width=f.Get();l.end=f.Get();l.value=f.Get();l.ax=f.Get();
            l.radix=f.Read<double>();l.uniform=f.Flag();l.closed=f.Flag();s.parameters=std::move(l);
        }
        for(auto n=f.Count();n;--n)r.warnings.push_back(f.Get());
        for(auto n=f.Count();n;--n){
            auto key=f.Get();auto type=f.Read<unsigned>();
            Require((type<=2||type==4) && !r.outputs.contains(key),"Invalid output");
            if(type==4){
                Matrix m{f.Read<size_t>(),f.Read<size_t>(),{}};
                Require(m.columns&&m.rows&&m.rows<=16000000/m.columns,"Invalid packed dimensions");
                size_t left=m.rows*m.columns;
                const auto blocks=f.Count();
                Require(blocks==(left+32767)/32768,"Invalid packed matrix block count");
                for(size_t i=0;i<blocks;++i){
                    const auto& bytes=f.Get();
                    auto len=(std::min)(left,size_t(32768));
                    Require(bytes.size()==8*len,"Truncated matrix");
                    if constexpr(std::endian::native==std::endian::little){
                        // Bounded growth from validated blocks, never from a claimed dimension alone.
                        const auto start=m.values.size();
                        m.values.resize(start+len);
                        std::memcpy(m.values.data()+start,bytes.data(),bytes.size());
                        for(size_t j=start;j<m.values.size();++j)
                            Require(std::isfinite(m.values[j]),"Invalid packed number");
                    }else for(size_t j=0;j<len;++j){
                        uint64_t bits=0;
                        for(unsigned k=0;k<8;++k)bits|=uint64_t(static_cast<unsigned char>(bytes[8*j+k]))<<(8*k);
                        double x=std::bit_cast<double>(bits);
                        Require(std::isfinite(x),"Invalid packed number");
                        m.values.push_back(x);
                    }
                    left-=len;
                }
                r.outputs[key]=std::move(m);continue;
            }
            if(!type){r.outputs[key]=f.Read<double>();continue;}
            Matrix m{};
            if(type==2){m.rows=f.Read<size_t>();m.columns=f.Read<size_t>();}
            for(auto count=f.Count();count;--count)m.values.push_back(f.Read<double>());
            if(type==1)r.outputs[key]=std::move(m.values);
            else{
                Require(m.columns && m.rows==m.values.size()/m.columns && m.values.size()%m.columns==0,"Invalid dimensions");
                r.outputs[key]=std::move(m);
            }
        }
        Require(f.at==record.analysis.Fields().size(),"Unexpected analysis fields");r.table=record.dataset;
        if(s.method=="describe"&&s.algorithmVersion==3){
            auto& d=std::get<Descriptive>(s.parameters);
            Require(d.measures.empty()&&!d.group.empty()&&r.table.columns.size()==7&&r.table.rows.size()==1&&r.outputs.empty(),"Invalid identity audit");
            const auto& c=r.table.rows[0].cells;
            for(auto& cell:c)Require(cell.HasFiniteValue()&&cell.value>=0&&cell.value==std::floor(cell.value),"Invalid ID count");
            Require(c[0].value==c[1].value+c[2].value&&c[3].value==c[4].value+c[5].value&&
                c[1].value==c[3].value+c[6].value&&c[6].value>=c[5].value,"Inconsistent ID counts");
        }
        if(s.method=="describe" && !std::get<Descriptive>(s.parameters).measures.empty()){
            const size_t off=std::get<Descriptive>(s.parameters).group.empty()?1:2;
            Require(r.table.columns.size()==off+19,"Invalid descriptive table");
            for(auto& row:r.table.rows){
                auto key=std::to_string(row.stableId);
                auto found=r.outputs.find("ordered."+key);
                if(found==r.outputs.end())continue; // Legacy table or deliberately bounded snapshot.
                auto& a=std::get<Matrix>(found->second);
                Require(a.columns==3 && a.rows>0 && a.rows==row.cells[off+1].value,"Invalid descriptive sample size");
                for(size_t j=0;j<a.rows;++j){
                    Require(!j||a.values[3*j]>=a.values[3*j-3],"Unsorted descriptive sample");
                    for(auto k:{1,2}){
                        double id=a.values[3*j+k];
                        Require(id>=0 && id<=4294967295. && std::floor(id)==id,"Invalid descriptive source ID");
                    }
                }
                if(a.rows>1){
                    auto& qq=std::get<Matrix>(r.outputs.at("normal."+key));
                    Require(qq.columns==2 && qq.rows==(std::min)(a.rows,size_t(256)),"Invalid Q-Q sample");
                }
            }
        }
        if(s.method.starts_with("cluster.")){
            auto n=std::get<Matrix>(r.outputs.at("row.hi.lo.cluster")).rows;
            if(r.outputs.contains("cluster.pc")){
                auto& pc=std::get<Matrix>(r.outputs.at("cluster.pc"));
                Require(n<=512&&pc.rows==n&&pc.columns==3,"Invalid cluster projection");
                for(size_t i=0;i<n;++i)Require(pc.values[3*i+2]==i,"Invalid projection index");
            }
            if(r.outputs.contains("silhouette.rows")){
                auto& a=std::get<std::vector<double>>(r.outputs.at("silhouette.rows"));
                Require(a.size()==n&&n<=1500,"Invalid silhouette");
                for(auto x:a)Require(x>=-1&&x<=1,"Invalid silhouette value");
            }
            if(r.outputs.contains("elbow.wcss")){
                auto& v=std::get<std::vector<double>>(r.outputs.at("elbow.wcss"));
                Require(v.size()>=2&&v.size()<=8,"Invalid k range");
                for(auto x:v)Require(x>=0&&std::isfinite(x),"Invalid WCSS");
            }
        }
        if(s.method=="cluster.tree")ValidateTree(r);
        if(IsPca(s.method))ValidatePcaResult(r);
        if(s.method=="cluster.lloyd"){
            const auto& d=std::get<Descriptive>(s.parameters);
            size_t k=d.clusters.k,p=d.measures.size();
            auto& labels=std::get<Matrix>(r.outputs.at("row.hi.lo.cluster"));
            auto& centers=std::get<Matrix>(r.outputs.at("centroids"));
            auto& log=std::get<Matrix>(r.outputs.at("run.iteration.wcss.repairs"));
            Require(labels.columns==3&&labels.rows>=k&&labels.rows<=500000&&
                centers.rows==k&&centers.columns==p&&r.table.rows.size()==k&&
                r.table.columns.size()==p+2&&log.columns==4&&log.rows&&log.rows<=d.clusters.starts*d.clusters.limit,
                "Invalid cluster dimensions");
            auto& marks=std::get<Matrix>(r.outputs.at("cluster.marks"));
            Require(marks.rows>0&&marks.rows<=2000&&marks.columns==3,"Invalid cluster plot");
            for(size_t i=0;i<marks.rows;++i){
                auto index=marks.values[3*i+2];
                Require(index>=0&&index<labels.rows&&index==std::floor(index),"Invalid sample mapping");
            }
            std::vector<size_t> sizes(k);
            for(size_t i=0;i<labels.rows;++i){
                for(size_t j=0;j<2;++j){
                    auto word=labels.values[3*i+j];
                    Require(word>=0&&word<=4294967295.&&word==std::floor(word),"Invalid cluster row ID");
                }
                double group=labels.values[3*i+2];
                Require(group>=1&&group<=k&&group==std::floor(group),"Invalid cluster assignment");
                ++sizes[size_t(group)-1];
            }
            for(size_t i=0;i<k;++i)Require(sizes[i]>0&&r.table.rows[i].cells[1].IntegerValue()==sizes[i],"Invalid cluster sizes");
            for(auto key:{"TSS","WCSS","BSS","best.start","converged.starts"})
                Require(std::isfinite(std::get<double>(r.outputs.at(key))),"Invalid cluster metric");
        }
        if(s.method.starts_with("epi.")){
            Require(r.table.columns.size()==4&&!r.table.rows.empty(),"Invalid epidemiology result");
            for(const auto& row:r.table.rows){
                const auto& cells=row.cells;
                Require(cells.size()==4&&cells[1].HasFiniteValue()&&
                    std::get<double>(r.outputs.at(cells[0].textValue))==cells[1].value,"Inconsistent epidemiology measure");
            }
            Require(std::get<double>(r.outputs.at("n"))>0&&std::get<double>(r.outputs.at("excluded"))>=0,"Invalid study size");
        }
        if(s.method.starts_with("epi.")&&r.outputs.contains("2x2")){
            const auto& cells=std::get<Matrix>(r.outputs.at("2x2"));
            Require(cells.columns==2&&cells.rows==2&&std::accumulate(cells.values.begin(),cells.values.end(),0.)==
                std::get<double>(r.outputs.at("n")),"Invalid 2x2 totals");
            for(double v:cells.values)Require(v>=0&&v<=9e15&&std::floor(v)==v,"Invalid counts");
        }
        if(s.method=="epi.diagnostic"||s.method=="epi.low"){
            const auto& roc=std::get<Matrix>(r.outputs.at("roc"));
            if(r.outputs.contains("thresholds")){
                const auto& cuts=std::get<Matrix>(r.outputs.at("thresholds"));
                Require(cuts.columns==4&&cuts.rows+1==roc.rows&&roc.columns==2,"Invalid threshold shape");
                for(size_t i=0;i<cuts.rows;++i){
                    auto j=i*4;
                    Require(cuts.values[j+1]==roc.values[i*2+3]&&cuts.values[j+2]==1-roc.values[i*2+2]&&
                        cuts.values[j+3]==cuts.values[j+1]-roc.values[i*2+2],"Threshold and ROC mismatch");
                    if(i)Require(s.method=="epi.low"?cuts.values[j]>cuts.values[j-4]:cuts.values[j]<cuts.values[j-4],"Unordered thresholds");
                }
            }
            Require(roc.columns==2&&roc.rows>=2&&roc.values[0]==0&&roc.values[1]==0&&
                roc.values.back()==1&&roc.values[roc.values.size()-2]==1,"Invalid ROC endpoints");
            for(size_t i=2;i<roc.values.size();++i)
                Require(roc.values[i]>=roc.values[i-2]&&roc.values[i]<=1,"Invalid ROC coordinates");
        }
        if(s.method=="survival.km"){
            Require(r.table.columns.size()==9&&!r.table.rows.empty(),"Invalid survival shape");
            double last=0;
            std::map<std::string,double> curves;
            for(const auto& row:r.table.rows){
                const auto& c=row.cells;
                Require(c.size()==9&&!c[0].textValue.empty(),"Invalid survival row");
                for(size_t j=1;j<=5;++j)Require(c[j].status==DatasetCellStatus::Finite&&
                    std::isfinite(c[j].value)&&c[j].value>=0,"Invalid survival value");
                auto& prior=curves.try_emplace(c[0].textValue,1.).first->second;
                Require(curves.size()<=2&&c[1].value>=last&&c[5].value<=prior&&
                    c[2].value>=c[3].value+c[4].value&&c[2].value>0&&c[2].value<=9007199254740992.,"Invalid survival curve");
                last=c[1].value;prior=c[5].value;
            }
        }
        if(s.method=="model.cox"){
            Require(std::get<double>(r.outputs.at("converged"))==1&&r.table.columns.size()==10&&
                r.table.rows.size()==std::get<double>(r.outputs.at("rank")),"Invalid Cox result");
            if(r.outputs.contains("baseline")){
                const auto& b=std::get<Matrix>(r.outputs.at("baseline"));
                const auto& sch=std::get<Matrix>(r.outputs.at("schoenfeld"));
                const auto& res=std::get<Matrix>(r.outputs.at("martingale.deviance"));
                Require(b.columns==3&&b.rows&&sch.columns==3+2*r.table.rows.size()&&
                    sch.rows==std::get<double>(r.outputs.at("events"))&&res.columns==4&&
                    res.rows==std::get<double>(r.outputs.at("n"))&&
                    std::get<std::vector<double>>(r.outputs.at("baseline.center")).size()==r.table.rows.size(),
                    "Invalid Cox diagnostics");
                for(size_t i=0;i<b.rows;++i)Require(b.values[3*i]>=0&&b.values[3*i+1]>0&&
                    (!i||(b.values[3*i]>b.values[3*i-3]&&b.values[3*i+1]>=b.values[3*i-2]))&&
                    b.values[3*i]<=std::get<double>(r.outputs.at("followup.max")),"Invalid baseline");
            }
        }else if(ExtendedModel(s.method)){
            auto& rows=std::get<Matrix>(r.outputs.at("row.hi.lo.fit.residual"));
            Require(rows.columns==4&&rows.rows==std::get<double>(r.outputs.at("n"))&&
                r.table.rows.size()==std::get<double>(r.outputs.at("rank")),"Model shape mismatch");
            if(s.method=="model.linear"){
                auto& anova=std::get<Matrix>(r.outputs.at("anova.dfSS"));
                Require(anova.rows==3&&anova.columns==2&&r.table.columns.size()==7,"Invalid linear result");
            }else Require(std::get<double>(r.outputs.at("converged"))==1&&r.table.columns.size()==10,"Invalid GLM result");
        }
        if(s.method=="model.ols"){
            auto& fit=std::get<Matrix>(r.outputs.at("row.hi.lo.fit.residual"));
            auto& anova=std::get<Matrix>(r.outputs.at("anova.dfSS"));
            Require(fit.columns==4&&fit.rows==std::get<double>(r.outputs.at("n"))&&
                    anova.rows==3&&anova.columns==2&&r.table.columns.size()==7&&
                    r.table.rows.size()==std::get<Descriptive>(s.parameters).measures.size()+1,"Invalid model dimensions");
            for(size_t i=0;i<fit.values.size();++i)if(i%4<2)
                Require(fit.values[i]>=0&&fit.values[i]<=4294967295.&&std::floor(fit.values[i])==fit.values[i],"Invalid row ID");
        }
        if(s.algorithmVersion==2){
            const auto k=std::get<Descriptive>(s.parameters).measures.size();
            Require(r.table.rows.size()==k*(k-1)/2 && r.table.columns.size()==(s.method=="pearson.v1"?12:10),
                    "Invalid pair table");
            for(auto key:{"correlation","correlation.valid","pair.n","pair.p","pair.tested"}){
                auto& matrix=std::get<Matrix>(r.outputs.at(key));
                Require(matrix.rows==k&&matrix.columns==k,"Pair dimensions mismatch");
                for(size_t i=0;i<k*k;++i){
                    double v=matrix.values[i];
                    Require(v==matrix.values[(i%k)*k+i/k] && std::isfinite(v),"Invalid matrix symmetry");
                    if(std::string_view(key)=="pair.n")Require(v>=0&&v<=9007199254740992.&&std::floor(v)==v,"Bad n");
                    else if(std::string_view(key)=="correlation")Require(std::abs(v)<=1,"Bad correlation");
                    else if(std::string_view(key)=="pair.p")Require(v>=0&&v<=1,"Invalid probability");
                    else Require(v==0 || v==1,"Invalid pair mask");
                }
            }
        }
    }catch(const std::exception& e){r.error=e.what();}
    return r;
}
}

namespace Statistics {
std::optional<double> CoxSurvival(const Result& r,double time,const std::vector<double>& design){
    if(!r.Ok()||r.provenance.method!="model.cox"||!std::isfinite(time)||time<0||design.size()!=r.table.rows.size())return {};
    try{
        if(time>std::get<double>(r.outputs.at("followup.max")))return {};
        const auto& base=std::get<Matrix>(r.outputs.at("baseline"));
        const auto& origin=std::get<std::vector<double>>(r.outputs.at("baseline.center"));
        if(base.columns!=3||origin.size()!=design.size())return {};
        double eta=0;
        for(size_t i=0;i<design.size();++i)
            eta=std::fma(design[i]-origin[i],r.table.rows[i].cells.at(1).value,eta);
        if(!std::isfinite(eta)||std::abs(eta)>40)return {};
        size_t lo=0,hi=base.rows;
        while(lo<hi){
            size_t mid=lo+(hi-lo)/2;
            if(base.values.at(3*mid)<=time)lo=mid+1;else hi=mid;
        }
        return lo?std::exp(-std::exp(eta)*base.values.at(3*(lo-1)+1)):1.;
    }catch(const std::exception&){return {};}
}
std::map<std::string,size_t> AtRisk(const Result& r,double t){
    if(!r.Ok()||r.provenance.method!="survival.km"||!std::isfinite(t)||t<0)return {};
    std::map<std::string,size_t> risk;
    for(const auto& row:r.table.rows){
        const auto& c=row.cells;
        if(c.size()!=9)return {};
        auto& count=risk.try_emplace(c[0].textValue,size_t(c[2].value)).first->second;
        if(c[1].value<t)count=size_t(c[2].value-c[3].value-c[4].value);
    }
    return risk;
}
std::optional<Prediction> PredictCase(const Result& r,const std::vector<double>& numeric,const std::string& level){
    const auto* roles=std::get_if<Descriptive>(&r.provenance.parameters);
    if(!r.Ok()||r.provenance.method!="model.linear"||!roles||numeric.size()!=roles->measures.size())return {};
    const auto& t=roles->terms;
    if(t.factor.empty()!=level.empty()||((t.interaction||t.quadratic)&&numeric.empty()))return {};
    auto values=numeric;
    if(!t.factor.empty()){
        const size_t base=1+numeric.size()+size_t(t.quadratic);
        if(r.table.rows.size()<=base)return {};
        size_t levels=(r.table.rows.size()-base)/(1+size_t(t.interaction));
        bool known=level==t.reference;
        for(size_t i=0;i<levels;++i){
            const auto& row=r.table.rows[1+numeric.size()+i];
            if(row.cells.empty())return {};
            const bool match=row.cells[0].textValue==t.factor+"["+level+"]";
            known|=match;
            values.push_back(match?1.:t.sumCoding&&level==t.reference?-1.:0.);
        }
        if(!known)return {};
        if(t.interaction)for(size_t i=0;i<levels;++i)values.push_back(numeric[0]*values[numeric.size()+i]);
    }else if(t.interaction){
        if(numeric.size()<2)return {};
        values.push_back(numeric[0]*numeric[1]);
    }
    if(t.quadratic)values.push_back(numeric[0]*numeric[0]);
    return Predict(r,values);
}
std::optional<Prediction> Predict(const Result& r,const std::vector<double>& ordered){
    if(!r.Ok()||(r.provenance.method!="model.ols"&&r.provenance.method!="model.linear")||ordered.empty()||!r.outputs.contains("prediction.map"))return {};
    try{
        const auto& map=std::get<Matrix>(r.outputs.at("prediction.map"));
        auto& beta=std::get<std::vector<double>>(r.outputs.at("prediction.beta"));
        auto& center=std::get<std::vector<double>>(r.outputs.at("prediction.center"));
        size_t p=ordered.size()+1;
        if(p!=map.columns||p!=map.rows||p!=center.size()||p!=beta.size()||map.values.size()!=p*p||
           !r.table.rows.at(0).cells.at(3).HasFiniteValue())return {};
        std::vector<double> q(p);
        double fit=0;
        for(size_t i=0;i<p;++i){
            double x=i?ordered[i-1]-center[i]:1;
            fit=std::fma(x,beta[i],fit);
            for(size_t j=0;j<p;++j)q[j]=std::fma(x,map.values[i*p+j],q[j]);
        }
        double h=std::inner_product(q.begin(),q.end(),q.begin(),0.);
        DistributionParameters law{DistributionKind::StudentT};
        law.degreesOfFreedom=std::get<double>(r.outputs.at("n"))-p;
        auto t=Quantile(law,.975);
        if(!t.valid)return {};
        double half=t.value*std::get<double>(r.outputs.at("residualSE"));
        double m=half*std::sqrt(h),i=half*std::sqrt(1+h);
        if(!std::isfinite(std::abs(fit)+i))return {};
        return Prediction{fit,fit-m,fit+m,fit-i,fit+i};
    }catch(const std::exception&){return {};}
}
}
