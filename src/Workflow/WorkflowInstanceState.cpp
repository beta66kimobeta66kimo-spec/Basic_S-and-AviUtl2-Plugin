#include "Workflow/WorkflowInstanceState.h"


#include <utility>
#include <algorithm>
#include <cmath>
#include <set>

namespace Workflow
{
WorkflowInstanceStore::WorkflowInstanceStore(
    const WorkflowInstanceStore& other)
{
    *this = other;
}

WorkflowInstanceStore& WorkflowInstanceStore::operator=(
    const WorkflowInstanceStore& other)
{
    if (this == &other) return *this;
    dataResources_ = other.dataResources_;
    datasetResolver_ = other.datasetResolver_;
    revisionResolver_ = other.revisionResolver_;
    dataNodeResources_ = other.dataNodeResources_;
    visualInstances_ = other.visualInstances_;
    matrixInstances_ = other.matrixInstances_;
    matrixSourceInstances_ = other.matrixSourceInstances_;
    matrixResourceNodes_ = other.matrixResourceNodes_;
    compositeInstances_ = other.compositeInstances_;
    transitionInstances_ = other.transitionInstances_;
    relationSamplingInstances_.clear();
    for (const auto& [id, state] : other.relationSamplingInstances_)
        relationSamplingInstances_.emplace(id,
            state ? std::make_shared<RelationSamplingNodeState>(*state)
                  : std::shared_ptr<RelationSamplingNodeState>{});
    datasetTransformationInstances_.clear();
    for (const auto& [id, state] : other.datasetTransformationInstances_)
        datasetTransformationInstances_.emplace(id,
            state ? std::make_shared<DatasetTransformationNodeState>(*state)
                  : std::shared_ptr<DatasetTransformationNodeState>{});
    datasetStatisticsInstances_.clear();
    for (const auto& [id, state] : other.datasetStatisticsInstances_)
        datasetStatisticsInstances_.emplace(id,
            state ? std::make_shared<DatasetStatisticsNodeState>(*state)
                  : std::shared_ptr<DatasetStatisticsNodeState>{});
    return *this;
}

bool WorkflowInstanceStore::RestorePersistentStateFrom(
    const WorkflowInstanceStore& source)
{
    if (dataResources_.size() != source.dataResources_.size() ||
        dataNodeResources_.size() != source.dataNodeResources_.size() ||
        visualInstances_.size() != source.visualInstances_.size() ||
        matrixInstances_.size() != source.matrixInstances_.size() ||
        matrixSourceInstances_.size() != source.matrixSourceInstances_.size() ||
        compositeInstances_.size() != source.compositeInstances_.size() ||
        transitionInstances_.size() != source.transitionInstances_.size() ||
        relationSamplingInstances_.size() !=
            source.relationSamplingInstances_.size() ||
        datasetTransformationInstances_.size() !=
            source.datasetTransformationInstances_.size() ||
        datasetStatisticsInstances_.size() !=
            source.datasetStatisticsInstances_.size())
        return false;
    const auto sameKeys = [](const auto& left, const auto& right)
    {
        return std::equal(left.begin(), left.end(), right.begin(), right.end(),
            [](const auto& a, const auto& b) { return a.first == b.first; });
    };
    if (!sameKeys(dataResources_, source.dataResources_) ||
        !sameKeys(dataNodeResources_, source.dataNodeResources_) ||
        !sameKeys(visualInstances_, source.visualInstances_) ||
        !sameKeys(matrixInstances_, source.matrixInstances_) ||
        !sameKeys(matrixSourceInstances_, source.matrixSourceInstances_) ||
        !sameKeys(compositeInstances_, source.compositeInstances_) ||
        !sameKeys(transitionInstances_, source.transitionInstances_) ||
        !sameKeys(relationSamplingInstances_, source.relationSamplingInstances_) ||
        !sameKeys(datasetTransformationInstances_,
            source.datasetTransformationInstances_) ||
        !sameKeys(datasetStatisticsInstances_, source.datasetStatisticsInstances_))
        return false;

    dataResources_ = source.dataResources_;
    dataNodeResources_ = source.dataNodeResources_;
    visualInstances_ = source.visualInstances_;
    matrixInstances_ = source.matrixInstances_;
    matrixSourceInstances_ = source.matrixSourceInstances_;
    matrixResourceNodes_ = source.matrixResourceNodes_;
    compositeInstances_ = source.compositeInstances_;
    transitionInstances_ = source.transitionInstances_;
    for (auto& [id, destination] : relationSamplingInstances_)
    {
        const auto found = source.relationSamplingInstances_.find(id);
        if (!destination || found == source.relationSamplingInstances_.end() ||
            !found->second) return false;
        *destination = *found->second;
    }
    for (auto& [id, destination] : datasetTransformationInstances_)
    {
        const auto found = source.datasetTransformationInstances_.find(id);
        if (!destination || found == source.datasetTransformationInstances_.end() ||
            !found->second) return false;
        *destination = *found->second;
    }
    for (auto& [id, destination] : datasetStatisticsInstances_)
    {
        const auto found = source.datasetStatisticsInstances_.find(id);
        if (!destination || found == source.datasetStatisticsInstances_.end() ||
            !found->second) return false;
        *destination = *found->second;
    }
    return true;
}

DataModel::DataSeries WorkflowInstanceStore::DefaultDataSeries()
{
    return {{{0.0, 30.0}, {1.0, 70.0}, {2.0, 45.0},
        {3.0, 80.0}, {4.0, 15.0}}};
}

VisualNodeState WorkflowInstanceStore::DefaultVisualState(const NodeId& nodeId)
{
    VisualNodeState state;
    state.nodeId = nodeId;
    return state;
}

InstanceStateError WorkflowInstanceStore::RegisterDataNode(
    const NodeId& nodeId, const ResourceId& resourceId,
    DataModel::DataSeries initial)
{
    if (!nodeId.IsValid()) return InstanceStateError::InvalidNodeId;
    if (!resourceId.IsValid()) return InstanceStateError::InvalidResourceId;
    if (!DataModel::ValidateDataSeries(initial))
        return InstanceStateError::InvalidData;
    if (dataNodeResources_.contains(nodeId) || visualInstances_.contains(nodeId) ||
        matrixInstances_.contains(nodeId) || matrixSourceInstances_.contains(nodeId) ||
        compositeInstances_.contains(nodeId) || transitionInstances_.contains(nodeId))
        return InstanceStateError::DuplicateNode;
    if (dataResources_.contains(resourceId) ||
        matrixResourceNodes_.contains(resourceId))
        return InstanceStateError::DuplicateResource;
    dataResources_.emplace(resourceId,
        DataResourceState{resourceId, std::move(initial)});
    dataNodeResources_.emplace(nodeId, resourceId);
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::RegisterDatasetNode(
    const NodeId& nodeId, const ResourceId& resourceId,
    DataModel::TypedDataset initial)
{
    if (!nodeId.IsValid()) return InstanceStateError::InvalidNodeId;
    if (!resourceId.IsValid()) return InstanceStateError::InvalidResourceId;
    if (!initial.IsValid()) return InstanceStateError::InvalidData;
    if (dataNodeResources_.contains(nodeId) || visualInstances_.contains(nodeId) ||
        matrixInstances_.contains(nodeId) || matrixSourceInstances_.contains(nodeId) ||
        compositeInstances_.contains(nodeId) || transitionInstances_.contains(nodeId))
        return InstanceStateError::DuplicateNode;
    if (dataResources_.contains(resourceId) ||
        matrixResourceNodes_.contains(resourceId))
        return InstanceStateError::DuplicateResource;

    DataResourceState state;
    state.resourceId = resourceId;
    state.dataset = std::move(initial);
    dataResources_.emplace(resourceId, std::move(state));
    dataNodeResources_.emplace(nodeId, resourceId);
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::RegisterVisualNode(
    const NodeId& nodeId, VisualNodeState initial)
{
    if (!nodeId.IsValid()) return InstanceStateError::InvalidNodeId;
    if (visualInstances_.contains(nodeId) || dataNodeResources_.contains(nodeId) ||
        matrixInstances_.contains(nodeId) || matrixSourceInstances_.contains(nodeId) ||
        compositeInstances_.contains(nodeId) || transitionInstances_.contains(nodeId))
        return InstanceStateError::DuplicateNode;
    initial.nodeId = nodeId;
    if (initial.dataBinding)
    {
        if (initial.dataBinding->type != ValueType::Series &&
            initial.dataBinding->type != ValueType::Dataset)
            return InstanceStateError::UnsupportedResourceType;
        const auto resource = dataResources_.find(
            initial.dataBinding->resourceId);
        if (resource == dataResources_.end())
            return InstanceStateError::ResourceMissing;
        if (resource->second.RuntimeType() != initial.dataBinding->type)
            return InstanceStateError::UnsupportedResourceType;
    }
    visualInstances_.emplace(nodeId, std::move(initial));
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::RegisterVisualNode(const NodeId& nodeId)
{
    return RegisterVisualNode(nodeId, DefaultVisualState(nodeId));
}

InstanceStateError WorkflowInstanceStore::RegisterMatrixNode(
    const NodeId& nodeId, const ResourceId& outputResourceId)
{
    if (!nodeId.IsValid()) return InstanceStateError::InvalidNodeId;
    if (!outputResourceId.IsValid())
        return InstanceStateError::InvalidResourceId;
    if (dataNodeResources_.contains(nodeId) || visualInstances_.contains(nodeId) ||
        matrixInstances_.contains(nodeId) || matrixSourceInstances_.contains(nodeId) ||
        compositeInstances_.contains(nodeId) || transitionInstances_.contains(nodeId))
        return InstanceStateError::DuplicateNode;
    if (dataResources_.contains(outputResourceId) ||
        matrixResourceNodes_.contains(outputResourceId))
        return InstanceStateError::DuplicateResource;

    MatrixNodeState state;
    state.nodeId = nodeId;
    state.outputResourceId = outputResourceId;
    matrixInstances_.emplace(nodeId, std::move(state));
    matrixResourceNodes_.emplace(outputResourceId, nodeId);
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::RegisterMatrixSourceNode(
    const NodeId& nodeId, const ResourceId& outputResourceId,
    MatrixData initial)
{
    if (!nodeId.IsValid()) return InstanceStateError::InvalidNodeId;
    if (!outputResourceId.IsValid()) return InstanceStateError::InvalidResourceId;
    if (!initial.IsValid()) return InstanceStateError::InvalidData;
    if (dataNodeResources_.contains(nodeId) || visualInstances_.contains(nodeId) ||
        matrixInstances_.contains(nodeId) || matrixSourceInstances_.contains(nodeId) ||
        compositeInstances_.contains(nodeId) || transitionInstances_.contains(nodeId))
        return InstanceStateError::DuplicateNode;
    if (dataResources_.contains(outputResourceId) ||
        matrixResourceNodes_.contains(outputResourceId))
        return InstanceStateError::DuplicateResource;
    matrixSourceInstances_.emplace(nodeId, MatrixSourceNodeState{
        nodeId, outputResourceId, std::move(initial)});
    matrixResourceNodes_.emplace(outputResourceId, nodeId);
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::RegisterCompositeNode(const NodeId& nodeId)
{
    if (!nodeId.IsValid()) return InstanceStateError::InvalidNodeId;
    if (dataNodeResources_.contains(nodeId) || visualInstances_.contains(nodeId) ||
        matrixInstances_.contains(nodeId) || matrixSourceInstances_.contains(nodeId) ||
        compositeInstances_.contains(nodeId) || transitionInstances_.contains(nodeId))
        return InstanceStateError::DuplicateNode;
    compositeInstances_.emplace(nodeId, CompositeNodeState{nodeId});
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::RegisterTransitionNode(
    const NodeId& nodeId)
{
    if (!nodeId.IsValid()) return InstanceStateError::InvalidNodeId;
    if (dataNodeResources_.contains(nodeId) || visualInstances_.contains(nodeId) ||
        matrixInstances_.contains(nodeId) || matrixSourceInstances_.contains(nodeId) ||
        compositeInstances_.contains(nodeId) || transitionInstances_.contains(nodeId))
        return InstanceStateError::DuplicateNode;
    transitionInstances_.emplace(nodeId, TransitionNodeState{nodeId});
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::RegisterRelationSamplingNode(
    const NodeId& nodeId, std::shared_ptr<RelationSamplingNodeState> state)
{
    if (!nodeId.IsValid()) return InstanceStateError::InvalidNodeId;
    if (!state) return InstanceStateError::InvalidData;
    if (dataNodeResources_.contains(nodeId) || visualInstances_.contains(nodeId) ||
        matrixInstances_.contains(nodeId) || matrixSourceInstances_.contains(nodeId) ||
        compositeInstances_.contains(nodeId) || transitionInstances_.contains(nodeId) ||
        relationSamplingInstances_.contains(nodeId))
        return InstanceStateError::DuplicateNode;
    relationSamplingInstances_.emplace(nodeId, std::move(state));
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::RegisterDatasetTransformationNode(
    const NodeId& nodeId, std::shared_ptr<DatasetTransformationNodeState> state)
{
    if (!nodeId.IsValid()) return InstanceStateError::InvalidNodeId;
    if (!state) return InstanceStateError::InvalidData;
    if (datasetTransformationInstances_.contains(nodeId) ||
        datasetStatisticsInstances_.contains(nodeId))
        return InstanceStateError::DuplicateNode;
    datasetTransformationInstances_.emplace(nodeId, std::move(state));
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::RegisterDatasetStatisticsNode(
    const NodeId& nodeId, std::shared_ptr<DatasetStatisticsNodeState> state)
{
    if (!nodeId.IsValid()) return InstanceStateError::InvalidNodeId;
    if (!state) return InstanceStateError::InvalidData;
    if (datasetTransformationInstances_.contains(nodeId) ||
        datasetStatisticsInstances_.contains(nodeId))
        return InstanceStateError::DuplicateNode;
    datasetStatisticsInstances_.emplace(nodeId, std::move(state));
    return InstanceStateError::None;
}

bool WorkflowInstanceStore::RemoveNode(const NodeId& nodeId)
{
    if (visualInstances_.erase(nodeId) != 0) return true;
    if (compositeInstances_.erase(nodeId) != 0) return true;
    if (transitionInstances_.erase(nodeId) != 0) return true;
    if (relationSamplingInstances_.erase(nodeId) != 0) return true;
    if (datasetTransformationInstances_.erase(nodeId) != 0) return true;
    if (datasetStatisticsInstances_.erase(nodeId) != 0) return true;
    const auto source = matrixSourceInstances_.find(nodeId);
    if (source != matrixSourceInstances_.end())
    {
        matrixResourceNodes_.erase(source->second.outputResourceId);
        matrixSourceInstances_.erase(source);
        return true;
    }
    const auto matrix = matrixInstances_.find(nodeId);
    if (matrix != matrixInstances_.end())
    {
        matrixResourceNodes_.erase(matrix->second.outputResourceId);
        matrixInstances_.erase(matrix);
        return true;
    }
    const auto owned = dataNodeResources_.find(nodeId);
    if (owned == dataNodeResources_.end()) return false;
    // First version policy: one Data node owns one resource. Consumers retain
    // the stable reference so deletion becomes explicitly unresolved; they are
    // never silently rebound to a different resource.
    dataResources_.erase(owned->second);
    dataNodeResources_.erase(owned);
    return true;
}

TransitionNodeState* WorkflowInstanceStore::FindTransition(
    const NodeId& nodeId) noexcept
{
    const auto found = transitionInstances_.find(nodeId);
    return found == transitionInstances_.end() ? nullptr : &found->second;
}

const TransitionNodeState* WorkflowInstanceStore::FindTransition(
    const NodeId& nodeId) const noexcept
{
    const auto found = transitionInstances_.find(nodeId);
    return found == transitionInstances_.end() ? nullptr : &found->second;
}

bool WorkflowInstanceStore::SetTransitionState(const NodeId& nodeId,
    TransitionNodeState state)
{
    auto found = transitionInstances_.find(nodeId);
    if (found == transitionInstances_.end() || state.nodeId != nodeId ||
        !std::isfinite(state.previewProgress) || state.previewProgress < 0.0 ||
        state.previewProgress > 1.0 ||
        !std::isfinite(state.previewDurationSeconds) ||
        state.previewDurationSeconds < 0.1 ||
        state.previewDurationSeconds > 3600.0 ||
        !std::isfinite(state.mathematicalAnimation.durationSeconds) ||
        state.mathematicalAnimation.durationSeconds < 0.1 ||
        state.mathematicalAnimation.durationSeconds > 3600.0 ||
        !std::isfinite(state.mathematicalAnimation.formulaStepDelay) ||
        state.mathematicalAnimation.formulaStepDelay < 0.0 ||
        state.mathematicalAnimation.formulaStepDelay > 60.0 ||
        !std::isfinite(state.mathematicalAnimation.matrixCellStepDelay) ||
        state.mathematicalAnimation.matrixCellStepDelay < 0.0 ||
        state.mathematicalAnimation.matrixCellStepDelay > 60.0 ||
        !std::isfinite(state.mathematicalAnimation.frameElementOffset) ||
        state.mathematicalAnimation.frameElementOffset < -60.0 ||
        state.mathematicalAnimation.frameElementOffset > 60.0 ||
        state.mathematicalAnimation.mode < Mathematics::MathematicalAnimationMode::None ||
        state.mathematicalAnimation.mode > Mathematics::MathematicalAnimationMode::MatrixCalculationSequence ||
        state.mathematicalAnimation.linearTransformation.source < Mathematics::MatrixTransformationSource::Custom ||
        state.mathematicalAnimation.linearTransformation.source > Mathematics::MatrixTransformationSource::ConnectedMatrix ||
        !Mathematics::IsFinite(state.mathematicalAnimation.linearTransformation.customTarget) ||
        !std::isfinite(state.mathematicalAnimation.linearTransformation.rotationDegrees) ||
        !std::isfinite(state.mathematicalAnimation.linearTransformation.scaleX) ||
        !std::isfinite(state.mathematicalAnimation.linearTransformation.scaleY) ||
        !std::isfinite(state.mathematicalAnimation.linearTransformation.shearFactor) ||
        state.mathematicalAnimation.linearTransformation.gridExtent < 1 ||
        state.mathematicalAnimation.linearTransformation.gridExtent > 12 ||
        !Mathematics::ValidateMatrixTransformObject(
            state.mathematicalAnimation.linearTransformation.object) ||
        (state.mathematicalAnimation.linearTransformation.
            customExpressionsEnabled &&
         !Mathematics::ValidateMatrixExpression2x2(
            state.mathematicalAnimation.linearTransformation.
                customExpressions)) ||
        !Mathematics::ValidateMatrixTransformationSequence(
            state.mathematicalAnimation.matrixTransformationSequence) ||
        !Mathematics::ValidateMatrixCalculationSequence(
            state.mathematicalAnimation.matrixCalculationSequence) ||
        !std::isfinite(state.pointStart) ||
        !std::isfinite(state.pointEnd) ||
        !std::isfinite(state.integralUpperStart) ||
        !std::isfinite(state.integralUpperEnd) ||
        !ValidateTransitionAppearanceSettings(state.appearance) ||
        !ValidateTransitionMotionSettings(state.motion)) return false;
    state.revision = found->second.revision + 1;
    found->second = std::move(state);
    return true;
}

std::shared_ptr<RelationSamplingNodeState>
WorkflowInstanceStore::FindRelationSampling(const NodeId& nodeId) const noexcept
{
    const auto found = relationSamplingInstances_.find(nodeId);
    return found == relationSamplingInstances_.end() ? nullptr : found->second;
}

std::shared_ptr<DatasetTransformationNodeState>
WorkflowInstanceStore::FindDatasetTransformation(const NodeId& nodeId) const noexcept
{
    const auto found = datasetTransformationInstances_.find(nodeId);
    return found == datasetTransformationInstances_.end() ? nullptr : found->second;
}

std::shared_ptr<DatasetStatisticsNodeState>
WorkflowInstanceStore::FindDatasetStatistics(const NodeId& nodeId) const noexcept
{
    const auto found = datasetStatisticsInstances_.find(nodeId);
    return found == datasetStatisticsInstances_.end() ? nullptr : found->second;
}

CompositeNodeState* WorkflowInstanceStore::FindComposite(const NodeId& nodeId) noexcept
{
    const auto found = compositeInstances_.find(nodeId);
    return found == compositeInstances_.end() ? nullptr : &found->second;
}

const CompositeNodeState* WorkflowInstanceStore::FindComposite(
    const NodeId& nodeId) const noexcept
{
    const auto found = compositeInstances_.find(nodeId);
    return found == compositeInstances_.end() ? nullptr : &found->second;
}

InstanceStateError WorkflowInstanceStore::AddCompositeElement(
    const NodeId& nodeId, const ConnectionId& connectionId,
    const NodeId& sourceVisualNodeId)
{
    CompositeNodeState* state = FindComposite(nodeId);
    if (!state) return InstanceStateError::NodeMissing;
    if (state->elements.size() >= kMaximumCompositeElements)
        return InstanceStateError::InvalidData;
    if (!connectionId.IsValid() || !sourceVisualNodeId.IsValid())
        return InstanceStateError::InvalidNodeId;
    const auto duplicate = std::find_if(state->elements.begin(), state->elements.end(),
        [&](const CompositeElementState& element)
        {
            return element.connectionId == connectionId ||
                element.sourceVisualNodeId == sourceVisualNodeId;
        });
    if (duplicate != state->elements.end()) return InstanceStateError::DuplicateNode;
    const std::size_t ordinal = state->elements.size();
    const auto rectangle = DefaultCompositeElementRect(ordinal);
    state->elements.push_back({connectionId, sourceVisualNodeId,
        rectangle.x, rectangle.y, rectangle.width, rectangle.height,
        static_cast<std::int32_t>(ordinal), true, 100.0});
    ++state->revision;
    state->dirty = InstanceDirty::Editor | InstanceDirty::Presentation;
    return InstanceStateError::None;
}

bool WorkflowInstanceStore::SetCompositeCanvasSize(const NodeId& nodeId,
    std::int32_t width, std::int32_t height)
{
    CompositeNodeState* state = FindComposite(nodeId);
    if (!state || width < 32 || width > 3840 || height < 32 || height > 2160)
        return false;
    if (state->canvasWidth == width && state->canvasHeight == height) return true;
    state->canvasWidth = width;
    state->canvasHeight = height;
    ++state->revision;
    state->dirty = state->dirty | InstanceDirty::Presentation;
    return true;
}

bool WorkflowInstanceStore::RemoveCompositeElement(const NodeId& nodeId,
    const ConnectionId& connectionId)
{
    CompositeNodeState* state = FindComposite(nodeId);
    if (!state) return false;
    const auto oldSize = state->elements.size();
    std::erase_if(state->elements, [&](const CompositeElementState& element)
    {
        return element.connectionId == connectionId;
    });
    if (state->elements.size() == oldSize) return false;
    std::sort(state->elements.begin(), state->elements.end(),
        [](const auto& left, const auto& right)
        {
            return left.zOrder < right.zOrder ||
                (left.zOrder == right.zOrder &&
                    left.connectionId < right.connectionId);
        });
    for (std::size_t index = 0; index < state->elements.size(); ++index)
        state->elements[index].zOrder = static_cast<std::int32_t>(index);
    ++state->revision;
    state->dirty = InstanceDirty::Editor | InstanceDirty::Presentation;
    return true;
}

bool WorkflowInstanceStore::SetCompositeElementRect(const NodeId& nodeId,
    const ConnectionId& connectionId, double x, double y,
    double width, double height)
{
    CompositeNodeState* state = FindComposite(nodeId);
    if (!state || !std::isfinite(x) || !std::isfinite(y) ||
        !std::isfinite(width) || !std::isfinite(height) ||
        width < 32.0 || height < 32.0) return false;
    auto found = std::find_if(state->elements.begin(), state->elements.end(),
        [&](const auto& element) { return element.connectionId == connectionId; });
    if (found == state->elements.end()) return false;
    found->width = (std::min)(width, static_cast<double>(state->canvasWidth));
    found->height = (std::min)(height, static_cast<double>(state->canvasHeight));
    found->x = (std::clamp)(x, 0.0,
        static_cast<double>(state->canvasWidth) - found->width);
    found->y = (std::clamp)(y, 0.0,
        static_cast<double>(state->canvasHeight) - found->height);
    ++state->revision;
    state->dirty = InstanceDirty::Editor | InstanceDirty::Presentation;
    return true;
}

bool WorkflowInstanceStore::SetCompositeElementVisible(const NodeId& nodeId,
    const ConnectionId& connectionId, bool visible)
{
    CompositeNodeState* state = FindComposite(nodeId);
    if (!state) return false;
    auto found = std::find_if(state->elements.begin(), state->elements.end(),
        [&](const auto& element) { return element.connectionId == connectionId; });
    if (found == state->elements.end()) return false;
    if (found->visible == visible) return true;
    found->visible = visible;
    ++state->revision;
    state->dirty = InstanceDirty::Editor | InstanceDirty::Presentation;
    return true;
}

bool WorkflowInstanceStore::SetCompositeElementBackgroundOpacity(
    const NodeId& nodeId, const ConnectionId& connectionId, double opacity)
{
    CompositeNodeState* state = FindComposite(nodeId);
    if (!state || !std::isfinite(opacity) || opacity < 0.0 || opacity > 100.0)
        return false;
    auto found = std::find_if(state->elements.begin(), state->elements.end(),
        [&](const auto& element) { return element.connectionId == connectionId; });
    if (found == state->elements.end()) return false;
    if (found->backgroundOpacity == opacity) return true;
    found->backgroundOpacity = opacity;
    ++state->revision;
    state->dirty = InstanceDirty::Editor | InstanceDirty::Presentation;
    return true;
}

bool WorkflowInstanceStore::SetCompositeElementVisibleLayerIndex(
    const NodeId& nodeId, const ConnectionId& connectionId,
    std::size_t visibleIndex)
{
    CompositeNodeState* state = FindComposite(nodeId);
    if (!state) return false;
    std::sort(state->elements.begin(), state->elements.end(),
        [](const auto& left, const auto& right)
        {
            return left.zOrder < right.zOrder ||
                (left.zOrder == right.zOrder && left.connectionId < right.connectionId);
        });
    std::vector<std::size_t> visibleSlots;
    std::vector<CompositeElementState> visibleTopToBottom;
    for (std::size_t index = 0; index < state->elements.size(); ++index)
        if (state->elements[index].visible) visibleSlots.push_back(index);
    for (auto slot = visibleSlots.rbegin(); slot != visibleSlots.rend(); ++slot)
        visibleTopToBottom.push_back(state->elements[*slot]);
    const auto found = std::find_if(visibleTopToBottom.begin(),
        visibleTopToBottom.end(), [&](const auto& element)
        { return element.connectionId == connectionId; });
    if (found == visibleTopToBottom.end() || visibleTopToBottom.empty()) return false;
    visibleIndex = (std::min)(visibleIndex, visibleTopToBottom.size() - 1);
    const std::size_t oldIndex = static_cast<std::size_t>(
        found - visibleTopToBottom.begin());
    if (oldIndex == visibleIndex) return true;
    CompositeElementState moved = *found;
    visibleTopToBottom.erase(found);
    visibleTopToBottom.insert(visibleTopToBottom.begin() + visibleIndex,
        std::move(moved));
    // Preserve hidden layer slots and relative metadata while replacing only
    // visible slots. The highest z slot receives the top list item.
    for (std::size_t index = 0; index < visibleSlots.size(); ++index)
        state->elements[visibleSlots[visibleSlots.size() - 1 - index]] =
            std::move(visibleTopToBottom[index]);
    for (std::size_t index = 0; index < state->elements.size(); ++index)
        state->elements[index].zOrder = static_cast<std::int32_t>(index);
    ++state->revision;
    state->dirty = InstanceDirty::Editor | InstanceDirty::Presentation;
    return true;
}

bool WorkflowInstanceStore::MoveCompositeElementLayer(const NodeId& nodeId,
    const ConnectionId& connectionId, int direction)
{
    CompositeNodeState* state = FindComposite(nodeId);
    if (!state || direction == 0) return false;
    std::vector<const CompositeElementState*> visible;
    for (const auto& element : state->elements)
        if (element.visible) visible.push_back(&element);
    std::sort(visible.begin(), visible.end(), [](const auto* left, const auto* right)
    {
        return left->zOrder > right->zOrder ||
            (left->zOrder == right->zOrder && right->connectionId < left->connectionId);
    });
    const auto found = std::find_if(visible.begin(), visible.end(),
        [&](const auto* element) { return element->connectionId == connectionId; });
    if (found == visible.end()) return false;
    const std::size_t index = static_cast<std::size_t>(found - visible.begin());
    const std::size_t target = direction > 0
        ? (index == 0 ? 0 : index - 1)
        : (std::min)(index + 1, visible.size() - 1);
    if (target == index) return false;
    return SetCompositeElementVisibleLayerIndex(nodeId, connectionId, target);
}

const DataResourceState* WorkflowInstanceStore::FindData(
    const ResourceId& resourceId) const noexcept
{
    const auto found = dataResources_.find(resourceId);
    return found == dataResources_.end() ? nullptr : &found->second;
}

const DataResourceState* WorkflowInstanceStore::FindDataForNode(
    const NodeId& nodeId) const noexcept
{
    const auto found = dataNodeResources_.find(nodeId);
    return found == dataNodeResources_.end() ? nullptr : FindData(found->second);
}

const VisualNodeState* WorkflowInstanceStore::FindVisual(
    const NodeId& nodeId) const noexcept
{
    const auto found = visualInstances_.find(nodeId);
    return found == visualInstances_.end() ? nullptr : &found->second;
}

VisualNodeState* WorkflowInstanceStore::FindVisual(
    const NodeId& nodeId) noexcept
{
    const auto found = visualInstances_.find(nodeId);
    return found == visualInstances_.end() ? nullptr : &found->second;
}

MatrixNodeState* WorkflowInstanceStore::FindMatrix(
    const NodeId& nodeId) noexcept
{
    const auto found = matrixInstances_.find(nodeId);
    return found == matrixInstances_.end() ? nullptr : &found->second;
}

const MatrixNodeState* WorkflowInstanceStore::FindMatrix(
    const NodeId& nodeId) const noexcept
{
    const auto found = matrixInstances_.find(nodeId);
    return found == matrixInstances_.end() ? nullptr : &found->second;
}

MatrixSourceNodeState* WorkflowInstanceStore::FindMatrixSource(
    const NodeId& nodeId) noexcept
{
    const auto found = matrixSourceInstances_.find(nodeId);
    return found == matrixSourceInstances_.end() ? nullptr : &found->second;
}

const MatrixSourceNodeState* WorkflowInstanceStore::FindMatrixSource(
    const NodeId& nodeId) const noexcept
{
    const auto found = matrixSourceInstances_.find(nodeId);
    return found == matrixSourceInstances_.end() ? nullptr : &found->second;
}

InstanceStateError WorkflowInstanceStore::SetData(
    const ResourceId& resourceId, DataModel::DataSeries series)
{
    if (!DataModel::ValidateDataSeries(series))
        return InstanceStateError::InvalidData;
    auto found = dataResources_.find(resourceId);
    if (found == dataResources_.end()) return InstanceStateError::ResourceMissing;
    if (found->second.dataset) return InstanceStateError::UnsupportedResourceType;
    found->second.series = std::move(series);
    ++found->second.revision;
    found->second.dirty = InstanceDirty::Editor | InstanceDirty::Execution;
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::SetDataset(
    const ResourceId& resourceId, DataModel::TypedDataset dataset)
{
    if (!dataset.IsValid()) return InstanceStateError::InvalidData;
    auto found = dataResources_.find(resourceId);
    if (found == dataResources_.end()) return InstanceStateError::ResourceMissing;
    if (!found->second.dataset) return InstanceStateError::UnsupportedResourceType;
    found->second.dataset = std::move(dataset);
    found->second.filter.reset();
    found->second.grouping.reset();
    found->second.operations.clear();
    ++found->second.revision;
    found->second.dirty = InstanceDirty::Editor | InstanceDirty::Execution;
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::BindRegisteredDataset(
    const ResourceId& resourceId, DataModel::DatasetId datasetId)
{
    if(!datasetId.IsValid())return InstanceStateError::InvalidData;
    auto found=dataResources_.find(resourceId);
    if(found==dataResources_.end())return InstanceStateError::ResourceMissing;
    if(found->second.RuntimeType()!=ValueType::Dataset)
        return InstanceStateError::UnsupportedResourceType;
    found->second.datasetId=std::move(datasetId);
    found->second.dataset.reset();
    ++found->second.revision;
    found->second.dirty=InstanceDirty::Editor|InstanceDirty::Execution|
        InstanceDirty::Presentation;
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::SetDatasetAnalysis(
    const ResourceId& resourceId, DataModel::TypedDataset dataset,
    std::optional<DataModel::DatasetFilterSpecification> filter,
    std::optional<DataModel::DatasetGroupingSpecification> grouping,
    std::vector<DataModel::DatasetOperationSpecification> operations)
{
    if (!dataset.IsValid()) return InstanceStateError::InvalidData;
    auto found = dataResources_.find(resourceId);
    if (found == dataResources_.end()) return InstanceStateError::ResourceMissing;
    if (found->second.RuntimeType()!=ValueType::Dataset)
        return InstanceStateError::UnsupportedResourceType;
    const auto hasColumn = [&](const std::string& id)
    { return std::any_of(dataset.columns.begin(), dataset.columns.end(),
        [&](const auto& column) { return column.id == id; }); };
    if ((filter && !hasColumn(filter->columnId)) ||
        (grouping && (!hasColumn(grouping->dimensionColumnId) ||
            !hasColumn(grouping->valueColumnId))))
        return InstanceStateError::InvalidData;
    std::set<std::string> operationIds;
    for (const auto& operation : operations)
        if (operation.operationId.empty() ||
            !operationIds.insert(operation.operationId).second ||
            !hasColumn(operation.outputColumnId) ||
            std::any_of(operation.inputColumnIds.begin(),
                operation.inputColumnIds.end(), [&](const auto& id)
                { return !hasColumn(id); }))
            return InstanceStateError::InvalidData;
    if(found->second.dataset)found->second.dataset = std::move(dataset);
    found->second.filter = std::move(filter);
    found->second.grouping = std::move(grouping);
    found->second.operations = std::move(operations);
    ++found->second.revision;
    found->second.dirty = InstanceDirty::Editor | InstanceDirty::Execution;
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::SetChartState(
    const NodeId& nodeId, ChartInstanceState state)
{
    auto found = visualInstances_.find(nodeId);
    if (found == visualInstances_.end()) return InstanceStateError::NodeMissing;
    found->second.chart = std::move(state);
    ++found->second.revision;
    found->second.dirty = InstanceDirty::Editor | InstanceDirty::Presentation;
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::SetStyleState(
    const NodeId& nodeId, StyleInstanceState state)
{
    auto found = visualInstances_.find(nodeId);
    if (found == visualInstances_.end()) return InstanceStateError::NodeMissing;
    found->second.style = std::move(state);
    ++found->second.revision;
    found->second.dirty = InstanceDirty::Editor | InstanceDirty::Presentation;
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::SetAnimationState(
    const NodeId& nodeId, AnimationInstanceState state)
{
    auto found = visualInstances_.find(nodeId);
    if (found == visualInstances_.end()) return InstanceStateError::NodeMissing;
    found->second.animation = std::move(state);
    ++found->second.revision;
    found->second.dirty = InstanceDirty::Editor | InstanceDirty::Presentation;
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::SetDatasetChartMapping(
    const NodeId& nodeId, DataModel::DatasetChartMapping mapping)
{
    auto visual = visualInstances_.find(nodeId);
    if (visual == visualInstances_.end()) return InstanceStateError::NodeMissing;
    visual->second.datasetChartMapping = std::move(mapping);
    ++visual->second.revision;
    visual->second.dirty = InstanceDirty::Editor | InstanceDirty::Execution;
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::BindVisualData(
    const NodeId& nodeId, const ResourceId& resourceId)
{
    auto visual = visualInstances_.find(nodeId);
    if (visual == visualInstances_.end()) return InstanceStateError::NodeMissing;
    if (!resourceId.IsValid()) return InstanceStateError::InvalidResourceId;
    if (!dataResources_.contains(resourceId))
        return InstanceStateError::ResourceMissing;
    const auto resource = dataResources_.find(resourceId);
    visual->second.dataBinding = DataReference{
        resourceId, resource->second.RuntimeType()};
    ++visual->second.revision;
    visual->second.dirty = InstanceDirty::Editor | InstanceDirty::Execution;
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::BindVisualMatrix(
    const NodeId& nodeId, const ResourceId& resourceId)
{
    auto visual = visualInstances_.find(nodeId);
    if (visual == visualInstances_.end()) return InstanceStateError::NodeMissing;
    if (!resourceId.IsValid()) return InstanceStateError::InvalidResourceId;
    if (!matrixResourceNodes_.contains(resourceId))
        return InstanceStateError::ResourceMissing;
    visual->second.matrixBinding = DataReference{resourceId, ValueType::Matrix};
    ++visual->second.revision;
    visual->second.dirty = InstanceDirty::Editor | InstanceDirty::Execution;
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::ClearVisualDataBinding(
    const NodeId& nodeId)
{
    auto visual = visualInstances_.find(nodeId);
    if (visual == visualInstances_.end()) return InstanceStateError::NodeMissing;
    visual->second.dataBinding.reset();
    ++visual->second.revision;
    visual->second.dirty = InstanceDirty::Editor | InstanceDirty::Execution;
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::ClearVisualMatrixBinding(
    const NodeId& nodeId)
{
    auto visual = visualInstances_.find(nodeId);
    if (visual == visualInstances_.end()) return InstanceStateError::NodeMissing;
    visual->second.matrixBinding.reset();
    ++visual->second.revision;
    visual->second.dirty = InstanceDirty::Editor | InstanceDirty::Execution;
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::SetDataEditorSnapshot(
    const ResourceId& resourceId, std::any snapshot)
{
    auto found = dataResources_.find(resourceId);
    if (found == dataResources_.end()) return InstanceStateError::ResourceMissing;
    found->second.editorSnapshot = std::move(snapshot);
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::SetVisualEditorSnapshot(
    const NodeId& nodeId, std::any snapshot)
{
    auto found = visualInstances_.find(nodeId);
    if (found == visualInstances_.end()) return InstanceStateError::NodeMissing;
    found->second.editorSnapshot = std::move(snapshot);
    return InstanceStateError::None;
}

InstanceStateError WorkflowInstanceStore::SetVisualMathematicalRelation(
    const NodeId& nodeId, std::wstring serializedRelation)
{
    auto found = visualInstances_.find(nodeId);
    if (found == visualInstances_.end()) return InstanceStateError::NodeMissing;
    if (serializedRelation.empty()) return InstanceStateError::InvalidData;
    found->second.mathematicalRelation = std::move(serializedRelation);
    ++found->second.revision;
    found->second.dirty = InstanceDirty::Editor | InstanceDirty::Execution;
    return InstanceStateError::None;
}

const DataResourceState* WorkflowInstanceStore::ResolveActiveData(
    const WorkflowEditorContext& context) const noexcept
{
    if (!context.IsActive() || context.editorTarget != EditorTarget::Data ||
        !context.activeResourceId) return nullptr;
    return FindData(*context.activeResourceId);
}

const VisualNodeState* WorkflowInstanceStore::ResolveActiveVisual(
    const WorkflowEditorContext& context) const noexcept
{
    if (!context.IsActive() || !context.activeNodeId ||
        (context.editorTarget != EditorTarget::Chart &&
         context.editorTarget != EditorTarget::Style &&
         context.editorTarget != EditorTarget::Animation &&
         context.editorTarget != EditorTarget::Analysis)) return nullptr;
    return FindVisual(*context.activeNodeId);
}

const MatrixNodeState* WorkflowInstanceStore::ResolveActiveMatrix(
    const WorkflowEditorContext& context) const noexcept
{
    if (!context.IsActive() || !context.activeNodeId ||
        context.activeNodeKind != NodeKind::Matrix ||
        context.editorTarget != EditorTarget::Matrix)
        return nullptr;
    const MatrixNodeState* state = FindMatrix(*context.activeNodeId);
    if (!state || (context.activeResourceId &&
        *context.activeResourceId != state->outputResourceId))
        return nullptr;
    return state;
}

std::optional<RuntimeValue> WorkflowInstanceStore::SnapshotData(
    const ResourceId& resourceId) const
{
    const DataResourceState* state = FindData(resourceId);
    if (!state) return std::nullopt;
    if(state->RuntimeType()==ValueType::Dataset)
    {
        const auto* dataset=ResolveDataset(*state);
        return dataset?std::optional<RuntimeValue>{RuntimeValue::Dataset(*dataset)}:
            std::nullopt;
    }
    return RuntimeValue::Series(state->series);
}

std::optional<VisualNodeState> WorkflowInstanceStore::SnapshotVisual(
    const NodeId& nodeId) const
{
    const VisualNodeState* state = FindVisual(nodeId);
    return state ? std::optional<VisualNodeState>{*state} : std::nullopt;
}

std::optional<MatrixNodeState> WorkflowInstanceStore::SnapshotMatrix(
    const NodeId& nodeId) const
{
    const MatrixNodeState* state = FindMatrix(nodeId);
    return state ? std::optional<MatrixNodeState>{*state} : std::nullopt;
}

std::optional<MatrixSourceNodeState> WorkflowInstanceStore::SnapshotMatrixSource(
    const NodeId& nodeId) const
{
    const MatrixSourceNodeState* state = FindMatrixSource(nodeId);
    return state ? std::optional<MatrixSourceNodeState>{*state} : std::nullopt;
}

std::size_t WorkflowInstanceStore::DataCount() const noexcept
{
    return dataResources_.size();
}

std::size_t WorkflowInstanceStore::VisualCount() const noexcept
{
    return visualInstances_.size();
}

std::size_t WorkflowInstanceStore::MatrixCount() const noexcept
{
    return matrixInstances_.size() + matrixSourceInstances_.size();
}

std::size_t WorkflowInstanceStore::CompositeCount() const noexcept
{
    return compositeInstances_.size();
}

std::size_t WorkflowInstanceStore::TransitionCount() const noexcept
{
    return transitionInstances_.size();
}
}
