// SPDX-License-Identifier: GPL-3.0-only
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "ShellSurfaces.h"
#include "Standalone/ScientificView.h"
#include "Application/EditorApplicationServices.h"
#include "Application/Simulation.h"
#include "Application/RasterImageExport.h"
#include "ScientificGeometry.h"
#include "Standalone/GeometryStudy.h"
#include "Standalone/SliceStack.h"
#include "Standalone/ScientificLayers.h"
#include "Standalone/ScientificMotion.h"
#include "Standalone/TemporalField.h"
#include "Standalone/ScientificRenderer.h"
#include "Workflow/WorkspaceAppearance.h"
#include <windowsx.h>
#include <commdlg.h>
#include <future>
#include "Application/AnimationFrameExport.h"
#include "Application/ApplicationPreferences.h"
#include <sstream>
#include <iomanip>
#include <map>
#include <fstream>
#include "Standalone/RegionBoundary.h"

namespace Scientific3D {
namespace {
namespace UI=Workflow::WorkspaceUI;
using namespace Geometry;
using Cuts=std::array<Section,3>;
constexpr int axes[3][2]={{1,2},{0,2},{0,1}};
constexpr COLORREF ink[]={RGB(226,89,81),RGB(35,178,130),RGB(77,140,239)};
std::wstring wide(const std::string& v){
 int len=MultiByteToWideChar(CP_UTF8,0,v.data(),int(v.size()),nullptr,0);
 std::wstring out(len,L' ');MultiByteToWideChar(CP_UTF8,0,v.data(),int(v.size()),out.data(),len);return out;
}
std::wstring number(double x){std::wostringstream s;s<<std::setprecision(10)<<x;return s.str();}
struct Style{unsigned rgb=0x73b1c9;std::optional<double> value;};
// Keep one empty owner-bound modal shell, like NumericalView. Every session
// owns its workers, controls, model, selection and swap chain.
thread_local HWND sliceShell{};
// A single opted-in region source. No renderer, project references or worker handles.
thread_local std::optional<Model> regionSource;
bool cacheable(const Model& m){
 auto bytes=[](const auto& v){return v.capacity()*sizeof(*v.data());};
 // One retained source. The packed scalar array is immutable and moved with the model.
 const size_t budget=m.image&&m.image->packed?160u*1024*1024:64u*1024*1024;
 size_t used=sizeof(m)+bytes(m.id)+bytes(m.file)+bytes(m.format)+bytes(m.coordinates)+bytes(m.unit)
  +bytes(m.points)+bytes(m.normals)+bytes(m.triangles)+bytes(m.normalIndices)+bytes(m.lines)
  +bytes(m.sourceCells)+bytes(m.materials)+bytes(m.materialIds)+bytes(m.sourceRows)
  +bytes(m.excludedRows)+bytes(m.recipe)+bytes(m.groups)+bytes(m.fields);
 for(auto& v:m.axisUnits)if(v)used+=bytes(*v);
 for(auto& v:m.lines)used+=bytes(v);
 for(auto& v:m.materials)used+=bytes(v);
 for(auto& v:m.groups)used+=bytes(v.second);
 for(auto& v:m.fields)used+=bytes(v.values)+bytes(v.name)+bytes(v.type)+bytes(v.unit);
 if(m.image&&m.image->packed)used+=bytes(*m.image->packed);
 return !m.points.empty()&&used<=budget;
}
struct SliceWindow {
 Application::LiveDocumentController& live;
 const Application::DatasetRegistry& registry;
 bool zh;
 std::string& output;
 const Study* study;
 const Simulation& simulation;
 Locate& link;
 bool orthogonal;
 const Application::DatasetRecord* traced{};
 int field=-1;
 FieldSample blend{};
 bool fieldLinear=false;
 std::optional<FieldTimeline> playback;

