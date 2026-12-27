// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "DesignQR.h"
#include "StatisticalInference.h"
#include <functional>
#include <stop_token>
#include <optional>
#include <random>

namespace ScientificData::NLS {
using Vec=Statistics::Design::Column;
using Matrix=Statistics::Design::Columns;
using Function=std::function<double(double,const Vec&,Vec&)>;
    inline const Function models[]{
        [](double x,const Vec& b,Vec& d){d={1,x};return b[0]+x*b[1];},
        [](double x,const Vec& b,Vec& d){double a=std::exp(b[1]*x);d={a,b[0]*x*a};return a*b[0];},
        [](double x,const Vec& b,Vec& d){double a=1/(1+std::exp(-b[1]*(x-b[2]))),g=b[0]*a*(1-a);d={a,g*(x-b[2]),-g*b[1]};return a*b[0];},
        [](double x,const Vec& b,Vec& d){double a=x/(b[1]+x);d={a,-b[0]*a/(b[1]+x)};return b[0]*a;},
        [](double x,const Vec& b,Vec& d){double z=(x-b[1])/b[2],a=std::exp(-z*z/2);d={a,b[0]*a*z/b[2],b[0]*a*z*z/b[2]};return b[0]*a;}
    };
struct Control {
    Vec initial,lower,upper;
    size_t iterations=200;
    double tolerance=1e-10;
    bool independentGaussian=false; // relative inverse variances, common scale unknown
};
struct Fit {
    Vec parameters,residuals,se,lower,upper;
    Matrix jacobian,covariance,trajectory;
    double sse{},weightedSse{},rmse{},mae{},condition{};
    size_t df{};
    bool converged{},boundary{},identifiable{},unitWeights{};
    std::string diagnostic;
};
inline void check(bool ok,const char* why){if(!ok)throw std::invalid_argument(why);}
inline void poll(std::stop_token token){if(token.stop_requested())throw std::runtime_error("Cancelled");}
inline Fit solve(const Vec& x,const Vec& y,const Vec& weights,const Function& f,const Control& c,
                 std::stop_token token={}){
    size_t n=x.size(),p=c.initial.size();
    check(p&&p<=32&&n>=p&&n<=2000000/p&&y.size()==n&&(weights.empty()||weights.size()==n),"Sample or matrix budget");
    check(c.lower.size()==p&&c.upper.size()==p&&c.iterations&&c.iterations<=5000&&c.tolerance>0&&c.tolerance<0.01,"Invalid settings");
    Fit out;out.unitWeights=weights.empty();out.df=n-p;auto& b=out.parameters;b=c.initial;
    for(size_t j=0;j<p;j++)check(std::isfinite(b[j])&&c.lower[j]<c.upper[j]&&b[j]>=c.lower[j]&&b[j]<=c.upper[j],"Parameter bounds");
    Vec sw(n,1);
    for(size_t i=0;i<n;i++){
        if(!weights.empty())sw[i]=std::sqrt(weights[i]);
        check(std::isfinite(x[i])&&std::isfinite(y[i])&&sw[i]>0&&std::isfinite(sw[i]),"Invalid sample or weight");
    }
    double scaleY=0;
    for(size_t i=0;i<n;i++)scaleY=std::hypot(scaleY,y[i]*sw[i]);
    check(std::isfinite(scaleY),"Response overflow");
    Matrix J(p,Vec(n));Vec r(n),grad(p),norm(p),d(p);
    auto evaluate=[&](const Vec& v,bool keep){
        double ss=0;
        for(size_t i=0;i<n;i++){
            if(!(i%512))poll(token);
            std::fill(d.begin(),d.end(),NAN);
            double e=y[i]-f(x[i],v,d),z=e*sw[i];
            check(d.size()==p,"Jacobian shape");
            ss=std::fma(z,z,ss);
            if(!std::isfinite(ss))return HUGE_VAL;
            if(keep)r[i]=z;
            for(size_t j=0;j<p;j++){
                double a=d[j]*sw[i];if(!std::isfinite(a))return HUGE_VAL;
                if(keep)J[j][i]=a;
            }
        }
        return ss;
    };
    double lambda=.001;
    out.trajectory.push_back(b);
    for(size_t k=0;k<=c.iterations;k++){
        out.weightedSse=evaluate(b,true);check(std::isfinite(out.weightedSse),"Nonfinite model");
        double stationarity=0;
        for(size_t j=0;j<p;j++){
            norm[j]=0;for(auto a:J[j])norm[j]=std::hypot(norm[j],a);
            if(!norm[j]||!std::isfinite(norm[j])){out.diagnostic="Singular sensitivity";return out;}
            grad[j]=0;for(size_t i=0;i<n;i++)grad[j]+=J[j][i]/norm[j]*r[i];
            check(std::isfinite(grad[j]),"Gradient overflow");
            if((b[j]<=c.lower[j]&&grad[j]<0)||(b[j]>=c.upper[j]&&grad[j]>0))continue;
            stationarity=(std::max)(stationarity,std::abs(grad[j]));
        }
        if(stationarity<=c.tolerance*std::sqrt(out.weightedSse)||std::sqrt(out.weightedSse)<=32*std::numeric_limits<double>::epsilon()*scaleY){out.converged=true;break;}
        if(k==c.iterations||lambda>1e14)break;
        Matrix aug=J;
        for(size_t j=0;j<p;j++){
            aug[j].resize(n+p);aug[j][n+j]=std::sqrt(lambda)*norm[j];
        }
        Vec rhs=r;rhs.resize(n+p);
        auto step=Statistics::Design::PivotQR(std::move(aug),[&]{poll(token);}).coefficients(std::move(rhs));
        Vec candidate=b;
        for(size_t j=0;j<p;j++){
            check(std::isfinite(step[j]),"Nonfinite step");
            candidate[j]=std::clamp(b[j]+step[j],c.lower[j],c.upper[j]);
        }
        double next=evaluate(candidate,false);
        if(next<out.weightedSse){
            b=candidate;out.trajectory.push_back(b);
            lambda=(std::max)(1e-12,lambda*.3);
        }else lambda*=10;
    }
    out.residuals.resize(n);
    for(size_t i=0;i<n;i++){
        double e=out.residuals[i]=r[i]/sw[i];out.sse+=e*e;out.mae+=std::abs(e)/n;
        for(auto& col:J)col[i]/=sw[i];
    }
    check(std::isfinite(out.sse),"SSE overflow");
    out.rmse=std::sqrt(out.sse/n);out.jacobian=J;
    for(size_t j=0;j<p;j++){
        if(b[j]==c.lower[j]||b[j]==c.upper[j])out.boundary=true;
        for(size_t i=0;i<n;i++)J[j][i]*=sw[i];
    }
    try{
        Statistics::Design::PivotQR qr(std::move(J),[&]{poll(token);});
        out.condition=qr.conditionR1();out.identifiable=true;
        if(!out.converged){out.diagnostic="No convergence";return out;}
        if(!c.independentGaussian||!out.df||out.boundary||std::sqrt(out.weightedSse)<=32*std::numeric_limits<double>::epsilon()*scaleY){
            out.diagnostic="No interior Gaussian inference";return out;
        }
        Statistics::DistributionParameters student;student.kind=Statistics::DistributionKind::StudentT;
        student.degreesOfFreedom=double(out.df);
        auto q=Statistics::Quantile(student,.975);
        if(!q.valid||!(q.value>0)){out.diagnostic="Invalid quantile";return out;}
        Matrix basis,cv(p,Vec(p));Vec lo(p),hi(p),se(p);
        for(size_t j=0;j<p;j++){
            Vec unit(p);unit[j]=1;
            basis.push_back(qr.coordinates(unit));
            for(size_t i=0;i<=j;i++){
                double v=std::inner_product(basis[i].begin(),basis[i].end(),basis[j].begin(),0.)*(out.weightedSse/out.df);
                if(!std::isfinite(v)){out.diagnostic="Covariance overflow";return out;}
                cv[i][j]=cv[j][i]=v;
            }
            se[j]=std::sqrt(cv[j][j]);lo[j]=b[j]-q.value*se[j];hi[j]=b[j]+q.value*se[j];
            if(!(se[j]>0&&lo[j]>c.lower[j]&&hi[j]<c.upper[j]&&lo[j]<hi[j])){
                out.diagnostic="Interval touches constraint or precision limit";return out;
            }
        }
        out.covariance=std::move(cv);out.se=se;out.lower=lo;out.upper=hi;
    }catch(const std::invalid_argument& e){out.diagnostic=e.what();}
    return out;
}
enum class Resample { IndependentRows, ParametricGaussian };
// A fixed slice, no nuisance parameter optimization and no confidence interpretation.
inline Matrix errorSlice(const Vec& x,const Vec& y,const Function& f,const Vec& fixed,
                         size_t a,const Vec& u,size_t b,const Vec& v,std::stop_token token={}){
    check(x.size()==y.size()&&!y.empty()&&a!=b&&a<fixed.size()&&b<fixed.size()&&
          !u.empty()&&!v.empty()&&u.size()<=512&&v.size()<=512&&x.size()<=50000000/u.size()/v.size(),"Slice budget or shape");
    Vec beta=fixed,jac(fixed.size());Matrix grid;
    for(double second:v){
        beta[b]=second;Vec row;
        for(double first:u){
            beta[a]=first;double norm=0;
            for(size_t k=0;k<x.size();k++){
                if(k%1024==0)poll(token);
                norm=std::hypot(norm,y[k]-f(x[k],beta,jac));
            }
            check(std::isfinite(norm),"Nonfinite slice");
            row.push_back(norm/std::sqrt(double(y.size())));
        }
        grid.push_back(std::move(row));
    }
    return grid;
}
struct SamplingRun {
    unsigned long long seed;
    std::string source,version;
    Vec estimates;
    size_t failed{};
    Resample method{}; double sigma{};size_t requested{},n{};
    std::string rng="mt19937_64";
};
inline SamplingRun sampleMeans(const Vec& observations,Resample mode,bool independent,
        double sd,size_t count,SamplingRun run,std::stop_token token={},
        std::function<void(size_t,size_t)> progress={}){
    check(independent&&observations.size()>=2&&count&&count<=1000000&&observations.size()<=50000000/count,"Require IID and bounded sample size");
    check(!run.source.empty()&&!run.version.empty()&&run.estimates.empty()&&!run.failed,"Require fresh versioned record");
    check(mode==Resample::IndependentRows||(mode==Resample::ParametricGaussian&&std::isfinite(sd)&&sd>0),"Invalid noise");
    run.method=mode;run.sigma=mode==Resample::ParametricGaussian?sd:0;run.requested=count;run.n=observations.size();
    std::mt19937_64 generator(run.seed);
    std::normal_distribution<double> noise(0,mode==Resample::ParametricGaussian?sd:1.);
    std::uniform_int_distribution<size_t> pick(0,observations.size()-1);
    for(double v:observations)check(std::isfinite(v),"Missing sample");
    run.estimates.reserve(count);
    for(size_t k=0;k<count;k++){
        double mean=0;
        for(size_t i=0;i<observations.size();i++){
            if(!(i%1024))poll(token);
            mean+=(mode==Resample::IndependentRows?observations[pick(generator)]:observations[i]+noise(generator))/observations.size();
        }
        if(std::isfinite(mean))run.estimates.push_back(mean);else ++run.failed;
        if(progress&&(!(k%128)||k+1==count))progress(k+1,count);
    }
    return run;
}
} // namespace ScientificData::NLS

