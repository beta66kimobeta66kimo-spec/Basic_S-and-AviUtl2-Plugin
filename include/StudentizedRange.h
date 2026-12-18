#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>

// Finite-df upper tail. Integrate over chi, then condition on the sample minimum.
// Small tails are never obtained by subtracting a rounded CDF from one.
namespace Statistics::Range {
template<class Fn> double integrate(double lo,double hi,int panels,Fn f){
    constexpr double x[]={.12523340851146892,.3678314989981802,.5873179542866175,
                          .7699026741943047,.9041172563704749,.9815606342467192};
    constexpr double w[]={.2491470458134028,.2334925365383548,.2031674267230659,
                          .1600783285433462,.1069393259953184,.04717533638651183};
    double step=(hi-lo)/(2*panels),s=0;
    for(int i=0;i<panels;++i){
        double mid=lo+(2*i+1)*step;
        for(int j=0;j<6;++j)s+=w[j]*(f(mid-step*x[j])+f(mid+step*x[j]));
    }
    return step*s;
}
inline double normalRange(double width,int k){
    if(width>=22)return 0;
    if(k==2)return std::erfc(width*.5);
    return k*integrate(-12,9,14,[&](double x){
        double a=.5*std::erfc(x/std::sqrt(2.)),b=.5*std::erfc((x+width)/std::sqrt(2.));
        return .39894228040143268*std::exp(-.5*x*x)*std::pow(a,k-1)*
            (-std::expm1((k-1)*std::log1p(-(std::min)(1.,b/a))));
    });
}
inline double survival(double q,int k,double df){
    if(k<2||k>12||!(df>=2&&df<=1e6)||!std::isfinite(q)||q<0)
        throw std::invalid_argument("Range requires 2-12 groups and df between 2 and 1000000");
    if(!q)return 1;
    if(q>1e12)return 0; // below reporting floor even at df=2
    if(k==3){
        // Project the three independent normals to the two-dimensional contrast plane.
        constexpr double sector=.52359877559829887;
        return integrate(0.,sector,3,[&](double theta){
            double t=q/std::cos(theta);
            return std::exp(-.5*df*std::log1p(.5*t*t/df));
        })/sector;
    }
    const double m=std::sqrt(df-1),a=df*.5;
    const double peak=(1-a)*std::log(2.)-std::lgamma(a)+(df-1)*std::log(m)-m*m/2;
    const double lo=(std::max)(0.,m-11),hi=(std::min)(m+11,22*std::sqrt(df)/q);
    if(hi<=lo)return 0;
    auto density=[&](double x){
        double delta=x-m;
        double logpdf=peak+(df-1)*(x<m*.5?std::log(x/m):std::log1p(delta/m))-delta*(x+m)/2;
        return std::exp(logpdf)*normalRange(q*x/std::sqrt(df),k);
    };
    // Fractional df can give a non-polynomial endpoint at zero.
    double result=0,start=lo;
    if(lo==0){
        start=(std::min)(1.,hi);
        result=integrate(0.,1.,(std::max)(5,int(std::ceil(4*start*q/std::sqrt(df)))),[&](double u){return 4*start*u*u*u*density(start*u*u*u*u);});
    }
    if(start<hi)result+=integrate(start,hi,int(std::ceil((hi-start)*(std::max)(1.,q/std::sqrt(df)))),density);
    if(!(result>=0&&result<=1.00000001))throw std::runtime_error("Range integration failed");
    return (std::min)(1.,result);
}
template<class Poll> double critical95(int k,double df,Poll poll){
    double lo=0,hi=32;
    if(survival(hi,k,df)>.05)throw std::runtime_error("Unbracketed range quantile");
    for(int i=0;i<36;++i){
        poll();
        double mid=(lo+hi)/2;
        if(survival(mid,k,df)>.05)lo=mid;else hi=mid;
    }
    return (lo+hi)/2;
}
}
