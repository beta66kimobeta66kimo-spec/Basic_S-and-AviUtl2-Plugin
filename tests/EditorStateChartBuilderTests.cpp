#include "BarChart.h"
#include "BoxPlotChart.h"
#include "EditorState.h"
#include "EditorStateChartBuilder.h"
#include "LineChart.h"
#include "MultiSeriesChart.h"
#include "PolarChart.h"
#include "ScatterChart.h"
#include "ResolvedChartPresentation.h"
#include "Standalone/StandaloneWorkspaceUI.h"
#include "ChartRenderer.h"
#include "ChartType.h"
#include "Rendering/IRenderBackend.h"

#include <cassert>
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
struct ColoredQuad
{
    float left, top, right, bottom, r, g, b;
};

class RecordingBackend final : public IRenderBackend
{
public:
    void DrawColoredPrimitives(RenderPrimitiveType type,
        const RenderColorVertex* vertices, std::size_t count) override
    {
        ++drawCalls; vertexCount += count;
        if (type == RenderPrimitiveType::TriangleList && count == 3)
        { ++triangles; return; }
        if (type == RenderPrimitiveType::QuadList && count == 4)
            quads.push_back({vertices[0].x, vertices[0].y, vertices[2].x,
                vertices[2].y, vertices[0].r, vertices[0].g, vertices[0].b});
    }
    std::vector<ColoredQuad> quads;
    std::size_t triangles = 0;
    std::size_t drawCalls = 0;
    std::size_t vertexCount = 0;
};

std::vector<ColoredQuad> SeriesQuads(const RecordingBackend& backend)
{
    std::vector<ColoredQuad> result;
    for (const auto& quad : backend.quads)
        if ((quad.r == 1.0f && quad.g == 0.0f && quad.b == 1.0f) ||
            (quad.r == 0.0f && quad.g == 1.0f && quad.b == 1.0f))
            result.push_back(quad);
    return result;
}

std::vector<ColoredQuad> RenderBars(DataModel::ResolvedChartPresentation value,
    Animation::RenderState animation = {})
{
    MultiSeriesChart chart(MultiSeriesChartKind::Bar);
    chart.SetPosition(0, 0); chart.SetSize(640, 480);
    chart.SetGridVisible(false);
    chart.SetPresentation(std::move(value),
        {{1, 0, 1, 1}, {0, 1, 1, 1}});
    RecordingBackend backend;
    ChartRenderer renderer(&backend); renderer.SetRenderState(animation);
    chart.Draw(renderer);
    return SeriesQuads(backend);
}
}

