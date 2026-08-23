#include "DataImportCommit.h"

#include <cmath>
#include <limits>

namespace DataImport
{
PrepareImportCommitResult PrepareImportCommit(const ImportDataset& dataset) noexcept
{
    PrepareImportCommitResult result;
    const std::size_t count = dataset.rows.size();
    if (count == 0 || count > XData::kCapacity)
    {
        result.error = CommitPreparationError::InvalidRowCount;
        return result;
    }
    if (dataset.yValues.size() != count || dataset.sourceRows.size() != count ||
        dataset.dataSeries.points.size() != count)
    {
        result.error = CommitPreparationError::MismatchedCounts;
        return result;
    }
    const bool explicitX = dataset.xMode == XData::Mode::Explicit;
    if ((!explicitX && dataset.xMode != XData::Mode::Ordinal) ||
        (explicitX && dataset.xValues.size() != count))
    {
        result.error = CommitPreparationError::InvalidExplicitX;
        return result;
    }

    result.commit.yValues.reserve(count);
    result.commit.xState.mode = dataset.xMode;
    result.commit.xState.values = XData::MakeOrdinalValues();
    result.commit.xStorage.version = XData::kStorageVersion;
    result.commit.xStorage.count = static_cast<std::uint32_t>(count);
    for (std::size_t index = 0; index < XData::kCapacity; ++index)
        result.commit.xStorage.values[index] = static_cast<double>(index);

    constexpr double maximumFloat = static_cast<double>((std::numeric_limits<float>::max)());
    for (std::size_t index = 0; index < count; ++index)
    {
        const double y = dataset.yValues[index];
        if (!std::isfinite(y) || std::abs(y) > maximumFloat ||
            dataset.rows[index].y != y || dataset.dataSeries.points[index].y != y)
        {
            result.error = CommitPreparationError::YOutsideFloatRange;
            return result;
        }
        const float converted = static_cast<float>(y);
        if (!std::isfinite(converted))
        {
            result.error = CommitPreparationError::YOutsideFloatRange;
            return result;
        }
        result.commit.yValues.push_back(converted);

        if (explicitX)
        {
            const double x = dataset.xValues[index];
            if (!std::isfinite(x) || !dataset.rows[index].x ||
                *dataset.rows[index].x != x || dataset.dataSeries.points[index].x != x)
            {
                result.error = CommitPreparationError::InvalidExplicitX;
                return result;
            }
            result.commit.xState.values[index] = x;
            result.commit.xStorage.values[index] = x;
        }
        else if (dataset.rows[index].x ||
            dataset.dataSeries.points[index].x != static_cast<double>(index))
        {
            result.error = CommitPreparationError::InvalidDataset;
            return result;
        }
    }
    if (!DataModel::ValidateDataSeries(dataset.dataSeries) ||
        !XData::ValidateActiveValues(result.commit.xState, count) ||
        !XData::IsValidStorage(result.commit.xStorage))
    {
        result.error = CommitPreparationError::InvalidExplicitX;
        return result;
    }
    return result;
}

ImportHostWritePlan BuildImportHostWritePlan(
    const PreparedImportCommit& prepared) noexcept
{
    ImportHostWritePlan plan;
    plan.finalMode = prepared.xState.mode;
    plan.writeExplicitXStorage = prepared.xState.mode == XData::Mode::Explicit;
    return plan;
}

bool MatchesImportedReadback(std::span<const float> readbackY,
    const XData::State& readbackX,
    const PreparedImportCommit& expected) noexcept
{
    if (expected.yValues.empty() ||
        expected.yValues.size() > XData::kCapacity ||
        !XData::IsValidMode(expected.xState.mode) ||
        readbackY.size() != expected.yValues.size() ||
        readbackX.mode != expected.xState.mode)
        return false;
    for (std::size_t index = 0; index < readbackY.size(); ++index)
    {
        if (readbackY[index] != expected.yValues[index]) return false;
        if (readbackX.mode == XData::Mode::Explicit &&
            readbackX.values[index] != expected.xState.values[index])
            return false;
    }
    return true;
}

bool HasImportedRuntimeGeometryChange(std::span<const float> beforeY,
    const XData::State& beforeX, const PreparedImportCommit& after) noexcept
{
    if (beforeY.size() != after.yValues.size()) return true;
    for (std::size_t index = 0; index < beforeY.size(); ++index)
        if (beforeY[index] != after.yValues[index]) return true;
    return XData::HasRuntimeGeometryChange(beforeX, beforeY.size(),
        after.xState, after.yValues.size());
}
}
