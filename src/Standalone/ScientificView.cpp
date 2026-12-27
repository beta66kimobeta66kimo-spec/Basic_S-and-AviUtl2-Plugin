// SPDX-License-Identifier: GPL-3.0-only
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Standalone/ScientificView.h"
#include "Standalone/ScientificRegion.h"
#include "Standalone/ScientificFunctions.h"
#include "Standalone/ScientificResults.h"
#include "DatasetInspection.h"
#include "Standalone/ScientificFit.h"
#include "Standalone/ScientificRenderer.h"
#include "Application/DatasetRegistry.h"
#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/ScientificLibrary.h"
#include <chrono>
#include <future>
#include <iomanip>
#include <sstream>
#include <charconv>
#include <fstream>

namespace Scientific3D {
bool SupportsDataset(const Application::DatasetRecord& record){
    const auto& f=record.analysis.Fields();
    return f.empty()||(f.size()>6&&f[0]=="H1"&&(f[2]=="pca.cov"||f[2]=="pca.cor"));
}
namespace {
namespace UI=Workflow::WorkspaceUI;
using Clock=std::chrono::steady_clock;
std::wstring Wide(const std::string& s){
    int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,nullptr,0);
    if(!n)return L"?";
    std::wstring w(n,0);
    MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,w.data(),n);
    w.pop_back();return w;
}

