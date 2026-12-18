#include "ResearchFormula.h"
#include "Application/DataTaskExecutor.h"
#include "DatasetInspection.h"
#include <cmath>
#include <stdexcept>

namespace Research {
namespace {
void check(bool ok,const char* message){
    if(!ok)throw std::invalid_argument(message);
}
double finiteValue(double x){
    check(std::isfinite(x),"Nonfinite formula value");
    return x;
}
struct Aggregate {
    size_t n=0;
    double mean=0,m2=0;
    void add(double x){
        const double delta=x-mean;
        mean+=delta/++n;
        m2+=delta*(x-mean);
    }
};
}
Plan::Plan(Formula f):spec(std::move(f)){
    check(spec.expression.size()<=4096,"Expression exceeds budget");
    auto parsed=FunctionExpression::ParseExpression(spec.expression);
    check(parsed.valid,"Invalid formula");
    ast=std::make_shared<const FunctionExpression::ExpressionAst>(std::move(parsed.ast));
    variables=FunctionExpression::CollectVariables(*ast);
}
ColumnResult Plan::evaluate(const Statistics::Input& in,std::stop_token stop) const {
    check(in.Id()==spec.dataset&&in.Revision()==spec.revision,"Formula source changed");
    const auto& d=in.Dataset();
    check(d.rows.size()<=4000000,"Row budget exceeded");
    ColumnResult out{spec};
    FunctionExpression::VariableBindings args;
    std::array<size_t,4> indices{};
    std::map<size_t,Aggregate> aggregates;
    auto cancel=[&]{if(stop.stop_requested())throw std::runtime_error("Formula cancelled");};
    cancel();
    for(auto v:variables){
        auto i=size_t(v);
        const auto& arg=spec.arguments[i];
        if(arg.operation==Operation::Constant){
            args.Set(v,finiteValue(arg.constant));
            continue;
        }
        size_t j=0;
        while(j<d.columns.size()&&d.columns[j].id!=arg.column)++j;
        check(j<d.columns.size()&&DataModel::IsMeasureCandidate(d.columns[j]),"Unknown or nonnumeric column");
        if(arg.expectedUnit)check(arg.expectedUnit==d.columns[j].unit,"Unit mismatch");
        else out.unitsUnchecked=true;
        indices[i]=j;
        if(arg.operation!=Operation::Row)aggregates.try_emplace(j);
    }
    auto read=[&](const auto& row,size_t j)->std::optional<double>{
        const auto& cell=row.cells.at(j);
        if(spec.missing==Statistics::Missing::Exclude&&cell.status==DataModel::DatasetCellStatus::Missing)return {};
        auto x=DataModel::ExactNumericProjection(cell);
        check(x.has_value(),"Invalid or inexact formula input");
        return finiteValue(*x);
    };
    out.aggregateColumns=aggregates.size();
    if(!aggregates.empty())for(const auto& row:d.rows){
        cancel();
        for(auto& [j,a]:aggregates)if(auto x=read(row,j))a.add(*x);
    }
    for(auto v:variables){
        auto op=spec.arguments[size_t(v)].operation;
        if(op==Operation::Row||op==Operation::Constant)continue;
        const auto& a=aggregates.at(indices[size_t(v)]);
        size_t correction=op==Operation::SampleSD;
        check(a.n>correction,"Insufficient aggregate observations");
        args.Set(v,finiteValue(op==Operation::Mean?a.mean:std::sqrt(a.m2/(a.n-correction))));
    }
    out.rowIds.reserve(d.rows.size());out.values.reserve(d.rows.size());
    for(const auto& row:d.rows){
        cancel();
        bool missing=false;
        for(auto v:variables)if(spec.arguments[size_t(v)].operation==Operation::Row){
            auto x=read(row,indices[size_t(v)]);
            if(x)args.Set(v,*x);else missing=true;
        }
        out.rowIds.push_back(row.stableId);
        if(missing){out.values.emplace_back();continue;}
        auto result=FunctionExpression::EvaluateExpression(*ast,args);
        check(result.valid,"Formula domain or arithmetic error");
        out.values.push_back(finiteValue(result.value));
    }
    return out;
}
std::future<ColumnResult> Plan::submit(Statistics::Input input,std::stop_token stop) const {
    auto job=std::make_shared<std::packaged_task<ColumnResult(std::stop_token)>>(
        [plan=*this,input,stop](std::stop_token shutdown){
            std::stop_source both;
            auto cancel=[&]{both.request_stop();};
            std::stop_callback a(stop,cancel),b(shutdown,cancel);
            return plan.evaluate(input,both.get_token());
        });
    auto result=job->get_future();
    check(Application::SharedDataTaskExecutor().Submit([job](std::stop_token s){(*job)(s);},
        65536ull+32ull*input.Dataset().rows.size()),"Formula queue or memory budget exceeded");
    return result;
}
Matrix Multiply(const Matrix& x,const Matrix& w){
    check(!x.empty()&&!w.empty()&&!w.front().empty(),"Empty matrix");
    size_t n=w.front().size();
    check(x.size()<=1000000&&n<=10000000/x.size()&&w.size()<=100000000/n/x.size(),"Matrix budget exceeded");
    for(auto& row:w)check(row.size()==n,"Ragged weights");
    for(auto& row:x)check(row.size()==w.size(),"Matrix dimension mismatch");
    Matrix out(x.size(),std::vector<double>(n));
    for(size_t i=0;i<x.size();++i)
        for(size_t k=0;k<w.size();++k)
            for(size_t j=0;j<n;++j)
                out[i][j]=finiteValue(std::fma(x[i][k],w[k][j],out[i][j]));
    return out;
}
using Probability::Moments;
Moments Affine(Moments x,double a,double b){
    check(x.mean&&x.variance&&*x.variance>=0,"Finite moments required");
    return {finiteValue(std::fma(a,*x.mean,b)),finiteValue(a* *x.variance*a)};
}
Moments Combine(Moments x,Moments y,double a,double b,double c,double covariance){
    auto u=Affine(x,a,c),v=Affine(y,b,0);
    check(std::abs(finiteValue(covariance))<=std::sqrt(*x.variance)*std::sqrt(*y.variance),"Invalid covariance");
    auto variance=finiteValue(*u.variance+*v.variance+2*a*covariance*b);
    check(variance>=0,"Unstable variance");
    return {finiteValue(*u.mean+*v.mean),variance};
}
}
