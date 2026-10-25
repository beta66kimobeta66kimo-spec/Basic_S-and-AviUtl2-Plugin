#include <windows.h>
#include <memory>
#include <algorithm>
#include <cmath>
#include <climits>
#include <vector>

#include "ChartRenderer.h"
#include "filter2.h"
#include "FilterItems.h"
#include "BezierCurve.h"
#include "BarChart.h"
#include "BarPresentation.h"
#include "LineChart.h"
#include "ScatterChart.h"
#include "PolarChart.h"
#include "BoxPlotChart.h"
#include "HeatmapChart.h"
#include "NormalDistributionChart.h"
#include "DistributionCurve.h"
#include "HeatmapMatrixLayout.h"
#include "ChartType.h"
#include "ReferenceLine.h"
#include "AboveBelowMean.h"
#include "Statistics.h"
#include "RegressionLine.h"
#include "RegressionResidualBand.h"
#include "RegressionPresentation.h"
#include "ResidualStatistics.h"
#include "ResidualGeometry.h"
#include "ResidualLine.h"
#include "StatisticalOutlier.h"
#include "StatisticalInterval.h"
#include "StandardDeviationBand.h"
#include "FrameProcessor.h"
#include "CurveLayer.h"
#include "FunctionRuntime.h"
#include "CurvePresentation.h"
#include "Color.h"
#include "AxisPresentationStyle.h"
#include "Workflow/TemporalEvaluationContext.h"
#include "DataPoint.h"
#include "XYDataModel.h"
#include "DataTransform.h"
#include "ColorRule.h"
#include "ObservationStyle.h"
#include "Canvas.h"
#include "RevealMode.h"
#include "Animation/AnimationRuntime.h"
#include "Pr23RuntimeAudit.h"
#include "AviUtlRenderBackend.h"
#include "ImagePlacement.h"
#include "ImageResource.h"
#include "CompositeBoundedTransport.h"
#include "CompositeFormalRenderer.h"
#include "CompositeTransportStage.h"
#include "Workflow/GeneratedVisualFormalTransport.h"
#include "Workflow/GeneratedVisualFormalRenderer.h"
#include "MathematicalAnimationFormalTransport.h"
#include "MatrixCalculationFormalTransport.h"
#include "MathematicalAnimationFormalRenderer.h"
namespace
{
constexpr uint32_t kLegacyDataPalette[] =
{
    0x003769B9, 0x00DB7342, 0x00499A73, 0x00AA63B5, 0x00CAA63E
};

Color DataPointColor(uint32_t color, int opacity = 100)
{
    Color result = Colors::FromInt(static_cast<int>(color)); result.a = (std::clamp)(opacity, 0, 100) / 100.0f; return result;
}

std::vector<DataPoint> BuildLegacyDataset()
{
    const float values[] =
    {
        static_cast<float>(FilterItems::value1.value),
        static_cast<float>(FilterItems::value2.value),
        static_cast<float>(FilterItems::value3.value),
        static_cast<float>(FilterItems::value4.value),
        static_cast<float>(FilterItems::value5.value)
    };
    const int count = (std::clamp)(static_cast<int>(FilterItems::dataCount.value), 1, 5);
    std::vector<DataPoint> result;
    result.reserve(static_cast<size_t>(count));
    for (int index = 0; index < count; ++index)
        result.push_back({ values[index], kLegacyDataPalette[index], 100 });
    return result;
}

CompositeBoundedTransport::TransportSet ReadCompositeTransportSet()
{
    CompositeBoundedTransport::TransportSet result;
#if BASIC_S_COMPOSITE_TRANSPORT_STAGE >= 0
    if (FilterItems::compositeHeader.value)
        result.header = *FilterItems::compositeHeader.value;
    for (std::size_t index = 0;
         index < CompositeBoundedTransport::kMaximumElements; ++index)
    {
        if (FilterItems::compositePlacements[index].value)
            result.placements[index] = *FilterItems::compositePlacements[index].value;
        if (FilterItems::compositeData[index].value)
            result.data[index] = *FilterItems::compositeData[index].value;
        if (FilterItems::compositeXData[index].value)
            result.xData[index] = *FilterItems::compositeXData[index].value;
        if (FilterItems::compositePresentation[index].value)
            result.presentation[index] = *FilterItems::compositePresentation[index].value;
        if (FilterItems::compositeAnimation[index].value)
            result.animation[index] = *FilterItems::compositeAnimation[index].value;
        if (FilterItems::compositeHeatmap[index].value)
            result.heatmap[index] = *FilterItems::compositeHeatmap[index].value;
    }
#endif
    return result;
}

Workflow::GeneratedVisualFormalTransport::TransportSet
ReadGeneratedVisualTransportSet()
{
    Workflow::GeneratedVisualFormalTransport::TransportSet result;
    if (FilterItems::workflowGeneratedHeader.value)
        result.header = *FilterItems::workflowGeneratedHeader.value;
    for (std::size_t index = 0; index < result.endpoints.size(); ++index)
        if (FilterItems::workflowGeneratedEndpoints[index].value)
            result.endpoints[index] =
                *FilterItems::workflowGeneratedEndpoints[index].value;
    for (std::size_t index = 0; index < result.pointChunks.size(); ++index)
        if (FilterItems::workflowGeneratedPointChunks[index].value)
            result.pointChunks[index] =
                *FilterItems::workflowGeneratedPointChunks[index].value;
    return result;
}

Mathematics::FormalTransport::TransportSet
ReadMathematicalAnimationTransportSet()
{
    Mathematics::FormalTransport::TransportSet result;
    if (FilterItems::workflowMathAnimationHeader.value)
        result.header = *FilterItems::workflowMathAnimationHeader.value;
    if (FilterItems::workflowMathAnimationMatrix.value)
        result.matrix = *FilterItems::workflowMathAnimationMatrix.value;
    if (FilterItems::workflowMatrixTransformObject.value)
        result.object = *FilterItems::workflowMatrixTransformObject.value;
    if (FilterItems::workflowMatrixExpressions.value)
        result.expressions = *FilterItems::workflowMatrixExpressions.value;
    if (FilterItems::workflowLinearTransformSemantic.value)
        result.semantic = *FilterItems::workflowLinearTransformSemantic.value;
    return result;
}

Mathematics::FormalTransport::SequenceTransportSet
ReadMatrixTransformationSequenceTransportSet()
{
    Mathematics::FormalTransport::SequenceTransportSet result;
    if (FilterItems::workflowMatrixSequenceHeader.value)
        result.header = *FilterItems::workflowMatrixSequenceHeader.value;
    for (std::size_t index = 0; index < result.chunks.size(); ++index)
        if (FilterItems::workflowMatrixSequenceChunks[index].value)
            result.chunks[index] =
                *FilterItems::workflowMatrixSequenceChunks[index].value;
    if (FilterItems::workflowMathAnimationMatrix.value)
        result.matrix = *FilterItems::workflowMathAnimationMatrix.value;
    if (FilterItems::workflowMatrixTransformObject.value)
        result.object = *FilterItems::workflowMatrixTransformObject.value;
    if (FilterItems::workflowLinearTransformSemantic.value)
        result.semantic = *FilterItems::workflowLinearTransformSemantic.value;
    for (std::size_t index = 0; index < result.expressionChunks.size(); ++index)
        if (FilterItems::workflowMatrixSequenceExpressionChunks[index].value)
            result.expressionChunks[index] =
                *FilterItems::workflowMatrixSequenceExpressionChunks[index].value;
    return result;
}

Mathematics::CalculationFormalTransport::TransportSet
ReadMatrixCalculationTransportSet()
{
    Mathematics::CalculationFormalTransport::TransportSet result;
    if (FilterItems::workflowMatrixCalculationHeader.value)
        result.header = *FilterItems::workflowMatrixCalculationHeader.value;
    for (std::size_t index = 0; index < result.chunks.size(); ++index)
        if (FilterItems::workflowMatrixCalculationChunks[index].value)
            result.chunks[index] =
                *FilterItems::workflowMatrixCalculationChunks[index].value;
    for (std::size_t index = 0;
        index < result.matrixOperandChunks.size(); ++index)
        if (FilterItems::workflowMatrixCalculationMatrixOperandChunks[index].value)
            result.matrixOperandChunks[index] =
                *FilterItems::workflowMatrixCalculationMatrixOperandChunks[index].value;
    for (std::size_t index = 0; index < result.parameterChunks.size(); ++index)
        if (FilterItems::workflowMatrixCalculationParameterChunks[index].value)
            result.parameterChunks[index] =
                *FilterItems::workflowMatrixCalculationParameterChunks[index].value;
    for (std::size_t index = 0;
        index < result.scalarOperandChunks.size(); ++index)
        if (FilterItems::workflowMatrixCalculationScalarOperandChunks[index].value)
            result.scalarOperandChunks[index] =
                *FilterItems::workflowMatrixCalculationScalarOperandChunks[index].value;
    return result;
}

}

