#include "Animation/AnimatedLineGeometry.h"

#include <algorithm>
#include <cmath>

namespace Animation
{
    namespace
    {
        AnimatedLinePoint Interpolate(const AnimatedLinePoint& start, const AnimatedLinePoint& end, float x)
        {
            const float span = end.x - start.x;
            const float t = std::clamp((x - start.x) / span, 0.0f, 1.0f);
            return { x, start.y + (end.y - start.y) * t, start.value + (end.value - start.value) * t };
        }

        AnimatedLinePoint InterpolateByT(const AnimatedLinePoint& start, const AnimatedLinePoint& end, float t)
        {
            t = std::clamp(t, 0.0f, 1.0f);
            return { start.x + (end.x - start.x) * t,
                start.y + (end.y - start.y) * t,
                start.value + (end.value - start.value) * t };
        }

        void AppendIfDistinct(std::vector<AnimatedLinePoint>& points, const AnimatedLinePoint& point)
        {
            constexpr float epsilon = 1.0e-5f;
            if (points.empty() || std::abs(points.back().x - point.x) > epsilon ||
                std::abs(points.back().y - point.y) > epsilon || std::abs(points.back().value - point.value) > epsilon)
            {
                points.push_back(point);
            }
        }
    }

    std::vector<AnimatedLinePoint> BuildAnimatedLineGeometry(
        const std::vector<AnimatedLinePoint>& source,
        const RenderState& renderState,
        float revealLeft,
        float revealRight,
        float growBaselineY,
        float growBaselineValue)
    {
        const bool directionalSweep = renderState.style == AnimationStyle::Sweep;
        const bool centerExpand = renderState.style == AnimationStyle::CenterExpand;
        const bool verticalGrow = renderState.style == AnimationStyle::Grow;
        if (source.size() < 2)
        {
            return source;
        }

        if (verticalGrow)
        {
            if (!std::isfinite(growBaselineY) || !std::isfinite(growBaselineValue)) return source;
            const float progress = std::clamp(renderState.progress, 0.0f, 1.0f);
            std::vector<AnimatedLinePoint> animated = source;
            for (AnimatedLinePoint& point : animated)
            {
                point.y = growBaselineY + (point.y - growBaselineY) * progress;
                point.value = growBaselineValue + (point.value - growBaselineValue) * progress;
            }
            return animated;
        }

        if ((!directionalSweep && !centerExpand) || !std::isfinite(revealLeft) ||
            !std::isfinite(revealRight) || revealRight <= revealLeft)
        {
            return source;
        }

        bool strictlyIncreasingX = true;
        for (size_t index = 1; index < source.size(); ++index)
        {
            if (!std::isfinite(source[index].x) || source[index].x <= source[index - 1].x)
            {
                strictlyIncreasingX = false;
                break;
            }
        }

        // Explicit X preserves input row/path order. For duplicate or unsorted
        // X, reveal in observation-segment space instead of sorting or disabling
        // animation. Ordinal/monotonic paths retain the established X contract.
        if (!strictlyIncreasingX)
        {
            const float progress = std::clamp(renderState.progress, 0.0f, 1.0f);
            if (progress >= 1.0f) return source;
            const float segmentCount = static_cast<float>(source.size() - 1);
            const float begin = centerExpand ? segmentCount * (0.5f - progress * 0.5f) : 0.0f;
            const float end = centerExpand ? segmentCount * (0.5f + progress * 0.5f) : segmentCount * progress;
            std::vector<AnimatedLinePoint> visible;
            for (size_t index = 0; index + 1 < source.size(); ++index)
            {
                const float segmentBegin = static_cast<float>(index);
                const float segmentEnd = segmentBegin + 1.0f;
                if (segmentEnd < begin || segmentBegin > end) continue;
                const float localBegin = (std::max)(segmentBegin, begin) - segmentBegin;
                const float localEnd = (std::min)(segmentEnd, end) - segmentBegin;
                if (localEnd < localBegin) continue;
                AppendIfDistinct(visible, InterpolateByT(source[index], source[index + 1], localBegin));
                AppendIfDistinct(visible, InterpolateByT(source[index], source[index + 1], localEnd));
            }
            return visible;
        }

        const float firstX = source.front().x;
        const float lastX = source.back().x;
        const float progress = std::clamp(renderState.progress, 0.0f, 1.0f);
        // The animation layer owns the final visible path.  Formal Line,
        // Custom Preview, markers, and Mean-Difference Area all consume this
        // same pair of interpolated endpoints.
        const float span = lastX - firstX;
        const float leftBoundary = centerExpand
            ? firstX + span * (0.5f - progress * 0.5f)
            : firstX;
        const float rightBoundary = centerExpand
            ? firstX + span * (0.5f + progress * 0.5f)
            : firstX + span * progress;
        if (renderState.progress >= 1.0f)
        {
            return source;
        }

        std::vector<AnimatedLinePoint> visible;
        for (size_t index = 0; index + 1 < source.size(); ++index)
        {
            const AnimatedLinePoint& start = source[index];
            const AnimatedLinePoint& end = source[index + 1];
            if (end.x < leftBoundary || start.x > rightBoundary)
            {
                continue;
            }
            const float segmentLeft = (std::max)(start.x, leftBoundary);
            const float segmentRight = (std::min)(end.x, rightBoundary);
            if (segmentRight < segmentLeft)
            {
                continue;
            }
            AppendIfDistinct(visible, Interpolate(start, end, segmentLeft));
            AppendIfDistinct(visible, Interpolate(start, end, segmentRight));
        }
        return visible;
    }

    AnimatedLineDomain ResolveAnimatedLineDomain(
        const std::vector<AnimatedLinePoint>& points)
    {
        AnimatedLineDomain result;
        if (points.size() < 2) return result;
        float left = points.front().x;
        float right = points.front().x;
        if (!std::isfinite(left)) return result;
        for (const AnimatedLinePoint& point : points)
        {
            if (!std::isfinite(point.x)) return result;
            left = (std::min)(left, point.x);
            right = (std::max)(right, point.x);
        }
        constexpr float epsilon = 1.0e-5f;
        if (right - left <= epsilon) return result;
        result.valid = true;
        result.left = left;
        result.right = right;
        return result;
    }
}
