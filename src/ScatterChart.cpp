#include <windows.h>
#include <algorithm>
#include <cmath>
#include <utility>
#include "ScatterChart.h"
#include "ExplicitXAxisLabels.h"
#include "NumericYAxis.h"
#include "ChartRenderer.h"
#include "ReferenceLineRenderer.h"
#include "LineClipping.h"
#include "LineRenderer.h"
#include "Statistics.h"
#include "CurveRenderer.h"
#include "FunctionCurveRenderer.h"
#include "FunctionAnalysisRenderer.h"
#include "RegressionPresentation.h"
#include "TextRenderer.h"
#include "Animation/AnimationCapabilities.h"

ScatterChart::ScatterChart()
{
    padding = WithNumericYAxisLabelMargin(padding);
    grid = std::make_shared<Grid>();
    xAxis = std::make_shared<Axis>();
    yAxis = std::make_shared<Axis>();

    AddComponent(grid);
    AddComponent(xAxis);
    AddComponent(yAxis);
}

Grid& ScatterChart::GetGrid()
{
    return *grid;
}

Axis& ScatterChart::GetXAxis()
{
    return *xAxis;
}

Axis& ScatterChart::GetYAxis()
{
    return *yAxis;
}

Scale& ScatterChart::GetScale()
{
    return scale;
}

const Scale& ScatterChart::GetScale() const
{
    return scale;
}

void ScatterChart::SetSeriesColor(const Color& color)
{
    series.SetColor(color);
}

void ScatterChart::SetSeriesWidth(float width)
{
    // Scatter chart ignores line width; marker sizing is controlled by the Marker filters.
    (void)width;
}

void ScatterChart::SetMarkerVisible(bool visible)
{
    markerVisible = visible;
}

void ScatterChart::SetMarkerShape(MarkerShape shape)
{
    markerShape = shape;
}

void ScatterChart::SetMarkerSize(float size)
{
    markerSize = size;
}

void ScatterChart::SetMarkerColor(const Color& color)
{
    markerColor = color;
}
void ScatterChart::SetRegression(const LinearRegressionResult& value, const RegressionLineStyle& style)
{
    regression = value;
    regressionStyle = style;
}
void ScatterChart::SetRegressionResidualBand(const ResidualSpreadResult& spread,
    double multiplier, const RegressionResidualBandStyle& style)
{
    regressionResidualSpread = spread;
    regressionResidualMultiplier = multiplier;
    regressionResidualBandStyle = style;
}
void ScatterChart::SetRegressionOutlierHighlighting(const std::vector<bool>& outliers,
    const Color& color)
{
    regressionOutlierFlags = outliers;
    regressionOutlierColor = color;
}
void ScatterChart::SetResidualLines(const std::vector<ResidualSegment>& segments, const ResidualLineStyle& style)
{
    residualSegments = segments;
    residualLineStyle = style;
}
void ScatterChart::SetOutlierHighlighting(const std::vector<bool>& outliers, const ScatterOutlierStyle& style)
{
    outlierFlags = outliers;
    outlierStyle = style;
}
void ScatterChart::SetMeanLine(const ReferenceLine& line)
{
    meanLine = line;
}
void ScatterChart::SetCurveOverlay(const CurveResult& curve, const CurveStyle& style,
    const CurveModelInfoOptions& info)
{
    curveOverlay = curve;
    curveStyle = style;
    curveInfo = info;
}
void ScatterChart::SetFunctionOverlay(const FunctionSampling::FunctionCurveGeometry& geometry,
    const FunctionLayerStyle& style, const FunctionAsymptoteStyle& asymptoteStyle,
    std::wstring expression, double minimumX, double maximumX)
{
    functionGeometry = geometry;
    functionStyle = style;
    functionAsymptoteStyle = asymptoteStyle;
    functionExpression = std::move(expression);
    functionXMinimum = minimumX;
    functionXMaximum = maximumX;
}

void ScatterChart::SetFunctionViewport(const FunctionViewportSettings& settings)
{
    functionViewport = settings;
}

void ScatterChart::SetFunctionAnalysis(const MathematicalAnalysisState& state,
    const MathematicalAnalysisResult& result)
{
    functionAnalysis = state;
    functionAnalysisResult = result;
}

void ScatterChart::AddValue(float value)
{
    hasDataSeries = false;
    series.Add(value);
}

