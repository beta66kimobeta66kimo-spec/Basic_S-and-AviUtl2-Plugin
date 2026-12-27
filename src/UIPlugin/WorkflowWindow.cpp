#include "../Standalone/ShellSurfaces.h"
#include "Workflow/StudyJob.h"
#include "Workflow/WorkspaceAppearance.h"
#include "Workflow/OutputWorkflowNode.h"
#include "WorkflowWindow.h"

#include "UIStrings.h"
#include "CompositeEditorWindow.h"
#include "MatrixEditorWindow.h"
#include "WorkflowProjectionPageWindow.h"
#include "Workflow/WorkflowWorkspaceUI.h"
#include "Workflow/WorkflowCanvasModel.h"
#include "Workflow/WorkflowCanvasExport.h"
#include "Workflow/WorkflowCanvasGdi.h"
#include "Workflow/WorkflowCanvasPresentation.h"
#include "Workflow/WorkflowCanvasScene.h"
#include "Workflow/WorkflowWorkspaceTabs.h"
#include "Workflow/WorkflowNodeLibrary.h"
#include "Workflow/WorkflowExecutionPlan.h"
#include "Workflow/WorkflowInspectorPresentation.h"
#include "Workflow/WorkflowDatasetAnalysisDialog.h"
#include "Workflow/WorkflowPresentationHistory.h"
#include "Workflow/WorkflowShortcutRouting.h"
#include "Workflow/WorkflowWin32Layout.h"

