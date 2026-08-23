#include "XYDataModel.h"
#include "ResidualGeometry.h"
#include "StatisticalOutlier.h"
#include "Statistics.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <vector>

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

bool Same(double left, double right)
{
    return left == right;
}

bool Near(double left, double right, double epsilon = 1.0e-8)
{
    return std::abs(left - right) <= epsilon;
}

void TestOrdinalAdapter()
{
    const std::vector<double> values{ 10.0, 20.0, 30.0 };
    const auto result = DataModel::BuildOrdinalDataSeries(values);
    Require(result.has_value() && DataModel::ValidateDataSeries(*result),
        "finite ordinal input builds a valid series");
    Require(result->points.size() == 3, "ordinal point count matches Y count");
    for (size_t index = 0; index < result->points.size(); ++index)
    {
        Require(Same(result->points[index].x, static_cast<double>(index)),
            "ordinal X equals the source index");
        Require(Same(result->points[index].y, values[index]),
            "ordinal adapter preserves Y exactly");
    }
    Require(!DataModel::BuildOrdinalDataSeries(std::span<const double>{}).has_value(),
        "empty ordinal input is invalid");
}

void TestExplicitAdapter()
{
    const std::vector<double> x{ 10.0, 20.0, 40.0 };
    const std::vector<double> y{ 1.0, 2.0, 3.0 };
    const auto result = DataModel::BuildXYDataSeries(x, y);
    Require(result.has_value() && DataModel::ValidateDataSeries(*result),
        "matching finite X/Y input builds a valid series");
    for (size_t index = 0; index < x.size(); ++index)
    {
        Require(Same(result->points[index].x, x[index]) && Same(result->points[index].y, y[index]),
            "explicit adapter preserves exact pairs and input order");
    }

    Require(!DataModel::BuildXYDataSeries(std::span<const double>{}, std::span<const double>{}).has_value(),
        "empty explicit X/Y input is invalid");
    Require(!DataModel::BuildXYDataSeries(std::vector<double>{ 1.0, 2.0 }, std::vector<double>{ 3.0 }).has_value(),
        "X/Y count mismatch is invalid rather than truncated");
}

void TestStrictFiniteValidation()
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    Require(!DataModel::BuildXYDataSeries(std::vector<double>{ nan }, std::vector<double>{ 1.0 }).has_value(),
        "non-finite X invalidates the complete series");
    Require(!DataModel::BuildXYDataSeries(std::vector<double>{ 1.0 }, std::vector<double>{ infinity }).has_value(),
        "non-finite Y invalidates the complete series");
    Require(!DataModel::BuildOrdinalDataSeries(std::vector<double>{ 1.0, nan }).has_value(),
        "non-finite legacy Y invalidates the complete ordinal series");
    Require(!DataModel::ValidateDataSeries({ { { 0.0, nan } } }),
        "validation rejects manually constructed non-finite points");
}

void TestPermittedXValuesAndOrdering()
{
    const std::vector<double> x{ 2.0, 2.0, -4.0, 0.0, 1.0 };
    const std::vector<double> y{ 1.0, 2.0, 3.0, 4.0, 5.0 };
    const auto result = DataModel::BuildXYDataSeries(x, y);
    Require(result.has_value() && DataModel::ValidateDataSeries(*result),
        "duplicate, unsorted, negative, and zero X values remain valid");
    for (size_t index = 0; index < x.size(); ++index)
        Require(Same(result->points[index].x, x[index]),
            "foundation never sorts or normalizes X values");
}

void TestFiniteDoubleRange()
{
    const double large = std::numeric_limits<double>::max() / 2.0;
    const double small = std::numeric_limits<double>::denorm_min();
    const auto result = DataModel::BuildXYDataSeries(
        std::vector<double>{ -large, small }, std::vector<double>{ large, -small });
    Require(result.has_value() && DataModel::ValidateDataSeries(*result),
        "large and small finite doubles remain valid without float narrowing");
    Require(Same(result->points[0].x, -large) && Same(result->points[0].y, large) &&
        Same(result->points[1].x, small) && Same(result->points[1].y, -small),
        "finite double values are preserved exactly");
}

