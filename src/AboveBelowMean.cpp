#include "AboveBelowMean.h"

#include <cmath>

MeanPosition ClassifyMeanPosition(float value, float mean)
{
    if (!std::isfinite(value) || !std::isfinite(mean)) return MeanPosition::OnMean;
    const float delta = value - mean;
    if (delta > kMeanComparisonEpsilon) return MeanPosition::Above;
    if (delta < -kMeanComparisonEpsilon) return MeanPosition::Below;
    return MeanPosition::OnMean;
}

MeanSide ClassifyMeanSide(float value, float mean)
{
    return ClassifyMeanPosition(value, mean) == MeanPosition::Below
        ? MeanSide::Below : MeanSide::Above;
}

Color ResolveAboveBelowMeanColor(Color originalColor, float value, const AboveBelowMeanStyle& style)
{
    if (!style.enabled || !std::isfinite(value) || !std::isfinite(style.mean)) return originalColor;
    return ResolveAboveBelowMeanSideColor(originalColor, ClassifyMeanSide(value, style.mean), style);
}

Color ResolveAboveBelowMeanSideColor(Color originalColor, MeanSide side, const AboveBelowMeanStyle& style)
{
    if (!style.enabled) return originalColor;
    Color resolved = side == MeanSide::Above ? style.aboveColor : style.belowColor;
    resolved.a *= originalColor.a;
    return resolved;
}

MeanSegmentSplit SplitLineSegmentAtMean(const MeanValuePoint& start, const MeanValuePoint& end, float mean)
{
    MeanSegmentSplit result;
    if (!std::isfinite(start.value) || !std::isfinite(end.value) || !std::isfinite(mean)) return result;

    const float startDelta = start.value - mean;
    const float endDelta = end.value - mean;
    const MeanPosition startPosition = ClassifyMeanPosition(start.value, mean);
    const MeanPosition endPosition = ClassifyMeanPosition(end.value, mean);
    const bool crosses = (startPosition == MeanPosition::Above && endPosition == MeanPosition::Below) ||
        (startPosition == MeanPosition::Below && endPosition == MeanPosition::Above);
    if (!crosses)
    {
        const MeanSide side = startPosition == MeanPosition::Below || endPosition == MeanPosition::Below
            ? MeanSide::Below : MeanSide::Above;
        result.segments[0] = { start.x, start.y, end.x, end.y, side };
        result.count = 1;
        return result;
    }

    const float denominator = end.value - start.value;
    if (std::abs(denominator) <= kMeanComparisonEpsilon) return result;
    const float t = (mean - start.value) / denominator;
    if (!std::isfinite(t) || t <= 0.0f || t >= 1.0f) return result;
    const float crossX = start.x + (end.x - start.x) * t;
    const float crossY = start.y + (end.y - start.y) * t;
    result.segments[0] = { start.x, start.y, crossX, crossY, ClassifyMeanSide(start.value, mean) };
    result.segments[1] = { crossX, crossY, end.x, end.y, ClassifyMeanSide(end.value, mean) };
    result.count = 2;
    return result;
}
