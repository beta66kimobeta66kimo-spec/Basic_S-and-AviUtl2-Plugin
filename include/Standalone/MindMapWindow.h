#pragma once
#include <windows.h>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
namespace Application { class LiveDocumentController; }
namespace Standalone
{
inline constexpr std::size_t kMindMapToolbarDefinitionCount=25;
void ShowMindMapWindow(HWND owner, Application::LiveDocumentController& document);
bool MindMapIsOpen();
void RelocalizeMindMapWindow();
[[nodiscard]] bool TranslateMindMapMessage(MSG& message);
#ifdef BASICS_MINDMAP_RUNTIME_TESTING
enum class MindMapRuntimeTestCommand
{
    AddRoot,AddChild,AddSibling,ChildRight,Rename,Delete,Collapse,
    ShapeEllipse,LayoutRadial,TableAddRow,SetActiveContainer,
    AddToContainer,RemoveFromContainer,AlignLeft,RouteStraight,RouteOrthogonal,Undo,Redo
    ,Copy,Paste,Duplicate,Group,Ungroup,ToggleGrid,Properties,
    PanTool,ZoomIn,ZoomOut,ResetZoom,PageAdd,PageDuplicate
};
struct MindMapRenderingDiagnostics
{
    std::uint64_t timerCallbacks{},paintCalls{},layoutCalls{};
    std::uint64_t childPositionCalls{},childVisibilityCalls{},eraseCalls{};
    double averageTimerIntervalMs{},p95TimerIntervalMs{},maximumTimerIntervalMs{};
    double averagePaintIntervalMs{},p95PaintIntervalMs{},maximumPaintIntervalMs{};
    double averagePaintDurationMs{},p95PaintDurationMs{},maximumPaintDurationMs{};
};
[[nodiscard]] bool PostMindMapRuntimeTestCommand(MindMapRuntimeTestCommand command);
[[nodiscard]] bool GetMindMapRuntimeTestNodeRect(std::string_view stableId,RECT& rectangle);
[[nodiscard]] std::size_t GetMindMapRuntimeTestSelectionCount();
[[nodiscard]] std::size_t GetMindMapRuntimeTestConnectorSelectionCount();
[[nodiscard]] int GetMindMapRuntimeTestToolbarHeight();
[[nodiscard]] bool SetMindMapRuntimeTestInspectorRouting(int routingIndex);
[[nodiscard]] bool ApplyMindMapRuntimeTestInspector();
[[nodiscard]] int GetMindMapRuntimeTestInspectorMode();
[[nodiscard]] int GetMindMapRuntimeTestInspectorRouting();
[[nodiscard]] bool AreMindMapRuntimeTestInspectorControlsContained();
[[nodiscard]] bool AreMindMapRuntimeTestPageControlsContained();
[[nodiscard]] bool IsMindMapRuntimeTestToolbarOverflowVisible();
[[nodiscard]] std::size_t GetMindMapRuntimeTestHiddenToolbarCount();
[[nodiscard]] bool AreMindMapRuntimeTestToolbarControlsContained();
[[nodiscard]] bool IsMindMapRuntimeTestActivePageTabVisible();
[[nodiscard]] bool HasMindMapRuntimeTestOpaqueChromeTextBackground();
[[nodiscard]] bool HasMindMapRuntimeTestSelectedObjectGlow();
[[nodiscard]] std::size_t GetMindMapRuntimeTestHighlightedParentEdgeCount();
[[nodiscard]] bool GetMindMapRuntimeTestGridVisible();
[[nodiscard]] HWND GetMindMapRuntimeTestContextEditor();
[[nodiscard]] bool SetMindMapRuntimeTestGridVisible(bool visible);
[[nodiscard]] bool SetMindMapRuntimeTestInspectorGlobalScope(bool global);
[[nodiscard]] bool SetMindMapRuntimeTestInspectorNodeWidth(double width);
[[nodiscard]] bool IsMindMapRuntimeTestMotionActive();
[[nodiscard]] double GetMindMapRuntimeTestInspectorReveal();
[[nodiscard]] double GetMindMapRuntimeTestScopeIndicator();
[[nodiscard]] double GetMindMapRuntimeTestSectionReveal(int section);
[[nodiscard]] bool ToggleMindMapRuntimeTestInspectorSection(int section);
[[nodiscard]] bool SampleMindMapRuntimeTestSectionMotion(int section,
    double elapsedMilliseconds);
[[nodiscard]] std::wstring GetMindMapRuntimeTestToolbarText(std::size_t index);
[[nodiscard]] std::wstring GetMindMapRuntimeTestInspectorText(std::size_t index);
[[nodiscard]] std::wstring GetMindMapRuntimeTestInspectorComboText(
    std::size_t index, int item);
[[nodiscard]] bool ClickMindMapRuntimeTestToolbar(MindMapRuntimeTestCommand command);
[[nodiscard]] bool SetMindMapRuntimeTestMotionPreference(int preference);
[[nodiscard]] std::size_t GetMindMapRuntimeTestPageCount();
void ResetMindMapRuntimeTestRenderingDiagnostics();
[[nodiscard]] MindMapRenderingDiagnostics GetMindMapRuntimeTestRenderingDiagnostics();
#endif
}
