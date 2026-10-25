#pragma once

#include "Application/DashboardState.h"
#include "Rendering/RgbaSurface.h"

#include <functional>
#include <string>

namespace Application
{
struct DashboardRenderResult
{
    bool success = false;
    Rendering::RgbaSurface surface;
    std::string failingCardId;
    std::wstring diagnostic;
};

using DashboardCardRenderer = std::function<bool(const DashboardCard&,
    int width, int height, double normalizedTime,
    Rendering::RgbaSurface& destination, std::wstring& diagnostic)>;

using EvaluatedDashboardCardRenderer = std::function<bool(const DashboardCard&,
    const EvaluatedDashboardCardAnimation&, int width, int height,
    Rendering::RgbaSurface& destination, std::wstring& diagnostic)>;

// Preview and PNG export share this exact explicit-time composition path.
[[nodiscard]] DashboardRenderResult RenderDashboardFrame(
    const DashboardState& dashboard, int width, int height,
    double normalizedTime, const DashboardCardRenderer& renderer);

// Canonical PR #113 explicit-time entry point. Preview, seek, static export at
// time t and video frames call this contract; it has no wall-clock dependency.
[[nodiscard]] DashboardRenderResult RenderDashboardFrameAtTime(
    const DashboardState& dashboard, int width, int height,
    double timeSeconds, const EvaluatedDashboardCardRenderer& renderer);
}
