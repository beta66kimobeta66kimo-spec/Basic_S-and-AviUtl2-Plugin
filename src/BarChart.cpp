#include <algorithm>
#include "BarChart.h"
#include "ChartRenderer.h"
#include "Color.h"
#include "RectShape.h"
#include "Animation/AnimationTypes.h"
#include "ReferenceLineRenderer.h"
#include "Statistics.h"
#include "NumericYAxis.h"
#include <cmath>
BarChart::BarChart()
{
    padding = WithNumericYAxisLabelMargin(padding);
    grid = std::make_shared<Grid>();
    xAxis = std::make_shared<Axis>();
    yAxis = std::make_shared<Axis>();

    AddComponent(grid);
    AddComponent(xAxis);
    AddComponent(yAxis);
}

// ===== Configuration API =====

Grid& BarChart::GetGrid()
{
    return *grid;
}

Axis& BarChart::GetXAxis()
{
    return *xAxis;
}

Axis& BarChart::GetYAxis()
{
    return *yAxis;
}

BarSeries& BarChart::GetSeries()
{
    return series;
}

void BarChart::DrawChart(ChartRenderer& renderer)
{
    DrawBars(renderer);
    DrawMeanReferenceLine(renderer, plotArea, scale, series.GetValues(), meanLine);
    if (axisTextLayout.drawYLabels)
        DrawNumericYAxisLabels(renderer, NumericYAxisChartKind::Bar,
            numericYAxisLayout, *yAxis, {x, y, x + width, y + height},
            Colors::FromInt(static_cast<int>(ResolveAxisLabelColor(axisPresentationStyle))),
            axisPresentationStyle.labelSize);
    DrawCartesianAxisTitles(renderer, axisTitles, axisTextLayout,
        *xAxis, *yAxis, axisPresentationStyle, {x, y, x + width, y + height});
}

void BarChart::PrepareAxisTextLayout(ChartRenderer& renderer)
{
    std::vector<std::wstring> yLabels;
    for (const auto& tick : numericYAxisLayout.visibleTicks)
        yLabels.push_back(Utf8AxisLabel(tick.label));
    ConfigureAxisTextLayout(renderer, {}, yLabels, *xAxis, *yAxis);
}

