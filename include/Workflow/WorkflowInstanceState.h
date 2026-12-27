#pragma once

#include "BezierCurve.h"
#include "ColorRule.h"
#include "Workflow/TemporalEvaluationContext.h"
#include "ChartType.h"
#include "MatrixOperation.h"
#include "WorkflowEditorContext.h"
#include "WorkflowRuntimeValue.h"
#include "TransitionState.h"
#include "RelationSamplingState.h"
#include "XYDataModel.h"
#include "DatasetChartAdapter.h"
#include "DatasetStatistics.h"
#include "DatasetIdentity.h"
#include "Workflow/DatasetAnalysisWorkflowNode.h"

#include <cstdint>
#include <cstddef>
#include <any>
#include <map>
#include <optional>
#include <vector>
#include <functional>

namespace Workflow
{
inline constexpr std::size_t kMaximumCompositeElements = 8;

enum class InstanceDirty : std::uint32_t
{
    None = 0,
    Editor = 1u << 0,
    Execution = 1u << 1,
    Presentation = 1u << 2
};

constexpr InstanceDirty operator|(InstanceDirty left, InstanceDirty right) noexcept
{
    return static_cast<InstanceDirty>(static_cast<std::uint32_t>(left) |
        static_cast<std::uint32_t>(right));
}

constexpr bool HasDirty(InstanceDirty value, InstanceDirty flag) noexcept
{
    return (static_cast<std::uint32_t>(value) &
        static_cast<std::uint32_t>(flag)) != 0;
}

struct DataResourceState
{
    ResourceId resourceId;
    DataModel::DataSeries series;
    std::uint64_t revision = 0;
    InstanceDirty dirty = InstanceDirty::None;
    // Complete editor value snapshot owned by the UI adapter. std::any uses
    // value-copy semantics, so vectors/strings never alias another instance.
    std::any editorSnapshot;
    // A Data resource has exactly one runtime authority. Existing resources
    // retain DataSeries; Dataset resources keep their canonical schema/value
    // payload here and leave the legacy series inactive. The optional itself
    // is the discriminator, avoiding a second type flag that could drift.
    std::optional<DataModel::TypedDataset> dataset;
    // Standalone v14 resources bind to the document registry. Plugin/legacy
    // documents may retain an embedded Dataset until migrated by their owner.
    std::optional<DataModel::DatasetId> datasetId;
    std::optional<DataModel::DatasetFilterSpecification> filter;
    std::optional<DataModel::DatasetGroupingSpecification> grouping;
    std::vector<DataModel::DatasetOperationSpecification> operations;

