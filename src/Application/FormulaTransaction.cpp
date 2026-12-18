#include "Application/FormulaTransaction.h"
#include "Application/EditorApplicationServices.h"
#include "Application/DataTaskExecutor.h"
#include "DatasetInspection.h"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <set>
#include <sstream>

namespace Research {
namespace {
using namespace DataModel;
using namespace Application;
using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point t){
    return std::chrono::duration<double,std::milli>(Clock::now()-t).count();
}
void ensure(bool ok,const char* message){
    if(!ok)throw std::invalid_argument(message);
}
size_t index(const TypedDataset& d,const std::string& id){
    for(size_t i=0;i<d.columns.size();++i)if(d.columns[i].id==id)return i;
    throw std::invalid_argument("Missing formula column");
}
std::string encode(const Definition& def){
    const auto& f=def.formula;
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s<<std::setprecision(17)<<FormulaMethod<<' '<<std::quoted(def.id)<<' '
     <<std::quoted(def.output.value)<<' '<<std::quoted(def.column)<<' '<<std::quoted(def.name)
     <<' '<<std::quoted(def.unit.value_or(""))<<' '<<int(def.update)<<' '<<int(def.nature)
     <<' '<<f.revision<<' '<<int(f.missing)<<' '<<f.expression.size();
    for(wchar_t c:f.expression)s<<' '<<unsigned(c);
    for(size_t i=0;i<4;++i){
        auto& a=f.arguments[i];
        s<<' '<<std::quoted(a.column)<<' '<<int(a.operation)<<' '<<a.constant<<' '
         <<std::quoted(a.expectedUnit.value_or(""))<<' '<<def.types[i];
    }
    return s.str();
}
Definition decode(const DatasetLineageEntry& e){
    Definition def;
    auto& f=def.formula;
    f.dataset={e.sourceDatasetId};
    std::istringstream s(e.transformationId);
    s.imbue(std::locale::classic());
    std::string method,unit;
    int u=-1,n=-1,m=-1;
    size_t count=0;
    s>>method>>std::quoted(def.id)>>std::quoted(def.output.value)>>std::quoted(def.column)
     >>std::quoted(def.name)>>std::quoted(unit)>>u>>n>>f.revision>>m>>count;
    ensure(s&&method==FormulaMethod&&count>0&&count<=4096&&f.revision&&u>=0&&u<=1&&
           n>=0&&n<=int(Probability::Nature::NotApplicable)&&m>=0&&m<=1&&!def.id.empty()&&
           !def.column.empty()&&!def.name.empty(),"Invalid formula metadata");
    if(!unit.empty())def.unit=unit;
    def.update=Statistics::Update(u);def.nature=Probability::Nature(n);f.missing=Statistics::Missing(m);
    while(count--){
        unsigned c=0;s>>c;ensure(s&&c>0&&c<=65535,"Invalid expression encoding");
        f.expression.push_back(wchar_t(c));
    }
    for(size_t i=0;i<4;++i){
        auto& a=f.arguments[i];
        int op=-1;
        s>>std::quoted(a.column)>>op>>a.constant>>std::quoted(unit)>>def.types[i];
        ensure(s&&op>=0&&op<=int(Operation::Constant)&&std::isfinite(a.constant),"Invalid argument");
        a.operation=Operation(op);
        if(!unit.empty())a.expectedUnit=unit;
    }
    ensure(encode(def)==e.transformationId,"Noncanonical formula");
    Plan parsed(f);
    std::array<bool,4> required{};
    for(auto slot:parsed.inputs()){
        size_t i=size_t(slot);
        required[i]=f.arguments[i].operation!=Operation::Constant;
    }
    for(size_t i=0;i<4;++i){
        ensure(required[i]?(!f.arguments[i].column.empty()&&
            (def.types[i]==int(DatasetValueType::Numeric)||def.types[i]==int(DatasetValueType::Int64))):
            def.types[i]==-1,"Invalid formula input contract");
    }
    return def;
}
using Key=std::pair<DatasetId,std::string>;
std::vector<Definition> ordered(const Records& records){
    std::map<Key,Definition> nodes;
    std::set<std::string> ids;
    for(auto& [id,r]:records)for(auto def:Definitions(r.dataset)){
        ensure(def.output==id&&ids.insert(def.id).second,"Duplicate formula identity");
        auto& col=r.dataset.columns[index(r.dataset,def.column)];
        ensure(col.valueType==DatasetValueType::Numeric&&col.unit==def.unit,"Formula output schema changed");
        ensure(nodes.emplace(Key{id,def.column},def).second&&nodes.size()<=256,"Duplicate output or graph budget");
    }
    std::vector<Definition> result;
    while(!nodes.empty()){
        auto count=nodes.size();
        for(auto it=nodes.begin();it!=nodes.end();){
            auto& def=it->second;
            bool wait=false;
            if(def.update==Statistics::Update::Live){
                auto& source=records.at(def.formula.dataset).dataset;
                for(size_t i=0;i<4;++i)if(def.types[i]>=0){
                    auto& id=def.formula.arguments[i].column;
                    ensure(int(source.columns[index(source,id)].valueType)==def.types[i],"Formula input type changed");
                    wait|=nodes.contains({def.formula.dataset,id});
                }
            }
            if(wait){++it;continue;}
            result.push_back(def);it=nodes.erase(it);
        }
        ensure(nodes.size()<count,"Formula dependency cycle");
    }
    return result;
}
void materialize(TypedDataset& d,const Definition& def,const ColumnResult& out,bool append){
    bool separate=def.output!=def.formula.dataset;
    if(append)d.columns.push_back({def.column,def.name,DatasetColumnRole::Value,DatasetValueType::Numeric,def.unit});
    auto j=index(d,def.column);
    if(separate){
        ensure(d.columns.size()==1,"Derived formula output must own its table");
        d.rows.clear();d.rows.reserve(out.values.size());
    }else ensure(d.rows.size()==out.values.size(),"Row count mismatch");
    // Every row is replaced. Build fresh blocks once instead of detaching
    // each source chunk and immediately discarding its copied cells.
    decltype(d.rows) next;
    if(!separate)next.reserve(out.values.size());
    for(size_t i=0;i<out.values.size();++i){
        auto cell=out.values[i]?DatasetCell::Finite(*out.values[i]):DatasetCell::Missing();
        if(separate)d.rows.push_back({out.rowIds[i],{cell}});
        else{
            const auto& source=std::as_const(d.rows)[i];
            ensure(source.stableId==out.rowIds[i],"Row identity mismatch");
            DatasetRow row{source.stableId,{},source.provenance};
            row.cells.reserve(source.cells.size()+size_t(append));
            row.cells.insert(row.cells.end(),source.cells.begin(),source.cells.end());
            if(append)row.cells.push_back(cell);else row.cells.at(j)=cell;
            next.push_back(std::move(row));
        }
    }
    if(!separate)d.rows.swap(next);
    d.origin=DatasetOrigin::Derived;
    DatasetLineageEntry entry{def.formula.dataset.value,encode(def)};
    if(append)d.lineage.push_back(entry);
    else for(auto& e:d.lineage)if(e.transformationId.starts_with("basic.formula.")&&decode(e).id==def.id)e=entry;
}
}
bool HasFormula(const DataModel::TypedDataset& d){
    return std::any_of(d.lineage.begin(),d.lineage.end(),[](auto& e){
        return e.transformationId.starts_with("basic.formula.");
    });
}
std::vector<Definition> Definitions(const DataModel::TypedDataset& d){
    std::vector<Definition> out;
    for(auto& e:d.lineage)if(e.transformationId.starts_with("basic.formula."))out.push_back(decode(e));
    return out;
}
bool ValidateGraph(const Records& records,std::string* error){
    try{ordered(records);return true;}
    catch(const std::exception& e){if(error)*error=e.what();return false;}
}
Application::DatasetRegistryResult Refresh(Records& records,const Records& prior,const DataModel::DatasetId& changed){
    try{
        auto& old=prior.at(changed).dataset;
        auto& now=records.at(changed).dataset;
        for(auto& e:old.lineage)if(e.transformationId.starts_with("basic.formula.")){
            ensure(std::find(now.lineage.begin(),now.lineage.end(),e)!=now.lineage.end(),"Formula metadata removed");
            auto def=decode(e);
            auto j=index(old,def.column),k=index(now,def.column);
            ensure(def.formula.dataset==changed,"Formula output is read only");
            if(old.rows.size()!=now.rows.size())ensure(def.update==Statistics::Update::Live,"Fixed row set changed");
            else for(size_t i=0;i<now.rows.size();++i){
                auto& a=std::as_const(old.rows)[i];
                auto& b=std::as_const(now.rows)[i];
                if(a.stableId!=b.stableId)ensure(def.update==Statistics::Update::Live,"Fixed row order changed");
                else ensure(a.cells[j]==b.cells[k],"Formula column is read only");
            }
        }
        std::set<DatasetId> touched{changed};
        for(auto def:ordered(records)){
            auto& f=def.formula;
            if(def.update!=Statistics::Update::Live||!touched.contains(f.dataset))continue;
            const auto& previous=prior.at(f.dataset).dataset;
            const auto& source=records.at(f.dataset);
            const auto& d=source.dataset;
            auto& output=records.at(def.output);
            if(def.output==changed&&std::none_of(old.lineage.begin(),old.lineage.end(),
                [&](auto& e){return e.transformationId.starts_with("basic.formula.")&&decode(e).id==def.id;}))continue;
            bool dirty=d.rows.size()!=previous.rows.size();
            for(size_t i=0;i<4&&!dirty;++i)if(def.types[i]>=0){
                auto& id=f.arguments[i].column;
                auto j=index(previous,id),k=index(d,id);
                // A role-only change can invalidate a numeric input even if all cells match.
                dirty=previous.columns[j].unit!=d.columns[k].unit ||
                      previous.columns[j].role!=d.columns[k].role;
                for(size_t r=0;r<d.rows.size()&&!dirty;++r)
                    dirty=d.rows[r].stableId!=previous.rows[r].stableId||d.rows[r].cells[k]!=previous.rows[r].cells[j];
            }
            if(!dirty)continue;
            f.revision=source.revision;
            auto result=Plan(f).evaluate(Statistics::Input(source));
            materialize(output.dataset,def,result,false);
            if(touched.insert(def.output).second){
                ensure(output.revision!=UINT64_MAX,"Revision exhausted");
                ++output.revision;
            }
        }
        return {DatasetRegistryStatus::Success,{}};
    }catch(const std::exception& e){return {DatasetRegistryStatus::InvalidPipeline,e.what()};}
}

