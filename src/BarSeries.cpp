#include "BarSeries.h"

void BarSeries::SetSpacing(float s)
{
    spacing = s;
}

float BarSeries::GetSpacing() const
{
    return spacing;
}

void BarSeries::SetWidth(float w)
{
    widthRatio = w;
}

float BarSeries::GetWidth() const
{
    return widthRatio;
}