namespace ScientificData::NLS {
struct Probe {
    Vec predicted,residual;
    double sse{},mae{},rmse{};
};
inline Probe probe(const Vec& x,const Vec& y,const Function& f,const Vec& b,std::stop_token token={}){
    check(x.size()==y.size()&&!x.empty(),"Sample mismatch");
    Probe p;Vec d(b.size());double norm=0;
    for(size_t i=0;i<x.size();++i){
        if(!(i%1024))poll(token);
        double v=f(x[i],b,d),r=y[i]-v;
        norm=std::hypot(norm,r);p.mae+=std::abs(r)/x.size();
        p.predicted.push_back(v);p.residual.push_back(r);
    }
    p.sse=norm*norm;p.rmse=norm/std::sqrt(double(x.size()));
    check(std::isfinite(p.sse)&&std::isfinite(p.mae),"Invalid prediction");
    return p;
}
inline Matrix correlation(const Fit& f){
    auto r=f.covariance;
    check(!r.empty()&&r.size()==f.se.size(),"No covariance");
    for(size_t i=0;i<r.size();++i)for(size_t j=0;j<r.size();++j){
        auto& v=r[i][j];v=v/f.se[i]/f.se[j];
        check(std::abs(v)<=1.00000001,"Invalid correlation");
        v=std::clamp(v,-1.,1.);
    }
    return r;
}
// Equal-weight interior fits only. Confidence for the mean is pointwise.
struct Prediction {double value,meanHalfWidth,predictionHalfWidth;};
inline Prediction pointwise(const Function& f,double x,const Fit& fit){
    check(!fit.covariance.empty()&&fit.df&&fit.unitWeights,"Need unweighted Gaussian fit");
    Vec d(fit.parameters.size());double v=f(x,fit.parameters,d),var=0;
    for(size_t i=0;i<d.size();++i)for(size_t j=0;j<d.size();++j)
        var+=d[i]*fit.covariance.at(i).at(j)*d[j];
    Statistics::DistributionParameters t;t.kind=Statistics::DistributionKind::StudentT;t.degreesOfFreedom=double(fit.df);
    auto q=Statistics::Quantile(t,.975);
    check(q.valid&&std::isfinite(v)&&var>=0&&std::isfinite(var),"Invalid prediction variance");
    return {v,q.value*std::sqrt(var),q.value*std::sqrt(var+fit.sse/fit.df)};
}
enum class Sampling { Pairs, Residual, GaussianResponse, JointNormal };
struct Ensemble {
    Sampling method;
    unsigned long long seed;
    size_t count;
    std::string datasetVersion,modelVersion;
    Matrix parameters;
    Vec predictions;
    std::vector<std::string> failures;
    Vec quantiles(Vec values)const{
        check(count>=100&&values.size()==count&&failures.empty(),"Incomplete simulations");
        std::sort(values.begin(),values.end());Vec limits;
        for(double prob:{.025,.5,.975}){
            double v=prob*(count-1);size_t i=size_t(v);limits.push_back(std::lerp(values[i],values[i+1],v-i));
        }
        return limits;
    }
};
inline Ensemble simulate(const Vec& x,const Vec& y,const Function& f,Control c,Ensemble run,
    bool iid,double target,std::stop_token token={},std::function<void(size_t)> progress={}){
    check(iid&&x.size()==y.size()&&x.size()>c.initial.size()&&run.count&&run.count<=10000&&
          x.size()<=2000000/run.count&&!run.datasetVersion.empty()&&!run.modelVersion.empty()&&
          run.parameters.empty()&&run.predictions.empty()&&run.failures.empty()&&std::isfinite(target),"Require independent sample and versioned bounded run");
    const bool joint=run.method==Sampling::JointNormal;
    check(run.method==Sampling::Pairs||run.method==Sampling::Residual||
        ((joint||run.method==Sampling::GaussianResponse)&&c.independentGaussian),"Missing error assumption");
    auto fit=solve(x,y,{},f,c,token);
    check(fit.converged&&fit.identifiable&&!fit.boundary&&fit.sse>0,"Invalid baseline");
    auto b=fit.parameters;size_t p=b.size(),n=y.size();
    Matrix L(p,Vec(p));
    if(joint){
        check(!fit.covariance.empty(),"No joint covariance");
        for(size_t i=0;i<p;i++)for(size_t j=0;j<=i;j++){
            double a=fit.covariance[i][j];
            for(size_t k=0;k<j;k++)a-=L[i][k]*L[j][k];
            if(i==j)check(a>0,"Nonpositive pivot");
            L[i][j]=i==j?std::sqrt(a):a/L[j][j];
        }
    }
    std::mt19937_64 rng(run.seed);std::normal_distribution<double> normal;
    std::uniform_int_distribution<size_t> pick(0,n-1);
    double mean=std::accumulate(fit.residuals.begin(),fit.residuals.end(),0.)/n;
    double sigma=std::sqrt(fit.sse/fit.df);
    Vec xx=x,yy=y,d(p);c.initial=b;c.independentGaussian=false;
    for(size_t k=0;k<run.count;++k){
        poll(token);
        try{
            Vec beta=b;
            if(joint){
                Vec z(p);for(auto& v:z)v=normal(rng);
                for(size_t i=0;i<p;i++)for(size_t j=0;j<=i;j++)beta[i]+=L[i][j]*z[j];
            }else{
                for(size_t i=0;i<n;i++){
                    if(!(i%1024))poll(token);
                    if(run.method==Sampling::Pairs){auto j=pick(rng);xx[i]=x[j];yy[i]=y[j];}
                    else yy[i]=y[i]-fit.residuals[i]+(run.method==Sampling::Residual?
                        fit.residuals[pick(rng)]-mean:sigma*normal(rng));
                }
                auto rep=solve(xx,yy,{},f,c,token);
                check(rep.converged&&rep.identifiable&&!rep.boundary,"Unconverged, boundary or rank deficient");
                beta=rep.parameters;
            }
            for(size_t i=0;i<p;i++)check(beta[i]>c.lower[i]&&beta[i]<c.upper[i],"Invalid simulated parameter");
            double pred=f(target,beta,d);check(std::isfinite(pred),"Nonfinite simulated mean");
            run.parameters.push_back(beta);run.predictions.push_back(pred);
        }catch(const std::invalid_argument& e){run.failures.push_back(std::to_string(k)+": "+e.what());}
        if(progress)progress(k+1);
    }
    poll(token);return run;
}
}
