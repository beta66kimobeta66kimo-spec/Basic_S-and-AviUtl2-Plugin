#include "Workflow/RelationSamplingWorkflowNode.h"

#include <charconv>
#include <cmath>
#include <sstream>

namespace Workflow
{
namespace
{
class RelationSamplingEvaluator final : public INodeEvaluator
{
public:
    explicit RelationSamplingEvaluator(
        std::shared_ptr<RelationSamplingNodeState> state)
        : state_(std::move(state)) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext& context) const override
    {
        const auto found = context.inputs.find(kRelationSamplingInputPortId);
        const auto* relation = found == context.inputs.end() ||
            found->second.size() != 1 ? nullptr :
            found->second.front().AsRelation();
        if (!relation || !state_)
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                "Relation Sampling requires a MathematicalRelation input.");
        auto sampled = Mathematics::SampleRelationToDataset(
            *relation, state_->specification);
        if (sampled.status != Mathematics::RelationDatasetStatus::Ready ||
            !sampled.dataset)
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                "Relation Sampling could not produce a typed dataset.");
        auto output = RuntimeValue::Dataset(std::move(*sampled.dataset));
        if (!output)
            return NodeEvaluationResult::Failure(EvaluationError::InvalidOutput,
                "Relation Sampling produced an invalid typed dataset.");
        NodeOutputs outputs;
        outputs.emplace(kRelationSamplingDatasetOutputPortId, std::move(*output));
        return NodeEvaluationResult::Success(std::move(outputs));
    }

private:
    std::shared_ptr<RelationSamplingNodeState> state_;
};
}

RelationSamplingNodeController::RelationSamplingNodeController(NodeId nodeId,
    std::shared_ptr<RelationSamplingNodeState> state,
    WorkflowRuntime& runtime) noexcept
    : nodeId_(std::move(nodeId)), state_(std::move(state)), runtime_(&runtime) {}

const RelationSamplingNodeState& RelationSamplingNodeController::State() const noexcept
{
    return *state_;
}

bool RelationSamplingNodeController::Apply(
    Mathematics::RelationSamplingSpecification specification)
{
    if (!state_ || !runtime_) return false;
    // Validate without requiring a relation. This preserves draft/canonical
    // separation and rejects unbounded allocations at Apply time.
    if (!std::isfinite(specification.start) || !std::isfinite(specification.end) ||
        (specification.mode == Mathematics::RelationSamplingMode::StepSize &&
            (!std::isfinite(specification.stepSize) || specification.stepSize == 0.0)) ||
        (specification.mode == Mathematics::RelationSamplingMode::SampleCount &&
            (specification.sampleCount == 0 || specification.sampleCount >
                Mathematics::kMaximumRelationDatasetSamples))) return false;
    state_->specification = specification;
    ++state_->revision;
    return runtime_->MarkNodeDirty(nodeId_);
}

bool RegisterRelationSamplingWorkflowNode(WorkflowRuntime& runtime, NodeId nodeId,
    std::shared_ptr<RelationSamplingNodeState> state,
    std::string label, std::string name)
{
    if (!state) return false;
    const NodeId stable = nodeId;
    WorkflowNode node(std::move(nodeId), "relation-sampling",
        std::move(label), std::move(name));
    if (!node.AddPort({kRelationSamplingInputPortId, node.Id(),
            PortDirection::Input, ValueType::MathematicalRelation, true,
            ConnectionCardinality::Single}) ||
        !node.AddPort({kRelationSamplingDatasetOutputPortId, node.Id(),
            PortDirection::Output, ValueType::Dataset, false,
            ConnectionCardinality::Multiple}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None) return false;
    if (!runtime.RegisterEvaluator(stable,
        std::make_shared<RelationSamplingEvaluator>(std::move(state))))
    {
        (void)runtime.RemoveNode(stable);
        return false;
    }
    return true;
}

std::string SerializeRelationSamplingSpecification(
    const Mathematics::RelationSamplingSpecification& value)
{
    std::ostringstream output;
    output.precision(17);
    output << "v1;" << static_cast<int>(value.mode) << ';' << value.start << ';'
        << value.end << ';' << value.stepSize << ';' << value.sampleCount << ';'
        << static_cast<int>(value.endpointPolicy);
    return output.str();
}

bool DeserializeRelationSamplingSpecification(std::string_view serialized,
    Mathematics::RelationSamplingSpecification& result)
{
    std::istringstream input{std::string(serialized)};
    std::string version;
    int mode = -1, endpoint = -1;
    char separator = 0;
    Mathematics::RelationSamplingSpecification candidate;
    if (!std::getline(input, version, ';') || version != "v1" ||
        !(input >> mode >> separator) || separator != ';' ||
        !(input >> candidate.start >> separator) || separator != ';' ||
        !(input >> candidate.end >> separator) || separator != ';' ||
        !(input >> candidate.stepSize >> separator) || separator != ';' ||
        !(input >> candidate.sampleCount >> separator) || separator != ';' ||
        !(input >> endpoint) || !input.eof() || mode < 0 || mode > 1 ||
        endpoint < 0 || endpoint > 3) return false;
    candidate.mode = static_cast<Mathematics::RelationSamplingMode>(mode);
    candidate.endpointPolicy =
        static_cast<Mathematics::SamplingEndpointPolicy>(endpoint);
    result = candidate;
    return true;
}
}
