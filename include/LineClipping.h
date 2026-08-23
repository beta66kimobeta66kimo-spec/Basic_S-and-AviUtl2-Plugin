#pragma once

#include <algorithm>
#include <cmath>

#include "PlotArea.h"

// Liang-Barsky clipping shared by formal statistical line overlays.
inline bool ClipLineSegmentToPlotArea(
    const PlotArea& area,
    float& x0,
    float& y0,
    float& x1,
    float& y1)
{
    const float dx = x1 - x0;
    const float dy = y1 - y0;
    float t0 = 0.0f;
    float t1 = 1.0f;
    const float p[] = { -dx, dx, -dy, dy };
    const float q[] = {
        x0 - area.x,
        area.x + area.width - x0,
        y0 - area.y,
        area.y + area.height - y0
    };

    for (int index = 0; index < 4; ++index)
    {
        if (std::abs(p[index]) <= 1.0e-6f)
        {
            if (q[index] < 0.0f) return false;
            continue;
        }

        const float t = q[index] / p[index];
        if (p[index] < 0.0f)
            t0 = (std::max)(t0, t);
        else
            t1 = (std::min)(t1, t);

        if (t0 > t1) return false;
    }

    const float originalX = x0;
    const float originalY = y0;
    x0 = originalX + dx * t0;
    y0 = originalY + dy * t0;
    x1 = originalX + dx * t1;
    y1 = originalY + dy * t1;
    return true;
}
