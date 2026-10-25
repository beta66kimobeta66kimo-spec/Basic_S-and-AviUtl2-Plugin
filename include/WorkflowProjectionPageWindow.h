#pragma once

#include "BezierCurve.h"
#include "ColorRule.h"
#include "FunctionAnalysis.h"
#include "FunctionEditorWindow.h"
#include "MathematicalRelation.h"
#include "RelationDatasetSampling.h"
#include "DatasetChartAdapter.h"
#include "ResolvedChartPresentation.h"
#include "AnalysisAnimation.h"
#include "Workflow/WorkflowEditorContext.h"
#include "Workflow/WorkflowInstanceState.h"
#include "Workflow/WorkflowProjectionPageModel.h"
#include "Workflow/WorkflowPreviewGeometry.h"
#include "Workflow/PreviewRuntime.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
enum class HostedTransitionPreviewPhase : std::size_t
{
    CandidateMapping,
    StoreCopy,
    InputResolution,
    GeometryGeneration,
    TransitionEvaluation,
    Rasterization,
    RgbaFlatten,
    DibPresentation,
    TotalPresentation,
    Count
};

struct HostedTransitionPreviewStatistics
{
    std::size_t sampleCount = 0;
    double averageMilliseconds = 0.0;
    double p95Milliseconds = 0.0;
    double maximumMilliseconds = 0.0;
};

struct HostedTransitionPreviewDiagnosticSnapshot
{
    std::array<HostedTransitionPreviewStatistics,
        static_cast<std::size_t>(HostedTransitionPreviewPhase::Count)> phases{};
    HostedTransitionPreviewStatistics timerIntervals;
    HostedTransitionPreviewStatistics invalidationIntervals;
    HostedTransitionPreviewStatistics presentationEntryIntervals;
    HostedTransitionPreviewStatistics presentationCompleteIntervals;
    HostedTransitionPreviewStatistics drawItemDurations;
    HostedTransitionPreviewStatistics progressLagPercent;
    std::uint64_t timerCallbacks = 0;
    std::uint64_t invalidationRequests = 0;
    std::uint64_t coalescedInvalidations = 0;
    std::uint64_t presentations = 0;
    std::uint64_t activePresentations = 0;
    std::uint64_t repeatedProgressPresentations = 0;
    int lastWidth = 0;
    int lastHeight = 0;
};

void ResetHostedTransitionPreviewDiagnostics() noexcept;
void RecordHostedTransitionPreviewPhase(HostedTransitionPreviewPhase phase,
    double milliseconds) noexcept;
[[nodiscard]] HostedTransitionPreviewDiagnosticSnapshot
    GetHostedTransitionPreviewDiagnostics();
#endif

enum class WorkflowStyleProperty : std::uint64_t
{
    PrimaryColor = 1ull << 0,
    BorderColor = 1ull << 1,
    BorderWidth = 1ull << 2,
    Opacity = 1ull << 3,
    ColorMode = 1ull << 4,
    Palette = 1ull << 5
};

enum class WorkflowAnimationProperty : std::uint64_t
{
    Enabled = 1ull << 0,
    Mode = 1ull << 1,
    Easing = 1ull << 2,
    RevealMode = 1ull << 3,
    GrowMode = 1ull << 4,
    StartValue = 1ull << 5,
    EndValue = 1ull << 6,
    Curve = 1ull << 7
};

constexpr std::uint64_t WorkflowPropertyBit(WorkflowStyleProperty property)
{
    return static_cast<std::uint64_t>(property);
}

constexpr std::uint64_t WorkflowPropertyBit(WorkflowAnimationProperty property)
{
    return static_cast<std::uint64_t>(property);
}

