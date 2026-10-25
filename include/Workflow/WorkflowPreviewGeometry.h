#pragma once

#include <algorithm>
#include <cmath>
#include <optional>

namespace Workflow
{
struct PreviewRect
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    [[nodiscard]] constexpr int Right() const noexcept { return x + width; }
    [[nodiscard]] constexpr int Bottom() const noexcept { return y + height; }
    [[nodiscard]] constexpr bool IsValid() const noexcept
    {
        return width > 0 && height > 0;
    }
};

// A hosted page owns content coordinates. Scrolling maps content to the page
// viewport, while the preview renderer and hit testing always use the child
// window's local client coordinates. Renderers must never apply scrollOffset.
struct HostedPreviewGeometry
{
    PreviewRect content;
    PreviewRect viewport;
    PreviewRect client;
    int scrollOffset = 0;

    [[nodiscard]] constexpr bool IsValid() const noexcept
    {
        return content.IsValid() && viewport.IsValid() && client.IsValid() &&
            viewport.width == client.width && viewport.height == client.height;
    }
};

[[nodiscard]] constexpr HostedPreviewGeometry BuildHostedPreviewGeometry(
    const PreviewRect& content, int scrollOffset) noexcept
{
    const int safeScroll = (std::max)(scrollOffset, 0);
    return {content,
        {content.x, content.y - safeScroll, content.width, content.height},
        {0, 0, content.width, content.height}, safeScroll};
}

[[nodiscard]] inline std::optional<double> PreviewClientXToMathematicalX(
    double clientX, const PreviewRect& plot, double minimum,
    double maximum) noexcept
{
    if (!std::isfinite(clientX) || !std::isfinite(minimum) ||
        !std::isfinite(maximum) || !(maximum > minimum) || !plot.IsValid())
        return std::nullopt;
    const double clamped = (std::clamp)(clientX,
        static_cast<double>(plot.x), static_cast<double>(plot.Right()));
    const double t = (clamped - plot.x) / static_cast<double>(plot.width);
    const double result = minimum + t * (maximum - minimum);
    return std::isfinite(result) ? std::optional<double>{result} : std::nullopt;
}

[[nodiscard]] inline std::optional<double> MathematicalXToPreviewClientX(
    double value, const PreviewRect& plot, double minimum,
    double maximum) noexcept
{
    if (!std::isfinite(value) || !std::isfinite(minimum) ||
        !std::isfinite(maximum) || !(maximum > minimum) || !plot.IsValid())
        return std::nullopt;
    const double clamped = (std::clamp)(value, minimum, maximum);
    const double result = plot.x + (clamped - minimum) /
        (maximum - minimum) * plot.width;
    return std::isfinite(result) ? std::optional<double>{result} : std::nullopt;
}

[[nodiscard]] inline std::optional<double> PreviewClientYToMathematicalY(
    double clientY, const PreviewRect& plot, double minimum,
    double maximum) noexcept
{
    if (!std::isfinite(clientY) || !std::isfinite(minimum) ||
        !std::isfinite(maximum) || !(maximum > minimum) || !plot.IsValid())
        return std::nullopt;
    const double clamped = (std::clamp)(clientY,
        static_cast<double>(plot.y), static_cast<double>(plot.Bottom()));
    const double t = (static_cast<double>(plot.Bottom()) - clamped) /
        static_cast<double>(plot.height);
    const double result = minimum + t * (maximum - minimum);
    return std::isfinite(result) ? std::optional<double>{result} : std::nullopt;
}
}
