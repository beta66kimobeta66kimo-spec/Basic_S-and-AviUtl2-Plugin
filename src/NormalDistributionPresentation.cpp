#include "NormalDistributionPresentation.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float kClipEpsilon = 1.0e-4f;

NormalDistributionPoint InterpolateAtX(const NormalDistributionPoint& a,
    const NormalDistributionPoint& b, float x)
{
    const float span = b.x - a.x;
    if (std::abs(span) <= kClipEpsilon) return {x, a.y};
    const float t = (x - a.x) / span;
    return {x, a.y + (b.y - a.y) * t};
}

std::vector<NormalDistributionPoint> ClipPolyline(
    const std::vector<NormalDistributionPoint>& source, float left, float right)
{
    std::vector<NormalDistributionPoint> result;
    if (source.size() < 2 || right <= left) return result;
    for (std::size_t index = 1; index < source.size(); ++index)
    {
        const auto& a = source[index - 1];
        const auto& b = source[index];
        if (b.x < left || a.x > right) continue;
        NormalDistributionPoint start = a, end = b;
        if (start.x < left) start = InterpolateAtX(a, b, left);
        if (end.x > right) end = InterpolateAtX(a, b, right);
        if (end.x + kClipEpsilon < start.x) continue;
        if (result.empty() || std::abs(result.back().x - start.x) > kClipEpsilon ||
            std::abs(result.back().y - start.y) > kClipEpsilon)
            result.push_back(start);
        result.push_back(end);
    }
    return result;
}

std::vector<NormalDistributionPoint> ClipPolygonEdge(
    const std::vector<NormalDistributionPoint>& input, float boundary,
    bool keepGreater)
{
    std::vector<NormalDistributionPoint> output;
    if (input.empty()) return output;
    const auto inside = [&](const NormalDistributionPoint& p) {
        return keepGreater ? p.x >= boundary - kClipEpsilon :
            p.x <= boundary + kClipEpsilon;
    };
    NormalDistributionPoint previous = input.back();
    bool previousInside = inside(previous);
    for (const auto& current : input)
    {
        const bool currentInside = inside(current);
        if (currentInside != previousInside)
            output.push_back(InterpolateAtX(previous, current, boundary));
        if (currentInside) output.push_back(current);
        previous = current;
        previousInside = currentInside;
    }
    return output;
}
}

bool IsValidDistributionExtent(double extent) noexcept
{
    return std::isfinite(extent) && extent >= 1.0 && extent <= 8.0;
}

AnimatedDistributionVisibility BuildAnimatedDistributionVisibility(
    float domainLeft, float domainRight, float meanX,
    const Animation::RenderState& renderState) noexcept
{
    AnimatedDistributionVisibility result;
    if (!std::isfinite(domainLeft) || !std::isfinite(domainRight) ||
        !std::isfinite(meanX) || domainRight <= domainLeft) return result;
    const float progress = std::clamp(renderState.progress, 0.0f, 1.0f);
    result.left = domainLeft;
    result.right = domainRight;
    if (renderState.style == Animation::AnimationStyle::Sweep)
        result.right = domainLeft + (domainRight - domainLeft) * progress;
    else if (renderState.style == Animation::AnimationStyle::CenterExpand)
    {
        result.left = meanX - (meanX - domainLeft) * progress;
        result.right = meanX + (domainRight - meanX) * progress;
    }
    result.valid = result.right > result.left + kClipEpsilon;
    return result;
}

VisibleNormalDistributionGeometry BuildVisibleNormalDistributionGeometry(
    const NormalDistributionGeometry& geometry,
    const AnimatedDistributionVisibility& visibility)
{
    VisibleNormalDistributionGeometry result;
    result.visibility = visibility;
    if (!geometry.valid || !visibility.valid) return result;
    result.curvePoints = ClipPolyline(geometry.curvePoints,
        visibility.left, visibility.right);
    for (const auto& source : geometry.intervalRegions)
    {
        auto polygon = ClipPolygonEdge(source.polygon, visibility.left, true);
        polygon = ClipPolygonEdge(polygon, visibility.right, false);
        if (polygon.size() < 3) continue;
        NormalDistributionIntervalRegion region = source;
        region.polygon = std::move(polygon);
        result.intervalRegions.push_back(std::move(region));
    }
    result.valid = result.curvePoints.size() >= 2;
    return result;
}

Color DistributionColor(std::uint32_t rgb, float opacityPercent,
    float renderAlpha) noexcept
{
    return {static_cast<float>((rgb >> 16) & 0xff) / 255.0f,
        static_cast<float>((rgb >> 8) & 0xff) / 255.0f,
        static_cast<float>(rgb & 0xff) / 255.0f,
        std::clamp(opacityPercent / 100.0f, 0.0f, 1.0f) *
            std::clamp(renderAlpha, 0.0f, 1.0f)};
}

Color DistributionIntervalColor(const NormalDistributionStyle& style,
    const NormalDistributionIntervalRegion& region, float renderAlpha) noexcept
{
    const int distance = region.lowerSigma >= 0 ? region.lowerSigma :
        -region.upperSigma;
    const float hierarchy = distance == 0 ? 1.0f : distance == 1 ? 0.67f : 0.42f;
    return DistributionColor(style.intervalColor,
        style.intervalOpacity * hierarchy, renderAlpha);
}
