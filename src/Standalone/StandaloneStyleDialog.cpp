#define WIN32_LEAN_AND_MEAN
#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/StandaloneStyleDialog.h"

#include "ColorCodec.h"
#include "Standalone/StandalonePresentationLayout.h"
#include "UIStrings.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <commdlg.h>
#include <commctrl.h>
#include <uxtheme.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace
{
constexpr wchar_t kClassName[] = L"BasicSStandaloneStyleDialog";
enum : int { IdTarget=1, IdColor, IdOpacity, IdWidth, IdStatus, IdOk,
    IdCancel, IdDefault, IdLight, IdDark, IdPublication };
enum class Target : int
{
    Series, Background, Border, Grid, Axis, XAxis, YAxis, Ticks, AxisLabels,
    AreaFill, AreaStroke, Mean, StandardDeviation,
    Regression, Residual, Outlier, Fitting, Function, BoxFill, BoxBorder,
    BoxMedian, BoxWhisker, HeatmapLow, HeatmapHigh, Distribution
};

struct Session
{
    EditorState initial;
    EditorState candidate;
    StandaloneStyleCandidateCallback callback{};
    void* context{};
    HWND window{}, target{}, color{}, opacity{}, width{}, status{};
    bool synchronizing = false;
    bool done = false;
};

Session* State(HWND window) noexcept
{ return reinterpret_cast<Session*>(GetWindowLongPtrW(window,GWLP_USERDATA)); }

HWND Control(HWND parent,const wchar_t* kind,const wchar_t* text,DWORD style,int id)
{
    HWND result=CreateWindowExW(0,kind,text,WS_CHILD|WS_VISIBLE|style,0,0,1,1,
        parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr),nullptr);
    if(result)Workflow::WorkspaceUI::Native::ApplyControl(result);
    if(result)SetWindowTheme(result,Workflow::WorkspaceUI::Native::ThemeName(),nullptr);
    return result;
}

void Add(HWND combo,std::wstring_view text,Target target)
{
    const std::wstring value(text);
    const LRESULT index=SendMessageW(combo,CB_ADDSTRING,0,
        reinterpret_cast<LPARAM>(value.c_str()));
    if(index>=0)SendMessageW(combo,CB_SETITEMDATA,index,static_cast<LPARAM>(target));
}

Target CurrentTarget(const Session& state)
{
    const LRESULT index=SendMessageW(state.target,CB_GETCURSEL,0,0);
    if(index<0)return Target::Series;
    return static_cast<Target>(SendMessageW(state.target,CB_GETITEMDATA,index,0));
}

std::uint32_t& Color(EditorState& state,Target target)
{
    switch(target)
    {
    case Target::Series:return state.colorRule.unifiedColor;
    case Target::Background:return state.backgroundColor;
    case Target::Border:return state.backgroundBorderColor;
    case Target::Grid:return state.gridColor;
    case Target::Axis:return state.axisColor;
    case Target::XAxis:return state.xAxisColor;
    case Target::YAxis:return state.yAxisColor;
    case Target::Ticks:return state.axisTickColor;
    case Target::AreaFill:
    case Target::AreaStroke:return state.colorRule.unifiedColor;
    case Target::AxisLabels:return state.axisLabelColor;
    case Target::Mean:return state.meanLineColor;
    case Target::StandardDeviation:return state.sdBandColor;
    case Target::Regression:return state.regressionColor;
    case Target::Residual:return state.residualLineColor;
    case Target::Outlier:return state.outlierColor;
    case Target::Fitting:return state.curveColor;
    case Target::Function:return state.functionColor;
    case Target::BoxFill:return state.boxFillColor;
    case Target::BoxBorder:return state.boxBorderColor;
    case Target::BoxMedian:return state.boxMedianColor;
    case Target::BoxWhisker:return state.boxWhiskerColor;
    case Target::HeatmapLow:return state.heatmapLowColor;
    case Target::HeatmapHigh:return state.heatmapHighColor;
    case Target::Distribution:return state.distributionCurveColor;
    }
    return state.backgroundColor;
}

