#pragma once

#include <vector>
#include "Color.h"

class Series
{
public:

    void Add(float value);
    void Add(float value, const Color& pointColor);

    void Clear();

    const std::vector<float>& GetValues() const;
    Color GetPointColor(size_t index) const;

    void SetColor(const Color& color);
    const Color& GetColor() const;

protected:

    std::vector<float> values;
    std::vector<Color> pointColors;

    Color color = Colors::Blue;
};
