#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace Statistics::Design {
using Column=std::vector<double>;
using Columns=std::vector<Column>;

// Column-major, unit-length equilibration. Only full-rank solves are permitted.
// R uses the upper triangle. The implicit diagonal of each reflector is 1.
class PivotQR {
    Columns qr;
    Column tau,scale;
    std::vector<size_t> perm;
    size_t n=0;
    double condition=0;

    void reflect(size_t k,Column& x)const{
        const auto& v=qr[k];
        double sum=x[k];
        for(size_t i=k+1;i<n;++i)sum+=v[i]*x[i];
        sum*=tau[k];
        x[k]-=sum;
        for(size_t i=k+1;i<n;++i)x[i]-=v[i]*sum;
    }
    Column triangular(Column v)const{
        for(size_t j=qr.size();j-->0;){
            v[j]/=qr[j][j];
            for(size_t i=0;i<j;++i)v[i]-=qr[j][i]*v[j];
        }
        return v;
    }
public:
    template<class Poll>
    PivotQR(Columns design,Poll poll):qr(std::move(design)){
        const auto p=qr.size();
        if(!p||p>128||(n=qr.front().size())<p)throw std::invalid_argument("Invalid design dimensions");
        perm.resize(p);std::iota(perm.begin(),perm.end(),0);
        for(auto& col:qr){
            poll();
            if(col.size()!=n)throw std::invalid_argument("Ragged design");
            double length=0;
            for(double v:col)length=std::hypot(length,v);
            if(!(length>0&&std::isfinite(length)))throw std::invalid_argument("Zero or nonfinite design column");
            scale.push_back(length);
            for(auto& v:col)v/=length;
        }
        double norm=0,inverseNorm=0;
        for(size_t k=0;k<p;++k){
            poll();
            size_t pivot=k;double best=0;
            for(size_t j=k;j<p;++j){
                const auto first=qr[j].begin()+k;
                double s=std::inner_product(first,qr[j].end(),first,0.);
                if(s>best){pivot=j;best=s;}
            }
            if(std::sqrt(best)<=n*std::numeric_limits<double>::epsilon())
                throw std::invalid_argument("Numerically rank deficient design at rank "+std::to_string(k));
            std::swap(qr[k],qr[pivot]);std::swap(perm[k],perm[pivot]);
            auto& v=qr[k];
            double alpha=-std::copysign(std::sqrt(best),v[k]);
            tau.push_back(1-v[k]/alpha);
            for(size_t i=k+1;i<n;++i)v[i]/=v[k]-alpha;
            v[k]=alpha;
            for(size_t j=k+1;j<p;++j)reflect(k,qr[j]);
            double sum=0;
            for(size_t i=0;i<=k;++i)sum+=std::abs(v[i]);
            norm=(std::max)(norm,sum);
        }
        for(size_t j=0;j<p;++j){
            Column unit(p);unit[j]=1;
            double sum=0;
            for(double u:triangular(std::move(unit)))sum+=std::abs(u);
            inverseNorm=(std::max)(inverseNorm,sum);
        }
        condition=norm*inverseNorm;
        if(!(condition<1e8))throw std::invalid_argument("Ill-conditioned scaled R (1-norm >= 1e8)");
    }
    size_t rank()const{return qr.size();}
    double conditionR1()const{return condition;}
    Column transform(Column v)const{
        if(v.size()!=n)throw std::invalid_argument("Response length mismatch");
        for(size_t j=0;j<rank();++j)reflect(j,v);
        return v;
    }
    // Standard error multiplier for each coefficient via R^T z = e_i.
    // Map a raw predictor row to the orthogonal basis. Its squared length is leverage.
    Column coordinates(const Column& row)const{
        if(row.size()!=rank())throw std::invalid_argument("Invalid design row");
        Column v(rank());
        for(size_t i=0;i<rank();++i){
            double rhs=row[perm[i]]/scale[perm[i]];
            for(size_t h=0;h<i;++h)rhs-=qr[i][h]*v[h];
            v[i]=rhs/qr[i][i];
        }
        return v;
    }
    Column standardFactors()const{
        Column factors(rank());
        for(size_t j=0;j<rank();++j){
            Column v(rank());
            double length=0;
            for(size_t i=j;i<rank();++i){
                double rhs=i==j?1.:0.;
                for(size_t h=j;h<i;++h)rhs-=qr[i][h]*v[h];
                v[i]=rhs/qr[i][i];
                length=std::hypot(length,v[i]);
            }
            factors[perm[j]]=length/scale[perm[j]];
        }
        return factors;
    }
    Column coefficients(Column y)const{
        auto t=triangular(transform(std::move(y)));
        Column out(rank());
        for(size_t i=0;i<rank();++i)out[perm[i]]=t[i]/scale[perm[i]];
        return out;
    }
};
}
