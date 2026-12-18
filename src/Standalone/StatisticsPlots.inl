// Included in Study::Pane. Paint consumes bounded result summaries only.
void ResultPlot(HDC dc,POINT pt){
    if(!output.Ok())return;
    const auto& data=output.table;
    const auto& method=output.provenance.method;
    const bool post=method=="anova.games"||method=="anova.tukey";
    const bool box=Sel(Views)==2;
    RECT r{};GetClientRect(W(Plot),&r);
    int u=MulDiv(25,GetDpiForWindow(h),96);
    if(exportWidth){r.right=exportWidth;r.bottom=exportHeight;}
    int left=std::min(5*u,int(r.right)/3),right=int(r.right)-u;
    int height=int(r.bottom)-3*u;
    if(right<=left||height<u)return;
    auto label=[&](RECT rect,const std::wstring& s){
        DrawTextW(dc,s.c_str(),-1,&rect,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
    };
    auto number=[](double v){wchar_t b[40];swprintf_s(b,L"%.5g",v);return std::wstring(b);};
    auto line=[&](int x,int y,int a,int b){MoveToEx(dc,x,y,nullptr);LineTo(dc,a,b);};
    auto begin=[&]{
        auto save=SaveDC(dc);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,Current::Text);
        SelectObject(dc,GetStockObject(DC_PEN));SelectObject(dc,GetStockObject(DC_BRUSH));
        SetDCPenColor(dc,Current::Accent);SetDCBrushColor(dc,Current::Accent);return save;
    };
    auto normalize=[](double v,double low,double high){
        if(high==low)return .5;
        return std::isfinite(high-low)?(v-low)/(high-low):(v*.5-low*.5)/(high*.5-low*.5);
    };
    #include "StatisticsReadout.inl"
    if(method.starts_with("cluster.")){
        const auto& m=std::get<Statistics::Matrix>(output.outputs.at(Mode()==Presentation::ClusterPC?"cluster.pc":"cluster.marks"));
        const auto& ids=std::get<Statistics::Matrix>(output.outputs.at("row.hi.lo.cluster"));
        auto loX=m.values[0],hiX=loX,loY=m.values[1],hiY=loY;
        for(size_t i=0;i<m.rows;++i){
            double x=m.values[i*3],y=m.values[i*3+1];
            loX=std::min(loX,x);hiX=std::max(hiX,x);loY=std::min(loY,y);hiY=std::max(hiY,y);
        }
        const auto saved=dc?begin():0;
        if(dc){
            label({0,0,r.right,u},(Mode()==Presentation::ClusterPC?std::wstring(L"PC1 →   PC2 ↑   "):Wide(data.columns[2].displayName)+L" →   "+Wide(data.columns[3].displayName)+L" ↑   ")+
                Tr(L"Displayed ",L"顯示 ")+std::to_wstring(m.rows)+L" / "+std::to_wstring(ids.rows));
            line(left,u,left,height);line(left,height,right,height);
            label({0,0,left,2*u},number(hiY));label({0,height-u,left,height+u},number(loY));
            label({left-u,height,left+u,height+u},number(loX));label({right-2*u,height,r.right,height+u},number(hiX));
        }
        int distance=u;std::wstring hint;
        auto color=[&](int g){return g==1?Current::Accent:RGB(60+g*83%153,80+g*47%137,64+g*101%133);};
        for(size_t i=0;i<m.rows;++i){
            auto j=size_t(m.values[3*i+2])*3;
            int group=int(ids.values[j+2]);
            auto a=m.values[3*i],b=m.values[3*i+1];
            int x=left+int((right-left)*normalize(a,loX,hiX)),y=height-int((height-u)*normalize(b,loY,hiY));
            if(dc){
                SetDCPenColor(dc,color(group));SetDCBrushColor(dc,color(group));Ellipse(dc,x-2,y-2,x+3,y+3);
            }else if(int delta=std::abs(x-pt.x)+std::abs(y-pt.y);delta<distance){
                distance=delta;
                hint=L"ID "+std::to_wstring((uint64_t(ids.values[j])<<32)|uint64_t(ids.values[j+1]))+
                    L" · C"+std::to_wstring(group)+L" · "+number(a)+L", "+number(b);
            }
        }
        if(dc){
            int capacity=std::max(1,int(r.right)/(2*u));
            for(int i=1;i<=std::min(capacity,int(method=="cluster.tree"?std::get<std::vector<double>>(output.outputs.at("tree.counts")).size():data.rows.size()));++i){
                SetTextColor(dc,color(i));
                label({(i-1)*2*u,height+u,i*2*u,height+2*u},i==capacity&&int(data.rows.size())>i?
                      L"+"+std::to_wstring(data.rows.size()-i+1):L"C"+std::to_wstring(i));
            }
            RestoreDC(dc,saved);
        }else Say(hint);
        return;
    }
    if(method.starts_with("pca.")){
        const int view=Sel(Views);
        const int save=dc?begin():0;
        std::wstring hint;
        int closest=2*u;
        auto hit=[&](int x,int y,const std::wstring& text){
            int distance=int(std::abs(x-pt.x)+std::abs(y-pt.y));
            if(distance<closest){closest=distance;hint=text;}
        };
        if(view<=3){
            const int count=int(data.rows.size());
            const int col=view==2?1:4;
            const double high=view==2?data.rows[0].cells[1].value:1.;
            if(dc){
                label({0,0,r.right,u},view==2?Tr(L"Eigenvalue",L"特徵值"):Tr(L"Cumulative fraction",L"累積解釋比例"));
                line(left,u,left,height);line(left,height,right,height);
                label({0,0,left,2*u},number(high));label({0,height-u,left,height+u},L"0");
            }
            int lastX=0,lastY=0;
            for(int i=0;i<count;++i){
                auto v=data.rows[i].cells[col].value;
                int x=left+(right-left)*i/(count-1),y=height-int((height-u)*std::clamp(v/high,0.,1.));
                auto name=L"PC"+std::to_wstring(i+1);
                if(dc){
                    if(i)line(lastX,lastY,x,y);
                    Ellipse(dc,x-3,y-3,x+4,y+4);
                    if(i%std::max(1,(count*2*u+right-left-1)/(right-left))==0)
                        label({x-u,height,x+u,height+u},name);
                }else hit(x,y,name+L" = "+number(v));
                lastX=x;lastY=y;
            }
        }else{
            const auto& x=std::get<Statistics::Matrix>(output.outputs.at("scores"));
            const auto& v=std::get<Statistics::Matrix>(output.outputs.at("loadings"));
            const auto& ids=std::get<Statistics::Matrix>(output.outputs.at("row.hi.lo"));
            const auto& fields=std::get<Statistics::Descriptive>(output.provenance.parameters).measures;
            const double maxScore=std::get<double>(output.outputs.at("score.extent"));
            const int cx=r.right/2,cy=(height+u)/2,radius=std::max(1,std::min(cx-(view==4?u:4*u),cy-u));
            const size_t stride=(x.rows+1999)/2000;
            if(dc){
                auto pc=[&](int i){return L"PC"+std::to_wstring(i+1)+L" ("+number(100*data.rows[i].cells[3].value)+L"%)";};
                label({0,0,r.right,u},x.columns==1?pc(0)+L" →":pc(0)+L" →   "+pc(1)+L" ↑");
                SetDCPenColor(dc,Current::Text);line(cx-radius,cy,cx+radius,cy);
                if(x.columns>1)line(cx,cy-radius,cx,cy+radius);
                else{
                    const double limit=view==4?maxScore:1.;
                    for(int step=-1;step<=1;++step){
                        int tick=cx+step*radius;
                        line(tick,cy-u/4,tick,cy+u/4);
                        label({tick-u,cy+u/3,tick+u,cy+u+u/3},number(step*limit));
                    }
                }
                SetDCPenColor(dc,Current::Accent);
                std::wstring text;
                if(view!=5)text=Tr(L"Scores ±",L"得分 ±")+number(maxScore)+L" · n="+std::to_wstring(x.rows)+
                    (stride>1?Tr(L" · display stride ",L" · 顯示間隔 ")+std::to_wstring(stride):L"");
                if(view!=4)text+=Tr(L"   Loadings ±1",L"   載荷 ±1");
                label({0,height,r.right,r.bottom},text);
            }
            if(view!=5)for(size_t i=0;i<x.rows;i+=stride){
                double a=x.values[i*x.columns],b=x.columns==1?0:x.values[i*x.columns+1];
                int px=cx+int(radius*std::clamp(a/maxScore,-1.,1.)),py=cy-int(radius*std::clamp(b/maxScore,-1.,1.));
                if(dc){
                    const int rad=x.columns==1?std::max(4,u/5):x.rows<100?std::max(3,u/7):1;
                    Ellipse(dc,px-rad,py-rad,px+rad+1,py+rad+1);
                }
                else hit(px,py,L"ID "+std::to_wstring((uint64_t(ids.values[2*i])<<32)|uint64_t(ids.values[2*i+1]))+
                    L"   "+number(a)+(x.columns==1?L"":L", "+number(b)));
            }
            if(view!=4){
                const auto* source=registry.Resolve(output.provenance.source);
                struct Tag { int x,y;std::wstring name; };
                std::vector<Tag> sides[2];
                if(dc){SetDCPenColor(dc,Current::Text);SetDCBrushColor(dc,Current::Text);}
                for(size_t i=0;i<v.rows;++i){
                    double a=v.values[i*v.columns],b=v.columns==1?0:v.values[i*v.columns+1];
                    int px=cx+int(radius*std::clamp(a,-1.,1.)),py=cy-int(radius*std::clamp(b,-1.,1.));
                    auto name=Wide(fields[i]);
                    if(source&&source->revision==output.provenance.revision){
                        for(auto& col:source->dataset.columns)if(col.id==fields[i]&&!col.displayName.empty()){
                            name=Wide(col.displayName);break;
                        }
                    }
                    if(dc){
                        line(cx,cy,px,py);Ellipse(dc,px-3,py-3,px+4,py+4);
                        sides[a>=0].push_back({px,py,name});
                    }else hit(px,py,name+L"   "+number(a)+(v.columns==1?L"":L", "+number(b)));
                }
                if(dc)for(int side=0;side<2;++side){
                    auto& tags=sides[side];
                    std::stable_sort(tags.begin(),tags.end(),[](auto& a,auto& b){return a.y<b.y;});
                    const int limit=std::max(1,(height-u)/u),count=std::min(limit,int(tags.size()));
                    int edge=side?cx+radius:cx-radius;
                    for(int i=0;i<count;++i){
                        int y=u+(height-u)*(2*i+1)/(2*count);
                        auto& tag=tags[i];
                        if(i+1==limit&&int(tags.size())>limit){
                            label({side?edge:0,y-u/2,side?int(r.right):edge,y+u/2},L"+"+std::to_wstring(tags.size()-i));
                            break;
                        }
                        SetDCPenColor(dc,Current::Accent);
                        line(tag.x,tag.y,edge,y);
                        label({side?edge:0,y-u/2,side?int(r.right):edge,y+u/2},tag.name);
                    }
                }
            }
        }
        if(dc)RestoreDC(dc,save);else Say(hint);
        return;
    }
    double sensitivity=0,specificity=1;
    std::wstring thresholdLabel;
    if(method.starts_with("epi.")){
        if(output.outputs.contains("thresholds")){
            const auto& cuts=std::get<Statistics::Matrix>(output.outputs.at("thresholds"));
            const bool low=method=="epi.low";
            double t=threshold.value_or(std::get<Statistics::Descriptive>(output.provenance.parameters).probability);
            size_t i=0,j=cuts.rows;
            while(i<j){
                size_t k=(i+j)/2;
                if(low?cuts.values[4*k]<=t:cuts.values[4*k]>=t)i=k+1;else j=k;
            }
            if(i){sensitivity=cuts.values[4*i-3];specificity=cuts.values[4*i-2];}
            thresholdLabel=std::wstring(threshold?Tr(L"Preview ",L"預覽 "):L"")+(low?L"≤ ":L"≥ ")+number(t)+
                L"   Se "+number(sensitivity)+L"   Sp "+number(specificity)+L"   J "+number(sensitivity+specificity-1);
        }
        if(!dc){if(!thresholdLabel.empty())Say(thresholdLabel);return;}
        bool diagnostic=output.outputs.contains("roc");
        const int view=Sel(Views);
        auto findMatrix=[&](const char* id,size_t cols)->const Statistics::Matrix*{
            auto it=output.outputs.find(id);if(it==output.outputs.end())return nullptr;
            auto m=std::get_if<Statistics::Matrix>(&it->second);
            return m&&m->columns==cols&&m->rows?m:nullptr;
        };
        auto counts=findMatrix("2x2",2);
        if(counts&&counts->rows==2&&view==(diagnostic?(output.outputs.contains("thresholds")?4:3):2)){
            int saved=begin(),w=r.right/3,hgt=height/3;
            auto preview=counts->values;
            if(!thresholdLabel.empty()){
                double pos=preview[0]+preview[2],neg=preview[1]+preview[3];
                double tp=std::round(pos*sensitivity),tn=std::round(neg*specificity);
                preview={tp,neg-tn,pos-tp,tn};
                label({0,0,r.right,u},thresholdLabel);
            }
            for(int i=0;i<3;++i)for(int j=0;j<3;++j){
                RECT cell{w*j,u+i*hgt,w*(j+1),u+(i+1)*hgt};
                std::wstring name;
                if(i&&j){
                    int index=2*(i-1)+j-1;
                    name=std::to_wstring(static_cast<uint64_t>(preview[index]));
                    if(auto e=findMatrix("expected",2);!threshold&&e&&e->rows==2)name+=L"  (E "+number(e->values[index])+L")";
                }else if(i)name=diagnostic?(i==1?L"Test +":L"Test -"):(i==1?L"Exposure 1":L"Exposure 0");
                else if(j)name=diagnostic?(j==1?L"Reference +":L"Reference -"):(j==1?L"Outcome 1":L"Outcome 0");
                label(cell,name);line(cell.left,cell.bottom,cell.right,cell.bottom);
            }
            RestoreDC(dc,saved);return;
        }
        if(diagnostic&&view==3&&output.outputs.contains("thresholds")){
            auto m=findMatrix("thresholds",4);if(!m)return;
            int saved=begin();
            double lo=m->values[0],hi=m->values[4*(m->rows-1)];
            if(lo>hi)std::swap(lo,hi);
            label({0,0,r.right,u},Tr(L"Sensitivity / specificity",L"靈敏度 / 特異度"));
            label({0,u+height,r.right,r.bottom},thresholdLabel);
            line(left,u,left,u+height);line(left,u+height,right,u+height);
            for(int series=1;series<=2;++series){
                if(series==2)SetDCPenColor(dc,Current::Text);
                int x=0,y=0;
                for(size_t i=0;i<m->rows;++i){
                    int a=left+int(normalize(m->values[i*4],lo,hi)*(right-left));
                    int b=u+int((1-m->values[i*4+series])*height);
                    if(!i||x!=a||y!=b){if(i)line(x,y,a,b);else Ellipse(dc,a-2,b-2,a+2,b+2);x=a;y=b;}
                }
            }
            RestoreDC(dc,saved);return;
        }
        if(!diagnostic||view!=2){
            auto saved=begin();
            std::vector<const DatasetRow*> rows;
            bool ratio=output.outputs.contains("MH.OR");
            double lo=0,hi=0;
            for(auto& row:data.rows){
                auto& c=row.cells;
                if(c.size()!=4||!c[2].HasFiniteValue()||!c[3].HasFiniteValue())continue;
                if(ratio&&!c[0].textValue.ends_with("OR"))continue;
                if(method=="epi.rates"&&c[0].textValue=="IRR")continue;
                if((method=="epi.smr"||method=="epi.sir")&&c[0].textValue=="crude.rate")continue;
                if((output.outputs.contains("risk.exposed")||output.outputs.contains("prevalence.exposed"))&&
                    (c[0].textValue=="OR"||c[0].textValue=="RR"||c[0].textValue=="prevalence.ratio"||c[0].textValue=="NNH"||c[0].textValue=="NNT"))continue;
                if(diagnostic&&c[0].textValue.starts_with("LR"))continue;
                rows.push_back(&row);
                lo=std::min(lo,c[2].value);hi=std::max(hi,c[3].value);
            }
            if(rows.empty()||int(rows.size())>height/u){
                label(r,Tr(L"See results table for estimates and limits",L"請查看結果表的估計與區間"));
                RestoreDC(dc,saved);return;
            }
            left=r.right*2/5;
            auto at=[&](double v){return left+int((right-left)*normalize(v,lo,hi));};
            if(ratio){hi=std::max(hi,1.);line(at(1),u,at(1),height+u);}
            label({left,0,right,u},number(lo)+L" ... "+number(hi)+(ratio?L"  | OR = 1":L""));
            for(size_t i=0;i<rows.size();++i){
                auto& c=rows[i]->cells;
                int y=u+int((i+.5)*height/rows.size()),x=at(c[1].value);
                label({0,y-u/2,left,y+u/2},TermLabel(c[0].textValue));
                line(at(c[2].value),y,at(c[3].value),y);Ellipse(dc,x-3,y-3,x+3,y+3);
            }
            RestoreDC(dc,saved);return;
        }
    }
    if(method=="epi.diagnostic"||method=="epi.low"){
        const auto& roc=std::get<Statistics::Matrix>(output.outputs.at("roc"));
        int saved=begin(),bottom=u+height;
        line(left,u,left,bottom);line(left,bottom,right,bottom);
        label({0,0,r.right,u},L"ROC    AUC = "+number(std::get<double>(output.outputs.at("AUC"))));
        label({0,bottom,r.right,r.bottom},thresholdLabel.empty()?L"1 - Specificity   (0 ... 1)":thresholdLabel);
        if(!thresholdLabel.empty()){
            int px=left+int((right-left)*(1-specificity)),py=bottom-int(height*sensitivity);
            SetDCBrushColor(dc,Current::Text);Ellipse(dc,px-5,py-5,px+5,py+5);
        }
        label({0,u,left,bottom},Tr(L"Sensitivity",L"靈敏度"));
        int x=left,y=bottom;
        for(size_t i=1;i<roc.rows;++i){
            int a=left+int(std::lround((right-left)*roc.values[i*2]));
            int b=bottom-int(std::lround(height*roc.values[i*2+1]));
            if(a!=x||b!=y){line(x,y,a,b);x=a;y=b;}
        }
        RestoreDC(dc,saved);return;
    }
    if(method=="survival.km"){
        if(data.columns.size()!=9||data.rows.empty())return;
        const auto& first=data.rows.front().cells[0].textValue;
        const double last=data.rows.back().cells[1].value;
        int px[]{left,left},py[]{u,u};
        int save=dc?begin():0;
        int best=INT_MAX;
        std::wstring hit;
        if(dc){
            SetDCPenColor(dc,Current::Text);
            line(left,u,left,u+height);line(left,u+height,right,u+height);
            label({0,u/2,left,2*u},L"1");label({0,height,left,height+2*u},L"0");
            label({left-u,height+u,left+u,height+2*u},L"0");
            label({right-3*u,height+u,right,height+2*u},number(last));
        }
        bool drawn[2]{};
        int bands[2][2]{{-1,-1},{-1,-1}};
        for(const auto& row:data.rows){
            const auto& c=row.cells;
            int g=c[0].textValue==first?0:1;
            int x=left+int((last>0?c[1].value/last:0)*(right-left));
            int y=u+int((1-c[5].value)*height);
            if(dc){
                auto color=g?RGB(202,121,58):Current::Accent;
                SetDCPenColor(dc,color);
                if(!drawn[g]){
                    int mid=(left+right)/2;
                    SetTextColor(dc,color);
                    label({g?mid:left,0,g?right:mid,u},Wide(c[0].textValue));
                    drawn[g]=true;
                }
                auto fade=[](BYTE a,BYTE b){return (int(a)+2*int(b))/3;};
                auto bg=Current::Panel;
                SetDCPenColor(dc,RGB(fade(GetRValue(color),GetRValue(bg)),fade(GetGValue(color),GetGValue(bg)),fade(GetBValue(color),GetBValue(bg))));
                for(int j=0;j<2;++j){
                    auto& prev=bands[g][j];
                    int bound=c[7+j].HasFiniteValue()?u+int((1-c[7+j].value)*height):-1;
                    if(prev>=0){
                        if(px[g]!=x)line(px[g],prev,x,prev);
                        if(bound>=0&&bound!=prev)line(x,prev,x,bound);
                    }
                    prev=bound;
                }
                SetDCPenColor(dc,color);
                if(x!=px[g])line(px[g],py[g],x,py[g]);
                if(y!=py[g])line(x,py[g],x,y);
                if(c[4].value>0)line(x,y-u/6,x,y+u/6);
            }else{
                int dist=std::abs(int(pt.x)-x)+std::abs(int(pt.y)-y);
                if(dist<best){
                    best=dist;
                    hit=Wide(c[0].textValue)+L"  t="+number(c[1].value)+L"  S="+number(c[5].value)+
                        Tr(L"  at risk ",L"  風險集 ")+std::to_wstring(size_t(c[2].value));
                }
            }
            px[g]=x;py[g]=y;
        }
        if(dc){
            SetTextColor(dc,Current::Text);
            label({0,r.bottom-u,r.right,r.bottom},Tr(L"KM · 95% pointwise CI · | censored",L"KM · 95% 逐點信賴區間 · | 設限"));
            RestoreDC(dc,save);
        }else Say(hit);
        return;
    }
    const bool model=method.starts_with("model.");
    if(method=="model.cox"&&Sel(Views)>=3&&output.outputs.contains("baseline")){
        const int view=Sel(Views);
        const bool scatter=view>=5;
        const auto& m=std::get<Statistics::Matrix>(output.outputs.at(scatter?"schoenfeld":"baseline"));
        const double end=std::get<double>(output.outputs.at("followup.max"));
        const size_t col=scatter?3+data.rows.size()+size_t(view-5):1;
        if(col>=m.columns||!m.rows)return;
        left=std::min(3*u,int(r.right)/4);
        double low=0,high=view==4?1:scatter?0:m.values[(m.rows-1)*m.columns+1];
        size_t count=scatter?std::min(m.rows,size_t(4096)):m.rows;
        auto rowAt=[&](size_t k){return count==1?size_t(0):k*(m.rows-1)/(count-1);};
        if(scatter)for(size_t k=0;k<count;++k){
            auto v=m.values[rowAt(k)*m.columns+col];
            low=std::min(low,v);high=std::max(high,v);
        }
        auto yAt=[&](double v){return u+int(height*(1-normalize(v,low,high)));};
        auto xAt=[&](double t){return left+int((right-left)*(end?t/end:0));};
        int save=dc?begin():0;
        if(dc){
            SetDCPenColor(dc,Current::Text);line(left,u,left,u+height);line(left,yAt(0),right,yAt(0));
            label({0,0,left,2*u},number(high));label({0,height,left,height+2*u},number(low));
            label({right-3*u,height+u,right,height+2*u},number(end));
            SetDCPenColor(dc,Current::Accent);
        }
        int lastX=left,lastY=yAt(view==4?1.:0.),best=INT_MAX;
        std::wstring hit;
        double multiplier=1.;
        if(view==4){
            const auto& center=std::get<std::vector<double>>(output.outputs.at("baseline.center"));
            double eta=0;
            for(size_t i=0;i<profile.size();++i)eta=std::fma(profile[i]-center[i],data.rows[i].cells[1].value,eta);
            multiplier=std::exp(eta);
        }
        for(size_t k=0;k<count;++k){
            auto pos=rowAt(k)*m.columns;
            double time=m.values[pos],v=m.values[pos+col];
            if(view==4)v=std::exp(-multiplier*v);
            int x=xAt(time),y=yAt(v);
            if(!dc){
                int dist=std::abs(int(pt.x)-x)+std::abs(int(pt.y)-y);
                if(dist<best){best=dist;hit=L"t="+number(time)+L"   "+number(v);}
            }else if(scatter)Ellipse(dc,x-2,y-2,x+2,y+2);
            else{
                if(lastX!=x)line(lastX,lastY,x,lastY);
                if(lastY!=y)line(x,lastY,x,y);
            }
            lastX=x;lastY=y;
        }
        if(dc){
            if(!scatter&&lastX<right)line(lastX,lastY,right,lastY);
            std::wstring title=scatter?L"Scaled Schoenfeld · "+TermLabel(data.rows[view-5].cells[0].textValue):
                view==3?Tr(L"Cumulative hazard · centered",L"累積風險 · 中心化"):L"S(t)";
            if(view==4)for(double v:profile)title+=L"  "+number(v);
            if(scatter&&count<m.rows)title+=L" (4096)";
            label({left,0,right,u},title);
            label({left,r.bottom-u,right,r.bottom},Tr(L"Follow-up time",L"追蹤時間"));
            RestoreDC(dc,save);
        }else Say(hit);
        return;
    }
    if(model&&Sel(Views)>=3){
        auto get=[&](std::string key)->const Statistics::Matrix*{
            auto it=output.outputs.find(key);return it==output.outputs.end()?nullptr:std::get_if<Statistics::Matrix>(&it->second);
        };
        auto fit=get("row.hi.lo.fit.residual"),diag=get("influence"),qq=get("qq");
        if(!fit||fit->columns!=4||!fit->rows)return;
        int view=Sel(Views);
        if(view==5&&(!qq||qq->columns!=2||!qq->rows))return;
        if(view==6&&(!diag||diag->columns!=6||diag->rows!=fit->rows))return;
        size_t n=view==5?qq->rows:fit->rows,count=std::min(n,size_t(2048));
        std::vector<std::pair<double,double>> points;
        for(size_t i=0;i<count;++i){
            size_t j=count==1?0:i*(n-1)/(count-1);
            if(view==5){points.push_back({qq->values[2*j],qq->values[2*j+1]});continue;}
            double x=fit->values[j*4+2],v=fit->values[j*4+3];
            if(view==3)v+=x;
            if(view==6){
                if(!diag->values[6*j+4])continue;
                v=std::sqrt(std::abs(diag->values[6*j+1]));
            }
            if(std::isfinite(v))points.push_back({x,v});
        }
        if(points.empty())return;
        auto low=points.front(),high=low;
        for(auto [x,v]:points){
            low.first=std::min(low.first,x);low.second=std::min(low.second,v);
            high.first=std::max(high.first,x);high.second=std::max(high.second,v);
        }
        if(view==4){low.second=std::min(low.second,0.);high.second=std::max(high.second,0.);}
        int saved=dc?begin():0;
        if(dc&&view==4){
            int y=u+int(height*(1-normalize(0,low.second,high.second)));
            SetDCPenColor(dc,Current::Text);line(left,y,right,y);SetDCPenColor(dc,Current::Accent);
        }
        double best=1e20;
        std::wstring hint;
        for(auto [x,v]:points){
            int a=left+int((right-left)*normalize(x,low.first,high.first));
            int b=u+int(height*(1-normalize(v,low.second,high.second)));
            if(dc)Ellipse(dc,a-3,b-3,a+3,b+3);
            else if(double delta=std::hypot(double(pt.x-a),double(pt.y-b));delta<best){
                best=delta;hint=L"x = "+number(x)+L"    y = "+number(v);
            }
        }
        if(!dc){Say(hint);return;}
        label({0,u/2,left,2*u},number(high.second));label({0,height+u/2,left,height+2*u},number(low.second));
        label({left-2*u,u+height,left+2*u,2*u+height},number(low.first));
        label({right-3*u,u+height,right+u,2*u+height},number(high.first));
        auto title=view==3?Tr(L"Observed vs fitted",L"觀測值與擬合值"):view==4?Tr(L"Residual vs fitted",L"殘差與擬合值"):
            view==5?Tr(L"Standardized residual vs normal quantile",L"標準化殘差與常態分位數"):
            Tr(L"√|standardized residual| vs fitted",L"標準化殘差絕對值平方根與擬合值");
        label({0,r.bottom-u,r.right,r.bottom},std::wstring(title)+L" · "+std::to_wstring(points.size())+L" / "+std::to_wstring(fit->rows));
        RestoreDC(dc,saved);return;
    }
    if(output.outputs.contains("cell.means")){
        auto m=std::get_if<Statistics::Matrix>(&output.outputs.at("cell.means"));
        if(!m||m->rows<2||m->rows>12||m->columns<2||m->columns>6)return;
        auto [lo,hi]=std::minmax_element(m->values.begin(),m->values.end());
        const COLORREF palette[]={Current::Accent,RGB(209,132,64),RGB(49,157,141),RGB(203,96,133),RGB(84,148,219),RGB(151,157,64)};
        int step=(right-left)/int(m->rows-1);
        if(!step)return;
        if(!dc){
            int i=(pt.x-left+step/2)/step;
            if(i<0||i>=int(m->rows))return;
            auto info=L"A"+std::to_wstring(i+1);
            for(size_t j=0;j<m->columns;++j)info+=L"  B"+std::to_wstring(j+1)+L" = "+number(m->values[i*m->columns+j]);
            Say(info);return;
        }
        int saved=begin();
        label({0,u/2,left,2*u},number(*hi));label({0,u+height-u/2,left,u+height+u/2},number(*lo));
        for(int j=0;j<int(m->columns);++j){
            SetDCPenColor(dc,palette[j]);SetDCBrushColor(dc,palette[j]);
            int a=j*int(r.right)/int(m->columns);
            line(a+4,u/2,a+u,u/2);label({a+u,0,a+3*u,u},L"B"+std::to_wstring(j+1));
            int last=0;
            for(int i=0;i<int(m->rows);++i){
                int x=left+step*i,y=u+int(height*(1-normalize(m->values[i*m->columns+j],*lo,*hi)));
                if(i)line(x-step,last,x,y);
                last=y;Ellipse(dc,x-4,y-4,x+4,y+4);
                if(!j)label({x-u,u+height,x+u,2*u+height},L"A"+std::to_wstring(i+1));
            }
        }
        label({0,r.bottom-u,r.right,r.bottom},Tr(L"Cell means · level keys in diagnostics",L"各組平均數 · 類別對照見診斷"));
        RestoreDC(dc,saved);return;
    }
    struct Bar {std::wstring name;double lo,q1,mid,q3,hi;bool ci;};
    std::vector<Bar> bars;
    if(model){
        if(data.columns.size()<7)return;
        for(const auto& row:data.rows){
            const auto& c=row.cells;
            auto name=TermLabel(c[0].textValue);
            if(c[5].HasFiniteValue()&&c[6].HasFiniteValue())
                bars.push_back({name,c[5].value,0,c[1].value,0,c[6].value,true});
        }
    }else if(post){
        if(data.columns.size()!=11||data.rows.size()>66)return;
        for(const auto& row:data.rows){
            const auto& c=row.cells;
            auto name=Wide(FormatDatasetCell(data.columns[0],c[0]))+L" − "+Wide(FormatDatasetCell(data.columns[1],c[1]));
            bars.push_back({name,c[4].value,0,c[2].value,0,c[5].value,true});
        }
    }else if(output.outputs.contains("groups.display")){
        auto m=std::get_if<Statistics::Matrix>(&output.outputs.at("groups.display"));
        if(!m||m->columns!=9||m->rows>32||m->rows>data.rows.size()||data.columns.size()!=12)return;
        for(size_t i=0;i<m->rows;++i){
            auto v=&m->values[9*i];
            auto name=Wide(FormatDatasetCell(data.columns[1],data.rows[data.rows.size()-m->rows+i].cells[1]));
            bars.push_back(box?Bar{name,v[0],v[1],v[2],v[3],v[4],true}:Bar{name,v[6],0,v[5],0,v[7],bool(v[8])});
        }
    }
    if(bars.empty())return;
    int step=height/int(bars.size());
    if(step<u*2/3){
        if(dc){int saved=begin();label(r,Tr(L"Too many levels · use table",L"類別過多 · 請使用表格"));RestoreDC(dc,saved);}
        return;
    }
    if(!dc){
        if(pt.y<u||pt.y>=u+step*int(bars.size()))return;
        int i=(pt.y-u)/step;
        auto& b=bars[i];Say(b.name+L"   "+number(b.mid)+(b.ci?L"  ["+number(b.lo)+L", "+number(b.hi)+L"]":L"  CI N/A"));
        return;
    }
    double low=post||model?0:bars.front().lo,high=post||model?0:bars.front().hi;
    for(auto& b:bars){low=std::min(low,b.lo);high=std::max(high,b.hi);}
    auto x=[&](double v){return left+int((right-left)*normalize(v,low,high));};
    int saved=begin();
    label({left-2*u,0,left+2*u,u},number(low));label({right-3*u,0,right+u,u},number(high));
    if(post||model){SetDCPenColor(dc,Current::Text);line(x(0),u,x(0),u+height);SetDCPenColor(dc,Current::Accent);}
    for(int i=0;i<int(bars.size());++i){
        auto& b=bars[i];int y=u+i*step+step/2,hgt=std::min(u/2,step/3);
        label({0,y-step/2,left-u/3,y+step/2},b.name);
        line(x(b.lo),y,x(b.hi),y);
        if(b.ci)for(auto v:{b.lo,b.hi})line(x(v),y-hgt/2,x(v),y+hgt/2);
        if(box&&!post&&!model){
            Rectangle(dc,x(b.q1),y-hgt,x(b.q3)+1,y+hgt);
            SetDCPenColor(dc,Current::Panel);line(x(b.mid),y-hgt,x(b.mid),y+hgt);SetDCPenColor(dc,Current::Accent);
        }else Ellipse(dc,x(b.mid)-4,y-4,x(b.mid)+4,y+4);
    }
    label({0,r.bottom-u,r.right,r.bottom},method=="model.cox"?L"log HR · 95% CI":model?Tr(L"Coefficient · 95% CI",L"係數 · 95% 信賴區間"):post?Tr(L"Difference · simultaneous 95% CI",L"平均差 · 同時 95% 信賴區間"):
        box?Tr(L"Min · Q1 · median · Q3 · max",L"最小值 · Q1 · 中位數 · Q3 · 最大值"):
        Tr(L"Mean · pointwise 95% t CI",L"平均數 · 個別 95% t 信賴區間"));
    RestoreDC(dc,saved);
}

