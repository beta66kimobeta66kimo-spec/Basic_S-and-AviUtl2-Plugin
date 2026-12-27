#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/StandaloneChartGallery.h"
#include "Standalone/StandaloneChartGalleryLayout.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <string>
#include <vector>
#include <commctrl.h>
#include <windowsx.h>

namespace Standalone
{
namespace
{
using namespace Workflow::WorkspaceUI;
using Workflow::WorkspaceUI::Current::Background;
using Workflow::WorkspaceUI::Current::Panel;
using Workflow::WorkspaceUI::Current::Input;
using Workflow::WorkspaceUI::Current::Header;
using Workflow::WorkspaceUI::Current::Border;
using Workflow::WorkspaceUI::Current::Text;
using Workflow::WorkspaceUI::Current::SecondaryText;
using Workflow::WorkspaceUI::Current::DisabledText;
using Workflow::WorkspaceUI::Current::Accent;
using Workflow::WorkspaceUI::Current::Error;
using Workflow::WorkspaceUI::Current::ControlBackground;
using Workflow::WorkspaceUI::Current::ControlBorder;
using Workflow::WorkspaceUI::Current::Hover;
using Workflow::WorkspaceUI::Current::Pressed;
using Workflow::WorkspaceUI::Current::Selected;
using Workflow::WorkspaceUI::Current::Focus;
using Workflow::WorkspaceUI::Current::OnAccent;
using Workflow::WorkspaceUI::Current::Canvas;
using Workflow::WorkspaceUI::Current::Success;
using Workflow::WorkspaceUI::Current::Warning;
using Standalone::ChartGalleryLayout::CalculateGridMetrics;
using Standalone::ChartGalleryLayout::ViewportCardRectangle;
using Standalone::ChartGalleryLayout::ViewportContentHeight;
using Standalone::ChartGalleryLayout::CalculateBodyMetrics;
using Standalone::ChartGalleryLayout::CalculateDetailMetrics;
constexpr wchar_t kClassName[] = L"BasicS.ChartGallery";
constexpr wchar_t kGridClassName[] = L"BasicS.ChartGalleryGrid";
constexpr wchar_t kCategoryClassName[] = L"BasicS.ChartGalleryCategories";
constexpr wchar_t kDetailsClassName[] = L"BasicS.ChartGalleryDetails";
enum : int { IdSearch=9101,IdCategory,IdGrid,IdDetails,IdOk=IDOK,
    IdCancel=IDCANCEL };

struct State
{
    ChartGallerySelection opening,selected;
    const DataModel::TypedDataset* dataset{};
    const DataModel::DatasetChartMapping* mapping{};
    bool chinese=false,accepted=false;
    HWND search{},category{},grid{},details{},ok{},cancel{},related{};
    GalleryRoute* route{};
    HFONT titleFont{},headingFont{},bodyFont{},secondaryFont{};
    std::vector<const ChartGallery::Descriptor*> filtered;
    int selectedIndex=-1,focusedIndex=-1,hoverIndex=-1,gridScroll=0;
    int categoryIndex=0,categoryFocus=0,categoryHover=-1,categoryScroll=0;
    int detailsScroll=0,detailsContentHeight=0;
};

int Scale(HWND window,int value)
{const UINT dpi=GetDpiForWindow(window);return MulDiv(value,dpi?dpi:96,96);}
const wchar_t* T(bool zh,const wchar_t* en,const wchar_t* chinese)
{return zh?chinese:en;}
std::wstring WindowText(HWND window)
{const int n=GetWindowTextLengthW(window);std::wstring result(
    static_cast<std::size_t>((std::max)(n,0))+1,L'\0');GetWindowTextW(
    window,result.data(),n+1);result.resize(n);return result;}
void Fill(HDC dc,const RECT& rectangle,COLORREF color)
{HBRUSH brush=CreateSolidBrush(color);FillRect(dc,&rectangle,brush);DeleteObject(brush);}
std::optional<ChartGallery::Category> SelectedCategory(const State& state)
{const int index=state.categoryIndex;
 if(index<=0)return std::nullopt;return static_cast<ChartGallery::Category>(
    1u<<static_cast<unsigned>(index-1));}

std::wstring CategorySummary(const ChartGallery::Descriptor& descriptor,bool zh)
{
    std::wstring result;constexpr std::array categories{
        ChartGallery::Category::Comparison,ChartGallery::Category::Trend,
        ChartGallery::Category::Distribution,ChartGallery::Category::Relationship,
        ChartGallery::Category::Composition,ChartGallery::Category::StatisticalAnalysis,
        ChartGallery::Category::Specialized};
    for(const auto category:categories)if((descriptor.categories&
        ChartGallery::Mask(category))!=0){if(!result.empty())result+=L"  |  ";
        result+=ChartGallery::CategoryName(category,zh);}return result;
}

std::wstring RoleName(ChartGallery::DataRole role,bool zh)
{
    using Role=ChartGallery::DataRole;switch(role)
    {
    case Role::NumericObservation:return T(zh,L"Numeric observation",L"數值觀測欄");
    case Role::IndependentVariable:return T(zh,L"Independent variable",L"自變數欄");
    case Role::Category:return T(zh,L"Category",L"類別欄");
    case Role::Group:return T(zh,L"Group",L"分組欄");
    case Role::Matrix:return T(zh,L"Matrix",L"矩陣");
    }return {};
}
std::wstring RoleSummary(std::span<const ChartGallery::DataRole> roles,bool zh)
{std::wstring value;for(const auto role:roles){if(!value.empty())value+=L", ";
 value+=RoleName(role,zh);}return value.empty()?T(zh,L"None",L"無"):value;}

std::wstring CompatibilityText(const ChartGallery::Compatibility& value,bool zh)
{
    if(value.source==ChartGallery::CompatibilitySource::Legacy)
        return T(zh,L"Source: Legacy. No TypedDataset is connected; legacy values remain available, but Dataset mapping was not validated.",
            L"資料來源：Legacy。目前未連接 TypedDataset；仍可使用舊版數值，但尚未驗證 Dataset 對應。");
    std::wstring result=T(zh,L"Source: TypedDataset. ",L"資料來源：TypedDataset。");
    switch(value.status)
    {
    case ChartGallery::CompatibilityStatus::Compatible:
        result+=T(zh,L"Compatible with the current Dataset and mapping.",L"與目前 Dataset 及對應設定相容。");break;
    case ChartGallery::CompatibilityStatus::CompatibleWithWarnings:
        if(!value.mappingValid)result+=T(zh,L"Complete a compatible mapping in Dataset Chart Settings.",
            L"請在「Dataset 圖表設定」完成相容的欄位對應。");
        else if(value.usableObservationCount<5)result+=T(zh,L"Compatible, but the selected sample is very small.",L"可使用，但目前樣本數很少。");
        else result+=T(zh,L"Compatible; missing or non-finite observations will be excluded.",L"可使用；缺失或非有限數值的觀測將被排除。");break;
    case ChartGallery::CompatibilityStatus::Incompatible:
        result+=T(zh,L"Incompatible with the current Dataset or mapping.",L"與目前 Dataset 或欄位對應不相容。");break;
    }
    if(value.usableObservationCount||value.excludedObservationCount)
        result+=std::wstring(L"\r\n")+T(zh,L"Usable / excluded: ",L"可用 / 排除：")+
            std::to_wstring(value.usableObservationCount)+L" / "+
            std::to_wstring(value.excludedObservationCount);
    return result;
}

void UpdateDetails(State& state)
{
    if(state.selectedIndex<0||static_cast<std::size_t>(state.selectedIndex)>=state.filtered.size())
    {EnableWindow(state.ok,FALSE);state.detailsScroll=0;InvalidateRect(state.details,nullptr,TRUE);return;}
    const auto& d=*state.filtered[static_cast<std::size_t>(state.selectedIndex)];
    const auto compatibility=ChartGallery::InspectCompatibility(d,state.dataset,state.mapping);
    state.selected={d.type,d.subtype};EnableWindow(state.ok,compatibility.status!=
        ChartGallery::CompatibilityStatus::Incompatible);
    state.detailsScroll=0;InvalidateRect(state.details,nullptr,TRUE);
}

const ChartGallery::Descriptor* SelectedDescriptor(const State& state)
{
    if(state.selectedIndex<0||static_cast<std::size_t>(state.selectedIndex)>=state.filtered.size())return nullptr;
    return state.filtered[static_cast<std::size_t>(state.selectedIndex)];
}

std::array<std::wstring,7> DetailText(const State& state)
{
    const auto* d=SelectedDescriptor(state);if(!d)return {
        std::wstring(T(state.chinese,L"No matching chart",L"沒有符合的圖表")),L"",L"",L"",L"",L"",L""};
    const auto compatibility=ChartGallery::InspectCompatibility(*d,state.dataset,state.mapping);
    const wchar_t* status=compatibility.status==ChartGallery::CompatibilityStatus::Compatible?
        T(state.chinese,L"Compatible",L"相容"):compatibility.status==
        ChartGallery::CompatibilityStatus::CompatibleWithWarnings?
        T(state.chinese,L"Warning",L"警告"):T(state.chinese,L"Incompatible",L"不相容");
    const std::wstring title=state.chinese?std::wstring(d->traditionalChineseName):std::wstring(d->englishName);
    const std::wstring alternate=state.chinese&&d->traditionalChineseName!=d->englishName?
        std::wstring(d->englishName):L"";
    const std::wstring requirements=std::wstring(T(state.chinese,L"Required: ",L"必要："))+
        RoleSummary(d->requiredRoles,state.chinese)+L"\r\n"+
        T(state.chinese,L"Optional: ",L"選用：")+RoleSummary(d->optionalRoles,state.chinese);
    return {title,CategorySummary(*d,state.chinese)+(alternate.empty()?L"":L"  ·  "+alternate),
        std::wstring(state.chinese?d->traditionalChineseDescription:d->englishDescription),requirements,
        std::wstring(status)+L"\r\n"+CompatibilityText(compatibility,state.chinese),
        std::wstring(d->statistic),std::wstring(d->limitation)};
}

void UpdateGridScroll(State& state)
{
    if(!state.grid)return;RECT c{};GetClientRect(state.grid,&c);
    const int clientWidth=static_cast<int>(c.right),clientHeight=static_cast<int>(c.bottom);
    const auto metrics=CalculateGridMetrics((std::max)(1,clientWidth-Scale(state.grid,20)),
        state.filtered.size(),static_cast<int>(GetDpiForWindow(state.grid)));
    const int inset=Scale(state.grid,8);
    const int contentHeight=ViewportContentHeight(metrics,inset);
    const int maximum=(std::max)(0,contentHeight-clientHeight);
    state.gridScroll=(std::clamp)(state.gridScroll,0,maximum);
    SCROLLINFO info{sizeof(info),SIF_RANGE|SIF_PAGE|SIF_POS,0,
        (std::max)(0,contentHeight-1),static_cast<UINT>((std::max)(0,clientHeight)),
        state.gridScroll,0};SetScrollInfo(state.grid,SB_VERT,&info,TRUE);
}

void Refresh(State& state)
{
    state.filtered=ChartGallery::Filter(WindowText(state.search),SelectedCategory(state),state.chinese);
    state.selectedIndex=-1;for(std::size_t i=0;i<state.filtered.size();++i)
        if(state.filtered[i]->type==state.selected.type&&state.filtered[i]->subtype==state.selected.subtype)
            state.selectedIndex=static_cast<int>(i);
    if(state.selectedIndex<0&&!state.filtered.empty())state.selectedIndex=0;
    state.focusedIndex=state.selectedIndex;state.gridScroll=0;UpdateGridScroll(state);
    InvalidateRect(state.grid,nullptr,TRUE);UpdateDetails(state);
}

void DrawThumbnail(HDC dc,RECT b,ChartGallery::ThumbnailKind kind)
{
    const RECT clip=b;const int saved=SaveDC(dc);
    IntersectClipRect(dc,clip.left,clip.top,clip.right,clip.bottom);
    const int outerWidth=b.right-b.left,outerHeight=b.bottom-b.top;
    b.left+=outerWidth/10;b.right-=outerWidth/10;
    b.top+=outerHeight/12;b.bottom-=outerHeight/12;
    // All primitive geometry is relative to the inset drawing rectangle.
    // The previous implementation retained the pre-inset width/height and
    // could project later cards outside their thumbnail/card bounds.
    const int w=(std::max)(1,static_cast<int>(b.right-b.left));
    const int h=(std::max)(1,static_cast<int>(b.bottom-b.top));
    HPEN accent=CreatePen(PS_SOLID,(std::max)(1,w/65),Accent),secondary=CreatePen(PS_SOLID,1,SecondaryText);
    HGDIOBJ oldPen=SelectObject(dc,accent),oldBrush=SelectObject(dc,GetStockObject(NULL_BRUSH));
    const auto point=[&](int x,int y,int radius=3){Ellipse(dc,x-radius,y-radius,x+radius+1,y+radius+1);};
    switch(kind)
    {
    case ChartGallery::ThumbnailKind::Bar:
        for(int i=0;i<4;++i){RECT r{b.left+i*w/6,b.bottom-(i%3+2)*h/7,b.left+i*w/6+w/9,b.bottom};Fill(dc,r,Accent);}break;
    case ChartGallery::ThumbnailKind::Line:
        MoveToEx(dc,b.left,b.bottom-h/5,nullptr);LineTo(dc,b.left+w/4,b.top+h/2);LineTo(dc,b.left+w/2,b.top+2*h/3);LineTo(dc,b.right,b.top+h/5);break;
    case ChartGallery::ThumbnailKind::Scatter:
        for(int i=0;i<6;++i)point(b.left+(i+1)*w/8,b.bottom-(i%3+1)*h/5);break;
    case ChartGallery::ThumbnailKind::Pie:
        Ellipse(dc,b.left+w/5,b.top,b.right-w/5,b.bottom);MoveToEx(dc,b.left+w/2,b.top+h/2,nullptr);LineTo(dc,b.left+w/2,b.top);MoveToEx(dc,b.left+w/2,b.top+h/2,nullptr);LineTo(dc,b.right-w/5,b.top+h/2);break;
    case ChartGallery::ThumbnailKind::Rose:
        for(int i=0;i<8;++i){const double a=i*3.141592653589793/4.0;const int radius=(i%3+2)*(std::min)(w,h)/10;MoveToEx(dc,b.left+w/2,b.top+h/2,nullptr);LineTo(dc,b.left+w/2+static_cast<int>(std::cos(a)*radius),b.top+h/2+static_cast<int>(std::sin(a)*radius));}break;
    case ChartGallery::ThumbnailKind::BoxPlot:
        Rectangle(dc,b.left+w/4,b.top+h/4,b.right-w/4,b.bottom-h/4);MoveToEx(dc,b.left+w/2,b.top+h/4,nullptr);LineTo(dc,b.left+w/2,b.bottom-h/4);MoveToEx(dc,b.left,b.top+h/2,nullptr);LineTo(dc,b.left+w/4,b.top+h/2);MoveToEx(dc,b.right-w/4,b.top+h/2,nullptr);LineTo(dc,b.right,b.top+h/2);point(b.right-w/10,b.top+h/2,2);break;
    case ChartGallery::ThumbnailKind::Heatmap:
    case ChartGallery::ThumbnailKind::CorrelationMatrix:
        for(int row=0;row<4;++row)for(int col=0;col<4;++col){RECT r{b.left+col*w/5,b.top+row*h/5,b.left+col*w/5+w/7,b.top+row*h/5+h/7};Fill(dc,r,(row==col||((row+col)&1))?Accent:Selected);}break;
    case ChartGallery::ThumbnailKind::Distribution:
        {POINT p[21]{};for(int i=0;i<21;++i){const double x=(i-10)/3.3;p[i]={b.left+i*w/20,b.bottom-static_cast<int>(std::exp(-x*x/2)*h*.8)};}Polyline(dc,p,21);}break;
    case ChartGallery::ThumbnailKind::Area:
    case ChartGallery::ThumbnailKind::StackedArea:
        {POINT p[]{{b.left,b.bottom},{b.left,b.bottom-h/5},{b.left+w/3,b.top+h/3},{b.left+2*w/3,b.top+2*h/5},{b.right,b.top+h/5},{b.right,b.bottom}};HBRUSH brush=CreateSolidBrush(Selected);SelectObject(dc,brush);Polygon(dc,p,6);SelectObject(dc,oldBrush);DeleteObject(brush);if(kind==ChartGallery::ThumbnailKind::StackedArea){SelectObject(dc,secondary);MoveToEx(dc,b.left,b.bottom-h/3,nullptr);LineTo(dc,b.left+w/3,b.top+h/2);LineTo(dc,b.right,b.top+2*h/5);SelectObject(dc,accent);}}break;
    case ChartGallery::ThumbnailKind::Violin:
        {POINT p[]{{b.left+w/2,b.top},{b.left+w/3,b.top+h/5},{b.left+w/5,b.top+h/2},{b.left+w/3,b.bottom-h/5},{b.left+w/2,b.bottom},{b.left+2*w/3,b.bottom-h/5},{b.right-w/5,b.top+h/2},{b.left+2*w/3,b.top+h/5}};Polygon(dc,p,8);}break;
    case ChartGallery::ThumbnailKind::Residual:
        SelectObject(dc,secondary);MoveToEx(dc,b.left,b.top+h/2,nullptr);LineTo(dc,b.right,b.top+h/2);SelectObject(dc,accent);for(int i=0;i<7;++i)point(b.left+(i+1)*w/9,b.top+h/2+((i%3)-1)*h/5,2);break;
    case ChartGallery::ThumbnailKind::ErrorBar:
        for(int i=0;i<4;++i){const int x=b.left+(i+1)*w/5,y=b.top+(i%3+2)*h/6;MoveToEx(dc,x,y-h/6,nullptr);LineTo(dc,x,y+h/6);MoveToEx(dc,x-w/18,y-h/6,nullptr);LineTo(dc,x+w/18,y-h/6);MoveToEx(dc,x-w/18,y+h/6,nullptr);LineTo(dc,x+w/18,y+h/6);point(x,y,2);}break;
    }
    SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(accent);DeleteObject(secondary);
    RestoreDC(dc,saved);
}

void DrawCard(HDC dc,State& state,std::size_t index,RECT r)
{
    const int saved=SaveDC(dc);IntersectClipRect(dc,r.left,r.top,r.right,r.bottom);
    const bool selected=static_cast<int>(index)==state.selectedIndex,hovered=static_cast<int>(index)==state.hoverIndex,
        focused=static_cast<int>(index)==state.focusedIndex&&GetFocus()==state.grid;
    Fill(dc,r,selected?Selected:(hovered?Hover:ControlBackground));HPEN border=CreatePen(PS_SOLID,selected?2:1,selected?Accent:Border);
    HGDIOBJ oldPen=SelectObject(dc,border),oldBrush=SelectObject(dc,GetStockObject(NULL_BRUSH));Rectangle(dc,r.left,r.top,r.right,r.bottom);SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(border);
    const int padding=Scale(state.grid,10);const auto logical=
        ChartGalleryLayout::ThumbnailRectangle({r.left,r.top,r.right-r.left,
            r.bottom-r.top},static_cast<int>(GetDpiForWindow(state.grid)));
    RECT thumb{logical.x,logical.y,logical.Right(),logical.Bottom()};
    DrawThumbnail(dc,thumb,ChartGallery::ThumbnailFor(*state.filtered[index]));
    SetBkMode(dc,TRANSPARENT);SelectObject(dc,state.headingFont);SetTextColor(dc,Text);RECT name{r.left+padding,thumb.bottom+Scale(state.grid,3),r.right-padding,thumb.bottom+Scale(state.grid,25)};const auto title=state.chinese?state.filtered[index]->traditionalChineseName:state.filtered[index]->englishName;
    DrawTextW(dc,title.data(),static_cast<int>(title.size()),&name,DT_CENTER|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    SelectObject(dc,state.secondaryFont);SetTextColor(dc,SecondaryText);RECT category{name.left,name.bottom,name.right,r.bottom-Scale(state.grid,6)};const auto summary=CategorySummary(*state.filtered[index],state.chinese);DrawTextW(dc,summary.c_str(),-1,&category,DT_CENTER|DT_WORDBREAK|DT_END_ELLIPSIS);
    if(focused){RECT focus=r;InflateRect(&focus,-4,-4);DrawFocusRect(dc,&focus);}
    RestoreDC(dc,saved);
}

int HitTestGrid(State& state,POINT point)
{
    RECT c{};GetClientRect(state.grid,&c);const int inset=Scale(state.grid,8);const auto metrics=CalculateGridMetrics((std::max)(1,static_cast<int>(c.right)-Scale(state.grid,20)),state.filtered.size(),static_cast<int>(GetDpiForWindow(state.grid)));
    for(std::size_t i=0;i<state.filtered.size();++i){const auto r=ViewportCardRectangle(metrics,i,state.gridScroll,inset);RECT native{r.x,r.y,r.Right(),r.Bottom()};if(PtInRect(&native,point))return static_cast<int>(i);}return -1;
}
void EnsureVisible(State& state)
{
    if(state.focusedIndex<0)return;RECT c{};GetClientRect(state.grid,&c);const int inset=Scale(state.grid,8);const auto metrics=CalculateGridMetrics((std::max)(1,static_cast<int>(c.right)-Scale(state.grid,20)),state.filtered.size(),static_cast<int>(GetDpiForWindow(state.grid)));const auto r=ViewportCardRectangle(metrics,static_cast<std::size_t>(state.focusedIndex),state.gridScroll,inset);
    const int bottom=static_cast<int>(c.bottom)-inset;if(r.y<inset)state.gridScroll+=r.y-inset;else if(r.Bottom()>bottom)state.gridScroll+=r.Bottom()-bottom;UpdateGridScroll(state);
}
void SelectIndex(State& state,int index)
{if(index<0||static_cast<std::size_t>(index)>=state.filtered.size())return;state.selectedIndex=state.focusedIndex=index;EnsureVisible(state);InvalidateRect(state.grid,nullptr,FALSE);UpdateDetails(state);}
void Close(HWND window,State& state,bool accepted)
{state.accepted=accepted;DestroyWindow(window);}

constexpr std::array kCategories{ChartGallery::Category::Comparison,
    ChartGallery::Category::Trend,ChartGallery::Category::Distribution,
    ChartGallery::Category::Relationship,ChartGallery::Category::Composition,
    ChartGallery::Category::StatisticalAnalysis,ChartGallery::Category::Specialized};

std::wstring CategoryLabel(const State& state,int index)
{
    return index==0?std::wstring(T(state.chinese,L"All",L"全部")):
        ChartGallery::CategoryName(kCategories[static_cast<std::size_t>(index-1)],state.chinese);
}

std::vector<RECT> CategoryRectangles(HWND window,const State& state,HDC dc)
{
    std::vector<RECT> result;const int gap=Scale(window,6),padding=Scale(window,15),height=Scale(window,30);
    int x=Scale(window,6)-state.categoryScroll;
    for(int index=0;index<=static_cast<int>(kCategories.size());++index)
    {
        const auto text=CategoryLabel(state,index);SIZE measured{};GetTextExtentPoint32W(dc,text.c_str(),static_cast<int>(text.size()),&measured);
        const int width=(std::max)(Scale(window,58),static_cast<int>(measured.cx)+padding*2);
        result.push_back({x,Scale(window,3),x+width,Scale(window,3)+height});x+=width+gap;
    }
    return result;
}

void ClampCategoryScroll(HWND window,State& state,bool revealFocus)
{
    RECT client{};GetClientRect(window,&client);HDC dc=GetDC(window);auto rectangles=CategoryRectangles(window,state,dc);ReleaseDC(window,dc);if(rectangles.empty())return;const int clientWidth=static_cast<int>(client.right),contentRight=static_cast<int>(rectangles.back().right)+state.categoryScroll+Scale(window,6);const int maximum=(std::max)(0,contentRight-clientWidth);state.categoryScroll=(std::clamp)(state.categoryScroll,0,maximum);if(revealFocus&&state.categoryFocus>=0&&static_cast<std::size_t>(state.categoryFocus)<rectangles.size()){dc=GetDC(window);rectangles=CategoryRectangles(window,state,dc);ReleaseDC(window,dc);const RECT focused=rectangles[static_cast<std::size_t>(state.categoryFocus)];if(focused.left<0)state.categoryScroll=(std::max)(0,state.categoryScroll+static_cast<int>(focused.left)-Scale(window,4));else if(focused.right>clientWidth)state.categoryScroll=(std::min)(maximum,state.categoryScroll+static_cast<int>(focused.right)-clientWidth+Scale(window,4));}
}

void ActivateCategory(State& state,int index)
{
    state.categoryIndex=state.categoryFocus=(std::clamp)(index,0,static_cast<int>(kCategories.size()));
    Refresh(state);InvalidateRect(state.category,nullptr,TRUE);
}

LRESULT CALLBACK CategoryProcedure(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(window,GWLP_USERDATA));switch(message)
    {
    case WM_NCCREATE:SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams));return TRUE;
    case WM_GETDLGCODE:return DLGC_WANTARROWS|DLGC_WANTCHARS;
    case WM_SETFOCUS:case WM_KILLFOCUS:InvalidateRect(window,nullptr,FALSE);return 0;
    case WM_MOUSEMOVE:if(state){HDC dc=GetDC(window);const auto rectangles=CategoryRectangles(window,*state,dc);ReleaseDC(window,dc);POINT p{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};int hit=-1;for(std::size_t i=0;i<rectangles.size();++i)if(PtInRect(&rectangles[i],p)){hit=static_cast<int>(i);break;}if(hit!=state->categoryHover){state->categoryHover=hit;InvalidateRect(window,nullptr,FALSE);}TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,window,0};TrackMouseEvent(&track);}return 0;
    case WM_MOUSELEAVE:if(state){state->categoryHover=-1;InvalidateRect(window,nullptr,FALSE);}return 0;
    case WM_LBUTTONDOWN:if(state){SetFocus(window);HDC dc=GetDC(window);const auto rectangles=CategoryRectangles(window,*state,dc);ReleaseDC(window,dc);POINT p{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};for(std::size_t i=0;i<rectangles.size();++i)if(PtInRect(&rectangles[i],p)){ActivateCategory(*state,static_cast<int>(i));break;}}return 0;
    case WM_SIZE:if(state){ClampCategoryScroll(window,*state,false);InvalidateRect(window,nullptr,TRUE);}return 0;
    case WM_MOUSEWHEEL:if(state){state->categoryScroll-=GET_WHEEL_DELTA_WPARAM(wParam)/WHEEL_DELTA*Scale(window,72);ClampCategoryScroll(window,*state,false);InvalidateRect(window,nullptr,TRUE);}return 0;
    case WM_KEYDOWN:if(state){int next=state->categoryFocus;if(wParam==VK_LEFT)--next;else if(wParam==VK_RIGHT)++next;else if(wParam==VK_HOME)next=0;else if(wParam==VK_END)next=static_cast<int>(kCategories.size());else if(wParam==VK_RETURN||wParam==VK_SPACE){ActivateCategory(*state,next);return 0;}else break;state->categoryFocus=(std::clamp)(next,0,static_cast<int>(kCategories.size()));ClampCategoryScroll(window,*state,true);InvalidateRect(window,nullptr,FALSE);return 0;}break;
    case WM_PAINT:if(state){PAINTSTRUCT paint{};HDC dc=BeginPaint(window,&paint);RECT client{};GetClientRect(window,&client);Fill(dc,client,Background);SetBkMode(dc,TRANSPARENT);SelectObject(dc,state->bodyFont);const auto rectangles=CategoryRectangles(window,*state,dc);for(std::size_t i=0;i<rectangles.size();++i){RECT chip=rectangles[i];const bool selected=static_cast<int>(i)==state->categoryIndex,hover=static_cast<int>(i)==state->categoryHover,focus=static_cast<int>(i)==state->categoryFocus&&GetFocus()==window;Fill(dc,chip,selected?Selected:(hover?Hover:ControlBackground));HPEN pen=CreatePen(PS_SOLID,selected?2:1,selected?Accent:Border);HGDIOBJ oldPen=SelectObject(dc,pen),oldBrush=SelectObject(dc,GetStockObject(NULL_BRUSH));Rectangle(dc,chip.left,chip.top,chip.right,chip.bottom);SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(pen);SetTextColor(dc,selected?Text:SecondaryText);const auto label=CategoryLabel(*state,static_cast<int>(i));DrawTextW(dc,label.c_str(),-1,&chip,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);if(focus){RECT fr=chip;InflateRect(&fr,-4,-4);DrawFocusRect(dc,&fr);}}EndPaint(window,&paint);return 0;}break;
    }return DefWindowProcW(window,message,wParam,lParam);
}