    [[nodiscard]] ValueType RuntimeType() const noexcept
    { return (dataset || datasetId) ? ValueType::Dataset : ValueType::Series; }
};

// Chart, Style, and Animation are deliberately grouped beneath one visual
// instance. Gate B adapters can expand these value models without creating
// separately keyed page state that could drift between nodes.
struct ChartInstanceState
{
    ChartType chartType = ChartType::Bar;
    int width = 600;
    int height = 400;
    // Polar is one host ChartType with two semantic subtypes. Keeping the
    // subtype in canonical workflow state lets capability resolution retain
    // Pie/Rose identity without consulting the UI-owned editor snapshot.
    int polarStyle = 0;
};

struct StyleInstanceState
{
    ColorRules::ColorMode colorMode = ColorRules::ColorMode::Custom;
    std::uint32_t palette = 0;
    std::uint32_t primaryColor = 0x003769B9;
    std::uint32_t borderColor = 0x00000000;
    double borderWidth = 1.0;
    double opacity = 100.0;
};

struct AnimationInstanceState
{
    bool enabled = false;
    int mode = 0;
    int easing = 0;
    int revealMode = 0;
    int growMode = 0;
    float startValue = 0.0f;
    float endValue = 100.0f;
    // The source selector and playback duration are editor-local. Host range
    // endpoints are canonical animation mapping state and are persisted to
    // the Formal Basic_S object on explicit Apply.
    TemporalSource previewTemporalSource = TemporalSource::InternalPlayback;
    double previewDurationSeconds = 3.0;
    double hostRangeStart = 0.0;
    double hostRangeEnd = 100.0;
    SerializedAnimationCurve curve = DefaultAnimationCurve();
};

struct VisualNodeState
{
    NodeId nodeId;
    ChartInstanceState chart;
    StyleInstanceState style;
    AnimationInstanceState animation;
    std::optional<DataReference> dataBinding;
    std::optional<DataReference> matrixBinding;
    // Consumer-owned Dataset interpretation. Generated chart data remains
    // transient and is regenerated from the connected Dataset.
    DataModel::DatasetChartMapping datasetChartMapping;
    std::uint64_t revision = 0;
    InstanceDirty dirty = InstanceDirty::None;
    std::any editorSnapshot;
    // Deterministic serialized MathematicalRelation projection derived from
    // the canonical Function editor draft on Apply. It is data authority for
    // the typed relation output, never a rendered-geometry surrogate.
    std::wstring mathematicalRelation;
};

struct CompositeElementState
{
    ConnectionId connectionId;
    NodeId sourceVisualNodeId;
    double x = 0.0;
    double y = 0.0;
    double width = 300.0;
    double height = 200.0;
    std::int32_t zOrder = 0;
    bool visible = true;
    // Composite-local override for the source visual's background fill only.
    // It never mutates VisualNodeState and is transported as the effective
    // CompositePresentation::backgroundOpacity value.
    double backgroundOpacity = 100.0;
};

struct CompositeElementRect
{
    double x = 0.0;
    double y = 0.0;
    double width = 0.0;
    double height = 0.0;
};

// One authority for newly-added and reset Composite element placement.
[[nodiscard]] inline CompositeElementRect DefaultCompositeElementRect(
    std::size_t ordinal) noexcept
{
    return {20.0 + static_cast<double>(ordinal % 3) * 190.0,
        20.0 + static_cast<double>(ordinal / 3) * 120.0,
        170.0, 100.0};
}

struct CompositeNodeState
{
    NodeId nodeId;
    int canvasWidth = 600;
    int canvasHeight = 400;
    std::vector<CompositeElementState> elements;
    std::uint64_t revision = 0;
    InstanceDirty dirty = InstanceDirty::None;
};

enum class MatrixSourceMode
{
    Manual,
    Imported,
    ConnectedData
};

enum class MatrixSourceValidationCode
{
    Valid,
    SourceMissing,
    InvalidDimensions,
    CountMismatch,
    NonFiniteSource,
    Overflow
};

struct MatrixReshapeState
{
    std::optional<ResourceId> sourceResourceId;
    // Revision of the Graph-resolved Data resource used for the currently
    // committed derived Matrix. It is validation metadata, never a count or
    // a second copy of source values.
    std::optional<std::uint64_t> builtSourceRevision;
    std::size_t rows = 0;
    std::size_t columns = 0;
    MatrixSourceValidationCode validation = MatrixSourceValidationCode::Valid;
};

// Matrix operation/history state is keyed by NodeId and owned only by the
// instance store. Evaluators and future editors resolve this same authority.
struct MatrixNodeState
{
    struct InputSource
    {
        NodeId nodeId;
        PortId portId;

        auto operator<=>(const InputSource&) const = default;
    };

    NodeId nodeId;
    ResourceId outputResourceId;
    MatrixOperations::MatrixOperationHistory history;
    std::optional<MatrixData> upstreamA;
    std::optional<MatrixData> upstreamB;
    std::optional<InputSource> upstreamASource;
    std::optional<InputSource> upstreamBSource;
    std::optional<MatrixData> localB;
    std::uint64_t revision = 0;
    InstanceDirty dirty = InstanceDirty::None;
};

struct MatrixSourceNodeState
{
    NodeId nodeId;
    ResourceId outputResourceId;
    MatrixData matrix;
    MatrixSourceMode mode = MatrixSourceMode::Manual;
    // Presentation metadata only: MatrixData remains the sole runtime output.
    // This distinguishes a reshaped one-dimensional import from an import that
    // already carried an authoritative rectangular shape.
    bool importedOneDimensional = false;
    MatrixReshapeState reshape;
    std::uint64_t revision = 0;
    InstanceDirty dirty = InstanceDirty::None;
};

enum class InstanceStateError
{
    None,
    InvalidNodeId,
    InvalidResourceId,
    InvalidData,
    DuplicateNode,
    DuplicateResource,
    NodeMissing,
    ResourceMissing,
    UnsupportedResourceType
};

class WorkflowInstanceStore
{
public:
    WorkflowInstanceStore() = default;
    WorkflowInstanceStore(const WorkflowInstanceStore& other);
    WorkflowInstanceStore& operator=(const WorkflowInstanceStore& other);
    WorkflowInstanceStore(WorkflowInstanceStore&&) noexcept = default;
    WorkflowInstanceStore& operator=(WorkflowInstanceStore&&) noexcept = default;
    [[nodiscard]] static DataModel::DataSeries DefaultDataSeries();
    [[nodiscard]] static VisualNodeState DefaultVisualState(const NodeId& nodeId);

