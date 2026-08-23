#include "NumericAxis.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <limits>

namespace NumericAxis
{
namespace
{
constexpr int kMinimumTargetTickCount = 2;
constexpr double kAutoScientificMinimum = 1.0e-4;
constexpr double kAutoScientificMaximum = 1.0e7;
constexpr int kAutoGeneralPrecision = 12;
constexpr int kAutoScientificPrecision = 6;

double NiceStep(double rawStep) noexcept
{
    if (!std::isfinite(rawStep) || rawStep <= 0.0) return 0.0;
    const double exponent = std::floor(std::log10(rawStep));
    const double magnitude = std::pow(10.0, exponent);
    if (!std::isfinite(magnitude) || magnitude <= 0.0) return 0.0;
    const double fraction = rawStep / magnitude;
    const double niceFraction = fraction < 1.5 ? 1.0 :
        fraction < 2.25 ? 2.0 :
        fraction < 3.75 ? 2.5 :
        fraction < 7.5 ? 5.0 : 10.0;
    const double step = niceFraction * magnitude;
    return std::isfinite(step) && step > 0.0 ? step : 0.0;
}

double StableSpan(double minimum, double maximum) noexcept
{
    const double span = maximum - minimum;
    if (std::isfinite(span)) return span;
    const double scaledSpan = maximum * 0.5 - minimum * 0.5;
    if (!std::isfinite(scaledSpan)) return 0.0;
    const double restored = scaledSpan * 2.0;
    return std::isfinite(restored) ? restored : (std::numeric_limits<double>::max)();
}

double StableNormalize(double value, double minimum, double maximum) noexcept
{
    const double span = maximum - minimum;
    if (std::isfinite(span) && span > 0.0) return (value - minimum) / span;
    const double scaledValue = value * 0.5;
    const double scaledMinimum = minimum * 0.5;
    const double scaledMaximum = maximum * 0.5;
    const double scaledSpan = scaledMaximum - scaledMinimum;
    return scaledSpan > 0.0 ? (scaledValue - scaledMinimum) / scaledSpan : 0.0;
}

bool ExpandEqualDomain(double value, double& minimum, double& maximum) noexcept
{
    double padding = value == 0.0 ? 1.0 : std::abs(value) * 0.2;
    if (!std::isfinite(padding) || padding <= 0.0)
        padding = (std::max)(std::abs(value) * std::numeric_limits<double>::epsilon(),
            std::numeric_limits<double>::denorm_min());
    minimum = value - padding;
    maximum = value + padding;
    if (std::isfinite(minimum) && std::isfinite(maximum) && maximum > minimum) return true;

    minimum = std::nextafter(value, -(std::numeric_limits<double>::infinity)());
    maximum = std::nextafter(value, (std::numeric_limits<double>::infinity)());
    return std::isfinite(minimum) && std::isfinite(maximum) && maximum > minimum;
}

std::string ToChars(double value, std::chars_format format, int precision)
{
    std::array<char, 128> buffer{};
    const auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(),
        value, format, precision);
    if (result.ec != std::errc{}) return {};
    return std::string(buffer.data(), result.ptr);
}

void RemoveNegativeZero(std::string& text)
{
    if (text.empty() || text.front() != '-') return;
    const std::size_t exponent = text.find_first_of("eE");
    const std::size_t end = exponent == std::string::npos ? text.size() : exponent;
    bool allZero = true;
    for (std::size_t index = 1; index < end; ++index)
    {
        if (text[index] != '0' && text[index] != '.') { allZero = false; break; }
    }
    if (allZero) text.erase(text.begin());
}
}

