#define WIN32_LEAN_AND_MEAN
#include "ShellSurfaces.h"
#include "MindMap/FillContrast.h"
#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/MindMapWindow.h"
#include "Standalone/StandaloneWorkspaceUI.h"
#include "Standalone/UIMotion.h"
#include "Application/EditorApplicationServices.h"
#include "UIStrings.h"
#include "Workflow/WorkflowWorkspaceUI.h"
#include <commctrl.h>
#include <commdlg.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <windowsx.h>
#include <uxtheme.h>
#include <dwmapi.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <ranges>
#include <set>
#include <vector>

namespace Standalone
{
namespace
{
constexpr wchar_t kClassName[]=L"BasicS.MindMapWindow";
// The editor owns one event-driven window; idle maps do not request frames.
constexpr int kToolbarHeight=44;
constexpr UINT_PTR kMotionTimer=0x120;
// This is a bounded presentation opportunity, not an animation clock.
// SetTimer may clamp it to the platform minimum; elapsed time remains the
// sole motion authority and invalidation coalesces obsolete opportunities.
constexpr UINT kMotionWakeIntervalMs=15;
enum : int
{
    IdRoot=1,IdChild,IdRename,IdDelete,IdCollapse,IdLayout,IdFit,
    IdSibling,IdZoomIn,IdZoomOut,IdUndo,IdRedo,
    IdNavigateUp,IdNavigateDown,IdNavigateLeft,IdNavigateRight,IdEscape,
    IdLayoutRight,IdLayoutLeft,IdLayoutDown,IdLayoutUp,IdLayoutBilateral,
    IdLayoutRadial,IdLayoutFreeform,
    IdShapeRectangle,IdShapeRounded,IdShapeDiamond,IdShapeEllipse,
    IdShapeCapsule,IdShapePlainText,IdImportImage,IdProperties,
    IdTableAddRow,IdTableDeleteRow,IdTableAddColumn,IdTableDeleteColumn,
    IdSetActiveContainer,IdAddToContainer,IdRemoveFromContainer,
    IdRouteStraight,IdRouteBezier,IdRouteOrthogonal,IdDashSolid,IdDashDash,
    IdDashDot,IdToggleArrow,IdConnectorColor,IdWidth1,IdWidth2,IdWidth4,
    IdAnchorAuto,IdAnchorTop,IdAnchorBottom,IdAnchorLeft,IdAnchorRight,
    IdResetConnectorOverrides,IdResetBranchConnectorOverrides,IdResetAllConnectorOverrides,
    IdCopy,IdPaste,IdDuplicate,IdGroup,IdUngroup,IdToggleGrid,IdPanTool,IdResetZoom,
    IdChildRight,IdChildLeft,IdChildDown,IdChildUp,
    IdLayoutSelectedBranch,IdAlignLeft,IdAlignCenter,IdAlignRight,
    IdAlignTop,IdAlignMiddle,IdAlignBottom,IdDistributeHorizontal,IdDistributeVertical,
    IdSelect=80,IdLink,IdSearch,IdKeys,IdAll,IdDock,IdFold,IdTemporaryPan,IdWheel,
    IdInspectorApply=100,IdInspectorFill,IdInspectorBorder,IdInspectorText,
    IdInspectorSectionGeneral,IdInspectorSectionGeometry,IdInspectorSectionAppearance,
    IdInspectorResetSelected,IdInspectorResetAll,IdInspectorGrid,
    IdInspectorGlobalTab,IdInspectorIndividualTab
    ,IdSizeAuto,IdSizeManual,IdSizeMinimum,IdLockAspect,IdToolbarOverflow,
    IdPageAdd,IdPageRename,IdPageDuplicate,IdPageDelete,IdPageMoveLeft,IdPageMoveRight,IdSearchBox,IdSizeCrop,IdGradientToggle,IdGradientColor,IdGradientAngle,IdClearStart,IdClearEnd
};
struct ToolbarDefinition
{
    int command;UIStringKey label;
};
constexpr std::array<ToolbarDefinition,kMindMapToolbarDefinitionCount> kToolbarDefinitions{{
    {IdRoot,UIStringKey::MindMapAddRoot},{IdChild,UIStringKey::MindMapAddChild},
    {IdRename,UIStringKey::MindMapRename},{IdDelete,UIStringKey::MindMapDeleteSubtree},
    {IdCollapse,UIStringKey::MindMapCollapse},{IdLayout,UIStringKey::MindMapAutoLayout},
    {IdFit,UIStringKey::MindMapFitToContent},{IdPanTool,UIStringKey::MindMap},
    {IdZoomOut,UIStringKey::MindMap},{IdResetZoom,UIStringKey::MindMap},
    {IdZoomIn,UIStringKey::MindMap},{IdProperties,UIStringKey::Properties},
    {IdCopy,UIStringKey::MindMap},{IdPaste,UIStringKey::MindMap},
    {IdDuplicate,UIStringKey::DuplicateSelection},{IdGroup,UIStringKey::SmartGroup},
    {IdToggleGrid,UIStringKey::ShowGrid},
    {IdSelect,UIStringKey::MindMap},{IdLink,UIStringKey::MindMap},
    {IdSearch,UIStringKey::MindMap},{IdKeys,UIStringKey::MindMap},
    {IdImportImage,UIStringKey::MindMap},{IdAlignLeft,UIStringKey::MindMap},
    {IdUndo,UIStringKey::MindMapUndo},{IdRedo,UIStringKey::MindMapRedo}}};
#include "MindMapShortcuts.inl"
static_assert(kToolbarDefinitions.size()==kMindMapToolbarDefinitionCount);
static_assert(IdLayoutFreeform-IdLayoutRight+1==7);
static_assert(IdShapePlainText-IdShapeRectangle+1==6);
static_assert(IdChildUp-IdChildRight+1==4);
struct CachedImage
{
    std::uint32_t width=0,height=0;std::vector<std::uint8_t> bgra;
};
enum class ResizeHandle : std::uint8_t
{ None,TopLeft,Top,TopRight,Right,BottomRight,Bottom,BottomLeft,Left };
enum class InspectorMode : std::uint8_t { Global,Node,Connector };
enum InspectorDirty : std::uint32_t
{ DirtyNone=0,DirtyPrimary=1u<<0,DirtySecondary=1u<<1,DirtyWidth=1u<<2,
  DirtyToggle=1u<<3,DirtyColor=1u<<4,DirtyAnchor=1u<<5,DirtyGrid=1u<<6,
  DirtyLayout=1u<<7,DirtyNodeX=1u<<8,DirtyNodeY=1u<<9,
  DirtyNodeWidth=1u<<10,DirtyNodeHeight=1u<<11,DirtyFill=1u<<12,
  DirtyBorderColor=1u<<13,DirtyTextColor=1u<<14,
  DirtyBorderWidth=1u<<15,DirtyCornerRadius=1u<<16,
  DirtyFontSize=1u<<17,DirtyAlignment=1u<<18,DirtyGradient=1u<<19,DirtyEnd=1u<<20,DirtyAngle=1u<<21,DirtyClearStart=1u<<22,DirtyClearEnd=1u<<23 };
struct State
{
    struct NativeControlPlacement
    {
        RECT bounds{},clip{};bool visible=false,clipped=false,initialized=false;
    };
    Application::LiveDocumentController* live{};
    MindMap::Document document;
    std::optional<MindMap::NodeId> selected,hover;
    std::set<MindMap::LinkId> selectedReferenceLinks;
    std::set<MindMap::NodeId> selectedParentEdges;
    std::set<MindMap::NodeId> selectedNodes,gestureSelection;
    std::map<MindMap::PageId,std::set<MindMap::NodeId>> pageSelections;
    HWND edit{};
    std::optional<std::pair<std::size_t,std::size_t>> editCell;
    WNDPROC editProcedure{};
    bool dragging=false,panning=false,resizing=false,marquee=false,moved=false;
    bool dockRight=false,folded=false,linkMode=false,searchIME=false;
    HWND search{},hot{},keysReturn{};
    RECT rail{};
    std::vector<int> separators;
    bool panTool=false,spaceHeld=false;
    int hoveredToolbar=-1;
    int pageTabScroll=0;
    ResizeHandle resizeHandle=ResizeHandle::None;
    POINT last{},gestureOrigin{};RECT marqueeRect{};
    MindMap::Document gestureStart;
    MindMap::Viewport panStart;
    bool showingKeys=false;
    std::array<HWND,kMindMapToolbarDefinitionCount> toolbar{};
    HWND toolbarOverflow{};std::size_t visibleToolbarCount=kMindMapToolbarDefinitionCount;
    std::array<HWND,40> inspector{};
    MindMap::NodeStyle inspectorStyle{};
    MindMap::ConnectorStyle inspectorConnectorStyle{};
    InspectorMode inspectorMode=InspectorMode::Global;
    std::uint32_t inspectorDirty=DirtyNone;
    std::array<bool,3> inspectorCollapsed{};
    int inspectorScroll=0,inspectorContentHeight=0;
    bool updatingInspector=false;
    bool inspectorExpanded=false;
    bool inspectorGlobalScope=false;
    UIMotion::Value inspectorReveal;
    UIMotion::Value scopeIndicator;
    std::array<UIMotion::Value,3> sectionReveal;
    UIMotion::Value selectionFeedback;
    UIMotion::Value presentationMotion;
    UIMotion::Value gridFeedback;
    UIMotion::Value pageTransition;
    int pageTransitionDirection=1;
    std::map<MindMap::NodeId,MindMap::Point> presentationFrom;
    MindMap::Viewport presentationViewportFrom;
    std::optional<MindMap::NodeId> appearingNode;
    HWND tooltip{};
    std::array<std::wstring,kMindMapToolbarDefinitionCount> tooltipText{};
    std::wstring overflowTooltip;
    std::optional<MindMap::Point> contextPosition;
    std::optional<MindMap::NodeId> activeContainer;
    std::optional<MindMap::Document> clipboard;
    std::vector<MindMap::NodeId> clipboardSelection;
    std::map<MindMap::ImageId,CachedImage> imageCache;
    HDC backBuffer{};HBITMAP backBitmap{};HGDIOBJ backPrevious{};
    SIZE backSize{};
    HFONT uiFont{};
    int toolbarHeight=kToolbarHeight;
    std::array<NativeControlPlacement,40> inspectorPlacements{};
    bool motionTimerActive=false;
    std::optional<MindMap::PageId> editPage;
};
HWND g_window{};
#ifdef BASICS_MINDMAP_RUNTIME_TESTING
std::optional<UIMotion::Preference> g_testMotionPreference;
struct RuntimeRenderingDiagnostics
{
    std::uint64_t timerCallbacks{},paintCalls{},layoutCalls{};
    std::uint64_t childPositionCalls{},childVisibilityCalls{},eraseCalls{};
    double lastTimerMs{},lastPaintMs{};
    std::vector<double> timerIntervals,paintIntervals,paintDurations;
} g_renderingDiagnostics;
double RuntimeClockMilliseconds()
{
    LARGE_INTEGER counter{},frequency{};QueryPerformanceCounter(&counter);
    QueryPerformanceFrequency(&frequency);
    return static_cast<double>(counter.QuadPart)*1000.0/
        static_cast<double>(frequency.QuadPart);
}
#endif
LRESULT CALLBACK EditProcedure(HWND,UINT,WPARAM,LPARAM);
LRESULT CALLBACK InspectorEditProcedure(HWND,UINT,WPARAM,LPARAM,UINT_PTR,DWORD_PTR);
void Relocalize(HWND,State&);
void LayoutInspector(HWND,State&);
MindMapWorkspaceLayout ResolveWorkspaceLayout(HWND,const State&);
void UpdateInspector(HWND,State&);
bool ExecuteCommand(HWND,State&,int);
bool CommitMutation(HWND,State&,const MindMap::Document&,const char*);
UIMotion::Preference MotionPreference() noexcept;
struct ConnectorHit{std::optional<MindMap::LinkId> reference;std::optional<MindMap::NodeId> child;};
ConnectorHit HitConnector(const State&,POINT);

[[nodiscard]] bool AnyMotionActive(const State& state) noexcept
{
    if(state.inspectorReveal.Active()||state.scopeIndicator.Active()||
        state.selectionFeedback.Active()||state.presentationMotion.Active()||
        state.gridFeedback.Active()||state.pageTransition.Active())return true;
    return std::ranges::any_of(state.sectionReveal,
        [](const auto& value){return value.Active();});
}

void MaintainMotionTimer(HWND window,State& state)
{
    const bool required=AnyMotionActive(state);
    if(required&&!state.motionTimerActive)
    {
#ifdef BASICS_MINDMAP_RUNTIME_TESTING
        g_renderingDiagnostics.lastTimerMs=0.0;
        g_renderingDiagnostics.lastPaintMs=0.0;
#endif
        state.motionTimerActive=SetTimer(window,kMotionTimer,kMotionWakeIntervalMs,nullptr)!=0;
    }
    else if(!required&&state.motionTimerActive)
    {KillTimer(window,kMotionTimer);state.motionTimerActive=false;}
}

[[nodiscard]] MindMap::Viewport PresentationViewport(const State& state)
{
    if(!state.presentationMotion.Active()&&state.presentationMotion.Current()>=1.0&&
        !state.pageTransition.Active()&&state.pageTransition.Current()>=1.0)
        return state.document.viewport;
    const double t=state.presentationMotion.Current();
    const auto from=state.presentationViewportFrom.Pan();
    const auto to=state.document.viewport.Pan();
    MindMap::Viewport result;
    result.SetView({from.x+(to.x-from.x)*t,from.y+(to.y-from.y)*t},
        state.presentationViewportFrom.Zoom()+
            (state.document.viewport.Zoom()-state.presentationViewportFrom.Zoom())*t);
    if(state.pageTransition.Active()||state.pageTransition.Current()<1.0)
        result.PanBy({state.pageTransitionDirection*420.0*
            (1.0-state.pageTransition.Current()),0.0});
    return result;
}

[[nodiscard]] MindMap::Point PresentationPosition(
    const State& state,const MindMap::Node& node)
{
    const auto found=state.presentationFrom.find(node.id);
    if(found==state.presentationFrom.end())return node.position;
    const double t=state.presentationMotion.Current();
    return {found->second.x+(node.position.x-found->second.x)*t,
        found->second.y+(node.position.y-found->second.y)*t};
}

[[nodiscard]] MindMap::Node PresentationNode(
    const State& state,const MindMap::Node& node)
{
    MindMap::Node result;result.geometry=node.geometry;result.shape=node.shape;
    result.position=PresentationPosition(state,node);return result;
}

void ReleaseBackBuffer(State& state)
{
    if(state.backBuffer&&state.backPrevious)SelectObject(state.backBuffer,state.backPrevious);
    if(state.backBitmap)DeleteObject(state.backBitmap);
    if(state.backBuffer)DeleteDC(state.backBuffer);
    state.backBuffer=nullptr;state.backBitmap=nullptr;state.backPrevious=nullptr;
    state.backSize={};
}
bool EnsureBackBuffer(State& state,HDC reference,int width,int height)
{
    width=(std::max)(1,width);height=(std::max)(1,height);
    if(state.backBuffer&&state.backSize.cx==width&&state.backSize.cy==height)return true;
    ReleaseBackBuffer(state);
    state.backBuffer=CreateCompatibleDC(reference);
    state.backBitmap=CreateCompatibleBitmap(reference,width,height);
    if(!state.backBuffer||!state.backBitmap){ReleaseBackBuffer(state);return false;}
    state.backPrevious=SelectObject(state.backBuffer,state.backBitmap);
    state.backSize={width,height};return true;
}

void ApplyUiFont(HWND window,State& state)
{
    Workflow::WorkspaceUI::Native::ApplyTree(window);
    if(state.uiFont)DeleteObject(state.uiFont);
    const int dpi=static_cast<int>(GetDpiForWindow(window));
    state.uiFont=CreateFontW(-MulDiv(14,dpi,96),0,0,0,FW_NORMAL,FALSE,FALSE,
        FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Microsoft JhengHei UI");
    if(!state.uiFont)return;
    for(const HWND control:state.toolbar)if(control)
        SendMessageW(control,WM_SETFONT,reinterpret_cast<WPARAM>(state.uiFont),FALSE);
    if(state.search){
        SendMessageW(state.search,WM_SETFONT,reinterpret_cast<WPARAM>(state.uiFont),TRUE);
        const int inset=MulDiv(8,dpi,96);
        SendMessageW(state.search,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(inset,inset));
    }
    if(state.toolbarOverflow)SendMessageW(state.toolbarOverflow,WM_SETFONT,
        reinterpret_cast<WPARAM>(state.uiFont),FALSE);
    for(const HWND control:state.inspector)if(control)
        SendMessageW(control,WM_SETFONT,reinterpret_cast<WPARAM>(state.uiFont),FALSE);
    if(state.tooltip)SendMessageW(state.tooltip,WM_SETFONT,
        reinterpret_cast<WPARAM>(state.uiFont),FALSE);
}

RECT NodeRect(const State& state,const MindMap::Node& node)
{
    const auto viewport=PresentationViewport(state);
    const auto p=viewport.WorldToScreen(PresentationPosition(state,node));
    const double z=viewport.Zoom();
    double scale=1.0;
    if(state.appearingNode==node.id&&state.presentationMotion.Current()<1.0)
        scale=0.82+0.18*state.presentationMotion.Current();
    const double width=node.geometry.width*z*scale,height=node.geometry.height*z*scale;
    const double left=p.x+(node.geometry.width*z-width)/2.0;
    const double top=p.y+(node.geometry.height*z-height)/2.0;
    return {static_cast<LONG>(std::lround(left)),
        static_cast<LONG>(std::lround(top))+state.toolbarHeight,
        static_cast<LONG>(std::lround(left+width)),
        static_cast<LONG>(std::lround(top+height))+state.toolbarHeight};
}
struct TableGeometry
{
    RECT title{},content{};int rows{},columns{};
};
RECT MediaBounds(RECT r,const MindMap::Node& node)
{
    if(node.sizeMode==MindMap::NodeSizeMode::Crop)return r;
    const double margin=(1-MindMap::Document::ContentScale(node.shape))/2;
    int x=int(std::ceil((r.right-r.left)*margin)),y=int(std::ceil((r.bottom-r.top)*margin));
    if(node.shape==MindMap::NodeShape::RoundedRectangle){
        x=int(std::ceil(.30*(std::min)(node.style.cornerRadius,(r.right-r.left)/2.0)));
        y=int(std::ceil(.30*(std::min)(node.style.cornerRadius,(r.bottom-r.top)/2.0)));
    }
    InflateRect(&r,-x,-y);
    return r;
}
TableGeometry ResolveTableGeometry(const State& state,const MindMap::Node& node)
{
    const RECT bounds=MediaBounds(NodeRect(state,node),node);const double zoom=state.document.viewport.Zoom();
    const int inset=(std::max)(2,static_cast<int>(std::lround(4.0*zoom)));
    const int gap=(std::max)(1,static_cast<int>(std::lround(2.0*zoom)));
    const bool crop=node.sizeMode==MindMap::NodeSizeMode::Crop;
    const int titleHeight=(std::min)(static_cast<int>((bounds.bottom-bounds.top)/3),
        (std::max)(1,static_cast<int>(std::lround(28.0*zoom))));
    TableGeometry result;result.rows=static_cast<int>(node.table.cells.size());
    result.columns=result.rows?static_cast<int>(node.table.cells.front().size()):0;
    result.title={bounds.left+inset,bounds.top,bounds.right-inset,bounds.top+titleHeight};
    result.content={bounds.left+inset,bounds.top+titleHeight+gap,
        bounds.right-inset,bounds.bottom-inset};
    if(crop){
        result.content.right=(std::max)(result.content.right,result.content.left+long(std::lround(96*zoom*result.columns)));
        result.content.bottom=(std::max)(result.content.bottom,result.content.top+long(std::lround(30*zoom*result.rows)));
    }
    return result;
}
RECT TableCellRect(const TableGeometry& geometry,int row,int column)
{
    if(geometry.rows<=0||geometry.columns<=0)return{};
    const int width=geometry.content.right-geometry.content.left;
    const int height=geometry.content.bottom-geometry.content.top;
    return {geometry.content.left+width*column/geometry.columns,
        geometry.content.top+height*row/geometry.rows,
        geometry.content.left+width*(column+1)/geometry.columns,
        geometry.content.top+height*(row+1)/geometry.rows};
}
MindMap::Point ClientToWorld(const State& state,POINT point)
{
    return PresentationViewport(state).ScreenToWorld(
        {static_cast<double>(point.x),static_cast<double>(point.y-state.toolbarHeight)});
}
std::optional<MindMap::NodeId> HitNode(const State& state,POINT point)
{
    for(auto it=state.document.nodes.rbegin();it!=state.document.nodes.rend();++it)
    {
        const RECT rectangle=NodeRect(state,it->second);
        if(PtInRect(&rectangle,point)&&state.document.IsVisible(it->first))
            return it->first;
    }
    return std::nullopt;
}
bool HasCollapsedNodes(const State& state)
{
    return std::ranges::any_of(state.document.nodes,[](const auto& entry){return entry.second.collapsed;});
}
void NormalizeSelection(State& state)
{
    const bool checkVisibility=state.selectedNodes.size()<3||HasCollapsedNodes(state);
    std::erase_if(state.selectedNodes,[&](const auto& id)
        {return !state.document.nodes.contains(id)||(checkVisibility&&!state.document.IsVisible(id));});
    if(state.selected&&!state.document.IsVisible(*state.selected))state.selected.reset();
    if(state.selected&&!state.selectedNodes.contains(*state.selected))
        {state.selectedNodes.clear();state.selectedNodes.insert(*state.selected);}
    if(!state.selected&&state.selectedNodes.size()==1)state.selected=*state.selectedNodes.begin();
    if(state.selectedNodes.empty())state.selected.reset();
    std::erase_if(state.selectedReferenceLinks,[&](const auto& id)
        {return !state.document.referenceLinks.contains(id);});
    std::erase_if(state.selectedParentEdges,[&](const auto& id)
        {const auto found=state.document.nodes.find(id);return found==state.document.nodes.end()||!found->second.parent;});
}
void SelectNode(State& state,std::optional<MindMap::NodeId> node,bool additive,bool toggle)
{
    state.selectedReferenceLinks.clear();state.selectedParentEdges.clear();
    if(!node){if(!additive&&!toggle){state.selected.reset();state.selectedNodes.clear();}return;}
    state.inspectorGlobalScope=false;
    if(toggle&&state.selectedNodes.contains(*node))
    {
        state.selectedNodes.erase(*node);
        state.selected=state.selectedNodes.empty()?std::nullopt:
            std::optional<MindMap::NodeId>{*state.selectedNodes.rbegin()};return;
    }
    // Preserve an existing multi-selection when the user begins dragging one
    // of its members. A click on a different node still replaces it.
    if(!additive&&!toggle&&!state.selectedNodes.contains(*node))state.selectedNodes.clear();
    state.selectedNodes.insert(*node);state.selected=node;
}
bool MoveSelectedNodes(State& state,MindMap::Point delta)
{
    bool changed=false;std::set<MindMap::NodeId> suppressed;
    for(const auto& id:state.selectedNodes)
    {
        const auto found=state.document.nodes.find(id);
        if(found!=state.document.nodes.end()&&found->second.contentType==MindMap::ContentType::Container)
            for(const auto& member:found->second.members)if(state.selectedNodes.contains(member))suppressed.insert(member);
    }
    for(const auto& id:state.selectedNodes)if(!suppressed.contains(id))
        changed=state.document.Move(id,delta)||changed;
    return changed;
}
bool ArrangeSelectedNodes(State& state,int command)
{
    if(state.selectedNodes.size()<2)return false;
    std::vector<MindMap::Node*> nodes;for(const auto& id:state.selectedNodes)
        if(auto found=state.document.nodes.find(id);found!=state.document.nodes.end())nodes.push_back(&found->second);
    if(nodes.size()<2)return false;bool changed=false;
    const auto setPosition=[&](MindMap::Node& node,double x,double y)
    {if(node.position.x!=x||node.position.y!=y){node.position={x,y};changed=true;}};
    double left=nodes.front()->position.x,top=nodes.front()->position.y;
    double right=left+nodes.front()->geometry.width,bottom=top+nodes.front()->geometry.height;
    for(const auto* node:nodes){left=(std::min)(left,node->position.x);top=(std::min)(top,node->position.y);
        right=(std::max)(right,node->position.x+node->geometry.width);
        bottom=(std::max)(bottom,node->position.y+node->geometry.height);}
    if(command==IdAlignLeft)for(auto* node:nodes)setPosition(*node,left,node->position.y);
    else if(command==IdAlignCenter){const double center=(left+right)/2;for(auto* node:nodes)setPosition(*node,center-node->geometry.width/2,node->position.y);}
    else if(command==IdAlignRight)for(auto* node:nodes)setPosition(*node,right-node->geometry.width,node->position.y);
    else if(command==IdAlignTop)for(auto* node:nodes)setPosition(*node,node->position.x,top);
    else if(command==IdAlignMiddle){const double middle=(top+bottom)/2;for(auto* node:nodes)setPosition(*node,node->position.x,middle-node->geometry.height/2);}
    else if(command==IdAlignBottom)for(auto* node:nodes)setPosition(*node,node->position.x,bottom-node->geometry.height);
    else if(command==IdDistributeHorizontal&&nodes.size()>=3)
    {
        std::ranges::sort(nodes,{},[](const auto* node){return node->position.x+node->geometry.width/2;});
        const double first=nodes.front()->position.x+nodes.front()->geometry.width/2;
        const double last=nodes.back()->position.x+nodes.back()->geometry.width/2;
        for(std::size_t i=1;i+1<nodes.size();++i)setPosition(*nodes[i],
            first+(last-first)*i/(nodes.size()-1)-nodes[i]->geometry.width/2,nodes[i]->position.y);
    }
    else if(command==IdDistributeVertical&&nodes.size()>=3)
    {
        std::ranges::sort(nodes,{},[](const auto* node){return node->position.y+node->geometry.height/2;});
        const double first=nodes.front()->position.y+nodes.front()->geometry.height/2;
        const double last=nodes.back()->position.y+nodes.back()->geometry.height/2;
        for(std::size_t i=1;i+1<nodes.size();++i)setPosition(*nodes[i],nodes[i]->position.x,
            first+(last-first)*i/(nodes.size()-1)-nodes[i]->geometry.height/2);
    }
    return changed;
}
std::array<POINT,8> ResizeHandleCenters(const RECT& r)
{
    const LONG x=(r.left+r.right)/2,y=(r.top+r.bottom)/2;
    return {{{r.left,r.top},{x,r.top},{r.right,r.top},{r.right,y},
        {r.right,r.bottom},{x,r.bottom},{r.left,r.bottom},{r.left,y}}};
}
ResizeHandle HitResizeHandle(const State& state,POINT point)
{
    if(!state.selected)return ResizeHandle::None;
    const auto found=state.document.nodes.find(*state.selected);
    if(found==state.document.nodes.end())return ResizeHandle::None;
    const auto centers=ResizeHandleCenters(NodeRect(state,found->second));
    const int radius=MulDiv(7,static_cast<int>(GetDpiForWindow(g_window)),96);
    for(std::size_t index=0;index<centers.size();++index)
    {
        RECT handle{centers[index].x-radius,centers[index].y-radius,
            centers[index].x+radius+1,centers[index].y+radius+1};
        if(PtInRect(&handle,point))return static_cast<ResizeHandle>(index+1);
    }
    return ResizeHandle::None;
}
bool ResizeSelected(State& state,POINT point,bool proportional)
{
    if(!state.selected||state.resizeHandle==ResizeHandle::None)return false;
    const auto original=state.gestureStart.nodes.find(*state.selected);
    if(original==state.gestureStart.nodes.end())return false;
    auto position=original->second.position;auto geometry=original->second.geometry;
    double dx=(point.x-state.gestureOrigin.x)/state.document.viewport.Zoom();
    double dy=(point.y-state.gestureOrigin.y)/state.document.viewport.Zoom();
    const auto handle=state.resizeHandle;
    const bool left=handle==ResizeHandle::TopLeft||handle==ResizeHandle::BottomLeft||handle==ResizeHandle::Left;
    const bool right=handle==ResizeHandle::TopRight||handle==ResizeHandle::Right||handle==ResizeHandle::BottomRight;
    const bool top=handle==ResizeHandle::TopLeft||handle==ResizeHandle::Top||handle==ResizeHandle::TopRight;
    const bool bottom=handle==ResizeHandle::BottomLeft||handle==ResizeHandle::Bottom||handle==ResizeHandle::BottomRight;
    if((proportional||original->second.lockAspectRatio)&&(left||right)&&(top||bottom))
    {
        const double ratio=original->second.geometry.width/original->second.geometry.height;
        if(std::abs(dx)>std::abs(dy*ratio))dy=(top?-1.0:1.0)*std::abs(dx)/ratio;
        else dx=(left?-1.0:1.0)*std::abs(dy)*ratio;
    }
    if(left){position.x+=dx;geometry.width-=dx;}if(right)geometry.width+=dx;
    if(top){position.y+=dy;geometry.height-=dy;}if(bottom)geometry.height+=dy;
    if(geometry.width<MindMap::Geometry::kMinimumWidth)
    {if(left)position.x-=MindMap::Geometry::kMinimumWidth-geometry.width;geometry.width=MindMap::Geometry::kMinimumWidth;}
    if(geometry.height<MindMap::Geometry::kMinimumHeight)
    {if(top)position.y-=MindMap::Geometry::kMinimumHeight-geometry.height;geometry.height=MindMap::Geometry::kMinimumHeight;}
    geometry.width=(std::min)(geometry.width,MindMap::Geometry::kMaximumWidth);
    geometry.height=(std::min)(geometry.height,MindMap::Geometry::kMaximumHeight);
    return state.document.SetGeometry(*state.selected,position,geometry);
}
bool Commit(State& state,const char* label)
{
    if(!state.document.IsValid())return false;
    if(state.live->Capture().mindMap==std::optional<MindMap::Document>{state.document})return true;
    if(!state.live->BeginTransaction(label).Succeeded())return false;
    const auto prepared=state.live->PrepareTransaction([&](auto& snapshot,std::wstring&)
        {snapshot.mindMap=state.document;return true;});
    if(!prepared.Succeeded()){state.live->CancelTransaction();return false;}
    const auto result=state.live->CommitTransaction();
    if(!result.Succeeded()){state.live->CancelTransaction();return false;}
    return true;
}
void Sync(State& state)
{
    const auto snapshot=state.live->Capture();
    state.document=snapshot.mindMap.value_or(MindMap::Document{});
    state.imageCache.clear();
    NormalizeSelection(state);
    if(state.activeContainer&&!state.document.nodes.contains(*state.activeContainer))state.activeContainer.reset();
    if(g_window)UpdateInspector(g_window,state);
    InvalidateRect(g_window,nullptr,FALSE);
}
void BeginRename(HWND window,State& state)
{
    if(!state.selected)return;const auto found=state.document.nodes.find(*state.selected);
    if(found==state.document.nodes.end())return;state.editCell.reset();const RECT r=NodeRect(state,found->second);
    state.edit=CreateWindowExW(0,L"EDIT",found->second.title.c_str(),
        WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,r.left+8,r.top+14,
        (std::max)(60L,r.right-r.left-16),24,window,nullptr,GetModuleHandleW(nullptr),nullptr);
    SetWindowLongPtrW(state.edit,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(&state));
    state.editProcedure=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(state.edit,
        GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(EditProcedure)));
    if(state.uiFont)SendMessageW(state.edit,WM_SETFONT,
        reinterpret_cast<WPARAM>(state.uiFont),TRUE);
    SendMessageW(state.edit,EM_SETSEL,0,-1);SetFocus(state.edit);
}
RECT PageTabBar(HWND window,const State& state)
{RECT client{};GetClientRect(window,&client);const int dpi=static_cast<int>(GetDpiForWindow(window));
 const auto workspace=ResolveWorkspaceLayout(window,state);
 const int bottom=client.bottom-MulDiv(36,dpi,96);return {8,bottom-MulDiv(34,dpi,96),
    (std::max)(8,workspace.canvasViewport.right-8),bottom};}
std::vector<std::pair<MindMap::PageId,RECT>> PageTabs(HWND window,const State& state)
{
    const RECT bar=PageTabBar(window,state);const int dpi=static_cast<int>(GetDpiForWindow(window));
    const int width=MulDiv(142,dpi,96),gap=MulDiv(6,dpi,96);int x=bar.left-state.pageTabScroll;
    std::vector<std::pair<MindMap::PageId,RECT>> result;
    for(const auto& page:state.document.Pages())
    {result.push_back({page,{x,bar.top+2,x+width,bar.bottom-2}});x+=width+gap;}
    return result;
}
int MaximumPageTabScroll(HWND window,const State& state)
{
    const RECT bar=PageTabBar(window,state);const int dpi=static_cast<int>(GetDpiForWindow(window));
    const int width=MulDiv(142,dpi,96),gap=MulDiv(6,dpi,96);
    const int total=static_cast<int>(state.document.Pages().size())*(width+gap)-gap;
    const int available=(bar.right-MulDiv(104,dpi,96))-bar.left;
    return (std::max)(0,total-(std::max)(0,available));
}
void EnsurePageTabVisible(HWND window,State& state,const MindMap::PageId& page)
{
    const RECT bar=PageTabBar(window,state);const int limit=bar.right-
        MulDiv(104,static_cast<int>(GetDpiForWindow(window)),96);
    for(const auto& [idValue,rectangle]:PageTabs(window,state))if(idValue==page)
    {
        if(rectangle.left<bar.left)state.pageTabScroll-=bar.left-rectangle.left;
        else if(rectangle.right>limit)state.pageTabScroll+=rectangle.right-limit;
        state.pageTabScroll=std::clamp(state.pageTabScroll,0,MaximumPageTabScroll(window,state));
        return;
    }
}
std::optional<MindMap::PageId> HitPageTab(HWND window,const State& state,POINT point)
{const auto bar=PageTabBar(window,state);if(!PtInRect(&bar,point))return std::nullopt;
 const int limit=bar.right-MulDiv(104,static_cast<int>(GetDpiForWindow(window)),96);
 if(point.x>=limit)return std::nullopt;
 for(const auto& [page,rectangle]:PageTabs(window,state))if(PtInRect(&rectangle,point))return page;return std::nullopt;}
RECT PageAddButton(HWND window,const State& state)
{const auto bar=PageTabBar(window,state);const int w=MulDiv(28,static_cast<int>(GetDpiForWindow(window)),96);
 return {bar.right-w,bar.top+3,bar.right,bar.bottom-3};}
RECT PageScrollButton(HWND window,const State& state,bool right)
{const auto bar=PageTabBar(window,state);const int w=MulDiv(28,static_cast<int>(GetDpiForWindow(window)),96);
 const int x=bar.right-(right?2:3)*w-MulDiv(4,static_cast<int>(GetDpiForWindow(window)),96);
 return {x,bar.top+3,x+w,bar.bottom-3};}
void BeginPageRename(HWND window,State& state,const MindMap::PageId& page)
{
    for(const auto& [idValue,rectangle]:PageTabs(window,state))if(idValue==page)
    {state.editPage=page;state.editCell.reset();const auto name=state.document.PageName(page);
     state.edit=CreateWindowExW(0,L"EDIT",name.c_str(),WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,
        rectangle.left+8,rectangle.top+4,(std::max)(60L,rectangle.right-rectangle.left-16),
        rectangle.bottom-rectangle.top-8,window,nullptr,GetModuleHandleW(nullptr),nullptr);
     SetWindowLongPtrW(state.edit,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(&state));
     state.editProcedure=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(state.edit,GWLP_WNDPROC,
        reinterpret_cast<LONG_PTR>(EditProcedure)));if(state.uiFont)SendMessageW(state.edit,WM_SETFONT,
        reinterpret_cast<WPARAM>(state.uiFont),TRUE);SendMessageW(state.edit,EM_SETSEL,0,-1);SetFocus(state.edit);return;}
}
void BeginTableCellEdit(HWND window,State& state,POINT point)
{
    if(!state.selected)return;const auto found=state.document.nodes.find(*state.selected);
    if(found==state.document.nodes.end()||found->second.contentType!=MindMap::ContentType::Table)return;
    const auto geometry=ResolveTableGeometry(state,found->second);
    if(!PtInRect(&geometry.content,point))return;
    const int width=(std::max)(1,static_cast<int>(geometry.content.right-geometry.content.left));
    const int height=(std::max)(1,static_cast<int>(geometry.content.bottom-geometry.content.top));
    const int column=(point.x-geometry.content.left)*geometry.columns/width;
    const int row=(point.y-geometry.content.top)*geometry.rows/height;
    if(row<0||row>=geometry.rows||column<0||column>=geometry.columns)return;
    const auto& cells=found->second.table.cells;
    state.editCell=std::pair{static_cast<std::size_t>(row),static_cast<std::size_t>(column)};
    RECT cell=TableCellRect(geometry,row,column);
    const auto frame=NodeRect(state,found->second);
    IntersectRect(&cell,&cell,&frame);InflateRect(&cell,-1,-1);
    if(IsRectEmpty(&cell)){state.editCell.reset();return;}
    state.edit=CreateWindowExW(0,L"EDIT",cells[row][column].c_str(),WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,
        cell.left,cell.top,cell.right-cell.left,cell.bottom-cell.top,window,nullptr,GetModuleHandleW(nullptr),nullptr);
    SetWindowLongPtrW(state.edit,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(&state));
    state.editProcedure=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(state.edit,GWLP_WNDPROC,
        reinterpret_cast<LONG_PTR>(EditProcedure)));
    if(state.uiFont)SendMessageW(state.edit,WM_SETFONT,
        reinterpret_cast<WPARAM>(state.uiFont),TRUE);
    SendMessageW(state.edit,EM_SETSEL,0,-1);SetFocus(state.edit);
}
void PositionActiveEditor(State& state)
{
    if(!state.edit)return;
    if(state.editPage)
    {for(const auto& [page,rectangle]:PageTabs(g_window,state))if(page==*state.editPage)
        {SetWindowPos(state.edit,HWND_TOP,rectangle.left+8,rectangle.top+4,
            (std::max)(1L,rectangle.right-rectangle.left-16),(std::max)(1L,rectangle.bottom-rectangle.top-8),
            SWP_NOACTIVATE|SWP_SHOWWINDOW);return;}ShowWindow(state.edit,SW_HIDE);return;}
    if(!state.selected)return;
    const auto found=state.document.nodes.find(*state.selected);
    if(found==state.document.nodes.end()){ShowWindow(state.edit,SW_HIDE);return;}
    RECT area{};
    if(state.editCell)
    {
        const auto geometry=ResolveTableGeometry(state,found->second);
        if(state.editCell->first>=static_cast<std::size_t>(geometry.rows)||
            state.editCell->second>=static_cast<std::size_t>(geometry.columns))
            {ShowWindow(state.edit,SW_HIDE);return;}
        area=TableCellRect(geometry,static_cast<int>(state.editCell->first),
            static_cast<int>(state.editCell->second));
        const auto frame=NodeRect(state,found->second);
        IntersectRect(&area,&area,&frame);InflateRect(&area,-1,-1);
        if(IsRectEmpty(&area)){ShowWindow(state.edit,SW_HIDE);return;}
    }
    else
    {
        area=NodeRect(state,found->second);area.left+=8;area.right-=8;
        area.top+=14;area.bottom=(std::min)(area.bottom,area.top+24);
    }
    SetWindowPos(state.edit,HWND_TOP,area.left,area.top,
        (std::max)(1L,area.right-area.left),(std::max)(1L,area.bottom-area.top),
        SWP_NOACTIVATE|SWP_SHOWWINDOW);
}
void FinishRename(HWND window,State& state,bool commit)
{
    if(!state.edit)return;
    if(state.editPage)
    {
        if(commit){wchar_t text[1024]{};GetWindowTextW(state.edit,text,1024);
            const auto before=state.document;if(state.document.RenamePage(*state.editPage,text))
                (void)CommitMutation(window,state,before,"Rename Mind Map page");}
        DestroyWindow(state.edit);state.edit=nullptr;state.editPage.reset();SetFocus(window);
        InvalidateRect(window,nullptr,FALSE);return;
    }
    if(commit&&state.selected){wchar_t text[1024]{};GetWindowTextW(state.edit,text,1024);
        const auto before=state.document;auto candidate=state.document;
        const bool changed=state.editCell?
            candidate.SetTableCell(*state.selected,state.editCell->first,state.editCell->second,text):
            candidate.Rename(*state.selected,text);
        if(changed)
        {state.document=std::move(candidate);
         (void)CommitMutation(window,state,before,state.editCell?"Edit Mind Map table cell":"Rename Mind Map node");}}
    DestroyWindow(state.edit);state.edit=nullptr;state.editCell.reset();SetFocus(window);InvalidateRect(window,nullptr,FALSE);
}
void Fit(HWND window,State& state)
{const auto workspace=ResolveWorkspaceLayout(window,state);
 (void)state.document.FitToContent(workspace.canvasViewport.Width(),workspace.canvasViewport.Height(),
    MulDiv(64,GetDpiForWindow(window),96));InvalidateRect(window,nullptr,FALSE);}

