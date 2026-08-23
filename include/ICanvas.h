#pragma once

#include "Color.h"

class ICanvas
{
public:
    virtual ~ICanvas() = default;

    virtual void DrawRectangle(
        float left,
        float top,
        float right,
        float bottom,
        Color color
    ) = 0;

    virtual void DrawLine(
        float x1,
        float y1,
        float x2,
        float y2,
        float thickness,
        Color color
    ) = 0;
};