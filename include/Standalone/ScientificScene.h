// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "TypedDataset.h"
#include "Application/ScientificSettings.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <numbers>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <stop_token>
#include <chrono>

namespace Scientific3D {
using Point = std::array<double,3>;
struct Vertex { float x,y,z,kind; };
struct SpatialFit;
struct Scene {
    std::shared_ptr<const SpatialFit> analysis;
    std::vector<Vertex> overlay;
    Point low{}, high{};
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;
    std::vector<std::uint64_t> rowIds;
    std::vector<Point> values; // exact pre-transform coordinates, moved from scratch
    std::vector<unsigned char> series;
    std::vector<size_t> softwareRows;
    size_t picked=SIZE_MAX;
    std::array<std::wstring,2> seriesNames;
    size_t excluded{},outside{},domain{};
    std::array<std::string,3> names;
    Settings applied;
    std::array<size_t,9> groups{};
    bool grouped=false,curve=false;
    float pointSize{};
    bool geometry{};
    bool staticTrail{}; // renderer lifetime is bound to one motion session
    unsigned lighting{};
    uint64_t overlayVersion{};
    size_t foregroundLines{}; // trailing vertices for interactive region guides only
    // Session-owned display coordinates only. IDs remain in the captured dataset.
    std::vector<Vertex> sampleLayer;
    size_t pickedSample=SIZE_MAX;
    bool showSamples=true,showModel=true;
    uint64_t sampleGeneration{},connectivityGeneration{};
};
inline constexpr size_t limit=1'000'000;
// Tickets belong to a single modal project session. Only its UI thread commits.
struct Ticket {
    std::string source;
    uint64_t revision{},serial{};
    std::stop_token token;
    bool accepts(const std::string& id,uint64_t rev,uint64_t current)const noexcept{
        return !token.stop_requested() && serial==current && revision==rev && source==id;
    }
};

inline Scene Surface(unsigned n=65) {
    if(n<2 || n>512) throw std::invalid_argument("resolution");
    Scene s;
    constexpr double pi=std::numbers::pi;
    s.low={-pi,-pi,-1}; s.high={pi,pi,1};
    for(unsigned j=0;j<n;j++) for(unsigned i=0;i<n;i++){
        double u=2.*i/(n-1)-1, v=2.*j/(n-1)-1;
        double z=std::sin(pi*u)*std::cos(pi*v);
        s.vertices.push_back({float(u),float(v),float(z),0});
        unsigned a=j*n+i;
        if(i+1<n && j+1<n)
            s.indices.insert(s.indices.end(),{a,a+1,a+n,a+1,a+n+1,a+n});
    }
    return s;
}

// Avoid overflow even for opposite signed DBL_MAX; use differences for close endpoints.
inline float Normalize(double x,double a,double b) {
    if(a==b) return 0;
    if(a<0 && b>0 && b>std::numeric_limits<double>::max()+a)
        return Normalize(x*.5,a*.5,b*.5);
    return float(2*((x-a)/(b-a))-1);
}
inline double LogSpan(double x,double base){
    if(!(x>=base && base>0 && std::isfinite(x)))throw std::domain_error("log");
    return x-base<=base ? std::log1p((x-base)/base) : std::log(x)-std::log(base);
}
inline float Position(double x,double low,double high,bool log){
    if(!(low<=x && x<=high && std::isfinite(low)&&std::isfinite(high))||(log&&low<=0))
        throw std::domain_error("axis");
    if(low==high)return 0;
    return log?float(2*LogSpan(x,low)/LogSpan(high,low)-1):Normalize(x,low,high);
}
inline double MidTick(double low,double high,bool log){
    return log?std::exp(std::midpoint(std::log(low),std::log(high))):std::midpoint(low,high);
}
// Both stored scores and raw observations use identical filtering and scaling.
// The row reader supplies a stable identity and three full-precision values.
template<class Read>
inline Scene ProjectRows(Scene s,size_t count,Read read,std::stop_token stop,
                         std::atomic<unsigned>* progress,std::chrono::steady_clock::time_point* mapped=nullptr){
    const auto& settings=s.applied;
    if(!settings.valid())throw std::domain_error("axis");
    if(count>limit)throw std::length_error("point budget");
    s.rowIds.reserve(count);
    std::vector<Point> points;
    points.reserve(count);
    for(size_t i=0;i<count;++i){
        if(!(i%512)){
            if(stop.stop_requested()) throw std::runtime_error("cancel");
            if(progress) *progress=unsigned(i*80/count);
        }
        Point p{};uint64_t id{};
        bool valid=read(i,p,id);
        if(!valid){++s.excluded;continue;}
        bool domain=false,outside=false;
        for(int k=0;k<3;k++){
            const auto& a=settings.axes[k];
            domain|=a.log&&p[k]<=0;
            outside|=a.custom&&(p[k]<a.lo||p[k]>a.hi);
        }
        if(domain){++s.domain;continue;}
        if(outside){++s.outside;continue;}
        if(points.empty()) s.low=s.high=p;
        for(int k=0;k<3;k++){
            s.low[k]=std::min(s.low[k],p[k]);s.high[k]=std::max(s.high[k],p[k]);
        }
        points.push_back(p);s.rowIds.push_back(id);
        if constexpr(requires{read.series(i);})s.series.push_back(read.series(i));
    }
    if(points.empty()){
        if(s.domain||s.outside)throw std::domain_error("no points in range");
        throw std::invalid_argument("empty");
    }
    double span=0;
    for(int k=0;k<3;k++){
        const auto& a=settings.axes[k];
        if(a.custom){s.low[k]=a.lo;s.high[k]=a.hi;}
        if(settings.equal)span=std::max(span,s.high[k]-s.low[k]);
    }
    // Equal units use padded view bounds. Filtering uses the original limits.
    if(settings.equal&&span>0)for(int k=0;k<3;k++){
        if(s.high[k]-s.low[k]==span&&std::isfinite(span))continue;
        auto mid=std::midpoint(s.low[k],s.high[k]);
        double a=mid-span/2,b=mid+span/2;
        if(!std::isfinite(span)||!std::isfinite(a)||!std::isfinite(b)||a>s.low[k]||b<s.high[k]||
            !(a<b)||std::abs((b-a)/span-1)>1e-10)throw std::overflow_error("equal scale");
        s.low[k]=a;s.high[k]=b;
    }
    if(mapped)*mapped=std::chrono::steady_clock::now();
    s.vertices.reserve(points.size());
    for(auto& p:points){
        if(!(s.vertices.size()%512) && stop.stop_requested()) throw std::runtime_error("cancel");
        auto f=[&](int k){return Position(p[k],s.low[k],s.high[k],settings.axes[k].log);};
        s.vertices.push_back({f(0),f(1),f(2),1});
    }
    s.values=std::move(points);
    if(progress) *progress=100;
    return s;
}
inline Scene Scatter(const DataModel::TypedDataset& d,const std::array<std::string,3>& ids,
                     std::stop_token stop={},std::atomic<unsigned>* progress=nullptr,
                     const Settings& settings={},std::chrono::steady_clock::time_point* mapped=nullptr,
                     const DataModel::TypedDataset* other=nullptr,unsigned visible=3){
    using namespace DataModel;
    if(!settings.valid())throw std::domain_error("axis");
    Scene s;s.applied=settings;
    if(d.rows.size()>limit) throw std::length_error("point budget");
    size_t col[3]{},alt[3]{};
    bool integer[3]{};
    for(int k=0;k<3;k++){
        auto it=std::find_if(d.columns.begin(),d.columns.end(),[&](auto& c){return c.id==ids[k];});
        if(it==d.columns.end() || (it->valueType!=DatasetValueType::Numeric && it->valueType!=DatasetValueType::Int64))
            throw std::invalid_argument("numeric column");
        col[k]=it-d.columns.begin();
        if(other){
            auto j=std::find_if(other->columns.begin(),other->columns.end(),[&](auto& c){return c.id==ids[k];});
            if(j==other->columns.end()||j->unit!=it->unit||j->displayName!=it->displayName||j->valueType!=it->valueType)
                throw std::invalid_argument("incompatible axes");
            alt[k]=j-other->columns.begin();
        }
        integer[k]=it->valueType==DatasetValueType::Int64;
        s.names[k]=it->displayName.empty()?it->id:it->displayName;
        if(it->unit)s.names[k]+=" ["+*it->unit+"]";
    }
    const size_t first=!other||(visible&1)?d.rows.size():0;
    const size_t second=other&&(visible&2)?other->rows.size():0;
    if(second>limit-first)throw std::length_error("point budget");
    auto get=[&](size_t i,Point& p,uint64_t& id){
        const auto& row=i<first?d.rows[i]:other->rows[i-first];
        id=row.stableId;
        bool valid=true;
        for(int k=0;k<3;k++){
            auto& v=row.cells.at(i<first?col[k]:alt[k]);
            if(integer[k]){
                auto x=v.IntegerValue();
                if(!x){ valid=false;break; }
                if(*x<-(1LL<<53)||*x>(1LL<<53)) throw std::range_error("Int64");
                p[k]=double(*x);
            }else if(v.HasFiniteValue() && std::isfinite(v.value)) p[k]=v.value;
            else {valid=false;break;}
        }
        return valid;
    };
    if(!other)return ProjectRows(std::move(s),first,get,stop,progress,mapped);
    struct PairReader {
        decltype(get)& fetch;
        size_t split;
        unsigned char series(size_t i)const{return i>=split;}
        bool operator()(size_t i,Point& p,uint64_t& id)const{return fetch(i,p,id);}
    };
    auto chart=ProjectRows(std::move(s),first+second,PairReader{get,first},stop,progress,mapped);
    chart.grouped=true;
    for(size_t i=0;i<chart.series.size();i++){
        auto group=chart.series[i]+1;
        chart.vertices[i].kind=group==1?float(0x3377dd):float(0xe87024);
        ++chart.groups[group];
    }
    return chart;
}
}
