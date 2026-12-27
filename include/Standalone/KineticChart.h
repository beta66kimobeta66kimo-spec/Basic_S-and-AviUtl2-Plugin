// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Application/PhaseBoundary.h"
#include "Application/ObservationFrames.h"
#include "DatasetChartAdapter.h"
#include <iomanip>
#include <sstream>
#include <windows.h>

namespace KineticChart {
using namespace ScientificData::Models;
inline int kind(const DataModel::TypedDataset& d){
    if(d.lineage.size()!=1)return 0;
    const auto& m=d.lineage.front().transformationId;
    if(m.starts_with("Frames.Grid.v1@")||m.starts_with("Frames.Static.v1@"))return 6;
    if(m.starts_with("Frames.Wave.v1@"))return 11;
    if(m.starts_with("Time.RevealPair.v1@")||m.starts_with("Time.CursorPair.v1@")||m.starts_with("Time.WindowPair.v1@"))return 10;
    if(m.starts_with("Time.Reveal.v1@")||m.starts_with("Time.Cursor.v1@")||m.starts_with("Time.Window.v1@"))return 10;
    if((m.starts_with("Fit.ExponentialLogOLS.v1@")||m.starts_with("Fit.ExponentialNLS.v1@")||m.starts_with("Fit.ExponentialWNLS.v1@"))||m.starts_with("Observed.Dose.")||m.starts_with("Observed.Funnel.")||m.starts_with("Observed.Bifurcation.")||m.starts_with("Observed.Raster."))return 10;
    if(m.starts_with("Field.Scalar2.v1@")||m.starts_with("PDE.Heat.v1@")||m.starts_with("PDE.Wave.v1@")||m.starts_with("PDE.Poisson.v1@"))return 6;
    if(m.starts_with("Field.Vector2.v1@"))return 7;
    if(m.starts_with("Signal.STFT."))return 8;
    if(m.starts_with("Expansion.Taylor.")||m.starts_with("Expansion.Fourier."))return 9;
    if(m.starts_with("Phase.TP.v1@"))return 3;
    if(m.starts_with("Series.Sum.v1@")||m.starts_with("Series.Product.v1@"))return 4;
    if(m.starts_with("Signal.PeriodicBand."))return 5;
    return m.starts_with("MM.Competitive.v1@")?2:m.starts_with("MM.v1@")?1:0;
}
inline bool matches(const DataModel::TypedDataset& d,const DataModel::DatasetChartMapping& m){
    const auto type=kind(d);
    return type&&(type==11?(d.columns.size()>2&&m.xColumnId=="x"&&m.yColumnId==d.columns[1].id):type==10?(m.xColumnId=="x"&&m.yColumnId=="y"):type==6||type==7?(m.xColumnId=="X"&&m.yColumnId=="Y"):
        type==8?(m.xColumnId=="time"&&m.yColumnId=="hz"):
        type==9?(m.xColumnId=="X"&&m.yColumnId=="Approximation"):type==4?(m.xColumnId=="n"&&m.yColumnId=="Partial"):
        kind(d)==5?(m.xColumnId=="time"&&m.yColumnId=="filtered"):kind(d)==3?(m.xColumnId=="T"&&m.yColumnId=="P"):(m.xColumnId=="S"&&m.yColumnId=="Fitted"))&&
        (m.groupColumnId.empty()||(kind(d)==2&&m.groupColumnId=="I"))&&
        m.seriesColumnId.empty()&&m.additionalValueColumnIds.empty()&&m.timeColumnId.empty()&&
        m.facetColumnId.empty()&&m.dataViewDimensionColumnId.empty()&&m.categoryColumnId.empty()&&
        m.source==DataModel::DatasetChartSource::Original;
}
struct AxisScale {
    bool log{};
    double map(double raw) const {
        require(std::isfinite(raw)&&(!log||raw>0),"Invalid axis value");
        return log?std::log10(raw):raw;
    }
    double inverse(double mapped) const {
        double v=log?std::pow(10.,mapped):mapped;
        require(std::isfinite(v)&&(!log||v>0),"Invalid axis inverse");
        return v;
    }
};
struct Point {double x,y;uint64_t row;double raw{};};
struct Group {
    double level{};
    std::wstring label;
    std::vector<Point> observed; // points only, no connection in input order
    std::vector<Point> fitted;
    bool region{},point{},path{};
};
struct Model {
    std::string source,recipe;
    std::wstring xUnit,yUnit;
    double xmax{},ymax{},xmin{},ymin{};
    bool tp{},logP{};
    int trace{};
    size_t count{};
    std::vector<Group> groups;
};
inline std::wstring number(double v,int digits=8){
    std::wostringstream s;s.imbue(std::locale::classic());s<<std::setprecision(digits)<<v;return s.str();
}
inline Model make(const DataModel::TypedDataset& d){
    if(kind(d)==4||kind(d)==5){
        Model m;m.trace=kind(d);m.recipe=d.lineage.front().transformationId;
        m.count=d.rows.size();m.source=d.sourceId;
        bool signal=m.trace==5,reference=!signal&&d.columns.size()==5;
        require(m.count&&m.count<=131072&&(d.columns.size()==3||reference)&&
            d.columns[0].id==(signal?"time":"n")&&d.columns[1].id==(signal?"filtered":"Partial"),"Invalid trace");
        m.groups.resize((signal||reference)?2:1);
        m.groups[0].label=signal?L"Filtered":m.recipe.starts_with("Series.Sum.")?L"Partial sum":L"Product";
        if(m.groups.size()==2)m.groups[1].label=signal?L"Input":L"Reference";
        for(size_t j=0;j<m.groups.size();++j){
            auto& group=m.groups[j];group.path=true;
            group.observed.reserve(m.count);
            for(auto& row:d.rows){
                double x=scalar(row.cells.at(0)),y=scalar(row.cells.at(j==0?1:signal?2:3));
                if(!j&&group.observed.empty()){m.xmin=m.xmax=x;m.ymin=m.ymax=y;}
                require(group.observed.empty()||group.observed.back().x<x,"Expected increasing trace");
                m.xmax=x;m.ymin=(std::min)(m.ymin,y);m.ymax=(std::max)(m.ymax,y);
                group.observed.push_back({x,y,row.stableId,y});
            }
        }
        auto expand=[](double& lo,double& hi){
            if(lo==hi){if(lo>0)lo=0;else if(lo<0)hi=0;else hi=1;}
            require(std::isfinite(hi-lo)&&hi>lo,"Unrepresentable plot range");
        };
        expand(m.xmin,m.xmax);expand(m.ymin,m.ymax);return m;
    }
    if(kind(d)==3){
        require(d.columns.size()==3&&d.columns[0].id=="T"&&d.columns[1].id=="P"&&d.columns[2].id=="Boundary"
                &&d.rows.size()>=2&&d.rows.size()<=10000,"Invalid phase snapshot");
        Model m;m.tp=true;m.source=d.lineage.front().sourceDatasetId;m.recipe=d.lineage.front().transformationId;
        m.count=d.rows.size();m.logP=m.recipe.find("/log/")==m.recipe.find('/');
        std::map<std::string,size_t> index;
        bool first=true;
        for(auto& row:d.rows){
            double x=scalar(row.cells.at(0)),p=scalar(row.cells.at(1));
            require(x>=0&&p>=0&&(!m.logP||p>0)&&row.cells.at(2).HasTextValue(),"Invalid T/P");
            double y=AxisScale{m.logP}.map(p);
            if(first){m.xmin=m.xmax=x;m.ymin=m.ymax=y;first=false;}
            m.xmin=(std::min)(m.xmin,x);m.xmax=(std::max)(m.xmax,x);
            m.ymin=(std::min)(m.ymin,y);m.ymax=(std::max)(m.ymax,y);
            auto& name=row.cells[2].textValue;
            auto [it,added]=index.emplace(name,index.size());
            if(added){
                require(index.size()<=8&&name.size()<=256,"Invalid boundary");
                int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,name.data(),int(name.size()),nullptr,0);
                require(n>0,"Invalid boundary name");
                auto& g=m.groups.emplace_back();g.label.resize(n);
                auto role=m.recipe.find("/roles/");
                if(role!=std::string::npos&&role<m.recipe.find(':')){
                    g.region=phaseRegion(name);g.point=phasePoint(name);g.path=phasePath(name);
                }
                MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,name.data(),int(name.size()),g.label.data(),n);
            }
            auto& g=m.groups[it->second];
            g.observed.push_back({x,y,row.stableId,p});g.fitted.push_back(g.observed.back());
        }
        for(auto& g:m.groups)require(g.observed.size()>=(g.region?3:g.point?1:2),"Incomplete boundary");
        auto expand=[](double& lo,double& hi){
            if(lo==hi){if(hi!=0)lo=hi-(std::max)(std::abs(hi)*.05,1e-12);else hi+=1;}
            require(hi>lo,"Degenerate range");
        };
        expand(m.xmin,m.xmax);expand(m.ymin,m.ymax);
        return m;
    }
    bool comp=kind(d)==2;
    require(kind(d)&&d.columns.size()==(comp?12:10)&&!d.rows.empty()&&d.rows.size()<=10000,"Invalid kinetic snapshot");
    const char* names[]={"S","Fitted","Observed","Residual","Vmax","Km","SSE","RMSE","Iterations","Converged","I","Ki"};
    for(size_t j=0;j<d.columns.size();++j)require(d.columns[j].id==names[j],"Unexpected kinetic column");
    Model m;m.source=d.lineage.front().sourceDatasetId;m.recipe=d.lineage.front().transformationId;m.count=d.rows.size();
    auto unit=[&](size_t i){
        auto u=d.columns[i].unit.value_or("");
        if(u.empty())return std::wstring{};
        if(u=="umol/min")return std::wstring(L" (\u03bcmol/min)");
        int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,u.data(),int(u.size()),nullptr,0);
        require(n>0,"Invalid units");std::wstring w(n,L' ');
        MultiByteToWideChar(CP_UTF8,0,u.data(),int(u.size()),w.data(),n);return L" ("+w+L")";
    };
    m.xUnit=unit(0);m.yUnit=unit(1);
    auto first=[&](int k){return scalar(d.rows[0].cells.at(k));};
    double vmax=first(4),km=first(5),ki=comp?first(11):1;
    require(vmax>0&&km>0&&ki>0,"Invalid kinetic parameters");
    m.ymax=vmax;
    std::map<double,std::vector<Point>> levels;
    for(auto& row:d.rows){
        auto get=[&](int k){return scalar(row.cells.at(k));};
        double x=get(0),obs=get(2),level=comp?get(10):0;
        require(x>=0&&level>=0&&obs>=0&&get(4)==vmax&&get(5)==km&&(!comp||get(11)==ki)
            &&get(9)==1&&std::abs(get(1)-velocity(x,vmax,km,level,ki))<=1e-12*vmax,"Invalid kinetic observation or model");
        levels[level].push_back({x,obs,row.stableId});
        require(levels.size()<=8,"Model plot supports up to eight inhibitor levels");
        m.xmax=(std::max)(x,m.xmax);m.ymax=(std::max)(obs,m.ymax);
    }
    require(m.xmax>0,"Degenerate range");
    for(auto& [level,points]:levels){
        Group g{level,comp?L"I = "+number(level,17)+unit(10):L"Fit",std::move(points)};
        for(int j=0;j<=750;++j){
            double x=m.xmax*(j/750.);
            g.fitted.push_back({x,velocity(x,vmax,km,level,ki),0});
        }
        m.groups.push_back(std::move(g));
    }
    return m;
}
// Even-odd membership in the same plotted coordinate space as the supplied polygon.
// No extrapolation. Contacts and overlaps are ambiguous.
inline std::wstring regionAt(const Model& m,double t,double pressure){
    double p=AxisScale{m.logP}.map(pressure);
    std::wstring found;
    for(auto& g:m.groups)if(g.region){
        bool in=false;
        for(size_t i=0,j=g.observed.size()-1;i<g.observed.size();j=i++){
            auto a=g.observed[i],b=g.observed[j];
            if(t<(std::min)(a.x,b.x)||p<(std::min)(a.y,b.y)||p>(std::max)(a.y,b.y))continue;
            if(a.y==b.y){if(t<=(std::max)(a.x,b.x))return {};continue;}
            double crossing=std::lerp(a.x,b.x,(p-a.y)/(b.y-a.y));
            if(std::abs(crossing-t)<=1e-12*(1+std::abs(t)))return {};
            if((a.y>p)!=(b.y>p)&&t>crossing)in=!in;
        }
        if(in){if(!found.empty())return {};found=g.label;}
    }
    return found;
}
struct Hit {int x,y;uint64_t row;double level,s,v;bool phase{};std::wstring group,region;int trace{};};
struct Surface {
    HDC dc=CreateCompatibleDC(nullptr);HBITMAP bitmap{};HFONT font{};
    ~Surface(){if(dc)DeleteDC(dc);if(bitmap)DeleteObject(bitmap);if(font)DeleteObject(font);}
};
inline void render(const Model& m,int w,int h,bool dark,bool zh,std::vector<uint32_t>& pixels,std::vector<Hit>* hits=nullptr,double pathProgress=1){
    require(w>=180&&h>=130&&size_t(w)*h<=64000000,"Invalid model chart size");
    Surface canvas;auto dc=canvas.dc;
    BITMAPINFO bi{};auto& info=bi.bmiHeader;info.biSize=sizeof(info);info.biWidth=w;info.biHeight=-h;info.biPlanes=1;info.biBitCount=32;
    void* raw=nullptr;canvas.bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&raw,nullptr,0);
    require(dc&&canvas.bitmap&&raw&&SelectObject(dc,canvas.bitmap),"Model chart surface failed");
    int fs=std::clamp((std::min)(w/50,h/26),9,22);
    canvas.font=CreateFontW(-fs,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");
    SelectObject(dc,canvas.font);SetBkMode(dc,TRANSPARENT);
    SelectObject(dc,GetStockObject(DC_BRUSH));SelectObject(dc,GetStockObject(DC_PEN));
    auto fg=dark?RGB(234,229,247):RGB(55,45,72);
    SetDCBrushColor(dc,dark?RGB(36,33,46):RGB(255,255,255));
    RECT rect{0,0,w,h};FillRect(dc,&rect,HBRUSH(GetStockObject(DC_BRUSH)));
    SetTextColor(dc,fg);SetDCPenColor(dc,fg);
    auto label=[&](int x,int y,const std::wstring& t){TextOutW(dc,x,y,t.data(),int(t.size()));};
    int left=m.tp?w*14/100:w/10,right=m.tp?w*69/100:w*76/100,top=h/6,bottom=h*84/100;
    auto line=[&](int a,int b,int c,int e){MoveToEx(dc,a,b,nullptr);LineTo(dc,c,e);};
    line(left,top,left,bottom);line(left,bottom,right,bottom);
    label(left,fs/2,(m.trace==4?(zh?L"級數 · 部分結果":L"Series · partial results"):m.trace==5?(zh?L"頻帶濾波":L"Periodic filter"):m.tp?(zh?L"相圖 · T–P":L"Phase diagram · T–P"):m.recipe.starts_with("MM.Competitive")?(zh?L"競爭性抑制":L"Competitive inhibition"):L"Michaelis–Menten")+std::wstring(L"    n = ")+std::to_wstring(m.count));
    if(m.trace){
        auto step=1+size_t(std::clamp(pathProgress,0.,1.)*(m.count-1));
        label(left,2*fs,std::to_wstring(step)+L" / "+std::to_wstring(m.count)+(m.trace==4?
            (zh?L"   不代表已證明收斂":L"   Not a convergence proof"):(zh?L"   輸出時間點":L"   At output times")));
    }else if(m.tp)label(left,2*fs,std::wstring(m.logP?L"P (Pa, log)":L"P (Pa)")+(zh?L"   依列序連線，未推算相平衡":L"   Row order only. No equilibrium inferred."));
    else     label(left,2*fs,L"v"+m.yUnit+(zh?L"    點為觀測值，曲線為擬合值":L"    Points: observed   Curves: fitted"));
    label(w*38/100,h-2*fs,m.trace==4?L"n":m.trace==5?L"t (s)":m.tp?L"T (K)":L"S"+m.xUnit);
    for(int i=0;i<=4;i++){
        label(left+(right-left)*i/4-fs,bottom+3,number(std::lerp(m.xmin,m.xmax,i*.25),4));
        if(!m.logP)label(2,bottom-(bottom-top)*i/4-fs/2,number(std::lerp(m.ymin,m.ymax,i*.25),4));
    }
    if(m.logP){
        int lo=int(std::ceil(m.ymin)),hi=int(std::floor(m.ymax));
        int stride=(std::max)(1,(hi-lo+7)/8);
        if(hi-lo>=1){
            for(int k=lo;k<=hi;k+=stride){
                int py=bottom-int((bottom-top)*((k-m.ymin)/(m.ymax-m.ymin)));
                line(left-4,py,left,py);
                label(2,py-fs/2,number(AxisScale{true}.inverse(k),4));
            }
        }else for(int k=0;k<=4;k++)label(2,bottom-(bottom-top)*k/4-fs/2,
            number(AxisScale{true}.inverse(std::lerp(m.ymin,m.ymax,k*.25)),5));
    }
    constexpr COLORREF light[]={RGB(93,65,164),RGB(0,130,117),RGB(195,72,30),RGB(49,101,171),RGB(165,59,122),RGB(121,112,18),RGB(21,67,72),RGB(102,54,37)};
    constexpr COLORREF night[]={RGB(194,154,255),RGB(86,218,195),RGB(255,150,104),RGB(110,173,255),RGB(243,136,210),RGB(230,207,69),RGB(160,236,253),RGB(241,194,161)};
    auto x=[&](Point p){return left+int((right-left)*((p.x-m.xmin)/(m.xmax-m.xmin)));};
    auto y=[&](Point p){return bottom-int((bottom-top)*((p.y-m.ymin)/(m.ymax-m.ymin)));};
    for(size_t j=0;j<m.groups.size();j++)if(m.groups[j].region){
        auto& g=m.groups[j];std::vector<POINT> pts;
        for(auto p:g.observed)pts.push_back({x(p),y(p)});
        auto color=(dark?night:light)[j];
        auto shade=[&](int c){return dark?(c+110)/4:(c+765)/4;};
        SetDCBrushColor(dc,RGB(shade(GetRValue(color)),shade(GetGValue(color)),shade(GetBValue(color))));
        SetDCPenColor(dc,color);SetPolyFillMode(dc,ALTERNATE);Polygon(dc,pts.data(),int(pts.size()));
    }
    size_t i=0;
    for(auto& g:m.groups){
        auto color=(dark?night:light)[i];SetDCPenColor(dc,color);SetDCBrushColor(dc,color);
        int ly=top+int(i)*fs*2;
        line(right+fs,ly,right+fs*2,ly);label(right+fs*2+4,ly-fs/2,g.label);
        size_t shown=g.path?1+size_t(std::clamp(pathProgress,0.,1.)*(g.observed.size()-1)):g.observed.size();
        if(!g.point&&!g.region){
            const auto& lineData=m.trace?g.observed:g.fitted;
            MoveToEx(dc,x(lineData.front()),y(lineData.front()),nullptr);
            for(size_t j=1;j<(g.path?shown:g.fitted.size());++j)LineTo(dc,x(lineData[j]),y(lineData[j]));
        }
        int r=(std::max)(2,fs/4);
        if(g.point)r*=2;
        for(size_t j=0;j<shown;++j){
            auto p=g.observed[j];
            auto a=x(p),b=y(p);
            if(g.point||g.path&&j+1==shown)Rectangle(dc,a-r,b-r,a+r+1,b+r+1);
            else if(!m.trace||g.observed.size()<100)Ellipse(dc,a-r,b-r,a+r+1,b+r+1);
            if(hits)hits->push_back({a,b,p.row,g.level,p.x,m.tp?p.raw:p.y,m.tp,(m.tp||m.trace)?g.label:L"",{},m.trace});
        }
        ++i;
    }
    GdiFlush();auto start=static_cast<uint32_t*>(raw);
    pixels.assign(start,start+size_t(w)*h);for(auto& p:pixels)p|=0xff000000;
}
}