void ScatterChart::AddValue(float value, const Color& color)
{
    hasDataSeries = false;
    series.Add(value, color);
}

void ScatterChart::SetDataSeries(const DataModel::DataSeries& data, const std::vector<Color>& pointColors,
    DataModel::XLayoutMode mode)
{
    if (!DataModel::ValidateDataSeries(data)) return;
    dataSeries = data;
    xLayoutMode = mode;
    hasDataSeries = true;
    series.Clear();
    for (size_t index = 0; index < dataSeries.points.size(); ++index)
    {
        const float value = static_cast<float>(dataSeries.points[index].y);
        if (index < pointColors.size()) series.Add(value, pointColors[index]);
        else series.Add(value);
    }
}

void ScatterChart::SetSeries(const Series& newSeries)
{
    hasDataSeries = false;
    series = newSeries;
}

void ScatterChart::SetBackgroundVisible(bool visible)
{
    GetBackground().SetVisible(visible);
}

void ScatterChart::SetBackgroundColor(const Color& color)
{
    GetBackground().SetFillColor(color);
}

void ScatterChart::SetBackgroundOpacity(int opacity)
{
    GetBackground().SetOpacity(opacity);
}

void ScatterChart::SetBackgroundBorderColor(const Color& color)
{
    GetBackground().SetBorderColor(color);
}

void ScatterChart::SetBackgroundBorderThickness(float thickness)
{
    GetBackground().SetBorderThickness(thickness);
}

void ScatterChart::SetBackgroundBorderOpacity(int opacity)
{
    GetBackground().SetBorderOpacity(opacity);
}

void ScatterChart::SetGridVisible(bool visible)
{
    GetGrid().SetVisible(visible);
}

void ScatterChart::SetGridColor(const Color& color)
{
    GetGrid().SetColor(color);
}

void ScatterChart::SetGridRows(int rows)
{
    GetGrid().SetRows(rows);
}

void ScatterChart::SetGridColumns(int columns)
{
    GetGrid().SetColumns(columns);
}

void ScatterChart::SetGridThickness(float thickness)
{
    GetGrid().SetThickness(thickness);
}

void ScatterChart::SetGridOpacity(int opacity)
{
    GetGrid().SetOpacity(opacity);
}

void ScatterChart::SetAxisColor(const Color& color)
{
    GetXAxis().SetColor(color);
    GetYAxis().SetColor(color);
}

void ScatterChart::SetAxisThickness(float thickness)
{
    GetXAxis().SetThickness(thickness);
    GetYAxis().SetThickness(thickness);
}

void ScatterChart::SetAxisOpacity(int opacity)
{
    GetXAxis().SetOpacity(opacity);
    GetYAxis().SetOpacity(opacity);
}

void ScatterChart::LayoutComponents()
{
    grid->SetBounds(plotArea);
    BuildLayout();
    BuildPointLayout();
    const double xMinimum = xPlotLayout.domain.valid
        ? xPlotLayout.domain.minimum : 0.0;
    const double xMaximum = xPlotLayout.domain.valid
        ? xPlotLayout.domain.maximum : xMinimum;
    ConfigureAxisPlacement(*xAxis, *yAxis, scale.GetMinimum(),
        scale.GetMaximum(), xMinimum, xMaximum);
    BuildExplicitXAxisLayout();
}

void ScatterChart::BuildExplicitXAxisLayout()
{
    numericXAxisActive = false;
    DataModel::NumericXDomain domain;
    const bool functionNumericLayer = functionCartesianMapper.IsValid() &&
        (!functionGeometry.segments.empty() || !functionGeometry.asymptotes.empty());
    if (UsesExplicitNumericXAxis(hasDataSeries, xLayoutMode) &&
        xPlotLayout.valid && xPlotLayout.domain.valid &&
        (xPlotLayout.domain.hasSpan || !functionNumericLayer))
    {
        domain = xPlotLayout.domain;
        numericXAxisActive = true;
    }
    else if (functionNumericLayer)
    {
        domain = {functionCartesianMapper.x.minimum,
            functionCartesianMapper.x.maximum, true, true};
        numericXAxisActive = true;
    }
    if (!numericXAxisActive)
    {
        explicitXAxisLayout = {};
        xAxis->ClearNormalizedTickPositions();
        grid->ClearNormalizedVerticalLines();
        return;
    }

    explicitXAxisLayout = BuildVisibleExplicitXTicks(domain, 6);
    std::vector<float> positions;
    positions.reserve(explicitXAxisLayout.visibleTicks.size());
    for (const ExplicitXAxisTick& tick : explicitXAxisLayout.visibleTicks)
        positions.push_back(static_cast<float>(tick.normalizedPosition));
    xAxis->SetNormalizedTickPositions(positions);
    grid->SetNormalizedVerticalLines(positions);
}

