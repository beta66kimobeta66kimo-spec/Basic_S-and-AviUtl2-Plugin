#include "Series.h"

void Series::Add(float value)
{
    values.push_back(value);
    pointColors.push_back(color);
}

void Series::Add(float value, const Color& pointColor)
{
    values.push_back(value);
    pointColors.push_back(pointColor);
}

void Series::Clear()
{
    values.clear();
    pointColors.clear();
}

const std::vector<float>& Series::GetValues() const
{
    return values;
}

void Series::SetColor(const Color& c)
{
    color = c;
}

const Color& Series::GetColor() const
{
    return color;
}

Color Series::GetPointColor(size_t index) const
{
    return index < pointColors.size() ? pointColors[index] : color;
}
