#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Workflow/WorkflowWorkspaceUI.h"
#include "Standalone/UIMotion.h"
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <vector>
#include <memory>
#include <string>

namespace Workflow::WorkspaceUI::Native {
inline constexpr UINT AppearanceChanged = WM_APP + 0x3A1;
inline constexpr UINT_PTR StyleSubclass = 0xBA51;
inline constexpr UINT_PTR RootSubclass = 0xBA52;
inline constexpr wchar_t FontProperty[] = L"BasicS.Appearance.Font";
inline constexpr wchar_t DpiProperty[] = L"BasicS.Appearance.Dpi";
inline constexpr wchar_t RootProperty[] = L"BasicS.Appearance.Root";
inline Standalone::UIMotion::Preference motion = Standalone::UIMotion::Preference::Normal;
inline Standalone::UIMotion::Preference MotionPreference() noexcept {
    BOOL enabled=TRUE;
    if(SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enabled,0) && !enabled)
        return Standalone::UIMotion::Preference::Disabled;
    return motion;
}
inline const wchar_t* ThemeName() noexcept {
    return Current::theme==ThemeMode::Dark?L"DarkMode_Explorer":L"Explorer";
}
// Keep the exterior in the parent surface; RoundRect dimensions are diameters.
inline void DrawRoundedSurface(HDC dc, const RECT& bounds, int dpi,
    COLORREF fill, COLORREF border, COLORREF exterior=Current::Panel) {
    SetDCBrushColor(dc,exterior);
    FillRect(dc,&bounds,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    const auto pen=CreatePen(PS_SOLID,(std::max)(1,Scale(1,dpi)),border);
    const auto brush=CreateSolidBrush(fill);
    const auto oldPen=SelectObject(dc,pen),oldBrush=SelectObject(dc,brush);
    RoundRect(dc,bounds.left,bounds.top,bounds.right,bounds.bottom,Scale(12,dpi),Scale(12,dpi));
    SelectObject(dc,oldBrush);SelectObject(dc,oldPen);
    DeleteObject(brush);DeleteObject(pen);
}
enum class LineIcon { Data,Chart,Analysis,Animation,Presentation,Workflow,MindMap,Dashboard,Model };
inline void DrawLineIcon(HDC dc,RECT area,LineIcon icon,COLORREF color) {
    const int saved=SaveDC(dc);
    const auto pen=CreatePen(PS_SOLID,(std::max)(1,static_cast<int>((area.right-area.left)/12)),color);
    SelectObject(dc,pen);SelectObject(dc,GetStockObject(NULL_BRUSH));
    const auto x=[&](int v){return area.left+MulDiv(v,area.right-area.left,20);};
    const auto y=[&](int v){return area.top+MulDiv(v,area.bottom-area.top,20);};
    const auto line=[&](int a,int b,int c,int d){MoveToEx(dc,x(a),y(b),nullptr);LineTo(dc,x(c),y(d));};
    const auto box=[&](int a,int b,int c,int d){Rectangle(dc,x(a),y(b),x(c),y(d));};
    switch(icon) {
    case LineIcon::Model:line(1,11,4,11);line(4,11,7,17);line(7,17,11,3);line(11,3,19,3);line(12,9,18,15);line(18,9,12,15);break;
    case LineIcon::Data:box(2,3,18,17);line(2,8,18,8);line(8,3,8,17);line(2,12,18,12);break;
    case LineIcon::Chart:line(2,17,18,17);box(4,10,7,17);box(9,5,12,17);box(14,8,17,17);break;
    case LineIcon::Analysis:line(2,3,2,17);line(2,17,18,17);line(4,13,8,9);line(8,9,12,11);line(12,11,18,4);break;
    case LineIcon::Animation:line(6,3,17,10);line(17,10,6,17);line(6,17,6,3);break;
    case LineIcon::Presentation:box(2,3,18,17);line(3,15,8,10);line(8,10,12,14);line(12,14,17,8);Ellipse(dc,x(5),y(5),x(8),y(8));break;
    case LineIcon::Workflow:box(1,7,6,13);box(14,7,19,13);line(6,10,14,10);line(10,7,14,10);line(14,10,10,13);break;
    case LineIcon::MindMap:box(1,8,6,13);box(14,2,19,7);box(14,14,19,19);line(6,10,10,10);line(10,4,10,16);line(10,4,14,4);line(10,16,14,16);break;
    case LineIcon::Dashboard:box(2,2,9,9);box(12,2,19,9);box(2,12,9,19);box(12,12,19,19);break;
    }
    RestoreDC(dc,saved);DeleteObject(pen);
}
// UI-thread-owned buffer: allocate only when client dimensions change.
class PaintBuffer {
    HDC dc_{}; HBITMAP bitmap_{}; HGDIOBJ original_{}; int width_{},height_{};
public:
    PaintBuffer()=default;
    PaintBuffer(const PaintBuffer&)=delete;
    PaintBuffer& operator=(const PaintBuffer&)=delete;
    ~PaintBuffer(){Reset();}
    void Reset() noexcept {
        if(dc_&&original_)SelectObject(dc_,original_);
        if(bitmap_)DeleteObject(bitmap_);
        if(dc_)DeleteDC(dc_);
        dc_=nullptr;bitmap_=nullptr;original_=nullptr;width_=height_=0;
    }
    HDC Ensure(HDC target,int width,int height) {
        width=(std::max)(1,width);height=(std::max)(1,height);
        if(dc_&&width==width_&&height==height_)return dc_;
        Reset();dc_=CreateCompatibleDC(target);
        if(dc_)bitmap_=CreateCompatibleBitmap(target,width,height);
        if(!bitmap_){Reset();return nullptr;}
        original_=SelectObject(dc_,bitmap_);width_=width;height_=height;
        return dc_;
    }
};
inline void ApplyControl(HWND control);
inline BOOL CALLBACK ApplyChild(HWND control,LPARAM) { ApplyControl(control);return TRUE; }
inline void ApplyTree(HWND root) {
    EnumChildWindows(root,ApplyChild,0);
    RedrawWindow(root,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
struct DialogMotion {
    Standalone::UIMotion::Value opacity;
    bool layered=false;
};
inline void FinishDialogMotion(HWND window,DialogMotion& state) {
    state.opacity.Cancel(true);KillTimer(window,0xBA54);
    if(state.layered) {
        SetLayeredWindowAttributes(window,0,255,LWA_ALPHA);
        SetWindowLongPtrW(window,GWL_EXSTYLE,GetWindowLongPtrW(window,GWL_EXSTYLE)&~WS_EX_LAYERED);
        state.layered=false;
    }
}
inline LRESULT CALLBACK RootProcedure(HWND window,UINT message,WPARAM w,LPARAM l,
    UINT_PTR,DWORD_PTR data) {
    auto* animation=reinterpret_cast<DialogMotion*>(data);
    if(message==WM_SHOWWINDOW&&w&&animation) {
        const auto style=GetWindowLongPtrW(window,GWL_EXSTYLE);
        if((style&WS_EX_DLGMODALFRAME)&&!(style&WS_EX_LAYERED)&&MotionPreference()!=Standalone::UIMotion::Preference::Disabled) {
            animation->layered=true;
            SetWindowLongPtrW(window,GWL_EXSTYLE,style|WS_EX_LAYERED);
            SetLayeredWindowAttributes(window,0,0,LWA_ALPHA);
            animation->opacity.Start(0,255,Standalone::UIMotion::NowMilliseconds(),200,
                Standalone::UIMotion::Easing::EaseOut,MotionPreference(),Standalone::UIMotion::Kind::Feedback);
            if(!SetTimer(window,0xBA54,15,nullptr))FinishDialogMotion(window,*animation);
        }
    }
    if(message==WM_TIMER&&w==0xBA54&&animation) {
        const auto value=animation->opacity.Sample(Standalone::UIMotion::NowMilliseconds());
        SetLayeredWindowAttributes(window,0,static_cast<BYTE>(value),LWA_ALPHA);
        if(!animation->opacity.Active()||MotionPreference()==Standalone::UIMotion::Preference::Disabled)FinishDialogMotion(window,*animation);
        return 0;
    }
    if(animation&&(message==AppearanceChanged||message==WM_SETTINGCHANGE||message==WM_NCDESTROY||message==WM_DPICHANGED))FinishDialogMotion(window,*animation);
    if(message==AppearanceChanged) {
        SendMessageW(window,WM_THEMECHANGED,0,0);
        ApplyTree(window);
        RECT client{};GetClientRect(window,&client);
        SendMessageW(window,WM_SIZE,SIZE_RESTORED,MAKELPARAM(client.right,client.bottom));
        return 0;
    }
    const LRESULT result=DefSubclassProc(window,message,w,l);
    if(message==WM_DPICHANGED)ApplyTree(window);
    if(message==WM_NCDESTROY){RemovePropW(window,RootProperty);delete animation;}
    return result;
}
inline LRESULT CALLBACK ControlProcedure(HWND window,UINT message,WPARAM w,LPARAM l,
    UINT_PTR,DWORD_PTR) {
    if(message==WM_NCDESTROY) {
        const auto font=reinterpret_cast<HFONT>(RemovePropW(window,FontProperty));
        const auto rows=reinterpret_cast<HIMAGELIST>(RemovePropW(window,L"BasicS.Appearance.Rows"));
        RemovePropW(window,L"BasicS.Appearance.RowHeight");
        RemovePropW(window,DpiProperty);
        const auto result=DefSubclassProc(window,message,w,l);
        if(font)DeleteObject(font);
        if(rows)ImageList_Destroy(rows);
        return result;
    }
    wchar_t name[32]{};GetClassNameW(window,name,32);
    // Header notifications are sent to the ListView, not its workspace parent.
    // Explicit semantic surfaces avoid the stock light header in dark mode.
    if(_wcsicmp(name,WC_LISTVIEWW)==0 && message==WM_NOTIFY) {
        auto* draw=reinterpret_cast<NMCUSTOMDRAW*>(l);
        if(draw && draw->hdr.hwndFrom==ListView_GetHeader(window) && draw->hdr.code==NM_CUSTOMDRAW) {
            if(draw->dwDrawStage==CDDS_PREPAINT) {
                SetDCBrushColor(draw->hdc,Current::Header);
                FillRect(draw->hdc,&draw->rc,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
                return CDRF_NOTIFYITEMDRAW;
            }
            if(draw->dwDrawStage==CDDS_ITEMPREPAINT) {
                wchar_t text[1024]{};HDITEMW item{};item.mask=HDI_TEXT|HDI_FORMAT;
                item.pszText=text;item.cchTextMax=1024;
                if(SendMessageW(draw->hdr.hwndFrom,HDM_GETITEMW,draw->dwItemSpec,reinterpret_cast<LPARAM>(&item)) &&
                    !(item.fmt&(HDF_OWNERDRAW|HDF_BITMAP|HDF_IMAGE))) {
                    const int saved=SaveDC(draw->hdc);
                    SetDCBrushColor(draw->hdc,(draw->uItemState&CDIS_SELECTED)?Current::Pressed:Current::Header);
                    FillRect(draw->hdc,&draw->rc,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
                    RECT textRect=draw->rc;InflateRect(&textRect,-Scale(8,GetDpiForWindow(window)),0);
                    SetBkMode(draw->hdc,TRANSPARENT);SetTextColor(draw->hdc,Current::Text);
                    SelectObject(draw->hdc,reinterpret_cast<HFONT>(SendMessageW(window,WM_GETFONT,0,0)));
                    if(item.fmt&(HDF_SORTUP|HDF_SORTDOWN)) {
                        RECT arrow=textRect;arrow.left=arrow.right-Scale(16,GetDpiForWindow(window));textRect.right=arrow.left;
                        DrawTextW(draw->hdc,item.fmt&HDF_SORTUP?L"\u25b4":L"\u25be",-1,&arrow,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
                    }
                    const UINT align=item.fmt&HDF_CENTER?DT_CENTER:item.fmt&HDF_RIGHT?DT_RIGHT:DT_LEFT;
                    DrawTextW(draw->hdc,text,-1,&textRect,align|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
                    RECT edge=draw->rc;edge.left=edge.right-1;SetDCBrushColor(draw->hdc,Current::Border);
                    FillRect(draw->hdc,&edge,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
                    RestoreDC(draw->hdc,saved);return CDRF_SKIPDEFAULT;
                }
            }
        }
    }
    const LONG_PTR style=GetWindowLongPtrW(window,GWL_STYLE);
    // Leave multiline, scrollable and borderless in-place editors native.
    const bool field=_wcsicmp(name,L"EDIT")==0&&!(style&(ES_MULTILINE|WS_HSCROLL|WS_VSCROLL))&&
        ((style&WS_BORDER)||(GetWindowLongPtrW(window,GWL_EXSTYLE)&WS_EX_CLIENTEDGE));
    if(field&&message==WM_NCCALCSIZE) {
        const auto result=DefSubclassProc(window,message,w,l);
        RECT* client=w?&reinterpret_cast<NCCALCSIZE_PARAMS*>(l)->rgrc[0]:reinterpret_cast<RECT*>(l);
        const int dpi=GetDpiForWindow(window);
        InflateRect(client,-Scale(4,dpi),-Scale(2,dpi));
        return result;
    }
    if(field&&message==WM_NCPAINT) {
        const HDC dc=GetWindowDC(window);
        if(dc) {
            RECT bounds{},client{};GetWindowRect(window,&bounds);GetClientRect(window,&client);
            POINT origin{};ClientToScreen(window,&origin);
            OffsetRect(&client,origin.x-bounds.left,origin.y-bounds.top);
            OffsetRect(&bounds,-bounds.left,-bounds.top);
            ExcludeClipRect(dc,client.left,client.top,client.right,client.bottom);
            DrawRoundedSurface(dc,bounds,GetDpiForWindow(window),Current::Input,
                GetFocus()==window?Current::Accent:Current::ControlBorder);
            ReleaseDC(window,dc);
        }
        return 0;
    }
    const bool combo=_wcsicmp(name,L"COMBOBOX")==0;
    const bool closedCombo=combo&&((GetWindowLongPtrW(window,GWL_STYLE)&3)==CBS_DROPDOWNLIST);
    if(closedCombo&&message==WM_PAINT) {
        PAINTSTRUCT ps{};const HDC dc=BeginPaint(window,&ps);RECT r{};GetClientRect(window,&r);
        const int dpi=GetDpiForWindow(window);const bool enabled=IsWindowEnabled(window)!=FALSE;
        const bool focus=GetFocus()==window;
        DrawRoundedSurface(dc,r,dpi,Current::Input,focus?Current::Accent:Current::ControlBorder);
        const auto font=reinterpret_cast<HFONT>(SendMessageW(window,WM_GETFONT,0,0));
        const auto oldFont=font?SelectObject(dc,font):nullptr;
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,enabled?Current::Text:Current::DisabledText);
        const int length=GetWindowTextLengthW(window);std::wstring text(length+1,L'\0');
        GetWindowTextW(window,text.data(),length+1);
        RECT label=r;label.left+=Scale(8,dpi);label.right-=Scale(28,dpi);
        DrawTextW(dc,text.c_str(),-1,&label,DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
        const int x=r.right-Scale(15,dpi),y=(r.top+r.bottom)/2;
        const auto pen=CreatePen(PS_SOLID,(std::max)(1,Scale(1,dpi)),enabled?Current::Text:Current::DisabledText);
        const auto oldPen=SelectObject(dc,pen);
        MoveToEx(dc,x-Scale(4,dpi),y-Scale(2,dpi),nullptr);
        LineTo(dc,x,y+Scale(2,dpi));LineTo(dc,x+Scale(4,dpi),y-Scale(2,dpi));
        SelectObject(dc,oldPen);DeleteObject(pen);
        if(focus&&!(SendMessageW(window,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)) {
            InflateRect(&label,-2,-3);DrawFocusRect(dc,&label);
        }
        if(oldFont)SelectObject(dc,oldFont);EndPaint(window,&ps);return 0;
    }
    const bool button=_wcsicmp(name,L"BUTTON")==0;
    const DWORD type=GetWindowLongPtrW(window,GWL_STYLE)&BS_TYPEMASK;
    // These paint handlers cover the full surface; a native erase adds a flash.
    if(message==WM_ERASEBKGND&&(closedCombo||(button&&type!=BS_GROUPBOX)))return 1;
    if(button && type!=BS_GROUPBOX) {
        if(message==WM_MOUSEMOVE) {
            TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,window,0};TrackMouseEvent(&track);
            if(!GetPropW(window,L"BasicS.Hover")){SetPropW(window,L"BasicS.Hover",reinterpret_cast<HANDLE>(1));InvalidateRect(window,nullptr,FALSE);}
        }
        if(message==WM_MOUSELEAVE){RemovePropW(window,L"BasicS.Hover");InvalidateRect(window,nullptr,FALSE);}
        if(message==WM_PAINT && type!=BS_OWNERDRAW) {
            PAINTSTRUCT ps{};HDC dc=BeginPaint(window,&ps);RECT r{};GetClientRect(window,&r);
            const auto state=SendMessageW(window,BM_GETSTATE,0,0);
            const bool enabled=IsWindowEnabled(window)!=FALSE;
            const bool pressed=(state&BST_PUSHED)!=0;
            const bool checked=(state&(BST_CHECKED|BST_INDETERMINATE))!=0;
            const bool check=type==BS_AUTOCHECKBOX||type==BS_CHECKBOX||type==BS_AUTO3STATE||type==BS_3STATE||type==BS_AUTORADIOBUTTON||type==BS_RADIOBUTTON;
            const Color fill=check?Current::Panel:pressed?Current::Pressed:GetPropW(window,L"BasicS.Hover")?Current::Hover:Current::Input;
            SetDCBrushColor(dc,fill);FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
            const auto oldFont=SelectObject(dc,reinterpret_cast<HFONT>(SendMessageW(window,WM_GETFONT,0,0)));
            SetBkMode(dc,TRANSPARENT);SetTextColor(dc,enabled?Current::Text:Current::DisabledText);
            RECT text=r;const int dpi=GetDpiForWindow(window);const int pad=Scale(6,dpi);
            if(check) {
                RECT mark{pad,(r.bottom-Scale(16,dpi))/2,pad+Scale(16,dpi),(r.bottom+Scale(16,dpi))/2};
                const bool radio=type==BS_AUTORADIOBUTTON||type==BS_RADIOBUTTON;
                const auto pen=CreatePen(PS_SOLID,(std::max)(1,Scale(1,dpi)),enabled?Current::ControlBorder:Current::DisabledText);
                const auto brush=CreateSolidBrush(checked?Current::Selected:Current::Input);
                const auto oldPen=SelectObject(dc,pen),oldBrush=SelectObject(dc,brush);
                if(radio)Ellipse(dc,mark.left,mark.top,mark.right,mark.bottom);
                else RoundRect(dc,mark.left,mark.top,mark.right,mark.bottom,Scale(6,dpi),Scale(6,dpi));
                if(checked) {
                    const auto ink=CreatePen(PS_SOLID,(std::max)(1,Scale(2,dpi)),enabled?Current::Accent:Current::DisabledText);
                    SelectObject(dc,ink);
                    if(radio){RECT dot=mark;InflateRect(&dot,-Scale(5,dpi),-Scale(5,dpi));Ellipse(dc,dot.left,dot.top,dot.right,dot.bottom);}
                    else if(state&BST_INDETERMINATE){MoveToEx(dc,mark.left+Scale(4,dpi),(mark.top+mark.bottom)/2,nullptr);LineTo(dc,mark.right-Scale(4,dpi),(mark.top+mark.bottom)/2);}
                    else{MoveToEx(dc,mark.left+Scale(3,dpi),mark.top+Scale(8,dpi),nullptr);LineTo(dc,mark.left+Scale(7,dpi),mark.top+Scale(12,dpi));LineTo(dc,mark.right-Scale(3,dpi),mark.top+Scale(4,dpi));}
                    SelectObject(dc,pen);DeleteObject(ink);
                }
                SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(brush);DeleteObject(pen);
                text.left=mark.right+pad;
            } else {
                DrawRoundedSurface(dc,r,dpi,fill,GetFocus()==window?Current::Accent:Current::ControlBorder);
                text.left+=pad;text.right-=pad;
            }
            wchar_t caption[512]{};GetWindowTextW(window,caption,512);
            DrawTextW(dc,caption,-1,&text,DT_SINGLELINE|DT_VCENTER|(check?DT_LEFT:DT_CENTER));
            if(GetFocus()==window&&!(SendMessageW(window,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)){RECT focus=r;InflateRect(&focus,-3,-3);DrawFocusRect(dc,&focus);}
            SelectObject(dc,oldFont);EndPaint(window,&ps);return 0;
        }
    }
    const auto result=DefSubclassProc(window,message,w,l);
    if(field&&(message==WM_SETFOCUS||message==WM_KILLFOCUS||message==WM_ENABLE))RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_FRAME);
    if(closedCombo&&(message==CB_SETCURSEL||message==WM_SETFOCUS||message==WM_KILLFOCUS||message==WM_ENABLE||message==WM_KEYDOWN||message==WM_MOUSEWHEEL||message==CB_SHOWDROPDOWN))InvalidateRect(window,nullptr,FALSE);
    if(button&&(message==WM_ENABLE||message==WM_SETFOCUS||message==WM_KILLFOCUS||message==BM_SETSTATE||message==BM_SETCHECK||message==WM_LBUTTONUP||message==WM_LBUTTONDOWN||message==WM_KEYUP||message==WM_KEYDOWN))InvalidateRect(window,nullptr,FALSE);
    return result;
}
inline void PaintHeaderRemainder(HWND window,HDC dc) {
    RECT area{};GetClientRect(window,&area);
    const int count=Header_GetItemCount(window);
    if(count>0) { RECT last{};Header_GetItemRect(window,count-1,&last);area.left=(std::max)(0L,last.right); }
    if(area.left<area.right) {
        const int saved=SaveDC(dc);SetDCBrushColor(dc,Current::Header);
        FillRect(dc,&area,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));RestoreDC(dc,saved);
    }
}
inline LRESULT CALLBACK HeaderSurfaceProcedure(HWND window,UINT message,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR) {
    if(message==WM_ERASEBKGND) {
        RECT area{};GetClientRect(window,&area);const auto dc=reinterpret_cast<HDC>(w);
        const int saved=SaveDC(dc);SetDCBrushColor(dc,Current::Header);
        FillRect(dc,&area,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));RestoreDC(dc,saved);return 1;
    }
    const auto result=DefSubclassProc(window,message,w,l);
    // Native headers paint the area after the final item separately from item custom draw.
    if(message==WM_PAINT || message==WM_PRINTCLIENT) {
        const auto dc=message==WM_PRINTCLIENT?reinterpret_cast<HDC>(w):GetDC(window);
        if(dc){PaintHeaderRemainder(window,dc);if(message==WM_PAINT)ReleaseDC(window,dc);}
    }
    return result;
}
inline void ApplyControl(HWND control) {
    if(!control)return;
    wchar_t name[32]{};GetClassNameW(control,name,32);
    const bool standard=_wcsicmp(name,L"BUTTON")==0||_wcsicmp(name,L"EDIT")==0||_wcsicmp(name,L"STATIC")==0||_wcsicmp(name,L"COMBOBOX")==0||_wcsicmp(name,L"LISTBOX")==0||_wcsicmp(name,WC_LISTVIEWW)==0||_wcsicmp(name,WC_TABCONTROLW)==0;
    if(!standard)return;
    const HWND root=GetAncestor(control,GA_ROOT);
    if(root&&!GetPropW(root,RootProperty)) {
        auto animation=std::make_unique<DialogMotion>();
        if(SetWindowSubclass(root,RootProcedure,RootSubclass,reinterpret_cast<DWORD_PTR>(animation.get()))) { animation.release();SetPropW(root,RootProperty,reinterpret_cast<HANDLE>(1)); }
    }
    const UINT dpi=GetDpiForWindow(control)?GetDpiForWindow(control):96;
    if(reinterpret_cast<UINT_PTR>(GetPropW(control,DpiProperty))!=dpi) {
        const HFONT font=CreateFontW(-MulDiv(14,dpi,96),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        if(font&&SetWindowSubclass(control,ControlProcedure,StyleSubclass,0)) {
            const auto old=reinterpret_cast<HFONT>(GetPropW(control,FontProperty));
            SetPropW(control,FontProperty,font);SetPropW(control,DpiProperty,reinterpret_cast<HANDLE>(static_cast<UINT_PTR>(dpi)));
            SendMessageW(control,WM_SETFONT,reinterpret_cast<WPARAM>(font),FALSE);
            if(old)DeleteObject(old);
            if(_wcsicmp(name,L"EDIT")==0)SetWindowPos(control,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
        } else if(font)DeleteObject(font);
    }
    SetWindowTheme(control,_wcsicmp(name,L"BUTTON")==0?L"":ThemeName(),nullptr);
    if(_wcsicmp(name,WC_LISTVIEWW)==0) {
        const int rowHeight=Scale(Current::metrics.rowHeight,dpi);
        const auto owned=reinterpret_cast<HIMAGELIST>(GetPropW(control,L"BasicS.Appearance.Rows"));
        if((!ListView_GetImageList(control,LVSIL_SMALL)||owned)&&reinterpret_cast<INT_PTR>(GetPropW(control,L"BasicS.Appearance.RowHeight"))!=rowHeight) {
            const auto rows=ImageList_Create(1,rowHeight,ILC_COLOR32,1,1);
            if(rows) {
                SetWindowLongPtrW(control,GWL_STYLE,GetWindowLongPtrW(control,GWL_STYLE)|LVS_SHAREIMAGELISTS);
                ListView_SetImageList(control,rows,LVSIL_SMALL);
                SetPropW(control,L"BasicS.Appearance.Rows",rows);
                SetPropW(control,L"BasicS.Appearance.RowHeight",reinterpret_cast<HANDLE>(static_cast<INT_PTR>(rowHeight)));
                if(owned)ImageList_Destroy(owned);
            }
        }
        SetWindowTheme(ListView_GetHeader(control),ThemeName(),nullptr);
        SetWindowSubclass(ListView_GetHeader(control),HeaderSurfaceProcedure,0xBA55,0);
        ListView_SetBkColor(control,Current::Input);ListView_SetTextBkColor(control,Current::Input);ListView_SetTextColor(control,Current::Text);
    }
}
// Owner-draw only the popup surface; Windows still owns navigation, dismissal,
// disabled commands, accelerators, capture and focus restoration.
struct MenuItem {
    HMENU menu{}; UINT position{},type{}; ULONG_PTR data{};
    std::wstring text; bool bar{}; bool submenu{}; HFONT font{}; int dpi=96;
};
inline thread_local std::vector<MenuItem*> menuItems;
inline MenuItem* FindMenuItem(ULONG_PTR data) {
    for(auto* item:menuItems)if(reinterpret_cast<ULONG_PTR>(item)==data)return item;
    return nullptr;
}
inline LRESULT CALLBACK MenuProcedure(HWND window,UINT message,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR) {
    if(message==WM_MEASUREITEM) {
        auto* measure=reinterpret_cast<MEASUREITEMSTRUCT*>(l);
        if(measure&&measure->CtlType==ODT_MENU)if(auto* item=FindMenuItem(measure->itemData)) {
            HDC dc=GetDC(window);auto old=SelectObject(dc,item->font);SIZE size{};
            GetTextExtentPoint32W(dc,item->text.c_str(),static_cast<int>(item->text.size()),&size);
            SelectObject(dc,old);ReleaseDC(window,dc);
            measure->itemWidth=size.cx+Scale(item->bar?12:70,item->dpi);
            measure->itemHeight=Scale(item->bar?23:(item->type&MFT_SEPARATOR)?8:Current::metrics.controlHeight,item->dpi);return TRUE;
        }
    }
    if(message==WM_DRAWITEM) {
        auto* draw=reinterpret_cast<DRAWITEMSTRUCT*>(l);
        if(draw&&draw->CtlType==ODT_MENU)if(auto* item=FindMenuItem(draw->itemData)) {
            const bool selected=(draw->itemState&(ODS_SELECTED|ODS_HOTLIGHT))!=0;
            SetDCBrushColor(draw->hDC,selected?Current::Selected:Current::Header);
            FillRect(draw->hDC,&draw->rcItem,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
            RECT r=draw->rcItem;const int pad=Scale(item->bar?0:24,item->dpi);r.left+=pad;r.right-=pad;
            if(item->type&MFT_SEPARATOR) {
                r.top=(r.top+r.bottom)/2;r.bottom=r.top+1;SetDCBrushColor(draw->hDC,Current::Border);FillRect(draw->hDC,&r,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));return TRUE;
            }
            auto old=SelectObject(draw->hDC,item->font);SetBkMode(draw->hDC,TRANSPARENT);
            SetTextColor(draw->hDC,(draw->itemState&(ODS_DISABLED|ODS_GRAYED))?Current::DisabledText:Current::Text);
            const auto tab=item->text.find(L'\t');const auto label=item->text.substr(0,tab);
            DrawTextW(draw->hDC,label.c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|(item->bar?DT_CENTER:DT_LEFT));
            if(tab!=std::wstring::npos)DrawTextW(draw->hDC,item->text.c_str()+tab+1,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_RIGHT);
            if(draw->itemState&ODS_CHECKED){RECT mark=draw->rcItem;mark.right=mark.left+pad;DrawTextW(draw->hDC,L"\u2713",-1,&mark,DT_SINGLELINE|DT_VCENTER|DT_CENTER);}
            if(item->submenu&&!item->bar){RECT arrow=draw->rcItem;arrow.left=arrow.right-pad;DrawTextW(draw->hDC,L"\u203a",-1,&arrow,DT_SINGLELINE|DT_VCENTER|DT_CENTER);}
            SelectObject(draw->hDC,old);return TRUE;
        }
    }
    return DefSubclassProc(window,message,w,l);
}
inline void PrepareMenu(HMENU menu,HFONT font,int dpi,std::vector<std::unique_ptr<MenuItem>>& items,bool bar=false) {
    for(int index=0;index<GetMenuItemCount(menu);++index) {
        wchar_t text[1024]{};MENUITEMINFOW info{sizeof(info)};
        info.fMask=MIIM_FTYPE|MIIM_DATA|MIIM_STRING|MIIM_SUBMENU;info.dwTypeData=text;info.cch=1024;
        if(!GetMenuItemInfoW(menu,index,TRUE,&info))continue;
        if(info.hSubMenu)PrepareMenu(info.hSubMenu,font,dpi,items);
        if(info.fType&(MFT_OWNERDRAW|MFT_BITMAP))continue;
        auto item=std::make_unique<MenuItem>();item->menu=menu;item->position=index;item->type=info.fType;item->data=info.dwItemData;
        item->bar=bar;item->text=text;item->submenu=info.hSubMenu!=nullptr;item->font=font;item->dpi=dpi;
        MENUITEMINFOW set{sizeof(set)};set.fMask=MIIM_FTYPE|MIIM_DATA;set.fType=info.fType|MFT_OWNERDRAW;set.dwItemData=reinterpret_cast<ULONG_PTR>(item.get());
        if(SetMenuItemInfoW(menu,index,TRUE,&set)){menuItems.push_back(item.get());items.push_back(std::move(item));}
    }
}
inline BOOL TrackMenu(HMENU menu,UINT flags,int x,int y,int reserved,HWND owner,const RECT* exclude) {
    if(MotionPreference()!=Standalone::UIMotion::Preference::Normal)flags|=TPM_NOANIMATION;
    const int dpi=GetDpiForWindow(owner);const HFONT font=CreateFontW(-MulDiv(14,dpi?dpi:96,96),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    std::vector<std::unique_ptr<MenuItem>> items;const auto previous=menuItems.size();
    if(font&&SetWindowSubclass(owner,MenuProcedure,0xBA53,0))PrepareMenu(menu,font,dpi?dpi:96,items);
    // Dispatch after restoration: a command handler may destroy or rebuild menu.
    const BOOL result=TrackPopupMenu(menu,flags|TPM_RETURNCMD,x,y,reserved,owner,exclude);
    for(const auto& item:items)if(IsMenu(item->menu)) {
        MENUITEMINFOW restore{sizeof(restore)};restore.fMask=MIIM_FTYPE|MIIM_DATA;restore.fType=item->type;restore.dwItemData=item->data;
        SetMenuItemInfoW(item->menu,item->position,TRUE,&restore);
    }
    menuItems.resize(previous);RemoveWindowSubclass(owner,MenuProcedure,0xBA53);if(font)DeleteObject(font);
    if(!(flags&(TPM_RETURNCMD|TPM_NONOTIFY))&&result)SendMessageW(owner,WM_COMMAND,static_cast<WPARAM>(result),0);
    return result;
}
inline BOOL CALLBACK RefreshRoot(HWND root,LPARAM) {
    if(GetPropW(root,RootProperty))SendMessageW(root,AppearanceChanged,0,0);return TRUE;
}
inline void RefreshThreadWindows() { EnumThreadWindows(GetCurrentThreadId(),RefreshRoot,0); }
}