#include <commctrl.h>
#include <commdlg.h>
#include <windowsx.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <fstream>
#include <filesystem>
#include <limits>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace
{
using namespace Workflow;

constexpr wchar_t kWindowClass[] = L"DataVisualizationWorkflowWindow";
constexpr wchar_t kExportDialogClass[] = L"DataVisualizationWorkflowExportDialog";
constexpr int kAddDataId = 41001;
constexpr int kAddChartId = 41002;
constexpr int kFitAllId = 41003;
constexpr int kNavigateId = 41004;
constexpr int kAddMatrixSourceId = 41005;
constexpr int kAddMatrixOperationId = 41006;
constexpr int kRunId = 41007;
constexpr int kAddHeatmapId = 41008;
constexpr int kAddOutputId = 41009;
constexpr int kAddCompositeId = 41014;
constexpr int kShortcutsId = 41015;
constexpr int kApplyFormalId = 41016;
constexpr int kClearFormalId = 41017;
constexpr int kAddSectionId = 41018;
constexpr int kExportWorkflowId = 41019;
constexpr int kResetViewId = 41028;
constexpr int kAddStyleId = 41020;
constexpr int kAddAnimationId = 41021;
constexpr int kAddStatisticalAnalysisId = 41022;
constexpr int kAddFunctionId = 41023;
constexpr int kAddTransitionId = 41024;
constexpr int kAddRelationSamplingId = 41025;
constexpr int kAddDatasetTransformationId = 41026;
constexpr int kAddDatasetStatisticsId = 41027;
constexpr int kRenameId = 41010;
constexpr int kPropertiesId = 41011;
constexpr int kDisconnectAllId = 41012;
constexpr int kDeleteId = 41013;
constexpr int kDisconnectBaseId = 42000;
constexpr int kAddToSectionBaseId = 43000;
constexpr int kRemoveFromSectionId = 44000;
constexpr int kFitSectionId = 44001;
constexpr int kCollapseSectionId = 44002;
constexpr int kMergeSectionsId = 44003;
constexpr int kCreateSectionFromSelectionId = 44004;
constexpr int kEdgeAutoRouteId = 44005;
constexpr int kEdgeManualRouteId = 44006;
constexpr int kEdgeAddControlPointId = 44019;
constexpr int kEdgeRemoveControlPointId = 44020;
constexpr int kEdgeResetRouteId = 44007;
constexpr int kFitSelectionId = 44008;
constexpr int kDuplicateSelectionId = 44009;
constexpr int kAlignBaseId = 44100;
constexpr int kDistributeBaseId = 44110;
constexpr UINT kFinishRenameMessage = WM_APP + 43;
constexpr UINT kHostedShortcutMessage = WM_APP + 44;
constexpr int kExportFormatId = 41100;
constexpr int kExportBackgroundId = 41101;
constexpr int kExportGridId = 41102;
constexpr int kExportScaleId = 41103;
constexpr int kExportScaleVectorId = 41104;
constexpr int kExportRangeId = 41105;
constexpr int kExportConfirmId = 41106;
constexpr int kExportCancelId = 41107;

constexpr int kExportFormatLabelId = 41108;
constexpr int kExportBackgroundLabelId = 41109;
constexpr int kExportGridLabelId = 41110;
constexpr int kExportScaleLabelId = 41111;
constexpr int kExportRangeLabelId = 41112;
constexpr int kSectionAppearanceLabelId = 41200;
constexpr int kSectionTitleLabelId = 41201;
constexpr int kSectionTitleEditId = 41202;
constexpr int kSectionBackgroundLabelId = 41203;
constexpr int kSectionBackgroundColorId = 41204;
constexpr int kSectionBackgroundOpacityLabelId = 41205;
constexpr int kSectionBackgroundOpacitySliderId = 41206;
constexpr int kSectionBackgroundOpacityEditId = 41207;
constexpr int kSectionBorderLabelId = 41208;
constexpr int kSectionBorderColorId = 41209;
constexpr int kSectionBorderOpacityLabelId = 41210;
constexpr int kSectionBorderOpacitySliderId = 41211;
constexpr int kSectionBorderOpacityEditId = 41212;
constexpr int kSectionBorderWidthLabelId = 41213;
constexpr int kSectionBorderWidthEditId = 41214;
constexpr int kSectionTitleColorLabelId = 41215;
constexpr int kSectionTitleColorId = 41216;
constexpr int kConnectionStyleLabelId = 41217;
constexpr int kConnectionStyleComboId = 41218;
constexpr int kNodeLibraryCategoryBaseId = 41300;
constexpr int kNodeLibraryScrollId = 41310;
constexpr int kLibraryFindId = 41320;
constexpr UINT_PTR kNodeLibraryAnimationTimerId = 41311;

enum class DragMode { None, Node, ResizeNode, Section, ResizeSection,
    RouteHandle, Pan, Marquee, Connection };
enum class ResizeEdge { None, Right, Bottom, Corner };

struct WindowState
{
    std::shared_ptr<StudyJob> study;
    std::optional<NodeId> studyTarget;
    int libraryGrab=-1,libraryWheel=0;
    bool libraryHover=false;
    size_t reported=SIZE_MAX;
    std::weak_ptr<DatasetTransformationNodeState> watch;
    std::optional<NodeId> watchId;
    bool automatic=false;
    std::weak_ptr<DatasetTransformationNodeState> precisionOwner;
    std::uint64_t precisionGeneration=0;
    std::optional<FitPrecision> precision;
    WorkspaceUI::Native::PaintBuffer paintBuffer;
    WorkflowCanvasModel* model = nullptr;
    std::unique_ptr<WorkflowPresentationHistory> ownedPresentationHistory;
    WorkflowPresentationHistory* presentationHistory = nullptr;
    WorkflowHistoryCommandCallback historyCommand = nullptr;
    void* historyContext = nullptr;
    WorkflowNavigateCallback navigate = nullptr;
    void* navigateContext = nullptr;
    RECT left{};
    RECT canvas{};
    RECT right{};
    DragMode drag = DragMode::None;
    std::optional<NodeId> dragNode;
    std::optional<NodeId> resizeNode;
    std::optional<WorkflowSectionId> dragSection;
    std::optional<WorkflowSectionId> resizeSection;
    ResizeEdge resizeEdge = ResizeEdge::None;
    std::set<NodeId> selectedNodes;
    std::optional<WorkflowSectionId> selectedSection;
    std::set<WorkflowSectionId> selectedSections;
    std::optional<ConnectionId> selectedConnection;
    std::optional<WorkflowConnectionPresentation::Handle> routeHandle;
    POINT marqueeStart{};
    POINT marqueeCurrent{};
    bool marqueeActive = false;
    bool spacePan = false;
    std::vector<NodeId> clipboard;
    std::size_t pasteCount = 0;
    std::optional<std::pair<NodeId, PortId>> connectionOrigin;
    POINT lastMouse{};
    POINT connectionCursor{};
    POINT contextPoint{};
    HWND renameEdit = nullptr;
    std::optional<NodeId> renameNode;
    std::optional<WorkflowSectionId> renameSection;
    std::vector<ConnectionId> disconnectMenuIds;
    std::vector<WorkflowSectionId> sectionMenuIds;
    WorkflowExportOptions exportOptions{};
    bool synchronizingPresentationControls = false;
    WorkflowWorkspaceTabs workspaceTabs{"Workflow"};
    RECT tabBar{};
    Standalone::UIMotion::Value tabIndicatorLeft,tabIndicatorRight;
    bool tabIndicatorInitialized=false;
    RECT workspaceContent{};
    struct TabHitRegion
    {
        WorkflowWorkspaceTabId id = 0;
        RECT bounds{};
        RECT closeBounds{};
    };
    std::vector<TabHitRegion> tabHitRegions;
    NodeLibraryState nodeLibraryState{};
    std::wstring libraryFilter;
    int libraryBeforeFilter=0;
    NodeLibraryLayout nodeLibraryLayout{};
    std::uint64_t nodeLibraryLayoutRevision = 0;
    std::uint64_t nodeLibraryPaintRevision = 0;
    RECT nodeLibraryViewport{};
    int nodeLibraryHotId = 0;
    int nodeLibraryPressedId = 0;
    bool nodeLibraryTrackingLeave = false;
    ULONGLONG nodeLibraryAnimationTick = 0;
#if defined(_DEBUG)
    std::vector<std::string> nodeLibraryDiagnostics;
#endif
};

struct WindowCreateArguments
{
    WorkflowCanvasModel* model = nullptr;
    WorkflowNavigateCallback navigate = nullptr;
    void* navigateContext = nullptr;
    WorkflowPresentationHistory* externalHistory = nullptr;
    WorkflowHistoryCommandCallback historyCommand = nullptr;
    void* historyContext = nullptr;
};

HWND g_window = nullptr;
std::unique_ptr<WorkflowCanvasModel> g_model;

void RefreshPresentationControls(HWND window, WindowState& state);
void RemoveWorkspaceTabsForNode(HWND window, WindowState& state,
    const NodeId& nodeId);
void ClearSelection(WindowState& state);
void ActivateWorkspaceTab(HWND window, WindowState& state,
    WorkflowWorkspaceTabId tabId);
void CloseWorkspaceTab(HWND window, WindowState& state,
    WorkflowWorkspaceTabId tabId);

bool ExecutePresentationEdit(WindowState& state, std::string label,
    const std::function<bool()>& mutation, bool canonicalMutation = true)
{
    if (!canonicalMutation)
        return mutation && mutation();
    const bool changed = state.presentationHistory &&
        state.presentationHistory->Execute(std::move(label), mutation);
    if (changed && canonicalMutation && state.navigate)
        state.navigate(WorkflowWindowEvent::PersistentPresentationChanged,
            state.model->Session().Current(), state.model->InstanceStore(),
            state.model->Runtime(), nullptr, "", state.navigateContext);
    return changed;
}

void NotifyStructuralMutation(WindowState& state)
{
    if (!state.navigate) return;
    state.navigate(WorkflowWindowEvent::GraphBindingChanged,
        state.model->Session().Current(), state.model->InstanceStore(),
        state.model->Runtime(), nullptr, "", state.navigateContext);
}

void ReconcileAfterHistoryRestore(HWND window, WindowState& state)
{
    for (auto iterator = state.selectedNodes.begin();
        iterator != state.selectedNodes.end();)
        if (!state.model->Runtime().Graph().FindNode(*iterator))
            iterator = state.selectedNodes.erase(iterator);
        else ++iterator;
    if (state.selectedConnection && !state.model->Runtime().Graph().FindConnection(
            *state.selectedConnection))
        state.selectedConnection.reset();
    state.routeHandle.reset();
    for (auto iterator = state.selectedSections.begin();
        iterator != state.selectedSections.end();)
        if (!state.model->Sections().contains(*iterator))
            iterator = state.selectedSections.erase(iterator);
        else ++iterator;
    if (state.selectedSection &&
        !state.model->Sections().contains(*state.selectedSection))
        state.selectedSection.reset();

    std::vector<NodeId> staleTabs;
    for (const auto& tab : state.workspaceTabs.Tabs())
        if (tab.nodeId && !state.model->Runtime().Graph().FindNode(*tab.nodeId))
            staleTabs.push_back(*tab.nodeId);
    for (const auto& nodeId : staleTabs)
        RemoveWorkspaceTabsForNode(window, state, nodeId);
    state.model->Session().Reconcile();
    RefreshPresentationControls(window, state);
}

bool ExecuteWorkflowShortcut(HWND window, WindowState& state,
    WorkflowShortcutCommand command)
{
    if (command == WorkflowShortcutCommand::ActivateNextTab ||
        command == WorkflowShortcutCommand::ActivatePreviousTab)
    {
        if (state.workspaceTabs.ActivateNext(
                command == WorkflowShortcutCommand::ActivatePreviousTab))
            ActivateWorkspaceTab(window, state, state.workspaceTabs.ActiveId());
        return true;
    }
    if (command == WorkflowShortcutCommand::CloseTab)
    {
        CloseWorkspaceTab(window, state, state.workspaceTabs.ActiveId());
        return true;
    }
    if (command != WorkflowShortcutCommand::Undo &&
        command != WorkflowShortcutCommand::Redo)
    {
        return false;
    }
    const bool changed = state.historyCommand
        ? state.historyCommand(command == WorkflowShortcutCommand::Redo,
            state.historyContext)
        : command == WorkflowShortcutCommand::Redo
            ? state.presentationHistory->Redo() : state.presentationHistory->Undo();
    if (changed)
    {
        ReconcileAfterHistoryRestore(window, state);
        if (state.historyCommand && state.navigate)
            state.navigate(WorkflowWindowEvent::HistoryRestored,
                state.model->Session().Current(), state.model->InstanceStore(),
                state.model->Runtime(), nullptr, "", state.navigateContext);
        else
            NotifyStructuralMutation(state);
        InvalidateRect(window, nullptr, FALSE);
    }
    return true;
}

bool DeleteSelectedNodes(HWND window, WindowState& state)
{
    if (state.selectedNodes.empty()) return false;
    const std::vector<NodeId> nodes(
        state.selectedNodes.begin(), state.selectedNodes.end());
    std::vector<bool> outputNodes;
    outputNodes.reserve(nodes.size());
    for (const auto& nodeId : nodes)
    {
        const WorkflowNode* node = state.model->Runtime().Graph().FindNode(nodeId);
        if (!node) return false;
        outputNodes.push_back(node->TypeIdentity() == "output");
    }

    const bool changed = state.presentationHistory &&
        state.presentationHistory->Execute("Delete nodes", [&]
        {
            for (const auto& nodeId : nodes)
                if (!state.model->DeleteNode(nodeId)) return false;
            return true;
        });
    if (!changed) return false;

    for (const auto& nodeId : nodes)
        RemoveWorkspaceTabsForNode(window, state, nodeId);
    ClearSelection(state);
    if (state.navigate)
        for (std::size_t index = 0; index < nodes.size(); ++index)
            state.navigate(outputNodes[index] ? WorkflowWindowEvent::OutputDeleted :
                    WorkflowWindowEvent::NodeDeleted,
                state.model->Session().Current(), state.model->InstanceStore(),
                state.model->Runtime(), &nodes[index], "", state.navigateContext);
    RefreshPresentationControls(window, state);
    InvalidateRect(window, nullptr, FALSE);
    return true;
}
void DrawTextLine(HDC dc, const std::wstring& text, RECT rectangle,
    COLORREF color, UINT format);

bool NodeLibraryOverlayEnabled() noexcept
{
#if defined(_DEBUG)
    wchar_t value[8]{};
    return GetEnvironmentVariableW(L"BASIC_S_NODE_LIBRARY_OVERLAY", value,
        static_cast<DWORD>(std::size(value))) != 0 && value[0] != L'0';
#else
    return false;
#endif
}

double DpiScale(HWND window) noexcept
{
    return static_cast<double>(GetDpiForWindow(window)) / 96.0;
}

int Scaled(HWND window, int pixels) noexcept
{
    return ScaleWorkflowPixel(DpiScale(window), pixels);
}

int NodeLibraryCategoryControlId(NodeLibraryCategory category) noexcept
{
    return kNodeLibraryCategoryBaseId +
        static_cast<int>(NodeLibraryCategoryIndex(category));
}

std::optional<NodeLibraryCategory> NodeLibraryCategoryFromControlId(
    int controlId) noexcept
{
    const int index = controlId - kNodeLibraryCategoryBaseId;
    if (index < 0 || index >=
        static_cast<int>(NodeLibraryCategory::Count)) return std::nullopt;
    return static_cast<NodeLibraryCategory>(index);
}

int NodeControlId(WorkflowNodeFactoryKind kind) noexcept
{
    switch (kind)
    {
    case WorkflowNodeFactoryKind::Data: return kAddDataId;
    case WorkflowNodeFactoryKind::Chart: return kAddChartId;
    case WorkflowNodeFactoryKind::Function: return kAddFunctionId;
    case WorkflowNodeFactoryKind::Style: return kAddStyleId;
    case WorkflowNodeFactoryKind::Animation: return kAddAnimationId;
    case WorkflowNodeFactoryKind::StatisticalAnalysis:
        return kAddStatisticalAnalysisId;
    case WorkflowNodeFactoryKind::RelationSampling:
        return kAddRelationSamplingId;
    case WorkflowNodeFactoryKind::DatasetTransformation:
        return kAddDatasetTransformationId;
    case WorkflowNodeFactoryKind::DatasetStatistics:
        return kAddDatasetStatisticsId;
    case WorkflowNodeFactoryKind::MatrixSource: return kAddMatrixSourceId;
    case WorkflowNodeFactoryKind::MatrixOperation: return kAddMatrixOperationId;
    case WorkflowNodeFactoryKind::Heatmap: return kAddHeatmapId;
    case WorkflowNodeFactoryKind::Composite: return kAddCompositeId;
    case WorkflowNodeFactoryKind::Transition: return kAddTransitionId;
    case WorkflowNodeFactoryKind::Output: return kAddOutputId;
    default: return 0;
    }
}

UIStringKey NodeLibraryCategoryStringKey(NodeLibraryCategory category) noexcept
{
    switch (category)
    {
    case NodeLibraryCategory::Data: return UIStringKey::NodeLibraryData;
    case NodeLibraryCategory::Visualization:
        return UIStringKey::NodeLibraryVisualization;
    case NodeLibraryCategory::Analysis: return UIStringKey::NodeLibraryAnalysis;
    case NodeLibraryCategory::VisualEditing:
        return UIStringKey::NodeLibraryVisualEditing;
    case NodeLibraryCategory::CompositionOutput:
        return UIStringKey::NodeLibraryCompositionOutput;
    default: return UIStringKey::NodeLibraryData;
    }
}

UIStringKey NodeLibraryNodeStringKey(WorkflowNodeFactoryKind kind) noexcept
{
    switch (kind)
    {
    case WorkflowNodeFactoryKind::Data: return UIStringKey::Data;
    case WorkflowNodeFactoryKind::Chart: return UIStringKey::Chart;
    case WorkflowNodeFactoryKind::Function: return UIStringKey::WorkflowFunction;
    case WorkflowNodeFactoryKind::Style: return UIStringKey::Style;
    case WorkflowNodeFactoryKind::Animation: return UIStringKey::Animation;
    case WorkflowNodeFactoryKind::StatisticalAnalysis:
        return UIStringKey::NodeLibraryAnalysis;
    case WorkflowNodeFactoryKind::RelationSampling:
        return UIStringKey::RelationSampling;
    case WorkflowNodeFactoryKind::DatasetTransformation:
        return UIStringKey::Transform;
    case WorkflowNodeFactoryKind::DatasetStatistics:
        return UIStringKey::AnalysisPage;
    case WorkflowNodeFactoryKind::MatrixSource: return UIStringKey::MatrixSource;
    case WorkflowNodeFactoryKind::MatrixOperation:
        return UIStringKey::MatrixOperationNode;
    case WorkflowNodeFactoryKind::Heatmap: return UIStringKey::Heatmap;
    case WorkflowNodeFactoryKind::Composite: return UIStringKey::Composite;
    case WorkflowNodeFactoryKind::Transition: return UIStringKey::Transition;
    case WorkflowNodeFactoryKind::Output: return UIStringKey::Output;
    default: return UIStringKey::Data;
    }
}

struct NodeLibraryHit { int id = 0; };

bool Contains(const RECT& rectangle, POINT point);

std::optional<NodeLibraryHit> HitNodeLibraryRow(
    const WindowState& state, POINT point) noexcept
{
    if (!state.workspaceTabs.IsWorkflowActive() ||
        !Contains(state.nodeLibraryViewport, point)) return std::nullopt;
    const auto hit = HitTestNodeLibraryLayout(state.nodeLibraryLayout,
        point.y - state.nodeLibraryViewport.top);
    if (!hit) return std::nullopt;
    const auto& row = state.nodeLibraryLayout.rows[hit->rowIndex];
    return NodeLibraryHit{row.categoryHeader
        ? NodeLibraryCategoryControlId(row.category)
        : NodeControlId(row.nodeKind)};
}

std::wstring Wide(std::string_view value)
{
    if (value.empty()) return {};
    const int count = MultiByteToWideChar(CP_UTF8, 0, value.data(),
        static_cast<int>(value.size()), nullptr, 0);
    if (count <= 0) return {};
    std::wstring result(static_cast<size_t>(count), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.data(),
        static_cast<int>(value.size()), result.data(), count);
    return result;
}

std::string Utf8(std::wstring_view value)
{
    if (value.empty()) return {};
    const int count = WideCharToMultiByte(CP_UTF8, 0, value.data(),
        static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (count <= 0) return {};
    std::string result(static_cast<size_t>(count), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.data(),
        static_cast<int>(value.size()), result.data(), count, nullptr, nullptr);
    return result;
}

WindowState* State(HWND window)
{
    return reinterpret_cast<WindowState*>(GetWindowLongPtrW(window, GWLP_USERDATA));
}

bool Contains(const RECT& rectangle, POINT point)
{
    return point.x >= rectangle.left && point.x < rectangle.right &&
        point.y >= rectangle.top && point.y < rectangle.bottom;
}

WorkflowPoint CanvasPoint(const WindowState& state, POINT client)
{
    return {static_cast<double>(client.x - state.canvas.left),
        static_cast<double>(client.y - state.canvas.top)};
}

POINT ClientPoint(const WindowState& state, WorkflowPoint canvas)
{
    return {state.canvas.left + static_cast<LONG>(std::lround(canvas.x)),
        state.canvas.top + static_cast<LONG>(std::lround(canvas.y))};
}

WorkflowSceneTransform EditorTransform(const WindowState& state)
{
    return {{static_cast<double>(state.canvas.left),
        static_cast<double>(state.canvas.top)},
        state.model->Viewport().Pan(), state.model->Viewport().Zoom()};
}

POINT ScenePoint(const WorkflowSceneTransform& transform, WorkflowPoint world)
{
    const WorkflowPoint point = TransformWorkflowScenePoint(transform, world);
    return {static_cast<LONG>(std::lround(point.x)),
        static_cast<LONG>(std::lround(point.y))};
}

RECT SceneNodeRect(const WorkflowSceneTransform& transform,
    const NodePresentation& presentation)
{
    const WorkflowRect logical = NodePresentationBounds(presentation);
    const POINT topLeft = ScenePoint(transform, {logical.left, logical.top});
    const POINT bottomRight = ScenePoint(transform, {logical.right, logical.bottom});
    return {topLeft.x, topLeft.y, bottomRight.x, bottomRight.y};
}

RECT SceneSectionRect(const WorkflowSceneTransform& transform,
    const WorkflowSectionPresentation& presentation)
{
    const WorkflowRect logical = SectionPresentationBounds(presentation);
    const POINT topLeft = ScenePoint(transform, {logical.left, logical.top});
    const POINT bottomRight = ScenePoint(transform, {logical.right, logical.bottom});
    return {topLeft.x, topLeft.y, bottomRight.x, bottomRight.y};
}

RECT NodeRect(const WindowState& state, const NodePresentation& presentation)
{
    return SceneNodeRect(EditorTransform(state), presentation);
}

RECT SectionRect(const WindowState& state,
    const WorkflowSectionPresentation& presentation)
{
    return SceneSectionRect(EditorTransform(state), presentation);
}

POINT ScenePortPoint(const WorkflowSceneTransform& transform,
    const NodePresentation& presentation, const WorkflowNode& node,
    const PortDescriptor& selected)
{
    std::size_t index = 0, count = 0;
    for (const auto& port : node.Ports())
        if (port.direction == selected.direction)
        {
            if (port.id == selected.id) index = count;
            ++count;
        }
    return ScenePoint(transform, CalculateNodePortAnchor(
        presentation, selected.direction, index, count, selected.side));
}

POINT PortPoint(const WindowState& state, const NodePresentation& presentation,
    const WorkflowNode& node, const PortDescriptor& selected)
{
    return ScenePortPoint(EditorTransform(state), presentation, node, selected);
}

std::optional<POINT> PortPoint(const WindowState& state,
    const NodePresentation& presentation, const NodeId& nodeId,
    const PortId& portId)
{
    const WorkflowNode* node = state.model->Runtime().Graph().FindNode(nodeId);
    const PortDescriptor* port = node ? node->FindPort(portId) : nullptr;
    return node && port ? std::optional<POINT>{PortPoint(
        state, presentation, *node, *port)} : std::nullopt;
}

struct PortHit
{
    NodeId nodeId;
    PortId portId;
    PortDirection direction;
};

std::optional<NodeId> HitNode(const WindowState& state, POINT point)
{
    for (auto it = state.model->Presentations().rbegin();
        it != state.model->Presentations().rend(); ++it)
        if (state.model->IsNodeVisible(it->first) &&
            Contains(NodeRect(state, it->second), point)) return it->first;
    return std::nullopt;
}

std::optional<WorkflowSectionId> HitSection(const WindowState& state, POINT point)
{
    for (auto it = state.model->Sections().rbegin();
        it != state.model->Sections().rend(); ++it)
        if (Contains(SectionRect(state, it->second), point)) return it->first;
    return std::nullopt;
}

ResizeEdge HitResizeHandle(const RECT& rectangle, POINT point, int radius)
{
    const bool nearRight = std::abs(point.x - rectangle.right) <= radius &&
        point.y >= rectangle.top && point.y <= rectangle.bottom + radius;
    const bool nearBottom = std::abs(point.y - rectangle.bottom) <= radius &&
        point.x >= rectangle.left && point.x <= rectangle.right + radius;
    if (nearRight && nearBottom) return ResizeEdge::Corner;
    if (nearRight) return ResizeEdge::Right;
    if (nearBottom) return ResizeEdge::Bottom;
    return ResizeEdge::None;
}

bool IsTextInputFocus(HWND window)
{
    const HWND focus = GetFocus();
    if (!focus || focus == window) return false;
    wchar_t className[32]{};
    GetClassNameW(focus, className, static_cast<int>(std::size(className)));
    return _wcsicmp(className, L"Edit") == 0 ||
        _wcsicmp(className, L"ComboBox") == 0;
}

RECT MarqueeRect(const WindowState& state)
{
    return {
        (std::min)(state.marqueeStart.x, state.marqueeCurrent.x),
        (std::min)(state.marqueeStart.y, state.marqueeCurrent.y),
        (std::max)(state.marqueeStart.x, state.marqueeCurrent.x),
        (std::max)(state.marqueeStart.y, state.marqueeCurrent.y)};
}

bool Intersects(const RECT& left, const RECT& right)
{
    return left.left < right.right && left.right > right.left &&
        left.top < right.bottom && left.bottom > right.top;
}

void ClearSelection(WindowState& state)
{
    state.selectedNodes.clear();
    state.selectedSection.reset();
    state.selectedSections.clear();
    state.selectedConnection.reset();
    state.routeHandle.reset();
    state.model->Session().Clear();
    if (g_window) RefreshPresentationControls(g_window, state);
}

void SelectOnly(WindowState& state, const NodeId& nodeId)
{
    state.selectedSection.reset();
    state.selectedSections.clear();
    state.selectedConnection.reset();
    state.routeHandle.reset();
    state.selectedNodes.clear();
    state.selectedNodes.insert(nodeId);
    (void)state.model->SelectNode(nodeId);
    if (g_window) RefreshPresentationControls(g_window, state);
}

void SelectSectionOnly(WindowState& state, const WorkflowSectionId& sectionId)
{
    state.selectedNodes.clear();
    state.selectedSection = sectionId;
    state.selectedSections.clear();
    state.selectedSections.insert(sectionId);
    state.selectedConnection.reset();
    state.routeHandle.reset();
    state.model->Session().Clear();
    if (g_window) RefreshPresentationControls(g_window, state);
}

void ToggleSectionSelection(WindowState& state, const WorkflowSectionId& sectionId)
{
    state.selectedNodes.clear();
    state.selectedConnection.reset();
    state.routeHandle.reset();
    state.model->Session().Clear();
    if (state.selectedSections.contains(sectionId))
        state.selectedSections.erase(sectionId);
    else state.selectedSections.insert(sectionId);
    state.selectedSection = state.selectedSections.empty()
        ? std::nullopt : std::optional<WorkflowSectionId>{sectionId};
    if (g_window) RefreshPresentationControls(g_window, state);
}

void SelectConnectionOnly(WindowState& state, const ConnectionId& connectionId)
{
    state.selectedNodes.clear();
    state.selectedSection.reset();
    state.selectedSections.clear();
    if (!state.selectedConnection || *state.selectedConnection != connectionId)
        state.routeHandle.reset();
    state.selectedConnection = connectionId;
    state.model->Session().Clear();
    if (g_window) RefreshPresentationControls(g_window, state);
}

void ToggleSelection(WindowState& state, const NodeId& nodeId)
{
    state.selectedSection.reset();
    state.selectedSections.clear();
    state.selectedConnection.reset();
    state.routeHandle.reset();
    if (state.selectedNodes.contains(nodeId))
    {
        state.selectedNodes.erase(nodeId);
        if (state.model->Session().Current().activeNodeId == nodeId)
            state.model->Session().Clear();
    }
    else
    {
        state.selectedNodes.insert(nodeId);
        (void)state.model->SelectNode(nodeId);
    }
    if (g_window) RefreshPresentationControls(g_window, state);
}

void AddSelection(WindowState& state, const NodeId& nodeId)
{
    state.selectedSection.reset();
    state.selectedSections.clear();
    state.selectedConnection.reset();
    state.routeHandle.reset();
    state.selectedNodes.insert(nodeId);
    (void)state.model->SelectNode(nodeId);
    if (g_window) RefreshPresentationControls(g_window, state);
}

void ApplyMarqueeSelection(WindowState& state, bool additive)
{
    if (!additive) ClearSelection(state);
    const RECT marquee = MarqueeRect(state);
    for (const auto& [nodeId, presentation] : state.model->Presentations())
        if (state.model->IsNodeVisible(nodeId) &&
            Intersects(NodeRect(state, presentation), marquee))
        {
            state.selectedNodes.insert(nodeId);
            (void)state.model->SelectNode(nodeId);
        }
}

void SelectAllNodes(WindowState& state)
{
    state.selectedSection.reset();
    state.selectedSections.clear();
    state.selectedConnection.reset();
    state.routeHandle.reset();
    state.selectedNodes.clear();
    for (const auto& [nodeId, presentation] : state.model->Presentations())
    {
        if (!state.model->IsNodeVisible(nodeId)) continue;
        (void)presentation;
        state.selectedNodes.insert(nodeId);
        (void)state.model->SelectNode(nodeId);
    }
    if (g_window) RefreshPresentationControls(g_window, state);
}

void PasteClipboard(WindowState& state)
{
    if (state.clipboard.empty()) return;
    const double offset = 24.0 * static_cast<double>(++state.pasteCount);
    std::vector<NodeId> pasted;
    const bool changed = state.presentationHistory &&
        state.presentationHistory->Execute("Paste nodes", [&]
        {
            pasted = state.model->CloneNodes(state.clipboard, {offset, offset});
            return !pasted.empty();
        });
    if (!changed || pasted.empty()) return;
    state.selectedNodes.clear();
    for (const auto& nodeId : pasted)
    {
        state.selectedNodes.insert(nodeId);
        (void)state.model->SelectNode(nodeId);
    }
    NotifyStructuralMutation(state);
    InvalidateRect(g_window, nullptr, FALSE);
}

void ShowShortcutHelp(HWND window)
{
    MessageBoxW(window, GetString(UIStringKey::WorkflowShortcutsText).data(),
        GetString(UIStringKey::WorkflowShortcuts).data(), MB_OK | MB_ICONINFORMATION);
}

std::optional<PortHit> HitPort(const WindowState& state, POINT point)
{
    const int radius = ResolveWorkflowCanvasPresentation(
        state.model->Viewport().Zoom(), DpiScale(g_window)).portHitRadius;
    std::optional<PortHit> nearest;
    long long nearestDistance = (std::numeric_limits<long long>::max)();
    for (const auto& [nodeId, presentation] : state.model->Presentations())
    {
        const WorkflowNode* node = state.model->Runtime().Graph().FindNode(nodeId);
        if (!node) continue;
        for (const auto& port : node->Ports())
        {
            const POINT center = PortPoint(state, presentation, *node, port);
            const int dx = point.x - center.x, dy = point.y - center.y;
            if (!IsWithinWorkflowHitRadius(dx, dy, radius)) continue;
            const long long distance = static_cast<long long>(dx) * dx +
                static_cast<long long>(dy) * dy;
            if (distance < nearestDistance)
            {
                nearestDistance = distance;
                nearest = PortHit{nodeId, port.id, port.direction};
            }
        }
    }
    return nearest;
}

std::optional<ConnectionId> HitConnection(const WindowState& state, POINT point)
{
    const int hitRadius = ResolveWorkflowCanvasPresentation(
        state.model->Viewport().Zoom(), DpiScale(g_window)).connectionHitRadius;
    for (const auto& [id, connection] : state.model->Runtime().Graph().Connections())
    {
        const auto presentation = ResolveWorkflowConnectionPresentation(
            *state.model, connection, EditorTransform(state));
        const WorkflowPoint hit{static_cast<double>(point.x),
            static_cast<double>(point.y)};
        if (!presentation.visible) continue;
        if (presentation.curveSegments.empty())
        {
            if (HitTestWorkflowConnectionRoute(presentation.route, hit,
                static_cast<double>(hitRadius))) return id;
        }
        else for (const auto& segment : presentation.curveSegments)
            if (HitTestWorkflowConnectionRoute(segment, hit,
                static_cast<double>(hitRadius))) return id;
    }
    return std::nullopt;
}

std::optional<WorkflowConnectionPresentation::Handle> HitSelectedRouteHandle(
    const WindowState& state, POINT point)
{
    if (!state.selectedConnection) return std::nullopt;
    const auto* connection = state.model->Runtime().Graph().FindConnection(
        *state.selectedConnection);
    if (!connection) return std::nullopt;
    const auto presentation = ResolveWorkflowConnectionPresentation(
        *state.model, *connection, EditorTransform(state));
    const int radius = ResolveWorkflowCanvasPresentation(
        state.model->Viewport().Zoom(), DpiScale(g_window)).portHitRadius;
    for (const auto& handle : presentation.manualHandles)
        if (IsWithinWorkflowHitRadius(point.x - static_cast<int>(std::lround(
            handle.point.x)), point.y - static_cast<int>(std::lround(
            handle.point.y)), radius)) return handle;
    return std::nullopt;
}

std::wstring_view StatusText(const NodeExecutionStatus* status)
{
    if (!status) return GetString(UIStringKey::WorkflowNotEvaluated);
    switch (status->state)
    {
    case NodeExecutionState::Dirty: return GetString(UIStringKey::WorkflowDirty);
    case NodeExecutionState::Evaluating:
        return GetString(UIStringKey::WorkflowEvaluating);
    case NodeExecutionState::Succeeded:
        return GetString(UIStringKey::WorkflowSucceeded);
    case NodeExecutionState::Failed: return GetString(UIStringKey::WorkflowFailed);
    case NodeExecutionState::Blocked: return GetString(UIStringKey::WorkflowBlocked);
    }
    return GetString(UIStringKey::WorkflowNotEvaluated);
}

std::wstring_view ValueTypeText(ValueType type)
{
    switch (type)
    {
    case ValueType::Scalar: return GetString(UIStringKey::WorkflowScalarValue);
    case ValueType::MathematicalRelation:
        return GetString(UIStringKey::WorkflowRelationValue);
    case ValueType::Series: return GetString(UIStringKey::WorkflowSeriesValue);
    case ValueType::Matrix: return GetString(UIStringKey::WorkflowMatrixValue);
    case ValueType::Dataset: return GetString(UIStringKey::WorkflowDatasetValue);
    case ValueType::StatisticsResult:
        return GetString(UIStringKey::WorkflowStatisticsValue);
    case ValueType::VisualOutput:
        return GetString(UIStringKey::WorkflowVisualValue);
    }
    return L"--";
}

std::wstring_view DatasetTypeText(DataModel::DatasetValueType type)
{
    switch (type)
    {
    case DataModel::DatasetValueType::Numeric:
        return GetString(UIStringKey::WorkflowNumberType);
    case DataModel::DatasetValueType::Categorical:
        return GetString(UIStringKey::WorkflowCategoryType);
    case DataModel::DatasetValueType::Ordinal:
        return GetString(UIStringKey::WorkflowOrdinalType);
    case DataModel::DatasetValueType::Temporal:
        return GetString(UIStringKey::WorkflowTemporalType);
    case DataModel::DatasetValueType::Textual:
        return GetString(UIStringKey::WorkflowTextType);
    }
    return L"--";
}

std::wstring DatasetCellText(std::string_view value)
{
    if (value == "<missing>")
        return std::wstring(GetString(UIStringKey::MissingValue));
    if (value == "<absent>")
        return std::wstring(GetString(UIStringKey::AbsentValue));
    if (value == "<undefined>")
        return std::wstring(GetString(UIStringKey::UndefinedValue));
    if (value == "+inf")
        return std::wstring(GetString(UIStringKey::PositiveInfinityValue));
    if (value == "-inf")
        return std::wstring(GetString(UIStringKey::NegativeInfinityValue));
    if (value == "<invalid>")
        return std::wstring(GetString(UIStringKey::InvalidValue));
    return Wide(value);
}

std::optional<ConnectionValidation> PreviewConnectionValidation(
    const WindowState& state, POINT point)
{
    if (!state.connectionOrigin) return std::nullopt;
    const WorkflowNode* originNode = state.model->Runtime().Graph().FindNode(
        state.connectionOrigin->first);
    const PortDescriptor* originPort = originNode
        ? originNode->FindPort(state.connectionOrigin->second) : nullptr;
    const auto target = HitPort(state, point);
    if (!originPort || !target) return std::nullopt;
    const WorkflowNode* targetNode = state.model->Runtime().Graph().FindNode(
        target->nodeId);
    const PortDescriptor* targetPort = targetNode
        ? targetNode->FindPort(target->portId) : nullptr;
    if (!targetPort) return std::nullopt;
    const bool originIsOutput = originPort->direction == PortDirection::Output;
    WorkflowConnection candidate{ConnectionId{"workflow.preview.connection"},
        originIsOutput ? originNode->Id() : targetNode->Id(),
        originIsOutput ? originPort->id : targetPort->id,
        originIsOutput ? targetNode->Id() : originNode->Id(),
        originIsOutput ? targetPort->id : originPort->id};
    return state.model->Runtime().Graph().ValidateConnection(candidate);
}

std::wstring DisplayLabel(const WorkflowNode& node)
{
    if (node.TypeIdentity() == "dataset-transform")
        return GetUILanguage()==UILanguage::TraditionalChinese ? L"資料集轉換" : L"Transform dataset";
    if (node.TypeIdentity() == "dataset-statistics")
        return GetUILanguage()==UILanguage::TraditionalChinese ? L"資料集統計" : L"Dataset statistics";
    if (node.TypeIdentity() == "data")
        return std::wstring(GetString(UIStringKey::Data));
    if (node.TypeIdentity() == "chart")
        return std::wstring(GetString(UIStringKey::Chart));
    if (node.TypeIdentity() == "function")
        return std::wstring(GetString(UIStringKey::WorkflowFunction));
    if (node.TypeIdentity() == "style")
        return std::wstring(GetString(UIStringKey::Style));
    if (node.TypeIdentity() == "animation")
        return std::wstring(GetString(UIStringKey::Animation));
    if (node.TypeIdentity() == "matrix-source")
        return std::wstring(GetString(UIStringKey::MatrixSource));
    if (node.TypeIdentity() == "matrix")
        return std::wstring(GetString(UIStringKey::MatrixOperationNode));
    if (node.TypeIdentity() == "heatmap")
        return std::wstring(GetString(UIStringKey::Heatmap));
    if (node.TypeIdentity() == "output")
        return std::wstring(GetString(UIStringKey::Output));
    if (node.TypeIdentity() == "composite")
        return std::wstring(GetString(UIStringKey::Composite));
    return Wide(node.Label());
}

constexpr std::array<int, 17> kSectionPresentationControlIds{
    kSectionAppearanceLabelId, kSectionTitleLabelId, kSectionTitleEditId,
    kSectionBackgroundLabelId, kSectionBackgroundColorId,
    kSectionBackgroundOpacityLabelId, kSectionBackgroundOpacitySliderId,
    kSectionBackgroundOpacityEditId, kSectionBorderLabelId,
    kSectionBorderColorId, kSectionBorderOpacityLabelId,
    kSectionBorderOpacitySliderId, kSectionBorderOpacityEditId,
    kSectionBorderWidthLabelId, kSectionBorderWidthEditId,
    kSectionTitleColorLabelId, kSectionTitleColorId};

void ShowPresentationControls(HWND window, WindowState& state)
{
    const bool showSection = state.selectedSection &&
        state.model->Sections().contains(*state.selectedSection);
    const bool showConnection = state.selectedConnection &&
        state.model->Runtime().Graph().FindConnection(*state.selectedConnection);
    for (const int id : kSectionPresentationControlIds)
        ShowWindow(GetDlgItem(window, id), showSection ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(window, kConnectionStyleLabelId),
        showConnection ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(window, kConnectionStyleComboId),
        showConnection ? SW_SHOW : SW_HIDE);
}

void LayoutPresentationControls(HWND window, const WindowState& state,
    Workflow::WindowLayoutTransaction& layoutTransaction)
{
    const int x = state.right.left + Scaled(window, 14);
    const int width = (std::max)(
        static_cast<int>(state.right.right) - x - Scaled(window, 12), 0);
    const int labelHeight = Scaled(window, 18);
    const int controlHeight = Scaled(window, 26);
    const int gap = Scaled(window, 7);
    int y = state.workspaceContent.top + Scaled(window, 52);
    const auto move = [&](int id, int left, int top, int controlWidth, int height)
    {
        layoutTransaction.Move(GetDlgItem(window, id), left, top,
            (std::max)(controlWidth, 0), (std::max)(height, 0));
    };
    move(kSectionAppearanceLabelId, x, y, width, labelHeight); y += labelHeight + gap;
    move(kSectionTitleLabelId, x, y, width, labelHeight); y += labelHeight;
    move(kSectionTitleEditId, x, y, width, controlHeight); y += controlHeight + gap;
    move(kSectionBackgroundLabelId, x, y, width, labelHeight); y += labelHeight;
    move(kSectionBackgroundColorId, x, y, width, controlHeight); y += controlHeight + gap;
    move(kSectionBackgroundOpacityLabelId, x, y, width, labelHeight); y += labelHeight;
    const int numericWidth = Scaled(window, 48);
    move(kSectionBackgroundOpacitySliderId, x, y,
        width - numericWidth - gap, controlHeight);
    move(kSectionBackgroundOpacityEditId, x + width - numericWidth, y,
        numericWidth, controlHeight); y += controlHeight + gap;
    move(kSectionBorderLabelId, x, y, width, labelHeight); y += labelHeight;
    move(kSectionBorderColorId, x, y, width, controlHeight); y += controlHeight + gap;
    move(kSectionBorderOpacityLabelId, x, y, width, labelHeight); y += labelHeight;
    move(kSectionBorderOpacitySliderId, x, y,
        width - numericWidth - gap, controlHeight);
    move(kSectionBorderOpacityEditId, x + width - numericWidth, y,
        numericWidth, controlHeight); y += controlHeight + gap;
    move(kSectionBorderWidthLabelId, x, y, width, labelHeight); y += labelHeight;
    move(kSectionBorderWidthEditId, x, y, width, controlHeight); y += controlHeight + gap;
    move(kSectionTitleColorLabelId, x, y, width, labelHeight); y += labelHeight;
    move(kSectionTitleColorId, x, y, width, controlHeight);

    y = state.workspaceContent.top + Scaled(window, 52);
    move(kConnectionStyleLabelId, x, y, width, labelHeight); y += labelHeight;
    move(kConnectionStyleComboId, x, y, width, controlHeight + Scaled(window, 120));
}

void SetWorkflowControlsVisible(HWND window, WindowState& state, bool visible)
{
    // Node-library rows and its scrollbar deliberately are not handled here.
    // ApplyNodeLibraryPresentation() is their single visibility authority: it
    // commits geometry and visibility from one layout/tab snapshot.  Having
    // this tab helper also call ShowWindow() used to overwrite that commit and
    // made identical layout revisions alternate between shown and hidden.
    constexpr int coreIds[]{kAddSectionId, kFitAllId, kResetViewId, kShortcutsId,
        kExportWorkflowId,
        kNavigateId, kRunId, kApplyFormalId, kClearFormalId};
    constexpr int presentationIds[]{kSectionAppearanceLabelId,
        kSectionTitleLabelId, kSectionTitleEditId, kSectionBackgroundLabelId,
        kSectionBackgroundColorId, kSectionBackgroundOpacityLabelId,
        kSectionBackgroundOpacitySliderId, kSectionBackgroundOpacityEditId,
        kSectionBorderLabelId, kSectionBorderColorId,
        kSectionBorderOpacityLabelId, kSectionBorderOpacitySliderId,
        kSectionBorderOpacityEditId, kSectionBorderWidthLabelId,
        kSectionBorderWidthEditId, kSectionTitleColorLabelId,
        kSectionTitleColorId, kConnectionStyleLabelId,
        kConnectionStyleComboId};
    for (const int id : coreIds)
        ShowWindow(GetDlgItem(window, id), visible ? SW_SHOW : SW_HIDE);
    if (!visible)
        for (const int id : presentationIds)
            ShowWindow(GetDlgItem(window, id), SW_HIDE);
    else
        RefreshPresentationControls(window, state);
}

void LayoutWorkspaceTabs(HWND window, WindowState& state, int width, int height)
{
    const int tabHeight = Scaled(window, WorkspaceUI::Current::metrics.toolbarHeight);
    state.tabBar = {0, 0, width, (std::min)(tabHeight, height)};
    state.workspaceContent = {0, state.tabBar.bottom, width, height};
    state.tabHitRegions.clear();
    int x = Scaled(window, 8);
    const int gap = Scaled(window, 3);
    const int closeWidth = Scaled(window, 22);
    for (const auto& tab : state.workspaceTabs.Tabs())
    {
        const int estimatedText = Scaled(window,
            18 + static_cast<int>((std::min)(tab.title.size(), std::size_t{18})) * 8);
        const int tabWidth = (std::clamp)(estimatedText +
            (tab.closable ? closeWidth : 0), Scaled(window, 96), Scaled(window, 220));
        if (x >= width) break;
        const int right = (std::min)(x + tabWidth, width);
        WindowState::TabHitRegion region;
        region.id = tab.id;
        region.bounds = {x, Scaled(window, 4), right, state.tabBar.bottom};
        if (tab.closable)
            region.closeBounds = {(std::max)(x, right - closeWidth),
                region.bounds.top, right, region.bounds.bottom};
        state.tabHitRegions.push_back(region);
        x = right + gap;
    }
    for(const auto& region:state.tabHitRegions)if(region.id==state.workspaceTabs.ActiveId()) {
        const double now=Standalone::UIMotion::NowMilliseconds();
        const auto preference=state.tabIndicatorInitialized?WorkspaceUI::Native::MotionPreference():Standalone::UIMotion::Preference::Disabled;
        if(!state.tabIndicatorInitialized||state.tabIndicatorLeft.Target()!=region.bounds.left||state.tabIndicatorRight.Target()!=region.bounds.right) {
            state.tabIndicatorLeft.Retarget(region.bounds.left,now,Standalone::UIMotion::Duration::Selection,Standalone::UIMotion::Easing::EaseInOut,preference);
            state.tabIndicatorRight.Retarget(region.bounds.right,now,Standalone::UIMotion::Duration::Selection,Standalone::UIMotion::Easing::EaseInOut,preference);
            state.tabIndicatorInitialized=true;
            if(state.tabIndicatorLeft.Active()||state.tabIndicatorRight.Active())SetTimer(window,41312,15,nullptr);
        }
    }
}

// At most 16 theme-relative bands, no added bitmaps, timers or GDI objects.
void StudyBand(HDC dc,RECT area,COLORREF from,COLORREF to)
{
    const int h=area.bottom-area.top;
    if(h<=0||area.right<=area.left||!RectVisible(dc,&area))return;
    const int count=(std::min)(16,h);
    const auto original=GetDCBrushColor(dc);
    for(int i=0;i<count;i++){
        RECT part{area.left,area.top+i*h/count,area.right,area.top+(i+1)*h/count};
        SetDCBrushColor(dc,ShellSurfaces::mix(from,to,i*100/(std::max)(1,count-1)));
        FillRect(dc,&part,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    }
    SetDCBrushColor(dc,original);
}

void DrawWorkspaceTabs(HWND window, const WindowState& state, HDC dc)
{
    using namespace WorkspaceUI::Current;
    StudyBand(dc,state.tabBar,Background,ShellSurfaces::mix(Background,Panel,65));
    for (const auto& region : state.tabHitRegions)
    {
        const auto found = std::find_if(state.workspaceTabs.Tabs().begin(),
            state.workspaceTabs.Tabs().end(), [&](const WorkflowWorkspaceTab& tab)
            { return tab.id == region.id; });
        if (found == state.workspaceTabs.Tabs().end()) continue;
        const bool active = found->id == state.workspaceTabs.ActiveId();
        if(active)StudyBand(dc,region.bounds,ShellSurfaces::mix(Selected,Accent,12),Selected);
        else StudyBand(dc,region.bounds,Header,Panel);
        RECT text = region.bounds;
        text.left += Scaled(window, 10);
        text.right -= found->closable ? Scaled(window, 24) : Scaled(window, 8);
        DrawTextLine(dc, Wide(found->title), text,
            active ? WorkspaceUI::Current::Text : WorkspaceUI::Current::SecondaryText,
            DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
        if (found->closable)
            DrawTextLine(dc, L"\u00d7", region.closeBounds,
                active ? WorkspaceUI::Current::Text : WorkspaceUI::Current::SecondaryText,
                DT_CENTER | DT_SINGLELINE | DT_VCENTER);
    }
    RECT indicator{static_cast<LONG>(state.tabIndicatorLeft.Current()),state.tabBar.bottom-Scaled(window,2),static_cast<LONG>(state.tabIndicatorRight.Current()),state.tabBar.bottom};
    SetDCBrushColor(dc,WorkspaceUI::Current::Accent);FillRect(dc,&indicator,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}

// Filtering projects the same row list for paint and hit testing. It does not
// change the user's expanded groups or instantiate nodes.
void FilterLibrary(NodeLibraryLayout& layout,const std::wstring& query,int scroll,int dpi)
{
    auto match=[&](std::wstring_view label){
        return FindNLSStringEx(LOCALE_NAME_INVARIANT,FIND_FROMSTART|NORM_IGNORECASE,
            label.data(),static_cast<int>(label.size()),query.data(),static_cast<int>(query.size()),
            nullptr,nullptr,nullptr,0)>=0;
    };
    const int gap=MulDiv(5,dpi,96);
    int y=0;
    std::erase_if(layout.rows,[&](const NodeLibraryRow& row){
        if(row.categoryHeader)return true;
        if(match(GetString(NodeLibraryNodeStringKey(row.nodeKind)))||
           match(GetString(NodeLibraryCategoryStringKey(row.category))))return false;
        using K=WorkflowNodeFactoryKind;
        switch(row.nodeKind){
        case K::DatasetTransformation:return !match(L"transform dataset 資料集轉換");
        case K::DatasetStatistics:return !match(L"dataset statistics 資料集統計");
        case K::StatisticalAnalysis:return !match(L"statistical analysis 統計分析");
        case K::Data:return !match(L"data 資料");
        case K::Function:return !match(L"function 函數");
        case K::Chart:return !match(L"chart 圖表");
        case K::MatrixSource:return !match(L"matrix source 矩陣來源");
        case K::MatrixOperation:return !match(L"matrix operation 矩陣運算");
        case K::Animation:return !match(L"animation 動畫");
        case K::Heatmap:return !match(L"heatmap 熱圖");
        case K::Style:return !match(L"style 樣式");
        case K::RelationSampling:return !match(L"relation sampling 關係採樣");
        case K::Transition:return !match(L"transition 轉場");
        case K::Composite:return !match(L"composite 合成");
        case K::Output:return !match(L"output 輸出");
        default:return true;
        }
    });
    for(auto& row:layout.rows){row.top=y;y+=row.height+gap;}
    layout.contentHeight=(std::max)(0,y-gap);
    layout.maximumScroll=(std::max)(0,layout.contentHeight-layout.viewportHeight);
    layout.scrollOffset=std::clamp(scroll,0,layout.maximumScroll);
}

void ApplyNodeLibraryPresentation(HWND window, WindowState& state,
    bool invalidate = true)
{
    const int viewportTop = state.nodeLibraryViewport.top;
    const int viewportBottom = state.nodeLibraryViewport.bottom;
    state.nodeLibraryLayout = CalculateNodeLibraryLayout(
        viewportBottom - viewportTop, static_cast<int>(GetDpiForWindow(window)),
        state.libraryFilter.empty()?state.nodeLibraryState:NodeLibraryState{}, state.nodeLibraryLayout.scrollOffset);
    if(!state.libraryFilter.empty())
        FilterLibrary(state.nodeLibraryLayout,state.libraryFilter,state.nodeLibraryLayout.scrollOffset,GetDpiForWindow(window));
    const bool libraryVisible = state.workspaceTabs.IsWorkflowActive();
    const int scrollbarWidth = Scaled(window, 16);
    HWND libraryScroll = GetDlgItem(window, kNodeLibraryScrollId);
    const bool showScrollbar = libraryVisible &&
        state.nodeLibraryLayout.maximumScroll > 0;
    struct NativePlacement
    {
        HWND control = nullptr;
        int left = 0;
        int top = 0;
        int width = 0;
        int height = 0;
        UINT flags = 0;
    };
    std::vector<NativePlacement> nativePlacements;
    nativePlacements.reserve(2);
    const int editX=state.nodeLibraryViewport.left+Scaled(window,GetUILanguage()==UILanguage::TraditionalChinese?58:64);
    nativePlacements.push_back({GetDlgItem(window,kLibraryFindId),editX,viewportTop-Scaled(window,39),
        (std::max)(1,int(state.left.right-editX-Scaled(window,10))),Scaled(window,27),
        static_cast<UINT>(SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOOWNERZORDER|(libraryVisible?SWP_SHOWWINDOW:SWP_HIDEWINDOW))});
    const UINT scrollFlags = SWP_NOACTIVATE | SWP_NOZORDER |
        SWP_NOOWNERZORDER | SWP_NOCOPYBITS | SWP_NOREDRAW |
        (showScrollbar ? SWP_SHOWWINDOW : SWP_HIDEWINDOW);
    nativePlacements.push_back({libraryScroll,
        state.nodeLibraryViewport.right, viewportTop, scrollbarWidth,
        viewportBottom - viewportTop, scrollFlags});

    SetLastError(ERROR_SUCCESS);
    HDWP positions = BeginDeferWindowPos(static_cast<int>(
        nativePlacements.size()));
    const bool deferStarted = positions != nullptr;
    bool deferFailed = false;
    bool deferCommitted = false;
    DWORD deferError = deferStarted ? ERROR_SUCCESS : GetLastError();
    if (positions)
    {
        for (const auto& placement : nativePlacements)
        {
            if (!placement.control) continue;
            SetLastError(ERROR_SUCCESS);
            HDWP next = DeferWindowPos(positions, placement.control, nullptr,
                placement.left, placement.top, placement.width,
                placement.height, placement.flags);
            if (!next)
            {
                deferFailed = true;
                deferError = GetLastError();
                positions = nullptr;
                break;
            }
            positions = next;
        }
        if (!deferFailed)
        {
            SetLastError(ERROR_SUCCESS);
            deferCommitted = EndDeferWindowPos(positions) != FALSE;
            if (!deferCommitted) deferError = GetLastError();
        }
    }
    const bool fallbackApplied = !deferStarted || deferFailed ||
        !deferCommitted;
    if (fallbackApplied)
        for (const auto& placement : nativePlacements)
            if (placement.control)
                SetWindowPos(placement.control, nullptr, placement.left,
                    placement.top, placement.width, placement.height,
                    placement.flags);
    ++state.nodeLibraryLayoutRevision;
    if (state.nodeLibraryLayoutRevision == 0)
        state.nodeLibraryLayoutRevision = 1;
#if defined(_DEBUG)
    if (state.nodeLibraryDiagnostics.size() < 32)
    {
        std::ostringstream line;
        line << "revision=" << state.nodeLibraryLayoutRevision
            << " workflowActive=" << (libraryVisible ? 1 : 0)
            << " parentStyleVisible=" << ((GetWindowLongPtrW(window,
                GWL_STYLE) & WS_VISIBLE) != 0 ? 1 : 0)
            << " parentShown=" << (IsWindowVisible(window) ? 1 : 0)
            << " deferStarted=" << (deferStarted ? 1 : 0)
            << " deferFailed=" << (deferFailed ? 1 : 0)
            << " deferCommitted=" << (deferCommitted ? 1 : 0)
            << " fallback=" << (fallbackApplied ? 1 : 0)
            << " deferError=" << deferError
            << " viewport=" << state.nodeLibraryViewport.left << ','
            << state.nodeLibraryViewport.top << ','
            << state.nodeLibraryViewport.right << ','
            << state.nodeLibraryViewport.bottom
            << " content=" << state.nodeLibraryLayout.contentHeight
            << " scroll=" << state.nodeLibraryLayout.scrollOffset
            << " max=" << state.nodeLibraryLayout.maximumScroll;
        for (const auto& row : state.nodeLibraryLayout.rows)
        {
            const auto projected = ProjectNodeLibraryRowToViewport(row,
                state.nodeLibraryLayout, viewportTop);
            line << " |id=" << (row.categoryHeader
                    ? NodeLibraryCategoryControlId(row.category)
                    : NodeControlId(row.nodeKind))
                << ":paint=" << projected.top << ',' << projected.height
                << ":clip=" << projected.clipTop << ','
                << projected.clipBottom
                << ":visible=" << (projected.visible ? 1 : 0);
        }
        state.nodeLibraryDiagnostics.push_back(line.str());
    }
#endif
    SCROLLINFO scrollInfo{sizeof(scrollInfo), SIF_PAGE | SIF_POS | SIF_RANGE};
    scrollInfo.nMin = 0;
    scrollInfo.nMax = (std::max)(state.nodeLibraryLayout.contentHeight - 1, 0);
    scrollInfo.nPage = static_cast<UINT>((std::max)(
        state.nodeLibraryLayout.viewportHeight, 0));
    scrollInfo.nPos = state.nodeLibraryLayout.scrollOffset;
    SetScrollInfo(libraryScroll, SB_CTL, &scrollInfo, FALSE);
    if(showScrollbar)InvalidateRect(libraryScroll,nullptr,FALSE);
    RECT repaint = state.nodeLibraryViewport;
    repaint.right += scrollbarWidth;
    if (invalidate)
        RedrawWindow(window, &repaint, nullptr,
            RDW_INVALIDATE | RDW_NOERASE | RDW_ALLCHILDREN);
}

// Keep the native range for accessibility and WM_VSCROLL. Classic Windows
// arrows ignore the track brush, so draw one continuous rail in both themes.
LRESULT CALLBACK LibraryRail(HWND bar,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR ref)
{
    if(msg==WM_NCDESTROY){
        RemoveWindowSubclass(bar,LibraryRail,id);
        return DefSubclassProc(bar,msg,wp,lp);
    }
    auto& s=*reinterpret_cast<WindowState*>(ref);
    const HWND parent=GetParent(bar);
    const auto& layout=s.nodeLibraryLayout;
    RECT r{};GetClientRect(bar,&r);
    const int h=r.bottom,w=r.right;
    const int limit=layout.maximumScroll;
    const int thumb=std::clamp(MulDiv(h,layout.viewportHeight,(std::max)(1,layout.contentHeight)),
        (std::min)(h,Scaled(bar,22)),h);
    const int travel=h-thumb;
    const int top=limit?MulDiv(layout.scrollOffset,travel,limit):0;
    const int y=GET_Y_LPARAM(lp);
    switch(msg){
    case WM_ERASEBKGND:return 1;
    case WM_PRINTCLIENT:
    case WM_PAINT:{
        PAINTSTRUCT ps{};
        HDC dc=msg==WM_PAINT?BeginPaint(bar,&ps):reinterpret_cast<HDC>(wp);
        const auto brush=GetStockObject(DC_BRUSH);
        const auto previous=SetDCBrushColor(dc,WorkspaceUI::Current::Panel);
        FillRect(dc,&r,reinterpret_cast<HBRUSH>(brush));
        const int width=Scaled(bar,s.libraryHover||s.libraryGrab>=0?7:5);
        const int x=(w-width)/2;
        auto oldBrush=SelectObject(dc,brush);
        auto oldPen=SelectObject(dc,GetStockObject(NULL_PEN));
        SetDCBrushColor(dc,s.libraryGrab>=0?WorkspaceUI::Current::Accent:
            s.libraryHover?WorkspaceUI::Current::SecondaryText:ShellSurfaces::mix(WorkspaceUI::Current::Panel,WorkspaceUI::Current::SecondaryText,76));
        if(limit&&thumb>2)RoundRect(dc,x,top+1,x+width,top+thumb-1,width,width);
        SelectObject(dc,oldPen);SelectObject(dc,oldBrush);
        SetDCBrushColor(dc,previous);
        if(msg==WM_PAINT)EndPaint(bar,&ps);
        return 0;
    }
    case WM_LBUTTONDBLCLK:
    case WM_LBUTTONDOWN:
        if(y<top||y>=top+thumb)
            SendMessageW(parent,WM_VSCROLL,y<top?SB_PAGEUP:SB_PAGEDOWN,reinterpret_cast<LPARAM>(bar));
        else {s.libraryGrab=y-top;SetCapture(bar);InvalidateRect(bar,nullptr,FALSE);}
        return 0;
    case WM_MOUSEMOVE:
        if(!s.libraryHover){
            TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,bar,0};
            s.libraryHover=TrackMouseEvent(&t)!=FALSE;
            InvalidateRect(bar,nullptr,FALSE);
        }
        if(s.libraryGrab>=0&&GetCapture()==bar&&travel>0){
            const int next=MulDiv(std::clamp(y-s.libraryGrab,0,travel),limit,travel);
            if(next!=layout.scrollOffset){
                s.nodeLibraryLayout.scrollOffset=next;
                ApplyNodeLibraryPresentation(parent,s);
            }
        }
        return 0;
    case WM_MOUSELEAVE:s.libraryHover=false;InvalidateRect(bar,nullptr,FALSE);return 0;
    case WM_MOUSEWHEEL:{
        s.libraryWheel+=GET_WHEEL_DELTA_WPARAM(wp);
        const int steps=s.libraryWheel/WHEEL_DELTA;
        s.libraryWheel%=WHEEL_DELTA;
        if(steps){
            s.nodeLibraryLayout.scrollOffset=std::clamp(layout.scrollOffset-steps*Scaled(parent,60),0,limit);
            ApplyNodeLibraryPresentation(parent,s);
        }
        return 0;
    }
    case WM_LBUTTONUP:case WM_CANCELMODE:case WM_CAPTURECHANGED:
        if(msg==WM_LBUTTONUP&&s.libraryGrab>=0&&GetCapture()==bar&&travel>0){
            s.nodeLibraryLayout.scrollOffset=MulDiv(std::clamp(y-s.libraryGrab,0,travel),limit,travel);
            ApplyNodeLibraryPresentation(parent,s);
        }
        s.libraryGrab=-1;
        if(msg!=WM_CAPTURECHANGED&&GetCapture()==bar)ReleaseCapture();
        InvalidateRect(bar,nullptr,FALSE);
        return 0;
    }
    return DefSubclassProc(bar,msg,wp,lp);
}

void Layout(HWND window, WindowState& state)
{
    RECT client{};
    GetClientRect(window, &client);
    const int width = (std::max)(static_cast<int>(client.right), 0);
    const int height = (std::max)(static_cast<int>(client.bottom), 0);
    LayoutWorkspaceTabs(window, state, width, height);
    auto layout = CalculateWorkflowWindowLayout(width,
        (std::max)(height - static_cast<int>(state.tabBar.bottom), 0), DpiScale(window));
    const int offsetY = state.tabBar.bottom;
    const auto offset = [offsetY](WorkflowPixelRect& rectangle)
    {
        rectangle.top += offsetY;
        rectangle.bottom += offsetY;
    };
    offset(layout.left); offset(layout.canvas); offset(layout.right);
    offset(layout.upperAction); offset(layout.lowerAction);
    state.left = {layout.left.left, layout.left.top, layout.left.right, layout.left.bottom};
    state.canvas = {layout.canvas.left, layout.canvas.top,
        layout.canvas.right, layout.canvas.bottom};
    state.right = {layout.right.left, layout.right.top,
        layout.right.right, layout.right.bottom};

    const int leftX = state.left.left + Scaled(window, 12);
    const int scrollbarWidth = Scaled(window, 16);
    const int leftButtonWidth = (std::max)(layout.left.Width() -
        Scaled(window, 24) - scrollbarWidth, 0);
    const int buttonHeight = Scaled(window, 30);
    const int firstY = offsetY + Scaled(window, 48);
    const int actionGap = Scaled(window, 7);
    const int actionStep = buttonHeight + actionGap;
    const int actionsY = state.left.bottom - Scaled(window, 12) - 5 * buttonHeight -
        4 * actionGap;
    state.nodeLibraryViewport = {leftX, firstY,
        leftX + leftButtonWidth, (std::max)(firstY, actionsY - Scaled(window, 10))};
    ApplyNodeLibraryPresentation(window, state, false);

    Workflow::WindowLayoutTransaction layoutTransaction(28);
    const auto MoveWindow = [&](HWND control, int x, int y, int controlWidth,
        int controlHeight, BOOL) noexcept
    {
        layoutTransaction.Move(control, x, y, controlWidth, controlHeight);
        return TRUE;
    };

    MoveWindow(GetDlgItem(window, kAddSectionId), leftX, actionsY,
        leftButtonWidth + scrollbarWidth, buttonHeight, TRUE);
    MoveWindow(GetDlgItem(window, kFitAllId), leftX, actionsY + actionStep,
        leftButtonWidth + scrollbarWidth, buttonHeight, TRUE);
    MoveWindow(GetDlgItem(window, kResetViewId), leftX, actionsY + 2 * actionStep,
        leftButtonWidth + scrollbarWidth, buttonHeight, TRUE);
    MoveWindow(GetDlgItem(window, kShortcutsId), leftX, actionsY + 3 * actionStep,
        leftButtonWidth + scrollbarWidth, buttonHeight, TRUE);
    MoveWindow(GetDlgItem(window, kExportWorkflowId), leftX, actionsY + 4 * actionStep,
        leftButtonWidth + scrollbarWidth, buttonHeight, TRUE);

    const auto moveTo = [&](int id, const WorkflowPixelRect& rectangle)
    {
        MoveWindow(GetDlgItem(window, id), rectangle.left, rectangle.top,
            rectangle.Width(), rectangle.Height(), TRUE);
    };
    moveTo(kNavigateId, layout.upperAction);
    moveTo(kApplyFormalId, layout.upperAction);
    moveTo(kRunId, layout.lowerAction);
    moveTo(kClearFormalId, layout.lowerAction);
    LayoutPresentationControls(window, state, layoutTransaction);
    (void)layoutTransaction.Commit();
    SetMatrixEditorHostedBounds(state.workspaceContent);
    SetCompositeEditorHostedBounds(state.workspaceContent);
    SetWorkflowProjectionPageHostedBounds(state.workspaceContent);
    // Commit every remaining native child position first, then publish one
    // coherent parent presentation. Node Library rows themselves are painted
    // by the parent from NodeLibraryLayout; only its native scrollbar remains.
    RedrawWindow(window, nullptr, nullptr,
        RDW_INVALIDATE | RDW_NOERASE | RDW_ALLCHILDREN);
}

std::wstring ColorCaption(WorkflowPresentationColor color)
{
    wchar_t text[16]{};
    swprintf_s(text, L"#%02X%02X%02X", color.red, color.green, color.blue);
    return text;
}

void RefreshPresentationControls(HWND window, WindowState& state)
{
    state.synchronizingPresentationControls = true;
    ShowPresentationControls(window, state);
    if (state.selectedSection)
    {
        const auto found = state.model->Sections().find(*state.selectedSection);
        if (found != state.model->Sections().end())
        {
            const auto& section = found->second;
            SetWindowTextW(GetDlgItem(window, kSectionTitleEditId),
                Wide(section.title).c_str());
            SetWindowTextW(GetDlgItem(window, kSectionBackgroundColorId),
                ColorCaption(section.style.backgroundColor).c_str());
            SetWindowTextW(GetDlgItem(window, kSectionBorderColorId),
                ColorCaption(section.style.borderColor).c_str());
            SetWindowTextW(GetDlgItem(window, kSectionTitleColorId),
                ColorCaption(section.style.titleColor).c_str());
            const int backgroundOpacity = static_cast<int>(std::lround(
                section.style.backgroundOpacity * 100.0));
            const int borderOpacity = static_cast<int>(std::lround(
                section.style.borderOpacity * 100.0));
            SendDlgItemMessageW(window, kSectionBackgroundOpacitySliderId,
                TBM_SETPOS, TRUE, backgroundOpacity);
            SendDlgItemMessageW(window, kSectionBorderOpacitySliderId,
                TBM_SETPOS, TRUE, borderOpacity);
            SetDlgItemInt(window, kSectionBackgroundOpacityEditId,
                backgroundOpacity, FALSE);
            SetDlgItemInt(window, kSectionBorderOpacityEditId,
                borderOpacity, FALSE);
            wchar_t width[32]{};
            swprintf_s(width, L"%.1f", section.style.borderWidth);
            SetWindowTextW(GetDlgItem(window, kSectionBorderWidthEditId), width);
        }
    }
    if (state.selectedConnection)
        SendDlgItemMessageW(window, kConnectionStyleComboId, CB_SETCURSEL,
            state.model->ConnectionStyle(*state.selectedConnection) ==
                WorkflowConnectionStyle::Orthogonal ? 1 : 0, 0);
    const WorkflowNode* active = state.model->Session().ActiveNode();
    const bool analytical = active && (active->TypeIdentity() ==
        "dataset-transform" || active->TypeIdentity() == "dataset-statistics");
    SetWindowTextW(GetDlgItem(window, kNavigateId), analytical
        ? (GetUILanguage() == UILanguage::TraditionalChinese
            ? L"\u8a2d\u5b9a\u53c3\u6578..." : L"Configure parameters...")
        : GetString(UIStringKey::WorkflowNavigate).data());
    state.synchronizingPresentationControls = false;
}

bool UpdateSelectedSectionStyle(HWND window, WindowState& state,
    const std::function<void(WorkflowSectionStyle&)>& update)
{
    if (!state.selectedSection) return false;
    const auto found = state.model->Sections().find(*state.selectedSection);
    if (found == state.model->Sections().end()) return false;
    WorkflowSectionStyle style = found->second.style;
    update(style);
    const WorkflowSectionId sectionId = *state.selectedSection;
    if (!ExecutePresentationEdit(state, "Change section style", [&] {
        return state.model->SetSectionStyle(sectionId, style); })) return false;
    RefreshPresentationControls(window, state);
    InvalidateRect(window, nullptr, FALSE);
    return true;
}

bool ChooseSectionColor(HWND window, WindowState& state, int controlId)
{
    if (!state.selectedSection) return false;
    const auto found = state.model->Sections().find(*state.selectedSection);
    if (found == state.model->Sections().end()) return false;
    const WorkflowPresentationColor initial = controlId == kSectionBackgroundColorId
        ? found->second.style.backgroundColor
        : controlId == kSectionBorderColorId
            ? found->second.style.borderColor
            : found->second.style.titleColor;
    static COLORREF customColors[16]{};
    CHOOSECOLORW dialog{sizeof(dialog)};
    dialog.hwndOwner = window;
    dialog.rgbResult = RGB(initial.red, initial.green, initial.blue);
    dialog.lpCustColors = customColors;
    dialog.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (!ChooseColorW(&dialog)) return false;
    const WorkflowPresentationColor chosen{GetRValue(dialog.rgbResult),
        GetGValue(dialog.rgbResult), GetBValue(dialog.rgbResult)};
    return UpdateSelectedSectionStyle(window, state,
        [controlId, chosen](WorkflowSectionStyle& style)
        {
            if (controlId == kSectionBackgroundColorId)
                style.backgroundColor = chosen;
            else if (controlId == kSectionBorderColorId)
                style.borderColor = chosen;
            else style.titleColor = chosen;
        });
}

bool CommitPresentationEdit(HWND window, WindowState& state, int controlId)
{
    if (state.synchronizingPresentationControls || !state.selectedSection)
        return false;
    if (controlId == kSectionTitleEditId)
    {
        wchar_t value[512]{};
        GetDlgItemTextW(window, controlId, value, static_cast<int>(std::size(value)));
        const WorkflowSectionId sectionId = *state.selectedSection;
        const std::string title = Utf8(value);
        const bool changed = ExecutePresentationEdit(state, "Rename section", [&] {
            return state.model->RenameSection(sectionId, title); });
        if (changed) InvalidateRect(window, nullptr, FALSE);
        return changed;
    }
    if (controlId == kSectionBackgroundOpacityEditId ||
        controlId == kSectionBorderOpacityEditId)
    {
        BOOL valid = FALSE;
        const UINT value = GetDlgItemInt(window, controlId, &valid, FALSE);
        if (!valid || value > 100) { RefreshPresentationControls(window, state); return false; }
        return UpdateSelectedSectionStyle(window, state,
            [controlId, value](WorkflowSectionStyle& style)
            {
                const double opacity = static_cast<double>(value) / 100.0;
                if (controlId == kSectionBackgroundOpacityEditId)
                    style.backgroundOpacity = opacity;
                else style.borderOpacity = opacity;
            });
    }
    if (controlId == kSectionBorderWidthEditId)
    {
        wchar_t value[64]{};
        GetDlgItemTextW(window, controlId, value, static_cast<int>(std::size(value)));
        wchar_t* end = nullptr;
        const double width = std::wcstod(value, &end);
        if (end == value || *end != L'\0' || !std::isfinite(width) ||
            width < WorkflowSectionStyle::kMinimumBorderWidth ||
            width > WorkflowSectionStyle::kMaximumBorderWidth)
        {
            RefreshPresentationControls(window, state);
            return false;
        }
        return UpdateSelectedSectionStyle(window, state,
            [width](WorkflowSectionStyle& style) { style.borderWidth = width; });
    }
    return false;
}

WorkflowPresentationColor SelectedColorForControl(
    const WindowState& state, int controlId) noexcept
{
    if (!state.selectedSection) return {};
    const auto found = state.model->Sections().find(*state.selectedSection);
    if (found == state.model->Sections().end()) return {};
    if (controlId == kSectionBackgroundColorId)
        return found->second.style.backgroundColor;
    if (controlId == kSectionBorderColorId)
        return found->second.style.borderColor;
    return found->second.style.titleColor;
}

void ApplyStrings(HWND window)
{
    for (int id : {kAddSectionId,kFitAllId,kResetViewId,kShortcutsId,kExportWorkflowId,
                   kNavigateId,kRunId,kApplyFormalId,kClearFormalId,kNodeLibraryScrollId})
        if(auto h=GetDlgItem(window,id))WorkspaceUI::Native::ApplyControl(h);
    if(auto bar=GetDlgItem(window,kNodeLibraryScrollId))SetWindowTheme(bar,L"",nullptr);
    if(auto find=GetDlgItem(window,kLibraryFindId)){
        WorkspaceUI::Native::ApplyControl(find);
        const auto hint=GetUILanguage()==UILanguage::TraditionalChinese?L"搜尋節點":L"Search";
        SendMessageW(find,EM_SETCUEBANNER,TRUE,reinterpret_cast<LPARAM>(hint));
    }
    WindowState* presentationState = State(window);
    if (presentationState)
        presentationState->synchronizingPresentationControls = true;
    SetWindowTextW(window, GetString(UIStringKey::Workflow).data());
    SetWindowTextW(GetDlgItem(window, kAddSectionId),
        GetString(UIStringKey::CreateSection).data());
    SetWindowTextW(GetDlgItem(window, kFitAllId), GetString(UIStringKey::WorkflowFitAll).data());
    SetWindowTextW(GetDlgItem(window, kResetViewId),
        GetString(UIStringKey::WorkflowResetView).data());
    SetWindowTextW(GetDlgItem(window, kShortcutsId), GetString(UIStringKey::WorkflowShortcuts).data());
    SetWindowTextW(GetDlgItem(window, kExportWorkflowId),
        GetString(UIStringKey::ExportWorkflow).data());
    SetWindowTextW(GetDlgItem(window, kNavigateId), GetString(UIStringKey::WorkflowNavigate).data());
    SetWindowTextW(GetDlgItem(window, kRunId),
        GetString(UIStringKey::RunEvaluate).data());
    SetWindowTextW(GetDlgItem(window, kApplyFormalId),
        GetString(UIStringKey::ApplyAsFormalOutput).data());
    SetWindowTextW(GetDlgItem(window, kClearFormalId),
        GetString(UIStringKey::ClearFormalOutput).data());
    for (std::size_t index = 0;
        index < static_cast<std::size_t>(NodeLibraryCategory::Count); ++index)
    {
        const auto category = static_cast<NodeLibraryCategory>(index);
        SetWindowTextW(GetDlgItem(window,
            NodeLibraryCategoryControlId(category)),
            GetString(NodeLibraryCategoryStringKey(category)).data());
    }
    SetWindowTextW(GetDlgItem(window, kSectionAppearanceLabelId),
        GetString(UIStringKey::SectionAppearance).data());
    SetWindowTextW(GetDlgItem(window, kSectionTitleLabelId),
        GetString(UIStringKey::SectionTitle).data());
    SetWindowTextW(GetDlgItem(window, kSectionBackgroundLabelId),
        GetString(UIStringKey::SectionBackgroundColor).data());
    SetWindowTextW(GetDlgItem(window, kSectionBackgroundOpacityLabelId),
        GetString(UIStringKey::SectionBackgroundOpacity).data());
    SetWindowTextW(GetDlgItem(window, kSectionBorderLabelId),
        GetString(UIStringKey::SectionBorderColor).data());
    SetWindowTextW(GetDlgItem(window, kSectionBorderOpacityLabelId),
        GetString(UIStringKey::SectionBorderOpacity).data());
    SetWindowTextW(GetDlgItem(window, kSectionBorderWidthLabelId),
        GetString(UIStringKey::SectionBorderWidth).data());
    SetWindowTextW(GetDlgItem(window, kSectionTitleColorLabelId),
        GetString(UIStringKey::SectionTitleColor).data());
    SetWindowTextW(GetDlgItem(window, kConnectionStyleLabelId),
        GetString(UIStringKey::ConnectionStyle).data());
    HWND connectionStyle = GetDlgItem(window, kConnectionStyleComboId);
    if (connectionStyle)
    {
        const int selection = static_cast<int>(SendMessageW(
            connectionStyle, CB_GETCURSEL, 0, 0));
        SendMessageW(connectionStyle, CB_RESETCONTENT, 0, 0);
        SendMessageW(connectionStyle, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(GetString(UIStringKey::ConnectionCurve).data()));
        SendMessageW(connectionStyle, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(GetString(UIStringKey::ConnectionOrthogonal).data()));
        SendMessageW(connectionStyle, CB_SETCURSEL, selection >= 0 ? selection : 0, 0);
    }
    if (presentationState)
    {
        presentationState->workspaceTabs.SetWorkflowTitle(
            Utf8(std::wstring(GetString(UIStringKey::Workflow))));
        presentationState->synchronizingPresentationControls = false;
        if (presentationState->workspaceTabs.IsWorkflowActive())
            RefreshPresentationControls(window, *presentationState);
        else SetWorkflowControlsVisible(window, *presentationState, false);
        Layout(window, *presentationState);
    }
    RelocalizeWorkflowProjectionPage();
    InvalidateRect(window, nullptr, FALSE);
}

void DrawTextLine(HDC dc, const std::wstring& text, RECT rectangle,
    COLORREF color, UINT format = DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS)
{
    SetTextColor(dc, color);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, text.c_str(), static_cast<int>(text.size()), &rectangle,
        format | DT_NOPREFIX);
}

void DrawConnection(HDC dc, POINT source, POINT target, COLORREF color, int width)
{
    const HPEN pen = CreatePen(PS_SOLID, width, color);
    const HGDIOBJ old = SelectObject(dc, pen);
    const LONG offset = std::max<LONG>(40, std::abs(target.x - source.x) / 2);
    POINT points[4]{{source.x, source.y}, {source.x + offset, source.y},
        {target.x - offset, target.y}, {target.x, target.y}};
    PolyBezier(dc, points, 4);
    SelectObject(dc, old);
    DeleteObject(pen);
}

WorkflowScene BuildSharedWorkflowScene(WorkflowSceneRect clip,
    const WorkflowCanvasModel& model,
    const WorkflowSceneTransform& transform, double dpiScale,
    const std::set<NodeId>* selectedNodes = nullptr,
    const std::set<WorkflowSectionId>* selectedSections = nullptr,
    const std::optional<WorkflowSectionId>* selectedSection = nullptr,
    const std::optional<ConnectionId>* selectedConnection = nullptr,
    WorkflowPresentationTarget target = WorkflowPresentationTarget::Export,
    bool showGrid = true)
{
    WorkflowSceneBuildOptions options;
    options.transform = transform;
    options.clip = clip;
    options.dpiScale = dpiScale;
    options.showGrid = showGrid;
    options.target = target;
    if(target==WorkflowPresentationTarget::Editor)options.tokens=&WorkspaceUI::Current::tokens;
    options.selectedNodes = selectedNodes;
    options.selectedSections = selectedSections;
    options.selectedSection = selectedSection;
    options.selectedConnection = selectedConnection;
    WorkflowSceneTextProvider text;
    text.secondaryLabel = [](const WorkflowNode& node)
    {
        return Utf8(DisplayLabel(node));
    };
    text.statusText = [](const NodeExecutionStatus* status)
    {
        return Utf8(StatusText(status));
    };
    return BuildWorkflowScene(model, options, text);
}

void DrawWorkflowScene(HDC dc, RECT clip, const WorkflowCanvasModel& model,
    const WorkflowSceneTransform& transform, double dpiScale,
    const std::set<NodeId>* selectedNodes = nullptr,
    const std::set<WorkflowSectionId>* selectedSections = nullptr,
    const std::optional<WorkflowSectionId>* selectedSection = nullptr,
    const std::optional<ConnectionId>* selectedConnection = nullptr,
    WorkflowPresentationTarget target = WorkflowPresentationTarget::Export,
    bool showGrid = true)
{
    DrawWorkflowSceneGdi(dc, BuildSharedWorkflowScene(
        {static_cast<double>(clip.left), static_cast<double>(clip.top),
            static_cast<double>(clip.right), static_cast<double>(clip.bottom)},
        model, transform,
        dpiScale, selectedNodes, selectedSections, selectedSection, selectedConnection,
        target, showGrid));
}

const DataModel::TypedDataset* ResolveAnalyticalInputDataset(
    WindowState& state, const NodeId& nodeId, const PortId& targetPortId, bool allowEvaluation = true);

void Paint(HWND window, WindowState& state)
{
    PAINTSTRUCT paint{};
    const HDC target = BeginPaint(window, &paint);
    RECT client{};
    GetClientRect(window, &client);
    const HDC buffered=state.paintBuffer.Ensure(target,client.right,client.bottom);
    const HDC dc=buffered?buffered:target;
    const HBRUSH background = CreateSolidBrush(WorkspaceUI::Current::Canvas);
    FillRect(dc, &client, background);
    DeleteObject(background);
    const HBRUSH side = CreateSolidBrush(WorkspaceUI::Current::Panel);
    FillRect(dc, &state.left, side);
    FillRect(dc, &state.right, side);
    DeleteObject(side);
    state.nodeLibraryPaintRevision = state.nodeLibraryLayoutRevision;

    for(auto pane:{state.left,state.right}){
        pane.bottom=(std::min)(pane.bottom,pane.top+Scaled(window,28));
        StudyBand(dc,pane,ShellSurfaces::mix(WorkspaceUI::Current::Panel,WorkspaceUI::Current::Background,58),WorkspaceUI::Current::Panel);
    }
    RECT title{state.nodeLibraryViewport.left,state.left.top+Scaled(window,8),
        state.left.right-Scaled(window,8),state.nodeLibraryViewport.top-Scaled(window,6)};
    DrawTextLine(dc, GetUILanguage()==UILanguage::TraditionalChinese?L"節點庫":L"Nodes", title,
        WorkspaceUI::Current::Text);
    RECT workflowTitle{state.canvas.left + 14, 12, state.canvas.right - 12, 36};
    DrawTextLine(dc, std::wstring(GetString(UIStringKey::Workflow)), workflowTitle,
        WorkspaceUI::Current::SecondaryText);

    // Node Library rows are presentation-only actions. Paint and hit-test
    // them from the same projected layout snapshot instead of synchronizing
    // dozens of owner-draw child HWNDs with the parent's buffered frame.
    if (state.workspaceTabs.IsWorkflowActive())
    {
        const int libraryClip = SaveDC(dc);
        if(state.nodeLibraryLayout.rows.empty()&&!state.libraryFilter.empty()){
            RECT empty=state.nodeLibraryViewport;
            DrawTextLine(dc,GetUILanguage()==UILanguage::TraditionalChinese?L"無符合節點":L"No matching nodes",
                empty,WorkspaceUI::Current::SecondaryText,DT_LEFT|DT_TOP|DT_WORDBREAK);
        }
        IntersectClipRect(dc, state.nodeLibraryViewport.left,
            state.nodeLibraryViewport.top, state.nodeLibraryViewport.right,
            state.nodeLibraryViewport.bottom);
        for (const auto& row : state.nodeLibraryLayout.rows)
        {
            const auto projected = ProjectNodeLibraryRowToViewport(row,
                state.nodeLibraryLayout, state.nodeLibraryViewport.top);
            if (!projected.visible) continue;
            const int id = row.categoryHeader
                ? NodeLibraryCategoryControlId(row.category)
                : NodeControlId(row.nodeKind);
            RECT rectangle{state.nodeLibraryViewport.left, projected.top,
                state.nodeLibraryViewport.right,
                projected.top + projected.height};
            const COLORREF fillColor = state.nodeLibraryPressedId == id
                ? WorkspaceUI::Current::Pressed
                : state.nodeLibraryHotId == id ? WorkspaceUI::Current::Hover
                : row.categoryHeader ? WorkspaceUI::Current::Header
                : WorkspaceUI::Current::ControlBackground;
            if(row.categoryHeader)StudyBand(dc,rectangle,ShellSurfaces::mix(fillColor,WorkspaceUI::Current::Accent,7),fillColor);
            else {
                const auto original=SetDCBrushColor(dc,fillColor);
                FillRect(dc,&rectangle,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
                SetDCBrushColor(dc,original);
            }
            RECT text = rectangle;
            text.left += Scaled(window, row.categoryHeader ? 26 : 30);
            DrawTextLine(dc, std::wstring(GetString(row.categoryHeader
                    ? NodeLibraryCategoryStringKey(row.category)
                    : NodeLibraryNodeStringKey(row.nodeKind))), text,
                row.categoryHeader ? WorkspaceUI::Current::Text
                    : WorkspaceUI::Current::SecondaryText,
                DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
            if (row.categoryHeader)
            {
                RECT marker = rectangle;
                marker.left += Scaled(window, 7);
                marker.right = marker.left + Scaled(window, 14);
                const bool expanded = state.nodeLibraryState.expanded[
                    NodeLibraryCategoryIndex(row.category)];
                DrawTextLine(dc, expanded ? L"\u25be" : L"\u25b8", marker,
                    WorkspaceUI::Current::SecondaryText,
                    DT_CENTER | DT_SINGLELINE | DT_VCENTER);
            }
            FrameRect(dc, &rectangle,
                reinterpret_cast<HBRUSH>(GetStockObject(DKGRAY_BRUSH)));
        }
        RestoreDC(dc, libraryClip);
    }

    const int canvasClip = SaveDC(dc);
    IntersectClipRect(dc, state.canvas.left, state.canvas.top,
        state.canvas.right, state.canvas.bottom);
    DrawWorkflowScene(dc, state.canvas, *state.model, EditorTransform(state),
        DpiScale(window), &state.selectedNodes, &state.selectedSections,
        &state.selectedSection,
        &state.selectedConnection,
        WorkflowPresentationTarget::Editor);
    if (state.drag == DragMode::Connection && state.connectionOrigin)
    {
        const auto source = state.model->Presentations().find(state.connectionOrigin->first);
        if (source != state.model->Presentations().end())
        {
            const auto point = PortPoint(state, source->second,
                state.connectionOrigin->first, state.connectionOrigin->second);
            if (point)
            {
                const auto validation = PreviewConnectionValidation(
                    state, state.connectionCursor);
                const COLORREF color = !validation
                    ? WorkspaceUI::Current::Accent
                    : validation->IsValid() ? WorkspaceUI::Current::Success
                    : WorkspaceUI::Current::Error;
                DrawConnection(dc, *point, state.connectionCursor, color, 2);
                if (validation)
                {
                    RECT feedback{state.connectionCursor.x + Scaled(window, 12),
                        state.connectionCursor.y - Scaled(window, 26),
                        state.connectionCursor.x + Scaled(window, 210),
                        state.connectionCursor.y - Scaled(window, 4)};
                    DrawTextLine(dc, std::wstring(GetString(validation->IsValid()
                        ? UIStringKey::WorkflowCompatibleConnection
                        : UIStringKey::WorkflowInvalidConnection)), feedback,
                        color, DT_LEFT | DT_SINGLELINE | DT_VCENTER |
                            DT_END_ELLIPSIS);
                }
            }
        }
    }
    if (state.drag == DragMode::Marquee && state.marqueeActive)
    {
        const RECT marquee = MarqueeRect(state);
        const HPEN pen = CreatePen(PS_DOT, 1, WorkspaceUI::Current::Accent);
        const HGDIOBJ oldPen = SelectObject(dc, pen);
        const HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
        Rectangle(dc, marquee.left, marquee.top, marquee.right, marquee.bottom);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(pen);
    }

    RestoreDC(dc, canvasClip);

    const auto windowLayout = CalculateWorkflowWindowLayout(
        client.right, client.bottom, DpiScale(window));
    const int inspectorClip = SaveDC(dc);
    IntersectClipRect(dc, state.right.left, state.right.top,
        state.right.right, static_cast<LONG>((std::max)(
            static_cast<int>(state.right.top),
            windowLayout.upperAction.top - Scaled(window, 8))));
    // state.right is offset below the workspace tab strip.  Starting from
    // the raw client origin placed the Inspector heading beneath that strip
    // and made its first rows appear clipped after tab/page switches.
    int y = state.right.top + Scaled(window, 16);
    const int x = state.right.left + Scaled(window, 14);
    const int right = state.right.right - Scaled(window, 12);
    RECT contextTitle{x, y, right, y + 22};
    DrawTextLine(dc, std::wstring(GetString(UIStringKey::Inspector)), contextTitle,
        WorkspaceUI::Current::Text);
    y += 34;
    const WorkflowNode* node = state.model->Session().ActiveNode();
    if (!node && !state.selectedSection && !state.selectedConnection)
    {
        RECT empty{x, y, right, y + 48};
        DrawTextLine(dc, std::wstring(GetString(UIStringKey::WorkflowNoSelection)),
            empty, WorkspaceUI::Current::SecondaryText, DT_LEFT | DT_WORDBREAK);
    }
    else if (node)
    {
        const auto display = state.model->Session().Display();
        const auto context = state.model->Session().Current();
        std::vector<std::pair<UIStringKey, std::wstring>> rows{
            {UIStringKey::WorkflowType, DisplayLabel(*node)},
            {UIStringKey::WorkflowName, Wide(display.name)},
            {UIStringKey::WorkflowEditorTarget, Wide(display.targetTitle)},
            {UIStringKey::WorkflowResource, context.activeResourceId
                ? Wide(context.activeResourceId->Value()) : L"--"},
            {UIStringKey::Status, std::wstring(StatusText(
                state.model->Session().ActiveNodeStatus(state.model->Runtime())))}
        };
        const auto study=state.model->InstanceStore().FindDatasetTransformation(node->Id());
        const bool isStudy=study&&study->research.valid();
        if(isStudy){
            rows.erase(rows.begin()+2,rows.begin()+4);
            rows.erase(rows.begin());
        }
        if (node->TypeIdentity() == "output")
        {
            const auto authority = ResolveFormalOutput(state.model->Runtime().Graph());
            const WorkflowNode* producer = authority.producerNodeId
                ? state.model->Runtime().Graph().FindNode(*authority.producerNodeId)
                : nullptr;
            std::wstring applyStatus;
            switch (state.model->Runtime().FormalApplication().Status())
            {
            case FormalApplicationStatus::Applied:
                applyStatus = GetString(UIStringKey::FormalApplied); break;
            case FormalApplicationStatus::AppliedEmpty:
                applyStatus = GetString(UIStringKey::FormalOutputCleared); break;
            case FormalApplicationStatus::ApplyFailed:
                applyStatus = state.model->Runtime().FormalApplication().
                    FailureMessage().empty()
                    ? std::wstring(GetString(UIStringKey::FormalApplyFailed))
                    : state.model->Runtime().FormalApplication().FailureMessage();
                break;
            default:
                applyStatus = GetString(UIStringKey::FormalChangesPending); break;
            }
            rows.push_back({UIStringKey::OutputSource,
                producer ? Wide(producer->Name()) : L"--"});
            rows.push_back({UIStringKey::ApplyStatus, std::move(applyStatus)});
        }
        for (const auto& [key, value] : rows)
        {
            RECT keyRect{x, y, right, y + 20};
            DrawTextLine(dc, std::wstring(GetString(key)), keyRect, WorkspaceUI::Current::SecondaryText);
            y += 20;
            RECT valueRect{x, y, right, y + 24};
            DrawTextLine(dc, value, valueRect, WorkspaceUI::Current::Text);
            y += 32;
        }

        const auto inspector = ResolveWorkflowInspectorPresentation(*node,
            state.model->Session().ActiveNodeStatus(state.model->Runtime()),
            state.model->InstanceStore(), &state.model->Runtime().Graph(), 3, 3,
            &state.model->Runtime());
        const auto drawHeading = [&](UIStringKey key)
        {
            RECT heading{x, y, right, y + Scaled(window, 20)};
            DrawTextLine(dc, std::wstring(GetString(key)), heading,
                WorkspaceUI::Current::Accent, DT_LEFT | DT_SINGLELINE | DT_VCENTER |
                    DT_END_ELLIPSIS);
            y += Scaled(window, 22);
        };
        const auto drawPorts = [&](UIStringKey key,
            const std::vector<WorkflowInspectorPort>& ports)
        {
            drawHeading(key);
            if (ports.empty())
            {
                RECT empty{x, y, right, y + Scaled(window, 18)};
                DrawTextLine(dc, L"--", empty, WorkspaceUI::Current::SecondaryText);
                y += Scaled(window, 20);
                return;
            }
            for (std::size_t index = 0; index < (std::min)(
                ports.size(), std::size_t{3}); ++index)
            {
                const auto& port = ports[index];
                std::wstring text = std::wstring(ValueTypeText(port.type));
                if (port.required) text += L" *";
                text += L"  ";
                text += Wide(port.id.Value());
                RECT line{x, y, right, y + Scaled(window, 18)};
                DrawTextLine(dc, text, line, WorkspaceUI::Current::Text,
                    DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
                y += Scaled(window, 19);
            }
        };
        if(!isStudy)drawPorts(UIStringKey::WorkflowInputs, inspector.inputs);
        if(!isStudy)drawPorts(UIStringKey::WorkflowOutputs, inspector.outputs);
        if(auto cfg=state.model->InstanceStore().FindDatasetTransformation(node->Id());
           cfg&&cfg->research.valid()){
            const auto& binding=cfg->research;
            const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
            // Presentation only. Never evaluate an upstream node during WM_PAINT.
            const auto* source=ResolveAnalyticalInputDataset(state,node->Id(),kDatasetTransformInputPortId,false);
            auto label=[source](const std::string& id){
                if(source)for(const auto& col:source->columns){
                    if(col.id!=id||col.displayName.empty())continue;
                    // Ambiguous headings need the original, stable identifier.
                    for(const auto& peer:source->columns)
                        if(peer.id!=id&&peer.displayName==col.displayName)return Wide(id);
                    return Wide(col.displayName);
                }
                return Wide(id);
            };
            std::wstring text=L"X · "+label(binding.time)+L"    y · "+label(binding.response);
            if(auto value=state.model->Runtime().Output(node->Id(),kDatasetTransformOutputPortId)){
                if(auto result=value->AsDataset())
                    text+=std::wstring(zh?L"\n結果  ":L"\nResult  ")+std::to_wstring(result->rows.size())+
                        L" × "+std::to_wstring(result->columns.size());
            }
            auto status=state.model->Runtime().Status(node->Id());
            if(status&&status->state==NodeExecutionState::Succeeded&&binding.method==ResearchOperation::Fit&&
               state.precisionOwner.lock()==cfg&&state.precisionGeneration==status->lastEvaluatedGeneration){
                if(state.precision){
                    std::wostringstream line;
                    line.precision(4);
                    line<<(zh?L"\n局部等變異 SE (A, r) ":L"\nLocal IID SE (A, r) ")
                        <<std::sqrt(state.precision->varA)<<L", "<<std::sqrt(state.precision->varRate);
                    if(auto ci=state.precision->local95)
                        line<<L"\n~95% A ["<<ci->aLow<<L", "<<ci->aHigh<<L"]\nr ["<<ci->rLow<<L", "<<ci->rHigh<<L"]";
                    text+=line.str();
                }else text+=zh?L"\n局部標準誤無法估計":L"\nLocal SE unavailable";
            }
            RECT measured{x,y,right,y};
            DrawTextW(dc,text.c_str(),-1,&measured,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
            const int needed=static_cast<int>(measured.bottom-y)+Scaled(window,6);
            RECT box{x,y,right,y+(std::max)(Scaled(window,46),needed)};
            DrawTextLine(dc,text,box,WorkspaceUI::Current::Text,DT_LEFT|DT_WORDBREAK|DT_END_ELLIPSIS);
            y=box.bottom;
        }


        if (!inspector.diagnostic.empty())
        {
            drawHeading(UIStringKey::WorkflowDiagnostic);
            RECT diagnostic{x, y, right, y + Scaled(window, 38)};
            const COLORREF diagnosticColor = inspector.execution ==
                    WorkflowInspectorExecutionState::Failed ||
                    inspector.execution == WorkflowInspectorExecutionState::Blocked
                ? WorkspaceUI::Current::Error : WorkspaceUI::Current::SecondaryText;
            DrawTextLine(dc, Wide(inspector.diagnostic), diagnostic,
                diagnosticColor, DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS);
            y += Scaled(window, 42);
        }

        if (inspector.statistics)
        {
            drawHeading(UIStringKey::AnalysisPage);
            const auto& summary = *inspector.statistics;
            const bool zh = GetUILanguage() == UILanguage::TraditionalChinese;
            std::wostringstream text;
            text.precision(8);
            text << (zh ? L"\u6709\u6548\u6a23\u672c" : L"Valid N")
                 << L": " << summary.count
                 << L"   " << (zh ? L"\u5e73\u5747\u6578" : L"Mean")
                 << L": " << summary.mean
                 << L"\n" << (zh ? L"\u4e2d\u4f4d\u6578" : L"Median")
                 << L": " << summary.median
                 << L"   " << (zh ? L"\u6bcd\u9ad4\u6a19\u6e96\u5dee" :
                    L"Population SD")
                 << L": " << summary.standardDeviation;
            RECT table{x, y, right, y + Scaled(window, 42)};
            DrawTextLine(dc, text.str(), table, WorkspaceUI::Current::Text,
                DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS);
            y += Scaled(window, 46);
        }

        if (inspector.dataset)
        {
            const auto& preview = *inspector.dataset;
            const int clipEnd=windowLayout.upperAction.top-Scaled(window,8);
            if(y+Scaled(window,44)>clipEnd)y=(std::max)(int(state.right.top),y-Scaled(window,4));
            RECT previewHeading{x, y, right, y + Scaled(window, 20)};
            std::wstring previewTitle(GetString(UIStringKey::WorkflowDataPreview));
            if (preview.input)
                previewTitle += L" · " +
                    std::wstring(GetString(UIStringKey::WorkflowInputs));
            const bool compact=y+Scaled(window,44)>clipEnd;
            if(compact)previewTitle+=L"  "+std::to_wstring(preview.rowCount)+L" × "+std::to_wstring(preview.columnCount);
            if(previewHeading.bottom<=clipEnd)DrawTextLine(dc, previewTitle, previewHeading, WorkspaceUI::Current::Accent,
                DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
            y += Scaled(window, 22);
            std::wstring summary = std::wstring(GetString(UIStringKey::WorkflowRows)) +
                L": " + std::to_wstring(preview.rowCount) + L"   " +
                std::wstring(GetString(UIStringKey::WorkflowColumns)) + L": " +
                std::to_wstring(preview.columnCount);
            RECT summaryRect{x, y, right, y + Scaled(window, 20)};
            if(!compact&&summaryRect.bottom<=clipEnd)DrawTextLine(dc, summary, summaryRect, WorkspaceUI::Current::SecondaryText,
                DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
            y += Scaled(window, 22);
            const int available = (std::max)(right - x, 1);
            const int cellWidth = (std::max)(available /
                static_cast<int>((std::max)(preview.columnNames.size(),
                    std::size_t{1})), Scaled(window, 46));
            for (std::size_t column = 0;
                column < preview.columnNames.size() && y+Scaled(window,32)<=clipEnd; ++column)
            {
                RECT cell{x + static_cast<int>(column) * cellWidth, y,
                    (std::min)(right, x + static_cast<int>(column + 1) * cellWidth),
                    y + Scaled(window, 30)};
                std::wstring label = Wide(preview.columnNames[column]);
                label += L"\n";
                label += DatasetTypeText(preview.columnTypes[column]);
                DrawTextLine(dc, label, cell, WorkspaceUI::Current::Accent,
                    DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS);
            }
            y += Scaled(window, 32);
            for (const auto& row : preview.rows)
            {
                if(y+Scaled(window,19)>clipEnd)break;
                for (std::size_t column = 0; column < row.size(); ++column)
                {
                    RECT cell{x + static_cast<int>(column) * cellWidth, y,
                        (std::min)(right, x + static_cast<int>(column + 1) * cellWidth),
                        y + Scaled(window, 19)};
                    DrawTextLine(dc, DatasetCellText(row[column]), cell,
                        WorkspaceUI::Current::Text, DT_LEFT | DT_SINGLELINE |
                            DT_VCENTER | DT_END_ELLIPSIS);
                }
                y += Scaled(window, 20);
            }
        }
    }
    RestoreDC(dc, inspectorClip);
    if (state.workspaceTabs.IsWorkflowActive())
    {
        const bool outputSelected = node && node->TypeIdentity() == "output";
        ShowWindow(GetDlgItem(window, kNavigateId), outputSelected ? SW_HIDE : SW_SHOW);
        ShowWindow(GetDlgItem(window, kRunId), outputSelected ? SW_HIDE : SW_SHOW);
        ShowWindow(GetDlgItem(window, kApplyFormalId), outputSelected ? SW_SHOW : SW_HIDE);
        ShowWindow(GetDlgItem(window, kClearFormalId), outputSelected ? SW_SHOW : SW_HIDE);
        EnableWindow(GetDlgItem(window, kNavigateId), node != nullptr && !outputSelected);
        // WorkflowRuntime is the single evaluator for every registered node.
        // Restricting this command to the original Matrix slice made valid
        // Dataset/Chart/Analysis graphs appear non-runnable even though the
        // same deterministic execution path already supports them.
        EnableWindow(GetDlgItem(window, kRunId), node != nullptr &&
            !outputSelected);
        EnableWindow(GetDlgItem(window, kApplyFormalId), outputSelected &&
            ResolveFormalOutput(state.model->Runtime().Graph()).IsResolved());
        EnableWindow(GetDlgItem(window, kClearFormalId), outputSelected &&
            state.model->Runtime().FormalApplication().HasAppliedPayload());
    }
    DrawWorkspaceTabs(window, state, dc);

    if (NodeLibraryOverlayEnabled() && state.workspaceTabs.IsWorkflowActive())
    {
        const HPEN pen = CreatePen(PS_SOLID, 1, WorkspaceUI::Current::Error);
        const HGDIOBJ oldPen = SelectObject(dc, pen);
        const HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        for (const auto& row : state.nodeLibraryLayout.rows)
        {
            const auto projected = ProjectNodeLibraryRowToViewport(row,
                state.nodeLibraryLayout, state.nodeLibraryViewport.top);
            RECT rectangle{state.nodeLibraryViewport.left, projected.top,
                state.nodeLibraryViewport.right, projected.top + projected.height};
            Rectangle(dc, rectangle.left, rectangle.top,
                rectangle.right, rectangle.bottom);
            const int id = row.categoryHeader
                ? NodeLibraryCategoryControlId(row.category)
                : NodeControlId(row.nodeKind);
            wchar_t label[64]{};
            swprintf_s(label, L"%d r%llu", id,
                static_cast<unsigned long long>(state.nodeLibraryPaintRevision));
            DrawTextLine(dc, label, rectangle, WorkspaceUI::Current::Warning,
                DT_RIGHT | DT_TOP | DT_SINGLELINE);
        }
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(pen);
    }

#if defined(_DEBUG)
    if (state.nodeLibraryDiagnostics.size() < 32)
    {
        std::ostringstream line;
        line << "paintRevision=" << state.nodeLibraryPaintRevision
            << " layoutRevision=" << state.nodeLibraryLayoutRevision
            << " updateRect=" << paint.rcPaint.left << ',' << paint.rcPaint.top
            << ',' << paint.rcPaint.right << ',' << paint.rcPaint.bottom
            << " buffer=" << client.right << 'x' << client.bottom;
        state.nodeLibraryDiagnostics.push_back(line.str());
    }
#endif

    if(buffered)BitBlt(target,paint.rcPaint.left,paint.rcPaint.top,
        paint.rcPaint.right-paint.rcPaint.left,paint.rcPaint.bottom-paint.rcPaint.top,
        dc,paint.rcPaint.left,paint.rcPaint.top,SRCCOPY);
    EndPaint(window, &paint);
}

void CreateAt(WindowState& state, WorkflowNodeFactoryKind kind, POINT client)
{
    const WorkflowPoint screen = CanvasPoint(state, client);
    const WorkflowPoint requested = state.model->Viewport().ScreenToWorld(screen);
    const WorkflowPoint world = state.model->AvailableInsertionPosition(
        kind, requested);
    std::optional<NodeId> created;
    const bool changed = state.presentationHistory &&
        state.presentationHistory->Execute("Create node", [&]
        {
            created = state.model->CreateNode(kind, world);
            return created.has_value();
        });
    if (changed && created)
    {
        SelectOnly(state, *created);
        NotifyStructuralMutation(state);
    }
    else if (kind == WorkflowNodeFactoryKind::Output &&
        state.model->HasOutputNode())
        MessageBoxW(g_window, GetString(UIStringKey::OutputAlreadyExists).data(),
            GetString(UIStringKey::Workflow).data(), MB_OK | MB_ICONINFORMATION);
    if (changed) InvalidateRect(g_window, nullptr, FALSE);
}

void CreateSectionAt(WindowState& state, POINT client)
{
    const WorkflowPoint world = state.model->Viewport().ScreenToWorld(
        CanvasPoint(state, client));
    std::optional<WorkflowSectionId> created;
    const bool changed = ExecutePresentationEdit(state, "Create section", [&] {
        created = state.model->CreateSection(world);
        if (!created) return false;
        const std::wstring title = std::wstring(GetString(UIStringKey::Section)) + L" " +
            std::to_wstring(state.model->Sections().size());
        (void)state.model->RenameSection(*created, Utf8(title));
        return true;
    });
    if (!changed || !created) return;
    SelectSectionOnly(state, *created);
    InvalidateRect(g_window, nullptr, FALSE);
}

constexpr UINT_PTR studyTimer=41317;
void UpdateStudy(HWND window,WindowState& state)
{
    auto& job=state.study;
    if(!job)return;
    auto button=GetDlgItem(window,kRunId);
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    if(!job->Ready()){
        const auto progress=job->Progress();
        if(state.reported!=progress){
            auto label=std::wstring(zh?L"取消 ":L"Cancel ")+std::to_wstring(progress)+L"/"+std::to_wstring(job->Total());
            SetWindowTextW(button,label.c_str());
            EnableWindow(button,TRUE);
            state.reported=progress;
        }
        return;
    }
    KillTimer(window,studyTimer);
    auto result=job->Publish(*state.model);
    auto target=state.studyTarget;
    if(result&&target){
        state.precision=job->Precision();
        state.precisionOwner=state.model->InstanceStore().FindDatasetTransformation(*target);
        if(auto status=state.model->Runtime().Status(*target))
            state.precisionGeneration=status->lastEvaluatedGeneration;
    }
    job.reset();
    state.studyTarget.reset();
    SetWindowTextW(button,GetString(UIStringKey::RunEvaluate).data());
    if(result){
        auto& session=state.model->Session();
        if(!result->failedNodes.empty())(void)session.SetActiveNode(result->failedNodes.front());
        else if(!session.Current().activeNodeId&&!result->evaluatedNodes.empty())
            (void)session.SetActiveNode(result->evaluatedNodes.back());
        if(!state.automatic&&target&&result->IsSuccess()&&state.navigate)
            state.navigate(WorkflowWindowEvent::GraphBindingChanged,session.Current(),
                state.model->InstanceStore(),state.model->Runtime(),&*target,"",state.navigateContext);
    }
    RefreshPresentationControls(window,state);
    InvalidateRect(window,nullptr,FALSE);
}
void QueueStudy(WindowState& state,std::optional<NodeId> target,bool downstream=false,bool automatic=false)
{
    if(state.study)state.study->Cancel();
    state.studyTarget=target;
    state.automatic=automatic;
    state.reported=SIZE_MAX;
    state.study=StudyJob::Start(*state.model,target,downstream);
    if(!state.study||!SetTimer(g_window,studyTimer,40,nullptr)){
        if(state.study)state.study->Cancel();
        state.study.reset();
        KillTimer(g_window,studyTimer);
        SetWindowTextW(GetDlgItem(g_window,kRunId),GetString(UIStringKey::RunEvaluate).data());
        state.watchId.reset();
        KillTimer(g_window,41318);
        RemovePropW(g_window,L"StudyWatch");
        MessageBoxW(g_window,GetUILanguage()==UILanguage::TraditionalChinese?
            L"無法排程，請檢查來源版本、工作量及可用資源。":
            L"Cannot schedule. Check source revision, workload and available resources.",L"Basic_S",MB_OK|MB_ICONWARNING);
        return;
    }
    UpdateStudy(g_window,state);
}
void StopWatching(HWND window,WindowState& state)
{
    state.watchId.reset();
    state.watch.reset();
    KillTimer(window,41318);
    RemovePropW(window,L"StudyWatch");
}
void RunSelected(WindowState& state)
{
    if(state.study){StopWatching(g_window,state);state.study->Cancel();return;}
    if(auto id=state.model->Session().Current().activeNodeId)QueueStudy(state,id);
}

LRESULT CALLBACK RenameSubclass(HWND window, UINT message, WPARAM wParam,
    LPARAM lParam, UINT_PTR, DWORD_PTR);

void FinishRename(HWND window, WindowState& state, bool commit)
{
    const HWND edit = state.renameEdit;
    const auto nodeId = state.renameNode;
    const auto sectionId = state.renameSection;
    state.renameEdit = nullptr;
    state.renameNode.reset();
    state.renameSection.reset();
    if (commit && edit && (nodeId || sectionId))
    {
        const int length = GetWindowTextLengthW(edit);
        std::wstring text(static_cast<size_t>(std::max(length, 0)) + 1, L'\0');
        if (length > 0) GetWindowTextW(edit, text.data(), length + 1);
        text.resize(static_cast<size_t>(std::max(length, 0)));
        if (nodeId && state.model->RenameNode(*nodeId, Utf8(text)))
        {
            const WorkflowNode* renamed = state.model->Runtime().Graph().FindNode(*nodeId);
            (void)state.workspaceTabs.RenameNode(*nodeId,
                renamed ? renamed->Name() : Utf8(text));
            Layout(window, state);
            if (state.navigate)
                state.navigate(WorkflowWindowEvent::NodeRenamed,
                state.model->Session().Current(), state.model->InstanceStore(),
                state.model->Runtime(),
                &*nodeId, renamed ? renamed->Name().c_str() : "",
                state.navigateContext);
        }
        else if (sectionId)
        {
            const std::string title = Utf8(text);
            (void)ExecutePresentationEdit(state, "Rename section", [&] {
                return state.model->RenameSection(*sectionId, title); });
        }
    }
    if (edit) DestroyWindow(edit);
    InvalidateRect(window, nullptr, FALSE);
}

void BeginRenameSection(HWND window, WindowState& state,
    const WorkflowSectionId& sectionId)
{
    const auto found = state.model->Sections().find(sectionId);
    if (found == state.model->Sections().end()) return;
    if (state.renameEdit) FinishRename(window, state, true);
    const RECT rectangle = SectionRect(state, found->second);
    state.renameSection = sectionId;
    state.renameEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
        Wide(found->second.title).c_str(), WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        rectangle.left + Scaled(window, 8), rectangle.top + Scaled(window, 3),
        (std::max)(rectangle.right - rectangle.left - Scaled(window, 16), 30L),
        Scaled(window, 24), window, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!state.renameEdit) { state.renameSection.reset(); return; }
    SetWindowSubclass(state.renameEdit, RenameSubclass, 1, 0);
    SendMessageW(state.renameEdit, EM_SETSEL, 0, -1);
    SetFocus(state.renameEdit);
}

LRESULT CALLBACK RenameSubclass(HWND window, UINT message, WPARAM wParam,
    LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    if (message == WM_KEYDOWN && (wParam == VK_RETURN || wParam == VK_ESCAPE))
    {
        SendMessageW(GetParent(window), kFinishRenameMessage,
            wParam == VK_RETURN, reinterpret_cast<LPARAM>(window));
        return 0;
    }
    if (message == WM_KILLFOCUS)
        PostMessageW(GetParent(window), kFinishRenameMessage, TRUE,
            reinterpret_cast<LPARAM>(window));
    return DefSubclassProc(window, message, wParam, lParam);
}

void BeginRename(HWND window, WindowState& state, const NodeId& nodeId)
{
    const auto presentation = state.model->Presentations().find(nodeId);
    const WorkflowNode* node = state.model->Runtime().Graph().FindNode(nodeId);
    if (presentation == state.model->Presentations().end() || !node) return;
    if (state.renameEdit) FinishRename(window, state, true);
    const RECT nodeRect = NodeRect(state, presentation->second);
    state.renameNode = nodeId;
    state.renameEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
        Wide(node->Name()).c_str(), WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        nodeRect.left + 8, nodeRect.top + 34,
        std::max(nodeRect.right - nodeRect.left - 16, 30L), 25,
        window, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!state.renameEdit) { state.renameNode.reset(); return; }
    SetWindowSubclass(state.renameEdit, RenameSubclass, 1, 0);
    SendMessageW(state.renameEdit, EM_SETSEL, 0, -1);
    SetFocus(state.renameEdit);
}

const DataModel::TypedDataset* ResolveAnalyticalInputDataset(
    WindowState& state, const NodeId& nodeId, const PortId& targetPortId, bool allowEvaluation)
{
    const auto& graph = state.model->Runtime().Graph();
    for (const auto& [connectionId, connection] : graph.Connections())
    {
        (void)connectionId;
        if (connection.targetNodeId != nodeId ||
            connection.targetPortId != targetPortId) continue;
        const WorkflowNode* source = graph.FindNode(connection.sourceNodeId);
        const PortDescriptor* sourcePort = source
            ? source->FindPort(connection.sourcePortId) : nullptr;
        if (!sourcePort || sourcePort->type != ValueType::Dataset) continue;
        if (const auto* resource = state.model->InstanceStore().FindDataForNode(
                connection.sourceNodeId))
            if (const auto* dataset = state.model->InstanceStore().ResolveDataset(
                    *resource)) return dataset;
        if (const auto* output = state.model->Runtime().Output(
                connection.sourceNodeId, connection.sourcePortId))
            if (const auto* dataset = output->AsDataset()) return dataset;
        if (!allowEvaluation) return nullptr;
        const auto evaluated = state.model->Runtime().Execute(
            connection.sourceNodeId);
        if (evaluated.IsSuccess())
            if (const auto* output = state.model->Runtime().Output(
                    connection.sourceNodeId, connection.sourcePortId))
                if (const auto* dataset = output->AsDataset()) return dataset;
    }
    return nullptr;
}

bool ConfigureSelectedAnalyticalNode(HWND window, WindowState& state)
{
    const auto nodeId = state.model->Session().Current().activeNodeId;
    const WorkflowNode* node = nodeId
        ? state.model->Runtime().Graph().FindNode(*nodeId) : nullptr;
    if (!node || (node->TypeIdentity() != "dataset-transform" &&
        node->TypeIdentity() != "dataset-statistics")) return false;
    const auto& primaryPort = node->TypeIdentity() == "dataset-transform"
        ? kDatasetTransformInputPortId : kDatasetStatisticsInputPortId;
    const auto* input = ResolveAnalyticalInputDataset(state, *nodeId,
        primaryPort);
    if (!input)
    {
        MessageBoxW(window,
            GetUILanguage() == UILanguage::TraditionalChinese
                ? L"\u8acb\u5148\u9023\u63a5\u4e00\u500b\u53ef\u6709\u6548\u8a08\u7b97\u7684 Dataset \u8f38\u5165\u3002"
                : L"Connect one valid, evaluable Dataset input first.",
            GetString(UIStringKey::Workflow).data(), MB_OK | MB_ICONINFORMATION);
        return true;
    }
    bool committed = false;
    if (node->TypeIdentity() == "dataset-transform")
    {
        const auto current = state.model->InstanceStore().
            FindDatasetTransformation(*nodeId);
        if (!current) return true;
        if(current->research.valid()){
            const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
            HMENU menu=CreatePopupMenu();
            if(!menu)return true;
            AppendMenuW(menu,MF_STRING,1,zh?L"指數配適":L"Exponential fit");
            AppendMenuW(menu,MF_STRING,2,zh?L"線性與指數比較":L"Compare models");
            AppendMenuW(menu,MF_STRING,3,zh?L"局部 RMSE 掃描":L"Local RMSE grid");
            AppendMenuW(menu,MF_STRING,4,zh?L"數值微分":L"Numerical derivative");
            AppendMenuW(menu,MF_STRING,5,zh?L"累積積分":L"Cumulative integral");
            AppendMenuW(menu,MF_STRING,6,zh?L"配對平均與差值":L"Paired mean and difference");
            AppendMenuW(menu,MF_STRING,7,zh?L"等間隔頻譜與 PSD":L"Uniform spectrum and PSD");
            CheckMenuRadioItem(menu,1,7,UINT(current->research.method),MF_BYCOMMAND);
            POINT pt{};GetCursorPos(&pt);
            int choice=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,
                pt.x,pt.y,0,window,nullptr);
            DestroyMenu(menu);
            if(choice>=1&&choice<=7&&choice!=int(current->research.method)){
                auto binding=current->research;
                binding.method=ResearchOperation(choice);
                const char* label=choice==1?(zh?"指數配適":"Exponential fit"):
                    choice==2?(zh?"線性與指數比較":"Compare models"):
                    choice==3?(zh?"局部 RMSE 掃描":"Local RMSE grid"):
                    choice==4?(zh?"數值微分":"Numerical derivative"):
                    choice==5?(zh?"累積積分":"Cumulative integral"):
                    choice==6?(zh?"配對平均與差值":"Paired mean and difference"):
                    (zh?"頻譜與 PSD":"Spectrum and PSD");
                ExecutePresentationEdit(state,"Change research model",[&]{
                    return state.model->ConfigureResearch(*nodeId,binding)&&
                        state.model->Runtime().SetNodeName(*nodeId,label);
                });
                InvalidateRect(window,nullptr,FALSE);
            }
            return true;
        }
        const auto* secondaryInput = ResolveAnalyticalInputDataset(state,
            *nodeId, kDatasetTransformSecondaryInputPortId);
        const auto candidate = ShowWorkflowDatasetTransformationDialog(
            window, *input, current->pipeline, secondaryInput);
        if (!candidate) return true;
        if (*candidate == current->pipeline)
            committed = true;
        else committed = ExecutePresentationEdit(state,
            "Configure Dataset transformation", [&]
            { return state.model->ConfigureDatasetTransformation(
                *nodeId, *candidate); });
    }
    else
    {
        const auto current = state.model->InstanceStore().
            FindDatasetStatistics(*nodeId);
        if (!current) return true;
        const auto candidate = ShowWorkflowDatasetStatisticsDialog(
            window, *input, *current);
        if (!candidate) return true;
        if (candidate->columnId == current->columnId &&
            candidate->percentiles == current->percentiles &&
            candidate->missingPolicy == current->missingPolicy)
            committed = true;
        else committed = ExecutePresentationEdit(state,
            "Configure descriptive statistics", [&]
            { return state.model->ConfigureDatasetStatistics(*nodeId,
                candidate->columnId, candidate->percentiles,
                candidate->missingPolicy); });
    }
    if (!committed) return true;
    const auto evaluated = state.model->Runtime().Execute(*nodeId);
    if (state.navigate)
    {
        const auto* status = state.model->Runtime().Status(*nodeId);
        state.navigate(WorkflowWindowEvent::GraphBindingChanged,
            state.model->Session().Current(), state.model->InstanceStore(),
            state.model->Runtime(), &*nodeId,
            evaluated.IsSuccess() || !status ? "" : status->message.c_str(),
            state.navigateContext);
    }
    RefreshPresentationControls(window, state);
    InvalidateRect(window, &state.right, FALSE);
    return true;
}

void Navigate(WindowState& state)
{
    const auto& context = state.model->Session().Current();
    if (!context.IsActive() || !state.navigate) return;
    const WorkflowNode* node = state.model->Session().ActiveNode();
    if (!node || node->TypeIdentity() == "output") return;
    const EditorTarget target = state.model->Session().Current().editorTarget;
    if (IsWorkflowProjectionEditorTarget(target) ||
        target == EditorTarget::Matrix || target == EditorTarget::Composite)
    {
        (void)state.workspaceTabs.OpenOrActivate(node->Id(), target, node->Name());
        SetWorkflowControlsVisible(g_window, state, false);
        HideMatrixEditor();
        HideCompositeEditor();
        HideWorkflowProjectionPage();
        Layout(g_window, state);
        InvalidateRect(g_window, nullptr, FALSE);
    }
    state.navigate(WorkflowWindowEvent::Navigate, context,
        state.model->InstanceStore(), state.model->Runtime(),
        context.activeNodeId ? &*context.activeNodeId : nullptr,
        node ? node->Name().c_str() : "", state.navigateContext);
}

void ActivateWorkspaceTab(HWND window, WindowState& state,
    WorkflowWorkspaceTabId tabId)
{
    if (!state.workspaceTabs.Activate(tabId)) return;
    HideMatrixEditor();
    HideCompositeEditor();
    HideWorkflowProjectionPage();
    if (state.workspaceTabs.IsWorkflowActive())
    {
        SetWorkflowControlsVisible(window, state, true);
        Layout(window, state);
        InvalidateRect(window, nullptr, FALSE);
        return;
    }
    const WorkflowWorkspaceTab* tab = state.workspaceTabs.ActiveTab();
    if (!tab || !tab->nodeId || !state.model->Runtime().Graph().FindNode(*tab->nodeId))
    {
        if (tab && tab->nodeId) (void)state.workspaceTabs.RemoveNode(*tab->nodeId);
        (void)state.workspaceTabs.Activate(WorkflowWorkspaceTabs::kWorkflowTabId);
        SetWorkflowControlsVisible(window, state, true);
        Layout(window, state);
        InvalidateRect(window, nullptr, FALSE);
        return;
    }
    SelectOnly(state, *tab->nodeId);
    if (!state.model->Session().SetEditorTarget(tab->pageKind).IsSuccess())
    {
        (void)state.workspaceTabs.RemoveNode(*tab->nodeId);
        (void)state.workspaceTabs.Activate(WorkflowWorkspaceTabs::kWorkflowTabId);
        SetWorkflowControlsVisible(window, state, true);
        Layout(window, state);
        InvalidateRect(window, nullptr, FALSE);
        return;
    }
    SetWorkflowControlsVisible(window, state, false);
    Layout(window, state);
    if (state.navigate)
    {
        const WorkflowNode* node = state.model->Session().ActiveNode();
        state.navigate(WorkflowWindowEvent::Navigate,
            state.model->Session().Current(), state.model->InstanceStore(),
            state.model->Runtime(), &*tab->nodeId,
            node ? node->Name().c_str() : "", state.navigateContext);
    }
    InvalidateRect(window, nullptr, FALSE);
}

void CloseWorkspaceTab(HWND window, WindowState& state,
    WorkflowWorkspaceTabId tabId)
{
    const WorkflowWorkspaceTab* active = state.workspaceTabs.ActiveTab();
    const bool closingActive = active && active->id == tabId;
    const EditorTarget closingKind = closingActive ? active->pageKind : EditorTarget::None;
    if (!state.workspaceTabs.Close(tabId)) return;
    if (closingActive)
    {
        if (closingKind == EditorTarget::Matrix) CloseMatrixEditor();
        if (closingKind == EditorTarget::Composite) CloseCompositeEditor();
        if (IsWorkflowProjectionEditorTarget(closingKind))
            CloseWorkflowProjectionPage();
        ActivateWorkspaceTab(window, state, state.workspaceTabs.ActiveId());
    }
    else
    {
        Layout(window, state);
        InvalidateRect(window, &state.tabBar, FALSE);
    }
}

void RemoveWorkspaceTabsForNode(HWND window, WindowState& state,
    const NodeId& nodeId)
{
    const WorkflowWorkspaceTab* active = state.workspaceTabs.ActiveTab();
    const bool removedActive = active &&
        active->nodeId == std::optional<NodeId>{nodeId};
    if (state.workspaceTabs.RemoveNode(nodeId) == 0) return;
    if (removedActive)
    {
        CloseMatrixEditor();
        CloseCompositeEditor();
        CloseWorkflowProjectionPage();
        ActivateWorkspaceTab(window, state, state.workspaceTabs.ActiveId());
    }
    else
    {
        Layout(window, state);
        InvalidateRect(window, &state.tabBar, FALSE);
    }
}

void NodeMenu(HWND window, WindowState& state, const NodeId& nodeId, POINT screen)
{
    if (!state.selectedNodes.contains(nodeId)) SelectOnly(state, nodeId);
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, kRenameId, GetString(UIStringKey::Rename).data());
    AppendMenuW(menu, MF_STRING, kPropertiesId, GetString(UIStringKey::Properties).data());
    HMENU disconnect = CreatePopupMenu();
    state.disconnectMenuIds.clear();
    for (const auto& [id, connection] : state.model->Runtime().Graph().Connections())
    {
        NodeId other;
        if (connection.sourceNodeId == nodeId) other = connection.targetNodeId;
        else if (connection.targetNodeId == nodeId) other = connection.sourceNodeId;
        else continue;
        const WorkflowNode* otherNode = state.model->Runtime().Graph().FindNode(other);
        state.disconnectMenuIds.push_back(id);
        AppendMenuW(disconnect, MF_STRING,
            kDisconnectBaseId + state.disconnectMenuIds.size() - 1,
            otherNode ? Wide(otherNode->Name()).c_str() : L"--");
    }
    if (!state.disconnectMenuIds.empty()) AppendMenuW(disconnect, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(disconnect, MF_STRING, kDisconnectAllId,
        GetString(UIStringKey::DisconnectAll).data());
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(disconnect),
        GetString(UIStringKey::Disconnect).data());
    HMENU sections = CreatePopupMenu();
    state.sectionMenuIds.clear();
    for (const auto& [sectionId, section] : state.model->Sections())
    {
        state.sectionMenuIds.push_back(sectionId);
        AppendMenuW(sections, MF_STRING,
            kAddToSectionBaseId + state.sectionMenuIds.size() - 1,
            Wide(section.title).c_str());
    }
    if (!state.sectionMenuIds.empty())
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(sections),
            GetString(UIStringKey::AddToSection).data());
    if (state.model->SectionForNode(nodeId))
        AppendMenuW(menu, MF_STRING, kRemoveFromSectionId,
            GetString(UIStringKey::RemoveFromSection).data());
    if (state.selectedNodes.size() >= 2)
    {
        HMENU align = CreatePopupMenu();
        const UIStringKey alignKeys[]{UIStringKey::AlignLeft,
            UIStringKey::AlignHorizontalCenter, UIStringKey::AlignRight,
            UIStringKey::AlignTop, UIStringKey::AlignVerticalCenter,
            UIStringKey::AlignBottom};
        for (int index = 0; index < 6; ++index)
            AppendMenuW(align, MF_STRING, kAlignBaseId + index,
                GetString(alignKeys[index]).data());
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(align),
            GetString(UIStringKey::AlignSelection).data());
        if (state.selectedNodes.size() >= 3)
        {
            HMENU distribute = CreatePopupMenu();
            AppendMenuW(distribute, MF_STRING, kDistributeBaseId,
                GetString(UIStringKey::DistributeHorizontal).data());
            AppendMenuW(distribute, MF_STRING, kDistributeBaseId + 1,
                GetString(UIStringKey::DistributeVertical).data());
            AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(distribute),
                GetString(UIStringKey::DistributeSelection).data());
        }
        AppendMenuW(menu, MF_STRING, kFitSelectionId,
            GetString(UIStringKey::FitSelection).data());
        AppendMenuW(menu, MF_STRING, kCreateSectionFromSelectionId,
            GetString(UIStringKey::CreateSectionFromSelection).data());
    }
    AppendMenuW(menu, MF_STRING, kDuplicateSelectionId,
        GetString(UIStringKey::DuplicateSelection).data());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kDeleteId, GetString(UIStringKey::DeleteNode).data());
    const int command = Workflow::WorkspaceUI::Native::TrackMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
        screen.x, screen.y, 0, window, nullptr);
    DestroyMenu(menu);
    if (command == kRenameId) BeginRename(window, state, nodeId);
    else if (command == kPropertiesId) { if(!ConfigureSelectedAnalyticalNode(window,state))Navigate(state); }
    else if (command == kDisconnectAllId)
    {
        const bool changed = state.presentationHistory &&
            state.presentationHistory->Execute("Disconnect node", [&]
            { return state.model->DisconnectAll(nodeId) != 0; });
        if (changed) NotifyStructuralMutation(state);
    }
    else if (command == kDeleteId)
        (void)DeleteSelectedNodes(window, state);
    else if (command == kRemoveFromSectionId)
    {
        (void)ExecutePresentationEdit(state, "Remove from section", [&] {
            bool changed = false;
            for (const auto& selected : state.selectedNodes)
                if (const auto sectionId = state.model->SectionForNode(selected))
                    changed = state.model->RemoveNodeFromSection(*sectionId, selected) || changed;
            return changed;
        });
    }
    else if (command >= kAlignBaseId && command < kAlignBaseId + 6)
    {
        const std::vector<NodeId> nodes(
            state.selectedNodes.begin(), state.selectedNodes.end());
        (void)ExecutePresentationEdit(state, "Align nodes", [&] {
            return state.model->AlignNodes(nodes,
                static_cast<WorkflowAlignment>(command - kAlignBaseId)); });
    }
    else if (command == kDistributeBaseId || command == kDistributeBaseId + 1)
    {
        const std::vector<NodeId> nodes(
            state.selectedNodes.begin(), state.selectedNodes.end());
        (void)ExecutePresentationEdit(state, "Distribute nodes", [&] {
            return state.model->DistributeNodes(nodes, command == kDistributeBaseId
                ? WorkflowDistribution::Horizontal : WorkflowDistribution::Vertical); });
    }
    else if (command == kFitSelectionId)
    {
        const std::vector<NodeId> nodes(
            state.selectedNodes.begin(), state.selectedNodes.end());
        (void)ExecutePresentationEdit(state, "Fit selection", [&] {
            return state.model->FitSelection(nodes,
                state.canvas.right - state.canvas.left,
                state.canvas.bottom - state.canvas.top); }, false);
    }
    else if (command == kDuplicateSelectionId)
    {
        state.clipboard.assign(state.selectedNodes.begin(), state.selectedNodes.end());
        state.pasteCount = 0;
        PasteClipboard(state);
    }
    else if (command == kCreateSectionFromSelectionId)
    {
        const std::vector<NodeId> nodes(
            state.selectedNodes.begin(), state.selectedNodes.end());
        (void)ExecutePresentationEdit(state, "Create section", [&] {
            const auto bounds = state.model->SelectionBounds(nodes);
            if (!bounds) return false;
            const auto section = state.model->CreateSection(
                {bounds->left - 28.0, bounds->top - 60.0});
            if (!section) return false;
            (void)state.model->AddNodesToSection(*section, nodes);
            (void)state.model->FitSectionToContents(*section);
            return true;
        });
    }
    else if (command >= kAddToSectionBaseId &&
        static_cast<size_t>(command - kAddToSectionBaseId) < state.sectionMenuIds.size())
    {
        std::vector<NodeId> nodes(state.selectedNodes.begin(), state.selectedNodes.end());
        (void)ExecutePresentationEdit(state, "Add to section", [&] {
            return state.model->AddNodesToSection(state.sectionMenuIds[
                static_cast<size_t>(command - kAddToSectionBaseId)], nodes); });
    }
    else if (command >= kDisconnectBaseId &&
        static_cast<size_t>(command - kDisconnectBaseId) < state.disconnectMenuIds.size())
    {
        const ConnectionId connectionId = state.disconnectMenuIds[
            static_cast<size_t>(command - kDisconnectBaseId)];
        const bool changed = state.presentationHistory &&
            state.presentationHistory->Execute("Disconnect nodes", [&]
            { return state.model->Disconnect(connectionId); });
        if (changed) NotifyStructuralMutation(state);
    }
    InvalidateRect(window, nullptr, FALSE);
}