int MeasureWrapped(HDC dc,HFONT font,const std::wstring& text,int width)
{
    if(text.empty())return 0;HGDIOBJ old=SelectObject(dc,font);RECT bounds{0,0,(std::max)(1,width),0};DrawTextW(dc,text.c_str(),-1,&bounds,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);SelectObject(dc,old);return bounds.bottom-bounds.top;
}

void UpdateDetailsScroll(State& state)
{
    if(!state.details)return;RECT client{};GetClientRect(state.details,&client);const int clientHeight=static_cast<int>(client.bottom),maximum=(std::max)(0,state.detailsContentHeight-clientHeight);state.detailsScroll=(std::clamp)(state.detailsScroll,0,maximum);SCROLLINFO info{sizeof(info),SIF_RANGE|SIF_PAGE|SIF_POS,0,(std::max)(0,state.detailsContentHeight-1),static_cast<UINT>((std::max)(0,clientHeight)),state.detailsScroll,0};SetScrollInfo(state.details,SB_VERT,&info,TRUE);
}

LRESULT CALLBACK DetailsProcedure(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(window,GWLP_USERDATA));switch(message)
    {
    case WM_NCCREATE:SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams));return TRUE;
    case WM_SIZE:if(state){UpdateDetailsScroll(*state);InvalidateRect(window,nullptr,TRUE);}return 0;
    case WM_MOUSEWHEEL:if(state){state->detailsScroll-=GET_WHEEL_DELTA_WPARAM(wParam)/WHEEL_DELTA*Scale(window,64);UpdateDetailsScroll(*state);InvalidateRect(window,nullptr,TRUE);}return 0;
    case WM_VSCROLL:if(state){SCROLLINFO info{sizeof(info),SIF_ALL};GetScrollInfo(window,SB_VERT,&info);int p=state->detailsScroll;switch(LOWORD(wParam)){case SB_LINEUP:p-=Scale(window,28);break;case SB_LINEDOWN:p+=Scale(window,28);break;case SB_PAGEUP:p-=static_cast<int>(info.nPage);break;case SB_PAGEDOWN:p+=static_cast<int>(info.nPage);break;case SB_THUMBTRACK:p=info.nTrackPos;break;}state->detailsScroll=p;UpdateDetailsScroll(*state);InvalidateRect(window,nullptr,TRUE);}return 0;
    case WM_PAINT:if(state){PAINTSTRUCT paint{};HDC dc=BeginPaint(window,&paint);RECT client{};GetClientRect(window,&client);Fill(dc,client,Panel);SetBkMode(dc,TRANSPARENT);const int padding=Scale(window,18),gap=Scale(window,16),width=(std::max)(1,static_cast<int>(client.right)-padding*2-Scale(window,14));const auto text=DetailText(*state);std::array<int,7> heights{};heights[0]=MeasureWrapped(dc,state->titleFont,text[0],width);heights[1]=MeasureWrapped(dc,state->secondaryFont,text[1],width);for(std::size_t i=2;i<text.size();++i)if(!text[i].empty())heights[i]=Scale(window,20)+MeasureWrapped(dc,state->bodyFont,text[i],width);std::array<ChartGalleryLayout::DetailSection,7> sections{};const auto metrics=CalculateDetailMetrics(heights,padding,gap,sections);state->detailsContentHeight=metrics.contentHeight;UpdateDetailsScroll(*state);static constexpr std::array<const wchar_t*,5> english{L"PURPOSE",L"DATA REQUIREMENTS",L"COMPATIBILITY",L"STATISTICAL EXPLANATION",L"LIMITATIONS / WARNINGS"};static constexpr std::array<const wchar_t*,5> chinese{L"用途",L"資料需求",L"相容性",L"統計說明",L"限制 / 警告"};for(std::size_t i=0;i<text.size();++i){if(heights[i]<=0)continue;RECT area{padding,sections[i].y-state->detailsScroll,padding+width,sections[i].y+sections[i].height-state->detailsScroll};if(area.bottom<0||area.top>client.bottom)continue;if(i==0){SelectObject(dc,state->titleFont);SetTextColor(dc,Text);DrawTextW(dc,text[i].c_str(),-1,&area,DT_WORDBREAK|DT_NOPREFIX);}else if(i==1){SelectObject(dc,state->secondaryFont);SetTextColor(dc,SecondaryText);DrawTextW(dc,text[i].c_str(),-1,&area,DT_WORDBREAK|DT_NOPREFIX);}else{RECT heading=area;heading.bottom=heading.top+Scale(window,18);SelectObject(dc,state->headingFont);SetTextColor(dc,i==4?Accent:SecondaryText);const wchar_t* label=state->chinese?chinese[i-2]:english[i-2];DrawTextW(dc,label,-1,&heading,DT_SINGLELINE|DT_NOPREFIX);RECT body=area;body.top=heading.bottom+Scale(window,3);SelectObject(dc,state->bodyFont);SetTextColor(dc,Text);DrawTextW(dc,text[i].c_str(),-1,&body,DT_WORDBREAK|DT_NOPREFIX);}}EndPaint(window,&paint);return 0;}break;
    }return DefWindowProcW(window,message,wParam,lParam);
}

