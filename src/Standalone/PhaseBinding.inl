// SPDX-License-Identifier: GPL-3.0-only
struct PhaseChoice {
    const Application::DatasetRecord* source;
    ScientificData::Models::PhaseBinding binding;
};
INT_PTR CALLBACK PhaseDialog(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    using namespace Workflow::WorkspaceUI;
    using namespace ScientificData::Models;
    if(msg==WM_INITDIALOG)SetWindowLongPtrW(h,DWLP_USER,lp);
    auto p=reinterpret_cast<PhaseChoice*>(GetWindowLongPtrW(h,DWLP_USER));
    if(!p)return FALSE;
    if(msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLORDLG||msg==WM_CTLCOLOREDIT)return ReplaceDialog(h,msg,wp,lp);
    try{
        auto& r=*p->source;
        auto& cols=r.dataset.columns;
        if(msg==WM_INITDIALOG){
            SetWindowTextW(h,Tr(L"Phase diagram · observed T–P",L"相圖 · 實測溫度與壓力"));
            auto add=[&](int id,const wchar_t* cls,const wchar_t* title,int x,int y,int w,int height,DWORD flags=0){
                RECT rect{x,y,x+w,y+height};MapDialogRect(h,&rect);
                auto control=CreateWindowExW(0,cls,title,WS_VISIBLE|WS_CHILD|flags,rect.left,rect.top,
                    rect.right-rect.left,rect.bottom-rect.top,h,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
                if(!control)throw std::runtime_error("Control");
                Native::ApplyControl(control);return control;
            };
            auto title=r.displayName+L"  @"+std::to_wstring(r.revision)+L"   ·   n = "+std::to_wstring(r.dataset.rows.size());
            add(10,L"STATIC",title.c_str(),10,7,340,15,SS_NOPREFIX|SS_ENDELLIPSIS);

            const wchar_t* roles[]={Tr(L"Temperature",L"溫度"),Tr(L"Pressure",L"壓力"),
                Tr(L"Boundary ID",L"相界識別"),Tr(L"T unit",L"溫度單位"),Tr(L"P unit",L"壓力單位"),Tr(L"P scale",L"壓力刻度")};
            for(int k=0;k<6;++k){
                int y=26+k*23;
                add(11+k,L"STATIC",roles[k],10,y,92,16,SS_CENTERIMAGE);
                auto box=add(30+k,L"COMBOBOX",L"",106,y,244,134,CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP);
                int suggestion=0,candidates=0;
                auto item=[&](const std::wstring& label,int id){
                    auto j=SendMessageW(box,CB_ADDSTRING,0,LPARAM(label.c_str()));
                    require(j>=0&&SendMessageW(box,CB_SETITEMDATA,j,id)!=CB_ERR,"Phase list");
                };
                if(k<3){
                    item(k==2?Tr(L"Single boundary",L"單一相界"):Tr(L"Select a column",L"選取欄位"),-1);
                    for(int i=0;i<int(cols.size());++i){
                        auto& c=cols[i];
                        if(k<2&&!modelNumeric(c))continue;
                        if(k==2&&modelNumeric(c)&&c.valueType!=DataModel::DatasetValueType::Int64)continue;
                        bool hint=k==2?boundaryColumn(c):k==0?phaseKey(c.displayName)=="temperaturek":phaseKey(c.displayName)=="pressurepa";
                        if(hint){++candidates;suggestion=int(SendMessageW(box,CB_GETCOUNT,0,0));}
                        item(Wide(c.displayName)+L"  ["+Wide(c.id)+L"]",i);
                    }
                }else if(k==3){item(L"K",0);item(L"°C",1);}
                else if(k==4){int i=0;for(auto u:{L"Pa",L"kPa",L"MPa",L"bar",L"atm"})item(u,i++);}
                else{item(Tr(L"Linear",L"線性"),0);item(Tr(L"Log scale · Pa",L"對數刻度 · Pa"),1);}
                SendMessageW(box,CB_SETCURSEL,candidates==1?suggestion:0,0);
            }
            add(17,L"STATIC",Tr(L"Connect only within each ID. No equilibrium inferred. Check units before creating a phase diagram.",L"依相界分組連線，不推算相平衡。請核對溫度與壓力單位。"),10,165,340,28);
            add(36,L"BUTTON",Tr(L"Interpret ID prefixes: Point: / Region: / Path:",L"依識別前綴指定特殊點 Point:、相區 Region:、路徑 Path:"),10,193,340,18,BS_AUTOCHECKBOX|WS_TABSTOP);
            add(IDOK,L"BUTTON",Tr(L"Create snapshot",L"建立快照"),144,218,110,18,BS_DEFPUSHBUTTON|WS_TABSTOP);
            add(IDCANCEL,L"BUTTON",Tr(L"Cancel",L"取消"),260,218,90,18,WS_TABSTOP);
            return TRUE;
        }
        if(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL){EndDialog(h,IDCANCEL);return TRUE;}
        if(msg==WM_COMMAND&&LOWORD(wp)==IDOK){
            auto index=[&](int k){return int(SendDlgItemMessageW(h,k,CB_GETITEMDATA,SendDlgItemMessageW(h,k,CB_GETCURSEL,0,0),0));};
            int t=index(30),q=index(31),g=index(32);
            if(g<0&&std::any_of(cols.begin(),cols.end(),boundaryColumn)){
                MessageBoxW(h,Tr(L"Select the boundary column to avoid joining unrelated curves.",L"請指定相界欄位，避免跨相界連線。"),L"Basic_S",MB_ICONWARNING);return TRUE;
            }
            if(t<0||q<0||t==q||t==g||q==g){
                MessageBoxW(h,Tr(L"Select distinct T, P and optional boundary columns.",L"請分別指定不同的溫度、壓力與選用相界欄位。"),L"Basic_S",MB_ICONWARNING);return TRUE;
            }
            const char* units[]={"Pa","kPa","MPa","bar","atm"};
            require(index(34)>=0&&index(34)<5,"Pressure unit");
            p->binding={cols.at(t).id,cols.at(q).id,g<0?"":cols.at(g).id,index(33)?"C":"K",units[index(34)],index(35)==1};
            p->binding.roles=IsDlgButtonChecked(h,36)==BST_CHECKED;
            EndDialog(h,IDOK);return TRUE;
        }
    }catch(...){EndDialog(h,IDCANCEL);return TRUE;}
    return FALSE;
}
