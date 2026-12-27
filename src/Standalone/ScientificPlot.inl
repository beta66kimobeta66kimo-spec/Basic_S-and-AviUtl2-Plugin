// Render the registered snapshot before entering the modal file dialog.
bool PairPlot(const std::string& recipe){
    for(auto prefix:{"Fit.CompareResponse.v1@","Fit.ErrorGrid.v1@","Time.CursorPair.v1@","Time.RevealPair.v1@","Time.WindowPair.v1@","Time.Reveal.v1@","Time.Cursor.v1@","Time.Window.v1@","Frames.","Fit.ExponentialLogOLS.v1@","Fit.ExponentialNLS.v1@","Fit.ExponentialWNLS.v1@","PDE.Heat.v1@","PDE.Wave.v1@","PDE.Poisson.v1@","Observed.Dose.","Observed.Raster.","Observed.Bifurcation.","Observed.Funnel.","Expansion.Taylor.","Expansion.Fourier.","Signal.STFT.","Signal.PeriodicBand.","Series.Sum.v1@","Series.Product.v1@","Flow.RK4.v1@","Field.Scalar2.v1@","Field.Vector2.v1@","Signal.Spectrum.","Series.v1@","Derivative.v1@","Trapezoid.v1@","Agreement.v1@","Volcano.v1@"})
        if(recipe.starts_with(prefix))return true;
    return false;
}
bool CanPlotModel(const State& s){
    auto r=s.selected?s.view.Resolve(*s.selected):nullptr;
    if(!r||r->revision!=1||r->dataset.lineage.size()!=1||s.revision!=s.live->Revision())return false;
    auto& m=r->dataset.lineage.front().transformationId;
    return PairPlot(m)||m.starts_with("Phase.TP.v1@")||m.starts_with("PK.IV.v1@")||m.starts_with("PK.Oral.v1@")||
        m.starts_with("MM.v1@")||m.starts_with("MM.Competitive.v1@")||
        m.starts_with("Ternary.Normalize.v1@")||m.starts_with("Ternary.Strict.v1@");
}