double Opacity(const EditorState& state,Target target)
{
    switch(target)
    {
    case Target::Series:return state.opacityRule.unifiedOpacity;
    case Target::Background:return state.backgroundOpacity;
    case Target::Border:return state.borderOpacity;
    case Target::Grid:return state.gridOpacity;
    case Target::Axis:return state.axisOpacity;
    case Target::XAxis:return state.xAxisOpacity;
    case Target::YAxis:return state.yAxisOpacity;
    case Target::Ticks:return state.axisOpacity;
    case Target::AreaFill:return state.areaFillOpacity;
    case Target::AreaStroke:return state.areaStrokeOpacity;
    case Target::AxisLabels:return 100.0;
    case Target::Mean:return state.meanLineOpacity;
    case Target::StandardDeviation:return state.sdBandOpacity;
    case Target::Regression:return state.regressionOpacity;
    case Target::Residual:return state.residualLineOpacity;
    case Target::Fitting:return state.curveOpacity;
    case Target::Function:return state.functionOpacity;
    case Target::BoxFill:return state.boxFillOpacity;
    default:return 100.0;
    }
}

void SetOpacity(EditorState& state,Target target,double value)
{
    switch(target)
    {
    case Target::Series:state.opacityRule.mode=ColorRules::OpacityMode::Unified;
        state.opacityRule.unifiedOpacity=static_cast<int>(std::lround(value));break;
    case Target::Background:state.backgroundOpacity=value;break;
    case Target::Border:state.borderOpacity=value;break;
    case Target::Grid:state.gridOpacity=value;break;
    case Target::Axis:state.axisOpacity=value;break;
    case Target::XAxis:state.xAxisStyleOverride=1;state.xAxisOpacity=value;break;
    case Target::YAxis:state.yAxisStyleOverride=1;state.yAxisOpacity=value;break;
    case Target::Ticks:state.tickStyleOverride=1;break;
    case Target::AreaFill:state.areaFillOpacity=value;break;
    case Target::AreaStroke:state.areaStrokeOpacity=value;break;
    case Target::AxisLabels:break;
    case Target::Mean:state.meanLineOpacity=value;break;
    case Target::StandardDeviation:state.sdBandOpacity=value;break;
    case Target::Regression:state.regressionOpacity=value;break;
    case Target::Residual:state.residualLineOpacity=value;break;
    case Target::Fitting:state.curveOpacity=value;break;
    case Target::Function:state.functionOpacity=value;break;
    case Target::BoxFill:state.boxFillOpacity=value;break;
    default:break;
    }
}

double Width(const EditorState& state,Target target)
{
    switch(target)
    {
    case Target::Border:return state.borderThickness;
    case Target::Grid:return state.gridThickness;
    case Target::Axis:return state.axisWidth;
    case Target::XAxis:return state.xAxisWidth;
    case Target::YAxis:return state.yAxisWidth;
    case Target::Ticks:return state.axisTickWidth;
    case Target::AreaFill:return 0.0;
    case Target::AreaStroke:return state.areaStrokeWidth;
    case Target::AxisLabels:return 1.0;
    case Target::Mean:return state.meanLineWidth;
    case Target::StandardDeviation:return state.sdBoundaryLineWidth;
    case Target::Regression:return state.regressionWidth;
    case Target::Residual:return state.residualLineWidth;
    case Target::Outlier:return state.outlierSize;
    case Target::Fitting:return state.curveWidth;
    case Target::Function:return state.functionWidth;
    case Target::BoxBorder:return state.boxBorderWidth;
    case Target::BoxMedian:return state.boxMedianWidth;
    case Target::BoxWhisker:return state.boxWhiskerWidth;
    case Target::Distribution:return state.distributionCurveWidth;
    default:return 1.0;
    }
}

