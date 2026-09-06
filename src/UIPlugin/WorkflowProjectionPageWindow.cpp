#include "WorkflowProjectionPageWindow.h"
#include "BarPresentation.h"

#include "ChartType.h"
#include "FunctionEditorCore.h"
#include "FunctionExpression.h"
#include "PR61HotfixDiagnostics.h"
#include "UIStrings.h"
#include "WorkflowWindow.h"
#include "Workflow/WorkflowWorkspaceUI.h"
#include "Workflow/WorkflowPreviewGeometry.h"
#include "Workflow/VisualTargetSelection.h"

#include <commdlg.h>
#include <commctrl.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <memory>
#include <map>
#include <sstream>

namespace
{
constexpr wchar_t kClassName[] = L"BasicS.WorkflowProjectionPage";
constexpr int kTitleId = 24001;
constexpr int kSubtitleId = 24002;
constexpr int kContextId = 24003;
constexpr int kNavigateOwnerId = 24004;
constexpr int kNavigateDataId = 24005;
constexpr int kValuesId = 24010;
constexpr int kCountId = 24011;
constexpr int kChartTypeId = 24012;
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
constexpr int kFunctionExpressionId = 24226;
constexpr int kFunctionXMinId = 24227;
constexpr int kFunctionXMaxId = 24228;
constexpr int kFunctionViewportModeId = 24229;
constexpr int kFunctionYMinId = 24230;
constexpr int kFunctionYMaxId = 24231;
constexpr int kFunctionColorId = 24232;
constexpr int kFunctionWidthId = 24233;
constexpr int kFunctionOpacityId = 24234;
constexpr int kFunctionAsymptotesId = 24235;
constexpr int kFunctionContextNumberId = 24236;
constexpr int kFunctionCoefficientId = 24237;
constexpr int kFunctionExponentId = 24238;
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
constexpr int kTargetSelectorBaseId = 24300;
constexpr int kFunctionMathFirstId = 24600;
constexpr int kSectionLabelBaseId = 24100;
constexpr wchar_t kSemanticToggleProperty[] = L"BasicS.WorkflowSemanticToggle";
constexpr UINT_PTR kTransitionPlaybackTimerId = 61;
constexpr UINT_PTR kAnimationPlaybackTimerId = 62;

constexpr COLORREF kBackgroundColor = Workflow::WorkspaceUI::Background;
constexpr COLORREF kInputColor = Workflow::WorkspaceUI::Input;
constexpr COLORREF kNormalTextColor = Workflow::WorkspaceUI::Text;
constexpr COLORREF kSecondaryTextColor = Workflow::WorkspaceUI::SecondaryText;
constexpr COLORREF kDisabledTextColor = Workflow::WorkspaceUI::DisabledText;
constexpr COLORREF kAccentColor = Workflow::WorkspaceUI::Accent;
constexpr COLORREF kErrorColor = Workflow::WorkspaceUI::Error;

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
    WorkflowProjectionPageValues values;
    int scrollOffset = 0;
    int contentHeight = 0;
    Workflow::PreviewPlaybackState transitionPlayback;
    Workflow::PreviewPlaybackState animationPlayback;
    Workflow::PreviewDirtyState previewDirty;
    ULONGLONG transitionPlaybackTick = 0;
    ULONGLONG animationPlaybackTick = 0;
    SIZE previousFunctionClient{};
    bool hasPreviousFunctionClient = false;
    bool populating = false;
#if defined(_DEBUG)
    unsigned long long previewRevision = 0;
#endif
#if defined(_DEBUG)
    unsigned long long functionGeometrySession = 0;
    unsigned int functionGeometryPass = 0;
#endif
};

struct FunctionControlPlacement
{
    Workflow::ProjectionSpatialRect logicalRect;
    bool visible = true;
};

struct FunctionWindowSnapshot
{
    Workflow::ProjectionSpatialRect rect;
    bool visible = false;
};

