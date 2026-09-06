#pragma once

#include "Animation/AnimationRuntime.h"
#include "ChartType.h"
#include "CompositeSnapshot.h"

#include <algorithm>

namespace CompositeFormal
{
[[nodiscard]] inline Animation::RuntimeSettings BuildAnimationSettings(
    const CompositeTransport::VisualSnapshot& visual,
    float hostProgress) noexcept
{
    ChartType chartType{};
    (void)TryGetSupportedChartType(visual.chartType, chartType);
    Animation::RuntimeSettings settings;
    settings.enabled = visual.animationEnabled != 0;
    settings.mode = visual.animationMode;
    settings.easing = visual.animationEasing;
    settings.revealMode = visual.animationRevealMode;
    settings.polarChart = chartType == ChartType::Polar;
    settings.lineChart = chartType == ChartType::Line ||
        chartType == ChartType::NormalDistribution;
    settings.rawProgress = (std::clamp)(hostProgress, 0.0f, 1.0f);
    settings.startValue = static_cast<float>(visual.animationStart);
    settings.endValue = static_cast<float>(visual.animationEnd);
    settings.curve = &visual.animationCurve;
    return settings;
}
}
