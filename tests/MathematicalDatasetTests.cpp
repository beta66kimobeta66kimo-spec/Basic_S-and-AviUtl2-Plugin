#include "IntegralDecomposition.h"
#include "DatasetChartAdapter.h"
#include "ChartSegmentTopology.h"
#include "PiecewiseFunction.h"
#include "RelationDatasetSampling.h"
#include "Workflow/RelationSamplingWorkflowNode.h"
#include "Workflow/OutputWorkflowNode.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <memory>

namespace
{
void Require(bool value, const char* message)
{
    if (!value)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::abort();
    }
}

Mathematics::MathematicalRelation Parse(std::wstring_view source)
{
    auto parsed = Mathematics::ParseMathematicalRelation(source);
    Require(parsed.valid, "relation parses");
    return std::move(parsed.relation);
}

const DataModel::DatasetCell& Cell(const DataModel::TypedDataset& dataset,
    std::size_t row, std::size_t column)
{
    return dataset.rows.at(row).cells.at(column);
}

class RelationProducer final : public Workflow::INodeEvaluator
{
public:
    explicit RelationProducer(std::wstring source) : source_(std::move(source)) {}
    Workflow::NodeEvaluationResult Evaluate(
        const Workflow::NodeEvaluationContext&) const override
    {
        auto parsed = Mathematics::ParseMathematicalRelation(source_);
        auto value = parsed.valid ? Workflow::RuntimeValue::Relation(
            std::move(parsed.relation)) : std::nullopt;
        if (!value) return Workflow::NodeEvaluationResult::Failure(
            Workflow::EvaluationError::InvalidOutput, "invalid relation");
        Workflow::NodeOutputs outputs;
        outputs.emplace(Workflow::PortId{"relation.out"}, std::move(*value));
        return Workflow::NodeEvaluationResult::Success(std::move(outputs));
    }
private:
    std::wstring source_;
};
}

