#include "AxisTextLayout.h"

#include "ChartRenderer.h"

#include <cmath>

void DrawCartesianAxisTitles(ChartRenderer& renderer,
    const AxisTitleState& titles, const CartesianAxisTextLayout& layout,
    const Axis& xAxis, const Axis& yAxis,
    const AxisPresentationStyle& rawStyle, TextRect objectClip)
{
    const AxisPresentationStyle styleState = SanitizeAxisPresentationStyle(rawStyle);
    ITextRenderBackend* backend = renderer.GetTextRenderBackend();
    const float alpha = renderer.GetRenderState().alpha;
    if (backend == nullptr || !std::isfinite(alpha) || alpha <= 0.0f) return;
    const auto draw = [&](std::wstring_view text, TextPoint anchor,
        const Axis& axis, float rotation)
    {
        TextStyle style;
        style.fontSize = styleState.titleSize;
        style.color = ResolveAxisTitleColor(styleState);
        style.opacity = static_cast<float>(axis.GetOpacity()) / 100.0f;
        style.renderAlpha = alpha;
        style.horizontalAlignment = TextHorizontalAlignment::Center;
        style.verticalAlignment = rotation == 0.0f
            ? (layout.xTitleBelow ? TextVerticalAlignment::Top
                                  : TextVerticalAlignment::Bottom)
            : TextVerticalAlignment::Middle;
        style.rotationRadians = rotation;
        style.clipRect = objectClip;
        backend->DrawFormalText({text, anchor, style});
    };
    if (layout.drawXTitle && ShouldDrawAxisTitle(true, titles.xText,
        xAxis.IsVisible(), static_cast<float>(xAxis.GetOpacity()) / 100.0f, alpha))
        draw(titles.xText, layout.xTitleAnchor, xAxis, 0.0f);
    if (layout.drawYTitle && ShouldDrawAxisTitle(true, titles.yText,
        yAxis.IsVisible(), static_cast<float>(yAxis.GetOpacity()) / 100.0f, alpha))
        draw(titles.yText, layout.yTitleAnchor, yAxis,
            -1.57079632679489661923f);
}
