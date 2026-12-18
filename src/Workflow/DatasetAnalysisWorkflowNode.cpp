#include "DatasetInspection.h"
#include "Workflow/DatasetAnalysisWorkflowNode.h"

#include "Statistics.h"

#include <algorithm>
#include <cmath>

namespace Workflow
{
namespace
{
class DatasetTransformationEvaluator final : public INodeEvaluator
{
public:
    explicit DatasetTransformationEvaluator(
        std::shared_ptr<DatasetTransformationNodeState> state)
        : state_(std::move(state)) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext& context) const override
    {
        const auto found = context.inputs.find(kDatasetTransformInputPortId);
        const auto* input = found == context.inputs.end() ||
            found->second.size() != 1 ? nullptr : found->second.front().AsDataset();
        if (!input || !state_)
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                "Transform Dataset requires one valid TypedDataset input.");
        auto pipeline = state_->pipeline;
        if (pipeline.stableId.empty()) pipeline.stableId = "workflow.transform";
        pipeline.sourceDatasetId = DataModel::DatasetId{
            input->sourceId.empty() ? "workflow.input" : input->sourceId};
        if (!pipeline.outputDatasetId.IsValid())
            pipeline.outputDatasetId = DataModel::DatasetId{
                pipeline.sourceDatasetId.value + ".transformed"};
        if (pipeline.outputDisplayName.empty())
            pipeline.outputDisplayName = L"Transformed Dataset";
        const auto secondaryFound=context.inputs.find(
            kDatasetTransformSecondaryInputPortId);
        const auto* secondary=secondaryFound==context.inputs.end()||
            secondaryFound->second.empty()?nullptr:
            secondaryFound->second.front().AsDataset();
        if(secondary)
            pipeline.secondarySourceDatasetId=DataModel::DatasetId{
                secondary->sourceId.empty()?"workflow.secondary":secondary->sourceId};
        const auto evaluated = DataModel::EvaluateTransformationPipeline(
            *input,secondary,pipeline);
        if (!evaluated.IsReady())
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                evaluated.diagnostics.empty() ? "Dataset transformation failed."
                    : evaluated.diagnostics.front());
        auto output = RuntimeValue::Dataset(evaluated.dataset);
        if (!output)
            return NodeEvaluationResult::Failure(EvaluationError::InvalidOutput,
                "Dataset transformation produced an invalid TypedDataset.");
        NodeOutputs outputs;
        outputs.emplace(kDatasetTransformOutputPortId, std::move(*output));
        return NodeEvaluationResult::Success(std::move(outputs));
    }
private:
    std::shared_ptr<DatasetTransformationNodeState> state_;
};

class DatasetStatisticsEvaluator final : public INodeEvaluator
{
public:
    explicit DatasetStatisticsEvaluator(
        std::shared_ptr<DatasetStatisticsNodeState> state)
        : state_(std::move(state)) {}

    NodeEvaluationResult Evaluate(const NodeEvaluationContext& context) const override
    {
        const auto found = context.inputs.find(kDatasetStatisticsInputPortId);
        const auto* input = found == context.inputs.end() ||
            found->second.size() != 1 ? nullptr : found->second.front().AsDataset();
        if (!input || !state_)
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                "Descriptive Statistics requires one valid TypedDataset input.");
        std::string columnId = state_->columnId;
        if (columnId.empty())
        {
            const auto numeric = std::find_if(input->columns.begin(), input->columns.end(),
                [](const auto& column)
                { return DataModel::IsAnalyticalNumeric(column.valueType); });
            if (numeric == input->columns.end())
                return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                    "Descriptive Statistics requires a numeric column.");
            columnId = numeric->id;
        }
        const auto result = DataModel::ComputeDescriptiveStatistics(*input,
            columnId, state_->percentiles, state_->missingPolicy);
        if (!result.IsReady() || result.validCount == 0 ||
            !std::isfinite(result.mean) || !std::isfinite(result.median))
            return NodeEvaluationResult::Failure(EvaluationError::EvaluatorRejected,
                result.diagnostic.empty() ? "Descriptive statistics failed."
                    : result.diagnostic);
        StatisticsSummary summary;
        summary.count = result.validCount;
        summary.mean = result.mean;
        summary.median = result.median;
        summary.variance = result.populationVariance.value_or(0.0);
        summary.standardDeviation =
            result.populationStandardDeviation.value_or(0.0);
        auto output = RuntimeValue::Statistics(summary);
        if (!output)
            return NodeEvaluationResult::Failure(EvaluationError::InvalidOutput,
                "Descriptive Statistics produced an invalid result.");
        NodeOutputs outputs;
        outputs.emplace(kDatasetStatisticsOutputPortId, std::move(*output));
        return NodeEvaluationResult::Success(std::move(outputs));
    }
private:
    std::shared_ptr<DatasetStatisticsNodeState> state_;
};
}

bool RegisterDatasetTransformationWorkflowNode(WorkflowRuntime& runtime,
    NodeId nodeId, std::shared_ptr<DatasetTransformationNodeState> state,
    std::string label, std::string name)
{
    if (!state) return false;
    const NodeId stable = nodeId;
    WorkflowNode node(std::move(nodeId), "dataset-transform",
        std::move(label), std::move(name));
    if (!node.AddPort({kDatasetTransformInputPortId, node.Id(),
            PortDirection::Input, ValueType::Dataset, true,
            ConnectionCardinality::Single}) ||
        !node.AddPort({kDatasetTransformSecondaryInputPortId, node.Id(),
            PortDirection::Input, ValueType::Dataset, false,
            ConnectionCardinality::Single}) ||
        !node.AddPort({kDatasetTransformOutputPortId, node.Id(),
            PortDirection::Output, ValueType::Dataset, false,
            ConnectionCardinality::Multiple}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None) return false;
    if (!runtime.RegisterEvaluator(stable,
        std::make_shared<DatasetTransformationEvaluator>(std::move(state))))
    { (void)runtime.RemoveNode(stable); return false; }
    return true;
}

bool RegisterDatasetStatisticsWorkflowNode(WorkflowRuntime& runtime,
    NodeId nodeId, std::shared_ptr<DatasetStatisticsNodeState> state,
    std::string label, std::string name)
{
    if (!state) return false;
    const NodeId stable = nodeId;
    WorkflowNode node(std::move(nodeId), "dataset-statistics",
        std::move(label), std::move(name));
    if (!node.AddPort({kDatasetStatisticsInputPortId, node.Id(),
            PortDirection::Input, ValueType::Dataset, true,
            ConnectionCardinality::Single}) ||
        !node.AddPort({kDatasetStatisticsOutputPortId, node.Id(),
            PortDirection::Output, ValueType::StatisticsResult, false,
            ConnectionCardinality::Multiple}) ||
        runtime.AddNode(std::move(node)) != NodeAddError::None) return false;
    if (!runtime.RegisterEvaluator(stable,
        std::make_shared<DatasetStatisticsEvaluator>(std::move(state))))
    { (void)runtime.RemoveNode(stable); return false; }
    return true;
}
}
