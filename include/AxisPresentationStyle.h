#pragma once

#include <cstdint>

inline constexpr float kDefaultAxisWidth = 3.0f;
inline constexpr float kDefaultAxisOpacity = 100.0f;
inline constexpr float kDefaultAxisTickLength = 10.0f;
inline constexpr float kDefaultAxisLabelSize = 13.0f;
inline constexpr float kDefaultAxisTitleSize = 15.0f;
inline constexpr std::uint32_t kDefaultAxisColor = 0x00FFFFFFu;

enum class XAxisPosition : std::int32_t { Bottom, Top, Zero, Custom };
enum class YAxisPosition : std::int32_t { Left, Right, Zero, Custom };
enum class AxisTitlePosition : std::int32_t { PlotEdge, FollowAxis };

struct AxisLinePlacement
{
    float coordinate = 0.0f;
    float annotationDirection = 1.0f;
    bool clampedToDomain = false;
    bool valid = false;
};

struct AxisPresentationStyle
{
    bool showXAxis = true;
    bool showYAxis = true;
    std::uint32_t axisColor = kDefaultAxisColor;
    float axisWidth = kDefaultAxisWidth;
    float axisOpacity = kDefaultAxisOpacity;
    // Per-axis/tick overrides are optional so old documents retain the
    // historical shared-axis appearance.
    bool useXAxisOverride = false;
    bool useYAxisOverride = false;
    std::uint32_t xAxisColor = kDefaultAxisColor;
    std::uint32_t yAxisColor = kDefaultAxisColor;
    float xAxisWidth = kDefaultAxisWidth;
    float yAxisWidth = kDefaultAxisWidth;
    float xAxisOpacity = kDefaultAxisOpacity;
    float yAxisOpacity = kDefaultAxisOpacity;
    bool useTickOverride = false;
    std::uint32_t tickColor = kDefaultAxisColor;
    float tickWidth = kDefaultAxisWidth;
    bool showXTicks = true;
    bool showYTicks = true;
    float tickLength = kDefaultAxisTickLength;
    bool showXLabels = true;
    bool showYLabels = true;
    float labelSize = kDefaultAxisLabelSize;
    bool followAxisColorForLabels = true;
    std::uint32_t labelColor = kDefaultAxisColor;
    float titleSize = kDefaultAxisTitleSize;
    bool followAxisColorForTitles = true;
    std::uint32_t titleColor = kDefaultAxisColor;
    XAxisPosition xPosition = XAxisPosition::Bottom;
    YAxisPosition yPosition = YAxisPosition::Left;
    double xCustomValue = 0.0;
    double yCustomValue = 0.0;
    AxisTitlePosition titlePosition = AxisTitlePosition::PlotEdge;
};

struct AxisPresentationVisibility
{
    bool baseline = false;
    bool ticks = false;
    bool labels = false;
    bool title = false;
};

[[nodiscard]] bool IsValidAxisPresentationStyle(const AxisPresentationStyle& style) noexcept;
[[nodiscard]] AxisPresentationStyle SanitizeAxisPresentationStyle(const AxisPresentationStyle& style) noexcept;
[[nodiscard]] AxisPresentationVisibility ResolveAxisPresentationVisibility(
    bool showAxis, bool showTicks, bool showLabels, bool titleEnabled,
    bool titleHasText) noexcept;
[[nodiscard]] std::uint32_t ResolveAxisLabelColor(const AxisPresentationStyle& style) noexcept;
[[nodiscard]] std::uint32_t ResolveAxisTitleColor(const AxisPresentationStyle& style) noexcept;
[[nodiscard]] float ComposeAxisAlpha(float elementAlpha,
    float axisOpacityPercent, float renderAlpha) noexcept;
[[nodiscard]] bool SupportsAxisPresentationStyle(int chartType) noexcept;
[[nodiscard]] AxisLinePlacement ResolveXAxisPlacement(XAxisPosition position,
    double customValue, double yMinimum, double yMaximum,
    float plotTop, float plotBottom) noexcept;
[[nodiscard]] AxisLinePlacement ResolveYAxisPlacement(YAxisPosition position,
    double customValue, double xMinimum, double xMaximum,
    float plotLeft, float plotRight) noexcept;
