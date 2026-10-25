#include <windows.h>
#include "LineChart.h"
#include "ChartSegmentTopology.h"
#include "ChartRenderer.h"
#include "MarkerRenderer.h"
#include "LineStyle.h"
#include "LineRenderer.h"
#include "ReferenceLineRenderer.h"
#include "Statistics.h"
#include "LineClipping.h"
#include "Animation/AnimatedLineGeometry.h"
#include "Animation/AnimationCapabilities.h"
#include "Pr23RuntimeAudit.h"
#include "ExplicitXAxisLabels.h"
#include "NumericYAxis.h"
#include "CurveRenderer.h"
#include "FunctionCurveRenderer.h"
#include "FunctionAnalysisRenderer.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
constexpr float kMeanAreaEpsilon = kMeanComparisonEpsilon;

float CrossProduct(const AreaPoint& a, const AreaPoint& b, const AreaPoint& c)
{
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

bool IsPointInTriangle(const AreaPoint& point, const AreaPoint& a, const AreaPoint& b, const AreaPoint& c)
{
    const float ab = CrossProduct(a, b, point);
    const float bc = CrossProduct(b, c, point);
    const float ca = CrossProduct(c, a, point);
    const bool hasNegative = ab < -kMeanAreaEpsilon || bc < -kMeanAreaEpsilon || ca < -kMeanAreaEpsilon;
    const bool hasPositive = ab > kMeanAreaEpsilon || bc > kMeanAreaEpsilon || ca > kMeanAreaEpsilon;
    return !hasNegative || !hasPositive;
}

void DrawMeanAreaPolygon(ChartRenderer& renderer, std::vector<AreaPoint> polygon, Color color)
{
    if (polygon.size() < 3 || color.a <= 0.0f)
    {
        return;
    }

    if (polygon.front().x == polygon.back().x && polygon.front().y == polygon.back().y)
    {
        polygon.pop_back();
    }
    if (polygon.size() < 3)
    {
        return;
    }

    float signedArea = 0.0f;
    for (size_t index = 0; index < polygon.size(); ++index)
    {
        const AreaPoint& current = polygon[index];
        const AreaPoint& next = polygon[(index + 1) % polygon.size()];
        signedArea += current.x * next.y - next.x * current.y;
    }
    if (std::abs(signedArea) <= kMeanAreaEpsilon)
    {
        return;
    }

    const bool counterClockwise = signedArea > 0.0f;
    std::vector<size_t> indices(polygon.size());
    for (size_t index = 0; index < indices.size(); ++index)
    {
        indices[index] = index;
    }

    while (indices.size() >= 3)
    {
        bool clippedEar = false;
        for (size_t index = 0; index < indices.size(); ++index)
        {
            const size_t previousIndex = indices[(index + indices.size() - 1) % indices.size()];
            const size_t currentIndex = indices[index];
            const size_t nextIndex = indices[(index + 1) % indices.size()];
            const AreaPoint& previous = polygon[previousIndex];
            const AreaPoint& current = polygon[currentIndex];
            const AreaPoint& next = polygon[nextIndex];
            const float cross = CrossProduct(previous, current, next);
            if ((counterClockwise && cross <= kMeanAreaEpsilon) || (!counterClockwise && cross >= -kMeanAreaEpsilon))
            {
                continue;
            }

            bool containsVertex = false;
            for (size_t candidate : indices)
            {
                if (candidate != previousIndex && candidate != currentIndex && candidate != nextIndex &&
                    IsPointInTriangle(polygon[candidate], previous, current, next))
                {
                    containsVertex = true;
                    break;
                }
            }
            if (containsVertex)
            {
                continue;
            }

            renderer.DrawTriangle(previous.x, previous.y, current.x, current.y, next.x, next.y, color);
            indices.erase(indices.begin() + static_cast<std::ptrdiff_t>(index));
            clippedEar = true;
            break;
        }

        if (!clippedEar)
        {
            // A degenerate clipped polygon is intentionally skipped rather than
            // risking a fill outside the plot area.
            return;
        }
    }
}
}
LineChart::LineChart()
{
    padding = WithNumericYAxisLabelMargin(padding);
    grid = std::make_shared<Grid>();
    xAxis = std::make_shared<Axis>();
    yAxis = std::make_shared<Axis>();

    AddComponent(grid);
    AddComponent(xAxis);
    AddComponent(yAxis);
}
Grid& LineChart::GetGrid()
{
    return *grid;
}

