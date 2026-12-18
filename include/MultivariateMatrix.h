#pragma once
#include "StatisticalEngine.h"
#include "DesignQR.h"
#include "DatasetInspection.h"
#include <set>

namespace Statistics::Multivariate {
using Design::Column;
using Design::Columns;
using Poll=std::function<void(double)>;
inline void Check(bool ok,const char* reason){
    if(!ok)throw std::invalid_argument(reason);
}
inline double Finite(double x){
    Check(std::isfinite(x),"Multivariate scale outside floating point range");
    return x;
}
struct Sum {
    double value{},lost{};
    void add(double x){
        double s=value+x;
        lost+=std::abs(value)>=std::abs(x)?(value-s)+x:(x-s)+value;
        value=s;
    }
    double get()const{return Finite(value+lost);}
};
inline double Dot(const Column& a,const Column& b){
    Check(a.size()==b.size(),"Unequal vector lengths");
    Sum s;
    for(size_t i=0;i<a.size();++i)s.add(a[i]*b[i]);
    return s.get();
}
struct Sample {
    Columns x;
    Column center,scale;
    std::vector<uint64_t> ids;
    std::vector<std::string> warnings;
};
inline Sample Prepare(const DataModel::TypedDataset& data,const std::vector<std::string>& ids,
                      Missing policy,bool standardize,const Poll& poll){
    const size_t p=ids.size(),n=data.rows.size();
    Check(p>=2&&p<=32&&n>=2&&n<=4000000/p,"Expected 2-32 variables and 2 or more rows within 4M cells");
    Check(std::set<std::string>(ids.begin(),ids.end()).size()==p,"Duplicate measure ID");
    Sample s;
    std::vector<size_t> cols;
    for(auto& id:ids){
        auto it=std::find_if(data.columns.begin(),data.columns.end(),[&](auto& c){return c.id==id;});
        Check(it!=data.columns.end()&&IsMeasureCandidate(*it),"Unknown or nonnumeric measure");
        cols.push_back(it-data.columns.begin());
    }
    s.x.resize(p);
    for(auto& x:s.x)x.reserve(n);
    s.ids.reserve(n);
    Column row(p);
    for(size_t i=0;i<n;++i){
        if(!(i%1024))poll(.15*i/n);
        auto& r=data.rows[i];
        bool keep=true;
        for(size_t j=0;j<p;++j){
            auto& c=r.cells.at(cols[j]);
            if(c.status==DataModel::DatasetCellStatus::Missing&&policy==Missing::Exclude){
                keep=false;continue;
            }
            auto v=ExactNumericProjection(c);
            if(!v||!std::isfinite(*v))throw std::invalid_argument("Missing, invalid or unsafe value at row "+
                std::to_string(r.stableId)+" in "+ids[j]);
            row[j]=*v;
        }
        if(!keep)continue;
        s.ids.push_back(r.stableId);
        for(size_t j=0;j<p;++j)s.x[j].push_back(row[j]);
    }
    Check(s.ids.size()>=2,"Fewer than two complete rows");
    if(s.ids.size()!=n)s.warnings.push_back("Complete cases only. Excluded "+std::to_string(n-s.ids.size()));
    for(size_t j=0;j<p;++j){
        poll(.15+.05*j/p);
        auto& x=s.x[j];
        double origin=x.front(),span=0,mag=0;
        for(auto v:x){
            mag=(std::max)(mag,std::abs(v));
            span=(std::max)(span,std::abs(Finite(v-origin)));
        }
        if(!span){
            Check(!standardize,"Constant variable cannot be standardized");
            s.warnings.push_back("Constant variable "+ids[j]);
            s.center.push_back(origin);s.scale.push_back(1);
            std::fill(x.begin(),x.end(),0);continue;
        }
        if(span<=64*std::numeric_limits<double>::epsilon()*mag)
            s.warnings.push_back("Near constant variable "+ids[j]);
        Sum sum;
        for(auto& v:x){v=(v-origin)/span;sum.add(v);}
        double mean=sum.get()/x.size();
        s.center.push_back(Finite(origin+span*mean));
        for(auto& v:x)v-=mean;
        const double sd=std::sqrt(Dot(x,x)/(x.size()-1));
        Check(sd>0,"Unresolvable variance");
        s.scale.push_back(standardize?Finite(sd*span):1);
        Check(s.scale.back()>0,"Standard deviation underflow");
        for(auto& v:x)v=Finite(standardize?v/sd:v*span);
    }
    return s;
}
// A' B, columns are observations along a shared row axis.
inline Matrix Cross(const Columns& a,const Columns& b,double divisor){
    Check(!a.empty()&&!b.empty()&&a.size()<=32&&b.size()<=32&&divisor>0,"Invalid cross product");
    Matrix m{a.size(),b.size(),{}};
    for(auto& x:a)for(auto& y:b)m.values.push_back(Finite(Dot(x,y)/divisor));
    return m;
}
struct Spectrum { Column values; Columns vectors; };
inline Columns Identity(size_t p){
    Columns v(p,Column(p));
    for(size_t j=0;j<p;++j)v[j][j]=1;
    return v;
}
inline void Rotate(double& x,double& y,double c,double s){
    double t=c*x-s*y;y=s*x+c*y;x=t;
}
inline double Tangent(double a,double b,double d){
    double t=(b-a)/(2*d);
    return std::copysign(1.0,t)/(std::abs(t)+std::hypot(1.,t));
}
// Small symmetric covariance diagnostics only. Reject indefinite input without repair.
inline Spectrum Symmetric(Matrix m){
    auto p=m.rows;
    Check(p&&p<=32&&p==m.columns&&m.values.size()==p*p,"Expected a square covariance matrix");
    auto at=[&](size_t i,size_t j)->double&{return m.values[i*p+j];};
    double scale=0;
    for(double v:m.values)scale=(std::max)(scale,std::abs(Finite(v)));
    for(auto& v:m.values)if(scale)v/=scale;
    for(size_t i=0;i<p;++i)for(size_t j=0;j<i;++j)Check(at(i,j)==at(j,i),"Asymmetric covariance");
    auto q=Identity(p);
    const double eps=std::numeric_limits<double>::epsilon();
    for(int sweep=0;sweep<80;++sweep){
        bool changed=false;
        for(size_t i=0;i<p;++i)for(size_t j=i+1;j<p;++j){
            Check(at(i,j)==at(j,i),"Asymmetric covariance");
            if(std::abs(at(i,j))<=4*eps)continue;
            double a=at(i,i),b=at(j,j),d=at(i,j),t=Tangent(a,b,d);
            double c=1/std::hypot(1.,t),s=t*c;
            for(size_t k=0;k<p;++k){
                Rotate(q[i][k],q[j][k],c,s);
                if(k==i||k==j)continue;
                Rotate(at(k,i),at(k,j),c,s);
                at(i,k)=at(k,i);at(j,k)=at(k,j);
            }
            at(i,i)=a-t*d;at(j,j)=b+t*d;at(i,j)=at(j,i)=0;changed=true;
        }
        if(!changed){
            Column values;
            for(size_t i=0;i<p;++i){
                Check(at(i,i)>=-32.0*p*eps,"Non-positive-semidefinite covariance");
                values.push_back(Finite(at(i,i)*scale));
            }
            return {std::move(values),std::move(q)};
        }
    }
    throw std::invalid_argument("Symmetric decomposition did not converge");
}
}

