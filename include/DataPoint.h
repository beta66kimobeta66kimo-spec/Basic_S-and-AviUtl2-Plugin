#pragma once

#include <cstdint>

// Runtime-only rendering data. The persistent Dynamic Data item is decoded by
// FrameProcessor; renderers receive this already-normalized representation.
struct DataPoint
{
    float value = 0.0f;
    uint32_t color = 0; // 0x00RRGGBB
    int opacity = 100;
};