bool SwitchPage(HWND window,State& state,const MindMap::PageId& page)
{
    if(state.linkMode)ExecuteCommand(window,state,IdSelect);
    if(page==state.document.activePageId)return false;if(state.edit)FinishRename(window,state,true);
    const auto pages=state.document.Pages();const auto from=std::find(pages.begin(),pages.end(),state.document.activePageId);
    const auto to=std::find(pages.begin(),pages.end(),page);if(to==pages.end())return false;
    state.pageTransitionDirection=to>from?1:-1;
    state.pageSelections[state.document.activePageId]=state.selectedNodes;
    if(!state.document.SwitchPage(page))return false;
    state.selectedNodes=state.pageSelections[page];
    std::erase_if(state.selectedNodes,[&](const auto& node){return !state.document.nodes.contains(node);});
    state.selected=state.selectedNodes.empty()?std::nullopt:
        std::optional<MindMap::NodeId>{*state.selectedNodes.rbegin()};state.selectedParentEdges.clear();
    state.selectedReferenceLinks.clear();state.hover.reset();state.activeContainer.reset();
    state.imageCache.clear();(void)state.live->UpdateMindMapView(state.document);
    EnsurePageTabVisible(window,state,page);
    state.pageTransition.Start(0.0,1.0,Standalone::UIMotion::NowMilliseconds(),
        320.0,UIMotion::Easing::EaseInOut,MotionPreference());
    MaintainMotionTimer(window,state);UpdateInspector(window,state);InvalidateRect(window,nullptr,FALSE);return true;
}

UIMotion::Preference MotionPreference() noexcept
{
#ifdef BASICS_MINDMAP_RUNTIME_TESTING
    if(g_testMotionPreference)return *g_testMotionPreference;
#endif
    return Workflow::WorkspaceUI::Native::MotionPreference();
}

void BeginDocumentPresentation(HWND window,State& state,
    const MindMap::Document& before)
{
    state.presentationFrom.clear();state.appearingNode.reset();
    bool visibleChange=before.viewport!=state.document.viewport;
    for(const auto& [id,node]:state.document.nodes)
    {
        if(const auto old=before.nodes.find(id);old!=before.nodes.end())
        {
            if(old->second.position!=node.position)
            {state.presentationFrom.emplace(id,old->second.position);visibleChange=true;}
        }
        else
        {
            MindMap::Point origin=node.position;
            if(node.parent)
                if(const auto parent=state.document.nodes.find(*node.parent);
                    parent!=state.document.nodes.end())
                    origin={parent->second.position.x+parent->second.geometry.width/2,
                        parent->second.position.y+parent->second.geometry.height/2};
            state.presentationFrom.emplace(id,origin);
            state.appearingNode=id;visibleChange=true;
        }
    }
    if(!visibleChange)return;
    state.presentationViewportFrom=before.viewport;
    state.presentationMotion.Start(0.0,1.0,Standalone::UIMotion::NowMilliseconds(),
        UIMotion::LayoutPreset.durationMilliseconds,UIMotion::LayoutPreset.easing,
        MotionPreference());
    MaintainMotionTimer(window,state);
}

void BeginSelectionFeedback(HWND window,State& state)
{
    state.selectionFeedback.Start(0.0,1.0,Standalone::UIMotion::NowMilliseconds(),
        UIMotion::SelectionPreset.durationMilliseconds,
        UIMotion::SelectionPreset.easing,MotionPreference());
    MaintainMotionTimer(window,state);InvalidateRect(window,nullptr,FALSE);
}

void LayoutToolbar(HWND window,State& state)
{
    auto px=[&](int n){return MulDiv(n,GetDpiForWindow(window),96);};
    RECT client{};GetClientRect(window,&client);
    const int side=px(Workflow::WorkspaceUI::Current::metrics.controlHeight<30?36:40);
    const int margin=px(12),gap=px(3),step=side+gap;
    state.toolbarHeight=side+px(10);
    const auto area=ResolveWorkspaceLayout(window,state).canvasViewport;
    const int x=state.dockRight?area.right-margin-side:margin;
    int y=area.top+margin;
    state.separators.clear();
    const int bottom=area.bottom-margin-step;
    std::map<int,RECT> positions;
    auto place=[&](int id,int left,int top){
        if(left>=0&&left+side<=client.right&&top+side<=client.bottom)
            positions[id]={left,top,left+side,top+side};
    };
    place(IdUndo,margin,px(5));place(IdRedo,margin+step,px(5));
    place(IdProperties,client.right-margin-side,px(5));
    state.rail={x-gap,y-gap,x+side+gap,y-gap};
    if(!state.folded)
    {
        for(int id:{IdSelect,IdPanTool,IdRoot,IdChild,IdLink,IdRename,IdImportImage,
            IdGroup,IdAlignLeft,IdLayout,IdSearch})
        {
            const bool split=id==IdRoot||id==IdRename||id==IdGroup||id==IdSearch;
            if(y+3*step+(split?px(8):0)>bottom)break;
            if(split){state.separators.push_back(y+px(2));y+=px(8);}
            place(id,x,y);y+=step;
        }
        if(y+2*step<=bottom){place(IdKeys,x,y);y+=step;}
    }
    if(y+side<=bottom&&x>=gap){place(IdToolbarOverflow,x,y);state.rail.bottom=y+step;}
    else {state.rail={};place(IdToolbarOverflow,margin+2*step,px(5));}
    if(area.Width()>4*step+2*margin&&bottom>=area.top+margin)
    {
        int right=area.right-margin;
        for(int id:{IdFit,IdZoomIn,IdResetZoom,IdZoomOut})
        {place(id,right-side,area.bottom-margin-side);right-=step;}
    }
    HDWP batch=BeginDeferWindowPos(static_cast<int>(state.toolbar.size()+2));
    auto move=[&](HWND control,RECT r){
        const bool visible=!IsRectEmpty(&r);
        const UINT flags=SWP_NOACTIVATE|SWP_NOZORDER|(visible?SWP_SHOWWINDOW:SWP_HIDEWINDOW|SWP_NOMOVE|SWP_NOSIZE);
        if(batch)batch=DeferWindowPos(batch,control,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,flags);
        else SetWindowPos(control,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,flags);
    };
    state.visibleToolbarCount=positions.size()-positions.count(IdToolbarOverflow);
    for(auto control:state.toolbar)move(control,positions[GetDlgCtrlID(control)]);
    move(state.toolbarOverflow,positions[IdToolbarOverflow]);
    const int end=client.right-margin-step,start=(std::max)(margin+3*step,end-px(290));
    move(state.search,end-start>px(70)?RECT{start,px(8),end,state.toolbarHeight-px(8)}:RECT{});
    if(batch)EndDeferWindowPos(batch);
    LayoutInspector(window,state);
    PositionActiveEditor(state);
}

MindMapWorkspaceLayout ResolveWorkspaceLayout(HWND window,const State& state)
{
    RECT client{};GetClientRect(window,&client);
    auto result=CalculateMindMapWorkspaceLayout(
        {client.left,client.top,client.right,client.bottom},
        state.toolbarHeight,state.inspectorReveal.Current(),
        static_cast<int>(GetDpiForWindow(window)));
    const int reserved=MulDiv(70,static_cast<int>(GetDpiForWindow(window)),96);
    result.canvasViewport.bottom=(std::max)(result.canvasViewport.top,
        result.canvasViewport.bottom-reserved);
    return result;
}

void LayoutInspector(HWND window,State& state)
{
#ifdef BASICS_MINDMAP_RUNTIME_TESTING
    ++g_renderingDiagnostics.layoutCalls;
#endif
    using Placement=State::NativeControlPlacement;
    std::array<Placement,40> desired{};
    const auto sameRect=[](const RECT& left,const RECT& right)
    {return left.left==right.left&&left.top==right.top&&
        left.right==right.right&&left.bottom==right.bottom;};
    const auto commitPlacements=[&]()
    {
        struct Operation{std::size_t index{};bool bounds=false,visibility=false;};
        std::vector<Operation> operations;
        bool regionChangedAny=false;
        for(std::size_t index=0;index<desired.size();++index)
        {
            auto& next=desired[index];const auto& previous=state.inspectorPlacements[index];
            if(!next.visible)
            {next.bounds=previous.bounds;next.clip=previous.clip;next.clipped=previous.clipped;}
            const bool boundsChanged=next.visible&&
                (!previous.initialized||!sameRect(next.bounds,previous.bounds));
            const bool visibilityChanged=!previous.initialized?
                next.visible:next.visible!=previous.visible;
            const bool regionChanged=next.visible&&(!previous.initialized||
                next.clipped!=previous.clipped||!sameRect(next.clip,previous.clip));
            if(regionChanged)
            {
                regionChangedAny=true;
                HRGN region=next.clipped?CreateRectRgn(next.clip.left,next.clip.top,
                    next.clip.right,next.clip.bottom):nullptr;
                if(SetWindowRgn(state.inspector[index],region,FALSE)==0&&region)
                    DeleteObject(region);
            }
            if(boundsChanged||visibilityChanged)
                operations.push_back({index,boundsChanged,visibilityChanged});
            next.initialized=true;
        }
        HDWP batch=operations.empty()?nullptr:
            BeginDeferWindowPos(static_cast<int>(operations.size()));
        bool deferred=batch!=nullptr;
        if(deferred)for(const auto& operation:operations)
        {
            const auto& placement=desired[operation.index];
            UINT flags=SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOREDRAW;
            if(!operation.bounds)flags|=SWP_NOMOVE|SWP_NOSIZE;
            if(operation.visibility)flags|=placement.visible?SWP_SHOWWINDOW:SWP_HIDEWINDOW;
            batch=DeferWindowPos(batch,state.inspector[operation.index],nullptr,
                placement.bounds.left,placement.bounds.top,
                placement.bounds.right-placement.bounds.left,
                placement.bounds.bottom-placement.bounds.top,flags);
            if(!batch){deferred=false;break;}
        }
        if(deferred)deferred=EndDeferWindowPos(batch)!=FALSE;
        if(!deferred)for(const auto& operation:operations)
        {
            const auto& placement=desired[operation.index];
            UINT flags=SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOREDRAW;
            if(!operation.bounds)flags|=SWP_NOMOVE|SWP_NOSIZE;
            if(operation.visibility)flags|=placement.visible?SWP_SHOWWINDOW:SWP_HIDEWINDOW;
            SetWindowPos(state.inspector[operation.index],nullptr,
                placement.bounds.left,placement.bounds.top,
                placement.bounds.right-placement.bounds.left,
                placement.bounds.bottom-placement.bounds.top,flags);
        }
#ifdef BASICS_MINDMAP_RUNTIME_TESTING
        for(const auto& operation:operations)
        {if(operation.bounds)++g_renderingDiagnostics.childPositionCalls;
         if(operation.visibility)++g_renderingDiagnostics.childVisibilityCalls;}
#endif
        state.inspectorPlacements=desired;
        if(!operations.empty()||regionChangedAny)
            RedrawWindow(window,nullptr,nullptr,
                RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_NOERASE);
    };

    const auto workspace=ResolveWorkspaceLayout(window,state);const UINT dpi=GetDpiForWindow(window);
    const int margin=MulDiv(10,static_cast<int>(dpi),96),gap=MulDiv(8,static_cast<int>(dpi),96);
    const bool visible=state.inspectorReveal.Current()>0.001&&workspace.inspectorPanel.Width()>0;
    const int x=workspace.inspectorContentViewport.left;
    const int width=workspace.inspectorContentViewport.Width();
    if(!visible){commitPlacements();return;}
    const int row=MulDiv(Workflow::WorkspaceUI::Current::metrics.controlHeight,static_cast<int>(dpi),96),label=MulDiv(20,static_cast<int>(dpi),96);
    const int viewportTop=workspace.inspectorContentViewport.top;
    const int viewportBottom=workspace.inspectorContentViewport.bottom;
    int y=viewportTop-state.inspectorScroll;
    bool measuring=false;int sectionClipBottom=(std::numeric_limits<int>::max)();
    const auto place=[&](int index,int left,int top,int controlWidth,int height)
    {
        if(measuring)return;
        const int visibleTop=(std::max)(top,viewportTop);
        const int visibleBottom=(std::min)({top+height,viewportBottom,sectionClipBottom});
        if(visibleBottom<=visibleTop)return;
        auto& placement=desired[static_cast<std::size_t>(index)];
        placement.visible=true;placement.bounds={left,top,left+controlWidth,top+height};
        placement.clip={0,visibleTop-top,controlWidth,visibleBottom-top};
        placement.clipped=visibleTop!=top||visibleBottom!=top+height;
    };
    const auto section=[&](int header,int sectionIndex,const std::function<void()>& body)
    {
        sectionClipBottom=(std::numeric_limits<int>::max)();
        place(header,x,y,width,row);y+=row+gap/2;
        const int bodyStart=y;measuring=true;body();const int fullEnd=y;
        y=bodyStart;measuring=false;
        const int visibleHeight=static_cast<int>(std::lround(
            (fullEnd-bodyStart)*state.sectionReveal[sectionIndex].Current()));
        sectionClipBottom=bodyStart+visibleHeight;body();
        y=bodyStart+visibleHeight;sectionClipBottom=(std::numeric_limits<int>::max)();
    };
    const int tabWidth=width/2;
    place(25,x,y,tabWidth,row);place(26,x+tabWidth,y,width-tabWidth,row);y+=row+gap;
    place(0,x,y,width,label);y+=label+gap;
    if(state.inspectorMode==InspectorMode::Node)
    {
        section(18,0,[&](){place(2,x,y,width,label);y+=label+gap/2;place(3,x,y,width,row);y+=row+gap;
            place(4,x,y,width,label);y+=label+gap/2;place(5,x,y,width,row);y+=row+gap;});
        section(19,1,[&]()
        {const int half=(width-gap)/2,labelWidth=MulDiv(20,static_cast<int>(dpi),96);
         place(27,x,y,labelWidth,row);place(6,x+labelWidth,y,half-labelWidth,row);
         place(28,x+half+gap,y,labelWidth,row);place(7,x+half+gap+labelWidth,y,half-labelWidth,row);y+=row+gap;
         place(29,x,y,labelWidth,row);place(8,x+labelWidth,y,half-labelWidth,row);
         place(30,x+half+gap,y,labelWidth,row);place(9,x+half+gap+labelWidth,y,half-labelWidth,row);y+=row+gap;});
        section(20,2,[&]()
        {const int third=(width-gap*2)/3;for(int index=10;index<13;++index)place(index,x+(index-10)*(third+gap),y,third,row);y+=row+gap;
         const int half=(width-gap)/2;
         place(34,x,y,half,row);place(35,x+half+gap,y,width-half-gap,row);y+=row+gap;
         place(38,x,y,half,row);place(39,x+half+gap,y,width-half-gap,row);y+=row+gap;
         place(36,x,y,half,row);place(37,x+half+gap,y,width-half-gap,row);y+=row+gap;
         const int numericLabel=MulDiv(88,static_cast<int>(dpi),96);
         for(int index=13;index<16;++index)
         {place(31+(index-13),x,y,numericLabel,row);place(index,x+numericLabel,y,width-numericLabel,row);y+=row+gap;}
         place(16,x,y,width,row);y+=row+gap;
         const bool tableSelection=state.selected&&state.document.nodes.contains(*state.selected)&&
             state.document.nodes.at(*state.selected).contentType==MindMap::ContentType::Table;
         if(tableSelection){place(17,x,y,width,row);y+=row+gap;}});
    }
    else
    {
        section(18,0,[&]()
        {
            place(2,x,y,width,label);y+=label+gap/2;place(3,x,y,width,row);y+=row+gap;
            if(state.inspectorMode==InspectorMode::Global){place(23,x,y,width,row);y+=row+gap;place(24,x,y,width,row);y+=row+gap;}
        });
        section(20,2,[&]()
        {
            place(4,x,y,width,label);y+=label+gap/2;place(5,x,y,width,row);y+=row+gap;
            place(6,x,y,width,row);y+=row+gap;place(16,x,y,width,row);y+=row+gap;
            place(17,x,y,width,row);y+=row+gap;place(10,x,y,width,row);y+=row+gap;
            if(state.inspectorMode==InspectorMode::Connector){place(21,x,y,width,row);y+=row+gap;}
            place(22,x,y,width,row);y+=row+gap;
        });
    }
    place(1,x,y,width,row);y+=row+margin;
    state.inspectorContentHeight=y+state.inspectorScroll-viewportTop;
    const int maximum=(std::max)(0,state.inspectorContentHeight-(viewportBottom-viewportTop));
    const int clamped=std::clamp(state.inspectorScroll,0,maximum);
    if(clamped!=state.inspectorScroll)
    {state.inspectorScroll=clamped;LayoutInspector(window,state);return;}
    commitPlacements();
}

