// SPDX-License-Identifier: GPL-3.0-only
#include "ScientificGeometry.h"
#include <algorithm>
#include <numbers>
#include <numeric>
#include <random>
#include <stdexcept>
#include <map>
#include <set>
#include <unordered_map>
#include <iomanip>
#include <sstream>

namespace Scientific3D::Geometry {
namespace {
P sub(P a,P b){for(int i=0;i<3;i++)a[i]-=b[i];return a;}
P add(P a,P b){for(int i=0;i<3;i++)a[i]+=b[i];return a;}
P mul(P a,double k){for(double& x:a)x*=k;return a;}
double dot(P a,P b){return std::inner_product(a.begin(),a.end(),b.begin(),0.);}
P cross(P a,P b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
double norm(P a){return std::hypot(a[0],a[1],a[2]);}
P unit(P a){
 double n=norm(a);
 if(!(n>1e-100&&std::isfinite(n)))throw std::domain_error("invalid direction");
 return mul(a,1/n);
}
uint64_t key(unsigned a,unsigned b){if(a>b)std::swap(a,b);return (uint64_t(a)<<32)|b;}
double twice(const Model& m,Face f){
 auto a=m.points.at(f[0]);
 return norm(cross(sub(m.points.at(f[1]),a),sub(m.points.at(f[2]),a)));
}
}
void Job::poll(unsigned p)const{
 if(token.stop_requested())throw std::runtime_error("cancelled");
 if(progress&&p<=100)progress(p);
}
void Validate(Model& m,Job job){
 job.poll();
 if(m.points.empty()||m.points.size()>1000000||m.triangles.size()>2000000)throw std::length_error("geometry budget");
 m.low=m.high=m.points[0];m.duplicate=m.boundary=m.nonmanifold=m.degenerate=m.components=m.badNormals=0;
 std::vector<unsigned> root(m.points.size());
 std::iota(root.begin(),root.end(),0);
 auto find=[&](unsigned i){while(root.at(i)!=i){root[i]=root[root[i]];i=root[i];}return i;};
 {
 std::set<P> unique;
 for(auto p:m.points){
  if(!(unique.size()%2048))job.poll();
  for(int j=0;j<3;j++){
   if(!std::isfinite(p[j])||std::abs(p[j])>1e50)throw std::domain_error("invalid coordinate");
   m.low[j]=std::min(m.low[j],p[j]);m.high[j]=std::max(m.high[j],p[j]);
  }
  if(!unique.insert(p).second)++m.duplicate;
 }}
 for(auto n:m.normals)if(!(norm(n)>0&&std::isfinite(norm(n))))++m.badNormals;
 std::unordered_map<uint64_t,unsigned> edges;
 size_t i=0;
 for(auto f:m.triangles){
  if(!(i++%2048))job.poll();
  if(!(twice(m,f)>0)){++m.degenerate;continue;}
  for(int j=0;j<3;j++){
   auto a=f[j],b=f[(j+1)%3];++edges[key(a,b)];root[find(a)]=find(b);
  }
 }
 for(auto& line:m.lines){
  if(line.size()<2)throw std::domain_error("short line");
  for(auto v:line)root[find(v)]=find(line.front());
 }
 for(auto [k,n]:edges){if(n==1)++m.boundary;if(n>2)++m.nonmanifold;}
 for(unsigned k=0;k<root.size();k++)if(find(k)==k)++m.components;
 for(auto& f:m.fields)if(!f.components||f.values.size()!=f.components*(f.cell?m.lines.size()+m.triangles.size():m.points.size()))throw std::domain_error("field size");
}
Section Cut(const Model& m,Plane pl,Job job,bool preview){
 job.poll();
 Section s;auto n=pl.normal=unit(pl.normal);s.plane=pl;
 if(!std::isfinite(norm(pl.origin)))throw std::domain_error("invalid origin");
 s.u=unit(cross(std::abs(n[2])>.9?P{0,1,0}:P{0,0,1},n));s.v=cross(n,s.u);
 if(m.triangles.empty())return s;
 double scale=norm(sub(m.high,m.low)),eps=scale*1e-13;
 std::vector<double> d;
 d.reserve(m.points.size());
 for(auto p:m.points){if(d.size()%2048==0)job.poll();double t=dot(sub(p,pl.origin),n);d.push_back(std::abs(t)<=eps?0:t);}
 struct Node{P p;std::vector<unsigned> next;bool used=false;};
 std::vector<Node> nodes;
 std::unordered_map<uint64_t,unsigned> ids;
 auto hit=[&](unsigned a,unsigned b){
  if(d[a]==0)b=a;
  auto [it,fresh]=ids.emplace(key(a,b),unsigned(nodes.size()));
  if(fresh){
   if(nodes.size()>=300000)throw std::length_error("section budget");
   P p=m.points[a];if(a!=b)p=add(p,mul(sub(m.points[b],p),d[a]/(d[a]-d[b])));
   nodes.push_back({p});
  }
  return it->second;
 };
 size_t count=0;
 for(auto f:m.triangles){
  if(!(count++%2048))job.poll();
  if(!d.at(f[0])&&!d.at(f[1])&&!d.at(f[2])){s.ambiguous=true;continue;}
  unsigned countHit=0,h[3]{};
  for(int i=0;i<3;i++){
   auto a=f[i],b=f[(i+1)%3];
   if(!d.at(a)||d[a]*d.at(b)<0)h[countHit++]=hit(a,b);
  }
  if(countHit==3){s.ambiguous=true;continue;}
  if(countHit!=2)continue;
  auto& adj=nodes[h[0]].next;
  if(adj.size()>8||nodes[h[1]].next.size()>8){s.ambiguous=true;continue;}
  if(std::find(adj.begin(),adj.end(),h[1])!=adj.end())continue;
  adj.push_back(h[1]);nodes[h[1]].next.push_back(h[0]);
 }
 for(unsigned i=0;i<nodes.size();i++){
  auto& a=nodes[i];
  if(a.next.size()>2)s.ambiguous=true;
  if(preview)for(auto j:a.next)if(j>i)s.paths.push_back({a.p,nodes[j].p});
 }
 if(preview)return s;
 if(s.ambiguous){
  s.paths.clear();
  for(unsigned i=0;i<nodes.size();i++)for(auto j:nodes[i].next)if(j>i)s.paths.push_back({nodes[i].p,nodes[j].p});
  return s;
 }
 for(size_t degree:{1,2})for(unsigned i=0;i<nodes.size();i++){
  if(nodes[i].used||nodes[i].next.size()!=degree)continue;
  auto& path=s.paths.emplace_back();unsigned prev=UINT_MAX,j=i;
  while(!nodes[j].used){
   auto& a=nodes[j];a.used=true;path.push_back(a.p);
   auto k=a.next.front();
   if(k==prev){if(a.next.size()==1)break;k=a.next.back();}
   prev=j;j=k;
  }
  if(j==i&&path.size()>=3){path.push_back(path.front());++s.closed;}else ++s.open;
 }
 if(!s.closed||s.open)return s;
 if(nodes.size()>10000){s.ambiguous=true;return s;}
 // Work relative to the first intersection to avoid cancellation at large offsets.
 P origin=s.paths.front().front();
 auto local=[&](P p){p=sub(p,origin);return P{dot(p,s.u),dot(p,s.v),0};};
 auto turn=[](P a,P b,P c){return cross(sub(b,a),sub(c,a))[2];};
 struct Edge{P a,b;size_t loop,index;};
 std::vector<Edge> segments;
 double total=0,length=0;P moment{};
 for(size_t l=0;l<s.paths.size();l++){
  auto& ring=s.paths[l];double area=0;P sum{};
  for(size_t j=1;j<ring.size();j++){
   auto a=local(ring[j-1]),b=local(ring[j]);
   if(norm(sub(a,b))<=eps){s.ambiguous=true;return s;}
   segments.push_back({a,b,l,j});
   double w=cross(a,b)[2];area+=w;sum=add(sum,mul(add(a,b),w));length+=norm(sub(a,b));
  }
  if(std::abs(area)<=eps*eps){s.ambiguous=true;return s;}
  bool hole=false;auto p=local(ring[0]);
  for(auto& other:s.paths)if(&other!=&ring)for(size_t j=1;j<other.size();j++){
   auto a=local(other[j-1]),b=local(other[j]);
   if((a[1]>p[1])!=(b[1]>p[1])&&p[0]<a[0]+(p[1]-a[1])*(b[0]-a[0])/(b[1]-a[1]))hole=!hole;
  }
  double sign=(area<0?-1.:1.)*(hole?-1:1);
  total+=sign*area;moment=add(moment,mul(sum,sign));
 }
 for(size_t i=0;i<segments.size();i++){
  if(i%64==0)job.poll();
  auto [a,b,l,h]=segments[i];
  for(size_t j=0;j<i;j++){
   auto [c,e,k,r]=segments[j];
   if(l==k&&(h==r+1||(r==1&&h+1==s.paths[l].size())))continue;
   auto separate=[&](int q){return std::max(a[q],b[q])<std::min(c[q],e[q])||std::max(c[q],e[q])<std::min(a[q],b[q]);};
   if(separate(0)||separate(1))continue;
   if(turn(a,b,c)*turn(a,b,e)<=0&&turn(c,e,a)*turn(c,e,b)<=0){s.ambiguous=true;return s;}
  }
 }
 if(total>0){
  s.area=total/2;s.perimeter=length;s.diameter=2*std::sqrt(s.area/std::numbers::pi);
  s.centroid=add(origin,add(mul(s.u,moment[0]/(3*total)),mul(s.v,moment[1]/(3*total))));
 }
 return s;
}

using namespace DataModel;
using Cell=DatasetCell;
static TypedDataset dataset(const Model& m,std::string op){
 TypedDataset t;t.origin=DatasetOrigin::Derived;
 t.sourceId=m.id+"@"+std::to_string(m.version);
 t.lineage.push_back({t.sourceId,op+";unit="+m.unit+";frame="+m.coordinates+";file="+m.file+";"+m.recipe});
 return t;
}
static TypedDataset sampleRows(const Model& m,Method method,size_t count,unsigned seed,Job job,const std::vector<size_t>* selected=nullptr){
 job.poll();
 bool surface=method==Method::Surface;
 if(!count||count>1000000||m.points.empty())throw std::length_error("sample count");
 auto t=dataset(m,"sample/v1;mode="+std::to_string(int(method))+";n="+std::to_string(count)+";seed="+std::to_string(seed));
 for(auto name:{"X","Y","Z"}){
  auto unit=m.axisUnits[t.columns.size()];
  if(!unit&&m.unit!="unknown")unit=m.unit;
  t.columns.push_back({name,name,DatasetColumnRole::Value,DatasetValueType::Numeric,unit});
 }
 std::string id=surface?"TriangleIndex0":"VertexIndex0";
 t.columns.push_back({id,id,DatasetColumnRole::Value,DatasetValueType::Int64});
 if(surface&&!m.materialIds.empty())t.columns.push_back({"Material","Material",DatasetColumnRole::Value,DatasetValueType::Textual});
 for(auto& f:m.fields)if(surface||!f.cell){
  for(unsigned k=0;k<f.components+(f.components==3);k++){
   auto label=f.name+(k==3?".norm":f.components==1?"":"."+std::to_string(k));
   t.columns.push_back({"field"+std::to_string(t.columns.size()),label});
  }
 }
 size_t stride=method==Method::Stride?count:1;
 const ImageGrid* volume=m.image&&m.image->packed?&*m.image:nullptr;
 if(volume&&!selected&&method!=Method::Stride)throw std::length_error("Large VTI: use voxel stride for <= 1000000 samples");
 if(!surface)count=selected?selected->size():((volume?volume->count():m.points.size())+stride-1)/stride;
 if(volume&&count>1000000)throw std::length_error("Increase voxel stride for <= 1000000 samples");
 if(count*t.columns.size()>6000000)throw std::length_error("sample memory budget");
 std::vector<double> cdf;
 if(surface){
  double sum=0;
  for(auto f:m.triangles){if(!(cdf.size()%4096))job.poll();sum+=twice(m,f);cdf.push_back(sum);}
  if(!(sum>0&&std::isfinite(sum)))throw std::domain_error("no surface");
 }
 std::mt19937 rng(seed);auto random=[&](){return (double(rng())+.5)/4294967296.;};
 std::set<P> seen;
 for(size_t i=0;i<count;i++){
  if(!(i%1024))job.poll(unsigned(i*100/count));
  size_t j=selected?selected->at(i):i*stride;Face f{unsigned(j),0,0};P w{1,0,0};
  if(surface){
   j=std::upper_bound(cdf.begin(),cdf.end(),random()*cdf.back())-cdf.begin();
   f=m.triangles.at(j);double a=std::sqrt(random()),b=random();w={1-a,a*(1-b),a*b};
  }
  auto value=[&](auto get){return surface?w[0]*get(f[0])+w[1]*get(f[1])+w[2]*get(f[2]):get(f[0]);};
  P p{};if(volume)p=volume->position(j);else for(int k=0;k<3;k++)p[k]=value([&](unsigned v){return m.points.at(v)[k];});
  if(method==Method::Unique&&!seen.insert(p).second)continue;
  DatasetRow r{t.rows.size()+1,{Cell::Finite(p[0]),Cell::Finite(p[1]),Cell::Finite(p[2]),Cell::Integer(j)}};
  if(volume||(selected&&m.sourceRows.empty()))r.stableId=j+1;else if(!surface&&!m.sourceRows.empty())r.stableId=m.sourceRows.at(j);
  if(surface&&!m.materialIds.empty())r.cells.push_back(Cell::Text(m.materials.at(m.materialIds.at(j))));
  for(auto& field:m.fields)if(surface||!field.cell){
   P vec{};
   for(unsigned k=0;k<field.components;k++){
    auto get=[&](size_t idx){return volume?volume->scalar(idx):field.values.at(idx*field.components+k);};
    double x=field.cell?get(j+m.lines.size()):value(get);
    if(k<3)vec[k]=x;
    if(std::isinf(x))throw std::overflow_error("Field interpolation overflow");
    r.cells.push_back(std::isnan(x)?Cell{DataModel::DatasetCellStatus::Undefined}:Cell::Finite(x));
   }
   if(field.components==3){
    double magnitude=norm(vec);
    if(std::isinf(magnitude))throw std::overflow_error("Vector magnitude overflow");
    r.cells.push_back(std::isnan(magnitude)?Cell{DataModel::DatasetCellStatus::Undefined}:Cell::Finite(magnitude));
   }
  }
  t.rows.push_back(std::move(r));
 }
 job.poll(100);return t;
}
TypedDataset Sample(const Model& m,Method method,size_t count,unsigned seed,Job job){
 return sampleRows(m,method,count,seed,job);
}
TypedDataset SamplePlane(const Model& m,Plane pl,Job job){
 job.poll();
 pl.normal=unit(pl.normal);
 if(!std::isfinite(norm(pl.origin))||!m.triangles.empty())throw std::invalid_argument("Expected point data");
 std::vector<size_t> rows;
 auto take=[&](size_t index){
  if(rows.size()>=1000000)throw std::length_error("Plane exceeds one million rows");
  rows.push_back(index);
 };
 std::ostringstream op;op.imbue(std::locale::classic());op<<std::setprecision(17)<<"plane-sample/v1";
 for(auto p:{pl.origin,pl.normal})for(double x:p)op<<" "<<x;
 if(m.image){
  // One nearest voxel per ray parallel to the strongest normal component in index space.
  auto& g=*m.image;P w{};
  int d=0;
  for(int i=0;i<3;++i){
   w[i]=pl.normal[i]*g.spacing[i];
   if(std::abs(w[i])>std::abs(w[d]))d=i;
  }
  int a=(d+1)%3,b=(d+2)%3;
  size_t step[]{1,g.size[0],g.size[0]*g.size[1]};
  double distance=dot(sub(pl.origin,m.low),pl.normal);
  op<<";nearest-axis="<<d;
  if(m.fields.size()==1&&m.fields[0].components==1&&!m.fields[0].cell&&(m.fields[0].type=="Int16"||m.fields[0].type=="UInt16")){
   op<<";grid1 "<<m.fields[0].type;
   for(int x:g.extent)op<<" "<<x;
   for(double x:g.origin)op<<" "<<x;
   for(double x:g.spacing)op<<" "<<x;
   op<<" identity";
  }
  for(size_t y=0;y<g.size[b];++y){
   job.poll();
   for(size_t x=0;x<g.size[a];++x){
    double q=std::round((distance-x*w[a]-y*w[b])/w[d]);
    if(q>=0&&q<g.size[d])take(x*step[a]+y*step[b]+size_t(q)*step[d]);
   }
  }
 }else{
  double eps=norm(sub(m.high,m.low))*1e-12;
  op<<";coplanar-tolerance="<<eps;
  for(size_t i=0;i<m.points.size();++i){
   if(!(i%4096))job.poll();
   if(std::abs(dot(sub(m.points[i],pl.origin),pl.normal))<=eps)take(i);
  }
 }
 if(rows.empty())throw std::domain_error("No source points on this plane");
 auto t=sampleRows(m,Method::Vertices,rows.size(),0,job,&rows);
 t.lineage=dataset(m,op.str()).lineage;
 return t;
}
TypedDataset Measure(const Model& m,const Section& s){
 auto t=dataset(m,"plane/v1;geometric research only");
 DatasetRow r{1};
 auto put=[&](std::string name,double x){t.columns.push_back({name,name});r.cells.push_back(std::isfinite(x)?Cell::Finite(x):Cell::Missing());};
 for(int j=0;j<3;j++){
  std::string ax(1,"XYZ"[j]);put("Origin"+ax,s.plane.origin[j]);put("Normal"+ax,s.plane.normal[j]);put("Centroid"+ax,s.valid()?s.centroid[j]:NAN);
 }
 put("Area",s.area);put("Perimeter",s.perimeter);put("EquivalentDiameter",s.diameter);put("Closed",double(s.closed));put("Open",double(s.open));
 t.columns.push_back({"Status","Status",DatasetColumnRole::Value,DatasetValueType::Textual});
 r.cells.push_back(Cell::Text(s.valid()?"closed":s.ambiguous?"ambiguous":s.open?"open":"empty"));
 t.rows.push_back(std::move(r));return t;
}
Plane ToWorld(Plane p,const std::array<P,3>& a,P translation){
 // A^-T n via scaled reciprocal basis. Preserve orientation under reflection.
 P n{},q=translation;
 for(int j=0;j<3;++j){
  P c=cross(unit(a[(j+1)%3]),unit(a[(j+2)%3]));
  double det=dot(c,unit(a[j]));
  if(!(std::abs(det)>1e-12))throw std::domain_error("Singular object transform");
  n=add(n,mul(c,(p.normal[j]/norm(a[j]))/det));
  q=add(q,mul(a[j],p.origin[j]));
 }
 for(double v:q)if(!std::isfinite(v))throw std::domain_error("Invalid transformed plane");
 return {q,unit(n)};
}
Plane Oblique::plane(double t)const{
 if(!(t>=0&&t<=1))throw std::invalid_argument("Invalid scan time");
 P n{0,0,1};
 for(int i=0;i<3;++i){
  if(!(std::abs(start[i])<=36000&&std::abs(finish[i])<=36000))throw std::invalid_argument("Invalid angle");
  double a=std::lerp(start[i],finish[i],t)*std::numbers::pi/180;
  int j=(i+1)%3,k=(i+2)%3;
  double x=n[j],y=n[k];
  n[j]=x*std::cos(a)-y*std::sin(a);
  n[k]=x*std::sin(a)+y*std::cos(a);
 }
 n=unit(n);
 P p=add(pivot,mul(n,std::lerp(offset0,offset1,t)));
 for(double x:p)if(!std::isfinite(x))throw std::invalid_argument("Invalid scan position");
 return {p,n};
}
std::string Oblique::encode()const{
 std::ostringstream out;out.imbue(std::locale::classic());
 out<<std::setprecision(17)<<local<<" "<<offset0<<" "<<offset1;
 for(auto p:{pivot,start,finish})for(double v:p)out<<" "<<v;
 return out.str();
}
Oblique Oblique::decode(std::string text){
 std::istringstream in(text);in.imbue(std::locale::classic());
 Oblique v;in>>v.local>>v.offset0>>v.offset1;
 for(auto p:{&v.pivot,&v.start,&v.finish})for(double& x:*p)in>>x;
 if(!in||!(in>>std::ws).eof())throw std::invalid_argument("Invalid oblique settings");
 v.plane(0);v.plane(1);return v;
}
Plane Scan::slice(double t,int axis)const{
 if(axis<0||axis>2||!(t>=0&&t<=1))throw std::invalid_argument("Invalid slice");
 if(orientation&&axis==2)return orientation->plane(bounce?1-std::abs(2*t-1):t);
 Plane p{at(t),{}};p.normal[axis]=1;return p;
}
P Scan::at(double t)const{
 if(!(t>=0&&t<=1))throw std::invalid_argument("Invalid scan time");
 if(bounce)t=1-std::abs(2*t-1);
 if(orientation)return orientation->plane(t).origin;
 P p{};
 for(int j=0;j<3;j++){
  double u=order.empty()?t:std::clamp(3*t-double(order.find("XYZ"[j])),0.,1.);
  p[j]=std::lerp(first[j],last[j],u);
 }
 return p;
}
void Scan::check(const Model& m)const{
 if(!order.empty()){
  auto sorted=order;std::sort(sorted.begin(),sorted.end());
  if(orientation||sorted!="XYZ")throw std::invalid_argument("Invalid scan sequence");
 }
 if(orientation){
  if(!(seconds>=.1&&seconds<=3600)||m.trajectory)throw std::invalid_argument("Invalid oblique scan");
  auto& o=*orientation;
  double span=norm(sub(m.high,m.low));
  if(!(std::abs(o.offset0)<=span&&std::abs(o.offset1)<=span))throw std::invalid_argument("Offset exceeds model diagonal");
  for(int j=0;j<3;++j)if(!(o.pivot[j]>=m.low[j]&&o.pivot[j]<=m.high[j]))throw std::invalid_argument("Pivot outside model");
  o.plane(0);o.plane(1);return;
 }
 if(first==last||!(seconds>=0.1&&seconds<=3600))throw std::invalid_argument("Scan duration 0.1..3600 s; select distinct endpoints");
 for(auto p:{first,last})for(int j=0;j<3;j++)
  if(!(m.low[j]<=p[j]&&p[j]<=m.high[j]))throw std::invalid_argument("Scan outside model");
}
Section MovingCut(const Model& m,Plane plane,Translation motion,double u,Job job){
 if(!(u>=0&&u<=1))throw std::invalid_argument("Invalid time");
 P shift{};
 for(int k=0;k<3;k++){
  shift[k]=motion.delta[k]*u;
  if(!std::isfinite(shift[k]))throw std::invalid_argument("Invalid translation");
  if(!motion.attached)plane.origin[k]-=shift[k];
 }
 auto s=Cut(m,plane,job);
 auto move=[&](P& p){for(int k=0;k<3;k++)p[k]+=shift[k];};
 move(s.plane.origin);
 if(s.valid())move(s.centroid);
 for(auto& path:s.paths)for(auto& p:path)move(p);
 return s;
}
TypedDataset ScanSeries(const Model& m,const Scan& scan,size_t frames,Job job,std::optional<Translation> motion){
 if(!motion)scan.check(m);
 else if(!scan.order.empty()||scan.orientation||scan.first!=scan.last||scan.seconds!=1||scan.bounce)throw std::invalid_argument("Use a fixed reference for translation");
 if(m.triangles.empty()||m.trajectory||m.image||m.version>INT64_MAX)throw std::invalid_argument("Surface required");
 if(frames<2||frames>1001||m.triangles.size()>200000000/(3*frames))throw std::length_error("Scan exceeds 200M triangle visits");
 auto t=dataset(m,scan.orientation?"oblique-scan/v1;X Y UV;even-odd":"orthogonal-scan/v1;world;even-odd");
 if(scan.orientation)t.lineage.front().transformationId+=";XYZ-deg "+scan.orientation->encode()+" bounce="+std::to_string(scan.bounce);
 if(!motion&&!scan.orientation){
  std::ostringstream path;path.imbue(std::locale::classic());
  path<<std::setprecision(17)<<";order="<<(scan.order.empty()?"parallel":scan.order)<<" seconds="<<scan.seconds<<" bounce="<<scan.bounce;
  for(auto p:{scan.first,scan.last})for(double x:p)path<<" "<<x;
  t.lineage.front().transformationId+=path.str();
 }
 if(motion){
  std::ostringstream op;op.imbue(std::locale::classic());
  op<<std::setprecision(17)<<";synthetic-translation/v1;"<<(motion->attached?"attached":"fixed");
  for(double x:motion->delta)op<<" "<<x;
  t.lineage.front().transformationId+=op.str();
 }
 for(size_t i=0;i<frames;i++){
  double u=double(i)/(frames-1);
  for(int j=0;j<3;j++){
   job.poll(unsigned(100*(3*i+j)/(frames*3)));
   Plane plane=scan.slice(u,j);
   auto section=MovingCut(m,plane,motion.value_or(Translation{}),u,{job.token});
   if(!section.closed||section.open||section.ambiguous){
    section.area=section.diameter=section.perimeter=NAN;
    if(section.closed)section.ambiguous=true;
   }
   auto one=Measure(m,section);
   if(!i&&!j){
    t.columns=one.columns;
    t.columns.push_back({"Time","Time (s)"});
    t.columns.back().unit="s";
    t.columns.push_back({"Axis","Axis",DatasetColumnRole::Value,DatasetValueType::Textual});
    t.columns.push_back({"Position","Slice position"});
    t.columns.push_back({"ObjectID","Object ID",DatasetColumnRole::Value,DatasetValueType::Textual});
    t.columns.push_back({"Revision","Geometry revision",DatasetColumnRole::Value,DatasetValueType::Int64});
    t.columns.push_back({"Unit","Length unit",DatasetColumnRole::Value,DatasetValueType::Textual});
   }
   auto& r=one.rows[0];r.stableId=3*i+j+1;
   r.cells.push_back(Cell::Finite(u*scan.seconds));
   r.cells.push_back(Cell::Text(scan.orientation&&j==2?"UV":std::string(1,"XYZ"[j])));
   r.cells.push_back(Cell::Finite(scan.orientation&&j==2?dot(sub(plane.origin,scan.orientation->pivot),plane.normal):section.plane.origin[j]));
   r.cells.push_back(Cell::Text(m.id));
   r.cells.push_back(Cell::Integer(int64_t(m.version)));
   r.cells.push_back(Cell::Text(m.unit));
   t.rows.push_back(std::move(r));
  }
 }
 job.poll(100);return t;
}
Plane Along(const Model& m,size_t line,double arc,double& length){
 auto& ids=m.lines.at(line);length=0;Plane result;bool found=false;
 if(!(arc>=0))throw std::domain_error("arc");
 for(size_t i=1;i<ids.size();i++){
  P p=m.points.at(ids[i-1]),v=sub(m.points.at(ids[i]),p);double d=norm(v);
  if(!d)continue;
  if(!found&&length+d>=arc){
   result={add(p,mul(v,(arc-length)/d)),unit(v)};found=true;
   if(length+d==arc)for(size_t j=i+1;j<ids.size();++j){
    auto next=sub(m.points.at(ids[j]),m.points.at(ids[i]));
    if(!norm(next))continue;
    result.normal=unit(add(result.normal,unit(next)));break;
   }
  }
  length+=d;
 }
 if(!found)throw std::domain_error("arc exceeds line");
 return result;
}
// A physical path measurement must not conflate branches, gaps or holes.
void RequireEnclosingRing(Section& section){
 if(!section.valid())return;
 bool inside=false;
 if(section.closed==1&&section.paths.size()==1){
  auto& ring=section.paths.front();
  for(size_t j=1;j<ring.size();++j){
   auto p=sub(ring[j-1],section.plane.origin),q=sub(ring[j],section.plane.origin);
   double y=dot(p,section.v),z=dot(q,section.v);
   if((y>0)!=(z>0)&&std::lerp(dot(p,section.u),dot(q,section.u),y/(y-z))>0)inside=!inside;
  }
 }
 if(!inside){section.area=section.perimeter=section.diameter=NAN;section.ambiguous=true;}
}
TypedDataset Profile(const Model& m,size_t line,size_t count,Job job){
 if(count<2||count>10000||m.triangles.size()*count>200000000)throw std::length_error("profile budget");
 if(m.trajectory||m.triangles.empty())throw std::invalid_argument("Select an imported path with a surface");
 double length;Along(m,line,0,length);
 auto t=dataset(m,"profile/v2;single-enclosing-loop;line="+std::to_string(line));
 std::optional<int64_t> branch;
 for(auto& f:m.fields)if(f.cell&&f.components==1&&(f.name=="BranchId"||f.name=="BranchID")){
  auto value=f.values.at(line);
  if(branch||!std::isfinite(value)||std::floor(value)!=value||std::abs(value)>9007199254740992.)throw std::domain_error("Invalid or ambiguous branch ID");
  branch=int64_t(value);
 }
 for(size_t i=0;i<count;i++){
  job.poll(unsigned(i*100/count));double a=length*(double(i)/(count-1));
  auto section=Cut(m,Along(m,line,a,length),job);
  RequireEnclosingRing(section);
  auto one=Measure(m,section);
  if(!i){
   t.columns=one.columns;
   t.columns.push_back({"BranchID","Branch ID",DatasetColumnRole::Value,DatasetValueType::Int64});
   for(auto key:{"SliceID","ContourCount","SourceVersion"})t.columns.push_back({key,key,DatasetColumnRole::Value,DatasetValueType::Int64});
   for(auto key:{"SourceModelID","Unit"})t.columns.push_back({key,key,DatasetColumnRole::Value,DatasetValueType::Textual});
   t.columns.push_back({"LineIndex0","Line index (0-based)",DatasetColumnRole::Value,DatasetValueType::Int64});
   t.columns.push_back({"ArcLength","Arc length"});
   if(m.unit!="unknown")t.columns.back().unit=m.unit;
  }
  DatasetRow r=one.rows[0];r.stableId=i+1;
  r.cells.push_back(branch?Cell::Integer(*branch):Cell::Missing());
  r.cells.push_back(Cell::Integer(i+1));r.cells.push_back(Cell::Integer(section.paths.size()));
  if(m.version>INT64_MAX)throw std::overflow_error("Version outside Int64");
  r.cells.push_back(Cell::Integer(m.version));r.cells.push_back(Cell::Text(m.id));r.cells.push_back(Cell::Text(m.unit));
  r.cells.push_back(Cell::Integer(line));r.cells.push_back(Cell::Finite(a));t.rows.push_back(std::move(r));
 }
 return t;
}
}
