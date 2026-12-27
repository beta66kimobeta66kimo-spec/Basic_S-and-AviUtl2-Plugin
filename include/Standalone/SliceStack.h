// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Standalone/GeometryStudy.h"
#include "Application/DatasetRegistry.h"
#include <algorithm>
#include <numeric>
#include <unordered_map>

namespace Scientific3D::Geometry {
// Accept only the lossless, versioned grid contract. Row order and display order are immaterial.
inline bool GridSlice(const Application::DatasetRecord& r){
 const auto& d=r.dataset;
 return r.revision==1&&d.lineage.size()==1&&!d.sourceId.empty()&&d.lineage.front().sourceDatasetId==d.sourceId&&
  d.lineage.front().transformationId.starts_with("output="+r.id.value+";validated;plane-sample/v1 ")&&
  d.lineage.front().transformationId.find(";grid1 ")!=std::string::npos;
}
inline Model AssembleSlices(const std::vector<Application::DatasetReadSnapshot>& stack,Job job={}){
 auto require=[](bool ok){if(!ok)throw std::invalid_argument("Conflicting or incomplete slice metadata / voxel");};
 require(!stack.empty()&&stack.size()<=4096);
 const auto& first=stack.front().Dataset();
 require(first.columns.size()==5&&!first.sourceId.empty());
 Model out;ImageGrid grid;Field field;std::string spec;
 field.name=first.columns[4].displayName;field.components=1;
 std::vector<unsigned char> values;
 std::vector<uint64_t> bits;
 size_t n=0,observed=0,visited=0;
 uint64_t digest=14695981039346656037ull;
 std::ostringstream recipe;recipe<<"stack/v1 "<<first.sourceId<<" nearest no-fill";
 for(const auto& item:stack){
  job.poll();
  auto& d=item.Dataset();
  require(item.Revision()==1&&d.sourceId==first.sourceId&&d.columns==first.columns&&d.lineage.size()==1&&
          d.lineage.front().sourceDatasetId==d.sourceId&&!d.rows.empty());
  auto& op=d.lineage.front().transformationId;
  require(op.starts_with("output="+item.Id().value+";validated;plane-sample/v1 "));
  auto beg=op.find(";grid1 "),end=op.find(";unit=");
  require(beg!=op.npos&&end!=op.npos&&beg+7<end);
  auto params=op.substr(beg+7,end-beg-7);
  if(!n){
   spec=params;
   std::istringstream in(spec);in.imbue(std::locale::classic());in>>field.type;
   require(field.type=="Int16"||field.type=="UInt16");
   for(auto& x:grid.extent)in>>x;
   for(auto& x:grid.origin)in>>x;
   for(auto& x:grid.spacing)in>>x;
   std::string dir;require(bool(in>>dir)&&dir=="identity"&&(in>>std::ws).eof());
   n=1;
   for(int a=0;a<3;++a){
    int64_t len=int64_t(grid.extent[2*a+1])-grid.extent[2*a]+1;
    require(len>0&&len<=4096&&grid.spacing[a]>0&&std::isfinite(grid.spacing[a])&&std::isfinite(grid.origin[a]));
    grid.size[a]=size_t(len);n*=size_t(len);
   }
   require(n<=67108864);for(auto dim:grid.size)require(n/dim<=4194304);
   grid.signed16=field.type=="Int16";
   values.resize(2*n);bits.resize((n+63)/64);
   recipe<<";grid "<<spec;
   for(int k=0;k<3;k++)out.axisUnits[k]=first.columns[k].unit;
   field.unit=first.columns[4].unit.value_or("");
  }
  require(params==spec);
  recipe<<";slice="<<item.Id().value<<"@"<<item.Revision();
  for(const auto& row:d.rows){
   if(!(visited++%4096))job.poll();
   require(row.cells.size()==5);
   auto idx=row.cells[3].IntegerValue();
   require(idx&&*idx>=0&&size_t(*idx)<n&&row.stableId==uint64_t(*idx)+1);
   size_t j=size_t(*idx);auto p=grid.position(j);
   for(int k=0;k<3;k++)require(DataModel::ExactNumericProjection(row.cells[k])==p[k]);
   auto x=DataModel::ExactNumericProjection(row.cells[4]);
   require(x&&std::isfinite(*x)&&std::floor(*x)==*x&&*x>=(grid.signed16?-32768:0)&&*x<=(grid.signed16?32767:65535));
   auto val=uint16_t(int(*x));auto bit=uint64_t(1)<<(j%64);
   if(bits[j/64]&bit){require(values[2*j]==(val&255)&&values[2*j+1]==val/256);continue;}
   bits[j/64]|=bit;++observed;values[2*j]=val&255;values[2*j+1]=val/256;
   grid.minValue=observed==1?*x:std::min(grid.minValue,*x);
   grid.maxValue=observed==1?*x:std::max(grid.maxValue,*x);
  }
 }
 require(observed>0);
 grid.packed=std::make_shared<const std::vector<unsigned char>>(std::move(values));
 bool full=observed==n;
 out.file=(full?"Reconstructed volume ":"Observed only ")+std::to_string(observed)+"/"+std::to_string(n);
 out.format=full?"Volume":"Sparse samples";out.coordinates="ImageData XYZ";
 if(full)out.image=grid;
 if(!full&&observed>1000000)throw std::length_error("Sparse view exceeds one million observed points");
 size_t step=1;
 while(full&&((grid.size[0]-1)/step+2)*((grid.size[1]-1)/step+2)*((grid.size[2]-1)/step+2)>160000)++step;
 for(size_t j=0;j<n;++j){
  if(!(j%16384))job.poll();
  if(!(bits[j/64]&(uint64_t(1)<<(j%64))))continue;
  digest=((digest^j)*1099511628211ull^uint16_t(int(grid.scalar(j))))*1099511628211ull;
  if(step>1){
   size_t k=j;bool keep=true;
   for(auto dim:grid.size){size_t a=k%dim;k/=dim;if(a%step&&a+1!=dim)keep=false;}
   if(!keep)continue;
  }
  out.points.push_back(grid.position(j));out.sourceRows.push_back(j+1);field.values.push_back(grid.scalar(j));
 }
 out.fields.push_back(std::move(field));
 recipe<<";voxel-key="<<digest;
 Identify(out,recipe.str(),job);
 return out;
}
// Exact boundary of a union of occupied voxel boxes. Never infer a tissue threshold.
inline Model MaskSurface(const Model& volume,Job job={}){
 if(!volume.image||!volume.image->packed)throw std::invalid_argument("Complete grid required");
 const auto& g=*volume.image;
 if(g.count()>1000000)throw std::length_error("Mask exceeds 1M voxels");
 Model mesh;mesh.file="Voxel boundary";mesh.format="MaskSurface";mesh.coordinates=volume.coordinates;
 mesh.axisUnits=volume.axisUnits;mesh.unit=volume.unit;
 std::unordered_map<size_t,unsigned> corners;
 const size_t stride[]={1,g.size[0],g.size[0]*g.size[1]};
 for(size_t j=0;j<g.count();++j){
  if(j%2048==0)job.poll();
  auto value=g.scalar(j);
  if(value==0)continue;
  if(value!=1)throw std::invalid_argument("Expected binary 0/1 mask");
  std::array<size_t,3> c{};
  for(int d=0;d<3;++d)c[d]=j/stride[d]%g.size[d];
  for(int d=0;d<3;++d)for(int sign:{-1,1}){
   if(sign<0?c[d]>0:c[d]+1<g.size[d])
    if(g.scalar(sign<0?j-stride[d]:j+stride[d])==1)continue;
   if(mesh.triangles.size()>=500000)throw std::length_error("Mask exceeds 250k faces");
   unsigned ids[4];
   for(int t=0;t<4;++t){
    auto q=c;q[d]+=(sign>0);q[(d+1)%3]+=(t==1||t==2);q[(d+2)%3]+=(t>=2);
    size_t key=q[0]+(g.size[0]+1)*(q[1]+(g.size[1]+1)*q[2]);
    auto [it,fresh]=corners.emplace(key,unsigned(mesh.points.size()));
    if(fresh){
     P point{};
     for(int k=0;k<3;++k)point[k]=std::fma(double(g.extent[2*k])+double(q[k])-.5,g.spacing[k],g.origin[k]);
     mesh.points.push_back(point);
    }
    ids[t]=it->second;
   }
   if(sign<0)std::swap(ids[1],ids[3]);
   mesh.triangles.push_back({ids[0],ids[1],ids[2]});mesh.triangles.push_back({ids[0],ids[2],ids[3]});
  }
 }
 if(mesh.points.empty())throw std::invalid_argument("No occupied voxels");
 Identify(mesh,"voxel-faces/v1 outside=0 source="+volume.id+" "+volume.recipe,job);
 if(mesh.duplicate||mesh.degenerate)throw std::domain_error("Collapsed voxel geometry");
 return mesh;
}
} // namespace