void TestOrdinalRuntimeParity()
{
    const std::vector<float> legacyY{ 10.0f, 20.0f, 30.0f, 80.0f };
    std::vector<double> sourceY(legacyY.begin(), legacyY.end());
    const auto series = DataModel::BuildOrdinalDataSeries(sourceY);
    Require(series.has_value(), "runtime fixture builds one shared ordinal DataSeries");
    const std::vector<float> projectedY = DataModel::ProjectYValuesToFloat(*series);
    Require(projectedY == legacyY, "single Y projection is identical to legacy runtime values");

    const StatisticsSummary legacyStatistics = CalculateStatisticsSummary(legacyY);
    const StatisticsSummary migratedStatistics = CalculateStatisticsSummary(projectedY);
    Require(Same(legacyStatistics.mean, migratedStatistics.mean) &&
        Same(legacyStatistics.median, migratedStatistics.median) &&
        Same(legacyStatistics.standardDeviation, migratedStatistics.standardDeviation),
        "mean, median, and population SD remain identical");

    std::vector<float> legacyOrdinalX(legacyY.size());
    std::vector<float> migratedOrdinalX(projectedY.size());
    for (size_t index = 0; index < legacyY.size(); ++index)
    {
        legacyOrdinalX[index] = static_cast<float>(index);
        migratedOrdinalX[index] = static_cast<float>(index);
    }
    const LinearRegressionResult legacyRegression = CalculateLinearRegression(legacyOrdinalX, legacyY);
    const LinearRegressionResult migratedRegression = CalculateLinearRegression(migratedOrdinalX, projectedY);
    Require(legacyRegression.valid == migratedRegression.valid &&
        Same(legacyRegression.slope, migratedRegression.slope) &&
        Same(legacyRegression.intercept, migratedRegression.intercept),
        "regression deliberately retains its ordinal-X input");

    const auto legacyResiduals = BuildResidualSegments(legacyY, legacyRegression);
    const auto migratedResiduals = BuildResidualSegments(projectedY, migratedRegression);
    Require(legacyResiduals.size() == migratedResiduals.size(),
        "residual count remains ordinal-compatible");
    for (size_t index = 0; index < legacyResiduals.size(); ++index)
    {
        Require(legacyResiduals[index].index == migratedResiduals[index].index &&
            Same(legacyResiduals[index].x, migratedResiduals[index].x) &&
            Same(legacyResiduals[index].residual, migratedResiduals[index].residual),
            "residual ordinal X and observation index remain unchanged");
    }

    const auto legacyOutliers = DetectOutliers(legacyY, OutlierDetectionMode::Iqr, 1.5f, 3.0f);
    const auto migratedOutliers = DetectOutliers(projectedY, OutlierDetectionMode::Iqr, 1.5f, 3.0f);
    Require(legacyOutliers == migratedOutliers, "outlier indices remain Y-only and unchanged");

    constexpr float plotLeft = 12.0f;
    constexpr float plotWidth = 100.0f;
    const float legacySpacing = plotWidth / static_cast<float>(legacyY.size() + 1);
    const float migratedSpacing = plotWidth / static_cast<float>(series->points.size() + 1);
    for (size_t index = 0; index < series->points.size(); ++index)
    {
        Require(Same(plotLeft + legacySpacing * static_cast<float>(index + 1),
                     plotLeft + migratedSpacing * static_cast<float>(index + 1)),
            "Line and Scatter retain equal ordinal screen spacing");
        Require(Same(series->points[index].x, static_cast<double>(index)) &&
            Same(series->points[index].y, static_cast<double>(legacyY[index])),
            "point order equals legacy value, marker, and animation index order");
    }
}

