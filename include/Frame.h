#pragma once

#include <memory>
#include <windows.h>
#include "filter2.h"

class Frame
{
public:
    int width = 0;
    int height = 0;

    std::unique_ptr<PIXEL_RGBA[]> pixels;

    bool IsValid() const
    {
        return pixels != nullptr &&
               width > 0 &&
               height > 0;
    }

    void Reset()
    {
        pixels.reset();
        width = 0;
        height = 0;
    }
};