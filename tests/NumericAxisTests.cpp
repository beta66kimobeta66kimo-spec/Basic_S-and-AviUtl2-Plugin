#include "NumericAxis.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <utility>

namespace
{
void Require(bool condition, std::string_view message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool Near(double left, double right, double epsilon = 1.0e-10)
{
    const double scale = (std::max)({1.0, std::abs(left), std::abs(right)});
    return std::abs(left - right) <= epsilon * scale;
}

void RequireValid(const NumericAxis::TickSet& ticks, double dataMinimum, double dataMaximum)
{
    Require(ticks.valid && ticks.axisDomain.valid && ticks.ticks.size() >= 2 &&
        ticks.ticks.size() <= NumericAxis::kMaximumTickCount,
        "tick set is valid and bounded");
    Require(ticks.axisDomain.minimum <= dataMinimum && ticks.axisDomain.maximum >= dataMaximum,
        "nice presentation domain covers the data domain");
    double previous = -1.0;
    for (const auto& tick : ticks.ticks)
    {
        Require(std::isfinite(tick.value) && std::isfinite(tick.normalizedPosition) &&
            tick.normalizedPosition >= 0.0 && tick.normalizedPosition <= 1.0 &&
            tick.normalizedPosition > previous,
            "tick values and normalized positions are finite and ordered");
        previous = tick.normalizedPosition;
    }
    Require(Near(ticks.ticks.front().normalizedPosition, 0.0) &&
        Near(ticks.ticks.back().normalizedPosition, 1.0),
        "axis endpoints normalize to zero and one");
}

void TestNiceDomains()
{
    for (const auto [minimum, maximum] : {
        std::pair{0.0, 100.0}, std::pair{3.0, 97.0}, std::pair{0.0, 1.0},
        std::pair{0.12, 0.89}, std::pair{-10.0, 10.0}, std::pair{-93.0, -3.0},
        std::pair{-12.0, 8.0}, std::pair{1.0e9, 9.0e9},
        std::pair{1.0e-9, 9.0e-9}, std::pair{1.0e-200, 9.0e-200},
        std::pair{1.0e300, 9.0e300}})
        RequireValid(NumericAxis::BuildNiceTicks(minimum, maximum, 5), minimum, maximum);

    const auto zeroToHundred = NumericAxis::BuildNiceTicks(0.0, 100.0, 5);
    Require(zeroToHundred.step == 25.0 && zeroToHundred.ticks.size() == 5,
        "0..100 uses deterministic nice 25-unit ticks");
    const auto expanded = NumericAxis::BuildNiceTicks(3.0, 97.0, 5);
    Require(expanded.axisDomain.minimum == 0.0 && expanded.axisDomain.maximum == 100.0,
        "3..97 presentation domain expands to nice 0..100 endpoints");
}

void TestAllEqualAndGuards()
{
    const auto five = NumericAxis::BuildNiceTicks(5.0, 5.0, 5);
    RequireValid(five, 5.0, 5.0);
    Require(five.axisDomain.minimum < 5.0 && five.axisDomain.maximum > 5.0,
        "all-equal nonzero domain expands around its value");
    const auto zero = NumericAxis::BuildNiceTicks(0.0, 0.0, 5);
    RequireValid(zero, 0.0, 0.0);
    Require(Near(-zero.axisDomain.minimum, zero.axisDomain.maximum),
        "all-equal zero domain expands symmetrically");

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    Require(!NumericAxis::BuildNiceTicks(nan, 1.0, 5).valid &&
        !NumericAxis::BuildNiceTicks(0.0, infinity, 5).valid &&
        !NumericAxis::BuildNiceTicks(2.0, 1.0, 5).valid,
        "NaN, infinity, and reversed domains are invalid without implicit repair");
    Require(NumericAxis::BuildNiceTicks(0.0, 1.0, 1000000).ticks.size() <=
        NumericAxis::kMaximumTickCount, "unreasonable targets obey the hard safety limit");
}

void TestDomainAdapterAndOrderIndependence()
{
    const auto make = [](std::initializer_list<double> values)
    {
        DataModel::DataSeries series;
        for (double x : values) series.points.push_back({x, 1.0});
        return NumericAxis::BuildNiceTicks(DataModel::CalculateNumericXDomain(series), 5);
    };
    const auto first = make({0, 10, 5});
    const auto second = make({10, 5, 0});
    const auto duplicate = make({0, 0, 5, 10});
    Require(first.valid && second.valid && duplicate.valid &&
        first.step == second.step && first.step == duplicate.step &&
        first.ticks.size() == second.ticks.size() && first.ticks.size() == duplicate.ticks.size(),
        "input order and duplicate observations do not affect domain ticks");
    for (std::size_t index = 0; index < first.ticks.size(); ++index)
        Require(first.ticks[index].value == second.ticks[index].value &&
            first.ticks[index].value == duplicate.ticks[index].value,
            "equivalent numeric domains produce identical ticks");
}

void TestFormatting()
{
    using NumericAxis::FormatMode;
    using NumericAxis::FormatOptions;
    Require(NumericAxis::FormatTick(0.0) == "0" &&
        NumericAxis::FormatTick(1.0) == "1" &&
        NumericAxis::FormatTick(1.5) == "1.5" &&
        NumericAxis::FormatTick(123.456) == "123.456",
        "Auto removes unnecessary decimal zeros for ordinary values");
    Require(NumericAxis::FormatTick(0.00000123).find('e') != std::string::npos &&
        NumericAxis::FormatTick(123000000.0).find('e') != std::string::npos,
        "Auto uses scientific notation for very small and very large magnitudes");

    Require(NumericAxis::FormatTick(1.6, {FormatMode::Fixed, 0}) == "2" &&
        NumericAxis::FormatTick(1.0, {FormatMode::Fixed, 2}) == "1.00" &&
        NumericAxis::FormatTick(1.23456, {FormatMode::Fixed, 4}) == "1.2346",
        "Fixed formatting honors deterministic precision");
    Require(NumericAxis::FormatTick(1230000.0, {FormatMode::Scientific, 2}) == "1.23e+06" &&
        NumericAxis::FormatTick(-1230000.0, {FormatMode::Scientific, 2}) == "-1.23e+06" &&
        NumericAxis::FormatTick(0.00045, {FormatMode::Scientific, 2}) == "4.50e-04",
        "Scientific formatting is signed, precise, and locale-independent");

    Require(NumericAxis::FormatTick(-0.0) == "0" &&
        NumericAxis::FormatTick(-0.0001, {FormatMode::Fixed, 2}) == "0.00" &&
        NumericAxis::FormatTick(-0.0, {FormatMode::Scientific, 2}) == "0.00e+00",
        "negative zero is removed in every format mode");
    Require(NumericAxis::FormatTick(std::numeric_limits<double>::infinity()).empty(),
        "non-finite labels are rejected");
}
}

int main()
{
    TestNiceDomains();
    TestAllEqualAndGuards();
    TestDomainAdapterAndOrderIndependence();
    TestFormatting();
    std::cout << "NumericAxisTests: PASS\n";
    return EXIT_SUCCESS;
}