void TestXPlotLayouts()
{
    const auto ordinal = DataModel::BuildOrdinalDataSeries(std::vector<double>{1, 2, 3});
    const auto ordinalLayout = DataModel::BuildXPlotLayout(*ordinal, DataModel::XLayoutMode::Ordinal, 10.0, 100.0);
    Require(ordinalLayout.valid && Near(ordinalLayout.positions[0], 35.0) &&
        Near(ordinalLayout.positions[1], 60.0) && Near(ordinalLayout.positions[2], 85.0),
        "ordinal layout preserves count+1 inset spacing");

    const auto explicitSeries = DataModel::BuildXYDataSeries(
        std::vector<double>{0, 1, 10}, std::vector<double>{1, 2, 3});
    const auto numeric = DataModel::BuildXPlotLayout(*explicitSeries, DataModel::XLayoutMode::Numeric, 10.0, 100.0);
    Require(numeric.valid && Near(numeric.positions[0], 10.0) && Near(numeric.positions[1], 20.0) &&
        Near(numeric.positions[2], 110.0), "explicit X spacing is numerically proportional");

    const auto unsorted = DataModel::BuildXYDataSeries(
        std::vector<double>{0, 10, 5}, std::vector<double>{1, 3, 2});
    const auto unsortedLayout = DataModel::BuildXPlotLayout(*unsorted, DataModel::XLayoutMode::Numeric, 0.0, 100.0);
    Require(Near(unsortedLayout.positions[0], 0.0) && Near(unsortedLayout.positions[1], 100.0) &&
        Near(unsortedLayout.positions[2], 50.0), "unsorted X preserves input path order");

    const auto duplicate = DataModel::BuildXYDataSeries(
        std::vector<double>{0, 0, 10}, std::vector<double>{1, 2, 3});
    const auto duplicateLayout = DataModel::BuildXPlotLayout(*duplicate, DataModel::XLayoutMode::Numeric, 0.0, 100.0);
    Require(Near(duplicateLayout.positions[0], duplicateLayout.positions[1]),
        "duplicate X maps to one marker X and permits a vertical Line segment");

    const auto equal = DataModel::BuildXYDataSeries(
        std::vector<double>{5, 5, 5}, std::vector<double>{1, 2, 3});
    const auto equalLayout = DataModel::BuildXPlotLayout(*equal, DataModel::XLayoutMode::Numeric, 10.0, 100.0);
    Require(!equalLayout.domain.hasSpan && Near(equalLayout.positions[0], 60.0) &&
        Near(equalLayout.positions[2], 60.0), "all-equal X is centered deterministically");

    const auto negative = DataModel::BuildXYDataSeries(
        std::vector<double>{-10, 0, 10}, std::vector<double>{1, 2, 3});
    const auto negativeLayout = DataModel::BuildXPlotLayout(*negative, DataModel::XLayoutMode::Numeric, 0.0, 200.0);
    Require(Near(negativeLayout.positions[0], 0.0) && Near(negativeLayout.positions[1], 100.0) &&
        Near(negativeLayout.positions[2], 200.0), "negative/zero/positive X maps over its finite domain");

    const double extreme = std::numeric_limits<double>::max();
    const auto extremeSeries = DataModel::BuildXYDataSeries(
        std::vector<double>{-extreme, 0.0, extreme}, std::vector<double>{1, 2, 3});
    const auto extremeLayout = DataModel::BuildXPlotLayout(
        *extremeSeries, DataModel::XLayoutMode::Numeric, 0.0, 100.0);
    Require(extremeLayout.valid && Near(extremeLayout.positions[0], 0.0) &&
        Near(extremeLayout.positions[1], 50.0) && Near(extremeLayout.positions[2], 100.0),
        "opposite-signed finite double extremes map without span overflow");
}

void TestRuntimeClosureDatasets()
{
    const auto proportional = DataModel::BuildXYDataSeries(
        std::vector<double>{0, 1, 2, 10, 25},
        std::vector<double>{10, 20, 30, 40, 50});
    const auto proportionalLayout = DataModel::BuildXPlotLayout(
        *proportional, DataModel::XLayoutMode::Numeric, 0.0, 250.0);
    Require(proportionalLayout.valid && proportionalLayout.positions.size() == 5,
        "closure dataset builds a valid explicit-X layout");
    const double unit = proportionalLayout.positions[1] - proportionalLayout.positions[0];
    Require(Near(proportionalLayout.positions[2] - proportionalLayout.positions[1], unit) &&
        Near(proportionalLayout.positions[3] - proportionalLayout.positions[2], unit * 8.0) &&
        Near(proportionalLayout.positions[4] - proportionalLayout.positions[3], unit * 15.0),
        "explicit screen spacing is proportional to numeric distance");

    const auto unsorted = DataModel::BuildXYDataSeries(
        std::vector<double>{0, 10, 5}, std::vector<double>{10, 20, 30});
    const auto unsortedLayout = DataModel::BuildXPlotLayout(
        *unsorted, DataModel::XLayoutMode::Numeric, 0.0, 100.0);
    Require(unsorted->points[0].x == 0.0 && unsorted->points[1].x == 10.0 &&
        unsorted->points[2].x == 5.0 && Near(unsortedLayout.positions[0], 0.0) &&
        Near(unsortedLayout.positions[1], 100.0) && Near(unsortedLayout.positions[2], 50.0),
        "unsorted explicit X maps numerically while retaining row/line connection order");

    const auto equal = DataModel::BuildXYDataSeries(
        std::vector<double>{5, 5, 5}, std::vector<double>{10, 20, 30});
    const auto equalLayout = DataModel::BuildXPlotLayout(
        *equal, DataModel::XLayoutMode::Numeric, 20.0, 120.0);
    const std::vector<float> equalY = DataModel::ProjectYValuesToFloat(*equal);
    const auto equalRegression = CalculateLinearRegression(
        std::vector<double>{5, 5, 5}, equalY);
    Require(equalLayout.valid && !equalLayout.domain.hasSpan &&
        Near(equalLayout.positions[0], 80.0) && Near(equalLayout.positions[1], 80.0) &&
        Near(equalLayout.positions[2], 80.0),
        "all-equal explicit X uses the deterministic centered placement");
    Require(!equalRegression.valid &&
        BuildResidualSegments(std::vector<double>{5, 5, 5}, equalY, equalRegression).empty(),
        "all-equal explicit X safely suppresses regression and residual geometry");

    const auto ordinal = DataModel::BuildOrdinalDataSeries(
        std::vector<double>{10, 20, 30, 40, 50});
    const auto ordinalLayout = DataModel::BuildXPlotLayout(
        *ordinal, DataModel::XLayoutMode::Ordinal, 0.0, 120.0);
    Require(ordinalLayout.valid && Near(ordinalLayout.positions[0], 20.0) &&
        Near(ordinalLayout.positions[1] - ordinalLayout.positions[0], 20.0) &&
        Near(ordinalLayout.positions[4], 100.0),
        "Y-only data retains legacy count-plus-one ordinal spacing");
}

