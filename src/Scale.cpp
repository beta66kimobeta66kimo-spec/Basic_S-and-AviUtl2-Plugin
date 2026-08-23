#include "Scale.h"

void Scale::SetRange(
    float min,
    float max
)
{
    minimum = min;
    maximum = max;
}

void Scale::SetArea(
    float y,
    float h
)
{
    top = y;
    height = h;
}

float Scale::ValueToY(float value) const
{
    if (maximum <= minimum)
    {
        return top + height;
    }

    float ratio =
        (value - minimum) /
        (maximum - minimum);

    return top + height * (1.0f - ratio);
}
float Scale::RatioToY(float ratio) const
{
    return top + height * (1.0f - ratio);
}

float Scale::GetMinimum() const
{
    return minimum;
}

float Scale::GetMaximum() const
{
    return maximum;
}
