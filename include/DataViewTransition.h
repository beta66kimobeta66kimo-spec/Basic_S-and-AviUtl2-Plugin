#pragma once

#include "DatasetChartAdapter.h"
#include "Rendering/RgbaSurface.h"

#include <cstdint>

namespace DataModel
{
struct DataViewTransitionSpecification
{
    DatasetViewTransitionEffect effect = DatasetViewTransitionEffect::Crossfade;
    std::uint32_t durationMilliseconds = 300;
    int easing = 3;
    auto operator<=>(const DataViewTransitionSpecification&) const = default;
};

[[nodiscard]] double EvaluateDataViewTransitionProgress(
    const DataViewTransitionSpecification& specification,
    double elapsedMilliseconds) noexcept;

// Host/UI-independent deterministic surface evaluation. Source and
// destination remain separate endpoint renders; no synthetic Dataset values
// or frame-history dependency is introduced.
[[nodiscard]] bool EvaluateDataViewTransition(
    const Rendering::RgbaSurface& source,
    const Rendering::RgbaSurface& destination,
    const DataViewTransitionSpecification& specification,
    double elapsedMilliseconds,
    Rendering::RgbaSurface& output) noexcept;
}
