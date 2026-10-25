#include "FunctionAnimationGeometry.h"

#include <algorithm>
#include <cmath>

namespace
{
using FunctionSampling::FunctionCurveSegment;

CurvePoint Mix(const CurvePoint& a, const CurvePoint& b, double t) noexcept
{
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}

std::vector<double> BuildCumulativeLengths(const FunctionCurveSegment& segment)
{
    std::vector<double> cumulative(segment.points.size(), 0.0);
    for (std::size_t index = 1; index < segment.points.size(); ++index)
    {
        const auto& a = segment.points[index - 1];
        const auto& b = segment.points[index];
        const double length = std::hypot(b.x - a.x, b.y - a.y);
        cumulative[index] = cumulative[index - 1] +
            (std::isfinite(length) ? length : 0.0);
    }
    return cumulative;
}

CurvePoint PointAtDistance(const FunctionCurveSegment& segment,
    const std::vector<double>& cumulative, double distance)
{
    if (distance <= 0.0) return segment.points.front();
    if (distance >= cumulative.back()) return segment.points.back();
    const auto upper = std::upper_bound(cumulative.begin(), cumulative.end(),
        distance);
    const std::size_t right = static_cast<std::size_t>(
        upper - cumulative.begin());
    const std::size_t left = right - 1;
    const double span = cumulative[right] - cumulative[left];
    const double local = span > 1.0e-15
        ? (distance - cumulative[left]) / span : 1.0;
    return Mix(segment.points[left], segment.points[right], local);
}

FunctionCurveSegment SliceByDistance(const FunctionCurveSegment& segment,
    double startFraction, double endFraction)
{
    FunctionCurveSegment result;
    if (segment.points.size() < 2 || !(endFraction > startFraction))
        return result;
    if (startFraction <= 0.0 && endFraction >= 1.0) return segment;

    const auto cumulative = BuildCumulativeLengths(segment);
    const double total = cumulative.back();
    if (!std::isfinite(total) || total <= 1.0e-15) return result;
    const double start = std::clamp(startFraction, 0.0, 1.0) * total;
    const double end = std::clamp(endFraction, 0.0, 1.0) * total;
    if (!(end > start)) return result;

    result.points.push_back(PointAtDistance(segment, cumulative, start));
    for (std::size_t index = 1; index + 1 < segment.points.size(); ++index)
        if (cumulative[index] > start && cumulative[index] < end)
            result.points.push_back(segment.points[index]);
    const CurvePoint endpoint = PointAtDistance(segment, cumulative, end);
    if (result.points.empty() || result.points.back().x != endpoint.x ||
        result.points.back().y != endpoint.y)
        result.points.push_back(endpoint);
    return result;
}
}

FunctionSampling::FunctionCurveGeometry BuildAnimatedFunctionCurveGeometry(
    const FunctionSampling::FunctionCurveGeometry& geometry,
    const Animation::RenderState& state)
{
    FunctionSampling::FunctionCurveGeometry result;
    result.asymptotes = geometry.asymptotes;
    if (state.style == Animation::AnimationStyle::None ||
        state.style == Animation::AnimationStyle::Fade)
    {
        result.segments = geometry.segments;
        return result;
    }

    const std::size_t count = geometry.segments.size();
    result.segments.reserve(count);
    for (std::size_t index = 0; index < count; ++index)
    {
        const double progress = std::clamp(static_cast<double>(
            state.GetItemProgress(index, count)), 0.0, 1.0);
        double start = 0.0;
        double end = progress;
        if (state.style == Animation::AnimationStyle::CenterExpand)
        {
            start = 0.5 - progress * 0.5;
            end = 0.5 + progress * 0.5;
        }
        auto visible = SliceByDistance(geometry.segments[index], start, end);
        if (visible.points.size() >= 2)
            result.segments.push_back(std::move(visible));
    }
    return result;
}