    [[nodiscard]] InstanceStateError RegisterDataNode(const NodeId& nodeId,
        const ResourceId& resourceId,
        DataModel::DataSeries initial = DefaultDataSeries());
    [[nodiscard]] InstanceStateError RegisterDatasetNode(const NodeId& nodeId,
        const ResourceId& resourceId, DataModel::TypedDataset initial);
    [[nodiscard]] InstanceStateError RegisterVisualNode(const NodeId& nodeId,
        VisualNodeState initial);
    [[nodiscard]] InstanceStateError RegisterVisualNode(const NodeId& nodeId);
    [[nodiscard]] InstanceStateError RegisterMatrixNode(
        const NodeId& nodeId, const ResourceId& outputResourceId);
    [[nodiscard]] InstanceStateError RegisterMatrixSourceNode(
        const NodeId& nodeId, const ResourceId& outputResourceId,
        MatrixData initial);
    [[nodiscard]] InstanceStateError RegisterCompositeNode(const NodeId& nodeId);
    [[nodiscard]] InstanceStateError RegisterTransitionNode(const NodeId& nodeId);
    [[nodiscard]] InstanceStateError RegisterRelationSamplingNode(
        const NodeId& nodeId,
        std::shared_ptr<RelationSamplingNodeState> state);
    [[nodiscard]] InstanceStateError RegisterDatasetTransformationNode(
        const NodeId& nodeId,
        std::shared_ptr<DatasetTransformationNodeState> state);
    [[nodiscard]] InstanceStateError RegisterDatasetStatisticsNode(
        const NodeId& nodeId, std::shared_ptr<DatasetStatisticsNodeState> state);
    [[nodiscard]] bool RemoveNode(const NodeId& nodeId);

    [[nodiscard]] const DataResourceState* FindData(
        const ResourceId& resourceId) const noexcept;
    [[nodiscard]] const DataResourceState* FindDataForNode(
        const NodeId& nodeId) const noexcept;
    [[nodiscard]] const VisualNodeState* FindVisual(
        const NodeId& nodeId) const noexcept;
    [[nodiscard]] VisualNodeState* FindVisual(
        const NodeId& nodeId) noexcept;
    [[nodiscard]] MatrixNodeState* FindMatrix(
        const NodeId& nodeId) noexcept;
    [[nodiscard]] const MatrixNodeState* FindMatrix(
        const NodeId& nodeId) const noexcept;
    [[nodiscard]] MatrixSourceNodeState* FindMatrixSource(
        const NodeId& nodeId) noexcept;
    [[nodiscard]] const MatrixSourceNodeState* FindMatrixSource(
        const NodeId& nodeId) const noexcept;
    [[nodiscard]] CompositeNodeState* FindComposite(const NodeId& nodeId) noexcept;
    [[nodiscard]] const CompositeNodeState* FindComposite(
        const NodeId& nodeId) const noexcept;
    [[nodiscard]] TransitionNodeState* FindTransition(
        const NodeId& nodeId) noexcept;
    [[nodiscard]] const TransitionNodeState* FindTransition(
        const NodeId& nodeId) const noexcept;
    [[nodiscard]] bool SetTransitionState(const NodeId& nodeId,
        TransitionNodeState state);
    [[nodiscard]] std::shared_ptr<RelationSamplingNodeState>
        FindRelationSampling(const NodeId& nodeId) const noexcept;
    [[nodiscard]] std::shared_ptr<DatasetTransformationNodeState>
        FindDatasetTransformation(const NodeId& nodeId) const noexcept;
    [[nodiscard]] std::shared_ptr<DatasetStatisticsNodeState>
        FindDatasetStatistics(const NodeId& nodeId) const noexcept;
    [[nodiscard]] InstanceStateError AddCompositeElement(const NodeId& nodeId,
        const ConnectionId& connectionId, const NodeId& sourceVisualNodeId);
    [[nodiscard]] bool SetCompositeCanvasSize(const NodeId& nodeId,
        std::int32_t width, std::int32_t height);
    [[nodiscard]] bool RemoveCompositeElement(const NodeId& nodeId,
        const ConnectionId& connectionId);
    [[nodiscard]] bool SetCompositeElementRect(const NodeId& nodeId,
        const ConnectionId& connectionId, double x, double y,
        double width, double height);
    [[nodiscard]] bool SetCompositeElementVisible(const NodeId& nodeId,
        const ConnectionId& connectionId, bool visible);
    [[nodiscard]] bool SetCompositeElementBackgroundOpacity(
        const NodeId& nodeId, const ConnectionId& connectionId,
        double opacity);
    // visibleIndex is top-to-bottom: index 0 is the topmost rendered layer.
    [[nodiscard]] bool SetCompositeElementVisibleLayerIndex(
        const NodeId& nodeId, const ConnectionId& connectionId,
        std::size_t visibleIndex);
    [[nodiscard]] bool MoveCompositeElementLayer(const NodeId& nodeId,
        const ConnectionId& connectionId, int direction);

