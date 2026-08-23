#pragma once

#include <cstdint>

#include "Chart.h"
#include "Color.h"
#include "HeatmapPresentation.h"
#include "MatrixData.h"

class HeatmapChart final : public Chart
{
public:
    void SetMatrix(MatrixData matrix);
    void SetGradientColors(const Color& lowColor, const Color& highColor);
    void SetCellSpacing(double spacing);
    void SetLabels(HeatmapLabels labels);
    void SetPresentation(bool valueLabelsEnabled,
        std::uint32_t valueLabelColor, float valueLabelSize,
        bool categoryLabelsEnabled, bool legendEnabled,
        HeatmapLabelTiming labelTiming = HeatmapLabelTiming::WithCells);
    void SetReveal(HeatmapRevealPattern pattern, HeatmapRevealTiming timing);

protected:
    void DrawChart(ChartRenderer& renderer) override;

private:
    MatrixData matrix_;
    Color lowColor_ = Colors::Blue;
    Color highColor_ = Colors::Red;
    double spacing_ = 0.0;
    HeatmapLabels labels_;
    bool valueLabelsEnabled_ = false;
    std::uint32_t valueLabelColor_ = 0x00FFFFFFu;
    float valueLabelSize_ = 18.0f;
    bool categoryLabelsEnabled_ = false;
    bool legendEnabled_ = false;
    HeatmapLabelTiming labelTiming_ = HeatmapLabelTiming::WithCells;
    HeatmapRevealPattern revealPattern_ = HeatmapRevealPattern::Cell;
    HeatmapRevealTiming revealTiming_ = HeatmapRevealTiming::Sequential;
};
