#pragma once

#include <compare>
#include <optional>
#include <span>
#include <vector>

// Renderer-, UI-, Host-, and storage-independent numeric X/Y foundation.
// The namespace avoids ambiguity with the legacy runtime rendering DataPoint.
namespace DataModel
{
struct DataPoint
{
    double x = 0.0;
    double y = 0.0;

    auto operator<=>(const DataPoint&) const = default;
};

struct DataSeries
{
    std::vector<DataPoint> points;

    auto operator<=>(const DataSeries&) const = default;
};

enum class XLayoutMode
{
    Ordinal,
    Numeric
};

struct NumericXDomain
{
    double minimum = 0.0;
    double maximum = 0.0;
    bool valid = false;
    bool hasSpan = false;
};

struct XPlotLayout
{
    NumericXDomain domain;
    std::vector<double> positions;
    double dataLeft = 0.0;
    double dataRight = 0.0;
    bool valid = false;
};

// A valid core series is non-empty and contains only finite coordinates.
// Duplicate, unsorted, negative, and zero X values are valid and preserved.
bool ValidateDataSeries(const DataSeries& series) noexcept;

// Legacy Value1...ValueN compatibility adapter. Empty or non-finite input is
// rejected; otherwise x is the deterministic ordinal [0, count).
std::optional<DataSeries> BuildOrdinalDataSeries(std::span<const double> yValues);

// Strict explicit-X/Y adapter. Counts must match and be non-zero, and every
// coordinate must be finite. Input order is preserved without sorting or
// cleaning; import-specific row policies belong to the future CSV parser.
std::optional<DataSeries> BuildXYDataSeries(
    std::span<const double> xValues,
    std::span<const double> yValues);

// Compatibility projection for existing float-based statistics/rendering
// APIs. Runtime adapters should project once and share the result rather than
// making each feature reread Host values.
std::vector<float> ProjectYValuesToFloat(const DataSeries& series);
std::vector<float> ProjectXValuesToFloat(const DataSeries& series);

NumericXDomain CalculateNumericXDomain(const DataSeries& series) noexcept;

// Shared actual-domain normalization authority. Numeric geometry and numeric
// axis presentation use this same mapping; an all-equal domain maps to center.
std::optional<double> MapNumericXToNormalizedPosition(
    const NumericXDomain& domain, double value) noexcept;

// Ordinal preserves the legacy count+1 inset spacing. Numeric maps xMin/xMax
// to the plot edges; an all-equal domain is deterministically centered.
XPlotLayout BuildXPlotLayout(const DataSeries& series, XLayoutMode mode,
    double plotLeft, double plotWidth);
}
