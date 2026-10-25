#pragma once

#include "Chart.h"
#include <memory>
#include <vector>
#include "PointLayout.h"
#include "Grid.h"
#include "Axis.h"
#include "Scale.h"
#include "TickGenerator.h"
#include "ExplicitXAxis.h"
#include "LineSeries.h"
#include "LineStyle.h"
#include "MarkerRenderer.h"
#include "ReferenceLine.h"
#include "AboveBelowMean.h"
#include "AreaGeometry.h"
#include "StatisticalInterval.h"
#include "StandardDeviationBand.h"
#include "XYDataModel.h"
#include "Animation/AnimatedLineGeometry.h"
#include "NumericYAxis.h"
#include "CurveLayer.h"
#include "CurvePresentation.h"
#include "FunctionRuntime.h"
#include "FunctionViewport.h"
#include "CartesianNumericMapper.h"
#include "FunctionAnalysis.h"
#include <string>
#include <cstdint>
#include <optional>
#include <utility>

class LineChart : public Chart
{
public:
    LineChart();

    Grid& GetGrid();
    Axis& GetXAxis();
    Axis& GetYAxis();
    LineSeries& GetSeries();

    Scale& GetScale();
    const Scale& GetScale() const;

    void SetSeriesColor(const Color& color);
    void SetSeriesWidth(float width);
    void SetLineColor(const Color& color);
    void SetLineWidth(float width);
    void SetLineStyle(LineStyle style);
    void SetMarkerVisible(bool visible);
    void SetMarkerShape(MarkerShape shape);
    void SetMarkerSize(float size);
    void SetMarkerColor(const Color& color);
    void SetMeanLine(const ReferenceLine& line);
    void SetAboveBelowMeanStyle(const AboveBelowMeanStyle& style);
    void SetMeanDifferenceAreaStyle(const MeanDifferenceAreaStyle& style);
    void SetStandardDeviationBand(const StatisticalInterval& interval,
        const StandardDeviationBandStyle& style);
    void SetCurveOverlay(const CurveResult& curve, const CurveStyle& style,
        const CurveModelInfoOptions& info);
    void SetFunctionOverlay(const FunctionSampling::FunctionCurveGeometry& geometry,
        const FunctionLayerStyle& style, const FunctionAsymptoteStyle& asymptoteStyle,
        std::wstring expression, double functionXMinimum, double functionXMaximum);
    void SetFunctionViewport(const FunctionViewportSettings& settings);
    void SetFunctionAnalysis(const MathematicalAnalysisState& state,
        const MathematicalAnalysisResult& result);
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
    void SetDataSeries(const DataModel::DataSeries& data, const std::vector<Color>& pointColors,
        DataModel::XLayoutMode xMode = DataModel::XLayoutMode::Ordinal);
    void SetSegmentStarts(const std::vector<std::uint8_t>& starts);
    void SetSeries(const LineSeries& series);

protected:
    void LayoutComponents() override;
    void DrawChart(ChartRenderer& renderer) override;
    void PrepareAxisTextLayout(ChartRenderer& renderer) override;

private:
    void BuildLayout();
    void BuildScale();
    void BuildExplicitXAxisLayout();
    void BuildPointLayout();
    void DrawLines(ChartRenderer& renderer);
    void DrawMeanDifferenceArea(ChartRenderer& renderer) const;
    void DrawStandardDeviationBandFill(ChartRenderer& renderer) const;
    void DrawStandardDeviationBoundaryLines(ChartRenderer& renderer) const;
    void DrawAnimatedLines(ChartRenderer& renderer);
    std::vector<Animation::AnimatedLinePoint> BuildFinalAnimatedLineGeometry(
        const Animation::RenderState& state, std::size_t begin = 0,
        std::size_t end = static_cast<std::size_t>(-1)) const;
    std::vector<std::pair<std::size_t, std::size_t>> SegmentRanges() const;
    void DrawColoredSegment(ChartRenderer& renderer, const PointLayout& start, float startValue,
        const PointLayout& end, float endValue, Color color) const;
    void DrawVisibleMarkers(
    ChartRenderer& renderer,
    const std::vector<float>& segmentLengths,
    float targetLen
);
    LineSeries series;
    LineStyle lineStyle = LineStyle::Solid;
    bool markerVisible = true;
    MarkerShape markerShape = MarkerShape::Circle;
    float markerSize = 4.0f;
    Color markerColor = Colors::White;
    ReferenceLine meanLine;
    AboveBelowMeanStyle aboveBelowMeanStyle;
    MeanDifferenceAreaStyle meanDifferenceAreaStyle;
    StatisticalInterval standardDeviationInterval;
    StandardDeviationBandStyle standardDeviationBandStyle;
    CurveResult curveOverlay;
    CurveStyle curveStyle;
    CurveModelInfoOptions curveInfo;
    FunctionSampling::FunctionCurveGeometry functionGeometry;
    FunctionLayerStyle functionStyle;
    FunctionAsymptoteStyle functionAsymptoteStyle;
    std::wstring functionExpression;
    double functionXMinimum = 0.0;
    double functionXMaximum = 0.0;
    FunctionViewportSettings functionViewport;
    std::optional<MathematicalAnalysisState> functionAnalysis;
    std::optional<MathematicalAnalysisResult> functionAnalysisResult;
    Scale scale;
    TickGenerator tickGenerator;
    std::vector<float> ticks;
    NumericYAxisLayout numericYAxisLayout;
    std::vector<PointLayout> pointLayouts;
    DataModel::DataSeries dataSeries;
    DataModel::XLayoutMode xLayoutMode = DataModel::XLayoutMode::Ordinal;
    DataModel::XPlotLayout xPlotLayout;
    CartesianNumericMapper functionCartesianMapper;
    ExplicitXAxisLayout explicitXAxisLayout;
    bool numericXAxisActive = false;
    bool hasDataSeries = false;
    std::vector<std::uint8_t> segmentStarts;

    std::shared_ptr<Grid> grid;
    std::shared_ptr<Axis> xAxis;
    std::shared_ptr<Axis> yAxis;
};


