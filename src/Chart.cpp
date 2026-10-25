#include "Chart.h"
#include "RectShape.h"
#include "ChartRenderer.h"
#include "Axis.h"
#include "Color.h"
#include "ImageResource.h"
#include "TextRenderer.h"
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
    const ChartPadding initialPadding=padding;
    UpdateLayout();
    PrepareAxisTextLayout(renderer);
    ApplyHeadingLayout(renderer);
    UpdateLayout();
    // The first measured pass establishes margins; the second resolves title
    // anchors against the resulting plot rectangle without changing semantics.
    padding=initialPadding;
    PrepareAxisTextLayout(renderer);
    ApplyHeadingLayout(renderer);
    UpdateLayout();

    DrawBackground(renderer);

    

    DrawComponents(renderer);

    DrawChart(renderer);
    DrawHeading(renderer);
    // Measured margins are frame-local.  Preserve the chart's configured
    // baseline padding so repeated Preview/export evaluation cannot grow it.
    padding=initialPadding;
}

void Chart::SetHeading(std::wstring title,std::wstring subtitle,
    float titleSize,float subtitleSize,std::uint32_t titleColor,
    std::uint32_t subtitleColor,float outerPadding)
{
    chartTitle=std::move(title);chartSubtitle=std::move(subtitle);
    chartTitleSize=(std::clamp)(titleSize,8.0f,96.0f);
    chartSubtitleSize=(std::clamp)(subtitleSize,8.0f,72.0f);
    chartTitleColor=titleColor;chartSubtitleColor=subtitleColor;
    headingOuterPadding=(std::clamp)(outerPadding,0.0f,100.0f);
}

void Chart::ApplyHeadingLayout(ChartRenderer& renderer)
{
    if(chartTitle.empty()&&chartSubtitle.empty())return;
    float required=headingOuterPadding;
    if(auto* text=renderer.GetTextRenderBackend())
    {
        if(!chartTitle.empty()){TextStyle style;style.fontSize=chartTitleSize;
            required+=text->MeasureText(chartTitle,style).height+4.0f;}
        if(!chartSubtitle.empty()){TextStyle style;style.fontSize=chartSubtitleSize;
            required+=text->MeasureText(chartSubtitle,style).height+4.0f;}
    }
    else required+=chartTitleSize+chartSubtitleSize+8.0f;
    padding.top+=required;
}

