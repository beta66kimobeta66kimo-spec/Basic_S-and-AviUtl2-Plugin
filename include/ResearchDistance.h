#pragma once
#include "MultivariateMatrix.h"
#include <span>

namespace Statistics::Multivariate {
enum class Metric { Euclidean, SquaredEuclidean, Manhattan, Minkowski, Cosine };

// Operate on one pair in a caller-defined representation. No imputation,
// pairwise deletion or implicit standardization.
inline double Distance(std::span<const double> a,std::span<const double> b,Metric metric,double p=2){
    Check(!a.empty()&&a.size()==b.size(),"Invalid distance dimensions");
    if(metric==Metric::Cosine){
        double x=0,y=0;
        for(size_t i=0;i<a.size();++i){
            x=(std::max)(x,std::abs(Finite(a[i])));
            y=(std::max)(y,std::abs(Finite(b[i])));
        }
        Check(x>0&&y>0,"Cosine distance undefined for zero vector");
        Sum aa,bb,ab;
        for(size_t i=0;i<a.size();++i){
            const double u=a[i]/x,v=b[i]/y;
            aa.add(u*u);bb.add(v*v);ab.add(u*v);
        }
        return 1-std::clamp(ab.get()/std::sqrt(aa.get()*bb.get()),-1.,1.);
    }
    Check(metric==Metric::Euclidean||metric==Metric::SquaredEuclidean||
        metric==Metric::Manhattan||metric==Metric::Minkowski,"Unsupported distance");
    if(metric!=Metric::Minkowski)p=metric==Metric::Manhattan?1.:2.;
    Check(std::isfinite(p)&&p>=1,"Minkowski exponent must be finite and >=1");
    double largest=0;
    for(size_t i=0;i<a.size();++i)largest=(std::max)(largest,std::abs(Finite(a[i]-b[i])));
    if(!largest)return 0;
    Sum s;
    for(size_t i=0;i<a.size();++i){
        const double z=std::abs(a[i]-b[i])/largest;
        s.add(p==2?z*z:p==1?z:std::pow(z,p));
    }
    if(metric!=Metric::SquaredEuclidean)return Finite(largest*std::pow(s.get(),1/p));
    double squared=Finite(largest*(largest*s.get()));
    Check(squared>0,"Squared distance underflow");
    return squared;
}
}
