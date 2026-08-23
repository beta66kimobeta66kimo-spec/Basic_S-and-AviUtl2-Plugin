#pragma once

#include <algorithm>
#include <cstddef>
#include <cmath>

namespace Animation
{
    enum class AnimationCurve
    {
        Linear,
        EaseIn,
        EaseOut,
        EaseInOut
    };

    enum class AnimationStyle
    {
        None,
        Grow,
        Sweep,
        Fade,
        CenterExpand
    };

    enum class RevealMode
    {
        Simultaneous,
        Sequential
    };

    inline float CalculateUnitProgress(float progress, size_t index,
        size_t itemCount, RevealMode revealMode) noexcept;

    struct AnimationContext
    {
        float progress = 1.0f;
        AnimationCurve curve = AnimationCurve::Linear;
        AnimationStyle style = AnimationStyle::None;
        RevealMode revealMode = RevealMode::Simultaneous;
    };

    struct RenderState
    {
        float progress = 1.0f;
        float alpha = 1.0f;
        AnimationStyle style = AnimationStyle::None;
        RevealMode revealMode = RevealMode::Simultaneous;

        float GetItemProgress(size_t index, size_t itemCount) const
        {
            if (style == AnimationStyle::None)
            {
                return 1.0f;
            }
            return CalculateUnitProgress(progress, index, itemCount,
                revealMode);
        }

        float GetItemAlpha(size_t index, size_t itemCount) const
        {
            return style == AnimationStyle::Fade &&
                    revealMode == RevealMode::Sequential
                ? GetItemProgress(index, itemCount)
                : 1.0f;
        }
    };

    inline float CalculateUnitProgress(float progress, size_t index,
        size_t itemCount, RevealMode revealMode) noexcept
    {
        const float clampedProgress = std::clamp(
            std::isfinite(progress) ? progress : 0.0f, 0.0f, 1.0f);
        if (revealMode == RevealMode::Simultaneous)
            return clampedProgress;
        if (itemCount == 0 || index >= itemCount)
            return 0.0f;
        return std::clamp(
            clampedProgress * static_cast<float>(itemCount)
                - static_cast<float>(index),
            0.0f, 1.0f);
    }

    inline float Evaluate(AnimationCurve curve, float progress)
    {
        const float clamped = std::clamp(progress, 0.0f, 1.0f);

        switch (curve)
        {
            case AnimationCurve::EaseIn:
                return clamped * clamped;
            case AnimationCurve::EaseOut:
                return 1.0f - (1.0f - clamped) * (1.0f - clamped);
            case AnimationCurve::EaseInOut:
            {
                if (clamped < 0.5f)
                {
                    const float t = clamped * 2.0f;
                    return 0.5f * t * t;
                }
                const float t = (clamped - 0.5f) * 2.0f;
                return 0.5f + 0.5f * (1.0f - (1.0f - t) * (1.0f - t));
            }
            case AnimationCurve::Linear:
            default:
                return clamped;
        }
    }
}
