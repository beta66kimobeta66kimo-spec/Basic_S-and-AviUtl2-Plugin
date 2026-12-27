// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <stop_token>
#include <numeric>
#include <array>
#include <functional>

namespace Numerical::Cartesian {
using Field=std::vector<double>;
enum class Edge { FixedZero, Insulated, Periodic };
enum class Scheme { Explicit, BackwardEuler, CrankNicolson };
using Observer=std::function<void(unsigned,const Field&,unsigned,double)>;
enum class Equation { Heat, Wave, Poisson };
inline void require(bool pass,const char* why){if(!pass)throw std::invalid_argument(why);}
inline double checked(double x){require(std::isfinite(x),"Nonfinite field or solver overflow");return x;}
inline void cancel(std::stop_token s){if(s.stop_requested())throw std::runtime_error("Cancelled");}

// Cell centres, unit square or interval. K = -discrete Laplacian.
// Zero Dirichlet uses odd reflection through the boundary face.
// alpha*u + beta*du/dn = value, outward derivative, faces -X,+X,-Y,+Y,-Z,+Z.
struct Face {double alpha=1,beta=0,value=0;bool periodic=false;};
using Faces=std::array<Face,6>;
inline Faces uniformFaces(Edge e){
    require(e==Edge::FixedZero||e==Edge::Insulated||e==Edge::Periodic,"Invalid boundary");
    Faces faces;
    if(e!=Edge::FixedZero)faces.fill({0,1,0,e==Edge::Periodic});
    return faces;
}
class Grid {
    std::vector<unsigned> row,col;
    Field a;
    Field lift;
    bool anchored=false;
public:
    const unsigned nx,ny,nz;
    Grid(unsigned x,unsigned y,Edge e,unsigned z=1):Grid(x,y,uniformFaces(e),z){}
    Grid(unsigned x,unsigned y,const Faces& faces,unsigned z=1):nx(x),ny(y),nz(z){
        require(z&&z!=2&&z<=100000&&(z==1||y>=3)&&size_t(x)*y<=250000/z,"3D grid budget");
        require(x>=3&&x<=100000&&y>=1&&y!=2&&y<=100000&&size_t(x)*y<=250000,"Grid requires 3+ cells per active axis, max 250000 cells");
        lift.resize(size());
        for(unsigned i=0;i<(z>1?6u:y>1?4u:2u);++i){
            auto b=faces[i];
            require(b.periodic==faces[i^1].periodic,"Periodic faces must be paired");
            if(b.periodic){require(b.value==0,"Periodic boundary cannot prescribe flux");continue;}
            require(checked(b.alpha)>=0&&checked(b.beta)>=0&&checked(b.alpha+b.beta)>0,"Invalid Robin coefficients");
            checked(b.value);anchored|=b.alpha>0;
        }
        row.reserve(size()+1);col.reserve(7*size());a.reserve(7*size());
        for(unsigned i=0;i<size();++i){
            row.push_back(unsigned(a.size()));
            double diagonal=0;
            auto axis=[&](unsigned n,unsigned stride,unsigned face){
                const double w=double(n)*n;
                for(int direction:{-1,1}){
                    const int j=int(i/stride%n)+direction;
                    if(j<0||j>=int(n)){
                        auto b=faces[face+(direction>0)];
                        if(!b.periodic){
                            double denom=checked(.5*b.alpha+n*b.beta);
                            require(denom>0,"Degenerate face");
                            diagonal+=checked(w*(b.alpha/denom));
                            lift[i]=checked(lift[i]+w*(b.value/denom));
                            continue;
                        }
                    }
                    diagonal+=w;
                    col.push_back(i-(i/stride%n)*stride+unsigned((j+int(n))%int(n))*stride);
                    a.push_back(-w);
                }
            };
            axis(x,1,0);if(y>1)axis(y,x,2);if(z>1)axis(z,x*y,4);
            col.push_back(i);a.push_back(diagonal);
        }
        row.push_back(unsigned(a.size()));
    }
    unsigned size()const{return nx*ny*nz;}
    void apply(const Field& u,Field& out)const{
        require(u.size()==size()&& &u!=&out,"Invalid sparse product");
        out.resize(size());
        for(unsigned i=0;i<size();++i){
            double v=0;
            for(unsigned j=row[i];j<row[i+1];++j)v+=a[j]*u[col[j]];
            out[i]=checked(v);
        }
    }
    struct Result {Field values;unsigned steps;double residual;};
    // Solve Laplacian(u)=f. Only K with a fixed face is positive definite.
    Result poisson(const Field& f,unsigned limit,double tol,std::stop_token stop={})const{
        require(anchored,"Periodic/Neumann Poisson requires compatibility and a gauge");
        require(f.size()==size(),"Wrong RHS size");
        Field rhs=f;
        for(unsigned i=0;i<size();++i)rhs[i]=checked(rhs[i]-lift[i]);
        return shifted(rhs,limit,tol,stop,0.,1.);
    }
private:
    // Solve (mass I + stiffness K) u = -f. Positive mass removes the null space.
    Result shifted(const Field& f,unsigned limit,double tol,std::stop_token stop,double mass,double stiffness)const{
        auto product=[&](const Field& x,Field& out){
            apply(x,out);
            for(unsigned i=0;i<size();++i)out[i]=checked(mass*x[i]+stiffness*out[i]);
        };
        require(f.size()==size()&&limit&&limit<=100000000/size()&&tol>=1e-14&&tol<1,"Invalid CG budget or tolerance");
        cancel(stop);
        Field u(size()),r=f,p,q;
        for(auto& v:r)v=-checked(v);
        p=r;
        auto dot=[](const Field& x,const Field& y){return checked(std::inner_product(x.begin(),x.end(),y.begin(),0.));};
        double rr=dot(r,r),initial=std::sqrt(rr);
        if(initial==0){
            require(std::all_of(f.begin(),f.end(),[](double x){return x==0;}),"Residual underflow");
            return {std::move(u),0,0};
        }
        for(unsigned k=1;k<=limit;++k){
            cancel(stop);product(p,q);
            double curvature=dot(p,q);require(curvature>0,"Nonpositive CG curvature");
            double alpha=checked(rr/curvature);
            for(unsigned i=0;i<size();++i){u[i]=checked(u[i]+alpha*p[i]);r[i]-=alpha*q[i];}
            double next=dot(r,r);
            if(std::sqrt(next)<=tol*initial){
                product(u,q);double norm=0;
                for(unsigned i=0;i<size();++i)norm=std::hypot(norm,q[i]+f[i]);
                require(norm<=tol*initial,"True residual above tolerance");
                return {std::move(u),k,norm};
            }
            for(unsigned i=0;i<size();++i)p[i]=r[i]+next/rr*p[i];
            rr=next;
        }
        throw std::runtime_error("CG iteration limit reached");
    }
public:
    // Conservative two-state reversible exchange A <-> B with diffusion.
    // Insulated/periodic faces only. The outgoing coefficient bounds ensure
    // nonnegative weights at every explicit update for nonnegative data.
    std::array<Field,2> exchange(std::array<Field,2> u,std::array<double,2> diffusion,
        std::array<double,2> transfer,double dt,unsigned steps,std::stop_token stop={})const{
        require(!anchored&&std::all_of(lift.begin(),lift.end(),[](double x){return x==0;}),
                "Exchange requires periodic or zero-flux boundaries");
        require(checked(dt)>0&&steps&&steps<=50000000/size(),"Invalid exchange budget");
        double inv=double(nx)*nx+(ny==1?0:double(ny)*ny)+(nz==1?0:double(nz)*nz);
        for(int j=0;j<2;++j){
            require(u[j].size()==size()&&checked(diffusion[j])>=0&&checked(transfer[j])>=0&&
                dt*(2*inv*diffusion[j]+transfer[j])<=1,"Unstable exchange or incompatible field");
            for(double x:u[j])require(checked(x)>=0,"Negative initial concentration");
        }
        Field a0,a1;
        for(unsigned k=0;k<steps;++k){
            cancel(stop);apply(u[0],a0);apply(u[1],a1);
            for(unsigned i=0;i<size();++i){
                double flux=transfer[0]*u[0][i]-transfer[1]*u[1][i];
                u[0][i]=checked(u[0][i]-dt*(diffusion[0]*a0[i]+flux));
                u[1][i]=checked(u[1][i]-dt*(diffusion[1]*a1[i]-flux));
                require(u[0][i]>=0&&u[1][i]>=0,"Negative exchange state");
            }
        }
        return u;
    }
    // u_t = D Lap(u) - decay*u + source, or u_tt = c^2 Lap(u).
    // extra is a fixed source for heat and initial velocity for waves.
    Field evolve(Equation eq,Field u,const Field& extra,double rate,double dt,unsigned steps,
                 double decay=0,std::stop_token stop={},Scheme scheme=Scheme::Explicit,
                 Observer observe={})const{
        require(eq==Equation::Wave||eq==Equation::Heat,"Invalid evolution");
        require(steps&&steps<=100000000/size()&&u.size()==size()&&extra.size()==size(),"Invalid field dimensions or step budget");
        require(checked(rate)>0&&checked(dt)>0&&checked(decay)>=0&&checked(dt*steps)>0,"Invalid time or coefficient");
        bool wave=eq==Equation::Wave;
        double scale=checked(rate*dt);
        if(wave)scale=checked(scale*scale);
        double inv=double(nx)*nx+(ny==1?0:double(ny)*ny)+(nz==1?0:double(nz)*nz);
        if(observe)observe(0,u,0,0);
        if(scheme!=Scheme::Explicit){
            require(!wave&&scale>0&&(scheme==Scheme::BackwardEuler||scheme==Scheme::CrankNicolson),"Invalid implicit scheme");
            const double theta=scheme==Scheme::BackwardEuler?1.:.5;
            const double mass=checked(1+theta*dt*decay);
            Field rhs(size()),q;
            unsigned remaining=100000000/size();
            for(unsigned k=1;k<=steps;++k){
                cancel(stop);
                if(theta!=1.)apply(u,q);
                for(unsigned i=0;i<size();++i){
                    double v=u[i]+dt*extra[i]+scale*lift[i];
                    if(theta!=1.)v-=.5*(scale*q[i]+dt*decay*u[i]);
                    rhs[i]=-checked(v);
                }
                auto r=shifted(rhs,(std::min)(remaining,2000u),1e-10,stop,mass,theta*scale);
                remaining-=r.steps;
                u=std::move(r.values);
                if(observe)observe(k,u,r.steps,r.residual);
            }
            return u;
        }
        require(scale>0&&(wave?(decay==0&&scale*inv<1):(2*scale*inv+dt*decay<=1)),
                "Unstable step or underflow. Reduce dt");
        Field previous(size()),next(size()),q;
        for(unsigned k=0;k<steps;++k){
            cancel(stop);apply(u,q);
            for(unsigned i=0;i<size();++i){
                q[i]=checked(q[i]-lift[i]);
                if(wave)next[i]=checked(k?2*u[i]-previous[i]-scale*q[i]:u[i]+dt*extra[i]-0.5*scale*q[i]);
                else next[i]=checked((1-dt*decay)*u[i]-scale*q[i]+dt*extra[i]);
            }
            previous.swap(u);u.swap(next);
            if(observe)observe(k+1,u,0,0);
        }
        return u;
    }
};
}
