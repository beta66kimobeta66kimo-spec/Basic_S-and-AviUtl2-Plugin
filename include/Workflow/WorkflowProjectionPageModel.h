#pragma once

#include "ChartType.h"
#include "BarPresentation.h"
#include "DatasetChartAdapter.h"
#include "VisualProjectionContextResolver.h"
#include "WorkflowEditorContext.h"
#include "WorkflowInstanceState.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace Workflow
{
// Window-session-only visibility state. It deliberately owns no editor,
// Dataset, Chart, or Workflow values, so toggling a section cannot commit or
// discard candidate edits.
class ProjectionSectionVisibility
{
public:
    [[nodiscard]] bool IsCollapsed(int ordinal) const noexcept;
    bool Toggle(int ordinal) noexcept;
    void SetCollapsed(int ordinal, bool collapsed) noexcept;
    [[nodiscard]] const std::vector<int>& CollapsedOrdinals() const noexcept
    { return collapsed_; }
private:
    std::vector<int> collapsed_;
};

struct DatasetTabControlState
{
    bool presentationModeEnabled = false;
    bool tabTypeEnabled = false;
    bool activeViewVisible = false;
    bool dataViewSettingsVisible = false;
    bool transitionEnabled = false;
    bool tabStripVisible = false;
};

constexpr DatasetTabControlState ResolveDatasetTabControlState(
    bool datasetConnected, std::size_t viewCount,
    DataModel::DatasetParallelPresentationMode presentationMode,
    DataModel::DatasetTabType tabType) noexcept
{
    const bool tabbed = datasetConnected && presentationMode ==
        DataModel::DatasetParallelPresentationMode::Tabbed;
    return {
        datasetConnected && viewCount > 1,
        tabbed,
        tabbed && viewCount > 0,
        tabbed && tabType == DataModel::DatasetTabType::DataView,
        tabbed,
        tabbed && viewCount > 0};
}

// This compact page exposes only Zero and Custom. Unsupported persisted
// modes have no selected row and remain unchanged until an explicit choice.
constexpr std::optional<BarPresentation::BaselineMode>
BaselineModeFromProjectionSelection(int selection) noexcept
{
    if (selection == 0) return BarPresentation::BaselineMode::Zero;
    if (selection == 1) return BarPresentation::BaselineMode::Custom;
    return std::nullopt;
}
constexpr int ProjectionSelectionFromBaselineMode(
    BarPresentation::BaselineMode mode) noexcept
{
    if (mode == BarPresentation::BaselineMode::Zero) return 0;
    if (mode == BarPresentation::BaselineMode::Custom) return 1;
    return -1;
}
struct BarBaselinePreviewDraft
{
    int mode = 0;
    double customValue = 0.0;
};

// Presentation-only choices for the Workflow Chart page.  The visible name
// is never used as identity: committing a list selection always resolves
// back to the Dataset's stable column ID.
struct DatasetAdditionalValueChoice
{
    std::size_t sourceColumnIndex = 0;
    std::string columnId;
    std::string displayName;
    bool selected = false;
};

[[nodiscard]] std::vector<DatasetAdditionalValueChoice>
BuildDatasetAdditionalValueChoices(
    std::span<const DataModel::DatasetColumn> columns,
    const DataModel::DatasetChartMapping& mapping);

[[nodiscard]] std::vector<std::string>
ResolveDatasetAdditionalValueSelection(
    std::span<const DatasetAdditionalValueChoice> choices,
    std::span<const std::size_t> selectedChoiceIndices);

// Dedicated typed-draft validation. Baseline Preview edits must not depend on
// unrelated controls on the rest of the Chart page being parseable.
[[nodiscard]] std::optional<BarBaselinePreviewDraft>
BuildBarBaselinePreviewDraft(int mode, double customValue) noexcept;

enum class ProjectionPageStatus
{
    Resolved,
    Missing,
    Ambiguous,
    Cycle,
    InvalidType
};

enum class ProjectionControlGroup : std::uint32_t
{
    None = 0,
    DataValues = 1u << 0,
    ChartType = 1u << 1,
    CanvasSize = 1u << 2,
    CartesianStructure = 1u << 3,
    PolarStructure = 1u << 4,
    BoxPlotStructure = 1u << 5,
    HeatmapStructure = 1u << 6,
    DistributionStructure = 1u << 7,
    PrimaryAppearance = 1u << 8,
    LineAppearance = 1u << 9,
    MarkerAppearance = 1u << 10,
    FillAppearance = 1u << 11,
    AxisAppearance = 1u << 12,
    AnimationCommon = 1u << 13,
    AnimationReveal = 1u << 14,
    AnimationGrow = 1u << 15,
    PreviewProgress = 1u << 16,
    AnalysisMean = 1u << 17,
    AnalysisDeviation = 1u << 18,
    AnalysisRegression = 1u << 19,
    AnalysisOutlier = 1u << 20,
    AxisLabels = 1u << 21,
    BackgroundAppearance = 1u << 22,
    BarAppearance = 1u << 23,
    PolarAppearance = 1u << 24,
    BoxPlotAppearance = 1u << 25,
    HeatmapAppearance = 1u << 26,
    FunctionProperties = 1u << 27,
    AnalysisFitting = 1u << 28
};

constexpr ProjectionControlGroup operator|(ProjectionControlGroup left,
    ProjectionControlGroup right) noexcept
{
    return static_cast<ProjectionControlGroup>(
        static_cast<std::uint32_t>(left) |
        static_cast<std::uint32_t>(right));
}

constexpr bool HasProjectionControlGroup(ProjectionControlGroup value,
    ProjectionControlGroup flag) noexcept
{
    return (static_cast<std::uint32_t>(value) &
        static_cast<std::uint32_t>(flag)) != 0;
}

struct WorkflowProjectionPageModel
{
    NodeId requestedNodeId;
    EditorTarget pageKind = EditorTarget::None;
    ProjectionPageStatus status = ProjectionPageStatus::InvalidType;
    std::optional<NodeId> canonicalVisualOwner;
    std::vector<NodeId> canonicalVisualTargets;
    std::optional<NodeId> relatedDataNode;
    std::optional<NodeId> previousModifierNode;
    ChartType chartType = ChartType::Bar;
    ProjectionControlGroup controls = ProjectionControlGroup::None;

    [[nodiscard]] bool CanMutate() const noexcept
    {
        return status == ProjectionPageStatus::Resolved;
    }
};

struct ProjectionPageLayoutContract
{
    int pageMargin = 0;
    int contentWidth = 0;
    int labelWidth = 0;
    int propertyControlWidth = 0;
    int numericControlWidth = 0;
    int buttonWidth = 0;
};

struct ProjectionResponsiveLayoutContract
{
    enum class Tier
    {
        Narrow,
        Medium,
        Wide
    };

    Tier tier = Tier::Narrow;
    bool wide = false;
    bool previewBesideProperties = false;
    int propertyGroupColumns = 1;
    int columnGap = 0;
    int propertiesWidth = 0;
    int previewWidth = 0;
    int previewHeight = 0;
};

// Pure, DPI-aware width authority shared by every Workflow projection page.
// The content column intentionally stops growing on wide workspaces while all
// controls remain within the available client width at the minimum size.
[[nodiscard]] ProjectionPageLayoutContract CalculateProjectionPageLayout(
    int clientWidth, int dpi = 96) noexcept;

// Pure responsive authority for Chart/Style/Animation workspace pages.
// The breakpoint is expressed in logical pixels so DPI changes do not alter
// the semantic wide/stacked decision for an equivalent workspace size.
[[nodiscard]] ProjectionResponsiveLayoutContract
CalculateProjectionResponsiveLayout(int contentWidth, int dpi = 96) noexcept;

struct ProjectionSpatialRect
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    [[nodiscard]] constexpr bool operator==(
        const ProjectionSpatialRect&) const noexcept = default;
    [[nodiscard]] constexpr int Right() const noexcept { return x + width; }
    [[nodiscard]] constexpr int Bottom() const noexcept { return y + height; }
};

