// SPDX-License-Identifier: GPL-3.0-only
INT_PTR CALLBACK SignalOptions(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    using namespace Workflow::WorkspaceUI;
    using namespace ScientificData::Models;
    if(msg==WM_INITDIALOG)SetWindowLongPtrW(h,DWLP_USER,lp);
    auto p=reinterpret_cast<PairBinding*>(GetWindowLongPtrW(h,DWLP_USER));
    if(!p)return FALSE;
    if(msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLORDLG||msg==WM_CTLCOLOREDIT)return ReplaceDialog(h,msg,wp,lp);
    bool band=p->tool==PairTool::Band;
    if(msg==WM_INITDIALOG){
        SetWindowTextW(h,band?L"Periodic band · 頻帶濾波":L"STFT · 時頻譜");
        auto add=[&](int id,LPCWSTR cls,LPCWSTR text,RECT r,DWORD style){
            MapDialogRect(h,&r);
            Native::ApplyControl(CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|style,r.left,r.top,r.right-r.left,r.bottom-r.top,
                h,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr));
        };
        add(10,L"STATIC",band?Tr(L"Low Hz   High Hz (0 = Nyquist)   Decimation (1 = original rate)",
            L"下限 Hz　上限 Hz（0 為奈奎斯特）　降採樣倍率（1 保持原速率）"):
            Tr(L"Window length (power of two)   Hop in samples",L"視窗長度（2 的冪）　步幅（樣本數）"),{10,8,325,38},0);
        add(33,L"EDIT",band?L"0 0 1":L"256 128",{10,40,325,59},WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
        add(IDOK,L"BUTTON",Tr(L"Create dataset",L"建立資料集"),{130,75,235,96},WS_TABSTOP|BS_DEFPUSHBUTTON);
        add(IDCANCEL,L"BUTTON",Tr(L"Cancel",L"取消"),{240,75,325,96},WS_TABSTOP);return TRUE;
    }
    if(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL){EndDialog(h,IDCANCEL);return TRUE;}
    if(msg==WM_COMMAND&&LOWORD(wp)==IDOK){
        std::wistringstream ss(ReadText(GetDlgItem(h,33)));ss.imbue(std::locale::classic());
        if(band)ss>>p->lower>>p->upper>>p->stride;else ss>>p->block>>p->hop;
        if(ss&&(ss>>std::ws).eof())EndDialog(h,IDOK);
        else MessageBoxW(h,Tr(L"Check parameters",L"請檢查參數"),L"Basic_S",MB_ICONWARNING);
        return TRUE;
    }
    return FALSE;
}
constexpr LPCWSTR experimentTitles[]={
    L"Σ · Recurrence / series 遞迴與級數",L"Π · Finite product 有限連乘",
    L"2D · Scalar field 純量場",L"2D · Vector field 向量場",
    L"3D · Scalar field 純量場",L"3D · Vector field 向量場",
    L"RK4 · Streamline 流線",L"∭ · Box integral 體積分",L"Outward flux · 立方體外向通量",L"CCW circulation · 逆時針環流",L"XY patch · 平面面積分",
    L"Taylor / Maclaurin · 泰勒近似",L"Fourier series · 傅立葉級數",
    L"Heat PDE · 熱擴散與線性衰減",L"Wave PDE · 波動方程",L"Poisson PDE · 穩態場"
};
INT_PTR CALLBACK ExperimentDialog(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    using namespace Workflow::WorkspaceUI;
    using namespace ScientificData::Calculus;
    if(msg==WM_INITDIALOG)SetWindowLongPtrW(h,DWLP_USER,lp);
    auto p=reinterpret_cast<ExperimentSpec*>(GetWindowLongPtrW(h,DWLP_USER));
    if(!p)return FALSE;
    if(msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLORDLG||msg==WM_CTLCOLOREDIT)return ReplaceDialog(h,msg,wp,lp);
    const bool terms=p->terms(),line=p->mode==Experiment::Stream,box=p->mode>=Experiment::Volume;
    bool expansion=p->expansion(),harmonic=p->mode==Experiment::Harmonics;
    const bool sim=p->mode>=Experiment::Heat,steady=p->mode==Experiment::Poisson,heat=p->mode==Experiment::Heat;
    int count=sim?(steady?1:2):expansion||terms||p->mode==Experiment::Circulation?2:p->components();
    try{
        if(msg==WM_INITDIALOG){
            SetWindowTextW(h,experimentTitles[int(p->mode)]);
            auto add=[&](int id,LPCWSTR cls,LPCWSTR title,int x,int y,int w,int height,DWORD flags=0){
                RECT r{x,y,x+w,y+height};MapDialogRect(h,&r);
                auto c=CreateWindowExW(0,cls,title,WS_VISIBLE|WS_CHILD|flags,r.left,r.top,r.right-r.left,r.bottom-r.top,
                    h,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
                if(!c)throw std::runtime_error("Control");
                Native::ApplyControl(c);
                if(id>=30&&id<=33)SendMessageW(c,EM_SETLIMITTEXT,256,0);
            };
            add(10,L"STATIC",sim?Tr(L"Unit square, cell centres, dimensionless. Use x and y. Save every N steps, 0 = final only.",L"單位正方形，無因次格心值。可使用 x、y。保存間隔 0 表示只保留終值。"):expansion?(harmonic?Tr(L"Mean, then cos/sin pairs. Argument x - center in radians.",L"平均值後依序輸入餘弦、正弦係數對。x 減中心，弧度。"):
                Tr(L"Ascending coefficients f^(n)(center) / n!  ·  Center 0 for Maclaurin.",L"依升冪輸入中心點各階導數除以階乘。中心為 0 即麥克勞林。")):terms?Tr(L"x = index from 0, y = prior term, z = argument. Reference uses z only.",
                L"x 自 0 起算，y 為前一項，z 為自變數。參考式只使用 z。"):
                Tr(L"Use x, y, z, t. Example: a*x+y;a=2. In 2D z=0. Frozen time t.",
                L"可用 x、y、z、t，例如 a*x+y;a=2。二維時 z=0，時間 t 固定。"),10,9,340,24);
            LPCWSTR defaults[]={L"-y",L"x",L"0"};
            if(p->mode==Experiment::Flux){defaults[0]=L"x";defaults[1]=L"y";defaults[2]=L"z";}
            for(int i=0;i<count;i++){
                add(20+i,L"STATIC",sim?(steady?L"Δu = f":i==0?Tr(L"Initial u",L"初始場"):heat?Tr(L"Source",L"來源項"):Tr(L"Velocity",L"初速度")):expansion?(i?Tr(L"Coefficients",L"係數"):L"f(x)"):terms?(i?Tr(L"Reference?",L"參考式（選填）"):Tr(L"Term",L"項公式")):
                    count==1?L"f":i==0?L"U":i==1?L"V":L"W",10,36+23*i,75,16);
                add(30+i,L"EDIT",sim?(i?L"0":L"sin(3.141592653589793*x)*sin(3.141592653589793*y)"):expansion?(i?(harmonic?L"0 0 1":L"0 1 0 -0.16666666666666666"):L"sin(x)"):terms?(i?L"z":L"y/2"):count==1?L"x*x+y*y+z*z":defaults[i],
                    87,34+23*i,262,18,WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
            }
            if(sim&&!steady){
                add(34,L"STATIC",Tr(L"Save stride",L"保存間隔"),10,83,73,16);
                add(35,L"EDIT",heat?L"10":L"5",87,80,38,18,WS_BORDER|WS_TABSTOP|ES_NUMBER);
                SendDlgItemMessageW(h,35,EM_SETLIMITTEXT,8,0);
                add(36,L"COMBOBOX",L"",130,80,130,95,CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL);
                for(auto name:{heat?Tr(L"Explicit Euler",L"顯式 Euler"):Tr(L"Central wave",L"波動中心差分"),Tr(L"Implicit Euler",L"隱式 Euler"),L"Crank-Nicolson"}){
                    SendDlgItemMessageW(h,36,CB_ADDSTRING,0,LPARAM(name));
                    if(!heat)break;
                }
                SendDlgItemMessageW(h,36,CB_SETCURSEL,0,0);
                add(37,L"BUTTON",Tr(L"Auto scale",L"自動色階"),264,80,87,18,WS_TABSTOP|BS_AUTOCHECKBOX);
            }
            add(15,L"STATIC",steady?Tr(L"N   CG limit   relative tolerance",L"N　迭代上限　相對容差"):heat?Tr(L"N   Steps   dt   D   Boundary   Decay",L"N　步數　dt　擴散係數　邊界　衰減率"):sim?Tr(L"N   Steps   dt   Speed   Boundary",L"N　步數　dt　波速　邊界"):expansion?Tr(L"Lower   Upper   Points   Center",L"下界　上界　點數　中心"):terms?Tr(L"Max terms   Seed   Tolerance (0 = fixed)   z",L"最大項數　初始前項　容差（0 為固定項數）　z"):
                line?Tr(L"Seed x y z   Step   Steps   t",L"起點 x y z　步長　步數　t"):
                box?Tr(L"Lower   Upper   N per axis   t",L"各軸下界　上界　每軸格數　t"):
                Tr(L"Lower   Upper   N per axis   Difference step   t",L"各軸下界　上界　每軸點數　差分步長　t"),10,107,340,15);
            add(33,L"EDIT",steady?L"32 500 1e-8":heat?L"32 100 0.0001 1 0 0":sim?L"32 25 0.01 1 0":expansion?L"-3 3 301 0":terms?L"20 2 0 2":line?L"1 0 0 0.01 628 0":box?L"0 1 32 0":L"-1 1 15 0.001 0",
                10,123,339,18,WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
            add(16,L"STATIC",steady?Tr(L"Zero Dirichlet on all faces. Solve Laplacian(u) = f.",L"四邊固定為零，解 Δu = f。"):sim?Tr(L"Boundary: 0 fixed zero, 1 zero normal derivative, 2 periodic. Reduce dt if unstable.",L"邊界 0 固定零、1 零法向導數、2 週期。不穩定時請減小 dt。"):expansion?Tr(L"Supply coefficients explicitly, separated by spaces. No fitting.",L"請以空格分隔，自行提供係數。此工具不執行擬合。"):terms?Tr(L"8 small updates may stop the calculation. This does not prove convergence.",
                L"連續八次小變化可提前停止，僅是數值跡象，不能證明收斂。"):
                p->mode==Experiment::Area||p->mode==Experiment::Circulation?Tr(L"XY square at z=0, viewed from +z. Midpoint rule.",L"z=0 的 XY 正方形，由 +z 俯視。中點法。"):
                box?Tr(L"Midpoint rule. Grid change is not an error bound.",L"中點法。網格加密差異不是誤差上界。"):
                line?Tr(L"Fixed step RK4. Parameter is not arc length.",L"固定步長 RK4，參數不是弧長。"):
                Tr(L"Centered differences need a valid formula one step beyond the grid.",L"中央差分要求網格外再延伸一步仍在公式定義域內。"),10,149,339,25);
            add(IDOK,L"BUTTON",Tr(L"Create dataset",L"建立資料集"),154,179,108,20,WS_TABSTOP|BS_DEFPUSHBUTTON);
            add(IDCANCEL,L"BUTTON",Tr(L"Cancel",L"取消"),270,179,79,20,WS_TABSTOP);
            return TRUE;
        }
        if(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL){EndDialog(h,IDCANCEL);return TRUE;}
        if(msg==WM_COMMAND&&LOWORD(wp)==IDOK){
            for(int i=0;i<count;i++){
                auto& f=p->formulas[i];f=ReadText(GetDlgItem(h,30+i));
                if(!(expansion&&i==1)&&!(terms&&i==1&&f.empty()))expression(f,sim?3:expansion?1:terms?(i?4:7):15);
            }
            p->options=ReadText(GetDlgItem(h,33));
            if(sim&&!steady){
                auto stride=ReadText(GetDlgItem(h,35));
                if(stride.empty())throw std::invalid_argument("stride");
                p->options+=L" "+stride+L" "+std::to_wstring(SendDlgItemMessageW(h,36,CB_GETCURSEL,0,0))+
                    (IsDlgButtonChecked(h,37)==BST_CHECKED?L" 1":L" 0");
            }
            EndDialog(h,IDOK);return TRUE;
        }
    }catch(...){
        if(msg==WM_INITDIALOG)EndDialog(h,IDCANCEL);
        else MessageBoxW(h,Tr(L"Check formula syntax.",L"請檢查公式語法。"),L"Basic_S",MB_ICONWARNING);
        return TRUE;
    }
    return FALSE;
}
