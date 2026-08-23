#pragma once
#include "Series.h"

class LineSeries : public Series
{
public:
    void SetLineWidth(float width){ lineWidth = width; }
    float GetLineWidth() const { return lineWidth; }
private:
    float lineWidth = 2.0f;
};