void TestTrueXRegressionAndResiduals()
{
    const std::vector<double> x{1.0, 2.0, 4.0};
    const std::vector<float> y{2.0f, 4.0f, 8.0f};
    const LinearRegressionResult regression = CalculateLinearRegression(x, y);
    Require(regression.valid && Near(regression.slope, 2.0) && Near(regression.intercept, 0.0),
        "explicit regression uses true X rather than ordinal indices");

    const std::vector<float> residualY{3.0f, 3.0f, 10.0f};
    const auto residualRegression = CalculateLinearRegression(x, residualY);
    const auto residuals = BuildResidualSegments(x, residualY, residualRegression);
    for (const ResidualSegment& segment : residuals)
    {
        Require(Near(segment.x, x[segment.index]), "residual logical X equals its observation X");
        Require(Near(segment.fittedY, residualRegression.intercept + residualRegression.slope * segment.x),
            "residual fitted Y uses the true-X regression model");
    }

    const auto equalRegression = CalculateLinearRegression(
        std::vector<double>{5.0, 5.0, 5.0}, std::vector<float>{1.0f, 2.0f, 3.0f});
    Require(!equalRegression.valid, "all-equal X disables regression and residuals safely");
    Require(BuildResidualSegments(std::vector<double>{5.0, 5.0, 5.0},
        std::vector<float>{1.0f, 2.0f, 3.0f}, equalRegression).empty(),
        "invalid all-equal-X regression produces no residual geometry");
}

void TestRepeatedExplicitXRebuild()
{
    const std::vector<float> y{2.0f, 4.0f, 8.0f};
    double previousMiddlePosition = -1.0;
    double previousSlope = std::numeric_limits<double>::quiet_NaN();
    for (const double middleX : {1.0, 2.0, 4.0, 5.0, 9.0})
    {
        const auto series = DataModel::BuildXYDataSeries(
            std::vector<double>{0.0, middleX, 10.0},
            std::vector<double>{2.0, 4.0, 8.0});
        const auto layout = DataModel::BuildXPlotLayout(
            *series, DataModel::XLayoutMode::Numeric, 0.0, 100.0);
        Require(layout.valid && Near(layout.positions[1], middleX * 10.0),
            "each active X mutation rebuilds its proportional screen position");
        Require(previousMiddlePosition < 0.0 || !Near(previousMiddlePosition, layout.positions[1]),
            "repeated active X mutations never reuse the previous layout");

        const std::vector<double> x{0.0, middleX, 10.0};
        const auto regression = CalculateLinearRegression(x, y);
        const auto residuals = BuildResidualSegments(x, y, regression);
        Require(regression.valid && residuals.size() == y.size(),
            "each X mutation rebuilds true-X regression and residual geometry");
        if (std::isfinite(previousSlope))
            Require(!Near(previousSlope, regression.slope),
                "true-X regression changes when only an active X value changes");
        for (const auto& residual : residuals)
            Require(Near(residual.x, x[residual.index]),
                "rebuilt residuals remain anchored to the updated X values");
        previousMiddlePosition = layout.positions[1];
        previousSlope = regression.slope;
    }
}
}

int main()
{
    TestOrdinalAdapter();
    TestExplicitAdapter();
    TestStrictFiniteValidation();
    TestPermittedXValuesAndOrdering();
    TestFiniteDoubleRange();
    TestOrdinalRuntimeParity();
    TestXPlotLayouts();
    TestRuntimeClosureDatasets();
    TestTrueXRegressionAndResiduals();
    TestRepeatedExplicitXRebuild();
    std::cout << "XYDataModelTests: PASS\n";
    return EXIT_SUCCESS;
}
