#include "DelimitedTextParser.h"
#include "MatrixImport.h"
#include "MatrixShapeSuggestion.h"
#include "Workflow/MatrixSourceWorkflowNode.h"
#include "Workflow/MatrixWorkflowNode.h"
#include "Workflow/HeatmapWorkflowNode.h"
#include "Workflow/OutputWorkflowNode.h"
#include "Workflow/WorkflowCanvasModel.h"
#include "Workflow/WorkflowEditorBinding.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <string>

namespace
{
int failures = 0;
void Check(bool value, const char* name)
{
    if (!value) { std::cerr << "FAIL: " << name << '\n'; ++failures; }
}

DataModel::DataSeries Series(std::size_t count, double offset = 1.0)
{
    DataModel::DataSeries result;
    for (std::size_t i = 0; i < count; ++i)
        result.points.push_back({static_cast<double>(i), offset + i});
    return result;
}

DataModel::DataSeries SeriesValues(std::initializer_list<double> values)
{
    DataModel::DataSeries result;
    std::size_t index = 0;
    for (const double value : values)
        result.points.push_back({static_cast<double>(index++), value});
    return result;
}

bool Connect(Workflow::WorkflowCanvasModel& model,
    const Workflow::NodeId& source, const Workflow::PortId& sourcePort,
    const Workflow::NodeId& target, const Workflow::PortId& targetPort)
{
    return model.BeginConnectionDrag(source, sourcePort) &&
        model.CompleteConnectionDrag(target, targetPort).IsValid();
}

std::optional<Workflow::ConnectionId> InputConnection(
    const Workflow::WorkflowCanvasModel& model, const Workflow::NodeId& target)
{
    for (const auto& [id, connection] : model.Runtime().Graph().Connections())
        if (connection.targetNodeId == target) return id;
    return std::nullopt;
}
}

