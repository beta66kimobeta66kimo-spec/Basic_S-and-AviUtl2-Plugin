// SPDX-License-Identifier: GPL-3.0-only
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Standalone/ScientificView.h"
#include "Application/EditorApplicationServices.h"
#include "Application/MathematicalModel.h"
#include "Standalone/ScientificResults.h"
#include "Standalone/ScientificRenderer.h"
#include "Workflow/WorkspaceAppearance.h"
#include "ShellSurfaces.h"
#include <future>
#include <charconv>
#include <windowsx.h>
#include <fstream>

namespace Scientific3D {
namespace {
using namespace ScientificData;
using Clock=std::chrono::steady_clock;
namespace UI=Workflow::WorkspaceUI;
thread_local HWND simulationShell{};
std::wstring fmt(double x,int precision=6){
    std::wostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(precision)<<x;return out.str();
}
struct Preview {
    SolverResult result;
    Scene path;
    double lo[2]{},hi[2]{};
};
Preview prepare(Simulation cfg,std::optional<ModelSpec> model,std::optional<Application::DatasetReadSnapshot> saved,
                std::stop_token token,std::atomic<unsigned>& progress){
    Preview p;
    p.result=model?RunModel(*model,saved,token,&progress):saved?RestoreRun(cfg,*saved,token):Solve(cfg,token,&progress);
    if(!p.result.output)return p;
    auto& ts=p.result.series();
    auto& rows=ts.snapshot().Dataset().rows;
    for(size_t i=0;i<ts.size();++i){
        if(token.stop_requested())throw std::runtime_error("cancel");
        for(int j=0;j<int(ts.snapshot().Dataset().columns.size())-1;++j){
            double x=rows[i].cells[j+1].value;
            if(!i)p.lo[j]=p.hi[j]=x;
            p.lo[j]=std::min(p.lo[j],x);p.hi[j]=std::max(p.hi[j],x);
        }
    }
    if(cfg.oscillator||(model&&ts.snapshot().Dataset().columns.size()==3&&p.lo[0]<p.hi[0]&&p.lo[1]<p.hi[1])){
        p.path=TimeCloud(p.result,cfg.oscillator?"v":"y",token);
        p.path.curve=true;
        // One continuous strip. Never feed unordered scatter sampling to a strip.
        p.path.rowIds.clear();
        p.path.vertices.front().kind=4;p.path.vertices.back().kind=5;
    }
    return p;
}
struct Panel {
    Application::LiveDocumentController& live;
    const Application::DatasetRegistry& registry;
    bool zh;
    Simulation cfg;
    uint64_t revision;
    std::optional<ModelSpec> model;
    std::string input(int id){
        wchar_t b[482]{};
        if(GetWindowTextLengthW(item(id))>480)throw std::invalid_argument("length");
        GetWindowTextW(item(id),b,482);
        std::string out;
        for(auto c:b){if(!c)break;if(c<32||c>126)throw std::invalid_argument("ASCII");out+=char(c);}
        return out;
    }
    void fillModel(){
        if(!model)return;
        changing=true;choose(10,2);choose(20,0);
        int id=15;
        for(auto p:{&model->initial,&model->equations,&model->parameters})
            label(id++,std::wstring(p->begin(),p->end()));
        changing=false;layout();title();
    }
    HWND win{},canvas{};
    HFONT font{};
    HBITMAP plot{};
    RenderSession device;
    std::future<Preview> task;
    std::stop_source cancel;
    std::atomic<unsigned> progress{};
    Preview preview;
    SolverResult previous;
    double previousLow[2]{},previousHigh[2]{};
    bool comparable()const{
        if(model||!ready()||cfg.space||!previous.output||previous.model!=preview.result.model)return false;
        auto& a=previous.series();auto& b=preview.result.series();
        return a.measure().unit==b.measure().unit&&a.clockColumn().unit==b.clockColumn().unit&&
            a.at(0)==b.at(0)&&a.at(a.size()-1)==b.at(b.size()-1);
    }
    bool fresh=false,playing=false,changing=false;
    Clock::time_point last;
    double playOrigin=0;
    POINT mouse{};
    size_t index=0;
    uint64_t generation=0;
    std::ofstream trace;
    bool closing=false,accepted=false;
    void close(){
        closing=true;cancel.request_stop();KillTimer(win,1);KillTimer(win,2);KillTimer(win,3);
        if(IsWindow(win))PostMessageW(GetParent(win),WM_COMMAND,FinishModel,LPARAM(win));
    }
    ~Panel(){
        cancel.request_stop();if(task.valid())task.wait();device={};clearPlot();
        if(win&&win==simulationShell){
            closing=true;
            KillTimer(win,1);KillTimer(win,2);KillTimer(win,3);
            SetWindowLongPtrW(win,DWLP_USER,0);
            while(auto child=GetWindow(win,GW_CHILD)){
                if(!DestroyWindow(child)){DestroyWindow(win);break;}
            }
        }
        if(font)DeleteObject(font);
    }
    HWND item(int i)const{return GetDlgItem(win,i);}
    int u(int v){return UI::Scale(v,GetDpiForWindow(win));}
    void label(int i,const std::wstring& s){SetWindowTextW(item(i),s.c_str());}
    void choose(int i,int j){SendMessageW(item(i),CB_SETCURSEL,j,0);}
    int choice(int i)const{return int(SendMessageW(item(i),CB_GETCURSEL,0,0));}
    void clearPlot(){if(plot)DeleteObject(plot);plot=nullptr;}
    bool ready()const{return preview.result.output.has_value();}
    uint64_t motionRow{};
    bool spatial()const{return cfg.space||(model&&ready()&&choice(20)==1&&!preview.path.vertices.empty());}
    bool busy(){return task.valid();}
    void paint(){InvalidateRect(canvas,nullptr,FALSE);}
    double field(int i){
        char b[100]{};
        if(GetWindowTextLengthW(item(i))>90)throw std::invalid_argument("input");
        int n=GetWindowTextA(item(i),b,100);
        double x;
        auto r=std::from_chars(b,b+n,x);
        if(r.ec!=std::errc{}||r.ptr!=b+n||!std::isfinite(x))throw std::invalid_argument("input");
        return x;
    }
    void enable(){
        syncRate();
        for(int i=10;i<=17;i++)EnableWindow(item(i),!busy()&&(i!=16||choice(10)!=1));
        EnableWindow(item(38),choice(20)!=2&&!busy()&&comparable());
        EnableWindow(item(40),fresh&&ready()&&!busy());
        EnableWindow(item(31),ready()&&!busy()&&!spatial()&&choice(20)!=2);
        EnableWindow(item(18),!busy());EnableWindow(item(19),busy());
        for(int i=20;i<=27;i++)EnableWindow(item(i),ready()&&!busy()&&
            (i!=20||cfg.oscillator||preview.result.series().snapshot().Dataset().columns.size()==3)&&(i!=21||spatial())&&(i!=22||cfg.end>cfg.start));
    }
    void pause(){KillTimer(win,2);playing=false;label(22,zh?L"播放":L"Play");}
    bool linear(){return choice(20)!=2&&!spatial()&&IsDlgButtonChecked(win,31)==BST_CHECKED;}
    void position(double t){
        auto& series=preview.result.series();
        cfg.time=std::clamp(t,cfg.start,cfg.end);
        index=Nearest(series,cfg.time);
        double fraction=cfg.end>cfg.start?(cfg.time-cfg.start)/(cfg.end-cfg.start):0;
        SendMessageW(item(25),TBM_SETPOS,TRUE,int(std::round(fraction*10000)));
        auto text=L"t = "+fmt(cfg.time,9)+L" s   ·   "+(zh?L"最近樣本 ":L"Nearest ")+fmt(series.at(index),9)+
            L" s    "+(model?L"x = ":cfg.oscillator?L"x = ":L"y = ")+fmt(series.sample(index).value,9);
        if(model&&series.snapshot().Dataset().columns.size()==3)text+=L"   y = "+fmt(series.snapshot().Dataset().rows[index].cells[2].value,9);
        if(cfg.oscillator)text+=L"    v = "+fmt(series.snapshot().Dataset().rows[index].cells[2].value,9)+L" /s";
        if(linear()){
            auto value=LinearSample(series,cfg.time);
            if(value){
                text=L"t = "+fmt(cfg.time,9)+(zh?L" s · 線性內插 ":L" s · linear interpolation ")+fmt(*value,9);
                if(cfg.oscillator||(model&&series.snapshot().Dataset().columns.size()==3)){
                    auto& rows=series.snapshot().Dataset().rows;
                    auto j=series.seek(cfg.time);
                    double v=rows[j].cells[2].value;
                    if(j&&cfg.time!=series.at(j))v=std::lerp(rows[j-1].cells[2].value,v,
                        (cfg.time-series.at(j-1))/(series.at(j)-series.at(j-1)));
                    text+=(model?L"   y = ":L"   v = ")+fmt(v,9)+(model?L"":L" /s");
                }
            }
            paint();
        }
        label(29,text);
        if(preview.path.picked!=index){preview.path.picked=index;paint();}
    }
    void discard(){
        KillTimer(win,3);
        if(ready()){
            previous=std::move(preview.result);
            for(int j=0;j<2;++j){previousLow[j]=preview.lo[j];previousHigh[j]=preview.hi[j];}
            CheckDlgButton(win,38,BST_UNCHECKED);
        }
        pause();preview={};device={};clearPlot();enable();paint();label(29,L"");
        label(30,zh?L"參數已變更，請重新預覽":L"Parameters changed. Preview again.");
    }
    void run(bool restore){
        if(busy())return;
        discard();
        try{
            std::optional<Application::DatasetReadSnapshot> data;
            model.reset();
            if(restore){
                auto rec=registry.Resolve({cfg.id});
                if(rec&&rec->dataset.lineage.size()==1&&rec->dataset.lineage[0].transformationId.starts_with("rhs.v1|")){
                    model=ModelSpec::read(*rec);
                    model->run=cfg;fillModel();
                }
                data=registry.Capture({cfg.id});
                if(!data||data->Revision()!=cfg.revision)throw std::runtime_error("version");
            }else{
                cfg.oscillator=choice(10)==0;cfg.rk4=choice(11)==0;cfg.adaptive=choice(11)==2;
                cfg.start=field(12);cfg.end=field(13);cfg.step=field(14);
                if(choice(10)>=2){cfg.x=1;cfg.v=0;cfg.rate=1;}
                else {cfg.x=field(15);cfg.v=cfg.oscillator?field(16):0;cfg.rate=field(17);}
                cfg.time=cfg.start;cfg.space=cfg.oscillator&&choice(20)==1;
                choose(20,cfg.space);cfg.revision=1;
                for(size_t i=1;;++i){
                    cfg.id="simulation.v1."+std::to_string(i);
                    if(!registry.Resolve({cfg.id}))break;
                }
                if(!cfg.valid())throw std::invalid_argument("params");
                Numerical::Steps(options(cfg));
                if(choice(10)>=2)model=ModelSpec{cfg,input(15),input(16),input(17)};
            }
            fresh=!restore;cancel=std::stop_source{};progress=0;
            if(!SetTimer(win,1,40,nullptr))throw std::runtime_error("timer");
            task=std::async(std::launch::async,[this,s=cfg,user=model,data,token=cancel.get_token()]{
                return prepare(s,user,data,token,progress);
            });
            enable();SetFocus(item(19));label(30,zh?L"準備中…":L"Preparing…");
        }catch(...){
            KillTimer(win,1);
            label(30,restore?(zh?L"來源已變更，請重新預覽":L"Stale source. Preview again."):
                (zh?L"請檢查時間、正步長、正參數及十萬步限制":L"Check time, positive step and rate. Limit 100,000 steps."));
        }
    }
    void poll(){
        if(!busy())return;
        if(task.wait_for(std::chrono::seconds(0))!=std::future_status::ready){
            label(30,(zh?L"準備中 ":L"Preparing ")+std::to_wstring(progress.load())+L"%");return;
        }
        KillTimer(win,1);
        try{
            auto result=task.get();
            if(cancel.stop_requested()||revision!=live.Revision()||!result.result.output)
                throw std::runtime_error("discard");
            preview=std::move(result);++generation;
            auto& ts=preview.result.series();
            label(30,std::wstring(fresh?(zh?L"模擬":L"Simulation"):(zh?L"已載入快照":L"Snapshot"))+
                L" · "+(cfg.adaptive?L"RK45 ":cfg.rk4?L"RK4":L"Euler")+L" · n="+std::to_wstring(ts.size())+L" · "+
                fmt(cfg.start)+L" – "+fmt(cfg.end)+L" s"+(cfg.adaptive?L" · atol 1e-10 / rtol 1e-8":zh?L" · 固定步長，無誤差估計":L" · Fixed step, error not estimated")+
                (cfg.rk4||cfg.adaptive?L"":zh?L" · 留意累積誤差":L" · Drift possible"));
            position(cfg.time);
        }catch(...){
            label(30,cancel.stop_requested()?(zh?L"已取消":L"Cancelled"):
                model?(zh?L"檢查方程式、參數、定義域或歷史版本":L"Check equations, parameters, domain or history revision"):
                (zh?L"失敗，請檢查版本、時間精度與數值溢位":L"Failed. Check revision, time resolution or overflow."));
        }
        enable();SetFocus(item(18));
    }
    void apply(){
        if(!ready()||busy())return;
        pause();
        if(revision!=live.Revision()){label(30,zh?L"版本已變更":L"Stale document");return;}
        if(!live.BeginTransaction("Simulation").Succeeded())return;
        try{
            auto r=live.PrepareTransaction([&](auto& snapshot,std::wstring& error){
                if(fresh){
                    auto name=std::wstring(zh?L"模擬 · ":L"Simulation · ")+(model?L"ODE ":cfg.oscillator?L"x,v ":L"y ")+
                        (cfg.adaptive?L"RK45 ":cfg.rk4?L"RK4 ":L"Euler ")+std::to_wstring(std::stoull(cfg.id.substr(14)));
                    wchar_t custom[97]{};
                    GetWindowTextW(item(40),custom,97);
                    if(std::wstring_view(custom).find_first_not_of(L" \t")!=std::wstring_view::npos)name=custom;
                    auto created=snapshot.datasets.Create({{cfg.id},name,1,preview.result.series().snapshot().Dataset(),{}});
                    if(!created.Succeeded()){error=L"Simulation dataset rejected";return false;}
                }
                auto rec=snapshot.datasets.Resolve({cfg.id});
                if(!rec||rec->revision!=cfg.revision||!cfg.valid())return false;
                snapshot.datasetBindings.simulation=cfg;
                return true;
            });
            if(!r.Succeeded())throw std::runtime_error("prepare");
            auto committed=live.CommitTransaction();
            if(!committed.Succeeded()&&(fresh||committed.status!=Application::DocumentTransactionStatus::NoChange))
                throw std::runtime_error("transaction");
        }catch(...){
            live.CancelTransaction();label(30,zh?L"套用失敗，請檢查專案":L"Apply failed. Check project.");return;
        }
        accepted=true;close();
    }
    void draw(HDC dc,int w,int h){
        if(w<2||h<2)return;
        RECT bounds{0,0,w,h};
        SetDCBrushColor(dc,UI::Current::Background);
        if(ready()&&spatial()){
            if(device.Run([&](bool warp){
                if(!device.active)device.active=CreateRenderer(canvas,warp,trace.is_open(),true);
                device.active->Draw(preview.path,generation,cfg.camera,w,h,UI::Current::theme==UI::ThemeMode::Dark);
                if(trace.is_open()){
                    auto p=device.active->Profile();
                    trace<<generation<<","<<cfg.time<<","<<index<<","<<p.buffers<<","<<p.submit<<","<<p.present<<","<<p.gpu<<"\n";
                }
            }))return;
            pause();label(30,zh?L"裝置失效，請切回 2D":L"Device failure. Switch to 2D.");
        }
        if(!ready()||spatial()){
            FillRect(dc,&bounds,HBRUSH(GetStockObject(DC_BRUSH)));
            SetBkMode(dc,TRANSPARENT);SetTextColor(dc,UI::Current::Text);
            SelectObject(dc,font);
            DrawTextW(dc,zh?L"設定參數後按「計算預覽」":L"Set parameters and choose Preview",-1,&bounds,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            return;
        }
        auto& ts=preview.result.series();
        int left=u(16),width=std::max(1,w-2*left);
        auto px=[&](double t){return left+(cfg.end==cfg.start?0:int(width*((t-cfg.start)/(cfg.end-cfg.start))));};
        HDC mem=CreateCompatibleDC(dc);
        if(!mem)return;
        bool build=!plot;
        if(build)plot=CreateCompatibleBitmap(dc,w,h);
        if(!plot){DeleteDC(mem);return;}
        auto old=SelectObject(mem,plot);
        if(choice(20)==2&&ts.snapshot().Dataset().columns.size()==3){
            auto& rows=ts.snapshot().Dataset().rows;
            int margin=u(38);
            auto frac=[&](double value,int j){
                double lo=preview.lo[j],hi=preview.hi[j];
                if(lo==hi)return .5;
                double k=std::max(std::abs(lo),std::abs(hi));
                return std::isfinite(hi-lo)?(value-lo)/(hi-lo):(value/k-lo/k)/(hi/k-lo/k);
            };
            auto xy=[&](size_t n){
                return POINT{margin+int((w-2*margin)*frac(rows[n].cells[1].value,0)),
                             h-margin-int((h-2*margin)*frac(rows[n].cells[2].value,1))};
            };
            if(build){
                SetDCBrushColor(mem,UI::Current::Background);FillRect(mem,&bounds,HBRUSH(GetStockObject(DC_BRUSH)));
                SelectObject(mem,font);SetBkMode(mem,TRANSPARENT);SetTextColor(mem,UI::Current::Text);
                auto caption=std::wstring(cfg.oscillator?L"x →   v ↑":L"x →   y ↑")+L"     "+fmt(preview.lo[0])+L" … "+fmt(preview.hi[0])+L"    /    "+fmt(preview.lo[1])+L" … "+fmt(preview.hi[1]);
                TextOutW(mem,margin,u(4),caption.c_str(),int(caption.size()));
                SelectObject(mem,GetStockObject(DC_PEN));SetDCPenColor(mem,UI::Current::ControlBorder);
                MoveToEx(mem,margin,margin,nullptr);LineTo(mem,margin,h-margin);LineTo(mem,w-margin,h-margin);
                // Frozen-time field normalized in display coordinates. Domain holes stay blank.
                const double sx=preview.hi[0]-preview.lo[0],sy=preview.hi[1]-preview.lo[1];
                if(sx>0&&sy>0&&std::isfinite(sx)&&std::isfinite(sy)&&w>2*margin&&h>2*margin){
                    std::optional<CompiledModel> fn;
                    if(model)fn.emplace(*model);
                    for(int a=1;a<14;a++)for(int b=1;b<11;b++){
                        std::array<double,2> q{std::lerp(preview.lo[0],preview.hi[0],a/14.),
                                               std::lerp(preview.lo[1],preview.hi[1],b/11.)};
                        std::array<double,2> f{};
                        if(fn){
                            try{(*fn)(cfg.start,q,f);}catch(const std::domain_error&){continue;}
                        }else f={q[1],-cfg.rate*cfg.rate*q[0]};
                        double dx=f[0]/sx*(w-2*margin),dy=-f[1]/sy*(h-2*margin);
                        double norm=std::hypot(dx,dy);if(!std::isfinite(norm)||norm==0)continue;
                        dx/=norm;dy/=norm;
                        int x=margin+(w-2*margin)*a/14,y=h-margin-(h-2*margin)*b/11;
                        auto line=[&](double forward,double side){
                            LineTo(mem,x+int(u(8)*(forward*dx-side*dy)),y+int(u(8)*(forward*dy+side*dx)));
                        };
                        MoveToEx(mem,x,y,nullptr);line(1,0);line(.55,.32);line(1,0);line(.55,-.32);
                    }
                    auto note=std::wstring(zh?L"方向場（正規化） t = ":L"Normalized directions at t = ")+fmt(cfg.start)+L" s";
                    TextOutW(mem,margin,h-u(29),note.c_str(),int(note.size()));
                }
                SetDCPenColor(mem,UI::Current::Accent);
                for(size_t j=0;j<ts.size();++j){
                    POINT pt=xy(j);if(j)LineTo(mem,pt.x,pt.y);else MoveToEx(mem,pt.x,pt.y,nullptr);
                }
            }
            BitBlt(dc,0,0,w,h,mem,0,0,SRCCOPY);
            SelectObject(mem,old);DeleteDC(mem);
            POINT pt=xy(index);int radius=u(5);
            auto brush=SelectObject(dc,GetStockObject(DC_BRUSH));SetDCBrushColor(dc,RGB(225,103,50));
            Ellipse(dc,pt.x-radius,pt.y-radius,pt.x+radius,pt.y+radius);
            SelectObject(dc,brush);return;
        }
        if(build){
            SetDCBrushColor(mem,UI::Current::Background);
            FillRect(mem,&bounds,HBRUSH(GetStockObject(DC_BRUSH)));
            SelectObject(mem,font);SetBkMode(mem,TRANSPARENT);
            const int states=int(ts.snapshot().Dataset().columns.size())-1;
            int band=h/states;
            for(int j=0;j<states;j++){
                auto lo=preview.lo[j],hi=preview.hi[j];
                bool compare=comparable()&&IsDlgButtonChecked(win,38)==BST_CHECKED;
                if(compare){lo=std::min(lo,previousLow[j]);hi=std::max(hi,previousHigh[j]);}
                int top=j*band+u(34),height=std::max(1,band-u(62));
                SetTextColor(mem,UI::Current::Text);
                auto& col=ts.snapshot().Dataset().columns[j+1];
                auto title=std::wstring(col.id.begin(),col.id.end())+L" ["+std::wstring(col.unit->begin(),col.unit->end())+L"]"+L"     "+fmt(lo)+L" … "+fmt(hi);
                if(compare)title+=(zh?L"    橙 · 上次 ":L"    Orange · previous ")+std::wstring(previous.method.begin(),previous.method.end());
                TextOutW(mem,left,j*band+u(6),title.c_str(),int(title.size()));
                auto ticks=fmt(cfg.start)+L" s     →     "+fmt(cfg.end)+L" s";
                TextOutW(mem,left,top+height+u(3),ticks.c_str(),int(ticks.size()));
                SelectObject(mem,GetStockObject(DC_PEN));SetDCPenColor(mem,UI::Current::ControlBorder);
                MoveToEx(mem,left,top,nullptr);LineTo(mem,left,top+height);LineTo(mem,left+width,top+height);
                std::array<POINT,2048> strip{};
                size_t count=0;
                for(int traceIndex=compare?1:0;traceIndex>=0;--traceIndex){
                auto& series=traceIndex?previous.series():ts;
                auto& sourceRows=series.snapshot().Dataset().rows;
                count=0;
                auto pen=CreatePen(PS_SOLID,u(2),traceIndex?RGB(210,130,35):j?RGB(34,163,154):UI::Current::Accent);
                auto prev=SelectObject(mem,pen);
                double scale=std::max(std::abs(lo),std::abs(hi));
                for(size_t i=0;i<series.size();++i){
                    auto v=sourceRows[i].cells[1+j].value;
                    auto fraction=hi==lo?.5:std::isfinite(hi-lo)?(hi-v)/(hi-lo):(hi/scale-v/scale)/(hi/scale-lo/scale);
                    int x=px(series.at(i)),y=top+int(fraction*height);
                    if(!count||strip[count-1].x!=x||strip[count-1].y!=y)strip[count++]={x,y};
                    if(count==strip.size()){
                        Polyline(mem,strip.data(),int(count));strip[0]=strip.back();count=1;
                    }
                    if(series.size()==1)Ellipse(mem,x-3,y-3,x+3,y+3);
                }
                if(count>1)Polyline(mem,strip.data(),int(count));
                SelectObject(mem,prev);DeleteObject(pen);
                }
            }
        }
        BitBlt(dc,0,0,w,h,mem,0,0,SRCCOPY);
        SelectObject(mem,old);DeleteDC(mem);
        SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,RGB(225,103,50));
        int x=px(linear()?cfg.time:ts.at(index));MoveToEx(dc,x,0,nullptr);LineTo(dc,x,h);
    }
    static LRESULT CALLBACK input(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR data){
        auto& p=*reinterpret_cast<Panel*>(data);
        if(m==WM_ERASEBKGND)return 1;
        if(m==WM_PAINT){
            PAINTSTRUCT ps;auto dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);
            try{p.draw(dc,r.right,r.bottom);}catch(...){p.pause();}
            EndPaint(h,&ps);return 0;
        }
        if(p.ready()&&p.spatial()){
            auto& c=p.cfg.camera;
            POINT pt{GET_X_LPARAM(l),GET_Y_LPARAM(l)};
            if(m==WM_LBUTTONDOWN){SetFocus(h);SetCapture(h);p.mouse=pt;return 0;}
            if(m==WM_LBUTTONUP&&GetCapture()==h){ReleaseCapture();return 0;}
            if(m==WM_MOUSEMOVE&&GetCapture()==h&&(w&MK_LBUTTON)){
                c.yaw+=(pt.x-p.mouse.x)*.01f;c.pitch=std::clamp(c.pitch+(pt.y-p.mouse.y)*.01f,-1.57f,1.57f);
                p.mouse=pt;p.paint();return 0;
            }
            if(m==WM_MOUSEWHEEL){
                c.zoom=std::clamp(c.zoom*(GET_WHEEL_DELTA_WPARAM(w)>0?1.12f:.89f),.08f,30.f);p.paint();return 0;
            }
        }
        return DefSubclassProc(h,m,w,l);
    }
    // The slider is a convenience for a single explicit parameter only.
    // Keep the rest of the equation, parameter units and initial values intact.
    bool sliderEdit{};
    bool rateValue(double& value,std::string& tail){
        try{
            auto s=input(17);
            if(choice(10)>=2){
                if(!s.starts_with("r="))return false;
                s.erase(0,2);
            }
            auto end=s.find_first_of(":;");
            if(end!=s.npos){tail=s.substr(end);s.resize(end);}
            if(s.empty())return false;
            auto [last,error]=std::from_chars(s.data(),s.data()+s.size(),value);
            return error==std::errc{}&&last==s.data()+s.size()&&std::isfinite(value)&&value>=.01&&value<=4;
        }catch(...){return false;}
    }
    void syncRate(){
        double value{};std::string tail;
        bool available=rateValue(value,tail);
        EnableWindow(item(43),!busy()&&available);
        label(44,available?(choice(10)>=2?L"r   0.01 – 4":choice(10)==0?L"ω   0.01 – 4":L"λ   0.01 – 4"):
            (zh?L"使用上方參數欄位":L"Use the parameter field"));
        if(available&&!sliderEdit)SendMessageW(item(43),TBM_SETPOS,TRUE,LPARAM(std::lround(value*100)));
    }
    void rateChanged(){
        double value{};std::string tail;
        if(busy()||!rateValue(value,tail))return;
        double next=SendMessageW(item(43),TBM_GETPOS,0,0)/100.;
        sliderEdit=true;
        label(17,(choice(10)>=2?std::wstring(L"r="):std::wstring{})+fmt(next,6)+std::wstring(tail.begin(),tail.end()));
        sliderEdit=false;
        SetTimer(win,3,220,nullptr);
    }
    void layout(){
        RECT r;GetClientRect(win,&r);clearPlot();
        int g=u(12),w=r.right-2*g,h=r.bottom-2*g;
        int side=std::clamp(w-u(645),u(250),u(308)),rail=std::clamp(w/5,u(172),u(228));
        int mid=rail+g,left=w-side-g-mid,x=w-side;
        auto move=[&](int id,int xx,int y,int width,int height){
            MoveWindow(item(id),g+xx,g+y,std::max(1,width),std::max(1,height),TRUE);
        };
        move(41,0,0,rail,u(27));move(10,0,u(30),rail,u(255));
        const bool compact=h<u(550);
        move(39,0,u(66),rail,u(30));
        move(47,0,u(102),rail,u(30));
        move(45,0,u(147),rail,u(24));move(20,0,u(173),rail,u(170));
        move(21,0,u(207),rail,u(29));move(38,0,u(240),rail,u(28));
        ShowWindow(item(46),compact?SW_HIDE:SW_SHOWNA);
        if(!compact)move(46,0,u(286),rail,h-u(402));
        move(28,mid,0,left,u(50));
        bool custom=choice(10)>=2;
        if(custom){
            move(36,mid,u(50),u(94),u(30));move(16,mid+u(96),u(50),left-u(96),u(30));
        }
        int top=custom?u(86):u(52);
        move(8,mid,top,left,h-u(110)-top);
        int span=mid+left;
        move(29,0,h-u(103),span-u(116),u(26));move(31,span-u(114),h-u(103),u(114),u(26));
        move(25,0,h-u(77),span,u(32));
        for(int i=0;i<3;i++)move(i+22,i*span/4,h-u(38),span/4-u(6),u(34));
        move(26,3*span/4,h-u(38),span/4,u(180));
        move(42,x,0,side,u(27));move(11,x,u(30),side,u(160));
        for(int i=0;i<6;i++){
            if(custom&&i==4)continue;
            int y=u((compact?60:68)+(i-(custom&&i==5?1:0))*(compact?29:34));
            move(32+i,x,y,u(102),u(26));move(12+i,x+u(103),y,side-u(103),u(compact?25:29));
        }
        int sy=compact?u(custom?206:235):u(custom?245:278);
        move(44,x,sy,side,u(22));move(43,x,sy+u(21),side,u(25));
        for(int i=0;i<2;i++)move(18+i,x+i*(side/2+u(3)),sy+u(48),side/2-u(3),u(30));
        move(30,x,sy+u(83),side,h-sy-u(160));
        move(40,x,h-u(72),side,u(28));move(27,x,h-u(38),side,u(35));
        syncRate();paint();
    }
    void fonts(){
        auto prior=font;font=CreateFontW(-u(14),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        for(int i=10;i<=47;i++)if(item(i))SendMessageW(item(i),WM_SETFONT,WPARAM(font),TRUE);
        if(prior)DeleteObject(prior);
    }
    void title(){
        bool osc=choice(10)==0;
        label(34,choice(11)==2?(zh?L"輸出 Δt (s)":L"Output Δt (s)"):(zh?L"步長 (s)":L"Step (s)"));
        label(36,choice(10)>=2?(zh?L"方程 x′;y′":L"RHS x′;y′"):L"v₀");
        if(choice(10)>=2){
            label(35,zh?L"初值 x;y":L"Initial x;y");label(37,zh?L"參數":L"Parameters");
            if(spatial()){label(28,zh?L"時間軌跡 · 軸 t [s] / x / y · 紅點為最近樣本":L"Trajectory · axes t [s] / x / y · red = nearest sample");return;}
            if(choice(10)==5){label(28,zh?L"SIR 範本 · x 易感、y 感染、移出比例 1−x−y · b,g 每秒 · 僅教學":L"SIR template · x susceptible, y infectious, removed 1−x−y · b,g per s · teaching only");return;}
            label(28,zh?L"狀態 x 或 x;y · 時間 t [s] · 參數以分號分隔 · 初值可加 :單位":L"x or x;y · t [s] · semicolon-separated parameters · optional :unit after values");
            return;
        }
        label(37,osc?L"ω (rad/s)":L"λ (1/s)");
        label(35,osc?L"x₀":L"y₀");
        label(28,cfg.space&&ready()?(zh?L"X: t [s]   Y: x [1]   Z: v [1/s]    綠 起點 · 藍 終點 · 紅 目前":
            L"X: t [s]   Y: x [1]   Z: v [1/s]    Green start · Blue end · Red now"):
            osc?L"x′ = v      v′ = −ω²x      ·      t [s]":L"y′ = −λy      ·      t [s]");
    }
    void init(){
        changing=true;
        wchar_t flag[2]{};
        if(GetEnvironmentVariableW(L"BASICS_ODE_TRACE",flag,2)==1&&flag[0]==L'1')
            trace.open("simulation-frames.csv",std::ios::app);
        SetWindowTextW(win,zh?L"Basic_S   /   數學建模與模擬":L"Basic_S   /   Mathematical Modeling & Simulation");
        auto child=[&](int id,const wchar_t* type,const wchar_t* text,DWORD flags=WS_TABSTOP){
            auto h=CreateWindowExW(0,type,text,WS_VISIBLE|WS_CHILD|flags,1,1,1,1,win,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
            if(!h)throw std::runtime_error("control");
            if(id!=8)UI::Native::ApplyControl(h);return h;
        };
        canvas=child(8,L"STATIC",L"",SS_NOTIFY|WS_TABSTOP);
        if(!SetWindowSubclass(canvas,input,1,DWORD_PTR(this)))throw std::runtime_error("canvas");
        auto combo=[&](int id,std::initializer_list<const wchar_t*> options,int initial){
            auto h=child(id,L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL);
            for(auto option:options)SendMessageW(h,CB_ADDSTRING,0,LPARAM(option));choose(id,initial);
        };
        combo(10,{zh?L"簡諧振子":L"Harmonic oscillator",zh?L"指數衰減":L"Exponential decay",zh?L"自訂 ODE · 指數":L"Custom ODE · exp",zh?L"Logistic 成長":L"Logistic growth",L"ODE · Lotka–Volterra",zh?L"SIR · 封閉族群比例":L"SIR · closed population fractions"},!cfg.oscillator);
        combo(11,{L"RK4",zh?L"Euler（注意誤差累積）":L"Euler (drift possible)",L"RK45 · Δt output"},cfg.adaptive?2:!cfg.rk4);
        combo(20,{zh?L"2D 時間曲線":L"2D time series",zh?L"3D 時間軌跡":L"3D trajectory",zh?L"相平面 · 雙狀態":L"Phase portrait · 2 states"},cfg.space);
        combo(26,{L"0.25×",L"1×",L"2×",L"4×"},cfg.speed==.25?0:cfg.speed==1?1:cfg.speed==2?2:3);
        double values[]={cfg.start,cfg.end,cfg.step,cfg.x,cfg.v,cfg.rate};
        const wchar_t* names[]={zh?L"起始 (s)":L"Start (s)",zh?L"結束 (s)":L"End (s)",zh?L"步長 (s)":L"Step (s)",L"x₀",L"v₀ (1/s)",L""};
        for(int j=0;j<6;j++){
            child(32+j,L"STATIC",names[j],SS_CENTERIMAGE);
            child(12+j,L"EDIT",fmt(values[j],17).c_str(),WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
        }
        child(38,L"BUTTON",zh?L"比較上次結果":L"Compare previous",WS_TABSTOP|BS_AUTOCHECKBOX|BS_MULTILINE);
        child(31,L"BUTTON",zh?L"線性內插":L"Linear",WS_TABSTOP|BS_AUTOCHECKBOX);
        child(25,TRACKBAR_CLASSW,L"",WS_TABSTOP|TBS_NOTICKS);
        SendMessageW(item(25),TBM_SETRANGE,TRUE,MAKELONG(0,10000));
        for(int i:{28,29,30})child(i,L"STATIC",L"",SS_NOPREFIX);
        auto button=[&](int id,const wchar_t* text){child(id,L"BUTTON",text);};
        button(18,zh?L"計算預覽":L"Preview");button(19,zh?L"取消":L"Cancel");
        button(21,zh?L"重設視角並適應範圍":L"Reset camera / Fit");
        button(22,zh?L"播放":L"Play");button(23,zh?L"停止":L"Stop");
        button(24,zh?L"回起點":L"Rewind");button(27,zh?L"建立模擬資料集":L"Create simulated dataset");
        button(47,zh?L"建模工具與配適…":L"Modeling tools…");
        button(39,zh?L"歷史與播放 ▾":L"History / Playback ▾");
        auto name=child(40,L"EDIT",L"",WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
        SendMessageW(name,EM_SETLIMITTEXT,96,0);
        SendMessageW(name,EM_SETCUEBANNER,TRUE,LPARAM(zh?L"新模擬名稱（選填）":L"New run name (optional)"));
        child(41,L"STATIC",zh?L"模型探索器 · 範本":L"Model explorer",SS_CENTERIMAGE);
        child(42,L"STATIC",zh?L"求解器與參數":L"Solver and parameters",SS_CENTERIMAGE);
        child(43,TRACKBAR_CLASSW,L"",WS_TABSTOP|TBS_NOTICKS);
        SendMessageW(item(43),TBM_SETRANGE,TRUE,MAKELONG(1,400));
        child(44,L"STATIC",L"",SS_CENTERIMAGE);
        child(45,L"STATIC",zh?L"模型預覽":L"Model preview",SS_CENTERIMAGE);
        child(46,L"STATIC",zh?L"模擬資料 · 非觀測值\n\n自訂方程可用 t、x、y 與具名參數。調整滑桿會重新預覽。確認曲線後，按右下方按鈕建立資料集。":L"Simulated data\n\nCustom equations use t, x, y and named parameters. Slide to preview. Create a dataset at bottom right.",SS_NOPREFIX);
        // Follow the editing sequence instead of HWND creation order.
        for(int id:{10,39,47,20,21,38,11,12,13,14,15,16,17,43,18,19,8,31,25,22,23,24,26,40,27})
            SetWindowPos(item(id),HWND_BOTTOM,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        fonts();changing=false;title();enable();

        layout();
        if(!cfg.id.empty())run(true);
    }
    bool looping=false;
    void history(unsigned action=0){
        auto menu=CreatePopupMenu();std::vector<Simulation> runs;
        auto flag=MF_STRING|(ready()?0:MF_GRAYED);
        AppendMenuW(menu,flag,1,zh?L"上個樣本":L"Previous sample");
        AppendMenuW(menu,flag,2,zh?L"下個樣本":L"Next sample");
        if(ready()&&!preview.path.vertices.empty())AppendMenuW(menu,flag,4,zh?L"套用並在 3D 工作區預覽運動":L"Apply and preview motion in 3D workspace");
        AppendMenuW(menu,MF_STRING|(looping?MF_CHECKED:0),3,zh?L"循環播放":L"Loop");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        for(auto& key:registry.OrderedIds()){
            auto r=registry.Resolve(key);if(!r)continue;
            auto c=ScientificData::HistoryConfig(*r);
            bool custom=!c;
            if(!c&&r->dataset.lineage.size()==1&&r->dataset.lineage[0].transformationId.starts_with("rhs.v1|"))try{c=ModelSpec::read(*r).run;}catch(...){continue;}
            if(!c)continue;
            runs.push_back(*c);
            auto name=r->displayName+L" · "+(custom?L"ODE ":c->oscillator?L"x,v ":L"y ")+(c->adaptive?L"RK45 ":c->rk4?L"RK4 ":L"Euler ")+fmt(c->start,6)+L" – "+fmt(c->end,6)+L" s · Δt "+fmt(c->step,6)+L" · "+std::wstring(c->id.begin(),c->id.end());
            AppendMenuW(menu,MF_STRING,100+runs.size(),name.c_str());
        }
        if(runs.empty())AppendMenuW(menu,MF_GRAYED,0,zh?L"建立資料集後保留紀錄":L"Create a dataset to save a run");
        RECT box{};GetWindowRect(item(39),&box);
        if(!action)action=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD,box.left,box.bottom,0,win,nullptr);
        DestroyMenu(menu);
        if(!action||busy())return;
        if(action==3){looping=!looping;return;}
        if(action==4&&ready()&&!preview.path.vertices.empty()){
            auto row=preview.result.series().snapshot().Dataset().rows.at(index).stableId;
            apply();if(accepted)motionRow=row;return;
        }
        if(action<=2){
            if(!ready())return;
            pause();auto& s=preview.result.series();
            position(s.at(action==1?(index?index-1:0):std::min<size_t>(index+1,s.size()-1)));return;
        }
        if(action<101||action-101>=runs.size())return;
        pause();cfg=runs.at(action-101);label(40,L"");
        changing=true;choose(10,!cfg.oscillator);choose(11,cfg.adaptive?2:!cfg.rk4);choose(20,0);choose(26,1);
        int k=12;for(auto v:{cfg.start,cfg.end,cfg.step,cfg.x,cfg.v,cfg.rate})label(k++,fmt(v,17));
        changing=false;layout();title();run(true);
    }
    void command(int id,int code){
        if(changing)return;
        if(id==IDCANCEL){close();return;}
        if(id==47){PostMessageW(GetParent(win),WM_COMMAND,40117,0);return;}
        if(id==19&&busy()){cancel.request_stop();return;}
        if(busy())return;
        if(((id==10||id==11)&&code==CBN_SELCHANGE)||(id>=12&&id<=17&&code==EN_CHANGE)){
            discard();if(choice(10)!=0)choose(20,0);
            if(id==10){
                changing=true;int k=choice(10);
                label(15,k==5?L"0.99;0.01":k==4?L"10;5":L"1");
                label(16,k==5?L"-b*x*y;b*x*y-g*y":k==4?L"a*x-b*x*y;d*x*y-c*y":k==3?L"r*x*(1-x/K)":k==2?L"r*x":L"0");
                label(17,k==5?L"b=0.4:1/s;g=0.1:1/s":k==4?L"a=1;b=0.1;c=1.5;d=0.075":k==3?L"r=0.5;K=10":k==2?L"r=0.5":L"1");
                changing=false;layout();
            }
            title();return;
        }
        if(id==39&&!busy()){history();return;}
        if(id>=1001&&id<=1999){history(id-1000);return;}
        if(id==18){run(false);return;}
        if(!ready())return;
        if(id==38){clearPlot();paint();}
        if(id==31)position(cfg.time);
        if(id==20&&code==CBN_SELCHANGE){
            if(choice(20)==1&&preview.path.vertices.empty()){choose(20,0);label(30,zh?L"需要兩個有變化的狀態":L"Two varying states required");}
            if(choice(20)==2)CheckDlgButton(win,31,BST_UNCHECKED);
            cfg.space=choice(20)==1&&cfg.oscillator;
            if(!spatial())device={};clearPlot();
            enable();title();position(cfg.time);paint();
        }
        if(id==21){cfg.camera={};paint();}
        if(id==22){
            if(playing)pause();
            else if(cfg.end>cfg.start){
                if(cfg.time>=cfg.end)position(cfg.start);
                playOrigin=cfg.time;last=Clock::now();
                if(SetTimer(win,2,USER_TIMER_MINIMUM,nullptr)){playing=true;label(22,zh?L"暫停":L"Pause");}
            }
        }
        if(id==23||id==24){pause();position(cfg.start);}
        if(id==26&&code==CBN_SELCHANGE){
            constexpr double rates[]={.25,1,2,4};
            int selected=choice(26);
            if(selected>=0&&selected<4){playOrigin=cfg.time;last=Clock::now();cfg.speed=rates[selected];}
        }
        if(id==27)apply();
    }
    static INT_PTR CALLBACK dialog(HWND h,UINT m,WPARAM w,LPARAM l){
        auto p=reinterpret_cast<Panel*>(GetWindowLongPtrW(h,DWLP_USER));
        try{
            if(m==WM_NCDESTROY&&h==simulationShell)simulationShell=nullptr;
            if(m==WM_INITDIALOG)return TRUE;
            if(!p||p->closing)return FALSE;
            switch(m){
            case WM_CLOSE:p->command(IDCANCEL,0);return TRUE;
            case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize={p->u(760),p->u(625)};return TRUE;
            case WM_DPICHANGED_AFTERPARENT:p->fonts();p->layout();return TRUE;
            case WM_DPICHANGED:{
                auto r=reinterpret_cast<RECT*>(l);p->fonts();
                SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER);return TRUE;}
            case WM_SIZE:if(w==SIZE_MINIMIZED)p->pause();else if(p->canvas&&!p->changing)p->layout();return TRUE;
            case WM_SHOWWINDOW:if(!w)p->pause();return FALSE;
            case WM_COMMAND:p->command(LOWORD(w),HIWORD(w));return TRUE;
            case WM_NOTIFY:{
                auto header=reinterpret_cast<NMHDR*>(l);
                if(!header||header->code!=NM_CUSTOMDRAW||
                   (header->idFrom!=43&&header->idFrom!=25))return FALSE;
                SetWindowLongPtrW(h,DWLP_MSGRESULT,ShellSurfaces::slider(*reinterpret_cast<NMCUSTOMDRAW*>(l)));
                return TRUE;
            }
            case WM_HSCROLL:
                if(HWND(l)==p->item(43)){p->rateChanged();return TRUE;}
                if(HWND(l)==p->item(25)&&p->ready()){
                    p->pause();p->position(std::lerp(p->cfg.start,p->cfg.end,SendMessageW(HWND(l),TBM_GETPOS,0,0)/10000.));
                }return TRUE;
            case WM_TIMER:
                if(w==3){KillTimer(h,3);if(!p->busy())p->run(false);return TRUE;}
                if(w==1){p->poll();p->title();}
                if(w==2&&p->playing){
                    if(IsIconic(h)||!IsWindowVisible(h)){p->pause();return TRUE;}
                    auto now=Clock::now();
                    double dt=std::chrono::duration<double>(now-p->last).count();
                    p->position(p->playOrigin+dt*p->cfg.speed);
                    if(p->cfg.time>=p->cfg.end){
                        if(!p->looping)p->pause();
                        else{p->position(p->cfg.start);p->playOrigin=p->cfg.start;p->last=Clock::now();}
                    }
                }return TRUE;
            case WM_DESTROY:p->close();p->device={};return TRUE;
            case WM_CTLCOLOREDIT:case WM_CTLCOLORDLG:case WM_CTLCOLORSTATIC:case WM_CTLCOLORLISTBOX:{
                auto dc=HDC(w);
                SetTextColor(dc,UI::Current::Text);SetBkColor(dc,UI::Current::Panel);
                SetDCBrushColor(dc,UI::Current::Panel);return INT_PTR(GetStockObject(DC_BRUSH));}
            }
        }catch(...){if(p)p->close();}
        return FALSE;
    }
};
}
namespace {
thread_local std::unique_ptr<Panel> studio;
thread_local bool mounted=false;
}
HWND ModelPage(){return mounted?simulationShell:nullptr;}
void DisposeModel(){
    mounted=false;
    studio.reset();
    if(simulationShell)DestroyWindow(simulationShell);
    simulationShell=nullptr;
}
bool LeaveModel(Simulation& result,uint64_t& row,bool discard){
    if(!studio)return false;
    mounted=false;
    auto& p=*studio;
    bool accepted=p.accepted;
    if(accepted){result=p.cfg;row=p.motionRow;}
    p.pause();
    KillTimer(p.win,3);
    if(p.busy())p.cancel.request_stop();
    ShowWindow(p.win,SW_HIDE);
    if(p.closing||discard)DisposeModel();
    return accepted;
}
HWND MountModel(HWND owner,Application::LiveDocumentController& live,const Application::DatasetRegistry& registry,bool zh,const Simulation& settings){
    // A suspended draft belongs to exactly one live document revision.
    if(studio && (studio->closing||studio->revision!=live.Revision()||studio->zh!=zh||!IsWindow(simulationShell)))
        DisposeModel();
    if(!studio){
        struct alignas(4) Template{DLGTEMPLATE header;WORD menu,cls,title;} dlg{};
        dlg.header.style=WS_CHILD|WS_CLIPCHILDREN|WS_CLIPSIBLINGS|DS_CONTROL;
        dlg.header.dwExtendedStyle=WS_EX_CONTROLPARENT;
        dlg.header.cx=450;dlg.header.cy=320;
        simulationShell=CreateDialogIndirectParamW(GetModuleHandleW(nullptr),&dlg.header,owner,Panel::dialog,0);
        if(!simulationShell)return nullptr;
        try{
            studio.reset(new Panel{live,registry,zh,settings,live.Revision()});
            studio->win=simulationShell;
            SetWindowLongPtrW(simulationShell,DWLP_USER,LPARAM(studio.get()));
            SetWindowLongPtrW(simulationShell,GWLP_ID,40968);
            studio->init();
        }catch(...){DisposeModel();return nullptr;}
    }
    mounted=true;
    return simulationShell;
}
}