void SetWidth(EditorState& state,Target target,double value)
{
    switch(target)
    {
    case Target::Border:state.borderThickness=value;break;
    case Target::Grid:state.gridThickness=value;break;
    case Target::Axis:state.axisWidth=value;break;
    case Target::XAxis:state.xAxisStyleOverride=1;state.xAxisWidth=value;break;
    case Target::YAxis:state.yAxisStyleOverride=1;state.yAxisWidth=value;break;
    case Target::Ticks:state.tickStyleOverride=1;state.axisTickWidth=value;break;
    case Target::AreaFill:break;
    case Target::AreaStroke:state.areaStrokeWidth=value;break;
    case Target::AxisLabels:break;
    case Target::Mean:state.meanLineWidth=value;break;
    case Target::StandardDeviation:state.sdBoundaryLineWidth=value;break;
    case Target::Regression:state.regressionWidth=value;break;
    case Target::Residual:state.residualLineWidth=value;break;
    case Target::Outlier:state.outlierSize=value;break;
    case Target::Fitting:state.curveWidth=value;break;
    case Target::Function:state.functionWidth=value;break;
    case Target::BoxBorder:state.boxBorderWidth=value;break;
    case Target::BoxMedian:state.boxMedianWidth=value;break;
    case Target::BoxWhisker:state.boxWhiskerWidth=value;break;
    case Target::Distribution:state.distributionCurveWidth=value;break;
    default:break;
    }
}

bool SupportsOpacity(Target target) noexcept
{
    return target!=Target::AxisLabels&&target!=Target::Outlier&&target!=Target::HeatmapLow&&
        target!=Target::HeatmapHigh&&target!=Target::Distribution&&target!=Target::BoxBorder&&
        target!=Target::BoxMedian&&target!=Target::BoxWhisker;
}
bool SupportsWidth(Target target) noexcept
{
    return target!=Target::Series&&target!=Target::Background&&
        target!=Target::AxisLabels&&target!=Target::AreaFill&&
        target!=Target::BoxFill&&target!=Target::HeatmapLow&&target!=Target::HeatmapHigh;
}

void LoadTarget(Session& state)
{
    state.synchronizing=true;
    const Target target=CurrentTarget(state);
    SetWindowTextW(state.opacity,Standalone::PresentationLayout::FormatNumber(
        Opacity(state.candidate,target),1).c_str());
    SetWindowTextW(state.width,Standalone::PresentationLayout::FormatNumber(
        Width(state.candidate,target),2).c_str());
    EnableWindow(state.opacity,SupportsOpacity(target));
    EnableWindow(state.width,SupportsWidth(target));
    state.synchronizing=false;
}

bool Parse(HWND edit,double& value)
{
    wchar_t text[64]{};GetWindowTextW(edit,text,64);wchar_t* end=nullptr;
    value=wcstod(text,&end);return end!=text&&*end==L'\0'&&std::isfinite(value);
}

void Publish(Session& state)
{
    if(state.synchronizing)return;
    const Target target=CurrentTarget(state);
    double opacity=100.0,width=1.0;
    if((SupportsOpacity(target)&&(!Parse(state.opacity,opacity)||opacity<0||opacity>100))||
       (SupportsWidth(target)&&(!Parse(state.width,width)||width<0)))
    {SetWindowTextW(state.status,GetString(UIStringKey::InvalidType).data());return;}
    EditorState candidate=state.candidate;
    if(SupportsOpacity(target))SetOpacity(candidate,target,opacity);
    if(SupportsWidth(target))SetWidth(candidate,target,width);
    std::wstring error;
    if(!ValidateEditorState(candidate,error))
    {SetWindowTextW(state.status,error.c_str());return;}
    state.candidate=std::move(candidate);
    SetWindowTextW(state.status,GetString(UIStringKey::Ready).data());
    if(state.callback)state.callback(state.candidate,state.context);
}

