#pragma once

#include "Chart.h"
#include "BoxPlotStats.h"
#include "Color.h"

class ChartRenderer;

class BoxPlotChart final : public Chart
{
public:
    void SetValues(const std::vector<float>& values);
    void SetWhiskerMode(BoxWhiskerMode value) { whiskerMode = value; }
    void SetWhiskerMultiplier(float value) { whiskerMultiplier = value; }
    [[nodiscard]] float GetWhiskerMultiplier() const noexcept
    { return whiskerMultiplier; }
    void SetHorizontal(bool value) { horizontal = value; }
    void SetBoxWidth(float value) { boxWidth = value; }
    void SetStyle(Color fill, int fillOpacity, Color border, float borderWidth, Color median, float medianWidth, Color whisker, float whiskerWidth, float capSize);
    void SetOutlierStyle(Color color,float size)
    { outlier=color;outlierSize=size; }
    void SetBackgroundVisible(bool visible) { GetBackground().SetVisible(visible); }
    void SetBackgroundColor(const Color& color) { GetBackground().SetFillColor(color); }
    void SetBackgroundOpacity(int opacity) { GetBackground().SetOpacity(opacity); }
    void SetBackgroundBorderColor(const Color& color) { GetBackground().SetBorderColor(color); }
    void SetBackgroundBorderThickness(float thickness) { GetBackground().SetBorderThickness(thickness); }
    void SetBackgroundBorderOpacity(int opacity) { GetBackground().SetBorderOpacity(opacity); }
protected:
    void DrawChart(ChartRenderer& renderer) override;
private:
    std::vector<float> values;
    BoxWhiskerMode whiskerMode = BoxWhiskerMode::Iqr15;
    bool horizontal = false;
    float boxWidth = .45f, borderWidth = 1.0f, medianWidth = 2.0f, whiskerWidth = 1.0f, capSize = .18f;
    float whiskerMultiplier = 1.5f;
    int fillOpacity = 70;
    float outlierSize = 8.0f;
    Color fill = Colors::Blue, border = Colors::Black, median = Colors::Black,
        whisker = Colors::Black, outlier = Colors::Red;
};
