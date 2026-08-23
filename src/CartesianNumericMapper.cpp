#include "CartesianNumericMapper.h"

#include <cmath>

#if defined(_WIN32) && defined(_DEBUG)
#include <windows.h>
#endif

namespace
{
std::optional<double> Map(double value, double minimum, double maximum,
    double targetMinimum, double targetMaximum) noexcept
{
    if (!std::isfinite(value) || !std::isfinite(minimum) ||
        !std::isfinite(maximum) || !(maximum > minimum) ||
        !std::isfinite(targetMinimum) || !std::isfinite(targetMaximum) ||
        targetMaximum == targetMinimum) return std::nullopt;
    const double result = targetMinimum + (value - minimum) /
        (maximum - minimum) * (targetMaximum - targetMinimum);
    return std::isfinite(result) ? std::optional<double>{result} : std::nullopt;
}
}

bool CartesianNumericMapper::IsValid() const noexcept
{
    return x.valid && y.valid && std::isfinite(plot.left) &&
        std::isfinite(plot.top) && std::isfinite(plot.right) &&
        std::isfinite(plot.bottom) && plot.right > plot.left &&
        plot.bottom > plot.top;
}

std::optional<double> CartesianNumericMapper::MapX(double value) const noexcept
{
    if (!IsValid()) return std::nullopt;
    return Map(value, x.minimum, x.maximum, plot.left, plot.right);
}

std::optional<double> CartesianNumericMapper::MapY(double value) const noexcept
{
    if (!IsValid()) return std::nullopt;
    return Map(value, y.minimum, y.maximum, plot.bottom, plot.top);
}

CartesianNumericDomain MakeCartesianNumericDomain(
    double minimum, double maximum) noexcept
{
    return {minimum, maximum, std::isfinite(minimum) &&
        std::isfinite(maximum) && maximum > minimum};
}

CartesianNumericDomain ResolveFunctionNumericXDomain(
    const DataModel::DataSeries* data,
    DataModel::XLayoutMode dataLayoutMode,
    double functionXMinimum,
    double functionXMaximum) noexcept
{
    if (data && dataLayoutMode == DataModel::XLayoutMode::Numeric)
    {
        const DataModel::NumericXDomain domain =
            DataModel::CalculateNumericXDomain(*data);
        if (domain.valid && domain.hasSpan)
            return MakeCartesianNumericDomain(domain.minimum, domain.maximum);
    }
    return MakeCartesianNumericDomain(functionXMinimum, functionXMaximum);
}

CartesianNumericMapper BuildFunctionCartesianMapper(
    const DataModel::DataSeries* data,
    DataModel::XLayoutMode dataLayoutMode,
    double functionXMinimum,
    double functionXMaximum,
    double yMinimum,
    double yMaximum,
    const CartesianPlotRect& plot) noexcept
{
    return {ResolveFunctionNumericXDomain(data, dataLayoutMode,
        functionXMinimum, functionXMaximum),
        MakeCartesianNumericDomain(yMinimum, yMaximum), plot};
}

void ReportFunctionCartesianMappingContractFailure(
    const FunctionCartesianDiagnosticContext& context,
    const CartesianNumericMapper& mapper) noexcept
{
#if defined(_WIN32) && defined(_DEBUG)
    const auto mappedX = mapper.MapX(context.sampleX);
    const auto mappedY = mapper.MapY(context.sampleY);
    const auto mappedVerticalAsymptote =
        mapper.MapX(context.verticalAsymptote);
    const auto mappedHorizontalAsymptote =
        mapper.MapY(context.horizontalAsymptote);
    if (mapper.IsValid() && mappedX && mappedY) return;
    wchar_t message[1024]{};
    swprintf_s(message,
        L"[FUNCTION_CARTESIAN_MAPPING_CONTRACT] path=%.*s chart=%d dataXMode=%d dataCount=%zu functionX=[%.12g,%.12g] finalX=[%.12g,%.12g] finalY=[%.12g,%.12g] sample=(%.12g,%.12g) mapped=(%.12g,%.12g) asymptote=(x=%.12g mapped=%.12g,y=%.12g mapped=%.12g) viewportMode=%d mapperValid=%d\n",
        static_cast<int>(context.path.size()), context.path.data(),
        context.chartType, static_cast<int>(context.dataXMode),
        context.dataCount, context.functionXMinimum,
        context.functionXMaximum, mapper.x.minimum, mapper.x.maximum,
        mapper.y.minimum, mapper.y.maximum, context.sampleX,
        context.sampleY, mappedX.value_or(NAN), mappedY.value_or(NAN),
        context.verticalAsymptote,
        mappedVerticalAsymptote.value_or(NAN),
        context.horizontalAsymptote,
        mappedHorizontalAsymptote.value_or(NAN),
        context.viewportMode, mapper.IsValid() ? 1 : 0);
    OutputDebugStringW(message);
#else
    (void)context; (void)mapper;
#endif
}