HWND g_window = nullptr;
std::map<Workflow::NodeId, Workflow::VisualTargetSelection>
    g_targetSelections;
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
    if (id >= kFunctionMathFirstId &&
        id < kFunctionMathFirstId + static_cast<int>(
            FunctionMathPadButtons().size()))
        return L"MathPad[" + std::to_wstring(id - kFunctionMathFirstId) + L"]";
    if (id >= kSectionLabelBaseId && id <= kSectionLabelBaseId + 6)
        return L"Section[" + std::to_wstring(id - kSectionLabelBaseId) + L"]";
    bool label = false;
    int semanticId = id;
    if (id >= kFunctionExpressionId + 100 &&
        id <= kFunctionIntegralUpperEndId + 100)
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
    case kFunctionExpressionId: name = L"Expression"; break;
    case kFunctionXMinId: name = L"DomainMinimum"; break;
    case kFunctionXMaxId: name = L"DomainMaximum"; break;
    case kFunctionViewportModeId: name = L"DisplayRangeMode"; break;
    case kFunctionYMinId: name = L"DisplayRangeMinimum"; break;
    case kFunctionYMaxId: name = L"DisplayRangeMaximum"; break;
    case kFunctionColorId: name = L"FunctionColor"; break;
    case kFunctionWidthId: name = L"FunctionWidth"; break;
    case kFunctionOpacityId: name = L"FunctionOpacity"; break;
    case kFunctionAsymptotesId: name = L"ShowAsymptotes"; break;
    case kFunctionContextNumberId: name = L"HelperValue"; break;
    case kFunctionCoefficientId: name = L"Coefficient"; break;
    case kFunctionExponentId: name = L"Exponent"; break;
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
    if (id >= kSectionLabelBaseId && id <= kSectionLabelBaseId + 6)
    {
        static constexpr const wchar_t* sections[]{L"Definition", L"MathPad",
            L"Domain", L"DisplayRange", L"Appearance", L"Analysis",
            L"Results"};
        return sections[id - kSectionLabelBaseId];
    }
    if (id >= kFunctionMathFirstId && id < kFunctionMathFirstId + 128)
        return L"MathPad";
    int semanticId = id;
    if (id >= kFunctionExpressionId + 100 &&
        id <= kFunctionIntegralUpperEndId + 100)
        semanticId -= 100;
    if (semanticId == kFunctionExpressionId ||
        (semanticId >= kFunctionContextNumberId &&
         semanticId <= kFunctionExponentId)) return L"Definition";
    if (semanticId == kFunctionXMinId || semanticId == kFunctionXMaxId)
        return L"Domain";
    if (semanticId >= kFunctionViewportModeId &&
        semanticId <= kFunctionYMaxId) return L"DisplayRange";
    if (semanticId >= kFunctionColorId &&
        semanticId <= kFunctionAsymptotesId) return L"Appearance";
    if (semanticId == kFunctionValueResultId ||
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
#endif

void UpdateFunctionAnalysis(HWND window, PageState& state);
void UpdateContextualControls(HWND window, PageState& state);

const wchar_t* Tr(const wchar_t* english, const wchar_t* traditionalChinese)
{
    return GetUILanguage() == UILanguage::TraditionalChinese
        ? traditionalChinese : english;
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
    case kFunctionAsymptotesId: return &state.values.functionShowAsymptotes;
    case kFunctionPointEnabledId: return &state.values.functionAnalysis.pointEnabled;
    case kFunctionTangentEnabledId: return &state.values.functionAnalysis.tangentEnabled;
    case kFunctionFirstEnabledId: return &state.values.functionAnalysis.firstDerivativeEnabled;
    case kFunctionSecondEnabledId: return &state.values.functionAnalysis.secondDerivativeEnabled;
    case kFunctionIntegralEnabledId: return &state.values.functionAnalysis.integralEnabled;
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
    return AddLabel(parent, state, text, kSectionLabelBaseId + ordinal);
}

void SetNumber(HWND control, double value, int precision = 3)
{
    wchar_t text[64]{};
    swprintf_s(text, L"%.*g", precision, value);
    SetWindowTextW(control, text);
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
    const std::wstring expression = ControlText(GetDlgItem(window,
        kFunctionExpressionId));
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
    const auto function = EvaluableFunction::Create(expression, xMinimum,
        xMaximum);
    if (!function)
    {
        SetAnalysisNumber(GetDlgItem(window, kFunctionValueResultId), std::nullopt);
        SetAnalysisNumber(GetDlgItem(window, kFunctionFirstResultId), std::nullopt);
        SetAnalysisNumber(GetDlgItem(window, kFunctionSecondResultId), std::nullopt);
        SetAnalysisNumber(GetDlgItem(window, kFunctionIntegralResultId), std::nullopt);
        return;
    }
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
    if (state.context.activeNodeId)
        g_functionAnalysisStates[*state.context.activeNodeId] = candidate;
    const auto result = EvaluateAnalysis(*function, candidate);
    SetAnalysisNumber(GetDlgItem(window, kFunctionValueResultId),
        result.pointValid ? std::optional<double>{result.value} : std::nullopt);
    SetAnalysisNumber(GetDlgItem(window, kFunctionFirstResultId),
        candidate.firstDerivativeEnabled ? result.firstDerivative : std::nullopt);
    SetAnalysisNumber(GetDlgItem(window, kFunctionSecondResultId),
        candidate.secondDerivativeEnabled ? result.secondDerivative : std::nullopt);
    SetAnalysisNumber(GetDlgItem(window, kFunctionIntegralResultId),
        result.integralValid ? std::optional<double>{result.integral} : std::nullopt);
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

std::wstring ControlText(HWND control)
{
    const int length = GetWindowTextLengthW(control);
    std::wstring result(static_cast<std::size_t>((std::max)(length, 0)) + 1, L'\0');
    if (length > 0) GetWindowTextW(control, result.data(), length + 1);
    result.resize(static_cast<std::size_t>((std::max)(length, 0)));
    return result;
}

void ApplyFunctionExpressionAction(HWND window, const MathPadAction& action)
{
    HWND edit = GetDlgItem(window, kFunctionExpressionId);
    if (!edit) return;
    DWORD start = 0, end = 0;
    SendMessageW(edit, EM_GETSEL, reinterpret_cast<WPARAM>(&start),
        reinterpret_cast<LPARAM>(&end));
    const std::wstring current = ControlText(edit);
    const auto result = ApplyMathPadAction(current, start, end, action);
    const std::size_t suffixLength = current.size() -
        (std::min<std::size_t>)(end, current.size());
    const std::size_t replacementLength = result.text.size() -
        (std::min<std::size_t>)(start, current.size()) - suffixLength;
    const std::wstring replacement = result.text.substr(start,
        replacementLength);
    SendMessageW(edit, EM_SETSEL, start, end);
    SendMessageW(edit, EM_REPLACESEL, TRUE,
        reinterpret_cast<LPARAM>(replacement.c_str()));
    SendMessageW(edit, EM_SETSEL, result.selectionStart, result.selectionEnd);
    SetFocus(edit);
}

LRESULT CALLBACK WorkflowFunctionExpressionSubclass(HWND edit, UINT message,
    WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    if (message == WM_CHAR && (wParam == L'(' || wParam == L')' ||
        wParam == L'[' || wParam == L']' || wParam == L'{' || wParam == L'}'))
    {
        DWORD start = 0, end = 0;
        SendMessageW(edit, EM_GETSEL, reinterpret_cast<WPARAM>(&start),
            reinterpret_cast<LPARAM>(&end));
        const std::wstring current = ControlText(edit);
        const auto action = BuildDelimiterKeyEdit(current, start, end,
            static_cast<wchar_t>(wParam));
        if (action.handled)
        {
            if (action.edit.text != current)
            {
                const std::size_t suffix = current.size() -
                    (std::min<std::size_t>)(end, current.size());
                const std::size_t length = action.edit.text.size() -
                    (std::min<std::size_t>)(start, current.size()) - suffix;
                const std::wstring replacement = action.edit.text.substr(start,
                    length);
                SendMessageW(edit, EM_SETSEL, start, end);
                SendMessageW(edit, EM_REPLACESEL, TRUE,
                    reinterpret_cast<LPARAM>(replacement.c_str()));
            }
            SendMessageW(edit, EM_SETSEL, action.edit.selectionStart,
                action.edit.selectionEnd);
            return 0;
        }
    }
    if (message == WM_NCDESTROY)
        RemoveWindowSubclass(edit, WorkflowFunctionExpressionSubclass, 1);
    return DefSubclassProc(edit, message, wParam, lParam);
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
        const auto x = Workflow::PreviewClientXToMathematicalX(clientX,
            state->values.functionPreviewPlot,
            state->values.functionPreviewXMinimum,
            state->values.functionPreviewXMaximum);
        if (!x) return;
        if (!SetAnalysisPoint(state->values.functionAnalysis, *x,
            state->values.functionPreviewXMinimum,
            state->values.functionPreviewXMaximum,
            AnalysisParameterSource::Manual)) return;
        if (state->context.activeNodeId)
            g_functionAnalysisStates[*state->context.activeNodeId] =
                state->values.functionAnalysis;
        state->populating = true;
        SendDlgItemMessageW(window, kFunctionPointSourceId, CB_SETCURSEL,
            0, 0);
        SetNumber(GetDlgItem(window, kFunctionAnalysisXId), *x, 12);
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
    state.hasPreviousFunctionClient = false;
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
        const bool explicitX = state.values.xMode == 1;
        ShowPair(window, kXValuesId, explicitX);
        return;
    }
    if (state.context.editorTarget == Workflow::EditorTarget::Chart)
    {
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
        return;
    }
    if (state.context.editorTarget == Workflow::EditorTarget::Style)
    {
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
            kAxisTitleColorId}) ShowPair(window, id, axis);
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
                kAxisTitleColorId, kBackgroundImageEnabledId,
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
                EnableWindow(control, integral);
            if (HWND label = GetDlgItem(window, id + 100))
                EnableWindow(label, integral);
        }
        EnableWindow(GetDlgItem(window, kFunctionIntegralBId),
            integral && !integralMotion);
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
        break;
    case Workflow::EditorTarget::Style:
        AddSectionLabel(window, state, Tr(L"Target", L"作用對象"), 0);
        AddLabel(window, state, L"", kTargetLabelId);
        if (state.model.canonicalVisualTargets.size() <= 1)
            AddButton(window, state, Tr(L"Go to Chart", L"前往圖表"),
                kNavigateOwnerId);
        else AddTargetSelectorControls(window, state);
        AddSectionLabel(window, state, Tr(L"Appearance", L"外觀"), 1);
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
        AddLabel(window, state, Tr(L"Expression", L"運算式"),
            kFunctionExpressionId + 100);
        if (HWND expression = AddEdit(window, state, kFunctionExpressionId,
            true))
            SetWindowSubclass(expression, WorkflowFunctionExpressionSubclass,
                1, 0);
        SendDlgItemMessageW(window, kFunctionExpressionId, EM_SETLIMITTEXT,
            512, 0);
        AddSectionLabel(window, state,
            GetString(UIStringKey::WorkflowFunctionInputPanel).data(), 1);
        for (std::size_t index = 0; index < FunctionMathPadButtons().size();
            ++index)
            AddButton(window, state,
                std::wstring(FunctionMathPadButtons()[index].label).c_str(),
                kFunctionMathFirstId + static_cast<int>(index));
        AddLabel(window, state, Tr(L"Helper value", L"輔助值"),
            kFunctionContextNumberId + 100);
        AddEdit(window, state, kFunctionContextNumberId);
        SetWindowTextW(GetDlgItem(window, kFunctionContextNumberId), L"2");
        AddButton(window, state, GetString(UIStringKey::Coefficient).data(),
            kFunctionCoefficientId);
        AddButton(window, state, GetString(UIStringKey::Exponent).data(),
            kFunctionExponentId);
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
        AddLabel(window, state, Tr(L"Result", L"結果"),
            kFunctionIntegralResultId + 100);
        AddLabel(window, state, L"—", kFunctionIntegralResultId);
        AddSectionLabel(window, state,
            Tr(L"Analysis Results", L"分析結果"), 6);
        AddLabel(window, state, Tr(L"Live Preview", L"即時預覽"),
            kPreviewLabelId);
        if (HWND preview = AddControl(window, state, L"STATIC", L"",
            SS_OWNERDRAW | SS_NOTIFY, kPreviewSurfaceId))
            SetWindowSubclass(preview, WorkflowFunctionPreviewSubclass, 1, 0);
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
    InstallWorkflowHostedShortcutForwarding(window);
}