LRESULT CALLBACK GridProcedure(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(window,GWLP_USERDATA));switch(message)
    {
    case WM_NCCREATE:SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams));return TRUE;
    case WM_SIZE:if(state){UpdateGridScroll(*state);InvalidateRect(window,nullptr,TRUE);}return 0;
    case WM_GETDLGCODE:return DLGC_WANTARROWS|DLGC_WANTCHARS;
    case WM_SETFOCUS:case WM_KILLFOCUS:InvalidateRect(window,nullptr,FALSE);return 0;
    case WM_MOUSEMOVE:if(state){POINT p{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};const int hit=HitTestGrid(*state,p);if(hit!=state->hoverIndex){state->hoverIndex=hit;InvalidateRect(window,nullptr,FALSE);}TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,window,0};TrackMouseEvent(&track);}return 0;
    case WM_MOUSELEAVE:if(state){state->hoverIndex=-1;InvalidateRect(window,nullptr,FALSE);}return 0;
    case WM_LBUTTONDOWN:if(state){SetFocus(window);POINT p{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};SelectIndex(*state,HitTestGrid(*state,p));}return 0;
    case WM_LBUTTONDBLCLK:if(state&&state->selectedIndex>=0&&IsWindowEnabled(state->ok))SendMessageW(GetParent(window),WM_COMMAND,MAKEWPARAM(IDOK,BN_CLICKED),0);return 0;
    case WM_MOUSEWHEEL:if(state){state->gridScroll-=GET_WHEEL_DELTA_WPARAM(wParam)/WHEEL_DELTA*Scale(window,72);UpdateGridScroll(*state);InvalidateRect(window,nullptr,TRUE);}return 0;
    case WM_VSCROLL:if(state){SCROLLINFO info{sizeof(info),SIF_ALL};GetScrollInfo(window,SB_VERT,&info);int p=state->gridScroll;switch(LOWORD(wParam)){case SB_LINEUP:p-=Scale(window,36);break;case SB_LINEDOWN:p+=Scale(window,36);break;case SB_PAGEUP:p-=static_cast<int>(info.nPage);break;case SB_PAGEDOWN:p+=static_cast<int>(info.nPage);break;case SB_THUMBTRACK:p=info.nTrackPos;break;}state->gridScroll=p;UpdateGridScroll(*state);InvalidateRect(window,nullptr,TRUE);}return 0;
    case WM_KEYDOWN:if(state&&!state->filtered.empty()){RECT c{};GetClientRect(window,&c);const auto metrics=CalculateGridMetrics((std::max)(1,static_cast<int>(c.right)-Scale(window,20)),state->filtered.size(),static_cast<int>(GetDpiForWindow(window)));int next=state->focusedIndex<0?0:state->focusedIndex;if(wParam==VK_LEFT)--next;else if(wParam==VK_RIGHT)++next;else if(wParam==VK_UP)next-=metrics.columns;else if(wParam==VK_DOWN)next+=metrics.columns;else if(wParam==VK_HOME)next=0;else if(wParam==VK_END)next=static_cast<int>(state->filtered.size())-1;else if(wParam==VK_RETURN&&IsWindowEnabled(state->ok)){SendMessageW(GetParent(window),WM_COMMAND,MAKEWPARAM(IDOK,BN_CLICKED),0);return 0;}else break;SelectIndex(*state,(std::clamp)(next,0,static_cast<int>(state->filtered.size())-1));return 0;}break;
    case WM_PAINT:if(state){PAINTSTRUCT paint{};HDC dc=BeginPaint(window,&paint);RECT c{};GetClientRect(window,&c);Fill(dc,c,Panel);const int inset=Scale(window,8);const auto metrics=CalculateGridMetrics((std::max)(1,static_cast<int>(c.right)-Scale(window,20)),state->filtered.size(),static_cast<int>(GetDpiForWindow(window)));const int saved=SaveDC(dc);IntersectClipRect(dc,inset,inset,(std::max)(inset,static_cast<int>(c.right)-inset),(std::max)(inset,static_cast<int>(c.bottom)-inset));for(std::size_t i=0;i<state->filtered.size();++i){const auto r=ViewportCardRectangle(metrics,i,state->gridScroll,inset);RECT card{r.x,r.y,r.Right(),r.Bottom()},intersection{};if(IntersectRect(&intersection,&card,&c))DrawCard(dc,*state,i,card);}RestoreDC(dc,saved);EndPaint(window,&paint);return 0;}break;
    }return DefWindowProcW(window,message,wParam,lParam);
}

