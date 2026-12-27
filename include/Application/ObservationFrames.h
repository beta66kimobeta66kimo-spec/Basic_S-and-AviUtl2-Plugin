// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Application/PhaseBoundary.h"
#include <charconv>
#include <map>
#include <set>

namespace ScientificData::Models {
// The time in a frame key is a round-trippable observed double, not frame number.
inline std::string frameKey(double t){
    char buf[48];
    auto r=std::to_chars(buf,buf+sizeof(buf),t);
    require(r.ec==std::errc{}&&std::isfinite(t),"Invalid frame time");
    return "time."+std::string(buf,r.ptr);
}
struct ObservationFrame{size_t column;double time;};
inline ObservationFrame observationAt(const DataModel::TypedDataset& d,size_t first,double progress){
    require(progress>=0&&progress<=1&&d.columns.size()>=first+2,"Missing time frames");
    auto time=[&](size_t i){
        const auto& s=d.columns.at(i).id;
        require(s.starts_with("time."),"Invalid frame key");
        double t{};
        auto end=s.data()+s.size();
        auto parsed=std::from_chars(s.data()+5,end,t);
        require(parsed.ec==std::errc{}&&parsed.ptr==end&&std::isfinite(t),"Invalid timestamp");
        return t;
    };
    double prev=time(first),target=std::lerp(prev,time(d.columns.size()-1),progress);
    ObservationFrame frame{first,prev};
    for(size_t i=first+1;i<d.columns.size();++i){
        double t=time(i);
        require(t>prev,"Frame order changed");
        if(t<=target)frame={i,t};
        prev=t;
    }
    return frame;
}
// Exact rectangular snapshots. No aggregation, imputation or time interpolation.
inline DataModel::TypedDataset observations(const Application::DatasetRecord& r,
    const std::vector<std::string>& ids,bool grid,bool timed,std::string output,std::stop_token stop={}){
    using namespace DataModel;
    const auto& d=r.dataset;
    require(r.revision&&ids.size()==2+size_t(grid)+size_t(timed)&&
        std::set<std::string>(ids.begin(),ids.end()).size()==ids.size(),"Choose distinct columns");
    require(d.rows.size()>=2&&d.rows.size()<=131072,"Need 2..131072 observations");
    Application::DatasetReadSnapshot snap(r);
    std::vector<size_t> ix;
    std::string recipe=grid?(timed?"Frames.Grid":"Frames.Static"):"Frames.Wave";
    recipe+=".v1@"+std::to_string(r.revision);
    for(auto& id:ids){
        auto j=snap.ColumnIndex(id);
        require(j&&modelNumeric(d.columns[*j]),"Numeric coordinates, time and value required");
        ix.push_back(*j);recipe+="/"+std::to_string(id.size())+":"+id;
    }
    using Key=std::pair<double,double>; // y, x
    std::map<double,std::map<Key,double>> frames;
    std::set<double> xs,ys;
    for(auto& row:d.rows){
        if(stop.stop_requested())throw std::runtime_error("Cancelled");
        auto get=[&](size_t j){
            auto value=ExactNumericProjection(row.cells.at(ix[j]));
            require(value&&std::isfinite(*value),"Missing or inexact observation");
            return *value;
        };
        double x=get(0),y=grid?get(1):0,t=timed?get(ix.size()-2):0;
        require(frames[t].emplace(Key{y,x},get(ix.size()-1)).second,"Duplicate space-time key");
        xs.insert(x);ys.insert(y);
        require(frames.size()<=60,"Maximum 60 complete frames");
    }
    require(!timed||frames.size()>1,"Need distinct times");
    require(xs.size()>1&&(!grid||xs.size()==ys.size())&&
        xs.size()*ys.size()*frames.size()==d.rows.size(),"Incomplete frames or non-square grid");
    auto regular=[](const auto& axis){
        double delta=*axis.rbegin()-*axis.begin();
        require(std::isfinite(delta)&&delta>0,"Invalid axis range");
        size_t i=0;
        for(auto x:axis){
            double u=(x-*axis.begin())/delta;
            require(std::abs(u-double(i++)/(axis.size()-1))<=1e-10,"Uniform axes required for heatmap");
        }
    };
    if(grid){regular(xs);regular(ys);}
    else require(std::isfinite(*xs.rbegin()-*xs.begin()),"X range overflow");
    TypedDataset out;out.origin=DatasetOrigin::Derived;out.sourceId=std::move(output);
    auto column=[&](std::string id,std::string label,size_t j){
        out.columns.push_back({id,label});out.columns.back().unit=d.columns[ix[j]].unit;
    };
    column(grid?"X":"x",d.columns[ix[0]].displayName,0);
    if(grid)column("Y",d.columns[ix[1]].displayName,1);
    for(auto& [t,values]:frames){
        auto key=timed?frameKey(t):"value";
        column(key,d.columns[ix.back()].displayName+(timed?" @ "+key.substr(5)+" "+d.columns[ix[ix.size()-2]].unit.value_or(""):""),ix.size()-1);
    }
    for(auto& [key,unused]:frames.begin()->second){
        if(stop.stop_requested())throw std::runtime_error("Cancelled");
        DatasetRow row;row.stableId=out.rows.size()+1;row.provenance.sourceId=r.id.value;
        row.cells.push_back(DatasetCell::Finite(key.second));
        if(grid)row.cells.push_back(DatasetCell::Finite(key.first));
        for(auto& [t,values]:frames)row.cells.push_back(DatasetCell::Finite(values.at(key)));
        out.rows.push_back(std::move(row));
    }
    out.lineage.push_back({r.id.value,recipe});
    require(out.IsValid(),"Invalid observation snapshot");return out;
}
}