#pragma once

#include "WorkflowEditorContext.h"
#include "WorkflowInstanceState.h"
#include "RelationSamplingWorkflowNode.h"

#include <cstdint>
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace Workflow
{
struct WorkflowDocumentSnapshot;
struct WorkflowDocumentRestoreResult;
[[nodiscard]] WorkflowDocumentSnapshot CaptureWorkflowDocumentSnapshot(
    const class WorkflowCanvasModel& model);
[[nodiscard]] WorkflowDocumentRestoreResult BuildWorkflowDocumentReplacement(
    const WorkflowDocumentSnapshot& snapshot,
    std::unique_ptr<class WorkflowCanvasModel>& replacement);
struct WorkflowPresentationDocument;
struct WorkflowPresentationLoadResult;
struct WorkflowPoint
{
    double x = 0.0;
    double y = 0.0;

    auto operator<=>(const WorkflowPoint&) const = default;
};

struct WorkflowRect
{
    double left = 0.0;
    double top = 0.0;
    double right = 0.0;
    double bottom = 0.0;

    [[nodiscard]] bool IsValid() const noexcept;
};

struct NodePresentation
{
    static constexpr double kDefaultWidth = 190.0;
    static constexpr double kDefaultHeight = 110.0;
    static constexpr double kMinimumWidth = 140.0;
    static constexpr double kMinimumHeight = 80.0;
    static constexpr double kMaximumWidth = 1600.0;
    static constexpr double kMaximumHeight = 1200.0;

    NodeId nodeId;
    WorkflowPoint position;
    double width = kDefaultWidth;
    double height = kDefaultHeight;
    auto operator<=>(const NodePresentation&) const = default;
};

struct WorkflowSectionId
{
    std::string value;
    auto operator<=>(const WorkflowSectionId&) const = default;
};

struct WorkflowPresentationColor
{
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;

    auto operator<=>(const WorkflowPresentationColor&) const = default;
};

struct WorkflowSectionStyle
{
    static constexpr double kMinimumBorderWidth = 0.0;
    static constexpr double kMaximumBorderWidth = 10.0;

    WorkflowPresentationColor backgroundColor{31, 35, 42};
    double backgroundOpacity = 1.0;
    WorkflowPresentationColor borderColor{72, 80, 94};
    double borderOpacity = 1.0;
    double borderWidth = 1.0;
    WorkflowPresentationColor titleColor{205, 212, 224};

    auto operator<=>(const WorkflowSectionStyle&) const = default;
};

enum class WorkflowConnectionStyle
{
    Curve,
    Orthogonal
};

enum class EdgeRouteMode
{
    Auto,
    Manual
};

struct EdgeRoutePresentation
{
    EdgeRouteMode mode = EdgeRouteMode::Auto;
    struct CurveSegment
    {
        WorkflowPoint control1{};
        WorkflowPoint control2{};
        WorkflowPoint endAnchor{};
        auto operator<=>(const CurveSegment&) const = default;
    };
    struct CurveManualRoute
    {
        std::vector<CurveSegment> segments;
        auto operator<=>(const CurveManualRoute&) const = default;
    };
    struct OrthogonalManualRoute
    {
        std::vector<WorkflowPoint> interiorPoints;
        bool firstSegmentHorizontal = true;
        bool lastSegmentHorizontal = true;
        auto operator<=>(const OrthogonalManualRoute&) const = default;
    };
    std::optional<CurveManualRoute> curve;
    std::optional<OrthogonalManualRoute> orthogonal;

    auto operator<=>(const EdgeRoutePresentation&) const = default;
};

enum class WorkflowAlignment
{
    Left,
    HorizontalCenter,
    Right,
    Top,
    VerticalCenter,
    Bottom
};

enum class WorkflowDistribution
{
    Horizontal,
    Vertical
};

struct WorkflowSectionPresentation
{
    static constexpr double kDefaultWidth = 480.0;
    static constexpr double kDefaultHeight = 320.0;
    static constexpr double kMinimumWidth = 220.0;
    static constexpr double kMinimumHeight = 140.0;
    static constexpr double kMaximumWidth = 4000.0;
    static constexpr double kMaximumHeight = 3000.0;

    WorkflowSectionId id;
    WorkflowPoint position;
    double width = kDefaultWidth;
    double height = kDefaultHeight;
    std::string title;
    std::set<NodeId> members;
    WorkflowSectionStyle style{};
    bool collapsed = false;
    auto operator<=>(const WorkflowSectionPresentation&) const = default;
};

[[nodiscard]] WorkflowRect NodePresentationBounds(
    const NodePresentation& presentation) noexcept;
[[nodiscard]] WorkflowRect SectionPresentationBounds(
    const WorkflowSectionPresentation& presentation) noexcept;
[[nodiscard]] std::optional<WorkflowRect> UnionWorkflowBounds(
    const std::optional<WorkflowRect>& current, WorkflowRect added) noexcept;
[[nodiscard]] bool WorkflowRectContains(
    WorkflowRect rectangle, WorkflowPoint point) noexcept;
[[nodiscard]] bool WorkflowRectsIntersect(
    WorkflowRect left, WorkflowRect right) noexcept;
[[nodiscard]] WorkflowPoint CalculateNodePortAnchor(
    const NodePresentation& presentation, PortDirection direction,
    std::size_t index, std::size_t count,
    PortSide side = PortSide::Automatic) noexcept;

class WorkflowViewport
{
public:
    static constexpr double kMinimumZoom = 0.25;
    static constexpr double kMaximumZoom = 2.5;

    [[nodiscard]] WorkflowPoint WorldToScreen(WorkflowPoint world) const noexcept;
    [[nodiscard]] WorkflowPoint ScreenToWorld(WorkflowPoint screen) const noexcept;
    void PanBy(WorkflowPoint screenDelta) noexcept;
    [[nodiscard]] bool ZoomAt(WorkflowPoint screenAnchor, double factor) noexcept;
    void SetView(WorkflowPoint pan, double zoom) noexcept;

    [[nodiscard]] WorkflowPoint Pan() const noexcept;
    [[nodiscard]] double Zoom() const noexcept;

private:
    WorkflowPoint pan_{};
    double zoom_ = 1.0;
};

enum class WorkflowNodeFactoryKind
{
    Data,
    Chart,
    Function,
    Style,
    Animation,
    StatisticalAnalysis,
    MatrixSource,
    MatrixOperation,
    Heatmap,
    Composite,
    Transition,
    RelationSampling,
    Output,
    DatasetTransformation,
    DatasetStatistics
};

class WorkflowCanvasModel
{
public:
    explicit WorkflowCanvasModel(WorkflowId workflowId);

    [[nodiscard]] WorkflowRuntime& Runtime() noexcept;
    [[nodiscard]] const WorkflowRuntime& Runtime() const noexcept;
    [[nodiscard]] WorkflowInstanceStore& InstanceStore() noexcept;
    [[nodiscard]] const WorkflowInstanceStore& InstanceStore() const noexcept;
    [[nodiscard]] WorkflowEditorSession& Session() noexcept;
    [[nodiscard]] const WorkflowEditorSession& Session() const noexcept;
    [[nodiscard]] WorkflowViewport& Viewport() noexcept;
    [[nodiscard]] const WorkflowViewport& Viewport() const noexcept;
    [[nodiscard]] const std::map<NodeId, NodePresentation>& Presentations() const noexcept;
    [[nodiscard]] std::shared_ptr<RelationSamplingNodeState>
        FindRelationSamplingState(const NodeId& nodeId) const noexcept;
    [[nodiscard]] bool ConfigureResearch(const NodeId&, ResearchBinding);
    [[nodiscard]] bool ConfigureDatasetTransformation(const NodeId& nodeId,
        DataModel::TransformationPipeline pipeline);
    [[nodiscard]] bool ConfigureDatasetStatistics(const NodeId& nodeId,
        std::string columnId, std::vector<double> percentiles,
        DataModel::MissingValuePolicy missingPolicy);
    [[nodiscard]] const std::map<WorkflowSectionId, WorkflowSectionPresentation>&
        Sections() const noexcept;

    [[nodiscard]] std::optional<NodeId> CreateNode(
        WorkflowNodeFactoryKind kind, WorkflowPoint worldPosition);
    // Application/controller entry for a canonical Dataset-backed Data node.
    // The ordinary Data factory remains the legacy DataSeries path.
    [[nodiscard]] std::optional<NodeId> CreateDatasetNode(
        DataModel::TypedDataset dataset, WorkflowPoint worldPosition);
    // Resolves repeated insertions without changing model state. The preferred
    // point is retained when free; otherwise deterministic diagonal slots are
    // tested against the authoritative node presentation bounds.
    [[nodiscard]] WorkflowPoint AvailableInsertionPosition(
        WorkflowNodeFactoryKind kind, WorkflowPoint preferred) const noexcept;
    [[nodiscard]] bool SelectNode(const NodeId& nodeId);
    [[nodiscard]] bool MoveNode(const NodeId& nodeId, WorkflowPoint worldDelta);
    [[nodiscard]] bool ResizeNode(const NodeId& nodeId, double width, double height);
    [[nodiscard]] bool RenameNode(const NodeId& nodeId, std::string name);
    [[nodiscard]] bool DeleteNode(const NodeId& nodeId);
    [[nodiscard]] bool HasOutputNode() const noexcept;
    [[nodiscard]] std::vector<NodeId> CloneNodes(
        const std::vector<NodeId>& nodeIds, WorkflowPoint offset);

    [[nodiscard]] std::optional<WorkflowSectionId> CreateSection(
        WorkflowPoint worldPosition);
    [[nodiscard]] bool MoveSection(
        const WorkflowSectionId& sectionId, WorkflowPoint worldDelta);
    [[nodiscard]] bool ResizeSection(
        const WorkflowSectionId& sectionId, double width, double height);
    [[nodiscard]] bool RenameSection(
        const WorkflowSectionId& sectionId, std::string title);
    [[nodiscard]] bool SetSectionStyle(
        const WorkflowSectionId& sectionId, WorkflowSectionStyle style);
    [[nodiscard]] bool DeleteSection(const WorkflowSectionId& sectionId);
    [[nodiscard]] bool AddNodesToSection(const WorkflowSectionId& sectionId,
        const std::vector<NodeId>& nodeIds);
    [[nodiscard]] bool RemoveNodeFromSection(
        const WorkflowSectionId& sectionId, const NodeId& nodeId);
    [[nodiscard]] std::optional<WorkflowSectionId> SectionForNode(
        const NodeId& nodeId) const;
    [[nodiscard]] bool FitSectionToContents(
        const WorkflowSectionId& sectionId, double padding = 28.0,
        double titleHeight = 32.0);
    [[nodiscard]] bool SetSectionCollapsed(
        const WorkflowSectionId& sectionId, bool collapsed);
    [[nodiscard]] std::optional<WorkflowSectionId> MergeSections(
        const std::vector<WorkflowSectionId>& sectionIds);
    [[nodiscard]] bool IsNodeVisible(const NodeId& nodeId) const noexcept;

    [[nodiscard]] bool BeginConnectionDrag(
        const NodeId& nodeId, const PortId& portId);
    [[nodiscard]] ConnectionValidation CompleteConnectionDrag(
        const NodeId& nodeId, const PortId& portId);
    void CancelConnectionDrag() noexcept;
    [[nodiscard]] bool IsConnectionDragActive() const noexcept;
    [[nodiscard]] bool Disconnect(const ConnectionId& connectionId);
    [[nodiscard]] std::size_t DisconnectAll(const NodeId& nodeId);
    [[nodiscard]] WorkflowConnectionStyle ConnectionStyle(
        const ConnectionId& connectionId) const noexcept;
    [[nodiscard]] bool SetConnectionStyle(const ConnectionId& connectionId,
        WorkflowConnectionStyle style);
    [[nodiscard]] EdgeRoutePresentation ConnectionRoute(
        const ConnectionId& connectionId) const noexcept;
    [[nodiscard]] bool SetConnectionManualRoute(const ConnectionId& connectionId,
        std::array<WorkflowPoint, 2> controlPoints);
    [[nodiscard]] bool SetConnectionRoutePresentation(
        const ConnectionId& connectionId, EdgeRoutePresentation presentation);
    [[nodiscard]] bool ResetConnectionRoute(const ConnectionId& connectionId);

    [[nodiscard]] bool AlignNodes(const std::vector<NodeId>& nodeIds,
        WorkflowAlignment alignment);
    [[nodiscard]] bool DistributeNodes(const std::vector<NodeId>& nodeIds,
        WorkflowDistribution distribution);
    [[nodiscard]] std::optional<WorkflowRect> SelectionBounds(
        const std::vector<NodeId>& nodeIds) const noexcept;
    [[nodiscard]] bool FitSelection(const std::vector<NodeId>& nodeIds,
        double screenWidth, double screenHeight, double padding = 40.0) noexcept;

    [[nodiscard]] std::optional<WorkflowRect> ContentBounds() const noexcept;
    [[nodiscard]] bool FitAll(
        double screenWidth, double screenHeight, double padding = 40.0) noexcept;

private:
    friend WorkflowPresentationDocument CaptureWorkflowPresentation(
        const WorkflowCanvasModel& model);
    friend WorkflowPresentationLoadResult RestoreWorkflowPresentation(
        WorkflowCanvasModel& model, const WorkflowPresentationDocument& document);
    friend WorkflowDocumentSnapshot CaptureWorkflowDocumentSnapshot(
        const WorkflowCanvasModel& model);
    friend WorkflowDocumentRestoreResult BuildWorkflowDocumentReplacement(
        const WorkflowDocumentSnapshot& snapshot,
        std::unique_ptr<WorkflowCanvasModel>& replacement);
    friend WorkflowDocumentRestoreResult RestoreWorkflowDocumentSnapshot(
        WorkflowCanvasModel& model, const WorkflowDocumentSnapshot& snapshot);

    struct ConnectionOrigin
    {
        NodeId nodeId;
        PortId portId;
    };

    [[nodiscard]] std::string NextNodeId(WorkflowNodeFactoryKind kind);
    [[nodiscard]] std::string NextConnectionId();
    void ResetForDocumentRestore(WorkflowId workflowId);
    [[nodiscard]] WorkflowDocumentRestoreResult PopulateDocumentSnapshot(
        const WorkflowDocumentSnapshot& snapshot);

    WorkflowRuntime runtime_;
    WorkflowInstanceStore instanceStore_;
    WorkflowEditorSession session_;
    WorkflowViewport viewport_;
    std::map<NodeId, NodePresentation> presentations_;
    std::map<WorkflowSectionId, WorkflowSectionPresentation> sections_;
    std::map<ConnectionId, WorkflowConnectionStyle> connectionStyles_;
    std::map<ConnectionId, EdgeRoutePresentation> connectionRoutes_;
    std::optional<ConnectionOrigin> connectionOrigin_;
    std::uint64_t nextDataId_ = 1;
    std::uint64_t nextChartId_ = 1;
    std::uint64_t nextFunctionId_ = 1;
    std::uint64_t nextStyleId_ = 1;
    std::uint64_t nextAnimationId_ = 1;
    std::uint64_t nextStatisticalAnalysisId_ = 1;
    std::uint64_t nextDatasetTransformationId_ = 1;
    std::uint64_t nextDatasetStatisticsId_ = 1;
    std::uint64_t nextMatrixSourceId_ = 1;
    std::uint64_t nextMatrixOperationId_ = 1;
    std::uint64_t nextHeatmapId_ = 1;
    std::uint64_t nextCompositeId_ = 1;
    std::uint64_t nextTransitionId_ = 1;
    std::uint64_t nextRelationSamplingId_ = 1;
    std::uint64_t nextOutputId_ = 1;
    std::uint64_t nextConnectionId_ = 1;
    std::uint64_t nextSectionId_ = 1;
};
}
