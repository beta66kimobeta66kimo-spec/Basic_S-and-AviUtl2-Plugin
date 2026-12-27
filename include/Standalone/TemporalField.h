// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ScientificGeometry.h"
#include <map>
#include <sstream>

namespace Scientific3D::Geometry {
// One immutable Model owns all arrays. Tuple numbers refer to the same
// point or cell in that single connectivity table, never to a second mesh.
struct FieldSample {
    int a=-1,b=-1;
    double time{},alpha{};
    double component(const Model& model,size_t i) const {
        double x=model.fields.at(a).values.at(i);
        if(a==b)return x;
        double y=model.fields.at(b).values.at(i);
        if(!std::isfinite(x)||!std::isfinite(y))return std::numeric_limits<double>::quiet_NaN();
        return std::lerp(x,y,alpha);
    }
};

struct FieldTimeline {
    std::map<double,int> frames;
    double selected{};
    bool linearAllowed{};
    explicit FieldTimeline(const Model& model,int index,bool linear):linearAllowed(linear){
        auto& f=model.fields.at(index);
        auto at=f.name.rfind('@');
        if(!at||at==std::string::npos)throw std::invalid_argument("Expected name@seconds followed by s");
        if(linear&&(f.unit.empty()||f.unit=="unknown"||f.unit.find_first_not_of(" \t")==std::string::npos))
            throw std::invalid_argument("Linear playback requires declared field units (Unit or Units)");
        const auto prefix=f.name.substr(0,at+1);
        const size_t tuples=f.cell?model.triangles.size()+model.lines.size():model.points.size();
        for(int i=0;i<int(model.fields.size());++i){
            auto& e=model.fields[i];
            if(!e.name.starts_with(prefix)||!e.name.ends_with('s')||e.cell!=f.cell)continue;
            if(e.components!=f.components||e.type!=f.type||e.unit!=f.unit||
               (e.components!=1&&e.components!=3)||!tuples||e.values.size()!=tuples*e.components)
                throw std::invalid_argument("Incompatible field units, type or topology");
            std::istringstream in(e.name.substr(prefix.size(),e.name.size()-prefix.size()-1));
            in.imbue(std::locale::classic());
            double t;
            if(!(in>>t)||!in.eof()||!std::isfinite(t)||!frames.emplace(t,i).second)
                throw std::invalid_argument("Invalid or duplicate field time");
            if(i==index)selected=t;
        }
        if(frames.size()<2||!f.name.ends_with('s')||!std::isfinite(frames.rbegin()->first-frames.begin()->first))
            throw std::invalid_argument("No valid field time range");
    }
    FieldSample sample(double t,bool linear)const{
        if(linear&&!linearAllowed)throw std::invalid_argument("Field interpolation not validated");
        if(!std::isfinite(t)||t<frames.begin()->first||t>frames.rbegin()->first)
            throw std::invalid_argument("Time outside field range");
        auto upper=frames.upper_bound(t),lower=std::prev(upper);
        if(!linear||t==lower->first)return {lower->second,lower->second,lower->first,0};
        return {lower->second,upper->second,t,(t-lower->first)/(upper->first-lower->first)};
    }
};
}