bool Composing(HWND edit,UINT message)
{
    constexpr auto key=L"BasicS.Map.Composing";
    if(message==WM_IME_STARTCOMPOSITION)SetPropW(edit,key,edit);
    if(message==WM_IME_ENDCOMPOSITION||message==WM_KILLFOCUS||message==WM_NCDESTROY)RemovePropW(edit,key);
    return GetPropW(edit,key)!=nullptr;
}
LRESULT CALLBACK InspectorEditProcedure(HWND edit,UINT message,WPARAM wParam,
    LPARAM lParam,UINT_PTR subclassId,DWORD_PTR)
{
    if(!Composing(edit,message)&&message==WM_KEYDOWN&&(wParam==VK_RETURN||wParam==VK_ESCAPE))
    {
        const HWND parent=GetParent(edit);
        if(wParam==VK_ESCAPE)
        {
            if(auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(parent,GWLP_USERDATA)))
                UpdateInspector(parent,*state);
        }
        SetFocus(parent);return 0;
    }
    if(message==WM_NCDESTROY)RemoveWindowSubclass(edit,InspectorEditProcedure,subclassId);
    return DefSubclassProc(edit,message,wParam,lParam);
}
void SetNumber(HWND control,double value)
{wchar_t text[64]{};swprintf_s(text,L"%.2f",value);SetWindowTextW(control,text);}
void UpdateInspector(HWND window,State& state)
{
    NormalizeSelection(state);state.updatingInspector=true;
    for(auto button:state.toolbar)
    {
        const int id=GetDlgCtrlID(button);
        bool enabled=true;
        if(id==IdChild||id==IdRename||id==IdImportImage)enabled=state.selected.has_value();
        if(id==IdAlignLeft||id==IdGroup)enabled=state.selectedNodes.size()>1;
        if(id==IdLink)enabled=state.document.nodes.size()>=2;
        if(id==IdUndo)enabled=state.live->CanUndo();
        if(id==IdRedo)enabled=state.live->CanRedo();
        if((IsWindowEnabled(button)!=FALSE)!=enabled)EnableWindow(button,enabled);
    }
    const bool connector=!state.selectedReferenceLinks.empty()||!state.selectedParentEdges.empty();
    const bool hasIndividual=connector||!state.selectedNodes.empty();
    state.inspectorMode=state.inspectorGlobalScope||!hasIndividual?InspectorMode::Global:
        (connector?InspectorMode::Connector:InspectorMode::Node);
    const double scopeTarget=state.inspectorMode==InspectorMode::Global?0.0:1.0;
    if(std::abs(state.scopeIndicator.Target()-scopeTarget)>0.001)
    {
        state.scopeIndicator.Retarget(scopeTarget,
            Standalone::UIMotion::NowMilliseconds(),
            UIMotion::SelectionPreset.durationMilliseconds,
            UIMotion::SelectionPreset.easing,MotionPreference());
        MaintainMotionTimer(window,state);
    }
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    SetWindowTextW(state.inspector[25],zh?L"\u5168\u57df":L"Global");
    SetWindowTextW(state.inspector[26],zh?L"\u500b\u5225":L"Individual");
    SendMessageW(state.inspector[25],BM_SETCHECK,state.inspectorMode==InspectorMode::Global?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(state.inspector[26],BM_SETCHECK,state.inspectorMode!=InspectorMode::Global?BST_CHECKED:BST_UNCHECKED,0);
    EnableWindow(state.inspector[26],hasIndividual);
    const auto sectionText=[&](int section,const wchar_t* en,const wchar_t* tc)
    {return std::wstring(zh?tc:en);};
    const auto generalText=sectionText(0,L"General",L"\u4e00\u822c");
    const auto geometryText=sectionText(1,L"Geometry",L"\u5e7e\u4f55");
    const auto appearanceText=sectionText(2,L"Appearance",L"\u5916\u89c0");
    SetWindowTextW(state.inspector[18],generalText.c_str());SetWindowTextW(state.inspector[19],geometryText.c_str());
    SetWindowTextW(state.inspector[20],appearanceText.c_str());
    SetWindowTextW(state.inspector[21],zh?L"\u91cd\u8a2d\u9078\u53d6\u9023\u63a5\u7dda\u8986\u5beb":L"Reset selected overrides");
    SetWindowTextW(state.inspector[22],zh?L"\u6e05\u9664\u5168\u90e8\u500b\u5225\u8986\u5beb":L"Reset all overrides");
    SetWindowTextW(state.inspector[23],zh?L"\u986f\u793a\u9ede\u72c0\u7db2\u683c":L"Show dot grid");
    const auto repopulate=[](HWND combo,std::initializer_list<const wchar_t*> labels)
    {SendMessageW(combo,CB_RESETCONTENT,0,0);for(const auto label:labels)
        SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label));};
    if(state.inspectorMode==InspectorMode::Node&&state.selected)
    {
        SetWindowTextW(state.inspector[2],zh?L"\u5167\u5bb9\u985e\u578b":L"Content type");
        SetWindowTextW(state.inspector[4],zh?L"\u5f62\u72c0":L"Shape");
        SetWindowTextW(state.inspector[10],zh?L"\u586b\u6eff\u8272":L"Fill");
        SetWindowTextW(state.inspector[11],zh?L"\u908a\u6846\u8272":L"Border");
        SetWindowTextW(state.inspector[12],zh?L"\u6587\u5b57\u8272":L"Text");
        SetWindowTextW(state.inspector[17],zh?L"\u7b2c\u4e00\u5217\u70ba\u6a19\u984c\u5217":L"First row is header");
        const wchar_t* numericEn[]{L"X",L"Y",L"W",L"H",L"Border",L"Radius",L"Font"};
        const wchar_t* numericZh[]{L"X",L"Y",L"\u5bec",L"\u9ad8",L"\u908a\u6846",L"\u5713\u89d2",L"\u5b57\u865f"};
        for(int index=27;index<34;++index)SetWindowTextW(state.inspector[index],(zh?numericZh:numericEn)[index-27]);
        if(const auto found=state.document.nodes.find(*state.selected);found!=state.document.nodes.end())
        {
            repopulate(state.inspector[3],zh?std::initializer_list<const wchar_t*>{L"\u6587\u5b57",L"\u8868\u683c",L"\u5716\u7247",L"\u5bb9\u5668"}:
                std::initializer_list<const wchar_t*>{L"Text",L"Table",L"Image",L"Container"});
            repopulate(state.inspector[5],zh?std::initializer_list<const wchar_t*>{L"\u77e9\u5f62",L"\u5713\u89d2\u77e9\u5f62",L"\u83f1\u5f62",L"\u6a62\u5713",L"\u81a0\u56ca\u5f62",L"\u7d14\u6587\u5b57"}:
                std::initializer_list<const wchar_t*>{L"Rectangle",L"Rounded rectangle",L"Diamond",L"Ellipse",L"Capsule",L"Plain text"});
            repopulate(state.inspector[16],zh?std::initializer_list<const wchar_t*>{L"\u9760\u5de6",L"\u7f6e\u4e2d",L"\u9760\u53f3"}:
                std::initializer_list<const wchar_t*>{L"Left",L"Center",L"Right"});
            SendMessageW(state.inspector[3],CB_SETCURSEL,static_cast<WPARAM>(found->second.contentType),0);
            SendMessageW(state.inspector[5],CB_SETCURSEL,static_cast<WPARAM>(found->second.shape),0);
            SetNumber(state.inspector[6],found->second.position.x);SetNumber(state.inspector[7],found->second.position.y);
            SetNumber(state.inspector[8],found->second.geometry.width);SetNumber(state.inspector[9],found->second.geometry.height);
            state.inspectorStyle=found->second.style;
            SetWindowTextW(state.inspector[34],zh?L"\u6f38\u5c64":L"Gradient");
            SetWindowTextW(state.inspector[35],zh?L"\u7d42\u9ede\u8272":L"End color");
            SetWindowTextW(state.inspector[36],zh?L"\u9806\u6642\u91dd\u89d2\u5ea6 (\u00b0)":L"Clockwise (\u00b0)");
            SendMessageW(state.inspector[34],BM_SETCHECK,state.inspectorStyle.gradient?BST_CHECKED:BST_UNCHECKED,0);
            SetWindowTextW(state.inspector[38],state.inspectorStyle.gradient?
                (zh?L"\u8d77\u9ede\u900f\u660e":L"Fade start"):zh?L"\u586b\u8272\u900f\u660e":L"Transparent");
            SetWindowTextW(state.inspector[39],zh?L"\u7d42\u9ede\u900f\u660e":L"Fade end");
            SendMessageW(state.inspector[38],BM_SETCHECK,state.inspectorStyle.transparentStart?BST_CHECKED:BST_UNCHECKED,0);
            SendMessageW(state.inspector[39],BM_SETCHECK,state.inspectorStyle.transparentEnd?BST_CHECKED:BST_UNCHECKED,0);
            SetDlgItemInt(window,IdGradientAngle,state.inspectorStyle.gradientDegrees,FALSE);
            SetNumber(state.inspector[13],found->second.style.borderWidth);
            SetNumber(state.inspector[14],found->second.style.cornerRadius);
            SetNumber(state.inspector[15],found->second.style.fontSize);
            SendMessageW(state.inspector[16],CB_SETCURSEL,static_cast<WPARAM>(found->second.style.alignment),0);
            SendMessageW(state.inspector[17],BM_SETCHECK,found->second.table.headerRow?BST_CHECKED:BST_UNCHECKED,0);
            if(state.selectedNodes.size()>1)
            {
                const auto content=found->second.contentType;
                const auto shape=found->second.shape;
                const bool sameContent=std::all_of(state.selectedNodes.begin(),state.selectedNodes.end(),[&](const auto& id){return state.document.nodes.at(id).contentType==content;});
                const bool sameShape=std::all_of(state.selectedNodes.begin(),state.selectedNodes.end(),[&](const auto& id){return state.document.nodes.at(id).shape==shape;});
                if(!sameContent)SendMessageW(state.inspector[3],CB_SETCURSEL,-1,0);
                if(!sameShape)SendMessageW(state.inspector[5],CB_SETCURSEL,-1,0);
                const auto sameValue=[&](auto member)
                {const auto value=found->second.*member;return std::all_of(state.selectedNodes.begin(),state.selectedNodes.end(),
                    [&](const auto& id){return state.document.nodes.at(id).*member==value;});};
                if(!sameValue(&MindMap::Node::position))
                {SetWindowTextW(state.inspector[6],L"");SetWindowTextW(state.inspector[7],L"");}
                const auto sameGeometry=[&](auto member)
                {const auto value=found->second.geometry.*member;return std::all_of(state.selectedNodes.begin(),state.selectedNodes.end(),
                    [&](const auto& id){return state.document.nodes.at(id).geometry.*member==value;});};
                if(!sameGeometry(&MindMap::Geometry::width))SetWindowTextW(state.inspector[8],L"");
                if(!sameGeometry(&MindMap::Geometry::height))SetWindowTextW(state.inspector[9],L"");
                const auto sameStyle=[&](auto member)
                {const auto value=found->second.style.*member;return std::all_of(state.selectedNodes.begin(),state.selectedNodes.end(),
                    [&](const auto& id){return state.document.nodes.at(id).style.*member==value;});};
                if(!sameStyle(&MindMap::NodeStyle::borderWidth))SetWindowTextW(state.inspector[13],L"");
                if(!sameStyle(&MindMap::NodeStyle::cornerRadius))SetWindowTextW(state.inspector[14],L"");
                if(!sameStyle(&MindMap::NodeStyle::fontSize))SetWindowTextW(state.inspector[15],L"");
                if(!sameStyle(&MindMap::NodeStyle::alignment))SendMessageW(state.inspector[16],CB_SETCURSEL,-1,0);
                if(!sameStyle(&MindMap::NodeStyle::gradient))SendMessageW(state.inspector[34],BM_SETCHECK,BST_INDETERMINATE,0);
                if(!sameStyle(&MindMap::NodeStyle::transparentStart))SendMessageW(state.inspector[38],BM_SETCHECK,BST_INDETERMINATE,0);
                if(!sameStyle(&MindMap::NodeStyle::transparentEnd))SendMessageW(state.inspector[39],BM_SETCHECK,BST_INDETERMINATE,0);
                if(!sameStyle(&MindMap::NodeStyle::gradientDegrees))SetWindowTextW(state.inspector[37],L"");
                if(!sameStyle(&MindMap::NodeStyle::gradientEnd))SetWindowTextW(state.inspector[35],zh?L"\u6df7\u5408":L"Mixed");
                if(!sameStyle(&MindMap::NodeStyle::fillColor))SetWindowTextW(state.inspector[10],zh?L"\u586b\u6eff\uff1a\u6df7\u5408":L"Fill: Mixed");
                if(!sameStyle(&MindMap::NodeStyle::borderColor))SetWindowTextW(state.inspector[11],zh?L"\u908a\u6846\uff1a\u6df7\u5408":L"Border: Mixed");
                if(!sameStyle(&MindMap::NodeStyle::textColor))SetWindowTextW(state.inspector[12],zh?L"\u6587\u5b57\uff1a\u6df7\u5408":L"Text: Mixed");
            }
        }
    }
    else
    {
        SetWindowTextW(state.inspector[2],zh?L"\u8def\u7531":L"Routing");
        SetWindowTextW(state.inspector[4],zh?L"\u7dda\u578b":L"Line pattern");
        SetWindowTextW(state.inspector[10],zh?L"\u7dda\u689d\u984f\u8272":L"Line color");
        SetWindowTextW(state.inspector[17],zh?L"\u7bad\u982d":L"Arrowhead");
        SendMessageW(state.inspector[6],EM_SETCUEBANNER,TRUE,reinterpret_cast<LPARAM>(zh?L"\u7dda\u5bec":L"Line width"));
        repopulate(state.inspector[3],zh?std::initializer_list<const wchar_t*>{L"\u76f4\u7dda",L"\u8c9d\u6c0f\u66f2\u7dda",L"\u76f4\u89d2\u6298\u7dda"}:
            std::initializer_list<const wchar_t*>{L"Straight",L"Bezier",L"Orthogonal"});
        repopulate(state.inspector[5],zh?std::initializer_list<const wchar_t*>{L"\u5be6\u7dda",L"\u865b\u7dda",L"\u9ede\u7dda"}:
            std::initializer_list<const wchar_t*>{L"Solid",L"Dash",L"Dot"});
        repopulate(state.inspector[16],zh?std::initializer_list<const wchar_t*>{L"\u81ea\u52d5\u9328\u9ede",L"\u4e0a",L"\u4e0b",L"\u5de6",L"\u53f3"}:
            std::initializer_list<const wchar_t*>{L"Automatic anchors",L"Top",L"Bottom",L"Left",L"Right"});
        if(state.inspectorMode==InspectorMode::Connector)
        {
            state.inspectorConnectorStyle=!state.selectedReferenceLinks.empty()?
                state.document.referenceLinks.at(*state.selectedReferenceLinks.begin()).style:
                state.document.EffectiveParentConnector(*state.selectedParentEdges.begin());
        }
        else state.inspectorConnectorStyle=state.document.parentConnector;
        const auto styles=[&]()
        {std::vector<MindMap::ConnectorStyle> result;for(const auto& id:state.selectedReferenceLinks)result.push_back(state.document.referenceLinks.at(id).style);
         for(const auto& id:state.selectedParentEdges)result.push_back(state.document.EffectiveParentConnector(id));
         if(result.empty())result.push_back(state.document.parentConnector);return result;}();
        const auto same=[&](auto member){return std::all_of(styles.begin()+1,styles.end(),[&](const auto& style){return style.*member==styles.front().*member;});};
        SendMessageW(state.inspector[3],CB_SETCURSEL,same(&MindMap::ConnectorStyle::routing)?static_cast<WPARAM>(styles.front().routing):-1,0);
        SendMessageW(state.inspector[5],CB_SETCURSEL,same(&MindMap::ConnectorStyle::dash)?static_cast<WPARAM>(styles.front().dash):-1,0);
        if(same(&MindMap::ConnectorStyle::width))SetNumber(state.inspector[6],styles.front().width);else SetWindowTextW(state.inspector[6],L"");
        const bool anchorsSame=same(&MindMap::ConnectorStyle::sourceAnchor)&&same(&MindMap::ConnectorStyle::targetAnchor)&&
            styles.front().sourceAnchor==styles.front().targetAnchor;
        SendMessageW(state.inspector[16],CB_SETCURSEL,anchorsSame?static_cast<WPARAM>(styles.front().sourceAnchor):-1,0);
        SendMessageW(state.inspector[17],BM_SETCHECK,same(&MindMap::ConnectorStyle::arrowhead)?
            (styles.front().arrowhead?BST_CHECKED:BST_UNCHECKED):BST_INDETERMINATE,0);
        SendMessageW(state.inspector[23],BM_SETCHECK,state.document.showGrid?BST_CHECKED:BST_UNCHECKED,0);
        repopulate(state.inspector[24],zh?
            std::initializer_list<const wchar_t*>{L"\u5411\u53f3",L"\u5411\u5de6",L"\u5411\u4e0b",L"\u5411\u4e0a",L"\u96d9\u5074",L"\u653e\u5c04",L"\u81ea\u7531"}:
            std::initializer_list<const wchar_t*>{L"Rightward",L"Leftward",L"Downward",L"Upward",L"Bilateral",L"Radial",L"Freeform"});
        SendMessageW(state.inspector[24],CB_SETCURSEL,static_cast<WPARAM>(state.document.layoutMode),0);
    }
    if(state.inspectorMode==InspectorMode::Global)SetWindowTextW(state.inspector[0],zh?L"\u5168\u57df\u8a2d\u5b9a":L"Global Settings");
    else if(state.inspectorMode==InspectorMode::Connector)
    {const auto count=state.selectedReferenceLinks.size()+state.selectedParentEdges.size();
     const std::wstring title=(zh?L"\u500b\u5225\u9023\u63a5\u7dda ":L"Individual Connectors ")+std::to_wstring(count);SetWindowTextW(state.inspector[0],title.c_str());}
    else if(state.selectedNodes.size()>1)
    {const std::wstring label=(zh?L"\u5df2\u9078\u53d6 ":L"Selected ")+std::to_wstring(state.selectedNodes.size())+(zh?L" \u500b\u7bc0\u9ede":L" nodes");SetWindowTextW(state.inspector[0],label.c_str());}
    else SetWindowTextW(state.inspector[0],zh?L"\u7bc0\u9ede\u5c6c\u6027":L"Node Properties");
    if(state.inspectorMode==InspectorMode::Node&&state.selected&&state.selectedNodes.size()==1){
        auto it=state.document.nodes.find(*state.selected);
        if(it!=state.document.nodes.end()&&it->second.shape!=MindMap::NodeShape::PlainText&&
           it->second.contentType==MindMap::ContentType::Text){
            const auto& style=it->second.style;
            if(style.transparentStart||(style.gradient&&style.transparentEnd)){
                SetWindowTextW(state.inspector[0],zh?L"\u900f\u660e\u586b\u8272 \xb7 \u6587\u5b57\u5c0d\u6bd4\u4f9d\u80cc\u666f\u800c\u5b9a":L"Transparent \xb7 contrast varies");
            }else{
            double ratio=MindMap::SampledContrast(style);
            wchar_t caption[120]{};
            swprintf_s(caption,zh?L"\u7bc0\u9ede \u00b7 \u6587\u5b57\u5c0d\u6bd4\u7d04 %.2f:1%s":L"Node \u00b7 contrast ~%.2f:1%s",ratio,
                ratio<4.5?(zh?L" \u00b7 \u504f\u4f4e":L" \u00b7 low"):L"");
            SetWindowTextW(state.inspector[0],caption);
            }
        }
    }
    const bool multiple=state.selectedNodes.size()>1;
    for(int index=1;index<17;++index)EnableWindow(state.inspector[index],state.inspectorMode!=InspectorMode::Node||!multiple);
    if(state.inspectorMode==InspectorMode::Node&&multiple)
    {for(int index:std::array{1,3,5,6,7,8,9,10,11,12,13,14,15,16})EnableWindow(state.inspector[index],TRUE);}
    EnableWindow(state.inspector[17],state.inspectorMode!=InspectorMode::Node||(!multiple&&state.selected&&state.document.nodes.at(*state.selected).contentType==MindMap::ContentType::Table));
    state.inspectorDirty=DirtyNone;state.updatingInspector=false;
    LayoutInspector(window,state);
}
std::optional<double> ReadNumber(HWND control)
{
    wchar_t text[128]{};GetWindowTextW(control,text,static_cast<int>(std::size(text)));
    wchar_t* end=nullptr;const double value=std::wcstod(text,&end);
    if(end==text||*end!=L'\0'||!std::isfinite(value))return std::nullopt;return value;
}
bool ApplyInspector(HWND window,State& state)
{
    if(state.inspectorMode!=InspectorMode::Node)
    {
        const auto before=state.document;auto candidate=state.document;bool changed=false;
        const auto routing=SendMessageW(state.inspector[3],CB_GETCURSEL,0,0);
        const auto dash=SendMessageW(state.inspector[5],CB_GETCURSEL,0,0);
        const auto anchor=SendMessageW(state.inspector[16],CB_GETCURSEL,0,0);
        const auto width=ReadNumber(state.inspector[6]);
        const auto arrow=SendMessageW(state.inspector[17],BM_GETCHECK,0,0);
        auto applyStyle=[&](MindMap::ConnectorStyle& style)
        {
            if((state.inspectorDirty&DirtyPrimary)&&routing>=0){const auto value=static_cast<MindMap::ConnectionRouting>(routing);changed=style.routing!=value||changed;style.routing=value;}
            if((state.inspectorDirty&DirtySecondary)&&dash>=0){const auto value=static_cast<MindMap::LineDash>(dash);changed=style.dash!=value||changed;style.dash=value;}
            if((state.inspectorDirty&DirtyWidth)&&width){changed=style.width!=*width||changed;style.width=*width;}
            if((state.inspectorDirty&DirtyAnchor)&&anchor>=0){const auto value=static_cast<MindMap::ConnectorAnchor>(anchor);changed=style.sourceAnchor!=value||style.targetAnchor!=value||changed;style.sourceAnchor=value;style.targetAnchor=value;}
            if((state.inspectorDirty&DirtyToggle)&&arrow!=BST_INDETERMINATE){const bool value=arrow==BST_CHECKED;changed=style.arrowhead!=value||changed;style.arrowhead=value;}
            if(state.inspectorDirty&DirtyColor){changed=style.color!=state.inspectorConnectorStyle.color||changed;style.color=state.inspectorConnectorStyle.color;}
        };
        if(state.inspectorMode==InspectorMode::Global)
        {
            applyStyle(candidate.parentConnector);
            if(state.inspectorDirty&DirtyGrid){const bool value=SendMessageW(state.inspector[23],BM_GETCHECK,0,0)==BST_CHECKED;changed=candidate.showGrid!=value||changed;candidate.showGrid=value;}
            const auto layout=SendMessageW(state.inspector[24],CB_GETCURSEL,0,0);
            if((state.inspectorDirty&DirtyLayout)&&layout>=0&&layout<=6){const auto value=static_cast<MindMap::LayoutMode>(layout);changed=candidate.layoutMode!=value||changed;candidate.layoutMode=value;}
        }
        else
        {
            for(const auto& id:state.selectedReferenceLinks)applyStyle(candidate.referenceLinks.at(id).style);
            for(const auto& id:state.selectedParentEdges)
            {
                auto& overrides=candidate.parentConnectorOverrides[id];const auto effective=candidate.EffectiveParentConnector(id);
                if((state.inspectorDirty&DirtyPrimary)&&routing>=0){const auto value=static_cast<MindMap::ConnectionRouting>(routing);if(effective.routing!=value){overrides.routing=value;changed=true;}}
                if((state.inspectorDirty&DirtySecondary)&&dash>=0){const auto value=static_cast<MindMap::LineDash>(dash);if(effective.dash!=value){overrides.dash=value;changed=true;}}
                if((state.inspectorDirty&DirtyWidth)&&width&&effective.width!=*width){overrides.width=*width;changed=true;}
                if((state.inspectorDirty&DirtyAnchor)&&anchor>=0){const auto value=static_cast<MindMap::ConnectorAnchor>(anchor);if(effective.sourceAnchor!=value||effective.targetAnchor!=value){overrides.sourceAnchor=value;overrides.targetAnchor=value;changed=true;}}
                if((state.inspectorDirty&DirtyToggle)&&arrow!=BST_INDETERMINATE&&effective.arrowhead!=(arrow==BST_CHECKED)){overrides.arrowhead=arrow==BST_CHECKED;changed=true;}
                if((state.inspectorDirty&DirtyColor)&&effective.color!=state.inspectorConnectorStyle.color){overrides.color=state.inspectorConnectorStyle.color;changed=true;}
            }
        }
        if(!changed||!candidate.IsValid())return false;state.document=std::move(candidate);
        const bool result=CommitMutation(window,state,before,state.inspectorMode==InspectorMode::Global?
            "Edit Mind Map global settings":"Edit Mind Map connector overrides");
        UpdateInspector(window,state);return result;
    }
    if(state.inspectorDirty&DirtyAngle){
        auto angle=ReadNumber(state.inspector[37]);
        if(!angle||!std::isfinite(*angle)||std::trunc(*angle)!=*angle||std::abs(*angle)>360000){
            MessageBeep(MB_ICONWARNING);
            UpdateInspector(window,state);
            return false;
        }
        state.inspectorStyle.gradientDegrees=(static_cast<int>(*angle)%360+360)%360;
    }
    if(state.selectedNodes.size()>1)
    {
        const auto before=state.document;auto candidate=state.document;bool changed=false;
        const auto contentIndex=SendMessageW(state.inspector[3],CB_GETCURSEL,0,0);
        const auto shapeIndex=SendMessageW(state.inspector[5],CB_GETCURSEL,0,0);
        if((state.inspectorDirty&DirtyPrimary)&&contentIndex>=0&&contentIndex<=3)
            for(const auto& id:state.selectedNodes)changed=candidate.SetContentType(id,static_cast<MindMap::ContentType>(contentIndex))||changed;
        if((state.inspectorDirty&DirtySecondary)&&shapeIndex>=0&&shapeIndex<=5)
            for(const auto& id:state.selectedNodes)changed=candidate.SetShape(id,static_cast<MindMap::NodeShape>(shapeIndex))||changed;
        const auto x=ReadNumber(state.inspector[6]),y=ReadNumber(state.inspector[7]);
        const auto width=ReadNumber(state.inspector[8]),height=ReadNumber(state.inspector[9]);
        const auto borderWidth=ReadNumber(state.inspector[13]);
        const auto cornerRadius=ReadNumber(state.inspector[14]);
        const auto fontSize=ReadNumber(state.inspector[15]);
        const auto alignment=SendMessageW(state.inspector[16],CB_GETCURSEL,0,0);
        for(const auto& id:state.selectedNodes)
        {
            auto& node=candidate.nodes.at(id);
            if((state.inspectorDirty&DirtyNodeX)&&x){changed=node.position.x!=*x||changed;node.position.x=*x;}
            if((state.inspectorDirty&DirtyNodeY)&&y){changed=node.position.y!=*y||changed;node.position.y=*y;}
            if((state.inspectorDirty&DirtyNodeWidth)&&width&&*width>0.0){changed=node.geometry.width!=*width||changed;node.geometry.width=*width;}
            if((state.inspectorDirty&DirtyNodeHeight)&&height&&*height>0.0){changed=node.geometry.height!=*height||changed;node.geometry.height=*height;}
            if(state.inspectorDirty&DirtyClearStart){changed|=node.style.transparentStart!=state.inspectorStyle.transparentStart;node.style.transparentStart=state.inspectorStyle.transparentStart;}
            if(state.inspectorDirty&DirtyClearEnd){changed|=node.style.transparentEnd!=state.inspectorStyle.transparentEnd;node.style.transparentEnd=state.inspectorStyle.transparentEnd;}
            if(state.inspectorDirty&DirtyGradient){changed|=node.style.gradient!=state.inspectorStyle.gradient;node.style.gradient=state.inspectorStyle.gradient;}
            if(state.inspectorDirty&DirtyEnd){changed|=node.style.gradientEnd!=state.inspectorStyle.gradientEnd;node.style.gradientEnd=state.inspectorStyle.gradientEnd;}
            if(state.inspectorDirty&DirtyAngle){changed|=node.style.gradientDegrees!=state.inspectorStyle.gradientDegrees;node.style.gradientDegrees=state.inspectorStyle.gradientDegrees;}
            if(state.inspectorDirty&DirtyFill){changed=node.style.fillColor!=state.inspectorStyle.fillColor||changed;node.style.fillColor=state.inspectorStyle.fillColor;}
            if(state.inspectorDirty&DirtyBorderColor){changed=node.style.borderColor!=state.inspectorStyle.borderColor||changed;node.style.borderColor=state.inspectorStyle.borderColor;}
            if(state.inspectorDirty&DirtyTextColor){changed=node.style.textColor!=state.inspectorStyle.textColor||changed;node.style.textColor=state.inspectorStyle.textColor;}
            if((state.inspectorDirty&DirtyBorderWidth)&&borderWidth&&*borderWidth>=0.0){changed=node.style.borderWidth!=*borderWidth||changed;node.style.borderWidth=*borderWidth;}
            if((state.inspectorDirty&DirtyCornerRadius)&&cornerRadius&&*cornerRadius>=0.0){changed=node.style.cornerRadius!=*cornerRadius||changed;node.style.cornerRadius=*cornerRadius;}
            if((state.inspectorDirty&DirtyFontSize)&&fontSize&&*fontSize>0.0){changed=node.style.fontSize!=*fontSize||changed;node.style.fontSize=*fontSize;}
            if((state.inspectorDirty&DirtyAlignment)&&alignment>=0&&alignment<=2)
            {const auto value=static_cast<MindMap::TextAlignment>(alignment);changed=node.style.alignment!=value||changed;node.style.alignment=value;}
        }
        if(!changed||!candidate.IsValid())return false;state.document=std::move(candidate);
        const bool result=CommitMutation(window,state,before,"Edit Mind Map selection properties");UpdateInspector(window,state);return result;
    }
    if(!state.selected)return false;const auto x=ReadNumber(state.inspector[6]),y=ReadNumber(state.inspector[7]);
    const auto width=ReadNumber(state.inspector[8]),height=ReadNumber(state.inspector[9]);
    const auto borderWidth=ReadNumber(state.inspector[13]),cornerRadius=ReadNumber(state.inspector[14]),fontSize=ReadNumber(state.inspector[15]);
    if(!x||!y||!width||!height||!borderWidth||!cornerRadius||!fontSize)return false;
    const auto before=state.document;auto candidate=state.document;
    const LRESULT contentIndex=SendMessageW(state.inspector[3],CB_GETCURSEL,0,0);
    const LRESULT shapeIndex=SendMessageW(state.inspector[5],CB_GETCURSEL,0,0);
    const LRESULT alignmentIndex=SendMessageW(state.inspector[16],CB_GETCURSEL,0,0);
    if(contentIndex<0||contentIndex>3||shapeIndex<0||shapeIndex>5||
        alignmentIndex<0||alignmentIndex>2)return false;
    const auto content=static_cast<MindMap::ContentType>(contentIndex);
    const auto shape=static_cast<MindMap::NodeShape>(shapeIndex);
    const auto current=candidate.nodes.find(*state.selected);
    if(current==candidate.nodes.end()||
        (content==MindMap::ContentType::Image&&!current->second.image))return false;
    bool changed=candidate.SetGeometry(*state.selected,{*x,*y},{*width,*height});
    changed=candidate.SetShape(*state.selected,shape)||changed;
    changed=candidate.SetContentType(*state.selected,content)||changed;
    state.inspectorStyle.borderWidth=*borderWidth;state.inspectorStyle.cornerRadius=*cornerRadius;
    state.inspectorStyle.fontSize=*fontSize;
    state.inspectorStyle.alignment=static_cast<MindMap::TextAlignment>(alignmentIndex);
    changed=candidate.SetStyle(*state.selected,state.inspectorStyle)||changed;
    const bool headerRow=SendMessageW(state.inspector[17],BM_GETCHECK,0,0)==BST_CHECKED;
    if(candidate.nodes.at(*state.selected).table.headerRow!=headerRow)
        {candidate.nodes.at(*state.selected).table.headerRow=headerRow;changed=true;}
    if(!changed||!candidate.IsValid())return false;state.document=std::move(candidate);
    const bool result=CommitMutation(window,state,before,"Edit Mind Map properties");
    UpdateInspector(window,state);return result;
}
bool ChooseInspectorColor(HWND window,COLORREF& color)
{
    static COLORREF custom[16]{};CHOOSECOLORW dialog{sizeof(dialog)};
    dialog.hwndOwner=window;dialog.rgbResult=color;dialog.lpCustColors=custom;
    dialog.Flags=CC_FULLOPEN|CC_RGBINIT;
    if(!ChooseColorW(&dialog))return false;color=dialog.rgbResult;return true;
}

std::wstring MindMapToolbarLabel(const ToolbarDefinition& definition)
{
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    switch(definition.command)
    {
    case IdSelect:return zh?L"\u9078\u53d6":L"Select";
    case IdLink:return zh?L"\u95dc\u806f\u9023\u7dda":L"Reference link";
    case IdSearch:return zh?L"\u641c\u5c0b\u7bc0\u9ede":L"Find node";
    case IdKeys:return zh?L"\u5feb\u6377\u9375\u7e3d\u89bd":L"Keyboard shortcuts";
    case IdImportImage:return zh?L"\u532f\u5165\u5716\u7247":L"Import image";
    case IdAlignLeft:return zh?L"\u9760\u5de6\u5c0d\u9f4a":L"Align left";
    case IdProperties:return zh?L"\u5c6c\u6027":L"Properties";
    case IdCopy:return zh?L"\u8907\u88fd":L"Copy";
    case IdPaste:return zh?L"\u8cbc\u4e0a":L"Paste";
    case IdDuplicate:return zh?L"\u91cd\u8907":L"Duplicate";
    case IdGroup:return zh?L"\u7fa4\u7d44":L"Group";
    case IdToggleGrid:return zh?L"\u9ede\u72c0\u7db2\u683c":L"Dot grid";
    case IdPanTool:return zh?L"\u5e73\u79fb\u5de5\u5177":L"Pan tool";
    case IdZoomIn:return zh?L"\u653e\u5927":L"Zoom in";
    case IdZoomOut:return zh?L"\u7e2e\u5c0f":L"Zoom out";
    case IdResetZoom:return zh?L"\u91cd\u8a2d\u7e2e\u653e":L"Reset zoom";
    default:return std::wstring(GetString(definition.label));
    }
}

void Relocalize(HWND window,State& state)
{
    SetWindowTextW(window,GetString(UIStringKey::MindMapTitle).data());
    for(std::size_t index=0;index<state.toolbar.size();++index)
    {
        const auto& definition=kToolbarDefinitions[index];
        std::wstring label=MindMapToolbarLabel(definition);
        SetWindowTextW(state.toolbar[index],label.c_str());
        state.tooltipText[index]=label;
        if(*Shortcut(definition.command))state.tooltipText[index]+=L" ("+std::wstring(Shortcut(definition.command))+L")";
        if(state.tooltip)
        {
            TOOLINFOW info{sizeof(info)};info.hwnd=window;
            info.uFlags=TTF_IDISHWND|TTF_SUBCLASS;
            info.uId=reinterpret_cast<UINT_PTR>(state.toolbar[index]);
            info.lpszText=state.tooltipText[index].data();
            SendMessageW(state.tooltip,TTM_UPDATETIPTEXTW,0,
                reinterpret_cast<LPARAM>(&info));
        }
    }
    SendMessageW(state.search,EM_SETCUEBANNER,TRUE,reinterpret_cast<LPARAM>(
        GetUILanguage()==UILanguage::TraditionalChinese?L"\u641c\u5c0b\u7bc0\u9ede (Ctrl+F)":L"Find node (Ctrl+F)"));
    state.overflowTooltip=GetUILanguage()==UILanguage::TraditionalChinese?
        L"\u66f4\u591a\u5de5\u5177":L"More tools";
    SetWindowTextW(state.toolbarOverflow,state.overflowTooltip.c_str());
    if(state.tooltip)
    {
        TOOLINFOW info{sizeof(info)};info.hwnd=window;
        info.uFlags=TTF_IDISHWND|TTF_SUBCLASS;
        info.uId=reinterpret_cast<UINT_PTR>(state.toolbarOverflow);
        info.lpszText=state.overflowTooltip.data();
        SendMessageW(state.tooltip,TTM_UPDATETIPTEXTW,0,
            reinterpret_cast<LPARAM>(&info));
    }
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    SetWindowTextW(state.inspector[0],zh?L"\u7bc0\u9ede\u5c6c\u6027":L"Node Properties");
    SetWindowTextW(state.inspector[2],zh?L"\u5167\u5bb9\u985e\u578b":L"Content type");
    SetWindowTextW(state.inspector[4],zh?L"\u5f62\u72c0":L"Shape");
    SetWindowTextW(state.inspector[10],zh?L"\u586b\u6eff\u8272":L"Fill");
    SetWindowTextW(state.inspector[11],zh?L"\u908a\u6846\u8272":L"Border");
    SetWindowTextW(state.inspector[12],zh?L"\u6587\u5b57\u8272":L"Text");
    SetWindowTextW(state.inspector[17],zh?L"\u7b2c\u4e00\u5217\u70ba\u6a19\u984c\u5217":L"First row is header");
    SetWindowTextW(state.inspector[1],zh?L"\u5957\u7528":L"Apply");
    const auto repopulate=[](HWND combo,std::initializer_list<const wchar_t*> labels)
    {const LRESULT selected=SendMessageW(combo,CB_GETCURSEL,0,0);SendMessageW(combo,CB_RESETCONTENT,0,0);
     for(const auto label:labels)SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label));
     if(selected>=0)SendMessageW(combo,CB_SETCURSEL,selected,0);};
    if(zh)
    {
        repopulate(state.inspector[3],{L"\u6587\u5b57",L"\u8868\u683c",L"\u5716\u7247",L"\u5bb9\u5668"});
        repopulate(state.inspector[5],{L"\u77e9\u5f62",L"\u5713\u89d2\u77e9\u5f62",L"\u83f1\u5f62",L"\u6a62\u5713",L"\u81a0\u56ca\u5f62",L"\u7d14\u6587\u5b57"});
        repopulate(state.inspector[16],{L"\u9760\u5de6",L"\u7f6e\u4e2d",L"\u9760\u53f3"});
    }
    else
    {
        repopulate(state.inspector[3],{L"Text",L"Table",L"Image",L"Container"});
        repopulate(state.inspector[5],{L"Rectangle",L"Rounded rectangle",L"Diamond",L"Ellipse",L"Capsule",L"Plain text"});
        repopulate(state.inspector[16],{L"Left",L"Center",L"Right"});
    }
    LayoutToolbar(window,state);UpdateInspector(window,state);
    InvalidateRect(window,nullptr,FALSE);
}

void ShowOperationError(HWND window)
{
    MessageBoxW(window,GetString(UIStringKey::MindMapOperationFailed).data(),
        GetString(UIStringKey::MindMap).data(),MB_OK|MB_ICONERROR);
}

bool CommitMutation(HWND window,State& state,const MindMap::Document& before,
    const char* label)
{
    if(Commit(state,label))return true;
    state.document=before;ShowOperationError(window);
    InvalidateRect(window,nullptr,FALSE);return false;
}

std::optional<CachedImage> DecodeImage(std::span<const std::uint8_t> bytes)
{
    if(bytes.empty()||bytes.size()>static_cast<std::size_t>((std::numeric_limits<DWORD>::max)()))return std::nullopt;
    using Microsoft::WRL::ComPtr;ComPtr<IWICImagingFactory> factory;ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;ComPtr<IWICBitmapFrameDecode> frame;ComPtr<IWICFormatConverter> converter;
    HRESULT hr=CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(factory.GetAddressOf()));
    if(SUCCEEDED(hr))hr=factory->CreateStream(stream.GetAddressOf());
    if(SUCCEEDED(hr))hr=stream->InitializeFromMemory(const_cast<BYTE*>(bytes.data()),static_cast<DWORD>(bytes.size()));
    if(SUCCEEDED(hr))hr=factory->CreateDecoderFromStream(stream.Get(),nullptr,
        WICDecodeMetadataCacheOnLoad,decoder.GetAddressOf());
    if(SUCCEEDED(hr))hr=decoder->GetFrame(0,frame.GetAddressOf());
    if(SUCCEEDED(hr))hr=factory->CreateFormatConverter(converter.GetAddressOf());
    if(SUCCEEDED(hr))hr=converter->Initialize(frame.Get(),GUID_WICPixelFormat32bppBGRA,
        WICBitmapDitherTypeNone,nullptr,0.0,WICBitmapPaletteTypeCustom);
    CachedImage result;if(SUCCEEDED(hr))hr=converter->GetSize(&result.width,&result.height);
    if(FAILED(hr)||result.width==0||result.height==0||result.width>16384||result.height>16384)return std::nullopt;
    const auto stride=static_cast<std::size_t>(result.width)*4,total=stride*result.height;
    if(total>256u*1024u*1024u)return std::nullopt;result.bgra.resize(total);
    hr=converter->CopyPixels(nullptr,static_cast<UINT>(stride),static_cast<UINT>(total),result.bgra.data());
    if(FAILED(hr))return std::nullopt;return result;
}
const CachedImage* ResolveImage(State& state,const MindMap::ImageId& id)
{
    if(const auto found=state.imageCache.find(id);found!=state.imageCache.end())return &found->second;
    const auto resource=state.document.images.find(id);if(resource==state.document.images.end())return nullptr;
    auto decoded=DecodeImage(resource->second.encodedBytes);if(!decoded)return nullptr;
    return &state.imageCache.emplace(id,std::move(*decoded)).first->second;
}
bool ImportImage(HWND window,State& state)
{
    if(!state.selected)return false;wchar_t path[32768]{};
    OPENFILENAMEW dialog{sizeof(dialog)};dialog.hwndOwner=window;dialog.lpstrFile=path;
    dialog.nMaxFile=static_cast<DWORD>(std::size(path));
    dialog.lpstrFilter=L"Images\0*.png;*.jpg;*.jpeg;*.bmp;*.gif\0All files\0*.*\0\0";
    dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&dialog))return false;
    std::ifstream input(std::filesystem::path(path),std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
    const auto decoded=DecodeImage(bytes);if(!decoded)return false;
    MindMap::EmbeddedImage resource;resource.name=std::filesystem::path(path).filename().wstring();
    auto extension=std::filesystem::path(path).extension().wstring();
    std::transform(extension.begin(),extension.end(),extension.begin(),::towlower);
    resource.mediaType=extension==L".png"?L"image/png":extension==L".bmp"?L"image/bmp":
        extension==L".gif"?L"image/gif":L"image/jpeg";
    resource.width=decoded->width;resource.height=decoded->height;resource.encodedBytes=std::move(bytes);
    const auto image=state.document.AddImage(std::move(resource));
    return image&&state.document.BindImage(*state.selected,*image,true);
}

