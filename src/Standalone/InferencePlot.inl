// SPDX-License-Identifier: GPL-3.0-only
// Shared fit, grid and draft coordinates for all three views.
namespace N=ScientificData::NLS;
int method(const Estimate& e){return int(e.draft.kind)-int(A::Kind::Line);}
void preparePlot(Estimate& e,const N::Control& c,std::stop_token token){
    auto& b=e.fit.parameters;
    for(int j=0;j<2;++j){
        double radius=std::abs(b[j])*.35;
        if(!radius)radius=.1;
        for(int i=-8;i<=8;++i){
            double v=b[j]+radius*i/8;
            N::check(std::isfinite(v)&&v>c.lower[j]&&v<c.upper[j],"Grid outside bounds");
            (j?e.v:e.u).push_back(v);
        }
    }
    auto f=N::models[method(e)];
    e.grid=N::errorSlice(e.x,e.y,f,b,0,e.u,1,e.v,token);
    if(!e.fit.covariance.empty()){
        std::ostringstream t;t.precision(6);
        auto cor=N::correlation(e.fit);
        t<<"SE";
        for(auto v:e.fit.se)t<<"  "<<v;
        t<<"\r\nCorrelation";
        for(auto& r:cor){t<<"\r\n";for(auto v:r)t<<v<<"  ";}
        auto z=N::pointwise(f,e.x.back(),e.fit);
        t<<"\r\nx="<<e.x.back()<<"  y="<<z.value<<"\r\n95% mean +/- "<<z.meanHalfWidth
         <<"\r\n95% prediction +/- "<<z.predictionHalfWidth;
        e.notes=t.str();
    }
}
bool currentStudy(){
    return studied&&plan==studied->draft&&A::validate(plan,record(),g_app.liveDocument.Revision(),true)==A::Check::Ready;
}
N::Vec selection(){
    auto b=studied->fit.parameters;b[0]=studied->u[col];b[1]=studied->v[row];return b;
}
struct Projection {
    int w,h;double low=HUGE_VAL,high=0;
    Projection(int width,int height):w(width),h(height){
        for(auto& r:studied->grid)for(double z:r){low=(std::min)(low,z);high=(std::max)(high,z);}
    }
    double level(int i,int j)const{return high>low?(studied->grid[j][i]-low)/(high-low):0;}
    POINT point(int i,int j)const{
        if(view==2)return {LONG(w*(.50+.027*(i-j))),LONG(h*(.44+.016*(i+j)-.38*level(i,j)))};
        return {LONG(w*(.06+.055*i)),LONG(h*(.94-.055*j))};
    }
};
int plotHeight(int h){return h-MulDiv(view==3?72:56,GetDpiForWindow(panel),96);}
void drawPlot(const DRAWITEMSTRUCT& d){
    auto dc=d.hDC;auto r=d.rcItem;
    auto fill=[&](RECT a,COLORREF c){SetDCBrushColor(dc,c);FillRect(dc,&a,(HBRUSH)GetStockObject(DC_BRUSH));};
    fill(r,Skin::Input);
    int h=plotHeight(r.bottom),w=r.right;
    auto text=[&](std::wstring s,RECT area){
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,Skin::Text);
        DrawTextW(dc,s.c_str(),-1,&area,DT_CENTER|DT_WORDBREAK|DT_NOPREFIX);
    };
    if(!currentStudy()){text(tr(L"請重算",L"Refit required"),r);return;}
    if(h<45){text(tr(L"請加高視窗",L"Increase window height"),r);return;}
    Projection proj(w,h);auto b=selection();auto& e=*studied;
    auto old=SelectObject(dc,GetStockObject(DC_PEN));
    auto segment=[&](POINT a,POINT z,COLORREF c){SetDCPenColor(dc,c);MoveToEx(dc,a.x,a.y,nullptr);LineTo(dc,z.x,z.y);};
    std::wostringstream line;line.precision(5);
    line<<L"p1 "<<b[0]<<L"   p2 "<<b[1];if(b.size()>2)line<<L"   p3 "<<b[2];
    line<<L"\nRMSE "<<e.grid[row][col];
    if(view!=3){
        for(int j=0;j<17;++j)for(int i=0;i<17;++i){
            POINT a=proj.point(i,j);double k=proj.level(i,j);
            COLORREF c=RGB(74+int(165*k),181-int(86*k),184+int(30*k));
            if(view==2){
                if(i)segment(proj.point(i-1,j),a,c);
                if(j)segment(proj.point(i,j-1),a,c);
            }else{
                int dx=w*28/1000+1,dy=h*28/1000+1;
                fill({a.x-dx,a.y-dy,a.x+dx,a.y+dy},c);
            }
        }
        // Piecewise linear contours on the same grid, diagonal lower-left to upper-right.
        // They encode relative RMSE only and have no confidence interpretation.
        if(view==1&&proj.high>proj.low){
            auto tri=[&](int a,int b,int c,int d,int e1,int f,double t){
                POINT pts[2];int n=0;
                auto edge=[&](int i,int j,int k,int l){
                    double u=proj.level(i,j),v=proj.level(k,l);
                    if((u<t)==(v<t)||n>=2)return;
                    auto first=proj.point(i,j),last=proj.point(k,l);double ratio=(t-u)/(v-u);
                    pts[n++]={LONG(first.x+ratio*(last.x-first.x)),LONG(first.y+ratio*(last.y-first.y))};
                };
                edge(a,b,c,d);edge(c,d,e1,f);edge(e1,f,a,b);
                if(n==2)segment(pts[0],pts[1],RGB(64,57,95));
            };
            for(double t:{.125,.25,.5,.75})
                for(int i=0;i<16;i++)for(int j=0;j<16;j++){
                    tri(i,j,i+1,j,i+1,j+1,t);
                    tri(i,j,i,j+1,i+1,j+1,t);
                }
        }
        // Only plot actual accepted two-dimensional steps inside the current slice.
        if(view==1&&b.size()==2&&e.u.back()>e.u.front()&&e.v.back()>e.v.front()){
            POINT previous{};bool valid=false;
            for(const auto& step:e.fit.trajectory){
                double u=(step[0]-e.u.front())/(e.u.back()-e.u.front());
                double v=(step[1]-e.v.front())/(e.v.back()-e.v.front());
                if(!(u>=0&&u<=1&&v>=0&&v<=1)){valid=false;continue;}
                POINT pt{LONG(w*(.06+.88*u)),LONG(h*(.94-.88*v))};
                if(valid)segment(previous,pt,RGB(255,255,255));
                valid=true;previous=pt;
            }
        }
        for(int k:{0,1}){
            auto a=proj.point(k?col:8,k?row:8);
            fill({a.x-5,a.y-5,a.x+6,a.y+6},RGB(28,25,40));
            fill({a.x-3,a.y-3,a.x+4,a.y+4},k?RGB(255,209,86):RGB(255,255,255));
        }
        line<<tr(L"  · 黃 選取 / 白 配適",L"  · Gold pick / white fit");
    }else if(e.x.size()>10000)line<<tr(L" · 超過一萬筆預覽限制",L" · Plot limit 10,000");
    else try{
        auto test=N::probe(e.x,e.y,N::models[method(e)],b);
        auto [lx,hx]=std::minmax_element(e.x.begin(),e.x.end());
        double lo=HUGE_VAL,hi=-HUGE_VAL,err=0;
        for(size_t i=0;i<e.x.size();i++){
            lo=(std::min)({lo,e.y[i],test.predicted[i]});hi=(std::max)({hi,e.y[i],test.predicted[i]});
            err=(std::max)(err,std::abs(test.residual[i]));
        }
        N::check(std::isfinite(hi-lo)&&std::isfinite(*hx-*lx)&&*hx>*lx&&hi>lo,"Range");
        auto pick=std::exchange(e.pickObservation,std::nullopt);
        double nearest=double(MulDiv(10,GetDpiForWindow(panel),96));
        if(pick)e.observation=-1;
        segment({4,h*4/5},{w-4,h*4/5},Skin::Border);
        for(size_t i=0;i<e.x.size();i++){
            LONG x=6+LONG((w-12)*((e.x[i]-*lx)/(*hx-*lx)));
            auto dot=[&](double y,COLORREF c){
                LONG t=LONG(h*y);fill({x-2,t-2,x+3,t+3},c);
                if(pick){
                    double distance=std::hypot(double(x-pick->x),double(t-pick->y));
                    if(distance<nearest){nearest=distance;e.observation=int(i);}
                }
            };
            dot(.04+.51*((hi-e.y[i])/(hi-lo)),Skin::Text);
            dot(.04+.51*((hi-test.predicted[i])/(hi-lo)),RGB(83,173,156));
            dot(.8-(err?.16*(test.residual[i]/err):0),Skin::Accent);
        }
        if(e.observation>=0&&size_t(e.observation)<e.x.size()){
            const auto i=size_t(e.observation);
            const LONG x=6+LONG((w-12)*((e.x[i]-*lx)/(*hx-*lx)));
            const LONG t=LONG(h*(.8-(err?.16*(test.residual[i]/err):0)));
            segment({x,0},{x,h-1},Skin::Accent);
            fill({x-4,t-4,x+5,t+5},Skin::Text);
            fill({x-2,t-2,x+3,t+3},Skin::Accent);
            line.str(L"");
            line<<tr(L"樣本 ",L"Sample ")<<i+1<<L" / "<<e.x.size()<<L"   x "<<e.x[i]<<L"  y "<<e.y[i]
                <<L"\n"<<tr(L"預測 ",L"Pred ")<<test.predicted[i]<<tr(L"  殘差 ",L"  Residual ")<<test.residual[i]
                <<L"\nRMSE "<<test.rmse;
        }else line<<L"  MAE "<<test.mae<<L"\nSSE "<<test.sse<<tr(L"  · 點選資料點",L"  · Pick a point");
    }catch(const std::exception&){line<<L" · N/A";}
    SelectObject(dc,old);
    text(line.str(),{0,h,w,r.bottom});
    if(d.itemState&ODS_FOCUS)DrawFocusRect(dc,&r);
}
LRESULT CALLBACK plotProc(HWND w,UINT m,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR){
    if(m==WM_NCDESTROY)RemoveWindowSubclass(w,plotProc,1);
    if(view&&currentStudy()){
        if(m==WM_GETDLGCODE)return DefSubclassProc(w,m,wp,lp)|DLGC_WANTARROWS;
        if(view==3&&!studied->x.empty()&&studied->x.size()<=10000){
            if(m==WM_LBUTTONDOWN){
                SetFocus(w);
                studied->pickObservation=POINT{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
                InvalidateRect(w,nullptr,FALSE);return 0;
            }
            if(m==WM_KEYDOWN&&(wp==VK_LEFT||wp==VK_RIGHT||wp==VK_HOME||wp==VK_END||wp==VK_ESCAPE)){
                auto& i=studied->observation;
                studied->pickObservation.reset();
                int last=int(studied->x.size())-1;
                if(wp==VK_ESCAPE)i=-1;
                else if(wp==VK_HOME)i=0;
                else if(wp==VK_END)i=last;
                else i=std::clamp(i+(wp==VK_RIGHT?1:-1),0,last);
                InvalidateRect(w,nullptr,FALSE);return 0;
            }
        }
        if(m==WM_KEYDOWN&&wp>=VK_LEFT&&wp<=VK_DOWN){
            col=std::clamp(col+(wp==VK_RIGHT)-(wp==VK_LEFT),0,16);
            row=std::clamp(row+(wp==VK_UP)-(wp==VK_DOWN),0,16);
            InvalidateRect(w,nullptr,FALSE);return 0;
        }
        if(view!=3&&(m==WM_LBUTTONDOWN||(m==WM_MOUSEMOVE&&GetCapture()==w))){
            if(m==WM_LBUTTONDOWN){SetFocus(w);SetCapture(w);}
            RECT r{};GetClientRect(w,&r);Projection proj(r.right,plotHeight(r.bottom));
            int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
            if(y>=proj.h||proj.h<45)return 0;
            double best=HUGE_VAL;
            for(int i=0;i<17;i++)for(int j=0;j<17;j++){
                auto p=proj.point(i,j);double dz=std::hypot(double(x-p.x),double(y-p.y));
                if(dz<best){col=i;row=j;best=dz;}
            }
            InvalidateRect(w,nullptr,FALSE);return 0;
        }
    }
    if(m==WM_LBUTTONUP&&GetCapture()==w){ReleaseCapture();return 0;}
    return DefSubclassProc(w,m,wp,lp);
}
