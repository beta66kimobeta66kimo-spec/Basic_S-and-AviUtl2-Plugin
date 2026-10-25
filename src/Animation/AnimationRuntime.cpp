#include "Animation/AnimationRuntime.h"

#include "Animation/AnimationExecutor.h"

#include <algorithm>

namespace Animation
{
    AnimationStyle AnimationStyleFromItemValue(int value)
    {
        switch (value)
        {
        case 1: // Historical Sweep.
        case 4: return AnimationStyle::Sweep;
        case 2: // Historical Sector Grow.
        case 3:
        case 6: return AnimationStyle::Grow;
        case 5: return AnimationStyle::Fade;
        case 7: return AnimationStyle::CenterExpand;
        default: return AnimationStyle::None;
        }
    }

    AnimationCurve AnimationCurveFromItemValue(int value)
    {
        switch (value)
        {
        case 1: return AnimationCurve::EaseIn;
        case 2: return AnimationCurve::EaseOut;
        case 3: return AnimationCurve::EaseInOut;
        default: return AnimationCurve::Linear;
        }
    }

    RevealMode RevealModeFromItemValue(int value)
    {
        return value == 1 ? RevealMode::Sequential : RevealMode::Simultaneous;
    }

    AnimationContext BuildAnimationContext(const RuntimeSettings& settings)
    {
        AnimationContext context;
        context.progress = settings.enabled ? std::clamp(settings.rawProgress, 0.0f, 1.0f) : 1.0f;
        if (settings.enabled && settings.curve != nullptr && IsValidAnimationCurve(*settings.curve))
        {
            const float curveValue = EvaluateAnimationCurve(*settings.curve, context.progress);
            context.progress = std::clamp((settings.startValue + (settings.endValue - settings.startValue) * curveValue) / 100.0f, 0.0f, 1.0f);
        }
        context.curve = AnimationCurveFromItemValue(settings.easing);
        context.style = settings.enabled ? AnimationStyleFromItemValue(settings.mode) : AnimationStyle::None;
        context.revealMode = settings.mode == 6
            ? RevealMode::Sequential
            : RevealModeFromItemValue(settings.revealMode);
        context.staggerFraction = settings.staggerFraction;
        context.staggerOrder = settings.staggerOrder;
        if (settings.staggerFraction > 0.0f)
            context.revealMode = RevealMode::Sequential;
        if (context.style == AnimationStyle::CenterExpand && !settings.polarChart && !settings.lineChart)
        {
            context.style = AnimationStyle::Grow;
        }
        return context;
    }

    RenderState BuildRenderState(const RuntimeSettings& settings)
    {
        const AnimationExecutor executor;
        return executor.Execute(BuildAnimationContext(settings));
    }
}