std::vector<uint32_t> PlotSnapshot(const Application::DatasetRecord& r,bool connected,bool density,double progress=1.){
    using namespace ScientificData::Models;
    const auto& d=r.dataset;
    const auto& m=d.lineage.front().transformationId;
    const bool tri=m.starts_with("Ternary."),pk=m.starts_with("PK."),comp=m.starts_with("MM.Competitive.");
    require(tri||!connected,"Select a ternary snapshot");
    const size_t n=d.rows.size();
    bool pair=PairPlot(m),spectrum=m.starts_with("Signal.Spectrum."),points=m.starts_with("Agreement.")||m.starts_with("Volcano.");
    require(!density||spectrum,"PSD requires a spectrum");
    bool sum=m.starts_with("Series.Sum.")||m.starts_with("Series.Product."),flow=m.starts_with("Flow.RK4."),
        pde=m.starts_with("PDE."),scalarGrid=pde||m.starts_with("Field.Scalar2."),vectorGrid=m.starts_with("Field.Vector2.");
    bool observed=m.starts_with("Frames."),waveFrames=m.starts_with("Frames.Wave."),staticGrid=m.starts_with("Frames.Static.");
    scalarGrid|=observed&&!waveFrames;
    const size_t first=waveFrames?1:2;
    ObservationFrame frame{2,0};
    if(observed&&!staticGrid)frame=observationAt(d,first,progress);
    bool dual=m.starts_with("Time.")&&m.find("Pair.v1@")!=std::string::npos;
    bool modelPair=m.starts_with("Fit.CompareResponse.v1@"),surfaceError=m.starts_with("Fit.ErrorGrid.v1@");
    scalarGrid|=surfaceError;
    bool expFit=(m.starts_with("Fit.ExponentialLogOLS.v1@")||m.starts_with("Fit.ExponentialNLS.v1@")||m.starts_with("Fit.ExponentialWNLS.v1@"));
    bool expansion=m.starts_with("Expansion."),stft=m.starts_with("Signal.STFT."),band=modelPair||expFit||expansion||m.starts_with("Signal.PeriodicBand.");
    bool raster=m.starts_with("Observed.Raster."),funnel=m.starts_with("Observed.Funnel.");
    points=points||modelPair||expFit||m.starts_with("Observed.");
    bool compare=modelPair||(sum&&d.columns.size()==5);
    int yi=density?2:1;
    const bool animated=pde&&d.columns.size()>6;
    Numerical::Cartesian::SampleTime sample;
    if(animated){
        require(!m.starts_with("PDE.Poisson.")&&d.columns[2].id=="Value"&&d.columns[3].id=="Initial"&&d.columns[5].id=="Time","Unexpected PDE mapping");
        sample=Numerical::Cartesian::selectTime(d.columns,progress);
    }
    require(n&&n<=(pair?131072:10001)&&d.columns.size()==(pair?(modelPair?10:surfaceError?3:dual?3:observed?(staticGrid?3:d.columns.size()):expFit?8:stft||expansion?4:band?3:pde?(animated?d.columns.size():6):scalarGrid?10:vectorGrid?11:flow?4:compare?5:spectrum?5:m.starts_with("Series.")?3:2):KineticChart::kind(d)==3?3:tri?6:comp?12:10),"Invalid snapshot");
    const auto get=[&](size_t i,size_t j){return scalar(d.rows[i].cells.at(observed&&j==first?frame.column:animated&&j==2?sample.column:j));};
    if(!pair&&KineticChart::kind(d)){
        std::vector<uint32_t> pixels;
        auto plot=KineticChart::make(d);
        KineticChart::render(plot,1100,720,false,GetUILanguage()==UILanguage::TraditionalChinese,pixels);
        return pixels;
    }
    double xmin=pair?get(0,0):0,ymin=pair?get(0,yi):0;
    double xmax=xmin,ymax=ymin;
    for(size_t i=0;i<n;++i){
        double x=get(i,0),y=get(i,yi);
        if(band||dual){ymax=std::max(ymax,get(i,2));ymin=std::min(ymin,get(i,2));}
        if(compare){ymax=std::max(ymax,get(i,3));ymin=std::min(ymin,get(i,3));}
        require(pair||(x>=0&&y>=0),"Invalid plot domain");
        xmin=std::min(xmin,x);ymin=std::min(ymin,y);
        if(tri)require(x<=1&&y<=.867,"Invalid composition");
        xmax=std::max(xmax,x);ymax=std::max(ymax,y);
    }
    if(waveFrames)for(auto& row:d.rows)for(size_t j=1;j<d.columns.size();++j){
        double value=scalar(row.cells.at(j));ymin=std::min(ymin,value);ymax=std::max(ymax,value);
    }
    if(observed)require(std::isfinite(ymax-ymin)&&std::isfinite(xmax-xmin),"Axis range overflow");
    bool timed=m.starts_with("Time.");
    size_t beginTime=0,endTime=n,lastTime=n-1;
    double cursor=0;
    if(timed){
        require(progress>=0&&progress<=1&&xmin<xmax&&std::isfinite(xmax-xmin),"Invalid time range");
        cursor=std::lerp(xmin,xmax,progress);
        while(lastTime&&get(lastTime,0)>cursor)--lastTime;
        if(!m.starts_with("Time.Cursor"))endTime=lastTime+1;
        if(m.starts_with("Time.Window")){
            double left=std::lerp(xmin,xmax,std::max(0.,progress-.2));
            while(beginTime<endTime&&get(beginTime,0)<left)++beginTime;
        }
    }
    if(funnel)ymin=0;
    if(pk&&ymax==0)ymax=1;
    if(pair){
        if(xmin==xmax){xmin=std::min(xmin,0.);xmax=std::max(xmax,1.);}
        if(ymin==ymax){ymin=std::min(ymin,0.);ymax=std::max(ymax,1.);}
    }
    require(xmax>xmin&&ymax>ymin&&std::isfinite(xmax-xmin)&&std::isfinite(ymax-ymin),"Degenerate range");
    constexpr int w=1100,h=720;
    struct Surface{
        HDC dc=CreateCompatibleDC(nullptr);
        HBITMAP bitmap{};HFONT font{};
        ~Surface(){if(dc)DeleteDC(dc);if(bitmap)DeleteObject(bitmap);if(font)DeleteObject(font);}
    } surface;
    BITMAPINFO bi{};auto& header=bi.bmiHeader;header.biSize=sizeof(header);
    header.biWidth=w;header.biHeight=-h;header.biPlanes=1;header.biBitCount=32;
    void* pixels=nullptr;auto dc=surface.dc;
    require(dc!=nullptr,"DC unavailable");
    surface.bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
    require(surface.bitmap&&pixels&&SelectObject(dc,surface.bitmap),"PNG unavailable");
    RECT rect{0,0,w,h};FillRect(dc,&rect,HBRUSH(GetStockObject(WHITE_BRUSH)));
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(42,35,58));
    surface.font=CreateFontW(-21,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");
    if(surface.font)SelectObject(dc,surface.font);
    SelectObject(dc,GetStockObject(DC_PEN));SelectObject(dc,GetStockObject(DC_BRUSH));
    auto units=[&](int i){return d.columns[i].unit?L" ("+Wide(*d.columns[i].unit)+L")":std::wstring{};};
    auto label=[&](int x,int y,std::wstring t){TextOutW(dc,x,y,t.data(),int(t.size()));};
    auto number=[](double v){std::wostringstream out;out<<std::setprecision(8)<<v;return out.str();};
    if(pair){
        std::wstring title=spectrum?(density?L"Power spectral density":L"Amplitude spectrum"):
            m.starts_with("Volcano.")?L"Volcano · supplied p-values":
            m.starts_with("Agreement.")?L"Paired differences · no agreement limits":
            m.starts_with("Trapezoid.")?L"Cumulative trapezoid integral":
            m.starts_with("Derivative.")?L"Numerical derivative":L"Partial sums";
        if(raster)title=L"Spike raster · supplied events";
        if(funnel)title=L"Funnel · reported effects vs SE · no pooled estimate or bias test";
        if(m.starts_with("Observed.Dose."))title=L"Dose–response · observations only";
        if(m.starts_with("Observed.Bifurcation."))title=L"Bifurcation · supplied states only";
        if(sum){
            title=m.starts_with("Series.Product.")?L"Partial product":L"Partial sum";
            title+=m.ends_with("/finite")?L" · Fixed terms":m.ends_with("/small-updates")?L" · Small updates (not proof)":L" · Inconclusive";
        }
        if(stft)title=L"STFT · peak one-sided amplitude per tile · Δf = "+number(get(1,1))+L" Hz";
        if(band)title=L"Periodic filter · input (orange), filtered (purple) · output times";
        if(timed){
            title=Wide(m.substr(0,m.find(".v1@")))+L" · t = "+number(cursor)+units(0);
            if(beginTime==endTime)title+=L" · No observations in window";
            else{
                size_t start=lastTime;while(start&&get(start-1,0)==get(lastTime,0))--start;
                title+=L" · observed @ "+number(get(lastTime,0))+L" : "+(start==lastTime?number(get(lastTime,1))+units(1):std::to_wstring(lastTime-start+1)+L" values");
            }
        }
        if(modelPair)title=L"Exp (orange) RMSE "+number(get(0,6))+L"  /  Linear RMSE "+number(get(0,7))+L"  ·  in sample";
        if(expFit)title=std::wstring(m.starts_with("Fit.ExponentialWNLS")?L"Exp WNLS · unweighted errors":m.starts_with("Fit.ExponentialNLS")?L"Exp NLS":L"Exponential log-OLS")+L" · fitted (orange) · r = "+number(get(0,4))+L" /s · RMSE = "+number(get(0,6))+L" · MAE = "+number(get(0,7));
        if(expansion)title=Wide(m.substr(0,m.find(".v1@")))+L" · supplied coefficients · original (orange), approximation (purple)";
        if(flow)title=L"Streamline · RK4 · XY projection";
        if(animated)title=Wide(m.substr(0,m.find(".v1@")))+L" · t = "+number(get(0,5)*sample.fraction)+
            (sample.fixed?L" · fixed scale":L" · auto scale")+L" · dimensionless";
        else if(pde)title=Wide(m.substr(0,m.find(".v1@")))+L" · unit square · cell centres · auto scale";
        else if(surfaceError)title=L"RMSE · X amplitude, Y rate (/s) · local scan, 25 x 25 · dark = high";
        else if(scalarGrid)title=L"Scalar · linear filled contours · 9 levels · dark = high";
        if(observed)title=(waveFrames?L"Wave":L"Grid")+std::wstring(staticGrid?L" · static · ":L" · previous · fixed scale · ")+Wide(d.columns[frame.column].displayName);
        if(vectorGrid)title=L"Vector field · arrow length proportional to magnitude";
        if(spectrum){
            title+=m.starts_with("Signal.Spectrum.0.")?L" · Rectangular":m.starts_with("Signal.Spectrum.1.")?L" · Periodic Hann":L" · Periodic Hamming";
            title+=L" · Δf = "+number(get(1,0))+L" Hz · one-sided";
            ymin=0;
        }
        label(42,24,title+L"   |   "+std::to_wstring(n)+(spectrum?L" bins":L" rows"));
    }else label(42,24,Wide(m.substr(0,m.find('/')))+L"    |    "+Wide(r.id.value)+L"    |    n = "+std::to_wstring(n));
    auto line=[&](int a,int b,int c,int e){MoveToEx(dc,a,b,nullptr);LineTo(dc,c,e);};
    const int plotLeft=scalarGrid||vectorGrid?235:110;
    const int plotWidth=scalarGrid||vectorGrid?500:750;
    auto px=[&](double x){return tri?int(250+600*x):int(plotLeft+plotWidth*((x-xmin)/(xmax-xmin)));};
    auto py=[&](double y){return tri?int(620-600*y):int((funnel?120:620)+(funnel?500:-500)*((y-ymin)/(ymax-ymin)));};
    constexpr COLORREF ink=RGB(61,51,80);
    SetDCPenColor(dc,ink);
    if(tri){
        SetDCPenColor(dc,RGB(220,216,233));
        for(int j=1;j<10;++j){
            int y=620-52*j;
            line(250+30*j,y,850-30*j,y);
            line(250+60*j,620,550+30*j,100+52*j);
            line(850-60*j,620,550-30*j,100+52*j);
            label(206+30*j,y-7,std::to_wstring(j*10)+L"%");
        }
        SetDCPenColor(dc,ink);
        if(connected){
            label(42,49,L"Line follows snapshot row order");
            MoveToEx(dc,px(get(0,0)),py(get(0,1)),nullptr);
            for(size_t i=1;i<n;++i)LineTo(dc,px(get(i,0)),py(get(i,1)));
        }
        line(250,620,850,620);line(250,620,550,100);line(550,100,850,620);
        label(245,635,L"A");label(850,635,L"B");label(546,73,L"C");
    }else{
        line(plotLeft,120,plotLeft,620);line(plotLeft,620,plotLeft+plotWidth,620);
        label(110,78,pair?Wide(d.columns[waveFrames?frame.column:yi].displayName)+(density&&units(yi).empty()?L" (signal²/Hz)":units(yi)):pk?L"C (mg/L)":L"v"+units(1)+L"   |   points = observed, curves = fitted model");
        label(410,659,pair?Wide(d.columns[0].displayName)+units(0):pk?L"Time (s)    |    Research / Educational Simulation Only":L"S"+units(0));
        for(int j=0;j<=4;++j){
            label(plotLeft-22+plotWidth*j/4,632,number(std::lerp(xmin,xmax,j*.25)));
            label(plotLeft-105,funnel?112+125*j:612-125*j,number(std::lerp(ymin,ymax,j*.25)));
        }
    }
    constexpr COLORREF colors[]={RGB(93,65,164),RGB(0,130,117),RGB(195,72,30),RGB(49,101,171),
        RGB(165,59,122),RGB(121,112,18),RGB(21,67,72),RGB(102,54,37)};
    if(modelPair){
        SetDCPenColor(dc,colors[1]);MoveToEx(dc,px(get(0,0)),py(get(0,3)),nullptr);
        for(size_t i=1;i<n;++i)LineTo(dc,px(get(i,0)),py(get(i,3)));
        for(int j=0;j<2;++j){
            int t=160+120*j;
            SetDCPenColor(dc,colors[2-j]);line(875,t,904,t);
            label(910,t-9,j?L"Linear OLS":L"Exp NLS");
            label(878,t+20,L"MAE "+number(get(0,8+j)));
            label(878,t+46,L"RMSE "+number(get(0,6+j)));
        }
    }else if(compare){
        SetDCPenColor(dc,colors[2]);line(110,py(get(0,3)),860,py(get(0,3)));
        label(878,125,L"Reference");label(878,150,number(get(0,3)));
        label(878,195,L"Final absolute error");label(878,220,number(get(n-1,4)));
        double maximum=0;
        for(size_t i=0;i<n;i++)maximum=std::max(maximum,get(i,4));
        label(878,290,L"|Error| vs n");label(878,315,number(maximum));
        SetDCPenColor(dc,colors[1]);
        for(size_t i=0;i<n;i++){
            int x=880+int(180*i/std::max<size_t>(1,n-1)),y=470-(maximum?int(120*(get(i,4)/maximum)):0);
            if(i)LineTo(dc,x,y);else MoveToEx(dc,x,y,nullptr);
        }
        label(878,478,L"0");
    }
    if(stft){
        size_t bins=1;while(bins<n&&get(bins,0)==get(0,0))bins++;
        require(bins>1&&n%bins==0,"Invalid STFT");
        const size_t frames=n/bins;
        double peak=0;for(size_t i=0;i<n;i++)peak=std::max(peak,get(i,2));
        const size_t wTiles=std::min<size_t>(750,frames),hTiles=std::min<size_t>(500,bins);
        std::vector<double> tiles(wTiles*hTiles);
        for(size_t i=0;i<n;i++){
            auto& value=tiles[(i/bins)*wTiles/frames+((i%bins)*hTiles/bins)*wTiles];
            value=std::max(value,get(i,2));
        }
        for(size_t y=0;y<hTiles;y++)for(size_t x=0;x<wTiles;x++){
            double a=peak?tiles[y*wTiles+x]/peak:0;
            SetDCBrushColor(dc,RGB(int(241-178*a),int(240-194*a),int(250-112*a)));
            RECT tile{110+int(x*750/wTiles),620-int((y+1)*500/hTiles),110+int((x+1)*750/wTiles),620-int(y*500/hTiles)};
            FillRect(dc,&tile,HBRUSH(GetStockObject(DC_BRUSH)));
        }
        label(878,120,L"Peak (dark)");label(878,145,number(peak));label(878,185,L"0 (light)");
        label(878,230,L"Frames: "+std::to_wstring(frames));
    }else if(scalarGrid||vectorGrid){
#include "FieldPlot.inl"
        if(surfaceError){
            size_t minimum=0;
            for(size_t i=1;i<n;++i)if(get(i,2)<get(minimum,2))minimum=i;
            int gx=px(get(minimum,0)),gy=py(get(minimum,1));
            SetDCPenColor(dc,colors[0]);line(gx-6,gy,gx+6,gy);line(gx,gy-6,gx,gy+6);
            label(880,550,L"+ Grid minimum");
            label(880,575,L"A = "+number(get(minimum,0)));
            label(880,600,L"r = "+number(get(minimum,1)));
        }
    }else {
    if(band){
        SetDCPenColor(dc,colors[2]);MoveToEx(dc,px(get(0,0)),py(get(0,2)),nullptr);
        for(size_t i=1;i<n;++i)LineTo(dc,px(get(i,0)),py(get(i,2)));
    }
    if(timed){
        SetDCPenColor(dc,colors[2]);line(px(cursor),120,px(cursor),620);
    }
    if(dual){
        for(size_t j=1;j<=2;++j){
            SetDCPenColor(dc,colors[j-1]);
            line(875,140+int(j)*55,904,140+int(j)*55);
            label(912,130+int(j)*55,Wide(d.columns[j].displayName).substr(0,14));
            label(912,151+int(j)*55,number(get(lastTime,j)));
        }
        SetDCPenColor(dc,colors[1]);SetDCBrushColor(dc,colors[1]);
        for(size_t i=beginTime;i<endTime;++i){
            int x=px(get(i,0)),y=py(get(i,2));
            if(i>beginTime&&get(i,0)>get(i-1,0)&&(i<2||get(i-2,0)!=get(i-1,0))&&(i+1==n||get(i,0)!=get(i+1,0)))
                line(px(get(i-1,0)),py(get(i-1,2)),x,y);
            Rectangle(dc,x-3,y-3,x+4,y+4);
        }
    }
    for(size_t i=beginTime;i<endTime;++i){
        int x=px(get(i,0)),y=py(get(i,yi));
        size_t k=0;
        SetDCPenColor(dc,colors[k]);SetDCBrushColor(dc,colors[k]);
        if(timed){
            if(i>beginTime&&get(i,0)>get(i-1,0)&&(i<2||get(i-2,0)!=get(i-1,0))&&(i+1==n||get(i,0)!=get(i+1,0)))
                line(px(get(i-1,0)),py(get(i-1,1)),x,y);
            if(get(i,0)==get(lastTime,0))SetDCBrushColor(dc,colors[2]);
            Ellipse(dc,x-4,y-4,x+5,y+5);
        }
        else if(raster)line(x,y-5,x,y+6);
        else if(spectrum){line(x,620,x,y);Ellipse(dc,x-3,y-3,x+4,y+4);}
        else if(pk||(pair&&!points)){if(i)LineTo(dc,x,y);else MoveToEx(dc,x,y,nullptr);}
        else Ellipse(dc,x-4,y-4,x+5,y+5);
    }
    }
    GdiFlush();
    auto bytes=static_cast<uint8_t*>(pixels);
    for(size_t i=3;i<size_t(w)*h*4;i+=4)bytes[i]=255;
    auto begin=static_cast<uint32_t*>(pixels);
    return std::vector<uint32_t>(begin,begin+size_t(w)*h);
}

void ExportModelPlot(State& s,bool connected,bool density=false){
    const auto& r=*s.view.Resolve(*s.selected);
    auto snapshot=PlotSnapshot(r,connected,density);
    auto bytes=reinterpret_cast<uint8_t*>(snapshot.data());
    constexpr int w=1100,h=720;
    wchar_t file[MAX_PATH]{};
    OPENFILENAMEW of{sizeof(of)};of.hwndOwner=s.window;of.lpstrFile=file;of.nMaxFile=MAX_PATH;
    of.lpstrFilter=L"PNG\0*.png\0";of.lpstrDefExt=L"png";
    of.Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
    if(GetSaveFileNameW(&of)&&!Application::EncodePngBgra(file,w,h,bytes,w*4))
        Message(s,Tr(L"PNG export failed",L"PNG \u532f\u51fa\u5931\u6557"));
}
