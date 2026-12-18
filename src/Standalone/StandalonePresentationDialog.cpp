#define WIN32_LEAN_AND_MEAN
#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/StandalonePresentationDialog.h"

#include "ColorCodec.h"
#include "ColorRule.h"
#include "ChartType.h"
#include "AxisTextLayout.h"
#include "Standalone/StandaloneParametricControls.h"
#include "Standalone/StandalonePresentationLayout.h"
#include "UIStrings.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <algorithm>
#include <cmath>
#include <commctrl.h>
#include <commdlg.h>
#include <uxtheme.h>
#include <string>

namespace
{
constexpr wchar_t kClassName[]=L"BasicS.PresentationDialog";
enum : int {IdTabs=9290,IdTitle=9301,IdSubtitle,IdTitleSize,IdSubtitleSize,
    IdTitleColor,IdSubtitleColor,IdLegend,IdLegendTextSize,IdLegendSwatchSize,
    IdChartPadding,IdSeries,IdStrokeColor,IdFillColor,IdWidth,IdStrokePattern,
    IdFillOpacity,IdMarker,IdMarkerSize,IdVisible,IdWhiskerMultiplier,IdStatus,
    IdOk=IDOK,IdCancel=IDCANCEL};
struct Session
{
    EditorState initial,candidate;
    DataModel::ResolvedChartPresentation presentation;
    StandalonePresentationCandidateCallback callback{};void* context{};
    HWND tabs{},title{},subtitle{},titleSize{},subtitleSize{},titleColor{},subtitleColor{},
        legend{},legendTextSize{},legendSwatchSize{},chartPadding{},series{},
        stroke{},fill{},width{},strokePattern{},opacity{},marker{},markerSize{},
        visible{},whiskerMultiplier{},status{};
    bool synchronizing=false,done=false,chinese=false;
};

HWND Add(HWND parent,const wchar_t* kind,const wchar_t* text,DWORD style,int id)
{HWND value=CreateWindowExW(0,kind,text,WS_CHILD|WS_VISIBLE|style,0,0,1,1,
    parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
    GetModuleHandleW(nullptr),nullptr);if(value){SetWindowTheme(value,
    Workflow::WorkspaceUI::Native::ThemeName(),nullptr);Workflow::WorkspaceUI::Native::ApplyControl(value);}return value;}
std::wstring Text(HWND control){const int n=GetWindowTextLengthW(control);
    std::wstring value(static_cast<std::size_t>(n)+1,L'\0');GetWindowTextW(
    control,value.data(),n+1);value.resize(n);return value;}
bool Number(HWND control,double& value){const auto text=Text(control);
    wchar_t* end=nullptr;value=wcstod(text.c_str(),&end);return end!=text.c_str()&&
        *end==L'\0'&&std::isfinite(value);}
int SelectionData(HWND combo,int fallback=0){const LRESULT index=SendMessageW(
    combo,CB_GETCURSEL,0,0);return index<0?fallback:static_cast<int>(SendMessageW(
    combo,CB_GETITEMDATA,index,0));}
void Combo(HWND combo,const wchar_t* text,int data){const LRESULT index=
    SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text));
    SendMessageW(combo,CB_SETITEMDATA,index,data);}
void SetCombo(HWND combo,int data){for(int index=0;index<SendMessageW(combo,
    CB_GETCOUNT,0,0);++index)if(SendMessageW(combo,CB_GETITEMDATA,index,0)==data)
    {SendMessageW(combo,CB_SETCURSEL,index,0);return;}}
std::wstring ColorText(std::uint32_t color){const auto text=
    ColorCodec::FormatHostColorRRGGBB(color);return L"#"+
    std::wstring(text.begin(),text.end());}

std::size_t SeriesIndex(const Session& state)
{const int index=static_cast<int>(SendMessageW(state.series,CB_GETCURSEL,0,0));
 return index<0?0:static_cast<std::size_t>(index);}