struct WorkflowProjectionPageValues
{
    std::size_t targetCount = 1;
    std::size_t candidateTargetCount = 1;
    std::vector<Workflow::NodeId> selectedTargetNodeIds;
    std::uint64_t styleMixedMask = 0;
    std::uint64_t styleDirtyMask = 0;
    std::uint64_t animationMixedMask = 0;
    std::uint64_t animationDirtyMask = 0;
    std::vector<double> dataValues;
    std::vector<double> explicitXValues;
    int xMode = 0;
    int valueMode = 0;
    int chartType = 0;
    bool datasetConnected = false;
    DataModel::DatasetChartMapping datasetChartMapping;
    std::vector<DataModel::DatasetColumn> datasetColumns;
    std::wstring datasetInspectionText;
    std::size_t datasetRowCount = 0;
    bool datasetOperationsAvailable = false;
    std::wstring datasetMappingStatus;
    std::wstring datasetPipelineStatus;
    DataModel::DatasetParallelPresentationSelection datasetPresentationView;
    struct DatasetPresentationViewOption
    {
        std::string stableIdentity;
        std::wstring displayName;
    };
    std::vector<DatasetPresentationViewOption> datasetPresentationViews;
    // Hosted Data View playback is transient presentation state. The source
    // mapping and elapsed time are supplied only to RenderPreview; neither is
    // committed to the Workflow document or persisted.
    bool datasetViewTransitionActive = false;
    DataModel::DatasetChartMapping datasetViewTransitionSourceMapping;
    double datasetViewTransitionElapsedMilliseconds = 0.0;
    int width = 600;
    int height = 400;
    int barBaselineMode = 0;
    double customBarBaseline = 0.0;
    double barSpacing = 10.0;
    int polarStyle = 0;
    int polarDirection = 0;
    double polarStartAngle = 0.0;
    int polarInnerRadius = 0;
    int boxOrientation = 0;
    int boxWhiskerMode = 1;
    double boxWidth = 0.45;
    int heatmapRows = 1;
    int heatmapColumns = 5;
    double heatmapCellSpacing = 0.0;
    double heatmapDefaultValue = 0.0;
    int distributionFitMode = 0;
    int kdeBandwidthMode = 0;
    double distributionExtent = 4.0;
    double kdeManualBandwidth = 1.0;
    std::uint32_t primaryColor = 0x003769B9;
    ColorRules::ColorMode colorMode = ColorRules::ColorMode::Custom;
    std::uint32_t palette = 0;
    std::uint32_t borderColor = 0;
    double borderWidth = 1.0;
    double opacity = 100.0;
    int lineStyle = 0;
    int markerShape = 0;
    int markerSize = 4;
    std::uint32_t axisColor = 0x00FFFFFF;
    double axisWidth = 3.0;
    double axisOpacity = 100.0;
    int showXAxis = 1;
    int showYAxis = 1;
    int showXAxisTicks = 1;
    int showYAxisTicks = 1;
    int showXAxisLabels = 1;
    int showYAxisLabels = 1;
    double axisTickLength = 10.0;
    double axisLabelSize = 13.0;
    int axisLabelColorMode = 0;
    std::uint32_t axisLabelColor = 0x00FFFFFF;
    int xAxisTitleEnabled = 0;
    std::wstring xAxisTitleText;
    int yAxisTitleEnabled = 0;
    std::wstring yAxisTitleText;
    double axisTitleSize = 15.0;
    int axisTitleColorMode = 0;
    std::uint32_t axisTitleColor = 0x00FFFFFF;
    int xAxisPosition = 0;
    int yAxisPosition = 0;
    double xAxisCustomValue = 0.0;
    double yAxisCustomValue = 0.0;
    int axisTitlePosition = 0;
    int backgroundImageEnabled = 0;
    std::wstring backgroundImagePath;
    int backgroundImageFitMode = 0;
    double backgroundImageOpacity = 100.0;
    double backgroundImageScale = 100.0;
    int barColorMode = 0;
    std::uint32_t positiveBarColor = 0x002E8B57;
    std::uint32_t negativeBarColor = 0x00C0392B;
    int polarSliceBorderEnabled = 1;
    std::uint32_t boxFillColor = 0x003769B9;
    double boxFillOpacity = 70.0;
    std::uint32_t boxBorderColor = 0;
    double boxBorderWidth = 1.0;
    std::uint32_t boxMedianColor = 0;
    double boxMedianWidth = 2.0;
    std::uint32_t boxWhiskerColor = 0;
    double boxWhiskerWidth = 1.0;
    double boxWhiskerCapSize = 0.18;
    std::uint32_t heatmapLowColor = 0x002166AC;
    std::uint32_t heatmapHighColor = 0x00B2182B;
    int heatmapValueLabelsEnabled = 0;
    std::uint32_t heatmapValueLabelColor = 0x00FFFFFF;
    double heatmapValueLabelSize = 18.0;
    int heatmapCategoryLabelsEnabled = 0;
    int heatmapLegendEnabled = 0;
    std::uint32_t distributionCurveColor = 0x002E73DB;
    double distributionCurveWidth = 2.5;
    std::uint32_t kdeCurveColor = 0x00D1495B;
    double kdeCurveWidth = 2.5;
    double kdeRegionOpacity = 20.0;
    int meanLineEnabled = 0;
    int aboveBelowMeanEnabled = 0;
    int meanDifferenceAreaFillEnabled = 0;
    double meanAreaOpacity = 30.0;
    int sdBandEnabled = 0;
    double sdMultiplier = 1.0;
    int regressionEnabled = 0;
    int residualLinesEnabled = 0;
    int outlierDetectionMode = 0;
    double outlierIqrThreshold = 1.5;
    double outlierZThreshold = 3.0;
    double outlierSize = 8.0;
    int curveEnabled = 0;
    int curveModel = 0;
    int curveFitMode = 0;
    int polynomialDegree = 2;
    int movingAverageWindow = 3;
    double manualCurveCoefficients[6]{0.0, 1.0, 0.0, 0.0, 0.0, 0.0};
    std::uint32_t curveColor = 0x008E44AD;
    double curveWidth = 2.0;
    double curveOpacity = 100.0;
    int animationEnabled = 0;
    int animationMode = 0;
    int animationEasing = 0;
    int animationRevealMode = 0;
    int animationGrowMode = 0;
    double animationStartValue = 0.0;
    double animationEndValue = 100.0;
    int previewProgress = 100;
    Workflow::TemporalEvaluationContext previewTemporalContext{1.0};
    Workflow::TemporalSource animationTemporalSource =
        Workflow::TemporalSource::InternalPlayback;
    double animationPreviewDuration = 3.0;
    double animationHostStart = 0.0;
    double animationHostEnd = 100.0;
    double observedHostProgress = 100.0;
    bool hostProgressAvailable = false;
    SerializedAnimationCurve animationCurve = DefaultAnimationCurve();
    FunctionEditorDocument functionDocument;
    // Kept as a projection/render convenience; the shared document is the
    // sole definition draft authority.
    std::wstring functionExpression = L"sin(x)";
    double functionXMin = -10.0;
    double functionXMax = 10.0;
    int functionViewportMode = 2;
    double functionViewportYMin = -10.0;
    double functionViewportYMax = 10.0;
    std::uint32_t functionColor = 0x0000A6A6;
    double functionWidth = 2.0;
    double functionOpacity = 100.0;
    int functionShowAsymptotes = 1;
    MathematicalAnalysisState functionAnalysis;
    Mathematics::RelationSamplingSpecification relationSampling;
    std::wstring relationSamplingPreview;
    std::size_t relationSamplingRowCount = 0;
    bool relationSamplingPreviewTruncated = false;
    int transitionMode = 1;
    double transitionProgress = 0.0;
    int transitionEasing = 0;
    double transitionPointStart = 0.0;
    double transitionPointEnd = 1.0;
    double transitionIntegralUpperStart = 0.0;
    double transitionIntegralUpperEnd = 1.0;
    double transitionPreviewDuration = 3.0;
    int transitionStrategySelection = static_cast<int>(
        Workflow::TransitionStrategySelection::Automatic);
    int transitionAppearanceMode = static_cast<int>(
        Workflow::TransitionAppearanceMode::Standard);
    double transitionFluidity = 50.0;
    int transitionLiquidQuality = static_cast<int>(
        Workflow::LiquidQuality::Automatic);
    double transitionSplitMergeEvent = 50.0;
    int transitionMotionProfile = static_cast<int>(
        Workflow::MotionProfile::Balanced);
    double transitionMotionStagger = 15.0;
    int mathematicalAnimationMode = static_cast<int>(
        Mathematics::MathematicalAnimationMode::None);
    int mathematicalConstructionStyle = static_cast<int>(
        Mathematics::FormulaConstructionStyle::Semantic);
    double mathematicalFormulaStepDelay = 0.05;
    int mathematicalMatrixCellOrder = static_cast<int>(
        Mathematics::MatrixCellOrder::RowMajor);
    double mathematicalMatrixCellStepDelay = 0.05;
    double mathematicalFrameElementOffset = 0.0;
    int matrixTransformationSource = static_cast<int>(
        Mathematics::MatrixTransformationSource::Custom);
    double matrixA = 1.0, matrixB = 0.0, matrixC = 0.0, matrixD = 1.0;
    std::wstring matrixExpressionA = L"1";
    std::wstring matrixExpressionB = L"0";
    std::wstring matrixExpressionC = L"0";
    std::wstring matrixExpressionD = L"1";
    double matrixRotationDegrees = 90.0;
    double matrixScaleX = 2.0, matrixScaleY = 0.5;
    int matrixShearAxis = static_cast<int>(Mathematics::MatrixShearAxis::X);
    double matrixShearFactor = 1.0;
    int matrixReflectionAxis = static_cast<int>(
        Mathematics::MatrixReflectionAxis::X);
    int matrixShowReferenceAxes = 1, matrixShowReferenceGrid = 1;
    int matrixShowBasisVectors = 1, matrixShowBasisGrid = 0;
    int matrixShowObject = 1, matrixShowSourceGhost = 1;
    int matrixShape = static_cast<int>(Mathematics::LinearTransformShape::UnitSquare);
    int matrixGridExtent = 4;
    int matrixObjectType = static_cast<int>(
        Mathematics::MatrixTransformObjectType::BuiltInShape);
    double matrixPointX = 1.0, matrixPointY = 1.0;
    double matrixVectorX = 2.0, matrixVectorY = 1.0;
    int matrixVectorOperationMode = static_cast<int>(
        Mathematics::VectorTransformationMode::MatrixTransform);
    double matrixVectorTargetX = 0.0, matrixVectorTargetY = 2.0;
    std::wstring matrixFunctionExpression = L"x";
    double matrixFunctionXMin = -4.0, matrixFunctionXMax = 4.0;
    std::wstring matrixImagePath;
    double matrixImageCenterX = 0.0, matrixImageCenterY = 0.0;
    double matrixImageWidth = 2.0, matrixImageHeight = 2.0;
    double matrixImageOpacity = 100.0;
    std::wstring matrixCurrentReadout;
    Mathematics::MatrixTransformationSequence matrixTransformationSequence;
    Mathematics::MatrixTransformationStepId matrixSelectedStepId = 0;
    Mathematics::MatrixTransformationStepId matrixActiveStepId = 0;
    std::wstring matrixSequenceSummary;
    Mathematics::MatrixCalculationSequence matrixCalculationSequence;
    Mathematics::CalculationOperationId matrixCalculationSelectedOperationId = 0;
    Mathematics::CalculationOperationId matrixCalculationActiveOperationId = 0;
    std::wstring matrixCalculationSummary;
    std::wstring transitionSourceName;
    std::wstring transitionTargetName;
    std::wstring transitionSourceDetail;
    std::wstring transitionTargetDetail;
    std::optional<Workflow::UniversalVisualTransitionPlan> transitionPlan;
    std::vector<Workflow::TransitionMode> transitionModeOptions;
    std::vector<Workflow::TransitionStrategySelection>
        transitionStrategyOptions;
    std::optional<Workflow::VisualTransitionStrategy>
        transitionResolvedStrategy;
    Workflow::PreviewRect functionPreviewPlot;
    double functionPreviewXMinimum = 0.0;
    double functionPreviewXMaximum = 0.0;
    double functionPreviewYMinimum = 0.0;
    double functionPreviewYMaximum = 0.0;
    double functionPreviewIndependentMinimum = 0.0;
    double functionPreviewIndependentMaximum = 0.0;
    Mathematics::RelationProjectionKind functionPreviewProjection =
        Mathematics::RelationProjectionKind::Unsupported;
    bool functionPreviewInteractionValid = false;
    HDC previewHdc = nullptr;
    RECT previewRect{};
    // Transient caller-owned presentation storage. It is supplied only while
    // rendering the hosted preview and is never canonical editor state.
    std::vector<std::uint32_t>* previewDibPixels = nullptr;
};

