#pragma once

#include "BezierCurve.h"

#include <algorithm>
#include <cmath>

enum class StandaloneCurveHandle { FirstOutgoing, LastIncoming };

struct StandaloneCurvePoint { float x = 0.0f, y = 0.0f; };

[[nodiscard]] inline StandaloneCurvePoint StandaloneCurveHandlePoint(
    const SerializedAnimationCurve& curve, StandaloneCurveHandle handle) noexcept
{
    if (handle == StandaloneCurveHandle::FirstOutgoing)
        return {curve.nodes[0].x + curve.nodes[0].outDx,
            curve.nodes[0].y + curve.nodes[0].outDy};
    const auto& last = curve.nodes[curve.count - 1];
    return {last.x + last.inDx, last.y + last.inDy};
}

inline bool SetStandaloneCurveHandle(SerializedAnimationCurve& curve,
    StandaloneCurveHandle handle, float x, float y) noexcept
{
    if (!IsValidAnimationCurve(curve) || !std::isfinite(x) || !std::isfinite(y))
        return false;
    x = std::clamp(x, 0.0f, 1.0f);
    y = std::clamp(y, 0.0f, 1.0f);
    if (handle == StandaloneCurveHandle::FirstOutgoing)
    {
        curve.nodes[0].outDx = x - curve.nodes[0].x;
        curve.nodes[0].outDy = y - curve.nodes[0].y;
    }
    else
    {
        auto& last = curve.nodes[curve.count - 1];
        last.inDx = x - last.x;
        last.inDy = y - last.y;
    }
    return IsValidAnimationCurve(curve);
}
