#include "Workflow/WorkflowEvaluator.h"

#include <utility>

namespace Workflow
{
NodeEvaluationResult NodeEvaluationResult::Success(NodeOutputs outputs)
{
    return {EvaluationError::None, std::move(outputs), {}};
}

NodeEvaluationResult NodeEvaluationResult::Failure(
    EvaluationError error, std::string message)
{
    if (error == EvaluationError::None) error = EvaluationError::EvaluatorRejected;
    return {error, {}, std::move(message)};
}
}
