#include "Chart.h"
#include "RectShape.h"
#include "ChartRenderer.h"
#include "Axis.h"
#include "Color.h"
#include "ImageResource.h"
#include <algorithm>
#include <utility>
void Chart::SetPosition(float x, float y)
{
    this->x = x;
    this->y = y;

    UpdateLayout();
}

void Chart::SetSize(float width, float height)
{
    this->width = width;
    this->height = height;

    UpdateLayout();
}
void Chart::AddComponent(std::shared_ptr<Component> component)
{
    components.push_back(component);
}

const std::vector<std::shared_ptr<Component>>&
Chart::GetComponents() const
{
    return components;
}

void Chart::AddRegion(std::shared_ptr<Region> region)
{
    regions.push_back(region);
}

const std::vector<std::shared_ptr<Region>>& Chart::GetRegions() const
{
    return regions;
}

void Chart::DrawComponents(ChartRenderer& renderer)
{
    for (auto& component : components)
    {
        component->Draw(renderer);
    }
}
void Chart::UpdateLayout()
{
    UpdatePlotArea();
    LayoutComponents();
}
void Chart::UpdatePlotArea()
{
    plotArea.x = x + padding.left;
    plotArea.y = y + padding.top;

    plotArea.width =
        width - padding.left - padding.right;

    plotArea.height =
        height - padding.top - padding.bottom;
}

void Chart::LayoutComponents()
{
}
void Chart::Draw(ChartRenderer& renderer)
{
    UpdateLayout();
    PrepareAxisTextLayout(renderer);
    UpdateLayout();
    // The first measured pass establishes margins; the second resolves title
    // anchors against the resulting plot rectangle without changing semantics.
    PrepareAxisTextLayout(renderer);
    UpdateLayout();

    DrawBackground(renderer);

    

    DrawComponents(renderer);

    DrawChart(renderer);
}

void Chart::SetAxisTitles(bool xEnabled, std::wstring xText,
    bool yEnabled, std::wstring yText)
{
    axisTitles = {xEnabled, std::move(xText), yEnabled, std::move(yText)};
}

void Chart::SetAxisPresentationStyle(const AxisPresentationStyle& style)
{
    axisPresentationStyle = SanitizeAxisPresentationStyle(style);
}

void Chart::PrepareAxisTextLayout(ChartRenderer&)
{
}

void Chart::ConfigureAxisTextLayout(ChartRenderer& renderer,
    const std::vector<std::wstring>& xLabels,
    const std::vector<std::wstring>& yLabels,
    const Axis& xAxis, const Axis& yAxis)
{
    Axis& mutableXAxis = const_cast<Axis&>(xAxis);
    Axis& mutableYAxis = const_cast<Axis&>(yAxis);
    const Color axisColor = Colors::FromInt(static_cast<int>(axisPresentationStyle.axisColor));
    mutableXAxis.SetVisible(axisPresentationStyle.showXAxis);
    mutableYAxis.SetVisible(axisPresentationStyle.showYAxis);
    mutableXAxis.SetTicksVisible(axisPresentationStyle.showXTicks);
    mutableYAxis.SetTicksVisible(axisPresentationStyle.showYTicks);
    mutableXAxis.SetTickLength(axisPresentationStyle.tickLength);
    mutableYAxis.SetTickLength(axisPresentationStyle.tickLength);
    mutableXAxis.SetThickness(axisPresentationStyle.axisWidth);
    mutableYAxis.SetThickness(axisPresentationStyle.axisWidth);
    mutableXAxis.SetColor(axisColor);
    mutableYAxis.SetColor(axisColor);
    mutableXAxis.SetOpacity(static_cast<int>(axisPresentationStyle.axisOpacity));
    mutableYAxis.SetOpacity(static_cast<int>(axisPresentationStyle.axisOpacity));
    ITextRenderBackend* backend = renderer.GetTextRenderBackend();
    TextMetrics xTitleMetrics{}, yTitleMetrics{};
    float maximumYLabelWidth = 0.0f;
    float xLabelHeight = 0.0f;
    if (backend != nullptr)
    {
        TextStyle labelStyle; labelStyle.fontSize = axisPresentationStyle.labelSize;
        TextStyle titleStyle; titleStyle.fontSize = axisPresentationStyle.titleSize;
        for (const auto& label : yLabels)
            maximumYLabelWidth = (std::max)(maximumYLabelWidth,
                backend->MeasureText(label, labelStyle).width);
        for (const auto& label : xLabels)
            xLabelHeight = (std::max)(xLabelHeight,
                backend->MeasureText(label, labelStyle).height);
        if (axisTitles.xEnabled)
            xTitleMetrics = backend->MeasureText(axisTitles.xText, titleStyle);
        if (axisTitles.yEnabled)
            yTitleMetrics = backend->MeasureText(axisTitles.yText, titleStyle);
    }
    axisTextLayout = BuildCartesianAxisTextLayout(
        {x, y, x + width, y + height}, plotArea,
        (std::max)(xAxis.GetTickLength(), yAxis.GetTickLength()),
        maximumYLabelWidth, xLabelHeight,
        xTitleMetrics, yTitleMetrics, axisTitles, axisPresentationStyle);
    padding.left = axisTextLayout.leftMargin;
    padding.bottom = axisTextLayout.bottomMargin;
}

void Chart::DrawChart(ChartRenderer&)
{
}
void Chart::DrawBackground(ChartRenderer& renderer)
{
    
    if (!background.IsVisible())
        return;

    RectShape rect;

rect.SetPosition(x, y);
rect.SetSize(width, height);

Color color = background.GetFillColor();

color.a = background.GetOpacity() / 100.0f;

rect.SetColor(color);

rect.Draw(renderer);

const BackgroundImageRequestState imageRequest{background.IsImageEnabled(),
    background.GetImagePath(), background.GetImageOpacity()};
const bool shouldRequestImage = ShouldRequestBackgroundImageResource(imageRequest);
if (shouldRequestImage)
{
    const auto image = GetSharedImageResourceCache().Resolve(background.GetImagePath());
    if (ShouldDrawBackgroundImage(imageRequest, image.get()))
    {
        const ImagePlacement placement = CalculateImagePlacement(image->width,
            image->height, {x,y,x+width,y+height}, background.GetImageFitMode(),
            BackgroundImageAlignment::Center, background.GetImageScale());
        if (placement.valid)
        {
            renderer.DrawImage(*image, placement, background.GetImageOpacity());
        }
    }
}

// ---------------------
// Draw Border
// ---------------------

Color border = background.GetBorderColor();
border.a = background.GetBorderOpacity() / 100.0f;

float thickness = background.GetBorderThickness();

renderer.DrawLine(
    x,
    y,
    x + width,
    y,
    thickness,
    border
);

renderer.DrawLine(
    x + width,
    y,
    x + width,
    y + height,
    thickness,
    border
);

renderer.DrawLine(
    x + width,
    y + height,
    x,
    y + height,
    thickness,
    border
);

renderer.DrawLine(
    x,
    y + height,
    x,
    y,
    thickness,
    border
);
}

ChartBackground& Chart::GetBackground()
{
    return background;
}

const ChartBackground& Chart::GetBackground() const
{
    return background;
}
void Chart::SetBackgroundImage(bool enabled, std::wstring path,
    BackgroundImageFitMode fitMode, double opacity, double scale)
{ background.SetImage(enabled,std::move(path),fitMode,opacity,scale); }
