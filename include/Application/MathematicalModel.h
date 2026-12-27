// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Application/Simulation.h"
#include "FunctionExpression.h"
#include <charconv>
#include <cctype>

namespace ScientificData {
// A definition is an immutable run revision. Time in seconds, dimensionless
// states by default. Explicit units are annotations, not dimensional inference.
struct MathematicalModelDefinition {
    Config run;
    std::string initial,equations,parameters;
    static constexpr unsigned sourceVersion=1,modelRevision=1;
    static constexpr const char* timeUnit="s";
    std::string id()const{return "model.user.v1."+run.id;}
    std::string encode()const{
        auto grid=recipe(run);
        grid.replace(7,5,"custom");
        return "rhs.v1|"+initial+"|"+equations+"|"+parameters+"|"+grid;
    }
    static std::vector<std::string> split(const std::string& text,char sep){
        std::vector<std::string> parts;
        size_t a=0,b;
        do{b=text.find(sep,a);parts.push_back(text.substr(a,b-a));a=b+1;}while(b!=text.npos);
        return parts;
    }
    static MathematicalModelDefinition read(const Application::DatasetRecord& r){
        auto& d=r.dataset;
        if(!r.revision||d.origin!=DataModel::DatasetOrigin::Derived||r.id.value!=d.sourceId||
           d.lineage.size()!=1||d.lineage[0].transformationId.size()>2048)throw std::invalid_argument("model source");
        auto p=split(d.lineage[0].transformationId,'|');
        if(p.size()!=5||p[0]!="rhs.v1")throw std::invalid_argument("recipe");
        MathematicalModelDefinition m{{},p[1],p[2],p[3]};
        auto& c=m.run;c.id=d.sourceId;c.revision=r.revision;c.oscillator=false;
        std::replace(p[4].begin(),p[4].end(),'/',' ');
        std::istringstream in(p[4]);in.imbue(std::locale::classic());
        std::string a,b,method,u;
        if(!(in>>a>>b>>method>>u>>c.start>>c.end>>c.step>>c.x>>c.v>>c.rate))
            throw std::invalid_argument("time grid");
        c.rk4=method=="rk4";c.adaptive=method=="dp54.a1e-10.r1e-8";c.time=c.start;
        if(!c.valid()||m.encode()!=d.lineage[0].transformationId||m.id()!=d.lineage[0].sourceDatasetId)
            throw std::invalid_argument("model identity");
        return m;
    }
};
using ModelSpec=MathematicalModelDefinition;

struct CompiledModel {
    std::vector<double> initial;
    std::vector<std::string> units;
    std::map<std::string,double> params;
    std::vector<FunctionExpression::ExpressionAst> rhs;
    explicit CompiledModel(const ModelSpec& m){
        using namespace FunctionExpression;
        auto check=[](bool ok){if(!ok)throw std::invalid_argument("Invalid RHS, initial values or parameters");};
        check(!m.run.id.empty()&&m.run.valid()&&!m.run.oscillator);
        for(auto p:{&m.initial,&m.equations,&m.parameters}){
            check(p->size()<=480);
            for(unsigned char c:*p)check(c>=32&&c<=126&&c!='|');
        }
        auto value=[&](std::string s){
            auto parts=ModelSpec::split(s,':');
            check(parts.size()<=2&&(parts.size()==1||(!parts[1].empty()&&parts[1].size()<=32)));
            auto& num=parts[0];double x{};
            auto r=std::from_chars(num.data(),num.data()+num.size(),x);
            check(r.ec==std::errc{}&&r.ptr==num.data()+num.size()&&std::isfinite(x));
            units.push_back(parts.size()==2?parts[1]:"1");
            return x;
        };
        for(auto s:ModelSpec::split(m.initial,';'))initial.push_back(value(s));
        check(initial.size()<=2);
        if(!m.parameters.empty())for(auto s:ModelSpec::split(m.parameters,';')){
            auto a=ModelSpec::split(s,'=');
            check(a.size()==2&&!a[0].empty()&&a[0].size()<=24&&std::isalpha((unsigned char)a[0][0]));
            auto symbol=a[0];
            for(char& ch:symbol){check(std::isalnum((unsigned char)ch));ch=char(std::tolower((unsigned char)ch));}
            check(!ParseExpression(std::wstring(symbol.begin(),symbol.end())).valid);
            auto call=std::wstring(symbol.begin(),symbol.end())+L"(1)";
            check(symbol!="atan2"&&symbol!="pow"&&!ParseExpression(call).valid);
            check(params.emplace(a[0],value(a[1])).second);
        }
        for(auto expr:ModelSpec::split(m.equations,';')){
            std::wstring text;
            for(size_t i=0;i<expr.size();){
                if(!std::isalpha((unsigned char)expr[i])){text+=expr[i++];continue;}
                size_t a=i++;
                while(i<expr.size()&&std::isalnum((unsigned char)expr[i]))++i;
                auto name=expr.substr(a,i-a);
                if(auto it=params.find(name);it!=params.end()){
                    std::wostringstream v;v.imbue(std::locale::classic());
                    v<<L"("<<std::setprecision(17)<<it->second<<L")";text+=v.str();
                }else text.append(name.begin(),name.end());
            }
            check(text.size()<=1024);
            auto parsed=ParseExpression(text);check(parsed.valid);
            for(auto v:CollectVariables(parsed.ast))
                check(v==VariableIdentifier::T||size_t(v)<initial.size());
            rhs.push_back(std::move(parsed.ast));
        }
        check(rhs.size()==initial.size());
    }
    void operator()(double t,Numerical::State y,Numerical::Output f)const{
        using namespace FunctionExpression;
        VariableBindings vars;vars.Set(VariableIdentifier::T,t);
        for(size_t i=0;i<y.size();++i)vars.Set(VariableIdentifier(i),y[i]);
        for(size_t j=0;j<rhs.size();++j){
            auto v=EvaluateExpression(rhs[j],vars);
            if(!v.valid||!std::isfinite(v.value))throw std::domain_error("RHS domain or overflow");
            f[j]=v.value;
        }
    }
};
inline SolverResult RunModel(const ModelSpec& m,std::optional<Application::DatasetReadSnapshot> saved={},
                             std::stop_token token={},std::atomic<unsigned>* progress=nullptr){
    using namespace DataModel;
    CompiledModel fn(m);auto& c=m.run;auto opt=options(c);auto n=Numerical::Steps(opt);
    if(token.stop_requested())throw std::runtime_error("cancelled");
    std::vector<double> derivative(fn.initial.size());
    fn(c.start,fn.initial,derivative);
    TypedDataset d;d.sourceId=c.id;d.origin=DatasetOrigin::Derived;
    d.lineage.push_back({m.id(),m.encode()});d.columns={{"t","Time"}};
    d.columns[0].unit="s";
    SolverResult r;r.model=m.id();r.parameters=fn.params;
    for(size_t j=0;j<fn.initial.size();++j){
        std::string key=j?"y":"x";d.columns.push_back({key,key});d.columns.back().unit=fn.units[j];
        r.initial[key]=fn.initial[j];
    }
    if(saved){
        auto& q=saved->Dataset();
        if(saved->Id().value!=c.id||saved->Revision()!=c.revision||q.sourceId!=c.id||
           q.origin!=d.origin||q.lineage.size()!=1||q.lineage[0].transformationId!=m.encode()||
           q.lineage[0].sourceDatasetId!=m.id()||q.rows.size()!=n+1||q.columns.size()!=d.columns.size())
            throw std::invalid_argument("stale model");
        for(size_t i=0;i<d.columns.size();++i)if(q.columns[i].id!=d.columns[i].id||
            q.columns[i].unit!=d.columns[i].unit||q.columns[i].valueType!=DatasetValueType::Numeric)
            throw std::invalid_argument("modified columns");
    }
    size_t i=0;
    Numerical::Integrate(opt,fn.initial,std::cref(fn),[&](double t,Numerical::State y){
        if(saved){
            auto& row=saved->Dataset().rows[i];
            if(row.stableId!=i+1||row.cells.size()!=1+y.size())throw std::invalid_argument("modified row");
            for(size_t j=0;j<row.cells.size();++j)if(!row.cells[j].HasFiniteValue()||
                row.cells[j].value!=(j?y[j-1]:t))throw std::invalid_argument("modified values");
        }else{
            DatasetRow row;row.stableId=i+1;row.cells.push_back(DatasetCell::Finite(t));
            for(double v:y)row.cells.push_back(DatasetCell::Finite(v));
            d.rows.push_back(std::move(row));
        }
        ++i;if(progress)progress->store(unsigned(i*100/(n+1)));
    },token);
    if(!saved)saved.emplace(Application::DatasetRecord{{c.id},L"Custom ODE",c.revision,std::move(d),{}});
    r.method=c.adaptive?"RK45":c.rk4?"RK4":"Euler";r.status=SolverResult::Status::Complete;
    r.output.emplace(std::move(*saved),"t","x",token);
    return r;
}
}
