#include "TickGenerator.h"

std::vector<float> TickGenerator::Generate(
    float minimum,
    float maximum,
    int count
) const
{
    std::vector<float> ticks;

    if (count <= 0)
    {
        ticks.push_back(minimum);
        ticks.push_back(maximum);
        return ticks;
    }

    float step = (maximum - minimum) / static_cast<float>(count);

    for (int i = 0; i <= count; ++i)
    {
        ticks.push_back(minimum + step * i);
    }

    return ticks;
}