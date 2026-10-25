#include "CompositeFormalRenderer.h"

#include "Animation/AnimationRuntime.h"
#include "AboveBelowMean.h"
#include "AviUtlRenderBackend.h"
#include "BarChart.h"
#include "BarPresentation.h"
#include "BoxPlotChart.h"
#include "ChartRenderer.h"
#include "ColorRule.h"
#include "CompositeFormalLayout.h"
#include "CompositeFormalState.h"
#include "CurveLayer.h"
#include "CurvePresentation.h"
#include "DataPoint.h"
#include "DataTransform.h"
#include "DistributionCurve.h"
#include "FunctionRuntime.h"
#include "HeatmapChart.h"
#include "HeatmapMatrixLayout.h"
#include "LineChart.h"
#include "NormalDistributionChart.h"
#include "ObservationStyle.h"
#include "PolarChart.h"
#include "ReferenceLine.h"
#include "RegressionPresentation.h"
#include "ResidualGeometry.h"
#include "ScatterChart.h"
#include "StandardDeviationBand.h"
#include "StatisticalOutlier.h"
#include "Statistics.h"
#include "XYDataModel.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace
{
struct RuntimeData
{
    bool valid = false;
    std::vector<DataPoint> raw;
    std::optional<DataModel::DataSeries> display;
    std::vector<ObservationStyle::ResolvedStyle> styles;
    std::vector<Color> colors;
    std::vector<float> statisticsValues;
    std::vector<double> xValues;
    std::vector<std::size_t> sourceIndices;
    DataModel::XLayoutMode xLayout = DataModel::XLayoutMode::Ordinal;
    ColorRules::ColorRuleState colorRule;
};

struct PreparedElement
{
    CompositeFormal::ElementViewport viewport;
    std::unique_ptr<Chart> chart;
    Animation::RenderState renderState;
};

Color PointColor(std::uint32_t color, int opacity = 100)
{
    Color result = Colors::FromInt(static_cast<int>(color));
    result.a = static_cast<float>((std::clamp)(opacity, 0, 100)) / 100.0f;
    return result;
}

bool Utf8ToWide(std::string_view value, std::wstring& output)
{
    output.clear();
    if (value.empty()) return true;
    const int required = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (required <= 0) return false;
    output.resize(static_cast<std::size_t>(required));
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), output.data(), required) == required;
}

bool DecodeUtf8(const CompositeTransport::VisualSnapshot& visual,
    std::wstring& xTitle, std::wstring& yTitle,
    std::wstring& functionDefinition, std::wstring& backgroundPath,
    std::wstring& rowLabels, std::wstring& columnLabels)
{
    std::string first, second;
    if (CompositeSemanticState::DecodeValidatedUtf8(
            visual.axisTitles, first, second) !=
            CompositeSemanticState::TextError::None ||
        !Utf8ToWide(first, xTitle) || !Utf8ToWide(second, yTitle))
        return false;
    if (CompositeSemanticState::DecodeValidatedUtf8(
            visual.functionDefinition, first) !=
            CompositeSemanticState::TextError::None ||
        !Utf8ToWide(first, functionDefinition))
        return false;
    if (CompositeSemanticState::DecodeValidatedUtf8(
            visual.backgroundPath, first) !=
            CompositeSemanticState::TextError::None ||
        !Utf8ToWide(first, backgroundPath))
        return false;
    if (CompositeSemanticState::DecodeValidatedUtf8(
            visual.heatmapLabels, first, second) !=
            CompositeSemanticState::TextError::None ||
        !Utf8ToWide(first, rowLabels) || !Utf8ToWide(second, columnLabels))
        return false;
    return true;
}

