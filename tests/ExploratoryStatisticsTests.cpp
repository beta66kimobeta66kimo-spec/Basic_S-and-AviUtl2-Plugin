#include "ExploratoryStatistics.h"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
int failures = 0;
void Check(bool value, const char* message)
{ if (!value) { ++failures; std::cerr << message << '\n'; } }

DataModel::TypedDataset MakeDataset()
{
    using namespace DataModel;
    TypedDataset data;
    data.sourceId = "analysis.reference";
    data.columns = {
        {"x", "X", DatasetColumnRole::IndependentVariable, DatasetValueType::Numeric},
        {"y", "Y", DatasetColumnRole::DependentVariable, DatasetValueType::Numeric},
        {"z", "Z", DatasetColumnRole::Value, DatasetValueType::Numeric},
        {"group", "Group", DatasetColumnRole::Value, DatasetValueType::Categorical,
            std::nullopt, {{"a", "A"}, {"b", "B"}}},
        {"lo", "Lower", DatasetColumnRole::Value, DatasetValueType::Numeric},
        {"hi", "Upper", DatasetColumnRole::Value, DatasetValueType::Numeric}};
    for (std::uint64_t i = 0; i < 6; ++i)
    {
        DatasetRow row;
        row.stableId = i + 1;
        row.cells = {DatasetCell::Finite(static_cast<double>(i + 1)),
            DatasetCell::Finite(static_cast<double>((i + 1) * 2)),
            DatasetCell::Finite(static_cast<double>(7 - i)),
            DatasetCell::Category(i < 3 ? "a" : "b"),
            DatasetCell::Finite(static_cast<double>((i + 1) * 2 - 1)),
            DatasetCell::Finite(static_cast<double>((i + 1) * 2 + 1))};
        data.rows.push_back(std::move(row));
    }
    return data;
}
}

int main()
{
    using namespace DataModel;
    const auto data = MakeDataset();
    Check(data.IsValid(), "reference Dataset must be valid");
    const auto pearson = ComputePearsonCorrelation(data, "x", "y");
    Check(pearson.IsReady() && std::abs(pearson.coefficient - 1.0) < 1e-12,
        "Pearson reference r must be one");
    Check(pearson.provenance.validObservationCount == 6,
        "Pearson pair count must be explicit");
    const auto matrix = ComputeCorrelationMatrix(data, {"x", "y", "z"});
    Check(matrix.IsReady() && matrix.cells.size() == 9,
        "correlation matrix must be 3x3");
    Check(matrix.At(0, 2) && matrix.At(2, 0) &&
        matrix.At(0, 2)->coefficient == matrix.At(2, 0)->coefficient,
        "correlation matrix must be symmetric");
    const auto kde = ComputeDatasetKde(data, "y");
    Check(kde.IsReady() && kde.curve.peakDensity > 0.0,
        "Dataset KDE must be available");
    double densityArea = 0.0;
    for (std::size_t index = 1; index < kde.curve.samples.size(); ++index)
        densityArea += (kde.curve.samples[index].x -
            kde.curve.samples[index - 1].x) *
            (kde.curve.samples[index].density +
                kde.curve.samples[index - 1].density) * 0.5;
    Check(densityArea > 0.98 && densityArea <= 1.01,
        "sampled KDE density must integrate approximately to one");
    const auto violin = ComputeViolinAnalysis(data, "y", "group");
    Check(violin.IsReady() && violin.groups.size() == 2,
        "Violin must preserve two groups");
    Check(violin.groups[0].stableIdentity == "a" &&
        violin.groups[0].displayLabel == "A",
        "Violin must preserve stable category identity and display label");
    auto reordered = data;
    std::rotate(reordered.rows.begin(), reordered.rows.begin() + 3,
        reordered.rows.end());
    const auto orderedViolin = ComputeViolinAnalysis(reordered, "y", "group");
    Check(orderedViolin.IsReady() &&
        orderedViolin.groups.front().stableIdentity == "a",
        "Violin group ordering must follow typed category metadata, not row order");
    Check(violin.groups[0].firstQuartile <= violin.groups[0].median &&
        violin.groups[0].median <= violin.groups[0].thirdQuartile,
        "Violin quantiles must be ordered");
    const auto regression = ComputeRegressionDiagnostics(data, "x", "y");
    Check(regression.IsReady() && regression.regression.rSquaredAvailable &&
        std::abs(regression.regression.rSquared - 1.0) < 1e-12 &&
        regression.rootMeanSquaredError < 1e-12,
        "regression diagnostics must match exact linear reference");
    const auto intervals = ResolveExplicitIntervals(data, "y", "lo", "hi", "group", "x");
    Check(intervals.IsReady() && intervals.observations.size() == 6,
        "explicit intervals must preserve every valid row");
    const auto confidence=ComputeSummaryInterval(data,"y",
        SummaryIntervalMode::MeanConfidence95);
    Check(confidence.IsReady()&&std::abs(confidence.criticalValue-2.571)<1e-12,
        "small-sample 95% confidence interval must use Student-t df=5");
    const auto sdInterval = ComputeSummaryInterval(data, "y",
        SummaryIntervalMode::MeanStandardDeviation);
    const auto seInterval = ComputeSummaryInterval(data, "y",
        SummaryIntervalMode::MeanStandardError);
    Check(sdInterval.IsReady() && seInterval.IsReady() &&
        (sdInterval.upper - sdInterval.mean) >
            (seInterval.upper - seInterval.mean),
        "SD and SE intervals must retain distinct semantics");

    const auto largeMagnitude = ComputePearsonFromFinitePairs({
        {1.0e12 + 1.0, 2.0e12 + 2.0},
        {1.0e12 + 2.0, 2.0e12 + 4.0},
        {1.0e12 + 3.0, 2.0e12 + 6.0}}, 3);
    Check(largeMagnitude.IsReady() &&
        std::abs(largeMagnitude.coefficient - 1.0) < 1e-12,
        "Pearson accumulation must remain stable at large offsets");

    auto missing = data;
    missing.rows[1].cells[1] = DatasetCell::Missing();
    const auto missingKde = ComputeDatasetKde(missing, "y");
    Check(missingKde.IsReady() &&
        missingKde.provenance.validObservationCount == 5 &&
        missingKde.provenance.excludedObservationCount == 1,
        "KDE must exclude missing observations explicitly");
    const auto pairwise = ComputePearsonCorrelation(missing, "x", "y");
    Check(pairwise.IsReady() && pairwise.provenance.validObservationCount == 5 &&
        pairwise.provenance.excludedObservationCount == 1,
        "Pearson must use pairwise-complete observations");
    auto constant = data;
    for (auto& row : constant.rows) row.cells[2] = DatasetCell::Finite(4.0);
    Check(!ComputePearsonCorrelation(constant, "x", "z").IsReady(),
        "constant columns must be diagnosed");
    Check(!ComputeDatasetKde(constant, "z").IsReady(),
        "degenerate KDE scale must fail explicitly");
    Check(!ComputeDatasetKde(data, "y",
        KernelDensityBandwidthMode::Explicit, 0.0).IsReady(),
        "non-positive manual bandwidth must fail explicitly");
    auto invalidIntervals = data;
    invalidIntervals.rows[0].cells[4] = DatasetCell::Finite(99.0);
    Check(!ResolveExplicitIntervals(invalidIntervals, "y", "lo", "hi").IsReady(),
        "invalid explicit interval ordering must fail");
    return failures == 0 ? 0 : 1;
}
