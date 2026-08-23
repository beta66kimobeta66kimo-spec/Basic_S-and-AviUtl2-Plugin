#pragma once

#include "XYDataModel.h"

#include <cstddef>
#include <vector>

namespace DataTransform
{
enum class ValueMode
{
    RawValue = 0,
    Difference = 1,
    ChangeRate = 2,
    DifferenceFromMean = 3,
};

struct DataTransformResult
{
    bool valid = false;
    DataModel::DataSeries series;
    ValueMode mode = ValueMode::RawValue;
    std::vector<std::size_t> sourceIndices;
};

// Pure transformation over input row order. The source series is never
// mutated or sorted. Difference and ChangeRate associate each result with the
// current observation (index i), not its predecessor.
[[nodiscard]] DataTransformResult TransformDataSeries(
    const DataModel::DataSeries& source, ValueMode mode);

// Stable Host SELECT codec.  Never infer persisted values from enum ordinals.
[[nodiscard]] ValueMode ValueModeFromHostValue(int value) noexcept;
[[nodiscard]] int ValueModeToHostValue(ValueMode mode) noexcept;

// PR #31 scope: Polar and Box Plot retain their raw-value semantics.
[[nodiscard]] bool SupportsValueTransform(int chartType) noexcept;

// Shared Formal/Preview adapter.  Exactly one transformation is performed;
// unsupported charts use RawValue without mutating the requested mode.
[[nodiscard]] DataTransformResult BuildDisplayDataSeries(
    const DataModel::DataSeries& source, ValueMode requestedMode, int chartType);
}