void ScatterChart::BuildLayout()
{
    numericYAxisLayout = {};
    ticks.clear();
    ApplyNumericYAxisGeometry(numericYAxisLayout, *grid, *yAxis);
    const auto& values = series.GetValues();

    std::vector<double> dataValues(values.begin(), values.end());
    const auto viewport = BuildFunctionViewportDomain(dataValues,
        functionGeometry, functionViewport);
    if (!viewport.valid) return;
    const float minValue = static_cast<float>(viewport.minimum);
    const float maxValue = static_cast<float>(viewport.maximum);

    scale.SetRange(
        minValue,
        maxValue
    );

    scale.SetArea(
        plotArea.y,
        plotArea.height
    );

    numericYAxisLayout = BuildNumericYAxisTicks(
        scale, plotArea, (std::max)(2, grid->GetRows() + 1));
    ApplyNumericYAxisGeometry(numericYAxisLayout, *grid, *yAxis);
    for (const NumericYAxisTick& tick : numericYAxisLayout.visibleTicks)
        ticks.push_back(static_cast<float>(tick.value));
}

void ScatterChart::BuildPointLayout()
{
    pointLayouts.clear();
    functionCartesianMapper = BuildFunctionCartesianMapper(
        hasDataSeries ? &dataSeries : nullptr, xLayoutMode,
        functionXMinimum, functionXMaximum,
        scale.GetMinimum(), scale.GetMaximum(),
        {plotArea.x, plotArea.y, plotArea.x + plotArea.width,
            plotArea.y + plotArea.height});

    const auto& values = series.GetValues();

    if (values.empty())
    {
        const double minimumX = functionXMinimum;
        const double maximumX = functionXMaximum;
        if (std::isfinite(minimumX) && maximumX > minimumX)
        {
            DataModel::DataSeries domain{{{minimumX, 0.0}, {maximumX, 0.0}}};
            xPlotLayout = DataModel::BuildXPlotLayout(domain,
                DataModel::XLayoutMode::Numeric, plotArea.x, plotArea.width);
        }
        return;
    }
    const size_t pointCount = hasDataSeries ? dataSeries.points.size() : values.size();
    if (pointCount != values.size()) return;

    if (hasDataSeries)
        xPlotLayout = DataModel::BuildXPlotLayout(dataSeries, xLayoutMode, plotArea.x, plotArea.width);
    else
    {
        std::vector<double> legacyValues(pointCount);
        for (size_t index = 0; index < pointCount; ++index) legacyValues[index] = values[index];
        const auto legacy = DataModel::BuildOrdinalDataSeries(legacyValues);
        xPlotLayout = legacy ? DataModel::BuildXPlotLayout(*legacy, DataModel::XLayoutMode::Ordinal, plotArea.x, plotArea.width) : DataModel::XPlotLayout{};
    }
    if (!xPlotLayout.valid || xPlotLayout.positions.size() != pointCount) return;

    for (size_t i = 0; i < pointCount; ++i)
    {
        float x = static_cast<float>(xPlotLayout.positions[i]);
        const float value = hasDataSeries ? static_cast<float>(dataSeries.points[i].y) : values[i];
        float y = scale.ValueToY(value);

        pointLayouts.push_back({ x, y });
    }
}

