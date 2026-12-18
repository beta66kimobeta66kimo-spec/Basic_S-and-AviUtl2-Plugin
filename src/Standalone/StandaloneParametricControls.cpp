#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/StandaloneParametricControls.h"

#include "Animation/AnimationRefinement.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <commctrl.h>
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include <cwchar>

namespace Standalone::ParametricControls
{
namespace
{
constexpr wchar_t kAngleDialClass[] = L"BasicS.AngleDial";
constexpr wchar_t kAngleEditorClass[] = L"BasicS.AngleEditor";
constexpr int kEditorDial=8101,kEditorValue=8102,kEditorSnap=8103,
    kEditorReset=8104,kEditorOk=IDOK,kEditorCancel=IDCANCEL;
struct DragState { NumericSpecification specification; bool dragging=false;
    POINT origin{}; double opening=0.0; };

double Read(HWND window)
{
    wchar_t text[128]{};GetWindowTextW(window,text,128);wchar_t* end=nullptr;
    const double value=std::wcstod(text,&end);return end==text?0.0:value;
}

void Write(HWND window,double value,const NumericSpecification& specification)
{
    wchar_t text[128]{};swprintf_s(text,L"%.*f",specification.precision,value);
    SetWindowTextW(window,text);
}

LRESULT CALLBACK NumericSubclass(HWND window,UINT message,WPARAM wParam,
    LPARAM lParam,UINT_PTR,DWORD_PTR reference)
{
    auto* state=reinterpret_cast<DragState*>(reference);
    switch(message)
    {
    case WM_LBUTTONDOWN:
        if(GetKeyState(VK_MENU)<0){state->dragging=true;state->origin={GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
            state->opening=Read(window);SetCapture(window);return 0;}
        break;
    case WM_MOUSEMOVE:
        if(state->dragging&&GetCapture()==window)
        {
            const int delta=GET_X_LPARAM(lParam)-state->origin.x;
            double step=state->specification.step;
            if(GetKeyState(VK_SHIFT)<0)step*=.1;
            const bool snap=GetKeyState(VK_CONTROL)<0;
            Write(window,NormalizeNumericValue(state->opening+delta*step,
                state->specification,snap),state->specification);return 0;
        }
        break;
    case WM_LBUTTONUP:
        if(state->dragging){state->dragging=false;if(GetCapture()==window)ReleaseCapture();return 0;}
        break;
    case WM_MBUTTONUP:
        Write(window,state->specification.defaultValue,state->specification);return 0;
    case WM_NCDESTROY:
        RemoveWindowSubclass(window,NumericSubclass,1);delete state;break;
    }
    return DefSubclassProc(window,message,wParam,lParam);
}

double DialAngle(HWND window) noexcept
{ return static_cast<double>(GetWindowLongPtrW(window,GWLP_USERDATA))/100.0; }
void StoreDial(HWND window,double value) noexcept
{ SetWindowLongPtrW(window,GWLP_USERDATA,static_cast<LONG_PTR>(std::llround(
    Animation::NormalizeAngleDegrees(value)*100.0))); }

void UpdateDialFromPoint(HWND window,LPARAM lParam)
{
    RECT client{};GetClientRect(window,&client);
    const double cx=(client.right-client.left)*.5,cy=(client.bottom-client.top)*.5;
    const double dx=GET_X_LPARAM(lParam)-cx,dy=cy-GET_Y_LPARAM(lParam);
    constexpr double pi=3.14159265358979323846;
    double angle=std::atan2(dy,dx)*180.0/pi;
    const bool snap15=GetKeyState(VK_CONTROL)<0;
    const bool snap45=GetKeyState(VK_SHIFT)<0;
    if(snap45)angle=std::round(angle/45.0)*45.0;
    else if(snap15)angle=std::round(angle/15.0)*15.0;
    StoreDial(window,angle);InvalidateRect(window,nullptr,FALSE);
    SendMessageW(GetParent(window),WM_COMMAND,
        MAKEWPARAM(GetDlgCtrlID(window),kValueChangedNotification),
        reinterpret_cast<LPARAM>(window));
}

LRESULT CALLBACK DialProcedure(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    switch(message)
    {
    case WM_LBUTTONDOWN:SetCapture(window);UpdateDialFromPoint(window,lParam);return 0;
    case WM_MOUSEMOVE:if(GetCapture()==window){UpdateDialFromPoint(window,lParam);return 0;}break;
    case WM_LBUTTONUP:if(GetCapture()==window){UpdateDialFromPoint(window,lParam);ReleaseCapture();return 0;}break;
    case WM_KEYDOWN:
        if(wParam==VK_LEFT||wParam==VK_DOWN||wParam==VK_RIGHT||wParam==VK_UP)
        {double delta=(wParam==VK_LEFT||wParam==VK_DOWN)?-1.0:1.0;
         if(GetKeyState(VK_SHIFT)<0)delta*=.1;
         double value=DialAngle(window)+delta;
         if(GetKeyState(VK_CONTROL)<0)value=std::round(value/15.0)*15.0;
         StoreDial(window,value);InvalidateRect(window,nullptr,FALSE);
         SendMessageW(GetParent(window),WM_COMMAND,MAKEWPARAM(GetDlgCtrlID(window),
            kValueChangedNotification),reinterpret_cast<LPARAM>(window));return 0;}
        break;
    case WM_PAINT:
    {
        PAINTSTRUCT paint{};HDC dc=BeginPaint(window,&paint);RECT r{};GetClientRect(window,&r);
        const auto bg=Workflow::WorkspaceUI::Current::ControlBackground;
        HBRUSH brush=CreateSolidBrush(bg);FillRect(dc,&r,brush);DeleteObject(brush);
        const int cx=(r.right-r.left)/2,cy=(r.bottom-r.top)/2;
        const int radius=(std::max)(4,(std::min)(cx,cy)-4);
        HPEN border=CreatePen(PS_SOLID,1,Workflow::WorkspaceUI::Current::Border);
        HGDIOBJ old=SelectObject(dc,border);SelectObject(dc,GetStockObject(NULL_BRUSH));
        Ellipse(dc,cx-radius,cy-radius,cx+radius+1,cy+radius+1);
        constexpr double pi=3.14159265358979323846;
        const double rad=DialAngle(window)*pi/180.0;
        HPEN accent=CreatePen(PS_SOLID,2,Workflow::WorkspaceUI::Current::Accent);
        SelectObject(dc,accent);MoveToEx(dc,cx,cy,nullptr);
        LineTo(dc,cx+static_cast<int>(std::lround(std::cos(rad)*radius)),
            cy-static_cast<int>(std::lround(std::sin(rad)*radius)));
        if (r.right-r.left >= 150 && r.bottom-r.top >= 150)
        {
            SetBkMode(dc,TRANSPARENT);
            SetTextColor(dc,Workflow::WorkspaceUI::Current::Text);
            RECT label=r;label.left=cx+radius-40;label.right=cx+radius+4;
            label.top=cy-10;label.bottom=cy+10;DrawTextW(dc,L"0 deg",-1,&label,
                DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            label.left=cx-24;label.right=cx+24;label.top=cy-radius-2;
            label.bottom=cy-radius+18;DrawTextW(dc,L"90 deg",-1,&label,
                DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            label.left=cx-radius-8;label.right=cx-radius+46;label.top=cy-10;
            label.bottom=cy+10;DrawTextW(dc,L"180 deg",-1,&label,
                DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            label.left=cx-27;label.right=cx+27;label.top=cy+radius-18;
            label.bottom=cy+radius+2;DrawTextW(dc,L"270 deg",-1,&label,
                DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
        SelectObject(dc,old);DeleteObject(border);DeleteObject(accent);EndPaint(window,&paint);return 0;
    }
    }
    return DefWindowProcW(window,message,wParam,lParam);
}

struct AngleEditorState
{
    AngleEditorOptions options;
    HWND dial{},value{},snap{},reset{},ok{},cancel{};
    double angle{};
    bool synchronizing=false,accepted=false;
};

HBRUSH BackgroundBrush()
{struct Cache { HBRUSH brush{}; COLORREF color=0xffffffff; ~Cache(){if(brush)DeleteObject(brush);} }; static Cache cache; if(cache.color!=Workflow::WorkspaceUI::Current::Background){if(cache.brush)DeleteObject(cache.brush);cache.color=Workflow::WorkspaceUI::Current::Background;cache.brush=CreateSolidBrush(cache.color);}return cache.brush;}
HBRUSH PanelBrush()
{struct Cache { HBRUSH brush{}; COLORREF color=0xffffffff; ~Cache(){if(brush)DeleteObject(brush);} }; static Cache cache; if(cache.color!=Workflow::WorkspaceUI::Current::Panel){if(cache.brush)DeleteObject(cache.brush);cache.color=Workflow::WorkspaceUI::Current::Panel;cache.brush=CreateSolidBrush(cache.color);}return cache.brush;}
HBRUSH ControlBrush()
{struct Cache { HBRUSH brush{}; COLORREF color=0xffffffff; ~Cache(){if(brush)DeleteObject(brush);} }; static Cache cache; if(cache.color!=Workflow::WorkspaceUI::Current::ControlBackground){if(cache.brush)DeleteObject(cache.brush);cache.color=Workflow::WorkspaceUI::Current::ControlBackground;cache.brush=CreateSolidBrush(cache.color);}return cache.brush;}

int DpiScale(HWND window,int value)
{
    const UINT dpi=GetDpiForWindow(window);return MulDiv(value,dpi?dpi:96,96);
}

double ApplyPopupSnap(AngleEditorState& state,double angle)
{
    const int selection=static_cast<int>(SendMessageW(state.snap,
        CB_GETCURSEL,0,0));
    const double increment=selection==1?15.0:selection==2?45.0:0.0;
    return NormalizeAngleForEditor(angle,increment);
}

void WritePopupAngle(AngleEditorState& state,double value,bool notify)
{
    state.angle=ApplyPopupSnap(state,value);
    state.synchronizing=true;
    wchar_t text[64]{};swprintf_s(text,L"%.*f",state.options.precision,
        state.angle);SetWindowTextW(state.value,text);
    SetAngleDialValue(state.dial,state.angle);
    state.synchronizing=false;
    if(notify&&state.options.preview)state.options.preview(state.angle);
}

void CloseAngleEditor(HWND window,AngleEditorState& state,bool accept)
{
    state.accepted=accept;
    if(accept)
    {if(state.options.accept)state.options.accept(state.angle);}
    else
    {if(state.options.preview)state.options.preview(state.options.initialAngle);
     if(state.options.cancel)state.options.cancel();}
    DestroyWindow(window);
}

LRESULT CALLBACK AngleEditorProcedure(HWND window,UINT message,WPARAM wParam,
    LPARAM lParam)
{
    auto* state=reinterpret_cast<AngleEditorState*>(GetWindowLongPtrW(window,
        GWLP_USERDATA));
    switch(message)
    {
    case WM_NCCREATE:
        SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(
            reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams));return TRUE;
    case WM_CREATE:
    {
        state=reinterpret_cast<AngleEditorState*>(GetWindowLongPtrW(window,
            GWLP_USERDATA));if(!state)return -1;
        const auto add=[&](const wchar_t* cls,const wchar_t* text,DWORD style,
            int id){return CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|style,
                0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                GetModuleHandleW(nullptr),nullptr);};
        state->dial=add(kAngleDialClass,L"",WS_TABSTOP,kEditorDial);
        state->value=add(L"EDIT",L"",WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,
            kEditorValue);
        state->snap=add(WC_COMBOBOXW,L"",WS_TABSTOP|CBS_DROPDOWNLIST,
            kEditorSnap);
        state->reset=add(L"BUTTON",state->options.traditionalChinese?L"\u91cd\u8a2d":L"Reset",
            WS_TABSTOP,kEditorReset);
        state->ok=add(L"BUTTON",L"OK",WS_TABSTOP|BS_DEFPUSHBUTTON,kEditorOk);
        state->cancel=add(L"BUTTON",state->options.traditionalChinese?L"\u53d6\u6d88":L"Cancel",
            WS_TABSTOP,kEditorCancel);
        for(const wchar_t* item:{state->options.traditionalChinese?L"\u4e0d\u5438\u9644":L"Snap off",
            L"15 deg",L"45 deg"})SendMessageW(state->snap,CB_ADDSTRING,0,
                reinterpret_cast<LPARAM>(item));
        SendMessageW(state->snap,CB_SETCURSEL,0,0);
        WritePopupAngle(*state,state->options.initialAngle,false);
        SetFocus(state->dial);return 0;
    }
    case WM_SIZE:
        if(state){const int margin=DpiScale(window,14),gap=DpiScale(window,8),
            button=DpiScale(window,72),height=DpiScale(window,27);
            RECT client{};GetClientRect(window,&client);
            const int dialSize=(std::min)(client.right-margin*2,
                client.bottom-margin*3-height*2);
            const int dialX=(client.right-dialSize)/2;
            MoveWindow(state->dial,dialX,margin,dialSize,dialSize,TRUE);
            int y=margin+dialSize+gap;
            MoveWindow(state->value,margin,y,(client.right-margin*2-gap)/2,
                height,TRUE);
            MoveWindow(state->snap,margin+(client.right-margin*2-gap)/2+gap,y,
                (client.right-margin*2-gap)/2,DpiScale(window,100),TRUE);
            y+=height+gap;
            MoveWindow(state->reset,margin,y,button,height,TRUE);
            MoveWindow(state->cancel,client.right-margin-button,y,button,height,TRUE);
            MoveWindow(state->ok,client.right-margin-button*2-gap,y,button,height,TRUE);}
        return 0;
    case WM_COMMAND:
        if(!state)break;
        if(LOWORD(wParam)==kEditorDial&&HIWORD(wParam)==kValueChangedNotification)
            {WritePopupAngle(*state,GetAngleDialValue(state->dial),true);return 0;}
        if(LOWORD(wParam)==kEditorValue&&HIWORD(wParam)==EN_CHANGE&&!state->synchronizing)
            {wchar_t text[96]{};GetWindowTextW(state->value,text,96);wchar_t* end=nullptr;
             const double value=std::wcstod(text,&end);if(end!=text&&*end==L'\0'&&
                std::isfinite(value)){state->angle=Animation::NormalizeAngleDegrees(value);
                SetAngleDialValue(state->dial,state->angle);
                if(state->options.preview)state->options.preview(state->angle);}return 0;}
        if(LOWORD(wParam)==kEditorSnap&&HIWORD(wParam)==CBN_SELCHANGE)
            {WritePopupAngle(*state,state->angle,true);return 0;}
        if(LOWORD(wParam)==kEditorReset&&HIWORD(wParam)==BN_CLICKED)
            {WritePopupAngle(*state,state->options.defaultAngle,true);return 0;}
        if(LOWORD(wParam)==kEditorOk&&HIWORD(wParam)==BN_CLICKED)
            {CloseAngleEditor(window,*state,true);return 0;}
        if(LOWORD(wParam)==kEditorCancel&&HIWORD(wParam)==BN_CLICKED)
            {CloseAngleEditor(window,*state,false);return 0;}
        break;
    case WM_CLOSE:if(state){CloseAngleEditor(window,*state,false);return 0;}break;
    case WM_ERASEBKGND:
    {RECT r{};GetClientRect(window,&r);FillRect(reinterpret_cast<HDC>(wParam),&r,
        BackgroundBrush());return 1;}
    case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:
        SetTextColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Panel);
        return reinterpret_cast<LRESULT>(PanelBrush());
    case WM_CTLCOLOREDIT:
        SetTextColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::ControlBackground);
        return reinterpret_cast<LRESULT>(ControlBrush());
    }
    return DefWindowProcW(window,message,wParam,lParam);
}
}

double NormalizeNumericValue(double value,const NumericSpecification& spec,
    bool snap) noexcept
{
    if(!std::isfinite(value))value=spec.defaultValue;
    value=std::clamp(value,(std::min)(spec.minimum,spec.maximum),
        (std::max)(spec.minimum,spec.maximum));
    if(snap&&std::isfinite(spec.step)&&spec.step>0.0)
        value=spec.minimum+std::round((value-spec.minimum)/spec.step)*spec.step;
    return value;
}

double NormalizeAngleForEditor(double value,double snapDegrees) noexcept
{
    if(!std::isfinite(value))value=0.0;
    if(std::isfinite(snapDegrees)&&snapDegrees>0.0)
        value=std::round(value/snapDegrees)*snapDegrees;
    return Animation::NormalizeAngleDegrees(value);
}

bool AttachDraggableNumericEdit(HWND edit,NumericSpecification specification) noexcept
{
    if(!edit||!IsWindow(edit)||!std::isfinite(specification.step)||specification.step<=0.0)return false;
    auto* state=new(std::nothrow) DragState{specification};
    if(!state)return false;
    if(!SetWindowSubclass(edit,NumericSubclass,1,reinterpret_cast<DWORD_PTR>(state)))
    {delete state;return false;}return true;
}

bool RegisterAngleDialClass(HINSTANCE instance) noexcept
{
    WNDCLASSW existing{};
    if(!GetClassInfoW(instance,kAngleDialClass,&existing))
    {
        WNDCLASSW type{};type.hInstance=instance;type.lpfnWndProc=DialProcedure;
        type.lpszClassName=kAngleDialClass;type.hCursor=LoadCursorW(nullptr,
            MAKEINTRESOURCEW(32515));
        type.style=CS_HREDRAW|CS_VREDRAW;if(RegisterClassW(&type)==0)return false;
    }
    if(GetClassInfoW(instance,kAngleEditorClass,&existing))return true;
    WNDCLASSW editor{};editor.hInstance=instance;
    editor.lpfnWndProc=AngleEditorProcedure;editor.lpszClassName=kAngleEditorClass;
    editor.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    editor.hbrBackground=nullptr;
    return RegisterClassW(&editor)!=0||GetLastError()==ERROR_CLASS_ALREADY_EXISTS;
}
void SetAngleDialValue(HWND dial,double degrees) noexcept
{if(dial){StoreDial(dial,degrees);InvalidateRect(dial,nullptr,FALSE);}}
double GetAngleDialValue(HWND dial) noexcept{return dial?DialAngle(dial):0.0;}

bool ShowAngleEditor(HWND owner,const AngleEditorOptions& options,
    double& acceptedAngle) noexcept
{
    if(!owner||!IsWindow(owner))return false;
    AngleEditorState state;state.options=options;
    state.options.initialAngle=Animation::NormalizeAngleDegrees(options.initialAngle);
    state.options.defaultAngle=Animation::NormalizeAngleDegrees(options.defaultAngle);
    state.angle=state.options.initialAngle;
    const int width=MulDiv(340,GetDpiForWindow(owner),96);
    const int height=MulDiv(410,GetDpiForWindow(owner),96);
    RECT ownerRect{};GetWindowRect(owner,&ownerRect);
    HWND window=CreateWindowExW(WS_EX_DLGMODALFRAME,kAngleEditorClass,
        options.traditionalChinese?L"\u89d2\u5ea6\u7de8\u8f2f\u5668":L"Angle Editor",
        WS_POPUP|WS_CAPTION|WS_SYSMENU,ownerRect.left+
        ((ownerRect.right-ownerRect.left)-width)/2,ownerRect.top+
        ((ownerRect.bottom-ownerRect.top)-height)/2,width,height,owner,nullptr,
        GetModuleHandleW(nullptr),&state);
    if(!window)return false;
    EnableWindow(owner,FALSE);ShowWindow(window,SW_SHOW);UpdateWindow(window);
    MSG message{};
    while(IsWindow(window)&&GetMessageW(&message,nullptr,0,0)>0)
    {
        if(message.message==WM_KEYDOWN&&message.wParam==VK_ESCAPE)
        {SendMessageW(window,WM_COMMAND,MAKEWPARAM(IDCANCEL,BN_CLICKED),0);continue;}
        if(!IsDialogMessageW(window,&message))
        {TranslateMessage(&message);DispatchMessageW(&message);}
    }
    EnableWindow(owner,TRUE);SetActiveWindow(owner);
    if(state.accepted)acceptedAngle=state.angle;
    return state.accepted;
}
}