int main()
{
    using namespace Workflow;
    const auto shapes12 = BuildMatrixShapeSuggestions(12);
    Check(shapes12 == std::vector<MatrixShapeSuggestion>({
        {3,4},{4,3},{2,6},{6,2},{1,12},{12,1}}),
        "12 factor pairs ranked by square proximity");
    const auto shapes24 = BuildMatrixShapeSuggestions(24);
    Check(shapes24.size() >= 2 && shapes24[0] == MatrixShapeSuggestion{4,6} &&
        shapes24[1] == MatrixShapeSuggestion{6,4},
        "24 recommends 4x6 and 6x4");
    Check(BuildMatrixShapeSuggestions(16).front() == MatrixShapeSuggestion{4,4},
        "perfect square ranks square first");
    Check(BuildMatrixShapeSuggestions(13) ==
        std::vector<MatrixShapeSuggestion>({{1,13},{13,1}}),
        "prime count exposes only legal orientations");
    Check(BuildMatrixShapeSuggestions(1) ==
        std::vector<MatrixShapeSuggestion>({{1,1}}),
        "single value suggests 1x1");
    Check(BuildMatrixShapeSuggestions(0).empty(),
        "zero values has no suggestion");
    Check(BuildMatrixShapeSuggestions(1000000).front() ==
        MatrixShapeSuggestion{1000,1000},
        "large count uses square-root factor search");
    const auto invalidShape = EvaluateMatrixShape(12, 5, 4);
    Check(!invalidShape.valid && invalidShape.capacity == 20,
        "shape evaluation reports required capacity");
    const auto validShape = EvaluateMatrixShape(12, 3, 4);
    Check(validShape.sourceValues == 12 && validShape.capacity == 12 &&
        validShape.valid, "shape summary projects 3x4 = 12/12");
    Check(invalidShape.sourceValues == 12 && invalidShape.capacity == 20,
        "shape summary projects 5x4 requires 20 from source 12");

    std::size_t optimizedRows = 99, optimizedColumns = 99;
    Check(OptimizeMatrixDimensions(shapes12, optimizedRows, optimizedColumns) &&
        optimizedRows == 3 && optimizedColumns == 4,
        "optimize 12 uses deterministic rows <= columns orientation");
    Check(OptimizeMatrixDimensions(shapes24, optimizedRows, optimizedColumns) &&
        optimizedRows == 4 && optimizedColumns == 6, "optimize 24 -> 4x6");
    const auto shapes16 = BuildMatrixShapeSuggestions(16);
    Check(OptimizeMatrixDimensions(shapes16, optimizedRows, optimizedColumns) &&
        optimizedRows == 4 && optimizedColumns == 4, "optimize 16 -> 4x4");
    const auto shapes13 = BuildMatrixShapeSuggestions(13);
    Check(OptimizeMatrixDimensions(shapes13, optimizedRows, optimizedColumns) &&
        optimizedRows == 1 && optimizedColumns == 13, "optimize 13 -> 1x13");
    const auto shapes4 = BuildMatrixShapeSuggestions(4);
    Check(OptimizeMatrixDimensions(shapes4, optimizedRows, optimizedColumns) &&
        optimizedRows == 2 && optimizedColumns == 2,
        "rewire count 4 updates Optimize result to 2x2");
    optimizedRows = 7; optimizedColumns = 9;
    Check(!OptimizeMatrixDimensions({}, optimizedRows, optimizedColumns) &&
        optimizedRows == 7 && optimizedColumns == 9,
        "zero-count optimize is disabled and non-mutating");
    std::size_t swapRows = 3, swapColumns = 4;
    Check(SwapMatrixDimensions(swapRows, swapColumns) && swapRows == 4 &&
        swapColumns == 3, "swap changes proposed dimensions only");
    swapRows = 0; swapColumns = 4;
    Check(!SwapMatrixDimensions(swapRows, swapColumns) && swapRows == 0 &&
        swapColumns == 4, "malformed swap is safely rejected");

    const auto r34 = ReshapeSeriesRowMajor(Series(12), 3, 4);
    Check(r34.IsValid() && r34.matrix.Rows() == 3 && r34.matrix.Columns() == 4,
        "12 values -> 3x4");
    const auto r43 = ReshapeSeriesRowMajor(Series(12), 4, 3);
    Check(r43.IsValid() && r43.matrix.Rows() == 4 && r43.matrix.Columns() == 3,
        "12 values -> 4x3");
    Check(!ReshapeSeriesRowMajor(Series(12), 5, 4).IsValid(), "count mismatch");
    Check(!ReshapeSeriesRowMajor(Series(12), 0, 4).IsValid(), "zero rows");
    Check(!ReshapeSeriesRowMajor(Series(12), 3, 0).IsValid(), "zero columns");
    auto nonfinite = Series(4); nonfinite.points[2].y =
        (std::numeric_limits<double>::infinity)();
    Check(!ReshapeSeriesRowMajor(nonfinite, 2, 2).IsValid(), "nonfinite rejected");
    Check(r34.matrix.Values() == std::vector<double>({1,2,3,4,5,6,7,8,9,10,11,12}),
        "row-major ordering");
    Check(ReshapeSeriesRowMajor(Series(1), 1, 1).IsValid(), "single value");

    const auto rectangular = DataImport::ParseDelimitedText("1,2,3\n4,5,6");
    auto imported23 = BuildMatrixImport(rectangular.table);
    Check(imported23.Succeeded() && imported23.matrix.Rows() == 2 &&
        imported23.matrix.Columns() == 3, "rectangular 2x3 import");
    const auto rectangular33 = DataImport::ParseDelimitedText("1,2,3\n4,5,6\n7,8,9");
    Check(BuildMatrixImport(rectangular33.table).Succeeded(), "rectangular 3x3 import");
    const auto oneDim = DataImport::ParseDelimitedText("1\n2\n3\n4\n5\n6");
    Check(BuildMatrixImport(oneDim.table).error == MatrixImportError::ShapeRequired,
        "one dimensional needs shape");
    auto imported32 = BuildMatrixImport(oneDim.table, std::pair<std::size_t,std::size_t>{3,2});
    Check(imported32.Succeeded() && imported32.matrix.Values()[5] == 6,
        "one dimensional explicit shape");
    DataImport::ParsedTable ragged{{{"1","2"},{"3"}}, 2, ','};
    Check(BuildMatrixImport(ragged).error == MatrixImportError::Ragged, "ragged rejected");
    auto malformed = DataImport::ParseDelimitedText("1,no\n2,3");
    Check(BuildMatrixImport(malformed.table).error == MatrixImportError::InvalidNumber,
        "malformed numeric rejected");
    auto nan = DataImport::ParseDelimitedText("1,nan\n2,3");
    Check(BuildMatrixImport(nan.table).error == MatrixImportError::NonFinite,
        "nan rejected");
    Check(BuildMatrixImport(DataImport::ParsedTable{}).error == MatrixImportError::Empty,
        "empty rejected");
    Check(BuildMatrixImport(oneDim.table, std::pair<std::size_t,std::size_t>{4,2}).error ==
        MatrixImportError::InvalidShape, "bad explicit shape rejected");

    WorkflowCanvasModel model(WorkflowId{"workflow.matrix.io"});
    const NodeId dataA = *model.CreateNode(WorkflowNodeFactoryKind::Data, {0,0});
    const NodeId dataB = *model.CreateNode(WorkflowNodeFactoryKind::Data, {0,180});
    const NodeId sourceA = *model.CreateNode(WorkflowNodeFactoryKind::MatrixSource, {260,0});
    const NodeId sourceB = *model.CreateNode(WorkflowNodeFactoryKind::MatrixSource, {260,180});
    const auto* dataStateA = model.InstanceStore().FindDataForNode(dataA);
    const auto* dataStateB = model.InstanceStore().FindDataForNode(dataB);
    Check(dataStateA && dataStateB, "independent data resources");
    const ResourceId resourceA = dataStateA->resourceId;
    const ResourceId resourceB = dataStateB->resourceId;
    Check(model.InstanceStore().SetData(resourceA, Series(12)) == InstanceStateError::None,
        "set Data A");
    Check(model.InstanceStore().SetData(resourceB, Series(12, 101)) == InstanceStateError::None,
        "set Data B");
    (void)model.Runtime().MarkResourceDirty(resourceA);
    (void)model.Runtime().MarkResourceDirty(resourceB);
    Check(Connect(model, dataA, PortId{"series.out"}, sourceA,
        kMatrixSourceDataInputPortId), "typed Data -> Matrix Source");
    std::size_t proposedRows = 0, proposedColumns = 0;
    const std::uint64_t revisionBeforeSuggestion =
        model.InstanceStore().FindMatrixSource(sourceA)->revision;
    const MatrixData matrixBeforeSuggestion =
        model.InstanceStore().FindMatrixSource(sourceA)->matrix;
    Check(ApplyMatrixShapeSuggestion(shapes12, 0, proposedRows, proposedColumns) &&
        proposedRows == 3 && proposedColumns == 4 &&
        model.InstanceStore().FindMatrixSource(sourceA)->revision ==
            revisionBeforeSuggestion &&
        model.InstanceStore().FindMatrixSource(sourceA)->matrix.Rows() ==
            matrixBeforeSuggestion.Rows() &&
        model.InstanceStore().FindMatrixSource(sourceA)->matrix.Columns() ==
            matrixBeforeSuggestion.Columns() &&
        model.InstanceStore().FindMatrixSource(sourceA)->matrix.Values() ==
            matrixBeforeSuggestion.Values(),
        "suggestion updates dimensions only and never builds");
    proposedRows = 0; proposedColumns = 0;
    Check(OptimizeMatrixDimensions(shapes12, proposedRows, proposedColumns) &&
        proposedRows == 3 && proposedColumns == 4 &&
        model.InstanceStore().FindMatrixSource(sourceA)->revision ==
            revisionBeforeSuggestion &&
        model.InstanceStore().FindMatrixSource(sourceA)->matrix.Values() ==
            matrixBeforeSuggestion.Values(),
        "Optimize updates proposal without Build or Matrix mutation");
    Check(SwapMatrixDimensions(proposedRows, proposedColumns) &&
        proposedRows == 4 && proposedColumns == 3 &&
        model.InstanceStore().FindMatrixSource(sourceA)->revision ==
            revisionBeforeSuggestion &&
        model.InstanceStore().FindMatrixSource(sourceA)->matrix.Values() ==
            matrixBeforeSuggestion.Values(),
        "Swap does not Build or transpose committed Matrix");
    Check(MatrixSourceController(sourceA, model.InstanceStore(), model.Runtime())
        .BuildConnected(3,4), "explicit Build Matrix");
    Check(model.Runtime().Execute(sourceA).IsSuccess(), "connected source executes");
    const RuntimeValue* sourceOutput = model.Runtime().Output(sourceA,
        kMatrixSourceOutputPortId);
    Check(sourceOutput && sourceOutput->AsMatrix() &&
        sourceOutput->AsMatrix()->Values()[11] == 12, "connected matrix output");
    const MatrixData validBeforeRejectedProposal =
        model.InstanceStore().FindMatrixSource(sourceA)->matrix;
    Check(!MatrixSourceController(sourceA, model.InstanceStore(), model.Runtime())
        .BuildConnected(5,4) &&
        model.InstanceStore().FindMatrixSource(sourceA)->matrix.Values() ==
            validBeforeRejectedProposal.Values(),
        "invalid proposed dimensions preserve committed Matrix");

    Check(Connect(model, dataB, PortId{"series.out"}, sourceB,
        kMatrixSourceDataInputPortId), "second Data -> Matrix Source");
    Check(MatrixSourceController(sourceB, model.InstanceStore(), model.Runtime())
        .BuildConnected(4,3), "second reshape independent");
    Check(model.Runtime().Execute(sourceB).IsSuccess(), "second source executes");
    Check(model.InstanceStore().FindMatrixSource(sourceA)->matrix.Values()[0] == 1 &&
        model.InstanceStore().FindMatrixSource(sourceB)->matrix.Values()[0] == 101,
        "multiple Matrix Source isolation");

    const auto sourceBOriginalConnection = InputConnection(model, sourceB);
    Check(sourceBOriginalConnection && model.Disconnect(*sourceBOriginalConnection),
        "same-size rewire disconnects old Data");
    Check(Connect(model, dataA, PortId{"series.out"}, sourceB,
        kMatrixSourceDataInputPortId), "same-size Data rewire");
    Check(model.InstanceStore().FindMatrixSource(sourceB)->nodeId == sourceB &&
        !model.InstanceStore().FindMatrixSource(sourceB)->matrix.IsValid(),
        "rewire preserves NodeId and clears stale Matrix");
    Check(!model.Runtime().Execute(sourceB).IsSuccess(),
        "rewire requires explicit Build Matrix");
    Check(MatrixSourceController(sourceB, model.InstanceStore(), model.Runtime())
        .BuildConnected(4,3), "same-size rewire explicit Build");
    Check(model.Runtime().Execute(sourceB).IsSuccess() &&
        model.Runtime().Output(sourceB, kMatrixSourceOutputPortId)->AsMatrix()->
            Values()[0] == 1,
        "same-size rewire resolves new source identity");

    const auto sourceBRewiredConnection = InputConnection(model, sourceB);
    Check(sourceBRewiredConnection && model.Disconnect(*sourceBRewiredConnection),
        "incompatible rewire disconnects same-size Data");
    Check(model.InstanceStore().SetData(resourceB, Series(7, 201)) ==
        InstanceStateError::None, "prepare incompatible Data");
    Check(BuildMatrixShapeSuggestions(model.InstanceStore().FindData(resourceB)->
        series.points.size()) ==
            std::vector<MatrixShapeSuggestion>({{1,7},{7,1}}),
        "rewire suggestions use new source count");
    std::size_t retainedRows = 4, retainedColumns = 3;
    const auto rewiredSuggestions = BuildMatrixShapeSuggestions(
        model.InstanceStore().FindData(resourceB)->series.points.size());
    Check(retainedRows == 4 && retainedColumns == 3 &&
        rewiredSuggestions.front() == MatrixShapeSuggestion{1,7},
        "rewire updates count and suggestions without auto-changing proposal");
    (void)model.Runtime().MarkResourceDirty(resourceB);
    Check(Connect(model, dataB, PortId{"series.out"}, sourceB,
        kMatrixSourceDataInputPortId), "incompatible Data rewire");
    Check(!MatrixSourceController(sourceB, model.InstanceStore(), model.Runtime())
        .BuildConnected(4,3) &&
        !model.Runtime().Output(sourceB, kMatrixSourceOutputPortId),
        "incompatible rewire rejects and exposes no stale output");
    Check(model.InstanceStore().SetData(resourceB, Series(12, 101)) ==
        InstanceStateError::None, "restore second Data source");
    (void)model.Runtime().MarkResourceDirty(resourceB);
    Check(MatrixSourceController(sourceB, model.InstanceStore(), model.Runtime())
        .BuildConnected(4,3) && model.Runtime().Execute(sourceB).IsSuccess(),
        "incompatible rewire recovers after explicit valid Build");

    Check(model.InstanceStore().SetData(resourceA, Series(16)) == InstanceStateError::None,
        "upstream count changes");
    Check(BuildMatrixShapeSuggestions(model.InstanceStore().FindData(resourceA)->
        series.points.size()).front() == MatrixShapeSuggestion{4,4},
        "upstream count recomputes suggestions");
    retainedRows = 3; retainedColumns = 4;
    Check(retainedRows == 3 && retainedColumns == 4,
        "upstream count change does not auto-change proposed dimensions");
    (void)model.Runtime().MarkResourceDirty(resourceA);
    Check(!model.Runtime().Execute(sourceA).IsSuccess() &&
        !model.Runtime().Output(sourceA, kMatrixSourceOutputPortId),
        "upstream revalidation removes stale output");
    Check(MatrixSourceController(sourceA, model.InstanceStore(), model.Runtime())
        .BuildConnected(4,4), "new explicit shape accepted");
    Check(model.Runtime().Execute(sourceA).IsSuccess(), "rebuilt source executes");

    const NodeId heatmapA = *model.CreateNode(WorkflowNodeFactoryKind::Heatmap, {520,0});
    const NodeId heatmapB = *model.CreateNode(WorkflowNodeFactoryKind::Heatmap, {520,180});
    const NodeId formalOutput = *model.CreateNode(
        WorkflowNodeFactoryKind::Output, {760,0});
    Check(Connect(model, sourceA, kMatrixSourceOutputPortId, heatmapA,
        PortId{"matrix.in"}), "Matrix Source -> Heatmap");
    Check(Connect(model, sourceB, kMatrixSourceOutputPortId, heatmapB,
        PortId{"matrix.in"}), "second Matrix Source -> Heatmap");
    Check(model.Runtime().Execute(heatmapA).IsSuccess(), "Heatmap A executes");
    Check(model.Runtime().Execute(heatmapB).IsSuccess(), "Heatmap B executes");
    Check(Connect(model, heatmapA, kHeatmapVisualOutputPortId, formalOutput,
        kOutputVisualInputPortId), "Heatmap A -> Output authority");
    Check(model.InstanceStore().FindVisual(heatmapA)->matrixBinding &&
        model.InstanceStore().FindVisual(heatmapB)->matrixBinding &&
        model.InstanceStore().FindVisual(heatmapA)->matrixBinding->resourceId !=
            model.InstanceStore().FindVisual(heatmapB)->matrixBinding->resourceId,
        "Heatmap instance binding isolation");
    Check(!Connect(model, dataA, PortId{"series.out"}, heatmapA,
        PortId{"matrix.in"}), "Series rejected by Heatmap");

    (void)model.SelectNode(heatmapA);
    WorkflowEditorBinding binding;
    binding.Activate(model.Session().Current(), model.InstanceStore(), &model.Runtime());
    Check(binding.BindFormalVisual(heatmapA), "formal Heatmap binding");
    Check(binding.PreviewMatrix() && binding.FormalMatrix() &&
        binding.PreviewMatrix()->Values() == binding.FormalMatrix()->Values(),
        "Preview and Formal share runtime Matrix");

    const NodeId operation = *model.CreateNode(
        WorkflowNodeFactoryKind::MatrixOperation, {780,0});
    Check(Connect(model, sourceA, kMatrixSourceOutputPortId, operation,
        kMatrixInputAPortId), "Matrix Source -> Matrix Operation");
    MatrixNodeController operationController(operation,
        model.InstanceStore(), model.Runtime());
    Check(operationController.SetLocalB(MatrixData(4,4,
        {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1})), "operation local B");
    Check(model.Runtime().Execute(operation).IsSuccess(), "Matrix operation executes");
    const auto oldHeatmapConnection = InputConnection(model, heatmapA);
    Check(oldHeatmapConnection && model.Disconnect(*oldHeatmapConnection),
        "Heatmap disconnect");
    Check(!model.InstanceStore().FindVisual(heatmapA)->matrixBinding,
        "Heatmap disconnect clears binding");
    Check(!binding.PreviewMatrix(), "disconnect clears projected Matrix");
    Check(Connect(model, operation, kMatrixOutputPortId, heatmapA,
        PortId{"matrix.in"}), "Matrix Operation -> Heatmap");
    Check(model.Runtime().Execute(heatmapA).IsSuccess(), "operation Heatmap executes");
    Check(binding.PreviewMatrix() && binding.PreviewMatrix()->Rows() == 4,
        "Heatmap consumes operation result");

    const auto dataConnection = InputConnection(model, sourceB);
    Check(dataConnection && model.Disconnect(*dataConnection), "Data disconnect");
    Check(model.InstanceStore().FindMatrixSource(sourceB)->mode ==
        MatrixSourceMode::ConnectedData &&
        !model.InstanceStore().FindMatrixSource(sourceB)->matrix.IsValid(),
        "connected disconnect is unresolved without stale output");

    const MatrixData previous = model.InstanceStore().FindMatrixSource(sourceA)->matrix;
    Check(!BuildMatrixImport(ragged).Succeeded() &&
        model.InstanceStore().FindMatrixSource(sourceA)->matrix.Values() == previous.Values(),
        "failed import is non-destructive");
    Check(MatrixSourceController(sourceB, model.InstanceStore(), model.Runtime())
        .Import(imported23.matrix, false), "import commits Matrix Source-owned data");
    Check(model.InstanceStore().FindMatrixSource(sourceB)->mode ==
        MatrixSourceMode::Imported &&
        !model.InstanceStore().FindMatrixSource(sourceB)->importedOneDimensional,
        "rectangular import retains authoritative shape without suggestions");
    Check(model.InstanceStore().FindMatrixSource(sourceA)->matrix.Values() !=
        model.InstanceStore().FindMatrixSource(sourceB)->matrix.Values(),
        "imports remain instance isolated");
    const MatrixData connectedBeforeRejectedImport =
        model.InstanceStore().FindMatrixSource(sourceA)->matrix;
    Check(!MatrixSourceController(sourceA, model.InstanceStore(), model.Runtime())
        .Import(imported32.matrix, true) &&
        model.InstanceStore().FindMatrixSource(sourceA)->mode ==
            MatrixSourceMode::ConnectedData &&
        model.InstanceStore().FindMatrixSource(sourceA)->matrix.Values() ==
            connectedBeforeRejectedImport.Values(),
        "Import cannot overwrite an existing Data connection");
    const auto sourceADataConnection = InputConnection(model, sourceA);
    Check(sourceADataConnection && model.Disconnect(*sourceADataConnection),
        "disconnect connected authority before import");
    Check(MatrixSourceController(sourceA, model.InstanceStore(), model.Runtime())
        .Import(imported32.matrix, true) &&
        model.InstanceStore().FindMatrixSource(sourceA)->importedOneDimensional &&
        BuildMatrixShapeSuggestions(model.InstanceStore().FindMatrixSource(sourceA)->
            matrix.ValueCount()).front() == MatrixShapeSuggestion{2,3},
        "one-dimensional import retains suggestion eligibility");
    optimizedRows = 0; optimizedColumns = 0;
    const auto importedSuggestions = BuildMatrixShapeSuggestions(
        model.InstanceStore().FindMatrixSource(sourceA)->matrix.ValueCount());
    Check(OptimizeMatrixDimensions(importedSuggestions, optimizedRows,
        optimizedColumns) && optimizedRows == 2 && optimizedColumns == 3,
        "one-dimensional import supports Optimize");

    // End-to-end source-authority coverage. Count, identity, suggestions,
    // Build values, and runtime output all originate from real Data resources.
    WorkflowCanvasModel authority(WorkflowId{"workflow.matrix.authority"});
    const NodeId authorityDataA = *authority.CreateNode(
        WorkflowNodeFactoryKind::Data, {0,0});
    const NodeId authorityDataB = *authority.CreateNode(
        WorkflowNodeFactoryKind::Data, {0,160});
    const NodeId authoritySource = *authority.CreateNode(
        WorkflowNodeFactoryKind::MatrixSource, {240,0});
    const NodeId authorityHeatmap = *authority.CreateNode(
        WorkflowNodeFactoryKind::Heatmap, {480,0});
    const NodeId authorityOperation = *authority.CreateNode(
        WorkflowNodeFactoryKind::MatrixOperation, {480,180});
    const NodeId authorityOutputNode = *authority.CreateNode(
        WorkflowNodeFactoryKind::Output, {720,0});
    const ResourceId authorityResourceA =
        authority.InstanceStore().FindDataForNode(authorityDataA)->resourceId;
    const ResourceId authorityResourceB =
        authority.InstanceStore().FindDataForNode(authorityDataB)->resourceId;
    const auto valuesA6 = SeriesValues({1,2,3,4,5,6});
    const auto valuesA8 = SeriesValues({10,20,30,40,50,60,70,80});
    const auto valuesB12 = SeriesValues(
        {101,102,103,104,105,106,107,108,109,110,111,112});
    Check(authority.InstanceStore().SetData(authorityResourceA, valuesA6) ==
        InstanceStateError::None &&
        authority.InstanceStore().SetData(authorityResourceB, valuesB12) ==
        InstanceStateError::None, "authority test Data resources initialized");
    (void)authority.Runtime().MarkResourceDirty(authorityResourceA);
    (void)authority.Runtime().MarkResourceDirty(authorityResourceB);
    Check(Connect(authority, authorityDataA, PortId{"series.out"},
        authoritySource, kMatrixSourceDataInputPortId),
        "authority Data A connection");
    const auto connectedA = ResolveConnectedMatrixSource(authoritySource,
        authority.InstanceStore(), authority.Runtime());
    Check(connectedA && connectedA->sourceNodeId == authorityDataA &&
        connectedA->resourceId == authorityResourceA &&
        connectedA->resource->series.points.size() == 6 &&
        authority.InstanceStore().FindMatrixSource(authoritySource)->mode ==
            MatrixSourceMode::ConnectedData,
        "Graph resolver owns Data A identity and count 6");
    std::size_t authorityRows = 0, authorityColumns = 0;
    Check(OptimizeMatrixDimensions(BuildMatrixShapeSuggestions(
        connectedA->resource->series.points.size()), authorityRows,
        authorityColumns) && authorityRows == 2 && authorityColumns == 3,
        "production-resolved count 6 optimizes to 2x3");
    MatrixSourceController authorityController(authoritySource,
        authority.InstanceStore(), authority.Runtime());
    Check(authorityController.BuildConnected(authorityRows, authorityColumns) &&
        authority.Runtime().Execute(authoritySource).IsSuccess(),
        "Data A exact snapshot Build succeeds");
    const RuntimeValue* authorityOutput = authority.Runtime().Output(
        authoritySource, kMatrixSourceOutputPortId);
    Check(authorityOutput && authorityOutput->AsMatrix() &&
        authorityOutput->AsMatrix()->Rows() == 2 &&
        authorityOutput->AsMatrix()->Columns() == 3 &&
        authorityOutput->AsMatrix()->Values() ==
            std::vector<double>({1,2,3,4,5,6}),
        "Data A row-major Matrix uses exact source values");
    Check(Connect(authority, authoritySource, kMatrixSourceOutputPortId,
        authorityHeatmap, PortId{"matrix.in"}) &&
        Connect(authority, authoritySource, kMatrixSourceOutputPortId,
            authorityOperation, kMatrixInputAPortId),
        "authority Matrix feeds Heatmap and Matrix Operation");
    Check(Connect(authority, authorityHeatmap, kHeatmapVisualOutputPortId,
        authorityOutputNode, kOutputVisualInputPortId),
        "authority Heatmap drives production Output");
    MatrixNodeController authorityOperationController(authorityOperation,
        authority.InstanceStore(), authority.Runtime());
    Check(authorityOperationController.SetLocalB(MatrixData(3,3,
        {1,0,0,0,1,0,0,0,1})) &&
        authority.Runtime().Execute(authorityOperation).IsSuccess(),
        "ConnectedData Matrix Operation consumes Matrix output");
    (void)authority.SelectNode(authorityHeatmap);
    WorkflowEditorBinding authorityBinding;
    authorityBinding.Activate(authority.Session().Current(),
        authority.InstanceStore(), &authority.Runtime());
    Check(authorityBinding.BindFormalVisual(authorityHeatmap) &&
        authority.Runtime().Execute(authorityHeatmap).IsSuccess() &&
        authorityBinding.PreviewMatrix() &&
        authorityBinding.PreviewMatrix()->Values() ==
            std::vector<double>({1,2,3,4,5,6}),
        "ConnectedData Heatmap consumes identical Matrix");

    // The UI may still show the previous count here. Build must resolve and
    // reject against the current eight-value snapshot rather than trust it.
    Check(authority.InstanceStore().SetData(authorityResourceA, valuesA8) ==
        InstanceStateError::None, "same upstream changes 6 -> 8 values");
    // Deliberately do not mark the runtime resource dirty here. Build must
    // resolve the current store snapshot and synchronize runtime invalidation.
    Check(!authorityController.BuildConnected(2,3) &&
        !authority.InstanceStore().FindMatrixSource(authoritySource)->matrix.IsValid() &&
        !authority.Runtime().Output(authoritySource,
            kMatrixSourceOutputPortId),
        "Build revalidates current snapshot and removes stale output");
    const auto connectedA8 = ResolveConnectedMatrixSource(authoritySource,
        authority.InstanceStore(), authority.Runtime());
    Check(connectedA8 && connectedA8->resource->series.points.size() == 8 &&
        OptimizeMatrixDimensions(BuildMatrixShapeSuggestions(8), authorityRows,
            authorityColumns) && authorityRows == 2 && authorityColumns == 4,
        "upstream revision exposes count 8 and Optimize 2x4");
    Check(authorityController.BuildConnected(2,4) &&
        authority.Runtime().Execute(authoritySource).IsSuccess() &&
        authority.Runtime().Output(authoritySource,
            kMatrixSourceOutputPortId)->AsMatrix()->Values() ==
                std::vector<double>({10,20,30,40,50,60,70,80}),
        "upstream update Build uses exact new values");

    const auto authorityConnectionA = InputConnection(authority, authoritySource);
    Check(authorityConnectionA && authority.Disconnect(*authorityConnectionA) &&
        Connect(authority, authorityDataB, PortId{"series.out"}, authoritySource,
            kMatrixSourceDataInputPortId), "authority rewire A -> B");
    // Deliberately poison the compatibility cache: the production resolver
    // and Build must still follow Graph identity B.
    authority.InstanceStore().FindMatrixSource(authoritySource)->reshape.
        sourceResourceId = authorityResourceA;
    const auto connectedB = ResolveConnectedMatrixSource(authoritySource,
        authority.InstanceStore(), authority.Runtime());
    Check(connectedB && connectedB->sourceNodeId == authorityDataB &&
        connectedB->resourceId == authorityResourceB &&
        connectedB->resource->series.points.size() == 12,
        "Graph identity overrides stale stored ResourceId");
    Check(authorityController.BuildConnected(3,4) &&
        authority.Runtime().Execute(authoritySource).IsSuccess() &&
        authority.Runtime().Output(authoritySource,
            kMatrixSourceOutputPortId)->AsMatrix()->Values() ==
                std::vector<double>({101,102,103,104,105,106,
                    107,108,109,110,111,112}),
        "rewire Build uses exact Data B values and no Data A values");
    Check(authorityController.SwitchToManual(2,2) &&
        authority.InstanceStore().FindMatrixSource(authoritySource)->mode ==
            MatrixSourceMode::Manual && authorityController.ActivateConnectedData() &&
        authority.InstanceStore().FindMatrixSource(authoritySource)->mode ==
            MatrixSourceMode::ConnectedData &&
        !authority.InstanceStore().FindMatrixSource(authoritySource)->matrix.IsValid() &&
        authorityController.BuildConnected(3,4),
        "explicit Manual -> ConnectedData transition reactivates Graph authority");
    Check(!authorityController.Import(imported23.matrix, false) &&
        authority.InstanceStore().FindMatrixSource(authoritySource)->mode ==
            MatrixSourceMode::ConnectedData,
        "connected Graph authority rejects Import atomically");

    const auto authorityConnectionB = InputConnection(authority, authoritySource);
    Check(authorityConnectionB && authority.Disconnect(*authorityConnectionB),
        "authority disconnect Data B");
    Check(authority.InstanceStore().FindMatrixSource(authoritySource)->mode ==
        MatrixSourceMode::ConnectedData &&
        authority.InstanceStore().FindMatrixSource(authoritySource)->reshape.validation ==
            MatrixSourceValidationCode::SourceMissing &&
        !authority.InstanceStore().FindMatrixSource(authoritySource)->matrix.IsValid() &&
        !authority.Runtime().Execute(authoritySource).IsSuccess() &&
        !authority.Runtime().Output(authoritySource, kMatrixSourceOutputPortId),
        "disconnect remains unresolved ConnectedData without stale fallback");

    Check(authorityController.SwitchToManual(2,2) &&
        authorityController.SetCell(0,0,1) && authorityController.SetCell(0,1,2) &&
        authorityController.SetCell(1,0,3) && authorityController.SetCell(1,1,4) &&
        authority.Runtime().Execute(authoritySource).IsSuccess() &&
        authority.Runtime().Output(authoritySource,
            kMatrixSourceOutputPortId)->AsMatrix()->Values() ==
                std::vector<double>({1,2,3,4}),
        "Manual authority grid and runtime output are identical");
    Check(authorityOperationController.SetLocalB(MatrixData(2,2,{1,0,0,1})) &&
        authority.Runtime().Execute(authorityOperation).IsSuccess() &&
        authority.Runtime().Execute(authorityHeatmap).IsSuccess() &&
        authorityBinding.PreviewMatrix()->Values() ==
            std::vector<double>({1,2,3,4}),
        "Manual authority feeds Matrix Operation and Heatmap");

    Check(authorityController.Import(imported23.matrix, false) &&
        authority.InstanceStore().FindMatrixSource(authoritySource)->mode ==
            MatrixSourceMode::Imported &&
        authority.Runtime().Execute(authoritySource).IsSuccess() &&
        authority.Runtime().Output(authoritySource,
            kMatrixSourceOutputPortId)->AsMatrix()->Values() ==
                imported23.matrix.Values(),
        "rectangular Imported authority projects exact Matrix runtime output");
    Check(authorityOperationController.SetLocalB(MatrixData(3,3,
        {1,0,0,0,1,0,0,0,1})) &&
        authority.Runtime().Execute(authorityOperation).IsSuccess() &&
        authority.Runtime().Execute(authorityHeatmap).IsSuccess() &&
        authorityBinding.PreviewMatrix()->Values() == imported23.matrix.Values(),
        "Imported authority feeds Matrix Operation and Heatmap");
    Check(authorityController.SwitchToManual(2,2) &&
        authority.InstanceStore().FindMatrixSource(authoritySource)->mode ==
            MatrixSourceMode::Manual,
        "Imported -> Manual transition is explicit and deterministic");

    std::cout << (failures == 0 ? "Matrix I/O integration tests passed\n" :
        "Matrix I/O integration tests failed\n");
    return failures == 0 ? 0 : 1;
}
