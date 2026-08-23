#include "Canvas.h"

#include "Drawable.h"
#include "ChartRenderer.h"

void Canvas::Add(Drawable* drawable)
{
    drawables.push_back(drawable);
}

void Canvas::Draw(ChartRenderer& renderer)
{
    for (Drawable* drawable : drawables)
{
    drawable->Draw(renderer);
}
}