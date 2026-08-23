#include "CurveRenderer.h"

#include "ChartRenderer.h"
#include "Color.h"
#include "LineClipping.h"
#include "LineRenderer.h"
#include "TextRenderer.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace
{
std::optional<float> MapCurveX(const CurveResult& curve,
    const DataModel::XPlotLayout& layout, double x)
{
    if (!layout.valid || !layout.domain.valid || curve.sampledPoints.empty())
        return std::nullopt;
    const double minimum = layout.domain.minimum;
    const double maximum = layout.domain.maximum;
    if (!std::isfinite(x) || !std::isfinite(minimum) || !std::isfinite(maximum) ||
        !(maximum > minimum)) return std::nullopt;
    const double ratio = (x - minimum) / (maximum - minimum);
    const double mapped = layout.dataLeft + ratio * (layout.dataRight - layout.dataLeft);
    return std::isfinite(mapped) ? std::optional<float>(static_cast<float>(mapped)) :
        std::nullopt;
}
}

void DrawCurveOverlay(ChartRenderer& renderer, const PlotArea& plotArea,
    const Scale& scale, const DataModel::XPlotLayout& xLayout,
    const CurveResult& curve, const CurveStyle& style)
{
    if (!curve.valid || curve.sampledPoints.size() < 2 ||
        !IsValidCurveStyle(style) || !xLayout.valid) return;
    Color color = Colors::FromInt(static_cast<int>(style.color));
    color.a = static_cast<float>(style.opacity / 100.0);
    for (std::size_t index = 1; index < curve.sampledPoints.size(); ++index)
    {
        const auto x0Mapped = MapCurveX(curve, xLayout,
            curve.sampledPoints[index - 1].x);
        const auto x1Mapped = MapCurveX(curve, xLayout,
            curve.sampledPoints[index].x);
        if (!x0Mapped || !x1Mapped) continue;
        float x0 = *x0Mapped;
        float y0 = scale.ValueToY(static_cast<float>(curve.sampledPoints[index - 1].y));
        float x1 = *x1Mapped;
        float y1 = scale.ValueToY(static_cast<float>(curve.sampledPoints[index].y));
        if (!std::isfinite(y0) || !std::isfinite(y1) ||
            !ClipLineSegmentToPlotArea(plotArea, x0, y0, x1, y1)) continue;
        DrawSolidLine(renderer, x0, y0, x1, y1,
            static_cast<float>(style.width), color);
    }
}

void DrawCurveModelInfo(ChartRenderer& renderer, const CurveResult& curve,
    const CurveModelInfoOptions& options, const PlotArea& plotArea,
    float chartLeft, float chartTop, float chartRight, float chartBottom,
    std::uint32_t color)
{
    ITextRenderBackend* backend = renderer.GetTextRenderBackend();
    const auto lines = BuildCurveModelInfoLines(curve, options);
    if (backend == nullptr || lines.empty() || !(chartRight > chartLeft) ||
        !(chartBottom > chartTop)) return;
    constexpr float padding = 8.0f;
    TextStyle style;
    style.fontSize = options.fontSize;
    style.color = color & 0x00FFFFFFu;
    style.renderAlpha = renderer.GetRenderState().alpha;
    style.clipRect = TextRect{chartLeft, chartTop, chartRight, chartBottom};
    const bool right = options.position == CurveModelInfoPosition::TopRight ||
        options.position == CurveModelInfoPosition::BottomRight;
    const bool bottom = options.position == CurveModelInfoPosition::BottomLeft ||
        options.position == CurveModelInfoPosition::BottomRight;
    style.horizontalAlignment = right ? TextHorizontalAlignment::Right :
        TextHorizontalAlignment::Left;
    float totalHeight = 0.0f;
    std::vector<TextMetrics> metrics;
    metrics.reserve(lines.size());
    for (const auto& line : lines)
    {
        metrics.push_back(backend->MeasureText(line, style));
        totalHeight += metrics.back().height;
    }
    const float plotRight = plotArea.x + plotArea.width;
    const float plotBottom = plotArea.y + plotArea.height;
    float y = bottom ? plotBottom - padding - totalHeight : plotArea.y + padding;
    const float x = right ? plotRight - padding : plotArea.x + padding;
    for (std::size_t index = 0; index < lines.size(); ++index)
    {
        backend->DrawFormalText({lines[index], {x, y}, style});
        y += metrics[index].height;
    }
}
