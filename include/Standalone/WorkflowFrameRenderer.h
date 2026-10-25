#pragma once

#include "Application/EditorApplicationServices.h"
#include "Rendering/RgbaSurface.h"

#include <set>

namespace Standalone {

enum class WorkflowFrameStatus {
    Rendered,
    Missing,
    Invalid,
    UnsupportedGeneratedPrimitive,
    Cycle,
};

struct WorkflowFrameResult {
    WorkflowFrameStatus status = WorkflowFrameStatus::Missing;
    Rendering::RgbaSurface surface;
    std::size_t evaluatedNodes = 0;
    std::size_t intermediateBytes = 0;
    [[nodiscard]] bool IsRendered() const noexcept {
        return status == WorkflowFrameStatus::Rendered;
    }
};

struct WorkflowTransitionPreviewTiming {
    double storeCopyMilliseconds = 0.0;
    double inputResolutionMilliseconds = 0.0;
    double geometryGenerationMilliseconds = 0.0;
    double transitionEvaluationMilliseconds = 0.0;
    double rasterizationMilliseconds = 0.0;
    double totalRenderMilliseconds = 0.0;
};

// Deterministic Standalone adapter over the application-owned Workflow
// resolver. The supplied temporal context is the only frame-time authority.
[[nodiscard]] WorkflowFrameResult RenderWorkflowFrame(
    const Workflow::WorkflowRuntime& runtime,
    const Workflow::WorkflowInstanceStore& store,
    const Workflow::NodeId& outputNode,
    Workflow::TemporalEvaluationContext temporal,
    int width, int height,
    WorkflowTransitionPreviewTiming* timing = nullptr);

// Hosted editors evaluate an unapplied Transition candidate against a
// preview-only copy of the instance store.  The canonical store and global
// playback authority are never changed.
[[nodiscard]] WorkflowFrameResult RenderWorkflowTransitionPreviewFrame(
    const Workflow::WorkflowRuntime& runtime,
    const Workflow::WorkflowInstanceStore& canonicalStore,
    const Workflow::NodeId& transitionNode,
    const Workflow::TransitionNodeState& candidate,
    Workflow::TemporalEvaluationContext temporal,
    int width, int height,
    WorkflowTransitionPreviewTiming* timing = nullptr);

} // namespace Standalone
