#include "Workflow/ResolvedVisualPresentation.h"

#include "Workflow/EditorStateTransitionGeometry.h"
#include "Workflow/GeneratedVisualResolver.h"
#include "Workflow/LiquidTransitionAppearance.h"
#include "Workflow/TemporalVisualSequence.h"
#include "Workflow/TransitionPresentation.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <set>
#include <sstream>

namespace Workflow
{
namespace
{
std::uint32_t InterpolateColor(std::uint32_t first, std::uint32_t second,
    double progress) noexcept
{
    const auto channel = [progress](std::uint32_t a, std::uint32_t b)
    {
        return static_cast<std::uint32_t>(std::lround(static_cast<double>(a) +
            (static_cast<double>(b) - static_cast<double>(a)) * progress));
    };
    return (channel((first >> 16) & 0xffu, (second >> 16) & 0xffu) << 16) |
        (channel((first >> 8) & 0xffu, (second >> 8) & 0xffu) << 8) |
        channel(first & 0xffu, second & 0xffu);
}

bool CompatibleFunctionDomains(const EditorState& first,
    const EditorState& second) noexcept
{
    const double scale = (std::max)({1.0, std::abs(first.functionXMin),
        std::abs(first.functionXMax), std::abs(second.functionXMin),
        std::abs(second.functionXMax)});
    return std::abs(first.functionXMin - second.functionXMin) <=
            1.0e-9 * scale &&
        std::abs(first.functionXMax - second.functionXMax) <= 1.0e-9 * scale;
}
}

ResolvedVisualPresentation ResolveVisualPresentation(
    const WorkflowGraph& graph, const WorkflowInstanceStore& store,
    const NodeId& requestedNodeId, TemporalEvaluationContext temporal,
    const BaseVisualProjection& projectBaseVisual,
    const NodeId* segmentLocalTransitionId,
    ResolvedVisualPresentationTiming* timing) noexcept
{
    using Clock = std::chrono::steady_clock;
    const auto record = [](double& destination, Clock::time_point start)
    {
        destination += std::chrono::duration<double, std::milli>(
            Clock::now() - start).count();
    };
    std::set<NodeId> active;
    std::function<ResolvedVisualPresentation(const NodeId&)> resolve;
    resolve = [&](const NodeId& nodeId) -> ResolvedVisualPresentation
    {
        ResolvedVisualPresentation result;
        if (!active.insert(nodeId).second)
        {
            result.status = VisualPresentationStatus::Cycle;
            result.failureReason = L"Workflow visual projection contains a cycle.";
            return result;
        }
        struct Guard
        {
            std::set<NodeId>& active;
            NodeId id;
            ~Guard() { active.erase(id); }
        } guard{active, nodeId};

        const auto* node = graph.FindNode(nodeId);
        if (!node) return result;
        const auto& type = node->TypeIdentity();
        if (type == "style" || type == "animation" ||
            type == "statistics" || type == "output")
        {
            const WorkflowConnection* input = nullptr;
            for (const auto& [id, connection] : graph.Connections())
            {
                (void)id;
                if (connection.targetNodeId != nodeId ||
                    connection.targetPortId.Value() != "visual.in") continue;
                if (input)
                {
                    result.status = VisualPresentationStatus::Invalid;
                    result.failureReason = L"Visual input is ambiguous.";
                    return result;
                }
                input = &connection;
            }
            return input ? resolve(input->sourceNodeId) : result;
        }

        if (type != "transition")
        {
            const auto projected = projectBaseVisual(nodeId);
            if (!projected) return result;
            result.status = VisualPresentationStatus::Resolved;
            result.state = *projected;
            return result;
        }

        const auto sequenceResolution = ResolveTemporalVisualSequence(
            graph, store, nodeId);
        if (sequenceResolution.IsResolved() &&
            sequenceResolution.sequence->segments.size() > 1)
        {
            const auto sequenceTime = segmentLocalTransitionId &&
                    nodeId == *segmentLocalTransitionId
                ? EvaluateTemporalVisualSegment(*sequenceResolution.sequence,
                    nodeId, temporal)
                : EvaluateTemporalVisualSequence(*sequenceResolution.sequence,
                    temporal);
            if (!sequenceTime)
            {
                result.status = VisualPresentationStatus::Invalid;
                return result;
            }
            const auto& segment = sequenceResolution.sequence->segments[
                sequenceTime->segmentIndex];
            const auto inputStart = timing ? Clock::now() : Clock::time_point{};
            auto first = resolve(segment.sourceVisualNodeId);
            auto second = resolve(segment.targetVisualNodeId);
            if (timing) record(timing->inputResolutionMilliseconds, inputStart);
            if (!first.IsResolved() || !second.IsResolved() ||
                first.transitionFrame || second.transitionFrame)
            {
                result.status = VisualPresentationStatus::Invalid;
                return result;
            }
            const auto geometryStart = timing ? Clock::now() : Clock::time_point{};
            const auto source = BuildEditorStateTransitionGeometry(first.state);
            const auto target = BuildEditorStateTransitionGeometry(second.state);
            if (timing) record(timing->geometryGenerationMilliseconds,
                geometryStart);
            if (!source || !target)
            {
                result.status = VisualPresentationStatus::Unsupported;
                return result;
            }
            const auto capability = ResolveTemporalSegmentCapabilities(segment,
                source->capabilities, target->capabilities);
            if (!capability.IsResolved())
            {
                result.status = VisualPresentationStatus::Unsupported;
                result.failureReason = capability.status ==
                    TemporalSegmentCapabilityStatus::UnsupportedSpecializedMode
                    ? L"This specialized Function mode is not supported inside a multi-segment sequence."
                    : L"Temporal segment presentation is unsupported.";
                return result;
            }
            const auto evaluationStart = timing ? Clock::now() : Clock::time_point{};
            auto frame = EvaluatePresentedTransition(capability.plan, *source,
                *target, sequenceTime->easedProgress,
                capability.transition.strategySelection,
                capability.transition.appearance, capability.motionPlan);
            if (timing) record(timing->transitionEvaluationMilliseconds,
                evaluationStart);
            if (!frame.valid)
            {
                result.status = VisualPresentationStatus::Invalid;
                return result;
            }
            result.status = VisualPresentationStatus::Resolved;
            result.state = sequenceTime->linearProgress < .5 ? first.state :
                second.state;
            result.state.width = (std::max)(first.state.width,
                second.state.width);
            result.state.height = (std::max)(first.state.height,
                second.state.height);
            result.transitionFrame = std::move(frame);
            result.temporalSegment = *sequenceTime;
            return result;
        }
        if (!sequenceResolution.IsResolved())
        {
            result.status = VisualPresentationStatus::Invalid;
            result.failureReason =
                L"Temporal transition chain is invalid or ambiguous.";
            return result;
        }

        const auto generatedStart = timing ? Clock::now() : Clock::time_point{};
        const auto generated = ResolveGeneratedVisual(graph, store, nodeId,
            temporal);
        if (timing) record(timing->inputResolutionMilliseconds, generatedStart);
        if (!generated.IsResolved())
        {
            result.status = VisualPresentationStatus::Invalid;
            return result;
        }
        if (generated.result->mathematicalGeometry)
        {
            result.status = VisualPresentationStatus::Resolved;
            result.state.width = 600;
            result.state.height = 400;
            result.mathematicalGeometry = generated.result->mathematicalGeometry;
            return result;
        }

        const auto inputStart = timing ? Clock::now() : Clock::time_point{};
        auto first = resolve(generated.result->inputA);
        auto second = generated.result->inputB
            ? std::optional<ResolvedVisualPresentation>{resolve(
                *generated.result->inputB)} : std::nullopt;
        if (timing) record(timing->inputResolutionMilliseconds, inputStart);
        if (!first.IsResolved() || (RequiresSecondVisual(
                generated.result->kind) && (!second || !second->IsResolved())))
        {
            result.status = VisualPresentationStatus::Invalid;
            return result;
        }

        const auto kind = generated.result->kind;
        const double t = generated.result->easedProgress;
        if (kind == GeneratedVisualKind::ChartTransition ||
            kind == GeneratedVisualKind::FunctionChartTransition)
        {
            if (second && generated.result->universalTransition &&
                generated.result->motionPlan)
            {
                const auto geometryStart = timing ? Clock::now() :
                    Clock::time_point{};
                const auto source = BuildEditorStateTransitionGeometry(
                    first.state);
                const auto target = BuildEditorStateTransitionGeometry(
                    second->state);
                if (timing) record(timing->geometryGenerationMilliseconds,
                    geometryStart);
                if (source && target)
                {
                    const auto evaluationStart = timing ? Clock::now() :
                        Clock::time_point{};
                    auto frame = EvaluatePresentedTransition(
                        *generated.result->universalTransition, *source, *target,
                        t, generated.result->strategySelection,
                        generated.result->appearance,
                        *generated.result->motionPlan);
                    if (timing) record(
                        timing->transitionEvaluationMilliseconds,
                        evaluationStart);
                    if (frame.valid)
                    {
                        result.status = VisualPresentationStatus::Resolved;
                        result.state = t < .5 ? first.state : second->state;
                        result.transitionFrame = std::move(frame);
                        return result;
                    }
                }
            }
            if (!second || first.state.functionEnabled ||
                second->state.functionEnabled ||
                first.state.chartType != second->state.chartType ||
                (first.state.chartType != 0 && first.state.chartType != 1 &&
                    first.state.chartType != 2) ||
                first.state.data.size() != second->state.data.size() ||
                first.state.data.empty() ||
                first.state.xData.mode != second->state.xData.mode)
            {
                result.status = VisualPresentationStatus::Unsupported;
                result.failureReason = L"Chart Transition inputs are incompatible.";
                return result;
            }
            result.state = t < .5 ? first.state : second->state;
            result.state.width = static_cast<int>(std::lround(
                first.state.width + (second->state.width - first.state.width) * t));
            result.state.height = static_cast<int>(std::lround(
                first.state.height + (second->state.height - first.state.height) * t));
            result.state.colorRule.unifiedColor = InterpolateColor(
                first.state.colorRule.unifiedColor,
                second->state.colorRule.unifiedColor, t);
            for (std::size_t index = 0; index < result.state.data.size(); ++index)
            {
                const auto& a = first.state.data[index];
                const auto& b = second->state.data[index];
                if (!std::isfinite(a.value) || !std::isfinite(b.value))
                {
                    result.status = VisualPresentationStatus::Invalid;
                    return result;
                }
                result.state.data[index].value = static_cast<float>(a.value +
                    (b.value - a.value) * t);
                result.state.data[index].color = InterpolateColor(a.color,
                    b.color, t);
                result.state.data[index].opacity = static_cast<int>(std::lround(
                    a.opacity + (b.opacity - a.opacity) * t));
            }
            if (result.state.xData.mode == XData::Mode::Explicit)
            {
                if (first.state.xData.values.size() < result.state.data.size() ||
                    second->state.xData.values.size() < result.state.data.size())
                {
                    result.status = VisualPresentationStatus::Invalid;
                    return result;
                }
                for (std::size_t index = 0; index < result.state.data.size();
                    ++index)
                {
                    const double a = first.state.xData.values[index];
                    const double b = second->state.xData.values[index];
                    if (!std::isfinite(a) || !std::isfinite(b))
                    {
                        result.status = VisualPresentationStatus::Invalid;
                        return result;
                    }
                    result.state.xData.values[index] = a + (b - a) * t;
                }
            }
            result.status = VisualPresentationStatus::Resolved;
            return result;
        }

        if (!first.state.functionEnabled ||
            (RequiresSecondVisual(kind) &&
                (!second || !second->state.functionEnabled)))
        {
            result.status = VisualPresentationStatus::Unsupported;
            return result;
        }
        if (second && !CompatibleFunctionDomains(first.state, second->state))
        {
            result.status = VisualPresentationStatus::Unsupported;
            return result;
        }
        result = first;
        const auto semantic = EvaluateFunctionGeneratedSemantic(
            *generated.result);
        if (!semantic.valid)
        {
            result.status = VisualPresentationStatus::Invalid;
            return result;
        }
        if (semantic.morphFunction)
        {
            std::wostringstream weight;
            weight << std::setprecision(17) << semantic.easedProgress;
            result.state.functionExpression = L"(1-(" + weight.str() +
                L"))*(" + first.state.functionExpression + L")+(" +
                weight.str() + L")*(" + second->state.functionExpression + L")";
        }
        MathematicalAnalysisState analysis{};
        if (semantic.showPointAndTangent)
        {
            analysis.pointEnabled = 1;
            analysis.tangentEnabled = 1;
            analysis.firstDerivativeEnabled = 1;
            analysis.secondDerivativeEnabled = 0;
            analysis.pointSource = AnalysisParameterSource::Transition;
            analysis.pointX = semantic.pointX;
        }
        else if (semantic.showIntegral)
        {
            analysis.pointEnabled = 0;
            analysis.tangentEnabled = 0;
            analysis.firstDerivativeEnabled = 0;
            analysis.secondDerivativeEnabled = 0;
            analysis.integralEnabled = 1;
            analysis.integralUpperSource = AnalysisParameterSource::Transition;
            analysis.integralA = semantic.integralA;
            analysis.integralB = semantic.integralB;
        }
        result.analysis = analysis;
        if (const auto function = EvaluableFunction::Create(
                result.state.functionExpression, result.state.functionXMin,
                result.state.functionXMax))
            result.analysisResult = EvaluateAnalysis(*function, analysis);
        result.status = VisualPresentationStatus::Resolved;
        return result;
    };
    return resolve(requestedNodeId);
}
}