int main()
{
    {
        const auto topology = ChartSegmentTopology::Build(5,
            std::vector<std::uint8_t>{1, 0, 1, 0, 1});
        Require(ChartSegmentTopology::IsValid(topology),
            "chart segment topology accepts bounded segment starts");
        Require(topology.count == 5 && topology.segmentStarts[2] == 1 &&
            topology.segmentStarts[4] == 1,
            "chart segment topology preserves gap/group boundaries");
        const auto ranges = ChartSegmentTopology::BuildRanges(5,
            std::vector<std::uint8_t>{1, 0, 1, 0, 1});
        Require(ranges.size() == 3 && ranges[0] == std::pair<std::size_t,
            std::size_t>{0, 2} && ranges[1] == std::pair<std::size_t,
            std::size_t>{2, 4} && ranges[2] == std::pair<std::size_t,
            std::size_t>{4, 5},
            "line consumer ranges never bridge Dataset gaps or groups");
        auto invalid = topology;
        invalid.segmentStarts[0] = 0;
        Require(!ChartSegmentTopology::IsValid(invalid),
            "chart segment topology rejects missing first boundary");
    }
    using namespace Mathematics;
    using DataModel::DatasetCellStatus;

    DataModel::TypedDataset semantic;
    semantic.columns = {{"x", "x", DataModel::DatasetColumnRole::IndependentVariable},
        {"y", "y", DataModel::DatasetColumnRole::DependentVariable}};
    semantic.rows = {{1, {DataModel::DatasetCell::Finite(1.0),
        {DatasetCellStatus::Undefined, 0.0}}, {"source", "r1", "b1"}}};
    Require(semantic.IsValid(), "typed dataset accepts undefined without fake zero");
    Require(!semantic.rows[0].cells[1].HasFiniteValue(),
        "undefined remains semantically non-finite");

    MathematicalParameterTrack track;
    track.range = {-10.0, 10.0, FunctionExpression::VariableIdentifier::X};
    track.handles = {{"start", -2.0, ParameterHandleRole::Start, true},
        {"end", 2.0, ParameterHandleRole::End, true}};
    Require(std::abs(*MapParameterToScreen(track.range, 0.0, 10.0, 110.0) - 60.0) < 1e-12,
        "parameter maps to screen");
    Require(std::abs(*MapScreenToParameter(track.range, 85.0, 10.0, 110.0) -
        5.0) < 1e-12, "screen maps back to mathematical parameter");
    Require(SetParameterHandleValue(track, "start", 4.0) &&
        track.handles[0].value == 4.0, "handle drag preserves role even when reversed");
    Require(AddManualSplitMarker(track, 2.0) && AddManualSplitMarker(track, -1.0),
        "manual split markers add");
    Require(OrderedParameterMarkers(track) == std::vector<double>({-1.0, 2.0}),
        "markers have deterministic mathematical ordering");
    Require(RemoveManualSplitMarker(track, "manual.split.1"),
        "manual marker removal");
    Require(track.handles[0].role == ParameterHandleRole::Start &&
        track.handles[1].role == ParameterHandleRole::End,
        "crossed parameter handles retain mathematical Start/End roles");

    const auto square = Parse(L"y=x^2");
    RelationSamplingSpecification step;
    step.start = -2.0; step.end = 2.0;
    step.mode = RelationSamplingMode::StepSize; step.stepSize = 1.0;
    const auto squareData = SampleRelationToDataset(square, step);
    Require(squareData.status == RelationDatasetStatus::Ready &&
        squareData.dataset && squareData.dataset->rows.size() == 5,
        "step sampling returns five deterministic rows");
    Require(squareData.dataset->origin == DataModel::DatasetOrigin::Derived &&
        !squareData.dataset->originalObservationCount &&
        squareData.dataset->Cardinality()->derivedRecordCount == 5,
        "relation sampling identifies derived records without inventing observations");
    Require(Cell(*squareData.dataset, 0, 0).value == -2.0 &&
        Cell(*squareData.dataset, 0, 1).value == 4.0 &&
        Cell(*squareData.dataset, 4, 0).value == 2.0,
        "y=x^2 sampled values and order");

    RelationSamplingSpecification count = step;
    count.mode = RelationSamplingMode::SampleCount;
    count.sampleCount = 4;
    count.endpointPolicy = SamplingEndpointPolicy::ExcludeBoth;
    const auto countData = SampleRelationToDataset(square, count);
    Require(countData.dataset && countData.dataset->rows.size() == 4 &&
        Cell(*countData.dataset, 0, 0).value > -2.0 &&
        Cell(*countData.dataset, 3, 0).value < 2.0,
        "sample-count endpoint policy");

    const auto reciprocal = Parse(L"y=1/x");
    const auto reciprocalData = SampleRelationToDataset(reciprocal, step);
    Require(reciprocalData.dataset &&
        Cell(*reciprocalData.dataset, 2, 1).status == DatasetCellStatus::Undefined &&
        !Cell(*reciprocalData.dataset, 2, 1).HasFiniteValue(),
        "1/x preserves typed undefined at zero");

    RelationSamplingSpecification zeroStep = step;
    zeroStep.stepSize = 0.0;
    Require(SampleRelationToDataset(square, zeroStep).status ==
        RelationDatasetStatus::InvalidSpecification,
        "zero step fails closed");
    RelationSamplingSpecification excessive = count;
    excessive.sampleCount = kMaximumRelationDatasetSamples + 1;
    Require(SampleRelationToDataset(square, excessive).status ==
        RelationDatasetStatus::TooManySamples,
        "bounded sample count rejects over-limit requests");
    RelationSamplingSpecification reversedSamples = step;
    reversedSamples.start = 2.0;
    reversedSamples.end = -2.0;
    const auto reversedData = SampleRelationToDataset(square, reversedSamples);
    Require(reversedData.dataset &&
        Cell(*reversedData.dataset, 0, 0).value == 2.0 &&
        Cell(*reversedData.dataset,
            reversedData.dataset->rows.size() - 1, 0).value == -2.0,
        "reversed sampling preserves requested mathematical orientation");

    const auto xFromY = Parse(L"x=y^2");
    const auto xFromYData = SampleRelationToDataset(xFromY, step);
    Require(xFromYData.dataset && xFromYData.dataset->columns[0].id == "y" &&
        xFromYData.dataset->columns[1].id == "x",
        "XFromY samples y as independent variable");

    const auto parametric = Parse(L"x=cos(t); y=sin(t)");
    const auto parametricData = SampleRelationToDataset(parametric, count);
    Require(parametricData.dataset && parametricData.dataset->columns.size() == 3 &&
        parametricData.dataset->columns[0].id == "t" &&
        parametricData.dataset->columns[1].id == "x" &&
        parametricData.dataset->columns[2].id == "y",
        "parametric sampling preserves t,x,y schema");

    const auto implicit = Parse(L"x^2+y^2=1");
    Require(SampleRelationToDataset(implicit, step).status ==
        RelationDatasetStatus::UnsupportedRelation,
        "general implicit relation fails closed");

    const auto multiBranch = Parse(L"y=x; y=-x");
    const auto multiBranchData = SampleRelationToDataset(multiBranch, count);
    Require(multiBranchData.dataset &&
        multiBranchData.dataset->rows.size() == count.sampleCount * 2 &&
        multiBranchData.dataset->rows.front().provenance.branchId ==
            "relation.1" &&
        multiBranchData.dataset->rows[count.sampleCount].provenance.branchId ==
            "relation.2",
        "multi-branch Dataset rows retain deterministic branch provenance");

    IntegralDecompositionSpecification reversed;
    reversed.start = 2.0; reversed.end = -2.0;
    reversed.mode = IntegralDecompositionMode::Manual;
    reversed.manualSplitPoints = {0.0};
    const auto reverseResult = DecomposeIntegral(square, reversed);
    const auto forwardResult = DecomposeIntegral(square,
        {-2.0, 2.0, IntegralDecompositionMode::Manual, {0.0}});
    Require(reverseResult.valid && forwardResult.valid &&
        reverseResult.segments.front().start == 2.0 &&
        std::abs(reverseResult.total.value + forwardResult.total.value) < 1e-6,
        "reversed integral bounds preserve orientation and sign");

    const auto singular = DecomposeIntegral(reciprocal,
        {-1.0, 1.0, IntegralDecompositionMode::Automatic, {}});
    Require(singular.valid && singular.segments.size() >= 2 &&
        singular.total.kind != IntegralResultKind::Finite,
        "1/x is decomposed and never reported as finite symmetric zero");

    PiecewiseFunctionDefinition piecewise;
    PiecewiseBranch left;
    left.expression = L"y=-1";
    left.domain = {true, -2.0, true, true, 0.0, false};
    PiecewiseBranch right;
    right.expression = L"y=1";
    right.domain = {true, 0.0, true, true, 2.0, true};
    piecewise.branches = {left, right};
    const auto piecewiseRelation = BuildPiecewiseMathematicalRelation(
        piecewise, FunctionOutputRange{});
    Require(piecewiseRelation.valid, "piecewise decomposition fixture parses");
    const auto structural = DecomposeIntegral(piecewiseRelation.relation,
        {-2.0, 2.0, IntegralDecompositionMode::Structural, {}});
    Require(structural.valid && structural.segments.size() == 2 &&
        structural.track.markers.size() == 1 &&
        structural.track.markers.front().kind ==
            ParameterMarkerKind::Structural &&
        structural.total.kind == IntegralResultKind::Finite &&
        std::abs(structural.total.value) < 1e-6,
        "piecewise structural boundary produces typed segments and total");
    const auto manual = DecomposeIntegral(square,
        {-2.0, 2.0, IntegralDecompositionMode::Manual, {1.0, -1.0, 0.0}});
    Require(manual.valid && manual.segments.size() == 4 &&
        manual.track.markers.size() == 3 &&
        manual.track.markers[0].value == -1.0 &&
        manual.track.markers[2].value == 1.0,
        "manual split points are ordered without changing integral bounds");

    Workflow::WorkflowRuntime runtime;
    const Workflow::NodeId producerId{"relation.producer"};
    Workflow::WorkflowNode producer(producerId, "relation", "Relation", "Relation");
    Require(producer.AddPort({Workflow::PortId{"relation.out"}, producerId,
        Workflow::PortDirection::Output, Workflow::ValueType::MathematicalRelation,
        false, Workflow::ConnectionCardinality::Multiple}) &&
        runtime.AddNode(std::move(producer)) == Workflow::NodeAddError::None &&
        runtime.RegisterEvaluator(producerId,
            std::make_shared<RelationProducer>(L"y=x^2")),
        "relation producer registration");
    auto samplerState = std::make_shared<Workflow::RelationSamplingNodeState>();
    samplerState->specification = step;
    const Workflow::NodeId samplerId{"relation.sampler"};
    Require(Workflow::RegisterRelationSamplingWorkflowNode(runtime, samplerId,
        samplerState), "Relation Sampling Workflow node registration");
    Require(runtime.AddConnection({Workflow::ConnectionId{"relation-sample"},
        producerId, Workflow::PortId{"relation.out"}, samplerId,
        Workflow::kRelationSamplingInputPortId}).IsValid(),
        "typed MathematicalRelation connects to sampler");
    const auto execution = runtime.Execute(samplerId);
    const auto* output = runtime.Output(samplerId,
        Workflow::kRelationSamplingDatasetOutputPortId);
    Require(execution.IsSuccess() && output && output->AsDataset() &&
        output->AsDataset()->rows.size() == 5,
        "Workflow sampler emits real Dataset payload");

    Workflow::WorkflowInstanceStore chartStore;
    const Workflow::NodeId chartId{"dataset.chart"};
    Require(Workflow::RegisterChartWorkflowNode(runtime, chartStore, chartId,
        Workflow::ResourceId{"dataset.chart.visual"}),
        "Chart registers a distinct typed Dataset input");
    const Workflow::NodeId manualDataNode{"manual.data"};
    const Workflow::ResourceId manualDataResource{"manual.series"};
    Require(chartStore.RegisterDataNode(manualDataNode, manualDataResource) ==
            Workflow::InstanceStateError::None &&
        chartStore.SetData(manualDataResource,
            DataModel::DataSeries{{{0.0, 7.0}, {1.0, 8.0}}}) ==
            Workflow::InstanceStateError::None &&
        chartStore.BindVisualData(chartId, manualDataResource) ==
            Workflow::InstanceStateError::None,
        "manual Chart Series state exists independently before Dataset connect");
    Require(runtime.AddConnection({Workflow::ConnectionId{"dataset-chart"},
        samplerId, Workflow::kRelationSamplingDatasetOutputPortId, chartId,
        Workflow::kChartDatasetInputPortId}).IsValid(),
        "Dataset output connects to Chart Dataset input");
    const auto chartExecution = runtime.Execute(chartId);
    Require(chartExecution.IsSuccess() && runtime.Output(chartId,
        Workflow::kVisualOutputPortId) != nullptr,
        "Dataset-driven Chart evaluates through existing VisualOutput runtime");
    const auto* chartVisual = chartStore.FindVisual(chartId);
    Require(chartVisual && chartVisual->dataBinding &&
        chartVisual->dataBinding->resourceId == manualDataResource,
        "Dataset input does not overwrite the stored manual Series binding");
    DataModel::DatasetChartMapping savedMapping{
        DataModel::DatasetChartMappingMode::Explicit, "x", "y", {}};
    Require(chartStore.SetDatasetChartMapping(chartId, savedMapping) ==
        Workflow::InstanceStateError::None &&
        chartStore.FindVisual(chartId)->datasetChartMapping == savedMapping,
        "stable Dataset mapping persists in canonical visual state");
    Require(!runtime.AddConnection({Workflow::ConnectionId{"dataset-visual"},
        samplerId, Workflow::kRelationSamplingDatasetOutputPortId, chartId,
        Workflow::kVisualOutputPortId}).IsValid(),
        "Dataset cannot connect to a VisualOutput port");
    Require(runtime.RemoveConnection(Workflow::ConnectionId{"dataset-chart"}) &&
        chartStore.FindVisual(chartId)->dataBinding &&
        chartStore.FindVisual(chartId)->dataBinding->resourceId ==
            manualDataResource,
        "disconnecting Dataset restores manual authority without data loss");

    const std::string persisted = Workflow::SerializeRelationSamplingSpecification(step);
    RelationSamplingSpecification restored;
    Require(Workflow::DeserializeRelationSamplingSpecification(persisted, restored) &&
        restored.start == step.start && restored.end == step.end &&
        restored.stepSize == step.stepSize && restored.endpointPolicy == step.endpointPolicy,
        "sampling specification persistence round-trip");

    const auto squareMapping = DataModel::ResolveAutomaticChartMapping(
        *squareData.dataset);
    Require(squareMapping && squareMapping->xColumnId == "x" &&
        squareMapping->yColumnId == "y", "YFromX auto chart mapping");
    const auto squareChart = DataModel::AdaptDatasetForChart(
        *squareData.dataset, {});
    Require(squareChart.IsReady() && squareChart.data->segments.size() == 1 &&
        squareChart.data->segments.front().data.points.size() == 5,
        "finite Dataset adapts to one chart segment");

    const auto reciprocalChart = DataModel::AdaptDatasetForChart(
        *reciprocalData.dataset, {});
    Require(reciprocalChart.IsReady() &&
        reciprocalChart.data->finitePointCount == 4 &&
        reciprocalChart.data->segments.size() == 2,
        "undefined sample is omitted and terminates the line segment");
    Require(reciprocalChart.data->segments[0].data.points.back().x < 0.0 &&
        reciprocalChart.data->segments[1].data.points.front().x > 0.0,
        "reciprocal branches do not bridge across undefined zero");

    const auto xFromYMapping = DataModel::ResolveAutomaticChartMapping(
        *xFromYData.dataset);
    Require(xFromYMapping && xFromYMapping->xColumnId == "y" &&
        xFromYMapping->yColumnId == "x", "XFromY auto mapping follows roles");
    DataModel::DatasetChartMapping cartesianMapping{
        DataModel::DatasetChartMappingMode::Explicit, "x", "y", {}};
    Require(DataModel::AdaptDatasetForChart(*xFromYData.dataset,
        cartesianMapping).IsReady(), "XFromY explicit Cartesian mapping");

    const auto parametricMapping = DataModel::ResolveAutomaticChartMapping(
        *parametricData.dataset);
    Require(parametricMapping && parametricMapping->xColumnId == "x" &&
        parametricMapping->yColumnId == "y",
        "parametric auto mapping prefers Cartesian x/y");
    const auto parametricChart = DataModel::AdaptDatasetForChart(
        *parametricData.dataset, {});
    Require(parametricChart.IsReady() &&
        parametricChart.data->segments.front().sourceRowIds.front() == 1 &&
        parametricChart.data->segments.front().sourceRowIds.back() == 4,
        "parametric adapter preserves parameter row order");

    const auto reversedChart = DataModel::AdaptDatasetForChart(
        *reversedData.dataset, {});
    Require(reversedChart.IsReady() &&
        reversedChart.data->segments.front().data.points.front().x == 2.0 &&
        reversedChart.data->segments.front().data.points.back().x == -2.0,
        "chart adapter preserves reversed sampling order");

    const auto multiChart = DataModel::AdaptDatasetForChart(
        *multiBranchData.dataset, {});
    Require(multiChart.IsReady() && multiChart.data->segments.size() == 2 &&
        multiChart.data->segments[0].seriesId == "relation.1" &&
        multiChart.data->segments[1].seriesId == "relation.2",
        "relation provenance creates non-connecting chart series");

    DataModel::DatasetChartMapping invalidMapping{
        DataModel::DatasetChartMappingMode::Explicit, "missing", "y", {}};
    const auto invalidChart = DataModel::AdaptDatasetForChart(
        *squareData.dataset, invalidMapping);
    Require(!invalidChart.IsReady() && invalidChart.status ==
        DataModel::DatasetChartAdaptationStatus::MissingXColumn,
        "invalid explicit mapping fails without silent remap");

    std::cout << "MathematicalDatasetTests passed\n";
}
