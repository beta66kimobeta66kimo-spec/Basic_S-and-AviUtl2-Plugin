// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <span>
#include <stdexcept>
#include <stop_token>
#include <vector>

namespace Numerical {
enum class Method { Euler, RK4, RK45 };
struct Adaptive {
    double atol=1e-10,rtol=1e-8,initial=.1,minimum=1e-15,maximum=1e6;
    size_t attempts=1000000,rejections=10000;
};
struct Diagnostics {
    size_t accepted{},rejected{};
    double smallest=std::numeric_limits<double>::max(),largest{},lastNorm{},peakAccepted{};
};
struct Options {
    double start=0,end=10,h=.01;
    Method method=Method::RK4;
    size_t maxSteps=1000000;
    Adaptive control{};
    Diagnostics* diagnostics=nullptr;
};
using State=std::span<const double>;
using Output=std::span<double>;

// Forward only. The sink is private scratch until success. Never accumulate
// the time by repeated addition: truncate the last interval to the exact end.
inline size_t Steps(const Options& o){
    if(!std::isfinite(o.start)||!std::isfinite(o.end)||!std::isfinite(o.h)||
       o.h<=0||o.start>o.end||(o.method!=Method::Euler&&o.method!=Method::RK4&&o.method!=Method::RK45))
        throw std::invalid_argument("domain");
    if(o.start==o.end)return 0;
    double q=(o.end-o.start)/o.h;
    if(!std::isfinite(q)||q>1000001)throw std::length_error("step limit");
    auto count=(std::max)(1.,std::ceil(q));
    if(count>1&&std::fma(count-1,o.h,o.start)>=o.end)--count;
    if(count>1000000||count>o.maxSteps)throw std::length_error("step limit");
    return size_t(count);
}
template<class Rhs,class Sink>
void Integrate(Options o,State initial,Rhs rhs,Sink sink,std::stop_token stop={}){
    const size_t n=Steps(o),d=initial.size();
    if(!d||d>64)throw std::length_error("state dimension");
    auto check=[&](State v){
        if(stop.stop_requested())throw std::runtime_error("cancelled");
        for(double x:v)if(!std::isfinite(x))throw std::domain_error("non-finite");
    };
    check(initial);
    std::vector<double> y(initial.begin(),initial.end()),tmp(d),a(d),b(d),c(d),k(d);
    auto eval=[&](double t,State input,Output result){
        check(input);
        std::fill(result.begin(),result.end(),std::numeric_limits<double>::quiet_NaN());
        rhs(t,input,result);
        check(result);
    };
    // DOPRI5, embedded fourth order estimate. Stop at each requested
    // observation, with no interpolation and no publication of rejected trials.
    Diagnostics local;
    auto& diag=o.diagnostics?*o.diagnostics:local;
    diag={};
    const auto& u=o.control;
    double proposed=u.initial;
    std::vector<double> k5,k6,k7,trial;
    if(o.method==Method::RK45){
        if(!(u.atol>0&&u.rtol>=0&&std::isfinite(u.atol)&&std::isfinite(u.rtol)&&
            u.minimum>0&&u.minimum<=u.initial&&u.initial<=u.maximum&&std::isfinite(u.maximum)))
            throw std::domain_error("adaptive parameters");
        k5.resize(d);k6.resize(d);k7.resize(d);trial.resize(d);
    }
    double t=o.start;
    sink(t,State(y));
    for(size_t i=1;i<=n;++i){
        double next=i==n?o.end:std::fma(double(i),o.h,o.start);
        if(!(next>t&&next<=o.end))throw std::domain_error("time resolution");
        if(o.method==Method::RK45){
            bool retry=false;
            while(t<next){
                if(diag.accepted+diag.rejected>=u.attempts)throw std::length_error("RK45 attempts");
                const double end=proposed>=next-t?next:(std::min)(next,t+proposed);
                const double h=end-t;
                if(!(t+h/5>t&&t+h/5<end))throw std::domain_error("RK45 time resolution");
                eval(t,y,a);
                auto stage=[&](double f,Output out,auto delta){
                    for(size_t j=0;j<d;++j)tmp[j]=std::fma(h,delta(j),y[j]);
                    eval(f==1?end:t+h*f,tmp,out);
                };
                stage(.2,b,[&](size_t j){return a[j]/5;});
                stage(.3,c,[&](size_t j){return 3./40*a[j]+9./40*b[j];});
                stage(.8,k,[&](size_t j){return 44./45*a[j]-56./15*b[j]+32./9*c[j];});
                stage(8./9,k5,[&](size_t j){return 19372./6561*a[j]-25360./2187*b[j]+64448./6561*c[j]-212./729*k[j];});
                stage(1,k6,[&](size_t j){return 9017./3168*a[j]-355./33*b[j]+46732./5247*c[j]+49./176*k[j]-5103./18656*k5[j];});
                stage(1,k7,[&](size_t j){return 35./384*a[j]+500./1113*c[j]+125./192*k[j]-2187./6784*k5[j]+11./84*k6[j];});
                trial=tmp;
                double norm=0;
                for(size_t j=0;j<d;++j){
                    double scale=u.atol+u.rtol*(std::max)(std::abs(y[j]),std::abs(trial[j]));
                    double error=h*(71./57600*a[j]-71./16695*c[j]+71./1920*k[j]-17253./339200*k5[j]+22./525*k6[j]-k7[j]/40);
                    if(!std::isfinite(scale)||!std::isfinite(error))throw std::domain_error("RK45 error scale");
                    norm=std::hypot(norm,error/scale);
                }
                diag.lastNorm=norm/=std::sqrt(double(d));
                if(!std::isfinite(norm))throw std::domain_error("RK45 error overflow");
                double factor=norm==0?5:std::clamp(.9*std::pow(norm,-.2),.2,retry?1.:5.);
                proposed=std::clamp(h*factor,u.minimum,u.maximum);
                if(norm>1){
                    if(++diag.rejected>u.rejections)throw std::length_error("RK45 rejections");
                    if(proposed>=h||t+proposed>=end)throw std::domain_error("RK45 minimum step");
                    retry=true;continue;
                }
                ++diag.accepted;diag.smallest=(std::min)(diag.smallest,h);
                diag.largest=(std::max)(diag.largest,h);
                diag.peakAccepted=(std::max)(diag.peakAccepted,norm);
                y.swap(trial);t=end;retry=false;
            }
            sink(next,State(y));continue;
        }
        const double h=next-t,mid=t+h*.5;
        eval(t,y,a);
        if(o.method==Method::Euler){
            for(size_t j=0;j<d;++j)y[j]+=h*a[j];
        }else{
            if(mid==t||mid==next)throw std::domain_error("time resolution");
            auto stage=[&](double when,double dt,State derivative,Output out){
                for(size_t j=0;j<d;++j)tmp[j]=y[j]+dt*derivative[j];
                eval(when,tmp,out);
            };
            stage(mid,.5*h,a,b);
            stage(mid,.5*h,b,c);
            stage(next,h,c,k);
            for(size_t j=0;j<d;++j)y[j]+=h*(a[j]/6+b[j]/3+c[j]/3+k[j]/6);
        }
        check(y);
        sink(next,State(y));
        t=next;
    }
    check(y);
}
}
