// Included in ResultPlot. All coordinates refer to one immutable output row.
using P=Presentation;
const auto mode=Mode();
if(mode!=P::Existing && mode!=P::ClusterPC && !data.rows.empty()){
    const int w=r.right,hgt=r.bottom;
    const size_t nrows=data.rows.size();
    focusRow=std::min(focusRow,nrows-1);
    const auto& row=data.rows[focusRow];
    const auto& c=row.cells;
    auto value=[&](size_t j){return Wide(FormatDatasetCell(data.columns[j],c[j]));};
    auto scalar=[&](const char* key){return std::get<double>(output.outputs.at(key));};
    const auto key=std::to_string(row.stableId);
    int save=dc?begin():0;
    struct Restore { HDC dc; int save; ~Restore(){if(dc)RestoreDC(dc,save);} } guard{dc,save};
    auto text=[&](int y,const std::wstring& s){if(dc)label({0,y,w,y+u},s);};
    auto nav=[&](size_t step){
        if(!dc&&pt.y<u){
            if(pt.x<w/3)focusRow=focusRow<step?0:focusRow-step;
            else if(pt.x>2*w/3)focusRow=std::min(nrows-1,focusRow+step);
            else SwitchTo(P::Overview);
            InvalidateRect(W(Plot),nullptr,FALSE);return true;
        }
        if(dc){
            label({0,0,w/3,u},focusRow?Tr(L"‹ Previous",L"‹ 上一筆"):L"");
            label({w/3,0,2*w/3,u},std::to_wstring(focusRow+1)+L" / "+std::to_wstring(nrows)+
                (mode>=P::Histogram&&mode<=P::ECDF?Tr(L" · Back",L" · 返回"):L""));
            label({2*w/3,0,w,u},focusRow+step<nrows?Tr(L"Next ›",L"下一筆 ›"):L"");
        }
        return false;
    };
    if(mode==P::CoxMartingale||mode==P::CoxDeviance||mode==P::Cook){
        bool cook=mode==P::Cook;
        auto& m=std::get<Statistics::Matrix>(output.outputs.at(cook?"influence":"martingale.deviance"));
        auto& ids=cook?std::get<Statistics::Matrix>(output.outputs.at("row.hi.lo.fit.residual")):m;
        if(!m.rows||m.columns!=(cook?6:4)||ids.rows!=m.rows||ids.columns!=4||w<=2*u||hgt<=4*u)return;
        size_t count=std::min<size_t>(m.rows,2048);
        auto index=[&](size_t j){return count<2?0:j*(m.rows-1)/(count-1);};
        auto valueAt=[&](size_t i){return m.values[m.columns*i+(mode==P::CoxMartingale?2:3)];};
        double low=0,high=0;size_t valid=0;
        for(size_t j=0;j<count;++j){
            auto i=index(j);if(cook&&!m.values[i*6+4])continue;
            low=std::min(low,valueAt(i));high=std::max(high,valueAt(i));++valid;
        }
        if(!valid){text(u,Tr(L"Not estimable",L"無法估計"));return;}
        auto yy=[&](double v){return hgt-2*u-int((hgt-4*u)*normalize(v,low,high));};
        text(0,(cook?std::wstring(L"Cook D"):mode==P::CoxMartingale?L"Martingale":L"Deviance")+L"   "+number(low)+L" … "+number(high));
        text(u,Tr(L"Shown ",L"顯示 ")+std::to_wstring(valid)+L" / "+std::to_wstring(m.rows));
        text(hgt-u,cook?Tr(L"Leverage 0 → 1 · inspect influential rows",L"槓桿值 0 → 1 · 檢查高影響列"):Tr(L"Case order · not follow-up time",L"個案順序 · 非追蹤時間"));
        if(dc)line(u,yy(0),w-u,yy(0));
        int best=u;std::wstring hit;
        for(size_t j=0;j<count;++j){
            auto i=index(j);if(cook&&!m.values[i*6+4])continue;
            double fraction=cook?std::clamp(m.values[i*6],0.,1.):double(i)/std::max<size_t>(m.rows-1,1);
            int x=u+int((w-2*u)*fraction),y=yy(valueAt(i));
            if(dc)Ellipse(dc,x-2,y-2,x+3,y+3);
            else if(int delta=std::abs(x-int(pt.x))+std::abs(y-int(pt.y));delta<best){
                best=delta;
                double hiWord=ids.values[i*4],loWord=ids.values[i*4+1];
                if(hiWord<0||hiWord>4294967295.||loWord<0||loWord>4294967295.)continue;
                hit=L"Row ID "+std::to_wstring((uint64_t(hiWord)<<32)|uint32_t(loWord))+L"   "+number(valueAt(i));
                if(cook)hit+=L"   h = "+number(fraction);
            }
        }
        if(!dc)Say(hit);
        return;
    }
    if(mode==P::Effect||mode==P::VIF||mode==P::Deaths||mode==P::PersonYears){
        bool effect=mode==P::Effect,vif=mode==P::VIF;
        std::vector<std::pair<std::wstring,double>> items;
        if(vif){
            auto& values=std::get<std::vector<double>>(output.outputs.at("vif"));
            for(size_t i=0;i<values.size();++i)items.emplace_back(TermLabel(data.rows[i+1].cells[0].textValue),values[i]);
        }else{
            for(size_t j=0;j<data.columns.size();++j){
                auto& id=data.columns[j].id;
                if(effect?(id!="partialR"&&id!="eta2"&&id!="partialEta2"&&id!="KendallW"&&id!="epsilon2"&&id!="omega2"):id!=(mode==P::Deaths?"dx":"Lx"))continue;
                for(auto& rr:data.rows){
                    if(!rr.cells[j].HasFiniteValue())continue;
                    auto title=effect?Wide(rr.cells[0].textValue):number(rr.cells[0].value)+L"–"+number(rr.cells[0].value+rr.cells[1].value);
                    items.emplace_back(title+L" "+Wide(id),rr.cells[j].value);
                }
            }
        }
        if(items.empty()){text(u,Tr(L"Not estimable",L"無法估計"));return;}
        double hi=effect||vif?1.:0.,lo=0;
        for(auto& item:items){hi=std::max(hi,item.second);lo=std::min(lo,item.second);}
        int lines=std::max(1,hgt/u-3);
        auto start=std::min(focusRow,items.size()-1);
        if(!dc&&pt.y<u){
            focusRow=pt.x<w/2?(start<size_t(lines)?0:start-lines):std::min(start+lines,items.size()-1);
            InvalidateRect(W(Plot),nullptr,FALSE);return;
        }
        text(0,L"‹   "+std::to_wstring(start+1)+L" / "+std::to_wstring(items.size())+L"   ›");
        text(u,vif?Tr(L"VIF = 1 / (1 − R²) · predictor regressions",L"VIF = 1 / (1 − R²) · 解釋變數間迴歸"):effect?Tr(L"Effect estimates · check model assumptions",L"效果量估計 · 需核對模型假設"):Tr(L"Age intervals · totals, not rates",L"年齡區間 · 總量，非率"));
        auto xx=[&](double v){return w/2+int((w/2-6)*normalize(v,lo,hi));};
        for(size_t j=start;j<std::min(items.size(),start+lines);++j){
            int y=(2+int(j-start))*u;
            auto title=items[j].first+L"   "+number(items[j].second);
            if(dc){
                label({0,y,w/2,y+u},title);
                int a=xx(0),b=xx(items[j].second);
                Rectangle(dc,std::min(a,b),y+u/4,std::max(a,b)+1,y+3*u/4);
            }else if(pt.y>=y&&pt.y<y+u)Say(title);
        }
        return;
    }
    if(mode==P::Quality){
        size_t step=std::max(1,hgt/u-3);
        if(nav(step))return;
        text(u,Tr(L"Valid / total · missing %",L"有效數／總數 · 缺失比例"));
        for(size_t j=focusRow;j<std::min(focusRow+step,nrows);++j){
            auto& f=data.rows[j].cells;
            size_t idx=f.size()-19;
            int y=(2+int(j-focusRow))*u;
            auto total=f[idx].value,valid=f[idx+1].value;
            auto name=TermLabel(f[0].textValue)+(idx==2?L" · "+Wide(FormatDatasetCell(data.columns[1],f[1])):L"");
            auto detail=name+L"   "+number(valid)+L"/"+number(total)+(total>0?L"   "+number(100*f[idx+2].value/total)+L"%":L"   —");
            if(dc){
                label({0,y,2*w/3,y+u},detail);
                line(2*w/3,y+u/2,w-1,y+u/2);
                if(valid>0)Rectangle(dc,2*w/3,y+u/4,2*w/3+int((w/3-1)*valid/total),y+3*u/4);
            }else if(pt.y>=y&&pt.y<y+u)Say(detail);
        }
        return;
    }
    if(mode==P::Elbow||mode==P::Silhouette){
        bool elbow=mode==P::Elbow;
        auto& v=std::get<std::vector<double>>(output.outputs.at(elbow?"elbow.wcss":"silhouette.rows"));
        auto& ids=std::get<Statistics::Matrix>(output.outputs.at("row.hi.lo.cluster"));
        if(v.empty()||w<=2*u||hgt<=4*u)return;
        double peak=elbow?*std::max_element(v.begin(),v.end()):1.;
        int bottom=hgt-2*u,base=elbow?bottom:hgt/2,lastX=0,lastY=0;
        if(dc)line(u,base,w-u,base);
        text(0,elbow?Tr(L"WCSS · independent fits at each k",L"群內平方和 · 各群數獨立擬合"):
            Tr(L"Mean silhouette ",L"平均輪廓係數 ")+number(scalar("silhouette")));
        text(u,elbow?L"0 … "+number(peak):L"−1 … 0 … +1");
        for(size_t i=0;i<v.size();++i){
            int xx=u+int(double(w-2*u)*i/std::max<size_t>(1,v.size()-1));
            int yy=base-int((base-2*u)*normalize(v[i],0.,peak));
            if(dc){
                if(elbow){
                    if(i)line(lastX,lastY,xx,yy);
                    Ellipse(dc,xx-3,yy-3,xx+4,yy+4);
                    label({xx-u/2,bottom,xx+u/2,bottom+u},std::to_wstring(i+1));
                }else line(xx,base,xx,yy);
            }else if(i==size_t(std::round(std::clamp(double(pt.x-u)/(w-2*u),0.,1.)*(v.size()-1)))){
                Say((elbow?L"k = "+std::to_wstring(i+1):L"Row ID "+std::to_wstring((uint64_t(ids.values[3*i])<<32)|uint32_t(ids.values[3*i+1])))+L"   "+number(v[i]));
            }
            lastX=xx;lastY=yy;
        }
        text(hgt-u,elbow?Tr(L"Exploratory only · no automatic k",L"探索用途，不自動決定群數"):Tr(L"Complete rows · singletons set to zero",L"完整列 · 單點群設為零"));
        return;
    }
    if(mode==P::Tree){
        auto& m=std::get<Statistics::Matrix>(output.outputs.at("tree.merges"));
        auto& opt=std::get<Statistics::Descriptive>(output.provenance.parameters);
        auto k=std::get<std::vector<double>>(output.outputs.at("tree.counts")).size();
        size_t n=m.rows+1;
        if(hgt<5*u||w<6*u)return;
        const double peak=m.values[4*(n-2)+2];
        auto level=[&](double v){return hgt-2*u-(peak>0?int((hgt-4*u)*std::clamp(v/peak,0.,1.)):0);};
        text(0,L"n = "+std::to_wstring(n)+L"    k = "+std::to_wstring(k)+
            (opt.cutHeight?L"    h ≤ "+number(*opt.cutHeight):Tr(L" · merge order",L" · 合併順序")));
        text(u,Tr(L"Height ",L"高度 ")+number(peak)+L" → 0");
        std::vector<int> x(2*n-1),y(2*n-1,hgt-2*u);
        std::vector<size_t> stack{2*n-2};
        size_t pos=0;
        int best=INT_MAX;std::wstring hint;
        while(!stack.empty()){
            auto node=stack.back();stack.pop_back();
            if(node>=n){
                stack.push_back(size_t(m.values[4*(node-n)+1]));
                stack.push_back(size_t(m.values[4*(node-n)]));
                continue;
            }
            x[node]=u+int((w-2*u)*pos++/(n-1));
            auto& cells=data.rows[node].cells;
            auto g=unsigned(*cells[1].IntegerValue());
            if(dc){
                SetDCPenColor(dc,RGB(60+g*83%153,80+g*47%137,64+g*101%133));
                line(x[node],hgt-2*u+2,x[node],hgt-u);
                if(n*2*u<=size_t(w))label({x[node]-u,hgt-u,x[node]+u,hgt},Wide(cells[0].textValue));
            }else if(auto dist=std::abs(int(pt.x)-x[node])+std::abs(int(pt.y)-y[node]);dist<best){
                best=dist;hint=L"Row ID "+Wide(cells[0].textValue)+L" · C"+std::to_wstring(g);
            }
        }
        for(size_t i=0;i<n-1;++i){
            size_t a=size_t(m.values[4*i]),b=size_t(m.values[4*i+1]);
            int yy=level(m.values[4*i+2]);
            y[n+i]=yy;x[n+i]=(x[a]+x[b])/2;
            if(dc){
                SetDCPenColor(dc,i<n-k?Current::Accent:Current::Text);
                line(x[a],y[a],x[a],yy);line(x[a],yy,x[b],yy);line(x[b],yy,x[b],y[b]);
            }else if(auto dist=std::abs(int(pt.y)-yy)+std::abs(int(pt.x)-x[n+i]);dist<best){
                best=dist;hint=L"h = "+number(m.values[4*i+2])+L"   n = "+number(m.values[4*i+3]);
            }
        }
        if(!dc)Say(hint);
        return;
    }
    if(mode==P::ResidualEnergy){
        // Tail sum avoids subtracting two nearly equal cumulative fractions.
        double residual=0;
        int bottom=hgt-2*u,lastX=w-u,lastY=bottom;
        auto k=std::get<Statistics::Matrix>(output.outputs.at("scores")).columns;
        for(size_t j=nrows;j>0;--j){
            int xx=u+int((w-2*u)*j/nrows);
            int yy=bottom-int((bottom-2*u)*residual);
            auto info=L"k = "+std::to_wstring(j)+L"    "+number(100*residual)+L"%";
            if(!dc&&pt.x>=xx-(w-2*u)/int(2*nrows)&&pt.x<=xx+(w-2*u)/int(2*nrows)){Say(info);return;}
            if(dc){
                if(j==k){
                    text(u,Tr(L"Retained ",L"保留 ")+info);
                    SetDCPenColor(dc,Current::Text);line(xx,2*u,xx,bottom);SetDCPenColor(dc,Current::Accent);
                }
                line(lastX,lastY,xx,yy);Ellipse(dc,xx-3,yy-3,xx+4,yy+4);
            }
            residual+=data.rows[j-1].cells[3].value;lastX=xx;lastY=yy;
        }
        if(dc){
            line(u,2*u,u,bottom);line(u,bottom,w-u,bottom);
            text(0,Tr(L"Omitted variance · working scale",L"未保留變異比例 · 分析尺度"));
            text(bottom,L"k = 1 … "+std::to_wstring(nrows)+L"    |    n = "+number(scalar("n")));
            text(bottom+u,method=="pca.cor"?Tr(L"Standardized data",L"標準化資料"):Tr(L"Centered data",L"中心化資料"));
        }
        return;
    }
    if(mode==P::LloydHistory){
        const auto& log=std::get<Statistics::Matrix>(output.outputs.at("run.iteration.wcss.repairs"));
        if(!log.rows||log.columns!=4)return;
        auto top=log.values[2],low=top;
        for(size_t j=0;j<log.rows;++j){
            auto v=log.values[4*j+2];top=std::max(top,v);low=std::min(low,v);
        }
        text(0,L"WCSS = "+number(scalar("WCSS"))+L"  ·  TSS = "+number(scalar("TSS"))+L"  ·  BSS = "+number(scalar("BSS")));
        text(u,Tr(L"Each break starts a new initialization",L"每段為一次獨立初始化"));
        int bottom=hgt-2*u,xx=0,yy=0;
        for(size_t j=0;j<log.rows;++j){
            auto v=log.values.data()+4*j;
            int x=u+int((w-2*u)*j/std::max(size_t(1),log.rows-1));
            int y=bottom-int(normalize(v[2],low,top)*(bottom-2*u));
            if(dc){
                if(j&&v[1]!=1)line(xx,yy,x,y);
                if(log.rows<=512||v[1]==1)Ellipse(dc,x-3,y-3,x+4,y+4);
            }else if(std::abs(x-pt.x)<=4&&std::abs(y-pt.y)<=u){
                Say(Tr(L"Run ",L"起點 ")+number(v[0])+L"  i="+number(v[1])+L"  WCSS="+number(v[2])+Tr(L"  Repairs ",L"  空群修復 ")+number(v[3]));return;
            }
            xx=x;yy=y;
        }
        text(bottom,Tr(L"Iteration record ",L"迭代紀錄 ")+std::to_wstring(log.rows)+L"   WCSS "+number(low)+L" … "+number(top));
        text(bottom+u,Tr(L"Compare starts at fixed k only",L"僅比較相同群數的初始化結果"));return;
    }
    if(mode==P::Compare){
        auto page=size_t(std::max(1,hgt/u-3));
        if(nav(page))return;
        text(u,Tr(L"Measure · group     n / missing    |    min — median — max",L"變數 · 組別   有效 / 缺失   |   最小值 — 中位數 — 最大值"));
        std::map<std::string,std::pair<double,double>> bounds;
        for(const auto& rec:data.rows){
            const auto& cells=rec.cells;
            if(cells.size()<20||!cells[cells.size()-12].HasFiniteValue())continue;
            auto lo=cells[cells.size()-12].value,hi=cells[cells.size()-11].value;
            auto [it,added]=bounds.emplace(cells[0].textValue,std::pair{lo,hi});
            if(!added){it->second.first=std::min(lo,it->second.first);it->second.second=std::max(hi,it->second.second);}
        }
        for(size_t idx=focusRow;idx<std::min(nrows,focusRow+page);++idx){
            int y=(2+int(idx-focusRow))*u;
            auto& v=data.rows[idx].cells;
            if(v.size()<20)continue;
            if(!dc){
                if(pt.y>=y&&pt.y<y+u){focusRow=idx;SwitchTo(P::Overview);return;}
                continue;
            }
            size_t off=v.size()-19;
            auto name=TermLabel(v[0].textValue);
            if(off==2)name+=L" · "+Wide(FormatDatasetCell(data.columns[1],v[1]));
            label({0,y,w/3,y+u},name);
            label({w/3,y,w/2,y+u},number(v[off+1].value)+L" / "+number(v[off+2].value));
            if(!v[off+7].HasFiniteValue()){label({w/2,y,w,y+u},L"—");continue;}
            auto [lo,hi]=bounds.at(v[0].textValue);
            auto loc=[&](int j){return w/2+u/2+int((w/2-u)*normalize(v[off+j].value,lo,hi));};
            int mid=y+u/2;
            line(loc(7),mid,loc(8),mid);line(loc(5),y+3,loc(5),y+u-3);
            Ellipse(dc,loc(4)-3,mid-3,loc(4)+4,mid+4);
        }
        text(hgt-u,Tr(L"Scale per variable · dot = mean · click row for details",L"每個變數獨立尺度 · 點為平均值 · 點列查看分布"));return;
    }
    if(mode==P::Frequency){
        const size_t page=std::max(1,hgt/u-3);
        if(nav(page))return;
        double total=0;
        for(const auto& a:data.rows)total+=double(a.cells[1].IntegerValue().value_or(0));
        if(total<=0)return;
        text(u,Tr(L"Valid ",L"有效 ")+number(total)+(output.outputs.contains("frequency.missing")?
            Tr(L" · Missing ",L" · 缺失 ")+number(scalar("frequency.missing")):L""));
        bool ordinal=data.columns[0].valueType==DatasetValueType::Ordinal;
        double cumulative=0;
        if(ordinal)for(size_t i=0;i<focusRow;++i)cumulative+=double(data.rows[i].cells[1].IntegerValue().value_or(0));
        for(size_t i=focusRow;i<std::min(focusRow+page,nrows);++i){
            const auto& a=data.rows[i].cells;
            int y=(2+int(i-focusRow))*u;
            const double f=double(a[1].IntegerValue().value_or(0));
            auto title=Wide(FormatDatasetCell(data.columns[0],a[0]))+L"   "+number(f)+L"   "+number(100*f/total)+L"%";
            if(ordinal){cumulative+=f;title+=Tr(L" · Cum. ",L" · 累積 ")+number(100*cumulative/total)+L"%";}
            if(dc){label({0,y,w/2,y+u},title);Rectangle(dc,w/2,y+u/4,w/2+int((w/2-4)*f/total),y+3*u/4);}
            else if(pt.y>=y&&pt.y<y+u)Say(title);
        }
        return;
    }
    if(mode==P::Tail||mode==P::Reject){
        const auto tail=std::get<Statistics::InferenceParameters>(output.provenance.parameters).tail;
        const double z=scalar("Statistic");
        const bool rejection=mode==P::Reject;
        const double lower=tail==2?-INFINITY:rejection?scalar("Left critical"):tail?z:-std::abs(z);
        const double upper=tail==1?INFINITY:rejection?scalar("Right critical"):tail?z:std::abs(z);
        const int axis=hgt-2*u,amplitude=axis-2*u;
        if(amplitude<=0||w<=2*u)return;
        auto at=[&](int x){return 10.*(x-u)/(w-2*u)-5;};
        auto density=[](double z){return std::exp(-.5*z*z);};
        if(!dc){
            if(pt.x>=u&&pt.x<=w-u)Say(L"z = "+number(at(pt.x))+L"   "+Tr(L"Density ",L"機率密度 ")+number(density(at(pt.x))/std::sqrt(2*std::acos(-1.))));
            return;
        }
        text(0,std::wstring(tail==1?Tr(L"Lower",L"左尾"):tail==2?Tr(L"Upper",L"右尾"):Tr(L"Two tails",L"雙尾"))+
            L"   z = "+number(z)+L"    p = "+number(scalar("p"))+L"    α = "+number(1-scalar("Level")));
        text(u,rejection?Tr(L"Shaded rejection region under H0",L"陰影為虛無假設下的拒絕域"):
            Tr(L"Shaded tails under H0 · p-value",L"陰影為虛無假設下的 p 值區域"));
        int last=axis;
        for(int j=u;j<=w-u;++j){
            const double t=at(j);
            const int yy=axis-int(amplitude*density(t));
            if(t<=lower||t>=upper)line(j,axis,j,std::min(yy,axis-2));
            line(j-1,last,j,yy);last=yy;
        }
        SetDCPenColor(dc,Current::Text);
        if(std::abs(z)<=5){int mark=u+int((z+5)*.1*(w-2*u));line(mark,2*u,mark,axis);}
        line(u,axis,w-u,axis);
        text(axis,L"−5                              0                              +5");
        text(axis+u,std::abs(z)>5?Tr(L"Statistic outside displayed range",L"統計量超出顯示範圍"):
            Tr(L"Standard normal · line = observed z",L"標準常態 · 直線為觀察到的 z 值"));
        return;
    }
    if(mode==P::Interval){
        if(!dc)return;
        auto lo=scalar("CI lower"),hi=scalar("CI upper"),ref=scalar("Null"),est=scalar("Estimate");
        auto px=[&](double x){return u+int((w-2*u)*normalize(x,std::min(lo,ref),std::max(hi,ref)));};
        const auto tail=std::get<Statistics::InferenceParameters>(output.provenance.parameters).tail;
        text(0,Wide(method)+(tail==1?Tr(L" · lower",L" · 左尾"):tail==2?Tr(L" · upper",L" · 右尾"):Tr(L" · two-sided",L" · 雙尾"))+L"   n = "+number(scalar("n"))+L"   p = "+number(scalar("p")));
        text(u,Tr(L"Estimate ",L"估計 ")+number(est)+L"   "+number(100*scalar("Level"))+L"% CI ["+number(lo)+L", "+number(hi)+L"]");
        int y=hgt/2;line(px(ref),y-u,px(ref),y+u);line(px(lo),y,px(hi),y);
        for(int xx:{px(lo),px(hi)})line(xx,y-u/4,xx,y+u/4);
        Ellipse(dc,px(est)-5,y-5,px(est)+5,y+5);
        text(hgt-2*u,Tr(L"Vertical line · null ",L"垂直線 · 虛無值 ")+number(ref)+L"   "+Tr(L"Statistic ",L"統計量 ")+number(scalar("Statistic")));
        text(hgt-u,Tr(L"Failure to reject does not establish equality.",L"未拒絕虛無假設不代表證明相等。"));return;
    }
    if(nav(1))return;
    if(mode==P::Summary){
        text(u,ReadText(W(ResultTitle)));
        const int lines=std::max(1,hgt/u-4);
        for(size_t i=0;i<c.size()&&i<size_t(2*lines);++i){
            int y=u*(2+int(i)%lines),x=i<size_t(lines)?0:w/2;
            auto s=Wide(data.columns[i].displayName)+L"   "+value(i);
            if(dc)label({x,y,x+w/2,y+u},s);
            else if(pt.y>=y&&pt.y<y+u&&pt.x>=x&&pt.x<x+w/2)Say(s);
        }
        std::wstring note=Tr(L"See Method for assumptions and source.",L"適用條件與資料來源請見方法頁。");
        for(size_t i=0;i<c.size();++i){
            auto& id=data.columns[i].id;
            if((id=="p"||id=="pAdjusted"||id=="pApprox"||id=="pTwoSided")&&c[i].HasFiniteValue()){
                note=Wide(id)+L" = "+value(i)+Tr(L" · tail area under H₀, not P(H₀)",L" · 虛無假設下的尾端機率，不是虛無假設成立的機率");break;
            }
        }
        text(hgt-2*u,output.warnings.empty()?note:Wide(output.warnings.front()));
        text(hgt-u,method=="describe"&&output.provenance.algorithmVersion==3?Tr(L"Repeated keys need review. Values are masked.",L"請確認重複識別碼。此處不列出原值。"):
            method=="life"?Tr(L"e(x) = T(x) / l(x) · closed intervals",L"平均餘命 = T(x) / l(x) · 封閉區間"):
            method=="model.cox"?Tr(L"HR = exp(coefficient) · inspect PH diagnostics",L"風險比為係數取指數 · 檢查比例風險假設"):
            method=="survival.km"?Tr(L"Risk set before events · censoring is not death",L"風險集取事件前人數 · 設限不計為死亡"):
            method=="model.logit"?Tr(L"OR compares odds, not probabilities",L"勝算比比較勝算，不能當作風險比"):
            method=="model.poisson"?Tr(L"Interpret IRR relative to exposure and reference",L"發生率比需對照暴露量和參考組"):
            method.starts_with("model.")?Tr(L"Conditional change · coefficient CI is not a prediction interval",L"其他變數固定時的改變 · 係數區間不可當成預測區間"):
            method=="epi.casecontrol"||method=="epi.mhcc"?Tr(L"Case-control sampling · interpret odds only",L"病例對照設計 · 僅解讀勝算"):
            method.starts_with("epi.")?Tr(L"Check denominator and reference group",L"請核對研究設計、分母及參考組"):
            method.starts_with("rank.")?Tr(L"Rank test · check ties and pairing assumptions",L"秩檢定 · 檢查同秩與配對假設"):
            method.starts_with("partial.")?Tr(L"Residual association after adjustment is not causal",L"調整後的殘差關聯無法證明因果"):
            method.starts_with("anova.")?Tr(L"Check group assumptions and the comparison family",L"請檢查組別假設及多重比較範圍"):
            method=="describe"?Tr(L"Sample SD uses n−1 · excess kurtosis = m4/m2²−3",L"樣本標準差分母 n−1 · 超額峰度 m4/m2²−3"):
            method.starts_with("pca.")?Tr(L"Component signs may reverse.",L"主成分方向可整體反號。"):
            method=="cluster.lloyd"?Tr(L"Labels have no ordering. Check multiple starts.",L"群號沒有順序意義，請比較不同起點。"):
            Tr(L"Check assumptions before interpreting differences.",L"解讀差異前請核對模型假設。"));return;
    }
    if(c.size()!=20&&c.size()!=21)return;
    size_t off=c.size()-19;
    auto metric=[&](size_t i)->std::wstring{return c[off+i].status==DatasetCellStatus::Finite?number(c[off+i].value):L"—";};
    auto title=TermLabel(c[0].textValue);
    if(off==2)title+=L" · "+value(1);
    if(auto it=output.outputs.find("unit."+key);it!=output.outputs.end()){
        std::string unit;
        if(auto v=std::get_if<std::vector<double>>(&it->second))for(double b:*v)
            if(b>=-128&&b<=255)unit.push_back(char(int(b)));
        title+=L" ("+Wide(unit)+L")";
    }
    text(u,title+L"    n = "+metric(1)+Tr(L"   Missing ",L"   缺失 ")+metric(2)+L" ("+
        number(100*c[off+2].value/std::max(1.,c[off].value))+L"%)");
    text(2*u,Tr(L"Mean ",L"平均 ")+metric(4)+Tr(L"   Median ",L"   中位數 ")+metric(5)+L"   SD (n−1) "+metric(12));
    const auto it=output.outputs.find("ordered."+key);
    if(it==output.outputs.end()){
        text(3*u,c[off+1].value?Tr(L"No snapshot · rerun analysis",L"缺少快照，請重新分析"):Tr(L"No valid observations",L"無有效觀測值"));return;
    }
    const auto& a=std::get<Statistics::Matrix>(it->second);
    auto x=[&](size_t i){return a.values[i*3];};
    const auto n=a.rows;
    auto count=[&](double v,bool equal){
        size_t i=0,j=n;
        while(i<j){auto m=(i+j)/2;if(x(m)<v||(equal&&x(m)==v))i=m+1;else j=m;}
        return i;
    };
    auto q=[&](double p){double pos=(n-1)*p;return std::lerp(x(size_t(pos)),x(size_t(std::ceil(pos))),pos-std::floor(pos));};
    const double q1=q(.25),q3=q(.75),med=q(.5),iqr=q3-q1;
    const size_t li=count(q1-1.5*iqr,false),ri=count(q3+1.5*iqr,true);
    const double lo=x(0),hi=x(n-1);
    text(hgt-u,L"Q1 "+number(q1)+L"   Q3 "+number(q3)+L"   IQR "+number(iqr)+L" · Type 7 · 1.5×IQR · "+Tr(L"flagged ",L"候選 ")+std::to_wstring(li+n-ri));
    const int top=3*u,space=hgt-top-u;
    if(space<3*u||((w<12*u||space<5*u)&&mode==P::Overview)){
        text(3*u,Tr(L"Choose a single chart above",L"請於上方選單選擇單圖"));return;
    }
    const bool all=mode==P::Overview,wide=w>=12*u&&space>=5*u;
    for(int panel=0;panel<4;++panel){
        if(!all&&panel!=int(mode)-int(P::Histogram))continue;
        const int cols=all&&wide?2:1,rows=all?(wide?2:4):1;
        int l=u/2+(all?panel/2:0)*(cols==2?w/2:0),b=l+w/cols-u;
        int y=top+(all?(wide?panel%2:panel):0)*space/rows;
        bool axes=!all||space/rows>=4*u;
        int bot=y+space/rows-(axes?u:3);
        auto name=panel==0?Tr(L"Histogram",L"直方圖"):panel==1?Tr(L"Box plot",L"盒鬚圖"):panel==2?L"Normal Q-Q":L"ECDF";
        if(!dc&&(pt.x<l||pt.x>b||pt.y<y||pt.y>=bot+(axes?u:3)))continue;
        if(!dc&&all){SwitchTo(P(int(P::Histogram)+panel));return;}
        if(dc)label({l,y,b,y+u},std::wstring(name)+(panel==2&&n>256?L" · 256/"+std::to_wstring(n):L""));
        y+=u;
        if(bot<=y||b<=l)continue;
        auto px=[&](double v){return l+int((b-l)*normalize(v,lo,hi));};
        auto inv=[&](int pixel){return std::lerp(lo,hi,std::clamp(double(pixel-l)/(b-l),0.,1.));};
        if(dc){
            line(l,bot,b,bot);
            if(panel!=2&&axes){label({l,bot,(l+b)/2,bot+u},number(lo));label({(l+b)/2,bot,b,bot+u},number(hi));}
        }
        if(panel==0){
            int bins=lo==hi?1:std::clamp(int(std::sqrt(double(n))),2,40);
            auto edge=[&](int j){return std::lerp(lo,hi,double(j)/bins);};
            auto start=[&](int j){return j==bins?n:count(edge(j),false);};
            size_t peak=1;
            for(int j=0;j<bins;++j)peak=std::max(peak,start(j+1)-start(j));
            for(int j=0;j<bins;++j){
                int aa=l+(b-l)*j/bins,bb=l+(b-l)*(j+1)/bins;
                auto f=start(j+1)-start(j);
                if(dc&&f)Rectangle(dc,aa,bot-int((bot-y)*f/peak),bb,bot);
                if(!dc&&pt.x>=aa&&(pt.x<bb||j+1==bins))Say(L"["+number(edge(j))+L", "+number(edge(j+1))+(j+1==bins?L"]":L")")+L"  n = "+std::to_wstring(f));
            }
            if(dc){SetDCPenColor(dc,Current::Text);line(px(med),y,px(med),bot);auto m=px(c[off+4].value);for(int k=y;k<bot;k+=6)line(m,k,m,k+3);SetDCPenColor(dc,Current::Accent);}
        }else if(panel==2){
            if(n<2||hi==lo){if(dc)label({l,y,b,bot},Tr(L"No variation",L"無變異或樣本不足"));continue;}
            const auto& z=std::get<Statistics::Matrix>(output.outputs.at("normal."+key));
            for(size_t i=0;i<z.rows;++i){
                int xx=l+int((b-l)*normalize(z.values[i*2],z.values.front(),z.values[z.values.size()-2]));
                int yy=bot-int((bot-y)*normalize(z.values[i*2+1],lo,hi));
                if(dc)Ellipse(dc,xx-2,yy-2,xx+2,yy+2);
                else if(std::abs(pt.x-xx)<=3)Say(L"z = "+number(z.values[2*i])+L"   x = "+number(z.values[2*i+1]));
            }
            if(dc&&axes)label({l,bot,b,bot+u},Tr(L"Normal quantile",L"常態分位數"));
        }else{
            if(!dc){
                auto v=inv(pt.x);auto i=std::min(count(v,false),n-1);
                if(i&&v-x(i-1)<x(i)-v)--i;
                auto id=(uint64_t(a.values[3*i+1])<<32)|uint32_t(a.values[3*i+2]);
                Say(L"x = "+number(x(i))+L"  F(x) = "+number(double(count(x(i),true))/n)+L"  Row ID "+std::to_wstring(id));return;
            }
            if(panel==1){
                int mid=(y+bot)/2,dy=std::max(2,(bot-y)/4);
                line(px(x(li)),mid,px(x(ri-1)),mid);
                Rectangle(dc,px(q1),mid-dy,px(q3)+1,mid+dy);
                SetDCPenColor(dc,Current::Text);line(px(med),mid-dy,px(med),mid+dy);SetDCPenColor(dc,Current::Accent);
                for(int j=l;j<=b;++j){
                    auto i=count(inv(j),false);
                    if(i<n&&(i<li||i>=ri)&&px(x(i))==j)Ellipse(dc,j-2,mid-2,j+2,mid+2);
                }
            }else{
                int last=bot;
                for(int j=l;j<=b;++j){
                    int yy=bot-int((bot-y)*count(inv(j),true)/n);
                    line(j,last,j,yy);line(j,yy,j+1,yy);last=yy;
                }
            }
        }
    }
    return;
}