SeriesVisualStyle& EnsureStyle(Session& state)
{
    const std::size_t index=(std::min)(SeriesIndex(state),
        state.presentation.series.size()-1);
    const auto& identity=state.presentation.series[index].stableSeriesIdentity;
    auto found=std::find_if(state.candidate.seriesStyles.begin(),
        state.candidate.seriesStyles.end(),[&](const auto& value)
        {return value.stableSeriesIdentity==identity;});
    if(found!=state.candidate.seriesStyles.end())return *found;
    SeriesVisualStyle value;value.stableSeriesIdentity=identity;
    value.strokeColor=ColorRules::PaletteColor(state.candidate.colorRule.palette,index);
    value.fillColor=value.strokeColor;value.strokeWidth=state.candidate.areaStrokeWidth;
    value.fillOpacity=state.candidate.areaFillOpacity;
    value.markerShape=state.candidate.markerShape;
    value.markerSize=state.candidate.markerSize;
    state.candidate.seriesStyles.push_back(std::move(value));
    return state.candidate.seriesStyles.back();
}
void LoadSeries(Session& state)
{
    if(state.presentation.series.empty())return;state.synchronizing=true;
    const auto& style=EnsureStyle(state);
    SetWindowTextW(state.stroke,((state.chinese?L"線條顏色 ":L"Stroke color ")+
        ColorText(style.strokeColor)).c_str());
    SetWindowTextW(state.fill,((state.chinese?L"填色顏色 ":L"Fill color ")+
        ColorText(style.fillColor)).c_str());
    SetWindowTextW(state.width,Standalone::PresentationLayout::FormatNumber(
        style.strokeWidth,2).c_str());
    SetCombo(state.strokePattern,style.strokePattern);
    SetWindowTextW(state.opacity,Standalone::PresentationLayout::FormatNumber(
        style.fillOpacity,1).c_str());
    SetCombo(state.marker,style.markerShape);
    SetWindowTextW(state.markerSize,Standalone::PresentationLayout::FormatNumber(
        style.markerSize,1).c_str());
    SendMessageW(state.visible,BM_SETCHECK,style.visible?BST_CHECKED:BST_UNCHECKED,0);
    state.synchronizing=false;
}
void Publish(Session& state)
{
    if(state.synchronizing)return;
    EditorState candidate=state.candidate;candidate.chartTitle=Text(state.title);
    candidate.chartSubtitle=Text(state.subtitle);
    candidate.legendPosition=static_cast<ChartLegendPosition>(SelectionData(
        state.legend,0));
    double titleSize=0,subtitleSize=0,legendText=0,legendSwatch=0,padding=0;
    if(!Number(state.titleSize,titleSize)||titleSize<8||titleSize>96||
        !Number(state.subtitleSize,subtitleSize)||subtitleSize<8||subtitleSize>72||
        !Number(state.legendTextSize,legendText)||legendText<8||legendText>72||
        !Number(state.legendSwatchSize,legendSwatch)||legendSwatch<4||legendSwatch>48||
        !Number(state.chartPadding,padding)||padding<0||padding>100)
    {SetWindowTextW(state.status,state.chinese?L"標題、圖例或邊距數值無效。":
        L"Invalid title, legend, or padding value.");return;}
    candidate.chartTitleSize=titleSize;candidate.chartSubtitleSize=subtitleSize;
    candidate.legendTextSize=legendText;candidate.legendSwatchSize=legendSwatch;
    candidate.chartPadding=padding;
    if(candidate.chartType==static_cast<int>(ChartType::BoxPlot))
    {
        double multiplier=0.0;
        if(!Number(state.whiskerMultiplier,multiplier)||multiplier<0.0||
            multiplier>20.0)
        {SetWindowTextW(state.status,state.chinese?L"鬚值倍數必須介於 0 到 20。":
            L"Whisker multiplier must be between 0 and 20.");return;}
        candidate.boxWhiskerMultiplier=multiplier;
    }
    if(!state.presentation.series.empty())
    {
        state.candidate=std::move(candidate);auto& style=EnsureStyle(state);
        double width=0,opacity=0,size=0;
        if(!Number(state.width,width)||width<0||width>100||
            !Number(state.opacity,opacity)||opacity<0||opacity>100||
            !Number(state.markerSize,size)||size<0||size>100)
        {SetWindowTextW(state.status,state.chinese?L"視覺參數無效。":
            L"Invalid visual parameter.");return;}
        style.strokeWidth=width;style.fillOpacity=opacity;
        style.strokePattern=SelectionData(state.strokePattern,0);
        style.markerShape=SelectionData(state.marker,0);style.markerSize=size;
        style.visible=SendMessageW(state.visible,BM_GETCHECK,0,0)==BST_CHECKED;
        candidate=state.candidate;
    }
    std::wstring error;if(!ValidateEditorState(candidate,error))
    {SetWindowTextW(state.status,error.c_str());return;}
    state.candidate=std::move(candidate);SetWindowTextW(state.status,
        GetString(UIStringKey::Ready).data());
    if(state.callback)state.callback(state.candidate,state.context);
}
void ChooseColor(HWND owner,Session& state,bool fill)
{
    if(state.presentation.series.empty())return;
    auto& style=EnsureStyle(state);static COLORREF custom[16]{};
    CHOOSECOLORW picker{sizeof(picker)};picker.hwndOwner=owner;
    picker.rgbResult=ColorCodec::InternalRgbToColorRef(fill?style.fillColor:
        style.strokeColor);picker.lpCustColors=custom;picker.Flags=CC_FULLOPEN|CC_RGBINIT;
    if(!ChooseColorW(&picker))return;
    (fill?style.fillColor:style.strokeColor)=ColorCodec::ColorRefToInternalRgb(
        picker.rgbResult);LoadSeries(state);Publish(state);
}
void ChooseHeadingColor(HWND owner,Session& state,bool subtitle)
{
    static COLORREF custom[16]{};auto& color=subtitle?
        state.candidate.chartSubtitleColor:state.candidate.chartTitleColor;
    CHOOSECOLORW picker{sizeof(picker)};picker.hwndOwner=owner;
    picker.rgbResult=ColorCodec::InternalRgbToColorRef(color);
    picker.lpCustColors=custom;picker.Flags=CC_FULLOPEN|CC_RGBINIT;
    if(!ChooseColorW(&picker))return;
    color=ColorCodec::ColorRefToInternalRgb(picker.rgbResult);
    SetWindowTextW(subtitle?state.subtitleColor:state.titleColor,
        ColorText(color).c_str());Publish(state);
}

