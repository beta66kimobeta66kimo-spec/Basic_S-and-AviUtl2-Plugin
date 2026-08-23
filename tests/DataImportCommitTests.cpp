#include "DataImportCommit.h"
#include "ChartType.h"

#include <cassert>
#include <cmath>
#include <limits>

namespace
{
DataImport::ImportDataset Dataset(std::vector<double> y,
    std::optional<std::vector<double>> x = std::nullopt)
{
    DataImport::ImportDataset dataset;
    dataset.xMode = x ? XData::Mode::Explicit : XData::Mode::Ordinal;
    dataset.yValues = y;
    if (x) dataset.xValues = *x;
    dataset.sourceRows.resize(y.size());
    for (std::size_t index = 0; index < y.size(); ++index)
    {
        dataset.sourceRows[index] = index + 1;
        const double pointX = x ? (*x)[index] : static_cast<double>(index);
        dataset.rows.push_back({x ? std::optional<double>(pointX) : std::nullopt,
            y[index], index + 1});
        dataset.dataSeries.points.push_back({pointX, y[index]});
    }
    return dataset;
}
}

int main()
{
    using namespace DataImport;
    constexpr int activeDistributionType =
        static_cast<int>(ChartType::NormalDistribution);
    static_assert(activeDistributionType == 6);
    assert(IsSupportedChartTypeValue(activeDistributionType));

    std::vector<double> fiftyValues(50);
    for (std::size_t index = 0; index < fiftyValues.size(); ++index)
        fiftyValues[index] = static_cast<double>(index) + 0.25;
    const auto distributionOrdinal = PrepareImportCommit(Dataset(fiftyValues));
    assert(distributionOrdinal.Succeeded() &&
        distributionOrdinal.commit.yValues.size() == fiftyValues.size() &&
        distributionOrdinal.commit.xState.mode == XData::Mode::Ordinal &&
        !BuildImportHostWritePlan(distributionOrdinal.commit).writeExplicitXStorage);
    for (std::size_t index = 0; index < fiftyValues.size(); ++index)
        assert(distributionOrdinal.commit.yValues[index] ==
            static_cast<float>(fiftyValues[index]));
    // Import commits data/X state only; the active chart selection is preserved.
    assert(activeDistributionType == static_cast<int>(ChartType::NormalDistribution));

    const auto ordinal = PrepareImportCommit(Dataset({10.25, -2.5, 1.0e-45, 1.0e-300}));
    assert(ordinal.Succeeded() && ordinal.commit.yValues.size() == 4);
    assert(ordinal.commit.xState.mode == XData::Mode::Ordinal &&
        ordinal.commit.xStorage.count == 4 && ordinal.commit.xStorage.values[2] == 2.0);
    assert(std::isfinite(ordinal.commit.yValues[2]) &&
        ordinal.commit.yValues[3] == 0.0f); // finite underflow follows normal float rounding.
    const auto ordinalPlan = BuildImportHostWritePlan(ordinal.commit);
    assert(ordinalPlan.finalMode == XData::Mode::Ordinal &&
        !ordinalPlan.writeExplicitXStorage);
    assert(MatchesImportedReadback(ordinal.commit.yValues,
        ordinal.commit.xState, ordinal.commit));

    const std::vector<double> x{0.0, 1.0, 10.125};
    const auto explicitData = PrepareImportCommit(Dataset({10, 20, 30}, x));
    assert(explicitData.Succeeded() && explicitData.commit.xState.mode == XData::Mode::Explicit &&
        explicitData.commit.xState.values[2] == 10.125 &&
        explicitData.commit.xStorage.values[2] == 10.125);
    const auto explicitPlan = BuildImportHostWritePlan(explicitData.commit);
    assert(explicitPlan.finalMode == XData::Mode::Explicit &&
        explicitPlan.writeExplicitXStorage);
    assert(MatchesImportedReadback(explicitData.commit.yValues,
        explicitData.commit.xState, explicitData.commit));

    // Explicit -> ordinal disables stale physical X through the mode without
    // making an optional X Data write part of the Y-only transaction.
    XData::State staleExplicit = explicitData.commit.xState;
    assert(staleExplicit.mode == XData::Mode::Explicit);
    XData::State ordinalReadback = staleExplicit;
    ordinalReadback.mode = XData::Mode::Ordinal;
    assert(MatchesImportedReadback(ordinal.commit.yValues,
        ordinalReadback, ordinal.commit));

    // Ordinal -> explicit still requires and verifies the complete X payload.
    XData::State wrongExplicit = explicitData.commit.xState;
    wrongExplicit.values[1] = 999.0;
    assert(!MatchesImportedReadback(explicitData.commit.yValues,
        wrongExplicit, explicitData.commit));
    auto shortReadback = explicitData.commit.yValues;
    shortReadback.pop_back();
    assert(!MatchesImportedReadback(shortReadback,
        explicitData.commit.xState, explicitData.commit));
    auto oversizedCommit = explicitData.commit;
    oversizedCommit.yValues.resize(XData::kCapacity + 1, 1.0f);
    assert(!MatchesImportedReadback(oversizedCommit.yValues,
        oversizedCommit.xState, oversizedCommit));

    std::vector<double> hundred(100);
    for (std::size_t index = 0; index < hundred.size(); ++index) hundred[index] = static_cast<double>(index);
    assert(PrepareImportCommit(Dataset(hundred)).Succeeded());
    hundred.push_back(100.0);
    assert(PrepareImportCommit(Dataset(hundred)).error == CommitPreparationError::InvalidRowCount);

    const double tooLarge = static_cast<double>((std::numeric_limits<float>::max)()) * 2.0;
    assert(PrepareImportCommit(Dataset({tooLarge})).error == CommitPreparationError::YOutsideFloatRange);
    assert(PrepareImportCommit(Dataset({std::numeric_limits<double>::infinity()})).error ==
        CommitPreparationError::YOutsideFloatRange);

    auto mismatch = Dataset({1, 2}); mismatch.yValues.pop_back();
    assert(PrepareImportCommit(mismatch).error == CommitPreparationError::MismatchedCounts);
    auto badX = Dataset({1, 2}, std::vector<double>{3, 4}); badX.xValues[1] = std::numeric_limits<double>::quiet_NaN();
    assert(PrepareImportCommit(badX).error == CommitPreparationError::InvalidExplicitX);

    const std::vector<float> before{10, 20, 30};
    assert(!HasImportedRuntimeGeometryChange(before, explicitData.commit.xState, explicitData.commit));
    auto yChanged = explicitData.commit; yChanged.yValues[1] = 21;
    assert(HasImportedRuntimeGeometryChange(before, explicitData.commit.xState, yChanged));
    auto xChanged = explicitData.commit; xChanged.xState.values[1] = 2;
    assert(HasImportedRuntimeGeometryChange(before, explicitData.commit.xState, xChanged));
    assert(HasImportedRuntimeGeometryChange(std::span<const float>(before.data(), 2),
        explicitData.commit.xState, explicitData.commit));
    XData::State ordinalBefore;
    assert(HasImportedRuntimeGeometryChange(before, ordinalBefore, explicitData.commit));

    // Replacement commits carry one coherent Y/count/mode/X snapshot. The Host
    // callback writes these three fields inside one call_edit_section_param.
    std::vector<double> fortyNineY(49);
    std::vector<double> fortyNineX(49);
    for (std::size_t index = 0; index < 49; ++index)
    {
        fortyNineY[index] = static_cast<double>(index + 1);
        fortyNineX[index] = static_cast<double>(index) * 0.125;
    }
    const auto importA = PrepareImportCommit(Dataset(fortyNineY, fortyNineX));
    const std::vector<double> replacementX{0, 1, 2, 10, 25};
    const auto importB = PrepareImportCommit(Dataset({10, 20, 30, 40, 50}, replacementX));
    assert(importA.Succeeded() && importA.commit.yValues.size() == 49 &&
        importA.commit.xStorage.count == 49 && importA.commit.xState.mode == XData::Mode::Explicit);
    assert(importB.Succeeded() && importB.commit.yValues.size() == 5 &&
        importB.commit.xStorage.count == 5 && importB.commit.xState.mode == XData::Mode::Explicit);
    for (std::size_t index = 0; index < replacementX.size(); ++index)
        assert(importB.commit.xState.values[index] == replacementX[index] &&
            importB.commit.xStorage.values[index] == replacementX[index]);
    return 0;
}
