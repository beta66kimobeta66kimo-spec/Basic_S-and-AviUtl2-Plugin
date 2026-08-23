#pragma once
#include <memory>
#include <vector>
#include "PlotArea.h"
#include "Component.h"
class ChartRenderer;
#include "Drawable.h"
#include "ChartPadding.h"
#include "ChartBackground.h"
#include "Region.h"
#include "AxisTextLayout.h"
#include "AxisPresentationStyle.h"
#include <string>
class Chart : public Drawable
{
public:
    virtual ~Chart() = default;

    void SetPosition(float x, float y);
    void SetSize(float width, float height);

   void Draw(ChartRenderer& renderer) override;
   void AddComponent(std::shared_ptr<Component> component);
   
   const std::vector<std::shared_ptr<Component>>& GetComponents() const;
   ChartBackground& GetBackground();
   
   void AddRegion(std::shared_ptr<Region> region);
   const std::vector<std::shared_ptr<Region>>& GetRegions() const;
   const ChartBackground& GetBackground() const;
   void SetBackgroundImage(bool enabled, std::wstring path,
       BackgroundImageFitMode fitMode, double opacity, double scale);
   void SetAxisTitles(bool xEnabled, std::wstring xText,
       bool yEnabled, std::wstring yText);
   void SetAxisPresentationStyle(const AxisPresentationStyle& style);
protected:
    virtual void DrawChart(ChartRenderer& renderer);
    virtual void UpdateLayout();
    virtual void UpdatePlotArea();
    virtual void LayoutComponents();
    virtual void PrepareAxisTextLayout(ChartRenderer& renderer);
    void ConfigureAxisTextLayout(ChartRenderer& renderer,
        const std::vector<std::wstring>& xLabels,
        const std::vector<std::wstring>& yLabels,
        const Axis& xAxis, const Axis& yAxis);
    void DrawBackground(ChartRenderer& renderer);
    void DrawComponents(ChartRenderer& renderer);
    ChartBackground background;
   
    std::vector<std::shared_ptr<Component>> components;
    std::vector<std::shared_ptr<Region>> regions;
    ChartPadding padding;
    PlotArea plotArea;
    AxisTitleState axisTitles;
    AxisPresentationStyle axisPresentationStyle;
    CartesianAxisTextLayout axisTextLayout;
    float x = 0.0f;
    float y = 0.0f;

    float width = 100.0f;
    float height = 100.0f;
};
