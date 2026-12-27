// SPDX-License-Identifier: GPL-3.0-only
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "ScientificGeometry.h"
#include "Standalone/RegionBoundary.h"
#include "Standalone/ScientificMotion.h"
#include "Standalone/TemporalField.h"
#include "Standalone/GeometryStudy.h"
#include "Standalone/SliceStack.h"
#include "Application/Simulation.h"
#include "Application/EditorApplicationServices.h"
#include "Application/ProjectSerializer.h"
#include <numbers>
#include <fstream>
#include <iostream>
#include <chrono>
#include <iomanip>
using namespace Scientific3D::Geometry;
int main(int argc,char** argv){
 {
  Model m;m.points.resize(2);m.version=9;
  m.fields={{"F@2s","Float64",false,1,{5,NAN},"Pa"},{"F@0s","Float64",false,1,{1,4},"Pa"}};
  FieldTimeline seq(m,1,true);
  auto p=seq.sample(.5,true);
  assert(p.a==1&&p.b==0&&p.alpha==.25);
  assert(p.component(m,0)==2);
  assert(std::isnan(p.component(m,1)));
  assert(seq.sample(0,true).component(m,1)==4);
  assert(seq.sample(2,true).component(m,0)==5);
  assert(seq.sample(.5,false).component(m,0)==1);
  assert(m.version==9&&m.fields[1].values[0]==1);
  auto rejects=[](auto fn){try{fn();}catch(const std::invalid_argument&){return true;}return false;};
  assert(rejects([&]{seq.sample(-1,true);}));
  assert(rejects([&]{seq.sample(NAN,true);}));
  assert(rejects([&]{seq.sample(3,true);}));
  auto bad=m;bad.fields[0].unit="kPa";
  assert(rejects([&]{FieldTimeline t(bad,1,true);}));
  bad=m;bad.fields[0].values.pop_back();
  assert(rejects([&]{FieldTimeline t(bad,1,true);}));
  bad=m;bad.fields[0].name="F@0.0s";
  assert(rejects([&]{FieldTimeline t(bad,1,true);}));
  bad=m;bad.fields[0].cell=true;
  assert(rejects([&]{FieldTimeline t(bad,1,true);}));
  bad=m;bad.fields[0].unit=bad.fields[1].unit="";
  assert(rejects([&]{FieldTimeline t(bad,1,true);}));
  m.triangles.resize(1);
  m.fields={{"v@0s","Float64",true,3,{1,2,3},"m/s"},{"v@1s","Float64",true,3,{-1,4,5},"m/s"}};
  auto v=FieldTimeline(m,0,true).sample(.5,true);
  assert(v.component(m,0)==0&&v.component(m,1)==3&&v.component(m,2)==4);
 }

 {
  using namespace DataModel;
  using namespace Application;
  TypedDataset d;d.sourceId="motion";
  for(auto id:{"Time","ObjectID","X","Y","Z"})d.columns.push_back({id,id});
  d.columns[0].unit="s";d.columns[1].valueType=DatasetValueType::Int64;
  auto add=[&](double t,int k){
   auto n=DatasetCell::Finite;
   d.rows.push_back({d.rows.size()+1,{n(t),DatasetCell::Integer(9007199254740993LL+k),
      n(k?std::cos(t):t),n(k?std::sin(t):2*t),n(k?0:-t)}});
  };
  add(2,1);add(0,0);add(0,1);add(2,0);add(5,0);
  auto input=[&](){return DatasetReadSnapshot({{"motion"},L"Synthetic Data",1,d,{}});};
  Motion motion;auto m=motion.prepare(input(),2,{});
  auto p=motion.positions(m,.5,true);
  assert(p.size()==2&&motion.count()==3&&motion.names[1]=="9007199254740993");
  assert(p[1].a==2&&p[1].b==4&&p[1].alpha==.25&&p[1].xyz==P({.5,1,-.5}));
  assert(std::abs(p[0].xyz[0]-(.75+.25*std::cos(2.)))<1e-14&&p[0].xyz[0]!=std::cos(.5));
  assert(motion.positions(m,3,true).size()==1&&motion.positions(m,2,false).size()==2);
  if(argc==3&&std::string_view(argv[1])=="motion"){
   DatasetRegistry reg;EditorStateSession history;
   assert(reg.Create({{"motion"},L"Synthetic Data",1,d,{}}).Succeeded());
   for(int j=1;j<=2;j++){
    ScientificData::Config sim;sim.id="simulation.v1."+std::to_string(j);sim.revision=1;sim.rate=j;
    auto run=ScientificData::Solve(sim);
    assert(reg.Create({{sim.id},j==1?L"Oscillator A":L"Oscillator B",1,run.series().snapshot().Dataset(),{}}).Succeeded());
   }
   assert(history.CommitDatasetRegistry(reg,{}).Applied());
   WorkflowDocumentController workflow{Workflow::WorkflowId{"study"}};
   assert(ProjectSerializer::Save(CaptureBasicSDocument(history,workflow),argv[2]).IsSuccess());return 0;
  }
  d.rows[3].cells[2]=DatasetCell::Missing();
  Motion broken;auto gap=broken.prepare(input(),2,{});
  assert(broken.positions(gap,.5,true).size()==1&&broken.positions(gap,3,true).empty());
  add(5,0);bool duplicate=false;
  try{Motion{}.prepare(input(),2,{});}catch(const std::invalid_argument&){duplicate=true;}
  assert(duplicate);
 }
 if(argc==5&&std::string_view(argv[1])=="verify-chain"){
  using namespace Application;
  BasicSDocumentSnapshot before,after;
  assert(ProjectSerializer::Load(argv[2],before).IsSuccess()&&ProjectSerializer::Load(argv[3],after).IsSuccess());
  auto study=after.datasetBindings.scientific.study;
  assert(study.source=="geometry-2"&&study.revision==1&&study.model.count==10000);
  assert(before.datasets.OrderedIds()==after.datasets.OrderedIds());
  size_t analyses=0;
  for(auto& id:before.datasets.OrderedIds()){
   auto a=before.datasets.Resolve(id),b=after.datasets.Resolve(id);
   assert(a&&b&&*a==*b);
   if(!b->analysis.empty())++analyses;
  }
  assert(analyses>0);
  auto source=after.datasets.Resolve({study.source});assert(source&&source->revision==study.revision);
  auto& d=source->dataset;
  assert(d.columns.at(3).id=="TriangleIndex0"&&d.rows.size()==10000&&d.lineage.size()==1);
  auto fit=Scientific3D::AnalyzeXYZ(d,study.columns,study.model,true);
  std::ofstream out(argv[4]);out<<std::setprecision(17)<<"id,x,y,z,triangle,residual\n";
  for(size_t j=0;j<d.rows.size();++j){
   auto& row=d.rows[j];assert(fit.rows.at(j)==row.stableId);
   auto tri=row.cells[3].IntegerValue();assert(tri&&*tri>=0&&*tri<98238);
   auto x=row.cells[0].value,y=row.cells[1].value,z=row.cells[2].value;
   out<<row.stableId<<","<<x<<","<<y<<","<<z<<","<<*tri<<","<<z-fit.predict(x,y)<<'\n';
  }
  assert(out.good());
  auto changed=d;changed.rows[0].cells[2].value+=10;
  auto reg=after.datasets;
  assert(reg.Replace({study.source},1,changed).Succeeded());
  EditorStateSession session;
  session.ReplaceDatasetRegistry(after.datasets,{});
  assert(session.CommitDatasetRegistry(reg,{}).Applied());
  auto rev=[&]{return session.Datasets().Resolve({study.source})->revision;};
  assert(rev()==2&&session.Undo()&&rev()==1&&session.Redo()&&rev()==2);
  bool rejected=false;
  try{Scientific3D::AnalyzeXYZ(changed,study.columns,study.model,true);}catch(const std::exception&){rejected=true;}
  assert(rejected);
  auto refit=Scientific3D::AnalyzeXYZ(changed,study.columns,study.model,false);
  assert(refit.model.beta!=fit.model.beta);
  std::cout<<std::setprecision(17)<<"verified rows 10000 analyses "<<analyses<<" SSE "<<fit.model.sse<<" updated "<<refit.model.sse<<"\n";
  return 0;
 }
 if(argc==3&&std::string_view(argv[1])=="field-check"){
  auto m=Load(std::filesystem::path(argv[2]),{});
  FieldTimeline timeline(m,0,true);
  std::cout<<"t,point,x,y,z,a,b,alpha,value,version\n"<<std::setprecision(17);
  for(double t:{0.,.125,.25,.5,.875,1.}){
   auto sample=timeline.sample(t,true);
   for(size_t i=0;i<m.points.size();++i){
    std::cout<<t<<","<<i;
    for(auto x:m.points[i])std::cout<<","<<x;
    std::cout<<","<<sample.a<<","<<sample.b<<","<<sample.alpha<<","<<sample.component(m,i)<<","<<m.version<<"\n";
   }
  }
  return 0;
 }
 if(argc==2&&std::string_view(argv[1])=="motion-bench"){
  using namespace Application;using namespace DataModel;using Clock=std::chrono::steady_clock;
  auto ms=[](auto t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();};
  std::cout<<"rows,mode,prepare_ms,iteration,position_ms,count\n";
  for(size_t n:{10000,100000,1000000})for(int multi:{0,1}){
   TypedDataset d;d.sourceId="bench";
   for(auto id:{"Time","ObjectID","X","Y","Z"})d.columns.push_back({id,id});
   d.columns[0].unit="s";d.columns[1].valueType=DatasetValueType::Int64;
   for(size_t j=0;j<n;j++){
    double t=multi?double(j/(n/10)):double(j)/100;
    auto num=DatasetCell::Finite;
    d.rows.push_back({j+1,{num(t),DatasetCell::Integer(multi?j%(n/10):0),num(t),num(2*t),num(-t)}});
   }
   DatasetReadSnapshot input({{"bench"},L"Synthetic Data",1,std::move(d),{}});
   auto start=Clock::now();Motion motion;
   auto m=motion.prepare(input,1,{});auto elapsed=ms(start);
   for(int i=0;i<=30;i++){
    double t=motion.time(motion.count()-1)*(i+.25)/31;
    start=Clock::now();auto points=motion.positions(m,t,true);auto dur=ms(start);
    assert(points.size()==(multi?n/10:1)&&std::abs(points.back().xyz[0]-t)<1e-10);
    std::cout<<n<<","<<(multi?"cloud":"trajectory")<<","<<elapsed<<","<<i<<","<<dur<<","<<points.size()<<std::endl;
   }
  }
  return 0;
 }
 DataModel::TypedDataset savedOrthogonal;
 {
  #define I3_WIDE_IMPL(x) L##x
  #define I3_WIDE(x) I3_WIDE_IMPL(x)
  auto image=Load(std::filesystem::path(I3_WIDE(__FILE__)).parent_path()/"I4Grid.vti");
  assert(image.image&&image.points.size()==12&&image.triangles.empty());
  assert(image.points.front()==P({.5,4,3})&&image.points[7]==P({1,4,7}));
  assert(image.fields.at(0).values[7]==2&&image.fields[0].values[0]==-5);
  auto binary=Load(std::filesystem::path(I3_WIDE(__FILE__)).parent_path()/"I4Binary.vti");
  assert(image.points==binary.points&&image.fields[0].values==binary.fields.at(0).values);
  auto xy=SamplePlane(image,{{.5,4,3},{0,0,1}});
  assert(xy.IsValid()&&xy.rows.size()==6&&xy.rows[5].cells[4].value==0);
  auto record=[](DataModel::TypedDataset data,std::string id){
   data.lineage.front().transformationId="output="+id+";validated;"+data.lineage.front().transformationId;
   return Application::DatasetRecord{{id},L"Plane",1,std::move(data),{}};
  };
  {
   auto a=record(xy,"a"),b=record(SamplePlane(image,{{.5,4,7},{0,0,1}}),"b");
   assert(GridSlice(a)&&GridSlice(b));
   using Snap=Application::DatasetReadSnapshot;
   auto partial=AssembleSlices({Snap(a),Snap(a)});
   assert(!partial.image&&partial.points.size()==6);
   auto full=AssembleSlices({Snap(b),Snap(a)});
   assert(full.image&&full.id!=image.id&&full.points==image.points);
   for(int k=0;k<12;k++)assert(full.image->scalar(k)==k-5);
   assert(SamplePlane(full,{{1,4,3},{1,0,0}}).rows.size()==4);
   auto bad=a;bad.dataset.rows[0].cells[4]=DataModel::DatasetCell::Finite(42);
   try{AssembleSlices({Snap(a),Snap(bad)});assert(false);}catch(const std::invalid_argument&){}
   bad=a;bad.revision=2;
   try{AssembleSlices({Snap(bad)});assert(false);}catch(const std::invalid_argument&){}
   std::stop_source stopped;stopped.request_stop();
   try{AssembleSlices({Snap(a)},{stopped.get_token()});assert(false);}catch(const std::runtime_error&){}
   try{MaskSurface(full);assert(false);}catch(const std::invalid_argument&){}
   for(int n:{12,24})for(int shape=0;shape<4;++shape){
    double h=4./n,pi=std::numbers::pi;
    Model data;ImageGrid grid;grid.size.fill(size_t(n));grid.spacing.fill(h);grid.origin.fill(-2+h/2);
    data.fields.push_back({"mask","UInt16",false,1,{},{}});
    for(int k=0;k<3;++k)grid.extent[2*k+1]=n-1;
    data.image=grid;
    size_t inside=0;
    for(size_t j=0;j<grid.count();++j){
     auto p=grid.position(j);auto [x,y,z]=p;double r=x*x+y*y+z*z;
     bool hit=shape==0?std::max({std::abs(x),std::abs(y),std::abs(z)})<1:
              shape==1?r<=1:shape==2?x*x/2.25+y*y+4*z*z<=1:r<=1&&r>=.25;
     data.points.push_back(p);data.fields[0].values.push_back(hit?1:0);inside+=hit;
    }
    Identify(data,"binary-grid",{});
    for(int d:{0,2}){
     P axis{};axis[d]=1;
     std::vector<Snap> stack;
     for(int k=0;k<n;++k){
      P origin{};origin[d]=grid.origin[d]+k*h;
      stack.emplace_back(record(SamplePlane(data,{origin,axis}),"slice"+std::to_string(k)));
      if(k+1==n/2){
       auto half=AssembleSlices(stack);
       assert(!half.image&&half.points.size()==grid.count()/2);
      }
     }
     auto volume=AssembleSlices(stack);
     assert(volume.image&&volume.image->size==grid.size);
     for(size_t j=0;j<grid.count();++j){
      assert(volume.image->position(j)==data.points[j]);
      assert(volume.image->scalar(j)==data.fields[0].values[j]);
     }
     auto surface=MaskSurface(volume);
     assert(!surface.degenerate&&!surface.boundary&&!surface.nonmanifold);
     double measured=0,area=0;
     for(auto f:surface.triangles){
      auto p=surface.points[f[0]],q=surface.points[f[1]],r=surface.points[f[2]];
      measured+=(p[0]*(q[1]*r[2]-q[2]*r[1])+p[1]*(q[2]*r[0]-q[0]*r[2])+p[2]*(q[0]*r[1]-q[1]*r[0]))/6;
      area+=h*h/2;
     }
     assert(std::abs(measured-inside*h*h*h)<1e-9);
     double analytic=shape==0?8:shape==1?4*pi/3:shape==2?pi:7*pi/6;
     std::cout<<"mask n shape axis volume rel_error face_area "<<n<<" "<<shape<<" "<<d<<" "<<measured<<" "<<(measured/analytic-1)<<" "<<area<<"\n";
     if(shape==0)assert(Cut(surface,{{0,0,h*.25},{0,0,1}}).valid());
    }
   }
  }
  auto uv=SamplePlane(binary,{{.5,4,3},{-4,0,1}});
  assert(uv.IsValid()&&uv.rows.size()==6&&uv.rows[2].stableId==9&&uv.rows[2].cells[4].value==3);
  try{SamplePlane(image,{{0,0,30},{0,0,1}});assert(false);}catch(const std::domain_error&){}
  auto cloud=image;cloud.image.reset();
  assert(SamplePlane(cloud,{{.5,4,3},{-4,0,1}}).rows.size()==4);
  auto pathModel=Load(std::filesystem::path(I3_WIDE(__FILE__)).parent_path()/"I3SyntheticPath.vtp");
  {
   Model bounds;bounds.low={0,1,2};bounds.high={6,7,8};
   Scan ordered{bounds.low,bounds.high};ordered.order="ZXY";ordered.check(bounds);
   assert(ordered.at(1./6)==P({0,1,5})&&ordered.at(.5)==P({3,1,8})&&ordered.at(5./6)==P({6,4,8}));
   ordered.bounce=true;assert(ordered.at(.25)==ordered.at(.75)&&ordered.at(1)==bounds.low);
   ordered.order="ZZX";try{ordered.check(bounds);assert(false);}catch(const std::invalid_argument&){}
  }
  Scan sweep{{0,0,.25},{0,0,.75},4,true};
  assert(sweep.at(.5)==sweep.last&&sweep.at(1)==sweep.first);
  auto series=ScanSeries(pathModel,sweep,5);
  assert(series.IsValid()&&series.rows.size()==15);
  for(size_t i=0;i<5;i++){
   auto& row=series.rows[3*i+2].cells;
   assert(std::abs(row[9].value-4)<1e-12&&std::abs(row[10].value-8)<1e-12);
   assert(row[15].value==i&&row[17].value==sweep.at(i*.25)[2]);
   assert(row[18]==DataModel::DatasetCell::Text(pathModel.id));
  }
  std::stop_source quit;quit.request_stop();
  try{ScanSeries(pathModel,sweep,5,{quit.get_token()});assert(false);}catch(const std::exception&){}
  {
   using Region=Scientific3D::ScientificRegion;
   Region region;region.size={4,4,4};region.center={5,6,7};region.angles={37,20,50};
   auto volume=[&](const Model& shape){
    double six=0;
    for(auto [i,j,k]:shape.triangles){
     auto a=shape.points[i],b=shape.points[j],c=shape.points[k];
     for(int d=0;d<3;d++){a[d]-=region.center[d];b[d]-=region.center[d];c[d]-=region.center[d];}
     for(int d=0;d<3;d++){
      int e=(d+1)%3,f=(d+2)%3;six+=a[d]*(b[e]*c[f]-b[f]*c[e]);
     }
    }
    return six/6;
   };
   auto box=RegionBoundary(region,pathModel);
   assert(std::abs(volume(box)-64)<1e-10);
   auto moving=ScanSeries(box,{region.center,region.center,1},3,{},Translation{{10,0,0},false});
   auto local=ScanSeries(box,{region.center,region.center,1},3,{},Translation{{10,0,0},true});
   assert(moving.rows[6].cells[9]==DataModel::DatasetCell::Missing());
   assert(local.rows[6].cells[17].value==15);
   assert(std::abs(local.rows[6].cells[9].value-local.rows[0].cells[9].value)<1e-10);
   region.shape=Region::Sphere;
   {
    const double pi=std::numbers::pi;
    Scan plan{region.center,region.center,2,true,Oblique{region.center,{0,0,0},{32,61,87},.37,.37}};
    auto& o=*plan.orientation;
    auto sphere=RegionBoundary(region,pathModel,128);
    auto hollow=RegionBoundary(region,pathModel,128,1);
    plan.check(sphere);
    assert(plan.at(0)==plan.at(1)&&Oblique::decode(o.encode()).encode()==o.encode());
    auto refA=pi*(4-.37*.37),refC=2*pi*std::sqrt(4-.37*.37);
    for(double t:{0.,.125,.25,.375,.5}){
     auto p=plan.slice(t,2);
     auto s=Cut(sphere,p),h=Cut(hollow,p);
     std::cout<<std::setprecision(15)<<"sphere128 "<<t<<" area "<<s.area<<" delta "<<s.area-refA<<" perimeter "<<s.perimeter<<" delta "<<s.perimeter-refC<<" shell "<<h.area<<std::endl;
     assert(s.valid()&&std::abs(s.area/refA-1)<.002&&std::abs(s.perimeter/refC-1)<.002);
     assert(h.closed==2&&std::abs(h.area/(3*pi)-1)<.003);
    }
    auto data=ScanSeries(sphere,plan,3);
    assert(data.IsValid()&&data.rows[2].cells[16]==DataModel::DatasetCell::Text("UV"));
    assert(std::abs(data.rows[5].cells[17].value-.37)<1e-13);
    assert(!Cut(sphere,{{5,6,10},{0,0,1}}).valid());
    assert(!Cut(sphere,{{5,6,9},{0,0,1}}).valid());
    o.offset1=-.25;
    assert(Cut(box,plan.slice(.125,2)).valid());
    auto transformed=ToWorld({{1,2,0},{1,1,0}},{{{0,2,0},{-3,0,0},{0,0,1}}},{1,2,3});
    assert((transformed.origin==P{-5,4,3})&&std::abs(transformed.normal[0]+2/std::sqrt(13.))<1e-14);
    auto ell=region;ell.shape=Region::Ellipsoid;ell.size={4,6,8};ell.angles={0,0,0};
    auto e=RegionBoundary(ell,pathModel,128);
    o.offset0=o.offset1=0;
    auto plane=plan.slice(.31,2);auto n=plane.normal;
    auto expected=24*pi/std::hypot(2*n[0],3*n[1],4*n[2]);
    auto cut=Cut(e,plane);
    std::cout<<"ellipsoid "<<cut.area<<" delta "<<cut.area-expected<<std::endl;
    assert(std::abs(cut.area/expected-1)<.003);
    o.finish[2]=NAN;
    try{plan.check(e);assert(false);}catch(const std::invalid_argument&){}
   }
   double ref=28*std::numbers::pi/3,last=ref;
   for(auto n:{16,32,64,128}){
    auto shell=RegionBoundary(region,pathModel,n,1);
    auto err=std::abs(volume(shell)-ref);
    assert(shell.components==2&&err<last);last=err;
    auto slice=Cut(shell,{region.center});
    assert(slice.valid()&&slice.closed==2&&std::abs(slice.area-3*std::numbers::pi)<1000./n/n);
    std::cout<<"shell "<<n<<" "<<std::setprecision(17)<<volume(shell)<<" "<<slice.area<<std::endl;
   }
   assert(last/ref<.002);
   try{RegionBoundary(region,pathModel,32,2);assert(false);}catch(const std::invalid_argument&){}
   region.shape=Region::Ellipsoid;region.size={2,4,6};
   assert(std::abs(volume(RegionBoundary(region,pathModel,64))-8*std::numbers::pi)<.12);
  }
  auto profile=Profile(pathModel,0,5);
  assert(profile.IsValid()&&profile.rows.size()==5);
  for(size_t i=0;i<5;i++){
   auto& cells=profile.rows[i].cells;
   assert(cells.back().value==i*.25&&cells[15].IntegerValue()==42);
   assert(cells[16].IntegerValue()==i+1&&cells[17].IntegerValue()==1&&cells[18].IntegerValue()==1);
   assert(cells[19]==DataModel::DatasetCell::Text(pathModel.id));
   assert(std::abs(cells[11].value-4/std::sqrt(std::numbers::pi))<1e-12);
   assert(std::abs(cells[9].value-4)<1e-12&&std::abs(cells[10].value-8)<1e-12);
  }
 }
 {
  using namespace DataModel;
  TypedDataset d;d.sourceId="xyz";
  Scientific3D::Study study;study.type=1;study.source="xyz";study.columns={"X","Y","Z"};study.revision=7;study.samples=11;
  for(auto id:study.columns)d.columns.push_back({id,id,DatasetColumnRole::Value,DatasetValueType::Numeric,"cm"});
  for(int j=0;j<25;j++){
   double x=j%5,y=j/5;
   d.rows.push_back({(1ull<<54)+j,{DatasetCell::Finite(x),DatasetCell::Finite(y),j==7?DatasetCell::Missing():DatasetCell::Finite(x*x+2*y+3)}});
  }
  auto cloud=StudyModel(study,d);
  auto back=Sample(cloud,Method::Vertices,1,0);
  assert(back.IsValid()&&back.rows.size()==24&&cloud.coordinates=="Feature"&&cloud.excludedRows.at(0)==d.rows[7].stableId);
  for(size_t j=0;j<24;j++){
   auto& row=d.rows[j+(j>=7)];
   assert(row.stableId==back.rows[j].stableId);
   for(int k=0;k<3;k++)assert(back.columns[k].unit==d.columns[k].unit&&back.rows[j].cells[k]==row.cells[k]);
  }
  {
   auto flat=d;
   for(size_t i=0;i<flat.rows.size();i++){
    auto& c=flat.rows[i].cells;c[0]=DatasetCell::Finite(2+(i==12?.24:0));c[2]=DatasetCell::Finite(i%5);
   }
   if(argc==3&&std::string_view(argv[1])=="tls"){
    using namespace Application;
    DatasetRegistry reg;EditorStateSession history;
    assert(reg.Create({{"xyz"},L"Physical XYZ",7,flat,{}}).Succeeded());
    assert(history.CommitDatasetRegistry(reg,{}).Applied());
    WorkflowDocumentController workflow{Workflow::WorkflowId{"study"}};
    auto state=CaptureBasicSDocument(history,workflow);
    state.datasetBindings.scientific.study=study;
    assert(ProjectSerializer::Save(state,argv[2]).IsSuccess());return 0;
   }
   auto tls=OrthogonalStudy(study,flat);
   auto projections=Sample(tls,Method::Vertices,1,0);
   assert(projections.IsValid()&&projections.rows.size()==25);
   assert(projections.lineage.front().transformationId.find("orthogonal/v1 center")!=std::string::npos);
   if(argc==3&&std::string_view(argv[1])=="verify-tls"){
    Application::BasicSDocumentSnapshot state;
    assert(Application::ProjectSerializer::Load(argv[2],state).IsSuccess());
    auto r=state.datasets.Resolve({"geometry-1"});assert(r&&r->dataset.rows==projections.rows);
    assert(r->dataset.sourceId==projections.sourceId);
    assert(r->dataset.lineage.front().transformationId.find(tls.recipe)!=std::string::npos);
    return 0;
   }
   savedOrthogonal=projections;
   for(size_t i=0;i<25;i++){
    auto& cells=projections.rows[i].cells;
    assert(std::abs(cells[0].value-2.0096)<1e-12);
    assert(std::abs(cells[4].value-(i==12?.2304:-.0096))<1e-12);
    assert(cells[5].value==std::abs(cells[4].value));
   }
  }
  for(unsigned order:{1,2}){
   Scientific3D::SurfaceModel spec;spec.kind=order;
   auto fit=Scientific3D::AnalyzeXYZ(d,study.columns,spec);
   study.model=fit.model;
   auto grid=StudyModel(study,d);
   assert(grid.excludedRows==cloud.excludedRows);
   auto sampled=Sample(grid,Method::Surface,500,178);
   auto repeat=Sample(grid,Method::Surface,500,178);
   assert(sampled==repeat&&grid.triangles.size()==200&&study.model==fit.model);
   auto round=StudyModel(Scientific3D::Study{.type=1,.source="sample",.revision=1,.columns={"X","Y","Z"}},sampled);
   for(size_t j=0;j<500;j++){
    auto p=round.points[j];auto f=grid.triangles.at(*sampled.rows[j].cells[3].IntegerValue());
    auto a=grid.points.at(f[0]),b=grid.points.at(f[1]),c=grid.points.at(f[2]);
    assert(std::abs(p[2]-fit.predict(p[0],p[1]))<=(order==1?1e-11:.040000001));
    double det=(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);
    double u=((p[0]-a[0])*(c[1]-a[1])-(p[1]-a[1])*(c[0]-a[0]))/det;
    double v=((b[0]-a[0])*(p[1]-a[1])-(b[1]-a[1])*(p[0]-a[0]))/det;
    assert(u>=-1e-10&&v>=-1e-10&&u+v<=1.00000001&&std::abs(p[2]-((1-u-v)*a[2]+u*b[2]+v*c[2]))<1e-10);
   }
  }
  Scientific3D::Study fn;fn.type=4;fn.formula={L"t",L"sin(t)",L"cos(t)"};
  auto line=Generated(fn);assert(line.lines.size()==1&&line.trajectory&&line.points.front()[0]==-3);
  fn.type=3;fn.formula={L"x+y",L"",L""};auto surface=Generated(fn);
  assert(surface.points.size()==65*65&&surface.points.front()[2]==-6);
  Scientific3D::Simulation sim;sim.id="simulation.v1.1";sim.revision=1;sim.oscillator=true;
  auto trajectory=Trajectory(ScientificData::Solve(sim));
  assert(trajectory.trajectory&&trajectory.lines.size()==1&&trajectory.points.front()[0]==sim.start&&trajectory.points.back()[0]==sim.end);
 }
 Model m;m.id="tube";
 auto tube=[&](double radius){
  unsigned base=unsigned(m.points.size());
  for(unsigned i=0;i<128;i++){
   double t=i*std::numbers::pi/64;
   for(double z:{-1.,1.})m.points.push_back({radius*cos(t),radius*sin(t),z});
   auto a=base+i*2,b=base+((i+1)%128)*2;
   m.triangles.push_back({a,b,b+1});m.triangles.push_back({a,b+1,a+1});
  }
 };
 tube(3);Validate(m);auto r=Cut(m,{});
 {
  auto single=m;
  single.points.insert(single.points.end(),{{0,0,-.75},{0,0,0},{0,0,.75}});
  single.lines={{256,257,257,258}};
  auto pathResult=Profile(single,0,3);
  assert(pathResult.IsValid()&&pathResult.rows[1].cells.back().value==.75);
  assert(pathResult.rows[1].cells[15].status==DataModel::DatasetCellStatus::Missing);
  single.lines.push_back({256,257,256});
  try{Profile(single,1,3);assert(false);}catch(const std::domain_error&){}
  assert(std::abs(pathResult.rows[1].cells[9].value-9*std::numbers::pi)<.012);
 }
 auto oblique=Cut(m,{{},{.2,0,1}});
 assert(oblique.valid()&&std::abs(oblique.area-r.area*std::sqrt(1.04))<1e-9);
 try{Cut(m,{{},{}});assert(false);}catch(const std::domain_error&){}
 assert(r.closed==1&&std::abs(r.area-9*std::numbers::pi)<.012);
 tube(1);Validate(m);r=Cut(m,{});
 assert(r.closed==2&&std::abs(r.area-8*std::numbers::pi)<.011&&std::abs(r.centroid[0])<1e-12);
 assert(Measure(m,r).IsValid());
 assert(!Cut(m,{{},{1,0,0}}).valid());
 auto t=Sample(m,Method::Surface,10000,123);assert(t.IsValid());
 size_t large=0;
 for(auto& row:std::as_const(t.rows))if(std::hypot(row.cells[0].value,row.cells[1].value)>2)++large;
 assert(large>7300&&large<7700);
 std::stop_source cancel;cancel.request_stop();
 try{Cut(m,{},{cancel.get_token()});assert(false);}catch(const std::runtime_error&){}
 auto path=std::filesystem::temp_directory_path()/("basic-s-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".obj");
 std::ofstream(path)<<"v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nusemtl gold\nf -4 -3 -2 -1\n";
 auto obj=Load(path);assert(obj.triangles.size()==2&&obj.materialIds[1]==1);
 path.replace_extension(".ply");
 std::ofstream(path)<<"ply\nformat ascii 1.0\nelement vertex 3\nproperty float x\nproperty float y\nproperty float z\nelement face 1\nproperty list uchar int vertex_indices\nend_header\n0 0 0\n1 0 0\n0 1 0\n3 0 1 2\n";
 assert(Load(path).boundary==3);
 path.replace_extension(".stl");
 std::ofstream(path)<<"solid plane\nfacet normal 0 0 1\nouter loop\nvertex 0 0 0\nvertex 1 0 0\nvertex 0 1 0\nendloop\nendfacet\nendsolid\n";
 auto plane=Load(path);assert(plane.triangles.size()==1&&Cut(plane,{}).ambiguous);
 {
  path.replace_extension(".vti");
  std::ifstream original(std::filesystem::path(I3_WIDE(__FILE__)).parent_path()/"I4Grid.vti");
  std::string xml((std::istreambuf_iterator<char>(original)),{});
  auto rejectGrid=[&](std::string from,std::string to,GridError::Reason why){
   auto broken=xml;
   for(auto k=broken.find(from);k!=std::string::npos;k=broken.find(from,k+to.size()))broken.replace(k,from.size(),to);
   std::ofstream(path)<<broken;
   try{(void)Load(path);assert(false);}
   catch(const GridError& e){assert(e.reason==why&&!e.parameter.empty());}
  };
  rejectGrid("0.5 2 4","0 2 4",GridError::Spacing);
  rejectGrid("0.5 2 4","1 -2 4",GridError::Spacing);
  rejectGrid("0.5 2 4","1 2",GridError::Spacing);
  rejectGrid("-1 1 1 2","2 1 1 2",GridError::Extent);
  rejectGrid("-1 1 1 2","0 1000000 1 2",GridError::Limit);
  rejectGrid("Origin=","Direction=\"0 1 0 1 0 0 0 0 1\" Origin=",GridError::Direction);
  std::ofstream(path)<<xml;
  assert(Load(path).points.size()==12);
  std::filesystem::remove(path);
 }
 path.replace_extension(".vtp");
 std::ofstream(path)<<R"(<VTKFile type="PolyData" byte_order="LittleEndian"><PolyData><Piece NumberOfPoints="3" NumberOfPolys="1"><PointData><DataArray type="Float64" Name="velocity" NumberOfComponents="3" format="ascii">3 4 0 3 4 0 3 4 0</DataArray></PointData><CellData><DataArray type="Int32" Name="MaterialID" format="ascii">7</DataArray></CellData><Points><DataArray type="Float64" NumberOfComponents="3" format="ascii">0 0 0 1 0 0 0 1 0</DataArray></Points><Polys><DataArray Name="connectivity" type="Int32" format="ascii">0 1 2</DataArray><DataArray Name="offsets" type="Int32" format="ascii">3</DataArray></Polys></Piece></PolyData></VTKFile>)";
 auto v=Load(path);assert(v.materials.at(1)=="ID 7"&&v.materialIds.at(0)==1);
 {
  std::ifstream input(path);std::string xml((std::istreambuf_iterator<char>(input)),{});input.close();
  auto fixture=[&](std::string key,std::string changed){
   auto src=xml;src.replace(src.find(key),key.size(),changed);
   std::ofstream(path)<<src;
  };
  fixture("3 4 0","NaN 4 0");
  auto incomplete=Load(path);assert(incomplete.id!=v.id);
  auto rows=Sample(incomplete,Method::Vertices,1,0);
  assert(rows.IsValid()&&rows.rows[0].cells[4].status==DataModel::DatasetCellStatus::Undefined);
  assert(rows.rows[0].cells.back().status==DataModel::DatasetCellStatus::Undefined&&rows.rows[1].cells.back().value==5);
  for(auto pair:{std::pair{"3 4 0","inf 4 0"},{"0 0 0 1","NaN 0 0 1"},{">7<",">7.5<"},{"3 4 0","3 4"}}){
   fixture(pair.first,pair.second);bool rejected=false;
   try{Load(path);}catch(const std::exception&){rejected=true;}
   assert(rejected);
  }
 }
 auto data=Sample(v,Method::Surface,32,87);assert(data.IsValid()&&std::abs(data.rows[0].cells.back().value-5)<1e-12);
 m.points.push_back({0,0,-.75});m.points.push_back({0,0,.75});m.lines={{512,513}};
 auto profile=Profile(m,0,5);assert(profile.IsValid()&&profile.rows.back().cells.back().value==1.5);
 assert(profile.rows[2].cells[9].status==DataModel::DatasetCellStatus::Missing);
 {
  using namespace Application;
  DatasetRegistry reg;EditorStateSession history;
  assert(reg.Create({{"slice-test"},L"Tube",1,profile,{}}).Succeeded());
  assert(reg.Create({{"tls-test"},L"Physical XYZ",1,savedOrthogonal,{}}).Succeeded());
  assert(history.CommitDatasetRegistry(reg,{}).Applied());
  assert(history.Undo()&&!history.Datasets().Resolve({"slice-test"}));
  assert(history.Redo()&&history.Datasets().Resolve({"slice-test"}));
  WorkflowDocumentController workflow{Workflow::WorkflowId{"study"}};
  path.replace_extension(".bspj");
  assert(ProjectSerializer::Save(CaptureBasicSDocument(history,workflow),path).IsSuccess());
  BasicSDocumentSnapshot restored;assert(ProjectSerializer::Load(path,restored).IsSuccess());
  auto rec=restored.datasets.Resolve({"slice-test"});assert(rec&&rec->dataset==profile);
  auto tls=restored.datasets.Resolve({"tls-test"});assert(tls&&tls->dataset==savedOrthogonal);
 }
 return 0;
}