struct ProjectionDamageTransition
{
    ProjectionSpatialRect oldRect;
    ProjectionSpatialRect newRect;
    bool oldVisible = false;
    bool newVisible = false;
};

// Returns local rectangles requiring repaint after one atomic geometry and
// visibility transaction. Unchanged controls produce no damage.
[[nodiscard]] std::vector<ProjectionSpatialRect> BuildProjectionDamageRects(
    std::span<const ProjectionDamageTransition> transitions);

// Builds the complete hosted-page presentation damage for one committed
// layout revision. Child transitions restore vacated/occupied rectangles;
// first layout and client-size changes additionally restore the full client.
[[nodiscard]] std::vector<ProjectionSpatialRect>
BuildHostedProjectionPresentationDamage(
    std::span<const ProjectionDamageTransition> transitions,
    ProjectionSpatialRect currentClient,
    std::optional<ProjectionSpatialRect> previousClient);

struct ProjectionSpatialLayoutContract
{
    ProjectionResponsiveLayoutContract::Tier tier =
        ProjectionResponsiveLayoutContract::Tier::Narrow;
    ProjectionSpatialRect properties;
    ProjectionSpatialRect preview;
    ProjectionSpatialRect progress;
    ProjectionSpatialRect editorSurface;
    int contentHeight = 0;
};