LRESULT CALLBACK Procedure(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    Session* state=State(window);
    switch(message)
    {
    case WM_CREATE:
    {
        state=static_cast<Session*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
        state->window=window;SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(state));
        Control(window,L"STATIC",GetString(UIStringKey::Style).data(),SS_LEFT,20);
        state->target=Control(window,WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,IdTarget);
        state->color=Control(window,L"BUTTON",GetString(UIStringKey::Choose).data(),BS_PUSHBUTTON|WS_TABSTOP,IdColor);
        const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
        Control(window,L"STATIC",zh?L"透明度 (%)":L"Opacity (%)",SS_LEFT,21);
        state->opacity=Control(window,L"EDIT",L"100",WS_BORDER|WS_TABSTOP,IdOpacity);
        Control(window,L"STATIC",zh?L"寬度":L"Width",SS_LEFT,22);
        state->width=Control(window,L"EDIT",L"1",WS_BORDER|WS_TABSTOP,IdWidth);
        state->status=Control(window,L"STATIC",GetString(UIStringKey::Ready).data(),SS_LEFT,IdStatus);
        Control(window,L"BUTTON",zh?L"預設":L"Default",BS_PUSHBUTTON|WS_TABSTOP,IdDefault);
        Control(window,L"BUTTON",zh?L"淺色":L"Light",BS_PUSHBUTTON|WS_TABSTOP,IdLight);
        Control(window,L"BUTTON",zh?L"深色":L"Dark",BS_PUSHBUTTON|WS_TABSTOP,IdDark);
        Control(window,L"BUTTON",zh?L"出版":L"Publication",BS_PUSHBUTTON|WS_TABSTOP,IdPublication);
        Control(window,L"BUTTON",zh?L"確定":L"OK",BS_DEFPUSHBUTTON|WS_TABSTOP,IdOk);
        Control(window,L"BUTTON",GetString(UIStringKey::Cancel).data(),BS_PUSHBUTTON|WS_TABSTOP,IdCancel);
        Add(state->target,GetString(UIStringKey::UnifiedColor),Target::Series);
        Add(state->target,GetString(UIStringKey::BackgroundColor),Target::Background);
        Add(state->target,zh?L"\u80cc\u666f\u908a\u6846":L"Background border",Target::Border);
        const bool cartesian=state->candidate.chartType==0||
            state->candidate.chartType==1||state->candidate.chartType==2||
            state->candidate.chartType==7||state->candidate.chartType==8;
        if(cartesian)
        {
            Add(state->target,GetString(UIStringKey::GridRows),Target::Grid);
            Add(state->target,GetString(UIStringKey::AxisColor),Target::Axis);
            Add(state->target,zh?L"X \u8ef8":L"X axis",Target::XAxis);
            Add(state->target,zh?L"Y \u8ef8":L"Y axis",Target::YAxis);
            Add(state->target,zh?L"\u523b\u5ea6":L"Ticks",Target::Ticks);
            Add(state->target,zh?L"\u8ef8\u6a19\u7c64 / \u5716\u4f8b\u6587\u5b57":
                L"Axis labels / legend text",Target::AxisLabels);
        }
        if(state->candidate.chartType==7||state->candidate.chartType==8)
        {
            Add(state->target,zh?L"\u5340\u57df\u586b\u8272":L"Area fill",Target::AreaFill);
            Add(state->target,zh?L"\u5340\u57df\u908a\u754c":L"Area boundary",Target::AreaStroke);
        }
        Add(state->target,GetString(UIStringKey::MeanLineColor),Target::Mean);
        Add(state->target,GetString(UIStringKey::StandardDeviationBandColor),Target::StandardDeviation);
        Add(state->target,GetString(UIStringKey::RegressionColor),Target::Regression);
        Add(state->target,GetString(UIStringKey::ResidualLineColor),Target::Residual);
        Add(state->target,GetString(UIStringKey::OutlierColor),Target::Outlier);
        Add(state->target,GetString(UIStringKey::CurveColor),Target::Fitting);
        Add(state->target,GetString(UIStringKey::FunctionColor),Target::Function);
        if(state->candidate.chartType==4)
        {
            Add(state->target,GetString(UIStringKey::BoxFillColor),Target::BoxFill);
            Add(state->target,GetString(UIStringKey::BoxBorderColor),Target::BoxBorder);
            Add(state->target,GetString(UIStringKey::MedianColor),Target::BoxMedian);
            Add(state->target,GetString(UIStringKey::WhiskerColor),Target::BoxWhisker);
        }
        Add(state->target,GetString(UIStringKey::HeatmapLowColor),Target::HeatmapLow);
        Add(state->target,GetString(UIStringKey::HeatmapHighColor),Target::HeatmapHigh);
        Add(state->target,GetString(UIStringKey::DistributionCurveColor),Target::Distribution);
        SendMessageW(state->target,CB_SETCURSEL,0,0);LoadTarget(*state);
        return 0;
    }
    case WM_SIZE:
        if(state)
        {
            RECT c{};GetClientRect(window,&c);const int dpi=static_cast<int>(
                GetDpiForWindow(window));const auto scale=[&](int v){return MulDiv(v,
                dpi?dpi:96,96);};const int m=scale(14),gap=scale(10),
                w=c.right-m*2,h=scale(28),label=scale(20);int y=m;
            MoveWindow(GetDlgItem(window,20),m,y,w,label,TRUE);y+=label+scale(4);
            MoveWindow(state->target,m,y,w,scale(230),TRUE);y+=h+gap;
            MoveWindow(state->color,m,y,w,h,TRUE);y+=h+gap;
            const int half=(w-gap)/2;
            MoveWindow(GetDlgItem(window,21),m,y,half,label,TRUE);
            MoveWindow(GetDlgItem(window,22),m+half+gap,y,half,label,TRUE);y+=label+scale(3);
            MoveWindow(state->opacity,m,y,half,h,TRUE);
            MoveWindow(state->width,m+half+gap,y,half,h,TRUE);y+=h+gap+scale(4);
            const int presetWidth=(w-gap*3)/4;
            MoveWindow(GetDlgItem(window,IdDefault),m,y,presetWidth,h,TRUE);
            MoveWindow(GetDlgItem(window,IdLight),m+presetWidth+gap,y,presetWidth,h,TRUE);
            MoveWindow(GetDlgItem(window,IdDark),m+(presetWidth+gap)*2,y,presetWidth,h,TRUE);
            MoveWindow(GetDlgItem(window,IdPublication),m+(presetWidth+gap)*3,y,presetWidth,h,TRUE);
            y+=h+gap;MoveWindow(state->status,m,y,w,scale(36),TRUE);
            MoveWindow(GetDlgItem(window,IdOk),c.right-m-scale(206),c.bottom-m-h,
                scale(96),h,TRUE);
            MoveWindow(GetDlgItem(window,IdCancel),c.right-m-scale(102),c.bottom-m-h,
                scale(102),h,TRUE);
        }return 0;
    case WM_COMMAND:
        if(!state)break;
        if(LOWORD(wParam)==IdTarget&&HIWORD(wParam)==CBN_SELCHANGE)
        {LoadTarget(*state);return 0;}
        if(LOWORD(wParam)==IdColor&&HIWORD(wParam)==BN_CLICKED)
        {
            const Target target=CurrentTarget(*state);static COLORREF custom[16]{};
            CHOOSECOLORW picker{sizeof(picker)};picker.hwndOwner=window;
            picker.rgbResult=ColorCodec::InternalRgbToColorRef(Color(state->candidate,target));
            picker.lpCustColors=custom;picker.Flags=CC_FULLOPEN|CC_RGBINIT;
            if(ChooseColorW(&picker))
            {
                Color(state->candidate,target)=ColorCodec::ColorRefToInternalRgb(picker.rgbResult);
                if(target==Target::Series||target==Target::AreaFill||
                    target==Target::AreaStroke)
                    state->candidate.colorRule.mode=ColorRules::ColorMode::Unified;
                if(target==Target::AxisLabels)state->candidate.axisLabelColorMode=1;
                if(target==Target::XAxis)state->candidate.xAxisStyleOverride=1;
                if(target==Target::YAxis)state->candidate.yAxisStyleOverride=1;
                if(target==Target::Ticks)state->candidate.tickStyleOverride=1;
                if(state->callback)state->callback(state->candidate,state->context);
            }
            return 0;
        }
        if((LOWORD(wParam)==IdOpacity||LOWORD(wParam)==IdWidth)&&HIWORD(wParam)==EN_CHANGE)
        {Publish(*state);return 0;}
        if(LOWORD(wParam)>=IdDefault&&LOWORD(wParam)<=IdPublication&&
            HIWORD(wParam)==BN_CLICKED)
        {
            EditorState preset=state->candidate;
            const int id=LOWORD(wParam);
            const bool light=id==IdLight||id==IdPublication;
            preset.backgroundColor=light?0x00FFFFFFu:0x00181818u;
            preset.axisColor=preset.gridColor=preset.axisLabelColor=
                preset.axisTitleColor=light?0x00202020u:0x00E8E8E8u;
            preset.xAxisStyleOverride=preset.yAxisStyleOverride=
                preset.tickStyleOverride=0;
            preset.gridOpacity=id==IdPublication?25.0:40.0;
            preset.gridThickness=id==IdPublication?.75:1.0;
            preset.axisWidth=id==IdPublication?1.5:3.0;
            preset.areaFillOpacity=id==IdPublication?30.0:45.0;
            if(id==IdDefault)
            {
                const EditorState defaults;
                preset.backgroundColor=defaults.backgroundColor;
                preset.axisColor=defaults.axisColor;
                preset.axisLabelColor=defaults.axisLabelColor;
                preset.axisTitleColor=defaults.axisTitleColor;
                preset.gridColor=defaults.gridColor;
                preset.gridOpacity=defaults.gridOpacity;
                preset.gridThickness=defaults.gridThickness;
                preset.axisWidth=defaults.axisWidth;
                preset.axisOpacity=defaults.axisOpacity;
                preset.areaFillOpacity=defaults.areaFillOpacity;
                preset.areaStrokeOpacity=defaults.areaStrokeOpacity;
                preset.areaStrokeWidth=defaults.areaStrokeWidth;
            }
            state->candidate=std::move(preset);LoadTarget(*state);
            if(state->callback)state->callback(state->candidate,state->context);
            return 0;
        }
        if(LOWORD(wParam)==IdOk&&HIWORD(wParam)==BN_CLICKED)
        {state->done=true;DestroyWindow(window);return 0;}
        if(LOWORD(wParam)==IdCancel&&HIWORD(wParam)==BN_CLICKED)
        {if(state->callback)state->callback(state->initial,state->context);
         state->done=true;DestroyWindow(window);return 0;}
        break;
    case WM_CLOSE:if(state){if(state->callback)state->callback(state->initial,
        state->context);state->done=true;}DestroyWindow(window);return 0;
    case WM_ERASEBKGND:
        if(state){RECT c{};GetClientRect(window,&c);HBRUSH b=CreateSolidBrush(
            Workflow::WorkspaceUI::Current::Panel);FillRect(reinterpret_cast<HDC>(wParam),&c,b);
            DeleteObject(b);return 1;}break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
        SetTextColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Panel);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Panel);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetTextColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Input);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Input);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    case WM_NCDESTROY:return 0;
    }
    return DefWindowProcW(window,message,wParam,lParam);
}
}

