// SPDX-License-Identifier: GPL-3.0-only
// SliceWindow command policy. Targets are layer bits, never list positions.
 const Study* appliedStudy{};
 enum class Notice{Ready,Info,Warning,Error,Progress};
 Notice notice=Notice::Ready;
 int failedAction=0;
 bool renaming=false;
 unsigned renameMask=0;
 void notify(Notice kind,const std::wstring& text){
  notice=kind;
  if(kind!=Notice::Error)failedAction=0;
  SetWindowTextW(ctrl(48),text.c_str());
 }
 void problem(int action,const std::exception& e){
  std::wstring message;
  std::string_view detail=e.what();
  auto pick=[&](LPCWSTR cn,LPCWSTR en){message=zh?cn:en;};
  auto grid=dynamic_cast<const GridError*>(&e);
  if(grid){
   switch(grid->reason){
    case GridError::Spacing:pick(L"VTI 間距須為三個大於零的有限數。",L"VTI spacing must contain three finite positive values.");break;
    case GridError::Extent:pick(L"VTI 範圍無效，請核對各軸上下界與完整區塊。",L"Invalid VTI extent. Check axis bounds and full piece.");break;
    case GridError::Limit:pick(L"大型 VTI 限單一 Int16／UInt16 壓縮純量、最多 64 Mi 格點、每軸 4096。",L"Large VTI: one compressed Int16/UInt16 scalar, 64 Mi voxels, 4096 per axis.");break;
    case GridError::Direction:pick(L"VTI 目前僅支援未旋轉的格點。",L"Only identity VTI direction is supported.");break;
    case GridError::Origin:pick(L"VTI 原點須有三個有限座標。",L"VTI origin requires three finite coordinates.");break;
   }
  }else if(!zh)message=wide(e.what());
  else if(detail.find("CellData")!=detail.npos)message=L"VTI 不支援單元資料，請改用格點資料。";
  else if(detail.find("PointData")!=detail.npos)message=L"VTI 需要完整區塊與格點資料。";
  else if(detail.find("precision")!=detail.npos)message=L"座標精度不足，請檢查原點與間距。";
  else if(detail.find("Stale")!=detail.npos||detail=="Source changed")message=L"來源版本已改變，請重新載入。";
  else if(action==240)message=L"匯入失敗，請核對格式、編碼與資料內容。";
  else if(detail=="count or seed")message=L"請輸入 1 至 1,000,000 的整數點數及非負整數種子。";
  else if(detail=="Enter a name")message=L"請輸入 1 至 80 字的名稱。";
  else if(detail=="outside bounds")message=L"位置超出目前軸的範圍。";
  else if(detail=="number")message=L"請輸入有限數值。";
  else if(action==83)message=L"平面擬合失敗，請確認樣本數與數值秩。";
  else if(action==189||action==241||action==242)message=L"無法取景，請確認所選圖層可見且在視深範圍內。";
  else if(action==50)message=L"請輸入非零的三維法向量。";
  else if(action==203)message=L"請選取一個物件並輸入有效名稱。";
  else if(action==204)message=L"只能移除區域或擬合平面。";
  else if(action==202)message=L"至少保留一個來源圖層可見。";
  else if(action==184||(action>=93&&action<=96))message=L"請確認 XYZ 數值與區域尺寸、旋轉或比例限制。";
  else if(action==187||action==188)message=L"請確認各軸跨度為正且上下界順序正確。";
  else if(action==53)message=L"請確認欄位及色階上下限。";
  else message=L"操作失敗，請確認來源、選取項目與輸入參數。";
  failedAction=action;
  notify(Notice::Error,message);
  auto record="Geometry command "+std::to_string(action)+": "+e.what()+"\n";
  OutputDebugStringA(record.c_str());
  if(metrics.is_open()){
   metrics<<"error_"<<action<<","<<std::quoted(e.what())<<"\n";metrics.flush();
  }
 }
 inline static constexpr const char* axisOrders[]={"XYZ","XZY","YXZ","YZX","ZXY","ZYX"};
 bool allowed(int id)const{
  bool empty=model.points.empty();
  if(link.motion||closing||movie.valid()||loading.valid()||sampling.valid()||fitting.valid()||axisDrag>=0)return false;
  if(id==240)return empty&&!study&&!link.reuse;
  if(id==243)return empty&&appliedStudy&&appliedStudy->type&&appliedStudy->second.empty()&&live.Revision()==revision;
  if(id==244)return empty&&!study&&!link.reuse;
  if(empty)return false;
  auto& a=layers.get();
  if(id==241||id==189||id==224||id==245)return true;
  if(animateBox)return id==219||id==212||id==84||((id==259||id==260)&&!waiting&&!cutting.valid()&&!tilted());
  if(live.Revision()!=revision)return false;
  switch(id){
   case 261:return !model.trajectory;
   case 280:case 281:case 282:case 283:case 284:case 285:case 286:case 287:case 288:
   case 250:case 251:case 252:case 253:case 254:return !model.trajectory;
   case 255:return scan.has_value();
   case 270:case 271:case 272:case 273:case 274:
   case 275:case 276:case 277:case 278:case 279:
    return scan&&!waiting&&!cutting.valid()&&(!model.triangles.empty()||(model.image&&field>=0));
   case 256:return scan&&!waiting&&!cutting.valid()&&!model.triangles.empty();
   case 242:return layerMask!=0;
   case 201:return true;
   case 202:case 246:case 247:{
    if(!layerMask)return false;
    auto after=[&](unsigned bit,bool visible){return (layerMask&bit)?(id==202?!visible:id==246):visible;};
    return after(1,a.surface)||(traced&&after(2,a.samples));
   }
   case 203:case 248:return layerMask&&!(layerMask&(layerMask-1));
   case 204:return layerMask&&!(layerMask&7);
   case 80:return !traced&&!a.region&&!a.fit&&!model.trajectory&&!cutting.valid()&&!waiting;
   case 81:case 82:return layers.canStep(id==82);
   case 83:return traced&&!cutting.valid()&&!waiting;
   case 257:return (layerMask==1&&model.format=="MaskSurface")||(layerMask==8&&bool(a.region));
   case 258:return a.region&&a.region->shape==ScientificRegion::Sphere;
   case 84:case 180:case 181:case 182:case 184:return bool(a.region);
   case 183:return a.region&&a.region->shape!=ScientificRegion::Sphere;
   case 90:case 91:case 92:return traced&&!chosen.empty();
   case 230:return traced!=nullptr;
   case 249:return traced&&mesh.showSamples&&!mesh.values.empty()&&mesh.values.size()<=100000;
   case 52:return profileRow||(traced&&mesh.pickedSample<mesh.rowIds.size());
   default:return true;
  }
 }
 void scanOptions(HMENU menu)const{
  if(model.trajectory)return;
  auto entry=[&](int id,LPCWSTR cn,LPCWSTR en){
   AppendMenuW(menu,MF_STRING|(allowed(id)?0:MF_GRAYED),id,zh?cn:en);
  };
  AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
  entry(261,L"斜向切片 · 角度與掃描…",L"Oblique slice · angles and scan…");
  entry(250,L"沿 X 掃描",L"Scan X");entry(251,L"沿 Y 掃描",L"Scan Y");
  entry(252,L"沿 Z 掃描",L"Scan Z");entry(253,L"同步掃描 XYZ",L"Scan XYZ together");
  entry(280,L"同步 XY · 固定 Z",L"XY together · hold Z");
  entry(281,L"同步 XZ · 固定 Y",L"XZ together · hold Y");
  entry(282,L"同步 YZ · 固定 X",L"YZ together · hold X");
  if(auto order=CreatePopupMenu()){
   for(int i=0;i<6;++i){
    auto axes=wide(axisOrders[i]);axes.insert(2,L" → ");axes.insert(1,L" → ");
    AppendMenuW(order,MF_STRING|(scan&&scan->order==axisOrders[i]?MF_CHECKED:0),283+i,axes.c_str());
   }
   if(!AppendMenuW(menu,MF_POPUP|(allowed(283)?0:MF_GRAYED),UINT_PTR(order),zh?L"依序掃描 · 各佔 ⅓ 時間":L"Sequential · equal thirds"))DestroyMenu(order);
  }
  entry(254,L"設定起點、終點和秒數…",L"Start, end and duration…");
  if(scan){
   entry(255,scan->bounce?L"改為單向":L"改為往返",scan->bounce?L"One way":L"Ping-pong");
   if(!model.triangles.empty())entry(256,L"輸出三面量測（21 幀）",L"Export measurements (21 frames)");
  }
  for(int fmt=0;fmt<2;fmt++){
   auto sub=CreatePopupMenu();if(!sub)continue;
   const wchar_t* en[]={L"Current slice",L"Three slices",L"Camera",L"Camera + current slice",L"Camera + three slices"};
   const wchar_t* cn[]={L"目前切面",L"三向切片",L"相機視角",L"相機與目前切面",L"相機與三向切片"};
   for(int k=0;k<5;k++)AppendMenuW(sub,MF_STRING,270+fmt*5+k,zh?cn[k]:en[k]);
   if(!AppendMenuW(menu,MF_POPUP|(allowed(270)?0:MF_GRAYED),UINT_PTR(sub),
    fmt?(zh?L"輸出掃描 MP4":L"Export scan MP4"):(zh?L"輸出掃描 GIF":L"Export scan GIF")))DestroyMenu(sub);
  }
  if(!allowed(270))AppendMenuW(menu,MF_GRAYED,0,model.triangles.empty()&&!model.image?
    (zh?L"動畫需網格或體資料":L"Animation requires mesh or volume"):
    model.image&&field<0?(zh?L"請先選純量欄位":L"Select a scalar field first"):
    (zh?L"請先設定掃描並等待切面完成":L"Set a scan and wait for complete slices"));
  AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
 }
 void enableActions(){
  if(link.motion)return;
  for(int id:{202,203,204,81,82,224,225,51,52,53,61,210,211,46,55,31,27,30,25,26,34,36,50,20,21,22,23,24,32,33,35,42,43,45,49,54}){
   bool on=id==210||(!model.points.empty()&&(id==225||id==211||id==61||allowed(id)));
   if(auto c=ctrl(id);c&&bool(IsWindowEnabled(c))!=on)EnableWindow(c,on);
  }
 }
 void frame(bool selection){
  RECT rect{};GetClientRect(ctrl(10),&rect);
  Camera view=camera;view.x=view.y=0;view.zoom=1;
  auto m=Transform(view,float(std::max(1L,rect.right))/std::max(1L,rect.bottom));
  double left=INFINITY,right=-INFINITY,top=-INFINITY,bottom=INFINITY;
  auto include=[&](Vertex v){
   auto dot=[&](int i){return v.x*m[i]+v.y*m[i+4]+v.z*m[i+8]+m[i+12];};
   double w=dot(3),x=dot(0)/w,y=dot(1)/w;
   if(!(w>0&&dot(2)>=0&&dot(2)<=w&&std::isfinite(x)&&std::isfinite(y)))throw std::invalid_argument("Outside camera depth");
   left=std::min(left,x);right=std::max(right,x);top=std::max(top,y);bottom=std::min(bottom,y);
  };
  unsigned mask=selection?layerMask:31;
  auto& a=layers.get();
  if((mask&1)&&mesh.showModel)for(auto& v:mesh.vertices)include(v);
  if((mask&2)&&mesh.showSamples){
   if(selection&&!chosen.empty())for(auto i:chosen)include(vertex(mesh.values.at(i),0));
   else for(auto& p:mesh.values)include(vertex(p,0));
  }
  if((mask&4)&&a.slices)for(size_t i=0;i<mesh.overlay.size()-mesh.foregroundLines;i++)include(mesh.overlay[i]);
  auto pair=[&](P x,P y){include(vertex(x,0));include(vertex(y,0));};
  if((mask&8)&&a.region&&a.region->visible)a.region->wire([&](P x,P y,unsigned){pair(x,y);});
  if((mask&16)&&a.fit&&a.plane)PlaneGrid(*a.fit,pair);
  if(left>right)throw std::invalid_argument("No visible target");
  auto zoom=1.8/std::max({right-left,top-bottom,.06});
  if(zoom<.08)throw std::invalid_argument("Outside zoom range");
  view.zoom=float(zoom);view.x=float(-std::midpoint(left,right)*zoom);view.y=float(-std::midpoint(top,bottom)*zoom);
  if(!view.valid())throw std::invalid_argument("Invalid camera");
  camera=view;InvalidateRect(ctrl(10),nullptr,FALSE);
 }

 void objectMenu(POINT p){
  auto list=ctrl(201);
  bool key=p.x==-1&&p.y==-1;
  int index=-1;
  if(key){
   if(SendMessageW(list,LB_GETSELCOUNT,0,0)>0)index=int(SendMessageW(list,LB_GETCARETINDEX,0,0));
   RECT box{};
   if(index>=0)SendMessageW(list,LB_GETITEMRECT,index,LPARAM(&box));
   p={u(12),std::max(0L,box.bottom)};ClientToScreen(list,&p);
  }else{
   POINT local=p;ScreenToClient(list,&local);
   RECT rc{};GetClientRect(list,&rc);if(!PtInRect(&rc,local))return;
   auto hit=SendMessageW(list,LB_ITEMFROMPOINT,0,MAKELPARAM(local.x,local.y));
   if(!HIWORD(hit)&&SendMessageW(list,LB_GETITEMRECT,LOWORD(hit),LPARAM(&rc))!=LB_ERR&&PtInRect(&rc,local))index=LOWORD(hit);
  }
  SetFocus(list);
  if(index>=0){
   if(!key&&SendMessageW(list,LB_GETSEL,index,0)<=0){
    SendMessageW(list,LB_SETSEL,FALSE,-1);SendMessageW(list,LB_SETSEL,TRUE,index);
    SendMessageW(list,LB_SETCARETINDEX,index,FALSE);
   }
   manage(201);
  }
  auto menu=CreatePopupMenu();if(!menu)return;
  auto add=[&](int id,LPCWSTR cn,LPCWSTR en){
   AppendMenuW(menu,MF_STRING|(allowed(id)?0:MF_GRAYED),id,zh?cn:en);
  };
  auto sep=[&]{AppendMenuW(menu,MF_SEPARATOR,0,nullptr);};
  if(model.points.empty()){
   add(240,L"匯入三維模型…",L"Import 3D model…");
   if(appliedStudy&&appliedStudy->type)add(243,L"載入已套用的三維研究",L"Load applied 3D study");
   add(244,L"設定資料點雲或數學曲面…",L"Configure XYZ or function…");
  }else{
   if(index>=0&&layerMask){
    if(layerMask&(layerMask-1)){
     add(246,L"全部顯示",L"Show selected");add(247,L"全部隱藏",L"Hide selected");
    }else{
     add(202,L"顯示／隱藏",L"Show / hide");add(248,L"重新命名…\tF2",L"Rename…\tF2");
    }
    sep();
    if(layerMask==1||layerMask==4){
     add(245,L"顯示切片與量測",L"Show slices and measurements");
     scanOptions(menu);
     if(layerMask==1){
      add(80,model.triangles.empty()?L"依設定擷取頂點並疊加":L"依設定採樣並疊加",L"Sample with current settings + layer");
      add(31,L"模型資訊",L"Model details");
     }else if(IsWindowEnabled(ctrl(41)))add(41,L"儲存截面資料",L"Save section dataset");
    }
    if(layerMask==2){
     add(249,L"全選樣本（最多十萬）\tCtrl+A",L"Select all samples (up to 100k)\tCtrl+A");
     add(90,L"建立方盒",L"Create box");add(91,L"建立球體",L"Create sphere");add(92,L"建立橢球",L"Create ellipsoid");
     add(83,L"全樣本擬合平面",L"Fit plane to all samples");add(52,L"在資料表定位選取列",L"Locate picked row");
     add(230,L"全樣本送至統計",L"All samples to Statistics");
    }
    if(layerMask==8){
     add(180,L"移動",L"Move");add(181,L"旋轉",L"Rotate");add(182,L"縮放",L"Scale");add(183,L"伸縮",L"Stretch");
     add(96,L"套用輸入的 XYZ 尺寸",L"Apply entered XYZ dimensions");
     add(184,L"預覽輸入的 XYZ 位移",L"Preview entered XYZ translation");
     if(animateBox){
      add(259,L"位移截面資料 · 固定世界切面",L"Motion dataset · fixed world planes");
      add(260,L"位移截面資料 · 隨物件移動",L"Motion dataset · attached planes");
     }
     add(257,L"匯出封閉邊界 OBJ…",L"Export closed boundary OBJ…");
     if(allowed(258))
      add(258,L"匯出球殼 OBJ（輸入內半徑）…",L"Export shell OBJ (enter inner radius)…");
     add(84,L"儲存區域與成員資料",L"Save region and members");
    }
    if(layerMask==1&&model.format=="MaskSurface")add(257,L"匯出體素表面 OBJ…",L"Export voxel surface OBJ…");
    add(224,L"屬性與來源",L"Properties and source");
    add(242,L"聚焦選取物件",L"Focus selection");
    if(!(layerMask&7))add(204,L"從場景移除\tDel",L"Remove from scene\tDel");
    sep();
   }
   add(241,L"適應可見場景\tHome",L"Fit visible scene\tHome");
   add(189,L"重設相機",L"Reset camera");
   add(51,L"場景設定…",L"Scene settings…");
   sep();add(81,L"復原\tCtrl+Z",L"Undo\tCtrl+Z");add(82,L"重做\tCtrl+Y",L"Redo\tCtrl+Y");
  }
  auto target=layerMask;
  int id=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON|TPM_NONOTIFY,p.x,p.y,0,win,nullptr);
  DestroyMenu(menu);
  if(id&&target==layerMask&&allowed(id))SendMessageW(win,WM_COMMAND,id,0);
 }
 static LRESULT CALLBACK listProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){
  if(msg==WM_RBUTTONDOWN){SetFocus(h);return 0;}
  if(msg==WM_RBUTTONUP){
   POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ClientToScreen(h,&p);
   SendMessageW(GetParent(h),WM_CONTEXTMENU,WPARAM(h),MAKELPARAM(p.x,p.y));return 0;
  }
  if(msg==WM_NCDESTROY)RemoveWindowSubclass(h,listProc,2);
  return DefSubclassProc(h,msg,w,l);
 }