TickSet BuildNiceTicks(double dataMinimum, double dataMaximum, int targetTickCount)
{
    TickSet result;
    if (!std::isfinite(dataMinimum) || !std::isfinite(dataMaximum) ||
        dataMinimum > dataMaximum) return result;

    double workingMinimum = dataMinimum;
    double workingMaximum = dataMaximum;
    if (workingMinimum == workingMaximum &&
        !ExpandEqualDomain(workingMinimum, workingMinimum, workingMaximum)) return result;

    const int safeTarget = (std::clamp)(targetTickCount, kMinimumTargetTickCount,
        static_cast<int>(kMaximumTickCount));
    const double span = StableSpan(workingMinimum, workingMaximum);
    if (!std::isfinite(span) || span <= 0.0) return result;
    double step = NiceStep(span / static_cast<double>(safeTarget - 1));
    if (step <= 0.0) return result;

    // Quotients and products are evaluated in long double where the platform
    // provides extra range. On MSVC it aliases double, but normal chart-sized
    // domains remain bounded because step is derived from the same span.
    long double firstIndex = std::floor(
        static_cast<long double>(workingMinimum) / static_cast<long double>(step));
    long double lastIndex = std::ceil(
        static_cast<long double>(workingMaximum) / static_cast<long double>(step));
    long double countValue = lastIndex - firstIndex + 1.0L;
    if (!std::isfinite(static_cast<double>(firstIndex)) ||
        !std::isfinite(static_cast<double>(lastIndex)) || countValue < 2.0L) return result;
    if (countValue > static_cast<long double>(kMaximumTickCount))
    {
        step = NiceStep(span / static_cast<double>(kMaximumTickCount - 1));
        if (step <= 0.0) return result;
        firstIndex = std::floor(static_cast<long double>(workingMinimum) / step);
        lastIndex = std::ceil(static_cast<long double>(workingMaximum) / step);
        countValue = lastIndex - firstIndex + 1.0L;
    }
    if (countValue < 2.0L || countValue > static_cast<long double>(kMaximumTickCount)) return result;

    const std::size_t count = static_cast<std::size_t>(countValue);
    result.ticks.reserve(count);
    for (std::size_t offset = 0; offset < count; ++offset)
    {
        const long double index = firstIndex + static_cast<long double>(offset);
        const long double wideValue = index * static_cast<long double>(step);
        const double value = index == 0.0L ? 0.0 : static_cast<double>(wideValue);
        if (!std::isfinite(value)) return {};
        result.ticks.push_back({value, 0.0});
    }
    if (result.ticks.size() < 2 || result.ticks.front().value > dataMinimum ||
        result.ticks.back().value < dataMaximum) return {};

    result.axisDomain = {result.ticks.front().value, result.ticks.back().value, true};
    for (Tick& tick : result.ticks)
    {
        tick.normalizedPosition = StableNormalize(
            tick.value, result.axisDomain.minimum, result.axisDomain.maximum);
        if (!std::isfinite(tick.normalizedPosition)) return {};
        tick.normalizedPosition = (std::clamp)(tick.normalizedPosition, 0.0, 1.0);
    }
    result.step = step;
    result.valid = true;
    return result;
}

TickSet BuildNiceTicks(const DataModel::NumericXDomain& domain, int targetTickCount)
{
    if (!domain.valid) return {};
    return BuildNiceTicks(domain.minimum, domain.maximum, targetTickCount);
}

std::string FormatTick(double value, FormatOptions options)
{
    if (!std::isfinite(value)) return {};
    const int precision = (std::clamp)(options.precision, 0, kMaximumFormatPrecision);
    if (value == 0.0) value = 0.0;

    std::string result;
    switch (options.mode)
    {
    case FormatMode::Fixed:
        result = ToChars(value, std::chars_format::fixed, precision);
        break;
    case FormatMode::Scientific:
        result = ToChars(value, std::chars_format::scientific, precision);
        break;
    case FormatMode::Auto:
    default:
    {
        const double magnitude = std::abs(value);
        result = magnitude != 0.0 &&
            (magnitude < kAutoScientificMinimum || magnitude >= kAutoScientificMaximum)
            ? ToChars(value, std::chars_format::scientific, kAutoScientificPrecision)
            : ToChars(value, std::chars_format::general, kAutoGeneralPrecision);
        break;
    }
    }
    RemoveNegativeZero(result);
    return result;
}
}
