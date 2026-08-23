#pragma once

class ChartRenderer;

class Drawable
{
public:
    virtual ~Drawable() = default;

    virtual void Draw(ChartRenderer& renderer) = 0;
};