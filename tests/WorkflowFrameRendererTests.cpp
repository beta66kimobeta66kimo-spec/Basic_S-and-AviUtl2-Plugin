#include "Application/EditorApplicationServices.h"
#include "EditorStateChartBuilder.h"
#include "Chart.h"
#include "Standalone/WorkflowFrameRenderer.h"
#include "Workflow/CompositeWorkflowNode.h"
#include "Workflow/DataWorkflowNode.h"
#include "Workflow/OutputWorkflowNode.h"
#include "Workflow/TransitionWorkflowNode.h"
#include "Workflow/FunctionWorkflowNode.h"

#include <algorithm>
#include <cstdlib>
#include <array>
#include <chrono>
#include <iostream>

namespace {
void Require(bool condition, const char* expression, int line) {
    if (condition) return;
    std::cerr << "FAILED line " << line << ": " << expression << '\n';
    std::exit(1);
}
#define REQUIRE(value) Require(static_cast<bool>(value), #value, __LINE__)

bool Connect(Workflow::WorkflowCanvasModel& model,
    const Workflow::NodeId& source, const Workflow::PortId& sourcePort,
    const Workflow::NodeId& target, const Workflow::PortId& targetPort) {
    return model.BeginConnectionDrag(source, sourcePort) &&
        model.CompleteConnectionDrag(target, targetPort).IsValid();
}
}

