#include "NumericYAxis.h"

#include "ChartRenderer.h"
#include "AxisTextLayout.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <windows.h>

namespace
{
std::wstring Utf8ToUtf16(const std::string& value)
{
    if (value.empty() || value.size() > static_cast<std::size_t>((std::numeric_limits<int>::max)()))
        return {};
    const int size = static_cast<int>(value.size());
    const int required = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), size, nullptr, 0);
    if (required <= 0) return {};
    std::wstring result(static_cast<std::size_t>(required), L'\0');
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        size, result.data(), required) == required ? result : std::wstring{};
}
}

void ApplyNumericYAxisGeometry(
    const NumericYAxisLayout& layout, Grid& grid, Axis& yAxis)
{
    if (!layout.valid)
    {
        grid.SetHorizontalLines({});
        yAxis.ClearNormalizedTickPositions();
        return;
    }
    std::vector<float> gridPositions;
    std::vector<float> axisPositions;
    gridPositions.reserve(layout.visibleTicks.size());
    axisPositions.reserve(layout.visibleTicks.size());
    for (const NumericYAxisTick& tick : layout.visibleTicks)
    {
        gridPositions.push_back(tick.pixelY);
        axisPositions.push_back(tick.normalizedAxisPosition);
    }
    grid.SetHorizontalLines(gridPositions);
    yAxis.SetNormalizedTickPositions(axisPositions);
}

std::vector<NumericYAxisLabelCommand> BuildNumericYAxisLabelCommands(
    const NumericYAxisLayout& layout,
    float axisBaselineX,
    float tickLength,
    Color axisColor,
    float axisOpacity,
    float renderAlpha,
    TextRect objectClip,
    float labelSize)
{
    std::vector<NumericYAxisLabelCommand> commands;
    if (!layout.valid || layout.visibleTicks.empty() ||
        !std::isfinite(axisBaselineX) || !std::isfinite(tickLength) ||
        ClampTextOpacity(axisOpacity) == 0.0f ||
        ClampTextOpacity(renderAlpha) == 0.0f)
        return commands;

    commands.reserve(layout.visibleTicks.size());
    for (const NumericYAxisTick& tick : layout.visibleTicks)
    {
        std::wstring text = Utf8ToUtf16(tick.label);
        if (!IsDrawableText(text) || !std::isfinite(tick.pixelY)) continue;
        TextStyle style;
        style.fontSize = labelSize;
        style.color = PackTextRgb(axisColor);
        style.opacity = axisOpacity;
        style.renderAlpha = renderAlpha;
        style.horizontalAlignment = tickLength < 0.0f
            ? TextHorizontalAlignment::Left : TextHorizontalAlignment::Right;
        style.verticalAlignment = TextVerticalAlignment::Middle;
        style.clipRect = objectClip;
        commands.push_back({std::move(text),
            {axisBaselineX - tickLength +
                (tickLength < 0.0f ? kAxisTickLabelGap : -kAxisTickLabelGap),
             tick.pixelY},
            std::move(style), tick.value});
    }
    return commands;
}

void DrawNumericYAxisLabels(
    ChartRenderer& renderer,
    NumericYAxisChartKind chartKind,
    const NumericYAxisLayout& layout,
    const Axis& yAxis,
    TextRect objectClip,
    Color labelColor,
    float labelSize)
{
    const float renderAlpha = renderer.GetRenderState().alpha;
    if (!ShouldDrawNumericYAxisLabels(chartKind, layout.valid,
        yAxis.IsVisible(), renderAlpha))
        return;
    ITextRenderBackend* textBackend = renderer.GetTextRenderBackend();
    if (textBackend == nullptr) return;

    const auto commands = BuildNumericYAxisLabelCommands(layout,
        yAxis.GetBaselineX(), yAxis.GetTickLength() * yAxis.GetTickDirection(), labelColor,
        static_cast<float>(yAxis.GetOpacity()) / 100.0f,
        renderAlpha, objectClip, labelSize);
    float maximumHeight = 0.0f;
    for (const auto& command : commands)
        maximumHeight = (std::max)(maximumHeight,
            textBackend->MeasureText(command.text, command.style).height);
    const float spacing = commands.size() > 1
        ? std::abs(commands.back().position.y - commands.front().position.y) /
            static_cast<float>(commands.size() - 1)
        : maximumHeight + kAxisTickLabelGap;
    const int skip = ComputeAxisLabelSkipFactor(maximumHeight, spacing);
    for (size_t index = 0; index < commands.size(); ++index)
    {
        if (index % static_cast<size_t>(skip) != 0 && index + 1 != commands.size()) continue;
        const auto& command = commands[index];
        // Text failures remain local to the individual label.
        textBackend->DrawFormalText(
            {command.text, command.position, command.style});
    }
}
