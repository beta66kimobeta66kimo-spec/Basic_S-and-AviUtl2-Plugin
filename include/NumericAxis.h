#pragma once

#include "XYDataModel.h"

#include <cstddef>
#include <string>
#include <vector>

namespace NumericAxis
{
constexpr std::size_t kMaximumTickCount = 1000;
constexpr int kMaximumFormatPrecision = 15;

struct Domain
{
    double minimum = 0.0;
    double maximum = 0.0;
    bool valid = false;
};

struct Tick
{
    double value = 0.0;
    double normalizedPosition = 0.0;
};

struct TickSet
{
    Domain axisDomain;
    std::vector<Tick> ticks;
    double step = 0.0;
    bool valid = false;
};

enum class FormatMode
{
    Auto,
    Fixed,
    Scientific
};

struct FormatOptions
{
    FormatMode mode = FormatMode::Auto;
    int precision = 2;
};

// Builds presentation-only nice ticks. The returned axis domain may expand
// beyond the data domain, but never changes DataSeries geometry or X mapping.
// Inputs must be finite and ordered; reversed domains are invalid.
[[nodiscard]] TickSet BuildNiceTicks(
    double dataMinimum, double dataMaximum, int targetTickCount);

// Adapter for the shared Explicit-X domain authority. An invalid domain is
// rejected; an all-equal valid domain is expanded deterministically.
[[nodiscard]] TickSet BuildNiceTicks(
    const DataModel::NumericXDomain& domain, int targetTickCount);

// Locale-independent numeric labels. Invalid values return an empty string.
[[nodiscard]] std::string FormatTick(double value, FormatOptions options = {});
}
