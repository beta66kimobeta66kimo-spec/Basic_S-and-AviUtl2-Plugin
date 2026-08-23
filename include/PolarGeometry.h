#pragma once
#include "Color.h"

struct PolarSector
{
    float startAngle; // radians
    float endAngle;   // radians

    float innerRadius; // pixels
    float outerRadius; // pixels

    Color color;
    
    bool borderEnabled;
    Color borderColor;
    float borderWidth;
};
