#pragma once

#include "CompositeFormalLayout.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cwchar>
#include <string>
#include <string_view>

namespace CompositeEditorView
{
inline constexpr double kMinimumZoom = 0.25;
inline constexpr double kMaximumZoom = 4.0;
inline constexpr std::array<double, 9> kZoomStops{
    0.25, 0.50, 0.75, 1.0, 1.25, 1.50, 2.0, 3.0, 4.0};

struct ViewState
{
    bool fit = true;
    double zoom = 1.0;
    double panX = 0.0;
    double panY = 0.0;
};

struct ElementRect
{
    double x = 0.0;
    double y = 0.0;
    double width = 0.0;
    double height = 0.0;
};

enum class Alignment
{
    Left, HorizontalCenter, Right, Top, VerticalCenter, Bottom
};

[[nodiscard]] inline ElementRect FitElementToCanvas(ElementRect element,
    double canvasWidth, double canvasHeight) noexcept
{
    if (!(element.width > 0.0) || !(element.height > 0.0) ||
        !(canvasWidth > 0.0) || !(canvasHeight > 0.0)) return element;
    const double scale = (std::min)(canvasWidth / element.width,
        canvasHeight / element.height);
    element.width *= scale;
    element.height *= scale;
    element.x = (canvasWidth - element.width) * 0.5;
    element.y = (canvasHeight - element.height) * 0.5;
    return element;
}

[[nodiscard]] inline ElementRect FillCanvas(double canvasWidth,
    double canvasHeight) noexcept
{
    return {0.0, 0.0, (std::max)(0.0, canvasWidth),
        (std::max)(0.0, canvasHeight)};
}

[[nodiscard]] inline ElementRect AlignElement(ElementRect element,
    double canvasWidth, double canvasHeight, Alignment alignment) noexcept
{
    switch (alignment)
    {
    case Alignment::Left: element.x = 0.0; break;
    case Alignment::HorizontalCenter:
        element.x = (canvasWidth - element.width) * 0.5; break;
    case Alignment::Right: element.x = canvasWidth - element.width; break;
    case Alignment::Top: element.y = 0.0; break;
    case Alignment::VerticalCenter:
        element.y = (canvasHeight - element.height) * 0.5; break;
    case Alignment::Bottom: element.y = canvasHeight - element.height; break;
    }
    element.x = (std::clamp)(element.x, 0.0,
        (std::max)(0.0, canvasWidth - element.width));
    element.y = (std::clamp)(element.y, 0.0,
        (std::max)(0.0, canvasHeight - element.height));
    return element;
}

[[nodiscard]] inline ElementRect ResizeWithAspect(ElementRect element,
    double value, bool widthChanged, double ratio) noexcept
{
    if (!(value > 0.0) || !(ratio > 0.0) || !std::isfinite(value) ||
        !std::isfinite(ratio)) return element;
    if (widthChanged)
    {
        element.width = value;
        element.height = value / ratio;
    }
    else
    {
        element.height = value;
        element.width = value * ratio;
    }
    return element;
}

[[nodiscard]] inline ElementRect NudgeElement(ElementRect element,
    double dx, double dy) noexcept
{
    element.x += dx;
    element.y += dy;
    return element;
}

[[nodiscard]] inline double ClampZoom(double value) noexcept
{
    if (!std::isfinite(value)) return 1.0;
    return (std::clamp)(value, kMinimumZoom, kMaximumZoom);
}

inline void SetZoom(ViewState& state, double zoom) noexcept
{
    state.fit = false;
    state.zoom = ClampZoom(zoom);
}

inline void ZoomIn(ViewState& state) noexcept
{
    const double current = state.fit ? state.zoom : ClampZoom(state.zoom);
    const auto found = std::upper_bound(kZoomStops.begin(), kZoomStops.end(),
        current + 1.0e-9);
    SetZoom(state, found == kZoomStops.end() ? kMaximumZoom : *found);
}

inline void ZoomOut(ViewState& state) noexcept
{
    const double current = state.fit ? state.zoom : ClampZoom(state.zoom);
    auto found = std::lower_bound(kZoomStops.begin(), kZoomStops.end(),
        current - 1.0e-9);
    if (found == kZoomStops.begin()) SetZoom(state, kMinimumZoom);
    else { --found; SetZoom(state, *found); }
}

inline void Center(ViewState& state) noexcept
{
    state.panX = 0.0;
    state.panY = 0.0;
}

[[nodiscard]] inline CompositeFormal::CanvasTransform CalculateCanvasTransform(
    int canvasWidth, int canvasHeight, double viewportLeft, double viewportTop,
    double viewportWidth, double viewportHeight, double dpiScale,
    ViewState& state) noexcept
{
    CompositeFormal::CanvasTransform result;
    if (canvasWidth <= 0 || canvasHeight <= 0 || viewportWidth <= 0.0 ||
        viewportHeight <= 0.0 || !std::isfinite(dpiScale) || dpiScale <= 0.0)
        return result;
    if (state.fit)
    {
        result = CompositeFormal::CalculateCanvasTransform(canvasWidth,
            canvasHeight, static_cast<int>(std::floor(viewportWidth)),
            static_cast<int>(std::floor(viewportHeight)));
        state.zoom = result.scale / dpiScale;
    }
    else
    {
        result.scale = ClampZoom(state.zoom) * dpiScale;
        result.width = canvasWidth * result.scale;
        result.height = canvasHeight * result.scale;
        result.left = (viewportWidth - result.width) * 0.5;
        result.top = (viewportHeight - result.height) * 0.5;
    }
    result.left += viewportLeft + state.panX;
    result.top += viewportTop + state.panY;
    return result;
}

[[nodiscard]] inline int ClampOpacity(int value) noexcept
{
    return (std::clamp)(value, 0, 100);
}

[[nodiscard]] inline bool TryParseOpacity(std::wstring_view text,
    bool clamp, int& value)
{
    const std::wstring input(text);
    wchar_t* end = nullptr;
    const double parsed = std::wcstod(input.c_str(), &end);
    if (end == input.c_str() || *end != L'\0' || !std::isfinite(parsed))
        return false;
    if (parsed <= 0.0) { if (!clamp && parsed < 0.0) return false; value = 0; return true; }
    if (parsed >= 100.0) { if (!clamp && parsed > 100.0) return false; value = 100; return true; }
    const int rounded = static_cast<int>(std::lround(parsed));
    if (!clamp && (rounded < 0 || rounded > 100)) return false;
    value = ClampOpacity(rounded);
    return true;
}
}
