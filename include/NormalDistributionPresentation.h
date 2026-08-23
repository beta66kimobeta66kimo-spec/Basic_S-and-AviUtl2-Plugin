#pragma once

#include "Animation/AnimationTypes.h"
#include "Color.h"
#include "NormalDistributionGeometry.h"

#include <cstdint>
#include <vector>

enum class DistributionMode { Normal = 0 };
enum class DistributionPercentageDisplayMode { Cumulative = 0, Region = 1 };

struct NormalDistributionStyle
{
    double extent = kNormalDistributionDefaultExtent;
    std::uint32_t curveColor = 0x002E73DB;
    float curveWidth = 2.5f;
    bool baselineEnabled = true;
    std::uint32_t baselineColor = 0x009EA8B5;
    float baselineWidth = 1.5f;
    bool meanLineEnabled = true;
    std::uint32_t meanLineColor = 0x00F28C32;
    float meanLineWidth = 1.5f;
    bool sigmaBoundariesEnabled = true;
    std::uint32_t sigmaBoundaryColor = 0x008994A3;
    float sigmaBoundaryWidth = 1.0f;
    bool intervalFillEnabled = true;
    std::uint32_t intervalColor = 0x00478FE8;
    float intervalOpacity = 24.0f;
    bool sigmaLabelsEnabled = true;
    bool percentageLabelsEnabled = false;
    DistributionPercentageDisplayMode percentageDisplay =
        DistributionPercentageDisplayMode::Cumulative;
};

struct AnimatedDistributionVisibility
{
    bool valid = false;
    float left = 0.0f;
    float right = 0.0f;
};

struct VisibleNormalDistributionGeometry
{
    bool valid = false;
    AnimatedDistributionVisibility visibility;
    std::vector<NormalDistributionPoint> curvePoints;
    std::vector<NormalDistributionIntervalRegion> intervalRegions;
};

[[nodiscard]] bool IsValidDistributionExtent(double extent) noexcept;
[[nodiscard]] AnimatedDistributionVisibility BuildAnimatedDistributionVisibility(
    float domainLeft, float domainRight, float meanX,
    const Animation::RenderState& renderState) noexcept;
[[nodiscard]] VisibleNormalDistributionGeometry BuildVisibleNormalDistributionGeometry(
    const NormalDistributionGeometry& geometry,
    const AnimatedDistributionVisibility& visibility);
[[nodiscard]] Color DistributionColor(std::uint32_t rgb, float opacityPercent,
    float renderAlpha = 1.0f) noexcept;
[[nodiscard]] Color DistributionIntervalColor(const NormalDistributionStyle& style,
    const NormalDistributionIntervalRegion& region, float renderAlpha = 1.0f) noexcept;

