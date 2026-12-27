// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Workflow/WorkspaceAppearance.h"
#include <algorithm>
#include <cwctype>
#include <stdexcept>
namespace ScientificLibrary {
struct Entry {
    int command;
    std::wstring group,title,detail,search;
};
struct Picker {
    bool zh;
    std::vector<Entry> items;
    std::vector<std::wstring> groups;
    LPCWSTR caption{},accept{};
    static std::wstring lower(std::wstring s){
        for(auto& c:s)c=wchar_t(std::towlower(c));
        return s;
    }
    static INT_PTR CALLBACK dialog(HWND h,UINT msg,WPARAM w,LPARAM l){
        using namespace Workflow::WorkspaceUI;
        if(msg==WM_INITDIALOG)SetWindowLongPtrW(h,DWLP_USER,l);
        auto self=reinterpret_cast<Picker*>(GetWindowLongPtrW(h,DWLP_USER));
        if(!self)return FALSE;
        auto left=GetDlgItem(h,40),list=GetDlgItem(h,42);
        auto selected=[&]()->const Entry*{
            auto i=SendMessageW(list,LB_GETCURSEL,0,0);
            if(i==LB_ERR)return nullptr;
            auto k=SendMessageW(list,LB_GETITEMDATA,i,0);
            return size_t(k)<self->items.size()?&self->items[k]:nullptr;
        };
        try{
            auto update=[&]{
                auto e=selected();
                if(auto icon=GetDlgItem(h,47))InvalidateRect(icon,nullptr,FALSE);
                EnableWindow(GetDlgItem(h,IDOK),e!=nullptr);
                SetDlgItemTextW(h,43,e?(e->title+L"\r\n\r\n"+e->detail).c_str():(self->zh?L"找不到符合的項目":L"No matching tools"));
            };
            auto rebuild=[&]{
                int g=int(SendMessageW(left,LB_GETCURSEL,0,0));
                wchar_t text[128]{};GetDlgItemTextW(h,41,text,128);
                auto q=lower(text);
                SendMessageW(list,WM_SETREDRAW,FALSE,0);SendMessageW(list,LB_RESETCONTENT,0,0);
                for(size_t i=0;i<self->items.size();i++){
                    auto& e=self->items[i];
                    if(g>0&&self->groups.at(g-1)!=e.group)continue;
                    if(!q.empty()&&lower(e.title+L" "+e.group+L" "+e.detail+L" "+e.search).find(q)==std::wstring::npos)continue;
                    auto n=SendMessageW(list,LB_ADDSTRING,0,LPARAM(e.title.c_str()));
                    if(n>=0)SendMessageW(list,LB_SETITEMDATA,n,i);
                }
                SendMessageW(list,LB_SETCURSEL,0,0);SendMessageW(list,WM_SETREDRAW,TRUE,0);
                InvalidateRect(list,nullptr,TRUE);update();
            };
            if(msg==WM_INITDIALOG){
                bool zh=self->zh;
                SetWindowTextW(h,self->caption?self->caption:zh?L"Basic_S  ·  科學工具庫":L"Basic_S  ·  Scientific library");
                auto add=[&](int id,LPCWSTR cls,LPCWSTR label,int x,int y,int width,int height,DWORD style=0){
                    RECT r{x,y,x+width,y+height};MapDialogRect(h,&r);
                    auto a=CreateWindowExW(0,cls,label,WS_VISIBLE|WS_CHILD|style,r.left,r.top,r.right-r.left,r.bottom-r.top,
                        h,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
                    if(!a)throw std::runtime_error("Library control");
                    Native::ApplyControl(a);return a;
                };
                auto ls=WS_TABSTOP|WS_VSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_BORDER;
                add(44,L"STATIC",zh?L"分類":L"Category",10,10,105,15);
                add(45,L"STATIC",zh?L"搜尋":L"Search",126,10,42,15);
                add(46,L"STATIC",zh?L"參數與條件":L"Parameters and limits",320,10,154,15);
                left=add(40,L"LISTBOX",L"",10,32,110,156,ls);
                list=add(42,L"LISTBOX",L"",126,32,186,156,ls);
                bool gallery=!self->items.empty()&&self->items.front().command==529;
                add(43,L"STATIC",L"",320,32,155,gallery?103:156,SS_NOPREFIX);
                if(gallery){
                    add(47,L"STATIC",L"",320,136,155,38,SS_OWNERDRAW);
                    add(48,L"STATIC",zh?L"圖例示意 · 非計算結果":L"Illustration only",320,175,155,15);
                }
                auto search=add(41,L"EDIT",L"",168,6,144,19,WS_TABSTOP|ES_AUTOHSCROLL|WS_BORDER);
                SendMessageW(search,EM_SETLIMITTEXT,127,0);
                add(IDOK,L"BUTTON",self->accept?self->accept:zh?L"使用":L"Use",320,196,74,19,BS_DEFPUSHBUTTON|WS_TABSTOP);
                add(IDCANCEL,L"BUTTON",zh?L"取消":L"Cancel",400,196,75,19,WS_TABSTOP);
                SendMessageW(left,LB_ADDSTRING,0,LPARAM(zh?L"全部":L"All"));
                for(auto& e:self->items)if(std::find(self->groups.begin(),self->groups.end(),e.group)==self->groups.end()){
                    self->groups.push_back(e.group);SendMessageW(left,LB_ADDSTRING,0,LPARAM(e.group.c_str()));
                }
                SendMessageW(left,LB_SETCURSEL,0,0);rebuild();SetFocus(search);return FALSE;
            }
            if(msg==WM_DRAWITEM&&w==47){
                auto di=reinterpret_cast<DRAWITEMSTRUCT*>(l);auto dc=di->hDC;auto box=di->rcItem;
                int saved=SaveDC(dc);if(!saved)return FALSE;
                SetDCBrushColor(dc,Current::Input);FillRect(dc,&box,HBRUSH(GetStockObject(DC_BRUSH)));
                SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,Current::Text);
                SelectObject(dc,GetStockObject(DC_BRUSH));SetDCBrushColor(dc,Current::Text);
                auto pt=[&](int x,int y){return POINT{box.right*x/100,box.bottom*(100-y)/100};};
                auto draw=[&](std::initializer_list<POINT> points){Polyline(dc,points.begin(),int(points.size()));};
                auto e=selected();
                if(e)switch(e->command){
                    case 524:case 525:draw({pt(22,12),pt(50,88),pt(78,12),pt(22,12)});break;
                    case 529:draw({pt(8,10),pt(22,16),pt(40,32),pt(55,48),pt(68,70),pt(74,91)});
                        draw({pt(40,32),pt(39,60),pt(36,92)});break;
                    case 520:case 521:draw({pt(6,9),pt(13,42),pt(22,62),pt(35,74),pt(54,81),pt(94,86)});
                        if(e->command==521)draw({pt(6,9),pt(20,35),pt(35,52),pt(55,67),pt(94,76)});break;
                    case 541:for(int i=1;i<16;i++)draw({pt(i*6,10),pt(i*6,i==4?90:i==10?58:18)});break;
                    case 542:case 543:for(int i=0;i<23;i++){
                        int k=i-11;auto p=pt(50+4*k,12+(e->command==543?k*k/2:23)+(i*31)%22);
                        Ellipse(dc,p.x-2,p.y-2,p.x+3,p.y+3);
                    }break;
                    case 540:draw({pt(6,90),pt(19,22),pt(33,68),pt(47,39),pt(61,56),pt(75,47),pt(94,51)});break;
                    case 544:draw({pt(5,80),pt(27,30),pt(43,10),pt(66,45),pt(94,89)});break;
                    default:draw({pt(5,13),pt(40,20),pt(55,32),pt(68,49),pt(80,70),pt(92,92)});break;
                }
                RestoreDC(dc,saved);return TRUE;
            }
            if(msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLORDLG||msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX){
                auto dc=HDC(w);auto bg=msg==WM_CTLCOLORLISTBOX||msg==WM_CTLCOLOREDIT?Current::Input:Current::Panel;
                SetTextColor(dc,Current::Text);SetBkColor(dc,bg);SetDCBrushColor(dc,bg);return INT_PTR(GetStockObject(DC_BRUSH));
            }
            if(msg==WM_COMMAND){
                int id=LOWORD(w),code=HIWORD(w);
                if(id==IDCANCEL){EndDialog(h,0);return TRUE;}
                if(id==IDOK||(id==42&&code==LBN_DBLCLK)){if(auto e=selected())EndDialog(h,e->command);return TRUE;}
                if((id==41&&code==EN_CHANGE)||(id==40&&code==LBN_SELCHANGE)){rebuild();return TRUE;}
                if(id==42&&code==LBN_SELCHANGE){update();return TRUE;}
            }
        }catch(...){EndDialog(h,0);return TRUE;}
        return FALSE;
    }
    int open(HWND owner){
        groups.clear();
        struct alignas(4) Template {DLGTEMPLATE d;WORD menu,cls,title;} t{};
        t.d.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
        t.d.cx=485;t.d.cy=224;
        auto result=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&t.d,owner,dialog,LPARAM(this));
        return result>2?int(result):0;
    }
};
}
