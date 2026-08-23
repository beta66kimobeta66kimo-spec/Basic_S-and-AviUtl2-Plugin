#include "ChartBackground.h"
#include <utility>
void ChartBackground::SetVisible(bool visible)
{
    this->visible = visible;
}
bool ChartBackground::IsVisible() const
{
    return visible;
}
const Color& ChartBackground::GetFillColor() const
{
    return fillColor;
}
void ChartBackground::SetFillColor(const Color& color)
{
    fillColor = color;
}
void ChartBackground::SetBorderColor(const Color& color)
{
    borderColor = color;
}


const Color& ChartBackground::GetBorderColor() const
{
    return borderColor;
}


void ChartBackground::SetBorderThickness(float thickness)
{
    borderThickness = thickness;
}


float ChartBackground::GetBorderThickness() const
{
    return borderThickness;
}
void ChartBackground::SetOpacity(int opacity)
{
    if (opacity < 0)
        opacity = 0;

    if (opacity > 100)
        opacity = 100;

    this->opacity = opacity;
}

int ChartBackground::GetOpacity() const
{
    return opacity;
}
void ChartBackground::SetBorderOpacity(int opacity)
{
    if (opacity < 0)
        opacity = 0;

    if (opacity > 100)
        opacity = 100;

    borderOpacity = opacity;
}

int ChartBackground::GetBorderOpacity() const
{
    return borderOpacity;
}
void ChartBackground::SetImage(bool enabled, std::wstring path,
    BackgroundImageFitMode fitMode, double opacity, double scale)
{ imageEnabled=enabled; imagePath=std::move(path); imageFitMode=fitMode; imageOpacity=opacity; imageScale=scale; }
bool ChartBackground::IsImageEnabled() const { return imageEnabled; }
const std::wstring& ChartBackground::GetImagePath() const { return imagePath; }
BackgroundImageFitMode ChartBackground::GetImageFitMode() const { return imageFitMode; }
double ChartBackground::GetImageOpacity() const { return imageOpacity; }
double ChartBackground::GetImageScale() const { return imageScale; }