void SectionMenu(HWND window, WindowState& state,
    const WorkflowSectionId& sectionId, POINT screen)
{
    if (!state.selectedSections.contains(sectionId)) SelectSectionOnly(state, sectionId);
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, kRenameId, GetString(UIStringKey::Rename).data());
    AppendMenuW(menu, MF_STRING, kFitSectionId,
        GetString(UIStringKey::FitSectionToContents).data());
    const bool collapsed = state.model->Sections().at(sectionId).collapsed;
    AppendMenuW(menu, MF_STRING, kCollapseSectionId,
        GetString(collapsed ? UIStringKey::ExpandSection
            : UIStringKey::CollapseSection).data());
    if (state.selectedSections.size() >= 2)
        AppendMenuW(menu, MF_STRING, kMergeSectionsId,
            GetString(UIStringKey::MergeSections).data());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kDeleteId, GetString(UIStringKey::DeleteNode).data());
    const int command = Workflow::WorkspaceUI::Native::TrackMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
        screen.x, screen.y, 0, window, nullptr);
    DestroyMenu(menu);
    if (command == kRenameId) BeginRenameSection(window, state, sectionId);
    else if (command == kFitSectionId)
        (void)ExecutePresentationEdit(state, "Fit section", [&] {
            return state.model->FitSectionToContents(sectionId); });
    else if (command == kCollapseSectionId)
        (void)ExecutePresentationEdit(state, "Collapse section", [&] {
            return state.model->SetSectionCollapsed(sectionId, !collapsed); });
    else if (command == kMergeSectionsId)
    {
        const std::vector<WorkflowSectionId> sections(
            state.selectedSections.begin(), state.selectedSections.end());
        std::optional<WorkflowSectionId> merged;
        (void)ExecutePresentationEdit(state, "Merge sections", [&] {
            merged = state.model->MergeSections(sections); return merged.has_value(); });
        state.selectedSections.clear();
        state.selectedSection = merged;
        if (merged) state.selectedSections.insert(*merged);
    }
    else if (command == kDeleteId)
    {
        (void)ExecutePresentationEdit(state, "Delete section", [&] {
            return state.model->DeleteSection(sectionId); });
        state.selectedSection.reset();
        state.selectedSections.erase(sectionId);
    }
    InvalidateRect(window, nullptr, FALSE);
}