void ScatterChart::DrawChart(ChartRenderer& renderer)
{
    DrawRegressionResidualBand(renderer);
    DrawRegression(renderer);
    DrawResidualLines(renderer);
    DrawPoints(renderer);
    DrawCurveOverlay(renderer, plotArea, scale, xPlotLayout, curveOverlay, curveStyle);
    if (!functionGeometry.segments.empty() &&
        !functionGeometry.segments.front().points.empty())
    {
        const auto& sample = functionGeometry.segments.front().points.front();
        FunctionCartesianDiagnosticContext diagnostic{L"Formal/Scatter", 2,
            xLayoutMode, hasDataSeries ? dataSeries.points.size() : 0,
            functionXMinimum, functionXMaximum, sample.x, sample.y,
            static_cast<int>(functionViewport.mode)};
        for (const auto& asymptote : functionGeometry.asymptotes)
        {
            if (asymptote.kind == FunctionSampling::FunctionAsymptoteKind::Vertical &&
                !std::isfinite(diagnostic.verticalAsymptote))
                diagnostic.verticalAsymptote = asymptote.value;
            if (asymptote.kind == FunctionSampling::FunctionAsymptoteKind::Horizontal &&
                !std::isfinite(diagnostic.horizontalAsymptote))
                diagnostic.horizontalAsymptote = asymptote.value;
        }
        ReportFunctionCartesianMappingContractFailure(diagnostic,
            functionCartesianMapper);
    }
    DrawFunctionAsymptotes(renderer, plotArea, functionCartesianMapper,
        functionGeometry, functionAsymptoteStyle, functionExpression,
        functionXMinimum, functionXMaximum, L"Formal/Scatter");
    DrawFunctionCurveGeometry(renderer, plotArea, functionCartesianMapper,
        functionGeometry, functionStyle);
    if (functionAnalysis && functionAnalysisResult)
        DrawFunctionAnalysisPresentation(renderer, plotArea,
            functionCartesianMapper, *functionAnalysis,
            *functionAnalysisResult);
    DrawMeanReferenceLine(renderer, plotArea, scale, series.GetValues(), meanLine);
    DrawRegressionInfo(renderer);
    const Color labelColor = Colors::FromInt(
        static_cast<int>(ResolveAxisLabelColor(axisPresentationStyle)));
    if (axisTextLayout.drawXLabels)
        DrawExplicitXAxisLabels(renderer, ExplicitXAxisChartKind::Scatter,
            numericXAxisActive, DataModel::XLayoutMode::Numeric,
            explicitXAxisLayout, plotArea,
            xAxis->GetBaselineY(), xAxis->GetTickLength() *
                xAxis->GetTickDirection(), labelColor,
            static_cast<float>(xAxis->GetOpacity()) / 100.0f,
            xAxis->IsVisible(), {x, y, x + width, y + height},
            axisPresentationStyle.labelSize);
    if (axisTextLayout.drawYLabels)
        DrawNumericYAxisLabels(renderer, NumericYAxisChartKind::Scatter,
            numericYAxisLayout, *yAxis, {x, y, x + width, y + height},
            labelColor, axisPresentationStyle.labelSize);
    DrawCartesianAxisTitles(renderer, axisTitles, axisTextLayout,
        *xAxis, *yAxis, axisPresentationStyle, {x, y, x + width, y + height});
    DrawCurveModelInfo(renderer, curveOverlay, curveInfo, plotArea, x, y,
        x + width, y + height, curveStyle.color);
}

void ScatterChart::PrepareAxisTextLayout(ChartRenderer& renderer)
{
    std::vector<std::wstring> xLabels, yLabels;
    if (numericXAxisActive)
        for (const auto& tick : explicitXAxisLayout.visibleTicks)
            xLabels.push_back(Utf8AxisLabel(tick.label));
    for (const auto& tick : numericYAxisLayout.visibleTicks)
        yLabels.push_back(Utf8AxisLabel(tick.label));
    ConfigureAxisTextLayout(renderer, xLabels, yLabels, *xAxis, *yAxis);
}

float ScatterChart::GetPointAnimationProgress(const Animation::RenderState& state, size_t index) const
{
    const size_t count = pointLayouts.size();
    if (index >= count) return 0.0f;

    float localProgress = state.GetItemProgress(index, count);
    if (state.style == Animation::AnimationStyle::Sweep &&
        state.revealMode == Animation::RevealMode::Simultaneous)
    {
        if (xLayoutMode == DataModel::XLayoutMode::Numeric)
        {
            const float frontierIndex = count > 1 ? state.progress * static_cast<float>(count - 1) : 0.0f;
            localProgress = static_cast<float>(index) <= frontierIndex ? 1.0f : 0.0f;
        }
        else
        {
            const float frontier = plotArea.x + plotArea.width * state.progress;
            localProgress = pointLayouts[index].x <= frontier ? 1.0f : 0.0f;
        }
    }
    return localProgress;
}

