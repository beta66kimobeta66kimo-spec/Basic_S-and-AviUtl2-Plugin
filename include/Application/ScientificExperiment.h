// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ScientificFields.h"
#include "Application/ScientificDerivation.h"
#include "FieldHistory.h"
#include <sstream>
#include <iomanip>

namespace ScientificData::Calculus {
enum class Experiment { SumTerms, Multiply, Scalar2, Vector2, Scalar3, Vector3, Stream, Volume, Flux, Circulation, Area, Polynomial, Harmonics, Heat, Wave, Poisson };
struct ExperimentSpec {
    Experiment mode{};
    std::array<std::wstring,3> formulas;
    std::wstring options;
    bool terms() const{return mode<=Experiment::Multiply;}
    bool expansion() const{return mode==Experiment::Polynomial||mode==Experiment::Harmonics;}
    int dim() const{return mode==Experiment::Scalar2||mode==Experiment::Vector2?2:3;}
    int components() const{return (mode==Experiment::Vector2||mode==Experiment::Circulation)?2:mode==Experiment::Vector3||(mode==Experiment::Stream||mode==Experiment::Flux||mode==Experiment::Circulation)?3:1;}
};
inline DataModel::TypedDataset experiment(const Application::DatasetRecord& context,const ExperimentSpec& spec,
    std::string output,std::stop_token stop={},Numerical::Cartesian::RunControl* control=nullptr){
    using namespace DataModel;
    poll(stop);
    auto mode=spec.mode;
    const char* names[]={"Series.Sum","Series.Product","Field.Scalar2","Field.Vector2","Field.Scalar3","Field.Vector3","Flow.RK4","Integral.Box","Flux.Box","Circulation.XY","Integral.XY","Expansion.Taylor","Expansion.Fourier","PDE.Heat","PDE.Wave","PDE.Poisson"};
    check(unsigned(mode)<std::size(names),"Unknown experiment");
    std::string recipe=std::string(names[int(mode)])+".v1@"+std::to_string(context.revision)+"/formula/";
    auto append=[&](const std::wstring& s){
        check(s.size()<=256,"Expression too long");
        std::string ascii;
        for(auto c:s){check(c>=32&&c<=126,"Use ASCII formula syntax");ascii+=char(c);}
        recipe+=std::to_string(ascii.size())+":"+ascii;
    };
    for(auto& f:spec.formulas)append(f);
    append(spec.options);
    TypedDataset out;out.sourceId=std::move(output);out.origin=DatasetOrigin::Derived;
    auto column=[&](std::string label){out.columns.push_back({label,label});};
    auto emit=[&](std::vector<double> values){
        DatasetRow row;row.stableId=out.rows.size()+1;
        for(auto v:values)row.cells.push_back(DatasetCell::Finite(finiteValue(v)));
        out.rows.push_back(std::move(row));
    };
    auto f=expression(spec.formulas[0],mode>=Experiment::Heat?3:spec.expansion()?1:spec.terms()?7:15);
    std::wistringstream params(spec.options);params.imbue(std::locale::classic());
    auto read=[&](auto&... args){
        check(bool((params>>...>>args)),"Invalid parameters");
        params>>std::ws;check(params.eof(),"Extra parameters");
    };
    if(mode>=Experiment::Heat){
        using namespace Numerical::Cartesian;
        bool steady=mode==Experiment::Poisson;
        unsigned n,steps;int edge=0;
        double rate=0,dt=0,decay=0,tol=0;
        if(steady)read(n,steps,tol);
        unsigned stride=0,scheme=0,automatic=0;
        if(!steady){
            check(bool(params>>n>>steps>>dt>>rate>>edge),"Expected N steps dt rate boundary");
            if(mode==Experiment::Heat)check(bool(params>>decay),"Expected decay");
            if(!(params>>std::ws).eof())read(stride,scheme,automatic);
            check(scheme<=2&&automatic<=1&&(mode==Experiment::Heat||!scheme)&&
                (!stride||stride<steps),"Check save interval (< steps), scheme or scale");
        }
        check(n>=3&&n<=200&&edge>=0&&edge<=2,"N=3..200, boundary=0..2");
        Grid grid(n,n,Edge(edge));
        auto second=expression(steady?L"0":spec.formulas[1],3);
        Field initial(grid.size()),aux(grid.size());
        auto xy=[&](unsigned i)->Vec{return {(i%n+.5)/n,(i/n+.5)/n,0};};
        for(unsigned i=0;i<grid.size();++i){
            poll(stop);initial[i]=finiteValue(f(xy(i),0));aux[i]=finiteValue(second(xy(i),0));
        }
        Field values;
        double residual=0;
        if(steady){
            auto result=grid.poisson(initial,steps,tol,stop);
            values=std::move(result.values);steps=result.steps;residual=result.residual;
        }
        std::optional<FieldHistory> history;
        if(!steady){
            if(stride)history.emplace(grid.size(),steps,stride,dt);
            values=grid.evolve(mode==Experiment::Heat?Equation::Heat:Equation::Wave,initial,aux,rate,dt,steps,decay,stop,Scheme(scheme),
                [&](unsigned k,const Field& state,unsigned it,double residualNorm){
                    if(control)control->tick(k,steps,stop);
                    if(history)history->observe(k,state,it,residualNorm);
                });
        }
        for(auto label:{"X","Y","Value",steady?"RHS":"Initial",steady?"ResidualL2":mode==Experiment::Heat?"Source":"Velocity",steady?"Iterations":"Time"})column(label);
        if(history)for(size_t j=0;j<history->interior.size();++j){
            column(history->key(j,!automatic));
            std::ostringstream label;label.imbue(std::locale::classic());
            label<<"u(t="<<std::setprecision(17)<<dt*((j+1)*stride)<<")";
            out.columns.back().displayName=label.str();
        }
        for(unsigned i=0;i<grid.size();++i){
            poll(stop);auto p=xy(i);
            std::vector<double> row{p[0],p[1],values[i],initial[i],steady?residual:aux[i],steady?double(steps):steps*dt};
            if(history)for(auto& frame:history->interior)row.push_back(frame[i]);
            emit(std::move(row));
        }
    }else if(spec.expansion()){
        int n;double lo,hi,center;
        read(lo,hi,n,center);
        check(n>=2&&n<=10000&&lo<hi&&std::isfinite(hi-lo),"Expansion requires 2..10000 points");
        std::wistringstream input(spec.formulas[1]);input.imbue(std::locale::classic());
        std::vector<double> coeff;
        while(!(input>>std::ws).eof()){
            double value;check(bool(input>>value),"Enter space-separated coefficients");
            coeff.push_back(finiteValue(value));
        }
        bool harmonic=mode==Experiment::Harmonics;
        check(!coeff.empty()&&(!harmonic||coeff.size()%2==1),"Supply mean then cosine/sine pairs");
        std::vector<std::array<double,2>> ab;
        if(harmonic)for(size_t i=1;i<coeff.size();i+=2)ab.push_back({coeff[i],coeff[i+1]});
        for(auto label:{"X","Approximation","Original","AbsError"})column(label);
        double prev=lo;
        for(int j=0;j<n;j++){
            poll(stop);double x=std::lerp(lo,hi,double(j)/(n-1));
            check(!j||x>prev,"Grid step below precision");prev=x;
            auto s=harmonic?fourier(coeff[0],ab,finiteValue(x-center)):taylor(coeff,center,x);
            double y=s.terms.back().partial,original=f({x,0,0});
            emit({x,y,original,std::abs(y-original)});
        }
    }else if(spec.terms()){
        int limit;double seed,tol,z;
        read(limit,seed,tol,z);check(limit>0&&limit<=100000,"Expected 1..100000 terms");
        finiteValue(z);
        auto result=series([&](size_t i,double prev){return f({double(i),prev,z});},seed,limit,mode==Experiment::Multiply,tol,stop);
        for(auto label:{"n","Partial","Term"})column(label);
        bool compare=!spec.formulas[1].empty();double target=0;
        if(compare){target=expression(spec.formulas[1],4)({0,0,z});column("Reference");column("AbsError");}
        recipe+=!tol?"/finite":result.status==Estimate::SmallUpdates?"/small-updates":"/inconclusive";
        for(size_t i=0;i<result.terms.size();++i){
            poll(stop);auto [term,p]=result.terms[i];std::vector<double> v{double(i),p,term};
            if(compare){v.push_back(target);v.push_back(std::abs(target-p));}
            emit(std::move(v));
        }
    }else{
        int dim=spec.dim(),components=spec.components();
        auto g=expression(components>=2?spec.formulas[1]:L"0");
        auto k=expression(components==3?spec.formulas[2]:L"0");
        double t=0;
        auto field=[&](Vec p)->Vec{return {f(p,t),g(p,t),k(p,t)};};
        if(mode==Experiment::Stream){
            Vec seed;int n;double h;
            read(seed[0],seed[1],seed[2],h,n,t);
            check(n>=1&&n<=100000,"Steps must be 1..100000");
            for(auto label:{"X","Y","Z","Parameter"})column(label);
            auto path=streamline(field,seed,h,n,stop);
            poll(stop);check(path.size()==size_t(n)+1,"Incomplete streamline");
            for(auto& p:path){poll(stop);emit({p[0],p[1],p[2],h*out.rows.size()});}
        }else{
            int n;double lo,hi,h;
            h=1;
            if(mode>=Experiment::Volume)read(lo,hi,n,t);else read(lo,hi,n,h,t);
            check(hi>lo&&h>0&&n>=2&&n<=(mode==Experiment::Volume?125:mode>Experiment::Volume?400:dim==3?32:200),"Grid bounds, step or resolution");
            if(mode>Experiment::Volume){
                // XY patch at z=0 with +z orientation, or an outward oriented closed cube.
                auto compute=[&](size_t count){
                    auto plane=[&](auto fn){return integrate(fn,{lo,lo,0},{hi,hi,0},{count,count,1},2,stop);};
                    if(mode==Experiment::Area)return plane([&](Vec p){return f(p,t);});
                    if(mode==Experiment::Circulation){
                        return integrate([&](Vec p){
                            double q=p[0];
                            return (f({q,lo,0},t)-f({q,hi,0},t))+(g({hi,q,0},t)-g({lo,q,0},t));
                        },{lo,0,0},{hi,0,0},{count,1,1},1,stop);
                    }
                    return plane([&](Vec p){
                        double a=p[0],b=p[1];
                        return (f({hi,a,b},t)-f({lo,a,b},t))+(g({a,hi,b},t)-g({a,lo,b},t))+
                            (k({a,b,hi},t)-k({a,b,lo},t));
                    });
                };
                column("N");column(mode==Experiment::Flux?"OutwardFlux":mode==Experiment::Area?"SurfaceIntegral":"CCW");column("AbsGridChange");
                auto fine=compute(n);emit({double(n),fine,std::abs(fine-compute(n/2))});
            }else if(mode==Experiment::Volume){
                auto box=[&](size_t m){return integrate([&](Vec p){return f(p,t);},{lo,lo,lo},{hi,hi,hi},{m,m,m},3,stop);};
                column("N");column("Midpoint");column("AbsGridChange");
                auto fine=box(n);emit({double(n),fine,std::abs(fine-box(n/2))});
            }else{
                column("X");column("Y");if(dim==3)column("Z");
                std::string axes="xyz";
                if(components==1){
                    column("Value");for(int i=0;i<dim;i++)column("d"+axes.substr(i,1));
                    column("Laplacian");
                }else{
                    column("U");column("V");if(dim==3)column("W");
                    column("Magnitude");column("Divergence");
                    if(dim==3){column("CurlX");column("CurlY");}column("CurlZ");
                }
                for(int i=0;i<dim;i++)for(int j=0;j<dim;j++)column(std::string(components==1?"H":"J")+axes[i]+axes[j]);
                auto coord=[&](int i){return std::lerp(lo,hi,double(i)/(n-1));};
                Vec step{h,h,h};
                for(int iz=0;iz<(dim==2?1:n);iz++)for(int iy=0;iy<n;iy++)for(int ix=0;ix<n;ix++){
                    poll(stop);
                    Vec p{coord(ix),coord(iy),dim==2?0:coord(iz)};
                    std::vector<double> v(p.begin(),p.begin()+dim);
                    Matrix mat{};
                    if(components==1){
                        auto a=jet([&](Vec x){return f(x,t);},p,step,dim);mat=a.hessian;
                        v.push_back(f(p,t));v.insert(v.end(),a.gradient.begin(),a.gradient.begin()+dim);v.push_back(a.laplacian);
                    }else{
                        auto a=flow(field,p,step,dim);mat=a.jacobian;
                        auto w=field(p);v.insert(v.end(),w.begin(),w.begin()+dim);
                        v.push_back(std::hypot(w[0],w[1],w[2]));v.push_back(a.divergence);
                        v.insert(v.end(),a.curl.begin()+(dim==2?2:0),a.curl.end());
                    }
                    for(int i=0;i<dim;i++)v.insert(v.end(),mat[i].begin(),mat[i].begin()+dim);
                    emit(std::move(v));
                }
            }
        }
    }
    poll(stop);out.lineage.push_back({context.id.value,recipe});
    check(out.IsValid(),"Invalid experiment dataset");return out;
}
}
