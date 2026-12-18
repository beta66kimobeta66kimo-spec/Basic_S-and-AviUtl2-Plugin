#include "EditorStateChartBuilder.h"

#include "AboveBelowMean.h"
#include "Animation/AnimationRuntime.h"
#include "BarChart.h"
#include "BarPresentation.h"
#include "BoxPlotChart.h"
#include "Chart.h"
#include "ChartType.h"
#include "ChartBackground.h"
#include "Color.h"
#include "CurveLayer.h"
#include "CurvePresentation.h"
#include "DataPoint.h"
#include "DataTransform.h"
#include "EditorState.h"
#include "ExploratoryChart.h"
#include "DistributionCurve.h"
#include "HeatmapChart.h"
#include "HeatmapMatrixLayout.h"
#include "HeatmapPresentation.h"
#include "FunctionRuntime.h"
#include "LineChart.h"
#include "MultiSeriesChart.h"
#include "NormalDistributionChart.h"
#include "ObservationStyle.h"
#include "PolarChart.h"
#include "ReferenceLine.h"
#include "RegressionPresentation.h"
#include "ResidualGeometry.h"
#include "ResidualLine.h"
#include "RegressionLine.h"
#include "ScatterChart.h"
#include "StandardDeviationBand.h"
#include "StatisticalOutlier.h"
#include "Statistics.h"
#include "XYDataModel.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

