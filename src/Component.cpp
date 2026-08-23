#include "Component.h"

void Component::SetPosition(float newX, float newY)
{
    x = newX;
    y = newY;
}

void Component::SetSize(float newWidth, float newHeight)
{
    width = newWidth;
    height = newHeight;
}
void Component::SetBounds(
    const PlotArea& plotArea
)
{
    SetPosition(
        plotArea.x,
        plotArea.y
    );

    SetSize(
        plotArea.width,
        plotArea.height
    );
}
