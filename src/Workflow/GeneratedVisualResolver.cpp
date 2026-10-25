#include "Workflow/GeneratedVisualResolver.h"

#include "Animation/AnimationTypes.h"
#include "Workflow/TransitionWorkflowNode.h"
#include "Workflow/VisualProjectionContextResolver.h"
#include "MathematicalRelation.h"

#include <algorithm>

namespace Workflow
{
namespace
{
std::optional<VisualEndpointCapabilities> ResolveEndpointCapabilities(
    const WorkflowGraph& graph, const WorkflowInstanceStore& store,
    const NodeId& requestedNodeId) noexcept
{
    const auto projection = ResolveVisualProjectionContext(graph,
        requestedNodeId);
    if (!projection.IsResolved()) return std::nullopt;
    const WorkflowNode* owner = graph.FindNode(*projection.ownerNodeId);
    const VisualNodeState* visual = store.FindVisual(*projection.ownerNodeId);
    if (!owner || !visual) return std::nullopt;

    std::size_t count = 1; // one logical visual when no Series is bound
    if (visual->dataBinding)
    {
        const DataResourceState* data = store.FindData(
            visual->dataBinding->resourceId);
        if (!data || data->series.points.empty()) return std::nullopt;
        count = data->series.points.size();
    }
    if (owner->TypeIdentity() == "function")
        return DescribeVisualEndpoint(VisualEndpointKind::Function, 1);
    switch (visual->chart.chartType)
    {
    case ChartType::Bar:
        return DescribeVisualEndpoint(VisualEndpointKind::Bar, count);
    case ChartType::Line:
        return DescribeVisualEndpoint(VisualEndpointKind::Line, count);
    case ChartType::Scatter:
        return DescribeVisualEndpoint(VisualEndpointKind::Scatter, count);
    case ChartType::Polar:
        return DescribeVisualEndpoint(visual->chart.polarStyle == 1
            ? VisualEndpointKind::Rose : VisualEndpointKind::Pie, count);
    case ChartType::BoxPlot:
        return DescribeVisualEndpoint(VisualEndpointKind::BoxPlot, count);
    case ChartType::Heatmap:
        return DescribeVisualEndpoint(VisualEndpointKind::Heatmap, count);
    case ChartType::NormalDistribution:
        return DescribeVisualEndpoint(VisualEndpointKind::NormalDistribution, 1);
    default:
        return std::nullopt;
    }
}
}

GeneratedVisualResolution ResolveGeneratedVisual(const WorkflowGraph& graph,
    const WorkflowInstanceStore& store, const NodeId& transitionNodeId,
    TemporalEvaluationContext temporalContext) noexcept
{
    GeneratedVisualResolution resolution;
    const WorkflowNode* node = graph.FindNode(transitionNodeId);
    const TransitionNodeState* state = store.FindTransition(transitionNodeId);
    if (!node || node->TypeIdentity() != "transition" || !state)
        return resolution;
    const auto mathMode = state->mathematicalAnimation.mode;
    const auto requiredInputs = RequiredInputsForTransitionMode(*state);
    if (!requiredInputs.valid)
    {
        resolution.status = GeneratedVisualResolutionStatus::Unsupported;
        return resolution;
    }
    if (mathMode != Mathematics::MathematicalAnimationMode::None)
    {
        std::optional<NodeId> relationA, relationB, matrixInput;
        for (const auto& [id, connection] : graph.Connections())
        {
            (void)id;
            if (connection.targetNodeId != transitionNodeId) continue;
            if (connection.targetPortId == kTransitionRelationInputAPortId)
                relationA = connection.sourceNodeId;
            else if (connection.targetPortId == kTransitionRelationInputBPortId)
                relationB = connection.sourceNodeId;
            else if (connection.targetPortId == kTransitionMatrixInputPortId)
                matrixInput = connection.sourceNodeId;
        }
        if ((requiredInputs.relationA && !relationA) ||
            (requiredInputs.relationB && !relationB) ||
            (requiredInputs.matrix && !matrixInput))
        {
            resolution.status = GeneratedVisualResolutionStatus::MissingInput;
            return resolution;
        }
        auto relationPresentation = [&](const NodeId& source)
            -> std::optional<Mathematics::MathPresentationTree>
        {
            const auto* visual = store.FindVisual(source);
            if (!visual || visual->mathematicalRelation.empty()) return std::nullopt;
            const auto parsed = Mathematics::DeserializeMathematicalRelation(
                visual->mathematicalRelation);
            if (!parsed.valid) return std::nullopt;
            return Mathematics::BuildMathPresentation(parsed.relation);
        };
        const auto a = relationA ? relationPresentation(*relationA) : std::nullopt;
        const auto b = relationB ? relationPresentation(*relationB) : std::nullopt;
        std::optional<MatrixData> resolvedMatrix;
        if (matrixInput)
        {
            if (const auto* source = store.FindMatrixSource(*matrixInput);
                source && source->matrix.IsValid())
                resolvedMatrix = source->matrix;
            else if (const auto* operation = store.FindMatrix(*matrixInput))
                resolvedMatrix = operation->history.CurrentResult();
        }
        auto configuration = state->mathematicalAnimation;
        configuration.easing = static_cast<std::int32_t>(state->easing);
        auto evaluated = Mathematics::EvaluateMathematicalAnimation(
            configuration, a ? &*a : nullptr, b ? &*b : nullptr,
            resolvedMatrix ? &*resolvedMatrix : nullptr, temporalContext);
        if (!evaluated.valid)
        { resolution.status = GeneratedVisualResolutionStatus::MissingInput; return resolution; }
        GeneratedVisualResult result;
        result.producerNodeId = transitionNodeId;
        result.inputA = relationA ? *relationA : matrixInput ? *matrixInput : transitionNodeId;
        result.inputB = relationB;
        result.progress = temporalContext.normalizedProgress;
        result.easedProgress = Animation::Evaluate(state->easing,
            static_cast<float>(temporalContext.normalizedProgress));
        result.mathematicalGeometry = std::move(evaluated);
        resolution.status = GeneratedVisualResolutionStatus::Resolved;
        resolution.result = std::move(result);
        return resolution;
    }
    const int modeValue = static_cast<int>(state->mode);
    if (modeValue < static_cast<int>(TransitionMode::FunctionTransition) ||
        modeValue > static_cast<int>(TransitionMode::FunctionChartTransition))
    {
        resolution.status = GeneratedVisualResolutionStatus::Unsupported;
        return resolution;
    }

    std::optional<NodeId> inputA;
    std::optional<NodeId> inputB;
    for (const auto& [id, connection] : graph.Connections())
    {
        (void)id;
        if (connection.targetNodeId != transitionNodeId) continue;
        std::optional<NodeId>* destination = nullptr;
        if (connection.targetPortId == kTransitionInputAPortId)
            destination = &inputA;
        else if (connection.targetPortId == kTransitionInputBPortId)
            destination = &inputB;
        else continue;
        if (*destination)
        {
            resolution.status =
                GeneratedVisualResolutionStatus::AmbiguousInput;
            return resolution;
        }
        const WorkflowNode* source = graph.FindNode(connection.sourceNodeId);
        const PortDescriptor* sourcePort = source
            ? source->FindPort(connection.sourcePortId) : nullptr;
        if (!source || !sourcePort ||
            sourcePort->direction != PortDirection::Output ||
            sourcePort->type != ValueType::VisualOutput)
        {
            resolution.status =
                GeneratedVisualResolutionStatus::InvalidConnection;
            return resolution;
        }
        *destination = connection.sourceNodeId;
    }

    GeneratedVisualKind kind = GeneratedKindFor(state->mode);
    if ((requiredInputs.visualA && !inputA) ||
        (requiredInputs.visualB && !inputB))
    {
        resolution.status = GeneratedVisualResolutionStatus::MissingInput;
        return resolution;
    }
    GeneratedVisualResult result;
    result.producerNodeId = transitionNodeId;
    result.kind = kind;
    result.inputA = *inputA;
    result.inputB = inputB;
    result.progress = temporalContext.normalizedProgress;
    result.easedProgress = Animation::Evaluate(state->easing,
        static_cast<float>(result.progress));
    result.pointStart = state->pointStart;
    result.pointEnd = state->pointEnd;
    result.integralStart = state->integralUpperStart;
    result.integralEnd = state->integralUpperEnd;
    result.strategySelection = state->strategySelection;
    result.appearance = state->appearance;
    result.motion = state->motion;
    if (inputB)
    {
        const auto source = ResolveEndpointCapabilities(graph, store, *inputA);
        const auto target = ResolveEndpointCapabilities(graph, store, *inputB);
        if (source && target)
        {
            auto plan = ResolveUniversalVisualTransition(*source, *target);
            if (plan.IsValid())
            {
                const TransitionMode effectiveMode =
                    ResolveContextualTransitionMode(plan, state->mode);
                kind = GeneratedKindFor(effectiveMode);
                result.kind = kind;
                // Preserve capability metadata even when an explicit strategy
                // has become incompatible. Consumers then fail closed while
                // the editor can explain the mismatch without rewriting the
                // user's typed selection.
                result.universalTransition = std::move(plan);
                const auto strategy = ResolveTransitionStrategy(
                    *result.universalTransition, state->strategySelection);
                if (strategy)
                {
                    auto motionPlan = ResolveTransitionMotionPlan(
                        *result.universalTransition, *strategy, state->motion);
                    if (motionPlan.IsValid())
                        result.motionPlan = std::move(motionPlan);
                }
            }
        }
    }
    if (!result.IsValid())
    {
        resolution.status = GeneratedVisualResolutionStatus::Unsupported;
        return resolution;
    }
    resolution.status = GeneratedVisualResolutionStatus::Resolved;
    resolution.result = std::move(result);
    return resolution;
}
}