Standalone::PresentationLayout::Page CurrentPage(const Session& state)
{
    const int index=static_cast<int>(SendMessageW(state.tabs,TCM_GETCURSEL,0,0));
    return static_cast<Standalone::PresentationLayout::Page>((std::clamp)(index,0,2));
}

void ShowPageControls(HWND window,Session& state)
{
    using Page=Standalone::PresentationLayout::Page;const Page page=CurrentPage(state);
    const auto show=[&](HWND control,bool visible){if(control)ShowWindow(control,
        visible?SW_SHOW:SW_HIDE);};
    const auto showId=[&](int id,bool visible){show(GetDlgItem(window,id),visible);};
    const bool titles=page==Page::TitlesLegend,series=page==Page::Series,
        layout=page==Page::LayoutTheme;
    for(int id:{9401,9410,9411,9402,9412,9413,9403,9414,9415})showId(id,titles);
    for(HWND control:{state.title,state.titleSize,state.titleColor,state.subtitle,
        state.subtitleSize,state.subtitleColor,state.legend,state.legendTextSize,
        state.legendSwatchSize})show(control,titles);
    for(int id:{9404,9417,9418,9419,9420,9421})showId(id,series);
    for(HWND control:{state.series,state.stroke,state.fill,state.width,
        state.strokePattern,state.opacity,state.marker,state.markerSize,
        state.visible})show(control,series);
    for(int id:{9416,9405,9422})showId(id,layout);
    show(state.chartPadding,layout);show(state.whiskerMultiplier,layout);
}

