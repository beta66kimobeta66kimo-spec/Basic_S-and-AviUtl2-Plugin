#include "ProbabilityModel.h"
#include "DatasetInspection.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace Probability {
using Continuous=Statistics::DistributionParameters;
using Kind=Statistics::DistributionKind;
namespace {
constexpr double inf=std::numeric_limits<double>::infinity();
void require(bool ok,const char* reason){
    if(!ok) throw std::invalid_argument(reason);
}
double checked(double x){
    if(!std::isfinite(x)) throw std::overflow_error("Nonfinite arithmetic");
    return x;
}
double result(const Statistics::ProbabilityResult& r){
    if(!r.valid || std::isnan(r.value)) throw std::domain_error(r.diagnostic);
    return r.value;
}
struct Sum {
    double value=0, correction=0;
    void add(double term){
        double next=checked(value+term);
        correction+=std::abs(value)>=std::abs(term)?(value-next)+term:(term-next)+value;
        value=next;
    }
    double get() const { return checked(value+correction); }
};
}
Summary Weighted(const std::vector<double>& x,Weight kind,const std::vector<double>& w,bool normalize){
    const bool equal=kind==Weight::Equal, prob=kind==Weight::Probability;
    require(!x.empty() && (equal?w.empty():w.size()==x.size()),"Weight dimension mismatch");
    require(!normalize || prob,"Normalization applies only to probabilities");
    Sum total;
    for(double a:w){
        require(std::isfinite(a)&&a>=0 && (!prob||a<=1),"Illegal weight");
        if(kind==Weight::Frequency) require(a==std::floor(a)&&a<=0x1p53,"Expected exact frequencies");
        total.add(a);
    }
    double n=equal?double(x.size()):total.get();
    require(n>0 && (!prob||normalize||std::abs(n-1)<=1e-14),"Invalid weight total");
    Sum mean,variance;
    auto factor=[&](size_t i){return (equal?1:w[i])/(prob&&!normalize?1:n);};
    for(size_t i=0;i<x.size();++i) mean.add(checked(x[i])*factor(i));
    Summary out{mean.get(),{},n,normalize};
    if(prob){
        for(size_t i=0;i<x.size();++i) if(w[i]>0){
            double d=x[i]-out.mean;
            variance.add(factor(i)*d*d);
        }
        out.probabilityVariance=variance.get();
    }
    return out;
}

