// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "FunctionExpression.h"
#include <cmath>
#include <numbers>
#include <stop_token>
#include <stdexcept>
#include <algorithm>

namespace ScientificData::Calculus {
using Vec=std::array<double,3>;
using Matrix=std::array<Vec,3>;
inline void check(bool ok,const char* what){if(!ok)throw std::invalid_argument(what);}
inline double finiteValue(double x){check(std::isfinite(x),"Nonfinite numerical result");return x;}
inline void poll(std::stop_token stop){if(stop.stop_requested())throw std::runtime_error("Cancelled");}
inline auto expression(std::wstring_view text,unsigned allowed=15){
    auto parsed=FunctionExpression::ParseBoundExpression(text,true);
    check(parsed.valid,"Invalid field expression");
    if(allowed!=15)for(auto id:FunctionExpression::CollectVariables(parsed.ast))
        check((allowed&(1u<<unsigned(id)))!=0,"Variable unavailable in this formula");
    return [ast=std::move(parsed.ast)](Vec x,double t=0.){
        FunctionExpression::VariableBindings b;
        b.values={x[0],x[1],x[2],t};
        auto r=FunctionExpression::EvaluateExpression(ast,b);
        check(r.valid,"Outside expression domain");return finiteValue(r.value);
    };
}
struct Sum {
    double total{},correction{};
    double add(double a){
        double next=finiteValue(total+a);
        correction+=std::abs(total)>=std::abs(a)?(total-next)+a:(a-next)+total;
        total=next;return finiteValue(total+correction);
    }
};
struct Term {double value,partial;};
enum class Estimate {Finite,SmallUpdates,Inconclusive};
struct Series {std::vector<Term> terms;Estimate status=Estimate::Inconclusive;};
// term(index,previous) uses zero-based indices. A small update is NOT a tail bound.
template<class F> Series series(F term,double seed,size_t limit,bool product=false,double tolerance=0,std::stop_token stop={}){
    check(limit&&limit<=1000000&&finiteValue(tolerance)>=0,"Series budget or tolerance");
    Series out;Sum sum;double prev=finiteValue(seed),p=product?1:0;unsigned quietCount=0;
    for(size_t i=0;i<limit;++i){
        poll(stop);double v=finiteValue(term(i,prev));prev=v;
        double next=product?finiteValue(p*v):sum.add(v);
        check(!product||next!=0||v==0||p==0,"Product underflow");
        double delta=product?std::abs(next-p):std::abs(v);
        out.terms.push_back({v,next});p=next;
        if(tolerance>0){
            quietCount=delta<=tolerance?quietCount+1:0;
            if(quietCount>=8){out.status=Estimate::SmallUpdates;break;}
        }
    }
    if(!tolerance)out.status=Estimate::Finite;
    return out;
}
// Coefficients are derivatives divided by factorial, in ascending powers about center.
inline Series taylor(const std::vector<double>& coefficients,double center,double x){
    double power=1;
    return series([&](size_t i,double){if(i)power*=x-center;return coefficients[i]*power;},0,coefficients.size());
}
inline Series fourier(double mean,const std::vector<std::array<double,2>>& ab,double angle){
    return series([&](size_t i,double){return i?ab[i-1][0]*std::cos(i*angle)+ab[i-1][1]*std::sin(i*angle):mean;},0,ab.size()+1);
}
struct Jet {
    Vec gradient{};Matrix hessian{};double laplacian{};
    double differential(Vec dx)const{
        Sum sum;for(int i=0;i<3;i++)sum.add(gradient[i]*dx[i]);return sum.add(0);
    }
};
// Second order centered finite differences at interior points, Cartesian axes.
template<class F> Jet jet(F&& f,Vec x,Vec step,int dim=3){
    check(dim==2||dim==3,"Dimension");Jet out;
    double center=finiteValue(f(x));
    auto sample=[&](int i,int a,int j=0,int b=0){
        Vec p=x;p[i]+=a*step[i];if(b)p[j]+=b*step[j];
        check(std::isfinite(p[i])&&p[i]!=x[i]&&(!b||(std::isfinite(p[j])&&p[j]!=x[j])),"Unresolved grid step");
        return finiteValue(f(p));
    };
    for(int i=0;i<dim;++i){
        double h=step[i];check(h>0&&finiteValue(h*h)>0,"Invalid step");
        double l=sample(i,-1),r=sample(i,1);
        out.gradient[i]=finiteValue((r-l)/(2*h));
        out.hessian[i][i]=finiteValue(((r-center)+(l-center))/(h*h));
        out.laplacian=finiteValue(out.laplacian+out.hessian[i][i]);
        for(int j=0;j<i;++j)out.hessian[i][j]=out.hessian[j][i]=finiteValue(
            ((sample(i,1,j,1)-sample(i,1,j,-1))-(sample(i,-1,j,1)-sample(i,-1,j,-1)))/h/step[j]/4);
    }
    return out;
}
struct Flow { Matrix jacobian{};Vec curl{};double divergence{}; };
template<class F> Flow flow(F&& field,Vec x,Vec step,int dim=3){
    check(dim==2||dim==3,"Dimension");Flow v;auto& j=v.jacobian;
    for(int i=0;i<dim;++i){
        double h=step[i];Vec a=x,b=x;a[i]-=h;b[i]+=h;
        check(h>0&&a[i]<x[i]&&b[i]>x[i]&&std::isfinite(b[i]-a[i]),"Unresolved grid step");
        auto l=field(a),r=field(b);
        for(int k=0;k<dim;++k)j[k][i]=finiteValue((r[k]-l[k])/(b[i]-a[i]));
        v.divergence=finiteValue(v.divergence+j[i][i]);
    }
    v.curl={finiteValue(j[2][1]-j[1][2]),finiteValue(j[0][2]-j[2][0]),finiteValue(j[1][0]-j[0][1])};
    return v;
}
// Midpoint quadrature over a parameter box. Integrand supplies metric or oriented flux.
template<class F> double integrate(F&& f,Vec lo,Vec hi,std::array<size_t,3> n,int dim,std::stop_token stop={}){
    check(dim>=1&&dim<=3,"Dimension");size_t count=1;Vec h{};double volume=1;
    for(int i=0;i<dim;++i){
        check(n[i]&&n[i]<=2000000/count&&hi[i]>lo[i],"Integration budget or bounds");
        count*=n[i];h[i]=finiteValue((hi[i]-lo[i])/n[i]);volume=finiteValue(volume*h[i]);
        check(volume>0,"Cell measure underflow");
    }
    Sum sum;
    for(size_t i=0;i<count;++i){
        poll(stop);Vec p=lo;size_t k=i;
        for(int j=0;j<dim;++j){p[j]+=(k%n[j]+.5)*h[j];k/=n[j];}
        sum.add(f(p)*volume);
    }
    return sum.add(0);
}
}
