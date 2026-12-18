#include "ExploratoryStatistics.h"
#include "DatasetInspection.h"
#include "StatisticalRegression.h"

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

int main(int argc,char** argv)
{
    using namespace DataModel;
    const auto data = MakeDataset();
    Check(data.IsValid(), "reference Dataset must be valid");
    auto typed = data;
    typed.columns[0].valueType = DatasetValueType::Int64;
    for (std::size_t i=0;i<typed.rows.size();++i)
        typed.rows[i].cells[0]=DatasetCell::Integer(i+1);
    typed.columns[0].displayName="PatientID";
    Check(SuggestRole(typed.columns[0])==SuggestedRole::Identifier,
        "Identifier must not default to a measure");
    typed.columns[0].displayName="Age";
    Check(SuggestRole(typed.columns[0])==SuggestedRole::Quantitative,
        "Measure role independent of Int64 storage");
    Check(ComputePearsonCorrelation(typed,"x","y").IsReady() &&
          ComputeSpearmanCorrelation(typed,"x","y").IsReady(),
          "Mixed exact Int64 / Float64 correlation");
    typed.rows[0].cells[0]=DatasetCell::Integer(9007199254740993LL);
    Check(!ComputePearsonCorrelation(typed,"x","y").IsReady() &&
          !ComputeSpearmanCorrelation(typed,"x","y").IsReady() &&
          Statistics::FitLinearModel(typed,"y",{"x"},.95).status==
              Statistics::RegressionStatus::IncompatibleType,
          "Never silently discard or round an unsafe integer");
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

    const bool trace=argc==2 && std::string(argv[1])=="--scale";
    if(trace)std::cout.precision(17);
    for(double scale:{1e100,1e-100,1e300,1e-300}){
        auto r=ComputePearsonFromFinitePairs({{-scale,scale},{0,0},{scale,-scale}},3);
        Check(r.IsReady() && std::abs(r.coefficient+1)<1e-13,"Pearson extreme scale");
        auto mixed=ComputePearsonFromFinitePairs({{scale,3},{scale*2,2},{scale*3,7},{scale*4,5}},4);
        if(trace)std::cout<<scale<<','<<r.coefficient<<','<<mixed.coefficient<<'\n';
        Check(mixed.IsReady() && std::abs(mixed.coefficient-5.5/std::sqrt(73.75))<1e-13,
              "Pearson independent mixed scales");
    }
    {
        auto wide=data;
        for(size_t i=0;i<wide.rows.size();++i){
            wide.rows[i].cells[0]=DatasetCell::Finite(i%2?1e300:-1e300);
            wide.rows[i].cells[1]=DatasetCell::Finite(i%2?1e-300:-1e-300);
        }
        auto cov=ComputeCovariance(wide,"x","y");
        Check(cov.IsReady() && std::abs(cov.populationCovariance-1)<1e-13 &&
              cov.sampleCovariance && std::abs(*cov.sampleCovariance-1.2)<1e-13,"Covariance rescale");
        Check(!ComputeCovariance(wide,"x","x").IsReady(),"Covariance overflow");
        Check(!ComputeCovariance(wide,"y","y").IsReady(),"Covariance underflow");
    }
    auto keyed=data;
    keyed.columns[0].role=DatasetColumnRole::RelationId;
    Check(!ComputePearsonCorrelation(keyed,"x","y").IsReady() &&
          !ComputeSpearmanCorrelation(keyed,"x","y").IsReady(),"Explicit identifier role");
    for(auto bad:{DatasetCell::Invalid("bad"),DatasetCell::Finite(INFINITY),DatasetCell::Finite(NAN)}){
        auto broken=data;
        broken.rows[1].cells[1]=bad;
        Check(broken.IsValid() && !ComputePearsonCorrelation(broken,"x","y").IsReady() &&
              !ComputeSpearmanCorrelation(broken,"x","y").IsReady() &&
              !ComputeCovariance(broken,"x","y").IsReady() &&
              !ComputeCorrelationMatrix(broken,{"x","y"}).IsReady(),"Invalid pair silently omitted");
    }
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
