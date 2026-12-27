// Included by DataWorkspace.cpp to share its UTF-8 conversion and localization helpers.
namespace Study {
constexpr int Sigma=340,SigmaLabel=341,Side=342,FactorB=343,Factor=344,Reference=345,Coding=346,Terms=347,Offset=348,Exposure=349,Query=350,Forecast=351,EventColumn=352,Breslow=353;
using namespace Application;
using namespace DataModel;
using namespace Workflow::WorkspaceUI;
enum Control { Sources=300,Methods,History,Measures,Group,Policy,Probability,Basis,Age,Width,Value,Ax,End,Closed,Fixed,Start,Stop,Table,Details,Bind,Remove,Status,DuplicateResult,LeftTitle,RightTitle,ResultTitle,Description,WidthLabel,AgeLabel,ValueLabel,AxLabel,MeasureLabel,GroupLabel,ParamLabel,Views,CopyResult,Plot,Recompute };
enum { Standardize=354, ClusterSeed=355, ClusterSeedLabel=356,LinkChoice=357,CutChoice=358,IdAudit=359, PlanType=360,PlanSide,PlanRun,PlanText,PlanFirst=370,PlanLabels=380 };
struct Pane {
    HWND h{};
    LiveDocumentController* live{};
    std::function<void()> changed;
    std::function<void(std::string)> bind;
    DatasetRegistry registry;
    std::vector<DatasetId> sources,history;
    std::vector<size_t> numeric;
    std::shared_ptr<Statistics::Job> job;
    uint64_t epoch=UINT64_MAX;
    std::string pending;
    std::optional<Statistics::PcaOutput> exporting;
    DatasetId destination;
    uint64_t exportEpoch{};
    bool bindExport=false;
    Statistics::Result output;
    std::vector<double> profile;
    bool owned=false;
    HWND W(int id){return GetDlgItem(h,id);}
    LRESULT Msg(int id,UINT m,WPARAM w=0,LPARAM l=0){return SendMessageW(W(id),m,w,l);}
    int Sel(int id){return int(Msg(id,id==History?LB_GETCURSEL:CB_GETCURSEL));}
    void Say(std::wstring s){SetWindowTextW(W(Status),s.c_str());}
    void Add(int id,std::wstring s){Msg(id,id==History||id==Measures?LB_ADDSTRING:CB_ADDSTRING,0,LPARAM(s.c_str()));}
    std::optional<POINT> click;
    static LRESULT CALLBACK CapturePlotPoint(HWND hwnd,UINT message,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR ptr){
        auto& p=*reinterpret_cast<Pane*>(ptr);
        if(message==WM_LBUTTONDOWN)p.click=POINT{short(LOWORD(l)),short(HIWORD(l))};
        if(message==WM_NCDESTROY)RemoveWindowSubclass(hwnd,CapturePlotPoint,id);
        auto result=DefSubclassProc(hwnd,message,w,l);
        if(message==WM_LBUTTONDOWN)p.click.reset();
        return result;
    }
    #include "StatisticsSummary.inl"
    #include "StatisticsPlots.inl"
    void Heat(HDC dc,POINT pt){
        if(!output.Ok()||output.provenance.algorithmVersion!=2||!output.outputs.contains("correlation"))return;
        const auto& m=std::get<Statistics::Matrix>(output.outputs.at("correlation"));
        const auto& ok=std::get<Statistics::Matrix>(output.outputs.at("correlation.valid"));
        const auto& n=std::get<Statistics::Matrix>(output.outputs.at("pair.n"));
        const int k=int(m.rows);
        RECT r{};GetClientRect(W(Plot),&r);
        const int u=MulDiv(24,GetDpiForWindow(h),96),left=std::min(4*u,int(r.right)/4);
        int w=(int(r.right)-left)/k,t=(int(r.bottom)-2*u)/k;
        if(w<2||t<2)return;
        if(!dc){
            if(pt.x<left||pt.y<u)return;
            int i=(pt.y-u)/t,j=(pt.x-left)/w;
            if(i>=k||j>=k)return;
            if(i==j){Say(L"n = "+std::to_wstring(int64_t(n.values[i*k+i])));return;}
            bool reverse=i>j;
            if(reverse)std::swap(i,j);
            int row=i*(2*k-i-1)/2+j-i-1;
            if(Sel(Views)==3&&Mode()==Presentation::Existing){
                const auto key=std::to_string(row);
                auto it=output.outputs.find("observed."+key);
                auto points=output.outputs.find("scatter."+key);
                if(it!=output.outputs.end()&&points!=output.outputs.end()){
                    auto raw=std::get_if<Statistics::Matrix>(&it->second);
                    auto xy=std::get_if<Statistics::Matrix>(&points->second);
                    if(raw&&xy&&raw->rows&&raw->rows<=256&&raw->columns==4&&xy->columns==2&&raw->rows==xy->rows){
                        double best=1e100;size_t pick=0;
                        for(size_t s=0;s<raw->rows;++s){
                            auto dx=(pt.x-left)%w-xy->values[2*s+!reverse]*w;
                            auto dy=(pt.y-u)%t-(1-xy->values[2*s+reverse])*t;
                            if(dx*dx+dy*dy<best){best=dx*dx+dy*dy;pick=4*s;}
                        }
                        auto& v=raw->values;
                        if(v[pick]>=0&&v[pick]<=4294967295.&&v[pick+1]>=0&&v[pick+1]<=4294967295.){
                            auto id=uint64_t(v[pick])<<32|uint64_t(v[pick+1]);
                            Say(Tr(L"Nearest displayed row ",L"最近顯示列 ")+std::to_wstring(id)+L" · x="+std::to_wstring(v[pick+2+!reverse])+
                                L" y="+std::to_wstring(v[pick+2+reverse])+L" · n="+std::to_wstring(size_t(n.values[i*k+j])));
                            return;
                        }
                    }
                }
            }
            Msg(Views,CB_SETCURSEL,0);Layout();
            ListView_SetItemState(W(Table),-1,0,LVIS_SELECTED);
            ListView_SetItemState(W(Table),row,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
            ListView_EnsureVisible(W(Table),row,FALSE);SetFocus(W(Table));return;
        }
        auto saved=SaveDC(dc);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,Current::Text);
        auto text=[&](RECT box,const std::wstring& name){
            DrawTextW(dc,name.c_str(),-1,&box,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
        };
        for(int i=0;i<k;++i){
            const auto label=Wide(output.table.rows[i?i-1:0].cells[i?1:0].textValue);
            text({0,u+i*t,left,u+(i+1)*t},label);
            text({left+i*w,0,left+(i+1)*w,u},label);
            for(int j=0;j<k;++j){
                int a=i*k+j;const double x=m.values[a];
                RECT cell{left+j*w,u+i*t,left+(j+1)*w-1,u+(i+1)*t-1};
                COLORREF bg=Current::Panel,ink=x<0?RGB(210,125,76):Current::Accent;
                auto blend=[&](int b,int c){return int(b+(c-b)*.55*std::abs(x));};
                SetDCBrushColor(dc,!ok.values[a]?Current::Input:RGB(blend(GetRValue(bg),GetRValue(ink)),blend(GetGValue(bg),GetGValue(ink)),blend(GetBValue(bg),GetBValue(ink))));
                FillRect(dc,&cell,HBRUSH(GetStockObject(DC_BRUSH)));
                if(Sel(Views)==3&&Mode()==Presentation::Existing&&i!=j){
                    int a0=std::min(i,j),b0=std::max(i,j);
                    auto found=output.outputs.find("scatter."+std::to_string(a0*(2*k-a0-1)/2+b0-a0-1));
                    if(found!=output.outputs.end())if(auto xy=std::get_if<Statistics::Matrix>(&found->second);
                        xy&&xy->columns==2&&xy->rows<=256){
                        for(size_t h=0;h<xy->rows;++h){
                            double xNorm=xy->values[2*h+(j>i)],yNorm=xy->values[2*h+(i>j)];
                            if(xNorm>=0&&xNorm<=1&&yNorm>=0&&yNorm<=1)
                            {
                                int side=std::min(std::min(w-1,t-1),std::max(2,u/7));
                                int sx=cell.left+int((w-side-1)*xNorm),sy=cell.top+int((t-side-1)*(1-yNorm));
                                RECT dot{sx,sy,sx+side,sy+side};
                                SetDCBrushColor(dc,Current::Text);
                                FillRect(dc,&dot,HBRUSH(GetStockObject(DC_BRUSH)));
                            }
                        }
                        if(!xy->rows)text(cell,L"NA");
                    }
                    continue;
                }
                if(Mode()==Presentation::PairN||Mode()==Presentation::RawP||Mode()==Presentation::Holm){
                    if(Mode()==Presentation::PairN){text(cell,std::to_wstring(int64_t(n.values[a])));continue;}
                    if(i==j||!std::get<Statistics::Matrix>(output.outputs.at("pair.tested")).values[a]){text(cell,L"—");continue;}
                    auto p=std::get<Statistics::Matrix>(output.outputs.at("pair.p")).values[a];
                    if(Mode()==Presentation::Holm){
                        int lo=std::min(i,j),hi=std::max(i,j);
                        auto& c=output.table.rows[lo*(2*k-lo-1)/2+hi-lo-1].cells;
                        for(size_t j=0;j<c.size();++j)if(output.table.columns[j].id=="Holm"){p=c[j].value;break;}
                    }
                    wchar_t prob[32];swprintf_s(prob,L"%.4g",p);text(cell,prob);continue;
                }
                wchar_t value[32];swprintf_s(value,L"%.3f",x);
                if(w>=2*u && t>=u*2/3)text(cell,ok.values[a]?value:L"NA");
            }
        }
        text({0,r.bottom-u,r.right,r.bottom},Mode()!=Presentation::Existing?Tr(L"Colour = correlation · select pair for details",L"底色為相關係數 · 點選配對查看資料"):Sel(Views)==3?Tr(L"≤256 points · pair scales · click for n",L"每對最多 256 點 · 各自縮放 · 點選查詢"):Tr(L"−1 orange · 0 neutral · +1 accent · select a pair",L"−1 橙色 · 0 中性 · +1 主色 · 點選配對查詢"));
        RestoreDC(dc,saved);
    }
    const wchar_t* ReadingGuide(const std::string& m) const {
        if(m=="anova.levene")return Tr(L"Compare spreads via |x − group mean|. Independent groups. This is not a test of equal means.",L"對與組平均的絕對差做變異數分析。各組須獨立，檢驗的是離散程度。");
        if(m=="anova.bf")return Tr(L"Compare |x − group median| across independent groups. Inspect skew and outliers.",L"比較與組中位數的絕對差。各組須獨立，另查偏態及離群值。");
        if(m=="anova.welch")return Tr(L"Mean comparison with weights nᵢ/sᵢ². Independent groups, unequal variances allowed.",L"依 nᵢ/sᵢ² 加權比較平均數，允許異變異。各組須獨立。");
        if(m=="anova.seq")return Tr(L"Type I · successive reductions in SSE. Term order matters.",L"第一型平方和依序比較殘差平方和減少量。結果受項次順序影響。");
        if(m=="anova.marginal")return Tr(L"Type II · adjust each main effect for other main effects. Inspect interactions before interpretation.",L"第二型主效應調整其他主效應。請先檢查交互作用。");
        if(m=="anova.adjusted")return Tr(L"Type III · compare nested fits with other terms retained. Check coding and estimability.",L"第三型保留其他項做巢狀模型比較。檢查對比編碼及可估性。");
        if(m=="anova.tukey"||m=="anova.games")return m=="anova.games"?
            Tr(L"Games–Howell · pair-specific SE and df, unequal variance. Compare simultaneous intervals to zero.",L"Games–Howell 使用各對各自的標準誤和自由度，允許異變異。請對照同時區間是否涵蓋零。"):
            Tr(L"Tukey–Kramer · pooled within-group variance. Family-adjusted comparisons assume independent groups and common variance.",L"Tukey–Kramer 使用組內合併變異數。多重比較假設各組獨立且等變異。");
        if(m.starts_with("anova."))return Tr(L"F = MS(effect) / MS(error). Inspect independence, residual normality and equal variance. An omnibus test does not identify pairs.",L"F 為效應均方除以誤差均方。核對獨立性、殘差常態及等變異。整體檢定不能指出哪一對有差異。");
        if(m=="rank.kw")return Tr(L"H compares pooled ranks in independent groups. A location interpretation requires similar distribution shapes.",L"H 比較獨立組別的合併秩。分布形狀相近時才適合解讀為位置差異。");
        if(m=="rank.friedman")return Tr(L"Rank within complete blocks. Independent blocks required. W describes concordance.",L"在完整區組內排名。區組間須獨立，W 表示一致性。");
        if(m.starts_with("partial."))return Tr(L"r = cor(residual X, residual Y). Controls remove linear components only. Inspect rank and df.",L"r 是 X、Y 殘差的相關，只調整控制變數的線性成分。請核對秩與自由度。");
        if(m=="mean.z.v1")return Tr(L"z = (mean − μ₀)√n / σ. Requires known σ and independent observations with normal or approximately normal mean.",L"z = (平均 − μ₀)√n / σ。須已知母體標準差、觀測獨立，且樣本平均近似常態。");
        if(m=="proportion.score.v1")return Tr(L"z = (p̂ − p₀)√[n/(p₀(1−p₀))]. Check independent binary trials and expected counts.",L"z = (p̂ − p₀)√[n/(p₀(1−p₀))]。核對二元試驗獨立性及期望次數。");
        if(m=="variance.chi2.v1")return Tr(L"χ² = (n−1)s² / σ₀² with n−1 df. Requires independent normal observations.",L"χ² = (n−1)s² / σ₀²，自由度 n−1，須為獨立常態觀測。");
        if(m=="model.cox")return Tr(L"h(t|x) = h₀(t) exp(xβ). Assess PH, censoring and influential cases together.",L"h(t|x) = h₀(t) exp(xβ)。併查比例風險、設限機制和高影響個案。");
        if(m=="survival.km")return Tr(L"S(t) = ∏(1−dᵢ/nᵢ). nᵢ is the risk set before events. Assumes independent censoring.",L"S(t) = ∏(1−dᵢ/nᵢ)。nᵢ 是事件前風險集，假設獨立設限。");
        if(m=="model.logit")return Tr(L"log(p/(1−p)) = Xβ. exp(β) is a conditional odds ratio. Check separation.",L"log(p/(1−p)) = Xβ。exp(β) 為條件勝算比。請檢查分離。");
        if(m=="model.poisson")return Tr(L"log E[Y] = Xβ + offset. Check exposure and overdispersion.",L"log E[Y] = Xβ + offset。請核對暴露量與過度離散。");
        if(m.starts_with("model."))return Tr(L"ŷ = Xβ. Check residuals, leverage and variance assumptions. Intervals for a mean differ from predictions.",L"ŷ = Xβ。請檢查殘差、槓桿及變異數假設。平均反應區間與個別預測區間不同。");
        if(m=="cluster.lloyd")return Tr(L"Minimize sum of squared distances to centroids. Multiple starts need not find the global optimum. Silhouette compares within and nearest other mean distance.",L"最小化至群中心的距離平方和。多起點不保證全域最優。輪廓係數比較群內與最近其他群平均距離。");
        if(m.starts_with("epi."))return Tr(L"Check study design, denominator, reference and uncertainty. Associations alone do not establish causation or clinical importance.",L"核對研究設計、分母、參考組及不確定性。關聯本身無法證明因果或臨床重要性。");
        return Tr(L"Check the source revision, exclusions and measurement scale before comparing results.",L"比較結果前請核對來源版本、排除資料及測量尺度。");
    }
    bool TreeSelected(){
        auto i=Sel(Methods);
        return i>=0&&size_t(i)<Statistics::Methods().size()&&Statistics::Methods()[i].id=="cluster.tree";
    }
    bool ClusterSelected(){
        const int i=Sel(Methods);
        return i>=0&&size_t(i)<Statistics::Methods().size()&&Statistics::Methods()[i].id.starts_with("cluster.");
    }
    bool PcaSelected(){
        int i=Sel(Methods);
        return i>=0&&size_t(i)<Statistics::Methods().size()&&Statistics::Methods()[i].id.starts_with("pca.");
    }
    bool Planning(){return Sel(Methods)==int(Statistics::Methods().size());}
    void CalculatePlan(){
        int design=Sel(PlanType),tail=Sel(PlanSide);
        if(design<0||design>4||tail<0)return;
        bool two=design==2||design==4,prop=design>=3;
        double x[6]{};
        for(int i=0;i<6;++i){
            if(i==4&&!two){x[i]=1;continue;}
            wchar_t buf[90]{};GetWindowTextW(W(PlanFirst+i),buf,90);
            wchar_t* end=nullptr;x[i]=std::wcstod(buf,&end);
            if(end==buf||*end||!std::isfinite(x[i])){
                SetWindowTextW(W(PlanText),Tr(L"Enter finite numbers.",L"請輸入有限數值。"));return;
            }
        }
        auto result=Statistics::PlanStudy({Statistics::PlanningDesign(design),x[0],prop?1.:x[1],
            prop?x[1]:.5,x[2],x[3],x[4],x[5],tail==2?-1:tail});
        if(!result){
            SetWindowTextW(W(PlanText),Tr(L"Check effect direction, SD or probabilities, allocation, dropout and expected counts. Normal approximation may be unsuitable.",
                L"請檢查效果方向、標準差或機率、分配比、流失率與預期次數。常態近似可能不適用。"));return;
        }
        auto& n=*result;
        auto pair=[](size_t a,size_t b){return std::to_wstring(a)+(b?L" / "+std::to_wstring(b):L"");};
        std::wstring report=Tr(L"Required analyzable sample   ",L"所需有效樣本數   ")+pair(n.first,n.second);
        report+=Tr(L"\r\nRecruit after dropout   ",L"流失調整後招募數   ")+pair(n.recruitFirst,n.recruitSecond);
        report+=Tr(L"\r\nApproximate power   ",L"近似檢定力   ")+std::to_wstring(n.approximatePower);
        report+=Tr(L"\r\n\r\nNormal approximation · round each group up",L"\r\n\r\n常態近似 · 各組無條件進位");
        report+=L"\r\nn₁ = ceil[((zα S₀ + zpower S₁) / |Δ|)²]";
        report+=tail?L"\r\nzα = Φ⁻¹(1 − α)":L"\r\nzα = Φ⁻¹(1 − α/2)";
        if(two)report+=L"\r\nn₂ = ceil(r × n₁)";
        report+=L"\r\nN = ceil(n / (1 − dropout))\r\n\r\n";
        report+=prop?Tr(L"Independent Bernoulli outcomes. p₁ = p₀ + Δ. Use pooled null variance for two groups. Avoid sparse events.",
            L"獨立二元結果。p₁ = p₀ + Δ。兩組採合併虛無變異數，避免稀疏事件。"):
            design==1?Tr(L"Complete pairs. Use SD of within-pair differences.",L"以完整配對為單位，使用配對差的標準差。"):
            Tr(L"Known or planning SD, common across independent groups. Not an exact t calculation.",L"採用已知或規劃標準差，獨立兩組假設相同標準差。非精確 t 檢定。");
        SetWindowTextW(W(PlanText),report.c_str());
    }
    void Init(){
        auto make=[&](int id,const wchar_t* type,const wchar_t* text,DWORD style){
            auto w=CreateWindowExW(0,type,text,WS_CHILD|style,0,0,0,0,h,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
            Native::ApplyControl(w);
        };
        for(int id:{Sources,Methods,Group,Policy,Basis,Age,Width,Value,Ax,Views})
            make(id,L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL);
        for(int id:{History,Measures})make(id,L"LISTBOX",L"",WS_TABSTOP|LBS_NOTIFY|WS_VSCROLL|LBS_NOINTEGRALHEIGHT|(id==Measures?LBS_MULTIPLESEL:0));
        make(Probability,L"EDIT",L"0.5",WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
        make(Sigma,L"EDIT",L"",WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
        make(SigmaLabel,L"STATIC",Tr(L"Known population SD",L"已知母體標準差"),SS_CENTERIMAGE);
        make(FactorB,L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL);
        for(int id:{Factor,Coding,Terms,Offset,EventColumn})make(id,L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL);
        make(Reference,L"EDIT",L"",WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
        make(Query,L"EDIT",L"",WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
        Msg(Reference,EM_SETCUEBANNER,TRUE,LPARAM(Tr(L"Reference ID",L"參考類別 ID")));
        Msg(Query,EM_SETCUEBANNER,TRUE,LPARAM(Tr(L"Design values in term order",L"依項次輸入設計值")));
        Add(Coding,Tr(L"Dummy",L"虛擬編碼"));Add(Coding,Tr(L"Sum",L"和為零"));
        Add(Terms,Tr(L"Main effects",L"主效應"));Add(Terms,Tr(L"Interaction",L"交互作用"));
        Add(Terms,Tr(L"Quadratic",L"二次項"));Add(Terms,Tr(L"Both",L"兩者"));
        Msg(Coding,CB_SETCURSEL,0);Msg(Terms,CB_SETCURSEL,0);
        make(Side,L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL);
        for(auto s:{Tr(L"Two-sided",L"雙尾"),Tr(L"Lower tail",L"左尾"),Tr(L"Upper tail",L"右尾")})Add(Side,s);
        Msg(Side,CB_SETCURSEL,0);
        make(Details,L"EDIT",L"",ES_READONLY|ES_MULTILINE|WS_VSCROLL|WS_TABSTOP);
        make(Table,WC_LISTVIEWW,L"",LVS_REPORT|LVS_OWNERDATA|WS_TABSTOP|LVS_SHOWSELALWAYS);
        Msg(Table,CCM_SETUNICODEFORMAT,TRUE);
        ListView_SetExtendedListViewStyle(W(Table),LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
        make(Plot,L"STATIC",L"",SS_OWNERDRAW|SS_NOTIFY);
        SetWindowSubclass(W(Plot),CapturePlotPoint,1,DWORD_PTR(this));
        auto button=[&](int id,const wchar_t* text,bool check=false){make(id,L"BUTTON",text,WS_TABSTOP|(check?BS_AUTOCHECKBOX:BS_PUSHBUTTON));};
        button(Breslow,L"Breslow",true);
        button(Exposure,Tr(L"Exposure",L"暴露量"),true);
        button(Forecast,Tr(L"Predict",L"預測"));
        button(Start,Tr(L"Run and save",L"執行並保存"));button(Stop,Tr(L"Cancel",L"取消"));
        button(End,Tr(L"Use interval end",L"使用區間終點"),true);
        button(Closed,Tr(L"Confirmed closed tail",L"已確認末端封閉"),true);
        button(Fixed,Tr(L"Fixed version",L"固定版本"),true);
        button(Bind,Tr(L"Visualization",L"視覺化綁定"));button(DuplicateResult,Tr(L"Copy dataset",L"獨立副本"));
        button(Recompute,Tr(L"Refresh live result",L"重算連動結果"));button(Remove,Tr(L"Delete result",L"刪除結果"));button(CopyResult,Tr(L"Copy table",L"複製表格"));
        auto title=[&](int id,const wchar_t* text){make(id,L"STATIC",text,SS_CENTERIMAGE|SS_ENDELLIPSIS);};
        title(LeftTitle,Tr(L"Datasets && methods",L"資料與分析方法"));title(RightTitle,Tr(L"Variables && parameters",L"變數與參數"));
        title(ResultTitle,Tr(L"Analysis results",L"分析結果"));title(Description,Tr(L"Saved analyses",L"已保存分析"));
        title(MeasureLabel,Tr(L"Measures · multiple",L"分析變數 · 可複選"));title(GroupLabel,Tr(L"Group · no measures = counts",L"分組 · 不選變數時統計次數"));
        title(AgeLabel,Tr(L"Age start",L"起始年齡"));title(WidthLabel,Tr(L"Width / end",L"區間寬度或終點"));
        title(ValueLabel,Tr(L"Input values",L"輸入值"));title(AxLabel,Tr(L"ax (years)",L"死亡者平均存活年數"));
        title(ParamLabel,L"");title(Status,Tr(L"Select a dataset",L"請選擇資料集"));
        Add(Methods,Tr(L"Descriptives",L"描述統計"));Add(Methods,Tr(L"Life table",L"生物統計 · 生命表"));
        Add(Methods,Tr(L"Mean · Z",L"平均數 Z 檢定"));
        Add(Methods,Tr(L"Proportion · score",L"比例分數檢定"));
        Add(Methods,Tr(L"Variance · chi-square",L"變異數卡方檢定"));
        Add(Methods,Tr(L"Pearson · correlation",L"Pearson 線性相關"));
        Add(Methods,Tr(L"Spearman · ranks",L"Spearman 等級相關"));
        Add(Methods,Tr(L"Kendall · tau-b",L"Kendall 等級相關 τ-b"));
        Add(Methods,Tr(L"Partial Pearson",L"偏相關 · Pearson"));
        Add(Methods,Tr(L"One-way ANOVA",L"單因子變異數分析"));
        Add(Methods,Tr(L"Welch ANOVA",L"Welch 變異數分析"));
        Add(Methods,Tr(L"Levene · mean",L"Levene · 平均數"));
        Add(Methods,Tr(L"Brown-Forsythe · median",L"Brown-Forsythe · 中位數"));
        Add(Methods,Tr(L"Two-way · balanced",L"雙因子 · 平衡設計"));
        Add(Methods,L"Kruskal-Wallis");
        Add(Methods,Tr(L"Friedman · repeated",L"Friedman · 重複量測"));
        Add(Methods,Tr(L"Partial · controls",L"偏相關 · 多控制"));
        Add(Methods,Tr(L"Type I · A then B",L"I 型 · 先 A 後 B"));
        Add(Methods,Tr(L"Type II · additive",L"II 型 · 加法模型"));
        Add(Methods,Tr(L"Type III · sum",L"III 型 · 和為零"));
        Add(Methods,L"Tukey HSD / Kramer");
        Add(Methods,L"Games-Howell");
        Add(Methods,Tr(L"Linear regression",L"線性迴歸"));
        Add(Methods,Tr(L"Linear · terms",L"線性模型 · 項次"));
        Add(Methods,Tr(L"Binary logistic",L"二元邏輯斯迴歸"));
        Add(Methods,Tr(L"Poisson",L"卜瓦松迴歸"));
        Add(Methods,Tr(L"Kaplan-Meier",L"Kaplan-Meier 存活分析"));
        Add(Methods,Tr(L"Cox regression",L"Cox 比例風險迴歸"));
        Add(Methods,Tr(L"Cohort · risk",L"世代 · 風險"));
        Add(Methods,Tr(L"Cross-section · prevalence",L"橫斷 · 盛行率"));
        Add(Methods,Tr(L"Case-control · OR",L"病例對照 · 勝算比"));
        Add(Methods,Tr(L"Incidence per person-time",L"人時發生率"));
        Add(Methods,Tr(L"Mortality per person-time",L"人時死亡率"));
        Add(Methods,Tr(L"Diagnostic · ROC",L"診斷 · ROC"));
        Add(Methods,Tr(L"Trial · adverse event",L"試驗 · 不良事件"));
        Add(Methods,Tr(L"Cohort · population AF",L"世代 · 族群歸因分率"));
        Add(Methods,Tr(L"Incidence by exposure",L"暴露別人時發生率"));
        Add(Methods,Tr(L"Stratified cohort",L"分層世代研究"));
        Add(Methods,Tr(L"Stratified case-control",L"分層病例對照"));
        Add(Methods,Tr(L"Direct standardization",L"直接標準化"));
        Add(Methods,Tr(L"Mortality · SMR",L"標準化死亡比"));
        Add(Methods,Tr(L"Incidence · SIR",L"標準化發生比"));
        Add(Methods,Tr(L"Diagnostic · low positive",L"診斷 · 低分陽性"));
        Add(Methods,Tr(L"K-means++ · Lloyd",L"K-means++ 分群"));
        button(IdAudit,Tr(L"ID audit · group column only",L"識別碼檢查 · 僅選分組欄"),true);
        button(Standardize,Tr(L"Standardize variables",L"標準化變數"),true);
        make(ClusterSeedLabel,L"STATIC",Tr(L"Random seed",L"隨機種子"),SS_CENTERIMAGE);
        make(ClusterSeed,L"EDIT",L"17",WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL|ES_NUMBER);
        Msg(ClusterSeed,EM_SETLIMITTEXT,9);
        Add(Methods,Tr(L"PCA · covariance",L"主成分 · 共變異數"));
        Add(Methods,Tr(L"PCA · correlation",L"主成分 · 相關矩陣"));
        Add(Methods,Tr(L"Hierarchical clustering",L"階層式分群"));
        for(int id:{LinkChoice,CutChoice})make(id,L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL);
        for(auto name:{Tr(L"Single",L"單一連結"),Tr(L"Complete",L"完全連結"),Tr(L"Average",L"平均連結"),L"Ward"})Add(LinkChoice,name);
        Add(CutChoice,Tr(L"Count k",L"群數 k"));Add(CutChoice,Tr(L"Height ≤",L"高度 ≤"));
        for(int id:{LinkChoice,CutChoice})Msg(id,CB_SETCURSEL,0);
        Add(Methods,Tr(L"Sample size",L"樣本數估計"));
        for(int id:{PlanType,PlanSide})make(id,L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL);
        Add(PlanType,Tr(L"One mean",L"單樣本平均數"));Add(PlanType,Tr(L"Paired means",L"配對平均數"));
        Add(PlanType,Tr(L"Two means",L"兩組平均數"));Add(PlanType,Tr(L"One proportion",L"單樣本比例"));Add(PlanType,Tr(L"Two proportions",L"兩組比例"));
        Add(PlanSide,Tr(L"Two-sided",L"雙尾"));Add(PlanSide,Tr(L"Upper · Δ > 0",L"右尾 · Δ > 0"));Add(PlanSide,Tr(L"Lower · Δ < 0",L"左尾 · Δ < 0"));
        for(int id:{PlanSide,PlanType})Msg(id,CB_SETCURSEL,0);
        button(PlanRun,Tr(L"Calculate size",L"估計樣本數"));
        make(PlanText,L"EDIT",L"",ES_READONLY|ES_MULTILINE|WS_VSCROLL|WS_TABSTOP);
        const wchar_t* values[]={L"0.1",L"1",L"0.05",L"0.8",L"1",L"0"};
        for(int i=0;i<6;++i){
            make(PlanFirst+i,L"EDIT",values[i],WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
            Msg(PlanFirst+i,EM_SETLIMITTEXT,70);
            make(PlanLabels+i,L"STATIC",L"",SS_CENTERIMAGE);
        }
        Add(Policy,Tr(L"Reject missing",L"拒絕缺失值"));Add(Policy,Tr(L"Exclude missing",L"排除缺失值"));
        for(auto s:{L"qx",L"lx",L"dx"})Add(Basis,s);
        Add(Views,Tr(L"Results",L"結果表格"));Add(Views,Tr(L"Method / diagnostics / source",L"方法、診斷與來源"));
        for(int id:{Methods,Policy,Basis,Views})Msg(id,CB_SETCURSEL,0);
    }
    void Layout(){
        RECT r{};GetClientRect(h,&r);
        int u=std::min(Scale(h,Current::metrics.controlHeight),std::max(Scale(h,22),int(r.bottom)/16));
        const bool km=Sel(Methods)==26,model=Sel(Methods)>=23&&Sel(Methods)<=27&&!km,poisson=Sel(Methods)==25;
        if(model)u=std::min(u,std::max(18,int(r.bottom)/19));
        int gap=std::max(4,u/4),a=r.right/5,b=r.right*72/100;
        bool life=Sel(Methods)==1;
        int y=gap;
        auto place=[&](int id,int x,int width,int height,bool show=true,bool combo=false){
            HWND w=W(id);
            if(show){
                MoveWindow(w,x,y,std::max(1,width),combo?8*u:height,TRUE);
                y+=height+gap/2;
            }
            ShowWindow(w,show?SW_SHOWNA:SW_HIDE);
        };
        auto left=[&](int id,bool combo=false){place(id,gap,a-2*gap,u,true,combo);};
        left(LeftTitle);left(Sources,true);left(Methods,true);left(Description);
        place(History,gap,a-2*gap,std::max(u,int(r.bottom)-y-4*u));
        left(Recompute);left(Remove);EnableWindow(W(Recompute),!job && output.Ok() && !output.provenance.id.empty() && output.provenance.update==Statistics::Update::Live);
        y=gap;int right=b+gap,rw=r.right-right-gap;
        auto line=[&](int id,bool show=true,bool combo=false){place(id,right,rw,u,show,combo);};
        EnableWindow(W(Methods),!job);
        const bool planning=Planning();
        for(int id:{int(PlanType),int(PlanSide),int(PlanRun),int(PlanText)})if(!planning)ShowWindow(W(id),SW_HIDE);
        for(int i=0;i<6;++i)if(!planning){ShowWindow(W(PlanFirst+i),SW_HIDE);ShowWindow(W(PlanLabels+i),SW_HIDE);}
        if(planning){
            for(int id=Measures;id<=CopyResult;++id)if(id!=RightTitle)ShowWindow(W(id),SW_HIDE);
            for(int id=Sigma;id<=IdAudit;++id)ShowWindow(W(id),SW_HIDE);
            for(int id:{History,Recompute,Plot,Sources})ShowWindow(W(id),SW_HIDE);
            y=gap;line(RightTitle);line(PlanType,true,true);line(PlanSide,true,true);
            int design=Sel(PlanType);
            const wchar_t* names[]={Tr(L"Effect Δ",L"效果差 Δ"),design>=3?Tr(L"Baseline p₀",L"基準 p₀"):design==1?Tr(L"SD of Δ",L"配對差 SD"):Tr(L"Common SD",L"標準差"),
                Tr(L"Alpha",L"顯著水準"),Tr(L"Power",L"檢定力"),Tr(L"Ratio n₂/n₁",L"分配比 n₂/n₁"),Tr(L"Dropout",L"流失率")};
            for(int i=0;i<6;++i){
                SetWindowTextW(W(PlanLabels+i),names[i]);
                bool show=i!=4||design==2||design==4;
                int top=y;place(PlanLabels+i,right,rw*3/5,u,show);y=top;
                place(PlanFirst+i,right+rw*3/5,rw*2/5,u,show);
            }
            line(PlanRun);y=gap;place(PlanText,a,b-a-gap,r.bottom-2*gap);
            ShowWindow(W(LeftTitle),SW_SHOWNA);ShowWindow(W(Methods),SW_SHOWNA);
            return;
        }
        line(RightTitle);line(MeasureLabel,!life);place(Measures,right,rw,3*u,!life);
        const bool association=Sel(Methods)>=5 && Sel(Methods)<=7;
        const bool cluster=ClusterSelected(),pca=PcaSelected()||cluster,grouped=Sel(Methods)>=8&&!pca;
        bool infer=Sel(Methods)>=2 && Sel(Methods)<=4;
        SetWindowTextW(W(GroupLabel),Sel(Methods)==8?Tr(L"Numeric control",L"數值控制變數"):grouped?
            Tr(L"Factor · codes are levels",L"因子 · 編碼視為類別"):Tr(L"Group · no measures = counts",L"分組 · 不選變數時統計次數"));
        SetWindowTextW(W(MeasureLabel),grouped?(Sel(Methods)==8?Tr(L"Select two measures",L"選擇兩個量測變數"):Tr(L"Select one response",L"選擇一個反應變數")):association?Tr(L"Select 2–32 measures",L"選擇 2–32 個數值變數"):infer?Tr(L"Measure · select one",L"分析變數 · 單選"):
            Tr(L"Measures · multiple",L"分析變數 · 可複選"));
        if(Sel(Methods)>=28&&!pca){
            SetWindowTextW(W(GroupLabel),(Sel(Methods)==33||Sel(Methods)==42)?Tr(L"Reference standard · 0/1",L"參考標準 · 0/1"):Tr(L"Outcome · 0/1",L"結果 · 0/1"));
            SetWindowTextW(W(MeasureLabel),(Sel(Methods)==33||Sel(Methods)==42)?Tr(L"Score · higher positive",L"分數 · 高分為陽性"):(Sel(Methods)==31||Sel(Methods)==32||Sel(Methods)==36)?
                Tr(L"Person-time > 0",L"人時 > 0"):Tr(L"Exposure · 0/1",L"暴露 · 0/1"));
            if(Sel(Methods)==42)SetWindowTextW(W(MeasureLabel),Tr(L"Score · lower positive",L"分數 · 低分為陽性"));
            if(Sel(Methods)==36)SetWindowTextW(W(GroupLabel),Tr(L"Event / exposure (0,1)",L"事件 / 暴露 (0,1)"));
            if(Sel(Methods)==37||Sel(Methods)==38)SetWindowTextW(W(GroupLabel),Tr(L"Outcome / stratum",L"結果 / 分層"));
            if(Sel(Methods)>=39&&Sel(Methods)<=41){
                SetWindowTextW(W(MeasureLabel),Tr(L"Event count",L"事件數"));
                SetWindowTextW(W(GroupLabel),Sel(Methods)==39?Tr(L"Stratum / time / weight",L"分層 / 人時 / 權重"):Tr(L"Stratum / time / std rate",L"分層 / 人時 / 標準率"));
            }
        }else if(Sel(Methods)>=22){
            SetWindowTextW(W(GroupLabel),Tr(L"Response",L"反應變數"));
            SetWindowTextW(W(MeasureLabel),Tr(L"Predictors · 1–16",L"預測變數 · 1–16"));
        }
        if(Sel(Methods)==15){
            SetWindowTextW(W(GroupLabel),Tr(L"Unique subject ID",L"唯一受試者識別碼"));
            SetWindowTextW(W(MeasureLabel),Tr(L"3–32 repeated measures",L"3–32 個重複量測欄"));
        }
        bool extra=Sel(Methods)>=16&&Sel(Methods)<=19;
        if(Sel(Methods)==16){
            SetWindowTextW(W(GroupLabel),Tr(L"Targets X and Y",L"目標 X 與 Y"));
            SetWindowTextW(W(MeasureLabel),Tr(L"Controls · select 1–16",L"控制變數 · 選取 1–16 欄"));
        }else if(extra)SetWindowTextW(W(GroupLabel),Tr(L"Factors A and B",L"因子 A、B"));
        if(Sel(Methods)==13)SetWindowTextW(W(GroupLabel),Tr(L"Factors A and B · balanced",L"因子 A、B · 平衡設計"));
        if(pca)SetWindowTextW(W(MeasureLabel),Tr(L"2–32 numeric variables",L"2–32 個數值變數"));
        line(GroupLabel,!life&&!infer&&!association&&!pca);line(Group,!life&&!infer&&!association&&!pca,true);
        line(FactorB,Sel(Methods)==13||extra||(Sel(Methods)>=36&&Sel(Methods)<=41),true);line(Policy,!life,true);
        if(km){
            SetWindowTextW(W(MeasureLabel),Tr(L"Follow-up time · select one",L"追蹤時間 · 單選"));
            SetWindowTextW(W(GroupLabel),Tr(L"Event 1 / censored 0",L"事件 1 / 設限 0"));
        }
        line(Factor,model||km||(Sel(Methods)>=39&&Sel(Methods)<=41),true);
        auto twins=[&](int id,int other,bool show,bool firstCombo,bool secondCombo){
            int top=y;
            place(id,right,rw/2-gap/2,u,show,firstCombo);y=top;
            place(other,right+rw/2,rw-rw/2,u,show,secondCombo);
        };
        twins(Reference,Coding,model,false,true);
        line(Terms,model,true);
        twins(Offset,Exposure,poisson,true,false);
        if(Sel(Methods)==27)SetWindowTextW(W(GroupLabel),Tr(L"Time · event 1 / censored 0",L"時間 · 事件 1 / 設限 0"));
        twins(EventColumn,Breslow,Sel(Methods)==27,true,false);
        line(Side,infer||association,true);line(SigmaLabel,Sel(Methods)==2);line(Sigma,Sel(Methods)==2);
        line(Basis,life,true);
        for(auto pair:{std::pair{AgeLabel,Age},{WidthLabel,Width},{ValueLabel,Value},{AxLabel,Ax}}){
            int old=y;place(pair.first,right,rw*2/5,u,life);y=old;place(pair.second,right+rw*2/5,rw*3/5,u,life,true);
        }
        line(End,life);line(Closed,life);
        SetWindowTextW(W(ParamLabel),life?Tr(L"Initial survivors",L"初始存活人數"):Tr(L"Quantile p · Type 7",L"分位數 p · Type 7"));
        if(pca)SetWindowTextW(W(ParamLabel),Tr(L"PC count · 0 = rank",L"保留主成分數 · 0 = 有效秩"));
        if(cluster)SetWindowTextW(W(ParamLabel),Tr(L"Clusters k · 1–32",L"群數 k · 1–32"));
        if(TreeSelected())SetWindowTextW(W(ParamLabel),Tr(L"Cut value · ≤512 rows",L"切割值 · 最多 512 列"));
        twins(ClusterSeedLabel,ClusterSeed,cluster&&!TreeSelected(),false,false);
        twins(LinkChoice,CutChoice,TreeSelected(),true,true);
        line(Standardize,cluster);
        line(IdAudit,Sel(Methods)==0);
        if(infer)SetWindowTextW(W(ParamLabel),Tr(L"Null value · 95% central CI",L"虛無假設值 · 95% 雙側區間"));
        if((Sel(Methods)==33||Sel(Methods)==42))SetWindowTextW(W(ParamLabel),Tr(L"Positive at or above",L"陽性閾值（含）"));
        if(Sel(Methods)==42)SetWindowTextW(W(ParamLabel),Tr(L"Positive at or below",L"低於或等於閾值"));
        line(ParamLabel,(Sel(Methods)==33||Sel(Methods)==42)||!association&&!grouped&&(!life||Sel(Basis)!=1));line(Probability,(Sel(Methods)==33||Sel(Methods)==42)||!association&&!grouped&&(!life||Sel(Basis)!=1));
        line(Fixed);
        int actionY=y;
        place(Start,right,rw*3/5-gap,u);
        y=actionY;place(Stop,right+rw*3/5,rw*2/5,u);
        EnableWindow(W(Stop),bool(job));EnableWindow(W(Start),!job && Sel(Sources)>=0);
        y=gap;int cw=b-a-gap;
        place(ResultTitle,a,cw,u);place(Views,a,cw,u,true,true);
        const bool risk=output.provenance.method=="survival.km";
        const bool cox=output.outputs.contains("baseline");
        const bool diagnostic=output.outputs.contains("thresholds")&&Sel(Views)>=2&&Mode()==Presentation::Existing;
        const bool ecdf=output.provenance.method=="describe"&&Mode()==Presentation::ECDF;
        const bool search=output.provenance.method=="describe"&&Sel(Views)>=2&&output.table.rows.size()>1;
        const bool predict=ecdf||diagnostic||search||output.Ok()&&((Sel(Views)==1&&(risk||cox||output.outputs.contains("prediction.map")))||(cox&&Sel(Views)==4));
        if(predict){
            SetWindowTextW(W(Forecast),ecdf?L"F(x)":search?Tr(L"Find next",L"找下一筆"):diagnostic?Tr(L"Preview",L"預覽"):risk?Tr(L"At risk",L"風險集"):Tr(L"Predict",L"預測"));
            Msg(Query,EM_SETCUEBANNER,TRUE,LPARAM(ecdf?Tr(L"Threshold x",L"查詢值 x"):search?Tr(L"Variable or group",L"變數或組別"):diagnostic?Tr(L"Threshold · clear to reset",L"門檻 · 清空還原"):risk?Tr(L"Time",L"時間"):cox?Tr(L"Time, design values",L"時間，依序輸入設計值"):Tr(L"Design values in term order",L"依項次輸入設計值")));
        }
        int top=y;
        place(Query,a,cw*2/3-gap,u,predict);y=top;place(Forecast,a+cw*2/3,cw/3,u,predict);
        const bool heat=Sel(Views)>=2;
        bool table=Sel(Views)==0,plot=table && output.Ok() && output.provenance.method=="life" && output.table.columns.size()==11;
        int height=std::max(u,int(r.bottom)-y-4*u);
        place(Table,a,cw,plot?height*2/3:height,table);
        place(Plot,a,cw,heat?height:height/3-gap/2,plot||heat);place(Details,a,cw,height,!table&&!heat);
        SetWindowTextW(W(CopyResult),heat?Tr(L"Export PNG",L"匯出 PNG"):Tr(L"Copy table",L"複製表格"));
        SetWindowTextW(W(DuplicateResult),output.provenance.method.starts_with("pca.")?
            Tr(L"PCA output…",L"主成分輸出…"):Tr(L"Copy dataset",L"獨立副本"));
        for(int i=0;i<3;++i){
            int id=i==0?Bind:i==1?DuplicateResult:CopyResult;
            y=r.bottom-3*u;place(id,a+i*cw/3,cw/3-gap,u);
            EnableWindow(W(id),output.Ok() && !output.provenance.id.empty());
        }
        y=r.bottom-u-gap;place(Status,gap,r.right-2*gap,u);
        ListView_SetBkColor(W(Table),Current::Input);ListView_SetTextBkColor(W(Table),Current::Input);ListView_SetTextColor(W(Table),Current::Text);
    }
    const DatasetRecord* Source(){
        int i=Sel(Sources);return i>=0 && size_t(i)<sources.size()?registry.Resolve(sources[i]):nullptr;
    }
    void Fields(){
        numeric.clear();Msg(Measures,LB_RESETCONTENT);
        for(int id:{Group,Age,Width,Value,Ax})Msg(id,CB_RESETCONTENT);
        Msg(EventColumn,CB_RESETCONTENT);Add(EventColumn,Tr(L"Event",L"事件欄位"));
        Msg(Factor,CB_RESETCONTENT);Msg(Offset,CB_RESETCONTENT);
        Add(Factor,Tr(L"No factor",L"無類別因子"));Add(Offset,Tr(L"No offset",L"無偏移量"));
        SetWindowTextW(W(Reference),L"");
        Msg(FactorB,CB_RESETCONTENT);Add(FactorB,Tr(L"Select factor B",L"選擇因子 B"));
        Add(Group,Tr(L"No grouping",L"不分組"));Add(Ax,Tr(L"Uniform n/2",L"均勻 n/2"));
        auto source=Source();if(!source)return;
        auto& cols=source->dataset.columns;
        for(size_t i=0;i<cols.size();++i){
            auto& col=cols[i];auto label=Wide(col.displayName)+(col.unit?L" · "+Wide(*col.unit):L"");
            Add(EventColumn,label);
            Add(Group,label);Add(FactorB,label);Add(Factor,label);Add(Offset,label);
            if(!IsMeasureCandidate(col))continue;
            numeric.push_back(i);
            for(int id:{Measures,Age,Width,Value,Ax})Add(id,label+(col.valueType==DatasetValueType::Int64?L" · Int64":L" · Float64"));
        }
        Msg(EventColumn,CB_SETCURSEL,0);
        Msg(Factor,CB_SETCURSEL,0);Msg(Offset,CB_SETCURSEL,0);Msg(FactorB,CB_SETCURSEL,0);
        for(int id:{Group,Ax})Msg(id,CB_SETCURSEL,0);
        for(int id:{Age,Width,Value})Msg(id,CB_SETCURSEL,id-Age);
    }
    std::map<std::string,std::wstring> termLabels;
    std::wstring TermLabel(const std::string& id) const {
        auto item=termLabels.find(id);
        return item==termLabels.end()?Wide(id):item->second;
    }
    void Display(){
        int i=Sel(History);output={};profile.clear();SetWindowTextW(W(Query),L"");
        if(i>=0 && size_t(i)<history.size())output=Statistics::Restore(*registry.Resolve(history[i]));
        termLabels.clear();
        if(output.Ok()&&output.provenance.method=="describe"){
            auto source=registry.Resolve(output.provenance.source);
            if(source&&source->revision==output.provenance.revision)
                for(const auto& col:source->dataset.columns)
                    if(!col.displayName.empty())termLabels[col.id]=Wide(col.displayName);
        }
        if(output.Ok()&&output.provenance.method.starts_with("epi.")){
            auto source=registry.Resolve(output.provenance.source);
            const auto& p=std::get<Statistics::Descriptive>(output.provenance.parameters);
            if(source&&source->revision==output.provenance.revision&&p.measures.size()==2)
                for(const auto& col:source->dataset.columns)if(col.id==p.measures[1])
                    for(const auto& level:col.categories)for(auto suffix:{".OR",".RR",".n"})
                        if(output.outputs.contains("stratum."+level.id+suffix))
                            termLabels["stratum."+level.id+suffix]=Wide(level.displayName)+L" · "+Wide(suffix+1);
        }
        if(output.Ok()&&output.provenance.method.starts_with("model.")){
            auto source=registry.Resolve(output.provenance.source);
            auto roles=std::get_if<Statistics::Descriptive>(&output.provenance.parameters);
            if(source&&roles&&source->revision==output.provenance.revision){
                for(const auto& col:source->dataset.columns){
                    if(col.displayName.empty())continue;
                    if(std::find(roles->measures.begin(),roles->measures.end(),col.id)!=roles->measures.end())
                        termLabels[col.id]=Wide(col.displayName);
                    if(col.id==roles->terms.factor){
                        for(const auto& row:output.table.rows){
                            const auto& term=row.cells.front().textValue;
                            if(!term.starts_with(col.id+"[")||!term.ends_with("]"))continue;
                            auto level=term.substr(col.id.size()+1,term.size()-col.id.size()-2);
                            for(const auto& category:col.categories)
                                if(category.id==level){level=category.displayName;break;}
                            termLabels[term]=Wide(col.displayName)+L" ["+Wide(level)+L"]";
                        }
                    }
                }
                if(!roles->measures.empty()){
                    auto first=roles->measures.front();
                    for(const auto& row:output.table.rows){
                        const auto& term=row.cells.front().textValue;
                        if(termLabels.contains(term))continue;
                        if(roles->terms.interaction&&term.starts_with(first+"*"))
                            termLabels[term]=TermLabel(first)+L" × "+TermLabel(term.substr(first.size()+1));
                        if(roles->terms.quadratic&&term==first+"^2")termLabels[term]=TermLabel(first)+L"²";
                    }
                }
            }
        }
        ListView_SetItemCount(W(Table),0);
        while(ListView_DeleteColumn(W(Table),0)){}
        while(Msg(Views,CB_GETCOUNT)>2)Msg(Views,CB_DELETESTRING,2);
        if(output.Ok()&&output.provenance.method.starts_with("cluster."))
            Add(Views,Tr(L"Clusters · first two measures",L"分群圖 · 前兩個變數"));
        if(output.Ok()&&output.provenance.method.starts_with("pca.")){
            Add(Views,Tr(L"Scree plot",L"陡坡圖"));
            Add(Views,Tr(L"Cumulative variance",L"累積解釋變異"));
            if(std::get<Statistics::Matrix>(output.outputs.at("scores")).columns>=2){
                Add(Views,Tr(L"Scores",L"樣本得分"));
                Add(Views,Tr(L"Loadings",L"變數載荷"));
                Add(Views,Tr(L"Biplot · separate scales",L"雙標圖 · 雙尺度"));
            }else{
                Add(Views,Tr(L"PC1 scores",L"PC1 得分"));
                Add(Views,Tr(L"PC1 loadings",L"PC1 載荷"));
            }
        }
        if(output.Ok()&&output.provenance.algorithmVersion==2&&output.outputs.contains("correlation"))Add(Views,Tr(L"Correlation heatmap",L"相關熱圖"));
        if(output.Ok()){
            if(output.provenance.method.starts_with("epi.")){
                if(output.outputs.contains("roc")){
                    Add(Views,L"ROC");
                    if(output.outputs.contains("thresholds"))Add(Views,Tr(L"Threshold analysis",L"閾值分析"));
                }
                if(output.outputs.contains("2x2"))Add(Views,Tr(L"2 × 2 counts",L"2 × 2 次數表"));
                Add(Views,Tr(L"Estimates · 95% CI",L"估計值 · 95% 信賴區間"));
            }
            if(output.provenance.method=="model.cox"){
                Add(Views,Tr(L"Forest · log HR",L"森林圖 · 對數風險比"));
                if(output.outputs.contains("baseline")){
                    profile=std::get<std::vector<double>>(output.outputs.at("baseline.center"));
                    Add(Views,Tr(L"Baseline cumulative hazard",L"基準累積風險"));
                    Add(Views,Tr(L"Predicted survival",L"預測存活率"));
                    for(auto& row:output.table.rows)Add(Views,L"Schoenfeld · "+TermLabel(row.cells[0].textValue));
                }
            }
            if(output.provenance.method=="survival.km")Add(Views,Tr(L"Survival curve",L"存活曲線"));
            if(output.provenance.method.starts_with("model.")&&output.outputs.contains("row.hi.lo.fit.residual")){
                Add(Views,Tr(L"Coefficient intervals",L"係數信賴區間"));
                Add(Views,Tr(L"Observed vs fitted",L"觀測值與擬合值"));
                Add(Views,Tr(L"Residual vs fitted",L"殘差與擬合值"));
                if(output.outputs.contains("qq")){
                    Add(Views,Tr(L"Normal Q-Q",L"常態 Q-Q"));
                    Add(Views,Tr(L"Scale-location",L"尺度位置圖"));
                }
            }else if(output.outputs.contains("correlation")&&output.outputs.contains("scatter.0"))
                Add(Views,Tr(L"Scatterplot matrix",L"散點矩陣"));
            else if(output.outputs.contains("groups.display")){
                Add(Views,Tr(L"Group boxplot · min/max",L"分組盒鬚圖 · 全距"));
                Add(Views,Tr(L"Mean and 95% CI",L"平均數及 95% 信賴區間"));
            }else if(output.outputs.contains("cell.means"))Add(Views,Tr(L"Interaction",L"交互作用圖"));
            else if(output.provenance.method=="anova.games"||output.provenance.method=="anova.tukey")
                Add(Views,Tr(L"Pair differences",L"組間平均差"));
        }
        OfferSummaries();focusRow=0;threshold.reset();
        Msg(Views,CB_SETCURSEL,0);
        auto& spec=output.provenance;
        std::wstring details;
        if(!output.Ok())Say(Wide(output.error));
        else if(!spec.id.empty()){
            auto source=registry.Resolve(spec.source);
            bool stale=!source || source->revision!=spec.revision;
            auto fieldLabel=[&](const std::string& key){
                if(!stale)for(const auto& col:source->dataset.columns)
                    if(col.id==key&&!col.displayName.empty())return Wide(col.displayName);
                return Wide(key);
            };
            std::wstring methodLabel=Wide(spec.method);
            int methodIndex=0;
            for(const auto& method:Statistics::Methods()){
                if(method.id==spec.method){
                    auto length=Msg(Methods,CB_GETLBTEXTLEN,methodIndex);
                    if(length>0&&length<1024){
                        std::wstring buffer(size_t(length)+1,L' ');
                        Msg(Methods,CB_GETLBTEXT,methodIndex,LPARAM(buffer.data()));
                        buffer.resize(size_t(length));methodLabel=std::move(buffer);
                    }
                    break;
                }
                ++methodIndex;
            }
            auto title=methodLabel+L" · "+(source?source->displayName:Wide(spec.source.value))+L" r"+std::to_wstring(spec.revision);
            if(spec.update==Statistics::Update::Fixed)title+=L" · Fixed";
            if(stale)title+=Tr(L" · Historical result",L" · 歷史結果，來源已變更");
            SetWindowTextW(W(ResultTitle),title.c_str());
            details=title+L"\r\n"+Tr(L"Method v",L"方法版本 ")+std::to_wstring(spec.methodVersion)
                +Tr(L" · Algorithm v",L" · 演算法版本 ")+std::to_wstring(spec.algorithmVersion)
                +(spec.missing==Statistics::Missing::Fail?Tr(L" · Reject missing",L" · 缺失即停止"):
                    Tr(L" · Exclude missing",L" · 排除缺失"))+L"\r\n\r\n";
            if(spec.method=="cluster.tree"){
                const auto& d=std::get<Statistics::Descriptive>(spec.parameters);
                const wchar_t* names[]={L"Single",L"Complete",L"Average",L"Ward"};
                details+=names[d.linkage];
                details+=d.clusters.standardize?Tr(L" · standardized",L" · 標準化"):Tr(L" · original units",L" · 原始單位");
                details+=d.cutHeight?L" · h ≤ "+std::to_wstring(*d.cutHeight):L" · k = "+std::to_wstring(d.clusters.k);
                details+=Tr(L"\r\nEuclidean distances. Ward height = √(2ΔSSE). Count cuts resolve ties by merge order.",L"\r\n歐氏距離。Ward 高度 = √(2ΔSSE)。依群數切割時同高按合併順序。");
                for(auto& id:d.measures)details+=L" / "+fieldLabel(id);
                size_t g=0;
                for(auto count:std::get<std::vector<double>>(output.outputs.at("tree.counts")))
                    details+=L"\r\nC"+std::to_wstring(++g)+L"   n = "+std::to_wstring(size_t(count));
            }else if(spec.method=="cluster.lloyd"){
                const auto& d=std::get<Statistics::Descriptive>(spec.parameters);
                details+=L"Lloyd · k-means++ · k="+std::to_wstring(d.clusters.k)+L" · seed="+std::to_wstring(*spec.seed);
                details+=d.clusters.standardize?Tr(L" · Standardized",L" · 標準化"):Tr(L" · Original units",L" · 原始單位");
                details+=L"\r\nStarts "+std::to_wstring(d.clusters.starts)+L" · limit "+std::to_wstring(d.clusters.limit)+L" · tol "+std::to_wstring(d.clusters.tolerance);
                for(auto& id:d.measures)details+=L" / "+fieldLabel(id);
                for(auto key:{"TSS","WCSS","BSS","silhouette","best.start","converged.starts","excluded"})
                    if(output.outputs.contains(key))details+=L"\r\n"+Wide(key)+L" = "+std::to_wstring(std::get<double>(output.outputs.at(key)));
            }else if(spec.method.starts_with("pca.")){
                auto& opt=std::get<Statistics::Descriptive>(spec.parameters);
                details+=Tr(L"Complete rows · n = ",L"完整列 · n = ")+std::to_wstring(size_t(std::get<double>(output.outputs.at("n"))))
                    +Tr(L" · Rank ",L" · 有效秩 ")+std::to_wstring(size_t(std::get<double>(output.outputs.at("rank"))))
                    +L"\r\nSVD · n − 1 · T = X V\r\n";
                for(auto& id:opt.measures)details+=fieldLabel(id)+L"  ";
            }else if(spec.algorithmVersion==2){
                auto& opt=std::get<Statistics::Descriptive>(spec.parameters);
                details+=Wide(spec.method)+L" · "+(opt.tail==1?L"lower":opt.tail==2?L"upper":L"two-sided");
                details+=L"\r\nBonferroni / Holm / BH · one family per analysis";
                if(spec.seed)details+=L"\r\nSeed "+std::to_wstring(*spec.seed);
            }
            else if(spec.method.starts_with("epi.")){
                auto& opt=std::get<Statistics::Descriptive>(spec.parameters);
                details+=methodLabel+L" · "+fieldLabel(opt.measures.at(0))+L" / "+fieldLabel(opt.group);
                for(size_t j=1;j<opt.measures.size();++j)details+=L" / "+fieldLabel(opt.measures[j]);
                for(auto key:{"n","excluded"})if(output.outputs.contains(key))
                    details+=L"  "+Wide(key)+L" = "+std::to_wstring(size_t(std::get<double>(output.outputs.at(key))));
                details+=Tr(L"\r\nIndependent subjects · 95% intervals",L"\r\n獨立個體 · 95% 信賴區間");
            }
            else if(spec.method=="survival.km" || spec.method.starts_with("model.") || spec.method.starts_with("partial.") || spec.method.starts_with("rank.") || spec.method.starts_with("anova.")){
                const auto& opt=std::get<Statistics::Descriptive>(spec.parameters);
                details+=methodLabel+L" · "+fieldLabel(opt.group);
                for(auto& id:opt.measures)details+=L" / "+fieldLabel(id);
                if(auto it=output.outputs.find("excluded");it!=output.outputs.end())
                    details+=Tr(L" · excluded ",L" · 排除筆數 ")+std::to_wstring(size_t(std::get<double>(it->second)));
            }
            else if(spec.method=="describe"&&spec.algorithmVersion==3)details+=Tr(L"Identifier integrity · excess rows = valid − distinct. Keys are not included in this result.",L"識別碼完整性 · 多餘列數＝有效列數減不同識別碼數。結果不列出識別值。");
            else if(spec.method=="life")details+=L"H-LIFE-1 · WHO / ONS\r\ndx = lx - l(next), qx = dx/lx, px = 1-qx\r\nSx = lx/l0 (cumulative)\r\nLx = n l(next) + ax dx, Tx = sum of remaining Lx, ex = Tx/lx\r\nClosed intervals only. ax = years lived by decedents. No censoring.";
            else if(auto test=std::get_if<Statistics::InferenceParameters>(&spec.parameters)){details+=Wide(spec.method)+L"  "+Wide(test->column)+L"  H0 = "+std::to_wstring(test->nullValue)+L"  "+(test->tail==0?L"two-sided":test->tail==1?L"less":L"greater");if(test->knownSigma>0)details+=L"  SD = "+std::to_wstring(test->knownSigma);}
            else if(spec.method=="pearson.v1")details+=Tr(L"Pearson · H0: ρ=0 · independent normal pairs · unadjusted p · Fisher 95% CI",L"Pearson · 虛無假設 ρ=0 · 獨立二元常態樣本 · 未校正 p 值 · Fisher 95% 信賴區間");
            else if(spec.method=="kendall.b.v1")details+=Tr(L"Kendall tau-b · tie corrected · coefficient only",L"Kendall τ-b · 同秩校正 · 僅提供相關係數");
            else if(spec.method=="spearman.v1")details+=Tr(L"Spearman · average ranks · coefficient only",L"Spearman · 同秩取平均 · 僅提供相關係數");
            else details+=L"H-DESC-1 · R Type 7 / NIST\r\nSample variance: sum of squared deviations / (n-1), population / n. SD = square root. Quantile index (n-1)p. CV = sample SD / positive mean. Unadjusted skew m3/m2^1.5, excess m4/m2² - 3. No repeated value: no mode.\r\nMissing: "+
                std::wstring(spec.missing==Statistics::Missing::Fail?L"reject":L"exclude");
            if(spec.method=="survival.km"||spec.method.starts_with("model.")){
                const auto& terms=std::get<Statistics::Descriptive>(spec.parameters).terms;
                if(!terms.factor.empty())details+=L"\r\n"+fieldLabel(terms.factor)+L" ref "+Wide(terms.reference)+(terms.sumCoding?L" (sum)":L" (dummy)");
                if(!terms.event.empty())details+=Tr(L"\r\nEvent ",L"\r\n事件 ")+fieldLabel(terms.event)+(terms.breslow?L" · Breslow":L" · Efron");
                if(!terms.offset.empty())details+=(terms.exposure?L"\r\nExposure ":L"\r\nOffset ")+Wide(terms.offset);
                if(output.outputs.contains("baseline")){
                    details+=Tr(L"\r\nTime, then design values in coefficient order",L"\r\n先輸入時間，再依係數順序輸入設計值");
                    for(const auto& row:output.table.rows)details+=L"\r\n"+TermLabel(row.cells.front().textValue);
                }
                if(output.outputs.contains("prediction.map")){
                    details+=Tr(L"\r\nEnter comma-separated terms: ",L"\r\n依序輸入設計值，逗號分隔：");
                    for(size_t j=1;j<output.table.rows.size();++j)details+=TermLabel(output.table.rows[j].cells[0].textValue)+L"  ";
                    if(spec.method=="model.linear")details+=Tr(L"\r\nOr raw: numeric values|factor ID (omit | if none)",L"\r\n或輸入 raw: 數值列表|類別 ID（無類別時省略 |）");
                }
                for(auto& [key,v]:output.outputs)if(auto scalar=std::get_if<double>(&v)){
                    wchar_t shown[48];swprintf_s(shown,L"%.8g",*scalar);
                    details+=L"\r\n"+Wide(key)+L" = "+shown;
                }
                if(auto it=output.outputs.find("HC.SE");it!=output.outputs.end()){
                    if(auto se=std::get_if<Statistics::Matrix>(&it->second);se&&se->rows==4&&se->columns==output.table.rows.size()){
                        details+=Tr(L"\r\nRobust SE in term order (table uses classical SE)",L"\r\n依項次列出穩健標準誤（係數表仍為傳統標準誤）");
                        for(size_t k=0;k<4;++k){
                            details+=L"\r\nHC"+std::to_wstring(k);
                            for(size_t j=0;j<se->columns;++j){
                                wchar_t value[40];swprintf_s(value,L"  %.7g",se->values[k*se->columns+j]);details+=value;
                            }
                        }
                    }
                }
                if(output.outputs.contains("anova.dfSS")){
                auto& anova=std::get<Statistics::Matrix>(output.outputs.at("anova.dfSS"));
                size_t offset=0;
                for(auto label:{Tr(L"Model",L"模型"),Tr(L"Residual",L"殘差"),Tr(L"Total",L"總計")}){
                    details+=std::wstring(L"\r\n")+label+L" df "+std::to_wstring(int(anova.values[offset]))+
                         L" SS "+std::to_wstring(anova.values[offset+1]);offset+=2;
                }
                }
            }
            details+=std::wstring(L"\r\n\r\n")+ReadingGuide(spec.method);
            for(auto& warning:output.warnings)details+=L"\r\n⚠ "+Wide(warning);
            for(auto& [key,v]:output.outputs)if(auto values=std::get_if<std::vector<double>>(&v);values && values->size()>1){
                details+=L"\r\n"+Wide(key);for(auto x:*values)details+=L" "+std::to_wstring(x);
            }
            int j=0;
            for(auto& col:output.table.columns){
                auto text=Wide(col.displayName);LVCOLUMNW item{};item.mask=LVCF_TEXT|LVCF_WIDTH;
                item.pszText=text.data();item.cx=MulDiv(std::max(100,int(text.size())*9+28),GetDpiForWindow(h),96);
                if(spec.method.starts_with("pca.")){
                    if(col.id=="PC")item.cx=MulDiv(48,GetDpiForWindow(h),96);
                    if(col.id=="Eigenvalue")text=Tr(L"Eigenvalue",L"特徵值");
                    if(col.id=="Singular")text=Tr(L"Singular",L"奇異值");
                    if(col.id=="Ratio")text=Tr(L"Ratio",L"解釋比例");
                    if(col.id=="Cumulative")text=Tr(L"Cumulative",L"累積比例");
                    if(col.id=="Retained")text=Tr(L"Retained",L"保留");
                    item.pszText=text.data();
                }
                if(col.id=="term"||col.id=="measure"){
                    const UINT dpi=GetDpiForWindow(W(Table));
                    const int pad=MulDiv(28,dpi,96);
                    item.cx=MulDiv(144,dpi,96);
                    const auto& rows=output.table.rows;
                    for(size_t k=0;k<std::min<size_t>(rows.size(),128);++k){
                        const auto label=TermLabel(rows[k].cells[j].textValue);
                        item.cx=std::max(item.cx,pad+int(Msg(Table,LVM_GETSTRINGWIDTHW,0,LPARAM(label.c_str()))));
                    }
                    item.cx=std::min(item.cx,MulDiv(480,dpi,96));
                }else if(col.id=="diagnostic")item.cx=MulDiv(312,GetDpiForWindow(h),96);
                else if(col.valueType==DatasetValueType::Numeric && col.id!="df" && col.id!="n" && col.id!="k")
                    item.cx=MulDiv(138,GetDpiForWindow(h),96);
                Msg(Table,LVM_INSERTCOLUMNW,j++,LPARAM(&item));
            }
            if(spec.method.starts_with("anova.") && j==12){
                int order[]={0,1,6,8,9,2,3,4,5,7,10,11};
                ListView_SetColumnOrderArray(W(Table),12,order);
            }
            ListView_SetItemCount(W(Table),int(output.table.rows.size()));
            Say(stale?Tr(L"Stale · run a new analysis",L"已過期，請重新分析"):spec.algorithmVersion==2?Tr(L"Raw p and adjusted p · see diagnostics for assumptions",L"原始與校正 p 值 · 請參閱方法與假設"):
                spec.method=="pearson.v1"?Tr(L"Independent normal pairs · unadjusted p · Fisher 95% CI",L"獨立二元常態樣本 · 未校正 p 值 · Fisher 95% 信賴區間"):
                spec.method=="kendall.b.v1"?Tr(L"Kendall tau-b · no significance test",L"Kendall τ-b · 未執行顯著性檢定"):
                spec.method=="spearman.v1"?Tr(L"Average ranks for ties · no significance test",L"同秩取平均 · 未執行顯著性檢定"):
                output.warnings.empty()?Tr(L"Ready",L"就緒"):Wide(output.warnings.front()));
        }else SetWindowTextW(W(ResultTitle),Tr(L"Choose measures and run an analysis",L"選擇變數後執行分析"));
        SetWindowTextW(W(Details),details.c_str());Layout();InvalidateRect(W(Plot),nullptr,FALSE);
    }
    void Refresh(std::string selected={}){
        if(epoch==live->Revision() && selected.empty())return;
        auto previous=Source()?Source()->id:DatasetId{};
        auto previousRevision=Source()?Source()->revision:0;
        if(selected.empty())selected=output.provenance.id;
        registry=live->Capture().datasets;epoch=live->Revision();
        sources.clear();history.clear();Msg(Sources,CB_RESETCONTENT);Msg(History,LB_RESETCONTENT);
        int sourceIndex=0,resultIndex=0;
        for(auto& [id,r]:registry.Records()){
            if(r.analysis.empty()){
                if(id==previous)sourceIndex=int(sources.size());
                sources.push_back(id);Add(Sources,r.displayName);
            }else{
                if(id.value==selected)resultIndex=int(history.size());
                history.push_back(id);Add(History,r.displayName);
            }
        }
        Msg(Sources,CB_SETCURSEL,sourceIndex);Msg(History,LB_SETCURSEL,resultIndex);if(!Source() || Source()->id!=previous || Source()->revision!=previousRevision)Fields();Display();
    }
    void Recalculate(){
        if(job || !output.Ok() || output.provenance.update!=Statistics::Update::Live)return;
        if(epoch!=live->Revision()){Refresh();Say(L"Document changed");return;}
        auto spec=output.provenance;
        auto snapshot=registry.Capture(spec.source);
        if(!snapshot){Say(L"Source unavailable");return;}
        spec.revision=snapshot->Revision();spec.documentEpoch=epoch;pending=spec.id;
        job=Statistics::Submit(spec,*snapshot);
        if(!job){Say(L"AREM budget refused");return;}
        SetTimer(h,1,100,nullptr);Layout();
    }
    void RunNow(){
        if(Planning()){CalculatePlan();return;}
        auto source=Source();if(!source || job)return;
        if(epoch!=live->Revision()){Refresh();Say(L"Document changed");return;}
        Statistics::Specification spec;
        spec.source=source->id;spec.revision=source->revision;spec.documentEpoch=epoch;
        spec.update=Msg(Fixed,BM_GETCHECK)?Statistics::Update::Fixed:Statistics::Update::Live;
        for(size_t i=1;;++i){spec.id="analysis."+std::to_string(i);if(!registry.Resolve({spec.id}))break;}
        auto& cols=source->dataset.columns;
        auto field=[&](int k){return cols.at(numeric.at(k)).id;};
        wchar_t buf[128]{};GetWindowTextW(W(Probability),buf,128);wchar_t* tail=nullptr;
        double param=wcstod(buf,&tail);
        if((Sel(Methods)<5||(Sel(Methods)==33||Sel(Methods)==42)) && (Sel(Methods)!=1 || Sel(Basis)!=1) && (tail==buf || *tail || !std::isfinite(param))){Say(L"Invalid parameter");return;}
        if(ClusterSelected()){
            Statistics::Descriptive roles;
            for(size_t i=0;i<numeric.size();++i)if(Msg(Measures,LB_GETSEL,i)>0)roles.measures.push_back(field(int(i)));
            if(TreeSelected()){
                bool height=Sel(CutChoice)==1;
                if(tail==buf||*tail||!std::isfinite(param)||param<0||(!height&&(param<1||param>512||param!=std::floor(param)))){
                    Say(Tr(L"Use an integer count or non-negative height",L"請輸入正整數群數或非負高度"));return;
                }
                roles.linkage=unsigned(Sel(LinkChoice));
                if(height)roles.cutHeight=param;else roles.clusters.k=unsigned(param);
                roles.clusters.standardize=Msg(Standardize,BM_GETCHECK)==BST_CHECKED;
                spec.method="cluster.tree";spec.parameters=roles;spec.missing=Statistics::Missing(Sel(Policy));
            }else{
            BOOL valid=FALSE;
            spec.seed=GetDlgItemInt(h,ClusterSeed,&valid,FALSE);
            if(!valid||tail==buf||*tail||!std::isfinite(param)||param<1||param>32||param!=std::floor(param)){
                Say(Tr(L"Check k and seed",L"請確認群數和隨機種子"));return;
            }
            roles.clusters.k=unsigned(param);roles.clusters.standardize=Msg(Standardize,BM_GETCHECK)==BST_CHECKED;
            spec.method="cluster.lloyd";spec.parameters=roles;spec.missing=Statistics::Missing(Sel(Policy));
            }
        }else if(PcaSelected()){
            Statistics::Descriptive roles;
            for(size_t i=0;i<numeric.size();++i)if(Msg(Measures,LB_GETSEL,i)>0)roles.measures.push_back(field(int(i)));
            if(roles.measures.size()<2||roles.measures.size()>32||tail==buf||*tail||!std::isfinite(param)||
               param<0||param>roles.measures.size()||param!=std::floor(param)){
                Say(Tr(L"Select 2–32 measures and a valid integer PC count",L"請選取 2–32 欄並輸入有效的整數主成分數"));return;
            }
            roles.components=unsigned(param);
            spec.method=Statistics::Methods().at(Sel(Methods)).id;
            spec.parameters=roles;spec.missing=Statistics::Missing(Sel(Policy));
        }else if(Sel(Methods)==0){
            spec.method="describe";Statistics::Descriptive d;d.probability=param;
            if(Sel(Group)>0)d.group=cols.at(Sel(Group)-1).id;
            for(size_t i=0;i<numeric.size();++i)if(Msg(Measures,LB_GETSEL,i)>0)d.measures.push_back(field(int(i)));
            if(Msg(IdAudit,BM_GETCHECK)==BST_CHECKED||(!d.group.empty()&&
                (cols.at(Sel(Group)-1).role==DatasetColumnRole::RelationId||cols.at(Sel(Group)-1).role==DatasetColumnRole::BranchId))){
                if(d.group.empty()||!d.measures.empty()){
                    Say(Tr(L"Select the ID as group only. Clear measures.",L"請將識別碼設為分組欄，並取消所有量測欄。"));return;
                }
                spec.algorithmVersion=3;
            }
            if(d.measures.empty() && d.group.empty()){Say(Tr(L"Select a measure or group",L"請選擇分析變數或分組欄位"));return;}
            if(param<0||param>1){Say(Tr(L"p must be in [0,1]",L"p 必須介於 0 與 1"));return;}
            spec.parameters=d;spec.missing=Statistics::Missing(Sel(Policy));
        }else if(Sel(Methods)>=8){
            Statistics::Descriptive args;
            for(size_t i=0;i<numeric.size();++i)if(Msg(Measures,LB_GETSEL,i)>0)args.measures.push_back(field(int(i)));
            if(Sel(Group)<=0||((Sel(Methods)==16||Sel(Methods)>=22)?((args.measures.empty()&&!(Sel(Methods)>=23&&Sel(Factor)>0))||args.measures.size()>16):Sel(Methods)==15?(args.measures.size()<3||args.measures.size()>32):args.measures.size()!=(Sel(Methods)==8?2:1))){
                Say(Tr(L"Check measures and factor/control",L"請確認量測欄位與因子或控制變數"));return;
            }
            args.group=cols.at(Sel(Group)-1).id;
            if(Sel(Methods)>=28){
                if(args.measures.size()!=1){Say(Tr(L"Select one input",L"請選取單一輸入欄位"));return;}
                if(Sel(Methods)==33||Sel(Methods)==42)args.probability=param;
                if(Sel(Methods)>=36&&Sel(Methods)<=41){
                    if(Sel(FactorB)<=0||(Sel(Methods)>=39&&Sel(Factor)<=0)){Say(Tr(L"Complete all roles",L"請指定所有欄位"));return;}
                    args.measures.push_back(cols.at(Sel(FactorB)-1).id);
                    if(Sel(Methods)>=39)args.measures.push_back(cols.at(Sel(Factor)-1).id);
                }
            }else if(Sel(Methods)==26){
                if(args.measures.size()!=1){Say(Tr(L"Select one time column",L"請選取單一時間欄位"));return;}
                if(Sel(Factor)>0)args.measures.push_back(cols.at(Sel(Factor)-1).id);
            }else if(Sel(Methods)>=23){
                auto& t=args.terms;
                if(Sel(Factor)>0){
                    t.factor=cols.at(Sel(Factor)-1).id;
                    const auto entered=Utf8(ReadText(W(Reference)));
                    const auto& levels=cols.at(Sel(Factor)-1).categories;
                    if(levels.empty())t.reference=entered;
                    for(const auto& level:levels)if(level.displayName==entered||level.id==entered){
                        if(!t.reference.empty()){Say(Tr(L"Ambiguous reference level",L"參考組名稱不唯一"));return;}
                        t.reference=level.id;
                    }
                    if(t.reference.empty()){Say(Tr(L"Enter a valid reference level",L"請輸入有效的參考組"));return;}
                    t.sumCoding=Sel(Coding)==1;
                }
                t.interaction=(Sel(Terms)&1)!=0;t.quadratic=(Sel(Terms)&2)!=0;
                if(Sel(Methods)==27){
                    if(Sel(EventColumn)<=0){Say(Tr(L"Select an event indicator",L"請選取事件欄位"));return;}
                    t.event=cols.at(Sel(EventColumn)-1).id;
                    t.breslow=Msg(Breslow,BM_GETCHECK)==BST_CHECKED;
                }
                if(Sel(Methods)==25){
                    if(Sel(Offset)>0)t.offset=cols.at(Sel(Offset)-1).id;
                    t.exposure=Msg(Exposure,BM_GETCHECK)==BST_CHECKED;
                }
            }else if(Sel(Methods)==16){
                if(Sel(FactorB)<=0){Say(Tr(L"Select target Y",L"選擇目標 Y"));return;}
                args.measures.insert(args.measures.begin(),cols.at(Sel(FactorB)-1).id);
            }else if(Sel(Methods)==13||(Sel(Methods)>=17&&Sel(Methods)<=19)){
                if(Sel(FactorB)<=0){Say(Tr(L"Select factor B",L"選擇因子 B"));return;}
                args.measures.push_back(cols.at(Sel(FactorB)-1).id);
            }
            spec.method=Statistics::Methods().at(Sel(Methods)).id;
            spec.parameters=args;spec.missing=Statistics::Missing(Sel(Policy));
        }else if(Sel(Methods)>=5){
            Statistics::Descriptive pair;
            for(size_t i=0;i<numeric.size();++i)if(Msg(Measures,LB_GETSEL,i)>0)pair.measures.push_back(field(int(i)));
            if(pair.measures.size()<2||pair.measures.size()>32){
                Say(Tr(L"Select 2–32 measures",L"請選擇 2–32 個數值變數"));return;
            }
            spec.method=Statistics::Methods().at(Sel(Methods)).id;
            pair.tail=unsigned(Sel(Side));pair.listwise=Sel(Policy)==2;
            spec.algorithmVersion=2;
            spec.parameters=pair;spec.missing=Sel(Policy)==0?Statistics::Missing::Fail:Statistics::Missing::Exclude;
        }else if(Sel(Methods)>=2){
            if(Msg(Measures,LB_GETSELCOUNT)!=1){Say(Tr(L"Select exactly one numeric variable",L"請只選擇一個數值變數"));return;}
            Statistics::InferenceParameters test;
            for(size_t i=0;i<numeric.size();++i)if(Msg(Measures,LB_GETSEL,i)>0)test.column=field(int(i));
            test.nullValue=param;test.tail=unsigned(Sel(Side));
            if(Sel(Methods)==2){
                GetWindowTextW(W(Sigma),buf,128);
                test.knownSigma=wcstod(buf,&tail);
                if(tail==buf||*tail||!std::isfinite(test.knownSigma)||test.knownSigma<=0){
                    Say(Tr(L"Enter known population SD > 0",L"請輸入正的已知母體標準差"));return;
                }
            }
            spec.method=Statistics::Methods().at(Sel(Methods)).id;
            spec.parameters=test;spec.missing=Statistics::Missing(Sel(Policy));
        }else{
            if(!Msg(Closed,BM_GETCHECK) || Sel(Age)<0 || Sel(Width)<0 || Sel(Value)<0){Say(L"Check intervals and confirm closure");return;}
            spec.method="life";Statistics::Life l;l.closed=true;l.basis=Statistics::Basis(Sel(Basis));
            l.age=field(Sel(Age));l.value=field(Sel(Value));l.radix=Sel(Basis)==1?100000:param;
            (Msg(End,BM_GETCHECK)?l.end:l.width)=field(Sel(Width));l.uniform=Sel(Ax)==0;
            if(!l.uniform)l.ax=field(Sel(Ax)-1);
            spec.parameters=l;
        }
        pending=spec.id;job=Statistics::Submit(spec,*registry.Capture(source->id));
        if(!job){Say(L"AREM budget refused");return;}
        Say(L"Computing…");SetTimer(h,1,100,nullptr);Layout();
    }
    void ChoosePcaOutput(bool visualize){
        if(job||!output.Ok()||epoch!=live->Revision())return;
        auto menu=CreatePopupMenu();
        if(!menu)return;
        AppendMenuW(menu,MF_STRING,1,Tr(L"Scores · retained rows",L"得分 · 有效樣本"));
        AppendMenuW(menu,MF_STRING,2,Tr(L"Loadings · variable IDs",L"載荷 · 原始變數識別碼"));
        AppendMenuW(menu,MF_STRING,3,Tr(L"Reconstruct · retained PCs",L"以保留的主成分重建"));
        AppendMenuW(menu,MF_STRING,4,Tr(L"Spectrum · eigenvalues and ratios",L"特徵值與解釋比例"));
        RECT rect{};GetWindowRect(W(visualize?Bind:DuplicateResult),&rect);
        auto id=output.provenance.id;
        auto before=epoch;
        int choice=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,rect.left,rect.bottom,0,h,nullptr);
        DestroyMenu(menu);
        if(!choice||job||id!=output.provenance.id||before!=live->Revision())return;
        if(choice==4){if(visualize)bind(id);else Commit(DuplicateResult);return;}
        auto* record=registry.Resolve({id});
        auto* source=registry.Resolve(output.provenance.source);
        if(!record||!source||source->revision!=output.provenance.revision){
            Say(Tr(L"Source changed. Recompute before export.",L"來源已變更，請先重新計算。"));return;
        }
        destination=NextId(registry);
        auto kind=Statistics::PcaOutput(choice-1);
        job=Statistics::SubmitPcaDataset(*record,kind,destination);
        if(!job){Say(Tr(L"Insufficient background budget",L"背景資源不足"));return;}
        exporting=kind;exportEpoch=epoch;pending=id;bindExport=visualize;
        SetTimer(h,1,100,nullptr);Layout();
    }
    void Commit(int action,std::shared_ptr<const Statistics::Result> result={}){
        if(epoch!=live->Revision()){Refresh();Say(L"Document changed · discarded");return;}
        if(!live->BeginTransaction("Statistics").Succeeded())return;
        auto prepared=live->PrepareTransaction([&](auto& candidate,std::wstring& error){
            auto& reg=candidate.datasets;DatasetRegistryResult status;
            if(result&&exporting){
                const auto* src=reg.Resolve(result->provenance.source);
                if(!src||src->revision!=result->provenance.revision||result->table.sourceId!=destination.value||
                   !reg.Resolve({pending})||reg.Resolve(destination)){error=L"Stale PCA output";return false;}
                auto title=*exporting==Statistics::PcaOutput::Scores?Tr(L"PCA scores",L"主成分得分"):
                    *exporting==Statistics::PcaOutput::Loadings?Tr(L"PCA loadings",L"主成分載荷"):
                    Tr(L"PCA reconstruction",L"主成分重建");
                status=reg.Create({destination,DatasetManagerPresentation::UniqueDisplayName(reg,title),1,result->table,{}});
            }else if(result){
                status=Statistics::Publish(reg,*result,epoch);
                if(status.Succeeded() && candidate.datasetBindings.mainChart && candidate.singleChartDataset){
                    auto bound=reg.Resolve(*candidate.datasetBindings.mainChart);
                    if(!bound){error=L"Missing chart binding";return false;}
                    candidate.singleChartDataset->dataset=bound->dataset;
                }
            }
            else if(action==Remove)status=reg.Remove({output.provenance.id});
            else status=reg.Duplicate({output.provenance.id},NextId(reg),L"Independent copy");
            error=Wide(status.diagnostic);return status.Succeeded();
        });
        if(!prepared.Succeeded()){live->CancelTransaction();Say(prepared.error);return;}
        auto done=live->CommitTransaction();if(!done.Succeeded()){Say(done.error);return;}
        changed();Refresh(result?result->provenance.id:"");
        if(exporting&&bindExport)bind(destination.value);
    }
    void Poll(){
        if(!job)return;
        auto result=job->completed.load();
        if(!result){Say(L"AREM · "+std::to_wstring(job->progress.load())+L"%");return;}
        KillTimer(h,1);auto previous=std::move(job);Layout();
        if(exporting){
            if(result->cancelled||previous->stop.stop_requested())Say(Tr(L"Cancelled",L"已取消"));
            else if(!result->Ok())Say(Wide(result->error));
            else if(exportEpoch!=live->Revision()||result->provenance.id!=pending)Say(L"Stale output discarded");
            else Commit(DuplicateResult,result);
            exporting.reset();return;
        }
        if(result->cancelled || previous->stop.stop_requested())Say(Tr(L"Cancelled · prior result kept",L"已取消，保留先前結果"));
        else if(!result->Ok())Say(Wide(result->error));
        else if(!previous->CanPublish(*result,pending,registry,live->Revision()))Say(L"Stale result discarded");
        else Commit(Start,result);
    }
    void Clipboard(){
        auto& d=output.table;std::wstring s;
        for(auto& c:d.columns)s+=Wide(c.displayName)+L"\t";
        for(auto& row:d.rows){
            s+=L"\r\n";
            for(size_t j=0;j<d.columns.size();++j)s+=Wide(FormatDatasetCell(d.columns[j],row.cells[j]))+L"\t";
            if(s.size()>4000000){Say(L"Use Data export for large results");return;}
        }
        if(!OpenClipboard(h))return;
        auto bytes=(s.size()+1)*sizeof(wchar_t);auto block=GlobalAlloc(GMEM_MOVEABLE,bytes);
        if(auto ptr=GlobalLock(block)){
            memcpy(ptr,s.c_str(),bytes);GlobalUnlock(block);
            if(EmptyClipboard() && SetClipboardData(CF_UNICODETEXT,block))block=nullptr;
        }
        if(block)GlobalFree(block);CloseClipboard();
    }
};
LRESULT CALLBACK Proc(HWND h,UINT m,WPARAM w,LPARAM l){
    auto p=reinterpret_cast<Pane*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if(m==WM_NCCREATE){
        p=static_cast<Pane*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        SetWindowLongPtrW(h,GWLP_USERDATA,LONG_PTR(p));p->h=h;
    }
    if(!p)return DefWindowProcW(h,m,w,l);
    switch(m){
    case WM_CREATE:p->Init();p->Refresh();return 0;
    case WM_APP+93:p->Refresh();return 0;
    case WM_SIZE:p->Layout();return 0;
    case WM_TIMER:p->Poll();return 0;
    case WM_COMMAND:{
        int id=LOWORD(w);
        if(id==PlanRun&&!HIWORD(w)){p->CalculatePlan();return 0;}
        if(id>=PlanFirst&&id<PlanFirst+6&&HIWORD(w)==EN_CHANGE&&p->Planning())
            SetWindowTextW(p->W(PlanText),Tr(L"Parameters changed. Calculate again.",L"參數已變更，請重新計算。"));
        if(HIWORD(w)==CBN_SELCHANGE){
            if(id==PlanType||id==PlanSide){
                if(id==PlanType)SetWindowTextW(p->W(PlanFirst+1),p->Sel(PlanType)>=3?L"0.3":L"1");
                p->Layout();p->CalculatePlan();return 0;
            }
            if(id==Methods&&p->Planning()){p->Layout();p->CalculatePlan();return 0;}
            if(id==Sources)p->Fields();
            if(id==Methods){
                int before=p->Sel(Policy);
                p->Msg(Policy,CB_RESETCONTENT);
                p->Add(Policy,Tr(L"Reject missing",L"拒絕缺失值"));
                if(p->Sel(Methods)>=5 && p->Sel(Methods)<=7){
                    p->Add(Policy,Tr(L"Pairwise deletion",L"成對排除"));
                    p->Add(Policy,Tr(L"Listwise deletion",L"整列排除"));
                }else p->Add(Policy,Tr(L"Exclude missing",L"排除缺失值"));
                p->Msg(Policy,CB_SETCURSEL,before==2&&p->Msg(Policy,CB_GETCOUNT)<3?1:before);
            }
            if(id==Views){
                int selected=ListView_GetNextItem(p->W(Table),-1,LVNI_SELECTED);
                if(selected>=0&&IsWindowVisible(p->W(Table)))p->focusRow=size_t(selected);
                if(p->Sel(Views)==0&&p->focusRow<p->output.table.rows.size()){
                    ListView_SetItemState(p->W(Table),-1,0,LVIS_SELECTED);
                    ListView_SetItemState(p->W(Table),int(p->focusRow),LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
                    ListView_EnsureVisible(p->W(Table),int(p->focusRow),FALSE);
                }
                InvalidateRect(p->W(Plot),nullptr,FALSE);
            }
            if(id==Methods)SetWindowTextW(p->W(Probability),p->ClusterSelected()?L"2":p->PcaSelected()?L"0":p->Sel(Methods)==1?L"100000":
                p->Sel(Methods)==2?L"0":p->Sel(Methods)==4?L"1":L"0.5");
            p->Layout();
        }
        if(id==Plot && HIWORD(w)==STN_CLICKED && p->Sel(Views)>=2){
            POINT pt{};if(p->click)pt=*p->click;else{GetCursorPos(&pt);ScreenToClient(p->W(Plot),&pt);}
            if(p->output.outputs.contains("correlation"))p->Heat(nullptr,pt);else p->ResultPlot(nullptr,pt);
        }
        if(id==History && HIWORD(w)==LBN_SELCHANGE)p->Display();
        if(!HIWORD(w)){
            if(id==Forecast){
                std::wstring input=ReadText(p->W(Query));
                if(p->output.outputs.contains("thresholds")){
                    if(input.empty())p->threshold.reset();
                    else {
                        wchar_t* end=nullptr;
                        auto cut=wcstod(input.c_str(),&end);
                        if(*end||!std::isfinite(cut)){p->Say(Tr(L"Invalid threshold",L"門檻無效"));return 0;}
                        p->threshold=cut;
                    }
                    InvalidateRect(p->W(Plot),nullptr,FALSE);return 0;
                }
                if(p->output.provenance.method=="describe"&&p->Mode()==Pane::Presentation::ECDF){
                    wchar_t* end=nullptr;
                    double x=wcstod(input.c_str(),&end);
                    if(end==input.c_str()||*end||!std::isfinite(x)||p->focusRow>=p->output.table.rows.size()){
                        p->Say(Tr(L"Enter a finite x",L"請輸入有限數值"));return 0;
                    }
                    auto key="ordered."+std::to_string(p->output.table.rows[p->focusRow].stableId);
                    auto it=p->output.outputs.find(key);
                    if(it==p->output.outputs.end()){p->Say(Tr(L"No ordered sample",L"無可查詢的排序樣本"));return 0;}
                    const auto& a=std::get<Statistics::Matrix>(it->second);
                    if(!a.rows||a.columns!=3)return 0;
                    size_t lo=0,hi=a.rows;
                    while(lo<hi){size_t m=(lo+hi)/2;if(a.values[3*m]<=x)lo=m+1;else hi=m;}
                    wchar_t msg[192]{};
                    swprintf_s(msg,L"F(%.17g) = %.15g   (%zu/%zu)   r%llu",x,double(lo)/a.rows,lo,a.rows,(unsigned long long)p->output.provenance.revision);
                    p->Say(msg);return 0;
                }
                if(p->output.provenance.method=="describe"){
                    auto& data=p->output.table;
                    for(size_t step=1;step<=data.rows.size();++step){
                        auto j=(p->focusRow+step)%data.rows.size();
                        auto& row=data.rows[j];
                        auto match=data.columns.size()==2?Wide(FormatDatasetCell(data.columns[0],row.cells[0])):p->TermLabel(row.cells[0].textValue);
                        if(data.columns.size()==21)match+=L" "+Wide(FormatDatasetCell(data.columns[1],row.cells[1]));
                        if(match.find(input)!=std::wstring::npos){
                            p->focusRow=j;InvalidateRect(p->W(Plot),nullptr,FALSE);return 0;
                        }
                    }
                    p->Say(Tr(L"No match",L"沒有符合的項目"));return 0;
                }
                bool raw=input.starts_with(L"raw:");
                std::string level;
                if(raw){
                    input.erase(0,4);
                    if(auto sep=input.find(L'|');sep!=std::wstring::npos){
                        auto key=input.substr(sep+1);
                        if(key.empty()){p->Say(Tr(L"Missing level",L"缺少類別"));return 0;}
                        level=Utf8(key);input.resize(sep);
                    }
                    if(input.find_first_not_of(L" \t")==std::wstring::npos)input.clear();
                }
                std::wistringstream stream(input);std::vector<double> values;
                bool valid=input.empty()?raw:input.back()!=L',';
                for(std::wstring token;std::getline(stream,token,L',');){
                    std::wistringstream part(token);
                    double x;
                    if(!(part>>x)||!std::isfinite(x)||!(part>>std::ws).eof()){valid=false;break;}
                    values.push_back(x);
                }
                if(p->output.provenance.method=="model.cox"){
                    if(valid&&!raw&&values.size()>1){
                        double time=values.front();values.erase(values.begin());
                        if(auto s=Statistics::CoxSurvival(p->output,time,values)){
                            p->profile=std::move(values);
                            InvalidateRect(p->W(Plot),nullptr,FALSE);
                            wchar_t msg[128];swprintf_s(msg,L"S(%.7g) = %.9g",time,*s);p->Say(msg);return 0;
                        }
                    }
                    p->Say(Tr(L"Check time and design coordinates",L"請檢查時間及設計值"));return 0;
                }
                if(p->output.provenance.method=="survival.km"){
                    std::wstring msg;
                    if(valid&&!raw&&values.size()==1)
                        for(auto& [name,n]:Statistics::AtRisk(p->output,values.front()))
                            msg+=Wide(name)+L" = "+std::to_wstring(n)+L"   ";
                    p->Say(msg.empty()?Tr(L"Enter one nonnegative time",L"請輸入一個非負時間"):msg);return 0;
                }
                auto prediction=raw?Statistics::PredictCase(p->output,values,level):Statistics::Predict(p->output,values);
                if(!prediction||!valid)
                    p->Say(Tr(L"Check design values and residual variation",L"請確認設計值和殘差變異"));
                else{
                    wchar_t msg[320];
                    swprintf_s(msg,Tr(L"Fit %.7g   Mean 95%% CI [%.7g, %.7g]   Individual 95%% PI [%.7g, %.7g]",
                        L"預測 %.7g   平均反應 95%% 信賴區間 [%.7g, %.7g]   個別 95%% 預測區間 [%.7g, %.7g]"),
                        prediction->estimate,prediction->meanLower,prediction->meanUpper,
                        prediction->individualLower,prediction->individualUpper);
                    p->Say(msg);
                }
            }
            if(id==Recompute)p->Recalculate();if(id==Start)p->RunNow();
            if(id==Stop && p->job)p->job->Cancel();
            if((id==Bind||id==DuplicateResult)&&p->output.provenance.method.starts_with("pca.")){
                p->ChoosePcaOutput(id==Bind);return 0;
            }
            if(id==Bind && p->output.Ok())p->bind(p->output.provenance.id);
            if(id==CopyResult){
                if(p->Sel(Views)>=2)p->ExportPlot();
                else p->Clipboard();
            }
            if(id==DuplicateResult)p->Commit(id);
            if(id==Remove && p->Sel(History)>=0 && MessageBoxW(h,Tr(L"Delete analysis?",L"刪除分析？"),L"Basic_S",MB_YESNO)==IDYES)p->Commit(id);
        }
        return 0;}
    case WM_NOTIFY:{
        auto info=reinterpret_cast<NMLVDISPINFOW*>(l);
        if(info->hdr.code==LVN_GETDISPINFOW){
            auto& item=info->item;const auto& d=p->output.table;
            if((item.mask&LVIF_TEXT) && size_t(item.iItem)<d.rows.size() && size_t(item.iSubItem)<d.columns.size()){
                auto text=Wide(FormatDatasetCell(d.columns[item.iSubItem],d.rows[item.iItem].cells[item.iSubItem]));
                const auto& cell=d.rows[item.iItem].cells[item.iSubItem];
                if(d.columns[item.iSubItem].id=="term"||d.columns[item.iSubItem].id=="measure")text=p->TermLabel(cell.textValue);
                if(d.columns[item.iSubItem].valueType==DatasetValueType::Numeric && cell.HasFiniteValue() &&
                   (text.size()>12 || (cell.value!=0 && std::abs(cell.value)<1e-4))){
                    wchar_t shown[48];swprintf_s(shown,L"%.6g",cell.value);text=shown;
                }
                lstrcpynW(item.pszText,text.c_str(),item.cchTextMax);
            }
        }
        return 0;}
    case WM_DRAWITEM:{
        auto& draw=*reinterpret_cast<DRAWITEMSTRUCT*>(l);auto dc=draw.hDC;auto r=draw.rcItem;
        SetDCBrushColor(dc,Current::Panel);FillRect(dc,&r,HBRUSH(GetStockObject(DC_BRUSH)));
        if(p->Sel(Views)>=2){
            if(p->output.outputs.contains("correlation"))p->Heat(dc,{});else p->ResultPlot(dc,{});
            return TRUE;
        }
        const auto& rows=p->output.table.rows;
        if(rows.size()<2 || p->output.table.columns.size()!=11)return TRUE;
        auto saved=SaveDC(dc);SetTextColor(dc,Current::Text);SetBkMode(dc,TRANSPARENT);
        TextOutW(dc,10,2,L"age / lx",8);SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,Current::Accent);
        double first=rows[0].cells[0].value,last=rows[rows.size()-1].cells[0].value,base=rows[0].cells[3].value;
        if(last>first && base>0)for(size_t i=0;i<rows.size();++i){
            auto& c=rows[i].cells;int x=12+int((c[0].value-first)/(last-first)*(r.right-24));
            int y=r.bottom-12-int(c[3].value/base*(r.bottom-68));
            if(i)LineTo(dc,x,y);else MoveToEx(dc,x,y,nullptr);
            if(rows.size()<=size_t(r.right/110) && r.bottom>=85){
                auto text=Wide(FormatDatasetCell(p->output.table.columns[0],c[0]))+L" / "+Wide(FormatDatasetCell(p->output.table.columns[3],c[3]));
                RECT bounds{std::clamp(x-45,0,std::max(0,int(r.right)-100)),y-20,0,y};
                bounds.right=bounds.left+100;
                DrawTextW(dc,text.c_str(),-1,&bounds,DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
                Ellipse(dc,x-3,y-3,x+3,y+3);
            }
        }
        RestoreDC(dc,saved);return TRUE;}
    case WM_CTLCOLORLISTBOX:case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:{
        HDC dc=HDC(w);SetTextColor(dc,Current::Text);SetBkColor(dc,Current::Panel);SetDCBrushColor(dc,Current::Panel);
        return LRESULT(GetStockObject(DC_BRUSH));}
    case WM_ERASEBKGND:{
        RECT r{};GetClientRect(h,&r);SetDCBrushColor(HDC(w),Current::Background);
        FillRect(HDC(w),&r,HBRUSH(GetStockObject(DC_BRUSH)));return 1;}
    case WM_NCDESTROY:
        if(p->job)p->job->Cancel();
        SetWindowLongPtrW(h,GWLP_USERDATA,0);if(p->owned)delete p;break;
    }
    return DefWindowProcW(h,m,w,l);
}
}
bool SelectStatisticsSource(HWND window,const std::string& id,std::uint64_t revision){
    if(!window)return false;
    auto p=reinterpret_cast<Study::Pane*>(GetWindowLongPtrW(window,GWLP_USERDATA));
    if(!p||p->job)return false;
    p->Refresh();
    for(size_t i=0;i<p->sources.size();++i){
        if(p->sources[i].value!=id)continue;
        auto record=p->registry.Resolve(p->sources[i]);
        if(!record||record->revision!=revision)return false;
        p->Msg(Study::Sources,CB_SETCURSEL,i);
        p->Msg(Study::History,LB_SETCURSEL,-1);
        p->Fields();p->Display();p->Layout();
        p->Say(record->displayName+L" · "+std::to_wstring(record->dataset.rows.size())+
            Tr(L" source rows · Select variables",L" 筆來源資料 · 請選擇變數"));
        return p->Source()==record;
    }
    return false;
}
HWND CreateStatisticsWorkspace(HWND owner,Application::LiveDocumentController& live,
    std::function<void()> changed,std::function<void(std::string)> bind)
{
    WNDCLASSW wc{};wc.lpfnWndProc=Study::Proc;wc.hInstance=GetModuleHandleW(nullptr);
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));wc.lpszClassName=L"BasicSStatistics";
    RegisterClassW(&wc);auto pane=std::make_unique<Study::Pane>();pane->live=&live;
    pane->changed=std::move(changed);pane->bind=std::move(bind);
    auto window=CreateWindowExW(WS_EX_CONTROLPARENT,wc.lpszClassName,L"Statistics",
        WS_CHILD|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,0,0,1,1,owner,nullptr,wc.hInstance,pane.get());
    if(window){pane->owned=true;pane.release();}return window;
}