LRESULT CALLBACK Procedure(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(window,GWLP_USERDATA));switch(message)
    {
    case WM_NCCREATE:SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams));return TRUE;
    case WM_CREATE:
    {
        state=reinterpret_cast<State*>(GetWindowLongPtrW(window,GWLP_USERDATA));if(!state)return -1;
        const auto add=[&](const wchar_t* cls,const wchar_t* text,DWORD style,int id){HWND c=CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|style,0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);Workflow::WorkspaceUI::Native::ApplyControl(c);return c;};
        state->search=add(L"EDIT",L"",WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,IdSearch);
        state->category=CreateWindowExW(0,kCategoryClassName,L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|WS_CLIPSIBLINGS,0,0,0,0,window,reinterpret_cast<HMENU>(IdCategory),GetModuleHandleW(nullptr),state);
        state->grid=CreateWindowExW(0,kGridClassName,L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|WS_VSCROLL|WS_BORDER,0,0,0,0,window,reinterpret_cast<HMENU>(IdGrid),GetModuleHandleW(nullptr),state);
        state->details=CreateWindowExW(0,kDetailsClassName,L"",WS_CHILD|WS_VISIBLE|WS_VSCROLL|WS_BORDER|WS_CLIPSIBLINGS,0,0,0,0,window,reinterpret_cast<HMENU>(IdDetails),GetModuleHandleW(nullptr),state);
        if(state->route)state->related=add(L"BUTTON",T(state->chinese,L"Scientific / 3D…",L"科學圖表／3D…"),WS_TABSTOP,9105);
        state->ok=add(L"BUTTON",T(state->chinese,L"Confirm",L"確認"),BS_DEFPUSHBUTTON|WS_TABSTOP,IdOk);state->cancel=add(L"BUTTON",T(state->chinese,L"Cancel",L"取消"),WS_TABSTOP,IdCancel);
        NONCLIENTMETRICSW ncm{sizeof(ncm)};SystemParametersInfoW(SPI_GETNONCLIENTMETRICS,sizeof(ncm),&ncm,0);LOGFONTW base=ncm.lfMessageFont;base.lfHeight=MulDiv(-11,GetDpiForWindow(window),72);base.lfWeight=FW_NORMAL;state->bodyFont=CreateFontIndirectW(&base);base.lfHeight=MulDiv(-10,GetDpiForWindow(window),72);state->secondaryFont=CreateFontIndirectW(&base);base.lfHeight=MulDiv(-11,GetDpiForWindow(window),72);base.lfWeight=FW_SEMIBOLD;state->headingFont=CreateFontIndirectW(&base);base.lfHeight=MulDiv(-19,GetDpiForWindow(window),72);base.lfWeight=FW_SEMIBOLD;state->titleFont=CreateFontIndirectW(&base);SendMessageW(state->search,WM_SETFONT,reinterpret_cast<WPARAM>(state->bodyFont),TRUE);SendMessageW(state->ok,WM_SETFONT,reinterpret_cast<WPARAM>(state->bodyFont),TRUE);SendMessageW(state->cancel,WM_SETFONT,reinterpret_cast<WPARAM>(state->bodyFont),TRUE);
        SendMessageW(state->search,EM_SETCUEBANNER,TRUE,reinterpret_cast<LPARAM>(T(state->chinese,L"Search charts",L"搜尋圖表")));
        Refresh(*state);return 0;
    }
    case WM_SIZE:if(state){RECT c{};GetClientRect(window,&c);const int cw=static_cast<int>(c.right),ch=static_cast<int>(c.bottom),m=Scale(window,12),gap=Scale(window,10),row=Scale(window,30),categories=Scale(window,36),button=Scale(window,92);const int top=m+row+gap+categories+gap,bottom=ch-m-row-gap;const auto body=CalculateBodyMetrics((std::max)(1,cw-m*2),(std::max)(1,bottom-top),static_cast<int>(GetDpiForWindow(window)));MoveWindow(state->search,m,m,(std::max)(1,cw-m*2),row,TRUE);MoveWindow(state->category,m,m+row+gap,(std::max)(1,cw-m*2),categories,TRUE);MoveWindow(state->grid,m+body.grid.x,top+body.grid.y,body.grid.width,body.grid.height,TRUE);MoveWindow(state->details,m+body.details.x,top+body.details.y,body.details.width,body.details.height,TRUE);const int by=ch-m-row;
        if(state->related)MoveWindow(state->related,m,by,(std::max)(1,(std::min)(Scale(window,175),cw-m*2-button*2-gap*2)),row,TRUE);
        MoveWindow(state->cancel,cw-m-button,by,button,row,TRUE);MoveWindow(state->ok,cw-m-button*2-gap,by,button,row,TRUE);UpdateGridScroll(*state);UpdateDetailsScroll(*state);}return 0;
    case WM_COMMAND:if(!state)break;
        if(LOWORD(wParam)==9105&&state->route&&HIWORD(wParam)==BN_CLICKED){
            auto menu=CreatePopupMenu();if(!menu)return 0;
            AppendMenuW(menu,MF_STRING,1,T(state->chinese,L"Scientific plots and calculations · Data…",L"科學製圖與計算 · 資料工具庫…"));
            AppendMenuW(menu,MF_STRING,2,T(state->chinese,L"3D · Map source columns to XYZ…",L"3D · 對應來源資料的 XYZ 欄位…"));
            AppendMenuW(menu,MF_STRING,3,T(state->chinese,L"Statistical analysis and diagnostics…",L"統計分析與結果診斷…"));
            RECT r{};GetWindowRect(state->related,&r);
            int choice=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_BOTTOMALIGN,r.left,r.top,0,window,nullptr);
            DestroyMenu(menu);
            if(choice){*state->route=GalleryRoute(choice);Close(window,*state,false);}
            return 0;
        }
        if(LOWORD(wParam)==IdSearch&&HIWORD(wParam)==EN_CHANGE){Refresh(*state);return 0;}if(LOWORD(wParam)==IdOk&&HIWORD(wParam)==BN_CLICKED){if(IsWindowEnabled(state->ok))Close(window,*state,true);return 0;}if(LOWORD(wParam)==IdCancel&&HIWORD(wParam)==BN_CLICKED){Close(window,*state,false);return 0;}break;
    case WM_CLOSE:if(state){Close(window,*state,false);return 0;}break;
    case WM_DESTROY:if(state){for(HFONT font:{state->titleFont,state->headingFont,state->bodyFont,state->secondaryFont})if(font)DeleteObject(font);state->titleFont=state->headingFont=state->bodyFont=state->secondaryFont=nullptr;}return 0;
    case WM_ERASEBKGND:{RECT r{};GetClientRect(window,&r);Fill(reinterpret_cast<HDC>(wParam),r,Background);return 1;}
    case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:SetTextColor(reinterpret_cast<HDC>(wParam),Text);SetBkColor(reinterpret_cast<HDC>(wParam),Panel);SetDCBrushColor(reinterpret_cast<HDC>(wParam),Panel);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    case WM_CTLCOLOREDIT:SetTextColor(reinterpret_cast<HDC>(wParam),Text);SetBkColor(reinterpret_cast<HDC>(wParam),Input);SetDCBrushColor(reinterpret_cast<HDC>(wParam),Input);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }return DefWindowProcW(window,message,wParam,lParam);
}

