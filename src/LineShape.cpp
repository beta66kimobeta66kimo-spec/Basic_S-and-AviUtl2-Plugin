#include "LineShape.h"
#include "ChartRenderer.h"

void LineShape::SetStart(float x, float y)
{
    x1 = x;
    y1 = y;
}

void LineShape::SetEnd(float x, float y)
{
    x2 = x;
    y2 = y;
}

void LineShape::SetThickness(float newThickness)
{
    thickness = newThickness;
}

void LineShape::SetColor(const Color& newColor)
{
    color = newColor;
}

void LineShape::Draw(ChartRenderer& renderer)
{
    renderer.DrawLine(
        x1,
        y1,
        x2,
        y2,
        thickness,
        color
    );
}
void LineShape::SetLine(
    float startX,
    float startY,
    float endX,
    float endY
)
{
    x1 = startX;
    y1 = startY;

    x2 = endX;
    y2 = endY;
}