RuntimeData BuildRuntimeData(const CompositeTransport::VisualSnapshot& visual,
    ChartType chartType)
{
    RuntimeData result;
    result.raw.reserve(visual.valueCount);
    std::vector<double> yValues;
    yValues.reserve(visual.valueCount);
    for (std::size_t index = 0; index < visual.valueCount; ++index)
    {
        const auto& point = visual.values[index];
        const std::uint32_t color = ColorRules::UnpackColor(
            point.packedColorOpacity);
        const int opacity = ColorRules::UnpackOpacity(point.packedColorOpacity);
        result.raw.push_back({point.value, color, opacity});
        yValues.push_back(point.value);
    }
    result.colorRule.mode = static_cast<ColorRules::ColorMode>(visual.colorMode);
    result.colorRule.unifiedColor = visual.unifiedColor;
    result.colorRule.palette = visual.palette;
    result.colorRule.gradientStartColor = visual.gradientStartColor;
    result.colorRule.gradientEndColor = visual.gradientEndColor;
    ColorRules::OpacityRuleState opacityRule;
    opacityRule.mode = static_cast<ColorRules::OpacityMode>(visual.opacityMode);
    opacityRule.unifiedOpacity = static_cast<int>(visual.unifiedOpacity);
    opacityRule.indexStartOpacity = static_cast<int>(visual.indexStartOpacity);
    opacityRule.indexEndOpacity = static_cast<int>(visual.indexEndOpacity);
    opacityRule.valueMinOpacity = static_cast<int>(visual.valueMinOpacity);
    opacityRule.valueMaxOpacity = static_cast<int>(visual.valueMaxOpacity);
    opacityRule.centerOpacity = static_cast<int>(visual.centerOpacity);
    opacityRule.edgeOpacity = static_cast<int>(visual.edgeOpacity);

    const bool xyChart = chartType == ChartType::Line ||
        chartType == ChartType::Scatter;
    std::optional<DataModel::DataSeries> source;
    if (xyChart && visual.xMode == 1 && visual.xData.count == yValues.size())
    {
        source = DataModel::BuildXYDataSeries(
            std::span<const double>(visual.xData.values,
                static_cast<std::size_t>(visual.xData.count)), yValues);
        if (source) result.xLayout = DataModel::XLayoutMode::Numeric;
    }
    if (!source) source = DataModel::BuildOrdinalDataSeries(yValues);
    if (!source) return result;
    const auto transformed = DataTransform::BuildDisplayDataSeries(*source,
        DataTransform::ValueModeFromHostValue(visual.valueMode),
        static_cast<int>(chartType));
    if (!transformed.valid) return result;
    result.display = transformed.series;
    result.sourceIndices = transformed.sourceIndices;
    if (!ObservationStyle::BuildDisplayStyles(result.colorRule, opacityRule,
            result.raw, result.display->points.size(), transformed.sourceIndices,
            result.styles))
        return result;
    result.colors.reserve(result.styles.size());
    for (const auto& style : result.styles)
        result.colors.push_back(PointColor(style.color, style.opacity));
    result.statisticsValues = DataModel::ProjectYValuesToFloat(*result.display);
    result.xValues.reserve(result.display->points.size());
    for (const auto& point : result.display->points)
        result.xValues.push_back(point.x);
    result.valid = result.colors.size() == result.display->points.size();
    return result;
}

void ConfigureBaseChart(Chart& chart,
    const CompositeTransport::VisualSnapshot& visual,
    int logicalWidth, int logicalHeight, const std::wstring& backgroundPath)
{
    constexpr float margin = 32.0f;
    const float chartWidth = (std::max)(1.0f,
        static_cast<float>(logicalWidth) - margin * 2.0f);
    const float chartHeight = (std::max)(1.0f,
        static_cast<float>(logicalHeight) - margin * 2.0f);
    chart.SetPosition(-chartWidth * 0.5f, -chartHeight * 0.5f);
    chart.SetSize(chartWidth, chartHeight);
    ChartBackground& background = chart.GetBackground();
    background.SetVisible(true);
    background.SetFillColor(Colors::FromInt(visual.backgroundColor));
    background.SetOpacity(static_cast<int>(visual.backgroundOpacity));
    background.SetBorderColor(Colors::FromInt(visual.backgroundBorderColor));
    background.SetBorderThickness(static_cast<float>(
        visual.backgroundBorderThickness));
    background.SetBorderOpacity(static_cast<int>(
        visual.backgroundBorderOpacity));
    const int mode = (std::clamp)(visual.backgroundImage.fitMode, 0, 3);
    chart.SetBackgroundImage(visual.backgroundImage.enabled != 0,
        backgroundPath, static_cast<BackgroundImageFitMode>(mode),
        visual.backgroundImage.opacity, visual.backgroundImage.scale);
}