std::future<Preview> Preview::Prepare(Application::DatasetRegistry registry,Definition def,std::stop_token stop){
    auto start=Clock::now();
    auto input=registry.Resolve(def.formula.dataset);
    uint64_t bytes=65536;
    if(input)bytes+=input->dataset.rows.size()*(128ull+sizeof(DataModel::DatasetCell)*(1+input->dataset.columns.size()));
    auto work=std::make_shared<std::packaged_task<Preview(std::stop_token)>>(
        [base=std::move(registry),spec=std::move(def),stop,start](std::stop_token shutdown) mutable {
        Preview p;
        p.before=std::move(base);p.definition=std::move(spec);p.cancellation=stop;
        auto& r=p.report;
        r.queueMs=elapsed(start);
        std::stop_source both;
        auto cancel=[&]{both.request_stop();};
        std::stop_callback a(stop,cancel),b(shutdown,cancel);
        try{
            auto& op=p.definition;
            auto& f=op.formula;
            auto snapshot=p.before.Capture(f.dataset);
            if(!snapshot||snapshot->Revision()!=f.revision){r.code=Code::Stale;return p;}
            ensure(!op.id.empty()&&!op.name.empty()&&!op.column.empty()&&op.modelId.empty(),"Invalid output or unresolved model");
            const auto& d=snapshot->Dataset();
            bool append=op.output==f.dataset;
            if(append)for(auto& col:d.columns)ensure(col.id!=op.column,"Output column already exists");
            if(!append)ensure(!p.before.Resolve(op.output),"Output dataset already exists");
            for(auto& old:Definitions(d))ensure(old.output==old.formula.dataset||!append,"Materialized output is read only");
            ensure(op.update!=Statistics::Update::Live||p.before.Resolve(f.dataset)->analysis.empty(),
                   "Use Fixed for analysis results");
            for(auto& [_,pipe]:p.before.Pipelines())
                ensure(pipe.outputDatasetId!=f.dataset||op.update==Statistics::Update::Fixed,"Live pipeline source unsupported");
            auto stamp=Clock::now();
            Plan plan(f);
            op.types.fill(-1);
            for(auto v:plan.inputs()){
                auto i=size_t(v);
                auto& arg=f.arguments[i];
                if(arg.operation!=Operation::Constant)
                    op.types[i]=int(d.columns[index(d,arg.column)].valueType);
            }
            r.parseMs=elapsed(stamp);stamp=Clock::now();
            auto result=plan.evaluate(*snapshot,both.get_token());
            r.evaluateMs=elapsed(stamp);stamp=Clock::now();
            r.rows=result.values.size();r.unitsUnchecked=result.unitsUnchecked;
            r.missing=std::count(result.values.begin(),result.values.end(),std::nullopt);
            auto table=append?d:TypedDataset{};
            if(!append)table.sourceId=op.output.value;
            materialize(table,op,result,true);
            p.after=p.before;
            auto status=append?p.after.Replace(*snapshot,std::move(table)):
                p.after.Create({op.output,std::wstring(op.output.value.begin(),op.output.value.end()),1,std::move(table),{}});
            if(!status.Succeeded())throw std::invalid_argument(status.diagnostic);
            std::string error;
            if(!p.after.IsValid(&error))throw std::invalid_argument(error);
            r.stageMs=elapsed(stamp);r.code=Code::Ready;
        }catch(const std::exception& e){r.detail=e.what();r.code=Code::Invalid;}
        if(both.stop_requested())r.code=Code::Cancelled;
        return p;
    });
    auto future=work->get_future();
    if(Application::SharedDataTaskExecutor().Submit([work](std::stop_token s){(*work)(s);},bytes))return future;
    std::promise<Preview> rejected;
    Preview p;p.report.code=Code::Budget;rejected.set_value(std::move(p));
    return rejected.get_future();
}
Report Preview::apply(Application::EditorStateSession& session,bool write){
    if(report.code!=Code::Ready)return report;
    if(!write){auto denied=report;denied.code=Code::Denied;return denied;}
    auto start=Clock::now();
    if(session.Datasets()!=before)report.code=Code::Stale;
    else if(cancellation.stop_requested())report.code=Code::Cancelled;
    else report.code=session.CommitDatasetRegistry(std::move(after),session.DatasetBindings()).Applied()?
        Code::Applied:Code::Conflict;
    report.commitMs=elapsed(start);
    return report;
}
}