std::vector<MindMap::NodeId> VisibleNodes(const State& state)
{
    std::vector<MindMap::NodeId> result;
    const auto append=[&](auto&& self,const MindMap::NodeId& id)->void
    {
        if(!state.document.IsVisible(id))return;
        result.push_back(id);
        if(state.document.nodes.at(id).collapsed)return;
        for(const auto& child:state.document.Children(id))self(self,child);
    };
    for(const auto& [id,node]:state.document.nodes)if(!node.parent)append(append,id);
    return result;
}

void Navigate(State& state,int command)
{
    const auto visible=VisibleNodes(state);
    if(visible.empty()){state.selected.reset();return;}
    if(!state.selected||!state.document.IsVisible(*state.selected))
        {state.selected=visible.front();return;}
    const auto& node=state.document.nodes.at(*state.selected);
    if(command==IdNavigateLeft&&node.parent)
        state.selected=node.parent;
    else if(command==IdNavigateRight&&!node.collapsed)
    {
        const auto children=state.document.Children(*state.selected);
        if(!children.empty())state.selected=children.front();
    }
    else if(command==IdNavigateUp||command==IdNavigateDown)
    {
        const auto found=std::find(visible.begin(),visible.end(),*state.selected);
        if(found!=visible.end())
        {
            if(command==IdNavigateUp&&found!=visible.begin())state.selected=*(found-1);
            if(command==IdNavigateDown&&found+1!=visible.end())state.selected=*(found+1);
        }
    }
}

bool ExecuteCommand(HWND window,State& state,int command)
{
    if(command==IdKeys)
    {
        if(state.showingKeys)return false;
        state.showingKeys=true;ShowMapKeys(window,state.uiFont);state.showingKeys=false;return true;
    }
    if(command==IdSearch)
    {
        if(!IsWindowVisible(state.search))return false;
        SetFocus(state.search);SendMessageW(state.search,EM_SETSEL,0,-1);return true;
    }
    if(command==IdDock||command==IdFold)
    {
        bool& option=command==IdDock?state.dockRight:state.folded;
        option=!option;LayoutToolbar(window,state);InvalidateRect(window,nullptr,FALSE);return true;
    }
    if(command==IdAll)
    {
        state.selectedReferenceLinks.clear();state.selectedParentEdges.clear();
        state.selectedNodes.clear();
        const bool checkVisibility=HasCollapsedNodes(state);
        for(const auto& [id,node]:state.document.nodes)
            if(!checkVisibility||state.document.IsVisible(id))state.selectedNodes.insert(state.selectedNodes.end(),id);
        state.selected=state.selectedNodes.empty()?std::nullopt:
            std::optional<MindMap::NodeId>{*state.selectedNodes.rbegin()};
        state.inspectorGlobalScope=false;UpdateInspector(window,state);InvalidateRect(window,nullptr,FALSE);return true;
    }
    if(command==IdTemporaryPan){state.spaceHeld=true;SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(32649)));return true;}
    if(command==IdSelect||command==IdPanTool||command==IdLink||
        (command==IdEscape&&(state.linkMode||state.panTool)&&GetCapture()!=window))
    {
        state.panTool=command==IdPanTool;
        state.linkMode=command==IdLink&&state.document.nodes.size()>=2;
        for(int id:{IdSelect,IdPanTool,IdLink})InvalidateRect(GetDlgItem(window,id),nullptr,FALSE);
        RECT status{};GetClientRect(window,&status);status.top=status.bottom-36;
        InvalidateRect(window,&status,FALSE);return true;
    }
    if(command==IdProperties)
    {
        InvalidateRect(GetDlgItem(window,IdProperties),nullptr,FALSE);
        state.inspectorExpanded=!state.inspectorExpanded;
        state.inspectorReveal.Retarget(state.inspectorExpanded?1.0:0.0,
            Standalone::UIMotion::NowMilliseconds(),UIMotion::PanelPreset.durationMilliseconds,
            UIMotion::PanelPreset.easing,
            MotionPreference());
        MaintainMotionTimer(window,state);
        if(!state.inspectorReveal.Active())LayoutToolbar(window,state);
        UpdateInspector(window,state);InvalidateRect(window,nullptr,FALSE);return true;
    }
    if(command==IdSetActiveContainer)
    {
        if(!state.selected||state.document.nodes.at(*state.selected).contentType!=MindMap::ContentType::Container)return false;
        state.activeContainer=state.selected;return true;
    }
    if(command==IdUndo||command==IdRedo)
    {
        if(state.linkMode)ExecuteCommand(window,state,IdSelect);
        const auto before=state.document;
        const bool changed=command==IdUndo?state.live->Undo():state.live->Redo();
        if(changed){state.linkMode=false;Sync(state);BeginDocumentPresentation(window,state,before);UpdateInspector(window,state);}
        return changed;
    }
    if(command==IdCopy)
    {
        if(state.selectedNodes.empty())return false;
        state.clipboard=state.document;
        state.clipboardSelection.assign(state.selectedNodes.begin(),state.selectedNodes.end());
        return true;
    }
    if(command==IdPageRename){BeginPageRename(window,state,state.document.activePageId);return state.edit!=nullptr;}
    if(command==IdPageAdd||command==IdPageDuplicate||command==IdPageDelete||
        command==IdPageMoveLeft||command==IdPageMoveRight)
    {
        const auto before=state.document;std::optional<MindMap::PageId> created;bool changed=false;
        const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
        if(command==IdPageAdd)created=state.document.AddPage((zh?L"\u5fc3\u667a\u5716 ":L"Mind Map ")+
            std::to_wstring(state.document.Pages().size()+1));
        else if(command==IdPageDuplicate)created=state.document.DuplicatePage(state.document.activePageId,
            state.document.activePageName+(zh?L" \u526f\u672c":L" Copy"));
        else if(command==IdPageDelete)
        {
            if(MessageBoxW(window,zh?L"\u522a\u9664\u76ee\u524d\u5fc3\u667a\u5716\u5206\u9801\uff1f":L"Delete the current Mind Map page?",
                GetString(UIStringKey::MindMap).data(),MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return false;
            changed=state.document.DeletePage(state.document.activePageId);
        }
        else
        {
            const auto pages=state.document.Pages();const auto found=std::find(pages.begin(),pages.end(),state.document.activePageId);
            const auto index=static_cast<std::size_t>(found-pages.begin());
            if(command==IdPageMoveLeft&&index>0)changed=state.document.MovePage(state.document.activePageId,index-1);
            if(command==IdPageMoveRight&&index+1<pages.size())changed=state.document.MovePage(state.document.activePageId,index+1);
        }
        changed=changed||created.has_value();if(!changed)return false;
        if(!CommitMutation(window,state,before,command==IdPageAdd?"Add Mind Map page":
            command==IdPageDuplicate?"Duplicate Mind Map page":command==IdPageDelete?"Delete Mind Map page":"Reorder Mind Map page"))return false;
        if(created)(void)SwitchPage(window,state,*created);else{NormalizeSelection(state);UpdateInspector(window,state);InvalidateRect(window,nullptr,FALSE);}return true;
    }
    if(command>=IdNavigateUp&&command<=IdNavigateRight)
        {Navigate(state,command);NormalizeSelection(state);UpdateInspector(window,state);
         BeginSelectionFeedback(window,state);return true;}
    if(command==IdEscape)
    {
        if(state.dragging||state.panning||state.resizing||state.marquee)
        {
            if(GetCapture()==window)ReleaseCapture(); // WM_CAPTURECHANGED rolls back.
            return true;
        }
        else{state.selected.reset();state.selectedNodes.clear();
            state.selectedReferenceLinks.clear();state.selectedParentEdges.clear();}
        UpdateInspector(window,state);InvalidateRect(window,nullptr,FALSE);return true;
    }
    if(command==IdRename){BeginRename(window,state);return state.edit!=nullptr;}
    if(command==IdDelete&&!state.selectedReferenceLinks.empty())
    {
        if(MessageBoxW(window,GetUILanguage()==UILanguage::TraditionalChinese?
            L"\u522a\u9664\u9078\u53d6\u7684\u95dc\u806f\u9023\u7dda\uff1f":L"Delete selected reference links?",
            GetString(UIStringKey::MindMap).data(),MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return false;
        const auto before=state.document;
        bool changed=false;
        for(const auto& id:state.selectedReferenceLinks)changed=state.document.RemoveReferenceLink(id)||changed;
        if(!changed)return false;
        const auto result=CommitMutation(window,state,before,"Remove reference links");
        UpdateInspector(window,state);InvalidateRect(window,nullptr,FALSE);return result;
    }
    if(command==IdDelete)
    {
        if(!state.selected)return false;
        if(MessageBoxW(window,GetString(UIStringKey::MindMapDeleteConfirmation).data(),
            GetString(UIStringKey::MindMap).data(),MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)
            return false;
    }
    const auto before=state.document;bool changed=false;
    const bool individualConnectors=!state.selectedReferenceLinks.empty()||
        !state.selectedParentEdges.empty();
    const auto representativeConnectorStyle=[&]()
    {
        if(!state.selectedReferenceLinks.empty())
        {
            const auto found=state.document.referenceLinks.find(*state.selectedReferenceLinks.begin());
            if(found!=state.document.referenceLinks.end())return found->second.style;
        }
        if(!state.selectedParentEdges.empty())
            return state.document.EffectiveParentConnector(*state.selectedParentEdges.begin());
        return state.document.parentConnector;
    };
    switch(command)
    {
    case IdPaste:
        if(state.clipboard&&!state.clipboardSelection.empty())
        {
            const auto pasted=state.document.CopyNodesFrom(*state.clipboard,
                state.clipboardSelection,{24.0,24.0});
            changed=!pasted.empty();if(changed){state.selectedNodes.clear();state.selectedNodes.insert(pasted.begin(),pasted.end());state.selected=pasted.back();}
        }
        break;
    case IdDuplicate:
        if(!state.selectedNodes.empty())
        {
            const std::vector<MindMap::NodeId> source(state.selectedNodes.begin(),state.selectedNodes.end());
            const auto duplicated=state.document.DuplicateNodes(source,{24.0,24.0});
            changed=!duplicated.empty();if(changed){state.selectedNodes.clear();state.selectedNodes.insert(duplicated.begin(),duplicated.end());state.selected=duplicated.back();}
        }
        break;
    case IdGroup:
        if(state.selectedNodes.size()>1)
        {
            double left=(std::numeric_limits<double>::max)(),top=left,right=-left,bottom=-left;
            for(const auto& id:state.selectedNodes){const auto& node=state.document.nodes.at(id);
                left=(std::min)(left,node.position.x);top=(std::min)(top,node.position.y);
                right=(std::max)(right,node.position.x+node.geometry.width);
                bottom=(std::max)(bottom,node.position.y+node.geometry.height);}
            const auto group=state.document.CreateRoot(L"Group",{left-20.0,top-40.0});
            if(group)
            {
                auto& node=state.document.nodes.at(*group);node.contentType=MindMap::ContentType::Container;
                node.geometry={(std::max)(MindMap::Geometry::kMinimumWidth,right-left+40.0),
                    (std::max)(MindMap::Geometry::kMinimumHeight,bottom-top+60.0)};
                std::vector<MindMap::NodeId> members(state.selectedNodes.begin(),state.selectedNodes.end());
                changed=state.document.SetContainerMembers(*group,std::move(members));
                if(changed){state.selectedNodes={*group};state.selected=*group;}
            }
        }
        break;
    case IdUngroup:
        if(state.selected&&state.document.nodes.at(*state.selected).contentType==MindMap::ContentType::Container)
        {
            const auto group=*state.selected;const auto members=state.document.nodes.at(group).members;
            changed=state.document.SetContainerMembers(group,{})&&state.document.DeleteSubtree(group);
            if(changed){state.selectedNodes.clear();state.selectedNodes.insert(members.begin(),members.end());state.selected=members.empty()?std::nullopt:std::optional<MindMap::NodeId>{members.back()};}
        }
        break;
    case IdToggleGrid:state.document.showGrid=!state.document.showGrid;changed=true;break;
    case IdRoot:
    {
        auto position=state.contextPosition.value_or(MindMap::Point{40,40});
        if(!state.contextPosition&&!state.dockRight&&state.document.nodes.empty()){
            auto left=state.rail.right+MulDiv(16,GetDpiForWindow(window),96);
            position.x=(std::max)(position.x,ClientToWorld(state,POINT{left,state.toolbarHeight}).x);
        }
        state.contextPosition.reset();
        if(const auto id=state.document.CreateRoot(
            std::wstring(GetString(UIStringKey::MindMapNewTopic)),position))
            {state.selected=id;changed=true;}
        break;
    }
    case IdChild:
        if(state.selected)if(const auto id=state.document.CreateChild(*state.selected,
            std::wstring(GetString(UIStringKey::MindMapNewTopic))))
            {state.document.nodes.at(*state.selected).collapsed=false;
             state.selected=id;state.document.ApplyTreeLayout();changed=true;}
        break;
    case IdChildRight:case IdChildLeft:case IdChildDown:case IdChildUp:
        if(state.selected)
        {
            const auto previous=state.document.layoutMode;
            const auto directions=std::array{MindMap::LayoutMode::Rightward,MindMap::LayoutMode::Leftward,
                MindMap::LayoutMode::Downward,MindMap::LayoutMode::Upward};
            state.document.layoutMode=directions[static_cast<std::size_t>(command-IdChildRight)];
            if(const auto id=state.document.CreateChild(*state.selected,
                std::wstring(GetString(UIStringKey::MindMapNewTopic)))){state.selected=id;changed=true;}
            state.document.layoutMode=previous;
        }
        break;
    case IdSibling:
        if(state.selected)
        {
            const auto parent=state.document.nodes.at(*state.selected).parent;
            std::optional<MindMap::NodeId> id;
            if(parent)id=state.document.CreateChild(*parent,
                std::wstring(GetString(UIStringKey::MindMapNewTopic)));
            else id=state.document.CreateRoot(
                std::wstring(GetString(UIStringKey::MindMapNewTopic)),
                {state.document.nodes.at(*state.selected).position.x,
                 state.document.nodes.at(*state.selected).position.y+88.0});
            if(id){state.selected=id;state.document.ApplyTreeLayout();changed=true;}
        }
        break;
    case IdDelete:
        if(!state.selectedNodes.empty())
        {
            std::vector<MindMap::NodeId> roots;
            for(const auto& id:state.selectedNodes)
            {
                bool covered=false;auto parent=state.document.nodes.at(id).parent;
                while(parent){if(state.selectedNodes.contains(*parent)){covered=true;break;}
                    parent=state.document.nodes.at(*parent).parent;}
                if(!covered)roots.push_back(id);
            }
            for(const auto& id:roots)changed=state.document.DeleteSubtree(id)||changed;
            if(changed){state.selected.reset();state.selectedNodes.clear();}
        }
        else if(state.selected&&state.document.DeleteSubtree(*state.selected))
            {state.selected.reset();changed=true;}
        break;
    case IdCollapse:
        if(state.selected&&!state.document.Children(*state.selected).empty())
        {
            const auto collapsed=state.document.nodes.at(*state.selected).collapsed;
            changed=state.document.SetCollapsed(*state.selected,!collapsed);
        }
        break;
    case IdLayout:state.document.ApplyTreeLayout();changed=state.document!=before;break;
    case IdLayoutSelectedBranch:
        if(state.selected){state.document.ApplyTreeLayout(state.selected);changed=state.document!=before;}break;
    case IdAlignLeft:case IdAlignCenter:case IdAlignRight:case IdAlignTop:
    case IdAlignMiddle:case IdAlignBottom:case IdDistributeHorizontal:case IdDistributeVertical:
        changed=ArrangeSelectedNodes(state,command);break;
    case IdFit:Fit(window,state);changed=state.document!=before;break;
    case IdResetZoom:
        state.document.viewport.SetView({0.0,0.0},1.0);changed=state.document!=before;break;
    case IdZoomIn:case IdZoomOut:
    {
        RECT client{};GetClientRect(window,&client);
        const MindMap::Point center{client.right*0.5,
            (client.bottom-state.toolbarHeight)*0.5};
        changed=state.document.viewport.ZoomAt(center,
            command==IdZoomIn?1.2:1.0/1.2);break;
    }
    case IdLayoutRight:case IdLayoutLeft:case IdLayoutDown:case IdLayoutUp:
    case IdLayoutBilateral:case IdLayoutRadial:case IdLayoutFreeform:
    {
        const auto modes=std::array{MindMap::LayoutMode::Rightward,
            MindMap::LayoutMode::Leftward,MindMap::LayoutMode::Downward,
            MindMap::LayoutMode::Upward,MindMap::LayoutMode::Bilateral,
            MindMap::LayoutMode::Radial,MindMap::LayoutMode::Freeform};
        state.document.layoutMode=modes[static_cast<std::size_t>(command-IdLayoutRight)];
        if(state.document.layoutMode!=MindMap::LayoutMode::Freeform)
            state.document.ApplyTreeLayout();
        changed=state.document!=before;break;
    }
    case IdShapeRectangle:case IdShapeRounded:case IdShapeDiamond:
    case IdShapeEllipse:case IdShapeCapsule:case IdShapePlainText:
        if(!state.selectedNodes.empty())for(const auto& id:state.selectedNodes)
            changed=state.document.SetShape(id,
                static_cast<MindMap::NodeShape>(command-IdShapeRectangle))||changed;
        else if(state.selected)changed=state.document.SetShape(*state.selected,
                static_cast<MindMap::NodeShape>(command-IdShapeRectangle));
        break;
    case IdSizeCrop:
        if(state.selected)changed=state.document.SetNodeSizeMode(*state.selected,MindMap::NodeSizeMode::Crop);
        break;
    case IdSizeAuto:case IdSizeManual:case IdSizeMinimum:
        if(state.selected)changed=state.document.SetNodeSizeMode(*state.selected,
            static_cast<MindMap::NodeSizeMode>(command-IdSizeAuto));break;
    case IdLockAspect:
        if(state.selected)changed=state.document.SetLockAspectRatio(*state.selected,
            !state.document.nodes.at(*state.selected).lockAspectRatio);break;
    case IdImportImage:changed=ImportImage(window,state);break;
    case IdTableAddRow:
        if(state.selected)changed=state.document.InsertTableRow(*state.selected,
            state.document.nodes.at(*state.selected).table.cells.size());break;
    case IdTableDeleteRow:
        if(state.selected)changed=state.document.DeleteTableRow(*state.selected,
            state.document.nodes.at(*state.selected).table.cells.size()-1);break;
    case IdTableAddColumn:
        if(state.selected)changed=state.document.InsertTableColumn(*state.selected,
            state.document.nodes.at(*state.selected).table.cells.front().size());break;
    case IdTableDeleteColumn:
        if(state.selected)changed=state.document.DeleteTableColumn(*state.selected,
            state.document.nodes.at(*state.selected).table.cells.front().size()-1);break;
    case IdAddToContainer:
        if(state.selected&&state.activeContainer&&*state.selected!=*state.activeContainer)
        {auto members=state.document.nodes.at(*state.activeContainer).members;members.push_back(*state.selected);
         changed=state.document.SetContainerMembers(*state.activeContainer,std::move(members));}
        break;
    case IdRemoveFromContainer:
        if(state.selected)for(auto& [id,node]:state.document.nodes)
            if(node.contentType==MindMap::ContentType::Container&&
                state.document.RemoveFromContainer(id,*state.selected)){changed=true;break;}
        break;
    case IdRouteStraight:case IdRouteBezier:case IdRouteOrthogonal:
    {
        const auto value=static_cast<MindMap::ConnectionRouting>(command-IdRouteStraight);
        if(!individualConnectors){changed=state.document.parentConnector.routing!=value;state.document.parentConnector.routing=value;}
        for(const auto& id:state.selectedReferenceLinks){auto& style=state.document.referenceLinks.at(id).style;changed=style.routing!=value||changed;style.routing=value;}
        for(const auto& id:state.selectedParentEdges){auto& override=state.document.parentConnectorOverrides[id];changed=override.routing!=value||changed;override.routing=value;}
        break;
    }
    case IdDashSolid:case IdDashDash:case IdDashDot:
    {
        const auto value=static_cast<MindMap::LineDash>(command-IdDashSolid);
        if(!individualConnectors){changed=state.document.parentConnector.dash!=value;state.document.parentConnector.dash=value;}
        for(const auto& id:state.selectedReferenceLinks){auto& style=state.document.referenceLinks.at(id).style;changed=style.dash!=value||changed;style.dash=value;}
        for(const auto& id:state.selectedParentEdges){auto& override=state.document.parentConnectorOverrides[id];changed=override.dash!=value||changed;override.dash=value;}
        break;
    }
    case IdToggleArrow:
    {
        const bool value=!representativeConnectorStyle().arrowhead;
        if(!individualConnectors){changed=state.document.parentConnector.arrowhead!=value;state.document.parentConnector.arrowhead=value;}
        for(const auto& id:state.selectedReferenceLinks){auto& style=state.document.referenceLinks.at(id).style;changed=style.arrowhead!=value||changed;style.arrowhead=value;}
        for(const auto& id:state.selectedParentEdges){auto& override=state.document.parentConnectorOverrides[id];changed=override.arrowhead!=value||changed;override.arrowhead=value;}
        break;
    }
    case IdConnectorColor:
    {
        COLORREF color=representativeConnectorStyle().color;
        if(!ChooseInspectorColor(window,color))break;
        if(!individualConnectors){changed=state.document.parentConnector.color!=color;state.document.parentConnector.color=color;}
        for(const auto& id:state.selectedReferenceLinks){auto& style=state.document.referenceLinks.at(id).style;changed=style.color!=color||changed;style.color=color;}
        for(const auto& id:state.selectedParentEdges){auto& override=state.document.parentConnectorOverrides[id];changed=override.color!=color||changed;override.color=color;}
        break;
    }
    case IdWidth1:case IdWidth2:case IdWidth4:
    {
        const double value=command==IdWidth1?1.0:command==IdWidth2?2.0:4.0;
        if(!individualConnectors){changed=state.document.parentConnector.width!=value;state.document.parentConnector.width=value;}
        for(const auto& id:state.selectedReferenceLinks){auto& style=state.document.referenceLinks.at(id).style;changed=style.width!=value||changed;style.width=value;}
        for(const auto& id:state.selectedParentEdges){auto& override=state.document.parentConnectorOverrides[id];changed=override.width!=value||changed;override.width=value;}
        break;
    }
    case IdAnchorAuto:case IdAnchorTop:case IdAnchorBottom:case IdAnchorLeft:case IdAnchorRight:
    {
        const auto value=static_cast<MindMap::ConnectorAnchor>(command-IdAnchorAuto);
        if(!individualConnectors){changed=state.document.parentConnector.sourceAnchor!=value||state.document.parentConnector.targetAnchor!=value;state.document.parentConnector.sourceAnchor=value;state.document.parentConnector.targetAnchor=value;}
        for(const auto& id:state.selectedReferenceLinks){auto& style=state.document.referenceLinks.at(id).style;changed=style.sourceAnchor!=value||style.targetAnchor!=value||changed;style.sourceAnchor=value;style.targetAnchor=value;}
        for(const auto& id:state.selectedParentEdges){auto& override=state.document.parentConnectorOverrides[id];changed=override.sourceAnchor!=value||override.targetAnchor!=value||changed;override.sourceAnchor=value;override.targetAnchor=value;}
        break;
    }
    case IdResetConnectorOverrides:
        for(const auto& id:state.selectedReferenceLinks){auto& style=state.document.referenceLinks.at(id).style;changed=style!=state.document.parentConnector||changed;style=state.document.parentConnector;}
        for(const auto& id:state.selectedParentEdges)changed=state.document.ResetParentConnectorOverrides(id)||changed;
        break;
    case IdResetBranchConnectorOverrides:
        if(state.selected)
        {
            std::set<MindMap::NodeId> branch{*state.selected};bool expanded=true;
            while(expanded){expanded=false;for(const auto& [id,node]:state.document.nodes)
                if(node.parent&&branch.contains(*node.parent)&&branch.insert(id).second)expanded=true;}
            for(const auto& id:branch)changed=state.document.ResetParentConnectorOverrides(id)||changed;
        }
        break;
    case IdResetAllConnectorOverrides:
        changed=!state.document.parentConnectorOverrides.empty();state.document.parentConnectorOverrides.clear();break;
    default:return false;
    }
    if(!changed)return false;
    if(command==IdFit||command==IdZoomIn||command==IdZoomOut||command==IdResetZoom)
    {
        const bool updated=state.live->UpdateMindMapView(state.document);
        if(updated)BeginDocumentPresentation(window,state,before);
        InvalidateRect(window,nullptr,FALSE);return updated;
    }
    const char* label=command==IdRoot?"Create Mind Map root":
        command==IdChild?"Create Mind Map child":
        command>=IdChildRight&&command<=IdChildUp?"Create directed Mind Map child":
        command==IdSibling?"Create Mind Map sibling":
        command==IdDelete?"Delete Mind Map branch":
        command==IdCollapse?"Toggle Mind Map branch":
        command==IdLayout?"Layout Mind Map":
        command==IdLayoutSelectedBranch?"Layout Mind Map branch":
        command>=IdAlignLeft&&command<=IdDistributeVertical?"Arrange Mind Map selection":
        command==IdFit?"Fit Mind Map":
        command>=IdLayoutRight&&command<=IdLayoutFreeform?"Change Mind Map layout":
        command>=IdShapeRectangle&&command<=IdShapePlainText?"Change Mind Map shape":
        (command==IdSizeCrop||(command>=IdSizeAuto&&command<=IdLockAspect))?"Change Mind Map content sizing":
        command==IdImportImage?"Import Mind Map image":
        command>=IdTableAddRow&&command<=IdTableDeleteColumn?"Edit Mind Map table":
        command==IdAddToContainer?"Add Mind Map container member":
        command==IdRemoveFromContainer?"Remove Mind Map container member":
        command>=IdRouteStraight&&command<=IdResetAllConnectorOverrides?"Edit Mind Map connectors":
        command==IdPaste?"Paste Mind Map nodes":command==IdDuplicate?"Duplicate Mind Map nodes":
        command==IdGroup?"Group Mind Map nodes":command==IdUngroup?"Ungroup Mind Map nodes":
        command==IdToggleGrid?"Toggle Mind Map grid":
        "Zoom Mind Map";
    NormalizeSelection(state);const bool committed=CommitMutation(window,state,before,label);
    if(committed)
    {
        BeginDocumentPresentation(window,state,before);
        if(command==IdToggleGrid)
        {
            state.gridFeedback.Start(before.showGrid?1.0:0.0,
                state.document.showGrid?1.0:0.0,
                Standalone::UIMotion::NowMilliseconds(),
                UIMotion::FeedbackPreset.durationMilliseconds,
                UIMotion::FeedbackPreset.easing,MotionPreference());
            MaintainMotionTimer(window,state);
        }
    }
    UpdateInspector(window,state);InvalidateRect(window,nullptr,FALSE);return committed;
}

void AppendCommand(HMENU menu,UINT id,UIStringKey key,const wchar_t* shortcut,
    bool enabled=true)
{
    std::wstring label(GetString(key));
    if(*Shortcut(id))shortcut=Shortcut(id);
    if(shortcut&&*shortcut){label+=L"\t";label+=shortcut;}
    AppendMenuW(menu,MF_STRING|(enabled?MF_ENABLED:MF_GRAYED),id,label.c_str());
}

struct MenuVisualItem
{
    std::wstring text;
    bool separator=false;
    bool submenu=false;
    bool checked=false;
};

// TrackPopupMenu owns interaction; Basic_S owns presentation. These heap
// allocations remain stable throughout the modal popup loop and its submenus.
struct MenuVisualPresentation
{
    std::vector<std::unique_ptr<MenuVisualItem>> items;
    explicit MenuVisualPresentation(HMENU root){Apply(root);}
    void Apply(HMENU menu)
    {
        const int count=GetMenuItemCount(menu);
        for(int index=0;index<count;++index)
        {
            MENUITEMINFOW source{sizeof(source)};
            source.fMask=MIIM_FTYPE|MIIM_STATE|MIIM_SUBMENU;
            if(!GetMenuItemInfoW(menu,static_cast<UINT>(index),TRUE,&source))continue;
            auto item=std::make_unique<MenuVisualItem>();
            item->separator=(source.fType&MFT_SEPARATOR)!=0;
            item->submenu=source.hSubMenu!=nullptr;
            item->checked=(source.fState&MFS_CHECKED)!=0;
            if(!item->separator)
            {
                const int length=GetMenuStringW(menu,static_cast<UINT>(index),nullptr,0,MF_BYPOSITION);
                if(length>0)
                {
                    item->text.resize(static_cast<std::size_t>(length)+1);
                    GetMenuStringW(menu,static_cast<UINT>(index),item->text.data(),length+1,MF_BYPOSITION);
                    item->text.resize(static_cast<std::size_t>(length));
                }
            }
            MenuVisualItem* stable=item.get();items.push_back(std::move(item));
            MENUITEMINFOW visual{sizeof(visual)};
            visual.fMask=MIIM_FTYPE|MIIM_DATA;
            visual.fType=(source.fType&MFT_SEPARATOR)|MFT_OWNERDRAW;
            visual.dwItemData=reinterpret_cast<ULONG_PTR>(stable);
            SetMenuItemInfoW(menu,static_cast<UINT>(index),TRUE,&visual);
            if(source.hSubMenu)Apply(source.hSubMenu);
        }
    }
};

bool MeasureMenuVisual(HWND window,MEASUREITEMSTRUCT& measure)
{
    if(measure.CtlType!=ODT_MENU||measure.itemData==0)return false;
    const auto& item=*reinterpret_cast<const MenuVisualItem*>(measure.itemData);
    const int dpi=static_cast<int>(GetDpiForWindow(window));
    if(item.separator)
    {
        measure.itemHeight=static_cast<UINT>(MulDiv(9,dpi,96));
        measure.itemWidth=static_cast<UINT>(MulDiv(36,dpi,96));
        return true;
    }
    HDC dc=GetDC(window);const auto oldFont=SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));
    SIZE extent{};GetTextExtentPoint32W(dc,item.text.c_str(),static_cast<int>(item.text.size()),&extent);
    SelectObject(dc,oldFont);ReleaseDC(window,dc);
    measure.itemHeight=static_cast<UINT>(MulDiv(30,dpi,96));
    measure.itemWidth=static_cast<UINT>(extent.cx+MulDiv(item.submenu?62:48,dpi,96));
    return true;
}

bool DrawMenuVisual(HWND window,const DRAWITEMSTRUCT& draw)
{
    if(draw.CtlType!=ODT_MENU||draw.itemData==0)return false;
    const auto& item=*reinterpret_cast<const MenuVisualItem*>(draw.itemData);
    const bool selected=(draw.itemState&ODS_SELECTED)!=0;
    const bool disabled=(draw.itemState&(ODS_DISABLED|ODS_GRAYED))!=0;
    const COLORREF background=selected?Workflow::WorkspaceUI::Current::Selected:
        Workflow::WorkspaceUI::Current::Panel;
    HBRUSH brush=CreateSolidBrush(background);FillRect(draw.hDC,&draw.rcItem,brush);DeleteObject(brush);
    if(item.separator)
    {
        const int y=(draw.rcItem.top+draw.rcItem.bottom)/2;
        HPEN pen=CreatePen(PS_SOLID,1,Workflow::WorkspaceUI::Current::Border);
        const auto oldPen=SelectObject(draw.hDC,pen);
        MoveToEx(draw.hDC,draw.rcItem.left+8,y,nullptr);LineTo(draw.hDC,draw.rcItem.right-8,y);
        SelectObject(draw.hDC,oldPen);DeleteObject(pen);return true;
    }
    const int dpi=static_cast<int>(GetDpiForWindow(window));
    SetBkMode(draw.hDC,TRANSPARENT);
    SetTextColor(draw.hDC,disabled?Workflow::WorkspaceUI::Current::DisabledText:
        Workflow::WorkspaceUI::Current::Text);
    const auto oldFont=SelectObject(draw.hDC,GetStockObject(DEFAULT_GUI_FONT));
    RECT text=draw.rcItem;text.left+=MulDiv(28,dpi,96);text.right-=MulDiv(item.submenu?22:10,dpi,96);
    const auto tab=item.text.find(L'\t');
    const std::wstring label=item.text.substr(0,tab);
    DrawTextW(draw.hDC,label.c_str(),-1,&text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
    if(tab!=std::wstring::npos)
    {
        const std::wstring shortcut=item.text.substr(tab+1);
        DrawTextW(draw.hDC,shortcut.c_str(),-1,&text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
    }
    if(item.checked)
    {
        HPEN pen=CreatePen(PS_SOLID,MulDiv(2,dpi,96),Workflow::WorkspaceUI::Current::Accent);
        const auto oldPen=SelectObject(draw.hDC,pen);
        const int x=draw.rcItem.left+MulDiv(10,dpi,96),y=(draw.rcItem.top+draw.rcItem.bottom)/2;
        MoveToEx(draw.hDC,x-3,y,nullptr);LineTo(draw.hDC,x,y+3);LineTo(draw.hDC,x+6,y-5);
        SelectObject(draw.hDC,oldPen);DeleteObject(pen);
    }
    if(item.submenu)
    {
        const int x=draw.rcItem.right-MulDiv(10,dpi,96),y=(draw.rcItem.top+draw.rcItem.bottom)/2;
        POINT triangle[]{{x-3,y-5},{x+2,y},{x-3,y+5}};
        const COLORREF arrowColor=disabled?Workflow::WorkspaceUI::Current::DisabledText:
            Workflow::WorkspaceUI::Current::SecondaryText;
        HBRUSH arrow=CreateSolidBrush(arrowColor);HPEN pen=CreatePen(PS_SOLID,1,arrowColor);
        const auto oldBrush=SelectObject(draw.hDC,arrow);const auto oldPen=SelectObject(draw.hDC,pen);
        Polygon(draw.hDC,triangle,3);SelectObject(draw.hDC,oldPen);SelectObject(draw.hDC,oldBrush);
        DeleteObject(pen);DeleteObject(arrow);
    }
    SelectObject(draw.hDC,oldFont);return true;
}

void ShowContextMenu(HWND window,State& state,POINT screenPoint)
{
    POINT client=screenPoint;ScreenToClient(window,&client);
    if(client.y<state.toolbarHeight)return;
    const auto target=HitNode(state,client);
    const auto edge=target?ConnectorHit{}:HitConnector(state,client);
    if(target)
    {
        if(!state.selectedNodes.contains(*target))SelectNode(state,target,false,false);
        else state.selected=target;
    }
    else if(edge.reference||edge.child)
    {
        state.selected.reset();state.selectedNodes.clear();
        const bool alreadySelected=(edge.reference&&state.selectedReferenceLinks.contains(*edge.reference))||
            (edge.child&&state.selectedParentEdges.contains(*edge.child));
        if(!alreadySelected)
        {
            state.selectedReferenceLinks.clear();state.selectedParentEdges.clear();
            if(edge.reference)state.selectedReferenceLinks.insert(*edge.reference);
            if(edge.child)state.selectedParentEdges.insert(*edge.child);
        }
    }
    else
    {
        SelectNode(state,std::nullopt,false,false);
        const auto world=state.document.viewport.ScreenToWorld(
            {static_cast<double>(client.x),
             static_cast<double>(client.y-state.toolbarHeight)});
        state.contextPosition=world;
    }
    InvalidateRect(window,nullptr,FALSE);
    HMENU menu=CreatePopupMenu();if(!menu)return;
    if(target)
    {
        AppendCommand(menu,IdChild,UIStringKey::MindMapAddChild,L"Tab / Insert");
        HMENU childDirection=CreatePopupMenu();
        const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
        const wchar_t* childEn[]{L"Child to right",L"Child to left",L"Child below",L"Child above"};
        const wchar_t* childZh[]{L"\u5b50\u7bc0\u9ede\u5411\u53f3",L"\u5b50\u7bc0\u9ede\u5411\u5de6",L"\u5b50\u7bc0\u9ede\u5411\u4e0b",L"\u5b50\u7bc0\u9ede\u5411\u4e0a"};
        for(int index=0;index<4;++index)AppendMenuW(childDirection,MF_STRING,IdChildRight+index,
            (zh?childZh:childEn)[index]);
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(childDirection),zh?L"\u5b50\u7bc0\u9ede\u65b9\u5411":L"Child direction");
        AppendCommand(menu,IdSibling,UIStringKey::MindMapAddSibling,L"Enter");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendCommand(menu,IdRename,UIStringKey::MindMapRename,L"F2");
        AppendMenuW(menu,MF_STRING,IdCopy,zh?L"\u8907\u88fd":L"Copy");
        AppendMenuW(menu,MF_STRING,IdDuplicate,zh?L"\u91cd\u8907":L"Duplicate");
        if(state.selectedNodes.size()>1)AppendMenuW(menu,MF_STRING,IdGroup,zh?L"\u7fa4\u7d44":L"Group");
        if(state.document.nodes.at(*target).contentType==MindMap::ContentType::Container)
            AppendMenuW(menu,MF_STRING,IdUngroup,zh?L"\u89e3\u9664\u7fa4\u7d44":L"Ungroup");
        HMENU shapes=CreatePopupMenu();
        const wchar_t* shapeLabelsEn[]{L"Rectangle",L"Rounded rectangle",L"Diamond",L"Ellipse",L"Capsule",L"Plain text"};
        const wchar_t* shapeLabelsZh[]{L"\u77e9\u5f62",L"\u5713\u89d2\u77e9\u5f62",L"\u83f1\u5f62",L"\u6a62\u5713",L"\u81a0\u56ca\u5f62",L"\u7d14\u6587\u5b57"};
        for(int index=0;index<6;++index)AppendMenuW(shapes,MF_STRING,
            IdShapeRectangle+index,(zh?shapeLabelsZh:shapeLabelsEn)[index]);
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(shapes),
            zh?L"\u5f62\u72c0":L"Shape");
        if(state.selectedNodes.size()>1)
        {
            HMENU arrange=CreatePopupMenu();
            const wchar_t* labelsEn[]{L"Align left",L"Align centers",L"Align right",L"Align top",
                L"Align middles",L"Align bottom",L"Distribute horizontally",L"Distribute vertically"};
            const wchar_t* labelsZh[]{L"\u5de6\u5c0d\u9f4a",L"\u6c34\u5e73\u4e2d\u5fc3\u5c0d\u9f4a",L"\u53f3\u5c0d\u9f4a",L"\u4e0a\u5c0d\u9f4a",
                L"\u5782\u76f4\u4e2d\u5fc3\u5c0d\u9f4a",L"\u4e0b\u5c0d\u9f4a",L"\u6c34\u5e73\u5747\u5300\u5206\u4f48",L"\u5782\u76f4\u5747\u5300\u5206\u4f48"};
            for(int index=0;index<8;++index)AppendMenuW(arrange,MF_STRING,
                IdAlignLeft+index,(zh?labelsZh:labelsEn)[index]);
            AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(arrange),zh?L"\u5c0d\u9f4a\u8207\u5206\u4f48":L"Align and distribute");
        }
        AppendMenuW(menu,MF_STRING,IdImportImage,
            zh?L"\u532f\u5165 / \u53d6\u4ee3\u5716\u7247...":L"Import / Replace image...");
        AppendMenuW(menu,MF_STRING,IdLayoutSelectedBranch,
            zh?L"\u81ea\u52d5\u6392\u5217\u6b64\u5206\u652f":L"Auto-layout this branch");
        AppendMenuW(menu,MF_STRING,IdResetBranchConnectorOverrides,
            zh?L"\u6e05\u9664\u6b64\u5206\u652f\u9023\u63a5\u7dda\u8986\u5beb":L"Reset branch connector overrides");
        if(state.document.nodes.at(*target).contentType==MindMap::ContentType::Table)
        {
            HMENU table=CreatePopupMenu();AppendMenuW(table,MF_STRING,IdTableAddRow,zh?L"\u65b0\u589e\u5217":L"Add row");
            AppendMenuW(table,MF_STRING,IdTableDeleteRow,zh?L"\u522a\u9664\u6700\u5f8c\u4e00\u5217":L"Delete last row");
            AppendMenuW(table,MF_STRING,IdTableAddColumn,zh?L"\u65b0\u589e\u6b04":L"Add column");
            AppendMenuW(table,MF_STRING,IdTableDeleteColumn,zh?L"\u522a\u9664\u6700\u5f8c\u4e00\u6b04":L"Delete last column");
            AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(table),zh?L"\u8868\u683c":L"Table");
        }
        {
            HMENU sizing=CreatePopupMenu();const auto& node=state.document.nodes.at(*target);
            const bool media=node.contentType==MindMap::ContentType::Image||node.contentType==MindMap::ContentType::Table;
            if(media)AppendMenuW(sizing,MF_STRING|(node.sizeMode==MindMap::NodeSizeMode::Crop?MF_CHECKED:0),
                IdSizeCrop,zh?L"\u56fa\u5b9a\u5916\u6846 \u00b7 \u88c1\u5207\u8d85\u51fa\u90e8\u5206":L"Fixed frame \u00b7 crop overflow");
            AppendMenuW(sizing,MF_STRING|(node.sizeMode==MindMap::NodeSizeMode::AutoFitContent?MF_CHECKED:0),IdSizeAuto,media?(zh?L"\u5b8c\u6574\u5bb9\u7d0d \u00b7 \u81ea\u52d5\u8abf\u6574\u5916\u6846":L"Fit entire content \u00b7 auto size"):zh?L"\u81ea\u52d5\u8cbc\u5408\u5167\u5bb9":L"Auto fit content");
            AppendMenuW(sizing,MF_STRING|(node.sizeMode==MindMap::NodeSizeMode::Manual?MF_CHECKED:0),IdSizeManual,zh?L"\u624b\u52d5\u5c3a\u5bf8":L"Manual size");
            AppendMenuW(sizing,MF_STRING|(node.sizeMode==MindMap::NodeSizeMode::Minimum?MF_CHECKED:0),IdSizeMinimum,zh?L"\u6700\u5c0f\u5c3a\u5bf8":L"Minimum size");
            AppendMenuW(sizing,MF_STRING|(node.lockAspectRatio?MF_CHECKED:0),IdLockAspect,zh?L"\u9396\u5b9a\u9577\u5bec\u6bd4":L"Lock aspect ratio");
            AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(sizing),zh?L"\u5167\u5bb9\u5c3a\u5bf8":L"Content sizing");
        }
        const auto& targetNode=state.document.nodes.at(*target);
        if(targetNode.contentType==MindMap::ContentType::Container)
            AppendMenuW(menu,MF_STRING,IdSetActiveContainer,zh?L"\u8a2d\u70ba\u4f5c\u7528\u4e2d\u5bb9\u5668":L"Set as active container");
        else if(state.activeContainer&&state.document.nodes.contains(*state.activeContainer))
            AppendMenuW(menu,MF_STRING,IdAddToContainer,zh?L"\u52a0\u5165\u4f5c\u7528\u4e2d\u5bb9\u5668":L"Add to active container");
        bool contained=false;for(const auto& [_,container]:state.document.nodes)
            if(container.contentType==MindMap::ContentType::Container&&
                std::find(container.members.begin(),container.members.end(),*target)!=container.members.end())contained=true;
        if(contained)AppendMenuW(menu,MF_STRING,IdRemoveFromContainer,
            zh?L"\u5f9e\u5bb9\u5668\u79fb\u9664":L"Remove from container");
        const bool hasChildren=!state.document.Children(*target).empty()||!targetNode.members.empty();
        AppendCommand(menu,IdCollapse,
            state.document.nodes.at(*target).collapsed?UIStringKey::MindMapExpand:
                UIStringKey::MindMapCollapse,L"Ctrl+Space",hasChildren);
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendCommand(menu,IdDelete,UIStringKey::MindMapDeleteSubtree,L"Delete");
    }
    else if(edge.reference||edge.child)
    {
        const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
        AppendMenuW(menu,MF_STRING,IdRouteStraight,zh?L"\u76f4\u7dda":L"Straight");
        AppendMenuW(menu,MF_STRING,IdRouteBezier,zh?L"\u8c9d\u6c0f\u66f2\u7dda":L"Bezier");
        AppendMenuW(menu,MF_STRING,IdRouteOrthogonal,zh?L"\u76f4\u89d2\u6298\u7dda":L"Orthogonal");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,IdDashSolid,zh?L"\u5be6\u7dda":L"Solid");
        AppendMenuW(menu,MF_STRING,IdDashDash,zh?L"\u865b\u7dda":L"Dash");
        AppendMenuW(menu,MF_STRING,IdDashDot,zh?L"\u9ede\u7dda":L"Dot");
        AppendMenuW(menu,MF_STRING,IdToggleArrow,zh?L"\u5207\u63db\u7bad\u982d":L"Toggle arrowhead");
        AppendMenuW(menu,MF_STRING,IdConnectorColor,zh?L"\u7dda\u689d\u984f\u8272...":L"Line color...");
        HMENU widths=CreatePopupMenu();AppendMenuW(widths,MF_STRING,IdWidth1,L"1 px");
        AppendMenuW(widths,MF_STRING,IdWidth2,L"2 px");AppendMenuW(widths,MF_STRING,IdWidth4,L"4 px");
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(widths),zh?L"\u7dda\u5bec":L"Line width");
        HMENU anchors=CreatePopupMenu();const wchar_t* anchorEn[]{L"Automatic",L"Top",L"Bottom",L"Left",L"Right"};
        const wchar_t* anchorZh[]{L"\u81ea\u52d5",L"\u4e0a",L"\u4e0b",L"\u5de6",L"\u53f3"};
        for(int index=0;index<5;++index)AppendMenuW(anchors,MF_STRING,IdAnchorAuto+index,(zh?anchorZh:anchorEn)[index]);
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(anchors),zh?L"\u9328\u9ede":L"Anchors");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,IdResetConnectorOverrides,
            zh?L"\u91cd\u8a2d\u70ba\u7e7c\u627f\u5168\u57df\u9810\u8a2d":L"Reset selected to global defaults");
    }
    else
    {
        AppendCommand(menu,IdRoot,UIStringKey::MindMapAddRoot,nullptr);
        AppendMenuW(menu,state.clipboard?MF_STRING:MF_GRAYED,IdPaste,
            GetUILanguage()==UILanguage::TraditionalChinese?L"\u8cbc\u4e0a":L"Paste");
        AppendCommand(menu,IdLayout,UIStringKey::MindMapAutoLayout,nullptr,
            !state.document.nodes.empty());
        HMENU layouts=CreatePopupMenu();
        const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
        const wchar_t* layoutLabelsEn[]{L"Rightward",L"Leftward",L"Downward",L"Upward",L"Bilateral",L"Radial",L"Freeform"};
        const wchar_t* layoutLabelsZh[]{L"\u5411\u53f3",L"\u5411\u5de6",L"\u5411\u4e0b",L"\u5411\u4e0a",L"\u96d9\u5074",L"\u653e\u5c04",L"\u81ea\u7531"};
        for(int index=0;index<7;++index)AppendMenuW(layouts,MF_STRING,
            IdLayoutRight+index,(zh?layoutLabelsZh:layoutLabelsEn)[index]);
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(layouts),
            zh?L"\u7248\u9762\u65b9\u5411":L"Layout direction");
        HMENU connectors=CreatePopupMenu();
        AppendMenuW(connectors,MF_STRING,IdRouteStraight,zh?L"\u76f4\u7dda":L"Straight");
        AppendMenuW(connectors,MF_STRING,IdRouteBezier,zh?L"\u8c9d\u6c0f\u66f2\u7dda":L"Bezier");
        AppendMenuW(connectors,MF_STRING,IdRouteOrthogonal,zh?L"\u76f4\u89d2\u6298\u7dda":L"Orthogonal");
        AppendMenuW(connectors,MF_SEPARATOR,0,nullptr);
        AppendMenuW(connectors,MF_STRING,IdDashSolid,zh?L"\u5be6\u7dda":L"Solid");
        AppendMenuW(connectors,MF_STRING,IdDashDash,zh?L"\u865b\u7dda":L"Dash");
        AppendMenuW(connectors,MF_STRING,IdDashDot,zh?L"\u9ede\u7dda":L"Dot");
        AppendMenuW(connectors,MF_STRING,IdToggleArrow,zh?L"\u5207\u63db\u7bad\u982d":L"Toggle arrowhead");
        AppendMenuW(connectors,MF_STRING,IdConnectorColor,zh?L"\u7dda\u689d\u984f\u8272...":L"Line color...");
        HMENU widths=CreatePopupMenu();AppendMenuW(widths,MF_STRING,IdWidth1,L"1 px");
        AppendMenuW(widths,MF_STRING,IdWidth2,L"2 px");AppendMenuW(widths,MF_STRING,IdWidth4,L"4 px");
        AppendMenuW(connectors,MF_POPUP,reinterpret_cast<UINT_PTR>(widths),zh?L"\u7dda\u5bec":L"Line width");
        HMENU anchors=CreatePopupMenu();
        const wchar_t* anchorEn[]{L"Automatic",L"Top",L"Bottom",L"Left",L"Right"};
        const wchar_t* anchorZh[]{L"\u81ea\u52d5",L"\u4e0a",L"\u4e0b",L"\u5de6",L"\u53f3"};
        for(int index=0;index<5;++index)AppendMenuW(anchors,MF_STRING,IdAnchorAuto+index,
            (zh?anchorZh:anchorEn)[index]);
        AppendMenuW(connectors,MF_POPUP,reinterpret_cast<UINT_PTR>(anchors),zh?L"\u9328\u9ede":L"Anchors");
        AppendMenuW(connectors,MF_SEPARATOR,0,nullptr);
        AppendMenuW(connectors,MF_STRING,IdResetAllConnectorOverrides,
            zh?L"\u6e05\u9664\u5168\u90e8\u500b\u5225\u8986\u5beb":L"Reset all individual overrides");
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(connectors),
            zh?L"\u5168\u57df\u9023\u63a5\u7dda\u9810\u8a2d":L"Global connector defaults");
        AppendCommand(menu,IdFit,UIStringKey::MindMapFitToContent,nullptr,
            !state.document.nodes.empty());
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendCommand(menu,IdZoomIn,UIStringKey::MindMapZoomIn,nullptr,
            state.document.viewport.Zoom()<MindMap::Viewport::kMaximumZoom);
        AppendCommand(menu,IdZoomOut,UIStringKey::MindMapZoomOut,nullptr,
            state.document.viewport.Zoom()>MindMap::Viewport::kMinimumZoom);
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING|(state.document.showGrid?MF_CHECKED:0),IdToggleGrid,
            zh?L"\u9ede\u72c0\u7db2\u683c":L"Dot grid");
        AppendCommand(menu,IdUndo,UIStringKey::MindMapUndo,L"Ctrl+Z",
            state.live->CanUndo());
        AppendCommand(menu,IdRedo,UIStringKey::MindMapRedo,L"Ctrl+Y",
            state.live->CanRedo());
    }
    MenuVisualPresentation presentation(menu);
    const UINT command=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON|
        TPM_LEFTALIGN|TPM_TOPALIGN,screenPoint.x,screenPoint.y,0,window,nullptr);
    DestroyMenu(menu);
    // Defer the command until TrackPopupMenu's modal loop has restored focus.
    // Creating the rename EDIT synchronously here allowed popup teardown to
    // steal focus from the new control.
    if(command)PostMessageW(window,WM_COMMAND,command,0);
}

