#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>

namespace CompositeSemanticState
{
inline constexpr std::size_t kAxisTitleUtf8Budget = 416;
inline constexpr std::size_t kFunctionDefinitionUtf8Budget = 256;
inline constexpr std::size_t kHeatmapLabelUtf8Budget = 384;
inline constexpr std::size_t kBackgroundPathUtf8Budget = 384;

enum class TextError
{
    None,
    TooLong,
    InvalidUtf8,
    EmbeddedNull,
    InvalidBoundary
};

template<std::size_t Capacity>
struct BoundedUtf8
{
    std::uint32_t byteLength = 0;
    std::array<char, Capacity> bytes{};
};

template<std::size_t Capacity>
struct BoundedUtf8Pair
{
    std::uint32_t firstBytes = 0;
    std::uint32_t secondBytes = 0;
    std::array<char, Capacity> bytes{};
};

[[nodiscard]] inline TextError ValidateUtf8(std::string_view value) noexcept
{
    for (std::size_t i = 0; i < value.size();)
    {
        const auto lead = static_cast<unsigned char>(value[i]);
        if (lead == 0) return TextError::EmbeddedNull;
        std::size_t count = 0;
        std::uint32_t codePoint = 0;
        if (lead <= 0x7f) { count = 1; codePoint = lead; }
        else if (lead >= 0xc2 && lead <= 0xdf)
        { count = 2; codePoint = lead & 0x1f; }
        else if (lead >= 0xe0 && lead <= 0xef)
        { count = 3; codePoint = lead & 0x0f; }
        else if (lead >= 0xf0 && lead <= 0xf4)
        { count = 4; codePoint = lead & 0x07; }
        else return TextError::InvalidUtf8;
        if (i + count > value.size()) return TextError::InvalidBoundary;
        for (std::size_t offset = 1; offset < count; ++offset)
        {
            const auto byte = static_cast<unsigned char>(value[i + offset]);
            if ((byte & 0xc0) != 0x80) return TextError::InvalidUtf8;
            codePoint = (codePoint << 6) | (byte & 0x3f);
        }
        if ((count == 3 && codePoint < 0x800) ||
            (count == 4 && codePoint < 0x10000) ||
            (codePoint >= 0xd800 && codePoint <= 0xdfff) ||
            codePoint > 0x10ffff)
            return TextError::InvalidUtf8;
        i += count;
    }
    return TextError::None;
}

template<std::size_t Capacity>
[[nodiscard]] inline TextError EncodeBoundedUtf8(std::string_view value,
    BoundedUtf8<Capacity>& output) noexcept
{
    output = {};
    if (const auto error = ValidateUtf8(value); error != TextError::None)
        return error;
    if (value.size() > Capacity) return TextError::TooLong;
    output.byteLength = static_cast<std::uint32_t>(value.size());
    std::copy(value.begin(), value.end(), output.bytes.begin());
    return TextError::None;
}

template<std::size_t Capacity>
[[nodiscard]] inline TextError EncodeBoundedUtf8(std::string_view first,
    std::string_view second, BoundedUtf8Pair<Capacity>& output) noexcept
{
    output = {};
    if (const auto error = ValidateUtf8(first); error != TextError::None)
        return error;
    if (const auto error = ValidateUtf8(second); error != TextError::None)
        return error;
    if (first.size() > Capacity || second.size() > Capacity - first.size())
        return TextError::TooLong;
    output.firstBytes = static_cast<std::uint32_t>(first.size());
    output.secondBytes = static_cast<std::uint32_t>(second.size());
    std::copy(first.begin(), first.end(), output.bytes.begin());
    std::copy(second.begin(), second.end(), output.bytes.begin() + first.size());
    return TextError::None;
}

template<std::size_t Capacity>
[[nodiscard]] inline TextError DecodeValidatedUtf8(
    const BoundedUtf8<Capacity>& input, std::string& output)
{
    output.clear();
    if (input.byteLength > Capacity) return TextError::InvalidBoundary;
    const std::string_view view(input.bytes.data(), input.byteLength);
    if (const auto error = ValidateUtf8(view); error != TextError::None)
        return error;
    output.assign(view);
    return TextError::None;
}

template<std::size_t Capacity>
[[nodiscard]] inline TextError DecodeValidatedUtf8(
    const BoundedUtf8Pair<Capacity>& input, std::string& first,
    std::string& second)
{
    first.clear(); second.clear();
    const std::size_t total = static_cast<std::size_t>(input.firstBytes) +
        static_cast<std::size_t>(input.secondBytes);
    if (input.firstBytes > Capacity || input.secondBytes > Capacity ||
        total > Capacity) return TextError::InvalidBoundary;
    const std::string_view firstView(input.bytes.data(), input.firstBytes);
    const std::string_view secondView(input.bytes.data() + input.firstBytes,
        input.secondBytes);
    if (const auto error = ValidateUtf8(firstView); error != TextError::None)
        return error;
    if (const auto error = ValidateUtf8(secondView); error != TextError::None)
        return error;
    first.assign(firstView); second.assign(secondView);
    return TextError::None;
}

struct AxisState
{
    std::int32_t showXAxis = 1, showYAxis = 1;
    std::int32_t showXAxisTicks = 1, showYAxisTicks = 1;
    std::int32_t showXAxisLabels = 1, showYAxisLabels = 1;
    std::int32_t labelColorMode = 0, titleColorMode = 0;
    std::int32_t xTitleEnabled = 0, yTitleEnabled = 0;
    std::int32_t xPosition = 0, yPosition = 0, titlePosition = 0;
    std::uint32_t axisColor = 0x00ffffffu;
    std::uint32_t labelColor = 0x00ffffffu;
    std::uint32_t titleColor = 0x00ffffffu;
    double width = 3.0, opacity = 100.0, tickLength = 10.0;
    double labelSize = 13.0, titleSize = 15.0;
    double xCustomValue = 0.0, yCustomValue = 0.0;
};

struct MeanState
{
    std::int32_t enabled = 0, style = 0;
    std::uint32_t color = 0x00d9534fu;
    std::uint32_t aboveColor = 0x002e8b57u;
    std::uint32_t belowColor = 0x00c0392bu;
    std::int32_t aboveBelowEnabled = 0, areaEnabled = 0;
    double width = 1.5, opacity = 100.0, areaOpacity = 30.0;
};

struct CurveState
{
    std::int32_t enabled = 0, model = 0, fitMode = 0;
    std::int32_t polynomialDegree = 2, movingAverageWindow = 3;
    std::array<double, 6> coefficients{0.0, 1.0, 0.0, 0.0, 0.0, 0.0};
    std::uint32_t color = 0x008e44adu;
    double width = 2.0, opacity = 100.0;
    std::int32_t showEquation = 0, showRSquared = 0;
    std::int32_t showAdjustedRSquared = 0, infoPosition = 1;
    double infoSize = 13.0;
};

struct BarState
{
    std::int32_t baselineMode = 0, colorMode = 0, revealMode = 0;
    double customBaseline = 0.0, spacing = 10.0, width = 24.0;
    std::uint32_t positiveColor = 0x002e8b57u;
    std::uint32_t negativeColor = 0x00c0392bu;
    MeanState mean{};
};

struct LineState
{
    std::int32_t lineStyle = 0;
    MeanState mean{};
    std::int32_t sdEnabled = 0, sdMode = 0;
    std::int32_t sdBoundaryEnabled = 0, sdBoundaryStyle = 1;
    double sdMultiplier = 1.0, sdBandOpacity = 30.0;
    double sdBoundaryWidth = 1.0;
    std::uint32_t sdBandColor = 0x006c8ebfu;
    std::uint32_t sdBoundaryColor = 0x006c8ebfu;
    CurveState curve{};
};

struct ScatterState
{
    MeanState mean{};
    std::int32_t regressionEnabled = 0, regressionStyle = 0;
    std::int32_t residualEnabled = 0, residualStyle = 1;
    std::int32_t outlierMode = 0, formulaEnabled = 0, rSquaredEnabled = 0;
    std::int32_t residualBandEnabled = 0, residualOutlierEnabled = 0;
    double regressionWidth = 1.5, regressionOpacity = 100.0;
    double residualWidth = 1.0, residualOpacity = 70.0;
    double iqrThreshold = 1.5, zThreshold = 3.0, outlierSize = 8.0;
    double residualThreshold = 2.0, residualBandOpacity = 20.0;
    std::uint32_t regressionColor = 0x008e44adu;
    std::uint32_t residualColor = 0x007f8c8du;
    std::uint32_t outlierColor = 0x00e74c3cu;
    std::uint32_t residualBandColor = 0x003498dbu;
    CurveState curve{};
};

struct PolarState
{
    std::int32_t style = 0, direction = 0, innerRadius = 0;
    std::int32_t borderEnabled = 1;
    double startAngle = 0.0, borderWidth = 1.0;
    std::uint32_t borderColor = 0;
};

struct BoxPlotState
{
    std::int32_t orientation = 0, whiskerMode = 1;
    double boxWidth = .45, fillOpacity = 70.0, borderWidth = 1.0;
    double medianWidth = 2.0, whiskerWidth = 1.0, capSize = .18;
    std::uint32_t fillColor = 0x003769b9u, borderColor = 0;
    std::uint32_t medianColor = 0, whiskerColor = 0;
};

struct DistributionState
{
    double extent = 4.0, curveWidth = 2.5, baselineWidth = 1.5;
    double meanWidth = 1.5, sigmaWidth = 1.0, fillOpacity = 24.0;
    double kdeBandwidth = 1.0, kdeCurveWidth = 2.5, kdeRegionOpacity = 20.0;
    std::uint32_t curveColor = 0x002e73dbu, baselineColor = 0x009ea8b5u;
    std::uint32_t meanColor = 0x00f28c32u, sigmaColor = 0x008994a3u;
    std::uint32_t fillColor = 0x00478fe8u, kdeCurveColor = 0x00d1495bu;
    std::uint32_t kdeRegionColor = 0x00e07a8au;
    std::int32_t standardDeviationMode = 0;
    std::int32_t baselineEnabled = 1, meanEnabled = 1, sigmaEnabled = 1;
    std::int32_t fillEnabled = 1, sigmaLabels = 1, percentageLabels = 0;
    std::int32_t percentageMode = 0, fitMode = 0, kdeBandwidthMode = 0;
    std::int32_t kdeRegionsEnabled = 1, kdeRegionSelection = 0;
    std::int32_t kdeBoundariesEnabled = 1, kdeLabelsEnabled = 0;
};

union ChartState
{
    BarState bar;
    LineState line;
    ScatterState scatter;
    PolarState polar;
    BoxPlotState boxPlot;
    DistributionState distribution;

    constexpr ChartState() : bar{} {}
};

struct FunctionState
{
    std::int32_t enabled = 0, inputMode = 0, viewportMode = 0;
    std::int32_t outputRangeEnabled = 0, showAsymptotes = 1;
    std::int32_t outputHasMinimum = 1, outputMinimumInclusive = 1;
    std::int32_t outputHasMaximum = 1, outputMaximumInclusive = 1;
    double xMin = -10.0, xMax = 10.0;
    double viewportYMin = -10.0, viewportYMax = 10.0;
    double outputMin = 0.0, outputMax = 0.0;
    std::uint32_t color = 0x0000a6a6u, asymptoteColor = 0x00a0a0a0u;
    double width = 2.0, opacity = 100.0;
    double asymptoteWidth = 1.0, asymptoteOpacity = 70.0;
};

struct BackgroundImageState
{
    std::int32_t enabled = 0, fitMode = 0;
    double opacity = 100.0, scale = 100.0;
};

static_assert(std::is_standard_layout_v<ChartState>);
static_assert(std::is_trivially_copyable_v<ChartState>);
}