void BarChart::BuildLayout()
{
    barLayouts.clear();
    barValueGeometries.clear();
    numericYAxisLayout = {};
    ticks.clear();
    ApplyNumericYAxisGeometry(numericYAxisLayout, *grid, *yAxis);

    const auto& values = series.GetValues();

    if (values.empty())
        return;
    
    barLayouts.reserve(values.size());

    const std::size_t barCount = values.size();

    // 瘥摮?瑽賭?
float slotWidth =
    plotArea.width / static_cast<float>(barCount);

float spacing = series.GetSpacing();
float width = series.GetWidth();

float barWidth =
    (slotWidth - spacing) * width;

    std::vector<double> effectiveBaselines;
    if (baselineValues.empty())
        effectiveBaselines.assign(values.size(), 0.0);
    else if (baselineValues.size() == values.size())
        effectiveBaselines = baselineValues;
    else
        return;

    const BarPresentation::ScaleDomain domain =
        BarPresentation::BuildBarScaleDomain(values, effectiveBaselines);
    if (!domain.valid) return;
scale.SetRange(
    static_cast<float>(domain.minimum),
    static_cast<float>(domain.maximum)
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
for (std::size_t i = 0; i < barCount; ++i)
    {
        const auto geometry = BarPresentation::BuildBarValueGeometry(
            values[i], effectiveBaselines[i]);
        if (!geometry.valid)
        {
            barLayouts.clear();
            barValueGeometries.clear();
            return;
        }
        barValueGeometries.push_back(geometry);
        const float baseline = scale.ValueToY(
            static_cast<float>(geometry.baseline));
        const float valueY = scale.ValueToY(values[i]);
        const float top = (std::min)(baseline, valueY);
        const float h = std::abs(valueY - baseline);

        float slotLeft =
            plotArea.x + i * slotWidth;

        float left =
            slotLeft + (slotWidth - barWidth) * 0.5f;

        

        barLayouts.emplace_back(left, top, barWidth, h);
    }
}

void BarChart::DrawBars(ChartRenderer& renderer)
{
    if (renderer.GetRenderState().style == Animation::AnimationStyle::Sweep)
    {
        DrawLeftToRight(renderer);
        return;
    }

    switch (revealMode)
    {
    case RevealMode::Value:
        DrawValueReveal(renderer);
        break;

    case RevealMode::Width:
        DrawWidthReveal(renderer);
        break;
    }
}
void BarChart::AddValue(float value)
{
    series.Add(value);
}

void BarChart::AddValue(float value, const Color& color)
{
    series.Add(value, color);
}

void BarChart::SetSeries(const BarSeries& newSeries)
{
    series = newSeries;
}

void BarChart::SetBarColor(const Color& color)
{
    SetSeriesColor(color);
}

void BarChart::SetSeriesColor(const Color& color)
{
    GetSeries().SetColor(color);
}

void BarChart::SetSeriesWidth(float width)
{
    GetSeries().SetWidth(width);
}

void BarChart::SetBarSpacing(float spacing)
{
    GetSeries().SetSpacing(spacing);
}

void BarChart::LayoutComponents()
{
    grid->SetBounds(plotArea);

    xAxis->SetStart(
        plotArea.x,
        plotArea.y + plotArea.height
    );

    xAxis->SetEnd(
        plotArea.x + plotArea.width,
        plotArea.y + plotArea.height
    );

    yAxis->SetStart(
        plotArea.x,
        plotArea.y
    );

    yAxis->SetEnd(
        plotArea.x,
        plotArea.y + plotArea.height
    );
    BuildLayout();
}
void BarChart::SetBarWidth(float width)
{
    SetSeriesWidth(width);
}
void BarChart::SetBackgroundVisible(bool visible)
{
    GetBackground().SetVisible(visible);
}
void BarChart::SetBackgroundColor(const Color& color)
{
    GetBackground().SetFillColor(color);
}
void BarChart::SetBackgroundOpacity(int opacity)
{
    GetBackground().SetOpacity(opacity);
}
void BarChart::SetBackgroundBorderColor(const Color& color)
{
    GetBackground().SetBorderColor(color);
}
void BarChart::SetBackgroundBorderThickness(float thickness)
{
    GetBackground().SetBorderThickness(thickness);
}
void BarChart::SetBackgroundBorderOpacity(int opacity)
{
    GetBackground().SetBorderOpacity(opacity);
}
void BarChart::SetGridVisible(bool visible)
{
    GetGrid().SetVisible(visible);
}
void BarChart::SetGridColor(const Color& color)
{
    GetGrid().SetColor(color);
}
void BarChart::SetGridRows(int rows)
{
    GetGrid().SetRows(rows);
}
void BarChart::SetGridColumns(int columns)
{
    GetGrid().SetColumns(columns);
}
void BarChart::SetGridThickness(float thickness)
{
    GetGrid().SetThickness(thickness);
}
void BarChart::SetGridOpacity(int opacity)
{
    GetGrid().SetOpacity(opacity);
}
void BarChart::SetAxisColor(const Color& color)
{
    GetXAxis().SetColor(color);
    GetYAxis().SetColor(color);
}
void BarChart::SetAxisThickness(float thickness)
{
    GetXAxis().SetThickness(thickness);
    GetYAxis().SetThickness(thickness);
}
void BarChart::SetAxisOpacity(int opacity)
{
    GetXAxis().SetOpacity(opacity);
    GetYAxis().SetOpacity(opacity);
}

void BarChart::SetRevealMode(RevealMode mode)
{
    revealMode = mode;
}
void BarChart::SetShowValue(bool show)
{
    showValue = show;
}

void BarChart::SetValueColor(const Color& color)
{
    valueColor = color;
}

void BarChart::SetValueSize(float size)
{
    valueSize = size;
}

void BarChart::SetValueOffsetY(float offset)
{
    valueOffsetY = offset;
}
void BarChart::SetMeanLine(const ReferenceLine& line)
{
    meanLine = line;
}
void BarChart::SetAboveBelowMeanStyle(const AboveBelowMeanStyle& style)
{
    aboveBelowMeanStyle = style;
}
void BarChart::SetBaselineValues(const std::vector<double>& values)
{
    baselineValues = values;
}
void BarChart::DrawValueReveal(ChartRenderer& renderer)
{
    const Animation::RenderState& state = renderer.GetRenderState();
    const size_t count = barLayouts.size();
    if (barValueGeometries.size() != count) return;

    for (size_t index = 0; index < count; ++index)
    {
        const BarLayout& layout = barLayouts[index];
        const float grow = state.style == Animation::AnimationStyle::Grow
            ? state.GetItemProgress(index, count)
            : 1.0f;
        const auto& geometry = barValueGeometries[index];
        const float baselineY = scale.ValueToY(
            static_cast<float>(geometry.baseline));
        const float animatedY = scale.ValueToY(static_cast<float>(
            BarPresentation::InterpolateBarValue(geometry, grow)));
        const float top = (std::min)(baselineY, animatedY);
        const float height = std::abs(animatedY - baselineY);
        if (height <= 0.0f)
        {
            continue;
        }

        Color color = ResolveAboveBelowMeanColor(series.GetPointColor(index), series.GetValues()[index], aboveBelowMeanStyle);
        color.a *= state.GetItemAlpha(index, count);

        RectShape rect;
        rect.SetPosition(layout.left, top);
        rect.SetSize(layout.width, height);
        rect.SetColor(color);
        rect.Draw(renderer);
    }
}
void BarChart::DrawWidthReveal(ChartRenderer& renderer)
{
    const Animation::RenderState& state = renderer.GetRenderState();
    const size_t count = barLayouts.size();

    for (size_t index = 0; index < count; ++index)
    {
        const BarLayout& layout = barLayouts[index];
        const float grow = state.style == Animation::AnimationStyle::Grow
            ? state.GetItemProgress(index, count)
            : 1.0f;
        const float width = layout.width * grow;
        if (width <= 0.0f)
        {
            continue;
        }

        Color color = ResolveAboveBelowMeanColor(series.GetPointColor(index), series.GetValues()[index], aboveBelowMeanStyle);
        color.a *= state.GetItemAlpha(index, count);

        RectShape rect;
        rect.SetPosition(layout.left, layout.top);
        rect.SetSize(width, layout.height);
        rect.SetColor(color);
        rect.Draw(renderer);
    }
}

void BarChart::DrawLeftToRight(ChartRenderer& renderer)
{
    const Animation::RenderState& state = renderer.GetRenderState();
    const size_t count = barLayouts.size();
    const float frontier = plotArea.x + plotArea.width * state.progress;

    for (size_t index = 0; index < count; ++index)
    {
        const BarLayout& layout = barLayouts[index];
        const float localProgress = state.GetItemProgress(index, count);
        const float visibleWidth = state.revealMode == Animation::RevealMode::Simultaneous
            ? (std::min)(layout.width, frontier - layout.left)
            : layout.width * localProgress;
        if (visibleWidth <= 0.0f)
        {
            continue;
        }

        Color color = ResolveAboveBelowMeanColor(series.GetPointColor(index), series.GetValues()[index], aboveBelowMeanStyle);
        color.a *= state.GetItemAlpha(index, count);

        RectShape rect;
        rect.SetPosition(layout.left, layout.top);
        rect.SetSize(visibleWidth, layout.height);
        rect.SetColor(color);
        rect.Draw(renderer);
    }
}