void ShowToolbarOverflow(HWND window,State& state)
{
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    HMENU menu=CreatePopupMenu();if(!menu)return;
    AppendMenuW(menu,MF_STRING,IdDock,state.dockRight?(zh?L"\u79fb\u81f3\u5de6\u5074":L"Dock left"):(zh?L"\u79fb\u81f3\u53f3\u5074":L"Dock right"));
    AppendMenuW(menu,MF_STRING,IdFold,state.folded?(zh?L"\u5c55\u958b\u5de5\u5177\u5217":L"Expand toolbar"):(zh?L"\u6536\u5408\u5de5\u5177\u5217":L"Collapse toolbar"));
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    for(std::size_t index=0;
        index<kToolbarDefinitions.size();++index)
    {
        if(IsWindowVisible(state.toolbar[index]))continue;
        const auto& definition=kToolbarDefinitions[index];
        std::wstring label=MindMapToolbarLabel(definition);
        if(*Shortcut(definition.command)){label+=L"\t";label+=Shortcut(definition.command);}
        AppendMenuW(menu,IsWindowEnabled(state.toolbar[index])?MF_STRING:MF_GRAYED,definition.command,label.c_str());
    }
    RECT button{};GetWindowRect(state.toolbarOverflow,&button);
    MenuVisualPresentation presentation(menu);
    const UINT command=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON|
        TPM_RIGHTALIGN|TPM_TOPALIGN,button.right,button.bottom,0,window,nullptr);
    DestroyMenu(menu);
    if(command)PostMessageW(window,WM_COMMAND,command,0);
}

POINT WorldToClient(const State& state,MindMap::Point point)
{
    const auto screen=PresentationViewport(state).WorldToScreen(point);
    return {static_cast<LONG>(std::lround(screen.x)),
        static_cast<LONG>(std::lround(screen.y))+state.toolbarHeight};
}
MindMap::Point PresentationAnchor(const MindMap::Node& node,
    MindMap::Point toward,MindMap::ConnectorAnchor anchor)
{
    const double w=node.geometry.width,h=node.geometry.height;
    const MindMap::Point center{node.position.x+w/2,node.position.y+h/2};
    if(anchor==MindMap::ConnectorAnchor::Top)return {center.x,node.position.y};
    if(anchor==MindMap::ConnectorAnchor::Bottom)return {center.x,node.position.y+h};
    if(anchor==MindMap::ConnectorAnchor::Left)return {node.position.x,center.y};
    if(anchor==MindMap::ConnectorAnchor::Right)return {node.position.x+w,center.y};
    const double dx=toward.x-center.x,dy=toward.y-center.y;
    if(dx==0&&dy==0)return center;
    if(node.shape==MindMap::NodeShape::Ellipse||node.shape==MindMap::NodeShape::Capsule)
    {const double scale=1.0/std::sqrt(dx*dx/(w*w/4)+dy*dy/(h*h/4));return {center.x+dx*scale,center.y+dy*scale};}
    if(node.shape==MindMap::NodeShape::Diamond)
    {const double scale=1.0/(std::abs(dx)/(w/2)+std::abs(dy)/(h/2));return {center.x+dx*scale,center.y+dy*scale};}
    const double scale=(std::min)((w/2)/(std::max)(1e-9,std::abs(dx)),
        (h/2)/(std::max)(1e-9,std::abs(dy)));
    return {center.x+dx*scale,center.y+dy*scale};
}
double SegmentDistance(POINT point,POINT a,POINT b)
{
    const double dx=b.x-a.x,dy=b.y-a.y,length=dx*dx+dy*dy;
    const double t=length==0?0.0:std::clamp(((point.x-a.x)*dx+(point.y-a.y)*dy)/length,0.0,1.0);
    const double x=a.x+t*dx,y=a.y+t*dy;
    return std::hypot(point.x-x,point.y-y);
}
std::vector<POINT> ConnectorPolyline(const State& state,const MindMap::Node& source,
    const MindMap::Node& target,const MindMap::ConnectorStyle& style)
{
    const MindMap::Point sourceCenter{source.position.x+source.geometry.width/2,
        source.position.y+source.geometry.height/2};
    const MindMap::Point targetCenter{target.position.x+target.geometry.width/2,
        target.position.y+target.geometry.height/2};
    const POINT a=WorldToClient(state,PresentationAnchor(source,
        targetCenter,style.sourceAnchor));
    const POINT b=WorldToClient(state,PresentationAnchor(target,
        sourceCenter,style.targetAnchor));
    if(style.routing==MindMap::ConnectionRouting::Orthogonal)
    {const LONG middle=(a.x+b.x)/2;return {a,{middle,a.y},{middle,b.y},b};}
    if(style.routing==MindMap::ConnectionRouting::Bezier)
    {
        const LONG candidate=std::abs(b.x-a.x)/3;
        const LONG offset=candidate>24?candidate:24;
        const POINT c1{a.x+(b.x>=a.x?offset:-offset),a.y};
        const POINT c2{b.x-(b.x>=a.x?offset:-offset),b.y};
        std::vector<POINT> points;points.reserve(17);
        for(int i=0;i<=16;++i){const double t=i/16.0,u=1.0-t;
            points.push_back({static_cast<LONG>(std::lround(u*u*u*a.x+3*u*u*t*c1.x+3*u*t*t*c2.x+t*t*t*b.x)),
                static_cast<LONG>(std::lround(u*u*u*a.y+3*u*u*t*c1.y+3*u*t*t*c2.y+t*t*t*b.y))});}
        return points;
    }
    return {a,b};
}
ConnectorHit HitConnector(const State& state,POINT point)
{
    const double threshold=MulDiv(7,static_cast<int>(GetDpiForWindow(g_window)),96);
    for(auto it=state.document.referenceLinks.rbegin();it!=state.document.referenceLinks.rend();++it)
    {
        const auto& link=it->second;if(!state.document.IsVisible(link.source)||!state.document.IsVisible(link.target))continue;
        const auto points=ConnectorPolyline(state,
            PresentationNode(state,state.document.nodes.at(link.source)),
            PresentationNode(state,state.document.nodes.at(link.target)),link.style);
        for(std::size_t i=1;i<points.size();++i)if(SegmentDistance(point,points[i-1],points[i])<=threshold)
            return {it->first,std::nullopt};
    }
    for(auto it=state.document.nodes.rbegin();it!=state.document.nodes.rend();++it)
    {
        const auto& node=it->second;if(!node.parent||!state.document.IsVisible(it->first)||!state.document.IsVisible(*node.parent))continue;
        const auto points=ConnectorPolyline(state,
            PresentationNode(state,state.document.nodes.at(*node.parent)),
            PresentationNode(state,node),
            state.document.EffectiveParentConnector(it->first));
        for(std::size_t i=1;i<points.size();++i)if(SegmentDistance(point,points[i-1],points[i])<=threshold)
            return {std::nullopt,it->first};
    }
    return {};
}
COLORREF BlendWorkspaceColor(COLORREF from,COLORREF to,double amount)
{
    amount=std::clamp(amount,0.0,1.0);
    const auto channel=[&](int shift){return static_cast<unsigned>(std::lround(
        ((from>>shift)&0xff)*(1.0-amount)+((to>>shift)&0xff)*amount));};
    return RGB(channel(0),channel(8),channel(16));
}
bool IsHighlightedParentEdge(const State& state,const MindMap::NodeId& child)
{
    if(state.selectedParentEdges.contains(child))return true;
    for(const auto& selected:state.selectedNodes)
    {
        auto current=state.document.nodes.find(selected);
        while(current!=state.document.nodes.end()&&current->second.parent)
        {
            if(current->first==child)return true;
            current=state.document.nodes.find(*current->second.parent);
        }
    }
    return false;
}
// Keep the native cubic. Subdivide only a fully offscreen tail of a solid
// stroke. The four controls bound the entire discarded half (convex hull).
using CanvasCurve=std::array<POINT,4>;
CanvasCurve VisibleCurve(CanvasCurve original,const RECT& clip)
{
    struct PointD{double x,y;};
    std::array<PointD,4> curve;
    for(size_t i=0;i<4;++i)curve[i]={double(original[i].x),double(original[i].y)};
    auto mid=[](PointD a,PointD b){return PointD{(a.x+b.x)*0.5,(a.y+b.y)*0.5};};
    auto outside=[&](const std::array<PointD,4>& half){
        return std::ranges::all_of(half,[&](auto p){return p.x<clip.left;})||
            std::ranges::all_of(half,[&](auto p){return p.x>clip.right;})||
            std::ranges::all_of(half,[&](auto p){return p.y<clip.top;})||
            std::ranges::all_of(half,[&](auto p){return p.y>clip.bottom;});
    };
    for(int n=0;n<8;++n)
    {
        auto a=mid(curve[0],curve[1]),b=mid(curve[1],curve[2]),c=mid(curve[2],curve[3]);
        auto d=mid(a,b),e=mid(b,c),f=mid(d,e);
        std::array<PointD,4> left{curve[0],a,d,f},right{f,e,c,curve[3]};
        if(outside(right))curve=left;
        else if(outside(left))curve=right;
        else break;
    }
    for(size_t i=0;i<4;++i)original[i]={std::lround(curve[i].x),std::lround(curve[i].y)};
    return original;
}
void DrawConnector(HDC dc,const State& state,const RECT& dirty,const MindMap::Node& source,
    const MindMap::Node& target,const MindMap::ConnectorStyle& style,bool selected=false)
{
    const MindMap::Point sourceCenter{source.position.x+source.geometry.width/2,
        source.position.y+source.geometry.height/2};
    const MindMap::Point targetCenter{target.position.x+target.geometry.width/2,
        target.position.y+target.geometry.height/2};
    const POINT a=WorldToClient(state,PresentationAnchor(source,
        targetCenter,style.sourceAnchor));
    const POINT b=WorldToClient(state,PresentationAnchor(target,
        sourceCenter,style.targetAnchor));
    const int penStyle=style.dash==MindMap::LineDash::Dash?PS_DASH:
        style.dash==MindMap::LineDash::Dot?PS_DOT:PS_SOLID;
    const int penWidth=(std::max)(1,static_cast<int>(std::lround(
        style.width*state.document.viewport.Zoom()))+(selected?2:0));
    RECT clip=dirty;
    InflateRect(&clip,penWidth+16,penWidth+16);
    if((a.y<clip.top&&b.y<clip.top)||(a.y>clip.bottom&&b.y>clip.bottom)||
        (a.x<clip.left-24&&b.x<clip.left-24)||(a.x>clip.right+24&&b.x>clip.right+24))return;
    CanvasCurve cubic{};
    if(style.routing==MindMap::ConnectionRouting::Bezier)
    {
        const LONG offset=std::max<LONG>(24,std::abs(b.x-a.x)/3);
        cubic={a,POINT{a.x+(b.x>=a.x?offset:-offset),a.y},
            POINT{b.x-(b.x>=a.x?offset:-offset),b.y},b};
        if(penStyle==PS_SOLID&&(!PtInRect(&clip,a)||!PtInRect(&clip,b)))
            cubic=VisibleCurve(cubic,clip);
    }
    const auto stroke=[&](HPEN pen)
    {
        const auto old=SelectObject(dc,pen);
        if(style.routing==MindMap::ConnectionRouting::Orthogonal)
        {
            const LONG middle=(a.x+b.x)/2;POINT points[]{a,{middle,a.y},{middle,b.y},b};
            Polyline(dc,points,4);
        }
        else if(style.routing==MindMap::ConnectionRouting::Bezier)
        {
            PolyBezier(dc,cubic.data(),4);
        }
        else{MoveToEx(dc,a.x,a.y,nullptr);LineTo(dc,b.x,b.y);}
        SelectObject(dc,old);
    };
    if(selected)
    {
        HPEN halo=CreatePen(PS_SOLID,penWidth+6,BlendWorkspaceColor(
            Workflow::WorkspaceUI::Current::Background,Workflow::WorkspaceUI::Current::Accent,0.24));
        stroke(halo);DeleteObject(halo);
    }
    HPEN pen=CreatePen(penStyle,penWidth,
        selected?Workflow::WorkspaceUI::Current::Accent:style.color);
    const auto old=SelectObject(dc,pen);stroke(pen);
    if(style.arrowhead)
    {
        const double angle=std::atan2(static_cast<double>(b.y-a.y),static_cast<double>(b.x-a.x));
        constexpr double pi=3.14159265358979323846;const double length=9.0;
        POINT arrow[]{b,{static_cast<LONG>(b.x-length*std::cos(angle-pi/6)),
            static_cast<LONG>(b.y-length*std::sin(angle-pi/6))},
            {static_cast<LONG>(b.x-length*std::cos(angle+pi/6)),
            static_cast<LONG>(b.y-length*std::sin(angle+pi/6))},b};
        Polyline(dc,arrow,4);
    }
    SelectObject(dc,old);DeleteObject(pen);
}
void DrawNodeShape(HDC dc,const RECT& r,const MindMap::Node& node)
{
    switch(node.shape)
    {
    case MindMap::NodeShape::Rectangle:Rectangle(dc,r.left,r.top,r.right,r.bottom);break;
    case MindMap::NodeShape::RoundedRectangle:
        RoundRect(dc,r.left,r.top,r.right,r.bottom,
            static_cast<int>(node.style.cornerRadius*2),static_cast<int>(node.style.cornerRadius*2));break;
    case MindMap::NodeShape::Diamond:
    {POINT points[]{{(r.left+r.right)/2,r.top},{r.right,(r.top+r.bottom)/2},
        {(r.left+r.right)/2,r.bottom},{r.left,(r.top+r.bottom)/2}};Polygon(dc,points,4);break;}
    case MindMap::NodeShape::Ellipse:Ellipse(dc,r.left,r.top,r.right,r.bottom);break;
    case MindMap::NodeShape::Capsule:
        RoundRect(dc,r.left,r.top,r.right,r.bottom,r.bottom-r.top,r.bottom-r.top);break;
    case MindMap::NodeShape::PlainText:break;
    }
}
// Linear projection in screen space. Both triangles interpolate the same
// affine colour field, including for non-square bounds and reversed angles.
// A transparent stop retains its stored RGB but contributes no premultiplied color.
// Tile only the clipped region so zoom and off-screen bounds cannot grow scratch memory.
bool DrawNodeFade(HDC dc,RECT r,const MindMap::NodeStyle& style,double dx,double dy,double offset,double span)
{
    RECT clip{};
    const int kind=GetClipBox(dc,&clip);
    if(kind==ERROR)return false;
    if(kind==NULLREGION||!IntersectRect(&clip,&clip,&r))return true;
    constexpr int side=256;
    BITMAPINFO info{};
    info.bmiHeader={sizeof(BITMAPINFOHEADER),side,-side,1,32,BI_RGB};
    void* bits=nullptr;
    HDC src=CreateCompatibleDC(dc);
    if(!src)return false;
    HBITMAP bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    auto previous=bmp?SelectObject(src,bmp):nullptr;
    bool ok=previous&&bits;
    const COLORREF color=style.transparentStart?style.gradientEnd:style.fillColor;
    const double slopeX=dx/(r.right-r.left),slopeY=dy/(r.bottom-r.top);
    for(int y=clip.top;ok&&y<clip.bottom;y+=side)for(int x=clip.left;ok&&x<clip.right;x+=side){
        const int w=(std::min)(side,int(clip.right-x)),h=(std::min)(side,int(clip.bottom-y));
        GdiFlush();
        for(int j=0;j<h;++j){
            auto* pixel=static_cast<DWORD*>(bits)+side*j;
            const double base=(x-r.left+.5)*slopeX+(y+j-r.top+.5)*slopeY-offset;
            for(int i=0;i<w;++i){
                const double t=std::clamp((base+i*slopeX)/span,0.,1.);
                const DWORD a=static_cast<DWORD>(255*(style.transparentStart?t:1-t)+.5);
                pixel[i]=(a<<24)|(((a*GetRValue(color)+127)/255)<<16)|
                    (((a*GetGValue(color)+127)/255)<<8)|((a*GetBValue(color)+127)/255);
            }
        }
        ok=GdiAlphaBlend(dc,x,y,w,h,src,0,0,w,h,{AC_SRC_OVER,0,255,AC_SRC_ALPHA})!=FALSE;
    }
    if(previous)SelectObject(src,previous);
    if(bmp)DeleteObject(bmp);
    DeleteDC(src);
    return ok;
}

