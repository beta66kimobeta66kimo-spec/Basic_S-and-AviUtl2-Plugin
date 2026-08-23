#pragma once
#include <memory>
#include <cfloat>
#include "BarLayout.h"
#include "Grid.h"
#include "Axis.h"
#include <vector>
#include "Chart.h"
#include "Color.h"
#include "BarSeries.h"
#include "Scale.h"
#include "TickGenerator.h"
#include "RevealMode.h"
#include "ReferenceLine.h"
#include "AboveBelowMean.h"
#include "NumericYAxis.h"
#include "BarPresentation.h"
class ChartRenderer;

class BarChart : public Chart
{
public:
    BarChart();

    // ===== Configuration API =====
    Grid& GetGrid();
    Axis& GetXAxis();
    Axis& GetYAxis();
    BarSeries& GetSeries();

    Scale& GetScale();
    const Scale& GetScale() const;
// ===== Convenience API =====
void SetSeriesColor(const Color& color);
void SetSeriesWidth(float width);
void SetBarColor(const Color& color);
void SetBarSpacing(float spacing);
void SetBarWidth(float width);
void SetBackgroundVisible(bool visible);
void SetBackgroundColor(const Color& color);
void SetBackgroundOpacity(int opacity);
void SetBackgroundBorderColor(const Color& color);
void SetBackgroundBorderThickness(float thickness);
void SetBackgroundBorderOpacity(int opacity);
void SetGridVisible(bool visible);
void SetGridColor(const Color& color);
void SetGridRows(int rows);
void SetGridColumns(int columns);
void SetGridThickness(float thickness);
void SetGridOpacity(int opacity);
void SetAxisColor(const Color& color);
void SetAxisThickness(float thickness);
void SetAxisOpacity(int opacity);

void AddValue(float value);
void AddValue(float value, const Color& color);
void SetSeries(const BarSeries& series);

void SetRevealMode(RevealMode mode);
void SetShowValue(bool show);
void SetValueColor(const Color& color);
void SetValueSize(float size);
void SetValueOffsetY(float offset);
void SetMeanLine(const ReferenceLine& line);
void SetAboveBelowMeanStyle(const AboveBelowMeanStyle& style);
void SetBaselineValues(const std::vector<double>& values);

    void DrawChart(ChartRenderer&) override;

protected:
    void LayoutComponents() override;
    void PrepareAxisTextLayout(ChartRenderer& renderer) override;

private:
    void BuildLayout();
    void DrawBars(ChartRenderer& renderer);
    void DrawValueLabels(ChartRenderer& renderer);

    void DrawValueReveal(ChartRenderer& renderer);
    void DrawWidthReveal(ChartRenderer& renderer);
    void DrawLeftToRight(ChartRenderer& renderer);

    BarSeries series;
    std::vector<BarLayout> barLayouts;
    std::vector<double> baselineValues;
    std::vector<BarPresentation::BarValueGeometry> barValueGeometries;
    Scale scale;
    TickGenerator tickGenerator;
    std::vector<float> ticks;
    NumericYAxisLayout numericYAxisLayout;
    
    RevealMode revealMode = RevealMode::Value;
    bool showValue = false;

    Color valueColor = Color(0.0f, 0.0f, 0.0f, 1.0f);
    ReferenceLine meanLine;
    AboveBelowMeanStyle aboveBelowMeanStyle;

    float valueSize = 18.0f;

    float valueOffsetY = 6.0f;

    std::shared_ptr<Grid> grid;
    std::shared_ptr<Axis> xAxis;
    std::shared_ptr<Axis> yAxis;
};