template<typename T>
void ConfigureCartesian(T& chart,
    const CompositeTransport::VisualSnapshot& visual,
    const std::wstring& xTitle, const std::wstring& yTitle)
{
    chart.SetGridVisible(visual.gridVisible != 0);
    chart.SetGridColor(Colors::FromInt(visual.gridColor));
    chart.SetGridRows(static_cast<int>(visual.gridRows));
    chart.SetGridColumns(static_cast<int>(visual.gridColumns));
    chart.SetGridThickness(static_cast<float>(visual.gridThickness));
    chart.SetGridOpacity(static_cast<int>(visual.gridOpacity));
    AxisPresentationStyle axis;
    axis.showXAxis = visual.axis.showXAxis != 0;
    axis.showYAxis = visual.axis.showYAxis != 0;
    axis.showXTicks = visual.axis.showXAxisTicks != 0;
    axis.showYTicks = visual.axis.showYAxisTicks != 0;
    axis.showXLabels = visual.axis.showXAxisLabels != 0;
    axis.showYLabels = visual.axis.showYAxisLabels != 0;
    axis.followAxisColorForLabels = visual.axis.labelColorMode == 0;
    axis.followAxisColorForTitles = visual.axis.titleColorMode == 0;
    axis.axisColor = visual.axis.axisColor;
    axis.labelColor = visual.axis.labelColor;
    axis.titleColor = visual.axis.titleColor;
    axis.axisWidth = static_cast<float>(visual.axis.width);
    axis.axisOpacity = static_cast<float>(visual.axis.opacity);
    axis.tickLength = static_cast<float>(visual.axis.tickLength);
    axis.labelSize = static_cast<float>(visual.axis.labelSize);
    axis.titleSize = static_cast<float>(visual.axis.titleSize);
    axis.xPosition = static_cast<XAxisPosition>(visual.axis.xPosition);
    axis.yPosition = static_cast<YAxisPosition>(visual.axis.yPosition);
    axis.xCustomValue = visual.axis.xCustomValue;
    axis.yCustomValue = visual.axis.yCustomValue;
    axis.titlePosition = static_cast<AxisTitlePosition>(
        visual.axis.titlePosition);
    chart.SetAxisPresentationStyle(SanitizeAxisPresentationStyle(axis));
    chart.SetAxisTitles(visual.axis.xTitleEnabled != 0, xTitle,
        visual.axis.yTitleEnabled != 0, yTitle);
}

ReferenceLine BuildMeanLine(const CompositeSemanticState::MeanState& state,
    const StatisticsSummary& statistics)
{
    ReferenceLine result;
    result.enabled = state.enabled != 0 && statistics.count != 0 &&
        std::isfinite(statistics.mean);
    result.source = ReferenceLineSource::Mean;
    result.orientation = ReferenceLineOrientation::Horizontal;
    result.color = PointColor(state.color);
    result.width = static_cast<float>(state.width);
    result.opacity = static_cast<float>(state.opacity / 100.0);
    result.color.a = result.opacity;
    result.style = ReferenceLineStyleFromFilterValue(state.style);
    result.value = static_cast<float>(statistics.mean);
    return result;
}

AboveBelowMeanStyle BuildAboveBelow(
    const CompositeSemanticState::MeanState& state,
    const RuntimeData& data, const StatisticsSummary& statistics)
{
    AboveBelowMeanStyle result;
    result.enabled = state.aboveBelowEnabled != 0 &&
        data.colorRule.mode == ColorRules::ColorMode::Unified &&
        statistics.count != 0 && std::isfinite(statistics.mean);
    result.mean = static_cast<float>(statistics.mean);
    result.aboveColor = PointColor(state.aboveColor);
    result.belowColor = PointColor(state.belowColor);
    return result;
}

CurveResult BuildCurve(const CompositeSemanticState::CurveState& state,
    const RuntimeData& data)
{
    if (state.enabled == 0 || !data.display) return {};
    CurveRequest request;
    request.sampleCount = 128;
    request.fitMode = state.fitMode == 1 ? CurveFitMode::Manual :
        CurveFitMode::Automatic;
    request.manualCoefficients.assign(state.coefficients.begin(),
        state.coefficients.end());
    request.polynomialDegree = state.polynomialDegree;
    request.movingAverageWindow = state.movingAverageWindow > 0 ?
        static_cast<std::size_t>(state.movingAverageWindow) : 0u;
    switch (state.model)
    {
    case 1: request.source = CurveSourceKind::DataFit;
        request.model = CurveModelKind::Linear; break;
    case 2: request.source = CurveSourceKind::DataFit;
        request.model = CurveModelKind::Polynomial; break;
    case 3: request.source = CurveSourceKind::Smoothing;
        request.model = CurveModelKind::MovingAverage; break;
    default: request.model = CurveModelKind::None; break;
    }
    return BuildCurveLayer(*data.display, request);
}

CurveStyle BuildCurveStyle(const CompositeSemanticState::CurveState& state)
{
    return {state.color, state.width, state.opacity};
}

CurveModelInfoOptions BuildCurveInfo(
    const CompositeSemanticState::CurveState& state)
{
    CurveModelInfoOptions result;
    result.showEquation = state.showEquation != 0;
    result.showRSquared = state.showRSquared != 0;
    result.showAdjustedRSquared = state.showAdjustedRSquared != 0;
    result.position = static_cast<CurveModelInfoPosition>(
        (std::clamp)(state.infoPosition, 0, 3));
    result.fontSize = static_cast<float>(state.infoSize);
    return result;
}