Axis& LineChart::GetXAxis()
{
    return *xAxis;
}

Axis& LineChart::GetYAxis()
{
    return *yAxis;
}

Scale& LineChart::GetScale()
{
    return scale;
}

const Scale& LineChart::GetScale() const
{
    return scale;
}

void LineChart::SetLineColor(const Color& color)
{
    SetSeriesColor(color);
}

void LineChart::SetSeriesColor(const Color& color)
{
    GetSeries().SetColor(color);
}

void LineChart::SetLineWidth(float width)
{
    SetSeriesWidth(width);
}

void LineChart::SetLineStyle(LineStyle style)
{
    lineStyle = style;
}

void LineChart::SetMarkerVisible(bool visible)
{
    markerVisible = visible;
}

void LineChart::SetMarkerShape(MarkerShape shape)
{
    markerShape = shape;
}

void LineChart::SetMarkerSize(float size)
{
    markerSize = size;
}

void LineChart::SetMarkerColor(const Color& color)
{
    markerColor = color;
}
void LineChart::SetMeanLine(const ReferenceLine& line)
{
    meanLine = line;
}
void LineChart::SetAboveBelowMeanStyle(const AboveBelowMeanStyle& style)
{
    aboveBelowMeanStyle = style;
}

void LineChart::SetMeanDifferenceAreaStyle(const MeanDifferenceAreaStyle& style)
{
    meanDifferenceAreaStyle = style;
}

void LineChart::SetStandardDeviationBand(const StatisticalInterval& interval,
    const StandardDeviationBandStyle& style)
{
    standardDeviationInterval = interval;
    standardDeviationBandStyle = style;
}

void LineChart::SetCurveOverlay(const CurveResult& curve, const CurveStyle& style,
    const CurveModelInfoOptions& info)
{
    curveOverlay = curve;
    curveStyle = style;
    curveInfo = info;
}