const Scene& DefaultSurface(){static const Scene mesh=Surface();return mesh;}
// One embedded page per editor thread, retained only for the same document revision.
thread_local HWND shell{};
struct View {
    const Application::DatasetRegistry& registry;
    bool zh;
    HWND win{},canvas{},panel{};
    static bool side(int id){return (id>=9&&id<=22)||id==24||id==26||id==27||id==28||(id>=50&&id<=52)||id==61;}
    static LRESULT CALLBACK forward(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){
        if(m==WM_VSCROLL||m==WM_MOUSEWHEEL){
            SCROLLINFO si{sizeof(si),SIF_ALL};GetScrollInfo(h,SB_VERT,&si);
            int pos=si.nPos,step=MulDiv(38,GetDpiForWindow(h),96);
            if(m==WM_MOUSEWHEEL)pos-=GET_WHEEL_DELTA_WPARAM(w)*step/WHEEL_DELTA;
            else switch(LOWORD(w)){
                case SB_LINEUP:pos-=step;break;
                case SB_LINEDOWN:pos+=step;break;
                case SB_PAGEUP:pos-=si.nPage;break;
                case SB_PAGEDOWN:pos+=si.nPage;break;
                case SB_THUMBPOSITION:case SB_THUMBTRACK:pos=si.nTrackPos;break;
            }
            int old=si.nPos;
            si.fMask=SIF_POS;si.nPos=pos;SetScrollInfo(h,SB_VERT,&si,TRUE);
            int amount=old-GetScrollPos(h,SB_VERT);
            if(amount){
                for(HWND c=GetWindow(h,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)){
                    RECT r{};GetWindowRect(c,&r);MapWindowPoints(nullptr,h,(POINT*)&r,2);
                    SetWindowPos(c,nullptr,r.left,r.top+amount,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
                }
                InvalidateRect(h,nullptr,TRUE);
            }
            return 0;
        }
        if(m==WM_COMMAND||(m>=WM_CTLCOLORMSGBOX&&m<=WM_CTLCOLORSTATIC))
            return SendMessageW(GetParent(h),m,w,l);
        return DefSubclassProc(h,m,w,l);
    }
    bool closing=false;
    void close(){
        if(closing)return;
        closing=true;++serial;cancel.request_stop();KillTimer(win,1);
        PostMessageW(GetParent(win),WM_COMMAND,FinishView,0);
    }
    HFONT font{};
    Settings preset;
    Camera camera=preset.camera;
    bool apply=false;
    Scene scene=DefaultSurface();
    uint64_t generation=1;
    RenderSession renderer;
    POINT last{};
    int drag{};
    int layoutWidth{},layoutHeight{},layoutDpi{};
    std::vector<Application::DatasetId> ids=registry.OrderedIds();
    std::vector<std::string> columns;
    std::stop_source cancel;
    std::shared_ptr<std::atomic<unsigned>> progress;
    std::future<Scene> job;

    uint64_t serial{};
    Clock::time_point previous{};
    std::ofstream trace;
    void sample(const char* event,Clock::time_point begin,Timings p={}){
        if(!trace.is_open())return;
        trace<<event<<','<<layoutWidth<<','<<layoutHeight<<','<<layoutDpi<<','
            <<std::chrono::duration<double,std::milli>(Clock::now()-begin).count()<<','
            <<p.resizeChain<<','<<p.target<<','<<p.depth<<','<<p.projection<<','
            <<p.buffers<<','<<p.submit<<','<<p.present<<'\n';
    }
    bool busy()const{return job.valid();}
    int dip(int n)const{return UI::Scale(n,GetDpiForWindow(win));}
    HWND item(int id)const{return GetDlgItem(side(id)?panel:win,id);}
    int selection(int id)const{return int(SendMessageW(item(id),CB_GETCURSEL,0,0));}
    void label(int id,const std::wstring& s){SetWindowTextW(item(id),s.c_str());}
    void redraw(){InvalidateRect(canvas,nullptr,FALSE);}
    void reset(){camera=Camera{};redraw();}
    std::wstring read(int id)const{
        wchar_t text[128]{};
        if(GetWindowTextLengthW(item(id))>=127)throw std::invalid_argument("length");
        GetWindowTextW(item(id),text,128);return text;
    }
    static std::wstring number(double x,int digits=6){
        std::wostringstream out;out.imbue(std::locale::classic());
        out<<std::setprecision(digits)<<x;return out.str();
    }
    static double parse(const std::wstring& text){
        std::string str;
        for(auto ch:text){
            if(ch>127)throw std::invalid_argument("number");
            str.push_back(static_cast<char>(ch));
        }
        auto first=str.data(),last=first+str.size();
        double value{};
        auto result=std::from_chars(first,last,value);
        if(result.ec!=std::errc{}||result.ptr!=last||!std::isfinite(value))throw std::invalid_argument("range");
        return value;
    }
    Settings settings()const{
        Settings cfg;
        cfg.camera=camera;
        cfg.camera.ortho=selection(17)==1;
        cfg.camera.axes=IsDlgButtonChecked(panel,18)==BST_CHECKED;
        cfg.camera.grid=IsDlgButtonChecked(panel,19)==BST_CHECKED;
        cfg.equal=IsDlgButtonChecked(win,42)==BST_CHECKED;
        for(int k=0;k<3;k++){
            int i=30+4*k;
            auto& a=cfg.axes[k];
            a.log=IsDlgButtonChecked(win,i)==BST_CHECKED;
            auto lo=read(i+1),hi=read(i+2);
            if(!lo.empty()||!hi.empty()){
                a.custom=true;a.lo=parse(lo);a.hi=parse(hi);
            }
            a.label=read(i+3);
        }
        if(!cfg.valid())throw std::invalid_argument("settings");
        return cfg;
    }
    void ticks(){
        for(int k=0;k<3;k++){
            auto& a=scene.applied.axes[k];
            std::wstring field=a.label.empty()?Wide(scene.names[k]):a.label;
            double l=scene.low[k],h=scene.high[k];
            const double middle=MidTick(l,h,a.log);
            int digits=l!=h&&(number(l)==number(middle)||number(h)==number(middle))?17:6;
            auto values=number(l,digits);
            if(l!=h){
                if(middle>l&&middle<h&&digits<17)values+=L"  |  "+number(middle);
                values+=L"  |  "+number(h,digits);
            }
            label(44+k,std::wstring(1,wchar_t('X'+k))+(a.log?L" log₁₀   ":L"   ")+values+L"   "+field);
        }
        ShowWindow(item(47),scene.grouped?SW_SHOWNA:SW_HIDE);
        ShowWindow(item(25),scene.grouped?SW_HIDE:SW_SHOWNA);
        InvalidateRect(item(47),nullptr,FALSE);
        label(25,(zh?L"左鍵旋轉 · 右鍵平移 · 滾輪縮放 · Home 重設   /   ":
            L"Orbit L · Pan R · Wheel zoom · Home reset   /   ")+std::wstring(scene.applied.equal?
                (zh?L"等單位，短軸補白":L"Equal units, padded"):(zh?L"各軸獨立縮放":L"Independent scales")));
    }
    void add(int id,const std::wstring& s){SendMessageW(item(id),CB_ADDSTRING,0,LPARAM(s.c_str()));}
    void choose(int id,size_t n){SendMessageW(item(id),CB_SETCURSEL,n,0);}
    using Record=Application::DatasetRecord;
    std::vector<Application::DatasetId> colors;
    std::vector<Ticket> dependencies;
    bool math=false,curve=false,pca=false,axisEditor=false;
    int curveTarget=50;
    std::wstring title;
    Study pending,current;
    Settings loaded;
    Locate destination;
    std::vector<Application::DatasetId> comparisons;
    bool restoring=false;
    uint64_t sampledGeneration{};
    std::wstring caption;
    POINT down{};
    bool clicked=false;
    Camera currentCamera()const{
        Camera c=camera;c.ortho=selection(17)==1;
        c.axes=IsDlgButtonChecked(panel,18)==BST_CHECKED;
        c.grid=IsDlgButtonChecked(panel,19)==BST_CHECKED;
        return c;
    }
    bool matches(const Study& x)const{
        auto check=[&](const std::string& id,uint64_t rev){
            if(id.empty())return rev==0;
            auto p=registry.Resolve({id});return p&&p->revision==rev;
        };
        return check(x.source,x.revision)&&check(x.second,x.secondRevision)&&
            check(x.result,x.resultRevision)&&check(x.cluster,x.clusterRevision);
    }
    void select(size_t i){
        scene.picked=i;
        current.row=0;current.series=0;
        EnableWindow(item(62),i!=SIZE_MAX);
        if(i==SIZE_MAX){label(23,caption);redraw();return;}
        current.series=scene.series.empty()?0:scene.series.at(i);
        current.row=scene.rowIds.at(i);
        auto r=registry.Resolve({current.series?current.second:current.source});
        if(!r||!matches(current)){select(SIZE_MAX);label(22,zh?L"版本已變更":L"Stale source");return;}
        auto p=scene.values.at(i);
        auto info=r->displayName+L" #"+std::to_wstring(current.row);
        if(scene.grouped&&scene.series.empty()){
            auto group=std::find(std::begin(palette),std::end(palette),unsigned(scene.vertices[i].kind))-std::begin(palette);
            info+=(zh?L" 群 ":L" Group ")+(group?std::to_wstring(group):L"NA");
        }
        info+=current.type==2?L"   PC1–3 ":L"   XYZ ";
        label(23,info+number(p[0])+L", "+number(p[1])+L", "+number(p[2]));
        redraw();
    }
    void inspect(){
        if(scene.picked==SIZE_MAX||!matches(current))return;
        auto r=registry.Resolve({current.series?current.second:current.source});
        auto& rows=r->dataset.rows;
        for(size_t i=0;i<rows.size();i++)if(rows[i].stableId==current.row){
            auto p=scene.values.at(scene.picked);
            auto info=caption+L"\n"+r->displayName+L"  #"+std::to_wstring(current.row)+L"\n";
            for(int j=0;j<3;j++)info+=Wide(scene.names[j])+L" = "+number(p[j],17)+L"\n";
            for(size_t j=0;j<r->dataset.columns.size()&&j<10;++j){
                auto& col=r->dataset.columns[j];
                info+=Wide(col.displayName)+L"   "+Wide(DataModel::FormatDatasetCell(col,rows[i].cells.at(j))).substr(0,64)+L"\n";
            }
            info+=zh?L"\n關閉此視窗並捲動至資料列？未套用的設定將捨棄。":L"\nClose and scroll to row in Data? Unapplied settings will be lost.";
            if(MessageBoxW(win,info.c_str(),zh?L"來源資料":L"Source data",MB_YESNO|MB_DEFBUTTON2)==IDYES){
                destination={r->id.value,r->revision,current.row};close();
            }
            return;
        }
    }
    void restore(){
        const auto& x=preset.study;
        if(!x.type)return;
        if(!matches(x))throw std::runtime_error("stale");
        if(x.type==2){
            const auto& f=registry.Resolve({x.result})->analysis.Fields();
            if(f.size()<7||f[5]!=x.source)throw std::runtime_error("PCA source");
        }
        auto index=[](auto& vec,const auto& id){
            auto it=std::find(vec.begin(),vec.end(),id);
            if(it==vec.end())throw std::runtime_error("missing");
            return size_t(it-vec.begin());
        };
        choose(11,x.type>=3?ids.size()+x.type-3:index(ids,Application::DatasetId{x.type==2?x.result:x.source}));
        populate();choose(28,x.size);
        if((x.type==2)!=pca)throw std::runtime_error("wrong result type");
        if(math){
            if(curve)for(int j=0;j<3;j++)label(50+j,x.formula[j]);else label(61,x.formula[0]);
            label(53,number(x.a,17));label(54,number(x.b,17));
            label(55,number(x.c,17));label(56,number(x.d,17));label(57,std::to_wstring(x.samples));
        }else{
            if(!pca)for(int j=0;j<3;++j)choose(12+j,index(columns,x.columns[j]));
            if(!x.cluster.empty())choose(9,1+index(colors,Application::DatasetId{x.cluster}));
            if(!x.second.empty())choose(9,1+colors.size()+3*index(comparisons,Application::DatasetId{x.second})+
                (x.visible==3?0:x.visible));
        }
        restoring=true;start();
    }
    void save(){
        if(busy())return;
        if(!matches(current)){label(22,zh?L"資料已變更，請重新載入":L"Stale scene. Reload first.");return;}
        preset=current.type?loaded:settings();
        preset.camera=currentCamera();
        preset.study=current;
        if(!preset.valid())throw std::invalid_argument("scene");
        apply=true;close();
    }
    void controls(){
        for(int id=50;id<=61;id++)EnableWindow(item(id),!busy());
        for(int id=12;id<=14;id++)EnableWindow(item(id),!busy()&&!pca&&!columns.empty());
        EnableWindow(item(9),!busy()&&(!colors.empty()||!comparisons.empty()));
        EnableWindow(item(11),!busy());
        EnableWindow(item(28),!busy()&&!math);
        EnableWindow(item(15),!busy()&&(math||pca||!columns.empty()));
        EnableWindow(item(63),!busy());
        EnableWindow(item(10),!busy());
        EnableWindow(item(16),busy());
        for(int id=30;id<=42;++id)EnableWindow(item(id),!busy()&&!(pca&&id%4==1&&id<42));
        EnableWindow(item(27),!busy());
    }
    void populate(){
        const int mode=selection(11)-int(ids.size());
        math=mode>=0;curve=mode==1;pca=false;
        columns.clear();colors.clear();comparisons.clear();
        for(int i:{9,12,13,14})SendMessageW(item(i),CB_RESETCONTENT,0,0);
        add(9,zh?L"依 Z 值著色":L"Color by Z");
        if(!math && selection(11)>=0){
            auto r=registry.Resolve(ids.at(selection(11)));
            if(!r)throw std::runtime_error("stale");
            pca=!r->analysis.empty();
            auto source=pca?r->analysis.Fields().at(5):r->id.value;
            for(auto id:registry.OrderedIds()){
                auto record=registry.Resolve(id);
                const auto& f=record->analysis.Fields();
                if(f.size()>6&&f[5]==source&&(f[2]=="cluster.lloyd"||f[2]=="cluster.tree")){
                    colors.push_back(id);
                    add(9,record->displayName+L" · r"+Wide(f[6]));
                }
            }
            if(!pca)for(auto& col:r->dataset.columns){
                if(col.valueType!=DataModel::DatasetValueType::Numeric && col.valueType!=DataModel::DatasetValueType::Int64)continue;
                columns.push_back(col.id);
                for(int i=12;i<=14;i++)add(i,std::wstring(1,wchar_t('X'+i-12))+L"   "+Wide(col.displayName.empty()?col.id:col.displayName));
            }
        }
        if(!math&&!pca)for(auto id:ids){
            auto r=registry.Resolve(id);
            if(id==ids.at(selection(11))||!r->analysis.empty())continue;
            comparisons.push_back(id);
            add(9,L"A + B · "+r->displayName);
            add(9,L"A · "+idsLabel()+L" (B: "+r->displayName+L")");
            add(9,L"B · "+r->displayName);
        }
        choose(9,0);
        for(int i=0;i<3;i++){
            if(columns.empty())add(12+i,std::wstring(1,wchar_t('X'+i))+(pca?L"   PC"+std::to_wstring(i+1):std::wstring(zh?L"   無數值欄":L"   No numeric field")));
            choose(12+i,columns.empty()?0:std::min(size_t(i),columns.size()-1));
        }
        auto show=[&](int i,bool on){ShowWindow(item(i),on?SW_SHOWNA:SW_HIDE);};
        for(int i=30;i<=42;i++)show(i,!math&&axisEditor);
        show(43,math||axisEditor);
        for(int i=12;i<=14;i++)show(i,!math);
        for(int i=50;i<=60;i++)show(i,math);
        if(math){
            label(43,curve?(zh?L"參數曲線 · X(t), Y(t), Z(t)":L"Curve · X(t), Y(t), Z(t)") :
                (zh?L"曲面 · Z = f(x,y)":L"Surface · Z = f(x,y)"));
            label(58,curve?L"t min / max":L"X min / max");
            label(60,curve?L"N (2–100000)":L"N × N (2–512)");
            for(int i:{51,52})show(i,curve);
            for(int i:{55,56,59})show(i,!curve);
            show(50,curve);show(61,!curve);
        }else{
            show(61,false);
            label(43,zh?L"散點 · 下限 / 上限 / 軸名與單位（空白自動）":L"Points · Min / Max / Label + unit (blank = auto)");
        }
        layoutHeight=-1;layout();
        label(63,math?(zh?L"函數與工具 ▾":L"Functions ▾"):(zh?L"工具與分析 ▾":L"3D tools ▾"));
        label(15,math?(zh?L"取樣預覽":L"Sample preview"):(zh?L"載入散點":L"Load points"));
        controls();
        label(22,!math&&!pca&&columns.empty()?(zh?L"請先建立數值欄位":L"Add numeric columns first"):L"");
    }
    std::wstring idsLabel()const{return registry.Resolve(ids.at(selection(11)))->displayName;}
    unsigned request{},space{},mesh=33;
    bool ellipsoid=false;
    void report(){
        if(!scene.analysis||!matches(current))return;
        auto& f=*scene.analysis;auto& s=f.stats;
        auto num=[](double x){return std::isfinite(x)?number(x,10):std::wstring(L"NA");};
        auto triple=[&](auto& x,int i=0){return num(x[i])+L"    "+num(x[i+1])+L"    "+num(x[i+2]);};
        std::wstring t=caption+L"\n"+Wide(scene.names[0])+L" / "+Wide(scene.names[1])+L" / "+Wide(scene.names[2]);
        t+=zh?L" · 原始尺度，完整列":L" · raw scale, complete cases";
        t+=L"\nn = "+std::to_wstring(s.n)+(zh?L"   排除 ":L"   excluded ")+std::to_wstring(s.excluded);
        t+=L"\nMean   "+triple(s.mean)+L"\nMin   "+triple(s.minimum)+L"\nMax   "+triple(s.maximum);
        t+=zh?L"\n樣本共變異數 (n−1)":L"\nSample covariance (n−1)";
        for(int i:{0,3,6})t+=L"\n"+triple(s.covariance.values,i);
        t+=zh?L"\n相關矩陣":L"\nCorrelation";
        for(int i:{0,3,6})t+=L"\n"+triple(s.correlation.values,i);
        if(s.mixed)t+=zh?L"\n單位不一致或未知，原始距離僅供參考":L"\nUnits differ or unknown. Interpret raw distance with care.";
        if(!s.distanceOK)t+=zh?L"\n共變異數退化或病態，無馬氏距離":L"\nSingular or ill-conditioned. Mahalanobis unavailable.";
        auto& m=f.model;
        if(m.kind){
            unsigned p=m.kind==1?3:6;
            t+=L"\nOLS Z ~ 1 + X + Y";if(p==6)t+=L" + X² + XY + Y²";
            t+=L"\nRank "+std::to_wstring(p)+L"   df "+std::to_wstring(s.n-p)+L"   κ₁(R) "+num(m.condition);
            for(unsigned i=0;i<p;i++)t+=L"\nβ"+std::to_wstring(i)+L"   "+num(m.beta[i])+L"     SE "+num(m.se[i]);
            t+=L"\nSSE "+num(m.sse)+L"    RMSE "+num(f.rmse)+L"\nR² "+num(f.r2)+L"   Adj R² "+num(f.adjusted);
            t+=zh?L"\n網格可能超出樣本支撐區。垂直殘差最多顯示 5000 條。":L"\nGrid may extrapolate. At most 5000 vertical residuals.";
        }
        if(scene.picked<scene.values.size()){
            auto x=scene.values[scene.picked];
            t+=L"\n#"+std::to_wstring(current.row)+L"   XYZ "+triple(x);
            t+=L"\nd(mean) "+num(s.distance(x,s.mean,false));
            if(s.sd[0]&&s.sd[1]&&s.sd[2])t+=L"   standardized "+num(s.distance(x,s.mean,true));
            if(s.distanceOK)t+=L"   Mahalanobis "+num(s.mahalanobis(x));
            if(m.kind){
                auto it=std::find(f.rows.begin(),f.rows.end(),current.row);
                auto i=it-f.rows.begin();
                t+=L"\nẐ "+num(f.fitted.at(i))+L"   e "+num(f.residual.at(i))+L"   |e| "+num(std::abs(f.residual.at(i)))+
                    L"   standardized "+num(f.standardized.at(i));
            }
        }
        MessageBoxW(win,t.c_str(),zh?L"三維分析 · 診斷":L"XYZ analysis · Diagnostics",MB_OK);
    }
    void residualPlot(bool on){
        ShowWindow(item(77),on?SW_SHOWNA:SW_HIDE);
        ShowWindow(canvas,on?SW_HIDE:SW_SHOWNA);
        if(!on)redraw();
    }
    void plotResiduals(DRAWITEMSTRUCT& draw){
        auto dc=draw.hDC;
        auto r=draw.rcItem;
        auto old=SaveDC(dc);
        SetDCBrushColor(dc,UI::Current::Background);
        FillRect(dc,&r,HBRUSH(GetStockObject(DC_BRUSH)));
        if(scene.analysis&&current.model.kind){
            auto& f=*scene.analysis;
            SetTextColor(dc,UI::Current::Text);SetBkMode(dc,TRANSPARENT);SelectObject(dc,font);
            auto note=std::wstring(zh?L"垂直殘差 ±":L"Z residual ±")+number(f.maxError)+
                (zh?L"    預測值 ":L"    Fitted ")+number(f.minFit)+L" … "+number(f.maxFit)+
                (f.rows.size()>10000?(zh?L" · 顯示抽樣":L" · sampled"):L"");
            TextOutW(dc,dip(10),dip(6),note.c_str(),int(note.size()));
            int base=(r.bottom+dip(28))/2;
            SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,UI::Current::ControlBorder);
            MoveToEx(dc,0,base,nullptr);LineTo(dc,r.right,base);
            SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,GetStockObject(DC_BRUSH));
            for(size_t j=0;j<f.rows.size();j+=(f.rows.size()+9999)/10000){
                auto u=f.minFit==f.maxFit?0.f:Normalize(f.fitted[j],f.minFit,f.maxFit);
                int x=int((u+1)*.5*(r.right-dip(20)))+dip(10);
                int y=base-(f.maxError?int((base-dip(36))*(f.residual[j]/f.maxError)):0);
                SetDCBrushColor(dc,f.residual[j]>0?RGB(227,89,84):RGB(74,139,242));
                Ellipse(dc,x-3,y-3,x+3,y+3);
            }
        }
        RestoreDC(dc,old);
    }
    std::optional<ScientificRegion> region;
    std::set<size_t> chosen;
    size_t overlayBase{};
    Point beforeDrag{};
    double dragFactor{},dragX{},dragY{};
    double span(int k)const{
        return current.type?scene.high[k]-scene.low[k]:2.;
    }
    Vertex mapRegion(Point p,unsigned color)const{
        float a[3];
        for(int i=0;i<3;++i){
            a[i]=float(current.type?2*((p[i]-scene.low[i])/span(i))-1:p[i]);
            if(!std::isfinite(a[i])||std::abs(a[i])>1e6)throw std::invalid_argument("region range");
        }
        return {a[0],a[1],a[2],float(color)};
    }
    Point handle(int k)const{
        auto p=region->center;p[k]+=.16*span(k);return p;
    }
    void previewRegion(){
        scene.foregroundLines=0;
        scene.overlay.resize(overlayBase);
        ++scene.overlayVersion;
        if(region&&region->visible){
            auto line=[&](Point a,Point b,unsigned color){
                auto p=mapRegion(a,color),q=mapRegion(b,color);
                scene.overlay.push_back(p);scene.overlay.push_back(q);
            };
            region->wire(line);
            for(int k=0;k<3;++k)line(region->center,handle(k),3+k);
            scene.foregroundLines=scene.overlay.size()-overlayBase;
        }
        label(27,region?(zh?L"套用區域並建立資料":L"Apply region and create data"):
            (zh?L"套用目前場景並關閉":L"Apply shown scene and close"));
        redraw();
    }
    void dropRegion(){
        if(region){region.reset();previewRegion();}
        chosen.clear();
    }
    void newRegion(int shape){
        if(current.type>1||!current.second.empty()||!matches(current))throw std::invalid_argument("XYZ");
        ScientificRegion r;
        r.shape=ScientificRegion::Shape(shape);r.source=current;r.selection=chosen;
        if(r.selection.empty()&&scene.picked<scene.rowIds.size())r.selection.insert(scene.picked);
        Point low{},high{};
        for(int k=0;k<3;k++){
            if(current.type&&(loaded.axes[k].log||!std::isfinite(span(k))||span(k)<=0))
                throw std::invalid_argument("linear axes");
            low[k]=high[k]=r.selection.empty()?(current.type?std::midpoint(scene.low[k],scene.high[k]):0):
                scene.values.at(*r.selection.begin())[k];
            for(auto i:r.selection){
                auto x=scene.values.at(i)[k];low[k]=std::min(low[k],x);high[k]=std::max(high[k],x);
            }
            r.center[k]=std::midpoint(low[k],high[k]);
            r.size[k]=std::max(high[k]-low[k],span(k)*.2);
        }
        if(shape==1)r.size.fill(*std::max_element(r.size.begin(),r.size.end()));
        r.check();
        if(!region)overlayBase=scene.overlay.size();
        region=std::move(r);previewRegion();
        label(23,(zh?L"區域預覽 · 拖曳紅綠藍軸 · 明確成員數 ":L"Preview · drag RGB axes · explicit members ")+std::to_wstring(region->selection.size()));
    }
    bool beginHandle(POINT p){
        if(!region||!region->visible||busy())return false;
        RECT rc{};GetClientRect(canvas,&rc);
        if(!rc.right||!rc.bottom)return false;
        auto m=Transform(currentCamera(),float(rc.right)/rc.bottom);
        auto pixel=[&](Point x){
            auto v=mapRegion(x,3);
            auto dot=[&](int i){return v.x*m[i]+v.y*m[i+4]+v.z*m[i+8]+m[i+12];};
            if(dot(3)<=0)throw std::invalid_argument("behind");
            return Point{(1+dot(0)/dot(3))*rc.right*.5,(1-dot(1)/dot(3))*rc.bottom*.5,dot(3)};
        };
        auto a=pixel(region->center);
        for(int k=0;k<3;++k){
            auto b=pixel(handle(k));double dx=b[0]-a[0],dy=b[1]-a[1],d=dx*dx+dy*dy;
            if(d<64)continue;
            double f=((p.x-a[0])*dx+(p.y-a[1])*dy)/d;
            if(f<.25||f>1.12||std::hypot(p.x-a[0]-f*dx,p.y-a[1]-f*dy)>dip(7))continue;
            drag=3+k;beforeDrag=region->center;dragX=dx/d;dragY=dy/d;dragFactor=b[2]/a[2];return true;
        }
        return false;
    }
    std::vector<Application::DatasetId> savedRegions;
    void listRegions(){
        savedRegions.clear();
        auto menu=CreatePopupMenu();
        if(!menu)return;
        for(auto& key:registry.OrderedIds()){
            auto rec=registry.Resolve(key);
            // Only summary keys have a numeric suffix. Exclude companion tables.
            constexpr std::string_view prefix="region.v1.";
            if(rec&&key.value.starts_with(prefix)&&key.value.size()>prefix.size()&&
               key.value.find_first_not_of("0123456789",prefix.size())==std::string::npos&&savedRegions.size()<400){
                savedRegions.push_back(key);
                AppendMenuW(menu,MF_STRING,2000+savedRegions.size(),(rec->displayName+L" · "+Wide(key.value)).c_str());
            }
        }
        POINT p{};GetCursorPos(&p);
        int id=savedRegions.empty()?0:savedRegions.size()==1?2001:Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD,p.x,p.y,0,win,nullptr);
        DestroyMenu(menu);
        if(id)SendMessageW(win,WM_COMMAND,id,0);
        if(savedRegions.empty())label(22,zh?L"尚未保存區域":L"No saved regions");
    }
    bool editBounds=false;
    ScientificRegion boundsInput;
    void editRegion(bool bounds=false){
        editBounds=bounds;
        if(bounds){
            boundsInput={};
            for(int k=0;k<3;++k){
                boundsInput.center[k]=std::midpoint(scene.low[k],scene.high[k]);
                boundsInput.size[k]=span(k)>0?span(k):1;
            }
        }
        struct alignas(4) Dialog {DLGTEMPLATE d;WORD menu,cls,title;} dialog{};
        dialog.d.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
        dialog.d.cx=292;dialog.d.cy=187;
        auto proc=[](HWND h,UINT msg,WPARAM w,LPARAM l)->INT_PTR{
            auto view=reinterpret_cast<View*>(GetWindowLongPtrW(h,DWLP_USER));
            if(msg==WM_INITDIALOG){
                view=reinterpret_cast<View*>(l);SetWindowLongPtrW(h,DWLP_USER,l);
                auto& r=view->editBounds?view->boundsInput:*view->region;
                SetWindowTextW(h,view->editBounds?(view->zh?L"顯示範圍 · 中心與各軸跨度":L"Display bounds · center and axis spans"):view->zh?L"區域 · 數值預覽":L"Region · numeric preview");
                auto add=[&](int id,LPCWSTR cls,LPCWSTR text,int x,int y,int width,DWORD style){
                    RECT a{x,y,x+width,y+16};MapDialogRect(h,&a);
                    auto c=CreateWindowW(cls,text,WS_CHILD|WS_VISIBLE|style,a.left,a.top,a.right-a.left,a.bottom-a.top,h,
                        reinterpret_cast<HMENU>(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
                    UI::Native::ApplyControl(c);SendMessageW(c,WM_SETFONT,WPARAM(view->font),TRUE);
                };
                int i=0;
                for(auto key:{L"Name / 名稱",L"Center / 中心",L"Size / 長寬高",L"XYZ ° / 旋轉",L"Scale / 比例",L"RGB / 色碼",L"Category / 分類"}){
                    if(view->editBounds&&i!=1&&i!=2){++i;continue;}
                    add(20+i,L"STATIC",key,6,5+22*i,86,SS_CENTERIMAGE);
                    std::wostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(17);
                    if(!i)out<<r.name;
                    else if(i==6)out<<Wide(r.category);
                    else if(i==5)out<<std::hex<<r.color;
                    else for(double x:*std::array{&r.center,&r.size,&r.angles,&r.scale}[i-1])out<<x<<L" ";
                    add(10+i,L"EDIT",out.str().c_str(),94,5+22*i,190,WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL);++i;
                }
                if(view->editBounds)add(29,L"STATIC",view->zh?L"線性 X Y Z，空格分隔。預覽後請重新繪製。":L"Linear X Y Z, space separated. Reload points to preview.",6,84,280,0);
                add(IDOK,L"BUTTON",view->zh?L"預覽":L"Preview",135,163,70,WS_TABSTOP|BS_DEFPUSHBUTTON);
                add(IDCANCEL,L"BUTTON",view->zh?L"取消":L"Cancel",213,163,70,WS_TABSTOP);
                return TRUE;
            }
            if(msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLORDLG){
                auto dc=reinterpret_cast<HDC>(w);
                auto bg=msg==WM_CTLCOLOREDIT?UI::Current::Input:UI::Current::Panel;
                SetTextColor(dc,UI::Current::Text);SetBkColor(dc,bg);SetDCBrushColor(dc,bg);
                return INT_PTR(GetStockObject(DC_BRUSH));
            }
            if(msg==WM_COMMAND&&LOWORD(w)==IDOK)try{
                auto& r=view->editBounds?view->boundsInput:*view->region;
                ScientificRegion temp;temp.shape=r.shape;
                for(int i=0;i<7;i++){
                    if(view->editBounds&&i!=1&&i!=2)continue;
                    wchar_t b[128]{};
                    if(GetWindowTextLengthW(GetDlgItem(h,10+i))>=127)throw 1;
                    GetDlgItemTextW(h,10+i,b,128);
                    if(!i){temp.name=b;continue;}
                    std::wistringstream in(b);in.imbue(std::locale::classic());
                    if(i==6){
                        char bytes[81]{};
                        if(!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,b,-1,bytes,81,nullptr,nullptr))throw 1;
                        temp.category=bytes;continue;
                    }
                    if(i==5){if(!(in>>std::hex>>temp.color))throw 1;}
                    else for(auto& x:*std::array{&temp.center,&temp.size,&temp.angles,&temp.scale}[i-1])if(!(in>>x))throw 1;
                    std::wstring more;if(in>>more)throw 1;
                }
                temp.check();
                if(view->editBounds){
                    for(int k=0;k<3;++k){
                        double a=temp.center[k]-temp.size[k]/2,b=temp.center[k]+temp.size[k]/2;
                        if(!std::isfinite(a)||!std::isfinite(b)||a>=b)throw 1;
                    }
                    r=temp;EndDialog(h,IDOK);return TRUE;
                }
                temp.wire([&](Point a,Point b,unsigned c){view->mapRegion(a,c);view->mapRegion(b,c);});
                r.name=temp.name;r.category=temp.category;r.center=temp.center;r.size=temp.size;r.scale=temp.scale;r.angles=temp.angles;r.color=temp.color;
                EndDialog(h,IDOK);return TRUE;
            }catch(...){MessageBoxW(h,view->zh?L"請輸入三個數值，尺寸及比例須正，球體三軸須相等。":L"Enter three values. Positive sizes/scales. Sphere diameters must match.",L"Region",MB_ICONWARNING);return TRUE;}
            if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(w)==IDCANCEL)){EndDialog(h,IDCANCEL);return TRUE;}
            return FALSE;
        };
        if(DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&dialog.d,win,proc,LPARAM(this))!=IDOK)return;
        if(!bounds){previewRegion();return;}
        CheckDlgButton(win,42,BST_UNCHECKED);
        for(int k=0;k<3;++k){
            CheckDlgButton(win,30+4*k,BST_UNCHECKED);
            label(31+4*k,number(boundsInput.center[k]-boundsInput.size[k]/2,17));
            label(32+4*k,number(boundsInput.center[k]+boundsInput.size[k]/2,17));
        }
        label(22,zh?L"範圍已填入，請重新繪製":L"Bounds filled. Reload points to preview.");
    }
    FieldLink link;
    bool following=false;
    bool canFollow()const{
        return link.presented&&!math&&!pca&&!region&&current.type==1&&current.source==link.source&&
            current.columns[0]=="X"&&current.columns[1]=="Y"&&!current.model.kind&&
            current.second.empty()&&current.cluster.empty()&&!current.row;
    }
    void detachClock(){
        if(!following)return;
        following=false;KillTimer(win,2);
        if(busy()){++serial;cancel.request_stop();}
        if(link.running())link.play(false);
    }
    void followTick(){
        if(!following)return;
        if(busy()){if(link.presented().empty())detachClock();return;}
        if(!canFollow()||selection(11)<0||ids.at(selection(11)).value!=link.source||
            selection(9)!=0||selection(12)!=0||selection(13)!=1){detachClock();return;}
        auto key=link.presented();
        auto pos=std::find(columns.begin(),columns.end(),key);
        if(key.empty()||pos==columns.end()){
            detachClock();label(22,zh?L"來源已變更，請重新綁定":L"Source changed. Rebind chart.");return;
        }
        if(key!=current.columns[2]){
            choose(14,pos-columns.begin());start();
        }else if(!link.running())detachClock();
    }
    void actions(){
        HMENU menu=CreatePopupMenu();
        bool raw=!math&&!pca&&selection(9)<=int(colors.size())&&columns.size()>=3;
        auto option=[&](unsigned id,const wchar_t* text,bool enabled=true,bool checked=false){
            AppendMenuW(menu,MF_STRING|(enabled?0:MF_GRAYED)|(checked?MF_CHECKED:0),id,text);
        };
        if(!math)option(183,zh?L"編輯座標軸範圍與單位":L"Edit axis bounds and units",true,axisEditor);
        if(link.presented){
            option(182,following?(zh?L"暫停同步":L"Pause linked playback"):(zh?L"跟隨主圖時間軸 · 播放":L"Play with chart timeline"),following||canFollow(),following);
            AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        }
        bool ok=current.type<=1&&current.second.empty();
        for(int k=0;k<3;k++)option(90+k,std::array{L"Region · Box / 方盒",L"Region · Sphere / 球",L"Region · Ellipsoid / 橢球"}[k],ok);
        option(99,zh?L"顯示中心與長寬高…":L"Display center and XYZ spans…",current.type==1&&!region);
        option(97,zh?L"載入已保存區域…":L"Load saved region…",ok);
        option(93,zh?L"編輯區域 · 位置、旋轉、尺寸":L"Edit region · position, rotation, size",bool(region));
        option(94,zh?L"顯示區域":L"Show region",bool(region),region&&region->visible);
        option(95,zh?L"套用區域 → 新資料集 · 成員 XYZ 平均":L"Apply region → new datasets · member XYZ mean",bool(region));
        option(98,zh?L"套用並另建變換座標 · 以成員包圍盒中心為原點":L"Apply + transformed XYZ · member box pivot",region&&!region->selection.empty());
        option(96,zh?L"取消區域及多選":L"Cancel region and selection",region||!chosen.empty());
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        option(ConstructMenu,zh?L"套用並切片／採樣":L"Apply and slice / sample",current.type&&current.second.empty());
        option(OrthogonalMenu,zh?L"套用並建立正交投影":L"Apply and project orthogonally",current.type==1&&current.second.empty()&&current.model.space==1);
        option(MotionMenu,zh?L"套用並播放選取列（依 Time、X、Y、Z 欄）":L"Apply and animate picked row (Time, X, Y, Z columns)",current.type==1&&current.row&&current.second.empty());
        option(GeometryMenu,zh?L"套用並匯入外部模型…":L"Apply and import geometry…");
        option(NumericalMenu,zh?L"套用並開啟模擬歷史…":L"Apply and open simulation history…");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        option(64,zh?L"描述統計與距離":L"Summary and distances",raw);
        option(65,zh?L"OLS 平面 · Z ~ X + Y":L"OLS plane · Z ~ X + Y",raw);
        option(66,zh?L"二次反應曲面 · Z ~ X + Y + X² + XY + Y²":L"Quadratic · Z ~ X + Y + X² + XY + Y²",raw);
        option(67,zh?L"結果與選取點診斷":L"Results and point diagnostics",bool(scene.analysis));
        option(68,zh?L"垂直殘差 · 紅正藍負":L"Vertical residuals · red + blue −",current.model.kind,current.model.kind&&current.model.residuals);
        option(78,zh?L"殘差對預測值 / 返回 3D":L"Residual vs fitted / Return to 3D",current.model.kind,IsWindowVisible(item(77)));
        option(79,zh?L"物理座標 · 正交平面診斷":L"Physical XYZ · Orthogonal plane diagnostics",
            scene.analysis&&scene.analysis->model.space==1&&!scene.analysis->stats.mixed);
        option(69,zh?L"描述橢球 · c = 1":L"Descriptive ellipsoid · c = 1",scene.analysis&&scene.analysis->stats.distanceOK,ellipsoid);
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        for(int k=0;k<4;k++)option(70+k,std::array{L"Feature / 特徵",L"Physical / 物理",L"State / 狀態",L"Time-embedded / 時間嵌入"}[k],raw,space==k);
        for(int k=0;k<3;k++)option(74+k,std::array{L"Mesh 17²",L"Mesh 33²",L"Mesh 65²"}[k],raw,mesh==(16u<<k)+1);
        RECT r;GetWindowRect(item(63),&r);
        std::vector<std::wstring> examples;
        ScientificLibrary::Picker library{zh,{}};
        if(math){
            HMENU functions=CreatePopupMenu();
            auto group=[&](LPCWSTR title,std::initializer_list<LPCWSTR> values){
                HMENU m=CreatePopupMenu();
                for(auto example:values){
                    std::wstring text=example;
                    if(curve)for(size_t i=text.find(L'(');i<text.size();++i)if(text[i]==L'x')text[i]=L't';
                    AppendMenuW(m,MF_STRING,500+examples.size(),text.c_str());
                    examples.push_back(text.substr(0,text.find(L"   ")));
                    library.items.push_back({499+int(examples.size()),title,examples.back(),text+L"\r\n"+title,
                        std::wstring(example)+L" "+(text.starts_with(L"bessel")?L"貝塞爾":text.find(L"gamma")!=text.npos?L"伽瑪":text.starts_with(L"erf")?L"誤差函數":L"")});
                }
                AppendMenuW(functions,MF_POPUP,reinterpret_cast<UINT_PTR>(m),title);
            };
            group(zh?L"三角 · 弧度":L"Trig · radians",{L"sin(x)",L"cos(x)",L"tan(x)",L"asin(sin(x))",L"acos(cos(x))",L"atan(x)",L"atan2(x,1)"});
            group(zh?L"雙曲":L"Hyperbolic",{L"sinh(x)",L"cosh(x)",L"tanh(x)",L"asinh(x)",L"acosh(1+x*x)",L"atanh(tanh(x/2))"});
            group(zh?L"指數與對數":L"Exponential and log",{L"exp(x)",L"ln(x)   x > 0",L"log10(x)   x > 0"});
            group(zh?L"代數":L"Algebra",{L"abs(x)",L"sqrt(x)   x ≥ 0",L"pow(x,2)",L"min(x,1)",L"max(x,0)"});
            group(zh?L"延伸 · 小量與實根":L"Extended · small values and roots",{L"log1p(x)   x > −1",L"expm1(x)   exp(x) − 1",L"cbrt(x)   ℝ",L"log2(x)   x > 0"});
            group(zh?L"特殊函數":L"Special functions",{L"gamma(1+x*x)",L"loggamma(1+x*x)   ln |Γ|",L"beta(1+x*x,2)   0 < a,b ≤ 10000",L"logbeta(1+x*x,2)",L"erf(x)",L"erfc(x)",L"besselj(0,abs(x))   n=0..32",L"bessely(0,1+x*x)   0 < x ≤ 1000"});
            group(zh?L"組合 · 非負整數":L"Counting · nonnegative integers",{L"factorial(5)",L"doublefactorial(7)",L"logfactorial(10)",L"perm(5,2)",L"comb(5,2)"});
            group(zh?L"常數與參數 · 在式末編輯":L"Constants / edit bindings at end",{L"pi",L"e",L";gain=2"});
            if(!curve)group(zh?L"指定時間 · 在式末設定":L"Time snapshot · append to expression",{L";t=0.5"});
            option(490,zh?L"搜尋數學工具庫...":L"Search math library...");
            AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(functions),zh?L"插入函數範例":L"Insert example");
        }
        option(86,zh?L"函數說明":L"Supported functions");
        auto id=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD,r.left,r.bottom,0,win,nullptr);
        DestroyMenu(menu);
        if(id==490)id=library.open(win);
        if(id>=500&&id<500+examples.size()){
            auto target=item(curve?curveTarget:61);SetFocus(target);
            const auto& example=examples[id-500];
            auto value=read(curve?curveTarget:61);
            DWORD a=0,b=0;SendMessageW(target,EM_GETSEL,WPARAM(&a),LPARAM(&b));
            if(example.starts_with(L";"))SendMessageW(target,EM_SETSEL,value.size(),value.size());
            else if(a==b&&value==(curve?(curveTarget==50?L"cos(t)":curveTarget==51?L"sin(t)":L"t"):L"sin(x)*cos(y)"))
                SendMessageW(target,EM_SETSEL,0,-1);
            SendMessageW(target,EM_REPLACESEL,TRUE,LPARAM(examples[id-500].c_str()));return;
        }
        if(id)SendMessageW(win,WM_COMMAND,id,0);
    }
    void start(unsigned action=0){
        if(busy())return;
        residualPlot(false);
        pending={};request=action;
        cancel=std::stop_source{};progress=std::make_shared<std::atomic<unsigned>>(0);
        ++serial;dependencies.clear();
        auto token=cancel.get_token();
        if(math){
            FunctionSpec spec;
            spec.curve=curve;
            if(curve)spec.formula={read(50),read(51),read(52)};
            else spec.formula[0]=read(61);
            spec.a=parse(read(53));spec.b=parse(read(54));
            if(!curve){spec.c=parse(read(55));spec.d=parse(read(56));}
            double n=parse(read(57));
            if(n<2||n>(curve?100000:512)||std::floor(n)!=n)throw std::invalid_argument("samples");
            spec.samples=size_t(n);
            pending.type=curve?4:3;pending.formula=spec.formula;pending.samples=unsigned(n);
            pending.a=spec.a;pending.b=spec.b;pending.c=spec.c;pending.d=spec.d;
            title=curve?L"("+spec.formula[0]+L", "+spec.formula[1]+L", "+spec.formula[2]+L")":L"Z = "+spec.formula[0];
            job=std::async(std::launch::async,[p=progress,spec,token]{return Sample(spec,token,p.get());});
        }else{
            auto cfg=settings();
            auto capture=[&](const Application::DatasetId& id){
                auto record=registry.Resolve(id);
                if(!record)throw std::runtime_error("stale");
                dependencies.push_back({id.value,record->revision,serial,token});
                return record;
            };
            auto record=capture(ids.at(selection(11)));
            std::optional<Record> fit,groups;
            std::array<std::string,3> selected;
            if(pca){
                fit=*record;
                record=capture({fit->analysis.Fields().at(5)});
            }else for(int i=0;i<3;i++)selected[i]=columns.at(selection(i+12));
            title=record->displayName+L" · r"+std::to_wstring(record->revision);
            if(fit)title+=L" · "+fit->displayName;
            pending.type=pca?2:1;pending.source=record->id.value;pending.revision=record->revision;
            pending.columns=selected;pending.size=selection(28);
            if(fit){pending.result=fit->id.value;pending.resultRevision=fit->revision;}
            std::optional<Statistics::Input> other;
            std::array<std::wstring,2> names;
            if(selection(9)>int(colors.size())){
                auto choice=selection(9)-int(colors.size())-1;
                auto b=capture(comparisons.at(choice/3));
                pending.second=b->id.value;pending.secondRevision=b->revision;
                pending.visible=choice%3?choice%3:3;
                other=registry.Capture(b->id);
                if(!other)throw std::runtime_error("stale");
                names={record->displayName,b->displayName};
                title+=L" + "+b->displayName+L" · r"+std::to_wstring(b->revision);
            }else if(selection(9)>0){
                groups=*capture(colors.at(selection(9)-1));
                pending.cluster=groups->id.value;pending.clusterRevision=groups->revision;
                title+=L" · "+groups->displayName;
            }
            if(restoring&&preset.study.model.kind){
                pending.model=preset.study.model;space=pending.model.space;
                pending.samples=mesh=preset.study.samples;
                request=64+pending.model.kind;
            }else if(action){
                if(other||fit||action<64||action>66)throw std::invalid_argument("XYZ only");
                pending.model.kind=action-64;pending.model.space=space;pending.samples=mesh;
            }
            auto snap=registry.Capture(record->id);
            if(!snap)throw std::runtime_error("stale");
            float size=std::array{0.f,1.f,3.f,5.f}.at(selection(28));
            job=std::async(std::launch::async,[p=progress,s=*snap,selected,token,cfg,size,
                fit=std::move(fit),groups=std::move(groups),other,names,visible=pending.visible,
                analysis=request,model=pending.model,resolution=pending.samples,reopen=restoring]{
                auto next=fit?Scores(Statistics::Restore(*fit),s,cfg,token,p.get()):
                    Scatter(s.Dataset(),selected,token,p.get(),cfg,nullptr,other?&other->Dataset():nullptr,visible);
                if(analysis){
                    auto f=std::make_shared<SpatialFit>(AnalyzeXYZ(s.Dataset(),selected,model,reopen,token));
                    f->model.space=model.space;
                    next.analysis=f;
                    Overlay(next,resolution,false,model.residuals);
                }
                next.seriesNames=names;
                if(groups)ApplyGroups(next,Statistics::Restore(*groups),s,token);
                ProtectGroups(next,token);
                next.pointSize=size;
                return next;
            });
        }
        label(22,zh?L"載入中…":L"Loading…");
        controls();
        if(!SetTimer(win,1,50,nullptr)){cancel.request_stop();job.wait();finish();}
    }
    void finish(){
        if(!busy())return;
        if(job.wait_for(std::chrono::seconds(0))!=std::future_status::ready){
            label(22,std::to_wstring(progress->load())+L"%");return;
        }
        KillTimer(win,1);
        try{
            auto next=job.get();
            if(cancel.stop_requested())throw std::runtime_error("cancel");
            for(auto& dep:dependencies){
                auto r=registry.Resolve({dep.source});
                if(!r||!dep.accepts(r->id.value,r->revision,serial))throw std::runtime_error("stale");
            }
            if(following&&link.presented()!=pending.columns[2]){
                controls();return; // keep last complete frame, then pick up the newest
            }
            dropRegion();scene=std::move(next);++generation;
            ellipsoid=false;
            if(scene.analysis&&scene.analysis->model.kind)pending.model=scene.analysis->model;
            else pending.model={};
            current=pending;current.name=title.substr(0,512);caption=title;loaded=scene.applied;
            size_t picked=SIZE_MAX;
            if(restoring&&preset.study.row)for(size_t i=0;i<scene.rowIds.size();i++)
                if(scene.rowIds[i]==preset.study.row&&(scene.series.empty()||scene.series[i]==preset.study.series)){picked=i;break;}
            if(scene.analysis){
                caption+=std::array{L" · XYZ",L" · OLS",L" · Quadratic"}[scene.analysis->model.kind];
                caption+=std::array{L" · Feature",L" · Physical",L" · State",L" · Time"}[scene.analysis->model.space];
                if(current.model.kind)caption+=L" · RMSE "+number(scene.analysis->rmse);
            }
            restoring=false;select(picked);
            if(math){
                label(21,std::to_wstring(scene.vertices.size())+(zh?L" 頂點":L" vertices"));
                label(22,std::to_wstring(curve?scene.vertices.size()-1:scene.indices.size()/3)+
                    (curve?(zh?L" 線段":L" segments"):(zh?L" 三角形":L" triangles")));
                ticks();redraw();controls();return;
            }
            label(21,std::to_wstring(scene.vertices.size())+(zh?L" 點  ·  排除 ":L" points  ·  excluded ")+std::to_wstring(scene.excluded));
            label(22,(zh?L"範圍外 ":L"Outside ")+std::to_wstring(scene.outside)+
                (zh?L" · 非正值 ":L" · log ≤ 0 ")+std::to_wstring(scene.domain));
            ticks();redraw();
        }catch(const std::underflow_error&){label(22,zh?L"需要至少三個主成分":L"Need three retained PCs");}
        catch(const std::out_of_range&){label(22,zh?L"檢查結果及群數（最多 8）":L"Check result / 8 groups max");}
        catch(const std::invalid_argument& err){label(22,request?Wide(err.what()):math?(zh?L"檢查公式、區間及 ;參數=值":L"Check formula, range and ;name=value"):
            !pending.second.empty()?(zh?L"比對欄名、識別碼、型別與單位":L"Check IDs, labels, types, units"):
            (zh?L"結果失效或版本不符":L"Invalid or stale result"));}
        catch(const std::domain_error& err){label(22,math?(zh?L"超出定義域或溢位 ":L"Domain/overflow ")+Wide(err.what()):zh?L"範圍內無有效點，保留原圖":L"No points in range. Prior plot kept.");}
        catch(const std::overflow_error&){label(22,zh?L"等比例精度不足，請用獨立軸":L"Precision loss. Use independent axes.");}
        catch(const std::length_error&){label(22,zh?L"上限 1,000,000 列":L"Limit 1,000,000 rows");}
        catch(const std::range_error&){label(22,zh?L"Int64 超過 ±2⁵³，未載入":L"Int64 exceeds ±2^53");}
        catch(...){label(22,cancel.stop_requested()?(zh?L"已取消":L"Cancelled"):
            (zh?L"無有效資料或版本已變更":L"Invalid, empty or stale input"));}
        if(following&&pending.columns[2]!=current.columns[2])detachClock();
        restoring=false;controls();
    }
    void draw(){
        RECT r{};GetClientRect(canvas,&r);
        if(!r.right||!r.bottom||IsIconic(win))return;
        auto begin=Clock::now();
        if(!renderer.Run([&](bool warp){
                if(!renderer.active)renderer.active=CreateRenderer(canvas,warp,false,true);
                auto c=camera;
                c.ortho=selection(17)==1;
                c.axes=IsDlgButtonChecked(panel,18)==BST_CHECKED;
                c.grid=IsDlgButtonChecked(panel,19)==BST_CHECKED;
                renderer.active->Draw(scene,generation,c,r.right,r.bottom,UI::Current::theme==UI::ThemeMode::Dark);
        })){
            label(24,zh?L"裝置失效，按重設重試":L"Device failed · Reset to retry");
            return;
        }
                auto now=Clock::now();
                auto shown=DisplayCount(scene,renderer.active->Software());
                if(shown<scene.vertices.size()&&sampledGeneration!=generation){
                    sampledGeneration=generation;
                    label(21,L"WARP "+std::to_wstring(shown)+L"/"+std::to_wstring(scene.vertices.size())+
                        (zh?L" 列分層抽樣":L" stratified"));
                    if(!busy())label(22,(zh?L"原始列 ":L"Source rows ")+std::to_wstring(scene.vertices.size()+
                        scene.excluded+scene.outside+scene.domain)+(zh?L" · 僅顯示抽樣":L" · sampled view"));
                    if(scene.picked<scene.vertices.size()){
                        if(DisplaySlot(scene,scene.picked,shown)==shown)select(SIZE_MAX);
                    }
                }
                sample("paint",begin,renderer.active->Profile());
                double dt=std::chrono::duration<double>(now-previous).count();
                previous=now;
                std::wostringstream info;
                info<<(zh?L"繪製 ":L"Draw ")<<std::fixed<<std::setprecision(1)
                    <<std::chrono::duration<double,std::milli>(now-begin).count()<<L" ms";
                if(dt>0&&dt<1)info<<(zh?L" · 間隔 ":L" · Interval ")<<dt*1000<<L" ms";
                label(24,info.str());
    }
    void zoom(float factor){camera.zoom=std::clamp(camera.zoom*factor,.08f,30.f);redraw();}
    static LRESULT CALLBACK input(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR ptr){
        auto& v=*reinterpret_cast<View*>(ptr);
        POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};
        switch(m){
        case WM_PAINT:{
            PAINTSTRUCT ps{};BeginPaint(h,&ps);
            try{v.draw();}catch(...){v.renderer.active.reset();}
            if(v.renderer.blocked)FillRect(ps.hdc,&ps.rcPaint,GetSysColorBrush(COLOR_3DFACE));
            EndPaint(h,&ps);return 0;}
        case WM_ERASEBKGND:return 1;
        case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:
            SetFocus(h);SetCapture(h);v.down=v.last=p;v.clicked=m==WM_LBUTTONDOWN;v.drag=v.clicked?1:2;
            if(v.clicked)try{if(v.beginHandle(p))v.clicked=false;}catch(...){v.drag=0;ReleaseCapture();}
            return 0;
        case WM_LBUTTONUP:case WM_RBUTTONUP:
            if(GetCapture()==h){
                bool hit=v.clicked&&v.drag==1&&m==WM_LBUTTONUP&&std::abs(p.x-v.down.x)<4&&std::abs(p.y-v.down.y)<4;
                if(v.drag>=3&&m==WM_LBUTTONUP)SendMessageW(h,WM_MOUSEMOVE,MK_LBUTTON,l);
                v.drag=0;ReleaseCapture();
                if(hit&&!v.busy()&&v.renderer.active&&!v.scene.rowIds.empty()){
                    RECT r{};GetClientRect(h,&r);
                    try{
                        auto i=Pick(v.scene,v.currentCamera(),r.right,r.bottom,p.x,p.y,v.renderer.active->Software());
                        if(!v.region){
                            if(!(w&MK_CONTROL))v.chosen.clear();
                            if(i!=SIZE_MAX&&!v.chosen.insert(i).second){v.chosen.erase(i);i=SIZE_MAX;}
                        }
                        v.select(i);
                        if(!v.region&&(w&MK_CONTROL))v.label(22,(v.zh?L"選取 ":L"Selected ")+std::to_wstring(v.chosen.size()));
                    }
                    catch(...){v.select(SIZE_MAX);}
                }
            }return 0;
        case WM_CAPTURECHANGED:
            if(v.drag>=3&&v.region){v.region->center=v.beforeDrag;try{v.previewRegion();v.label(23,v.region->name);}catch(...){}}
            v.drag=0;return 0;
        case WM_MOUSEMOVE:if(v.drag){
            // Capture changes can post pointer motion without a pressed button.
            if(!(w&(v.drag==2?MK_RBUTTON:MK_LBUTTON)))return 0;
            if(v.clicked&&std::abs(p.x-v.down.x)<4&&std::abs(p.y-v.down.y)<4)return 0;
            v.clicked=false;
            float dx=float(p.x-v.last.x),dy=float(p.y-v.last.y);
            if(v.drag>=3&&v.region){
                auto k=v.drag-3;
                double u=(p.x-v.down.x)*v.dragX+(p.y-v.down.y)*v.dragY;
                double den=v.dragFactor-u*(v.dragFactor-1);
                if(den>1e-6)try{
                    v.region->center[k]=v.beforeDrag[k]+.16*v.span(k)*u/den;
                    v.previewRegion();
                    auto& c=v.region->center;
                    v.label(23,L"XYZ  "+number(c[0],10)+L"   "+number(c[1],10)+L"   "+number(c[2],10));
                }catch(...){v.region->center=v.beforeDrag;try{v.previewRegion();v.label(23,v.region->name);}catch(...){}}
                return 0;
            }
            if(v.drag==1){
                v.camera.yaw+=dx*.009f;
                v.camera.pitch=std::clamp(v.camera.pitch+dy*.009f,-1.57f,1.57f);
            }else{
                RECT r{};GetClientRect(h,&r);
                v.camera.x+=2*dx/std::max(1L,r.right);v.camera.y-=2*dy/std::max(1L,r.bottom);
            }
            v.last=p;v.redraw();
        }return 0;
        case WM_MOUSEWHEEL:v.zoom(std::pow(1.12f,GET_WHEEL_DELTA_WPARAM(w)/120.f));return 0;
        case WM_KEYDOWN:if(w==VK_ESCAPE&&v.drag>=3){ReleaseCapture();return 0;}if(w==VK_HOME){v.reset();return 0;}break;
        }
        return DefSubclassProc(h,m,w,l);
    }

    void layout(){
        RECT r{};GetClientRect(win,&r);
        const int dpi=GetDpiForWindow(win);
        if(!item(25)||!r.right||!r.bottom)return;
        if(layoutWidth==r.right && layoutHeight==r.bottom && layoutDpi==dpi)return;
        const bool scaleChanged=layoutDpi!=dpi;
        int oldWidth=layoutWidth;
        layoutWidth=r.right;layoutHeight=r.bottom;layoutDpi=dpi;
        int x=r.right-dip(278),g=dip(12),cw=dip(264);
        int line=std::clamp((int(r.bottom)-2*g)/16,dip(24),dip(38));
        const int inspectorHeight=16*line+2*g;
        if(inspectorHeight>r.bottom)cw-=GetSystemMetricsForDpi(SM_CXVSCROLL,dpi);
        HDWP batch=BeginDeferWindowPos(48);
        auto arrange=[&](bool deferred){
            auto place=[&](HWND child,int left,int top,int width,int height){
                constexpr UINT flags=SWP_NOZORDER|SWP_NOACTIVATE;
                if(!deferred)SetWindowPos(child,nullptr,left,top,width,height,flags);
                else if(batch)batch=DeferWindowPos(batch,child,nullptr,left,top,width,height,flags);
            };
            int width=std::max(1,x-2*g);
            int col=std::min(dip(124),(width-3*g)/4);
            bool moveFields=scaleChanged||col!=std::min(dip(124),(oldWidth-dip(278)-5*g)/4);
            for(int k=0;k<3;k++){
                if(moveFields)for(int j=0;j<4;j++)place(item(30+4*k+j),g+j*(col+g),dip(68+32*k),col,dip(28));
                place(item(44+k),g,r.bottom-dip(109-24*k),width,dip(23));
            }
            place(item(43),g,dip(39),width,dip(26));
            place(item(42),g,dip(165),width,dip(26));
            int top=dip(math||axisEditor?196:46);
            int height=std::max(1,int(r.bottom)-top-dip(114));
            place(item(77),g,top,width,height);
            place(canvas,g,top,width,height);
            place(item(23),g,g,std::max(1,width-dip(264)),dip(26));
            place(item(63),g+width-dip(260),g,dip(124),dip(26));
            place(item(62),g+width-dip(132),g,dip(132),dip(26));
            place(item(25),g,r.bottom-dip(31),r.right-2*g,dip(27));
            place(item(47),g,r.bottom-dip(31),r.right-2*g,dip(27));
            if(moveFields)for(int j=0;j<3;j++){
                place(item(58+j),g,dip(68+j*32),col+g,dip(27));
                place(item(53+2*j),2*g+col,dip(68+j*32),col,dip(27));
                if(j<2)place(item(54+2*j),3*g+col*2,dip(68+j*32),col,dip(27));
            }
            place(panel,x,0,dip(264),r.bottom);
        };
        arrange(true);
        if(!batch||!EndDeferWindowPos(batch))arrange(false);
        {
            SCROLLINFO si{sizeof(si),SIF_RANGE|SIF_PAGE|SIF_POS,0,inspectorHeight-1,UINT(r.bottom),0};
            SetScrollInfo(panel,SB_VERT,&si,TRUE);
            auto place=[](HWND h,int left,int top,int width,int height){
                SetWindowPos(h,nullptr,left,top,width,height,SWP_NOZORDER|SWP_NOACTIVATE);
            };
            x=0;
            for(int id=9;id<=22;id++){
                bool combo=id==9||(id>=11&&id<=14)||id==17;
                place(item(id),x,g+(id-9)*line,id==20||id==10?(cw-g)/2:cw,combo?dip(260):line-dip(4));
            }
            for(int i=0;i<3;i++)place(item(50+i),x,g+(3+i)*line,cw,line-dip(4));
            place(item(61),x,g+3*line,cw,line-dip(4));
            place(item(28),x+(cw+g)/2,g+line,(cw-g)/2,dip(180));
            place(item(26),x+(cw+g)/2,g+11*line,(cw-g)/2,line-dip(4));
            place(item(27),x,g+15*line,cw,line-dip(4));
            place(item(24),x,g+14*line,cw,line-dip(4));
        }
    }
    void setFont(){
        auto old=font;
        font=CreateFontW(-dip(15),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        for(int i=9;i<=63;i++)if(item(i))SendMessageW(item(i),WM_SETFONT,WPARAM(font),TRUE);
        if(old)DeleteObject(old);
    }
    void init(const std::string& preferredSource,const std::string& preferredZ){
        wchar_t enabled[2]{};
        if(GetEnvironmentVariableW(L"BASICS_3D_TRACE",enabled,2)==1&&enabled[0]==L'1')
            trace.open("resize.csv",std::ios::app);
        panel=CreateWindowExW(WS_EX_CONTROLPARENT,L"STATIC",L"",WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN|WS_VSCROLL,
            0,0,1,1,win,HMENU(7),GetModuleHandleW(nullptr),nullptr);
        if(!panel||!SetWindowSubclass(panel,forward,1,0))throw std::runtime_error("panel");
        auto child=[&](int id,const wchar_t* type,const wchar_t* title,DWORD flags){
            HWND h=CreateWindowExW(0,type,title,WS_CHILD|WS_VISIBLE|flags,0,0,1,1,side(id)?panel:win,
                reinterpret_cast<HMENU>(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
            if(!h)throw std::runtime_error("control");
            if(id!=8)UI::Native::ApplyControl(h);
            return h;
        };
        canvas=child(8,L"STATIC",L"",SS_NOTIFY|WS_TABSTOP);
        if(!SetWindowSubclass(canvas,input,1,DWORD_PTR(this)))throw std::runtime_error("canvas");
        auto button=[&](int id,const wchar_t* title,DWORD style=0){
            child(id,L"BUTTON",title,WS_TABSTOP|style);
        };
        button(10,zh?L"預設曲面":L"Demo surface");
        for(int i:{9,11,12,13,14,17,28})child(i,L"COMBOBOX",L"",WS_TABSTOP|WS_VSCROLL|CBS_DROPDOWNLIST);
        add(28,zh?L"自動點徑":L"Auto size");
        for(auto size:{1,3,5})add(28,std::to_wstring(size)+L" px");
        choose(28,0);
        std::erase_if(ids,[&](const auto& id){
            auto r=registry.Resolve(id);
            return !r||!SupportsDataset(*r);
        });
        for(auto& id:ids){
            auto r=registry.Resolve(id);
            add(11,r->analysis.empty()||r->displayName.starts_with(L"PCA")?r->displayName:L"PCA · "+r->displayName);
        }
        add(11,zh?L"曲面   z = f(x,y)":L"Surface   z = f(x,y)");
        add(11,zh?L"參數曲線   x(t), y(t), z(t)":L"Curve   x(t), y(t), z(t)");
        child(47,L"STATIC",L"",SS_OWNERDRAW);
        for(int i=50;i<=57;i++)child(i,L"EDIT",std::array{L"cos(t)",L"sin(t)",L"t",L"-3",L"3",L"-3",L"3",L"65"}[i-50],WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
        child(61,L"EDIT",L"sin(x)*cos(y)",WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
        for(int i:{58,59,60})child(i,L"STATIC",L"Y min / max",SS_NOPREFIX);
        auto preferred=std::find(ids.begin(),ids.end(),Application::DatasetId{preferredSource});
        if(!preferredSource.empty()&&preferred==ids.end())throw std::invalid_argument("Unsupported 3D source");
        choose(11,preferredSource.empty()?0:int(preferred-ids.begin()));
        button(15,zh?L"載入散點":L"Load points");
        button(16,zh?L"取消載入":L"Cancel loading");
        add(17,zh?L"透視投影":L"Perspective");add(17,zh?L"正交投影":L"Orthographic");choose(17,0);
        button(18,zh?L"座標軸  X 紅  Y 綠  Z 藍":L"Axes   X red   Y green   Z blue",BS_AUTOCHECKBOX);
        button(19,zh?L"參考網格":L"Reference grid",BS_AUTOCHECKBOX);
        choose(17,camera.ortho);
        CheckDlgButton(panel,18,camera.axes);CheckDlgButton(panel,19,camera.grid);
        button(26,zh?L"適應資料":L"Fit data");
        button(27,zh?L"套用目前場景並關閉":L"Apply shown scene and close");
        ShowWindow(child(77,L"STATIC",L"",SS_OWNERDRAW),SW_HIDE);
        button(63,zh?L"工具與分析 ▾":L"3D tools ▾");
        button(62,zh?L"查看來源列":L"Inspect row");
        EnableWindow(item(62),FALSE);
        for(int k=0;k<3;k++){
            auto& a=preset.axes[k];
            int i=30+4*k;
            button(i,(std::wstring(1,wchar_t('X'+k))+L" log₁₀").c_str(),BS_AUTOCHECKBOX);
            CheckDlgButton(win,i,a.log);
            for(int j=1;j<4;j++)child(i+j,L"EDIT",L"",WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
            if(a.custom){label(i+1,number(a.lo,17));label(i+2,number(a.hi,17));}
            label(i+3,a.label);
        }
        button(42,zh?L"等單位縮放（限線性軸）":L"Equal unit scale (linear axes only)",BS_AUTOCHECKBOX);
        CheckDlgButton(win,42,preset.equal);
        for(int i=43;i<=46;i++)child(i,L"STATIC",L"",SS_NOPREFIX|SS_ENDELLIPSIS);
        label(43,zh?L"散點 · 下限 / 上限 / 軸名與單位（空白自動）":L"Points · Min / Max / Label + unit (blank = auto)");
        button(20,zh?L"重設視角":L"Reset camera");
        for(int i:{21,22,23,24,25})child(i,L"STATIC",L"",SS_NOPREFIX|SS_ENDELLIPSIS);
        surfaceInfo();populate();setFont();
        SetWindowTextW(win,zh?L"Basic_S   /   三維科學視覺化":L"Basic_S   /   Scientific 3D");

        layout();
        if(!preferredSource.empty()){
            if(!preferredZ.empty()){
                auto z=std::find(columns.begin(),columns.end(),preferredZ);
                if(z==columns.end())throw std::invalid_argument("Missing simulation frame");
                choose(14,int(z-columns.begin()));
                label(22,zh?L"已對應目前影格 · 全格點，未套用篩選":L"Current frame · all cells, unfiltered");
                return;
            }
            label(22,zh?L"來源資料全表 · 請確認 XYZ 後載入，未套用二維篩選。":L"Full source · check XYZ before loading. No 2D filters.");
            return;
        }
        try{restore();}catch(...){
            restoring=false;
            label(22,zh?L"來源失效，請重新選擇":L"Stale source. Select again.");
        }
    }
    void surfaceInfo(){
        ticks();
        label(23,L"z = sin(x) cos(y)    ·    X, Y ∈ [−π, π]    ·    Δ = π/32");
        current={};EnableWindow(item(62),FALSE);
        label(21,zh?L"4,225 頂點   ·   8,192 三角形":L"4,225 vertices   ·   8,192 triangles");
        label(22,L"");
    }
    static INT_PTR CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
        auto self=reinterpret_cast<View*>(GetWindowLongPtrW(h,DWLP_USER));
        if(m==WM_NCDESTROY && shell==h)shell=nullptr;
        if(m==WM_INITDIALOG)return TRUE;
        if(!self)return FALSE;
        auto& v=*self;
        try{
            switch(m){
            case WM_GETMINMAXINFO:
                reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize={v.dip(740),v.dip(710)};return TRUE;
            case WM_DPICHANGED:{
                v.setFont();

                v.layout();return TRUE;}
            case WM_SIZE:if(v.canvas && w!=SIZE_MINIMIZED){
                auto begin=Clock::now();v.layout();v.sample("layout",begin);v.redraw();v.sample("size",begin);
            }return TRUE;
            case WM_CTLCOLOREDIT:case WM_CTLCOLORDLG:case WM_CTLCOLORSTATIC:case WM_CTLCOLORLISTBOX:{
                auto dc=reinterpret_cast<HDC>(w);
                SetTextColor(dc,UI::Current::Text);SetBkColor(dc,UI::Current::Panel);
                SetDCBrushColor(dc,UI::Current::Panel);return INT_PTR(GetStockObject(DC_BRUSH));}
            case WM_DRAWITEM:if(w==77){v.plotResiduals(*reinterpret_cast<DRAWITEMSTRUCT*>(l));return TRUE;}if(w==47){
                auto& di=*reinterpret_cast<DRAWITEMSTRUCT*>(l);
                int state=SaveDC(di.hDC);
                SetDCBrushColor(di.hDC,UI::Current::Panel);
                FillRect(di.hDC,&di.rcItem,HBRUSH(GetStockObject(DC_BRUSH)));
                SetTextColor(di.hDC,UI::Current::Text);SetBkMode(di.hDC,TRANSPARENT);
                SelectObject(di.hDC,v.font);
                int x=0;
                for(int j=0;j<9;j++)if(v.scene.groups[j]){
                    unsigned rgb=palette[j];
                    SetDCBrushColor(di.hDC,RGB(rgb>>16,rgb>>8,rgb));
                    RECT box{x,v.dip(6),x+v.dip(13),v.dip(19)};
                    FillRect(di.hDC,&box,HBRUSH(GetStockObject(DC_BRUSH)));
                    auto text=(j?std::to_wstring(j):L"NA")+L" · "+std::to_wstring(v.scene.groups[j]);
                    if(!v.scene.series.empty()&&j>0&&j<=2)text=v.scene.seriesNames[j-1].substr(0,16)+L" · "+std::to_wstring(v.scene.groups[j]);
                    TextOutW(di.hDC,box.right+v.dip(4),v.dip(2),text.c_str(),int(text.size()));
                    SIZE extent{};GetTextExtentPoint32W(di.hDC,text.c_str(),int(text.size()),&extent);
                    x=box.right+v.dip(17)+extent.cx;
                }
                RestoreDC(di.hDC,state);return TRUE;
            }break;
            case WM_COMMAND:
                if(LOWORD(w)==183&&!v.math){
                    v.axisEditor=!v.axisEditor;
                    for(int i=30;i<=43;++i)ShowWindow(v.item(i),v.axisEditor?SW_SHOWNA:SW_HIDE);
                    v.layoutHeight=-1;v.layout();v.redraw();return TRUE;
                }
                if(LOWORD(w)==182){
                    if(v.following)v.detachClock();
                    else if(v.canFollow()&&!v.busy()&&!v.link.presented().empty()&&SetTimer(h,2,32,nullptr)){
                        v.following=true;
                        if(!v.link.running())v.link.play(true);
                    }
                    return TRUE;
                }
                if(v.following&&(HIWORD(w)==CBN_SELCHANGE||HIWORD(w)==EN_SETFOCUS||
                    (HIWORD(w)==BN_CLICKED&&LOWORD(w)!=63)))v.detachClock();
                if(HIWORD(w)==EN_SETFOCUS&&LOWORD(w)>=50&&LOWORD(w)<=52)v.curveTarget=LOWORD(w);
                if(LOWORD(w)>2000&&LOWORD(w)<=2400&&!v.busy()){
                    try{
                        auto rec=v.registry.Resolve(v.savedRegions.at(LOWORD(w)-2001));
                        if(!rec||!v.matches(v.current)||!v.current.second.empty())throw 1;
                        for(int k=0;k<3;++k)if(v.current.type&&(v.loaded.axes[k].log||v.span(k)<=0))throw 1;
                        auto r=RestoreRegion(*rec,v.registry,v.current,v.scene);
                        r.wire([&](Point a,Point b,unsigned c){v.mapRegion(a,c);v.mapRegion(b,c);});
                        if(!v.region)v.overlayBase=v.scene.overlay.size();
                        v.region=std::move(r);v.previewRegion();
                        v.label(23,v.region->name+L" · n="+std::to_wstring(v.region->selection.size()));
                    }catch(...){v.label(22,v.zh?L"來源、區域或成員不符，請檢查版本及顯示範圍":L"Check region, XYZ mapping, revision and visible members");}
                    return TRUE;
                }
                switch(LOWORD(w)){
                case IDCANCEL:if(v.drag>=3){ReleaseCapture();return TRUE;}v.close();return TRUE;
                case 10:if(!v.busy()){v.residualPlot(false);v.dropRegion();v.scene=DefaultSurface();++v.generation;v.surfaceInfo();v.reset();}return TRUE;
                case 11:if(HIWORD(w)==CBN_SELCHANGE)v.populate();return TRUE;
                case 15:v.start();return TRUE;
                case 16:v.cancel.request_stop();return TRUE;
                case 17:case 18:case 19:v.redraw();return TRUE;
                case 20:v.renderer.blocked=false;v.reset();SetFocus(v.canvas);return TRUE;
                case 26:v.camera.fit();v.redraw();SetFocus(v.canvas);return TRUE;
                case 27:if(v.region)SendMessageW(h,WM_COMMAND,95,0);else v.save();return TRUE;
                case 78:if(!v.busy()&&v.current.model.kind)v.residualPlot(!IsWindowVisible(v.item(77)));return TRUE;
                case 79:if(!v.busy()&&v.scene.analysis&&v.scene.analysis->model.space==1){
                    try{
                        auto& s=v.scene.analysis->stats;
                        auto n=s.normal();
                        auto info=L"n · (XYZ − mean) = 0\nn = "+number(n[0])+L", "+number(n[1])+L", "+number(n[2]);
                        if(v.scene.picked<v.scene.values.size())info+=L"\nd⊥ = "+number(s.orthogonal(v.scene.values[v.scene.picked]));
                        MessageBoxW(h,info.c_str(),v.zh?L"正交平面 · 原始單位":L"Orthogonal plane · raw units",MB_OK);
                    }catch(const std::invalid_argument& ex){MessageBoxW(h,Wide(ex.what()).c_str(),L"TLS",MB_OK);}
                }return TRUE;
                case 90:case 91:case 92:
                    if(!v.busy())v.newRegion(LOWORD(w)-90);return TRUE;
                case 99:if(!v.busy()&&v.current.type==1&&!v.region)v.editRegion(true);return TRUE;
                case 97:if(!v.busy())v.listRegions();return TRUE;
                case 93:if(!v.busy()&&v.region)v.editRegion();return TRUE;
                case 94:if(!v.busy()&&v.region){v.region->visible=!v.region->visible;v.previewRegion();}return TRUE;
                case 95:case 98:if(!v.busy()&&v.region&&v.matches(v.current)){
                    if(LOWORD(w)==98&&MessageBoxW(h,v.zh?
                        L"新增變換座標表？以成員包圍盒中點為原點，逐軸縮放，依 X、Y、Z 旋轉，移到區域中心。尺寸不參與此變換。僅適用於相容的數值座標。":
                        L"Create transformed coordinates? Scale about member box midpoint, rotate X/Y/Z, then place at region center. Dimensions excluded. Use compatible numerical axes only.",
                        L"XYZ",MB_OKCANCEL|MB_DEFBUTTON2)!=IDOK)return TRUE;
                    std::string key;
                    for(unsigned i=1;;++i){
                        key="region.v1."+std::to_string(i);
                        if(!v.registry.Resolve({key})&&!v.registry.Resolve({key+".members"})&&!v.registry.Resolve({key+".affine"}))break;
                    }
                    auto data=std::make_shared<RegionOutput>(AggregateRegion(*v.region,v.scene,key,LOWORD(w)==98));
                    v.save();if(v.apply)v.destination.region=std::move(data);
                }return TRUE;
                case 96:v.dropRegion();v.select(SIZE_MAX);return TRUE;
                case 63:if(!v.busy())v.actions();return TRUE;
                case ConstructMenu:case OrthogonalMenu:case GeometryMenu:case MotionMenu:case NumericalMenu:
                    if(!v.busy()){
                        v.save();
                        if(v.apply)v.destination.nextTool=LOWORD(w);
                    }
                    return TRUE;
                case 86:
                    MessageBoxW(v.win,L"sin(x)  cos(x)  tan(x)  asin(x)  acos(x)  atan(x)  atan2(y,x)  [rad]\n"
                     L"sinh(x)  cosh(x)  tanh(x)  asinh(x)  acosh(x)  atanh(x)\n"
                     L"exp(x)  ln(x)  log(x) = log10(x)  sqrt(x)  abs(x)  pow(x,y)  min(x,y)  max(x,y)  pi  e\n\n"
                     L"gain*sin(x+t)*cos(y);gain=2;t=0.5   |   x(t) = r*cos(t);r=3\n"
                     L"log1p(x): x > -1   expm1(x)   cbrt(x)   log2(x): x > 0\n"
                     L"asin, acos: [-1,1]   acosh: [1,∞)   atanh: (-1,1)   atan2: (y,x) ≠ (0,0)\n"
                     L"z = sin(x)*cos(y)    |    pow(x,2)+pow(y,2)    |    atan2(y,1)\n"
                     L"acosh(x): x ≥ 1    atanh(x): |x| < 1    ln, log: x > 0",
                     v.zh?L"函數說明（弧度）":L"Supported functions (radians)",MB_OK);return TRUE;
                case 64:case 65:case 66:if(!v.busy())v.start(LOWORD(w));return TRUE;
                case 67:if(!v.busy())v.report();return TRUE;
                case 68:case 69:
                    if(!v.busy()&&v.scene.analysis){
                        if(LOWORD(w)==68)v.current.model.residuals=!v.current.model.residuals;
                        else v.ellipsoid=!v.ellipsoid;
                        v.dropRegion();Overlay(v.scene,v.current.samples,v.ellipsoid,v.current.model.residuals);
                        ++v.generation;v.redraw();
                    }
                    return TRUE;
                case 70:case 71:case 72:case 73:v.space=LOWORD(w)-70;return TRUE;
                case 74:case 75:case 76:v.mesh=(16u<<(LOWORD(w)-74))+1;return TRUE;
                case 62:if(!v.busy())v.inspect();return TRUE;
                }break;
            case WM_TIMER:
                if(h!=Mounted())return TRUE;
                if(w==2){try{v.followTick();}catch(...){v.detachClock();v.label(22,v.zh?L"同步中止":L"Link stopped");}return TRUE;}
                if(w==1){v.finish();return TRUE;}break;
            case WM_CLOSE:v.close();return TRUE;
            case WM_DESTROY:v.close();v.renderer.active.reset();return TRUE;
            }
        }catch(const std::invalid_argument&){
            v.label(22,v.math?(v.zh?L"檢查範圍及整數取樣數":L"Check range and integer N"):v.zh?L"檢查上下限、正值與等比例":L"Check limits, log > 0, equal scale");
        }catch(...){
            v.label(22,v.zh?L"無法完成操作":L"Operation failed");
        }
        return FALSE;
    }
    ~View(){
        detachClock();
        cancel.request_stop();
        if(job.valid())job.wait();
        renderer.active.reset();
        if(win && shell==win){
            KillTimer(win,1);
            SetWindowLongPtrW(win,DWLP_USER,0);
            while(auto child=GetWindow(win,GW_CHILD)){
                if(!DestroyWindow(child)){DestroyWindow(win);break;}
            }
        }
        if(font)DeleteObject(font);
    }
};
}
namespace {
thread_local std::unique_ptr<View> page;
thread_local uint64_t epoch{};
thread_local bool mounted{};
thread_local HWND lastFocus{};
}
HWND Mounted(){return mounted?shell:nullptr;}
void Suspend(){
    if(!mounted)return;
    mounted=false;
    auto& view=*page;
    view.detachClock();
    ++view.serial;
    view.cancel.request_stop();
    KillTimer(shell,1);
    lastFocus=IsChild(shell,GetFocus())?GetFocus():view.canvas;
    if(IsChild(shell,GetCapture()))ReleaseCapture();
    ShowWindow(shell,SW_HIDE);
}
void DisposeView(){
    Suspend();
    page.reset();
    if(shell)DestroyWindow(shell);
    shell=nullptr;
    lastFocus=nullptr;
}
bool Finish(Settings& settings,Locate& where,uint64_t revision){
    if(!mounted||!page->closing)return false;
    const bool valid=epoch==revision;
    if(valid)where=page->destination;
    const bool apply=valid&&page->apply;
    if(apply)settings=page->preset;
    DisposeView();
    return apply;
}
void Mount(HWND owner,const Application::DatasetRegistry& registry,bool zh,const Settings& preset,
           uint64_t revision,std::string preferredSource,std::string preferredZ,FieldLink link,int top){
    try{
        RECT r{};GetClientRect(owner,&r);
        bool reuse=page&&shell&&epoch==revision && &page->registry==&registry&&page->zh==zh&&
            !page->closing&&(preferredSource.empty()||(page->current.source==preferredSource&&
                (preferredZ.empty()||page->current.columns[2]==preferredZ)));
        if(!reuse){
            DisposeView();
            page.reset(new View{registry,zh});
            auto& v=*page;
            epoch=revision;v.preset=preset;v.camera=preset.camera;
            struct alignas(4) Template {DLGTEMPLATE header;WORD menu,cls,title;} dlg{};
            dlg.header.style=WS_CHILD|WS_CLIPSIBLINGS|WS_CLIPCHILDREN|DS_CONTROL;
            dlg.header.cx=450;dlg.header.cy=320;
            shell=CreateDialogIndirectParamW(GetModuleHandle(nullptr),&dlg.header,owner,View::proc,0);
            if(!shell)throw std::runtime_error("3D child");
            v.win=shell;
            SetWindowLongPtrW(shell,DWLP_USER,LPARAM(&v));
            SetWindowPos(shell,HWND_TOP,0,top,r.right,(std::max)(1L,r.bottom-top),0);
            v.link=std::move(link);
            v.init(preferredSource,preferredZ);
            if(v.link.presented)v.label(22,zh?L"載入 XYZ 後從工具選單同步時間軸":L"Load XYZ, then use Tools to link playback");
        }else if(!preferredSource.empty())page->link=std::move(link);
        mounted=true;
        SetWindowPos(shell,HWND_TOP,0,top,r.right,(std::max)(1L,r.bottom-top),SWP_SHOWWINDOW);
        if(page->busy()&&!SetTimer(shell,1,50,nullptr)){page->job.wait();page->finish();}
        SetFocus(lastFocus&&IsChild(shell,lastFocus)&&IsWindowEnabled(lastFocus)?lastFocus:page->canvas);
        page->redraw();
    }catch(...){
        DisposeView();
        MessageBoxW(owner,zh?L"無法啟動三維檢視":L"Cannot open 3D view",L"Basic_S",MB_ICONERROR);
    }
}
}