int main()
{
    EditorState state;
    for (int type = 0; type <= 3; ++type)
    {
        state.chartType = type;
        auto result = BuildEditorStateChart(state, 800, 500);
        assert(result.IsReady());
        if (type == 0) assert(dynamic_cast<BarChart*>(result.chart.get()));
        if (type == 1) assert(dynamic_cast<LineChart*>(result.chart.get()));
        if (type == 2) assert(dynamic_cast<ScatterChart*>(result.chart.get()));
        if (type == 3) assert(dynamic_cast<PolarChart*>(result.chart.get()));
    }

    state.chartType = 1;
    state.xData.mode = XData::Mode::Explicit;
    for (std::size_t index = 0; index < state.data.size(); ++index)
        state.xData.values[index] = static_cast<double>(index * index);
    state.curveEnabled = 1;
    state.curveModel = 1;
    state.animationEnabled = 1;
    state.animationMode = 4;
    state.animationProgress = 50;
    auto animated = BuildEditorStateChart(state, 640, 480);
    assert(animated.IsReady());
    assert(animated.renderState.progress > 0.0f);
    assert(animated.renderState.progress < 1.0f);

    state.chartType = 3;
    state.polarStyle = 1;
    assert(BuildEditorStateChart(state, 640, 480).IsReady());

    // Existing Function/Relation runtime is now connected to the same
    // standalone Line/Scatter chart builder rather than a second parser.
    state.chartType = 1;
    state.functionEnabled = 1;
    state.functionInputMode = FunctionInputMode::Expression;
    state.functionExpression = L"sin(x)";
    assert(BuildEditorStateChart(state, 640, 480).IsReady());
    state.chartType = 2;
    assert(BuildEditorStateChart(state, 640, 480).IsReady());
    // Representative canonical contextual settings for every standalone
    // chart choice remain accepted by the shared builder.
    state.functionEnabled = 0;
    state.spacing = 18.0;
    state.markerSize = 9;
    state.innerRadius = 25;
    state.boxWidth = 0.6;
    state.heatmapColumns = 3;
    state.distributionExtent = 5.0;
    for (const auto& choice : kStandaloneChartChoices)
    {
        state.chartType = choice.chartType;
        state.polarStyle = choice.polarStyle;
        const auto built = BuildEditorStateChart(state, 640, 480);
        if (choice.chartType < static_cast<int>(ChartType::Violin))
            assert(built.IsReady());
        else assert(!built.IsReady());
    }
    state.chartType=static_cast<int>(ChartType::BoxPlot);
    state.boxWhiskerMultiplier=2.25;
    auto box=BuildEditorStateChart(state,640,480);
    assert(box.IsReady());
    assert(dynamic_cast<BoxPlotChart*>(box.chart.get())->GetWhiskerMultiplier()==2.25f);

    state.chartType = static_cast<int>(ChartType::Bar);

    state.data.clear();
    auto invalid = BuildEditorStateChart(state, 640, 480);
    assert(!invalid.IsReady());
    assert(invalid.status == EditorStateChartBuildStatus::InvalidState);

    // Dataset presentation remains a transient renderer input; it is not
    // flattened into EditorState::data and all supported families share it.
    DataModel::TypedDataset dataset;
    dataset.sourceId = "builder.multi";
    dataset.columns = {
        {"category", "Quarter", DataModel::DatasetColumnRole::Value,
            DataModel::DatasetValueType::Ordinal, std::nullopt,
            {{"q1", "Q1"}, {"q2", "Q2"}}},
        {"a", "A", DataModel::DatasetColumnRole::DependentVariable,
            DataModel::DatasetValueType::Numeric, std::string{"USD"}},
        {"b", "B", DataModel::DatasetColumnRole::Value,
            DataModel::DatasetValueType::Numeric, std::string{"USD"}}};
    dataset.rows = {
        {1, {DataModel::DatasetCell::Category("q1"),
            DataModel::DatasetCell::Finite(1), DataModel::DatasetCell::Finite(3)}},
        {2, {DataModel::DatasetCell::Category("q2"),
            DataModel::DatasetCell::Finite(2), DataModel::DatasetCell::Finite(4)}}};
    DataModel::DatasetChartMapping mapping;
    mapping.mode = DataModel::DatasetChartMappingMode::Explicit;
    mapping.yColumnId = "a";
    mapping.additionalValueColumnIds = {"b"};
    mapping.categoryColumnId = "category";
    const auto presentation = DataModel::ResolveChartPresentation(dataset, mapping);
    assert(presentation.IsReady() && presentation.series.size() == 2);
    state.data.clear();
    state.curveEnabled = 0;
    state.xAxisTitleEnabled = 1;
    state.yAxisTitleEnabled = 1;
    state.xAxisTitleText.clear();
    state.yAxisTitleText.clear();
    for (int type = 0; type <= 2; ++type)
    {
        state.chartType = type;
        const auto multi = BuildEditorStateChart(state, 640, 480, nullptr,
            nullptr, &presentation);
        assert(multi.IsReady());
        assert(dynamic_cast<MultiSeriesChart*>(multi.chart.get()));
        assert(multi.chart->GetAxisTitles().xText == L"Quarter");
        assert(multi.chart->GetAxisTitles().yText == L"Value (USD)");
    }
    // Main Dataset Pie is a single-measure projection. Additional columns
    // remain canonical for other chart families, while the explicit Primary Y
    // is selected transiently for Pie rendering.
    state.chartType=static_cast<int>(ChartType::Polar);state.polarStyle=0;
    const auto datasetPie=BuildEditorStateChart(state,640,480,nullptr,nullptr,
        &presentation);
    assert(datasetPie.IsReady()&&dynamic_cast<PolarChart*>(datasetPie.chart.get())&&
        state.data.empty()&&mapping.additionalValueColumnIds==
            std::vector<std::string>{"b"});
    RecordingBackend pieBackend;ChartRenderer pieRenderer(&pieBackend);
    datasetPie.chart->Draw(pieRenderer);
    assert(pieBackend.drawCalls>0&&pieBackend.vertexCount>0);
    auto missingPrimary=presentation;
    missingPrimary.resolvedMapping.yColumnId="missing.primary";
    const auto invalidPie=BuildEditorStateChart(state,640,480,nullptr,nullptr,
        &missingPrimary);
    assert(!invalidPie.IsReady()&&!invalidPie.error.empty());
    auto oneSeries=presentation;oneSeries.series.resize(1);
    assert(BuildEditorStateChart(state,640,480,nullptr,nullptr,&oneSeries).IsReady());
    for (const int type : {7, 8})
    {
        state.chartType = type;
        const auto area = BuildEditorStateChart(state, 640, 480, nullptr,
            nullptr, &presentation);
        assert(area.IsReady());
        RecordingBackend backend;
        ChartRenderer renderer(&backend);
        area.chart->Draw(renderer);
        assert(backend.triangles >= 4);
    }

    state.xAxisTitleText = L"Custom X";
    state.yAxisTitleEnabled = 0;
    auto customTitles = BuildEditorStateChart(state, 640, 480,
        nullptr, nullptr, &presentation);
    assert(customTitles.IsReady());
    assert(customTitles.chart->GetAxisTitles().xText == L"Custom X");
    assert(!customTitles.chart->GetAxisTitles().yEnabled);
    state.xAxisTitleText.clear();
    state.yAxisTitleEnabled = 1;

    auto hiddenLegendPresentation = presentation;
    hiddenLegendPresentation.resolvedMapping.legendMode =
        DataModel::DatasetSemanticPresentationMode::Hidden;
    auto hiddenLegend = BuildEditorStateChart(state, 640, 480,
        nullptr, nullptr, &hiddenLegendPresentation);
    assert(hiddenLegend.IsReady());
    assert(!dynamic_cast<MultiSeriesChart*>(hiddenLegend.chart.get())->
        IsLegendVisible());

    state.seriesStyles={{presentation.series[1].stableSeriesIdentity,
        0x00123456u,4.0,2,0x00654321u,35.0,3,9.0,0}};
    state.legendPosition=ChartLegendPosition::Bottom;
    state.chartTitle=L"Stable series styling";
    auto styled=BuildEditorStateChart(state,640,480,nullptr,nullptr,&presentation);
    assert(styled.IsReady());
    const auto* styledChart=dynamic_cast<MultiSeriesChart*>(styled.chart.get());
    assert(styledChart&&styledChart->GetSeriesStyles().size()==1&&
        styledChart->GetSeriesStyles()[0].stableSeriesIdentity==
            presentation.series[1].stableSeriesIdentity&&
        styledChart->GetSeriesStyles()[0].strokePattern==2&&
        styledChart->GetSeriesStyles()[0].markerShape==MarkerShape::Diamond&&
        !styledChart->GetSeriesStyles()[0].visible&&
        styledChart->GetLegendPosition()==MultiSeriesLegendPosition::Bottom&&
        styled.chart->GetChartTitle()==L"Stable series styling");
    auto reordered=presentation;std::swap(reordered.series[0],reordered.series[1]);
    auto restyled=BuildEditorStateChart(state,640,480,nullptr,nullptr,&reordered);
    assert(restyled.IsReady());
    const auto* reorderedChart=dynamic_cast<MultiSeriesChart*>(restyled.chart.get());
    assert(reorderedChart&&reorderedChart->GetSeriesStyles()[0].stableSeriesIdentity==
        presentation.series[1].stableSeriesIdentity);
    state.seriesStyles.clear();state.legendPosition=ChartLegendPosition::Automatic;
    state.chartTitle.clear();

    // Statistical features without an explicit per-series contract fail
    // closed instead of silently pooling independent series.
    state.chartType = 1;
    state.sdBandEnabled = 1;
    const auto unsupported = BuildEditorStateChart(state, 640, 480,
        nullptr, nullptr, &presentation);
    assert(!unsupported.IsReady());
    assert(unsupported.status == EditorStateChartBuildStatus::UnsupportedAnalysis);
    state.sdBandEnabled = 0;
    state.meanLineEnabled = 1;
    state.regressionEnabled = 1;
    state.chartType = 2;
    const auto perSeriesStatistics = BuildEditorStateChart(state, 640, 480,
        nullptr, nullptr, &presentation);
    assert(perSeriesStatistics.IsReady());

    // Grouped and stacked bars consume the same transient presentation.
    // Missing observations remain absent while explicit zero remains a bar.
    auto signedPresentation = presentation;
    signedPresentation.series[0].alignedValues[0].value = 2.0;
    signedPresentation.series[1].alignedValues[0].value = 3.0;
    signedPresentation.series[0].alignedValues[1].value = -2.0;
    signedPresentation.series[1].alignedValues[1].value = -4.0;
    signedPresentation.resolvedMapping.barLayoutMode =
        DataModel::DatasetBarLayoutMode::Grouped;
    const auto grouped = RenderBars(signedPresentation);
    assert(grouped.size() == 4);
    assert(std::abs(grouped[0].left - grouped[1].left) > 1.0f);

    signedPresentation.resolvedMapping.barLayoutMode =
        DataModel::DatasetBarLayoutMode::Stacked;
    const auto stacked = RenderBars(signedPresentation);
    assert(stacked.size() == 4);
    assert(std::abs(stacked[0].left - stacked[1].left) < 0.01f);
    assert(std::abs(stacked[0].bottom - stacked[1].top) < 0.01f ||
        std::abs(stacked[0].top - stacked[1].bottom) < 0.01f);
    assert(std::abs(stacked[2].left - stacked[3].left) < 0.01f);
    assert(std::abs(stacked[2].bottom - stacked[3].top) < 0.01f ||
        std::abs(stacked[2].top - stacked[3].bottom) < 0.01f);
    for (const auto& quad : stacked)
        assert(quad.top >= 0.0f && quad.bottom <= 480.0f);

    auto missingAndZero = signedPresentation;
    missingAndZero.series[0].alignedValues[0].status =
        DataModel::ResolvedChartValueStatus::MissingObservation;
    missingAndZero.series[1].alignedValues[1].value = 0.0;
    const auto missingAndZeroBars = RenderBars(missingAndZero);
    assert(missingAndZeroBars.size() == 3);
    assert(std::any_of(missingAndZeroBars.begin(), missingAndZeroBars.end(),
        [](const ColoredQuad& quad)
        { return std::abs(quad.top - quad.bottom) < 0.01f; }));

    Animation::RenderState half;
    half.style = Animation::AnimationStyle::Grow; half.progress = 0.5f;
    const auto animatedStack = RenderBars(signedPresentation, half);
    assert(animatedStack.size() == 4);
    assert(std::abs(animatedStack[0].left - stacked[0].left) < 0.01f &&
        std::abs(animatedStack[1].left - stacked[1].left) < 0.01f);
}
