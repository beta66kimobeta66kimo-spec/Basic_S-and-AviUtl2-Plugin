#include "Application/EditorApplicationServices.h"
#include "Application/DocumentSession.h"
#include "Application/PersistentValueRecords.h"
#include "Application/WorkflowEditorAdapter.h"
#include "Workflow/OutputWorkflowNode.h"
#include "Workflow/WorkflowPresentationHistory.h"
#include "Workflow/VisualModifierWorkflowNode.h"
#include "Application/RasterImageExport.h"
#include "EditorStateChartBuilder.h"
#include "Chart.h"
#include "DataViewPresentation.h"

#include <cassert>
#include <chrono>
#include <cmath>
#include <iostream>
#include <array>
#include <filesystem>
#include <fstream>

int main()
{
    using namespace Application;
    EditorState initial;
    EditorStateSession session(initial);
    EditorState candidate = session.State();
    candidate.gridVisible = 0;
    assert(session.Commit(candidate).Applied());
    assert(session.State().gridVisible == 0 && session.Revision() == 1);
    candidate = session.State();
    candidate.width = 0;
    assert(!session.Commit(candidate).Applied());
    assert(session.State().gridVisible == 0 && session.Revision() == 1);

    DataModel::TypedDataset directDataset;
    directDataset.sourceId = "standalone.direct";
    directDataset.columns = {
        {"x", "Year", DataModel::DatasetColumnRole::IndependentVariable,
            DataModel::DatasetValueType::Numeric},
        {"a", "Product A", DataModel::DatasetColumnRole::DependentVariable,
            DataModel::DatasetValueType::Numeric},
        {"b", "Product B", DataModel::DatasetColumnRole::Value,
            DataModel::DatasetValueType::Numeric}};
    directDataset.rows = {
        {1, {DataModel::DatasetCell::Finite(2024),
            DataModel::DatasetCell::Finite(12), DataModel::DatasetCell::Finite(8)}},
        {2, {DataModel::DatasetCell::Finite(2025),
            DataModel::DatasetCell::Finite(15), DataModel::DatasetCell::Finite(9)}}};
    DataModel::DatasetChartMapping directMapping;
    directMapping.mode = DataModel::DatasetChartMappingMode::Explicit;
    directMapping.xColumnId = "x"; directMapping.yColumnId = "a";
    directMapping.additionalValueColumnIds = {"b"};
    {
        EditorStateSession analysisSession;
        auto groupedMapping = directMapping;
        groupedMapping.source =
            DataModel::DatasetChartSource::GroupedAggregated;
        groupedMapping.yColumnId = "analysis.aggregate.2.a";
        groupedMapping.additionalValueColumnIds.clear();
        EditorStateSession::DatasetChartState groupedState{directDataset,
            groupedMapping, std::nullopt,
            DataModel::DatasetGroupingSpecification{"x", "a",
                DataModel::DatasetAggregationKind::Mean, false}, {}};
        assert(!analysisSession.DatasetChart());
        // A candidate remains caller-owned until the single document commit.
        assert(!analysisSession.DatasetChart());
        assert(analysisSession.CommitDatasetChart(groupedState).Applied());
        assert(analysisSession.DatasetChart()->mapping.source ==
            DataModel::DatasetChartSource::GroupedAggregated);
        assert(analysisSession.Undo() && !analysisSession.DatasetChart());
        assert(analysisSession.Redo() && analysisSession.DatasetChart() &&
            analysisSession.DatasetChart()->grouping == groupedState.grouping);
    }
    EditorState directEditor = session.State();
    directEditor.chartType = 1;
    assert(session.CommitDocument(directEditor,
        EditorStateSession::DatasetChartState{directDataset, directMapping}).Applied());
    assert(session.DatasetChart() && session.DatasetChart()->dataset == directDataset &&
        session.DatasetChart()->mapping == directMapping);
    DataModel::DatasetOperationSpecification centerSpec{
        "center.a", DataModel::DerivedColumnOperationKind::MeanCenter,
        {"a"}, 0.0, DataModel::MissingValuePolicy::Exclude,
        "a.centered", "Centered Product A"};
    const auto centeredDirect = DataModel::DeriveDatasetColumn(
        directDataset, centerSpec);
    assert(centeredDirect.IsReady());
    EditorStateSession::DatasetChartState analyzed{
        centeredDirect.dataset, directMapping, std::nullopt, std::nullopt,
        {centerSpec}};
    analyzed.mapping.source = DataModel::DatasetChartSource::Derived;
    analyzed.mapping.yColumnId = "a.centered";
    analyzed.mapping.additionalValueColumnIds.clear();
    assert(session.CommitDatasetChart(analyzed).Applied());
    assert(session.DatasetChart()->operations ==
        std::vector<DataModel::DatasetOperationSpecification>{centerSpec});
    assert(session.Undo() && session.DatasetChart()->dataset == directDataset &&
        session.DatasetChart()->operations.empty());
    assert(session.Redo() && session.DatasetChart()->dataset ==
        centeredDirect.dataset && session.DatasetChart()->mapping.source ==
            DataModel::DatasetChartSource::Derived);
    assert(session.Undo());
    auto invalidAnalysis = *session.DatasetChart();
    invalidAnalysis.filter = {"missing.column",
        DataModel::DatasetFilterComparison::IsMissing, {}};
    const auto analysisRevision = session.Revision();
    assert(!session.CommitDatasetChart(invalidAnalysis).Applied());
    assert(session.Revision() == analysisRevision &&
        !session.DatasetChart()->filter);
    auto dataViewMapping = directMapping;
    dataViewMapping.parallelPresentationMode =
        DataModel::DatasetParallelPresentationMode::Tabbed;
    dataViewMapping.tabType = DataModel::DatasetTabType::DataView;
    dataViewMapping.dataViewDimensionColumnId = "x";
    const auto directViews = DataModel::ResolveDataViewPartitions(
        directDataset, dataViewMapping);
    assert(directViews.IsReady() && directViews.partitions.size() == 2);
    dataViewMapping.activeDataViewIdentity =
        directViews.partitions.back().stableIdentity;
    const auto dataViewCommit = session.CommitDocument(directEditor,
        EditorStateSession::DatasetChartState{directDataset, dataViewMapping});
    assert(dataViewCommit.Applied());
    assert(session.DatasetChart()->mapping == dataViewMapping);
    assert(session.Undo() && session.DatasetChart()->mapping == directMapping);
    assert(session.Redo() && session.DatasetChart()->mapping == dataViewMapping);
    assert(session.Undo() && session.DatasetChart()->mapping == directMapping);
    const auto directRevision = session.Revision();
    auto invalidDirect = *session.DatasetChart();
    invalidDirect.mapping.yColumnId = "missing";
    directEditor.gridVisible = 1;
    assert(!session.CommitDocument(directEditor, invalidDirect).Applied());
    assert(session.Revision() == directRevision &&
        session.State().gridVisible == 0 &&
        session.DatasetChart()->mapping == directMapping);
    assert(session.CanUndo() && session.Undo());
    assert(!session.DatasetChart());
    assert(session.CanRedo() && session.Redo());
    assert(session.DatasetChart() && session.DatasetChart()->mapping == directMapping);
    assert(session.Undo());
    directEditor = session.State();
    directEditor.gridVisible = 1;
    assert(session.CommitDocument(directEditor,
        EditorStateSession::DatasetChartState{directDataset, directMapping}).Applied());
    assert(!session.CanRedo());
    EditorState replacement = session.State();
    replacement.width = 777;
    session.ReplaceDocument(replacement, std::nullopt);
    assert(session.State().width == 777 && !session.DatasetChart() &&
        !session.CanUndo() && !session.CanRedo());
    // Restore the state expected by the remaining application-service tests.
    replacement.width = EditorState{}.width;
    replacement.gridVisible = 0;
    session.ReplaceDocument(replacement, std::nullopt);

    TemporalPlaybackController playback;
    playback.SetDuration(2.0);
    playback.Play();
    assert(playback.NeedsPresentationWakeups());
    assert(playback.AdvanceFromPlayStart(std::chrono::duration<double>(0.5)));
    assert(playback.Progress() == 0.25);
    // A late presentation callback uses total elapsed time.  Missing a timer
    // wake-up cannot stretch the animation duration.
    assert(playback.AdvanceFromPlayStart(std::chrono::duration<double>(1.0)));
    assert(playback.Progress() == 0.5);
    playback.Pause();
    assert(!playback.NeedsPresentationWakeups());
    assert(!playback.AdvanceFromPlayStart(std::chrono::duration<double>(1.5)));
    assert(playback.Progress() == 0.5);
    playback.Play();
    assert(playback.AdvanceFromPlayStart(std::chrono::duration<double>(1.0)));
    assert(playback.Progress() == 1.0 &&
        playback.State() == PlaybackState::Completed);
    assert(!playback.NeedsPresentationWakeups());
    playback.Play();
    assert(playback.Progress() == 0.0);
    playback.Stop();
    assert(playback.Progress() == 0.0 &&
        playback.State() == PlaybackState::Stopped);
    assert(!playback.NeedsPresentationWakeups());

    {
        using Motion=Application::TemporalPlaybackController::Motion;
        auto seconds=[](double t){return std::chrono::duration<double>(t);};
        playback.Play(Motion::Reverse);
        assert(playback.Progress()==1.);
        assert(playback.AdvanceFromPlayStart(seconds(.5))&&playback.Progress()==.75);
        assert(playback.AdvanceFromPlayStart(seconds(3.))&&playback.Progress()==0.);
        assert(!playback.NeedsPresentationWakeups());
        playback.Play(Motion::Loop);
        assert(playback.AdvanceFromPlayStart(seconds(4.5))&&playback.Progress()==.25);
        playback.Play(Motion::PingPong);
        assert(playback.AdvanceFromPlayStart(seconds(2.))&&playback.Progress()==.75);
        playback.Pause();
        assert(!playback.AdvanceFromPlayStart(seconds(9.)));
        playback.Stop();
    }
    EditorState workflowPreviewFrame;
    workflowPreviewFrame.animationProgress = 100;
    const EditorState canonicalWorkflowState = workflowPreviewFrame;
    for (const double progress : {0.0, 0.25, 0.5, 0.75, 1.0})
    {
        EditorState frame = canonicalWorkflowState;
        assert(ApplyWorkflowPreviewTime(frame,
            Workflow::TemporalEvaluationContext{progress}));
        assert(frame.animationProgress == static_cast<int>(progress * 100.0));
        frame.animationEnabled = 1;
        frame.animationMode = 5;
        const auto renderState = BuildEditorStateRenderState(frame);
        assert(std::abs(renderState.progress - static_cast<float>(progress)) <
            1.0e-6f);
        assert(canonicalWorkflowState.animationProgress == 100);
    }
    EditorState invalidFrame = canonicalWorkflowState;
    assert(!ApplyWorkflowPreviewTime(invalidFrame,
        Workflow::TemporalEvaluationContext{-0.01}));
    assert(invalidFrame.animationProgress == 100);

    PreviewVisualOutputSink sink;
    assert(sink.Present(session.State()) && sink.Current());
    const auto canonicalRevision = session.Revision();
    EditorState previewCandidate = session.State();
    previewCandidate.gridVisible = 1;
    previewCandidate.axisTitleColorMode = 1;
    previewCandidate.axisTitleColor = 0x0012A4EFu;
    assert(sink.Present(previewCandidate));
    assert(sink.Current()->gridVisible == 1);
    assert(sink.Current()->axisTitleColorMode == 1 &&
        sink.Current()->axisTitleColor == 0x0012A4EFu);
    assert(session.State().gridVisible == 0);
    assert(session.State().axisTitleColorMode == 0);
    assert(session.Revision() == canonicalRevision);
    // Invalid intermediate text/state leaves the last valid Preview intact.
    previewCandidate.width = 0;
    assert(!sink.Present(previewCandidate));
    assert(sink.Current()->gridVisible == 1);
    assert(session.State().width != 0);
    // A subsequent valid candidate replaces the latest presentation; there is
    // no queued frame backlog.
    previewCandidate = session.State();
    previewCandidate.gridVisible = 0;
    previewCandidate.backgroundOpacity = 42.0;
    assert(sink.Present(previewCandidate));
    assert(sink.Current()->backgroundOpacity == 42.0);
    previewCandidate.axisTitleColorMode = 1;
    previewCandidate.axisTitleColor = 0x00654321u;
    assert(session.Commit(previewCandidate).Applied());
    assert(session.State().axisTitleColorMode == 1 &&
        session.State().axisTitleColor == 0x00654321u);
    sink.Clear();
    assert(!sink.Current());

    PresentationRequestGate presentation;
    assert(!presentation.Pending());
    assert(presentation.Request());
    assert(!presentation.Request()); // rapid input is coalesced, not queued
    assert(presentation.Pending());
    assert(presentation.Consume());
    assert(!presentation.Pending() && !presentation.Consume());

    // The Main Dataset candidate/Apply path must invalidate and rebuild a Pie
    // even when the retained mapping also contains columns used by other
    // multi-series chart families.
    EditorStateSession pieSession;
    EditorState pieCandidate=pieSession.State();
    pieCandidate.chartType=static_cast<int>(ChartType::Polar);
    pieCandidate.polarStyle=0;
    EditorStateSession::DatasetChartState pieDataset{directDataset,directMapping};
    PreviewVisualOutputSink pieSink;
    PresentationRequestGate piePresentation;
    assert(pieSink.Present(pieCandidate)&&piePresentation.Request());
    assert(pieSession.CommitDocument(pieCandidate,pieDataset).Applied());
    const auto pieResolved=DataModel::ResolveDatasetChartView(directDataset,
        directMapping);
    assert(pieResolved.IsReady()&&pieResolved.series.size()==2);
    const auto pieBuild=BuildEditorStateChart(*pieSink.Current(),640,420,
        nullptr,nullptr,&pieResolved);
    assert(pieBuild.IsReady()&&piePresentation.Consume());
    assert(pieSession.DatasetChart()->mapping==directMapping&&
        pieSession.State().chartType==static_cast<int>(ChartType::Polar));

    FramePerformanceProfiler profiler;
    for (int sample = 1; sample <= 300; ++sample)
        profiler.Record(FramePhase::Rasterization,
            std::chrono::duration<double, std::milli>(sample));
    profiler.RecordPresentationRequest(false);
    profiler.RecordPresentationRequest(true);
    profiler.RecordPaint();
    const auto raster = profiler.Statistics(FramePhase::Rasterization);
    assert(raster.sampleCount == FramePerformanceProfiler::kSampleCapacity);
    assert(raster.averageMilliseconds > 0.0);
    assert(raster.p95Milliseconds <= raster.worstMilliseconds);
    assert(profiler.PresentationRequests() == 2);
    assert(profiler.CoalescedRequests() == 1 && profiler.Paints() == 1);

    const std::filesystem::path pngPath = std::filesystem::temp_directory_path() /
        L"BasicS_StandaloneChartExportTest.png";
    const std::array<std::uint8_t, 16> bgra{
        0,0,255,255, 0,255,0,255, 255,0,0,255, 255,255,255,0};
    assert(Application::EncodePngBgra(pngPath.wstring(), 2, 2,
        bgra.data(), 8));
    std::ifstream png(pngPath, std::ios::binary);
    std::array<unsigned char, 24> header{};
    png.read(reinterpret_cast<char*>(header.data()), header.size());
    assert(png.gcount() == static_cast<std::streamsize>(header.size()));
    const std::array<unsigned char, 8> signature{137,80,78,71,13,10,26,10};
    assert(std::equal(signature.begin(), signature.end(), header.begin()));
    assert(header[16] == 0 && header[17] == 0 && header[18] == 0 &&
        header[19] == 2 && header[20] == 0 && header[21] == 0 &&
        header[22] == 0 && header[23] == 2);
    png.close();
    std::filesystem::remove(pngPath);

    WorkflowDocumentController workflow(Workflow::WorkflowId("standalone-test"));
    const auto data = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Data, {10.0, 20.0});
    const auto chart = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Chart, {280.0, 20.0});
    assert(data && chart);
    assert(workflow.Model().Runtime().Graph().NodeCount() == 2);
    assert(workflow.Model().InstanceStore().DataCount() == 1);
    assert(workflow.Model().InstanceStore().VisualCount() == 1);

    // Structural history restores in place because the Standalone controller,
    // hosted editors and preview all retain the canonical model address.  A
    // post-Undo evaluation must therefore use evaluators rebound to that
    // model's live instance store, not the temporary validation replacement.
    const auto beforeConnection =
        Workflow::CaptureWorkflowDocumentSnapshot(workflow.Model());
    assert(workflow.Model().BeginConnectionDrag(
        *data, Workflow::PortId{"series.out"}));
    assert(workflow.Model().CompleteConnectionDrag(
        *chart, Workflow::PortId{"series.in"}).IsValid());
    assert(Workflow::RestoreWorkflowDocumentSnapshot(
        workflow.Model(), beforeConnection).IsSuccess());
    assert(workflow.Model().Runtime().Graph().Connections().empty());
    const auto postUndoPreviewEvaluation = workflow.Evaluate(*data);
    assert(postUndoPreviewEvaluation.IsSuccess());
    assert(workflow.Model().Runtime().Output(
        *data, Workflow::PortId{"series.out"}) != nullptr);

    const auto document = CaptureBasicSDocument(session, workflow);
    EditorState changedDocumentState = session.State();
    changedDocumentState.width = 999;
    assert(session.Commit(changedDocumentState).Applied());
    assert(workflow.Model().MoveNode(*chart, {50.0, 0.0}));
    assert(RestoreBasicSDocumentTransactional(document, session, workflow)
        .IsSuccess());
    assert(session.State().width == document.singleChart.width);
    const auto savedChartPresentation = std::find_if(
        document.workflow.presentation.nodes.begin(),
        document.workflow.presentation.nodes.end(),
        [&](const Workflow::NodePresentation& value)
        { return value.nodeId == *chart; });
    assert(savedChartPresentation != document.workflow.presentation.nodes.end() &&
        workflow.Model().Presentations().at(*chart).position ==
            savedChartPresentation->position);
    auto invalidDocument = document;
    invalidDocument.workflow.schemaVersion =
        Workflow::kWorkflowDocumentSnapshotVersion + 1;
    const auto editorRevisionBeforeFailedRestore = session.Revision();
    const auto workflowNodesBeforeFailedRestore =
        workflow.Model().Runtime().Graph().NodeCount();
    assert(!RestoreBasicSDocumentTransactional(
        invalidDocument, session, workflow).IsSuccess());
    assert(session.Revision() == editorRevisionBeforeFailedRestore &&
        workflow.Model().Runtime().Graph().NodeCount() ==
            workflowNodesBeforeFailedRestore);

    // The persistence boundary is explicit and value-typed.  It may recreate
    // runtime stores, but no std::any/private runtime object crosses it.
    BasicSProjectRecord persistent;
    assert(CapturePersistentProjectRecord(document, persistent).IsSuccess());
    BasicSDocumentSnapshot persistentRoundTrip;
    assert(BuildDocumentSnapshot(persistent, persistentRoundTrip).IsSuccess());
    assert(persistentRoundTrip.singleChart.width == document.singleChart.width);
    assert(persistentRoundTrip.workflow.workflowId == document.workflow.workflowId);
    assert(persistentRoundTrip.workflow.nodes.size() ==
        document.workflow.nodes.size());
    assert(persistentRoundTrip.workflow.connections.size() ==
        document.workflow.connections.size());
    assert(persistentRoundTrip.workflow.instances.DataCount() ==
        document.workflow.instances.DataCount());
    assert(persistentRoundTrip.workflow.instances.VisualCount() ==
        document.workflow.instances.VisualCount());

    auto unsupportedAny = document;
    assert(unsupportedAny.workflow.instances.SetVisualEditorSnapshot(
        *chart, std::string{"not-a-persistent-editor-state"}) ==
        Workflow::InstanceStateError::None);
    BasicSProjectRecord rejected;
    const auto unsupportedResult = CapturePersistentProjectRecord(
        unsupportedAny, rejected);
    assert(unsupportedResult.status ==
        PersistentRecordStatus::UnsupportedEditorState);

    MatrixData matrixA(2, 2, {1.0, 2.0, 3.0, 4.0});
    MatrixData matrixB(2, 2, {2.0, 0.0, 1.0, 2.0});
    MatrixOperations::MatrixOperationHistory history;
    history.SetInitialMatrix(matrixA);
    history.SetInputB(matrixB);
    assert(history.Apply());
    history.SetInputB(matrixB);
    const auto historyRecord = history.CapturePersistentRecord();
    const auto restoredHistory = MatrixOperations::MatrixOperationHistory::
        FromPersistentRecord(historyRecord);
    assert(restoredHistory && restoredHistory->StepCount() ==
        history.StepCount() && restoredHistory->CurrentIndex() ==
        history.CurrentIndex());
    assert(restoredHistory->CapturePersistentRecord().entries.size() ==
        historyRecord.entries.size());
    auto invalidHistoryRecord = historyRecord;
    invalidHistoryRecord.currentIndex = invalidHistoryRecord.entries.size();
    assert(!MatrixOperations::MatrixOperationHistory::FromPersistentRecord(
        invalidHistoryRecord));

    struct WorkflowFrontend final : IWorkflowEditorFrontend
    {
        std::optional<EditorState> preview;
        std::wstring status;
        bool PresentWorkflowCandidate(const EditorState& value) override
        {
            preview = value;
            return true;
        }
        void WorkflowEditorStatus(std::wstring_view message, bool) override
        {
            status = message;
        }
    } frontend;
    Workflow::WorkflowEditorBinding binding;
    WorkflowEditorAdapter adapter(binding, &frontend);
    Workflow::WorkflowEditorContext dataContext;
    dataContext.workflowId = Workflow::WorkflowId("standalone-test");
    dataContext.activeNodeId = data;
    dataContext.activeNodeKind = Workflow::NodeKind::Data;
    dataContext.activeResourceId = workflow.Model().InstanceStore()
        .FindDataForNode(*data)->resourceId;
    dataContext.editorTarget = Workflow::EditorTarget::Data;
    dataContext.status = Workflow::EditorContextStatus::Active;
    adapter.Activate(dataContext, workflow.Model().InstanceStore(),
        workflow.Model().Runtime());
    EditorState workflowDraft;
    std::wstring workflowError;
    assert(adapter.Load(workflowDraft, workflowError));
    const auto originalRevision = workflow.Model().InstanceStore()
        .FindDataForNode(*data)->revision;
    workflowDraft.data[0].value = 42.0f;
    assert(adapter.Preview(workflowDraft, workflowError));
    assert(frontend.preview && frontend.preview->data[0].value == 42.0f);
    assert(workflow.Model().InstanceStore().FindDataForNode(*data)->revision ==
        originalRevision); // Preview never canonical-commits.
    EditorState invalidWorkflowDraft = workflowDraft;
    invalidWorkflowDraft.width = 0;
    assert(!adapter.Preview(invalidWorkflowDraft, workflowError));
    assert(frontend.preview->data[0].value == 42.0f);
    assert(adapter.Apply(workflowDraft, workflowError));
    assert(workflow.Model().InstanceStore().FindDataForNode(*data)
        ->series.points[0].y == 42.0);

    Workflow::WorkflowEditorContext chartContext;
    chartContext.workflowId = Workflow::WorkflowId("standalone-test");
    chartContext.activeNodeId = chart;
    chartContext.activeNodeKind = Workflow::NodeKind::Chart;
    chartContext.editorTarget = Workflow::EditorTarget::Chart;
    chartContext.status = Workflow::EditorContextStatus::Active;
    adapter.Activate(chartContext, workflow.Model().InstanceStore(),
        workflow.Model().Runtime());
    assert(adapter.Load(workflowDraft, workflowError));
    workflowDraft.width = 777;
    assert(adapter.Apply(workflowDraft, workflowError));
    assert(workflow.Model().InstanceStore().FindVisual(*chart)->chart.width == 777);

    chartContext.editorTarget = Workflow::EditorTarget::Style;
    adapter.Activate(chartContext, workflow.Model().InstanceStore(),
        workflow.Model().Runtime());
    assert(adapter.EditorPage() == Workflow::EditorTarget::Style);
    chartContext.editorTarget = Workflow::EditorTarget::Analysis;
    adapter.Activate(chartContext, workflow.Model().InstanceStore(),
        workflow.Model().Runtime());
    assert(adapter.EditorPage() == Workflow::EditorTarget::Analysis);
    chartContext.editorTarget = Workflow::EditorTarget::Animation;
    adapter.Activate(chartContext, workflow.Model().InstanceStore(),
        workflow.Model().Runtime());
    assert(adapter.EditorPage() == Workflow::EditorTarget::Animation);

    const auto matrix = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::MatrixSource, {20.0, 150.0});
    const auto composite = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Composite, {300.0, 150.0});
    assert(matrix && composite);
    chartContext.activeNodeId = matrix;
    chartContext.activeNodeKind = Workflow::NodeKind::Matrix;
    chartContext.editorTarget = Workflow::EditorTarget::Matrix;
    chartContext.status = Workflow::EditorContextStatus::Active;
    adapter.Activate(chartContext, workflow.Model().InstanceStore(),
        workflow.Model().Runtime());
    assert(adapter.EditorPage() == Workflow::EditorTarget::Matrix);
    chartContext.activeNodeId = composite;
    chartContext.activeNodeKind = Workflow::NodeKind::Composite;
    chartContext.editorTarget = Workflow::EditorTarget::Composite;
    adapter.Activate(chartContext, workflow.Model().InstanceStore(),
        workflow.Model().Runtime());
    assert(adapter.EditorPage() == Workflow::EditorTarget::Composite);

    const auto styleNode = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Style, {550.0, 20.0});
    const auto animationNode = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Animation, {800.0, 20.0});
    const auto outputNode = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Output, {1050.0, 20.0});
    assert(styleNode && animationNode && outputNode);
    auto& graphRuntime = workflow.Model().Runtime();
    assert(graphRuntime.AddConnection({Workflow::ConnectionId{"e2e.data.chart"},
        *data, Workflow::PortId{"series.out"}, *chart,
        Workflow::kChartSeriesInputPortId}).IsValid());
    assert(graphRuntime.AddConnection({Workflow::ConnectionId{"e2e.chart.style"},
        *chart, Workflow::kVisualOutputPortId, *styleNode,
        Workflow::kVisualModifierInputPortId}).IsValid());
    assert(graphRuntime.AddConnection({Workflow::ConnectionId{"e2e.style.animation"},
        *styleNode, Workflow::kVisualModifierOutputPortId, *animationNode,
        Workflow::kVisualModifierInputPortId}).IsValid());
    assert(graphRuntime.AddConnection({Workflow::ConnectionId{"e2e.animation.output"},
        *animationNode, Workflow::kVisualModifierOutputPortId, *outputNode,
        Workflow::kOutputVisualInputPortId}).IsValid());
    chartContext.activeNodeId = styleNode;
    chartContext.activeNodeKind = Workflow::NodeKind::Style;
    chartContext.editorTarget = Workflow::EditorTarget::Style;
    adapter.Activate(chartContext, workflow.Model().InstanceStore(), graphRuntime);
    assert(adapter.Load(workflowDraft, workflowError));
    workflowDraft.colorRule.unifiedColor = 0x00112233u;
    assert(adapter.Preview(workflowDraft, workflowError));
    assert(workflow.Model().InstanceStore().FindVisual(*chart)->style.primaryColor !=
        0x00112233u);
    assert(adapter.Apply(workflowDraft, workflowError));
    assert(workflow.Model().InstanceStore().FindVisual(*chart)->style.primaryColor ==
        0x00112233u);
    assert(workflow.Evaluate(*outputNode).IsSuccess());
    WorkflowProjectionController projectionController;
    const auto temporal = Workflow::TemporalEvaluationContext::FromUnit(0.5);
    assert(temporal);
    const auto resolvedOutput = projectionController.Resolve(graphRuntime,
        workflow.Model().InstanceStore(), *outputNode,
        *temporal);
    assert(resolvedOutput.IsResolved());
    const auto* resolvedChart = std::get_if<ResolvedChartOutput>(
        &resolvedOutput.payload);
    assert(resolvedChart && resolvedChart->owner == *chart &&
        resolvedChart->state.colorRule.unifiedColor == 0x00112233u);
    const auto resolvedComposite = projectionController.Resolve(graphRuntime,
        workflow.Model().InstanceStore(), *composite,
        *temporal);
    assert(resolvedComposite.IsResolved() &&
        std::holds_alternative<ResolvedCompositeOutput>(
            resolvedComposite.payload));

    const auto matrixOperation = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::MatrixOperation, {560.0, 150.0});
    const auto transition = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Transition, {820.0, 150.0});
    const auto relationSampling = workflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::RelationSampling, {1080.0, 150.0});
    assert(matrixOperation && transition && relationSampling);
    auto transitionState = *workflow.Model().InstanceStore().FindTransition(
        *transition);
    transitionState.previewProgress = 0.375;
    transitionState.appearance.mode = Workflow::TransitionAppearanceMode::Liquid;
    transitionState.appearance.fluidity = 0.7;
    assert(workflow.Model().InstanceStore().SetTransitionState(
        *transition, transitionState));
    auto relationState = workflow.Model().FindRelationSamplingState(
        *relationSampling);
    assert(relationState);
    relationState->specification.start = -4.0;
    relationState->specification.end = 8.0;
    relationState->specification.sampleCount = 49;

    // Document snapshots contain model-owned stable connection identities.
    // The earlier evaluator assertions intentionally used hand-authored IDs;
    // rebuild those edges through the canvas authority before persistence.
    assert(workflow.Model().Disconnect(Workflow::ConnectionId{"e2e.data.chart"}));
    assert(workflow.Model().Disconnect(Workflow::ConnectionId{"e2e.chart.style"}));
    assert(workflow.Model().Disconnect(Workflow::ConnectionId{"e2e.style.animation"}));
    assert(workflow.Model().Disconnect(Workflow::ConnectionId{"e2e.animation.output"}));
    const auto connect = [&](const Workflow::NodeId& source,
        const Workflow::PortId& sourcePort, const Workflow::NodeId& target,
        const Workflow::PortId& targetPort)
    {
        assert(workflow.Model().BeginConnectionDrag(source, sourcePort));
        assert(workflow.Model().CompleteConnectionDrag(target, targetPort)
            .IsValid());
    };
    connect(*data, Workflow::PortId{"series.out"}, *chart,
        Workflow::kChartSeriesInputPortId);
    connect(*chart, Workflow::kVisualOutputPortId, *styleNode,
        Workflow::kVisualModifierInputPortId);
    connect(*styleNode, Workflow::kVisualModifierOutputPortId, *animationNode,
        Workflow::kVisualModifierInputPortId);
    connect(*animationNode, Workflow::kVisualModifierOutputPortId, *outputNode,
        Workflow::kOutputVisualInputPortId);

    const auto completeSnapshot = CaptureBasicSDocument(session, workflow);
    BasicSProjectRecord completeRecord;
    assert(CapturePersistentProjectRecord(
        completeSnapshot, completeRecord).IsSuccess());
    assert(completeRecord.workflow.instances.dataResources.size() == 1);
    assert(completeRecord.workflow.instances.visuals.size() == 1);
    assert(completeRecord.workflow.instances.matrices.size() == 1);
    assert(completeRecord.workflow.instances.matrixSources.size() == 1);
    assert(completeRecord.workflow.instances.composites.size() == 1);
    assert(completeRecord.workflow.instances.transitions.size() == 1);
    assert(completeRecord.workflow.instances.relationSampling.size() == 1);
    BasicSDocumentSnapshot completeRoundTrip;
    assert(BuildDocumentSnapshot(completeRecord, completeRoundTrip).IsSuccess());
    EditorStateSession restoredSession;
    WorkflowDocumentController restoredWorkflow(
        Workflow::WorkflowId{"replacement"});
    assert(RestoreBasicSDocumentTransactional(completeRoundTrip,
        restoredSession, restoredWorkflow).IsSuccess());
    const auto* restoredTransition = restoredWorkflow.Model().InstanceStore()
        .FindTransition(*transition);
    assert(restoredTransition && restoredTransition->previewProgress == 0.375 &&
        restoredTransition->appearance.mode ==
            Workflow::TransitionAppearanceMode::Liquid);
    const auto restoredRelation = restoredWorkflow.Model()
        .FindRelationSamplingState(*relationSampling);
    assert(restoredRelation &&
        restoredRelation->specification.sampleCount == 49 &&
        restoredRelation->specification.start == -4.0);

    // PR #111-A: one bounded coordinator prepares a detached document value
    // and cannot expose Main/Workflow partial mutations before commit.
    EditorStateSession transactionEditor;
    WorkflowDocumentController transactionWorkflow(
        Workflow::WorkflowId{"document.transaction"});
    const auto transactionNode = transactionWorkflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Data, {10.0, 20.0});
    assert(transactionNode);
    DocumentSession lifecycle;
    LiveDocumentController live(transactionEditor, transactionWorkflow,
        &lifecycle);
    auto* stableModelAddress = &transactionWorkflow.Model();
    const auto baseline = live.Capture();
    assert(live.Revision() == 0 && live.TransientEpoch() == 0 &&
        !lifecycle.IsDirty() && !live.IsTransactionActive());
    assert(live.BeginTransaction("cross-domain edit").Succeeded());
    assert(live.IsTransactionActive() &&
        live.BeginTransaction("nested").status ==
            DocumentTransactionStatus::AlreadyActive);
    assert(live.PrepareTransaction([](BasicSDocumentSnapshot& candidate,
        std::wstring&)
        {
            candidate.singleChart.gridVisible = 0;
            candidate.workflow.nodes.front().label = "Transaction Data";
            return true;
        }).Succeeded());
    assert(transactionEditor.State().gridVisible == baseline.singleChart.gridVisible &&
        transactionWorkflow.CaptureSnapshot().nodes.front().label ==
            baseline.workflow.nodes.front().label);
    const auto epochBeforeCommit = live.TransientEpoch();
    assert(live.CommitTransaction().Succeeded());
    assert(transactionEditor.State().gridVisible == 0 &&
        transactionWorkflow.CaptureSnapshot().nodes.front().label ==
            "Transaction Data" &&
        &transactionWorkflow.Model() == stableModelAddress &&
        live.Revision() == 1 && live.TransientEpoch() == epochBeforeCommit + 1 &&
        lifecycle.IsDirty());

    assert(live.BeginTransaction("cancel").Succeeded());
    assert(live.PrepareTransaction([](BasicSDocumentSnapshot& candidate,
        std::wstring&)
        { candidate.singleChart.gridVisible = 1; return true; }).Succeeded());
    live.CancelTransaction();
    assert(!live.IsTransactionActive() &&
        transactionEditor.State().gridVisible == 0 && live.Revision() == 1);

    assert(live.BeginTransaction("invalid").Succeeded());
    assert(live.PrepareTransaction([](BasicSDocumentSnapshot& candidate,
        std::wstring&)
        { candidate.singleChart.width = 0; return true; }).Succeeded());
    assert(live.CommitTransaction().status ==
        DocumentTransactionStatus::RestoreFailed);
    assert(transactionEditor.State().gridVisible == 0 &&
        transactionEditor.State().width != 0 && live.Revision() == 1);
    live.CancelTransaction();

    assert(live.BeginTransaction("prepare failure").Succeeded());
    assert(live.PrepareTransaction([](BasicSDocumentSnapshot& candidate,
        std::wstring& error)
        {
            candidate.singleChart.gridVisible = 1;
            error = L"rejected";
            return false;
        }).status == DocumentTransactionStatus::PreparationFailed);
    assert(live.CommitTransaction().status ==
        DocumentTransactionStatus::NoChange && live.Revision() == 1);

    const auto localRevision = transactionEditor.Revision();
    auto localCandidate = transactionEditor.State();
    localCandidate.gridVisible = 1;
    assert(transactionEditor.Commit(localCandidate).Applied());
    assert(live.Revision() == 2 && transactionEditor.CanUndo() &&
        transactionEditor.Revision() == localRevision + 1);
    assert(live.Undo() && live.CanRedo());

    auto invalidSnapshot = live.Capture();
    invalidSnapshot.workflow.schemaVersion++;
    const auto beforeFailedRestore = live.Capture();
    assert(live.RestoreSnapshot(invalidSnapshot).status ==
        DocumentTransactionStatus::RestoreFailed);
    assert(live.Revision() == 3 &&
        transactionEditor.State().gridVisible == beforeFailedRestore.singleChart.gridVisible &&
        transactionWorkflow.CaptureSnapshot().nodes.size() ==
            beforeFailedRestore.workflow.nodes.size());

    const auto validRestore = baseline;
    const auto restoreEpoch = live.TransientEpoch();
    assert(live.RestoreSnapshot(validRestore).Succeeded());
    assert(&transactionWorkflow.Model() == stableModelAddress &&
        live.TransientEpoch() == restoreEpoch + 1 &&
        transactionWorkflow.CaptureSnapshot().nodes.front().id ==
            baseline.workflow.nodes.front().id);

    Workflow::WorkflowPresentationHistory localWorkflowHistory(
        transactionWorkflow.Model());
    assert(localWorkflowHistory.Execute("local create", [&]
        {
            return transactionWorkflow.Model().CreateNode(
                Workflow::WorkflowNodeFactoryKind::Chart,
                {200.0, 20.0}).has_value();
        }));
    assert(localWorkflowHistory.CanUndo() && localWorkflowHistory.Undo() &&
        localWorkflowHistory.CanRedo() && localWorkflowHistory.Redo());
    assert(localWorkflowHistory.Undo());
    assert(localWorkflowHistory.Execute("redo branch", [&]
        {
            return transactionWorkflow.Model().CreateNode(
                Workflow::WorkflowNodeFactoryKind::Data,
                {300.0, 20.0}).has_value();
        }) && !localWorkflowHistory.CanRedo());

    // PR #111-B0: Standalone owns one logical order while the two bounded
    // participant histories retain their domain-specific snapshots.
    EditorStateSession orderedEditor;
    WorkflowDocumentController orderedWorkflow(
        Workflow::WorkflowId{"ordered.document"});
    DocumentSession orderedLifecycle;
    LiveDocumentController ordered(orderedEditor, orderedWorkflow,
        &orderedLifecycle);
    auto mainA = orderedEditor.State();
    mainA.gridVisible = 0;
    assert(orderedEditor.Commit(mainA).Applied());                 // A
    std::optional<Workflow::NodeId> nodeB;
    assert(orderedWorkflow.History().Execute("Workflow B", [&]
        {
            nodeB = orderedWorkflow.Model().CreateNode(
                Workflow::WorkflowNodeFactoryKind::Data, {20.0, 30.0});
            return nodeB.has_value();
        }));                                                     // B
    assert(nodeB);
    assert(ordered.BeginTransaction("Cross C").Succeeded());
    assert(ordered.PrepareTransaction([&](BasicSDocumentSnapshot& candidate,
        std::wstring&)
        {
            candidate.singleChart.gridVisible = 1;
            candidate.singleChart.borderThickness = 3;
            candidate.workflow.nodes.front().label = "Cross C";
            return true;
        }).Succeeded());
    assert(ordered.CommitTransaction().Succeeded());             // C
    auto mainD = orderedEditor.State();
    mainD.borderThickness = 5;
    assert(orderedEditor.Commit(mainD).Applied());                // D
    const auto epochBeforeOrderedUndo = ordered.TransientEpoch();
    assert(ordered.Undo() && orderedEditor.State().borderThickness == 3);
    assert(ordered.Undo() && orderedEditor.State().borderThickness != 3 &&
        orderedWorkflow.CaptureSnapshot().nodes.front().label != "Cross C");
    assert(ordered.Undo() &&
        !orderedWorkflow.Model().Runtime().Graph().FindNode(*nodeB));
    assert(ordered.Undo() && orderedEditor.State().gridVisible != 0 &&
        !ordered.CanUndo() && ordered.TransientEpoch() > epochBeforeOrderedUndo);
    assert(ordered.Redo() && orderedEditor.State().gridVisible == 0);
    assert(ordered.Redo() &&
        orderedWorkflow.Model().Runtime().Graph().FindNode(*nodeB));
    assert(ordered.Redo() &&
        orderedWorkflow.CaptureSnapshot().nodes.front().label == "Cross C");
    assert(ordered.Redo() && orderedEditor.State().borderThickness == 5 &&
        !ordered.CanRedo());

    ordered.MarkSavepoint();
    assert(!orderedLifecycle.IsDirty());
    assert(ordered.Undo() && orderedLifecycle.IsDirty());
    assert(ordered.Redo() && !orderedLifecycle.IsDirty());
    assert(ordered.Undo());
    auto branched = orderedEditor.State();
    branched.borderThickness = 7;
    assert(orderedEditor.Commit(branched).Applied() &&
        !ordered.CanRedo() && orderedLifecycle.IsDirty());

    const auto orderedAddress = &orderedWorkflow.Model();
    const auto reopened = ordered.Capture();
    assert(ordered.RestoreSnapshot(reopened).Succeeded() &&
        &orderedWorkflow.Model() == orderedAddress &&
        !ordered.CanUndo() && !ordered.CanRedo() &&
        !orderedLifecycle.IsDirty());

    // Legacy hosted editors which apply directly to the canonical store can
    // adopt the history-owned pre-operation snapshot without a shadow model.
    const auto observedNode = orderedWorkflow.Model().CreateNode(
        Workflow::WorkflowNodeFactoryKind::Data, {90.0, 40.0});
    assert(observedNode && orderedWorkflow.History().RecordObservedMutation(
        "Observed hosted edit") && ordered.CanUndo());
    assert(ordered.Undo() &&
        !orderedWorkflow.Model().Runtime().Graph().FindNode(*observedNode));
    assert(ordered.Redo() &&
        orderedWorkflow.Model().Runtime().Graph().FindNode(*observedNode));

    // Registry/bindings participate in the same B0 checkpoint; they are not
    // a side commit hidden behind the UI transaction.
    EditorStateSession registryEditor;
    WorkflowDocumentController registryWorkflow(
        Workflow::WorkflowId{"registry.transaction"});
    LiveDocumentController registryLive(registryEditor,registryWorkflow);
    assert(registryLive.BeginTransaction("registry transaction").Succeeded());
    assert(registryLive.PrepareTransaction([&](BasicSDocumentSnapshot& candidate,
        std::wstring&)
        {
            DatasetId id{"dataset.transaction"};
            if(!candidate.datasets.Create({id,L"Transaction Dataset",1,
                    directDataset,{}}).Succeeded())return false;
            candidate.datasetBindings.mainChart=id;
            candidate.datasetBindings.mainAnalysis=id;
            candidate.datasetBindings.statisticalInference=id;
            candidate.singleChartDataset=EditorStateSession::DatasetChartState{
                directDataset,directMapping};
            return true;
        }).Succeeded());
    assert(registryLive.CommitTransaction().Succeeded());
    const DatasetId transactionDatasetId{"dataset.transaction"};
    assert(registryEditor.Datasets().Resolve(transactionDatasetId));
    assert(registryLive.Undo()&&!registryEditor.Datasets().Resolve(
        transactionDatasetId));
    assert(registryLive.Redo()&&registryEditor.Datasets().Resolve(
        transactionDatasetId));
    // The chart snapshot in a draft can be stale. Publish the normalized
    // Registry projection, with a new live history identity, exactly once.
    auto revised=directDataset;
    revised.rows[0].cells[1]=DataModel::DatasetCell::Finite(92);
    const auto priorHistory=registryEditor.HistoryState();
    assert(registryLive.BeginTransaction("update source").Succeeded());
    assert(registryLive.PrepareTransaction([&](BasicSDocumentSnapshot& candidate,
        std::wstring&){
            auto snapshot=candidate.datasets.Capture(transactionDatasetId);
            return snapshot && candidate.datasets.Replace(*snapshot,revised).Succeeded();
        }).Succeeded());
    assert(registryLive.CommitTransaction().Succeeded());
    assert(registryEditor.HistoryState()!=priorHistory);
    assert(registryEditor.DatasetChart()->dataset==revised);
    assert(registryLive.Undo() && registryEditor.DatasetChart()->dataset==directDataset);
    assert(registryLive.Redo() && registryEditor.DatasetChart()->dataset==revised);
    std::cout << "Application services tests passed\n";
    return 0;
}
