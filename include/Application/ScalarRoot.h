// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Application/ScientificModels.h"
#include <stop_token>

namespace ScientificData::Models {
struct RootSample { double value, derivative; };
struct RootEstimate { double x,residual; unsigned iterations; };

// Continuous scalar function on a finite sign-changing bracket. Newton is
// optional. Keep the bracket even when the derivative is zero or unreliable.
template<class F>
RootEstimate bracketRoot(F evaluate,double lo,double hi,double xtol,double ftol,
                         unsigned limit,std::stop_token stop={},bool newton=true){
    require(finiteValue(lo)<finiteValue(hi)&&finiteValue(xtol)>0&&finiteValue(ftol)>=0&&
            limit&&limit<=4096,"Invalid root interval or tolerances");
    auto sample=[&](double x){
        if(stop.stop_requested())throw std::runtime_error("Cancelled");
        auto s=evaluate(x);
        finiteValue(s.value);
        return s;
    };
    double left=sample(lo).value;
    if(left==0)return {lo,0,0};
    double right=sample(hi).value;
    if(right==0)return {hi,0,0};
    require(std::signbit(left)!=std::signbit(right),"No sign change in root interval");
    double x=std::midpoint(lo,hi);
    for(unsigned i=1;i<=limit;++i){
        auto [v,d]=sample(x);
        if(!v||(std::abs(v)<=ftol&&hi-lo<=xtol))return {x,v,i};
        if(std::signbit(left)==std::signbit(v))lo=x;else hi=x;
        double mid=std::midpoint(lo,hi);
        require(mid>lo&&mid<hi,"Root unresolved at floating-point precision");
        if(newton&&std::isfinite(d)&&d!=0){
            double next=x-v/d;
            if(next>std::midpoint(lo,mid)&&next<std::midpoint(mid,hi)){
                x=next;continue;
            }
        }
        x=mid;
    }
    throw std::runtime_error("Root iteration limit reached");
}

struct ExponentialEstimate { double amplitude,rate; unsigned iterations; };

// For fixed b, the least-squares amplitude is sum(w*y*q)/sum(w*q*q),
// q=exp(b*u), u in [0,1]. The derivative of profiled SSE has the sign
// of mean(u;w*q*q)-mean(u;w*y*q). Only accept a resolved interior minimum.
inline ExponentialEstimate profileExponential(std::span<const double> x,std::span<const double> y,
                                             std::span<const double> weights={},std::stop_token stop={}){
    require(x.size()>=3&&x.size()==y.size()&&(weights.empty()||weights.size()==x.size()),"Invalid sample dimensions");
    double duration=finiteValue(x.back()-x.front()),scale=0,maxWeight=0;
    require(duration>0,"Zero time span");
    for(size_t i=0;i<x.size();++i){
        if(stop.stop_requested())throw std::runtime_error("Cancelled");
        require(std::isfinite(x[i])&&(!i||x[i]>x[i-1])&&finiteValue(y[i])>0,"Need increasing time and positive response");
        double w=weights.empty()?1:finiteValue(weights[i]);
        require(w>0,"Weights must be positive");
        scale=std::max(scale,y[i]);maxWeight=std::max(maxWeight,w);
    }
    struct Moment {
        double mass{},mean{},m2{};
        void add(double u,double w){
            require(w>0,"Weight or response scale underflow");
            double delta=u-mean;
            mass+=w;mean+=delta*(w/mass);m2+=w*delta*(u-mean);
        }
    };
    double ratio{};
    auto score=[&](double b){
        Moment qq,yq;
        for(size_t i=0;i<x.size();++i){
            if(i%1024==0&&stop.stop_requested())throw std::runtime_error("Cancelled");
            double u=(x[i]-x.front())/duration,q=std::exp(b*u);
            double w=weights.empty()?1:weights[i]/maxWeight;
            qq.add(u,w*q*q);yq.add(u,w*(y[i]/scale)*q);
        }
        ratio=yq.mass/qq.mass;
        return RootSample{qq.mean-yq.mean,2*qq.m2/qq.mass-yq.m2/yq.mass};
    };
    auto root=bracketRoot(score,-32,32,1e-11,1e-10,128,stop);
    require(std::abs(root.x)<32&&score(root.x).derivative>1e-10,"Unresolved exponential minimum or weak curvature");
    double amplitude=finiteValue(scale*ratio),rate=finiteValue(root.x/duration);
    require(amplitude>0&&(rate!=0||root.x==0),"Unrepresentable exponential parameters");
    return {amplitude,rate,root.iterations};
}
}
