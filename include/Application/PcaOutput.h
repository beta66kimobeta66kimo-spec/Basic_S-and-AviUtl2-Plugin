#pragma once
#include "MultivariateMatrix.h"
#include "Application/DataTaskExecutor.h"

namespace Statistics {
enum class PcaOutput { Scores, Loadings, Reconstruction };

inline Result PcaDataset(const Result& fit,PcaOutput kind,DataModel::DatasetId target,
                         Job& job,std::stop_token shutdown={}){
    using namespace DataModel;
    using namespace Multivariate;
    Result out;
    try{
        auto& s=fit.provenance;
        Check(fit.Ok()&&(s.method=="pca.cor"||s.method=="pca.cov")&&target!=s.source&&
              !target.value.empty()&&target.value!=s.id,"Invalid PCA export");
        const auto& vars=std::get<Descriptive>(s.parameters).measures;
        const auto& t=std::get<Matrix>(fit.outputs.at("scores"));
        const auto& v=std::get<Matrix>(fit.outputs.at("loadings"));
        const auto& ids=std::get<Matrix>(fit.outputs.at("row.hi.lo"));
        const bool loading=kind==PcaOutput::Loadings,rebuild=kind==PcaOutput::Reconstruction;
        const size_t count=loading?v.rows:t.rows,width=rebuild?v.rows:t.columns;
        Check(width&&width<=32&&count&&count<=4000000/width&&v.rows==vars.size()&&
              ids.rows==t.rows&&ids.columns==2&&t.columns==v.columns,"Invalid PCA dimensions");
        auto& data=out.table;
        data.sourceId=target.value;data.origin=DatasetOrigin::Derived;
        data.originalObservationCount=count;
        auto label=rebuild?"reconstruction":loading?"loadings":"scores";
        auto key=s.method+".v"+std::to_string(s.algorithmVersion)+"."+label+".k"+
            std::to_string(t.columns)+".n"+std::to_string(t.rows)+".excluded"+
            std::to_string(size_t(std::get<double>(fit.outputs.at("excluded"))));
        data.lineage.push_back({s.source.value,key+".rev"+std::to_string(s.revision)});
        data.lineage.push_back({s.id,key});
        if(loading)data.columns.push_back({"variable","Column ID",DatasetColumnRole::Value,DatasetValueType::Textual});
        for(size_t j=0;j<width;++j){
            auto name=rebuild?vars[j]:"PC"+std::to_string(j+1);
            data.columns.push_back({name,name,DatasetColumnRole::Value,DatasetValueType::Numeric});
        }
        data.rows.reserve(count);
        for(size_t i=0;i<count;++i){
            if(i%128==0){
                if(shutdown.stop_requested()||job.stop.stop_requested()){out.table={};out.cancelled=true;return out;}
                job.progress=int(99*i/count);
            }
            DatasetRow row;
            row.stableId=loading?i+1:(uint64_t(ids.values.at(i*2))<<32)|uint64_t(ids.values.at(i*2+1));
            row.cells.reserve(data.columns.size());
            if(loading)row.cells.push_back(DatasetCell::Text(vars[i]));
            if(rebuild){
                auto values=Reconstruct(t,v,std::get<Column>(fit.outputs.at("center")),
                    std::get<Column>(fit.outputs.at("scale")),i,t.columns);
                for(auto x:values)row.cells.push_back(DatasetCell::Finite(x));
            }else for(size_t j=0;j<width;++j)
                row.cells.push_back(DatasetCell::Finite((loading?v:t).values.at(i*width+j)));
            data.rows.push_back(std::move(row));
        }
        Check(data.IsValid(),"Invalid derived PCA dataset");
        out.provenance=s;job.progress=100;
    }catch(const std::exception& error){out.table={};out.error=error.what();}
    return out;
}

// Capture the saved packet instead of reading the mutable pane on the worker.
inline std::shared_ptr<Job> SubmitPcaDataset(const Application::DatasetRecord& record,
        PcaOutput kind,DataModel::DatasetId target){
    auto job=std::make_shared<Job>();
    if(!Application::SharedDataTaskExecutor().Submit(
        [job,record,kind,target](std::stop_token token){
            auto fit=Restore(record);
            auto result=PcaDataset(fit,kind,target,*job,token);
            job->completed.store(std::make_shared<const Result>(std::move(result)));
        },512ULL<<20))return {};
    return job;
}
}
