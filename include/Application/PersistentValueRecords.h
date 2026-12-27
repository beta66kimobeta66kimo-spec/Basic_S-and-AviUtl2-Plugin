#pragma once

#include "Application/EditorApplicationServices.h"

#include <cstdint>
#include <string>
#include <vector>

namespace Application
{
inline constexpr std::uint32_t kPersistentValueRecordVersion = 1;
inline constexpr std::uint32_t kPersistentDataResourceRecordVersion = 3;

enum class PersistentDataResourceKind : std::uint32_t
{
    DataSeries = 1,
    TypedDataset = 2
};

enum class PersistentEditorStateKind : std::uint32_t
{
    None = 0,
    EditorState = 1
};

struct PersistentEditorStateRecord
{
    std::uint32_t version = kPersistentValueRecordVersion;
    PersistentEditorStateKind kind = PersistentEditorStateKind::None;
    EditorState value{};
};

struct PersistentDataResourceRecord
{
    std::uint32_t version = kPersistentDataResourceRecordVersion;
    PersistentDataResourceKind kind = PersistentDataResourceKind::DataSeries;
    Workflow::ResourceId resourceId;
    DataModel::DataSeries series;
    DataModel::TypedDataset dataset;
    std::optional<DataModel::DatasetFilterSpecification> filter;
    std::optional<DataModel::DatasetGroupingSpecification> grouping;
    std::vector<DataModel::DatasetOperationSpecification> operations;
    PersistentEditorStateRecord editor;
};

struct PersistentDataNodeRecord
{
    Workflow::NodeId nodeId;
    Workflow::ResourceId resourceId;
};

struct PersistentVisualNodeRecord
{
    Workflow::NodeId nodeId;
    Workflow::ChartInstanceState chart;
    Workflow::StyleInstanceState style;
    Workflow::AnimationInstanceState animation;
    std::optional<Workflow::DataReference> dataBinding;
    std::optional<Workflow::DataReference> matrixBinding;
    DataModel::DatasetChartMapping datasetChartMapping;
    PersistentEditorStateRecord editor;
    std::wstring mathematicalRelation;
};

struct PersistentMatrixNodeRecord
{
    Workflow::NodeId nodeId;
    Workflow::ResourceId outputResourceId;
    MatrixOperations::MatrixOperationHistoryRecord history;
    std::optional<MatrixData> upstreamA;
    std::optional<MatrixData> upstreamB;
    std::optional<Workflow::MatrixNodeState::InputSource> upstreamASource;
    std::optional<Workflow::MatrixNodeState::InputSource> upstreamBSource;
    std::optional<MatrixData> localB;
};

struct PersistentMatrixSourceRecord
{
    Workflow::NodeId nodeId;
    Workflow::ResourceId outputResourceId;
    MatrixData matrix;
    Workflow::MatrixSourceMode mode = Workflow::MatrixSourceMode::Manual;
    bool importedOneDimensional = false;
    Workflow::MatrixReshapeState reshape;
};

struct PersistentCompositeElementRecord
{
    Workflow::ConnectionId connectionId;
    Workflow::NodeId sourceVisualNodeId;
    double x = 0.0, y = 0.0, width = 300.0, height = 200.0;
    std::int32_t zOrder = 0;
    bool visible = true;
    double backgroundOpacity = 100.0;
};

struct PersistentCompositeRecord
{
    std::uint32_t version = kPersistentValueRecordVersion;
    Workflow::NodeId nodeId;
    int canvasWidth = 600, canvasHeight = 400;
    std::vector<PersistentCompositeElementRecord> elements;
};

struct PersistentTransitionRecord
{
    std::uint32_t version = kPersistentValueRecordVersion;
    Workflow::NodeId nodeId;
    Workflow::TransitionMode mode = Workflow::TransitionMode::TangentMotion;
    double previewProgress = 0.0;
    Animation::AnimationCurve easing = Animation::AnimationCurve::Linear;
    double pointStart = 0.0, pointEnd = 1.0;
    double integralUpperStart = 0.0, integralUpperEnd = 1.0;
    double previewDurationSeconds = 3.0;
    Workflow::TransitionStrategySelection strategySelection =
        Workflow::TransitionStrategySelection::Automatic;
    Workflow::TransitionAppearanceSettings appearance;
    Workflow::TransitionMotionSettings motion;
    Mathematics::MathematicalAnimationConfiguration mathematicalAnimation;
};
struct PersistentRelationSamplingRecord
{
    std::uint32_t version = kPersistentValueRecordVersion;
    Workflow::NodeId nodeId;
    Mathematics::RelationSamplingSpecification specification;
};
struct PersistentDatasetTransformationRecord
{
    std::uint32_t version = kPersistentValueRecordVersion;
    Workflow::NodeId nodeId;
    DataModel::TransformationPipeline pipeline;
    std::uint64_t revision = 0;
    Workflow::ResearchBinding research;
};
struct PersistentDatasetStatisticsRecord
{
    std::uint32_t version = kPersistentValueRecordVersion;
    Workflow::NodeId nodeId;
    std::string columnId;
    std::vector<double> percentiles;
    DataModel::MissingValuePolicy missingPolicy =
        DataModel::MissingValuePolicy::Exclude;
    std::uint64_t revision = 0;
};

struct PersistentWorkflowInstanceRecord
{
    std::uint32_t version = kPersistentValueRecordVersion;
    std::vector<PersistentDataResourceRecord> dataResources;
    std::vector<PersistentDataNodeRecord> dataNodes;
    std::vector<PersistentVisualNodeRecord> visuals;
    std::vector<PersistentMatrixNodeRecord> matrices;
    std::vector<PersistentMatrixSourceRecord> matrixSources;
    std::vector<PersistentCompositeRecord> composites;
    std::vector<PersistentTransitionRecord> transitions;
    std::vector<PersistentRelationSamplingRecord> relationSampling;
    std::vector<PersistentDatasetTransformationRecord> datasetTransformations;
    std::vector<PersistentDatasetStatisticsRecord> datasetStatistics;
};

struct PersistentWorkflowDocumentRecord
{
    std::uint32_t version = kPersistentValueRecordVersion;
    Workflow::WorkflowId workflowId;
    std::vector<Workflow::WorkflowDocumentNodeRecord> nodes;
    std::vector<Workflow::WorkflowDocumentConnectionRecord> connections;
    PersistentWorkflowInstanceRecord instances;
    Workflow::WorkflowPresentationDocument presentation;
};

struct BasicSProjectRecord
{
    std::uint32_t schemaVersion = 1;
    EditorState singleChart;
    std::optional<EditorStateSession::DatasetChartState> singleChartDataset;
    PersistentWorkflowDocumentRecord workflow;
    std::optional<DashboardState> dashboard;
    std::vector<DatasetRecord> datasets;
    std::vector<DataModel::TransformationPipeline> transformationPipelines;
    std::optional<DatasetId> activeDatasetId;
    DatasetConsumerBindings datasetBindings;
    std::optional<MindMap::Document> mindMap;
};

enum class PersistentRecordStatus
{
    Success,
    UnsupportedVersion,
    UnsupportedEditorState,
    InvalidIdentity,
    InvalidValue
};

struct PersistentRecordResult
{
    PersistentRecordStatus status = PersistentRecordStatus::InvalidValue;
    std::string diagnostic;
    [[nodiscard]] bool IsSuccess() const noexcept
    { return status == PersistentRecordStatus::Success; }
};

[[nodiscard]] PersistentRecordResult CapturePersistentProjectRecord(
    const BasicSDocumentSnapshot& snapshot, BasicSProjectRecord& record);
[[nodiscard]] PersistentRecordResult BuildDocumentSnapshot(
    const BasicSProjectRecord& record, BasicSDocumentSnapshot& snapshot);
// Deterministically upgrades pre-v14 Dataset locations without content-based
// deduplication. This operates on the decoded candidate before live commit.
void MigrateLegacyDatasetRegistry(BasicSProjectRecord& record);
}