void LayoutPage(HWND window,Session& state)
{
    RECT client{};GetClientRect(window,&client);const int dpi=static_cast<int>(
        GetDpiForWindow(window));const auto scale=[&](int value){return MulDiv(
        value,dpi?dpi:96,96);};const int margin=scale(14),gap=scale(10),row=scale(27);
    MoveWindow(state.tabs,margin,margin,client.right-margin*2,
        client.bottom-margin*2-scale(66),TRUE);
    RECT page{margin,margin,client.right-margin,client.bottom-margin-scale(66)};
    TabCtrl_AdjustRect(state.tabs,FALSE,&page);const int left=page.left+scale(10),
        right=page.right-scale(10),width=(std::max)(1,right-left),
        labelWidth=(std::min)(scale(178),width/2),controlX=left+labelWidth+gap,
        controlWidth=(std::max)(1,right-controlX);int y=page.top+scale(12);
    const auto field=[&](int label,HWND control,bool combo=false)
    {MoveWindow(GetDlgItem(window,label),left,y,labelWidth,scale(20),TRUE);
     MoveWindow(control,controlX,y,(std::max)(1,controlWidth),combo?scale(170):row,TRUE);
     y+=row+gap;};
    const auto twoButtons=[&](HWND first,HWND second)
    {const int half=(width-gap)/2;MoveWindow(first,left,y,half,row,TRUE);
     MoveWindow(second,left+half+gap,y,half,row,TRUE);y+=row+gap;};
    using Page=Standalone::PresentationLayout::Page;
    switch(CurrentPage(state))
    {
    case Page::TitlesLegend:
        field(9401,state.title);field(9410,state.titleSize);field(9411,state.titleColor);
        field(9402,state.subtitle);field(9412,state.subtitleSize);field(9413,state.subtitleColor);
        field(9403,state.legend,true);field(9414,state.legendTextSize);
        field(9415,state.legendSwatchSize);break;
    case Page::Series:
        field(9404,state.series,true);twoButtons(state.stroke,state.fill);
        field(9417,state.width);field(9418,state.strokePattern,true);
        field(9419,state.opacity);field(9420,state.marker,true);
        field(9421,state.markerSize);MoveWindow(state.visible,controlX,y,controlWidth,row,TRUE);break;
    case Page::LayoutTheme:
        field(9416,state.chartPadding);field(9405,state.whiskerMultiplier);
        MoveWindow(GetDlgItem(window,9422),left,y,width,scale(56),TRUE);break;
    }
    MoveWindow(state.status,margin,client.bottom-margin-scale(58),
        client.right-margin*2-scale(210),scale(48),TRUE);
    MoveWindow(GetDlgItem(window,IdOk),client.right-margin-scale(196),
        client.bottom-margin-row,scale(92),row,TRUE);
    MoveWindow(GetDlgItem(window,IdCancel),client.right-margin-scale(96),
        client.bottom-margin-row,scale(96),row,TRUE);
    ShowPageControls(window,state);
}
LRESULT CALLBACK Procedure(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    auto* state=reinterpret_cast<Session*>(GetWindowLongPtrW(window,GWLP_USERDATA));
    switch(message)
    {
    case WM_NCCREATE:SetWindowLongPtrW(window,GWLP_USERDATA,
        reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams));return TRUE;
    case WM_CREATE:
    {
        state=reinterpret_cast<Session*>(GetWindowLongPtrW(window,GWLP_USERDATA));
        if(!state)return -1;const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
        state->chinese=zh;state->tabs=Add(window,WC_TABCONTROLW,L"",WS_TABSTOP|TCS_SINGLELINE,IdTabs);
        const wchar_t* tabEn[]{L"Titles && Legend",L"Series Styling",L"Layout && Theme"};
        const wchar_t* tabZh[]{L"標題與圖例",L"數列樣式",L"版面與主題"};
        for(int index=0;index<3;++index){TCITEMW item{TCIF_TEXT};item.pszText=
            const_cast<wchar_t*>(zh?tabZh[index]:tabEn[index]);SendMessageW(state->tabs,
            TCM_INSERTITEMW,index,reinterpret_cast<LPARAM>(&item));}
        SendMessageW(state->tabs,TCM_SETCURSEL,0,0);
        Add(window,L"STATIC",zh?L"\u5716\u8868\u6a19\u984c":L"Chart title",SS_LEFT,9401);
        state->title=Add(window,L"EDIT",state->candidate.chartTitle.c_str(),WS_BORDER|WS_TABSTOP,IdTitle);
        Add(window,L"STATIC",zh?L"\u6a19\u984c\u5b57\u7d1a":L"Title size",SS_LEFT,9410);
        state->titleSize=Add(window,L"EDIT",Standalone::PresentationLayout::FormatNumber(
            state->candidate.chartTitleSize,1).c_str(),WS_BORDER|WS_TABSTOP,IdTitleSize);
        Add(window,L"STATIC",zh?L"\u6a19\u984c\u984f\u8272":L"Title color",SS_LEFT,9411);
        state->titleColor=Add(window,L"BUTTON",ColorText(state->candidate.chartTitleColor).c_str(),WS_TABSTOP,IdTitleColor);
        Add(window,L"STATIC",zh?L"\u526f\u6a19\u984c":L"Subtitle",SS_LEFT,9402);
        state->subtitle=Add(window,L"EDIT",state->candidate.chartSubtitle.c_str(),WS_BORDER|WS_TABSTOP,IdSubtitle);
        Add(window,L"STATIC",zh?L"\u526f\u6a19\u984c\u5b57\u7d1a":L"Subtitle size",SS_LEFT,9412);
        state->subtitleSize=Add(window,L"EDIT",Standalone::PresentationLayout::FormatNumber(
            state->candidate.chartSubtitleSize,1).c_str(),WS_BORDER|WS_TABSTOP,IdSubtitleSize);
        Add(window,L"STATIC",zh?L"\u526f\u6a19\u984c\u984f\u8272":L"Subtitle color",SS_LEFT,9413);
        state->subtitleColor=Add(window,L"BUTTON",ColorText(state->candidate.chartSubtitleColor).c_str(),WS_TABSTOP,IdSubtitleColor);
        Add(window,L"STATIC",zh?L"\u5716\u4f8b\u4f4d\u7f6e":L"Legend position",SS_LEFT,9403);
        state->legend=Add(window,WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|WS_TABSTOP,IdLegend);
        const wchar_t* legendEn[]{L"Automatic",L"Top",L"Bottom",L"Left",L"Right",L"Hidden"};
        const wchar_t* legendZh[]{L"\u81ea\u52d5",L"\u4e0a",L"\u4e0b",L"\u5de6",L"\u53f3",L"\u96b1\u85cf"};
        for(int index=0;index<6;++index)Combo(state->legend,zh?legendZh[index]:legendEn[index],index);
        SetCombo(state->legend,static_cast<int>(state->candidate.legendPosition));
        Add(window,L"STATIC",zh?L"\u5716\u4f8b\u5b57\u7d1a":L"Legend text size",SS_LEFT,9414);
        state->legendTextSize=Add(window,L"EDIT",Standalone::PresentationLayout::FormatNumber(
            state->candidate.legendTextSize,1).c_str(),WS_BORDER|WS_TABSTOP,IdLegendTextSize);
        Add(window,L"STATIC",zh?L"\u5716\u4f8b\u8272\u584a":L"Legend swatch size",SS_LEFT,9415);
        state->legendSwatchSize=Add(window,L"EDIT",Standalone::PresentationLayout::FormatNumber(
            state->candidate.legendSwatchSize,1).c_str(),WS_BORDER|WS_TABSTOP,IdLegendSwatchSize);
        Add(window,L"STATIC",zh?L"\u5716\u8868\u908a\u8ddd":L"Chart padding",SS_LEFT,9416);
        state->chartPadding=Add(window,L"EDIT",Standalone::PresentationLayout::FormatNumber(
            state->candidate.chartPadding,1).c_str(),WS_BORDER|WS_TABSTOP,IdChartPadding);
        (void)Standalone::ParametricControls::AttachDraggableNumericEdit(
            state->titleSize,{8.0,96.0,1.0,20.0,1});
        (void)Standalone::ParametricControls::AttachDraggableNumericEdit(
            state->subtitleSize,{8.0,72.0,1.0,13.0,1});
        (void)Standalone::ParametricControls::AttachDraggableNumericEdit(
            state->legendTextSize,{8.0,72.0,1.0,12.0,1});
        (void)Standalone::ParametricControls::AttachDraggableNumericEdit(
            state->legendSwatchSize,{4.0,48.0,1.0,12.0,1});
        (void)Standalone::ParametricControls::AttachDraggableNumericEdit(
            state->chartPadding,{0.0,100.0,1.0,12.0,1});
        Add(window,L"STATIC",zh?L"\u7cfb\u5217":L"Series",SS_LEFT,9404);
        state->series=Add(window,WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|WS_TABSTOP,IdSeries);
        for(const auto& series:state->presentation.series)
        {const std::wstring name=Utf8AxisLabel(series.displayName);
         SendMessageW(state->series,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name.c_str()));}
        SendMessageW(state->series,CB_SETCURSEL,0,0);
        state->stroke=Add(window,L"BUTTON",zh?L"線條顏色":L"Stroke color",WS_TABSTOP,IdStrokeColor);
        state->fill=Add(window,L"BUTTON",zh?L"填色顏色":L"Fill color",WS_TABSTOP,IdFillColor);
        Add(window,L"STATIC",zh?L"\u7dda\u5bec":L"Stroke width",SS_LEFT,9417);
        state->width=Add(window,L"EDIT",L"2",WS_BORDER|WS_TABSTOP,IdWidth);
        Add(window,L"STATIC",zh?L"\u7dda\u578b":L"Stroke pattern",SS_LEFT,9418);
        state->strokePattern=Add(window,WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|WS_TABSTOP,IdStrokePattern);
        Combo(state->strokePattern,zh?L"\u5be6\u7dda":L"Solid",0);
        Combo(state->strokePattern,zh?L"\u865b\u7dda":L"Dashed",1);
        Combo(state->strokePattern,zh?L"\u9ede\u7dda":L"Dotted",2);
        Add(window,L"STATIC",zh?L"\u586b\u8272\u900f\u660e\u5ea6":L"Fill opacity",SS_LEFT,9419);
        state->opacity=Add(window,L"EDIT",L"45",WS_BORDER|WS_TABSTOP,IdFillOpacity);
        Add(window,L"STATIC",zh?L"\u6a19\u8a18\u5f62\u72c0":L"Marker",SS_LEFT,9420);
        state->marker=Add(window,WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|WS_TABSTOP,IdMarker);
        const wchar_t* markerEn[]{L"Circle",L"Square",L"Diamond",L"Triangle",L"Cross"};
        const wchar_t* markerZh[]{L"圓形",L"方形",L"菱形",L"三角形",L"十字"};
        for(int index=0;index<5;++index)Combo(state->marker,zh?markerZh[index]:markerEn[index],index);
        Add(window,L"STATIC",zh?L"\u6a19\u8a18\u5927\u5c0f":L"Marker size",SS_LEFT,9421);
        state->markerSize=Add(window,L"EDIT",L"5",WS_BORDER|WS_TABSTOP,IdMarkerSize);
        (void)Standalone::ParametricControls::AttachDraggableNumericEdit(
            state->width,{0.0,100.0,0.25,2.0,2});
        (void)Standalone::ParametricControls::AttachDraggableNumericEdit(
            state->opacity,{0.0,100.0,1.0,45.0,1});
        (void)Standalone::ParametricControls::AttachDraggableNumericEdit(
            state->markerSize,{0.0,100.0,0.5,5.0,1});
        state->visible=Add(window,L"BUTTON",zh?L"\u986f\u793a\u7cfb\u5217":L"Series visible",
            BS_AUTOCHECKBOX|WS_TABSTOP,IdVisible);
        Add(window,L"STATIC",zh?L"\u7bb1\u578b\u5716\u9b0d\u503c\u500d\u6578 (IQR)":
            L"Box Plot whisker multiplier (IQR)",SS_LEFT,9405);
        state->whiskerMultiplier=Add(window,L"EDIT",
            Standalone::PresentationLayout::FormatNumber(
                state->candidate.boxWhiskerMultiplier,2).c_str(),
            WS_BORDER|WS_TABSTOP,IdWhiskerMultiplier);
        (void)Standalone::ParametricControls::AttachDraggableNumericEdit(
            state->whiskerMultiplier,{0.0,20.0,0.1,1.5,2});
        Add(window,L"STATIC",zh?L"主題預設可在「樣式」對話框調整；此頁只保留共用版面參數。":
            L"Theme presets remain available in the Style dialog; this page contains shared layout parameters.",
            SS_LEFT,9422);
        state->status=Add(window,L"STATIC",L"",SS_LEFT,IdStatus);
        Add(window,L"BUTTON",zh?L"確定":L"OK",BS_DEFPUSHBUTTON|WS_TABSTOP,IdOk);
        Add(window,L"BUTTON",GetString(UIStringKey::Cancel).data(),WS_TABSTOP,IdCancel);
        const BOOL enabled=state->presentation.IsReady()&&!state->presentation.series.empty();
        for(HWND control:{state->series,state->stroke,state->fill,state->width,
            state->strokePattern,state->opacity,state->marker,state->markerSize,
            state->visible})EnableWindow(control,enabled);
        const BOOL boxPlot=state->candidate.chartType==static_cast<int>(ChartType::BoxPlot);
        EnableWindow(GetDlgItem(window,9405),boxPlot);
        EnableWindow(state->whiskerMultiplier,boxPlot);
        if(enabled)LoadSeries(*state);LayoutPage(window,*state);return 0;
    }
    case WM_SIZE:
        if(state)LayoutPage(window,*state);
        return 0;
    case WM_NOTIFY:
        if(state&&reinterpret_cast<NMHDR*>(lParam)->hwndFrom==state->tabs&&
            reinterpret_cast<NMHDR*>(lParam)->code==TCN_SELCHANGE)
        {LayoutPage(window,*state);return 0;}
    case WM_COMMAND:
        if(!state)break;
        if(LOWORD(wParam)==IdSeries&&HIWORD(wParam)==CBN_SELCHANGE){LoadSeries(*state);return 0;}
        if(LOWORD(wParam)==IdStrokeColor&&HIWORD(wParam)==BN_CLICKED){ChooseColor(window,*state,false);return 0;}
        if(LOWORD(wParam)==IdFillColor&&HIWORD(wParam)==BN_CLICKED){ChooseColor(window,*state,true);return 0;}
        if(LOWORD(wParam)==IdTitleColor&&HIWORD(wParam)==BN_CLICKED){ChooseHeadingColor(window,*state,false);return 0;}
        if(LOWORD(wParam)==IdSubtitleColor&&HIWORD(wParam)==BN_CLICKED){ChooseHeadingColor(window,*state,true);return 0;}
        if(LOWORD(wParam)==IdOk&&HIWORD(wParam)==BN_CLICKED){state->done=true;DestroyWindow(window);return 0;}
        if(LOWORD(wParam)==IdCancel&&HIWORD(wParam)==BN_CLICKED){if(state->callback)state->callback(state->initial,state->context);state->done=true;DestroyWindow(window);return 0;}
        if((HIWORD(wParam)==EN_CHANGE||HIWORD(wParam)==CBN_SELCHANGE||
            HIWORD(wParam)==BN_CLICKED)&&LOWORD(wParam)>=IdTitle&&
            LOWORD(wParam)<=IdWhiskerMultiplier){Publish(*state);return 0;}
        break;
    case WM_CLOSE:if(state){if(state->callback)state->callback(state->initial,state->context);state->done=true;}DestroyWindow(window);return 0;
    case WM_ERASEBKGND:{RECT r{};GetClientRect(window,&r);HBRUSH brush=CreateSolidBrush(
        Workflow::WorkspaceUI::Current::Panel);FillRect(reinterpret_cast<HDC>(wParam),&r,brush);DeleteObject(brush);return 1;}
    case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:SetTextColor(reinterpret_cast<HDC>(wParam),
        Workflow::WorkspaceUI::Current::Text);SetBkColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Panel);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Panel);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:SetTextColor(reinterpret_cast<HDC>(wParam),
        Workflow::WorkspaceUI::Current::Text);SetBkColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Input);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Input);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    return DefWindowProcW(window,message,wParam,lParam);
}
}

