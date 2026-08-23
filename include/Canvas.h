#pragma once

#include <vector>

class Drawable;
class ChartRenderer;

class Canvas
{
public:
    void Add(Drawable* drawable);

    void Draw(ChartRenderer& renderer);

private:
    std::vector<Drawable*> drawables;
};