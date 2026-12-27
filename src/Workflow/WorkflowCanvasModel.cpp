#include "Workflow/WorkflowCanvasModel.h"
#include "Workflow/FunctionWorkflowNode.h"
#include "Workflow/DataWorkflowNode.h"
#include "Workflow/HeatmapWorkflowNode.h"
#include "Workflow/MatrixSourceWorkflowNode.h"
#include "Workflow/MatrixWorkflowNode.h"
#include "Workflow/OutputWorkflowNode.h"
#include "Workflow/CompositeWorkflowNode.h"
#include "Workflow/VisualModifierWorkflowNode.h"
#include "Workflow/TransitionWorkflowNode.h"
#include "Workflow/RelationSamplingWorkflowNode.h"
#include "Workflow/DatasetAnalysisWorkflowNode.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace Workflow
{
namespace
{
bool IsFinite(WorkflowPoint point) noexcept
{
    return std::isfinite(point.x) && std::isfinite(point.y);
}

bool HasVisibleText(const std::string& text) noexcept
{
    return std::any_of(text.begin(), text.end(), [](unsigned char character)
    {
        return character != ' ' && character != '\t' &&
            character != '\r' && character != '\n';
    });
}

double ClampDimension(double value, double fallback,
    double minimum, double maximum) noexcept
{
    if (!std::isfinite(value) || value <= 0.0) value = fallback;
    return std::clamp(value, minimum, maximum);
}

bool IsValidSectionStyle(const WorkflowSectionStyle& style) noexcept
{
    return std::isfinite(style.backgroundOpacity) &&
        style.backgroundOpacity >= 0.0 && style.backgroundOpacity <= 1.0 &&
        std::isfinite(style.borderOpacity) &&
        style.borderOpacity >= 0.0 && style.borderOpacity <= 1.0 &&
        std::isfinite(style.borderWidth) &&
        style.borderWidth >= WorkflowSectionStyle::kMinimumBorderWidth &&
        style.borderWidth <= WorkflowSectionStyle::kMaximumBorderWidth;
}
}

bool WorkflowRect::IsValid() const noexcept
{
    return std::isfinite(left) && std::isfinite(top) &&
        std::isfinite(right) && std::isfinite(bottom) &&
        right >= left && bottom >= top;
}

WorkflowRect NodePresentationBounds(const NodePresentation& presentation) noexcept
{
    const double width = ClampDimension(presentation.width,
        NodePresentation::kDefaultWidth, NodePresentation::kMinimumWidth,
        NodePresentation::kMaximumWidth);
    const double height = ClampDimension(presentation.height,
        NodePresentation::kDefaultHeight, NodePresentation::kMinimumHeight,
        NodePresentation::kMaximumHeight);
    return {presentation.position.x, presentation.position.y,
        presentation.position.x + width, presentation.position.y + height};
}

WorkflowRect SectionPresentationBounds(
    const WorkflowSectionPresentation& presentation) noexcept
{
    const double width = ClampDimension(presentation.width,
        WorkflowSectionPresentation::kDefaultWidth,
        WorkflowSectionPresentation::kMinimumWidth,
        WorkflowSectionPresentation::kMaximumWidth);
    const double height = presentation.collapsed ? 44.0 : ClampDimension(presentation.height,
        WorkflowSectionPresentation::kDefaultHeight,
        WorkflowSectionPresentation::kMinimumHeight,
        WorkflowSectionPresentation::kMaximumHeight);
    return {presentation.position.x, presentation.position.y,
        presentation.position.x + width, presentation.position.y + height};
}

std::optional<WorkflowRect> UnionWorkflowBounds(
    const std::optional<WorkflowRect>& current, WorkflowRect added) noexcept
{
    if (!added.IsValid()) return current;
    if (!current || !current->IsValid()) return added;
    return WorkflowRect{std::min(current->left, added.left),
        std::min(current->top, added.top), std::max(current->right, added.right),
        std::max(current->bottom, added.bottom)};
}

bool WorkflowRectContains(WorkflowRect rectangle, WorkflowPoint point) noexcept
{
    return rectangle.IsValid() && IsFinite(point) &&
        point.x >= rectangle.left && point.x <= rectangle.right &&
        point.y >= rectangle.top && point.y <= rectangle.bottom;
}

bool WorkflowRectsIntersect(WorkflowRect left, WorkflowRect right) noexcept
{
    return left.IsValid() && right.IsValid() && left.left < right.right &&
        left.right > right.left && left.top < right.bottom &&
        left.bottom > right.top;
}

WorkflowPoint CalculateNodePortAnchor(const NodePresentation& presentation,
    PortDirection direction, std::size_t index, std::size_t count,
    PortSide side) noexcept
{
    const WorkflowRect bounds = NodePresentationBounds(presentation);
    if (side == PortSide::Top)
        return {(bounds.left + bounds.right) * 0.5, bounds.top};
    if (side == PortSide::Bottom)
        return {(bounds.left + bounds.right) * 0.5, bounds.bottom};
    if (side == PortSide::Left)
        return {bounds.left, (bounds.top + bounds.bottom) * 0.5};
    if (side == PortSide::Right)
        return {bounds.right, (bounds.top + bounds.bottom) * 0.5};
    if (count == 0) return {direction == PortDirection::Input
        ? bounds.left : bounds.right, (bounds.top + bounds.bottom) * 0.5};
    index = (std::min)(index, count - 1);
    const double portBandTop = (std::min)(bounds.top + 58.0, bounds.bottom - 10.0);
    const double portBandBottom = (std::max)(portBandTop, bounds.bottom - 10.0);
    return {direction == PortDirection::Input ? bounds.left : bounds.right,
        portBandTop + static_cast<double>(index + 1) *
            (portBandBottom - portBandTop) / static_cast<double>(count + 1)};
}

WorkflowPoint WorkflowViewport::WorldToScreen(WorkflowPoint world) const noexcept
{
    return {world.x * zoom_ + pan_.x, world.y * zoom_ + pan_.y};
}

WorkflowPoint WorkflowViewport::ScreenToWorld(WorkflowPoint screen) const noexcept
{
    return {(screen.x - pan_.x) / zoom_, (screen.y - pan_.y) / zoom_};
}

void WorkflowViewport::PanBy(WorkflowPoint screenDelta) noexcept
{
    if (!IsFinite(screenDelta)) return;
    pan_.x += screenDelta.x;
    pan_.y += screenDelta.y;
}

bool WorkflowViewport::ZoomAt(
    WorkflowPoint screenAnchor, double factor) noexcept
{
    if (!IsFinite(screenAnchor) || !std::isfinite(factor) || factor <= 0.0)
        return false;
    const WorkflowPoint anchoredWorld = ScreenToWorld(screenAnchor);
    const double nextZoom = std::clamp(
        zoom_ * factor, kMinimumZoom, kMaximumZoom);
    if (!std::isfinite(nextZoom)) return false;
    zoom_ = nextZoom;
    pan_.x = screenAnchor.x - anchoredWorld.x * zoom_;
    pan_.y = screenAnchor.y - anchoredWorld.y * zoom_;
    return true;
}

void WorkflowViewport::SetView(WorkflowPoint pan, double zoom) noexcept
{
    if (!IsFinite(pan) || !std::isfinite(zoom)) return;
    pan_ = pan;
    zoom_ = std::clamp(zoom, kMinimumZoom, kMaximumZoom);
}

WorkflowPoint WorkflowViewport::Pan() const noexcept { return pan_; }
double WorkflowViewport::Zoom() const noexcept { return zoom_; }

WorkflowCanvasModel::WorkflowCanvasModel(WorkflowId workflowId)
    : runtime_(), session_(std::move(workflowId), runtime_.Graph())
{
}

WorkflowRuntime& WorkflowCanvasModel::Runtime() noexcept { return runtime_; }
const WorkflowRuntime& WorkflowCanvasModel::Runtime() const noexcept { return runtime_; }
WorkflowInstanceStore& WorkflowCanvasModel::InstanceStore() noexcept
{
    return instanceStore_;
}
const WorkflowInstanceStore& WorkflowCanvasModel::InstanceStore() const noexcept
{
    return instanceStore_;
}
WorkflowEditorSession& WorkflowCanvasModel::Session() noexcept { return session_; }
const WorkflowEditorSession& WorkflowCanvasModel::Session() const noexcept { return session_; }
WorkflowViewport& WorkflowCanvasModel::Viewport() noexcept { return viewport_; }
const WorkflowViewport& WorkflowCanvasModel::Viewport() const noexcept { return viewport_; }

const std::map<NodeId, NodePresentation>&
WorkflowCanvasModel::Presentations() const noexcept
{
    return presentations_;
}

const std::map<WorkflowSectionId, WorkflowSectionPresentation>&
WorkflowCanvasModel::Sections() const noexcept
{
    return sections_;
}

std::shared_ptr<RelationSamplingNodeState>
WorkflowCanvasModel::FindRelationSamplingState(const NodeId& nodeId) const noexcept
{
    return instanceStore_.FindRelationSampling(nodeId);
}

bool WorkflowCanvasModel::ConfigureResearch(const NodeId& id,ResearchBinding binding)
{
    auto state=instanceStore_.FindDatasetTransformation(id);
    if(!state||!state->pipeline.steps.empty()||!binding.valid()||
       !runtime_.Graph().FindNode(id)||state->revision==UINT64_MAX)return false;
    if(binding==state->research)return true;
    state->research=std::move(binding);
    ++state->revision;
    return runtime_.MarkNodeDirty(id);
}

bool WorkflowCanvasModel::ConfigureDatasetTransformation(const NodeId& nodeId,
    DataModel::TransformationPipeline pipeline)
{
    auto state = instanceStore_.FindDatasetTransformation(nodeId);
    std::string diagnostic;
    if (!state || !DataModel::ValidateTransformationPipeline(pipeline, diagnostic))
        return false;
    state->research = {};
    state->pipeline = std::move(pipeline);
    ++state->revision;
    return runtime_.MarkNodeDirty(nodeId);
}

bool WorkflowCanvasModel::ConfigureDatasetStatistics(const NodeId& nodeId,
    std::string columnId, std::vector<double> percentiles,
    DataModel::MissingValuePolicy missingPolicy)
{
    auto state = instanceStore_.FindDatasetStatistics(nodeId);
    if (!state || columnId.empty() || percentiles.empty() ||
        std::any_of(percentiles.begin(), percentiles.end(), [](double value)
        { return !std::isfinite(value) || value < 0.0 || value > 1.0; }))
        return false;
    state->columnId = std::move(columnId);
    state->percentiles = std::move(percentiles);
    state->missingPolicy = missingPolicy;
    ++state->revision;
    return runtime_.MarkNodeDirty(nodeId);
}

std::optional<NodeId> WorkflowCanvasModel::CreateNode(
    WorkflowNodeFactoryKind kind, WorkflowPoint worldPosition)
{
    if (!IsFinite(worldPosition)) return std::nullopt;
    const std::string idText = NextNodeId(kind);
    const NodeId nodeId{idText};
    if (kind == WorkflowNodeFactoryKind::Output)
    {
        if (HasOutputNode() || !RegisterOutputWorkflowNode(runtime_, nodeId,
            "Output", "Output")) return std::nullopt;
        presentations_.emplace(nodeId,
            NodePresentation{nodeId, worldPosition, 190.0, 100.0});
        return nodeId;
    }
    if (kind == WorkflowNodeFactoryKind::Composite)
    {
        const auto ordinal = nextCompositeId_ - 1;
        const ResourceId resource{"workflow.composite.visual." +
            std::to_string(ordinal)};
        if (!RegisterCompositeWorkflowNode(runtime_, instanceStore_, nodeId,
            resource, "Composite", "Composite " + std::to_string(ordinal)))
            return std::nullopt;
        presentations_.emplace(nodeId,
            NodePresentation{nodeId, worldPosition, 210.0, 120.0});
        return nodeId;
    }
    if (kind == WorkflowNodeFactoryKind::Transition)
    {
        const auto ordinal = nextTransitionId_ - 1;
        if (!RegisterTransitionWorkflowNode(runtime_, instanceStore_, nodeId,
            "Transition", "Transition " + std::to_string(ordinal)))
            return std::nullopt;
        presentations_.emplace(nodeId,
            NodePresentation{nodeId, worldPosition, 220.0, 190.0});
        return nodeId;
    }
    if (kind == WorkflowNodeFactoryKind::RelationSampling)
    {
        const auto ordinal = nextRelationSamplingId_ - 1;
        auto state = std::make_shared<RelationSamplingNodeState>();
        if (instanceStore_.RegisterRelationSamplingNode(nodeId, state) !=
                InstanceStateError::None ||
            !RegisterRelationSamplingWorkflowNode(runtime_, nodeId, state,
                "Relation Sampling", "Relation Sampling " +
                    std::to_string(ordinal)))
        {
            (void)instanceStore_.RemoveNode(nodeId);
            return std::nullopt;
        }
        presentations_.emplace(nodeId,
            NodePresentation{nodeId, worldPosition, 220.0, 120.0});
        return nodeId;
    }
    if (kind == WorkflowNodeFactoryKind::DatasetTransformation)
    {
        const auto ordinal = nextDatasetTransformationId_ - 1;
        auto state = std::make_shared<DatasetTransformationNodeState>();
        state->pipeline.stableId = "workflow.transform." + std::to_string(ordinal);
        state->pipeline.sourceDatasetId = DataModel::DatasetId{"workflow.input"};
        state->pipeline.outputDatasetId = DataModel::DatasetId{
            state->pipeline.stableId + ".output"};
        state->pipeline.outputDisplayName = L"Transformed Dataset";
        if (instanceStore_.RegisterDatasetTransformationNode(nodeId, state) !=
                InstanceStateError::None ||
            !RegisterDatasetTransformationWorkflowNode(runtime_, nodeId, state,
                "Transform Dataset", "Transform Dataset " + std::to_string(ordinal)))
        { (void)instanceStore_.RemoveNode(nodeId); return std::nullopt; }
        presentations_.emplace(nodeId,
            NodePresentation{nodeId, worldPosition, 220.0, 120.0});
        return nodeId;
    }
    if (kind == WorkflowNodeFactoryKind::DatasetStatistics)
    {
        const auto ordinal = nextDatasetStatisticsId_ - 1;
        auto state = std::make_shared<DatasetStatisticsNodeState>();
        if (instanceStore_.RegisterDatasetStatisticsNode(nodeId, state) !=
                InstanceStateError::None ||
            !RegisterDatasetStatisticsWorkflowNode(runtime_, nodeId, state,
                "Descriptive Statistics", "Descriptive Statistics " +
                    std::to_string(ordinal)))
        { (void)instanceStore_.RemoveNode(nodeId); return std::nullopt; }
        presentations_.emplace(nodeId,
            NodePresentation{nodeId, worldPosition, 220.0, 120.0});
        return nodeId;
    }
    if (kind == WorkflowNodeFactoryKind::MatrixSource)
    {
        const auto ordinal = nextMatrixSourceId_ - 1;
        const ResourceId resource{"workflow.matrix.source.resource." +
            std::to_string(ordinal)};
        if (!RegisterMatrixSourceWorkflowNode(runtime_, instanceStore_, nodeId,
            resource, MatrixData(2, 2, {1.0, 0.0, 0.0, 1.0}),
            "Matrix Source", "Matrix Source " + std::to_string(ordinal)))
            return std::nullopt;
        presentations_.emplace(nodeId,
            NodePresentation{nodeId, worldPosition, 210.0, 120.0});
        return nodeId;
    }
    if (kind == WorkflowNodeFactoryKind::MatrixOperation)
    {
        const auto ordinal = nextMatrixOperationId_ - 1;
        const ResourceId resource{"workflow.matrix.operation.resource." +
            std::to_string(ordinal)};
        if (!RegisterMatrixWorkflowNode(runtime_, instanceStore_, nodeId,
            resource, "Matrix Operation",
            "Matrix Operation " + std::to_string(ordinal)))
            return std::nullopt;
        presentations_.emplace(nodeId,
            NodePresentation{nodeId, worldPosition, 220.0, 130.0});
        return nodeId;
    }
    if (kind == WorkflowNodeFactoryKind::Heatmap)
    {
        const auto ordinal = nextHeatmapId_ - 1;
        const ResourceId resource{"workflow.heatmap.visual." +
            std::to_string(ordinal)};
        if (!RegisterHeatmapWorkflowNode(runtime_, instanceStore_, nodeId,
            resource, "Heatmap", "Heatmap " + std::to_string(ordinal)))
            return std::nullopt;
        presentations_.emplace(nodeId,
            NodePresentation{nodeId, worldPosition, 210.0, 120.0});
        return nodeId;
    }
    if (kind == WorkflowNodeFactoryKind::Data)
    {
        const auto ordinal = nextDataId_ - 1;
        const ResourceId resource{"workflow.resource." + std::to_string(ordinal)};
        if (!RegisterDataWorkflowNode(runtime_, instanceStore_, nodeId,
            resource, "Data", "Data " + std::to_string(ordinal)))
            return std::nullopt;
        presentations_.emplace(nodeId,
            NodePresentation{nodeId, worldPosition, 190.0, 110.0});
        return nodeId;
    }
    if (kind == WorkflowNodeFactoryKind::Chart)
    {
        const auto ordinal = nextChartId_ - 1;
        const ResourceId resource{"workflow.chart.visual." +
            std::to_string(ordinal)};
        if (!RegisterChartWorkflowNode(runtime_, instanceStore_, nodeId,
            resource, "Chart", "Chart " + std::to_string(ordinal)))
            return std::nullopt;
        presentations_.emplace(nodeId,
            NodePresentation{nodeId, worldPosition, 190.0, 110.0});
        return nodeId;
    }
    if (kind == WorkflowNodeFactoryKind::Function)
    {
        const auto ordinal = nextFunctionId_ - 1;
        const ResourceId resource{"workflow.function.visual." +
            std::to_string(ordinal)};
        if (!RegisterFunctionWorkflowNode(runtime_, instanceStore_, nodeId,
            resource, "Function", "Function " + std::to_string(ordinal)))
            return std::nullopt;
        presentations_.emplace(nodeId,
            NodePresentation{nodeId, worldPosition, 190.0, 110.0});
        return nodeId;
    }
    if (kind == WorkflowNodeFactoryKind::Style ||
        kind == WorkflowNodeFactoryKind::Animation ||
        kind == WorkflowNodeFactoryKind::StatisticalAnalysis)
    {
        const bool style = kind == WorkflowNodeFactoryKind::Style;
        const bool animation = kind == WorkflowNodeFactoryKind::Animation;
        const auto ordinal = style ? nextStyleId_ - 1 : animation
            ? nextAnimationId_ - 1 : nextStatisticalAnalysisId_ - 1;
        const std::string label = style ? "Style" : animation
            ? "Animation" : "Statistical Analysis";
        if (!RegisterVisualModifierWorkflowNode(runtime_, nodeId,
            style ? VisualModifierKind::Style : animation
                ? VisualModifierKind::Animation
                : VisualModifierKind::StatisticalAnalysis,
            label, label + " " + std::to_string(ordinal)))
            return std::nullopt;
        presentations_.emplace(nodeId,
            NodePresentation{nodeId, worldPosition, 190.0, 100.0});
        return nodeId;
    }
    WorkflowNode node(nodeId, kind == WorkflowNodeFactoryKind::Data
        ? "data" : "chart", kind == WorkflowNodeFactoryKind::Data
        ? "Data" : "Chart", kind == WorkflowNodeFactoryKind::Data
        ? "Data " + std::to_string(nextDataId_ - 1)
        : "Chart " + std::to_string(nextChartId_ - 1));
    if (kind == WorkflowNodeFactoryKind::Data)
    {
        if (!node.SetDataReference(DataReference{
            ResourceId{"workflow.resource." + std::to_string(nextDataId_ - 1)},
            ValueType::Series}) ||
            !node.AddPort({PortId{"series.out"}, nodeId, PortDirection::Output,
                ValueType::Series, false, ConnectionCardinality::Multiple}))
            return std::nullopt;
    }
    else return std::nullopt;

    if (runtime_.AddNode(std::move(node)) != NodeAddError::None)
        return std::nullopt;
    const InstanceStateError stateResult = kind == WorkflowNodeFactoryKind::Data
        ? instanceStore_.RegisterDataNode(nodeId,
            ResourceId{"workflow.resource." + std::to_string(nextDataId_ - 1)})
        : instanceStore_.RegisterVisualNode(nodeId);
    if (stateResult != InstanceStateError::None)
    {
        (void)runtime_.RemoveNode(nodeId);
        return std::nullopt;
    }
    presentations_.emplace(nodeId,
        NodePresentation{nodeId, worldPosition, 190.0, 110.0});
    return nodeId;
}

std::optional<NodeId> WorkflowCanvasModel::CreateDatasetNode(
    DataModel::TypedDataset dataset, WorkflowPoint worldPosition)
{
    if (!IsFinite(worldPosition) || !dataset.IsValid()) return std::nullopt;
    const std::string idText = NextNodeId(WorkflowNodeFactoryKind::Data);
    const NodeId nodeId{idText};
    const auto ordinal = nextDataId_ - 1;
    const ResourceId resource{"workflow.resource." + std::to_string(ordinal)};
    if (!RegisterDatasetWorkflowNode(runtime_, instanceStore_, nodeId,
            resource, std::move(dataset), "Data",
            "Data " + std::to_string(ordinal)))
        return std::nullopt;
    presentations_.emplace(nodeId,
        NodePresentation{nodeId, worldPosition, 190.0, 110.0});
    return nodeId;
}

WorkflowPoint WorkflowCanvasModel::AvailableInsertionPosition(
    WorkflowNodeFactoryKind kind, WorkflowPoint preferred) const noexcept
{
    if (!IsFinite(preferred)) return {};
    double width = 190.0, height = 110.0;
    if (kind == WorkflowNodeFactoryKind::Style ||
        kind == WorkflowNodeFactoryKind::Animation ||
        kind == WorkflowNodeFactoryKind::StatisticalAnalysis ||
        kind == WorkflowNodeFactoryKind::Output)
        height = 100.0;
    else if (kind == WorkflowNodeFactoryKind::MatrixSource ||
        kind == WorkflowNodeFactoryKind::Heatmap ||
        kind == WorkflowNodeFactoryKind::Composite)
        width = 210.0, height = 120.0;
    else if (kind == WorkflowNodeFactoryKind::MatrixOperation)
        width = 220.0, height = 130.0;
    else if (kind == WorkflowNodeFactoryKind::Transition)
        width = 220.0, height = 190.0;
    else if (kind == WorkflowNodeFactoryKind::RelationSampling)
        width = 220.0, height = 120.0;
    else if (kind == WorkflowNodeFactoryKind::DatasetTransformation ||
        kind == WorkflowNodeFactoryKind::DatasetStatistics)
        width = 220.0, height = 120.0;

    const double horizontalStep = width + 24.0;
    const double verticalStep = height + 24.0;
    for (int radius = 0; radius <= 8; ++radius)
    {
        for (int row = -radius; row <= radius; ++row)
            for (int column = -radius; column <= radius; ++column)
            {
                if (radius != 0 && std::max(std::abs(row), std::abs(column)) !=
                        radius)
                    continue;
                const WorkflowPoint candidate{
                    preferred.x + column * horizontalStep,
                    preferred.y + row * verticalStep};
                const WorkflowRect bounds{candidate.x, candidate.y,
                    candidate.x + width, candidate.y + height};
                const bool overlaps = std::any_of(presentations_.begin(),
                    presentations_.end(), [&](const auto& entry)
                    { return WorkflowRectsIntersect(bounds,
                        NodePresentationBounds(entry.second)); });
                if (!overlaps) return candidate;
            }
    }
    return preferred;
}

std::vector<NodeId> WorkflowCanvasModel::CloneNodes(
    const std::vector<NodeId>& nodeIds, WorkflowPoint offset)
{
    std::vector<NodeId> sourceIds;
    for (const auto& nodeId : nodeIds)
    {
        const auto* node = runtime_.Graph().FindNode(nodeId);
        if (node && node->TypeIdentity() != "output" &&
            std::find(sourceIds.begin(), sourceIds.end(), nodeId) == sourceIds.end())
            sourceIds.push_back(nodeId);
    }
    if (sourceIds.empty() || !IsFinite(offset)) return {};

    std::map<NodeId, NodeId> remap;
    std::map<ResourceId, ResourceId> resourceRemap;
    std::vector<NodeId> created;
    for (const auto& sourceId : sourceIds)
    {
        const auto* source = runtime_.Graph().FindNode(sourceId);
        const auto presentation = presentations_.find(sourceId);
        if (!source || presentation == presentations_.end()) return {};
        WorkflowNodeFactoryKind kind;
        if (source->TypeIdentity() == "data") kind = WorkflowNodeFactoryKind::Data;
        else if (source->TypeIdentity() == "chart") kind = WorkflowNodeFactoryKind::Chart;
        else if (source->TypeIdentity() == "function") kind = WorkflowNodeFactoryKind::Function;
        else if (source->TypeIdentity() == "style") kind = WorkflowNodeFactoryKind::Style;
        else if (source->TypeIdentity() == "animation") kind = WorkflowNodeFactoryKind::Animation;
        else if (source->TypeIdentity() == "statistics") kind = WorkflowNodeFactoryKind::StatisticalAnalysis;
        else if (source->TypeIdentity() == "matrix-source") kind = WorkflowNodeFactoryKind::MatrixSource;
        else if (source->TypeIdentity() == "matrix-operation") kind = WorkflowNodeFactoryKind::MatrixOperation;
        else if (source->TypeIdentity() == "heatmap") kind = WorkflowNodeFactoryKind::Heatmap;
        else if (source->TypeIdentity() == "composite") kind = WorkflowNodeFactoryKind::Composite;
        else if (source->TypeIdentity() == "transition") kind = WorkflowNodeFactoryKind::Transition;
        else if (source->TypeIdentity() == "relation-sampling")
            kind = WorkflowNodeFactoryKind::RelationSampling;
        else if (source->TypeIdentity() == "dataset-transform")
            kind = WorkflowNodeFactoryKind::DatasetTransformation;
        else if (source->TypeIdentity() == "dataset-statistics")
            kind = WorkflowNodeFactoryKind::DatasetStatistics;
        else return {};
        const auto* sourceData = source->Data()
            ? instanceStore_.FindData(source->Data()->resourceId) : nullptr;
        const WorkflowPoint clonePosition{
            presentation->second.position.x + offset.x,
            presentation->second.position.y + offset.y};
        const auto* sourceDataset=sourceData?
            instanceStore_.ResolveDataset(*sourceData):nullptr;
        const auto cloned = kind == WorkflowNodeFactoryKind::Data && sourceDataset
            ? CreateDatasetNode(*sourceDataset, clonePosition)
            : CreateNode(kind, clonePosition);
        if (!cloned) return {};
        remap.emplace(sourceId, *cloned);
        created.push_back(*cloned);
        (void)ResizeNode(*cloned, presentation->second.width,
            presentation->second.height);
        (void)runtime_.SetNodeName(*cloned, source->Name());
        if (auto config = instanceStore_.FindDatasetTransformation(sourceId))
            *instanceStore_.FindDatasetTransformation(*cloned) = *config;
        if (auto config = instanceStore_.FindDatasetStatistics(sourceId))
            *instanceStore_.FindDatasetStatistics(*cloned) = *config;
        if (source->Data())
        {
            const auto* clonedData = instanceStore_.FindDataForNode(*cloned);
            if (sourceData && clonedData)
            {
                resourceRemap.emplace(sourceData->resourceId, clonedData->resourceId);
                if(sourceData->datasetId)
                    (void)instanceStore_.BindRegisteredDataset(
                        clonedData->resourceId,*sourceData->datasetId);
                else if (sourceData->RuntimeType()!=ValueType::Dataset)
                    (void)instanceStore_.SetData(
                        clonedData->resourceId, sourceData->series);
                if (sourceData->editorSnapshot.has_value())
                    (void)instanceStore_.SetDataEditorSnapshot(
                        clonedData->resourceId, sourceData->editorSnapshot);
            }
        }
        if (const auto* visual = instanceStore_.FindVisual(sourceId))
        {
            (void)instanceStore_.SetChartState(*cloned, visual->chart);
            (void)instanceStore_.SetStyleState(*cloned, visual->style);
            (void)instanceStore_.SetAnimationState(*cloned, visual->animation);
            (void)instanceStore_.SetDatasetChartMapping(*cloned,
                visual->datasetChartMapping);
            if (visual->editorSnapshot.has_value())
                (void)instanceStore_.SetVisualEditorSnapshot(*cloned, visual->editorSnapshot);
            if (!visual->mathematicalRelation.empty())
                (void)instanceStore_.SetVisualMathematicalRelation(
                    *cloned, visual->mathematicalRelation);
            if (visual->dataBinding)
            {
                const auto found = resourceRemap.find(visual->dataBinding->resourceId);
                if (found != resourceRemap.end())
                    (void)instanceStore_.BindVisualData(*cloned, found->second);
            }
        }
        if (const auto* transition = instanceStore_.FindTransition(sourceId))
        {
            auto copied = *transition;
            copied.nodeId = *cloned;
            (void)instanceStore_.SetTransitionState(*cloned, std::move(copied));
        }
        if (const auto sourceSampling = FindRelationSamplingState(sourceId))
        {
            const auto targetSampling = FindRelationSamplingState(*cloned);
            if (targetSampling) *targetSampling = *sourceSampling;
        }
        if (const auto* matrixSource = instanceStore_.FindMatrixSource(sourceId))
            (void)MatrixSourceController(*cloned, instanceStore_, runtime_)
                .Import(matrixSource->matrix, matrixSource->importedOneDimensional);
        if (const auto* matrix = instanceStore_.FindMatrix(sourceId))
        {
            MatrixNodeController controller(*cloned, instanceStore_, runtime_);
            if (matrix->localB) (void)controller.SetLocalB(*matrix->localB);
            (void)controller.SetOperation(matrix->history.CurrentStep().operation);
        }
    }
    for (const auto& [connectionId, connection] : runtime_.Graph().Connections())
    {
        const auto source = remap.find(connection.sourceNodeId);
        const auto target = remap.find(connection.targetNodeId);
        if (source == remap.end() || target == remap.end()) continue;
        if (!BeginConnectionDrag(source->second, connection.sourcePortId))
        {
            for (const auto& createdId : created) (void)DeleteNode(createdId);
            return {};
        }
        const auto result = CompleteConnectionDrag(target->second,
            connection.targetPortId);
        if (!result.IsValid())
        {
            for (const auto& createdId : created) (void)DeleteNode(createdId);
            return {};
        }
        for (const auto& [newId, clonedConnection] : runtime_.Graph().Connections())
            if (clonedConnection.sourceNodeId == source->second &&
                clonedConnection.targetNodeId == target->second &&
                clonedConnection.sourcePortId == connection.sourcePortId &&
                clonedConnection.targetPortId == connection.targetPortId)
            {
                (void)SetConnectionStyle(newId, ConnectionStyle(connectionId));
                const auto route = ConnectionRoute(connectionId);
                if (route.curve || route.orthogonal)
                {
                    auto copied = route;
                    if (copied.curve)
                        for (auto& segment : copied.curve->segments)
                        {
                            segment.control1.x += offset.x;
                            segment.control1.y += offset.y;
                            segment.control2.x += offset.x;
                            segment.control2.y += offset.y;
                            segment.endAnchor.x += offset.x;
                            segment.endAnchor.y += offset.y;
                        }
                    if (copied.orthogonal)
                        for (auto& point : copied.orthogonal->interiorPoints)
                        {
                            point.x += offset.x;
                            point.y += offset.y;
                        }
                    (void)SetConnectionRoutePresentation(newId, std::move(copied));
                }
                break;
            }
    }
    return created;
}

bool WorkflowCanvasModel::SelectNode(const NodeId& nodeId)
{
    return session_.SetActiveNode(nodeId).IsSuccess();
}

bool WorkflowCanvasModel::MoveNode(
    const NodeId& nodeId, WorkflowPoint worldDelta)
{
    if (!IsFinite(worldDelta)) return false;
    const auto found = presentations_.find(nodeId);
    if (found == presentations_.end()) return false;
    found->second.position.x += worldDelta.x;
    found->second.position.y += worldDelta.y;
    return true;
}

bool WorkflowCanvasModel::ResizeNode(
    const NodeId& nodeId, double width, double height)
{
    const auto found = presentations_.find(nodeId);
    if (found == presentations_.end() || !std::isfinite(width) ||
        !std::isfinite(height)) return false;
    std::size_t inputs = 0, outputs = 0;
    if (const WorkflowNode* node = runtime_.Graph().FindNode(nodeId))
        for (const auto& port : node->Ports())
            (port.direction == PortDirection::Input ? inputs : outputs)++;
    const std::size_t busiestSide = (std::max)(inputs, outputs);
    const double contentMinimumHeight = busiestSide <= 1
        ? NodePresentation::kMinimumHeight
        : (std::max)(NodePresentation::kMinimumHeight,
            68.0 + static_cast<double>(busiestSide) * 14.0);
    found->second.width = std::clamp(width, NodePresentation::kMinimumWidth,
        NodePresentation::kMaximumWidth);
    found->second.height = std::clamp(height, contentMinimumHeight,
        NodePresentation::kMaximumHeight);
    return true;
}

std::optional<WorkflowSectionId> WorkflowCanvasModel::CreateSection(
    WorkflowPoint worldPosition)
{
    if (!IsFinite(worldPosition)) return std::nullopt;
    WorkflowSectionId id{"workflow.section." + std::to_string(nextSectionId_++)};
    const std::string title = "Section " + std::to_string(nextSectionId_ - 1);
    sections_.emplace(id, WorkflowSectionPresentation{id, worldPosition,
        WorkflowSectionPresentation::kDefaultWidth,
        WorkflowSectionPresentation::kDefaultHeight, title, {}});
    return id;
}

bool WorkflowCanvasModel::MoveSection(
    const WorkflowSectionId& sectionId, WorkflowPoint worldDelta)
{
    if (!IsFinite(worldDelta)) return false;
    const auto found = sections_.find(sectionId);
    if (found == sections_.end()) return false;
    found->second.position.x += worldDelta.x;
    found->second.position.y += worldDelta.y;
    for (const auto& member : found->second.members)
        (void)MoveNode(member, worldDelta);
    return true;
}

bool WorkflowCanvasModel::ResizeSection(
    const WorkflowSectionId& sectionId, double width, double height)
{
    const auto found = sections_.find(sectionId);
    if (found == sections_.end() || !std::isfinite(width) ||
        !std::isfinite(height)) return false;
    found->second.width = std::clamp(width,
        WorkflowSectionPresentation::kMinimumWidth,
        WorkflowSectionPresentation::kMaximumWidth);
    found->second.height = std::clamp(height,
        WorkflowSectionPresentation::kMinimumHeight,
        WorkflowSectionPresentation::kMaximumHeight);
    return true;
}

bool WorkflowCanvasModel::RenameSection(
    const WorkflowSectionId& sectionId, std::string title)
{
    if (!HasVisibleText(title)) return false;
    const auto found = sections_.find(sectionId);
    if (found == sections_.end()) return false;
    found->second.title = std::move(title);
    return true;
}

bool WorkflowCanvasModel::SetSectionStyle(
    const WorkflowSectionId& sectionId, WorkflowSectionStyle style)
{
    const auto found = sections_.find(sectionId);
    if (found == sections_.end() || !IsValidSectionStyle(style)) return false;
    found->second.style = style;
    return true;
}

bool WorkflowCanvasModel::DeleteSection(const WorkflowSectionId& sectionId)
{
    return sections_.erase(sectionId) != 0;
}

bool WorkflowCanvasModel::AddNodesToSection(
    const WorkflowSectionId& sectionId, const std::vector<NodeId>& nodeIds)
{
    const auto found = sections_.find(sectionId);
    if (found == sections_.end()) return false;
    for (const auto& nodeId : nodeIds)
        if (!presentations_.contains(nodeId)) return false;
    for (auto& [otherId, section] : sections_)
    {
        (void)otherId;
        for (const auto& nodeId : nodeIds) section.members.erase(nodeId);
    }
    found->second.members.insert(nodeIds.begin(), nodeIds.end());
    return !nodeIds.empty();
}

bool WorkflowCanvasModel::RemoveNodeFromSection(
    const WorkflowSectionId& sectionId, const NodeId& nodeId)
{
    const auto found = sections_.find(sectionId);
    return found != sections_.end() && found->second.members.erase(nodeId) != 0;
}

std::optional<WorkflowSectionId> WorkflowCanvasModel::SectionForNode(
    const NodeId& nodeId) const
{
    for (const auto& [sectionId, section] : sections_)
        if (section.members.contains(nodeId)) return sectionId;
    return std::nullopt;
}

bool WorkflowCanvasModel::FitSectionToContents(
    const WorkflowSectionId& sectionId, double padding, double titleHeight)
{
    const auto found = sections_.find(sectionId);
    if (found == sections_.end() || !std::isfinite(padding) || padding < 0.0 ||
        !std::isfinite(titleHeight) || titleHeight < 0.0 ||
        found->second.members.empty()) return false;
    std::optional<WorkflowRect> bounds;
    for (const auto& nodeId : found->second.members)
    {
        const auto node = presentations_.find(nodeId);
        if (node != presentations_.end())
            bounds = UnionWorkflowBounds(bounds, NodePresentationBounds(node->second));
    }
    if (!bounds) return false;
    found->second.position = {bounds->left - padding,
        bounds->top - padding - titleHeight};
    return ResizeSection(sectionId,
        bounds->right - bounds->left + padding * 2.0,
        bounds->bottom - bounds->top + padding * 2.0 + titleHeight);
}

bool WorkflowCanvasModel::SetSectionCollapsed(
    const WorkflowSectionId& sectionId, bool collapsed)
{
    const auto found = sections_.find(sectionId);
    if (found == sections_.end()) return false;
    found->second.collapsed = collapsed;
    return true;
}

std::optional<WorkflowSectionId> WorkflowCanvasModel::MergeSections(
    const std::vector<WorkflowSectionId>& sectionIds)
{
    std::vector<WorkflowSectionId> unique;
    for (const auto& id : sectionIds)
        if (sections_.contains(id) &&
            std::find(unique.begin(), unique.end(), id) == unique.end())
            unique.push_back(id);
    if (unique.size() < 2) return std::nullopt;
    std::optional<WorkflowRect> bounds;
    std::set<NodeId> members;
    for (const auto& id : unique)
    {
        const auto& section = sections_.at(id);
        bounds = UnionWorkflowBounds(bounds, SectionPresentationBounds(section));
        members.insert(section.members.begin(), section.members.end());
    }
    if (!bounds) return std::nullopt;
    const auto merged = CreateSection({bounds->left, bounds->top});
    if (!merged) return std::nullopt;
    auto& destination = sections_.at(*merged);
    destination.width = bounds->right - bounds->left;
    destination.height = bounds->bottom - bounds->top;
    destination.members = std::move(members);
    destination.title = sections_.at(unique.front()).title;
    destination.style = sections_.at(unique.front()).style;
    destination.collapsed = std::all_of(unique.begin(), unique.end(),
        [&](const WorkflowSectionId& id) { return sections_.at(id).collapsed; });
    for (const auto& id : unique) sections_.erase(id);
    return merged;
}

bool WorkflowCanvasModel::IsNodeVisible(const NodeId& nodeId) const noexcept
{
    const auto section = SectionForNode(nodeId);
    return !section || !sections_.at(*section).collapsed;
}

bool WorkflowCanvasModel::RenameNode(const NodeId& nodeId, std::string name)
{
    if (!HasVisibleText(name)) return false;
    return runtime_.SetNodeName(nodeId, std::move(name));
}

bool WorkflowCanvasModel::DeleteNode(const NodeId& nodeId)
{
    std::vector<std::pair<NodeId, ConnectionId>> compositeElements;
    for (const auto& [id, connection] : runtime_.Graph().Connections())
    {
        const WorkflowNode* target = runtime_.Graph().FindNode(connection.targetNodeId);
        if (target && target->TypeIdentity() == "composite" &&
            (connection.sourceNodeId == nodeId || connection.targetNodeId == nodeId))
            compositeElements.emplace_back(connection.targetNodeId, id);
    }
    std::vector<std::pair<NodeId, PortId>> affected;
    for (const auto& [id, connection] : runtime_.Graph().Connections())
    {
        (void)id;
        if (connection.sourceNodeId == nodeId)
            affected.emplace_back(connection.targetNodeId, connection.targetPortId);
    }
    if (!runtime_.RemoveNode(nodeId)) return false;
    for (auto iterator = connectionStyles_.begin();
        iterator != connectionStyles_.end();)
    {
        if (!runtime_.Graph().FindConnection(iterator->first))
            iterator = connectionStyles_.erase(iterator);
        else ++iterator;
    }
    for (auto iterator = connectionRoutes_.begin();
        iterator != connectionRoutes_.end();)
    {
        if (!runtime_.Graph().FindConnection(iterator->first))
            iterator = connectionRoutes_.erase(iterator);
        else ++iterator;
    }
    for (const auto& [composite, connection] : compositeElements)
        if (composite != nodeId)
            (void)instanceStore_.RemoveCompositeElement(composite, connection);
    for (const auto& [target, port] : affected)
    {
        const WorkflowNode* targetNode = runtime_.Graph().FindNode(target);
        if (targetNode && targetNode->TypeIdentity() == "matrix-source" &&
            port == kMatrixSourceDataInputPortId)
            (void)MatrixSourceController(target, instanceStore_, runtime_)
                .ClearDataSource();
        else if (targetNode && targetNode->TypeIdentity() == "heatmap" &&
            port == kHeatmapMatrixInputPortId)
            (void)instanceStore_.ClearVisualMatrixBinding(target);
    }
    (void)instanceStore_.RemoveNode(nodeId);
    presentations_.erase(nodeId);
    for (auto& [sectionId, section] : sections_)
    {
        (void)sectionId;
        section.members.erase(nodeId);
    }
    if (connectionOrigin_ && connectionOrigin_->nodeId == nodeId)
        connectionOrigin_.reset();
    session_.Reconcile();
    return true;
}

bool WorkflowCanvasModel::HasOutputNode() const noexcept
{
    return std::any_of(runtime_.Graph().Nodes().begin(),
        runtime_.Graph().Nodes().end(), [](const auto& entry)
        {
            return entry.second.TypeIdentity() == "output";
        });
}

bool WorkflowCanvasModel::BeginConnectionDrag(
    const NodeId& nodeId, const PortId& portId)
{
    const WorkflowNode* node = runtime_.Graph().FindNode(nodeId);
    const PortDescriptor* port = node ? node->FindPort(portId) : nullptr;
    if (!port || port->direction != PortDirection::Output) return false;
    connectionOrigin_ = ConnectionOrigin{nodeId, portId};
    return true;
}

ConnectionValidation WorkflowCanvasModel::CompleteConnectionDrag(
    const NodeId& nodeId, const PortId& portId)
{
    if (!connectionOrigin_)
        return {ConnectionError::MalformedId};
    const ConnectionOrigin origin = *connectionOrigin_;
    connectionOrigin_.reset();
    const ConnectionId connectionId{NextConnectionId()};
    const ConnectionValidation result = runtime_.AddConnection({
        connectionId, origin.nodeId, origin.portId,
        nodeId, portId});
    if (!result.IsValid()) return result;
    const WorkflowNode* targetNode = runtime_.Graph().FindNode(nodeId);
    if (targetNode && targetNode->TypeIdentity() == "matrix-source")
    {
        const DataResourceState* source = instanceStore_.FindDataForNode(origin.nodeId);
        if (!source || !MatrixSourceController(nodeId, instanceStore_, runtime_)
            .BindDataSource(source->resourceId))
        {
            (void)runtime_.RemoveConnection(connectionId);
            return {ConnectionError::IncompatibleDataType};
        }
    }
    else if (targetNode && targetNode->TypeIdentity() == "heatmap")
    {
        const WorkflowNode* source = runtime_.Graph().FindNode(origin.nodeId);
        if (!source || !source->Data() || source->Data()->type != ValueType::Matrix ||
            instanceStore_.BindVisualMatrix(nodeId, source->Data()->resourceId) !=
                InstanceStateError::None)
        {
            (void)runtime_.RemoveConnection(connectionId);
            return {ConnectionError::IncompatibleDataType};
        }
    }
    else if (targetNode && targetNode->TypeIdentity() == "chart" &&
        portId == kChartDatasetInputPortId)
    {
        // Dataset is an evaluated runtime payload. The Chart owns only its
        // stable mapping and a resource identity binding; it never stores a
        // duplicate Dataset.  The binding lets transient analysis specs be
        // resolved by every consumer of the same canonical resource.
        const DataResourceState* source =
            instanceStore_.FindDataForNode(origin.nodeId);
        if (source && (source->RuntimeType() != ValueType::Dataset ||
            instanceStore_.BindVisualData(nodeId, source->resourceId) !=
                InstanceStateError::None))
        {
            (void)runtime_.RemoveConnection(connectionId);
            return {ConnectionError::IncompatibleDataType};
        }
        // Derived Dataset producers (transformation/relation sampling) own no
        // DataResourceState. Their immutable RuntimeValue is consumed directly;
        // the Chart retains only its consumer-owned mapping.
    }
    else if (targetNode && (targetNode->TypeIdentity() == "chart" ||
        targetNode->TypeIdentity() == "visual"))
    {
        const DataResourceState* source =
            instanceStore_.FindDataForNode(origin.nodeId);
        if (!source || instanceStore_.BindVisualData(nodeId, source->resourceId) !=
            InstanceStateError::None)
        {
            (void)runtime_.RemoveConnection(connectionId);
            return {ConnectionError::IncompatibleDataType};
        }
    }
    else if (targetNode && targetNode->TypeIdentity() == "composite")
    {
        const WorkflowNode* sourceNode = runtime_.Graph().FindNode(origin.nodeId);
        if (!sourceNode || sourceNode->TypeIdentity() == "composite" ||
            instanceStore_.AddCompositeElement(nodeId, connectionId,
                origin.nodeId) != InstanceStateError::None)
        {
            (void)runtime_.RemoveConnection(connectionId);
            return {ConnectionError::IncompatibleDataType};
        }
    }
    return result;
}

void WorkflowCanvasModel::CancelConnectionDrag() noexcept
{
    connectionOrigin_.reset();
}

bool WorkflowCanvasModel::IsConnectionDragActive() const noexcept
{
    return connectionOrigin_.has_value();
}

bool WorkflowCanvasModel::Disconnect(const ConnectionId& connectionId)
{
    const WorkflowConnection* connection =
        runtime_.Graph().FindConnection(connectionId);
    if (!connection) return false;
    const NodeId target = connection->targetNodeId;
    const PortId targetPort = connection->targetPortId;
    if (!runtime_.RemoveConnection(connectionId)) return false;
    connectionStyles_.erase(connectionId);
    connectionRoutes_.erase(connectionId);
    const WorkflowNode* targetNode = runtime_.Graph().FindNode(target);
    if (targetNode && targetNode->TypeIdentity() == "matrix-source" &&
        targetPort == kMatrixSourceDataInputPortId)
        (void)MatrixSourceController(target, instanceStore_, runtime_)
            .ClearDataSource();
    else if (targetNode && targetNode->TypeIdentity() == "heatmap" &&
        targetPort == kHeatmapMatrixInputPortId)
        (void)instanceStore_.ClearVisualMatrixBinding(target);
    else if (targetNode && targetNode->TypeIdentity() == "composite")
        (void)instanceStore_.RemoveCompositeElement(target, connectionId);
    else if (instanceStore_.FindVisual(target) &&
        (targetPort == kChartSeriesInputPortId ||
            targetPort == kChartDatasetInputPortId))
        (void)instanceStore_.ClearVisualDataBinding(target);
    return true;
}

WorkflowConnectionStyle WorkflowCanvasModel::ConnectionStyle(
    const ConnectionId& connectionId) const noexcept
{
    const auto found = connectionStyles_.find(connectionId);
    return found == connectionStyles_.end()
        ? WorkflowConnectionStyle::Curve : found->second;
}

bool WorkflowCanvasModel::SetConnectionStyle(const ConnectionId& connectionId,
    WorkflowConnectionStyle style)
{
    if (!runtime_.Graph().FindConnection(connectionId)) return false;
    if (style == WorkflowConnectionStyle::Curve)
        connectionStyles_.erase(connectionId);
    else
        connectionStyles_[connectionId] = style;
    return true;
}

EdgeRoutePresentation WorkflowCanvasModel::ConnectionRoute(
    const ConnectionId& connectionId) const noexcept
{
    const auto found = connectionRoutes_.find(connectionId);
    return found == connectionRoutes_.end() ? EdgeRoutePresentation{} : found->second;
}

bool WorkflowCanvasModel::SetConnectionManualRoute(
    const ConnectionId& connectionId,
    std::array<WorkflowPoint, 2> controlPoints)
{
    if (!runtime_.Graph().FindConnection(connectionId) ||
        !std::isfinite(controlPoints[0].x) || !std::isfinite(controlPoints[0].y) ||
        !std::isfinite(controlPoints[1].x) || !std::isfinite(controlPoints[1].y))
        return false;
    EdgeRoutePresentation route;
    route.mode = EdgeRouteMode::Manual;
    route.curve.emplace().segments.push_back(
        {controlPoints[0], controlPoints[1], {}});
    return SetConnectionRoutePresentation(connectionId, std::move(route));
}

bool WorkflowCanvasModel::SetConnectionRoutePresentation(
    const ConnectionId& connectionId, EdgeRoutePresentation presentation)
{
    if (!runtime_.Graph().FindConnection(connectionId)) return false;
    if (presentation.mode == EdgeRouteMode::Manual)
    {
        const auto style = ConnectionStyle(connectionId);
        if ((style == WorkflowConnectionStyle::Curve && !presentation.curve) ||
            (style == WorkflowConnectionStyle::Orthogonal && !presentation.orthogonal))
            return false;
    }
    const auto finite = [](WorkflowPoint point)
    { return std::isfinite(point.x) && std::isfinite(point.y); };
    if (presentation.curve)
    {
        if (presentation.curve->segments.empty()) return false;
        for (const auto& segment : presentation.curve->segments)
            if (!finite(segment.control1) || !finite(segment.control2) ||
                !finite(segment.endAnchor)) return false;
    }
    if (presentation.orthogonal)
    {
        if (presentation.orthogonal->interiorPoints.size() < 2) return false;
        for (const auto& point : presentation.orthogonal->interiorPoints)
            if (!finite(point)) return false;
    }
    connectionRoutes_[connectionId] = std::move(presentation);
    return true;
}

bool WorkflowCanvasModel::ResetConnectionRoute(const ConnectionId& connectionId)
{
    if (!runtime_.Graph().FindConnection(connectionId)) return false;
    const auto found = connectionRoutes_.find(connectionId);
    if (found != connectionRoutes_.end()) found->second.mode = EdgeRouteMode::Auto;
    return true;
}

std::optional<WorkflowRect> WorkflowCanvasModel::SelectionBounds(
    const std::vector<NodeId>& nodeIds) const noexcept
{
    std::optional<WorkflowRect> bounds;
    for (const auto& id : nodeIds)
    {
        const auto found = presentations_.find(id);
        if (found != presentations_.end() && IsNodeVisible(id))
            bounds = UnionWorkflowBounds(bounds, NodePresentationBounds(found->second));
    }
    return bounds;
}

bool WorkflowCanvasModel::AlignNodes(const std::vector<NodeId>& nodeIds,
    WorkflowAlignment alignment)
{
    const auto bounds = SelectionBounds(nodeIds);
    if (!bounds || nodeIds.size() < 2) return false;
    for (const auto& id : nodeIds)
    {
        const auto found = presentations_.find(id);
        if (found == presentations_.end() || !IsNodeVisible(id)) continue;
        auto& item = found->second;
        switch (alignment)
        {
        case WorkflowAlignment::Left: item.position.x = bounds->left; break;
        case WorkflowAlignment::HorizontalCenter:
            item.position.x = (bounds->left + bounds->right - item.width) * 0.5; break;
        case WorkflowAlignment::Right: item.position.x = bounds->right - item.width; break;
        case WorkflowAlignment::Top: item.position.y = bounds->top; break;
        case WorkflowAlignment::VerticalCenter:
            item.position.y = (bounds->top + bounds->bottom - item.height) * 0.5; break;
        case WorkflowAlignment::Bottom: item.position.y = bounds->bottom - item.height; break;
        }
    }
    return true;
}

bool WorkflowCanvasModel::DistributeNodes(const std::vector<NodeId>& nodeIds,
    WorkflowDistribution distribution)
{
    std::vector<NodePresentation*> items;
    for (const auto& id : nodeIds)
    {
        const auto found = presentations_.find(id);
        if (found != presentations_.end() && IsNodeVisible(id))
            items.push_back(&found->second);
    }
    if (items.size() < 3) return false;
    const bool horizontal = distribution == WorkflowDistribution::Horizontal;
    std::sort(items.begin(), items.end(), [&](const auto* left, const auto* right)
    {
        return horizontal ? left->position.x < right->position.x
            : left->position.y < right->position.y;
    });
    const double first = horizontal ? items.front()->position.x : items.front()->position.y;
    const double last = horizontal ? items.back()->position.x : items.back()->position.y;
    const double step = (last - first) / static_cast<double>(items.size() - 1);
    for (std::size_t index = 1; index + 1 < items.size(); ++index)
        if (horizontal) items[index]->position.x = first + step * index;
        else items[index]->position.y = first + step * index;
    return true;
}

bool WorkflowCanvasModel::FitSelection(const std::vector<NodeId>& nodeIds,
    double screenWidth, double screenHeight, double padding) noexcept
{
    const auto bounds = SelectionBounds(nodeIds);
    if (!bounds || !std::isfinite(screenWidth) || !std::isfinite(screenHeight) ||
        screenWidth <= padding * 2.0 || screenHeight <= padding * 2.0) return false;
    const double width = (std::max)(bounds->right - bounds->left, 1.0);
    const double height = (std::max)(bounds->bottom - bounds->top, 1.0);
    const double zoom = std::clamp((std::min)(
        (screenWidth - padding * 2.0) / width,
        (screenHeight - padding * 2.0) / height),
        WorkflowViewport::kMinimumZoom, WorkflowViewport::kMaximumZoom);
    viewport_.SetView({padding - bounds->left * zoom +
        (screenWidth - padding * 2.0 - width * zoom) * 0.5,
        padding - bounds->top * zoom +
        (screenHeight - padding * 2.0 - height * zoom) * 0.5}, zoom);
    return true;
}

std::size_t WorkflowCanvasModel::DisconnectAll(const NodeId& nodeId)
{
    std::vector<ConnectionId> connected;
    for (const auto& [connectionId, connection] : runtime_.Graph().Connections())
        if (connection.sourceNodeId == nodeId || connection.targetNodeId == nodeId)
            connected.push_back(connectionId);
    for (const ConnectionId& connectionId : connected)
        (void)Disconnect(connectionId);
    return connected.size();
}

std::optional<WorkflowRect> WorkflowCanvasModel::ContentBounds() const noexcept
{
    std::optional<WorkflowRect> bounds;
    for (const auto& [nodeId, presentation] : presentations_)
    {
        if (IsNodeVisible(nodeId))
            bounds = UnionWorkflowBounds(bounds, NodePresentationBounds(presentation));
    }
    for (const auto& [sectionId, section] : sections_)
    {
        (void)sectionId;
        bounds = UnionWorkflowBounds(bounds, SectionPresentationBounds(section));
    }
    return bounds;
}

bool WorkflowCanvasModel::FitAll(
    double screenWidth, double screenHeight, double padding) noexcept
{
    const auto bounds = ContentBounds();
    if (!bounds || !std::isfinite(screenWidth) || !std::isfinite(screenHeight) ||
        !std::isfinite(padding) || screenWidth <= padding * 2.0 ||
        screenHeight <= padding * 2.0) return false;
    const double contentWidth = std::max(bounds->right - bounds->left, 1.0);
    const double contentHeight = std::max(bounds->bottom - bounds->top, 1.0);
    const double zoom = std::clamp(std::min(
        (screenWidth - padding * 2.0) / contentWidth,
        (screenHeight - padding * 2.0) / contentHeight),
        WorkflowViewport::kMinimumZoom, WorkflowViewport::kMaximumZoom);
    viewport_.SetView({padding - bounds->left * zoom,
        padding - bounds->top * zoom}, zoom);
    return true;
}

std::string WorkflowCanvasModel::NextNodeId(WorkflowNodeFactoryKind kind)
{
    if (kind == WorkflowNodeFactoryKind::Data)
        return "workflow.data." + std::to_string(nextDataId_++);
    if (kind == WorkflowNodeFactoryKind::Chart)
        return "workflow.chart." + std::to_string(nextChartId_++);
    if (kind == WorkflowNodeFactoryKind::Function)
        return "workflow.function." + std::to_string(nextFunctionId_++);
    if (kind == WorkflowNodeFactoryKind::Style)
        return "workflow.style." + std::to_string(nextStyleId_++);
    if (kind == WorkflowNodeFactoryKind::Animation)
        return "workflow.animation." + std::to_string(nextAnimationId_++);
    if (kind == WorkflowNodeFactoryKind::StatisticalAnalysis)
        return "workflow.statistics." +
            std::to_string(nextStatisticalAnalysisId_++);
    if (kind == WorkflowNodeFactoryKind::MatrixSource)
        return "workflow.matrix.source." + std::to_string(nextMatrixSourceId_++);
    if (kind == WorkflowNodeFactoryKind::MatrixOperation)
        return "workflow.matrix.operation." + std::to_string(nextMatrixOperationId_++);
    if (kind == WorkflowNodeFactoryKind::Heatmap)
        return "workflow.heatmap." + std::to_string(nextHeatmapId_++);
    if (kind == WorkflowNodeFactoryKind::Composite)
        return "workflow.composite." + std::to_string(nextCompositeId_++);
    if (kind == WorkflowNodeFactoryKind::Transition)
        return "workflow.transition." + std::to_string(nextTransitionId_++);
    if (kind == WorkflowNodeFactoryKind::RelationSampling)
        return "workflow.relation.sampling." +
            std::to_string(nextRelationSamplingId_++);
    if (kind == WorkflowNodeFactoryKind::DatasetTransformation)
        return "workflow.dataset.transform." +
            std::to_string(nextDatasetTransformationId_++);
    if (kind == WorkflowNodeFactoryKind::DatasetStatistics)
        return "workflow.dataset.statistics." +
            std::to_string(nextDatasetStatisticsId_++);
    return "workflow.output." + std::to_string(nextOutputId_++);
}

std::string WorkflowCanvasModel::NextConnectionId()
{
    return "workflow.connection." + std::to_string(nextConnectionId_++);
}
}
