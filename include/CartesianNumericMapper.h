#pragma once

#include "XYDataModel.h"

#include <optional>
#include <cstddef>
#include <limits>
#include <string_view>

struct CartesianNumericDomain
{
    double minimum = 0.0;
    double maximum = 0.0;
    bool valid = false;
};

struct CartesianPlotRect
{
    double left = 0.0;
    double top = 0.0;
    double right = 0.0;
    double bottom = 0.0;
};

// Shared numeric-coordinate authority for Function curves, their asymptotes,
// piecewise boundaries, and both Formal/Preview drawing backends. Data may
// continue to use ordinal spacing; Function x never does.
struct CartesianNumericMapper
{
    CartesianNumericDomain x;
    CartesianNumericDomain y;
    CartesianPlotRect plot;

    bool IsValid() const noexcept;
    std::optional<double> MapX(double value) const noexcept;
    std::optional<double> MapY(double value) const noexcept;
};

CartesianNumericDomain MakeCartesianNumericDomain(
    double minimum, double maximum) noexcept;

// Explicit-X data and Function share the visible numeric data domain. Ordinal
// data has no numeric viewport authority, so Function uses its own X range.
CartesianNumericDomain ResolveFunctionNumericXDomain(
    const DataModel::DataSeries* data,
    DataModel::XLayoutMode dataLayoutMode,
    double functionXMinimum,
    double functionXMaximum) noexcept;

CartesianNumericMapper BuildFunctionCartesianMapper(
    const DataModel::DataSeries* data,
    DataModel::XLayoutMode dataLayoutMode,
    double functionXMinimum,
    double functionXMaximum,
    double yMinimum,
    double yMaximum,
    const CartesianPlotRect& plot) noexcept;

struct FunctionCartesianDiagnosticContext
{
    std::wstring_view path;
    int chartType = -1;
    DataModel::XLayoutMode dataXMode = DataModel::XLayoutMode::Ordinal;
    std::size_t dataCount = 0;
    double functionXMinimum = 0.0;
    double functionXMaximum = 0.0;
    double sampleX = 0.0;
    double sampleY = 0.0;
    int viewportMode = -1;
    double verticalAsymptote = std::numeric_limits<double>::quiet_NaN();
    double horizontalAsymptote = std::numeric_limits<double>::quiet_NaN();
};

// Emits only when a ready Function layer cannot honor the numeric Cartesian
// contract. Normal frames do not produce diagnostic output.
void ReportFunctionCartesianMappingContractFailure(
    const FunctionCartesianDiagnosticContext& context,
    const CartesianNumericMapper& mapper) noexcept;
