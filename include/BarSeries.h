#pragma once

#include "Series.h"

class BarSeries : public Series
{
public:
    void SetSpacing(float spacing);
    float GetSpacing() const;

    void SetWidth(float width);
    float GetWidth() const;

private:
    float spacing = 10.0f;
    float widthRatio = 0.8f;
};