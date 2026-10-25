#pragma once

#include "Chart.h"
#include "PointLayout.h"
#include "Grid.h"
#include "Axis.h"
#include "Scale.h"
#include "TickGenerator.h"
#include "ExplicitXAxis.h"
#include "NumericYAxis.h"
#include "Series.h"
#include "MarkerRenderer.h"
#include "Color.h"
#include "ReferenceLine.h"
#include "RegressionLine.h"
#include "RegressionResidualBand.h"
#include "ResidualGeometry.h"
#include "ResidualLine.h"
#include "StatisticalOutlier.h"
#include "XYDataModel.h"
#include "CurveLayer.h"
#include "CurvePresentation.h"
#include "FunctionRuntime.h"
#include "FunctionViewport.h"
#include "CartesianNumericMapper.h"
#include "FunctionAnalysis.h"
#include <memory>
#include <optional>
#include <string>
#include <vector>

class ChartRenderer;

class ScatterChart : public Chart
{
public:
    ScatterChart();

    Grid& GetGrid();
    Axis& GetXAxis();
    Axis& GetYAxis();

    Scale& GetScale();
    const Scale& GetScale() const;

    void SetSeriesColor(const Color& color);
    void SetSeriesWidth(float width);
    void SetMarkerVisible(bool visible);
    void SetMarkerShape(MarkerShape shape);
    void SetMarkerSize(float size);
    void SetMarkerColor(const Color& color);
    void SetMeanLine(const ReferenceLine& line);
    void SetRegression(const LinearRegressionResult& regression, const RegressionLineStyle& style);
    void SetRegressionResidualBand(const ResidualSpreadResult& spread,
        double multiplier, const RegressionResidualBandStyle& style);
    void SetRegressionOutlierHighlighting(const std::vector<bool>& outliers,
        const Color& color);
    void SetResidualLines(const std::vector<ResidualSegment>& segments, const ResidualLineStyle& style);
    void SetOutlierHighlighting(const std::vector<bool>& outliers, const ScatterOutlierStyle& style);
    void SetCurveOverlay(const CurveResult& curve, const CurveStyle& style,
        const CurveModelInfoOptions& info);
    void SetFunctionOverlay(const FunctionSampling::FunctionCurveGeometry& geometry,
        const FunctionLayerStyle& style, const FunctionAsymptoteStyle& asymptoteStyle,
        std::wstring expression, double functionXMinimum, double functionXMaximum);
    void SetFunctionViewport(const FunctionViewportSettings& settings);
    void SetFunctionAnalysis(const MathematicalAnalysisState& state,
        const MathematicalAnalysisResult& result);
    void AddValue(float value);
    void AddValue(float value, const Color& color);
    void SetDataSeries(const DataModel::DataSeries& data, const std::vector<Color>& pointColors,
        DataModel::XLayoutMode xMode = DataModel::XLayoutMode::Ordinal);
    void SetSeries(const Series& series);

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

protected:
    void LayoutComponents() override;
    void DrawChart(ChartRenderer& renderer) override;
    void PrepareAxisTextLayout(ChartRenderer& renderer) override;

private:
    void BuildExplicitXAxisLayout();
    void BuildLayout();
    void BuildPointLayout();
    void DrawPoints(ChartRenderer& renderer);
    void DrawRegressionResidualBand(ChartRenderer& renderer);
    void DrawRegression(ChartRenderer& renderer);
    void DrawRegressionInfo(ChartRenderer& renderer);
    void DrawResidualLines(ChartRenderer& renderer);
    float GetPointAnimationProgress(const Animation::RenderState& state, size_t index) const;

    Series series;
    bool markerVisible = true;
    MarkerShape markerShape = MarkerShape::Circle;
    float markerSize = 4.0f;
    Color markerColor = Colors::White;
    ReferenceLine meanLine;
    LinearRegressionResult regression;
    RegressionLineStyle regressionStyle;
    ResidualSpreadResult regressionResidualSpread;
    double regressionResidualMultiplier = 2.0;
    RegressionResidualBandStyle regressionResidualBandStyle;
    std::vector<bool> regressionOutlierFlags;
    Color regressionOutlierColor = Colors::Red;
    std::vector<ResidualSegment> residualSegments;
    ResidualLineStyle residualLineStyle;
    std::vector<bool> outlierFlags;
    ScatterOutlierStyle outlierStyle;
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

    std::shared_ptr<Grid> grid;
    std::shared_ptr<Axis> xAxis;
    std::shared_ptr<Axis> yAxis;
};

