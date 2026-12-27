// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Standalone/ScientificScene.h"
#include <memory>
struct HWND__;
namespace Scientific3D {
using Matrix=std::array<float,16>;
struct Timings {
    double device{},chain{},compile{},buffers{},resize{},submit{},present{},gpu=-1;
    double resizeChain{},target{},depth{},projection{};
};
Matrix Transform(const Camera&,float aspect);
// One deterministic jittered index per non-overlapping stratum. Draw and
// picking use the same mapping, including after device fallback.
inline size_t DisplayCount(const Scene& s,bool warp){
    return warp&&!s.rowIds.empty()?(std::min)(s.vertices.size(),size_t(10000)):s.vertices.size();
}
inline size_t DisplayIndex(size_t i,size_t shown,size_t total){
    if(shown==total)return i;
    auto lo=i*total/shown,hi=(i+1)*total/shown;
    uint32_t x=uint32_t(i)+0x9e3779b9u;
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;
    return lo+x%(hi-lo);
}
inline size_t DisplayRow(const Scene& s,size_t i,size_t shown){
    return shown<s.vertices.size()&&shown==s.softwareRows.size()?s.softwareRows[i]:DisplayIndex(i,shown,s.vertices.size());
}
inline size_t DisplaySlot(const Scene& s,size_t i,size_t shown){
    if(i>=s.vertices.size())return shown;
    size_t slot=((i+1)*shown-1)/s.vertices.size();
    if(shown==s.softwareRows.size()&&shown<s.vertices.size())
        slot=std::lower_bound(s.softwareRows.begin(),s.softwareRows.end(),i)-s.softwareRows.begin();
    return slot<shown&&DisplayRow(s,slot,shown)==i?slot:shown;
}
// Keep one representative per palette entry, then fill the budget with
// deterministic strata. Drawing and picking use exactly the same sorted IDs.
inline void ProtectGroups(Scene& s,std::stop_token token={}){
    auto n=DisplayCount(s,true);
    s.softwareRows.clear();
    if(!s.grouped||n==s.vertices.size())return;
    std::array<float,9> seen{};
    size_t used=0;
    auto& rows=s.softwareRows;
    rows.reserve(n);
    for(size_t i=0;i<s.vertices.size();++i){
        if(!(i%512)&&token.stop_requested())throw std::runtime_error("cancelled");
        auto key=s.vertices[i].kind;
        if(std::find(seen.begin(),seen.begin()+used,key)==seen.begin()+used){
            if(used==seen.size())throw std::length_error("palette");
            seen[used++]=key;rows.push_back(i);
        }
    }
    for(size_t i=0;rows.size()<n&&i<n;++i){
        auto j=DisplayIndex(i,n,s.vertices.size());
        if(!std::binary_search(rows.begin(),rows.begin()+used,j))rows.push_back(j);
    }
    std::sort(rows.begin(),rows.end());
}
inline size_t Pick(const Scene& s,const Camera& c,int w,int h,float px,float py,bool warp,bool samples=false){
    if(samples?!s.showSamples:!s.showModel)return SIZE_MAX;
    if(w<=0||h<=0||(!s.geometry&&s.rowIds.size()!=s.vertices.size())||px<0||px>=w||py<0||py>=h)return SIZE_MAX;
    auto m=Transform(c,float(w)/h);
    size_t result=SIZE_MAX,n=samples?s.sampleLayer.size():DisplayCount(s,warp);
    float best=49,depth=2;
    for(size_t j=0;j<n;++j){
        auto i=samples?j:DisplayRow(s,j,n);
        auto v=samples?s.sampleLayer[i]:s.vertices[i];
        auto dot=[&](int k){return v.x*m[k]+v.y*m[k+4]+v.z*m[k+8]+m[k+12];};
        float d=dot(3);
        if(d<=0)continue;
        float x=dot(0)/d,y=dot(1)/d,z=dot(2)/d;
        if(std::abs(x)>1||std::abs(y)>1||z<0||z>1)continue;
        float dx=(1+x)*w*.5f-px,dy=(1-y)*h*.5f-py,r=dx*dx+dy*dy;
        // Points coincident to subpixel precision can differ by rotation roundoff.
        if(r<49&&(r<best-1e-4f||(std::abs(r-best)<=1e-4f&&z<depth))){
            result=i;best=(std::min)(r,best);depth=z;
        }
    }
    return result;
}
struct Renderer {
    virtual ~Renderer()=default;
    virtual void Draw(const Scene&,uint64_t generation,const Camera&,unsigned width,unsigned height,bool dark)=0;
    virtual std::wstring Device() const=0;
    virtual Timings Profile() const=0;
    virtual bool ReadPixels(std::vector<std::uint32_t>&){return false;}
    virtual bool Software()const{return false;}
};
std::unique_ptr<Renderer> CreateRenderer(HWND__* target,bool warp=false,bool measure=false,bool reuse=false);
void ReleaseDevice() noexcept;

// A failed frame invalidates the entire device graph. Latch a double failure
// until an explicit retry instead of creating devices on every WM_PAINT.
struct RenderSession {
    std::unique_ptr<Renderer> active;
    bool blocked=false;
    long failure{};
    unsigned failures{};
    template<class Paint> bool Run(Paint paint){
        if(blocked)return false;
        for(int retry=0;retry<2;retry++){
            try{paint(retry!=0);return true;}
            catch(long hr){failure=hr;}
            catch(...){failure=-1;}
            ++failures;
            active.reset();
        }
        blocked=true;
        return false;
    }
};
}