void ShowStandaloneStyleDialog(HWND owner,const EditorState& initial,
    StandaloneStyleCandidateCallback callback,void* context)
{
    WNDCLASSW wc{};wc.lpfnWndProc=Procedure;wc.hInstance=GetModuleHandleW(nullptr);
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));wc.hbrBackground=nullptr;
    wc.lpszClassName=kClassName;RegisterClassW(&wc);
    Session state{initial,initial,callback,context};
    const UINT dpi=GetDpiForWindow(owner);
    HWND window=CreateWindowExW(WS_EX_TOOLWINDOW,kClassName,
        GetString(UIStringKey::Style).data(),WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_THICKFRAME,
        CW_USEDEFAULT,CW_USEDEFAULT,MulDiv(520,dpi?dpi:96,96),
        MulDiv(360,dpi?dpi:96,96),owner,nullptr,GetModuleHandleW(nullptr),&state);
    if(!window)return;
    EnableWindow(owner,FALSE);ShowWindow(window,SW_SHOW);SetForegroundWindow(window);
    MSG message{};
    while(!state.done&&GetMessageW(&message,nullptr,0,0)>0)
    {
        if(!IsDialogMessageW(window,&message))
        {TranslateMessage(&message);DispatchMessageW(&message);}
    }
    EnableWindow(owner,TRUE);SetForegroundWindow(owner);
}
