#pragma once

#include <vector>

class TickGenerator
{
public:
    std::vector<float> Generate(
        float minimum,
        float maximum,
        int count
    ) const;
};