bool EnableManualRoute(WindowState& state, const ConnectionId& connectionId)
{
    const WorkflowConnection* connection =
        state.model->Runtime().Graph().FindConnection(connectionId);
    if (!connection) return false;
    const auto sourcePresentation = state.model->Presentations().find(
        connection->sourceNodeId);
    const auto targetPresentation = state.model->Presentations().find(
        connection->targetNodeId);
    const WorkflowNode* sourceNode = state.model->Runtime().Graph().FindNode(
        connection->sourceNodeId);
    const WorkflowNode* targetNode = state.model->Runtime().Graph().FindNode(
        connection->targetNodeId);
    const PortDescriptor* sourcePort = sourceNode
        ? sourceNode->FindPort(connection->sourcePortId) : nullptr;
    const PortDescriptor* targetPort = targetNode
        ? targetNode->FindPort(connection->targetPortId) : nullptr;
    if (sourcePresentation == state.model->Presentations().end() ||
        targetPresentation == state.model->Presentations().end() ||
        !sourceNode || !targetNode || !sourcePort || !targetPort) return false;
    const auto portAnchor = [](const NodePresentation& presentation,
        const WorkflowNode& node, const PortDescriptor& port)
    {
        std::size_t index = 0, count = 0;
        for (const auto& candidate : node.Ports())
            if (candidate.direction == port.direction)
            {
                if (candidate.id == port.id) index = count;
                ++count;
            }
        return CalculateNodePortAnchor(presentation, port.direction,
            index, count, port.side);
    };
    const WorkflowPoint source = portAnchor(sourcePresentation->second,
        *sourceNode, *sourcePort);
    const WorkflowPoint target = portAnchor(targetPresentation->second,
        *targetNode, *targetPort);
    const WorkflowConnectionStyle style = state.model->ConnectionStyle(connectionId);
    EdgeRoutePresentation route = state.model->ConnectionRoute(connectionId);
    const bool missing = style == WorkflowConnectionStyle::Curve
        ? !route.curve.has_value() : !route.orthogonal.has_value();
    if (missing)
    {
        const auto materialized = MaterializeManualRoute(style, source, target,
            CalculateWorkflowConnectionRoute(source, target, style));
        if (style == WorkflowConnectionStyle::Curve) route.curve = materialized.curve;
        else route.orthogonal = materialized.orthogonal;
    }
    route.mode = EdgeRouteMode::Manual;
    return state.model->SetConnectionRoutePresentation(connectionId, std::move(route));
}

