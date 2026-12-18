#pragma once
#include <cmath>
#include <algorithm>
#include <string>
#include <optional>
namespace Rendering {
struct VisibleRange {
    double left,right,bottom,top;
    bool contains(double x,double y)const{return x>=left&&x<=right&&y>=bottom&&y<=top;}
    bool clip(double& x,double& y,double& u,double& v)const{
        auto trim=[](double& a,double& b,double& c,double& d,double lo,double hi){
            if((a<lo&&c<lo)||(a>hi&&c>hi))return false;
            if(a<lo||a>hi){
                double t=std::clamp(a,lo,hi);
                b=std::lerp(b,d,(t-a)/(c-a));a=t;
            }
            if(c<lo||c>hi){
                double t=std::clamp(c,lo,hi);
                d=std::lerp(d,b,(t-c)/(a-c));c=t;
            }
            return true;
        };
        if(!std::isfinite(u-x)||!std::isfinite(v-y))return false;
        return trim(x,y,u,v,left,right)&&trim(y,x,v,u,bottom,top);
    }
    bool operator==(const VisibleRange&)const=default;
};
struct RangeCounts {
    size_t total{},outside{},lowX{},highX{},lowY{},highY{};
    void account(const VisibleRange& r,double x,double y){
        if(!std::isfinite(x)||!std::isfinite(y))return;
        ++total;outside+=!r.contains(x,y);
        lowX+=x<r.left;highX+=x>r.right;lowY+=y<r.bottom;highY+=y>r.top;
    }
    std::wstring caption(bool zh)const{
        auto n=std::to_wstring(outside)+L"/"+std::to_wstring(total);
        auto pct=total?std::llround(10000.0*outside/total):0;
        return (zh?L"局部 · 範圍外 ":L"Local · outside ")+n+L" ("+std::to_wstring(pct/100)+L"."+
            (pct%100<10?L"0":L"")+std::to_wstring(pct%100)+L"%)  ←"+std::to_wstring(lowX)+
            L" →"+std::to_wstring(highX)+L" ↓"+std::to_wstring(lowY)+L" ↑"+std::to_wstring(highY);
    }
};
}