bool Register(HINSTANCE instance)
{
    WNDCLASSW existing{};if(!GetClassInfoW(instance,kGridClassName,&existing)){WNDCLASSW grid{};grid.style=CS_DBLCLKS;grid.hInstance=instance;grid.lpfnWndProc=GridProcedure;grid.lpszClassName=kGridClassName;grid.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32649));grid.hbrBackground=reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));if(!RegisterClassW(&grid)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;}
    if(!GetClassInfoW(instance,kCategoryClassName,&existing)){WNDCLASSW category{};category.hInstance=instance;category.lpfnWndProc=CategoryProcedure;category.lpszClassName=kCategoryClassName;category.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32649));category.hbrBackground=reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));if(!RegisterClassW(&category)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;}
    if(!GetClassInfoW(instance,kDetailsClassName,&existing)){WNDCLASSW details{};details.hInstance=instance;details.lpfnWndProc=DetailsProcedure;details.lpszClassName=kDetailsClassName;details.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));details.hbrBackground=reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));if(!RegisterClassW(&details)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;}
    if(GetClassInfoW(instance,kClassName,&existing))return true;WNDCLASSW type{};type.hInstance=instance;type.lpfnWndProc=Procedure;type.lpszClassName=kClassName;type.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));type.hbrBackground=reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));return RegisterClassW(&type)!=0||GetLastError()==ERROR_CLASS_ALREADY_EXISTS;
}
}