    [[nodiscard]] InstanceStateError SetData(const ResourceId& resourceId,
        DataModel::DataSeries series);
    [[nodiscard]] InstanceStateError SetDataset(const ResourceId& resourceId,
        DataModel::TypedDataset dataset);
    [[nodiscard]] InstanceStateError BindRegisteredDataset(
        const ResourceId& resourceId, DataModel::DatasetId datasetId);
    [[nodiscard]] InstanceStateError SetDatasetAnalysis(
        const ResourceId& resourceId, DataModel::TypedDataset dataset,
        std::optional<DataModel::DatasetFilterSpecification> filter,
        std::optional<DataModel::DatasetGroupingSpecification> grouping,
        std::vector<DataModel::DatasetOperationSpecification> operations);
    [[nodiscard]] InstanceStateError SetChartState(const NodeId& nodeId,
        ChartInstanceState state);
    [[nodiscard]] InstanceStateError SetStyleState(const NodeId& nodeId,
        StyleInstanceState state);
    [[nodiscard]] InstanceStateError SetAnimationState(const NodeId& nodeId,
        AnimationInstanceState state);
    [[nodiscard]] InstanceStateError SetDatasetChartMapping(
        const NodeId& nodeId, DataModel::DatasetChartMapping mapping);
    [[nodiscard]] InstanceStateError BindVisualData(const NodeId& nodeId,
        const ResourceId& resourceId);
    [[nodiscard]] InstanceStateError BindVisualMatrix(const NodeId& nodeId,
        const ResourceId& resourceId);
    [[nodiscard]] InstanceStateError ClearVisualDataBinding(const NodeId& nodeId);
    [[nodiscard]] InstanceStateError ClearVisualMatrixBinding(const NodeId& nodeId);
    [[nodiscard]] InstanceStateError SetDataEditorSnapshot(
        const ResourceId& resourceId, std::any snapshot);
    [[nodiscard]] InstanceStateError SetVisualEditorSnapshot(
        const NodeId& nodeId, std::any snapshot);
    [[nodiscard]] InstanceStateError SetVisualMathematicalRelation(
        const NodeId& nodeId, std::wstring serializedRelation);

    [[nodiscard]] const DataResourceState* ResolveActiveData(
        const WorkflowEditorContext& context) const noexcept;
    [[nodiscard]] const VisualNodeState* ResolveActiveVisual(
        const WorkflowEditorContext& context) const noexcept;
    [[nodiscard]] const MatrixNodeState* ResolveActiveMatrix(
        const WorkflowEditorContext& context) const noexcept;
    [[nodiscard]] std::optional<RuntimeValue> SnapshotData(
        const ResourceId& resourceId) const;
    using DatasetResolver = std::function<const DataModel::TypedDataset*(
        const DataModel::DatasetId&)>;
    using RevisionResolver=std::function<std::uint64_t(const DataModel::DatasetId&)>;
    void SetDatasetResolver(DatasetResolver resolver,RevisionResolver revisions={})
    { datasetResolver_=std::move(resolver);revisionResolver_=std::move(revisions); }
    std::uint64_t RegisteredRevision(const DataModel::DatasetId& id) const
    { return revisionResolver_?revisionResolver_(id):0; }
    [[nodiscard]] const DataModel::TypedDataset* ResolveDataset(
        const DataResourceState& state) const noexcept
    {
        if(state.dataset)return &*state.dataset;
        return state.datasetId&&datasetResolver_?datasetResolver_(*state.datasetId):nullptr;
    }
    [[nodiscard]] std::optional<VisualNodeState> SnapshotVisual(
        const NodeId& nodeId) const;
    [[nodiscard]] std::optional<MatrixNodeState> SnapshotMatrix(
        const NodeId& nodeId) const;
    [[nodiscard]] std::optional<MatrixSourceNodeState> SnapshotMatrixSource(
        const NodeId& nodeId) const;