void Chart::DrawHeading(ChartRenderer& renderer) const
{
    auto* text=renderer.GetTextRenderBackend();if(!text)return;
    float top=y+headingOuterPadding;
    const float alpha=renderer.GetRenderState().alpha;
    const auto draw=[&](const std::wstring& value,float size,
        std::uint32_t color)
    {
        if(value.empty())return;
        TextStyle style;style.fontSize=size;style.color=color;
        style.renderAlpha=alpha;style.horizontalAlignment=
            TextHorizontalAlignment::Center;style.verticalAlignment=
            TextVerticalAlignment::Top;style.clipRect={x,y,x+width,y+height};
        const auto metrics=text->MeasureText(value,style);
        text->DrawFormalText({value,{x+width*.5f,top},style});
        top+=metrics.height+4.0f;
    };
    draw(chartTitle,chartTitleSize,chartTitleColor);
    draw(chartSubtitle,chartSubtitleSize,chartSubtitleColor);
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
    const Color xAxisColor = Colors::FromInt(static_cast<int>(
        axisPresentationStyle.useXAxisOverride ?
            axisPresentationStyle.xAxisColor : axisPresentationStyle.axisColor));
    const Color yAxisColor = Colors::FromInt(static_cast<int>(
        axisPresentationStyle.useYAxisOverride ?
            axisPresentationStyle.yAxisColor : axisPresentationStyle.axisColor));
    const Color tickColor = Colors::FromInt(static_cast<int>(
        axisPresentationStyle.useTickOverride ?
            axisPresentationStyle.tickColor : axisPresentationStyle.axisColor));
    mutableXAxis.SetVisible(axisPresentationStyle.showXAxis);
    mutableYAxis.SetVisible(axisPresentationStyle.showYAxis);
    mutableXAxis.SetTicksVisible(axisPresentationStyle.showXTicks);
    mutableYAxis.SetTicksVisible(axisPresentationStyle.showYTicks);
    mutableXAxis.SetTickLength(axisPresentationStyle.tickLength);
    mutableYAxis.SetTickLength(axisPresentationStyle.tickLength);
    mutableXAxis.SetThickness(axisPresentationStyle.useXAxisOverride ?
        axisPresentationStyle.xAxisWidth : axisPresentationStyle.axisWidth);
    mutableYAxis.SetThickness(axisPresentationStyle.useYAxisOverride ?
        axisPresentationStyle.yAxisWidth : axisPresentationStyle.axisWidth);
    mutableXAxis.SetColor(xAxisColor);
    mutableYAxis.SetColor(yAxisColor);
    mutableXAxis.SetOpacity(static_cast<int>(axisPresentationStyle.useXAxisOverride ?
        axisPresentationStyle.xAxisOpacity : axisPresentationStyle.axisOpacity));
    mutableYAxis.SetOpacity(static_cast<int>(axisPresentationStyle.useYAxisOverride ?
        axisPresentationStyle.yAxisOpacity : axisPresentationStyle.axisOpacity));
    mutableXAxis.SetTickColor(tickColor);
    mutableYAxis.SetTickColor(tickColor);
    mutableXAxis.SetTickThickness(axisPresentationStyle.useTickOverride ?
        axisPresentationStyle.tickWidth : axisPresentationStyle.axisWidth);
    mutableYAxis.SetTickThickness(axisPresentationStyle.useTickOverride ?
        axisPresentationStyle.tickWidth : axisPresentationStyle.axisWidth);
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
        xTitleMetrics, yTitleMetrics, axisTitles, axisPresentationStyle,
        xAxis.GetTickDirection(), yAxis.GetTickDirection());
    axisTextLayout.xTitleBelow = xAxis.GetTickDirection() >= 0.0f;
    axisTextLayout.yTitleLeft = yAxis.GetTickDirection() >= 0.0f;
    if (axisPresentationStyle.titlePosition == AxisTitlePosition::FollowAxis)
    {
        const float xDirection = xAxis.GetTickDirection();
        const float yDirection = yAxis.GetTickDirection();
        axisTextLayout.xTitleAnchor.y = xAxis.GetBaselineY() + xDirection *
            (xAxis.GetTickLength() +
                (axisTextLayout.drawXLabels ? kAxisTickLabelGap + xLabelHeight : 0.0f) +
                kAxisTitleGap);
        axisTextLayout.yTitleAnchor.x = yAxis.GetBaselineX() - yDirection *
            (yAxis.GetTickLength() +
                (axisTextLayout.drawYLabels ? kAxisTickLabelGap + maximumYLabelWidth : 0.0f) +
                kAxisTitleGap);
    }
    padding.left = axisTextLayout.leftMargin;
    padding.right = axisTextLayout.rightMargin;
    padding.top = axisTextLayout.topMargin;
    padding.bottom = axisTextLayout.bottomMargin;
}

void Chart::ConfigureAxisPlacement(Axis& xAxis, Axis& yAxis,
    double yMinimum, double yMaximum, double xMinimum, double xMaximum)
{
    const AxisLinePlacement xPlacement = ResolveXAxisPlacement(
        axisPresentationStyle.xPosition, axisPresentationStyle.xCustomValue,
        yMinimum, yMaximum, plotArea.y, plotArea.y + plotArea.height);
    const AxisLinePlacement yPlacement = ResolveYAxisPlacement(
        axisPresentationStyle.yPosition, axisPresentationStyle.yCustomValue,
        xMinimum, xMaximum, plotArea.x, plotArea.x + plotArea.width);
    const float xCoordinate = xPlacement.valid
        ? xPlacement.coordinate : plotArea.y + plotArea.height;
    const float yCoordinate = yPlacement.valid ? yPlacement.coordinate : plotArea.x;
    xAxis.SetStart(plotArea.x, xCoordinate);
    xAxis.SetEnd(plotArea.x + plotArea.width, xCoordinate);
    xAxis.SetTickDirection(xPlacement.valid ? xPlacement.annotationDirection : 1.0f);
    yAxis.SetStart(yCoordinate, plotArea.y);
    yAxis.SetEnd(yCoordinate, plotArea.y + plotArea.height);
    // Axis' natural vertical perpendicular points left. Negate the shared
    // left/right annotation direction to preserve that convention.
    yAxis.SetTickDirection(yPlacement.valid ? -yPlacement.annotationDirection : 1.0f);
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