namespace
{
struct PreparedData
{
    DataModel::DataSeries series;
    DataModel::XLayoutMode xLayout = DataModel::XLayoutMode::Ordinal;
    std::vector<Color> colors;
    std::vector<ObservationStyle::ResolvedStyle> styles;
    std::vector<float> yValues;
    std::vector<double> xValues;
    std::vector<std::size_t> sourceIndices;
};

Color MakeColor(std::uint32_t rgb, int opacity = 100)
{
    Color color = Colors::FromInt(static_cast<int>(rgb));
    color.a = static_cast<float>((std::clamp)(opacity, 0, 100)) / 100.0f;
    return color;
}

std::optional<PreparedData> PrepareData(const EditorState& state)
{
    std::vector<double> yValues;
    std::vector<DataPoint> raw;
    yValues.reserve(state.data.size());
    raw.reserve(state.data.size());
    for (const auto& point : state.data)
    {
        yValues.push_back(point.value);
        raw.push_back({point.value, point.color, point.opacity});
    }

    std::optional<DataModel::DataSeries> source;
    DataModel::XLayoutMode xLayout = DataModel::XLayoutMode::Ordinal;
    if ((state.chartType == 1 || state.chartType == 2) &&
        state.xData.mode == XData::Mode::Explicit)
    {
        source = DataModel::BuildXYDataSeries(
            std::span<const double>(state.xData.values.data(), yValues.size()),
            yValues);
        xLayout = DataModel::XLayoutMode::Numeric;
    }
    else source = DataModel::BuildOrdinalDataSeries(yValues);
    if (!source) return std::nullopt;

    const auto transformed = DataTransform::BuildDisplayDataSeries(*source,
        state.valueMode, state.chartType);
    if (!transformed.valid) return std::nullopt;

    PreparedData result;
    result.series = transformed.series;
    result.xLayout = xLayout;
    result.sourceIndices = transformed.sourceIndices;
    if (!ObservationStyle::BuildDisplayStyles(state.colorRule,
            state.opacityRule, raw, result.series.points.size(),
            result.sourceIndices, result.styles))
        return std::nullopt;
    result.colors.reserve(result.styles.size());
    for (const auto& style : result.styles)
        result.colors.push_back(MakeColor(style.color, style.opacity));
    result.yValues = DataModel::ProjectYValuesToFloat(result.series);
    result.xValues.reserve(result.series.points.size());
    for (const auto& point : result.series.points)
        result.xValues.push_back(point.x);
    return result;
}

void ConfigureBase(Chart& chart, const EditorState& state,
    int viewportWidth, int viewportHeight)
{
    // Small dashboard viewports need space for the chart's own axis padding.
    const float margin = std::clamp(
        (static_cast<float>((std::min)(viewportWidth,viewportHeight))-160.f)*.20f,
        4.f,38.f);
    chart.SetPosition(margin, margin);
    chart.SetSize((std::max)(1.0f, static_cast<float>(viewportWidth) -
        margin * 2.0f), (std::max)(1.0f,
        static_cast<float>(viewportHeight) - margin * 2.0f));
    auto& background = chart.GetBackground();
    background.SetVisible(true);
    background.SetFillColor(Colors::FromInt(state.backgroundColor));
    background.SetOpacity(static_cast<int>(state.backgroundOpacity));
    background.SetBorderColor(Colors::FromInt(state.backgroundBorderColor));
    background.SetBorderThickness(static_cast<float>(state.borderThickness));
    background.SetBorderOpacity(static_cast<int>(state.borderOpacity));
    chart.SetBackgroundImage(state.backgroundImageEnabled != 0,
        state.backgroundImagePath, state.backgroundImageFitMode,
        state.backgroundImageOpacity, state.backgroundImageScale);
    chart.SetHeading(state.chartTitle,state.chartSubtitle,
        static_cast<float>(state.chartTitleSize),
        static_cast<float>(state.chartSubtitleSize),state.chartTitleColor,
        state.chartSubtitleColor,static_cast<float>(state.chartPadding));
}

template<typename ChartTypeValue>
void ConfigureCartesian(ChartTypeValue& chart, const EditorState& state)
{
    chart.SetGridVisible(state.gridVisible != 0);
    chart.SetGridColor(Colors::FromInt(state.gridColor));
    chart.SetGridRows(static_cast<int>(state.rows));
    chart.SetGridColumns(static_cast<int>(state.columns));
    chart.SetGridThickness(static_cast<float>(state.gridThickness));
    chart.SetGridOpacity(static_cast<int>(state.gridOpacity));

    AxisPresentationStyle axis;
    axis.showXAxis = state.showXAxis != 0;
    axis.showYAxis = state.showYAxis != 0;
    axis.axisColor = state.axisColor;
    axis.axisWidth = static_cast<float>(state.axisWidth);
    axis.axisOpacity = static_cast<float>(state.axisOpacity);
    axis.useXAxisOverride = state.xAxisStyleOverride != 0;
    axis.useYAxisOverride = state.yAxisStyleOverride != 0;
    axis.useTickOverride = state.tickStyleOverride != 0;
    axis.xAxisColor = state.xAxisColor;
    axis.yAxisColor = state.yAxisColor;
    axis.tickColor = state.axisTickColor;
    axis.xAxisWidth = static_cast<float>(state.xAxisWidth);
    axis.yAxisWidth = static_cast<float>(state.yAxisWidth);
    axis.xAxisOpacity = static_cast<float>(state.xAxisOpacity);
    axis.yAxisOpacity = static_cast<float>(state.yAxisOpacity);
    axis.tickWidth = static_cast<float>(state.axisTickWidth);
    axis.showXTicks = state.showXAxisTicks != 0;
    axis.showYTicks = state.showYAxisTicks != 0;
    axis.tickLength = static_cast<float>(state.axisTickLength);
    axis.showXLabels = state.showXAxisLabels != 0;
    axis.showYLabels = state.showYAxisLabels != 0;
    axis.labelSize = static_cast<float>(state.axisLabelSize);
    axis.followAxisColorForLabels = state.axisLabelColorMode == 0;
    axis.labelColor = state.axisLabelColor;
    axis.titleSize = static_cast<float>(state.axisTitleSize);
    axis.followAxisColorForTitles = state.axisTitleColorMode == 0;
    axis.titleColor = state.axisTitleColor;
    axis.xPosition = static_cast<XAxisPosition>(state.xAxisPosition);
    axis.yPosition = static_cast<YAxisPosition>(state.yAxisPosition);
    axis.xCustomValue = state.xAxisCustomValue;
    axis.yCustomValue = state.yAxisCustomValue;
    axis.titlePosition = static_cast<AxisTitlePosition>(state.axisTitlePosition);
    chart.SetAxisPresentationStyle(SanitizeAxisPresentationStyle(axis));
    chart.SetAxisTitles(state.xAxisTitleEnabled != 0, state.xAxisTitleText,
        state.yAxisTitleEnabled != 0, state.yAxisTitleText);
}

ReferenceLine BuildMeanLine(const EditorState& state,
    const StatisticsSummary& statistics)
{
    ReferenceLine line;
    line.enabled = state.meanLineEnabled != 0 && statistics.count != 0 &&
        std::isfinite(statistics.mean);
    line.value = static_cast<float>(statistics.mean);
    line.color = MakeColor(state.meanLineColor);
    line.width = static_cast<float>(state.meanLineWidth);
    line.opacity = static_cast<float>(state.meanLineOpacity / 100.0);
    line.color.a = line.opacity;
    line.style = ReferenceLineStyleFromFilterValue(state.meanLineStyle);
    return line;
}

CurveResult BuildCurve(const EditorState& state,
    const DataModel::DataSeries& series)
{
    if (state.curveEnabled == 0) return {};
    CurveRequest request;
    request.fitMode = state.curveFitMode == 1 ? CurveFitMode::Manual :
        CurveFitMode::Automatic;
    request.polynomialDegree = state.polynomialDegree;
    request.movingAverageWindow = static_cast<std::size_t>(
        state.movingAverageWindow);
    request.manualCoefficients.assign(std::begin(state.manualCurveCoefficients),
        std::end(state.manualCurveCoefficients));
    switch (state.curveModel)
    {
    case 1: request.source = CurveSourceKind::DataFit;
        request.model = CurveModelKind::Linear; break;
    case 2: request.source = CurveSourceKind::DataFit;
        request.model = CurveModelKind::Polynomial; break;
    case 3: request.source = CurveSourceKind::Smoothing;
        request.model = CurveModelKind::MovingAverage; break;
    default: return {};
    }
    return BuildCurveLayer(series, request);
}

CurveModelInfoOptions BuildCurveInfo(const EditorState& state)
{
    CurveModelInfoOptions info;
    info.showEquation = state.showCurveEquation != 0;
    info.showRSquared = state.showCurveRSquared != 0;
    info.showAdjustedRSquared = state.showAdjustedCurveRSquared != 0;
    info.position = static_cast<CurveModelInfoPosition>(state.curveInfoPosition);
    info.fontSize = static_cast<float>(state.curveInfoSize);
    return info;
}

Animation::RenderState BuildAnimation(const EditorState& state)
{
    Animation::RuntimeSettings settings;
    settings.enabled = state.animationEnabled != 0;
    settings.mode = state.animationMode;
    settings.easing = state.animationEasing;
    settings.revealMode = state.animationRevealMode;
    settings.staggerFraction = static_cast<float>(state.animationStaggerFraction);
    settings.staggerOrder = static_cast<Animation::StaggerOrder>(
        state.animationStaggerOrder);
    settings.polarChart = state.chartType == 3;
    settings.rawProgress = static_cast<float>(state.animationProgress) / 100.0f;
    settings.startValue = state.animationStartValue;
    settings.endValue = state.animationEndValue;
    settings.curve = &state.animationCurve;
    settings.lineChart = state.chartType == 1;
    return Animation::BuildRenderState(settings);
}

FunctionRuntimeResult BuildFunctionRuntime(const EditorState& state)
{
    FunctionRuntimeRequest request;
    request.enabled = state.functionEnabled != 0 &&
        (state.chartType == 1 || state.chartType == 2);
    request.inputMode = state.functionInputMode;
    request.expression = state.functionExpression;
    request.piecewise = state.piecewiseFunction;
    request.relationSystem = state.relationSystem;
    request.outputRange = state.functionOutputRange;
    request.sampling.xMin = state.functionXMin;
    request.sampling.xMax = state.functionXMax;
    static thread_local FunctionRuntimeCache cache;
    return cache.Resolve(request);
}

template<typename ChartTypeValue>
void ConfigureFunction(ChartTypeValue& chart, const EditorState& state,
    const FunctionRuntimeResult& runtime)
{
    if (runtime.status == FunctionRuntimeStatus::Ready)
    {
        const FunctionLayerStyle style{state.functionColor,
            state.functionWidth, state.functionOpacity};
        FunctionAsymptoteStyle asymptotes;
        asymptotes.enabled = state.showAsymptotes != 0;
        asymptotes.color = state.asymptoteColor;
        asymptotes.width = state.asymptoteWidth;
        asymptotes.opacity = state.asymptoteOpacity;
        chart.SetFunctionOverlay(runtime.sample.geometry, style, asymptotes,
            state.functionExpression, state.functionXMin, state.functionXMax);
    }
    FunctionViewportSettings viewport;
    viewport.mode = state.functionViewportMode;
    viewport.manualMinimum = state.functionViewportYMin;
    viewport.manualMaximum = state.functionViewportYMax;
    chart.SetFunctionViewport(viewport);
}
}