void EmptyMenu(HWND window, WindowState& state, POINT client, POINT screen)
{
    HMENU menu = CreatePopupMenu();
    HMENU add = CreatePopupMenu();
    AppendMenuW(add, MF_STRING, kAddDataId, GetString(UIStringKey::Data).data());
    AppendMenuW(add, MF_STRING, kAddChartId, GetString(UIStringKey::Chart).data());
    AppendMenuW(add, MF_STRING, kAddFunctionId,
        GetString(UIStringKey::WorkflowFunction).data());
    AppendMenuW(add, MF_STRING, kAddStyleId, GetString(UIStringKey::Style).data());
    AppendMenuW(add, MF_STRING, kAddAnimationId, GetString(UIStringKey::Animation).data());
    AppendMenuW(add, MF_STRING, kAddStatisticalAnalysisId,
        GetString(UIStringKey::NodeLibraryAnalysis).data());
    AppendMenuW(add, MF_STRING, kAddRelationSamplingId,
        GetString(UIStringKey::RelationSampling).data());
    AppendMenuW(add, MF_STRING, kAddDatasetTransformationId,
        GetString(UIStringKey::Transform).data());
    AppendMenuW(add, MF_STRING, kAddDatasetStatisticsId,
        GetString(UIStringKey::AnalysisPage).data());
    AppendMenuW(add, MF_STRING, kAddMatrixSourceId,
        GetString(UIStringKey::MatrixSource).data());
    AppendMenuW(add, MF_STRING, kAddMatrixOperationId,
        GetString(UIStringKey::MatrixOperationNode).data());
    AppendMenuW(add, MF_STRING, kAddHeatmapId,
        GetString(UIStringKey::Heatmap).data());
    AppendMenuW(add, MF_STRING, kAddCompositeId,
        GetString(UIStringKey::Composite).data());
    AppendMenuW(add, MF_STRING, kAddTransitionId,
        GetString(UIStringKey::Transition).data());
    AppendMenuW(add, MF_STRING, kAddOutputId,
        GetString(UIStringKey::Output).data());
    AppendMenuW(add, MF_STRING, kAddSectionId,
        GetString(UIStringKey::CreateSection).data());
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(add),
        GetString(UIStringKey::Add).data());
    const int command = Workflow::WorkspaceUI::Native::TrackMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
        screen.x, screen.y, 0, window, nullptr);
    DestroyMenu(menu);
    if (command == kAddDataId) CreateAt(state, WorkflowNodeFactoryKind::Data, client);
    if (command == kAddChartId) CreateAt(state, WorkflowNodeFactoryKind::Chart, client);
    if (command == kAddFunctionId) CreateAt(state,
        WorkflowNodeFactoryKind::Function, client);
    if (command == kAddStyleId) CreateAt(state, WorkflowNodeFactoryKind::Style, client);
    if (command == kAddAnimationId) CreateAt(state, WorkflowNodeFactoryKind::Animation, client);
    if (command == kAddStatisticalAnalysisId) CreateAt(state,
        WorkflowNodeFactoryKind::StatisticalAnalysis, client);
    if (command == kAddRelationSamplingId) CreateAt(state,
        WorkflowNodeFactoryKind::RelationSampling, client);
    if (command == kAddDatasetTransformationId) CreateAt(state,
        WorkflowNodeFactoryKind::DatasetTransformation, client);
    if (command == kAddDatasetStatisticsId) CreateAt(state,
        WorkflowNodeFactoryKind::DatasetStatistics, client);
    if (command == kAddMatrixSourceId) CreateAt(state,
        WorkflowNodeFactoryKind::MatrixSource, client);
    if (command == kAddMatrixOperationId) CreateAt(state,
        WorkflowNodeFactoryKind::MatrixOperation, client);
    if (command == kAddHeatmapId) CreateAt(state,
        WorkflowNodeFactoryKind::Heatmap, client);
    if (command == kAddCompositeId) CreateAt(state,
        WorkflowNodeFactoryKind::Composite, client);
    if (command == kAddTransitionId) CreateAt(state,
        WorkflowNodeFactoryKind::Transition, client);
    if (command == kAddOutputId) CreateAt(state,
        WorkflowNodeFactoryKind::Output, client);
    if (command == kAddSectionId) CreateSectionAt(state, client);
}