void ShowStandalonePresentationDialog(HWND owner,const EditorState& initial,
    const DataModel::ResolvedChartPresentation* presentation,
    StandalonePresentationCandidateCallback callback,void* context)
{
    WNDCLASSW type{};type.lpfnWndProc=Procedure;type.hInstance=GetModuleHandleW(nullptr);
    type.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));type.lpszClassName=kClassName;
    RegisterClassW(&type);Session state;state.initial=state.candidate=initial;
    if(presentation)state.presentation=*presentation;state.callback=callback;state.context=context;
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    const UINT dpi=GetDpiForWindow(owner);int width=MulDiv(620,dpi?dpi:96,96),
        height=MulDiv(560,dpi?dpi:96,96);MONITORINFO monitor{sizeof(monitor)};
    if(GetMonitorInfoW(MonitorFromWindow(owner,MONITOR_DEFAULTTONEAREST),&monitor))
    {width=(std::min)(width,static_cast<int>(monitor.rcWork.right-monitor.rcWork.left)-24);
     height=(std::min)(height,static_cast<int>(monitor.rcWork.bottom-monitor.rcWork.top)-24);}
    HWND window=CreateWindowExW(WS_EX_TOOLWINDOW,kClassName,
        zh?L"標題、圖例與數列樣式":L"Titles, Legend & Series",
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_THICKFRAME,CW_USEDEFAULT,CW_USEDEFAULT,
        width,height,owner,nullptr,GetModuleHandleW(nullptr),&state);if(!window)return;
    EnableWindow(owner,FALSE);ShowWindow(window,SW_SHOW);MSG message{};
    while(!state.done&&GetMessageW(&message,nullptr,0,0)>0)
        if(!IsDialogMessageW(window,&message)){TranslateMessage(&message);DispatchMessageW(&message);}
    EnableWindow(owner,TRUE);SetForegroundWindow(owner);
}
