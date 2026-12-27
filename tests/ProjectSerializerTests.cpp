#include "Application/ProjectSerializer.h"
#include "Application/PersistentValueRecords.h"
#include "Workflow/OutputWorkflowNode.h"
#include "Workflow/DataWorkflowNode.h"
#include "EditorStateChartBuilder.h"
#include "Chart.h"
#include "ResolvedChartPresentation.h"

#include <algorithm>
#include <any>
#ifdef NDEBUG
// This legacy-focused executable uses assert for both execution and
// verification; keep those calls present in optimized validation builds.
#undef NDEBUG
#endif
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
using namespace Application;

std::vector<std::byte> ReadFile(const std::filesystem::path& path)
{
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    assert(input);
    const auto size = input.tellg();
    assert(size >= 0);
    input.seekg(0);
    std::vector<char> fileBytes(static_cast<std::size_t>(size));
    input.read(fileBytes.data(), size);
    assert(input || fileBytes.empty());
    std::vector<std::byte> result(fileBytes.size());
    std::transform(fileBytes.begin(), fileBytes.end(), result.begin(),
        [](unsigned char value) { return static_cast<std::byte>(value); });
    return result;
}

void PutU32(std::vector<std::byte>& bytes, std::size_t offset,
    std::uint32_t value)
{
    assert(offset + 4 <= bytes.size());
    for (std::size_t index = 0; index < 4; ++index)
        bytes[offset + index] = static_cast<std::byte>(
            (value >> (index * 8)) & 0xffu);
}

std::uint32_t GetU32(const std::vector<std::byte>& bytes, std::size_t offset)
{
    assert(offset + 4 <= bytes.size());
    std::uint32_t result = 0;
    for (std::size_t index = 0; index < 4; ++index)
        result |= std::to_integer<std::uint32_t>(bytes[offset + index]) <<
            (index * 8);
    return result;
}

void PutU64(std::vector<std::byte>& bytes, std::size_t offset,
    std::uint64_t value)
{
    assert(offset + 8 <= bytes.size());
    for (std::size_t index = 0; index < 8; ++index)
        bytes[offset + index] = static_cast<std::byte>(
            (value >> (index * 8)) & 0xffu);
}

std::size_t FindResourcePayloadOffset(const std::vector<std::byte>& bytes,
    const std::string& resourceId)
{
    std::vector<std::byte> needle;
    needle.reserve(resourceId.size());
    for (const unsigned char value : resourceId)
        needle.push_back(static_cast<std::byte>(value));
    const auto found = std::search(bytes.begin(), bytes.end(),
        needle.begin(), needle.end());
    assert(found != bytes.end());
    const auto offset = static_cast<std::size_t>(found - bytes.begin());
    assert(offset >= 4 && GetU32(bytes, offset - 4) == resourceId.size());
    return offset + resourceId.size();
}

DataModel::TypedDataset MakeCompleteTypedDataset()
{
    using namespace DataModel;
    TypedDataset result;
    result.sourceId = "observations.v2";
    result.origin = DatasetOrigin::Derived;
    result.lineage = {{"raw.input", "classify-and-sample"}};
    result.originalObservationCount.reset();
    result.columns = {
        {"number", "Number", DatasetColumnRole::DependentVariable,
            DatasetValueType::Numeric, std::string{"m/s"}},
        {"category", "Category", DatasetColumnRole::Value,
            DatasetValueType::Categorical, std::nullopt,
            {{"a", "Alpha"}, {"b", "Beta"}}},
        {"ordinal", "Ordinal", DatasetColumnRole::Parameter,
            DatasetValueType::Ordinal, std::nullopt,
            {{"low", "Low"}, {"mid", "Middle"}, {"high", "High"}}},
        {"instant", "Instant", DatasetColumnRole::IndependentVariable,
            DatasetValueType::Temporal, std::string{"ns"}, {},
            DatasetTemporalKind::InstantUnixNanoseconds},
        {"date", "Date", DatasetColumnRole::Value,
            DatasetValueType::Temporal, std::string{"days"}, {},
            DatasetTemporalKind::DateDaysSinceUnixEpoch},
        {"duration", "Duration", DatasetColumnRole::Value,
            DatasetValueType::Temporal, std::string{"ns"}, {},
            DatasetTemporalKind::DurationNanoseconds},
        {"text", "Text", DatasetColumnRole::BranchId,
            DatasetValueType::Textual}};
    const auto inactive = [](DatasetCellStatus status)
    { DatasetCell cell; cell.status = status; return cell; };
    result.rows = {
        {101, {DatasetCell::Finite(1.25), DatasetCell::Category("a"),
            DatasetCell::Category("mid"), DatasetCell::Temporal(123456789),
            DatasetCell::Temporal(20001), DatasetCell::Temporal(-900),
            DatasetCell::Text("sample")}, {"raw.input", "r1", "branch-a"}},
        {102, {inactive(DatasetCellStatus::Undefined),
            inactive(DatasetCellStatus::Missing), inactive(DatasetCellStatus::Missing),
            inactive(DatasetCellStatus::Missing), inactive(DatasetCellStatus::Missing),
            inactive(DatasetCellStatus::Missing), inactive(DatasetCellStatus::Missing)},
            {"raw.input", "r2", "branch-b"}},
        {103, {inactive(DatasetCellStatus::PositiveInfinity),
            inactive(DatasetCellStatus::DoesNotExist),
            inactive(DatasetCellStatus::Unsupported),
            inactive(DatasetCellStatus::Indeterminate),
            inactive(DatasetCellStatus::Missing), inactive(DatasetCellStatus::Missing),
            inactive(DatasetCellStatus::Missing)}, {"raw.input", "r3", {}}},
        {104, {inactive(DatasetCellStatus::NegativeInfinity),
            inactive(DatasetCellStatus::Missing), inactive(DatasetCellStatus::Missing),
            inactive(DatasetCellStatus::Missing), inactive(DatasetCellStatus::Missing),
            inactive(DatasetCellStatus::Missing), inactive(DatasetCellStatus::Missing)},
            {"raw.input", "r4", {}}}};
    assert(result.IsValid());
    return result;
}

BasicSDocumentSnapshot MakeDatasetDocument()
{
    EditorStateSession editor;
    WorkflowDocumentController workflow(Workflow::WorkflowId{"bspj-dataset"});
    const auto node = workflow.Model().CreateDatasetNode(
        MakeCompleteTypedDataset(), {25.0, 40.0});
    assert(node);
    return CaptureBasicSDocument(editor, workflow);
}

BasicSDocumentSnapshot MakeRepresentativeDocument()
{
    EditorState chart;
    chart.chartType = 1;
    chart.backgroundImageEnabled = 1;
    chart.backgroundImagePath = L"assets/背景-α.png";
    chart.backgroundImageFitMode = BackgroundImageFitMode::Fill;
    chart.backgroundImageOpacity = 61.5;
    chart.backgroundImageScale = 87.0;
    chart.width = 873;
    chart.height = 521;
    chart.data = {{4.5f, 0x00112233u, 41},
        {-2.25f, 0x00445566u, 72}, {8.0f, 0x00778899u, 93}};
    chart.datasetSegmentStarts = {1, 0, 1};
    chart.xData.mode = XData::Mode::Explicit;
    chart.xData.values[0] = -3.0;
    chart.xData.values[1] = 0.5;
    chart.xData.values[2] = 9.25;
    chart.gridVisible = 1;
    chart.gridColor = 0x00abcdefu;
    chart.xAxisTitleEnabled = 1;
    chart.yAxisTitleEnabled = 1;
    chart.axisTitleColorMode = 1;
    chart.axisTitleColor = 0x0012A4EFu;
    chart.xAxisStyleOverride = chart.yAxisStyleOverride = 1;
    chart.tickStyleOverride = 1;
    chart.xAxisColor = 0x00112233u;
    chart.yAxisColor = 0x00445566u;
    chart.axisTickColor = 0x00778899u;
    chart.xAxisWidth = 1.5; chart.yAxisWidth = 4.0;
    chart.axisTickWidth = 2.25;
    chart.areaFillOpacity = 37.0;
    chart.areaStrokeOpacity = 82.0;
    chart.areaStrokeWidth = 3.5;
    chart.xAxisTitleText = L"時間 θ";
    chart.yAxisTitleText = L"輸出 Σ";
    chart.meanLineEnabled = 1;
    chart.sdBandEnabled = 1;
    chart.regressionEnabled = 1;
    chart.curveEnabled = 1;
    chart.functionEnabled = 1;
    chart.functionExpression = L"sin(x) + 0.25*x";
    chart.functionXMin = -6.0;
    chart.functionXMax = 7.0;
    chart.animationEnabled = 1;
    chart.animationProgress = 37;
    chart.animationPreviewDuration = 4.25;
    chart.animationMaskAngle = 37.5;
    chart.animationStaggerFraction = 0.4;
    chart.animationStaggerOrder = 2;
    chart.chartTitle=L"Quarterly Sales";
    chart.chartSubtitle=L"Audited values";
    chart.legendPosition=ChartLegendPosition::Bottom;
    chart.boxWhiskerMultiplier=2.25;
    chart.legendTextSize=14.0;
    chart.seriesStyles={{"series:revenue",0x00112233u,3.0,1,
        0x00445566u,38.0,2,7.0,1}};
    chart.animationCurve.nodes[0].outDy = 0.2f;
    chart.animationCurve.nodes[1].inDy = -0.2f;
    std::wstring validationError;
    assert(ValidateEditorState(chart, validationError));

    EditorStateSession editor(chart);
    WorkflowDocumentController workflow(Workflow::WorkflowId{"bspj-test"});
    const auto data = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Data, {10.0, 20.0});
    const auto visual = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Chart, {260.0, 20.0});
    const auto function = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Function, {510.0, 20.0});
    const auto style = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Style, {760.0, 20.0});
    const auto animation = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Animation, {1010.0, 20.0});
    const auto statistics = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::StatisticalAnalysis, {1260.0, 20.0});
    const auto matrixSource = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::MatrixSource, {10.0, 220.0});
    const auto matrix = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::MatrixOperation, {260.0, 220.0});
    const auto heatmap = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Heatmap, {510.0, 220.0});
    const auto composite = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Composite, {760.0, 220.0});
    const auto transition = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Transition, {1010.0, 220.0});
    const auto relation = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::RelationSampling, {1260.0, 220.0});
    const auto output = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Output, {1510.0, 220.0});
    assert(data && visual && function && style && animation && statistics &&
        matrixSource && matrix && heatmap && composite && transition &&
        relation && output);

    auto& instances = workflow.Model().InstanceStore();
    const auto* dataState = instances.FindDataForNode(*data);
    assert(dataState);
    DataModel::DataSeries imported;
    imported.points = {{-2.0, 4.5}, {0.5, -2.25}, {9.25, 8.0}};
    assert(instances.SetData(dataState->resourceId, imported) ==
        Workflow::InstanceStateError::None);
    assert(instances.SetDataEditorSnapshot(dataState->resourceId, chart) ==
        Workflow::InstanceStateError::None);
    assert(instances.SetVisualEditorSnapshot(*visual, chart) ==
        Workflow::InstanceStateError::None);

    auto transitionState = *instances.FindTransition(*transition);
    transitionState.previewProgress = 0.375;
    transitionState.previewDurationSeconds = 5.5;
    transitionState.appearance.mode =
        Workflow::TransitionAppearanceMode::Liquid;
    transitionState.appearance.fluidity = 0.65;
    transitionState.mathematicalAnimation.durationSeconds = 7.0;
    assert(instances.SetTransitionState(*transition,
        std::move(transitionState)));
    const auto relationState = workflow.Model().FindRelationSamplingState(
        *relation);
    assert(relationState);
    relationState->specification.start = -12.0;
    relationState->specification.end = 14.0;
    relationState->specification.sampleCount = 257;

    assert(workflow.Model().BeginConnectionDrag(
        *data, Workflow::PortId{"series.out"}));
    assert(workflow.Model().CompleteConnectionDrag(
        *visual, Workflow::kChartSeriesInputPortId).IsValid());

    return CaptureBasicSDocument(editor, workflow);
}
}