bool ConfigureFunction(Chart& chart,
    const CompositeTransport::VisualSnapshot& visual,
    ChartType chartType, const std::wstring& definition)
{
    if (visual.function.enabled == 0) return true;
    if (chartType != ChartType::Line && chartType != ChartType::Scatter)
        return false;
    FunctionRuntimeRequest request;
    request.enabled = true;
    request.inputMode = visual.function.inputMode == 1 ?
        FunctionInputMode::Piecewise : visual.function.inputMode == 2 ?
        FunctionInputMode::RelationSystem : FunctionInputMode::Expression;
    if (request.inputMode == FunctionInputMode::Piecewise)
    {
        if (!DeserializePiecewiseDefinition(definition, request.piecewise))
            return false;
    }
    else if (request.inputMode == FunctionInputMode::RelationSystem)
    {
        Mathematics::RelationSystem loaded;
        if (!Mathematics::DeserializeRelationSystem(definition, loaded))
            return false;
        request.relationSystem = std::move(loaded);
    }
    else request.expression = definition;
    request.outputRange.enabled = visual.function.outputRangeEnabled != 0;
    request.outputRange.hasMinimum = visual.function.outputHasMinimum != 0;
    request.outputRange.minimum = visual.function.outputMin;
    request.outputRange.minimumInclusive =
        visual.function.outputMinimumInclusive != 0;
    request.outputRange.hasMaximum = visual.function.outputHasMaximum != 0;
    request.outputRange.maximum = visual.function.outputMax;
    request.outputRange.maximumInclusive =
        visual.function.outputMaximumInclusive != 0;
    request.sampling.xMin = visual.function.xMin;
    request.sampling.xMax = visual.function.xMax;
    FunctionRuntimeCache cache;
    const auto& runtime = cache.Resolve(request);
    if (runtime.status != FunctionRuntimeStatus::Ready) return false;
    FunctionLayerStyle style;
    style.color = visual.function.color;
    style.width = visual.function.width;
    style.opacity = visual.function.opacity;
    FunctionAsymptoteStyle asymptote;
    asymptote.enabled = visual.function.showAsymptotes != 0;
    asymptote.color = visual.function.asymptoteColor;
    asymptote.width = visual.function.asymptoteWidth;
    asymptote.opacity = visual.function.asymptoteOpacity;
    FunctionViewportSettings viewport;
    viewport.mode = static_cast<FunctionViewportMode>((std::clamp)(
        visual.function.viewportMode, 0, 3));
    viewport.manualMinimum = visual.function.viewportYMin;
    viewport.manualMaximum = visual.function.viewportYMax;
    if (auto* line = dynamic_cast<LineChart*>(&chart))
    {
        line->SetFunctionViewport(viewport);
        line->SetFunctionOverlay(runtime.sample.geometry, style, asymptote,
            definition, request.sampling.xMin, request.sampling.xMax);
    }
    else if (auto* scatter = dynamic_cast<ScatterChart*>(&chart))
    {
        scatter->SetFunctionViewport(viewport);
        scatter->SetFunctionOverlay(runtime.sample.geometry, style, asymptote,
            definition, request.sampling.xMin, request.sampling.xMax);
    }
    return true;
}

