#pragma once
#include "Chart.h"
#include <vector>
#include <memory>
#include "PolarGeometry.h"

enum class PolarStyle
{
    Pie = 0,
    Rose
};

enum class PolarDirection
{
    Clockwise = 0,
    Counterclockwise
};

class PolarChart : public Chart
{
public:
    PolarChart();

    PolarChart(const PolarChart&) = delete;
    PolarChart& operator=(const PolarChart&) = delete;

    void DrawChart(ChartRenderer& renderer) override;

    // configuration API expected by FrameProcessor
    void SetSeriesColor(const Color& color);
    void SetSeriesWidth(float width);

    void SetBackgroundVisible(bool visible);
    void SetBackgroundColor(const Color& color);
    void SetBackgroundOpacity(int opacity);
    void SetBackgroundBorderColor(const Color& color);
    void SetBackgroundBorderThickness(float thickness);
    void SetBackgroundBorderOpacity(int opacity);

    // Cartesian Grid/Axis are not applicable to Pie/Rose; these no-op wrappers retain API compatibility.
    void SetGridVisible(bool visible);
    void SetGridColor(const Color& color);
    void SetGridRows(int rows);
    void SetGridColumns(int columns);
    void SetGridThickness(float thickness);
    void SetGridOpacity(int opacity);

    void SetAxisColor(const Color& color);
    void SetAxisThickness(float thickness);
    void SetAxisOpacity(int opacity);

    void AddValue(float v);
    void AddValue(float value, const Color& color);
    void SetStyle(PolarStyle s);
    void SetStartAngleDegrees(float degrees);
    void SetDirection(PolarDirection direction);
    void SetInnerRadiusRatio(float ratio);
    void SetSliceBorderEnabled(bool enabled);
    void SetSliceBorderColor(const Color& color);
    void SetSliceBorderWidth(float width);

protected:
    void BuildSectors();

private:
    std::vector<float> values;
    std::vector<Color> pointColors;
    std::vector<PolarSector> sectors;
    Color seriesColor{1,1,1,1};
    PolarStyle style = PolarStyle::Pie;
    float startAngleDegrees = 0.0f;
    PolarDirection direction = PolarDirection::Clockwise;
    float innerRadiusRatio = 0.0f;
    bool sliceBorderEnabled = true;
    Color sliceBorderColor{1,1,1,1};
    float sliceBorderWidth = 1.0f;
};