    [[nodiscard]] std::size_t DataCount() const noexcept;
    [[nodiscard]] std::size_t VisualCount() const noexcept;
    [[nodiscard]] std::size_t MatrixCount() const noexcept;
    [[nodiscard]] std::size_t CompositeCount() const noexcept;
    [[nodiscard]] std::size_t TransitionCount() const noexcept;

    // Host-free persistent-state inventory.  Project capture consumes these
    // value maps instead of reaching into private Workflow implementation.
    [[nodiscard]] const std::map<ResourceId, DataResourceState>&
        DataResources() const noexcept { return dataResources_; }
    [[nodiscard]] const std::map<NodeId, ResourceId>&
        DataNodeResources() const noexcept { return dataNodeResources_; }
    [[nodiscard]] const std::map<NodeId, VisualNodeState>&
        VisualInstances() const noexcept { return visualInstances_; }
    [[nodiscard]] const std::map<NodeId, MatrixNodeState>&
        MatrixInstances() const noexcept { return matrixInstances_; }
    [[nodiscard]] const std::map<NodeId, MatrixSourceNodeState>&
        MatrixSourceInstances() const noexcept { return matrixSourceInstances_; }
    [[nodiscard]] const std::map<NodeId, CompositeNodeState>&
        CompositeInstances() const noexcept { return compositeInstances_; }
    [[nodiscard]] const std::map<NodeId, TransitionNodeState>&
        TransitionInstances() const noexcept { return transitionInstances_; }
    [[nodiscard]] const std::map<NodeId,
        std::shared_ptr<RelationSamplingNodeState>>&
        RelationSamplingInstances() const noexcept
    { return relationSamplingInstances_; }
    [[nodiscard]] const std::map<NodeId,
        std::shared_ptr<DatasetTransformationNodeState>>&
        DatasetTransformationInstances() const noexcept
    { return datasetTransformationInstances_; }
    [[nodiscard]] const std::map<NodeId,
        std::shared_ptr<DatasetStatisticsNodeState>>&
        DatasetStatisticsInstances() const noexcept
    { return datasetStatisticsInstances_; }

    // Used only after a replacement graph with matching identities has been
    // fully constructed. The store object itself is not replaced, so runtime
    // evaluators keep their valid pointer to this authority.
    [[nodiscard]] bool RestorePersistentStateFrom(
        const WorkflowInstanceStore& source);

private:
    std::map<ResourceId, DataResourceState> dataResources_;
    std::map<NodeId, ResourceId> dataNodeResources_;
    std::map<NodeId, VisualNodeState> visualInstances_;
    std::map<NodeId, MatrixNodeState> matrixInstances_;
    std::map<NodeId, MatrixSourceNodeState> matrixSourceInstances_;
    std::map<ResourceId, NodeId> matrixResourceNodes_;
    std::map<NodeId, CompositeNodeState> compositeInstances_;
    std::map<NodeId, TransitionNodeState> transitionInstances_;
    std::map<NodeId, std::shared_ptr<RelationSamplingNodeState>>
        relationSamplingInstances_;
    std::map<NodeId, std::shared_ptr<DatasetTransformationNodeState>>
        datasetTransformationInstances_;
    std::map<NodeId, std::shared_ptr<DatasetStatisticsNodeState>>
        datasetStatisticsInstances_;
    friend class WorkflowCanvasModel;
    DatasetResolver datasetResolver_;
    RevisionResolver revisionResolver_;
};
}