struct ExportDialogState
{
    HWND owner = nullptr;
    WorkflowExportOptions options{};
    bool accepted = false;
    bool finished = false;
};

ExportDialogState* ExportState(HWND window)
{
    return reinterpret_cast<ExportDialogState*>(
        GetWindowLongPtrW(window, GWLP_USERDATA));
}

void SetControlFont(HWND control)
{
    if (control)
        Workflow::WorkspaceUI::Native::ApplyControl(control);
}

void UpdateExportDialogFormat(HWND window, ExportDialogState& state)
{
    const bool png = state.options.format == WorkflowExportFormat::Png;
    ShowWindow(GetDlgItem(window, kExportScaleId), png ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(window, kExportScaleVectorId), png ? SW_HIDE : SW_SHOW);
    EnableWindow(GetDlgItem(window, kExportScaleId), png);
}

void LayoutExportDialog(HWND window)
{
    RECT client{};
    GetClientRect(window, &client);
    const double dpi = DpiScale(window);
    const int margin = ScaleWorkflowPixel(dpi, 20);
    const int labelWidth = ScaleWorkflowPixel(dpi, 110);
    const int rowHeight = ScaleWorkflowPixel(dpi, 26);
    const int controlHeight = ScaleWorkflowPixel(dpi, 26);
    const int rowStep = ScaleWorkflowPixel(dpi, 45);
    const int left = margin + labelWidth;
    const int width = (std::max)(client.right - left - margin, 1L);
    const int labels[]{kExportFormatLabelId, kExportBackgroundLabelId,
        kExportGridLabelId, kExportScaleLabelId, kExportRangeLabelId};
    const int controls[]{kExportFormatId, kExportBackgroundId,
        kExportGridId, kExportScaleId, kExportRangeId};
    for (std::size_t index = 0; index < std::size(labels); ++index)
    {
        const int y = margin + static_cast<int>(index) * rowStep;
        MoveWindow(GetDlgItem(window, labels[index]), margin, y,
            labelWidth - ScaleWorkflowPixel(dpi, 8), rowHeight, TRUE);
        const bool combo = controls[index] == kExportFormatId ||
            controls[index] == kExportBackgroundId ||
            controls[index] == kExportScaleId;
        MoveWindow(GetDlgItem(window, controls[index]), left, y,
            width, combo ? ScaleWorkflowPixel(dpi, 150) : controlHeight, TRUE);
    }
    MoveWindow(GetDlgItem(window, kExportScaleVectorId), left,
        margin + 3 * rowStep, width, controlHeight, TRUE);
    const int buttonWidth = ScaleWorkflowPixel(dpi, 100);
    const int buttonHeight = ScaleWorkflowPixel(dpi, 30);
    const int buttonGap = ScaleWorkflowPixel(dpi, 10);
    const int buttonY = client.bottom - margin - buttonHeight;
    MoveWindow(GetDlgItem(window, kExportConfirmId),
        client.right - margin - buttonWidth, buttonY,
        buttonWidth, buttonHeight, TRUE);
    MoveWindow(GetDlgItem(window, kExportCancelId),
        client.right - margin - 2 * buttonWidth - buttonGap, buttonY,
        buttonWidth, buttonHeight, TRUE);
}

LRESULT CALLBACK ExportDialogProc(
    HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    ExportDialogState* state = ExportState(window);
    switch (message)
    {
    case WM_CREATE:
    {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        state = static_cast<ExportDialogState*>(create->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
        const HINSTANCE instance = GetModuleHandleW(nullptr);
        const auto createStatic = [&](int id, std::wstring_view text)
        {
            HWND control = CreateWindowExW(0, L"STATIC", text.data(),
                WS_CHILD | WS_VISIBLE | SS_LEFT, 0, 0, 0, 0, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
            SetControlFont(control);
            return control;
        };
        createStatic(kExportFormatLabelId, GetString(UIStringKey::ExportFormat));
        createStatic(kExportBackgroundLabelId, GetString(UIStringKey::ExportBackground));
        createStatic(kExportGridLabelId, GetString(UIStringKey::ExportGrid));
        createStatic(kExportScaleLabelId, GetString(UIStringKey::ExportScale));
        createStatic(kExportRangeLabelId, GetString(UIStringKey::ExportRange));
        const auto createCombo = [&](int id)
        {
            HWND control = CreateWindowExW(0, WC_COMBOBOXW, L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                0, 0, 0, 0, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
            SetControlFont(control);
            return control;
        };
        HWND format = createCombo(kExportFormatId);
        SendMessageW(format, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(GetString(UIStringKey::ExportPng).data()));
        SendMessageW(format, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(GetString(UIStringKey::ExportSvg).data()));
        SendMessageW(format, CB_SETCURSEL,
            state->options.format == WorkflowExportFormat::Svg ? 1 : 0, 0);
        HWND background = createCombo(kExportBackgroundId);
        SendMessageW(background, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(GetString(UIStringKey::ExportEditorBackground).data()));
        SendMessageW(background, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(GetString(UIStringKey::ExportTransparent).data()));
        SendMessageW(background, CB_SETCURSEL,
            state->options.background == WorkflowExportBackground::Transparent ? 1 : 0, 0);
        HWND grid = CreateWindowExW(0, L"BUTTON",
            GetString(UIStringKey::ExportShowGrid).data(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kExportGridId)), instance, nullptr);
        SetControlFont(grid);
        SendMessageW(grid, BM_SETCHECK,
            state->options.showGrid ? BST_CHECKED : BST_UNCHECKED, 0);
        HWND scale = createCombo(kExportScaleId);
        SendMessageW(scale, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"1x"));
        SendMessageW(scale, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"2x"));
        SendMessageW(scale, CB_SETCURSEL,
            state->options.rasterScale == 2 ? 1 : 0, 0);
        createStatic(kExportScaleVectorId, GetString(UIStringKey::ExportVector));
        HWND range = createStatic(kExportRangeId,
            GetString(UIStringKey::ExportFullWorkflow));
        EnableWindow(range, FALSE);
        HWND cancel = CreateWindowExW(0, L"BUTTON", GetString(UIStringKey::Cancel).data(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kExportCancelId)), instance, nullptr);
        HWND confirm = CreateWindowExW(0, L"BUTTON",
            GetString(UIStringKey::ExportAction).data(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kExportConfirmId)), instance, nullptr);
        SetControlFont(cancel);
        SetControlFont(confirm);
        LayoutExportDialog(window);
        UpdateExportDialogFormat(window, *state);
        return 0;
    }
    case WM_SIZE:
        LayoutExportDialog(window);
        return 0;
    case WM_DPICHANGED:
        if (const RECT* suggested = reinterpret_cast<const RECT*>(lParam))
            SetWindowPos(window, nullptr, suggested->left, suggested->top,
                suggested->right - suggested->left,
                suggested->bottom - suggested->top,
                SWP_NOACTIVATE | SWP_NOZORDER);
        LayoutExportDialog(window);
        return 0;
    case WM_COMMAND:
        if (!state) break;
        if (LOWORD(wParam) == kExportFormatId && HIWORD(wParam) == CBN_SELCHANGE)
        {
            state->options.format = SendMessageW(GetDlgItem(window, kExportFormatId),
                CB_GETCURSEL, 0, 0) == 1
                ? WorkflowExportFormat::Svg : WorkflowExportFormat::Png;
            UpdateExportDialogFormat(window, *state);
            return 0;
        }
        if (LOWORD(wParam) == kExportConfirmId)
        {
            state->options.background = SendMessageW(
                GetDlgItem(window, kExportBackgroundId), CB_GETCURSEL, 0, 0) == 1
                ? WorkflowExportBackground::Transparent
                : WorkflowExportBackground::Editor;
            state->options.showGrid = SendMessageW(GetDlgItem(window, kExportGridId),
                BM_GETCHECK, 0, 0) == BST_CHECKED;
            state->options.rasterScale = SendMessageW(GetDlgItem(window, kExportScaleId),
                CB_GETCURSEL, 0, 0) == 1 ? 2 : 1;
            state->accepted = true;
            state->finished = true;
            DestroyWindow(window);
            return 0;
        }
        if (LOWORD(wParam) == kExportCancelId)
        {
            state->finished = true;
            DestroyWindow(window);
            return 0;
        }
        break;
    case WM_CLOSE:
        if (state) state->finished = true;
        DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        if (state) state->finished = true;
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

bool ShowWorkflowExportDialog(
    HWND owner, WorkflowExportOptions& options)
{
    static const bool registered = []
    {
        WNDCLASSW windowClass{};
        windowClass.lpfnWndProc = ExportDialogProc;
        windowClass.hInstance = GetModuleHandleW(nullptr);
        windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        windowClass.lpszClassName = kExportDialogClass;
        return RegisterClassW(&windowClass) != 0 ||
            GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
    }();
    if (!registered) return false;
    ExportDialogState state{owner, options};
    const double dpi = static_cast<double>(GetDpiForWindow(owner)) / 96.0;
    const int width = ScaleWorkflowPixel(dpi, 430);
    const int height = ScaleWorkflowPixel(dpi, 340);
    RECT ownerRect{};
    GetWindowRect(owner, &ownerRect);
    const int x = ownerRect.left + ((ownerRect.right - ownerRect.left) - width) / 2;
    const int y = ownerRect.top + ((ownerRect.bottom - ownerRect.top) - height) / 2;
    HWND dialog = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT,
        kExportDialogClass, GetString(UIStringKey::ExportWorkflow).data(),
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN,
        x, y, width, height, owner, nullptr, GetModuleHandleW(nullptr), &state);
    if (!dialog) return false;
    EnableWindow(owner, FALSE);
    ShowWindow(dialog, SW_SHOW);
    UpdateWindow(dialog);
    MSG message{};
    while (!state.finished)
    {
        const BOOL result = GetMessageW(&message, nullptr, 0, 0);
        if (result <= 0)
        {
            if (result == 0) PostQuitMessage(static_cast<int>(message.wParam));
            break;
        }
        if (!IsDialogMessageW(dialog, &message))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    if (IsWindow(dialog)) DestroyWindow(dialog);
    EnableWindow(owner, TRUE);
    SetActiveWindow(owner);
    if (!state.accepted) return false;
    options = state.options;
    return true;
}

