#pragma once

#include <algorithm>
#include <cstddef>
#include <cmath>
#include <vector>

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

    enum class StaggerOrder
    {
        Forward,
        Reverse,
        CenterOut
    };

    inline float CalculateUnitProgress(float progress, size_t index,
        size_t itemCount, RevealMode revealMode) noexcept;
    inline float CalculateStaggeredProgress(float progress, size_t index,
        size_t itemCount, float staggerFraction,
        StaggerOrder order = StaggerOrder::Forward) noexcept;

    struct AnimationContext
    {
        float progress = 1.0f;
        AnimationCurve curve = AnimationCurve::Linear;
        AnimationStyle style = AnimationStyle::None;
        RevealMode revealMode = RevealMode::Simultaneous;
        float staggerFraction = 0.0f;
        StaggerOrder staggerOrder = StaggerOrder::Forward;
    };

    struct RenderState
    {
        float progress = 1.0f;
        float alpha = 1.0f;
        AnimationStyle style = AnimationStyle::None;
        RevealMode revealMode = RevealMode::Simultaneous;
        float staggerFraction = 0.0f;
        StaggerOrder staggerOrder = StaggerOrder::Forward;

        float GetItemProgress(size_t index, size_t itemCount) const
        {
            if (style == AnimationStyle::None)
            {
                return 1.0f;
            }
            return revealMode == RevealMode::Sequential
                ? (staggerFraction > 0.0f
                    ? CalculateStaggeredProgress(progress, index, itemCount,
                        staggerFraction, staggerOrder)
                    : CalculateUnitProgress(progress,index,itemCount,revealMode))
                : CalculateUnitProgress(progress, index, itemCount,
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

    inline float CalculateStaggeredProgress(float progress, size_t index,
        size_t itemCount, float staggerFraction, StaggerOrder order) noexcept
    {
        const float p = std::clamp(std::isfinite(progress) ? progress : 0.0f,
            0.0f, 1.0f);
        if (itemCount == 0 || index >= itemCount) return 0.0f;
        if (itemCount == 1) return p;
        const float stagger = std::clamp(
            std::isfinite(staggerFraction) ? staggerFraction : 0.0f,
            0.0f, 0.95f);
        std::size_t rank = index;
        if (order == StaggerOrder::Reverse) rank = itemCount - 1u - index;
        else if (order == StaggerOrder::CenterOut)
        {
            const double center = (static_cast<double>(itemCount) - 1.0) * 0.5;
            std::vector<std::size_t> indices(itemCount);
            for (std::size_t i = 0; i < itemCount; ++i) indices[i] = i;
            std::stable_sort(indices.begin(), indices.end(),
                [center](std::size_t a, std::size_t b)
                {
                    return std::abs(static_cast<double>(a) - center) <
                        std::abs(static_cast<double>(b) - center);
                });
            rank = static_cast<std::size_t>(std::find(indices.begin(),
                indices.end(), index) - indices.begin());
        }
        const float delay = stagger * static_cast<float>(rank) /
            static_cast<float>(itemCount - 1u);
        return std::clamp((p - delay) / (1.0f - stagger), 0.0f, 1.0f);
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
