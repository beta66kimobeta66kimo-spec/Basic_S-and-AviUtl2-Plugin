#pragma once

#include "XYDataModel.h"

#include <cstdint>
#include <span>
#include <vector>

namespace BarPresentation
{
enum class BaselineMode
{
    Zero = 0,
    Mean = 1,
    PreviousValue = 2,
    Custom = 3,
};

enum class BarColorMode
{
    Series = 0,
    BaselineSign = 1,
    ChangeDirection = 2,
};

enum class BarDirection
{
    Negative = -1,
    Neutral = 0,
    Positive = 1,
};

struct BaselineResult
{
    bool valid = false;
    BaselineMode mode = BaselineMode::Zero;
    std::vector<double> baselineValues;
};

struct BarValueGeometry
{
    bool valid = false;
    double value = 0.0;
    double baseline = 0.0;
    double delta = 0.0;
    double lowValue = 0.0;
    double highValue = 0.0;
    bool aboveBaseline = false;
    bool belowBaseline = false;
    bool zeroHeight = true;
};

struct ScaleDomain
{
    bool valid = false;
    double minimum = 0.0;
    double maximum = 1.0;
};

struct DirectionResult
{
    bool valid = false;
    std::vector<BarDirection> directions;
};

struct ResolvedBarStyle
{
    uint32_t color = 0;
    int opacity = 100;
};

[[nodiscard]] BaselineMode BaselineModeFromHostValue(int value) noexcept;
[[nodiscard]] int BaselineModeToHostValue(BaselineMode mode) noexcept;
[[nodiscard]] BarColorMode BarColorModeFromHostValue(int value) noexcept;
[[nodiscard]] int BarColorModeToHostValue(BarColorMode mode) noexcept;

// Input is the post-transform display series. No raw/source identity is read
// or changed by baseline presentation.
[[nodiscard]] BaselineResult BuildBarBaseline(
    const DataModel::DataSeries& displaySeries, BaselineMode mode,
    double customBaseline);

[[nodiscard]] BarValueGeometry BuildBarValueGeometry(
    double value, double baseline) noexcept;

// Domain contains every value and injected baseline. Zero mode remains
// zero-inclusive because its baseline vector itself contains zero.
[[nodiscard]] ScaleDomain BuildBarScaleDomain(
    const std::vector<float>& values,
    const std::vector<double>& baselineValues) noexcept;

// Grow is defined in value space: baseline -> value.
[[nodiscard]] double InterpolateBarValue(
    const BarValueGeometry& geometry, double progress) noexcept;

// Uses the shared mean-comparison epsilon contract. Classification always
// describes the final display value, never an intermediate animation frame.
[[nodiscard]] BarDirection ClassifyBarDelta(double delta) noexcept;
[[nodiscard]] BarDirection ClassifyBarBaselineDirection(
    const BarValueGeometry& geometry) noexcept;
[[nodiscard]] DirectionResult BuildBarBaselineDirections(
    const DataModel::DataSeries& displaySeries,
    const BaselineResult& baselines);
[[nodiscard]] DirectionResult BuildBarChangeDirections(
    const DataModel::DataSeries& displaySeries);

// Presentation colors replace RGB only. Observation-owned opacity remains
// associated with the raw source row resolved by PR #31.
[[nodiscard]] ResolvedBarStyle ResolveBarPresentationStyle(
    BarColorMode mode, BarDirection direction, uint32_t sourceColor,
    int sourceOpacity, uint32_t positiveColor,
    uint32_t negativeColor) noexcept;

// One batch authority shared by Formal and Preview. Geometry/classification
// uses display order; source RGB/opacity has already been resolved from the
// raw observation identity by ObservationStyle.
[[nodiscard]] std::vector<ResolvedBarStyle> BuildResolvedBarStyles(
    const DataModel::DataSeries& displaySeries,
    const BaselineResult& baselines, BarColorMode mode,
    std::span<const ResolvedBarStyle> sourceStyles,
    uint32_t positiveColor, uint32_t negativeColor);

}
