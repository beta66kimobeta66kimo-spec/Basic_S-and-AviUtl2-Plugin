#pragma once

class ChartRenderer;

class Region
{
public:
    virtual ~Region() = default;

    virtual void UpdateLayout() {}

    virtual void Draw(ChartRenderer& renderer) = 0;
};
