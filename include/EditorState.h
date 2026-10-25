#pragma once

#include "BarPresentation.h"
#include "BezierCurve.h"
#include "ColorRule.h"
#include "DataTransform.h"
#include "FunctionViewport.h"
#include "ImagePlacement.h"
#include "PiecewiseFunction.h"
#include "RelationSystem.h"
#include "Workflow/TemporalEvaluationContext.h"
#include "XDataStorage.h"

#include <cstdint>
#include <string>
#include <vector>

struct EditorDataPoint
{
    float value = 0.0f;
    std::uint32_t color = 0;
    int opacity = 100;
};

enum class ChartLegendPosition : std::uint8_t
{
    Automatic,
    Top,
    Bottom,
    Left,
    Right,
    Hidden
};

struct SeriesVisualStyle
{
    std::string stableSeriesIdentity;
    std::uint32_t strokeColor = 0;
    double strokeWidth = 2.0;
    int strokePattern = 0;
    std::uint32_t fillColor = 0;
    double fillOpacity = 45.0;
    int markerShape = 0;
    double markerSize = 5.0;
    int visible = 1;
    auto operator<=>(const SeriesVisualStyle&) const = default;
};

// One host-independent value definition shared by the current Common Plugin
// editor and future application shells. Ownership remains with each existing
// application boundary; this type does not persist, synchronize, or commit
// itself.
struct EditorState
{
    int chartType = 0;
    int backgroundImageEnabled = 0;
    std::wstring backgroundImagePath;
    BackgroundImageFitMode backgroundImageFitMode = BackgroundImageFitMode::Fit;
    double backgroundImageOpacity = 100.0, backgroundImageScale = 100.0;
    DataTransform::ValueMode valueMode = DataTransform::ValueMode::RawValue;
    int width = 600;
    int height = 400;
    std::vector<EditorDataPoint> data{
        {30.0f, 0x003769B9}, {70.0f, 0x00DB7342}, {45.0f, 0x00499A73},
        {80.0f, 0x00AA63B5}, {15.0f, 0x00CAA63E}};
    // Transient chart-native topology derived from a connected TypedDataset.
    // It is aligned with data and never becomes a second Dataset authority.
    std::vector<std::uint8_t> datasetSegmentStarts;
    XData::State xData{};
    ColorRules::ColorRuleState colorRule{};
    ColorRules::OpacityRuleState opacityRule{};
    // Preview/Composite mirror of the existing Host Background/Grid groups.
    std::uint32_t backgroundColor = 0x00FFFFFF,
        backgroundBorderColor = 0x00000000;
    double backgroundOpacity = 100.0;
    int gridVisible = 1;
    std::uint32_t gridColor = 0x00808080;
    double gridOpacity = 50.0, gridThickness = 1.0;
    double borderThickness = 1.0, borderOpacity = 100.0,
        rows = 5.0, columns = 5.0, spacing = 10.0;
    BarPresentation::BaselineMode barBaselineMode =
        BarPresentation::BaselineMode::Zero;
    double customBarBaseline = 0.0;
    BarPresentation::BarColorMode barColorMode =
        BarPresentation::BarColorMode::Series;
    std::uint32_t positiveBarColor = 0x002E8B57,
        negativeBarColor = 0x00C0392B;
    int lineStyle = 0, markerShape = 0, markerSize = 4;
    int polarStyle = 0, sliceBorder = 1, direction = 0, innerRadius = 0;
    double borderWidth = 1.0, startAngle = 0.0;
    int boxOrientation = 0, boxWhiskerMode = 1;
    double boxWidth = .45, boxFillOpacity = 70.0,
        boxBorderWidth = 1.0, boxMedianWidth = 2.0,
        boxWhiskerWidth = 1.0, boxWhiskerCapSize = .18,
        boxWhiskerMultiplier = 1.5;
    std::uint32_t boxFillColor = 0x003769B9, boxBorderColor = 0x000000,
        boxMedianColor = 0x000000, boxWhiskerColor = 0x000000;
    int heatmapRows = 1, heatmapColumns = 5;
    double heatmapCellSpacing = 0.0, heatmapValueLabelSize = 18.0,
        heatmapDefaultValue = 0.0;
    std::uint32_t heatmapLowColor = 0x002166AC,
        heatmapHighColor = 0x00B2182B,
        heatmapValueLabelColor = 0x00FFFFFF;
    int heatmapValueLabelsEnabled = 0, heatmapCategoryLabelsEnabled = 0,
        heatmapLegendEnabled = 0, heatmapLabelTiming = 0,
        heatmapRevealPattern = 0, heatmapRevealTiming = 1;
    std::vector<std::wstring> heatmapRowLabels{L"R1"};
    std::vector<std::wstring> heatmapColumnLabels{
        L"C1", L"C2", L"C3", L"C4", L"C5"};
    double distributionExtent = 4.0, distributionCurveWidth = 2.5,
        distributionBaselineWidth = 1.5, distributionMeanWidth = 1.5,
        distributionSigmaWidth = 1.0, distributionFillOpacity = 24.0,
        kdeManualBandwidth = 1.0, kdeCurveWidth = 2.5,
        kdeRegionOpacity = 20.0;
    std::uint32_t distributionCurveColor = 0x002E73DB,
        distributionBaselineColor = 0x009EA8B5,
        distributionMeanColor = 0x00F28C32,
        distributionSigmaColor = 0x008994A3,
        distributionFillColor = 0x00478FE8,
        kdeCurveColor = 0x00D1495B, kdeRegionColor = 0x00E07A8A;
    int distributionBaselineEnabled = 1, distributionMeanEnabled = 1,
        distributionSigmaEnabled = 1, distributionFillEnabled = 1,
        distributionSigmaLabels = 1, distributionPercentageLabels = 0,
        distributionPercentageMode = 0, distributionFitMode = 0,
        kdeBandwidthMode = 0, kdeRegionsEnabled = 1,
        kdeRegionSelection = 0, kdeBoundariesEnabled = 1,
        kdeLabelsEnabled = 0;
    int meanLineEnabled = 0, meanLineStyle = 0,
        aboveBelowMeanEnabled = 0, meanDifferenceAreaFillEnabled = 0;
    double meanLineWidth = 1.5, meanLineOpacity = 100.0,
        meanAreaOpacity = 30.0;
    std::uint32_t meanLineColor = 0x00D9534F,
        aboveMeanColor = 0x002E8B57, belowMeanColor = 0x00C0392B;
    int sdBandEnabled = 0, sdMode = 0, sdBoundaryLinesEnabled = 0,
        sdBoundaryLineStyle = 1;
    double sdMultiplier = 1.0, sdBandOpacity = 30.0,
        sdBoundaryLineWidth = 1.0;
    std::uint32_t sdBandColor = 0x006C8EBF,
        sdBoundaryLineColor = 0x006C8EBF;
    int regressionEnabled = 0, regressionStyle = 0,
        residualLinesEnabled = 0, residualLineStyle = 1,
        outlierDetectionMode = 0, regressionFormulaEnabled = 0,
        regressionRSquaredEnabled = 0,
        regressionResidualBandEnabled = 0,
        regressionResidualOutlierHighlightEnabled = 0;
    double regressionWidth = 1.5, regressionOpacity = 100.0,
        residualLineWidth = 1.0, residualLineOpacity = 70.0,
        outlierIqrThreshold = 1.5, outlierZThreshold = 3.0,
        outlierSize = 8.0, regressionResidualThresholdMultiplier = 2.0,
        regressionResidualBandOpacity = 20.0;
    std::uint32_t regressionColor = 0x008E44AD,
        residualLineColor = 0x007F8C8D, outlierColor = 0x00E74C3C,
        regressionResidualBandColor = 0x003498DB;
    int curveEnabled = 0, curveModel = 0, curveFitMode = 0,
        polynomialDegree = 2, movingAverageWindow = 3;
    double manualCurveCoefficients[6]{0.0, 1.0, 0.0, 0.0, 0.0, 0.0};
    std::uint32_t curveColor = 0x008E44AD;
    double curveWidth = 2.0, curveOpacity = 100.0, curveInfoSize = 13.0;
    int showCurveEquation = 0, showCurveRSquared = 0,
        showAdjustedCurveRSquared = 0, curveInfoPosition = 1;
    int functionEnabled = 0, showAsymptotes = 1;
    FunctionInputMode functionInputMode = FunctionInputMode::Expression;
    std::wstring functionExpression = L"sin(x)";
    PiecewiseFunctionDefinition piecewiseFunction;
    Mathematics::RelationSystem relationSystem;
    FunctionOutputRange functionOutputRange;
    double functionXMin = -10.0, functionXMax = 10.0;
    FunctionViewportMode functionViewportMode = FunctionViewportMode::AutoCombined;
    double functionViewportYMin = -10.0, functionViewportYMax = 10.0;
    std::uint32_t functionColor = 0x0000A6A6,
        asymptoteColor = 0x00A0A0A0;
    double functionWidth = 2.0, functionOpacity = 100.0,
        asymptoteWidth = 1.0, asymptoteOpacity = 70.0;
    int xAxisTitleEnabled = 0, yAxisTitleEnabled = 0;
    std::wstring xAxisTitleText, yAxisTitleText;
    int showXAxis = 1, showYAxis = 1,
        showXAxisTicks = 1, showYAxisTicks = 1;
    int showXAxisLabels = 1, showYAxisLabels = 1;
    int axisLabelColorMode = 0, axisTitleColorMode = 0;
    int xAxisPosition = 0, yAxisPosition = 0, axisTitlePosition = 0;
    double xAxisCustomValue = 0.0, yAxisCustomValue = 0.0;
    double axisWidth = 3.0, axisOpacity = 100.0, axisTickLength = 10.0;
    double axisLabelSize = 13.0, axisTitleSize = 15.0;
    std::uint32_t axisColor = 0x00FFFFFF,
        axisLabelColor = 0x00FFFFFF, axisTitleColor = 0x00FFFFFF;
    int xAxisStyleOverride = 0, yAxisStyleOverride = 0,
        tickStyleOverride = 0;
    std::uint32_t xAxisColor = 0x00FFFFFF, yAxisColor = 0x00FFFFFF,
        axisTickColor = 0x00FFFFFF;
    double xAxisWidth = 3.0, yAxisWidth = 3.0,
        xAxisOpacity = 100.0, yAxisOpacity = 100.0, axisTickWidth = 3.0;
    double areaFillOpacity = 45.0, areaStrokeOpacity = 100.0,
        areaStrokeWidth = 2.0;
    std::wstring chartTitle, chartSubtitle;
    double chartTitleSize = 20.0, chartSubtitleSize = 13.0,
        legendTextSize = 12.0, legendSwatchSize = 12.0,
        chartPadding = 12.0;
    std::uint32_t chartTitleColor = 0x00FFFFFF,
        chartSubtitleColor = 0x00C8C8C8;
    ChartLegendPosition legendPosition = ChartLegendPosition::Automatic;
    std::vector<SeriesVisualStyle> seriesStyles;
    int animationEnabled = 0, animationMode = 0, animationProgress = 100,
        animationEasing = 0, animationRevealMode = 0, animationGrowMode = 0;
    double animationMaskAngle = 0.0, animationStaggerFraction = 0.0;
    int animationStaggerOrder = 0;
    float animationStartValue = 0.0f, animationEndValue = 100.0f;
    Workflow::TemporalSource animationTemporalSource =
        Workflow::TemporalSource::InternalPlayback;
    double animationPreviewDuration = 3.0;
    double animationHostStart = 0.0, animationHostEnd = 100.0;
    SerializedAnimationCurve animationCurve = DefaultAnimationCurve();
};

bool ValidateEditorState(const EditorState& state, std::wstring& error);
