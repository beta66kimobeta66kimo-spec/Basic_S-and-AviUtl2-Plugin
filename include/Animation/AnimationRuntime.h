#pragma once

#include "AnimationTypes.h"
#include "BezierCurve.h"

namespace Animation
{
    struct RuntimeSettings
    {
        bool enabled = false;
        int mode = 0;
        int easing = 0;
        int revealMode = 0;
        bool polarChart = false;
        float rawProgress = 1.0f;
        float startValue = 0.0f;
        float endValue = 100.0f;
        const SerializedAnimationCurve* curve = nullptr;
        bool lineChart = false;
        float staggerFraction = 0.0f;
        StaggerOrder staggerOrder = StaggerOrder::Forward;
    };

    AnimationStyle AnimationStyleFromItemValue(int value);
    AnimationCurve AnimationCurveFromItemValue(int value);
    RevealMode RevealModeFromItemValue(int value);
    AnimationContext BuildAnimationContext(const RuntimeSettings& settings);
    RenderState BuildRenderState(const RuntimeSettings& settings);
}
