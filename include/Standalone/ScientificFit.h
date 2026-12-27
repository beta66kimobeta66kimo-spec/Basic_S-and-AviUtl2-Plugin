// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Standalone/ScientificScene.h"
#include "MultivariateMatrix.h"

namespace Scientific3D {
namespace MV=Statistics::Multivariate;
using Statistics::Design::Column;
struct SpatialSummary {
    Point mean{},sd{},minimum{},maximum{};
    Statistics::Matrix covariance{},correlation{};
    MV::Spectrum axes,whitening;
    size_t n{},excluded{};
    bool mixed{},distanceOK{};
    double distance(Point x,Point y,bool standardized)const{
        Point v{};
        for(int i=0;i<3;++i){
            MV::Check(!standardized||sd[i]>0,"Constant axis");
            v[i]=MV::Finite((x[i]-y[i])/(standardized?sd[i]:1));
        }
        return MV::Finite(std::hypot(v[0],v[1],v[2]));
    }
    // Geometric TLS requires a unique least-variance direction in
    // commensurate units. Reject lines, coincident points and tied normals.
    Point normal()const{
        MV::Check(!mixed,"Orthogonal fit requires known, matching units");
        std::array<int,3> order{0,1,2};
        auto& w=axes.values;
        std::sort(order.begin(),order.end(),[&](int i,int j){return w[i]<w[j];});
        MV::Check(w[order[1]]-w[order[0]]>1e-10*w[order[2]],"No unique normal");
        auto& v=axes.vectors[order[0]];
        return {v[0],v[1],v[2]};
    }
    double orthogonal(Point x)const{
        auto v=normal();
        MV::Sum t;
        for(int i=0;i<3;++i)t.add((x[i]-mean[i])*v[i]);
        return t.get();
    }
    double mahalanobis(Point x)const{
        MV::Check(distanceOK,"Singular or ill-conditioned covariance");
        double d=0;
        for(int i=0;i<3;++i){
            MV::Sum t;
            for(int j=0;j<3;++j)t.add(whitening.vectors[i][j]*((x[j]-mean[j])/sd[j]));
            d=std::hypot(d,t.get()/std::sqrt(whitening.values[i]));
        }
        return MV::Finite(d);
    }
};
struct SpatialFit {
    SpatialSummary stats;
    SurfaceModel model;
    std::vector<uint64_t> rows;
    Column observed,fitted,residual,standardized;
    double rmse{},r2=NAN,adjusted=NAN;
    double minFit{},maxFit{},maxError{};
    double predict(double x,double y)const{
        auto& b=model.beta;
        double r=std::fma(x,b[1],std::fma(y,b[2],b[0]));
        if(model.kind==2)r=std::fma(x,std::fma(x,b[3],y*b[4]),std::fma(y,y*b[5],r));
        return MV::Finite(r);
    }
};
inline SpatialFit AnalyzeXYZ(const DataModel::TypedDataset& d,const std::array<std::string,3>& ids,
                            SurfaceModel model,bool restore=false,std::stop_token stop={}){
    using MV::Check;
    using MV::Finite;
    auto poll=[&](double=0){if(stop.stop_requested())throw std::runtime_error("cancel");};
    Check(d.rows.size()<=limit,"XYZ row budget");
    auto sample=MV::Prepare(d,{ids.begin(),ids.end()},Statistics::Missing::Exclude,false,poll);
    SpatialFit f;
    f.rows=std::move(sample.ids);
    auto& s=f.stats;
    size_t n=s.n=f.rows.size();
    s.excluded=d.rows.size()-n;
    size_t col[3];
    for(int j=0;j<3;++j){
        col[j]=std::find_if(d.columns.begin(),d.columns.end(),[&](auto& c){return c.id==ids[j];})-d.columns.begin();
        auto& u=d.columns[col[j]].unit;
        if(!u||u->empty()||u!=d.columns[col[0]].unit)s.mixed=true;
        s.mean[j]=sample.center[j];
        auto bounds=std::minmax_element(sample.x[j].begin(),sample.x[j].end());
        s.minimum[j]=Finite(*bounds.first+s.mean[j]);s.maximum[j]=Finite(*bounds.second+s.mean[j]);
    }
    s.covariance=MV::Cross(sample.x,sample.x,n-1);
    s.axes=MV::Symmetric(s.covariance);
    s.correlation=s.covariance;
    bool full=n>=4;
    for(int j=0;j<3;++j){
        s.sd[j]=std::sqrt(s.covariance.values[j*4]);
        if(!s.sd[j]){
            Check(s.minimum[j]==s.maximum[j],"Covariance underflow");
            full=false;
        }
    }
    for(int i=0;i<3;++i)for(int j=i;j<3;++j){
        double r=s.sd[i]&&s.sd[j]?s.covariance.values[i*3+j]/s.sd[i]/s.sd[j]:NAN;
        s.correlation.values[i*3+j]=s.correlation.values[j*3+i]=r;
    }
    if(full){
        s.whitening=MV::Symmetric(s.correlation);
        auto [lo,hi]=std::minmax_element(s.whitening.values.begin(),s.whitening.values.end());
        s.distanceOK=*lo>1e-10 * (*hi);
    }
    if(!model.kind)return f;
    size_t p=model.kind==1?3:6;
    Check(n>p&&model.kind<=2,"Insufficient residual degrees of freedom");
    Check(!restore||(model.valid()&&model.count==n),"Stale model");
    sample.x.clear();
    Statistics::Design::Columns X(p,Column(n,1));
    f.observed.reserve(n);
    size_t i=0;
    for(size_t k=0;k<d.rows.size();++k){
        if(!(k%1024))poll();
        auto& row=d.rows[k];
        if(i==n||row.stableId!=f.rows[i])continue;
        auto get=[&](int j){return DataModel::ExactNumericProjection(row.cells[col[j]]).value();};
        double x=X[1][i]=get(0),y=X[2][i]=get(1);
        if(p==6){X[3][i]=Finite(x*x);X[4][i]=Finite(x*y);X[5][i]=Finite(y*y);}
        f.observed.push_back(get(2));++i;
    }
    Check(i==n,"Row identity mismatch");
    // Unit-norm, pivoted Householder QR. On reopen only rebuild the
    // design basis for leverage. Never re-estimate stored coefficients.
    Statistics::Design::PivotQR qr(std::move(X),poll);
    if(!restore){
        auto beta=qr.coefficients(f.observed);
        std::copy(beta.begin(),beta.end(),model.beta.begin());
        model.count=n;model.condition=qr.conditionR1();
    }
    f.model=model;
    MV::Sum ss;
    Column row(p,1);
    i=0;
    for(size_t k=0;k<d.rows.size();++k){
        if(!(k%1024))poll();
        auto& r=d.rows[k];
        if(i==n||r.stableId!=f.rows[i])continue;
        double x=row[1]=DataModel::ExactNumericProjection(r.cells[col[0]]).value();
        double y=row[2]=DataModel::ExactNumericProjection(r.cells[col[1]]).value();
        if(p==6){row[3]=x*x;row[4]=x*y;row[5]=y*y;}
        auto q=qr.coordinates(row);
        f.standardized.push_back(1-MV::Dot(q,q));
        double z=f.predict(x,y),e=Finite(f.observed[i++]-z);
        f.minFit=i==1?z:(std::min)(z,f.minFit);
        f.maxFit=i==1?z:(std::max)(z,f.maxFit);
        f.maxError=(std::max)(std::abs(e),f.maxError);
        f.fitted.push_back(z);f.residual.push_back(e);ss.add(e*e);
    }
    double sse=ss.get(),sigma=std::sqrt(sse/(n-p));
    if(restore)Check(std::abs(model.sse-sse)<=1e-9*(std::max)(sse,model.sse),"Stored residual mismatch");
    else{
        f.model.sse=sse;
        auto factors=qr.standardFactors();
        for(size_t j=0;j<p;++j)f.model.se[j]=Finite(sigma*factors[j]);
    }
    Check(f.model.valid(),"Invalid spatial model");
    f.rmse=std::sqrt(sse/n);
    if(s.sd[2]){
        f.r2=Finite(1-sse/(n-1)/s.covariance.values[8]);
        f.adjusted=Finite(1-(1-f.r2)*(n-1)/(n-p));
    }
    for(size_t j=0;j<n;++j){
        auto& h=f.standardized[j];
        double floor=64*std::numeric_limits<double>::epsilon()*(std::max)(std::abs(s.maximum[2]),std::abs(s.minimum[2]));
        h=h>1e-12&&sigma>floor?f.residual[j]/sigma/std::sqrt(h):NAN;
    }
    return f;
}
}

