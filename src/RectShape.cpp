#include "RectShape.h"
#include <windows.h>
#include "ChartRenderer.h"
#include "DebugLog.h"
void RectShape::Draw(ChartRenderer& renderer)
{
    

    renderer.DrawRectangle(
        x,
        y,
        x + width,
        y + height,
        color
    );
}
void RectShape::SetPosition(float x, float y)
{
    this->x = x;
    this->y = y;
}

void RectShape::SetSize(float width, float height)
{
    this->width = width;
    this->height = height;
}

void RectShape::SetColor(const Color& color)
{
    this->color = color;
}


void RectShape::SetBounds(
    float x,
    float y,
    float width,
    float height
)
{
    this->x = x;
    this->y = y;

    this->width = width;
    this->height = height;
}