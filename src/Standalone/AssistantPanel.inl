// SPDX-License-Identifier: GPL-3.0-only
// Included in the standalone shell. No browser, HTTP or credential store in mock mode.
namespace AssistantPane {
namespace A=Application::Assistant;
namespace Skin=Workflow::WorkspaceUI::Current;
namespace NativeUI=Workflow::WorkspaceUI::Native;
HWND host{},prior{};
std::array<HWND,39> ui{};
int tab{},widthDip=382,dragWidth{};
bool automatic=false,changing=false;
int maxDip=700;
bool updating=false,dragging=false,ready=false;
A::Review gate;
A::Conversation conversation;
std::string contextId;
std::uint64_t contextRevision{},contextDocument{};
void clearContext(){
    conversation.turns.clear();contextId.clear();contextRevision=contextDocument=0;
}

std::optional<A::Outline> mapReview;
A::Draft plan;
std::vector<std::string> keys;
std::wstring message;
bool zh(){return GetUILanguage()==UILanguage::TraditionalChinese;}
const wchar_t* tr(const wchar_t* z,const wchar_t* e){return zh()?z:e;}
auto record(){
    auto& reg=g_app.session.Datasets();
    auto id=reg.ActiveId();
    return id?reg.Resolve(*id):nullptr;
}
std::wstring wide(const std::string& v){
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,v.data(),int(v.size()),nullptr,0);
    std::wstring s(n,L' ');if(n)MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,v.data(),int(v.size()),s.data(),n);
    for(auto& c:s)if(c<32||c==0x202e)c=L' ';
    return s;
}
struct Estimate {
    A::Draft draft;
    std::stop_source stop;
    std::atomic<bool> done=false;
    ScientificData::NLS::Fit fit;
    ScientificData::NLS::Vec x,y,u,v;
    ScientificData::NLS::Matrix grid;
    std::string notes;
    bool resampling{};
    int observation=-1;
    std::optional<POINT> pickObservation;
    std::atomic<int> progress{};
    std::string error;
};
std::shared_ptr<Estimate> job;
std::shared_ptr<Estimate> studied;
int view=0,col=8,row=8;
bool assumptions=false;
void showText();
#include "InferencePlot.inl"
#include "AssistantConnection.inl"
void reset(){
    if(job){job->stop.request_stop();job.reset();KillTimer(panel,2);}
    view=0;studied.reset();ready=false;gate.cancel();mapReview.reset();
}
void place(){
    if(!panel||!ui[38])return;
    RECT r{};GetClientRect(panel,&r);
    const int dpi=GetDpiForWindow(panel);
    auto px=[&](int v){return MulDiv(v,dpi,96);};
    const int left=px(16),w=(std::max)(100,int(r.right)-left-px(12)),gap=px(6),h=px(32);
    const int half=(w-gap)/2,third=(w-2*gap)/3;
    auto batch=BeginDeferWindowPos(int(ui.size()));
    auto set=[&](int i,int x,int y,int a,int b,bool show=true){
        UINT flags=SWP_NOACTIVATE|SWP_NOZORDER|(show?SWP_SHOWWINDOW:SWP_HIDEWINDOW);
        if(batch)batch=DeferWindowPos(batch,ui[i],nullptr,x,y,a,(std::max)(1,b),flags);
        else SetWindowPos(ui[i],nullptr,x,y,a,(std::max)(1,b),flags);
    };
    int y=px(10);
    set(0,left,y,w-px(122),h);
    set(1,left+w-px(116),y,px(78),h);
    set(2,left+w-h,y,h,h);
    y+=h+gap;
    for(int i=0;i<3;i++)set(3+i,left+i*(third+gap),y,third,h);
    y+=h+2*gap;
    set(6,left,y,w,px(24));y+=px(27);
    const int bottom=int(r.bottom)-h-px(14);
    set(7,left,y,w,px(92),tab==0);
    set(8,left,y+px(99),half,h,tab==0);
    set(9,left+half+gap,y+px(99),half,h,tab==0);
    set(10,left,y,w,px(220),tab==1);
    set(11,left,y+px(40),px(32),h,tab==1);
    set(12,left+px(32),y+px(40),w-px(32),px(210),tab==1);
    set(13,left,y+px(78),px(32),h,tab==1);
    set(14,left+px(32),y+px(78),w-px(32),px(210),tab==1);
    int info=y+(tab==0?px(143):tab==1?px(118):0);
    bool estimate=tab==1&&A::previewFit(plan.kind);
    set(20,left,info,w,h,estimate);
    set(21,left,info+h+gap,w,h,estimate);
    if(estimate)info+=2*(h+gap);
    const bool space=studied&&estimate&&!job;
    if(space){
        set(22,left,info,third,h);set(23,left+third+gap,info,third,h);set(24,left+2*(third+gap),info,third,h);
        info+=h+gap;
    }else for(int i=22;i<=24;++i)set(i,0,0,1,1,false);
    bool chart=space&&view;
    set(25,left,info,w,bottom-2*(h+gap)-info,chart);
    set(26,left,bottom-gap-h,half,h,chart);
    set(27,left+gap+half,bottom-gap-h,half,h,chart);
    bool sims=space&&!chart&&assumptions&&studied->x.size()<=10000&&!studied->fit.covariance.empty();
    set(28,left,bottom-h-gap,half,h,sims);set(29,left+half+gap,bottom-h-gap,half,h,sims);
    if(tab!=2||!settingsPage)set(15,left,info,w,bottom-gap-info-(sims?h+gap:0),!chart);
    set(16,left,bottom,w,h,tab==1);
    set(17,left,bottom,half,h,tab==0);
    set(18,left+half+gap,bottom,half,h,tab==0);
    bool cloud=tab==2&&settingsPage;
    set(19,left,bottom,half,h,tab==2&&!cloud);
    set(30,left+half+gap,bottom,half,h,tab==2);
    for(int i=31;i<=34;++i)set(i,left+((i-31)%2)*(half+gap),info+((i-31)/2)*(h+gap),half,h,cloud);
    set(36,left,info+2*(h+gap),w,px(170),cloud);
    set(35,left,bottom,half,h,cloud);
    set(37,left,bottom-gap-h,half,h,cloud);
    set(38,left+half+gap,bottom-gap-h,half,h,cloud);
    if(cloud)set(15,left,info+3*(h+gap),w,bottom-info-4*(h+gap)-gap);
    if(batch)EndDeferWindowPos(batch);
    InvalidateRect(panel,nullptr,FALSE);
}
void showText(){
    if(!ui[38])return;
    updating=true;
    static bool language=zh();
    if(language!=zh()){
        language=zh();
        SendMessageW(ui[10],CB_RESETCONTENT,0,0);
        for(auto& spec:A::registry)if(spec.kind!=A::Kind::Map)SendMessageW(ui[10],CB_ADDSTRING,0,(LPARAM)(zh()?spec.zh:spec.en));
        SendMessageW(ui[10],CB_SETCURSEL,int(plan.kind),0);
        for(int i:{12,14}){
            auto selected=SendMessageW(ui[i],CB_GETCURSEL,0,0);
            SendMessageW(ui[i],CB_DELETESTRING,0,0);
            SendMessageW(ui[i],CB_INSERTSTRING,0,(LPARAM)tr(L"請指定數值欄位",L"Select numeric field"));
            SendMessageW(ui[i],CB_SETCURSEL,selected,0);
        }
        if(host)SetWindowTextW(host,tr(L"研究助手",L"Research assistant"));
    }
    auto label=[](int i,const wchar_t* t){SetWindowTextW(ui[i],t);};
    label(0,tr(L"本機研究工具",L"Local research tools"));label(1,host?tr(L"停靠",L"Dock"):tr(L"分離",L"Float"));
    label(2,L"×");label(3,tr(L"對話",L"Chat"));label(4,tr(L"操作計畫",L"Actions"));label(5,tr(L"研究",L"Research"));
    label(6,tr(L"本機規則助手 · 無網路傳輸",L"Local rules · no transmission"));
    label(8,tr(L"清除對話",L"Clear"));label(9,tr(L"產生建議",L"Suggest"));
    label(11,L"X");label(13,L"Y");
    const bool estimate=A::previewFit(plan.kind);
    label(21,assumptions?tr(L"✓ 假設獨立等變異常態誤差",L"✓ Assume IID normal errors"):tr(L"不估計區間 · 設定誤差假設",L"No CI · set error assumption"));
    SendMessageW(ui[20],EM_SETCUEBANNER,TRUE,(LPARAM)tr(L"初值以空格分隔",L"Space-separated initial values"));
    label(16,job?tr(L"取消計算",L"Cancel fit"):estimate&&ready?tr(L"確認配適預覽",L"Confirm fit preview"):ready?tr(L"確認加入工作流",L"Confirm add to workflow"):tr(L"檢查計畫",L"Review plan"));
    label(17,tr(L"資料與隱私",L"Data & privacy"));label(18,tr(L"編輯計畫",L"Edit plan"));label(19,mapReview?tr(L"確認新增心智圖頁",L"Confirm new mind map page"):tr(L"預覽心智圖草稿",L"Preview mind map outline"));
    SendMessageW(ui[7],EM_SETCUEBANNER,TRUE,(LPARAM)tr(L"例如：比較線性與指數模型",L"Try: compare linear and exponential"));
    auto* spec=A::lookup(plan.kind);
    std::wstring body;
    if(tab==2){
        body=tr(L"外傳內容：無 · 未連接 ChatGPT\r\n問題、欄位與結果僅留在本機。\r\n",L"Outgoing data: none · ChatGPT disconnected\r\nQuestions, fields and results stay local.\r\n");
        if(mapReview){
            body+=L"\r\n"+mapReview->question+L"\r\n";
            for(auto& branch:mapReview->branches())body+=L"• "+branch+L"\r\n";
            body+=tr(L"\r\n新增獨立頁，不會覆蓋既有節點。",L"\r\nAdds a separate page. Existing nodes remain.");
        }else{
            if(auto* rec=record()){
                body+=L"\r\n"+wide(rec->id.value)+L" · v"+std::to_wstring(rec->revision)+L" · "+std::to_wstring(rec->dataset.rows.size())+tr(L" 列",L" rows");
                size_t shown=0;
                for(auto& col:rec->dataset.columns){
                    if(shown++>=12){body+=L"\r\n…";break;}
                    body+=L"\r\n"+wide(col.displayName.substr(0,128))+L"  "+(col.valueType==DataModel::DatasetValueType::Numeric?tr(L"數值",L"numeric"):tr(L"非數值",L"non-numeric"));
                    if(col.unit)body+=L" ["+wide(col.unit->substr(0,40))+L"]";
                }
            }
            body+=L"\r\n\r\n"+(message.empty()?tr(L"以對話框中的問題整理假設、方法、證據與限制。僅建立草稿，不搜尋文獻。",L"Use your question to organize hypotheses, methods, evidence and limits. Draft only. No literature search."):message);
        }
    }else{
        if(tab==0&&!conversation.turns.empty()){
            auto source=record();
            if(!contextId.empty())body+=wide(contextId)+L" · v"+std::to_wstring(contextRevision)+L"\r\n";
            if(contextDocument!=g_app.liveDocument.Revision()||(source?source->id.value!=contextId||source->revision!=contextRevision:!contextId.empty()))
                body+=tr(L"來源已更新。請重新提問。",L"Source changed. Ask again.");
            else for(auto it=conversation.turns.rbegin();it!=conversation.turns.rend();++it){
                auto* action=A::lookup(it->intent);
                body+=it->question+L"\r\n"+(zh()?action->info:action->details)+L"\r\n\r\n";
            }
        }
        if(tab==1&&!plan.source.empty())body=L"ID  "+wide(plan.source)+L"  ·  v"+std::to_wstring(plan.revision)+L"\r\n";
        if(spec&&(tab!=0||conversation.turns.empty()))body+=std::wstring(zh()?spec->zh:spec->en)+L"\r\n"+(zh()?spec->info:spec->details);
        if(ready&&estimate)body+=L"\r\n"+message+tr(L" 列 · 原尺度，無權重。只預覽，不改資料。",L" rows · Original scale, unweighted preview only.");
        else if(ready)body+=L"\r\n\r\n"+message+tr(L" 列 · 確認後加入整份資料固定快照與節點，可復原。",L" rows · Adds a snapshot of all columns and a node. Undo available.");
        else if(!message.empty())body+=L"\r\n\r\n"+message;
    }
    label(22,view?tr(L"摘要",L"Report"):tr(L"2D 格點",L"2D grid"));
    label(23,tr(L"3D 曲面",L"3D mesh"));label(24,tr(L"擬合 / 殘差",L"Fit / residual"));
    label(26,tr(L"回到配適值",L"Fitted point"));label(27,tr(L"回填初值",L"Use as start"));
    label(28,L"Bootstrap × 200");label(29,L"Monte Carlo × 200");
    label(30,settingsPage?tr(L"返回研究",L"Back"):L"ChatGPT…");
    label(31,tr(L"登入",L"Sign in"));label(32,tr(L"方案授權",L"Plan access"));
    label(33,tr(L"讀取模型",L"Fetch models"));label(34,tr(L"測試訊息",L"Test message"));
    label(35,tr(L"登出",L"Sign out"));label(37,tr(L"取消",L"Cancel"));label(38,tr(L"確認",L"Confirm"));
    if(tab==2&&settingsPage){
        label(6,L"ChatGPT · OpenAI");body=connectionText();
        for(int i=31;i<=36;++i)EnableWindow(ui[i],permittedAction(i)&&!connection&&!pendingAction&&(i!=34||!account.models.empty()));
        EnableWindow(ui[37],bool(connection)||pendingAction);EnableWindow(ui[38],permittedAction(pendingAction)&&pendingAction!=0);
    }
    label(15,body.c_str());
    for(int i:{12,14,16})EnableWindow(ui[i],spec&&spec->executable);
    for(int i=3;i<=5;++i)InvalidateRect(ui[i],nullptr,FALSE);
    updating=false;place();
}
void fill(A::Kind kind){
    updating=true;reset();message.clear();keys.clear();assumptions=false;SetWindowTextW(ui[20],L"");
    plan={};plan.kind=kind;plan.document=g_app.liveDocument.Revision();
    SendMessageW(ui[10],CB_RESETCONTENT,0,0);
    for(auto& spec:A::registry)if(spec.kind!=A::Kind::Map)SendMessageW(ui[10],CB_ADDSTRING,0,(LPARAM)(zh()?spec.zh:spec.en));
    SendMessageW(ui[10],CB_SETCURSEL,int(kind),0);
    for(int i:{12,14}){
        SendMessageW(ui[i],CB_RESETCONTENT,0,0);
        SendMessageW(ui[i],CB_ADDSTRING,0,(LPARAM)tr(L"請指定數值欄位",L"Select numeric field"));
        SendMessageW(ui[i],CB_SETCURSEL,0,0);
    }
    if(auto* r=record()){
        plan.source=r->id.value;plan.revision=r->revision;
        for(auto& col:r->dataset.columns)if(col.valueType==DataModel::DatasetValueType::Numeric){
            auto title=wide(col.displayName)+L"  ["+wide(col.id)+L"]";
            keys.push_back(col.id);
            for(int i:{12,14})SendMessageW(ui[i],CB_ADDSTRING,0,(LPARAM)title.c_str());
        }
    }
    updating=false;
}
void hide(){
    cancelCloud();settingsPage=false;
    if(!panel)return;
    reset();message.clear();ShowWindow(host?host:panel,SW_HIDE);
    if(IsWindow(prior)&&IsWindowVisible(prior))SetFocus(prior);else SetFocus(g_app.window);
    layout();
}
void estimate(const Application::DatasetRecord& source,int simulation=0){
    using namespace ScientificData::NLS;
    view=0;studied.reset();auto work=std::make_shared<Estimate>();work->draft=plan;
    auto token=work->stop.get_token();
    work->resampling=simulation!=0;
    auto run=[work,token,simulation,recordCopy=source](std::stop_token shutdown){
        std::stop_callback cancel(shutdown,[&]{work->stop.request_stop();});
        try{
            const auto& draft=work->draft;
            auto& data=recordCopy.dataset;
            auto index=[&](const std::string& id){return size_t(std::find_if(data.columns.begin(),data.columns.end(),
                [&](const auto& col){return col.id==id;})-data.columns.begin());};
            auto ix=index(draft.x),iy=index(draft.y);
            Vec x,y;
            for(const auto& row:data.rows){
                poll(token);
                auto a=DataModel::ExactNumericProjection(row.cells.at(ix)),b=DataModel::ExactNumericProjection(row.cells.at(iy));
                check(a&&b&&(draft.kind!=A::Kind::Michaelis||*a>=0),"Invalid or missing sample");
                x.push_back(*a);y.push_back(*b);
            }
            auto p=draft.initial.size();
            Control settings{draft.initial,Vec(p,-HUGE_VAL),Vec(p,HUGE_VAL),200,1e-7,draft.gaussian};
            if(draft.kind==A::Kind::Peak)settings.lower[2]=std::numeric_limits<double>::min();
            if(draft.kind==A::Kind::Michaelis)settings.lower[0]=settings.lower[1]=std::numeric_limits<double>::min();
            work->fit=solve(x,y,{},models[int(draft.kind)-int(A::Kind::Line)],settings,token);
            if(work->fit.converged&&work->fit.identifiable){
                work->x=std::move(x);work->y=std::move(y);
                try{
                    preparePlot(*work,settings,token);
                    if(simulation){
                        auto runs=simulate(work->x,work->y,models[method(*work)],settings,
                            {simulation==28?Sampling::Residual:Sampling::JointNormal,77,200,
                            draft.source+"@"+std::to_string(draft.revision),std::to_string(int(draft.kind))+"@"+std::to_string(draft.document)},
                            draft.gaussian,work->x.back(),token,[&](size_t n){work->progress=int(n);});
                        std::ostringstream output;
                        output<<(simulation==28?"Residual bootstrap":"Joint normal MC")<<"  seed 77\n"
                              <<runs.parameters.size()<<"/200   failed "<<runs.failures.size()<<"\n";
                        if(runs.failures.empty()){
                            output<<"2.5% / 50% / 97.5%\n";
                            for(size_t j=0;j<=p;++j){
                                Vec a;
                                if(j==p){output<<"Mean @ "<<work->x.back();a=runs.predictions;}
                                else {output<<"p"<<j+1;for(auto& v:runs.parameters)a.push_back(v[j]);}
                                for(double q:runs.quantiles(a))output<<"  "<<q;
                                output<<"\n";
                            }
                        }else output<<runs.failures.front()<<"\nNo empirical interval\n";
                        work->notes=output.str()+work->notes;
                    }
                }catch(const std::invalid_argument& ex){work->notes=ex.what();}
            }
        }catch(const std::exception& e){work->error=e.what();}
        work->done=true;
    };
    if(!SetTimer(panel,2,50,nullptr)||!Application::SharedDataTaskExecutor().Submit(std::move(run),source.dataset.rows.size()*192+65536)){
        KillTimer(panel,2);message=tr(L"資源忙碌，請稍後再試。",L"Busy, try again later.");return;
    }
    job=work;message=tr(L"背景配適中…",L"Fitting…");
}
void collect(){
    if(!job)return;
    if(!job->done){
        if(job->resampling)SetWindowTextW(ui[16],(std::to_wstring(job->progress.load())+tr(L"/200 · 取消",L"/200 · Cancel")).c_str());
        return;
    }
    auto work=std::exchange(job,{});KillTimer(panel,2);
    if(plan!=work->draft||A::validate(plan,record(),g_app.liveDocument.Revision(),true)!=A::Check::Ready)
        message=tr(L"資料已更新，丟棄舊結果。",L"Changed data. Discarded stale fit.");
    else if(!work->error.empty())message=tr(L"請檢查缺失值、範圍與初值。 ",L"Check missing values, domain and start. ")+wide(work->error);
    else{
        const auto& result=work->fit;
        std::wostringstream line;line.precision(8);
        if(result.converged&&result.identifiable){
            line<<tr(L"局部收斂 ",L"Local convergence ")<<L"df="<<result.df<<L"  SSE="<<result.sse
                <<L"\r\nRMSE="<<result.rmse<<L"  MAE="<<result.mae;
            if(!result.lower.empty())line<<tr(L"\r\n局部近似 95% t 區間",L"\r\nApprox. local 95% t intervals");
            for(size_t j=0;j<result.parameters.size();j++){
                line<<L"\r\np"<<j+1<<L" = "<<result.parameters[j];
                if(!result.lower.empty())line<<L" ["<<result.lower[j]<<L", "<<result.upper[j]<<L"]";
            }
        }else line<<tr(L"配適未收斂或參數不可識別。",L"Unconverged or not identifiable.");
        if(!result.diagnostic.empty())line<<L"\r\n"<<wide(result.diagnostic);
        if(!work->grid.empty())line<<tr(L"\r\n等高線 · RMSE 全距的 12.5 / 25 / 50 / 75%。其餘參數固定。",L"\r\nContours · 12.5 / 25 / 50 / 75% of RMSE range. Other parameters fixed.");
        if(!work->notes.empty()){
            std::istringstream lines(work->notes);std::string item;
            while(std::getline(lines,item))line<<L"\r\n"<<wide(item);
        }
        if(!work->grid.empty()){studied=work;col=row=8;}
        message=line.str();
    }
    showText();
}
void submit(){
    if(job){reset();message=tr(L"已取消。",L"Cancelled.");showText();return;}
    auto* r=record();auto rev=g_app.liveDocument.Revision();
    auto field=[](int i){auto n=SendMessageW(ui[i],CB_GETCURSEL,0,0);return n>0&&size_t(n)<=keys.size()?keys[n-1]:std::string{};};
    plan.x=field(12);plan.y=field(14);
    plan.initial.clear();plan.gaussian=false;
    if(A::previewFit(plan.kind)){
        std::wistringstream values(WindowText(ui[20]));values.imbue(std::locale::classic());
        double v;
        while(values>>std::ws&&!values.eof()){
            if(!(values>>v)||plan.initial.size()>=3){plan.initial.clear();break;}
            plan.initial.push_back(v);
        }
        plan.gaussian=assumptions;
    }
    const bool confirm=ready;
    auto code=confirm?gate.confirm(plan,r,rev,true,true):gate.preview(plan,r,rev,true);
    ready=false;
    if(code!=A::Check::Ready){
        if(code==A::Check::Parameters)message=tr(L"請依公式指定正確數量及範圍的初值。",L"Check initial values against formula.");
        else if(code==A::Check::Units)message=tr(L"單位不符，請檢查來源。",L"Incompatible units.");
        else if(code==A::Check::Stale)message=tr(L"資料或專案已變動。請返回對話重新產生建議。",L"Source changed. Return to Chat and suggest again.");
        else if(code==A::Check::Size)message=tr(L"資料量超出此研究節點限制。",L"Dataset outside study limits.");
        else message=tr(L"請指定兩個不同的數值欄位。",L"Choose two different numeric fields.");
    }else if(!confirm){
        ready=true;
        message=std::to_wstring(r->dataset.rows.size());
    }else if(A::previewFit(plan.kind)){estimate(*r);
    }else{
        auto method=plan.kind==A::Kind::Derivative?Standalone::StudyAction::Derivative:
            plan.kind==A::Kind::Integral?Standalone::StudyAction::Integral:
            plan.kind==A::Kind::Agreement?Standalone::StudyAction::Agreement:
            plan.kind==A::Kind::Spectrum?Standalone::StudyAction::Spectrum:
            plan.kind==A::Kind::Compare?Standalone::StudyAction::Compare:
            plan.kind==A::Kind::Grid?Standalone::StudyAction::Grid:Standalone::StudyAction::Fit;
        if(Standalone::AddWorkflowStudy(*r,method,plan.x,plan.y,false)){hide();return;}
        message=tr(L"未加入工作流，請檢查資料欄位及限制。",L"Could not add workflow. Check data and limits.");
    }
    showText();
}
void outline(){
    auto& live=g_app.liveDocument;
    A::Outline draft{WindowText(ui[7]),live.Revision(),zh()};
    auto priorReview=std::exchange(mapReview,std::nullopt);
    message.clear();
    if(!draft.valid())message=tr(L"請先在對話輸入一行研究問題，限 120 字。",L"Enter one question in Chat first (up to 120 characters).");
    else if(!priorReview)mapReview=draft;
    else if(*priorReview!=draft)message=tr(L"問題或版本已變動，請重新預覽。",L"Question or version changed. Review again.");
    else if(Standalone::MindMapIsOpen())message=tr(L"請先完成編輯並關閉心智圖，再重新預覽。",L"Finish editing and close Mind Map before reviewing again.");
    else if(live.BeginTransaction("Local research outline").Succeeded()){
        auto result=live.PrepareTransaction([&](auto& snapshot,std::wstring&){
            if(!snapshot.mindMap)snapshot.mindMap.emplace();
            auto& doc=*snapshot.mindMap;
            auto page=doc.AddPage(tr(L"本機規則草稿",L"Local rules draft"));
            if(!page||!doc.SwitchPage(*page))return false;
            auto root=doc.CreateRoot(draft.question);
            if(!root)return false;
            for(auto& branch:draft.branches())if(!doc.CreateChild(*root,branch))return false;
            doc.ApplyTreeLayout();
            return doc.FitToContent(720,455,82)&&doc.IsValid();
        });
        if(result.Succeeded()&&live.CommitTransaction().Succeeded()){
            MarkDocumentDirty();hide();
            Standalone::ShowMindMapWindow(g_app.window,live);return;
        }
        live.CancelTransaction();message=tr(L"無法建立頁面，請檢查頁數限制。",L"Could not create page. Check page capacity.");
    }else message=tr(L"專案忙碌中，請稍後再試。",L"Project busy. Try again later.");
    showText();
}
void clearDocument(){
    if(!panel)return;
    clearContext();tab=0;SetWindowTextW(ui[7],L"");fill(A::Kind::Help);plan={};keys.clear();
    for(int i:{12,14})SendMessageW(ui[i],CB_RESETCONTENT,0,0);
    hide();showText();
}
void dock(bool responsive=false);
LRESULT CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    using namespace Workflow::WorkspaceUI::Current;
    if(w==host&&host){
        if(m==WM_CLOSE){if(automatic)hide();else{dock();if(host)hide();}return 0;}
        if(m==WM_SIZE){MoveWindow(panel,0,0,LOWORD(lp),HIWORD(lp),TRUE);return 0;}
        if(m==WM_GETMINMAXINFO){auto* a=(MINMAXINFO*)lp;a->ptMinTrackSize={Scale(350),Scale(495)};return 0;}
        if(m==WM_DPICHANGED){auto r=*(RECT*)lp;SetWindowPos(w,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER);return 0;}
        return DefWindowProcW(w,m,wp,lp);
    }
    switch(m){
    case WM_SIZE:if(w==panel)place();return 0;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps{};auto dc=BeginPaint(w,&ps);RECT r{};GetClientRect(w,&r);
        auto b=(HBRUSH)GetStockObject(DC_BRUSH);SetDCBrushColor(dc,Panel);FillRect(dc,&r,b);
        if(!host){r.right=Scale(2);SetDCBrushColor(dc,dragging?Accent:Border);FillRect(dc,&r,b);}
        EndPaint(w,&ps);return 0;
    }
    case WM_SETCURSOR:{
        POINT p{};GetCursorPos(&p);ScreenToClient(w,&p);
        if(!host&&p.x<Scale(12)){SetCursor(LoadCursor(nullptr,IDC_SIZEWE));return TRUE;}
        break;
    }
    case WM_LBUTTONDBLCLK:if(!host&&GET_X_LPARAM(lp)<Scale(12)){widthDip=382;layout();}return 0;
    case WM_LBUTTONDOWN:
        if(!host&&GET_X_LPARAM(lp)<Scale(12)){dragging=true;SetCapture(w);InvalidateRect(w,nullptr,FALSE);}return 0;
    case WM_MOUSEMOVE:
        if(dragging&&GetCapture()==w){
            POINT p{GET_X_LPARAM(lp),0};MapWindowPoints(w,g_app.window,&p,1);
            RECT r{};GetClientRect(g_app.window,&r);
            dragWidth=std::clamp(MulDiv(r.right-p.x,96,GetDpiForWindow(w)),320,maxDip);
            if(!GetPropW(w,L"WidthPending")&&SetTimer(w,1,16,nullptr))SetPropW(w,L"WidthPending",HANDLE(1));
        }return 0;
    case WM_DESTROY:cancelCloud();break;
    case WM_TIMER:if(wp==3){cloudPoll();return 0;}if(wp==2){collect();return 0;}if(wp==1){
        KillTimer(w,1);RemovePropW(w,L"WidthPending");
        if(dragging&&dragWidth!=widthDip){widthDip=dragWidth;layout();}
        return 0;
    }break;
    case WM_LBUTTONUP:if(dragging){if(dragWidth)widthDip=dragWidth;ReleaseCapture();layout();}return 0;
    case WM_CAPTURECHANGED:InvalidateRect(w,nullptr,FALSE);dragging=false;dragWidth=0;KillTimer(w,1);RemovePropW(w,L"WidthPending");return 0;
    case WM_CTLCOLOREDIT:case WM_CTLCOLORSTATIC:case WM_CTLCOLORLISTBOX:{
        auto dc=HDC(wp);auto c=m==WM_CTLCOLORSTATIC?Panel:Input;
        SetTextColor(dc,Text);SetBkColor(dc,c);SetDCBrushColor(dc,c);return LRESULT(GetStockObject(DC_BRUSH));
    }
    case WM_DRAWITEM:{
        auto& d=*reinterpret_cast<DRAWITEMSTRUCT*>(lp);auto r=d.rcItem;
        if(d.CtlID==25){drawPlot(d);return TRUE;}
        bool active=int(d.CtlID)==3+tab||d.CtlID==9||d.CtlID==16;
        SetDCBrushColor(d.hDC,(d.itemState&ODS_SELECTED)?Pressed:(active?Selected:ControlBackground));
        FillRect(d.hDC,&r,(HBRUSH)GetStockObject(DC_BRUSH));
        SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,d.itemState&ODS_DISABLED?DisabledText:active?Accent:Text);
        DrawTextW(d.hDC,WindowText(d.hwndItem).c_str(),-1,&r,DT_VCENTER|DT_SINGLELINE|DT_CENTER|DT_END_ELLIPSIS);
        if(d.itemState&ODS_FOCUS)DrawFocusRect(d.hDC,&r);return TRUE;
    }
    case WM_COMMAND:{
        if(updating||!ui[21])return 0;
        int i=LOWORD(wp);
        if(i==20&&HIWORD(wp)==EN_CHANGE){reset();message.clear();showText();return 0;}
        if(i==21&&HIWORD(wp)==BN_CLICKED){reset();assumptions=!assumptions;message.clear();showText();return 0;}
        if(i==7&&HIWORD(wp)==EN_CHANGE){if(mapReview||plan.kind!=A::Kind::Help||ready||!message.empty()){fill(A::Kind::Help);showText();}return 0;}
        if((i==10||i==12||i==14)&&HIWORD(wp)==CBN_SELCHANGE){
            reset();message.clear();
            if(i==10){assumptions=false;updating=true;SetWindowTextW(ui[20],L"");updating=false;int n=int(SendMessageW(ui[10],CB_GETCURSEL,0,0));if(n>=0&&n<int(std::size(A::registry)))plan.kind=A::registry[n].kind;}
            showText();return 0;
        }
        if(HIWORD(wp)!=BN_CLICKED)return 0;
        if(i>=30&&i<=38&&i!=36&&tab==2&&(i==30||settingsPage)){cloudClick(i);return 0;}
        if((i==28||i==29)&&tab==1&&currentStudy()&&plan.gaussian&&!studied->fit.covariance.empty()&&studied->x.size()<=10000){
            estimate(*record(),i);showText();return 0;
        }
        if(i>=22&&i<=27&&studied&&tab==1){
            if(!currentStudy()){reset();message=tr(L"資料已變更，請重算。",L"Source changed. Refit.");showText();return 0;}
            if(i==22)view=view?0:1;
            if(i==23)view=2;
            if(i==24)view=3;
            if(i==26){col=row=8;studied->observation=-1;studied->pickObservation.reset();}
            if(i==27){
                std::wostringstream t;t.imbue(std::locale::classic());t.precision(17);
                for(double v:selection())t<<v<<L" ";
                SetWindowTextW(ui[20],t.str().c_str());
                return 0;
            }
            showText();InvalidateRect(ui[25],nullptr,FALSE);return 0;
        }
        if(i==16&&tab==1){submit();return 0;}
        if(i==1){dock();return 0;}
        if(i==2){hide();return 0;}
        bool switchTab=(i>=3&&i<=5&&tab!=i-3)||i==18||i==17;
        if(switchTab){pendingAction=0;settingsPage=false;if(!host)AppearanceFade::begin(g_app.window,i);}
        if(i>=3&&i<=5)tab=i-3;
        if(i==8){clearContext();SetWindowTextW(ui[7],L"");fill(A::Kind::Help);}
        if(i==18)tab=1;
        if(i==9){
            auto r=record();auto id=r?r->id.value:std::string{};
            auto rev=r?r->revision:0;auto doc=g_app.liveDocument.Revision();
            bool changed=!conversation.turns.empty()&&(contextId!=id||contextRevision!=rev||contextDocument!=doc);
            if(changed)clearContext();
            contextId=id;contextRevision=rev;contextDocument=doc;
            fill(conversation.ask(WindowText(ui[7])));
            if(changed)message=tr(L"來源或版本已變更，先前的對話脈絡已清除。",L"Source or revision changed. Prior context cleared.");
        }
        if(i==17)tab=2;
        if(i==19&&tab==2){outline();return 0;}
        if(tab!=2)mapReview.reset();
        if(tab!=1){reset();message.clear();}
        showText();if(switchTab&&!host)AppearanceFade::finish(g_app.window);return 0;
    }
    }
    return DefWindowProcW(w,m,wp,lp);
}
int requiredWidth(){
    if(Scientific3D::Mounted()||Scientific3D::ModelPage()||g_boardMode)return 1020;
    if(flowPage||g_statsMode||ResearchNav::nav||IsWindowVisible(GetDlgItem(g_dataWorkspace,491)))return 950;
    return 880;
}
bool tooSmall(int width,int availableHeight){
    return width<Scale(requiredWidth())+Scale(320)||availableHeight<Scale(430);
}
void dock(bool responsive){
    if(changing)return;
    if(!responsive&&host){
        RECT client{};GetClientRect(g_app.window,&client);
        if(tooSmall(client.right,client.bottom-LayoutShellModes(client.right))){
            automatic=true;
            SetWindowTextW(host,tr(L"加寬或加高主視窗即可自動停靠",L"Enlarge main window to dock automatically"));
            return;
        }
    }
    changing=true;
    struct Guard {~Guard(){changing=false;}} guard;
    auto focused=GetFocus();
    if(host){
        auto old=host;
        if(!SetParent(panel,g_app.window))return;
        host=nullptr;automatic=false;DestroyWindow(old);
    }else{
        RECT r{};GetWindowRect(g_app.window,&r);
        MONITORINFO monitor{sizeof(MONITORINFO)};
        GetMonitorInfoW(MonitorFromWindow(g_app.window,MONITOR_DEFAULTTONEAREST),&monitor);
        const auto& work=monitor.rcWork;
        int ww=(std::min)(Scale(widthDip),int(work.right-work.left));
        int hh=(std::min)(int(work.bottom-work.top),(std::max)(Scale(520),int(r.bottom-r.top)-Scale(100)));
        int xx=std::clamp(int(r.right)-ww,int(work.left),int(work.right)-ww);
        if(responsive&&r.right+ww<=work.right)xx=r.right;
        else if(responsive&&r.left-ww>=work.left)xx=r.left-ww;
        int yy=std::clamp(int(r.top)+Scale(64),int(work.top),int(work.bottom)-hh);
        host=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_CONTROLPARENT,L"BasicS.Assistant",tr(L"研究助手",L"Research assistant"),
            (WS_OVERLAPPEDWINDOW&~WS_MINIMIZEBOX)|WS_CLIPCHILDREN,xx,yy,ww,hh,g_app.window,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!host)return;
        if(auto mod=GetModuleHandleW(L"dwmapi.dll")){
            using Setter=HRESULT(WINAPI*)(HWND,DWORD,LPCVOID,DWORD);
            BOOL dark=Skin::theme==Workflow::WorkspaceUI::ThemeMode::Dark;
            if(auto set=reinterpret_cast<Setter>(GetProcAddress(mod,"DwmSetWindowAttribute")))set(host,20,&dark,sizeof(dark));
        }
        if(!SetParent(panel,host)){DestroyWindow(host);host=nullptr;return;}
        automatic=responsive;
        GetClientRect(host,&r);MoveWindow(panel,0,0,r.right,r.bottom,TRUE);
        ShowWindow(host,responsive?SW_SHOWNA:SW_SHOWNORMAL);
    }
    if(!responsive)layout();
    showText();
    if(IsChild(panel,focused)&&IsWindowVisible(focused))SetFocus(focused);
    else if(!responsive)SetFocus(ui[tab==0?7:tab==1?10:19]);
}
int reserve(int width,int height,int top){
    if(!panel||!IsWindowVisible(host?host:panel)||!ui[21])return 0;
    const int free=width-Scale(requiredWidth());
    bool tight=tooSmall(width,height-top);
    if(!changing&&((tight&&!host)||(!tight&&host&&automatic)))dock(true);
    if(host)return 0;
    maxDip=std::clamp(MulDiv(free,96,GetDpiForWindow(g_app.window)),320,700);
    int used=(std::min)(Scale(widthDip),(std::max)(0,free));
    SetWindowPos(panel,HWND_TOP,width-used,top,used,(std::max)(1,height-top),SWP_NOACTIVATE);
    return used;
}
void open(){
    if(panel&&IsWindowVisible(panel)){hide();return;}
    prior=GetFocus();
    if(!panel){
        WNDCLASSW cls{};cls.style=CS_DBLCLKS;cls.lpfnWndProc=proc;cls.lpszClassName=L"BasicS.Assistant";
        cls.hInstance=GetModuleHandleW(nullptr);cls.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&cls);
        panel=CreateWindowExW(WS_EX_CONTROLPARENT|WS_EX_COMPOSITED,cls.lpszClassName,L"Research assistant",WS_CHILD|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,0,0,1,1,g_app.window,HMENU(40243),cls.hInstance,nullptr);
        if(!panel)return;
        updating=true;
        for(int i=0;i<39;i++){
            bool combo=i==36||i==10||i==12||i==14,edit=i==7||i==15||i==20,caption=i==0||i==6||i==11||i==13;
            DWORD style=i==20?ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP:combo?CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL:edit?ES_MULTILINE|ES_AUTOVSCROLL|WS_TABSTOP|(i==15?ES_READONLY:WS_BORDER):
                caption?SS_CENTERIMAGE|SS_NOPREFIX:BS_OWNERDRAW|WS_TABSTOP;
            ui[i]=CreateWindowExW(0,combo?L"COMBOBOX":edit?L"EDIT":caption?L"STATIC":L"BUTTON",L"",WS_CHILD|style,0,0,1,1,panel,HMENU(INT_PTR(i)),cls.hInstance,nullptr);
            NativeUI::ApplyControl(ui[i]);
        }
        SetWindowSubclass(ui[25],plotProc,1,0);
        SendMessageW(ui[20],EM_SETLIMITTEXT,160,0);SendMessageW(ui[7],EM_SETLIMITTEXT,2048,0);fill(A::Kind::Help);
    }
    if(plan.source.empty()||(!ready&&plan.kind==A::Kind::Help))fill(plan.kind);
    ShowWindow(host?host:panel,SW_SHOWNA);
    showText();layout();SetFocus(ui[tab==0?7:tab==1?10:19]);
}
}
