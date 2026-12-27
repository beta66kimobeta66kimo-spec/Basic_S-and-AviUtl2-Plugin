// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "NumericalOde.h"
#include <array>
#include <numeric>
#include <string>

namespace ScientificData::Models {
inline void require(bool ok,const char* reason){
    if(!ok)throw std::invalid_argument(reason);
}
inline double finiteValue(double x){
    require(std::isfinite(x),"Nonfinite or out of numerical range");return x;
}
struct KineticPoint { double substrate,rate,inhibitor=0; };
struct KineticFit {
    double vmax{},km{},ki{},sse{},rmse{};
    unsigned iterations{};
    bool competitive{},converged{};
    std::vector<double> fitted,residual;
};
inline double velocity(double s,double vmax,double km,double inhibitor=0,double ki=1){
    require(finiteValue(s)>=0&&finiteValue(vmax)>=0&&finiteValue(km)>0&&
        finiteValue(inhibitor)>=0&&finiteValue(ki)>0,"Invalid concentration or kinetic parameters");
    if(s==0)return 0;
    const double a=km*(1+inhibitor/ki);
    return finiteValue(vmax*(std::isfinite(a+s)?s/(a+s):1/(1+finiteValue(km/s*(1+inhibitor/ki)))));
}
// Separable nonlinear LS. Profile out the linear amplitude. Minimize in
// log coordinates with a monotone line search on the projected Jacobian.
struct Profile {
    double amplitude{},loss{},aa{},ab{},bb{},ga{},gb{};
};
template<class Basis>
Profile evaluateProfile(std::span<const KineticPoint> points,Basis basis,double scale){
    double norm=0,cross=0,ax=0,ay=0;
    for(auto p:points){
        auto [f,x,y]=basis(p);
        norm+=f*f;cross+=f*(p.rate/scale);ax+=f*x;ay+=f*y;
    }
    require(norm>0&&cross>0,"Zero amplitude or unidentifiable fit");
    Profile v;v.amplitude=cross/norm;
    for(auto p:points){
        auto [f,x,y]=basis(p);
        double r=p.rate/scale-v.amplitude*f;
        x=v.amplitude*(x-f*ax/norm);y=v.amplitude*(y-f*ay/norm);
        v.loss+=r*r;v.aa+=x*x;v.ab+=x*y;v.bb+=y*y;v.ga+=x*r;v.gb+=y*r;
    }
    finiteValue(v.loss);return v;
}
// Positive log-parameters; the callback eliminates one linear amplitude.
struct ProfileSolution { double first,second; Profile profile; unsigned iterations{};bool converged{}; };
template<class Evaluate>
ProfileSolution solveProfile(Evaluate eval,double kmStart,double kiStart,bool competitive,std::stop_token stop){
    require(finiteValue(kmStart)>0&&finiteValue(kiStart)>0,"Positive starting parameters required");
    ProfileSolution out;
    double a=kmStart,b=kiStart;
    auto v=eval(a,b);
    for(unsigned j=1;j<=100;++j){
        require(!stop.stop_requested(),"Cancelled");
        out.iterations=j;
        double det=competitive?v.aa*v.bb-v.ab*v.ab:v.aa;
        require(v.aa>1e-20&&(!competitive||(v.bb>1e-20&&det>1e-10*v.aa*v.bb)),"Weakly identified parameters");
        double dx=competitive?(v.ga*v.bb-v.gb*v.ab)/det:v.ga/v.aa;
        double dy=competitive?(v.gb*v.aa-v.ga*v.ab)/det:0;
        double step=finiteValue(std::hypot(dx,dy));
        if(step<1e-9){out.converged=true;break;}
        bool improved=false;
        for(double h=1/(std::max)(1.,step/2);h>1e-14;h*=.5){
            double na=a*std::exp(h*dx),nb=b*std::exp(h*dy);
            auto next=eval(na,nb);
            if(next.loss<v.loss){a=na;b=nb;v=next;improved=true;break;}
        }
        if(!improved){out.converged=step<1e-7;break;}
    }
    require(out.converged,"No convergence; check scale and concentration coverage");
    out.first=a;out.second=b;out.profile=v;return out;
}
inline KineticFit fitKinetics(std::span<const KineticPoint> points,bool competitive,
                               double kmStart=1,double kiStart=1,std::stop_token stop={}){
    require(points.size()>=(competitive?3:2)&&finiteValue(kmStart)>0&&finiteValue(kiStart)>0,"Check n and initial values");
    double scale=0;
    for(auto p:points){
        require(finiteValue(p.substrate)>=0&&finiteValue(p.inhibitor)>=0,"Negative concentration");
        scale=(std::max)(scale,std::abs(finiteValue(p.rate)));
    }
    require(scale>0,"Kinetic constants cannot be identified from zero response");
    auto eval=[&](double km,double ki){
        return evaluateProfile(points,[&](KineticPoint p){
            double i=competitive?p.inhibitor:0;
            double f=velocity(p.substrate,1,km,i,ki),d=f*(1-f);
            return std::array<double,3>{f,-d,d*(i==0?0:1/(1+ki/i))};
        },scale);
    };
    auto [a,b,v,iterations,converged]=solveProfile(eval,kmStart,kiStart,competitive,stop);
    KineticFit out;out.competitive=competitive;out.iterations=iterations;out.converged=converged;
    out.km=a;out.ki=competitive?b:0;out.vmax=finiteValue(v.amplitude*scale);
    for(auto p:points){
        double pred=velocity(p.substrate,out.vmax,a,competitive?p.inhibitor:0,b);
        out.fitted.push_back(pred);out.residual.push_back(p.rate-pred);
        out.sse=finiteValue(std::fma(p.rate-pred,p.rate-pred,out.sse));
    }
    out.rmse=std::sqrt(out.sse/points.size());return out;
}

enum class Route { IV,Oral };
struct DoseEvent {
    Route route;double timeSeconds,mg;
    enum Target { Central, Absorption };
    Target target()const{return route==Route::IV?Central:Absorption;}
    void apply(std::array<double,2>& state,double fraction)const{
        require((route==Route::IV&&fraction==1)||(route==Route::Oral&&fraction>=0&&fraction<=1),"Dose route or fraction");
        require(finiteValue(timeSeconds)>=0&&finiteValue(mg)>0,"Invalid dose");
        auto& amount=state[target()==Central?1:0];
        amount=finiteValue(amount+mg*fraction);
    }
};
struct PK {
    DoseEvent dose;
    double litres,litresPerSecond,kaPerSecond,bioavailability;
    void validate()const{
        require((dose.route==Route::IV||dose.route==Route::Oral)&&finiteValue(dose.mg)>0&&
            finiteValue(dose.timeSeconds)>=0&&finiteValue(litres)>0&&finiteValue(litresPerSecond)>0&&
            finiteValue(litresPerSecond/litres)>0&&finiteValue(dose.mg/litres)>0,"PK: mg, L, L/s and s required");
        if(dose.route==Route::Oral)
            require(finiteValue(kaPerSecond)>0&&finiteValue(bioavailability)>=0&&bioavailability<=1,"PK: ka > 0 and 0 <= F <= 1");
        else require(bioavailability==1&&kaPerSecond==0,"IV: F=1 and ka=0 required");
    }
    double ke()const{return litresPerSecond/litres;}
    double concentration(double seconds)const{
        validate();double t=finiteValue(seconds)-dose.timeSeconds;
        if(t<0)return 0;
        if(dose.route==Route::IV)return dose.mg/litres*std::exp(-ke()*t);
        double gap=std::abs(kaPerSecond-ke());
        double phi=gap==0?t:-std::expm1(-gap*t)/gap;
        return finiteValue(dose.mg/litres*bioavailability*std::exp(-(std::min)(kaPerSecond,ke())*t)*kaPerSecond*phi);
    }
};
struct PKSummary{
    double auc{},sampleMax{},sampleTime{},peak{},peakTime{},halfLife{};
};
inline PKSummary metrics(const PK& p,std::span<const double> grid){
    p.validate();require(grid.size()>=2&&grid.front()==p.dose.timeSeconds,"Grid must start at dose time");
    PKSummary s;
    s.halfLife=finiteValue(std::log(2.)/p.ke());
    double delta=p.kaPerSecond-p.ke();
    s.peakTime=p.dose.timeSeconds;
    if(p.dose.route==Route::Oral&&p.bioavailability>0)
        s.peakTime+=delta==0?1/p.ke():std::abs(delta)<p.ke()*.5?std::log1p(delta/p.ke())/delta:
            (std::log(p.kaPerSecond)-std::log(p.ke()))/delta;
    s.peak=p.concentration(s.peakTime);
    double prev=0;s.sampleTime=grid.front();
    for(size_t j=0;j<grid.size();++j){
        double x=p.concentration(grid[j]);
        if(j){
            require(grid[j]>grid[j-1],"Increasing time grid required");
            s.auc=finiteValue(s.auc+std::midpoint(x,prev)*(grid[j]-grid[j-1]));
        }
        if(x>s.sampleMax){s.sampleMax=x;s.sampleTime=grid[j];}
        prev=x;
    }
    return s;
}

enum class TotalPolicy { Reject,Warn,Normalize };
struct Composition { std::array<double,3> fraction;double x,y;bool mismatch; };
inline Composition ternary(std::array<double,3> v,TotalPolicy policy=TotalPolicy::Reject){
    for(double x:v)require(finiteValue(x)>=0,"Negative fraction");
    double sum=finiteValue(v[0]+v[1]+v[2]);require(sum>0,"Zero total");
    bool bad=std::abs(sum-1)>1e-10;
    if(bad&&policy!=TotalPolicy::Normalize){
        require(policy==TotalPolicy::Warn,"A+B+C must equal 1");
        return {v,NAN,NAN,true};
    }
    if(policy==TotalPolicy::Normalize)for(double& x:v)x/=sum;
    return {v,v[1]+v[2]/2,v[2]*std::sqrt(.75),bad};
}
inline std::array<double,3> inverse(double x,double y){
    double c=finiteValue(y)/std::sqrt(.75);
    std::array<double,3> v{1-x-c/2,x-c/2,c};
    for(double a:v)require(finiteValue(a)>=-1e-10,"Outside simplex");
    return v;
}
}