void ExportWorkflow(HWND window, WindowState& state)
{
    WorkflowExportOptions options = state.exportOptions;
    if (!ShowWorkflowExportDialog(window, options)) return;
    state.exportOptions = options;
    const WorkflowExportPlan plan = CalculateWorkflowExportPlan(
        *state.model, options, 48.0);
    if (plan.status == WorkflowExportPlanStatus::Empty)
    {
        MessageBoxW(window, GetString(UIStringKey::NothingToExport).data(),
            GetString(UIStringKey::ExportWorkflow).data(), MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (plan.status == WorkflowExportPlanStatus::TooLarge)
    {
        MessageBoxW(window, GetString(UIStringKey::ExportImageTooLarge).data(),
            GetString(UIStringKey::ExportWorkflow).data(), MB_OK | MB_ICONWARNING);
        return;
    }
    if (plan.status != WorkflowExportPlanStatus::Ready)
    {
        MessageBoxW(window, GetString(UIStringKey::WorkflowExportFailed).data(),
            GetString(UIStringKey::ExportWorkflow).data(), MB_OK | MB_ICONERROR);
        return;
    }

    wchar_t path[32768]{};
    wcscpy_s(path, options.format == WorkflowExportFormat::Svg
        ? L"Workflow.svg" : L"Workflow.png");
    const wchar_t pngFilter[] = L"PNG (*.png)\0*.png\0\0";
    const wchar_t svgFilter[] = L"SVG (*.svg)\0*.svg\0\0";
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.hwndOwner = window;
    dialog.lpstrTitle = GetString(UIStringKey::ExportWorkflow).data();
    dialog.lpstrFilter = options.format == WorkflowExportFormat::Svg
        ? svgFilter : pngFilter;
    dialog.lpstrFile = path;
    dialog.nMaxFile = static_cast<DWORD>(std::size(path));
    dialog.lpstrDefExt = WorkflowExportExtension(options.format).data();
    dialog.Flags = OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST |
        OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&dialog)) return;
    const std::wstring finalPath = EnsureWorkflowExportExtension(path, options.format);
    const double scale = options.format == WorkflowExportFormat::Png
        ? static_cast<double>(EffectiveWorkflowExportRasterScale(options)) : 1.0;
    const double sceneWidth = options.format == WorkflowExportFormat::Png
        ? static_cast<double>(plan.raster.width) : plan.logicalWidth;
    const double sceneHeight = options.format == WorkflowExportFormat::Png
        ? static_cast<double>(plan.raster.height) : plan.logicalHeight;
    const WorkflowSceneRect canvas{0, 0, sceneWidth, sceneHeight};
    const WorkflowSceneTransform transform{
        {(plan.padding - plan.worldBounds.left) * scale,
            (plan.padding - plan.worldBounds.top) * scale}, {}, scale};
    const WorkflowScene scene = BuildSharedWorkflowScene(canvas, *state.model,
        transform, scale, nullptr, nullptr, nullptr, nullptr,
        WorkflowPresentationTarget::Export, options.showGrid);
    bool succeeded = false;
    if (options.format == WorkflowExportFormat::Png)
    {
        std::vector<std::uint8_t> pixels;
        succeeded = RasterizeWorkflowSceneBgra(plan, options, scene, pixels) &&
            EncodeWorkflowPngBgra(finalPath, plan.raster.width,
                plan.raster.height, pixels.data(), plan.raster.stride);
    }
    else
    {
        std::string document;
        succeeded = BuildWorkflowSvgDocument(plan, options, scene, document) &&
            WriteWorkflowSvgUtf8(finalPath, document);
    }
    MessageBoxW(window, GetString(succeeded
        ? UIStringKey::WorkflowExportSucceeded
        : UIStringKey::WorkflowExportFailed).data(),
        GetString(UIStringKey::ExportWorkflow).data(),
        MB_OK | (succeeded ? MB_ICONINFORMATION : MB_ICONERROR));
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    WindowState* state = State(window);
    switch (message)
    {
    case WM_CREATE:
    {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        state = new WindowState;
        const auto* arguments = reinterpret_cast<const WindowCreateArguments*>(
            create->lpCreateParams);
        state->model = arguments ? arguments->model : g_model.get();
        if (!state->model) { delete state; return -1; }
        if (arguments && arguments->externalHistory)
            state->presentationHistory = arguments->externalHistory;
        else
        {
            state->ownedPresentationHistory =
                std::make_unique<WorkflowPresentationHistory>(*state->model);
            state->presentationHistory = state->ownedPresentationHistory.get();
        }
        state->historyCommand = arguments ? arguments->historyCommand : nullptr;
        state->historyContext = arguments ? arguments->historyContext : nullptr;
        state->navigate = arguments ? arguments->navigate : nullptr;
        state->navigateContext = arguments ? arguments->navigateContext : nullptr;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
        INITCOMMONCONTROLSEX commonControls{sizeof(commonControls),
            ICC_BAR_CLASSES | ICC_STANDARD_CLASSES};
        InitCommonControlsEx(&commonControls);
        const HINSTANCE instance = GetModuleHandleW(nullptr);
        CreateWindowExW(0, L"BUTTON", L"Create Section", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAddSectionId)), instance, nullptr);
        CreateWindowExW(0, L"BUTTON", L"Fit All", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFitAllId)), instance, nullptr);
        CreateWindowExW(0, L"BUTTON", L"Reset View", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kResetViewId)), instance, nullptr);
        CreateWindowExW(0, L"BUTTON", L"Keyboard Shortcuts", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kShortcutsId)), instance, nullptr);
        CreateWindowExW(0, L"BUTTON", L"Export Workflow...", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kExportWorkflowId)), instance, nullptr);
        CreateWindowExW(0, L"BUTTON", L"Navigate", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kNavigateId)), instance, nullptr);
        CreateWindowExW(0, L"BUTTON", L"Run / Evaluate", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRunId)), instance, nullptr);
        CreateWindowExW(0, L"BUTTON", L"Apply as Formal Output", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kApplyFormalId)), instance, nullptr);
        CreateWindowExW(0, L"BUTTON", L"Clear Formal Output", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kClearFormalId)), instance, nullptr);
        HWND rail=CreateWindowExW(0, L"SCROLLBAR", L"",
            WS_CHILD | SBS_VERT, 0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kNodeLibraryScrollId)),
            instance, nullptr);
        SetWindowSubclass(rail,LibraryRail,41310,reinterpret_cast<DWORD_PTR>(state));
        HWND findNode=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|WS_TABSTOP|ES_AUTOHSCROLL|WS_BORDER,
            0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kLibraryFindId)),instance,nullptr);
        SendMessageW(findNode,EM_SETLIMITTEXT,80,0);
        const auto createLabel = [&](int id)
        {
            return CreateWindowExW(0, L"STATIC", L"", WS_CHILD | SS_LEFT,
                0, 0, 0, 0, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
        };
        createLabel(kSectionAppearanceLabelId);
        createLabel(kSectionTitleLabelId);
        CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSectionTitleEditId)),
            instance, nullptr);
        createLabel(kSectionBackgroundLabelId);
        CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSectionBackgroundColorId)),
            instance, nullptr);
        createLabel(kSectionBackgroundOpacityLabelId);
        HWND backgroundOpacity = CreateWindowExW(0, TRACKBAR_CLASSW, L"",
            WS_CHILD | WS_TABSTOP | TBS_HORZ | TBS_NOTICKS,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSectionBackgroundOpacitySliderId)),
            instance, nullptr);
        SendMessageW(backgroundOpacity, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"100",
            WS_CHILD | WS_TABSTOP | ES_NUMBER | ES_CENTER,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSectionBackgroundOpacityEditId)),
            instance, nullptr);
        createLabel(kSectionBorderLabelId);
        CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSectionBorderColorId)),
            instance, nullptr);
        createLabel(kSectionBorderOpacityLabelId);
        HWND borderOpacity = CreateWindowExW(0, TRACKBAR_CLASSW, L"",
            WS_CHILD | WS_TABSTOP | TBS_HORZ | TBS_NOTICKS,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSectionBorderOpacitySliderId)),
            instance, nullptr);
        SendMessageW(borderOpacity, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"100",
            WS_CHILD | WS_TABSTOP | ES_NUMBER | ES_CENTER,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSectionBorderOpacityEditId)),
            instance, nullptr);
        createLabel(kSectionBorderWidthLabelId);
        CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1.0",
            WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSectionBorderWidthEditId)),
            instance, nullptr);
        createLabel(kSectionTitleColorLabelId);
        CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSectionTitleColorId)),
            instance, nullptr);
        createLabel(kConnectionStyleLabelId);
        CreateWindowExW(0, WC_COMBOBOXW, L"",
            WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConnectionStyleComboId)),
            instance, nullptr);
        Layout(window, *state);
        ApplyStrings(window);
        return 0;
    }
    case WM_SIZE:
        if (state) Layout(window, *state);
        InvalidateRect(window, nullptr, FALSE);
        return 0;
    case WM_DPICHANGED:
        if (const RECT* suggested = reinterpret_cast<const RECT*>(lParam))
            SetWindowPos(window, nullptr, suggested->left, suggested->top,
                suggested->right - suggested->left,
                suggested->bottom - suggested->top,
                SWP_NOACTIVATE | SWP_NOZORDER);
        if (state) Layout(window, *state);
        InvalidateRect(window, nullptr, FALSE);
        return 0;
    case WM_GETMINMAXINFO:
        if (auto* info = reinterpret_cast<MINMAXINFO*>(lParam))
        {
            info->ptMinTrackSize.x = Scaled(window, 760);
            info->ptMinTrackSize.y = Scaled(window, 520);
            MONITORINFO monitorInfo{sizeof(monitorInfo)};
            const HMONITOR monitor = MonitorFromWindow(
                window, MONITOR_DEFAULTTONEAREST);
            if (monitor && GetMonitorInfoW(monitor, &monitorInfo))
            {
                const auto maximum = CalculateWorkflowMaximizedBounds(
                    {monitorInfo.rcMonitor.left, monitorInfo.rcMonitor.top,
                        monitorInfo.rcMonitor.right, monitorInfo.rcMonitor.bottom},
                    {monitorInfo.rcWork.left, monitorInfo.rcWork.top,
                        monitorInfo.rcWork.right, monitorInfo.rcWork.bottom});
                info->ptMaxPosition = {maximum.positionX, maximum.positionY};
                info->ptMaxSize = {maximum.width, maximum.height};
            }
        }
        return 0;
    case WM_PAINT:
        if (state) Paint(window, *state);
        else { PAINTSTRUCT paint{}; BeginPaint(window, &paint); EndPaint(window, &paint); }
        return 0;
    case WM_ERASEBKGND: return 1;
    case WM_CTLCOLORSCROLLBAR:
        if(HWND(lParam)==GetDlgItem(window,kNodeLibraryScrollId)){
            SetDCBrushColor(HDC(wParam),WorkspaceUI::Current::Panel);
            SetBkColor(HDC(wParam),WorkspaceUI::Current::Panel);
            return LRESULT(GetStockObject(DC_BRUSH));
        }
        break;
    case WM_CTLCOLORSTATIC:
        SetTextColor(reinterpret_cast<HDC>(wParam), WorkspaceUI::Current::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam), WorkspaceUI::Current::Panel);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam), WorkspaceUI::Current::Panel);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetTextColor(reinterpret_cast<HDC>(wParam), WorkspaceUI::Current::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam), WorkspaceUI::Current::Input);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam), WorkspaceUI::Current::Input);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    case WM_DRAWITEM:
        if (state)
        {
            const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            if(item && item->CtlType==ODT_BUTTON){
                switch(item->CtlID){
                case kAddSectionId:case kFitAllId:case kResetViewId:case kShortcutsId:
                case kExportWorkflowId:case kNavigateId:case kRunId:case kApplyFormalId:case kClearFormalId:{
                    using namespace WorkspaceUI::Current;
                    bool enabled=!(item->itemState&ODS_DISABLED);
                    auto fill=!enabled?Panel:item->itemState&ODS_SELECTED?Pressed:
                        GetPropW(item->hwndItem,L"BasicS.Hover")?Hover:ControlBackground;
                    WorkspaceUI::Native::DrawRoundedSurface(item->hDC,item->rcItem,GetDpiForWindow(window),
                        fill,item->itemState&ODS_FOCUS?Accent:ControlBorder,Panel);
                    wchar_t caption[256]{};
                    GetWindowTextW(item->hwndItem,caption,256);
                    RECT r=item->rcItem;InflateRect(&r,-Scaled(window,4),-2);
                    DrawTextLine(item->hDC,caption,r,enabled?Text:DisabledText,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
                    if(item->itemState&ODS_FOCUS)DrawFocusRect(item->hDC,&r);
                    return TRUE;
                }}
            }
            if (item && (item->CtlID == kSectionBackgroundColorId ||
                item->CtlID == kSectionBorderColorId ||
                item->CtlID == kSectionTitleColorId))
            {
                const auto color = SelectedColorForControl(*state, item->CtlID);
                const HBRUSH background = CreateSolidBrush(
                    WorkspaceUI::Current::ControlBackground);
                FillRect(item->hDC, &item->rcItem, background);
                DeleteObject(background);
                RECT swatch = item->rcItem;
                const int inset = Scaled(window, 4);
                swatch.left += inset;
                swatch.top += inset;
                swatch.right = (std::min)(swatch.right - inset,
                    swatch.left + Scaled(window, 28));
                swatch.bottom -= inset;
                const HBRUSH brush = CreateSolidBrush(
                    RGB(color.red, color.green, color.blue));
                FillRect(item->hDC, &swatch, brush);
                DeleteObject(brush);
                RECT text = item->rcItem;
                text.left = swatch.right + Scaled(window, 7);
                DrawTextLine(item->hDC, ColorCaption(color), text,
                    WorkspaceUI::Current::Text, DT_LEFT | DT_SINGLELINE | DT_VCENTER);
                FrameRect(item->hDC, &item->rcItem,
                    reinterpret_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));
                return TRUE;
            }
        }
        break;
    case WM_HSCROLL:
        if (state && !state->synchronizingPresentationControls)
        {
            const HWND control = reinterpret_cast<HWND>(lParam);
            const int id = control ? GetDlgCtrlID(control) : 0;
            if (id == kSectionBackgroundOpacitySliderId ||
                id == kSectionBorderOpacitySliderId)
            {
                const int value = static_cast<int>(SendMessageW(
                    control, TBM_GETPOS, 0, 0));
                (void)UpdateSelectedSectionStyle(window, *state,
                    [id, value](WorkflowSectionStyle& style)
                    {
                        const double opacity = static_cast<double>(value) / 100.0;
                        if (id == kSectionBackgroundOpacitySliderId)
                            style.backgroundOpacity = opacity;
                        else style.borderOpacity = opacity;
                    });
                return 0;
            }
        }
        break;
    case WM_COMMAND:
        if (!state) break;
        if(LOWORD(wParam)==kLibraryFindId&&HIWORD(wParam)==EN_CHANGE){
            wchar_t query[81]{};
            GetDlgItemTextW(window,kLibraryFindId,query,81);
            if(state->libraryFilter.empty())state->libraryBeforeFilter=state->nodeLibraryLayout.scrollOffset;
            state->libraryFilter=query;
            state->nodeLibraryLayout.scrollOffset=state->libraryFilter.empty()?state->libraryBeforeFilter:0;
            state->nodeLibraryHotId=state->nodeLibraryPressedId=0;
            ApplyNodeLibraryPresentation(window,*state);
            return 0;
        }
        if (const auto category = NodeLibraryCategoryFromControlId(
            LOWORD(wParam)); category && HIWORD(wParam) == BN_CLICKED)
        {
            ToggleNodeLibraryCategory(state->nodeLibraryState, *category);
            state->nodeLibraryAnimationTick = GetTickCount64();
            if(WorkspaceUI::Native::MotionPreference()==Standalone::UIMotion::Preference::Normal)SetTimer(window,kNodeLibraryAnimationTimerId,16,nullptr);
            else (void)AdvanceNodeLibraryTransitions(state->nodeLibraryState,1000);
            ApplyNodeLibraryPresentation(window, *state);
        }
        else if ((LOWORD(wParam) == kSectionBackgroundColorId ||
            LOWORD(wParam) == kSectionBorderColorId ||
            LOWORD(wParam) == kSectionTitleColorId) && HIWORD(wParam) == BN_CLICKED)
            (void)ChooseSectionColor(window, *state, LOWORD(wParam));
        else if (LOWORD(wParam) == kSectionTitleEditId &&
            HIWORD(wParam) == EN_CHANGE)
            (void)CommitPresentationEdit(window, *state, LOWORD(wParam));
        else if ((LOWORD(wParam) == kSectionBackgroundOpacityEditId ||
            LOWORD(wParam) == kSectionBorderOpacityEditId ||
            LOWORD(wParam) == kSectionBorderWidthEditId) &&
            HIWORD(wParam) == EN_KILLFOCUS)
            (void)CommitPresentationEdit(window, *state, LOWORD(wParam));
        else if (LOWORD(wParam) == kConnectionStyleComboId &&
            HIWORD(wParam) == CBN_SELCHANGE &&
            !state->synchronizingPresentationControls && state->selectedConnection)
        {
            const int selection = static_cast<int>(SendDlgItemMessageW(window,
                kConnectionStyleComboId, CB_GETCURSEL, 0, 0));
            const EdgeRouteMode mode = state->model->ConnectionRoute(
                *state->selectedConnection).mode;
            if (ExecutePresentationEdit(*state, "Change connection style", [&] {
                if (!state->model->SetConnectionStyle(*state->selectedConnection,
                    selection == 1 ? WorkflowConnectionStyle::Orthogonal
                        : WorkflowConnectionStyle::Curve)) return false;
                if (mode == EdgeRouteMode::Manual)
                    (void)EnableManualRoute(*state, *state->selectedConnection);
                return true;
            }))
            {
                state->routeHandle.reset();
                InvalidateRect(window, nullptr, FALSE);
            }
        }
        else if (LOWORD(wParam) == kAddDataId)
            CreateAt(*state, WorkflowNodeFactoryKind::Data,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddChartId)
            CreateAt(*state, WorkflowNodeFactoryKind::Chart,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddFunctionId)
            CreateAt(*state, WorkflowNodeFactoryKind::Function,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddStyleId)
            CreateAt(*state, WorkflowNodeFactoryKind::Style,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddAnimationId)
            CreateAt(*state, WorkflowNodeFactoryKind::Animation,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddStatisticalAnalysisId)
            CreateAt(*state, WorkflowNodeFactoryKind::StatisticalAnalysis,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddRelationSamplingId)
            CreateAt(*state, WorkflowNodeFactoryKind::RelationSampling,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddDatasetTransformationId)
            CreateAt(*state, WorkflowNodeFactoryKind::DatasetTransformation,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddDatasetStatisticsId)
            CreateAt(*state, WorkflowNodeFactoryKind::DatasetStatistics,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddMatrixSourceId)
            CreateAt(*state, WorkflowNodeFactoryKind::MatrixSource,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddMatrixOperationId)
            CreateAt(*state, WorkflowNodeFactoryKind::MatrixOperation,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddHeatmapId)
            CreateAt(*state, WorkflowNodeFactoryKind::Heatmap,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddCompositeId)
            CreateAt(*state, WorkflowNodeFactoryKind::Composite,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddTransitionId)
            CreateAt(*state, WorkflowNodeFactoryKind::Transition,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddOutputId)
            CreateAt(*state, WorkflowNodeFactoryKind::Output,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kAddSectionId)
            CreateSectionAt(*state,
                {(state->canvas.left + state->canvas.right) / 2,
                 (state->canvas.top + state->canvas.bottom) / 2});
        else if (LOWORD(wParam) == kFitAllId)
        {
            (void)ExecutePresentationEdit(*state, "Fit all", [&] {
                return state->model->FitAll(state->canvas.right - state->canvas.left,
                    state->canvas.bottom - state->canvas.top); }, false);
            InvalidateRect(window, nullptr, FALSE);
        }
        else if (LOWORD(wParam) == kResetViewId)
        {
            state->model->Viewport().SetView({}, 1.0);
            InvalidateRect(window, &state->canvas, FALSE);
        }
        else if (LOWORD(wParam) == kShortcutsId) ShowShortcutHelp(window);
        else if (LOWORD(wParam) == kExportWorkflowId) ExportWorkflow(window, *state);
        else if (LOWORD(wParam) == kNavigateId)
        {
            if (!ConfigureSelectedAnalyticalNode(window, *state)) Navigate(*state);
        }
        else if (LOWORD(wParam) == 41031){
            StopWatching(window,*state);
            if(state->study)state->study->Cancel();
        }
        else if (LOWORD(wParam) == 41032){
            if(state->watchId)StopWatching(window,*state);
            else{
                auto id=state->model->Session().Current().activeNodeId;
                auto binding=id?state->model->InstanceStore().FindDatasetTransformation(*id):nullptr;
                if(binding&&binding->research.valid()&&SetTimer(window,41318,300,nullptr)){
                    state->watch=binding;
                    state->watchId=id;
                    SetPropW(window,L"StudyWatch",reinterpret_cast<HANDLE>(1));
                }else MessageBoxW(window,GetUILanguage()==UILanguage::TraditionalChinese?
                    L"請先選取已設定的研究運算節點。":L"Select a configured study node first.",L"Basic_S",MB_ICONINFORMATION);
            }
        }
        else if (LOWORD(wParam) == 41030){
            if(auto id=state->model->Session().Current().activeNodeId)QueueStudy(*state,id,true);
            else MessageBeep(MB_ICONWARNING);
        }
        else if (LOWORD(wParam) == 41029) QueueStudy(*state,{});
        else if (LOWORD(wParam) == kRunId) RunSelected(*state);
        else if (LOWORD(wParam) == kApplyFormalId && state->navigate)
        {
            state->navigate(WorkflowWindowEvent::ApplyFormalOutput,
                state->model->Session().Current(), state->model->InstanceStore(),
                state->model->Runtime(), nullptr, "", state->navigateContext);
            InvalidateRect(window, nullptr, FALSE);
        }
        else if (LOWORD(wParam) == kClearFormalId && state->navigate)
        {
            state->navigate(WorkflowWindowEvent::ClearFormalOutput,
                state->model->Session().Current(), state->model->InstanceStore(),
                state->model->Runtime(), nullptr, "", state->navigateContext);
            InvalidateRect(window, nullptr, FALSE);
        }
        return 0;
    case WM_VSCROLL:
        if (state && reinterpret_cast<HWND>(lParam) ==
            GetDlgItem(window, kNodeLibraryScrollId))
        {
            int requested = state->nodeLibraryLayout.scrollOffset;
            const int line = Scaled(window, 30);
            const int page = (std::max)(state->nodeLibraryLayout.viewportHeight -
                line, line);
            switch (LOWORD(wParam))
            {
            case SB_LINEUP: requested -= line; break;
            case SB_LINEDOWN: requested += line; break;
            case SB_PAGEUP: requested -= page; break;
            case SB_PAGEDOWN: requested += page; break;
            case SB_TOP: requested = 0; break;
            case SB_BOTTOM: requested = state->nodeLibraryLayout.maximumScroll; break;
            case SB_THUMBPOSITION:
            case SB_THUMBTRACK:
            {
                SCROLLINFO info{sizeof(info), SIF_TRACKPOS};
                GetScrollInfo(reinterpret_cast<HWND>(lParam), SB_CTL, &info);
                requested = info.nTrackPos;
                break;
            }
            default: return 0;
            }
            state->nodeLibraryLayout.scrollOffset = (std::clamp)(requested,
                0, state->nodeLibraryLayout.maximumScroll);
            ApplyNodeLibraryPresentation(window, *state);
            return 0;
        }
        break;
    case WM_SHOWWINDOW:
        if(!wParam&&state){
            KillTimer(window,kNodeLibraryAnimationTimerId);
            KillTimer(window,41312);
            state->tabIndicatorLeft.Cancel(true);
            state->tabIndicatorRight.Cancel(true);
            (void)AdvanceNodeLibraryTransitions(state->nodeLibraryState,1000);
        }
        break;
    case WM_TIMER:
        if(state&&wParam==41318&&state->watchId){
            auto id=*state->watchId;
            auto& model=*state->model;
            auto status=model.Runtime().Status(id);
            if(!IsWindowVisible(window)||!status||model.Session().Current().activeNodeId!=id||
               state->watch.expired()||state->watch.lock()!=model.InstanceStore().FindDatasetTransformation(id))
                StopWatching(window,*state);
            else if(!state->study&&status->state==NodeExecutionState::Dirty)
                QueueStudy(*state,id,false,true);
            return 0;
        }
        if(state&&wParam==studyTimer){UpdateStudy(window,*state);return 0;}
        if(state&&wParam==41312) {
            if(WorkspaceUI::Native::MotionPreference()!=Standalone::UIMotion::Preference::Normal){state->tabIndicatorLeft.Cancel(true);state->tabIndicatorRight.Cancel(true);}
            const double now=Standalone::UIMotion::NowMilliseconds();
            (void)state->tabIndicatorLeft.Sample(now);(void)state->tabIndicatorRight.Sample(now);
            InvalidateRect(window,&state->tabBar,FALSE);
            if(!state->tabIndicatorLeft.Active()&&!state->tabIndicatorRight.Active())KillTimer(window,41312);
            return 0;
        }
        if (state && wParam == kNodeLibraryAnimationTimerId)
        {
            const ULONGLONG now = GetTickCount64();
            const int elapsed = static_cast<int>((std::min<ULONGLONG>)(
                now - state->nodeLibraryAnimationTick, 50));
            state->nodeLibraryAnimationTick = now;
            const bool active = AdvanceNodeLibraryTransitions(
                state->nodeLibraryState, WorkspaceUI::Native::MotionPreference()==Standalone::UIMotion::Preference::Normal?elapsed:1000);
            ApplyNodeLibraryPresentation(window, *state);
            if (!active) KillTimer(window, kNodeLibraryAnimationTimerId);
            return 0;
        }
        break;
    case WM_LBUTTONDOWN:
        if (!state) break;
        {
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            if (Contains(state->tabBar, point))
            {
                for (const auto& region : state->tabHitRegions)
                {
                    if (!Contains(region.bounds, point)) continue;
                    if (region.closeBounds.right > region.closeBounds.left &&
                        Contains(region.closeBounds, point))
                        CloseWorkspaceTab(window, *state, region.id);
                    else ActivateWorkspaceTab(window, *state, region.id);
                    return 0;
                }
                return 0;
            }
            if (const auto hit = HitNodeLibraryRow(*state, point))
            {
                state->nodeLibraryPressedId = hit->id;
                state->nodeLibraryHotId = hit->id;
                SetCapture(window);
                InvalidateRect(window, &state->nodeLibraryViewport, FALSE);
                return 0;
            }
            if (!Contains(state->canvas, point)) break;
            SetFocus(window);
            if (const auto handle = HitSelectedRouteHandle(*state, point))
            {
                (void)state->presentationHistory->Begin("Edit connection route");
                state->drag = DragMode::RouteHandle;
                state->routeHandle = *handle;
                SetCapture(window);
                return 0;
            }
            if (const auto port = HitPort(*state, point))
            {
                const bool dragStarted = state->model->BeginConnectionDrag(
                    port->nodeId, port->portId);
                if (dragStarted)
                {
                    const bool historyStarted =
                        state->presentationHistory->Begin("Connect nodes");
                    if (!historyStarted)
                    {
                        state->model->CancelConnectionDrag();
                        return 0;
                    }
                    state->drag = DragMode::Connection;
                    state->connectionOrigin = std::pair{port->nodeId, port->portId};
                    state->connectionCursor = point;
                    SetCapture(window);
                }
                return 0;
            }
            if ((GetKeyState(VK_SPACE) & 0x8000) != 0)
            {
                state->drag = DragMode::Pan;
                state->spacePan = true;
                state->lastMouse = point;
                SetCapture(window);
                return 0;
            }
            const int resizeRadius = Scaled(window, 7);
            for (const auto& nodeId : state->selectedNodes)
            {
                const auto found = state->model->Presentations().find(nodeId);
                if (found == state->model->Presentations().end()) continue;
                const ResizeEdge edge = HitResizeHandle(
                    NodeRect(*state, found->second), point, resizeRadius);
                if (edge == ResizeEdge::None) continue;
                (void)state->presentationHistory->Begin("Resize node");
                state->drag = DragMode::ResizeNode;
                state->resizeNode = nodeId;
                state->resizeEdge = edge;
                state->lastMouse = point;
                SetCapture(window);
                return 0;
            }
            if (state->selectedSection)
            {
                const auto found = state->model->Sections().find(*state->selectedSection);
                if (found != state->model->Sections().end())
                {
                    const ResizeEdge edge = HitResizeHandle(
                        SectionRect(*state, found->second), point, resizeRadius);
                    if (edge != ResizeEdge::None)
                    {
                        (void)state->presentationHistory->Begin("Resize section");
                        state->drag = DragMode::ResizeSection;
                        state->resizeSection = found->first;
                        state->resizeEdge = edge;
                        state->lastMouse = point;
                        SetCapture(window);
                        return 0;
                    }
                }
            }
            if (const auto node = HitNode(*state, point))
            {
                if ((wParam & MK_CONTROL) != 0) ToggleSelection(*state, *node);
                else if ((wParam & MK_SHIFT) != 0) AddSelection(*state, *node);
                else if (!state->selectedNodes.contains(*node)) SelectOnly(*state, *node);
                (void)state->presentationHistory->Begin("Move nodes");
                state->drag = DragMode::Node;
                state->dragNode = node;
                state->lastMouse = point;
                SetCapture(window);
                InvalidateRect(window, nullptr, FALSE);
                return 0;
            }
            if (const auto connection = HitConnection(*state, point))
            {
                SelectConnectionOnly(*state, *connection);
                InvalidateRect(window, nullptr, FALSE);
                return 0;
            }
            if (const auto section = HitSection(*state, point))
            {
                if ((wParam & MK_CONTROL) != 0)
                    ToggleSectionSelection(*state, *section);
                else if (!state->selectedSections.contains(*section))
                    SelectSectionOnly(*state, *section);
                (void)state->presentationHistory->Begin("Move section");
                state->drag = DragMode::Section;
                state->dragSection = section;
                state->lastMouse = point;
                SetCapture(window);
                InvalidateRect(window, nullptr, FALSE);
                return 0;
            }
            ClearSelection(*state);
            state->drag = DragMode::Marquee;
            state->marqueeStart = point;
            state->marqueeCurrent = point;
            state->marqueeActive = false;
            SetCapture(window);
            InvalidateRect(window, &state->canvas, FALSE);
            return 0;
        }
        break;
    case WM_LBUTTONDBLCLK:
        if (state && state->workspaceTabs.IsWorkflowActive())
        {
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            if (Contains(state->canvas, point))
                if (const auto node = HitNode(*state, point))
                {
                    SelectOnly(*state, *node);
                    Navigate(*state);
                    return 0;
                }
        }
        break;
    case WM_MBUTTONDOWN:
        if (state)
        {
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            if (!Workflow::WorkspaceUI::CanvasOwnsMiddleGesture(
                state->workspaceTabs.IsWorkflowActive(),
                Contains(state->canvas, point))) return 0;
            state->drag = DragMode::Pan;
            state->lastMouse = point;
            SetCapture(window);
            return 0;
        }
        return 0;
    case WM_MOUSEMOVE:
        if (!state) break;
        {
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            if (state->drag == DragMode::Node && state->dragNode)
            {
                const double zoom = state->model->Viewport().Zoom();
                const WorkflowPoint delta{(point.x - state->lastMouse.x) / zoom,
                    (point.y - state->lastMouse.y) / zoom};
                for (const auto& nodeId : state->selectedNodes)
                    (void)state->model->MoveNode(nodeId, delta);
                state->lastMouse = point;
                InvalidateRect(window, nullptr, FALSE);
            }
            else if (state->drag == DragMode::ResizeNode && state->resizeNode)
            {
                const auto found = state->model->Presentations().find(*state->resizeNode);
                if (found != state->model->Presentations().end())
                {
                    const double zoom = state->model->Viewport().Zoom();
                    double width = found->second.width;
                    double height = found->second.height;
                    if (state->resizeEdge == ResizeEdge::Right ||
                        state->resizeEdge == ResizeEdge::Corner)
                        width += (point.x - state->lastMouse.x) / zoom;
                    if (state->resizeEdge == ResizeEdge::Bottom ||
                        state->resizeEdge == ResizeEdge::Corner)
                        height += (point.y - state->lastMouse.y) / zoom;
                    (void)state->model->ResizeNode(*state->resizeNode, width, height);
                }
                state->lastMouse = point;
                InvalidateRect(window, nullptr, FALSE);
            }
            else if (state->drag == DragMode::Section && state->dragSection)
            {
                const double zoom = state->model->Viewport().Zoom();
                (void)state->model->MoveSection(*state->dragSection,
                    {(point.x - state->lastMouse.x) / zoom,
                     (point.y - state->lastMouse.y) / zoom});
                state->lastMouse = point;
                InvalidateRect(window, nullptr, FALSE);
            }
            else if (state->drag == DragMode::ResizeSection && state->resizeSection)
            {
                const auto found = state->model->Sections().find(*state->resizeSection);
                if (found != state->model->Sections().end())
                {
                    const double zoom = state->model->Viewport().Zoom();
                    double width = found->second.width;
                    double height = found->second.height;
                    if (state->resizeEdge == ResizeEdge::Right ||
                        state->resizeEdge == ResizeEdge::Corner)
                        width += (point.x - state->lastMouse.x) / zoom;
                    if (state->resizeEdge == ResizeEdge::Bottom ||
                        state->resizeEdge == ResizeEdge::Corner)
                        height += (point.y - state->lastMouse.y) / zoom;
                    (void)state->model->ResizeSection(*state->resizeSection, width, height);
                }
                state->lastMouse = point;
                InvalidateRect(window, nullptr, FALSE);
            }
            else if (state->drag == DragMode::RouteHandle &&
                state->selectedConnection && state->routeHandle)
            {
                auto route = state->model->ConnectionRoute(*state->selectedConnection);
                const WorkflowPoint world = state->model->Viewport().ScreenToWorld(
                    CanvasPoint(*state, point));
                bool changed = false;
                if (state->routeHandle->kind ==
                    WorkflowConnectionPresentation::HandleKind::OrthogonalSegment)
                {
                    const auto* connection = state->model->Runtime().Graph().FindConnection(
                        *state->selectedConnection);
                    if (connection)
                    {
                        const auto presentation = ResolveWorkflowConnectionPresentation(
                            *state->model, *connection, EditorTransform(*state));
                        const std::size_t index = state->routeHandle->index;
                        if (index + 1 < presentation.route.pointCount)
                        {
                            const auto a = presentation.route.points[index];
                            const auto b = presentation.route.points[index + 1];
                            changed = MoveOrthogonalManualSegment(route, index,
                                std::abs(a.y - b.y) <= std::abs(a.x - b.x)
                                    ? world.y : world.x);
                        }
                    }
                }
                else changed = MoveCurveManualHandle(route, state->routeHandle->kind,
                    state->routeHandle->index, world);
                if (changed)
                {
                    (void)state->model->SetConnectionRoutePresentation(
                        *state->selectedConnection, std::move(route));
                    InvalidateRect(window, &state->canvas, FALSE);
                }
            }
            else if (state->drag == DragMode::Pan)
            {
                state->model->Viewport().PanBy({
                    static_cast<double>(point.x - state->lastMouse.x),
                    static_cast<double>(point.y - state->lastMouse.y)});
                state->lastMouse = point;
                InvalidateRect(window, nullptr, FALSE);
            }
            else if (state->drag == DragMode::Marquee)
            {
                state->marqueeCurrent = point;
                state->marqueeActive = std::abs(point.x - state->marqueeStart.x) >= 4 ||
                    std::abs(point.y - state->marqueeStart.y) >= 4;
                InvalidateRect(window, &state->canvas, FALSE);
            }
            else if (state->drag == DragMode::Connection)
            {
                state->connectionCursor = point;
                InvalidateRect(window, &state->canvas, FALSE);
            }
            else
            {
                const auto hit = HitNodeLibraryRow(*state, point);
                const int hot = hit ? hit->id : 0;
                if (hot != state->nodeLibraryHotId)
                {
                    state->nodeLibraryHotId = hot;
                    InvalidateRect(window, &state->nodeLibraryViewport, FALSE);
                }
                if (!state->nodeLibraryTrackingLeave)
                {
                    TRACKMOUSEEVENT tracking{sizeof(tracking), TME_LEAVE,
                        window, 0};
                    state->nodeLibraryTrackingLeave =
                        TrackMouseEvent(&tracking) != FALSE;
                }
            }
        }
        return 0;
    case WM_MOUSELEAVE:
        if (state)
        {
            state->nodeLibraryTrackingLeave = false;
            if (state->nodeLibraryHotId != 0)
            {
                state->nodeLibraryHotId = 0;
                InvalidateRect(window, &state->nodeLibraryViewport, FALSE);
            }
        }
        return 0;
    case WM_LBUTTONUP:
        // Capture can deliver the button-up at a newer coordinate than the
        // last coalesced WM_MOUSEMOVE.  Materialize that final coordinate
        // before committing history so the authoritative geometry and the
        // last presented drag frame cannot diverge.
        if (state && state->nodeLibraryPressedId != 0)
        {
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            const int pressed = std::exchange(state->nodeLibraryPressedId, 0);
            if (GetCapture() == window) ReleaseCapture();
            const auto hit = HitNodeLibraryRow(*state, point);
            InvalidateRect(window, &state->nodeLibraryViewport, FALSE);
            if (hit && hit->id == pressed)
                SendMessageW(window, WM_COMMAND,
                    MAKEWPARAM(static_cast<WORD>(pressed), BN_CLICKED), 0);
            return 0;
        }
        if (state && state->drag != DragMode::None)
            SendMessageW(window, WM_MOUSEMOVE, MK_LBUTTON, lParam);
        if (state && state->drag == DragMode::Connection)
        {
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            if (const auto port = HitPort(*state, point))
            {
                const auto upstream=BuildExecutionPlan(state->model->Runtime().Graph(),
                    state->connectionOrigin ? std::optional<NodeId>{state->connectionOrigin->first} : std::nullopt);
                const bool cycle=state->connectionOrigin&&std::find(upstream.order.begin(),upstream.order.end(),
                    port->nodeId)!=upstream.order.end();
                const auto config=state->model->InstanceStore().FindDatasetTransformation(port->nodeId);
                const bool extra=config&&config->research.valid()&&port->portId==kDatasetTransformSecondaryInputPortId;
                if(cycle||extra){
                    state->model->CancelConnectionDrag();
                    state->presentationHistory->Cancel();
                    state->connectionOrigin.reset();
                    state->drag=DragMode::None;
                    if(GetCapture()==window)ReleaseCapture();
                    InvalidateRect(window,nullptr,FALSE);
                    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
                    MessageBoxW(window,cycle?(zh?L"這條連線會形成循環，請改接上游來源。":L"This connection would form a cycle. Choose an upstream source."):
                        (zh?L"此操作只接受一個資料集，請先合併資料。":L"Pair operations accept one dataset. Join the sources first."),
                        GetString(UIStringKey::Workflow).data(),MB_OK|MB_ICONINFORMATION);
                    return 0;
                }
                const auto result = state->model->CompleteConnectionDrag(
                    port->nodeId, port->portId);
                if (result.IsValid())
                {
                    const bool committed = state->presentationHistory->Commit();
                    if (committed)
                        NotifyStructuralMutation(*state);
                    else state->presentationHistory->Cancel();
                }
                else
                    state->presentationHistory->Cancel();
            }
            else
            {
                state->model->CancelConnectionDrag();
                state->presentationHistory->Cancel();
            }
            state->connectionOrigin.reset();
            state->drag = DragMode::None;
            if (GetCapture() == window) ReleaseCapture();
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        if (state && state->drag == DragMode::Node)
        {
            const bool changed = state->presentationHistory->Commit();
            if (changed && state->navigate)
                state->navigate(WorkflowWindowEvent::PersistentPresentationChanged,
                    state->model->Session().Current(), state->model->InstanceStore(),
                    state->model->Runtime(), nullptr, "", state->navigateContext);
            state->dragNode.reset();
            state->drag = DragMode::None;
            if (GetCapture() == window) ReleaseCapture();
            return 0;
        }
        if (state && (state->drag == DragMode::ResizeNode ||
            state->drag == DragMode::Section || state->drag == DragMode::ResizeSection ||
            state->drag == DragMode::RouteHandle))
        {
            const bool changed = state->presentationHistory->Commit();
            if (changed && state->navigate)
                state->navigate(WorkflowWindowEvent::PersistentPresentationChanged,
                    state->model->Session().Current(), state->model->InstanceStore(),
                    state->model->Runtime(), nullptr, "", state->navigateContext);
            state->resizeNode.reset();
            state->dragSection.reset();
            state->resizeSection.reset();
            state->resizeEdge = ResizeEdge::None;
            state->drag = DragMode::None;
            if (GetCapture() == window) ReleaseCapture();
            return 0;
        }
        if (state && state->drag == DragMode::Pan)
        {
            // Viewport panning is navigation, not a canonical document edit.
            state->drag = DragMode::None;
            state->spacePan = false;
            if (GetCapture() == window) ReleaseCapture();
            return 0;
        }
        if (state && state->drag == DragMode::Marquee)
        {
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            state->marqueeCurrent = point;
            if (state->marqueeActive)
                ApplyMarqueeSelection(*state,
                    (GetKeyState(VK_CONTROL) & 0x8000) != 0 ||
                    (GetKeyState(VK_SHIFT) & 0x8000) != 0);
            state->marqueeActive = false;
            state->drag = DragMode::None;
            if (GetCapture() == window) ReleaseCapture();
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_MBUTTONUP:
        if (state && state->drag == DragMode::Pan)
        {
            // Viewport panning is navigation, not a canonical document edit.
            state->drag = DragMode::None;
            state->spacePan = false;
            if (GetCapture() == window) ReleaseCapture();
            return 0;
        }
        break;
    case WM_KEYDOWN:
        if (!state) break;
        if (wParam == VK_ESCAPE && !IsTextInputFocus(window))
        {
            if (state->drag != DragMode::None)
            {
                SendMessageW(window, WM_CANCELMODE, 0, 0);
                if (GetCapture() == window) ReleaseCapture();
                InvalidateRect(window, &state->canvas, FALSE);
            }
            else ClearSelection(*state);
            return 0;
        }
        {
            const auto shortcut = ResolveWorkflowShortcut(
                (GetKeyState(VK_CONTROL) & 0x8000) != 0,
                (GetKeyState(VK_SHIFT) & 0x8000) != 0,
                static_cast<std::uint32_t>(wParam), IsTextInputFocus(window));
            if (ExecuteWorkflowShortcut(window, *state, shortcut))
                return 0;
        }
        if (!IsTextInputFocus(window) &&
            (GetKeyState(VK_CONTROL) & 0x8000) != 0)
        {
            if (wParam == 'A')
            {
                SelectAllNodes(*state);
                InvalidateRect(window, &state->canvas, FALSE);
                return 0;
            }
            if (wParam == 'C')
            {
                state->clipboard.assign(state->selectedNodes.begin(),
                    state->selectedNodes.end());
                state->pasteCount = 0;
                return 0;
            }
            if (wParam == 'V')
            {
                PasteClipboard(*state);
                return 0;
            }
            if (wParam == 'D')
            {
                state->clipboard.assign(state->selectedNodes.begin(),
                    state->selectedNodes.end());
                state->pasteCount = 0;
                PasteClipboard(*state);
                return 0;
            }
        }
        if (wParam == VK_DELETE || wParam == VK_BACK)
        {
            if (state->selectedConnection)
            {
                const ConnectionId connection = *state->selectedConnection;
                if (state->routeHandle && state->routeHandle->kind ==
                    WorkflowConnectionPresentation::HandleKind::CurveAnchor)
                {
                    auto route = state->model->ConnectionRoute(connection);
                    if (RemoveCurveManualAnchor(route, state->routeHandle->index))
                        (void)ExecutePresentationEdit(*state,
                            "Remove connection control point", [&] {
                                return state->model->SetConnectionRoutePresentation(
                                    connection, std::move(route)); });
                    state->routeHandle.reset();
                    InvalidateRect(window, nullptr, FALSE);
                    return 0;
                }
                const bool changed = state->presentationHistory &&
                    state->presentationHistory->Execute("Disconnect nodes", [&]
                    { return state->model->Disconnect(connection); });
                if (changed) NotifyStructuralMutation(*state);
                state->selectedConnection.reset();
                state->routeHandle.reset();
                RefreshPresentationControls(window, *state);
                InvalidateRect(window, nullptr, FALSE);
                return 0;
            }
            if (state->selectedSection)
            {
                const WorkflowSectionId sectionId = *state->selectedSection;
                (void)ExecutePresentationEdit(*state, "Delete section", [&] {
                    return state->model->DeleteSection(sectionId); });
                state->selectedSection.reset();
                RefreshPresentationControls(window, *state);
                InvalidateRect(window, nullptr, FALSE);
                return 0;
            }
            (void)DeleteSelectedNodes(window, *state);
            return 0;
        }
        if (wParam == 'W' || wParam == 'A' || wParam == 'S' || wParam == 'D')
        {
            constexpr double step = 32.0;
            WorkflowPoint delta{};
            if (wParam == 'W') delta.y = step;
            if (wParam == 'A') delta.x = step;
            if (wParam == 'S') delta.y = -step;
            if (wParam == 'D') delta.x = -step;
            (void)ExecutePresentationEdit(*state, "Pan viewport", [&] {
                state->model->Viewport().PanBy(delta); return true; }, false);
            InvalidateRect(window, &state->canvas, FALSE);
            return 0;
        }
        break;
    case kHostedShortcutMessage:
        if (state)
            (void)ExecuteWorkflowShortcut(window, *state,
                static_cast<WorkflowShortcutCommand>(wParam));
        return 0;
    case WM_MOUSEWHEEL:
        if (state)
        {
            POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ScreenToClient(window, &point);
            if (Contains(state->nodeLibraryViewport, point) &&
                state->nodeLibraryLayout.maximumScroll > 0)
            {
                const int steps = GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
                state->nodeLibraryLayout.scrollOffset = (std::clamp)(
                    state->nodeLibraryLayout.scrollOffset -
                        steps * Scaled(window, 60),
                    0, state->nodeLibraryLayout.maximumScroll);
                ApplyNodeLibraryPresentation(window, *state);
            }
            else if (Contains(state->canvas, point))
            {
                (void)ExecutePresentationEdit(*state, "Zoom viewport", [&] {
                    return state->model->Viewport().ZoomAt(CanvasPoint(*state, point),
                        GET_WHEEL_DELTA_WPARAM(wParam) > 0 ? 1.1 : 1.0 / 1.1); },
                    false);
                InvalidateRect(window, &state->canvas, FALSE);
            }
            return 0;
        }
        break;
    case WM_RBUTTONUP:
        if (state)
        {
            POINT client{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            if (!Contains(state->canvas, client)) return 0;
            POINT screen = client;
            ClientToScreen(window, &screen);
            if (const auto node = HitNode(*state, client)) NodeMenu(window, *state, *node, screen);
            else if (const auto connection = HitConnection(*state, client))
            {
                SelectConnectionOnly(*state, *connection);
                HMENU menu = CreatePopupMenu();
                const EdgeRoutePresentation route =
                    state->model->ConnectionRoute(*connection);
                AppendMenuW(menu, MF_STRING |
                    (route.mode == EdgeRouteMode::Auto ? MF_CHECKED : 0),
                    kEdgeAutoRouteId, GetString(UIStringKey::EdgeAutoRoute).data());
                AppendMenuW(menu, MF_STRING |
                    (route.mode == EdgeRouteMode::Manual ? MF_CHECKED : 0),
                    kEdgeManualRouteId, GetString(UIStringKey::EdgeManualRoute).data());
                AppendMenuW(menu, MF_STRING, kEdgeResetRouteId,
                    GetString(UIStringKey::EdgeResetAuto).data());
                if (state->model->ConnectionStyle(*connection) ==
                    WorkflowConnectionStyle::Curve && route.mode == EdgeRouteMode::Manual)
                {
                    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
                    AppendMenuW(menu, MF_STRING, kEdgeAddControlPointId,
                        GetString(UIStringKey::AddControlPoint).data());
                    if (state->routeHandle && state->routeHandle->kind ==
                        WorkflowConnectionPresentation::HandleKind::CurveAnchor)
                        AppendMenuW(menu, MF_STRING, kEdgeRemoveControlPointId,
                            GetString(UIStringKey::RemoveControlPoint).data());
                }
                AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(menu, MF_STRING, kDisconnectAllId,
                    GetString(UIStringKey::Disconnect).data());
                const int command = Workflow::WorkspaceUI::Native::TrackMenu(menu,
                    TPM_RETURNCMD | TPM_RIGHTBUTTON,
                    screen.x, screen.y, 0, window, nullptr);
                if (command == kEdgeAutoRouteId || command == kEdgeResetRouteId)
                {
                    (void)ExecutePresentationEdit(*state, "Reset connection route", [&] {
                        return state->model->ResetConnectionRoute(*connection); });
                    state->routeHandle.reset();
                }
                else if (command == kEdgeManualRouteId)
                    (void)ExecutePresentationEdit(*state, "Enable manual route", [&] {
                        return EnableManualRoute(*state, *connection); });
                else if (command == kEdgeAddControlPointId)
                {
                    auto routeState = state->model->ConnectionRoute(*connection);
                    const auto* semantic = state->model->Runtime().Graph().FindConnection(
                        *connection);
                    if (semantic)
                    {
                        const auto resolved = ResolveWorkflowConnectionPresentation(
                            *state->model, *semantic, WorkflowSceneTransform{});
                        if (!resolved.curveSegments.empty() &&
                            InsertCurveManualAnchor(routeState,
                                resolved.curveSegments.front().points[0],
                                resolved.curveSegments.back().points[3],
                                state->model->Viewport().ScreenToWorld(
                                    CanvasPoint(*state, client))))
                            (void)ExecutePresentationEdit(*state,
                                "Add connection control point", [&] {
                                    return state->model->SetConnectionRoutePresentation(
                                        *connection, std::move(routeState)); });
                    }
                    state->routeHandle.reset();
                }
                else if (command == kEdgeRemoveControlPointId && state->routeHandle)
                {
                    auto routeState = state->model->ConnectionRoute(*connection);
                    if (RemoveCurveManualAnchor(routeState, state->routeHandle->index))
                        (void)ExecutePresentationEdit(*state,
                            "Remove connection control point", [&] {
                                return state->model->SetConnectionRoutePresentation(
                                    *connection, std::move(routeState)); });
                    state->routeHandle.reset();
                }
                else if (command == kDisconnectAllId)
                {
                    const bool changed = state->presentationHistory &&
                        state->presentationHistory->Execute("Disconnect nodes", [&]
                        { return state->model->Disconnect(*connection); });
                    state->selectedConnection.reset();
                    state->routeHandle.reset();
                    RefreshPresentationControls(window, *state);
                    if (changed) NotifyStructuralMutation(*state);
                }
                DestroyMenu(menu);
                InvalidateRect(window, nullptr, FALSE);
            }
            else if (const auto section = HitSection(*state, client))
                SectionMenu(window, *state, *section, screen);
            else EmptyMenu(window, *state, client, screen);
            return 0;
        }
        break;
    case kFinishRenameMessage:
        if (state && reinterpret_cast<HWND>(lParam) == state->renameEdit)
            FinishRename(window, *state, wParam != 0);
        return 0;
    case WM_CAPTURECHANGED:
    case WM_CANCELMODE:
        if (state)
        {
            if (state->drag == DragMode::Connection)
            {
                state->model->CancelConnectionDrag();
                state->presentationHistory->Cancel();
            }
            else if (state->drag != DragMode::None)
                state->presentationHistory->Cancel();
            state->drag = DragMode::None;
            state->dragNode.reset();
            state->resizeNode.reset();
            state->dragSection.reset();
            state->resizeSection.reset();
            state->resizeEdge = ResizeEdge::None;
            state->spacePan = false;
            state->marqueeActive = false;
            state->connectionOrigin.reset();
            state->routeHandle.reset();
        }
        return 0;
    case WM_CLOSE:
        if (GetWindowLongPtrW(window,GWL_STYLE) & WS_CHILD) {
            PostMessageW(GetParent(window), WM_COMMAND, GetDlgCtrlID(window), LPARAM(window));
            return 0;
        }
        ShowWindow(window, SW_HIDE);
        return 0;
    case WM_NCDESTROY:
        if(state)StopWatching(window,*state);
        if(state&&state->study)state->study->Cancel();
        KillTimer(window,studyTimer);
        if (state)
        {
#if defined(_DEBUG)
            if (!state->nodeLibraryDiagnostics.empty())
            {
                wchar_t directory[MAX_PATH]{};
                if (GetTempPathW(MAX_PATH, directory) != 0)
                {
                    const std::filesystem::path path =
                        std::filesystem::path(directory) /
                        L"BasicS_WorkflowLayout.log";
                    std::ofstream log(path, std::ios::out | std::ios::trunc);
                    for (const auto& line : state->nodeLibraryDiagnostics)
                        log << line << '\n';
                }
            }
#endif
            KillTimer(window, kNodeLibraryAnimationTimerId);KillTimer(window,41312);
            if (state->renameEdit) DestroyWindow(state->renameEdit);
            delete state;
            SetWindowLongPtrW(window, GWLP_USERDATA, 0);
        }
        if (g_window == window) g_window = nullptr;
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
}

void ShowWorkflowWindow(HWND owner, WorkflowNavigateCallback callback,
    void* callbackContext)
{
    if (!g_model) g_model = std::make_unique<WorkflowCanvasModel>(
        WorkflowId{"workflow.session"});
    ShowWorkflowWindow(owner, *g_model, callback, callbackContext);
}

HWND ShowWorkflowWindow(HWND owner, Workflow::WorkflowCanvasModel& model,
    WorkflowNavigateCallback callback, void* callbackContext,
    Workflow::WorkflowPresentationHistory* externalHistory,
    WorkflowHistoryCommandCallback historyCommand, void* historyContext, UINT dockCloseCommand)
{
    if (!g_window)
    {
        WNDCLASSW windowClass{};
        windowClass.style = CS_DBLCLKS;
        windowClass.lpfnWndProc = WindowProc;
        windowClass.hInstance = GetModuleHandleW(nullptr);
        windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        windowClass.lpszClassName = kWindowClass;
        RegisterClassW(&windowClass);
        WindowCreateArguments arguments{&model, callback, callbackContext,
            externalHistory, historyCommand, historyContext};
        g_window = CreateWindowExW(dockCloseCommand ? WS_EX_CONTROLPARENT : WS_EX_TOOLWINDOW, kWindowClass,
            GetString(UIStringKey::Workflow).data(),
            (dockCloseCommand ? WS_CHILD : WS_OVERLAPPEDWINDOW) | WS_CLIPCHILDREN,
            dockCloseCommand ? 0 : CW_USEDEFAULT, dockCloseCommand ? 0 : CW_USEDEFAULT, 1040, 680, owner, nullptr,
            GetModuleHandleW(nullptr), &arguments);
    }
    else if (WindowState* state = State(g_window))
    {
        if (state->model != &model) return nullptr;
        state->navigate = callback;
        state->navigateContext = callbackContext;
        if (externalHistory && state->presentationHistory != externalHistory)
            return nullptr;
        state->historyCommand = historyCommand;
        state->historyContext = historyContext;
    }
    if (!g_window) return nullptr;
    ApplyStrings(g_window);
    if (dockCloseCommand) {
        SetWindowLongPtrW(g_window, GWLP_ID, dockCloseCommand);
        return g_window;
    }
    ShowWindow(g_window, SW_SHOW);
    SetForegroundWindow(g_window);
    return g_window;
}

void RefreshWorkflowWindowLocalization()
{
    if (g_window) ApplyStrings(g_window);
}

void CloseWorkflowWindow()
{
    if (g_window) DestroyWindow(g_window);
    g_window = nullptr;
    CloseWorkflowProjectionPage();
    g_model.reset();
}

bool TryGetWorkflowHostedEditorBounds(const Workflow::NodeId& nodeId,
    Workflow::EditorTarget pageKind, HWND& parent, RECT& bounds) noexcept
{
    parent = nullptr;
    bounds = {};
    if (!g_window || !IsWindow(g_window)) return false;
    const WindowState* state = State(g_window);
    const Workflow::WorkflowWorkspaceTab* tab = state
        ? state->workspaceTabs.ActiveTab() : nullptr;
    if (!tab || tab->nodeId != std::optional<Workflow::NodeId>{nodeId} ||
        tab->pageKind != pageKind || state->workspaceTabs.IsWorkflowActive())
        return false;
    parent = g_window;
    bounds = state->workspaceContent;
    return bounds.right > bounds.left && bounds.bottom > bounds.top;
}

bool OpenOrActivateWorkflowWorkspaceTab(const Workflow::NodeId& nodeId,
    Workflow::EditorTarget pageKind) noexcept
{
    if (!g_window || !IsWindow(g_window)) return false;
    WindowState* state = State(g_window);
    if (!state || !state->model) return false;
    const Workflow::WorkflowNode* node =
        state->model->Runtime().Graph().FindNode(nodeId);
    if (!node) return false;
    if (!state->model->Session().SetActiveNode(nodeId).IsSuccess() ||
        !state->model->Session().SetEditorTarget(pageKind).IsSuccess())
        return false;
    const auto tabId = state->workspaceTabs.OpenOrActivate(
        nodeId, pageKind, node->Name());
    ActivateWorkspaceTab(g_window, *state, tabId);
    return true;
}

namespace
{
LRESULT CALLBACK WorkspaceShortcutSubclass(HWND window, UINT message,
    WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    if (message == WM_KEYDOWN && g_window)
    {
        const auto shortcut = ResolveWorkflowShortcut(
            (GetKeyState(VK_CONTROL) & 0x8000) != 0,
            (GetKeyState(VK_SHIFT) & 0x8000) != 0,
            static_cast<std::uint32_t>(wParam), IsTextInputFocus(g_window));
        if (shortcut != WorkflowShortcutCommand::None)
        {
            // Do not synchronously execute an action that can close this
            // hosted HWND while its subclass callback remains on the stack.
            // The posted typed command retains modifier semantics without
            // consulting key state after the key has been released.
            const BOOL posted = PostMessageW(g_window, kHostedShortcutMessage,
                static_cast<WPARAM>(shortcut), 0);
            if (posted)
                return 0;
        }
    }
    return DefSubclassProc(window, message, wParam, lParam);
}
}

void InstallWorkflowHostedShortcutForwarding(HWND hostedRoot)
{
    if (!hostedRoot || !IsWindow(hostedRoot)) return;
    SetWindowSubclass(hostedRoot, WorkspaceShortcutSubclass, 55, 0);
    EnumChildWindows(hostedRoot,
        [](HWND child, LPARAM) -> BOOL
        {
            SetWindowSubclass(child, WorkspaceShortcutSubclass, 55, 0);
            return TRUE;
        }, 0);
}

bool BeginWorkflowHostedMutation(const char* label) noexcept
{
    WindowState* state = g_window && IsWindow(g_window) ? State(g_window) : nullptr;
    return state && state->presentationHistory &&
        state->presentationHistory->Begin(label ? label : "Hosted edit");
}

bool CommitWorkflowHostedMutation() noexcept
{
    WindowState* state = g_window && IsWindow(g_window) ? State(g_window) : nullptr;
    return state && state->presentationHistory &&
        state->presentationHistory->Commit();
}

void CancelWorkflowHostedMutation() noexcept
{
    WindowState* state = g_window && IsWindow(g_window) ? State(g_window) : nullptr;
    if (state && state->presentationHistory)
        state->presentationHistory->Cancel();
}

bool RecordWorkflowHostedMutation(const char* label) noexcept
{
    WindowState* state = g_window && IsWindow(g_window) ? State(g_window) : nullptr;
    return state && state->presentationHistory &&
        state->presentationHistory->RecordObservedMutation(
            label ? label : "Hosted edit");
}

void RouteEmbeddedWorkflowHistory(HWND page,bool redo)
{
    if(page && page==g_window)
        SendMessageW(page,kHostedShortcutMessage,static_cast<WPARAM>(redo?
            Workflow::WorkflowShortcutCommand::Redo:Workflow::WorkflowShortcutCommand::Undo),0);
}
