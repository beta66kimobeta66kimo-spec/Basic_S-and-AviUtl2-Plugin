// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Application/ScientificSeries.h"
#include "NumericalOde.h"
#include <atomic>
#include <iomanip>
#include <sstream>

namespace ScientificData {
using Config=Scientific3D::Simulation;
inline Numerical::Options options(const Config& s){
    return {s.start,s.end,s.step,s.adaptive?Numerical::Method::RK45:s.rk4?Numerical::Method::RK4:Numerical::Method::Euler,100000};
}
inline std::string recipe(const Config& s){
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<std::setprecision(17)<<"ode.v1/"<<(s.oscillator?"oscillator":"decay")
       <<(s.adaptive?"/dp54.a1e-10.r1e-8":s.rk4?"/rk4":"/euler")<<"/s/"<<s.start<<"/"<<s.end<<"/"<<s.step<<"/"<<s.x<<"/"<<s.v<<"/"<<s.rate;
    return out.str();
}
// Reconstruct only known, unedited numerical outputs. RestoreRun still checks all rows.
inline std::optional<Config> HistoryConfig(const Application::DatasetRecord& rec){
    const auto& d=rec.dataset;
    if(!rec.revision||rec.id.value!=d.sourceId||!d.sourceId.starts_with("simulation.v1.")||
       d.lineage.size()!=1||d.origin!=DataModel::DatasetOrigin::Derived)return {};
    auto text=d.lineage.front().transformationId;
    if(text.size()>512)return {};
    std::replace(text.begin(),text.end(),'/',' ');
    std::istringstream in(text);in.imbue(std::locale::classic());
    std::string format,model,method,unit;
    Config c;c.id=d.sourceId;c.revision=rec.revision;
    if(!(in>>format>>model>>method>>unit>>c.start>>c.end>>c.step>>c.x>>c.v>>c.rate))return {};
    c.oscillator=model=="oscillator";c.rk4=method=="rk4";c.adaptive=method=="dp54.a1e-10.r1e-8";c.time=c.start;
    if(!c.valid()||recipe(c)!=d.lineage.front().transformationId||
       d.lineage.front().sourceDatasetId!=(c.oscillator?"model.oscillator.v1":"model.decay.v1"))return {};
    return c;
}
inline SolverResult RestoreRun(const Config& s,Application::DatasetReadSnapshot snap,std::stop_token token={}){
    auto& d=snap.Dataset();
    if(!s.valid()||s.id!=snap.Id().value||s.revision!=snap.Revision()||
        d.sourceId!=s.id||d.origin!=DataModel::DatasetOrigin::Derived||d.lineage.size()!=1||
        d.lineage.front().sourceDatasetId!=(s.oscillator?"model.oscillator.v1":"model.decay.v1")||
        d.lineage.front().transformationId!=recipe(s)||d.columns.size()!=(s.oscillator?3:2)||
        d.rows.size()!=Numerical::Steps(options(s))+1||d.columns[0].id!="t"||
        d.columns[1].id!=(s.oscillator?"x":"y")||(s.oscillator&&d.columns[2].id!="v"))
        throw std::invalid_argument("stale");
    if(d.columns[0].unit!="s"||d.columns[1].unit!="1"||
        (s.oscillator&&(d.columns[2].unit!="1/s"||d.columns[2].valueType!=DataModel::DatasetValueType::Numeric)))
        throw std::invalid_argument("units");
    TimeSeries ts(snap,"t",d.columns[1].id,token);
    if(ts.at(0)!=s.start||ts.at(ts.size()-1)!=s.end||ts.sample(0).value!=s.x||
       (s.oscillator&&d.rows[0].cells[2].value!=s.v))throw std::invalid_argument("initial");
    for(size_t i=0;i<ts.size();++i){
        if(token.stop_requested())throw std::runtime_error("cancelled");
        if((i+1<ts.size()&&ts.at(i)!=std::fma(double(i),s.step,s.start))||
           !ts.sample(i).HasFiniteValue()||(s.oscillator&&!d.rows[i].cells[2].HasFiniteValue()))
            throw std::invalid_argument("invalid sample");
    }
    // Rename advances the registry revision too. Verify every value against
    // the recipe on the worker before accepting a later revision.
    if(s.revision>1){
        double initial[]={s.x,s.v};size_t i=0;
        Numerical::Integrate(options(s),{initial,s.oscillator?2u:1u},[&](double,Numerical::State y,Numerical::Output f){
            f[0]=s.oscillator?y[1]:-s.rate*y[0];
            if(s.oscillator)f[1]=-s.rate*s.rate*y[0];
        },[&](double,Numerical::State y){
            auto& row=d.rows[i++];
            if(row.stableId!=i||row.cells[1].value!=y[0]||(s.oscillator&&row.cells[2].value!=y[1]))
                throw std::invalid_argument("Modified simulation samples");
        },token);
    }
    SolverResult r;
    r.method=s.adaptive?"RK45":s.rk4?"RK4":"Euler";
    r.model=d.lineage.front().sourceDatasetId;
    r.parameters={{"step",s.step},{s.oscillator?"omega":"lambda",s.rate}};
    r.initial={{d.columns[1].id,s.x}};
    if(s.oscillator)r.initial["v"]=s.v;
    r.status=SolverResult::Status::Complete;
    if(s.adaptive){r.parameters["atol"]=1e-10;r.parameters["rtol"]=r.tolerance=1e-8;}
    r.convergence=s.adaptive?"DP5(4) local RMS":"Fixed step; no adaptive error estimate";
    r.output=std::move(ts);
    return r;
}
inline SolverResult Solve(const Config& s,std::stop_token stop={},std::atomic<unsigned>* progress=nullptr){
    using namespace DataModel;
    SolverResult fail;
    fail.method=s.adaptive?"RK45":s.rk4?"RK4":"Euler";
    fail.model=s.oscillator?"model.oscillator.v1":"model.decay.v1";
    try{
        if(!s.valid()||s.id.empty())throw std::invalid_argument("parameters");
        auto o=options(s); Numerical::Diagnostics diag;o.diagnostics=&diag;
        auto n=Numerical::Steps(o);
        TypedDataset d;
        d.sourceId=s.id;d.origin=DatasetOrigin::Derived;
        d.lineage.push_back({fail.model,recipe(s)});
        d.columns={{"t","Time"},{s.oscillator?"x":"y",s.oscillator?"x":"y"}};
        d.columns[0].unit="s";d.columns[1].unit="1";
        if(s.oscillator){d.columns.push_back({"v","v"});d.columns.back().unit="1/s";}
        double initial[]={s.x,s.v};
        Numerical::Integrate(o,{initial,s.oscillator?2u:1u},[&](double,Numerical::State y,Numerical::Output f){
            f[0]=s.oscillator?y[1]:-s.rate*y[0];
            if(s.oscillator)f[1]=-s.rate*s.rate*y[0];
        },[&](double t,Numerical::State y){
            DatasetRow row;row.stableId=d.rows.size()+1;
            row.cells.reserve(1+y.size());row.cells.push_back(DatasetCell::Finite(t));
            for(double x:y)row.cells.push_back(DatasetCell::Finite(x));
            d.rows.push_back(std::move(row));
            if(progress)progress->store(unsigned(d.rows.size()*100/(n+1)),std::memory_order_relaxed);
        },stop);
        auto result=RestoreRun(s,Application::DatasetReadSnapshot({{s.id},L"Simulation",s.revision,std::move(d),{}}),stop);
        if(s.adaptive)result.convergence+=" accepted="+std::to_string(diag.accepted)+" rejected="+std::to_string(diag.rejected);
        return result;
    }catch(const std::exception& e){
        fail.error=e.what();
        if(stop.stop_requested())fail.status=SolverResult::Status::Cancelled;
        return fail;
    }
}
// Continuous segments only. A missing endpoint or a declared break
// invalidates the interval, never an exact finite observation.
inline std::optional<double> LinearSample(const TimeSeries& ts,double t,bool broken=false){
    size_t j=ts.seek(t);
    if(j>=ts.size()||!ts.sample(j).HasFiniteValue())return {};
    if(ts.at(j)==t)return ts.sample(j).value;
    if(!j||broken||!ts.sample(j-1).HasFiniteValue())return {};
    double h=ts.at(j)-ts.at(j-1);
    if(!std::isfinite(h))return {};
    return std::lerp(ts.sample(j-1).value,ts.sample(j).value,(t-ts.at(j-1))/h);
}
inline size_t Nearest(const TimeSeries& ts,double t){
    auto j=ts.seek(t);
    if(j==ts.size())return j-1;
    return j&&t-ts.at(j-1)<=ts.at(j)-t?j-1:j;
}
}