 std::wstring fieldCaption()const{
  auto& f=model.fields.at(field);
  if(blend.a!=field||!blend.alpha)return wide(f.name);
  return wide(f.name)+L" → "+wide(model.fields.at(blend.b).name)+L" · t="+number(blend.time)+L" s · α="+number(blend.alpha);
 }
 bool inspecting=false,profileRow=false;
 std::vector<unsigned> original;
 size_t point=SIZE_MAX,face=SIZE_MAX;
 std::wstring lastInfo;
 const Application::DatasetRecord* profile=nullptr;
 double profileMax=0;
 size_t profileIndex=0;
 void drawProfile(HWND h,HDC dc){
  RECT r{};GetClientRect(h,&r);
  SetDCBrushColor(dc,UI::Current::Panel);FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
  if(!profile)return;
  auto& rows=profile->dataset.rows;
  auto pen=SelectObject(dc,GetStockObject(DC_PEN));
  auto font=SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,UI::Current::Text);
  auto title=(zh?L"面積 / 弧長  ·  #":L"Area / arc length  ·  #")+std::to_wstring(link.row);
  TextOutW(dc,u(6),u(4),title.c_str(),int(title.size()));
  const int margin=u(10),width=std::max(1,int(r.right)-2*margin);
  auto x=[&](size_t j){return margin+int(std::round(double(j)*width/(rows.size()-1)));};
  SetDCPenColor(dc,ink[0]);MoveToEx(dc,x(profileIndex),u(24),nullptr);LineTo(dc,x(profileIndex),r.bottom);
  SetDCPenColor(dc,ink[2]);bool connected=false;
  for(size_t j=0;j<rows.size();++j){
   auto value=DataModel::ExactNumericProjection(rows[j].cells[9]);
   if(!value||!std::isfinite(*value)||*value<=0){connected=false;continue;}
   int y=r.bottom-margin-int(*value/profileMax*(r.bottom-u(38)));
   if(connected)LineTo(dc,x(j),y);else MoveToEx(dc,x(j),y,nullptr);
   SetPixelV(dc,x(j),y,ink[2]);connected=true;
  }
  SelectObject(dc,pen);SelectObject(dc,font);
 }
 bool showObjects=false,hideCuts=false,animateBox=false;
 P delta{};
 double phase{};
 std::shared_ptr<const Model> movingBoundary;
 Cuts movingCuts;
 void updateMotionCuts(){
  movingCuts={};
  if(!animateBox||!layers.get().region||tilted())return;
  if(!movingBoundary)movingBoundary=std::make_shared<Model>(RegionBoundary(*layers.get().region,model,24));
  Cuts next;
  for(int j=0;j<3;j++){
   Plane plane{pos,{}};plane.normal[j]=1;
   next[j]=MovingCut(*movingBoundary,plane,{delta,false},phase);
  }
  movingCuts=std::move(next);
 }
 void regionFrame(double t){
  phase=std::clamp(t,0.,1.);updateMotionCuts();
  SendMessageW(ctrl(215),TBM_SETPOS,TRUE,LPARAM(std::lround(1000*phase)));
  label(216,(zh?L"預覽 ":L"Preview ")+number(std::round(phase*1000)/1000)+L" s");
  overlay();
 }
 std::optional<Scan> scan;
 #include "ObliqueDialog.inl"
 void rememberScan(const Scan& next,int axis=2){
  layers.beforeSlice({scan,pos,normal,active,phase,speed,loop,solo,hideCuts});
  auto a=layers.get();
  a.sliceEdit=std::make_shared<SliceSnapshot>(SliceSnapshot{next,next.at(0),next.slice(0,2).normal,axis,0,speed,loop,false,false});
  layers.change(std::move(a));scan=next;
 }
 void scanFrame(double t){
  phase=std::clamp(t,0.,1.);
  pos=scan->at(phase);
  normal=scan->slice(phase,2).normal;
  label(49,number(normal[0])+L" "+number(normal[1])+L" "+number(normal[2]));
  SendMessageW(ctrl(215),TBM_SETPOS,TRUE,LPARAM(std::lround(1000*phase)));
  std::wstring axesText;
  if(scan->orientation)axesText=L"UV";
  else if(!scan->order.empty())axesText=wide(scan->order);
  else for(int j=0;j<3;j++)if(scan->first[j]!=scan->last[j]){
   if(!axesText.empty())axesText+=L"+";
   axesText+=L"XYZ"[j];
  }
  label(216,axesText+L" "+number(std::round(phase*scan->seconds*1000)/1000)+L" s");
  sync();
 }
 void moveSlice(int axis,double value){
  active=axis;
  if(!scan){pos[axis]=value;sync();return;}
  pauseFields();
  if(scan->orientation||scan->first[axis]==scan->last[axis]){
   sync(false);
   notify(Notice::Info,zh?L"此軸未獨立掃描，請拖曳時間軸或先停止掃描":L"Use the timeline or stop the scan to move this axis");
   return;
  }
  double u=(value-scan->first[axis])/(scan->last[axis]-scan->first[axis]);
  u=std::clamp(u,0.,1.);
  if(!scan->order.empty())u=(double(scan->order.find("XYZ"[axis]))+u)/3.;
  if(scan->bounce)u=phase>.5?1-u/2:u/2;
  scanFrame(u);
 }
 void scanCommand(int id){
  if(revision!=live.Revision()){pauseFields();throw std::runtime_error("Stale scan source");}
  if(id==70){
   if(waiting||busy())return;
   double t=anchorTime+std::chrono::duration<double>(Clock::now()-anchor).count()*speed/scan->seconds;
   if(t>=1){if(loop)t=std::fmod(t,1.);else pauseFields();}
   scanFrame(t);return;
  }
  bool resume=id==212&&!playing;
  pauseFields();
  if((id>=250&&id<=254)||(id>=280&&id<=288)){
   Scan next{pos,pos};
   int axis=active;
   if(id>=283)next.order=axisOrders[id-283];
   if(id==254){
    wchar_t buf[256]{};
    GetWindowTextW(ctrl(205),buf,256);
    std::wistringstream stream(buf);stream.imbue(std::locale::classic());
    std::wstring excess;
    if(GetWindowTextLengthW(ctrl(205))>=256||!(stream>>next.first[0]>>next.first[1]>>next.first[2]>>next.last[0]>>next.last[1]>>next.last[2]>>next.seconds)||(stream>>excess)){
     SetFocus(ctrl(205));notify(Notice::Info,zh?L"輸入起點 XYZ、終點 XYZ、秒數，再選設定":L"Enter start XYZ, end XYZ, seconds then choose setup again");return;
    }
   }else for(int j=0;j<3;j++)if(id==253||id==250+j||id>=283||(id>=280&&j!=282-id)){
    next.first[j]=model.low[j];next.last[j]=model.high[j];axis=j;
   }
   next.check(model);rememberScan(next,axis);active=axis;hideCuts=false;solo=false;label(30,zh?L"單面":L"Solo");
   layout();scanFrame(0);context();return;
  }
  if(id==255){auto next=*scan;next.bounce=!next.bounce;rememberScan(next,active);scanFrame(0);}
  if(id==256){
   stop=std::stop_source();stay=false;
   sampling=std::async(std::launch::async,[this,plan=*scan,t=stop.get_token()]{return ScanSeries(model,plan,21,{t});});
   notify(Notice::Progress,zh?L"計算三向截面…":L"Measuring XYZ…");SetTimer(win,1,16,nullptr);
  }
  if(resume){
   if(phase>=1)scanFrame(0);
   anchorTime=phase;anchor=Clock::now();playing=SetTimer(win,2,16,nullptr)!=0;
   if(!playing)throw std::runtime_error("Timer unavailable");
  }else if(id==213||id==214)scanFrame(phase+(id==213?-.01:.01));
  else if(id==217){speed=speed==1?2:speed==2?.5:1;label(217,number(speed)+L"×");}
  else if(id==218){loop=!loop;SendMessageW(ctrl(218),BM_SETCHECK,loop,0);}
  else if(id==219){scan.reset();layout();context();}
 }
 void regionPlayback(int id){
  if(busy()||!layers.get().region||revision!=live.Revision()){pauseFields();return;}
  if(id==70){
   double t=anchorTime+std::chrono::duration<double>(Clock::now()-anchor).count()*speed;
   if(t>=1){if(loop)t=std::fmod(t,1.);else pauseFields();}
   regionFrame(t);return;
  }
  const bool resume=id==212&&!playing;
  pauseFields();
  if(resume){
   if(phase>=1)regionFrame(0);
   anchorTime=phase;anchor=Clock::now();
   playing=SetTimer(win,2,16,nullptr)!=0;
   if(!playing)throw std::runtime_error("Timer unavailable");
  }else if(id==213||id==214)regionFrame(phase+(id==213?-.01:.01));
  else if(id==217){speed=speed==1?2:speed==2?.5:1;label(217,number(speed)+L"×");}
  else if(id==218){loop=!loop;SendMessageW(ctrl(218),BM_SETCHECK,loop,0);}
  else if(id==219){animateBox=false;movingBoundary.reset();movingCuts={};layout();explorer();overlay();}
 }
 std::array<std::wstring,5> listed{};
 unsigned layerMask=1,task=0;
 bool previewOpen=false,compactBar=false;
 std::wstring lastTrail,lastPreview;
 struct Shortcut {int id;LPCWSTR cn,en;bool enabled;};
 std::array<Shortcut,3> actions()const{
  auto& a=layers.get();
  bool editBox=a.region&&!animateBox;
  Shortcut sample{80,L"採樣並疊加",L"Sample + layer",!traced&&!animateBox&&!model.trajectory};
  Shortcut fit{83,L"擬合平面",L"Fit plane",traced&&!animateBox};
  Shortcut apply{84,L"套用區域",L"Apply region",bool(a.region)};
  Shortcut locate{52,L"前往資料列",L"Go to row",traced&&mesh.pickedSample<mesh.rowIds.size()};
  Shortcut box{90,L"建立方盒",L"Create box",!chosen.empty()&&!animateBox};
  switch(task){
   case 1:return {{box,{91,L"建立球體",L"Sphere",box.enabled},{92,L"建立橢球",L"Ellipsoid",box.enabled}}};
   case 2:return {{{93,L"中心 XYZ",L"Center XYZ",editBox},{94,L"旋轉 XYZ",L"Rotate XYZ",editBox},{95,L"縮放 XYZ",L"Scale XYZ",editBox}}};
   case 3:return {{sample,fit,apply}};
   case 4:return {{{184,L"位移預覽",L"Preview XYZ",editBox&&!scan},{212,L"播放／暫停",L"Play/pause",animateBox||bool(scan)},{219,L"停止",L"Stop",animateBox||bool(scan)}}};
   case 5:return {{{185,L"等比例",L"Equal axes",true},{186,L"各軸適配",L"Fit axes",true},{188,L"三軸上下界",L"XYZ limits",true}}};
   default:return {{traced?locate:sample,(layerMask&8)?apply:box,{230,L"全樣本統計",L"All → Stats",traced!=nullptr}}};
  }
 }
 #include "SceneCommands.inl"
 void context(){
  enableActions();
  auto options=actions();
  for(int i=0;i<3;i++){
   auto& a=options[i];auto h=ctrl(221+i);
   if(model.points.empty()&&!study&&!link.reuse){
    if(i==0)a={240,L"匯入模型…",L"Import…",true};
    if(i==1)a={244,L"設定三維…",L"Setup 3D…",true};
    if(i==2)a={243,L"已套用研究",L"Applied study",true};
   }
   if(GetWindowLongPtrW(h,GWLP_USERDATA)!=a.id){
    label(221+i,zh?a.cn:a.en);SetWindowLongPtrW(h,GWLP_USERDATA,a.id);
   }
   bool enabled=a.enabled&&allowed(a.id);
   if(bool(IsWindowEnabled(h))!=enabled)EnableWindow(h,enabled);
  }
  if(model.points.empty())return;
  auto& a=layers.get();
  std::wstring trail=wide(model.file.empty()?model.format:model.file)+L" @"+std::to_wstring(model.version);
  if(traced&&(layerMask&26)){
   trail+=L" → "+wide(traced->id.value)+L" @"+std::to_wstring(traced->revision);
   if((layerMask&8)&&a.region)trail+=L" → "+a.region->name;
   if((layerMask&16)&&a.fit)trail+=L" → OLS";
  }else if(layerMask&4)trail+=zh?L" → 切片":L" → Slice";
  if(live.Revision()!=revision)trail=zh?L"來源已變更":L"Stale source";
  if(trail!=lastTrail){
   lastTrail=trail;
   label(224,compactBar||trail.size()>34?(zh?L"來源":L"Source"):trail);
  }
  if(previewOpen){
   std::wstring text;
   if(traced&&mesh.pickedSample<mesh.values.size()){
    auto p=mesh.values[mesh.pickedSample];
    text=L"ID "+std::to_wstring(mesh.rowIds[mesh.pickedSample])+L"   XYZ  "+number(p[0])+L", "+number(p[1])+L", "+number(p[2]);
   }else text=zh?L"請在樣本上按右鍵":L"Right-click a sample";
   if(a.fit)text+=L"    |    OLS n="+std::to_wstring(a.fit->stats.n)+L"   RMSE "+number(a.fit->rmse);
   if(text!=lastPreview)label(226,lastPreview=text);
  }
 }
 void explorer(){
  if(!ctrl(201)||link.motion||model.points.empty())return;
  context();
  EnableWindow(ctrl(90),!chosen.empty()&&!animateBox);
  EnableWindow(ctrl(80),!traced&&!animateBox);
  EnableWindow(ctrl(83),traced&&!animateBox);
  EnableWindow(ctrl(84),bool(layers.get().region));
  auto& a=layers.get();
  auto names=a.names;
  if(names[0].empty())names[0]=wide(model.file.empty()?model.format:model.file);
  if(traced&&names[1].empty())names[1]=traced->displayName;
  if(names[2].empty())names[2]=zh?L"三向切片":L"XYZ slices";
  if(a.region)names[3]=a.region->name;
  if(a.fit&&names[4].empty())names[4]=zh?L"OLS 平面":L"OLS plane";
  bool visible[]={mesh.showModel,mesh.showSamples,a.slices,a.region&&a.region->visible,a.plane};
  LPCWSTR icons[]={L"◇",L"∷",L"▱",L"□",L"∿"};
  for(int k=0;k<5;k++)if(!names[k].empty())
   names[k]=std::wstring(visible[k]?L"●  ":L"○  ")+icons[k]+L"  "+names[k];
  if(names==listed)return;
  if(!a.region)layerMask&=~8u;
  if(!a.fit)layerMask&=~16u;
  auto list=ctrl(201);
  SendMessageW(list,WM_SETREDRAW,FALSE,0);
  SendMessageW(list,LB_RESETCONTENT,0,0);
  for(int k=0;k<5;k++)if(!names[k].empty()){
   auto index=SendMessageW(list,LB_ADDSTRING,0,LPARAM(names[k].c_str()));
   SendMessageW(list,LB_SETITEMDATA,index,k);
   if(layerMask&(1u<<k))SendMessageW(list,LB_SETSEL,TRUE,index);
  }
  listed=std::move(names);
  SendMessageW(list,WM_SETREDRAW,TRUE,0);InvalidateRect(list,nullptr,TRUE);
 }
 void manage(int id){
  auto list=ctrl(201);
  layerMask=0;
  for(int i=0;i<SendMessageW(list,LB_GETCOUNT,0,0);i++)
   if(SendMessageW(list,LB_GETSEL,i,0)>0)layerMask|=1u<<SendMessageW(list,LB_GETITEMDATA,i,0);
  if(id==201){inspect();return;}
  if(!layerMask)throw std::invalid_argument("Select layers");
  auto a=layers.get();
  if(id==202||id==246||id==247){
   auto toggle=[&](bool on){return id==202?!on:id==246;};
   if(layerMask&1)a.surface=toggle(a.surface);
   if(layerMask&2)a.samples=toggle(a.samples);
   if(layerMask&4)a.slices=toggle(a.slices);
   if((layerMask&8)&&a.region){
    auto r=std::make_shared<ScientificRegion>(*a.region);r->visible=toggle(r->visible);a.region=r;
   }
   if(layerMask&16)a.plane=toggle(a.plane);
   if(!a.surface&&(!traced||!a.samples))throw std::invalid_argument("Keep a source layer visible");
  }else if(id==203){
   if(layerMask&(layerMask-1))throw std::invalid_argument("Rename one object at a time");
   wchar_t name[82]{};GetWindowTextW(ctrl(205),name,82);
   if(!*name||wcslen(name)>80||!name[wcsspn(name,L" \t\r\n")])throw std::invalid_argument("Enter a name");
   for(int k=0;k<5;k++)if(layerMask&(1u<<k)){
    if(k==3&&a.region){auto r=std::make_shared<ScientificRegion>(*a.region);r->name=name;a.region=r;}
    else a.names[k]=name;
   }
  }else{
   if(animateBox)throw std::invalid_argument("Stop preview first");
   if(layerMask&7)throw std::invalid_argument("Only fitted planes and regions can be removed here");
   if(layerMask&8)a.region.reset();
   if(layerMask&16){a.fit.reset();a.names[4].clear();}
   layerMask=1;
  }
  layers.change(std::move(a));applyLayers();
  notify(Notice::Info,zh?L"場景草稿已更新":L"Scene draft updated");
 }
 void inspect(){
  if(model.points.empty())return;
  if(!link.motion)explorer();
  if(!inspecting)return;
  if(link.motion){if(lastInfo!=motionInfo){lastInfo=motionInfo;label(60,lastInfo);}return;}
  auto started=Clock::now();
  std::wostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(17);
  if(layerMask)for(int k=0;k<5;k++)if((layerMask&(1u<<k))&&!listed[k].empty())out<<listed[k]<<L"\r\n";
  auto xyz=[&](P p){out<<p[0]<<L", "<<p[1]<<L", "<<p[2]<<L"\r\n";};
  out<<(zh?L"科學量測  ·  ":L"Measurement  ·  ")<<wide(model.format)<<L"\r\n"<<wide(model.file)<<L"\r\n"<<wide(model.id)<<L" @ "<<model.version<<L"\r\n"
     <<wide(model.coordinates)<<L" / "<<(model.unit=="unknown"?L"Not Available":wide(model.unit))<<L"\r\n";
  if(!lastTrail.empty())out<<lastTrail<<L"\r\n";
  if(traced&&(layerMask&26)){
   out<<wide(traced->id.value)<<L" @ "<<traced->revision<<L" · XYZ · n="<<traced->dataset.rows.size()<<L"\r\n";
   if(!traced->dataset.lineage.empty()){
    const auto& op=traced->dataset.lineage.front().transformationId;
    auto seed=op.find(";seed=");
    if(seed!=std::string::npos)out<<(zh?L"採樣種子 ":L"Sampling seed ")<<wide(op.substr(seed+6,op.find(';',seed+6)-seed-6))<<L"\r\n";
   }
   if((layerMask&8)&&layers.get().region){
    auto& r=*layers.get().region;out<<L"Region "<<wide(r.parent)<<L" · "<<int(r.shape)<<L"\r\nXYZ ";xyz(r.size);
   }
   if((layerMask&16)&&layers.get().fit)out<<L"Z = β₀ + β₁ X + β₂ Y\r\n";
  }
  if(bounds.custom){
   out<<(zh?L"自訂顯示中心 ":L"Display center ");xyz(bounds.mid);
   auto span=bounds.half;for(auto& x:span)x*=2;
   out<<L"XYZ span ";xyz(span);
  }
  if(auto r=layers.get().region){
   out<<r->name<<L" · n="<<r->selection.size()<<L"\r\nCenter ";xyz(r->center);
   out<<L"Scale ";xyz(r->scale);out<<L"XYZ ° ";xyz(r->angles);
  }
  if(auto f=layers.get().fit){
   out<<L"OLS Z ~ 1 + X + Y · n="<<f->stats.n<<L"\r\nβ ";
   xyz({f->model.beta[0],f->model.beta[1],f->model.beta[2]});
   out<<L"RMSE "<<f->rmse<<L"\r\n";
  }
  if(chosen.size()>1000)out<<L"First 1000 selection guides only\r\n";
  if(traced)out<<L"Selected "<<chosen.size()<<L" · "<<wide(traced->id.value)<<L" @ "<<traced->revision<<(mesh.showSamples?L" · Samples (X-ray)\r\n":L" · Samples hidden\r\n");
  if((traced&&mesh.pickedSample!=SIZE_MAX)||profileRow){
   out<<wide(link.source)<<L" @ "<<link.revision<<L" · Row "<<link.row<<L"\r\n";
   if(auto rec=registry.Resolve({link.source});rec&&!rec->dataset.lineage.empty()){
    auto op=rec->dataset.lineage.front().transformationId;
    out<<wide(op.substr(0,op.find(";view2 ")))<<L"\r\n";
   }
   if(traced&&mesh.pickedSample<traced->dataset.rows.size()){
    auto& row=traced->dataset.rows[mesh.pickedSample];
    out<<L"XYZ ";xyz({row.cells[0].value,row.cells[1].value,row.cells[2].value});
    for(size_t j=4;j<row.cells.size();j++)if(auto x=DataModel::ExactNumericProjection(row.cells[j]))
     out<<wide(traced->dataset.columns[j].id)<<L" = "<<*x<<L"\r\n";
   }
  }
  if(point<model.points.size()){
   out<<(zh?L"頂點 #":L"Vertex #")<<point<<L"  ";xyz(model.points[point]);
   if(point<model.sourceRows.size())out<<L"Source row "<<model.sourceRows[point]<<L"\r\n";
  }
  if(face<model.triangles.size()){
   out<<(zh?L"三角形 #":L"Triangle #")<<face<<L"\r\n";
   for(auto j:model.triangles[face]){out<<j<<L"  ";xyz(model.points[j]);}
  }
  for(auto& f:model.fields){
   auto j=f.cell?face:point;
   if(j==SIZE_MAX)continue;
   if(f.cell)j+=model.lines.size();
   out<<wide(f.name)<<L" ["<<wide(f.type)<<(f.cell?L", cell] ":L", point] ");
   for(size_t k=0;k<f.components;k++){
    double value=f.values.at(j*f.components+k);
    if(std::isfinite(value))out<<value<<L" ";else out<<L"Not Available (NaN) ";
   }
   out<<L"\r\n";
  }
  if(!model.triangles.empty()){
   out<<L"\r\n"<<(zh?L"截面 ":L"Plane ")<<L"XYZ"[active]<<L"  ";xyz(pos);
   P n{};n[active]=1;out<<L"n = ";xyz(active==2?normal:n);
   auto& s=sections[active];
   if(waiting)out<<L"Updating…";
   else{
    out<<(zh?L"輪廓 ":L"Contours ")<<s.paths.size()<<L"\r\n";
    if(s.valid())out<<(s.paths.size()>1?L"WARNING · Multiple · Total A = ":L"VERIFIED · A = ")<<s.area<<L"\r\nP = "<<s.perimeter<<L"\r\nØ = "<<s.diameter;
    else out<<(s.ambiguous?L"WARNING · Ambiguous":L"INVALID")<<L" · Not Available";
   }
  }
  if(field>=0){
   auto& f=model.fields.at(field);
   out<<L"\r\n"<<fieldCaption()<<L" ["<<wide(f.type)<<(f.cell?L", cell]":L", point]")<<L"\r\n";
   out<<(zh?L"欄位單位 ":L"Field unit ")<<(!f.unit.empty()?wide(f.unit):orthogonal?wide(model.unit):L"Not Available")<<L"\r\n";
   auto j=f.cell?face:point;
   if(blend.a==field&&blend.alpha&&j!=SIZE_MAX){
    if(f.cell)j+=model.lines.size();
    out<<(zh?L"插值 ":L"Interpolated ");
    for(unsigned k=0;k<f.components;++k){
     auto x=blend.component(model,j*f.components+k);
     out<<(std::isfinite(x)?number(x):L"N/A")<<L" ";
    }
    out<<L"\r\n";
   }
   if(!categories)out<<lower<<L" … "<<upper<<L"\r\n";
   if(f.name.starts_with("Synthetic"))out<<L"Synthetic Field Data\r\n";
  }
  out<<L"\r\n"<<(zh?L"來源紀錄":L"Provenance")<<L"\r\n"<<(model.recipe.empty()?L"Not Available":wide(model.recipe));
  auto text=out.str();if(text!=lastInfo){lastInfo=text;label(60,text);trace("inspector_ms",started);}
 }
 bool categories=false,manual=false,diverging=false,playing=false,loop=false,globalRange=true;
 std::map<int,std::pair<double,double>> ranges;
 double speed=1;
 void pauseFields(){previousBatch={};KillTimer(win,2);playing=false;playback.reset();}
 std::vector<float> colors;
 double lower=0,upper=1;
 bool pngContour=true,pngText=true,pngAxes=true,pngAlpha=false,pngScale=true;
 HWND win{};
 bool closing=false,accepted=false;
 void finish(bool ok=false){
  closing=true;accepted=ok;stop.request_stop();pauseFields();KillTimer(win,1);
  PostMessageW(win,WM_NULL,0,0);
 }
 ~SliceWindow(){
  stop.request_stop();
  if(movie.valid())movie.wait();
  if(loading.valid())loading.wait();
  if(cutting.valid())cutting.wait();
  if(sampling.valid())sampling.wait();
  if(fitting.valid())fitting.wait();
  device.active.reset();
  if(retainModel&&!link.motion&&cacheable(model))regionSource.emplace(std::move(model));
  if(win&&win==sliceShell){
   KillTimer(win,1);KillTimer(win,2);SetWindowLongPtrW(win,DWLP_USER,0);
   while(auto child=GetWindow(win,GW_CHILD)){
    if(!DestroyWindow(child)){DestroyWindow(win);break;}
   }
  }
 }
 bool retainModel{};
 std::string returnSource;
 Model model;
 Camera camera;
 Scene mesh;
 LayerDraft layers;
 std::set<size_t> chosen;
 std::future<std::shared_ptr<SpatialFit>> fitting;
 bool stay=false,changed=false,restoringPlane=false;
 std::string latest;
 void releaseTarget(){
  device.active.reset();
  if(auto target=ctrl(10)){
   RemoveWindowSubclass(target,canvas,1);
   DestroyWindow(target);
  }
 }
 void refreshSources(){
  revision=live.Revision();
  traced=latest.empty()?nullptr:registry.Resolve({latest});
  profile=nullptr;profileRow=false;
 }
 void fitSamples(SurfaceModel saved={}){
  if(!traced||live.Revision()!=revision||(!saved.kind&&(waiting||cutting.valid())))throw std::invalid_argument("Select a current sample layer");
  auto snapshot=registry.Capture(traced->id);
  if(!snapshot)throw std::invalid_argument("Missing dataset");
  if(!cutting.valid())stop=std::stop_source();
  if(!SetTimer(win,1,16,nullptr))throw std::runtime_error("Timer unavailable");
  restoringPlane=saved.kind!=0;
  fitting=std::async(std::launch::async,[s=*snapshot,t=stop.get_token(),saved]{
   SurfaceModel spec=saved;spec.kind=1;spec.space=1;
   return std::make_shared<SpatialFit>(AnalyzeXYZ(s.Dataset(),{"X","Y","Z"},spec,saved.kind!=0,t));
  });
  notify(Notice::Progress,zh?L"正在擬合完整採樣資料…":L"Fitting all sample rows…");
 }
 RegionTool tool=RegionTool::Move;
 int axisDrag=-1;
 POINT startMouse{};
 double ax{},ay{};
 std::optional<ScientificRegion> preview;
 P handle(const ScientificRegion& r,int axis)const{
  P p{};p[axis]=.27*extent;
  if(tool==RegionTool::Stretch)p=r.rotate(p);
  for(int k=0;k<3;k++)p[k]+=r.center[k];
  return p;
 }
 bool startHandle(HWND h,POINT p){
  auto r=layers.get().region;
  if(!r||!r->visible||!camera.ortho||playing||animateBox)return false;
  RECT rc;GetClientRect(h,&rc);if(rc.right<1||rc.bottom<1)return false;
  auto m=Transform(camera,float(rc.right)/rc.bottom);
  auto pixel=[&](P x){
   auto v=vertex(x,3);
   auto dot=[&](int i){return v.x*m[i]+v.y*m[i+4]+v.z*m[i+8]+m[i+12];};
   return P{(1+dot(0)/dot(3))*rc.right*.5,(1-dot(1)/dot(3))*rc.bottom*.5,0};
  };
  auto a=pixel(r->center);
  for(int k=0;k<3;k++){
   auto b=pixel(handle(*r,k));double dx=b[0]-a[0],dy=b[1]-a[1],d=dx*dx+dy*dy;
   if(d<64)continue;
   double f=((p.x-a[0])*dx+(p.y-a[1])*dy)/d;
   if(f<.25||f>1.12||std::hypot(p.x-a[0]-f*dx,p.y-a[1]-f*dy)>u(6))continue;
   startMouse=p;axisDrag=k;ax=dx/d;ay=dy/d;SetCapture(h);return true;
  }
  return false;
 }
 void endHandle(HWND h,bool accept){
  auto staged=std::move(preview);
  preview.reset();axisDrag=-1;
  if(GetCapture()==h)ReleaseCapture();
  if(accept&&staged&&revision==live.Revision()){
   auto a=layers.get();a.region=std::make_shared<ScientificRegion>(std::move(*staged));
   layers.change(std::move(a));
  }
  inspect();overlay();
 }
 void dragHandle(POINT p){
  double f=(p.x-startMouse.x)*ax+(p.y-startMouse.y)*ay;
  auto x=tool==RegionTool::Move?f*.27*extent:tool==RegionTool::Rotate?f*90:std::exp(std::clamp(f,-4.,4.));
  preview=TransformRegion(*layers.get().region,tool,axisDrag,x);
  for(int i=0;i<3;i++)if(preview->size[i]*preview->scale[i]/extent>1e5||
    std::abs(preview->center[i]-center[i])/extent>1e5)throw std::invalid_argument("Display extent");
  label(48,L"XYZ · "+number(x)+L"   Esc / Cancel");
  overlay();
 }
 void applyLayers(){
  auto& a=layers.get();
  mesh.showModel=a.surface;mesh.showSamples=a.samples;
  inspect();overlay();
 }
 void saveRegion(){
  auto r=layers.get().region;
  if(!traced||!r||r->source!=SampleStudy(*traced)||live.Revision()!=revision)throw std::invalid_argument("Stale region");
  std::string key;
  for(unsigned i=1;;i++){
   key="region.v1."+std::to_string(i);
   if(!registry.Resolve({key})&&!registry.Resolve({key+".members"})&&!registry.Resolve({key+".affine"}))break;
  }
  auto snapshot=*r;
  LayerView view;
  view.task=task;view.selected=layerMask;
  view.bounds=bounds;view.names=layers.get().names;
  view.animated=animateBox;view.time=phase;view.delta=delta;view.repeat=loop;view.rate=speed;
  view.camera=camera;view.axis=active;view.position=pos;view.normal=normal;view.inspecting=inspecting;
  view.surface=mesh.showModel;view.samples=mesh.showSamples;view.slices=layers.get().slices;
  view.plane=layers.get().plane;
  if(mesh.pickedSample<mesh.rowIds.size())view.row=mesh.rowIds[mesh.pickedSample];
  if(layers.get().fit)view.model=layers.get().fit->model;
  snapshot.sceneState=view.encode();
  auto data=AggregateRegion(snapshot,mesh,key);
  if(!live.BeginTransaction("Geometry region").Succeeded())throw std::runtime_error("transaction");
  try{
   auto result=live.PrepareTransaction([&](auto& doc,std::wstring&){return data.commit(doc.datasets);});
   if(!result.Succeeded()||!live.CommitTransaction().Succeeded())throw std::runtime_error("transaction");
  }catch(...){live.CancelTransaction();throw;}
  retainModel=true;changed=true;refreshSources();output=key;
  auto committed=layers.get();
  snapshot.parent=key;
  committed.region=std::make_shared<ScientificRegion>(std::move(snapshot));
  layers.bind(std::move(committed));
  label(48,wide(key)+L" · "+std::to_wstring(r->selection.size()));
 }
 void restoreLinkedRegion(const Application::DatasetRecord& rec){
  if(rec.dataset.lineage.size()!=1||!rec.id.value.starts_with("region.v1."))throw std::invalid_argument("Invalid region");
  auto origin=registry.Resolve({rec.dataset.lineage.front().sourceDatasetId});
  if(!traceable(origin))throw std::invalid_argument("Missing or changed sample source");
  samples(origin,0);
  auto r=RestoreRegion(rec,registry,SampleStudy(*origin),mesh);
  auto a=layers.get();a.region=std::make_shared<ScientificRegion>(r);
  auto selected=r.selection.empty()?SIZE_MAX:*r.selection.begin();
  if(!r.sceneState.empty()){
   auto view=LayerView::decode(r.sceneState);
   for(int k=0;k<3;k++)if(view.position[k]<model.low[k]||view.position[k]>model.high[k])
    throw std::invalid_argument("Invalid saved section");
   if(view.row){
    auto it=std::find(mesh.rowIds.begin(),mesh.rowIds.end(),view.row);
    if(it==mesh.rowIds.end())throw std::invalid_argument("Missing selected sample");
    selected=it-mesh.rowIds.begin();
   }
   task=view.task;layerMask=view.selected;
   SendMessageW(ctrl(220),CB_SETCURSEL,task,0);listed={};
   a.names=view.names;
   if(view.bounds.custom)display(view.bounds);
   if(view.animated){
    for(double x:view.delta)if(std::abs(x)/extent>1e4)throw std::invalid_argument("Translation range");
    animateBox=true;delta=view.delta;phase=view.time;speed=view.rate;loop=view.repeat;
    label(217,number(speed)+L"×");SendMessageW(ctrl(218),BM_SETCHECK,loop,0);
    layout();regionFrame(phase);
   }
   camera=view.camera;active=view.axis;pos=view.position;normal=view.normal;
   label(49,number(normal[0])+L" "+number(normal[1])+L" "+number(normal[2]));
   a.surface=view.surface;a.samples=view.samples;a.slices=view.slices;a.plane=view.plane;
   sync();
   if(view.model.kind)fitSamples(view.model);
  }
  layers.bind(a);chosen=r.selection;applyLayers();
  if(selected!=SIZE_MAX)highlight(selected);
 }
 std::ofstream metrics;
 using Clock=std::chrono::steady_clock;
 Clock::time_point start=Clock::now(),request=start;
 bool firstFrame=true,measureGpu=false;
 Motion motion;
 std::vector<Motion::Position> visible;
 bool linear=false,trail=false,synthetic=false;
 double cursor=0,anchorTime=0;
 size_t tracked=SIZE_MAX;
 Clock::time_point anchor,lastPresent{};
 std::wstring motionInfo;
 void selectMotion(size_t i){
  mesh.picked=i;
  std::wostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(17);
  out<<wide(model.file)<<L" @ "<<model.version<<L"\r\n"<<wide(motion.timeId)<<L" = "<<cursor<<L" "<<wide(motion.unit)
     <<L" · frame #"<<motion.frame(cursor)+1<<L"\r\n";
  if(synthetic)out<<L"Synthetic Data\r\n";
  link.row=0;
  if(i<visible.size()){
   auto& p=visible[i];pos=p.xyz;tracked=p.object;link.row=p.a;
   out<<(motion.identified?L"ObjectID "+wide(motion.names.at(p.object)):L"No ObjectID")<<L"\r\n";
   if(p.a==p.b)out<<L"Source row "<<p.a<<L" · discrete";
   else out<<L"Linear · A "<<p.a<<L" / B "<<p.b<<L"\r\nAlpha "<<p.alpha;
   for(int k=0;k<3;k++)out<<L"\r\n"<<L"XYZ"[k]<<L" = "<<p.xyz[k]<<L" "<<wide(model.axisUnits[k].value_or("unknown"));
   out<<L"\r\nVelocity · Not provided";
  }else out<<L"No tracked position at this time";
  out<<L"\r\nExcluded XYZ rows "<<model.excludedRows.size()<<L"\r\n"<<wide(model.recipe);
  motionInfo=out.str();
  EnableWindow(ctrl(52),link.row!=0);EnableWindow(ctrl(51),i<visible.size()&&visible[i].a!=visible[i].b);
  label(48,L"t = "+number(cursor)+L" "+wide(motion.unit)+L" · "+std::to_wstring(visible.size())+L" points");
  inspect();invalidate();
 }
 void showTime(double t,uint64_t selected=0){
  auto begin=Clock::now();
  if(live.Revision()!=revision)throw std::runtime_error("Stale motion source");
  auto f=motion.frame(t);
  if(!linear)t=motion.time(f);
  auto frame=motion.positions(model,t,linear);
  size_t pickIndex=SIZE_MAX;
  mesh.vertices.clear();mesh.pointSize=7;mesh.geometry=true;mesh.staticTrail=true;
  for(size_t i=0;i<frame.size();i++){
   auto& p=frame[i];mesh.vertices.push_back(vertex(p.xyz,4));
   if(selected?p.a==selected:(motion.identified||(motion.single&&(linear||trail)))&&tracked==p.object)pickIndex=i;
  }
  visible=std::move(frame);cursor=t;++generation;
  auto first=motion.time(0),last=motion.time(motion.count()-1);
  SendMessageW(ctrl(23),TBM_SETPOS,TRUE,last>first?LPARAM(10000*((t-first)/(last-first))):0);
  label(24,number(t));selectMotion(pickIndex);
  trace("motion_prepare_ms",begin);
 }
 void pathOverlay(){
  mesh.overlay.clear();++mesh.overlayVersion;
  if(!trail)return;
  for(size_t f=0;f+1<motion.count();++f)for(size_t i=motion.offsets[f];i<motion.offsets[f+1];i++){
   auto& k=motion.keys[i];if(k.index==SIZE_MAX)continue;
   auto j=motion.next(i,f);if(j==SIZE_MAX)continue;
   mesh.overlay.push_back(vertex(model.points.at(k.index),3));
   mesh.overlay.push_back(vertex(model.points.at(motion.keys[j].index),3));
  }
 }
 void startMotion(){
  fitSlices();
  for(int id:{31,32,33,34,35,36,49,50,55,41,42,43,44,45,54})ShowWindow(ctrl(id),SW_HIDE);
  label(20,L"◀");label(22,L"▶");label(25,zh?L"定位":L"Seek");
  label(30,zh?L"軌跡線":L"Trail");label(51,L"Row B");label(52,L"Row A");
  label(46,zh?L"保存視圖":L"Save view");
  bool canTrack=motion.identified||motion.single;
  bool canPlay=motion.unit=="s"||motion.unit=="ms"||motion.unit=="min"||motion.unit=="h";
  EnableWindow(ctrl(30),canTrack&&motion.keys.size()<=50001);
  EnableWindow(ctrl(26),canTrack);
  EnableWindow(ctrl(21),canPlay&&motion.count()>1);
  label(40,wide(model.file)+L" · "+number(motion.time(0))+L" … "+number(motion.time(motion.count()-1))+L" "+wide(motion.unit)+
    (canPlay?L"":L" · step only")+(motion.single?L" · single trajectory only by explicit opt-in":L""));
  inspecting=true;layout();ShowWindow(ctrl(60),SW_SHOWNA);
  auto& first=motion.keys[motion.initial];tracked=first.object;
  pathOverlay();showTime(restoredTime.value_or(first.time),first.row);
  motionLabels();
 }
 void motionLabels(){
  label(21,playing?L"Ⅱ":L"▷");label(26,linear?(zh?L"線性":L"Linear"):(zh?L"離散":L"Discrete"));
  label(53,number(speed)+L"×");label(47,std::wstring(zh?L"循環":L"Loop")+(loop?L" ✓":L""));
  label(30,std::wstring(zh?L"軌跡線":L"Trail")+(trail?L" ✓":L""));
 }
 std::optional<double> restoredTime;
 void motionCommand(int id){
  if(id==70){
   if(!playing)return;
   auto dt=std::chrono::duration<double>(Clock::now()-anchor).count()*speed;
   double t=anchorTime+dt*(motion.unit=="ms"?1000.:motion.unit=="min"?1./60:motion.unit=="h"?1./3600:1.);
   double end=motion.time(motion.count()-1);
   if(t>=end){
    if(loop){anchor=Clock::now();anchorTime=t=motion.time(0);}
    else{t=end;pauseFields();motionLabels();}
   }
   if(linear||motion.frame(t)!=motion.frame(cursor))showTime(t);
   return;
  }
  if(id!=20&&id!=21&&id!=22&&id!=25&&id!=26&&id!=27&&id!=30&&id!=46&&id!=47&&id!=51&&id!=52&&id!=53)return;
  bool resume=id==21&&!playing;pauseFields();motionLabels();
  auto f=motion.frame(cursor);
  if(resume){
   if(!IsWindowEnabled(ctrl(21)))return;
   if(f+1==motion.count())showTime(motion.time(0));
   anchorTime=cursor;anchor=Clock::now();playing=SetTimer(win,2,16,nullptr)!=0;
  }else if(id==20||id==22||id==27)showTime(motion.time(id==27?0:id==20?(f?f-1:0):std::min(f+1,motion.count()-1)));
  else if(id==25)showTime(read(24));
  else if(id==26&&IsWindowEnabled(ctrl(26))){linear=!linear;showTime(cursor,link.row);}
  else if(id==30&&IsWindowEnabled(ctrl(30))){trail=!trail;pathOverlay();invalidate();}
  else if(id==47)loop=!loop;
  else if(id==53)speed=speed==1?2:speed==2?.5:1;
  else if(id==46)saveMotion();
  else if((id==51||id==52)&&mesh.picked<visible.size()&&revision==live.Revision()){
   auto& p=visible[mesh.picked];link.row=id==51?p.b:p.a;finish(true);
  }
  motionLabels();
 }
 void saveMotion(){
  if(!link.row||live.Revision()!=revision)throw std::runtime_error("Select a valid position");
  std::ostringstream os;os.imbue(std::locale::classic());
  os<<std::setprecision(17)<<"motion/v1 "<<link.revision<<" "<<link.row<<" "<<cursor<<" "<<linear<<" "<<trail<<" "<<speed<<" "<<loop<<" "<<camera.yaw<<" "<<camera.pitch<<" "<<camera.zoom;
  DataModel::TypedDataset d;d.origin=DataModel::DatasetOrigin::Derived;d.sourceId=link.source;
  d.lineage.push_back({link.source,os.str()});
  d.columns.push_back({"time","Time"});d.columns.back().unit=motion.unit;
  d.rows.push_back({1,{DataModel::DatasetCell::Finite(cursor)}});
  if(!live.BeginTransaction("Animation view").Succeeded())throw std::runtime_error("transaction");
  try{
   auto result=live.PrepareTransaction([&](auto& doc,std::wstring&){
    unsigned n=0;do{output="motion-view-"+std::to_string(++n);}while(doc.datasets.Resolve({output}));
    return doc.datasets.Create({{output},L"3D · "+wide(link.source)+L" @ "+number(cursor),1,std::move(d),{}}).Succeeded();
   });
   if(!result.Succeeded()||!live.CommitTransaction().Succeeded())throw std::runtime_error("transaction");
   finish(true);
  }catch(...){live.CancelTransaction();output.clear();throw;}
 }
 void loadMotion(std::stop_token token){
  auto r=registry.Resolve({link.source});
  if(!r||r->revision!=link.revision)throw std::invalid_argument("Stale animation");
  if(link.source.starts_with("motion-view-")){
   auto& d=r->dataset;
   if(r->revision!=1||d.lineage.size()!=1||d.lineage[0].sourceDatasetId!=d.sourceId)throw std::invalid_argument("Changed bookmark");
   std::istringstream in(d.lineage[0].transformationId);in.imbue(std::locale::classic());
   std::string tag;double t;
   if(!(in>>tag>>link.revision>>link.row>>t>>linear>>trail>>speed>>loop>>camera.yaw>>camera.pitch>>camera.zoom)||
     tag!="motion/v1"||!camera.valid()||!std::isfinite(t)||(speed!=1&&speed!=.5&&speed!=2))throw std::invalid_argument("Invalid bookmark");
   link.source=d.sourceId;restoredTime=t;r=registry.Resolve({link.source});
   if(!r||r->revision!=link.revision)throw std::invalid_argument("Stale animation source");
  }
  synthetic=r->displayName.find(L"Synthetic")!=std::wstring::npos;
  auto snap=registry.Capture({link.source});
  if(!snap)throw std::invalid_argument("No animation source");
  loading=std::async(std::launch::async,[this,input=*snap,row=link.row,token]{
   auto m=motion.prepare(input,row,token);
   if((trail&&motion.keys.size()>50001)||((linear||trail)&&!motion.identified&&!motion.single))
    throw std::invalid_argument("Unsupported trail or interpolation");
   return m;
  });
 }
 void trace(const char* stage,Clock::time_point from){
  if(metrics.is_open())metrics<<stage<<","<<std::chrono::duration<double,std::milli>(Clock::now()-from).count()<<std::endl;
 }
 RenderSession device;
 P center{},pos{};
 P normal{0,0,1};
 bool tilted()const{return normal!=P{0,0,1};}
 P local(int i,P p)const{
  if(i!=2||!tilted())return p;
  P q{};
  for(int k=0;k<3;k++){
   q[0]+=(p[k]-pos[k])*sections[2].u[k];
   q[1]+=(p[k]-pos[k])*sections[2].v[k];
  }
  return q;
 }
 double extent=1;
 std::vector<DWORD> volumePalette;
 int active=2;
 bool large=false,solo=false,waiting=false,drag=false;
 POINT last{};
 uint64_t revision=live.Revision(),generation=0,ticket=0,layerVersion=0;
 std::stop_source stop;
 std::future<Model> loading;
 std::future<Cuts> cutting;
 std::future<DataModel::TypedDataset> sampling;
 std::vector<Style> styles;
 Cuts sections;
 P frameCenter[3]{};
 double frameExtent[3]{};
 void fitSlices(){
  for(int i=0;i<3;i++){
   P lo=local(i,pos),hi=lo;
   for(auto& path:sections[i].paths)for(auto world:path)for(int j=0;j<3;j++){
    auto p=local(i,world);
    lo[j]=std::min(lo[j],p[j]);hi[j]=std::max(hi[j],p[j]);
   }
   frameExtent[i]=extent*.025;
   for(int j=0;j<3;j++){
    frameCenter[i][j]=std::midpoint(lo[j],hi[j]);
    frameExtent[i]=std::max(frameExtent[i],(hi[j]-lo[j])/2);
   }
   if(sections[i].paths.empty()){frameCenter[i]=local(i,center);frameExtent[i]=extent;}
   if(model.image&&i==2&&tilted())frameCenter[i]={}; // UV image is centred on pos.
  }
 }
 HWND ctrl(int i){return GetDlgItem(win,i);}
 void label(int i,const std::wstring& s){
  if(i==48)notify(Notice::Info,s);else SetWindowTextW(ctrl(i),s.c_str());
 }
 int u(int x){return UI::Scale(x,GetDpiForWindow(win));}
 int sel(int id){return int(SendMessageW(ctrl(id),CB_GETCURSEL,0,0));}
 bool busy(){return movie.valid()||loading.valid()||sampling.valid()||fitting.valid();}
 void layout(){
  RECT r;GetClientRect(win,&r);int g=u(9),h=u(31),w=r.right-2*g;
  auto move=[&](int id,int x,int y,int width,int height){
   HWND child=ctrl(id);
   width=std::max(1,width);height=std::max(1,height);
   RECT before{};
   GetWindowRect(child,&before);MapWindowPoints(nullptr,win,reinterpret_cast<POINT*>(&before),2);
   if(before.left==x&&before.top==y&&before.right==x+width&&before.bottom==y+height)return;
   MoveWindow(child,x,y,width,height,TRUE);
  };
  int x=g,y=g;
  auto row=[&](std::initializer_list<std::pair<int,int>> items){
   int sum=0;for(auto [id,n]:items)sum+=n;
   for(auto [id,n]:items){int dx=(w+g)*n/sum;move(id,x,y,dx-g,(id==32||id==33||id==42||id==220)?h*8:h);x+=dx;}
   y+=h+g;x=g;
  };
  bool empty=!link.motion&&model.points.empty();
  auto visible=[&](int id,bool show){
   if(auto c=ctrl(id);c&&bool(GetWindowLongPtrW(c,GWL_STYLE)&WS_VISIBLE)!=show)ShowWindow(c,show?SW_SHOWNA:SW_HIDE);
  };
  if(!link.motion){
   for(int id:{20,21,22,23,24,25,26,27,30,31,32,33,34,35,36,40,49,50,55,54,53,51,52,61,211,224,225,81,82})visible(id,!empty);
   for(int id=41;id<=46;++id)visible(id,!empty&&!previewOpen);
   visible(47,!empty||loading.valid());
   visible(226,!empty&&previewOpen);
  }
  if(!empty)row({{30,122},{31,105},{32,145},{33,165},{34,85},{35,80},{36,90}});
  if(!link.motion){
   bool compact=w<u(1100);
   if(compactBar!=compact){
    compactBar=compact;lastTrail.clear();
    label(210,zh?L"場景":compact?L"List":L"Explorer");
    context();
   }
   if(empty)row({{220,145},{210,88},{221,150},{222,160},{223,140}});
   else if(compact)row({{220,118},{210,54},{211,66},{221,128},{222,106},{223,104},{224,76},{225,81},{81,65},{82,65}});
   else row({{220,135},{210,94},{211,76},{221,122},{222,108},{223,104},{224,220},{225,87},{81,73},{82,73}});
  }
  bool timeline=(animateBox||scan)&&!link.motion;
  for(int j=212;j<=219;j++)ShowWindow(ctrl(j),timeline?SW_SHOWNA:SW_HIDE);
  int top=y,ht=r.bottom-y-g-(empty?1:4+int(timeline))*(h+g);
  bool narrow=w<u(970);
  int side=narrow?(large?ht*2/3:ht/3):(large?w*2/3:std::min(w/3,u(360)));
  if(narrow&&showObjects)side=std::min(side,std::max(0,ht-g-u(185)));
  int available=empty||narrow||hideCuts?w:w-g-side,height=!empty&&narrow&&!hideCuts?ht-g-side:ht;
  int panel=(inspecting||showObjects)?std::min(u(312),available*2/5):0;
  move(10,g+panel,top,available-panel,height);
  int chart=profileRow?std::min(height/3,u(140)):0;
  int tools=showObjects?std::min(inspecting?std::max(height/2,u(130)):height,u(212)):0;
  for(int id:{200,201,202,203,204,205})visible(id,tools&&(!empty||id<=201));
  if(inspecting||showObjects){
   if(tools){
    int unit=(panel-g)/3;
    move(200,g,top,panel-g,u(24));move(201,g,top+u(25),panel-g,empty?tools-u(26):tools-2*h-u(38));
    for(int j=0;j<3;j++)move(202+j,g+j*unit,top+tools-h-g,unit-2,h);
    move(205,g,top+tools-2*h-g-2,panel-g,h);
   }
   move(60,g,top+tools,panel-g,height-chart-tools);
   if(chart)move(71,g,top+height-chart,panel-g,chart);
  }
  ShowWindow(ctrl(71),inspecting&&chart?SW_SHOWNA:SW_HIDE);
  for(int i=0;i<3;i++){
   HWND view=ctrl(i+11);
   ShowWindow(view,!empty&&!hideCuts&&(!large||active==i)?SW_SHOWNA:SW_HIDE);
   int dx=large?w:(w+g)/3-g,dy=large?ht:(ht+g)/3-g;
   move(i+11,narrow?g+(large?0:i*(dx+g)):w+g-side,narrow?top+ht-side:top+(large?0:i*(dy+g)),narrow?dx:side,narrow?side:dy);
  }
  y=top+ht+g;
  if(empty){
   if(loading.valid())row({{48,650},{47,130}});else row({{48,650}});
   return;
  }
  if(timeline)row({{216,230},{213,60},{212,120},{214,60},{215,320},{217,85},{218,90},{219,85}});
  row({{20,62},{21,62},{22,62},{23,204},{24,145},{25,92},{26,108},{27,114}});
  row({{40,450},{49,189},{50,115},{55,156}});
  if(!link.motion)move(226,g,y,w-u(148),h);
  row({{41,135},{42,174},{43,93},{44,70},{45,86},{46,145},{47,130}});
  row({{48,380},{54,125},{53,100},{51,110},{52,100},{61,100}});
  if(!model.points.empty()&&!link.motion)status();
 }
 void invalidate(){for(int i=10;i<=13;i++)InvalidateRect(ctrl(i),nullptr,FALSE);}
 DisplayBounds bounds;
 void display(DisplayBounds b){
  b.validate(center,extent);
  auto previous=bounds;
  bounds=b;
  try{build();}catch(...){bounds=previous;throw;}
  for(size_t i=0;i<mesh.sampleLayer.size();i++)
   mesh.sampleLayer[i]=vertex(mesh.values.at(i),0x67b3ca);
  mesh.sampleGeneration=++layerVersion;
  overlay();inspect();
 }
 Vertex vertex(P p,float kind)const{if(bounds.custom)return bounds.map(p,kind);return {float((p[0]-center[0])/extent),float((p[1]-center[1])/extent),float((p[2]-center[2])/extent),kind};}
 bool traceable(const Application::DatasetRecord* r)const{
  if(!r||r->revision!=1)return false;
  auto& d=r->dataset;
  return d.sourceId==model.id+"@"+std::to_string(model.version)&&!d.lineage.empty()&&
   d.lineage.front().sourceDatasetId==d.sourceId&&
   d.lineage.front().transformationId.starts_with("output="+r->id.value+";validated;sample/v1;")&&
   d.columns.size()>=4&&d.columns[0].id=="X"&&d.columns[1].id=="Y"&&d.columns[2].id=="Z"&&
   (d.columns[3].id=="TriangleIndex0"||d.columns[3].id=="VertexIndex0")&&d.rows.size()<=limit;
 }
 void highlight(size_t i){
  if(!traced||i>=traced->dataset.rows.size())return;
  auto& d=traced->dataset;auto& r=d.rows[i];
  mesh.pickedSample=i;link={traced->id.value,traced->revision,r.stableId};
  std::wstring info=L"Sample "+std::to_wstring(r.stableId)+L" · "+wide(d.columns[3].id)+L" "+std::to_wstring(r.cells[3].IntegerValue().value())+L" · XYZ";
  for(int k=0;k<3;k++)info+=L" "+number(r.cells[k].value);
  point=face=SIZE_MAX;
  (d.columns[3].id=="TriangleIndex0"?face:point)=size_t(r.cells[3].IntegerValue().value());
  label(48,info+L" · "+wide(d.sourceId));inspect();overlay();
 }
 void samples(const Application::DatasetRecord* r,uint64_t row){
  if(!traceable(r))throw std::invalid_argument("Missing, changed or unrelated sample source");
  Scene next;next.geometry=true;next.pointSize=4;
  size_t selected=SIZE_MAX;
  auto& d=r->dataset;
  for(auto& item:d.rows){
   if(item.stableId==row)selected=next.vertices.size();
   auto j=item.cells.at(3).IntegerValue();
   if(!j||*j<0||size_t(*j)>=(d.columns[3].id=="TriangleIndex0"?model.triangles.size():model.image?model.image->count():model.points.size()))throw std::invalid_argument("Invalid geometry index");
   P p{};
   for(int k=0;k<3;k++){
    auto x=DataModel::ExactNumericProjection(item.cells.at(k));
    if(!x||!std::isfinite(*x)||std::abs((*x-center[k])/extent)>1.00001)throw std::invalid_argument("Invalid sample");
    p[k]=*x;
   }
   next.vertices.push_back(vertex(p,0x67b3ca));
   next.values.push_back(p);next.rowIds.push_back(item.stableId);
  }
  if(row&&selected==SIZE_MAX)throw std::invalid_argument("Unknown sample ID");
  point=face=SIZE_MAX;if(profileRow){profileRow=false;profile=nullptr;layout();}
  latest=r->id.value;chosen.clear();layers.bind();
  mesh.showModel=true;mesh.values=std::move(next.values);mesh.rowIds=std::move(next.rowIds);
  traced=r;mesh.sampleLayer=std::move(next.vertices);
  mesh.sampleGeneration=++layerVersion;mesh.showSamples=true;
  mesh.picked=mesh.pickedSample=SIZE_MAX;
  overlay();inspect();
  label(48,r->displayName+(zh?L" · 穿透顯示 · 右鍵選點":L" · X-ray samples · Right-click to pick"));
  highlight(selected);
 }
 void pick(POINT click,HWND h,bool extend){
  RECT r{};GetClientRect(h,&r);if(!r.bottom||!r.right)return;
  auto nearest=Pick(mesh,camera,r.right,r.bottom,float(click.x),float(click.y),false,traced&&mesh.showSamples);
  if(nearest==SIZE_MAX)return;
  if(link.motion){pauseFields();motionLabels();selectMotion(nearest);return;}
  if(traced&&mesh.showSamples){
   if(!extend)chosen.clear();
   if(!chosen.erase(nearest))chosen.insert(nearest);
   highlight(nearest);
   label(48,(zh?L"選取 ":L"Selected ")+std::to_wstring(chosen.size())+L" · Row "+std::to_wstring(link.row));
   return;
  }
  point=original.empty()?nearest:original.at(nearest);face=SIZE_MAX;
  if(field>=0&&model.fields.at(field).cell)face=nearest/3;
  mesh.picked=nearest;
  if(!inspecting)command(61,0);
  inspect();overlay();
 }
 void build(bool recolor=false){
  auto begin=Clock::now();
  Scene next;next.geometry=true;next.lighting=sel(32);next.curve=model.trajectory;
  std::vector<unsigned> mapping;
  auto color=[&](unsigned k){auto c=styles.at(k).rgb;return c<=5?float(int(c)-6):float(c);};
  if(field>=0){
   auto& f=model.fields.at(field);
   bool mixed=blend.a==field&&blend.alpha>0;
   auto component=[&](size_t i){return mixed?blend.component(model,i):f.values.at(i);};
   auto value=[&](size_t j){
    if(f.components==1)return component(j);
    return std::hypot(component(3*j),component(3*j+1),component(3*j+2));
   };
   size_t size=f.cell?model.triangles.size():model.points.size(),base=f.cell?model.lines.size():0;
   if(!size||f.components!=1&&f.components!=3)throw std::invalid_argument("Unsupported field");
   if(!manual){
    int cacheKey=globalRange?field:-field-1;
    if(auto it=ranges.find(cacheKey);it!=ranges.end()&&(globalRange||!mixed))std::tie(lower,upper)=it->second;
    else{
     lower=INFINITY;upper=-INFINITY;
     auto at=f.name.rfind('@');
     for(auto& other:model.fields){
      if(&other!=&f&&(!globalRange||at==std::string::npos||other.name.rfind('@')!=at||
        !other.name.starts_with(f.name.substr(0,at+1))||!other.name.ends_with('s')||
        other.unit!=f.unit||other.cell!=f.cell||other.components!=f.components||other.type!=f.type))continue;
      if(&other!=&f){
       std::istringstream time(other.name.substr(at+1,other.name.size()-at-2));time.imbue(std::locale::classic());double stamp;
       if(!(time>>stamp)||!time.eof()||!std::isfinite(stamp))continue;
      }
      for(size_t i=base;i<size+base;i++){
       double x=!globalRange?value(i):f.components==1?other.values.at(i):std::hypot(other.values.at(3*i),other.values.at(3*i+1),other.values.at(3*i+2));
       if(std::isfinite(x)){lower=std::min(lower,x);upper=std::max(upper,x);}
      }
     }
     if(globalRange||!mixed)ranges[cacheKey]={lower,upper};
    }
   }
   if(model.image&&model.image->packed&&!manual){lower=model.image->minValue;upper=model.image->maxValue;}
   if(!std::isfinite(upper-lower)||lower>upper)throw std::invalid_argument("Invalid field range");
   size_t outside=0,missing=0;
   auto rgb=[&](double x)->float{
    if(std::isinf(x))throw std::overflow_error("Field magnitude overflow");
    if(std::isnan(x)){++missing;return 0x888888;}
    if(categories){
     if(x!=std::floor(x)||std::abs(x)>2147483647)throw std::domain_error("Category requires integer codes");
     return float(0x404040|((unsigned(int(x))*2654435761u)&0xbfbfbf));
    }
    if(x<lower||x>upper){++outside;return x<lower?0x9e64d4:0xff4661;}
    if(diverging){
     double amplitude=std::max(std::abs(lower),std::abs(upper));
     unsigned faded=unsigned(245-195*(amplitude?std::abs(x)/amplitude:0));
     return float(x<0?(faded<<16)|(faded<<8)|245:(245<<16)|(faded<<8)|faded);
    }
    double v=lower==upper?.5:(x-lower)/(upper-lower);
    return float((unsigned(42+208*v)<<16)|(unsigned(108+81*v)<<8)|unsigned(225-170*v));
   };
   if(model.image&&model.image->packed){
    volumePalette.resize(98304);
    for(int v=-32768;v<=65535;++v)volumePalette[v+32768]=DWORD(rgb(v));
    outside=missing=0;
   }
   auto legend=[&]{
    std::wstring info=fieldCaption()+(f.cell?L" [cell]":L" [point]")+(f.components==3?L" |v|":L"");
    if(!categories)info+=manual?L" · Manual":globalRange?L" · Global":L" · Current frame";
    if(categories)info+=L" · Category";
    else if(diverging){
     auto amplitude=std::max(std::abs(lower),std::abs(upper));
     info+=L" · "+number(-amplitude)+L" blue / 0 / red "+number(amplitude);
    }else info+=L" · "+number(lower)+L" blue → gold "+number(upper);
    if(model.image&&model.image->packed)info+=zh?L" · 3D 抽樣顯示":L" · 3D sampled preview";
    else info+=L" · outside "+std::to_wstring(outside)+L" · NaN (grey) "+std::to_wstring(missing);
    if(f.name.starts_with("Synthetic"))info+=L" · Synthetic Field Data";
    label(48,info);trace("field_prepare_ms",begin);
   };
   if(recolor){
    if(mesh.vertices.size()!=size*(f.cell?3:1))throw std::logic_error("Field topology mismatch");
    colors.resize(size);
    for(size_t i=0;i<size;i++)colors[i]=rgb(value(base+i));
    for(size_t i=0;i<mesh.vertices.size();++i)mesh.vertices[i].kind=colors[f.cell?i/3:i];
    ++generation;legend();inspect();InvalidateRect(ctrl(10),nullptr,FALSE);return;
   }
   if(f.cell){
    if(size>limit/3)throw std::length_error("Cell color vertex budget exceeded");
    for(size_t i=0;i<size;i++){
     float c=rgb(value(base+i));
     for(auto k:model.triangles[i]){mapping.push_back(k);next.indices.push_back(unsigned(next.vertices.size()));next.vertices.push_back(vertex(model.points[k],c));}
    }
   }else{
    for(size_t i=0;i<size;i++)next.vertices.push_back(vertex(model.points[i],rgb(value(i))));
    for(auto face:model.triangles)next.indices.insert(next.indices.end(),face.begin(),face.end());
   }
   legend();
  }else if(model.materialIds.empty()){
   for(auto p:model.points)next.vertices.push_back(vertex(p,color(0)));
   for(auto f:model.triangles)next.indices.insert(next.indices.end(),f.begin(),f.end());
  }else{
   std::unordered_map<uint64_t,unsigned> cache;
   for(size_t j=0;j<model.triangles.size();j++){
    unsigned mat=model.materialIds.at(j);
    for(auto idx:model.triangles[j]){
     auto [it,fresh]=cache.emplace((uint64_t(mat)<<32)|idx,unsigned(next.vertices.size()));
     if(fresh){mapping.push_back(idx);next.vertices.push_back(vertex(model.points[idx],color(mat)));}
     if(next.vertices.size()>limit)throw std::length_error("material GPU budget");
     next.indices.push_back(it->second);
    }
   }
  }
  point=face=SIZE_MAX;original=std::move(mapping);
  next.connectivityGeneration=++generation;
  next.overlayVersion=mesh.overlayVersion;
  next.values=std::move(mesh.values);next.rowIds=std::move(mesh.rowIds);
  next.sampleLayer=std::move(mesh.sampleLayer);
  next.sampleGeneration=mesh.sampleGeneration;
  next.showSamples=mesh.showSamples;next.showModel=mesh.showModel;
  next.pickedSample=mesh.pickedSample;
  mesh=std::move(next);device.blocked=false;
  if(traced&&mesh.pickedSample!=SIZE_MAX)highlight(mesh.pickedSample);
  else inspect();
 }
 void overlay(){
  mesh.overlay.clear();mesh.foregroundLines=0;++mesh.overlayVersion;
  if(face<model.triangles.size()){
   auto t=model.triangles[face];
   for(int j=0;j<3;j++){
    mesh.overlay.push_back(vertex(model.points[t[j]],4));
    mesh.overlay.push_back(vertex(model.points[t[(j+1)%3]],4));
   }
  }
  for(int i=0;i<3;i++){
   if(!layers.get().slices||(solo&&i!=active))continue;
   P p=pos;int a=axes[i][0],b=axes[i][1];
   auto put=[&](P v){mesh.overlay.push_back(vertex(v,float(i+3)));};
   if(i==2&&tilted()){
    if(waiting)continue;
    put(pos);for(int z=0;z<3;++z)p[z]=pos[z]+extent*.75*normal[z];put(p);
    for(int j=0;j<4;j++)for(int offset=0;offset<2;offset++){
     int k=(j+offset)%4;
     for(int z=0;z<3;z++)p[z]=pos[z]+extent*((k==1||k==2?1:-1)*sections[2].u[z]+(k>=2?1:-1)*sections[2].v[z]);
     put(p);
    }
   }else
   for(int j=0;j<4;j++){
    double da=(model.high[a]-model.low[a])*.55+.025*extent,db=(model.high[b]-model.low[b])*.55+.025*extent;
    p[a]=center[a]+(j==1||j==2?da:-da);p[b]=center[b]+(j>=2?db:-db);
    put(p);p[j%2?b:a]=2*center[j%2?b:a]-p[j%2?b:a];put(p);
   }
   if(!waiting)for(auto& path:sections[i].paths)for(size_t k=1;k<path.size()&&mesh.overlay.size()<93000;k++){put(path[k-1]);put(path[k]);}
  }
  auto& a=layers.get();
  auto base=mesh.overlay.size();
  auto guide=[&](P x,P y,unsigned color){
   mesh.overlay.push_back(vertex(x,float(color)));mesh.overlay.push_back(vertex(y,float(color)));
  };
  if(a.fit&&a.plane)PlaneGrid(*a.fit,[&](P x,P y){guide(x,y,0x65DAB9);});
  size_t shown=0;
  if(mesh.showSamples)for(auto i:chosen){
   if(shown++>=1000)break;
   auto p=mesh.values.at(i);
   for(int k=0;k<3;k++){auto l=p,h=p;l[k]-=.018*extent;h[k]+=.018*extent;guide(l,h,0xFFDA65);}
  }
  auto r=preview?&*preview:a.region.get();
  if(r&&r->visible){
   if(animateBox)r->wire([&](P x,P y,unsigned c){
    for(int j=0;j<3;j++){x[j]+=delta[j]*phase;y[j]+=delta[j]*phase;}
    guide(x,y,c);
   });
   else r->wire(guide);
   if(!animateBox)for(int k=0;k<3;k++)guide(r->center,handle(*r,k),3+k);
  }
  mesh.foregroundLines=mesh.overlay.size()-base;
  invalidate();
 }
 void status(){
  auto& s=sections[active];
  std::wstring info=active==2&&tilted()?L"UV   ":std::wstring(1,L"XYZ"[active])+L"   ";
  if(waiting)info+=zh?L"正在更新截面…":L"Updating section…";
  else{
   info+=(zh?L"閉合 ":L"Closed ")+std::to_wstring(s.closed)+(zh?L"    開放 ":L"    Open ")+std::to_wstring(s.open);
   if(s.valid())info+=(zh?L"    面積 ":L"    Area ")+number(s.area)+(zh?L"    周長 ":L"    Perimeter ")+number(s.perimeter)+(zh?L"    等效直徑 ":L"    Equivalent diameter ")+number(s.diameter);
   else info+=s.ambiguous?(zh?L"    拓撲不確定":L"    Ambiguous topology"):(zh?L"    無可量測封閉截面":L"    No measurable closed section");
  }
  RECT r{};GetClientRect(ctrl(40),&r);
  if(s.valid()&&!waiting&&r.right<u(700)){
   info=(active==2&&tilted()?L"UV":std::wstring(1,L"XYZ"[active]))+L"   "+std::to_wstring(s.closed)+
        (zh?L" 閉合   面積 ":L" closed   A ")+number(s.area)+(zh?L"   周長 ":L"   P ")+number(s.perimeter)+L"   Ø "+number(s.diameter);
  }
  if(model.triangles.empty())info=zh?L"點雲／曲線 · 截面僅採集共面點":L"Point cloud · Save section collects coplanar points only";
  if(model.image){
   auto& g=*model.image;
   info=L"VTI "+std::to_wstring(g.size[0])+L" × "+std::to_wstring(g.size[1])+L" × "+std::to_wstring(g.size[2])+
     (zh?L" · 最近格點":L" · Nearest voxel");
   if(g.packed)info+=zh?L" · 3D 抽樣，切片取自完整資料":L" · Sampled 3D, full source slices";
  }
  label(40,info);EnableWindow(ctrl(41),!waiting&&!busy()&&(s.valid()||(!model.points.empty()&&model.triangles.empty()&&!model.trajectory)));if(!drag)inspect();
 }
 bool locateProfile(const Application::DatasetRecord* r){
  if(!r||r->revision!=1||link.revision!=r->revision)return false;
  auto& d=r->dataset;
  if(d.sourceId!=model.id+"@"+std::to_string(model.version)||d.lineage.empty()||
     d.lineage.front().sourceDatasetId!=d.sourceId||
     !d.lineage.front().transformationId.starts_with("output="+r->id.value+";validated;profile/v2;single-enclosing-loop;line="))return false;
  auto n=d.columns.size();
  if(n<17||d.columns[9].id!="Area"||d.columns[n-2].id!="LineIndex0"||d.columns.back().id!="ArcLength"||
     d.rows.size()<2||d.rows.size()>10000)return false;
  for(auto& row:d.rows)if(row.stableId==link.row){
   auto line=row.cells.at(n-2).IntegerValue();auto arc=DataModel::ExactNumericProjection(row.cells.at(n-1));
   if(!line||*line<0||size_t(*line)>=model.lines.size()||!arc)return false;
   double length;auto plane=Along(model,*line,*arc,length);
   for(int j=0;j<3;j++)if(row.cells.at(3*j).value!=plane.origin[j]||row.cells.at(3*j+1).value!=plane.normal[j])return false;
   if(profile!=r){
    profileMax=0;
    for(size_t j=0;j<d.rows.size();++j){
     auto& item=d.rows[j];auto a=DataModel::ExactNumericProjection(item.cells[n-1]);
     if(item.stableId!=j+1||item.cells[n-2].IntegerValue()!=line||!a||*a!=length*(double(j)/(d.rows.size()-1)))return false;
     auto value=DataModel::ExactNumericProjection(item.cells[9]);
     if(value&&std::isfinite(*value))profileMax=std::max(profileMax,*value);
    }
   }
   profile=r;profileIndex=row.stableId-1;
   pos=plane.origin;normal=plane.normal;active=2;
   label(49,number(normal[0])+L" "+number(normal[1])+L" "+number(normal[2]));
   profileRow=true;sync(true,true);layout();InvalidateRect(ctrl(71),nullptr,FALSE);
   label(48,(zh?L"剖面 #":L"Profile #")+std::to_wstring(link.row)+L" · Path "+std::to_wstring(*line)+L" · s = "+number(*arc));
   return true;
  }
  return false;
 }
 void sync(bool change=true,bool fromProfile=false){
  if(model.points.empty())return;
  if(change){
   if(scan&&(pos!=scan->at(phase)||normal!=scan->slice(phase,2).normal)){scanCommand(219);notify(Notice::Info,zh?L"切面手動定位，已離開掃描":L"Manual plane positioning ended the scan");}
   if(!fromProfile&&profileRow){profileRow=false;profile=nullptr;layout();}
   if(model.image&&!tilted()&&!scan){
    for(int d=0;d<3;++d){
     auto& grid=*model.image;
     double index=std::clamp(std::round((pos[d]-model.low[d])/grid.spacing[d]),0.,double(grid.size[d]-1));
     size_t stride=d==0?1:d==1?grid.size[0]:grid.size[0]*grid.size[1];
     pos[d]=std::fma(double(grid.extent[2*d])+index,grid.spacing[d],grid.origin[d]);
    }
   }
   if(animateBox)updateMotionCuts();
   ++ticket;waiting=true;request=Clock::now();
   if(cutting.valid())stop.request_stop();
   SetTimer(win,1,10,nullptr);
   startCuts();
  }
  for(int i=0;i<3;i++)SendMessageW(ctrl(20+i),BM_SETCHECK,i==active,0);
  label(24,number(pos[active]));
  auto span=model.high[active]-model.low[active];
  SendMessageW(ctrl(23),TBM_SETPOS,TRUE,span?LPARAM(10000*std::clamp((pos[active]-model.low[active])/span,0.,1.)):0);
  status();
  if(!waiting||!completed)overlay();
 }
 uint64_t running=0,cutVersion=0,completed=0;
 double computeMs=0; // worker writes once, consumed only after future.get()
 Clock::time_point previousBatch{};
 bool forceWarp=false;
 static constexpr UINT CutWake=WM_APP+0x591;
 void startCuts(){
  if(waiting&&!cutting.valid()&&!busy()){
   running=ticket;cutVersion=model.version;stop=std::stop_source();
   cutting=std::async(std::launch::async,[this,p=pos,dir=normal,t=stop.get_token(),target=win,serial=running]{
    auto begin=Clock::now();
    Cuts results;
    for(int j=0;j<3;j++){Plane plane{p,{}};plane.normal[j]=1;if(j==2)plane.normal=dir;results[j]=Cut(model,plane,{t});}
    computeMs=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
    // A wakeup only. poll() owns publication and performs the version checks.
    // Retain the timer for exceptions, a full queue or an early wakeup.
    PostMessageW(target,CutWake,WPARAM(serial),0);
    return results;
   });
  }
 }
 // One complete backing surface per slice. Never expose the new crosshair on old contours.
 struct Pane {
  HDC dc{}; HBITMAP bitmap{}; HGDIOBJ prev{}; int width{},height{};
  uint64_t frame{};
  void release(){
   if(dc&&prev)SelectObject(dc,prev);
   if(bitmap)DeleteObject(bitmap);
   if(dc)DeleteDC(dc);
   dc=nullptr;bitmap=nullptr;prev=nullptr;frame=0;
  }
  ~Pane(){release();}
  bool ensure(HDC target,int w,int h){
   if(dc&&w==width&&h==height)return true;
   release();width=w;height=h;
   dc=CreateCompatibleDC(target);bitmap=CreateCompatibleBitmap(target,w,h);
   if(!dc||!bitmap||!(prev=SelectObject(dc,bitmap))){release();return false;}
   return true;
  }
 } panes[3];
 // Only restore a view after explicit file selection and a matching content ID.
 // The project never supplies a path to open.
 void restore(){
  auto ids=registry.OrderedIds();
  for(auto it=ids.rbegin();it!=ids.rend();++it){
   if(!returnSource.empty()&&link.source.starts_with("geometry-")&&it->value!=link.source)continue;
   auto rec=registry.Resolve(*it);
   if(!rec||rec->revision!=1||rec->dataset.sourceId!=model.id+"@"+std::to_string(model.version)||rec->dataset.lineage.empty())continue;
   auto& entry=rec->dataset.lineage.front();
   if(entry.sourceDatasetId!=rec->dataset.sourceId||!entry.transformationId.starts_with("output="+rec->id.value+";validated;"))continue;
   auto mark=entry.transformationId.rfind(";view2 ");
   if(mark==std::string::npos)continue;
   std::istringstream input(entry.transformationId.substr(mark+7));input.imbue(std::locale::classic());
   Camera c=camera;P p;int axis,light,mode,mat;unsigned seed,n;bool one;
   if(!(input>>c.yaw>>c.pitch>>c.zoom>>p[0]>>p[1]>>p[2]>>axis>>light>>mode>>n>>seed>>mat>>one)||
      !c.valid()||!std::isfinite(c.zoom)||axis<0||axis>2||light<0||light>3||mode<0||mode>3||mat<0||size_t(mat)>=styles.size()||n<1||n>1000000)return;
   auto ob=entry.transformationId.rfind(";oblique1 ");
   if(ob==std::string::npos)for(int i=0;i<3;i++)if(!(p[i]>=model.low[i]&&p[i]<=model.high[i]))return;
   auto restored=styles;
   for(auto& style:restored){
    double value;
    if(!(input>>style.rgb>>value)||style.rgb>0xffffff||!(value==-1||(value>=0&&value<=1)))return;
    if(value>=0)style.value=value;
   }
   input>>std::ws;
   if(!input.eof()){
    P dir;
    if(!(input>>dir[0]>>dir[1]>>dir[2])||!(std::abs(std::hypot(dir[0],dir[1],dir[2])-1)<1e-10))return;
    normal=dir;label(49,number(dir[0])+L" "+number(dir[1])+L" "+number(dir[2]));
   }
   int index;double lo,hi;bool cat,fixed;
   if(input>>index>>cat>>fixed>>lo>>hi && index>=0 && size_t(index)<model.fields.size()&&std::isfinite(hi-lo)&&lo<=hi&&(!cat||(model.fields[index].cell&&model.fields[index].components==1))){
    field=index;categories=cat;manual=fixed;lower=lo;upper=hi;
    bool div,repeat;double rate;
    globalRange=false;
    if(input>>div>>repeat>>rate&&(rate==.5||rate==1||rate==2)){diverging=div;loop=repeat;speed=rate;bool global;if(input>>global)globalRange=global;
     std::string mode;double time;
     if(input>>mode>>time&&mode=="linear"&&!cat){
      auto saved=FieldTimeline(model,field,true).sample(time,true);
      if(saved.a!=field)throw std::invalid_argument("Stale field time");
      blend=saved;fieldLinear=true;
     }
    }
   }
   styles=std::move(restored);camera=c;pos=p;active=axis;solo=one;
   SendMessageW(ctrl(32),CB_SETCURSEL,light,0);SendMessageW(ctrl(33),CB_SETCURSEL,mat,0);
   SendMessageW(ctrl(42),CB_SETCURSEL,mode,0);
   label(43,std::to_wstring(n));label(45,std::to_wstring(seed));
   auto tag=entry.transformationId.rfind(";scan1 ");
   if(tag!=std::string::npos&&!animateBox&&!link.motion&&!model.trajectory){
    std::istringstream saved(entry.transformationId.substr(tag+7));saved.imbue(std::locale::classic());
    Scan plan;double time,rate;bool repeat;
    if(saved>>time>>plan.seconds>>plan.bounce>>repeat>>rate>>plan.first[0]>>plan.first[1]>>plan.first[2]>>plan.last[0]>>plan.last[1]>>plan.last[2]){
     std::string option;
     if(saved>>option&&option==";order1"){
      if(!(saved>>plan.order)||(saved>>std::ws).peek()!=EOF)throw std::invalid_argument("Invalid saved axis order");
     }
     if(ob!=std::string::npos){
      plan.orientation=Oblique::decode(entry.transformationId.substr(ob+10));
      auto same=[](P x,P y){for(int i=0;i<3;++i)if(!std::isfinite(x[i])||!std::isfinite(y[i])||std::abs(x[i]-y[i])>1e-12)return false;return true;};
      if(!same(plan.slice(time,2).normal,normal))throw std::invalid_argument("Invalid saved normal");
     }
     plan.check(model);
     if(plan.at(time)!=p||!(rate==1||rate==2||rate==.5))throw std::invalid_argument("Invalid saved scan");
     scan=plan;speed=rate;loop=repeat;
     label(217,number(speed)+L"×");SendMessageW(ctrl(218),BM_SETCHECK,loop,0);
     layout();scanFrame(time);
    }
   }
   if(solo)label(30,zh?L"顯示三面":L"All planes");
   if(styles[mat].value)label(35,number(*styles[mat].value));
   return;
  }
 }
 void poll(){
  auto done=[](auto& f){return f.valid()&&f.wait_for(std::chrono::seconds(0))==std::future_status::ready;};
  if(movie.valid()){
   if(done(movie)){
    KillTimer(win,1);
    auto result=movie.get();layout();context();
    if(stop.stop_requested()&&!result.Succeeded())notify(Notice::Warning,zh?L"匯出已取消":L"Export cancelled");
    else if(result.Succeeded())notify(Notice::Ready,(zh?L"動畫匯出完成 · ":L"Animation exported · ")+std::to_wstring(result.framesWritten));
    else notify(Notice::Error,result.diagnostic);
   }else if(shownPercent!=moviePercent.load()){
    shownPercent=moviePercent.load();
    notify(Notice::Progress,(zh?L"匯出掃描 ":L"Exporting scan ")+std::to_wstring(shownPercent)+L"%");
   }
   return;
  }
  if(done(loading)){
   model=loading.get();
   if(link.nextTool==StackMenu&&revision!=live.Revision()){model={};throw std::runtime_error("Stale stack");}
   if(!returnSource.empty()&&(returnSource!=model.id+"@"+std::to_string(model.version)||revision!=live.Revision())){
    model={};throw std::runtime_error("Source model or revision mismatch");
   }
   if(stop.stop_requested()){model={};context();layout();invalidate();return;}
   notify(Notice::Ready,zh?L"就緒":L"Ready");
   styles.resize(model.materials.size());extent=0;
   for(int j=0;j<3;j++){center[j]=pos[j]=std::midpoint(model.low[j],model.high[j]);extent=std::max(extent,(model.high[j]-model.low[j])/2);}
   if(!extent)extent=1;
   for(size_t j=0;j<model.materials.size();j++){
    if(j)styles[j].rgb=unsigned(0x444444+((j*0x396797)&0xbababa));
    auto name=j?wide(model.materials[j]):(zh?L"未指定材質":L"Unassigned");
    SendMessageW(ctrl(33),CB_ADDSTRING,0,LPARAM(name.c_str()));
   }
   SendMessageW(ctrl(33),CB_SETCURSEL,model.materialIds.empty()?0:model.materialIds.front(),0);
   if(!restoredTime)camera.zoom=1.48f;camera.ortho=true;camera.grid=false;camera.axes=false;
   if(link.motion){KillTimer(win,1);startMotion();return;}
   layout();
   if(model.image){
    for(size_t j=0;j<model.fields.size();++j){
     auto& f=model.fields[j];
     if(f.components==1&&std::any_of(f.values.begin(),f.values.end(),[](double x){return std::isfinite(x);})){field=int(j);break;}
    }
   }
   if(study||model.image)SendMessageW(ctrl(42),CB_SETCURSEL,1,0);
   if(model.triangles.empty())SendMessageW(ctrl(42),CB_SETCURSEL,1,0);
   if(model.image&&model.image->packed){SendMessageW(ctrl(42),CB_SETCURSEL,3,0);label(43,L"1000");}
   if(link.nextTool==StackMenu){field=link.mask?-1:0;showObjects=true;layout();}else restore();
   fitSlices();build();sync();
   trace("prepared",start);
   if(field<0)label(48,wide(model.format+" · "+model.coordinates+" · "+model.unit+" · r"+std::to_string(model.version)+" · "+model.file)+L"    "+std::to_wstring(model.points.size())+(zh?L" 點    排除 ":L" points    excluded ")+std::to_wstring(model.excludedRows.size())+(zh?L" · 僅供幾何研究":L" · Research only"));
   if(field>=0){if(manual)label(54,number(lower)+L" "+number(upper));}
   if(link.nextTool==StackMenu){
    if(link.mask)notify(Notice::Info,zh?L"二值體素表面 · 非解析實體 · 右鍵匯出 OBJ":L"Binary voxel surface · not a solid · right-click for OBJ");
    else notify(Notice::Info,(model.image?(zh?L"完整格點 · ":L"Volume · "):(zh?L"僅觀測點，其他未知 · ":L"Observed only, gaps unknown · "))+wide(model.file));
   }else if(!link.source.empty()){
    auto r=registry.Resolve({link.source});
    if(traceable(r)&&r->revision==link.revision)samples(r,link.row);
    else if(r&&r->revision==link.revision&&r->id.value.starts_with("region.v1.")&&r->dataset.rows.size()==1&&r->dataset.rows[0].stableId==link.row){
     restoreLinkedRegion(*r);retainModel=true;
     if(!inspecting)command(61,0);
    }
    else if(locateProfile(r)){if(!inspecting)command(61,0);inspect();}
    else if(!returnSource.empty())label(48,(zh?L"已還原模型 · ":L"Model restored · ")+wide(returnSource));
    else label(48,zh?L"選取列無法追溯至此模型版本":L"Selected row cannot be traced to this model revision");
   }
  }
  if(done(cutting)){
   if(running!=ticket||stop.stop_requested()){try{cutting.get();}catch(...){} if(metrics.is_open())metrics<<"discard,"<<running<<"\n";}
   else if(cutVersion!=model.version||revision!=live.Revision()){
    cutting.get();pauseFields();throw std::runtime_error("Stale slice source");
   }
   else{
    auto next=cutting.get();
    if(profileRow)RequireEnclosingRing(next[2]);
    sections=std::move(next);completed=running;waiting=false;
    if(!drag)fitSlices();
    sync(false);trace("section_ready",request);trace("section_from_init",start);
    if(metrics.is_open())metrics<<"compute_ms,"<<computeMs<<"\n";
    // Finish visible panes in this UI turn, before another timer can advance the scan.
    bool all=true;
    for(int i=0;i<3;i++){
     if(IsWindowVisible(ctrl(11+i)))UpdateWindow(ctrl(11+i));
     all&=panes[i].frame==completed;
    }
    if(all&&metrics.is_open()){
     trace("xyz_blit_ms",request);
     metrics<<"batch,"<<completed<<","<<cutVersion<<","<<phase<<","<<playing;
     for(auto& pane:panes)metrics<<","<<pane.frame;
     for(auto& c:sections)metrics<<","<<c.paths.size();
     metrics<<"\n";
     if(playing&&previousBatch!=Clock::time_point{})trace("xyz_interval_ms",previousBatch);
     previousBatch=playing?Clock::now():Clock::time_point{};
    }
   }
  }
  startCuts();
  if(done(fitting)){
   auto fit=fitting.get();
   if(!stop.stop_requested()&&revision==live.Revision()&&traced&&fit->rows==mesh.rowIds){
    auto a=layers.get();a.fit=std::move(fit);
    if(restoringPlane)layers.bind(std::move(a));
    else{a.plane=true;layers.change(std::move(a));}
    applyLayers();
    if(!inspecting)command(61,0);
    label(48,L"OLS · n="+std::to_wstring(mesh.rowIds.size()));
   }else label(48,zh?L"擬合已取消或過期":L"Cancelled or stale fit");
  }
  if(done(sampling)){
   bool keep=std::exchange(stay,false);
   auto data=sampling.get();
   if(!stop.stop_requested())commit(std::move(data),keep);
  }
  if(!busy()&&!cutting.valid()&&!waiting){
   KillTimer(win,1);
   if(!link.motion){
    if(stop.stop_requested()&&model.points.empty())notify(Notice::Warning,zh?L"已取消匯入":L"Import cancelled");
    context();
   }
  }
 }
 void commit(DataModel::TypedDataset t,bool keep=false){
  double n=read(43),seed=read(45);
  if(!(n>=1&&n<=1000000&&n==floor(n)&&seed>=0&&seed<=UINT_MAX&&seed==floor(seed)))throw std::invalid_argument("count or seed");
  std::ostringstream settings;settings.imbue(std::locale::classic());
  settings<<std::setprecision(17)<<";view2 "<<camera.yaw<<" "<<camera.pitch<<" "<<camera.zoom<<" "<<pos[0]<<" "<<pos[1]<<" "<<pos[2]<<" "<<active<<" "<<sel(32)<<" "<<sel(42)<<" "<<unsigned(n)<<" "<<unsigned(seed)<<" "<<sel(33)<<" "<<solo;
  for(auto& style:styles)settings<<" "<<style.rgb<<" "<<style.value.value_or(-1.);
  for(double value:normal)settings<<" "<<value;
  settings<<" "<<field<<" "<<categories<<" "<<manual<<" "<<lower<<" "<<upper<<" "<<diverging<<" "<<loop<<" "<<speed;
  settings<<" "<<globalRange;
  if(field>=0&&fieldLinear)settings<<" linear "<<std::setprecision(17)<<(blend.a==field?blend.time:FieldTimeline(model,field,true).selected);
  if(scan){
   settings<<" ;scan1 "<<phase<<" "<<scan->seconds<<" "<<scan->bounce<<" "<<loop<<" "<<speed;
   for(auto p:{scan->first,scan->last})for(double x:p)settings<<" "<<x;
   if(!scan->order.empty())settings<<" ;order1 "<<scan->order;
   if(scan->orientation)settings<<" ;oblique1 "<<scan->orientation->encode();
  }
  t.lineage.front().transformationId+=settings.str();
  if(live.Revision()!=revision||!live.BeginTransaction("Geometry").Succeeded())throw std::runtime_error("stale document");
  try{
   auto result=live.PrepareTransaction([&](auto& doc,std::wstring&){
    unsigned n=0;
    do{output="geometry-"+std::to_string(++n);}while(doc.datasets.Resolve({output}));
    t.lineage.front().transformationId="output="+output+";validated;"+t.lineage.front().transformationId;
    return doc.datasets.Create({{output},wide(model.format)+L" · "+std::to_wstring(n),1,std::move(t),{}}).Succeeded();
   });
   if(!result.Succeeded()||!live.CommitTransaction().Succeeded())throw std::runtime_error("transaction");
   retainModel=true;
   if(!keep){finish(true);return;}
   changed=true;traced=profile=nullptr;latest=output;refreshSources();
  }catch(...){live.CancelTransaction();output.clear();throw;}
  samples(traced,0);
  highlight(0);
  if(!inspecting)command(61,0);
 }
 void exportSlice(int width){
  auto& s=sections[active];
  if(waiting||cutting.valid()||s.paths.empty())throw std::runtime_error("No current section");
  if(!pngContour&&!pngText&&!pngAxes)throw std::runtime_error("Choose PNG content");
  wchar_t path[32768]{};OPENFILENAMEW of{sizeof of};of.hwndOwner=win;of.lpstrFile=path;of.nMaxFile=32768;
  of.lpstrFilter=L"PNG\0*.png\0";of.lpstrDefExt=L"png";of.Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
  if(!GetSaveFileNameW(&of))return;
  int a=axes[active][0],b=axes[active][1];
  auto title=active==2&&tilted()?L"U / V   n = "+number(normal[0])+L", "+number(normal[1])+L", "+number(normal[2]):
    std::wstring(1,L"XYZ"[a])+L" / "+L"XYZ"[b]+L"    "+L"XYZ"[active]+L" = "+number(pos[active]);
  std::wstring caption=s.valid()?L"Total A = "+number(s.area)+L"     P = "+number(s.perimeter)+L"     loops = "+std::to_wstring(s.closed):L"No valid closed measurement";
  caption+=L" · "+wide(model.unit=="unknown"?"unit unknown":model.unit);
  double scale=width*.38/frameExtent[active];
  bool bar=pngScale&&model.unit!="unknown"&&model.coordinates=="Physical";
  auto unit=bar?number(width*.15/scale)+L" "+wide(model.unit):L"";
  BITMAPINFO bi{};bi.bmiHeader={sizeof(BITMAPINFOHEADER),width,-width,1,32,BI_RGB};
  void* bits=nullptr;auto dc=CreateCompatibleDC(nullptr);
  auto bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
  if(!dc||!bitmap){if(dc)DeleteDC(dc);if(bitmap)DeleteObject(bitmap);throw std::runtime_error("PNG allocation");}
  auto old=SelectObject(dc,bitmap);
  RECT rect{0,0,width,width};auto color=UI::Current::Background;
  SetDCBrushColor(dc,color);FillRect(dc,&rect,(HBRUSH)GetStockObject(DC_BRUSH));
  auto pen=CreatePen(PS_SOLID,width/400,ink[active]);auto oldPen=SelectObject(dc,pen);
  if(pngContour)for(auto& path:s.paths){
   bool first=true;
   for(auto p:path){
    auto q=local(active,p);int x=int(width*.5+scale*(q[a]-frameCenter[active][a])),y=int(width*.5-scale*(q[b]-frameCenter[active][b]));
    if(first)MoveToEx(dc,x,y,nullptr);else LineTo(dc,x,y);first=false;
   }
  }
  auto font=CreateFontW(-width/46,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,NONANTIALIASED_QUALITY,0,L"Segoe UI");
  auto prior=SelectObject(dc,font);SetTextColor(dc,UI::Current::Text);SetBkMode(dc,TRANSPARENT);
  if(pngAxes)TextOutW(dc,width/30,width/40,title.c_str(),int(title.size()));
  if(pngText)TextOutW(dc,width/30,width*94/100,caption.c_str(),int(caption.size()));
  if(bar){
   MoveToEx(dc,width/20,width*9/10,nullptr);LineTo(dc,width/5,width*9/10);
   TextOutW(dc,width/5+10,width*89/100,unit.c_str(),int(unit.size()));
  }
  GdiFlush();auto data=static_cast<uint8_t*>(bits);
  for(int k=0;k<width*width*4;k+=4)data[k+3]=pngAlpha&&RGB(data[k+2],data[k+1],data[k])==color?0:255;
  bool saved=Application::EncodePngBgra(path,width,width,data,width*4);
  SelectObject(dc,prior);SelectObject(dc,oldPen);SelectObject(dc,old);
  DeleteObject(font);DeleteObject(pen);DeleteObject(bitmap);DeleteDC(dc);
  if(!saved)throw std::runtime_error("PNG export failed");label(48,path);
 }
 void rasterVolume(HDC mem,int left,int top,int w,int ht,int i,const Section& section,double k)const{
  const auto& pos=section.plane.origin;
  const bool uv=i==2&&section.plane.normal!=P{0,0,1};
  int a=axes[i][0],b=axes[i][1];
  const auto& grid=*model.image;
  size_t stride[]={1,grid.size[0],grid.size[0]*grid.size[1]};
  double index=std::round((pos[i]-model.low[i])/grid.spacing[i]);
  if(!uv&&!(index>=0&&index<grid.size[i]))return;
  auto diameter=[&](int d){return std::clamp(int(std::round(k*(model.high[d]-model.low[d]))),1,std::max(w,ht));};
  int dx=diameter(a),dy=diameter(b);
  if(uv)dx=dy=std::max(1,int(std::round(k*2*extent)));
  // Resolve only output pixels, always against the full grid. No display data enters SamplePlane.
  std::vector<DWORD> pixels(size_t(dx)*dy);
  for(int y=0;y<dy;y++)for(int x=0;x<dx;x++){
   size_t idx=0;
   if(uv){
    double u=((x+.5)/dx-.5)*2*extent,v=((y+.5)/dy-.5)*2*extent;
    for(int j=0;j<3;j++){
     double q=std::round((pos[j]+u*section.u[j]+v*section.v[j]-model.low[j])/grid.spacing[j]);
     if(!(q>=0&&q<grid.size[j])){idx=grid.count();break;}
     idx+=size_t(q)*stride[j];
    }
    if(idx==grid.count())continue;
   }else{
    auto nearest=[](int p,int width,size_t count){return size_t(std::round((p+.5)*(count-1)/width));};
    idx=size_t(index)*stride[i]+nearest(x,dx,grid.size[a])*stride[a]+nearest(y,dy,grid.size[b])*stride[b];
   }
   float c=grid.packed?float(volumePalette.at(int(grid.scalar(idx))+32768)):mesh.vertices.at(idx).kind;
   pixels[size_t(y)*dx+x]=c<0?DWORD(int(c)+6):DWORD(c);
  }
  BITMAPINFO bitmap{};auto& bi=bitmap.bmiHeader;bi.biSize=sizeof bi;
  bi.biWidth=dx;bi.biHeight=dy;bi.biPlanes=1;bi.biBitCount=32;bi.biCompression=BI_RGB;
  SetDIBitsToDevice(mem,left+(w-dx)/2,top+(ht-dy)/2,dx,dy,0,0,0,dy,pixels.data(),&bitmap,DIB_RGB_COLORS);
 }
 void draw(HWND h,int i,HDC dc){
  RECT r;GetClientRect(h,&r);int w=r.right,ht=r.bottom;
  if(w<1||ht<1)return;
  if(i<0&&!mesh.vertices.empty()){
   if(device.Run([&](bool warp){
    if(!device.active){
     device.active=CreateRenderer(h,warp||forceWarp,measureGpu,true);
     if(metrics.is_open()){
      auto name=device.active->Device();
      std::string adapter;
      for(auto ch:name)adapter+=ch<128?char(ch):'?';
      metrics<<"device_warp,"<<device.active->Software()<<"\nadapter,"<<adapter<<"\n";
     }
    }
    device.active->Draw(mesh,generation,camera,w,ht,UI::Current::theme==UI::ThemeMode::Dark);
   })){
    if(metrics.is_open()){
     if(playing){
      if(lastPresent!=Clock::time_point{})trace("frame_interval_ms",lastPresent);
      lastPresent=Clock::now();
     }else lastPresent={};
     auto p=device.active->Profile();
     metrics<<"buffer_submit_ms,"<<p.buffers<<"\ndraw_submit_ms,"<<p.submit<<"\npresent_ms,"<<p.present<<"\n";
     if(p.gpu>=0)metrics<<"gpu_query_ms,"<<p.gpu<<"\n";
     metrics.flush();
     if(firstFrame){trace("first_present",start);firstFrame=false;}
    }
    return;
   }
   notify(Notice::Error,zh?L"Direct3D 繪圖失敗":L"Direct3D error");
  }
  Pane fallback;
  auto& pane=i<0?fallback:panes[i];
  if(waiting&&pane.frame&&pane.frame==completed){
   StretchBlt(dc,0,0,w,ht,pane.dc,0,0,pane.width,pane.height,SRCCOPY);
   return;
  }
  if(!pane.ensure(dc,w,ht))return;
  auto mem=pane.dc;
  SetDCBrushColor(mem,UI::Current::Background);FillRect(mem,&r,(HBRUSH)GetStockObject(DC_BRUSH));
  if(i<0&&model.points.empty()&&!link.motion){
   SetTextColor(mem,UI::Current::Text);SetBkMode(mem,TRANSPARENT);
   DrawTextW(mem,loading.valid()?(zh?L"正在載入…":L"Loading…"):
    (zh?L"目前沒有場景物件 · 請按「匯入模型」或在場景清單按右鍵":L"Empty scene · Choose Import or right-click the Explorer"),
    -1,&r,DT_CENTER|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
  }
  if(i>=0&&!model.points.empty()){
   auto pen=SelectObject(mem,GetStockObject(DC_PEN));
   int a=axes[i][0],b=axes[i][1];double k=std::min(w,ht)*.39/frameExtent[i];
   auto xx=[&](P p){return int(w*.5+k*(local(i,p)[a]-frameCenter[i][a]));};
   auto yy=[&](P p){return int(ht*.5-k*(local(i,p)[b]-frameCenter[i][b]));};
   if(model.image&&field>=0&&mesh.vertices.size()==model.points.size()&&layers.get().slices){
    rasterVolume(mem,0,0,w,ht,i,sections[i],k);
   }
   SetDCPenColor(mem,ink[a]);MoveToEx(mem,xx(pos),0,nullptr);LineTo(mem,xx(pos),ht);
   SetDCPenColor(mem,ink[b]);MoveToEx(mem,0,yy(pos),nullptr);LineTo(mem,w,yy(pos));
   if(link.motion)for(auto& p:visible){
    auto x=xx(p.xyz),y=yy(p.xyz);RECT dot{x-2,y-2,x+3,y+3};
    SetDCBrushColor(mem,ink[i]);FillRect(mem,&dot,(HBRUSH)GetStockObject(DC_BRUSH));
   }
   auto curve=CreatePen(PS_SOLID,u(2),ink[i]);SelectObject(mem,curve);
   if(!waiting)for(auto& path:sections[i].paths){
    MoveToEx(mem,xx(path[0]),yy(path[0]),nullptr);
    for(auto& p:path)LineTo(mem,xx(p),yy(p));
   }
   if(animateBox&&!tilted()&&layers.get().region&&layers.get().region->visible){
    SelectObject(mem,GetStockObject(DC_PEN));SetDCPenColor(mem,RGB(238,153,56));
    for(auto& path:movingCuts[i].paths)if(!path.empty()){
     MoveToEx(mem,xx(path.front()),yy(path.front()),nullptr);
     for(auto& p:path)LineTo(mem,xx(p),yy(p));
    }
   }
   if(active==i){MoveToEx(mem,1,0,nullptr);LineTo(mem,1,ht);}
   SelectObject(mem,pen);DeleteObject(curve);
   SetTextColor(mem,UI::Current::Text);SetBkMode(mem,TRANSPARENT);
   auto font=SelectObject(mem,GetStockObject(DEFAULT_GUI_FONT));
   std::wstring title=std::wstring(1,L"XYZ"[a])+L"XYZ"[b]+L"   "+L"XYZ"[i]+L" = "+number(pos[i]);
   if(i==2&&tilted())title=L"UV   n = "+number(normal[0])+L", "+number(normal[1])+L", "+number(normal[2]);
   TextOutW(mem,u(9),u(6),title.data(),int(title.size()));SelectObject(mem,font);
  }
  if(BitBlt(dc,0,0,w,ht,mem,0,0,SRCCOPY))pane.frame=waiting?0:completed;
 }
 static LRESULT CALLBACK canvas(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR ptr){
  auto& v=*reinterpret_cast<SliceWindow*>(ptr);int i=GetDlgCtrlID(h)-11;POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};
  if(msg==WM_ERASEBKGND)return 1;
  if(GetDlgCtrlID(h)==71){
   if(msg==WM_PAINT){PAINTSTRUCT ps;BeginPaint(h,&ps);try{v.drawProfile(h,ps.hdc);}catch(...){}EndPaint(h,&ps);return 0;}
   if(msg==WM_GETDLGCODE)return DLGC_WANTARROWS;
   if(v.profileRow&&v.profile&&!v.busy()&&(msg==WM_LBUTTONDOWN||(msg==WM_KEYDOWN&&(w==VK_LEFT||w==VK_RIGHT)))){
    SetFocus(h);RECT r{};GetClientRect(h,&r);int m=v.u(10),end=int(v.profile->dataset.rows.size()-1);
    int j=msg==WM_KEYDOWN?int(v.profileIndex)+(w==VK_LEFT?-1:1):
      int(std::round(double(p.x-m)*end/std::max(1,int(r.right)-2*m)));
    auto old=v.link.row;v.link.row=1+std::clamp(j,0,end);
    try{if(!v.locateProfile(v.profile))throw std::runtime_error("Stale profile");}
    catch(...){v.link.row=old;v.notify(Notice::Error,v.zh?L"剖面無效":L"Invalid profile");}
    return 0;
   }
   return DefSubclassProc(h,msg,w,l);
  }
  if(msg==WM_PAINT){PAINTSTRUCT ps;BeginPaint(h,&ps);try{v.draw(h,i,ps.hdc);}catch(...){}EndPaint(h,&ps);return 0;}
  if(v.model.points.empty()||v.busy())return DefSubclassProc(h,msg,w,l);
  if(msg==WM_RBUTTONDOWN&&i<0){try{v.pick(p,h,(w&MK_CONTROL)!=0);}catch(...){v.pauseFields();v.notify(Notice::Error,v.zh?L"無法選取此位置":L"Pick failed");}return 0;}
  if(v.link.motion&&i>=0)return DefSubclassProc(h,msg,w,l);
  if(msg==WM_KEYDOWN&&i<0&&w==VK_HOME&&!v.link.motion){PostMessageW(v.win,WM_COMMAND,241,0);return 0;}
  if(msg==WM_KEYDOWN&&i<0&&GetKeyState(VK_CONTROL)<0){
   int key=w=='E'?56:w=='F'?57:w=='L'?58:w=='I'?61:0;
   if(key){PostMessageW(v.win,WM_COMMAND,key,0);return 0;}
  }
  if(i<0&&v.axisDrag>=0){
   try{
    if(msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE||(msg==WM_KEYDOWN&&w==VK_ESCAPE)){v.endHandle(h,false);return 0;}
    if(msg==WM_MOUSEMOVE||msg==WM_LBUTTONUP){
     v.dragHandle(p);if(msg==WM_LBUTTONUP)v.endHandle(h,true);return 0;
    }
   }catch(...){v.endHandle(h,false);v.notify(Notice::Error,v.zh?L"變換超出有效範圍":L"Invalid transform");return 0;}
  }
  if(msg==WM_LBUTTONDOWN){SetFocus(h);if(i<0&&!(w&MK_SHIFT)&&v.startHandle(h,p))return 0;v.last=p;v.drag=true;SetCapture(h);}
  if(msg==WM_CAPTURECHANGED)v.drag=false;
  if((msg==WM_MOUSEMOVE||msg==WM_LBUTTONDOWN||msg==WM_LBUTTONUP)&&v.drag&&GetCapture()==h){
   if(i<0){
    if(w&MK_SHIFT){
     RECT r{};GetClientRect(h,&r);
     v.camera.x=std::clamp(v.camera.x+2.f*(p.x-v.last.x)/std::max(1L,r.right),-10000.f,10000.f);
     v.camera.y=std::clamp(v.camera.y-2.f*(p.y-v.last.y)/std::max(1L,r.bottom),-10000.f,10000.f);
    }else{    v.camera.yaw+=.008f*(p.x-v.last.x);v.camera.pitch=std::clamp(v.camera.pitch+.008f*(p.y-v.last.y),-1.56f,1.56f);}
    v.last=p;InvalidateRect(h,nullptr,FALSE);
   }else{
    RECT r;GetClientRect(h,&r);double k=std::min(r.right,r.bottom)*.39/v.frameExtent[i];
    if(k>0){
     v.active=i;
     auto set=[&](int a,double val){v.pos[a]=std::clamp(v.frameCenter[i][a]+val/k,v.model.low[a],v.model.high[a]);};
     if(i==2&&v.tilted()){
      if(v.waiting||msg!=WM_LBUTTONDOWN){ReleaseCapture();return 0;}
      P q=v.pos;
      double x=v.frameCenter[2][0]+(p.x-r.right*.5)/k,y=v.frameCenter[2][1]+(r.bottom*.5-p.y)/k;
      for(int j=0;j<3;j++){
       q[j]+=x*v.sections[2].u[j]+y*v.sections[2].v[j];
       if(q[j]<v.model.low[j]||q[j]>v.model.high[j]){ReleaseCapture();return 0;}
      }
      v.pos=q;ReleaseCapture();
     }else{set(axes[i][0],p.x-r.right*.5);set(axes[i][1],r.bottom*.5-p.y);}
     v.sync();
    }
   }
   if(msg==WM_LBUTTONUP)ReleaseCapture();return 0;
  }
  if(msg==WM_MOUSEWHEEL){
   float delta=GET_WHEEL_DELTA_WPARAM(w)/120.f;
   if(i<0){v.camera.zoom=std::clamp(v.camera.zoom*std::pow(1.12f,delta),.08f,30.f);InvalidateRect(h,nullptr,FALSE);}
   else{v.moveSlice(i,std::clamp(v.pos[i]+delta*(v.model.image?v.model.image->spacing[i]:(v.model.high[i]-v.model.low[i])/100),v.model.low[i],v.model.high[i]));}
   return 0;
  }
  return DefSubclassProc(h,msg,w,l);
 }
 void init(std::filesystem::path file){
  wchar_t traceFile[1024]{};auto length=GetEnvironmentVariableW(L"BASICS_SLICE_TRACE",traceFile,1024);
  if(length&&length<1024)metrics.open(std::filesystem::path(traceFile),std::ios::app);
  wchar_t gpuFlag[2]{};
  forceWarp=metrics.is_open()&&GetEnvironmentVariableW(L"BASICS_SLICE_WARP",gpuFlag,2)==1&&gpuFlag[0]==L'1';
  measureGpu=metrics.is_open()&&GetEnvironmentVariableW(L"BASICS_SLICE_GPU_QUERY",gpuFlag,2)==1&&gpuFlag[0]==L'1';
  SetWindowTextW(win,zh?L"Basic_S · 三維科學工作區":L"Basic_S · Scientific 3D Workspace");
  auto add=[&](int id,LPCWSTR type,LPCWSTR name,DWORD style=0){
   HWND c=CreateWindowExW(0,type,name,WS_CHILD|WS_VISIBLE|style,0,0,1,1,win,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
   if(!c)throw std::runtime_error("control");
   SendMessageW(c,WM_SETFONT,WPARAM(GetStockObject(DEFAULT_GUI_FONT)),0);
   if(id<14)SetWindowSubclass(c,canvas,1,DWORD_PTR(this));else UI::Native::ApplyControl(c);
   return c;
  };
  for(int i=10;i<14;i++)add(i,L"STATIC",L"",SS_NOTIFY|WS_TABSTOP);
  auto button=[&](int id,LPCWSTR cn,LPCWSTR en){add(id,L"BUTTON",zh?cn:en,WS_TABSTOP);};
  if(link.motion)SetWindowTextW(win,zh?L"Basic_S · 三維資料動畫":L"Basic_S · 3D data animation");
  for(int j=0;j<3;j++)add(20+j,L"BUTTON",std::wstring(1,L"XYZ"[j]).c_str(),WS_TABSTOP|(link.motion?0:BS_RADIOBUTTON));
  auto bar=add(23,TRACKBAR_CLASSW,L"",TBS_NOTICKS|WS_TABSTOP);SendMessageW(bar,TBM_SETRANGE,FALSE,MAKELPARAM(0,10000));
  auto edit=[&](int id,LPCWSTR text){add(id,L"EDIT",text,WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP);};
  edit(24,L"");button(25,L"定位",L"Go");button(26,L"放大切片",L"Enlarge");button(27,L"切片歸中",L"Recenter");
  button(30,L"只看作用面",L"Active only");button(31,L"模型資訊",L"Details");
  auto combo=[&](int id,std::initializer_list<LPCWSTR> items){
   auto c=add(id,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL);
   for(auto name:items)SendMessageW(c,CB_ADDSTRING,0,LPARAM(name));
   SendMessageW(c,CB_SETCURSEL,0,0);
  };
  combo(32,{zh?L"無打光":L"Unlit",zh?L"鏡頭光":L"Headlight",zh?L"左上光":L"Upper left",zh?L"右上光":L"Upper right"});
  SendMessageW(ctrl(32),CB_SETCURSEL,1,0);combo(33,{});button(34,L"改色",L"Color");edit(35,L"");button(36,L"值上色",L"Map");
  SendMessageW(ctrl(35),EM_SETCUEBANNER,TRUE,LPARAM(L"0 – 1"));
  add(40,L"STATIC",L"",SS_CENTERIMAGE|SS_ENDELLIPSIS);
  edit(49,L"0 0 1");button(50,L"第三面法向",L"Normal 3");button(55,L"掃描／匯出 ▾",L"Scan / export ▾");
  button(41,L"截面到資料",L"Save section");EnableWindow(ctrl(41),FALSE);
  combo(42,{zh?L"表面採樣":L"Surface",zh?L"全部頂點":L"Vertices",zh?L"唯一頂點":L"Unique",zh?L"頂點間隔":L"Stride"});
  edit(43,L"10000");add(44,L"STATIC",zh?L"種子":L"Seed",SS_CENTERIMAGE);edit(45,L"42");
  button(46,L"採樣到資料",L"Save sample");button(47,L"取消工作",L"Cancel job");
  add(48,L"STATIC",zh?L"載入模型…":L"Loading model…",SS_CENTERIMAGE|SS_ENDELLIPSIS);
  button(51,L"場景 ▾",L"Scene ▾");button(52,L"前往列",L"Go to row");button(53,L"屬性 ▾",L"Fields ▾");
  edit(54,L"");SendMessageW(ctrl(54),EM_SETCUEBANNER,TRUE,LPARAM(zh?L"色階下限 上限":L"Min Max"));
  button(61,L"量測資訊",L"Inspect");
  add(200,L"STATIC",zh?L"場景物件":L"Scene Explorer",SS_CENTERIMAGE);
  add(201,L"LISTBOX",L"",WS_TABSTOP|LBS_NOTIFY|LBS_EXTENDEDSEL|LBS_NOINTEGRALHEIGHT|WS_VSCROLL|WS_BORDER);
  SetWindowSubclass(ctrl(201),listProc,2,0);
  button(202,L"顯隱",L"Show/hide");button(203,L"更名",L"Rename");button(204,L"移除",L"Remove");
  edit(205,L"");SendMessageW(ctrl(205),EM_SETCUEBANNER,TRUE,LPARAM(zh?L"名稱或區域 XYZ 值":L"Name or region XYZ values"));
  button(212,L"播放/暫停",L"Play/pause");button(213,L"−",L"−");button(214,L"+",L"+");
  auto track=add(215,TRACKBAR_CLASSW,L"",TBS_NOTICKS|WS_TABSTOP);SendMessageW(track,TBM_SETRANGE,FALSE,MAKELPARAM(0,1000));
  add(216,L"STATIC",L"",SS_CENTERIMAGE|SS_ENDELLIPSIS);
  button(217,L"1×",L"1×");add(218,L"BUTTON",zh?L"循環":L"Loop",BS_CHECKBOX|WS_TABSTOP);button(219,L"停止",L"Stop");
  button(210,L"場景",L"Explorer");button(211,L"切片",L"Slices");
  button(80,L"採樣並疊加",L"Sample + layer");button(90,L"方盒",L"Box");
  button(83,L"擬合平面",L"Fit plane");button(84,L"套用區域",L"Apply region");
  button(81,L"復原",L"Undo");button(82,L"重做",L"Redo");
  combo(220,{zh?L"資料":L"Data",zh?L"建構":L"Construct",zh?L"操作":L"Manipulate",zh?L"分析":L"Analyze",zh?L"動畫":L"Animate",zh?L"呈現":L"Present"});
  SendMessageW(ctrl(220),CB_SETCURSEL,0,0);
  for(int id=221;id<=223;id++)button(id,L"",L"");
  add(224,L"BUTTON",zh?L"來源":L"Source",WS_TABSTOP|BS_LEFT);
  button(225,L"預覽",L"Preview");add(226,L"STATIC",L"",SS_CENTERIMAGE|SS_ENDELLIPSIS);
  for(int id:{80,90,83,84,226})ShowWindow(ctrl(id),SW_HIDE);
  if(!link.motion)context();
  if(link.motion)for(int id:{210,211,220,221,222,223,224,225,81,82})ShowWindow(ctrl(id),SW_HIDE);
  auto plot=add(71,L"STATIC",L"",SS_NOTIFY|WS_TABSTOP);
  SetWindowSubclass(plot,canvas,1,DWORD_PTR(this));ShowWindow(plot,SW_HIDE);
  ShowWindow(add(60,L"EDIT",L"",ES_MULTILINE|ES_READONLY|WS_VSCROLL|WS_TABSTOP|WS_BORDER),SW_HIDE);
  RECT area;SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
  int w=std::min(u(1300),int(area.right-area.left)),h=std::min(u(830),int(area.bottom-area.top));
  MoveWindow(win,area.left+(area.right-area.left-w)/2,area.top+(area.bottom-area.top-h)/2,w,h,TRUE);
  showObjects=!link.motion&&!study;layout();
  if(link.emptyScene){
   notify(Notice::Ready,zh?L"就緒 · 請新增場景物件":L"Ready · Add a scene object");
   return;
  }
  beginLoad(file);
 }
 void beginLoad(std::filesystem::path file){
  stop=std::stop_source();auto token=stop.get_token();
  notify(Notice::Progress,zh?L"載入模型…":L"Loading model…");
  if(link.motion){camera.zoom=1.48f;loadMotion(token);}
  else if(link.nextTool==StackMenu){
   auto selected=registry.Resolve({link.source});
   if(!selected||selected->revision!=link.revision||!GridSlice(*selected))throw std::invalid_argument("Select a current scalar grid slice");
   std::vector<Application::DatasetReadSnapshot> slices;
   for(const auto& key:registry.OrderedIds()){
    auto r=registry.Resolve(key);
    if(r&&r->dataset.sourceId==selected->dataset.sourceId&&GridSlice(*r)){
     if(slices.size()>=4096)throw std::length_error("4096 slices maximum");
     slices.push_back(*registry.Capture(key));
    }
   }
   loading=std::async(std::launch::async,[stack=std::move(slices),token,mask=link.mask]{
    auto volume=AssembleSlices(stack,{token});
    if(mask)return MaskSurface(volume,{token});
    return volume;
   });
  }
  else if(link.reuse){
   std::promise<Model> ready;loading=ready.get_future();
   ready.set_value(std::move(regionSource.value()));regionSource.reset();
  }
  else if(!study)loading=std::async(std::launch::async,[file,token]{return Load(file,{token});});
  else if(study->type>=3)loading=std::async(std::launch::async,[s=*study,token]{return Generated(s,{token});});
  else{
   auto snapshot=registry.Capture({study->source});auto result=registry.Resolve({study->result});
   if(!snapshot||snapshot->Revision()!=study->revision||(study->type==2&&(!result||result->revision!=study->resultRevision))){
    MessageBoxW(win,zh?L"來源版本已變更，請重新套用三維研究。":L"Stale source. Apply the 3D study again.",L"Basic_S",MB_OK);
    finish();return;
   }
   std::optional<Application::DatasetRecord> pca;if(study->type==2)pca=*result;
   loading=std::async(std::launch::async,[s=*study,token,input=*snapshot,pca=std::move(pca),sim=simulation,tls=orthogonal]{
    if(tls)return OrthogonalStudy(s,input.Dataset(),{token});
    if(s.type==1&&!s.model.kind&&s.second.empty()&&sim.oscillator&&s.source==sim.id&&s.columns==std::array<std::string,3>{"t","x","v"})
     return Trajectory(ScientificData::RestoreRun(sim,input,token),{token});
    if(!pca)return StudyModel(s,input.Dataset(),{token});
    auto scores=Scores(Statistics::Restore(*pca),input,Settings{},token);
    Model m;m.file=s.result;m.version=s.resultRevision;m.format="PCA scores";m.coordinates="PC1/PC2/PC3";
    m.points=std::move(scores.values);m.sourceRows=std::move(scores.rowIds);
    size_t j=0;
    for(auto& r:input.Dataset().rows)if(j<m.sourceRows.size()&&m.sourceRows[j]==r.stableId)++j;else m.excludedRows.push_back(r.stableId);
    Identify(m,"pca/v1 "+s.source+"@"+std::to_string(s.revision)+" "+s.result+"@"+std::to_string(s.resultRevision)+" excluded="+std::to_string(m.excludedRows.size()),{token});return m;
   });
  }
  if(!link.motion){context();layout();invalidate();}
  SetTimer(win,1,16,nullptr);
 }
 double read(int id){
  wchar_t buf[80]{};if(GetWindowTextLengthW(ctrl(id))>=79)throw std::invalid_argument("length");
  GetWindowTextW(ctrl(id),buf,80);wchar_t* end=nullptr;
  double v=std::wcstod(buf,&end);if(end==buf||*end||!std::isfinite(v))throw std::invalid_argument("number");return v;
 }
 void layerCommand(int id){
  if(live.Revision()!=revision)throw std::runtime_error("Stale scene");
  auto a=layers.get();
  if(id==81||id==82){
   if(!layers.step(id==82))return;
   const auto& restored=layers.get().sliceEdit;
   if(restored&&a.sliceEdit!=restored){
    pauseFields();scan=restored->scan;active=restored->axis;pos=restored->pos;normal=restored->normal;
    speed=restored->speed;loop=restored->loop;solo=restored->solo;hideCuts=restored->hidden;
    label(30,solo?(zh?L"顯示三面":L"All planes"):(zh?L"單面":L"Solo"));
    label(217,number(speed)+L"×");SendMessageW(ctrl(218),BM_SETCHECK,loop,0);
    layout();if(scan)scanFrame(restored->phase);else sync();context();return;
   }
  }else if(id==83){fitSamples();return;}
  else if(id==84){saveRegion();return;}
  else{
   if(id==85)a.slices=!a.slices;
   else if(id==86&&a.fit)a.plane=!a.plane;
   else if(id==87)a.fit.reset();
   else if(id==88)a.region.reset();
   else if(id>=90&&id<=92&&traced){
    a.region=std::make_shared<ScientificRegion>(EncloseSamples(mesh,SampleStudy(*traced),chosen,ScientificRegion::Shape(id-90),extent));
   }else if(a.region){
    auto r=*a.region;
    if(id==89)r.visible=!r.visible;
    else{
     wchar_t text[128]{};
     if(GetWindowTextLengthW(ctrl(205))>=128)throw std::invalid_argument("Input too long");
     GetWindowTextW(ctrl(205),text,128);
     if(id==97)r.name=text;
     else{
      std::wistringstream in(text);in.imbue(std::locale::classic());
      P values{};
      if(!(in>>values[0]>>values[1]>>values[2])||!(in>>std::ws).eof())
       throw std::invalid_argument("Enter three XYZ values in Explorer field");
      if(id==93)r.center=values;
      if(id==94)r.angles=values;
      if(id==95)r.scale=values;
      if(id==96)r.size=values;
     }
    }
    r.check();
    for(int k=0;k<3;k++)if(std::abs(r.center[k]-center[k])/extent>1e5||r.size[k]*r.scale[k]/extent>1e5)
     throw std::invalid_argument("Region outside display budget");
    a.region=std::make_shared<ScientificRegion>(std::move(r));
   }else return;
   layers.change(std::move(a));
  }
  applyLayers();
  if(!inspecting)command(61,0);
  label(48,layers.get().region?layers.get().region->name:L"Scene");
 }
 void addLayerTools(HMENU m){
  auto option=[&](int id,LPCWSTR title,bool enabled=true,bool checked=false){
   AppendMenuW(m,MF_STRING|(enabled?0:MF_GRAYED)|(checked?MF_CHECKED:0),id,title);
  };
  auto& a=layers.get();
  option(80,zh?L"採樣至資料並疊加至場景":L"Save sample and overlay in scene",!cutting.valid()&&!traced&&!a.region&&!a.fit);
  option(185,zh?L"等比例 · 自動範圍":L"Equal scale · Auto bounds");
  option(186,zh?L"各軸獨立適配":L"Independent axis fit");
  option(187,zh?L"顯示跨度 · 輸入 X Y Z":L"Display spans · Enter X Y Z");
  option(188,zh?L"顯示範圍 · X低 高 Y低 高 Z低 高":L"Limits · Xmin max Ymin max Zmin max");
  option(189,zh?L"只重設相機":L"Reset camera only");
  option(85,zh?L"切面輔助線":L"Slice guides",true,a.slices);
  if(traced){
   option(83,zh?L"完整樣本 · 擬合 OLS 平面":L"All samples · Fit OLS plane",!cutting.valid());
   if(a.fit){
    option(86,zh?L"OLS 平面":L"OLS plane",true,a.plane);
    option(87,zh?L"移除平面":L"Remove plane");
   }
   AppendMenuW(m,MF_SEPARATOR,0,nullptr);
   option(90,zh?L"方盒 · Ctrl + 右鍵多選":L"Box · Ctrl + right-click samples",!chosen.empty());
   option(91,zh?L"球體":L"Sphere",!chosen.empty());
   option(92,zh?L"橢球":L"Ellipsoid",!chosen.empty());
   if(a.region){
    option(89,a.region->name.c_str(),true,a.region->visible);
    option(180,zh?L"軸向移動":L"Move",true,tool==RegionTool::Move);
    option(181,zh?L"旋轉 XYZ 歐拉角":L"Rotate XYZ Euler",true,tool==RegionTool::Rotate);
    option(182,zh?L"等比縮放":L"Scale",true,tool==RegionTool::Scale);
    option(183,zh?L"沿局部軸伸縮":L"Stretch local axis",a.region->shape!=ScientificRegion::Sphere,tool==RegionTool::Stretch);
    option(88,zh?L"僅從場景移除區域":L"Remove region from scene");
    option(0,zh?L"讀取場景清單下的 XYZ 輸入框":L"Use Explorer XYZ input",false);
    option(184,zh?L"預覽位移 ΔX ΔY ΔZ · 1 秒（僅顯示）":L"Preview ΔX ΔY ΔZ · 1 s (display only)");
    option(93,zh?L"中心 X Y Z":L"Center X Y Z");
    option(94,zh?L"旋轉 X Y Z (°)":L"Rotation X Y Z (°)");
    option(95,zh?L"比例 X Y Z":L"Scale X Y Z");
    option(96,zh?L"尺寸 X Y Z":L"Size X Y Z");
    option(97,zh?L"區域名稱":L"Region name");
    option(84,zh?L"套用區域至資料":L"Apply region to Data");
   }
   option(81,zh?L"復原場景草稿":L"Undo scene draft");
   option(82,zh?L"重做場景草稿":L"Redo scene draft");
  }
  AppendMenuW(m,MF_SEPARATOR,0,nullptr);
 }
 #include "ScanMovie.inl"
 void command(int id,int event){
  if(movie.valid()&&id!=IDCANCEL){if(id==47){stop.request_stop();notify(Notice::Warning,zh?L"正在取消匯出…":L"Cancelling export…");}return;}
  if(id>=270&&id<=279){exportScan(id);return;}
  if(axisDrag>=0){if(id==IDCANCEL)endHandle(ctrl(10),false);return;}
  if(id==IDCANCEL){finish();return;}
  if(link.motion&&!model.points.empty()&&id!=61){motionCommand(id);return;}
  if(!link.motion&&id>=220&&id<=225){
   if(id==220){
    if(event!=CBN_SELCHANGE)return;
    auto index=SendMessageW(ctrl(220),CB_GETCURSEL,0,0);
    if(index<0||index>5)return;
    task=unsigned(index);
    if((task==2||task==4||task==5)&&!showObjects&&!model.points.empty()){showObjects=true;layout();explorer();}
    if(!model.points.empty()&&(task==2||task==4)&&!layers.get().region)
     notify(Notice::Info,zh?L"變換僅適用研究區域。請先採樣並疊加、選取樣本，再建立區域。":L"Region tools: sample + layer, select sample points, then create a region.");
    if(!model.points.empty()&&previewOpen!=(task==2||task==4)){
     command(225,0);
    }
    context();
    SendMessageW(ctrl(205),EM_SETCUEBANNER,TRUE,LPARAM(task==5?L"Xmin Xmax Ymin Ymax Zmin Zmax":task==4?L"ΔX ΔY ΔZ":L"X Y Z"));
   }else if(id==224){
    if(live.Revision()!=revision){context();return;}
    if(!inspecting)command(61,0);
    if(inspecting){inspect();SendMessageW(ctrl(60),EM_SETSEL,0,0);SendMessageW(ctrl(60),EM_SCROLLCARET,0,0);SetFocus(ctrl(60));}
   }else if(id==225){
    previewOpen=!previewOpen;label(225,previewOpen?(zh?L"採樣":L"Sample"):(zh?L"預覽":L"Preview"));
    if(previewOpen)context();
    for(int i=41;i<=46;i++)ShowWindow(ctrl(i),previewOpen?SW_HIDE:SW_SHOWNA);
    ShowWindow(ctrl(226),previewOpen?SW_SHOWNA:SW_HIDE);
   }else{
    if(IsWindowEnabled(ctrl(id))){
     int action=int(GetWindowLongPtrW(ctrl(id),GWLP_USERDATA));
     if(allowed(action)){command(action,0);context();}
    }
   }
   return;
  }
  if(id>=240&&id<=249){
   if(!allowed(id))return;
   if(id==244){PostMessageW(GetWindow(win,GW_OWNER),WM_COMMAND,MenuId,0);finish();return;}
   if(id==240){
    wchar_t file[32768]{};OPENFILENAMEW f{sizeof f};f.hwndOwner=win;f.lpstrFile=file;f.nMaxFile=32768;
    f.lpstrFilter=L"Geometry\0*.vti;*.vtp;*.obj;*.stl;*.ply\0\0";f.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    if(GetOpenFileNameW(&f)){link={};path=file;beginLoad(path);}return;
   }
   if(id==243){study=appliedStudy;link={};beginLoad({});return;}
   if(id==241||id==242){frame(id==242);notify(Notice::Ready,zh?L"取景完成":L"Camera framed");return;}
   if(id==245){hideCuts=false;layout();invalidate();if(!inspecting)command(61,0);return;}
   if(id==248){renaming=true;renameMask=layerMask;SetFocus(ctrl(205));SendMessageW(ctrl(205),EM_SETSEL,0,-1);
    notify(Notice::Info,zh?L"請輸入名稱，Enter 套用，Esc 取消":L"Enter a name · Enter to apply · Esc to cancel");return;}
   if(id==249){
    std::set<size_t> all;for(size_t i=0;i<mesh.values.size();i++)all.insert(i);
    chosen.swap(all);overlay();inspect();
    label(48,(zh?L"選取 ":L"Selected ")+std::to_wstring(chosen.size()));return;
   }
   manage(id);return;
  }
  if(id==259||id==260){
   if(!allowed(id)||!movingBoundary)return;
   pauseFields();stop=std::stop_source();stay=false;
   sampling=std::async(std::launch::async,[shape=movingBoundary,p=pos,move=Translation{delta,id==260},t=stop.get_token()]{
    return ScanSeries(*shape,{p,p,1},21,{t},move);
   });
   notify(Notice::Progress,zh?L"計算合成位移截面…":L"Measuring synthetic translation…");SetTimer(win,1,16,nullptr);
   return;
  }
  if(id==257||id==258){
   if(!allowed(id))return;
   pauseFields();
   double inner=id==258?read(205):0;
   if(id==258&&!(inner>0))throw std::invalid_argument("Enter positive inner radius");
   std::ostringstream payload;
   if(id==257&&layerMask==1&&model.format=="MaskSurface")WriteBoundary(payload,model);
   else WriteBoundary(payload,RegionBoundary(*layers.get().region,model,48,inner));

   wchar_t file[32768]{};OPENFILENAMEW f{sizeof f};f.hwndOwner=win;f.lpstrFile=file;f.nMaxFile=32768;
   f.lpstrFilter=L"Wavefront OBJ\0*.obj\0\0";f.lpstrDefExt=L"obj";f.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
   if(GetSaveFileNameW(&f)){
    auto bytes=payload.str();
    HANDLE out=CreateFileW(file,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(out==INVALID_HANDLE_VALUE)throw std::runtime_error("Cannot create OBJ; choose a new name");
    DWORD written{};
    bool ok=WriteFile(out,bytes.data(),DWORD(bytes.size()),&written,nullptr)&&written==bytes.size();
    if(!CloseHandle(out)||!ok)throw std::runtime_error("Incomplete boundary export");
    label(48,file);
   }
   return;
  }
  if(id==261){if(allowed(id))configureOblique();return;}
  if((id>=250&&id<=256)||(id>=280&&id<=288)){if(allowed(id))scanCommand(id);return;}
  if(scan&&(id==70||(id>=212&&id<=219))){if(!busy())scanCommand(id);return;}
  if(scan&&(id==184||id==62||id==59||id==73||id==74||id==75||id==84||id==57)){
   notify(Notice::Info,zh?L"請先停止掃描":L"Stop scan first");return;
  }
  if(animateBox&&(id==70||(id>=212&&id<=219))){regionPlayback(id);return;}
  if(id==184&&layers.get().region&&!busy()){
   if(GetWindowTextLengthW(ctrl(205))>=128)throw std::invalid_argument("Translation too long");
   wchar_t text[128]{};GetWindowTextW(ctrl(205),text,128);
   std::wistringstream in(text);in.imbue(std::locale::classic());P xyz{};
   if(!(in>>xyz[0]>>xyz[1]>>xyz[2])||!(in>>std::ws).eof())throw std::invalid_argument("Enter translation XYZ");
   for(double x:xyz)if(!std::isfinite(x)||std::abs(x)/extent>1e4)throw std::invalid_argument("Translation range");
   pauseFields();delta=xyz;animateBox=true;layout();explorer();regionFrame(0);return;
  }
  if(animateBox&&((id>=81&&id<=97&&id!=84)||id==62||id==57||id==53||id==59||id==73||id==74||id==75)){
   label(48,zh?L"請先停止區域預覽":L"Stop the region preview first");return;
  }
  if(id==84)pauseFields();
  if(id==210){showObjects=!showObjects;layout();if(showObjects)explorer();else SetFocus(ctrl(10));return;}
  if(id==211){hideCuts=!hideCuts;layout();invalidate();return;}
  if(id==63){pauseFields();return;}
  if(id==80||id==51||id==57||id==58||id==46||id==41||id==36||id==34||id==47||id==55||id==56||id==66||id==67)pauseFields();
  if(id==47){
   if(sampling.valid()||fitting.valid()){stop.request_stop();notify(Notice::Warning,zh?L"取消背景作業，保留切面":L"Cancelling job, keeping slices");return;}
   if(!busy()&&!waiting)return;
   stop.request_stop();waiting=false;completed=0;sections={};
   if(model.points.empty()){notify(Notice::Warning,zh?L"正在取消載入…":L"Cancelling import…");return;}
   fitSlices();status();overlay();
   label(48,zh?L"工作已取消，重設可重新切片":L"Cancelled. Reset to recalculate.");return;
  }
  if(busy()||model.points.empty())return;
  if(id>=185&&id<=189){
   if(id==189){notify(Notice::Ready,zh?L"相機已重設":L"Camera reset");camera={};camera.zoom=1.48f;camera.ortho=true;camera.grid=false;camera.axes=false;invalidate();return;}
   DisplayBounds b;b.custom=id!=185;b.mid=center;
   wchar_t input[256]{};
   if(GetWindowTextLengthW(ctrl(205))>=256)throw std::invalid_argument("Input too long");
   GetWindowTextW(ctrl(205),input,256);std::wistringstream in(input);in.imbue(std::locale::classic());
   for(int k=0;k<3;k++){
    if(id==186){
     b.half[k]=(model.high[k]-model.low[k])*.5;
     if(!b.half[k])b.half[k]=extent;
    }else if(id==187){
     double size;if(!(in>>size))throw std::invalid_argument("Enter X Y Z spans in Explorer");
     b.half[k]=size*.5;
    }else if(id==188){
     double low,high;
     if(!(in>>low>>high)||!(high>low))throw std::invalid_argument("Enter three min max pairs in Explorer");
     b.mid[k]=std::midpoint(low,high);b.half[k]=(high-low)*.5;
    }
   }
   if(id>=187&&!(in>>std::ws).eof())throw std::invalid_argument("Extra values");
   display(b);return;
  }
  if((id==204||id==203||id==202||id==80||id==83||id==183||id==81||id==82)&&!allowed(id)){
   notify(Notice::Warning,zh?L"操作不適用，請檢查選取、來源可見性或等待工作完成。":L"Check selection, source visibility or pending jobs.");return;
  }
  if(id==201&&event==LBN_DBLCLK&&!allowed(202))return;
  if(id==201&&event!=LBN_SELCHANGE&&event!=LBN_DBLCLK)return;
  if(id>=201&&id<=204){manage(id==201&&event==LBN_DBLCLK?202:id);return;}
  if(id==80&&(layers.get().region||layers.get().fit||traced))throw std::invalid_argument("A sample layer already exists. Use Scene to select a saved layer");
  if(id>=180&&id<=183&&layers.get().region){tool=RegionTool(id-180);overlay();return;}
  if(id>=81&&id<=97){layerCommand(id);return;}
  if(id==61){
   inspecting=!inspecting;layout();ShowWindow(ctrl(60),inspecting?SW_SHOWNA:SW_HIDE);
   if(!inspecting)SetFocus(ctrl(10));else inspect();
   return;
  }
  if(id==56||id==66||id==67){exportSlice(id==56?1024:id==66?2048:4096);return;}
  if(id==68){pngAlpha=!pngAlpha;return;}
  if(id==64){loop=!loop;return;}
  if(id==65){pauseFields();speed=speed==1?2:speed==2?.5:1;return;}
  if(id==69){diverging=!diverging;if(field>=0&&!categories)build(true);return;}
  if(id==59||id==62||id==70||id==73||id==74||id==75){
   if(field<0)throw std::invalid_argument("Select a time field first");
   if(id==70&&!playing)return;
   if(live.Revision()!=revision){pauseFields();throw std::runtime_error("Stale field source");}
   if(id==62&&playing){pauseFields();return;}
   bool interpolate=id==73?!fieldLinear:fieldLinear;
   if(interpolate&&categories)throw std::invalid_argument("Category playback is discrete");
   if(id!=70)pauseFields();
   if(!playback)playback.emplace(model,field,interpolate);
   auto& timeline=*playback;
   auto& frames=timeline.frames;
   double first=frames.begin()->first,last=frames.rbegin()->first;
   double t=blend.a==field?blend.time:timeline.selected;
   if(id==74)t=read(54);
   if(id==59){auto next=frames.upper_bound(t);t=next==frames.end()?first:next->first;}
   if(id==75){auto prev=frames.lower_bound(t);t=prev==frames.begin()?first:std::prev(prev)->first;}
   if(id==62){
    if(t>=last)t=first;
    anchor=Clock::now();anchorTime=t;
    if(!SetTimer(win,2,16,nullptr))throw std::runtime_error("Timer unavailable");
    playing=true;
   }
   bool ended=false;
   if(id==70){
    t=anchorTime+std::chrono::duration<double>(Clock::now()-anchor).count()*speed;
    if(t>=last){
     if(loop){anchor=Clock::now();anchorTime=t=first;}
     else{t=last;ended=true;}
    }
   }
   auto next=timeline.sample(t,interpolate);
   if(ended)pauseFields();
   if(playing&&!interpolate){
    auto after=frames.upper_bound(t);
    if(after!=frames.end()){
     double wait=std::ceil((after->first-t)*1000/speed);
     if(!SetTimer(win,2,UINT(std::clamp(wait,16.,double(USER_TIMER_MAXIMUM))),nullptr)){
      pauseFields();throw std::runtime_error("Field timer unavailable");
     }
    }
   }
   if(id==70&&next.a==field&&!next.alpha&&!blend.alpha)return;
   auto old=std::tuple(field,blend,fieldLinear,lower,upper);
   field=next.a;blend=next;fieldLinear=interpolate;
   try{build(true);}catch(...){std::tie(field,blend,fieldLinear,lower,upper)=old;pauseFields();throw;}
   return;
  }
  if(id==55){
   pauseFields();
   auto menu=CreatePopupMenu();
   scanOptions(menu);
   if(sections[active].paths.empty())AppendMenuW(menu,MF_GRAYED,0,zh?L"PNG 需要網格交線":L"PNG requires mesh contours");
   else{
   auto option=[&](int key,bool yes,LPCWSTR text){AppendMenuW(menu,MF_STRING|(yes?MF_CHECKED:0),key,text);};
   option(1,pngContour,zh?L"輪廓":L"Contours");option(2,pngText,zh?L"量測":L"Measurements");
   option(3,pngAxes,zh?L"座標方向":L"Axes");option(4,pngAlpha,zh?L"透明背景":L"Transparent");
   if(model.unit!="unknown"&&model.coordinates=="Physical")option(5,pngScale,zh?L"比例尺":L"Scale bar");
   AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
   for(int w:{1024,2048,4096})AppendMenuW(menu,MF_STRING,w,(std::to_wstring(w)+L" × "+std::to_wstring(w)+L" PNG").c_str());
   }
   RECT box{};GetWindowRect(ctrl(55),&box);int key=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_RIGHTALIGN|TPM_BOTTOMALIGN,box.right,box.top,0,win,nullptr);
   DestroyMenu(menu);
   if(key>=250&&key<=288){command(key,0);return;}
   if(key==1024||key==2048||key==4096)command(key==1024?56:key==2048?66:67,0);
   else if(key==4)command(68,0);
   else if(key){bool* flags[]={&pngContour,&pngText,&pngAxes,&pngAlpha,&pngScale};*flags[key-1]=!*flags[key-1];}
   return;
  }
  if((id==76||id==77)&&traced){
   if(id==76){mesh.showModel=!mesh.showModel;if(!mesh.showModel)mesh.showSamples=true;}
   else{mesh.showSamples=!mesh.showSamples;if(!mesh.showSamples)mesh.showModel=true;}
   auto a=layers.get();a.surface=mesh.showModel;a.samples=mesh.showSamples;layers.change(a);
   label(48,mesh.showSamples?(zh?L"樣本穿透顯示 · 右鍵選點":L"X-ray sample layer · Right-click to pick"):wide(model.id));
   overlay();inspect();return;
  }
  if(id==230){
   if(!traced||!traceable(traced)||revision!=live.Revision())throw std::invalid_argument("Source changed");
   link.source=traced->id.value;link.revision=traced->revision;link.statistics=true;
   output.clear();finish(true);return;
  }
  if(id==52){
   if((!profileRow&&(!traced||mesh.pickedSample>=traced->dataset.rows.size()))||live.Revision()!=revision){
    label(48,zh?L"請先從樣本選單載入並右鍵選點":L"Choose Samples and right-click a point first");return;
   }
   output.clear();finish(true);return;
  }
  if(id==51||id==53||id==57||id==58){
   auto menu=CreatePopupMenu();std::vector<const Application::DatasetRecord*> records;
   AppendMenuW(menu,MF_STRING,1,zh?L"顯示原始模型與材質":L"Show model and materials");
   if(id==51){
    addLayerTools(menu);
    if(traced){
     AppendMenuW(menu,MF_STRING|(mesh.showModel?MF_CHECKED:0),76,zh?L"模型圖層":L"Model layer");
     AppendMenuW(menu,MF_STRING|(mesh.showSamples?MF_CHECKED:0),77,zh?L"樣本圖層（穿透）":L"Sample layer (X-ray)");
    }
    for(auto& key:registry.OrderedIds()){
     auto r=registry.Resolve(key);if(!traceable(r)||records.size()>=8999)continue;
     records.push_back(r);AppendMenuW(menu,MF_STRING,1000+records.size(),r->displayName.c_str());
    }
    if(records.empty())AppendMenuW(menu,MF_GRAYED,0,zh?L"尚無可追溯樣本":L"No matching samples");
    if(!cutting.valid()&&!model.trajectory&&!model.triangles.empty())
     for(size_t i=0;i<std::min<size_t>(model.lines.size(),128);i++)
      AppendMenuW(menu,MF_STRING,10000+i,((zh?L"沿線量測（非自動中心線） #":L"Profile imported path #")+std::to_wstring(i)).c_str());
   }else{
    if(field>=0&&model.fields.at(field).name.find('@')!=std::string::npos){
     AppendMenuW(menu,MF_STRING,72,globalRange?L"Use current frame / 目前幀":L"Use global range / 全時間範圍");
     AppendMenuW(menu,MF_STRING,playing?63:62,playing?(zh?L"暫停":L"Pause"):(zh?L"播放時間場":L"Play time series"));
     AppendMenuW(menu,MF_STRING|(fieldLinear?MF_CHECKED:0)|(categories?MF_GRAYED:0),73,zh?L"線性插值（需欄位單位）":L"Linear interpolation (requires units)");
     AppendMenuW(menu,MF_STRING,74,zh?L"跳至色階框輸入的時間（秒）":L"Seek seconds entered in range box");
     AppendMenuW(menu,MF_STRING,75,zh?L"上一時間欄位":L"Previous field time");
     AppendMenuW(menu,MF_STRING,2,zh?L"下一時間欄位（依秒，循環）":L"Next field time (seconds, wrap)");
     AppendMenuW(menu,MF_STRING|(loop?MF_CHECKED:0),64,zh?L"循環":L"Loop");
     AppendMenuW(menu,MF_STRING,65,((zh?L"速度 ":L"Speed ")+number(speed)+L"×").c_str());
    }
    AppendMenuW(menu,MF_STRING|(diverging?MF_CHECKED:0),69,zh?L"零中心藍白紅":L"Diverging around zero");
    for(size_t j=0;j<model.fields.size();++j){
     auto& f=model.fields[j];auto title=wide(f.name)+(f.cell?L" [cell]":L" [point]")+(f.components==3?L" |v|":L"");
     AppendMenuW(menu,MF_STRING,100+3*j,(title+L" · Auto").c_str());
     AppendMenuW(menu,MF_STRING,101+3*j,(title+L" · Min Max").c_str());
     if(f.cell&&f.components==1)AppendMenuW(menu,MF_STRING,102+3*j,(title+L" · Category").c_str());
    }
    if(model.fields.empty())AppendMenuW(menu,MF_GRAYED,0,zh?L"無數值欄位":L"No fields");
   }
   RECT r;GetWindowRect(ctrl(id),&r);
   int choice=id==57?100:id==58?10000:Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_BOTTOMALIGN,r.left,r.top,0,win,nullptr);DestroyMenu(menu);
   if(!choice)return;
   if(id==53&&((choice>=62&&choice<=69)||(choice>=73&&choice<=75))){command(choice,0);return;}
   pauseFields();
   if(id==51&&choice>=180&&choice<=189){command(choice,0);return;}
   if(id==51&&(choice==76||choice==77||(choice>=80&&choice<=97))){command(choice,0);return;}
   if(id==53&&choice==72){
    auto old=std::tuple(globalRange,manual,lower,upper);globalRange=!globalRange;manual=false;
    try{build(true);}catch(...){std::tie(globalRange,manual,lower,upper)=old;throw;}return;
   }
   if(id==53&&choice==2){command(59,0);return;}
   if(id==53&&choice==100){command(57,0);return;}
   if(id==51&&choice==10000){command(58,0);return;}
   if(choice==1){auto state=layers.get();state.surface=true;state.samples=false;layers.change(std::move(state));mesh.showModel=true;mesh.showSamples=false;mesh.pickedSample=SIZE_MAX;field=-1;blend={};fieldLinear=false;categories=manual=false;lower=0;upper=1;build();overlay();label(48,wide(model.id));return;}
   if(id==51||id==58){
    if(layers.get().region||layers.get().fit)throw std::runtime_error("Remove dependent layers before switching samples");
    if(choice>=10000){
     if(cutting.valid()||model.trajectory||model.lines.empty()||model.triangles.empty())return;
     double n=read(43);if(n<2||n>10000||n!=floor(n))throw std::domain_error("Profile count 2–10000");
     stop=std::stop_source();sampling=std::async(std::launch::async,[this,choice,n,t=stop.get_token()]{return Profile(model,choice-10000,size_t(n),{t});});
     SetTimer(win,1,30,nullptr);status();return;
    }
    samples(records.at(choice-1001),0);return;
   }
   auto previous=std::tuple(field,categories,manual,lower,upper,blend,fieldLinear);blend={};fieldLinear=false;
   try{
    field=(choice-100)/3;categories=(choice-100)%3==2;manual=(choice-100)%3==1;
    if(size_t(field)>=model.fields.size())throw std::invalid_argument("No field");
    if(manual){
     wchar_t range[160]{};GetWindowTextW(ctrl(54),range,160);std::wistringstream in(range);
     if(!(in>>lower>>upper)||!(upper>lower)||!(in>>std::ws).eof())throw std::invalid_argument("Enter Min Max, e.g. 0 100");
    }
    build();overlay();
   }catch(...){std::tie(field,categories,manual,lower,upper,blend,fieldLinear)=previous;throw;}
   return;
  }
  if(id>=20&&id<=22){active=id-20;layout();sync(false);}
  if(id==25){auto x=read(24);if(x<model.low[active]||x>model.high[active])throw std::out_of_range("outside bounds");moveSlice(active,x);}
  if(id==26){large=!large;label(id,large?(zh?L"還原":L"Restore"):(zh?L"放大切片":L"Enlarge"));layout();invalidate();}
  if(id==27){pauseFields();pos=center;normal={0,0,1};label(49,L"0 0 1");device.blocked=false;sync();}
  if(id==50){
   wchar_t text[160]{};
   if(GetWindowTextLengthW(ctrl(49))>=159)throw std::invalid_argument("Normal: nx ny nz");
   GetWindowTextW(ctrl(49),text,160);std::wistringstream stream(text);stream.imbue(std::locale::classic());
   P dir;
   if(!(stream>>dir[0]>>dir[1]>>dir[2]))throw std::invalid_argument("Normal: nx ny nz");
   stream>>std::ws;double d=std::hypot(dir[0],dir[1],dir[2]);
   if(!stream.eof()||!(std::isfinite(d)&&d>0))throw std::invalid_argument("Invalid plane normal");
   for(double& x:dir)x/=d;normal=dir;active=2;layout();sync();
  }
  if(id==30){solo=!solo;label(id,solo?(zh?L"顯示三面":L"All planes"):(zh?L"只看作用面":L"Active only"));overlay();}
  if(id==31){
   auto info=wide(model.file)+L"\n";
   info+=wide(model.id)+L"\n";
   for(auto [key,value]:std::initializer_list<std::pair<LPCWSTR,size_t>>{{L"Points",model.points.size()},{L"Triangles",model.triangles.size()},{L"Boundary edges",model.boundary},{L"Non-manifold edges",model.nonmanifold},{L"Degenerate",model.degenerate},{L"Duplicate points",model.duplicate},{L"Components",model.components},{L"Fields",model.fields.size()},{L"Lines",model.lines.size()}})
    info+=key+std::wstring(L"   ")+std::to_wstring(value)+L"\n";
   info+=L"\n3D: Ctrl+E PNG 1024 · Ctrl+F first field · Ctrl+L first path\n";
   MessageBoxW(win,(info+L"Self-intersection not checked. Research only.").c_str(),L"Geometry",MB_OK);
  }
  if(id==32&&event==CBN_SELCHANGE){mesh.lighting=sel(32);invalidate();}
  if(id==33&&event==CBN_SELCHANGE){auto v=styles.at(sel(33)).value;label(35,v?number(*v):L"");}
  if(id==34||id==36){
   auto changed=Clock::now();
   auto& style=styles.at(sel(33));
   if(id==34){
    COLORREF custom[16]{};CHOOSECOLORW c{sizeof c};c.hwndOwner=win;c.lpCustColors=custom;c.Flags=CC_RGBINIT|CC_FULLOPEN;
    auto swap=[](unsigned x){return unsigned(RGB(GetBValue(x),GetGValue(x),GetRValue(x)));};
    c.rgbResult=swap(style.rgb);if(!ChooseColorW(&c))return;
    style.rgb=swap(c.rgbResult);style.value.reset();label(35,L"");
   }else{
    double v=read(35);if(v<0||v>1)throw std::domain_error("0 ... 1");
    style.value=v;style.rgb=(unsigned(42+208*v)<<16)|(unsigned(108+81*v)<<8)|unsigned(225-170*v);
    mesh.lighting=0;SendMessageW(ctrl(32),CB_SETCURSEL,0,0);
    label(48,zh?L"顯示值 0 藍 → 1 金 ｜ 已關閉打光":L"Display value 0 blue to 1 gold · Unlit");
   }
   field=-1;blend={};fieldLinear=false;categories=manual=false;lower=0;upper=1;build();overlay();trace("material_prepare",changed);
  }
  if(id==41&&!waiting&&!busy()&&!cutting.valid()&&model.triangles.empty()&&!model.trajectory&&!model.points.empty()){
   auto plane=sections[active].plane;
   stop=std::stop_source();stay=false;
   sampling=std::async(std::launch::async,[this,plane,t=stop.get_token()]{return SamplePlane(model,plane,{t});});
   notify(Notice::Progress,zh?L"正在採集截面資料…":L"Sampling plane…");SetTimer(win,1,16,nullptr);return;
  }
  if(id==41&&!waiting&&sections[active].valid())commit(Measure(model,sections[active]));
  if((id==46||id==80)&&!cutting.valid()){
   Method methods[]={Method::Surface,Method::Vertices,Method::Unique,Method::Stride};
   if(sel(42)<0||sel(42)>3)return;
   auto mode=methods[sel(42)];double n=read(43),seed=read(45);
   if(model.image&&model.image->packed&&(mode!=Method::Stride||!(n>=std::ceil(model.image->count()/1000000.)))){
    label(48,zh?L"大型 VTI 請選頂點間隔，最多輸出一百萬筆。":L"Large VTI: use a stride yielding at most one million samples.");return;
   }
   if(mode==Method::Surface&&model.triangles.empty()){
    label(48,zh?L"沒有網格面，請改選頂點擷取。":L"No mesh faces. Choose vertex extraction.");return;
   }
   if(!(n>=1&&n<=1000000&&n==floor(n)&&seed>=0&&seed<=UINT_MAX&&seed==floor(seed)))throw std::invalid_argument("count or seed");
   stop=std::stop_source();sampling=std::async(std::launch::async,[this,mode,n,seed,t=stop.get_token()]{return Sample(model,mode,size_t(n),unsigned(seed),{t});});
   stay=id==80;
   notify(Notice::Progress,zh?L"正在採樣…":L"Sampling…");SetTimer(win,1,16,nullptr);
  }
 }
 static INT_PTR CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l){
  auto v=reinterpret_cast<SliceWindow*>(GetWindowLongPtrW(h,DWLP_USER));
  if(msg==WM_NCDESTROY&&sliceShell==h)sliceShell=nullptr;
  if(!v||v->closing)return FALSE;
  if(msg==CutWake){
   if(!v->cutting.valid()||WPARAM(v->running)!=w)return TRUE;
   msg=WM_TIMER;w=1;
  }
  try{
   switch(msg){
    case WM_NOTIFY:{
     auto hdr=reinterpret_cast<NMHDR*>(l);
     if(hdr&&hdr->code==NM_CUSTOMDRAW&&(hdr->hwndFrom==v->ctrl(23)||hdr->hwndFrom==v->ctrl(215))){
      SetWindowLongPtrW(h,DWLP_MSGRESULT,ShellSurfaces::slider(*reinterpret_cast<NMCUSTOMDRAW*>(l)));
      return TRUE;
     }
     return FALSE;
    }
    case WM_INITDIALOG:return TRUE;
    case WM_CLOSE:v->command(IDCANCEL,0);return TRUE;
    case WM_DESTROY:v->finish();v->device.active.reset();return TRUE;
    case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize={v->u(735),v->u(580)};return TRUE;
    case WM_SIZE:if(w==SIZE_MINIMIZED)v->pauseFields();else if(v->ctrl(71))v->layout();return TRUE;
    case WM_DPICHANGED:{auto r=reinterpret_cast<RECT*>(l);MoveWindow(h,r->left,r->top,r->right-r->left,r->bottom-r->top,TRUE);return TRUE;}
    case WM_TIMER:if(w==2){if(v->playing)v->command(70,0);}else v->poll();return TRUE;
    case WM_HSCROLL:if(!v->busy()&&!v->model.points.empty()){
     if(v->scan&&HWND(l)==v->ctrl(215)){
      v->pauseFields();v->scanFrame(SendMessageW(v->ctrl(215),TBM_GETPOS,0,0)/1000.);return TRUE;
     }
     if(v->animateBox&&HWND(l)==v->ctrl(215)){
      v->pauseFields();v->regionFrame(SendMessageW(v->ctrl(215),TBM_GETPOS,0,0)/1000.);return TRUE;
     }
     if(v->link.motion){
      v->pauseFields();v->motionLabels();
      v->showTime(std::lerp(v->motion.time(0),v->motion.time(v->motion.count()-1),SendMessageW(v->ctrl(23),TBM_GETPOS,0,0)/10000.));return TRUE;
     }
     if(HWND(l)!=v->ctrl(23)||LOWORD(w)==TB_ENDTRACK)return TRUE;
     auto i=v->active;v->moveSlice(i,std::lerp(v->model.low[i],v->model.high[i],SendMessageW(v->ctrl(23),TBM_GETPOS,0,0)/10000.));
    }return TRUE;
    case WM_CONTEXTMENU:
     if(HWND(w)!=v->ctrl(201))return FALSE;
     v->objectMenu({GET_X_LPARAM(l),GET_Y_LPARAM(l)});return TRUE;
    case WM_COMMAND:{
     int action=LOWORD(w);
     v->command(action,HIWORD(w));
     if(action==205&&HIWORD(w)==EN_KILLFOCUS)v->renaming=false;
     if(action==v->failedAction&&HIWORD(w)==0&&v->notice==Notice::Error)
      v->notify(Notice::Ready,v->zh?L"就緒":L"Ready");
     return TRUE;
    }
    case WM_CTLCOLOREDIT:case WM_CTLCOLORDLG:case WM_CTLCOLORSTATIC:case WM_CTLCOLORLISTBOX:{
     HDC dc=HDC(w);SetTextColor(dc,UI::Current::Text);SetBkColor(dc,UI::Current::Panel);SetDCBrushColor(dc,UI::Current::Panel);return INT_PTR(GetStockObject(DC_BRUSH));}
   }
  }catch(const std::exception& e){
   if(msg==WM_TIMER&&w==2)v->pauseFields();
   else if(msg==WM_TIMER){v->waiting=false;v->completed=0;v->sections={};v->status();v->overlay();KillTimer(h,1);}
   bool empty=v->model.points.empty();
   if(empty&&!v->link.motion&&!v->link.reuse){
    v->study=nullptr;v->showObjects=true;v->context();v->layout();v->invalidate();
   }
   if(!v->link.motion)v->context();
   if(v->stop.stop_requested()&&msg==WM_TIMER)v->notify(Notice::Warning,v->zh?L"工作已取消":L"Job cancelled");
   else v->problem(empty?240:msg==WM_COMMAND?LOWORD(w):int(w),e);
  }
  return FALSE;
 }
 std::filesystem::path path;
};
}
bool OpenGeometry(HWND owner,Application::LiveDocumentController& live,const Application::DatasetRegistry& registry,bool zh,std::string& output,const Study* study,const Simulation& simulation,Locate& link,bool tls){
 std::string expected;
 wchar_t path[32768]{};OPENFILENAMEW f{sizeof f};f.hwndOwner=owner;f.lpstrFile=path;f.nMaxFile=32768;
 f.lpstrFilter=L"Geometry (*.vti, *.vtp, *.obj, *.stl, *.ply)\0*.vti;*.vtp;*.obj;*.stl;*.ply\0\0";f.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
 if(link.reuse){
  auto r=registry.Resolve({link.source});
  bool direct=r&&r->id.value.starts_with("geometry-")&&r->revision==1&&r->revision==link.revision&&
   r->dataset.lineage.size()==1&&r->dataset.lineage.front().sourceDatasetId==r->dataset.sourceId&&
   r->dataset.lineage.front().transformationId.starts_with("output="+r->id.value+";validated;")&&
   std::any_of(r->dataset.rows.begin(),r->dataset.rows.end(),[&](auto& row){return row.stableId==link.row;});
  auto origin=r&&r->dataset.lineage.size()==1?registry.Resolve({r->dataset.lineage.front().sourceDatasetId}):nullptr;
  if(direct)origin=r;
  if(study||!origin||origin->revision!=1||(!direct&&(r->revision!=link.revision||
     !r->id.value.starts_with("region.v1.")||r->dataset.rows.size()!=1||r->dataset.rows[0].stableId!=link.row))){
   MessageBoxW(owner,zh?L"請選取未修改的 3D 採集資料列或區域摘要列。":
    L"Select a row of an unmodified 3D output or region summary.",L"Basic_S",MB_OK);
   return false;
  }
  expected=origin->dataset.sourceId;
  if(!regionSource||origin->dataset.sourceId!=regionSource->id+"@"+std::to_string(regionSource->version)){
   f.lpstrTitle=zh?L"重新連結原始模型 · 將核對來源版本":L"Relink original model · Source version will be checked";
   if(!GetOpenFileNameW(&f))return false;
   link.reuse=false;
  }
 }else if(link.nextTool!=StackMenu&&!link.emptyScene&&!study&&!GetOpenFileNameW(&f))return false;
 const Study* applied=link.emptyScene?study:nullptr;
 if(link.emptyScene)study=nullptr;
 if(study&&(!study->type||!study->second.empty())){
  MessageBoxW(owner,zh?L"請先在三維科學視覺化選擇單一 XYZ、PCA 或函數，預覽後套用。":L"Preview and apply one XYZ, PCA or function study in Scientific 3D first.",L"Basic_S",MB_OK);return false;
 }
 SliceWindow v{live,registry,zh,output,study,simulation,link,tls};v.appliedStudy=applied;v.path=path;
 v.returnSource=expected;v.retainModel=link.reuse||!expected.empty();
 struct alignas(4) Template{DLGTEMPLATE header;WORD menu,cls,title;} dlg{};
 dlg.header.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|WS_THICKFRAME|WS_MAXIMIZEBOX|WS_CLIPCHILDREN|DS_CENTER;
 dlg.header.cx=450;dlg.header.cy=320;
 if(!sliceShell)sliceShell=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&dlg.header,owner,SliceWindow::proc,0);
 if(!sliceShell||GetWindow(sliceShell,GW_OWNER)!=owner||GetWindowLongPtrW(sliceShell,DWLP_USER))return false;
 auto focus=GetFocus();
 v.win=sliceShell;SetWindowLongPtrW(v.win,DWLP_USER,LPARAM(&v));
 try{v.init(v.path);}catch(const std::exception& e){MessageBoxW(owner,zh?L"無法初始化三維工作區，請檢查模型與顯示資源。":wide(e.what()).c_str(),L"Basic_S",MB_OK);return false;}catch(...){return false;}
 if(v.closing)return false;
 EnableWindow(owner,FALSE);ShowWindow(v.win,SW_SHOWNORMAL);SetFocus(v.ctrl(10));
 MSG msg{};
 while(!v.closing){
  int state=GetMessageW(&msg,nullptr,0,0);
  if(state<=0){if(!state)PostQuitMessage(int(msg.wParam));break;}
  if(v.closing&&msg.hwnd==v.win)break;
  if(v.axisDrag>=0&&msg.message==WM_KEYDOWN&&msg.wParam==VK_ESCAPE){v.endHandle(v.ctrl(10),false);continue;}
  if(!v.closing&&msg.message==WM_KEYDOWN&&GetFocus()==v.ctrl(201)){
   if(msg.wParam==VK_F10&&GetKeyState(VK_SHIFT)<0){
    SendMessageW(v.win,WM_CONTEXTMENU,WPARAM(v.ctrl(201)),-1);continue;
   }
   bool ctrl=GetKeyState(VK_CONTROL)<0;
   auto k=msg.wParam;
   int id=ctrl?(k=='A'?249:k=='Z'?81:k=='Y'?82:0):(k==VK_F2?248:k==VK_DELETE?204:k==VK_HOME?241:0);
   if(id){SendMessageW(v.win,WM_COMMAND,id,0);continue;}
  }
  if(!v.closing&&v.renaming&&GetFocus()==v.ctrl(205)&&msg.message==WM_KEYDOWN&&(msg.wParam==VK_RETURN||msg.wParam==VK_ESCAPE)){
   v.renaming=false;
   if(msg.wParam==VK_RETURN&&v.renameMask==v.layerMask)SendMessageW(v.win,WM_COMMAND,203,0);
   else v.notify(SliceWindow::Notice::Ready,zh?L"已取消":L"Cancelled");
   SetFocus(v.ctrl(201));continue;
  }
  if(!v.closing&&IsDialogMessageW(v.win,&msg))continue;
  TranslateMessage(&msg);DispatchMessageW(&msg);
 }
 if(IsWindow(owner))EnableWindow(owner,TRUE);
 if(sliceShell){v.releaseTarget();ShowWindow(sliceShell,SW_HIDE);}
 if(IsWindow(owner)){SetActiveWindow(owner);if(IsWindow(focus))SetFocus(focus);}
 return v.accepted||v.changed;
}
}
