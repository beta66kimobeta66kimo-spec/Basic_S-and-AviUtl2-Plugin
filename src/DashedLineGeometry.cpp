#include "DashedLineGeometry.h"

#include <algorithm>
#include <cmath>

std::vector<DashedLineSegment> BuildDashedLineGeometry(CurvePoint start,
    CurvePoint end, double dashLength, double gapLength)
{
    std::vector<DashedLineSegment> result;
    const double dx = end.x - start.x, dy = end.y - start.y;
    const double length = std::hypot(dx, dy);
    if (!std::isfinite(length) || length <= 0.0 || !std::isfinite(dashLength) ||
        !std::isfinite(gapLength) || dashLength <= 0.0 || gapLength < 0.0) return result;
    const double ux = dx / length, uy = dy / length;
    const double period = dashLength + gapLength;
    for (double position = 0.0; position < length; position += period)
    {
        const double finish = std::min(length, position + dashLength);
        result.push_back({{start.x + ux * position, start.y + uy * position},
            {start.x + ux * finish, start.y + uy * finish}});
        if (period <= 0.0) break;
    }
    return result;
}