std::optional<ChartGallerySelection> ShowChartGallery(HWND owner,
    ChartGallerySelection current,const DataModel::TypedDataset* dataset,
    const DataModel::DatasetChartMapping* mapping,bool traditionalChinese,GalleryRoute* route) noexcept
{
    if(!owner||!Register(GetModuleHandleW(nullptr)))return std::nullopt;State state;state.route=route;state.opening=current;state.selected=current;state.dataset=dataset;state.mapping=mapping;state.chinese=traditionalChinese;
    int width=Scale(owner,980),height=Scale(owner,620);RECT bounds{};GetWindowRect(owner,&bounds);MONITORINFO monitor{sizeof(monitor)};if(GetMonitorInfoW(MonitorFromWindow(owner,MONITOR_DEFAULTTONEAREST),&monitor)){width=(std::min)(width,static_cast<int>(monitor.rcWork.right-monitor.rcWork.left)-32);height=(std::min)(height,static_cast<int>(monitor.rcWork.bottom-monitor.rcWork.top)-32);}
    HWND window=CreateWindowExW(WS_EX_DLGMODALFRAME,kClassName,T(traditionalChinese,L"Chart Gallery",L"圖表畫廊"),WS_POPUP|WS_CAPTION|WS_SYSMENU|WS_SIZEBOX,bounds.left+((bounds.right-bounds.left)-width)/2,bounds.top+((bounds.bottom-bounds.top)-height)/2,width,height,owner,nullptr,GetModuleHandleW(nullptr),&state);if(!window)return std::nullopt;
    EnableWindow(owner,FALSE);ShowWindow(window,SW_SHOW);UpdateWindow(window);MSG message{};while(IsWindow(window)&&GetMessageW(&message,nullptr,0,0)>0){if(message.message==WM_KEYDOWN&&message.wParam==VK_ESCAPE){SendMessageW(window,WM_COMMAND,MAKEWPARAM(IDCANCEL,BN_CLICKED),0);continue;}if(!IsDialogMessageW(window,&message)){TranslateMessage(&message);DispatchMessageW(&message);}}EnableWindow(owner,TRUE);SetActiveWindow(owner);return state.accepted?std::optional<ChartGallerySelection>(state.selected):std::nullopt;
}
}
