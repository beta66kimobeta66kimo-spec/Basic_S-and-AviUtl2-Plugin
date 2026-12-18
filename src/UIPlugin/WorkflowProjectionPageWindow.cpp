#include "Workflow/WorkspaceAppearance.h"
#include "WorkflowProjectionPageWindow.h"
#include "MatrixCalculationEditorProjection.h"
#include "WorkflowProjectionControlIds.h"
#include "BarPresentation.h"

#include "ChartType.h"
#include "DataViewPresentation.h"
#include "FunctionEditorCore.h"
#include "FunctionEditorWindow.h"
#include "FunctionExpression.h"
#include "MathematicalRelation.h"
#include "MathematicalRelationAnalysis.h"
#include "MatrixEditorLayout.h"
#include "PR61HotfixDiagnostics.h"
#include "UIStrings.h"
#include "WorkflowWindow.h"
#include "Workflow/WorkflowWorkspaceUI.h"
#include "Workflow/WorkflowPreviewGeometry.h"
#include "Workflow/VisualTargetSelection.h"
#include "Workflow/WorkflowWin32Layout.h"

#include <commdlg.h>
#include <commctrl.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <iomanip>
#include <memory>
#include <map>
#include <set>
#include <sstream>

namespace
{
using namespace Workflow::ProjectionControlIds;
constexpr wchar_t kClassName[] = L"BasicS.WorkflowProjectionPage";
constexpr int kTitleId = 24001;
constexpr int kSubtitleId = 24002;
constexpr int kContextId = 24003;
constexpr int kNavigateOwnerId = 24004;
constexpr int kNavigateDataId = 24005;
constexpr int kValuesId = 24010;
constexpr int kCountId = 24011;
constexpr int kChartTypeId = 24012;
constexpr int kDatasetSourceId = 24900;
constexpr int kDatasetMappingModeId = 24901;
constexpr int kDatasetXColumnId = 24902;
constexpr int kDatasetYColumnId = 24903;
constexpr int kDatasetGroupColumnId = 24904;
constexpr int kDatasetMappingStatusId = 24905;
constexpr int kDatasetAdditionalValuesId = 24906;
constexpr int kDatasetSeriesColumnId = 24907;
constexpr int kDatasetLegendModeId = 24908;
constexpr int kDatasetLegendLabelsId = 24909;
constexpr int kDatasetPresentationModeId = 24910;
constexpr int kDatasetPresentationViewId = 24911;
constexpr int kDatasetBarLayoutId = 24912;
constexpr int kDatasetHistogramModeId = 24913;
constexpr int kDatasetHistogramBinCountId = 24914;
constexpr int kDatasetHistogramEdgesId = 24915;
constexpr int kDatasetTabTypeId = 24916;
constexpr int kDatasetViewDimensionId = 24917;
constexpr int kDatasetViewOrderingId = 24918;
constexpr int kDatasetMissingKeyId = 24919;
constexpr int kDatasetViewTransitionId = 24920;
constexpr int kDatasetViewDurationId = 24921;
constexpr int kDatasetViewEasingId = 24922;
constexpr int kDatasetTabStripId = 24923;
constexpr int kDatasetOperationsId = 24924;
constexpr int kDatasetAnalysisSourceId = 24925;
constexpr int kWidthId = 24013;
constexpr int kHeightId = 24014;
constexpr int kPrimaryColorId = 24015;
constexpr int kBorderColorId = 24016;
constexpr int kBorderWidthId = 24017;
constexpr int kOpacityId = 24018;
constexpr int kAnimationEnabledId = 24019;
constexpr int kAnimationModeId = 24020;
constexpr int kAnimationEasingId = 24021;
constexpr int kRevealModeId = 24022;
constexpr int kGrowModeId = 24023;
constexpr int kStartValueId = 24024;
constexpr int kEndValueId = 24025;
constexpr int kPreviewProgressId = 24026;
constexpr int kContextDescriptionId = 24027;
constexpr int kStatusId = 24028;
constexpr int kApplyId = 24029;
constexpr int kPreviewSurfaceId = 24030;
constexpr int kPreviewSliderId = 24031;
constexpr int kCurveEditorLabelId = 24032;
constexpr int kWorkflowCurveEditorId = 24033;
constexpr int kTargetLabelId = 24034;
constexpr int kPreviewLabelId = 24035;
constexpr int kImportDataId = 24036;
constexpr int kXModeId = 24037;
constexpr int kXValuesId = 24038;
constexpr int kValueModeId = 24039;
constexpr int kBarBaselineModeId = 24040;
constexpr int kCustomBarBaselineId = 24041;
constexpr int kBarSpacingId = 24042;
constexpr int kPolarStyleId = 24043;
constexpr int kPolarDirectionId = 24044;
constexpr int kPolarStartAngleId = 24045;
constexpr int kPolarInnerRadiusId = 24046;
constexpr int kBoxOrientationId = 24047;
constexpr int kBoxWhiskerModeId = 24048;
constexpr int kBoxWidthId = 24049;
constexpr int kHeatmapRowsId = 24050;
constexpr int kHeatmapColumnsId = 24051;
constexpr int kHeatmapSpacingId = 24052;
constexpr int kHeatmapDefaultId = 24053;
constexpr int kDistributionFitModeId = 24054;
constexpr int kKdeBandwidthModeId = 24055;
constexpr int kDistributionExtentId = 24056;
constexpr int kKdeManualBandwidthId = 24057;
constexpr int kLineStyleId = 24058;
constexpr int kMarkerShapeId = 24059;
constexpr int kMarkerSizeId = 24060;
constexpr int kAxisColorId = 24061;
constexpr int kAxisWidthId = 24062;
constexpr int kAxisOpacityId = 24063;
constexpr int kDistributionCurveColorId = 24064;
constexpr int kDistributionCurveWidthId = 24065;
constexpr int kKdeCurveColorId = 24066;
constexpr int kKdeCurveWidthId = 24067;
constexpr int kKdeRegionOpacityId = 24068;
constexpr int kMeanLineEnabledId = 24069;
constexpr int kAboveBelowMeanEnabledId = 24070;
constexpr int kMeanAreaEnabledId = 24071;
constexpr int kMeanAreaOpacityId = 24072;
constexpr int kSdBandEnabledId = 24073;
constexpr int kSdMultiplierId = 24074;
constexpr int kRegressionEnabledId = 24075;
constexpr int kResidualLinesEnabledId = 24076;
constexpr int kOutlierModeId = 24077;
constexpr int kOutlierIqrId = 24078;
constexpr int kOutlierZId = 24079;
constexpr int kOutlierSizeId = 24080;
constexpr int kShowXAxisId = 24081;
constexpr int kShowYAxisId = 24082;
constexpr int kShowXTicksId = 24083;
constexpr int kShowYTicksId = 24084;
constexpr int kShowXLabelsId = 24085;
constexpr int kShowYLabelsId = 24086;
constexpr int kAxisTickLengthId = 24087;
constexpr int kAxisLabelSizeId = 24088;
constexpr int kAxisLabelColorModeId = 24089;
constexpr int kAxisLabelColorId = 24090;
constexpr int kXAxisTitleEnabledId = 24091;
constexpr int kXAxisTitleTextId = 24092;
constexpr int kYAxisTitleEnabledId = 24093;
constexpr int kYAxisTitleTextId = 24094;
constexpr int kAxisTitleSizeId = 24095;
constexpr int kAxisTitleColorModeId = 24096;
constexpr int kAxisTitleColorId = 24097;
constexpr int kXAxisPositionId = 24500;
constexpr int kYAxisPositionId = 24501;
constexpr int kXAxisCustomValueId = 24502;
constexpr int kYAxisCustomValueId = 24503;
constexpr int kAxisTitlePositionId = 24504;
constexpr int kResetAxisLayoutId = 24505;
constexpr int kCurveEnabledId = 24510;
constexpr int kCurveModelId = 24511;
constexpr int kCurveFitModeId = 24512;
constexpr int kCurveDegreeId = 24513;
constexpr int kCurveWindowId = 24514;
constexpr int kCurveCoefficientBaseId = 24520;
constexpr int kCurveColorId = 24530;
constexpr int kCurveWidthId = 24531;
constexpr int kCurveOpacityId = 24532;
constexpr int kBackgroundImageEnabledId = 24098;
constexpr int kBackgroundImagePathId = 24099;
constexpr int kBackgroundImageFitId = 24200;
constexpr int kBackgroundImageOpacityId = 24201;
constexpr int kBackgroundImageScaleId = 24202;
constexpr int kBarColorModeId = 24203;
constexpr int kPositiveBarColorId = 24204;
constexpr int kNegativeBarColorId = 24205;
constexpr int kPolarBorderEnabledId = 24206;
constexpr int kBoxFillColorId = 24207;
constexpr int kBoxFillOpacityId = 24208;
constexpr int kBoxBorderColorId = 24209;
constexpr int kBoxBorderWidthId = 24210;
constexpr int kBoxMedianColorId = 24211;
constexpr int kBoxMedianWidthId = 24212;
constexpr int kBoxWhiskerColorId = 24213;
constexpr int kBoxWhiskerWidthId = 24214;
constexpr int kBoxWhiskerCapSizeId = 24215;
constexpr int kHeatmapLowColorId = 24216;
constexpr int kHeatmapHighColorId = 24217;
constexpr int kHeatmapValueLabelsId = 24218;
constexpr int kHeatmapValueLabelColorId = 24219;
constexpr int kHeatmapValueLabelSizeId = 24220;
constexpr int kHeatmapCategoryLabelsId = 24221;
constexpr int kHeatmapLegendId = 24222;
constexpr int kBackgroundImageBrowseId = 24223;
constexpr int kTargetSelectAllId = 24224;
constexpr int kTargetDeselectAllId = 24225;
constexpr int kFunctionXMinId = 24227;
constexpr int kFunctionXMaxId = 24228;
constexpr int kFunctionViewportModeId = 24229;
constexpr int kFunctionYMinId = 24230;
constexpr int kFunctionYMaxId = 24231;
constexpr int kFunctionColorId = 24232;
constexpr int kFunctionWidthId = 24233;
constexpr int kFunctionOpacityId = 24234;
constexpr int kFunctionAsymptotesId = 24235;
constexpr int kFunctionPointEnabledId = 24239;
constexpr int kFunctionAnalysisXId = 24240;
constexpr int kFunctionValueResultId = 24241;
constexpr int kFunctionFirstResultId = 24242;
constexpr int kFunctionSecondResultId = 24243;
constexpr int kFunctionTangentEnabledId = 24244;
constexpr int kFunctionFirstEnabledId = 24245;
constexpr int kFunctionSecondEnabledId = 24246;
constexpr int kFunctionIntegralEnabledId = 24247;
constexpr int kFunctionIntegralAId = 24248;
constexpr int kFunctionIntegralBId = 24249;
constexpr int kFunctionIntegralResultId = 24250;
constexpr int kFunctionPointSourceId = 24251;
constexpr int kFunctionPointStartId = 24252;
constexpr int kFunctionPointEndId = 24253;
constexpr int kFunctionMotionProgressId = 24254;
constexpr int kFunctionMotionSliderId = 24255;
constexpr int kFunctionMotionEasingId = 24256;
constexpr int kFunctionIntegralMotionId = 24257;
constexpr int kFunctionIntegralUpperStartId = 24258;
constexpr int kFunctionIntegralUpperEndId = 24259;
constexpr int kFunctionRelationTypeId = 24260;
constexpr int kFunctionProjectionId = 24261;
constexpr int kFunctionLeftLimitId = 24262;
constexpr int kFunctionRightLimitId = 24263;
constexpr int kFunctionContinuityId = 24264;
constexpr int kFunctionTangentResultId = 24265;
constexpr int kTransitionModeId = 24260;
constexpr int kTransitionProgressId = 24261;
constexpr int kTransitionProgressSliderId = 24262;
constexpr int kTransitionEasingId = 24263;
constexpr int kTransitionPointStartId = 24264;
constexpr int kTransitionPointEndId = 24265;
constexpr int kTransitionIntegralStartId = 24266;
constexpr int kTransitionIntegralEndId = 24267;
constexpr int kTransitionPlayId = 24268;
constexpr int kTransitionStopId = 24269;
constexpr int kTransitionDurationId = 24270;
constexpr int kAnimationTimeSourceId = 24271;
constexpr int kAnimationPlayId = 24272;
constexpr int kAnimationStopId = 24273;
constexpr int kAnimationDurationId = 24274;
constexpr int kAnimationHostStartId = 24275;
constexpr int kAnimationHostEndId = 24276;
constexpr int kTransitionSourceSummaryId = 24700;
constexpr int kTransitionTargetSummaryId = 24701;
constexpr int kTransitionMappingSummaryId = 24702;
constexpr int kTransitionMappingDetailId = 24703;
constexpr int kTransitionStrategyId = 24704;
constexpr int kTransitionAppearanceId = 24705;
constexpr int kTransitionFluidityId = 24706;
constexpr int kTransitionQualityId = 24707;
constexpr int kTransitionEventProgressId = 24708;
constexpr int kTransitionFluiditySliderId = 24709;
constexpr int kTransitionResolvedStrategyId = 24710;
constexpr int kTransitionTemporalSourceId = 24711;
constexpr int kTransitionHostRangeId = 24712;
constexpr int kTransitionHostProgressId = 24713;
constexpr int kTransitionMotionProfileId = 24714;
constexpr int kTransitionMotionStaggerId = 24715;
constexpr int kMathAnimationModeId = 24716;
constexpr int kMathConstructionStyleId = 24717;
constexpr int kMathFormulaStepDelayId = 24718;
constexpr int kMathMatrixCellOrderId = 24719;
constexpr int kMathMatrixCellStepDelayId = 24720;
constexpr int kMathFrameElementOffsetId = 24721;
constexpr int kMatrixTransformSourceId = 24722;
constexpr int kMatrixAId = 24723, kMatrixBId = 24724;
constexpr int kMatrixCId = 24725, kMatrixDId = 24726;
constexpr int kMatrixRotationId = 24727;
constexpr int kMatrixScaleXId = 24728, kMatrixScaleYId = 24729;
constexpr int kMatrixShearAxisId = 24730, kMatrixShearFactorId = 24731;
constexpr int kMatrixReflectionAxisId = 24732;
constexpr int kMatrixShowGridId = 24733, kMatrixShowSourceGridId = 24734;
constexpr int kMatrixShowAxesId = 24735, kMatrixShowBasisId = 24736;
constexpr int kMatrixShowGeometryId = 24737, kMatrixShowSourceGhostId = 24738;
constexpr int kMatrixShapeId = 24739, kMatrixGridExtentId = 24740;
constexpr int kMatrixCurrentReadoutId = 24741;
constexpr int kMatrixSequenceListId = 24742;
constexpr int kMatrixSequenceAddId = 24743;
constexpr int kMatrixSequenceDeleteId = 24744;
constexpr int kMatrixSequenceDuplicateId = 24745;
constexpr int kMatrixSequenceUpId = 24746;
constexpr int kMatrixSequenceDownId = 24747;
constexpr int kMatrixSequenceEnabledId = 24748;
constexpr int kMatrixSequenceDurationId = 24749;
constexpr int kMatrixSequenceEasingId = 24750;
constexpr int kMatrixSequenceSummaryId = 24751;
constexpr int kMatrixObjectTypeId = 24752;
constexpr int kMatrixPointXId = 24753, kMatrixPointYId = 24754;
constexpr int kMatrixVectorXId = 24755, kMatrixVectorYId = 24756;
constexpr int kMatrixFunctionExpressionId = 24757;
constexpr int kMatrixFunctionXMinId = 24758, kMatrixFunctionXMaxId = 24759;
constexpr int kMatrixImagePathId = 24760, kMatrixImageBrowseId = 24761;
constexpr int kMatrixImageCenterXId = 24762, kMatrixImageCenterYId = 24763;
constexpr int kMatrixImageWidthId = 24764, kMatrixImageHeightId = 24765;
constexpr int kMatrixImageOpacityId = 24766;
constexpr int kMatrixLeftBracketId = 24767, kMatrixRightBracketId = 24768;
constexpr int kMatrixMathPadToggleId = 24769;
constexpr int kMatrixVectorOperationId = 24770;
constexpr int kMatrixVectorTargetXId = 24771, kMatrixVectorTargetYId = 24772;
constexpr int kMatrixMathPadFirstId = 25100;
constexpr int kSeriesColorModeId = 24800;
constexpr int kSeriesPaletteId = 24801;
constexpr int kIntegralDecompositionModeId = 24830;
constexpr int kIntegralManualSplitsId = 24831;
constexpr int kIntegralParameterTrackId = 24832;
constexpr int kIntegralSegmentsId = 24833;
constexpr int kRelationSamplingStartId = 24810;
constexpr int kRelationSamplingEndId = 24811;
constexpr int kRelationSamplingModeId = 24812;
constexpr int kRelationSamplingMagnitudeId = 24813;
constexpr int kRelationSamplingEndpointId = 24814;
constexpr int kRelationSamplingPreviewId = 24815;
constexpr int kRelationSamplingSummaryId = 24816;
constexpr int kTargetSelectorBaseId = 24300;
constexpr int kNaturalFunctionSurfaceId = 24690;
constexpr int kSectionLabelBaseId = 24100;
constexpr wchar_t kSemanticToggleProperty[] = L"BasicS.WorkflowSemanticToggle";
constexpr UINT_PTR kTransitionPlaybackTimerId = 61;
constexpr UINT_PTR kAnimationPlaybackTimerId = 62;
constexpr UINT_PTR kDatasetViewPlaybackTimerId = 63;

const COLORREF& kBackgroundColor = Workflow::WorkspaceUI::Current::Background;
const COLORREF& kInputColor = Workflow::WorkspaceUI::Current::Input;
const COLORREF& kNormalTextColor = Workflow::WorkspaceUI::Current::Text;
const COLORREF& kSecondaryTextColor = Workflow::WorkspaceUI::Current::SecondaryText;
const COLORREF& kDisabledTextColor = Workflow::WorkspaceUI::Current::DisabledText;
const COLORREF& kAccentColor = Workflow::WorkspaceUI::Current::Accent;
const COLORREF& kErrorColor = Workflow::WorkspaceUI::Current::Error;

using MathExpressionTarget = MathematicalExpressionTarget;

struct HostedWindowSnapshot
{
    Workflow::ProjectionSpatialRect rect;
    bool visible = false;
};

struct PageState
{
    Workflow::WorkflowEditorContext context;
    Workflow::WorkflowInstanceStore* store = nullptr;
    Workflow::WorkflowRuntime* runtime = nullptr;
    WorkflowProjectionPageCallback callback = nullptr;
    void* callbackContext = nullptr;
    std::wstring nodeName;
    Workflow::WorkflowProjectionPageModel model;
    RECT bounds{};
    HFONT font = nullptr;
    HBRUSH background = nullptr;
    HBRUSH input = nullptr;
    std::vector<HWND> controls;
    std::vector<std::uint32_t> previewDibPixels;
    HWND functionSurface = nullptr;
    WorkflowProjectionPageValues values;
    int scrollOffset = 0;
    int datasetTabScroll = 0;
    std::chrono::steady_clock::time_point datasetViewTransitionStart{};
    std::optional<std::string> queuedDatasetTabIdentity;
    int contentHeight = 0;
    Workflow::PreviewPlaybackState transitionPlayback;
    Workflow::PreviewPlaybackState animationPlayback;
    Workflow::PreviewDirtyState previewDirty;
    ULONGLONG transitionPlaybackTick = 0;
    ULONGLONG animationPlaybackTick = 0;
    Workflow::ProjectionSpatialRect previousHostedClient{};
    bool hasPreviousHostedClient = false;
    std::map<HWND, HostedWindowSnapshot> presentedHostedWindows;
    bool populating = false;
    MathExpressionTarget activeMathExpressionTarget =
        MathExpressionTarget::None;
    bool matrixMathPadVisible = false;
    int creationSection = -1;
    int layoutSection = -1;
    std::map<int, int> controlSections;
    std::map<int, std::wstring> sectionTitles;
    Workflow::ProjectionSectionVisibility collapsedSections;
    int parameterTrackDragHandle = 0;
#if defined(_DEBUG)
    unsigned long long previewRevision = 0;
#endif
#if defined(_DEBUG)
    unsigned long long functionGeometrySession = 0;
    unsigned int functionGeometryPass = 0;
#if defined(BASIC_S_PR79_HOTFIX_C_DIAGNOSTICS)
    unsigned long long calculationDiagnosticSession = 0;
    unsigned int calculationDiagnosticPass = 0;
#endif
#endif
};

struct FunctionControlPlacement
{
    Workflow::ProjectionSpatialRect logicalRect;
    bool visible = true;
};

HWND g_window = nullptr;
std::map<Workflow::NodeId, Workflow::VisualTargetSelection>
    g_targetSelections;
using ProjectionSectionKey = std::pair<Workflow::NodeId,
    Workflow::EditorTarget>;
std::map<ProjectionSectionKey, Workflow::ProjectionSectionVisibility>
    g_collapsedProjectionSections;

#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
using T2Clock = std::chrono::steady_clock;
constexpr std::size_t kT2SampleCapacity = 512;
struct T2Samples
{
    std::array<double, kT2SampleCapacity> values{};
    std::size_t count = 0;
    std::size_t next = 0;
    void Record(double milliseconds) noexcept
    {
        if (!std::isfinite(milliseconds) || milliseconds < 0.0) return;
        values[next] = milliseconds;
        next = (next + 1) % values.size();
        count = (std::min)(count + 1, values.size());
    }
    HostedTransitionPreviewStatistics Statistics() const
    {
        HostedTransitionPreviewStatistics result;
        result.sampleCount = count;
        if (count == 0) return result;
        std::array<double, kT2SampleCapacity> sorted{};
        double total = 0.0;
        for (std::size_t index = 0; index < count; ++index)
        {
            sorted[index] = values[index];
            total += values[index];
        }
        std::sort(sorted.begin(), sorted.begin() + count);
        result.averageMilliseconds = total / static_cast<double>(count);
        const auto p95 = (count * 95 + 99) / 100;
        result.p95Milliseconds = sorted[(std::max)(std::size_t{1}, p95) - 1];
        result.maximumMilliseconds = sorted[count - 1];
        return result;
    }
};

struct T2Aggregate
{
    std::array<T2Samples,
        static_cast<std::size_t>(HostedTransitionPreviewPhase::Count)> phases{};
    T2Samples timerIntervals;
    T2Samples invalidationIntervals;
    T2Samples presentationEntryIntervals;
    T2Samples presentationCompleteIntervals;
    T2Samples drawItemDurations;
    T2Samples progressLagPercent;
    std::optional<T2Clock::time_point> lastTimer;
    std::optional<T2Clock::time_point> lastInvalidation;
    std::optional<T2Clock::time_point> lastActivePresentationEntry;
    std::optional<T2Clock::time_point> lastActivePresentationComplete;
    std::uint64_t timerCallbacks = 0;
    std::uint64_t invalidationRequests = 0;
    std::uint64_t coalescedInvalidations = 0;
    std::uint64_t presentations = 0;
    std::uint64_t activePresentations = 0;
    std::uint64_t repeatedProgressPresentations = 0;
    double requestedProgress = 0.0;
    double lastPresentedProgress = -1.0;
    int lastWidth = 0;
    int lastHeight = 0;
};
T2Aggregate g_t2Diagnostics;

void RecordT2Interval(T2Samples& samples,
    std::optional<T2Clock::time_point>& previous, T2Clock::time_point now)
{
    if (previous)
        samples.Record(std::chrono::duration<double, std::milli>(
            now - *previous).count());
    previous = now;
}

void RecordT2Timer() noexcept
{
    const auto now = T2Clock::now();
    RecordT2Interval(g_t2Diagnostics.timerIntervals,
        g_t2Diagnostics.lastTimer, now);
    ++g_t2Diagnostics.timerCallbacks;
}

void RecordT2Invalidation(HWND preview, double progress) noexcept
{
    const auto now = T2Clock::now();
    RecordT2Interval(g_t2Diagnostics.invalidationIntervals,
        g_t2Diagnostics.lastInvalidation, now);
    ++g_t2Diagnostics.invalidationRequests;
    if (preview && GetUpdateRect(preview, nullptr, FALSE))
        ++g_t2Diagnostics.coalescedInvalidations;
    g_t2Diagnostics.requestedProgress = progress;
}

struct T2PresentationToken
{
    T2Clock::time_point started{};
    bool active = false;
};

void RecordBoundedActiveInterval(T2Samples& samples,
    std::optional<T2Clock::time_point>& previous,
    T2Clock::time_point now) noexcept
{
    // Exclude seek/idle gaps while retaining delayed active frames.  This is
    // diagnostic classification only; it does not alter playback scheduling.
    constexpr auto kActiveIntervalLimit = std::chrono::milliseconds(250);
    if (previous && now - *previous <= kActiveIntervalLimit)
        samples.Record(std::chrono::duration<double, std::milli>(
            now - *previous).count());
    previous = now;
}

T2PresentationToken RecordT2PresentationStart(double progress, int width,
    int height) noexcept
{
    const auto now = T2Clock::now();
    constexpr auto kRecentTimerLimit = std::chrono::milliseconds(250);
    const bool active = g_t2Diagnostics.lastTimer &&
        now - *g_t2Diagnostics.lastTimer <= kRecentTimerLimit;
    if (active)
    {
        RecordBoundedActiveInterval(
            g_t2Diagnostics.presentationEntryIntervals,
            g_t2Diagnostics.lastActivePresentationEntry, now);
        ++g_t2Diagnostics.activePresentations;
    }
    ++g_t2Diagnostics.presentations;
    if (progress == g_t2Diagnostics.lastPresentedProgress)
        ++g_t2Diagnostics.repeatedProgressPresentations;
    g_t2Diagnostics.lastPresentedProgress = progress;
    g_t2Diagnostics.progressLagPercent.Record(std::abs(
        g_t2Diagnostics.requestedProgress - progress));
    g_t2Diagnostics.lastWidth = width;
    g_t2Diagnostics.lastHeight = height;
    return {now, active};
}

void RecordT2PresentationComplete(const T2PresentationToken& token) noexcept
{
    if (!token.active) return;
    const auto now = T2Clock::now();
    g_t2Diagnostics.drawItemDurations.Record(
        std::chrono::duration<double, std::milli>(
            now - token.started).count());
    RecordBoundedActiveInterval(
        g_t2Diagnostics.presentationCompleteIntervals,
        g_t2Diagnostics.lastActivePresentationComplete, now);
}
#endif
std::map<Workflow::NodeId, MathematicalAnalysisState> g_functionAnalysisStates;

#if defined(_DEBUG)
std::wstring DiagnosticNodeId(const Workflow::WorkflowEditorContext& context)
{
    if (!context.activeNodeId) return L"none";
    const std::string& value = context.activeNodeId->Value();
    return std::wstring(value.begin(), value.end());
}
#endif

bool FunctionControlVisible(const PageState& state, int id) noexcept
{
    const auto pair = [id](int controlId)
    {
        return id == controlId || id == controlId + 100;
    };
    const auto& analysis = state.values.functionAnalysis;
    const bool manualViewport = state.values.functionViewportMode == 3;
    if (pair(kFunctionYMinId) || pair(kFunctionYMaxId))
        return manualViewport;
    const bool pointMotion = analysis.pointSource !=
        AnalysisParameterSource::Manual;
    if (pair(kFunctionPointStartId) || pair(kFunctionPointEndId) ||
        pair(kFunctionMotionEasingId) || pair(kFunctionMotionProgressId) ||
        id == kFunctionMotionSliderId)
        return pointMotion;
    const bool integral = analysis.integralEnabled != 0;
    if (id == kFunctionIntegralMotionId) return integral;
    const bool integralMotion = integral &&
        IsIntegralUpperAnimationEnabled(analysis);
    if (pair(kFunctionIntegralUpperStartId) ||
        pair(kFunctionIntegralUpperEndId))
        return integralMotion;
    return true;
}

#if defined(_DEBUG)
std::wstring FunctionDiagnosticSemantic(int id)
{
    if (id >= kSectionLabelBaseId && id <= kSectionLabelBaseId + 6)
        return L"Section[" + std::to_wstring(id - kSectionLabelBaseId) + L"]";
    bool label = false;
    int semanticId = id;
    if (id >= kFunctionXMinId + 100 &&
        id <= kFunctionTangentResultId + 100)
    {
        label = true;
        semanticId -= 100;
    }
    const wchar_t* name = L"Unknown";
    switch (semanticId)
    {
    case kTitleId: name = L"Title"; break;
    case kSubtitleId: name = L"Subtitle"; break;
    case kContextId: name = L"Context"; break;
    case kContextDescriptionId: name = L"ContextDescription"; break;
    case kStatusId: name = L"Status"; break;
    case kApplyId: name = L"Apply"; break;
    case kPreviewLabelId: name = L"PreviewLabel"; break;
    case kPreviewSurfaceId: name = L"PreviewSurface"; break;
    case kNaturalFunctionSurfaceId: name = L"NaturalFunctionSurface"; break;
    case kFunctionXMinId: name = L"DomainMinimum"; break;
    case kFunctionXMaxId: name = L"DomainMaximum"; break;
    case kFunctionViewportModeId: name = L"DisplayRangeMode"; break;
    case kFunctionYMinId: name = L"DisplayRangeMinimum"; break;
    case kFunctionYMaxId: name = L"DisplayRangeMaximum"; break;
    case kFunctionColorId: name = L"FunctionColor"; break;
    case kFunctionWidthId: name = L"FunctionWidth"; break;
    case kFunctionOpacityId: name = L"FunctionOpacity"; break;
    case kFunctionAsymptotesId: name = L"ShowAsymptotes"; break;
    case kFunctionPointEnabledId: name = L"AnalysisPoint"; break;
    case kFunctionAnalysisXId: name = L"AnalysisX"; break;
    case kFunctionValueResultId: name = L"FunctionValueResult"; break;
    case kFunctionFirstResultId: name = L"FirstDerivativeResult"; break;
    case kFunctionSecondResultId: name = L"SecondDerivativeResult"; break;
    case kFunctionTangentEnabledId: name = L"ShowTangent"; break;
    case kFunctionFirstEnabledId: name = L"FirstDerivative"; break;
    case kFunctionSecondEnabledId: name = L"SecondDerivative"; break;
    case kFunctionIntegralEnabledId: name = L"DefiniteIntegral"; break;
    case kFunctionIntegralAId: name = L"IntegralA"; break;
    case kFunctionIntegralBId: name = L"IntegralB"; break;
    case kFunctionIntegralResultId: name = L"IntegralResult"; break;
    case kFunctionPointSourceId: name = L"PointSource"; break;
    case kFunctionPointStartId: name = L"PointStart"; break;
    case kFunctionPointEndId: name = L"PointEnd"; break;
    case kFunctionMotionProgressId: name = L"PointProgress"; break;
    case kFunctionMotionSliderId: name = L"PointProgressSlider"; break;
    case kFunctionMotionEasingId: name = L"PointEasing"; break;
    case kFunctionIntegralMotionId: name = L"AnimateIntegralUpper"; break;
    case kFunctionIntegralUpperStartId: name = L"IntegralUpperStart"; break;
    case kFunctionIntegralUpperEndId: name = L"IntegralUpperEnd"; break;
    case kFunctionRelationTypeId: name = L"RelationTypeResult"; break;
    case kFunctionProjectionId: name = L"RelationProjectionResult"; break;
    case kFunctionLeftLimitId: name = L"LeftLimitResult"; break;
    case kFunctionRightLimitId: name = L"RightLimitResult"; break;
    case kFunctionContinuityId: name = L"ContinuityResult"; break;
    case kFunctionTangentResultId: name = L"TangentResult"; break;
    default: break;
    }
    std::wstring result(name);
    if (label) result += L".Label";
    else if (semanticId == id && result == L"Unknown")
        result += L"[" + std::to_wstring(id) + L"]";
    return result;
}

const wchar_t* FunctionDiagnosticSection(int id) noexcept
{
    if (id == kNaturalFunctionSurfaceId) return L"Definition";
    if (id >= kSectionLabelBaseId && id <= kSectionLabelBaseId + 6)
    {
        static constexpr const wchar_t* sections[]{L"Definition", L"MathPad",
            L"Domain", L"DisplayRange", L"Appearance", L"Analysis",
            L"Results"};
        return sections[id - kSectionLabelBaseId];
    }
    int semanticId = id;
    if (id >= kFunctionXMinId + 100 &&
        id <= kFunctionTangentResultId + 100)
        semanticId -= 100;
    if (semanticId == kFunctionXMinId || semanticId == kFunctionXMaxId)
        return L"Domain";
    if (semanticId >= kFunctionViewportModeId &&
        semanticId <= kFunctionYMaxId) return L"DisplayRange";
    if (semanticId >= kFunctionColorId &&
        semanticId <= kFunctionAsymptotesId) return L"Appearance";
    if (semanticId == kFunctionRelationTypeId ||
        semanticId == kFunctionProjectionId ||
        semanticId == kFunctionLeftLimitId ||
        semanticId == kFunctionRightLimitId ||
        semanticId == kFunctionContinuityId ||
        semanticId == kFunctionTangentResultId ||
        semanticId == kFunctionValueResultId ||
        semanticId == kFunctionFirstResultId ||
        semanticId == kFunctionSecondResultId ||
        semanticId == kFunctionIntegralResultId) return L"Results";
    if (semanticId >= kFunctionPointEnabledId &&
        semanticId <= kFunctionIntegralUpperEndId) return L"Analysis";
    if (id == kPreviewLabelId || id == kPreviewSurfaceId) return L"Preview";
    return L"Common";
}

const wchar_t* FunctionDiagnosticTier(
    Workflow::ProjectionResponsiveLayoutContract::Tier tier) noexcept
{
    using Tier = Workflow::ProjectionResponsiveLayoutContract::Tier;
    switch (tier)
    {
    case Tier::Wide: return L"Wide";
    case Tier::Medium: return L"Medium";
    case Tier::Narrow: return L"Narrow";
    }
    return L"Unknown";
}

void WriteFunctionGeometryDiagnostic(const std::wstring& line)
{
    wchar_t temporary[MAX_PATH]{};
    if (!GetTempPathW(static_cast<DWORD>(std::size(temporary)), temporary))
        return;
    std::wstring path(temporary);
    path += L"Basic_S_function_geometry_debug.log";
    FILE* file = nullptr;
    if (_wfopen_s(&file, path.c_str(), L"ab") != 0 || !file) return;
    const int bytes = WideCharToMultiByte(CP_UTF8, 0, line.data(),
        static_cast<int>(line.size()), nullptr, 0, nullptr, nullptr);
    if (bytes > 0)
    {
        std::string utf8(static_cast<std::size_t>(bytes), '\0');
        WideCharToMultiByte(CP_UTF8, 0, line.data(),
            static_cast<int>(line.size()), utf8.data(), bytes, nullptr,
            nullptr);
        fwrite(utf8.data(), 1, utf8.size(), file);
    }
    fwrite("\r\n", 1, 2, file);
    fflush(file);
    fclose(file);
}

void AuditFunctionRuntimeGeometry(HWND window, PageState& state,
    const std::map<int, FunctionControlPlacement>& placements,
    const std::map<std::wstring, Workflow::ProjectionSpatialRect>& sectionBounds,
    Workflow::ProjectionResponsiveLayoutContract::Tier tier, int dpi)
{
    ++state.functionGeometryPass;
    std::map<int, std::vector<HWND>> liveById;
    for (HWND child = GetWindow(window, GW_CHILD); child;
        child = GetWindow(child, GW_HWNDNEXT))
        liveById[GetDlgCtrlID(child)].push_back(child);
    std::size_t unmanaged = 0;
    std::size_t duplicates = 0;
    std::size_t stale = 0;
    std::size_t parentMismatch = 0;
    std::size_t rectMismatch = 0;
    std::size_t visibilityMismatch = 0;
    std::size_t containmentMismatch = 0;
    {
        std::wostringstream line;
        line << L"[FUNCTION_GEOMETRY_PASS] pid=" << GetCurrentProcessId()
            << L" thread=" << GetCurrentThreadId()
            << L" session=" << state.functionGeometrySession
            << L" pass=" << state.functionGeometryPass
            << L" page=" << window << L" tier="
            << FunctionDiagnosticTier(tier) << L" scroll="
            << state.scrollOffset << L" dpi=" << dpi
            << L" liveChildren=" << [&]
            {
                std::size_t count = 0;
                for (const auto& entry : liveById) count += entry.second.size();
                return count;
            }() << L" stateControls=" << state.controls.size()
            << L" managed=" << placements.size();
        WriteFunctionGeometryDiagnostic(line.str());
    }
    for (const auto& [id, children] : liveById)
    {
        if (children.size() > 1)
        {
            duplicates += children.size() - 1;
            std::wostringstream line;
            line << L"[FUNCTION_GEOMETRY_DUPLICATE] session="
                << state.functionGeometrySession << L" pass="
                << state.functionGeometryPass << L" id=" << id
                << L" semantic=\"" << FunctionDiagnosticSemantic(id)
                << L"\" count=" << children.size();
            WriteFunctionGeometryDiagnostic(line.str());
        }
        for (HWND child : children)
        {
            const auto placement = placements.find(id);
            if (placement == placements.end()) ++unmanaged;
            wchar_t className[96]{};
            GetClassNameW(child, className,
                static_cast<int>(std::size(className)));
            const bool nativeComboHeight = _wcsicmp(className,
                WC_COMBOBOXW) == 0;
            RECT actual{};
            GetWindowRect(child, &actual);
            MapWindowPoints(nullptr, window,
                reinterpret_cast<POINT*>(&actual), 2);
            const Workflow::ProjectionSpatialRect actualRect{actual.left,
                actual.top, actual.right - actual.left,
                actual.bottom - actual.top};
            Workflow::ProjectionSpatialRect logical{};
            Workflow::ProjectionSpatialRect projected{};
            bool expectedVisible = false;
            bool managed = placement != placements.end();
            if (managed)
            {
                logical = placement->second.logicalRect;
                projected = Workflow::ProjectHostedContentRect(logical,
                    state.scrollOffset);
                expectedVisible = placement->second.visible;
                if (projected.x != actualRect.x || projected.y != actualRect.y ||
                    projected.width != actualRect.width ||
                    (!nativeComboHeight &&
                     projected.height != actualRect.height)) ++rectMismatch;
                const std::wstring sectionName =
                    FunctionDiagnosticSection(id);
                const auto owner = sectionBounds.find(sectionName);
                if (expectedVisible && owner != sectionBounds.end() &&
                    (logical.x < owner->second.x ||
                     logical.y < owner->second.y ||
                     logical.Right() > owner->second.Right() ||
                     logical.Bottom() > owner->second.Bottom()))
                    ++containmentMismatch;
            }
            const bool actualVisible = IsWindowVisible(child) != FALSE;
            if (managed && expectedVisible != actualVisible)
                ++visibilityMismatch;
            HWND parent = GetParent(child);
            if (parent != window) ++parentMismatch;
            std::wostringstream line;
            line << L"[FUNCTION_GEOMETRY_CONTROL] session="
                << state.functionGeometrySession << L" pass="
                << state.functionGeometryPass << L" semantic=\""
                << FunctionDiagnosticSemantic(id) << L"\" id=" << id
                << L" hwnd=" << child << L" parent=" << parent
                << L" expectedParent=" << window << L" section=\""
                << FunctionDiagnosticSection(id) << L"\" class=\""
                << className << L"\" managed=" << managed
                << L" nativeComboHeight=" << nativeComboHeight
                << L" expectedVisible=" << expectedVisible
                << L" actualVisible=" << actualVisible
                << L" logical=" << logical.x << L"," << logical.y << L"," 
                << logical.width << L"," << logical.height
                << L" projected=" << projected.x << L"," << projected.y
                << L"," << projected.width << L"," << projected.height
                << L" actual=" << actualRect.x << L"," << actualRect.y
                << L"," << actualRect.width << L"," << actualRect.height;
            WriteFunctionGeometryDiagnostic(line.str());
        }
    }
    for (const auto& [id, placement] : placements)
    {
        const auto live = liveById.find(id);
        if (live == liveById.end() || live->second.empty() ||
            !IsWindow(live->second.front()))
        {
            ++stale;
            std::wostringstream line;
            line << L"[FUNCTION_GEOMETRY_STALE] session="
                << state.functionGeometrySession << L" pass="
                << state.functionGeometryPass << L" semantic=\""
                << FunctionDiagnosticSemantic(id) << L"\" id=" << id;
            WriteFunctionGeometryDiagnostic(line.str());
        }
    }
    std::wostringstream summary;
    summary << L"[FUNCTION_GEOMETRY_SUMMARY] session="
        << state.functionGeometrySession << L" pass="
        << state.functionGeometryPass << L" unmanaged=" << unmanaged
        << L" duplicates=" << duplicates << L" stale=" << stale
        << L" parentMismatch=" << parentMismatch
        << L" rectMismatch=" << rectMismatch
        << L" visibilityMismatch=" << visibilityMismatch
        << L" containmentMismatch=" << containmentMismatch;
    WriteFunctionGeometryDiagnostic(summary.str());
}

#if defined(BASIC_S_PR79_HOTFIX_C_DIAGNOSTICS)
void WriteCalculationRuntimeDiagnostic(const std::wstring& line)
{
    wchar_t temporary[MAX_PATH]{};
    if (!GetTempPathW(static_cast<DWORD>(std::size(temporary)), temporary))
        return;
    std::wstring path(temporary);
    path += L"Basic_S_pr79_hotfixC_debug.log";
    FILE* file = nullptr;
    if (_wfopen_s(&file, path.c_str(), L"ab") != 0 || !file) return;
    const int bytes = WideCharToMultiByte(CP_UTF8, 0, line.data(),
        static_cast<int>(line.size()), nullptr, 0, nullptr, nullptr);
    if (bytes > 0)
    {
        std::string utf8(static_cast<std::size_t>(bytes), '\0');
        WideCharToMultiByte(CP_UTF8, 0, line.data(),
            static_cast<int>(line.size()), utf8.data(), bytes, nullptr,
            nullptr);
        fwrite(utf8.data(), 1, utf8.size(), file);
    }
    fwrite("\r\n", 1, 2, file);
    fflush(file);
    fclose(file);
}

struct CalculationDiagnosticControl
{
    const wchar_t* name;
    int id;
};

constexpr CalculationDiagnosticControl kCalculationDiagnosticControls[]{
    {L"OperationList", kCalculationSequenceListId},
    {L"Add", kCalculationSequenceAddId},
    {L"Duplicate", kCalculationSequenceDuplicateId},
    {L"Delete", kCalculationSequenceDeleteId},
    {L"MoveUp", kCalculationSequenceUpId},
    {L"MoveDown", kCalculationSequenceDownId},
};

void WriteCalculationHwndDiagnostic(HWND window, const PageState& state,
    const wchar_t* tag, const wchar_t* phase,
    const CalculationDiagnosticControl& descriptor, HWND control,
    int ordinal)
{
    wchar_t className[96]{};
    if (control)
        GetClassNameW(control, className,
            static_cast<int>(std::size(className)));
    RECT rectangle{};
    if (control && IsWindow(control))
    {
        GetWindowRect(control, &rectangle);
        MapWindowPoints(nullptr, window,
            reinterpret_cast<POINT*>(&rectangle), 2);
    }
    std::wostringstream line;
    line << L"[" << tag << L"] phase=" << phase
        << L" pid=" << GetCurrentProcessId()
        << L" thread=" << GetCurrentThreadId()
        << L" session=" << state.calculationDiagnosticSession
        << L" pass=" << state.calculationDiagnosticPass
        << L" name=" << descriptor.name << L" id=" << descriptor.id
        << L" ordinal=" << ordinal << L" hwnd=" << control
        << L" parent=" << (control ? GetParent(control) : nullptr)
        << L" expectedParent=" << window
        << L" class=\"" << className << L"\""
        << L" isWindow=" << (control && IsWindow(control) ? 1 : 0)
        << L" isVisible=" << (control && IsWindowVisible(control) ? 1 : 0)
        << L" enabled=" << (control && IsWindowEnabled(control) ? 1 : 0)
        << L" rect=" << rectangle.left << L"," << rectangle.top << L","
        << rectangle.right << L"," << rectangle.bottom;
    WriteCalculationRuntimeDiagnostic(line.str());
}

void AuditCalculationRuntime(HWND window, PageState& state,
    const wchar_t* phase, bool finalSnapshot = false)
{
    const auto canonicalMode = Mathematics::MathematicalAnimationModeFromValue(
        state.values.mathematicalAnimationMode).value_or(
            Mathematics::MathematicalAnimationMode::None);
    HWND modeCombo = GetDlgItem(window, kMathAnimationModeId);
    const LRESULT comboSelection = modeCombo
        ? SendMessageW(modeCombo, CB_GETCURSEL, 0, 0) : CB_ERR;
    const LRESULT comboData = comboSelection == CB_ERR
        ? CB_ERR : SendMessageW(modeCombo, CB_GETITEMDATA, comboSelection, 0);
    const int comboTypedMode = comboData == CB_ERR
        ? -1 : static_cast<int>(comboData);
    constexpr auto calculationMode =
        Mathematics::MathematicalAnimationMode::MatrixCalculationSequence;
    if (canonicalMode != calculationMode &&
        comboTypedMode != static_cast<int>(calculationMode)) return;

    if (state.calculationDiagnosticSession == 0)
    {
        state.calculationDiagnosticSession = GetTickCount64();
        std::wostringstream session;
        session << L"[CALC_SESSION] pid=" << GetCurrentProcessId()
            << L" thread=" << GetCurrentThreadId()
            << L" session=" << state.calculationDiagnosticSession
            << L" page=" << window;
        WriteCalculationRuntimeDiagnostic(session.str());
    }
    ++state.calculationDiagnosticPass;

    const auto selectedId =
        state.values.matrixCalculationSelectedOperationId;
    const bool selectedFound = std::any_of(
        state.values.matrixCalculationSequence.operations.begin(),
        state.values.matrixCalculationSequence.operations.end(),
        [selectedId](const auto& operation) { return operation.id == selectedId; });
    const auto projection = Mathematics::BuildMatrixCalculationEditorProjection(
        canonicalMode, state.values.matrixCalculationSequence, selectedId);

    {
        std::wostringstream line;
        line << L"[CALC_RUNTIME_MODE] phase=" << phase
            << L" pid=" << GetCurrentProcessId()
            << L" thread=" << GetCurrentThreadId()
            << L" session=" << state.calculationDiagnosticSession
            << L" pass=" << state.calculationDiagnosticPass
            << L" canonicalMode=" << static_cast<int>(canonicalMode)
            << L" comboTypedMode=" << comboTypedMode;
        WriteCalculationRuntimeDiagnostic(line.str());
    }
    {
        std::wostringstream line;
        line << L"[CALC_RUNTIME_STATE] phase=" << phase
            << L" session=" << state.calculationDiagnosticSession
            << L" pass=" << state.calculationDiagnosticPass
            << L" operationCount="
            << state.values.matrixCalculationSequence.operations.size()
            << L" selectedOperationId=" << selectedId
            << L" selectedFound=" << (selectedFound ? 1 : 0);
        WriteCalculationRuntimeDiagnostic(line.str());
    }
    RECT client{};
    GetClientRect(window, &client);
    const int dpi = static_cast<int>(GetDpiForWindow(window));
    const auto contract = Workflow::CalculateProjectionPageLayout(
        client.right - client.left, dpi > 0 ? dpi : 96);
    const auto responsive = Workflow::CalculateProjectionResponsiveLayout(
        contract.contentWidth, dpi > 0 ? dpi : 96);
    {
        std::wostringstream line;
        line << L"[CALC_LAYOUT] phase=" << phase
            << L" session=" << state.calculationDiagnosticSession
            << L" pass=" << state.calculationDiagnosticPass
            << L" showOuterEditor=" << (projection.outerEditor ? 1 : 0)
            << L" showInspector=" << (projection.inspector.enabled ? 1 : 0)
            << L" layoutBranch=" << FunctionDiagnosticTier(responsive.tier)
            << L" contentHeight=" << state.contentHeight
            << L" scrollY=" << state.scrollOffset
            << L" viewportHeight=" << client.bottom - client.top;
        WriteCalculationRuntimeDiagnostic(line.str());
    }

    const wchar_t* hwndTag = finalSnapshot ? L"CALC_FINAL_HWND" : L"CALC_HWND";
    for (const auto& descriptor : kCalculationDiagnosticControls)
    {
        HWND lookup = GetDlgItem(window, descriptor.id);
        WriteCalculationHwndDiagnostic(window, state, hwndTag, phase,
            descriptor, lookup, -1);
        int ordinal = 0;
        for (HWND child = GetWindow(window, GW_CHILD); child;
            child = GetWindow(child, GW_HWNDNEXT))
        {
            if (GetDlgCtrlID(child) != descriptor.id) continue;
            WriteCalculationHwndDiagnostic(window, state,
                L"CALC_HWND_INSTANCE", phase, descriptor, child, ordinal++);
        }
    }
}
#endif
#endif

void UpdateFunctionAnalysis(HWND window, PageState& state);
bool ParseOptionalValues(HWND control, std::vector<double>& values);
void UpdateContextualControls(HWND window, PageState& state);
void Layout(HWND window, PageState& state);

const wchar_t* Tr(const wchar_t* english, const wchar_t* traditionalChinese)
{
    return GetUILanguage() == UILanguage::TraditionalChinese
        ? traditionalChinese : english;
}

std::optional<std::string> ToUtf8(std::wstring_view text)
{
    if (text.empty()) return std::string{};
    const int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr,
        nullptr);
    if (bytes <= 0) return std::nullopt;
    std::string result(static_cast<std::size_t>(bytes), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
            static_cast<int>(text.size()), result.data(), bytes, nullptr,
            nullptr) != bytes)
        return std::nullopt;
    return result;
}

int Scale(HWND window, int value)
{
    const UINT dpi = GetDpiForWindow(window);
    return MulDiv(value, dpi ? static_cast<int>(dpi) : 96, 96);
}

PageState* State(HWND window)
{
    return reinterpret_cast<PageState*>(GetWindowLongPtrW(window, GWLP_USERDATA));
}

int* SemanticToggleValue(PageState& state, int id) noexcept
{
    switch (id)
    {
    case kAnimationEnabledId: return &state.values.animationEnabled;
    case kShowXAxisId: return &state.values.showXAxis;
    case kShowYAxisId: return &state.values.showYAxis;
    case kShowXTicksId: return &state.values.showXAxisTicks;
    case kShowYTicksId: return &state.values.showYAxisTicks;
    case kShowXLabelsId: return &state.values.showXAxisLabels;
    case kShowYLabelsId: return &state.values.showYAxisLabels;
    case kXAxisTitleEnabledId: return &state.values.xAxisTitleEnabled;
    case kYAxisTitleEnabledId: return &state.values.yAxisTitleEnabled;
    case kBackgroundImageEnabledId: return &state.values.backgroundImageEnabled;
    case kPolarBorderEnabledId: return &state.values.polarSliceBorderEnabled;
    case kHeatmapValueLabelsId: return &state.values.heatmapValueLabelsEnabled;
    case kHeatmapCategoryLabelsId: return &state.values.heatmapCategoryLabelsEnabled;
    case kHeatmapLegendId: return &state.values.heatmapLegendEnabled;
    case kMeanLineEnabledId: return &state.values.meanLineEnabled;
    case kAboveBelowMeanEnabledId: return &state.values.aboveBelowMeanEnabled;
    case kMeanAreaEnabledId: return &state.values.meanDifferenceAreaFillEnabled;
    case kSdBandEnabledId: return &state.values.sdBandEnabled;
    case kRegressionEnabledId: return &state.values.regressionEnabled;
    case kResidualLinesEnabledId: return &state.values.residualLinesEnabled;
    case kCurveEnabledId: return &state.values.curveEnabled;
    case kFunctionAsymptotesId: return &state.values.functionShowAsymptotes;
    case kFunctionPointEnabledId: return &state.values.functionAnalysis.pointEnabled;
    case kFunctionTangentEnabledId: return &state.values.functionAnalysis.tangentEnabled;
    case kFunctionFirstEnabledId: return &state.values.functionAnalysis.firstDerivativeEnabled;
    case kFunctionSecondEnabledId: return &state.values.functionAnalysis.secondDerivativeEnabled;
    case kFunctionIntegralEnabledId: return &state.values.functionAnalysis.integralEnabled;
    case kMatrixShowGridId: return &state.values.matrixShowBasisGrid;
    case kMatrixShowSourceGridId: return &state.values.matrixShowReferenceGrid;
    case kMatrixShowAxesId: return &state.values.matrixShowReferenceAxes;
    case kMatrixShowBasisId: return &state.values.matrixShowBasisVectors;
    case kMatrixShowGeometryId: return &state.values.matrixShowObject;
    case kMatrixShowSourceGhostId: return &state.values.matrixShowSourceGhost;
    default: return nullptr;
    }
}

const int* SemanticToggleValue(const PageState& state, int id) noexcept
{
    return SemanticToggleValue(const_cast<PageState&>(state), id);
}

bool SemanticToggleChecked(const PageState& state, int id) noexcept
{
    if (id == kFunctionIntegralMotionId)
        return IsIntegralUpperAnimationEnabled(
            state.values.functionAnalysis);
    if (id == kMatrixSequenceEnabledId)
    {
        const auto& values = state.values;
        const auto found = std::find_if(
            values.matrixTransformationSequence.steps.begin(),
            values.matrixTransformationSequence.steps.end(),
            [&](const auto& step) {
                return step.id == values.matrixSelectedStepId;
            });
        return found != values.matrixTransformationSequence.steps.end() &&
            found->enabled;
    }
    if (id == kCalculationSequenceEnabledId)
    {
        const auto& values = state.values;
        const auto found = std::find_if(
            values.matrixCalculationSequence.operations.begin(),
            values.matrixCalculationSequence.operations.end(),
            [&](const auto& operation) {
                return operation.id ==
                    values.matrixCalculationSelectedOperationId;
            });
        return found != values.matrixCalculationSequence.operations.end() &&
            found->enabled;
    }
    const int* value = SemanticToggleValue(state, id);
    return value && *value != 0;
}

bool ActivateTypedSemanticToggle(PageState& state, HWND control) noexcept
{
    if (!control || !IsWindowEnabled(control)) return false;
    const int id = GetDlgCtrlID(control);
    if (id == kFunctionIntegralMotionId)
    {
        auto& analysis = state.values.functionAnalysis;
        SetIntegralUpperAnimationEnabled(analysis,
            !IsIntegralUpperAnimationEnabled(analysis));
        InvalidateRect(control, nullptr, FALSE);
        return true;
    }
    if (id == kMatrixSequenceEnabledId)
    {
        if (!Mathematics::ToggleMatrixTransformationStepEnabled(
                state.values.matrixTransformationSequence,
                state.values.matrixSelectedStepId)) return false;
        const auto& values = state.values;
        const auto found = std::find_if(
            values.matrixTransformationSequence.steps.begin(),
            values.matrixTransformationSequence.steps.end(),
            [&](const auto& step) {
                return step.id == values.matrixSelectedStepId;
            });
        const bool checked = found !=
            values.matrixTransformationSequence.steps.end() && found->enabled;
        SendMessageW(control, BM_SETCHECK,
            checked ? BST_CHECKED : BST_UNCHECKED, 0);
        InvalidateRect(control, nullptr, FALSE);
        return true;
    }
    if (id == kCalculationSequenceEnabledId)
    {
        if (!Mathematics::ToggleMatrixCalculationOperationEnabled(
                state.values.matrixCalculationSequence,
                state.values.matrixCalculationSelectedOperationId)) return false;
        SendMessageW(control, BM_SETCHECK,
            SemanticToggleChecked(state, id) ? BST_CHECKED : BST_UNCHECKED, 0);
        InvalidateRect(control, nullptr, FALSE);
        return true;
    }
    int* value = SemanticToggleValue(state, id);
    if (!value) return false;
    Workflow::WorkspaceUI::SemanticToggleState toggle{*value != 0, true};
    if (!Workflow::WorkspaceUI::ActivateSemanticToggle(toggle)) return false;
    *value = toggle.value ? 1 : 0;
    InvalidateRect(control, nullptr, FALSE);
    return true;
}

std::wstring Wide(std::string_view value)
{
    if (value.empty()) return {};
    const int count = MultiByteToWideChar(CP_UTF8, 0, value.data(),
        static_cast<int>(value.size()), nullptr, 0);
    std::wstring result(static_cast<std::size_t>((std::max)(count, 0)), L'\0');
    if (count > 0) MultiByteToWideChar(CP_UTF8, 0, value.data(),
        static_cast<int>(value.size()), result.data(), count);
    return result;
}

bool IsTargetSelectorPage(const PageState& state) noexcept
{
    return state.context.editorTarget == Workflow::EditorTarget::Style ||
        state.context.editorTarget == Workflow::EditorTarget::Animation;
}

std::wstring TargetButtonText(const PageState& state, std::size_t index)
{
    if (index >= state.model.canonicalVisualTargets.size()) return {};
    const Workflow::NodeId& id = state.model.canonicalVisualTargets[index];
    const Workflow::WorkflowNode* node = state.runtime
        ? state.runtime->Graph().FindNode(id) : nullptr;
    const bool selected = std::find(state.values.selectedTargetNodeIds.begin(),
        state.values.selectedTargetNodeIds.end(), id) !=
        state.values.selectedTargetNodeIds.end();
    return std::wstring(selected ? L"\u2611 " : L"\u2610 ") +
        (node ? Wide(node->Name()) : Wide(id.Value()));
}

HWND AddButton(HWND parent, PageState& state, const wchar_t* text, int id,
    DWORD style = BS_PUSHBUTTON);

void AddTargetSelectorControls(HWND window, PageState& state)
{
    if (!IsTargetSelectorPage(state) ||
        state.model.canonicalVisualTargets.size() <= 1) return;
    for (std::size_t index = 0;
        index < state.model.canonicalVisualTargets.size(); ++index)
        AddButton(window, state, TargetButtonText(state, index).c_str(),
            kTargetSelectorBaseId + static_cast<int>(index));
    AddButton(window, state, Tr(L"Select all", L"全選"), kTargetSelectAllId);
    AddButton(window, state, Tr(L"Deselect all", L"取消全選"),
        kTargetDeselectAllId);
}

void PaintMatrixBracket(HWND window, HDC dc)
{
    RECT bounds{};
    GetClientRect(window, &bounds);
    HBRUSH background = CreateSolidBrush(Workflow::WorkspaceUI::Current::Background);
    FillRect(dc, &bounds, background);
    DeleteObject(background);
    const int dpi = static_cast<int>(GetDpiForWindow(window));
    const int inset = (std::max)(Workflow::WorkspaceUI::Scale(1, dpi), 1);
    const int stroke = (std::max)(Workflow::WorkspaceUI::Scale(2, dpi), 1);
    const bool left = GetDlgCtrlID(window) == kMatrixLeftBracketId;
    const int verticalX = left ? bounds.left + inset : bounds.right - inset - 1;
    const int armX = left ? bounds.right - inset - 1 : bounds.left + inset;
    const int top = bounds.top + inset;
    const int bottom = (std::max)(top,
        static_cast<int>(bounds.bottom) - inset - 1);
    HPEN pen = CreatePen(PS_SOLID, stroke,
        Workflow::WorkspaceUI::Current::SecondaryText);
    HGDIOBJ previous = SelectObject(dc, pen);
    MoveToEx(dc, verticalX, top, nullptr);
    LineTo(dc, armX, top);
    MoveToEx(dc, verticalX, top, nullptr);
    LineTo(dc, verticalX, bottom);
    MoveToEx(dc, verticalX, bottom, nullptr);
    LineTo(dc, armX, bottom);
    SelectObject(dc, previous);
    DeleteObject(pen);
}

HWND AddControl(HWND parent, PageState& state, const wchar_t* klass,
    const wchar_t* text, DWORD style, int id, DWORD exStyle = 0)
{
    HWND control = CreateWindowExW(exStyle, klass, text,
        WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10, parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    if (control)
    {
        SendMessageW(control, WM_SETFONT,
            reinterpret_cast<WPARAM>(state.font), TRUE);
        state.controls.push_back(control);
        state.controlSections[id] = state.creationSection;
    }
    return control;
}

HWND AddLabel(HWND parent, PageState& state, const wchar_t* text, int id)
{
    return AddControl(parent, state, L"STATIC", text,
        SS_LEFT | SS_NOPREFIX, id);
}

HWND AddEdit(HWND parent, PageState& state, int id, bool multiline = false)
{
    DWORD style = ES_AUTOHSCROLL;
    if (multiline) style = ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN |
        WS_VSCROLL;
    return AddControl(parent, state, L"EDIT", L"", style, id,
        WS_EX_CLIENTEDGE);
}

HWND AddButton(HWND parent, PageState& state, const wchar_t* text, int id,
    DWORD style)
{
    const bool semanticToggle = style == BS_AUTOCHECKBOX ||
        style == BS_AUTORADIOBUTTON;
    if (style == BS_PUSHBUTTON || semanticToggle) style = BS_OWNERDRAW;
    HWND control = AddControl(parent, state, L"BUTTON", text, style, id);
    if (control && semanticToggle)
        SetPropW(control, kSemanticToggleProperty, reinterpret_cast<HANDLE>(1));
    return control;
}

HWND AddCombo(HWND parent, PageState& state, int id)
{
    return AddControl(parent, state, L"COMBOBOX", L"",
        CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS | WS_VSCROLL, id);
}

HWND AddSectionLabel(HWND parent, PageState& state, const wchar_t* text,
    int ordinal)
{
    state.creationSection = ordinal;
    state.sectionTitles[ordinal] = text;
    return AddControl(parent, state, L"STATIC", text,
        SS_LEFT | SS_NOPREFIX | SS_NOTIFY, kSectionLabelBaseId + ordinal);
}

void SetNumber(HWND control, double value, int precision = 3)
{
    wchar_t text[64]{};
    swprintf_s(text, L"%.*g", precision, value);
    SetWindowTextW(control, text);
}

std::wstring NumberExpression(double value, int precision = 12)
{
    wchar_t text[64]{};
    swprintf_s(text, L"%.*g", precision, value);
    return text;
}

std::wstring ControlText(HWND control);

bool GetNumber(HWND control, double& value)
{
    wchar_t text[128]{};
    GetWindowTextW(control, text, static_cast<int>(std::size(text)));
    wchar_t* end = nullptr;
    const double parsed = std::wcstod(text, &end);
    if (end == text || !std::isfinite(parsed)) return false;
    while (*end && iswspace(*end)) ++end;
    if (*end) return false;
    value = parsed;
    return true;
}

void SetAnalysisNumber(HWND control, const std::optional<double>& value)
{
    if (!control) return;
    if (!value || !std::isfinite(*value))
        SetWindowTextW(control, L"—");
    else SetNumber(control, *value, 10);
}

void SetExtendedResult(HWND control,
    const Mathematics::ExtendedRealResult& result)
{
    using Kind = Mathematics::ExtendedRealKind;
    if (result.kind == Kind::Finite)
        return SetAnalysisNumber(control, result.value);
    const wchar_t* text = L"—";
    if (result.kind == Kind::PositiveInfinity) text = L"+∞";
    else if (result.kind == Kind::NegativeInfinity) text = L"−∞";
    else if (result.kind == Kind::DoesNotExist)
        text = Tr(L"Does not exist", L"不存在");
    else if (result.kind == Kind::Undefined)
        text = Tr(L"Undefined", L"未定義");
    else if (result.kind == Kind::Indeterminate)
        text = Tr(L"Indeterminate", L"不定");
    else if (result.kind == Kind::Unsupported)
        text = Tr(L"Unsupported", L"不支援");
    SetWindowTextW(control, text);
}

void SetDerivativeResult(HWND control,
    const Mathematics::DerivativeResult& result)
{
    using Kind = Mathematics::DerivativeKind;
    if (result.kind == Kind::Finite)
        return SetAnalysisNumber(control, result.value);
    const wchar_t* text = L"—";
    if (result.kind == Kind::PositiveInfinity) text = L"+∞";
    else if (result.kind == Kind::NegativeInfinity) text = L"−∞";
    else if (result.kind == Kind::DoesNotExist)
        text = Tr(L"Does not exist", L"不存在");
    else if (result.kind == Kind::Undefined)
        text = Tr(L"Undefined", L"未定義");
    else if (result.kind == Kind::Unavailable)
        text = Tr(L"Unavailable", L"無法取得");
    SetWindowTextW(control, text);
}

void SetIntegralResult(HWND control,
    const Mathematics::IntegralResult& result)
{
    using Kind = Mathematics::IntegralResultKind;
    if (result.kind == Kind::Finite)
        return SetAnalysisNumber(control, result.value);
    const wchar_t* text = L"—";
    if (result.kind == Kind::PositiveInfinity) text = L"+∞";
    else if (result.kind == Kind::NegativeInfinity) text = L"−∞";
    else if (result.kind == Kind::DoesNotExist)
        text = Tr(L"Does not exist", L"不存在");
    else if (result.kind == Kind::Divergent)
        text = Tr(L"Divergent", L"發散");
    else if (result.kind == Kind::Undefined)
        text = Tr(L"Undefined", L"未定義");
    else if (result.kind == Kind::Indeterminate)
        text = Tr(L"Indeterminate", L"不定");
    else if (result.kind == Kind::Unsupported)
        text = Tr(L"Unsupported", L"不支援");
    SetWindowTextW(control, text);
}

std::wstring AnalysisNumberText(double value)
{
    if (!std::isfinite(value)) return L"—";
    wchar_t text[64]{};
    swprintf_s(text, L"%.10g", value);
    return text;
}

const wchar_t* RelationTypeText(
    const Mathematics::RelationProjectionContext& context)
{
    using Kind = Mathematics::RelationProjectionKind;
    switch (context.kind)
    {
    case Kind::ExplicitYFromX: return Tr(L"Explicit y = f(x)", L"顯式 y = f(x)");
    case Kind::ExplicitXFromY: return Tr(L"Explicit x = f(y)", L"顯式 x = f(y)");
    case Kind::PiecewiseYFromX: return Tr(L"Piecewise y = f(x)", L"分段 y = f(x)");
    case Kind::PiecewiseXFromY: return Tr(L"Piecewise x = f(y)", L"分段 x = f(y)");
    case Kind::Parametric2D: return Tr(L"Parametric relation", L"參數關係");
    case Kind::MultiBranchExplicit: return Tr(L"Multi-branch relation", L"多分支關係");
    case Kind::UnsupportedImplicit: return Tr(L"Implicit relation", L"隱式關係");
    default: return Tr(L"Unsupported relation", L"不支援的關係");
    }
}

const wchar_t* ProjectionText(
    const Mathematics::RelationProjectionContext& context)
{
    using Kind = Mathematics::RelationProjectionKind;
    switch (context.kind)
    {
    case Kind::ExplicitYFromX:
    case Kind::PiecewiseYFromX:
        return Tr(L"Cartesian Y from X", L"直角座標 Y 由 X 決定");
    case Kind::ExplicitXFromY:
    case Kind::PiecewiseXFromY:
        return Tr(L"Cartesian X from Y", L"直角座標 X 由 Y 決定");
    case Kind::Parametric2D:
        return Tr(L"Cartesian point from parameter t", L"直角座標點由參數 t 決定");
    case Kind::MultiBranchExplicit:
        return Tr(L"Multiple explicit branches", L"多條顯式分支");
    case Kind::UnsupportedImplicit:
        return Tr(L"Residual available; curve projection unavailable",
            L"可計算殘差；無法投影隱式曲線");
    default: return Tr(L"Projection unavailable", L"無法投影");
    }
}

const wchar_t* ContinuityText(Mathematics::ContinuityClassification value)
{
    using Kind = Mathematics::ContinuityClassification;
    switch (value)
    {
    case Kind::Continuous: return Tr(L"Continuous", L"連續");
    case Kind::Removable: return Tr(L"Removable discontinuity", L"可去不連續");
    case Kind::Jump: return Tr(L"Jump discontinuity", L"跳躍不連續");
    case Kind::Infinite: return Tr(L"Infinite discontinuity", L"無窮不連續");
    case Kind::Undefined: return Tr(L"Undefined", L"未定義");
    default: return Tr(L"Unclassified", L"未分類");
    }
}

std::wstring TangentText(const Mathematics::RelationTangentResult& tangent)
{
    using Kind = Mathematics::TangentKind;
    if (tangent.kind == Kind::None) return Tr(L"None", L"無");
    std::wstring text;
    if (tangent.kind == Kind::Horizontal) text = Tr(L"Horizontal", L"水平");
    else if (tangent.kind == Kind::Vertical) text = Tr(L"Vertical", L"垂直");
    else if (tangent.kind == Kind::OneSided) text = Tr(L"One-sided", L"單側");
    else text = Tr(L"Ordinary", L"一般");
    text += L"  (" + AnalysisNumberText(tangent.directionX) + L", " +
        AnalysisNumberText(tangent.directionY) + L")";
    return text;
}

void SetRelationAnalysisLabels(HWND window,
    const Mathematics::RelationProjectionContext& context)
{
    using Mapping = Mathematics::RelationAxisMapping;
    const bool yFromX = context.axisMapping == Mapping::IndependentToCartesianX;
    const bool xFromY = context.axisMapping == Mapping::IndependentToCartesianY;
    const bool parametric = context.axisMapping == Mapping::ParameterToCartesianPoint;
    SetWindowTextW(GetDlgItem(window, kSectionLabelBaseId + 2),
        yFromX ? Tr(L"X Domain", L"X 定義域") :
        xFromY ? Tr(L"Y Domain", L"Y 定義域") :
        parametric ? Tr(L"Parameter Range", L"參數範圍") :
        GetString(UIStringKey::Domain).data());
    SetWindowTextW(GetDlgItem(window, kFunctionAnalysisXId + 100),
        yFromX ? L"x" : xFromY ? L"y" : parametric ? L"t" :
        Tr(L"Analysis value", L"分析值"));
    SetWindowTextW(GetDlgItem(window, kFunctionValueResultId + 100),
        yFromX ? L"y(x)" : xFromY ? L"x(y)" : parametric ? L"(x(t), y(t))" :
        Tr(L"Value", L"值"));
    SetWindowTextW(GetDlgItem(window, kFunctionFirstResultId + 100),
        yFromX ? L"dy/dx" : xFromY ? L"dx/dy" : parametric ?
        L"(dx/dt, dy/dt)" : Tr(L"First Derivative", L"一階導數"));
    SetWindowTextW(GetDlgItem(window, kFunctionSecondResultId + 100),
        yFromX ? L"d²y/dx²" : xFromY ? L"d²x/dy²" :
        Tr(L"Second Derivative", L"二階導數"));
    SetWindowTextW(GetDlgItem(window, kFunctionLeftLimitId + 100),
        yFromX ? Tr(L"Left Limit (x)", L"左極限 (x)") :
        xFromY ? Tr(L"Left Limit (y)", L"左極限 (y)") :
        Tr(L"Left Limit", L"左極限"));
    SetWindowTextW(GetDlgItem(window, kFunctionRightLimitId + 100),
        yFromX ? Tr(L"Right Limit (x)", L"右極限 (x)") :
        xFromY ? Tr(L"Right Limit (y)", L"右極限 (y)") :
        Tr(L"Right Limit", L"右極限"));
    SetWindowTextW(GetDlgItem(window, kFunctionIntegralResultId + 100),
        yFromX ? L"∫ y dx" : xFromY ? L"∫ x dy" :
        Tr(L"Integral", L"積分"));
}

Mathematics::ParseRelationResult ResolveFunctionDocumentRelation(
    const FunctionEditorDocument& document)
{
    if (document.inputMode == FunctionInputMode::Expression)
        return Mathematics::ParseMathematicalRelation(document.expression);
    if (document.inputMode == FunctionInputMode::Piecewise)
        return Mathematics::BuildPiecewiseMathematicalRelation(
            document.piecewise, document.outputRange);
    return {};
}

void UpdateFunctionAnalysis(HWND window, PageState& state)
{
    if (state.populating ||
        state.context.editorTarget != Workflow::EditorTarget::Function) return;
    MathematicalAnalysisState candidate = state.values.functionAnalysis;
    const LRESULT source = SendDlgItemMessageW(window, kFunctionPointSourceId,
        CB_GETCURSEL, 0, 0);
    candidate.pointSource = source == 1 ? AnalysisParameterSource::Animation
                                        : AnalysisParameterSource::Manual;
    const LRESULT easing = SendDlgItemMessageW(window, kFunctionMotionEasingId,
        CB_GETCURSEL, 0, 0);
    if (easing != CB_ERR) candidate.animationEasing = static_cast<int>(easing);
    double progressPercent = candidate.animationProgress * 100.0;
    if (!GetNumber(GetDlgItem(window, kFunctionMotionProgressId),
        progressPercent)) progressPercent = candidate.animationProgress * 100.0;
    candidate.animationProgress = NormalizedProgress::FromPercent(
        progressPercent).value;
    candidate.integralUpperSource =
        state.values.functionAnalysis.integralUpperSource;
    if (candidate.pointSource == AnalysisParameterSource::Manual &&
        !GetNumber(GetDlgItem(window, kFunctionAnalysisXId), candidate.pointX))
    {
        SetAnalysisNumber(GetDlgItem(window, kFunctionValueResultId), std::nullopt);
        SetAnalysisNumber(GetDlgItem(window, kFunctionFirstResultId), std::nullopt);
        SetAnalysisNumber(GetDlgItem(window, kFunctionSecondResultId), std::nullopt);
        SetAnalysisNumber(GetDlgItem(window, kFunctionIntegralResultId), std::nullopt);
        return;
    }
    if (candidate.pointSource != AnalysisParameterSource::Manual &&
        (!GetNumber(GetDlgItem(window, kFunctionPointStartId),
            candidate.pointStart) ||
         !GetNumber(GetDlgItem(window, kFunctionPointEndId),
            candidate.pointEnd))) return;
    double xMinimum = 0.0;
    double xMaximum = 0.0;
    if (!GetNumber(GetDlgItem(window, kFunctionXMinId), xMinimum) ||
        !GetNumber(GetDlgItem(window, kFunctionXMaxId), xMaximum)) return;
    if (candidate.integralEnabled &&
        (!GetNumber(GetDlgItem(window, kFunctionIntegralAId),
            candidate.integralA) ||
         (candidate.integralUpperSource == AnalysisParameterSource::Manual &&
          !GetNumber(GetDlgItem(window, kFunctionIntegralBId),
            candidate.integralB)) ||
         (candidate.integralUpperSource != AnalysisParameterSource::Manual &&
          (!GetNumber(GetDlgItem(window, kFunctionIntegralUpperStartId),
              candidate.integralUpperStart) ||
           !GetNumber(GetDlgItem(window, kFunctionIntegralUpperEndId),
              candidate.integralUpperEnd)))))
    {
        SetAnalysisNumber(GetDlgItem(window, kFunctionIntegralResultId),
            std::nullopt);
        return;
    }
    const LRESULT decompositionMode = SendDlgItemMessageW(window,
        kIntegralDecompositionModeId, CB_GETCURSEL, 0, 0);
    if (decompositionMode != CB_ERR)
        candidate.integralDecompositionMode = static_cast<
            Mathematics::IntegralDecompositionMode>((std::clamp)(
                static_cast<int>(decompositionMode), 0, 2));
    if (!ParseOptionalValues(GetDlgItem(window, kIntegralManualSplitsId),
            candidate.integralManualSplitPoints))
    {
        SetWindowTextW(GetDlgItem(window, kIntegralSegmentsId),
            Tr(L"Manual split points are invalid.",
                L"手動分割點無效。"));
        return;
    }
    const auto relation = ResolveFunctionDocumentRelation(
        state.values.functionDocument);
    if (!relation.valid)
    {
        SetWindowTextW(GetDlgItem(window, kFunctionRelationTypeId),
            Tr(L"Invalid relation", L"無效關係"));
        SetWindowTextW(GetDlgItem(window, kFunctionProjectionId),
            Tr(L"Parser failure", L"剖析失敗"));
        SetAnalysisNumber(GetDlgItem(window, kFunctionValueResultId), std::nullopt);
        SetAnalysisNumber(GetDlgItem(window, kFunctionLeftLimitId), std::nullopt);
        SetAnalysisNumber(GetDlgItem(window, kFunctionRightLimitId), std::nullopt);
        SetWindowTextW(GetDlgItem(window, kFunctionContinuityId), L"—");
        SetWindowTextW(GetDlgItem(window, kFunctionTangentResultId), L"—");
        SetAnalysisNumber(GetDlgItem(window, kFunctionFirstResultId), std::nullopt);
        SetAnalysisNumber(GetDlgItem(window, kFunctionSecondResultId), std::nullopt);
        SetAnalysisNumber(GetDlgItem(window, kFunctionIntegralResultId), std::nullopt);
        return;
    }
    const auto projection = Mathematics::ResolveRelationProjectionContext(
        relation.relation);
    SetRelationAnalysisLabels(window, projection);
    SetWindowTextW(GetDlgItem(window, kFunctionRelationTypeId),
        RelationTypeText(projection));
    SetWindowTextW(GetDlgItem(window, kFunctionProjectionId),
        ProjectionText(projection));
    if (candidate.pointSource == AnalysisParameterSource::Manual)
    {
        if (!SetAnalysisPoint(candidate, candidate.pointX, xMinimum, xMaximum,
            AnalysisParameterSource::Manual)) return;
    }
    else
    {
        const auto resolved = ResolveAnimatedAnalysisState(candidate,
            xMinimum, xMaximum);
        if (!resolved) return;
        candidate = resolved->state;
    }
    state.values.functionAnalysis = candidate;
    state.populating = true;
    SetNumber(GetDlgItem(window, kFunctionAnalysisXId), candidate.pointX, 12);
    SetNumber(GetDlgItem(window, kFunctionIntegralBId), candidate.integralB, 12);
    SetNumber(GetDlgItem(window, kFunctionMotionProgressId),
        candidate.animationProgress * 100.0, 6);
    SendDlgItemMessageW(window, kFunctionMotionSliderId, TBM_SETPOS, TRUE,
        static_cast<LPARAM>(std::lround(candidate.animationProgress * 100.0)));
    state.populating = false;
    const auto typed = Mathematics::AnalyzeRelationPoint(relation.relation,
        candidate.pointX, xMinimum, xMaximum);
    if (typed.projection.kind ==
        Mathematics::RelationProjectionKind::Parametric2D)
    {
        SetWindowTextW(GetDlgItem(window, kFunctionValueResultId),
            typed.pointDefined ? (L"(" + AnalysisNumberText(typed.pointX) +
                L", " + AnalysisNumberText(typed.pointY) + L")").c_str() : L"—");
        SetWindowTextW(GetDlgItem(window, kFunctionFirstResultId),
            candidate.firstDerivativeEnabled &&
                typed.parametricDx.kind == Mathematics::DerivativeKind::Finite &&
                typed.parametricDy.kind == Mathematics::DerivativeKind::Finite ?
                (L"(" + AnalysisNumberText(typed.parametricDx.value) + L", " +
                    AnalysisNumberText(typed.parametricDy.value) + L")").c_str() : L"—");
        SetWindowTextW(GetDlgItem(window, kFunctionLeftLimitId),
            Tr(L"Not applicable", L"不適用"));
        SetWindowTextW(GetDlgItem(window, kFunctionRightLimitId),
            Tr(L"Not applicable", L"不適用"));
        SetWindowTextW(GetDlgItem(window, kFunctionContinuityId),
            Tr(L"Parameter point", L"參數點"));
        SetWindowTextW(GetDlgItem(window, kFunctionSecondResultId),
            Tr(L"Unavailable", L"不可用"));
    }
    else if (typed.projection.kind ==
        Mathematics::RelationProjectionKind::MultiBranchExplicit)
    {
        SetWindowTextW(GetDlgItem(window, kFunctionValueResultId),
            typed.branchValues.size() > 1 ?
                Tr(L"Multiple branch values", L"多個分支值") :
                typed.branchValues.size() == 1 ?
                    AnalysisNumberText(typed.branchValues.front()).c_str() : L"—");
        SetWindowTextW(GetDlgItem(window, kFunctionLeftLimitId), L"—");
        SetWindowTextW(GetDlgItem(window, kFunctionRightLimitId), L"—");
        SetWindowTextW(GetDlgItem(window, kFunctionContinuityId),
            Tr(L"Per-branch analysis required", L"需逐分支分析"));
        SetWindowTextW(GetDlgItem(window, kFunctionFirstResultId),
            Tr(L"Unsupported", L"不支援"));
        SetWindowTextW(GetDlgItem(window, kFunctionSecondResultId),
            Tr(L"Unsupported", L"不支援"));
    }
    else
    {
        SetExtendedResult(GetDlgItem(window, kFunctionValueResultId),
            typed.functionValue);
        SetExtendedResult(GetDlgItem(window, kFunctionLeftLimitId),
            typed.leftLimit);
        SetExtendedResult(GetDlgItem(window, kFunctionRightLimitId),
            typed.rightLimit);
        SetWindowTextW(GetDlgItem(window, kFunctionContinuityId),
            ContinuityText(typed.continuity));
        if (candidate.firstDerivativeEnabled)
            SetDerivativeResult(GetDlgItem(window, kFunctionFirstResultId),
                typed.derivative);
        else SetAnalysisNumber(GetDlgItem(window, kFunctionFirstResultId),
            std::nullopt);
        if (candidate.secondDerivativeEnabled)
            SetDerivativeResult(GetDlgItem(window, kFunctionSecondResultId),
                typed.secondDerivative);
        else SetAnalysisNumber(GetDlgItem(window, kFunctionSecondResultId),
            std::nullopt);
    }
    SetWindowTextW(GetDlgItem(window, kFunctionTangentResultId),
        TangentText(typed.tangent).c_str());
    if (candidate.integralEnabled && projection.integralSupported)
    {
        const Mathematics::IntegralDecompositionResult decomposition =
            Mathematics::DecomposeIntegral(relation.relation,
                {candidate.integralA, candidate.integralB,
                 candidate.integralDecompositionMode,
                 candidate.integralManualSplitPoints});
        SetIntegralResult(GetDlgItem(window, kFunctionIntegralResultId),
            decomposition.total);
        std::wostringstream summary;
        summary << Tr(L"Segments: ", L"區段：")
            << decomposition.segments.size();
        for (const auto& segment : decomposition.segments)
        {
            summary << L"\r\n[" << segment.start << L", " << segment.end
                << L"] ";
            if (segment.integral.kind ==
                Mathematics::IntegralResultKind::Finite)
                summary << segment.integral.value;
            else if (segment.integral.kind ==
                Mathematics::IntegralResultKind::PositiveInfinity)
                summary << L"+Infinity";
            else if (segment.integral.kind ==
                Mathematics::IntegralResultKind::NegativeInfinity)
                summary << L"-Infinity";
            else if (segment.integral.kind ==
                Mathematics::IntegralResultKind::Divergent)
                summary << L"Divergent";
            else summary << L"Undefined";
        }
        SetWindowTextW(GetDlgItem(window, kIntegralSegmentsId),
            summary.str().c_str());
        InvalidateRect(GetDlgItem(window, kIntegralParameterTrackId), nullptr,
            FALSE);
    }
    else if (candidate.integralEnabled)
        SetWindowTextW(GetDlgItem(window, kFunctionIntegralResultId),
            Tr(L"Not available for this projection",
                L"此投影不支援積分"));
    else
    {
        SetAnalysisNumber(GetDlgItem(window, kFunctionIntegralResultId),
            std::nullopt);
        SetWindowTextW(GetDlgItem(window, kIntegralSegmentsId), L"");
        InvalidateRect(GetDlgItem(window, kIntegralParameterTrackId), nullptr,
            FALSE);
    }
    InvalidateRect(GetDlgItem(window, kPreviewSurfaceId), nullptr, FALSE);
}

std::wstring ColorText(std::uint32_t color)
{
    wchar_t text[16]{};
    swprintf_s(text, L"#%06X", color & 0x00FFFFFFu);
    return text;
}

bool ParseColor(HWND control, std::uint32_t& color)
{
    wchar_t text[32]{};
    GetWindowTextW(control, text, static_cast<int>(std::size(text)));
    const wchar_t* begin = text;
    if (*begin == L'#') ++begin;
    wchar_t* end = nullptr;
    const unsigned long parsed = std::wcstoul(begin, &end, 16);
    if (end == begin || *end || parsed > 0xFFFFFFul) return false;
    color = static_cast<std::uint32_t>(parsed);
    return true;
}

COLORREF ColorRefFromTypedColor(std::uint32_t color) noexcept
{
    return static_cast<COLORREF>(
        Workflow::WorkspaceUI::ColorRefFromTypedRgb(color));
}

std::uint32_t TypedColorFromColorRef(COLORREF color) noexcept
{
    return Workflow::WorkspaceUI::TypedRgbFromColorRef(
        static_cast<std::uint32_t>(color));
}

bool ChooseTypedColor(HWND owner, std::uint32_t current,
    std::uint32_t& result)
{
    static COLORREF customColors[16]{};
    CHOOSECOLORW picker{sizeof(picker)};
    picker.hwndOwner = owner;
    picker.rgbResult = ColorRefFromTypedColor(current);
    picker.lpCustColors = customColors;
    picker.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (!ChooseColorW(&picker)) return false;
    result = TypedColorFromColorRef(picker.rgbResult);
    return true;
}

std::wstring ValuesText(const std::vector<double>& values)
{
    std::wostringstream stream;
    stream.precision(12);
    for (std::size_t index = 0; index < values.size(); ++index)
    {
        if (index) stream << L"\r\n";
        stream << values[index];
    }
    return stream.str();
}

bool ParseValues(HWND control, std::vector<double>& values)
{
    const int length = GetWindowTextLengthW(control);
    std::wstring text(static_cast<std::size_t>((std::max)(length, 0)) + 1, L'\0');
    if (length > 0) GetWindowTextW(control, text.data(), length + 1);
    text.resize(static_cast<std::size_t>((std::max)(length, 0)));
    for (wchar_t& c : text)
        if (c == L',' || c == L';' || c == L'\t') c = L' ';
    std::wistringstream stream(text);
    std::vector<double> parsed;
    double value = 0.0;
    while (stream >> value)
    {
        if (!std::isfinite(value)) return false;
        parsed.push_back(value);
    }
    if (!stream.eof() || parsed.empty()) return false;
    values = std::move(parsed);
    return true;
}

bool ParseOptionalValues(HWND control, std::vector<double>& values)
{
    const int length = GetWindowTextLengthW(control);
    std::wstring text(static_cast<std::size_t>((std::max)(length, 0)) + 1,
        L'\0');
    if (length > 0) GetWindowTextW(control, text.data(), length + 1);
    text.resize(static_cast<std::size_t>((std::max)(length, 0)));
    if (text.find_first_not_of(L" \t\r\n,;") == std::wstring::npos)
    {
        values.clear();
        return true;
    }
    return ParseValues(control, values);
}

std::wstring ControlText(HWND control)
{
    const int length = GetWindowTextLengthW(control);
    std::wstring result(static_cast<std::size_t>((std::max)(length, 0)) + 1, L'\0');
    if (length > 0) GetWindowTextW(control, result.data(), length + 1);
    result.resize(static_cast<std::size_t>((std::max)(length, 0)));
    return result;
}

HWND ActiveMathExpressionControl(HWND window, const PageState& state)
{
    switch (state.activeMathExpressionTarget)
    {
    case MathExpressionTarget::FunctionExpression:
        return GetDlgItem(window, kMatrixFunctionExpressionId);
    case MathExpressionTarget::Matrix11: return GetDlgItem(window, kMatrixAId);
    case MathExpressionTarget::Matrix12: return GetDlgItem(window, kMatrixBId);
    case MathExpressionTarget::Matrix21: return GetDlgItem(window, kMatrixCId);
    case MathExpressionTarget::Matrix22: return GetDlgItem(window, kMatrixDId);
    default: return nullptr;
    }
}

void RefreshMathPadTarget(HWND window, PageState& state)
{
    const auto buttons = FunctionMathPadButtons();
    for (std::size_t index = 0; index < buttons.size(); ++index)
        EnableWindow(GetDlgItem(window, kMatrixMathPadFirstId +
            static_cast<int>(index)), IsMathPadActionAllowed(
                state.activeMathExpressionTarget, buttons[index]));
}

void ApplySharedMathPadAction(HWND window, PageState& state,
    const MathPadButtonDefinition& button)
{
    HWND target = ActiveMathExpressionControl(window, state);
    if (!target || !IsMathPadActionAllowed(state.activeMathExpressionTarget,
            button)) return;
    DWORD start = 0, end = 0;
    SendMessageW(target, EM_GETSEL, reinterpret_cast<WPARAM>(&start),
        reinterpret_cast<LPARAM>(&end));
    const auto result = ApplyMathPadAction(ControlText(target), start, end,
        {button.kind, std::wstring(button.token)});
    SetWindowTextW(target, result.text.c_str());
    SendMessageW(target, EM_SETSEL, result.selectionStart,
        result.selectionEnd);
    SetFocus(target);
}

LRESULT CALLBACK WorkflowFunctionPreviewSubclass(HWND preview, UINT message,
    WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    HWND window = GetParent(preview);
    PageState* state = State(window);
    const auto updatePoint = [&]()
    {
        if (!state || !state->values.functionPreviewInteractionValid) return;
        const double clientX = static_cast<double>(
            static_cast<short>(LOWORD(lParam)));
        const double clientY = static_cast<double>(
            static_cast<short>(HIWORD(lParam)));
        const bool independentY = state->values.functionPreviewProjection ==
            Mathematics::RelationProjectionKind::ExplicitXFromY ||
            state->values.functionPreviewProjection ==
                Mathematics::RelationProjectionKind::PiecewiseXFromY;
        const auto independent = independentY ?
            Workflow::PreviewClientYToMathematicalY(clientY,
                state->values.functionPreviewPlot,
                state->values.functionPreviewYMinimum,
                state->values.functionPreviewYMaximum) :
            Workflow::PreviewClientXToMathematicalX(clientX,
                state->values.functionPreviewPlot,
                state->values.functionPreviewXMinimum,
                state->values.functionPreviewXMaximum);
        if (!independent) return;
        const double minimum = state->values.functionPreviewIndependentMinimum;
        const double maximum = state->values.functionPreviewIndependentMaximum;
        if (!SetAnalysisPoint(state->values.functionAnalysis, *independent,
            minimum, maximum,
            AnalysisParameterSource::Manual)) return;
        state->populating = true;
        SendDlgItemMessageW(window, kFunctionPointSourceId, CB_SETCURSEL,
            0, 0);
        SetNumber(GetDlgItem(window, kFunctionAnalysisXId), *independent, 12);
        state->populating = false;
        UpdateContextualControls(window, *state);
        UpdateFunctionAnalysis(window, *state);
    };
    switch (message)
    {
    case WM_LBUTTONDOWN:
        if (state && state->context.editorTarget == Workflow::EditorTarget::Function)
        {
            SetCapture(preview);
            updatePoint();
            return 0;
        }
        break;
    case WM_MOUSEMOVE:
        if (GetCapture() == preview && (wParam & MK_LBUTTON))
        {
            updatePoint();
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (GetCapture() == preview)
        {
            updatePoint();
            ReleaseCapture();
            return 0;
        }
        break;
    case WM_ERASEBKGND:
        // The parent owner-draw handler presents a complete buffered frame.
        // Erasing this child first exposed a background-only frame while the
        // analysis point was dragged.
        return 1;
    case WM_NCDESTROY:
        RemoveWindowSubclass(preview, WorkflowFunctionPreviewSubclass, 1);
        break;
    }
    return DefSubclassProc(preview, message, wParam, lParam);
}

std::optional<Mathematics::ParameterTrackRange> IntegralTrackRange(
    HWND window)
{
    double minimum = 0.0;
    double maximum = 0.0;
    if (!GetNumber(GetDlgItem(window, kFunctionXMinId), minimum) ||
        !GetNumber(GetDlgItem(window, kFunctionXMaxId), maximum) ||
        !(minimum < maximum)) return std::nullopt;
    return Mathematics::ParameterTrackRange{minimum, maximum,
        FunctionExpression::VariableIdentifier::X};
}

std::optional<double> IntegralTrackValueFromClientX(HWND track, HWND window,
    int clientX)
{
    const auto range = IntegralTrackRange(window);
    if (!range) return std::nullopt;
    RECT client{};
    GetClientRect(track, &client);
    const double start = static_cast<double>(Scale(window, 12));
    const double end = static_cast<double>((std::max)(
        static_cast<int>(client.right) - Scale(window, 12),
        Scale(window, 13)));
    const double clamped = (std::clamp)(static_cast<double>(clientX),
        start, end);
    return Mathematics::MapScreenToParameter(*range, clamped, start, end);
}

void SynchronizeIntegralTrackDraft(HWND window, PageState& state,
    double value, int handle)
{
    if (handle == 1) state.values.functionAnalysis.integralA = value;
    else if (handle == 2) state.values.functionAnalysis.integralB = value;
    else return;
    state.populating = true;
    SetNumber(GetDlgItem(window, handle == 1 ? kFunctionIntegralAId :
        kFunctionIntegralBId), value, 12);
    state.populating = false;
    UpdateFunctionAnalysis(window, state);
}

void AddIntegralTrackMarker(HWND window, PageState& state, double value)
{
    Mathematics::MathematicalParameterTrack track;
    const auto range = IntegralTrackRange(window);
    if (!range) return;
    track.range = *range;
    std::size_t ordinal = 1;
    for (double marker : state.values.functionAnalysis.integralManualSplitPoints)
        track.markers.push_back({"manual.existing." +
            std::to_string(ordinal++), marker,
            Mathematics::ParameterMarkerKind::ManualSplit, true});
    if (!Mathematics::AddManualSplitMarker(track, value)) return;
    state.values.functionAnalysis.integralManualSplitPoints =
        Mathematics::OrderedParameterMarkers(track);
    std::wostringstream text;
    for (std::size_t index = 0;
        index < state.values.functionAnalysis.integralManualSplitPoints.size();
        ++index)
    {
        if (index) text << L", ";
        text << std::setprecision(12)
            << state.values.functionAnalysis.integralManualSplitPoints[index];
    }
    state.populating = true;
    SetWindowTextW(GetDlgItem(window, kIntegralManualSplitsId),
        text.str().c_str());
    SendDlgItemMessageW(window, kIntegralDecompositionModeId, CB_SETCURSEL,
        static_cast<int>(Mathematics::IntegralDecompositionMode::Manual), 0);
    state.populating = false;
    UpdateFunctionAnalysis(window, state);
}

void RemoveNearestIntegralTrackMarker(HWND track, HWND window,
    PageState& state, int clientX)
{
    const auto range = IntegralTrackRange(window);
    if (!range) return;
    RECT client{};
    GetClientRect(track, &client);
    const double start = static_cast<double>(Scale(window, 12));
    const double end = static_cast<double>((std::max)(
        static_cast<int>(client.right) - Scale(window, 12),
        Scale(window, 13)));
    const double tolerance = static_cast<double>(Scale(window, 9));
    auto& markers = state.values.functionAnalysis.integralManualSplitPoints;
    auto nearest = markers.end();
    double nearestDistance = tolerance;
    for (auto item = markers.begin(); item != markers.end(); ++item)
    {
        const auto screen = Mathematics::MapParameterToScreen(*range, *item,
            start, end);
        if (!screen) continue;
        const double distance = std::abs(*screen - clientX);
        if (distance <= nearestDistance)
        {
            nearest = item;
            nearestDistance = distance;
        }
    }
    if (nearest == markers.end()) return;
    markers.erase(nearest);
    std::wostringstream text;
    for (std::size_t index = 0; index < markers.size(); ++index)
    {
        if (index) text << L", ";
        text << std::setprecision(12) << markers[index];
    }
    state.populating = true;
    SetWindowTextW(GetDlgItem(window, kIntegralManualSplitsId),
        text.str().c_str());
    state.populating = false;
    UpdateFunctionAnalysis(window, state);
}

LRESULT CALLBACK IntegralParameterTrackSubclass(HWND track, UINT message,
    WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    HWND window = GetParent(track);
    PageState* state = State(window);
    const int clientX = static_cast<short>(LOWORD(lParam));
    switch (message)
    {
    case WM_LBUTTONDOWN:
        if (!state) break;
        if ((wParam & MK_SHIFT) != 0)
        {
            if (const auto value = IntegralTrackValueFromClientX(track,
                window, clientX)) AddIntegralTrackMarker(window, *state, *value);
            return 0;
        }
        {
            const auto range = IntegralTrackRange(window);
            double startValue = 0.0;
            double endValue = 0.0;
            RECT client{};
            GetClientRect(track, &client);
            if (!range || !GetNumber(GetDlgItem(window, kFunctionIntegralAId),
                    startValue) ||
                !GetNumber(GetDlgItem(window, kFunctionIntegralBId), endValue))
                return 0;
            const double screenStart = static_cast<double>(Scale(window, 12));
            const double screenEnd = static_cast<double>((std::max)(
                static_cast<int>(client.right) - Scale(window, 12),
                Scale(window, 13)));
            const auto startX = Mathematics::MapParameterToScreen(*range,
                startValue, screenStart, screenEnd);
            const auto endX = Mathematics::MapParameterToScreen(*range,
                endValue, screenStart, screenEnd);
            if (!startX || !endX) return 0;
            state->parameterTrackDragHandle =
                std::abs(*startX - clientX) <= std::abs(*endX - clientX)
                    ? 1 : 2;
            SetCapture(track);
            if (const auto value = IntegralTrackValueFromClientX(track,
                window, clientX)) SynchronizeIntegralTrackDraft(window,
                    *state, *value, state->parameterTrackDragHandle);
            return 0;
        }
    case WM_MOUSEMOVE:
        if (state && GetCapture() == track &&
            state->parameterTrackDragHandle != 0 && (wParam & MK_LBUTTON))
        {
            if (const auto value = IntegralTrackValueFromClientX(track,
                window, clientX)) SynchronizeIntegralTrackDraft(window,
                    *state, *value, state->parameterTrackDragHandle);
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (state && GetCapture() == track)
        {
            if (const auto value = IntegralTrackValueFromClientX(track,
                window, clientX)) SynchronizeIntegralTrackDraft(window,
                    *state, *value, state->parameterTrackDragHandle);
            state->parameterTrackDragHandle = 0;
            ReleaseCapture();
            return 0;
        }
        break;
    case WM_RBUTTONDOWN:
        if (state)
        {
            RemoveNearestIntegralTrackMarker(track, window, *state, clientX);
            return 0;
        }
        break;
    case WM_NCDESTROY:
        RemoveWindowSubclass(track, IntegralParameterTrackSubclass, 1);
        break;
    }
    return DefSubclassProc(track, message, wParam, lParam);
}

const wchar_t* PageTitle(Workflow::EditorTarget target)
{
    switch (target)
    {
    case Workflow::EditorTarget::Data: return Tr(L"Data", L"資料");
    case Workflow::EditorTarget::Chart: return Tr(L"Chart", L"圖表");
    case Workflow::EditorTarget::Function: return Tr(L"Function", L"函數");
    case Workflow::EditorTarget::Style: return Tr(L"Style", L"樣式");
    case Workflow::EditorTarget::Animation: return Tr(L"Animation", L"動畫");
    case Workflow::EditorTarget::Analysis:
        return Tr(L"Statistical Analysis", L"統計分析");
    case Workflow::EditorTarget::RelationSampling:
        return Tr(L"Relation Sampling", L"關係取樣");
    case Workflow::EditorTarget::Transition:
        return Tr(L"Transition", L"轉場");
    default: return L"";
    }
}

const wchar_t* ResolutionMessage(Workflow::ProjectionPageStatus status)
{
    switch (status)
    {
    case Workflow::ProjectionPageStatus::Missing:
        return Tr(L"No chart is connected. Connect a chart or visual output to edit this node.",
            L"尚未連接圖表。將圖表或視覺輸出連接到此節點後即可編輯。");
    case Workflow::ProjectionPageStatus::Ambiguous:
        return Tr(L"Multiple usable visuals were detected. Multi-target editing will be available in a later feature.",
            L"偵測到多個可用視覺。多目標編輯將於後續功能提供。");
    case Workflow::ProjectionPageStatus::Cycle:
        return Tr(L"This visual flow cannot be resolved. Check its connections.",
            L"無法解析此視覺流程，請檢查連線。");
    case Workflow::ProjectionPageStatus::InvalidType:
        return Tr(L"The current connection does not provide editable visual content.",
            L"目前連線無法提供可編輯的視覺內容。");
    default: return L"";
    }
}

void AddComboItems(HWND combo, std::initializer_list<const wchar_t*> items)
{
    for (const wchar_t* item : items)
        SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
}

void AddTypedComboItem(HWND combo, const wchar_t* label, std::intptr_t value)
{
    const LRESULT item = SendMessageW(combo, CB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(label));
    if (item != CB_ERR && item != CB_ERRSPACE)
        SendMessageW(combo, CB_SETITEMDATA, static_cast<WPARAM>(item),
            static_cast<LPARAM>(value));
}

int SelectedTypedComboValue(HWND combo) noexcept
{
    const LRESULT selection = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (selection == CB_ERR) return -1;
    const LRESULT value = SendMessageW(combo, CB_GETITEMDATA,
        static_cast<WPARAM>(selection), 0);
    return value == CB_ERR ? -1 : static_cast<int>(value);
}

void AddAnimationMode(HWND combo, const wchar_t* label, int hostMode)
{
    const LRESULT item = SendMessageW(combo, CB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(label));
    if (item != CB_ERR && item != CB_ERRSPACE)
        SendMessageW(combo, CB_SETITEMDATA, static_cast<WPARAM>(item), hostMode);
}

void SelectComboItemData(HWND combo, int value)
{
    const LRESULT count = SendMessageW(combo, CB_GETCOUNT, 0, 0);
    for (LRESULT index = 0; index < count; ++index)
        if (SendMessageW(combo, CB_GETITEMDATA, index, 0) == value)
        {
            SendMessageW(combo, CB_SETCURSEL, index, 0);
            return;
        }
    SendMessageW(combo, CB_SETCURSEL, 0, 0);
}

int SelectedComboItemData(HWND combo)
{
    const LRESULT selected = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (selected == CB_ERR) return -1;
    const LRESULT value = SendMessageW(combo, CB_GETITEMDATA, selected, 0);
    return value == CB_ERR ? -1 : static_cast<int>(value);
}

Mathematics::MatrixTransformationStep* SelectedMatrixSequenceStep(
    WorkflowProjectionPageValues& values) noexcept
{
    auto& steps = values.matrixTransformationSequence.steps;
    auto found = std::find_if(steps.begin(), steps.end(), [&](const auto& step) {
        return step.id == values.matrixSelectedStepId;
    });
    return found == steps.end() ? nullptr : &*found;
}

const Mathematics::MatrixTransformationStep* SelectedMatrixSequenceStep(
    const WorkflowProjectionPageValues& values) noexcept
{
    const auto& steps = values.matrixTransformationSequence.steps;
    const auto found = std::find_if(steps.begin(), steps.end(),
        [&](const auto& step) { return step.id == values.matrixSelectedStepId; });
    return found == steps.end() ? nullptr : &*found;
}

void LoadMatrixStepFields(WorkflowProjectionPageValues& values,
    const Mathematics::MatrixTransformationStep& step)
{
    values.matrixTransformationSource = static_cast<int>(step.operation.source);
    values.matrixA = step.operation.customTarget.a;
    values.matrixB = step.operation.customTarget.b;
    values.matrixC = step.operation.customTarget.c;
    values.matrixD = step.operation.customTarget.d;
    const auto expressions = step.operation.customExpressionsEnabled
        ? step.operation.customExpressions
        : Mathematics::MatrixExpression2x2{
            NumberExpression(values.matrixA), NumberExpression(values.matrixB),
            NumberExpression(values.matrixC), NumberExpression(values.matrixD)};
    values.matrixExpressionA = expressions.a;
    values.matrixExpressionB = expressions.b;
    values.matrixExpressionC = expressions.c;
    values.matrixExpressionD = expressions.d;
    values.matrixRotationDegrees = step.operation.rotationDegrees;
    values.matrixScaleX = step.operation.scaleX;
    values.matrixScaleY = step.operation.scaleY;
    values.matrixShearAxis = static_cast<int>(step.operation.shearAxis);
    values.matrixShearFactor = step.operation.shearFactor;
    values.matrixReflectionAxis = static_cast<int>(step.operation.reflectionAxis);
}

std::wstring MatrixStepLabel(std::size_t index,
    const Mathematics::MatrixTransformationStep& step,
    Mathematics::MatrixTransformationStepId activeStepId)
{
    static constexpr const wchar_t* names[]{L"Custom", L"Rotation", L"Scale",
        L"Shear", L"Reflection", L"Connected"};
    const auto source = static_cast<std::size_t>(step.operation.source);
    std::wostringstream text;
    text << (step.id==activeStepId?L"> ":L"  ") << (index + 1) << L". "
        << (source < std::size(names) ? names[source] : L"Invalid")
        << L"  " << step.durationSeconds << L"s";
    if (!step.enabled) text << Tr(L"  (disabled)", L"  (停用)");
    return text.str();
}

void PopulateMatrixSequenceList(HWND list,
    WorkflowProjectionPageValues& values)
{
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    if (!SelectedMatrixSequenceStep(values) &&
        !values.matrixTransformationSequence.steps.empty())
        values.matrixSelectedStepId =
            values.matrixTransformationSequence.steps.front().id;
    for (std::size_t index = 0;
        index < values.matrixTransformationSequence.steps.size(); ++index)
    {
        const auto& step = values.matrixTransformationSequence.steps[index];
        const auto label = MatrixStepLabel(index, step,values.matrixActiveStepId);
        const LRESULT item = SendMessageW(list, LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(label.c_str()));
        if (item != LB_ERR && item != LB_ERRSPACE)
        {
            SendMessageW(list, LB_SETITEMDATA, static_cast<WPARAM>(item),
                static_cast<LPARAM>(step.id));
            if (step.id == values.matrixSelectedStepId)
                SendMessageW(list, LB_SETCURSEL, item, 0);
        }
    }
}

void RefreshMatrixSequenceSelectionControls(HWND window, PageState& state)
{
    state.populating=true;
    PopulateMatrixSequenceList(GetDlgItem(window,kMatrixSequenceListId),
        state.values);
    if(const auto* step=SelectedMatrixSequenceStep(state.values))
    {
        LoadMatrixStepFields(state.values,*step);
        SelectComboItemData(GetDlgItem(window,kMatrixTransformSourceId),
            state.values.matrixTransformationSource);
        SetWindowTextW(GetDlgItem(window,kMatrixAId),
            state.values.matrixExpressionA.c_str());
        SetWindowTextW(GetDlgItem(window,kMatrixBId),
            state.values.matrixExpressionB.c_str());
        SetWindowTextW(GetDlgItem(window,kMatrixCId),
            state.values.matrixExpressionC.c_str());
        SetWindowTextW(GetDlgItem(window,kMatrixDId),
            state.values.matrixExpressionD.c_str());
        SetNumber(GetDlgItem(window,kMatrixRotationId),
            state.values.matrixRotationDegrees,6);
        SetNumber(GetDlgItem(window,kMatrixScaleXId),state.values.matrixScaleX,6);
        SetNumber(GetDlgItem(window,kMatrixScaleYId),state.values.matrixScaleY,6);
        SelectComboItemData(GetDlgItem(window,kMatrixShearAxisId),
            state.values.matrixShearAxis);
        SetNumber(GetDlgItem(window,kMatrixShearFactorId),
            state.values.matrixShearFactor,6);
        SelectComboItemData(GetDlgItem(window,kMatrixReflectionAxisId),
            state.values.matrixReflectionAxis);
        SendDlgItemMessageW(window,kMatrixSequenceEnabledId,BM_SETCHECK,
            step->enabled?BST_CHECKED:BST_UNCHECKED,0);
        SetNumber(GetDlgItem(window,kMatrixSequenceDurationId),
            step->durationSeconds,6);
        SelectComboItemData(GetDlgItem(window,kMatrixSequenceEasingId),
            step->easing);
    }
    state.populating=false;
    UpdateContextualControls(window,state);
    Layout(window,state);
}

Mathematics::MatrixCalculationOperation* SelectedCalculationOperation(
    WorkflowProjectionPageValues& values) noexcept
{
    auto& operations = values.matrixCalculationSequence.operations;
    const auto found = std::find_if(operations.begin(), operations.end(),
        [&](const auto& operation) {
            return operation.id == values.matrixCalculationSelectedOperationId;
        });
    return found == operations.end() ? nullptr : &*found;
}

const Mathematics::MatrixCalculationOperation* SelectedCalculationOperation(
    const WorkflowProjectionPageValues& values) noexcept
{
    const auto& operations = values.matrixCalculationSequence.operations;
    const auto found = std::find_if(operations.begin(), operations.end(),
        [&](const auto& operation) {
            return operation.id == values.matrixCalculationSelectedOperationId;
        });
    return found == operations.end() ? nullptr : &*found;
}

void SetCalculationMatrixGrid(HWND window,int base,
    const MatrixData& matrix)
{
    for(std::size_t row=0;row<4;++row)
        for(std::size_t column=0;column<4;++column)
        {
            const int id=base+static_cast<int>(row*4+column);
            const auto value=matrix.ValueAt(row,column);
            SetWindowTextW(GetDlgItem(window,id),value
                ? Mathematics::FormatCalculationNumber(*value).c_str():L"");
        }
}

MatrixData ResizeCalculationMatrix(
    const MatrixData& source,std::size_t rows,
    std::size_t columns)
{
    std::vector<double> values(rows*columns,0.0);
    for(std::size_t row=0;row<(std::min)(rows,source.Rows());++row)
        for(std::size_t column=0;
            column<(std::min)(columns,source.Columns());++column)
            values[row*columns+column]=*source.ValueAt(row,column);
    return MatrixData(rows,columns,std::move(values));
}

void LoadCalculationOperationFields(WorkflowProjectionPageValues& values,
    const Mathematics::MatrixCalculationOperation& operation)
{
    const auto& matrix = operation.type == Mathematics::
            MatrixCalculationOperationType::MatrixVectorMultiply
        ? operation.matrixVector.matrix : operation.matrixMatrix.matrixA;
    if (matrix.Rows() == 2 && matrix.Columns() == 2)
    {
        values.matrixA = *matrix.ValueAt(0, 0);
        values.matrixB = *matrix.ValueAt(0, 1);
        values.matrixC = *matrix.ValueAt(1, 0);
        values.matrixD = *matrix.ValueAt(1, 1);
        values.matrixExpressionA = Mathematics::FormatCalculationNumber(values.matrixA);
        values.matrixExpressionB = Mathematics::FormatCalculationNumber(values.matrixB);
        values.matrixExpressionC = Mathematics::FormatCalculationNumber(values.matrixC);
        values.matrixExpressionD = Mathematics::FormatCalculationNumber(values.matrixD);
    }
    if (operation.type == Mathematics::MatrixCalculationOperationType::
            MatrixVectorMultiply && operation.matrixVector.manualVector.size() == 2)
    {
        values.matrixVectorX = operation.matrixVector.manualVector[0];
        values.matrixVectorY = operation.matrixVector.manualVector[1];
    }
}

void PopulateCalculationSequenceList(HWND list,
    WorkflowProjectionPageValues& values)
{
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    values.matrixCalculationSelectedOperationId =
        Mathematics::ReconcileMatrixCalculationSelection(
            values.matrixCalculationSequence,
            values.matrixCalculationSelectedOperationId);
    std::size_t enabledCount = 0;
    double totalDuration = 0.0;
    for (std::size_t index = 0;
        index < values.matrixCalculationSequence.operations.size(); ++index)
    {
        const auto& operation = values.matrixCalculationSequence.operations[index];
        if (operation.enabled) { ++enabledCount; totalDuration += operation.durationSeconds; }
        std::wostringstream label;
        label << (operation.id == values.matrixCalculationActiveOperationId
            ? L"> " : L"  ") << index + 1 <<
            (operation.type == Mathematics::MatrixCalculationOperationType::
                MatrixVectorMultiply ? L". Matrix \u00d7 Vector  " :
             operation.type == Mathematics::MatrixCalculationOperationType::
                MatrixMatrixMultiply ? L". Matrix \u00d7 Matrix  " :
             operation.type == Mathematics::MatrixCalculationOperationType::
                MatrixAdd ? L". Matrix Addition  " :
             operation.type == Mathematics::MatrixCalculationOperationType::
                MatrixSubtract ? L". Matrix Subtraction  " :
             operation.type == Mathematics::MatrixCalculationOperationType::
                MatrixHadamardProduct ? L". Hadamard Product  " :
             operation.type == Mathematics::MatrixCalculationOperationType::
                MatrixTranspose ? L". Matrix Transpose  " :
             operation.type == Mathematics::MatrixCalculationOperationType::
                MatrixPower ? L". Matrix Power  " :
             operation.type == Mathematics::MatrixCalculationOperationType::
                ScalarMatrixMultiply ? L". Scalar × Matrix  " :
             operation.type == Mathematics::MatrixCalculationOperationType::
                MatrixDeterminant ? L". Matrix Determinant  " :
             operation.type == Mathematics::MatrixCalculationOperationType::
                MatrixTrace ? L". Matrix Trace  " :
             operation.type == Mathematics::MatrixCalculationOperationType::
                MatrixRowEchelonForm ? L". Row Echelon Form  " :
             operation.type == Mathematics::MatrixCalculationOperationType::
                MatrixReducedRowEchelonForm ?
                    L". Reduced Row Echelon Form  " :
                L". Matrix Inverse  ")
            << operation.durationSeconds << L"s";
        if (!operation.enabled) label << Tr(L"  (disabled)", L"  (停用)");
        const auto text = label.str();
        const LRESULT item = SendMessageW(list, LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(text.c_str()));
        if (item != LB_ERR && item != LB_ERRSPACE)
        {
            SendMessageW(list, LB_SETITEMDATA, static_cast<WPARAM>(item),
                static_cast<LPARAM>(operation.id));
            if (operation.id == values.matrixCalculationSelectedOperationId)
                SendMessageW(list, LB_SETCURSEL, item, 0);
        }
    }
    if (values.matrixCalculationSequence.operations.empty())
        values.matrixCalculationSummary = Tr(
            L"No operations. Use Add to create a Matrix × Vector operation.",
            L"尚無運算。請按「新增」建立矩陣 × 向量運算。");
    else
        values.matrixCalculationSummary = Tr(L"Operations: ", L"運算：") +
            std::to_wstring(values.matrixCalculationSequence.operations.size()) +
            Tr(L"  Enabled: ", L"  啟用：") + std::to_wstring(enabledCount) +
            Tr(L"  Duration: ", L"  時間：") +
            Mathematics::FormatCalculationNumber(totalDuration) + L"s";
}

void RefreshCalculationSelectionControls(HWND window, PageState& state)
{
    state.populating = true;
    PopulateCalculationSequenceList(GetDlgItem(window,
        kCalculationSequenceListId), state.values);
    if (const auto* operation = SelectedCalculationOperation(state.values))
    {
        SelectComboItemData(GetDlgItem(window,kCalculationOperationTypeId),
            static_cast<int>(operation->type));
        LoadCalculationOperationFields(state.values, *operation);
        SetWindowTextW(GetDlgItem(window, kMatrixAId),
            state.values.matrixExpressionA.c_str());
        SetWindowTextW(GetDlgItem(window, kMatrixBId),
            state.values.matrixExpressionB.c_str());
        SetWindowTextW(GetDlgItem(window, kMatrixCId),
            state.values.matrixExpressionC.c_str());
        SetWindowTextW(GetDlgItem(window, kMatrixDId),
            state.values.matrixExpressionD.c_str());
        SetNumber(GetDlgItem(window, kMatrixVectorXId),
            state.values.matrixVectorX, 8);
        SetNumber(GetDlgItem(window, kMatrixVectorYId),
            state.values.matrixVectorY, 8);
        SelectComboItemData(GetDlgItem(window, kCalculationVectorSourceId),
            static_cast<int>(Mathematics::IsMatrixResultCalculationOperation(
                operation->type)
                    ? operation->matrixMatrix.matrixBSource
                    : operation->matrixVector.vectorSource));
        SelectComboItemData(GetDlgItem(window,kCalculationMatrixASourceId),
            static_cast<int>(operation->matrixASource));
        SelectComboItemData(GetDlgItem(window,kCalculationScalarSourceId),
            static_cast<int>(operation->scalarSource));
        SetNumber(GetDlgItem(window,kCalculationScalarValueId),
            operation->manualScalar,8);
        SetNumber(GetDlgItem(window,kCalculationPowerExponentId),
            static_cast<double>(operation->matrixPowerExponent),0);
        SelectComboItemData(GetDlgItem(window,kCalculationMatrixARowsId),
            static_cast<int>(operation->matrixMatrix.matrixA.Rows()));
        SelectComboItemData(GetDlgItem(window,kCalculationMatrixAColumnsId),
            static_cast<int>(operation->matrixMatrix.matrixA.Columns()));
        SelectComboItemData(GetDlgItem(window,kCalculationMatrixBRowsId),
            static_cast<int>(operation->matrixMatrix.manualMatrixB.Rows()));
        SelectComboItemData(GetDlgItem(window,kCalculationMatrixBColumnsId),
            static_cast<int>(operation->matrixMatrix.manualMatrixB.Columns()));
        SetCalculationMatrixGrid(window,kCalculationMatrixACellBaseId,
            operation->matrixMatrix.matrixA);
        SetCalculationMatrixGrid(window,kCalculationMatrixBCellBaseId,
            operation->matrixMatrix.manualMatrixB);
        SetNumber(GetDlgItem(window, kCalculationDurationId),
            operation->durationSeconds, 6);
        SelectComboItemData(GetDlgItem(window, kCalculationEasingId),
            static_cast<int>(operation->easing));
        SendDlgItemMessageW(window, kCalculationSequenceEnabledId,
            BM_SETCHECK, operation->enabled ? BST_CHECKED : BST_UNCHECKED, 0);
    }
    SetWindowTextW(GetDlgItem(window, kCalculationSummaryId),
        state.values.matrixCalculationSummary.c_str());
    state.populating = false;
}

const wchar_t* TransitionStrategyText(
    Workflow::TransitionStrategySelection selection)
{
    using Selection = Workflow::TransitionStrategySelection;
    switch (selection)
    {
    case Selection::Automatic: return Tr(L"Automatic", L"自動");
    case Selection::PositionMorph: return Tr(L"Position Morph", L"位置轉換");
    case Selection::CurveMorph: return Tr(L"Curve Morph", L"曲線轉換");
    case Selection::RegionMorph: return Tr(L"Region Morph", L"區域轉換");
    case Selection::Collapse: return Tr(L"Collapse", L"收合");
    case Selection::Expand: return Tr(L"Expand", L"展開");
    case Selection::Connect: return Tr(L"Connect", L"連接");
    case Selection::Disconnect: return Tr(L"Disconnect", L"斷開");
    case Selection::DirectReassemble: return Tr(L"Direct Reassemble", L"直接重組");
    case Selection::Crossfade: return Tr(L"Crossfade", L"交叉淡化");
    }
    return L"";
}

const wchar_t* TransitionModeText(Workflow::TransitionMode mode)
{
    using Mode = Workflow::TransitionMode;
    switch (mode)
    {
    case Mode::FunctionTransition:
        return Tr(L"Function Transition", L"函數轉換");
    case Mode::TangentMotion: return Tr(L"Tangent Motion", L"切線移動");
    case Mode::Synchronized: return Tr(L"Synchronized", L"同步");
    case Mode::IntegralAnimation:
        return Tr(L"Integral Animation", L"積分動畫");
    case Mode::ChartTransition:
        return Tr(L"Chart Transition", L"圖表轉換");
    case Mode::FunctionChartTransition:
        return Tr(L"Function–Chart Transition", L"函數－圖表轉換");
    }
    return L"";
}

void PopulateTransitionModeCombo(HWND combo,
    const WorkflowProjectionPageValues& values)
{
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    const auto fallback = std::array{Workflow::TransitionMode::FunctionTransition,
        Workflow::TransitionMode::TangentMotion,
        Workflow::TransitionMode::Synchronized,
        Workflow::TransitionMode::IntegralAnimation,
        Workflow::TransitionMode::ChartTransition,
        Workflow::TransitionMode::FunctionChartTransition};
    const auto& options = values.transitionModeOptions;
    const auto add = [combo](Workflow::TransitionMode mode)
    {
        AddAnimationMode(combo, TransitionModeText(mode),
            static_cast<int>(mode));
    };
    if (options.empty()) for (const auto mode : fallback) add(mode);
    else for (const auto mode : options) add(mode);
    SelectComboItemData(combo, values.transitionMode);
}

const wchar_t* EndpointKindText(Workflow::VisualEndpointKind kind)
{
    using Kind = Workflow::VisualEndpointKind;
    if (kind == Kind::Rose) return Tr(L"Rose", L"玫瑰圖");
    switch (kind)
    {
    case Kind::Bar: return Tr(L"Bar", L"長條圖");
    case Kind::Line: return Tr(L"Line", L"折線圖");
    case Kind::Scatter: return Tr(L"Scatter", L"散佈圖");
    case Kind::Pie: return Tr(L"Polar", L"極座標圖");
    case Kind::Function: return Tr(L"Function", L"函數");
    case Kind::Region: return Tr(L"Region", L"區域");
    default: return Tr(L"Unavailable", L"不可用");
    }
}

std::wstring EndpointSummary(std::wstring_view name, std::wstring_view detail,
    const Workflow::VisualEndpointCapabilities* capabilities)
{
    std::wostringstream text;
    text << (name.empty() ? Tr(L"Connected visual", L"已連接視覺") : name);
    if (!detail.empty()) text << L"\r\n" << detail;
    if (capabilities)
    {
        text << L"\r\n" << EndpointKindText(capabilities->kind) << L" · "
            << capabilities->elementCount << L" "
            << Tr(L"elements", L"元素");
        text << L"\r\n";
        bool separator = false;
        const auto representation = [&](Workflow::VisualRepresentation flag,
            const wchar_t* english, const wchar_t* chinese)
        {
            if (!Workflow::HasRepresentation(capabilities->representations,
                    flag)) return;
            if (separator) text << L" + ";
            text << Tr(english, chinese);
            separator = true;
        };
        representation(Workflow::VisualRepresentation::Anchors0D,
            L"Anchors", L"錨點");
        representation(Workflow::VisualRepresentation::Curves1D,
            L"Curves", L"曲線");
        representation(Workflow::VisualRepresentation::Regions2D,
            L"Regions", L"區域");
        bool topology = false;
        const auto topologyText = [&](Workflow::VisualTopology flag,
            const wchar_t* english, const wchar_t* chinese)
        {
            if (!Workflow::HasTopology(capabilities->topology, flag)) return;
            text << (topology ? L" + " : L" · ") << Tr(english, chinese);
            topology = true;
        };
        topologyText(Workflow::VisualTopology::Independent,
            L"Independent", L"獨立");
        topologyText(Workflow::VisualTopology::Ordered,
            L"Ordered", L"有序");
        topologyText(Workflow::VisualTopology::ChainConnected,
            L"Connected", L"連續");
        topologyText(Workflow::VisualTopology::Closed,
            L"Closed", L"封閉");
    }
    return text.str();
}

std::wstring MappingSummary(const WorkflowProjectionPageValues& values)
{
    if (!values.transitionPlan)
        return Tr(L"Not applicable to the selected transition mode.",
            L"目前轉場模式不適用。");
    const auto& mapping = values.transitionPlan->correspondence;
    std::wostringstream text;
    text << mapping.sourceCount << L" → " << mapping.targetCount << L" · "
        << mapping.edges.size() << L" " << Tr(L"branches", L"分支");
    if (mapping.targetCount > mapping.sourceCount)
        text << L" · " << Tr(L"Expand", L"展開") << L" +"
            << mapping.targetCount - mapping.sourceCount;
    else if (mapping.sourceCount > mapping.targetCount)
        text << L" · " << Tr(L"Merge", L"合併") << L" -"
            << mapping.sourceCount - mapping.targetCount;
    else text << L" · 1:1";
    return text.str();
}

std::wstring MappingDetail(const WorkflowProjectionPageValues& values)
{
    if (!values.transitionPlan) return {};
    std::wostringstream text;
    const auto& edges = values.transitionPlan->correspondence.edges;
    const std::size_t shown = (std::min)(edges.size(), std::size_t{8});
    for (std::size_t index = 0; index < shown; ++index)
    {
        if (index) text << L", ";
        text << edges[index].sourceIndex + 1 << L"→"
            << edges[index].targetIndex + 1;
    }
    if (shown < edges.size()) text << L", …";
    const auto& mapping = values.transitionPlan->correspondence;
    if (mapping.sourceCount <= mapping.targetCount)
    {
        std::vector<std::size_t> groups(mapping.sourceCount, 0);
        for (const auto& edge : edges)
            if (edge.sourceIndex < groups.size()) ++groups[edge.sourceIndex];
        text << L"\r\n[";
        for (std::size_t index = 0; index < groups.size(); ++index)
        {
            if (index) text << L", ";
            text << groups[index];
        }
        text << L"]";
    }
    return text.str();
}

void PopulateStrategyCombo(HWND combo,
    const WorkflowProjectionPageValues& values)
{
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    const auto& options = values.transitionStrategyOptions;
    const auto fallback = std::array{
        Workflow::TransitionStrategySelection::Automatic};
    const auto add = [combo](Workflow::TransitionStrategySelection selection)
    {
        const LRESULT item = SendMessageW(combo, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(TransitionStrategyText(selection)));
        if (item != CB_ERR && item != CB_ERRSPACE)
            SendMessageW(combo, CB_SETITEMDATA, item,
                static_cast<LPARAM>(selection));
    };
    if (options.empty()) for (const auto option : fallback) add(option);
    else for (const auto option : options) add(option);
    const auto requested = static_cast<Workflow::TransitionStrategySelection>(
        (std::clamp)(values.transitionStrategySelection, 0, 9));
    if (std::find(options.begin(), options.end(), requested) == options.end())
    {
        std::wstring label = TransitionStrategyText(requested);
        label += Tr(L" (Incompatible)", L" (不相容)");
        const LRESULT item = SendMessageW(combo, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(label.c_str()));
        if (item != CB_ERR && item != CB_ERRSPACE)
            SendMessageW(combo, CB_SETITEMDATA, item,
                static_cast<LPARAM>(requested));
    }
    SelectComboItemData(combo, values.transitionStrategySelection);
}

void DestroyControls(PageState& state)
{
    for (HWND control : state.controls)
        if (control && IsWindow(control)) DestroyWindow(control);
    state.controls.clear();
    state.controlSections.clear();
    state.sectionTitles.clear();
    state.creationSection = -1;
    state.layoutSection = -1;
    state.functionSurface = nullptr;
    state.presentedHostedWindows.clear();
    state.hasPreviousHostedClient = false;
}

void ShowPair(HWND window, int controlId, bool visible)
{
    ShowWindow(GetDlgItem(window, controlId + 100), visible ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(window, controlId), visible ? SW_SHOW : SW_HIDE);
}

void UpdateContextualControls(HWND window, PageState& state)
{
    if (!state.model.CanMutate()) return;
    if (state.context.editorTarget == Workflow::EditorTarget::Data)
    {
        ShowWindow(GetDlgItem(window, kDatasetOperationsId),
            state.values.datasetOperationsAvailable ? SW_SHOW : SW_HIDE);
        if (state.values.datasetConnected)
        {
            ShowPair(window, kXModeId, false);
            ShowPair(window, kXValuesId, false);
            ShowPair(window, kValueModeId, false);
            return;
        }
        const bool explicitX = state.values.xMode == 1;
        ShowPair(window, kXValuesId, explicitX);
        return;
    }
    if (state.context.editorTarget == Workflow::EditorTarget::Chart)
    {
        const bool dataset = state.values.datasetConnected;
        ShowWindow(GetDlgItem(window, kDatasetSourceId), SW_SHOW);
        for (const int id : {kDatasetAnalysisSourceId, kDatasetMappingModeId,
            kDatasetXColumnId,
            kDatasetYColumnId, kDatasetGroupColumnId,
            kDatasetAdditionalValuesId, kDatasetSeriesColumnId,
            kDatasetLegendModeId, kDatasetLegendLabelsId,
            kDatasetPresentationModeId, kDatasetPresentationViewId,
            kDatasetTabTypeId, kDatasetViewDimensionId,
            kDatasetViewOrderingId, kDatasetMissingKeyId,
            kDatasetViewTransitionId, kDatasetViewDurationId,
            kDatasetViewEasingId})
            ShowPair(window, id, dataset);
        ShowWindow(GetDlgItem(window, kDatasetMappingStatusId),
            dataset ? SW_SHOW : SW_HIDE);
        const bool explicitMapping = dataset &&
            state.values.datasetChartMapping.mode ==
                DataModel::DatasetChartMappingMode::Explicit;
        EnableWindow(GetDlgItem(window, kDatasetXColumnId), explicitMapping);
        EnableWindow(GetDlgItem(window, kDatasetYColumnId), explicitMapping);
        EnableWindow(GetDlgItem(window, kDatasetGroupColumnId), explicitMapping);
        EnableWindow(GetDlgItem(window, kDatasetAdditionalValuesId), explicitMapping);
        EnableWindow(GetDlgItem(window, kDatasetSeriesColumnId), explicitMapping);
        EnableWindow(GetDlgItem(window, kDatasetLegendModeId), dataset);
        EnableWindow(GetDlgItem(window, kDatasetLegendLabelsId),
            explicitMapping && state.values.datasetChartMapping.legendMode ==
                DataModel::DatasetSemanticPresentationMode::Custom);
        const auto tabControls = Workflow::ResolveDatasetTabControlState(
            dataset, state.values.datasetPresentationViews.size(),
            state.values.datasetPresentationView.mode,
            state.values.datasetChartMapping.tabType);
        EnableWindow(GetDlgItem(window, kDatasetPresentationModeId),
            tabControls.presentationModeEnabled);
        ShowPair(window, kDatasetPresentationViewId,
            tabControls.activeViewVisible);
        ShowWindow(GetDlgItem(window, kDatasetTabStripId),
            tabControls.tabStripVisible ? SW_SHOW : SW_HIDE);
        ShowPair(window, kDatasetViewDimensionId,
            tabControls.dataViewSettingsVisible);
        ShowPair(window, kDatasetViewOrderingId,
            tabControls.dataViewSettingsVisible);
        ShowPair(window, kDatasetMissingKeyId,
            tabControls.dataViewSettingsVisible);
        EnableWindow(GetDlgItem(window, kDatasetTabTypeId),
            tabControls.tabTypeEnabled);
        EnableWindow(GetDlgItem(window, kDatasetViewTransitionId),
            tabControls.transitionEnabled);
        EnableWindow(GetDlgItem(window, kDatasetViewDurationId),
            tabControls.transitionEnabled);
        EnableWindow(GetDlgItem(window, kDatasetViewEasingId),
            tabControls.transitionEnabled);
        const bool datasetBar = dataset &&
            state.model.chartType == ChartType::Bar;
        ShowPair(window, kDatasetBarLayoutId, datasetBar);
        ShowPair(window, kDatasetHistogramModeId, datasetBar);
        const bool histogram = datasetBar &&
            state.values.datasetChartMapping.histogramMode !=
                DataModel::DatasetHistogramMode::None;
        ShowPair(window, kDatasetHistogramBinCountId, histogram);
        ShowPair(window, kDatasetHistogramEdgesId, histogram);
        EnableWindow(GetDlgItem(window, kDatasetBarLayoutId), !histogram);
        const int structuralIds[]{kBarBaselineModeId, kCustomBarBaselineId,
            kBarSpacingId, kPolarStyleId, kPolarDirectionId,
            kPolarStartAngleId, kPolarInnerRadiusId, kBoxOrientationId,
            kBoxWhiskerModeId, kBoxWidthId, kHeatmapRowsId,
            kHeatmapColumnsId, kHeatmapSpacingId, kHeatmapDefaultId,
            kDistributionFitModeId, kDistributionExtentId,
            kKdeBandwidthModeId, kKdeManualBandwidthId};
        for (const int id : structuralIds) ShowPair(window, id, false);
        const ChartType type = state.model.chartType;
        if (type == ChartType::Bar)
        {
            ShowPair(window, kBarBaselineModeId, true);
            ShowPair(window, kCustomBarBaselineId,
                state.values.barBaselineMode == static_cast<int>(
                    BarPresentation::BaselineMode::Custom));
            ShowPair(window, kBarSpacingId, true);
        }
        else if (type == ChartType::Polar)
            for (const int id : {kPolarStyleId, kPolarDirectionId,
                kPolarStartAngleId, kPolarInnerRadiusId}) ShowPair(window, id, true);
        else if (type == ChartType::BoxPlot)
            for (const int id : {kBoxOrientationId, kBoxWhiskerModeId,
                kBoxWidthId}) ShowPair(window, id, true);
        else if (type == ChartType::Heatmap)
            for (const int id : {kHeatmapRowsId, kHeatmapColumnsId,
                kHeatmapSpacingId, kHeatmapDefaultId}) ShowPair(window, id, true);
        else if (type == ChartType::NormalDistribution)
        {
            ShowPair(window, kDistributionFitModeId, true);
            const bool normal = state.values.distributionFitMode != 1;
            const bool kde = state.values.distributionFitMode != 0;
            ShowPair(window, kDistributionExtentId, normal);
            ShowPair(window, kKdeBandwidthModeId, kde);
            ShowPair(window, kKdeManualBandwidthId,
                kde && state.values.kdeBandwidthMode == 1);
        }
        else if (type == ChartType::Violin)
        {
            ShowPair(window, kKdeBandwidthModeId, true);
            ShowPair(window, kKdeManualBandwidthId,
                state.values.kdeBandwidthMode == 1);
        }
        return;
    }
    if (state.context.editorTarget == Workflow::EditorTarget::Style)
    {
        ShowPair(window, kSeriesColorModeId, true);
        ShowPair(window, kSeriesPaletteId,
            state.values.colorMode == ColorRules::ColorMode::Palette);
        const auto groups = state.model.controls;
        const bool line = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::LineAppearance);
        const bool marker = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::MarkerAppearance);
        const bool axis = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::AxisAppearance);
        ShowPair(window, kLineStyleId, line);
        ShowPair(window, kMarkerShapeId, marker);
        ShowPair(window, kMarkerSizeId, marker);
        ShowPair(window, kAxisColorId, axis);
        ShowPair(window, kAxisWidthId, axis);
        ShowPair(window, kAxisOpacityId, axis);
        for (const int id : {kShowXAxisId, kShowYAxisId, kShowXTicksId,
            kShowYTicksId, kShowXLabelsId, kShowYLabelsId,
            kXAxisTitleEnabledId, kYAxisTitleEnabledId})
            ShowWindow(GetDlgItem(window, id), axis ? SW_SHOW : SW_HIDE);
        for (const int id : {kShowXTicksId, kShowXLabelsId,
            kXAxisTitleEnabledId})
            EnableWindow(GetDlgItem(window, id),
                axis && state.values.showXAxis != 0);
        for (const int id : {kShowYTicksId, kShowYLabelsId,
            kYAxisTitleEnabledId})
            EnableWindow(GetDlgItem(window, id),
                axis && state.values.showYAxis != 0);
        for (const int id : {kAxisTickLengthId, kAxisLabelSizeId,
            kAxisLabelColorModeId, kAxisLabelColorId, kXAxisTitleTextId,
            kYAxisTitleTextId, kAxisTitleSizeId, kAxisTitleColorModeId,
            kAxisTitleColorId, kXAxisPositionId, kYAxisPositionId,
            kAxisTitlePositionId}) ShowPair(window, id, axis);
        ShowPair(window, kXAxisCustomValueId,
            axis && state.values.xAxisPosition == 3);
        ShowPair(window, kYAxisCustomValueId,
            axis && state.values.yAxisPosition == 3);
        ShowWindow(GetDlgItem(window, kResetAxisLayoutId),
            axis ? SW_SHOW : SW_HIDE);
        EnableWindow(GetDlgItem(window, kAxisLabelColorId),
            axis && state.values.axisLabelColorMode == 1);
        EnableWindow(GetDlgItem(window, kXAxisTitleTextId),
            axis && state.values.xAxisTitleEnabled != 0);
        EnableWindow(GetDlgItem(window, kYAxisTitleTextId),
            axis && state.values.yAxisTitleEnabled != 0);
        EnableWindow(GetDlgItem(window, kAxisTitleColorId),
            axis && state.values.axisTitleColorMode == 1);
        for (const int id : {kBackgroundImageEnabledId})
            ShowWindow(GetDlgItem(window, id), SW_SHOW);
        for (const int id : {kBackgroundImagePathId, kBackgroundImageFitId,
            kBackgroundImageOpacityId, kBackgroundImageScaleId})
        {
            ShowPair(window, id, true);
            EnableWindow(GetDlgItem(window, id),
                state.values.backgroundImageEnabled != 0);
        }
        ShowWindow(GetDlgItem(window, kBackgroundImageBrowseId), SW_SHOW);
        EnableWindow(GetDlgItem(window, kBackgroundImageBrowseId),
            state.values.backgroundImageEnabled != 0);
        const bool bar = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::BarAppearance);
        ShowPair(window, kBarColorModeId, bar);
        ShowPair(window, kPositiveBarColorId, bar && state.values.barColorMode == 1);
        ShowPair(window, kNegativeBarColorId, bar && state.values.barColorMode == 1);
        const bool polar = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::PolarAppearance);
        ShowWindow(GetDlgItem(window, kPolarBorderEnabledId),
            polar ? SW_SHOW : SW_HIDE);
        const bool box = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::BoxPlotAppearance);
        for (const int id : {kBoxFillColorId, kBoxFillOpacityId,
            kBoxBorderColorId, kBoxBorderWidthId, kBoxMedianColorId,
            kBoxMedianWidthId, kBoxWhiskerColorId, kBoxWhiskerWidthId,
            kBoxWhiskerCapSizeId}) ShowPair(window, id, box);
        const bool heatmap = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::HeatmapAppearance);
        for (const int id : {kHeatmapValueLabelsId,
            kHeatmapCategoryLabelsId, kHeatmapLegendId})
            ShowWindow(GetDlgItem(window, id), heatmap ? SW_SHOW : SW_HIDE);
        for (const int id : {kHeatmapLowColorId, kHeatmapHighColorId,
            kHeatmapValueLabelColorId, kHeatmapValueLabelSizeId})
            ShowPair(window, id, heatmap);
        EnableWindow(GetDlgItem(window, kHeatmapValueLabelColorId), heatmap &&
            state.values.heatmapValueLabelsEnabled != 0);
        EnableWindow(GetDlgItem(window, kHeatmapValueLabelSizeId), heatmap &&
            state.values.heatmapValueLabelsEnabled != 0);
        const bool distribution = state.model.chartType ==
            ChartType::NormalDistribution;
        const bool normal = state.values.distributionFitMode != 1;
        const bool kde = state.values.distributionFitMode != 0;
        ShowPair(window, kDistributionCurveColorId, distribution && normal);
        ShowPair(window, kDistributionCurveWidthId, distribution && normal);
        ShowPair(window, kKdeCurveColorId, distribution && kde);
        ShowPair(window, kKdeCurveWidthId, distribution && kde);
        ShowPair(window, kKdeRegionOpacityId, distribution && kde);
        if (state.values.candidateTargetCount > 1)
        {
            for (const int id : {kLineStyleId, kMarkerShapeId, kMarkerSizeId,
                kAxisColorId, kAxisWidthId, kAxisOpacityId, kShowXAxisId,
                kShowYAxisId, kShowXTicksId, kShowYTicksId, kShowXLabelsId,
                kShowYLabelsId, kAxisTickLengthId, kAxisLabelSizeId,
                kAxisLabelColorModeId, kAxisLabelColorId,
                kXAxisTitleEnabledId, kXAxisTitleTextId, kYAxisTitleEnabledId,
                kYAxisTitleTextId, kAxisTitleSizeId, kAxisTitleColorModeId,
                kAxisTitleColorId, kXAxisPositionId, kYAxisPositionId,
                kXAxisCustomValueId, kYAxisCustomValueId,
                kAxisTitlePositionId, kResetAxisLayoutId,
                kBackgroundImageEnabledId,
                kBackgroundImagePathId, kBackgroundImageBrowseId,
                kBackgroundImageFitId, kBackgroundImageOpacityId,
                kBackgroundImageScaleId, kBarColorModeId,
                kPositiveBarColorId, kNegativeBarColorId,
                kPolarBorderEnabledId, kBoxFillColorId, kBoxFillOpacityId,
                kBoxBorderColorId, kBoxBorderWidthId, kBoxMedianColorId,
                kBoxMedianWidthId, kBoxWhiskerColorId, kBoxWhiskerWidthId,
                kBoxWhiskerCapSizeId, kHeatmapLowColorId,
                kHeatmapHighColorId, kHeatmapValueLabelsId,
                kHeatmapValueLabelColorId, kHeatmapValueLabelSizeId,
                kHeatmapCategoryLabelsId, kHeatmapLegendId,
                kDistributionCurveColorId, kDistributionCurveWidthId,
                kKdeCurveColorId, kKdeCurveWidthId, kKdeRegionOpacityId})
                if (HWND control = GetDlgItem(window, id)) EnableWindow(control, FALSE);
        }
        return;
    }
    if (state.context.editorTarget == Workflow::EditorTarget::Animation)
    {
        const bool enabled = state.values.animationEnabled != 0 ||
            (state.values.animationMixedMask & WorkflowPropertyBit(
                WorkflowAnimationProperty::Enabled)) != 0;
        for (const int id : {kAnimationModeId, kAnimationEasingId,
            kRevealModeId, kGrowModeId, kStartValueId, kEndValueId,
            kWorkflowCurveEditorId})
            if (HWND control = GetDlgItem(window, id)) EnableWindow(control, enabled);
        const bool internal = state.values.animationTemporalSource ==
            Workflow::TemporalSource::InternalPlayback;
        EnableWindow(GetDlgItem(window, kPreviewSliderId), internal);
        EnableWindow(GetDlgItem(window, kPreviewProgressId), internal);
        EnableWindow(GetDlgItem(window, kAnimationPlayId), internal);
        EnableWindow(GetDlgItem(window, kAnimationStopId), internal);
        ShowPair(window, kAnimationDurationId, internal);
        ShowPair(window, kAnimationHostStartId, !internal);
        ShowPair(window, kAnimationHostEndId, !internal);
        if (HWND curve = GetDlgItem(window, kWorkflowCurveEditorId);
            curve && (state.values.animationMixedMask & WorkflowPropertyBit(
                WorkflowAnimationProperty::Curve)) != 0)
            EnableWindow(curve, FALSE);
    }
    if (state.context.editorTarget == Workflow::EditorTarget::Function)
    {
        const auto parsedRelation = ResolveFunctionDocumentRelation(
            state.values.functionDocument);
        const auto projection = parsedRelation.valid ?
            Mathematics::ResolveRelationProjectionContext(
                parsedRelation.relation) :
            Mathematics::RelationProjectionContext{};
        const bool integral = state.values.functionAnalysis.integralEnabled != 0;
        const bool pointMotion = state.values.functionAnalysis.pointSource !=
            AnalysisParameterSource::Manual;
        EnableWindow(GetDlgItem(window, kFunctionAnalysisXId), !pointMotion);
        const bool integralMotion = integral &&
            state.values.functionAnalysis.integralUpperSource !=
                AnalysisParameterSource::Manual;
        for (const int id : {kFunctionIntegralAId, kFunctionIntegralBId,
            kFunctionIntegralResultId})
        {
            if (HWND control = GetDlgItem(window, id))
                EnableWindow(control, integral && projection.integralSupported);
            if (HWND label = GetDlgItem(window, id + 100))
                EnableWindow(label, integral && projection.integralSupported);
        }
        EnableWindow(GetDlgItem(window, kFunctionIntegralBId),
            integral && !integralMotion && projection.integralSupported);
        EnableWindow(GetDlgItem(window, kFunctionIntegralEnabledId),
            projection.integralSupported);
        EnableWindow(GetDlgItem(window, kFunctionSecondEnabledId),
            projection.secondDerivativeSupported);
        EnableWindow(GetDlgItem(window, kFunctionIntegralMotionId),
            projection.integralSupported && integral);
    }
    if (state.context.editorTarget == Workflow::EditorTarget::Transition)
    {
        const auto mode = static_cast<Workflow::TransitionMode>((std::clamp)(
            state.values.transitionMode, 0, 5));
        const bool point = mode == Workflow::TransitionMode::TangentMotion ||
            mode == Workflow::TransitionMode::Synchronized;
        const bool integral = mode == Workflow::TransitionMode::IntegralAnimation;
        ShowPair(window, kTransitionPointStartId, point);
        ShowPair(window, kTransitionPointEndId, point);
        ShowPair(window, kTransitionIntegralStartId, integral);
        ShowPair(window, kTransitionIntegralEndId, integral);
        const bool universal = mode == Workflow::TransitionMode::ChartTransition ||
            mode == Workflow::TransitionMode::FunctionChartTransition;
        ShowPair(window, kTransitionStrategyId, universal);
        ShowPair(window, kTransitionResolvedStrategyId, universal);
        ShowPair(window, kTransitionAppearanceId, universal);
        ShowPair(window, kTransitionMotionProfileId, universal);
        ShowPair(window, kTransitionMotionStaggerId, universal);
        bool liquidApplicable = false;
        if (universal && state.values.transitionPlan)
        {
            const auto selection = static_cast<
                Workflow::TransitionStrategySelection>((std::clamp)(
                    state.values.transitionStrategySelection, 0, 9));
            const auto strategy = Workflow::ResolveTransitionStrategy(
                *state.values.transitionPlan, selection);
            liquidApplicable = strategy &&
                Workflow::SupportsLiquidAppearance(*strategy);
        }
        const bool liquid = universal && liquidApplicable &&
            state.values.transitionAppearanceMode == static_cast<int>(
                Workflow::TransitionAppearanceMode::Liquid);
        ShowPair(window, kTransitionFluidityId, liquid);
        ShowWindow(GetDlgItem(window, kTransitionFluiditySliderId),
            liquid ? SW_SHOW : SW_HIDE);
        ShowPair(window, kTransitionQualityId, liquid);
        const bool splitMerge = state.values.transitionPlan &&
            state.values.transitionPlan->correspondence.sourceCount !=
                state.values.transitionPlan->correspondence.targetCount;
        ShowPair(window, kTransitionEventProgressId, liquid && splitMerge);
        EnableWindow(GetDlgItem(window, kTransitionAppearanceId),
            universal && state.values.transitionPlan.has_value());

        const auto mathMode = Mathematics::MathematicalAnimationModeFromValue(
            state.values.mathematicalAnimationMode).value_or(
                Mathematics::MathematicalAnimationMode::None);
        const bool formulaConstruction = mathMode ==
            Mathematics::MathematicalAnimationMode::FormulaConstruction;
        const bool matrixConstruction = mathMode ==
            Mathematics::MathematicalAnimationMode::MatrixConstruction;
        const bool linearTransformation = mathMode ==
            Mathematics::MathematicalAnimationMode::LinearTransformation;
        const bool transformationSequence = mathMode ==
            Mathematics::MathematicalAnimationMode::MatrixTransformationSequence;
        const bool calculationSequence = mathMode ==
            Mathematics::MathematicalAnimationMode::MatrixCalculationSequence;
        SetWindowTextW(GetDlgItem(window,kMatrixAId+100),
            calculationSequence ? L"A =" : L"A(t) =");
        const bool matrixTransformation = linearTransformation ||
            transformationSequence;
        const bool hasSelectedSequenceStep = !transformationSequence ||
            SelectedMatrixSequenceStep(state.values) != nullptr;
        ShowPair(window, kMathConstructionStyleId,
            formulaConstruction || matrixConstruction);
        ShowPair(window, kMathFormulaStepDelayId, formulaConstruction);
        ShowPair(window, kMathMatrixCellOrderId, matrixConstruction);
        ShowPair(window, kMathMatrixCellStepDelayId, matrixConstruction);
        ShowPair(window, kMathFrameElementOffsetId, matrixConstruction);
        for (const int id : {kMatrixSequenceListId,kMatrixSequenceAddId,
            kMatrixSequenceDeleteId,kMatrixSequenceDuplicateId,
            kMatrixSequenceUpId,kMatrixSequenceDownId,kMatrixSequenceEnabledId,
            kMatrixSequenceSummaryId})
            ShowWindow(GetDlgItem(window,id),transformationSequence?SW_SHOW:SW_HIDE);
        ShowPair(window,kMatrixSequenceDurationId,
            transformationSequence && hasSelectedSequenceStep);
        ShowPair(window,kMatrixSequenceEasingId,
            transformationSequence && hasSelectedSequenceStep);
        const auto editorProjection = Mathematics::
            BuildMatrixCalculationEditorProjection(mathMode,
                state.values.matrixCalculationSequence,
                state.values.matrixCalculationSelectedOperationId);
        const auto& calculationProjection = editorProjection.inspector;
        for (const int id : {kCalculationSequenceListId,
            kCalculationSequenceAddId,kCalculationSequenceDeleteId,
            kCalculationSequenceDuplicateId,kCalculationSequenceUpId,
            kCalculationSequenceDownId,kCalculationSummaryId})
            ShowWindow(GetDlgItem(window,id),
                editorProjection.outerEditor ? SW_SHOW : SW_HIDE);
        EnableWindow(GetDlgItem(window,kCalculationSequenceAddId),
            editorProjection.addEnabled);
        EnableWindow(GetDlgItem(window,kCalculationSequenceDuplicateId),
            editorProjection.duplicateEnabled);
        EnableWindow(GetDlgItem(window,kCalculationSequenceDeleteId),
            editorProjection.deleteEnabled);
        EnableWindow(GetDlgItem(window,kCalculationSequenceUpId),
            editorProjection.moveUpEnabled);
        EnableWindow(GetDlgItem(window,kCalculationSequenceDownId),
            editorProjection.moveDownEnabled);
        ShowWindow(GetDlgItem(window,kCalculationSequenceEnabledId),
            calculationProjection.enabled ? SW_SHOW : SW_HIDE);
        ShowPair(window,kCalculationOperationTypeId,
            calculationProjection.operationType);
        ShowPair(window,kCalculationVectorSourceId,
            calculationProjection.vectorSource);
        ShowPair(window,kCalculationMatrixASourceId,
            calculationProjection.matrixASource);
        ShowPair(window,kCalculationPowerExponentId,
            calculationProjection.powerExponent);
        ShowPair(window,kCalculationScalarSourceId,
            calculationProjection.scalarSource);
        ShowPair(window,kCalculationScalarValueId,
            calculationProjection.manualScalar);
        ShowWindow(GetDlgItem(window,kCalculationSwapOperandsId),
            calculationProjection.swapOperands?SW_SHOW:SW_HIDE);
        EnableWindow(GetDlgItem(window,kCalculationSwapOperandsId),
            calculationProjection.swapOperandsEnabled);
        ShowPair(window,kCalculationDurationId,
            calculationProjection.duration);
        ShowPair(window,kCalculationEasingId,
            calculationProjection.easing);
        const auto* calculationOperation=SelectedCalculationOperation(state.values);
        const auto* matrixBProjection=Mathematics::
            FindCalculationOperandProjection(calculationProjection,
                Mathematics::CalculationOperandRole::MatrixB);
        const bool calculationMatrixVector=calculationOperation &&
            calculationOperation->type==Mathematics::
                MatrixCalculationOperationType::MatrixVectorMultiply;
        const bool calculationManualA=calculationProjection.manualMatrixA&&
            !calculationMatrixVector;
        for(const int id:{kCalculationMatrixARowsId,
            kCalculationMatrixAColumnsId,
            kCalculationMatrixARowsId+kCalculationLabelIdOffset,
            kCalculationMatrixALeftBracketId,
            kCalculationMatrixARightBracketId})
            ShowWindow(GetDlgItem(window,id),calculationManualA?
                SW_SHOW:SW_HIDE);
        for(const int id:{kCalculationMatrixBRowsId,
            kCalculationMatrixBColumnsId,
            kCalculationMatrixBRowsId+kCalculationLabelIdOffset,
            kCalculationMatrixBLeftBracketId,
            kCalculationMatrixBRightBracketId})
            ShowWindow(GetDlgItem(window,id),calculationProjection.manualMatrix?
                SW_SHOW:SW_HIDE);
        for(std::size_t row=0;row<4;++row)
            for(std::size_t column=0;column<4;++column)
            {
                const bool showA=calculationManualA &&
                    row<calculationOperation->matrixMatrix.matrixA.Rows() &&
                    column<calculationOperation->matrixMatrix.matrixA.Columns();
                const bool showB=calculationProjection.manualMatrix &&
                    row<calculationOperation->matrixMatrix.manualMatrixB.Rows() &&
                    column<calculationOperation->matrixMatrix.manualMatrixB.Columns();
                ShowWindow(GetDlgItem(window,kCalculationMatrixACellBaseId+
                    static_cast<int>(row*4+column)),showA?SW_SHOW:SW_HIDE);
                ShowWindow(GetDlgItem(window,kCalculationMatrixBCellBaseId+
                    static_cast<int>(row*4+column)),showB?SW_SHOW:SW_HIDE);
            }
        if(calculationOperation)
            SetWindowTextW(GetDlgItem(window,kCalculationVectorSourceId+
                kCalculationLabelIdOffset),matrixBProjection
                    ? L"Matrix B Source" : L"Vector Source");
        ShowPair(window, kMatrixTransformSourceId,
            matrixTransformation && hasSelectedSequenceStep);
        ShowPair(window,kMatrixObjectTypeId,matrixTransformation);
        const int objectType=state.values.matrixObjectType;
        ShowPair(window,kMatrixPointXId,matrixTransformation&&objectType==1);
        ShowPair(window,kMatrixPointYId,matrixTransformation&&objectType==1);
        const bool calculationManual = calculationProjection.manualVector;
        ShowPair(window,kMatrixVectorXId,
            (matrixTransformation&&objectType==2) || calculationManual);
        ShowPair(window,kMatrixVectorYId,
            (matrixTransformation&&objectType==2) || calculationManual);
        ShowPair(window,kMatrixVectorOperationId,
            matrixTransformation&&objectType==2);
        const bool directVector=matrixTransformation&&objectType==2&&
            state.values.matrixVectorOperationMode==1;
        ShowPair(window,kMatrixVectorTargetXId,directVector);
        ShowPair(window,kMatrixVectorTargetYId,directVector);
        ShowPair(window,kMatrixFunctionExpressionId,
            matrixTransformation&&objectType==3);
        ShowPair(window,kMatrixFunctionXMinId,matrixTransformation&&objectType==3);
        ShowPair(window,kMatrixFunctionXMaxId,matrixTransformation&&objectType==3);
        ShowPair(window,kMatrixImagePathId,matrixTransformation&&objectType==4);
        ShowWindow(GetDlgItem(window,kMatrixImageBrowseId),
            matrixTransformation&&objectType==4?SW_SHOW:SW_HIDE);
        for(const int id:{kMatrixImageCenterXId,kMatrixImageCenterYId,
            kMatrixImageWidthId,kMatrixImageHeightId,kMatrixImageOpacityId})
            ShowPair(window,id,matrixTransformation&&objectType==4);
        const int transformSource = state.values.matrixTransformationSource;
        const bool custom = (matrixTransformation && hasSelectedSequenceStep &&
            transformSource == 0) ||
            (calculationProjection.matrix && calculationMatrixVector);
        for (const int id : {kMatrixAId,kMatrixBId,kMatrixCId,kMatrixDId})
        {
            ShowWindow(GetDlgItem(window, id), custom ? SW_SHOW : SW_HIDE);
            ShowWindow(GetDlgItem(window, id + 100),
                custom && id == kMatrixAId ? SW_SHOW : SW_HIDE);
        }
        ShowWindow(GetDlgItem(window,kMatrixLeftBracketId),custom?SW_SHOW:SW_HIDE);
        ShowWindow(GetDlgItem(window,kMatrixRightBracketId),custom?SW_SHOW:SW_HIDE);
        const bool mathInputApplicable = matrixTransformation &&
            (custom || objectType == 3);
        ShowWindow(GetDlgItem(window,kMatrixMathPadToggleId),
            mathInputApplicable ? SW_SHOW : SW_HIDE);
        const bool showMathPad = mathInputApplicable &&
            state.matrixMathPadVisible;
        for (std::size_t index = 0;
            index < FunctionMathPadButtons().size(); ++index)
            ShowWindow(GetDlgItem(window, kMatrixMathPadFirstId +
                static_cast<int>(index)), showMathPad ? SW_SHOW : SW_HIDE);
        if (!mathInputApplicable)
            state.activeMathExpressionTarget = MathExpressionTarget::None;
        else if (!ActiveMathExpressionControl(window,state) ||
            !IsWindowVisible(ActiveMathExpressionControl(window,state)))
            state.activeMathExpressionTarget = custom
                ? MathExpressionTarget::Matrix11
                : MathExpressionTarget::FunctionExpression;
        RefreshMathPadTarget(window, state);
        ShowPair(window, kMatrixRotationId, matrixTransformation && hasSelectedSequenceStep && transformSource == 1);
        ShowPair(window, kMatrixScaleXId, matrixTransformation && hasSelectedSequenceStep && transformSource == 2);
        ShowPair(window, kMatrixScaleYId, matrixTransformation && hasSelectedSequenceStep && transformSource == 2);
        ShowPair(window, kMatrixShearAxisId, matrixTransformation && hasSelectedSequenceStep && transformSource == 3);
        ShowPair(window, kMatrixShearFactorId, matrixTransformation && hasSelectedSequenceStep && transformSource == 3);
        ShowPair(window, kMatrixReflectionAxisId, matrixTransformation && hasSelectedSequenceStep && transformSource == 4);
        ShowPair(window, kMatrixShapeId, matrixTransformation&&objectType==0);
        ShowPair(window, kMatrixGridExtentId, matrixTransformation);
        for (const int id : {kMatrixShowGridId,kMatrixShowSourceGridId,
            kMatrixShowAxesId,kMatrixShowBasisId,kMatrixShowGeometryId,
            kMatrixShowSourceGhostId,kMatrixCurrentReadoutId})
            ShowWindow(GetDlgItem(window,id), matrixTransformation ? SW_SHOW : SW_HIDE);
#if defined(_DEBUG) && defined(BASIC_S_PR79_HOTFIX_C_DIAGNOSTICS)
        AuditCalculationRuntime(window, state, L"POST_VISIBILITY");
#endif
    }
    if (state.context.editorTarget == Workflow::EditorTarget::Analysis)
    {
        const auto groups = state.model.controls;
        const bool mean = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::AnalysisMean);
        const bool deviation = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::AnalysisDeviation);
        const bool regression = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::AnalysisRegression);
        const bool outlier = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::AnalysisOutlier);
        const bool fitting = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::AnalysisFitting);
        ShowWindow(GetDlgItem(window, kMeanLineEnabledId), mean ? SW_SHOW : SW_HIDE);
        const bool aboveBelow = mean && (state.model.chartType == ChartType::Bar ||
            state.model.chartType == ChartType::Line);
        ShowWindow(GetDlgItem(window, kAboveBelowMeanEnabledId),
            aboveBelow ? SW_SHOW : SW_HIDE);
        ShowWindow(GetDlgItem(window, kMeanAreaEnabledId),
            mean && state.model.chartType == ChartType::Line ? SW_SHOW : SW_HIDE);
        EnableWindow(GetDlgItem(window, kMeanAreaEnabledId),
            state.values.aboveBelowMeanEnabled != 0);
        ShowPair(window, kMeanAreaOpacityId, mean &&
            state.model.chartType == ChartType::Line &&
            state.values.meanDifferenceAreaFillEnabled != 0);
        ShowWindow(GetDlgItem(window, kSdBandEnabledId), deviation ? SW_SHOW : SW_HIDE);
        ShowPair(window, kSdMultiplierId,
            deviation && state.values.sdBandEnabled != 0);
        ShowWindow(GetDlgItem(window, kRegressionEnabledId), regression ? SW_SHOW : SW_HIDE);
        ShowWindow(GetDlgItem(window, kResidualLinesEnabledId),
            regression && state.values.regressionEnabled != 0 ? SW_SHOW : SW_HIDE);
        ShowPair(window, kOutlierModeId, outlier);
        ShowPair(window, kOutlierIqrId,
            outlier && state.values.outlierDetectionMode == 1);
        ShowPair(window, kOutlierZId,
            outlier && state.values.outlierDetectionMode == 2);
        ShowPair(window, kOutlierSizeId,
            outlier && state.values.outlierDetectionMode != 0);
        ShowWindow(GetDlgItem(window, kCurveEnabledId),
            fitting ? SW_SHOW : SW_HIDE);
        const bool curve = fitting && state.values.curveEnabled != 0;
        ShowPair(window, kCurveModelId, curve);
        const bool selectedModel = curve && state.values.curveModel != 0;
        const bool fitted = selectedModel &&
            (state.values.curveModel == 1 || state.values.curveModel == 2);
        ShowPair(window, kCurveFitModeId, fitted);
        ShowPair(window, kCurveDegreeId,
            selectedModel && state.values.curveModel == 2);
        ShowPair(window, kCurveWindowId,
            selectedModel && state.values.curveModel == 3);
        const int coefficientCount = state.values.curveModel == 1 ? 2 :
            state.values.curveModel == 2 ?
                (std::clamp)(state.values.polynomialDegree + 1, 0, 6) : 0;
        for (int index = 0; index < 6; ++index)
            ShowPair(window, kCurveCoefficientBaseId + index,
                fitted && state.values.curveFitMode == 1 &&
                    index < coefficientCount);
        ShowPair(window, kCurveColorId, selectedModel);
        ShowPair(window, kCurveWidthId, selectedModel);
        ShowPair(window, kCurveOpacityId, selectedModel);
    }
}

void ApplyCollapsedSectionVisibility(PageState& state)
{
    if (state.context.editorTarget != Workflow::EditorTarget::Chart &&
        state.context.editorTarget != Workflow::EditorTarget::Style &&
        state.context.editorTarget != Workflow::EditorTarget::Analysis &&
        state.context.editorTarget != Workflow::EditorTarget::Animation) return;
    for (HWND control : state.controls)
    {
        if (!control) continue;
        const int id = GetDlgCtrlID(control);
        const auto owner = state.controlSections.find(id);
        if (owner == state.controlSections.end() || owner->second < 0 ||
            id == kSectionLabelBaseId + owner->second) continue;
        if (state.collapsedSections.IsCollapsed(owner->second))
            ShowWindow(control, SW_HIDE);
    }
}

void CreatePageControls(HWND window, PageState& state)
{
    DestroyControls(state);
#if defined(_DEBUG)
    if (state.context.editorTarget == Workflow::EditorTarget::Function)
    {
        state.functionGeometrySession = GetTickCount64();
        state.functionGeometryPass = 0;
        std::wostringstream line;
        line << L"[FUNCTION_GEOMETRY_SESSION] pid=" << GetCurrentProcessId()
            << L" thread=" << GetCurrentThreadId()
            << L" session=" << state.functionGeometrySession
            << L" page=" << window;
        WriteFunctionGeometryDiagnostic(line.str());
    }
#endif
    AddLabel(window, state, L"", kTitleId);
    AddLabel(window, state, L"", kSubtitleId);
    AddLabel(window, state, L"", kContextId);
    AddLabel(window, state, L"", kContextDescriptionId);
    AddLabel(window, state, L"", kStatusId);

    if (!state.model.CanMutate()) return;
    switch (state.context.editorTarget)
    {
    case Workflow::EditorTarget::Data:
        AddSectionLabel(window, state, Tr(L"Data source", L"資料來源"), 3);
        AddButton(window, state, Tr(L"Import / Reload...", L"匯入／重新載入..."),
            kImportDataId);
        AddButton(window, state, Tr(L"Data Operations & Statistics...",
            L"\u8cc7\u6599\u904b\u7b97\u8207\u7d71\u8a08..."),
            kDatasetOperationsId);
        AddLabel(window, state, Tr(L"X mapping", L"X 對應"), kXModeId + 100);
        AddComboItems(AddCombo(window, state, kXModeId),
            {Tr(L"Ordinal index", L"序號索引"), Tr(L"Explicit X", L"明確 X")});
        AddSectionLabel(window, state, Tr(L"Data values", L"資料數值"), 0);
        AddLabel(window, state, Tr(L"Values (one per line)", L"數值（每行一筆）"), kValuesId + 100);
        AddEdit(window, state, kValuesId, true);
        AddLabel(window, state, L"", kCountId);
        AddLabel(window, state, Tr(L"Explicit X (one per line)", L"明確 X（每行一筆）"),
            kXValuesId + 100);
        AddEdit(window, state, kXValuesId, true);
        AddSectionLabel(window, state, Tr(L"Data transformation", L"資料轉換"), 4);
        AddLabel(window, state, Tr(L"Value mode", L"數值模式"), kValueModeId + 100);
        AddComboItems(AddCombo(window, state, kValueModeId), {
            Tr(L"Original", L"原始資料"), Tr(L"Difference", L"差值"),
            Tr(L"Change rate", L"變化率"),
            Tr(L"Difference from mean", L"與平均值差異")});
        break;
    case Workflow::EditorTarget::Chart:
        AddSectionLabel(window, state, Tr(L"Data source", L"資料來源"), 0);
        AddLabel(window, state, L"", kTargetLabelId);
        AddLabel(window, state, L"", kDatasetSourceId);
        AddLabel(window, state, Tr(L"Chart data source",
            L"\u5716\u8868\u8cc7\u6599\u4f86\u6e90"),
            kDatasetAnalysisSourceId + 100);
        AddComboItems(AddCombo(window, state, kDatasetAnalysisSourceId), {
            Tr(L"Original Dataset", L"\u539f\u59cb\u8cc7\u6599\u96c6"),
            Tr(L"Filtered Dataset", L"\u7be9\u9078\u5f8c\u8cc7\u6599\u96c6"),
            Tr(L"Dataset with Derived Columns", L"\u542b\u884d\u751f\u6b04\u4f4d\u7684\u8cc7\u6599\u96c6"),
            Tr(L"Grouped / Aggregated Result", L"\u5206\u7d44\uff0f\u5f59\u7e3d\u7d50\u679c")});
        AddLabel(window, state, Tr(L"Mapping", L"映射"),
            kDatasetMappingModeId + 100);
        AddComboItems(AddCombo(window, state, kDatasetMappingModeId),
            {Tr(L"Automatic", L"自動"), Tr(L"Explicit", L"明確指定")});
        AddLabel(window, state, Tr(L"X column", L"X 欄"),
            kDatasetXColumnId + 100);
        AddCombo(window, state, kDatasetXColumnId);
        AddLabel(window, state, Tr(L"Y column", L"Y 欄"),
            kDatasetYColumnId + 100);
        AddCombo(window, state, kDatasetYColumnId);
        AddLabel(window, state, Tr(L"Additional value columns (Ctrl/Shift-click)",
            L"其他數值欄位（Ctrl/Shift 複選）"),
            kDatasetAdditionalValuesId + 100);
        AddControl(window, state, L"LISTBOX", L"",
            LBS_EXTENDEDSEL | LBS_NOINTEGRALHEIGHT | LBS_NOTIFY |
                WS_VSCROLL | WS_TABSTOP,
            kDatasetAdditionalValuesId, WS_EX_CLIENTEDGE);
        AddLabel(window, state, Tr(L"Series / Group", L"數列／群組"),
            kDatasetGroupColumnId + 100);
        AddCombo(window, state, kDatasetGroupColumnId);
        AddLabel(window, state, Tr(L"Series partition", L"數列分組"),
            kDatasetSeriesColumnId + 100);
        AddCombo(window, state, kDatasetSeriesColumnId);
        AddLabel(window, state, Tr(L"Legend", L"圖例"),
            kDatasetLegendModeId + 100);
        AddComboItems(AddCombo(window, state, kDatasetLegendModeId),
            {Tr(L"Automatic", L"自動"), Tr(L"Custom", L"自訂"),
             Tr(L"Hidden", L"隱藏")});
        AddLabel(window, state, Tr(L"Legend names (value-column order)",
            L"圖例名稱（依數值欄順序）"), kDatasetLegendLabelsId + 100);
        AddEdit(window, state, kDatasetLegendLabelsId);
        AddLabel(window, state, Tr(L"Presentation", L"呈現方式"),
            kDatasetPresentationModeId + 100);
        AddComboItems(AddCombo(window, state, kDatasetPresentationModeId),
            {Tr(L"Combined", L"合併"), Tr(L"Tabbed", L"分頁"),
             Tr(L"Comparison", L"比較")});
        AddLabel(window, state, Tr(L"Active series view", L"作用中數列視圖"),
            kDatasetPresentationViewId + 100);
        AddCombo(window, state, kDatasetPresentationViewId);
        AddLabel(window, state, Tr(L"Tab type", L"Tab 類型"),
            kDatasetTabTypeId + 100);
        AddComboItems(AddCombo(window, state, kDatasetTabTypeId),
            {Tr(L"Series", L"數列"), Tr(L"Data View", L"資料視圖")});
        AddLabel(window, state, Tr(L"Data View dimension", L"資料視圖維度"),
            kDatasetViewDimensionId + 100);
        AddCombo(window, state, kDatasetViewDimensionId);
        AddLabel(window, state, Tr(L"View ordering", L"視圖順序"),
            kDatasetViewOrderingId + 100);
        AddComboItems(AddCombo(window, state, kDatasetViewOrderingId),
            {Tr(L"Source order", L"原始順序"), Tr(L"Key ascending", L"鍵值遞增")});
        AddLabel(window, state, Tr(L"Missing dimension key", L"缺失維度鍵"),
            kDatasetMissingKeyId + 100);
        AddComboItems(AddCombo(window, state, kDatasetMissingKeyId),
            {Tr(L"Exclude", L"排除"), Tr(L"Separate tab", L"獨立分頁")});
        AddLabel(window, state, Tr(L"Tab transition", L"分頁轉場"),
            kDatasetViewTransitionId + 100);
        AddComboItems(AddCombo(window, state, kDatasetViewTransitionId),
            {Tr(L"Instant", L"立即"), Tr(L"Crossfade", L"交叉淡化"),
             Tr(L"Slide", L"滑動"), Tr(L"Reveal", L"揭示")});
        AddLabel(window, state, Tr(L"Transition duration (ms)", L"轉場時間 (ms)"),
            kDatasetViewDurationId + 100);
        AddEdit(window, state, kDatasetViewDurationId);
        AddLabel(window, state, Tr(L"Transition easing", L"轉場緩動"),
            kDatasetViewEasingId + 100);
        AddComboItems(AddCombo(window, state, kDatasetViewEasingId),
            {L"Linear", L"Ease In", L"Ease Out", L"Ease In Out"});
        AddLabel(window, state, Tr(L"Bar layout", L"長條配置"),
            kDatasetBarLayoutId + 100);
        AddComboItems(AddCombo(window, state, kDatasetBarLayoutId),
            {Tr(L"Grouped", L"群組"), Tr(L"Stacked", L"堆疊")});
        AddLabel(window, state, Tr(L"Histogram", L"直方圖"),
            kDatasetHistogramModeId + 100);
        AddComboItems(AddCombo(window, state, kDatasetHistogramModeId),
            {Tr(L"Off", L"關閉"), Tr(L"Frequency", L"次數"),
             Tr(L"Relative frequency", L"相對次數"),
             Tr(L"Density", L"密度")});
        AddLabel(window, state, Tr(L"Histogram bins", L"直方圖組數"),
            kDatasetHistogramBinCountId + 100);
        AddEdit(window, state, kDatasetHistogramBinCountId);
        AddLabel(window, state, Tr(L"Bin edges (optional)", L"組界（選填）"),
            kDatasetHistogramEdgesId + 100);
        AddEdit(window, state, kDatasetHistogramEdgesId);
        AddLabel(window, state, L"", kDatasetMappingStatusId);
        if (state.model.relatedDataNode)
            AddButton(window, state, Tr(L"Go to Data", L"前往資料"), kNavigateDataId);
        AddSectionLabel(window, state, Tr(L"Chart", L"圖表"), 1);
        AddLabel(window, state, Tr(L"Chart type", L"圖表類型"), kChartTypeId + 100);
        {
            HWND combo = AddCombo(window, state, kChartTypeId);
            for (const auto& descriptor : kSupportedChartTypes)
                SendMessageW(combo, CB_ADDSTRING, 0,
                    reinterpret_cast<LPARAM>(descriptor.shortName.data()));
        }
        AddSectionLabel(window, state, Tr(L"Canvas size", L"畫布尺寸"), 2);
        AddLabel(window, state, Tr(L"Width", L"寬度"), kWidthId + 100);
        AddEdit(window, state, kWidthId);
        AddLabel(window, state, Tr(L"Height", L"高度"), kHeightId + 100);
        AddEdit(window, state, kHeightId);
        AddSectionLabel(window, state, Tr(L"Chart structure", L"圖表結構"), 3);
        AddLabel(window, state, Tr(L"Baseline", L"基準線"), kBarBaselineModeId + 100);
        AddComboItems(AddCombo(window, state, kBarBaselineModeId),
            {Tr(L"Zero", L"零"), Tr(L"Custom", L"自訂")});
        AddLabel(window, state, Tr(L"Custom baseline", L"自訂基準"), kCustomBarBaselineId + 100);
        AddEdit(window, state, kCustomBarBaselineId);
        AddLabel(window, state, Tr(L"Bar spacing", L"長條間距"), kBarSpacingId + 100);
        AddEdit(window, state, kBarSpacingId);
        AddLabel(window, state, Tr(L"Polar style", L"極座標樣式"), kPolarStyleId + 100);
        AddComboItems(AddCombo(window, state, kPolarStyleId), {L"Pie", L"Rose"});
        AddLabel(window, state, Tr(L"Direction", L"方向"), kPolarDirectionId + 100);
        AddComboItems(AddCombo(window, state, kPolarDirectionId),
            {Tr(L"Clockwise", L"順時針"), Tr(L"Counter-clockwise", L"逆時針")});
        AddLabel(window, state, Tr(L"Start angle", L"起始角度"), kPolarStartAngleId + 100);
        AddEdit(window, state, kPolarStartAngleId);
        AddLabel(window, state, Tr(L"Inner radius", L"內半徑"), kPolarInnerRadiusId + 100);
        AddEdit(window, state, kPolarInnerRadiusId);
        AddLabel(window, state, Tr(L"Box orientation", L"盒鬚圖方向"), kBoxOrientationId + 100);
        AddComboItems(AddCombo(window, state, kBoxOrientationId),
            {Tr(L"Vertical", L"垂直"), Tr(L"Horizontal", L"水平")});
        AddLabel(window, state, Tr(L"Whisker mode", L"鬚線模式"), kBoxWhiskerModeId + 100);
        AddComboItems(AddCombo(window, state, kBoxWhiskerModeId),
            {Tr(L"Min / Max", L"最小值／最大值"), L"1.5 x IQR"});
        AddLabel(window, state, Tr(L"Box width", L"盒寬"), kBoxWidthId + 100);
        AddEdit(window, state, kBoxWidthId);
        AddLabel(window, state, Tr(L"Rows", L"列數"), kHeatmapRowsId + 100);
        AddEdit(window, state, kHeatmapRowsId);
        AddLabel(window, state, Tr(L"Columns", L"欄數"), kHeatmapColumnsId + 100);
        AddEdit(window, state, kHeatmapColumnsId);
        AddLabel(window, state, Tr(L"Cell spacing", L"儲存格間距"), kHeatmapSpacingId + 100);
        AddEdit(window, state, kHeatmapSpacingId);
        AddLabel(window, state, Tr(L"Default value", L"預設值"), kHeatmapDefaultId + 100);
        AddEdit(window, state, kHeatmapDefaultId);
        AddLabel(window, state, Tr(L"Distribution mode", L"分佈模式"), kDistributionFitModeId + 100);
        AddComboItems(AddCombo(window, state, kDistributionFitModeId),
            {L"Normal", L"KDE", L"Normal + KDE"});
        AddLabel(window, state, Tr(L"Distribution extent", L"分佈範圍"), kDistributionExtentId + 100);
        AddEdit(window, state, kDistributionExtentId);
        AddLabel(window, state, Tr(L"KDE bandwidth", L"KDE 頻寬"), kKdeBandwidthModeId + 100);
        AddComboItems(AddCombo(window, state, kKdeBandwidthModeId),
            {Tr(L"Automatic", L"自動"), Tr(L"Manual", L"手動")});
        AddLabel(window, state, Tr(L"Manual bandwidth", L"手動頻寬"), kKdeManualBandwidthId + 100);
        AddEdit(window, state, kKdeManualBandwidthId);
        AddLabel(window, state, Tr(L"Live Preview", L"即時預覽"), kPreviewLabelId);
        AddControl(window, state, L"STATIC", L"", SS_OWNERDRAW,
            kPreviewSurfaceId);
        AddControl(window, state, L"STATIC", L"",
            SS_OWNERDRAW | SS_NOTIFY | WS_TABSTOP, kDatasetTabStripId);
        break;
    case Workflow::EditorTarget::Style:
        AddSectionLabel(window, state, Tr(L"Target", L"作用對象"), 0);
        AddLabel(window, state, L"", kTargetLabelId);
        if (state.model.canonicalVisualTargets.size() <= 1)
            AddButton(window, state, Tr(L"Go to Chart", L"前往圖表"),
                kNavigateOwnerId);
        else AddTargetSelectorControls(window, state);
        AddSectionLabel(window, state, Tr(L"Appearance", L"外觀"), 1);
        AddLabel(window, state, Tr(L"Series colors", L"系列色彩"),
            kSeriesColorModeId + 100);
        {
            const HWND combo = AddCombo(window, state, kSeriesColorModeId);
            AddTypedComboItem(combo, Tr(L"Data colors", L"資料色彩"),
                static_cast<int>(ColorRules::ColorMode::Custom));
            AddTypedComboItem(combo, Tr(L"Primary color", L"主要顏色"),
                static_cast<int>(ColorRules::ColorMode::Unified));
            AddTypedComboItem(combo, Tr(L"Palette", L"調色盤"),
                static_cast<int>(ColorRules::ColorMode::Palette));
        }
        AddLabel(window, state, Tr(L"Palette", L"調色盤"),
            kSeriesPaletteId + 100);
        {
            const HWND combo = AddCombo(window, state, kSeriesPaletteId);
            AddTypedComboItem(combo, Tr(L"Default", L"預設"), 0);
            AddTypedComboItem(combo, Tr(L"Warm", L"暖色"), 1);
            AddTypedComboItem(combo, Tr(L"Cool", L"冷色"), 2);
            AddTypedComboItem(combo, Tr(L"Monochrome", L"單色"), 3);
        }
        AddLabel(window, state, Tr(L"Primary color", L"主要顏色"), kPrimaryColorId + 100);
        AddButton(window, state, L"", kPrimaryColorId);
        AddLabel(window, state, Tr(L"Border color", L"邊框顏色"), kBorderColorId + 100);
        AddButton(window, state, L"", kBorderColorId);
        AddLabel(window, state, Tr(L"Border width", L"邊框寬度"), kBorderWidthId + 100);
        AddEdit(window, state, kBorderWidthId);
        AddLabel(window, state, Tr(L"Opacity", L"透明度"), kOpacityId + 100);
        AddEdit(window, state, kOpacityId);
        AddSectionLabel(window, state, Tr(L"Line / marker / axis", L"線條／標記／座標軸"), 2);
        AddLabel(window, state, Tr(L"Line style", L"線條樣式"), kLineStyleId + 100);
        AddComboItems(AddCombo(window, state, kLineStyleId),
            {Tr(L"Solid", L"實線"), Tr(L"Dashed", L"虛線"), Tr(L"Dotted", L"點線")});
        AddLabel(window, state, Tr(L"Marker", L"標記"), kMarkerShapeId + 100);
        AddComboItems(AddCombo(window, state, kMarkerShapeId),
            {Tr(L"Circle", L"圓形"), Tr(L"Square", L"方形"), Tr(L"Diamond", L"菱形")});
        AddLabel(window, state, Tr(L"Marker size", L"標記大小"), kMarkerSizeId + 100);
        AddEdit(window, state, kMarkerSizeId);
        AddLabel(window, state, Tr(L"Axis color", L"座標軸顏色"), kAxisColorId + 100);
        AddButton(window, state, L"", kAxisColorId);
        AddLabel(window, state, Tr(L"Axis width", L"座標軸寬度"), kAxisWidthId + 100);
        AddEdit(window, state, kAxisWidthId);
        AddLabel(window, state, Tr(L"Axis opacity", L"座標軸透明度"), kAxisOpacityId + 100);
        AddEdit(window, state, kAxisOpacityId);
        AddSectionLabel(window, state, Tr(L"Axis presentation", L"座標軸呈現"), 4);
        AddButton(window, state, Tr(L"Show X axis", L"顯示 X 軸"), kShowXAxisId, BS_AUTOCHECKBOX);
        AddButton(window, state, Tr(L"Show Y axis", L"顯示 Y 軸"), kShowYAxisId, BS_AUTOCHECKBOX);
        AddButton(window, state, Tr(L"Show X ticks", L"顯示 X 刻度"), kShowXTicksId, BS_AUTOCHECKBOX);
        AddButton(window, state, Tr(L"Show Y ticks", L"顯示 Y 刻度"), kShowYTicksId, BS_AUTOCHECKBOX);
        AddButton(window, state, Tr(L"Show X labels", L"顯示 X 標籤"), kShowXLabelsId, BS_AUTOCHECKBOX);
        AddButton(window, state, Tr(L"Show Y labels", L"顯示 Y 標籤"), kShowYLabelsId, BS_AUTOCHECKBOX);
        AddLabel(window, state, Tr(L"Tick length", L"刻度長度"), kAxisTickLengthId + 100); AddEdit(window, state, kAxisTickLengthId);
        AddLabel(window, state, Tr(L"Label size", L"標籤大小"), kAxisLabelSizeId + 100); AddEdit(window, state, kAxisLabelSizeId);
        AddLabel(window, state, Tr(L"Label color", L"標籤顏色"), kAxisLabelColorModeId + 100);
        AddComboItems(AddCombo(window, state, kAxisLabelColorModeId), {Tr(L"Follow axis", L"跟隨座標軸"), Tr(L"Custom", L"自訂")});
        AddLabel(window, state, Tr(L"Custom label color", L"自訂標籤顏色"), kAxisLabelColorId + 100); AddButton(window, state, L"", kAxisLabelColorId);
        AddButton(window, state, Tr(L"X axis title", L"X 軸標題"), kXAxisTitleEnabledId, BS_AUTOCHECKBOX);
        AddLabel(window, state, Tr(L"X title text", L"X 標題文字"), kXAxisTitleTextId + 100); AddEdit(window, state, kXAxisTitleTextId);
        AddButton(window, state, Tr(L"Y axis title", L"Y 軸標題"), kYAxisTitleEnabledId, BS_AUTOCHECKBOX);
        AddLabel(window, state, Tr(L"Y title text", L"Y 標題文字"), kYAxisTitleTextId + 100); AddEdit(window, state, kYAxisTitleTextId);
        AddLabel(window, state, Tr(L"Title size", L"標題大小"), kAxisTitleSizeId + 100); AddEdit(window, state, kAxisTitleSizeId);
        AddLabel(window, state, Tr(L"Title color", L"標題顏色"), kAxisTitleColorModeId + 100);
        AddComboItems(AddCombo(window, state, kAxisTitleColorModeId), {Tr(L"Follow axis", L"跟隨座標軸"), Tr(L"Custom", L"自訂")});
        AddLabel(window, state, Tr(L"Custom title color", L"自訂標題顏色"), kAxisTitleColorId + 100); AddButton(window, state, L"", kAxisTitleColorId);
        AddLabel(window, state, Tr(L"X axis position", L"X 軸位置"), kXAxisPositionId + 100);
        AddComboItems(AddCombo(window, state, kXAxisPositionId),
            {Tr(L"Bottom", L"底部"), Tr(L"Top", L"頂部"),
             Tr(L"Zero", L"零值"), Tr(L"Custom", L"自訂")});
        AddLabel(window, state, Tr(L"X custom value", L"X 自訂值"), kXAxisCustomValueId + 100); AddEdit(window, state, kXAxisCustomValueId);
        AddLabel(window, state, Tr(L"Y axis position", L"Y 軸位置"), kYAxisPositionId + 100);
        AddComboItems(AddCombo(window, state, kYAxisPositionId),
            {Tr(L"Left", L"左側"), Tr(L"Right", L"右側"),
             Tr(L"Zero", L"零值"), Tr(L"Custom", L"自訂")});
        AddLabel(window, state, Tr(L"Y custom value", L"Y 自訂值"), kYAxisCustomValueId + 100); AddEdit(window, state, kYAxisCustomValueId);
        AddLabel(window, state, Tr(L"Title position", L"標題位置"), kAxisTitlePositionId + 100);
        AddComboItems(AddCombo(window, state, kAxisTitlePositionId),
            {Tr(L"Plot edge", L"繪圖邊緣"), Tr(L"Follow axis", L"跟隨座標軸")});
        AddButton(window, state, Tr(L"Reset Axis Layout", L"重設座標軸配置"), kResetAxisLayoutId);
        AddSectionLabel(window, state, Tr(L"Background", L"背景"), 5);
        AddButton(window, state, Tr(L"Background image", L"背景圖片"), kBackgroundImageEnabledId, BS_AUTOCHECKBOX);
        AddLabel(window, state, Tr(L"Image path", L"圖片路徑"), kBackgroundImagePathId + 100); AddEdit(window, state, kBackgroundImagePathId);
        AddButton(window, state, Tr(L"Browse...", L"瀏覽..."),
            kBackgroundImageBrowseId);
        AddLabel(window, state, Tr(L"Fit mode", L"縮放模式"), kBackgroundImageFitId + 100);
        AddComboItems(AddCombo(window, state, kBackgroundImageFitId), {Tr(L"Fit", L"符合"), Tr(L"Fill", L"填滿"), Tr(L"Stretch", L"拉伸"), Tr(L"Original", L"原始大小")});
        AddLabel(window, state, Tr(L"Image opacity", L"圖片透明度"), kBackgroundImageOpacityId + 100); AddEdit(window, state, kBackgroundImageOpacityId);
        AddLabel(window, state, Tr(L"Image scale", L"圖片縮放"), kBackgroundImageScaleId + 100); AddEdit(window, state, kBackgroundImageScaleId);
        AddSectionLabel(window, state, Tr(L"Chart context", L"圖表情境"), 6);
        AddLabel(window, state, Tr(L"Bar colors", L"長條顏色"), kBarColorModeId + 100);
        AddComboItems(AddCombo(window, state, kBarColorModeId), {Tr(L"Series", L"系列"), Tr(L"Positive / negative", L"正值／負值")});
        AddLabel(window, state, Tr(L"Positive color", L"正值顏色"), kPositiveBarColorId + 100); AddButton(window, state, L"", kPositiveBarColorId);
        AddLabel(window, state, Tr(L"Negative color", L"負值顏色"), kNegativeBarColorId + 100); AddButton(window, state, L"", kNegativeBarColorId);
        AddButton(window, state, Tr(L"Slice border", L"扇區邊框"), kPolarBorderEnabledId, BS_AUTOCHECKBOX);
        AddLabel(window, state, Tr(L"Box fill color", L"盒體填色"), kBoxFillColorId + 100); AddButton(window, state, L"", kBoxFillColorId);
        AddLabel(window, state, Tr(L"Box fill opacity", L"盒體透明度"), kBoxFillOpacityId + 100); AddEdit(window, state, kBoxFillOpacityId);
        AddLabel(window, state, Tr(L"Box border color", L"盒框顏色"), kBoxBorderColorId + 100); AddButton(window, state, L"", kBoxBorderColorId);
        AddLabel(window, state, Tr(L"Box border width", L"盒框寬度"), kBoxBorderWidthId + 100); AddEdit(window, state, kBoxBorderWidthId);
        AddLabel(window, state, Tr(L"Median color", L"中位數顏色"), kBoxMedianColorId + 100); AddButton(window, state, L"", kBoxMedianColorId);
        AddLabel(window, state, Tr(L"Median width", L"中位數線寬"), kBoxMedianWidthId + 100); AddEdit(window, state, kBoxMedianWidthId);
        AddLabel(window, state, Tr(L"Whisker color", L"鬚線顏色"), kBoxWhiskerColorId + 100); AddButton(window, state, L"", kBoxWhiskerColorId);
        AddLabel(window, state, Tr(L"Whisker width", L"鬚線寬度"), kBoxWhiskerWidthId + 100); AddEdit(window, state, kBoxWhiskerWidthId);
        AddLabel(window, state, Tr(L"Whisker cap size", L"鬚線端帽大小"), kBoxWhiskerCapSizeId + 100); AddEdit(window, state, kBoxWhiskerCapSizeId);
        AddLabel(window, state, Tr(L"Low color", L"低值顏色"), kHeatmapLowColorId + 100); AddButton(window, state, L"", kHeatmapLowColorId);
        AddLabel(window, state, Tr(L"High color", L"高值顏色"), kHeatmapHighColorId + 100); AddButton(window, state, L"", kHeatmapHighColorId);
        AddButton(window, state, Tr(L"Value labels", L"數值標籤"), kHeatmapValueLabelsId, BS_AUTOCHECKBOX);
        AddLabel(window, state, Tr(L"Value label color", L"數值標籤顏色"), kHeatmapValueLabelColorId + 100); AddButton(window, state, L"", kHeatmapValueLabelColorId);
        AddLabel(window, state, Tr(L"Value label size", L"數值標籤大小"), kHeatmapValueLabelSizeId + 100); AddEdit(window, state, kHeatmapValueLabelSizeId);
        AddButton(window, state, Tr(L"Category labels", L"分類標籤"), kHeatmapCategoryLabelsId, BS_AUTOCHECKBOX);
        AddButton(window, state, Tr(L"Color legend", L"色彩圖例"), kHeatmapLegendId, BS_AUTOCHECKBOX);
        AddSectionLabel(window, state, Tr(L"Distribution appearance", L"分佈外觀"), 3);
        AddLabel(window, state, Tr(L"Normal curve color", L"常態曲線顏色"), kDistributionCurveColorId + 100);
        AddButton(window, state, L"", kDistributionCurveColorId);
        AddLabel(window, state, Tr(L"Normal curve width", L"常態曲線寬度"), kDistributionCurveWidthId + 100);
        AddEdit(window, state, kDistributionCurveWidthId);
        AddLabel(window, state, Tr(L"KDE curve color", L"KDE 曲線顏色"), kKdeCurveColorId + 100);
        AddButton(window, state, L"", kKdeCurveColorId);
        AddLabel(window, state, Tr(L"KDE curve width", L"KDE 曲線寬度"), kKdeCurveWidthId + 100);
        AddEdit(window, state, kKdeCurveWidthId);
        AddLabel(window, state, Tr(L"KDE region opacity", L"KDE 區域透明度"), kKdeRegionOpacityId + 100);
        AddEdit(window, state, kKdeRegionOpacityId);
        AddLabel(window, state, Tr(L"Live Preview", L"即時預覽"), kPreviewLabelId);
        AddControl(window, state, L"STATIC", L"", SS_OWNERDRAW,
            kPreviewSurfaceId);
        break;
    case Workflow::EditorTarget::Analysis:
        AddSectionLabel(window, state, Tr(L"Target", L"目標"), 0);
        AddLabel(window, state, L"", kTargetLabelId);
        AddButton(window, state, Tr(L"Go to Chart", L"前往圖表"),
            kNavigateOwnerId);
        AddSectionLabel(window, state,
            Tr(L"Statistical overlays", L"統計疊加"), 1);
        AddButton(window, state, Tr(L"Mean line", L"平均線"),
            kMeanLineEnabledId, BS_AUTOCHECKBOX);
        AddButton(window, state,
            Tr(L"Above / below mean coloring", L"高於／低於平均值著色"),
            kAboveBelowMeanEnabledId, BS_AUTOCHECKBOX);
        AddButton(window, state,
            Tr(L"Mean-difference area", L"平均差異區域"),
            kMeanAreaEnabledId, BS_AUTOCHECKBOX);
        AddLabel(window, state, Tr(L"Area opacity", L"區域透明度"),
            kMeanAreaOpacityId + 100);
        AddEdit(window, state, kMeanAreaOpacityId);
        AddButton(window, state,
            Tr(L"Standard deviation band", L"標準差帶"),
            kSdBandEnabledId, BS_AUTOCHECKBOX);
        AddLabel(window, state,
            Tr(L"Standard deviation multiplier", L"標準差倍數"),
            kSdMultiplierId + 100);
        AddEdit(window, state, kSdMultiplierId);
        AddButton(window, state, Tr(L"Regression", L"迴歸"),
            kRegressionEnabledId, BS_AUTOCHECKBOX);
        AddButton(window, state, Tr(L"Residual lines", L"殘差線"),
            kResidualLinesEnabledId, BS_AUTOCHECKBOX);
        AddSectionLabel(window, state,
            Tr(L"Outlier detection", L"離群值偵測"), 2);
        AddLabel(window, state, Tr(L"Detection mode", L"偵測模式"),
            kOutlierModeId + 100);
        AddComboItems(AddCombo(window, state, kOutlierModeId),
            {Tr(L"Off", L"關閉"), L"IQR", L"Z-Score"});
        AddLabel(window, state, L"IQR", kOutlierIqrId + 100);
        AddEdit(window, state, kOutlierIqrId);
        AddLabel(window, state, L"Z", kOutlierZId + 100);
        AddEdit(window, state, kOutlierZId);
        AddLabel(window, state, Tr(L"Outlier size", L"離群值大小"),
            kOutlierSizeId + 100);
        AddEdit(window, state, kOutlierSizeId);
        AddSectionLabel(window, state, Tr(L"Curve / data fitting",
            L"曲線／資料擬合"), 3);
        AddButton(window, state, Tr(L"Enable fitted curve", L"啟用擬合曲線"),
            kCurveEnabledId, BS_AUTOCHECKBOX);
        AddLabel(window, state, Tr(L"Model", L"模型"), kCurveModelId + 100);
        AddComboItems(AddCombo(window, state, kCurveModelId),
            {Tr(L"None", L"無"), Tr(L"Linear", L"線性"),
             Tr(L"Polynomial", L"多項式"),
             Tr(L"Moving average", L"移動平均")});
        AddLabel(window, state, Tr(L"Fit mode", L"擬合模式"),
            kCurveFitModeId + 100);
        AddComboItems(AddCombo(window, state, kCurveFitModeId),
            {Tr(L"Automatic", L"自動"), Tr(L"Manual", L"手動")});
        AddLabel(window, state, Tr(L"Polynomial degree", L"多項式次數"),
            kCurveDegreeId + 100);
        AddComboItems(AddCombo(window, state, kCurveDegreeId),
            {L"2", L"3", L"4", L"5"});
        AddLabel(window, state, Tr(L"Moving-average window", L"移動平均視窗"),
            kCurveWindowId + 100);
        AddEdit(window, state, kCurveWindowId);
        for (int index = 0; index < 6; ++index)
        {
            const std::wstring label = L"c" + std::to_wstring(index);
            AddLabel(window, state, label.c_str(),
                kCurveCoefficientBaseId + index + 100);
            AddEdit(window, state, kCurveCoefficientBaseId + index);
        }
        AddLabel(window, state, Tr(L"Curve color", L"曲線顏色"),
            kCurveColorId + 100);
        AddButton(window, state, L"", kCurveColorId);
        AddLabel(window, state, Tr(L"Curve width", L"曲線寬度"),
            kCurveWidthId + 100);
        AddEdit(window, state, kCurveWidthId);
        AddLabel(window, state, Tr(L"Curve opacity", L"曲線不透明度"),
            kCurveOpacityId + 100);
        AddEdit(window, state, kCurveOpacityId);
        AddLabel(window, state, Tr(L"Live Preview", L"即時預覽"),
            kPreviewLabelId);
        AddControl(window, state, L"STATIC", L"", SS_OWNERDRAW,
            kPreviewSurfaceId);
        break;
    case Workflow::EditorTarget::Animation:
        AddSectionLabel(window, state, Tr(L"Target", L"作用對象"), 0);
        AddLabel(window, state, L"", kTargetLabelId);
        if (state.model.canonicalVisualTargets.size() <= 1)
            AddButton(window, state, Tr(L"Go to Chart", L"前往圖表"),
                kNavigateOwnerId);
        else AddTargetSelectorControls(window, state);
        AddSectionLabel(window, state, Tr(L"Live animation preview", L"即時動畫預覽"), 1);
        AddControl(window, state, L"STATIC", L"", SS_OWNERDRAW,
            kPreviewSurfaceId);
        AddLabel(window, state, Tr(L"Preview position", L"預覽位置"),
            kPreviewProgressId + 100);
        {
            HWND slider = AddControl(window, state, TRACKBAR_CLASSW, L"",
                TBS_HORZ | TBS_AUTOTICKS | TBS_NOTICKS | WS_TABSTOP,
                kPreviewSliderId);
            SendMessageW(slider, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        }
        AddEdit(window, state, kPreviewProgressId);
        AddSectionLabel(window, state, Tr(L"Time source", L"時間來源"), 5);
        AddLabel(window, state, Tr(L"Source", L"來源"),
            kAnimationTimeSourceId + 100);
        AddComboItems(AddCombo(window, state, kAnimationTimeSourceId),
            {Tr(L"Internal Playback", L"內部播放"),
             Tr(L"AviUtl2 Host", L"AviUtl2 Host")});
        AddLabel(window, state, Tr(L"Preview duration", L"預覽時間"),
            kAnimationDurationId + 100);
        AddEdit(window, state, kAnimationDurationId);
        AddLabel(window, state, Tr(L"Host start", L"Host 起點"),
            kAnimationHostStartId + 100);
        AddEdit(window, state, kAnimationHostStartId);
        AddLabel(window, state, Tr(L"Host end", L"Host 終點"),
            kAnimationHostEndId + 100);
        AddEdit(window, state, kAnimationHostEndId);
        AddButton(window, state, Tr(L"Preview Play", L"預覽播放"),
            kAnimationPlayId);
        AddButton(window, state, Tr(L"Preview Stop", L"停止預覽"),
            kAnimationStopId);
        AddSectionLabel(window, state, Tr(L"Animation", L"動畫"), 2);
        AddButton(window, state, Tr(L"Enable animation", L"啟用動畫"),
            kAnimationEnabledId, BS_AUTOCHECKBOX);
        AddLabel(window, state, Tr(L"Mode", L"模式"), kAnimationModeId + 100);
        {
            HWND combo = AddCombo(window, state, kAnimationModeId);
            AddAnimationMode(combo, Tr(L"None", L"無"), 0);
            AddAnimationMode(combo, Tr(L"Grow", L"成長"), 3);
            AddAnimationMode(combo, Tr(L"Directional Sweep", L"方向掃掠"), 4);
            AddAnimationMode(combo, Tr(L"Fade", L"淡入"), 5);
            AddAnimationMode(combo, Tr(L"Center Expand", L"中心展開"), 7);
        }
        AddLabel(window, state, Tr(L"Easing", L"緩動"), kAnimationEasingId + 100);
        AddComboItems(AddCombo(window, state, kAnimationEasingId),
            {L"Linear", L"Ease In", L"Ease Out", L"Ease In Out"});
        if (Workflow::HasProjectionControlGroup(state.model.controls,
            Workflow::ProjectionControlGroup::AnimationReveal))
        {
            AddLabel(window, state, Tr(L"Reveal", L"揭示"), kRevealModeId + 100);
            AddComboItems(AddCombo(window, state, kRevealModeId),
                {L"Together", L"Sequential"});
        }
        if (Workflow::HasProjectionControlGroup(state.model.controls,
            Workflow::ProjectionControlGroup::AnimationGrow))
        {
            AddLabel(window, state, Tr(L"Grow", L"成長"), kGrowModeId + 100);
            AddComboItems(AddCombo(window, state, kGrowModeId),
                {L"Baseline", L"Center"});
        }
        AddSectionLabel(window, state, Tr(L"Output range", L"輸出範圍"), 3);
        AddLabel(window, state, Tr(L"Start", L"起點"), kStartValueId + 100);
        AddEdit(window, state, kStartValueId);
        AddLabel(window, state, Tr(L"End", L"終點"), kEndValueId + 100);
        AddEdit(window, state, kEndValueId);
        AddSectionLabel(window, state, Tr(L"Animation curve", L"動畫曲線"), 4);
        AddLabel(window, state,
            Tr(L"Drag curve nodes and tangent handles to shape the timing.",
                L"拖曳曲線節點與切線控制點以調整時間變化。"),
            kCurveEditorLabelId);
        AddControl(window, state, L"DataVisualizationCurveEditor", L"",
            WS_TABSTOP, kWorkflowCurveEditorId, WS_EX_CLIENTEDGE);
        break;
    case Workflow::EditorTarget::Function:
        AddSectionLabel(window, state,
            GetString(UIStringKey::WorkflowFunctionDefinition).data(), 0);
        state.functionSurface = CreateNaturalFunctionEditorSurface(window,
            state.values.functionDocument);
        if (state.functionSurface)
        {
            SetWindowLongPtrW(state.functionSurface, GWLP_ID,
                kNaturalFunctionSurfaceId);
            state.controls.push_back(state.functionSurface);
        }
        AddSectionLabel(window, state, GetString(UIStringKey::Domain).data(), 2);
        AddLabel(window, state, GetString(UIStringKey::Minimum).data(),
            kFunctionXMinId + 100);
        AddEdit(window, state, kFunctionXMinId);
        AddLabel(window, state, GetString(UIStringKey::Maximum).data(),
            kFunctionXMaxId + 100);
        AddEdit(window, state, kFunctionXMaxId);
        AddSectionLabel(window, state,
            GetString(UIStringKey::WorkflowDisplayRange).data(), 3);
        AddLabel(window, state, Tr(L"Mode", L"模式"),
            kFunctionViewportModeId + 100);
        AddComboItems(AddCombo(window, state, kFunctionViewportModeId), {
            GetString(UIStringKey::AutoCombined).data(),
            GetString(UIStringKey::DataOnly).data(),
            GetString(UIStringKey::FunctionOnly).data(),
            GetString(UIStringKey::Manual).data()});
        AddLabel(window, state, GetString(UIStringKey::Minimum).data(),
            kFunctionYMinId + 100);
        AddEdit(window, state, kFunctionYMinId);
        AddLabel(window, state, GetString(UIStringKey::Maximum).data(),
            kFunctionYMaxId + 100);
        AddEdit(window, state, kFunctionYMaxId);
        AddSectionLabel(window, state, GetString(UIStringKey::Appearance).data(), 4);
        AddLabel(window, state, GetString(UIStringKey::Color).data(),
            kFunctionColorId + 100);
        AddButton(window, state, L"", kFunctionColorId);
        AddLabel(window, state, GetString(UIStringKey::Width).data(),
            kFunctionWidthId + 100);
        AddEdit(window, state, kFunctionWidthId);
        AddLabel(window, state, GetString(UIStringKey::FunctionOpacity).data(),
            kFunctionOpacityId + 100);
        AddEdit(window, state, kFunctionOpacityId);
        AddButton(window, state, GetString(UIStringKey::ShowAsymptotes).data(),
            kFunctionAsymptotesId, BS_AUTOCHECKBOX);
        AddSectionLabel(window, state,
            Tr(L"Mathematical Analysis", L"數學分析"), 5);
        AddButton(window, state, Tr(L"Analysis point", L"分析點"),
            kFunctionPointEnabledId, BS_AUTOCHECKBOX);
        AddLabel(window, state, L"x", kFunctionAnalysisXId + 100);
        AddEdit(window, state, kFunctionAnalysisXId);
        AddLabel(window, state, Tr(L"Parameter source", L"參數來源"),
            kFunctionPointSourceId + 100);
        AddComboItems(AddCombo(window, state, kFunctionPointSourceId),
            {Tr(L"Manual", L"手動"), Tr(L"Animation", L"動畫")});
        AddLabel(window, state, Tr(L"Start point", L"起始點"),
            kFunctionPointStartId + 100);
        AddEdit(window, state, kFunctionPointStartId);
        AddLabel(window, state, Tr(L"End point", L"結束點"),
            kFunctionPointEndId + 100);
        AddEdit(window, state, kFunctionPointEndId);
        AddLabel(window, state, Tr(L"Progress", L"進度"),
            kFunctionMotionProgressId + 100);
        {
            HWND slider = AddControl(window, state, TRACKBAR_CLASSW, L"",
                TBS_HORZ | TBS_NOTICKS | WS_TABSTOP,
                kFunctionMotionSliderId);
            SendMessageW(slider, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        }
        AddEdit(window, state, kFunctionMotionProgressId);
        AddLabel(window, state, Tr(L"Easing", L"緩動"),
            kFunctionMotionEasingId + 100);
        AddComboItems(AddCombo(window, state, kFunctionMotionEasingId),
            {L"Linear", L"Ease In", L"Ease Out", L"Ease In Out"});
        AddLabel(window, state, L"f(x)", kFunctionValueResultId + 100);
        AddLabel(window, state, L"—", kFunctionValueResultId);
        AddButton(window, state, Tr(L"Show tangent", L"顯示切線"),
            kFunctionTangentEnabledId, BS_AUTOCHECKBOX);
        AddButton(window, state, Tr(L"First derivative", L"一階導數"),
            kFunctionFirstEnabledId, BS_AUTOCHECKBOX);
        AddLabel(window, state, L"f'(x)", kFunctionFirstResultId + 100);
        AddLabel(window, state, L"—", kFunctionFirstResultId);
        AddButton(window, state, Tr(L"Second derivative", L"二階導數"),
            kFunctionSecondEnabledId, BS_AUTOCHECKBOX);
        AddLabel(window, state, L"f''(x)", kFunctionSecondResultId + 100);
        AddLabel(window, state, L"—", kFunctionSecondResultId);
        AddButton(window, state, Tr(L"Definite Integral", L"定積分"),
            kFunctionIntegralEnabledId, BS_AUTOCHECKBOX);
        AddLabel(window, state, L"a", kFunctionIntegralAId + 100);
        AddEdit(window, state, kFunctionIntegralAId);
        AddLabel(window, state, L"b", kFunctionIntegralBId + 100);
        AddEdit(window, state, kFunctionIntegralBId);
        AddButton(window, state,
            Tr(L"Animate upper bound", L"動畫化積分上限"),
            kFunctionIntegralMotionId, BS_AUTOCHECKBOX);
        AddLabel(window, state, Tr(L"Upper start", L"上限起點"),
            kFunctionIntegralUpperStartId + 100);
        AddEdit(window, state, kFunctionIntegralUpperStartId);
        AddLabel(window, state, Tr(L"Upper end", L"上限終點"),
            kFunctionIntegralUpperEndId + 100);
        AddEdit(window, state, kFunctionIntegralUpperEndId);
        AddLabel(window, state, Tr(L"Decomposition", L"積分分解"),
            kIntegralDecompositionModeId + 100);
        AddComboItems(AddCombo(window, state, kIntegralDecompositionModeId),
            {Tr(L"Manual", L"手動"),
             Tr(L"Structural", L"結構"),
             Tr(L"Automatic", L"自動")});
        AddLabel(window, state,
            Tr(L"Manual split points", L"手動分割點"),
            kIntegralManualSplitsId + 100);
        AddEdit(window, state, kIntegralManualSplitsId);
        if (HWND track = AddControl(window, state, L"STATIC", L"",
            SS_OWNERDRAW | SS_NOTIFY, kIntegralParameterTrackId))
            SetWindowSubclass(track, IntegralParameterTrackSubclass, 1, 0);
        AddLabel(window, state, L"", kIntegralSegmentsId);
        AddLabel(window, state, Tr(L"Result", L"結果"),
            kFunctionIntegralResultId + 100);
        AddLabel(window, state, L"—", kFunctionIntegralResultId);
        AddSectionLabel(window, state,
            Tr(L"Analysis Results", L"分析結果"), 6);
        AddLabel(window, state, Tr(L"Relation Type", L"關係類型"),
            kFunctionRelationTypeId + 100);
        AddLabel(window, state, L"—", kFunctionRelationTypeId);
        AddLabel(window, state, Tr(L"Projection", L"投影"),
            kFunctionProjectionId + 100);
        AddLabel(window, state, L"—", kFunctionProjectionId);
        AddLabel(window, state, Tr(L"Left Limit", L"左極限"),
            kFunctionLeftLimitId + 100);
        AddLabel(window, state, L"—", kFunctionLeftLimitId);
        AddLabel(window, state, Tr(L"Right Limit", L"右極限"),
            kFunctionRightLimitId + 100);
        AddLabel(window, state, L"—", kFunctionRightLimitId);
        AddLabel(window, state, Tr(L"Continuity", L"連續性"),
            kFunctionContinuityId + 100);
        AddLabel(window, state, L"—", kFunctionContinuityId);
        AddLabel(window, state, Tr(L"Tangent", L"切線"),
            kFunctionTangentResultId + 100);
        AddLabel(window, state, L"—", kFunctionTangentResultId);
        AddLabel(window, state, Tr(L"Live Preview", L"即時預覽"),
            kPreviewLabelId);
        if (HWND preview = AddControl(window, state, L"STATIC", L"",
            SS_OWNERDRAW | SS_NOTIFY, kPreviewSurfaceId))
            SetWindowSubclass(preview, WorkflowFunctionPreviewSubclass, 1, 0);
        break;
    case Workflow::EditorTarget::RelationSampling:
        AddSectionLabel(window, state,
            Tr(L"Sampling Range", L"取樣範圍"), 0);
        AddLabel(window, state, Tr(L"Range Start", L"範圍起點"),
            kRelationSamplingStartId + 100);
        AddEdit(window, state, kRelationSamplingStartId);
        AddLabel(window, state, Tr(L"Range End", L"範圍終點"),
            kRelationSamplingEndId + 100);
        AddEdit(window, state, kRelationSamplingEndId);
        AddSectionLabel(window, state,
            Tr(L"Sampling", L"取樣"), 1);
        AddLabel(window, state, Tr(L"Mode", L"模式"),
            kRelationSamplingModeId + 100);
        AddComboItems(AddCombo(window, state, kRelationSamplingModeId),
            {Tr(L"Step Size", L"步長"),
             Tr(L"Sample Count", L"取樣數量")});
        AddLabel(window, state, Tr(L"Step Size / Count", L"步長／數量"),
            kRelationSamplingMagnitudeId + 100);
        AddEdit(window, state, kRelationSamplingMagnitudeId);
        AddLabel(window, state, Tr(L"Endpoint Policy", L"端點政策"),
            kRelationSamplingEndpointId + 100);
        AddComboItems(AddCombo(window, state, kRelationSamplingEndpointId),
            {Tr(L"Include Both", L"包含兩端"),
             Tr(L"Include Start", L"僅包含起點"),
             Tr(L"Include End", L"僅包含終點"),
             Tr(L"Exclude Both", L"排除兩端")});
        AddSectionLabel(window, state,
            Tr(L"Dataset Preview", L"資料集預覽"), 2);
        AddLabel(window, state, L"", kRelationSamplingSummaryId);
        AddControl(window, state, L"EDIT", L"",
            ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL,
            kRelationSamplingPreviewId, WS_EX_CLIENTEDGE);
        break;
    case Workflow::EditorTarget::Transition:
        AddSectionLabel(window, state, Tr(L"Endpoints", L"端點"), 0);
        AddLabel(window, state, L"", kTransitionSourceSummaryId);
        AddLabel(window, state, L"", kTransitionTargetSummaryId);
        AddSectionLabel(window, state, Tr(L"Mapping", L"對應"), 1);
        AddLabel(window, state, L"", kTransitionMappingSummaryId);
        AddLabel(window, state, L"", kTransitionMappingDetailId);
        AddSectionLabel(window, state, Tr(L"Transition", L"轉場"), 2);
        AddLabel(window, state, Tr(L"Mode", L"模式"),
            kTransitionModeId + 100);
        AddCombo(window, state, kTransitionModeId);
        AddLabel(window, state, Tr(L"Mathematical Animation", L"數學動畫"),
            kMathAnimationModeId + 100);
        {
            HWND combo = AddCombo(window, state, kMathAnimationModeId);
            AddTypedComboItem(combo, Tr(L"Off", L"關閉"), static_cast<int>(Mathematics::MathematicalAnimationMode::None));
            AddTypedComboItem(combo, Tr(L"Formula Construction", L"公式建構"), static_cast<int>(Mathematics::MathematicalAnimationMode::FormulaConstruction));
            AddTypedComboItem(combo, Tr(L"Formula Transition", L"公式轉換"), static_cast<int>(Mathematics::MathematicalAnimationMode::FormulaTransition));
            AddTypedComboItem(combo, Tr(L"Matrix Construction", L"矩陣建構"), static_cast<int>(Mathematics::MathematicalAnimationMode::MatrixConstruction));
            AddTypedComboItem(combo, Tr(L"Linear Transformation", L"線性變換"), static_cast<int>(Mathematics::MathematicalAnimationMode::LinearTransformation));
            AddTypedComboItem(combo, Tr(L"Transformation Sequence", L"變換序列"), static_cast<int>(Mathematics::MathematicalAnimationMode::MatrixTransformationSequence));
            AddTypedComboItem(combo, Tr(L"Calculation Sequence", L"計算序列"), static_cast<int>(Mathematics::MathematicalAnimationMode::MatrixCalculationSequence));
        }
        AddLabel(window, state, Tr(L"Construction Style", L"建構樣式"),
            kMathConstructionStyleId + 100);
        AddComboItems(AddCombo(window, state, kMathConstructionStyleId),
            {Tr(L"Semantic", L"語意"), Tr(L"Element Reveal", L"元素顯示"),
             Tr(L"Fade", L"淡入")});
        AddLabel(window, state, Tr(L"Formula Step Delay", L"公式步驟延遲"),
            kMathFormulaStepDelayId + 100);
        AddEdit(window, state, kMathFormulaStepDelayId);
        AddLabel(window, state, Tr(L"Cell Order", L"儲存格順序"),
            kMathMatrixCellOrderId + 100);
        AddComboItems(AddCombo(window, state, kMathMatrixCellOrderId),
            {Tr(L"Row-major", L"列優先"), Tr(L"Column-major", L"欄優先")});
        AddLabel(window, state, Tr(L"Cell Step Delay", L"儲存格步驟延遲"),
            kMathMatrixCellStepDelayId + 100);
        AddEdit(window, state, kMathMatrixCellStepDelayId);
        AddLabel(window, state, Tr(L"Frame-Element Offset", L"框架－元素偏移"),
            kMathFrameElementOffsetId + 100);
        AddEdit(window, state, kMathFrameElementOffsetId);
        AddControl(window, state, L"LISTBOX", L"",
            LBS_NOTIFY | WS_VSCROLL | WS_TABSTOP,
            kMatrixSequenceListId, WS_EX_CLIENTEDGE);
        AddButton(window,state,Tr(L"Add",L"新增"),kMatrixSequenceAddId);
        AddButton(window,state,Tr(L"Delete",L"刪除"),kMatrixSequenceDeleteId);
        AddButton(window,state,Tr(L"Duplicate",L"複製"),kMatrixSequenceDuplicateId);
        AddButton(window,state,Tr(L"Up",L"上移"),kMatrixSequenceUpId);
        AddButton(window,state,Tr(L"Down",L"下移"),kMatrixSequenceDownId);
        AddButton(window,state,Tr(L"Enabled",L"啟用"),
            kMatrixSequenceEnabledId,BS_AUTOCHECKBOX);
        AddLabel(window,state,Tr(L"Step Duration",L"步驟時間"),
            kMatrixSequenceDurationId+100);
        AddEdit(window,state,kMatrixSequenceDurationId);
        AddLabel(window,state,Tr(L"Step Easing",L"步驟緩動"),
            kMatrixSequenceEasingId+100);
        {
            HWND combo=AddCombo(window,state,kMatrixSequenceEasingId);
            AddTypedComboItem(combo,L"Linear",0);
            AddTypedComboItem(combo,L"Ease In",1);
            AddTypedComboItem(combo,L"Ease Out",2);
            AddTypedComboItem(combo,L"Ease In Out",3);
        }
        AddLabel(window,state,L"",kMatrixSequenceSummaryId);
        AddControl(window, state, L"LISTBOX", L"",
            LBS_NOTIFY | WS_VSCROLL | WS_TABSTOP,
            kCalculationSequenceListId, WS_EX_CLIENTEDGE);
        AddButton(window,state,Tr(L"Add",L"新增"),kCalculationSequenceAddId);
        AddButton(window,state,Tr(L"Delete",L"刪除"),kCalculationSequenceDeleteId);
        AddButton(window,state,Tr(L"Duplicate",L"複製"),kCalculationSequenceDuplicateId);
        AddButton(window,state,Tr(L"Up",L"上移"),kCalculationSequenceUpId);
        AddButton(window,state,Tr(L"Down",L"下移"),kCalculationSequenceDownId);
        AddButton(window,state,Tr(L"Enabled",L"啟用"),
            kCalculationSequenceEnabledId,BS_AUTOCHECKBOX);
        AddLabel(window,state,Tr(L"Operation Type",L"運算類型"),
            kCalculationOperationTypeId+100);
        {
            HWND combo=AddCombo(window,state,kCalculationOperationTypeId);
            AddTypedComboItem(combo,L"Matrix \u00d7 Vector",static_cast<int>(
                Mathematics::MatrixCalculationOperationType::MatrixVectorMultiply));
            AddTypedComboItem(combo,L"Matrix \u00d7 Matrix",static_cast<int>(
                Mathematics::MatrixCalculationOperationType::MatrixMatrixMultiply));
            AddTypedComboItem(combo,Tr(L"Matrix Addition",L"矩陣加法"),static_cast<int>(
                Mathematics::MatrixCalculationOperationType::MatrixAdd));
            AddTypedComboItem(combo,Tr(L"Matrix Subtraction",L"矩陣減法"),static_cast<int>(
                Mathematics::MatrixCalculationOperationType::MatrixSubtract));
            AddTypedComboItem(combo,Tr(L"Hadamard Product",L"Hadamard 乘積"),static_cast<int>(
                Mathematics::MatrixCalculationOperationType::MatrixHadamardProduct));
            AddTypedComboItem(combo,Tr(L"Matrix Transpose",L"矩陣轉置"),static_cast<int>(
                Mathematics::MatrixCalculationOperationType::MatrixTranspose));
            AddTypedComboItem(combo,Tr(L"Matrix Power",L"矩陣次方"),static_cast<int>(
                Mathematics::MatrixCalculationOperationType::MatrixPower));
            AddTypedComboItem(combo,Tr(L"Scalar × Matrix",L"純量 × 矩陣"),static_cast<int>(
                Mathematics::MatrixCalculationOperationType::ScalarMatrixMultiply));
            AddTypedComboItem(combo,Tr(L"Matrix Determinant",L"矩陣行列式"),static_cast<int>(
                Mathematics::MatrixCalculationOperationType::MatrixDeterminant));
            AddTypedComboItem(combo,Tr(L"Matrix Trace",L"矩陣跡"),static_cast<int>(
                Mathematics::MatrixCalculationOperationType::MatrixTrace));
            AddTypedComboItem(combo,Tr(L"Row Echelon Form",L"列階梯形"),static_cast<int>(
                Mathematics::MatrixCalculationOperationType::MatrixRowEchelonForm));
            AddTypedComboItem(combo,Tr(L"Reduced Row Echelon Form",L"最簡列階梯形"),static_cast<int>(
                Mathematics::MatrixCalculationOperationType::MatrixReducedRowEchelonForm));
            AddTypedComboItem(combo,Tr(L"Matrix Inverse",L"反矩陣"),static_cast<int>(
                Mathematics::MatrixCalculationOperationType::MatrixInverse));
        }
        AddLabel(window,state,Tr(L"Vector Source",L"向量來源"),
            kCalculationVectorSourceId+100);
        {
            HWND combo=AddCombo(window,state,kCalculationVectorSourceId);
            AddTypedComboItem(combo,Tr(L"Manual",L"手動"),0);
            AddTypedComboItem(combo,Tr(L"Previous Result",L"前一結果"),1);
        }
        AddLabel(window,state,Tr(L"Matrix A Source",L"矩陣 A 來源"),
            kCalculationMatrixASourceId+kCalculationLabelIdOffset);
        {
            HWND combo=AddCombo(window,state,kCalculationMatrixASourceId);
            AddTypedComboItem(combo,Tr(L"Manual",L"手動"),0);
            AddTypedComboItem(combo,Tr(L"Previous Result",L"前一結果"),1);
        }
        AddLabel(window,state,Tr(L"Exponent (0-8)",L"指數 (0-8)"),
            kCalculationPowerExponentId+kCalculationLabelIdOffset);
        AddEdit(window,state,kCalculationPowerExponentId);
        AddLabel(window,state,Tr(L"Scalar Source",L"純量來源"),
            kCalculationScalarSourceLabelId);
        {
            HWND combo=AddCombo(window,state,kCalculationScalarSourceId);
            AddTypedComboItem(combo,Tr(L"Manual",L"手動"),0);
            AddTypedComboItem(combo,Tr(L"Previous Result",L"前一結果"),1);
        }
        AddLabel(window,state,Tr(L"Scalar k",L"純量 k"),
            kCalculationScalarValueLabelId);
        AddEdit(window,state,kCalculationScalarValueId);
        AddButton(window,state,Tr(L"Swap A / B",L"交換 A / B"),
            kCalculationSwapOperandsId);
        AddLabel(window,state,Tr(L"Operation Duration",L"運算時間"),
            kCalculationDurationId+100);
        AddEdit(window,state,kCalculationDurationId);
        AddLabel(window,state,L"Matrix A",
            kCalculationMatrixARowsId+kCalculationLabelIdOffset);
        AddLabel(window,state,L"Matrix B",
            kCalculationMatrixBRowsId+kCalculationLabelIdOffset);
        for(const int id:{kCalculationMatrixARowsId,
            kCalculationMatrixAColumnsId,kCalculationMatrixBRowsId,
            kCalculationMatrixBColumnsId})
        {
            HWND combo=AddCombo(window,state,id);
            for(int dimension=1;dimension<=4;++dimension)
                AddTypedComboItem(combo,std::to_wstring(dimension).c_str(),dimension);
        }
        for(int index=0;index<16;++index)
        {
            AddEdit(window,state,kCalculationMatrixACellBaseId+index);
            AddEdit(window,state,kCalculationMatrixBCellBaseId+index);
        }
        AddLabel(window,state,L"[",kCalculationMatrixALeftBracketId);
        AddLabel(window,state,L"]",kCalculationMatrixARightBracketId);
        AddLabel(window,state,L"[",kCalculationMatrixBLeftBracketId);
        AddLabel(window,state,L"]",kCalculationMatrixBRightBracketId);
        AddLabel(window,state,Tr(L"Operation Easing",L"運算緩動"),
            kCalculationEasingId+100);
        {
            HWND combo=AddCombo(window,state,kCalculationEasingId);
            AddTypedComboItem(combo,L"Linear",0);
            AddTypedComboItem(combo,L"Ease In",1);
            AddTypedComboItem(combo,L"Ease Out",2);
            AddTypedComboItem(combo,L"Ease In Out",3);
        }
        AddLabel(window,state,L"",kCalculationSummaryId);
        AddLabel(window,state,Tr(L"Object",L"物件"),kMatrixObjectTypeId+100);
        {
            HWND combo=AddCombo(window,state,kMatrixObjectTypeId);
            AddTypedComboItem(combo,Tr(L"Shape",L"形狀"),0);
            AddTypedComboItem(combo,Tr(L"Point",L"點"),1);
            AddTypedComboItem(combo,Tr(L"Vector",L"向量"),2);
            AddTypedComboItem(combo,Tr(L"Function Curve",L"函數曲線"),3);
            AddTypedComboItem(combo,Tr(L"Image",L"圖片"),4);
        }
        for(const auto item:std::initializer_list<std::pair<int,const wchar_t*>>{
            {kMatrixPointXId,L"Point X"},{kMatrixPointYId,L"Point Y"},
            {kMatrixVectorXId,L"Vector X"},{kMatrixVectorYId,L"Vector Y"},
            {kMatrixFunctionXMinId,L"Domain X Min"},
            {kMatrixFunctionXMaxId,L"Domain X Max"},
            {kMatrixImageCenterXId,L"Center X"},{kMatrixImageCenterYId,L"Center Y"},
            {kMatrixImageWidthId,L"Width"},{kMatrixImageHeightId,L"Height"},
            {kMatrixImageOpacityId,L"Opacity (%)"}})
        { AddLabel(window,state,item.second,item.first+100); AddEdit(window,state,item.first); }
        AddLabel(window,state,Tr(L"Vector Operation",L"向量運算"),
            kMatrixVectorOperationId+100);
        {
            HWND combo=AddCombo(window,state,kMatrixVectorOperationId);
            AddTypedComboItem(combo,Tr(L"Matrix Transform",L"矩陣變換"),0);
            AddTypedComboItem(combo,Tr(L"Vector A to B",L"向量 A 至 B"),1);
        }
        AddLabel(window,state,L"Target X",kMatrixVectorTargetXId+100);
        AddEdit(window,state,kMatrixVectorTargetXId);
        AddLabel(window,state,L"Target Y",kMatrixVectorTargetYId+100);
        AddEdit(window,state,kMatrixVectorTargetYId);
        AddLabel(window,state,Tr(L"Expression",L"運算式"),
            kMatrixFunctionExpressionId+100);
        AddEdit(window,state,kMatrixFunctionExpressionId);
        AddLabel(window,state,Tr(L"Image",L"圖片"),kMatrixImagePathId+100);
        AddEdit(window,state,kMatrixImagePathId);
        AddButton(window,state,Tr(L"Browse...",L"瀏覽..."),kMatrixImageBrowseId);
        AddLabel(window, state, Tr(L"Transformation Source", L"變換來源"), kMatrixTransformSourceId + 100);
        {
            HWND combo = AddCombo(window, state, kMatrixTransformSourceId);
            AddTypedComboItem(combo, Tr(L"Custom Matrix", L"自訂矩陣"), 0);
            AddTypedComboItem(combo, Tr(L"Rotation", L"旋轉"), 1);
            AddTypedComboItem(combo, Tr(L"Scale", L"縮放"), 2);
            AddTypedComboItem(combo, Tr(L"Shear", L"剪切"), 3);
            AddTypedComboItem(combo, Tr(L"Reflection", L"反射"), 4);
            AddTypedComboItem(combo, Tr(L"Connected Matrix", L"連接矩陣"), 5);
        }
        AddLabel(window,state,L"A(t) =",kMatrixAId+100);
        AddEdit(window,state,kMatrixAId);
        for (const int id : {kMatrixBId,kMatrixCId,kMatrixDId})
        { AddLabel(window,state,L"",id+100); AddEdit(window,state,id); }
        for (const auto item : std::initializer_list<std::pair<int,const wchar_t*>>{
            {kMatrixRotationId,L"Angle (degrees)"},{kMatrixScaleXId,L"Scale X"},{kMatrixScaleYId,L"Scale Y"},
            {kMatrixShearFactorId,L"Shear factor"},{kMatrixGridExtentId,L"Grid extent"}})
        { AddLabel(window, state, item.second, item.first + 100); AddEdit(window, state, item.first); }
        AddLabel(window,state,L"⎡\r\n⎣",kMatrixLeftBracketId);
        AddLabel(window,state,L"⎤\r\n⎦",kMatrixRightBracketId);
        AddButton(window,state,Tr(L"Math Pad",L"數學鍵盤"),
            kMatrixMathPadToggleId);
        {
            const auto buttons = FunctionMathPadButtons();
            for (std::size_t index = 0; index < buttons.size(); ++index)
            {
                const std::wstring label(buttons[index].label);
                AddButton(window, state, label.c_str(),
                    kMatrixMathPadFirstId + static_cast<int>(index));
            }
        }
        AddLabel(window, state, Tr(L"Shear Axis", L"剪切軸"), kMatrixShearAxisId + 100);
        { HWND combo=AddCombo(window,state,kMatrixShearAxisId); AddTypedComboItem(combo,L"X",0); AddTypedComboItem(combo,L"Y",1); }
        AddLabel(window, state, Tr(L"Reflection", L"反射軸線"), kMatrixReflectionAxisId + 100);
        { HWND combo=AddCombo(window,state,kMatrixReflectionAxisId); AddTypedComboItem(combo,Tr(L"X axis",L"X 軸"),0); AddTypedComboItem(combo,Tr(L"Y axis",L"Y 軸"),1); AddTypedComboItem(combo,L"y = x",2); }
        AddLabel(window, state, Tr(L"Shape", L"形狀"), kMatrixShapeId + 100);
        { HWND combo=AddCombo(window,state,kMatrixShapeId); AddTypedComboItem(combo,Tr(L"Unit Square",L"單位正方形"),0); AddTypedComboItem(combo,Tr(L"Triangle",L"三角形"),1); }
        AddButton(window,state,Tr(L"Basis Grid",L"基底網格"),kMatrixShowGridId,BS_AUTOCHECKBOX);
        AddButton(window,state,Tr(L"Reference Grid",L"參考網格"),kMatrixShowSourceGridId,BS_AUTOCHECKBOX);
        AddButton(window,state,Tr(L"Reference Axes",L"參考座標軸"),kMatrixShowAxesId,BS_AUTOCHECKBOX);
        AddButton(window,state,Tr(L"Basis Vectors",L"基底向量"),kMatrixShowBasisId,BS_AUTOCHECKBOX);
        AddButton(window,state,Tr(L"Show Object",L"顯示物件"),kMatrixShowGeometryId,BS_AUTOCHECKBOX);
        AddButton(window,state,Tr(L"Source Ghost",L"來源殘影"),kMatrixShowSourceGhostId,BS_AUTOCHECKBOX);
        AddLabel(window, state, L"", kMatrixCurrentReadoutId);
        AddLabel(window, state, Tr(L"Strategy", L"策略"),
            kTransitionStrategyId + 100);
        AddCombo(window, state, kTransitionStrategyId);
        AddLabel(window, state, Tr(L"Resolved Strategy", L"解析策略"),
            kTransitionResolvedStrategyId + 100);
        AddLabel(window, state, L"", kTransitionResolvedStrategyId);
        AddLabel(window, state, Tr(L"Easing", L"緩動"),
            kTransitionEasingId + 100);
        AddComboItems(AddCombo(window, state, kTransitionEasingId),
            {L"Linear", L"Ease In", L"Ease Out", L"Ease In Out"});
        AddLabel(window, state, Tr(L"Motion Profile", L"動作設定檔"),
            kTransitionMotionProfileId + 100);
        {
            HWND combo = AddCombo(window, state, kTransitionMotionProfileId);
            AddAnimationMode(combo, Tr(L"Direct", L"直接"),
                static_cast<int>(Workflow::MotionProfile::Direct));
            AddAnimationMode(combo, Tr(L"Balanced", L"平衡"),
                static_cast<int>(Workflow::MotionProfile::Balanced));
            AddAnimationMode(combo, Tr(L"Expressive", L"強調"),
                static_cast<int>(Workflow::MotionProfile::Expressive));
        }
        AddLabel(window, state, Tr(L"Stagger (%)", L"錯開 (%)"),
            kTransitionMotionStaggerId + 100);
        AddEdit(window, state, kTransitionMotionStaggerId);
        AddLabel(window, state, Tr(L"Start Point", L"起始點"),
            kTransitionPointStartId + 100);
        AddEdit(window, state, kTransitionPointStartId);
        AddLabel(window, state, Tr(L"End Point", L"結束點"),
            kTransitionPointEndId + 100);
        AddEdit(window, state, kTransitionPointEndId);
        AddLabel(window, state, Tr(L"Integral Upper Start", L"積分上限起點"),
            kTransitionIntegralStartId + 100);
        AddEdit(window, state, kTransitionIntegralStartId);
        AddLabel(window, state, Tr(L"Integral Upper End", L"積分上限終點"),
            kTransitionIntegralEndId + 100);
        AddEdit(window, state, kTransitionIntegralEndId);
        AddSectionLabel(window, state, Tr(L"Appearance", L"外觀"), 3);
        AddLabel(window, state, Tr(L"Appearance", L"外觀"),
            kTransitionAppearanceId + 100);
        {
            HWND combo = AddCombo(window, state, kTransitionAppearanceId);
            AddAnimationMode(combo, Tr(L"Standard", L"標準"),
                static_cast<int>(Workflow::TransitionAppearanceMode::Standard));
            AddAnimationMode(combo, Tr(L"Liquid", L"液態"),
                static_cast<int>(Workflow::TransitionAppearanceMode::Liquid));
        }
        AddLabel(window, state, Tr(L"Fluidity", L"流動度"),
            kTransitionFluidityId + 100);
        {
            HWND slider = AddControl(window, state, TRACKBAR_CLASSW, L"",
                TBS_HORZ | TBS_NOTICKS | WS_TABSTOP,
                kTransitionFluiditySliderId);
            SendMessageW(slider, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        }
        AddEdit(window, state, kTransitionFluidityId);
        AddLabel(window, state, Tr(L"Quality", L"品質"),
            kTransitionQualityId + 100);
        {
            HWND combo = AddCombo(window, state, kTransitionQualityId);
            AddAnimationMode(combo, Tr(L"Automatic", L"自動"),
                static_cast<int>(Workflow::LiquidQuality::Automatic));
            AddAnimationMode(combo, Tr(L"Low", L"低"),
                static_cast<int>(Workflow::LiquidQuality::Low));
            AddAnimationMode(combo, Tr(L"Medium", L"中"),
                static_cast<int>(Workflow::LiquidQuality::Medium));
            AddAnimationMode(combo, Tr(L"High", L"高"),
                static_cast<int>(Workflow::LiquidQuality::High));
        }
        AddLabel(window, state, Tr(L"Split / Merge Event", L"分裂／合併時點"),
            kTransitionEventProgressId + 100);
        AddEdit(window, state, kTransitionEventProgressId);
        AddSectionLabel(window, state, Tr(L"Timing", L"時間"), 4);
        AddLabel(window, state, L"", kTransitionTemporalSourceId);
        AddLabel(window, state, L"", kTransitionHostRangeId);
        AddLabel(window, state, L"", kTransitionHostProgressId);
        AddLabel(window, state, Tr(L"Preview Progress", L"預覽進度"),
            kTransitionProgressId + 100);
        {
            HWND slider = AddControl(window, state, TRACKBAR_CLASSW, L"",
                TBS_HORZ | TBS_NOTICKS | WS_TABSTOP,
                kTransitionProgressSliderId);
            SendMessageW(slider, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        }
        AddEdit(window, state, kTransitionProgressId);
        AddLabel(window, state, Tr(L"Preview Duration (s)", L"預覽時間（秒）"),
            kTransitionDurationId + 100);
        AddEdit(window, state, kTransitionDurationId);
        AddButton(window, state, Tr(L"Preview Play", L"預覽播放"),
            kTransitionPlayId);
        AddButton(window, state, Tr(L"Preview Stop", L"停止預覽"),
            kTransitionStopId);
        AddSectionLabel(window, state, Tr(L"Preview", L"預覽"), 5);
        AddControl(window, state, L"STATIC", L"", SS_OWNERDRAW,
            kPreviewSurfaceId);
        break;
    default: break;
    }
    AddButton(window, state, Tr(L"Apply to Workflow Draft", L"套用至工作流程草稿"),
        kApplyId);
    for (const int bracketId : {kMatrixLeftBracketId,
        kMatrixRightBracketId})
    {
        HWND bracket = GetDlgItem(window, bracketId);
        if (!bracket) continue;
        const LONG_PTR style = GetWindowLongPtrW(bracket, GWL_STYLE);
        SetWindowLongPtrW(bracket, GWL_STYLE,
            (style & ~static_cast<LONG_PTR>(SS_TYPEMASK)) | SS_OWNERDRAW);
        SetWindowTextW(bracket, L"");
        SetWindowPos(bracket, nullptr, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE |
                SWP_FRAMECHANGED);
    }
    InstallWorkflowHostedShortcutForwarding(window);
#if defined(_DEBUG) && defined(BASIC_S_PR79_HOTFIX_C_DIAGNOSTICS)
    AuditCalculationRuntime(window, state, L"POST_CREATE");
#endif
}

void Layout(HWND window, PageState& state)
{
    state.layoutSection = -1;
    RECT client{};
    GetClientRect(window, &client);
    std::map<HWND, HostedWindowSnapshot> liveHostedWindows;
    for (HWND control : state.controls)
    {
        if (!control || !IsWindow(control)) continue;
        RECT rectangle{};
        GetWindowRect(control, &rectangle);
        MapWindowPoints(nullptr, window,
            reinterpret_cast<POINT*>(&rectangle), 2);
        liveHostedWindows.emplace(control, HostedWindowSnapshot{
            {rectangle.left, rectangle.top,
                rectangle.right - rectangle.left,
                rectangle.bottom - rectangle.top},
            IsWindowVisible(control) != FALSE});
    }
    const int dpi = static_cast<int>(GetDpiForWindow(window));
    const auto contract = Workflow::CalculateProjectionPageLayout(
        client.right - client.left, dpi);
    const auto responsive = Workflow::CalculateProjectionResponsiveLayout(
        contract.contentWidth, dpi);
    const int margin = contract.pageMargin;
    const int contentWidth = contract.contentWidth;
    const int gap = Scale(window, 14);
    int layoutX = margin;
    int layoutWidth = contentWidth;
    int labelWidth = contract.labelWidth;
    int controlX = layoutX + labelWidth + gap;
    const bool functionPage = state.context.editorTarget ==
        Workflow::EditorTarget::Function;
    int y = Scale(window, 22) - (functionPage ? 0 : state.scrollOffset);
    const int projectedScrollOffset = state.scrollOffset;
    bool collectFunctionLayout = functionPage;
    auto functionLayoutTier = responsive.tier;
    std::map<int, FunctionControlPlacement> functionPlacements;
#if defined(_DEBUG)
    std::map<std::wstring, Workflow::ProjectionSpatialRect>
        functionSectionBounds;
#endif
    Workflow::WindowLayoutTransaction layoutTransaction(
        static_cast<int>(state.controls.size()));
    const bool collapsiblePage = state.context.editorTarget ==
            Workflow::EditorTarget::Chart ||
        state.context.editorTarget == Workflow::EditorTarget::Style ||
        state.context.editorTarget == Workflow::EditorTarget::Analysis ||
        state.context.editorTarget == Workflow::EditorTarget::Animation;
    auto moveAt = [&](int id, int x, int top, int width, int height)
    {
        HWND control = GetDlgItem(window, id);
        if (!control) return;
        const bool sectionHeader = id >= kSectionLabelBaseId &&
            id < kSectionLabelBaseId + 16;
        if (collapsiblePage && !sectionHeader && state.layoutSection >= 0 &&
            state.collapsedSections.IsCollapsed(state.layoutSection))
        {
            layoutTransaction.Move(control, x, top, width,
                (std::max)(height, 1), SWP_HIDEWINDOW);
            return;
        }
        if (collectFunctionLayout)
        {
            const FunctionControlPlacement placement{
                {x, top, (std::max)(width, 1), (std::max)(height, 1)},
                width > 0 && height > 0 &&
                    FunctionControlVisible(state, id)};
            const auto [unused, inserted] = functionPlacements.emplace(
                id, placement);
            assert(inserted &&
                "Function control received more than one final rect");
            return;
        }
        layoutTransaction.Move(control, x, top, width,
            (std::max)(height, 1), collapsiblePage && !sectionHeader
                ? SWP_SHOWWINDOW : 0);
    };
    auto move = [&](int id, int x, int width, int height)
    {
        moveAt(id, x, y, width, height);
    };
    auto section = [&](int ordinal)
    {
        state.layoutSection = ordinal;
        if (ordinal != 0) y += Scale(window, 8);
        if (const auto title = state.sectionTitles.find(ordinal);
            title != state.sectionTitles.end())
        {
            std::wstring text;
            if (collapsiblePage)
                text = state.collapsedSections.IsCollapsed(ordinal)
                    ? L"\u25b8 " : L"\u25be ";
            text += title->second;
            SetWindowTextW(GetDlgItem(window, kSectionLabelBaseId + ordinal),
                text.c_str());
        }
        move(kSectionLabelBaseId + ordinal, layoutX, layoutWidth,
            Scale(window, 24));
        y += Scale(window, 30);
        return !collapsiblePage ||
            !state.collapsedSections.IsCollapsed(ordinal);
    };
    auto row = [&](int labelId, int controlId, int height = 28,
        bool numeric = false)
    {
        if (collapsiblePage && state.layoutSection >= 0 &&
            state.collapsedSections.IsCollapsed(state.layoutSection)) return;
        if (!IsWindowVisible(GetDlgItem(window, controlId))) return;
        move(labelId, layoutX, labelWidth, Scale(window, height));
        const int available = (std::max)(layoutWidth - labelWidth - gap, 1);
        move(controlId, controlX, numeric ?
            (std::min)(contract.numericControlWidth, available) : available,
            Scale(window, height));
        y += Scale(window, height + 12);
    };
    auto targetRow = [&](int buttonId)
    {
        if (collapsiblePage && state.layoutSection >= 0 &&
            state.collapsedSections.IsCollapsed(state.layoutSection)) return;
        move(kTargetLabelId, layoutX, labelWidth, Scale(window, 30));
        move(buttonId, controlX, (std::min)(contract.buttonWidth,
            (std::max)(layoutWidth - labelWidth - gap, 1)), Scale(window, 30));
        y += Scale(window, 42);
    };
    auto targetSelector = [&]
    {
        if (collapsiblePage && state.layoutSection >= 0 &&
            state.collapsedSections.IsCollapsed(state.layoutSection)) return;
        if (state.model.canonicalVisualTargets.size() <= 1)
        {
            targetRow(kNavigateOwnerId);
            return;
        }
        move(kTargetLabelId, layoutX, layoutWidth, Scale(window, 26));
        y += Scale(window, 34);
        for (std::size_t index = 0;
            index < state.model.canonicalVisualTargets.size(); ++index)
        {
            move(kTargetSelectorBaseId + static_cast<int>(index), layoutX,
                layoutWidth, Scale(window, 30));
            y += Scale(window, 38);
        }
        const int buttonGap = Scale(window, 10);
        const int buttonWidth = (std::max)((layoutWidth - buttonGap) / 2, 1);
        move(kTargetSelectAllId, layoutX, buttonWidth, Scale(window, 30));
        moveAt(kTargetDeselectAllId, layoutX + buttonWidth + buttonGap, y,
            buttonWidth, Scale(window, 30));
        y += Scale(window, 42);
    };
    auto setPropertyColumn = [&]
    {
        if (!responsive.previewBesideProperties) return;
        layoutWidth = responsive.propertiesWidth;
        labelWidth = (std::min)(contract.labelWidth,
            (std::max)(layoutWidth * 2 / 5, Scale(window, 88)));
        controlX = layoutX + labelWidth + gap;
    };
    std::array<int, 2> propertyColumnY{y, y};
    int activePropertyColumn = 0;
    auto beginPropertyGroupColumns = [&]
    {
        propertyColumnY = {y, y};
        activePropertyColumn = 0;
    };
    auto selectPropertyGroupColumn = [&](int column)
    {
        if (responsive.propertyGroupColumns < 2) return;
        propertyColumnY[activePropertyColumn] = y;
        activePropertyColumn = (std::clamp)(column, 0, 1);
        y = propertyColumnY[activePropertyColumn];
        const int groupGap = Scale(window, 18);
        layoutWidth = (std::max)((responsive.propertiesWidth - groupGap) / 2,
            Scale(window, 250));
        layoutX = margin + activePropertyColumn * (layoutWidth + groupGap);
        labelWidth = (std::clamp)(layoutWidth * 42 / 100,
            Scale(window, 92), Scale(window, 142));
        controlX = layoutX + labelWidth + gap;
    };
    auto finishPropertyGroupColumns = [&]
    {
        if (responsive.propertyGroupColumns >= 2)
        {
            propertyColumnY[activePropertyColumn] = y;
            y = (std::max)(propertyColumnY[0], propertyColumnY[1]);
        }
        layoutX = margin;
        layoutWidth = contentWidth;
        labelWidth = contract.labelWidth;
        controlX = margin + labelWidth + gap;
    };
    auto preview = [&](int top)
    {
        const int x = responsive.previewBesideProperties
            ? margin + responsive.propertiesWidth + responsive.columnGap : margin;
        const int width = responsive.previewBesideProperties
            ? responsive.previewWidth : contentWidth;
        const Workflow::PreviewRect content{x, top + state.scrollOffset,
            width, responsive.previewHeight};
        const auto geometry = Workflow::BuildHostedPreviewGeometry(content,
            state.scrollOffset);
        moveAt(kPreviewLabelId, geometry.viewport.x, top, width,
            Scale(window, 24));
        if (state.context.editorTarget == Workflow::EditorTarget::Animation)
            moveAt(kSectionLabelBaseId + 1, x, top, width, Scale(window, 24));
        const bool tabStrip = state.context.editorTarget ==
                Workflow::EditorTarget::Chart &&
            IsWindowVisible(GetDlgItem(window, kDatasetTabStripId));
        const int stripHeight = tabStrip ? Scale(window, 36) : 0;
        moveAt(kPreviewSurfaceId, geometry.viewport.x,
            geometry.viewport.y + Scale(window, 30), geometry.viewport.width,
            (std::max)(geometry.viewport.height - stripHeight, 1));
        if (tabStrip)
            moveAt(kDatasetTabStripId, geometry.viewport.x,
                geometry.viewport.y + Scale(window, 30) +
                    geometry.viewport.height - stripHeight,
                geometry.viewport.width, stripHeight);
        return top + Scale(window, 30) + responsive.previewHeight + Scale(window, 12);
    };

    move(kTitleId, margin, contentWidth, Scale(window, 30)); y += Scale(window, 34);
    move(kSubtitleId, margin, contentWidth, 0);
    move(kContextId, margin, contentWidth, 0);
    if (!state.model.CanMutate())
    {
        move(kContextDescriptionId, margin, contentWidth, Scale(window, 72));
        y += Scale(window, 84);
        move(kStatusId, margin, contentWidth, Scale(window, 24));
        y += Scale(window, 42);
    }
    else if (state.context.editorTarget == Workflow::EditorTarget::Data)
    {
        section(3);
        const bool typedDataset = state.values.datasetConnected;
        const bool twoColumnData = responsive.propertyGroupColumns >= 2;
        const int dataColumnGap = Scale(window, 20);
        const int dataColumnWidth = twoColumnData
            ? (contentWidth - dataColumnGap) / 2 : contentWidth;
        move(kImportDataId, margin, (std::min)(contract.buttonWidth,
            dataColumnWidth), Scale(window, 32));
        if (state.values.datasetOperationsAvailable)
            move(kDatasetOperationsId, margin,
                (std::min)(contract.buttonWidth, dataColumnWidth),
                Scale(window, 32));
        if (!typedDataset && twoColumnData)
        {
            const int mappingX = margin + dataColumnWidth + dataColumnGap;
            const int mappingLabelWidth = (std::min)(contract.labelWidth,
                dataColumnWidth * 2 / 5);
            moveAt(kXModeId + 100, mappingX, y, mappingLabelWidth,
                Scale(window, 30));
            moveAt(kXModeId, mappingX + mappingLabelWidth + gap, y,
                (std::max)(dataColumnWidth - mappingLabelWidth - gap, 1),
                Scale(window, 30));
        }
        if (!typedDataset) y += Scale(window, 42);
        if (!typedDataset && !twoColumnData) row(kXModeId + 100, kXModeId, 30);
        section(0);
        const bool explicitX = !typedDataset &&
            IsWindowVisible(GetDlgItem(window, kXValuesId));
        const int editorTop = y + Scale(window, 28);
        const int editorHeight = (std::clamp)(static_cast<int>(client.bottom) -
            editorTop - Scale(window, 190), Scale(window, 180),
            Scale(window, 520));
        moveAt(kValuesId + 100, margin, y, dataColumnWidth, Scale(window, 24));
        moveAt(kValuesId, margin, editorTop,
            explicitX && twoColumnData ? dataColumnWidth : contentWidth,
            editorHeight);
        int dataEditorBottom = editorTop + editorHeight;
        if (explicitX && twoColumnData)
        {
            const int xColumn = margin + dataColumnWidth + dataColumnGap;
            moveAt(kXValuesId + 100, xColumn, y, dataColumnWidth,
                Scale(window, 24));
            moveAt(kXValuesId, xColumn, editorTop, dataColumnWidth,
                editorHeight);
        }
        else if (explicitX)
        {
            const int xLabelTop = dataEditorBottom + Scale(window, 12);
            moveAt(kXValuesId + 100, margin, xLabelTop, contentWidth,
                Scale(window, 24));
            moveAt(kXValuesId, margin, xLabelTop + Scale(window, 28),
                contentWidth, editorHeight);
            dataEditorBottom = xLabelTop + Scale(window, 28) + editorHeight;
        }
        y = dataEditorBottom + Scale(window, 10);
        move(kCountId, margin, contentWidth, Scale(window, 24));
        y += Scale(window, 34);
        if (!typedDataset)
        {
            section(4);
            layoutX = margin; layoutWidth = contentWidth;
            labelWidth = contract.labelWidth; controlX = margin + labelWidth + gap;
            row(kValueModeId + 100, kValueModeId, 30);
        }
    }
    else if (state.context.editorTarget == Workflow::EditorTarget::RelationSampling)
    {
        const int workspaceTop = y;
        const int propertiesWidth = responsive.previewBesideProperties
            ? responsive.propertiesWidth : contentWidth;
        layoutX = margin;
        layoutWidth = propertiesWidth;
        labelWidth = (std::min)(contract.labelWidth,
            (std::max)(propertiesWidth * 2 / 5, Scale(window, 92)));
        controlX = layoutX + labelWidth + gap;
        section(0);
        row(kRelationSamplingStartId + 100, kRelationSamplingStartId, 28, true);
        row(kRelationSamplingEndId + 100, kRelationSamplingEndId, 28, true);
        section(1);
        row(kRelationSamplingModeId + 100, kRelationSamplingModeId, 30);
        row(kRelationSamplingMagnitudeId + 100,
            kRelationSamplingMagnitudeId, 28, true);
        row(kRelationSamplingEndpointId + 100,
            kRelationSamplingEndpointId, 30);
        const int propertiesBottom = y;
        const int previewX = responsive.previewBesideProperties
            ? margin + propertiesWidth + responsive.columnGap : margin;
        const int previewTop = responsive.previewBesideProperties
            ? workspaceTop : propertiesBottom + Scale(window, 18);
        const int previewWidth = responsive.previewBesideProperties
            ? responsive.previewWidth : contentWidth;
        moveAt(kSectionLabelBaseId + 2, previewX, previewTop,
            previewWidth, Scale(window, 24));
        moveAt(kRelationSamplingSummaryId, previewX,
            previewTop + Scale(window, 30), previewWidth, Scale(window, 24));
        moveAt(kRelationSamplingPreviewId, previewX,
            previewTop + Scale(window, 60), previewWidth,
            responsive.previewBesideProperties ? Scale(window, 300) :
                Scale(window, 230));
        y = (std::max)(propertiesBottom, previewTop +
            (responsive.previewBesideProperties ? Scale(window, 370) :
                Scale(window, 300)));
    }
    else if (state.context.editorTarget == Workflow::EditorTarget::Chart)
    {
        const int workspaceTop = y;
        setPropertyColumn();
        beginPropertyGroupColumns();
        selectPropertyGroupColumn(0);
        section(0);
        targetRow(kNavigateDataId);
        move(kDatasetSourceId, layoutX, layoutWidth, Scale(window, 24));
        if (IsWindowVisible(GetDlgItem(window, kDatasetMappingModeId)))
        {
            row(kDatasetAnalysisSourceId + 100,
                kDatasetAnalysisSourceId, 30);
            row(kDatasetMappingModeId + 100, kDatasetMappingModeId, 30);
            row(kDatasetXColumnId + 100, kDatasetXColumnId, 30);
            row(kDatasetYColumnId + 100, kDatasetYColumnId, 30);
            row(kDatasetAdditionalValuesId + 100,
                kDatasetAdditionalValuesId, 92);
            row(kDatasetGroupColumnId + 100, kDatasetGroupColumnId, 30);
            row(kDatasetSeriesColumnId + 100, kDatasetSeriesColumnId, 30);
            row(kDatasetLegendModeId + 100, kDatasetLegendModeId, 30);
            row(kDatasetLegendLabelsId + 100,
                kDatasetLegendLabelsId, 28, true);
            row(kDatasetPresentationModeId + 100,
                kDatasetPresentationModeId, 30);
            row(kDatasetPresentationViewId + 100,
                kDatasetPresentationViewId, 30);
            row(kDatasetTabTypeId + 100, kDatasetTabTypeId, 30);
            row(kDatasetViewDimensionId + 100, kDatasetViewDimensionId, 30);
            row(kDatasetViewOrderingId + 100, kDatasetViewOrderingId, 30);
            row(kDatasetMissingKeyId + 100, kDatasetMissingKeyId, 30);
            row(kDatasetViewTransitionId + 100, kDatasetViewTransitionId, 30);
            row(kDatasetViewDurationId + 100, kDatasetViewDurationId, 28, true);
            row(kDatasetViewEasingId + 100, kDatasetViewEasingId, 30);
            row(kDatasetBarLayoutId + 100, kDatasetBarLayoutId, 30);
            row(kDatasetHistogramModeId + 100,
                kDatasetHistogramModeId, 30);
            row(kDatasetHistogramBinCountId + 100,
                kDatasetHistogramBinCountId, 28, true);
            row(kDatasetHistogramEdgesId + 100,
                kDatasetHistogramEdgesId, 28, true);
            move(kDatasetMappingStatusId, layoutX, layoutWidth,
                Scale(window, 38));
            y += Scale(window, 46);
        }
        section(1); row(kChartTypeId + 100, kChartTypeId, 30);
        section(2);
        row(kWidthId + 100, kWidthId, 28, true);
        row(kHeightId + 100, kHeightId, 28, true);
        selectPropertyGroupColumn(1);
        section(3);
        for (const int id : {kBarBaselineModeId, kCustomBarBaselineId,
            kBarSpacingId, kPolarStyleId, kPolarDirectionId,
            kPolarStartAngleId, kPolarInnerRadiusId, kBoxOrientationId,
            kBoxWhiskerModeId, kBoxWidthId, kHeatmapRowsId,
            kHeatmapColumnsId, kHeatmapSpacingId, kHeatmapDefaultId,
            kDistributionFitModeId, kDistributionExtentId,
            kKdeBandwidthModeId, kKdeManualBandwidthId})
            row(id + 100, id, (id == kBarBaselineModeId ||
                id == kPolarStyleId || id == kPolarDirectionId ||
                id == kBoxOrientationId || id == kBoxWhiskerModeId ||
                id == kDistributionFitModeId || id == kKdeBandwidthModeId)
                ? 30 : 28, true);
        move(kContextDescriptionId, layoutX, layoutWidth, Scale(window, 48));
        if (!state.collapsedSections.IsCollapsed(3)) y += Scale(window, 60);
        finishPropertyGroupColumns();
        state.layoutSection = -1;
        if (responsive.previewBesideProperties)
            y = (std::max)(y, preview(workspaceTop));
        else y = preview(y);
    }
    else if (state.context.editorTarget == Workflow::EditorTarget::Style)
    {
        const int workspaceTop = y;
        const auto groups = state.model.controls;
        setPropertyColumn();
        beginPropertyGroupColumns();
        selectPropertyGroupColumn(0);
        section(0); targetSelector();
        section(1); row(kPrimaryColorId + 100, kPrimaryColorId);
        row(kSeriesColorModeId + 100, kSeriesColorModeId, 30, true);
        if (IsWindowVisible(GetDlgItem(window, kSeriesPaletteId)))
            row(kSeriesPaletteId + 100, kSeriesPaletteId, 30, true);
        row(kBorderColorId + 100, kBorderColorId);
        row(kBorderWidthId + 100, kBorderWidthId, 28, true);
        row(kOpacityId + 100, kOpacityId, 28, true);
        selectPropertyGroupColumn(1);
        section(2);
        for (const int id : {kLineStyleId, kMarkerShapeId, kMarkerSizeId,
            kAxisColorId, kAxisWidthId, kAxisOpacityId})
            row(id + 100, id, (id == kLineStyleId || id == kMarkerShapeId)
                ? 30 : 28, true);
        if (state.model.chartType == ChartType::NormalDistribution)
        {
            section(3);
            for (const int id : {kDistributionCurveColorId,
                kDistributionCurveWidthId, kKdeCurveColorId,
                kKdeCurveWidthId, kKdeRegionOpacityId})
                row(id + 100, id, 28, true);
        }
        if (Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::AxisAppearance))
        {
            selectPropertyGroupColumn(0);
            section(4);
            for (const int id : {kShowXAxisId, kShowYAxisId, kShowXTicksId,
                kShowYTicksId, kShowXLabelsId, kShowYLabelsId,
                kXAxisTitleEnabledId, kYAxisTitleEnabledId})
                if (IsWindowVisible(GetDlgItem(window, id)))
                {
                    move(id, layoutX, layoutWidth, Scale(window, 28));
                    y += Scale(window, 38);
                }
            for (const int id : {kAxisTickLengthId, kAxisLabelSizeId,
                kAxisLabelColorModeId, kAxisLabelColorId, kXAxisTitleTextId,
                kYAxisTitleTextId, kAxisTitleSizeId, kAxisTitleColorModeId,
                kAxisTitleColorId, kXAxisPositionId, kXAxisCustomValueId,
                kYAxisPositionId, kYAxisCustomValueId, kAxisTitlePositionId})
                row(id + 100, id, (id == kAxisLabelColorModeId ||
                    id == kAxisTitleColorModeId || id == kXAxisPositionId ||
                    id == kYAxisPositionId || id == kAxisTitlePositionId)
                    ? 30 : 28, true);
            if (IsWindowVisible(GetDlgItem(window, kResetAxisLayoutId)))
            {
                move(kResetAxisLayoutId, layoutX, layoutWidth, Scale(window, 30));
                y += Scale(window, 40);
            }
        }
        selectPropertyGroupColumn(1);
        section(5);
        move(kBackgroundImageEnabledId, layoutX, layoutWidth, Scale(window, 28));
        y += Scale(window, 38);
        if (IsWindowVisible(GetDlgItem(window, kBackgroundImagePathId)))
        {
            move(kBackgroundImagePathId + 100, layoutX, labelWidth,
                Scale(window, 28));
            const int available = (std::max)(layoutWidth - labelWidth - gap, 1);
            const int browseWidth = (std::min)(Scale(window, 92), available);
            const int pathWidth = (std::max)(available - browseWidth -
                Scale(window, 8), 1);
            move(kBackgroundImagePathId, controlX, pathWidth, Scale(window, 28));
            move(kBackgroundImageBrowseId,
                controlX + pathWidth + Scale(window, 8), browseWidth,
                Scale(window, 28));
            y += Scale(window, 40);
        }
        for (const int id : {kBackgroundImageFitId,
            kBackgroundImageOpacityId, kBackgroundImageScaleId})
            row(id + 100, id, id == kBackgroundImageFitId ? 30 : 28, true);
        const bool contextual = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::BarAppearance) ||
            Workflow::HasProjectionControlGroup(groups,
                Workflow::ProjectionControlGroup::PolarAppearance) ||
            Workflow::HasProjectionControlGroup(groups,
                Workflow::ProjectionControlGroup::BoxPlotAppearance) ||
            Workflow::HasProjectionControlGroup(groups,
                Workflow::ProjectionControlGroup::HeatmapAppearance);
        if (contextual)
        {
            section(6);
            for (const int id : {kPolarBorderEnabledId,
                kHeatmapValueLabelsId, kHeatmapCategoryLabelsId,
                kHeatmapLegendId})
                if (IsWindowVisible(GetDlgItem(window, id)))
                {
                    move(id, layoutX, layoutWidth, Scale(window, 28));
                    y += Scale(window, 38);
                }
            for (const int id : {kBarColorModeId, kPositiveBarColorId,
                kNegativeBarColorId, kBoxFillColorId, kBoxFillOpacityId,
                kBoxBorderColorId, kBoxBorderWidthId, kBoxMedianColorId,
                kBoxMedianWidthId, kBoxWhiskerColorId, kBoxWhiskerWidthId,
                kBoxWhiskerCapSizeId, kHeatmapLowColorId,
                kHeatmapHighColorId, kHeatmapValueLabelColorId,
                kHeatmapValueLabelSizeId})
                row(id + 100, id, id == kBarColorModeId ? 30 : 28, true);
        }
        move(kContextDescriptionId, layoutX, layoutWidth, Scale(window, 48));
        y += Scale(window, 60);
        finishPropertyGroupColumns();
        if (responsive.previewBesideProperties)
            y = (std::max)(y, preview(workspaceTop));
        else y = preview(y);
    }
    else if (state.context.editorTarget == Workflow::EditorTarget::Analysis)
    {
        const int workspaceTop = y;
        setPropertyColumn();
        beginPropertyGroupColumns();
        selectPropertyGroupColumn(0);
        section(0); targetRow(kNavigateOwnerId);
        section(1);
        for (const int id : {kMeanLineEnabledId, kAboveBelowMeanEnabledId,
            kMeanAreaEnabledId, kSdBandEnabledId, kRegressionEnabledId,
            kResidualLinesEnabledId})
        {
            if (!IsWindowVisible(GetDlgItem(window, id))) continue;
            move(id, layoutX, layoutWidth, Scale(window, 28));
            y += Scale(window, 38);
        }
        selectPropertyGroupColumn(1);
        row(kMeanAreaOpacityId + 100, kMeanAreaOpacityId, 28, true);
        row(kSdMultiplierId + 100, kSdMultiplierId, 28, true);
        if (IsWindowVisible(GetDlgItem(window, kCurveEnabledId)))
        {
            section(3);
            move(kCurveEnabledId, layoutX, layoutWidth, Scale(window, 28));
            y += Scale(window, 38);
            row(kCurveModelId + 100, kCurveModelId, 30);
            row(kCurveFitModeId + 100, kCurveFitModeId, 30);
            row(kCurveDegreeId + 100, kCurveDegreeId, 30);
            row(kCurveWindowId + 100, kCurveWindowId, 28, true);
            for (int index = 0; index < 6; ++index)
                row(kCurveCoefficientBaseId + index + 100,
                    kCurveCoefficientBaseId + index, 28, true);
            row(kCurveColorId + 100, kCurveColorId, 28);
            row(kCurveWidthId + 100, kCurveWidthId, 28, true);
            row(kCurveOpacityId + 100, kCurveOpacityId, 28, true);
        }
        if (IsWindowVisible(GetDlgItem(window, kOutlierModeId)))
        {
            section(2);
            row(kOutlierModeId + 100, kOutlierModeId, 30);
            row(kOutlierIqrId + 100, kOutlierIqrId, 28, true);
            row(kOutlierZId + 100, kOutlierZId, 28, true);
            row(kOutlierSizeId + 100, kOutlierSizeId, 28, true);
        }
        move(kContextDescriptionId, layoutX, layoutWidth, Scale(window, 52));
        y += Scale(window, 64);
        finishPropertyGroupColumns();
        if (responsive.previewBesideProperties)
            y = (std::max)(y, preview(workspaceTop));
        else y = preview(y);
    }
    else if (state.context.editorTarget == Workflow::EditorTarget::Animation)
    {
        const int workspaceTop = y;
        setPropertyColumn();
        beginPropertyGroupColumns();
        selectPropertyGroupColumn(0);
        section(0); targetSelector();
        section(2);
        move(kAnimationEnabledId, layoutX, layoutWidth, Scale(window, 28));
        y += Scale(window, 38);
        row(kAnimationModeId + 100, kAnimationModeId, 30);
        row(kAnimationEasingId + 100, kAnimationEasingId, 30);
        if (GetDlgItem(window, kRevealModeId))
            row(kRevealModeId + 100, kRevealModeId, 30);
        if (GetDlgItem(window, kGrowModeId))
            row(kGrowModeId + 100, kGrowModeId, 30);
        selectPropertyGroupColumn(1);
        section(3);
        row(kStartValueId + 100, kStartValueId, 28, true);
        row(kEndValueId + 100, kEndValueId, 28, true);
        section(5);
        row(kAnimationTimeSourceId + 100, kAnimationTimeSourceId, 30);
        row(kAnimationDurationId + 100, kAnimationDurationId, 28, true);
        row(kAnimationHostStartId + 100, kAnimationHostStartId, 28, true);
        row(kAnimationHostEndId + 100, kAnimationHostEndId, 28, true);
        finishPropertyGroupColumns();
        const int propertyBottom = y;
        const auto animationSpatial =
            Workflow::CalculateProjectionSpatialLayout(contentWidth,
                y - workspaceTop, static_cast<int>(client.bottom) - workspaceTop,
                true, true, dpi);
        const int previewTop = responsive.previewBesideProperties
            ? workspaceTop : y;
        int rightY = preview(previewTop);
        const int editorX = responsive.previewBesideProperties
            ? margin + responsive.propertiesWidth + responsive.columnGap : margin;
        const int editorWidth = responsive.previewBesideProperties
            ? responsive.previewWidth : contentWidth;
        layoutX = editorX;
        layoutWidth = editorWidth;
        labelWidth = (std::min)(contract.labelWidth,
            (std::max)(editorWidth * 2 / 5, Scale(window, 86)));
        controlX = layoutX + labelWidth + gap;
        y = rightY;
        const int playbackGap = Scale(window, 8);
        const int playbackWidth = (editorWidth - playbackGap) / 2;
        moveAt(kAnimationPlayId, editorX, y, playbackWidth,
            Scale(window, 30));
        moveAt(kAnimationStopId, editorX + playbackWidth + playbackGap, y,
            editorWidth - playbackWidth - playbackGap, Scale(window, 30));
        y += Scale(window, 40);
        move(kPreviewProgressId + 100, layoutX, labelWidth, Scale(window, 28));
        const int numericWidth = (std::min)(contract.numericControlWidth,
            Scale(window, 72));
        const int sliderWidth = (std::max)(1,
            editorWidth - labelWidth - gap * 2 - numericWidth);
        move(kPreviewSliderId, controlX, sliderWidth, Scale(window, 30));
        move(kPreviewProgressId, controlX + sliderWidth + gap, numericWidth,
            Scale(window, 28));
        y += Scale(window, 42);
        section(4);
        move(kCurveEditorLabelId, editorX, editorWidth, Scale(window, 36));
        y += Scale(window, 40);
        const int curveHeight = (std::clamp)((std::min)(
                animationSpatial.editorSurface.height, editorWidth * 3 / 5),
            Scale(window, 150), Scale(window, 220));
        move(kWorkflowCurveEditorId, editorX, editorWidth, curveHeight);
        y += curveHeight + Scale(window, 12);
        move(kContextDescriptionId, editorX, editorWidth, Scale(window, 44));
        y += Scale(window, 56);
        if (responsive.previewBesideProperties)
            y = (std::max)(y, propertyBottom);
    }
    else if (state.context.editorTarget == Workflow::EditorTarget::Function)
    {
        // Function controls are laid out in stable hosted-content coordinates.
        // This pass only records logical rects. Projection and HWND placement
        // happen atomically after content height and scroll clamping are final.
        const int workspaceTop = y;
        auto functionLayout = Workflow::CalculateFunctionWorkspaceLayout(
            contentWidth, static_cast<int>(client.bottom) - workspaceTop, dpi);
        if (state.functionSurface)
        {
            const int surfaceHeight = NaturalFunctionEditorSurfacePreferredHeight(
                state.functionSurface, functionLayout.definition.width);
            const int requiredDefinitionHeight = surfaceHeight + Scale(window, 30);
            if (requiredDefinitionHeight > functionLayout.definition.height)
            {
                const int delta = requiredDefinitionHeight -
                    functionLayout.definition.height;
                functionLayout.definition.height = requiredDefinitionHeight;
                for (auto* rectangle : {&functionLayout.domain,
                    &functionLayout.displayRange, &functionLayout.appearance,
                    &functionLayout.analysisControls})
                    rectangle->y += delta;
                functionLayout.contentHeight = (std::max)({
                    functionLayout.definition.Bottom(),
                    functionLayout.domain.Bottom(),
                    functionLayout.displayRange.Bottom(),
                    functionLayout.appearance.Bottom(),
                    functionLayout.preview.Bottom(),
                    functionLayout.analysisControls.Bottom(),
                    functionLayout.analysisResults.Bottom()});
            }
        }
        functionLayoutTier = functionLayout.tier;
        const auto absolute = [&](Workflow::ProjectionSpatialRect rectangle)
        {
            rectangle.x += margin;
            rectangle.y += workspaceTop;
            return rectangle;
        };
        const auto definition = absolute(functionLayout.definition);
        const auto domain = absolute(functionLayout.domain);
        const auto displayRange = absolute(functionLayout.displayRange);
        const auto appearance = absolute(functionLayout.appearance);
        const auto livePreview = absolute(functionLayout.preview);
        const auto analysis = absolute(functionLayout.analysisControls);
        const auto results = absolute(functionLayout.analysisResults);
#if defined(_DEBUG)
        functionSectionBounds = {{L"Definition", definition},
            {L"MathPad", definition}, {L"Domain", domain},
            {L"DisplayRange", displayRange}, {L"Appearance", appearance},
            {L"Preview", livePreview}, {L"Analysis", analysis},
            {L"Results", results}};
#endif
        auto localSection = [&](int ordinal,
            const Workflow::ProjectionSpatialRect& rectangle, int& cursor)
        {
            moveAt(kSectionLabelBaseId + ordinal, rectangle.x, cursor,
                rectangle.width, Scale(window, 24));
            cursor += Scale(window, 30);
        };
        auto localRow = [&](int labelId, int controlId,
            const Workflow::ProjectionSpatialRect& rectangle, int& cursor,
            int height = 28, bool numeric = false)
        {
            if (!FunctionControlVisible(state, controlId))
            {
                moveAt(labelId, rectangle.x, cursor, 1, 1);
                moveAt(controlId, rectangle.x, cursor, 1, 1);
                return;
            }
            const int localLabel = (std::clamp)(rectangle.width * 42 / 100,
                Scale(window, 72), Scale(window, 142));
            const int localGap = Scale(window, 10);
            const int available = (std::max)(rectangle.width - localLabel -
                localGap, 1);
            moveAt(labelId, rectangle.x, cursor, localLabel,
                Scale(window, height));
            moveAt(controlId, rectangle.x + localLabel + localGap, cursor,
                numeric ? (std::min)(contract.numericControlWidth, available)
                        : available,
                Scale(window, height));
            cursor += Scale(window, height + 10);
        };
        auto localPair = [&](int firstLabelId, int firstControlId,
            int secondLabelId, int secondControlId,
            const Workflow::ProjectionSpatialRect& rectangle, int& cursor,
            int height = 28)
        {
            const bool firstVisible = FunctionControlVisible(state,
                firstControlId);
            const bool secondVisible = FunctionControlVisible(state,
                secondControlId);
            if (!firstVisible && !secondVisible)
            {
                localRow(firstLabelId, firstControlId, rectangle, cursor,
                    height, true);
                localRow(secondLabelId, secondControlId, rectangle, cursor,
                    height, true);
                return;
            }
            if (functionLayout.tier == Workflow::
                    ProjectionResponsiveLayoutContract::Tier::Narrow ||
                !firstVisible || !secondVisible)
            {
                if (firstVisible)
                    localRow(firstLabelId, firstControlId, rectangle, cursor,
                        height, true);
                if (secondVisible)
                    localRow(secondLabelId, secondControlId, rectangle, cursor,
                        height, true);
                return;
            }
            const int pairGap = Scale(window, 12);
            const int half = (std::max)((rectangle.width - pairGap) / 2, 1);
            const int pairLabel = (std::clamp)(half * 38 / 100,
                Scale(window, 32), Scale(window, 94));
            const int pairControl = (std::max)(half - pairLabel -
                Scale(window, 6), 1);
            moveAt(firstLabelId, rectangle.x, cursor, pairLabel,
                Scale(window, height));
            moveAt(firstControlId, rectangle.x + pairLabel + Scale(window, 6),
                cursor, pairControl, Scale(window, height));
            const int secondX = rectangle.x + half + pairGap;
            moveAt(secondLabelId, secondX, cursor, pairLabel,
                Scale(window, height));
            moveAt(secondControlId,
                secondX + pairLabel + Scale(window, 6), cursor, pairControl,
                Scale(window, height));
            cursor += Scale(window, height + 10);
        };
        auto analysisToggleGrid = [&](
            const Workflow::ProjectionSpatialRect& rectangle, int& cursor)
        {
            const std::array<int, 4> ids{kFunctionTangentEnabledId,
                kFunctionFirstEnabledId, kFunctionSecondEnabledId,
                kFunctionIntegralEnabledId};
            if (functionLayout.tier == Workflow::
                ProjectionResponsiveLayoutContract::Tier::Narrow)
            {
                for (const int id : ids)
                {
                    moveAt(id, rectangle.x, cursor, rectangle.width,
                        Scale(window, 28));
                    cursor += Scale(window, 36);
                }
                return;
            }
            const int toggleGap = Scale(window, 12);
            const int width = (std::max)((rectangle.width - toggleGap) / 2, 1);
            for (std::size_t index = 0; index < ids.size(); ++index)
            {
                const int column = static_cast<int>(index % 2);
                const int rowIndex = static_cast<int>(index / 2);
                moveAt(ids[index], rectangle.x + column * (width + toggleGap),
                    cursor + rowIndex * Scale(window, 36), width,
                    Scale(window, 28));
            }
            cursor += Scale(window, 72);
        };

        moveAt(kSectionLabelBaseId, definition.x,
            definition.y,
            definition.width, Scale(window, 24));
        moveAt(kNaturalFunctionSurfaceId, definition.x,
            definition.y + Scale(window, 30), definition.width,
            (std::max)(definition.height - Scale(window, 30), 1));

        int domainY = domain.y;
        localSection(2, domain, domainY);
        localRow(kFunctionXMinId + 100, kFunctionXMinId, domain, domainY,
            28, true);
        localRow(kFunctionXMaxId + 100, kFunctionXMaxId, domain, domainY,
            28, true);

        int displayRangeY = displayRange.y;
        localSection(3, displayRange, displayRangeY);
        localRow(kFunctionViewportModeId + 100, kFunctionViewportModeId,
            displayRange, displayRangeY, 30);
        localRow(kFunctionYMinId + 100, kFunctionYMinId, displayRange,
            displayRangeY, 28, true);
        localRow(kFunctionYMaxId + 100, kFunctionYMaxId, displayRange,
            displayRangeY, 28, true);

        int appearanceY = appearance.y;
        localSection(4, appearance, appearanceY);
        localRow(kFunctionColorId + 100, kFunctionColorId, appearance,
            appearanceY);
        localRow(kFunctionWidthId + 100, kFunctionWidthId, appearance,
            appearanceY, 28, true);
        localRow(kFunctionOpacityId + 100, kFunctionOpacityId, appearance,
            appearanceY, 28, true);
        moveAt(kFunctionAsymptotesId, appearance.x, appearanceY,
            appearance.width, Scale(window, 28));

        moveAt(kPreviewLabelId, livePreview.x, livePreview.y,
            livePreview.width, Scale(window, 24));
        moveAt(kPreviewSurfaceId, livePreview.x,
            livePreview.y + Scale(window, 30), livePreview.width,
            (std::max)(livePreview.height - Scale(window, 30), 1));

        int analysisY = analysis.y;
        localSection(5, analysis, analysisY);
        moveAt(kFunctionPointEnabledId, analysis.x, analysisY,
            analysis.width, Scale(window, 28)); analysisY += Scale(window, 36);
        localRow(kFunctionAnalysisXId + 100, kFunctionAnalysisXId, analysis,
            analysisY, 28, true);
        localRow(kFunctionPointSourceId + 100, kFunctionPointSourceId,
            analysis, analysisY, 30);
        localPair(kFunctionPointStartId + 100, kFunctionPointStartId,
            kFunctionPointEndId + 100, kFunctionPointEndId,
            analysis, analysisY);
        localRow(kFunctionMotionEasingId + 100, kFunctionMotionEasingId,
            analysis, analysisY, 30);
        {
            const int progressLabel = (std::clamp)(analysis.width * 30 / 100,
                Scale(window, 72), Scale(window, 120));
            const int numeric = Scale(window, 62);
            moveAt(kFunctionMotionProgressId + 100, analysis.x, analysisY,
                progressLabel, Scale(window, 28));
            moveAt(kFunctionMotionSliderId, analysis.x + progressLabel,
                analysisY, (std::max)(analysis.width - progressLabel -
                    numeric - Scale(window, 8), 1), Scale(window, 28));
            moveAt(kFunctionMotionProgressId,
                analysis.x + analysis.width - numeric, analysisY, numeric,
                Scale(window, 28));
            analysisY += Scale(window, 38);
        }
        analysisToggleGrid(analysis, analysisY);
        localPair(kFunctionIntegralAId + 100, kFunctionIntegralAId,
            kFunctionIntegralBId + 100, kFunctionIntegralBId,
            analysis, analysisY);
        moveAt(kFunctionIntegralMotionId, analysis.x, analysisY,
            analysis.width, Scale(window, 28)); analysisY += Scale(window, 36);
        localPair(kFunctionIntegralUpperStartId + 100,
            kFunctionIntegralUpperStartId,
            kFunctionIntegralUpperEndId + 100,
            kFunctionIntegralUpperEndId, analysis, analysisY);
        localRow(kIntegralDecompositionModeId + 100,
            kIntegralDecompositionModeId, analysis, analysisY, 30);
        localRow(kIntegralManualSplitsId + 100,
            kIntegralManualSplitsId, analysis, analysisY, 28);
        moveAt(kIntegralParameterTrackId, analysis.x, analysisY,
            analysis.width, Scale(window, 74));
        analysisY += Scale(window, 82);
        moveAt(kIntegralSegmentsId, analysis.x, analysisY,
            analysis.width, Scale(window, 66));
        analysisY += Scale(window, 74);

        int resultsY = results.y;
        localSection(6, results, resultsY);
        localRow(kFunctionRelationTypeId + 100, kFunctionRelationTypeId,
            results, resultsY, 38);
        localRow(kFunctionProjectionId + 100, kFunctionProjectionId,
            results, resultsY, 46);
        localRow(kFunctionValueResultId + 100, kFunctionValueResultId,
            results, resultsY);
        localRow(kFunctionLeftLimitId + 100, kFunctionLeftLimitId,
            results, resultsY);
        localRow(kFunctionRightLimitId + 100, kFunctionRightLimitId,
            results, resultsY);
        localRow(kFunctionContinuityId + 100, kFunctionContinuityId,
            results, resultsY);
        localRow(kFunctionFirstResultId + 100, kFunctionFirstResultId,
            results, resultsY);
        localRow(kFunctionSecondResultId + 100, kFunctionSecondResultId,
            results, resultsY);
        localRow(kFunctionTangentResultId + 100, kFunctionTangentResultId,
            results, resultsY);
        localRow(kFunctionIntegralResultId + 100, kFunctionIntegralResultId,
            results, resultsY);
        y = workspaceTop + functionLayout.contentHeight + Scale(window, 12);
    }
    else if (state.context.editorTarget == Workflow::EditorTarget::Transition)
    {
        const int workspaceTop = y;
        const int columnGap = Scale(window, 18);
        const bool sideBySide = Workflow::UseHorizontalTransitionEditorLayout(
            contentWidth, static_cast<int>(GetDpiForWindow(window)));
        const int propertiesWidth = sideBySide
            ? (contentWidth - columnGap) * 48 / 100 : contentWidth;
        const int previewX = sideBySide
            ? margin + propertiesWidth + columnGap : margin;
        const int previewWidth = sideBySide
            ? contentWidth - propertiesWidth - columnGap : contentWidth;
        layoutX = margin;
        layoutWidth = propertiesWidth;
        labelWidth = (std::clamp)(propertiesWidth * 42 / 100,
            Scale(window, 100), Scale(window, 160));
        controlX = layoutX + labelWidth + gap;
        section(0);
        const int endpointGap = Scale(window, 10);
        const int endpointWidth = (layoutWidth - endpointGap) / 2;
        moveAt(kTransitionSourceSummaryId, layoutX, y, endpointWidth,
            Scale(window, 84));
        moveAt(kTransitionTargetSummaryId,
            layoutX + endpointWidth + endpointGap, y,
            layoutWidth - endpointWidth - endpointGap, Scale(window, 84));
        y += Scale(window, 96);
        section(1);
        move(kTransitionMappingSummaryId, layoutX, layoutWidth,
            Scale(window, 24));
        y += Scale(window, 28);
        move(kTransitionMappingDetailId, layoutX, layoutWidth,
            Scale(window, 38));
        y += Scale(window, 48);
        section(2);
        row(kTransitionModeId + 100, kTransitionModeId, 30);
        row(kMathAnimationModeId + 100, kMathAnimationModeId, 30);
        row(kMathConstructionStyleId + 100, kMathConstructionStyleId, 30);
        row(kMathFormulaStepDelayId + 100, kMathFormulaStepDelayId, 28, true);
        row(kMathMatrixCellOrderId + 100, kMathMatrixCellOrderId, 30);
        row(kMathMatrixCellStepDelayId + 100, kMathMatrixCellStepDelayId, 28, true);
        row(kMathFrameElementOffsetId + 100, kMathFrameElementOffsetId, 28, true);
        if (IsWindowVisible(GetDlgItem(window,kMatrixSequenceListId)))
        {
            move(kMatrixSequenceListId,layoutX,layoutWidth,Scale(window,112));
            y += Scale(window,120);
            const int buttonGap=Scale(window,5);
            const int buttonWidth=(layoutWidth-buttonGap*4)/5;
            int buttonX=layoutX;
            for(const int id:{kMatrixSequenceAddId,kMatrixSequenceDuplicateId,
                kMatrixSequenceDeleteId,kMatrixSequenceUpId,kMatrixSequenceDownId})
            {
                moveAt(id,buttonX,y,buttonWidth,Scale(window,28));
                buttonX+=buttonWidth+buttonGap;
            }
            y+=Scale(window,36);
            move(kMatrixSequenceEnabledId,layoutX,layoutWidth,Scale(window,28));
            y+=Scale(window,36);
            row(kMatrixSequenceDurationId+100,kMatrixSequenceDurationId,28,true);
            row(kMatrixSequenceEasingId+100,kMatrixSequenceEasingId,30);
            move(kMatrixSequenceSummaryId,layoutX,layoutWidth,Scale(window,48));
            y+=Scale(window,56);
        }
        if (IsWindowVisible(GetDlgItem(window,kCalculationSequenceListId)))
        {
            move(kCalculationSequenceListId,layoutX,layoutWidth,Scale(window,112));
            y += Scale(window,120);
            const int buttonGap=Scale(window,5);
            const int buttonWidth=(layoutWidth-buttonGap*4)/5;
            int buttonX=layoutX;
            for(const int id:{kCalculationSequenceAddId,
                kCalculationSequenceDuplicateId,kCalculationSequenceDeleteId,
                kCalculationSequenceUpId,kCalculationSequenceDownId})
            {
                moveAt(id,buttonX,y,buttonWidth,Scale(window,28));
                buttonX+=buttonWidth+buttonGap;
            }
            y+=Scale(window,36);
            move(kCalculationSequenceEnabledId,layoutX,layoutWidth,
                Scale(window,28));
            y+=Scale(window,36);
            row(kCalculationOperationTypeId+100,
                kCalculationOperationTypeId,28);
            row(kCalculationMatrixASourceId+kCalculationLabelIdOffset,
                kCalculationMatrixASourceId,30);
            row(kCalculationVectorSourceId+100,kCalculationVectorSourceId,30);
            row(kCalculationPowerExponentId+kCalculationLabelIdOffset,
                kCalculationPowerExponentId,28,true);
            row(kCalculationScalarSourceLabelId,
                kCalculationScalarSourceId,30);
            row(kCalculationScalarValueLabelId,
                kCalculationScalarValueId,28,true);
            const auto matrixGrid=[&](int rowsId,int columnsId,int labelId,
                int cellBase,int leftBracketId,int rightBracketId,
                std::size_t rows,std::size_t columns)
            {
                if(!IsWindowVisible(GetDlgItem(window,rowsId))) return;
                const auto grid=Mathematics::CalculateMatrixEditorLayout(
                    layoutX,y,layoutWidth,static_cast<int>(GetDpiForWindow(window)),
                    rows,columns,true);
                if(!grid.IsValid()) return;
                moveAt(labelId,grid.labelBounds.x,grid.labelBounds.y,
                    grid.labelBounds.width,grid.labelBounds.height);
                moveAt(rowsId,grid.rowSelectorBounds.x,
                    grid.rowSelectorBounds.y,grid.rowSelectorBounds.width,
                    grid.rowSelectorBounds.height);
                moveAt(columnsId,grid.columnSelectorBounds.x,
                    grid.columnSelectorBounds.y,
                    grid.columnSelectorBounds.width,
                    grid.columnSelectorBounds.height);
                moveAt(leftBracketId,grid.leftBracketBounds.x,
                    grid.leftBracketBounds.y,grid.leftBracketBounds.width,
                    grid.leftBracketBounds.height);
                moveAt(rightBracketId,grid.rightBracketBounds.x,
                    grid.rightBracketBounds.y,grid.rightBracketBounds.width,
                    grid.rightBracketBounds.height);
                for(std::size_t rowIndex=0;rowIndex<rows;++rowIndex)
                    for(std::size_t columnIndex=0;columnIndex<columns;++columnIndex)
                    {
                        const auto& cell=grid.Cell(rowIndex,columnIndex);
                        moveAt(cellBase+static_cast<int>(rowIndex*4+columnIndex),
                            cell.x,cell.y,cell.width,cell.height);
                    }
                y=grid.editorBounds.Bottom()+Scale(window,8);
            };
            if(const auto* operation=SelectedCalculationOperation(state.values);
                operation)
            {
                const auto projection=Mathematics::
                    BuildMatrixCalculationInspectorProjection(
                        Mathematics::MathematicalAnimationMode::
                            MatrixCalculationSequence,operation);
                if(projection.manualMatrixA&&operation->type!=Mathematics::
                    MatrixCalculationOperationType::MatrixVectorMultiply)
                    matrixGrid(kCalculationMatrixARowsId,
                        kCalculationMatrixAColumnsId,
                        kCalculationMatrixARowsId+kCalculationLabelIdOffset,
                        kCalculationMatrixACellBaseId,
                        kCalculationMatrixALeftBracketId,
                        kCalculationMatrixARightBracketId,
                        operation->matrixMatrix.matrixA.Rows(),
                        operation->matrixMatrix.matrixA.Columns());
                if(projection.manualMatrix)
                    matrixGrid(kCalculationMatrixBRowsId,
                            kCalculationMatrixBColumnsId,
                            kCalculationMatrixBRowsId+kCalculationLabelIdOffset,
                            kCalculationMatrixBCellBaseId,
                            kCalculationMatrixBLeftBracketId,
                            kCalculationMatrixBRightBracketId,
                            operation->matrixMatrix.manualMatrixB.Rows(),
                            operation->matrixMatrix.manualMatrixB.Columns());
                if(IsWindowVisible(GetDlgItem(window,kCalculationSwapOperandsId)))
                {
                    move(kCalculationSwapOperandsId,layoutX,layoutWidth,
                        Scale(window,28));
                    y+=Scale(window,36);
                }
            }
            row(kCalculationDurationId+100,kCalculationDurationId,28,true);
            row(kCalculationEasingId+100,kCalculationEasingId,30);
            move(kCalculationSummaryId,layoutX,layoutWidth,Scale(window,48));
            y+=Scale(window,56);
        }
        row(kMatrixObjectTypeId+100,kMatrixObjectTypeId,30);
        row(kMatrixVectorOperationId+100,kMatrixVectorOperationId,30);
        const auto vectorRow=[&](int xId,int yId,const wchar_t* label)
        {
            if(!IsWindowVisible(GetDlgItem(window,xId))) return;
            const int vectorLabelWidth=Scale(window,72);
            const int vectorGap=Scale(window,6);
            const int editWidth=(std::max)((layoutWidth-vectorLabelWidth-
                vectorGap*2)/2,Scale(window,48));
            SetWindowTextW(GetDlgItem(window,xId+100),label);
            ShowWindow(GetDlgItem(window,yId+100),SW_HIDE);
            moveAt(xId+100,layoutX,y,vectorLabelWidth,Scale(window,28));
            moveAt(xId,layoutX+vectorLabelWidth+vectorGap,y,editWidth,
                Scale(window,28));
            moveAt(yId,layoutX+vectorLabelWidth+vectorGap+editWidth+vectorGap,
                y,editWidth,Scale(window,28));
            y+=Scale(window,40);
        };
        vectorRow(kMatrixVectorXId,kMatrixVectorYId,
            state.values.matrixVectorOperationMode==1?L"vA =":L"v =");
        vectorRow(kMatrixVectorTargetXId,kMatrixVectorTargetYId,L"vB =");
        for(const int id:{kMatrixPointXId,kMatrixPointYId,
            kMatrixFunctionXMinId,kMatrixFunctionXMaxId,
            kMatrixImageCenterXId,kMatrixImageCenterYId,kMatrixImageWidthId,
            kMatrixImageHeightId,kMatrixImageOpacityId}) row(id+100,id,28,true);
        row(kMatrixFunctionExpressionId+100,kMatrixFunctionExpressionId,28);
        if(IsWindowVisible(GetDlgItem(window,kMatrixImagePathId)))
        {
            move(kMatrixImagePathId+100,layoutX,labelWidth,Scale(window,28));
            const int browseWidth=Scale(window,84);
            moveAt(kMatrixImagePathId,controlX,y,
                (std::max)(layoutWidth-labelWidth-gap-browseWidth-Scale(window,6),1),
                Scale(window,28));
            moveAt(kMatrixImageBrowseId,layoutX+layoutWidth-browseWidth,y,
                browseWidth,Scale(window,28));
            y+=Scale(window,40);
        }
        row(kMatrixTransformSourceId + 100, kMatrixTransformSourceId, 30);
        if(IsWindowVisible(GetDlgItem(window,kMatrixAId)))
        {
            const auto matrixLayout = Mathematics::CalculateMatrixEditorLayout(
                layoutX, y, layoutWidth, dpi, 2, 2);
            const auto place = [&](int id,
                const Mathematics::MatrixEditorRect& bounds)
            {
                moveAt(id, bounds.x, bounds.y, bounds.width, bounds.height);
            };
            place(kMatrixAId + 100, matrixLayout.labelBounds);
            place(kMatrixLeftBracketId, matrixLayout.leftBracketBounds);
            place(kMatrixRightBracketId, matrixLayout.rightBracketBounds);
            place(kMatrixAId, matrixLayout.Cell(0, 0));
            place(kMatrixBId, matrixLayout.Cell(0, 1));
            place(kMatrixCId, matrixLayout.Cell(1, 0));
            place(kMatrixDId, matrixLayout.Cell(1, 1));
            y = matrixLayout.editorBounds.Bottom() + Scale(window, 8);
        }
        if (IsWindowVisible(GetDlgItem(window,kMatrixMathPadToggleId)))
        {
            move(kMatrixMathPadToggleId,layoutX,Scale(window,118),Scale(window,28));
            y+=Scale(window,36);
        }
        if (state.matrixMathPadVisible &&
            IsWindowVisible(GetDlgItem(window,kMatrixMathPadFirstId)))
        {
            const auto pad=CalculateMathPadPanelLayout(layoutWidth,
                static_cast<int>(GetDpiForWindow(window)));
            const auto buttons=FunctionMathPadButtons();
            for(std::size_t index=0;index<buttons.size();++index)
            {
                const int column=static_cast<int>(index)%pad.columns;
                const int rowIndex=static_cast<int>(index)/pad.columns;
                moveAt(kMatrixMathPadFirstId+static_cast<int>(index),
                    layoutX+column*(pad.buttonWidth+pad.gap),
                    y+rowIndex*(pad.buttonHeight+pad.gap),
                    pad.buttonWidth,pad.buttonHeight);
            }
            y+=pad.height+Scale(window,8);
        }
        for (const int id : {kMatrixRotationId,kMatrixScaleXId,kMatrixScaleYId,
            kMatrixShearFactorId,kMatrixGridExtentId}) row(id + 100,id,28,true);
        row(kMatrixShearAxisId + 100,kMatrixShearAxisId,30);
        row(kMatrixReflectionAxisId + 100,kMatrixReflectionAxisId,30);
        row(kMatrixShapeId + 100,kMatrixShapeId,30);
        for (const int id : {kMatrixShowGridId,kMatrixShowSourceGridId,
            kMatrixShowAxesId,kMatrixShowBasisId,kMatrixShowGeometryId,
            kMatrixShowSourceGhostId})
            if (IsWindowVisible(GetDlgItem(window,id)))
            { move(id,layoutX,layoutWidth,Scale(window,28)); y += Scale(window,36); }
        if (IsWindowVisible(GetDlgItem(window,kMatrixCurrentReadoutId)))
        { move(kMatrixCurrentReadoutId,layoutX,layoutWidth,Scale(window,54)); y += Scale(window,62); }
        row(kTransitionStrategyId + 100, kTransitionStrategyId, 30);
        row(kTransitionResolvedStrategyId + 100,
            kTransitionResolvedStrategyId, 28);
        row(kTransitionEasingId + 100, kTransitionEasingId, 30);
        row(kTransitionMotionProfileId + 100,
            kTransitionMotionProfileId, 30);
        row(kTransitionMotionStaggerId + 100,
            kTransitionMotionStaggerId, 28, true);
        if (IsWindowVisible(GetDlgItem(window, kTransitionPointStartId)))
        {
            row(kTransitionPointStartId + 100, kTransitionPointStartId, 28, true);
            row(kTransitionPointEndId + 100, kTransitionPointEndId, 28, true);
        }
        if (IsWindowVisible(GetDlgItem(window, kTransitionIntegralStartId)))
        {
            row(kTransitionIntegralStartId + 100, kTransitionIntegralStartId,
                28, true);
            row(kTransitionIntegralEndId + 100, kTransitionIntegralEndId,
                28, true);
        }
        section(3);
        row(kTransitionAppearanceId + 100, kTransitionAppearanceId, 30);
        if (IsWindowVisible(GetDlgItem(window, kTransitionFluidityId)))
        {
            const int fluidityTop = y;
            const int fluidityNumberWidth = Scale(window, 62);
            moveAt(kTransitionFluidityId + 100, layoutX, fluidityTop,
                labelWidth, Scale(window, 28));
            moveAt(kTransitionFluiditySliderId, controlX, fluidityTop,
                (std::max)(layoutX + layoutWidth - controlX -
                    fluidityNumberWidth - Scale(window, 8), 1),
                Scale(window, 28));
            moveAt(kTransitionFluidityId,
                layoutX + layoutWidth - fluidityNumberWidth, fluidityTop,
                fluidityNumberWidth, Scale(window, 28));
            y += Scale(window, 40);
        }
        row(kTransitionQualityId + 100, kTransitionQualityId, 30);
        row(kTransitionEventProgressId + 100,
            kTransitionEventProgressId, 28, true);
        section(4);
        move(kTransitionTemporalSourceId, layoutX, layoutWidth,
            Scale(window, 24));
        move(kTransitionHostRangeId, layoutX, layoutWidth,
            Scale(window, 24));
        move(kTransitionHostProgressId, layoutX, layoutWidth,
            Scale(window, 24));
        const int progressTop = y;
        moveAt(kTransitionProgressId + 100, layoutX, progressTop,
            labelWidth, Scale(window, 28));
        const int numericWidth = Scale(window, 62);
        moveAt(kTransitionProgressSliderId, controlX, progressTop,
            (std::max)(layoutX + layoutWidth - controlX - numericWidth -
                Scale(window, 8), 1), Scale(window, 28));
        moveAt(kTransitionProgressId,
            layoutX + layoutWidth - numericWidth, progressTop,
            numericWidth, Scale(window, 28));
        y += Scale(window, 42);
        row(kTransitionDurationId + 100, kTransitionDurationId, 28, true);
        const int playbackGap = Scale(window, 8);
        const int playbackWidth = (layoutWidth - playbackGap) / 2;
        moveAt(kTransitionPlayId, layoutX, y, playbackWidth,
            Scale(window, 30));
        moveAt(kTransitionStopId, layoutX + playbackWidth + playbackGap, y,
            layoutWidth - playbackWidth - playbackGap, Scale(window, 30));
        y += Scale(window, 42);
        const int propertyBottom = y;
        if (sideBySide)
        {
            const int previewLabelHeight = Scale(window, 24);
            const int previewGap = Scale(window, 6);
            const int previewTop = workspaceTop + previewLabelHeight +
                previewGap;
            const int desiredPreviewHeight = (std::max)(Scale(window, 360),
                propertyBottom - previewTop);
            const auto viewport = Workflow::CalculateTransitionPreviewViewport(
                previewX, previewTop, previewWidth, desiredPreviewHeight,
                client.right - client.left, client.bottom - client.top,
                margin);
            moveAt(kSectionLabelBaseId + 5, viewport.x,
                (std::max)(margin, viewport.y - previewLabelHeight - previewGap),
                viewport.width, previewLabelHeight);
            moveAt(kPreviewSurfaceId, viewport.x, viewport.y,
                viewport.width, viewport.height);
            y = (std::max)(propertyBottom, workspaceTop + Scale(window, 402));
        }
        else
        {
            y += Scale(window, 10);
            moveAt(kSectionLabelBaseId + 5, margin, y, contentWidth,
                Scale(window, 24));
            y += Scale(window, 30);
            moveAt(kPreviewSurfaceId, margin, y, contentWidth,
                Scale(window, 300));
            y += Scale(window, 312);
        }
    }

    if (state.model.CanMutate())
    {
        move(kApplyId, margin, contract.buttonWidth, Scale(window, 34));
        y += Scale(window, 44);
        move(kStatusId, margin, contentWidth, Scale(window, 26));
        y += Scale(window, 36);
    }
    state.contentHeight = y + (functionPage ? 0 : state.scrollOffset);
    SCROLLINFO scroll{sizeof(scroll), SIF_PAGE | SIF_RANGE | SIF_POS};
    scroll.nMin = 0;
    scroll.nMax = (std::max)(state.contentHeight - 1, 0);
    scroll.nPage = static_cast<UINT>((std::max)(client.bottom, 1L));
    const int maximum = (std::max)(state.contentHeight - client.bottom, 0L);
    scroll.nPos = (std::clamp)(state.scrollOffset, 0, maximum);
    state.scrollOffset = scroll.nPos;
    SetScrollInfo(window, SB_VERT, &scroll, TRUE);
    if (functionPage)
    {
        for (HWND control : state.controls)
        {
            if (!control || !IsWindow(control)) continue;
            const int id = GetDlgCtrlID(control);
            if (functionPlacements.find(id) == functionPlacements.end())
                functionPlacements.emplace(id, FunctionControlPlacement{
                    {0, 0, 1, 1}, false});
        }
        for (const auto& [id, placement] : functionPlacements)
        {
            HWND control = GetDlgItem(window, id);
            if (!control) continue;
            const auto finalRect = Workflow::ProjectHostedContentRect(
                placement.logicalRect, state.scrollOffset);
            const auto old = liveHostedWindows.find(control);
            wchar_t className[32]{};
            GetClassNameW(control, className,
                static_cast<int>(std::size(className)));
            const bool nativeComboHeight = _wcsicmp(className,
                WC_COMBOBOXW) == 0;
            const bool geometryChanged = old == liveHostedWindows.end() ||
                old->second.rect.x != finalRect.x ||
                old->second.rect.y != finalRect.y ||
                old->second.rect.width != finalRect.width ||
                (!nativeComboHeight &&
                    old->second.rect.height != finalRect.height) ||
                old->second.visible != placement.visible;
            if (!geometryChanged) continue;
            const UINT flags = SWP_NOACTIVATE | SWP_NOZORDER |
                SWP_NOOWNERZORDER | (geometryChanged ? SWP_NOCOPYBITS : 0) |
                (placement.visible
                    ? SWP_SHOWWINDOW : SWP_HIDEWINDOW);
            layoutTransaction.Move(control, finalRect.x, finalRect.y,
                finalRect.width, finalRect.height, flags);
        }
    }
    const auto layoutCommit = layoutTransaction.Commit();
#if defined(_DEBUG)
    if (!layoutCommit.Succeeded())
    {
        std::wostringstream line;
        line << L"[PROJECTION_LAYOUT_COMMIT_FAILURE] pid="
            << GetCurrentProcessId() << L" thread=" << GetCurrentThreadId()
            << L" target=" << static_cast<int>(state.context.editorTarget)
            << L" deferStarted=" << layoutCommit.deferStarted
            << L" deferFailed=" << layoutCommit.deferFailed
            << L" deferCommitted=" << layoutCommit.deferCommitted
            << L" fallback=" << layoutCommit.fallbackApplied
            << L" fallbackSucceeded=" << layoutCommit.fallbackSucceeded
            << L" error=" << layoutCommit.error;
        WriteFunctionGeometryDiagnostic(line.str());
    }
#endif
#if defined(_DEBUG) && defined(BASIC_S_PR79_HOTFIX_C_DIAGNOSTICS)
    AuditCalculationRuntime(window, state, L"FINAL_POST_LAYOUT", true);
#endif
    if (state.context.editorTarget == Workflow::EditorTarget::Transition)
    {
        for (const int bracketId : {kMatrixLeftBracketId,
            kMatrixRightBracketId})
            if (HWND bracket = GetDlgItem(window, bracketId);
                bracket && IsWindowVisible(bracket))
                InvalidateRect(bracket, nullptr, FALSE);
    }
    std::vector<Workflow::ProjectionDamageTransition> transitions;
    transitions.reserve(state.controls.size());
    std::map<HWND, HostedWindowSnapshot> committedHostedWindows;
    for (HWND control : state.controls)
    {
        if (!control || !IsWindow(control)) continue;
        RECT newRect{};
        GetWindowRect(control, &newRect);
        MapWindowPoints(nullptr, window,
            reinterpret_cast<POINT*>(&newRect), 2);
        const HostedWindowSnapshot committed{
            {newRect.left, newRect.top, newRect.right - newRect.left,
                newRect.bottom - newRect.top},
            IsWindowVisible(control) != FALSE};
        const auto previous = state.presentedHostedWindows.find(control);
        transitions.push_back({
            previous != state.presentedHostedWindows.end()
                ? previous->second.rect : Workflow::ProjectionSpatialRect{},
            committed.rect,
            previous != state.presentedHostedWindows.end() &&
                previous->second.visible,
            committed.visible});
        committedHostedWindows.emplace(control, committed);
    }
    const Workflow::ProjectionSpatialRect currentClient{
        client.left, client.top, client.right - client.left,
        client.bottom - client.top};
    const auto presentationDamage =
        Workflow::BuildHostedProjectionPresentationDamage(transitions,
            currentClient, state.hasPreviousHostedClient
                ? std::optional{state.previousHostedClient} : std::nullopt);
    state.presentedHostedWindows = std::move(committedHostedWindows);
    state.previousHostedClient = currentClient;
    state.hasPreviousHostedClient = true;
    HRGN damage = CreateRectRgn(0, 0, 0, 0);
    bool hasDamage = false;
    for (const auto& rectangle : presentationDamage)
    {
        if (!damage) break;
        RECT requested{rectangle.x, rectangle.y, rectangle.Right(),
            rectangle.Bottom()};
        RECT clipped{};
        if (!IntersectRect(&clipped, &requested, &client)) continue;
        HRGN part = CreateRectRgnIndirect(&clipped);
        if (!part) continue;
        CombineRgn(damage, damage, part, RGN_OR);
        DeleteObject(part);
        hasDamage = true;
    }
    if (damage)
    {
        if (hasDamage)
            RedrawWindow(window, nullptr, damage,
                Workflow::kHostedProjectionPresentationFlags);
        DeleteObject(damage);
    }
#if defined(_DEBUG)
    if (functionPage)
        AuditFunctionRuntimeGeometry(window, state, functionPlacements,
            functionSectionBounds, functionLayoutTier, dpi);
#endif
    if (!functionPage && state.scrollOffset != projectedScrollOffset)
    {
        Layout(window, state);
        return;
    }
    if (HWND previewSurface = GetDlgItem(window, kPreviewSurfaceId))
        InvalidateRect(previewSurface, nullptr, FALSE);
}

void UpdateContextDescription(HWND window, const PageState& state)
{
    const auto groups = state.model.controls;
    const wchar_t* message = L"";
    if (state.context.editorTarget == Workflow::EditorTarget::Chart)
    {
        if (Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::PolarStructure))
            message = Tr(L"Polar structure: angle, direction and inner radius remain chart-owned.",
                L"極座標結構：角度、方向與內半徑仍由圖表擁有。");
        else if (Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::HeatmapStructure))
            message = Tr(L"Heatmap rows and columns follow the connected matrix.",
                L"熱圖的列與欄會依照已連接的矩陣。");
        else message = Tr(L"Chart-specific settings are available for the selected chart type.",
            L"可依所選圖表類型調整適用的圖表設定。");
    }
    else if (state.context.editorTarget == Workflow::EditorTarget::Style)
        message = Workflow::HasProjectionControlGroup(groups,
            Workflow::ProjectionControlGroup::LineAppearance)
            ? Tr(L"Line and marker appearance follows the target chart.",
                L"折線與標記外觀會套用至作用對象。")
            : Tr(L"Appearance settings follow the target chart type.",
                L"外觀設定會依作用對象的圖表類型調整。");
    else if (state.context.editorTarget == Workflow::EditorTarget::Animation)
        message = Tr(L"Internal playback is preview-only. Formal time uses Host Start/End mapping.",
            L"內部播放只影響預覽；正式時間使用 Host 起點／終點映射。");
    else if (state.context.editorTarget == Workflow::EditorTarget::Analysis)
        message = state.model.controls == Workflow::ProjectionControlGroup::None
            ? Tr(L"No statistical overlay is applicable to this chart type.",
                L"目前圖表類型沒有適用的統計疊加。")
            : Tr(L"This modifier edits the upstream visual's canonical analytical state.",
                L"此修飾節點編輯上游視覺的唯一統計狀態。");
    SetWindowTextW(GetDlgItem(window, kContextDescriptionId), message);
}

void PopulateDatasetAdditionalColumns(HWND window,
    const WorkflowProjectionPageValues& values)
{
    HWND additional = GetDlgItem(window, kDatasetAdditionalValuesId);
    if (!additional) return;
    SendMessageW(additional, LB_RESETCONTENT, 0, 0);
    const auto choices = Workflow::BuildDatasetAdditionalValueChoices(
        values.datasetColumns, values.datasetChartMapping);
    for (std::size_t index = 0; index < choices.size(); ++index)
    {
        const auto& choice = choices[index];
        const std::wstring name = Wide(choice.displayName);
        const LRESULT item = SendMessageW(additional, LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(name.c_str()));
        if (item >= 0)
        {
            SendMessageW(additional, LB_SETITEMDATA, item,
                static_cast<LPARAM>(index));
            if (choice.selected) SendMessageW(additional, LB_SETSEL, TRUE, item);
        }
    }
}

void Populate(HWND window, PageState& state)
{
    KillTimer(window, kTransitionPlaybackTimerId);
    KillTimer(window, kAnimationPlaybackTimerId);
    KillTimer(window, kDatasetViewPlaybackTimerId);
    state.transitionPlayback.Stop();
    state.animationPlayback.Stop();
    state.values.datasetViewTransitionActive = false;
    state.queuedDatasetTabIdentity.reset();
    (void)state.previewDirty.Consume();
    state.model = Workflow::BuildWorkflowProjectionPageModel(state.context,
        *state.store, state.runtime->Graph());
    const auto previousMatrixStepId = state.values.matrixSelectedStepId;
    const auto previousCalculationOperationId =
        state.values.matrixCalculationSelectedOperationId;
    WorkflowProjectionPageValues values;
    if (state.model.CanMutate() && IsTargetSelectorPage(state))
    {
        auto& selection = g_targetSelections[state.model.requestedNodeId];
        selection.Reconcile(state.model.canonicalVisualTargets);
        values.candidateTargetCount = selection.Candidates().size();
        values.selectedTargetNodeIds = selection.Selected();
    }
    std::wstring status;
    const bool loaded = state.model.CanMutate() && state.callback &&
        state.callback(WorkflowProjectionPageEvent::Load, state.context,
            values, status, state.callbackContext);
    if (loaded && state.context.editorTarget ==
            Workflow::EditorTarget::Transition)
    {
        if (std::any_of(values.matrixTransformationSequence.steps.begin(),
                values.matrixTransformationSequence.steps.end(),
                [&](const auto& step) {
                    return step.id == previousMatrixStepId;
                }))
            values.matrixSelectedStepId = previousMatrixStepId;
        values.matrixCalculationSelectedOperationId =
            Mathematics::ReconcileMatrixCalculationSelection(
                values.matrixCalculationSequence,
                previousCalculationOperationId);
    }
    if (loaded && state.context.editorTarget == Workflow::EditorTarget::Chart &&
        state.context.activeNodeId)
    {
        values.datasetPresentationView.mode =
            values.datasetChartMapping.parallelPresentationMode;
        values.datasetPresentationView.activeSeriesIdentity =
            values.datasetChartMapping.activeSeriesIdentity;
        if (values.datasetPresentationView.mode ==
                DataModel::DatasetParallelPresentationMode::Tabbed &&
            values.datasetPresentationView.activeSeriesIdentity.empty() &&
            !values.datasetPresentationViews.empty())
            values.datasetPresentationView.activeSeriesIdentity =
                values.datasetPresentationViews.front().stableIdentity;
    }
    if (state.model.CanMutate() && !loaded)
        state.model.status = Workflow::ProjectionPageStatus::Missing;
    if (loaded && state.context.editorTarget == Workflow::EditorTarget::Function &&
        state.context.activeNodeId)
    {
        auto [analysis, inserted] = g_functionAnalysisStates.try_emplace(
            *state.context.activeNodeId);
        if (inserted)
        {
            analysis->second.pointX = (values.functionXMin +
                values.functionXMax) * 0.5;
            analysis->second.pointStart = values.functionXMin;
            analysis->second.pointEnd = values.functionXMax;
            analysis->second.integralA = values.functionXMin;
            analysis->second.integralB = values.functionXMax;
            analysis->second.integralUpperStart = values.functionXMin;
            analysis->second.integralUpperEnd = values.functionXMax;
        }
        values.functionAnalysis = analysis->second;
    }
    state.values = values;
    CreatePageControls(window, state);
    std::wstring title = PageTitle(state.context.editorTarget);
    title += L"  ·  " + state.nodeName;
    SetWindowTextW(GetDlgItem(window, kTitleId), title.c_str());
    SetWindowTextW(GetDlgItem(window, kSubtitleId), L"");
    SetWindowTextW(GetDlgItem(window, kContextId), L"");
    if (!state.model.CanMutate())
    {
        SetWindowTextW(GetDlgItem(window, kContextDescriptionId),
            ResolutionMessage(state.model.status));
        SetWindowTextW(GetDlgItem(window, kStatusId),
            Tr(L"Read-only until the visual context is resolved.",
                L"視覺內容解析完成前為唯讀狀態。"));
        Layout(window, state);
        return;
    }
    const Workflow::NodeId owner = state.model.canonicalVisualOwner.value_or(
        state.model.requestedNodeId);
    const Workflow::WorkflowNode* ownerNode = state.runtime->Graph().FindNode(owner);
    const auto nodeName = [&](const std::optional<Workflow::NodeId>& node,
        const wchar_t* fallback)
    {
        if (!node) return std::wstring(fallback);
        const Workflow::WorkflowNode* found = state.runtime->Graph().FindNode(*node);
        return found ? Wide(found->Name()) : std::wstring(fallback);
    };
    state.populating = true;
    switch (state.context.editorTarget)
    {
    case Workflow::EditorTarget::Data:
        SetWindowTextW(GetDlgItem(window, kValuesId + 100),
            values.datasetConnected
                ? Tr(L"Dataset table (read-only)", L"Dataset 表格（唯讀）")
                : Tr(L"Values (one per line)", L"數值（每行一筆）"));
        SetWindowTextW(GetDlgItem(window, kValuesId),
            values.datasetConnected ? values.datasetInspectionText.c_str() :
                ValuesText(values.dataValues).c_str());
        SendMessageW(GetDlgItem(window, kValuesId), EM_SETREADONLY,
            values.datasetConnected ? TRUE : FALSE, 0);
        SetWindowTextW(GetDlgItem(window, kXValuesId),
            ValuesText(values.explicitXValues).c_str());
        SendDlgItemMessageW(window, kXModeId, CB_SETCURSEL, values.xMode, 0);
        SendDlgItemMessageW(window, kValueModeId, CB_SETCURSEL,
            values.valueMode, 0);
        {
            std::wstring count = Tr(L"Count: ", L"資料筆數：");
            if (values.datasetConnected)
            {
                count = Tr(L"Dataset: ", L"Dataset：");
                count += std::to_wstring(values.datasetRowCount);
                count += Tr(L" rows, ", L" 列，");
                count += std::to_wstring(values.datasetColumns.size());
                count += Tr(L" columns", L" 欄");
            }
            else count += std::to_wstring(values.dataValues.size());
            SetWindowTextW(GetDlgItem(window, kCountId), count.c_str());
        }
        break;
    case Workflow::EditorTarget::Chart:
        SetWindowTextW(GetDlgItem(window, kTargetLabelId),
            nodeName(state.model.relatedDataNode,
                Tr(L"Connected data", L"已連接資料")).c_str());
        SetWindowTextW(GetDlgItem(window, kDatasetSourceId),
            values.datasetConnected
                ? Tr(L"Source: Workflow Dataset", L"來源：Workflow Dataset")
                : Tr(L"Source: Manual / Series", L"來源：手動／Series"));
        if (values.datasetConnected)
        {
            SendDlgItemMessageW(window, kDatasetAnalysisSourceId,
                CB_SETCURSEL,
                static_cast<int>(values.datasetChartMapping.source), 0);
            SendDlgItemMessageW(window, kDatasetMappingModeId, CB_SETCURSEL,
                values.datasetChartMapping.mode ==
                    DataModel::DatasetChartMappingMode::Explicit ? 1 : 0, 0);
            const auto populateColumn = [&](int controlId,
                const std::string& selected, bool optional)
            {
                HWND combo = GetDlgItem(window, controlId);
                SendMessageW(combo, CB_RESETCONTENT, 0, 0);
                if (optional) SendMessageW(combo, CB_ADDSTRING, 0,
                    reinterpret_cast<LPARAM>(Tr(L"Auto / provenance",
                        L"自動／來源分組")));
                int selection = optional ? 0 : -1;
                for (std::size_t index = 0;
                    index < values.datasetColumns.size(); ++index)
                {
                    const auto& column = values.datasetColumns[index];
                    const std::wstring name = Wide(column.displayName);
                    SendMessageW(combo, CB_ADDSTRING, 0,
                        reinterpret_cast<LPARAM>(name.c_str()));
                    if (column.id == selected)
                        selection = static_cast<int>(index) +
                            (optional ? 1 : 0);
                }
                SendMessageW(combo, CB_SETCURSEL, selection, 0);
            };
            populateColumn(kDatasetXColumnId,
                values.datasetChartMapping.xColumnId.empty()
                    ? values.datasetChartMapping.categoryColumnId
                    : values.datasetChartMapping.xColumnId, false);
            populateColumn(kDatasetYColumnId,
                values.datasetChartMapping.yColumnId, false);
            PopulateDatasetAdditionalColumns(window, values);
            populateColumn(kDatasetGroupColumnId,
                values.datasetChartMapping.groupColumnId, true);
            populateColumn(kDatasetSeriesColumnId,
                values.datasetChartMapping.seriesColumnId, true);
            SendDlgItemMessageW(window, kDatasetLegendModeId, CB_SETCURSEL,
                static_cast<int>(values.datasetChartMapping.legendMode), 0);
            std::wstring legendLabels;
            std::vector<std::string> selectedValues;
            if (!values.datasetChartMapping.yColumnId.empty())
                selectedValues.push_back(values.datasetChartMapping.yColumnId);
            selectedValues.insert(selectedValues.end(),
                values.datasetChartMapping.additionalValueColumnIds.begin(),
                values.datasetChartMapping.additionalValueColumnIds.end());
            for (const auto& columnId : selectedValues)
            {
                if (!legendLabels.empty()) legendLabels += L", ";
                const auto override = std::find_if(
                    values.datasetChartMapping.seriesLabelOverrides.begin(),
                    values.datasetChartMapping.seriesLabelOverrides.end(),
                    [&](const auto& item)
                    { return item.valueColumnId == columnId; });
                const std::string* label = override ==
                        values.datasetChartMapping.seriesLabelOverrides.end()
                    ? nullptr : &override->displayName;
                if (!label)
                    for (const auto& column : values.datasetColumns)
                        if (column.id == columnId)
                        { label = &column.displayName; break; }
                if (label) legendLabels.append(label->begin(), label->end());
            }
            SetWindowTextW(GetDlgItem(window, kDatasetLegendLabelsId),
                legendLabels.c_str());
            SendDlgItemMessageW(window, kDatasetPresentationModeId,
                CB_SETCURSEL, static_cast<int>(
                    values.datasetPresentationView.mode), 0);
            SendDlgItemMessageW(window, kDatasetTabTypeId, CB_SETCURSEL,
                static_cast<int>(values.datasetChartMapping.tabType), 0);
            populateColumn(kDatasetViewDimensionId,
                values.datasetChartMapping.dataViewDimensionColumnId, false);
            SendDlgItemMessageW(window, kDatasetViewOrderingId, CB_SETCURSEL,
                static_cast<int>(values.datasetChartMapping.dataViewOrdering), 0);
            SendDlgItemMessageW(window, kDatasetMissingKeyId, CB_SETCURSEL,
                static_cast<int>(values.datasetChartMapping.
                    dataViewMissingKeyPolicy), 0);
            SendDlgItemMessageW(window, kDatasetViewTransitionId, CB_SETCURSEL,
                static_cast<int>(values.datasetChartMapping.
                    dataViewTransitionEffect), 0);
            SetDlgItemInt(window, kDatasetViewDurationId,
                values.datasetChartMapping.dataViewTransitionDurationMilliseconds,
                FALSE);
            SendDlgItemMessageW(window, kDatasetViewEasingId, CB_SETCURSEL,
                values.datasetChartMapping.dataViewTransitionEasing, 0);
            HWND viewCombo = GetDlgItem(window, kDatasetPresentationViewId);
            SendMessageW(viewCombo, CB_RESETCONTENT, 0, 0);
            int viewSelection = -1;
            for (std::size_t index = 0;
                index < values.datasetPresentationViews.size(); ++index)
            {
                const auto& option = values.datasetPresentationViews[index];
                SendMessageW(viewCombo, CB_ADDSTRING, 0,
                    reinterpret_cast<LPARAM>(option.displayName.c_str()));
                const std::string& activeIdentity =
                    values.datasetChartMapping.tabType ==
                        DataModel::DatasetTabType::DataView
                    ? values.datasetChartMapping.activeDataViewIdentity
                    : values.datasetChartMapping.activeSeriesIdentity;
                if (option.stableIdentity == activeIdentity)
                    viewSelection = static_cast<int>(index);
            }
            if (viewSelection < 0 && !values.datasetPresentationViews.empty())
                viewSelection = 0;
            SendMessageW(viewCombo, CB_SETCURSEL, viewSelection, 0);
            SendDlgItemMessageW(window, kDatasetBarLayoutId, CB_SETCURSEL,
                static_cast<int>(values.datasetChartMapping.barLayoutMode), 0);
            SendDlgItemMessageW(window, kDatasetHistogramModeId, CB_SETCURSEL,
                static_cast<int>(values.datasetChartMapping.histogramMode), 0);
            SetDlgItemInt(window, kDatasetHistogramBinCountId,
                static_cast<UINT>(values.datasetChartMapping.histogramBinCount),
                FALSE);
            SetWindowTextW(GetDlgItem(window, kDatasetHistogramEdgesId),
                ValuesText(values.datasetChartMapping.histogramEdges).c_str());
            std::wstring datasetStatus = values.datasetPipelineStatus;
            if (!datasetStatus.empty() && !values.datasetMappingStatus.empty())
                datasetStatus += L"  |  ";
            datasetStatus += values.datasetMappingStatus;
            SetWindowTextW(GetDlgItem(window, kDatasetMappingStatusId),
                datasetStatus.c_str());
        }
        SendDlgItemMessageW(window, kChartTypeId, CB_SETCURSEL, values.chartType, 0);
        SetDlgItemInt(window, kWidthId, values.width, FALSE);
        SetDlgItemInt(window, kHeightId, values.height, FALSE);
        SendDlgItemMessageW(window, kBarBaselineModeId, CB_SETCURSEL,
            Workflow::ProjectionSelectionFromBaselineMode(
                static_cast<BarPresentation::BaselineMode>(values.barBaselineMode)), 0);
        SetNumber(GetDlgItem(window, kCustomBarBaselineId), values.customBarBaseline);
        SetNumber(GetDlgItem(window, kBarSpacingId), values.barSpacing);
        SendDlgItemMessageW(window, kPolarStyleId, CB_SETCURSEL, values.polarStyle, 0);
        SendDlgItemMessageW(window, kPolarDirectionId, CB_SETCURSEL, values.polarDirection, 0);
        SetNumber(GetDlgItem(window, kPolarStartAngleId), values.polarStartAngle);
        SetDlgItemInt(window, kPolarInnerRadiusId, values.polarInnerRadius, FALSE);
        SendDlgItemMessageW(window, kBoxOrientationId, CB_SETCURSEL, values.boxOrientation, 0);
        SendDlgItemMessageW(window, kBoxWhiskerModeId, CB_SETCURSEL, values.boxWhiskerMode, 0);
        SetNumber(GetDlgItem(window, kBoxWidthId), values.boxWidth);
        SetDlgItemInt(window, kHeatmapRowsId, values.heatmapRows, FALSE);
        SetDlgItemInt(window, kHeatmapColumnsId, values.heatmapColumns, FALSE);
        SetNumber(GetDlgItem(window, kHeatmapSpacingId), values.heatmapCellSpacing);
        SetNumber(GetDlgItem(window, kHeatmapDefaultId), values.heatmapDefaultValue);
        SendDlgItemMessageW(window, kDistributionFitModeId, CB_SETCURSEL,
            values.distributionFitMode, 0);
        SetNumber(GetDlgItem(window, kDistributionExtentId), values.distributionExtent);
        SendDlgItemMessageW(window, kKdeBandwidthModeId, CB_SETCURSEL,
            values.kdeBandwidthMode, 0);
        SetNumber(GetDlgItem(window, kKdeManualBandwidthId), values.kdeManualBandwidth);
        break;
    case Workflow::EditorTarget::Style:
        if (values.candidateTargetCount > 1)
        {
            const std::wstring targetText = std::to_wstring(values.targetCount) +
                L" / " + std::to_wstring(values.candidateTargetCount) +
                Tr(L" selected", L" 已選擇");
            SetWindowTextW(GetDlgItem(window, kTargetLabelId), targetText.c_str());
        }
        else SetWindowTextW(GetDlgItem(window, kTargetLabelId),
            ownerNode ? Wide(ownerNode->Name()).c_str() :
                Tr(L"Target chart", L"目標圖表"));
        SetWindowTextW(GetDlgItem(window, kPrimaryColorId),
            (values.styleMixedMask & WorkflowPropertyBit(WorkflowStyleProperty::PrimaryColor))
                ? Tr(L"Mixed", L"混合") : ColorText(values.primaryColor).c_str());
        SelectComboItemData(GetDlgItem(window, kSeriesColorModeId),
            static_cast<int>(values.colorMode));
        SelectComboItemData(GetDlgItem(window, kSeriesPaletteId),
            static_cast<int>(values.palette));
        SetWindowTextW(GetDlgItem(window, kBorderColorId),
            (values.styleMixedMask & WorkflowPropertyBit(WorkflowStyleProperty::BorderColor))
                ? Tr(L"Mixed", L"混合") : ColorText(values.borderColor).c_str());
        if (values.styleMixedMask & WorkflowPropertyBit(WorkflowStyleProperty::BorderWidth))
            SetWindowTextW(GetDlgItem(window, kBorderWidthId), Tr(L"Mixed", L"混合"));
        else SetNumber(GetDlgItem(window, kBorderWidthId), values.borderWidth);
        if (values.styleMixedMask & WorkflowPropertyBit(WorkflowStyleProperty::Opacity))
            SetWindowTextW(GetDlgItem(window, kOpacityId), Tr(L"Mixed", L"混合"));
        else SetNumber(GetDlgItem(window, kOpacityId), values.opacity);
        SendDlgItemMessageW(window, kLineStyleId, CB_SETCURSEL, values.lineStyle, 0);
        SendDlgItemMessageW(window, kMarkerShapeId, CB_SETCURSEL, values.markerShape, 0);
        SetDlgItemInt(window, kMarkerSizeId, values.markerSize, FALSE);
        SetWindowTextW(GetDlgItem(window, kAxisColorId), ColorText(values.axisColor).c_str());
        SetNumber(GetDlgItem(window, kAxisWidthId), values.axisWidth);
        SetNumber(GetDlgItem(window, kAxisOpacityId), values.axisOpacity);
        SetWindowTextW(GetDlgItem(window, kDistributionCurveColorId),
            ColorText(values.distributionCurveColor).c_str());
        SetNumber(GetDlgItem(window, kDistributionCurveWidthId), values.distributionCurveWidth);
        SetWindowTextW(GetDlgItem(window, kKdeCurveColorId),
            ColorText(values.kdeCurveColor).c_str());
        SetNumber(GetDlgItem(window, kKdeCurveWidthId), values.kdeCurveWidth);
        SetNumber(GetDlgItem(window, kKdeRegionOpacityId), values.kdeRegionOpacity);
        for (const int id : {kShowXAxisId, kShowYAxisId, kShowXTicksId,
            kShowYTicksId, kShowXLabelsId, kShowYLabelsId,
            kXAxisTitleEnabledId, kYAxisTitleEnabledId,
            kBackgroundImageEnabledId, kPolarBorderEnabledId,
            kHeatmapValueLabelsId, kHeatmapCategoryLabelsId,
            kHeatmapLegendId})
            InvalidateRect(GetDlgItem(window, id), nullptr, FALSE);
        SetNumber(GetDlgItem(window, kAxisTickLengthId), values.axisTickLength);
        SetNumber(GetDlgItem(window, kAxisLabelSizeId), values.axisLabelSize);
        SendDlgItemMessageW(window, kAxisLabelColorModeId, CB_SETCURSEL,
            values.axisLabelColorMode, 0);
        SetWindowTextW(GetDlgItem(window, kAxisLabelColorId), ColorText(values.axisLabelColor).c_str());
        SetWindowTextW(GetDlgItem(window, kXAxisTitleTextId), values.xAxisTitleText.c_str());
        SetWindowTextW(GetDlgItem(window, kYAxisTitleTextId), values.yAxisTitleText.c_str());
        SetNumber(GetDlgItem(window, kAxisTitleSizeId), values.axisTitleSize);
        SendDlgItemMessageW(window, kAxisTitleColorModeId, CB_SETCURSEL,
            values.axisTitleColorMode, 0);
        SetWindowTextW(GetDlgItem(window, kAxisTitleColorId), ColorText(values.axisTitleColor).c_str());
        SendDlgItemMessageW(window, kXAxisPositionId, CB_SETCURSEL,
            values.xAxisPosition, 0);
        SendDlgItemMessageW(window, kYAxisPositionId, CB_SETCURSEL,
            values.yAxisPosition, 0);
        SetNumber(GetDlgItem(window, kXAxisCustomValueId), values.xAxisCustomValue);
        SetNumber(GetDlgItem(window, kYAxisCustomValueId), values.yAxisCustomValue);
        SendDlgItemMessageW(window, kAxisTitlePositionId, CB_SETCURSEL,
            values.axisTitlePosition, 0);
        SetWindowTextW(GetDlgItem(window, kBackgroundImagePathId), values.backgroundImagePath.c_str());
        SendDlgItemMessageW(window, kBackgroundImageFitId, CB_SETCURSEL,
            values.backgroundImageFitMode, 0);
        SetNumber(GetDlgItem(window, kBackgroundImageOpacityId), values.backgroundImageOpacity);
        SetNumber(GetDlgItem(window, kBackgroundImageScaleId), values.backgroundImageScale);
        SendDlgItemMessageW(window, kBarColorModeId, CB_SETCURSEL, values.barColorMode, 0);
        for (const auto& color : {std::pair{kPositiveBarColorId, values.positiveBarColor},
            {kNegativeBarColorId, values.negativeBarColor},
            {kBoxFillColorId, values.boxFillColor},
            {kBoxBorderColorId, values.boxBorderColor},
            {kBoxMedianColorId, values.boxMedianColor},
            {kBoxWhiskerColorId, values.boxWhiskerColor},
            {kHeatmapLowColorId, values.heatmapLowColor},
            {kHeatmapHighColorId, values.heatmapHighColor},
            {kHeatmapValueLabelColorId, values.heatmapValueLabelColor}})
            SetWindowTextW(GetDlgItem(window, color.first), ColorText(color.second).c_str());
        SetNumber(GetDlgItem(window, kBoxFillOpacityId), values.boxFillOpacity);
        SetNumber(GetDlgItem(window, kBoxBorderWidthId), values.boxBorderWidth);
        SetNumber(GetDlgItem(window, kBoxMedianWidthId), values.boxMedianWidth);
        SetNumber(GetDlgItem(window, kBoxWhiskerWidthId), values.boxWhiskerWidth);
        SetNumber(GetDlgItem(window, kBoxWhiskerCapSizeId), values.boxWhiskerCapSize);
        SetNumber(GetDlgItem(window, kHeatmapValueLabelSizeId), values.heatmapValueLabelSize);
        if (values.candidateTargetCount > 1)
        {
            for (const int id : {kLineStyleId, kMarkerShapeId, kMarkerSizeId,
                kAxisColorId, kAxisWidthId, kAxisOpacityId, kShowXAxisId,
                kShowYAxisId, kShowXTicksId, kShowYTicksId, kShowXLabelsId,
                kShowYLabelsId, kAxisTickLengthId, kAxisLabelSizeId,
                kAxisLabelColorModeId, kAxisLabelColorId,
                kXAxisTitleEnabledId, kXAxisTitleTextId, kYAxisTitleEnabledId,
                kYAxisTitleTextId, kAxisTitleSizeId, kAxisTitleColorModeId,
                kAxisTitleColorId, kXAxisPositionId, kYAxisPositionId,
                kXAxisCustomValueId, kYAxisCustomValueId,
                kAxisTitlePositionId, kResetAxisLayoutId,
                kBackgroundImageEnabledId,
                kBackgroundImagePathId, kBackgroundImageBrowseId,
                kBackgroundImageFitId, kBackgroundImageOpacityId,
                kBackgroundImageScaleId, kBarColorModeId,
                kPositiveBarColorId, kNegativeBarColorId,
                kPolarBorderEnabledId, kBoxFillColorId, kBoxFillOpacityId,
                kBoxBorderColorId, kBoxBorderWidthId, kBoxMedianColorId,
                kBoxMedianWidthId, kBoxWhiskerColorId, kBoxWhiskerWidthId,
                kBoxWhiskerCapSizeId, kHeatmapLowColorId,
                kHeatmapHighColorId, kHeatmapValueLabelsId,
                kHeatmapValueLabelColorId, kHeatmapValueLabelSizeId,
                kHeatmapCategoryLabelsId, kHeatmapLegendId,
                kDistributionCurveColorId, kDistributionCurveWidthId,
                kKdeCurveColorId, kKdeCurveWidthId, kKdeRegionOpacityId})
                if (HWND control = GetDlgItem(window, id)) EnableWindow(control, FALSE);
        }
        break;
    case Workflow::EditorTarget::Analysis:
        SetWindowTextW(GetDlgItem(window, kTargetLabelId),
            ownerNode ? Wide(ownerNode->Name()).c_str() :
                Tr(L"Target chart", L"目標圖表"));
        InvalidateRect(GetDlgItem(window, kMeanLineEnabledId), nullptr, FALSE);
        InvalidateRect(GetDlgItem(window, kAboveBelowMeanEnabledId), nullptr, FALSE);
        InvalidateRect(GetDlgItem(window, kMeanAreaEnabledId), nullptr, FALSE);
        SetNumber(GetDlgItem(window, kMeanAreaOpacityId), values.meanAreaOpacity);
        InvalidateRect(GetDlgItem(window, kSdBandEnabledId), nullptr, FALSE);
        SetNumber(GetDlgItem(window, kSdMultiplierId), values.sdMultiplier);
        InvalidateRect(GetDlgItem(window, kRegressionEnabledId), nullptr, FALSE);
        InvalidateRect(GetDlgItem(window, kResidualLinesEnabledId), nullptr, FALSE);
        SendDlgItemMessageW(window, kOutlierModeId, CB_SETCURSEL,
            values.outlierDetectionMode, 0);
        SetNumber(GetDlgItem(window, kOutlierIqrId), values.outlierIqrThreshold);
        SetNumber(GetDlgItem(window, kOutlierZId), values.outlierZThreshold);
        SetNumber(GetDlgItem(window, kOutlierSizeId), values.outlierSize);
        InvalidateRect(GetDlgItem(window, kCurveEnabledId), nullptr, FALSE);
        SendDlgItemMessageW(window, kCurveModelId, CB_SETCURSEL,
            values.curveModel, 0);
        SendDlgItemMessageW(window, kCurveFitModeId, CB_SETCURSEL,
            values.curveFitMode, 0);
        SendDlgItemMessageW(window, kCurveDegreeId, CB_SETCURSEL,
            values.polynomialDegree - 2, 0);
        SetDlgItemInt(window, kCurveWindowId,
            static_cast<UINT>(values.movingAverageWindow), FALSE);
        for (int index = 0; index < 6; ++index)
            SetNumber(GetDlgItem(window, kCurveCoefficientBaseId + index),
                values.manualCurveCoefficients[index], 12);
        SetWindowTextW(GetDlgItem(window, kCurveColorId),
            ColorText(values.curveColor).c_str());
        SetNumber(GetDlgItem(window, kCurveWidthId), values.curveWidth);
        SetNumber(GetDlgItem(window, kCurveOpacityId), values.curveOpacity);
        break;
    case Workflow::EditorTarget::Animation:
        if (values.candidateTargetCount > 1)
        {
            const std::wstring targetText = std::to_wstring(values.targetCount) +
                L" / " + std::to_wstring(values.candidateTargetCount) +
                Tr(L" selected", L" 已選擇");
            SetWindowTextW(GetDlgItem(window, kTargetLabelId), targetText.c_str());
        }
        else SetWindowTextW(GetDlgItem(window, kTargetLabelId),
            ownerNode ? Wide(ownerNode->Name()).c_str() :
                Tr(L"Target chart", L"目標圖表"));
        if (values.animationMixedMask & WorkflowPropertyBit(WorkflowAnimationProperty::Mode))
            SendDlgItemMessageW(window, kAnimationModeId, CB_SETCURSEL, -1, 0);
        else SelectComboItemData(GetDlgItem(window, kAnimationModeId), values.animationMode);
        SendDlgItemMessageW(window, kAnimationEasingId, CB_SETCURSEL,
            (values.animationMixedMask & WorkflowPropertyBit(WorkflowAnimationProperty::Easing))
                ? -1 : values.animationEasing, 0);
        if (GetDlgItem(window, kRevealModeId))
            SendDlgItemMessageW(window, kRevealModeId, CB_SETCURSEL,
                (values.animationMixedMask & WorkflowPropertyBit(
                    WorkflowAnimationProperty::RevealMode))
                    ? -1 : values.animationRevealMode, 0);
        if (GetDlgItem(window, kGrowModeId))
            SendDlgItemMessageW(window, kGrowModeId, CB_SETCURSEL,
                (values.animationMixedMask & WorkflowPropertyBit(
                    WorkflowAnimationProperty::GrowMode))
                    ? -1 : values.animationGrowMode, 0);
        if (values.animationMixedMask & WorkflowPropertyBit(WorkflowAnimationProperty::StartValue))
            SetWindowTextW(GetDlgItem(window, kStartValueId), Tr(L"Mixed", L"混合"));
        else SetNumber(GetDlgItem(window, kStartValueId), values.animationStartValue);
        if (values.animationMixedMask & WorkflowPropertyBit(WorkflowAnimationProperty::EndValue))
            SetWindowTextW(GetDlgItem(window, kEndValueId), Tr(L"Mixed", L"混合"));
        else SetNumber(GetDlgItem(window, kEndValueId), values.animationEndValue);
        SetDlgItemInt(window, kPreviewProgressId, values.previewProgress, FALSE);
        SendDlgItemMessageW(window, kPreviewSliderId, TBM_SETPOS, TRUE,
            values.previewProgress);
        SendDlgItemMessageW(window, kAnimationTimeSourceId, CB_SETCURSEL,
            values.animationTemporalSource == Workflow::TemporalSource::AviUtlHost
                ? 1 : 0, 0);
        SetNumber(GetDlgItem(window, kAnimationDurationId),
            values.animationPreviewDuration, 3);
        SetNumber(GetDlgItem(window, kAnimationHostStartId),
            values.animationHostStart, 6);
        SetNumber(GetDlgItem(window, kAnimationHostEndId),
            values.animationHostEnd, 6);
        state.animationPlayback.SetProgress(
            values.previewTemporalContext.normalizedProgress);
        state.animationPlayback.SetDurationSeconds(
            values.animationPreviewDuration);
        state.animationPlayback.Stop();
        state.animationPlayback.ClearDirty();
        state.values.previewTemporalContext =
            state.animationPlayback.EvaluationContext();
        InvalidateRect(GetDlgItem(window, kAnimationEnabledId), nullptr, FALSE);
        if (values.animationMixedMask & WorkflowPropertyBit(WorkflowAnimationProperty::Enabled))
            SetWindowTextW(GetDlgItem(window, kAnimationEnabledId),
                Tr(L"Animation Enabled — Mixed", L"啟用動畫 — 混合"));
        if (HWND curve = GetDlgItem(window, kWorkflowCurveEditorId))
            EnableWindow(curve, (values.animationMixedMask &
                WorkflowPropertyBit(WorkflowAnimationProperty::Curve)) == 0);
        break;
    case Workflow::EditorTarget::Function:
        SynchronizeNaturalFunctionEditorSurface(state.functionSurface,
            values.functionDocument);
        SetNumber(GetDlgItem(window, kFunctionXMinId), values.functionXMin, 12);
        SetNumber(GetDlgItem(window, kFunctionXMaxId), values.functionXMax, 12);
        SendDlgItemMessageW(window, kFunctionViewportModeId, CB_SETCURSEL,
            values.functionViewportMode, 0);
        SetNumber(GetDlgItem(window, kFunctionYMinId), values.functionViewportYMin, 12);
        SetNumber(GetDlgItem(window, kFunctionYMaxId), values.functionViewportYMax, 12);
        SetWindowTextW(GetDlgItem(window, kFunctionColorId),
            ColorText(values.functionColor).c_str());
        SetNumber(GetDlgItem(window, kFunctionWidthId), values.functionWidth);
        SetNumber(GetDlgItem(window, kFunctionOpacityId), values.functionOpacity);
        InvalidateRect(GetDlgItem(window, kFunctionAsymptotesId), nullptr, FALSE);
        SetNumber(GetDlgItem(window, kFunctionAnalysisXId),
            values.functionAnalysis.pointX, 12);
        SendDlgItemMessageW(window, kFunctionPointSourceId, CB_SETCURSEL,
            values.functionAnalysis.pointSource ==
                AnalysisParameterSource::Manual ? 0 : 1, 0);
        SetNumber(GetDlgItem(window, kFunctionPointStartId),
            values.functionAnalysis.pointStart, 12);
        SetNumber(GetDlgItem(window, kFunctionPointEndId),
            values.functionAnalysis.pointEnd, 12);
        SetNumber(GetDlgItem(window, kFunctionMotionProgressId),
            values.functionAnalysis.animationProgress * 100.0, 6);
        SendDlgItemMessageW(window, kFunctionMotionSliderId, TBM_SETPOS, TRUE,
            static_cast<LPARAM>(std::lround(
                values.functionAnalysis.animationProgress * 100.0)));
        SendDlgItemMessageW(window, kFunctionMotionEasingId, CB_SETCURSEL,
            values.functionAnalysis.animationEasing, 0);
        InvalidateRect(GetDlgItem(window, kFunctionIntegralMotionId), nullptr,
            FALSE);
        SetNumber(GetDlgItem(window, kFunctionIntegralUpperStartId),
            values.functionAnalysis.integralUpperStart, 12);
        SetNumber(GetDlgItem(window, kFunctionIntegralUpperEndId),
            values.functionAnalysis.integralUpperEnd, 12);
        SetNumber(GetDlgItem(window, kFunctionIntegralAId),
            values.functionAnalysis.integralA, 12);
        SetNumber(GetDlgItem(window, kFunctionIntegralBId),
            values.functionAnalysis.integralB, 12);
        SendDlgItemMessageW(window, kIntegralDecompositionModeId,
            CB_SETCURSEL, static_cast<int>(values.functionAnalysis.
                integralDecompositionMode), 0);
        SetWindowTextW(GetDlgItem(window, kIntegralManualSplitsId),
            ValuesText(values.functionAnalysis.integralManualSplitPoints).c_str());
        InvalidateRect(GetDlgItem(window, kIntegralParameterTrackId), nullptr,
            FALSE);
        for (const int id : {kFunctionPointEnabledId,
            kFunctionTangentEnabledId, kFunctionFirstEnabledId,
            kFunctionSecondEnabledId, kFunctionIntegralEnabledId})
            InvalidateRect(GetDlgItem(window, id), nullptr, FALSE);
        break;
    case Workflow::EditorTarget::RelationSampling:
        SetNumber(GetDlgItem(window, kRelationSamplingStartId),
            values.relationSampling.start, 12);
        SetNumber(GetDlgItem(window, kRelationSamplingEndId),
            values.relationSampling.end, 12);
        SendDlgItemMessageW(window, kRelationSamplingModeId, CB_SETCURSEL,
            static_cast<int>(values.relationSampling.mode), 0);
        if (values.relationSampling.mode ==
            Mathematics::RelationSamplingMode::StepSize)
            SetNumber(GetDlgItem(window, kRelationSamplingMagnitudeId),
                values.relationSampling.stepSize, 12);
        else
            SetDlgItemInt(window, kRelationSamplingMagnitudeId,
                static_cast<UINT>(values.relationSampling.sampleCount), FALSE);
        SendDlgItemMessageW(window, kRelationSamplingEndpointId, CB_SETCURSEL,
            static_cast<int>(values.relationSampling.endpointPolicy), 0);
        SetWindowTextW(GetDlgItem(window, kRelationSamplingPreviewId),
            values.relationSamplingPreview.c_str());
        {
            std::wstring summary = Tr(L"Rows: ", L"列數：") +
                std::to_wstring(values.relationSamplingRowCount);
            if (values.relationSamplingPreviewTruncated)
                summary += Tr(L" (preview truncated)", L" (預覽已截短)");
            SetWindowTextW(GetDlgItem(window, kRelationSamplingSummaryId),
                summary.c_str());
        }
        break;
    case Workflow::EditorTarget::Transition:
        PopulateTransitionModeCombo(GetDlgItem(window, kTransitionModeId),
            values);
        SelectComboItemData(GetDlgItem(window, kMathAnimationModeId),
            values.mathematicalAnimationMode);
        SendDlgItemMessageW(window, kMathConstructionStyleId, CB_SETCURSEL,
            values.mathematicalConstructionStyle, 0);
        SetNumber(GetDlgItem(window, kMathFormulaStepDelayId),
            values.mathematicalFormulaStepDelay, 6);
        SendDlgItemMessageW(window, kMathMatrixCellOrderId, CB_SETCURSEL,
            values.mathematicalMatrixCellOrder, 0);
        SetNumber(GetDlgItem(window, kMathMatrixCellStepDelayId),
            values.mathematicalMatrixCellStepDelay, 6);
        SetNumber(GetDlgItem(window, kMathFrameElementOffsetId),
            values.mathematicalFrameElementOffset, 6);
        SelectComboItemData(GetDlgItem(window,kMatrixTransformSourceId), values.matrixTransformationSource);
        SelectComboItemData(GetDlgItem(window,kMatrixObjectTypeId),values.matrixObjectType);
        SelectComboItemData(GetDlgItem(window,kMatrixVectorOperationId),
            values.matrixVectorOperationMode);
        SetWindowTextW(GetDlgItem(window,kMatrixVectorXId+100),
            values.matrixVectorOperationMode==1 ? L"Vector A X" : L"Vector X");
        SetWindowTextW(GetDlgItem(window,kMatrixVectorYId+100),
            values.matrixVectorOperationMode==1 ? L"Vector A Y" : L"Vector Y");
        SetNumber(GetDlgItem(window,kMatrixPointXId),values.matrixPointX,6);
        SetNumber(GetDlgItem(window,kMatrixPointYId),values.matrixPointY,6);
        SetNumber(GetDlgItem(window,kMatrixVectorXId),values.matrixVectorX,6);
        SetNumber(GetDlgItem(window,kMatrixVectorYId),values.matrixVectorY,6);
        SetNumber(GetDlgItem(window,kMatrixVectorTargetXId),
            values.matrixVectorTargetX,6);
        SetNumber(GetDlgItem(window,kMatrixVectorTargetYId),
            values.matrixVectorTargetY,6);
        SetWindowTextW(GetDlgItem(window,kMatrixFunctionExpressionId),
            values.matrixFunctionExpression.c_str());
        SetNumber(GetDlgItem(window,kMatrixFunctionXMinId),values.matrixFunctionXMin,6);
        SetNumber(GetDlgItem(window,kMatrixFunctionXMaxId),values.matrixFunctionXMax,6);
        SetWindowTextW(GetDlgItem(window,kMatrixImagePathId),
            values.matrixImagePath.c_str());
        SetNumber(GetDlgItem(window,kMatrixImageCenterXId),values.matrixImageCenterX,6);
        SetNumber(GetDlgItem(window,kMatrixImageCenterYId),values.matrixImageCenterY,6);
        SetNumber(GetDlgItem(window,kMatrixImageWidthId),values.matrixImageWidth,6);
        SetNumber(GetDlgItem(window,kMatrixImageHeightId),values.matrixImageHeight,6);
        SetNumber(GetDlgItem(window,kMatrixImageOpacityId),values.matrixImageOpacity,2);
        if (values.mathematicalAnimationMode == static_cast<int>(
                Mathematics::MathematicalAnimationMode::MatrixCalculationSequence))
            if (const auto* operation = SelectedCalculationOperation(values))
                LoadCalculationOperationFields(values, *operation);
        SetWindowTextW(GetDlgItem(window,kMatrixAId),values.matrixExpressionA.c_str());
        SetWindowTextW(GetDlgItem(window,kMatrixBId),values.matrixExpressionB.c_str());
        SetWindowTextW(GetDlgItem(window,kMatrixCId),values.matrixExpressionC.c_str());
        SetWindowTextW(GetDlgItem(window,kMatrixDId),values.matrixExpressionD.c_str());
        SetNumber(GetDlgItem(window,kMatrixRotationId),values.matrixRotationDegrees,6);
        SetNumber(GetDlgItem(window,kMatrixScaleXId),values.matrixScaleX,6);
        SetNumber(GetDlgItem(window,kMatrixScaleYId),values.matrixScaleY,6);
        SelectComboItemData(GetDlgItem(window,kMatrixShearAxisId),values.matrixShearAxis);
        SetNumber(GetDlgItem(window,kMatrixShearFactorId),values.matrixShearFactor,6);
        SelectComboItemData(GetDlgItem(window,kMatrixReflectionAxisId),values.matrixReflectionAxis);
        SelectComboItemData(GetDlgItem(window,kMatrixShapeId),values.matrixShape);
        SetNumber(GetDlgItem(window,kMatrixGridExtentId),values.matrixGridExtent,0);
        SetWindowTextW(GetDlgItem(window,kMatrixCurrentReadoutId),values.matrixCurrentReadout.c_str());
        PopulateMatrixSequenceList(GetDlgItem(window,kMatrixSequenceListId),values);
        if (const auto* step=SelectedMatrixSequenceStep(values))
        {
            SendDlgItemMessageW(window,kMatrixSequenceEnabledId,BM_SETCHECK,
                step->enabled?BST_CHECKED:BST_UNCHECKED,0);
            SetNumber(GetDlgItem(window,kMatrixSequenceDurationId),
                step->durationSeconds,6);
            SelectComboItemData(GetDlgItem(window,kMatrixSequenceEasingId),
                step->easing);
        }
        SetWindowTextW(GetDlgItem(window,kMatrixSequenceSummaryId),
            values.matrixSequenceSummary.c_str());
        PopulateCalculationSequenceList(GetDlgItem(window,
            kCalculationSequenceListId), values);
        if (const auto* operation = SelectedCalculationOperation(values))
        {
            SelectComboItemData(GetDlgItem(window,kCalculationOperationTypeId),
                static_cast<int>(operation->type));
            SendDlgItemMessageW(window,kCalculationSequenceEnabledId,
                BM_SETCHECK,operation->enabled?BST_CHECKED:BST_UNCHECKED,0);
            SelectComboItemData(GetDlgItem(window,kCalculationVectorSourceId),
                static_cast<int>(Mathematics::IsMatrixResultCalculationOperation(
                    operation->type)
                        ? operation->matrixMatrix.matrixBSource
                        : operation->matrixVector.vectorSource));
            SelectComboItemData(GetDlgItem(window,kCalculationMatrixASourceId),
                static_cast<int>(operation->matrixASource));
            SelectComboItemData(GetDlgItem(window,kCalculationScalarSourceId),
                static_cast<int>(operation->scalarSource));
            SetNumber(GetDlgItem(window,kCalculationScalarValueId),
                operation->manualScalar,8);
            SetNumber(GetDlgItem(window,kCalculationPowerExponentId),
                static_cast<double>(operation->matrixPowerExponent),0);
            SelectComboItemData(GetDlgItem(window,kCalculationMatrixARowsId),
                static_cast<int>(operation->matrixMatrix.matrixA.Rows()));
            SelectComboItemData(GetDlgItem(window,kCalculationMatrixAColumnsId),
                static_cast<int>(operation->matrixMatrix.matrixA.Columns()));
            SelectComboItemData(GetDlgItem(window,kCalculationMatrixBRowsId),
                static_cast<int>(operation->matrixMatrix.manualMatrixB.Rows()));
            SelectComboItemData(GetDlgItem(window,kCalculationMatrixBColumnsId),
                static_cast<int>(operation->matrixMatrix.manualMatrixB.Columns()));
            SetCalculationMatrixGrid(window,kCalculationMatrixACellBaseId,
                operation->matrixMatrix.matrixA);
            SetCalculationMatrixGrid(window,kCalculationMatrixBCellBaseId,
                operation->matrixMatrix.manualMatrixB);
            SetNumber(GetDlgItem(window,kCalculationDurationId),
                operation->durationSeconds,6);
            SelectComboItemData(GetDlgItem(window,kCalculationEasingId),
                static_cast<int>(operation->easing));
        }
        SetWindowTextW(GetDlgItem(window,kCalculationSummaryId),
            values.matrixCalculationSummary.c_str());
        SetWindowTextW(GetDlgItem(window, kTransitionSourceSummaryId),
            EndpointSummary(values.transitionSourceName,
                values.transitionSourceDetail,
                values.transitionPlan ? &values.transitionPlan->source : nullptr).c_str());
        SetWindowTextW(GetDlgItem(window, kTransitionTargetSummaryId),
            EndpointSummary(values.transitionTargetName,
                values.transitionTargetDetail,
                values.transitionPlan ? &values.transitionPlan->target : nullptr).c_str());
        SetWindowTextW(GetDlgItem(window, kTransitionMappingSummaryId),
            MappingSummary(values).c_str());
        SetWindowTextW(GetDlgItem(window, kTransitionMappingDetailId),
            MappingDetail(values).c_str());
        PopulateStrategyCombo(GetDlgItem(window, kTransitionStrategyId), values);
        SetWindowTextW(GetDlgItem(window, kTransitionResolvedStrategyId),
            values.transitionResolvedStrategy
                ? TransitionStrategyText(Workflow::SelectionForStrategy(
                    *values.transitionResolvedStrategy))
                : Tr(L"Unavailable", L"無法使用"));
        SendDlgItemMessageW(window, kTransitionEasingId, CB_SETCURSEL,
            values.transitionEasing, 0);
        SelectComboItemData(GetDlgItem(window, kTransitionMotionProfileId),
            values.transitionMotionProfile);
        SetNumber(GetDlgItem(window, kTransitionMotionStaggerId),
            values.transitionMotionStagger, 6);
        SetNumber(GetDlgItem(window, kTransitionPointStartId),
            values.transitionPointStart, 12);
        SetNumber(GetDlgItem(window, kTransitionPointEndId),
            values.transitionPointEnd, 12);
        SetNumber(GetDlgItem(window, kTransitionIntegralStartId),
            values.transitionIntegralUpperStart, 12);
        SetNumber(GetDlgItem(window, kTransitionIntegralEndId),
            values.transitionIntegralUpperEnd, 12);
        SetNumber(GetDlgItem(window, kTransitionProgressId),
            values.transitionProgress, 3);
        SendDlgItemMessageW(window, kTransitionProgressSliderId, TBM_SETPOS,
            TRUE, static_cast<LPARAM>(std::lround(values.transitionProgress)));
        SetWindowTextW(GetDlgItem(window, kTransitionTemporalSourceId),
            Tr(L"Temporal Source: Internal Preview (Formal: AviUtl2 Host)",
                L"時間來源：內部預覽（正式輸出：AviUtl2 Host）"));
        {
            std::wostringstream hostRange;
            hostRange << Tr(L"Host Range: ", L"Host 範圍：")
                << values.animationHostStart << L" → "
                << values.animationHostEnd;
            SetWindowTextW(GetDlgItem(window, kTransitionHostRangeId),
                hostRange.str().c_str());
            std::wostringstream hostProgress;
            hostProgress << Tr(L"Host normalized t: ", L"Host 正規化 t：");
            const auto normalized = values.hostProgressAvailable
                ? Workflow::TemporalEvaluationContext::FromHostRange(
                    values.observedHostProgress, values.animationHostStart,
                    values.animationHostEnd)
                : std::optional<Workflow::TemporalEvaluationContext>{};
            if (normalized) hostProgress << normalized->normalizedProgress;
            else hostProgress << Tr(L"Unavailable", L"無法取得");
            SetWindowTextW(GetDlgItem(window, kTransitionHostProgressId),
                hostProgress.str().c_str());
        }
        SetNumber(GetDlgItem(window, kTransitionDurationId),
            values.transitionPreviewDuration, 6);
        SelectComboItemData(GetDlgItem(window, kTransitionAppearanceId),
            values.transitionAppearanceMode);
        SetNumber(GetDlgItem(window, kTransitionFluidityId),
            values.transitionFluidity, 6);
        SendDlgItemMessageW(window, kTransitionFluiditySliderId, TBM_SETPOS,
            TRUE, static_cast<LPARAM>(std::lround(values.transitionFluidity)));
        SelectComboItemData(GetDlgItem(window, kTransitionQualityId),
            values.transitionLiquidQuality);
        SetNumber(GetDlgItem(window, kTransitionEventProgressId),
            values.transitionSplitMergeEvent, 6);
        state.transitionPlayback.Stop();
        state.transitionPlayback.SetProgress(
            NormalizedProgress::FromPercent(values.transitionProgress).value);
        state.transitionPlayback.SetDurationSeconds(
            values.transitionPreviewDuration);
        state.transitionPlayback.ClearDirty();
        break;
    default: break;
    }
    state.populating = false;
    UpdateContextualControls(window, state);
    ApplyCollapsedSectionVisibility(state);
    UpdateContextDescription(window, state);
    SetWindowTextW(GetDlgItem(window, kStatusId), status.empty()
        ? Tr(L"Ready", L"就緒") : status.c_str());
    Layout(window, state);
    if (state.context.editorTarget == Workflow::EditorTarget::Function)
        UpdateFunctionAnalysis(window, state);
    InvalidateRect(GetDlgItem(window, kPreviewSurfaceId), nullptr, FALSE);
    InvalidateRect(GetDlgItem(window, kWorkflowCurveEditorId), nullptr, FALSE);
}

bool ReadValues(HWND window, PageState& state,
    WorkflowProjectionPageValues& values, std::wstring& error)
{
    switch (state.context.editorTarget)
    {
    case Workflow::EditorTarget::Data:
        if (values.datasetConnected)
            return true; // Typed Dataset inspection is read-only in this gate.
        if (!ParseValues(GetDlgItem(window, kValuesId), values.dataValues))
        {
            error = Tr(L"Enter at least one finite numeric value.",
                L"請輸入至少一筆有限數值。");
            return false;
        }
        values.xMode = static_cast<int>(SendDlgItemMessageW(window,
            kXModeId, CB_GETCURSEL, 0, 0));
        values.valueMode = static_cast<int>(SendDlgItemMessageW(window,
            kValueModeId, CB_GETCURSEL, 0, 0));
        if (values.xMode < 0 || values.xMode > 1 ||
            values.valueMode < 0 || values.valueMode > 3)
        {
            error = Tr(L"Data mapping or transformation is invalid.",
                L"資料對應或轉換模式無效。");
            return false;
        }
        if (values.xMode == 1 &&
            (!ParseValues(GetDlgItem(window, kXValuesId),
                values.explicitXValues) ||
             values.explicitXValues.size() != values.dataValues.size()))
        {
            error = Tr(L"Explicit X must contain one finite value per Y value.",
                L"明確 X 必須為每個 Y 值提供一筆有限數值。");
            return false;
        }
        return true;
    case Workflow::EditorTarget::Chart:
        if (values.datasetConnected)
        {
            const int source = static_cast<int>(SendDlgItemMessageW(window,
                kDatasetAnalysisSourceId, CB_GETCURSEL, 0, 0));
            if (source < 0 || source > 3)
                return error = L"Chart data source is invalid.", false;
            values.datasetChartMapping.source = static_cast<
                DataModel::DatasetChartSource>(source);
            if (state.model.relatedDataNode)
            {
                const auto* resource = state.store->FindDataForNode(
                    *state.model.relatedDataNode);
                if (!resource || !resource->dataset)
                    return error = L"The Dataset resource is unavailable.", false;
                const auto resolved = DataModel::ResolveAnalysisData(
                    *resource->dataset, resource->filter, resource->grouping,
                    resource->operations, values.datasetChartMapping.source);
                if (!resolved.IsReady())
                    return error = Wide(resolved.diagnostic), false;
                values.datasetColumns = resolved.dataset.columns;
            }
            const int mappingMode = static_cast<int>(SendDlgItemMessageW(
                window, kDatasetMappingModeId, CB_GETCURSEL, 0, 0));
            values.datasetChartMapping.mode = mappingMode == 1
                ? DataModel::DatasetChartMappingMode::Explicit
                : DataModel::DatasetChartMappingMode::Auto;
            if (values.datasetChartMapping.mode ==
                DataModel::DatasetChartMappingMode::Explicit)
            {
                const int x = static_cast<int>(SendDlgItemMessageW(window,
                    kDatasetXColumnId, CB_GETCURSEL, 0, 0));
                const int y = static_cast<int>(SendDlgItemMessageW(window,
                    kDatasetYColumnId, CB_GETCURSEL, 0, 0));
                const int group = static_cast<int>(SendDlgItemMessageW(window,
                    kDatasetGroupColumnId, CB_GETCURSEL, 0, 0));
                const int series = static_cast<int>(SendDlgItemMessageW(window,
                    kDatasetSeriesColumnId, CB_GETCURSEL, 0, 0));
                if (x < 0 || y < 0 ||
                    static_cast<std::size_t>(x) >= values.datasetColumns.size() ||
                    static_cast<std::size_t>(y) >= values.datasetColumns.size())
                    return error = Tr(L"Dataset column mapping is invalid.",
                        L"Dataset 欄位映射無效。"), false;
                const auto& xColumn =
                    values.datasetColumns[static_cast<std::size_t>(x)];
                if (xColumn.valueType == DataModel::DatasetValueType::Numeric)
                {
                    values.datasetChartMapping.xColumnId = xColumn.id;
                    values.datasetChartMapping.categoryColumnId.clear();
                }
                else if (xColumn.valueType ==
                        DataModel::DatasetValueType::Categorical ||
                    xColumn.valueType == DataModel::DatasetValueType::Ordinal)
                {
                    values.datasetChartMapping.xColumnId.clear();
                    values.datasetChartMapping.categoryColumnId = xColumn.id;
                }
                else return error = L"X must be numeric, categorical, or ordinal.", false;
                values.datasetChartMapping.yColumnId =
                    values.datasetColumns[static_cast<std::size_t>(y)].id;
                values.datasetChartMapping.groupColumnId = group > 0 &&
                    static_cast<std::size_t>(group - 1) < values.datasetColumns.size()
                    ? values.datasetColumns[static_cast<std::size_t>(group - 1)].id
                    : std::string{};
                values.datasetChartMapping.seriesColumnId = series > 0 &&
                    static_cast<std::size_t>(series - 1) < values.datasetColumns.size()
                    ? values.datasetColumns[static_cast<std::size_t>(series - 1)].id
                    : std::string{};
                std::vector<std::size_t> selectedChoices;
                HWND additional = GetDlgItem(window,
                    kDatasetAdditionalValuesId);
                const auto choices = Workflow::BuildDatasetAdditionalValueChoices(
                    values.datasetColumns, values.datasetChartMapping);
                const LRESULT count = SendMessageW(additional, LB_GETCOUNT,
                    0, 0);
                for (LRESULT item = 0; item < count; ++item)
                {
                    if (SendMessageW(additional, LB_GETSEL,
                            static_cast<WPARAM>(item), 0) <= 0)
                        continue;
                    const LRESULT choice = SendMessageW(additional,
                        LB_GETITEMDATA, static_cast<WPARAM>(item), 0);
                    if (choice >= 0)
                        selectedChoices.push_back(static_cast<std::size_t>(choice));
                }
                values.datasetChartMapping.additionalValueColumnIds =
                    Workflow::ResolveDatasetAdditionalValueSelection(
                        choices, selectedChoices);
            }
            const int legendMode = static_cast<int>(SendDlgItemMessageW(
                window, kDatasetLegendModeId, CB_GETCURSEL, 0, 0));
            if (legendMode < 0 || legendMode > 2)
                return error = Tr(L"Legend policy is invalid.",
                    L"圖例顯示方式無效。"), false;
            values.datasetChartMapping.legendMode =
                static_cast<DataModel::DatasetSemanticPresentationMode>(
                    legendMode);
            values.datasetChartMapping.seriesLabelOverrides.clear();
            if (values.datasetChartMapping.legendMode ==
                DataModel::DatasetSemanticPresentationMode::Custom)
            {
                if (values.datasetChartMapping.mode !=
                    DataModel::DatasetChartMappingMode::Explicit)
                    return error = Tr(
                        L"Custom legend names require Explicit mapping.",
                        L"自訂圖例名稱需要明確對應模式。"), false;
                std::vector<std::string> selectedValues;
                if (!values.datasetChartMapping.yColumnId.empty())
                    selectedValues.push_back(values.datasetChartMapping.yColumnId);
                selectedValues.insert(selectedValues.end(),
                    values.datasetChartMapping.additionalValueColumnIds.begin(),
                    values.datasetChartMapping.additionalValueColumnIds.end());
                const std::wstring labels = ControlText(
                    GetDlgItem(window, kDatasetLegendLabelsId));
                std::vector<std::wstring> parsedLabels;
                std::size_t begin = 0;
                while (begin <= labels.size())
                {
                    const auto comma = labels.find(L',', begin);
                    const auto end = comma == std::wstring::npos
                        ? labels.size() : comma;
                    auto token = labels.substr(begin, end - begin);
                    const auto first = token.find_first_not_of(L" \t");
                    const auto last = token.find_last_not_of(L" \t");
                    if (first == std::wstring::npos)
                        return error = Tr(L"Custom legend names cannot be empty.",
                            L"自訂圖例名稱不得為空。"), false;
                    parsedLabels.push_back(token.substr(first, last - first + 1));
                    if (comma == std::wstring::npos) break;
                    begin = comma + 1;
                }
                if (parsedLabels.size() != selectedValues.size())
                    return error = Tr(L"Custom legend requires one name per value column.",
                        L"每個數值欄都需要一個自訂圖例名稱。"), false;
                for (std::size_t index = 0; index < selectedValues.size(); ++index)
                {
                    const auto label = ToUtf8(parsedLabels[index]);
                    if (!label)
                        return error = Tr(L"Custom legend name is invalid.",
                            L"自訂圖例名稱無效。"), false;
                    values.datasetChartMapping.seriesLabelOverrides.push_back(
                        {selectedValues[index], *label});
                }
            }
            const int presentationMode = static_cast<int>(
                SendDlgItemMessageW(window, kDatasetPresentationModeId,
                    CB_GETCURSEL, 0, 0));
            if (presentationMode < 0 || presentationMode > 2)
                return error = Tr(L"Presentation mode is invalid.",
                    L"呈現方式無效。"), false;
            values.datasetPresentationView.mode = static_cast<
                DataModel::DatasetParallelPresentationMode>(presentationMode);
            const int tabType = static_cast<int>(SendDlgItemMessageW(window,
                kDatasetTabTypeId, CB_GETCURSEL, 0, 0));
            const int ordering = static_cast<int>(SendDlgItemMessageW(window,
                kDatasetViewOrderingId, CB_GETCURSEL, 0, 0));
            const int missing = static_cast<int>(SendDlgItemMessageW(window,
                kDatasetMissingKeyId, CB_GETCURSEL, 0, 0));
            const int transition = static_cast<int>(SendDlgItemMessageW(window,
                kDatasetViewTransitionId, CB_GETCURSEL, 0, 0));
            const int easing = static_cast<int>(SendDlgItemMessageW(window,
                kDatasetViewEasingId, CB_GETCURSEL, 0, 0));
            BOOL durationValid = FALSE;
            const UINT duration = GetDlgItemInt(window, kDatasetViewDurationId,
                &durationValid, FALSE);
            if (tabType < 0 || tabType > 1 || ordering < 0 || ordering > 1 ||
                missing < 0 || missing > 1 || transition < 0 || transition > 3 ||
                easing < 0 || easing > 3 || !durationValid || duration > 60000)
                return error = Tr(L"Data View transition settings are invalid.",
                    L"資料視圖轉場設定無效。"), false;
            values.datasetChartMapping.tabType =
                static_cast<DataModel::DatasetTabType>(tabType);
            values.datasetChartMapping.dataViewOrdering =
                static_cast<DataModel::DatasetViewOrdering>(ordering);
            values.datasetChartMapping.dataViewMissingKeyPolicy =
                static_cast<DataModel::DatasetMissingKeyPolicy>(missing);
            values.datasetChartMapping.dataViewTransitionEffect =
                static_cast<DataModel::DatasetViewTransitionEffect>(transition);
            values.datasetChartMapping.dataViewTransitionDurationMilliseconds =
                duration;
            values.datasetChartMapping.dataViewTransitionEasing = easing;
            if (values.datasetChartMapping.tabType ==
                DataModel::DatasetTabType::DataView)
            {
                const std::string previousDimension =
                    values.datasetChartMapping.dataViewDimensionColumnId;
                const int dimension = static_cast<int>(SendDlgItemMessageW(
                    window, kDatasetViewDimensionId, CB_GETCURSEL, 0, 0));
                if (dimension < 0 || static_cast<std::size_t>(dimension) >=
                        values.datasetColumns.size())
                    return error = Tr(L"Select a Data View dimension.",
                        L"請選擇資料視圖維度。"), false;
                values.datasetChartMapping.dataViewDimensionColumnId =
                    values.datasetColumns[static_cast<std::size_t>(dimension)].id;
                const bool dimensionChanged = previousDimension !=
                    values.datasetChartMapping.dataViewDimensionColumnId;
                if (dimensionChanged)
                    values.datasetChartMapping.activeDataViewIdentity.clear();
                if (values.datasetPresentationView.mode ==
                        DataModel::DatasetParallelPresentationMode::Tabbed &&
                    !dimensionChanged)
                {
                    const int selected = static_cast<int>(SendDlgItemMessageW(
                        window, kDatasetPresentationViewId, CB_GETCURSEL, 0, 0));
                    if (selected >= 0 && static_cast<std::size_t>(selected) <
                            values.datasetPresentationViews.size())
                        values.datasetChartMapping.activeDataViewIdentity =
                            values.datasetPresentationViews[
                                static_cast<std::size_t>(selected)].stableIdentity;
                }
            }
            else
                values.datasetChartMapping.dataViewDimensionColumnId.clear();
            if (values.datasetPresentationView.mode ==
                DataModel::DatasetParallelPresentationMode::Tabbed)
            {
                const int selected = static_cast<int>(SendDlgItemMessageW(
                    window, kDatasetPresentationViewId, CB_GETCURSEL, 0, 0));
                if (selected < 0 || static_cast<std::size_t>(selected) >=
                        values.datasetPresentationViews.size())
                    return error = Tr(L"Select an available series view.",
                        L"請選擇可用的數列視圖。"), false;
                const auto& identity = values.datasetPresentationViews[
                    static_cast<std::size_t>(selected)].stableIdentity;
                if (values.datasetChartMapping.tabType ==
                    DataModel::DatasetTabType::DataView)
                {
                    values.datasetChartMapping.activeSeriesIdentity.clear();
                }
                else
                {
                    values.datasetPresentationView.activeSeriesIdentity = identity;
                    values.datasetChartMapping.activeSeriesIdentity = identity;
                    values.datasetChartMapping.activeDataViewIdentity.clear();
                }
            }
            values.datasetChartMapping.parallelPresentationMode =
                values.datasetPresentationView.mode;
            const int barLayout = static_cast<int>(SendDlgItemMessageW(window,
                kDatasetBarLayoutId, CB_GETCURSEL, 0, 0));
            const int histogramMode = static_cast<int>(SendDlgItemMessageW(window,
                kDatasetHistogramModeId, CB_GETCURSEL, 0, 0));
            BOOL binsValid = FALSE;
            const UINT bins = GetDlgItemInt(window, kDatasetHistogramBinCountId,
                &binsValid, FALSE);
            if (barLayout < 0 || barLayout > 1 || histogramMode < 0 ||
                histogramMode > 3 || !binsValid || bins < 1 || bins > 512)
                return error = Tr(L"Histogram or bar layout is invalid.",
                    L"直方圖或長條配置無效。"), false;
            values.datasetChartMapping.histogramMode =
                static_cast<DataModel::DatasetHistogramMode>(histogramMode);
            values.datasetChartMapping.barLayoutMode = histogramMode == 0
                ? static_cast<DataModel::DatasetBarLayoutMode>(barLayout)
                : DataModel::DatasetBarLayoutMode::Grouped;
            values.datasetChartMapping.histogramBinCount = bins;
            if (!ParseOptionalValues(GetDlgItem(window,
                    kDatasetHistogramEdgesId),
                    values.datasetChartMapping.histogramEdges) ||
                (!values.datasetChartMapping.histogramEdges.empty() &&
                    (values.datasetChartMapping.histogramEdges.size() < 2 ||
                     values.datasetChartMapping.histogramEdges.size() > 513 ||
                     std::adjacent_find(
                        values.datasetChartMapping.histogramEdges.begin(),
                        values.datasetChartMapping.histogramEdges.end(),
                        [](double left, double right)
                        { return !(right > left); }) !=
                        values.datasetChartMapping.histogramEdges.end())))
                return error = Tr(
                    L"Histogram edges must be finite and strictly increasing.",
                    L"直方圖組界必須為有限且嚴格遞增的數值。"), false;
        }
        values.chartType = static_cast<int>(SendDlgItemMessageW(window,
            kChartTypeId, CB_GETCURSEL, 0, 0));
        values.width = static_cast<int>(GetDlgItemInt(window, kWidthId, nullptr, FALSE));
        values.height = static_cast<int>(GetDlgItemInt(window, kHeightId, nullptr, FALSE));
        if (!IsSupportedChartTypeValue(values.chartType) || values.width < 1 ||
            values.height < 1)
        {
            error = Tr(L"Chart type and canvas size are invalid.",
                L"圖表類型或畫布尺寸無效。");
            return false;
        }
        switch (static_cast<ChartType>(values.chartType))
        {
        case ChartType::Bar:
            if (const auto mode = Workflow::BaselineModeFromProjectionSelection(
                static_cast<int>(SendDlgItemMessageW(window,
                    kBarBaselineModeId, CB_GETCURSEL, 0, 0))))
                values.barBaselineMode = static_cast<int>(*mode);
            if ((values.barBaselineMode == static_cast<int>(
                    BarPresentation::BaselineMode::Custom) &&
                 !GetNumber(GetDlgItem(window, kCustomBarBaselineId),
                    values.customBarBaseline)) ||
                !GetNumber(GetDlgItem(window, kBarSpacingId), values.barSpacing))
                return error = Tr(L"Bar geometry is invalid.", L"長條圖幾何設定無效。"), false;
            break;
        case ChartType::Polar:
            values.polarStyle = static_cast<int>(SendDlgItemMessageW(window,
                kPolarStyleId, CB_GETCURSEL, 0, 0));
            values.polarDirection = static_cast<int>(SendDlgItemMessageW(window,
                kPolarDirectionId, CB_GETCURSEL, 0, 0));
            if (!GetNumber(GetDlgItem(window, kPolarStartAngleId), values.polarStartAngle))
                return error = Tr(L"Polar geometry is invalid.", L"極座標幾何設定無效。"), false;
            values.polarInnerRadius = static_cast<int>(GetDlgItemInt(window,
                kPolarInnerRadiusId, nullptr, FALSE));
            break;
        case ChartType::BoxPlot:
            values.boxOrientation = static_cast<int>(SendDlgItemMessageW(window,
                kBoxOrientationId, CB_GETCURSEL, 0, 0));
            values.boxWhiskerMode = static_cast<int>(SendDlgItemMessageW(window,
                kBoxWhiskerModeId, CB_GETCURSEL, 0, 0));
            if (!GetNumber(GetDlgItem(window, kBoxWidthId), values.boxWidth))
                return error = Tr(L"Box Plot geometry is invalid.", L"盒鬚圖幾何設定無效。"), false;
            break;
        case ChartType::Heatmap:
            values.heatmapRows = static_cast<int>(GetDlgItemInt(window,
                kHeatmapRowsId, nullptr, FALSE));
            values.heatmapColumns = static_cast<int>(GetDlgItemInt(window,
                kHeatmapColumnsId, nullptr, FALSE));
            if (!GetNumber(GetDlgItem(window, kHeatmapSpacingId), values.heatmapCellSpacing) ||
                !GetNumber(GetDlgItem(window, kHeatmapDefaultId), values.heatmapDefaultValue))
                return error = Tr(L"Heatmap structure is invalid.", L"熱圖結構設定無效。"), false;
            break;
        case ChartType::NormalDistribution:
            values.distributionFitMode = static_cast<int>(SendDlgItemMessageW(
                window, kDistributionFitModeId, CB_GETCURSEL, 0, 0));
            values.kdeBandwidthMode = static_cast<int>(SendDlgItemMessageW(
                window, kKdeBandwidthModeId, CB_GETCURSEL, 0, 0));
            if (!GetNumber(GetDlgItem(window, kDistributionExtentId),
                    values.distributionExtent) ||
                !GetNumber(GetDlgItem(window, kKdeManualBandwidthId),
                    values.kdeManualBandwidth))
                return error = Tr(L"Distribution settings are invalid.", L"分佈設定無效。"), false;
            break;
        default: break;
        }
        return true;
    case Workflow::EditorTarget::Style:
        values.showXAxis = state.values.showXAxis;
        values.showYAxis = state.values.showYAxis;
        values.showXAxisTicks = state.values.showXAxisTicks;
        values.showYAxisTicks = state.values.showYAxisTicks;
        values.showXAxisLabels = state.values.showXAxisLabels;
        values.showYAxisLabels = state.values.showYAxisLabels;
        values.xAxisTitleEnabled = state.values.xAxisTitleEnabled;
        values.yAxisTitleEnabled = state.values.yAxisTitleEnabled;
        values.backgroundImageEnabled = state.values.backgroundImageEnabled;
        values.polarSliceBorderEnabled = state.values.polarSliceBorderEnabled;
        values.heatmapValueLabelsEnabled =
            state.values.heatmapValueLabelsEnabled;
        values.heatmapCategoryLabelsEnabled =
            state.values.heatmapCategoryLabelsEnabled;
        values.heatmapLegendEnabled = state.values.heatmapLegendEnabled;
        {
            const int colorMode = SelectedTypedComboValue(
                GetDlgItem(window, kSeriesColorModeId));
            const int palette = SelectedTypedComboValue(
                GetDlgItem(window, kSeriesPaletteId));
            if (colorMode < static_cast<int>(ColorRules::ColorMode::Custom) ||
                colorMode > static_cast<int>(ColorRules::ColorMode::Palette) ||
                palette < 0 || palette > 3)
                return error = Tr(L"Series color selection is invalid.",
                    L"系列色彩選擇無效。"), false;
            values.colorMode = static_cast<ColorRules::ColorMode>(colorMode);
            values.palette = static_cast<std::uint32_t>(palette);
        }
        if ((((values.styleMixedMask & WorkflowPropertyBit(WorkflowStyleProperty::BorderWidth)) == 0 ||
              (values.styleDirtyMask & WorkflowPropertyBit(WorkflowStyleProperty::BorderWidth)) != 0) &&
                !GetNumber(GetDlgItem(window, kBorderWidthId), values.borderWidth)) ||
            (((values.styleMixedMask & WorkflowPropertyBit(WorkflowStyleProperty::Opacity)) == 0 ||
              (values.styleDirtyMask & WorkflowPropertyBit(WorkflowStyleProperty::Opacity)) != 0) &&
                !GetNumber(GetDlgItem(window, kOpacityId), values.opacity)) ||
            values.borderWidth < 0.0 || values.opacity < 0.0 || values.opacity > 100.0)
        {
            error = Tr(L"Use #RRGGBB colors, non-negative width and opacity 0–100.",
                L"請使用 #RRGGBB 顏色、非負寬度與 0–100 透明度。");
            return false;
        }
        if (IsWindowVisible(GetDlgItem(window, kLineStyleId)))
            values.lineStyle = static_cast<int>(SendDlgItemMessageW(window,
                kLineStyleId, CB_GETCURSEL, 0, 0));
        if (IsWindowVisible(GetDlgItem(window, kMarkerShapeId)))
        {
            values.markerShape = static_cast<int>(SendDlgItemMessageW(window,
                kMarkerShapeId, CB_GETCURSEL, 0, 0));
            values.markerSize = static_cast<int>(GetDlgItemInt(window,
                kMarkerSizeId, nullptr, FALSE));
        }
        if (IsWindowVisible(GetDlgItem(window, kAxisWidthId)) &&
            (!GetNumber(GetDlgItem(window, kAxisWidthId), values.axisWidth) ||
             !GetNumber(GetDlgItem(window, kAxisOpacityId), values.axisOpacity)))
            return error = Tr(L"Axis appearance is invalid.", L"座標軸外觀設定無效。"), false;
        if (state.model.chartType == ChartType::NormalDistribution)
        {
            if (IsWindowVisible(GetDlgItem(window, kDistributionCurveWidthId)) &&
                !GetNumber(GetDlgItem(window, kDistributionCurveWidthId),
                    values.distributionCurveWidth)) return false;
            if (IsWindowVisible(GetDlgItem(window, kKdeCurveWidthId)) &&
                (!GetNumber(GetDlgItem(window, kKdeCurveWidthId), values.kdeCurveWidth) ||
                 !GetNumber(GetDlgItem(window, kKdeRegionOpacityId),
                    values.kdeRegionOpacity))) return false;
        }
        if (IsWindowVisible(GetDlgItem(window, kShowXAxisId)))
        {
            values.xAxisTitleText = ControlText(GetDlgItem(window, kXAxisTitleTextId));
            values.yAxisTitleText = ControlText(GetDlgItem(window, kYAxisTitleTextId));
            values.axisLabelColorMode = static_cast<int>(SendDlgItemMessageW(window, kAxisLabelColorModeId, CB_GETCURSEL, 0, 0));
            values.axisTitleColorMode = static_cast<int>(SendDlgItemMessageW(window, kAxisTitleColorModeId, CB_GETCURSEL, 0, 0));
            if (!GetNumber(GetDlgItem(window, kAxisTickLengthId), values.axisTickLength) ||
                !GetNumber(GetDlgItem(window, kAxisLabelSizeId), values.axisLabelSize) ||
                !GetNumber(GetDlgItem(window, kAxisTitleSizeId), values.axisTitleSize) ||
                values.axisTickLength < 0.0 || values.axisTickLength > 30.0 ||
                values.axisLabelSize < 6.0 || values.axisLabelSize > 72.0 ||
                values.axisTitleSize < 6.0 || values.axisTitleSize > 96.0)
                return error = Tr(L"Axis label settings are invalid.", L"座標軸標籤設定無效。"), false;
            values.xAxisPosition = static_cast<int>(SendDlgItemMessageW(window,
                kXAxisPositionId, CB_GETCURSEL, 0, 0));
            values.yAxisPosition = static_cast<int>(SendDlgItemMessageW(window,
                kYAxisPositionId, CB_GETCURSEL, 0, 0));
            values.axisTitlePosition = static_cast<int>(SendDlgItemMessageW(
                window, kAxisTitlePositionId, CB_GETCURSEL, 0, 0));
            if ((IsWindowVisible(GetDlgItem(window, kXAxisCustomValueId)) &&
                    !GetNumber(GetDlgItem(window, kXAxisCustomValueId),
                        values.xAxisCustomValue)) ||
                (IsWindowVisible(GetDlgItem(window, kYAxisCustomValueId)) &&
                    !GetNumber(GetDlgItem(window, kYAxisCustomValueId),
                        values.yAxisCustomValue)))
                return error = Tr(L"Axis custom value is invalid.",
                    L"座標軸自訂值無效。"), false;
        }
        values.backgroundImagePath = ControlText(GetDlgItem(window, kBackgroundImagePathId));
        values.backgroundImageFitMode = static_cast<int>(SendDlgItemMessageW(window,
            kBackgroundImageFitId, CB_GETCURSEL, 0, 0));
        if (!GetNumber(GetDlgItem(window, kBackgroundImageOpacityId), values.backgroundImageOpacity) ||
            !GetNumber(GetDlgItem(window, kBackgroundImageScaleId), values.backgroundImageScale) ||
            values.backgroundImageOpacity < 0.0 || values.backgroundImageOpacity > 100.0 ||
            values.backgroundImageScale < 1.0 || values.backgroundImageScale > 400.0)
            return error = Tr(L"Background image settings are invalid.", L"背景圖片設定無效。"), false;
        if (IsWindowVisible(GetDlgItem(window, kBarColorModeId)))
            values.barColorMode = static_cast<int>(SendDlgItemMessageW(window,
                kBarColorModeId, CB_GETCURSEL, 0, 0));
        if (IsWindowVisible(GetDlgItem(window, kBoxFillOpacityId)) &&
            (!GetNumber(GetDlgItem(window, kBoxFillOpacityId), values.boxFillOpacity) ||
             !GetNumber(GetDlgItem(window, kBoxBorderWidthId), values.boxBorderWidth) ||
             !GetNumber(GetDlgItem(window, kBoxMedianWidthId), values.boxMedianWidth) ||
             !GetNumber(GetDlgItem(window, kBoxWhiskerWidthId), values.boxWhiskerWidth) ||
             !GetNumber(GetDlgItem(window, kBoxWhiskerCapSizeId), values.boxWhiskerCapSize)))
            return error = Tr(L"Box Plot appearance is invalid.", L"盒鬚圖外觀設定無效。"), false;
        if (IsWindowVisible(GetDlgItem(window, kHeatmapValueLabelsId)))
        {
            if (!GetNumber(GetDlgItem(window, kHeatmapValueLabelSizeId), values.heatmapValueLabelSize) ||
                values.heatmapValueLabelSize < 6.0 || values.heatmapValueLabelSize > 72.0)
                return error = Tr(L"Heatmap label settings are invalid.", L"熱圖標籤設定無效。"), false;
        }
        return true;
    case Workflow::EditorTarget::Function:
        if (!CollectNaturalFunctionEditorSurface(state.functionSurface,
            values.functionDocument))
            return error = Tr(L"The function definition is invalid.",
                L"函數定義無效。"), false;
        values.functionExpression = values.functionDocument.expression;
        values.functionViewportMode = static_cast<int>(SendDlgItemMessageW(
            window, kFunctionViewportModeId, CB_GETCURSEL, 0, 0));
        values.functionShowAsymptotes = state.values.functionShowAsymptotes;
        if (!GetNumber(GetDlgItem(window, kFunctionXMinId), values.functionXMin) ||
            !GetNumber(GetDlgItem(window, kFunctionXMaxId), values.functionXMax) ||
            !(values.functionXMin < values.functionXMax) ||
            values.functionViewportMode < 0 || values.functionViewportMode > 3)
            return error = Tr(L"The function domain is invalid.",
                L"函數定義域無效。"), false;
        if (values.functionViewportMode == 3 &&
            (!GetNumber(GetDlgItem(window, kFunctionYMinId),
                values.functionViewportYMin) ||
             !GetNumber(GetDlgItem(window, kFunctionYMaxId),
                values.functionViewportYMax) ||
             !(values.functionViewportYMin < values.functionViewportYMax)))
            return error = Tr(L"The manual viewport is invalid.",
                L"手動視窗無效。"), false;
        if (!GetNumber(GetDlgItem(window, kFunctionWidthId), values.functionWidth) ||
            !GetNumber(GetDlgItem(window, kFunctionOpacityId),
                values.functionOpacity) || values.functionWidth < 0.5 ||
            values.functionWidth > 20.0 || values.functionOpacity < 0.0 ||
            values.functionOpacity > 100.0)
            return error = Tr(L"Function appearance is invalid.",
                L"函數外觀設定無效。"), false;
        values.functionAnalysis = state.values.functionAnalysis;
        {
            const LRESULT mode = SendDlgItemMessageW(window,
                kIntegralDecompositionModeId, CB_GETCURSEL, 0, 0);
            if (mode == CB_ERR || mode < 0 || mode > 2 ||
                !ParseOptionalValues(GetDlgItem(window,
                    kIntegralManualSplitsId),
                    values.functionAnalysis.integralManualSplitPoints))
                return error = Tr(L"Integral decomposition is invalid.",
                    L"積分分解設定無效。"), false;
            values.functionAnalysis.integralDecompositionMode =
                static_cast<Mathematics::IntegralDecompositionMode>(mode);
        }
        if (values.functionAnalysis.integralEnabled &&
            (!GetNumber(GetDlgItem(window, kFunctionIntegralAId),
                 values.functionAnalysis.integralA) ||
             !GetNumber(GetDlgItem(window, kFunctionIntegralBId),
                 values.functionAnalysis.integralB)))
            return error = Tr(L"Integral bounds are invalid.",
                L"積分邊界無效。"), false;
        return true;
    case Workflow::EditorTarget::RelationSampling:
    {
        const int mode = static_cast<int>(SendDlgItemMessageW(window,
            kRelationSamplingModeId, CB_GETCURSEL, 0, 0));
        const int endpoint = static_cast<int>(SendDlgItemMessageW(window,
            kRelationSamplingEndpointId, CB_GETCURSEL, 0, 0));
        if (mode < 0 || mode > 1 || endpoint < 0 || endpoint > 3 ||
            !GetNumber(GetDlgItem(window, kRelationSamplingStartId),
                values.relationSampling.start) ||
            !GetNumber(GetDlgItem(window, kRelationSamplingEndId),
                values.relationSampling.end))
            return error = Tr(L"Sampling range is invalid.",
                L"取樣範圍無效。"), false;
        values.relationSampling.mode =
            static_cast<Mathematics::RelationSamplingMode>(mode);
        values.relationSampling.endpointPolicy =
            static_cast<Mathematics::SamplingEndpointPolicy>(endpoint);
        if (values.relationSampling.mode ==
            Mathematics::RelationSamplingMode::StepSize)
        {
            if (!GetNumber(GetDlgItem(window, kRelationSamplingMagnitudeId),
                    values.relationSampling.stepSize) ||
                values.relationSampling.stepSize == 0.0)
                return error = Tr(L"Step size must be a non-zero finite number.",
                    L"步長必須是非零的有限數值。"), false;
        }
        else
        {
            BOOL translated = FALSE;
            const UINT count = GetDlgItemInt(window,
                kRelationSamplingMagnitudeId, &translated, FALSE);
            if (!translated || count == 0 || count >
                Mathematics::kMaximumRelationDatasetSamples)
                return error = Tr(L"Sample count is outside the bounded range.",
                    L"取樣數量超出有界範圍。"), false;
            values.relationSampling.sampleCount = count;
        }
        return true;
    }
    case Workflow::EditorTarget::Analysis:
        values.meanLineEnabled = state.values.meanLineEnabled;
        values.aboveBelowMeanEnabled = state.values.aboveBelowMeanEnabled;
        values.meanDifferenceAreaFillEnabled =
            state.values.meanDifferenceAreaFillEnabled;
        values.sdBandEnabled = state.values.sdBandEnabled;
        values.regressionEnabled = state.values.regressionEnabled;
        values.residualLinesEnabled = state.values.residualLinesEnabled;
        values.curveEnabled = state.values.curveEnabled;
        if (IsWindowVisible(GetDlgItem(window, kMeanAreaOpacityId)) &&
            (!GetNumber(GetDlgItem(window, kMeanAreaOpacityId),
                values.meanAreaOpacity) || values.meanAreaOpacity < 0.0 ||
                values.meanAreaOpacity > 100.0))
            return error = Tr(L"Area opacity must be 0-100.",
                L"區域透明度必須為 0-100。"), false;
        if (IsWindowVisible(GetDlgItem(window, kSdMultiplierId)) &&
            (!GetNumber(GetDlgItem(window, kSdMultiplierId),
                values.sdMultiplier) || values.sdMultiplier < 0.0 ||
                values.sdMultiplier > 10.0))
            return error = Tr(L"Standard deviation multiplier must be 0-10.",
                L"標準差倍數必須為 0-10。"), false;
        if (IsWindowVisible(GetDlgItem(window, kOutlierModeId)))
            values.outlierDetectionMode = static_cast<int>(SendDlgItemMessageW(
                window, kOutlierModeId, CB_GETCURSEL, 0, 0));
        if (IsWindowVisible(GetDlgItem(window, kOutlierIqrId)) &&
            !GetNumber(GetDlgItem(window, kOutlierIqrId),
                values.outlierIqrThreshold)) return false;
        if (IsWindowVisible(GetDlgItem(window, kOutlierZId)) &&
            !GetNumber(GetDlgItem(window, kOutlierZId),
                values.outlierZThreshold)) return false;
        if (IsWindowVisible(GetDlgItem(window, kOutlierSizeId)) &&
            !GetNumber(GetDlgItem(window, kOutlierSizeId),
                values.outlierSize)) return false;
        if (values.outlierDetectionMode < 0 ||
            values.outlierDetectionMode > 2 ||
            values.outlierIqrThreshold < 0.1 ||
            values.outlierIqrThreshold > 10.0 ||
            values.outlierZThreshold < 0.1 ||
            values.outlierZThreshold > 10.0 || values.outlierSize < 1.0 ||
            values.outlierSize > 30.0)
            return error = Tr(L"Outlier settings are invalid.",
                L"離群值設定無效。"), false;
        if (IsWindowVisible(GetDlgItem(window, kCurveModelId)))
        {
            values.curveModel = static_cast<int>(SendDlgItemMessageW(window,
                kCurveModelId, CB_GETCURSEL, 0, 0));
            if (IsWindowVisible(GetDlgItem(window, kCurveFitModeId)))
                values.curveFitMode = static_cast<int>(SendDlgItemMessageW(
                    window, kCurveFitModeId, CB_GETCURSEL, 0, 0));
            if (IsWindowVisible(GetDlgItem(window, kCurveDegreeId)))
                values.polynomialDegree = static_cast<int>(SendDlgItemMessageW(
                    window, kCurveDegreeId, CB_GETCURSEL, 0, 0)) + 2;
            if (IsWindowVisible(GetDlgItem(window, kCurveWindowId)))
            {
                BOOL translated = FALSE;
                const UINT value = GetDlgItemInt(window, kCurveWindowId,
                    &translated, FALSE);
                if (!translated || value < 2 || value > 100)
                    return error = Tr(L"Moving-average window must be 2-100.",
                        L"移動平均視窗必須介於 2-100。"), false;
                values.movingAverageWindow = static_cast<int>(value);
            }
            for (int index = 0; index < 6; ++index)
                if (IsWindowVisible(GetDlgItem(window,
                        kCurveCoefficientBaseId + index)) &&
                    !GetNumber(GetDlgItem(window,
                        kCurveCoefficientBaseId + index),
                        values.manualCurveCoefficients[index]))
                    return error = Tr(L"A manual coefficient is invalid.",
                        L"手動係數無效。"), false;
            if ((IsWindowVisible(GetDlgItem(window, kCurveWidthId)) &&
                    !GetNumber(GetDlgItem(window, kCurveWidthId),
                        values.curveWidth)) ||
                (IsWindowVisible(GetDlgItem(window, kCurveOpacityId)) &&
                    !GetNumber(GetDlgItem(window, kCurveOpacityId),
                        values.curveOpacity)) ||
                values.curveModel < 0 || values.curveModel > 3 ||
                values.curveFitMode < 0 || values.curveFitMode > 1 ||
                values.polynomialDegree < 2 || values.polynomialDegree > 5 ||
                values.curveWidth <= 0.0 || values.curveWidth > 20.0 ||
                values.curveOpacity < 0.0 || values.curveOpacity > 100.0)
                return error = Tr(L"Curve fitting settings are invalid.",
                    L"曲線擬合設定無效。"), false;
        }
        return true;
    case Workflow::EditorTarget::Transition:
    {
        values.transitionMode = SelectedComboItemData(GetDlgItem(window,
            kTransitionModeId));
        values.mathematicalAnimationMode = SelectedComboItemData(
            GetDlgItem(window, kMathAnimationModeId));
        values.mathematicalConstructionStyle = static_cast<int>(SendDlgItemMessageW(
            window, kMathConstructionStyleId, CB_GETCURSEL, 0, 0));
        values.mathematicalMatrixCellOrder = static_cast<int>(SendDlgItemMessageW(
            window, kMathMatrixCellOrderId, CB_GETCURSEL, 0, 0));
        values.transitionEasing = static_cast<int>(SendDlgItemMessageW(window,
            kTransitionEasingId, CB_GETCURSEL, 0, 0));
        if (IsWindowVisible(GetDlgItem(window, kTransitionStrategyId)))
            values.transitionStrategySelection = SelectedComboItemData(
                GetDlgItem(window, kTransitionStrategyId));
        if (IsWindowVisible(GetDlgItem(window, kTransitionAppearanceId)))
            values.transitionAppearanceMode = SelectedComboItemData(
                GetDlgItem(window, kTransitionAppearanceId));
        if (IsWindowVisible(GetDlgItem(window, kTransitionQualityId)))
            values.transitionLiquidQuality = SelectedComboItemData(
                GetDlgItem(window, kTransitionQualityId));
        if (IsWindowVisible(GetDlgItem(window, kTransitionMotionProfileId)))
            values.transitionMotionProfile = SelectedComboItemData(
                GetDlgItem(window, kTransitionMotionProfileId));
        const bool validTransitionProgress = GetNumber(GetDlgItem(window,
            kTransitionProgressId), values.transitionProgress);
        if (values.transitionMode < 0 || values.transitionMode > 5 ||
            !Mathematics::IsValidMathematicalAnimationModeValue(
                values.mathematicalAnimationMode) ||
            values.mathematicalConstructionStyle < 0 || values.mathematicalConstructionStyle > 2 ||
            values.mathematicalMatrixCellOrder < 0 || values.mathematicalMatrixCellOrder > 1 ||
            !GetNumber(GetDlgItem(window, kMathFormulaStepDelayId),
                values.mathematicalFormulaStepDelay) ||
            values.mathematicalFormulaStepDelay < 0.0 || values.mathematicalFormulaStepDelay > 60.0 ||
            !GetNumber(GetDlgItem(window, kMathMatrixCellStepDelayId),
                values.mathematicalMatrixCellStepDelay) ||
            values.mathematicalMatrixCellStepDelay < 0.0 || values.mathematicalMatrixCellStepDelay > 60.0 ||
            !GetNumber(GetDlgItem(window, kMathFrameElementOffsetId),
                values.mathematicalFrameElementOffset) ||
            values.mathematicalFrameElementOffset < -60.0 || values.mathematicalFrameElementOffset > 60.0 ||
            values.transitionEasing < 0 || values.transitionEasing > 3 ||
            !validTransitionProgress || values.transitionProgress < 0.0 ||
            values.transitionProgress > 100.0 ||
            !GetNumber(GetDlgItem(window, kTransitionDurationId),
                values.transitionPreviewDuration) ||
            values.transitionPreviewDuration < 0.1 ||
            values.transitionPreviewDuration > 3600.0 ||
            values.transitionStrategySelection < 0 ||
            values.transitionStrategySelection > 9 ||
            values.transitionAppearanceMode < 0 ||
            values.transitionAppearanceMode > 1 ||
            values.transitionLiquidQuality < 0 ||
            values.transitionLiquidQuality > 3 ||
            values.transitionMotionProfile < static_cast<int>(
                Workflow::MotionProfile::Direct) ||
            values.transitionMotionProfile > static_cast<int>(
                Workflow::MotionProfile::Expressive) ||
            (IsWindowVisible(GetDlgItem(window,
                kTransitionMotionStaggerId)) &&
                (!GetNumber(GetDlgItem(window, kTransitionMotionStaggerId),
                    values.transitionMotionStagger) ||
                 values.transitionMotionStagger < 0.0 ||
                 values.transitionMotionStagger > 100.0)) ||
            (IsWindowVisible(GetDlgItem(window, kTransitionFluidityId)) &&
                (!GetNumber(GetDlgItem(window, kTransitionFluidityId),
                    values.transitionFluidity) ||
                 values.transitionFluidity < 0.0 ||
                 values.transitionFluidity > 100.0)) ||
            (IsWindowVisible(GetDlgItem(window, kTransitionEventProgressId)) &&
                (!GetNumber(GetDlgItem(window, kTransitionEventProgressId),
                    values.transitionSplitMergeEvent) ||
                 values.transitionSplitMergeEvent < 0.0 ||
                 values.transitionSplitMergeEvent > 100.0)) ||
            (IsWindowVisible(GetDlgItem(window, kTransitionPointStartId)) &&
                (!GetNumber(GetDlgItem(window, kTransitionPointStartId),
                    values.transitionPointStart) ||
                 !GetNumber(GetDlgItem(window, kTransitionPointEndId),
                    values.transitionPointEnd))) ||
            (IsWindowVisible(GetDlgItem(window, kTransitionIntegralStartId)) &&
                (!GetNumber(GetDlgItem(window, kTransitionIntegralStartId),
                    values.transitionIntegralUpperStart) ||
                 !GetNumber(GetDlgItem(window, kTransitionIntegralEndId),
                    values.transitionIntegralUpperEnd))))
        {
            error = Tr(L"Transition values are invalid.",
                L"轉場設定值無效。");
            return false;
        }
        const bool linearMode = values.mathematicalAnimationMode ==
            static_cast<int>(Mathematics::MathematicalAnimationMode::LinearTransformation);
        const bool sequenceMode = values.mathematicalAnimationMode ==
            static_cast<int>(Mathematics::MathematicalAnimationMode::MatrixTransformationSequence);
        const bool calculationMode = values.mathematicalAnimationMode ==
            static_cast<int>(Mathematics::MathematicalAnimationMode::MatrixCalculationSequence);
        if (linearMode || (sequenceMode && SelectedMatrixSequenceStep(values)))
        {
            values.matrixTransformationSource = SelectedComboItemData(
                GetDlgItem(window,kMatrixTransformSourceId));
            values.matrixShearAxis = SelectedComboItemData(GetDlgItem(window,kMatrixShearAxisId));
            values.matrixReflectionAxis = SelectedComboItemData(GetDlgItem(window,kMatrixReflectionAxisId));
            values.matrixShape = SelectedComboItemData(GetDlgItem(window,kMatrixShapeId));
            values.matrixObjectType=SelectedComboItemData(
                GetDlgItem(window,kMatrixObjectTypeId));
            values.matrixVectorOperationMode=SelectedComboItemData(
                GetDlgItem(window,kMatrixVectorOperationId));
            double gridExtent = values.matrixGridExtent;
            bool numbers = GetNumber(GetDlgItem(window,kMatrixGridExtentId),gridExtent);
            if(values.matrixObjectType==1)
                numbers=numbers&&GetNumber(GetDlgItem(window,kMatrixPointXId),values.matrixPointX)&&
                    GetNumber(GetDlgItem(window,kMatrixPointYId),values.matrixPointY);
            else if(values.matrixObjectType==2)
            {
                numbers=numbers&&GetNumber(GetDlgItem(window,kMatrixVectorXId),values.matrixVectorX)&&
                    GetNumber(GetDlgItem(window,kMatrixVectorYId),values.matrixVectorY);
                if(values.matrixVectorOperationMode==1)
                    numbers=numbers&&GetNumber(GetDlgItem(window,
                        kMatrixVectorTargetXId),values.matrixVectorTargetX)&&
                        GetNumber(GetDlgItem(window,kMatrixVectorTargetYId),
                            values.matrixVectorTargetY);
            }
            else if(values.matrixObjectType==3)
            {
                values.matrixFunctionExpression=ControlText(
                    GetDlgItem(window,kMatrixFunctionExpressionId));
                numbers=numbers&&GetNumber(GetDlgItem(window,kMatrixFunctionXMinId),values.matrixFunctionXMin)&&
                    GetNumber(GetDlgItem(window,kMatrixFunctionXMaxId),values.matrixFunctionXMax)&&
                    values.matrixFunctionXMin<values.matrixFunctionXMax&&
                    FunctionExpression::ParseExpression(values.matrixFunctionExpression).valid;
            }
            else if(values.matrixObjectType==4)
            {
                values.matrixImagePath=ControlText(GetDlgItem(window,kMatrixImagePathId));
                numbers=numbers&&GetNumber(GetDlgItem(window,kMatrixImageCenterXId),values.matrixImageCenterX)&&
                    GetNumber(GetDlgItem(window,kMatrixImageCenterYId),values.matrixImageCenterY)&&
                    GetNumber(GetDlgItem(window,kMatrixImageWidthId),values.matrixImageWidth)&&
                    GetNumber(GetDlgItem(window,kMatrixImageHeightId),values.matrixImageHeight)&&
                    GetNumber(GetDlgItem(window,kMatrixImageOpacityId),values.matrixImageOpacity)&&
                    values.matrixImageWidth>0.0&&values.matrixImageHeight>0.0&&
                    values.matrixImageOpacity>=0.0&&values.matrixImageOpacity<=100.0;
            }
            if (values.matrixTransformationSource == 0)
            {
                values.matrixExpressionA=ControlText(GetDlgItem(window,kMatrixAId));
                values.matrixExpressionB=ControlText(GetDlgItem(window,kMatrixBId));
                values.matrixExpressionC=ControlText(GetDlgItem(window,kMatrixCId));
                values.matrixExpressionD=ControlText(GetDlgItem(window,kMatrixDId));
                const Mathematics::MatrixExpression2x2 expressions{
                    values.matrixExpressionA,values.matrixExpressionB,
                    values.matrixExpressionC,values.matrixExpressionD};
                numbers=numbers&&Mathematics::ValidateMatrixExpression2x2(
                    expressions);
                if(const auto evaluated=Mathematics::EvaluateMatrixExpression2x2(
                    expressions,1.0))
                {
                    values.matrixA=evaluated->a; values.matrixB=evaluated->b;
                    values.matrixC=evaluated->c; values.matrixD=evaluated->d;
                }
            }
            else if (values.matrixTransformationSource == 1)
                numbers = numbers && GetNumber(GetDlgItem(window,kMatrixRotationId),values.matrixRotationDegrees);
            else if (values.matrixTransformationSource == 2)
                numbers = numbers && GetNumber(GetDlgItem(window,kMatrixScaleXId),values.matrixScaleX) &&
                    GetNumber(GetDlgItem(window,kMatrixScaleYId),values.matrixScaleY);
            else if (values.matrixTransformationSource == 3)
                numbers = numbers && GetNumber(GetDlgItem(window,kMatrixShearFactorId),values.matrixShearFactor);
            if (!numbers || values.matrixTransformationSource < 0 ||
                values.matrixTransformationSource > 5 || values.matrixShearAxis < 0 ||
                values.matrixShearAxis > 1 || values.matrixReflectionAxis < 0 ||
                values.matrixReflectionAxis > 2 || values.matrixShape < 0 ||
                values.matrixShape > 1 || values.matrixObjectType<0 ||
                values.matrixObjectType>4 || values.matrixVectorOperationMode<0 ||
                values.matrixVectorOperationMode>1 || gridExtent < 1.0 || gridExtent > 12.0 ||
                std::floor(gridExtent) != gridExtent)
                return error = Tr(L"Linear transformation settings are invalid.",
                    L"線性變換設定無效。"), false;
            values.matrixGridExtent = static_cast<int>(gridExtent);
            if (sequenceMode)
            {
                auto* step = SelectedMatrixSequenceStep(values);
                double duration = step ? step->durationSeconds : 0.0;
                const int easing = SelectedComboItemData(
                    GetDlgItem(window,kMatrixSequenceEasingId));
                if (!step || !GetNumber(GetDlgItem(window,
                        kMatrixSequenceDurationId),duration) ||
                    duration <= 0.0 || duration > 3600.0 ||
                    easing < 0 || easing > 3)
                    return error=Tr(L"Sequence step timing is invalid.",
                        L"序列步驟時間無效。"),false;
                // Owner-draw semantic toggles keep the typed draft as their
                // authority. BM_GETCHECK is presentation synchronization only.
                step->durationSeconds=duration;
                step->easing=easing;
                step->operation.source=static_cast<
                    Mathematics::MatrixTransformationSource>(
                        values.matrixTransformationSource);
                step->operation.customTarget={values.matrixA,values.matrixB,
                    values.matrixC,values.matrixD};
                step->operation.customExpressionsEnabled =
                    values.matrixTransformationSource == 0;
                step->operation.customExpressions = {
                    values.matrixExpressionA,values.matrixExpressionB,
                    values.matrixExpressionC,values.matrixExpressionD};
                step->operation.rotationDegrees=values.matrixRotationDegrees;
                step->operation.scaleX=values.matrixScaleX;
                step->operation.scaleY=values.matrixScaleY;
                step->operation.shearAxis=static_cast<Mathematics::MatrixShearAxis>(
                    values.matrixShearAxis);
                step->operation.shearFactor=values.matrixShearFactor;
                step->operation.reflectionAxis=static_cast<
                    Mathematics::MatrixReflectionAxis>(values.matrixReflectionAxis);
            }
        }
        if (sequenceMode)
        {
            auto& presentation=values.matrixTransformationSequence.presentation;
            presentation.view.showBasisGrid=values.matrixShowBasisGrid!=0;
            presentation.view.showReferenceGrid=values.matrixShowReferenceGrid!=0;
            presentation.view.showReferenceAxes=values.matrixShowReferenceAxes!=0;
            presentation.view.showBasisVectors=values.matrixShowBasisVectors!=0;
            presentation.view.showObject=values.matrixShowObject!=0;
            presentation.view.showSourceGhost=values.matrixShowSourceGhost!=0;
            presentation.shape=static_cast<Mathematics::LinearTransformShape>(
                (std::clamp)(values.matrixShape,0,1));
            presentation.gridExtent=static_cast<std::uint8_t>(
                (std::clamp)(values.matrixGridExtent,1,12));
            auto& object=values.matrixTransformationSequence.object;
            object.type=static_cast<Mathematics::MatrixTransformObjectType>(
                values.matrixObjectType);
            object.point={values.matrixPointX,values.matrixPointY};
            object.vector={values.matrixVectorX,values.matrixVectorY};
            object.vectorMode=static_cast<Mathematics::VectorTransformationMode>(
                values.matrixVectorOperationMode);
            object.vectorTransition.source=object.vector;
            object.vectorTransition.target={values.matrixVectorTargetX,
                values.matrixVectorTargetY};
            object.functionExpression=values.matrixFunctionExpression;
            object.functionXMin=values.matrixFunctionXMin;
            object.functionXMax=values.matrixFunctionXMax;
            object.imagePath=values.matrixImagePath;
            object.imageCenter={values.matrixImageCenterX,values.matrixImageCenterY};
            object.imageWidth=values.matrixImageWidth;
            object.imageHeight=values.matrixImageHeight;
            object.imageOpacity=values.matrixImageOpacity;
            if (!Mathematics::ValidateMatrixTransformationSequence(
                    values.matrixTransformationSequence))
                return error=Tr(L"Transformation sequence is invalid.",
                    L"變換序列無效。"),false;
        }
        if (calculationMode)
        {
            auto* operation = SelectedCalculationOperation(values);
            if (!operation)
            {
                if (values.matrixCalculationSequence.operations.empty())
                    return true;
                return error=Tr(
                    L"The selected calculation operation is unavailable.",
                    L"找不到所選的計算運算。"),false;
            }
            double duration=0.0;
            const int operationType = SelectedComboItemData(
                GetDlgItem(window,kCalculationOperationTypeId));
            const int source = SelectedComboItemData(
                GetDlgItem(window,kCalculationVectorSourceId));
            const int matrixASource = SelectedComboItemData(
                GetDlgItem(window,kCalculationMatrixASourceId));
            const int scalarSource = IsWindowVisible(GetDlgItem(window,
                    kCalculationScalarSourceId))
                ? SelectedComboItemData(GetDlgItem(window,
                    kCalculationScalarSourceId)) : 0;
            const int easing = SelectedComboItemData(
                GetDlgItem(window,kCalculationEasingId));
            bool valid = GetNumber(GetDlgItem(window,kCalculationDurationId),duration) &&
                duration > 0.0 && duration <= 3600.0 &&
                operationType >= static_cast<int>(Mathematics::
                    MatrixCalculationOperationType::MatrixVectorMultiply) &&
                operationType <= static_cast<int>(Mathematics::
                    MatrixCalculationOperationType::MatrixInverse) &&
                source >= 0 && source <= 1 && matrixASource >= 0 &&
                matrixASource <= 1 && scalarSource >= 0 &&
                scalarSource <= 1 && easing >= 0 && easing <= 3;
            const auto typedOperation = static_cast<Mathematics::
                MatrixCalculationOperationType>(operationType);
            operation->type = typedOperation;
            if (typedOperation == Mathematics::MatrixCalculationOperationType::
                MatrixVectorMultiply)
            {
                double a=0.0,b=0.0,c=0.0,d=0.0;
                valid=valid&&GetNumber(GetDlgItem(window,kMatrixAId),a)&&
                    GetNumber(GetDlgItem(window,kMatrixBId),b)&&
                    GetNumber(GetDlgItem(window,kMatrixCId),c)&&
                    GetNumber(GetDlgItem(window,kMatrixDId),d);
                std::vector<double> manual = operation->matrixVector.manualVector;
                if (source == static_cast<int>(
                        Mathematics::CalculationOperandSource::Manual))
                {
                    double x=0.0,y=0.0;
                    valid = valid && GetNumber(GetDlgItem(window,kMatrixVectorXId),x) &&
                        GetNumber(GetDlgItem(window,kMatrixVectorYId),y);
                    manual = {x,y};
                }
                operation->matrixVector.matrix=MatrixData(2,2,{a,b,c,d});
                operation->matrixVector.manualVector=std::move(manual);
                operation->matrixVector.vectorSource=static_cast<
                    Mathematics::CalculationOperandSource>(source);
            }
            else
            {
                operation->matrixASource=static_cast<Mathematics::
                    CalculationOperandSource>(matrixASource);
                if(matrixASource==static_cast<int>(Mathematics::
                        CalculationOperandSource::Manual))
                {
                    const int rows=SelectedComboItemData(GetDlgItem(window,
                        kCalculationMatrixARowsId));
                    const int columns=SelectedComboItemData(GetDlgItem(window,
                        kCalculationMatrixAColumnsId));
                    valid=valid&&rows>=1&&rows<=4&&columns>=1&&columns<=4;
                    std::vector<double> matrixA(static_cast<std::size_t>(
                        (std::max)(rows,0)*(std::max)(columns,0)));
                    for(int row=0;valid&&row<rows;++row)
                        for(int column=0;valid&&column<columns;++column)
                            valid=GetNumber(GetDlgItem(window,
                                kCalculationMatrixACellBaseId+row*4+column),
                                matrixA[static_cast<std::size_t>(row*columns+column)]);
                    operation->matrixMatrix.matrixA=MatrixData(
                        static_cast<std::size_t>((std::max)(rows,0)),
                        static_cast<std::size_t>((std::max)(columns,0)),
                        std::move(matrixA));
                }
                if(Mathematics::IsBinaryMatrixCalculationOperation(typedOperation)&&
                    source==static_cast<int>(Mathematics::
                        CalculationOperandSource::Manual))
                {
                    const int bRows=SelectedComboItemData(GetDlgItem(window,
                        kCalculationMatrixBRowsId));
                    const int bColumns=SelectedComboItemData(GetDlgItem(window,
                        kCalculationMatrixBColumnsId));
                    valid=valid&&bRows>=1&&bRows<=4&&bColumns>=1&&bColumns<=4;
                    std::vector<double> matrixB(static_cast<std::size_t>(
                        (std::max)(bRows,0)*(std::max)(bColumns,0)));
                    for(int row=0;valid&&row<bRows;++row)
                        for(int column=0;valid&&column<bColumns;++column)
                            valid=GetNumber(GetDlgItem(window,
                                kCalculationMatrixBCellBaseId+row*4+column),
                                matrixB[static_cast<std::size_t>(row*bColumns+column)]);
                    operation->matrixMatrix.manualMatrixB=MatrixData(
                        static_cast<std::size_t>((std::max)(bRows,0)),
                        static_cast<std::size_t>((std::max)(bColumns,0)),
                        std::move(matrixB));
                }
                operation->matrixMatrix.matrixBSource=static_cast<
                    Mathematics::CalculationOperandSource>(source);
                if(typedOperation==Mathematics::
                    MatrixCalculationOperationType::ScalarMatrixMultiply)
                {
                    operation->scalarSource=static_cast<Mathematics::
                        CalculationOperandSource>(scalarSource);
                    if(scalarSource==static_cast<int>(Mathematics::
                        CalculationOperandSource::Manual))
                        valid=valid&&GetNumber(GetDlgItem(window,
                            kCalculationScalarValueId),operation->manualScalar);
                }
                if(typedOperation==Mathematics::
                    MatrixCalculationOperationType::MatrixPower)
                {
                    double exponent=0.0;
                    valid=valid&&GetNumber(GetDlgItem(window,
                        kCalculationPowerExponentId),exponent)&&
                        exponent>=0.0&&exponent<=8.0&&std::floor(exponent)==exponent;
                    operation->matrixPowerExponent=static_cast<std::uint32_t>(
                        (std::clamp)(exponent,0.0,8.0));
                }
            }
            if (!valid)
                return error=Tr(L"Calculation operands or timing are invalid.",
                    L"計算運算元或時間無效。"),false;
            operation->durationSeconds=duration;
            operation->easing=static_cast<Animation::AnimationCurve>(easing);
            if (!Mathematics::ValidateMatrixCalculationSequence(
                    values.matrixCalculationSequence) ||
                !Mathematics::ResolveMatrixCalculationSequence(
                    values.matrixCalculationSequence).valid)
                return error=Tr(L"Calculation sequence is unresolved.",
                    L"計算序列無法解析。"),false;
        }
        return true;
    }
    case Workflow::EditorTarget::Animation:
        values.animationEnabled = state.values.animationEnabled;
        {
        if ((values.animationMixedMask & WorkflowPropertyBit(WorkflowAnimationProperty::Mode)) == 0 ||
            (values.animationDirtyMask & WorkflowPropertyBit(WorkflowAnimationProperty::Mode)) != 0)
            values.animationMode = SelectedComboItemData(GetDlgItem(window, kAnimationModeId));
        if ((values.animationMixedMask & WorkflowPropertyBit(WorkflowAnimationProperty::Easing)) == 0 ||
            (values.animationDirtyMask & WorkflowPropertyBit(WorkflowAnimationProperty::Easing)) != 0)
            values.animationEasing = static_cast<int>(SendDlgItemMessageW(window,
                kAnimationEasingId, CB_GETCURSEL, 0, 0));
        if (GetDlgItem(window, kRevealModeId) &&
            ((values.animationMixedMask & WorkflowPropertyBit(WorkflowAnimationProperty::RevealMode)) == 0 ||
             (values.animationDirtyMask & WorkflowPropertyBit(WorkflowAnimationProperty::RevealMode)) != 0))
            values.animationRevealMode = static_cast<int>(SendDlgItemMessageW(window,
                kRevealModeId, CB_GETCURSEL, 0, 0));
        if (GetDlgItem(window, kGrowModeId) &&
            ((values.animationMixedMask & WorkflowPropertyBit(WorkflowAnimationProperty::GrowMode)) == 0 ||
             (values.animationDirtyMask & WorkflowPropertyBit(WorkflowAnimationProperty::GrowMode)) != 0))
            values.animationGrowMode = static_cast<int>(SendDlgItemMessageW(window,
                kGrowModeId, CB_GETCURSEL, 0, 0));
        if ((((values.animationMixedMask & WorkflowPropertyBit(WorkflowAnimationProperty::StartValue)) == 0 ||
              (values.animationDirtyMask & WorkflowPropertyBit(WorkflowAnimationProperty::StartValue)) != 0) &&
                !GetNumber(GetDlgItem(window, kStartValueId), values.animationStartValue)) ||
            (((values.animationMixedMask & WorkflowPropertyBit(WorkflowAnimationProperty::EndValue)) == 0 ||
              (values.animationDirtyMask & WorkflowPropertyBit(WorkflowAnimationProperty::EndValue)) != 0) &&
                !GetNumber(GetDlgItem(window, kEndValueId), values.animationEndValue)))
        {
            error = Tr(L"Animation values must be finite numbers.",
                L"動畫數值必須是有限數字。");
            return false;
        }
        values.previewProgress = static_cast<int>(GetDlgItemInt(window,
            kPreviewProgressId, nullptr, FALSE));
        const LRESULT temporalSource = SendDlgItemMessageW(window,
            kAnimationTimeSourceId, CB_GETCURSEL, 0, 0);
        values.animationTemporalSource = temporalSource == 1
            ? Workflow::TemporalSource::AviUtlHost
            : Workflow::TemporalSource::InternalPlayback;
        if (!GetNumber(GetDlgItem(window, kAnimationDurationId),
                values.animationPreviewDuration) ||
            values.animationPreviewDuration < 0.1 ||
            values.animationPreviewDuration > 3600.0 ||
            !GetNumber(GetDlgItem(window, kAnimationHostStartId),
                values.animationHostStart) ||
            !GetNumber(GetDlgItem(window, kAnimationHostEndId),
                values.animationHostEnd) ||
            values.animationHostStart == values.animationHostEnd)
        {
            error = Tr(L"Animation time-source values are invalid.",
                L"動畫時間來源設定值無效。");
            return false;
        }
        if (values.previewProgress < 0 || values.previewProgress > 100)
        {
            error = Tr(L"Preview Position must be 0–100.",
                L"預覽位置必須介於 0–100。");
            return false;
        }
        return true;
        }
    default: return false;
    }
}

void UpdateAnimationPreview(HWND window, PageState& state, bool scrub = false)
{
    if (state.populating || state.context.editorTarget !=
        Workflow::EditorTarget::Animation || !state.model.CanMutate()) return;
    WorkflowProjectionPageValues& values = state.values;
    values.animationEnabled = state.values.animationEnabled;
    const int mode = SelectedComboItemData(GetDlgItem(window, kAnimationModeId));
    if (mode >= 0) values.animationMode = mode;
    const LRESULT easing = SendDlgItemMessageW(window,
        kAnimationEasingId, CB_GETCURSEL, 0, 0);
    if (easing != CB_ERR) values.animationEasing = static_cast<int>(easing);
    if (GetDlgItem(window, kRevealModeId))
    {
        const LRESULT reveal = SendDlgItemMessageW(window,
            kRevealModeId, CB_GETCURSEL, 0, 0);
        if (reveal != CB_ERR) values.animationRevealMode = static_cast<int>(reveal);
    }
    if (GetDlgItem(window, kGrowModeId))
    {
        const LRESULT grow = SendDlgItemMessageW(window,
            kGrowModeId, CB_GETCURSEL, 0, 0);
        if (grow != CB_ERR) values.animationGrowMode = static_cast<int>(grow);
    }
    double number = 0.0;
    if (GetNumber(GetDlgItem(window, kStartValueId), number))
        values.animationStartValue = number;
    if (GetNumber(GetDlgItem(window, kEndValueId), number))
        values.animationEndValue = number;
    const LRESULT temporalSource = SendDlgItemMessageW(window,
        kAnimationTimeSourceId, CB_GETCURSEL, 0, 0);
    values.animationTemporalSource = temporalSource == 1
        ? Workflow::TemporalSource::AviUtlHost
        : Workflow::TemporalSource::InternalPlayback;
    if (GetNumber(GetDlgItem(window, kAnimationDurationId), number))
        values.animationPreviewDuration = number;
    if (GetNumber(GetDlgItem(window, kAnimationHostStartId), number))
        values.animationHostStart = number;
    if (GetNumber(GetDlgItem(window, kAnimationHostEndId), number))
        values.animationHostEnd = number;
    if (values.animationTemporalSource == Workflow::TemporalSource::AviUtlHost)
    {
        const auto context = values.hostProgressAvailable
            ? Workflow::TemporalEvaluationContext::FromHostRange(
                values.observedHostProgress, values.animationHostStart,
                values.animationHostEnd)
            : std::optional<Workflow::TemporalEvaluationContext>{};
        if (context)
        {
            values.previewTemporalContext = *context;
            values.previewProgress = static_cast<int>(std::lround(
                context->normalizedProgress * 100.0));
            state.populating = true;
            SetDlgItemInt(window, kPreviewProgressId, values.previewProgress,
                FALSE);
            SendDlgItemMessageW(window, kPreviewSliderId, TBM_SETPOS, TRUE,
                values.previewProgress);
            state.populating = false;
        }
        else
        {
            SetWindowTextW(GetDlgItem(window, kStatusId),
                Tr(L"Host time unavailable or range invalid; preview held.",
                    L"Host 時間不可用或範圍無效；預覽保持原位。"));
            return;
        }
    }
    BOOL valid = FALSE;
    const UINT entered = GetDlgItemInt(window, kPreviewProgressId, &valid, FALSE);
    if (valid)
    {
        values.previewProgress = Workflow::ClampProjectionPreviewPosition(
            static_cast<int>(entered));
        if (scrub && values.animationTemporalSource == Workflow::TemporalSource::InternalPlayback)
        {
            state.animationPlayback.SetProgress(
                values.previewProgress / 100.0);
            values.previewTemporalContext = state.animationPlayback.EvaluationContext();
        }
        SendDlgItemMessageW(window, kPreviewSliderId, TBM_SETPOS, TRUE,
            values.previewProgress);
    }
    std::wstring status;
    if (state.callback)
        state.callback(WorkflowProjectionPageEvent::PreviewStateChanged,
            state.context, values, status, state.callbackContext);
    InvalidateRect(GetDlgItem(window, kPreviewSurfaceId), nullptr, FALSE);
    InvalidateRect(GetDlgItem(window, kWorkflowCurveEditorId), nullptr, FALSE);
}

void UpdateDraftPreview(HWND window, PageState& state)
{
    if (state.populating || !state.model.CanMutate() ||
        (state.context.editorTarget != Workflow::EditorTarget::Chart &&
         state.context.editorTarget != Workflow::EditorTarget::Style &&
         state.context.editorTarget != Workflow::EditorTarget::Analysis &&
         state.context.editorTarget != Workflow::EditorTarget::Function &&
         state.context.editorTarget != Workflow::EditorTarget::RelationSampling &&
         state.context.editorTarget != Workflow::EditorTarget::Transition)) return;
    WorkflowProjectionPageValues values = state.values;
    std::wstring status;
    if (!ReadValues(window, state, values, status))
    {
        if (!status.empty())
            SetWindowTextW(GetDlgItem(window, kStatusId), status.c_str());
        return;
    }
    state.values = values;
#if defined(_DEBUG)
    ++state.previewRevision;
    if (state.context.editorTarget == Workflow::EditorTarget::Chart &&
        state.values.chartType == static_cast<int>(ChartType::Bar))
    {
        std::wostringstream fields;
        fields << L"node=" << DiagnosticNodeId(state.context)
            << L" mode=" << state.values.barBaselineMode
            << L" value=" << state.values.customBarBaseline
            << L" revision=" << state.previewRevision
            << L" pageHwnd=0x" << std::hex
            << reinterpret_cast<std::uintptr_t>(window)
            << L" previewHwnd=0x"
            << reinterpret_cast<std::uintptr_t>(
                GetDlgItem(window, kPreviewSurfaceId));
        LogPR61HotfixDiagnostic(L"BASELINE_DRAFT", fields.str());
    }
#endif
    Workflow::PreviewDirtyReason dirtyReason =
        Workflow::PreviewDirtyReason::Visual;
    switch (state.context.editorTarget)
    {
    case Workflow::EditorTarget::Style:
        dirtyReason = Workflow::PreviewDirtyReason::Style; break;
    case Workflow::EditorTarget::Analysis:
        dirtyReason = Workflow::PreviewDirtyReason::Analysis; break;
    case Workflow::EditorTarget::Transition:
        dirtyReason = Workflow::PreviewDirtyReason::TransitionTime; break;
    default: break;
    }
    state.previewDirty.Mark(dirtyReason);
#if defined(_DEBUG)
    if (state.context.editorTarget == Workflow::EditorTarget::Chart &&
        state.values.chartType == static_cast<int>(ChartType::Bar))
    {
        std::wostringstream fields;
        fields << L"node=" << DiagnosticNodeId(state.context)
            << L" reason=Visual revision=" << state.previewRevision
            << L" dirty=" << (state.previewDirty.IsDirty() ? 1 : 0);
        LogPR61HotfixDiagnostic(L"BASELINE_DIRTY", fields.str());
    }
#endif
    if (state.context.editorTarget == Workflow::EditorTarget::Transition)
    {
        state.transitionPlayback.SetProgress(
            NormalizedProgress::FromPercent(
                state.values.transitionProgress).value);
        state.transitionPlayback.SetDurationSeconds(
            state.values.transitionPreviewDuration);
        SendDlgItemMessageW(window, kTransitionProgressSliderId, TBM_SETPOS,
            TRUE, static_cast<LPARAM>(std::lround(
                state.values.transitionProgress)));
    }
    if (state.callback)
        state.callback(WorkflowProjectionPageEvent::PreviewStateChanged,
            state.context, state.values, status, state.callbackContext);
    if (state.context.editorTarget == Workflow::EditorTarget::Chart &&
        state.values.datasetConnected)
    {
        HWND combo = GetDlgItem(window, kDatasetPresentationViewId);
        SendMessageW(combo, CB_RESETCONTENT, 0, 0);
        const std::string& active = state.values.datasetChartMapping.tabType ==
                DataModel::DatasetTabType::DataView
            ? state.values.datasetChartMapping.activeDataViewIdentity
            : state.values.datasetChartMapping.activeSeriesIdentity;
        int selection = -1;
        for (std::size_t index = 0;
            index < state.values.datasetPresentationViews.size(); ++index)
        {
            const auto& option = state.values.datasetPresentationViews[index];
            SendMessageW(combo, CB_ADDSTRING, 0,
                reinterpret_cast<LPARAM>(option.displayName.c_str()));
            if (option.stableIdentity == active)
                selection = static_cast<int>(index);
        }
        if (selection < 0 && !state.values.datasetPresentationViews.empty())
            selection = 0;
        SendMessageW(combo, CB_SETCURSEL, selection, 0);
        InvalidateRect(GetDlgItem(window, kDatasetTabStripId), nullptr, FALSE);
    }
    if (state.context.editorTarget == Workflow::EditorTarget::Transition)
    {
        state.populating=true;
        PopulateMatrixSequenceList(GetDlgItem(window,kMatrixSequenceListId),
            state.values);
        state.populating=false;
        SetWindowTextW(GetDlgItem(window,kMatrixCurrentReadoutId),
            state.values.matrixCurrentReadout.c_str());
        SetWindowTextW(GetDlgItem(window,kMatrixSequenceSummaryId),
            state.values.matrixSequenceSummary.c_str());
    }
    if (state.context.editorTarget == Workflow::EditorTarget::RelationSampling)
    {
        SetWindowTextW(GetDlgItem(window, kRelationSamplingPreviewId),
            state.values.relationSamplingPreview.c_str());
        std::wstring summary = Tr(L"Rows: ", L"列數：") +
            std::to_wstring(state.values.relationSamplingRowCount);
        if (state.values.relationSamplingPreviewTruncated)
            summary += Tr(L" (preview truncated)", L" (預覽已截短)");
        SetWindowTextW(GetDlgItem(window, kRelationSamplingSummaryId),
            summary.c_str());
    }
    SetWindowTextW(GetDlgItem(window, kStatusId), status.empty()
        ? GetString(UIStringKey::Ready).data() : status.c_str());
    if (state.previewDirty.IsDirty())
    {
        const HWND preview = GetDlgItem(window, kPreviewSurfaceId);
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
        if (state.context.editorTarget == Workflow::EditorTarget::Transition)
            RecordT2Invalidation(preview, state.values.transitionProgress);
#endif
        const BOOL invalidated = InvalidateRect(preview, nullptr, FALSE);
#if defined(_DEBUG)
        if (state.context.editorTarget == Workflow::EditorTarget::Chart &&
            state.values.chartType == static_cast<int>(ChartType::Bar))
        {
            std::wostringstream fields;
            fields << L"node=" << DiagnosticNodeId(state.context)
                << L" revision=" << state.previewRevision
                << L" previewHwnd=0x" << std::hex
                << reinterpret_cast<std::uintptr_t>(preview) << std::dec
                << L" isWindow=" << (IsWindow(preview) ? 1 : 0)
                << L" visible=" << (IsWindowVisible(preview) ? 1 : 0)
                << L" invalidateResult=" << (invalidated ? 1 : 0);
            LogPR61HotfixDiagnostic(L"BASELINE_DIRTY", fields.str());
        }
#endif
        (void)state.previewDirty.Consume();
    }
}

void UpdateBarBaselineDraftPreview(HWND window, PageState& state)
{
    if (state.populating || !state.model.CanMutate() ||
        state.context.editorTarget != Workflow::EditorTarget::Chart) return;
    const LRESULT selected = SendDlgItemMessageW(window, kBarBaselineModeId,
        CB_GETCURSEL, 0, 0);
    const auto mapped = Workflow::BaselineModeFromProjectionSelection(
        static_cast<int>(selected));
    const int mode = mapped ? static_cast<int>(*mapped)
                            : state.values.barBaselineMode;
    double customValue = state.values.customBarBaseline;
    if (mode == static_cast<int>(BarPresentation::BaselineMode::Custom) &&
        !GetNumber(GetDlgItem(window, kCustomBarBaselineId), customValue))
    {
        SetWindowTextW(GetDlgItem(window, kStatusId),
            L"Baseline value is invalid.");
        return;
    }
    const auto draft = Workflow::BuildBarBaselinePreviewDraft(mode,
        customValue);
    if (!draft)
    {
        SetWindowTextW(GetDlgItem(window, kStatusId),
            L"Baseline value is invalid.");
        return;
    }
    state.values.barBaselineMode = draft->mode;
    state.values.customBarBaseline = draft->customValue;
    UpdateContextualControls(window, state);
    ApplyCollapsedSectionVisibility(state);
    Layout(window, state);
    state.previewDirty.Mark(Workflow::PreviewDirtyReason::Visual);
    std::wstring status;
    if (state.callback)
        state.callback(WorkflowProjectionPageEvent::PreviewStateChanged,
            state.context, state.values, status, state.callbackContext);
    state.populating=true;
    PopulateMatrixSequenceList(GetDlgItem(window,kMatrixSequenceListId),
        state.values);
    state.populating=false;
    SetWindowTextW(GetDlgItem(window,kMatrixCurrentReadoutId),
        state.values.matrixCurrentReadout.c_str());
    SetWindowTextW(GetDlgItem(window,kMatrixSequenceSummaryId),
        state.values.matrixSequenceSummary.c_str());
    SetWindowTextW(GetDlgItem(window, kStatusId), status.empty()
        ? GetString(UIStringKey::Ready).data() : status.c_str());
    if (state.previewDirty.IsDirty())
    {
        const HWND preview = GetDlgItem(window, kPreviewSurfaceId);
        InvalidateRect(preview, nullptr, FALSE);
        (void)state.previewDirty.Consume();
    }
}

void PresentTransitionPlaybackFrame(HWND window, PageState& state)
{
    const double percent = state.transitionPlayback.Progress() * 100.0;
    const int sliderPosition = static_cast<int>(std::lround(percent));
    state.populating = true;
    SetNumber(GetDlgItem(window, kTransitionProgressId), percent, 3);
    SendDlgItemMessageW(window, kTransitionProgressSliderId, TBM_SETPOS,
        TRUE, sliderPosition);
    state.populating = false;
    state.values.transitionProgress = percent;
    state.previewDirty.Mark(Workflow::PreviewDirtyReason::TransitionTime);
    std::wstring status;
    if (state.callback)
        state.callback(WorkflowProjectionPageEvent::PreviewStateChanged,
            state.context, state.values, status, state.callbackContext);
    SetWindowTextW(GetDlgItem(window, kStatusId), status.empty()
        ? GetString(UIStringKey::Ready).data() : status.c_str());
    if (state.previewDirty.IsDirty())
    {
        const HWND preview = GetDlgItem(window, kPreviewSurfaceId);
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
        RecordT2Invalidation(preview, state.values.transitionProgress);
#endif
        InvalidateRect(preview, nullptr, FALSE);
        (void)state.previewDirty.Consume();
    }
}

void PresentAnimationPlaybackFrame(HWND window, PageState& state)
{
    const int percent = static_cast<int>(std::lround(
        state.animationPlayback.Progress() * 100.0));
    state.populating = true;
    SetDlgItemInt(window, kPreviewProgressId, percent, FALSE);
    SendDlgItemMessageW(window, kPreviewSliderId, TBM_SETPOS, TRUE, percent);
    state.populating = false;
    state.values.previewProgress = percent;
    state.values.previewTemporalContext = state.animationPlayback.EvaluationContext();
    std::wstring status;
    if (state.callback)
        state.callback(WorkflowProjectionPageEvent::PreviewStateChanged,
            state.context, state.values, status, state.callbackContext);
    SetWindowTextW(GetDlgItem(window, kStatusId), status.empty()
        ? GetString(UIStringKey::Ready).data() : status.c_str());
    InvalidateRect(GetDlgItem(window, kPreviewSurfaceId), nullptr, FALSE);
    InvalidateRect(GetDlgItem(window, kWorkflowCurveEditorId), nullptr, FALSE);
}

void DrawIntegralParameterTrack(const DRAWITEMSTRUCT& item, PageState& state)
{
    RECT rect = item.rcItem;
    HBRUSH brush = CreateSolidBrush(Workflow::WorkspaceUI::Current::Input);
    FillRect(item.hDC, &rect, brush);
    DeleteObject(brush);
    brush = CreateSolidBrush(Workflow::WorkspaceUI::Current::ControlBorder);
    FrameRect(item.hDC, &rect, brush);
    DeleteObject(brush);

    HWND window = GetParent(item.hwndItem);
    const auto displayRange = IntegralTrackRange(window);
    const auto relation = ResolveFunctionDocumentRelation(
        state.values.functionDocument);
    if (!displayRange || !relation.valid) return;

    const double left = static_cast<double>(rect.left + Scale(window, 12));
    const double right = static_cast<double>((std::max)(
        rect.right - Scale(window, 12), rect.left + Scale(window, 13)));
    const int axisY = (rect.top + rect.bottom) / 2;
    HPEN pen = CreatePen(PS_SOLID, 1, Workflow::WorkspaceUI::Current::ControlBorder);
    HGDIOBJ previousPen = SelectObject(item.hDC, pen);
    MoveToEx(item.hDC, static_cast<int>(std::lround(left)), axisY, nullptr);
    LineTo(item.hDC, static_cast<int>(std::lround(right)), axisY);
    SelectObject(item.hDC, previousPen);
    DeleteObject(pen);

    const auto decomposition = Mathematics::DecomposeIntegral(
        relation.relation, {state.values.functionAnalysis.integralA,
            state.values.functionAnalysis.integralB,
            state.values.functionAnalysis.integralDecompositionMode,
            state.values.functionAnalysis.integralManualSplitPoints});
    if (!decomposition.valid) return;

    for (const auto& interval : decomposition.track.intervals)
    {
        const auto a = Mathematics::MapParameterToScreen(*displayRange,
            interval.start, left, right);
        const auto b = Mathematics::MapParameterToScreen(*displayRange,
            interval.end, left, right);
        if (!a || !b) continue;
        COLORREF color = Workflow::WorkspaceUI::Current::SecondaryText;
        if (interval.result.kind == Mathematics::IntegralResultKind::Finite)
            color = interval.result.value < 0.0 ?
                Workflow::WorkspaceUI::Current::Error : Workflow::WorkspaceUI::Current::Accent;
        pen = CreatePen(PS_SOLID, Scale(window, 5), color);
        previousPen = SelectObject(item.hDC, pen);
        MoveToEx(item.hDC, static_cast<int>(std::lround(*a)), axisY, nullptr);
        LineTo(item.hDC, static_cast<int>(std::lround(*b)), axisY);
        SelectObject(item.hDC, previousPen);
        DeleteObject(pen);
    }

    for (const auto& marker : decomposition.track.markers)
    {
        const auto x = Mathematics::MapParameterToScreen(*displayRange,
            marker.value, left, right);
        if (!x) continue;
        const COLORREF color = marker.kind ==
            Mathematics::ParameterMarkerKind::ManualSplit ?
            Workflow::WorkspaceUI::Current::Accent :
            Workflow::WorkspaceUI::Current::SecondaryText;
        pen = CreatePen(marker.kind ==
            Mathematics::ParameterMarkerKind::ManualSplit ? PS_SOLID : PS_DOT,
            1, color);
        previousPen = SelectObject(item.hDC, pen);
        MoveToEx(item.hDC, static_cast<int>(std::lround(*x)),
            rect.top + Scale(window, 5), nullptr);
        LineTo(item.hDC, static_cast<int>(std::lround(*x)),
            rect.bottom - Scale(window, 5));
        SelectObject(item.hDC, previousPen);
        DeleteObject(pen);
    }

    for (const auto& handle : decomposition.track.handles)
    {
        const auto x = Mathematics::MapParameterToScreen(*displayRange,
            handle.value, left, right);
        if (!x) continue;
        const bool startHandle = handle.role ==
            Mathematics::ParameterHandleRole::Start;
        const COLORREF color = startHandle ? Workflow::WorkspaceUI::Current::Accent :
            Workflow::WorkspaceUI::Current::Error;
        const bool selected = state.parameterTrackDragHandle ==
            (startHandle ? 1 : 2);
        pen = CreatePen(PS_SOLID, Scale(window, selected ? 3 : 2), color);
        previousPen = SelectObject(item.hDC, pen);
        const int pixelX = static_cast<int>(std::lround(*x));
        MoveToEx(item.hDC, pixelX, rect.top + Scale(window, 3), nullptr);
        LineTo(item.hDC, pixelX, rect.bottom - Scale(window, 3));
        SelectObject(item.hDC, previousPen);
        DeleteObject(pen);
        SetBkMode(item.hDC, TRANSPARENT);
        SetTextColor(item.hDC, color);
        RECT label{pixelX - Scale(window, 8), rect.top,
            pixelX + Scale(window, 8), axisY};
        DrawTextW(item.hDC, startHandle ? L"A" : L"B", 1, &label,
            DT_CENTER | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
    }
}

void DrawDarkButton(const DRAWITEMSTRUCT& item)
{
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    const bool hovered = (item.itemState & ODS_HOTLIGHT) != 0;
    const bool semanticToggle = GetPropW(item.hwndItem,
        kSemanticToggleProperty) != nullptr;
    const COLORREF fill = pressed ? Workflow::WorkspaceUI::Current::Pressed :
        hovered ? Workflow::WorkspaceUI::Current::Hover :
        Workflow::WorkspaceUI::Current::ControlBackground;
    const COLORREF border = (item.itemState & ODS_FOCUS) ? kAccentColor :
        RGB(78, 85, 99);
        const bool colorSwatch = item.CtlID == kPrimaryColorId ||
        item.CtlID == kBorderColorId || item.CtlID == kAxisColorId ||
        item.CtlID == kDistributionCurveColorId ||
        item.CtlID == kKdeCurveColorId || item.CtlID == kAxisLabelColorId ||
        item.CtlID == kAxisTitleColorId || item.CtlID == kPositiveBarColorId ||
        item.CtlID == kNegativeBarColorId || item.CtlID == kBoxFillColorId ||
        item.CtlID == kBoxBorderColorId || item.CtlID == kBoxMedianColorId ||
        item.CtlID == kBoxWhiskerColorId || item.CtlID == kHeatmapLowColorId ||
        item.CtlID == kHeatmapHighColorId ||
        item.CtlID == kHeatmapValueLabelColorId ||
        item.CtlID == kFunctionColorId || item.CtlID == kCurveColorId;
    const PageState* page = State(GetParent(item.hwndItem));
    const bool mixedColor = page && page->values.targetCount > 1 &&
        ((item.CtlID == kPrimaryColorId &&
          (page->values.styleMixedMask & WorkflowPropertyBit(
              WorkflowStyleProperty::PrimaryColor)) != 0) ||
         (item.CtlID == kBorderColorId &&
          (page->values.styleMixedMask & WorkflowPropertyBit(
              WorkflowStyleProperty::BorderColor)) != 0));
    const COLORREF toggleBackground = disabled ? kBackgroundColor :
        pressed || hovered ? fill : kBackgroundColor;
    HBRUSH brush = CreateSolidBrush((item.CtlID == kAnimationEnabledId ||
        semanticToggle) ? toggleBackground : fill);
    FillRect(item.hDC, &item.rcItem, brush);
    DeleteObject(brush);
    wchar_t text[256]{};
    GetWindowTextW(item.hwndItem, text, static_cast<int>(std::size(text)));
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, disabled ? kDisabledTextColor : kNormalTextColor);
    RECT textRect = item.rcItem;
    if (colorSwatch && mixedColor)
    {
        brush = CreateSolidBrush(border);
        FrameRect(item.hDC, &item.rcItem, brush);
        DeleteObject(brush);
        DrawTextW(item.hDC, Tr(L"Mixed", L"混合"), -1, &textRect,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
    else if (colorSwatch)
    {
        std::uint32_t color = 0;
        if (page)
        {
            if (item.CtlID == kPrimaryColorId) color = page->values.primaryColor;
            else if (item.CtlID == kBorderColorId) color = page->values.borderColor;
            else if (item.CtlID == kAxisColorId) color = page->values.axisColor;
            else if (item.CtlID == kDistributionCurveColorId)
                color = page->values.distributionCurveColor;
            else if (item.CtlID == kKdeCurveColorId) color = page->values.kdeCurveColor;
            else if (item.CtlID == kAxisLabelColorId) color = page->values.axisLabelColor;
            else if (item.CtlID == kAxisTitleColorId) color = page->values.axisTitleColor;
            else if (item.CtlID == kPositiveBarColorId) color = page->values.positiveBarColor;
            else if (item.CtlID == kNegativeBarColorId) color = page->values.negativeBarColor;
            else if (item.CtlID == kBoxFillColorId) color = page->values.boxFillColor;
            else if (item.CtlID == kBoxBorderColorId) color = page->values.boxBorderColor;
            else if (item.CtlID == kBoxMedianColorId) color = page->values.boxMedianColor;
            else if (item.CtlID == kBoxWhiskerColorId) color = page->values.boxWhiskerColor;
            else if (item.CtlID == kHeatmapLowColorId) color = page->values.heatmapLowColor;
            else if (item.CtlID == kHeatmapHighColorId) color = page->values.heatmapHighColor;
            else if (item.CtlID == kFunctionColorId) color = page->values.functionColor;
            else if (item.CtlID == kCurveColorId) color = page->values.curveColor;
            else color = page->values.heatmapValueLabelColor;
        }
        RECT swatch = item.rcItem;
        const int inset = 4;
        swatch.left += inset; swatch.top += inset;
        swatch.right = (std::min)(swatch.right - inset, swatch.left + 30);
        swatch.bottom -= inset;
        brush = CreateSolidBrush(ColorRefFromTypedColor(color));
        FillRect(item.hDC, &swatch, brush);
        DeleteObject(brush);
        RECT valueRect = item.rcItem;
        valueRect.left = swatch.right + 8;
        const std::wstring value = ColorText(color);
        DrawTextW(item.hDC, value.c_str(), -1, &valueRect,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        brush = CreateSolidBrush(border);
        FrameRect(item.hDC, &item.rcItem, brush);
        DeleteObject(brush);
    }
    else if (item.CtlID == kAnimationEnabledId || semanticToggle)
    {
        const int size = (std::min)(static_cast<int>(
            item.rcItem.bottom - item.rcItem.top) - 6, 18);
        RECT box{item.rcItem.left + 2,
            item.rcItem.top + (item.rcItem.bottom - item.rcItem.top - size) / 2,
            item.rcItem.left + 2 + size,
            item.rcItem.top + (item.rcItem.bottom - item.rcItem.top - size) / 2 + size};
        brush = CreateSolidBrush(kInputColor);
        FillRect(item.hDC, &box, brush);
        DeleteObject(brush);
        brush = CreateSolidBrush(border);
        FrameRect(item.hDC, &box, brush);
        DeleteObject(brush);
        const PageState* page = State(GetParent(item.hwndItem));
        const bool checked = page && SemanticToggleChecked(*page,
            static_cast<int>(item.CtlID));
        if (checked)
        {
            HPEN pen = CreatePen(PS_SOLID, 2, kAccentColor);
            const HGDIOBJ old = SelectObject(item.hDC, pen);
            MoveToEx(item.hDC, box.left + 4, box.top + size / 2, nullptr);
            LineTo(item.hDC, box.left + size / 2 - 1, box.bottom - 4);
            LineTo(item.hDC, box.right - 3, box.top + 3);
            SelectObject(item.hDC, old);
            DeleteObject(pen);
        }
        textRect.left = box.right + 8;
        DrawTextW(item.hDC, text, -1, &textRect,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        if ((item.itemState & ODS_FOCUS) != 0 && !disabled)
        {
            RECT focus = item.rcItem;
            InflateRect(&focus, -2, -2);
            DrawFocusRect(item.hDC, &focus);
        }
    }
    else
    {
        brush = CreateSolidBrush(border);
        FrameRect(item.hDC, &item.rcItem, brush);
        DeleteObject(brush);
        DrawTextW(item.hDC, text, -1, &textRect,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
}

void DrawDarkComboItem(const DRAWITEMSTRUCT& item)
{
    const bool selected = (item.itemState & ODS_SELECTED) != 0;
    HBRUSH brush = CreateSolidBrush(selected ?
        Workflow::WorkspaceUI::Current::Selected : kInputColor);
    FillRect(item.hDC, &item.rcItem, brush);
    DeleteObject(brush);
    if (item.itemID == static_cast<UINT>(-1)) return;
    wchar_t text[256]{};
    SendMessageW(item.hwndItem, CB_GETLBTEXT, item.itemID,
        reinterpret_cast<LPARAM>(text));
    RECT textRect = item.rcItem;
    textRect.left += 7;
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, IsWindowEnabled(item.hwndItem) ?
        kNormalTextColor : kDisabledTextColor);
    DrawTextW(item.hDC, text, -1, &textRect,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

void Apply(HWND window, PageState& state)
{
    // Re-resolve at the action boundary. A graph rewire while this tab is open
    // must fail closed rather than applying to a stale owner.
    state.model = Workflow::BuildWorkflowProjectionPageModel(state.context,
        *state.store, state.runtime->Graph());
    if (!state.model.CanMutate())
    {
        Populate(window, state);
        return;
    }
    if (IsTargetSelectorPage(state))
    {
        auto& selection = g_targetSelections[state.model.requestedNodeId];
        selection.Reconcile(state.model.canonicalVisualTargets);
        state.values.candidateTargetCount = selection.Candidates().size();
        state.values.selectedTargetNodeIds = selection.Selected();
    }
    std::wstring status;
    WorkflowProjectionPageValues values = state.values;
    if (!ReadValues(window, state, values, status) || !state.callback)
    {
        SetWindowTextW(GetDlgItem(window, kStatusId), status.empty()
            ? Tr(L"Unable to apply the Workflow draft.",
                L"無法套用工作流程草稿。") : status.c_str());
        return;
    }
    const bool history = BeginWorkflowHostedMutation("Apply hosted editor");
    if (!state.callback(WorkflowProjectionPageEvent::Apply, state.context,
            values, status, state.callbackContext))
    {
        if (history) CancelWorkflowHostedMutation();
        const std::wstring message = status.empty()
            ? L"Unable to apply the Workflow draft." : status;
        SetWindowTextW(GetDlgItem(window, kStatusId), message.c_str());
        return;
    }
    if (history) (void)CommitWorkflowHostedMutation();
    if (state.context.editorTarget == Workflow::EditorTarget::Function &&
        state.context.activeNodeId)
        g_functionAnalysisStates[*state.context.activeNodeId] =
            values.functionAnalysis;
    Populate(window, state);
    SetWindowTextW(GetDlgItem(window, kStatusId),
        Tr(L"Applied to Workflow Draft", L"已套用至工作流程草稿"));
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    PageState* state = State(window);
    switch (message)
    {
    case WM_NCCREATE:
    {
        auto* created = new PageState;
        SetWindowLongPtrW(window, GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(created));
        return TRUE;
    }
    case WM_CREATE:
        state = State(window);
        state->font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        state->background = CreateSolidBrush(kBackgroundColor);
        state->input = CreateSolidBrush(kInputColor);
        return 0;
    case WM_SIZE:
        if (state) Layout(window, *state);
        return 0;
    case WM_DPICHANGED:
        if (state) Layout(window, *state);
        return 0;
    case WM_HSCROLL:
        if (state && reinterpret_cast<HWND>(lParam) ==
            GetDlgItem(window, kTransitionFluiditySliderId))
        {
            const int position = static_cast<int>(SendDlgItemMessageW(window,
                kTransitionFluiditySliderId, TBM_GETPOS, 0, 0));
            state->populating = true;
            SetDlgItemInt(window, kTransitionFluidityId, position, FALSE);
            state->populating = false;
            state->values.transitionFluidity = position;
            state->previewDirty.Mark(Workflow::PreviewDirtyReason::Visual);
            UpdateDraftPreview(window, *state);
            return 0;
        }
        if (state && reinterpret_cast<HWND>(lParam) ==
            GetDlgItem(window, kTransitionProgressSliderId))
        {
            const int position = static_cast<int>(SendDlgItemMessageW(window,
                kTransitionProgressSliderId, TBM_GETPOS, 0, 0));
            state->populating = true;
            SetDlgItemInt(window, kTransitionProgressId, position, FALSE);
            state->populating = false;
            state->values.transitionProgress = position;
            state->transitionPlayback.SetProgress(
                NormalizedProgress::FromPercent(position).value);
            state->previewDirty.Mark(
                Workflow::PreviewDirtyReason::TransitionTime);
            UpdateDraftPreview(window, *state);
            return 0;
        }
        if (state && reinterpret_cast<HWND>(lParam) ==
            GetDlgItem(window, kFunctionMotionSliderId))
        {
            const int position = static_cast<int>(SendDlgItemMessageW(window,
                kFunctionMotionSliderId, TBM_GETPOS, 0, 0));
            state->populating = true;
            SetDlgItemInt(window, kFunctionMotionProgressId, position, FALSE);
            state->populating = false;
            state->values.functionAnalysis.animationProgress =
                NormalizedProgress::FromPercent(position).value;
            UpdateFunctionAnalysis(window, *state);
            return 0;
        }
        if (state && reinterpret_cast<HWND>(lParam) ==
            GetDlgItem(window, kPreviewSliderId))
        {
            if (state->values.animationTemporalSource !=
                Workflow::TemporalSource::InternalPlayback) return 0;
            state->animationPlayback.Stop();
            KillTimer(window, kAnimationPlaybackTimerId);
            const int position = static_cast<int>(SendDlgItemMessageW(window,
                kPreviewSliderId, TBM_GETPOS, 0, 0));
            state->populating = true;
            SetDlgItemInt(window, kPreviewProgressId, position, FALSE);
            state->populating = false;
            state->values.previewProgress = position;
            state->animationPlayback.SetProgress(
                NormalizedProgress::FromPercent(position).value);
            UpdateAnimationPreview(window, *state, true);
            return 0;
        }
        break;
    case WM_VSCROLL:
        if (state && lParam == 0)
        {
            SCROLLINFO info{sizeof(info), SIF_ALL};
            GetScrollInfo(window, SB_VERT, &info);
            int position = state->scrollOffset;
            switch (LOWORD(wParam))
            {
            case SB_LINEUP: position -= Scale(window, 32); break;
            case SB_LINEDOWN: position += Scale(window, 32); break;
            case SB_PAGEUP: position -= static_cast<int>(info.nPage); break;
            case SB_PAGEDOWN: position += static_cast<int>(info.nPage); break;
            case SB_THUMBPOSITION:
            case SB_THUMBTRACK: position = info.nTrackPos; break;
            default: return 0;
            }
            state->scrollOffset = (std::clamp)(position, 0,
                (std::max)(state->contentHeight - static_cast<int>(info.nPage), 0));
            Layout(window, *state);
            return 0;
        }
        break;
    case WM_MOUSEWHEEL:
        if (state)
        {
            RECT client{};
            GetClientRect(window, &client);
            const int maximum = (std::max)(state->contentHeight -
                static_cast<int>(client.bottom), 0);
            state->scrollOffset = (std::clamp)(state->scrollOffset -
                GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA * Scale(window, 56),
                0, maximum);
            Layout(window, *state);
            return 0;
        }
        break;
    case kNaturalFunctionEditorChangedMessage:
        if (state && !state->populating &&
            state->context.editorTarget == Workflow::EditorTarget::Function &&
            reinterpret_cast<HWND>(wParam) == state->functionSurface)
        {
            FunctionEditorDocument document;
            if (CollectNaturalFunctionEditorSurface(state->functionSurface,
                document))
            {
                state->values.functionDocument = std::move(document);
                state->values.functionExpression =
                    state->values.functionDocument.expression;
                UpdateDraftPreview(window, *state);
            }
            Layout(window, *state);
            return 0;
        }
        break;
    case WM_COMMAND:
    {
        if (!state) break;
        if (LOWORD(wParam) == kDatasetTabStripId &&
            HIWORD(wParam) == STN_CLICKED)
        {
            HWND strip = GetDlgItem(window, kDatasetTabStripId);
            RECT bounds{}; GetClientRect(strip, &bounds);
            POINT point{}; GetCursorPos(&point); ScreenToClient(strip, &point);
            const int arrowWidth = Scale(window, 26);
            const int tabWidth = Scale(window, 112);
            const int visibleWidth = (std::max)(
                static_cast<int>(bounds.right) - arrowWidth * 2, 1);
            const int maximum = (std::max)(static_cast<int>(
                state->values.datasetPresentationViews.size()) * tabWidth -
                visibleWidth, 0);
            if (point.x < arrowWidth)
                state->datasetTabScroll = (std::max)(0,
                    state->datasetTabScroll - tabWidth);
            else if (point.x >= bounds.right - arrowWidth)
                state->datasetTabScroll = (std::min)(maximum,
                    state->datasetTabScroll + tabWidth);
            else
            {
                const int index = (point.x - arrowWidth +
                    state->datasetTabScroll) / tabWidth;
                if (index >= 0 && static_cast<std::size_t>(index) <
                        state->values.datasetPresentationViews.size())
                {
                    const auto requestedIdentity = state->values.
                        datasetPresentationViews[static_cast<std::size_t>(index)].
                        stableIdentity;
                    if (state->values.datasetViewTransitionActive)
                    {
                        state->queuedDatasetTabIdentity = requestedIdentity;
                        return 0;
                    }
                    const auto sourceMapping =
                        state->values.datasetChartMapping;
                    const auto& identity = requestedIdentity;
                    if (state->values.datasetChartMapping.tabType ==
                        DataModel::DatasetTabType::DataView)
                        state->values.datasetChartMapping.
                            activeDataViewIdentity = identity;
                    else
                    {
                        state->values.datasetChartMapping.activeSeriesIdentity =
                            identity;
                        state->values.datasetPresentationView.
                            activeSeriesIdentity = identity;
                    }
                    SendDlgItemMessageW(window, kDatasetPresentationViewId,
                        CB_SETCURSEL, index, 0);
                    const auto& destination = state->values.datasetChartMapping;
                    const bool changed = sourceMapping.activeDataViewIdentity !=
                            destination.activeDataViewIdentity ||
                        sourceMapping.activeSeriesIdentity !=
                            destination.activeSeriesIdentity;
                    state->values.datasetViewTransitionActive = changed &&
                        destination.dataViewTransitionEffect !=
                            DataModel::DatasetViewTransitionEffect::None &&
                        destination.dataViewTransitionDurationMilliseconds > 0;
                    state->values.datasetViewTransitionSourceMapping =
                        sourceMapping;
                    state->values.datasetViewTransitionElapsedMilliseconds = 0.0;
                    if (state->values.datasetViewTransitionActive)
                    {
                        state->datasetViewTransitionStart =
                            std::chrono::steady_clock::now();
                        SetTimer(window, kDatasetViewPlaybackTimerId, 8, nullptr);
                    }
                    else KillTimer(window, kDatasetViewPlaybackTimerId);
                    UpdateDraftPreview(window, *state);
                }
            }
            InvalidateRect(strip, nullptr, FALSE);
            return 0;
        }
        if ((state->context.editorTarget == Workflow::EditorTarget::Chart ||
             state->context.editorTarget == Workflow::EditorTarget::Style ||
             state->context.editorTarget == Workflow::EditorTarget::Analysis ||
             state->context.editorTarget == Workflow::EditorTarget::Animation) &&
            HIWORD(wParam) == STN_CLICKED &&
            LOWORD(wParam) >= kSectionLabelBaseId &&
            LOWORD(wParam) < kSectionLabelBaseId + 16)
        {
            const int ordinal = LOWORD(wParam) - kSectionLabelBaseId;
            const bool collapsed = state->collapsedSections.Toggle(ordinal);
            if (state->context.activeNodeId)
                g_collapsedProjectionSections[{
                    *state->context.activeNodeId,
                    state->context.editorTarget}] = state->collapsedSections;
            UpdateContextualControls(window, *state);
            ApplyCollapsedSectionVisibility(*state);
            Layout(window, *state);
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        bool semanticToggleActivated = false;
        if (HIWORD(wParam) == BN_CLICKED)
        {
            HWND sender = reinterpret_cast<HWND>(lParam);
            if (sender && GetPropW(sender, kSemanticToggleProperty))
                semanticToggleActivated = ActivateTypedSemanticToggle(
                    *state, sender);
        }
        if (LOWORD(wParam) == kApplyId && HIWORD(wParam) == BN_CLICKED)
        {
            Apply(window, *state);
            return 0;
        }
        if (state->context.editorTarget == Workflow::EditorTarget::Transition &&
            HIWORD(wParam) == BN_CLICKED &&
            (LOWORD(wParam) == kTransitionPlayId ||
             LOWORD(wParam) == kTransitionStopId))
        {
            if (LOWORD(wParam) == kTransitionStopId)
            {
                state->transitionPlayback.Stop();
                KillTimer(window, kTransitionPlaybackTimerId);
                return 0;
            }
            WorkflowProjectionPageValues draft = state->values;
            std::wstring error;
            if (!ReadValues(window, *state, draft, error))
            {
                SetWindowTextW(GetDlgItem(window, kStatusId), error.c_str());
                return 0;
            }
            state->values = draft;
            state->transitionPlayback.SetProgress(
                NormalizedProgress::FromPercent(
                    draft.transitionProgress).value);
            state->transitionPlayback.SetDurationSeconds(
                draft.transitionPreviewDuration);
            const double before = state->transitionPlayback.Progress();
            state->transitionPlayback.Play();
            if (state->transitionPlayback.Progress() != before)
                PresentTransitionPlaybackFrame(window, *state);
            state->transitionPlaybackTick = GetTickCount64();
            SetTimer(window, kTransitionPlaybackTimerId, 17, nullptr);
            return 0;
        }
        if (state->context.editorTarget == Workflow::EditorTarget::Animation &&
            HIWORD(wParam) == BN_CLICKED &&
            (LOWORD(wParam) == kAnimationPlayId ||
             LOWORD(wParam) == kAnimationStopId))
        {
            if (LOWORD(wParam) == kAnimationStopId)
            {
                state->animationPlayback.Stop();
                KillTimer(window, kAnimationPlaybackTimerId);
                return 0;
            }
            WorkflowProjectionPageValues draft = state->values;
            std::wstring error;
            if (!ReadValues(window, *state, draft, error))
            {
                SetWindowTextW(GetDlgItem(window, kStatusId), error.c_str());
                return 0;
            }
            if (draft.animationTemporalSource !=
                Workflow::TemporalSource::InternalPlayback) return 0;
            state->values = draft;
            state->animationPlayback.SetProgress(
                draft.previewTemporalContext.normalizedProgress);
            state->animationPlayback.SetDurationSeconds(
                draft.animationPreviewDuration);
            const double before = state->animationPlayback.Progress();
            state->animationPlayback.Play();
            if (state->animationPlayback.Progress() != before)
                PresentAnimationPlaybackFrame(window, *state);
            state->animationPlaybackTick = GetTickCount64();
            SetTimer(window, kAnimationPlaybackTimerId, 17, nullptr);
            return 0;
        }
        const int commandId = LOWORD(wParam);
        if (HIWORD(wParam) == BN_CLICKED && IsTargetSelectorPage(*state) &&
            (commandId == kTargetSelectAllId ||
             commandId == kTargetDeselectAllId ||
             (commandId >= kTargetSelectorBaseId &&
              commandId < kTargetSelectorBaseId + static_cast<int>(
                  state->model.canonicalVisualTargets.size()))))
        {
            auto& selection = g_targetSelections[state->model.requestedNodeId];
            selection.Reconcile(state->model.canonicalVisualTargets);
            if (commandId == kTargetSelectAllId) selection.SelectAll();
            else if (commandId == kTargetDeselectAllId) selection.DeselectAll();
            else
            {
                const std::size_t index = static_cast<std::size_t>(
                    commandId - kTargetSelectorBaseId);
                const Workflow::NodeId& target =
                    state->model.canonicalVisualTargets[index];
                (void)selection.SetSelected(target,
                    !selection.IsSelected(target));
            }
            Populate(window, *state);
            return 0;
        }
        if (LOWORD(wParam) == kNavigateOwnerId && HIWORD(wParam) == BN_CLICKED &&
            state->model.canonicalVisualOwner)
        {
            OpenOrActivateWorkflowWorkspaceTab(*state->model.canonicalVisualOwner,
                Workflow::EditorTarget::Chart);
            return 0;
        }
        if (LOWORD(wParam) == kNavigateDataId && HIWORD(wParam) == BN_CLICKED &&
            state->model.relatedDataNode)
        {
            OpenOrActivateWorkflowWorkspaceTab(*state->model.relatedDataNode,
                Workflow::EditorTarget::Data);
            return 0;
        }
        if (LOWORD(wParam) == kImportDataId && HIWORD(wParam) == BN_CLICKED)
        {
            std::wstring status;
            WorkflowProjectionPageValues ignored = state->values;
            const bool history = BeginWorkflowHostedMutation(
                "Import Workflow Dataset");
            if (state->callback && state->callback(
                WorkflowProjectionPageEvent::ImportData, state->context,
                ignored, status, state->callbackContext))
            {
                if (history) (void)CommitWorkflowHostedMutation();
                Populate(window, *state);
            }
            else
            {
                if (history) CancelWorkflowHostedMutation();
                if (!status.empty())
                    SetWindowTextW(GetDlgItem(window, kStatusId), status.c_str());
            }
            return 0;
        }
        if (LOWORD(wParam) == kDatasetOperationsId &&
            HIWORD(wParam) == BN_CLICKED)
        {
            std::wstring status;
            WorkflowProjectionPageValues ignored = state->values;
            const bool history = BeginWorkflowHostedMutation(
                "Edit Workflow Dataset Operations");
            if (state->callback && state->callback(
                WorkflowProjectionPageEvent::EditDataOperations,
                state->context, ignored, status, state->callbackContext))
            {
                if (history) (void)CommitWorkflowHostedMutation();
                Populate(window, *state);
            }
            else
            {
                if (history) CancelWorkflowHostedMutation();
                if (!status.empty()) SetWindowTextW(
                    GetDlgItem(window, kStatusId), status.c_str());
            }
            return 0;
        }
        if (LOWORD(wParam) == kResetAxisLayoutId &&
            HIWORD(wParam) == BN_CLICKED)
        {
            state->values.xAxisPosition = 0;
            state->values.yAxisPosition = 0;
            state->values.xAxisCustomValue = 0.0;
            state->values.yAxisCustomValue = 0.0;
            state->values.axisTitlePosition = 0;
            Populate(window, *state);
            UpdateDraftPreview(window, *state);
            return 0;
        }
        if(LOWORD(wParam)==kMatrixImageBrowseId&&HIWORD(wParam)==BN_CLICKED)
        {
            wchar_t path[32768]{};
            wcsncpy_s(path,state->values.matrixImagePath.c_str(),_TRUNCATE);
            const wchar_t filter[]=
                L"Image Files (*.png;*.jpg;*.jpeg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0"
                L"All Files (*.*)\0*.*\0\0";
            OPENFILENAMEW picker{sizeof(picker)};
            picker.hwndOwner=window; picker.lpstrFilter=filter;
            picker.lpstrFile=path; picker.nMaxFile=static_cast<DWORD>(std::size(path));
            picker.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;
            if(GetOpenFileNameW(&picker))
            {
                state->values.matrixImagePath=path;
                SetWindowTextW(GetDlgItem(window,kMatrixImagePathId),path);
                UpdateDraftPreview(window,*state);
            }
            return 0;
        }
        if (LOWORD(wParam) == kBackgroundImageBrowseId &&
            HIWORD(wParam) == BN_CLICKED)
        {
            wchar_t path[32768]{};
            wcsncpy_s(path, state->values.backgroundImagePath.c_str(),
                _TRUNCATE);
            const wchar_t filter[] =
                L"Image Files (*.png;*.jpg;*.jpeg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0"
                L"PNG Files (*.png)\0*.png\0"
                L"JPEG Files (*.jpg;*.jpeg)\0*.jpg;*.jpeg\0"
                L"BMP Files (*.bmp)\0*.bmp\0\0";
            OPENFILENAMEW picker{sizeof(picker)};
            picker.hwndOwner = window;
            picker.lpstrFilter = filter;
            picker.lpstrFile = path;
            picker.nMaxFile = static_cast<DWORD>(std::size(path));
            picker.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
            const bool accepted = GetOpenFileNameW(&picker) != FALSE;
            if (Workflow::WorkspaceUI::ApplyBackgroundImageSelection(
                state->values.backgroundImagePath,
                state->values.backgroundImageEnabled, path, accepted))
            {
                SetWindowTextW(GetDlgItem(window, kBackgroundImagePathId),
                    state->values.backgroundImagePath.c_str());
                InvalidateRect(GetDlgItem(window, kBackgroundImageEnabledId),
                    nullptr, FALSE);
                UpdateContextualControls(window, *state);
                Layout(window, *state);
                UpdateDraftPreview(window, *state);
            }
            return 0;
        }
        if (LOWORD(wParam) == kXModeId && HIWORD(wParam) == CBN_SELCHANGE)
        {
            state->values.xMode = static_cast<int>(SendDlgItemMessageW(window,
                kXModeId, CB_GETCURSEL, 0, 0));
            UpdateContextualControls(window, *state);
            Layout(window, *state);
            return 0;
        }
        if (LOWORD(wParam) == kChartTypeId && HIWORD(wParam) == CBN_SELCHANGE)
        {
            const int selection = static_cast<int>(SendDlgItemMessageW(window,
                kChartTypeId, CB_GETCURSEL, 0, 0));
            ChartType type = ChartType::Bar;
            if (TryGetSupportedChartType(selection, type))
            {
                state->model.chartType = type;
                state->model.controls = Workflow::ProjectionControlsFor(
                    Workflow::EditorTarget::Chart, type);
                state->values.chartType = selection;
                UpdateContextualControls(window, *state);
                UpdateContextDescription(window, *state);
                Layout(window, *state);
                UpdateDraftPreview(window, *state);
            }
            return 0;
        }
        if (state->context.editorTarget == Workflow::EditorTarget::Chart &&
            HIWORD(wParam) == CBN_SELCHANGE &&
            (LOWORD(wParam) == kDatasetAnalysisSourceId ||
             LOWORD(wParam) == kDatasetMappingModeId ||
             LOWORD(wParam) == kDatasetXColumnId ||
             LOWORD(wParam) == kDatasetYColumnId ||
             LOWORD(wParam) == kDatasetGroupColumnId ||
             LOWORD(wParam) == kDatasetSeriesColumnId ||
             LOWORD(wParam) == kDatasetLegendModeId ||
             LOWORD(wParam) == kDatasetPresentationModeId ||
             LOWORD(wParam) == kDatasetPresentationViewId ||
             LOWORD(wParam) == kDatasetTabTypeId ||
             LOWORD(wParam) == kDatasetViewDimensionId ||
             LOWORD(wParam) == kDatasetViewOrderingId ||
             LOWORD(wParam) == kDatasetMissingKeyId ||
             LOWORD(wParam) == kDatasetViewTransitionId ||
             LOWORD(wParam) == kDatasetViewEasingId ||
             LOWORD(wParam) == kDatasetBarLayoutId ||
             LOWORD(wParam) == kDatasetHistogramModeId))
        {
            const auto sourceSelection = SendDlgItemMessageW(window,
                kDatasetAnalysisSourceId, CB_GETCURSEL, 0, 0);
            if (sourceSelection >= 0 && sourceSelection <= 3)
                state->values.datasetChartMapping.source = static_cast<
                    DataModel::DatasetChartSource>(sourceSelection);
            if (LOWORD(wParam) == kDatasetAnalysisSourceId &&
                state->model.relatedDataNode)
            {
                const auto* resource = state->store->FindDataForNode(
                    *state->model.relatedDataNode);
                if (resource && resource->dataset)
                {
                    const auto resolved = DataModel::ResolveAnalysisData(
                        *resource->dataset, resource->filter,
                        resource->grouping, resource->operations,
                        state->values.datasetChartMapping.source);
                    state->values.datasetColumns = resolved.IsReady()
                        ? resolved.dataset.columns
                        : std::vector<DataModel::DatasetColumn>{};
                    const auto repopulate = [&](int controlId,
                        const std::string& selected, bool optional)
                    {
                        HWND combo = GetDlgItem(window, controlId);
                        SendMessageW(combo, CB_RESETCONTENT, 0, 0);
                        if (optional)
                            SendMessageW(combo, CB_ADDSTRING, 0,
                                reinterpret_cast<LPARAM>(L"Auto / provenance"));
                        int selection = optional ? 0 : -1;
                        for (std::size_t index = 0;
                            index < state->values.datasetColumns.size(); ++index)
                        {
                            const auto& column =
                                state->values.datasetColumns[index];
                            const auto name = Wide(column.displayName.empty()
                                ? column.id : column.displayName);
                            SendMessageW(combo, CB_ADDSTRING, 0,
                                reinterpret_cast<LPARAM>(name.c_str()));
                            if (column.id == selected)
                                selection = static_cast<int>(index) +
                                    (optional ? 1 : 0);
                        }
                        SendMessageW(combo, CB_SETCURSEL, selection, 0);
                    };
                    repopulate(kDatasetXColumnId,
                        state->values.datasetChartMapping.xColumnId.empty()
                            ? state->values.datasetChartMapping.categoryColumnId
                            : state->values.datasetChartMapping.xColumnId,
                        false);
                    repopulate(kDatasetYColumnId,
                        state->values.datasetChartMapping.yColumnId, false);
                    repopulate(kDatasetGroupColumnId,
                        state->values.datasetChartMapping.groupColumnId, true);
                    repopulate(kDatasetSeriesColumnId,
                        state->values.datasetChartMapping.seriesColumnId, true);
                    repopulate(kDatasetViewDimensionId,
                        state->values.datasetChartMapping.
                            dataViewDimensionColumnId, false);
                    PopulateDatasetAdditionalColumns(window, state->values);
                    SetWindowTextW(GetDlgItem(window,
                        kDatasetMappingStatusId), resolved.IsReady()
                        ? L"Select a compatible mapping for this chart source."
                        : Wide(resolved.diagnostic).c_str());
                }
            }
            state->values.datasetChartMapping.mode =
                SendDlgItemMessageW(window, kDatasetMappingModeId,
                    CB_GETCURSEL, 0, 0) == 1
                ? DataModel::DatasetChartMappingMode::Explicit
                : DataModel::DatasetChartMappingMode::Auto;
            if (state->values.datasetChartMapping.mode ==
                DataModel::DatasetChartMappingMode::Explicit)
            {
                const auto x = SendDlgItemMessageW(window,
                    kDatasetXColumnId, CB_GETCURSEL, 0, 0);
                const auto y = SendDlgItemMessageW(window,
                    kDatasetYColumnId, CB_GETCURSEL, 0, 0);
                if (x >= 0 && static_cast<std::size_t>(x) <
                        state->values.datasetColumns.size())
                {
                    const auto& column = state->values.datasetColumns[
                        static_cast<std::size_t>(x)];
                    if (column.valueType == DataModel::DatasetValueType::Numeric)
                    {
                        state->values.datasetChartMapping.xColumnId = column.id;
                        state->values.datasetChartMapping.categoryColumnId.clear();
                    }
                    else
                    {
                        state->values.datasetChartMapping.xColumnId.clear();
                        state->values.datasetChartMapping.categoryColumnId = column.id;
                    }
                }
                if (y >= 0 && static_cast<std::size_t>(y) <
                        state->values.datasetColumns.size())
                    state->values.datasetChartMapping.yColumnId =
                        state->values.datasetColumns[
                            static_cast<std::size_t>(y)].id;
                if (LOWORD(wParam) == kDatasetXColumnId ||
                    LOWORD(wParam) == kDatasetYColumnId)
                    PopulateDatasetAdditionalColumns(window, state->values);
            }
            const auto legendSelection = SendDlgItemMessageW(window,
                kDatasetLegendModeId, CB_GETCURSEL, 0, 0);
            if (legendSelection >= 0 && legendSelection <= 2)
                state->values.datasetChartMapping.legendMode =
                    static_cast<DataModel::DatasetSemanticPresentationMode>(
                        legendSelection);
            const auto presentationSelection = SendDlgItemMessageW(window,
                kDatasetPresentationModeId, CB_GETCURSEL, 0, 0);
            if (presentationSelection >= 0 && presentationSelection <= 2)
                state->values.datasetPresentationView.mode = static_cast<
                    DataModel::DatasetParallelPresentationMode>(
                        presentationSelection);
            const auto tabType = SendDlgItemMessageW(window,
                kDatasetTabTypeId, CB_GETCURSEL, 0, 0);
            if (tabType >= 0 && tabType <= 1)
                state->values.datasetChartMapping.tabType = static_cast<
                    DataModel::DatasetTabType>(tabType);
            const auto ordering = SendDlgItemMessageW(window,
                kDatasetViewOrderingId, CB_GETCURSEL, 0, 0);
            if (ordering >= 0 && ordering <= 1)
                state->values.datasetChartMapping.dataViewOrdering = static_cast<
                    DataModel::DatasetViewOrdering>(ordering);
            const auto missing = SendDlgItemMessageW(window,
                kDatasetMissingKeyId, CB_GETCURSEL, 0, 0);
            if (missing >= 0 && missing <= 1)
                state->values.datasetChartMapping.dataViewMissingKeyPolicy =
                    static_cast<DataModel::DatasetMissingKeyPolicy>(missing);
            const auto transition = SendDlgItemMessageW(window,
                kDatasetViewTransitionId, CB_GETCURSEL, 0, 0);
            if (transition >= 0 && transition <= 3)
                state->values.datasetChartMapping.dataViewTransitionEffect =
                    static_cast<DataModel::DatasetViewTransitionEffect>(transition);
            const auto easing = SendDlgItemMessageW(window,
                kDatasetViewEasingId, CB_GETCURSEL, 0, 0);
            if (easing >= 0 && easing <= 3)
                state->values.datasetChartMapping.dataViewTransitionEasing =
                    static_cast<int>(easing);
            const auto viewSelection = SendDlgItemMessageW(window,
                kDatasetPresentationViewId, CB_GETCURSEL, 0, 0);
            if (viewSelection >= 0 && static_cast<std::size_t>(viewSelection) <
                    state->values.datasetPresentationViews.size())
            {
                const auto& identity = state->values.datasetPresentationViews[
                    static_cast<std::size_t>(viewSelection)].stableIdentity;
                if (state->values.datasetChartMapping.tabType ==
                    DataModel::DatasetTabType::DataView)
                    state->values.datasetChartMapping.activeDataViewIdentity = identity;
                else
                    state->values.datasetPresentationView.activeSeriesIdentity = identity;
            }
            state->values.datasetChartMapping.parallelPresentationMode =
                state->values.datasetPresentationView.mode;
            if (state->values.datasetChartMapping.tabType ==
                DataModel::DatasetTabType::Series)
                state->values.datasetChartMapping.activeSeriesIdentity =
                    state->values.datasetPresentationView.activeSeriesIdentity;
            const auto barLayout = SendDlgItemMessageW(window,
                kDatasetBarLayoutId, CB_GETCURSEL, 0, 0);
            if (barLayout >= 0 && barLayout <= 1)
                state->values.datasetChartMapping.barLayoutMode = static_cast<
                    DataModel::DatasetBarLayoutMode>(barLayout);
            const auto histogramMode = SendDlgItemMessageW(window,
                kDatasetHistogramModeId, CB_GETCURSEL, 0, 0);
            if (histogramMode >= 0 && histogramMode <= 3)
                state->values.datasetChartMapping.histogramMode = static_cast<
                    DataModel::DatasetHistogramMode>(histogramMode);
            if (state->values.datasetChartMapping.histogramMode !=
                    DataModel::DatasetHistogramMode::None)
            {
                state->values.datasetChartMapping.barLayoutMode =
                    DataModel::DatasetBarLayoutMode::Grouped;
                SendDlgItemMessageW(window, kDatasetBarLayoutId,
                    CB_SETCURSEL, 0, 0);
            }
            UpdateContextualControls(window, *state);
            Layout(window, *state);
            UpdateDraftPreview(window, *state);
            return 0;
        }
        if (state->context.editorTarget == Workflow::EditorTarget::Function &&
            !state->populating)
        {
            const int id = LOWORD(wParam);
            const int notification = HIWORD(wParam);
            if (id == kFunctionColorId && notification == BN_CLICKED)
            {
                if (ChooseTypedColor(window, state->values.functionColor,
                    state->values.functionColor))
                {
                    SetWindowTextW(GetDlgItem(window, kFunctionColorId),
                        ColorText(state->values.functionColor).c_str());
                    InvalidateRect(GetDlgItem(window, kFunctionColorId),
                        nullptr, FALSE);
                    UpdateDraftPreview(window, *state);
                }
                return 0;
            }
            const bool motionModeChanged =
                (id == kFunctionPointSourceId &&
                    notification == CBN_SELCHANGE) ||
                (id == kFunctionMotionEasingId &&
                    notification == CBN_SELCHANGE) ||
                (id == kFunctionIntegralMotionId &&
                    notification == BN_CLICKED);
            if (motionModeChanged)
            {
                state->values.functionAnalysis.pointSource =
                    SendDlgItemMessageW(window, kFunctionPointSourceId,
                        CB_GETCURSEL, 0, 0) == 1
                        ? AnalysisParameterSource::Animation
                        : AnalysisParameterSource::Manual;
                UpdateContextualControls(window, *state);
                Layout(window, *state);
                UpdateFunctionAnalysis(window, *state);
                return 0;
            }
            const bool analysisToggle = notification == BN_CLICKED &&
                (id == kFunctionPointEnabledId ||
                 id == kFunctionTangentEnabledId ||
                 id == kFunctionFirstEnabledId ||
                 id == kFunctionSecondEnabledId ||
                 id == kFunctionIntegralEnabledId);
            if (analysisToggle && semanticToggleActivated)
            {
                UpdateContextualControls(window, *state);
                UpdateFunctionAnalysis(window, *state);
                return 0;
            }
            if (notification == EN_CHANGE &&
                (id == kFunctionAnalysisXId || id == kFunctionIntegralAId ||
                 id == kFunctionIntegralBId ||
                 id == kFunctionPointStartId ||
                 id == kFunctionPointEndId ||
                 id == kFunctionMotionProgressId ||
                 id == kFunctionIntegralUpperStartId ||
                 id == kFunctionIntegralUpperEndId ||
                 id == kIntegralManualSplitsId))
            {
                UpdateFunctionAnalysis(window, *state);
                return 0;
            }
            if (notification == CBN_SELCHANGE &&
                id == kIntegralDecompositionModeId)
            {
                UpdateFunctionAnalysis(window, *state);
                return 0;
            }
            const bool changed =
                (notification == EN_CHANGE &&
                 (id == kFunctionXMinId ||
                  id == kFunctionXMaxId || id == kFunctionYMinId ||
                  id == kFunctionYMaxId || id == kFunctionWidthId ||
                  id == kFunctionOpacityId)) ||
                (notification == CBN_SELCHANGE &&
                 id == kFunctionViewportModeId) ||
                (notification == BN_CLICKED && id == kFunctionAsymptotesId);
            if (changed)
            {
                if (id == kFunctionViewportModeId)
                {
                    state->values.functionViewportMode = static_cast<int>(
                        SendDlgItemMessageW(window, kFunctionViewportModeId,
                            CB_GETCURSEL, 0, 0));
                    UpdateContextualControls(window, *state);
                    Layout(window, *state);
                }
                UpdateDraftPreview(window, *state);
                UpdateFunctionAnalysis(window, *state);
                return 0;
            }
        }
        if (state->context.editorTarget ==
                Workflow::EditorTarget::RelationSampling && !state->populating)
        {
            const int id = LOWORD(wParam);
            const int notification = HIWORD(wParam);
            const bool changed =
                (notification == EN_CHANGE &&
                    (id == kRelationSamplingStartId ||
                     id == kRelationSamplingEndId ||
                     id == kRelationSamplingMagnitudeId)) ||
                (notification == CBN_SELCHANGE &&
                    (id == kRelationSamplingModeId ||
                     id == kRelationSamplingEndpointId));
            if (changed)
            {
                if (id == kRelationSamplingModeId)
                {
                    const int mode = static_cast<int>(SendDlgItemMessageW(
                        window, kRelationSamplingModeId, CB_GETCURSEL, 0, 0));
                    if (mode == static_cast<int>(
                        Mathematics::RelationSamplingMode::StepSize))
                        SetNumber(GetDlgItem(window,
                            kRelationSamplingMagnitudeId),
                            state->values.relationSampling.stepSize, 12);
                    else
                        SetDlgItemInt(window, kRelationSamplingMagnitudeId,
                            static_cast<UINT>(state->values.relationSampling.
                                sampleCount), FALSE);
                }
                UpdateDraftPreview(window, *state);
                return 0;
            }
        }
        if (state->context.editorTarget == Workflow::EditorTarget::Transition &&
            !state->populating)
        {
            const int id = LOWORD(wParam);
            const int notification = HIWORD(wParam);
            if (notification == CBN_SELCHANGE &&
                id == kMathAnimationModeId)
            {
                const int requestedValue = SelectedComboItemData(
                    GetDlgItem(window, kMathAnimationModeId));
                const auto requestedMode = Mathematics::
                    MathematicalAnimationModeFromValue(requestedValue);
                if (!requestedMode)
                {
                    SelectComboItemData(GetDlgItem(window,
                        kMathAnimationModeId),
                        state->values.mathematicalAnimationMode);
                    SetWindowTextW(GetDlgItem(window, kStatusId),
                        Tr(L"Mathematical Animation mode is invalid.",
                            L"Mathematical Animation mode is invalid."));
                    return 0;
                }
                if (requestedValue ==
                    state->values.mathematicalAnimationMode) return 0;
                WorkflowProjectionPageValues request = state->values;
                request.mathematicalAnimationMode = requestedValue;
                std::wstring status;
                if (!state->callback || !state->callback(
                        WorkflowProjectionPageEvent::
                            MathematicalAnimationModeChanged,
                        state->context, request, status,
                        state->callbackContext))
                {
                    SelectComboItemData(GetDlgItem(window,
                        kMathAnimationModeId),
                        state->values.mathematicalAnimationMode);
                    SetWindowTextW(GetDlgItem(window, kStatusId),
                        status.c_str());
                    return 0;
                }
                state->values.mathematicalAnimationMode = requestedValue;
                state->scrollOffset = 0;
                Populate(window, *state);
                return 0;
            }
            if (notification == EN_SETFOCUS &&
                (id == kMatrixFunctionExpressionId || id == kMatrixAId ||
                 id == kMatrixBId || id == kMatrixCId || id == kMatrixDId))
            {
                state->activeMathExpressionTarget =
                    id == kMatrixFunctionExpressionId
                        ? MathExpressionTarget::FunctionExpression
                        : id == kMatrixAId ? MathExpressionTarget::Matrix11
                        : id == kMatrixBId ? MathExpressionTarget::Matrix12
                        : id == kMatrixCId ? MathExpressionTarget::Matrix21
                        : MathExpressionTarget::Matrix22;
                RefreshMathPadTarget(window, *state);
                return 0;
            }
            if (notification == BN_CLICKED && id == kMatrixMathPadToggleId)
            {
                state->matrixMathPadVisible = !state->matrixMathPadVisible;
                UpdateContextualControls(window, *state);
                Layout(window, *state);
                return 0;
            }
            if (notification == BN_CLICKED && id >= kMatrixMathPadFirstId &&
                id < kMatrixMathPadFirstId +
                    static_cast<int>(FunctionMathPadButtons().size()))
            {
                ApplySharedMathPadAction(window, *state,
                    FunctionMathPadButtons()[id-kMatrixMathPadFirstId]);
                return 0;
            }
            const bool sequenceSelection = id == kMatrixSequenceListId &&
                notification == LBN_SELCHANGE;
            const bool sequenceAction = notification == BN_CLICKED &&
                (id == kMatrixSequenceAddId || id == kMatrixSequenceDeleteId ||
                 id == kMatrixSequenceDuplicateId || id == kMatrixSequenceUpId ||
                 id == kMatrixSequenceDownId);
            if (sequenceSelection || sequenceAction)
            {
                std::wstring readError;
                if (!ReadValues(window,*state,state->values,readError))
                {
                    SetWindowTextW(GetDlgItem(window,kStatusId),readError.c_str());
                    return 0;
                }
                auto& sequence=state->values.matrixTransformationSequence;
                if (sequenceSelection)
                {
                    const LRESULT selected=SendDlgItemMessageW(window,
                        kMatrixSequenceListId,LB_GETCURSEL,0,0);
                    if(selected!=LB_ERR)
                        state->values.matrixSelectedStepId=static_cast<
                            Mathematics::MatrixTransformationStepId>(
                                SendDlgItemMessageW(window,kMatrixSequenceListId,
                                    LB_GETITEMDATA,selected,0));
                }
                else if(id==kMatrixSequenceAddId)
                {
                    const auto added=Mathematics::AddMatrixTransformationStep(sequence);
                    if(added) state->values.matrixSelectedStepId=added;
                    else SetWindowTextW(GetDlgItem(window,kStatusId),
                        Tr(L"The sequence already has 16 steps.",
                            L"序列已達 16 個步驟。"));
                }
                else if(id==kMatrixSequenceDuplicateId)
                {
                    const auto duplicate=Mathematics::DuplicateMatrixTransformationStep(
                        sequence,state->values.matrixSelectedStepId);
                    if(duplicate) state->values.matrixSelectedStepId=duplicate;
                    else SetWindowTextW(GetDlgItem(window,kStatusId),
                        Tr(L"The selected step cannot be duplicated.",
                            L"無法複製所選步驟。"));
                }
                else if(id==kMatrixSequenceDeleteId)
                {
                    (void)Mathematics::RemoveMatrixTransformationStep(sequence,
                        state->values.matrixSelectedStepId);
                    state->values.matrixSelectedStepId=sequence.steps.empty()?0:
                        sequence.steps.front().id;
                }
                else
                    (void)Mathematics::MoveMatrixTransformationStep(sequence,
                        state->values.matrixSelectedStepId,
                        id==kMatrixSequenceUpId?-1:1);
                if(const auto* step=SelectedMatrixSequenceStep(state->values))
                    LoadMatrixStepFields(state->values,*step);
                RefreshMatrixSequenceSelectionControls(window,*state);
                UpdateDraftPreview(window,*state);
                return 0;
            }
            const bool calculationSelection =
                id == kCalculationSequenceListId &&
                notification == LBN_SELCHANGE;
            if(notification==BN_CLICKED&&id==kCalculationSwapOperandsId)
            {
                if(auto* operation=SelectedCalculationOperation(state->values);
                    operation && Mathematics::SwapManualMatrixCalculationOperands(
                        *operation))
                {
                    RefreshCalculationSelectionControls(window,*state);
                    UpdateContextualControls(window,*state);
                    Layout(window,*state);
                    UpdateDraftPreview(window,*state);
                }
                return 0;
            }
            const bool calculationAction = notification == BN_CLICKED &&
                (id == kCalculationSequenceAddId ||
                 id == kCalculationSequenceDeleteId ||
                 id == kCalculationSequenceDuplicateId ||
                 id == kCalculationSequenceUpId ||
                 id == kCalculationSequenceDownId);
            if (calculationSelection || calculationAction)
            {
                auto& sequence=state->values.matrixCalculationSequence;
                if (!sequence.operations.empty())
                {
                    std::wstring readError;
                    if (!ReadValues(window,*state,state->values,readError))
                    {
                        SetWindowTextW(GetDlgItem(window,kStatusId),
                            readError.c_str());
                        return 0;
                    }
                }
                if (calculationSelection)
                {
                    const LRESULT selected=SendDlgItemMessageW(window,
                        kCalculationSequenceListId,LB_GETCURSEL,0,0);
                    if(selected!=LB_ERR)
                        state->values.matrixCalculationSelectedOperationId=
                            static_cast<Mathematics::CalculationOperationId>(
                                SendDlgItemMessageW(window,
                                    kCalculationSequenceListId,
                                    LB_GETITEMDATA,selected,0));
                }
                else if(id==kCalculationSequenceAddId)
                {
                    const auto added=Mathematics::AddMatrixCalculationOperation(
                        sequence);
                    if(added) state->values.
                        matrixCalculationSelectedOperationId=added;
                    else SetWindowTextW(GetDlgItem(window,kStatusId),
                        Tr(L"The sequence already has 8 operations.",
                            L"序列已達 8 個運算。"));
                }
                else if(id==kCalculationSequenceDuplicateId)
                {
                    const auto duplicate=
                        Mathematics::DuplicateMatrixCalculationOperation(
                            sequence,state->values.
                                matrixCalculationSelectedOperationId);
                    if(duplicate) state->values.
                        matrixCalculationSelectedOperationId=duplicate;
                }
                else if(id==kCalculationSequenceDeleteId)
                {
                    (void)Mathematics::RemoveMatrixCalculationOperation(
                        sequence,state->values.
                            matrixCalculationSelectedOperationId);
                    state->values.matrixCalculationSelectedOperationId=
                        sequence.operations.empty()?0:
                            sequence.operations.front().id;
                }
                else
                    (void)Mathematics::MoveMatrixCalculationOperation(
                        sequence,state->values.
                            matrixCalculationSelectedOperationId,
                        id==kCalculationSequenceUpId?-1:1);
                if(const auto* operation=SelectedCalculationOperation(
                        state->values))
                    LoadCalculationOperationFields(state->values,*operation);
                RefreshCalculationSelectionControls(window,*state);
                UpdateContextualControls(window,*state);
                Layout(window,*state);
                UpdateDraftPreview(window,*state);
                return 0;
            }
            const bool changed =
                (notification == BN_CLICKED &&
                    (semanticToggleActivated &&
                    (id == kMatrixShowGridId || id == kMatrixShowSourceGridId ||
                     id == kMatrixShowAxesId || id == kMatrixShowBasisId ||
                     id == kMatrixShowGeometryId || id == kMatrixShowSourceGhostId ||
                     id == kMatrixSequenceEnabledId ||
                     id == kCalculationSequenceEnabledId))) ||
                (notification == CBN_SELCHANGE &&
                    (id == kTransitionModeId || id == kTransitionEasingId ||
                     id == kMathAnimationModeId || id == kMathConstructionStyleId ||
                      id == kMathMatrixCellOrderId ||
                     id == kMatrixSequenceEasingId ||
                     id == kCalculationOperationTypeId ||
                     id == kCalculationMatrixASourceId ||
                     id == kCalculationScalarSourceId ||
                     id == kCalculationVectorSourceId ||
                     id == kCalculationMatrixARowsId ||
                     id == kCalculationMatrixAColumnsId ||
                     id == kCalculationMatrixBRowsId ||
                     id == kCalculationMatrixBColumnsId ||
                     id == kCalculationEasingId ||
                     id == kMatrixTransformSourceId || id == kMatrixObjectTypeId ||
                     id == kMatrixVectorOperationId ||
                     id == kMatrixShearAxisId ||
                     id == kMatrixReflectionAxisId || id == kMatrixShapeId ||
                     id == kTransitionStrategyId ||
                     id == kTransitionAppearanceId ||
                     id == kTransitionQualityId ||
                     id == kTransitionMotionProfileId)) ||
                (notification == EN_CHANGE &&
                    (id == kTransitionProgressId ||
                     id == kMathFormulaStepDelayId ||
                     id == kMathMatrixCellStepDelayId ||
                      id == kMathFrameElementOffsetId ||
                      id == kMatrixSequenceDurationId ||
                     id == kCalculationDurationId ||
                     id == kCalculationPowerExponentId ||
                     id == kCalculationScalarValueId ||
                     id == kMatrixAId || id == kMatrixBId || id == kMatrixCId ||
                     id == kMatrixDId || id == kMatrixRotationId ||
                     id == kMatrixPointXId || id == kMatrixPointYId ||
                     id == kMatrixVectorXId || id == kMatrixVectorYId ||
                     id == kMatrixVectorTargetXId ||
                     id == kMatrixVectorTargetYId ||
                     id == kMatrixFunctionExpressionId ||
                     id == kMatrixFunctionXMinId || id == kMatrixFunctionXMaxId ||
                     id == kMatrixImagePathId || id == kMatrixImageCenterXId ||
                     id == kMatrixImageCenterYId || id == kMatrixImageWidthId ||
                     id == kMatrixImageHeightId || id == kMatrixImageOpacityId ||
                     id == kMatrixScaleXId || id == kMatrixScaleYId ||
                     id == kMatrixShearFactorId || id == kMatrixGridExtentId ||
                     id == kTransitionDurationId ||
                     id == kTransitionFluidityId ||
                     id == kTransitionMotionStaggerId ||
                     id == kTransitionEventProgressId ||
                     id == kTransitionPointStartId ||
                     id == kTransitionPointEndId ||
                     id == kTransitionIntegralStartId ||
                     id == kTransitionIntegralEndId)) ||
                (notification==EN_CHANGE &&
                    ((id>=kCalculationMatrixACellBaseId &&
                        id<kCalculationMatrixACellBaseId+16) ||
                     (id>=kCalculationMatrixBCellBaseId &&
                        id<kCalculationMatrixBCellBaseId+16)));
            if (changed)
            {
                if (id == kTransitionModeId || id == kTransitionStrategyId ||
                    id == kTransitionAppearanceId ||
                    id == kMathAnimationModeId ||
                    id == kCalculationOperationTypeId ||
                    id == kCalculationMatrixASourceId ||
                    id == kCalculationScalarSourceId ||
                    id == kCalculationVectorSourceId ||
                    id == kCalculationMatrixARowsId ||
                    id == kCalculationMatrixAColumnsId ||
                    id == kCalculationMatrixBRowsId ||
                    id == kCalculationMatrixBColumnsId ||
                    id == kMatrixTransformSourceId ||
                    id == kMatrixObjectTypeId || id == kMatrixVectorOperationId)
                {
                    if (id == kTransitionModeId)
                        state->values.transitionMode = SelectedComboItemData(
                            GetDlgItem(window, kTransitionModeId));
                    else if (id == kTransitionStrategyId)
                        state->values.transitionStrategySelection =
                            SelectedComboItemData(GetDlgItem(window,
                                kTransitionStrategyId));
                    else if (id == kTransitionAppearanceId)
                        state->values.transitionAppearanceMode =
                            SelectedComboItemData(GetDlgItem(window,
                                kTransitionAppearanceId));
                    else if (id == kMathAnimationModeId)
                    {
#if defined(_DEBUG) && defined(BASIC_S_PR79_HOTFIX_C_DIAGNOSTICS)
                        AuditCalculationRuntime(window, *state,
                            L"MODE_SWITCH_BEGIN");
#endif
                        state->values.mathematicalAnimationMode =
                            SelectedComboItemData(GetDlgItem(window,kMathAnimationModeId));
                    }
                    else if(id==kCalculationOperationTypeId)
                    {
                        if(auto* operation=SelectedCalculationOperation(
                                state->values))
                            operation->type=static_cast<Mathematics::
                                MatrixCalculationOperationType>(
                                    SelectedComboItemData(GetDlgItem(window,
                                        kCalculationOperationTypeId)));
                    }
                    else if(id==kCalculationMatrixARowsId ||
                        id==kCalculationMatrixAColumnsId ||
                        id==kCalculationMatrixBRowsId ||
                        id==kCalculationMatrixBColumnsId)
                    {
                        if(auto* operation=SelectedCalculationOperation(
                                state->values))
                        {
                            const bool matrixA=id==kCalculationMatrixARowsId ||
                                id==kCalculationMatrixAColumnsId;
                            const int rows=SelectedComboItemData(GetDlgItem(window,
                                matrixA?kCalculationMatrixARowsId:
                                    kCalculationMatrixBRowsId));
                            const int columns=SelectedComboItemData(GetDlgItem(window,
                                matrixA?kCalculationMatrixAColumnsId:
                                    kCalculationMatrixBColumnsId));
                            if(rows>=1&&rows<=4&&columns>=1&&columns<=4)
                            {
                                if(matrixA)
                                {
                                    operation->matrixMatrix.matrixA=
                                        ResizeCalculationMatrix(operation->
                                            matrixMatrix.matrixA,rows,columns);
                                    SetCalculationMatrixGrid(window,
                                        kCalculationMatrixACellBaseId,
                                        operation->matrixMatrix.matrixA);
                                }
                                else
                                {
                                    operation->matrixMatrix.manualMatrixB=
                                        ResizeCalculationMatrix(operation->
                                            matrixMatrix.manualMatrixB,rows,columns);
                                    SetCalculationMatrixGrid(window,
                                        kCalculationMatrixBCellBaseId,
                                        operation->matrixMatrix.manualMatrixB);
                                }
                            }
                        }
                    }
                    else if(id==kCalculationMatrixASourceId)
                    {
                        if(auto* operation=SelectedCalculationOperation(
                                state->values))
                            operation->matrixASource=static_cast<Mathematics::
                                CalculationOperandSource>(SelectedComboItemData(
                                    GetDlgItem(window,kCalculationMatrixASourceId)));
                    }
                    else if(id==kCalculationVectorSourceId)
                    {
                        if(auto* operation=SelectedCalculationOperation(
                                state->values))
                        {
                            const auto source=static_cast<Mathematics::
                                CalculationOperandSource>(SelectedComboItemData(
                                    GetDlgItem(window,kCalculationVectorSourceId)));
                            if(Mathematics::IsMatrixResultCalculationOperation(
                                operation->type))
                                operation->matrixMatrix.matrixBSource=source;
                            else operation->matrixVector.vectorSource=source;
                        }
                    }
                    else if(id==kCalculationScalarSourceId)
                    {
                        if(auto* operation=SelectedCalculationOperation(
                                state->values))
                            operation->scalarSource=static_cast<Mathematics::
                                CalculationOperandSource>(SelectedComboItemData(
                                    GetDlgItem(window,kCalculationScalarSourceId)));
                    }
                    else if(id==kMatrixTransformSourceId)
                        state->values.matrixTransformationSource =
                            SelectedComboItemData(GetDlgItem(window,kMatrixTransformSourceId));
                    else if(id==kMatrixObjectTypeId)
                        state->values.matrixObjectType=SelectedComboItemData(
                            GetDlgItem(window,kMatrixObjectTypeId));
                    else state->values.matrixVectorOperationMode=
                        SelectedComboItemData(GetDlgItem(window,
                            kMatrixVectorOperationId));
                    if (state->values.transitionPlan)
                        state->values.transitionResolvedStrategy =
                            Workflow::ResolveTransitionStrategy(
                                *state->values.transitionPlan,
                                static_cast<Workflow::TransitionStrategySelection>(
                                    (std::clamp)(state->values.
                                        transitionStrategySelection, 0, 9)));
                    SetWindowTextW(GetDlgItem(window,
                        kTransitionResolvedStrategyId),
                        state->values.transitionResolvedStrategy
                            ? TransitionStrategyText(
                                Workflow::SelectionForStrategy(*state->values.
                                    transitionResolvedStrategy))
                            : Tr(L"Unavailable", L"無法使用"));
                    UpdateContextualControls(window, *state);
                    Layout(window, *state);
                }
                UpdateDraftPreview(window, *state);
                return 0;
            }
        }
        const int changedId = LOWORD(wParam);
        const int changedNotification = HIWORD(wParam);
        const bool chartEdit = changedNotification == EN_CHANGE &&
            (changedId == kDatasetLegendLabelsId ||
             changedId == kDatasetHistogramBinCountId ||
             changedId == kDatasetHistogramEdgesId ||
             changedId == kDatasetViewDurationId ||
             changedId == kWidthId || changedId == kHeightId ||
             changedId == kCustomBarBaselineId || changedId == kBarSpacingId ||
             changedId == kPolarStartAngleId || changedId == kPolarInnerRadiusId ||
             changedId == kBoxWidthId || changedId == kHeatmapRowsId ||
             changedId == kHeatmapColumnsId || changedId == kHeatmapSpacingId ||
             changedId == kHeatmapDefaultId || changedId == kDistributionExtentId ||
             changedId == kKdeManualBandwidthId);
        const bool chartCombo = changedNotification == CBN_SELCHANGE &&
            (changedId == kBarBaselineModeId || changedId == kPolarStyleId ||
             changedId == kPolarDirectionId || changedId == kBoxOrientationId ||
             changedId == kBoxWhiskerModeId || changedId == kDistributionFitModeId ||
             changedId == kKdeBandwidthModeId);
        const bool chartList = changedNotification == LBN_SELCHANGE &&
            changedId == kDatasetAdditionalValuesId;
#if defined(_DEBUG)
        if (state->context.editorTarget == Workflow::EditorTarget::Chart &&
            ((changedId == kBarBaselineModeId &&
              changedNotification == CBN_SELCHANGE) ||
             (changedId == kCustomBarBaselineId &&
              changedNotification == EN_CHANGE)))
        {
            double baseline = state->values.customBarBaseline;
            const bool parsed = GetNumber(GetDlgItem(window,
                kCustomBarBaselineId), baseline);
            std::wostringstream fields;
            fields << L"node=" << DiagnosticNodeId(state->context)
                << L" controlId=" << changedId
                << L" notification=" << changedNotification
                << L" mode=" << SendDlgItemMessageW(window,
                    kBarBaselineModeId, CB_GETCURSEL, 0, 0)
                << L" value=" << baseline
                << L" parsed=" << (parsed ? 1 : 0)
                << L" pageHwnd=0x" << std::hex
                << reinterpret_cast<std::uintptr_t>(window);
            LogPR61HotfixDiagnostic(L"BASELINE_UI_EDIT", fields.str());
        }
#endif
        const bool styleEdit = changedNotification == EN_CHANGE &&
            (changedId == kBorderWidthId || changedId == kOpacityId ||
             changedId == kMarkerSizeId || changedId == kAxisWidthId ||
             changedId == kAxisOpacityId || changedId == kDistributionCurveWidthId ||
             changedId == kKdeCurveWidthId || changedId == kKdeRegionOpacityId ||
             changedId == kAxisTickLengthId || changedId == kAxisLabelSizeId ||
             changedId == kXAxisTitleTextId || changedId == kYAxisTitleTextId ||
             changedId == kAxisTitleSizeId || changedId == kXAxisCustomValueId ||
             changedId == kYAxisCustomValueId || changedId == kBackgroundImagePathId ||
             changedId == kBackgroundImageOpacityId || changedId == kBackgroundImageScaleId ||
             changedId == kBoxFillOpacityId || changedId == kBoxBorderWidthId ||
             changedId == kBoxMedianWidthId || changedId == kBoxWhiskerWidthId ||
             changedId == kBoxWhiskerCapSizeId || changedId == kHeatmapValueLabelSizeId);
        const bool styleCombo = changedNotification == CBN_SELCHANGE &&
            (changedId == kLineStyleId || changedId == kMarkerShapeId ||
             changedId == kAxisLabelColorModeId || changedId == kAxisTitleColorModeId ||
             changedId == kXAxisPositionId || changedId == kYAxisPositionId ||
             changedId == kAxisTitlePositionId ||
             changedId == kBackgroundImageFitId || changedId == kBarColorModeId ||
             changedId == kSeriesColorModeId || changedId == kSeriesPaletteId);
        const bool styleToggle = changedNotification == BN_CLICKED &&
            (changedId == kShowXAxisId || changedId == kShowYAxisId ||
             changedId == kShowXTicksId || changedId == kShowYTicksId ||
             changedId == kShowXLabelsId || changedId == kShowYLabelsId ||
             changedId == kXAxisTitleEnabledId || changedId == kYAxisTitleEnabledId ||
             changedId == kBackgroundImageEnabledId || changedId == kPolarBorderEnabledId ||
             changedId == kHeatmapValueLabelsId || changedId == kHeatmapCategoryLabelsId ||
             changedId == kHeatmapLegendId);
        if (!state->populating && state->values.candidateTargetCount > 1 &&
            state->context.editorTarget == Workflow::EditorTarget::Style)
        {
            if (changedNotification == CBN_SELCHANGE &&
                changedId == kSeriesColorModeId)
            {
                state->values.styleDirtyMask |= WorkflowPropertyBit(
                    WorkflowStyleProperty::ColorMode);
                state->values.styleMixedMask &= ~WorkflowPropertyBit(
                    WorkflowStyleProperty::ColorMode);
            }
            if (changedNotification == CBN_SELCHANGE &&
                changedId == kSeriesPaletteId)
            {
                state->values.styleDirtyMask |= WorkflowPropertyBit(
                    WorkflowStyleProperty::Palette);
                state->values.styleMixedMask &= ~WorkflowPropertyBit(
                    WorkflowStyleProperty::Palette);
            }
            if (changedNotification == EN_CHANGE && changedId == kBorderWidthId)
            {
                state->values.styleDirtyMask |= WorkflowPropertyBit(
                    WorkflowStyleProperty::BorderWidth);
                state->values.styleMixedMask &= ~WorkflowPropertyBit(
                    WorkflowStyleProperty::BorderWidth);
            }
            if (changedNotification == EN_CHANGE && changedId == kOpacityId)
            {
                state->values.styleDirtyMask |= WorkflowPropertyBit(
                    WorkflowStyleProperty::Opacity);
                state->values.styleMixedMask &= ~WorkflowPropertyBit(
                    WorkflowStyleProperty::Opacity);
            }
        }
        if (!state->populating &&
            ((state->context.editorTarget == Workflow::EditorTarget::Chart &&
              (chartEdit || chartCombo || chartList)) ||
             (state->context.editorTarget == Workflow::EditorTarget::Style &&
              (styleEdit || styleCombo || styleToggle))))
        {
            if (state->context.editorTarget == Workflow::EditorTarget::Chart &&
                (changedId == kBarBaselineModeId ||
                 changedId == kCustomBarBaselineId))
            {
                UpdateBarBaselineDraftPreview(window, *state);
                return 0;
            }
            if (state->context.editorTarget == Workflow::EditorTarget::Chart)
            {
                WorkflowProjectionPageValues draft = state->values;
                std::wstring ignored;
                if (ReadValues(window, *state, draft, ignored))
                {
                    state->values = draft;
                    UpdateContextualControls(window, *state);
                    Layout(window, *state);
                }
            }
            UpdateDraftPreview(window, *state);
            return 0;
        }
        if ((state->context.editorTarget == Workflow::EditorTarget::Style ||
             state->context.editorTarget == Workflow::EditorTarget::Analysis) &&
            HIWORD(wParam) == BN_CLICKED)
        {
            std::uint32_t* target = nullptr;
            switch (LOWORD(wParam))
            {
            case kPrimaryColorId: target = &state->values.primaryColor; break;
            case kBorderColorId: target = &state->values.borderColor; break;
            case kAxisColorId: target = &state->values.axisColor; break;
            case kDistributionCurveColorId:
                target = &state->values.distributionCurveColor; break;
            case kKdeCurveColorId: target = &state->values.kdeCurveColor; break;
            case kAxisLabelColorId: target = &state->values.axisLabelColor; break;
            case kAxisTitleColorId: target = &state->values.axisTitleColor; break;
            case kPositiveBarColorId: target = &state->values.positiveBarColor; break;
            case kNegativeBarColorId: target = &state->values.negativeBarColor; break;
            case kBoxFillColorId: target = &state->values.boxFillColor; break;
            case kBoxBorderColorId: target = &state->values.boxBorderColor; break;
            case kBoxMedianColorId: target = &state->values.boxMedianColor; break;
            case kBoxWhiskerColorId: target = &state->values.boxWhiskerColor; break;
            case kHeatmapLowColorId: target = &state->values.heatmapLowColor; break;
            case kHeatmapHighColorId: target = &state->values.heatmapHighColor; break;
            case kHeatmapValueLabelColorId: target = &state->values.heatmapValueLabelColor; break;
            case kCurveColorId: target = &state->values.curveColor; break;
            default: break;
            }
            if (target && ChooseTypedColor(window, *target, *target))
            {
                if (state->values.candidateTargetCount > 1)
                {
                    if (LOWORD(wParam) == kPrimaryColorId)
                    {
                        state->values.styleDirtyMask |= WorkflowPropertyBit(
                            WorkflowStyleProperty::PrimaryColor);
                        state->values.styleMixedMask &= ~WorkflowPropertyBit(
                            WorkflowStyleProperty::PrimaryColor);
                    }
                    else if (LOWORD(wParam) == kBorderColorId)
                    {
                        state->values.styleDirtyMask |= WorkflowPropertyBit(
                            WorkflowStyleProperty::BorderColor);
                        state->values.styleMixedMask &= ~WorkflowPropertyBit(
                            WorkflowStyleProperty::BorderColor);
                    }
                }
                SetWindowTextW(GetDlgItem(window, LOWORD(wParam)),
                    ColorText(*target).c_str());
                InvalidateRect(GetDlgItem(window, LOWORD(wParam)), nullptr, FALSE);
                UpdateDraftPreview(window, *state);
            }
            if (target) return 0;
        }
        if (state->context.editorTarget == Workflow::EditorTarget::Analysis &&
            !state->populating)
        {
            const int id = LOWORD(wParam);
            const int notification = HIWORD(wParam);
            const bool toggle = notification == BN_CLICKED &&
                (id == kMeanLineEnabledId || id == kAboveBelowMeanEnabledId ||
                 id == kMeanAreaEnabledId || id == kSdBandEnabledId ||
                 id == kRegressionEnabledId || id == kResidualLinesEnabledId ||
                 id == kCurveEnabledId);
            const bool edit = notification == EN_CHANGE &&
                (id == kMeanAreaOpacityId || id == kSdMultiplierId ||
                 id == kOutlierIqrId || id == kOutlierZId ||
                 id == kOutlierSizeId || id == kCurveWindowId ||
                 id == kCurveWidthId || id == kCurveOpacityId ||
                 (id >= kCurveCoefficientBaseId &&
                  id < kCurveCoefficientBaseId + 6));
            const bool combo = notification == CBN_SELCHANGE &&
                (id == kOutlierModeId || id == kCurveModelId ||
                 id == kCurveFitModeId || id == kCurveDegreeId);
            if (toggle || edit || combo)
            {
                WorkflowProjectionPageValues draft = state->values;
                std::wstring ignored;
                if (ReadValues(window, *state, draft, ignored))
                    state->values = draft;
                UpdateContextualControls(window, *state);
                Layout(window, *state);
                UpdateDraftPreview(window, *state);
                return 0;
            }
        }
        if (state->context.editorTarget == Workflow::EditorTarget::Animation &&
            !state->populating)
        {
            const int id = LOWORD(wParam);
            const int notification = HIWORD(wParam);
            if (id == kWorkflowCurveEditorId && notification == EN_CHANGE)
            {
                if (state->values.candidateTargetCount > 1)
                    state->values.animationDirtyMask |= WorkflowPropertyBit(
                        WorkflowAnimationProperty::Curve);
                InvalidateRect(GetDlgItem(window, kPreviewSurfaceId), nullptr, FALSE);
                SetWindowTextW(GetDlgItem(window, kStatusId),
                    Tr(L"Curve changed in Workflow Draft",
                        L"曲線已更新至工作流程草稿"));
                return 0;
            }
            if ((id == kAnimationEnabledId && notification == BN_CLICKED) ||
                ((id == kAnimationModeId || id == kAnimationEasingId ||
                  id == kRevealModeId || id == kGrowModeId ||
                  id == kAnimationTimeSourceId) &&
                    notification == CBN_SELCHANGE) ||
                ((id == kStartValueId || id == kEndValueId ||
                  id == kPreviewProgressId || id == kAnimationDurationId ||
                  id == kAnimationHostStartId || id == kAnimationHostEndId) &&
                    notification == EN_CHANGE))
            {
                if (id == kAnimationTimeSourceId)
                {
                    state->animationPlayback.Stop();
                    KillTimer(window, kAnimationPlaybackTimerId);
                    state->values.animationTemporalSource =
                        SendDlgItemMessageW(window, kAnimationTimeSourceId,
                            CB_GETCURSEL, 0, 0) == 1
                            ? Workflow::TemporalSource::AviUtlHost
                            : Workflow::TemporalSource::InternalPlayback;
                    if (state->values.animationTemporalSource ==
                        Workflow::TemporalSource::InternalPlayback)
                    {
                        state->values.previewTemporalContext =
                            state->animationPlayback.EvaluationContext();
                        const int held = static_cast<int>(std::lround(
                            state->animationPlayback.Progress() * 100.0));
                        state->populating = true;
                        SetDlgItemInt(window, kPreviewProgressId, held, FALSE);
                        state->populating = false;
                    }
                    UpdateContextualControls(window, *state);
                    Layout(window, *state);
                }
                if (state->values.candidateTargetCount > 1)
                {
                    WorkflowAnimationProperty property = WorkflowAnimationProperty::Enabled;
                    bool canonicalProperty = true;
                    if (id == kAnimationModeId) property = WorkflowAnimationProperty::Mode;
                    else if (id == kAnimationEasingId) property = WorkflowAnimationProperty::Easing;
                    else if (id == kRevealModeId) property = WorkflowAnimationProperty::RevealMode;
                    else if (id == kGrowModeId) property = WorkflowAnimationProperty::GrowMode;
                    else if (id == kStartValueId) property = WorkflowAnimationProperty::StartValue;
                    else if (id == kEndValueId) property = WorkflowAnimationProperty::EndValue;
                    else if (id == kPreviewProgressId ||
                        id == kAnimationTimeSourceId ||
                        id == kAnimationDurationId ||
                        id == kAnimationHostStartId ||
                        id == kAnimationHostEndId) canonicalProperty = false;
                    if (canonicalProperty)
                    {
                        state->values.animationDirtyMask |= WorkflowPropertyBit(property);
                        state->values.animationMixedMask &= ~WorkflowPropertyBit(property);
                        if (property == WorkflowAnimationProperty::Enabled)
                            SetWindowTextW(GetDlgItem(window, kAnimationEnabledId),
                                Tr(L"Animation Enabled", L"啟用動畫"));
                    }
                }
                if (id == kPreviewProgressId && notification == EN_CHANGE)
                {
                    state->animationPlayback.Stop();
                    KillTimer(window, kAnimationPlaybackTimerId);
                }
                if (id == kAnimationEnabledId && notification == BN_CLICKED &&
                    semanticToggleActivated)
                {
                    UpdateContextualControls(window, *state);
                }
                UpdateAnimationPreview(window, *state,
                    id == kPreviewProgressId && notification == EN_CHANGE);
                return 0;
            }
        }
        break;
    }
    case WM_DRAWITEM:
        if (state)
        {
            const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            if (item->CtlID == kMatrixLeftBracketId ||
                item->CtlID == kMatrixRightBracketId)
            {
                PaintMatrixBracket(item->hwndItem, item->hDC);
                return TRUE;
            }
            if (item->CtlID == kIntegralParameterTrackId)
            {
                DrawIntegralParameterTrack(*item, *state);
                return TRUE;
            }
            if (item->CtlID == kDatasetTabStripId)
            {
                HBRUSH background = CreateSolidBrush(
                    Workflow::WorkspaceUI::Current::Background);
                FillRect(item->hDC, &item->rcItem, background);
                DeleteObject(background);
                const int count = static_cast<int>(
                    state->values.datasetPresentationViews.size());
                const int tabWidth = Scale(window, 112);
                const int arrowWidth = Scale(window, 26);
                const int visibleWidth = (std::max)(static_cast<int>(
                    item->rcItem.right - item->rcItem.left) - arrowWidth * 2, 1);
                const int maximum = (std::max)(count * tabWidth - visibleWidth, 0);
                state->datasetTabScroll = (std::clamp)(
                    state->datasetTabScroll, 0, maximum);
                RECT left{item->rcItem.left, item->rcItem.top,
                    item->rcItem.left + arrowWidth, item->rcItem.bottom};
                RECT right{item->rcItem.right - arrowWidth, item->rcItem.top,
                    item->rcItem.right, item->rcItem.bottom};
                SetBkMode(item->hDC, TRANSPARENT);
                SetTextColor(item->hDC, state->datasetTabScroll == 0
                    ? Workflow::WorkspaceUI::Current::DisabledText
                    : Workflow::WorkspaceUI::Current::Text);
                DrawTextW(item->hDC, L"\u2039", -1, &left,
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                SetTextColor(item->hDC, state->datasetTabScroll == maximum
                    ? Workflow::WorkspaceUI::Current::DisabledText
                    : Workflow::WorkspaceUI::Current::Text);
                DrawTextW(item->hDC, L"\u203a", -1, &right,
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                const std::string& active = state->values.datasetChartMapping.
                    tabType == DataModel::DatasetTabType::DataView
                    ? state->values.datasetChartMapping.activeDataViewIdentity
                    : state->values.datasetChartMapping.activeSeriesIdentity;
                const int saved = SaveDC(item->hDC);
                IntersectClipRect(item->hDC, left.right, item->rcItem.top,
                    right.left, item->rcItem.bottom);
                SetBkMode(item->hDC, TRANSPARENT);
                for (int index = 0; index < count; ++index)
                {
                    RECT tab{left.right + index * tabWidth -
                        state->datasetTabScroll, item->rcItem.top + 1,
                        left.right + (index + 1) * tabWidth -
                        state->datasetTabScroll, item->rcItem.bottom - 1};
                    const auto& option = state->values.datasetPresentationViews[
                        static_cast<std::size_t>(index)];
                    const bool selected = option.stableIdentity == active;
                    HBRUSH brush = CreateSolidBrush(selected
                        ? Workflow::WorkspaceUI::Current::Accent
                        : Workflow::WorkspaceUI::Current::Input);
                    FillRect(item->hDC, &tab, brush);
                    DeleteObject(brush);
                    HBRUSH border = CreateSolidBrush(
                        Workflow::WorkspaceUI::Current::ControlBorder);
                    FrameRect(item->hDC, &tab, border);
                    DeleteObject(border);
                    SetTextColor(item->hDC, selected ? RGB(255, 255, 255)
                        : Workflow::WorkspaceUI::Current::Text);
                    DrawTextW(item->hDC, option.displayName.c_str(), -1, &tab,
                        DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                }
                RestoreDC(item->hDC, saved);
                return TRUE;
            }
            if (item->CtlID == kPreviewSurfaceId)
            {
                const int width = (std::max)(item->rcItem.right -
                    item->rcItem.left, 1L);
                const int height = (std::max)(item->rcItem.bottom -
                    item->rcItem.top, 1L);
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
                T2PresentationToken presentationToken{};
                if (state->context.editorTarget ==
                    Workflow::EditorTarget::Transition)
                    presentationToken = RecordT2PresentationStart(
                        state->values.transitionProgress,
                        width, height);
#endif
                HDC frame = CreateCompatibleDC(item->hDC);
                HBITMAP bitmap = frame ? CreateCompatibleBitmap(item->hDC,
                    width, height) : nullptr;
                HGDIOBJ previous = frame && bitmap
                    ? SelectObject(frame, bitmap) : nullptr;
                HDC target = frame && bitmap ? frame : item->hDC;
                RECT targetRect{0, 0, width, height};
                HBRUSH brush = CreateSolidBrush(Workflow::WorkspaceUI::Current::Background);
                FillRect(target, &targetRect, brush);
                DeleteObject(brush);
                WorkflowProjectionPageValues values = state->values;
                values.previewHdc = target;
                values.previewRect = targetRect;
                values.previewDibPixels = &state->previewDibPixels;
                std::wstring diagnostic;
                const bool rendered = state->callback &&
                    state->callback(WorkflowProjectionPageEvent::RenderPreview,
                        state->context, values, diagnostic,
                        state->callbackContext);
                if (!rendered)
                {
                    if (diagnostic.empty())
                        diagnostic = Tr(L"Preview is unavailable for the current settings.",
                            L"\u76ee\u524d\u8a2d\u5b9a\u7121\u6cd5\u7522\u751f\u9810\u89bd\u3002");
                    SetBkMode(target, TRANSPARENT);
                    SetTextColor(target, Workflow::WorkspaceUI::Current::Error);
                    RECT messageRect = targetRect;
                    const int inset = Scale(window, 18);
                    InflateRect(&messageRect, -inset, -inset);
                    DrawTextW(target, diagnostic.c_str(), -1, &messageRect,
                        DT_CENTER | DT_VCENTER | DT_WORDBREAK | DT_NOPREFIX);
                }
                if (state->context.editorTarget == Workflow::EditorTarget::Function)
                {
                    state->values.functionPreviewPlot =
                        values.functionPreviewPlot;
                    state->values.functionPreviewXMinimum =
                        values.functionPreviewXMinimum;
                    state->values.functionPreviewXMaximum =
                        values.functionPreviewXMaximum;
                    state->values.functionPreviewYMinimum =
                        values.functionPreviewYMinimum;
                    state->values.functionPreviewYMaximum =
                        values.functionPreviewYMaximum;
                    state->values.functionPreviewIndependentMinimum =
                        values.functionPreviewIndependentMinimum;
                    state->values.functionPreviewIndependentMaximum =
                        values.functionPreviewIndependentMaximum;
                    state->values.functionPreviewProjection =
                        values.functionPreviewProjection;
                    state->values.functionPreviewInteractionValid =
                        values.functionPreviewInteractionValid;
                }
                brush = CreateSolidBrush(Workflow::WorkspaceUI::Current::ControlBorder);
                FrameRect(target, &targetRect, brush);
                DeleteObject(brush);
                if (frame && bitmap)
                {
                    BitBlt(item->hDC, item->rcItem.left, item->rcItem.top,
                        width, height, frame, 0, 0, SRCCOPY);
                    SelectObject(frame, previous);
                    DeleteObject(bitmap);
                    DeleteDC(frame);
                }
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
                if (state->context.editorTarget ==
                    Workflow::EditorTarget::Transition)
                    RecordT2PresentationComplete(presentationToken);
#endif
                return TRUE;
            }
            if (item->CtlType == ODT_BUTTON)
            {
                DrawDarkButton(*item);
                return TRUE;
            }
            if (item->CtlType == ODT_COMBOBOX)
            {
                DrawDarkComboItem(*item);
                return TRUE;
            }
        }
        break;
    case WM_MEASUREITEM:
        if (auto* item = reinterpret_cast<MEASUREITEMSTRUCT*>(lParam);
            item && item->CtlType == ODT_COMBOBOX)
        {
            item->itemHeight = static_cast<UINT>(Scale(window, 22));
            return TRUE;
        }
        break;
    case WM_CTLCOLORSTATIC:
    {
        const int id = GetDlgCtrlID(reinterpret_cast<HWND>(lParam));
        COLORREF color = kNormalTextColor;
        if ((id >= kSectionLabelBaseId && id < kSectionLabelBaseId + 16) ||
            id == kTitleId) color = kAccentColor;
        else if (id == kContextDescriptionId || id == kCountId ||
            id == kCurveEditorLabelId) color = kSecondaryTextColor;
        else if (id == kStatusId && state && !state->model.CanMutate())
            color = kErrorColor;
        else if (!IsWindowEnabled(reinterpret_cast<HWND>(lParam)))
            color = kDisabledTextColor;
        SetTextColor(reinterpret_cast<HDC>(wParam), color);
        SetBkColor(reinterpret_cast<HDC>(wParam), kBackgroundColor);
        return reinterpret_cast<LRESULT>(state ? state->background : nullptr);
    }
    case WM_CTLCOLORBTN:
        SetBkMode(reinterpret_cast<HDC>(wParam), TRANSPARENT);
        SetTextColor(reinterpret_cast<HDC>(wParam),
            IsWindowEnabled(reinterpret_cast<HWND>(lParam)) ?
                kNormalTextColor : kDisabledTextColor);
        SetBkColor(reinterpret_cast<HDC>(wParam), kBackgroundColor);
        return reinterpret_cast<LRESULT>(state ? state->background : nullptr);
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetTextColor(reinterpret_cast<HDC>(wParam), kNormalTextColor);
        SetBkColor(reinterpret_cast<HDC>(wParam), kInputColor);
        return reinterpret_cast<LRESULT>(state ? state->input : nullptr);
    case WM_ERASEBKGND:
        if (state)
        {
            RECT damage{};
            if (GetClipBox(reinterpret_cast<HDC>(wParam), &damage) != ERROR)
                FillRect(reinterpret_cast<HDC>(wParam), &damage,
                    state->background);
            return TRUE;
        }
        break;
    case WM_TIMER:
        if (state && wParam == kAnimationPlaybackTimerId)
        {
            if (state->context.editorTarget !=
                    Workflow::EditorTarget::Animation ||
                state->values.animationTemporalSource !=
                    Workflow::TemporalSource::InternalPlayback ||
                !state->animationPlayback.IsPlaying())
            {
                KillTimer(window, kAnimationPlaybackTimerId);
                return 0;
            }
            const ULONGLONG now = GetTickCount64();
            const double elapsed = static_cast<double>(
                now - state->animationPlaybackTick) / 1000.0;
            state->animationPlaybackTick = now;
            if (state->animationPlayback.Advance((std::min)(elapsed, 0.25)))
            {
                PresentAnimationPlaybackFrame(window, *state);
                state->animationPlayback.ClearDirty();
            }
            if (!state->animationPlayback.IsPlaying())
                KillTimer(window, kAnimationPlaybackTimerId);
            return 0;
        }
        if (state && wParam == kTransitionPlaybackTimerId)
        {
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
            RecordT2Timer();
#endif
            if (state->context.editorTarget !=
                    Workflow::EditorTarget::Transition ||
                !state->transitionPlayback.IsPlaying())
            {
                KillTimer(window, kTransitionPlaybackTimerId);
                return 0;
            }
            const ULONGLONG now = GetTickCount64();
            const double elapsed = static_cast<double>(
                now - state->transitionPlaybackTick) / 1000.0;
            state->transitionPlaybackTick = now;
            if (state->transitionPlayback.Advance(
                    (std::min)(elapsed, 0.25)))
            {
                PresentTransitionPlaybackFrame(window, *state);
                state->transitionPlayback.ClearDirty();
            }
            if (!state->transitionPlayback.IsPlaying())
                KillTimer(window, kTransitionPlaybackTimerId);
            return 0;
        }
        if (state && wParam == kDatasetViewPlaybackTimerId)
        {
            if (state->context.editorTarget != Workflow::EditorTarget::Chart ||
                !state->values.datasetViewTransitionActive)
            {
                KillTimer(window, kDatasetViewPlaybackTimerId);
                return 0;
            }
            state->values.datasetViewTransitionElapsedMilliseconds =
                std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() -
                    state->datasetViewTransitionStart).count();
            const double duration = static_cast<double>(state->values.
                datasetChartMapping.dataViewTransitionDurationMilliseconds);
            if (state->values.datasetViewTransitionElapsedMilliseconds >= duration)
            {
                state->values.datasetViewTransitionElapsedMilliseconds = duration;
                state->values.datasetViewTransitionActive = false;
                if (state->queuedDatasetTabIdentity)
                {
                    const auto source = state->values.datasetChartMapping;
                    const auto queued = std::move(*state->queuedDatasetTabIdentity);
                    state->queuedDatasetTabIdentity.reset();
                    if (state->values.datasetChartMapping.tabType ==
                        DataModel::DatasetTabType::DataView)
                        state->values.datasetChartMapping.activeDataViewIdentity =
                            queued;
                    else
                    {
                        state->values.datasetChartMapping.activeSeriesIdentity =
                            queued;
                        state->values.datasetPresentationView.
                            activeSeriesIdentity = queued;
                    }
                    state->values.datasetViewTransitionSourceMapping = source;
                    state->values.datasetViewTransitionElapsedMilliseconds = 0.0;
                    state->values.datasetViewTransitionActive =
                        state->values.datasetChartMapping.
                            dataViewTransitionEffect !=
                                DataModel::DatasetViewTransitionEffect::None &&
                        state->values.datasetChartMapping.
                            dataViewTransitionDurationMilliseconds > 0;
                    state->datasetViewTransitionStart =
                        std::chrono::steady_clock::now();
                    UpdateDraftPreview(window, *state);
                }
                if (!state->values.datasetViewTransitionActive)
                    KillTimer(window, kDatasetViewPlaybackTimerId);
            }
            InvalidateRect(GetDlgItem(window, kPreviewSurfaceId), nullptr, FALSE);
            return 0;
        }
        break;
    case WM_DESTROY:
        if (state)
        {
            KillTimer(window, kTransitionPlaybackTimerId);
            KillTimer(window, kAnimationPlaybackTimerId);
            KillTimer(window, kDatasetViewPlaybackTimerId);
            if (state->background) DeleteObject(state->background);
            if (state->input) DeleteObject(state->input);
            delete state;
            SetWindowLongPtrW(window, GWLP_USERDATA, 0);
        }
        if (g_window == window) g_window = nullptr;
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

bool EnsureWindow(HWND parent)
{
    if (g_window && IsWindow(g_window)) return true;
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.hbrBackground = nullptr;
    windowClass.lpszClassName = kClassName;
    RegisterClassW(&windowClass);
    g_window = CreateWindowExW(0, kClassName, L"",
        WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_VSCROLL,
        0, 0, 10, 10, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
    return g_window != nullptr;
}
}

#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
void ResetHostedTransitionPreviewDiagnostics() noexcept
{
    g_t2Diagnostics = {};
}

void RecordHostedTransitionPreviewPhase(HostedTransitionPreviewPhase phase,
    double milliseconds) noexcept
{
    const auto index = static_cast<std::size_t>(phase);
    if (index < g_t2Diagnostics.phases.size())
        g_t2Diagnostics.phases[index].Record(milliseconds);
}

HostedTransitionPreviewDiagnosticSnapshot
GetHostedTransitionPreviewDiagnostics()
{
    HostedTransitionPreviewDiagnosticSnapshot result;
    for (std::size_t index = 0; index < result.phases.size(); ++index)
        result.phases[index] = g_t2Diagnostics.phases[index].Statistics();
    result.timerIntervals = g_t2Diagnostics.timerIntervals.Statistics();
    result.invalidationIntervals =
        g_t2Diagnostics.invalidationIntervals.Statistics();
    result.presentationEntryIntervals =
        g_t2Diagnostics.presentationEntryIntervals.Statistics();
    result.presentationCompleteIntervals =
        g_t2Diagnostics.presentationCompleteIntervals.Statistics();
    result.drawItemDurations =
        g_t2Diagnostics.drawItemDurations.Statistics();
    result.progressLagPercent = g_t2Diagnostics.progressLagPercent.Statistics();
    result.timerCallbacks = g_t2Diagnostics.timerCallbacks;
    result.invalidationRequests = g_t2Diagnostics.invalidationRequests;
    result.coalescedInvalidations = g_t2Diagnostics.coalescedInvalidations;
    result.presentations = g_t2Diagnostics.presentations;
    result.activePresentations = g_t2Diagnostics.activePresentations;
    result.repeatedProgressPresentations =
        g_t2Diagnostics.repeatedProgressPresentations;
    result.lastWidth = g_t2Diagnostics.lastWidth;
    result.lastHeight = g_t2Diagnostics.lastHeight;
    return result;
}
#endif

void ShowWorkflowProjectionPageHosted(HWND parent, const RECT& bounds,
    const Workflow::WorkflowEditorContext& context,
    Workflow::WorkflowInstanceStore& store, Workflow::WorkflowRuntime& runtime,
    std::wstring_view nodeName, WorkflowProjectionPageCallback callback,
    void* callbackContext)
{
    if (!EnsureWindow(parent)) return;
    PageState* state = State(g_window);
    state->context = context;
    state->store = &store;
    state->runtime = &runtime;
    state->callback = callback;
    state->callbackContext = callbackContext;
    state->nodeName = nodeName;
    state->bounds = bounds;
    if (context.activeNodeId)
    {
        const auto found = g_collapsedProjectionSections.find({
            *context.activeNodeId, context.editorTarget});
        state->collapsedSections = found ==
            g_collapsedProjectionSections.end()
            ? Workflow::ProjectionSectionVisibility{} : found->second;
    }
    else state->collapsedSections = {};
    SetParent(g_window, parent);
    MoveWindow(g_window, bounds.left, bounds.top,
        bounds.right - bounds.left, bounds.bottom - bounds.top, TRUE);
    Populate(g_window, *state);
    ShowWindow(g_window, SW_SHOW);
}

void SetWorkflowProjectionPageHostedBounds(const RECT& bounds)
{
    if (!g_window || !IsWindow(g_window)) return;
    PageState* state = State(g_window);
    if (state) state->bounds = bounds;
    MoveWindow(g_window, bounds.left, bounds.top,
        bounds.right - bounds.left, bounds.bottom - bounds.top, TRUE);
}

void HideWorkflowProjectionPage()
{
    if (g_window && IsWindow(g_window))
    {
        KillTimer(g_window, kAnimationPlaybackTimerId);
        if (auto* state = State(g_window)) state->animationPlayback.Stop();
        ShowWindow(g_window, SW_HIDE);
    }
}

void SynchronizeWorkflowProjectionPage()
{
    if (g_window && IsWindow(g_window))
        if (PageState* state = State(g_window); state && state->store && state->runtime)
            Populate(g_window, *state);
}

void UpdateWorkflowProjectionHostProgress(double hostProgress, bool available)
{
    if (!g_window || !IsWindow(g_window)) return;
    PageState* state = State(g_window);
    if (!state || state->context.editorTarget !=
        Workflow::EditorTarget::Animation) return;
    state->values.observedHostProgress = hostProgress;
    state->values.hostProgressAvailable = available;
    if (state->values.animationTemporalSource !=
        Workflow::TemporalSource::AviUtlHost) return;
    const auto context = available
        ? Workflow::TemporalEvaluationContext::FromHostRange(hostProgress,
            state->values.animationHostStart, state->values.animationHostEnd)
        : std::optional<Workflow::TemporalEvaluationContext>{};
    if (!context || !IsWindowVisible(g_window)) return;
    const int percent = static_cast<int>(std::lround(
        context->normalizedProgress * 100.0));
    if (context->normalizedProgress ==
        state->values.previewTemporalContext.normalizedProgress) return;
    state->values.previewTemporalContext = *context;
    state->values.previewProgress = percent;
    state->populating = true;
    SetDlgItemInt(g_window, kPreviewProgressId, percent, FALSE);
    SendDlgItemMessageW(g_window, kPreviewSliderId, TBM_SETPOS, TRUE,
        percent);
    state->populating = false;
    std::wstring status;
    if (state->callback)
        state->callback(WorkflowProjectionPageEvent::PreviewStateChanged,
            state->context, state->values, status, state->callbackContext);
    InvalidateRect(GetDlgItem(g_window, kPreviewSurfaceId), nullptr, FALSE);
    InvalidateRect(GetDlgItem(g_window, kWorkflowCurveEditorId), nullptr,
        FALSE);
}

bool WorkflowProjectionNeedsHostProgress()
{
    if (!g_window || !IsWindow(g_window) || !IsWindowVisible(g_window)) return false;
    const auto* state = State(g_window);
    return state && state->context.editorTarget == Workflow::EditorTarget::Animation &&
        state->values.animationTemporalSource == Workflow::TemporalSource::AviUtlHost;
}

void RelocalizeWorkflowProjectionPage()
{
    SynchronizeWorkflowProjectionPage();
}

void CloseWorkflowProjectionPage()
{
    if (g_window && IsWindow(g_window)) DestroyWindow(g_window);
    g_window = nullptr;
}
