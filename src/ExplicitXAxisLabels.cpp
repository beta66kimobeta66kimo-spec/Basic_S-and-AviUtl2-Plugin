#include "ExplicitXAxisLabels.h"

#include "ChartRenderer.h"
#include "AxisTextLayout.h"

#include <algorithm>
#include <cmath>
#include <windows.h>

namespace
{
std::wstring Utf8ToUtf16(const std::string& value)
{
    if (value.empty()) return {};
    const int required = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (required <= 0) return {};
    std::wstring result(static_cast<std::size_t>(required), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), required) != required)
        return {};
    return result;
}
}

bool ShouldDrawExplicitXAxisLabels(
    ExplicitXAxisChartKind chartKind,
    bool hasDataSeries,
    DataModel::XLayoutMode xMode,
    bool layoutValid,
    bool axisVisible,
    float renderAlpha) noexcept
{
    const bool supported = chartKind == ExplicitXAxisChartKind::Line ||
        chartKind == ExplicitXAxisChartKind::Scatter;
    return supported && UsesExplicitNumericXAxis(hasDataSeries, xMode) &&
        layoutValid && axisVisible && std::isfinite(renderAlpha) && renderAlpha > 0.0f;
}

std::uint32_t PackTextRgb(Color color) noexcept
{
    const auto channel = [](float value)
    {
        value = (std::clamp)(std::isfinite(value) ? value : 0.0f, 0.0f, 1.0f);
        return static_cast<std::uint32_t>(std::lround(value * 255.0f));
    };
    return (channel(color.r) << 16) | (channel(color.g) << 8) | channel(color.b);
}

std::vector<ExplicitXAxisLabelCommand> BuildExplicitXAxisLabelCommands(
    const ExplicitXAxisLayout& layout,
    const PlotArea& plotArea,
    float axisBaselineY,
    float tickLength,
    Color axisColor,
    float axisOpacity,
    float renderAlpha,
    TextRect objectClip,
    float labelSize)
{
    std::vector<ExplicitXAxisLabelCommand> commands;
    if (!layout.valid || layout.visibleTicks.empty() ||
        !std::isfinite(plotArea.x) || !std::isfinite(plotArea.width) ||
        plotArea.width <= 0.0f || !std::isfinite(axisBaselineY) ||
        !std::isfinite(tickLength) || ClampTextOpacity(axisOpacity) == 0.0f ||
        ClampTextOpacity(renderAlpha) == 0.0f)
        return commands;

    commands.reserve(layout.visibleTicks.size());
    for (const ExplicitXAxisTick& tick : layout.visibleTicks)
    {
        if (!std::isfinite(tick.normalizedPosition)) continue;
        std::wstring text = Utf8ToUtf16(tick.label);
        if (!IsDrawableText(text)) continue;

        TextStyle style;
        style.fontSize = labelSize;
        style.color = PackTextRgb(axisColor);
        style.opacity = axisOpacity;
        style.renderAlpha = renderAlpha;
        style.horizontalAlignment = TextHorizontalAlignment::Center;
        style.verticalAlignment = tickLength < 0.0f
            ? TextVerticalAlignment::Bottom : TextVerticalAlignment::Top;
        style.clipRect = objectClip;
        commands.push_back({std::move(text),
            {plotArea.x + plotArea.width * static_cast<float>(tick.normalizedPosition),
             axisBaselineY + tickLength +
                (tickLength < 0.0f ? -kAxisTickLabelGap : kAxisTickLabelGap)},
            std::move(style), tick.normalizedPosition});
    }
    return commands;
}

void DrawExplicitXAxisLabels(
    ChartRenderer& renderer,
    ExplicitXAxisChartKind chartKind,
    bool hasDataSeries,
    DataModel::XLayoutMode xMode,
    const ExplicitXAxisLayout& layout,
    const PlotArea& plotArea,
    float axisBaselineY,
    float tickLength,
    Color axisColor,
    float axisOpacity,
    bool axisVisible,
    TextRect objectClip,
    float labelSize)
{
    const float renderAlpha = renderer.GetRenderState().alpha;
    if (!ShouldDrawExplicitXAxisLabels(chartKind, hasDataSeries, xMode,
        layout.valid, axisVisible, renderAlpha)) return;
    ITextRenderBackend* textBackend = renderer.GetTextRenderBackend();
    if (textBackend == nullptr) return;

    const auto commands = BuildExplicitXAxisLabelCommands(layout, plotArea,
        axisBaselineY, tickLength, axisColor, axisOpacity, renderAlpha,
        objectClip, labelSize);
    float maximumWidth = 0.0f;
    for (const auto& command : commands)
        maximumWidth = (std::max)(maximumWidth,
            textBackend->MeasureText(command.text, command.style).width);
    const float spacing = commands.size() > 1
        ? plotArea.width / static_cast<float>(commands.size() - 1) : plotArea.width;
    const int skip = ComputeAxisLabelSkipFactor(maximumWidth, spacing);
    for (size_t index = 0; index < commands.size(); ++index)
    {
        if (index % static_cast<size_t>(skip) != 0 && index + 1 != commands.size()) continue;
        const auto& command = commands[index];
        // Text failures are intentionally local: axis/grid/chart geometry has
        // already rendered and remains valid for this frame.
        textBackend->DrawFormalText({command.text, command.position, command.style});
    }
}