std::unique_ptr<Chart> BuildChart(
    const CompositeTransport::VisualSnapshot& visual,
    int logicalWidth, int logicalHeight)
{
    ChartType chartType{};
    if (!TryGetSupportedChartType(visual.chartType, chartType)) return nullptr;
    std::wstring xTitle, yTitle, functionDefinition, backgroundPath;
    std::wstring rowLabels, columnLabels;
    if (!DecodeUtf8(visual, xTitle, yTitle, functionDefinition,
            backgroundPath, rowLabels, columnLabels))
        return nullptr;
    RuntimeData data = BuildRuntimeData(visual, chartType);
    if (!data.valid && chartType != ChartType::Heatmap) return nullptr;
    const StatisticsSummary statistics =
        CalculateStatisticsSummary(data.statisticsValues);
    std::unique_ptr<Chart> chart;

    switch (chartType)
    {
    case ChartType::Bar:
    {
        auto value = std::make_unique<BarChart>();
        const auto& state = visual.chartState.bar;
        ConfigureBaseChart(*value, visual, logicalWidth, logicalHeight,
            backgroundPath);
        value->SetSeriesWidth(static_cast<float>(state.width));
        const auto colorMode = BarPresentation::BarColorModeFromHostValue(
            state.colorMode);
        const auto baseline = BarPresentation::BuildBarBaseline(*data.display,
            BarPresentation::BaselineModeFromHostValue(state.baselineMode),
            state.customBaseline);
        std::vector<BarPresentation::ResolvedBarStyle> sourceStyles;
        for (const auto& style : data.styles)
            sourceStyles.push_back({style.color, style.opacity});
        const auto styles = BarPresentation::BuildResolvedBarStyles(
            *data.display, baseline, colorMode, sourceStyles,
            state.positiveColor, state.negativeColor);
        if (!baseline.valid || styles.size() != data.display->points.size())
            return nullptr;
        for (std::size_t index = 0; index < styles.size(); ++index)
            value->AddValue(static_cast<float>(data.display->points[index].y),
                PointColor(styles[index].color, styles[index].opacity));
        value->SetBaselineValues(baseline.baselineValues);
        value->SetSeriesColor(PointColor(visual.seriesColor));
        value->SetBarSpacing(static_cast<float>(state.spacing));
        value->SetRevealMode(static_cast<RevealMode>((std::clamp)(
            state.revealMode, 0, 1)));
        value->SetMeanLine(BuildMeanLine(state.mean, statistics));
        auto above = BuildAboveBelow(state.mean, data, statistics);
        if (colorMode != BarPresentation::BarColorMode::Series)
            above.enabled = false;
        value->SetAboveBelowMeanStyle(above);
        ConfigureCartesian(*value, visual, xTitle, yTitle);
        chart = std::move(value);
        break;
    }
    case ChartType::Line:
    {
        auto value = std::make_unique<LineChart>();
        const auto& state = visual.chartState.line;
        ConfigureBaseChart(*value, visual, logicalWidth, logicalHeight,
            backgroundPath);
        value->SetSeriesWidth(static_cast<float>(visual.seriesWidth));
        value->SetDataSeries(*data.display, data.colors, data.xLayout);
        std::vector<std::uint8_t> segmentStarts(data.display->points.size(), 0);
        if (!segmentStarts.empty()) segmentStarts[0] = 1;
        if (data.sourceIndices.size() == segmentStarts.size())
            for (std::size_t index = 0; index < segmentStarts.size(); ++index)
            {
                const std::size_t sourceIndex = data.sourceIndices[index];
                if (sourceIndex < visual.valueCount)
                    segmentStarts[index] = visual.segmentStarts[sourceIndex];
            }
        value->SetSegmentStarts(segmentStarts);
        value->SetSeriesColor(PointColor(visual.seriesColor));
        value->SetLineStyle(static_cast<LineStyle>((std::clamp)(
            state.lineStyle, 0, 2)));
        value->SetMarkerVisible(visual.markerVisible != 0);
        value->SetMarkerShape(static_cast<MarkerShape>((std::clamp)(
            visual.markerShape, 0, 3)));
        value->SetMarkerSize(static_cast<float>(visual.markerSize));
        value->SetMarkerColor(PointColor(visual.markerColor));
        value->SetMeanLine(BuildMeanLine(state.mean, statistics));
        const auto above = BuildAboveBelow(state.mean, data, statistics);
        value->SetAboveBelowMeanStyle(above);
        MeanDifferenceAreaStyle area;
        area.enabled = state.mean.areaEnabled != 0 && above.enabled;
        area.opacity = static_cast<float>(state.mean.areaOpacity / 100.0);
        value->SetMeanDifferenceAreaStyle(area);
        const auto deviation = CalculateStandardDeviation(data.statisticsValues,
            StandardDeviationModeFromValue(state.sdMode), state.sdMultiplier);
        const auto interval = BuildGlobalStandardDeviationInterval(deviation);
        StandardDeviationBandStyle band;
        band.enabled = ShouldEnableStandardDeviationBand(state.sdEnabled != 0,
            deviation.valid, interval.valid);
        band.fillColor = PointColor(state.sdBandColor);
        band.opacity = NormalizeStandardDeviationBandOpacity(state.sdBandOpacity);
        band.boundaryLinesEnabled = state.sdBoundaryEnabled != 0;
        band.boundaryColor = PointColor(state.sdBoundaryColor);
        band.boundaryWidth = static_cast<float>(state.sdBoundaryWidth);
        band.boundaryStyle = ReferenceLineStyleFromFilterValue(
            state.sdBoundaryStyle);
        value->SetStandardDeviationBand(interval, band);
        value->SetCurveOverlay(BuildCurve(state.curve, data),
            BuildCurveStyle(state.curve), BuildCurveInfo(state.curve));
        ConfigureCartesian(*value, visual, xTitle, yTitle);
        chart = std::move(value);
        break;
    }
    case ChartType::Scatter:
    {
        auto value = std::make_unique<ScatterChart>();
        const auto& state = visual.chartState.scatter;
        ConfigureBaseChart(*value, visual, logicalWidth, logicalHeight,
            backgroundPath);
        value->SetSeriesWidth(static_cast<float>(visual.seriesWidth));
        value->SetDataSeries(*data.display, data.colors, data.xLayout);
        value->SetSeriesColor(PointColor(visual.seriesColor));
        value->SetMarkerVisible(visual.markerVisible != 0);
        value->SetMarkerShape(static_cast<MarkerShape>((std::clamp)(
            visual.markerShape, 0, 3)));
        value->SetMarkerSize(static_cast<float>(visual.markerSize));
        value->SetMarkerColor(PointColor(visual.markerColor));
        value->SetMeanLine(BuildMeanLine(state.mean, statistics));
        const auto regression = CalculateLinearRegression(data.xValues,
            data.statisticsValues);
        RegressionLineStyle regressionStyle;
        regressionStyle.enabled = state.regressionEnabled != 0;
        regressionStyle.color = PointColor(state.regressionColor);
        regressionStyle.width = static_cast<float>(state.regressionWidth);
        regressionStyle.opacity = static_cast<float>(state.regressionOpacity / 100.0);
        regressionStyle.color.a = regressionStyle.opacity;
        regressionStyle.style = ReferenceLineStyleFromFilterValue(
            state.regressionStyle);
        regressionStyle.showEquation = state.formulaEnabled != 0;
        regressionStyle.showRSquared = state.rSquaredEnabled != 0;
        value->SetRegression(regression, regressionStyle);
        const auto presentation = BuildRegressionPresentationState(regression,
            state.residualThreshold, data.statisticsValues.size());
        RegressionResidualBandStyle residualBand;
        residualBand.enabled = state.regressionEnabled != 0 &&
            state.residualBandEnabled != 0 && presentation.residualSpread.valid;
        residualBand.color = PointColor(state.residualBandColor);
        residualBand.opacity = static_cast<float>(state.residualBandOpacity / 100.0);
        value->SetRegressionResidualBand(presentation.residualSpread,
            state.residualThreshold, residualBand);
        std::vector<bool> regressionOutliers(data.statisticsValues.size(), false);
        if (state.regressionEnabled != 0 && state.residualOutlierEnabled != 0)
            regressionOutliers = presentation.outlierFlags;
        value->SetRegressionOutlierHighlighting(regressionOutliers,
            PointColor(state.outlierColor));
        ResidualLineStyle residualStyle;
        residualStyle.enabled = ShouldEnableResidualLines(
            state.regressionEnabled != 0, state.residualEnabled != 0,
            regression.valid);
        residualStyle.color = PointColor(state.residualColor);
        residualStyle.width = static_cast<float>(state.residualWidth);
        residualStyle.opacity = NormalizeResidualLineOpacity(state.residualOpacity);
        residualStyle.style = ReferenceLineStyleFromFilterValue(state.residualStyle);
        value->SetResidualLines(residualStyle.enabled ? BuildResidualSegments(
            data.xValues, data.statisticsValues, regression) :
            std::vector<ResidualSegment>{}, residualStyle);
        const auto outliers = DetectOutliers(data.statisticsValues,
            OutlierDetectionModeFromFilterValue(state.outlierMode),
            static_cast<float>(state.iqrThreshold),
            static_cast<float>(state.zThreshold));
        ScatterOutlierStyle outlierStyle;
        outlierStyle.color = PointColor(state.outlierColor);
        outlierStyle.size = static_cast<float>(state.outlierSize);
        outlierStyle.overrideColor = data.colorRule.mode ==
            ColorRules::ColorMode::Unified;
        value->SetOutlierHighlighting(outliers, outlierStyle);
        value->SetCurveOverlay(BuildCurve(state.curve, data),
            BuildCurveStyle(state.curve), BuildCurveInfo(state.curve));
        ConfigureCartesian(*value, visual, xTitle, yTitle);
        chart = std::move(value);
        break;
    }
    case ChartType::Polar:
    {
        auto value = std::make_unique<PolarChart>();
        const auto& state = visual.chartState.polar;
        ConfigureBaseChart(*value, visual, logicalWidth, logicalHeight,
            backgroundPath);
        value->SetSeriesWidth(static_cast<float>(visual.seriesWidth));
        for (std::size_t index = 0; index < data.display->points.size(); ++index)
            value->AddValue(static_cast<float>(data.display->points[index].y),
                data.colors[index]);
        value->SetSeriesColor(PointColor(visual.seriesColor));
        value->SetStyle(static_cast<PolarStyle>((std::clamp)(state.style, 0, 1)));
        value->SetStartAngleDegrees(static_cast<float>(state.startAngle));
        value->SetDirection(static_cast<PolarDirection>((std::clamp)(
            state.direction, 0, 1)));
        value->SetInnerRadiusRatio(static_cast<float>(state.innerRadius) / 100.0f);
        value->SetSliceBorderEnabled(state.borderEnabled != 0);
        value->SetSliceBorderColor(PointColor(state.borderColor));
        value->SetSliceBorderWidth(static_cast<float>(state.borderWidth));
        chart = std::move(value);
        break;
    }
    case ChartType::BoxPlot:
    {
        auto value = std::make_unique<BoxPlotChart>();
        const auto& state = visual.chartState.boxPlot;
        ConfigureBaseChart(*value, visual, logicalWidth, logicalHeight,
            backgroundPath);
        std::vector<float> rawValues;
        rawValues.reserve(visual.valueCount);
        for (std::size_t index = 0; index < visual.valueCount; ++index)
            rawValues.push_back(visual.values[index].value);
        value->SetValues(rawValues);
        value->SetWhiskerMode(static_cast<BoxWhiskerMode>((std::clamp)(
            state.whiskerMode, 0, 1)));
        value->SetHorizontal(state.orientation == 1);
        value->SetBoxWidth(static_cast<float>(state.boxWidth));
        value->SetStyle(PointColor(state.fillColor),
            static_cast<int>(state.fillOpacity), PointColor(state.borderColor),
            static_cast<float>(state.borderWidth), PointColor(state.medianColor),
            static_cast<float>(state.medianWidth), PointColor(state.whiskerColor),
            static_cast<float>(state.whiskerWidth), static_cast<float>(state.capSize));
        chart = std::move(value);
        break;
    }
    case ChartType::Heatmap:
    {
        auto value = std::make_unique<HeatmapChart>();
        ConfigureBaseChart(*value, visual, logicalWidth, logicalHeight,
            backgroundPath);
        std::vector<double> rawValues;
        rawValues.reserve(visual.valueCount);
        for (std::size_t index = 0; index < visual.valueCount; ++index)
            rawValues.push_back(visual.values[index].value);
        const auto matrix = MaterializeHeatmapMatrixManual(rawValues,
            static_cast<std::size_t>(visual.heatmapRows),
            static_cast<std::size_t>(visual.heatmapColumns),
            visual.heatmapDefaultValue);
        if (!matrix.valid) return nullptr;
        value->SetMatrix(matrix.matrix);
        value->SetGradientColors(PointColor(visual.heatmapLowColor),
            PointColor(visual.heatmapHighColor));
        value->SetCellSpacing(visual.heatmapCellSpacing);
        HeatmapLabels labels;
        labels.rowLabels = ParseHeatmapCategoryLabels(rowLabels,
            matrix.rows, L'R');
        labels.columnLabels = ParseHeatmapCategoryLabels(columnLabels,
            matrix.columns, L'C');
        value->SetLabels(std::move(labels));
        value->SetPresentation(visual.heatmapValueLabelsEnabled != 0,
            visual.heatmapValueLabelColor,
            static_cast<float>(visual.heatmapValueLabelSize),
            visual.heatmapCategoryLabelsEnabled != 0,
            visual.heatmapLegendEnabled != 0,
            static_cast<HeatmapLabelTiming>((std::clamp)(
                visual.heatmapLabelTiming, 0, 1)));
        value->SetReveal(static_cast<HeatmapRevealPattern>((std::clamp)(
            visual.heatmapRevealPattern, 0, 2)),
            static_cast<HeatmapRevealTiming>((std::clamp)(
                visual.heatmapRevealTiming, 0, 1)));
        chart = std::move(value);
        break;
    }
    case ChartType::NormalDistribution:
    {
        auto value = std::make_unique<NormalDistributionChart>();
        const auto& state = visual.chartState.distribution;
        ConfigureBaseChart(*value, visual, logicalWidth, logicalHeight,
            backgroundPath);
        const auto models = BuildDistributionFitModels(data.statisticsValues,
            StandardDeviationModeFromValue(state.standardDeviationMode),
            state.kdeBandwidthMode == 1 ? KernelDensityBandwidthMode::Explicit :
                KernelDensityBandwidthMode::AutomaticSilverman,
            state.kdeBandwidth, state.extent);
        value->SetParameters(models.normalParameters);
        value->SetKernelDensityEstimate(models.kdeEstimate);
        value->SetDistributionDisplayMode(static_cast<DistributionDisplayMode>(
            (std::clamp)(state.fitMode, 0, 2)));
        NormalDistributionStyle style;
        style.extent = state.extent;
        style.curveColor = state.curveColor;
        style.curveWidth = static_cast<float>(state.curveWidth);
        style.baselineEnabled = state.baselineEnabled != 0;
        style.baselineColor = state.baselineColor;
        style.baselineWidth = static_cast<float>(state.baselineWidth);
        style.meanLineEnabled = state.meanEnabled != 0;
        style.meanLineColor = state.meanColor;
        style.meanLineWidth = static_cast<float>(state.meanWidth);
        style.sigmaBoundariesEnabled = state.sigmaEnabled != 0;
        style.sigmaBoundaryColor = state.sigmaColor;
        style.sigmaBoundaryWidth = static_cast<float>(state.sigmaWidth);
        style.intervalFillEnabled = state.fillEnabled != 0;
        style.intervalColor = state.fillColor;
        style.intervalOpacity = static_cast<float>(state.fillOpacity);
        style.sigmaLabelsEnabled = state.sigmaLabels != 0;
        style.percentageLabelsEnabled = state.percentageLabels != 0;
        style.percentageDisplay = static_cast<DistributionPercentageDisplayMode>(
            (std::clamp)(state.percentageMode, 0, 1));
        value->SetStyle(style);
        KdeDistributionStyle kde;
        kde.curveColor = state.kdeCurveColor;
        kde.curveWidth = static_cast<float>(state.kdeCurveWidth);
        kde.quantileRegionsEnabled = state.kdeRegionsEnabled != 0;
        kde.quantileRegion = static_cast<KdeQuantileRegionSelection>(
            (std::clamp)(state.kdeRegionSelection, 0, 1));
        kde.quantileBoundariesEnabled = state.kdeBoundariesEnabled != 0;
        kde.quantileLabelsEnabled = state.kdeLabelsEnabled != 0;
        kde.regionColor = state.kdeRegionColor;
        kde.regionOpacity = static_cast<float>(state.kdeRegionOpacity);
        value->SetKdeStyle(kde);
        chart = std::move(value);
        break;
    }
    }
    if (!chart) return nullptr;
    if (!ConfigureFunction(*chart, visual, chartType, functionDefinition))
        return nullptr;
    return chart;
}