void LineChart::SetFunctionOverlay(const FunctionSampling::FunctionCurveGeometry& geometry,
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

void LineChart::SetFunctionViewport(const FunctionViewportSettings& settings)
{
    functionViewport = settings;
}

void LineChart::SetFunctionAnalysis(const MathematicalAnalysisState& state,
    const MathematicalAnalysisResult& result)
{
    functionAnalysis = state;
    functionAnalysisResult = result;
}

void LineChart::SetSeriesWidth(float width)
{
    GetSeries().SetLineWidth(width);
}

void LineChart::SetBackgroundVisible(bool visible)
{
    GetBackground().SetVisible(visible);
}

void LineChart::SetBackgroundColor(const Color& color)
{
    GetBackground().SetFillColor(color);
}

void LineChart::SetBackgroundOpacity(int opacity)
{
    GetBackground().SetOpacity(opacity);
}

void LineChart::SetBackgroundBorderColor(const Color& color)
{
    GetBackground().SetBorderColor(color);
}

void LineChart::SetBackgroundBorderThickness(float thickness)
{
    GetBackground().SetBorderThickness(thickness);
}

void LineChart::SetBackgroundBorderOpacity(int opacity)
{
    GetBackground().SetBorderOpacity(opacity);
}

void LineChart::SetGridVisible(bool visible)
{
    GetGrid().SetVisible(visible);
}

void LineChart::SetGridColor(const Color& color)
{
    GetGrid().SetColor(color);
}

void LineChart::SetGridRows(int rows)
{
    GetGrid().SetRows(rows);
}

void LineChart::SetGridColumns(int columns)
{
    GetGrid().SetColumns(columns);
}

void LineChart::SetGridThickness(float thickness)
{
    GetGrid().SetThickness(thickness);
}

void LineChart::SetGridOpacity(int opacity)
{
    GetGrid().SetOpacity(opacity);
}

void LineChart::SetAxisColor(const Color& color)
{
    GetXAxis().SetColor(color);
    GetYAxis().SetColor(color);
}

void LineChart::SetAxisThickness(float thickness)
{
    GetXAxis().SetThickness(thickness);
    GetYAxis().SetThickness(thickness);
}

void LineChart::SetAxisOpacity(int opacity)
{
    GetXAxis().SetOpacity(opacity);
    GetYAxis().SetOpacity(opacity);
}

void LineChart::LayoutComponents()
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

void LineChart::BuildExplicitXAxisLayout()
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
void LineChart::BuildLayout()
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

void LineChart::DrawChart(ChartRenderer& renderer)
{
    DrawStandardDeviationBandFill(renderer);
    DrawMeanDifferenceArea(renderer);
    DrawLines(renderer);
    DrawCurveOverlay(renderer, plotArea, scale, xPlotLayout, curveOverlay, curveStyle);
    if (!functionGeometry.segments.empty() &&
        !functionGeometry.segments.front().points.empty())
    {
        const auto& sample = functionGeometry.segments.front().points.front();
        FunctionCartesianDiagnosticContext diagnostic{L"Formal/Line", 1,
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
        functionXMinimum, functionXMaximum, L"Formal/Line");
    DrawFunctionCurveGeometry(renderer, plotArea, functionCartesianMapper,
        functionGeometry, functionStyle);
    if (functionAnalysis && functionAnalysisResult)
        DrawFunctionAnalysisPresentation(renderer, plotArea,
            functionCartesianMapper, *functionAnalysis,
            *functionAnalysisResult);
    DrawStandardDeviationBoundaryLines(renderer);
    DrawMeanReferenceLine(renderer, plotArea, scale, series.GetValues(), meanLine);
    const Color labelColor = Colors::FromInt(
        static_cast<int>(ResolveAxisLabelColor(axisPresentationStyle)));
    if (axisTextLayout.drawXLabels)
        DrawExplicitXAxisLabels(renderer, ExplicitXAxisChartKind::Line,
            numericXAxisActive, DataModel::XLayoutMode::Numeric,
            explicitXAxisLayout, plotArea,
            xAxis->GetBaselineY(), xAxis->GetTickLength() *
                xAxis->GetTickDirection(), labelColor,
            static_cast<float>(xAxis->GetOpacity()) / 100.0f,
            xAxis->IsVisible(), {x, y, x + width, y + height},
            axisPresentationStyle.labelSize);
    if (axisTextLayout.drawYLabels)
        DrawNumericYAxisLabels(renderer, NumericYAxisChartKind::Line,
            numericYAxisLayout, *yAxis, {x, y, x + width, y + height},
            labelColor, axisPresentationStyle.labelSize);
    DrawCartesianAxisTitles(renderer, axisTitles, axisTextLayout,
        *xAxis, *yAxis, axisPresentationStyle, {x, y, x + width, y + height});
    DrawCurveModelInfo(renderer, curveOverlay, curveInfo, plotArea, x, y,
        x + width, y + height, curveStyle.color);
}

void LineChart::PrepareAxisTextLayout(ChartRenderer& renderer)
{
    std::vector<std::wstring> xLabels, yLabels;
    if (numericXAxisActive)
        for (const auto& tick : explicitXAxisLayout.visibleTicks)
            xLabels.push_back(Utf8AxisLabel(tick.label));
    for (const auto& tick : numericYAxisLayout.visibleTicks)
        yLabels.push_back(Utf8AxisLabel(tick.label));
    ConfigureAxisTextLayout(renderer, xLabels, yLabels, *xAxis, *yAxis);
}

void LineChart::DrawStandardDeviationBandFill(ChartRenderer& renderer) const
{
    if (!ShouldDrawStandardDeviationBandFill(standardDeviationBandStyle,
        standardDeviationInterval.valid, pointLayouts.size() >= 2))
    {
        return;
    }

    const Animation::AnimatedLineDomain domain = Animation::ResolveAnimatedLineDomain(
        BuildFinalAnimatedLineGeometry(renderer.GetRenderState()));
    if (!domain.valid) return;
    const StandardDeviationBandGeometry geometry = BuildStandardDeviationBandGeometry(
        standardDeviationInterval, domain.left, domain.right, scale, plotArea);
    if (!geometry.valid || geometry.fillPolygon.empty()) return;

    Color color = standardDeviationBandStyle.fillColor;
    color.a *= (std::clamp)(standardDeviationBandStyle.opacity, 0.0f, 1.0f);
    color.a *= Animation::CalculateSemanticLayerProgress(
        renderer.GetRenderState(), Animation::SemanticLayer::Region);
    if (color.a <= 0.0f) return;
    DrawMeanAreaPolygon(renderer, geometry.fillPolygon, color);
}

void LineChart::DrawStandardDeviationBoundaryLines(ChartRenderer& renderer) const
{
    if (!ShouldDrawStandardDeviationBandBoundaries(standardDeviationBandStyle,
        standardDeviationInterval.valid, pointLayouts.size() >= 2))
    {
        return;
    }

    const Animation::AnimatedLineDomain domain = Animation::ResolveAnimatedLineDomain(
        BuildFinalAnimatedLineGeometry(renderer.GetRenderState()));
    if (!domain.valid) return;
    const StandardDeviationBandGeometry geometry = BuildStandardDeviationBandGeometry(
        standardDeviationInterval, domain.left, domain.right, scale, plotArea);
    if (!geometry.valid) return;
    const LineStyle style = StandardDeviationBoundaryLineStyle(
        standardDeviationBandStyle.boundaryStyle);
    Color boundaryColor = standardDeviationBandStyle.boundaryColor;
    boundaryColor.a *= Animation::CalculateSemanticLayerProgress(
        renderer.GetRenderState(), Animation::SemanticLayer::Region);
    if (boundaryColor.a <= 0.0f) return;
    const auto drawBoundary = [&](float y, bool visible)
    {
        if (!visible) return;
        DrawLineByStyle(renderer, style, geometry.left, y, geometry.right, y,
            standardDeviationBandStyle.boundaryWidth,
            boundaryColor);
    };

    drawBoundary(geometry.upperY, geometry.upperBoundaryVisible);
    if (std::abs(standardDeviationInterval.upper - standardDeviationInterval.lower) > 1.0e-9)
    {
        drawBoundary(geometry.lowerY, geometry.lowerBoundaryVisible);
    }
}

std::vector<Animation::AnimatedLinePoint> LineChart::BuildFinalAnimatedLineGeometry(
    const Animation::RenderState& state, std::size_t begin, std::size_t end) const
{
    const auto& values = series.GetValues();
    if (values.size() != pointLayouts.size()) return {};
    end = (std::min)(end, values.size());
    if (begin >= end) return {};
    std::vector<Animation::AnimatedLinePoint> source;
    source.reserve(end - begin);
    for (size_t index = begin; index < end; ++index)
    {
        source.push_back({ pointLayouts[index].x, pointLayouts[index].y, values[index] });
    }

    const StatisticsRange range = CalculateFiniteRange(values);
    const float growBaselineValue = range.valid ? (std::min)(0.0f, range.minimum) : 0.0f;
    return Animation::BuildAnimatedLineGeometry(source, state,
        plotArea.x, plotArea.x + plotArea.width,
        plotArea.y + plotArea.height, growBaselineValue);
}

std::vector<std::pair<std::size_t, std::size_t>> LineChart::SegmentRanges() const
{
    return ChartSegmentTopology::BuildRanges(pointLayouts.size(),
        segmentStarts);
}

void LineChart::DrawMeanDifferenceArea(ChartRenderer& renderer) const
{
    const float opacity = std::clamp(meanDifferenceAreaStyle.opacity, 0.0f, 1.0f);
    const auto& values = series.GetValues();
    if (!CanDrawMeanDifferenceArea(meanDifferenceAreaStyle) || !aboveBelowMeanStyle.enabled || opacity <= 0.0f ||
        values.size() < 2 || values.size() != pointLayouts.size() || !std::isfinite(aboveBelowMeanStyle.mean))
    {
        return;
    }

    const float meanY = scale.ValueToY(aboveBelowMeanStyle.mean);
    if (!std::isfinite(meanY))
    {
        return;
    }

    const float left = plotArea.x;
    const float top = plotArea.y;
    const float right = plotArea.x + plotArea.width;
    const float bottom = plotArea.y + plotArea.height;
    for (const auto& range : SegmentRanges())
    {
        const auto visible = BuildFinalAnimatedLineGeometry(
            renderer.GetRenderState(), range.first, range.second);
        std::vector<MeanValuePoint> points;
        points.reserve(visible.size());
        for (const auto& point : visible)
            points.push_back({point.x, point.y, point.value});
        for (const MeanDifferenceRegion& region : BuildMeanDifferenceRegions(
                points, aboveBelowMeanStyle.mean, meanY))
        {
            std::vector<AreaPoint> polygon = ClipAreaPolygonToRect(
                region.polygon, left, top, right, bottom);
            if (polygon.empty()) continue;

            Color color = region.side == MeanSide::Above
                ? aboveBelowMeanStyle.aboveColor
                : aboveBelowMeanStyle.belowColor;
            color.a *= opacity * Animation::CalculateSemanticLayerProgress(
                renderer.GetRenderState(), Animation::SemanticLayer::Region);
            if (color.a > 0.0f)
                DrawMeanAreaPolygon(renderer, std::move(polygon), color);
        }
    }
}
void LineChart::DrawColoredSegment(ChartRenderer& renderer, const PointLayout& start, float startValue,
    const PointLayout& end, float endValue, Color color) const
{
    if (!aboveBelowMeanStyle.enabled)
    {
        DrawLineByStyle(renderer, lineStyle, start.x, start.y, end.x, end.y, series.GetLineWidth(), color);
        return;
    }
    const MeanSegmentSplit split = SplitLineSegmentAtMean(
        { start.x, start.y, startValue }, { end.x, end.y, endValue }, aboveBelowMeanStyle.mean);
    for (int index = 0; index < split.count; ++index)
    {
        const MeanColoredSegment& segment = split.segments[index];
        const Color segmentColor = ResolveAboveBelowMeanSideColor(color, segment.side, aboveBelowMeanStyle);
        DrawLineByStyle(renderer, lineStyle, segment.x0, segment.y0, segment.x1, segment.y1,
            series.GetLineWidth(), segmentColor);
    }
}
void LineChart::BuildPointLayout()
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
void LineChart::DrawLines(ChartRenderer& renderer)
{
    const Animation::RenderState& state = renderer.GetRenderState();
    if (state.style == Animation::AnimationStyle::Sweep ||
        state.style == Animation::AnimationStyle::Grow ||
        state.style == Animation::AnimationStyle::CenterExpand)
    {
        DrawAnimatedLines(renderer);
        return;
    }

    const size_t pointCount = pointLayouts.size();
    for (size_t index = 1; index < pointCount; ++index)
    {
        if (segmentStarts.size() == pointCount && segmentStarts[index] != 0)
            continue;
        Color color = series.GetColor();
        color.a *= state.GetItemAlpha(index - 1, pointCount - 1);

        DrawColoredSegment(renderer, pointLayouts[index - 1], series.GetValues()[index - 1],
            pointLayouts[index], series.GetValues()[index], color);
    }

    if (!markerVisible)
    {
        return;
    }

    for (size_t index = 0; index < pointCount; ++index)
    {
        Color color = ResolveAboveBelowMeanColor(series.GetPointColor(index), series.GetValues()[index], aboveBelowMeanStyle);
        color.a *= state.GetItemAlpha(index, pointCount);

        DrawMarker(renderer, markerShape, pointLayouts[index].x, pointLayouts[index].y, markerSize, color);
    }
}
LineSeries& LineChart::GetSeries()
{
    return series;
}

void LineChart::AddValue(float value)
{
    hasDataSeries = false;
    series.Add(value);
}

void LineChart::AddValue(float value, const Color& color)
{
    hasDataSeries = false;
    series.Add(value, color);
}

void LineChart::SetDataSeries(const DataModel::DataSeries& data, const std::vector<Color>& pointColors,
    DataModel::XLayoutMode mode)
{
    if (!DataModel::ValidateDataSeries(data)) return;
    dataSeries = data;
    xLayoutMode = mode;
    hasDataSeries = true;
    segmentStarts.assign(dataSeries.points.size(), 0);
    if (!segmentStarts.empty()) segmentStarts[0] = 1;
    series.Clear();
    for (size_t index = 0; index < dataSeries.points.size(); ++index)
    {
        const float value = static_cast<float>(dataSeries.points[index].y);
        if (index < pointColors.size()) series.Add(value, pointColors[index]);
        else series.Add(value);
    }
}

void LineChart::SetSegmentStarts(const std::vector<std::uint8_t>& starts)
{
    if (starts.size() != dataSeries.points.size()) return;
    segmentStarts = starts;
    if (!segmentStarts.empty()) segmentStarts[0] = 1;
}

void LineChart::SetSeries(const LineSeries& newSeries)
{
    hasDataSeries = false;
    series = newSeries;
}


void LineChart::DrawAnimatedLines(ChartRenderer& renderer)
{
    const Animation::RenderState& state = renderer.GetRenderState();
    const size_t pointCount = pointLayouts.size();
    std::vector<Animation::AnimatedLinePoint> visible;
    for (const auto& range : SegmentRanges())
    {
        const auto segment = BuildFinalAnimatedLineGeometry(state, range.first, range.second);
        for (size_t index = 1; index < segment.size(); ++index)
        {
            const auto& start = segment[index - 1];
            const auto& end = segment[index];
            DrawColoredSegment(renderer, { start.x, start.y }, start.value,
                { end.x, end.y }, end.value, series.GetColor());
        }
        visible.insert(visible.end(), segment.begin(), segment.end());
    }
#ifdef _DEBUG
    if (!pointLayouts.empty())
    {
        static float lastProgress = -1.0f;
        static float lastLeft = -1.0f;
        static float lastRight = -1.0f;
        const float visibleLeft = visible.empty() ? 0.0f : visible.front().x;
        const float visibleRight = visible.empty() ? 0.0f : visible.back().x;
        if (std::abs(lastProgress - state.progress) > 1.0e-5f || std::abs(lastLeft - visibleLeft) > 1.0e-5f || std::abs(lastRight - visibleRight) > 1.0e-5f)
        {
            wchar_t audit[320]{};
            swprintf_s(audit, L"PR23_LINE_GEOMETRY progress=%.4f style=%d source=[%.3f,%.3f] visible=[%.3f,%.3f] count=%zu", state.progress,
                static_cast<int>(state.style), pointLayouts.front().x, pointLayouts.back().x, visibleLeft, visibleRight, visible.size());
            WritePr23RuntimeAudit(audit);
            lastProgress = state.progress;
            lastLeft = visibleLeft;
            lastRight = visibleRight;
        }
    }
#endif
    if (!markerVisible)
    {
        return;
    }

    if (state.style == Animation::AnimationStyle::Grow)
    {
        for (size_t index = 0; index < visible.size(); ++index)
        {
            const auto& point = visible[index];
            const Color markerColor = ResolveAboveBelowMeanColor(
                series.GetPointColor(index), point.value, aboveBelowMeanStyle);
            DrawMarker(renderer, markerShape, point.x, point.y, markerSize, markerColor);
        }
        return;
    }

    if (visible.size() < 2)
    {
        return;
    }
    const float visibleLeft = visible.front().x;
    const float visibleRight = visible.back().x;
    bool strictlyIncreasingX = true;
    for (size_t index = 1; index < pointLayouts.size(); ++index)
        if (pointLayouts[index].x <= pointLayouts[index - 1].x) { strictlyIncreasingX = false; break; }
    const float observationSpan = pointCount > 1 ? static_cast<float>(pointCount - 1) : 0.0f;
    const float observationBegin = state.style == Animation::AnimationStyle::CenterExpand
        ? observationSpan * (0.5f - state.progress * 0.5f) : 0.0f;
    const float observationEnd = state.style == Animation::AnimationStyle::CenterExpand
        ? observationSpan * (0.5f + state.progress * 0.5f) : observationSpan * state.progress;

    for (size_t index = 0; index < pointCount; ++index)
    {
        const bool visibleMarker = strictlyIncreasingX
            ? pointLayouts[index].x >= visibleLeft && pointLayouts[index].x <= visibleRight
            : static_cast<float>(index) >= observationBegin && static_cast<float>(index) <= observationEnd;
        if (!visibleMarker)
        {
            continue;
        }

        const Color markerColor = ResolveAboveBelowMeanColor(series.GetPointColor(index), series.GetValues()[index], aboveBelowMeanStyle);
        DrawMarker(
            renderer,
            markerShape,
            pointLayouts[index].x,
            pointLayouts[index].y,
            markerSize,
            markerColor);
    }
}