void Layout(HWND window, PageState& state)
{
    RECT client{};
    GetClientRect(window, &client);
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
    HDWP positions = BeginDeferWindowPos(static_cast<int>(state.controls.size()));
    auto moveAt = [&](int id, int x, int top, int width, int height)
    {
        HWND control = GetDlgItem(window, id);
        if (!control) return;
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
        const UINT flags = SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOOWNERZORDER;
        if (positions)
            positions = DeferWindowPos(positions, control, nullptr, x,
                top,
                (std::max)(width, 0), (std::max)(height, 0), flags);
        else
            SetWindowPos(control, nullptr, x, top,
                (std::max)(width, 0), (std::max)(height, 0), flags);
    };
    auto move = [&](int id, int x, int width, int height)
    {
        moveAt(id, x, y, width, height);
    };
    auto section = [&](int ordinal)
    {
        if (ordinal != 0) y += Scale(window, 8);
        move(kSectionLabelBaseId + ordinal, layoutX, layoutWidth,
            Scale(window, 24));
        y += Scale(window, 30);
    };
    auto row = [&](int labelId, int controlId, int height = 28,
        bool numeric = false)
    {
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
        move(kTargetLabelId, layoutX, labelWidth, Scale(window, 30));
        move(buttonId, controlX, (std::min)(contract.buttonWidth,
            (std::max)(layoutWidth - labelWidth - gap, 1)), Scale(window, 30));
        y += Scale(window, 42);
    };
    auto targetSelector = [&]
    {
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
        moveAt(kPreviewSurfaceId, geometry.viewport.x,
            geometry.viewport.y + Scale(window, 30), geometry.viewport.width,
            geometry.viewport.height);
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
        const bool twoColumnData = responsive.propertyGroupColumns >= 2;
        const int dataColumnGap = Scale(window, 20);
        const int dataColumnWidth = twoColumnData
            ? (contentWidth - dataColumnGap) / 2 : contentWidth;
        move(kImportDataId, margin, (std::min)(contract.buttonWidth,
            dataColumnWidth), Scale(window, 32));
        if (twoColumnData)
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
        y += Scale(window, 42);
        if (!twoColumnData) row(kXModeId + 100, kXModeId, 30);
        section(0);
        const bool explicitX = IsWindowVisible(GetDlgItem(window, kXValuesId));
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
        section(4);
        layoutX = margin; layoutWidth = contentWidth;
        labelWidth = contract.labelWidth; controlX = margin + labelWidth + gap;
        row(kValueModeId + 100, kValueModeId, 30);
    }
    else if (state.context.editorTarget == Workflow::EditorTarget::Chart)
    {
        const int workspaceTop = y;
        setPropertyColumn();
        beginPropertyGroupColumns();
        selectPropertyGroupColumn(0);
        section(0); targetRow(kNavigateDataId);
        section(1); row(kChartTypeId + 100, kChartTypeId, 30);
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
        y += Scale(window, 60);
        finishPropertyGroupColumns();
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
                kAxisTitleColorId})
                row(id + 100, id, (id == kAxisLabelColorModeId ||
                    id == kAxisTitleColorModeId) ? 30 : 28, true);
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
        const auto functionLayout = Workflow::CalculateFunctionWorkspaceLayout(
            contentWidth, static_cast<int>(client.bottom) - workspaceTop, dpi);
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

        const auto definitionLayout = CalculateFunctionDefinitionPanelLayout(
            definition.width, dpi);
        moveAt(kSectionLabelBaseId, definition.x,
            definition.y + definitionLayout.definitionLabelY,
            definition.width, Scale(window, 24));
        moveAt(kFunctionExpressionId + 100, definition.x,
            definition.y + definitionLayout.expressionLabelY,
            definition.width, Scale(window, 24));
        moveAt(kFunctionExpressionId, definition.x,
            definition.y + definitionLayout.expressionY,
            definition.width, Scale(window, 64));
        moveAt(kSectionLabelBaseId + 1, definition.x,
            definition.y + definitionLayout.mathPadLabelY,
            definition.width, Scale(window, 24));
        const auto& padLayout = definitionLayout.mathPad;
        for (std::size_t index = 0; index < FunctionMathPadButtons().size();
            ++index)
        {
            const int column = static_cast<int>(index) % padLayout.columns;
            const int rowIndex = static_cast<int>(index) / padLayout.columns;
            moveAt(kFunctionMathFirstId + static_cast<int>(index),
                definition.x + column * (padLayout.buttonWidth + padLayout.gap),
                definition.y + definitionLayout.mathPadY +
                    rowIndex * (padLayout.buttonHeight + padLayout.gap),
                padLayout.buttonWidth, padLayout.buttonHeight);
        }
        const int helperY = definition.y + definitionLayout.helperY;
        const int helperButtonsY = definition.y +
            definitionLayout.helperButtonsY;
        const int helperGap = Scale(window, 8);
        if (definitionLayout.helperSingleRow)
        {
            const int helperLabelWidth = Scale(window, 104);
            const int helperEditWidth = Scale(window, 64);
            const int helperButtonWidth = (std::max)((definition.width -
                helperLabelWidth - helperEditWidth - helperGap * 3) / 2, 1);
            int helperX = definition.x;
            moveAt(kFunctionContextNumberId + 100, helperX, helperY,
                helperLabelWidth, Scale(window, 30));
            helperX += helperLabelWidth + helperGap;
            moveAt(kFunctionContextNumberId, helperX, helperY,
                helperEditWidth,
                Scale(window, 30));
            helperX += helperEditWidth + helperGap;
            moveAt(kFunctionCoefficientId, helperX, helperButtonsY,
                helperButtonWidth,
                Scale(window, 30));
            helperX += helperButtonWidth + helperGap;
            moveAt(kFunctionExponentId, helperX, helperButtonsY,
                (std::max)(definition.x + definition.width - helperX, 1),
                Scale(window, 30));
        }
        else
        {
            const int helperLabelWidth = (std::max)(definition.width / 2 -
                helperGap, 1);
            moveAt(kFunctionContextNumberId + 100, definition.x, helperY,
                helperLabelWidth, Scale(window, 30));
            moveAt(kFunctionContextNumberId,
                definition.x + helperLabelWidth + helperGap, helperY,
                (std::max)(definition.width - helperLabelWidth - helperGap, 1),
                Scale(window, 30));
            const int helperButtonWidth = (std::max)((definition.width -
                helperGap) / 2, 1);
            moveAt(kFunctionCoefficientId, definition.x, helperButtonsY,
                helperButtonWidth,
                Scale(window, 30));
            moveAt(kFunctionExponentId,
                definition.x + helperButtonWidth + helperGap, helperButtonsY,
                (std::max)(definition.width - helperButtonWidth - helperGap, 1),
                Scale(window, 30));
        }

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

        int resultsY = results.y;
        localSection(6, results, resultsY);
        localRow(kFunctionValueResultId + 100, kFunctionValueResultId,
            results, resultsY);
        localRow(kFunctionFirstResultId + 100, kFunctionFirstResultId,
            results, resultsY);
        localRow(kFunctionSecondResultId + 100, kFunctionSecondResultId,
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
        row(kTransitionStrategyId + 100, kTransitionStrategyId, 30);
        row(kTransitionResolvedStrategyId + 100,
            kTransitionResolvedStrategyId, 28);
        row(kTransitionEasingId + 100, kTransitionEasingId, 30);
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
            moveAt(kSectionLabelBaseId + 5, previewX, workspaceTop,
                previewWidth, Scale(window, 24));
            moveAt(kPreviewSurfaceId, previewX,
                workspaceTop + Scale(window, 30), previewWidth,
                (std::max)(Scale(window, 360), propertyBottom - workspaceTop -
                    Scale(window, 30)));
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
    std::map<int, FunctionWindowSnapshot> oldFunctionWindows;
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
            (void)placement;
            HWND control = GetDlgItem(window, id);
            if (!control) continue;
            RECT oldRect{};
            GetWindowRect(control, &oldRect);
            MapWindowPoints(nullptr, window,
                reinterpret_cast<POINT*>(&oldRect), 2);
            oldFunctionWindows.emplace(id, FunctionWindowSnapshot{
                {oldRect.left, oldRect.top, oldRect.right - oldRect.left,
                    oldRect.bottom - oldRect.top},
                IsWindowVisible(control) != FALSE});
        }
        for (const auto& [id, placement] : functionPlacements)
        {
            HWND control = GetDlgItem(window, id);
            if (!control) continue;
            const auto finalRect = Workflow::ProjectHostedContentRect(
                placement.logicalRect, state.scrollOffset);
            const auto old = oldFunctionWindows.find(id);
            wchar_t className[32]{};
            GetClassNameW(control, className,
                static_cast<int>(std::size(className)));
            const bool nativeComboHeight = _wcsicmp(className,
                WC_COMBOBOXW) == 0;
            const bool geometryChanged = old == oldFunctionWindows.end() ||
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
            if (positions)
                positions = DeferWindowPos(positions, control, nullptr,
                    finalRect.x, finalRect.y, finalRect.width,
                    finalRect.height, flags);
            else
                SetWindowPos(control, nullptr, finalRect.x, finalRect.y,
                    finalRect.width, finalRect.height, flags);
        }
    }
    if (positions) EndDeferWindowPos(positions);
    if (functionPage)
    {
        std::vector<Workflow::ProjectionDamageTransition> transitions;
        transitions.reserve(functionPlacements.size());
        for (const auto& [id, placement] : functionPlacements)
        {
            (void)placement;
            HWND control = GetDlgItem(window, id);
            if (!control) continue;
            const auto old = oldFunctionWindows.find(id);
            RECT newRect{};
            GetWindowRect(control, &newRect);
            MapWindowPoints(nullptr, window,
                reinterpret_cast<POINT*>(&newRect), 2);
            transitions.push_back({old != oldFunctionWindows.end()
                    ? old->second.rect : Workflow::ProjectionSpatialRect{},
                {newRect.left, newRect.top, newRect.right - newRect.left,
                    newRect.bottom - newRect.top},
                old != oldFunctionWindows.end() && old->second.visible,
                IsWindowVisible(control) != FALSE});
        }
        HRGN damage = CreateRectRgn(0, 0, 0, 0);
        bool hasDamage = false;
        const auto addDamage = [&](Workflow::ProjectionSpatialRect rectangle)
        {
            if (!damage) return;
            RECT requested{rectangle.x, rectangle.y, rectangle.Right(),
                rectangle.Bottom()};
            RECT clipped{};
            if (!IntersectRect(&clipped, &requested, &client)) return;
            HRGN part = CreateRectRgnIndirect(&clipped);
            if (!part) return;
            CombineRgn(damage, damage, part, RGN_OR);
            DeleteObject(part);
            hasDamage = true;
        };
        for (const auto& rectangle : Workflow::BuildProjectionDamageRects(
            transitions))
            addDamage(rectangle);
        const SIZE currentClient{client.right - client.left,
            client.bottom - client.top};
        if (!state.hasPreviousFunctionClient ||
            state.previousFunctionClient.cx != currentClient.cx ||
            state.previousFunctionClient.cy != currentClient.cy)
            addDamage({client.left, client.top, currentClient.cx,
                currentClient.cy});
        state.previousFunctionClient = currentClient;
        state.hasPreviousFunctionClient = true;
        if (damage)
        {
            if (hasDamage)
                RedrawWindow(window, nullptr, damage, RDW_INVALIDATE |
                    RDW_ERASE | RDW_ALLCHILDREN);
            DeleteObject(damage);
        }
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
    if (!functionPage) InvalidateRect(window, nullptr, FALSE);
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

void Populate(HWND window, PageState& state)
{
    KillTimer(window, kTransitionPlaybackTimerId);
    KillTimer(window, kAnimationPlaybackTimerId);
    state.transitionPlayback.Stop();
    state.animationPlayback.Stop();
    (void)state.previewDirty.Consume();
    state.model = Workflow::BuildWorkflowProjectionPageModel(state.context,
        *state.store, state.runtime->Graph());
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
        SetWindowTextW(GetDlgItem(window, kValuesId), ValuesText(values.dataValues).c_str());
        SetWindowTextW(GetDlgItem(window, kXValuesId),
            ValuesText(values.explicitXValues).c_str());
        SendDlgItemMessageW(window, kXModeId, CB_SETCURSEL, values.xMode, 0);
        SendDlgItemMessageW(window, kValueModeId, CB_SETCURSEL,
            values.valueMode, 0);
        {
            std::wstring count = Tr(L"Count: ", L"資料筆數：");
            count += std::to_wstring(values.dataValues.size());
            SetWindowTextW(GetDlgItem(window, kCountId), count.c_str());
        }
        break;
    case Workflow::EditorTarget::Chart:
        SetWindowTextW(GetDlgItem(window, kTargetLabelId),
            nodeName(state.model.relatedDataNode,
                Tr(L"Connected data", L"已連接資料")).c_str());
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
                kAxisTitleColorId, kBackgroundImageEnabledId,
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
        SetWindowTextW(GetDlgItem(window, kFunctionExpressionId),
            values.functionExpression.c_str());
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
        for (const int id : {kFunctionPointEnabledId,
            kFunctionTangentEnabledId, kFunctionFirstEnabledId,
            kFunctionSecondEnabledId, kFunctionIntegralEnabledId})
            InvalidateRect(GetDlgItem(window, id), nullptr, FALSE);
        break;
    case Workflow::EditorTarget::Transition:
        PopulateTransitionModeCombo(GetDlgItem(window, kTransitionModeId),
            values);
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
        values.functionExpression = ControlText(GetDlgItem(window,
            kFunctionExpressionId));
        values.functionViewportMode = static_cast<int>(SendDlgItemMessageW(
            window, kFunctionViewportModeId, CB_GETCURSEL, 0, 0));
        values.functionShowAsymptotes = state.values.functionShowAsymptotes;
        if (values.functionExpression.empty() ||
            values.functionExpression.size() > 512 ||
            !FunctionExpression::ParseExpression(values.functionExpression).valid)
            return error = Tr(L"The function expression is invalid.",
                L"函數運算式無效。"), false;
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
        return true;
    case Workflow::EditorTarget::Analysis:
        values.meanLineEnabled = state.values.meanLineEnabled;
        values.aboveBelowMeanEnabled = state.values.aboveBelowMeanEnabled;
        values.meanDifferenceAreaFillEnabled =
            state.values.meanDifferenceAreaFillEnabled;
        values.sdBandEnabled = state.values.sdBandEnabled;
        values.regressionEnabled = state.values.regressionEnabled;
        values.residualLinesEnabled = state.values.residualLinesEnabled;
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
        return true;
    case Workflow::EditorTarget::Transition:
    {
        values.transitionMode = SelectedComboItemData(GetDlgItem(window,
            kTransitionModeId));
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
        const bool validTransitionProgress = GetNumber(GetDlgItem(window,
            kTransitionProgressId), values.transitionProgress);
        if (values.transitionMode < 0 || values.transitionMode > 5 ||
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
    SetWindowTextW(GetDlgItem(window, kStatusId), status.empty()
        ? GetString(UIStringKey::Ready).data() : status.c_str());
    if (state.previewDirty.IsDirty())
    {
        const HWND preview = GetDlgItem(window, kPreviewSurfaceId);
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
    Layout(window, state);
    state.previewDirty.Mark(Workflow::PreviewDirtyReason::Visual);
    std::wstring status;
    if (state.callback)
        state.callback(WorkflowProjectionPageEvent::PreviewStateChanged,
            state.context, state.values, status, state.callbackContext);
    SetWindowTextW(GetDlgItem(window, kStatusId), status.empty()
        ? GetString(UIStringKey::Ready).data() : status.c_str());
    if (state.previewDirty.IsDirty())
    {
        InvalidateRect(GetDlgItem(window, kPreviewSurfaceId), nullptr, FALSE);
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
        InvalidateRect(GetDlgItem(window, kPreviewSurfaceId), nullptr, FALSE);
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

void DrawDarkButton(const DRAWITEMSTRUCT& item)
{
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    const bool hovered = (item.itemState & ODS_HOTLIGHT) != 0;
    const bool semanticToggle = GetPropW(item.hwndItem,
        kSemanticToggleProperty) != nullptr;
    const COLORREF fill = pressed ? Workflow::WorkspaceUI::Pressed :
        hovered ? Workflow::WorkspaceUI::Hover :
        Workflow::WorkspaceUI::ControlBackground;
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
        item.CtlID == kFunctionColorId;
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
        Workflow::WorkspaceUI::Selected : kInputColor);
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
    if (!ReadValues(window, state, values, status) || !state.callback ||
        !state.callback(WorkflowProjectionPageEvent::Apply, state.context,
            values, status, state.callbackContext))
    {
        SetWindowTextW(GetDlgItem(window, kStatusId), status.empty()
            ? Tr(L"Unable to apply the Workflow draft.",
                L"無法套用工作流程草稿。") : status.c_str());
        return;
    }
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
    case WM_COMMAND:
    {
        if (!state) break;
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
            if (state->callback && state->callback(
                WorkflowProjectionPageEvent::ImportData, state->context,
                ignored, status, state->callbackContext))
                Populate(window, *state);
            else if (!status.empty())
                SetWindowTextW(GetDlgItem(window, kStatusId), status.c_str());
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
        if (state->context.editorTarget == Workflow::EditorTarget::Function &&
            !state->populating)
        {
            const int id = LOWORD(wParam);
            const int notification = HIWORD(wParam);
            if (notification == BN_CLICKED && id >= kFunctionMathFirstId &&
                id < kFunctionMathFirstId + static_cast<int>(
                    FunctionMathPadButtons().size()))
            {
                const auto& button = FunctionMathPadButtons()[static_cast<
                    std::size_t>(id - kFunctionMathFirstId)];
                ApplyFunctionExpressionAction(window,
                    {button.kind, std::wstring(button.token)});
                return 0;
            }
            if (notification == BN_CLICKED &&
                (id == kFunctionCoefficientId ||
                 id == kFunctionExponentId))
            {
                ApplyFunctionExpressionAction(window,
                    {id == kFunctionCoefficientId ?
                        MathPadActionKind::Coefficient :
                        MathPadActionKind::Exponent,
                     ControlText(GetDlgItem(window,
                         kFunctionContextNumberId))});
                return 0;
            }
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
                if (state->context.activeNodeId)
                    g_functionAnalysisStates[*state->context.activeNodeId] =
                        state->values.functionAnalysis;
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
                 id == kFunctionIntegralUpperEndId))
            {
                UpdateFunctionAnalysis(window, *state);
                return 0;
            }
            const bool changed =
                (notification == EN_CHANGE &&
                 (id == kFunctionExpressionId || id == kFunctionXMinId ||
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
        if (state->context.editorTarget == Workflow::EditorTarget::Transition &&
            !state->populating)
        {
            const int id = LOWORD(wParam);
            const int notification = HIWORD(wParam);
            const bool changed =
                (notification == CBN_SELCHANGE &&
                    (id == kTransitionModeId || id == kTransitionEasingId ||
                     id == kTransitionStrategyId ||
                     id == kTransitionAppearanceId ||
                     id == kTransitionQualityId)) ||
                (notification == EN_CHANGE &&
                    (id == kTransitionProgressId ||
                     id == kTransitionDurationId ||
                     id == kTransitionFluidityId ||
                     id == kTransitionEventProgressId ||
                     id == kTransitionPointStartId ||
                     id == kTransitionPointEndId ||
                     id == kTransitionIntegralStartId ||
                     id == kTransitionIntegralEndId));
            if (changed)
            {
                if (id == kTransitionModeId || id == kTransitionStrategyId ||
                    id == kTransitionAppearanceId)
                {
                    if (id == kTransitionModeId)
                        state->values.transitionMode = SelectedComboItemData(
                            GetDlgItem(window, kTransitionModeId));
                    else if (id == kTransitionStrategyId)
                        state->values.transitionStrategySelection =
                            SelectedComboItemData(GetDlgItem(window,
                                kTransitionStrategyId));
                    else state->values.transitionAppearanceMode =
                        SelectedComboItemData(GetDlgItem(window,
                            kTransitionAppearanceId));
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
            (changedId == kWidthId || changedId == kHeightId ||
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
             changedId == kAxisTitleSizeId || changedId == kBackgroundImagePathId ||
             changedId == kBackgroundImageOpacityId || changedId == kBackgroundImageScaleId ||
             changedId == kBoxFillOpacityId || changedId == kBoxBorderWidthId ||
             changedId == kBoxMedianWidthId || changedId == kBoxWhiskerWidthId ||
             changedId == kBoxWhiskerCapSizeId || changedId == kHeatmapValueLabelSizeId);
        const bool styleCombo = changedNotification == CBN_SELCHANGE &&
            (changedId == kLineStyleId || changedId == kMarkerShapeId ||
             changedId == kAxisLabelColorModeId || changedId == kAxisTitleColorModeId ||
             changedId == kBackgroundImageFitId || changedId == kBarColorModeId);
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
              (chartEdit || chartCombo)) ||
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
        if (state->context.editorTarget == Workflow::EditorTarget::Style &&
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
                 id == kRegressionEnabledId || id == kResidualLinesEnabledId);
            const bool edit = notification == EN_CHANGE &&
                (id == kMeanAreaOpacityId || id == kSdMultiplierId ||
                 id == kOutlierIqrId || id == kOutlierZId ||
                 id == kOutlierSizeId);
            const bool combo = notification == CBN_SELCHANGE &&
                id == kOutlierModeId;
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
            if (item->CtlID == kPreviewSurfaceId)
            {
                const int width = (std::max)(item->rcItem.right -
                    item->rcItem.left, 1L);
                const int height = (std::max)(item->rcItem.bottom -
                    item->rcItem.top, 1L);
                HDC frame = CreateCompatibleDC(item->hDC);
                HBITMAP bitmap = frame ? CreateCompatibleBitmap(item->hDC,
                    width, height) : nullptr;
                HGDIOBJ previous = frame && bitmap
                    ? SelectObject(frame, bitmap) : nullptr;
                HDC target = frame && bitmap ? frame : item->hDC;
                RECT targetRect{0, 0, width, height};
                HBRUSH brush = CreateSolidBrush(Workflow::WorkspaceUI::Background);
                FillRect(target, &targetRect, brush);
                DeleteObject(brush);
                WorkflowProjectionPageValues values = state->values;
                values.previewHdc = target;
                values.previewRect = targetRect;
                std::wstring ignored;
                if (state->callback)
                    state->callback(WorkflowProjectionPageEvent::RenderPreview,
                        state->context, values, ignored, state->callbackContext);
                if (state->context.editorTarget == Workflow::EditorTarget::Function)
                {
                    state->values.functionPreviewPlot =
                        values.functionPreviewPlot;
                    state->values.functionPreviewXMinimum =
                        values.functionPreviewXMinimum;
                    state->values.functionPreviewXMaximum =
                        values.functionPreviewXMaximum;
                    state->values.functionPreviewInteractionValid =
                        values.functionPreviewInteractionValid;
                }
                brush = CreateSolidBrush(Workflow::WorkspaceUI::ControlBorder);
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
            if (state->context.editorTarget == Workflow::EditorTarget::Function)
            {
                if (GetClipBox(reinterpret_cast<HDC>(wParam), &damage) != ERROR)
                    FillRect(reinterpret_cast<HDC>(wParam), &damage,
                        state->background);
            }
            else
            {
                GetClientRect(window, &damage);
                FillRect(reinterpret_cast<HDC>(wParam), &damage,
                    state->background);
            }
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
        break;
    case WM_DESTROY:
        if (state)
        {
            KillTimer(window, kTransitionPlaybackTimerId);
            KillTimer(window, kAnimationPlaybackTimerId);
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
