// Native child of the Data workspace. No HWND is shared with a worker.
namespace Pad {
enum MarkerControl { List=580,LockPoint,TogglePoint,UndoPoint,RedoPoint,MovePoint,Tick,SetTick };
using namespace Workflow::WorkspaceUI;
enum Id { Back=500,Mode,Dataset,X,Y,Z,T,Expression,Run,Apply,Cancel,Output,Policy,Update,
    Destination,Nature,Result,Info,Left,Right,Hint,LeftToggle,RightToggle,Tools,Insert,
    FirstKey=540,Graph=560,QueryX,QueryY,FindX,FindY,Locate,Pin,ClearPin,Unit };
std::wstring number(double v){
    std::wostringstream s;s.imbue(std::locale::classic());s<<std::setprecision(11)<<v;return s.str();
}
double num(std::wstring s){
    std::wistringstream in(s);in.imbue(std::locale::classic());
    double v;std::wstring rest;
    if(!(in>>v)||(in>>rest)||!std::isfinite(v))throw std::invalid_argument("Expected a finite number");
    return v;
}
std::wstring math(const FunctionExpression::AstNode& n){
    using A=FunctionExpression::AstNode;
    static constexpr const wchar_t* names[]={L"sin",L"cos",L"tan",L"asin",L"acos",L"atan",L"sqrt",L"abs",L"exp",L"ln",L"log10",L"atan2",L"sinh",L"cosh",L"tanh",L"asinh",L"acosh",L"atanh",L"min",L"max",L"log1p",L"expm1",L"cbrt",L"log2"};
    switch(n.kind){
    case A::Kind::Constant:{
        char buf[64];auto r=std::to_chars(buf,buf+sizeof(buf),n.constant);
        return r.ec==std::errc{}?std::wstring(buf,r.ptr):number(n.constant);
    }
    case A::Kind::Variable:return std::wstring(1,L"xyzt"[int(n.variable)]);
    case A::Kind::Unary:return (int(n.unary)?L"\u2212":L"+")+math(n.left?*n.left:*n.right);
    case A::Kind::Binary:{
        auto a=math(*n.left),b=math(*n.right);
        if(n.binary==FunctionExpression::BinaryOperator::Power&&n.right->kind==A::Kind::Constant&&
           b.find_first_not_of(L"0123456789")==std::wstring::npos){
            for(auto& c:b)c=L"⁰¹²³⁴⁵⁶⁷⁸⁹"[c-L'0'];
            if(n.left->kind==A::Kind::Unary||n.left->kind==A::Kind::Binary)a=L"("+a+L")";
            return a+b;
        }
        return L"("+a+L" "+L"+\u2212\u00d7\u00f7^"[int(n.binary)]+L" "+b+L")";
    }
    case A::Kind::FunctionCall:
        if(n.function==FunctionExpression::FunctionKind::Sqrt)return L"√("+math(n.left?*n.left:*n.right)+L")";
        if(n.function==FunctionExpression::FunctionKind::Abs)return L"|"+math(n.left?*n.left:*n.right)+L"|";
        [[fallthrough]];
    default:auto special=FunctionExpression::SpecialName(n.function);return std::wstring(special?special:names[int(n.function)])+L"("+math(n.left?*n.left:*n.right)+(n.left&&n.right?L", "+math(*n.right):L"")+L")";
    }
}
struct Pane{
    State* host{};
    std::vector<HWND> restore;
    HWND h{};
    bool owned=false,changing=false,left=true,right=true;
    int widthL=220,widthR=220,drag=0;
    Application::DatasetRegistry registry;
    std::vector<Application::DatasetId> ids;
    std::vector<std::string> cols;
    std::stop_source stop;
    std::future<Research::Preview> task;
    std::optional<Research::Preview> preview;
    uint64_t epoch=0,opened=0;
    std::optional<Application::DatasetId> initialSource;
    UINT dpi{};
    int language{},pitch{};
    COLORREF background{};
    HWND focus{};
    bool compatible()const{
        return opened==host->live->Revision() && initialSource==host->selected &&
            dpi==GetDpiForWindow(h) && language==int(GetUILanguage()) &&
            pitch==Current::metrics.controlHeight && background==Current::Background;
    }
    static void refreshTabs(HWND owner){
        for(int id:{40100,40107})if(auto tab=GetDlgItem(owner,id))InvalidateRect(tab,nullptr,FALSE);
    }
    void activate(){
        for(HWND c=GetWindow(host->window,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT))
            if(c!=h&&(GetWindowLongPtrW(c,GWL_STYLE)&WS_VISIBLE)){
                restore.push_back(c);ShowWindow(c,SW_HIDE);
            }
        RECT r{};GetClientRect(host->window,&r);
        SetWindowLongPtrW(h,GWLP_ID,491);
        SetWindowPos(h,HWND_TOP,0,0,r.right,r.bottom,SWP_SHOWWINDOW);
        refreshTabs(host->owner);
        SetFocus(focus && IsChild(h,focus) && IsWindowVisible(focus) && IsWindowEnabled(focus)?focus:w(Mode));
    }
    double n0=100,half=1,extent=4,cursor=1.5;
    Application::HalfLifeBinding marks;
    void loadModel(int selected){
        marks=host->live->Capture().datasetBindings.halfLife;
        n0=marks.initial;half=marks.period;extent=4*half;
        auto precise=[](double v){
            std::wostringstream s;s.imbue(std::locale::classic());s<<std::setprecision(17)<<v;return s.str();
        };
        text(Expression,precise(n0));text(Output,precise(half));text(Unit,marks.unit);
        list(selected);
    }
    bool saveModel(const Application::HalfLifeBinding& next){
        if(!next.valid())throw std::invalid_argument("Invalid model, unit or marker");
        if(next==marks)return true;
        if(!Commit(*host,"ICIA half-life model",[&](auto& candidate,std::wstring& error){
            if(candidate.datasetBindings.halfLife!=marks){
                error=Tr(L"Model changed. Reopen ICIA.",L"模型已更新，請重新開啟 ICIA。");return false;
            }
            candidate.datasetBindings.halfLife=next;return true;
        }))return false;
        marks=next;return true;
    }
    void list(int selected){
        auto box=w(List);SendMessageW(box,LB_RESETCONTENT,0,0);
        for(int i=0;i<3;++i){
            auto label=marks.labels[i]+L"   "+number((i+1)*half)+L" / "+number(std::ldexp(n0,-i-1));
            SendMessageW(box,LB_ADDSTRING,0,LPARAM(label.c_str()));
        }
        for(auto& p:marks.points){
            auto label=(p.locked?L"[L] ":L"")+(p.visible?std::wstring(L""):std::wstring(L"[\u2013] "))+number(p.x)+L" / "+number(p.y);
            SendMessageW(box,LB_ADDSTRING,0,LPARAM(label.c_str()));
        }
        SendMessageW(box,LB_SETCURSEL,std::clamp(selected,0,int(marks.points.size())+2),0);
        EnableWindow(w(UndoPoint),host->live->CanUndo());EnableWindow(w(RedoPoint),host->live->CanRedo());
        InvalidateRect(w(Graph),nullptr,FALSE);
    }
    void editMarker(int id){
        int selected=int(SendMessageW(w(List),LB_GETCURSEL,0,0));
        if(id==UndoPoint||id==RedoPoint){
            if(id==UndoPoint)(void)host->live->Undo();else (void)host->live->Redo();
            if(host->changed)host->changed();
            Refresh(*host);loadModel(selected);text(Info,L"");return;
        }else{
            auto next=marks;
            if(id==Pin){
                if(next.points.size()>=128)return;
                next.points.push_back({cursor,value(cursor),false,true,next.nextId++});selected=int(next.points.size())+2;
            }else if(id==SetTick){
                if(selected<0||selected>2)return;
                auto s=ReadText(w(Tick));if(s.empty()||s.size()>16)return;
                next.labels[selected]=s;
            }else{
                if(selected<3||selected-3>=int(next.points.size()))return;
                auto& p=next.points[selected-3];
                if(id==LockPoint)p.locked=!p.locked;
                else if(id==TogglePoint)p.visible=!p.visible;
                else if(p.locked)return;
                else if(id==ClearPin)next.points.erase(next.points.begin()+selected-3);
                else if(id==MovePoint){query(false);p.x=cursor;p.y=value(cursor);}
            }
            if(!saveModel(next))return;
        }
        list(selected);
    }
    HWND w(int id)const{return GetDlgItem(h,id);}
    int sel(int id)const{return int(SendMessageW(w(id),CB_GETCURSEL,0,0));}
    void set(int id,int n){SendMessageW(w(id),CB_SETCURSEL,n,0);}
    void text(int id,std::wstring s){SetWindowTextW(w(id),s.c_str());}
    void add(int id,std::wstring s){SendMessageW(w(id),CB_ADDSTRING,0,LPARAM(s.c_str()));}
    void init(){
        changing=true;
        auto make=[&](int id,const wchar_t* type,const wchar_t* caption,DWORD style){
            auto c=CreateWindowExW(0,type,caption,WS_CHILD|style,0,0,0,0,h,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
            Native::ApplyControl(c);
        };
        auto button=[&](int id,const wchar_t* s){make(id,L"BUTTON",s,WS_TABSTOP|BS_PUSHBUTTON);};
        for(int i:{Mode,Dataset,X,Y,Z,T,Policy,Update,Destination,Nature,Tools})
            make(i,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP);
        for(int i:{Expression,Output,QueryX,QueryY,Unit})make(i,L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL|WS_BORDER);
        for(int i:{Info,Left,Right,Hint})make(i,L"STATIC",L"",SS_CENTERIMAGE|SS_ENDELLIPSIS);
        make(Result,L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_TABSTOP);
        make(Graph,L"STATIC",L"",SS_OWNERDRAW|SS_NOTIFY);
        make(List,L"LISTBOX",L"",WS_TABSTOP|WS_VSCROLL|LBS_NOINTEGRALHEIGHT);
        make(Tick,L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL|WS_BORDER);
        button(LockPoint,Tr(L"Lock",L"\u9396\u5b9a"));button(TogglePoint,Tr(L"Show",L"\u986f\u793a"));
        button(UndoPoint,Tr(L"Undo",L"復原"));button(RedoPoint,Tr(L"Redo",L"重做"));button(MovePoint,Tr(L"Move to X",L"\u79fb\u81f3 X"));
        button(SetTick,Tr(L"Tick",L"\u523b\u5ea6"));
        button(Back,Tr(L"\u2039 Data",L"\u2039 \u8cc7\u6599"));button(Run,Tr(L"Preview",L"\u9810\u89bd"));button(Apply,Tr(L"Apply",L"\u5957\u7528"));
        button(Cancel,Tr(L"Cancel",L"\u53d6\u6d88"));button(LeftToggle,L"\u25e7");button(RightToggle,L"\u25e8");
        button(Insert,Tr(L"Insert",L"\u63d2\u5165"));button(FindX,L"X \u2192 Y");button(FindY,L"Y \u2192 X");
        button(Locate,Tr(L"Locate",L"\u5b9a\u4f4d"));button(Pin,Tr(L"Pin",L"\u56fa\u5b9a\u9ede"));button(ClearPin,Tr(L"Remove last",L"\u79fb\u9664\u672b\u9ede"));
        int i=FirstKey;
        for(auto s:{L"x",L"y",L"z",L"t",L"+",L"\u2212",L"\u00d7",L"\u00f7",L"^",L"(",L")",L"\u221a"})button(i++,s);
        for(auto s:{Tr(L"Data transformation",L"\u8cc7\u6599\u8f49\u63db"),Tr(L"Function evaluation",L"\u51fd\u6578\u6c42\u503c"),
            Tr(L"Probability",L"\u6a5f\u7387\u904b\u7b97"),Tr(L"Vector / matrix",L"\u5411\u91cf\u8207\u77e9\u9663"),Tr(L"Half-life \u00b7 ICIA",L"\u534a\u8870\u671f \u00b7 ICIA"),
            Tr(L"Inference",L"\u7d71\u8a08\u63a8\u8ad6")})add(Mode,s);
        for(auto s:{Tr(L"Exclude missing",L"\u6392\u9664\u7f3a\u5931"),Tr(L"Reject missing",L"\u62d2\u7d55\u7f3a\u5931")})add(Policy,s);
        add(Update,Tr(L"Live \u00b7 linked",L"Live \u00b7 \u9023\u52d5"));add(Update,Tr(L"Fixed \u00b7 snapshot",L"Fixed \u00b7 \u56fa\u5b9a"));
        add(Destination,Tr(L"Append column",L"\u65b0\u589e\u6b04\u4f4d"));add(Destination,Tr(L"New dataset",L"\u884d\u751f\u8cc7\u6599\u96c6"));
        for(auto s:{Tr(L"Output \u00b7 unknown",L"\u8f38\u51fa \u00b7 \u672a\u6307\u5b9a"),Tr(L"Output \u00b7 continuous",L"\u8f38\u51fa \u00b7 \u9023\u7e8c"),Tr(L"Output \u00b7 discrete",L"\u8f38\u51fa \u00b7 \u96e2\u6563")})add(Nature,s);
        for(int k:{Policy,Update,Destination,Nature,Mode})set(k,0);
        opened=host->live->Revision();initialSource=host->selected;
        dpi=GetDpiForWindow(h);language=int(GetUILanguage());
        pitch=Current::metrics.controlHeight;background=Current::Background;
        registry=host->live->Capture().datasets;ids=registry.OrderedIds();
        int chosen=0;
        for(size_t j=0;j<ids.size();++j){
            add(Dataset,registry.Resolve(ids[j])->displayName);
            if(host->selected==ids[j])chosen=int(j);
        }
        set(Dataset,chosen);columns();mode();
        changing=false;
    }
    void columns(){
        cols.clear();
        for(int k:{X,Y,Z,T})SendMessageW(w(k),CB_RESETCONTENT,0,0);
        if(sel(Dataset)<0)return;
        auto& d=registry.Resolve(ids.at(sel(Dataset)))->dataset;
        for(auto& c:d.columns)if(DataModel::IsMeasureCandidate(c)){
            cols.push_back(c.id);
            for(int k:{X,Y,Z,T})add(k,std::wstring(1,L"xyzt"[k-X])+L"   "+Wide(c.displayName));
        }
        for(int k:{X,Y,Z,T})set(k,k-X<int(cols.size())?k-X:0);
    }
    void mode(){
        int m=sel(Mode);
        SendMessageW(w(Tools),CB_RESETCONTENT,0,0);
        if(m==0){
            for(auto s:{Tr(L"Expression",L"\u8868\u9054\u5f0f"),L"BMI \u00b7 kg / cm",Tr(L"Standardize \u00b7 population",L"\u6bcd\u9ad4\u6a19\u6e96\u5316"),Tr(L"Standardize \u00b7 sample",L"\u6a23\u672c\u6a19\u6e96\u5316")})add(Tools,s);
        }else if(m==2){
            for(auto s:{L"Normal CDF",L"Normal PDF",L"Normal SF",L"Normal quantile",L"Bernoulli PMF",L"Bernoulli CDF"})add(Tools,s);
        }else if(m==3){
            for(auto s:{Tr(L"Matrix product",L"矩陣乘積"),Tr(L"Frequency mean",L"次數加權平均"),
                Tr(L"Probability expectation / variance",L"機率期望值及變異數"),
                Tr(L"Time-weighted mean",L"時間加權平均"),Tr(L"Custom weighted mean",L"自訂加權平均")})add(Tools,s);
        }else if(m==5){
            for(auto s:{L"Z \u00b7 mean",L"Score \u00b7 proportion",L"\u03c7\u00b2 \u00b7 variance"})add(Tools,s);
        }else for(auto s:{L"sqrt(",L"abs(",L"exp(",L"ln(",L"sin(",L"cos(",L"log10(",L"tan(",L"asin(",L"acos(",L"atan(",L"expm1(",L"log1p(",L"cbrt(",L"log2("})add(Tools,s);
        if(m==1)add(Tools,Tr(L"Library...",L"工具庫..."));
        if(m==1)for(auto name:FunctionExpression::SpecialNames)add(Tools,(std::wstring(name)+L"(").c_str());
        set(Tools,0);
        text(Expression,m==1?L"exp(-x)":m==2?L"0":m==3?L"1 2;3 4":m==4?L"100":m==5?L"0":L"x");
        text(Output,m==2?L"0;1":m==3?L"1;2":m==4||m==5?L"1":L"result");
        text(QueryX,m==1?L"0":L"1.5");text(QueryY,m==1?L"-5":L"10");text(Unit,m==1?L"5":L"");
        if(m==1)text(Right,Tr(L"Y target / X min / X max",L"Y \u76ee\u6a19 / X \u4e0b\u9650 / X \u4e0a\u9650"));
        text(Left,Tr(L"Data && variables",L"\u8cc7\u6599\u8207\u8b8a\u6578"));
        text(Right,Tr(L"Parameters / output",L"\u53c3\u6578\u8207\u8f38\u51fa"));
        text(Hint,m==0?Tr(L"Formula \u00b7 x / y / z / t",L"\u516c\u5f0f \u00b7 x / y / z / t"):
            m==1?L"f(x)  \u00b7  x =":m==2?Tr(L"x or probability   |   mean; SD",L"x 或機率   |   平均數; 標準差"):
            m==3?Tr(L"A \u00d7 B   \u00b7   rows separated by ;",L"A \u00d7 B   \u00b7   \u5206\u865f\u5206\u5217"):
            m==4?Tr(L"N\u2080  \u00b7  half-life  \u00b7  time unit",L"N\u2080  \u00b7  \u534a\u8870\u671f  \u00b7  \u6642\u9593\u55ae\u4f4d"):
            Tr(L"H\u2080 value  \u00b7  known \u03c3 (Z only)  \u00b7  95%",L"H\u2080 \u503c \u00b7 \u5df2\u77e5 \u03c3\uff08\u53ea\u9650 Z\uff09\u00b7 95%"));
        if(m==1)text(Output,L"1");
        text(Run,m==4?Tr(L"Apply model",L"套用模型"):Tr(L"Preview",L"預覽"));
        if(m==4){
            text(Left,Tr(L"Markers  ·  X / Y",L"\u6a19\u8a18  ·  X / Y"));
            text(ClearPin,Tr(L"Remove",L"\u79fb\u9664"));
            cursor=1.5;loadModel(0);
        }
        invalidate();layout();
    }
    void invalidate(){
        stop.request_stop();preview.reset();EnableWindow(w(Apply),FALSE);
        if(sel(Mode)==4){text(Info,Tr(L"Apply model to save changes",L"套用模型以儲存變更"));return;}
        text(Result,L"");text(Info,Tr(L"Preview required",L"\u8acb\u5148\u9810\u89bd"));
    }
    void layout(){
        RECT r{};GetClientRect(h,&r);int W=r.right,H=r.bottom;
        int g=Scale(h,8),b=Scale(h,Current::metrics.controlHeight),s=g+b;
        int m=sel(Mode),l=left?(std::min)(Scale(h,widthL),W/4):0,
            a=right?(std::min)(Scale(h,widthR),W/4):0;
        int x=l+2*g,end=W-a-g,c=end-x-2*g;
        auto put=[&](int i,int xx,int y,int ww,int hh,bool visible=true){
            auto control=w(i);
            bool combo=i==Mode||i==Dataset||(i>=X&&i<=T)||(i>=Policy&&i<=Nature)||i==Tools;
            if(visible)MoveWindow(control,xx,y,(std::max)(1,ww),combo?9*s:(std::max)(1,hh),TRUE);
            ShowWindow(control,visible?SW_SHOWNA:SW_HIDE);
        };
        int bt=(std::min)(Scale(h,102),W/9);
        put(Back,g,g,bt,b);put(LeftToggle,2*g+bt,g,b,b);
        put(Mode,3*g+bt+b,g,W-4*bt-2*b-8*g,b);
        put(RightToggle,W-g-b,g,b,b);
        for(int i=0;i<3;++i)put(Run+i,W-g-b-(3-i)*(bt+g),g,bt,b);
        int top=g+s;
        put(Left,g,top,l,b,left);
        put(List,g,top+s,l,3*s-g,left&&m==4);
        for(int i=0;i<4;++i)put(LockPoint+i,g+i%2*(l+g)/2,top+(4+i/2)*s,(l-g)/2,b,left&&m==4);
        put(MovePoint,g,top+6*s,l,b,left&&m==4);
        put(Tick,g,top+7*s,l*3/5-g,b,left&&m==4);
        put(SetTick,g+l*3/5,top+7*s,l*2/5,b,left&&m==4);
        for(int i=0;i<5;++i)put(Dataset+i,g,top+(i+1)*s,l,b,left&&(m==0||(m==5&&i<2)));
        put(Right,end,top,a,b,right);
        for(int i=0;i<4;++i)put(Policy+i,end,top+(i+2)*s,a,b,right&&(m==0||(m==5&&i==0)));
        put(Hint,x,top,c,b);
        put(Expression,x,top+s,m>=1?c*3/5:c,b);
        put(Output,m?x+c*3/5+g:end,top+s,m?c*2/5-g:a,b,m==0?right:true);
        put(Unit,end,top+s,a,b,right&&m==4);
        put(Tools,x,top+2*s,m==1?c-bt-g:c,b,m!=4);
        put(Insert,x+c-bt,top+2*s,bt,b,m==1);
        for(int i=0;i<12;++i)put(FirstKey+i,x+i%6*(c+g)/6,top+(3+i/6)*s,(c+g)/6-g,b,m<=1);
        int y=top+(m<=1?5:m==4?2:3)*s;
        put(Result,x,y,c,H-y-s-2*g,m!=4);
        put(Graph,x,y,c,H-y-s-2*g,m==4);
        for(int i=0;i<7;++i)put(QueryX+i,end,top+(2+i)*s,a,b,right&&m==4);
        if(m==1){
            put(QueryX,end,top+s,a,b,right);put(QueryY,end,top+2*s,a,b,right);
            put(Unit,end,top+3*s,a,b,right);put(FindY,end,top+4*s,a,b,right);
        }
        put(Info,g,H-s,W-2*g,b);
        InvalidateRect(h,nullptr,FALSE);
    }
    bool syntax(const FunctionExpression::ParseExpressionResult& parsed){
        if(parsed.valid)return true;
        auto position=parsed.errorPosition;
        SetFocus(w(Expression));
        SendMessageW(w(Expression),EM_SETSEL,position,position+1);
        SendMessageW(w(Expression),EM_SCROLLCARET,0,0);
        text(Info,Tr(L"Syntax error at character ",L"語法錯誤，字元位置 ")+std::to_wstring(position+1));
        return false;
    }
    void start(){
        using namespace Research;
        if(task.valid())throw std::invalid_argument("Wait for cancellation");
        invalidate();stop=std::stop_source{};
        int m=sel(Mode),k=sel(Tools);
        auto expr=ReadText(w(Expression)),out=ReadText(w(Output));
        if(m==0||m==5){
            if(sel(Dataset)<0||sel(X)<0)throw std::invalid_argument("Select a numeric dataset");
            auto id=ids.at(sel(Dataset));auto rec=registry.Resolve(id);
            if(host->live->Capture().datasets!=registry)throw std::invalid_argument("Source changed. Reopen Math Pad.");
            epoch=host->live->Revision();
            auto missing=sel(Policy)==0?Statistics::Missing::Exclude:Statistics::Missing::Fail;
            if(m==5){
                Hypothesis spec{Test(k),id,rec->revision,cols.at(sel(X)),num(expr),.95,k==0?num(out):0};
                spec.missing=missing;
                auto input=*registry.Capture(id);
                auto token=stop.get_token();
                auto work=std::make_shared<std::packaged_task<TestResult()>>([input,spec,token]{return Research::Evaluate(input,spec,token);});
                if(test.valid()||!Application::SharedDataTaskExecutor().Submit([work](auto){(*work)();},65536))
                    throw std::invalid_argument("Worker unavailable");
                test=work->get_future();
            }else{
                if(out.empty())throw std::invalid_argument("Output name required");
                if(!syntax(FunctionExpression::ParseExpression(expr)))return;
                Formula f{id,rec->revision,expr};f.missing=missing;
                for(int i=0;i<4;++i)f.arguments[i].column=cols.at(sel(X+i));
                if(k>=2){
                    f.arguments[1]={f.arguments[0].column,Operation::Mean};
                    f.arguments[2]={f.arguments[0].column,k==2?Operation::PopulationSD:Operation::SampleSD};
                }
                if(k==1){
                    auto& d=rec->dataset;
                    for(auto& col:d.columns)for(int i=0;i<2;++i)
                        if(col.id==f.arguments[i].column&&col.unit&&*col.unit!=(i?"cm":"kg"))
                            throw std::invalid_argument("BMI expects x in kg, y in cm");
                }
                std::string key="formula."+std::to_string(GetTickCount64())+"."+std::to_string(epoch);
                Definition def{key,f,sel(Destination)?Application::DatasetId{key}:id,key+".value",Utf8(out)};
                if(k==1&&expr==L"x/(y/100)^2")def.unit="kg/m2";
                def.nature=sel(Nature)==1?Probability::Nature::Continuous:sel(Nature)==2?Probability::Nature::Discrete:Probability::Nature::Unknown;
                def.update=sel(Update)?Statistics::Update::Fixed:Statistics::Update::Live;
                task=Preview::Prepare(registry,def,stop.get_token());
            }
            text(Info,Tr(L"Calculating\u2026",L"\u904b\u7b97\u4e2d\u2026"));SetTimer(h,1,40,nullptr);return;
        }
        if(m==1){
            auto p=FunctionExpression::ParseBoundExpression(expr);if(!syntax(p))return;
            auto v=FunctionExpression::EvaluateExpression(p.ast,num(out));
            if(!v.valid)throw std::invalid_argument("Domain or argument error");
            text(Result,math(*p.ast.root)+L"\r\n\r\nf("+out+L") = "+number(v.value));
        }else if(m==2){
            auto a=num(expr);
            Statistics::DistributionParameters normal;
            if(k<4){
                auto sep=out.find(L';');
                if(sep==std::wstring::npos)throw std::invalid_argument("Expected mean; SD");
                normal.location=num(out.substr(0,sep));normal.scale=num(out.substr(sep+1));
                if(normal.scale<=0)throw std::invalid_argument("SD must be positive");
            }
            Probability::Model model(k>=4?Probability::Law{Probability::Bernoulli{num(out)}}:Probability::Law{normal});
            text(Result,L"= "+number(k==0||k==5?model.cdf(a):k==1?model.pdf(a):k==2?model.survival(a):k==3?model.quantile(a):model.pmf(a)));
        }else if(m==3){
            auto parse=[](std::wstring str){
                Matrix mat;std::wistringstream lines(str);std::wstring line;
                if(str.size()>4096)throw std::invalid_argument("Matrix input too large");
                while(std::getline(lines,line,L';')){
                    std::wistringstream items(line);std::wstring item;mat.emplace_back();
                    while(items>>item)mat.back().push_back(num(item));
                }
                return mat;
            };
            if(k>0){
                auto values=parse(expr),weights=parse(out);
                if(values.size()!=1||weights.size()!=1)throw std::invalid_argument("Expected two row vectors");
                using Probability::Weight;
                const Weight kinds[]={Weight::Equal,Weight::Frequency,Weight::Probability,Weight::Time,Weight::Custom};
                auto result=Probability::Weighted(values.front(),kinds[k],weights.front());
                auto summary=std::wstring(k==2?L"E[X] = ":Tr(L"Weighted mean = ",L"加權平均 = "))+number(result.mean);
                if(result.probabilityVariance)summary+=L"\r\nVar(X) = "+number(*result.probabilityVariance);
                text(Result,summary+L"\r\nΣ w = "+number(result.totalWeight));text(Info,L"");return;
            }
            auto product=Multiply(parse(expr),parse(out));std::wstring display;
            for(auto& row:product){for(double v:row)display+=number(v)+L"     ";display+=L"\r\n";}
            text(Result,display);
        }else{
            double n=num(expr),t=num(out);
            if(n<=0||t<=0||!std::isfinite(4*t))throw std::invalid_argument("Positive finite parameters required");
            auto next=marks;next.initial=n;next.period=t;next.unit=ReadText(w(Unit));
            if(!saveModel(next))return;
            n0=n;half=t;extent=4*t;list(0);query(false);return;
        }
        text(Info,Tr(L"Ready",L"\u5b8c\u6210"));
    }
    std::future<Research::TestResult> test;
    void poll(){
        using namespace std::chrono_literals;
        if((task.valid()&&task.wait_for(0ms)!=std::future_status::ready)||
           (test.valid()&&test.wait_for(0ms)!=std::future_status::ready))return;
        KillTimer(h,1);
        if(stop.stop_requested()||epoch!=host->live->Revision()){
            task={};test={};text(Info,Tr(L"Cancelled or stale",L"\u5df2\u53d6\u6d88\u6216\u8cc7\u6599\u5df2\u8b8a\u66f4"));return;
        }
        if(test.valid()){
            auto r=test.get();
            text(Result,Wide(r.methodId)+L"    n = "+std::to_wstring(r.count)+L"\r\n\r\n"+
                Tr(L"Estimate",L"\u4f30\u8a08\u503c")+L"     "+number(r.estimate)+L"\r\n"+
                Tr(L"Statistic",L"\u7d71\u8a08\u91cf")+L"     "+number(r.statistic)+L"\r\n"+
                L"p     "+(r.p==0?std::wstring(L"< numeric resolution"):number(r.p))+L"\r\n95% CI     ["+number(r.central.lower)+L", "+number(r.central.upper)+L"]\r\n"+Wide(r.assumption));
            text(Info,Tr(L"Two-sided \u00b7 preview",L"\u96d9\u5c3e\u6aa2\u5b9a \u00b7 \u9810\u89bd"));return;
        }
        preview=task.get();
        if(!preview->output())throw std::invalid_argument(preview->status().detail.empty()?"Preview unavailable":preview->status().detail);
        const auto& d=preview->output()->dataset;
        auto ast=FunctionExpression::ParseExpression(preview->specification().formula.expression);
        std::wstring s=math(*ast.ast.root)+L"\r\n\r\n#      "+Wide(d.columns.back().displayName)+L"     Float64\r\n";
        for(size_t i=0;i<(std::min)(size_t(8),d.rows.size());++i){
            auto& cell=d.rows[i].cells.back();
            s+=std::to_wstring(i+1)+L"      "+(cell.status==DataModel::DatasetCellStatus::Missing?L"\u2014":number(cell.value))+L"\r\n";
        }
        text(Result,s);text(Info,std::to_wstring(d.rows.size())+Tr(L" rows  \u00b7  Missing ",L" \u5217  \u00b7  \u7f3a\u5931 ")+std::to_wstring(preview->status().missing)+
            (preview->status().unitsUnchecked?Tr(L"   \u00b7   Check units",L"   \u00b7   \u8acb\u78ba\u8a8d\u55ae\u4f4d"):L""));
        EnableWindow(w(Apply),TRUE);
    }
    double value(double x)const{return Research::ICIA::decayValue(n0,half,x);}
    void query(bool inverse){
        double a=num(ReadText(w(inverse?QueryY:QueryX)));
        auto view=Research::ICIA::model(false,n0,half);
        auto result=Research::ICIA::inspect(view,{view.key,view.revision,a,inverse},true);
        if(result.hits.empty())throw std::invalid_argument("Outside domain or coordinate range");
        cursor=result.hits.front().x;
        if(inverse)text(QueryX,number(cursor));else text(QueryY,number(value(cursor)));
        text(Info,L"X = "+number(cursor)+L" "+marks.unit+L"     Y = "+number(value(cursor))+
            (cursor>extent?Tr(L"   \u00b7   Outside view",L"   \u00b7   \u53ef\u5b9a\u4f4d\u81f3\u756b\u9762\u5916"):Tr(L"   \u00b7   Analytic",L"   \u00b7   \u89e3\u6790\u503c")));
        InvalidateRect(w(Graph),nullptr,FALSE);
    }
    void draw(HDC dc,RECT r){
        auto save=SaveDC(dc);SetDCBrushColor(dc,Current::Panel);FillRect(dc,&r,HBRUSH(GetStockObject(DC_BRUSH)));
        SelectObject(dc,GetStockObject(DC_PEN));SetBkMode(dc,TRANSPARENT);SetTextColor(dc,Current::Text);
        int l=Scale(h,18),b=r.bottom-Scale(h,42),width=r.right-2*l,height=b-l;
        auto point=[&](double x,double y){return POINT{l+LONG(x/extent*width),b-LONG(y/n0*height)};};
        SetDCPenColor(dc,Current::Accent);
        for(int i=0;i<=width;++i){
            double x=extent*(double(i)/width);auto p=point(x,value(x));
            if(i)LineTo(dc,p.x,p.y);else MoveToEx(dc,p.x,p.y,nullptr);
        }
        auto mark=[&](double x,double y,std::wstring label){
            if(x>extent||y>n0)return;
            auto p=point(x,y);MoveToEx(dc,l,p.y,nullptr);LineTo(dc,p.x,p.y);LineTo(dc,p.x,b);
            Ellipse(dc,p.x-3,p.y-3,p.x+3,p.y+3);
            TextOutW(dc,p.x-10,b+4,label.c_str(),int(label.size()));
        };
        for(int i=1;i<=3;++i)mark(i*half,value(i*half),marks.labels[i-1]);
        for(auto p:marks.points)if(p.visible)mark(p.x,p.y,L"\u2022");
        SetDCPenColor(dc,Current::Text);mark(cursor,value(cursor),L"");
        RestoreDC(dc,save);
    }
    void click(int id){
        if(id==Back){
            auto* state=host;
            auto controls=std::move(restore);
            restore.clear();
            const bool reuse=compatible();
            focus=GetFocus();
            KillTimer(h,1);stop.request_stop();task={};test={};
            if(reuse){
                ShowWindow(h,SW_HIDE);
                SetWindowLongPtrW(h,GWLP_ID,492);
                invalidate();
            }else DestroyWindow(h);
            for(HWND c:controls)if(IsWindow(c))ShowWindow(c,SW_SHOWNA);
            if(!reuse)PopulateGrid(*state);
            Layout(*state);
            refreshTabs(state->owner);
            SetFocus(GetDlgItem(state->window,OpenMath));return;
        }
        if(id==Run){if(!test.valid())start();return;}
        if(id==Cancel){invalidate();text(Info,Tr(L"Cancelled",L"\u5df2\u53d6\u6d88"));return;}
        if(id==Apply&&preview){
            if(epoch!=host->live->Revision())throw std::invalid_argument("Stale result");
            EnableWindow(w(Apply),FALSE);
            auto target=preview->specification().output;
            bool ok=Commit(*host,"Apply Math Pad formula",[&](auto& snapshot,std::wstring& error){
                if(!std::move(*preview).stage(snapshot.datasets)){error=L"Formula preview expired";return false;}
                return true;
            });
            preview.reset();
            if(ok){host->selected=target;Refresh(*host);click(Back);}
            return;
        }
        if(id==LeftToggle){left=!left;layout();return;}
        if(id==RightToggle){right=!right;layout();return;}
        if(id==FindY&&sel(Mode)==1){
            text(Result,L"");
            auto parsed=FunctionExpression::ParseExpression(ReadText(w(Expression)));
            if(!syntax(parsed))return;
            auto roots=Research::Intersections([&](double x){
                auto r=FunctionExpression::EvaluateExpression(parsed.ast,x);
                return r.valid?r.value:std::numeric_limits<double>::quiet_NaN();
            },{num(ReadText(w(QueryY))),num(ReadText(w(Unit))),num(ReadText(w(QueryX))),1e-9,512});
            std::wstring lines;
            for(auto& hit:roots.hits){
                if(lines.size()>2048)break;
                lines+=L"x = "+number(hit.x)+L"    y = "+number(hit.y)+L"\r\n";
            }
            text(Result,lines);
            text(Info,std::to_wstring(roots.hits.size())+Tr(L" sampled roots   /   unresolved ",L" \u500b\u53d6\u6a23\u4ea4\u9ede  /  \u672a\u89e3 ")+std::to_wstring(roots.unresolved));
            return;
        }
        if(id==FindX||id==FindY){query(id==FindY);return;}
        if(id==Locate){query(false);extent=(std::max)(4*half,cursor);query(false);return;}
        if(id==Pin||id==ClearPin||(id>=LockPoint&&id<=SetTick)){editMarker(id);return;}
        if(id==Insert||(id>=FirstKey&&id<FirstKey+12)){
            const wchar_t* keys[]={L"x",L"y",L"z",L"t",L"+",L"-",L"*",L"/",L"^",L"(",L")",L"sqrt("};
            auto s=id==Insert?ReadText(w(Tools)):std::wstring(keys[id-FirstKey]);
            if(id==Insert&&sel(Mode)==0)return;
            if(id==Insert&&sel(Mode)==1&&s==Tr(L"Library...",L"工具庫...")){
                ScientificLibrary::Picker lib{GetUILanguage()==UILanguage::TraditionalChinese,{}};
                for(int i=0;i<int(SendMessageW(w(Tools),CB_GETCOUNT,0,0));++i){
                    wchar_t name[64]{};
                    if(SendMessageW(w(Tools),CB_GETLBTEXTLEN,i,0)>=64)continue;
                    SendMessageW(w(Tools),CB_GETLBTEXT,i,LPARAM(name));
                    std::wstring call=name;if(!call.ends_with(L"("))continue;
                    bool two=call==L"beta("||call==L"logbeta("||call==L"perm("||call==L"comb("||call.starts_with(L"bessel");
                    auto category=i<15?L"Basic 基本":L"Special 特殊";
                    lib.items.push_back({100+i,category,call.substr(0,call.size()-1),call+(two?L"a,b)":L"x)"),category});
                }
                int choice=lib.open(h);if(!choice)return;
                set(Tools,choice-100);s=ReadText(w(Tools));
            }
            SetFocus(w(Expression));
            if(id==Insert){
                DWORD begin=0,end=0;
                SendMessageW(w(Expression),EM_GETSEL,WPARAM(&begin),LPARAM(&end));
                auto str=ReadText(w(Expression));
                if(begin==end&&begin<=str.size()){
                    size_t first=begin;
                    while(first&&((str[first-1]>=L'a'&&str[first-1]<=L'z')||str[first-1]==L'0'||str[first-1]==L'1'))--first;
                    if(s.starts_with(str.substr(first,begin-first)))SendMessageW(w(Expression),EM_SETSEL,first,end);
                }
            }
            SendMessageW(w(Expression),EM_REPLACESEL,TRUE,LPARAM(s.c_str()));
        }
    }
};
LRESULT CALLBACK Probe(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR ref){
    auto p=reinterpret_cast<Pane*>(ref);
    if(m==WM_MOUSEMOVE){
        RECT r{};GetClientRect(h,&r);int edge=Scale(h,18);
        if(r.right>2*edge){
            p->cursor=p->extent*std::clamp(double(GET_X_LPARAM(l)-edge)/(r.right-2*edge),0.,1.);
            p->text(Info,L"X = "+number(p->cursor)+L" "+p->marks.unit+L"    Y = "+number(p->value(p->cursor)));
            InvalidateRect(h,nullptr,FALSE);
        }
    }
    if(m==WM_LBUTTONDOWN){SetFocus(h);p->click(Pin);return 0;}
    if(m==WM_KEYDOWN&&w=='M'&&!(l&(1<<30))){p->click(Pin);return 0;}
    return DefSubclassProc(h,m,w,l);
}
LRESULT CALLBACK Proc(HWND h,UINT m,WPARAM wp,LPARAM lp){
    auto p=reinterpret_cast<Pane*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if(m==WM_CREATE){
        p=static_cast<Pane*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
        p->h=h;SetWindowLongPtrW(h,GWLP_USERDATA,LONG_PTR(p));
        try{p->init();SetWindowSubclass(p->w(Graph),Probe,1,DWORD_PTR(p));}catch(...){return -1;}
        return 0;
    }
    if(!p)return DefWindowProcW(h,m,wp,lp);
    try{
        switch(m){
        case WM_SIZE:p->layout();return 0;
        case WM_APP+74:
            if(p->opened!=p->host->live->Revision() && p->sel(Mode)!=4){
                p->invalidate();
                p->text(Info,Tr(L"Document changed. Reopen Math Pad.",L"文件已變更，請重新開啟數學編輯。"));
            }
            return 0;
        case WM_TIMER:if(p->task.valid()||p->test.valid())p->poll();return 0;
        case WM_DRAWITEM:if(wp==Graph){auto item=reinterpret_cast<DRAWITEMSTRUCT*>(lp);p->draw(item->hDC,item->rcItem);return TRUE;}break;
        case WM_COMMAND:{
            if(p->changing)return 0;
            int id=LOWORD(wp);
            if(HIWORD(wp)==BN_CLICKED){p->click(id);return 0;}
            if(HIWORD(wp)==CBN_SELCHANGE){
                p->invalidate();
                if(id==Dataset)p->columns();
                if(id==Mode){p->changing=true;p->mode();p->changing=false;}
                if(id==Tools&&p->sel(Mode)==3){
                    int k=p->sel(Tools);
                    p->text(Hint,!k?Tr(L"A × B · rows separated by ;",L"A × B · 分號分列"):
                        k==2?Tr(L"Values | probabilities (sum = 1)",L"數值 | 機率（總和為 1）"):
                        Tr(L"Values | weights · space separated",L"數值 | 權重 · 空格分隔"));
                }
                if(id==Tools&&p->sel(Mode)==2){
                    bool discrete=p->sel(Tools)>=4;
                    p->text(Hint,discrete?Tr(L"x   |   P(X=1)",L"x   |   成功機率 P(X=1)"):
                        Tr(L"x or probability   |   mean; SD",L"x 或機率   |   平均數; 標準差"));
                    auto args=ReadText(p->w(Output));
                    if(discrete!=(args.find(L';')==std::wstring::npos))
                        p->text(Output,discrete?L"0.5":L"0;1");
                    p->invalidate();
                }
                if(id==Tools&&p->sel(Mode)==0){
                    int k=p->sel(Tools);
                    p->text(Expression,k==1?L"x/(y/100)^2":k>=2?L"(x-y)/z":L"x");
                    p->text(Output,k==1?L"BMI":k>=2?L"Z":L"result");
                    p->text(Hint,k==1?L"x = kg   \u00b7   y = cm":k>=2?L"y = mean(x)   \u00b7   z = SD(x)":L"x, y, z, t");
                }
            }
            if(HIWORD(wp)==EN_CHANGE&&(id==Expression||id==Output||id==Unit)){
                p->invalidate();
                if(id==Expression&&p->sel(Mode)==1){
                    auto str=ReadText(p->w(Expression));
                    DWORD caret=0;
                    SendMessageW(p->w(Expression),EM_GETSEL,WPARAM(&caret),0);
                    if(caret<str.size())str.resize(caret);
                    auto start=str.find_last_not_of(L"abcdefghijklmnopqrstuvwxyz01");
                    auto token=str.substr(start==std::wstring::npos?0:start+1);
                    if(!token.empty())for(int i=0;i<int(SendMessageW(p->w(Tools),CB_GETCOUNT,0,0));++i){
                        wchar_t s[32]{};SendMessageW(p->w(Tools),CB_GETLBTEXT,i,LPARAM(s));
                        if(std::wstring_view(s).starts_with(token)){
                            p->set(Tools,i);p->text(Info,std::wstring(s)+L"x)   ·   Insert");break;
                        }
                    }
                }
            }
            return 0;}
        case WM_LBUTTONDOWN:{
            RECT r{};GetClientRect(h,&r);p->drag=GET_X_LPARAM(lp)<r.right/2?1:2;SetCapture(h);return 0;}
        case WM_MOUSEMOVE:if(GetCapture()==h){
            RECT r{};GetClientRect(h,&r);
            auto& width=p->drag==1?p->widthL:p->widthR;
            width=std::clamp(MulDiv(p->drag==1?GET_X_LPARAM(lp):r.right-GET_X_LPARAM(lp),96,GetDpiForWindow(h)),150,380);
            p->layout();return 0;}break;
        case WM_LBUTTONUP:if(GetCapture()==h)ReleaseCapture();return 0;
        case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:
            SetTextColor(HDC(wp),Current::Text);SetBkColor(HDC(wp),Current::Panel);SetDCBrushColor(HDC(wp),Current::Panel);
            return LRESULT(GetStockObject(DC_BRUSH));
        case WM_ERASEBKGND:{RECT r{};GetClientRect(h,&r);SetDCBrushColor(HDC(wp),Current::Background);
            FillRect(HDC(wp),&r,HBRUSH(GetStockObject(DC_BRUSH)));return 1;}
        case WM_NCDESTROY:p->stop.request_stop();KillTimer(h,1);SetWindowLongPtrW(h,GWLP_USERDATA,0);if(p->owned)delete p;break;
        }
    }catch(const std::exception& e){p->text(Info,Wide(e.what()));return 0;}
    return DefWindowProcW(h,m,wp,lp);
}
void Open(State& state){
    if(GetDlgItem(state.window,491))return;
    for(auto& [_,draft]:state.drafts)if(draft.dirty){Message(state,Tr(L"Apply or discard drafts first",L"\u8acb\u5148\u5957\u7528\u6216\u6368\u68c4\u8349\u7a3f"));return;}
    if(auto cached=GetDlgItem(state.window,492)){
        auto pane=reinterpret_cast<Pane*>(GetWindowLongPtrW(cached,GWLP_USERDATA));
        if(pane && pane->compatible()){pane->activate();return;}
        DestroyWindow(cached);
    }
    WNDCLASSW wc{};wc.lpfnWndProc=Proc;wc.hInstance=GetModuleHandleW(nullptr);
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));wc.lpszClassName=L"BasicSResearchPad";
    RegisterClassW(&wc);
    auto p=std::make_unique<Pane>();p->host=&state;
    RECT r{};GetClientRect(state.window,&r);
    auto h=CreateWindowExW(WS_EX_CONTROLPARENT,wc.lpszClassName,L"Math Pad",WS_CHILD|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,
        0,0,r.right,r.bottom,state.window,HMENU(491),wc.hInstance,p.get());
    if(h){
        p->owned=true;p.release()->activate();
    }
}
}
