#pragma once

#include "GeneratedVisual.h"
#include "WorkflowGraph.h"
#include "WorkflowInstanceState.h"
#include "TemporalEvaluationContext.h"

#include <optional>

namespace Workflow
{
enum class GeneratedVisualResolutionStatus
{
    Resolved,
    MissingState,
    MissingInput,
    AmbiguousInput,
    InvalidConnection,
    Unsupported
};

struct GeneratedVisualResolution
{
    GeneratedVisualResolutionStatus status =
        GeneratedVisualResolutionStatus::MissingState;
    std::optional<GeneratedVisualResult> result;

    [[nodiscard]] bool IsResolved() const noexcept
    {
        return status == GeneratedVisualResolutionStatus::Resolved &&
            result && result->IsValid();
    }
};

[[nodiscard]] GeneratedVisualResolution ResolveGeneratedVisual(
    const WorkflowGraph& graph, const WorkflowInstanceStore& store,
    const NodeId& transitionNodeId,
    TemporalEvaluationContext temporalContext) noexcept;
}
