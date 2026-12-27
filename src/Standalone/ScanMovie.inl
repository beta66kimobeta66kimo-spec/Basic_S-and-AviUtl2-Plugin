// SPDX-License-Identifier: GPL-3.0-only
// Member functions of SliceWindow. The encoder owns its D3D context, never the HWND.
 std::future<Application::AnimationExportResult> movie;
 std::atomic<int> moviePercent{};
 int shownPercent=-1;
 void exportScan(int id){
  if(!scan||!allowed(id)||movie.valid())return;
  pauseFields();
  Application::AnimationExportRequest req;
  const bool mp4=id>=275;
  int layoutId=(id-270)%5;
  bool cameraView=layoutId>=2,three=layoutId==1||layoutId==4;
  int panesCount=layoutId==2?0:three?3:1;
  req.format=mp4?Application::AnimationExportFormat::Mp4H264:Application::AnimationExportFormat::AnimatedGif;
  req.fps=mp4?30:25;req.loopGif=loop;
  req.durationSeconds=scan->seconds/speed;
  if(req.durationSeconds*req.fps>3000)throw std::invalid_argument("Shorten scan to 3000 frames or less");
  int side=three&&cameraView?320:480;
  req.height=three&&cameraView?side*3:side;
  RECT area{};GetClientRect(ctrl(10),&area);
  int cw=cameraView?std::clamp(int(double(req.height)*area.right/std::max(1L,area.bottom)+1)&~1,2,2560):0;
  req.width=cw+(three&&!cameraView?3*side:panesCount?side:0);
  wchar_t file[32768]{};OPENFILENAMEW f{sizeof f};f.hwndOwner=win;f.lpstrFile=file;f.nMaxFile=32768;
  if(mp4){
   Application::ApplicationPreferences prefs;std::string error;
   wchar_t base[32768]{};auto len=GetEnvironmentVariableW(L"LOCALAPPDATA",base,32768);
   if(len&&len<32768&&Application::ApplicationPreferencesStore::Load(std::filesystem::path(base)/L"Basic_S"/L"preferences.bin",prefs,error)
       &&prefs.ffmpegExecutable&&std::filesystem::is_regular_file(*prefs.ffmpegExecutable)
       &&!_wcsicmp(prefs.ffmpegExecutable->filename().c_str(),L"ffmpeg.exe"))
    req.encoderExecutable=*prefs.ffmpegExecutable;
   else{
    f.lpstrTitle=zh?L"選擇已安裝的 ffmpeg.exe":L"Choose installed ffmpeg.exe";
    f.lpstrFilter=L"FFmpeg\0ffmpeg.exe\0\0";f.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&f))return;
    req.encoderExecutable=file;
    if(_wcsicmp(req.encoderExecutable.filename().c_str(),L"ffmpeg.exe"))throw std::invalid_argument("Expected ffmpeg.exe");
    file[0]=0;
   }
  }
  f.lpstrTitle=zh?L"匯出完整掃描週期":L"Export one complete scan";
  f.lpstrFilter=mp4?L"MP4\0*.mp4\0\0":L"GIF\0*.gif\0\0";
  f.lpstrDefExt=mp4?L"mp4":L"gif";f.Flags=OFN_NOCHANGEDIR|OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST;
  if(!GetSaveFileNameW(&f))return;
  req.output=file;
  if(_wcsicmp(req.output.extension().c_str(),mp4?L".mp4":L".gif"))throw std::invalid_argument("Check animation extension");
  if(!allowed(id))return;
  Scene scene;
  if(cameraView){
   if((mesh.vertices.size()+mesh.sampleLayer.size())*sizeof(Vertex)+mesh.indices.size()*sizeof(unsigned)>256ull*1024*1024)
    throw std::length_error("Camera export exceeds geometry budget");
   scene.vertices=mesh.vertices;scene.indices=mesh.indices;scene.geometry=mesh.geometry;
   scene.lighting=mesh.lighting;scene.showModel=mesh.showModel;scene.showSamples=mesh.showSamples;
   scene.sampleLayer=mesh.sampleLayer;scene.sampleGeneration=1;scene.connectivityGeneration=1;
   scene.pointSize=mesh.pointSize;
  }
  moviePercent=0;shownPercent=-1;stop=std::stop_source();
  if(!SetTimer(win,1,50,nullptr))throw std::runtime_error("Timer unavailable");
  movie=std::async(std::launch::async,[this,req,plan=*scan,axis=active,cam=camera,display=bounds,
      mid=center,scale=extent,scene=std::move(scene),dark=UI::Current::theme==UI::ThemeMode::Dark,
      warp=forceWarp||(device.active&&device.active->Software()),cw,panesCount,side,three,t=stop.get_token()]()mutable{
    std::unique_ptr<Renderer> renderer;
    std::vector<uint32_t> view;
    if(cw)renderer=CreateRenderer(nullptr,warp);
    auto drawFrame=[&](size_t,double,double u,std::vector<uint32_t>& pixels,std::wstring& diagnostic){
     if(t.stop_requested())return false;
     auto pos=plan.at(u);Cuts batch;
     for(int i=0;i<3;i++)if(cw||three||axis==i){
      Plane plane=plan.slice(u,i);
      batch[i]=Cut(model,plane,{t});
     }
     struct Dib{
      HDC dc=CreateCompatibleDC(nullptr); HBITMAP bmp{};
      ~Dib(){if(dc)DeleteDC(dc);if(bmp)DeleteObject(bmp);}
     } dib;
     BITMAPINFO bi{};auto& b=bi.bmiHeader;b.biSize=sizeof b;b.biWidth=req.width;b.biHeight=-req.height;
     b.biPlanes=1;b.biBitCount=32;
     void* bits=nullptr;auto dc=dib.dc;
     dib.bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
     if(!dc||!dib.bmp||!SelectObject(dc,dib.bmp)){diagnostic=L"Scan frame allocation failed";return false;}
     auto raw=static_cast<uint32_t*>(bits);
     std::fill_n(raw,size_t(req.width)*req.height,dark?0xff24212e:0xfffaf9fd);
     if(renderer){
      scene.overlay.clear();++scene.overlayVersion;
      for(int i=0;i<3;i++){
       auto vertexAt=[&](P p){
        float kind=float(i+3);
        if(display.custom)return display.map(p,kind);
        return Vertex{float((p[0]-mid[0])/scale),float((p[1]-mid[1])/scale),float((p[2]-mid[2])/scale),kind};
       };
       int a=axes[i][0],b=axes[i][1];
       if(i==2&&plan.orientation){
        auto& s=batch[i];
        scene.overlay.push_back(vertexAt(pos));P tip=pos;
        for(int k=0;k<3;k++)tip[k]+=.75*scale*s.plane.normal[k];
        scene.overlay.push_back(vertexAt(tip));
        for(int j=0;j<4;++j)for(int h=0;h<2;++h){
         int q=(j+h)%4;P p=pos;
         for(int k=0;k<3;++k)p[k]+=scale*((q==1||q==2?1:-1)*s.u[k]+(q>=2?1:-1)*s.v[k]);
         scene.overlay.push_back(vertexAt(p));
        }
       }else
       for(int j=0;j<4;j++){
        P p=pos;
        p[a]=mid[a]+(j==1||j==2?1:-1)*((model.high[a]-model.low[a])*.55+.025*scale);
        p[b]=mid[b]+(j>=2?1:-1)*((model.high[b]-model.low[b])*.55+.025*scale);
        scene.overlay.push_back(vertexAt(p));p[j%2?b:a]=2*mid[j%2?b:a]-p[j%2?b:a];scene.overlay.push_back(vertexAt(p));
       }
       for(auto& path:batch[i].paths)for(size_t j=1;j<path.size()&&scene.overlay.size()<93000;++j){
        scene.overlay.push_back(vertexAt(path[j-1]));scene.overlay.push_back(vertexAt(path[j]));
       }
      }
      renderer->Draw(scene,1,cam,cw,req.height,dark);
      if(!renderer->ReadPixels(view))return false;
      for(int y=0;y<req.height;y++)std::copy_n(view.data()+size_t(y)*cw,cw,raw+size_t(y)*req.width);
     }
     SelectObject(dc,GetStockObject(DC_PEN));SetBkMode(dc,TRANSPARENT);
     SetTextColor(dc,dark?RGB(240,238,249):RGB(42,35,58));
     for(int j=0;j<panesCount;j++){
      int i=three?j:axis,a=axes[i][0],b=axes[i][1];
      int left=cw?cw:j*side,top=cw?j*side:0;
      int saved=SaveDC(dc);if(!saved)return false;IntersectClipRect(dc,left,top,left+side,top+side);
      if(model.image)rasterVolume(dc,left,top,side,side,i,batch[i],side*.4/scale);
      auto coord=[&](P p,int d){
       if(model.image&&i==2&&batch[i].plane.normal!=P{0,0,1}){
        auto& basis=d==a?batch[i].u:batch[i].v;
        double z=0;for(int k=0;k<3;k++)z+=(p[k]-pos[k])*basis[k];
        return .4*z/scale;
       }
       if(i!=2||!plan.orientation)return .4*(p[d]-mid[d])/scale;
       auto& basis=d==a?batch[i].u:batch[i].v;
       double z=0;for(int k=0;k<3;++k)z+=(p[k]-mid[k])*basis[k];
       return .25*z/scale;
      };
      auto x=[&](P p){return left+side/2+int(side*coord(p,a));};
      auto y=[&](P p){return top+side/2-int(side*coord(p,b));};
      SetDCPenColor(dc,ink[a]);MoveToEx(dc,x(pos),top+26,nullptr);LineTo(dc,x(pos),top+side);
      SetDCPenColor(dc,ink[b]);MoveToEx(dc,left,y(pos),nullptr);LineTo(dc,left+side,y(pos));
      SetDCPenColor(dc,ink[i]);
      for(auto& path:batch[i].paths)if(!path.empty()){
       MoveToEx(dc,x(path.front()),y(path.front()),nullptr);
       for(auto p:path)LineTo(dc,x(p),y(p));
      }
      auto title=std::wstring(1,L"XYZ"[i])+L" = "+number(pos[i])+L" "+wide(model.unit);
      if(i==2&&plan.orientation)title=L"UV  n = "+number(batch[i].plane.normal[0])+L", "+number(batch[i].plane.normal[1])+L", "+number(batch[i].plane.normal[2]);
      TextOutW(dc,left+10,top+5,title.c_str(),int(title.size()));
      RestoreDC(dc,saved);
     }
     auto time=L"Scan t = "+number(u*plan.seconds)+L" s";
     TextOutW(dc,10,req.height-22,time.c_str(),int(time.size()));
     GdiFlush();pixels.assign(raw,raw+size_t(req.width)*req.height);
     for(auto& p:pixels)p|=0xff000000;
     return !t.stop_requested();
    };
    return Application::ExportAnimationFrames(req,drawFrame,[&](size_t n,size_t total){
     moviePercent=int(100*n/total);return !t.stop_requested();
    });
  });
 }