Animation::RenderState BuildElementRenderState(
    const CompositeTransport::VisualSnapshot& visual, float hostProgress)
{
    return Animation::BuildRenderState(
        CompositeFormal::BuildAnimationSettings(visual, hostProgress));
}
}

bool CompositeFormal::Render(FILTER_PROC_VIDEO* video,
    const CompositeTransport::Snapshot& snapshot,
    int outputWidth, int outputHeight, float hostProgress)
{
    const RenderPlan plan = BuildRenderPlan(snapshot, outputWidth, outputHeight);
    if (!plan.valid || video == nullptr) return false;
    std::vector<PreparedElement> prepared;
    prepared.reserve(plan.elements.size());
    for (const auto& viewport : plan.elements)
    {
        const auto& visual = snapshot.elements[viewport.elementIndex].visual;
        auto chart = BuildChart(visual, viewport.logicalWidth,
            viewport.logicalHeight);
        if (!chart) return false;
        prepared.push_back({viewport, std::move(chart),
            BuildElementRenderState(visual, hostProgress)});
    }

    AviUtlRenderBackend canvasBackend(video, outputWidth, outputHeight);
    if (!canvasBackend.IsReady()) return false;
    video->set_default_anchor(outputWidth, outputHeight);
    std::vector<std::unique_ptr<AviUtlRenderBackend>> backends;
    backends.reserve(prepared.size());
    for (const auto& element : prepared)
    {
        AviUtlRenderBackend::Viewport viewport{
            outputWidth, outputHeight,
            element.viewport.outputX, element.viewport.outputY,
            element.viewport.outputWidth, element.viewport.outputHeight,
            false, true};
        auto backend = std::make_unique<AviUtlRenderBackend>(video,
            element.viewport.logicalWidth, element.viewport.logicalHeight,
            viewport);
        if (!backend->IsReady()) return false;
        backends.push_back(std::move(backend));
    }
    for (std::size_t index = 0; index < prepared.size(); ++index)
    {
        ChartRenderer renderer(backends[index].get());
        renderer.SetRenderState(prepared[index].renderState);
        prepared[index].chart->Draw(renderer);
    }
    return true;
}
