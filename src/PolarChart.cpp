#include "PolarChart.h"
#include "PolarRenderer.h"
#include "Color.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float kPi = 3.14159265358979323846f;
constexpr float kFullTurn = 2.0f * kPi;
constexpr float kMaxInnerRadiusRatio = 0.95f;

}

PolarChart::PolarChart() = default;

void PolarChart::AddValue(float v)
{
    values.push_back(v);
    pointColors.push_back(seriesColor);
}

void PolarChart::AddValue(float value, const Color& color)
{
    values.push_back(value);
    pointColors.push_back(color);
}

void PolarChart::SetSeriesColor(const Color& c)
{
    seriesColor = c;
}

void PolarChart::SetSeriesWidth(float width)
{
    (void)width;
}

void PolarChart::SetStyle(PolarStyle s)
{
    style = s;
}

void PolarChart::SetStartAngleDegrees(float degrees)
{
    startAngleDegrees = degrees;
}

void PolarChart::SetDirection(PolarDirection newDirection)
{
    direction = newDirection;
}

void PolarChart::SetInnerRadiusRatio(float ratio)
{
    innerRadiusRatio = std::clamp(ratio, 0.0f, kMaxInnerRadiusRatio);
}

void PolarChart::SetSliceBorderEnabled(bool enabled)
{
    sliceBorderEnabled = enabled;
}

void PolarChart::SetSliceBorderColor(const Color& color)
{
    sliceBorderColor = color;
}

void PolarChart::SetSliceBorderWidth(float width)
{
    sliceBorderWidth = width;
}

void PolarChart::SetBackgroundVisible(bool visible)
{
    GetBackground().SetVisible(visible);
}

void PolarChart::SetBackgroundColor(const Color& color)
{
    GetBackground().SetFillColor(color);
}

void PolarChart::SetBackgroundOpacity(int opacity)
{
    GetBackground().SetOpacity(opacity);
}

void PolarChart::SetBackgroundBorderColor(const Color& color)
{
    GetBackground().SetBorderColor(color);
}

void PolarChart::SetBackgroundBorderThickness(float thickness)
{
    GetBackground().SetBorderThickness(thickness);
}

void PolarChart::SetBackgroundBorderOpacity(int opacity)
{
    GetBackground().SetBorderOpacity(opacity);
}

void PolarChart::SetGridVisible(bool visible)
{
    (void)visible;
}

void PolarChart::SetGridColor(const Color& color)
{
    (void)color;
}

void PolarChart::SetGridRows(int rows)
{
    (void)rows;
}

void PolarChart::SetGridColumns(int columns)
{
    (void)columns;
}

void PolarChart::SetGridThickness(float thickness)
{
    (void)thickness;
}

void PolarChart::SetGridOpacity(int opacity)
{
    (void)opacity;
}

void PolarChart::SetAxisColor(const Color& color)
{
    (void)color;
}

void PolarChart::SetAxisThickness(float thickness)
{
    (void)thickness;
}

void PolarChart::SetAxisOpacity(int opacity)
{
    (void)opacity;
}

void PolarChart::BuildSectors()
{
    sectors.clear();

    float total = 0.0f;
    float maxValue = 0.0f;

    for (float value : values)
    {
        total += value;
        maxValue = (std::max)(maxValue, value);
    }

    if (total <= 0.0f || maxValue <= 0.0f)
    {
        return;
    }

    const float directionSign = direction == PolarDirection::Clockwise
        ? 1.0f
        : -1.0f;
    float angle = startAngleDegrees * kPi / 180.0f;

    for (size_t index = 0; index < values.size(); ++index)
    {
        const float value = values[index];
        const float angleSpan = value / total * kFullTurn * directionSign;

        PolarSector sector{};
        sector.startAngle = angle;
        sector.endAngle = angle + angleSpan;
        sector.innerRadius = 0.0f;
        sector.outerRadius = style == PolarStyle::Pie
            ? 1.0f
            : value / maxValue;
        sector.color = index < pointColors.size() ? pointColors[index] : seriesColor;
        sector.borderEnabled = sliceBorderEnabled;
        sector.borderColor = sliceBorderColor;
        sector.borderWidth = sliceBorderWidth;
        sectors.push_back(sector);

        angle = sector.endAngle;
    }
}

void PolarChart::DrawChart(ChartRenderer& renderer)
{
    BuildSectors();
    if (sectors.empty())
    {
        return;
    }

    const float centerX = plotArea.x + plotArea.width * 0.5f;
    const float centerY = plotArea.y + plotArea.height * 0.5f;
    constexpr float kPadding = 12.0f;

    float maxRadius = (std::min)(plotArea.width, plotArea.height) * 0.5f - kPadding;
    maxRadius = (std::max)(maxRadius, 0.0f);

    for (PolarSector& sector : sectors)
    {
        if (style == PolarStyle::Pie)
        {
            sector.innerRadius = innerRadiusRatio * maxRadius;
            sector.outerRadius = maxRadius;
        }
        else
        {
            // Rose petals retain their value-scaled outer radius, but share
            // the same fixed donut-hole baseline as the custom preview.
            sector.innerRadius = innerRadiusRatio * maxRadius;
            sector.outerRadius = sector.innerRadius +
                (maxRadius - sector.innerRadius) * sector.outerRadius;
        }
    }

    const Animation::RenderState& state = renderer.GetRenderState();
    std::vector<PolarSector> renderedSectors;
    renderedSectors.reserve(sectors.size());

    if (state.style == Animation::AnimationStyle::Grow)
    {
        for (size_t index = 0; index < sectors.size(); ++index)
        {
            const float localProgress = state.GetItemProgress(index, sectors.size());
            if (localProgress <= 0.0f)
            {
                continue;
            }

            PolarSector sector = sectors[index];
            sector.outerRadius = sector.innerRadius +
                (sector.outerRadius - sector.innerRadius) * localProgress;
            renderedSectors.push_back(sector);
        }
        DrawPolarSectors(renderer, renderedSectors, centerX, centerY);
        return;
    }

    if (state.style == Animation::AnimationStyle::Sweep ||
        state.style == Animation::AnimationStyle::CenterExpand)
    {
        for (size_t index = 0; index < sectors.size(); ++index)
        {
            const float localProgress = state.GetItemProgress(index, sectors.size());
            if (localProgress <= 0.0f)
            {
                continue;
            }

            PolarSector sector = sectors[index];
            const float angleSpan = sector.endAngle - sector.startAngle;
            if (std::abs(angleSpan) <= 1e-6f)
            {
                continue;
            }

            if (state.style == Animation::AnimationStyle::Sweep)
            {
                sector.endAngle = sector.startAngle + angleSpan * localProgress;
            }
            else
            {
                const float centerAngle = (sector.startAngle + sector.endAngle) * 0.5f;
                const float halfSpan = angleSpan * localProgress * 0.5f;
                sector.startAngle = centerAngle - halfSpan;
                sector.endAngle = centerAngle + halfSpan;
            }

            renderedSectors.push_back(sector);
        }

        DrawPolarSectors(renderer, renderedSectors, centerX, centerY);
        return;
    }
    for (size_t index = 0; index < sectors.size(); ++index)
    {
        PolarSector sector = sectors[index];
        sector.color.a *= state.GetItemAlpha(index, sectors.size());
        renderedSectors.push_back(sector);
    }

    DrawPolarSectors(renderer, renderedSectors, centerX, centerY);
}