namespace Scientific3D {
inline void Overlay(Scene& s,unsigned resolution,bool ellipsoid=false,bool show=true){
    s.overlay.clear();
    auto& f=*s.analysis;
    const auto& a=f.stats;
    auto line=[&](Point from,Point to,float kind){
        double start=0,end=1;
        for(int j=0;j<3;++j){
            auto diff=MV::Finite(to[j]-from[j]);
            if(!diff){if(from[j]<s.low[j]||from[j]>s.high[j])return;continue;}
            auto l=(s.low[j]-from[j])/diff,h=(s.high[j]-from[j])/diff;
            start=(std::max)(start,(std::min)(l,h));end=(std::min)(end,(std::max)(l,h));
        }
        if(start>=end)return;
        for(double t:{start,end}){
            auto axis=[&](int j){
                return Position(std::clamp(std::lerp(from[j],to[j],t),s.low[j],s.high[j]),
                    s.low[j],s.high[j],s.applied.axes[j].log);
            };
            s.overlay.push_back({axis(0),axis(1),axis(2),kind});
        }
    };
    if(ellipsoid){
        MV::Check(a.distanceOK,"Degenerate ellipsoid");
        auto xyz=[&](Point u){
            Point p=a.mean;
            for(int k=0;k<3;k++)for(int j=0;j<3;j++)
                p[j]+=std::sqrt(a.axes.values[k])*a.axes.vectors[k][j]*u[k];
            return p;
        };
        for(int k=0;k<3;k++){Point u{};u[k]=1;line(a.mean,xyz(u),float(3+k));}
        for(int i=1;i<12;i++){
            double h=std::numbers::pi*i/12;
            auto ring=[&](int j){
                double t=std::numbers::pi*j/32;
                return xyz({std::sin(h)*std::cos(t),std::sin(h)*std::sin(t),std::cos(h)});
            };
            for(int j=0;j<64;++j)line(ring(j),ring(j+1),4);
        }
    }
    if(!f.model.kind)return;
    MV::Check(resolution>=2&&resolution<=128,"Fit mesh budget");
    auto node=[&](unsigned i,unsigned j){
        double x=std::lerp(a.minimum[0],a.maximum[0],double(i)/(resolution-1));
        double y=std::lerp(a.minimum[1],a.maximum[1],double(j)/(resolution-1));
        return Point{x,y,f.predict(x,y)};
    };
    for(unsigned i=0;i<resolution;i++)for(unsigned j=1;j<resolution;j++){
        line(node(i,j-1),node(i,j),4);
        line(node(j-1,i),node(j,i),4);
    }
    if(show){
        size_t stride=(s.values.size()+4999)/5000;
        for(size_t i=0;i<s.values.size();i+=stride){
            auto p=s.values[i];double z=f.predict(p[0],p[1]);
            line(p,{p[0],p[1],z},p[2]>z?3:5);
        }
    }
}
}
