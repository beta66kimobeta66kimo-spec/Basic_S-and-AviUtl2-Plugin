#pragma once

#include "EditorState.h"
#include "FunctionAnalysis.h"
#include "Workflow/CrossVisualTransitionRuntime.h"
#include "Workflow/TemporalEvaluationContext.h"
#include "Workflow/TemporalVisualSequence.h"
#include "Workflow/WorkflowGraph.h"
#include "Workflow/WorkflowInstanceState.h"
#include "MathematicalAnimation.h"

#include <functional>
#include <optional>
#include <string>

namespace Workflow
{
enum class VisualPresentationStatus
{
    Resolved,
    Missing,
    Invalid,
    Unsupported,
    Cycle
};

// Evaluated, host-independent presentation instructions.  This is derived
// frame state only: canonical Workflow/Editor state remains owned elsewhere.
struct ResolvedVisualPresentation
{
    VisualPresentationStatus status = VisualPresentationStatus::Missing;
    EditorState state;
    std::optional<MathematicalAnalysisState> analysis;
    std::optional<MathematicalAnalysisResult> analysisResult;
    std::optional<CrossVisualTransitionFrame> transitionFrame;
    std::optional<Mathematics::EvaluatedMathematicalGeometry>
        mathematicalGeometry;
    std::optional<TemporalSegmentEvaluation> temporalSegment;
    std::wstring failureReason;

    [[nodiscard]] bool IsResolved() const noexcept
    { return status == VisualPresentationStatus::Resolved; }
};

// Optional profiling sink.  Null callers pay no clock-query cost and the
// evaluated presentation remains identical.
struct ResolvedVisualPresentationTiming
{
    double inputResolutionMilliseconds = 0.0;
    double geometryGenerationMilliseconds = 0.0;
    double transitionEvaluationMilliseconds = 0.0;
};

using BaseVisualProjection = std::function<std::optional<EditorState>(
    const NodeId&)>;

// Shared semantic authority for Transition/Function/temporal presentation.
// The callback projects only non-transition visual owners; platform-specific
// state acquisition remains outside Core.
[[nodiscard]] ResolvedVisualPresentation ResolveVisualPresentation(
    const WorkflowGraph& graph,
    const WorkflowInstanceStore& store,
    const NodeId& requestedNodeId,
    TemporalEvaluationContext temporal,
    const BaseVisualProjection& projectBaseVisual,
    const NodeId* segmentLocalTransitionId = nullptr,
    ResolvedVisualPresentationTiming* timing = nullptr) noexcept;
}
