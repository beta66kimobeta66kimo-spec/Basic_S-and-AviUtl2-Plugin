#pragma once

#include "BezierCurve.h"
#include "FunctionAnalysis.h"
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

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

enum class WorkflowStyleProperty : std::uint64_t
{
    PrimaryColor = 1ull << 0,
    BorderColor = 1ull << 1,
    BorderWidth = 1ull << 2,
    Opacity = 1ull << 3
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
    bool functionPreviewInteractionValid = false;
    HDC previewHdc = nullptr;
    RECT previewRect{};
};

enum class WorkflowProjectionPageEvent
{
    Load,
    Apply,
    PreviewStateChanged,
    RenderPreview,
    ImportData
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