namespace Statistics::Multivariate {
// One-sided cyclic Jacobi. On return x stores the rotated columns X*V.
// Do not square the condition number to determine rank.
inline Spectrum Decompose(Columns& x,const Poll& poll){
    const auto p=x.size();
    Check(p&&p<=32&&x.front().size()>=2,"Invalid SVD dimensions");
    auto v=Identity(p);
    double largest=0;
    for(auto& col:x){
        Check(col.size()==x.front().size(),"Ragged SVD input");
        for(double u:col)largest=(std::max)(largest,std::abs(Finite(u)));
    }
    Check(largest>0,"No nonconstant variables");
    for(auto& col:x)for(auto& u:col)u/=largest;
    const double eps=std::numeric_limits<double>::epsilon();
    Column norms(p);
    for(int sweep=0;sweep<80;++sweep){
        bool changed=false;
        for(size_t j=0;j<p;++j)norms[j]=Dot(x[j],x[j]);
        for(size_t i=0;i<p;++i){
            poll(.2+.55*(1-1/(1+sweep+double(i)/p)));
            for(size_t j=i+1;j<p;++j){
                auto& a=x[i];auto& b=x[j];
                if((std::min)(norms[i],norms[j])<=eps*eps)continue;
                double d=Dot(a,b);
                if(std::abs(d)<=8*eps*std::sqrt(norms[i])*std::sqrt(norms[j]))continue;
                double t=Tangent(norms[i],norms[j],d),c=1/std::hypot(1.,t),s=c*t;
                for(size_t k=0;k<p;++k)Rotate(v[i][k],v[j][k],c,s);
                for(size_t k=0;k<a.size();++k)Rotate(a[k],b[k],c,s);
                norms[i]=Dot(a,a);norms[j]=Dot(b,b);changed=true;
            }
        }
        if(!changed){
            for(size_t j=0;j<p;++j){
                auto best=std::max_element(norms.begin()+j,norms.end())-norms.begin();
                std::swap(norms[j],norms[best]);std::swap(v[j],v[best]);std::swap(x[j],x[best]);
                auto pivot=std::max_element(v[j].begin(),v[j].end(),[](double a,double b){return std::abs(a)<std::abs(b);});
                double sign=*pivot<0?-1.:1.;
                for(auto& u:v[j])u*=sign;
                for(auto& u:x[j])u=Finite(u*(sign*largest));
            }
            for(auto& r:norms)r=Finite(std::sqrt(r)*largest);
            return {std::move(norms),std::move(v)};
        }
    }
    throw std::invalid_argument("Jacobi SVD did not converge");
}
inline Column Reconstruct(const Matrix& scores,const Matrix& loads,const Column& center,
                          const Column& scale,size_t row,size_t k){
    Check(row<scores.rows&&k&&k<=scores.columns&&k<=loads.columns&&
        center.size()==loads.rows&&scale.size()==loads.rows,"Invalid reconstruction dimensions");
    Column values(center.size());
    for(size_t j=0;j<center.size();++j){
        Sum sum;
        for(size_t l=0;l<k;++l)sum.add(scores.values.at(row*scores.columns+l)*loads.values.at(j*loads.columns+l));
        values[j]=Finite(center[j]+scale[j]*sum.get());
    }
    return values;
}
}
