// SPDX-License-Identifier: GPL-3.0-only
// Modal settings. Controls edit a copy only; no dialog-owned timer or renderer.
struct ScanEditor {
 SliceWindow& owner;
 Scan plan;
 HFONT font{};
 std::array<double,12> raw{};
 std::array<std::wstring,12> shown{};
 static INT_PTR CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l){
  if(msg==WM_INITDIALOG)SetWindowLongPtrW(h,DWLP_USER,l);
  auto d=reinterpret_cast<ScanEditor*>(GetWindowLongPtrW(h,DWLP_USER));
  if(!d)return FALSE;
  auto& v=d->owner;bool zh=v.zh;
  auto& o=*d->plan.orientation;
  auto set=[&](int id,double x){
   std::wostringstream s;s.imbue(std::locale::classic());s<<std::setprecision(7)<<x;
   d->raw.at(id-10)=x;d->shown.at(id-10)=s.str();
   SetDlgItemTextW(h,id,s.str().c_str());
  };
  auto read=[&](int id){
   wchar_t buf[80]{};
   if(GetWindowTextLengthW(GetDlgItem(h,id))>=80)throw std::invalid_argument("Input too long");
   GetDlgItemTextW(h,id,buf,80);
   if(d->shown.at(id-10)==buf)return d->raw.at(id-10);
   std::wistringstream s(buf);s.imbue(std::locale::classic());double x;
   if(!(s>>x)||!(s>>std::ws).eof()||!std::isfinite(x))throw std::invalid_argument("Invalid number");
   return x;
  };
  auto selection=[&](int id){return int(SendDlgItemMessageW(h,id,CB_GETCURSEL,0,0));};
  auto mode=[&]{
   for(int i=16;i<=18;++i)EnableWindow(GetDlgItem(h,i),selection(30)!=0);
   for(int i=46;i<=51;++i)EnableWindow(GetDlgItem(h,i),selection(30)!=0);
   EnableWindow(GetDlgItem(h,20),selection(30)!=1);
  };
  auto show=[&]{
   for(int i=0;i<3;++i){
    set(10+i,o.pivot[i]-(o.local?v.center[i]:0));set(13+i,o.start[i]);set(16+i,o.finish[i]);
   }
   set(19,o.offset0);set(20,o.offset1);set(21,d->plan.seconds);
   SendDlgItemMessageW(h,30,CB_SETCURSEL,o.start==o.finish?0:o.offset0==o.offset1?1:2,0);
   SendDlgItemMessageW(h,31,CB_SETCURSEL,o.local,0);mode();
  };
  try{
   if(msg==WM_INITDIALOG){
    SetWindowTextW(h,zh?L"斜向切片 · 幾何掃描":L"Oblique slice · geometry scan");
    auto u=[&](int x){return UI::Scale(x,GetDpiForWindow(h));};
    RECT r{0,0,u(468),u(427)},a{};GetWindowRect(v.win,&a);
    AdjustWindowRectExForDpi(&r,DWORD(GetWindowLongPtrW(h,GWL_STYLE)),FALSE,0,GetDpiForWindow(h));
    int width=r.right-r.left,height=r.bottom-r.top;
    SetWindowPos(h,nullptr,(a.left+a.right-width)/2,(a.top+a.bottom-height)/2,width,height,SWP_NOZORDER);
    d->font=CreateFontW(-u(14),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    auto add=[&](int id,LPCWSTR cls,LPCWSTR name,int x,int y,int size,int ht,DWORD style){
     HWND c=CreateWindowExW(0,cls,name,WS_CHILD|WS_VISIBLE|style,u(x),u(y),u(size),u(ht),h,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
     if(!c)throw std::runtime_error("control");
     SendMessageW(c,WM_SETFONT,WPARAM(d->font),0);UI::Native::ApplyControl(c);
    };
    for(int i=0;i<2;++i)add(30+i,L"COMBOBOX",L"",16+222*i,14,212,155,WS_TABSTOP|CBS_DROPDOWNLIST);
    for(auto t:{zh?L"平移":L"Translation",zh?L"旋轉":L"Rotation",zh?L"混合":L"Combined"})SendDlgItemMessageW(h,30,CB_ADDSTRING,0,LPARAM(t));
    for(auto t:{zh?L"世界座標":L"World",zh?L"局部 · 相對模型中心":L"Local · model centre"})SendDlgItemMessageW(h,31,CB_ADDSTRING,0,LPARAM(t));
    int row=0;
    for(auto t:{zh?L"中心 XYZ":L"Pivot XYZ",zh?L"起始角 °":L"Start °",zh?L"終止角 °":L"End °",zh?L"位移 起 / 迄":L"Offset from / to",zh?L"秒數":L"Seconds"}){
     int y=57+row*67-(row>0?30:0)-(row>3?30:0);
     add(-1,L"STATIC",t,16,y,116,27,SS_CENTERIMAGE);
     for(int j=0;j<(row<3?3:row==3?2:1);++j){
      int x=134+j*107;
      add(row==4?21:10+3*row+j,L"EDIT",L"",x,y,100,27,WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
      if(row==1||row==2)for(int k=0;k<2;k++)add(40+(row-1)*6+j*2+k,L"BUTTON",k?L"+5°":L"−5°",x+k*51,y+29,49,24,WS_TABSTOP);
     }
     ++row;
    }
    add(-1,L"STATIC",zh?L"右手系 X → Y → Z，沿當下法向量移動。":L"Right-handed X → Y → Z, offset along current normal.",16,311,435,48,0);
    add(32,L"BUTTON",zh?L"重設":L"Reset",16,371,102,34,WS_TABSTOP);
    add(IDOK,L"BUTTON",zh?L"套用":L"Apply",226,371,108,34,BS_DEFPUSHBUTTON|WS_TABSTOP);
    add(IDCANCEL,L"BUTTON",zh?L"取消":L"Cancel",343,371,108,34,WS_TABSTOP);
    show();return TRUE;
   }
   if(msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORDLG||msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLORLISTBOX){
    HDC dc=HDC(w);SetTextColor(dc,UI::Current::Text);SetBkColor(dc,UI::Current::Panel);SetDCBrushColor(dc,UI::Current::Panel);return INT_PTR(GetStockObject(DC_BRUSH));
   }
   if(msg==WM_COMMAND){
    int id=LOWORD(w);
    if(id==IDCANCEL){EndDialog(h,id);return TRUE;}
    if(id==30&&HIWORD(w)==CBN_SELCHANGE)mode();
    if(id==31&&HIWORD(w)==CBN_SELCHANGE){
     bool local=selection(31)==1;
     if(local!=o.local){
      P p{read(10),read(11),read(12)};
      for(int i=0;i<3;i++)set(10+i,p[i]+(local?-1:1)*v.center[i]);
      o.local=local;
     }
    }
    if(id==32){o=Oblique{v.center};d->plan.seconds=5;show();}
    if(id>=40&&id<52){int field=13+(id-40)/2;set(field,read(field)+(id%2?5:-5));}
    if(id==IDOK){
     for(int i=0;i<3;i++){
      o.pivot[i]=read(10+i)+(o.local?v.center[i]:0);
      o.start[i]=read(13+i);o.finish[i]=selection(30)?read(16+i):o.start[i];
     }
     o.offset0=read(19);o.offset1=selection(30)==1?o.offset0:read(20);
     d->plan.seconds=read(21);d->plan.first=d->plan.last=o.pivot;
     d->plan.check(v.model);EndDialog(h,id);return TRUE;
    }
   }
  }catch(...){
   if(msg==WM_INITDIALOG){EndDialog(h,-1);return TRUE;}
   SendDlgItemMessageW(h,31,CB_SETCURSEL,o.local,0);
   MessageBoxW(h,zh?L"請檢查數值、中心範圍、位移（模型對角長以內）及時間（0.1–3600 秒）。":L"Check numbers, pivot inside bounds, offset within diagonal and duration 0.1–3600 s.",L"Basic_S",MB_OK|MB_ICONWARNING);
  }
  return FALSE;
 }
};
void configureOblique(){
 pauseFields();
 ScanEditor d{*this,{}};
 if(scan&&scan->orientation)d.plan=*scan;
 else d.plan.orientation=Oblique{center,{0,20,0},{0,20,0},-.5*extent,.5*extent};
 struct alignas(4) Template{DLGTEMPLATE header;WORD menu,cls,title;} dlg{};
 dlg.header.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
 dlg.header.cx=264;dlg.header.cy=230;
 auto result=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&dlg.header,win,ScanEditor::proc,LPARAM(&d));
 if(d.font)DeleteObject(d.font);
 if(result<0)throw std::runtime_error("Scan dialog");
 if(result!=IDOK||!allowed(261))return;
 rememberScan(d.plan);
 active=2;hideCuts=false;solo=false;label(30,zh?L"單面":L"Solo");
 layout();scanFrame(0);context();
}