int main()
{
    {
        DataModel::TypedDataset large;
        large.columns={{"id","RecordID",DataModel::DatasetColumnRole::Value,DataModel::DatasetValueType::Int64}};
        for(std::uint64_t row=0;row<10'001;++row)
            large.rows.push_back({row+1,{DataModel::DatasetCell::Integer(9007199254740993LL+std::int64_t(row))}});
        Application::DatasetRegistry registry;
        assert(registry.Create({{"large.rows"},L"Large rows",1,large,{}}).Succeeded());
        Application::EditorStateSession editor;assert(editor.CommitDatasetRegistry(registry,{}).Applied());
        Application::WorkflowDocumentController workflow{Workflow::WorkflowId{"large.rows"}};
        const auto original=Application::CaptureBasicSDocument(editor,workflow);
        std::vector<std::byte> bytes;Application::BasicSDocumentSnapshot restored;
        assert(Application::ProjectSerializer::Encode(original,bytes).IsSuccess());
        assert(Application::ProjectSerializer::Decode(bytes,restored).IsSuccess());
        assert(restored.datasets.Resolve({"large.rows"})->dataset==large);
        bytes.resize(bytes.size()/2);
        assert(!Application::ProjectSerializer::Decode(bytes,restored).IsSuccess());
    }
    using namespace Application;
    const auto source = MakeRepresentativeDocument();
    std::vector<std::byte> encoded;
    assert(ProjectSerializer::Encode(source, encoded).IsSuccess());
    assert(encoded.size() > 32);

    BasicSDocumentSnapshot decoded;
    const auto decodedResult = ProjectSerializer::Decode(encoded, decoded);
    if (!decodedResult.IsSuccess())
        std::cerr << "decode status=" << static_cast<int>(decodedResult.status)
            << " diagnostic=" << decodedResult.diagnostic << '\n';
    assert(decodedResult.IsSuccess());
    assert(decoded.singleChart.width == 873);
    assert(decoded.singleChart.backgroundImagePath == L"assets/背景-α.png");
    assert(decoded.singleChart.xData.mode == XData::Mode::Explicit);
    assert(decoded.singleChart.xData.values[2] == 9.25);
    assert(decoded.singleChart.axisTitleColorMode == 1);
    assert(decoded.singleChart.axisTitleColor == 0x0012A4EFu);
    assert(decoded.singleChart.xAxisStyleOverride == 1 &&
        decoded.singleChart.yAxisStyleOverride == 1 &&
        decoded.singleChart.tickStyleOverride == 1);
    assert(decoded.singleChart.xAxisColor == 0x00112233u &&
        decoded.singleChart.yAxisColor == 0x00445566u &&
        decoded.singleChart.axisTickColor == 0x00778899u);
    assert(decoded.singleChart.areaFillOpacity == 37.0 &&
        decoded.singleChart.areaStrokeOpacity == 82.0 &&
        decoded.singleChart.areaStrokeWidth == 3.5);
    assert(decoded.singleChart.animationMaskAngle == 37.5 &&
        decoded.singleChart.animationStaggerFraction == 0.4 &&
        decoded.singleChart.animationStaggerOrder == 2);
    assert(decoded.singleChart.chartTitle==L"Quarterly Sales"&&
        decoded.singleChart.chartSubtitle==L"Audited values"&&
        decoded.singleChart.legendPosition==ChartLegendPosition::Bottom&&
        decoded.singleChart.boxWhiskerMultiplier==2.25&&
        decoded.singleChart.legendTextSize==14.0&&
        decoded.singleChart.seriesStyles==source.singleChart.seriesStyles);
    assert(decoded.singleChart.xAxisTitleText == L"時間 θ");
    assert(decoded.workflow.workflowId == source.workflow.workflowId);
    assert(decoded.workflow.nodes.size() == source.workflow.nodes.size());
    assert(decoded.workflow.connections.size() == 1);
    assert(decoded.workflow.instances.DataCount() == 1);
    assert(decoded.workflow.instances.VisualCount() == 3);
    assert(decoded.workflow.instances.MatrixCount() == 2);
    assert(decoded.workflow.instances.MatrixSourceInstances().size() == 1);
    assert(decoded.workflow.instances.CompositeCount() == 1);
    assert(decoded.workflow.instances.TransitionCount() == 1);
    assert(decoded.workflow.instances.RelationSamplingInstances().size() == 1);
    const auto restoredDataNode =
        decoded.workflow.instances.DataNodeResources().begin()->first;
    const auto* restoredData = decoded.workflow.instances.FindDataForNode(
        restoredDataNode);
    assert(restoredData && restoredData->series.points.size() == 3);
    assert(restoredData->series.points[0].x == -2.0 &&
        restoredData->series.points[2].y == 8.0);

    // A second encode must be byte-identical: the schema has deterministic
    // ordering and never serializes runtime addresses or object padding.
    std::vector<std::byte> reencoded;
    assert(ProjectSerializer::Encode(decoded, reencoded).IsSuccess());
    assert(reencoded == encoded);

    EditorStateSession replacementEditor;
    WorkflowDocumentController replacementWorkflow(
        Workflow::WorkflowId{"temporary-runtime"});
    assert(RestoreBasicSDocumentTransactional(decoded, replacementEditor,
        replacementWorkflow).IsSuccess());
    const auto recaptured = CaptureBasicSDocument(
        replacementEditor, replacementWorkflow);
    std::vector<std::byte> recapturedBytes;
    assert(ProjectSerializer::Encode(recaptured, recapturedBytes).IsSuccess());
    assert(recapturedBytes == encoded);

    // Schema v3 persists extended column mapping and schema v4 adds only the
    // user-controlled semantic legend policy. Older compatibility exports
    // reject state they cannot represent instead of silently losing it.
    auto mappingSource = MakeRepresentativeDocument();
    assert(!mappingSource.workflow.instances.VisualInstances().empty());
    auto* mappedVisual = mappingSource.workflow.instances.FindVisual(
        mappingSource.workflow.instances.VisualInstances().begin()->first);
    assert(mappedVisual);
    mappedVisual->datasetChartMapping.mode =
        DataModel::DatasetChartMappingMode::Explicit;
    mappedVisual->datasetChartMapping.xColumnId = "x";
    mappedVisual->datasetChartMapping.yColumnId = "y";
    mappedVisual->datasetChartMapping.additionalValueColumnIds = {"z", "w"};
    mappedVisual->datasetChartMapping.categoryColumnId = "category";
    mappedVisual->datasetChartMapping.seriesColumnId = "series";
    mappedVisual->datasetChartMapping.timeColumnId = "time";
    mappedVisual->datasetChartMapping.labelColumnId = "label";
    mappedVisual->datasetChartMapping.facetColumnId = "facet";
    mappedVisual->datasetChartMapping.legendMode =
        DataModel::DatasetSemanticPresentationMode::Custom;
    mappedVisual->datasetChartMapping.seriesLabelOverrides = {
        {"y", "Observed"}, {"z", "Forecast"}, {"w", "Target"}};
    mappedVisual->datasetChartMapping.parallelPresentationMode =
        DataModel::DatasetParallelPresentationMode::Tabbed;
    mappedVisual->datasetChartMapping.activeSeriesIdentity = "series:z";
    mappedVisual->datasetChartMapping.barLayoutMode =
        DataModel::DatasetBarLayoutMode::Stacked;
    mappedVisual->datasetChartMapping.histogramMode =
        DataModel::DatasetHistogramMode::Density;
    mappedVisual->datasetChartMapping.histogramBinCount = 7;
    mappedVisual->datasetChartMapping.histogramEdges = {0.0, 1.0, 3.0};
    mappedVisual->datasetChartMapping.tabType =
        DataModel::DatasetTabType::DataView;
    mappedVisual->datasetChartMapping.dataViewDimensionColumnId = "time";
    mappedVisual->datasetChartMapping.activeDataViewIdentity =
        "data-view:time:n:2024";
    mappedVisual->datasetChartMapping.dataViewOrdering =
        DataModel::DatasetViewOrdering::KeyAscending;
    mappedVisual->datasetChartMapping.dataViewMissingKeyPolicy =
        DataModel::DatasetMissingKeyPolicy::SeparateTab;
    mappedVisual->datasetChartMapping.dataViewTransitionEffect =
        DataModel::DatasetViewTransitionEffect::Slide;
    mappedVisual->datasetChartMapping.
        dataViewTransitionDurationMilliseconds = 640;
    mappedVisual->datasetChartMapping.dataViewTransitionEasing = 2;
    std::vector<std::byte> mappingBytes;
    assert(ProjectSerializer::Encode(mappingSource, mappingBytes).IsSuccess());
    BasicSDocumentSnapshot mappingDecoded;
    assert(ProjectSerializer::Decode(mappingBytes, mappingDecoded).IsSuccess());
    const auto* decodedVisual = mappingDecoded.workflow.instances.FindVisual(
        mappingDecoded.workflow.instances.VisualInstances().begin()->first);
    assert(decodedVisual && decodedVisual->datasetChartMapping ==
        mappedVisual->datasetChartMapping);
    auto dataViewOnly = MakeRepresentativeDocument();
    auto* dataViewVisual = dataViewOnly.workflow.instances.FindVisual(
        dataViewOnly.workflow.instances.VisualInstances().begin()->first);
    assert(dataViewVisual);
    dataViewVisual->datasetChartMapping.tabType =
        DataModel::DatasetTabType::DataView;
    dataViewVisual->datasetChartMapping.dataViewDimensionColumnId = "x";
    dataViewVisual->datasetChartMapping.activeDataViewIdentity =
        "data-view:x:n:1";
    std::vector<std::byte> dataViewV6;
    assert(ProjectSerializer::EncodeCompatible(dataViewOnly,
        ProjectSerializer::kStandaloneDatasetSchemaVersion, dataViewV6).status ==
            ProjectSerializerStatus::UnsupportedPersistentState);

    // Schema v6 appends direct Standalone Dataset chart state. It reuses the
    // canonical TypedDataset/mapping codecs and v5 rejects it explicitly.
    DataModel::TypedDataset standaloneDataset;
    standaloneDataset.sourceId = "standalone.dataset";
    standaloneDataset.columns = {
        {"x", "Year", DataModel::DatasetColumnRole::IndependentVariable,
            DataModel::DatasetValueType::Numeric},
        {"a", "Product_A", DataModel::DatasetColumnRole::DependentVariable,
            DataModel::DatasetValueType::Numeric},
        {"b", "Product_B", DataModel::DatasetColumnRole::Value,
            DataModel::DatasetValueType::Numeric}};
    standaloneDataset.rows = {{1, {DataModel::DatasetCell::Finite(2020),
        DataModel::DatasetCell::Finite(120), DataModel::DatasetCell::Finite(85)}}};
    DataModel::DatasetChartMapping standaloneMapping;
    standaloneMapping.mode = DataModel::DatasetChartMappingMode::Explicit;
    standaloneMapping.xColumnId = "x"; standaloneMapping.yColumnId = "a";
    standaloneMapping.additionalValueColumnIds = {"b"};
    mappingSource.singleChartDataset =
        EditorStateSession::DatasetChartState{standaloneDataset, standaloneMapping};
    mappingSource.singleChartDataset->filter = {
        "a", DataModel::DatasetFilterComparison::GreaterOrEqual,
        DataModel::DatasetCell::Finite(100.0)};
    mappingSource.singleChartDataset->grouping = {
        "x", "a", DataModel::DatasetAggregationKind::Mean, false};
    mappingSource.singleChartDataset->operations.push_back({
        "derive.center", DataModel::DerivedColumnOperationKind::MeanCenter,
        {"a"}, 0.0, DataModel::MissingValuePolicy::Exclude,
        "b", "Centered Product_A"});
    std::vector<std::byte> standaloneBytes;
    assert(ProjectSerializer::Encode(mappingSource, standaloneBytes).IsSuccess());
    BasicSDocumentSnapshot standaloneDecoded;
    assert(ProjectSerializer::Decode(standaloneBytes, standaloneDecoded).IsSuccess());
    assert(standaloneDecoded.singleChartDataset);
    assert(standaloneDecoded.singleChartDataset->dataset == standaloneDataset);
    assert(standaloneDecoded.singleChartDataset->mapping == standaloneMapping);
    assert(standaloneDecoded.singleChartDataset->filter ==
        mappingSource.singleChartDataset->filter);
    assert(standaloneDecoded.singleChartDataset->grouping ==
        mappingSource.singleChartDataset->grouping);
    assert(standaloneDecoded.singleChartDataset->operations ==
        mappingSource.singleChartDataset->operations);
    auto pieRoundTrip=mappingSource;
    pieRoundTrip.singleChart.chartType=static_cast<int>(ChartType::Polar);
    pieRoundTrip.singleChart.polarStyle=0;
    std::vector<std::byte> pieBytes;
    assert(ProjectSerializer::Encode(pieRoundTrip,pieBytes).IsSuccess());
    BasicSDocumentSnapshot pieDecoded;
    assert(ProjectSerializer::Decode(pieBytes,pieDecoded).IsSuccess()&&
        pieDecoded.singleChartDataset);
    const auto piePresentation=DataModel::ResolveDatasetChartView(
        pieDecoded.singleChartDataset->dataset,
        pieDecoded.singleChartDataset->filter,
        pieDecoded.singleChartDataset->grouping,
        pieDecoded.singleChartDataset->operations,
        pieDecoded.singleChartDataset->mapping);
    assert(piePresentation.IsReady()&&
        BuildEditorStateChart(pieDecoded.singleChart,640,420,nullptr,nullptr,
            &piePresentation).IsReady());
    // Schema v11 appends Dashboard configuration only. Cards retain their
    // independent mapping/style while sharing the one canonical Dataset.
    auto dashboardSource = mappingSource;
    Application::DashboardState dashboard;
    dashboard.layout = Application::DashboardLayout::OneByTwo;
    dashboard.width = 1280;
    dashboard.height = 720;
    dashboard.staggerFraction = 0.35;
    dashboard.staggerOrder = 1;
    auto secondChart = dashboardSource.singleChart;
    secondChart.chartType = static_cast<int>(ChartType::Line);
    dashboard.cards = {
        {"dashboard.sales", 0, true, L"Sales",
            dashboardSource.singleChart, standaloneMapping},
        {"dashboard.trend", 1, true, L"Trend",
            secondChart, standaloneMapping}};
    dashboardSource.dashboard = dashboard;
    std::vector<std::byte> dashboardBytes;
    assert(ProjectSerializer::Encode(dashboardSource, dashboardBytes).IsSuccess());
    BasicSDocumentSnapshot dashboardDecoded;
    assert(ProjectSerializer::Decode(dashboardBytes, dashboardDecoded).IsSuccess());
    assert(dashboardDecoded.dashboard);
    assert(dashboardDecoded.dashboard->layout == dashboard.layout);
    assert(dashboardDecoded.dashboard->width == 1280 &&
        dashboardDecoded.dashboard->height == 720);
    assert(dashboardDecoded.dashboard->cards.size() == 2);
    assert(dashboardDecoded.dashboard->staggerFraction == 0.35 &&
        dashboardDecoded.dashboard->staggerOrder == 1);
    assert(dashboardDecoded.dashboard->cards[0].stableId == "dashboard.sales");
    assert(dashboardDecoded.dashboard->cards[1].chart.chartType ==
        static_cast<int>(ChartType::Line));
    assert(dashboardDecoded.dashboard->cards[1].mapping == standaloneMapping);
    auto workspaceDashboardSource=dashboardSource;
    workspaceDashboardSource.dashboard->layout=
        Application::DashboardLayout::MainWithSideCharts;
    workspaceDashboardSource.dashboard->cards[0].placement={0,0,2,2};
    workspaceDashboardSource.dashboard->cards[0].usesExplicitPlacement=true;
    workspaceDashboardSource.dashboard->cards[0].chart.chartType=
        static_cast<int>(ChartType::Bar);
    workspaceDashboardSource.dashboard->cards[0].multiDatasetMode=
        DataModel::MultiDatasetPresentationMode::PercentStacked;
    workspaceDashboardSource.dashboard->cards[0].multiDatasetSources={
        {Application::DatasetId{"dataset.a"},standaloneMapping},
        {Application::DatasetId{"dataset.b"},standaloneMapping}};
    assert(workspaceDashboardSource.datasets.Create({
        Application::DatasetId{"dataset.a"},L"Dataset A",1,
        standaloneDataset,{}}).Succeeded());
    auto comparisonDataset=standaloneDataset;
    comparisonDataset.sourceId="standalone.dataset.b";
    assert(workspaceDashboardSource.datasets.Create({
        Application::DatasetId{"dataset.b"},L"Dataset B",1,
        comparisonDataset,{}}).Succeeded());
    workspaceDashboardSource.datasetBindings.dashboardCards[
        "dashboard.sales"]=Application::DatasetId{"dataset.a"};
    workspaceDashboardSource.datasetBindings.dashboardCards[
        "dashboard.trend"]=Application::DatasetId{"dataset.a"};
    std::vector<std::byte> workspaceDashboardBytes;
    assert(ProjectSerializer::Encode(workspaceDashboardSource,
        workspaceDashboardBytes).IsSuccess());
    BasicSDocumentSnapshot workspaceDashboardDecoded;
    const auto workspaceDecode=ProjectSerializer::Decode(workspaceDashboardBytes,
        workspaceDashboardDecoded);
    if(!workspaceDecode.IsSuccess())std::cerr<<workspaceDecode.diagnostic<<'\n';
    assert(workspaceDecode.IsSuccess()&&
        workspaceDashboardDecoded.dashboard->layout==
            Application::DashboardLayout::MainWithSideCharts&&
        workspaceDashboardDecoded.dashboard->cards[0].usesExplicitPlacement&&
        workspaceDashboardDecoded.dashboard->cards[0].placement.rowSpan==2&&
        workspaceDashboardDecoded.dashboard->cards[0].multiDatasetMode==
            DataModel::MultiDatasetPresentationMode::PercentStacked&&
        workspaceDashboardDecoded.dashboard->cards[0].multiDatasetSources.size()==2&&
        workspaceDashboardDecoded.dashboard->cards[0].multiDatasetSources[1].
            datasetId.value=="dataset.b");
    assert(ProjectSerializer::EncodeCompatible(workspaceDashboardSource,
        ProjectSerializer::kDatasetRegistrySchemaVersion,
        workspaceDashboardBytes).status==
            ProjectSerializerStatus::UnsupportedPersistentState);

    // Schema v16 adds only normalized Dashboard divider ratios. They round-trip
    // exactly, while v15 compatibility export must reject rather than drop them.
    auto resizableDashboardSource=workspaceDashboardSource;
    resizableDashboardSource.dashboard->columnSplitRatio=.64;
    resizableDashboardSource.dashboard->rowSplitRatio=.58;
    std::vector<std::byte> resizableDashboardBytes;
    assert(ProjectSerializer::EncodeCompatible(resizableDashboardSource,
        ProjectSerializer::kDashboardResizableSchemaVersion,
        resizableDashboardBytes).IsSuccess());
    assert(GetU32(resizableDashboardBytes,8)==
        ProjectSerializer::kDashboardResizableSchemaVersion);
    BasicSDocumentSnapshot resizableDashboardDecoded;
    assert(ProjectSerializer::Decode(resizableDashboardBytes,
        resizableDashboardDecoded).IsSuccess()&&
        resizableDashboardDecoded.dashboard->columnSplitRatio==.64&&
        resizableDashboardDecoded.dashboard->rowSplitRatio==.58);
    std::vector<std::byte> incompatibleV15;
    assert(ProjectSerializer::EncodeCompatible(resizableDashboardSource,
        ProjectSerializer::kDashboardWorkspaceSchemaVersion,incompatibleV15).status==
            ProjectSerializerStatus::UnsupportedPersistentState);
    std::vector<std::byte> frozenV16;
    assert(ProjectSerializer::EncodeCompatible(resizableDashboardSource,
        ProjectSerializer::kDashboardResizableSchemaVersion,frozenV16).IsSuccess());
    BasicSDocumentSnapshot migratedV16;
    assert(ProjectSerializer::Decode(frozenV16,migratedV16).IsSuccess()&&
        migratedV16.dashboard&&migratedV16.dashboard->animationTracks.empty()&&
        migratedV16.dashboard->timelineDurationSeconds==3.0&&
        !migratedV16.dashboard->timelineLoop);
    auto timelineSource=resizableDashboardSource;
    timelineSource.dashboard->timelineDurationSeconds=7.5;
    timelineSource.dashboard->timelineLoop=true;
    timelineSource.dashboard->animationTracks={{
        timelineSource.dashboard->cards.front().stableId,{{"clip.primary",.5,2.0,
        Application::DashboardAnimationType::Fade,
        Animation::AnimationCurve::EaseInOut,true}}}};
    std::vector<std::byte> timelineBytes;
    assert(ProjectSerializer::EncodeCompatible(timelineSource,
        ProjectSerializer::kDashboardTimelineSchemaVersion,timelineBytes).IsSuccess()&&
        GetU32(timelineBytes,8)==ProjectSerializer::kDashboardTimelineSchemaVersion);
    BasicSDocumentSnapshot timelineDecoded;
    assert(ProjectSerializer::Decode(timelineBytes,timelineDecoded).IsSuccess()&&
        timelineDecoded.dashboard&&timelineDecoded.dashboard->timelineLoop&&
        timelineDecoded.dashboard->timelineDurationSeconds==7.5&&
        timelineDecoded.dashboard->animationTracks.size()==1&&
        timelineDecoded.dashboard->animationTracks[0].clips[0].easing==
            Animation::AnimationCurve::EaseInOut);
    assert(ProjectSerializer::EncodeCompatible(timelineSource,
        ProjectSerializer::kDashboardResizableSchemaVersion,frozenV16).status==
        ProjectSerializerStatus::UnsupportedPersistentState);
    auto genuineV15Source=workspaceDashboardSource;
    genuineV15Source.dashboard->columnSplitRatio.reset();
    genuineV15Source.dashboard->rowSplitRatio.reset();
    std::vector<std::byte> genuineV15Bytes;
    assert(ProjectSerializer::EncodeCompatible(genuineV15Source,
        ProjectSerializer::kDashboardWorkspaceSchemaVersion,
        genuineV15Bytes).IsSuccess());
    BasicSDocumentSnapshot genuineV15Decoded;
    assert(ProjectSerializer::Decode(genuineV15Bytes,
        genuineV15Decoded).IsSuccess()&&genuineV15Decoded.dashboard&&
        !genuineV15Decoded.dashboard->columnSplitRatio&&
        !genuineV15Decoded.dashboard->rowSplitRatio);

    // A genuine v14 envelope owns the canonical DatasetRegistry and consumer
    // bindings, but predates v15 Dashboard placement/multi-source fields.
    // Decode must preserve the v14 state and default only those absent fields.
    auto registryV14Source=workspaceDashboardSource;
    registryV14Source.dashboard->layout=Application::DashboardLayout::OneByTwo;
    for(auto& card:registryV14Source.dashboard->cards)
    {
        card.placement={};
        card.usesExplicitPlacement=false;
        card.multiDatasetMode=DataModel::MultiDatasetPresentationMode::Grouped;
        card.multiDatasetSources.clear();
    }
    registryV14Source.datasetBindings.mainChart=
        Application::DatasetId{"dataset.a"};
    registryV14Source.datasetBindings.mainAnalysis=
        Application::DatasetId{"dataset.b"};
    registryV14Source.datasetBindings.statisticalInference=
        Application::DatasetId{"dataset.b"};
    std::vector<std::byte> registryV14Bytes;
    assert(ProjectSerializer::EncodeCompatible(registryV14Source,
        ProjectSerializer::kDatasetRegistrySchemaVersion,
        registryV14Bytes).IsSuccess());
    assert(GetU32(registryV14Bytes,8)==
        ProjectSerializer::kDatasetRegistrySchemaVersion);
    BasicSDocumentSnapshot registryV14Decoded;
    assert(ProjectSerializer::Decode(registryV14Bytes,
        registryV14Decoded).IsSuccess());
    assert(registryV14Decoded.datasets.OrderedIds()==
        registryV14Source.datasets.OrderedIds());
    for(const auto& id:registryV14Source.datasets.OrderedIds())
    {
        const auto* expected=registryV14Source.datasets.Resolve(id);
        const auto* actual=registryV14Decoded.datasets.Resolve(id);
        assert(expected&&actual&&*actual==*expected);
    }
    assert(registryV14Decoded.datasetBindings==
        registryV14Source.datasetBindings);
    assert(registryV14Decoded.datasetBindings.mainChart==
        Application::DatasetId{"dataset.a"});
    assert(registryV14Decoded.datasetBindings.mainAnalysis==
        Application::DatasetId{"dataset.b"});
    assert(registryV14Decoded.datasetBindings.statisticalInference==
        Application::DatasetId{"dataset.b"});
    assert(registryV14Decoded.datasetBindings.dashboardCards.at(
        "dashboard.sales")==Application::DatasetId{"dataset.a"});
    assert(registryV14Decoded.dashboard&&
        registryV14Decoded.dashboard->cards.size()==2);
    for(const auto& card:registryV14Decoded.dashboard->cards)
    {
        assert(!card.usesExplicitPlacement);
        assert(card.placement==Application::DashboardGridPlacement{});
        assert(card.multiDatasetMode==
            DataModel::MultiDatasetPresentationMode::Grouped);
        assert(card.multiDatasetSources.empty());
    }

    // Migrating the decoded v14 model into the current envelope is
    // deterministic and must not invent newer Dashboard state.
    std::vector<std::byte> migratedV15Bytes;
    assert(ProjectSerializer::Encode(registryV14Decoded,
        migratedV15Bytes).IsSuccess());
    assert(GetU32(migratedV15Bytes,8)==ProjectSerializer::kSchemaVersion);
    BasicSDocumentSnapshot migratedV15Decoded;
    assert(ProjectSerializer::Decode(migratedV15Bytes,
        migratedV15Decoded).IsSuccess());
    assert(migratedV15Decoded.datasets==registryV14Decoded.datasets);
    assert(migratedV15Decoded.datasetBindings==
        registryV14Decoded.datasetBindings);
    assert(migratedV15Decoded.dashboard&&
        migratedV15Decoded.dashboard->cards.size()==2);
    for(const auto& card:migratedV15Decoded.dashboard->cards)
    {
        assert(!card.usesExplicitPlacement);
        assert(card.placement==Application::DashboardGridPlacement{});
        assert(card.multiDatasetMode==
            DataModel::MultiDatasetPresentationMode::Grouped);
        assert(card.multiDatasetSources.empty());
    }
    std::vector<std::byte> dashboardV10;
    assert(ProjectSerializer::EncodeCompatible(dashboardSource,
        ProjectSerializer::kChartStyleSchemaVersion, dashboardV10).status ==
            ProjectSerializerStatus::UnsupportedPersistentState);
    auto analysisSource = mappingSource;
    analysisSource.singleChartDataset->filter.reset();
    analysisSource.singleChartDataset->operations.clear();
    analysisSource.singleChartDataset->grouping = {"x", "a",
        DataModel::DatasetAggregationKind::Mean, false};
    analysisSource.singleChartDataset->mapping.source =
        DataModel::DatasetChartSource::GroupedAggregated;
    analysisSource.singleChartDataset->mapping.xColumnId = "x";
    analysisSource.singleChartDataset->mapping.yColumnId =
        "analysis.aggregate.2.a";
    analysisSource.singleChartDataset->mapping.additionalValueColumnIds.clear();
    std::vector<std::byte> analysisBytes;
    assert(ProjectSerializer::Encode(analysisSource, analysisBytes).IsSuccess());
    BasicSDocumentSnapshot analysisDecoded;
    assert(ProjectSerializer::Decode(analysisBytes, analysisDecoded).IsSuccess());
    assert(analysisDecoded.singleChartDataset &&
        analysisDecoded.singleChartDataset->mapping.source ==
            DataModel::DatasetChartSource::GroupedAggregated &&
        analysisDecoded.singleChartDataset->grouping ==
            analysisSource.singleChartDataset->grouping);
    std::vector<std::byte> analysisV8Bytes;
    assert(ProjectSerializer::EncodeCompatible(analysisSource,
        ProjectSerializer::kAnalysisOperationsSchemaVersion,
        analysisV8Bytes).status ==
            ProjectSerializerStatus::UnsupportedPersistentState);
    std::vector<std::byte> standaloneV7Bytes;
    assert(ProjectSerializer::EncodeCompatible(mappingSource,
        ProjectSerializer::kDataViewSchemaVersion, standaloneV7Bytes).status ==
            ProjectSerializerStatus::UnsupportedPersistentState);
    std::vector<std::byte> standaloneV5Bytes;
    assert(ProjectSerializer::EncodeCompatible(mappingSource,
        ProjectSerializer::kParallelPresentationSchemaVersion,
        standaloneV5Bytes).status ==
            ProjectSerializerStatus::UnsupportedPersistentState);
    std::vector<std::byte> incompatibleMappingBytes;
    assert(ProjectSerializer::EncodeCompatible(mappingSource,
        ProjectSerializer::kDatasetSchemaVersion,
        incompatibleMappingBytes).status ==
            ProjectSerializerStatus::UnsupportedPersistentState);
    assert(ProjectSerializer::EncodeCompatible(mappingSource,
        ProjectSerializer::kExtendedMappingSchemaVersion,
        incompatibleMappingBytes).status ==
            ProjectSerializerStatus::UnsupportedPersistentState);
    assert(ProjectSerializer::EncodeCompatible(mappingSource,
        ProjectSerializer::kSemanticPresentationSchemaVersion,
        incompatibleMappingBytes).status ==
            ProjectSerializerStatus::UnsupportedPersistentState);
    auto invalidHistogram = mappingSource;
    auto* invalidHistogramVisual = invalidHistogram.workflow.instances.FindVisual(
        invalidHistogram.workflow.instances.VisualInstances().begin()->first);
    assert(invalidHistogramVisual);
    invalidHistogramVisual->datasetChartMapping.histogramEdges =
        {0.0, 2.0, 1.0};
    std::vector<std::byte> invalidHistogramBytes;
    assert(ProjectSerializer::Encode(invalidHistogram,
        invalidHistogramBytes).status == ProjectSerializerStatus::InvalidValue);

    const auto clearV10ChartStyle = [](EditorState& state)
    {
        state.xAxisStyleOverride = 0;
        state.yAxisStyleOverride = 0;
        state.tickStyleOverride = 0;
        state.areaFillOpacity = 45.0;
        state.areaStrokeOpacity = 100.0;
        state.areaStrokeWidth = 2.0;
        state.animationMaskAngle = 0.0;
        state.animationStaggerFraction = 0.0;
        state.animationStaggerOrder = 0;
        state.chartTitle.clear();state.chartSubtitle.clear();
        state.chartTitleSize=20.0;state.chartSubtitleSize=13.0;
        state.legendTextSize=12.0;state.legendSwatchSize=12.0;
        state.chartPadding=12.0;state.chartTitleColor=0x00FFFFFFu;
        state.chartSubtitleColor=0x00C8C8C8u;
        state.legendPosition=ChartLegendPosition::Automatic;
        state.boxWhiskerMultiplier=1.5;
        state.seriesStyles.clear();
    };
    auto workflowStyleOnly = source;
    clearV10ChartStyle(workflowStyleOnly.singleChart);
    for (const auto& [id, data] :
        workflowStyleOnly.workflow.instances.DataResources())
        if (const auto* editor = std::any_cast<EditorState>(
                &data.editorSnapshot))
        {
            EditorState compatible = *editor;
            clearV10ChartStyle(compatible);
            assert(workflowStyleOnly.workflow.instances.SetDataEditorSnapshot(
                id, std::move(compatible)) == Workflow::InstanceStateError::None);
        }
    std::vector<std::byte> workflowStyleCompatibilityBytes;
    assert(ProjectSerializer::EncodeCompatible(workflowStyleOnly,
        ProjectSerializer::kAnalysisChartSourceSchemaVersion,
        workflowStyleCompatibilityBytes).status ==
            ProjectSerializerStatus::UnsupportedPersistentState);

    auto legacyCompatibleSource = workflowStyleOnly;
    std::vector<std::pair<Workflow::NodeId, EditorState>> compatibleVisuals;
    for (const auto& [id, visual] :
        legacyCompatibleSource.workflow.instances.VisualInstances())
        if (const auto* editor = std::any_cast<EditorState>(
                &visual.editorSnapshot))
        {
            EditorState compatible = *editor;
            clearV10ChartStyle(compatible);
            compatibleVisuals.emplace_back(id, std::move(compatible));
        }
    for (auto& [id, editor] : compatibleVisuals)
        assert(legacyCompatibleSource.workflow.instances.SetVisualEditorSnapshot(
            id, std::move(editor)) == Workflow::InstanceStateError::None);
    std::vector<std::byte> schema2Bytes;
    assert(ProjectSerializer::EncodeCompatible(legacyCompatibleSource,
        ProjectSerializer::kDatasetSchemaVersion, schema2Bytes).IsSuccess());
    BasicSDocumentSnapshot schema2Decoded;
    assert(ProjectSerializer::Decode(schema2Bytes, schema2Decoded).IsSuccess());
    for (const std::uint32_t legacySchema : {
        ProjectSerializer::kExtendedMappingSchemaVersion,
        ProjectSerializer::kSemanticPresentationSchemaVersion,
        ProjectSerializer::kParallelPresentationSchemaVersion,
        ProjectSerializer::kStandaloneDatasetSchemaVersion,
        ProjectSerializer::kDataViewSchemaVersion,
        ProjectSerializer::kAnalysisOperationsSchemaVersion})
    {
        std::vector<std::byte> compatibilityBytes;
        assert(ProjectSerializer::EncodeCompatible(legacyCompatibleSource, legacySchema,
            compatibilityBytes).IsSuccess());
        BasicSDocumentSnapshot compatibilityDecoded;
        assert(ProjectSerializer::Decode(compatibilityBytes,
            compatibilityDecoded).IsSuccess());
        const auto* compatibilityVisual =
            compatibilityDecoded.workflow.instances.FindVisual(
                compatibilityDecoded.workflow.instances.VisualInstances().
                    begin()->first);
        assert(compatibilityVisual &&
            compatibilityVisual->datasetChartMapping.parallelPresentationMode ==
                DataModel::DatasetParallelPresentationMode::Combined &&
            compatibilityVisual->datasetChartMapping.barLayoutMode ==
                DataModel::DatasetBarLayoutMode::Grouped &&
            compatibilityVisual->datasetChartMapping.histogramMode ==
                DataModel::DatasetHistogramMode::None &&
            compatibilityVisual->datasetChartMapping.tabType ==
                DataModel::DatasetTabType::Series &&
            compatibilityVisual->datasetChartMapping.source ==
                DataModel::DatasetChartSource::Original &&
            compatibilityVisual->datasetChartMapping.
                dataViewDimensionColumnId.empty() &&
            compatibilityVisual->datasetChartMapping.
                activeDataViewIdentity.empty() &&
            compatibilityVisual->datasetChartMapping.histogramBinCount == 10 &&
            compatibilityVisual->datasetChartMapping.histogramEdges.empty());
        assert(!compatibilityDecoded.singleChartDataset);
    }

    // The v2 envelope discriminates Dataset from legacy Series explicitly.
    auto datasetSource = MakeDatasetDocument();
    const auto datasetResourceId = datasetSource.workflow.instances.
        DataNodeResources().begin()->second;
    const auto* sourceDatasetState = datasetSource.workflow.instances.
        FindData(datasetResourceId);
    assert(sourceDatasetState && sourceDatasetState->dataset);
    DataModel::DatasetOperationSpecification workflowCenter{
        "derive.workflow.center",
        DataModel::DerivedColumnOperationKind::MeanCenter, {"number"}, 0.0,
        DataModel::MissingValuePolicy::Exclude, "number.centered",
        "Centered Number"};
    const auto workflowDerived = DataModel::DeriveDatasetColumn(
        *sourceDatasetState->dataset, workflowCenter);
    assert(workflowDerived.IsReady());
    DataModel::DatasetFilterSpecification workflowFilter{"number",
        DataModel::DatasetFilterComparison::Greater,
        DataModel::DatasetCell::Finite(0.0)};
    DataModel::DatasetGroupingSpecification workflowGrouping{"category",
        "number", DataModel::DatasetAggregationKind::Mean, false};
    assert(datasetSource.workflow.instances.SetDatasetAnalysis(
        datasetResourceId, workflowDerived.dataset, workflowFilter,
        workflowGrouping, {workflowCenter}) == Workflow::InstanceStateError::None);
    std::vector<std::byte> datasetBytes;
    assert(ProjectSerializer::Encode(datasetSource, datasetBytes).IsSuccess());
    BasicSDocumentSnapshot datasetDecoded;
    assert(ProjectSerializer::Decode(datasetBytes, datasetDecoded).IsSuccess());
    const auto datasetNode = datasetDecoded.workflow.instances
        .DataNodeResources().begin()->first;
    const auto* datasetState = datasetDecoded.workflow.instances
        .FindDataForNode(datasetNode);
    assert(datasetState && datasetState->dataset &&
        *datasetState->dataset == workflowDerived.dataset &&
        datasetState->filter == workflowFilter &&
        datasetState->grouping == workflowGrouping &&
        datasetState->operations ==
            std::vector<DataModel::DatasetOperationSpecification>{workflowCenter});
    assert(datasetState->resourceId == datasetSource.workflow.instances
        .DataNodeResources().begin()->second);
    const auto datasetGraphNode = std::find_if(
        datasetDecoded.workflow.nodes.begin(), datasetDecoded.workflow.nodes.end(),
        [&](const auto& value) { return value.id == datasetNode; });
    assert(datasetGraphNode != datasetDecoded.workflow.nodes.end());
    assert(datasetState->dataset->Cardinality()->recordCount == 4 &&
        !datasetState->dataset->Cardinality()->originalObservationCount &&
        datasetState->dataset->Cardinality()->derivedRecordCount == 4);
    std::vector<std::byte> datasetV7Bytes;
    assert(ProjectSerializer::EncodeCompatible(datasetSource,
        ProjectSerializer::kDataViewSchemaVersion, datasetV7Bytes).status ==
            ProjectSerializerStatus::UnsupportedPersistentState);
    std::unique_ptr<Workflow::WorkflowCanvasModel> datasetReplacement;
    assert(Workflow::BuildWorkflowDocumentReplacement(
        datasetDecoded.workflow, datasetReplacement).IsSuccess());
    const auto* rebuiltDatasetNode = datasetReplacement->Runtime().Graph()
        .FindNode(datasetNode);
    assert(rebuiltDatasetNode && rebuiltDatasetNode->Data() &&
        rebuiltDatasetNode->Data()->type == Workflow::ValueType::Dataset &&
        rebuiltDatasetNode->FindPort(Workflow::kDataDatasetOutputPortId));

    // Compatibility encoding exercises the actual frozen v1 writer/decoder
    // without relying on byte-offset surgery as newer records are appended.
    std::vector<std::byte> legacyBytes;
    assert(ProjectSerializer::EncodeCompatible(legacyCompatibleSource,
        ProjectSerializer::kLegacySchemaVersion, legacyBytes).IsSuccess());
    BasicSDocumentSnapshot legacyDecoded;
    assert(ProjectSerializer::Decode(legacyBytes, legacyDecoded).IsSuccess());
    const auto* legacyState = legacyDecoded.workflow.instances.FindData(
        source.workflow.instances.DataNodeResources().begin()->second);
    assert(legacyState && !legacyState->dataset &&
        legacyState->series.points.size() == 3);

    BasicSDocumentSnapshot unchanged = source;
    {
        auto scientific=source;
        auto& view=scientific.datasetBindings.scientific;
        std::vector<std::byte> blob;
        assert(ProjectSerializer::EncodeCompatible(scientific,30,blob).IsSuccess());
        view.camera.ortho=true;view.camera.zoom=1.5f;view.camera.grid=false;
        view.axes[0]={true,true,1e-50,1e60,L"X (mm)"};
        auto check=scientific;
        assert(ProjectSerializer::Decode(blob,check).IsSuccess());
        assert(check.datasetBindings.scientific==Scientific3D::Settings{});
        assert(ProjectSerializer::EncodeCompatible(scientific,30,blob).status==ProjectSerializerStatus::UnsupportedPersistentState);
        assert(ProjectSerializer::Encode(scientific,blob).IsSuccess());
        assert(ProjectSerializer::Decode(blob,check).IsSuccess()&&check.datasetBindings.scientific==view);
        assert(ProjectSerializer::EncodeCompatible(scientific,31,blob).IsSuccess());
        assert(ProjectSerializer::Decode(blob,check).IsSuccess()&&check.datasetBindings.scientific==view);
        auto& scene=view.study;
        scene.type=1;scene.source="raw";scene.revision=9;scene.second="other";scene.secondRevision=8;
        scene.visible=2;scene.series=1;scene.row=1ULL<<58;scene.size=2;scene.columns={"x","y","z"};
        assert(!ProjectSerializer::EncodeCompatible(scientific,31,blob).IsSuccess());
        assert(ProjectSerializer::Encode(scientific,blob).IsSuccess());
        assert(ProjectSerializer::Decode(blob,check).IsSuccess()&&check.datasetBindings.scientific==view);
        assert(ProjectSerializer::EncodeCompatible(scientific,32,blob).IsSuccess());
        auto& run=scientific.datasetBindings.simulation;
        run.id="simulation.v1.1";run.revision=1;run.time=.25;run.camera.zoom=2;run.space=true;
        check=scientific;
        assert(ProjectSerializer::Decode(blob,check).IsSuccess()&&check.datasetBindings.simulation.id.empty());
        assert(!ProjectSerializer::EncodeCompatible(scientific,32,blob).IsSuccess());
        assert(ProjectSerializer::Encode(scientific,blob).IsSuccess());
        assert(ProjectSerializer::Decode(blob,check).IsSuccess()&&check.datasetBindings.simulation==run);
        assert(ProjectSerializer::EncodeCompatible(scientific,33,blob).IsSuccess());
        assert(ProjectSerializer::Decode(blob,check).IsSuccess()&&!check.datasetBindings.simulation.adaptive);
        run.adaptive=true;run.rk4=false;
        auto backup=scene;
        scene.second.clear();scene.secondRevision=0;scene.series=0;scene.visible=3;
        scene.model.kind=2;scene.model.count=48;scene.model.condition=5;scene.model.beta[5]=-.75;
        assert(!ProjectSerializer::EncodeCompatible(scientific,33,blob).IsSuccess());
        assert(ProjectSerializer::Encode(scientific,blob).IsSuccess());
        assert(ProjectSerializer::Decode(blob,check).IsSuccess()&&check.datasetBindings.scientific==view&&check.datasetBindings.simulation==run);
        scene=backup;
        run.step=0;assert(!ProjectSerializer::Encode(scientific,blob).IsSuccess());run={};
        scene.visible=1;assert(!ProjectSerializer::Encode(scientific,blob).IsSuccess());
        for(unsigned type:{3u,4u}){
            scene={};scene.type=type;scene.a=-2;scene.b=9;scene.samples=257;
            scene.formula=type==3?std::array<std::wstring,3>{L"x^2+y^2",L"",L""}:
                std::array<std::wstring,3>{L"cos(t)",L"sin(t)",L"t"};
            assert(ProjectSerializer::Encode(scientific,blob).IsSuccess());
            assert(ProjectSerializer::Decode(blob,check).IsSuccess()&&check.datasetBindings.scientific==view);
            scene.samples=1;assert(!ProjectSerializer::Encode(scientific,blob).IsSuccess());
        }
        scene={};
        view.axes[0].lo=0;
        assert(!ProjectSerializer::Encode(scientific,blob).IsSuccess());
    }
    const int unchangedWidth = unchanged.singleChart.width;
    assert(ProjectSerializer::Decode({}, unchanged).status ==
        ProjectSerializerStatus::WrongMagic);
    assert(unchanged.singleChart.width == unchangedWidth);

    auto malformed = encoded;
    malformed[0] = std::byte{0};
    assert(ProjectSerializer::Decode(malformed, unchanged).status ==
        ProjectSerializerStatus::WrongMagic);
    assert(unchanged.singleChart.width == unchangedWidth);

    malformed = encoded;
    PutU32(malformed, 8, ProjectSerializer::kSchemaVersion + 1);
    assert(ProjectSerializer::Decode(malformed, unchanged).status ==
        ProjectSerializerStatus::UnsupportedSchema);

    // Dataset schema and resource discriminators are validated before the
    // decoded candidate can replace the caller's live snapshot.
    const std::string datasetResource = datasetSource.workflow.instances
        .DataNodeResources().begin()->second.Value();
    const std::size_t datasetPayload = FindResourcePayloadOffset(
        datasetBytes, datasetResource);
    malformed = datasetBytes;
    PutU32(malformed, datasetPayload + 8, 999u);
    BasicSDocumentSnapshot atomicDestination = source;
    assert(ProjectSerializer::Decode(malformed, atomicDestination).status ==
        ProjectSerializerStatus::UnsupportedSchema);
    assert(atomicDestination.workflow.workflowId == source.workflow.workflowId);

    malformed = datasetBytes;
    PutU32(malformed, datasetPayload + 4, 999u);
    assert(ProjectSerializer::Decode(malformed, atomicDestination).status ==
        ProjectSerializerStatus::InvalidValue);

    for (const std::size_t length : {std::size_t{9}, encoded.size() / 2,
             encoded.size() - 1})
    {
        malformed.assign(encoded.begin(), encoded.begin() + length);
        assert(!ProjectSerializer::Decode(malformed, unchanged).IsSuccess());
        assert(unchanged.singleChart.width == unchangedWidth);
    }

    // Offset 24 is the first bounded UTF-8 string length (background path).
    malformed = encoded;
    PutU32(malformed, 24, 1024u * 1024u + 1u);
    assert(ProjectSerializer::Decode(malformed, unchanged).status ==
        ProjectSerializerStatus::LimitExceeded);

    const auto backgroundPathBytes = GetU32(encoded, 24);
    const std::size_t fitModeOffset = 28 + backgroundPathBytes;
    malformed = encoded;
    PutU32(malformed, fitModeOffset, 0xffffffffu);
    assert(!ProjectSerializer::Decode(malformed, unchanged).IsSuccess());

    malformed = encoded;
    PutU64(malformed, fitModeOffset + 4, 0x7ff8000000000000ull);
    assert(ProjectSerializer::Decode(malformed, unchanged).status ==
        ProjectSerializerStatus::InvalidValue);

    // chartType/enabled/path/fit/opacity/scale/value mode/width/height are
    // followed by the bounded canonical-data count.
    const std::size_t dataCountOffset = fitModeOffset + 4 + 8 + 8 + 4 + 4 + 4;
    malformed = encoded;
    PutU32(malformed, dataCountOffset,
        static_cast<std::uint32_t>(XData::kCapacity + 1));
    assert(ProjectSerializer::Decode(malformed, unchanged).status ==
        ProjectSerializerStatus::LimitExceeded);

    auto invalidNumber = source;
    invalidNumber.singleChart.backgroundOpacity =
        std::numeric_limits<double>::quiet_NaN();
    std::vector<std::byte> rejected;
    assert(!ProjectSerializer::Encode(invalidNumber, rejected).IsSuccess());

    auto unsupported = source;
    const auto visualId = source.workflow.instances.VisualInstances().begin()->first;
    assert(unsupported.workflow.instances.SetVisualEditorSnapshot(
        visualId, std::string{"unsupported-any"}) ==
        Workflow::InstanceStateError::None);
    assert(ProjectSerializer::Encode(unsupported, rejected).status ==
        ProjectSerializerStatus::UnsupportedPersistentState);

    BasicSProjectRecord invalidRecord;
    assert(CapturePersistentProjectRecord(source, invalidRecord).IsSuccess());
    assert(!invalidRecord.workflow.instances.dataResources.empty());
    invalidRecord.workflow.instances.dataResources.front().editor.kind =
        static_cast<PersistentEditorStateKind>(999);
    BasicSDocumentSnapshot recordDestination = source;
    assert(!BuildDocumentSnapshot(invalidRecord, recordDestination).IsSuccess());
    assert(recordDestination.singleChart.width == source.singleChart.width);

    assert(CapturePersistentProjectRecord(source, invalidRecord).IsSuccess());
    assert(!invalidRecord.workflow.instances.matrices.empty());
    invalidRecord.workflow.instances.matrices.front().history.currentIndex =
        invalidRecord.workflow.instances.matrices.front().history.entries.size();
    assert(!BuildDocumentSnapshot(invalidRecord, recordDestination).IsSuccess());

    assert(CapturePersistentProjectRecord(source, invalidRecord).IsSuccess());
    invalidRecord.workflow.instances.dataResources.clear();
    assert(!BuildDocumentSnapshot(invalidRecord, recordDestination).IsSuccess());

    assert(CapturePersistentProjectRecord(datasetSource, invalidRecord).IsSuccess());
    auto& invalidDatasetRecord =
        invalidRecord.workflow.instances.dataResources.front();
    invalidDatasetRecord.dataset.rows.front().cells[1] =
        DataModel::DatasetCell::Category("missing-category-id");
    const auto destinationWorkflow = recordDestination.workflow.workflowId;
    assert(!BuildDocumentSnapshot(invalidRecord, recordDestination).IsSuccess());
    assert(recordDestination.workflow.workflowId == destinationWorkflow);

    assert(CapturePersistentProjectRecord(datasetSource, invalidRecord).IsSuccess());
    invalidRecord.workflow.instances.dataResources.front().version = 999;
    assert(BuildDocumentSnapshot(invalidRecord, recordDestination).status ==
        PersistentRecordStatus::UnsupportedVersion);

    auto invalidGraph = source;
    invalidGraph.workflow.connections.front().connection.targetNodeId =
        Workflow::NodeId{"missing.999"};
    assert(ProjectSerializer::Encode(invalidGraph, malformed).IsSuccess());
    assert(!ProjectSerializer::Decode(malformed, unchanged).IsSuccess());
    assert(unchanged.singleChart.width == unchangedWidth);

    // Schema v18 persists reproducible registry transformation definitions;
    // the materialized Dataset remains the sole canonical output value.
    EditorStateSession pipelineEditor;
    WorkflowDocumentController pipelineWorkflow(
        Workflow::WorkflowId{"bspj-transformations"});
    auto pipelineDocument=CaptureBasicSDocument(pipelineEditor,pipelineWorkflow);
    auto raw=MakeCompleteTypedDataset();raw.origin=DataModel::DatasetOrigin::Raw;
    raw.lineage.clear();raw.sourceId="dataset.raw";
    const DataModel::DatasetId rawId{"dataset.raw"};
    const DataModel::DatasetId derivedId{"dataset.cleaned"};
    assert(pipelineDocument.datasets.Create({rawId,L"Raw",1,raw,{}}).Succeeded());
    DataModel::TransformationStep clean;
    clean.stableId="step.scale";
    clean.kind=DataModel::TransformationStepKind::ScaleOffset;
    clean.columnIds={"number"};clean.outputColumnId="scaled";
    clean.outputDisplayName="Scaled";clean.scale=2.0;clean.offset=1.0;
    DataModel::TransformationPipeline pipeline{"pipeline.clean",rawId,derivedId,
        L"Cleaned",{clean}};
    assert(pipelineDocument.datasets.UpsertPipeline(pipeline).Succeeded());
    std::vector<std::byte> pipelineBytes;
    assert(ProjectSerializer::Encode(pipelineDocument,pipelineBytes).IsSuccess());
    assert(GetU32(pipelineBytes,8)==
        ProjectSerializer::kSchemaVersion);
    BasicSDocumentSnapshot pipelineDecoded;
    assert(ProjectSerializer::Decode(pipelineBytes,pipelineDecoded).IsSuccess());
    assert(pipelineDecoded.datasets.ResolvePipeline("pipeline.clean")&&
        *pipelineDecoded.datasets.ResolvePipeline("pipeline.clean")==pipeline&&
        pipelineDecoded.datasets.Resolve(derivedId)&&
        pipelineDecoded.datasets.Resolve(derivedId)->dataset.columns.back().id==
            "scaled");
    std::vector<std::byte> genuineV18;
    assert(ProjectSerializer::EncodeCompatible(pipelineDocument,
        ProjectSerializer::kTransformationPipelineSchemaVersion,
        genuineV18).IsSuccess());
    BasicSDocumentSnapshot migratedV18;
    assert(ProjectSerializer::Decode(genuineV18, migratedV18).IsSuccess() &&
        migratedV18.datasets.ResolvePipeline("pipeline.clean"));
    std::vector<std::byte> forbiddenV17;
    assert(ProjectSerializer::EncodeCompatible(pipelineDocument,
        ProjectSerializer::kDashboardTimelineSchemaVersion,forbiddenV17).status==
        ProjectSerializerStatus::UnsupportedPersistentState);
    std::vector<std::byte> genuineV17;
    assert(ProjectSerializer::EncodeCompatible(source,
        ProjectSerializer::kDashboardTimelineSchemaVersion,genuineV17).IsSuccess());
    BasicSDocumentSnapshot migratedV17;
    assert(ProjectSerializer::Decode(genuineV17,migratedV17).IsSuccess()&&
        migratedV17.datasets.Pipelines().empty());

    // PR #118 schema v19 appends Workflow-local typed transformation and
    // statistics configuration. v18 remains readable and cannot silently
    // discard these records during compatibility export.
    EditorStateSession analysisEditor;
    WorkflowDocumentController analysisWorkflow(
        Workflow::WorkflowId{"bspj-workflow-analysis"});
    auto sourceNode = analysisWorkflow.Model().CreateDatasetNode(raw, {0, 0});
    auto transformNode = analysisWorkflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::DatasetTransformation, {240, 0});
    auto statisticsNode = analysisWorkflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::DatasetStatistics, {480, 0});
    assert(sourceNode && transformNode && statisticsNode);
    auto transformState = analysisWorkflow.Model().InstanceStore().
        FindDatasetTransformation(*transformNode);
    auto statisticsState = analysisWorkflow.Model().InstanceStore().
        FindDatasetStatistics(*statisticsNode);
    assert(transformState && statisticsState);
    {
        Workflow::ResearchBinding binding{Workflow::ResearchOperation::Grid,"time_s","response"};
        assert(analysisWorkflow.Model().ConfigureResearch(*transformNode,binding));
        auto study=CaptureBasicSDocument(analysisEditor,analysisWorkflow);
        std::vector<std::byte> bytes;
        assert(!ProjectSerializer::EncodeCompatible(study,
            ProjectSerializer::kWorkflowAnalysisSchemaVersion,bytes).IsSuccess());
        assert(ProjectSerializer::Encode(study,bytes).IsSuccess());
        BasicSDocumentSnapshot restored;
        assert(ProjectSerializer::Decode(bytes,restored).IsSuccess());
        const auto config=restored.workflow.instances.FindDatasetTransformation(*transformNode);
        assert(config && config->research==binding && config->revision==transformState->revision);
        transformState->research={};
    }
    transformState->pipeline.steps = {clean};
    statisticsState->columnId = "scaled";
    statisticsState->percentiles = {0.1, 0.5, 0.9};
    const auto analysisDocument = CaptureBasicSDocument(
        analysisEditor, analysisWorkflow);
    std::vector<std::byte> workflowAnalysisBytes;
    assert(ProjectSerializer::Encode(analysisDocument,
        workflowAnalysisBytes).IsSuccess() &&
        GetU32(workflowAnalysisBytes, 8) ==
            ProjectSerializer::kSchemaVersion);
    BasicSDocumentSnapshot workflowAnalysisDecoded;
    assert(ProjectSerializer::Decode(workflowAnalysisBytes,
        workflowAnalysisDecoded).IsSuccess());
    const auto decodedTransform = workflowAnalysisDecoded.workflow.instances.
        FindDatasetTransformation(*transformNode);
    const auto decodedStatistics = workflowAnalysisDecoded.workflow.instances.
        FindDatasetStatistics(*statisticsNode);
    assert(decodedTransform && decodedStatistics &&
        decodedTransform->pipeline.steps == transformState->pipeline.steps &&
        decodedStatistics->columnId == "scaled" &&
        decodedStatistics->percentiles == statisticsState->percentiles);
    std::vector<std::byte> genuineV19;
    assert(ProjectSerializer::EncodeCompatible(analysisDocument,
        ProjectSerializer::kWorkflowAnalysisSchemaVersion,
        genuineV19).IsSuccess());
    BasicSDocumentSnapshot migratedV19;
    assert(ProjectSerializer::Decode(genuineV19, migratedV19).IsSuccess() &&
        migratedV19.workflow.instances.FindDatasetTransformation(
            *transformNode)->pipeline.secondarySourceDatasetId == std::nullopt);
    std::vector<std::byte> forbiddenV18;
    const auto rejectedV18 = ProjectSerializer::EncodeCompatible(analysisDocument,
        ProjectSerializer::kTransformationPipelineSchemaVersion, forbiddenV18);
    assert(rejectedV18.status == ProjectSerializerStatus::UnsupportedPersistentState);

    // Schema v20 extends the same canonical pipeline with an explicit second
    // Dataset identity and relational/temporal step payloads.  Older schemas
    // must reject those fields instead of silently dropping them.
    auto right = raw;
    right.sourceId = "dataset.right";
    const DataModel::DatasetId rightId{"dataset.right"};
    assert(pipelineDocument.datasets.Create(
        {rightId, L"Right", 1, right, {}}).Succeeded());
    DataModel::TransformationStep join;
    join.stableId = "step.join";
    join.kind = DataModel::TransformationStepKind::JoinDatasets;
    join.join.mode = DataModel::DatasetJoinMode::Left;
    join.join.leftKeyColumnIds = {"number"};
    join.join.rightKeyColumnIds = {"number"};
    DataModel::TransformationStep groupAfterJoin;
    groupAfterJoin.stableId = "step.group.after.join";
    groupAfterJoin.kind = DataModel::TransformationStepKind::GroupAggregate;
    groupAfterJoin.grouping.groupColumnIds = {"number"};
    groupAfterJoin.grouping.aggregations = {{
        DataModel::GroupAggregationKind::CountRows, "", "joined.rows",
        "Joined rows", DataModel::MissingValuePolicy::Exclude}};
    DataModel::TransformationPipeline relational{
        "pipeline.join", rawId, DataModel::DatasetId{"dataset.joined"},
        L"Joined", {join, groupAfterJoin}};
    relational.secondarySourceDatasetId = rightId;
    assert(pipelineDocument.datasets.UpsertPipeline(relational).Succeeded());
    assert(pipelineDocument.datasets.ResolvePipeline("pipeline.join")->
        secondarySourceDatasetId == rightId);
    Application::BasicSProjectRecord relationalRecord;
    assert(Application::CapturePersistentProjectRecord(
        pipelineDocument, relationalRecord).IsSuccess());
    const auto capturedRelational = std::find_if(
        relationalRecord.transformationPipelines.begin(),
        relationalRecord.transformationPipelines.end(), [](const auto& item)
        { return item.stableId == "pipeline.join"; });
    assert(capturedRelational != relationalRecord.transformationPipelines.end() &&
        capturedRelational->secondarySourceDatasetId == rightId);
    std::vector<std::byte> relationalBytes;
    assert(ProjectSerializer::Encode(pipelineDocument,
        relationalBytes).IsSuccess());
    BasicSDocumentSnapshot relationalDecoded;
    const auto relationalDecodeResult = ProjectSerializer::Decode(
        relationalBytes, relationalDecoded);
    if (!relationalDecodeResult.IsSuccess())
        std::cerr << "v20 relational decode failed: " <<
            relationalDecodeResult.diagnostic << '\n';
    assert(relationalDecodeResult.IsSuccess());
    const auto* decodedRelational = relationalDecoded.datasets.ResolvePipeline(
        "pipeline.join");
    assert(decodedRelational && *decodedRelational == relational);
    std::vector<std::byte> forbiddenV19;
    assert(ProjectSerializer::EncodeCompatible(pipelineDocument,
        ProjectSerializer::kWorkflowAnalysisSchemaVersion,
        forbiddenV19).status ==
            ProjectSerializerStatus::UnsupportedPersistentState);

    auto workflowRelationalDocument = analysisDocument;
    auto workflowRelationalState = workflowRelationalDocument.workflow.instances.
        FindDatasetTransformation(*transformNode);
    assert(workflowRelationalState);
    workflowRelationalState->pipeline.steps = {join, groupAfterJoin};
    workflowRelationalState->pipeline.secondarySourceDatasetId = rightId;
    std::vector<std::byte> workflowRelationalBytes;
    assert(ProjectSerializer::Encode(workflowRelationalDocument,
        workflowRelationalBytes).IsSuccess());
    BasicSDocumentSnapshot workflowRelationalDecoded;
    assert(ProjectSerializer::Decode(workflowRelationalBytes,
        workflowRelationalDecoded).IsSuccess());
    const auto decodedWorkflowRelational = workflowRelationalDecoded.workflow.
        instances.FindDatasetTransformation(*transformNode);
    assert(decodedWorkflowRelational &&
        decodedWorkflowRelational->pipeline.steps ==
            workflowRelationalState->pipeline.steps &&
        decodedWorkflowRelational->pipeline.secondarySourceDatasetId == rightId);

    const auto directory = std::filesystem::temp_directory_path() /
        "BasicS_ProjectSerializerTests";
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    assert(!error);
    const auto projectPath = directory / "round-trip.bspj";
    assert(ProjectSerializer::Save(source, projectPath).IsSuccess());
    const auto validFile = ReadFile(projectPath);
    BasicSDocumentSnapshot loaded;
    assert(ProjectSerializer::Load(projectPath, loaded).IsSuccess());
    assert(loaded.singleChart.width == source.singleChart.width);

    // Encoding fails before the sibling temporary is created/replaced, so an
    // existing valid destination remains exactly unchanged.
    assert(!ProjectSerializer::Save(invalidNumber, projectPath).IsSuccess());
    assert(ReadFile(projectPath) == validFile);
    assert(ProjectSerializer::Load(projectPath, loaded).IsSuccess());

    std::filesystem::remove_all(directory, error);
    {
        std::vector<std::byte> oversized((sizeof(void*)==8?320ULL:256ULL)*1024*1024+1);
        BasicSDocumentSnapshot rejected;
        assert(ProjectSerializer::Decode(oversized,rejected).status==ProjectSerializerStatus::LimitExceeded);
    }
    std::cout << "Project serializer tests passed\n";
    return 0;
}