bool FrameProcessor::Process(FILTER_PROC_VIDEO* video)
{
    frame.Reset();
    if (!LoadImage(video))
        return false;

    if (!frame.IsValid())
        return false;

    if (!Render(video))
        return false;
    if (!SaveImage(video))
        return false;
    return true;
}


bool FrameProcessor::LoadImage(FILTER_PROC_VIDEO* video)
{
    frame.width = static_cast<int>(FilterItems::outputWidth.value);
    frame.height = static_cast<int>(FilterItems::outputHeight.value);

    frame.pixels = std::make_unique<PIXEL_RGBA[]>(
        frame.width * frame.height
    );

    return true;
}


bool FrameProcessor::Render(FILTER_PROC_VIDEO* video)
{
    const auto formalTemporalContext =
        Workflow::TemporalEvaluationContext::FromHostRange(
            static_cast<double>(FilterItems::displayProgress.value),
            static_cast<double>(FilterItems::animationHostStart.value),
            static_cast<double>(FilterItems::animationHostEnd.value));
    // Invalid mapping has no temporal output, not an arbitrary endpoint.
    if (!formalTemporalContext) return false;
    const auto calculationTransport = ReadMatrixCalculationTransportSet();
    Mathematics::MatrixCalculationSequence calculationSequence;
    if (Mathematics::CalculationFormalTransport::Decode(
            calculationTransport, calculationSequence))
    {
        Mathematics::FormalTransport::Decoded decoded;
        decoded.available = true;
        decoded.configuration.mode = Mathematics::MathematicalAnimationMode::
            MatrixCalculationSequence;
        decoded.configuration.matrixCalculationSequence =
            std::move(calculationSequence);
        return Mathematics::Formal::Render(video, decoded,
            *formalTemporalContext, frame.width, frame.height);
    }
    if (calculationTransport.header.valid != 0)
    {
        AviUtlRenderBackend emptyBackend(video, frame.width, frame.height);
        return emptyBackend.IsReady();
    }
    const auto sequenceTransport =
        ReadMatrixTransformationSequenceTransportSet();
    const auto sequenceDecode =
        Mathematics::FormalTransport::DecodeSequence(sequenceTransport);
    if (sequenceDecode.available)
        return Mathematics::Formal::Render(video, sequenceDecode,
            *formalTemporalContext, frame.width, frame.height);
    if (sequenceTransport.header.valid != 0)
    {
        // A committed v3 sequence is authoritative. Malformed sequence state
        // fails closed rather than falling back to stale v2/chart state.
        AviUtlRenderBackend emptyBackend(video, frame.width, frame.height);
        return emptyBackend.IsReady();
    }
    const auto mathTransport = ReadMathematicalAnimationTransportSet();
    const auto mathematicalDecode =
        Mathematics::FormalTransport::Decode(mathTransport);
    if (mathematicalDecode.available)
        return Mathematics::Formal::Render(video, mathematicalDecode,
            *formalTemporalContext, frame.width, frame.height);
    if (mathTransport.header.valid != 0)
    {
        // A committed mathematical-animation authority is malformed.  It is
        // authoritative and must fail closed rather than showing stale chart
        // or generated-visual state.
        AviUtlRenderBackend emptyBackend(video, frame.width, frame.height);
        return emptyBackend.IsReady();
    }
    const auto generatedDecode =
        Workflow::GeneratedVisualFormalTransport::Decode(
            ReadGeneratedVisualTransportSet());
    if (generatedDecode.IsAvailable())
        return Workflow::GeneratedVisualFormal::Render(video,
            generatedDecode, *formalTemporalContext, frame.width, frame.height);
    if (generatedDecode.error != Workflow::GeneratedVisualFormalTransport::
            ValidationError::Unavailable)
    {
        AviUtlRenderBackend emptyBackend(video, frame.width, frame.height);
        return emptyBackend.IsReady();
    }
#if BASIC_S_COMPOSITE_TRANSPORT_STAGE >= 0
    const auto compositeDecode = CompositeBoundedTransport::Decode(
        ReadCompositeTransportSet());
    if (compositeDecode.IsAvailable())
    {
        return CompositeFormal::Render(video, compositeDecode.snapshot,
            frame.width, frame.height,
            static_cast<float>(formalTemporalContext
                ? formalTemporalContext->normalizedProgress : 1.0));
    }
    if (compositeDecode.error !=
        CompositeBoundedTransport::ValidationError::Unavailable)
    {
        // A committed but malformed Composite is authoritative and must fail
        // closed. Never fall back to unrelated Host-global chart fields.
        AviUtlRenderBackend emptyBackend(video, frame.width, frame.height);
        return emptyBackend.IsReady();
    }
#endif

    std::unique_ptr<AviUtlRenderBackend> backend =
        std::make_unique<AviUtlRenderBackend>(
        video, frame.width, frame.height);
    AviUtlRenderBackend& renderBackend = *backend;
    if (!renderBackend.IsReady())
    {
        return false;
    }

    ChartRenderer renderer(&renderBackend);
    Canvas canvas;

    ChartType chartType = ChartType::Bar;
    (void)TryGetSupportedChartType(FilterItems::chartType.value, chartType);

    // Read the host path only when the feature is enabled. A newly-created
    // object therefore cannot enter path, filesystem, cache, WIC, placement,
    // or backend image work through the default-disabled state.
    const bool backgroundImageEnabled = FilterItems::backgroundImageEnabled.value;
    const int backgroundImageMode = FilterItems::backgroundImageFitMode.value;
    const double backgroundImageOpacity = FilterItems::backgroundImageOpacity.value;
    const double backgroundImageScale = FilterItems::backgroundImageScale.value;
    std::wstring backgroundImagePath;
    if (backgroundImageEnabled && FilterItems::backgroundImagePath.value != nullptr)
        backgroundImagePath = FilterItems::backgroundImagePath.value;

    constexpr float outerMargin = 32.0f;
    const float chartWidth = (std::max)(
        1.0f,
        static_cast<float>(frame.width) - outerMargin * 2.0f
    );
    const float chartHeight = (std::max)(
        1.0f,
        static_cast<float>(frame.height) - outerMargin * 2.0f
    );

    const auto& storedDataset = *FilterItems::dynamicData.value;
    const bool hasDynamicDataset = (storedDataset.version == 1 || storedDataset.version == 2 || storedDataset.version == 3) &&
        storedDataset.count >= 1 && storedDataset.count <= 100;

    std::vector<DataPoint> runtimeData;
    ColorRules::ColorRuleState colorRule;
    if (hasDynamicDataset)
    {
        runtimeData.reserve(storedDataset.count);
        if (storedDataset.version == 1)
        {
            const auto& legacy = reinterpret_cast<const FilterItems::SerializedDataset100V1&>(storedDataset);
            for (uint32_t index = 0; index < legacy.count; ++index) runtimeData.push_back({ legacy.points[index].value, legacy.points[index].color, 100 });
        }
        else
        {
            colorRule.mode = static_cast<ColorRules::ColorMode>(storedDataset.colorMode);
            colorRule.unifiedColor = storedDataset.unifiedColor; colorRule.palette = storedDataset.palette;
            colorRule.gradientStartColor = storedDataset.gradientStartColor; colorRule.gradientEndColor = storedDataset.gradientEndColor;
            for (uint32_t index = 0; index < storedDataset.count; ++index) runtimeData.push_back({ storedDataset.points[index].value, storedDataset.version == 3 ? ColorRules::UnpackColor(storedDataset.points[index].color) : storedDataset.points[index].color, storedDataset.version == 3 ? ColorRules::UnpackOpacity(storedDataset.points[index].color) : 100 });
        }
    }
    else
    {
        runtimeData = BuildLegacyDataset();
    }
    ColorRules::OpacityRuleState opacityRule;
    if (storedDataset.version == 3) opacityRule = { static_cast<ColorRules::OpacityMode>(storedDataset.opacityMode), static_cast<int>(storedDataset.unifiedOpacity), static_cast<int>(storedDataset.indexStartOpacity), static_cast<int>(storedDataset.indexEndOpacity), static_cast<int>(storedDataset.valueMinOpacity), static_cast<int>(storedDataset.valueMaxOpacity), static_cast<int>(storedDataset.centerOpacity), static_cast<int>(storedDataset.edgeOpacity) };
    const std::vector<DataPoint> rawRuntimeData = runtimeData;
    const bool usesXYRuntime = chartType == ChartType::Line || chartType == ChartType::Scatter;
    std::optional<DataModel::DataSeries> rawDataSeries;
    DataModel::XLayoutMode runtimeXLayoutMode = DataModel::XLayoutMode::Ordinal;
    {
        std::vector<double> yValues;
        yValues.reserve(runtimeData.size());
        for (const DataPoint& point : runtimeData) yValues.push_back(static_cast<double>(point.value));
        const auto& storedX = *FilterItems::explicitXData.value;
        const bool explicitRequested = usesXYRuntime && FilterItems::dataXMode.value == static_cast<int>(XData::Mode::Explicit);
        const bool validExplicitStorage = XData::IsValidStorage(storedX) && storedX.count == yValues.size();
        if (explicitRequested && validExplicitStorage)
        {
            rawDataSeries = DataModel::BuildXYDataSeries(
                std::span<const double>(storedX.values, storedX.count), yValues);
            if (rawDataSeries) runtimeXLayoutMode = DataModel::XLayoutMode::Numeric;
        }
        // Invalid/mismatched Explicit X never changes Host state and never
        // aborts rendering; it deterministically falls back to legacy ordinal.
        if (!rawDataSeries) rawDataSeries = DataModel::BuildOrdinalDataSeries(yValues);
    }
    const DataTransform::DataTransformResult transformed = rawDataSeries
        ? DataTransform::BuildDisplayDataSeries(*rawDataSeries,
            DataTransform::ValueModeFromHostValue(FilterItems::valueMode.value),
            static_cast<int>(chartType))
        : DataTransform::DataTransformResult{};
    std::optional<DataModel::DataSeries> runtimeDataSeries = transformed.valid
        ? std::optional<DataModel::DataSeries>(transformed.series) : std::nullopt;
    std::vector<std::uint8_t> runtimeSegmentStarts;
    if (runtimeDataSeries)
    {
        const auto& storedTopology = *FilterItems::chartSegmentTopology.value;
        const bool validTopology = ChartSegmentTopology::IsValid(storedTopology) &&
            storedTopology.count == rawRuntimeData.size();
        runtimeSegmentStarts.assign(runtimeDataSeries->points.size(), 0);
        if (!runtimeSegmentStarts.empty()) runtimeSegmentStarts[0] = 1;
        if (validTopology && transformed.sourceIndices.size() ==
                runtimeSegmentStarts.size())
        {
            for (std::size_t index = 0; index < runtimeSegmentStarts.size(); ++index)
            {
                const std::size_t sourceIndex = transformed.sourceIndices[index];
                if (sourceIndex < storedTopology.count)
                    runtimeSegmentStarts[index] =
                        storedTopology.segmentStarts[sourceIndex];
            }
            if (!runtimeSegmentStarts.empty()) runtimeSegmentStarts[0] = 1;
        }
    }
    std::vector<ObservationStyle::ResolvedStyle> displayStyles;
    std::vector<Color> runtimePointColors;
    if (runtimeDataSeries)
    {
        if (!ObservationStyle::BuildDisplayStyles(colorRule, opacityRule,
                rawRuntimeData, runtimeDataSeries->points.size(),
                transformed.sourceIndices, displayStyles))
        {
            runtimeDataSeries.reset();
        }
        else
        {
            runtimePointColors.reserve(displayStyles.size());
            for (const ObservationStyle::ResolvedStyle& style : displayStyles)
                runtimePointColors.push_back(
                    DataPointColor(style.color, style.opacity));
        }
    }
    std::vector<float> statisticsValues = runtimeDataSeries
        ? DataModel::ProjectYValuesToFloat(*runtimeDataSeries) : std::vector<float>{};
    const StatisticsSummary statistics = CalculateStatisticsSummary(statisticsValues);
    std::vector<double> runtimeX;
    if (runtimeDataSeries) { runtimeX.reserve(runtimeDataSeries->points.size()); for (const auto& point : runtimeDataSeries->points) runtimeX.push_back(point.x); }
    const LinearRegressionResult regression = CalculateLinearRegression(runtimeX, statisticsValues);

    CurveResult fittedCurve;
    CurveStyle fittedCurveStyle;
    CurveModelInfoOptions fittedCurveInfo;
    if (FilterItems::curveEnabled.value && runtimeDataSeries &&
        IsCurveApplicableChart(static_cast<int>(chartType)))
    {
        CurveRequest request;
        request.sampleCount = 128;
        request.fitMode = FilterItems::curveFitMode.value == 1
            ? CurveFitMode::Manual : CurveFitMode::Automatic;
        request.manualCoefficients = {
            FilterItems::manualCurveA0.value, FilterItems::manualCurveA1.value,
            FilterItems::manualCurveA2.value, FilterItems::manualCurveA3.value,
            FilterItems::manualCurveA4.value, FilterItems::manualCurveA5.value
        };
        switch (FilterItems::curveModel.value)
        {
        case 1:
            request.source = CurveSourceKind::DataFit;
            request.model = CurveModelKind::Linear;
            break;
        case 2:
            request.source = CurveSourceKind::DataFit;
            request.model = CurveModelKind::Polynomial;
            request.polynomialDegree = FilterItems::polynomialDegree.value >= 2 &&
                FilterItems::polynomialDegree.value <= 5
                ? FilterItems::polynomialDegree.value : 2;
            break;
        case 3:
            request.source = CurveSourceKind::Smoothing;
            request.model = CurveModelKind::MovingAverage;
            request.movingAverageWindow =
                FilterItems::movingAverageWindow.value >= 2.0 &&
                FilterItems::movingAverageWindow.value <= 100.0
                ? static_cast<std::size_t>(FilterItems::movingAverageWindow.value)
                : 0u;
            break;
        default:
            request.model = CurveModelKind::None;
            break;
        }
        fittedCurve = BuildCurveLayer(*runtimeDataSeries, request);
    }
    fittedCurveStyle.color = static_cast<std::uint32_t>(
        FilterItems::curveColor.value.code) & 0x00FFFFFFu;
    fittedCurveStyle.width = FilterItems::curveWidth.value;
    fittedCurveStyle.opacity = FilterItems::curveOpacity.value;
    fittedCurveInfo.showEquation = FilterItems::showCurveEquation.value;
    fittedCurveInfo.showRSquared = FilterItems::showCurveRSquared.value;
    fittedCurveInfo.showAdjustedRSquared =
        FilterItems::showAdjustedCurveRSquared.value;
    const int curveInfoPosition = FilterItems::curveInfoPosition.value >= 0 &&
        FilterItems::curveInfoPosition.value <= 3
        ? FilterItems::curveInfoPosition.value : 1;
    fittedCurveInfo.position = static_cast<CurveModelInfoPosition>(
        curveInfoPosition);
    fittedCurveInfo.fontSize = static_cast<float>(FilterItems::curveInfoSize.value);

    FunctionRuntimeRequest functionRequest;
    functionRequest.enabled = FilterItems::functionPlottingEnabled.value &&
        (chartType == ChartType::Line || chartType == ChartType::Scatter);
    functionRequest.inputMode = FilterItems::functionInputMode.value == 1 ?
        FunctionInputMode::Piecewise : FilterItems::functionInputMode.value == 2 ?
        FunctionInputMode::RelationSystem : FunctionInputMode::Expression;
    functionRequest.expression = FilterItems::functionExpression.value != nullptr
        ? FilterItems::functionExpression.value : L"";
    const bool piecewiseLoaded = FilterItems::piecewiseDefinition.value != nullptr &&
        DeserializePiecewiseDefinition(FilterItems::piecewiseDefinition.value,
            functionRequest.piecewise);
    if (functionRequest.inputMode == FunctionInputMode::Piecewise && !piecewiseLoaded)
        functionRequest.inputMode = FunctionInputMode::Expression;
    if (functionRequest.inputMode == FunctionInputMode::RelationSystem)
    {
        Mathematics::RelationSystem loaded;
        if (Mathematics::DeserializeRelationSystem(
                functionRequest.expression, loaded))
            functionRequest.relationSystem = std::move(loaded);
        else functionRequest.enabled = false;
    }
    functionRequest.outputRange.enabled = FilterItems::functionOutputRangeEnabled.value;
    functionRequest.outputRange.hasMinimum = FilterItems::functionOutputHasMinimum.value;
    functionRequest.outputRange.minimum = FilterItems::functionOutputMinimum.value;
    functionRequest.outputRange.minimumInclusive =
        FilterItems::functionOutputMinimumInclusive.value;
    functionRequest.outputRange.hasMaximum = FilterItems::functionOutputHasMaximum.value;
    functionRequest.outputRange.maximum = FilterItems::functionOutputMaximum.value;
    functionRequest.outputRange.maximumInclusive =
        FilterItems::functionOutputMaximumInclusive.value;
    functionRequest.sampling.xMin = FilterItems::functionXMin.value;
    functionRequest.sampling.xMax = FilterItems::functionXMax.value;
    static thread_local FunctionRuntimeCache functionCache;
    const FunctionRuntimeResult& functionRuntime = functionCache.Resolve(functionRequest);
    FunctionLayerStyle functionStyle;
    functionStyle.color = static_cast<std::uint32_t>(FilterItems::functionColor.value.code) & 0x00FFFFFFu;
    functionStyle.width = FilterItems::functionWidth.value;
    functionStyle.opacity = FilterItems::functionOpacity.value;
    FunctionAsymptoteStyle functionAsymptoteStyle;
    functionAsymptoteStyle.enabled = FilterItems::showFunctionAsymptotes.value;
    functionAsymptoteStyle.color = static_cast<std::uint32_t>(FilterItems::functionAsymptoteColor.value.code) & 0x00FFFFFFu;
    functionAsymptoteStyle.width = FilterItems::functionAsymptoteWidth.value;
    functionAsymptoteStyle.opacity = FilterItems::functionAsymptoteOpacity.value;
    FunctionViewportSettings functionViewport;
    const int viewportMode = FilterItems::functionViewportMode.value;
    functionViewport.mode = viewportMode >= 0 && viewportMode <= 3 ?
        static_cast<FunctionViewportMode>(viewportMode) :
        FunctionViewportMode::AutoCombined;
    functionViewport.manualMinimum = FilterItems::functionViewportYMin.value;
    functionViewport.manualMaximum = FilterItems::functionViewportYMax.value;

    AxisPresentationStyle axisPresentationStyle;
    axisPresentationStyle.showXAxis = FilterItems::showXAxis.value;
    axisPresentationStyle.showYAxis = FilterItems::showYAxis.value;
    axisPresentationStyle.axisColor = static_cast<uint32_t>(FilterItems::axisColor.value.code) & 0x00FFFFFFu;
    axisPresentationStyle.axisWidth = static_cast<float>(FilterItems::axisThickness.value);
    axisPresentationStyle.axisOpacity = static_cast<float>(FilterItems::axisOpacity.value);
    axisPresentationStyle.showXTicks = FilterItems::showXAxisTicks.value;
    axisPresentationStyle.showYTicks = FilterItems::showYAxisTicks.value;
    axisPresentationStyle.tickLength = static_cast<float>(FilterItems::axisTickLength.value);
    axisPresentationStyle.showXLabels = FilterItems::showXAxisLabels.value;
    axisPresentationStyle.showYLabels = FilterItems::showYAxisLabels.value;
    axisPresentationStyle.labelSize = static_cast<float>(FilterItems::axisLabelSize.value);
    axisPresentationStyle.followAxisColorForLabels = FilterItems::axisLabelColorMode.value == 0;
    axisPresentationStyle.labelColor = static_cast<uint32_t>(FilterItems::axisLabelColor.value.code) & 0x00FFFFFFu;
    axisPresentationStyle.titleSize = static_cast<float>(FilterItems::axisTitleSize.value);
    axisPresentationStyle.followAxisColorForTitles = FilterItems::axisTitleColorMode.value == 0;
    axisPresentationStyle.titleColor = static_cast<uint32_t>(FilterItems::axisTitleColor.value.code) & 0x00FFFFFFu;
    axisPresentationStyle.xPosition = static_cast<XAxisPosition>(
        FilterItems::xAxisPosition.value);
    axisPresentationStyle.yPosition = static_cast<YAxisPosition>(
        FilterItems::yAxisPosition.value);
    axisPresentationStyle.xCustomValue = FilterItems::xAxisCustomValue.value;
    axisPresentationStyle.yCustomValue = FilterItems::yAxisCustomValue.value;
    axisPresentationStyle.titlePosition = static_cast<AxisTitlePosition>(
        FilterItems::axisTitlePosition.value);
    axisPresentationStyle = SanitizeAxisPresentationStyle(axisPresentationStyle);

    auto configureCartesianChart = [&axisPresentationStyle](auto& chart)
    {

        chart.SetGridVisible(
            FilterItems::gridVisible.value
        );

        chart.SetGridColor(
            Colors::FromInt(
                FilterItems::gridColor.value.code
            )
        );

        chart.SetGridRows(
            static_cast<int>(
                FilterItems::gridRows.value
            )
        );

        chart.SetGridColumns(
            static_cast<int>(
                FilterItems::gridColumns.value
            )
        );

        chart.SetGridThickness(
            static_cast<float>(
                FilterItems::gridThickness.value
            )
        );

        chart.SetGridOpacity(
            static_cast<int>(
                FilterItems::gridOpacity.value
            )
        );

        chart.SetAxisPresentationStyle(axisPresentationStyle);

        chart.SetAxisTitles(
            FilterItems::xAxisTitleEnabled.value,
            FilterItems::xAxisTitleText.value != nullptr
                ? FilterItems::xAxisTitleText.value : L"",
            FilterItems::yAxisTitleEnabled.value,
            FilterItems::yAxisTitleText.value != nullptr
                ? FilterItems::yAxisTitleText.value : L"");
    };

    auto configureBaseChart = [chartWidth, chartHeight, backgroundImageEnabled,
        backgroundImageMode, backgroundImageOpacity, backgroundImageScale,
        &backgroundImagePath
        ](Chart& chart)
    {
        chart.SetPosition(-chartWidth * 0.5f, -chartHeight * 0.5f);
        chart.SetSize(chartWidth, chartHeight);

        ChartBackground& background = chart.GetBackground();
        background.SetVisible(true);

        background.SetFillColor(
            Colors::FromInt(
                FilterItems::backgroundColor.value.code
            )
        );

        background.SetOpacity(
            static_cast<int>(
                FilterItems::backgroundOpacity.value
            )
        );

        background.SetBorderColor(
            Colors::FromInt(
                FilterItems::backgroundBorderColor.value.code
            )
        );

        background.SetBorderThickness(
            static_cast<float>(
                FilterItems::backgroundBorderThickness.value
            )
        );

        background.SetBorderOpacity(
            static_cast<int>(
                FilterItems::backgroundBorderOpacity.value
            )
        );

        chart.SetBackgroundImage(backgroundImageEnabled, backgroundImagePath,
            backgroundImageMode >= 0 && backgroundImageMode <= 3 ?
                static_cast<BackgroundImageFitMode>(backgroundImageMode) :
                BackgroundImageFitMode::Fit,
            backgroundImageOpacity, backgroundImageScale);

    };

    auto configureChart = [&configureBaseChart](auto& chart)
    {
        chart.SetSeriesWidth(
            static_cast<float>(FilterItems::barWidth.value));
        configureBaseChart(chart);
    };

    const auto addDisplayRuntimeValues = [&runtimeDataSeries, &runtimePointColors](auto& chart)
    {
        if (!runtimeDataSeries ||
            runtimePointColors.size() != runtimeDataSeries->points.size()) return;
        for (size_t index = 0; index < runtimeDataSeries->points.size(); ++index)
            chart.AddValue(static_cast<float>(runtimeDataSeries->points[index].y),
                runtimePointColors[index]);
    };

    std::unique_ptr<Chart> chart;

    ReferenceLine meanLine;
    meanLine.enabled = FilterItems::meanLineEnabled.value;
    meanLine.source = ReferenceLineSource::Mean;
    meanLine.orientation = ReferenceLineOrientation::Horizontal;
    meanLine.color = Colors::FromInt(FilterItems::meanLineColor.value.code);
    meanLine.width = static_cast<float>(FilterItems::meanLineWidth.value);
    meanLine.opacity = static_cast<float>(FilterItems::meanLineOpacity.value) / 100.0f;
    meanLine.color.a = meanLine.opacity;
    meanLine.style = ReferenceLineStyleFromFilterValue(FilterItems::meanLineStyle.value);
    meanLine.value = static_cast<float>(statistics.mean);

    AboveBelowMeanStyle aboveBelowMeanStyle;
    aboveBelowMeanStyle.enabled = FilterItems::aboveBelowMeanEnabled.value &&
        colorRule.mode == ColorRules::ColorMode::Unified && statistics.count != 0 && std::isfinite(statistics.mean);
    aboveBelowMeanStyle.mean = meanLine.value;
    aboveBelowMeanStyle.aboveColor = Colors::FromInt(FilterItems::aboveMeanColor.value.code);
    aboveBelowMeanStyle.belowColor = Colors::FromInt(FilterItems::belowMeanColor.value.code);

    MeanDifferenceAreaStyle meanDifferenceAreaStyle;
    meanDifferenceAreaStyle.enabled = ShouldEnableMeanDifferenceAreaFill(
        FilterItems::meanDifferenceAreaFillEnabled.value,
        FilterItems::aboveBelowMeanEnabled.value,
        colorRule.mode,
        statistics.count != 0 && std::isfinite(statistics.mean));
    meanDifferenceAreaStyle.opacity = static_cast<float>(FilterItems::meanAreaOpacity.value) / 100.0f;

    // Gate A formal semantics are explicitly Sample SD.  The finite-only
    // statistics result is isolated from legacy mean/regression calculations.
    const StandardDeviationResult standardDeviationStatistics = CalculateStandardDeviation(
        statisticsValues, StandardDeviationModeFromValue(FilterItems::standardDeviationMode.value),
        FilterItems::standardDeviationMultiplier.value);
    const StatisticalInterval standardDeviationInterval =
        BuildGlobalStandardDeviationInterval(standardDeviationStatistics);
    StandardDeviationBandStyle standardDeviationBandStyle;
    standardDeviationBandStyle.enabled = ShouldEnableStandardDeviationBand(
        FilterItems::standardDeviationBandEnabled.value,
        standardDeviationStatistics.valid,
        standardDeviationInterval.valid);
    standardDeviationBandStyle.fillColor = Colors::FromInt(FilterItems::standardDeviationBandColor.value.code);
    standardDeviationBandStyle.opacity = NormalizeStandardDeviationBandOpacity(
        FilterItems::standardDeviationBandOpacity.value);
    standardDeviationBandStyle.boundaryLinesEnabled = FilterItems::standardDeviationBoundaryLinesEnabled.value;
    standardDeviationBandStyle.boundaryColor = Colors::FromInt(FilterItems::standardDeviationBoundaryLineColor.value.code);
    standardDeviationBandStyle.boundaryWidth = static_cast<float>(FilterItems::standardDeviationBoundaryLineWidth.value);
    standardDeviationBandStyle.boundaryStyle = ReferenceLineStyleFromFilterValue(
        FilterItems::standardDeviationBoundaryLineStyle.value);

    RegressionLineStyle regressionStyle;
    regressionStyle.enabled = FilterItems::regressionEnabled.value;
    regressionStyle.color = Colors::FromInt(FilterItems::regressionColor.value.code);
    regressionStyle.opacity = static_cast<float>(FilterItems::regressionOpacity.value) / 100.0f;
    regressionStyle.color.a = regressionStyle.opacity;
    regressionStyle.width = static_cast<float>(FilterItems::regressionWidth.value);
    regressionStyle.style = ReferenceLineStyleFromFilterValue(FilterItems::regressionStyle.value);
    regressionStyle.showEquation = FilterItems::showRegressionEquation.value;
    regressionStyle.showRSquared = FilterItems::showRegressionRSquared.value;

    ResidualLineStyle residualLineStyle;
    residualLineStyle.enabled = ShouldEnableResidualLines(
        FilterItems::regressionEnabled.value,
        FilterItems::residualLinesEnabled.value,
        regression.valid);
    residualLineStyle.color = Colors::FromInt(FilterItems::residualLineColor.value.code);
    residualLineStyle.width = static_cast<float>(FilterItems::residualLineWidth.value);
    residualLineStyle.opacity = NormalizeResidualLineOpacity(FilterItems::residualLineOpacity.value);
    residualLineStyle.style = ReferenceLineStyleFromFilterValue(FilterItems::residualLineStyle.value);
    const std::vector<ResidualSegment> residualSegments = residualLineStyle.enabled
        ? BuildResidualSegments(runtimeX, statisticsValues, regression)
        : std::vector<ResidualSegment>{};

    const OutlierDetectionMode outlierMode = OutlierDetectionModeFromFilterValue(FilterItems::outlierDetectionMode.value);
    const std::vector<bool> outlierFlags = DetectOutliers(statisticsValues, outlierMode,
        static_cast<float>(FilterItems::outlierIqrThreshold.value), static_cast<float>(FilterItems::outlierZThreshold.value));
    ScatterOutlierStyle outlierStyle;
    outlierStyle.color = Colors::FromInt(FilterItems::outlierColor.value.code);
    outlierStyle.size = static_cast<float>(FilterItems::outlierSize.value);
    outlierStyle.overrideColor = colorRule.mode == ColorRules::ColorMode::Unified;

    const double regressionResidualMultiplier =
        FilterItems::regressionResidualThresholdMultiplier.value;
    const size_t regressionDisplayCount = runtimeDataSeries ?
        runtimeDataSeries->points.size() : 0;
    const RegressionPresentationState regressionPresentation =
        BuildRegressionPresentationState(regression,
            regressionResidualMultiplier, regressionDisplayCount);
    const ResidualSpreadResult& regressionResidualSpread =
        regressionPresentation.residualSpread;
    RegressionResidualBandStyle regressionResidualBandStyle;
    regressionResidualBandStyle.enabled = FilterItems::regressionEnabled.value &&
        FilterItems::regressionResidualBandEnabled.value &&
        regressionResidualSpread.valid;
    regressionResidualBandStyle.color = Colors::FromInt(
        FilterItems::regressionResidualBandColor.value.code);
    regressionResidualBandStyle.opacity = static_cast<float>(
        FilterItems::regressionResidualBandOpacity.value) / 100.0f;

    std::vector<bool> regressionOutlierFlags(regressionDisplayCount, false);
    if (FilterItems::regressionEnabled.value &&
        FilterItems::regressionResidualOutlierHighlightEnabled.value)
    {
        regressionOutlierFlags = regressionPresentation.outlierFlags;
    }

    switch (chartType)
    {
    case ChartType::Bar:
    {
        auto barChart = std::make_unique<BarChart>();
        configureChart(*barChart);
        const auto barColorMode = BarPresentation::BarColorModeFromHostValue(
            FilterItems::barColorMode.value);
        if (runtimeDataSeries)
        {
            const auto baseline = BarPresentation::BuildBarBaseline(
                *runtimeDataSeries,
                BarPresentation::BaselineModeFromHostValue(
                    FilterItems::barBaselineMode.value),
                FilterItems::customBarBaseline.value);
            std::vector<BarPresentation::ResolvedBarStyle> sourceStyles;
            sourceStyles.reserve(displayStyles.size());
            for (const auto& style : displayStyles)
                sourceStyles.push_back({style.color, style.opacity});
            const auto resolvedStyles = BarPresentation::BuildResolvedBarStyles(
                *runtimeDataSeries, baseline, barColorMode, sourceStyles,
                static_cast<uint32_t>(FilterItems::positiveBarColor.value.code),
                static_cast<uint32_t>(FilterItems::negativeBarColor.value.code));
            if (baseline.valid &&
                baseline.baselineValues.size() == runtimeDataSeries->points.size() &&
                resolvedStyles.size() == displayStyles.size())
            {
                for (size_t index = 0; index < runtimeDataSeries->points.size(); ++index)
                {
                    const auto& style = resolvedStyles[index];
                    barChart->AddValue(
                        static_cast<float>(runtimeDataSeries->points[index].y),
                        DataPointColor(style.color, style.opacity));
                }
                barChart->SetBaselineValues(baseline.baselineValues);
            }
        }
        configureCartesianChart(*barChart);

        barChart->SetSeriesColor(
            Colors::FromInt(
                FilterItems::barColor.value.code
            )
        );

        barChart->SetBarSpacing(
            static_cast<float>(
                FilterItems::barSpacing.value
            )
        );

        

        barChart->SetRevealMode(
            static_cast<RevealMode>(
                FilterItems::revealMode.value
            )
        );
        barChart->SetMeanLine(meanLine);
        // The explicit Bar presentation mode owns RGB when selected. Existing
        // Above/Below Mean coloring remains unchanged in Series mode.
        if (barColorMode != BarPresentation::BarColorMode::Series)
            aboveBelowMeanStyle.enabled = false;
        barChart->SetAboveBelowMeanStyle(aboveBelowMeanStyle);

        chart = std::move(barChart);
        break;
    }

    case ChartType::Line:
    {
        auto lineChart = std::make_unique<LineChart>();
        configureChart(*lineChart);
        if (runtimeDataSeries)
        {
            lineChart->SetDataSeries(*runtimeDataSeries, runtimePointColors,
                runtimeXLayoutMode);
            lineChart->SetSegmentStarts(runtimeSegmentStarts);
        }
        configureCartesianChart(*lineChart);

        lineChart->SetSeriesColor(
            Colors::FromInt(
                FilterItems::barColor.value.code
            )
        );

        lineChart->SetLineStyle(
            static_cast<LineStyle>(FilterItems::lineStyle.value)
        );
        lineChart->SetMarkerVisible(FilterItems::markerVisible.value);
        lineChart->SetMarkerShape(
            static_cast<MarkerShape>(FilterItems::markerShape.value)
        );
        lineChart->SetMarkerSize(
            static_cast<float>(FilterItems::markerSize.value)
        );
        lineChart->SetMarkerColor(
            Colors::FromInt(FilterItems::markerColor.value.code)
        );
        lineChart->SetMeanLine(meanLine);
        lineChart->SetFunctionViewport(functionViewport);
        lineChart->SetAboveBelowMeanStyle(aboveBelowMeanStyle);
        lineChart->SetMeanDifferenceAreaStyle(meanDifferenceAreaStyle);
        lineChart->SetStandardDeviationBand(standardDeviationInterval, standardDeviationBandStyle);
        lineChart->SetCurveOverlay(fittedCurve, fittedCurveStyle, fittedCurveInfo);
        if (functionRuntime.status == FunctionRuntimeStatus::Ready)
            lineChart->SetFunctionOverlay(functionRuntime.sample.geometry,
                functionStyle, functionAsymptoteStyle,
                functionRequest.inputMode == FunctionInputMode::Expression ?
                    functionRequest.expression :
                    functionRequest.inputMode == FunctionInputMode::Piecewise ?
                        SerializePiecewiseDefinition(functionRequest.piecewise) :
                        Mathematics::SerializeRelationSystem(functionRequest.relationSystem),
                functionRequest.sampling.xMin, functionRequest.sampling.xMax);

        chart = std::move(lineChart);
        break;
    }
    case ChartType::Scatter:
    {
        auto scatterChart = std::make_unique<ScatterChart>();
        configureChart(*scatterChart);
        if (runtimeDataSeries) scatterChart->SetDataSeries(*runtimeDataSeries, runtimePointColors, runtimeXLayoutMode);
        configureCartesianChart(*scatterChart);
        scatterChart->SetSeriesColor(
            Colors::FromInt(
                FilterItems::barColor.value.code
            )
        );
        scatterChart->SetMarkerVisible(FilterItems::markerVisible.value);
        scatterChart->SetMarkerShape(
            static_cast<MarkerShape>(FilterItems::markerShape.value)
        );
        scatterChart->SetMarkerSize(
            static_cast<float>(FilterItems::markerSize.value)
        );
        scatterChart->SetMarkerColor(
            Colors::FromInt(FilterItems::markerColor.value.code)
        );
        scatterChart->SetMeanLine(meanLine);
        scatterChart->SetFunctionViewport(functionViewport);
        scatterChart->SetRegression(regression, regressionStyle);
        scatterChart->SetRegressionResidualBand(regressionResidualSpread,
            regressionResidualMultiplier, regressionResidualBandStyle);
        scatterChart->SetRegressionOutlierHighlighting(regressionOutlierFlags,
            Colors::FromInt(FilterItems::outlierColor.value.code));
        scatterChart->SetResidualLines(residualSegments, residualLineStyle);
        scatterChart->SetOutlierHighlighting(outlierFlags, outlierStyle);
        scatterChart->SetCurveOverlay(fittedCurve, fittedCurveStyle, fittedCurveInfo);
        if (functionRuntime.status == FunctionRuntimeStatus::Ready)
            scatterChart->SetFunctionOverlay(functionRuntime.sample.geometry,
                functionStyle, functionAsymptoteStyle,
                functionRequest.inputMode == FunctionInputMode::Expression ?
                    functionRequest.expression :
                    functionRequest.inputMode == FunctionInputMode::Piecewise ?
                        SerializePiecewiseDefinition(functionRequest.piecewise) :
                        Mathematics::SerializeRelationSystem(functionRequest.relationSystem),
                functionRequest.sampling.xMin, functionRequest.sampling.xMax);

        chart = std::move(scatterChart);
        break;
    }
    case ChartType::Polar:
    {
        auto polarChart = std::make_unique<PolarChart>();
        configureChart(*polarChart);
        addDisplayRuntimeValues(*polarChart);

        polarChart->SetSeriesColor(
            Colors::FromInt(
                FilterItems::barColor.value.code
            )
        );
        polarChart->SetStyle(static_cast<PolarStyle>(FilterItems::polarStyle.value));
        polarChart->SetSliceBorderEnabled(
            FilterItems::polarBorderEnabled.value
        );
        polarChart->SetSliceBorderColor(
            Colors::FromInt(
                FilterItems::polarBorderColor.value.code
            )
        );
        polarChart->SetSliceBorderWidth(
            static_cast<float>(
                FilterItems::polarBorderWidth.value
            )
        );
        polarChart->SetStartAngleDegrees(
            static_cast<float>(FilterItems::polarStartAngle.value)
        );
        polarChart->SetDirection(
            static_cast<PolarDirection>(FilterItems::polarDirection.value)
        );
        polarChart->SetInnerRadiusRatio(
            static_cast<float>(FilterItems::polarInnerRadius.value) / 100.0f
        );
        chart = std::move(polarChart);
        break;
    }
    case ChartType::BoxPlot:
    {
        auto boxChart = std::make_unique<BoxPlotChart>();
        boxChart->SetPosition(-chartWidth * .5f, -chartHeight * .5f);
        boxChart->SetSize(chartWidth, chartHeight);
        boxChart->SetBackgroundVisible(true);
        boxChart->SetBackgroundColor(Colors::FromInt(FilterItems::backgroundColor.value.code));
        boxChart->SetBackgroundOpacity(static_cast<int>(FilterItems::backgroundOpacity.value));
        boxChart->SetBackgroundBorderColor(Colors::FromInt(FilterItems::backgroundBorderColor.value.code));
        boxChart->SetBackgroundBorderThickness(static_cast<float>(FilterItems::backgroundBorderThickness.value));
        boxChart->SetBackgroundBorderOpacity(static_cast<int>(FilterItems::backgroundBorderOpacity.value));
        boxChart->SetBackgroundImage(backgroundImageEnabled, backgroundImagePath,
            backgroundImageMode >= 0 && backgroundImageMode <= 3 ?
                static_cast<BackgroundImageFitMode>(backgroundImageMode) :
                BackgroundImageFitMode::Fit,
            backgroundImageOpacity, backgroundImageScale);
        std::vector<float> values; values.reserve(runtimeData.size()); for (const auto& point : runtimeData) values.push_back(point.value);
        boxChart->SetValues(values);
        boxChart->SetWhiskerMode(static_cast<BoxWhiskerMode>(FilterItems::boxWhiskerMode.value));
        boxChart->SetHorizontal(FilterItems::boxOrientation.value == 1);
        boxChart->SetBoxWidth(static_cast<float>(FilterItems::boxWidth.value));
        boxChart->SetStyle(Colors::FromInt(FilterItems::boxFillColor.value.code), static_cast<int>(FilterItems::boxFillOpacity.value), Colors::FromInt(FilterItems::boxBorderColor.value.code), static_cast<float>(FilterItems::boxBorderWidth.value), Colors::FromInt(FilterItems::boxMedianColor.value.code), static_cast<float>(FilterItems::boxMedianWidth.value), Colors::FromInt(FilterItems::boxWhiskerColor.value.code), static_cast<float>(FilterItems::boxWhiskerWidth.value), static_cast<float>(FilterItems::boxWhiskerCapSize.value));
        chart = std::move(boxChart);
        break;
    }
    case ChartType::Heatmap:
    {
        auto heatmapChart = std::make_unique<HeatmapChart>();
        configureBaseChart(*heatmapChart);
        const std::size_t rows = static_cast<std::size_t>((std::clamp)(
            static_cast<int>(FilterItems::heatmapRows.value), 1, 100));
        const std::size_t columns = static_cast<std::size_t>((std::clamp)(
            static_cast<int>(FilterItems::heatmapColumns.value), 1, 100));
        std::vector<double> matrixValues;
        matrixValues.reserve(runtimeData.size());
        for (const DataPoint& point : runtimeData)
        {
            matrixValues.push_back(static_cast<double>(point.value));
        }
        const HeatmapMatrixMaterialization materialized =
            MaterializeHeatmapMatrixByColumns(matrixValues, columns,
                FilterItems::heatmapDefaultValue.value);
        heatmapChart->SetMatrix(materialized.valid ?
            materialized.matrix : MatrixData{});
        const std::size_t presentationRows = materialized.valid ?
            materialized.rows : rows;
        const std::size_t presentationColumns = materialized.valid ?
            materialized.columns : columns;
        heatmapChart->SetGradientColors(
            Colors::FromInt(FilterItems::heatmapLowColor.value.code),
            Colors::FromInt(FilterItems::heatmapHighColor.value.code));
        heatmapChart->SetCellSpacing(FilterItems::heatmapCellSpacing.value);
        HeatmapLabels heatmapLabels;
        heatmapLabels.rowLabels = ParseHeatmapCategoryLabels(
            FilterItems::heatmapRowLabels.value != nullptr
                ? FilterItems::heatmapRowLabels.value : L"", presentationRows, L'R');
        heatmapLabels.columnLabels = ParseHeatmapCategoryLabels(
            FilterItems::heatmapColumnLabels.value != nullptr
                ? FilterItems::heatmapColumnLabels.value : L"", presentationColumns, L'C');
        heatmapChart->SetLabels(std::move(heatmapLabels));
        heatmapChart->SetPresentation(
            FilterItems::heatmapValueLabelsEnabled.value,
            static_cast<std::uint32_t>(
                FilterItems::heatmapValueLabelColor.value.code),
            static_cast<float>(FilterItems::heatmapValueLabelSize.value),
            FilterItems::heatmapCategoryLabelsEnabled.value,
            FilterItems::heatmapLegendEnabled.value,
            static_cast<HeatmapLabelTiming>(
                FilterItems::heatmapLabelTiming.value));
        heatmapChart->SetReveal(
            static_cast<HeatmapRevealPattern>((std::clamp)(
                FilterItems::heatmapRevealPattern.value, 0, 2)),
            static_cast<HeatmapRevealTiming>((std::clamp)(
                FilterItems::heatmapRevealTiming.value, 0, 1)));
        chart = std::move(heatmapChart);
        break;
    }
    case ChartType::NormalDistribution:
    {
        auto distributionChart = std::make_unique<NormalDistributionChart>();
        configureBaseChart(*distributionChart);
        const DistributionFitModels distributionModels = BuildDistributionFitModels(
            statisticsValues,
            StandardDeviationModeFromValue(FilterItems::standardDeviationMode.value),
            FilterItems::kdeBandwidthMode.value == 1
                ? KernelDensityBandwidthMode::Explicit
                : KernelDensityBandwidthMode::AutomaticSilverman,
            FilterItems::kdeManualBandwidth.value,
            FilterItems::distributionExtent.value);
        distributionChart->SetParameters(distributionModels.normalParameters);
        distributionChart->SetKernelDensityEstimate(distributionModels.kdeEstimate);
        distributionChart->SetDistributionDisplayMode(
            static_cast<DistributionDisplayMode>((std::clamp)(
                FilterItems::distributionFitMode.value, 0, 2)));
        NormalDistributionStyle distributionStyle;
        distributionStyle.extent = FilterItems::distributionExtent.value;
        distributionStyle.curveColor = FilterItems::distributionCurveColor.value.code;
        distributionStyle.curveWidth = static_cast<float>(FilterItems::distributionCurveWidth.value);
        distributionStyle.baselineEnabled = FilterItems::distributionBaselineEnabled.value;
        distributionStyle.baselineColor = FilterItems::distributionBaselineColor.value.code;
        distributionStyle.baselineWidth = static_cast<float>(FilterItems::distributionBaselineWidth.value);
        distributionStyle.meanLineEnabled = FilterItems::distributionMeanLineEnabled.value;
        distributionStyle.meanLineColor = FilterItems::distributionMeanLineColor.value.code;
        distributionStyle.meanLineWidth = static_cast<float>(FilterItems::distributionMeanLineWidth.value);
        distributionStyle.sigmaBoundariesEnabled = FilterItems::distributionSigmaBoundariesEnabled.value;
        distributionStyle.sigmaBoundaryColor = FilterItems::distributionSigmaBoundaryColor.value.code;
        distributionStyle.sigmaBoundaryWidth = static_cast<float>(FilterItems::distributionSigmaBoundaryWidth.value);
        distributionStyle.intervalFillEnabled = FilterItems::distributionIntervalFillEnabled.value;
        distributionStyle.intervalColor = FilterItems::distributionIntervalColor.value.code;
        distributionStyle.intervalOpacity = static_cast<float>(FilterItems::distributionIntervalOpacity.value);
        distributionStyle.sigmaLabelsEnabled = FilterItems::distributionSigmaLabelsEnabled.value;
        distributionStyle.percentageLabelsEnabled = FilterItems::distributionPercentageLabelsEnabled.value;
        distributionStyle.percentageDisplay = static_cast<DistributionPercentageDisplayMode>(
            (std::clamp)(FilterItems::distributionPercentageDisplay.value, 0, 1));
        distributionChart->SetStyle(distributionStyle);
        KdeDistributionStyle kdeStyle;
        kdeStyle.curveColor = FilterItems::kdeCurveColor.value.code;
        kdeStyle.curveWidth = static_cast<float>(FilterItems::kdeCurveWidth.value);
        kdeStyle.quantileRegionsEnabled = FilterItems::kdeQuantileRegionsEnabled.value;
        kdeStyle.quantileRegion = static_cast<KdeQuantileRegionSelection>(
            (std::clamp)(FilterItems::kdeQuantileRegion.value, 0, 1));
        kdeStyle.quantileBoundariesEnabled =
            FilterItems::kdeQuantileBoundariesEnabled.value;
        kdeStyle.quantileLabelsEnabled = FilterItems::kdeQuantileLabelsEnabled.value;
        kdeStyle.regionColor = FilterItems::kdeRegionColor.value.code;
        kdeStyle.regionOpacity = static_cast<float>(FilterItems::kdeRegionOpacity.value);
        distributionChart->SetKdeStyle(kdeStyle);
        chart = std::move(distributionChart);
        break;
    }
    }
    // =========================
    // Canvas
    // =========================

    canvas.Add(chart.get());

    Animation::RuntimeSettings animationSettings;
    animationSettings.enabled = FilterItems::animationEnabled.value &&
        formalTemporalContext.has_value();
    animationSettings.mode = static_cast<int>(FilterItems::animationRevealMode.value);
    animationSettings.easing = static_cast<int>(FilterItems::animationEasing.value);
    animationSettings.revealMode = static_cast<int>(FilterItems::animationDataRevealMode.value);
    animationSettings.polarChart = chartType == ChartType::Polar;
    // Distribution shares Line's center-expand eligibility, but not its
    // animated polyline implementation.  The distribution visibility helper
    // consumes the resulting RenderState directly.
    animationSettings.lineChart = chartType == ChartType::Line ||
        chartType == ChartType::NormalDistribution;
    animationSettings.rawProgress = static_cast<float>(formalTemporalContext
        ? formalTemporalContext->normalizedProgress : 1.0);
    animationSettings.startValue = static_cast<float>(FilterItems::animationStartValue.value);
    animationSettings.endValue = static_cast<float>(FilterItems::animationEndValue.value);
    animationSettings.curve = FilterItems::animationCurveData.value;
    const Animation::RenderState renderState = Animation::BuildRenderState(animationSettings);

    {
        static int lastMean = INT_MIN, lastAbove = INT_MIN, lastBelow = INT_MIN, lastProgress = INT_MIN, lastMode = INT_MIN;
        const int progress = static_cast<int>(FilterItems::displayProgress.value);
        const int mode = static_cast<int>(FilterItems::animationRevealMode.value);
        if (lastMean != FilterItems::meanLineColor.value.code || lastAbove != FilterItems::aboveMeanColor.value.code ||
            lastBelow != FilterItems::belowMeanColor.value.code || lastProgress != progress || lastMode != mode)
        {
            wchar_t audit[320]{};
            swprintf_s(audit, L"PR23_FRAME colors mean=#%06X above=#%06X below=#%06X progress=%d mode=%d stateProgress=%.4f style=%d", 
                FilterItems::meanLineColor.value.code & 0x00FFFFFF, FilterItems::aboveMeanColor.value.code & 0x00FFFFFF,
                FilterItems::belowMeanColor.value.code & 0x00FFFFFF, progress, mode, renderState.progress, static_cast<int>(renderState.style));
            WritePr23RuntimeAudit(audit);
            lastMean = FilterItems::meanLineColor.value.code;
            lastAbove = FilterItems::aboveMeanColor.value.code;
            lastBelow = FilterItems::belowMeanColor.value.code;
            lastProgress = progress;
            lastMode = mode;
        }
    }

    renderer.SetRenderState(renderState);

    video->set_default_anchor(
    frame.width,
    frame.height);
    
    canvas.Draw(renderer);

#if defined(BASIC_S_TEXT_RENDERER_SMOKE)
    TextStyle smokeStyle;
    smokeStyle.fontSize = 22.0f;
    smokeStyle.color = 0x0000CCFF;
    smokeStyle.horizontalAlignment = TextHorizontalAlignment::Center;
    smokeStyle.verticalAlignment = TextVerticalAlignment::Middle;
    renderBackend.DrawFormalText({
        L"Shared TextRenderer \u6E2C\u8A66 \u03BC \u00B1 \u03C3",
        {0.0f, 0.0f}, smokeStyle});
#endif
    
    
    return true;
}
bool FrameProcessor::SaveImage(FILTER_PROC_VIDEO* video)
{
    // TODO(v0.60)
    // 撠蔣?神??AviUtl2

    return true;
}














