#include "EditorState.h"

#include "AxisPresentationStyle.h"
#include "AxisTextLayout.h"
#include "ChartType.h"
#include "CurveLayer.h"
#include "CurvePresentation.h"
#include "FunctionRuntime.h"
#include "HeatmapMatrixLayout.h"
#include "MathematicalRelation.h"
#include "NormalDistributionPresentation.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <set>
#include <vector>

namespace
{
constexpr int kMinimumWidth = 200;
constexpr int kMaximumWidth = 3840;
constexpr int kMinimumHeight = 200;
constexpr int kMaximumHeight = 2160;

bool Fail(std::wstring& error, const wchar_t* message)
{
    error = message;
    return false;
}

bool ValidFlag(int value) noexcept
{
    return value == 0 || value == 1;
}

HeatmapMatrixMaterialization MaterializeEditorHeatmap(
    const EditorState& state)
{
    std::vector<double> source;
    source.reserve(state.data.size());
    for (const EditorDataPoint& point : state.data)
        source.push_back(point.value);
    return MaterializeHeatmapMatrixByColumns(source,
        state.heatmapColumns > 0
            ? static_cast<std::size_t>(state.heatmapColumns) : 0,
        state.heatmapDefaultValue);
}
}

bool ValidateEditorState(const EditorState& state, std::wstring& error)
{
    if (!IsSupportedChartTypeValue(state.chartType))
        return Fail(error, L"Invalid Type");
    if (static_cast<int>(state.valueMode) < 0 ||
        static_cast<int>(state.valueMode) > 3)
        return Fail(error, L"Invalid Value Mode");
    if (state.width < kMinimumWidth || state.width > kMaximumWidth)
        return Fail(error, L"Invalid Width");
    if (state.height < kMinimumHeight || state.height > kMaximumHeight)
        return Fail(error, L"Invalid Height");
    if (state.data.empty() || state.data.size() > 100)
        return Fail(error, L"Invalid Dynamic Data count");
    for (const EditorDataPoint& point : state.data)
        if (!std::isfinite(point.value) || point.color > 0x00FFFFFF ||
            point.opacity < 0 || point.opacity > 100)
            return Fail(error, L"Invalid Dynamic Data point");
    if (!XData::ValidateActiveValues(state.xData, state.data.size()))
        return Fail(error, L"Invalid X Data");
    if (static_cast<std::uint32_t>(state.colorRule.mode) >
            static_cast<std::uint32_t>(ColorRules::ColorMode::GradientByValue) ||
        state.colorRule.palette > 3 ||
        state.colorRule.unifiedColor > 0x00FFFFFF ||
        state.colorRule.gradientStartColor > 0x00FFFFFF ||
        state.colorRule.gradientEndColor > 0x00FFFFFF)
        return Fail(error, L"Invalid color rule");
    const auto validOpacity = [](int value)
        { return value >= 0 && value <= 100; };
    if (static_cast<std::uint32_t>(state.opacityRule.mode) >
            static_cast<std::uint32_t>(ColorRules::OpacityMode::EdgeEmphasis) ||
        !validOpacity(state.opacityRule.unifiedOpacity) ||
        !validOpacity(state.opacityRule.indexStartOpacity) ||
        !validOpacity(state.opacityRule.indexEndOpacity) ||
        !validOpacity(state.opacityRule.valueMinOpacity) ||
        !validOpacity(state.opacityRule.valueMaxOpacity) ||
        !validOpacity(state.opacityRule.centerOpacity) ||
        !validOpacity(state.opacityRule.edgeOpacity))
        return Fail(error, L"Invalid opacity rule");
    if (state.rows < 0 || state.rows > 20 || state.columns < 1 ||
        state.columns > 20 || state.spacing < 0 || state.spacing > 50)
        return Fail(error, L"Invalid grid or spacing");
    if (BarPresentation::BaselineModeToHostValue(state.barBaselineMode) < 0 ||
        BarPresentation::BaselineModeToHostValue(state.barBaselineMode) > 3 ||
        !std::isfinite(state.customBarBaseline) ||
        state.customBarBaseline < -1000000.0 ||
        state.customBarBaseline > 1000000.0 ||
        BarPresentation::BarColorModeToHostValue(state.barColorMode) < 0 ||
        BarPresentation::BarColorModeToHostValue(state.barColorMode) > 2 ||
        state.positiveBarColor > 0x00FFFFFF ||
        state.negativeBarColor > 0x00FFFFFF)
        return Fail(error, L"Invalid bar presentation");
    if (state.lineStyle < 0 || state.lineStyle > 3 ||
        state.markerShape < 0 || state.markerShape > 4 ||
        state.markerSize < 1 || state.markerSize > 20)
        return Fail(error, L"Invalid line or marker setting");
    if (state.polarStyle < 0 || state.polarStyle > 1 ||
        state.sliceBorder < 0 || state.sliceBorder > 1 ||
        state.borderWidth < .5 || state.borderWidth > 10.0 ||
        state.startAngle < -360 || state.startAngle > 360 ||
        state.direction < 0 || state.direction > 1 ||
        state.innerRadius < 0 || state.innerRadius > 95)
        return Fail(error, L"Invalid polar setting");
    if (state.boxOrientation < 0 || state.boxOrientation > 1 ||
        state.boxWhiskerMode < 0 || state.boxWhiskerMode > 1 ||
        state.boxWidth < .1 || state.boxWidth > .9 ||
        state.boxFillOpacity < 0 || state.boxFillOpacity > 100 ||
        state.boxBorderWidth < .5 || state.boxBorderWidth > 10 ||
        state.boxMedianWidth < .5 || state.boxMedianWidth > 10 ||
        state.boxWhiskerWidth < .5 || state.boxWhiskerWidth > 10 ||
        state.boxWhiskerCapSize < .05 || state.boxWhiskerCapSize > .5 ||
        state.boxFillColor > 0x00FFFFFF ||
        state.boxBorderColor > 0x00FFFFFF ||
        state.boxMedianColor > 0x00FFFFFF ||
        state.boxWhiskerColor > 0x00FFFFFF)
        return Fail(error, L"Invalid box plot setting");
    if (state.heatmapRows < 1 || state.heatmapRows > 100 ||
        state.heatmapColumns < 1 || state.heatmapColumns > 100 ||
        state.heatmapRows * state.heatmapColumns > 100 ||
        !std::isfinite(state.heatmapCellSpacing) ||
        state.heatmapCellSpacing < 0 || state.heatmapCellSpacing > 50 ||
        !std::isfinite(state.heatmapValueLabelSize) ||
        state.heatmapValueLabelSize < 6 || state.heatmapValueLabelSize > 72 ||
        !std::isfinite(state.heatmapDefaultValue) ||
        state.heatmapDefaultValue < -1000000 ||
        state.heatmapDefaultValue > 1000000 ||
        state.heatmapLowColor > 0x00FFFFFF ||
        state.heatmapHighColor > 0x00FFFFFF ||
        state.heatmapValueLabelColor > 0x00FFFFFF ||
        !ValidFlag(state.heatmapValueLabelsEnabled) ||
        !ValidFlag(state.heatmapCategoryLabelsEnabled) ||
        !ValidFlag(state.heatmapLegendEnabled) ||
        state.heatmapLabelTiming < 0 || state.heatmapLabelTiming > 1 ||
        state.heatmapRevealPattern < 0 || state.heatmapRevealPattern > 2 ||
        state.heatmapRevealTiming < 0 || state.heatmapRevealTiming > 1)
        return Fail(error, L"Invalid Heatmap setting");
    if (state.chartType == 5 && !MaterializeEditorHeatmap(state).valid)
        return Fail(error, L"Heatmap matrix capacity exceeds 100 cells");

    if (!ValidFlag(state.meanLineEnabled) || state.meanLineStyle < 0 ||
        state.meanLineStyle > 2 || state.meanLineWidth < .5 ||
        state.meanLineWidth > 10 || state.meanLineOpacity < 0 ||
        state.meanLineOpacity > 100 || !ValidFlag(state.aboveBelowMeanEnabled) ||
        !ValidFlag(state.meanDifferenceAreaFillEnabled) ||
        state.meanAreaOpacity < 0 || state.meanAreaOpacity > 100 ||
        state.meanLineColor > 0x00FFFFFF ||
        state.aboveMeanColor > 0x00FFFFFF ||
        state.belowMeanColor > 0x00FFFFFF ||
        !ValidFlag(state.sdBandEnabled) || state.sdMode < 0 || state.sdMode > 1 ||
        !std::isfinite(state.sdMultiplier) || state.sdMultiplier < 0 ||
        state.sdMultiplier > 10 || state.sdBandColor > 0x00FFFFFF ||
        state.sdBandOpacity < 0 || state.sdBandOpacity > 100 ||
        !ValidFlag(state.sdBoundaryLinesEnabled) ||
        state.sdBoundaryLineColor > 0x00FFFFFF ||
        state.sdBoundaryLineWidth < .5 || state.sdBoundaryLineWidth > 10 ||
        state.sdBoundaryLineStyle < 0 || state.sdBoundaryLineStyle > 2 ||
        !ValidFlag(state.regressionEnabled) || state.regressionStyle < 0 ||
        state.regressionStyle > 2 || state.regressionWidth < .5 ||
        state.regressionWidth > 10 || state.regressionOpacity < 0 ||
        state.regressionOpacity > 100 || !ValidFlag(state.residualLinesEnabled) ||
        state.residualLineStyle < 0 || state.residualLineStyle > 2 ||
        state.residualLineWidth < .5 || state.residualLineWidth > 10 ||
        state.residualLineOpacity < 0 || state.residualLineOpacity > 100 ||
        state.residualLineColor > 0x00FFFFFF ||
        state.outlierDetectionMode < 0 || state.outlierDetectionMode > 2 ||
        state.outlierIqrThreshold < .1 || state.outlierIqrThreshold > 10 ||
        state.outlierZThreshold < .1 || state.outlierZThreshold > 10 ||
        state.outlierSize < 1 || state.outlierSize > 30 ||
        state.regressionColor > 0x00FFFFFF || state.outlierColor > 0x00FFFFFF)
        return Fail(error, L"Invalid statistical styling");
    if (!ValidFlag(state.regressionFormulaEnabled) ||
        !ValidFlag(state.regressionRSquaredEnabled) ||
        !ValidFlag(state.regressionResidualBandEnabled) ||
        !ValidFlag(state.regressionResidualOutlierHighlightEnabled) ||
        !std::isfinite(state.regressionResidualThresholdMultiplier) ||
        state.regressionResidualThresholdMultiplier < 0.0 ||
        state.regressionResidualThresholdMultiplier > 10.0 ||
        state.regressionResidualBandOpacity < 0.0 ||
        state.regressionResidualBandOpacity > 100.0 ||
        state.regressionResidualBandColor > 0x00FFFFFF)
        return Fail(error, L"Invalid regression presentation");

    const CurveStyle curveStyle{
        state.curveColor, state.curveWidth, state.curveOpacity};
    CurveModelInfoOptions curveInfo;
    curveInfo.showEquation = state.showCurveEquation != 0;
    curveInfo.showRSquared = state.showCurveRSquared != 0;
    curveInfo.showAdjustedRSquared = state.showAdjustedCurveRSquared != 0;
    curveInfo.position = static_cast<CurveModelInfoPosition>(
        state.curveInfoPosition);
    curveInfo.fontSize = static_cast<float>(state.curveInfoSize);
    if (!ValidFlag(state.curveEnabled) || state.curveModel < 0 ||
        state.curveModel > 3 || state.curveFitMode < 0 ||
        state.curveFitMode > 1 || state.polynomialDegree < 2 ||
        state.polynomialDegree > 5 || state.movingAverageWindow < 2 ||
        state.movingAverageWindow > 100 || !IsValidCurveStyle(curveStyle) ||
        !ValidFlag(state.showCurveEquation) ||
        !ValidFlag(state.showCurveRSquared) ||
        !ValidFlag(state.showAdjustedCurveRSquared) ||
        !IsValidCurveModelInfoOptions(curveInfo) ||
        !std::all_of(std::begin(state.manualCurveCoefficients),
            std::end(state.manualCurveCoefficients), [](double value)
            { return std::isfinite(value) && value >= -1.0e9 && value <= 1.0e9; }))
        return Fail(error, L"Invalid curve fitting setting");

    const FunctionLayerStyle functionStyle{
        state.functionColor, state.functionWidth, state.functionOpacity};
    const FunctionAsymptoteStyle asymptoteStyle{state.showAsymptotes != 0,
        state.asymptoteColor, state.asymptoteWidth, state.asymptoteOpacity};
    if (!ValidFlag(state.functionEnabled) ||
        (state.functionInputMode == FunctionInputMode::Expression &&
            state.functionExpression.size() > 512) ||
        !std::isfinite(state.functionXMin) ||
        !std::isfinite(state.functionXMax) ||
        !(state.functionXMin < state.functionXMax) ||
        !IsValidFunctionLayerStyle(functionStyle) ||
        !ValidFlag(state.showAsymptotes) ||
        !IsValidFunctionAsymptoteStyle(asymptoteStyle) ||
        !IsValidFunctionViewportSettings({state.functionViewportMode,
            state.functionViewportYMin, state.functionViewportYMax}))
        return Fail(error, L"Invalid function plotting setting");
    if (state.functionEnabled)
    {
        if (state.functionInputMode == FunctionInputMode::Expression)
        {
            if (!Mathematics::ParseMathematicalRelation(
                    state.functionExpression).valid)
                return Fail(error, L"Invalid Function Expression");
            if (!IsValidFunctionOutputRange(state.functionOutputRange))
                return Fail(error, L"Invalid Function Output Range");
        }
        else if (state.functionInputMode == FunctionInputMode::Piecewise)
        {
            if (!ValidatePiecewiseDefinition(state.piecewiseFunction,
                    state.functionOutputRange).valid)
                return Fail(error, L"Invalid Piecewise Function");
        }
        else
        {
            const auto solved = Mathematics::SolveRelationSystem(
                state.relationSystem, state.functionXMin, state.functionXMax);
            if (state.relationSystem.relations.size() < 2 ||
                state.relationSystem.relations.size() > 8 ||
                Mathematics::SerializeRelationSystem(
                    state.relationSystem).empty() ||
                solved.kind == Mathematics::RelationSystemResultKind::Unsupported ||
                solved.kind == Mathematics::RelationSystemResultKind::Indeterminate)
                return Fail(error, L"Invalid Relation System");
        }
    }

    if (state.borderThickness < 0 || state.borderThickness > 10 ||
        state.borderOpacity < 0 || state.borderOpacity > 100 ||
        !std::isfinite(state.backgroundOpacity) ||
        state.backgroundOpacity < 0 || state.backgroundOpacity > 100 ||
        !ValidFlag(state.gridVisible) || !std::isfinite(state.gridOpacity) ||
        state.gridOpacity < 0 || state.gridOpacity > 100 ||
        !std::isfinite(state.gridThickness) || state.gridThickness < 0 ||
        state.gridThickness > 10)
        return Fail(error, L"Invalid background/grid presentation");
    if (!ValidFlag(state.xAxisTitleEnabled) ||
        !ValidFlag(state.yAxisTitleEnabled) ||
        !IsValidAxisTitleText(state.xAxisTitleText) ||
        !IsValidAxisTitleText(state.yAxisTitleText))
        return Fail(error, L"Invalid axis title");
    AxisPresentationStyle axisStyle;
    axisStyle.showXAxis = state.showXAxis != 0;
    axisStyle.showYAxis = state.showYAxis != 0;
    axisStyle.axisColor = state.axisColor;
    axisStyle.axisWidth = static_cast<float>(state.axisWidth);
    axisStyle.axisOpacity = static_cast<float>(state.axisOpacity);
    axisStyle.useXAxisOverride = state.xAxisStyleOverride != 0;
    axisStyle.useYAxisOverride = state.yAxisStyleOverride != 0;
    axisStyle.useTickOverride = state.tickStyleOverride != 0;
    axisStyle.xAxisColor = state.xAxisColor;
    axisStyle.yAxisColor = state.yAxisColor;
    axisStyle.tickColor = state.axisTickColor;
    axisStyle.xAxisWidth = static_cast<float>(state.xAxisWidth);
    axisStyle.yAxisWidth = static_cast<float>(state.yAxisWidth);
    axisStyle.xAxisOpacity = static_cast<float>(state.xAxisOpacity);
    axisStyle.yAxisOpacity = static_cast<float>(state.yAxisOpacity);
    axisStyle.tickWidth = static_cast<float>(state.axisTickWidth);
    axisStyle.showXTicks = state.showXAxisTicks != 0;
    axisStyle.showYTicks = state.showYAxisTicks != 0;
    axisStyle.tickLength = static_cast<float>(state.axisTickLength);
    axisStyle.showXLabels = state.showXAxisLabels != 0;
    axisStyle.showYLabels = state.showYAxisLabels != 0;
    axisStyle.labelSize = static_cast<float>(state.axisLabelSize);
    axisStyle.followAxisColorForLabels = state.axisLabelColorMode == 0;
    axisStyle.labelColor = state.axisLabelColor;
    axisStyle.titleSize = static_cast<float>(state.axisTitleSize);
    axisStyle.followAxisColorForTitles = state.axisTitleColorMode == 0;
    axisStyle.titleColor = state.axisTitleColor;
    axisStyle.xPosition = static_cast<XAxisPosition>(state.xAxisPosition);
    axisStyle.yPosition = static_cast<YAxisPosition>(state.yAxisPosition);
    axisStyle.xCustomValue = state.xAxisCustomValue;
    axisStyle.yCustomValue = state.yAxisCustomValue;
    axisStyle.titlePosition = static_cast<AxisTitlePosition>(
        state.axisTitlePosition);
    if (!ValidFlag(state.showXAxis) || !ValidFlag(state.showYAxis) ||
        !ValidFlag(state.showXAxisTicks) || !ValidFlag(state.showYAxisTicks) ||
        !ValidFlag(state.showXAxisLabels) ||
        !ValidFlag(state.showYAxisLabels) ||
        !ValidFlag(state.axisLabelColorMode) ||
        !ValidFlag(state.axisTitleColorMode) ||
        !ValidFlag(state.xAxisStyleOverride) ||
        !ValidFlag(state.yAxisStyleOverride) ||
        !ValidFlag(state.tickStyleOverride) ||
        !std::isfinite(state.areaFillOpacity) || state.areaFillOpacity < 0.0 ||
        state.areaFillOpacity > 100.0 ||
        !std::isfinite(state.areaStrokeOpacity) || state.areaStrokeOpacity < 0.0 ||
        state.areaStrokeOpacity > 100.0 ||
        !std::isfinite(state.areaStrokeWidth) || state.areaStrokeWidth < 0.0 ||
        state.areaStrokeWidth > 10.0 ||
        !IsValidAxisPresentationStyle(axisStyle))
        return Fail(error, L"Invalid axis presentation");
    if(!std::isfinite(state.boxWhiskerMultiplier)||
        state.boxWhiskerMultiplier<0.0||state.boxWhiskerMultiplier>20.0)
        return Fail(error,L"Box Plot whisker multiplier is invalid");
    if(state.chartTitle.size()>256||state.chartSubtitle.size()>512||
        !std::isfinite(state.chartTitleSize)||state.chartTitleSize<8.0||
        state.chartTitleSize>96.0||!std::isfinite(state.chartSubtitleSize)||
        state.chartSubtitleSize<8.0||state.chartSubtitleSize>72.0||
        !std::isfinite(state.legendTextSize)||state.legendTextSize<8.0||
        state.legendTextSize>72.0||!std::isfinite(state.legendSwatchSize)||
        state.legendSwatchSize<4.0||state.legendSwatchSize>48.0||
        !std::isfinite(state.chartPadding)||state.chartPadding<0.0||
        state.chartPadding>100.0||state.chartTitleColor>0x00FFFFFFu||
        state.chartSubtitleColor>0x00FFFFFFu||
        static_cast<int>(state.legendPosition)<0||
        static_cast<int>(state.legendPosition)>5||state.seriesStyles.size()>256)
        return Fail(error,L"Invalid chart presentation");
    std::set<std::string> seriesIdentities;
    for(const auto& style:state.seriesStyles)
        if(style.stableSeriesIdentity.empty()||
            !seriesIdentities.insert(style.stableSeriesIdentity).second||
            style.strokeColor>0x00FFFFFFu||style.fillColor>0x00FFFFFFu||
            !std::isfinite(style.strokeWidth)||style.strokeWidth<0.0||
            style.strokeWidth>100.0||style.strokePattern<0||
            style.strokePattern>3||!std::isfinite(style.fillOpacity)||
            style.fillOpacity<0.0||style.fillOpacity>100.0||
            style.markerShape<0||style.markerShape>4||
            !std::isfinite(style.markerSize)||style.markerSize<0.0||
            style.markerSize>100.0||!ValidFlag(style.visible))
            return Fail(error,L"Invalid per-series presentation");
    if (!ValidFlag(state.backgroundImageEnabled) ||
        static_cast<int>(state.backgroundImageFitMode) < 0 ||
        static_cast<int>(state.backgroundImageFitMode) > 3 ||
        !std::isfinite(state.backgroundImageOpacity) ||
        state.backgroundImageOpacity < 0 || state.backgroundImageOpacity > 100 ||
        !std::isfinite(state.backgroundImageScale) ||
        state.backgroundImageScale < 1 || state.backgroundImageScale > 400)
        return Fail(error, L"Invalid background image setting");
    if (!IsValidDistributionExtent(state.distributionExtent) ||
        !std::isfinite(state.distributionCurveWidth) ||
        state.distributionCurveWidth < .5 || state.distributionCurveWidth > 20 ||
        !std::isfinite(state.distributionBaselineWidth) ||
        state.distributionBaselineWidth < .5 ||
        state.distributionBaselineWidth > 10 ||
        !std::isfinite(state.distributionMeanWidth) ||
        state.distributionMeanWidth < .5 || state.distributionMeanWidth > 10 ||
        !std::isfinite(state.distributionSigmaWidth) ||
        state.distributionSigmaWidth < .5 || state.distributionSigmaWidth > 10 ||
        !std::isfinite(state.distributionFillOpacity) ||
        state.distributionFillOpacity < 0 ||
        state.distributionFillOpacity > 100 ||
        !ValidFlag(state.distributionBaselineEnabled) ||
        !ValidFlag(state.distributionMeanEnabled) ||
        !ValidFlag(state.distributionSigmaEnabled) ||
        !ValidFlag(state.distributionFillEnabled) ||
        !ValidFlag(state.distributionSigmaLabels) ||
        !ValidFlag(state.distributionPercentageLabels) ||
        state.distributionPercentageMode < 0 ||
        state.distributionPercentageMode > 1 ||
        state.distributionFitMode < 0 || state.distributionFitMode > 2 ||
        state.kdeBandwidthMode < 0 || state.kdeBandwidthMode > 1 ||
        !std::isfinite(state.kdeManualBandwidth) ||
        state.kdeManualBandwidth <= 0 || state.kdeManualBandwidth > 100000 ||
        !std::isfinite(state.kdeCurveWidth) || state.kdeCurveWidth < .5 ||
        state.kdeCurveWidth > 20 || !std::isfinite(state.kdeRegionOpacity) ||
        state.kdeRegionOpacity < 0 || state.kdeRegionOpacity > 100 ||
        !ValidFlag(state.kdeRegionsEnabled) || state.kdeRegionSelection < 0 ||
        state.kdeRegionSelection > 1 ||
        !ValidFlag(state.kdeBoundariesEnabled) ||
        !ValidFlag(state.kdeLabelsEnabled))
        return Fail(error, L"Invalid normal distribution presentation");
    if (!ValidFlag(state.animationEnabled) ||
        (state.animationMode != 0 && state.animationMode != 3 &&
         state.animationMode != 4 && state.animationMode != 5 &&
         state.animationMode != 7) ||
        state.animationProgress < 0 || state.animationProgress > 100 ||
        state.animationEasing < 0 || state.animationEasing > 3 ||
        state.animationRevealMode < 0 || state.animationRevealMode > 1 ||
        state.animationGrowMode < 0 || state.animationGrowMode > 1 ||
        !std::isfinite(state.animationMaskAngle) ||
        !std::isfinite(state.animationStaggerFraction) ||
        state.animationStaggerFraction < 0.0 ||
        state.animationStaggerFraction > 0.95 ||
        state.animationStaggerOrder < 0 || state.animationStaggerOrder > 2)
        return Fail(error, L"Invalid animation setting");
    if (state.animationStartValue < 0 || state.animationStartValue > 100 ||
        state.animationEndValue < 0 || state.animationEndValue > 100 ||
        !std::isfinite(state.animationHostStart) ||
        !std::isfinite(state.animationHostEnd) ||
        state.animationHostStart < -1000000.0 ||
        state.animationHostStart > 1000000.0 ||
        state.animationHostEnd < -1000000.0 ||
        state.animationHostEnd > 1000000.0 ||
        state.animationHostStart == state.animationHostEnd ||
        !std::isfinite(state.animationPreviewDuration) ||
        state.animationPreviewDuration < .1 ||
        state.animationPreviewDuration > 3600.0 ||
        (state.animationTemporalSource != Workflow::TemporalSource::InternalPlayback &&
         state.animationTemporalSource != Workflow::TemporalSource::AviUtlHost) ||
        !IsValidAnimationCurve(state.animationCurve))
        return Fail(error, L"Invalid animation timing or curve");
    error.clear();
    return true;
}