bool DrawNodeGradient(HDC dc,RECT r,const MindMap::Node& node)
{
    if(!node.style.gradient||node.shape==MindMap::NodeShape::PlainText||
        r.right<=r.left||r.bottom<=r.top)return false;
    const int saved=SaveDC(dc);
    if(!saved)return false;
    bool ok=false;
    if(BeginPath(dc)){
        DrawNodeShape(dc,r,node);
        if(EndPath(dc)&&SelectClipPath(dc,RGN_AND)){
            const double angle=node.style.gradientDegrees*(std::acos(-1.)/180.);
            const double dx=std::cos(angle)*(r.right-r.left),dy=std::sin(angle)*(r.bottom-r.top);
            const double span=std::abs(dx)+std::abs(dy);
            const double offset=(std::min)(dx,0.)+(std::min)(dy,0.);
            if(node.style.transparentStart||node.style.transparentEnd){
                ok=DrawNodeFade(dc,r,node.style,dx,dy,offset,span);
                RestoreDC(dc,saved);
                return ok;
            }
            auto vertex=[&](int i,int j){
                double t=std::clamp((dx*i+dy*j-offset)/span,0.,1.);
                auto c=[&](unsigned shift){
                    double start=(node.style.fillColor>>shift)&255,end=(node.style.gradientEnd>>shift)&255;
                    return static_cast<COLOR16>(std::lround((start+(end-start)*t)*256));
                };
                return TRIVERTEX{i?r.right:r.left,j?r.bottom:r.top,c(0),c(8),c(16),0};
            };
            TRIVERTEX corners[]{vertex(0,0),vertex(1,0),vertex(1,1),vertex(0,1)};
            GRADIENT_TRIANGLE triangles[]{{0,1,2},{0,2,3}};
            ok=GdiGradientFill(dc,corners,4,triangles,2,GRADIENT_FILL_TRIANGLE)!=FALSE;
        }else AbortPath(dc);
    }
    RestoreDC(dc,saved);
    return ok;
}

void DrawNodeGlow(HDC dc,RECT bounds,const MindMap::Node& node,double strength)
{
    strength=std::clamp(strength,0.0,1.0);
    const auto oldBrush=SelectObject(dc,GetStockObject(NULL_BRUSH));
    for(int layer=3;layer>=1;--layer)
    {
        RECT halo=bounds;InflateRect(&halo,layer*2,layer*2);
        const double opacity=(0.10+0.08*(4-layer))*strength;
        HPEN pen=CreatePen(PS_SOLID,1,BlendWorkspaceColor(
            Workflow::WorkspaceUI::Current::Background,Workflow::WorkspaceUI::Current::Accent,opacity));
        const auto oldPen=SelectObject(dc,pen);
        if(node.shape==MindMap::NodeShape::PlainText)
            RoundRect(dc,halo.left,halo.top,halo.right,halo.bottom,10,10);
        else DrawNodeShape(dc,halo,node);
        SelectObject(dc,oldPen);DeleteObject(pen);
    }
    SelectObject(dc,oldBrush);
}
void DrawResizeHandles(HDC dc,const RECT& r)
{
    HBRUSH brush=CreateSolidBrush(Workflow::WorkspaceUI::Current::Accent);
    const auto old=SelectObject(dc,brush);
    for(const auto center:ResizeHandleCenters(r))
    {RECT handle{center.x-4,center.y-4,center.x+5,center.y+5};Rectangle(dc,handle.left,handle.top,handle.right,handle.bottom);}
    SelectObject(dc,old);DeleteObject(brush);
}

void DrawRoundedSurface(HDC dc,const RECT& rectangle,COLORREF fill,
    COLORREF border,int radius=8,int borderWidth=1)
{
    HBRUSH brush=CreateSolidBrush(fill);HPEN pen=CreatePen(PS_SOLID,borderWidth,border);
    const auto oldBrush=SelectObject(dc,brush),oldPen=SelectObject(dc,pen);
    RoundRect(dc,rectangle.left,rectangle.top,rectangle.right,rectangle.bottom,
        radius,radius);
    SelectObject(dc,oldPen);SelectObject(dc,oldBrush);DeleteObject(pen);DeleteObject(brush);
}

bool IsToolbarButton(const State& state,HWND control)
{return control==state.toolbarOverflow||
    std::find(state.toolbar.begin(),state.toolbar.end(),control)!=state.toolbar.end();}

#include "MindMapIcons.inl"

bool DrawModernButton(State& state,const DRAWITEMSTRUCT& item)
{
    const HWND control=item.hwndItem;
    const bool toolbar=IsToolbarButton(state,control);
    const auto tab=std::find(state.inspector.begin()+25,state.inspector.begin()+27,control);
    const auto section=std::find(state.inspector.begin()+18,state.inspector.begin()+21,control);
    const bool tabButton=tab!=state.inspector.begin()+27;
    const bool sectionButton=section!=state.inspector.begin()+21;
    const bool ordinary=control==state.inspector[1]||control==state.inspector[21]||
        control==state.inspector[22];
    if(!toolbar&&!tabButton&&!sectionButton&&!ordinary)return false;
    // Owner-draw must cover the corners too, especially after erase suppression.
    // The icon itself is a line drawing, never an inherited opaque GDI brush.
    SetDCBrushColor(item.hDC,toolbar?Workflow::WorkspaceUI::Current::Header:
        Workflow::WorkspaceUI::Current::Panel);
    FillRect(item.hDC,&item.rcItem,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    const auto previousFont=state.uiFont?SelectObject(item.hDC,state.uiFont):nullptr;
    const bool disabled=(item.itemState&ODS_DISABLED)!=0;
    const bool pressed=(item.itemState&ODS_SELECTED)!=0;
    const bool focused=(item.itemState&ODS_FOCUS)!=0;
    const int command=GetDlgCtrlID(control);
    COLORREF fill=toolbar?Workflow::WorkspaceUI::Current::Header:Workflow::WorkspaceUI::Current::Input;
    if(toolbar&&!disabled&&state.hot==control)fill=Workflow::WorkspaceUI::Current::Hover;
    const bool active=(command==IdPanTool&&state.panTool)||(command==IdLink&&state.linkMode)||
        (command==IdSelect&&!state.panTool&&!state.linkMode)||(command==IdProperties&&state.inspectorExpanded);
    if(toolbar&&active&&!disabled)fill=state.hot==control?
        BlendWorkspaceColor(Workflow::WorkspaceUI::Current::Selected,Workflow::WorkspaceUI::Current::Hover,0.35):
        Workflow::WorkspaceUI::Current::Selected;
    if(sectionButton)fill=Workflow::WorkspaceUI::Current::Panel;
    else if(pressed)fill=Workflow::WorkspaceUI::Current::Pressed;
    else if(focused&&!active)fill=Workflow::WorkspaceUI::Current::Hover;
    if(toolbar)
    {
        DrawRoundedSurface(item.hDC,item.rcItem,fill,
            focused||active?Workflow::WorkspaceUI::Current::Accent:fill,
            MulDiv(11,GetDpiForWindow(control),96),focused?MulDiv(2,GetDpiForWindow(control),96):1);
        if(focused)
        {
            RECT focus=item.rcItem;InflateRect(&focus,-4,-4);DrawFocusRect(item.hDC,&focus);
        }
        DrawMapIcon(item.hDC,item.rcItem,command,disabled?Workflow::WorkspaceUI::Current::DisabledText:
            Workflow::WorkspaceUI::Current::Text);
        if(previousFont)SelectObject(item.hDC,previousFont);return true;
    }
    DrawRoundedSurface(item.hDC,item.rcItem,fill,
        focused?Workflow::WorkspaceUI::Current::Accent:Workflow::WorkspaceUI::Current::Border,
        sectionButton?6:8,focused?2:1);
    if(tabButton)
    {
        const int index=static_cast<int>(tab-(state.inspector.begin()+25));
        const double progress=state.scopeIndicator.Current();
        RECT indicator=item.rcItem;
        if(index==0)indicator.right=indicator.left+static_cast<int>(
            std::lround((indicator.right-indicator.left)*(1.0-progress)));
        else indicator.right=indicator.left+static_cast<int>(
            std::lround((indicator.right-indicator.left)*progress));
        if(indicator.right>indicator.left){
            const auto band=ShellSurfaces::gradients(Workflow::WorkspaceUI::Current::Panel).selection;
            InflateRect(&indicator,-1,-1);
            ShellSurfaces::wash(item.hDC,indicator,8,band.start,band.end);
        }
    }
    wchar_t label[256]{};GetWindowTextW(control,label,static_cast<int>(std::size(label)));
    RECT text=item.rcItem;
    if(sectionButton)
    {
        const int index=static_cast<int>(section-(state.inspector.begin()+18));
        const double reveal=state.sectionReveal[index].Current();
        if(!pressed&&reveal>0){
            const auto panel=Workflow::WorkspaceUI::Current::Panel;
            RECT band=text;
            InflateRect(&band,-2,-2);
            ShellSurfaces::wash(item.hDC,band,6,ShellSurfaces::mix(panel,Workflow::WorkspaceUI::Current::Selected,
                static_cast<int>(reveal*36)),panel);
        }
        const int cx=text.left+14,cy=(text.top+text.bottom)/2;
        constexpr double pi=3.14159265358979323846;
        const double angle=(1.-reveal)*pi/2.0;
        const double direction1=angle-pi/4.0,direction2=angle+pi/4.0;
        HPEN chevron=CreatePen(PS_SOLID,2,Workflow::WorkspaceUI::Current::SecondaryText);
        const auto old=SelectObject(item.hDC,chevron);
        MoveToEx(item.hDC,cx-static_cast<int>(std::lround(5*std::cos(direction1))),
            cy-static_cast<int>(std::lround(5*std::sin(direction1))),nullptr);
        LineTo(item.hDC,cx,cy);
        LineTo(item.hDC,cx+static_cast<int>(std::lround(5*std::cos(direction2))),
            cy+static_cast<int>(std::lround(5*std::sin(direction2))));
        SelectObject(item.hDC,old);DeleteObject(chevron);text.left+=28;
    }
    SetBkMode(item.hDC,TRANSPARENT);
    SetTextColor(item.hDC,disabled?Workflow::WorkspaceUI::Current::DisabledText:
        Workflow::WorkspaceUI::Current::Text);
    DrawTextW(item.hDC,label,-1,&text,
        (sectionButton?DT_LEFT:DT_CENTER)|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
    if(previousFont)SelectObject(item.hDC,previousFont);
    return true;
}

LRESULT CALLBACK EditProcedure(HWND edit,UINT message,WPARAM wParam,LPARAM lParam)
{
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(edit,GWLP_USERDATA));
    if(state&&!Composing(edit,message)&&message==WM_KEYDOWN&&(wParam==VK_RETURN||wParam==VK_ESCAPE))
    {PostMessageW(GetParent(edit),WM_APP+41,wParam==VK_RETURN,0);return 0;}
    return state&&state->editProcedure?
        CallWindowProcW(state->editProcedure,edit,message,wParam,lParam):
        DefWindowProcW(edit,message,wParam,lParam);
}

LRESULT CALLBACK MapControl(HWND control,UINT msg,WPARAM key,LPARAM lp,UINT_PTR,DWORD_PTR data)
{
    auto& state=*reinterpret_cast<State*>(data);
    HWND window=GetParent(control);
    if(GetDlgCtrlID(control)==IdKeys&&msg==WM_LBUTTONDOWN)state.keysReturn=GetFocus();
    if(msg==WM_LBUTTONUP&&GetDlgCtrlID(control)==IdKeys)
    {
        const auto result=DefSubclassProc(control,msg,key,lp);
        if(IsWindow(window))state.keysReturn=nullptr;
        return result;
    }
    if(control==state.search)
    {
        if(msg==WM_IME_STARTCOMPOSITION)state.searchIME=true;
        if(msg==WM_IME_ENDCOMPOSITION||msg==WM_KILLFOCUS)state.searchIME=false;
        if(msg==WM_CHAR&&!state.searchIME&&(key==VK_RETURN||key==VK_ESCAPE))return 0;
        if(msg==WM_KEYDOWN&&!state.searchIME)
        {
            if(key==VK_ESCAPE){SetFocus(window);return 0;}
            if(key==VK_RETURN)
            {
                wchar_t query[512]{};GetWindowTextW(control,query,512);
                const auto& nodes=state.document.nodes;
                auto it=state.selected?nodes.upper_bound(*state.selected):nodes.begin();
                for(size_t n=0;*query&&n<nodes.size();++n,++it)
                {
                    if(it==nodes.end())it=nodes.begin();
                    const auto& node=it->second;
                    if(!state.document.IsVisible(it->first)||node.title.empty()||
                        FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,FIND_FROMSTART|NORM_IGNORECASE,
                            node.title.c_str(),-1,query,-1,nullptr,nullptr,nullptr,0)<0)continue;
                    state.selectedNodes.clear();SelectNode(state,it->first,false,false);
                    const auto area=ResolveWorkspaceLayout(window,state).canvasViewport;
                    auto& view=state.document.viewport;
                    const auto p=view.WorldToScreen({node.position.x+node.geometry.width/2,node.position.y+node.geometry.height/2});
                    view.PanBy({area.Width()/2.0-p.x,area.Height()/2.0-p.y});
                    (void)state.live->UpdateMindMapView(state.document);
                    UpdateInspector(window,state);InvalidateRect(window,nullptr,FALSE);return 0;
                }
                MessageBeep(MB_ICONINFORMATION);return 0;
            }
        }
    }
    else if(msg==WM_MOUSEMOVE&&state.hot!=control)
    {
        state.hot=control;TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,control,0};
        TrackMouseEvent(&track);InvalidateRect(control,nullptr,FALSE);
    }
    else if(msg==WM_MOUSELEAVE)
    {
        if(state.hot==control)state.hot=nullptr;
        InvalidateRect(control,nullptr,FALSE);
    }
    return DefSubclassProc(control,msg,key,lp);
}