Model::Model(Law spec):law(spec){
    auto finiteMass=[&](unsigned lo,unsigned hi,auto ratio){
        require(hi-lo<=100000,"Finite support budget exceeded");
        offset=lo;
        mass.push_back(0);
        for(unsigned i=lo;i<hi;++i)mass.push_back(mass.back()+std::log(ratio(i)));
        double peak=*std::max_element(mass.begin(),mass.end());
        Sum sum;
        for(auto& m:mass){m=std::exp(m-peak);sum.add(m);}
        for(auto& m:mass)m/=sum.get();
        prefix.resize(mass.size());suffix.resize(mass.size());
        Sum left,right;
        for(size_t i=0;i<mass.size();++i){
            size_t j=mass.size()-1-i;
            left.add(mass[i]);right.add(mass[j]);
            prefix[i]=left.get();suffix[j]=right.get();
        }
        prefix.back()=suffix.front()=1;
    };
    if(auto s=std::get_if<Continuous>(&law)){
        std::string why;
        if(!Statistics::ValidateDistribution(*s,why))throw std::invalid_argument(why);
    }else if(auto u=std::get_if<Uniform>(&law)){
        require(u->low<u->high&&std::isfinite(u->high-u->low),"Invalid uniform limits");
    }else if(auto e=std::get_if<Exponential>(&law)){
        require(e->rate>0&&std::isfinite(e->rate),"Invalid rate");
    }else if(auto g=std::get_if<Geometric>(&law)){
        require(g->p>0&&g->p<=1,"Invalid success probability");
    }else if(auto p=std::get_if<Poisson>(&law)){
        require(p->rate>=0&&p->rate<=100,"Supported Poisson rate is 0..100");
    }else if(auto h=std::get_if<Hypergeometric>(&law)){
        unsigned N=h->population,K=h->successes,n=h->draws;
        require(N>0&&K<=N&&n<=N,"Invalid urn");
        finiteMass(n>N-K?n-(N-K):0,std::min(K,n),[=](double i){
            return (K-i)*(n-i)/((i+1)*(double(N-K)-n+i+1));
        });
    }else{
        auto b=std::get_if<Binomial>(&law);
        unsigned n=b?b->trials:1;
        double p=b?b->p:std::get<Bernoulli>(law).p;
        require(p>=0&&p<=1,"Invalid probability");
        finiteMass(p==1?n:0,p==0?0:n,[=](double i){return (n-i)/(i+1)*p/(1-p);});
    }
}
bool Model::discrete() const {
    return !mass.empty()||std::holds_alternative<Poisson>(law)||std::holds_alternative<Geometric>(law);
}
double Model::pmf(double x) const {
    require(discrete()&&!std::isnan(x),"PMF requires discrete law and valid x");
    if(x<offset||!std::isfinite(x)||x!=std::floor(x))return 0;
    if(!mass.empty())return x-offset<mass.size()?mass[size_t(x-offset)]:0;
    if(auto g=std::get_if<Geometric>(&law))return x==0?g->p:g->p*std::exp(x*std::log1p(-g->p));
    double r=std::get<Poisson>(law).rate;
    if(!r||x>2000)return x==0?1:0;
    return std::exp(x*std::log(r)-r-std::lgamma(x+1));
}
double Model::pdf(double x) const {
    require(!discrete()&&!std::isnan(x),"PDF requires continuous law and valid x");
    if(!std::isfinite(x))return 0;
    if(auto u=std::get_if<Uniform>(&law))return x<u->low||x>u->high?0:1/(u->high-u->low);
    if(auto e=std::get_if<Exponential>(&law))return x<0?0:e->rate*std::exp(-e->rate*x);
    return result(Statistics::ProbabilityDensity(std::get<Continuous>(law),x));
}
double Model::tail(double x,bool upper) const {
    require(!std::isnan(x),"Undefined argument");
    if(std::isinf(x))return (x<0)==upper;
    if(auto s=std::get_if<Continuous>(&law))
        return result(upper?Statistics::SurvivalProbability(*s,x):Statistics::CumulativeProbability(*s,x));
    if(auto u=std::get_if<Uniform>(&law))
        return std::clamp((upper?u->high-x:x-u->low)/(u->high-u->low),0.,1.);
    if(x<offset)return upper;
    if(!mass.empty()){
        if(x-offset>=mass.size()-1)return !upper;
        size_t i=size_t(x-offset);
        return std::min(1.,upper?suffix[i+1]:prefix[i]);
    }
    if(auto p=std::get_if<Poisson>(&law)){
        if(x>2000||!p->rate)return !upper;
        Continuous chi{Kind::ChiSquare};
        chi.degreesOfFreedom=2*(std::floor(x)+1);
        return result(upper?Statistics::CumulativeProbability(chi,2*p->rate):
                            Statistics::SurvivalProbability(chi,2*p->rate));
    }
    auto g=std::get_if<Geometric>(&law);
    double logS=g?(std::floor(x)+1)*std::log1p(-g->p):-std::get<Exponential>(law).rate*x;
    return upper?std::exp(logS):-std::expm1(logS);
}
double Model::quantile(double p) const {
    require(p>=0&&p<=1,"Invalid quantile");
    if(auto s=std::get_if<Continuous>(&law)){
        if(p==1)return inf;
        if(!p)return s->kind==Kind::Normal||s->kind==Kind::StudentT?-inf:0;
        return result(Statistics::Quantile(*s,p));
    }
    if(auto u=std::get_if<Uniform>(&law))return std::lerp(u->low,u->high,p);
    if(auto e=std::get_if<Exponential>(&law))return -std::log1p(-p)/e->rate;
    if(!mass.empty()){
        if(p==1)return double(offset)+mass.size()-1;
        if(p>.5){
            size_t i=std::upper_bound(suffix.rbegin(),suffix.rend(),1-p)-suffix.rbegin();
            return double(offset)+(mass.size()-1-i);
        }
        return double(offset)+(std::lower_bound(prefix.begin(),prefix.end(),p)-prefix.begin());
    }
    if((std::holds_alternative<Poisson>(law)&&!std::get<Poisson>(law).rate)||
       (std::holds_alternative<Geometric>(law)&&std::get<Geometric>(law).p==1))return 0;
    if(p==1)return inf;
    double lo=-1,hi=1;
    auto below=[&](double x){return p>.5?survival(x)>1-p:cdf(x)<p;};
    while(below(hi)){
        if(hi>=0x1p53)throw std::overflow_error("Inexact integer quantile");
        hi*=2;
    }
    while(hi-lo>1){
        double mid=std::floor(std::midpoint(lo,hi));
        if(below(mid))lo=mid;else hi=mid;
    }
    return hi;
}
double Model::sample(std::mt19937_64& generator) const {
    return checked(quantile((double(generator()>>12)+.5)*0x1p-52));
}
Moments Model::moments() const {
    auto pair=[](double m,double v)->Moments{return {checked(m),checked(v)};};
    if(auto s=std::get_if<Continuous>(&law)){
        double d=s->degreesOfFreedom;
        switch(s->kind){
        case Kind::Normal:return pair(s->location,s->scale*s->scale);
        case Kind::ChiSquare:return pair(d,2*d);
        case Kind::StudentT:
            if(d<=1)return {};
            if(d<=2)return {0,{}};
            return pair(0,d/(d-2));
        case Kind::FisherF:{
            double a=s->numeratorDegreesOfFreedom,b=s->denominatorDegreesOfFreedom;
            if(b<=2)return {};
            double m=b/(b-2);
            if(b<=4)return {m,{}};
            return pair(m,2*m*m*(1+(b-2)/a)/(b-4));
        }}
    }
    if(auto u=std::get_if<Uniform>(&law)){
        double width=u->high-u->low;
        return pair(std::midpoint(u->low,u->high),width/12*width);
    }
    if(auto e=std::get_if<Exponential>(&law))return pair(1/e->rate,1/e->rate/e->rate);
    if(auto p=std::get_if<Poisson>(&law))return pair(p->rate,p->rate);
    if(auto g=std::get_if<Geometric>(&law))return pair((1-g->p)/g->p,(1-g->p)/g->p/g->p);
    std::vector<double> x(mass.size());
    std::iota(x.begin(),x.end(),double(offset));
    auto m=Weighted(x,Weight::Probability,mass);
    return {m.mean,m.probabilityVariance};
}

