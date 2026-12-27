// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Application/DatasetRegistry.h"
#include "XYDataModel.h"
#include <stop_token>
#include <map>
#include <stdexcept>

namespace ScientificData {
// An immutable, versioned typed table remains the sole source of observations.
// This first consumer requires Float64. Other types must be converted explicitly.
class TimeSeries {
    Application::DatasetReadSnapshot data;
    size_t time{},value{};
public:
    TimeSeries(Application::DatasetReadSnapshot snapshot,const std::string& t,const std::string& y,
               std::stop_token stop={}):data(std::move(snapshot)){
        auto& d=data.Dataset();
        if(d.rows.empty()||d.rows.size()>1000000||t==y||!data.Revision()||data.Id().value.empty())
            throw std::invalid_argument("time series");
        auto index=[&](const std::string& key){
            for(size_t i=0;i<d.columns.size();++i)
                if(d.columns[i].id==key&&d.columns[i].valueType==DataModel::DatasetValueType::Numeric)return i;
            throw std::invalid_argument("float column required");
        };
        time=index(t);value=index(y);
        for(size_t i=0;i<size();i++){
            if(stop.stop_requested())throw std::runtime_error("cancelled");
            auto& x=d.rows[i].cells.at(time);
            auto& v=sample(i);
            if(!x.HasFiniteValue()||!std::isfinite(x.value)||(i&&x.value<=at(i-1))||
               (v.status!=DataModel::DatasetCellStatus::Missing&&(!v.HasFiniteValue()||!std::isfinite(v.value))))
                throw std::domain_error("strict time, finite or missing measurements");
        }
    }
    const auto& snapshot()const{return data;}
    size_t size()const{return data.Dataset().rows.size();}
    const DataModel::DatasetCell& sample(size_t i)const{return data.Dataset().rows.at(i).cells.at(value);}
    double at(size_t i)const{return data.Dataset().rows.at(i).cells.at(time).value;}
    const auto& clockColumn()const{return data.Dataset().columns[time];}
    const auto& measure()const{return data.Dataset().columns[value];}
    // First observation at or after cursor. No interpolation across gaps.
    size_t seek(double t)const{
        if(!std::isfinite(t))throw std::domain_error("cursor");
        size_t a=0,b=size();
        while(a<b){auto mid=a+(b-a)/2;if(at(mid)<t)a=mid+1;else b=mid;}
        return a;
    }
    DataModel::DataSeries points(std::stop_token stop={})const{
        DataModel::DataSeries xy;
        for(size_t i=0;i<size();i++){
            if(stop.stop_requested())throw std::runtime_error("cancelled");
            if(sample(i).HasFiniteValue())xy.points.push_back({at(i),sample(i).value});
        }
        return xy; // scatter only, never join missing observations
    }
};
struct SolverResult {
    enum class Status {Complete,Failed,Cancelled};
    std::string method,model;
    std::map<std::string,double> parameters,initial;
    double tolerance{};
    Status status=Status::Failed;
    std::string error,convergence;
    std::optional<TimeSeries> output; // domain, variable, units and provenance via snapshot
    const TimeSeries& series()const{
        if(status!=Status::Complete||!output||method.empty()||model.empty()||!error.empty()||
           !std::isfinite(tolerance)||tolerance<0)throw std::logic_error("unavailable result");
        return *output;
    }
};
}
