#pragma once

#include "WorkflowNode.h"
#include "WorkflowRuntimeValue.h"

#include <cstdint>
#include <map>
#include <stop_token>
#include <string>
#include <vector>

namespace Workflow
{
using NodeInputs = std::map<PortId, std::vector<RuntimeValue>>;
using NodeOutputs = std::map<PortId, RuntimeValue>;

struct NodeEvaluationContext
{
    const WorkflowNode& node;
    const NodeInputs& inputs;
    std::uint64_t generation = 0;
    std::stop_token stop{};
};

enum class EvaluationError
{
    None,
    EvaluatorRejected,
    EvaluatorException,
    InvalidOutput
};

struct NodeEvaluationResult
{
    EvaluationError error = EvaluationError::None;
    NodeOutputs outputs;
    std::string message;

    [[nodiscard]] bool IsSuccess() const noexcept
    {
        return error == EvaluationError::None;
    }

    static NodeEvaluationResult Success(NodeOutputs outputs = {});
    static NodeEvaluationResult Failure(
        EvaluationError error, std::string message = {});
};

class INodeEvaluator
{
public:
    virtual ~INodeEvaluator() = default;
    virtual NodeEvaluationResult Evaluate(
        const NodeEvaluationContext& context) const = 0;
};
}