void ExportPlot(){
    if(!output.Ok()||Sel(Views)<2)return;
    RECT rect{};GetClientRect(W(Plot),&rect);
    int w=rect.right,hgt=rect.bottom,u=MulDiv(26,GetDpiForWindow(h),96);
    auto& spec=output.provenance;
    std::wstring caption=Wide(spec.method)+L" · "+Wide(spec.source.value)+L" r"+std::to_wstring(spec.revision)+
        L" · "+Wide(spec.id);
    std::wstring note;
    if(output.outputs.contains("cell.means")){
        for(auto& s:output.warnings)if(s.find(" = ")!=std::string::npos)note+=Wide(s)+L"   ";
    }
    if(Mode()!=Presentation::Existing&&!output.outputs.contains("correlation")){
        w=std::max(w,34*u);hgt=std::max(hgt,22*u);
        if(Mode()==Presentation::Overview||Mode()==Presentation::Histogram)
            note=Tr(L"Solid: median · dashed: mean · rightmost bin includes maximum",L"實線為中位數 · 虛線為平均數 · 最後一組含最大值");
    }
    int height=hgt+u+(note.empty()?0:2*u);
    if(w<200||hgt<4*u||size_t(w)*height>16000000){Say(Tr(L"Resize the plot before export",L"請調整圖表尺寸後再匯出"));return;}
    struct Surface {
        HDC dc=CreateCompatibleDC(nullptr);
        HBITMAP bmp{};
        ~Surface(){if(dc)DeleteDC(dc);if(bmp)DeleteObject(bmp);}
    } canvas;
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-height;
    bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
    void* pixels=nullptr;
    auto dc=canvas.dc;
    if(dc)canvas.bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
    if(!canvas.bmp||!pixels||!SelectObject(dc,canvas.bmp)){Say(L"PNG surface unavailable");return;}
    SelectObject(dc,HFONT(Msg(Methods,WM_GETFONT)));
    RECT page{0,0,w,height},header{6,0,w-6,u},footer{6,hgt+u,w-6,height};
    SetDCBrushColor(dc,Current::Panel);FillRect(dc,&page,HBRUSH(GetStockObject(DC_BRUSH)));
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,Current::Text);
    DrawTextW(dc,caption.c_str(),-1,&header,DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
    if(!note.empty())DrawTextW(dc,note.c_str(),-1,&footer,DT_WORDBREAK|DT_END_ELLIPSIS|DT_NOPREFIX);
    SetViewportOrgEx(dc,0,u,nullptr);
    exportWidth=w;exportHeight=hgt;
    if(output.outputs.contains("correlation"))Heat(dc,{});else ResultPlot(dc,{});
    exportWidth=exportHeight=0;
    GdiFlush();
    auto bytes=static_cast<uint8_t*>(pixels);
    for(size_t i=3;i<size_t(w)*height*4;i+=4)bytes[i]=255;
    wchar_t file[MAX_PATH]{};
    OPENFILENAMEW of{sizeof(of)};of.hwndOwner=h;of.lpstrFile=file;of.nMaxFile=MAX_PATH;
    of.lpstrFilter=L"PNG\0*.png\0";of.lpstrDefExt=L"png";
    of.Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
    if(GetSaveFileNameW(&of))Say(EncodePngBgra(file,w,height,bytes,w*4)?file:Tr(L"PNG export failed",L"PNG 匯出失敗"));
}
