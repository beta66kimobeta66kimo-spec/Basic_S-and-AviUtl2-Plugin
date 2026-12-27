// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "DatasetInspection.h"
#include "Application/ScientificDerivation.h"

namespace ScientificData::Models {
inline std::string phaseKey(std::string_view s){
    std::string out;
    for(unsigned char c:s)if(c!=' '&&c!='_'&&c!='-')out+=char(c>='A'&&c<='Z'?c+32:c);
    return out;
}
inline bool boundaryColumn(const DataModel::DatasetColumn& c){
    const auto k=phaseKey(c.displayName);
    return k=="phaseboundary"||k=="boundary"||k=="\xe7\x9b\xb8\xe7\x95\x8c"||k=="\xe7\x9b\xb8\xe7\x95\x8c\xe8\xad\x98\xe5\x88\xa5";
}
inline bool phasePoint(std::string_view key){return key.starts_with("Point:");}
inline bool phaseRegion(std::string_view key){return key.starts_with("Region:");}
inline bool phasePath(std::string_view key){return key.starts_with("Path:");}
struct PhaseBinding {
    std::string temperature,pressure,group;
    std::string temperatureUnit,pressureUnit;
    bool logPressure=false;
    bool roles=false;
};
inline DataModel::TypedDataset phaseSnapshot(const Application::DatasetRecord& r,
    const PhaseBinding& b,std::string output,std::stop_token stop={}){
    using namespace DataModel;
    require(r.revision&&r.dataset.rows.size()>=2&&r.dataset.rows.size()<=10000,"Expected 2..10000 observations");
    require(b.temperature!=b.pressure&&b.temperature!=b.group&&b.pressure!=b.group,"Select distinct columns");
    Application::DatasetReadSnapshot snap(r);
    auto t=snap.ColumnIndex(b.temperature),p=snap.ColumnIndex(b.pressure),g=snap.ColumnIndex(b.group);
    require(t&&p&&(b.group.empty()||g),"Missing column");
    if(b.group.empty()){
        g.reset();
        for(auto& col:r.dataset.columns)require(!boundaryColumn(col),"Map PhaseBoundary before plotting");
    }
    auto& cols=r.dataset.columns;
    auto check=[](const DatasetColumn& c,std::string u){
        require(modelNumeric(c),"Expected numeric T and P");
        require(!c.unit||c.unit->empty()||*c.unit==u||(u=="C"&&*c.unit=="\xc2\xb0" "C"),"Declared unit mismatch");
    };
    auto hintT=phaseKey(cols[*t].displayName),hintP=phaseKey(cols[*p].displayName);
    if(hintT=="temperaturec"||hintT=="temperaturek")require(b.temperatureUnit==(hintT.back()=='c'?"C":"K"),"Temperature unit mismatch");
    for(auto u:{"Pa","kPa","MPa","bar","atm"})if(hintP=="pressure"+phaseKey(u))require(b.pressureUnit==u,"Pressure unit mismatch");
    check(cols[*t],b.temperatureUnit);check(cols[*p],b.pressureUnit);
    require(b.temperatureUnit=="C"||b.temperatureUnit=="K","Temperature unit");
    double factor=b.pressureUnit=="Pa"?1:b.pressureUnit=="kPa"?1000:b.pressureUnit=="MPa"?1e6:
                  b.pressureUnit=="bar"?1e5:b.pressureUnit=="atm"?101325:0;
    require(factor>0,"Pressure unit");
    TypedDataset out;out.origin=DatasetOrigin::Derived;out.sourceId=std::move(output);
    out.columns={{"T","Temperature",DatasetColumnRole::IndependentVariable,DatasetValueType::Numeric,"K"},
                 {"P","Pressure",DatasetColumnRole::DependentVariable,DatasetValueType::Numeric,"Pa"},
                 {"Boundary","Boundary",DatasetColumnRole::Value,DatasetValueType::Textual}};
    std::string op="Phase.TP.v1@"+std::to_string(r.revision)+(b.logPressure?"/log/":"/linear/")+b.temperatureUnit+"/"+b.pressureUnit;
    if(b.roles)op+="/roles";
    for(auto& id:{b.temperature,b.pressure,b.group})op+="/"+std::to_string(id.size())+":"+id;
    out.lineage.push_back({r.id.value,op});
    std::map<std::string,int> groups;
    std::map<std::string,std::string> identities;
    for(auto& row:r.dataset.rows){
        require(!stop.stop_requested(),"Cancelled");
        auto number=[&](size_t k){
            auto v=ExactNumericProjection(row.cells.at(k));
            require(v&&std::isfinite(*v),"Missing, invalid or inexact T/P");
            return *v;
        };
        double x=number(*t)+(b.temperatureUnit=="C"?273.15:0),y=number(*p)*factor;
        require(x>=0&&y>=0&&std::isfinite(y)&&(!b.logPressure||y>0),"Expected K >= 0, Pa >= 0 and log P > 0");
        std::string key="T\xe2\x80\x93P";
        if(g){
            auto& c=row.cells.at(*g);
            if(c.HasTextValue())key=c.textValue;
            else if(auto i=c.IntegerValue())key=std::to_string(*i);
            else if(c.HasCategoryValue()){
                key.clear();
                for(auto& item:cols[*g].categories)if(item.id==c.textValue){key=item.displayName;
                    auto [it,added]=identities.emplace(key,item.id);
                    require(added||it->second==item.id,"Duplicate category label");
                    break;}
            }else throw std::invalid_argument("Expected text, category or integer boundary ID");
            require(!key.empty()&&key.size()<=256,"Empty or long boundary");
        }
        ++groups[key];require(groups.size()<=8,"Maximum 8 boundaries");
        DatasetRow a;a.stableId=row.stableId;a.provenance.sourceId=r.id.value;
        a.cells={DatasetCell::Finite(x),DatasetCell::Finite(y),DatasetCell::Text(key)};
        out.rows.push_back(std::move(a));
    }
    for(auto& [key,n]:groups){
        if(b.roles&&(phasePoint(key)||phaseRegion(key)||phasePath(key)))
            require(key.find(':')+1<key.size(),"Name required after role");
        require(n>=(b.roles&&phaseRegion(key)?3:b.roles&&phasePoint(key)?1:2),"Insufficient observations for role");
    }
    require(out.IsValid(),"Invalid phase snapshot");
    return out;
}
}
