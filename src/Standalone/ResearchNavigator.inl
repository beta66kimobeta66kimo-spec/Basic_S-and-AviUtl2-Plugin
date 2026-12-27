// SPDX-License-Identifier: GPL-3.0-only
// Included inside the standalone shell. No user document is owned here.
namespace ResearchNav {
struct Route {
    const wchar_t *id,*parent,*space,*zh,*en,*input,*inputEn,*steps,*stepsEn,*output,*outputEn,
        *limit,*limitEn,*status,*check,*since,*review,*implementation,*requiresZh,*requiresEn,*doc,*next,*principle,*principleEn,*issue,*issueEn;
    int command;
};
constexpr Route routes[]{
#include "ResearchRoutes.inl"
};
constexpr int count=int(std::size(routes));
const wchar_t* states[]={L"Available",L"Experimental",L"In Development",L"Planned",L"Known Issue",L"Partial",L"Paused"};
const wchar_t* labels[]={L"已驗收",L"實驗中",L"開發中",L"規劃中",L"已知問題",L"部分完成",L"暫停開發"};
const wchar_t* groups[]={L"Data",L"Modeling",L"Statistics",L"Visualization",L"Dashboard",L"Workflow",L"Mind Map",L"Future"};
const wchar_t* categories[]={L"資料",L"數學建模",L"統計",L"視覺化",L"儀表板",L"工作流程",L"心智圖",L"未來規劃"};
int indexOf(const wchar_t* id){for(int i=0;i<count;++i)if(!wcscmp(routes[i].id,id))return i;return -1;}
int status(const Route& r){for(int i=0;i<7;i++)if(!wcscmp(states[i],r.status))return i;return 4;}
bool allowed(const Route& r){
    return ((r.command>=IdShellData&&r.command<=IdShellModel)||r.command==IdModelMenu||r.command==IdModelLibrary||r.command==IdModelStudio||r.command==IdCompareFit||r.command==IdExploreFit||r.command==AIStart)&&(status(r)<2||status(r)==5)&&
        (!wcscmp(r.review,L"i6ModelRoutes")||!wcscmp(r.review,L"i6StudyGraph")||!wcscmp(r.review,L"i6StudyQueue")||!wcscmp(r.review,L"i7LocalReview"));
}
HWND prior{};
int entry{};
// Per-window UI diagnostics. No dataset, search strings or user paths recorded.
struct Metrics {
    unsigned layouts{},paints{};
    double layoutMs{},paintMs{};
    bool enabled{};
    void reset(){
        *this={};
        wchar_t flag[2]{};
        enabled=GetEnvironmentVariableW(L"BASICS_NAV_TRACE",flag,2)==1&&flag[0]==L'1';
    }
    void publish(){
        if(!enabled)return;
        SetPropW(nav,L"BasicS.Nav.Layouts",(HANDLE)(UINT_PTR)layouts);
        SetPropW(nav,L"BasicS.Nav.Paints",(HANDLE)(UINT_PTR)paints);
        SetPropW(nav,L"BasicS.Nav.LayoutUs",(HANDLE)(UINT_PTR)(layoutMs*1000));
        SetPropW(nav,L"BasicS.Nav.PaintUs",(HANDLE)(UINT_PTR)(paintMs*1000));
    }
} metrics;
struct Scope {
    bool paint;
    std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
    ~Scope(){
        if(!metrics.enabled)return;
        const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        if(paint){metrics.paints++;metrics.paintMs+=elapsed;}
        else{metrics.layouts++;metrics.layoutMs+=elapsed;}
        metrics.publish();
    }
};
std::vector<HWND> covered;
int mode{},section[count]{},origin{},selection{},zoom=100,dx{},dy{};
bool dragging{},expanded[8]{true,false,false,false,false,false,false,false},advanced{};
POINT last{};
RECT area{},boxes[count]{};
bool zh(){return GetUILanguage()==UILanguage::TraditionalChinese;}
int dpi(int v){return MulDiv(v,GetDpiForWindow(nav),96);}
HWND control(int id){return GetDlgItem(nav,id);}
RECT side{},rows[count]{},headers[8]{};
int scroll{},maxScroll{},lastSelection=-2;
DWORD pulse{};
bool flow{},filtering{};
int contentHeight{};
int groupOf(int i){
    for(int k=0;k<8;k++)if(!wcscmp(routes[i].space,groups[k]))return k;
    return -1;
}
void layout(){
    Scope timer{false};
    RECT r{};GetClientRect(nav,&r);
    int m=dpi(10),h=dpi(32),right=r.right-m,left=(std::min)(dpi(234),right/4);
    int split=right-(std::min)(dpi(318),right*30/100);
    side={m,3*m+3*h,left-m,r.bottom-m};
    area={left,2*m+h,split-m,r.bottom-m};
    int tab=(split-2*m-dpi(140))/3;
    for(int i=0;i<3;i++)MoveWindow(control(17+i),m+i*tab,m,tab-m/2,h,TRUE);
    MoveWindow(control(13),m+3*tab,m,split-3*m-3*tab,h,TRUE);
    MoveWindow(control(10),split,m,right-split-h-m,h,TRUE);
    MoveWindow(control(20),right-h,m,h,h,TRUE);
    for(int i=0;i<2;i++)MoveWindow(control(11+i),m,area.top+i*h,left-2*m,dpi(320),TRUE);
    int w=right-split;
    MoveWindow(control(14),split,area.top,w,(std::max)(1,int(area.bottom-area.top)-3*(h+m)),TRUE);
    MoveWindow(control(21),split,area.bottom-3*h-2*m,w/2-m/2,h,TRUE);
    MoveWindow(control(22),split+w/2,area.bottom-3*h-2*m,w/2,h,TRUE);
    MoveWindow(control(15),split,area.bottom-2*h-m,w,h,TRUE);
    MoveWindow(control(16),split,area.bottom-h,w,h,TRUE);
}
void refresh(bool reset){
    if(reset){dx=dy=scroll=0;selection=-1;}
    wchar_t filter[180]{};GetWindowTextW(control(10),filter,180);
    int category=int(SendMessageW(control(11),CB_GETCURSEL,0,0))-1;
    int st=int(SendMessageW(control(12),CB_GETCURSEL,0,0))-1;
    bool filtered=*filter||category>=0||st>=0;
    filtering=filtered;
    bool match[count]{};
    int first=-1;
    for(int i=0;i<count;i++){
        auto& r=routes[i];
        if((category>=0&&category!=groupOf(i))||(st>=0&&st!=status(r)))continue;
        if(*filter){
            std::wstring all=std::wstring(r.zh)+L" "+r.en+L" "+r.steps+L" "+r.stepsEn+L" "+r.id;
            if(FindStringOrdinal(FIND_FROMSTART,all.c_str(),-1,filter,-1,TRUE)<0)continue;
        }
        match[i]=true;if(first<0)first=i;
    }
    if(selection<0||!match[selection])selection=first;
    flow=!mode&&!filtered&&selection>=0&&groupOf(selection)<5;
    std::fill_n(rows,count,RECT{});std::fill_n(headers,8,RECT{});
    int h=std::clamp(int(side.bottom-side.top)/12,dpi(25),dpi(34)),y=side.top-scroll;
    for(int k:{0,2,1,3,4,5,6,7}){
        int total=0;
        for(int i=0;i<count;i++)if(match[i]&&groupOf(i)==k)++total;
        if(!total)continue;
        headers[k]={side.left,y,side.right,y+h};y+=h;
        if(expanded[k]||filtered)for(int i=0;i<count;i++)if(match[i]&&groupOf(i)==k){
            rows[i]={side.left+dpi(12),y,side.right,y+h};y+=h;
        }
    }
    maxScroll=(std::max)(0,int(y+scroll-side.bottom));
    if(scroll>maxScroll){scroll=maxScroll;refresh(false);return;}
    int gap=dpi(10),width=MulDiv(dpi(185),zoom,100),height=MulDiv(dpi(62),zoom,100);
    int cols=(std::max)(1,int(area.right-area.left-gap)/(width+gap)),row=0;
    std::fill_n(boxes,count,RECT{});std::fill_n(section,count,-1);
    if(flow){
        int ids[]={indexOf(L"import"),indexOf(L"clean"),indexOf(L"describe"),indexOf(L"math"),indexOf(L"plot"),indexOf(L"dashboard"),indexOf(L"export")};
        int slot[]={1,3,2,4,5};
        if(selection!=ids[0]&&selection!=ids[6])ids[slot[groupOf(selection)]]=selection;
        int lane[]={0,0,-1,1,0,-1,1},level[]={0,1,2,2,3,4,4};
        int mid=(area.right+area.left)/2+dx;
        int pitch=MulDiv((std::max)(dpi(66),int(area.bottom-area.top-dpi(32))/5),zoom,100);
        width=(std::min)(width,MulDiv(int(area.right-area.left-3*gap)/2,zoom,100));
        height=(std::min)(height,pitch-MulDiv(dpi(18),zoom,100));
        for(int j=0;j<7;j++){
            int x=mid+lane[j]*(width+gap)/2-width/2,t=area.top+dpi(26)+dy+level[j]*pitch+(pitch-height)/2;
            boxes[ids[j]]={x,t,x+width,t+height};
        }
    }else for(int k=0;k<(mode==2?7:8);k++){
        int n=0;
        for(int i=0;i<count;i++)if(match[i]&&(mode==2?status(routes[i]):groupOf(i))==k){
            if(!n){row+=dpi(26);section[i]=k;}
            int x=area.left+gap+dx+n%cols*(width+gap),t=area.top+gap+dy+row+n/cols*(height+gap);
            boxes[i]={x,t,x+width,t+height};++n;
        }
        row+=((n+cols-1)/cols)*(height+gap);
    }
    contentHeight=flow?0:(std::max)(0,row+2*gap-int(area.bottom-area.top));
    if(!flow&&dy < -contentHeight){dy=-contentHeight;refresh(false);return;}
    if(lastSelection==selection){InvalidateRect(nav,nullptr,FALSE);return;}
    lastSelection=selection;
    KillTimer(nav,1);pulse=0;
    if(Workflow::WorkspaceUI::Native::MotionPreference()==Standalone::UIMotion::Preference::Normal){
        pulse=GetTickCount();SetTimer(nav,1,16,nullptr);
    }
    std::wstring info;
    if(selection>=0){
        auto& r=routes[selection];bool tw=zh();
        info=std::wstring(tw?r.zh:r.en)+L"\r\n"+(tw?labels[status(r)]:r.status)+L"\r\n"+
            (tw?L"\r\n條件 · ":L"\r\nRequires · ")+(tw?r.requiresZh:r.requiresEn)+
            (*r.principle?std::wstring(L"\r\n")+(tw?r.principle:r.principleEn):L"")+
            L"\r\n\r\n"+(tw?r.steps:r.stepsEn)+(tw?L"\r\n\r\n輸入 · ":L"\r\n\r\nInput · ")+(tw?r.input:r.inputEn)+
            (tw?L"\r\n輸出 · ":L"\r\nOutput · ")+(tw?r.output:r.outputEn)+
            (tw?L"\r\n\r\n限制 · ":L"\r\n\r\nLimits · ")+(tw?r.limit:r.limitEn)+
            (*r.issue?std::wstring(tw?L"\r\n已知問題 · ":L"\r\nKnown issue · ")+(tw?r.issue:r.issueEn):L"")+
            (tw?L"\r\n\r\n相關功能 · ":L"\r\n\r\nRelated · ")+(tw?routes[indexOf(r.next)].zh:routes[indexOf(r.next)].en);
        if(advanced)info+=std::wstring(L"\r\n\r\n")+r.review+L"\r\n"+r.implementation+L" / "+r.check+L"\r\n"+r.doc;
    }
    SetWindowTextW(control(14),info.c_str());
    EnableWindow(control(15),selection>=0&&allowed(routes[selection]));
    EnableWindow(control(16),origin!=0);
    InvalidateRect(nav,nullptr,FALSE);
}
void draw(){
    Scope timer{true};
    PAINTSTRUCT ps{};auto out=BeginPaint(nav,&ps);RECT r{};GetClientRect(nav,&r);
    const RECT dirty=ps.rcPaint;
    const int width=dirty.right-dirty.left,height=dirty.bottom-dirty.top;
    if(width<=0||height<=0){EndPaint(nav,&ps);return;}
    auto dc=CreateCompatibleDC(out);auto bmp=CreateCompatibleBitmap(out,width,height);
    if(!dc||!bmp){if(dc)DeleteDC(dc);if(bmp)DeleteObject(bmp);EndPaint(nav,&ps);return;}
    auto original=SelectObject(dc,bmp);SetViewportOrgEx(dc,-dirty.left,-dirty.top,nullptr);
    auto brush=(HBRUSH)GetStockObject(DC_BRUSH);SetDCBrushColor(dc,Background);FillRect(dc,&r,brush);
    IntersectClipRect(dc,ps.rcPaint.left,ps.rcPaint.top,ps.rcPaint.right,ps.rcPaint.bottom);
    SetDCBrushColor(dc,Panel);FillRect(dc,&area,brush);
    auto oldFont=SelectObject(dc,(HFONT)SendMessageW(control(10),WM_GETFONT,0,0));SetBkMode(dc,TRANSPARENT);
    auto pen=SelectObject(dc,GetStockObject(DC_PEN));
    auto label=[&](RECT a,const std::wstring& txt,bool active){
        if(active){SetDCBrushColor(dc,Selected);FillRect(dc,&a,brush);}
        a.left+=dpi(6);SetTextColor(dc,active?Accent:Text);
        DrawTextW(dc,txt.c_str(),-1,&a,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
    };
    int saved=SaveDC(dc);IntersectClipRect(dc,side.left,side.top,side.right,side.bottom);
    for(int k=0;k<8;k++)if(!IsRectEmpty(&headers[k]))
        label(headers[k],std::wstring(filtering?L"•   ":expanded[k]?L"−   ":L"+   ")+(zh()?categories[k]:groups[k]),false);
    for(int i=0;i<count;i++)if(!IsRectEmpty(&rows[i]))label(rows[i],zh()?routes[i].zh:routes[i].en,i==selection);
    if(maxScroll){
        int length=side.bottom-side.top;
        int pos=side.top+MulDiv(length,scroll,length+maxScroll);
        RECT track{side.right-dpi(3),pos,side.right,pos+MulDiv(length,length,length+maxScroll)};
        SetDCBrushColor(dc,SecondaryText);FillRect(dc,&track,brush);
    }
    RestoreDC(dc,saved);
    IntersectClipRect(dc,area.left,area.top,area.right,area.bottom);
    if(flow){
        int step=(std::max)(8,dpi(20));
        for(int x=area.left+step/2;x<area.right;x+=step)if(x>=dirty.left&&x<dirty.right)
            for(int y=area.top+step/2;y<area.bottom;y+=step)if(y>=dirty.top&&y<dirty.bottom)SetPixelV(dc,x,y,Border);
        RECT title=area;title.bottom=title.top+dpi(26);
        label(title,zh()?L"建議操作路徑  ·  非執行歷史":L"Suggested paths  ·  not execution history",false);
        for(int i=0;i<count;i++)if(!IsRectEmpty(&boxes[i])){
            auto a=boxes[i];int next=INT_MAX;
            for(auto b:boxes)if(b.top>a.bottom)next=(std::min)(next,int(b.top));
            for(int j=0;j<count;j++)if(boxes[j].top==next){
                auto b=boxes[j];int m=(a.bottom+b.top)/2;
                POINT p[]={{(a.left+a.right)/2,a.bottom},{(a.left+a.right)/2,m},{(b.left+b.right)/2,m},{(b.left+b.right)/2,b.top}};
                bool on=i==selection||j==selection;
                HPEN edge=CreatePen(on?PS_SOLID:PS_DASH,on?dpi(2):1,on?Accent:SecondaryText);
                auto old=SelectObject(dc,edge);PolyBezier(dc,p,4);SelectObject(dc,old);DeleteObject(edge);
            }
        }
    }
    for(int i=0;i<count;i++)if(!IsRectEmpty(&boxes[i])){
        if(section[i]>=0){
            int k=section[i];RECT title=boxes[i];title.bottom=title.top;title.top-=dpi(26);title.right=area.right;
            label(title,mode==2?(zh()?labels[k]:states[k]):(zh()?categories[k]:groups[k]),false);
        }
    }
    for(int i=0;i<count;i++)if(!IsRectEmpty(&boxes[i])){
        auto& f=routes[i];RECT a=boxes[i];
        bool active=i==selection,linked=selection>=0&&(indexOf(routes[selection].next)==i||indexOf(f.parent)==selection);
        if(active){
            RECT glow=a;int spread=dpi(3)+(pulse?dpi(5)*int(280-(std::min)(280UL,GetTickCount()-DWORD(pulse)))/280:0);
            InflateRect(&glow,spread,spread);
            Workflow::WorkspaceUI::Native::DrawRoundedSurface(dc,glow,GetDpiForWindow(nav),Selected,Selected);
        }
        Workflow::WorkspaceUI::Native::DrawRoundedSurface(dc,a,GetDpiForWindow(nav),active?Selected:ControlBackground,active||linked?Accent:Border);
        InflateRect(&a,-dpi(8),0);auto halfway=(a.top+a.bottom)/2;
        if(a.right-a.left>dpi(139)){
            using Workflow::WorkspaceUI::Native::LineIcon;
            const LineIcon icons[]={LineIcon::Data,LineIcon::Model,LineIcon::Chart,LineIcon::Analysis,LineIcon::Dashboard,LineIcon::Workflow,LineIcon::MindMap,LineIcon::Presentation};
            RECT glyph{a.left,halfway-dpi(9),a.left+dpi(18),halfway+dpi(9)};
            Workflow::WorkspaceUI::Native::DrawLineIcon(dc,glyph,icons[groupOf(i)],active?Accent:SecondaryText);
            a.left+=dpi(24);
        }
        RECT top=a;top.bottom=halfway;
        auto line=[&](RECT box,const wchar_t* s){DrawTextW(dc,s,-1,&box,DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);};
        SetTextColor(dc,Text);
        std::wstring name=zh()?f.zh:f.en;
        if(!allowed(f)){
            HPEN dash=CreatePen(PS_DASH,1,SecondaryText);
            auto prev=SelectObject(dc,dash);MoveToEx(dc,a.left,halfway,nullptr);LineTo(dc,a.right,halfway);
            SelectObject(dc,prev);DeleteObject(dash);
        }
        line(top,name.c_str());a.top=halfway;
        COLORREF colors[]={RGB(46,161,98),RGB(215,155,40),RGB(65,132,212),SecondaryText,Error,SecondaryText,SecondaryText};
        int k=status(f);SetTextColor(dc,colors[k]);const wchar_t* marks[]={L"✓",L"◆",L"◐",L"○",L"!",L"◑",L"‖"};line(a,marks[k]);a.left+=dpi(18);SetTextColor(dc,SecondaryText);line(a,zh()?labels[k]:states[k]);
    }
    if(selection<0){SetTextColor(dc,Text);DrawTextW(dc,zh()?L"無符合項目":L"No matching routes",-1,&area,DT_CENTER|DT_VCENTER|DT_SINGLELINE);}
    BitBlt(out,dirty.left,dirty.top,width,height,dc,dirty.left,dirty.top,SRCCOPY);
    SelectObject(dc,oldFont);SelectObject(dc,pen);SelectObject(dc,original);DeleteObject(bmp);DeleteDC(dc);EndPaint(nav,&ps);
}
int current(){return flowPage?IdShellWorkflow:Scientific3D::ModelPage()?IdModelStudio:Scientific3D::Mounted()?Scientific3D::MenuId:g_boardMode?IdShellDashboard:g_statsMode?IdShellStatistics:g_dataMode?
    (IsWindowVisible(GetDlgItem(g_dataWorkspace,491))?IdShellModel:IdShellData):IdShellVisualization;}
// Keep workspace instances and their bindings alive. Invalidate only after the
// sibling batch, not once per covered edit, combo, or chart pane.
void showCovered(bool show){
    for(auto child:covered)if(IsWindow(child)&&GetParent(child)==g_app.window){
        const auto flags=SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOREDRAW;
        SetWindowPos(child,nullptr,0,0,0,0,flags|(show?SWP_SHOWWINDOW:SWP_HIDEWINDOW));
    }
}
void dismiss(){
    if(!nav)return;
    auto focus=prior;DestroyWindow(nav);
    showCovered(true);
    covered.clear();
    RECT bounds{};GetClientRect(g_app.window,&bounds);
    LayoutControls(bounds.right,bounds.bottom);
    RedrawWindow(g_app.window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_NOERASE);
    if(IsWindow(focus)&&IsWindowVisible(focus)&&IsWindowEnabled(focus))SetFocus(focus);
}
void updateMotion(){
    using P=Standalone::UIMotion::Preference;
    auto m=Workflow::WorkspaceUI::Native::MotionPreference();
    SetWindowTextW(control(22),m==P::Normal?(zh()?L"動態 · 標準":L"Motion · full"):m==P::Reduced?(zh()?L"動態 · 減少":L"Reduced"):(zh()?L"動態 · 關閉":L"Motion off"));
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_CREATE:{
        nav=w;metrics.reset();bool tw=zh();dragging=false;
        auto add=[&](int id,LPCWSTR cls,LPCWSTR text,DWORD style){
            HWND child=CreateWindowExW(0,cls,text,WS_TABSTOP|WS_CHILD|WS_VISIBLE|style,0,0,1,1,w,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);
            SendMessageW(child,WM_SETFONT,SendMessageW(researchHelp,WM_GETFONT,0,0),0);return child;
        };
        lastSelection=-2;advanced=false;
        add(17,L"BUTTON",tw?L"研究流程":L"Research flow",BS_OWNERDRAW);
        add(18,L"BUTTON",tw?L"功能架構":L"Features",BS_OWNERDRAW);
        add(19,L"BUTTON",tw?L"版本進度":L"Progress",BS_OWNERDRAW);
        add(20,L"BUTTON",L"×",BS_OWNERDRAW);
        add(21,L"BUTTON",tw?L"進階資訊":L"Details",BS_OWNERDRAW);
        add(22,L"BUTTON",L"",BS_OWNERDRAW);
        updateMotion();
        auto search=add(10,L"EDIT",L"",ES_AUTOHSCROLL|WS_BORDER);
        SendMessageW(search,EM_SETCUEBANNER,1,(LPARAM)(tw?L"搜尋研究功能  Ctrl+K":L"Search features  Ctrl+K"));
        auto group=add(11,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL);
        auto state=add(12,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL);
        for(auto c:{group,state}){
            SendMessageW(c,CB_ADDSTRING,0,(LPARAM)(c==group?(tw?L"所有工作區":L"All workspaces"):(tw?L"所有狀態":L"All states")));
            for(int i=0;i<(c==group?8:7);++i)SendMessageW(c,CB_ADDSTRING,0,(LPARAM)(c==group?(tw?categories[i]:groups[i]):(tw?labels[i]:states[i])));
            SendMessageW(c,CB_SETCURSEL,0,0);
        }
        add(13,L"BUTTON",tw?L"重設視圖":L"Reset view",BS_OWNERDRAW);
        add(14,L"EDIT",L"",ES_MULTILINE|ES_READONLY|WS_VSCROLL);
        add(15,L"BUTTON",tw?L"前往工作區":L"Go to workspace",BS_OWNERDRAW);
        add(16,L"BUTTON",tw?L"返回原工作區":L"Return to origin",BS_OWNERDRAW);
        return 0;}
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:draw();return 0;
    case WM_DRAWITEM:{
        auto item=*reinterpret_cast<DRAWITEMSTRUCT*>(lp);
        DrawOwnerButton(item);
        if(item.CtlID==17u+mode||(item.CtlID==21&&advanced)){
            RECT bar=item.rcItem;bar.top=bar.bottom-dpi(3);SetDCBrushColor(item.hDC,Accent);
            FillRect(item.hDC,&bar,(HBRUSH)GetStockObject(DC_BRUSH));
        }
        return TRUE;}
    case WM_TIMER:
        if(GetTickCount()-DWORD(pulse)>=280){KillTimer(w,1);pulse=0;}
        if(selection>=0){RECT dirty=boxes[selection];InflateRect(&dirty,dpi(9),dpi(9));InvalidateRect(w,&dirty,FALSE);}
        return 0;
    case WM_CTLCOLOREDIT:case WM_CTLCOLORSTATIC:case WM_CTLCOLORLISTBOX:
        SetTextColor((HDC)wp,Text);SetBkColor((HDC)wp,Input);SetDCBrushColor((HDC)wp,Input);return (LRESULT)GetStockObject(DC_BRUSH);
    case WM_GETMINMAXINFO:((MINMAXINFO*)lp)->ptMinTrackSize={MulDiv(610,GetDpiForWindow(w),96),MulDiv(400,GetDpiForWindow(w),96)};return 0;
    case WM_SIZE:if(wp!=SIZE_MINIMIZED&&control(16)){layout();refresh(false);}return 0;
    case WM_MOUSEWHEEL:{
        POINT pt{short(LOWORD(lp)),short(HIWORD(lp))};ScreenToClient(w,&pt);
        int sign=short(HIWORD(wp))>0?1:-1;
        if(PtInRect(&side,pt))scroll=std::clamp(scroll-sign*dpi(70),0,maxScroll);
        else if(!flow&&!(LOWORD(wp)&MK_CONTROL))dy=(std::min)(0,dy+sign*dpi(80));
        else zoom=std::clamp(zoom+sign*10,80,180);
        refresh(false);return 0;}
    case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:{
        last={short(LOWORD(lp)),short(HIWORD(lp))};
        if(PtInRect(&side,last)){
            for(int k=0;k<8;k++)if(PtInRect(&headers[k],last)&&!filtering){expanded[k]=!expanded[k];refresh(false);return 0;}
            for(int i=0;i<count;i++)if(PtInRect(&rows[i],last)){selection=i;dx=dy=0;refresh(false);
                if(!flow){dy=-std::clamp(int(boxes[i].top-area.top)-dpi(40),0,contentHeight);refresh(false);}
                return 0;}
        }
        if(!PtInRect(&area,last))break;
        for(int i=0;i<count;++i)if(PtInRect(&boxes[i],last)){
            selection=i;expanded[groupOf(i)]=true;break;
        }
        SetCapture(w);dragging=true;refresh(false);return 0;}
    case WM_MOUSEMOVE:if(dragging){
        POINT p{short(LOWORD(lp)),short(HIWORD(lp))};dx+=p.x-last.x;dy+=p.y-last.y;last=p;refresh(false);}return 0;
    case WM_LBUTTONUP:if(GetCapture()==w)ReleaseCapture();return 0;
    case WM_CAPTURECHANGED:dragging=false;return 0;
    case WM_COMMAND:{
        int id=LOWORD(wp);
        if(id==IDCANCEL){dismiss();return 0;}
        if(!control(16))break;
        if((id==10&&HIWORD(wp)==EN_CHANGE)||((id==11||id==12)&&HIWORD(wp)==CBN_SELCHANGE)){refresh(true);return 0;}
        if(id>=17&&id<=19){mode=id-17;dx=dy=0;lastSelection=-2;refresh(false);InvalidateRect(w,nullptr,FALSE);
            for(int b=17;b<=19;b++)InvalidateRect(control(b),nullptr,FALSE);return 0;}
        if(id==20){dismiss();return 0;}
        if(id==21){advanced=!advanced;lastSelection=-2;refresh(false);InvalidateRect(control(21),nullptr,FALSE);return 0;}
        if(id==22){
            using P=Standalone::UIMotion::Preference;
            auto& m=Workflow::WorkspaceUI::Native::motion;
            m=m==P::Normal?P::Reduced:m==P::Reduced?P::Disabled:P::Normal;
            KillTimer(w,1);pulse=0;updateMotion();InvalidateRect(w,nullptr,FALSE);return 0;}
        if(id==13){zoom=100;dx=dy=0;refresh(false);return 0;}
        if(id==15||id==16){
            int cmd=id==16?origin:selection>=0&&allowed(routes[selection])?routes[selection].command:0;
            if((cmd<IdShellData||cmd>IdShellModel)&&cmd!=Scientific3D::MenuId&&cmd!=IdModelMenu&&cmd!=IdModelLibrary&&cmd!=IdModelStudio&&cmd!=IdCompareFit&&cmd!=IdExploreFit&&cmd!=AIStart)return 0;
            if(id==16)origin=0;else if(!origin)origin=entry;
            dismiss();PostMessageW(g_app.window,WM_COMMAND,cmd,0);return 0;
        }
        break;}
    case WM_CLOSE:dismiss();return 0;
    case WM_DESTROY:
        if(metrics.enabled)for(auto key:{L"BasicS.Nav.Layouts",L"BasicS.Nav.Paints",L"BasicS.Nav.LayoutUs",L"BasicS.Nav.PaintUs"})RemovePropW(w,key);
        KillTimer(w,1);nav=nullptr;return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
void open(HWND parent){
    if(nav){dismiss();return;}
    entry=current();prior=GetFocus();WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.style=CS_DBLCLKS;wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    wc.lpszClassName=L"BasicS.ResearchNavigator";wc.hInstance=GetModuleHandleW(nullptr);RegisterClassW(&wc);
    RECT r{};GetClientRect(parent,&r);
    int top=LayoutShellModes(r.right);
    auto win=CreateWindowExW(WS_EX_CONTROLPARENT,wc.lpszClassName,zh()?L"研究導覽":L"Research Navigator",
        WS_CHILD|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,0,top,r.right,r.bottom-top,parent,nullptr,wc.hInstance,nullptr);
    if(win)SetWindowPos(win,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
    if(win){
        covered.clear();
        for(HWND child=GetWindow(parent,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT))
            if(!IsShellModeControl(child)&&Workflow::HasExplicitVisibleStyle(child))covered.push_back(child);
        showCovered(false);
        ShowWindow(win,SW_SHOW);SetFocus(control(10));
    }
}
bool handle(MSG& msg,HWND main){
    if(nav&&(msg.hwnd==nav||IsChild(nav,msg.hwnd))){
        if(msg.message==WM_KEYDOWN&&(msg.wParam==VK_ESCAPE||msg.wParam==VK_F1)){
            if(!(msg.lParam&(1LL<<30)))dismiss();
            return true;
        }
        if(msg.message==WM_KEYDOWN&&msg.wParam=='K'&&(GetKeyState(VK_CONTROL)&0x8000)){SetFocus(control(10));return true;}
        if(msg.message==WM_KEYDOWN&&(msg.wParam==VK_NEXT||msg.wParam==VK_PRIOR)&&msg.hwnd!=control(14)){
            scroll=std::clamp(scroll+(msg.wParam==VK_NEXT?1:-1)*dpi(155),0,maxScroll);refresh(false);return true;
        }
        if(!IsDialogMessageW(nav,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
        return true;
    }
    if(msg.message==WM_KEYDOWN&&msg.wParam==VK_F1&&!(msg.lParam&(1LL<<30))&&IsWindowEnabled(main)&&
       (msg.hwnd==main||IsChild(main,msg.hwnd))){open(main);return true;}
    return false;
}
}
