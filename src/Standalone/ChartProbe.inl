// Included inside Standalone. One transaction owner and one cached plot per inspection.
namespace ProbeUI {
using namespace Research::ICIA;
using Research::Hit;
using Research::Origin;
using Pad::num;
using Pad::number;
std::wstring exact(double value){
    char buffer[64];
    auto r=std::to_chars(buffer,buffer+sizeof(buffer),value);
    if(r.ec!=std::errc{})throw std::runtime_error("Coordinate format failed");
    return Wide(std::string(buffer,r.ptr));
}
namespace UI=Workflow::WorkspaceUI;
namespace Theme=Workflow::WorkspaceUI::Current;
View resolve(const BasicSDocumentSnapshot& s,HWND data,HWND study,bool board,std::string card){
    if(data){
        auto h=GetDlgItem(data,491);
        auto p=h?reinterpret_cast<Pad::Pane*>(GetWindowLongPtrW(h,GWLP_USERDATA)):nullptr;
        if(p&&p->sel(Pad::Mode)==4){
            auto& m=s.datasetBindings.halfLife;
            return model(false,m.initial,m.period);
        }
        if(p&&p->sel(Pad::Mode)==2&&p->sel(Pad::Tools)==1){
            auto text=ReadText(p->w(Pad::Output));auto sep=text.find(L';');
            if(sep==text.npos)throw std::invalid_argument("Expected mean; SD");
            auto v=model(true,num(text.substr(0,sep)),num(text.substr(sep+1)));

            return v;
        }
        throw std::invalid_argument("Choose Half-life or Normal PDF in Math Pad");
    }
    if(study){
        auto p=reinterpret_cast<Study::Pane*>(GetWindowLongPtrW(study,GWLP_USERDATA));
        if(!p||!p->output.Ok())throw std::invalid_argument("Select a saved analysis");
        auto& spec=p->output.provenance;
        auto record=s.datasets.Resolve({spec.id}),source=s.datasets.Resolve(spec.source);
        if(!record||record->analysis.empty()||record->dataset!=p->output.table||
            (spec.update==Statistics::Update::Live&&(!source||source->revision!=spec.revision)))
            throw std::invalid_argument("Missing or stale analysis");
        if(spec.method=="describe"&&p->Mode()==Study::Pane::Presentation::ECDF){
            // Use only the selected saved result. Identical summaries can hide different samples.
            auto saved=Statistics::Restore(*record);
            if(!saved.Ok()||saved.provenance.method!=spec.method||saved.provenance.source!=spec.source||
               saved.provenance.revision!=spec.revision||p->focusRow>=saved.table.rows.size())
                throw std::invalid_argument("Stale ECDF result");
            auto id="ordered."+std::to_string(saved.table.rows[p->focusRow].stableId);
            auto& a=std::get<Statistics::Matrix>(saved.outputs.at(id));
            auto& shown=std::get<Statistics::Matrix>(p->output.outputs.at(id));
            if(!a.rows||a.columns!=3||a.values.size()/3!=a.rows||a.values.size()%3||
               shown.columns!=3||shown.rows!=a.rows||a.values!=shown.values)
                throw std::invalid_argument("Missing or stale ECDF sample");
            View v{{"ecdf:"+spec.id,spec.id,id,"F(x)","ECDF"},spec.revision,Kind::Step};
            for(size_t i=0;i<a.rows;++i){
                double x=a.values[i*3];
                if(!std::isfinite(x)||(i&&x<a.values[(i-1)*3]))
                    throw std::invalid_argument("Invalid ordered sample");
                if(i+1==a.rows||x!=a.values[(i+1)*3])v.data.push_back({x,double(i+1)/a.rows});
            }
            v.peak=1;
            return v;
        }
        if(spec.method!="life"||record->dataset.columns.size()!=11)
            throw std::invalid_argument("Select a saved life table or an empirical CDF view");
        auto& cols=record->dataset.columns;
        return samples({"life:"+spec.id,spec.id,cols[0].id,cols[3].id,"age/lx"},*record,Kind::Discrete);
    }
    auto id=s.datasetBindings.mainChart;
    auto mapping=s.singleChartDataset?&s.singleChartDataset->mapping:nullptr;
    int type=s.singleChart.chartType;
    if(board){
        id.reset();
        if(s.dashboard)for(auto& c:s.dashboard->cards)if(c.visible&&c.content==BoardContent::Chart&&c.stableId==card){
            auto it=s.datasetBindings.dashboardCards.find(card);
            if(it!=s.datasetBindings.dashboardCards.end()&&!c.boardFilter&&!c.localFilter&&c.multiDatasetSources.empty()){
                id=it->second;mapping=&c.mapping;type=c.chart.chartType;
            }
        }
    }
    if(!id||!mapping)throw std::invalid_argument("Select a bound, visible, unfiltered XY chart");
    auto& m=*mapping;
    auto r=s.datasets.Resolve(*id);
    if(!r||m.xColumnId.empty()||m.yColumnId.empty()||!m.groupColumnId.empty()||
        !m.seriesColumnId.empty()||!m.additionalValueColumnIds.empty()||!m.facetColumnId.empty()||
        !m.dataViewDimensionColumnId.empty()||!m.timeColumnId.empty()||
        m.source!=DataModel::DatasetChartSource::Original||m.histogramMode!=DataModel::DatasetHistogramMode::None||
        (type!=int(ChartType::Line)&&type!=int(ChartType::Scatter)))
        throw std::invalid_argument("Requires original XY data. Grouped or aggregate views cannot be probed as raw points.");
    return samples({board?"card:"+card:"main",id->value,m.xColumnId,m.yColumnId,
        type==int(ChartType::Line)?"line":"scatter"},*r,Kind::Discrete);
}
enum {Canvas=700,X,Y,ByX,ByY,Hits,Anchor,Tick,AddPin,MovePin,LockPin,Visibility,Erase,Markers,
      Undo,Redo,Save,Info,Title,Cursor,Semantics,Previous,Next,LowX,HighX,LowY,HighY,Zoom,Full};
struct Dialog {
    LiveDocumentController& live;
    View v;
    uint64_t epoch;
    HWND h{};
    HDC cache{};
    HBITMAP bitmap{},prior{};
    void* bits{};
    int width{},height{},edge{},undo{},redo{};
    double left{},right{},bottom{},top{};
    std::vector<Hit> hits;
    std::vector<ChartProbe> pins;
    std::optional<POINT> pointer;
    std::optional<Research::Point> hover;
    std::vector<uint32_t> pick;
    size_t offset=0;
    void page(){
        SendMessageW(w(Hits),LB_RESETCONTENT,0,0);
        size_t last=(std::min)(hits.size(),offset+512);
        for(size_t i=offset;i<last;++i){
            auto& p=hits[i];
            auto line=number(p.x)+L" / "+number(p.y);
            if(p.throughX)line=L"["+number(p.x)+L", "+number(*p.throughX)+
                (v.kind==Kind::Step?L")":L"]")+L" / "+number(p.y);
            else if(p.origin==Origin::Interpolated)line=L"≈ "+line;
            else if(p.origin==Origin::Step)line=L"Step "+line;
            add(Hits,line);
        }
        EnableWindow(w(Previous),offset>0);EnableWindow(w(Next),last<hits.size());
        text(Info,std::to_wstring(hits.size())+Tr(L" hits",L" 個結果")+
            (hits.size()>512?L"   "+std::to_wstring(offset+1)+L"–"+std::to_wstring(last):L""));
    }
    ~Dialog(){if(cache){if(prior)SelectObject(cache,prior);DeleteDC(cache);}if(bitmap)DeleteObject(bitmap);}
    HWND w(int id){return GetDlgItem(h,id);}
    void text(int id,std::wstring val){SetWindowTextW(w(id),val.c_str());}
    void add(int id,std::wstring val){SendMessageW(w(id),id==Anchor?CB_ADDSTRING:LB_ADDSTRING,0,LPARAM(val.c_str()));}
    void reset(){
        if(v.kind==Kind::HalfLife){left=0;right=4*v.b;bottom=0;top=v.a;}
        else if(v.kind==Kind::Normal){left=v.a-4*v.b;right=v.a+4*v.b;bottom=0;top=v.peak;}
        else{
            left=right=v.data.front().x;bottom=top=v.data.front().y;
            for(auto p:v.data){left=(std::min)(left,p.x);right=(std::max)(right,p.x);bottom=(std::min)(bottom,p.y);top=(std::max)(top,p.y);}
            if(left==right){left-=1;right+=1;}
            if(bottom==top){bottom-=1;top+=1;}
        }
        if(!(right>left&&top>bottom&&std::isfinite(right-left)&&std::isfinite(top-bottom)))
            throw std::runtime_error("Unrepresentable viewport");
    }
    ProbeSource rangeKey()const{
        auto key=v.key;
        if(key.semantics.starts_with("line."))key.semantics="line";
        return key;
    }
    bool custom=false;
    void loadRange(){
        if(v.data.empty())return;
        reset();custom=false;
        auto doc=live.Capture();
        for(auto& r:doc.datasetBindings.probes.ranges)if(r.source==rangeKey()){
            left=r.left;right=r.right;bottom=r.bottom;top=r.top;custom=true;break;
        }
        text(LowX,exact(left));text(HighX,exact(right));text(LowY,exact(bottom));text(HighY,exact(top));
        pointer.reset();hover.reset();
    }
    void changeRange(bool full){
        auto key=rangeKey();
        ProbeRange range{key};
        if(!full){
            range={key,num(ReadText(w(LowX))),num(ReadText(w(HighX))),num(ReadText(w(LowY))),num(ReadText(w(HighY)))};
            if(!range.valid()||!(float(range.bottom)<float(range.top))||!std::isfinite(float(range.top)-float(range.bottom)))
                throw std::invalid_argument("Invalid axis limits");
        }
        if(full&&!custom){loadRange();render();return;}
        if(!live.BeginTransaction("Chart viewport").Succeeded())throw std::runtime_error("Document busy");
        struct Guard{LiveDocumentController& d;~Guard(){if(d.IsTransactionActive())d.CancelTransaction();}} guard{live};
        auto prepared=live.PrepareTransaction([&](auto& doc,std::wstring&){
            auto& store=doc.datasetBindings.probes;
            std::erase_if(store.ranges,[&](auto& r){return r.source==key;});
            if(!full)store.ranges.push_back(range);
            return store.valid();
        });
        if(!prepared.Succeeded()||!live.CommitTransaction().Succeeded())throw std::runtime_error("Range update rejected");
        ++undo;redo=0;epoch=live.Revision();loadRange();render();
    }
    POINT pixel(double x,double y){
        return {edge+LONG((x-left)/(right-left)*(width-2*edge)),height-edge-LONG((y-bottom)/(top-bottom)*(height-2*edge))};
    }
    void render(){
        auto& key=v.key;
        auto doc=live.Capture();
        if(v.data.empty()){
            auto extend=[&](double x){
                double lo=(std::min)(left,x),hi=(std::max)(right,x);
                if(std::isfinite(hi-lo)){left=lo;right=hi;}
            };
            if(v.kind==Kind::HalfLife)for(auto& m:doc.datasetBindings.halfLife.points)if(m.visible)extend(m.x);
            for(auto& m:doc.datasetBindings.probes.items)if(m.visible&&m.source==key){
                try{for(auto& p:v.locate(m))extend(p.x);}
                catch(const std::overflow_error&){/* reported as unresolved below */}
            }
        }
        SetDCBrushColor(cache,Theme::Panel);RECT r{0,0,width,height};
        FillRect(cache,&r,HBRUSH(GetStockObject(DC_BRUSH)));
        SetBkMode(cache,TRANSPARENT);SetTextColor(cache,Theme::Text);
        SelectObject(cache,GetStockObject(DC_PEN));SetDCPenColor(cache,Theme::Text);
        auto label=[&](int x,int y,std::wstring t){TextOutW(cache,x,y,t.c_str(),int(t.size()));};
        label(5,3,Wide(key.semantics)+L"   "+Wide(key.x)+L" / "+Wide(key.y)+L"    r"+std::to_wstring(v.revision));
        label(3,edge-20,number(top));label(3,height-edge+4,number(left));{
            auto end=number(right);SIZE size{};
            GetTextExtentPoint32W(cache,end.c_str(),int(end.size()),&size);
            label(width-size.cx-5,height-edge+4,end);
        }
        MoveToEx(cache,edge,edge,nullptr);LineTo(cache,edge,height-edge);LineTo(cache,width-edge,height-edge);
        SetDCPenColor(cache,Theme::Accent);SetDCBrushColor(cache,Theme::Accent);
        SelectObject(cache,GetStockObject(DC_BRUSH));
        if(v.data.empty()){
            for(int i=0;i<=width-2*edge;++i){
                double x=std::lerp(left,right,double(i)/(width-2*edge));
                auto p=pixel(x,v.analytic(x));if(!i)MoveToEx(cache,p.x,p.y,nullptr);else LineTo(cache,p.x,p.y);
            }
        }else{
            // Dense paths often cover the full plotting area. Keep guides legible.
            if((key.semantics.starts_with("line")||key.semantics=="ECDF")&&v.data.size()>size_t(width)*4)
                SetDCPenColor(cache,Theme::Selected);
            bool first=true;
            Research::Point prev{};
            pick.assign(size_t(width)*height,0);
            Rendering::VisibleRange range{left,right,bottom,top};
            Rendering::RangeCounts counts;
            auto segment=[&](double x,double y,double u,double z){
                if(!range.clip(x,y,u,z))return;
                auto a=pixel(x,y),b=pixel(u,z);
                MoveToEx(cache,a.x,a.y,nullptr);LineTo(cache,b.x,b.y);
            };
            uint32_t ordinal=0;
            for(auto pt:v.data){
                ++ordinal;
                if(!first&&(key.semantics.starts_with("line")||key.semantics=="ECDF"||key.semantics=="age/lx")){
                    if(v.kind==Kind::Step){
                        segment(prev.x,prev.y,pt.x,prev.y);segment(pt.x,prev.y,pt.x,pt.y);
                    }else segment(prev.x,prev.y,pt.x,pt.y);
                }
                prev=pt;first=false;
                counts.account(range,pt.x,pt.y);
                if(!range.contains(pt.x,pt.y))continue;
                auto p=pixel(pt.x,pt.y);
                pick[size_t(p.y)*width+p.x]=ordinal;
                if(v.data.size()<5000)Ellipse(cache,p.x-2,p.y-2,p.x+3,p.y+3);
                else SetPixelV(cache,p.x,p.y,Theme::Accent);
            }
            if(custom){
                label(width/4,edge-20,counts.caption(GetUILanguage()==UILanguage::TraditionalChinese));
                label(2,height-edge-18,number(bottom));
            }
        }
        SetDCPenColor(cache,Theme::Text);
        SetDCBrushColor(cache,Theme::Focus);
        auto mark=[&](double x,double y,std::wstring tick){
            if(x<left||x>right||y<bottom||y>top)return;
            auto p=pixel(x,y);MoveToEx(cache,edge,p.y,nullptr);LineTo(cache,p.x,p.y);LineTo(cache,p.x,height-edge);
            Ellipse(cache,p.x-4,p.y-4,p.x+5,p.y+5);
            label((std::min)(int(p.x),width-85),height-edge+21,tick);
        };
        if(v.kind==Kind::HalfLife){
            auto& m=doc.datasetBindings.halfLife;
            for(int i=1;i<=3;++i)mark(i*v.b,std::ldexp(v.a,-i),m.labels[i-1]);
            for(auto& p:m.points)if(p.visible)mark(p.x,p.y,L"#"+std::to_wstring(p.id));
            label(width/2,edge-20,m.unit);
        }
        int stale=0;
        pins.clear();SendMessageW(w(Markers),LB_RESETCONTENT,0,0);
        for(auto& m:doc.datasetBindings.probes.items){
            if(m.source!=key){if(m.source.chart==key.chart)++stale;continue;}
            pins.push_back(m);
            auto name=L"#"+std::to_wstring(m.id)+L" "+Wide(m.anchor)+L" "+m.tick+L" r"+std::to_wstring(m.revision);
            add(Markers,(m.locked?L"[L] ":L"")+(m.visible?name:L"[-] "+name));
            if(!m.visible)continue;
            std::vector<Hit> found;
            try{found=v.locate(m);}catch(const std::exception&){++stale;continue;}
            if(found.empty()||found.size()>128){++stale;continue;}
            for(auto& p:found){
                if(p.x<left||p.x>right||p.y<bottom||p.y>top){++stale;continue;}
                mark(p.x,p.y,m.tick.empty()?name:m.tick);
                if(p.throughX){
                    auto end=pixel((std::min)(right,*p.throughX),p.y);
                    auto start=pixel(p.x,p.y);MoveToEx(cache,start.x,start.y,nullptr);
                    LineTo(cache,end.x,end.y);Ellipse(cache,end.x-3,end.y-3,end.x+4,end.y+4);
                }
            }
        }
        if(v.kind==Kind::Normal)label(width/2,edge-20,L"μ="+number(v.a)+L"  σ="+number(v.b));
        text(Info,stale?Tr(L"Unresolved markers: ",L"未解析標記：")+std::to_wstring(stale):
            Tr(L"Missing pairs excluded: ",L"排除缺失配對：")+std::to_wstring(v.missing));
        EnableWindow(w(Undo),undo>0);EnableWindow(w(Redo),redo>0);
        InvalidateRect(w(Canvas),nullptr,FALSE);
    }
    static LRESULT CALLBACK plot(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR user){
        auto& d=*reinterpret_cast<Dialog*>(user);
        if(msg==WM_MOUSEMOVE&&(!d.pick.empty()||d.v.data.empty())){
            int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
            if(x>=d.edge&&x<=d.width-d.edge&&y>=d.edge&&y<=d.height-d.edge){
                double a=std::lerp(d.left,d.right,double(x-d.edge)/(d.width-2*d.edge));
                double b=std::lerp(d.top,d.bottom,double(y-d.edge)/(d.height-2*d.edge));
                const wchar_t* origin=Tr(L"Cursor",L"游標");
                if(d.v.data.empty()){
                    b=d.v.analytic(a);origin=d.v.kind==Kind::Normal?L"PDF":Tr(L"Analytic",L"解析值");
                }else{
                    int best=37;
                    for(int j=y-6;j<=y+6;++j)for(int i=x-6;i<=x+6;++i){
                        int dist=(i-x)*(i-x)+(j-y)*(j-y);
                        auto index=d.pick[size_t(j)*d.width+i];
                        if(index&&dist<best){
                            best=dist;auto p=d.v.data[index-1];a=p.x;b=p.y;
                            origin=Tr(L"Observation",L"觀測值");
                        }
                    }
                }
                d.hover=Research::Point{a,b};d.pointer=d.pixel(a,b);
                d.text(Cursor,std::wstring(origin)+L"   "+number(a)+L" / "+number(b));
                TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,hwnd,0};TrackMouseEvent(&track);
            }else {d.pointer.reset();d.hover.reset();d.text(Cursor,L"");}
            InvalidateRect(hwnd,nullptr,FALSE);return 0;
        }
        if(msg==WM_LBUTTONDOWN&&d.pointer&&d.hover){
            d.text(X,exact(d.hover->x));d.text(Y,exact(d.hover->y));
            return 0;
        }
        if(msg==WM_MOUSELEAVE){d.pointer.reset();d.hover.reset();d.text(Cursor,L"");InvalidateRect(hwnd,nullptr,FALSE);return 0;}
        if(msg==WM_ERASEBKGND)return 1;
        if(msg==WM_PRINTCLIENT){BitBlt(HDC(wp),0,0,d.width,d.height,d.cache,0,0,SRCCOPY);return 0;}
        if(msg==WM_PAINT){
            PAINTSTRUCT ps{};auto dc=BeginPaint(hwnd,&ps);
            BitBlt(dc,0,0,d.width,d.height,d.cache,0,0,SRCCOPY);
            if(d.pointer){
                auto p=*d.pointer;auto pen=SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,Theme::Text);
                MoveToEx(dc,p.x,d.edge,nullptr);LineTo(dc,p.x,d.height-d.edge);
                MoveToEx(dc,d.edge,p.y,nullptr);LineTo(dc,d.width-d.edge,p.y);SelectObject(dc,pen);
            }
            EndPaint(hwnd,&ps);return 0;
        }
        return DefSubclassProc(hwnd,msg,wp,lp);
    }
    void init(){
        reset();
        auto dip=[&](int n){return Scale(h,n);};
        RECT r{};GetClientRect(h,&r);
        int gap=dip(8),b=dip(28),step=b+gap,side=(std::min)(dip(256),int(r.right/3)),end=r.right-side-gap;
        width=end-2*gap;height=r.bottom-(v.data.empty()?3:4)*step;edge=dip(44);
        if(width<=2*edge||height<=2*edge||r.bottom<12*step)throw std::runtime_error("Display too small");
        auto make=[&](int id,const wchar_t* type,std::wstring caption,int x,int y,int cx,int cy,DWORD style){
            auto c=CreateWindowExW(0,type,caption.c_str(),WS_CHILD|WS_VISIBLE|style,x,y,cx,cy,h,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
            if(!c)throw std::runtime_error("Cannot create ICIA control");
            UI::Native::ApplyControl(c);
        };
        auto button=[&](int id,std::wstring label,int col,int row){
            make(id,L"BUTTON",label,end+col*(side+gap)/2,gap+step*row,(side-gap)/2,b,WS_TABSTOP);
        };
        make(Title,L"STATIC",Wide(v.key.dataset)+L"    "+Wide(v.key.semantics)+
            (v.key.semantics=="ECDF"?Tr(L"   Sample range only · read only",L"   限樣本範圍 · 唯讀"):v.kind==Kind::Normal?Tr(L"   PDF (density)",L"   機率密度"):v.kind==Kind::Discrete&&v.key.semantics!="line"?Tr(L"   Observations only",L"   僅原始觀測值"):L""),
            gap,gap,v.key.semantics=="line"?width/2:width,b,SS_ENDELLIPSIS);
        if(v.key.semantics=="line"){
            make(Semantics,L"COMBOBOX",L"",gap+width/2,gap,width/2,5*step,CBS_DROPDOWNLIST|WS_TABSTOP);
            for(auto label:{Tr(L"Observed",L"原始觀測"),Tr(L"Linear interpolation",L"線性內插"),Tr(L"Step [a,b)",L"階梯 [a,b)")})
                SendMessageW(w(Semantics),CB_ADDSTRING,0,LPARAM(label));
            SendMessageW(w(Semantics),CB_SETCURSEL,0,0);
        }
        if(!v.data.empty()){
            int part=width/6,y=height+3*step;
            const wchar_t* names[]={L"X−",L"X+",L"Y−",L"Y+"};
            for(int i=0;i<4;i++){
                int x=gap+i*part;
                make(730+i,L"STATIC",names[i],x,y,b,b,SS_CENTERIMAGE);
                make(LowX+i,L"EDIT",L"",x+b,y,part-b-gap,b,WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL);
            }
            make(Zoom,L"BUTTON",Tr(L"Range",L"套用"),gap+4*part,y,part-gap,b,WS_TABSTOP);
            make(Full,L"BUTTON",Tr(L"Full",L"完整"),gap+5*part,y,part-gap,b,WS_TABSTOP);
            loadRange();
        }
        make(Canvas,L"STATIC",L"",gap,step,width,height,SS_NOTIFY);
        make(Cursor,L"STATIC",L"",gap,step+height,width,b,0);
        make(Info,L"STATIC",L"",gap,2*step+height,width-3*b,b,SS_ENDELLIPSIS);
        make(Previous,L"BUTTON",L"‹",width-2*b,height+2*step,b,b,WS_TABSTOP);
        make(Next,L"BUTTON",L"›",width-b+gap,height+2*step,b,b,WS_TABSTOP);
        EnableWindow(w(Previous),FALSE);EnableWindow(w(Next),FALSE);
        for(int i=0;i<2;++i)make(i?Y:X,L"EDIT",L"0",end+i*(side+gap)/2,gap,(side-gap)/2,b,WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL);
        button(ByX,L"X → Y",0,1);button(ByY,L"Y → X",1,1);
        for(auto id:{Hits,Markers})make(id,L"LISTBOX",L"",end,gap+step*(id==Hits?2:7),side,step*2-gap,
            LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL|WS_TABSTOP|WS_BORDER);
        make(Anchor,L"COMBOBOX",L"",end,gap+4*step,side,6*step,CBS_DROPDOWNLIST|WS_TABSTOP);
        for(auto s:{Tr(L"Fixed XY",L"固定座標"),Tr(L"Live X",L"依 X 連動"),Tr(L"Live Y",L"依 Y 連動"),Tr(L"Live Y / max (0, 1]",L"依最大值比例連動 (0, 1]")})add(Anchor,s);
        SendMessageW(w(Anchor),CB_SETCURSEL,0,0);
        make(Tick,L"EDIT",L"",end,gap+5*step,side,b,WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL);
        SendMessageW(w(Tick),EM_SETCUEBANNER,TRUE,LPARAM(Tr(L"Tick label",L"刻度文字")));
        button(AddPin,Tr(L"Pin",L"固定"),0,6);button(MovePin,Tr(L"Update",L"更新"),1,6);
        button(LockPin,Tr(L"Lock",L"鎖定"),0,9);button(Visibility,Tr(L"Show/hide",L"顯示切換"),1,9);
        button(Erase,Tr(L"Delete",L"刪除"),0,10);button(Save,L"PNG",1,10);
        button(Undo,Tr(L"Undo",L"復原"),0,11);button(Redo,Tr(L"Redo",L"重做"),1,11);
        if(v.key.semantics=="ECDF"){
            for(int id:{int(Anchor),int(Tick),int(AddPin),int(MovePin),int(LockPin),int(Visibility),int(Erase),
                        int(Undo),int(Redo),int(Markers),int(LowX),int(HighX),int(LowY),int(HighY),int(Zoom),int(Full)})
                EnableWindow(w(id),FALSE);
        }
        BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=width;
        bi.bmiHeader.biHeight=-height;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
        cache=CreateCompatibleDC(nullptr);bitmap=CreateDIBSection(cache,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
        if(!cache||!bitmap||!bits)throw std::runtime_error("ICIA surface unavailable");
        prior=HBITMAP(SelectObject(cache,bitmap));
        SelectObject(cache,HFONT(SendMessageW(w(X),WM_GETFONT,0,0)));
        SetWindowSubclass(w(Canvas),plot,1,DWORD_PTR(this));render();
    }
    void command(int id,int event){
        if(id==IDCANCEL){EndDialog(h,0);return;}
        if(epoch!=live.Revision())throw std::runtime_error("Document changed. Reopen ICIA.");
        if(v.key.semantics=="ECDF"&&id!=ByX&&id!=ByY&&id!=Hits&&id!=Next&&id!=Previous&&id!=Save)return;
        if((id==Zoom||id==Full)&&!v.data.empty()){changeRange(id==Full);return;}
        if(id==Save){
            wchar_t file[MAX_PATH]{};
            OPENFILENAMEW of{sizeof(of)};of.hwndOwner=h;of.lpstrFile=file;of.nMaxFile=MAX_PATH;
            of.lpstrFilter=L"PNG\0*.png\0";of.lpstrDefExt=L"png";of.Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
            if(!GetSaveFileNameW(&of))return;
            if(epoch!=live.Revision())throw std::runtime_error("Stale chart");
            GdiFlush();auto bytes=static_cast<uint8_t*>(bits);
            for(size_t i=3;i<size_t(width)*height*4;i+=4)bytes[i]=255;
            if(!EncodePngBgra(file,width,height,bytes,width*4))throw std::runtime_error("PNG failed");
            text(Info,file);return;
        }
        if(id==Semantics&&event==CBN_SELCHANGE){
            int k=int(SendMessageW(w(Semantics),CB_GETCURSEL,0,0));
            if(k&&(v.missing||std::adjacent_find(v.data.begin(),v.data.end(),
                [](auto a,auto b){return a.x>=b.x;})!=v.data.end())){
                SendMessageW(w(Semantics),CB_SETCURSEL,v.kind==Kind::Linear?1:v.kind==Kind::Step?2:0,0);
                throw std::runtime_error("Requires strictly increasing X and complete pairs");
            }
            v.kind=k==1?Kind::Linear:k==2?Kind::Step:Kind::Discrete;
            v.key.semantics=k==1?"line.linear":k==2?"line.step":"line";
            offset=0;hits.clear();page();pointer.reset();hover.reset();render();return;
        }
        if(id==Next&&offset+512<hits.size()){offset+=512;page();return;}
        if(id==Previous&&offset>=512){offset-=512;page();return;}
        if(id==ByX||id==ByY){
            offset=0;hits.clear();page();
            auto result=inspect(v,{v.key,v.revision,num(ReadText(w(id==ByX?X:Y))),id==ByY},true);
            if(result.status==QueryStatus::Invalid||result.status==QueryStatus::Overflow)
                throw std::invalid_argument("Outside domain or coordinate range");
            if(result.status!=QueryStatus::Ok&&result.status!=QueryStatus::NoHit)
                throw std::runtime_error("Source unavailable");
            hits=std::move(result.hits);page();return;
        }
        auto index=[&](int box){return size_t(SendMessageW(w(box),LB_GETCURSEL,0,0));};
        if(id==Hits&&event==LBN_SELCHANGE){
            auto p=hits.at(offset+index(Hits));hover.reset();text(X,exact(p.x));text(Y,exact(p.y));
            if(p.x<left||p.x>right||p.y<bottom||p.y>top){
                if(!v.data.empty())changeRange(true);
                if(!std::isfinite((std::max)(right,p.x)-(std::min)(left,p.x)))throw std::runtime_error("View overflow");
                left=(std::min)(left,p.x);right=(std::max)(right,p.x);render();
            }
            pointer=pixel(p.x,p.y);InvalidateRect(w(Canvas),nullptr,FALSE);return;
        }
        static const std::array<std::string,4> anchors{"fixed","x","y","ratio"};
        if(id==Markers&&event==LBN_SELCHANGE){
            auto& m=pins.at(index(Markers));text(X,exact(m.x));text(Y,exact(m.y));text(Tick,m.tick);
            SendMessageW(w(Anchor),CB_SETCURSEL,std::find(anchors.begin(),anchors.end(),m.anchor)-anchors.begin(),0);return;
        }
        if(id==Undo||id==Redo){
            if(id==Undo&&undo&&live.Undo()){--undo;++redo;}
            if(id==Redo&&redo&&live.Redo()){++undo;--redo;}
            loadRange();
        }else if(id>=AddPin&&id<=Erase){
            ChartProbe m{v.key,v.revision};
            if(id!=AddPin){
                if(index(Markers)>=pins.size())throw std::runtime_error("Select a marker");
                m=pins[index(Markers)];m.revision=v.revision;
            }
            if(id==AddPin||id==MovePin){
                m.x=num(ReadText(w(X)));m.y=num(ReadText(w(Y)));m.tick=ReadText(w(Tick));
                m.anchor=anchors.at(size_t(SendMessageW(w(Anchor),CB_GETCURSEL,0,0)));
            }
            if((id==AddPin||id==MovePin)&&v.kind==Kind::HalfLife&&
                ((m.anchor=="x"||m.anchor=="fixed")&&m.x<0))throw std::runtime_error("Outside domain");
            auto reply=edit(live,epoch,v,id==AddPin?Action::Add:id==MovePin?Action::Change:
                id==LockPin?Action::Lock:id==Visibility?Action::Visibility:Action::Remove,m,true);
            if(reply.status!=Status::Applied){text(Info,reply.status==Status::Locked?L"Locked":
                reply.detail.empty()?L"Invalid marker / unresolved condition":reply.detail);return;}
            ++undo;redo=0;
        }else return;
        epoch=live.Revision();render();
    }
};
INT_PTR CALLBACK procedure(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    auto d=reinterpret_cast<Dialog*>(GetWindowLongPtrW(h,DWLP_USER));
    try{
        if(msg==WM_INITDIALOG){
            d=reinterpret_cast<Dialog*>(lp);d->h=h;SetWindowLongPtrW(h,DWLP_USER,lp);
            SetWindowTextW(h,L"ICIA   ·   F8");
            d->init();return TRUE;
        }
        if(!d)return FALSE;
        if(msg==WM_COMMAND){d->command(LOWORD(wp),HIWORD(wp));return TRUE;}
        if(msg==WM_CLOSE){EndDialog(h,0);return TRUE;}
        if(msg==WM_CTLCOLORDLG||msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX){
            SetTextColor(HDC(wp),Theme::Text);SetBkColor(HDC(wp),Theme::Panel);SetDCBrushColor(HDC(wp),Theme::Panel);
            return INT_PTR(GetStockObject(DC_BRUSH));
        }
    }catch(const std::exception& e){
        if(msg==WM_INITDIALOG){MessageBoxW(h,Wide(e.what()).c_str(),L"ICIA",MB_OK);EndDialog(h,0);}
        else if(d)d->text(Info,Wide(e.what()));
        return TRUE;
    }
    return FALSE;
}
}
void OpenChartProbe(HWND owner,Application::LiveDocumentController& live,HWND data,HWND study,bool board,std::string card){
    try{
        auto epoch=live.Revision();
        ProbeUI::Dialog dialog{live,ProbeUI::resolve(live.Capture(),data,study,board,card),epoch};
        struct {DLGTEMPLATE t;WORD menu,cls,title;} spec{};
        spec.t.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER|WS_CLIPCHILDREN;
        spec.t.cx=478;spec.t.cy=288;
        if(DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&spec.t,owner,ProbeUI::procedure,LPARAM(&dialog))==-1)
            throw std::runtime_error("Cannot open ICIA");
    }catch(const std::exception& e){MessageBoxW(owner,Wide(e.what()).c_str(),L"ICIA",MB_OK|MB_ICONWARNING);}
}