EditorStateChartBuildResult BuildEditorStateChart(const EditorState& state,
    int viewportWidth, int viewportHeight,
    const MathematicalAnalysisState* analysis,
    const MathematicalAnalysisResult* analysisResult,
    const DataModel::ResolvedChartPresentation* presentation)
{
    EditorStateChartBuildResult result;
    // Chart families which do not yet consume the multi-series presentation
    // DTO directly reuse their mature single-series implementation through a
    // bounded transient adapter.  This is presentation-only and never writes
    // the resolved observations back to EditorState or TypedDataset.
    if (presentation && presentation->IsReady() &&
        state.chartType >= static_cast<int>(ChartType::Polar) &&
        state.chartType <= static_cast<int>(ChartType::NormalDistribution))
    {
        const DataModel::ChartSeriesPresentation* selectedSeries = nullptr;
        if (presentation->series.size() == 1)
            selectedSeries = &presentation->series.front();
        else if (state.chartType == static_cast<int>(ChartType::Polar))
        {
            // Pie/Rose are single-measure charts. Dataset imports may retain
            // additional value columns for other chart families, so project
            // the explicitly mapped Primary Y without mutating that mapping.
            const auto selected = std::find_if(presentation->series.begin(),
                presentation->series.end(), [&](const auto& series)
                { return series.sourceColumnId ==
                    presentation->resolvedMapping.yColumnId; });
            if (selected != presentation->series.end()) selectedSeries = &*selected;
        }
        if (!selectedSeries)
        {
            result.status = EditorStateChartBuildStatus::UnsupportedAnalysis;
            result.error = state.chartType == static_cast<int>(ChartType::Polar)
                ? L"Pie and Rose charts require a valid Primary Y series."
                : L"This chart type requires one resolved value series.";
            return result;
        }
        EditorState projected = state;
        projected.data.clear();
        projected.datasetSegmentStarts.clear();
        const auto& values = selectedSeries->alignedValues;
        if (values.size() > XData::kCapacity)
        {
            result.status = EditorStateChartBuildStatus::InvalidData;
            result.error = L"The resolved Dataset exceeds chart capacity.";
            return result;
        }
        double polarTotal=0.0;
        for (std::size_t index = 0; index < values.size(); ++index)
            if (values[index].status ==
                DataModel::ResolvedChartValueStatus::Finite)
            {
                if(state.chartType==static_cast<int>(ChartType::Polar)&&
                    (!std::isfinite(values[index].value)||values[index].value<0.0))
                {
                    result.status=EditorStateChartBuildStatus::InvalidData;
                    result.error=L"Pie and Rose charts require non-negative finite values.";
                    return result;
                }
                polarTotal+=values[index].value;
                projected.data.push_back({static_cast<float>(values[index].value),
                    ColorRules::PaletteColor(projected.colorRule.palette, index),
                    projected.opacityRule.unifiedOpacity});
            }
        if (projected.data.empty())
        {
            result.status = EditorStateChartBuildStatus::InvalidData;
            result.error = L"The resolved Dataset has no finite values.";
            return result;
        }
        if(state.chartType==static_cast<int>(ChartType::Polar)&&
            !(polarTotal>0.0))
        {
            result.status=EditorStateChartBuildStatus::InvalidData;
            result.error=L"Pie and Rose charts require a positive value total.";
            return result;
        }
        return BuildEditorStateChart(projected, viewportWidth, viewportHeight,
            analysis, analysisResult, nullptr);
    }
    EditorState validationState = state;
    if (presentation && presentation->IsReady() && validationState.data.empty())
        validationState.data.push_back({0.0f, 0x003769B9u, 100});
    if (!ValidateEditorState(validationState, result.error)) return result;
    if (viewportWidth <= 0 || viewportHeight <= 0)
    {
        result.status = EditorStateChartBuildStatus::InvalidData;
        result.error = L"Invalid preview viewport";
        return result;
    }
    if (presentation && presentation->IsReady() &&
        state.chartType == static_cast<int>(ChartType::Violin))
    {
        auto resolved = BuildViolinPresentation(*presentation,
            state.kdeBandwidthMode == 0
                ? KernelDensityBandwidthMode::AutomaticSilverman
                : KernelDensityBandwidthMode::Explicit,
            state.kdeManualBandwidth);
        if (!resolved.valid)
        { result.status = EditorStateChartBuildStatus::InvalidData;
          result.error = resolved.diagnostic; return result; }
        auto chart = std::make_unique<ViolinChart>();
        ConfigureBase(*chart, state, viewportWidth, viewportHeight);
        chart->SetPresentation(std::move(resolved));
        chart->SetStyle(MakeColor(state.boxFillColor),
            MakeColor(state.boxBorderColor), static_cast<float>(state.boxWidth),
            static_cast<float>(state.boxFillOpacity / 100.0),
            static_cast<float>(state.boxBorderWidth));
        result.chart = std::move(chart);
        result.renderState = BuildAnimation(state);
        result.status = EditorStateChartBuildStatus::Ready;
        return result;
    }
    if (presentation && presentation->IsReady() &&
        state.chartType == static_cast<int>(ChartType::CorrelationMatrix))
    {
        auto resolved = BuildCorrelationPresentation(*presentation);
        if (!resolved.valid)
        { result.status = EditorStateChartBuildStatus::InvalidData;
          result.error = resolved.diagnostic; return result; }
        auto chart = std::make_unique<CorrelationMatrixChart>();
        ConfigureBase(*chart, state, viewportWidth, viewportHeight);
        chart->SetPresentation(std::move(resolved));
        result.chart = std::move(chart);
        result.renderState = BuildAnimation(state);
        result.status = EditorStateChartBuildStatus::Ready;
        return result;
    }
    if (presentation && presentation->IsReady() &&
        state.chartType == static_cast<int>(ChartType::ErrorBar))
    {
        auto resolved = BuildErrorBarPresentation(*presentation);
        if (!resolved.valid)
        { result.status = EditorStateChartBuildStatus::InvalidData;
          result.error = resolved.diagnostic; return result; }
        auto chart = std::make_unique<ErrorBarChart>();
        ConfigureBase(*chart, state, viewportWidth, viewportHeight);
        chart->SetPresentation(std::move(resolved));
        chart->SetStyle(MakeColor(state.colorRule.unifiedColor,
            state.opacityRule.unifiedOpacity), static_cast<float>(state.areaStrokeWidth),
            static_cast<float>((std::max)(2, state.markerSize * 2)),
            static_cast<float>((std::max)(2, state.markerSize)));
        result.chart = std::move(chart);
        result.renderState = BuildAnimation(state);
        result.status = EditorStateChartBuildStatus::Ready;
        return result;
    }
    if (presentation && presentation->IsReady() &&
        state.chartType == static_cast<int>(ChartType::Residual))
    {
        if (presentation->series.empty())
        { result.status = EditorStateChartBuildStatus::InvalidData;
          result.error = L"Residual Plot requires one resolved value series.";
          return result; }
        std::vector<double> x; std::vector<float> y; std::vector<std::size_t> source;
        for (std::size_t i=0;i<presentation->categories.size();++i)
            if (presentation->categories[i].numericX &&
                presentation->series.front().alignedValues[i].status ==
                    DataModel::ResolvedChartValueStatus::Finite)
            { x.push_back(*presentation->categories[i].numericX);
              y.push_back(static_cast<float>(presentation->series.front().alignedValues[i].value));
              source.push_back(i); }
        const auto regression = CalculateLinearRegression(x, y);
        if (!regression.valid)
        { result.status = EditorStateChartBuildStatus::InvalidData;
          result.error = L"Residual Plot requires non-degenerate paired observations.";
          return result; }
        auto residual = *presentation;
        residual.categories.clear(); residual.series.resize(1);
        residual.series[0].alignedValues.clear();
        residual.series[0].displayName = "Residual";
        for (std::size_t i=0;i<regression.observations.size();++i)
        {
            const auto sourceIndex = source[i];
            auto category = presentation->categories[sourceIndex];
            category.numericX = regression.observations[i].predictedY;
            category.displayLabel = std::to_string(regression.observations[i].predictedY);
            residual.categories.push_back(std::move(category));
            auto value = presentation->series.front().alignedValues[sourceIndex];
            value.value = regression.observations[i].residual;
            residual.series[0].alignedValues.push_back(std::move(value));
        }
        residual.xAxisDisplayName = "Fitted value";
        residual.yAxisDisplayName = "Residual";
        EditorState projected = state; projected.chartType = static_cast<int>(ChartType::Scatter);
        projected.regressionEnabled = 0; projected.residualLinesEnabled = 0;
        projected.meanLineEnabled = 1; projected.customBarBaseline = 0.0;
        return BuildEditorStateChart(projected, viewportWidth, viewportHeight,
            analysis, analysisResult, &residual);
    }
    if (presentation && presentation->IsReady() &&
        (state.chartType == 0 || state.chartType == 1 || state.chartType == 2 ||
         state.chartType == 7 || state.chartType == 8))
    {
        const bool unsupportedAnalysis = state.aboveBelowMeanEnabled != 0 ||
            state.sdBandEnabled != 0 || state.curveEnabled != 0 ||
            state.outlierDetectionMode != 0 || state.residualLinesEnabled != 0 ||
            state.regressionResidualBandEnabled != 0 ||
            state.regressionResidualOutlierHighlightEnabled != 0;
        if (unsupportedAnalysis)
        {
            result.status = EditorStateChartBuildStatus::UnsupportedAnalysis;
            result.error = L"The selected statistical overlay has no explicit multi-series scope.";
            return result;
        }
        auto chart = std::make_unique<MultiSeriesChart>(
            state.chartType == 0 ? MultiSeriesChartKind::Bar :
            state.chartType == 1 ? MultiSeriesChartKind::Line :
            state.chartType == 2 ? MultiSeriesChartKind::Scatter :
            state.chartType == 7 ? MultiSeriesChartKind::Area :
                MultiSeriesChartKind::StackedArea);
        ConfigureBase(*chart, state, viewportWidth, viewportHeight);
        std::vector<Color> colors;
        colors.reserve(presentation->series.size());
        for (std::size_t index = 0; index < presentation->series.size(); ++index)
            colors.push_back(MakeColor(ColorRules::PaletteColor(
                state.colorRule.palette, index),
                state.opacityRule.unifiedOpacity));
        chart->SetPresentation(*presentation, std::move(colors));
        std::vector<MultiSeriesVisualStyle> seriesStyles;
        seriesStyles.reserve(state.seriesStyles.size());
        for(const auto& source:state.seriesStyles)
        {
            MultiSeriesVisualStyle style;
            style.stableSeriesIdentity=source.stableSeriesIdentity;
            style.strokeColor=MakeColor(source.strokeColor,
                state.opacityRule.unifiedOpacity);
            style.strokeWidth=static_cast<float>((std::clamp)(
                source.strokeWidth,0.0,100.0));
            style.strokePattern=source.strokePattern;
            style.fillColor=MakeColor(source.fillColor,100);
            style.fillOpacity=static_cast<float>((std::clamp)(
                source.fillOpacity/100.0,0.0,1.0));
            style.markerShape=static_cast<MarkerShape>((std::clamp)(
                source.markerShape,0,4));
            style.markerSize=static_cast<float>((std::clamp)(
                source.markerSize,0.0,100.0));
            style.visible=source.visible!=0;
            seriesStyles.push_back(std::move(style));
        }
        chart->SetSeriesStyles(std::move(seriesStyles));
        chart->SetLegendStyle(static_cast<MultiSeriesLegendPosition>((std::clamp)(
            static_cast<int>(state.legendPosition),0,5)),
            static_cast<float>(state.legendTextSize),
            static_cast<float>(state.legendSwatchSize));
        chart->SetHeading(state.chartTitle,state.chartSubtitle,
            static_cast<float>(state.chartTitleSize),
            static_cast<float>(state.chartSubtitleSize),state.chartTitleColor,
            state.chartSubtitleColor,static_cast<float>(state.chartPadding));
        chart->SetMarker(static_cast<MarkerShape>((std::clamp)(
            state.markerShape, 0, 4)), static_cast<float>(state.markerSize),
            state.markerSize > 0);
        chart->SetLineWidth(static_cast<float>(state.areaStrokeWidth));
        chart->SetAreaStyle(static_cast<float>(state.areaFillOpacity / 100.0),
            static_cast<float>(state.areaStrokeOpacity / 100.0),
            static_cast<float>(state.areaStrokeWidth));
        chart->SetBarSpacing(static_cast<float>(state.spacing));
        chart->SetPerSeriesMeanVisible(state.meanLineEnabled != 0);
        chart->SetPerSeriesRegressionVisible(state.regressionEnabled != 0);
        ConfigureCartesian(*chart, state);
        const auto autoTitle = [](std::string_view name,
            const std::optional<std::string>& unit)
        {
            std::string value(name);
            if (unit && !unit->empty()) value += " (" + *unit + ")";
            return Utf8AxisLabel(value);
        };
        chart->SetAxisTitles(state.xAxisTitleEnabled != 0,
            state.xAxisTitleText.empty()
                ? autoTitle(presentation->xAxisDisplayName,
                    presentation->xAxisUnit) : state.xAxisTitleText,
            state.yAxisTitleEnabled != 0,
            state.yAxisTitleText.empty()
                ? autoTitle(presentation->yAxisDisplayName,
                    presentation->yUnitsCompatible ? presentation->yAxisUnit
                        : std::optional<std::string>{})
                : state.yAxisTitleText);
        result.chart = std::move(chart);
        result.renderState = BuildAnimation(state);
        result.status = EditorStateChartBuildStatus::Ready;
        return result;
    }
    const auto prepared = PrepareData(state);
    if (!prepared)
    {
        result.status = EditorStateChartBuildStatus::InvalidData;
        result.error = L"Unable to prepare display data";
        return result;
    }
    const auto statistics = CalculateStatisticsSummary(prepared->yValues);
    const CurveResult curve = BuildCurve(state, prepared->series);
    const FunctionRuntimeResult functionRuntime = BuildFunctionRuntime(state);
    const CurveStyle curveStyle{state.curveColor, state.curveWidth,
        state.curveOpacity};

    if (state.chartType == 0)
    {
        auto chart = std::make_unique<BarChart>();
        ConfigureBase(*chart, state, viewportWidth, viewportHeight);
        const auto baseline = BarPresentation::BuildBarBaseline(
            prepared->series, state.barBaselineMode, state.customBarBaseline);
        std::vector<BarPresentation::ResolvedBarStyle> sourceStyles;
        for (const auto& style : prepared->styles)
            sourceStyles.push_back({style.color, style.opacity});
        const auto styles = BarPresentation::BuildResolvedBarStyles(
            prepared->series, baseline, state.barColorMode, sourceStyles,
            state.positiveBarColor, state.negativeBarColor);
        if (!baseline.valid || styles.size() != prepared->series.points.size())
        {
            result.status = EditorStateChartBuildStatus::InvalidData;
            result.error = L"Unable to build Bar presentation";
            return result;
        }
        for (std::size_t index = 0; index < styles.size(); ++index)
            chart->AddValue(static_cast<float>(prepared->series.points[index].y),
                MakeColor(styles[index].color, styles[index].opacity));
        chart->SetBaselineValues(baseline.baselineValues);
        chart->SetSeriesWidth(0.78f);
        chart->SetBarSpacing(static_cast<float>(state.spacing));
        chart->SetMeanLine(BuildMeanLine(state, statistics));
        AboveBelowMeanStyle above;
        above.enabled = state.aboveBelowMeanEnabled != 0 &&
            state.colorRule.mode == ColorRules::ColorMode::Unified &&
            state.barColorMode == BarPresentation::BarColorMode::Series &&
            statistics.count != 0;
        above.mean = static_cast<float>(statistics.mean);
        above.aboveColor = MakeColor(state.aboveMeanColor);
        above.belowColor = MakeColor(state.belowMeanColor);
        chart->SetAboveBelowMeanStyle(above);
        ConfigureCartesian(*chart, state);
        result.chart = std::move(chart);
    }
    else if (state.chartType == 1)
    {
        auto chart = std::make_unique<LineChart>();
        ConfigureBase(*chart, state, viewportWidth, viewportHeight);
        chart->SetDataSeries(prepared->series, prepared->colors,
            prepared->xLayout);
        chart->SetSegmentStarts(state.datasetSegmentStarts);
        chart->SetSeriesWidth(2.0f);
        chart->SetLineStyle(static_cast<LineStyle>((std::clamp)(
            state.lineStyle, 0, 3)));
        chart->SetMarkerVisible(state.markerSize > 0);
        chart->SetMarkerShape(static_cast<MarkerShape>((std::clamp)(
            state.markerShape, 0, 4)));
        chart->SetMarkerSize(static_cast<float>(state.markerSize));
        chart->SetMarkerColor(prepared->colors.front());
        chart->SetMeanLine(BuildMeanLine(state, statistics));
        AboveBelowMeanStyle above;
        above.enabled = state.aboveBelowMeanEnabled != 0 &&
            state.colorRule.mode == ColorRules::ColorMode::Unified &&
            statistics.count != 0 && std::isfinite(statistics.mean);
        above.mean = static_cast<float>(statistics.mean);
        above.aboveColor = MakeColor(state.aboveMeanColor);
        above.belowColor = MakeColor(state.belowMeanColor);
        chart->SetAboveBelowMeanStyle(above);
        MeanDifferenceAreaStyle area;
        area.enabled = state.meanDifferenceAreaFillEnabled != 0 && above.enabled;
        area.opacity = static_cast<float>(state.meanAreaOpacity / 100.0);
        chart->SetMeanDifferenceAreaStyle(area);
        const auto deviation = CalculateStandardDeviation(prepared->yValues,
            StandardDeviationModeFromValue(state.sdMode), state.sdMultiplier);
        const auto interval = BuildGlobalStandardDeviationInterval(deviation);
        StandardDeviationBandStyle band;
        band.enabled = ShouldEnableStandardDeviationBand(state.sdBandEnabled != 0,
            deviation.valid, interval.valid);
        band.fillColor = MakeColor(state.sdBandColor);
        band.opacity = NormalizeStandardDeviationBandOpacity(state.sdBandOpacity);
        band.boundaryLinesEnabled = state.sdBoundaryLinesEnabled != 0;
        band.boundaryColor = MakeColor(state.sdBoundaryLineColor);
        band.boundaryWidth = static_cast<float>(state.sdBoundaryLineWidth);
        band.boundaryStyle = ReferenceLineStyleFromFilterValue(
            state.sdBoundaryLineStyle);
        chart->SetStandardDeviationBand(interval, band);
        chart->SetCurveOverlay(curve, curveStyle, BuildCurveInfo(state));
        ConfigureFunction(*chart, state, functionRuntime);
        if (analysis && analysisResult)
            chart->SetFunctionAnalysis(*analysis, *analysisResult);
        ConfigureCartesian(*chart, state);
        result.chart = std::move(chart);
    }
    else if (state.chartType == 2)
    {
        auto chart = std::make_unique<ScatterChart>();
        ConfigureBase(*chart, state, viewportWidth, viewportHeight);
        chart->SetDataSeries(prepared->series, prepared->colors,
            prepared->xLayout);
        chart->SetSeriesWidth(2.0f);
        chart->SetMarkerVisible(state.markerSize > 0);
        chart->SetMarkerShape(static_cast<MarkerShape>((std::clamp)(
            state.markerShape, 0, 4)));
        chart->SetMarkerSize(static_cast<float>(state.markerSize));
        chart->SetMarkerColor(prepared->colors.front());
        chart->SetMeanLine(BuildMeanLine(state, statistics));
        const auto regression = CalculateLinearRegression(prepared->xValues,
            prepared->yValues);
        RegressionLineStyle regressionStyle;
        regressionStyle.enabled = state.regressionEnabled != 0;
        regressionStyle.color = MakeColor(state.regressionColor);
        regressionStyle.width = static_cast<float>(state.regressionWidth);
        regressionStyle.opacity = static_cast<float>(
            state.regressionOpacity / 100.0);
        regressionStyle.style = ReferenceLineStyleFromFilterValue(
            state.regressionStyle);
        regressionStyle.showEquation = state.regressionFormulaEnabled != 0;
        regressionStyle.showRSquared = state.regressionRSquaredEnabled != 0;
        chart->SetRegression(regression, regressionStyle);
        const auto presentation = BuildRegressionPresentationState(regression,
            state.regressionResidualThresholdMultiplier, prepared->yValues.size());
        RegressionResidualBandStyle residualBand;
        residualBand.enabled = state.regressionEnabled != 0 &&
            state.regressionResidualBandEnabled != 0 &&
            presentation.residualSpread.valid;
        residualBand.color = MakeColor(state.regressionResidualBandColor);
        residualBand.opacity = static_cast<float>(
            state.regressionResidualBandOpacity / 100.0);
        chart->SetRegressionResidualBand(presentation.residualSpread,
            state.regressionResidualThresholdMultiplier, residualBand);
        std::vector<bool> regressionOutliers(prepared->yValues.size(), false);
        if (state.regressionEnabled != 0 &&
            state.regressionResidualOutlierHighlightEnabled != 0)
            regressionOutliers = presentation.outlierFlags;
        chart->SetRegressionOutlierHighlighting(regressionOutliers,
            MakeColor(state.outlierColor));
        ResidualLineStyle residualStyle;
        residualStyle.enabled = ShouldEnableResidualLines(
            state.regressionEnabled != 0, state.residualLinesEnabled != 0,
            regression.valid);
        residualStyle.color = MakeColor(state.residualLineColor);
        residualStyle.width = static_cast<float>(state.residualLineWidth);
        residualStyle.opacity = NormalizeResidualLineOpacity(
            state.residualLineOpacity);
        residualStyle.style = ReferenceLineStyleFromFilterValue(
            state.residualLineStyle);
        chart->SetResidualLines(residualStyle.enabled ? BuildResidualSegments(
            prepared->xValues, prepared->yValues, regression) :
            std::vector<ResidualSegment>{}, residualStyle);
        const auto outliers = DetectOutliers(prepared->yValues,
            OutlierDetectionModeFromFilterValue(state.outlierDetectionMode),
            static_cast<float>(state.outlierIqrThreshold),
            static_cast<float>(state.outlierZThreshold));
        ScatterOutlierStyle outlierStyle;
        outlierStyle.color = MakeColor(state.outlierColor);
        outlierStyle.size = static_cast<float>(state.outlierSize);
        outlierStyle.overrideColor = state.colorRule.mode ==
            ColorRules::ColorMode::Unified;
        chart->SetOutlierHighlighting(outliers, outlierStyle);
        chart->SetCurveOverlay(curve, curveStyle, BuildCurveInfo(state));
        ConfigureFunction(*chart, state, functionRuntime);
        if (analysis && analysisResult)
            chart->SetFunctionAnalysis(*analysis, *analysisResult);
        ConfigureCartesian(*chart, state);
        result.chart = std::move(chart);
    }
    else if (state.chartType == 7 || state.chartType == 8)
    {
        DataModel::ResolvedChartPresentation presentationValue;
        presentationValue.status = DataModel::ResolvedChartPresentationStatus::Ready;
        presentationValue.xAxisDisplayName = "X";
        presentationValue.yAxisDisplayName = "Value";
        DataModel::ChartSeriesPresentation series;
        series.stableSeriesIdentity = "legacy.series";
        series.sourceColumnId = "legacy.value";
        series.displayName = "Value";
        for (std::size_t index = 0; index < prepared->series.points.size(); ++index)
        {
            DataModel::ResolvedChartCategory category;
            category.stableIdentity = "legacy.row." + std::to_string(index);
            category.sourceCategoryId = category.stableIdentity;
            category.displayLabel = std::to_string(index + 1);
            category.ordinalIndex = index;
            if (prepared->xLayout == DataModel::XLayoutMode::Numeric)
                category.numericX = prepared->series.points[index].x;
            presentationValue.categories.push_back(std::move(category));
            DataModel::ResolvedChartValue value;
            value.status = std::isfinite(prepared->series.points[index].y) ?
                DataModel::ResolvedChartValueStatus::Finite :
                DataModel::ResolvedChartValueStatus::NonFiniteValue;
            value.value = prepared->series.points[index].y;
            series.alignedValues.push_back(std::move(value));
        }
        presentationValue.series.push_back(std::move(series));
        auto chart = std::make_unique<MultiSeriesChart>(state.chartType == 7 ?
            MultiSeriesChartKind::Area : MultiSeriesChartKind::StackedArea);
        ConfigureBase(*chart, state, viewportWidth, viewportHeight);
        chart->SetPresentation(std::move(presentationValue),
            {MakeColor(state.colorRule.unifiedColor,
                state.opacityRule.unifiedOpacity)});
        chart->SetAreaStyle(static_cast<float>(state.areaFillOpacity / 100.0),
            static_cast<float>(state.areaStrokeOpacity / 100.0),
            static_cast<float>(state.areaStrokeWidth));
        ConfigureCartesian(*chart, state);
        result.chart = std::move(chart);
    }
    else if (state.chartType == 3)
    {
        auto chart = std::make_unique<PolarChart>();
        ConfigureBase(*chart, state, viewportWidth, viewportHeight);
        for (std::size_t index = 0; index < prepared->series.points.size(); ++index)
            chart->AddValue(static_cast<float>(prepared->series.points[index].y),
                prepared->colors[index]);
        chart->SetStyle(state.polarStyle == 0 ? PolarStyle::Pie : PolarStyle::Rose);
        chart->SetStartAngleDegrees(static_cast<float>(state.startAngle));
        chart->SetDirection(state.direction == 0 ? PolarDirection::Clockwise :
            PolarDirection::Counterclockwise);
        chart->SetInnerRadiusRatio(static_cast<float>(state.innerRadius) / 100.0f);
        chart->SetSliceBorderEnabled(state.sliceBorder != 0);
        chart->SetSliceBorderColor(Colors::FromInt(state.backgroundBorderColor));
        chart->SetSliceBorderWidth(static_cast<float>(state.borderWidth));
        result.chart = std::move(chart);
    }
    else if (state.chartType == 4)
    {
        auto chart = std::make_unique<BoxPlotChart>();
        ConfigureBase(*chart, state, viewportWidth, viewportHeight);
        chart->SetValues(prepared->yValues);
        chart->SetWhiskerMode(static_cast<BoxWhiskerMode>(state.boxWhiskerMode));
        chart->SetWhiskerMultiplier(static_cast<float>(
            state.boxWhiskerMultiplier));
        chart->SetHorizontal(state.boxOrientation == 1);
        chart->SetBoxWidth(static_cast<float>(state.boxWidth));
        chart->SetStyle(MakeColor(state.boxFillColor),
            static_cast<int>(state.boxFillOpacity), MakeColor(state.boxBorderColor),
            static_cast<float>(state.boxBorderWidth), MakeColor(state.boxMedianColor),
            static_cast<float>(state.boxMedianWidth), MakeColor(state.boxWhiskerColor),
            static_cast<float>(state.boxWhiskerWidth),
            static_cast<float>(state.boxWhiskerCapSize));
        chart->SetOutlierStyle(MakeColor(state.outlierColor),
            static_cast<float>(state.outlierSize));
        result.chart = std::move(chart);
    }
    else if (state.chartType == 5)
    {
        auto chart = std::make_unique<HeatmapChart>();
        ConfigureBase(*chart, state, viewportWidth, viewportHeight);
        std::vector<double> values;
        values.reserve(prepared->yValues.size());
        for (const float value : prepared->yValues) values.push_back(value);
        const auto materialized = MaterializeHeatmapMatrixByColumns(values,
            static_cast<std::size_t>(state.heatmapColumns),
            state.heatmapDefaultValue);
        if (!materialized.valid)
        {
            result.status = EditorStateChartBuildStatus::InvalidState;
            result.error = L"Invalid heatmap matrix";
            return result;
        }
        chart->SetMatrix(materialized.matrix);
        chart->SetGradientColors(MakeColor(state.heatmapLowColor),
            MakeColor(state.heatmapHighColor));
        chart->SetCellSpacing(state.heatmapCellSpacing);
        HeatmapLabels labels;
        labels.rowLabels = state.heatmapRowLabels;
        labels.columnLabels = state.heatmapColumnLabels;
        chart->SetLabels(std::move(labels));
        chart->SetPresentation(state.heatmapValueLabelsEnabled != 0,
            state.heatmapValueLabelColor,
            static_cast<float>(state.heatmapValueLabelSize),
            state.heatmapCategoryLabelsEnabled != 0,
            state.heatmapLegendEnabled != 0,
            static_cast<HeatmapLabelTiming>(state.heatmapLabelTiming));
        chart->SetReveal(static_cast<HeatmapRevealPattern>(state.heatmapRevealPattern),
            static_cast<HeatmapRevealTiming>(state.heatmapRevealTiming));
        result.chart = std::move(chart);
    }
    else if (state.chartType == 6)
    {
        auto chart = std::make_unique<NormalDistributionChart>();
        ConfigureBase(*chart, state, viewportWidth, viewportHeight);
        const auto models = BuildDistributionFitModels(prepared->yValues,
            StandardDeviationModeFromValue(state.sdMode),
            state.kdeBandwidthMode == 1
                ? KernelDensityBandwidthMode::Explicit
                : KernelDensityBandwidthMode::AutomaticSilverman,
            state.kdeManualBandwidth, state.distributionExtent);
        chart->SetParameters(models.normalParameters);
        chart->SetKernelDensityEstimate(models.kdeEstimate);
        chart->SetDistributionDisplayMode(static_cast<DistributionDisplayMode>(
            std::clamp(state.distributionFitMode, 0, 2)));
        NormalDistributionStyle style;
        style.extent = state.distributionExtent;
        style.curveColor = state.distributionCurveColor;
        style.curveWidth = static_cast<float>(state.distributionCurveWidth);
        style.baselineEnabled = state.distributionBaselineEnabled != 0;
        style.baselineColor = state.distributionBaselineColor;
        style.baselineWidth = static_cast<float>(state.distributionBaselineWidth);
        style.meanLineEnabled = state.distributionMeanEnabled != 0;
        style.meanLineColor = state.distributionMeanColor;
        style.meanLineWidth = static_cast<float>(state.distributionMeanWidth);
        style.sigmaBoundariesEnabled = state.distributionSigmaEnabled != 0;
        style.sigmaBoundaryColor = state.distributionSigmaColor;
        style.sigmaBoundaryWidth = static_cast<float>(state.distributionSigmaWidth);
        style.intervalFillEnabled = state.distributionFillEnabled != 0;
        style.intervalColor = state.distributionFillColor;
        style.intervalOpacity = static_cast<float>(state.distributionFillOpacity);
        style.sigmaLabelsEnabled = state.distributionSigmaLabels != 0;
        style.percentageLabelsEnabled = state.distributionPercentageLabels != 0;
        style.percentageDisplay = static_cast<DistributionPercentageDisplayMode>(
            std::clamp(state.distributionPercentageMode, 0, 1));
        chart->SetStyle(style);
        KdeDistributionStyle kde;
        kde.curveColor = state.kdeCurveColor;
        kde.curveWidth = static_cast<float>(state.kdeCurveWidth);
        kde.quantileRegionsEnabled = state.kdeRegionsEnabled != 0;
        kde.quantileRegion = static_cast<KdeQuantileRegionSelection>(
            std::clamp(state.kdeRegionSelection, 0, 1));
        kde.quantileBoundariesEnabled = state.kdeBoundariesEnabled != 0;
        kde.quantileLabelsEnabled = state.kdeLabelsEnabled != 0;
        kde.regionColor = state.kdeRegionColor;
        kde.regionOpacity = static_cast<float>(state.kdeRegionOpacity);
        chart->SetKdeStyle(kde);
        result.chart = std::move(chart);
    }
    else
    {
        result.status = EditorStateChartBuildStatus::UnsupportedChart;
        result.error = L"Chart type is not migrated to standalone yet";
        return result;
    }

    result.renderState = BuildAnimation(state);
    result.status = EditorStateChartBuildStatus::Ready;
    result.error.clear();
    return result;
}

Animation::RenderState BuildEditorStateRenderState(const EditorState& state)
{
    return BuildAnimation(state);
}
