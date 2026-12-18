#pragma once
#include "ProbabilityModel.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace Research {
enum class Origin { Original, Interpolated, Overlap, Function, Approximate, Quantile, Step, Fixed };
struct Hit {
    double x,y;
    Origin origin;
    std::optional<double> throughX;
    double residual=0;
};
struct Search {
    double low,high,target,tolerance;
    unsigned intervals;
};
struct Roots {
    Search request;
    std::vector<Hit> hits;
    unsigned unresolved=0;
};
inline Roots Intersections(const std::function<double(double)>& f,Search q){
    if(!(q.low<q.high && std::isfinite(q.high-q.low) && std::isfinite(q.target) &&
         std::isfinite(q.tolerance)&&q.tolerance>0 && q.intervals && q.intervals<=100000))
        throw std::invalid_argument("Invalid root search");
    Roots out{q};
    double a=q.low,fa=f(a)-q.target;
    if(fa==0)out.hits.push_back({a,q.target,Origin::Function});
    for(unsigned i=1;i<=q.intervals;++i){
        double b=std::lerp(q.low,q.high,double(i)/q.intervals),fb=f(b)-q.target;
        if(!std::isfinite(fa)||!std::isfinite(fb))++out.unresolved;
        else if(fa!=0&&fb!=0&&std::signbit(fa)!=std::signbit(fb)){
            double l=a,h=b;
            bool found=false;
            for(int k=0;k<80;++k){
                double mid=std::midpoint(l,h),y=f(mid),r=y-q.target;
                if(!std::isfinite(r))break;
                if(r==0||(std::abs(r)<=q.tolerance&&h-l<=q.tolerance)){
                    out.hits.push_back({mid,y,Origin::Approximate,{},std::abs(r)});
                    found=true;break;
                }
                if(mid==l||mid==h)break;
                if(std::signbit(r)==std::signbit(fa))l=mid;else h=mid;
            }
            if(!found)++out.unresolved;
        }
        if(fb==0)out.hits.push_back({b,q.target,Origin::Function});
        a=b;fa=fb;
    }
    return out;
}
struct Point { double x,y; };
inline std::vector<Hit> Query(const std::vector<Point>& data,double value,bool inverse,bool linear){
    if(!std::isfinite(value))throw std::invalid_argument("Invalid target");
    std::vector<Hit> out;
    for(size_t i=0;i<data.size();++i){
        auto p=data[i];
        if(!std::isfinite(p.x)||!std::isfinite(p.y))throw std::invalid_argument("Invalid sample");
        double y=inverse?p.y:p.x;
        if(linear&&i){
            auto prev=data[i-1];
            if(!(prev.x<p.x))throw std::invalid_argument("Linear interpolation requires increasing x");
            double a=inverse?prev.y:prev.x;
            if(y==value&&a==value){
                out.back().origin=Origin::Overlap;
                out.back().throughX=p.x;
                continue;
            }
            if(std::min(a,y)<value&&value<std::max(a,y)){
                if(!std::isfinite(y-a))throw std::overflow_error("Interpolation range");
                double t=(value-a)/(y-a);
                out.push_back({std::lerp(prev.x,p.x,t),std::lerp(prev.y,p.y,t),Origin::Interpolated});
            }
        }
        if(y==value)out.push_back({p.x,p.y,Origin::Original});
    }
    return out;
}
inline Hit InvertCDF(const Probability::Model& m,double p){
    double x=m.quantile(p);
    return {x,m.cdf(x),Origin::Quantile};
}
}