void ScatterChart::DrawPoints(ChartRenderer& renderer)
{
    if (!markerVisible || pointLayouts.empty())
    {
        return;
    }

    const Animation::RenderState& state = renderer.GetRenderState();
    const size_t count = pointLayouts.size();

    for (size_t index = 0; index < count; ++index)
    {
        const PointLayout& point = pointLayouts[index];
        const float localProgress = GetPointAnimationProgress(state, index);

        if (localProgress <= 0.0f)
        {
            continue;
        }

        const bool existingOutlier = index < outlierFlags.size() && outlierFlags[index];
        const bool regressionOutlier = index < regressionOutlierFlags.size() &&
            regressionOutlierFlags[index];
        float diameter = existingOutlier ? outlierStyle.size : markerSize;
        if (state.style == Animation::AnimationStyle::Grow ||
            (state.style == Animation::AnimationStyle::Sweep &&
             state.revealMode == Animation::RevealMode::Sequential))
        {
            diameter *= localProgress;
        }

        Color color = series.GetPointColor(index);
        if (existingOutlier && outlierStyle.overrideColor)
        {
            color = outlierStyle.color;
            color.a *= series.GetPointColor(index).a;
        }
        if (regressionOutlier)
            color = ResolveRegressionOutlierPointColor(
                series.GetPointColor(index), true, true,
                regressionOutlierColor);
        color.a *= state.GetItemAlpha(index, count);
        DrawMarker(renderer, markerShape, point.x, point.y, diameter, color);
    }
}
void ScatterChart::DrawRegressionResidualBand(ChartRenderer& renderer)
{
    if (!regressionResidualBandStyle.enabled || pointLayouts.size() < 2 ||
        !xPlotLayout.valid) return;
    const auto& values = series.GetValues();
    std::vector<double> logicalX;
    logicalX.reserve(values.size());
    if (hasDataSeries)
        for (const auto& point : dataSeries.points) logicalX.push_back(point.x);
    else
        for (size_t index = 0; index < values.size(); ++index)
            logicalX.push_back(static_cast<double>(index));
    if (logicalX.size() < 2) return;
    const auto [minimumIt, maximumIt] = std::minmax_element(
        logicalX.begin(), logicalX.end());
    const AnimatedRegressionVisibility visibility =
        BuildAnimatedRegressionVisibility(renderer.GetRenderState(),
            *minimumIt, *maximumIt,
            static_cast<float>(xPlotLayout.dataLeft),
            static_cast<float>(xPlotLayout.dataRight));
    if (!visibility.visible) return;
    const RegressionResidualBandGeometry geometry =
        BuildRegressionResidualBandGeometry(regression,
            regressionResidualSpread, regressionResidualMultiplier,
            visibility.logicalLeft, visibility.logicalRight,
            visibility.screenLeft, visibility.screenRight, scale, plotArea);
    if (!geometry.valid) return;

    if (geometry.fillPolygon.size() >= 3 &&
        regressionResidualBandStyle.opacity > 0.0f)
    {
        Color fill = regressionResidualBandStyle.color;
        fill.a *= (std::clamp)(regressionResidualBandStyle.opacity, 0.0f, 1.0f);
        fill.a *= visibility.overlayAlpha;
        const AreaPoint& origin = geometry.fillPolygon.front();
        for (size_t index = 1; index + 1 < geometry.fillPolygon.size(); ++index)
        {
            const AreaPoint& second = geometry.fillPolygon[index];
            const AreaPoint& third = geometry.fillPolygon[index + 1];
            renderer.DrawTriangle(origin.x, origin.y, second.x, second.y,
                third.x, third.y, fill);
        }
    }
    if (regressionResidualBandStyle.boundaryLinesEnabled)
    {
        const auto drawBoundary = [&](const RegressionLineGeometry& boundary)
        {
            if (boundary.valid)
            {
                Color color = regressionResidualBandStyle.color;
                color.a *= visibility.overlayAlpha;
                renderer.DrawLine(boundary.x0, boundary.y0, boundary.x1,
                    boundary.y1, regressionResidualBandStyle.boundaryWidth,
                    color);
            }
        };
        drawBoundary(geometry.upperBoundary);
        drawBoundary(geometry.lowerBoundary);
    }
}
void ScatterChart::DrawResidualLines(ChartRenderer& renderer)
{
    if (!residualLineStyle.enabled || residualSegments.empty() || pointLayouts.empty()) return;

    const Animation::RenderState& state = renderer.GetRenderState();
    const size_t count = pointLayouts.size();
    const LineStyle lineStyle = ResidualRendererLineStyle(residualLineStyle.style);

    for (const ResidualSegment& segment : residualSegments)
    {
        if (segment.index >= count || GetPointAnimationProgress(state, segment.index) <= 0.0f) continue;

        const PointLayout& point = pointLayouts[segment.index];
        float x0 = point.x;
        float y0 = point.y;
        float x1 = point.x;
        float y1 = scale.ValueToY(static_cast<float>(segment.fittedY));
        if (!std::isfinite(y0) || !std::isfinite(y1) ||
            !ClipLineSegmentToPlotArea(plotArea, x0, y0, x1, y1)) continue;

        Color color = residualLineStyle.color;
        color.a *= residualLineStyle.opacity * state.GetItemAlpha(segment.index, count) *
            Animation::CalculateSemanticLayerProgress(
                state, Animation::SemanticLayer::Fit);
        if (color.a <= 0.0f) continue;
        DrawLineByStyle(renderer, lineStyle, x0, y0, x1, y1, residualLineStyle.width, color);
    }
}
void ScatterChart::DrawRegression(ChartRenderer& renderer)
{
    const auto& values = series.GetValues();
    if (pointLayouts.size() < 2) return;
    std::vector<double> logicalX;
    logicalX.reserve(values.size());
    if (hasDataSeries) { for (const auto& point : dataSeries.points) logicalX.push_back(point.x); }
    else { for (size_t index = 0; index < values.size(); ++index) logicalX.push_back(static_cast<double>(index)); }
    const auto [minimumIt, maximumIt] = std::minmax_element(
        logicalX.begin(), logicalX.end());
    const AnimatedRegressionVisibility visibility =
        BuildAnimatedRegressionVisibility(renderer.GetRenderState(),
            *minimumIt, *maximumIt,
            static_cast<float>(xPlotLayout.dataLeft),
            static_cast<float>(xPlotLayout.dataRight));
    if (!visibility.visible) return;
    RegressionLineStyle animatedStyle = regressionStyle;
    animatedStyle.color.a *= visibility.overlayAlpha;
    DrawScatterRegressionLine(renderer, plotArea, scale,
        {visibility.logicalLeft, visibility.logicalRight},
        visibility.screenLeft, visibility.screenRight, regression,
        animatedStyle);
}

