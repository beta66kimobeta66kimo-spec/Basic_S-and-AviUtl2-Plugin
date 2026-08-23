#include "AreaGeometry.h"

#include <algorithm>
#include <cmath>

namespace
{
bool IsFinite(const AreaPoint& point) { return std::isfinite(point.x) && std::isfinite(point.y); }
bool SamePoint(const AreaPoint& left, const AreaPoint& right)
{
    return std::abs(left.x - right.x) <= kMeanComparisonEpsilon &&
        std::abs(left.y - right.y) <= kMeanComparisonEpsilon;
}

void NormalizePolygon(std::vector<AreaPoint>& polygon)
{
    std::vector<AreaPoint> normalized;
    normalized.reserve(polygon.size());
    for (const AreaPoint& point : polygon)
    {
        if (normalized.empty() || !SamePoint(normalized.back(), point)) normalized.push_back(point);
    }
    if (normalized.size() > 1 && SamePoint(normalized.front(), normalized.back())) normalized.pop_back();
    polygon = std::move(normalized);
}

bool HasPolygonArea(const std::vector<AreaPoint>& polygon)
{
    if (polygon.size() < 3) return false;
    double twiceArea = 0.0;
    for (size_t index = 0; index < polygon.size(); ++index)
    {
        const AreaPoint& current = polygon[index];
        const AreaPoint& next = polygon[(index + 1) % polygon.size()];
        twiceArea += static_cast<double>(current.x) * next.y - static_cast<double>(next.x) * current.y;
    }
    return std::abs(twiceArea) > kMeanComparisonEpsilon;
}

bool HasFillArea(const std::vector<AreaPoint>& line, float meanY)
{
    if (line.size() < 2) return false;
    float minimumX = line.front().x, maximumX = line.front().x;
    bool differsFromMean = false;
    for (const AreaPoint& point : line)
    {
        minimumX = (std::min)(minimumX, point.x); maximumX = (std::max)(maximumX, point.x);
        differsFromMean = differsFromMean || std::abs(point.y - meanY) > kMeanComparisonEpsilon;
    }
    return differsFromMean && maximumX - minimumX > kMeanComparisonEpsilon;
}

AreaPoint IntersectVertical(const AreaPoint& from, const AreaPoint& to, float x)
{
    const float dx = to.x - from.x;
    if (std::abs(dx) <= kMeanComparisonEpsilon) return { x, from.y };
    const float t = (x - from.x) / dx;
    return { x, from.y + (to.y - from.y) * t };
}

AreaPoint IntersectHorizontal(const AreaPoint& from, const AreaPoint& to, float y)
{
    const float dy = to.y - from.y;
    if (std::abs(dy) <= kMeanComparisonEpsilon) return { from.x, y };
    const float t = (y - from.y) / dy;
    return { from.x + (to.x - from.x) * t, y };
}

template <typename Inside, typename Intersect>
std::vector<AreaPoint> ClipEdge(const std::vector<AreaPoint>& input, Inside inside, Intersect intersect)
{
    std::vector<AreaPoint> output;
    if (input.empty()) return output;
    AreaPoint previous = input.back(); bool previousInside = inside(previous);
    for (const AreaPoint& current : input)
    {
        const bool currentInside = inside(current);
        if (currentInside != previousInside) output.push_back(intersect(previous, current));
        if (currentInside) output.push_back(current);
        previous = current; previousInside = currentInside;
    }
    return output;
}
}