LRESULT CALLBACK Procedure(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(window,GWLP_USERDATA));
    switch(message)
    {
    case WM_CREATE:
    {
        auto created=std::unique_ptr<State>(reinterpret_cast<State*>(
            reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams));state=created.release();
        SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(state));
        {BOOL dark=Workflow::WorkspaceUI::Current::theme==Workflow::WorkspaceUI::ThemeMode::Dark;constexpr DWORD useImmersiveDarkMode=20;
         (void)DwmSetWindowAttribute(window,useImmersiveDarkMode,&dark,sizeof(dark));}
        {for(std::size_t index=0;index<kToolbarDefinitions.size();++index){const HWND button=CreateWindowExW(0,L"BUTTON",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,
            0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kToolbarDefinitions[index].command)),GetModuleHandleW(nullptr),nullptr);
            state->toolbar[index]=button;
            SetWindowTheme(button,Workflow::WorkspaceUI::Native::ThemeName(),nullptr);}}
        state->toolbarOverflow=CreateWindowExW(0,L"BUTTON",L"",WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,
            0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(IdToolbarOverflow)),
            GetModuleHandleW(nullptr),nullptr);
        state->search=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_TABSTOP|ES_AUTOHSCROLL,
            0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(IdSearchBox)),GetModuleHandleW(nullptr),nullptr);
        SendMessageW(state->search,EM_SETLIMITTEXT,511,0);
        for(auto button:state->toolbar)SetWindowSubclass(button,MapControl,1,reinterpret_cast<DWORD_PTR>(state));
        for(auto control:{state->search,state->toolbarOverflow})SetWindowSubclass(control,MapControl,1,reinterpret_cast<DWORD_PTR>(state));
        SetWindowTheme(state->toolbarOverflow,Workflow::WorkspaceUI::Native::ThemeName(),nullptr);
        state->inspector[0]=CreateWindowExW(0,L"STATIC",L"",WS_CHILD,0,0,0,0,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        state->inspector[1]=CreateWindowExW(0,L"BUTTON",L"Apply",WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,0,0,window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IdInspectorApply)),GetModuleHandleW(nullptr),nullptr);
        state->inspector[2]=CreateWindowExW(0,L"STATIC",L"Content type",WS_CHILD,0,0,0,0,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        state->inspector[3]=CreateWindowExW(0,L"COMBOBOX",L"",WS_CHILD|WS_TABSTOP|CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS,
            0,0,0,120,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        state->inspector[4]=CreateWindowExW(0,L"STATIC",L"Shape",WS_CHILD,0,0,0,0,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        state->inspector[5]=CreateWindowExW(0,L"COMBOBOX",L"",WS_CHILD|WS_TABSTOP|CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS,
            0,0,0,180,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        for(int index=6;index<10;++index)state->inspector[index]=CreateWindowExW(0,L"EDIT",L"",
            WS_CHILD|WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL,0,0,0,0,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        const int colorCommands[]{IdInspectorFill,IdInspectorBorder,IdInspectorText};
        for(int index=10;index<13;++index)state->inspector[index]=CreateWindowExW(0,L"BUTTON",L"",
            WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(colorCommands[index-10])),GetModuleHandleW(nullptr),nullptr);
        for(int index=13;index<16;++index)state->inspector[index]=CreateWindowExW(0,L"EDIT",L"",
            WS_CHILD|WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL,0,0,0,0,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        for(int index:std::array{6,7,8,9,13,14,15})
            SetWindowSubclass(state->inspector[index],InspectorEditProcedure,
                static_cast<UINT_PTR>(index),0);
        state->inspector[16]=CreateWindowExW(0,L"COMBOBOX",L"",WS_CHILD|WS_TABSTOP|CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS,
            0,0,0,120,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        state->inspector[17]=CreateWindowExW(0,L"BUTTON",L"",WS_CHILD|WS_TABSTOP|BS_AUTO3STATE,
            0,0,0,0,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        const int sectionIds[]{IdInspectorSectionGeneral,IdInspectorSectionGeometry,
            IdInspectorSectionAppearance};
        for(int index=18;index<21;++index)state->inspector[index]=CreateWindowExW(0,L"BUTTON",L"",
            WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,0,0,window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(sectionIds[index-18])),GetModuleHandleW(nullptr),nullptr);
        state->inspector[21]=CreateWindowExW(0,L"BUTTON",L"",WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,
            0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(IdInspectorResetSelected)),GetModuleHandleW(nullptr),nullptr);
        state->inspector[22]=CreateWindowExW(0,L"BUTTON",L"",WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,
            0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(IdInspectorResetAll)),GetModuleHandleW(nullptr),nullptr);
        state->inspector[23]=CreateWindowExW(0,L"BUTTON",L"",WS_CHILD|WS_TABSTOP|BS_AUTOCHECKBOX,
            0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(IdInspectorGrid)),GetModuleHandleW(nullptr),nullptr);
        state->inspector[24]=CreateWindowExW(0,L"COMBOBOX",L"",WS_CHILD|WS_TABSTOP|CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS,
            0,0,0,180,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        state->inspector[25]=CreateWindowExW(0,L"BUTTON",L"Global",WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,
            0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(IdInspectorGlobalTab)),GetModuleHandleW(nullptr),nullptr);
        state->inspector[26]=CreateWindowExW(0,L"BUTTON",L"Individual",WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,
            0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(IdInspectorIndividualTab)),GetModuleHandleW(nullptr),nullptr);
        const wchar_t* numericLabels[]{L"X",L"Y",L"W",L"H",L"Border",L"Radius",L"Font"};
        for(int index=27;index<34;++index)
            state->inspector[index]=CreateWindowExW(0,L"STATIC",numericLabels[index-27],WS_CHILD|SS_CENTERIMAGE,
                0,0,0,0,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        const auto makeGradientControl=[&](int index,LPCWSTR cls,DWORD flags,int id){
            state->inspector[index]=CreateWindowExW(0,cls,L"",WS_CHILD|flags,0,0,0,0,window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
        };
        makeGradientControl(34,L"BUTTON",WS_TABSTOP|BS_3STATE,IdGradientToggle);
        makeGradientControl(35,L"BUTTON",WS_TABSTOP|BS_OWNERDRAW,IdGradientColor);
        makeGradientControl(36,L"STATIC",SS_CENTERIMAGE,0);
        makeGradientControl(37,L"EDIT",WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL,IdGradientAngle);
        makeGradientControl(38,L"BUTTON",WS_TABSTOP|BS_3STATE,IdClearStart);
        makeGradientControl(39,L"BUTTON",WS_TABSTOP|BS_3STATE,IdClearEnd);
        SetWindowSubclass(state->inspector[37],InspectorEditProcedure,37,0);
        SendMessageW(state->inspector[37],EM_SETLIMITTEXT,7,0);
        const wchar_t* contents[]{L"Text",L"Table",L"Image",L"Container"};
        const wchar_t* shapes[]{L"Rectangle",L"Rounded rectangle",L"Diamond",L"Ellipse",L"Capsule",L"Plain text"};
        for(const auto text:contents)SendMessageW(state->inspector[3],CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text));
        for(const auto text:shapes)SendMessageW(state->inspector[5],CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text));
        for(const auto text:{L"Left",L"Center",L"Right"})SendMessageW(state->inspector[16],CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text));
        const wchar_t* cues[]{L"X",L"Y",L"Width",L"Height"};
        for(int index=6;index<10;++index)SendMessageW(state->inspector[index],EM_SETCUEBANNER,TRUE,
            reinterpret_cast<LPARAM>(cues[index-6]));
        const wchar_t* styleCues[]{L"Border width",L"Corner radius",L"Font size"};
        for(int index=13;index<16;++index)SendMessageW(state->inspector[index],EM_SETCUEBANNER,TRUE,
            reinterpret_cast<LPARAM>(styleCues[index-13]));
        for(const HWND control:state->inspector)SetWindowTheme(control,Workflow::WorkspaceUI::Native::ThemeName(),nullptr);
        for(const int index:std::array{3,5,16,24})
            SetWindowTheme(state->inspector[index],Workflow::WorkspaceUI::Current::theme==Workflow::WorkspaceUI::ThemeMode::Dark?L"DarkMode_CFD":L"Explorer",nullptr);
        state->tooltip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,
            WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,CW_USEDEFAULT,CW_USEDEFAULT,
            CW_USEDEFAULT,CW_USEDEFAULT,window,nullptr,GetModuleHandleW(nullptr),nullptr);
        for(const HWND button:state->toolbar)
        {
            TOOLINFOW info{sizeof(info)};info.hwnd=window;
            info.uFlags=TTF_IDISHWND|TTF_SUBCLASS;
            info.uId=reinterpret_cast<UINT_PTR>(button);
            info.lpszText=LPSTR_TEXTCALLBACKW;
            SendMessageW(state->tooltip,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&info));
        }
        {TOOLINFOW info{sizeof(info)};info.hwnd=window;
         info.uFlags=TTF_IDISHWND|TTF_SUBCLASS;
         info.uId=reinterpret_cast<UINT_PTR>(state->toolbarOverflow);
         info.lpszText=LPSTR_TEXTCALLBACKW;
         SendMessageW(state->tooltip,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&info));}
        state->scopeIndicator.Start(0.0,0.0,0.0,0.0,UIMotion::Easing::Linear,
            UIMotion::Preference::Disabled);
        for(auto& reveal:state->sectionReveal)
            reveal.Start(1.0,1.0,0.0,0.0,UIMotion::Easing::Linear,
                UIMotion::Preference::Disabled);
        state->presentationMotion.Start(1.0,1.0,0.0,0.0,UIMotion::Easing::Linear,
            UIMotion::Preference::Disabled);
        state->pageTransition.Start(1.0,1.0,0.0,0.0,UIMotion::Easing::Linear,
            UIMotion::Preference::Disabled);
        state->gridFeedback.Start(state->document.showGrid?1.0:0.0,
            state->document.showGrid?1.0:0.0,0.0,0.0,UIMotion::Easing::Linear,
            UIMotion::Preference::Disabled);
        ApplyUiFont(window,*state);
        LayoutToolbar(window,*state);Relocalize(window,*state);
        return 0;
    }
    case WM_APP+41:if(state)FinishRename(window,*state,wParam!=0);return 0;
    case WM_COMMAND:
        if(!state)break;
        if(LOWORD(wParam)==IdSearchBox)return 0;
        if(state->edit&&reinterpret_cast<HWND>(lParam)==state->edit)return 0;
        // A child BUTTON may emit focus/highlight notifications in addition
        // to BN_CLICKED (notably when BS_NOTIFY is present). Only activation
        // is a semantic command; presentation notifications must never mutate
        // the document. Menu/accelerator dispatch has lParam == 0 and remains
        // intentionally accepted.
        if(lParam)
        {
            wchar_t className[16]{};
            GetClassNameW(reinterpret_cast<HWND>(lParam),className,
                static_cast<int>(std::size(className)));
            if(_wcsicmp(className,L"Button")==0&&HIWORD(wParam)!=BN_CLICKED)
                return 0;
        }
        if(LOWORD(wParam)==IdInspectorGlobalTab)
        {state->inspectorGlobalScope=true;UpdateInspector(window,*state);InvalidateRect(window,nullptr,FALSE);return 0;}
        if(LOWORD(wParam)==IdInspectorIndividualTab)
        {if(!state->selectedNodes.empty()||!state->selectedParentEdges.empty()||!state->selectedReferenceLinks.empty())
            state->inspectorGlobalScope=false;
         UpdateInspector(window,*state);InvalidateRect(window,nullptr,FALSE);return 0;}
        if(LOWORD(wParam)==IdToolbarOverflow)
        {ShowToolbarOverflow(window,*state);return 0;}
        if(LOWORD(wParam)>=IdInspectorSectionGeneral&&LOWORD(wParam)<=IdInspectorSectionAppearance)
        {const int section=LOWORD(wParam)-IdInspectorSectionGeneral;state->inspectorCollapsed[section]=!state->inspectorCollapsed[section];
         const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
         const wchar_t* en[]{L"General",L"Geometry",L"Appearance"};const wchar_t* tc[]{L"\u4e00\u822c",L"\u5e7e\u4f55",L"\u5916\u89c0"};
         SetWindowTextW(state->inspector[18+section],(zh?tc:en)[section]);
         state->sectionReveal[section].Retarget(state->inspectorCollapsed[section]?0.0:1.0,
            Standalone::UIMotion::NowMilliseconds(),UIMotion::SectionPreset.durationMilliseconds,
            UIMotion::SectionPreset.easing,MotionPreference());
         MaintainMotionTimer(window,*state);LayoutInspector(window,*state);
         InvalidateRect(window,nullptr,FALSE);return 0;}
        if(LOWORD(wParam)==IdInspectorResetSelected)
        {(void)ExecuteCommand(window,*state,IdResetConnectorOverrides);return 0;}
        if(LOWORD(wParam)==IdInspectorResetAll)
        {(void)ExecuteCommand(window,*state,IdResetAllConnectorOverrides);return 0;}
        if(state->inspectorMode==InspectorMode::Node&&(LOWORD(wParam)==IdClearStart||LOWORD(wParam)==IdClearEnd)){
            const bool start=LOWORD(wParam)==IdClearStart;
            const bool checked=SendMessageW(state->inspector[start?38:39],BM_GETCHECK,0,0)!=BST_CHECKED;
            if(start)state->inspectorStyle.transparentStart=checked;
            else state->inspectorStyle.transparentEnd=checked;
            state->inspectorDirty|=start?DirtyClearStart:DirtyClearEnd;
            if(!start&&checked){state->inspectorStyle.gradient=true;state->inspectorDirty|=DirtyGradient;}
            (void)ApplyInspector(window,*state);return 0;
        }
        if(state->inspectorMode==InspectorMode::Node&&LOWORD(wParam)==IdGradientToggle){
            state->inspectorStyle.gradient=SendMessageW(state->inspector[34],BM_GETCHECK,0,0)!=BST_CHECKED;
            state->inspectorDirty|=DirtyGradient;
            (void)ApplyInspector(window,*state);return 0;
        }
        if(state->inspectorMode==InspectorMode::Node&&LOWORD(wParam)==IdGradientColor){
            COLORREF color=state->inspectorStyle.gradientEnd;
            if(ChooseInspectorColor(window,color)){
                state->inspectorStyle.gradientEnd=color;
                state->inspectorStyle.gradient=true;
                state->inspectorDirty|=DirtyGradient|DirtyEnd;
                (void)ApplyInspector(window,*state);
            }
            return 0;
        }
        if(LOWORD(wParam)==IdInspectorApply){(void)ApplyInspector(window,*state);return 0;}
        if(LOWORD(wParam)>=IdInspectorFill&&LOWORD(wParam)<=IdInspectorText)
        {
            std::uint32_t* target=state->inspectorMode==InspectorMode::Node?
                (LOWORD(wParam)==IdInspectorFill?&state->inspectorStyle.fillColor:
                 LOWORD(wParam)==IdInspectorBorder?&state->inspectorStyle.borderColor:&state->inspectorStyle.textColor):
                &state->inspectorConnectorStyle.color;
            COLORREF color=*target;if(ChooseInspectorColor(window,color)&&color!=*target)
            {*target=color;
             if(state->inspectorMode==InspectorMode::Node)
                state->inspectorDirty|=LOWORD(wParam)==IdInspectorFill?DirtyFill:
                    LOWORD(wParam)==IdInspectorBorder?DirtyBorderColor:DirtyTextColor;
             else state->inspectorDirty|=DirtyColor;
             (void)ApplyInspector(window,*state);}return 0;
        }
        if(!state->updatingInspector&&lParam)
        {
            const HWND control=reinterpret_cast<HWND>(lParam);
            if(control==state->inspector[3]&&HIWORD(wParam)==CBN_SELCHANGE)state->inspectorDirty|=DirtyPrimary;
            else if(control==state->inspector[5]&&HIWORD(wParam)==CBN_SELCHANGE)state->inspectorDirty|=DirtySecondary;
            else if(control==state->inspector[6]&&HIWORD(wParam)==EN_CHANGE)state->inspectorDirty|=DirtyWidth;
            else if(control==state->inspector[16]&&HIWORD(wParam)==CBN_SELCHANGE)
                state->inspectorDirty|=state->inspectorMode==InspectorMode::Node?DirtyAlignment:DirtyAnchor;
            else if(control==state->inspector[17]&&HIWORD(wParam)==BN_CLICKED)state->inspectorDirty|=DirtyToggle;
            else if(control==state->inspector[23]&&HIWORD(wParam)==BN_CLICKED)state->inspectorDirty|=DirtyGrid;
            else if(control==state->inspector[24]&&HIWORD(wParam)==CBN_SELCHANGE)state->inspectorDirty|=DirtyLayout;
            const bool discrete=(control==state->inspector[3]||control==state->inspector[5]||
                control==state->inspector[16])&&HIWORD(wParam)==CBN_SELCHANGE||
                (control==state->inspector[17]||control==state->inspector[23])&&HIWORD(wParam)==BN_CLICKED;
            if(discrete){(void)ApplyInspector(window,*state);return 0;}
            const bool numeric=control==state->inspector[37]||std::find(state->inspector.begin()+6,state->inspector.begin()+10,control)!=state->inspector.begin()+10||
                std::find(state->inspector.begin()+13,state->inspector.begin()+16,control)!=state->inspector.begin()+16;
            if(numeric&&HIWORD(wParam)==EN_CHANGE)
            {
                if(state->inspectorMode!=InspectorMode::Node)state->inspectorDirty|=DirtyWidth;
                else if(control==state->inspector[6])state->inspectorDirty|=DirtyNodeX;
                else if(control==state->inspector[7])state->inspectorDirty|=DirtyNodeY;
                else if(control==state->inspector[8])state->inspectorDirty|=DirtyNodeWidth;
                else if(control==state->inspector[9])state->inspectorDirty|=DirtyNodeHeight;
                else if(control==state->inspector[13])state->inspectorDirty|=DirtyBorderWidth;
                else if(control==state->inspector[14])state->inspectorDirty|=DirtyCornerRadius;
                else if(control==state->inspector[15])state->inspectorDirty|=DirtyFontSize;
                else if(control==state->inspector[37])state->inspectorDirty|=DirtyAngle;
            }
            if(numeric&&HIWORD(wParam)==EN_KILLFOCUS&&state->inspectorDirty!=DirtyNone)
            {(void)ApplyInspector(window,*state);return 0;}
        }
        if(lParam&&IsToolbarButton(*state,reinterpret_cast<HWND>(lParam)))
        {
            if(LOWORD(wParam)!=IdKeys)SetFocus(window);
            else if(state->keysReturn)
            {
                const HWND previous=state->keysReturn;state->keysReturn=nullptr;
                if(previous==window||(IsChild(window,previous)&&IsWindowVisible(previous)))SetFocus(previous);
                else SetFocus(window);
            }
        }
        (void)ExecuteCommand(window,*state,LOWORD(wParam));return 0;
    case WM_LBUTTONDOWN:
    {
        if(!state||GET_Y_LPARAM(lParam)<state->toolbarHeight)break;
        if(state->linkMode&&state->selected&&!state->document.IsVisible(*state->selected))
            ExecuteCommand(window,*state,IdSelect);
        {POINT tabPoint{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};const RECT tabBar=PageTabBar(window,*state);
         if(PtInRect(&tabBar,tabPoint))
         {if(const auto page=HitPageTab(window,*state,tabPoint))return SwitchPage(window,*state,*page)?0:0;
          const RECT add=PageAddButton(window,*state);if(PtInRect(&add,tabPoint))
              (void)ExecuteCommand(window,*state,IdPageAdd);
          const RECT left=PageScrollButton(window,*state,false),right=PageScrollButton(window,*state,true);
          if(PtInRect(&left,tabPoint))state->pageTabScroll-=140;
          if(PtInRect(&right,tabPoint))state->pageTabScroll+=140;
          state->pageTabScroll=std::clamp(state->pageTabScroll,0,
              MaximumPageTabScroll(window,*state));
          InvalidateRect(window,nullptr,FALSE);return 0;}}
        if(state->edit)FinishRename(window,*state,true);
        state->last={GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
        {const auto workspace=ResolveWorkspaceLayout(window,*state);
         if(state->last.x>=workspace.inspectorPanel.left&&
             state->last.x<workspace.inspectorPanel.right)break;}
        // Resolve the click against the frame the user saw before settling the layout.
        const auto settleLayout=[&]{
            state->presentationMotion.Cancel(true);
            state->presentationFrom.clear();
            state->appearingNode.reset();
        };
        SetFocus(window);
        if(state->linkMode&&!state->spaceHeld)
        {
            const auto target=HitNode(*state,state->last);
            settleLayout();
            if(!target)return 0;
            if(!state->selected)SelectNode(*state,target,false,false);
            else
            {
                const auto before=state->document;
                if(!state->document.AddReferenceLink(*state->selected,*target))
                {MessageBeep(MB_ICONWARNING);return 0;}
                if(CommitMutation(window,*state,before,"Create reference link"))
                {
                    SelectNode(*state,target,false,false);
                    ExecuteCommand(window,*state,IdSelect);
                }
            }
            UpdateInspector(window,*state);InvalidateRect(window,nullptr,FALSE);return 0;
        }
        state->gestureOrigin=state->last;state->moved=false;
        const bool control=(wParam&MK_CONTROL)!=0||(GetKeyState(VK_CONTROL)&0x8000)!=0;
        const bool shift=(wParam&MK_SHIFT)!=0||(GetKeyState(VK_SHIFT)&0x8000)!=0;
        const bool panGesture=state->panTool||state->spaceHeld||
            (GetKeyState(VK_SPACE)&0x8000)!=0;
        if(panGesture)
        {settleLayout();state->panStart=state->document.viewport;state->panning=true;state->dragging=state->resizing=state->marquee=false;
         SetCapture(window);SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(32646)));return 0;}
        state->gestureStart=state->document;state->gestureSelection=state->selectedNodes;
        const auto hit=HitNode(*state,state->last);
        const auto edge=hit?ConnectorHit{}:HitConnector(*state,state->last);
        state->resizeHandle=state->selectedNodes.size()<=1?HitResizeHandle(*state,state->last):ResizeHandle::None;
        settleLayout();
        state->resizing=state->resizeHandle!=ResizeHandle::None;
        if(!state->resizing&&hit)SelectNode(*state,hit,shift,control);
        else if(!state->resizing&&!hit&&(edge.reference||edge.child))
        {
            state->inspectorGlobalScope=false;
            state->selected.reset();state->selectedNodes.clear();
            if(control)
            {
                if(edge.reference&&!state->selectedReferenceLinks.erase(*edge.reference))
                    state->selectedReferenceLinks.insert(*edge.reference);
                if(edge.child&&!state->selectedParentEdges.erase(*edge.child))
                    state->selectedParentEdges.insert(*edge.child);
            }
            else
            {
                state->selectedReferenceLinks.clear();state->selectedParentEdges.clear();
                if(edge.reference)state->selectedReferenceLinks.insert(*edge.reference);
                if(edge.child)state->selectedParentEdges.insert(*edge.child);
            }
        }
        else if(!state->resizing&&!hit)
        {
            if(!control&&!shift)SelectNode(*state,std::nullopt,false,false);
            state->marquee=true;state->marqueeRect={state->last.x,state->last.y,state->last.x,state->last.y};
        }
        UpdateInspector(window,*state);
        BeginSelectionFeedback(window,*state);
        if(!hit&&(edge.reference||edge.child)){InvalidateRect(window,nullptr,FALSE);return 0;}
        state->dragging=!state->resizing&&hit.has_value();
        state->panning=false;
        SetCapture(window);InvalidateRect(window,nullptr,FALSE);return 0;
    }
    case WM_LBUTTONDBLCLK:
        if(state&&!state->panTool&&!state->spaceHeld&&!state->linkMode&&GET_Y_LPARAM(lParam)>=state->toolbarHeight)
        {POINT point{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};state->selected=HitNode(*state,point);
         if(const auto page=HitPageTab(window,*state,point)){BeginPageRename(window,*state,*page);return 0;}
         BeginTableCellEdit(window,*state,point);UpdateInspector(window,*state);return 0;}
        break;
    case WM_MBUTTONDOWN:
        if(state)
        {
            if(state->edit)FinishRename(window,*state,true);
            state->last=state->gestureOrigin={GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
            state->panStart=state->document.viewport;
            state->moved=false;state->panning=true;SetCapture(window);return 0;
        }
        break;
    case WM_MOUSEMOVE:
        if(!state)break;
        {POINT point{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
        if(point.y<state->toolbarHeight&&!state->dragging&&!state->panning&&!state->resizing)
        {int next=-1;const HWND child=ChildWindowFromPoint(window,point);
         const auto found=std::find(state->toolbar.begin(),state->toolbar.end(),child);
         if(found!=state->toolbar.end())next=static_cast<int>(found-state->toolbar.begin());
         if(next!=state->hoveredToolbar){state->hoveredToolbar=next;InvalidateRect(window,nullptr,FALSE);}return 0;}
        if(state->hoveredToolbar!=-1){state->hoveredToolbar=-1;InvalidateRect(window,nullptr,FALSE);}
        if(state->resizing)
        {state->moved=ResizeSelected(*state,point,(GetKeyState(VK_SHIFT)&0x8000)!=0)||state->moved;}
        else if(state->dragging&&state->selected)
        {const double z=state->document.viewport.Zoom();state->moved=MoveSelectedNodes(*state,
            {(point.x-state->last.x)/z,(point.y-state->last.y)/z})||state->moved;}
        else if(state->panning){state->document.viewport.PanBy({static_cast<double>(point.x-state->last.x),static_cast<double>(point.y-state->last.y)});state->moved=true;}
        else if(state->marquee)
        {
            state->marqueeRect={(std::min)(state->gestureOrigin.x,point.x),(std::min)(state->gestureOrigin.y,point.y),
                (std::max)(state->gestureOrigin.x,point.x),(std::max)(state->gestureOrigin.y,point.y)};
            state->moved=state->marqueeRect.right-state->marqueeRect.left>3||
                state->marqueeRect.bottom-state->marqueeRect.top>3;
        }
        else{auto next=HitNode(*state,point);if(next!=state->hover){state->hover=next;InvalidateRect(window,nullptr,FALSE);}}
        state->last=point;if(state->dragging||state->panning||state->resizing||state->marquee)InvalidateRect(window,nullptr,FALSE);return 0;}
    case WM_LBUTTONUP:case WM_MBUTTONUP:
        if(state&&(state->dragging||state->panning||state->resizing||state->marquee))
        {const bool dragging=state->dragging,panning=state->panning,resizing=state->resizing,
             marquee=state->marquee,moved=state->moved;
         if(marquee&&moved)
         {
             auto selection=state->gestureSelection;
             for(const auto& [id,node]:state->document.nodes)if(state->document.IsVisible(id))
             {RECT nodeRect=NodeRect(*state,node),intersection{};
              if(IntersectRect(&intersection,&nodeRect,&state->marqueeRect))selection.insert(id);}
             state->selectedNodes=std::move(selection);
             state->selected=state->selectedNodes.empty()?std::nullopt:
                 std::optional<MindMap::NodeId>{*state->selectedNodes.rbegin()};UpdateInspector(window,*state);
         }
         state->dragging=state->panning=state->resizing=state->marquee=state->moved=false;
         state->resizeHandle=ResizeHandle::None;
         if(GetCapture()==window)ReleaseCapture();
         if(dragging&&moved)(void)CommitMutation(window,*state,state->gestureStart,"Move Mind Map node");
         else if(resizing&&moved)(void)CommitMutation(window,*state,state->gestureStart,"Resize Mind Map node");
         else if(panning&&moved)(void)state->live->UpdateMindMapView(state->document);
         return 0;}break;
    case WM_CAPTURECHANGED:
        if(state&&(state->dragging||state->panning||state->resizing||state->marquee))
        {
         if(state->panning)state->document.viewport=state->panStart;
         else
         {
             if(state->moved)state->document=state->gestureStart;
             state->selectedNodes=state->gestureSelection;
             state->selected=state->selectedNodes.empty()?std::nullopt:std::optional{*state->selectedNodes.rbegin()};
             UpdateInspector(window,*state);
         }
         state->dragging=state->panning=state->resizing=state->marquee=state->moved=false;
         state->resizeHandle=ResizeHandle::None;
         InvalidateRect(window,nullptr,FALSE);}return 0;
    case WM_MOUSEWHEEL:
        if(state){if(state->edit)FinishRename(window,*state,true);
            POINT point{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};ScreenToClient(window,&point);
            const RECT pageBar=PageTabBar(window,*state);if(PtInRect(&pageBar,point))
            {state->pageTabScroll=std::clamp(state->pageTabScroll+
                (GET_WHEEL_DELTA_WPARAM(wParam)>0?-80:80),0,
                MaximumPageTabScroll(window,*state));InvalidateRect(window,nullptr,FALSE);return 0;}
            const auto workspace=ResolveWorkspaceLayout(window,*state);
            if(point.x>=workspace.inspectorPanel.left&&point.x<workspace.inspectorPanel.right)
            {state->inspectorScroll=(std::max)(0,state->inspectorScroll-
                (GET_WHEEL_DELTA_WPARAM(wParam)>0?MulDiv(48,static_cast<int>(GetDpiForWindow(window)),96):-MulDiv(48,static_cast<int>(GetDpiForWindow(window)),96)));
             LayoutInspector(window,*state);return 0;}
            point.y-=state->toolbarHeight;
            if(state->document.viewport.ZoomAt({static_cast<double>(point.x),static_cast<double>(point.y)},GET_WHEEL_DELTA_WPARAM(wParam)>0?1.12:1.0/1.12))
                (void)state->live->UpdateMindMapView(state->document);InvalidateRect(window,nullptr,FALSE);return 0;}break;
    case WM_KEYDOWN:
        if(!state)break;
        if(state->edit){if(Composing(state->edit,message))return 0;if(wParam==VK_RETURN)FinishRename(window,*state,true);else if(wParam==VK_ESCAPE)FinishRename(window,*state,false);return 0;}
        if(const int command=CanvasCommand(wParam))
        {
            if(GetCapture()==window&&command!=IdEscape)return 0;
            if(!(lParam&(1L<<30))||command>=IdNavigateUp&&command<=IdNavigateRight||
               command==IdUndo||command==IdRedo)
                ExecuteCommand(window,*state,command);
        }
        return 0;
    case WM_KILLFOCUS:
        if(state)state->spaceHeld=false;
        break;
    case WM_KEYUP:
        if(state&&wParam==VK_SPACE){state->spaceHeld=false;SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(32512)));return 0;}
        break;
    case WM_PAINT:
        if(!state)break;
        {
#ifdef BASICS_MINDMAP_RUNTIME_TESTING
        const double paintStarted=RuntimeClockMilliseconds();
        ++g_renderingDiagnostics.paintCalls;
        if(g_renderingDiagnostics.lastPaintMs>0.0)
            g_renderingDiagnostics.paintIntervals.push_back(
                paintStarted-g_renderingDiagnostics.lastPaintMs);
        g_renderingDiagnostics.lastPaintMs=paintStarted;
#endif
        PAINTSTRUCT paint{};HDC dc=BeginPaint(window,&paint);RECT client{};GetClientRect(window,&client);
        if(!EnsureBackBuffer(*state,dc,client.right,client.bottom)){EndPaint(window,&paint);return 0;}
        HDC memory=state->backBuffer;
        // Geometry is culled to rcPaint. Keep the rest of the cached image intact.
        const int paintSave=SaveDC(memory);
        if(paintSave)IntersectClipRect(memory,paint.rcPaint.left,paint.rcPaint.top,
            paint.rcPaint.right,paint.rcPaint.bottom);
        HBRUSH background=CreateSolidBrush(Workflow::WorkspaceUI::Current::Background);FillRect(memory,&client,background);DeleteObject(background);
        const auto workspace=ResolveWorkspaceLayout(window,*state);
        RECT toolbarRect{workspace.toolbar.left,workspace.toolbar.top,workspace.toolbar.right,workspace.toolbar.bottom};
        HBRUSH toolbarBrush=CreateSolidBrush(Workflow::WorkspaceUI::Current::Header);FillRect(memory,&toolbarRect,toolbarBrush);DeleteObject(toolbarBrush);
        const RECT canvas{workspace.canvasViewport.left,workspace.canvasViewport.top,
            workspace.canvasViewport.right,workspace.canvasViewport.bottom};
        RECT dirty{};
        if(IntersectRect(&dirty,&paint.rcPaint,&canvas))
        {
        const int canvasSave=SaveDC(memory);
        IntersectClipRect(memory,workspace.canvasViewport.left,workspace.canvasViewport.top,
            workspace.canvasViewport.right,workspace.canvasViewport.bottom);
        if(state->gridFeedback.Current()>0.001)
        {
            const int spacing=(std::max)(12,static_cast<int>(std::lround(24.0*state->document.viewport.Zoom())));
            const auto pan=state->document.viewport.Pan();
            const int left=((static_cast<int>(std::lround(pan.x))%spacing)+spacing)%spacing;
            const int top=state->toolbarHeight+(((static_cast<int>(std::lround(pan.y))%spacing)+spacing)%spacing);
            const auto blend=[](COLORREF from,COLORREF to,double t)
            {const auto channel=[&](int shift){return static_cast<unsigned>(std::lround(
                ((from>>shift)&0xff)*(1.0-t)+((to>>shift)&0xff)*t));};
             return RGB(channel(0),channel(8),channel(16));};
            const COLORREF grid=blend(Workflow::WorkspaceUI::Current::Background,
                Workflow::WorkspaceUI::Current::Border,state->gridFeedback.Current());
            for(int y=top;y<client.bottom;y+=spacing)for(int x=left;x<client.right;x+=spacing)
                SetPixelV(memory,x,y,grid);
        }
        // Paint-local indexes cannot outlive a page, edit or history change.
        std::set<MindMap::NodeId> parents,hidden,highlighted=state->selectedParentEdges;
        for(const auto& [id,node]:state->document.nodes)
        {
            if(node.parent)parents.insert(*node.parent);
            if(node.collapsed&&node.contentType==MindMap::ContentType::Container)
                for(const auto& member:node.members)if(member!=id)hidden.insert(member);
        }
        const auto visible=[&](const MindMap::NodeId& id){
            if(hidden.contains(id))return false;
            auto node=&state->document.nodes.at(id);
            while(node->parent)
            {
                node=&state->document.nodes.at(*node->parent);
                if(node->collapsed)return false;
            }
            return true;
        };
        for(const auto& id:state->selectedNodes)
        {
            auto it=state->document.nodes.find(id);
            while(it!=state->document.nodes.end()&&it->second.parent)
            {
                if(!highlighted.insert(it->first).second&&!state->selectedParentEdges.contains(it->first))break;
                it=state->document.nodes.find(*it->second.parent);
            }
        }
        // Outside a layout transition connector geometry already matches the document.
        const auto edge=[&](const MindMap::Node& a,const MindMap::Node& b,
                            const MindMap::ConnectorStyle& style,bool selected){
            if(state->presentationFrom.empty())
                DrawConnector(memory,*state,dirty,a,b,style,selected);
            else
                DrawConnector(memory,*state,dirty,PresentationNode(*state,a),PresentationNode(*state,b),style,selected);
        };
        for(const auto& [id,node]:state->document.nodes)if(node.parent&&visible(id)&&visible(*node.parent))
            edge(state->document.nodes.at(*node.parent),node,
                state->document.EffectiveParentConnector(id),highlighted.contains(id));
        for(const auto& [linkId,link]:state->document.referenceLinks)if(visible(link.source)&&visible(link.target))
            edge(state->document.nodes.at(link.source),state->document.nodes.at(link.target),
                link.style,state->selectedReferenceLinks.contains(linkId));
        SetBkMode(memory,TRANSPARENT);
        std::map<int,HFONT> fonts;
        for(const auto& [id,node]:state->document.nodes)if(visible(id))
        {
         RECT r=NodeRect(*state,node);
         RECT halo=r,intersection{};InflateRect(&halo,12,12);
         if(!IntersectRect(&intersection,&dirty,&halo))continue;
         const bool selected=state->selectedNodes.contains(id),hover=state->hover==id;
         if(selected||hover)DrawNodeGlow(memory,r,node,selected?
            0.65+0.35*(1.0-state->selectionFeedback.Current()):0.42);
         const COLORREF fillColor=node.style.fillColor;
         HBRUSH fill=CreateSolidBrush(fillColor);
         const int selectionPulse=selected?static_cast<int>(std::lround(
            2.0*(1.0-state->selectionFeedback.Current()))):0;
         HPEN border=CreatePen(PS_SOLID,selected?3+selectionPulse:hover?2:(std::max)(1,static_cast<int>(std::lround(node.style.borderWidth))),
             selected?Workflow::WorkspaceUI::Current::Accent:hover?Workflow::WorkspaceUI::Current::Hover:node.style.borderColor);
         const bool clear=node.style.transparentStart&&(!node.style.gradient||node.style.transparentEnd);
         const bool shaded=clear||DrawNodeGradient(memory,r,node);
         auto ob=SelectObject(memory,shaded?GetStockObject(NULL_BRUSH):static_cast<HGDIOBJ>(fill));
         auto op=SelectObject(memory,border);DrawNodeShape(memory,r,node);
         SelectObject(memory,ob);SelectObject(memory,op);DeleteObject(fill);DeleteObject(border);
         COLORREF ink=node.style.textColor;
         if((clear||(node.style.gradient&&(node.style.transparentStart||node.style.transparentEnd)))&&
            ink==MindMap::NodeStyle{}.textColor){
             // Adapt only default ink, without mutating the document or explicit custom colors.
             auto sample=node.style;
             sample.gradient=false;
             sample.fillColor=Workflow::WorkspaceUI::Current::Background;
             if(!clear)sample.fillColor=BlendWorkspaceColor(sample.fillColor,
                 node.style.transparentStart?node.style.gradientEnd:node.style.fillColor,.5);
             const double original=MindMap::SampledContrast(sample);
             sample.textColor=Workflow::WorkspaceUI::Current::Text;
             if(original<4.5&&MindMap::SampledContrast(sample)>original)ink=sample.textColor;
         }
         SetTextColor(memory,ink);RECT text=r;text.left+=12;text.right-=12;
         const int pixels=(std::max)(8,static_cast<int>(std::lround(node.style.fontSize*state->document.viewport.Zoom())));
         auto& font=fonts[pixels];
         if(!font)font=CreateFontW(-pixels,
             0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
             CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Microsoft JhengHei UI");
         const auto oldFont=SelectObject(memory,font);
         UINT align=node.style.alignment==MindMap::TextAlignment::Left?DT_LEFT:
             node.style.alignment==MindMap::TextAlignment::Right?DT_RIGHT:DT_CENTER;
         const bool media=node.contentType==MindMap::ContentType::Table||node.contentType==MindMap::ContentType::Image;
         const int clip=media?SaveDC(memory):0;
         if(media&&!clip){SelectObject(memory,oldFont);continue;}
         if(clip){
             RECT inside=r;InflateRect(&inside,-2,-2);
             IntersectClipRect(memory,inside.left,inside.top,inside.right,inside.bottom);
             if(node.shape!=MindMap::NodeShape::PlainText&&node.shape!=MindMap::NodeShape::Rectangle){
                 if(BeginPath(memory)){
                     DrawNodeShape(memory,inside,node);
                     if(!EndPath(memory)||!SelectClipPath(memory,RGN_AND))
                         IntersectClipRect(memory,0,0,0,0);
                 }else IntersectClipRect(memory,0,0,0,0);
             }
         }
         if(node.contentType==MindMap::ContentType::Table)
         {
             const auto& cells=node.table.cells;const auto table=ResolveTableGeometry(*state,node);
             DrawTextW(memory,node.title.c_str(),-1,const_cast<RECT*>(&table.title),
                 align|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
             for(int row=0;row<table.rows;++row)for(int column=0;column<table.columns;++column)
             {
                 RECT cell=TableCellRect(table,row,column);
                 if(IsRectEmpty(&cell)||!RectVisible(memory,&cell))continue;
                 HBRUSH cellBrush=CreateSolidBrush(node.table.headerRow&&row==0?
                     Workflow::WorkspaceUI::Current::Header:Workflow::WorkspaceUI::Current::ControlBackground);
                 FillRect(memory,&cell,cellBrush);DeleteObject(cellBrush);
                 HPEN gridPen=CreatePen(PS_SOLID,1,Workflow::WorkspaceUI::Current::Border);
                 HGDIOBJ previousPen=SelectObject(memory,gridPen),previousBrush=SelectObject(memory,GetStockObject(NULL_BRUSH));
                 Rectangle(memory,cell.left,cell.top,cell.right,cell.bottom);
                 SelectObject(memory,previousBrush);SelectObject(memory,previousPen);DeleteObject(gridPen);
                 cell.left+=4;cell.right-=4;SetTextColor(memory,Workflow::WorkspaceUI::Current::Text);
                 DrawTextW(memory,cells[row][column].c_str(),-1,&cell,
                     DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
             }
         }
         else if(node.contentType==MindMap::ContentType::Image&&node.image)
         {
             if(const auto image=ResolveImage(*state,*node.image))
             {
                 const bool crop=node.sizeMode==MindMap::NodeSizeMode::Crop;
                 RECT target=MediaBounds(r,node);
                 if(!crop)InflateRect(&target,-(std::min)(4L,(target.right-target.left)/4),
                     -(std::min)(4L,(target.bottom-target.top)/4));
                 int sw=image->width,sh=image->height;
                 if(crop){
                     double ratio=double(target.right-target.left)/(std::max)(1L,target.bottom-target.top);
                     if(sw>ratio*sh)sw=(std::max)(1,int(std::lround(sh*ratio)));
                     else if(ratio>0)sh=(std::max)(1,int(std::lround(sw/ratio)));
                 }
                 else if(node.preserveImageAspect)
                 {
                     const double scale=(std::min)(static_cast<double>(target.right-target.left)/image->width,
                         static_cast<double>(target.bottom-target.top)/image->height);
                     const int width=static_cast<int>(std::lround(image->width*scale));
                     const int height=static_cast<int>(std::lround(image->height*scale));
                     const int cx=(target.left+target.right)/2,cy=(target.top+target.bottom)/2;
                     target={cx-width/2,cy-height/2,cx+(width+1)/2,cy+(height+1)/2};
                 }
                 BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
                 info.bmiHeader.biWidth=static_cast<LONG>(image->width);
                 info.bmiHeader.biHeight=-static_cast<LONG>(image->height);
                 info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
                 if(SetStretchBltMode(memory,HALFTONE))SetBrushOrgEx(memory,0,0,nullptr);
                 StretchDIBits(memory,target.left,target.top,target.right-target.left,target.bottom-target.top,
                     (image->width-sw)/2,(image->height-sh)/2,sw,sh,image->bgra.data(),&info,DIB_RGB_COLORS,SRCCOPY);
             }
         }
         else
         {
             const wchar_t* suffix=node.contentType==MindMap::ContentType::Container?
                 (GetUILanguage()==UILanguage::TraditionalChinese?L"\n[\u5bb9\u5668]":L"\n[Container]"):L"";
             std::wstring label=node.title+suffix;
             RECT measured=text;DrawTextW(memory,label.c_str(),-1,&measured,
                 align|DT_WORDBREAK|DT_CALCRECT|DT_NOPREFIX);
             const LONG available=text.bottom-text.top,desired=measured.bottom-measured.top;
             text.top+=(std::max)(0L,(available-desired)/2);
             DrawTextW(memory,label.c_str(),-1,&text,
                 align|DT_WORDBREAK|DT_END_ELLIPSIS|DT_NOPREFIX);
         }
         if(clip)RestoreDC(memory,clip);
         SelectObject(memory,oldFont);
         if(parents.contains(id)){RECT marker{r.right-20,r.top+5,r.right-5,r.top+20};DrawTextW(memory,node.collapsed?L"+":L"-",-1,&marker,DT_CENTER|DT_VCENTER|DT_SINGLELINE);}}
        for(auto [height,font]:fonts)if(font)DeleteObject(font);
        if(state->selected&&state->selectedNodes.size()<=1)
        {const auto selected=state->document.nodes.find(*state->selected);
         if(selected!=state->document.nodes.end())DrawResizeHandles(memory,NodeRect(*state,selected->second));}
        if(state->marquee)
        {
            HBRUSH brush=CreateSolidBrush(Workflow::WorkspaceUI::Current::Hover);
            FrameRect(memory,&state->marqueeRect,brush);DeleteObject(brush);
        }
        RestoreDC(memory,canvasSave);
        }
        if(!IsRectEmpty(&state->rail))
        {
            const int saved=SaveDC(memory);
            SelectObject(memory,GetStockObject(DC_PEN));SelectObject(memory,GetStockObject(DC_BRUSH));
            SetDCPenColor(memory,Workflow::WorkspaceUI::Current::tokens.separator);
            SetDCBrushColor(memory,Workflow::WorkspaceUI::Current::Header);
            const auto r=state->rail;
            RoundRect(memory,r.left,r.top,r.right,r.bottom,12,12);
            for(auto y:state->separators){MoveToEx(memory,r.left+6,y,nullptr);LineTo(memory,r.right-6,y);}
            RestoreDC(memory,saved);
        }
        // RestoreDC() also restores the background mode that was active before
        // the canvas pass.  The tab strip and status chrome are drawn after that
        // pass, so explicitly re-establish transparent text rendering here.
        // Otherwise DrawTextW() paints its default opaque background over the
        // dark WorkspaceUI surfaces.
        SetBkMode(memory,TRANSPARENT);
        {
            const RECT bar=PageTabBar(window,*state);HBRUSH barBrush=CreateSolidBrush(Workflow::WorkspaceUI::Current::Header);
            FillRect(memory,&bar,barBrush);DeleteObject(barBrush);
            for(const auto& [page,rectangle]:PageTabs(window,*state))
            {
                const int tabLimit=bar.right-MulDiv(104,static_cast<int>(GetDpiForWindow(window)),96);
                if(rectangle.right<bar.left||rectangle.left>tabLimit)continue;
                const bool active=page==state->document.activePageId;
                DrawRoundedSurface(memory,rectangle,active?Workflow::WorkspaceUI::Current::Selected:
                    Workflow::WorkspaceUI::Current::Panel,active?Workflow::WorkspaceUI::Current::Accent:
                    Workflow::WorkspaceUI::Current::Border,18,active?2:1);
                RECT label=rectangle;label.left+=12;label.right-=12;
                SetTextColor(memory,active?Workflow::WorkspaceUI::Current::Text:Workflow::WorkspaceUI::Current::SecondaryText);
                DrawTextW(memory,state->document.PageName(page).c_str(),-1,&label,
                    DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
                if(active){RECT indicator{rectangle.left+20,rectangle.bottom-3,rectangle.right-20,rectangle.bottom-1};
                    HBRUSH accent=CreateSolidBrush(Workflow::WorkspaceUI::Current::Accent);FillRect(memory,&indicator,accent);DeleteObject(accent);}
            }
            for(const bool right:std::array{false,true})
            {RECT arrow=PageScrollButton(window,*state,right);DrawRoundedSurface(memory,arrow,Workflow::WorkspaceUI::Current::Panel,
                Workflow::WorkspaceUI::Current::Border,14,1);SetTextColor(memory,Workflow::WorkspaceUI::Current::SecondaryText);
                DrawTextW(memory,right?L">":L"<",-1,&arrow,DT_CENTER|DT_VCENTER|DT_SINGLELINE);}
            RECT add=PageAddButton(window,*state);DrawRoundedSurface(memory,add,Workflow::WorkspaceUI::Current::Panel,
                Workflow::WorkspaceUI::Current::Border,14,1);SetTextColor(memory,Workflow::WorkspaceUI::Current::Text);
            DrawTextW(memory,L"+",-1,&add,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
        {
            const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
            std::wstring status=(zh?L"\u5df2\u9078\u53d6 ":L"Selected ")+
                std::to_wstring(state->selectedNodes.size())+(zh?L" \u500b\u7269\u4ef6   \u7e2e\u653e ":L" object(s)   Zoom ")+
                std::to_wstring(static_cast<int>(std::lround(state->document.viewport.Zoom()*100)))+L"%";
            if(state->linkMode)status=state->selected?
                (zh?L"\u9ede\u9078\u76ee\u6a19\u7bc0\u9ede \xb7 Esc \u53d6\u6d88":L"Click a target node \xb7 Esc to cancel"):
                (zh?L"\u9ede\u9078\u4f86\u6e90\u7bc0\u9ede \xb7 Esc \u53d6\u6d88":L"Click a source node \xb7 Esc to cancel");
            else if(state->hoveredToolbar>=0&&
                state->hoveredToolbar<static_cast<int>(kToolbarDefinitions.size()))
            {
                const auto& tool=kToolbarDefinitions[static_cast<std::size_t>(state->hoveredToolbar)];
                status=MindMapToolbarLabel(tool);
                if(tool.command==IdPanTool)status+=zh?L" \u2014 \u62d6\u66f3\u756b\u5e03\uff0c\u4e0d\u6539\u8b8a\u7bc0\u9ede\u4f4d\u7f6e":L" \u2014 Drag the canvas without moving nodes";
                else if(tool.command==IdFit)status+=zh?L" \u2014 \u5c07\u5168\u90e8\u5167\u5bb9\u7d0d\u5165\u756b\u9762":L" \u2014 Fit all content in the canvas";
                else status+=zh?L" \u2014 \u5fc3\u667a\u5716\u5de5\u5177":L" \u2014 Mind Map command";
                if(*Shortcut(tool.command)){status+=L"   [";status+=Shortcut(tool.command);status+=L"]";}
            }
            const auto workspace=ResolveWorkspaceLayout(window,*state);
            RECT statusRect{12,client.bottom-32,workspace.canvasViewport.right-12,client.bottom-6};
            DrawRoundedSurface(memory,statusRect,Workflow::WorkspaceUI::Current::Header,
                Workflow::WorkspaceUI::Current::Border,10,1);
            statusRect.left+=10;statusRect.right-=10;
            SetTextColor(memory,Workflow::WorkspaceUI::Current::SecondaryText);
            DrawTextW(memory,status.c_str(),-1,&statusRect,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
        }
        if(state->inspectorReveal.Current()>0.001)
        {
            const auto workspace=ResolveWorkspaceLayout(window,*state);
            RECT panel{workspace.inspectorPanel.left,workspace.inspectorPanel.top,
                workspace.inspectorPanel.right,workspace.inspectorPanel.bottom};
            HBRUSH panelBrush=CreateSolidBrush(Workflow::WorkspaceUI::Current::Panel);
            FillRect(memory,&panel,panelBrush);DeleteObject(panelBrush);
            HPEN panelBorder=CreatePen(PS_SOLID,1,Workflow::WorkspaceUI::Current::Border);
            const auto oldPanelPen=SelectObject(memory,panelBorder);
            MoveToEx(memory,panel.left,panel.top,nullptr);LineTo(memory,panel.left,panel.bottom);
            SelectObject(memory,oldPanelPen);DeleteObject(panelBorder);
        }
        if(paintSave)RestoreDC(memory,paintSave);
        BitBlt(dc,paint.rcPaint.left,paint.rcPaint.top,
            paint.rcPaint.right-paint.rcPaint.left,paint.rcPaint.bottom-paint.rcPaint.top,
            memory,paint.rcPaint.left,paint.rcPaint.top,SRCCOPY);
        EndPaint(window,&paint);
#ifdef BASICS_MINDMAP_RUNTIME_TESTING
        g_renderingDiagnostics.paintDurations.push_back(
            RuntimeClockMilliseconds()-paintStarted);
#endif
        return 0;}
    case WM_ERASEBKGND:
#ifdef BASICS_MINDMAP_RUNTIME_TESTING
        ++g_renderingDiagnostics.eraseCalls;
#endif
        return 1;
    case WM_MEASUREITEM:
        if(state)
        {auto* measure=reinterpret_cast<MEASUREITEMSTRUCT*>(lParam);
         if(MeasureMenuVisual(window,*measure))return TRUE;
         measure->itemHeight=static_cast<UINT>(MulDiv(24,static_cast<int>(GetDpiForWindow(window)),96));
         return TRUE;}break;
    case WM_DRAWITEM:
        if(state)
        {
            auto* item=reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
            if(DrawMenuVisual(window,*item))return TRUE;
            if(DrawModernButton(*state,*item))return TRUE;
            const bool combo=item->hwndItem==state->inspector[3]||item->hwndItem==state->inspector[5]||
                item->hwndItem==state->inspector[16]||item->hwndItem==state->inspector[24];
            const bool colorButton=item->hwndItem==state->inspector[35]||item->hwndItem==state->inspector[10]||
                item->hwndItem==state->inspector[11]||item->hwndItem==state->inspector[12];
            if(combo||colorButton)
            {
                const bool selected=(item->itemState&ODS_SELECTED)!=0;
                HBRUSH background=CreateSolidBrush(selected?Workflow::WorkspaceUI::Current::Selected:Workflow::WorkspaceUI::Current::Input);
                FillRect(item->hDC,&item->rcItem,background);DeleteObject(background);
                SetBkMode(item->hDC,TRANSPARENT);SetTextColor(item->hDC,
                    (item->itemState&ODS_DISABLED)?Workflow::WorkspaceUI::Current::DisabledText:Workflow::WorkspaceUI::Current::Text);
                RECT text=item->rcItem;text.left+=MulDiv(8,static_cast<int>(GetDpiForWindow(window)),96);
                std::wstring value;
                if(combo)
                {const LRESULT effective=item->itemID==static_cast<UINT>(-1)?
                    SendMessageW(item->hwndItem,CB_GETCURSEL,0,0):item->itemID;
                 if(effective>=0){const LRESULT length=SendMessageW(item->hwndItem,CB_GETLBTEXTLEN,effective,0);
                  if(length>=0){value.resize(static_cast<std::size_t>(length)+1);SendMessageW(item->hwndItem,CB_GETLBTEXT,effective,reinterpret_cast<LPARAM>(value.data()));value.resize(static_cast<std::size_t>(length));}}}
                else if(colorButton)
                {
                    wchar_t label[128]{};GetWindowTextW(item->hwndItem,label,static_cast<int>(std::size(label)));value=label;
                    const int swatch=MulDiv(16,static_cast<int>(GetDpiForWindow(window)),96);
                    RECT sample{text.left,item->rcItem.top+(item->rcItem.bottom-item->rcItem.top-swatch)/2,text.left+swatch,item->rcItem.top+(item->rcItem.bottom-item->rcItem.top+swatch)/2};
                    COLORREF color=state->inspectorMode==InspectorMode::Node?
                        (item->hwndItem==state->inspector[35]?state->inspectorStyle.gradientEnd:item->hwndItem==state->inspector[10]?state->inspectorStyle.fillColor:
                         item->hwndItem==state->inspector[11]?state->inspectorStyle.borderColor:state->inspectorStyle.textColor):
                        state->inspectorConnectorStyle.color;
                    HBRUSH swatchBrush=CreateSolidBrush(color);FillRect(item->hDC,&sample,swatchBrush);DeleteObject(swatchBrush);
                    FrameRect(item->hDC,&sample,reinterpret_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));text.left=sample.right+MulDiv(6,static_cast<int>(GetDpiForWindow(window)),96);
                }
                DrawTextW(item->hDC,value.c_str(),-1,&text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
                if(item->itemState&ODS_FOCUS)DrawFocusRect(item->hDC,&item->rcItem);
                return TRUE;
            }
        }break;
    case WM_CTLCOLORBTN:
    case WM_CTLCOLOREDIT:
        SetTextColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Input);
        {SetDCBrushColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Input);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
    case WM_CTLCOLORSTATIC:
        SetTextColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Panel);
        {SetDCBrushColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Panel);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
    case WM_CONTEXTMENU:
        if(state)
        {
            POINT point{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
            if(point.x==-1&&point.y==-1)
            {
                if(state->selected)
                {
                    const RECT node=NodeRect(*state,state->document.nodes.at(*state->selected));
                    point={(node.left+node.right)/2,(node.top+node.bottom)/2};
                }
                else
                {
                    RECT client{};GetClientRect(window,&client);
                    point={client.right/2,(client.top+client.bottom)/2};
                }
                ClientToScreen(window,&point);
            }
            POINT clientPoint=point;ScreenToClient(window,&clientPoint);
            if(const auto page=HitPageTab(window,*state,clientPoint))
            {
                if(*page!=state->document.activePageId)(void)SwitchPage(window,*state,*page);
                HMENU menu=CreatePopupMenu();const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
                AppendMenuW(menu,MF_STRING,IdPageRename,zh?L"\u91cd\u65b0\u547d\u540d":L"Rename");
                AppendMenuW(menu,MF_STRING,IdPageDuplicate,zh?L"\u8907\u88fd\u5206\u9801":L"Duplicate page");
                AppendMenuW(menu,MF_STRING|(state->document.Pages().size()>1?MF_ENABLED:MF_GRAYED),IdPageDelete,zh?L"\u522a\u9664\u5206\u9801":L"Delete page");
                AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,IdPageMoveLeft,zh?L"\u5411\u5de6\u79fb\u52d5":L"Move left");
                AppendMenuW(menu,MF_STRING,IdPageMoveRight,zh?L"\u5411\u53f3\u79fb\u52d5":L"Move right");
                MenuVisualPresentation presentation(menu);
                const UINT command=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,point.x,point.y,0,window,nullptr);DestroyMenu(menu);
                if(command)PostMessageW(window,WM_COMMAND,MAKEWPARAM(command,0),0);return 0;
            }
            ShowContextMenu(window,*state,point);return 0;
        }
        break;
    case WM_TIMER:
        if(state&&wParam==kMotionTimer)
        {
#ifdef BASICS_MINDMAP_RUNTIME_TESTING
            const double callbackTime=RuntimeClockMilliseconds();
            ++g_renderingDiagnostics.timerCallbacks;
            if(g_renderingDiagnostics.lastTimerMs>0.0)
                g_renderingDiagnostics.timerIntervals.push_back(
                    callbackTime-g_renderingDiagnostics.lastTimerMs);
            g_renderingDiagnostics.lastTimerMs=callbackTime;
#endif
            const double now=Standalone::UIMotion::NowMilliseconds();
            const auto sampleChanged=[now](auto& value)
            {const double before=value.Current();const double after=value.Sample(now);
             return std::abs(after-before)>1.0e-6;};
            const bool inspectorChanged=sampleChanged(state->inspectorReveal);
            const bool scopeChanged=sampleChanged(state->scopeIndicator);
            bool sectionChanged=false;for(auto& reveal:state->sectionReveal)
                sectionChanged=sampleChanged(reveal)||sectionChanged;
            const bool selectionChanged=sampleChanged(state->selectionFeedback);
            const bool gridChanged=sampleChanged(state->gridFeedback);
            const bool presentationChanged=sampleChanged(state->presentationMotion);
            const bool pageChanged=sampleChanged(state->pageTransition);
            if(!state->presentationMotion.Active()&&state->presentationMotion.Current()>=1.0)
            {state->presentationFrom.clear();state->appearingNode.reset();}
            if(inspectorChanged)LayoutToolbar(window,*state);else if(sectionChanged)LayoutInspector(window,*state);
            if(presentationChanged)PositionActiveEditor(*state);
            if(inspectorChanged||scopeChanged||sectionChanged||selectionChanged||
                gridChanged||presentationChanged||pageChanged)
                RedrawWindow(window,nullptr,nullptr,
                    RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_NOERASE);
            MaintainMotionTimer(window,*state);
            return 0;
        }break;
    case WM_SIZE:if(state){state->inspectorReveal.Cancel(true);state->scopeIndicator.Cancel(true);
        for(auto& reveal:state->sectionReveal)reveal.Cancel(true);
        state->presentationMotion.Cancel(true);state->pageTransition.Cancel(true);
        state->presentationFrom.clear();state->appearingNode.reset();
        KillTimer(window,kMotionTimer);state->motionTimerActive=false;
        LayoutToolbar(window,*state);InvalidateRect(window,nullptr,FALSE);}return 0;
    case WM_THEMECHANGED:
        {BOOL dark=Workflow::WorkspaceUI::Current::theme==Workflow::WorkspaceUI::ThemeMode::Dark;
        (void)DwmSetWindowAttribute(window,20,&dark,sizeof(dark));return 0;}
    case WM_DPICHANGED:
        if(state)
        {
            if(const RECT* suggested=reinterpret_cast<const RECT*>(lParam))
                SetWindowPos(window,nullptr,suggested->left,suggested->top,
                    suggested->right-suggested->left,suggested->bottom-suggested->top,
                    SWP_NOACTIVATE|SWP_NOZORDER);
            ApplyUiFont(window,*state);LayoutToolbar(window,*state);InvalidateRect(window,nullptr,FALSE);return 0;
        }
        break;
    case WM_ACTIVATE:
        if(state&&LOWORD(wParam)!=WA_INACTIVE&&!state->showingKeys&&!state->edit&&!state->dragging)
            Sync(*state);
        return 0;
    case WM_GETMINMAXINFO:
        {auto* info=reinterpret_cast<MINMAXINFO*>(lParam);
         const UINT dpi=GetDpiForWindow(window);info->ptMinTrackSize={
             MulDiv(720,static_cast<int>(dpi),96),
             MulDiv(480,static_cast<int>(dpi),96)};return 0;}
    case WM_CLOSE:DestroyWindow(window);return 0;
    case WM_DESTROY:KillTimer(window,kMotionTimer);if(state){
        for(auto button:state->toolbar)RemoveWindowSubclass(button,MapControl,1);
        for(auto child:{state->search,state->toolbarOverflow})RemoveWindowSubclass(child,MapControl,1);
        state->motionTimerActive=false;if(state->edit)DestroyWindow(state->edit);ReleaseBackBuffer(*state);if(state->uiFont)DeleteObject(state->uiFont);delete state;SetWindowLongPtrW(window,GWLP_USERDATA,0);}g_window=nullptr;return 0;
    }
    return DefWindowProcW(window,message,wParam,lParam);
}
}

void ShowMindMapWindow(HWND owner,Application::LiveDocumentController& document)
{
    if(g_window&&IsWindow(g_window)){ShowWindow(g_window,SW_SHOW);SetForegroundWindow(g_window);return;}
    static bool registered=false;if(!registered){WNDCLASSEXW wc{sizeof(wc)};wc.style=CS_DBLCLKS;wc.lpfnWndProc=Procedure;wc.hInstance=GetModuleHandleW(nullptr);wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));wc.lpszClassName=kClassName;wc.hbrBackground=nullptr;registered=RegisterClassExW(&wc)!=0||GetLastError()==ERROR_CLASS_ALREADY_EXISTS;}
    if(!registered)return;auto state=std::make_unique<State>();state->live=&document;
    state->document=document.Capture().mindMap.value_or(MindMap::Document{});
    g_window=CreateWindowExW(WS_EX_APPWINDOW,kClassName,L"Basic_S - Mind Map",
        WS_OVERLAPPEDWINDOW|WS_VISIBLE|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,980,680,owner,nullptr,GetModuleHandleW(nullptr),state.get());
    if(g_window)state.release();
}

