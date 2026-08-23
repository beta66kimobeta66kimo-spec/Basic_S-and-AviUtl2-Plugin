#include "ReferenceLine.h"

#include <cmath>

bool IsValidReferenceLine(const ReferenceLine& line)
{
    return std::isfinite(line.value) &&
        std::isfinite(line.width) && line.width > 0.0f &&
        std::isfinite(line.opacity) && line.opacity >= 0.0f && line.opacity <= 1.0f &&
        std::isfinite(line.color.r) && std::isfinite(line.color.g) &&
        std::isfinite(line.color.b) && std::isfinite(line.color.a);
}
