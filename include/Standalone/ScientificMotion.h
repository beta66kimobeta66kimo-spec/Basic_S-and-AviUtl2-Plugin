// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ScientificGeometry.h"
#include "DatasetInspection.h"
#include "Application/DatasetRegistry.h"
#include <map>
#include <algorithm>
#include <cmath>

namespace Scientific3D::Geometry {
struct Motion {
 struct Key {double time;size_t object,index;uint64_t row;};
 struct Position {P xyz;uint64_t a,b;double alpha;size_t object;};
 std::vector<Key> keys;
 std::vector<size_t> offsets;
 std::vector<std::string> names;
 std::string unit,timeId;
 size_t initial=SIZE_MAX;
 bool identified=false,single=false;
 double time(size_t i)const{return keys.at(offsets.at(i)).time;}
 size_t count()const{return offsets.size()-1;}
 size_t frame(double t)const{
  if(!std::isfinite(t)||t<time(0)||t>time(count()-1))throw std::invalid_argument("Time outside data");
  auto i=std::upper_bound(keys.begin(),keys.end(),t,[](double x,const Key& k){return x<k.time;});
  return size_t(std::upper_bound(offsets.begin(),offsets.end(),size_t(i-keys.begin()-1))-offsets.begin()-1);
 }
 Model prepare(const Application::DatasetReadSnapshot& snap,uint64_t selected,std::stop_token token){
  const auto& d=snap.Dataset();
  if(d.rows.empty()||d.rows.size()>1000000)throw std::length_error("Animation supports 1..1000000 rows");
  auto find=[&](std::string name){
   size_t index=SIZE_MAX;
   for(size_t i=0;i<d.columns.size();++i){
    auto& c=d.columns[i];
    if(c.id!=name&&c.displayName!=name)continue;
    if(index!=SIZE_MAX)throw std::invalid_argument("Ambiguous animation columns");
    index=i;
   }
   return index;
  };
  auto t=find("Time"),id=find("ObjectID");
  if(t==SIZE_MAX)t=find("t");
  bool ode=snap.Id().value.starts_with("simulation.v1.")&&d.columns.size()==3&&d.columns[0].id=="t"&&d.columns[1].id=="x"&&d.columns[2].id=="v";
  bool custom=snap.Id().value.starts_with("simulation.v1.")&&d.sourceId==snap.Id().value&&d.lineage.size()==1&&
   d.lineage.front().sourceDatasetId=="model.user.v1."+d.sourceId&&d.columns.size()==3&&
   d.columns[0].id=="t"&&d.columns[1].id=="x"&&d.columns[2].id=="y";
  std::array<size_t,3> xyz{find("X"),find("Y"),find("Z")};
  if(ode||custom)xyz={0,1,2};
  if(t==SIZE_MAX||std::ranges::find(xyz,SIZE_MAX)!=xyz.end())throw std::invalid_argument("Need Time, X, Y, Z and optional ObjectID");
  timeId=d.columns[t].id;unit=d.columns[t].unit.value_or("unknown");
  identified=id!=SIZE_MAX;
  Model m;m.file=snap.Id().value;m.version=snap.Revision();m.id=m.file;
  m.format=custom?"Simulation (t,x,y)":ode?"Simulation (t,x,v)":"Observed XYZ";m.coordinates=(ode||custom)?"Time-embedded":"Feature";
  m.recipe="motion/v1 "+timeId+" "+(identified?d.columns[id].id:"no ObjectID");
  for(int k=0;k<3;++k){
   m.axisUnits[k]=d.columns[xyz[k]].unit;
   m.recipe+=" "+d.columns[xyz[k]].id;
  }
  std::map<std::string,size_t> objects;
  size_t bytes=0;
  for(auto& r:d.rows){
   if(token.stop_requested())throw std::runtime_error("cancelled");
   auto ts=DataModel::ExactNumericProjection(r.cells.at(t));
   if(!ts||!std::isfinite(*ts))throw std::invalid_argument("Missing or inexact time");
   size_t obj=0;
   if(identified){
    auto& c=r.cells.at(id);
    std::string s;
    if(auto x=c.IntegerValue())s=std::to_string(*x);
    else if(c.status==DataModel::DatasetCellStatus::Finite&&(c.payloadKind==DataModel::DatasetCellPayloadKind::Textual||c.payloadKind==DataModel::DatasetCellPayloadKind::Category))s=c.textValue;
    if(s.empty()||s.size()>256||s.find('\0')!=std::string::npos)throw std::invalid_argument("ObjectID requires text, category or Int64");
    auto [it,fresh]=objects.emplace(s,names.size());
    if(fresh){
     if((bytes+=s.size())>16000000)throw std::length_error("ObjectID budget");
     names.push_back(s);
    }
    obj=it->second;
   }
   P p{};bool valid=true;
   for(int k=0;k<3;k++){
    auto x=DataModel::ExactNumericProjection(r.cells.at(xyz[k]));
    if(!x||!std::isfinite(*x)){valid=false;break;}
    p[k]=*x;
   }
   keys.push_back({*ts,obj,valid?m.points.size():SIZE_MAX,r.stableId});
   if(!valid){m.excludedRows.push_back(r.stableId);continue;}
   if(m.points.empty())m.low=m.high=p;
   for(int k=0;k<3;++k){m.low[k]=std::min(m.low[k],p[k]);m.high[k]=std::max(m.high[k],p[k]);}
   m.points.push_back(p);m.sourceRows.push_back(r.stableId);
  }
  for(int k=0;k<3;++k)if(!std::isfinite(m.high[k]-m.low[k]))throw std::invalid_argument("Coordinate overflow");
  std::sort(keys.begin(),keys.end(),[](auto& a,auto& b){return std::tie(a.time,a.object,a.row)<std::tie(b.time,b.object,b.row);});
  for(size_t i=0;i<keys.size();i++){
   if(!i||keys[i].time!=keys[i-1].time)offsets.push_back(i);
   else if(identified&&keys[i].object==keys[i-1].object)throw std::invalid_argument("Duplicate object and time");
   if(keys[i].row==selected&&keys[i].index!=SIZE_MAX)initial=i;
  }
  offsets.push_back(keys.size());
  single=!identified&&count()==keys.size();
  if(initial==SIZE_MAX||!std::isfinite(time(count()-1)-time(0)))throw std::invalid_argument("Invalid selection or time span");
  return m;
 }
 // Only join adjacent frames with matching identity. A missing frame breaks the path.
 size_t next(size_t i,size_t f)const{
  if(f+1>=count()||(!identified&&!single))return SIZE_MAX;
  auto end=keys.begin()+offsets[f+2];
  auto j=std::lower_bound(keys.begin()+offsets[f+1],end,keys[i].object,[](auto& a,size_t b){return a.object<b;});
  return j!=end&&j->object==keys[i].object&&j->index!=SIZE_MAX?size_t(j-keys.begin()):SIZE_MAX;
 }
 std::vector<Position> positions(const Model& m,double t,bool linear)const{
  size_t f=frame(t);std::vector<Position> out;
  for(size_t i=offsets[f];i<offsets[f+1];i++){
   auto& a=keys[i];if(a.index==SIZE_MAX)continue;
   Position p{m.points.at(a.index),a.row,a.row,0,a.object};
   if(linear&&t!=a.time){
    auto j=next(i,f);if(j==SIZE_MAX)continue;
    auto& b=keys[j];p.b=b.row;p.alpha=(t-a.time)/(b.time-a.time);
    for(int k=0;k<3;k++)p.xyz[k]=std::lerp(p.xyz[k],m.points.at(b.index)[k],p.alpha);
   }
   out.push_back(p);
  }
  return out;
 }
};
}