enum class WorkflowProjectionPageEvent
{
    Load,
    Apply,
    PreviewStateChanged,
    MathematicalAnimationModeChanged,
    RenderPreview,
    ImportData,
    EditDataOperations
};

using WorkflowProjectionPageCallback = bool (*)(WorkflowProjectionPageEvent,
    const Workflow::WorkflowEditorContext&, WorkflowProjectionPageValues&,
    std::wstring&, void*);

void ShowWorkflowProjectionPageHosted(HWND parent, const RECT& bounds,
    const Workflow::WorkflowEditorContext& context,
    Workflow::WorkflowInstanceStore& store, Workflow::WorkflowRuntime& runtime,
    std::wstring_view nodeName, WorkflowProjectionPageCallback callback,
    void* callbackContext);
void SetWorkflowProjectionPageHostedBounds(const RECT& bounds);
void HideWorkflowProjectionPage();
void SynchronizeWorkflowProjectionPage();
// Supplies the currently selected Basic_S Host Progress to the hosted page.
// The page performs range mapping only when its explicit source is AviUtl2;
// this function never authors or advances the Host track.
void UpdateWorkflowProjectionHostProgress(double hostProgress,
    bool available);
bool WorkflowProjectionNeedsHostProgress();
void RelocalizeWorkflowProjectionPage();
void CloseWorkflowProjectionPage();
