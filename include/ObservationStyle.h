#pragma once

#include "ColorRule.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace ObservationStyle
{
struct ResolvedStyle
{
    std::size_t sourceIndex = 0;
    uint32_t color = 0;
    int opacity = 0;
};

// A transformed display observation must retain exactly one valid raw-row
// identity.  Geometry uses display indices; observation-owned presentation
// always resolves through this source identity.
inline bool ValidateSourceMapping(std::size_t displayCount,
    const std::vector<std::size_t>& sourceIndices,
    std::size_t rawObservationCount) noexcept
{
    if (sourceIndices.size() != displayCount) return false;
    for (const std::size_t sourceIndex : sourceIndices)
        if (sourceIndex >= rawObservationCount) return false;
    return true;
}

inline bool ResolveSourceObservationIndex(std::size_t displayIndex,
    std::size_t displayCount,
    const std::vector<std::size_t>& sourceIndices,
    std::size_t rawObservationCount,
    std::size_t& sourceIndex) noexcept
{
    if (displayIndex >= displayCount ||
        !ValidateSourceMapping(displayCount, sourceIndices, rawObservationCount))
        return false;
    sourceIndex = sourceIndices[displayIndex];
    return true;
}

template <typename Point>
bool BuildDisplayStyles(const ColorRules::ColorRuleState& colorRule,
    const ColorRules::OpacityRuleState& opacityRule,
    const std::vector<Point>& rawObservations,
    std::size_t displayCount,
    const std::vector<std::size_t>& sourceIndices,
    std::vector<ResolvedStyle>& output)
{
    output.clear();
    if (!ValidateSourceMapping(displayCount, sourceIndices,
            rawObservations.size()))
        return false;

    output.reserve(displayCount);
    for (std::size_t displayIndex = 0; displayIndex < displayCount;
        ++displayIndex)
    {
        const std::size_t sourceIndex = sourceIndices[displayIndex];
        output.push_back({sourceIndex,
            ColorRules::ResolveDataColor(colorRule, rawObservations,
                sourceIndex),
            ColorRules::ResolveDataOpacity(opacityRule, rawObservations,
                sourceIndex)});
    }
    return true;
}
}