int main() {
    Application::WorkflowDocumentController document(
        Workflow::WorkflowId{"workflow.frame.test"});
    auto& model = document.Model();
    const auto data = model.CreateNode(Workflow::WorkflowNodeFactoryKind::Data,
        {0, 0});
    const auto chart = model.CreateNode(Workflow::WorkflowNodeFactoryKind::Chart,
        {200, 0});
    const auto chartLayer = model.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Chart, {200, 160});
    const auto chartLayerThree = model.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Chart, {200, 320});
    const auto composite = model.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Composite, {400, 0});
    const auto output = model.CreateNode(Workflow::WorkflowNodeFactoryKind::Output,
        {600, 0});
    REQUIRE(data && chart && chartLayer && chartLayerThree && composite && output);
    REQUIRE(Connect(model, *data, Workflow::PortId{"series.out"}, *chart,
        Workflow::kChartSeriesInputPortId));
    REQUIRE(Connect(model, *chart, Workflow::kVisualOutputPortId, *composite,
        Workflow::kCompositeVisualInputPortId));
    REQUIRE(Connect(model, *data, Workflow::PortId{"series.out"}, *chartLayer,
        Workflow::kChartSeriesInputPortId));
    REQUIRE(Connect(model, *chartLayer, Workflow::kVisualOutputPortId, *composite,
        Workflow::kCompositeVisualInputPortId));
    REQUIRE(Connect(model, *data, Workflow::PortId{"series.out"}, *chartLayerThree,
        Workflow::kChartSeriesInputPortId));
    REQUIRE(Connect(model, *chartLayerThree, Workflow::kVisualOutputPortId,
        *composite, Workflow::kCompositeVisualInputPortId));
    REQUIRE(Connect(model, *composite, Workflow::kCompositeVisualOutputPortId,
        *output, Workflow::kOutputVisualInputPortId));
    auto* firstVisual = model.InstanceStore().FindVisual(*chart);
    auto* secondVisual = model.InstanceStore().FindVisual(*chartLayer);
    auto* thirdVisual = model.InstanceStore().FindVisual(*chartLayerThree);
    REQUIRE(firstVisual && secondVisual && thirdVisual);
    firstVisual->style.colorMode = ColorRules::ColorMode::Unified;
    secondVisual->style.colorMode = ColorRules::ColorMode::Unified;
    thirdVisual->style.colorMode = ColorRules::ColorMode::Unified;
    firstVisual->style.primaryColor = 0x00FF0000u;
    secondVisual->style.primaryColor = 0x0000FF00u;
    thirdVisual->style.primaryColor = 0x000000FFu;
    auto* compositeState = model.InstanceStore().FindComposite(*composite);
    REQUIRE(compositeState && compositeState->elements.size() == 3);
    for (const auto& element : compositeState->elements)
    {
        REQUIRE(model.InstanceStore().SetCompositeElementRect(*composite,
            element.connectionId, 0, 0, 600, 400));
        REQUIRE(model.InstanceStore().SetCompositeElementBackgroundOpacity(
            *composite, element.connectionId, 0.0));
    }
    REQUIRE(document.Evaluate(*output).IsSuccess());

    const auto time = Workflow::TemporalEvaluationContext::FromUnit(.5);
    REQUIRE(time);
    const auto first = Standalone::RenderWorkflowFrame(model.Runtime(),
        model.InstanceStore(), *output, *time, 320, 200);
    REQUIRE(first.IsRendered());
    // Output pass-through resolves directly to Composite; the frame evaluator
    // visits that resolved root plus its Chart child.
    REQUIRE(first.evaluatedNodes >= 4);
    REQUIRE(first.surface.Width() == 320 && first.surface.Height() == 200);
    REQUIRE(first.intermediateBytes > 0);
    REQUIRE(first.surface.Pixel(0, 0).alpha == 0);
    const auto originalPixels = first.surface.FlattenRgb({0, 0, 0, 255});
    const auto firstConnection = compositeState->elements.front().connectionId;
    REQUIRE(model.InstanceStore().SetCompositeElementVisibleLayerIndex(
        *composite, firstConnection, 0));
    const auto reordered = Standalone::RenderWorkflowFrame(model.Runtime(),
        model.InstanceStore(), *output, *time, 320, 200);
    REQUIRE(reordered.IsRendered());
    REQUIRE(originalPixels != reordered.surface.FlattenRgb({0, 0, 0, 255}));
    const auto second = Standalone::RenderWorkflowFrame(model.Runtime(),
        model.InstanceStore(), *output, *time, 320, 200);
    REQUIRE(second.IsRendered());
    REQUIRE(reordered.surface.FlattenRgb({0, 0, 0, 255}) ==
        second.surface.FlattenRgb({0, 0, 0, 255}));

    const auto invalid = Standalone::RenderWorkflowFrame(model.Runtime(),
        model.InstanceStore(), *output, *time, 0, 200);
    REQUIRE(!invalid.IsRendered());

    // Canonical Dataset multi-series output uses the same explicit-time
    // renderer for Bar, Line and Scatter without flattening EditorState data.
    Application::WorkflowDocumentController datasetDocument(
        Workflow::WorkflowId{"workflow.multiseries.frame.test"});
    auto& datasetModel = datasetDocument.Model();
    DataModel::TypedDataset multiDataset;
    multiDataset.sourceId = "frame.multi";
    multiDataset.columns = {
        {"x", "Time", DataModel::DatasetColumnRole::IndependentVariable,
            DataModel::DatasetValueType::Numeric, std::string{"s"}},
        {"a", "Actual", DataModel::DatasetColumnRole::DependentVariable,
            DataModel::DatasetValueType::Numeric, std::string{"m"}},
        {"b", "Forecast", DataModel::DatasetColumnRole::Value,
            DataModel::DatasetValueType::Numeric, std::string{"m"}}};
    multiDataset.rows = {
        {1, {DataModel::DatasetCell::Finite(0),
            DataModel::DatasetCell::Finite(1), DataModel::DatasetCell::Finite(3)}},
        {2, {DataModel::DatasetCell::Finite(1),
            DataModel::DatasetCell::Finite(2), DataModel::DatasetCell::Finite(4)}}};
    const auto multiData = datasetModel.CreateDatasetNode(
        multiDataset, {0, 0});
    const auto multiChart = datasetModel.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Chart, {220, 0});
    REQUIRE(multiData && multiChart && Connect(datasetModel, *multiData,
        Workflow::kDataDatasetOutputPortId, *multiChart,
        Workflow::kChartDatasetInputPortId));
    DataModel::DatasetChartMapping multiMapping;
    multiMapping.mode = DataModel::DatasetChartMappingMode::Explicit;
    multiMapping.xColumnId = "x";
    multiMapping.yColumnId = "a";
    multiMapping.additionalValueColumnIds = {"b"};
    REQUIRE(datasetModel.InstanceStore().SetDatasetChartMapping(
        *multiChart, multiMapping) == Workflow::InstanceStateError::None);
    auto* multiVisual = datasetModel.InstanceStore().FindVisual(*multiChart);
    REQUIRE(multiVisual);
    EditorState multiState;
    multiState.data.clear();
    multiState.xAxisTitleEnabled = 1;
    multiState.yAxisTitleEnabled = 1;
    multiState.animationEnabled = 1;
    multiState.animationMode = 5;
    multiState.animationProgress = 50;
    multiVisual->editorSnapshot = multiState;
    for (const ChartType type : {ChartType::Bar, ChartType::Line,
            ChartType::Scatter})
    {
        multiVisual->chart.chartType = type;
        auto state = std::any_cast<EditorState>(multiVisual->editorSnapshot);
        state.chartType = static_cast<int>(type);
        multiVisual->editorSnapshot = state;
        REQUIRE(datasetModel.Runtime().Execute().IsSuccess());
        Application::WorkflowProjectionController datasetResolver;
        const auto resolved = datasetResolver.Resolve(datasetModel.Runtime(),
            datasetModel.InstanceStore(), *multiChart, *time);
        const auto* resolvedChart =
            std::get_if<Application::ResolvedChartOutput>(&resolved.payload);
        REQUIRE(resolvedChart && resolvedChart->datasetPresentation &&
            resolvedChart->datasetPresentation->series.size() == 2);
        EditorState directState = resolvedChart->state;
        REQUIRE(Application::ApplyWorkflowPreviewTime(directState, *time));
        const auto directBuild = BuildEditorStateChart(directState, 320, 200,
            nullptr, nullptr, &*resolvedChart->datasetPresentation);
        REQUIRE(directBuild.IsReady());
        const auto frame = Standalone::RenderWorkflowFrame(
            datasetModel.Runtime(), datasetModel.InstanceStore(), *multiChart,
            *time, 320, 200);
        REQUIRE(frame.IsRendered());
        const auto pixels = frame.surface.FlattenRgb({0, 0, 0, 255});
        REQUIRE(std::any_of(pixels.begin(), pixels.end(),
            [](std::uint32_t pixel) { return pixel != 0; }));
        const auto earlyTime = Workflow::TemporalEvaluationContext::FromUnit(.2);
        const auto lateTime = Workflow::TemporalEvaluationContext::FromUnit(.8);
        REQUIRE(earlyTime && lateTime);
        const auto earlyFrame = Standalone::RenderWorkflowFrame(
            datasetModel.Runtime(), datasetModel.InstanceStore(), *multiChart,
            *earlyTime, 320, 200);
        const auto lateFrame = Standalone::RenderWorkflowFrame(
            datasetModel.Runtime(), datasetModel.InstanceStore(), *multiChart,
            *lateTime, 320, 200);
        REQUIRE(earlyFrame.IsRendered() && lateFrame.IsRendered());
        REQUIRE(earlyFrame.surface.FlattenRgb({0, 0, 0, 255}) !=
            lateFrame.surface.FlattenRgb({0, 0, 0, 255}));
    }
    // Directional Sweep is applied at the shared RGBA surface boundary so
    // Workflow preview and explicit-time export honor the same arbitrary
    // angle without mutating the canonical chart snapshot.
    {
        auto state = std::any_cast<EditorState>(multiVisual->editorSnapshot);
        state.chartType = static_cast<int>(ChartType::Bar);
        state.animationMode = 4;
        state.animationMaskAngle = 0.0;
        multiVisual->chart.chartType = ChartType::Bar;
        multiVisual->editorSnapshot = state;
        REQUIRE(datasetModel.Runtime().Execute().IsSuccess());
        const auto zeroTime = Workflow::TemporalEvaluationContext::FromUnit(0.0);
        const auto fullTime = Workflow::TemporalEvaluationContext::FromUnit(1.0);
        REQUIRE(zeroTime && fullTime);
        const auto staticOnly = Standalone::RenderWorkflowFrame(
            datasetModel.Runtime(), datasetModel.InstanceStore(), *multiChart,
            *zeroTime, 320, 200);
        const auto fullyRevealed = Standalone::RenderWorkflowFrame(
            datasetModel.Runtime(), datasetModel.InstanceStore(), *multiChart,
            *fullTime, 320, 200);
        REQUIRE(staticOnly.IsRendered() && fullyRevealed.IsRendered());
        REQUIRE(staticOnly.surface.FlattenRgb({0, 0, 0, 255}) !=
            fullyRevealed.surface.FlattenRgb({0, 0, 0, 255}));
        const auto staticPixels = staticOnly.surface.FlattenRgb({0, 0, 0, 255});
        REQUIRE(std::any_of(staticPixels.begin(), staticPixels.end(),
            [](std::uint32_t pixel) { return pixel != 0; }));
        const auto horizontal = Standalone::RenderWorkflowFrame(
            datasetModel.Runtime(), datasetModel.InstanceStore(), *multiChart,
            *time, 320, 200);
        state.animationMaskAngle = 90.0;
        multiVisual->editorSnapshot = state;
        REQUIRE(datasetModel.Runtime().Execute().IsSuccess());
        const auto vertical = Standalone::RenderWorkflowFrame(
            datasetModel.Runtime(), datasetModel.InstanceStore(), *multiChart,
            *time, 320, 200);
        REQUIRE(horizontal.IsRendered() && vertical.IsRendered());
        REQUIRE(horizontal.surface.FlattenRgb({0, 0, 0, 255}) !=
            vertical.surface.FlattenRgb({0, 0, 0, 255}));
        state.animationMode = 5;
        state.animationMaskAngle = 0.0;
        multiVisual->editorSnapshot = state;
    }
    const auto datasetBeforeTemporalFrames = multiDataset;
    multiVisual->chart.chartType = ChartType::Bar;
    {
        auto state = std::any_cast<EditorState>(multiVisual->editorSnapshot);
        state.chartType = static_cast<int>(ChartType::Bar);
        multiVisual->editorSnapshot = state;
    }
    multiMapping.barLayoutMode = DataModel::DatasetBarLayoutMode::Grouped;
    REQUIRE(datasetModel.InstanceStore().SetDatasetChartMapping(
        *multiChart, multiMapping) == Workflow::InstanceStateError::None);
    REQUIRE(datasetModel.Runtime().Execute().IsSuccess());
    const auto groupedFrame = Standalone::RenderWorkflowFrame(
        datasetModel.Runtime(), datasetModel.InstanceStore(), *multiChart,
        *time, 320, 200);
    REQUIRE(groupedFrame.IsRendered());
    multiMapping.barLayoutMode = DataModel::DatasetBarLayoutMode::Stacked;
    REQUIRE(datasetModel.InstanceStore().SetDatasetChartMapping(
        *multiChart, multiMapping) == Workflow::InstanceStateError::None);
    REQUIRE(datasetModel.Runtime().Execute().IsSuccess());
    const auto stackedFrame = Standalone::RenderWorkflowFrame(
        datasetModel.Runtime(), datasetModel.InstanceStore(), *multiChart,
        *time, 320, 200);
    REQUIRE(stackedFrame.IsRendered());
    REQUIRE(groupedFrame.surface.FlattenRgb({0, 0, 0, 255}) !=
        stackedFrame.surface.FlattenRgb({0, 0, 0, 255}));
    const auto stackedAgain = Standalone::RenderWorkflowFrame(
        datasetModel.Runtime(), datasetModel.InstanceStore(), *multiChart,
        *time, 320, 200);
    REQUIRE(stackedAgain.IsRendered());
    REQUIRE(stackedFrame.surface.FlattenRgb({0, 0, 0, 255}) ==
        stackedAgain.surface.FlattenRgb({0, 0, 0, 255}));

    multiMapping.xColumnId.clear();
    multiMapping.additionalValueColumnIds.clear();
    multiMapping.barLayoutMode = DataModel::DatasetBarLayoutMode::Grouped;
    multiMapping.histogramMode = DataModel::DatasetHistogramMode::Density;
    multiMapping.histogramBinCount = 2;
    REQUIRE(datasetModel.InstanceStore().SetDatasetChartMapping(
        *multiChart, multiMapping) == Workflow::InstanceStateError::None);
    REQUIRE(datasetModel.Runtime().Execute().IsSuccess());
    const auto histogramFrame = Standalone::RenderWorkflowFrame(
        datasetModel.Runtime(), datasetModel.InstanceStore(), *multiChart,
        *time, 320, 200);
    REQUIRE(histogramFrame.IsRendered());
    const auto histogramPixels = histogramFrame.surface.FlattenRgb(
        {0, 0, 0, 255});
    REQUIRE(std::any_of(histogramPixels.begin(), histogramPixels.end(),
        [](std::uint32_t pixel) { return pixel != 0; }));
    const auto* canonicalDataset = datasetModel.InstanceStore().FindDataForNode(
        *multiData);
    REQUIRE(canonicalDataset && canonicalDataset->dataset &&
        *canonicalDataset->dataset == datasetBeforeTemporalFrames);

    Application::WorkflowDocumentController transitionDocument(
        Workflow::WorkflowId{"workflow.generated.frame.test"});
    auto& transitionModel = transitionDocument.Model();
    const auto sourceData = transitionModel.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Data, {0, 0});
    const auto firstChart = transitionModel.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Chart, {180, 0});
    const auto secondChart = transitionModel.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Chart, {180, 160});
    const auto transition = transitionModel.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Transition, {380, 80});
    const auto generatedOutput = transitionModel.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Output, {600, 80});
    REQUIRE(sourceData && firstChart && secondChart && transition && generatedOutput);
    REQUIRE(Connect(transitionModel, *sourceData, Workflow::PortId{"series.out"},
        *firstChart, Workflow::kChartSeriesInputPortId));
    REQUIRE(Connect(transitionModel, *sourceData, Workflow::PortId{"series.out"},
        *secondChart, Workflow::kChartSeriesInputPortId));
    REQUIRE(Connect(transitionModel, *firstChart, Workflow::kVisualOutputPortId,
        *transition, Workflow::kTransitionInputAPortId));
    REQUIRE(Connect(transitionModel, *secondChart, Workflow::kVisualOutputPortId,
        *transition, Workflow::kTransitionInputBPortId));
    REQUIRE(Connect(transitionModel, *transition,
        Workflow::kTransitionVisualOutputPortId, *generatedOutput,
        Workflow::kOutputVisualInputPortId));
    auto transitionState = *transitionModel.InstanceStore().FindTransition(*transition);
    transitionState.mode = Workflow::TransitionMode::ChartTransition;
    REQUIRE(transitionModel.InstanceStore().SetTransitionState(
        *transition, transitionState));
    transitionModel.InstanceStore().FindVisual(*firstChart)->style.primaryColor =
        0x00FF0000u;
    transitionModel.InstanceStore().FindVisual(*secondChart)->style.primaryColor =
        0x000000FFu;
    transitionModel.InstanceStore().FindVisual(*secondChart)->chart.chartType =
        ChartType::Polar;
    REQUIRE(transitionDocument.Evaluate(*generatedOutput).IsSuccess());
    const auto quarter = Workflow::TemporalEvaluationContext::FromUnit(.25);
    const auto threeQuarter = Workflow::TemporalEvaluationContext::FromUnit(.75);
    REQUIRE(quarter && threeQuarter);
    const auto generatedFirst = Standalone::RenderWorkflowFrame(
        transitionModel.Runtime(), transitionModel.InstanceStore(),
        *generatedOutput, *quarter, 240, 160);
    const auto generatedSecond = Standalone::RenderWorkflowFrame(
        transitionModel.Runtime(), transitionModel.InstanceStore(),
        *generatedOutput, *threeQuarter, 240, 160);
    REQUIRE(generatedFirst.IsRendered() && generatedSecond.IsRendered());
    REQUIRE(generatedFirst.surface.FlattenRgb({0, 0, 0, 255}) !=
        generatedSecond.surface.FlattenRgb({0, 0, 0, 255}));

    // The hosted Transition editor uses the same renderer with a transient
    // candidate store.  Exercise endpoint/seek frames and prove that preview
    // evaluation never authors the canonical Transition state.
    const auto canonicalBeforePreview =
        *transitionModel.InstanceStore().FindTransition(*transition);
    auto previewCandidate = canonicalBeforePreview;
    previewCandidate.easing = Animation::AnimationCurve::EaseIn;
    std::array<std::vector<std::uint32_t>, 5> previewPixels;
    const std::array<double, 5> previewTimes{0.0, .25, .5, .75, 1.0};
    for (std::size_t index = 0; index < previewTimes.size(); ++index) {
        const auto previewTime = Workflow::TemporalEvaluationContext::FromUnit(
            previewTimes[index]);
        REQUIRE(previewTime);
        const auto preview = Standalone::RenderWorkflowTransitionPreviewFrame(
            transitionModel.Runtime(), transitionModel.InstanceStore(),
            *transition, previewCandidate, *previewTime, 240, 160);
        REQUIRE(preview.IsRendered());
        previewPixels[index] = preview.surface.FlattenRgb({16, 24, 32, 255});
        REQUIRE(std::any_of(previewPixels[index].begin(),
            previewPixels[index].end(), [](std::uint32_t pixel) {
                return pixel != 0x00101820u;
            }));
    }
    REQUIRE(previewPixels[1] != previewPixels[2]);
    REQUIRE(previewPixels[2] != previewPixels[3]);
    Workflow::WorkflowInstanceStore expectedPreviewStore =
        transitionModel.InstanceStore();
    REQUIRE(expectedPreviewStore.SetTransitionState(
        *transition, previewCandidate));
    const auto expectedTime = Workflow::TemporalEvaluationContext::FromUnit(.5);
    REQUIRE(expectedTime);
    const auto expectedMiddle = Standalone::RenderWorkflowFrame(
        transitionModel.Runtime(), expectedPreviewStore, *transition,
        *expectedTime, 240, 160);
    REQUIRE(expectedMiddle.IsRendered());
    REQUIRE(expectedMiddle.surface.FlattenRgb({16, 24, 32, 255}) ==
        previewPixels[2]);
    const auto* canonicalAfterPreview =
        transitionModel.InstanceStore().FindTransition(*transition);
    REQUIRE(canonicalAfterPreview);
    REQUIRE(canonicalAfterPreview->easing == canonicalBeforePreview.easing);
    REQUIRE(canonicalAfterPreview->previewProgress ==
        canonicalBeforePreview.previewProgress);

    const auto middle = Workflow::TemporalEvaluationContext::FromUnit(.5);
    REQUIRE(middle);
    const auto canonicalMiddle = Standalone::RenderWorkflowFrame(
        transitionModel.Runtime(), transitionModel.InstanceStore(),
        *transition, *middle, 240, 160);
    REQUIRE(canonicalMiddle.IsRendered());
    REQUIRE(canonicalMiddle.surface.FlattenRgb({16, 24, 32, 255}) !=
        previewPixels[2]);

    const auto disconnected = transitionModel.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Transition, {380, 260});
    REQUIRE(disconnected);
    const auto disconnectedState =
        *transitionModel.InstanceStore().FindTransition(*disconnected);
    const auto unavailable = Standalone::RenderWorkflowTransitionPreviewFrame(
        transitionModel.Runtime(), transitionModel.InstanceStore(),
        *disconnected, disconnectedState, *middle, 240, 160);
    REQUIRE(!unavailable.IsRendered());

    const auto benchmarkHostedTransition = [&](int width, int height) {
        struct Samples {
            std::vector<double> copy, resolution, geometry, evaluation,
                rasterization, flatten, total, renderAndFlatten;
        } samples;
        std::vector<std::uint32_t> reusablePixels;
        std::size_t bufferAllocations = 0;
        constexpr int iterations = 40;
        for (int index = 0; index < iterations; ++index) {
            const auto time = Workflow::TemporalEvaluationContext::FromUnit(
                static_cast<double>(index % 21) / 20.0);
            REQUIRE(time);
            Standalone::WorkflowTransitionPreviewTiming timing;
            const auto frame = Standalone::RenderWorkflowTransitionPreviewFrame(
                transitionModel.Runtime(), transitionModel.InstanceStore(),
                *transition, previewCandidate, *time, width, height, &timing);
            REQUIRE(frame.IsRendered());
            const auto* previousStorage = reusablePixels.data();
            reusablePixels.resize(static_cast<std::size_t>(width) *
                static_cast<std::size_t>(height));
            if (reusablePixels.data() != previousStorage)
                ++bufferAllocations;
            const auto flattenStart = std::chrono::steady_clock::now();
            REQUIRE(frame.surface.FlattenRgbInto({16, 24, 32, 255},
                reusablePixels));
            const double flattenMilliseconds =
                std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() - flattenStart).count();
            samples.copy.push_back(timing.storeCopyMilliseconds);
            samples.resolution.push_back(timing.inputResolutionMilliseconds);
            samples.geometry.push_back(timing.geometryGenerationMilliseconds);
            samples.evaluation.push_back(timing.transitionEvaluationMilliseconds);
            samples.rasterization.push_back(timing.rasterizationMilliseconds);
            samples.flatten.push_back(flattenMilliseconds);
            samples.total.push_back(timing.totalRenderMilliseconds);
            samples.renderAndFlatten.push_back(
                timing.totalRenderMilliseconds + flattenMilliseconds);
        }
        const auto summarize = [](std::vector<double> values) {
            std::sort(values.begin(), values.end());
            double total = 0.0;
            for (const double value : values) total += value;
            const std::size_t p95 = (values.size() * 95 + 99) / 100;
            return std::array<double, 3>{total / values.size(),
                values[(std::max)(std::size_t{1}, p95) - 1], values.back()};
        };
        std::cout << "HOSTED_TRANSITION_BENCH size=" << width << 'x' << height;
        for (const auto& [name, values] : std::array{
            std::pair{"copy", &samples.copy},
            std::pair{"resolution", &samples.resolution},
            std::pair{"geometry", &samples.geometry},
            std::pair{"evaluation", &samples.evaluation},
            std::pair{"raster", &samples.rasterization},
            std::pair{"flatten", &samples.flatten},
            std::pair{"total", &samples.total},
            std::pair{"render_flatten", &samples.renderAndFlatten}}) {
            const auto statistics = summarize(*values);
            std::cout << ' ' << name << "_avg=" << statistics[0]
                << ' ' << name << "_p95=" << statistics[1]
                << ' ' << name << "_max=" << statistics[2];
        }
        std::cout << " buffer_allocations=" << bufferAllocations << '\n';
    };
    benchmarkHostedTransition(480, 300);
    benchmarkHostedTransition(478, 460);
    benchmarkHostedTransition(960, 600);

    Application::WorkflowDocumentController functionDocument(
        Workflow::WorkflowId{"workflow.function.presentation.test"});
    auto& functionModel = functionDocument.Model();
    const auto functionA = functionModel.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Function, {0, 0});
    const auto functionB = functionModel.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Function, {0, 160});
    const auto functionTransition = functionModel.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Transition, {300, 80});
    const auto functionOutput = functionModel.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Output, {520, 80});
    REQUIRE(functionA && functionB && functionTransition && functionOutput);
    REQUIRE(Connect(functionModel, *functionA,
        Workflow::kFunctionVisualOutputPortId, *functionTransition,
        Workflow::kTransitionInputAPortId));
    REQUIRE(Connect(functionModel, *functionB,
        Workflow::kFunctionVisualOutputPortId, *functionTransition,
        Workflow::kTransitionInputBPortId));
    REQUIRE(Connect(functionModel, *functionTransition,
        Workflow::kTransitionVisualOutputPortId, *functionOutput,
        Workflow::kOutputVisualInputPortId));
    EditorState functionState;
    functionState.chartType = 1;
    functionState.functionEnabled = 1;
    functionState.functionExpression = L"x^2";
    functionState.functionXMin = -2.0;
    functionState.functionXMax = 2.0;
    functionState.data = {{-1.0f, 0x003769B9u, 100},
        {1.0f, 0x003769B9u, 100}};
    auto* functionVisualA = functionModel.InstanceStore().FindVisual(*functionA);
    auto* functionVisualB = functionModel.InstanceStore().FindVisual(*functionB);
    REQUIRE(functionVisualA && functionVisualB);
    functionVisualA->editorSnapshot = functionState;
    functionState.functionExpression = L"2*x";
    functionVisualB->editorSnapshot = functionState;
    auto functionTransitionState =
        *functionModel.InstanceStore().FindTransition(*functionTransition);
    functionTransitionState.mode = Workflow::TransitionMode::TangentMotion;
    functionTransitionState.pointStart = -2.0;
    functionTransitionState.pointEnd = 2.0;
    REQUIRE(functionModel.InstanceStore().SetTransitionState(
        *functionTransition, functionTransitionState));
    REQUIRE(functionDocument.Evaluate(*functionOutput).IsSuccess());
    const auto tangentQuarter = Standalone::RenderWorkflowFrame(
        functionModel.Runtime(), functionModel.InstanceStore(),
        *functionOutput, *quarter, 320, 220);
    const auto tangentThreeQuarter = Standalone::RenderWorkflowFrame(
        functionModel.Runtime(), functionModel.InstanceStore(),
        *functionOutput, *threeQuarter, 320, 220);
    REQUIRE(tangentQuarter.IsRendered() && tangentThreeQuarter.IsRendered());
    REQUIRE(tangentQuarter.surface.FlattenRgb({0, 0, 0, 255}) !=
        tangentThreeQuarter.surface.FlattenRgb({0, 0, 0, 255}));

    functionTransitionState.mode = Workflow::TransitionMode::Synchronized;
    REQUIRE(functionModel.InstanceStore().SetTransitionState(
        *functionTransition, functionTransitionState));
    const auto synchronizedFrame = Standalone::RenderWorkflowFrame(
        functionModel.Runtime(), functionModel.InstanceStore(),
        *functionOutput, *threeQuarter, 320, 220);
    REQUIRE(synchronizedFrame.IsRendered());
    REQUIRE(synchronizedFrame.surface.FlattenRgb({0, 0, 0, 255}) !=
        tangentThreeQuarter.surface.FlattenRgb({0, 0, 0, 255}));

    functionTransitionState.mode = Workflow::TransitionMode::IntegralAnimation;
    functionTransitionState.integralUpperStart = -1.0;
    functionTransitionState.integralUpperEnd = 2.0;
    REQUIRE(functionModel.InstanceStore().SetTransitionState(
        *functionTransition, functionTransitionState));
    const auto integralQuarter = Standalone::RenderWorkflowFrame(
        functionModel.Runtime(), functionModel.InstanceStore(),
        *functionOutput, *quarter, 320, 220);
    const auto integralThreeQuarter = Standalone::RenderWorkflowFrame(
        functionModel.Runtime(), functionModel.InstanceStore(),
        *functionOutput, *threeQuarter, 320, 220);
    REQUIRE(integralQuarter.IsRendered() && integralThreeQuarter.IsRendered());
    REQUIRE(integralQuarter.surface.FlattenRgb({0, 0, 0, 255}) !=
        integralThreeQuarter.surface.FlattenRgb({0, 0, 0, 255}));

    // Composite consumes the same generated frame at the same explicit time.
    const auto mixedComposite = functionModel.CreateNode(
        Workflow::WorkflowNodeFactoryKind::Composite, {700, 80});
    REQUIRE(mixedComposite);
    std::optional<Workflow::ConnectionId> priorOutputConnection;
    for (const auto& [id, connection] :
        functionModel.Runtime().Graph().Connections())
        if (connection.targetNodeId == *functionOutput)
            priorOutputConnection = id;
    REQUIRE(priorOutputConnection &&
        functionModel.Disconnect(*priorOutputConnection));
    REQUIRE(Connect(functionModel, *functionTransition,
        Workflow::kTransitionVisualOutputPortId, *mixedComposite,
        Workflow::kCompositeVisualInputPortId));
    REQUIRE(Connect(functionModel, *functionA,
        Workflow::kFunctionVisualOutputPortId, *mixedComposite,
        Workflow::kCompositeVisualInputPortId));
    REQUIRE(Connect(functionModel, *mixedComposite,
        Workflow::kCompositeVisualOutputPortId, *functionOutput,
        Workflow::kOutputVisualInputPortId));
    REQUIRE(functionDocument.Evaluate(*functionOutput).IsSuccess());
    const auto mixedFrame = Standalone::RenderWorkflowFrame(
        functionModel.Runtime(), functionModel.InstanceStore(), *functionOutput,
        *threeQuarter, 320, 220);
    REQUIRE(mixedFrame.IsRendered());
    REQUIRE(mixedFrame.evaluatedNodes >= 3);

    // Gate E reports bounded wall-clock measurements from real shared frame
    // evaluation. These are diagnostics, never pass/fail thresholds.
    const auto measure = [](const char* name,
        const Workflow::WorkflowCanvasModel& model,
        const Workflow::NodeId& node,
        Workflow::TemporalEvaluationContext time)
    {
        constexpr int iterations = 8;
        Application::WorkflowProjectionController resolver;
        const auto evaluateStart = std::chrono::steady_clock::now();
        for (int index = 0; index < iterations; ++index)
            REQUIRE(resolver.Resolve(model.Runtime(), model.InstanceStore(),
                node, time).IsResolved());
        const auto evaluateEnd = std::chrono::steady_clock::now();
        Standalone::WorkflowFrameResult last;
        const auto frameStart = std::chrono::steady_clock::now();
        for (int index = 0; index < iterations; ++index)
        {
            last = Standalone::RenderWorkflowFrame(model.Runtime(),
                model.InstanceStore(), node, time, 320, 200);
            REQUIRE(last.IsRendered());
        }
        const auto frameEnd = std::chrono::steady_clock::now();
        const double evaluationMs = std::chrono::duration<double,
            std::milli>(evaluateEnd - evaluateStart).count() / iterations;
        const double frameMs = std::chrono::duration<double, std::milli>(
            frameEnd - frameStart).count() / iterations;
        std::cout << "PERF " << name << " evaluation_ms=" << evaluationMs
            << " frame_ms=" << frameMs << " render_estimate_ms=" <<
            (std::max)(0.0, frameMs - evaluationMs) <<
            " intermediate_bytes=" << last.intermediateBytes << '\n';
    };
    measure("single_chart", model, *chart, *time);
    measure("cross_visual", transitionModel, *generatedOutput, *quarter);
    measure("function_generated", functionModel, *functionTransition,
        *threeQuarter);
    measure("three_layer_composite", model, *output, *time);
    const auto hiddenConnection = compositeState->elements.back().connectionId;
    REQUIRE(model.InstanceStore().SetCompositeElementVisible(*composite,
        hiddenConnection, false));
    measure("two_layer_composite", model, *output, *time);
}
