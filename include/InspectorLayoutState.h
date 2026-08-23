#pragma once

#include <algorithm>

struct InspectorScrollState
{
    int contentHeight = 0;
    int viewportHeight = 0;
    int maximum = 0;
    int position = 0;
    bool visible = false;
};

inline InspectorScrollState ResolveInspectorScrollState(
    int contentHeight, int viewportHeight, int requestedPosition)
{
    InspectorScrollState result;
    result.contentHeight = (std::max)(contentHeight, 0);
    result.viewportHeight = (std::max)(viewportHeight, 0);
    result.maximum = (std::max)(result.contentHeight - result.viewportHeight, 0);
    result.position = (std::clamp)(requestedPosition, 0, result.maximum);
    result.visible = result.maximum > 0;
    return result;
}