struct FunctionWorkspaceLayoutContract
{
    ProjectionResponsiveLayoutContract::Tier tier =
        ProjectionResponsiveLayoutContract::Tier::Narrow;
    ProjectionSpatialRect definition;
    ProjectionSpatialRect domain;
    ProjectionSpatialRect displayRange;
    ProjectionSpatialRect appearance;
    ProjectionSpatialRect preview;
    ProjectionSpatialRect analysisControls;
    ProjectionSpatialRect analysisResults;
    int contentHeight = 0;
};

struct FunctionAnalysisLayoutVisibility
{
    bool pointAnimation = true;
    bool integralUpperAnimation = true;
};

// Projects stable hosted-content geometry into the visible page viewport.
// Scroll is applied exactly once; child controls never mutate themselves.
[[nodiscard]] ProjectionSpatialRect ProjectHostedContentRect(
    ProjectionSpatialRect content, int scrollOffset) noexcept;

// Pure two-dimensional authority for the hosted Function workspace. Heights
// are section budgets; native controls flow inside their assigned local rect.
[[nodiscard]] FunctionWorkspaceLayoutContract
CalculateFunctionWorkspaceLayout(int contentWidth, int viewportHeight,
    int dpi = 96) noexcept;
[[nodiscard]] int CalculateFunctionAnalysisContentHeight(
    ProjectionResponsiveLayoutContract::Tier tier,
    FunctionAnalysisLayoutVisibility visibility = {},
    int dpi = 96) noexcept;

// Pure geometry authority for native Workflow editor pages. The caller gives
// the measured properties height; the helper reserves Preview as a first-class
// region and, for Animation, a full-width editor surface below it.
[[nodiscard]] ProjectionSpatialLayoutContract CalculateProjectionSpatialLayout(
    int contentWidth, int propertiesHeight, int viewportHeight,
    bool hasProgress, bool hasEditorSurface, int dpi = 96) noexcept;

[[nodiscard]] int ClampProjectionPreviewPosition(int value) noexcept;
[[nodiscard]] float ProjectionPreviewTime(int value) noexcept;

[[nodiscard]] WorkflowProjectionPageModel BuildWorkflowProjectionPageModel(
    const WorkflowEditorContext& context, const WorkflowInstanceStore& store,
    const WorkflowGraph& graph) noexcept;

[[nodiscard]] ProjectionControlGroup ProjectionControlsFor(
    EditorTarget pageKind, ChartType chartType) noexcept;
}