std::vector<MeanDifferenceRegion> BuildMeanDifferenceRegions(
    const std::vector<MeanValuePoint>& points, float mean, float meanY)
{
    std::vector<MeanDifferenceRegion> result;
    if (points.size() < 2 || !std::isfinite(mean) || !std::isfinite(meanY)) return result;

    std::vector<AreaPoint> line;
    MeanSide activeSide = MeanSide::Above;
    bool hasActiveRegion = false;
    const auto finishRegion = [&]()
    {
        if (!hasActiveRegion || !HasFillArea(line, meanY)) { line.clear(); hasActiveRegion = false; return; }
        MeanDifferenceRegion region; region.side = activeSide; region.polygon = line;
        const AreaPoint endOnMean{ line.back().x, meanY };
        const AreaPoint startOnMean{ line.front().x, meanY };
        if (!SamePoint(region.polygon.back(), endOnMean)) region.polygon.push_back(endOnMean);
        if (!SamePoint(region.polygon.back(), startOnMean)) region.polygon.push_back(startOnMean);
        NormalizePolygon(region.polygon);
        if (HasPolygonArea(region.polygon)) result.push_back(std::move(region));
        line.clear(); hasActiveRegion = false;
    };
    const auto appendSegment = [&](const MeanColoredSegment& segment)
    {
        const AreaPoint start{ segment.x0, segment.y0 }, end{ segment.x1, segment.y1 };
        if (!IsFinite(start) || !IsFinite(end)) { finishRegion(); return; }
        if (!hasActiveRegion || segment.side != activeSide)
        {
            finishRegion(); activeSide = segment.side; line.push_back(start); hasActiveRegion = true;
        }
        else if (line.empty() || !SamePoint(line.back(), start))
        {
            // A discontinuity cannot be represented by one polygon safely.
            finishRegion(); activeSide = segment.side; line.push_back(start); hasActiveRegion = true;
        }
        if (line.empty() || !SamePoint(line.back(), end)) line.push_back(end);
    };

    for (size_t index = 0; index + 1 < points.size(); ++index)
    {
        const MeanValuePoint& start = points[index]; const MeanValuePoint& end = points[index + 1];
        if (!std::isfinite(start.x) || !std::isfinite(start.y) || !std::isfinite(start.value) ||
            !std::isfinite(end.x) || !std::isfinite(end.y) || !std::isfinite(end.value)) { finishRegion(); continue; }
        const MeanSegmentSplit split = SplitLineSegmentAtMean(start, end, mean);
        for (int segment = 0; segment < split.count; ++segment) appendSegment(split.segments[segment]);
    }
    finishRegion();
    return result;
}

std::vector<AreaPoint> ClipAreaPolygonToRect(const std::vector<AreaPoint>& polygon,
    float left, float top, float right, float bottom)
{
    if (polygon.size() < 3 || !std::isfinite(left) || !std::isfinite(top) || !std::isfinite(right) || !std::isfinite(bottom) || right <= left || bottom <= top) return {};
    for (const AreaPoint& point : polygon) if (!IsFinite(point)) return {};
    auto result = ClipEdge(polygon, [left](const AreaPoint& point) { return point.x >= left; }, [left](const AreaPoint& a, const AreaPoint& b) { return IntersectVertical(a, b, left); });
    result = ClipEdge(result, [right](const AreaPoint& point) { return point.x <= right; }, [right](const AreaPoint& a, const AreaPoint& b) { return IntersectVertical(a, b, right); });
    result = ClipEdge(result, [top](const AreaPoint& point) { return point.y >= top; }, [top](const AreaPoint& a, const AreaPoint& b) { return IntersectHorizontal(a, b, top); });
    result = ClipEdge(result, [bottom](const AreaPoint& point) { return point.y <= bottom; }, [bottom](const AreaPoint& a, const AreaPoint& b) { return IntersectHorizontal(a, b, bottom); });
    NormalizePolygon(result);
    return HasPolygonArea(result) ? result : std::vector<AreaPoint>{};
}

std::vector<AreaPoint> BuildBandPolygon(const std::vector<AreaPoint>& upper,
    const std::vector<AreaPoint>& lower)
{
    if (upper.size() < 2 || upper.size() != lower.size()) return {};
    std::vector<AreaPoint> polygon; polygon.reserve(upper.size() + lower.size());
    for (const AreaPoint& point : upper) { if (!IsFinite(point)) return {}; polygon.push_back(point); }
    for (auto point = lower.rbegin(); point != lower.rend(); ++point) { if (!IsFinite(*point)) return {}; polygon.push_back(*point); }
    return polygon;
}