void ScatterChart::DrawRegressionInfo(ChartRenderer& renderer)
{
    ITextRenderBackend* backend = renderer.GetTextRenderBackend();
    RegressionInfoOptions options{regressionStyle.showEquation,
        regressionStyle.showRSquared};
    const std::vector<std::wstring> lines =
        BuildRegressionInfoLines(regression, options);
    if (backend == nullptr || lines.empty() || !xPlotLayout.valid) return;
    const AnimatedRegressionVisibility visibility =
        BuildAnimatedRegressionVisibility(renderer.GetRenderState(),
            xPlotLayout.domain.minimum, xPlotLayout.domain.maximum,
            static_cast<float>(xPlotLayout.dataLeft),
            static_cast<float>(xPlotLayout.dataRight));
    if (visibility.annotationAlpha <= 0.0f) return;

    TextStyle style;
    style.fontSize = 13.0f;
    style.color = (static_cast<std::uint32_t>(std::clamp(regressionStyle.color.r,
            0.0f, 1.0f) * 255.0f + 0.5f) << 16) |
        (static_cast<std::uint32_t>(std::clamp(regressionStyle.color.g,
            0.0f, 1.0f) * 255.0f + 0.5f) << 8) |
        static_cast<std::uint32_t>(std::clamp(regressionStyle.color.b,
            0.0f, 1.0f) * 255.0f + 0.5f);
    style.renderAlpha = visibility.annotationAlpha;
    style.opacity = std::clamp(regressionStyle.opacity, 0.0f, 1.0f);
    style.clipRect = TextRect{plotArea.x, plotArea.y,
        plotArea.x + plotArea.width, plotArea.y + plotArea.height};
    constexpr float padding = 8.0f;
    float yPosition = plotArea.y + padding;
    for (const std::wstring& line : lines)
    {
        backend->DrawFormalText({line, {plotArea.x + padding, yPosition}, style});
        yPosition += backend->MeasureText(line, style).height;
    }
}