bool MindMapIsOpen(){return g_window&&IsWindow(g_window);}
void RelocalizeMindMapWindow()
{
    if(!g_window||!IsWindow(g_window))return;
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(state)Relocalize(g_window,*state);
}

bool TranslateMindMapMessage(MSG& message)
{
    if(!g_window||message.message!=WM_KEYDOWN||!IsWindowEnabled(g_window))return false;
    const HWND focus=GetFocus();
    if(!focus||message.hwnd!=focus||(focus!=g_window&&!IsChild(g_window,focus)))return false;
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state)return false;
    // Do not pass local edits (including Ctrl+Z) through the main shell accelerators.
    if(focus!=g_window)
    {
        if(IsToolbarButton(*state,focus)&&message.wParam==VK_RETURN)
        {SendMessageW(focus,BM_CLICK,0,0);return true;}
        if(IsToolbarButton(*state,focus)&&message.wParam==VK_ESCAPE)
        {SetFocus(g_window);return true;}
        if(IsToolbarButton(*state,focus)&&message.wParam==VK_F1)
            return ExecuteCommand(g_window,*state,IdKeys);
        if(message.wParam==VK_TAB&&!state->edit&&!state->searchIME&&!Composing(focus,message.message))
            return IsDialogMessageW(g_window,&message)!=FALSE;
        TranslateMessage(&message);DispatchMessageW(&message);return true;
    }
    if(!state->edit&&CanvasCommand(message.wParam))
        SendMessageW(g_window,WM_KEYDOWN,message.wParam,message.lParam);
    else if(message.wParam==VK_TAB)SetFocus(GetNextDlgTabItem(g_window,nullptr,FALSE));
    else {TranslateMessage(&message);DispatchMessageW(&message);}
    return true;
}
#ifdef BASICS_MINDMAP_RUNTIME_TESTING
int RuntimeCommandId(MindMapRuntimeTestCommand command)
{
    const int commands[]{IdRoot,IdChild,IdSibling,IdChildRight,IdRename,
        IdDelete,IdCollapse,IdShapeEllipse,IdLayoutRadial,IdTableAddRow,
        IdSetActiveContainer,IdAddToContainer,IdRemoveFromContainer,IdAlignLeft,
        IdRouteStraight,IdRouteOrthogonal,IdUndo,IdRedo,IdCopy,IdPaste,
        IdDuplicate,IdGroup,IdUngroup,IdToggleGrid,IdProperties,IdPanTool,
        IdZoomIn,IdZoomOut,IdResetZoom,IdPageAdd,IdPageDuplicate};
    const auto index=static_cast<std::size_t>(command);
    static_assert(std::size(commands)==31);
    return index<std::size(commands)?commands[index]:0;
}
bool PostMindMapRuntimeTestCommand(MindMapRuntimeTestCommand command)
{
    if(!g_window||!IsWindow(g_window))return false;
    const int id=RuntimeCommandId(command);
    return id!=0&&PostMessageW(g_window,WM_COMMAND,static_cast<WPARAM>(id),0)!=FALSE;
}
bool GetMindMapRuntimeTestNodeRect(std::string_view stableId,RECT& rectangle)
{
    if(!g_window||!IsWindow(g_window))return false;
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state)return false;const MindMap::NodeId id{std::string(stableId)};
    const auto found=state->document.nodes.find(id);if(found==state->document.nodes.end())return false;
    rectangle=NodeRect(*state,found->second);return true;
}
std::size_t GetMindMapRuntimeTestSelectionCount()
{
    if(!g_window||!IsWindow(g_window))return 0;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state?state->selectedNodes.size():0;
}
std::size_t GetMindMapRuntimeTestConnectorSelectionCount()
{
    if(!g_window||!IsWindow(g_window))return 0;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state?state->selectedReferenceLinks.size()+state->selectedParentEdges.size():0;
}
int GetMindMapRuntimeTestToolbarHeight()
{
    if(!g_window||!IsWindow(g_window))return 0;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state?state->toolbarHeight:0;
}
bool SetMindMapRuntimeTestInspectorRouting(int routingIndex)
{
    if(!g_window||!IsWindow(g_window)||routingIndex<0||routingIndex>2)return false;
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state||state->inspectorMode==InspectorMode::Node)return false;
    SendMessageW(state->inspector[3],CB_SETCURSEL,routingIndex,0);
    SendMessageW(g_window,WM_COMMAND,MAKEWPARAM(0,CBN_SELCHANGE),reinterpret_cast<LPARAM>(state->inspector[3]));
    return true;
}
bool ApplyMindMapRuntimeTestInspector()
{
    if(!g_window||!IsWindow(g_window))return false;
    SendMessageW(g_window,WM_COMMAND,IdInspectorApply,0);return true;
}
int GetMindMapRuntimeTestInspectorMode()
{
    if(!g_window||!IsWindow(g_window))return -1;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state?static_cast<int>(state->inspectorMode):-1;
}
int GetMindMapRuntimeTestInspectorRouting()
{
    if(!g_window||!IsWindow(g_window))return -2;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state?static_cast<int>(SendMessageW(state->inspector[3],CB_GETCURSEL,0,0)):-2;
}
bool AreMindMapRuntimeTestInspectorControlsContained()
{
    if(!g_window||!IsWindow(g_window))return false;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state)return false;const auto layout=ResolveWorkspaceLayout(g_window,*state);
    for(const HWND control:state->inspector)if(IsWindowVisible(control))
    {
        RECT rectangle{};GetWindowRect(control,&rectangle);
        MapWindowPoints(nullptr,g_window,reinterpret_cast<POINT*>(&rectangle),2);
        RECT visible=rectangle;HRGN region=CreateRectRgn(0,0,0,0);
        if(GetWindowRgn(control,region)!=ERROR)
        {RECT box{};GetRgnBox(region,&box);visible={rectangle.left+box.left,rectangle.top+box.top,rectangle.left+box.right,rectangle.top+box.bottom};}
        DeleteObject(region);
        if(visible.left<layout.inspectorContentViewport.left||visible.top<layout.inspectorContentViewport.top||
            visible.right>layout.inspectorContentViewport.right||visible.bottom>layout.inspectorContentViewport.bottom)return false;
    }
    return true;
}
bool AreMindMapRuntimeTestPageControlsContained()
{
    if(!g_window||!IsWindow(g_window))return false;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state)return false;const auto workspace=ResolveWorkspaceLayout(g_window,*state);
    const RECT bar=PageTabBar(g_window,*state),add=PageAddButton(g_window,*state);
    const RECT left=PageScrollButton(g_window,*state,false),right=PageScrollButton(g_window,*state,true);
    const auto contained=[&](const RECT& rectangle){return rectangle.left>=bar.left&&
        rectangle.right<=workspace.canvasViewport.right&&rectangle.top>=bar.top&&rectangle.bottom<=bar.bottom;};
    return bar.right<=workspace.canvasViewport.right&&bar.bottom<=workspace.inspectorPanel.bottom&&
        contained(add)&&contained(left)&&contained(right)&&left.right<=right.left&&right.right<=add.left;
}
bool IsMindMapRuntimeTestToolbarOverflowVisible()
{
    if(!g_window||!IsWindow(g_window))return false;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state&&state->toolbarOverflow&&IsWindowVisible(state->toolbarOverflow);
}
std::size_t GetMindMapRuntimeTestHiddenToolbarCount()
{
    if(!g_window||!IsWindow(g_window))return 0;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state?kToolbarDefinitions.size()-state->visibleToolbarCount:0;
}
bool AreMindMapRuntimeTestToolbarControlsContained()
{
    if(!g_window||!IsWindow(g_window))return false;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state)return false;RECT client{};GetClientRect(g_window,&client);
    const auto contained=[&](HWND control)
    {
        if(!control||!IsWindowVisible(control))return true;
        RECT bounds{};GetWindowRect(control,&bounds);
        MapWindowPoints(nullptr,g_window,reinterpret_cast<POINT*>(&bounds),2);
        return bounds.left>=client.left&&bounds.top>=client.top&&
            bounds.right<=client.right&&(bounds.bottom<=state->toolbarHeight||
                (bounds.top>=state->toolbarHeight&&bounds.bottom<=ResolveWorkspaceLayout(g_window,*state).canvasViewport.bottom&&
                 bounds.right<=ResolveWorkspaceLayout(g_window,*state).canvasViewport.right));
    };
    return std::ranges::all_of(state->toolbar,contained)&&contained(state->toolbarOverflow);
}
bool IsMindMapRuntimeTestActivePageTabVisible()
{
    if(!g_window||!IsWindow(g_window))return false;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state)return false;const RECT bar=PageTabBar(g_window,*state);
    const int limit=bar.right-MulDiv(104,static_cast<int>(GetDpiForWindow(g_window)),96);
    for(const auto& [page,rectangle]:PageTabs(g_window,*state))
        if(page==state->document.activePageId)
            return rectangle.left>=bar.left&&rectangle.right<=limit;
    return false;
}
bool GetMindMapRuntimeTestGridVisible()
{
    if(!g_window||!IsWindow(g_window))return false;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state&&state->document.showGrid;
}
HWND GetMindMapRuntimeTestContextEditor()
{
    if(!g_window||!IsWindow(g_window))return nullptr;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state&&state->edit&&IsWindowVisible(state->edit)?state->edit:nullptr;
}
bool SetMindMapRuntimeTestGridVisible(bool visible)
{
    if(!g_window||!IsWindow(g_window))return false;
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state||state->inspectorMode!=InspectorMode::Global)return false;
    SendMessageW(state->inspector[23],BM_SETCHECK,visible?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(g_window,WM_COMMAND,MAKEWPARAM(0,BN_CLICKED),reinterpret_cast<LPARAM>(state->inspector[23]));
    return true;
}
bool SetMindMapRuntimeTestInspectorGlobalScope(bool global)
{
    if(!g_window||!IsWindow(g_window))return false;
    SendMessageW(g_window,WM_COMMAND,global?IdInspectorGlobalTab:IdInspectorIndividualTab,0);
    return true;
}
bool SetMindMapRuntimeTestInspectorNodeWidth(double width)
{
    if(!g_window||!IsWindow(g_window)||!std::isfinite(width)||width<=0.0)return false;
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state||state->inspectorMode!=InspectorMode::Node)return false;
    SetNumber(state->inspector[8],width);
    SendMessageW(g_window,WM_COMMAND,MAKEWPARAM(0,EN_CHANGE),reinterpret_cast<LPARAM>(state->inspector[8]));
    SendMessageW(g_window,WM_COMMAND,MAKEWPARAM(0,EN_KILLFOCUS),reinterpret_cast<LPARAM>(state->inspector[8]));
    return true;
}
bool IsMindMapRuntimeTestMotionActive()
{
    if(!g_window||!IsWindow(g_window))return false;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state&&AnyMotionActive(*state);
}
double GetMindMapRuntimeTestInspectorReveal()
{
    if(!g_window||!IsWindow(g_window))return -1.0;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state?state->inspectorReveal.Current():-1.0;
}
double GetMindMapRuntimeTestScopeIndicator()
{
    if(!g_window||!IsWindow(g_window))return -1.0;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state?state->scopeIndicator.Current():-1.0;
}
double GetMindMapRuntimeTestSectionReveal(int section)
{
    if(!g_window||!IsWindow(g_window)||section<0||section>=3)return -1.0;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state?state->sectionReveal[static_cast<std::size_t>(section)].Current():-1.0;
}
bool ToggleMindMapRuntimeTestInspectorSection(int section)
{
    if(!g_window||!IsWindow(g_window)||section<0||section>=3)return false;
    SendMessageW(g_window,WM_COMMAND,IdInspectorSectionGeneral+section,0);return true;
}
bool SampleMindMapRuntimeTestSectionMotion(int section,double elapsedMilliseconds)
{
    if(!g_window||!IsWindow(g_window)||section<0||section>=3||
        !std::isfinite(elapsedMilliseconds)||elapsedMilliseconds<0.0)return false;
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state)return false;
    (void)state->sectionReveal[static_cast<std::size_t>(section)].Sample(
        Standalone::UIMotion::NowMilliseconds()+elapsedMilliseconds);
    LayoutInspector(g_window,*state);InvalidateRect(g_window,nullptr,FALSE);return true;
}
std::wstring GetMindMapRuntimeTestToolbarText(std::size_t index)
{
    if(!g_window||!IsWindow(g_window)||index>=kMindMapToolbarDefinitionCount)return {};
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state)return {};const int length=GetWindowTextLengthW(state->toolbar[index]);
    std::wstring text(static_cast<std::size_t>(length)+1,L'\0');
    GetWindowTextW(state->toolbar[index],text.data(),length+1);text.resize(length);return text;
}
std::wstring GetMindMapRuntimeTestInspectorText(std::size_t index)
{
    if(!g_window||!IsWindow(g_window)||index>=34)return {};
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state)return {};const int length=GetWindowTextLengthW(state->inspector[index]);
    std::wstring text(static_cast<std::size_t>(length)+1,L'\0');
    GetWindowTextW(state->inspector[index],text.data(),length+1);text.resize(length);return text;
}
std::wstring GetMindMapRuntimeTestInspectorComboText(std::size_t index,int item)
{
    if(!g_window||!IsWindow(g_window)||index>=34||item<0)return {};
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state)return {};const LRESULT length=SendMessageW(state->inspector[index],
        CB_GETLBTEXTLEN,static_cast<WPARAM>(item),0);
    if(length==CB_ERR)return {};std::wstring text(static_cast<std::size_t>(length)+1,L'\0');
    SendMessageW(state->inspector[index],CB_GETLBTEXT,static_cast<WPARAM>(item),
        reinterpret_cast<LPARAM>(text.data()));text.resize(static_cast<std::size_t>(length));return text;
}
bool ClickMindMapRuntimeTestToolbar(MindMapRuntimeTestCommand command)
{
    if(!g_window||!IsWindow(g_window))return false;
    const int id=RuntimeCommandId(command);if(id==0)return false;
    auto* state=reinterpret_cast<State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state)return false;
    const auto found=std::find_if(kToolbarDefinitions.begin(),kToolbarDefinitions.end(),
        [id](const auto& definition){return definition.command==id;});
    if(found==kToolbarDefinitions.end())return false;
    const HWND button=state->toolbar[static_cast<std::size_t>(
        found-kToolbarDefinitions.begin())];
    RECT client{};GetClientRect(button,&client);
    const LPARAM point=MAKELPARAM((client.left+client.right)/2,
        (client.top+client.bottom)/2);
    SendMessageW(button,WM_LBUTTONDOWN,MK_LBUTTON,point);
    SendMessageW(button,WM_LBUTTONUP,0,point);
    return true;
}
bool SetMindMapRuntimeTestMotionPreference(int preference)
{
    if(preference<0){g_testMotionPreference.reset();return true;}
    if(preference>static_cast<int>(UIMotion::Preference::Disabled))return false;
    g_testMotionPreference=static_cast<UIMotion::Preference>(preference);return true;
}
std::size_t GetMindMapRuntimeTestPageCount()
{
    if(!g_window||!IsWindow(g_window))return 0;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    return state?state->document.Pages().size():0;
}
bool HasMindMapRuntimeTestOpaqueChromeTextBackground()
{
    if(!g_window||!IsWindow(g_window))return false;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state||!state->backBuffer)return false;
    RedrawWindow(g_window,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW);
    RECT client{};GetClientRect(g_window,&client);
    const auto workspace=ResolveWorkspaceLayout(g_window,*state);
    const std::array regions{
        PageTabBar(g_window,*state),
        RECT{12,client.bottom-32,workspace.canvasViewport.right-12,client.bottom-6}};
    std::size_t opaqueWhitePixels=0;
    for(const auto& region:regions)
        for(int y=(std::max)(0L,region.top);y<(std::min)(client.bottom,region.bottom);++y)
            for(int x=(std::max)(0L,region.left);x<(std::min)(client.right,region.right);++x)
                if(GetPixel(state->backBuffer,x,y)==RGB(255,255,255)&&
                    ++opaqueWhitePixels>32)return true;
    return false;
}
bool HasMindMapRuntimeTestSelectedObjectGlow()
{
    if(!g_window||!IsWindow(g_window))return false;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state||!state->backBuffer||state->selectedNodes.empty())return false;
    RedrawWindow(g_window,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW);
    const double strength=0.65+0.35*(1.0-state->selectionFeedback.Current());
    std::array<COLORREF,3> colors{};
    for(int layer=1;layer<=3;++layer)colors[static_cast<std::size_t>(layer-1)]=
        BlendWorkspaceColor(Workflow::WorkspaceUI::Current::Background,
            Workflow::WorkspaceUI::Current::Accent,(0.10+0.08*(4-layer))*strength);
    for(const auto& id:state->selectedNodes)
    {
        const auto found=state->document.nodes.find(id);if(found==state->document.nodes.end())continue;
        const RECT node=NodeRect(*state,found->second);RECT halo=node;InflateRect(&halo,8,8);
        for(int y=halo.top;y<halo.bottom;++y)for(int x=halo.left;x<halo.right;++x)
        {
            POINT point{x,y};if(PtInRect(&node,point))continue;
            const COLORREF pixel=GetPixel(state->backBuffer,x,y);
            if(std::ranges::find(colors,pixel)!=colors.end())return true;
        }
    }
    return false;
}
std::size_t GetMindMapRuntimeTestHighlightedParentEdgeCount()
{
    if(!g_window||!IsWindow(g_window))return 0;
    const auto* state=reinterpret_cast<const State*>(GetWindowLongPtrW(g_window,GWLP_USERDATA));
    if(!state)return 0;return static_cast<std::size_t>(std::count_if(
        state->document.nodes.begin(),state->document.nodes.end(),
        [&](const auto& item){return item.second.parent&&
            IsHighlightedParentEdge(*state,item.first);}));
}
void ResetMindMapRuntimeTestRenderingDiagnostics()
{g_renderingDiagnostics={};}
MindMapRenderingDiagnostics GetMindMapRuntimeTestRenderingDiagnostics()
{
    const auto summarize=[](std::vector<double> values)
    {
        struct Result{double average{},p95{},maximum{};} result;
        if(values.empty())return result;
        result.average=std::accumulate(values.begin(),values.end(),0.0)/values.size();
        std::sort(values.begin(),values.end());
        result.p95=values[static_cast<std::size_t>(std::ceil(values.size()*0.95))-1];
        result.maximum=values.back();return result;
    };
    const auto timers=summarize(g_renderingDiagnostics.timerIntervals);
    const auto paints=summarize(g_renderingDiagnostics.paintIntervals);
    const auto durations=summarize(g_renderingDiagnostics.paintDurations);
    return {g_renderingDiagnostics.timerCallbacks,g_renderingDiagnostics.paintCalls,
        g_renderingDiagnostics.layoutCalls,g_renderingDiagnostics.childPositionCalls,
        g_renderingDiagnostics.childVisibilityCalls,g_renderingDiagnostics.eraseCalls,
        timers.average,timers.p95,timers.maximum,paints.average,paints.p95,
        paints.maximum,durations.average,durations.p95,durations.maximum};
}
#endif
}
