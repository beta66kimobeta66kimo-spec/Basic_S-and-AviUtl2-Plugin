// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Standalone/ScientificScene.h"
#include "StatisticalEngine.h"
#include "Application/ScientificSeries.h"
#include <unordered_map>
#include <charconv>

namespace Scientific3D {
inline Scene TimeCloud(const ScientificData::SolverResult& result,const std::string& third,std::stop_token token={}){
    const auto& t=result.series();
    auto s=Scatter(t.snapshot().Dataset(),{t.clockColumn().id,t.measure().id,third},token);
    s.applied.study.type=1;s.applied.study.source=t.snapshot().Id().value;
    s.applied.study.revision=t.snapshot().Revision();
    s.applied.study.columns={t.clockColumn().id,t.measure().id,third};
    return s;
}
// Order and swatches match the shader (0 denotes no assignment).
inline constexpr unsigned palette[]={0x888888,0x3377dd,0xe87024,0x18a272,0xbc57cd,
    0xd6aa24,0x19bccc,0xd54162,0x8572dd};
inline uint64_t Identity(const Statistics::Matrix& ids,size_t i){
    auto part=[&](size_t offset){
        auto x=ids.values.at(i*ids.columns+offset);
        if(!(x>=0&&x<=4294967295.&&std::floor(x)==x))throw std::invalid_argument("row ID");
        return uint64_t(x);
    };
    return (part(0)<<32)|part(1);
}
inline void Verify(const Statistics::Result& result,const Statistics::Input& source){
    const auto& p=result.provenance;
    if(!result.Ok()||p.source!=source.Id()||p.revision!=source.Revision())
        throw std::invalid_argument("stale");
}
inline std::string Percent(double ratio){
    if(!(ratio>=0&&ratio<=1))throw std::invalid_argument("ratio");
    char text[48];
    auto end=std::to_chars(text,text+sizeof(text),ratio*100,std::chars_format::general,5);
    if(end.ec!=std::errc{})throw std::invalid_argument("ratio");
    return std::string(text,end.ptr)+"%";
}
inline Scene Scores(const Statistics::Result& result,const Statistics::Input& source,Settings cfg,
                    std::stop_token stop={},std::atomic<unsigned>* progress=nullptr){
    Verify(result,source);
    if(!result.provenance.method.starts_with("pca."))throw std::invalid_argument("method");
    auto& scores=std::get<Statistics::Matrix>(result.outputs.at("scores"));
    auto& ids=std::get<Statistics::Matrix>(result.outputs.at("row.hi.lo"));
    if(scores.columns<3)throw std::underflow_error("PC3");
    if(scores.rows>limit||scores.rows>source.Dataset().rows.size()||scores.columns>32||
        scores.rows!=ids.rows||ids.columns!=2||ids.values.size()!=2*ids.rows||
        scores.values.size()!=scores.rows*scores.columns)throw std::invalid_argument("dimensions");
    Scene projected;
    for(size_t k=0;k<3;k++){
        const auto& cell=result.table.rows.at(k).cells.at(3);
        if(!cell.HasFiniteValue())throw std::invalid_argument("variance");
        projected.names[k]="PC"+std::to_string(k+1)+" ("+Percent(cell.value)+")";
        cfg.axes[k].label.clear();
    }
    size_t cursor=0;
    const auto& rows=source.Dataset().rows;
    projected.applied=cfg;
    auto scene=ProjectRows(std::move(projected),scores.rows,[&](size_t i,Point& p,uint64_t& id){
        id=Identity(ids,i);
        while(cursor<rows.size()&&rows[cursor].stableId!=id)++cursor;
        if(cursor==rows.size())throw std::invalid_argument("unknown score row");
        ++cursor;

        for(size_t j=0;j<3;j++){
            auto value=scores.values[i*scores.columns+j];
            if(!std::isfinite(value))throw std::invalid_argument("score");
            p[j]=value;
        }
        return true;
    },stop,progress);
    scene.excluded+=rows.size()-scores.rows;
    return scene;
}
inline void ApplyGroups(Scene& scene,const Statistics::Result& result,const Statistics::Input& source,
                  std::stop_token stop={}){
    Verify(result,source);
    if(!result.provenance.method.starts_with("cluster."))throw std::invalid_argument("method");
    auto& m=std::get<Statistics::Matrix>(result.outputs.at("row.hi.lo.cluster"));
    const auto& rows=source.Dataset().rows;
    if(m.columns!=3||m.rows>rows.size()||m.rows>limit||m.values.size()!=3*m.rows||
       scene.vertices.size()!=scene.rowIds.size())throw std::invalid_argument("membership");
    std::unordered_map<uint64_t,unsigned> labels;
    labels.reserve(m.rows);
    size_t cursor=0;
    for(size_t i=0;i<m.rows;++i){
        if(stop.stop_requested())throw std::runtime_error("cancel");
        auto id=Identity(m,i);
        while(cursor<rows.size()&&rows[cursor].stableId!=id)++cursor;
        auto group=m.values[i*3+2];
        if(group>8)throw std::out_of_range("palette");
        if(cursor==rows.size()||!(group>=1&&std::floor(group)==group)||!labels.emplace(id,unsigned(group)).second)
            throw std::invalid_argument("label");
        ++cursor;
    }
    scene.groups={};scene.grouped=true;
    for(size_t i=0;i<scene.vertices.size();i++){
        if(stop.stop_requested())throw std::runtime_error("cancel");
        auto it=labels.find(scene.rowIds[i]);
        auto label=it==labels.end()?0:it->second;
        ++scene.groups[label];
        scene.vertices[i].kind=float(palette[label]);
    }
}
}