Bound Bind(const Statistics::Input& input,const Binding& b,std::stop_token stop){
    const auto& v=b.variable;
    require(input.Id()==b.dataset && input.Revision()==b.revision,"Stale binding");
    require(!v.id.empty() && v.role==Role::Quantitative && v.entity==Entity::RandomVariable &&
            v.nature!=Nature::Mixed && v.nature!=Nature::NotApplicable,"Unsupported variable");
    require(!v.lower||!v.upper||*v.lower<=*v.upper,"Reversed domain");
    const auto& d=input.Dataset();
    auto index=[&](const std::string& id){
        for(size_t i=0;i<d.columns.size();++i)
            if(d.columns[i].id==id && DataModel::IsMeasureCandidate(d.columns[i]))return i;
        throw std::invalid_argument("Expected numeric column");
    };
    auto col=index(b.column);
    Bound out{b};
    require(!b.normalize||b.mode==Mode::Explicit,"Unexpected normalization");
    require(b.specified.has_value()==(b.mode==Mode::Theoretical),"Unexpected or missing law");
    if(b.specified){
        out.model.emplace(*b.specified);
        require(v.nature==Nature::Unknown||out.model->discrete()==(v.nature==Nature::Discrete),"Law mismatch");
        return out;
    }
    bool weighted=b.mode==Mode::Frequency||b.mode==Mode::Explicit;
    auto weight=weighted?index(b.weightColumn):col;
    std::vector<double> x,w;
    require(d.rows.size()<=1000000,"Binding budget exceeded");
    for(const auto& row:d.rows){
        if(stop.stop_requested())throw std::runtime_error("Binding cancelled");
        auto read=[&](size_t i)->std::optional<double>{
            const auto& cell=row.cells.at(i);
            if(cell.status==DataModel::DatasetCellStatus::Missing && b.missing==Statistics::Missing::Exclude)return {};
            auto a=DataModel::ExactNumericProjection(cell);
            require(a&&std::isfinite(*a),"Invalid or inexact observation");
            return a;
        };
        auto a=read(col),z=weighted?read(weight):std::optional<double>(1);
        if(!a||!z){++out.excluded;continue;}
        require((!v.lower||*a>=*v.lower)&&(!v.upper||*a<=*v.upper),"Observation outside domain");
        x.push_back(*a);
        if(weighted)w.push_back(*z);
    }
    auto m=Weighted(x,!weighted?Weight::Equal:b.mode==Mode::Explicit?Weight::Probability:Weight::Frequency,w,b.normalize);
    out.originalWeight=m.totalWeight;
    if(b.mode==Mode::FitNormal){
        require(v.nature==Nature::Continuous&&v.observation==Observation::Raw,"Expected raw continuous measurements");
        Sum variance;
        for(double a:x){
            if(stop.stop_requested())throw std::runtime_error("Binding cancelled");
            variance.add((a-m.mean)*(a-m.mean)/x.size());
        }
        out.model.emplace(Continuous{Kind::Normal,m.mean,std::sqrt(variance.get())});
    }else{
        for(size_t i=0;i<x.size();++i){
            if(stop.stop_requested())throw std::runtime_error("Binding cancelled");
            double p=(weighted?w[i]:1)/(b.mode==Mode::Explicit&&!b.normalize?1:m.totalWeight);
            if(p)out.atoms[x[i]]+=p;
        }
    }
    return out;
}
double Bound::expectation(const std::function<double(double)>& g) const {
    require(!atoms.empty(),"Expected atomic measure");
    Sum sum;
    for(auto [x,p]:atoms)sum.add(p*checked(g(x)));
    return sum.get();
}
Integral Integrate(const Model& m,const std::function<double(double)>& g,double a,double b,double tol){
    require(!m.discrete()&&a<b&&std::isfinite(b-a)&&tol>0&&std::isfinite(tol),"Invalid integration request");
    auto f=[&](double x){return checked(g(x)*m.pdf(x));};
    double last=0;
    for(size_t n=32;n<=262144;n*=2){
        double h=(b-a)/n;
        require(a+h>a&&b-h<b,"Insufficient integration resolution");
        Sum sum;
        sum.add(f(a));sum.add(f(b));
        for(size_t i=1;i<n;++i)sum.add((i%2?4:2)*f(a+h*i));
        double value=checked(sum.get()*h/3),err=std::abs(value-last)/15;
        if(n>=128&&err<=tol)return {value,err,n};
        last=value;
    }
    throw std::runtime_error("Integration budget exhausted");
}
}
