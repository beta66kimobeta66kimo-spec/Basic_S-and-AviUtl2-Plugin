#pragma once

#include <algorithm>
#include <cmath>
#include <optional>

namespace Workflow
{
enum class TemporalSource
{
    InternalPlayback = 0,
    AviUtlHost = 1,
};

// The only time input accepted by generated visual evaluation. Callers map
// editor playback, scrub state, or a future Formal timeline into this bounded
// value before entering the resolver; the resolver never owns a clock.
struct TemporalEvaluationContext
{
    double normalizedProgress = 0.0;

    [[nodiscard]] static std::optional<TemporalEvaluationContext> FromUnit(
        double value) noexcept
    {
        if (!std::isfinite(value) || value < 0.0 || value > 1.0)
            return std::nullopt;
        return TemporalEvaluationContext{value};
    }

    [[nodiscard]] static std::optional<TemporalEvaluationContext> FromPercent(
        double value) noexcept
    {
        return FromUnit(value / 100.0);
    }

    [[nodiscard]] static std::optional<TemporalEvaluationContext> FromElapsed(
        double elapsedSeconds, double durationSeconds) noexcept
    {
        if (!std::isfinite(elapsedSeconds) || !std::isfinite(durationSeconds) ||
            elapsedSeconds < 0.0 || durationSeconds <= 0.0)
            return std::nullopt;
        return FromUnit((std::min)(elapsedSeconds / durationSeconds, 1.0));
    }

    // Adapter boundary for Host values. Reverse ranges are intentionally
    // supported: the ordered endpoints describe temporal direction, while
    // the returned context remains the same normalized 0..1 authority.
    [[nodiscard]] static std::optional<TemporalEvaluationContext> FromHostRange(
        double hostValue, double hostStart, double hostEnd) noexcept
    {
        if (!std::isfinite(hostValue) || !std::isfinite(hostStart) ||
            !std::isfinite(hostEnd) || hostStart == hostEnd)
            return std::nullopt;
        const double normalized = (hostValue - hostStart) /
            (hostEnd - hostStart);
        if (!std::isfinite(normalized)) return std::nullopt;
        return TemporalEvaluationContext{
            (std::clamp)(normalized, 0.0, 1.0)};
    }
};
}
