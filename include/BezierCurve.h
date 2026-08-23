#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <type_traits>

constexpr size_t MaxCurveNodes = 16;
constexpr uint32_t kCurveTangentAligned = 1;

// Version 1 is retained solely for migration of the first PR #19 format.
struct SerializedBezierCurve
{
    uint32_t version = 1;
    float x1 = 0.0f, y1 = 0.0f, x2 = 1.0f, y2 = 1.0f;
};

struct SerializedCurveNode
{
    float x = 0.0f, y = 0.0f;
    float inDx = 0.0f, inDy = 0.0f;
    float outDx = 0.0f, outDy = 0.0f;
    uint32_t flags = 0;
};

struct SerializedAnimationCurve
{
    uint32_t version = 2;
    uint32_t count = 2;
    SerializedCurveNode nodes[MaxCurveNodes]{};
};

static_assert(std::is_standard_layout_v<SerializedAnimationCurve>);
static_assert(std::is_trivially_copyable_v<SerializedAnimationCurve>);
static_assert(sizeof(SerializedAnimationCurve) <= 1024);

inline SerializedAnimationCurve DefaultAnimationCurve()
{
    SerializedAnimationCurve curve{};
    curve.nodes[0] = { 0, 0, 0, 0, 1.0f / 3.0f, 1.0f / 3.0f, kCurveTangentAligned };
    curve.nodes[1] = { 1, 1, -1.0f / 3.0f, -1.0f / 3.0f, 0, 0, kCurveTangentAligned };
    return curve;
}

inline bool IsValidAnimationCurve(const SerializedAnimationCurve& curve)
{
    if (curve.version != 2 || curve.count < 2 || curve.count > MaxCurveNodes) return false;
    for (uint32_t index = 0; index < curve.count; ++index)
    {
        const auto& node = curve.nodes[index];
        if (!std::isfinite(node.x) || !std::isfinite(node.y) || !std::isfinite(node.inDx) || !std::isfinite(node.inDy) || !std::isfinite(node.outDx) || !std::isfinite(node.outDy) || node.x < 0 || node.x > 1 || node.y < 0 || node.y > 1) return false;
        if ((index == 0 && node.x != 0) || (index + 1 == curve.count && node.x != 1)) return false;
        if (index && node.x <= curve.nodes[index - 1].x) return false;
        if (index && node.inDx > 0) return false;
        if (index + 1 < curve.count && node.outDx < 0) return false;
        if (index && node.x + node.inDx < curve.nodes[index - 1].x) return false;
        if (index + 1 < curve.count && node.x + node.outDx > curve.nodes[index + 1].x) return false;
    }
    return true;
}

inline SerializedAnimationCurve MigrateBezierCurve(const SerializedBezierCurve& old)
{
    SerializedAnimationCurve curve = DefaultAnimationCurve();
    if (old.version == 1 && std::isfinite(old.x1) && std::isfinite(old.y1) && std::isfinite(old.x2) && std::isfinite(old.y2) && old.x1 >= 0 && old.x1 <= old.x2 && old.x2 <= 1 && old.y1 >= 0 && old.y1 <= 1 && old.y2 >= 0 && old.y2 <= 1)
    {
        curve.nodes[0].outDx = old.x1; curve.nodes[0].outDy = old.y1;
        curve.nodes[1].inDx = old.x2 - 1.0f; curve.nodes[1].inDy = old.y2 - 1.0f;
    }
    return curve;
}

inline float EvaluateCubic(float u, float p0, float p1, float p2, float p3)
{
    const float inverse = 1.0f - u;
    return inverse * inverse * inverse * p0 + 3 * inverse * inverse * u * p1 + 3 * inverse * u * u * p2 + u * u * u * p3;
}
inline float EvaluateCubicDerivative(float u, float p0, float p1, float p2, float p3)
{
    const float inverse = 1.0f - u;
    return 3 * inverse * inverse * (p1 - p0) + 6 * inverse * u * (p2 - p1) + 3 * u * u * (p3 - p2);
}
inline float EvaluateAnimationCurve(const SerializedAnimationCurve& curve, float time)
{
    if (!IsValidAnimationCurve(curve)) return std::clamp(time, 0.0f, 1.0f);
    time = std::clamp(time, 0.0f, 1.0f);
    uint32_t index = 0; while (index + 1 < curve.count - 1 && time > curve.nodes[index + 1].x) ++index;
    const auto& left = curve.nodes[index]; const auto& right = curve.nodes[index + 1];
    const float p1x = left.x + left.outDx, p2x = right.x + right.inDx;
    float u = std::clamp((time - left.x) / (right.x - left.x), 0.0f, 1.0f);
    for (int iteration = 0; iteration < 6; ++iteration) { const float slope = EvaluateCubicDerivative(u, left.x, p1x, p2x, right.x); if (std::fabs(slope) < 1e-5f) break; const float next = u - (EvaluateCubic(u, left.x, p1x, p2x, right.x) - time) / slope; if (next < 0 || next > 1) break; u = next; }
    float low = 0, high = 1; for (int iteration = 0; iteration < 18; ++iteration) { const float value = EvaluateCubic(u, left.x, p1x, p2x, right.x); if (std::fabs(value - time) < 1e-5f) break; if (value < time) low = u; else high = u; u = (low + high) * .5f; }
    return std::clamp(EvaluateCubic(u, left.y, left.y + left.outDy, right.y + right.inDy, right.y), 0.0f, 1.0f);
}
