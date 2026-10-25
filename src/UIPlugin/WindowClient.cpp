#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <shlobj.h>

#include <algorithm>
#include <cassert>
#include <charconv>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <cstdio>
#include <initializer_list>
#include <iomanip>
#include <limits>
#include <functional>
#include <optional>
#include <set>
#include <sstream>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <unordered_map>
#include <vector>

#include "DataViewPresentation.h"

#include "plugin2.h"
#include "ColorRule.h"
#include "ObservationStyle.h"
#include "UIStrings.h"
#include "WorkflowWindow.h"
#include "WorkflowProjectionPageWindow.h"
#include "CompositeEditorWindow.h"
#include "Workflow/WorkflowEditorBinding.h"
#include "Application/WorkflowEditorAdapter.h"
#include "Workflow/WorkflowImportAdapter.h"
#include "Workflow/VisualProjectionContextResolver.h"
#include "Workflow/GeneratedVisualResolver.h"
#include "MathematicalAnimationRenderer.h"
#include "MathematicalAnimationFormalTransport.h"
#include "MatrixCalculationFormalTransport.h"
#include "Workflow/CrossVisualTransitionRuntime.h"
#include "Workflow/LiquidTransitionAppearance.h"
#include "Workflow/WorkflowLauncherUI.h"
#include "PR61HotfixDiagnostics.h"
#include "Workflow/VisualModifierDraft.h"
#include "OpenEditorProtocol.h"
#include "BezierCurve.h"
#include "BoxPlotStats.h"
#include "BoxPlotPresentation.h"
#include "Statistics.h"
#include "AboveBelowMean.h"
#include "BarPresentation.h"
#include "AreaGeometry.h"
#include "MeanDifferenceArea.h"
#include "StatisticalInterval.h"
#include "StandardDeviationBand.h"
#include "StatisticalOutlier.h"
#include "ResidualGeometry.h"
#include "ResidualLine.h"
#include "RegressionPresentation.h"
#include "LineClipping.h"
#include "ColorCodec.h"
#include "InspectorLayoutState.h"
#include "Animation/AnimationRuntime.h"
#include "Animation/AnimatedLineGeometry.h"
#include "Animation/AnimationCapabilities.h"
#include "Animation/AnimationUIPresentation.h"
#include "Pr23RuntimeAudit.h"
#include "XDataStorage.h"
#include "ChartSegmentTopology.h"
#include "XYDataModel.h"
#include "DataTransform.h"
#include "DataImportWorkflow.h"
#include "DataImportCommit.h"
#include "AxisTextLayout.h"
#include "CurveLayer.h"
#include "FunctionRuntime.h"
#include "MathematicalRelation.h"
#include "MathematicalRelationAnalysis.h"
#include "FunctionAnalysis.h"
#include "FunctionTransition.h"
#include "FunctionViewport.h"
#include "CartesianNumericMapper.h"
#include "FunctionEditorCore.h"
#include "FunctionEditorWindow.h"
#include "MatrixEditorWindow.h"
#include "FunctionAsymptoteGeometry.h"
#include "FunctionAnimationGeometry.h"
#include "DashedLineGeometry.h"
#include "CurvePresentation.h"
#include "InspectorControlIds.h"
#include "InspectorControlRegistry.h"
#include "InspectorPaintPolicy.h"
#include "ImageResource.h"
#include "ImagePlacement.h"
#include "MatrixData.h"
#include "HeatmapGeometry.h"
#include "HeatmapPresentation.h"
#include "HeatmapMatrixLayout.h"
#include "NormalDistribution.h"
#include "NormalDistributionGeometry.h"
#include "NormalDistributionPresentation.h"
#include "DistributionCurve.h"
#include "ChartType.h"
#include "CompositeSnapshot.h"
#include "CompositeBoundedTransport.h"
#include "PresentationOpacity.h"
#include "Workflow/GeneratedVisualFormalTransport.h"
#include "Workflow/TemporalVisualSequence.h"
#include "Workflow/StableFunctionSampling.h"
#include "Workflow/FunctionTransitionGeometry.h"
#include "Workflow/EditorStateTransitionGeometry.h"
#include "Workflow/ResolvedVisualPresentation.h"
#include "Workflow/RelationSamplingWorkflowNode.h"
#include "CompositeTransportStage.h"
#include "Workflow/CompositeWorkflowNode.h"
#include "EditorState.h"

namespace
{
constexpr LPCWSTR kWindowClassName = kDataVisualizationEditorWindowClass;
constexpr wchar_t kWindowTitle[] = L"DataVisualization";
constexpr wchar_t kWorkflowLauncherClassName[] =
    L"DataVisualizationWorkflowLauncher";
constexpr wchar_t kWorkflowLauncherTitle[] = L"DataVisualization Workflow";
constexpr int kOpenWorkflowButtonId = 1;
constexpr wchar_t kWorkflowLauncherButtonProperty[] =
    L"DataVisualization.WorkflowLauncher.OpenButton";
constexpr Workflow::WindowClientRole kLegacyWindowClientRole =
    Workflow::WindowClientRole::LegacyEditor;
constexpr Workflow::WindowClientRole kWorkflowLauncherRole =
    Workflow::WindowClientRole::WorkflowLauncher;
constexpr wchar_t kBasicSEffectName[] = L"Data Visualization";
constexpr wchar_t kTypeItemName[] = L"Type";
constexpr wchar_t kWidthItemName[] = L"Width";
constexpr wchar_t kHeightItemName[] = L"Height";
constexpr wchar_t kCountItemName[] = L"Count";
constexpr wchar_t kDynamicDataItemName[] = L"Dynamic Data";
constexpr wchar_t kDataXModeItemName[] = L"Data X Mode";
constexpr wchar_t kXDataItemName[] = L"X Data";
constexpr wchar_t kValueModeItemName[] = L"Value Mode";
constexpr int kMinimumWidth = 200;
constexpr int kMaximumWidth = 3840;
constexpr int kMinimumHeight = 200;
constexpr int kMaximumHeight = 2160;

struct SerializedDataPoint
{
    float value = 0.0f;
    uint32_t color = 0; // Explicit probe encoding: 0x00RRGGBB.
};

struct SerializedDataset100V1 { uint32_t version = 1; uint32_t count = 0; SerializedDataPoint points[100]{}; };
struct SerializedDataset100V2 { uint32_t version = 2; uint32_t count = 0; uint32_t colorMode = 0; uint32_t unifiedColor = 0x003769B9; uint32_t palette = 0; uint32_t gradientStartColor = 0x003769B9; uint32_t gradientEndColor = 0x00DB7342; SerializedDataPoint points[100]{}; };
struct SerializedDataset100 { uint32_t version = 3, count = 0, colorMode = 0, unifiedColor = 0x003769B9, palette = 0, gradientStartColor = 0x003769B9, gradientEndColor = 0x00DB7342, opacityMode = 0, unifiedOpacity = 100, indexStartOpacity = 100, indexEndOpacity = 100, valueMinOpacity = 100, valueMaxOpacity = 100, centerOpacity = 100, edgeOpacity = 100; SerializedDataPoint points[100]{}; };
static_assert(sizeof(SerializedDataset100V1) == 808);
static_assert(sizeof(SerializedDataset100V2) == 828); static_assert(sizeof(SerializedDataset100) == 860 && sizeof(SerializedDataset100) <= 1024);

constexpr int kStatusValueId = 1001;
constexpr int kChartTypeComboId = 1002;
constexpr int kWidthEditId = 1003;
constexpr int kHeightEditId = 1004;
constexpr int kRefreshButtonId = 1005;
constexpr int kApplyButtonId = 1006;
constexpr int kSafeControlBaseId = 1400;
constexpr int kDataRefreshButtonId = 1501;
constexpr int kDataApplyButtonId = 1502;
constexpr int kCancelButtonId = 1008;
constexpr int kDataAddButtonId = 1590;
constexpr int kDataXModeLabelId = 1591;
constexpr int kDataXModeComboId = 1592;
constexpr int kDataImportButtonId = 1594;
constexpr int kValueModeLabelId = 1595;
constexpr int kValueModeComboId = 1596;
constexpr int kValueModeDescriptionId = 1597;
constexpr wchar_t kDataImportWindowClassName[] = L"BasicSDataImportWindow";
constexpr int kImportInfoId = 5100;
constexpr int kImportHeaderLabelId = 5101;
constexpr int kImportHeaderComboId = 5102;
constexpr int kImportXLabelId = 5103;
constexpr int kImportXComboId = 5104;
constexpr int kImportYLabelId = 5105;
constexpr int kImportYComboId = 5106;
constexpr int kImportPreviewLabelId = 5107;
constexpr int kImportPreviewEditId = 5108;
constexpr int kImportRowsId = 5109;
constexpr int kImportStatusId = 5110;
constexpr int kImportAcceptId = 5111;
constexpr int kImportCancelId = 5112;
// Dynamic row IDs require four IDs for each of the 100 supported rows.  Keep
// this range disjoint from every fixed Inspector control ID; the former 1600
// range collided with Style/Animation controls beginning at row 25.
using namespace InspectorControlIds;
constexpr int kPaletteLabelId = 1700;
constexpr int kPaletteComboId = 1701;
constexpr int kApplyPaletteButtonId = 1702;
constexpr int kResetPaletteButtonId = 1703;
constexpr int kColorModeLabelId = 1720, kColorModeComboId = 1721, kUnifiedLabelId = 1722, kUnifiedSwatchId = 1723, kUnifiedChooseId = 1724;
constexpr int kGradientStartLabelId = 1725, kGradientStartSwatchId = 1726, kGradientStartChooseId = 1727, kGradientEndLabelId = 1728, kGradientEndSwatchId = 1729, kGradientEndChooseId = 1730;
constexpr int kOpacityModeLabelId = 1731, kOpacityModeComboId = 1732, kOpacityValueLabelId = 1733, kOpacityValueEdit1 = 1734, kOpacityValueEdit2 = 1735;
constexpr int kAnimationEnabledId = 1800;
constexpr int kAnimationModeId = 1801;
constexpr int kAnimationProgressId = 1802;
constexpr int kAnimationEasingId = 1803;
constexpr int kAnimationRevealId = 1804;
constexpr int kAnimationGrowModeId = 1805;
constexpr int kAnimationLabelBaseId = 1810;
constexpr int kCurveEditorId = 1820;
constexpr int kCurveResetButtonId = 1821;
constexpr int kCurvePoint1XId = 1822, kCurvePoint1YId = 1823, kCurvePoint2XId = 1824, kCurvePoint2YId = 1825;
constexpr int kCurveNumericLabelBaseId = 1830;
constexpr int kAnimationStartId = 1840, kAnimationEndId = 1841, kCurveAddPointId = 1842, kCurveRemovePointId = 1843;
constexpr int kCurvePlayId = 1844, kCurveStopId = 1845, kCurveLoopId = 1846, kCurveDurationId = 1847, kCurveTangentModeId = 1848;
constexpr int kCurveNodeTimeId = 1849, kCurveNodeValueId = 1850, kCurveInXId = 1851, kCurveInYId = 1852, kCurveOutXId = 1853, kCurveOutYId = 1854;
constexpr int kCurveNodeLabelBaseId = 1860;
constexpr int kAnimationStartLabelId = 1868, kAnimationEndLabelId = 1869, kCurveDurationLabelId = 1870;
constexpr int kFormalProgressExplanationId = 1871, kEditorPreviewExplanationId = 1872;
constexpr int kFormalAnimationTitleId = 1873, kFormalProgressStatusId = 1874;
constexpr int kBoxOrientationLabelId = 1902, kBoxOrientationComboId = 1903, kBoxWhiskerModeLabelId = 1904, kBoxWhiskerModeComboId = 1905, kBoxWidthLabelId = 1906, kBoxWidthEditId = 1907;
constexpr int kBoxFillColorLabelId = 1910, kBoxFillColorButtonId = 1911, kBoxFillOpacityLabelId = 1912, kBoxFillOpacityEditId = 1913;
constexpr int kBoxBorderColorLabelId = 1914, kBoxBorderColorButtonId = 1915, kBoxBorderWidthLabelId = 1916, kBoxBorderWidthEditId = 1917;
constexpr int kBoxMedianColorLabelId = 1918, kBoxMedianColorButtonId = 1919, kBoxMedianWidthLabelId = 1920, kBoxMedianWidthEditId = 1921;
constexpr int kBoxWhiskerColorLabelId = 1922, kBoxWhiskerColorButtonId = 1923, kBoxWhiskerWidthLabelId = 1924, kBoxWhiskerWidthEditId = 1925, kBoxWhiskerCapSizeLabelId = 1926, kBoxWhiskerCapSizeEditId = 1927;
constexpr int kMeanLineEnabledId = 1930, kMeanLineColorLabelId = 1931, kMeanLineColorButtonId = 1932, kMeanLineWidthLabelId = 1933, kMeanLineWidthEditId = 1934, kMeanLineOpacityLabelId = 1935, kMeanLineOpacityEditId = 1936, kMeanLineStyleLabelId = 1937, kMeanLineStyleComboId = 1938;
constexpr int kAboveBelowMeanEnabledId = 1940, kAboveMeanColorLabelId = 1941, kAboveMeanColorButtonId = 1942, kBelowMeanColorLabelId = 1943, kBelowMeanColorButtonId = 1944;
constexpr int kMeanDifferenceAreaFillEnabledId = 1945, kMeanAreaOpacityLabelId = 1946, kMeanAreaOpacityEditId = 1947;
constexpr int kStyleApplyChangesButtonId = 1948;
constexpr int kRegressionEnabledId = 1950, kRegressionColorLabelId = 1951, kRegressionColorButtonId = 1952, kRegressionWidthLabelId = 1953, kRegressionWidthEditId = 1954, kRegressionOpacityLabelId = 1955, kRegressionOpacityEditId = 1956, kRegressionStyleLabelId = 1957, kRegressionStyleComboId = 1958;
constexpr int kOutlierDetectionLabelId = 1960, kOutlierDetectionComboId = 1961, kOutlierIqrLabelId = 1962, kOutlierIqrEditId = 1963, kOutlierZLabelId = 1964, kOutlierZEditId = 1965, kOutlierColorLabelId = 1966, kOutlierColorButtonId = 1967, kOutlierSizeLabelId = 1968, kOutlierSizeEditId = 1969;
constexpr int kResidualLinesEnabledId = 1970, kResidualLineColorLabelId = 1971, kResidualLineColorButtonId = 1972, kResidualLineWidthLabelId = 1973, kResidualLineWidthEditId = 1974, kResidualLineOpacityLabelId = 1975, kResidualLineOpacityEditId = 1976, kResidualLineStyleLabelId = 1977, kResidualLineStyleComboId = 1978;
constexpr int kRegressionFormulaEnabledId = 2370, kRegressionRSquaredEnabledId = 2371;
constexpr int kRegressionResidualBandEnabledId = 2372, kRegressionResidualThresholdLabelId = 2373, kRegressionResidualThresholdEditId = 2374;
constexpr int kRegressionResidualBandColorLabelId = 2375, kRegressionResidualBandColorButtonId = 2376, kRegressionResidualBandOpacityLabelId = 2377, kRegressionResidualBandOpacityEditId = 2378;
constexpr int kRegressionResidualOutlierHighlightId = 2379, kRegressionResidualThresholdHelpId = 2380, kRegressionResidualOutlierHelpId = 2381;
constexpr int kSdBandEnabledId = 1980, kSdCustomMultiplierLabelId = 1983, kSdCustomMultiplierEditId = 1984;
constexpr int kSdBandColorLabelId = 1985, kSdBandColorButtonId = 1986, kSdBandOpacityLabelId = 1987, kSdBandOpacityEditId = 1988, kSdBoundaryLinesEnabledId = 1989;
constexpr int kSdBoundaryColorLabelId = 1990, kSdBoundaryColorButtonId = 1991, kSdBoundaryWidthLabelId = 1992, kSdBoundaryWidthEditId = 1993, kSdBoundaryStyleLabelId = 1994, kSdBoundaryStyleComboId = 1995;
constexpr int kSdModeLabelId = 1996, kSdModeComboId = 1997;
constexpr int kXAxisTitleLabelId = 2000, kXAxisTitleEnabledId = 2001, kXAxisTitleTextId = 2002;
constexpr int kYAxisTitleLabelId = 2003, kYAxisTitleEnabledId = 2004, kYAxisTitleTextId = 2005;
constexpr int kAxisStylingLabelId = 2010, kShowXAxisId = 2011, kShowYAxisId = 2012;
constexpr int kAxisColorLabelId = 2013, kAxisColorButtonId = 2014, kAxisWidthLabelId = 2015, kAxisWidthEditId = 2016, kAxisOpacityLabelId = 2017, kAxisOpacityEditId = 2018;
constexpr int kShowXTicksId = 2019, kShowYTicksId = 2020, kTickLengthLabelId = 2021, kTickLengthEditId = 2022;
constexpr int kShowXLabelsId = 2023, kShowYLabelsId = 2024, kAxisLabelSizeLabelId = 2025, kAxisLabelSizeEditId = 2026;
constexpr int kAxisLabelColorModeLabelId = 2027, kAxisLabelColorModeComboId = 2028, kAxisLabelColorLabelId = 2029, kAxisLabelColorButtonId = 2030;
constexpr int kAxisTitleSizeLabelId = 2031, kAxisTitleSizeEditId = 2032, kAxisTitleColorModeLabelId = 2033, kAxisTitleColorModeComboId = 2034, kAxisTitleColorLabelId = 2035, kAxisTitleColorButtonId = 2036;
constexpr int kBarBaselineModeLabelId = 2040, kBarBaselineModeComboId = 2041;
constexpr int kCustomBarBaselineLabelId = 2042, kCustomBarBaselineEditId = 2043;
constexpr int kBarColorModeLabelId = 2044, kBarColorModeComboId = 2045;
constexpr int kPositiveBarColorLabelId = 2046, kPositiveBarColorButtonId = 2047;
constexpr int kNegativeBarColorLabelId = 2048, kNegativeBarColorButtonId = 2049;
constexpr int kHeatmapRowsLabelId = 2300, kHeatmapRowsEditId = 2301;
constexpr int kHeatmapColumnsLabelId = 2302, kHeatmapColumnsEditId = 2303;
constexpr int kHeatmapExpectedCountId = 2304;
constexpr int kHeatmapLowColorLabelId = 2305, kHeatmapLowColorButtonId = 2306;
constexpr int kHeatmapHighColorLabelId = 2307, kHeatmapHighColorButtonId = 2308;
constexpr int kHeatmapCellSpacingLabelId = 2309, kHeatmapCellSpacingEditId = 2310;
constexpr int kHeatmapValueLabelsEnabledId = 2311;
constexpr int kHeatmapValueLabelColorLabelId = 2312, kHeatmapValueLabelColorButtonId = 2313;
constexpr int kHeatmapValueLabelSizeLabelId = 2314, kHeatmapValueLabelSizeEditId = 2315;
constexpr int kHeatmapCategoryLabelsEnabledId = 2316;
constexpr int kHeatmapRowLabelsLabelId = 2317, kHeatmapRowLabelsEditId = 2318;
constexpr int kHeatmapColumnLabelsLabelId = 2319, kHeatmapColumnLabelsEditId = 2320;
constexpr int kHeatmapLegendEnabledId = 2321;
constexpr int kHeatmapLabelTimingLabelId = 2322, kHeatmapLabelTimingComboId = 2323;
constexpr int kHeatmapDefaultValueLabelId = 2324, kHeatmapDefaultValueEditId = 2325;
constexpr int kHeatmapRevealPatternLabelId = 2326, kHeatmapRevealPatternComboId = 2327;
constexpr int kHeatmapRevealTimingLabelId = 2328, kHeatmapRevealTimingComboId = 2329;
constexpr int kDistributionExtentLabelId = 2330, kDistributionExtentEditId = 2331;
constexpr int kDistributionCurveColorLabelId = 2332, kDistributionCurveColorButtonId = 2333, kDistributionCurveWidthLabelId = 2334, kDistributionCurveWidthEditId = 2335;
constexpr int kDistributionBaselineEnabledId = 2336, kDistributionBaselineColorLabelId = 2337, kDistributionBaselineColorButtonId = 2338, kDistributionBaselineWidthLabelId = 2339, kDistributionBaselineWidthEditId = 2340;
constexpr int kDistributionMeanEnabledId = 2341, kDistributionMeanColorLabelId = 2342, kDistributionMeanColorButtonId = 2343, kDistributionMeanWidthLabelId = 2344, kDistributionMeanWidthEditId = 2345;
constexpr int kDistributionSigmaEnabledId = 2346, kDistributionSigmaColorLabelId = 2347, kDistributionSigmaColorButtonId = 2348, kDistributionSigmaWidthLabelId = 2349, kDistributionSigmaWidthEditId = 2350;
constexpr int kDistributionFillEnabledId = 2351, kDistributionFillColorLabelId = 2352, kDistributionFillColorButtonId = 2353, kDistributionFillOpacityLabelId = 2354, kDistributionFillOpacityEditId = 2355;
constexpr int kDistributionSigmaLabelsId = 2356, kDistributionPercentageLabelsId = 2357, kDistributionPercentageModeLabelId = 2358, kDistributionPercentageModeComboId = 2359;
constexpr int kDistributionModelDescriptionId = 2360, kDistributionStatusId = 2361;
constexpr int kDistributionFitModeLabelId = 2390, kDistributionFitModeComboId = 2391;
constexpr int kKdeBandwidthModeLabelId = 2392, kKdeBandwidthModeComboId = 2393;
constexpr int kKdeManualBandwidthLabelId = 2394, kKdeManualBandwidthEditId = 2395;
constexpr int kKdeBandwidthStatusId = 2396;
constexpr int kKdeCurveColorLabelId = 2397, kKdeCurveColorButtonId = 2398;
constexpr int kKdeCurveWidthLabelId = 2399, kKdeCurveWidthEditId = 2400;
constexpr int kKdeRegionsEnabledId = 2401, kKdeRegionSelectionLabelId = 2402,
    kKdeRegionSelectionComboId = 2403, kKdeBoundariesEnabledId = 2404,
    kKdeLabelsEnabledId = 2405, kKdeRegionColorLabelId = 2406,
    kKdeRegionColorButtonId = 2407, kKdeRegionOpacityLabelId = 2408,
    kKdeRegionOpacityEditId = 2409;
constexpr int kAnimationControlIds[] = {
    kAnimationLabelBaseId, kAnimationLabelBaseId + 1, kAnimationLabelBaseId + 2, kAnimationLabelBaseId + 3, kAnimationLabelBaseId + 4, kAnimationLabelBaseId + 5,
    kAnimationEnabledId, kAnimationModeId, kAnimationProgressId, kAnimationEasingId, kAnimationRevealId, kAnimationGrowModeId,
    kCurveNumericLabelBaseId, kCurveNumericLabelBaseId + 1, kCurveNumericLabelBaseId + 2, kCurveNumericLabelBaseId + 3, kCurveNumericLabelBaseId + 4,
    kCurveEditorId, kCurveResetButtonId, kCurvePoint1XId, kCurvePoint1YId, kCurvePoint2XId, kCurvePoint2YId,
    kAnimationStartLabelId, kAnimationStartId, kAnimationEndLabelId, kAnimationEndId,
    kCurveAddPointId, kCurveRemovePointId, kCurvePlayId, kCurveStopId, kCurveLoopId, kCurveDurationLabelId, kCurveDurationId,
    kFormalAnimationTitleId, kFormalProgressStatusId, kFormalProgressExplanationId, kEditorPreviewExplanationId,
    kCurveNodeLabelBaseId, kCurveNodeLabelBaseId + 1, kCurveNodeLabelBaseId + 2, kCurveNodeLabelBaseId + 3, kCurveNodeLabelBaseId + 4, kCurveNodeLabelBaseId + 5, kCurveNodeLabelBaseId + 6,
    kCurveNodeTimeId, kCurveNodeValueId, kCurveInXId, kCurveInYId, kCurveOutXId, kCurveOutYId, kCurveTangentModeId
};

constexpr int kNavigationTitleId = 1101;
constexpr int kDataButtonId = 1102;
constexpr int kChartButtonId = 1103;
constexpr int kStyleButtonId = 1104;
constexpr int kAnimationButtonId = 1105;
constexpr int kSettingsButtonId = 1106;
constexpr int kWorkflowButtonId = 1107;
constexpr int kPreviewLabelId = 1201;
constexpr int kInspectorTitleId = 1301;
constexpr int kConnectionLabelId = 1302;
constexpr int kStatusLabelId = 1303;
constexpr int kChartTypeLabelId = 1304;
constexpr int kWidthLabelId = 1305;
constexpr int kHeightLabelId = 1306;
constexpr int kBackgroundPreviewId = 1310;
constexpr int kBackgroundChooseId = 1311;
constexpr int kSeparatorPreviewId = 1312;
constexpr int kSeparatorChooseId = 1313;
constexpr int kResetThemeId = 1314;
constexpr int kBackgroundLabelId = 1315;
constexpr int kSeparatorLabelId = 1316;
constexpr int kButtonFillPreviewId = 1317;
constexpr int kButtonFillChooseId = 1318;
constexpr int kButtonBorderPreviewId = 1319;
constexpr int kButtonBorderChooseId = 1320;
constexpr int kButtonTextPreviewId = 1321;
constexpr int kButtonTextChooseId = 1322;
constexpr int kButtonCornerRadiusLabelId = 1323;
constexpr int kButtonCornerRadiusEditId = 1324;
constexpr int kButtonFillLabelId = 1325;
constexpr int kButtonBorderLabelId = 1326;
constexpr int kButtonTextLabelId = 1327;
constexpr int kInputFillPreviewId = 1328;
constexpr int kInputFillChooseId = 1329;
constexpr int kInputBorderPreviewId = 1330;
constexpr int kInputBorderChooseId = 1331;
constexpr int kInputTextPreviewId = 1332;
constexpr int kInputTextChooseId = 1333;
constexpr int kInputCornerRadiusLabelId = 1334;
constexpr int kInputCornerRadiusEditId = 1335;
constexpr int kInputFillLabelId = 1336;
constexpr int kInputBorderLabelId = 1337;
constexpr int kInputTextLabelId = 1338;
constexpr int kUILanguageLabelId = 1339;
constexpr int kUILanguageComboId = 1340;
constexpr int kInspectorViewportId = 1341;
constexpr int kSettingsPageId = 1342;
constexpr int kAnimationPageId = 1343;
constexpr int kDataPageId = 1344;
constexpr int kChartPageId = 1345;
constexpr int kStylePageId = 1346;

constexpr int kDataControlIds[] = { kDataRefreshButtonId, kDataApplyButtonId, kDataAddButtonId, kDataImportButtonId };
constexpr int kBoxChartControlIds[] = { kBoxOrientationLabelId, kBoxOrientationComboId, kBoxWhiskerModeLabelId, kBoxWhiskerModeComboId, kBoxWidthLabelId, kBoxWidthEditId };
constexpr int kHeatmapChartControlIds[] = {
    kHeatmapRowsLabelId, kHeatmapRowsEditId, kHeatmapColumnsLabelId,
    kHeatmapColumnsEditId, kHeatmapExpectedCountId, kHeatmapLowColorLabelId,
    kHeatmapLowColorButtonId, kHeatmapHighColorLabelId, kHeatmapHighColorButtonId,
    kHeatmapCellSpacingLabelId, kHeatmapCellSpacingEditId,
    kHeatmapValueLabelsEnabledId, kHeatmapValueLabelColorLabelId,
    kHeatmapValueLabelColorButtonId, kHeatmapValueLabelSizeLabelId,
    kHeatmapValueLabelSizeEditId, kHeatmapCategoryLabelsEnabledId,
    kHeatmapRowLabelsLabelId, kHeatmapRowLabelsEditId,
    kHeatmapColumnLabelsLabelId, kHeatmapColumnLabelsEditId,
    kHeatmapLegendEnabledId, kHeatmapLabelTimingLabelId,
    kHeatmapLabelTimingComboId, kHeatmapDefaultValueLabelId,
    kHeatmapDefaultValueEditId, kHeatmapRevealPatternLabelId,
    kHeatmapRevealPatternComboId, kHeatmapRevealTimingLabelId,
    kHeatmapRevealTimingComboId };
constexpr int kDistributionStyleControlIds[] = {
    kDistributionFitModeLabelId, kDistributionFitModeComboId,
    kDistributionExtentLabelId, kDistributionExtentEditId,
    kDistributionCurveColorLabelId, kDistributionCurveColorButtonId,
    kDistributionCurveWidthLabelId, kDistributionCurveWidthEditId,
    kDistributionBaselineEnabledId, kDistributionBaselineColorLabelId,
    kDistributionBaselineColorButtonId, kDistributionBaselineWidthLabelId,
    kDistributionBaselineWidthEditId, kDistributionMeanEnabledId,
    kDistributionMeanColorLabelId, kDistributionMeanColorButtonId,
    kDistributionMeanWidthLabelId, kDistributionMeanWidthEditId,
    kDistributionSigmaEnabledId, kDistributionSigmaColorLabelId,
    kDistributionSigmaColorButtonId, kDistributionSigmaWidthLabelId,
    kDistributionSigmaWidthEditId, kDistributionFillEnabledId,
    kDistributionFillColorLabelId, kDistributionFillColorButtonId,
    kDistributionFillOpacityLabelId, kDistributionFillOpacityEditId,
    kDistributionSigmaLabelsId, kDistributionPercentageLabelsId,
    kDistributionPercentageModeLabelId, kDistributionPercentageModeComboId,
    kDistributionModelDescriptionId, kDistributionStatusId,
    kKdeBandwidthModeLabelId, kKdeBandwidthModeComboId,
    kKdeManualBandwidthLabelId, kKdeManualBandwidthEditId,
    kKdeBandwidthStatusId, kKdeCurveColorLabelId, kKdeCurveColorButtonId,
    kKdeCurveWidthLabelId, kKdeCurveWidthEditId, kKdeRegionsEnabledId,
    kKdeRegionSelectionLabelId, kKdeRegionSelectionComboId,
    kKdeBoundariesEnabledId, kKdeLabelsEnabledId,
    kKdeRegionColorLabelId, kKdeRegionColorButtonId,
    kKdeRegionOpacityLabelId, kKdeRegionOpacityEditId };
constexpr int kBarChartControlIds[] = { kBarBaselineModeLabelId, kBarBaselineModeComboId, kCustomBarBaselineLabelId, kCustomBarBaselineEditId };
constexpr int kBarStyleControlIds[] = { kBarColorModeLabelId, kBarColorModeComboId, kPositiveBarColorLabelId, kPositiveBarColorButtonId, kNegativeBarColorLabelId, kNegativeBarColorButtonId };
constexpr int kAxisTitleControlIds[] = { kXAxisTitleLabelId, kXAxisTitleEnabledId,
    kXAxisTitleTextId, kYAxisTitleLabelId, kYAxisTitleEnabledId, kYAxisTitleTextId };
constexpr int kBoxStyleControlIds[] = { kBoxFillColorLabelId, kBoxFillColorButtonId, kBoxFillOpacityLabelId, kBoxFillOpacityEditId, kBoxBorderColorLabelId, kBoxBorderColorButtonId, kBoxBorderWidthLabelId, kBoxBorderWidthEditId, kBoxMedianColorLabelId, kBoxMedianColorButtonId, kBoxMedianWidthLabelId, kBoxMedianWidthEditId, kBoxWhiskerColorLabelId, kBoxWhiskerColorButtonId, kBoxWhiskerWidthLabelId, kBoxWhiskerWidthEditId, kBoxWhiskerCapSizeLabelId, kBoxWhiskerCapSizeEditId };
constexpr int kStatisticsStyleControlIds[] = { kMeanLineEnabledId, kMeanLineColorLabelId, kMeanLineColorButtonId, kMeanLineWidthLabelId, kMeanLineWidthEditId, kMeanLineOpacityLabelId, kMeanLineOpacityEditId, kMeanLineStyleLabelId, kMeanLineStyleComboId, kAboveBelowMeanEnabledId, kAboveMeanColorLabelId, kAboveMeanColorButtonId, kBelowMeanColorLabelId, kBelowMeanColorButtonId, kMeanDifferenceAreaFillEnabledId, kMeanAreaOpacityLabelId, kMeanAreaOpacityEditId, kSdBandEnabledId, kSdModeLabelId, kSdModeComboId, kSdCustomMultiplierLabelId, kSdCustomMultiplierEditId, kSdBandColorLabelId, kSdBandColorButtonId, kSdBandOpacityLabelId, kSdBandOpacityEditId, kSdBoundaryLinesEnabledId, kSdBoundaryColorLabelId, kSdBoundaryColorButtonId, kSdBoundaryWidthLabelId, kSdBoundaryWidthEditId, kSdBoundaryStyleLabelId, kSdBoundaryStyleComboId, kRegressionEnabledId, kRegressionColorLabelId, kRegressionColorButtonId, kRegressionWidthLabelId, kRegressionWidthEditId, kRegressionOpacityLabelId, kRegressionOpacityEditId, kRegressionStyleLabelId, kRegressionStyleComboId, kResidualLinesEnabledId, kResidualLineColorLabelId, kResidualLineColorButtonId, kResidualLineWidthLabelId, kResidualLineWidthEditId, kResidualLineOpacityLabelId, kResidualLineOpacityEditId, kResidualLineStyleLabelId, kResidualLineStyleComboId, kOutlierDetectionLabelId, kOutlierDetectionComboId, kOutlierIqrLabelId, kOutlierIqrEditId, kOutlierZLabelId, kOutlierZEditId, kOutlierColorLabelId, kOutlierColorButtonId, kOutlierSizeLabelId, kOutlierSizeEditId, kRegressionFormulaEnabledId, kRegressionRSquaredEnabledId, kRegressionResidualBandEnabledId, kRegressionResidualThresholdLabelId, kRegressionResidualThresholdEditId, kRegressionResidualBandColorLabelId, kRegressionResidualBandColorButtonId, kRegressionResidualBandOpacityLabelId, kRegressionResidualBandOpacityEditId, kRegressionResidualOutlierHighlightId, kRegressionResidualThresholdHelpId, kRegressionResidualOutlierHelpId };
constexpr int kChartControlIds[] = { kChartTypeLabelId, kChartTypeComboId, kWidthLabelId, kWidthEditId, kHeightLabelId, kHeightEditId, kBoxOrientationLabelId, kBoxOrientationComboId, kBoxWhiskerModeLabelId, kBoxWhiskerModeComboId, kBoxWidthLabelId, kBoxWidthEditId };
constexpr int kCurveChartControlIds[] = { kCurveSectionLabelId, kCurveEnabledId, kCurveModelLabelId,
    kCurveModelComboId, kPolynomialDegreeLabelId, kPolynomialDegreeComboId,
    kMovingAverageWindowLabelId, kMovingAverageWindowEditId,
    kCurveBasisLabelId, kCurveBasisDescriptionId, kCurveFitModeLabelId,
    kCurveFitModeComboId, kManualCoefficientLabelBaseId,
    kManualCoefficientLabelBaseId + 1, kManualCoefficientLabelBaseId + 2,
    kManualCoefficientLabelBaseId + 3, kManualCoefficientLabelBaseId + 4,
    kManualCoefficientLabelBaseId + 5, kManualCoefficientEditBaseId,
    kManualCoefficientEditBaseId + 1, kManualCoefficientEditBaseId + 2,
    kManualCoefficientEditBaseId + 3, kManualCoefficientEditBaseId + 4,
    kManualCoefficientEditBaseId + 5, kUseFittedParametersId };
constexpr int kCurveStyleControlIds[] = { kCurveColorLabelId, kCurveColorButtonId,
    kCurveWidthLabelId, kCurveWidthEditId, kCurveOpacityLabelId,
    kCurveOpacityEditId, kShowCurveEquationId, kShowCurveRSquaredId,
    kShowAdjustedCurveRSquaredId, kCurveInfoPositionLabelId,
    kCurveInfoPositionComboId, kCurveInfoSizeLabelId, kCurveInfoSizeEditId };
constexpr int kFunctionChartControlIds[] = { kFunctionSectionLabelId,
    kFunctionEnabledId, kFunctionExpressionLabelId, kFunctionExpressionEditId,
    kFunctionXMinLabelId, kFunctionXMinEditId, kFunctionXMaxLabelId,
    kFunctionXMaxEditId, kFunctionStatusId, kFunctionEditorButtonId };
constexpr int kFunctionStyleControlIds[] = { kFunctionColorLabelId,
    kFunctionColorButtonId, kFunctionWidthLabelId, kFunctionWidthEditId,
    kFunctionOpacityLabelId, kFunctionOpacityEditId, kShowAsymptotesId,
    kAsymptoteColorLabelId, kAsymptoteColorButtonId, kAsymptoteWidthLabelId,
    kAsymptoteWidthEditId, kAsymptoteOpacityLabelId, kAsymptoteOpacityEditId };
constexpr int kAxisStyleControlIds[] = { kAxisStylingLabelId, kShowXAxisId, kShowYAxisId,
    kAxisColorLabelId, kAxisColorButtonId, kAxisWidthLabelId, kAxisWidthEditId,
    kAxisOpacityLabelId, kAxisOpacityEditId, kShowXTicksId, kShowYTicksId,
    kTickLengthLabelId, kTickLengthEditId, kShowXLabelsId, kShowYLabelsId,
    kAxisLabelSizeLabelId, kAxisLabelSizeEditId, kAxisLabelColorModeLabelId,
    kAxisLabelColorModeComboId, kAxisLabelColorLabelId, kAxisLabelColorButtonId,
    kAxisTitleSizeLabelId, kAxisTitleSizeEditId, kAxisTitleColorModeLabelId,
    kAxisTitleColorModeComboId, kAxisTitleColorLabelId, kAxisTitleColorButtonId };
constexpr int kStyleControlIds[] = { kPaletteLabelId, kPaletteComboId, kApplyPaletteButtonId, kResetPaletteButtonId, kColorModeLabelId, kColorModeComboId, kUnifiedLabelId, kUnifiedSwatchId, kUnifiedChooseId, kGradientStartLabelId, kGradientStartSwatchId, kGradientStartChooseId, kGradientEndLabelId, kGradientEndSwatchId, kGradientEndChooseId, kOpacityModeLabelId, kOpacityModeComboId, kOpacityValueLabelId, kOpacityValueEdit1, kOpacityValueEdit2, kBoxFillColorLabelId, kBoxFillColorButtonId, kBoxFillOpacityLabelId, kBoxFillOpacityEditId, kBoxBorderColorLabelId, kBoxBorderColorButtonId, kBoxBorderWidthLabelId, kBoxBorderWidthEditId, kBoxMedianColorLabelId, kBoxMedianColorButtonId, kBoxMedianWidthLabelId, kBoxMedianWidthEditId, kBoxWhiskerColorLabelId, kBoxWhiskerColorButtonId, kBoxWhiskerWidthLabelId, kBoxWhiskerWidthEditId, kBoxWhiskerCapSizeLabelId, kBoxWhiskerCapSizeEditId };

constexpr int kSettingsControlIds[] = {
    kBackgroundLabelId, kBackgroundPreviewId, kBackgroundChooseId, kSeparatorLabelId, kSeparatorPreviewId, kSeparatorChooseId,
    kButtonFillLabelId, kButtonFillPreviewId, kButtonFillChooseId, kButtonBorderLabelId, kButtonBorderPreviewId, kButtonBorderChooseId,
    kButtonTextLabelId, kButtonTextPreviewId, kButtonTextChooseId, kButtonCornerRadiusLabelId, kButtonCornerRadiusEditId,
    kInputFillLabelId, kInputFillPreviewId, kInputFillChooseId, kInputBorderLabelId, kInputBorderPreviewId, kInputBorderChooseId,
    kInputTextLabelId, kInputTextPreviewId, kInputTextChooseId, kInputCornerRadiusLabelId, kInputCornerRadiusEditId,
    kUILanguageLabelId, kUILanguageComboId, kResetThemeId
};

constexpr int kChartBar = 1 << 0;
constexpr int kChartLine = 1 << 1;
constexpr int kChartScatter = 1 << 2;
constexpr int kChartPolar = 1 << 3;
constexpr int kChartBoxPlot = 1 << 4;
constexpr int kChartHeatmap = 1 << 5;
constexpr int kChartDistribution = 1 << 6;
constexpr int kChartCartesian = kChartBar | kChartLine | kChartScatter;
constexpr int kChartAll = kChartCartesian | kChartPolar | kChartBoxPlot | kChartHeatmap | kChartDistribution;

enum class SafeControlKind { Edit, Combo, Check };
struct SafeItemDefinition
{
    LPCWSTR key;
    LPCWSTR label;
    SafeControlKind kind;
    int appliesTo;
    double minimum;
    double maximum;
    const wchar_t* const* options;
    int optionCount;
};

constexpr const wchar_t* kLineStyleOptions[] = { L"Solid", L"Dashed", L"Dotted", L"DashDot" };
constexpr const wchar_t* kMarkerShapeOptions[] = { L"Circle", L"Square", L"Triangle", L"Diamond", L"Cross" };
constexpr const wchar_t* kPolarStyleOptions[] = { L"Pie", L"Rose" };
constexpr const wchar_t* kPolarDirectionOptions[] = { L"Clockwise", L"Counterclockwise" };

const SafeItemDefinition kSafeItems[] =
{
    { L"Border Thickness", L"Background Border Thickness", SafeControlKind::Edit,  kChartAll,       0.0,  10.0,  nullptr, 0 },
    { L"Border Opacity",  L"Background Border Opacity",  SafeControlKind::Edit,  kChartAll,       0.0, 100.0,  nullptr, 0 },
    { L"Rows",            L"Grid Rows",                  SafeControlKind::Edit,  kChartCartesian,  0.0,  20.0,  nullptr, 0 },
    { L"Columns",         L"Grid Columns",               SafeControlKind::Edit,  kChartCartesian,  1.0,  20.0,  nullptr, 0 },
    { L"Spacing",         L"Bar Spacing",                SafeControlKind::Edit,  kChartBar,        0.0,  50.0,  nullptr, 0 },
    { L"Style",           L"Line Style",                 SafeControlKind::Combo, kChartLine,       0.0,   3.0,  kLineStyleOptions, 4 },
    { L"Shape",           L"Marker Shape",               SafeControlKind::Combo, kChartLine | kChartScatter, 0.0, 4.0, kMarkerShapeOptions, 5 },
    { L"Size",            L"Marker Size",                SafeControlKind::Edit,  kChartLine | kChartScatter, 1.0, 20.0, nullptr, 0 },
    { L"Polar Style",     L"Polar Mode",                 SafeControlKind::Combo, kChartPolar,       0.0,   1.0,  kPolarStyleOptions, 2 },
    { L"Slice Border",    L"Slice Border",               SafeControlKind::Check, kChartPolar,       0.0,   1.0,  nullptr, 0 },
    { L"Border Width",    L"Slice Border Width",         SafeControlKind::Edit,  kChartPolar,       0.5,  10.0,  nullptr, 0 },
    { L"Start Angle",     L"Start Angle",                SafeControlKind::Edit,  kChartPolar,    -360.0, 360.0,  nullptr, 0 },
    { L"Direction",       L"Direction",                  SafeControlKind::Combo, kChartPolar,       0.0,   1.0,  kPolarDirectionOptions, 2 },
    { L"Inner Radius",    L"Inner Radius",               SafeControlKind::Edit,  kChartPolar,       0.0,  95.0,  nullptr, 0 },
};

constexpr bool IsChartOwnedSafeItem(size_t index)
{
    return index == 4 || index == 8 || index == 11 || index == 12 || index == 13;
}

constexpr bool IsStyleOwnedSafeItem(size_t index)
{
    return index == 0 || index == 1 || index == 2 || index == 3 || index == 5 ||
        index == 6 || index == 7 || index == 9 || index == 10;
}

constexpr int kNavigationWidth = 80;
constexpr int kInspectorWidth = 320;
constexpr int kMinimumNavigationWidth = 64;
constexpr int kMaximumNavigationWidth = 180;
constexpr int kMinimumInspectorWidth = 280;
constexpr int kMaximumInspectorWidth = 650;
constexpr int kMinimumPreviewWidth = 240;
constexpr int kSplitterVisualWidth = 1;
constexpr int kSplitterHitHalfWidth = 6;
constexpr WORD kSizeWeCursorResourceId = 32644;
constexpr COLORREF kDefaultBackgroundColor = RGB(255, 255, 255);
constexpr COLORREF kDefaultSeparatorColor = RGB(210, 210, 210);
constexpr COLORREF kDefaultButtonFillColor = RGB(242, 242, 242);
constexpr COLORREF kDefaultButtonBorderColor = RGB(150, 150, 150);
constexpr COLORREF kDefaultButtonTextColor = RGB(32, 32, 32);
constexpr int kDefaultButtonCornerRadius = 5;
constexpr COLORREF kDefaultInputFillColor = RGB(255, 255, 255);
constexpr COLORREF kDefaultInputBorderColor = RGB(150, 150, 150);
constexpr COLORREF kDefaultInputTextColor = RGB(32, 32, 32);
constexpr int kDefaultInputCornerRadius = 5;
struct UITheme
{
    COLORREF backgroundColor;
    COLORREF separatorColor;
    COLORREF buttonFillColor;
    COLORREF buttonBorderColor;
    COLORREF buttonTextColor;
    int buttonCornerRadius;
    COLORREF inputFillColor;
    COLORREF inputBorderColor;
    COLORREF inputTextColor;
    int inputCornerRadius;
};
UITheme DefaultUITheme()
{
    return { kDefaultBackgroundColor, kDefaultSeparatorColor, kDefaultButtonFillColor, kDefaultButtonBorderColor, kDefaultButtonTextColor, kDefaultButtonCornerRadius, kDefaultInputFillColor, kDefaultInputBorderColor, kDefaultInputTextColor, kDefaultInputCornerRadius };
}
UITheme g_theme = DefaultUITheme();
DWORD g_customColors[16]{};
HBRUSH g_inputFillBrush = nullptr;




enum class EditorPage { Data, Chart, Style, Animation, Settings };
EDIT_HANDLE* g_editHandle = nullptr;
UINT g_openEditorMessage = 0;
EditorPage g_currentPage = EditorPage::Chart;
int g_inspectorScrollOffset = 0;
int g_inspectorScrollMaximum = 0;
HWND g_hoveredButton = nullptr;

int ScaleByDpi(HWND window, int logicalPixels)
{
    return MulDiv(logicalPixels, static_cast<int>(GetDpiForWindow(window)), USER_DEFAULT_SCREEN_DPI);
}

int MeasureWrappedStaticHeight(HWND control, int width)
{
    if (control == nullptr || width <= 0) return 0;
    const int textLength = GetWindowTextLengthW(control);
    if (textLength <= 0) return ScaleByDpi(control, 18);

    std::wstring text(static_cast<size_t>(textLength) + 1, L'\0');
    GetWindowTextW(control, text.data(), textLength + 1);
    HDC deviceContext = GetDC(control);
    if (deviceContext == nullptr) return ScaleByDpi(control, 18);
    const HFONT font = reinterpret_cast<HFONT>(SendMessageW(control, WM_GETFONT, 0, 0));
    const HGDIOBJ oldFont = font == nullptr ? nullptr : SelectObject(deviceContext, font);
    RECT bounds{ 0, 0, width, 0 };
    DrawTextW(deviceContext, text.c_str(), textLength, &bounds, DT_LEFT | DT_WORDBREAK | DT_CALCRECT | DT_NOPREFIX);
    if (oldFont != nullptr) SelectObject(deviceContext, oldFont);
    ReleaseDC(control, deviceContext);
    return (std::max)(static_cast<int>(bounds.bottom - bounds.top), ScaleByDpi(control, 18));
}

COLORREF BlendColors(COLORREF first, COLORREF second, int firstPercent)
{
    const int secondPercent = 100 - firstPercent;
    return RGB((GetRValue(first) * firstPercent + GetRValue(second) * secondPercent) / 100,
        (GetGValue(first) * firstPercent + GetGValue(second) * secondPercent) / 100,
        (GetBValue(first) * firstPercent + GetBValue(second) * secondPercent) / 100);
}

COLORREF AdjustColorBrightness(COLORREF color, int percent)
{
    const int brightness = (GetRValue(color) * 299 + GetGValue(color) * 587 + GetBValue(color) * 114) / 1000;
    const COLORREF target = brightness < 128 ? RGB(255, 255, 255) : RGB(0, 0, 0);
    return BlendColors(color, target, 100 - percent);
}

bool IsNavigationButton(int controlId)
{
    return controlId >= kDataButtonId && controlId <= kWorkflowButtonId;
}

bool IsSelectedNavigationButton(int controlId)
{
    return (controlId == kDataButtonId && g_currentPage == EditorPage::Data) ||
        (controlId == kChartButtonId && g_currentPage == EditorPage::Chart) ||
        (controlId == kStyleButtonId && g_currentPage == EditorPage::Style) ||
        (controlId == kAnimationButtonId && g_currentPage == EditorPage::Animation) ||
        (controlId == kSettingsButtonId && g_currentPage == EditorPage::Settings);
}

void DrawThemedButton(const DRAWITEMSTRUCT& item, const UITheme& theme)
{
    const bool selectedNavigation = IsSelectedNavigationButton(static_cast<int>(item.CtlID));
    const bool disabled = (item.itemState & ODS_DISABLED) != 0 && !selectedNavigation;
    COLORREF fill = selectedNavigation ? AdjustColorBrightness(theme.buttonFillColor, 12) : theme.buttonFillColor;
    if (item.itemState & ODS_SELECTED) fill = AdjustColorBrightness(theme.buttonFillColor, 12);
    else if ((item.itemState & ODS_HOTLIGHT) || item.hwndItem == g_hoveredButton) fill = AdjustColorBrightness(fill, 6);
    COLORREF border = selectedNavigation ? AdjustColorBrightness(theme.buttonBorderColor, 12) : theme.buttonBorderColor;
    COLORREF text = theme.buttonTextColor;
    if (disabled)
    {
        fill = BlendColors(theme.buttonFillColor, theme.backgroundColor, 45);
        border = BlendColors(theme.buttonBorderColor, theme.backgroundColor, 45);
        text = BlendColors(theme.buttonTextColor, theme.backgroundColor, 45);
    }

    RECT bounds = item.rcItem;
    const HBRUSH background = CreateSolidBrush(theme.backgroundColor);
    FillRect(item.hDC, &bounds, background);
    DeleteObject(background);
    const int radius = (std::max)(ScaleByDpi(item.hwndItem, theme.buttonCornerRadius), 0);
    const int diameter = radius * 2;
    const HBRUSH fillBrush = CreateSolidBrush(fill);
    const HPEN borderPen = CreatePen(PS_SOLID, (std::max)(ScaleByDpi(item.hwndItem, 1), 1), border);
    const HGDIOBJ oldBrush = SelectObject(item.hDC, fillBrush);
    const HGDIOBJ oldPen = SelectObject(item.hDC, borderPen);
    RoundRect(item.hDC, bounds.left, bounds.top, bounds.right, bounds.bottom, diameter, diameter);
    SelectObject(item.hDC, oldBrush);
    SelectObject(item.hDC, oldPen);
    DeleteObject(fillBrush);
    DeleteObject(borderPen);

    wchar_t textBuffer[256]{};
    GetWindowTextW(item.hwndItem, textBuffer, static_cast<int>(std::size(textBuffer)));
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, text);
    RECT textBounds = bounds;
    if (item.itemState & ODS_SELECTED) OffsetRect(&textBounds, ScaleByDpi(item.hwndItem, 1), ScaleByDpi(item.hwndItem, 1));
    DrawTextW(item.hDC, textBuffer, -1, &textBounds, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (item.itemState & ODS_FOCUS)
    {
        InflateRect(&textBounds, -ScaleByDpi(item.hwndItem, 4), -ScaleByDpi(item.hwndItem, 4));
        DrawFocusRect(item.hDC, &textBounds);
    }
}

LRESULT CALLBACK ThemedButtonSubclassProc(HWND button, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    switch (message)
    {
    case WM_MOUSEMOVE:
    {
        TRACKMOUSEEVENT track{ sizeof(track), TME_LEAVE, button, 0 };
        TrackMouseEvent(&track);
        g_hoveredButton = button;
        InvalidateRect(button, nullptr, FALSE);
        break;
    }
    case WM_MOUSELEAVE:
        if (g_hoveredButton == button) g_hoveredButton = nullptr;
        InvalidateRect(button, nullptr, FALSE);
        break;
    }
    return DefSubclassProc(button, message, wParam, lParam);
}

BOOL CALLBACK InstallThemedButtonTracking(HWND child, LPARAM)
{
    wchar_t className[16]{};
    GetClassNameW(child, className, static_cast<int>(std::size(className)));
    if (wcscmp(className, L"Button") == 0 && (GetWindowLongPtrW(child, GWL_STYLE) & BS_OWNERDRAW) != 0 && GetWindowLongPtrW(child, GWLP_USERDATA) == 0)
        SetWindowSubclass(child, ThemedButtonSubclassProc, 1, 0);
    return TRUE;
}

void RecreateInputFillBrush()
{
    const HBRUSH replacement = CreateSolidBrush(g_theme.inputFillColor);
    if (replacement == nullptr) return;
    const HBRUSH previous = g_inputFillBrush;
    g_inputFillBrush = replacement;
    if (previous) DeleteObject(previous);
}

bool IsInputControl(HWND control)
{
    wchar_t className[16]{};
    GetClassNameW(control, className, static_cast<int>(std::size(className)));
    return wcscmp(className, L"Edit") == 0 || wcscmp(className, L"ComboBox") == 0;
}

void ApplyThemedInput(HWND control)
{
    if (!IsInputControl(control)) return;
    RECT bounds{};
    GetWindowRect(control, &bounds);
    const int width = bounds.right - bounds.left;
    const int height = bounds.bottom - bounds.top;
    const int radius = (std::max)(ScaleByDpi(control, g_theme.inputCornerRadius), 0);
    if (radius == 0)
        SetWindowRgn(control, nullptr, TRUE);
    else
        SetWindowRgn(control, CreateRoundRectRgn(0, 0, width + 1, height + 1, radius * 2, radius * 2), TRUE);
    InvalidateRect(control, nullptr, TRUE);
}

void DrawThemedInputFrame(HWND control)
{
    if (!IsInputControl(control)) return;
    RECT screenBounds{};
    GetWindowRect(control, &screenBounds);
    const int width = screenBounds.right - screenBounds.left;
    const int height = screenBounds.bottom - screenBounds.top;
    if (width <= 0 || height <= 0) return;
    const bool disabled = !IsWindowEnabled(control);
    const bool focused = GetFocus() == control || IsChild(control, GetFocus());
    COLORREF border = g_theme.inputBorderColor;
    if (focused) border = AdjustColorBrightness(border, 12);
    if (disabled) border = BlendColors(border, g_theme.backgroundColor, 45);
    const HDC dc = GetWindowDC(control);
    const HPEN pen = CreatePen(PS_SOLID, (std::max)(ScaleByDpi(control, 1), 1), border);
    const HGDIOBJ oldPen = SelectObject(dc, pen);
    const HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
    const int radius = (std::max)(ScaleByDpi(control, g_theme.inputCornerRadius), 0);
    RoundRect(dc, 0, 0, width, height, radius * 2, radius * 2);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
    ReleaseDC(control, dc);
}

LRESULT CALLBACK ThemedInputSubclassProc(HWND control, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    const LRESULT result = DefSubclassProc(control, message, wParam, lParam);
    switch (message)
    {
    case WM_PAINT:
    case WM_NCPAINT:
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_ENABLE:
        DrawThemedInputFrame(control);
        break;
    case WM_SIZE:
        ApplyThemedInput(control);
        break;
    }
    return result;
}

BOOL CALLBACK InstallThemedInput(HWND child, LPARAM)
{
    if (IsInputControl(child))
    {
        wchar_t className[16]{};
        GetClassNameW(child, className, static_cast<int>(std::size(className)));
        if (wcscmp(className, L"ComboBox") == 0) assert(IsWindowUnicode(child));
        SetWindowSubclass(child, ThemedInputSubclassProc, 2, 0);
        ApplyThemedInput(child);
    }
    return TRUE;
}

std::wstring GetComboItemText(HWND combo, UINT drawItemId)
{
    const LRESULT selectedItem = drawItemId == static_cast<UINT>(-1)
        ? SendMessageW(combo, CB_GETCURSEL, 0, 0)
        : static_cast<LRESULT>(drawItemId);
    if (selectedItem == CB_ERR || selectedItem < 0) return {};
    const LRESULT length = SendMessageW(combo, CB_GETLBTEXTLEN, static_cast<WPARAM>(selectedItem), 0);
    if (length == CB_ERR || length < 0) return {};
    std::vector<wchar_t> buffer(static_cast<size_t>(length) + 1, L'\0');
    const LRESULT copied = SendMessageW(combo, CB_GETLBTEXT, static_cast<WPARAM>(selectedItem), reinterpret_cast<LPARAM>(buffer.data()));
    if (copied == CB_ERR) return {};
    return std::wstring(buffer.data(), static_cast<size_t>(copied));
}

void DrawThemedComboItem(const DRAWITEMSTRUCT& item, const UITheme& theme)
{
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    COLORREF fill = theme.inputFillColor;
    COLORREF text = theme.inputTextColor;
    if (item.itemState & (ODS_SELECTED | ODS_FOCUS)) fill = AdjustColorBrightness(fill, 10);
    if (disabled)
    {
        fill = BlendColors(fill, theme.backgroundColor, 45);
        text = BlendColors(text, theme.backgroundColor, 45);
    }
    const HBRUSH brush = CreateSolidBrush(fill);
    FillRect(item.hDC, &item.rcItem, brush);
    DeleteObject(brush);
    const std::wstring itemText = GetComboItemText(item.hwndItem, item.itemID);
    if (!itemText.empty())
    {
        SetBkMode(item.hDC, TRANSPARENT);
        SetTextColor(item.hDC, text);
        RECT textBounds = item.rcItem;
        const int padding = ScaleByDpi(item.hwndItem, 6);
        const bool mainField = item.itemID == static_cast<UINT>(-1) || (item.itemState & ODS_COMBOBOXEDIT) != 0;
        textBounds.left += padding;
        textBounds.right -= padding;
        if (mainField) textBounds.right -= ScaleByDpi(item.hwndItem, 18);
        DrawTextW(item.hDC, itemText.c_str(), static_cast<int>(itemText.size()), &textBounds, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    }
}

struct PanelLayoutState
{
    int navigationWidth = kNavigationWidth;
    int inspectorWidth = kInspectorWidth;
};

enum class ActiveSplitter { None, NavigationPreview, PreviewInspector };

PanelLayoutState g_panelLayout;
bool g_preferencesDirty = false;
ActiveSplitter g_activeSplitter = ActiveSplitter::None;
int g_splitterDragStartX = 0;
int g_splitterDragStartNavigationWidth = kNavigationWidth;
int g_splitterDragStartInspectorWidth = kInspectorWidth;

bool GetUIPreferencesPath(std::wstring& path)
{
    PWSTR roamingAppData = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &roamingAppData))) return false;
    const std::wstring directory = std::wstring(roamingAppData) + L"\\DataVisualization";
    CoTaskMemFree(roamingAppData);
    if (!CreateDirectoryW(directory.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    path = directory + L"\\ui_preferences.json";
    return true;
}

std::string ColorToHexRGB(COLORREF color)
{
    char buffer[8]{};
    sprintf_s(buffer, "#%02X%02X%02X", GetRValue(color), GetGValue(color), GetBValue(color));
    return buffer;
}

bool HexRGBToColor(std::string_view value, COLORREF& color)
{
    if (value.size() != 7 || value[0] != '#') return false;
    unsigned int rgb = 0;
    const auto [end, error] = std::from_chars(value.data() + 1, value.data() + value.size(), rgb, 16);
    if (error != std::errc{} || end != value.data() + value.size() || rgb > 0x00ffffff) return false;
    color = RGB((rgb >> 16) & 0xff, (rgb >> 8) & 0xff, rgb & 0xff);
    return true;
}

bool ReadUtf8File(const std::wstring& path, std::string& contents)
{
    FILE* file = nullptr;
    if (_wfopen_s(&file, path.c_str(), L"rb") != 0 || !file) return false;
    fseek(file, 0, SEEK_END);
    const long size = ftell(file);
    rewind(file);
    if (size < 0) { fclose(file); return false; }
    contents.resize(static_cast<size_t>(size));
    const bool read = size == 0 || fread(contents.data(), 1, contents.size(), file) == contents.size();
    fclose(file);
    return read;
}

bool FindJsonString(const std::string& json, std::string_view key, std::string& value)
{
    const std::string marker = "\"" + std::string(key) + "\"";
    size_t position = json.find(marker);
    if (position == std::string::npos || (position = json.find(':', position + marker.size())) == std::string::npos) return false;
    position = json.find_first_not_of(" \t\r\n", position + 1);
    if (position == std::string::npos || json[position] != '\"') return false;
    const size_t end = json.find('\"', position + 1);
    if (end == std::string::npos) return false;
    value.assign(json, position + 1, end - position - 1);
    return true;
}

bool FindJsonInt(const std::string& json, std::string_view key, int& value)
{
    const std::string marker = "\"" + std::string(key) + "\"";
    size_t position = json.find(marker);
    if (position == std::string::npos || (position = json.find(':', position + marker.size())) == std::string::npos) return false;
    position = json.find_first_not_of(" \t\r\n", position + 1);
    if (position == std::string::npos) return false;
    const char* first = json.data() + position;
    const char* last = json.data() + json.size();
    const auto [end, error] = std::from_chars(first, last, value);
    return error == std::errc{} && end != first;
}

void LoadOptionalColor(const std::string& json, std::string_view key, COLORREF& color)
{
    std::string value;
    COLORREF parsed{};
    if (FindJsonString(json, key, value) && HexRGBToColor(value, parsed)) color = parsed;
}

void LoadOptionalRange(const std::string& json, std::string_view key, int minimum, int maximum, int& value)
{
    int parsed = 0;
    if (FindJsonInt(json, key, parsed) && parsed >= minimum && parsed <= maximum) value = parsed;
}

bool LoadUIPreferences()
{
    std::wstring path;
    std::string json;
    int version = 0;
    if (!GetUIPreferencesPath(path) || !ReadUtf8File(path, json) || !FindJsonInt(json, "version", version) || (version != 1 && version != 2)) return false;
    UITheme theme = DefaultUITheme();
    PanelLayoutState layout{};
    LoadOptionalColor(json, "background", theme.backgroundColor); LoadOptionalColor(json, "separator", theme.separatorColor);
    LoadOptionalColor(json, "buttonFill", theme.buttonFillColor); LoadOptionalColor(json, "buttonBorder", theme.buttonBorderColor); LoadOptionalColor(json, "buttonText", theme.buttonTextColor); LoadOptionalRange(json, "buttonRadius", 0, 20, theme.buttonCornerRadius);
    LoadOptionalColor(json, "inputFill", theme.inputFillColor); LoadOptionalColor(json, "inputBorder", theme.inputBorderColor); LoadOptionalColor(json, "inputText", theme.inputTextColor); LoadOptionalRange(json, "inputRadius", 0, 20, theme.inputCornerRadius);
    LoadOptionalRange(json, "navigationWidth", kMinimumNavigationWidth, kMaximumNavigationWidth, layout.navigationWidth);
    LoadOptionalRange(json, "inspectorWidth", kMinimumInspectorWidth, kMaximumInspectorWidth, layout.inspectorWidth);
    std::string language;
    if (FindJsonString(json, "language", language)) SetUILanguage(UILanguageFromCode(language));
    g_theme = theme;
    g_panelLayout = layout;
    return true;
}

bool SaveUIPreferences()
{
    std::wstring path;
    if (!GetUIPreferencesPath(path)) return false;
    const std::string json = "{\n  \"version\": 2,\n  \"language\": \"" + std::string(UILanguageCode(GetUILanguage())) + "\",\n  \"theme\": {\n"
        "    \"background\": \"" + ColorToHexRGB(g_theme.backgroundColor) + "\",\n"
        "    \"separator\": \"" + ColorToHexRGB(g_theme.separatorColor) + "\",\n"
        "    \"buttonFill\": \"" + ColorToHexRGB(g_theme.buttonFillColor) + "\",\n"
        "    \"buttonBorder\": \"" + ColorToHexRGB(g_theme.buttonBorderColor) + "\",\n"
        "    \"buttonText\": \"" + ColorToHexRGB(g_theme.buttonTextColor) + "\",\n"
        "    \"buttonRadius\": " + std::to_string(g_theme.buttonCornerRadius) + ",\n"
        "    \"inputFill\": \"" + ColorToHexRGB(g_theme.inputFillColor) + "\",\n"
        "    \"inputBorder\": \"" + ColorToHexRGB(g_theme.inputBorderColor) + "\",\n"
        "    \"inputText\": \"" + ColorToHexRGB(g_theme.inputTextColor) + "\",\n"
        "    \"inputRadius\": " + std::to_string(g_theme.inputCornerRadius) + "\n  },\n  \"layout\": {\n"
        "    \"navigationWidth\": " + std::to_string(g_panelLayout.navigationWidth) + ",\n"
        "    \"inspectorWidth\": " + std::to_string(g_panelLayout.inspectorWidth) + "\n  }\n}\n";
    const std::wstring temporaryPath = path + L".tmp";
    FILE* file = nullptr;
    if (_wfopen_s(&file, temporaryPath.c_str(), L"wb") != 0 || !file) return false;
    const bool written = fwrite(json.data(), 1, json.size(), file) == json.size();
    fclose(file);
    if (!written) { DeleteFileW(temporaryPath.c_str()); return false; }
    if (!MoveFileExW(temporaryPath.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) { DeleteFileW(temporaryPath.c_str()); return false; }
    g_preferencesDirty = false;
    return true;
}

void MarkUIPreferencesDirty() { g_preferencesDirty = true; SaveUIPreferences(); }

void SetStatus(HWND window, const std::wstring& status);
void UpdateInspector(HWND window);
void RefreshEditorUIFromState(HWND window, const wchar_t* source);
void UpdateChartInspector(HWND window);
void UpdateStyleInspector(HWND window);
HWND GetUIControl(int id);
void RegisterUIControl(HWND control);
void UnregisterUIControl(HWND control);
#ifndef NDEBUG
void WriteInspectorDuplicateDiagnostic(int id, HWND existingControl, HWND newControl);
#endif
void UpdateAnimationInspector(HWND window);
void RefreshInspectorLayout(HWND window);
void RefreshInspectorPaint(HWND window, bool includeAllChildren);
void UpdateDataRows(HWND window);
void ApplyLocalizedStrings(HWND window);
void UpdateFormalProgressTrackStatus(HWND window);
bool TryParseNumber(const std::wstring& text, double minimum, double maximum, double& value);
struct TangentPolar { float angle; float length; };
TangentPolar TangentVectorToPolar(float dx, float dy);
void TangentPolarToVector(float angle, float length, float& dx, float& dy);
void ConstrainNodeTangents(SerializedAnimationCurve& curve, uint32_t index);
float ClampIntermediateNodeTime(const SerializedAnimationCurve& curve, uint32_t index, float requested);
int SafeControlId(size_t index);

bool ReadEditorState(EditorState& outState, std::wstring& status);
bool WriteEditorState(const EditorState& state, std::wstring& status,
    bool forceXDataRuntimeInvalidation = false,
    Workflow::FormalApplyFailureReason* failureReason = nullptr);
bool StrictWideToUtf8(std::wstring_view value, std::string& result);
FunctionEditorDocument MakeFunctionEditorDocument(const EditorState& state);
void ApplyFunctionEditorDocument(const FunctionEditorDocument& document, void* context);
std::optional<DataModel::DataSeries> BuildCurrentDisplayDataSeries(const EditorState& state);
CurveResult BuildPreviewCurve(const EditorState& state, const DataModel::DataSeries& series);
void UpdateCurveBasisDescription();
EditorState g_committedState;
EditorState g_editingState;
bool g_hasCommittedObjectState = false;
bool g_editorDirty = false;
uint64_t g_applySequence = 0;
uint64_t g_activeApplySequence = 0;
bool g_updatingControls = false;
bool g_animationModeControlDirty = false;
FunctionRuntimeCache g_previewFunctionCache;
bool g_batchInspectorLayout = false;
bool g_deferPageContainerShow = false;
HWND g_rootWindow = nullptr;
HWND g_workflowLauncherWindow = nullptr;
std::unordered_map<int, HWND> g_uiControls;
int g_settingsContentHeight = 810;
int g_animationContentHeight = 1330;
int g_selectedCurveNode = 0;
// Editor Preview is local transient state. Formal runtime progress remains the
// AviUtl2 Host "Progress" track read by FrameProcessor.
int g_manualPreviewPosition = 100;
bool g_previewPlaying = false, g_previewLoop = false;
double g_previewDurationSeconds = 1.0, g_previewPlaybackTime = 0.0;
ULONGLONG g_previewPlaybackTick = 0;
constexpr UINT_PTR kPreviewTimerId = 1901;
constexpr UINT_PTR kHostPreviewPollTimerId = 1902;
constexpr UINT kStartHostPreviewSynchronizationMessage = WM_APP + 1902;
enum class PreviewTimeSource { ManualProgress, LocalPlayback };
PreviewTimeSource g_previewTimeSource = PreviewTimeSource::ManualProgress;
bool g_hasHostPreviewProgress = false;
double g_hostPreviewProgress = 100.0;
int g_hostPreviewFrame = INT_MIN;
bool g_pluginInitialized = false;
bool g_hostPreviewPollingStarted = false;
Workflow::WorkflowEditorBinding g_workflowBinding;
Application::WorkflowEditorAdapter g_workflowEditorAdapter(g_workflowBinding);
Workflow::WorkflowRuntime* g_workflowRuntime = nullptr;
std::wstring g_workflowActiveName;
std::wstring g_workflowFormalName;
std::optional<EditorState> g_workflowLegacySeed;
std::optional<EditorState> g_lastWorkflowFormalProjection;
std::optional<CompositeBoundedTransport::TransportSet>
    g_pendingCompositeTransport;
std::uint64_t g_nextCompositeTransportGeneration = 1;
std::optional<Workflow::GeneratedVisualFormalTransport::TransportSet>
    g_pendingGeneratedVisualTransport;
std::uint64_t g_nextGeneratedVisualTransportGeneration = 1;
std::optional<Mathematics::FormalTransport::TransportSet>
    g_pendingMathematicalAnimationTransport;
std::optional<Mathematics::FormalTransport::SequenceTransportSet>
    g_pendingMatrixSequenceTransport;
std::optional<Mathematics::CalculationFormalTransport::TransportSet>
    g_pendingMatrixCalculationTransport;
std::uint64_t g_nextMathematicalAnimationTransportGeneration = 1;
bool g_workflowSeedCaptureAttempted = false;
Workflow::WorkflowLegacySeedPolicy g_workflowSeedPolicy;
// Gate C handoff only. Import never mutates EditorState or Host state; Gate D
// can explicitly consume this typed result after its separate approval.
std::optional<DataImport::ImportDataset> g_pendingImportDataset;

bool HasWorkflowDataBinding() noexcept
{
    return g_workflowBinding.Source() == Workflow::EditorStateSource::WorkflowData;
}

bool HasWorkflowVisualBinding() noexcept
{
    return g_workflowBinding.Source() == Workflow::EditorStateSource::WorkflowVisual;
}

bool HasWorkflowInstanceBinding() noexcept
{
    return HasWorkflowDataBinding() || HasWorkflowVisualBinding();
}

bool HasWorkflowContextMode() noexcept
{
    return g_workflowBinding.Store() != nullptr;
}

void ProjectDataSeries(EditorState& state,
    const Workflow::DataResourceState& resource)
{
    state.datasetSegmentStarts.clear();
    const auto previous = state.data;
    state.data.clear();
    state.data.reserve(resource.series.points.size());
    for (size_t index = 0; index < resource.series.points.size(); ++index)
    {
        const auto& point = resource.series.points[index];
        const uint32_t color = index < previous.size()
            ? previous[index].color : ColorRules::PaletteColor(0, index);
        const int opacity = index < previous.size()
            ? previous[index].opacity : 100;
        state.data.push_back({static_cast<float>(point.y), color, opacity});
        if (index < state.xData.values.size()) state.xData.values[index] = point.x;
    }
}

const DataModel::TypedDataset* ResolveConnectedChartDataset(
    const Workflow::NodeId& chartNodeId)
{
    if (!g_workflowRuntime) return nullptr;
    for (const auto& [connectionId, connection] :
        g_workflowRuntime->Graph().Connections())
    {
        (void)connectionId;
        if (connection.targetNodeId != chartNodeId ||
            connection.targetPortId != Workflow::kChartDatasetInputPortId)
            continue;
        (void)g_workflowRuntime->Execute(connection.sourceNodeId);
        const auto* value = g_workflowRuntime->Output(
            connection.sourceNodeId, connection.sourcePortId);
        return value ? value->AsDataset() : nullptr;
    }
    return nullptr;
}

bool ProjectWorkflowDataset(EditorState& state,
    const DataModel::TypedDataset& dataset,
    const DataModel::DatasetChartMapping& mapping, std::wstring* error = nullptr)
{
    const auto adapted = DataModel::AdaptDatasetForChart(dataset, mapping);
    if (!adapted.IsReady())
    {
        if (error) *error = std::wstring(adapted.diagnostic.begin(),
            adapted.diagnostic.end());
        return false;
    }
    if (adapted.data->finitePointCount == 0 ||
        adapted.data->finitePointCount > XData::kCapacity)
    {
        if (error) *error = L"Dataset chart projection requires 1-100 finite points.";
        return false;
    }
    const auto previous = state.data;
    state.data.clear();
    state.datasetSegmentStarts.clear();
    state.data.reserve(adapted.data->finitePointCount);
    state.datasetSegmentStarts.reserve(adapted.data->finitePointCount);
    std::size_t outputIndex = 0;
    for (const auto& segment : adapted.data->segments)
    {
        for (std::size_t index = 0; index < segment.data.points.size(); ++index)
        {
            const auto& point = segment.data.points[index];
            const std::uint32_t color = outputIndex < previous.size()
                ? previous[outputIndex].color
                : ColorRules::PaletteColor(0, outputIndex);
            const int opacity = outputIndex < previous.size()
                ? previous[outputIndex].opacity : 100;
            state.data.push_back({static_cast<float>(point.y), color, opacity});
            state.datasetSegmentStarts.push_back(index == 0 ? 1u : 0u);
            state.xData.values[outputIndex] = point.x;
            ++outputIndex;
        }
    }
    state.xData.mode = XData::Mode::Explicit;
    state.valueMode = DataTransform::ValueMode::RawValue;
    return true;
}

std::optional<DataModel::DataSeries> BuildEditableDataSeries(
    const EditorState& state)
{
    std::vector<double> y;
    y.reserve(state.data.size());
    for (const EditorDataPoint& point : state.data) y.push_back(point.value);
    if (state.xData.mode == XData::Mode::Explicit &&
        XData::ValidateActiveValues(state.xData, state.data.size()))
        return DataModel::BuildXYDataSeries(std::span<const double>(
            state.xData.values.data(), state.data.size()), y);
    return DataModel::BuildOrdinalDataSeries(y);
}

void ProjectVisualCore(EditorState& state,
    const Workflow::VisualNodeState& visual)
{
    state.chartType = static_cast<int>(visual.chart.chartType);
    state.width = visual.chart.width;
    state.height = visual.chart.height;
    state.polarStyle = visual.chart.polarStyle;
    state.colorRule.mode = visual.style.colorMode;
    state.colorRule.palette = visual.style.palette;
    state.colorRule.unifiedColor = visual.style.primaryColor;
    state.borderWidth = visual.style.borderWidth;
    state.opacityRule.unifiedOpacity = static_cast<int>(std::lround(visual.style.opacity));
    state.animationEnabled = visual.animation.enabled ? 1 : 0;
    state.animationMode = visual.animation.mode;
    state.animationEasing = visual.animation.easing;
    state.animationRevealMode = visual.animation.revealMode;
    state.animationGrowMode = visual.animation.growMode;
    state.animationStartValue = visual.animation.startValue;
    state.animationEndValue = visual.animation.endValue;
    state.animationTemporalSource = visual.animation.previewTemporalSource;
    state.animationPreviewDuration = visual.animation.previewDurationSeconds;
    state.animationHostStart = visual.animation.hostRangeStart;
    state.animationHostEnd = visual.animation.hostRangeEnd;
    state.animationCurve = visual.animation.curve;
}

void CaptureVisualCore(const EditorState& state,
    Workflow::ChartInstanceState& chart, Workflow::StyleInstanceState& style,
    Workflow::AnimationInstanceState& animation)
{
    ChartType chartType = ChartType::Bar;
    (void)TryGetSupportedChartType(state.chartType, chartType);
    chart = {chartType, state.width, state.height, state.polarStyle};
    style.colorMode = state.colorRule.mode;
    style.palette = state.colorRule.palette;
    style.primaryColor = state.colorRule.unifiedColor;
    style.borderWidth = state.borderWidth;
    style.opacity = state.opacityRule.unifiedOpacity;
    animation.enabled = state.animationEnabled != 0;
    animation.mode = state.animationMode;
    animation.easing = state.animationEasing;
    animation.revealMode = state.animationRevealMode;
    animation.growMode = state.animationGrowMode;
    animation.startValue = state.animationStartValue;
    animation.endValue = state.animationEndValue;
    animation.previewTemporalSource = state.animationTemporalSource;
    animation.previewDurationSeconds = state.animationPreviewDuration;
    animation.hostRangeStart = state.animationHostStart;
    animation.hostRangeEnd = state.animationHostEnd;
    animation.curve = state.animationCurve;
}

void ProjectWorkflowData(EditorState& state,
    const Workflow::DataResourceState& resource)
{
    if (const auto* dataEditor = std::any_cast<EditorState>(
        &resource.editorSnapshot))
    {
        state.data = dataEditor->data;
        state.xData = dataEditor->xData;
        state.valueMode = dataEditor->valueMode;
    }
    else ProjectDataSeries(state, resource);
}

void ProjectWorkflowMatrix(EditorState& state, const MatrixData& matrix)
{
    state.chartType = static_cast<int>(ChartType::Heatmap);
    state.heatmapRows = static_cast<int>(matrix.Rows());
    state.heatmapColumns = static_cast<int>(matrix.Columns());
    state.data.clear();
    state.data.reserve(matrix.ValueCount());
    for (double value : matrix.Values())
        state.data.push_back({static_cast<float>(value), 0x003769B9, 100});
}

bool SeedWorkflowDataFromLegacy(Workflow::DataResourceState const& resource)
{
    if (!g_workflowLegacySeed ||
        !g_workflowBinding.Store()) return false;
    if (!g_workflowSeedPolicy.TryClaimDataSeed()) return false;
    EditorState seeded = *g_workflowLegacySeed;
    const auto series = BuildEditableDataSeries(seeded);
    if (!series) return false;
    const bool stored = g_workflowBinding.Store()->SetData(
            resource.resourceId, *series) == Workflow::InstanceStateError::None &&
        g_workflowBinding.Store()->SetDataEditorSnapshot(
            resource.resourceId, seeded) == Workflow::InstanceStateError::None;
    return stored;
}

std::optional<std::wstring> SerializeWorkflowMathematicalRelation(
    const EditorState& state)
{
    Mathematics::ParseRelationResult parsed;
    if (state.functionInputMode == FunctionInputMode::Expression)
        parsed = Mathematics::ParseMathematicalRelation(state.functionExpression);
    else if (state.functionInputMode == FunctionInputMode::Piecewise)
        parsed = Mathematics::BuildPiecewiseMathematicalRelation(
            state.piecewiseFunction, state.functionOutputRange);
    else
    {
        Mathematics::MathematicalRelation combined;
        combined.kind = Mathematics::RelationKind::MultiBranch;
        combined.branchSemantics = Mathematics::BranchSemantics::Concurrent;
        combined.sourceRepresentation = Mathematics::SerializeRelationSystem(
            state.relationSystem);
        for (const auto& entry : state.relationSystem.relations)
        {
            auto copy = Mathematics::DeserializeMathematicalRelation(
                Mathematics::SerializeMathematicalRelation(entry.relation));
            if (!copy.valid) return std::nullopt;
            if (!copy.relation.branches.empty())
                for (auto& branch : copy.relation.branches)
                    combined.branches.push_back(std::move(branch));
            else
                for (auto& clause : copy.relation.clauses)
                {
                    Mathematics::RelationBranch branch;
                    branch.relation = std::move(clause);
                    branch.domain = copy.relation.domain;
                    branch.semantics = Mathematics::BranchSemantics::Concurrent;
                    combined.branches.push_back(std::move(branch));
                }
        }
        if (combined.branches.empty()) return std::nullopt;
        parsed.valid = true;
        parsed.relation = std::move(combined);
    }
    if (!parsed.valid) return std::nullopt;
    return Mathematics::SerializeMathematicalRelation(parsed.relation);
}

bool StoreWorkflowMathematicalRelation(Workflow::WorkflowInstanceStore& store,
    const Workflow::NodeId& nodeId, const EditorState& state)
{
    const auto serialized = SerializeWorkflowMathematicalRelation(state);
    return !state.functionEnabled || (serialized &&
        store.SetVisualMathematicalRelation(nodeId, *serialized) ==
            Workflow::InstanceStateError::None);
}

bool SeedWorkflowVisualFromLegacy(const Workflow::VisualNodeState& visual)
{
    if (!g_workflowLegacySeed ||
        !g_workflowBinding.Store()) return false;
    if (!g_workflowSeedPolicy.TryClaimVisualSeed()) return false;
    EditorState seeded = *g_workflowLegacySeed;
    Workflow::ChartInstanceState chart;
    Workflow::StyleInstanceState style;
    Workflow::AnimationInstanceState animation;
    CaptureVisualCore(seeded, chart, style, animation);
    if (visual.chart.chartType == ChartType::Heatmap)
    {
        seeded.chartType = static_cast<int>(ChartType::Heatmap);
        chart.chartType = ChartType::Heatmap;
    }
    const bool stored = g_workflowBinding.Store()->SetChartState(
            visual.nodeId, chart) == Workflow::InstanceStateError::None &&
        g_workflowBinding.Store()->SetStyleState(
            visual.nodeId, style) == Workflow::InstanceStateError::None &&
        g_workflowBinding.Store()->SetAnimationState(
            visual.nodeId, animation) == Workflow::InstanceStateError::None &&
        StoreWorkflowMathematicalRelation(*g_workflowBinding.Store(),
            visual.nodeId, seeded) &&
        g_workflowBinding.Store()->SetVisualEditorSnapshot(
            visual.nodeId, seeded) == Workflow::InstanceStateError::None;
    return stored;
}

bool IsFunctionVisualNode(const Workflow::NodeId& nodeId) noexcept
{
    if (!g_workflowRuntime) return false;
    const Workflow::WorkflowNode* node =
        g_workflowRuntime->Graph().FindNode(nodeId);
    return node && node->TypeIdentity() == "function";
}

bool InitializeFunctionWorkflowState(const Workflow::VisualNodeState& visual)
{
    auto* store = g_workflowBinding.Store();
    if (!store) return false;
    EditorState state{};
    state.chartType = static_cast<int>(ChartType::Line);
    state.functionEnabled = 1;
    state.functionViewportMode = FunctionViewportMode::FunctionOnly;
    // Existing chart validation requires one observation. It is intentionally
    // transparent and is not Function canonical state or sampled geometry.
    state.data = {{0.0f, 0x00000000u, 0}};
    Workflow::ChartInstanceState chart;
    Workflow::StyleInstanceState style;
    Workflow::AnimationInstanceState animation;
    CaptureVisualCore(state, chart, style, animation);
    return store->SetChartState(visual.nodeId, chart) ==
            Workflow::InstanceStateError::None &&
        store->SetStyleState(visual.nodeId, style) ==
            Workflow::InstanceStateError::None &&
        store->SetAnimationState(visual.nodeId, animation) ==
            Workflow::InstanceStateError::None &&
        StoreWorkflowMathematicalRelation(*store, visual.nodeId, state) &&
        store->SetVisualEditorSnapshot(visual.nodeId, state) ==
            Workflow::InstanceStateError::None;
}

void CaptureWorkflowLegacySeedOnce()
{
    if (g_workflowSeedCaptureAttempted) return;
    g_workflowSeedCaptureAttempted = true;
    EditorState legacy;
    std::wstring status;
    if (ReadEditorState(legacy, status)) g_workflowLegacySeed = std::move(legacy);
}

bool BuildWorkflowFormalProjection(EditorState& projected)
{
    const auto* visual = g_workflowBinding.FormalVisual();
    if (!visual) return false;
    if (const auto* saved = std::any_cast<EditorState>(&visual->editorSnapshot))
        projected = *saved;
    else
    {
        projected = EditorState{};
        ProjectVisualCore(projected, *visual);
    }
    if (const auto* matrix = g_workflowBinding.FormalMatrix())
        ProjectWorkflowMatrix(projected, *matrix);
    else if (const auto* resource = g_workflowBinding.FormalData())
        ProjectWorkflowData(projected, *resource);
    else if (!IsFunctionVisualNode(visual->nodeId)) projected.data.clear();
    return true;
}

struct ResolvedWorkflowVisualProjection
{
    EditorState state;
    std::optional<MathematicalAnalysisState> analysis;
    std::optional<MathematicalAnalysisResult> analysisResult;
    std::optional<Workflow::CrossVisualTransitionFrame> transitionFrame;
    std::optional<Mathematics::EvaluatedMathematicalGeometry> mathematicalGeometry;
};

std::optional<Workflow::TransitionGeometryInput>
BuildTransitionGeometryInput(const EditorState& state);

#if defined(_DEBUG)
std::wstring DiagnosticNodeId(const Workflow::NodeId& id)
{
    const std::string& value = id.Value();
    return std::wstring(value.begin(), value.end());
}

void LogTransitionCompatibility(const Workflow::NodeId& nodeId,
    const EditorState* first, const EditorState* second,
    std::wstring_view result, std::wstring_view reason)
{
    std::wostringstream fields;
    fields << L"node=" << DiagnosticNodeId(nodeId)
        << L" aType=" << (first ? first->chartType : -1)
        << L" bType=" << (second ? second->chartType : -1)
        << L" aCount=" << (first ? first->data.size() : 0)
        << L" bCount=" << (second ? second->data.size() : 0)
        << L" aXMode=" << (first ? static_cast<int>(first->xData.mode) : -1)
        << L" bXMode=" << (second ? static_cast<int>(second->xData.mode) : -1)
        << L" result=" << result << L" reason=" << reason;
    LogPR61HotfixDiagnostic(L"TRANSITION_COMPAT", fields.str());
}
#endif

std::uint32_t InterpolateWorkflowColor(std::uint32_t first,
    std::uint32_t second, double progress) noexcept
{
    const auto channel = [progress](std::uint32_t a, std::uint32_t b)
    {
        return static_cast<std::uint32_t>(std::lround(
            static_cast<double>(a) +
            (static_cast<double>(b) - static_cast<double>(a)) * progress));
    };
    return (channel((first >> 16) & 0xffu, (second >> 16) & 0xffu) << 16) |
        (channel((first >> 8) & 0xffu, (second >> 8) & 0xffu) << 8) |
        channel(first & 0xffu, second & 0xffu);
}

std::optional<ResolvedWorkflowVisualProjection>
BuildWorkflowResolvedVisualProjection(const Workflow::NodeId& requestedNodeId);

std::optional<ResolvedWorkflowVisualProjection>
BuildWorkflowResolvedVisualProjection(const Workflow::NodeId& requestedNodeId,
    std::optional<Workflow::TemporalEvaluationContext> temporalContext,
    std::wstring* failureReason,
    const Workflow::NodeId* segmentLocalTransitionId = nullptr)
{
    auto* store = g_workflowBinding.Store();
    if (!store || !g_workflowRuntime) return std::nullopt;
    auto evaluationContext = temporalContext;
    if (!evaluationContext)
    {
        if (const auto* transition = store->FindTransition(requestedNodeId))
            evaluationContext = Workflow::TemporalEvaluationContext::FromUnit(
                transition->previewProgress);
        else
            evaluationContext = Workflow::TemporalEvaluationContext::FromUnit(1.0);
    }
    if (!evaluationContext) return std::nullopt;
    const Workflow::BaseVisualProjection projectBase =
        [&](const Workflow::NodeId& nodeId) -> std::optional<EditorState>
    {
        const auto resolution = Workflow::ResolveVisualProjectionContext(
            g_workflowRuntime->Graph(), nodeId);
        if (!resolution.IsResolved()) return std::nullopt;
        const auto& ownerNodeId = *resolution.ownerNodeId;
        const auto* visual = store->FindVisual(ownerNodeId);
        if (!visual) return std::nullopt;
        EditorState projected;
        if (const auto* saved = std::any_cast<EditorState>(
                &visual->editorSnapshot))
            projected = *saved;
        else ProjectVisualCore(projected, *visual);
        if (visual->matrixBinding)
        {
            for (const auto& [id, connection] :
                g_workflowRuntime->Graph().Connections())
            {
                (void)id;
                if (connection.targetNodeId != ownerNodeId ||
                    connection.targetPortId.Value() != "matrix.in") continue;
                const auto* value = g_workflowRuntime->Output(
                    connection.sourceNodeId, connection.sourcePortId);
                if (value && value->AsMatrix())
                    ProjectWorkflowMatrix(projected, *value->AsMatrix());
                break;
            }
        }
        else if (const auto* dataset = ResolveConnectedChartDataset(ownerNodeId))
        {
            if (!ProjectWorkflowDataset(projected, *dataset,
                    visual->datasetChartMapping, failureReason))
                return std::nullopt;
        }
        else if (visual->dataBinding)
        {
            if (const auto* data = store->FindData(
                    visual->dataBinding->resourceId))
                ProjectWorkflowData(projected, *data);
        }
        return projected;
    };
    auto shared = Workflow::ResolveVisualPresentation(
        g_workflowRuntime->Graph(), *store, requestedNodeId,
        *evaluationContext, projectBase, segmentLocalTransitionId);
    if (!shared.IsResolved())
    {
        if (failureReason && failureReason->empty())
            *failureReason = shared.failureReason;
        return std::nullopt;
    }
    return ResolvedWorkflowVisualProjection{std::move(shared.state),
        std::move(shared.analysis), std::move(shared.analysisResult),
        std::move(shared.transitionFrame),
        std::move(shared.mathematicalGeometry)};
#if 0 // Replaced by Workflow::ResolveVisualPresentation shared authority.
    auto* store = g_workflowBinding.Store();
    if (!store || !g_workflowRuntime) return std::nullopt;
    const auto& graph = g_workflowRuntime->Graph();
    std::set<Workflow::NodeId> active;
    std::function<std::optional<ResolvedWorkflowVisualProjection>(
        const Workflow::NodeId&)> build;
    build = [&](const Workflow::NodeId& nodeId)
        -> std::optional<ResolvedWorkflowVisualProjection>
    {
        if (!active.insert(nodeId).second) return std::nullopt;
        struct ActiveGuard
        {
            std::set<Workflow::NodeId>& active;
            Workflow::NodeId node;
            ~ActiveGuard() { active.erase(node); }
        } guard{active, nodeId};
        const Workflow::WorkflowNode* node = graph.FindNode(nodeId);
        if (!node) return std::nullopt;

        if (node->TypeIdentity() == "transition")
        {
#if defined(_DEBUG)
            for (const auto& [connectionId, connection] : graph.Connections())
            {
                (void)connectionId;
                if (connection.targetNodeId != nodeId) continue;
                const auto* source = graph.FindNode(connection.sourceNodeId);
                std::wostringstream fields;
                const std::string& port = connection.targetPortId.Value();
                fields << L"transition=" << DiagnosticNodeId(nodeId)
                    << L" port=" << std::wstring(port.begin(), port.end())
                    << L" connected=" << DiagnosticNodeId(connection.sourceNodeId)
                    << L" sourceType=";
                if (source)
                {
                    const std::string& type = source->TypeIdentity();
                    fields << std::wstring(type.begin(), type.end());
                }
                else fields << L"missing";
                fields << L" valid=" << (source ? 1 : 0);
                LogPR61HotfixDiagnostic(L"TRANSITION_INPUT_RESOLVE",
                    fields.str());
            }
#endif
            auto evaluationContext = temporalContext;
            if (!evaluationContext)
            {
                const auto* transition = store->FindTransition(nodeId);
                if (transition)
                    evaluationContext = Workflow::TemporalEvaluationContext::FromUnit(
                        transition->previewProgress);
            }
            if (!evaluationContext)
            {
                if (failureReason && failureReason->empty())
                    *failureReason = L"Transition time is invalid.";
                return std::nullopt;
            }
            const auto sequenceResolution =
                Workflow::ResolveTemporalVisualSequence(graph, *store, nodeId);
            if (sequenceResolution.IsResolved() &&
                sequenceResolution.sequence->segments.size() > 1)
            {
                const auto sequenceTime = segmentLocalTransitionId &&
                        nodeId == *segmentLocalTransitionId
                    ? Workflow::EvaluateTemporalVisualSegment(
                        *sequenceResolution.sequence, nodeId, *evaluationContext)
                    : Workflow::EvaluateTemporalVisualSequence(
                        *sequenceResolution.sequence, *evaluationContext);
                if (!sequenceTime) return std::nullopt;
                const auto& segment = sequenceResolution.sequence->segments[
                    sequenceTime->segmentIndex];
                auto first = build(segment.sourceVisualNodeId);
                auto second = build(segment.targetVisualNodeId);
                if (!first || !second || first->transitionFrame ||
                    second->transitionFrame) return std::nullopt;
                const auto sourceGeometry =
                    BuildTransitionGeometryInput(first->state);
                const auto targetGeometry =
                    BuildTransitionGeometryInput(second->state);
                if (!sourceGeometry || !targetGeometry) return std::nullopt;
                const auto capability =
                    Workflow::ResolveTemporalSegmentCapabilities(segment,
                        sourceGeometry->capabilities,
                        targetGeometry->capabilities);
                if (capability.status == Workflow::
                        TemporalSegmentCapabilityStatus::
                            UnsupportedSpecializedMode)
                {
                    if (failureReason && failureReason->empty())
                        *failureReason = L"This specialized Function mode is not supported inside a multi-segment sequence.";
                    return std::nullopt;
                }
                if (!capability.IsResolved()) return std::nullopt;
                auto frame = Workflow::EvaluatePresentedTransition(
                    capability.plan,
                    *sourceGeometry, *targetGeometry,
                    sequenceTime->easedProgress,
                    capability.transition.strategySelection,
                    capability.transition.appearance,
                    capability.motionPlan);
                if (!frame.valid) return std::nullopt;
                EditorState representative = sequenceTime->linearProgress < .5
                    ? first->state : second->state;
                representative.width = (std::max)(first->state.width,
                    second->state.width);
                representative.height = (std::max)(first->state.height,
                    second->state.height);
                return ResolvedWorkflowVisualProjection{
                    std::move(representative), std::nullopt, std::move(frame)};
            }
            if (!sequenceResolution.IsResolved() && failureReason &&
                failureReason->empty())
                *failureReason = L"Temporal transition chain is invalid or ambiguous.";
            const auto generated = Workflow::ResolveGeneratedVisual(
                graph, *store, nodeId, *evaluationContext);
            if (!generated.IsResolved())
            {
#if defined(_DEBUG)
                std::wostringstream fields;
                fields << L"transition=" << DiagnosticNodeId(nodeId)
                    << L" status=" << static_cast<int>(generated.status)
                    << L" valid=0";
                LogPR61HotfixDiagnostic(L"TRANSITION_GENERATED", fields.str());
#endif
                return std::nullopt;
            }
            if (generated.result->mathematicalGeometry)
            {
                EditorState representative{};
                representative.width = 600;
                representative.height = 400;
                return ResolvedWorkflowVisualProjection{std::move(representative),
                    std::nullopt, std::nullopt,
                    generated.result->mathematicalGeometry};
            }
            auto first = build(generated.result->inputA);
            auto second = generated.result->inputB
                ? build(*generated.result->inputB) : std::nullopt;
            if (!first || (Workflow::RequiresSecondVisual(
                    generated.result->kind) && !second))
            {
#if defined(_DEBUG)
                std::wostringstream fields;
                fields << L"transition=" << DiagnosticNodeId(nodeId)
                    << L" mode=" << static_cast<int>(generated.result->kind)
                    << L" valid=0 reason=upstream-projection"
                    << L" aResolved=" << (first ? 1 : 0)
                    << L" bResolved=" << (second ? 1 : 0);
                LogPR61HotfixDiagnostic(L"TRANSITION_GENERATED", fields.str());
#endif
                return std::nullopt;
            }
            const auto kind = generated.result->kind;
            const double t = generated.result->easedProgress;
            if (kind == Workflow::GeneratedVisualKind::ChartTransition ||
                kind == Workflow::GeneratedVisualKind::FunctionChartTransition)
            {
                if (second && generated.result->universalTransition)
                {
                    const auto sourceGeometry =
                        BuildTransitionGeometryInput(first->state);
                    const auto targetGeometry =
                        BuildTransitionGeometryInput(second->state);
                    if (sourceGeometry && targetGeometry)
                    {
                        auto frame = generated.result->motionPlan
                            ? Workflow::EvaluatePresentedTransition(
                                *generated.result->universalTransition,
                                *sourceGeometry, *targetGeometry, t,
                                generated.result->strategySelection,
                                generated.result->appearance,
                                *generated.result->motionPlan)
                            : Workflow::CrossVisualTransitionFrame{};
                        if (frame.valid)
                        {
                            ResolvedWorkflowVisualProjection result{
                                t < 0.5 ? first->state : second->state,
                                std::nullopt, std::move(frame)};
                            return result;
                        }
                    }
                }
                std::wstring_view incompatibility;
                if (!second) incompatibility = L"missing-b";
                else if (first->state.functionEnabled ||
                    second->state.functionEnabled) incompatibility = L"function-input";
                else if (first->state.chartType != second->state.chartType)
                    incompatibility = L"chart-type";
                else if (first->state.chartType != static_cast<int>(ChartType::Bar) &&
                    first->state.chartType != static_cast<int>(ChartType::Line) &&
                    first->state.chartType != static_cast<int>(ChartType::Scatter))
                    incompatibility = L"unsupported-chart";
                else if (first->state.data.size() != second->state.data.size())
                    incompatibility = L"point-count";
                else if (first->state.data.empty()) incompatibility = L"empty-data";
                else if (first->state.xData.mode != second->state.xData.mode)
                    incompatibility = L"x-mode";
                if (!incompatibility.empty())
                {
                    if (failureReason && failureReason->empty())
                        *failureReason = incompatibility == L"chart-type"
                            ? L"Cross-chart morph is not available in the current transition implementation."
                            : L"Chart Transition inputs are incompatible.";
#if defined(_DEBUG)
                    LogTransitionCompatibility(nodeId, &first->state,
                        second ? &second->state : nullptr, L"fail",
                        incompatibility);
#endif
                    return std::nullopt;
                }
#if defined(_DEBUG)
                LogTransitionCompatibility(nodeId, &first->state,
                    &second->state, L"pass", L"none");
#endif
                EditorState result = t < 0.5 ? first->state : second->state;
                result.width = static_cast<int>(std::lround(first->state.width +
                    (second->state.width - first->state.width) * t));
                result.height = static_cast<int>(std::lround(first->state.height +
                    (second->state.height - first->state.height) * t));
                result.colorRule.unifiedColor = InterpolateWorkflowColor(
                    first->state.colorRule.unifiedColor,
                    second->state.colorRule.unifiedColor, t);
                for (std::size_t index = 0; index < result.data.size(); ++index)
                {
                    if (!std::isfinite(first->state.data[index].value) ||
                        !std::isfinite(second->state.data[index].value))
                        return std::nullopt;
                    result.data[index].value = static_cast<float>(
                        first->state.data[index].value +
                        (second->state.data[index].value -
                            first->state.data[index].value) * t);
                    result.data[index].color = InterpolateWorkflowColor(
                        first->state.data[index].color,
                        second->state.data[index].color, t);
                    result.data[index].opacity = static_cast<int>(std::lround(
                        first->state.data[index].opacity +
                        (second->state.data[index].opacity -
                            first->state.data[index].opacity) * t));
                }
                if (result.xData.mode == XData::Mode::Explicit)
                {
                    for (std::size_t index = 0;
                         index < result.data.size(); ++index)
                    {
                        if (!std::isfinite(first->state.xData.values[index]) ||
                            !std::isfinite(second->state.xData.values[index]))
                            return std::nullopt;
                        result.xData.values[index] =
                            first->state.xData.values[index] +
                            (second->state.xData.values[index] -
                                first->state.xData.values[index]) * t;
                    }
                }
#if defined(_DEBUG)
                {
                    std::wostringstream fields;
                    fields << L"transition=" << DiagnosticNodeId(nodeId)
                        << L" mode=" << static_cast<int>(kind)
                        << L" t=" << generated.result->progress
                        << L" eased=" << t << L" valid=1 generated=chart"
                        << L" count=" << result.data.size();
                    LogPR61HotfixDiagnostic(L"TRANSITION_GENERATED",
                        fields.str());
                }
#endif
                return ResolvedWorkflowVisualProjection{std::move(result),
                    std::nullopt, std::nullopt};
            }

            if (!first->state.functionEnabled ||
                (Workflow::RequiresSecondVisual(kind) &&
                    (!second || !second->state.functionEnabled)))
                return std::nullopt;
            if (second)
            {
                const double domainScale = (std::max)({1.0,
                    std::abs(first->state.functionXMin),
                    std::abs(first->state.functionXMax),
                    std::abs(second->state.functionXMin),
                    std::abs(second->state.functionXMax)});
                if (std::abs(first->state.functionXMin -
                        second->state.functionXMin) > 1.0e-9 * domainScale ||
                    std::abs(first->state.functionXMax -
                        second->state.functionXMax) > 1.0e-9 * domainScale)
                    return std::nullopt;
            }
            ResolvedWorkflowVisualProjection result = *first;
            MathematicalAnalysisState analysis{};
            const auto semantic =
                Workflow::EvaluateFunctionGeneratedSemantic(*generated.result);
            if (!semantic.valid) return std::nullopt;
            if (semantic.morphFunction)
            {
                std::wostringstream weightStream;
                weightStream << std::setprecision(17) << semantic.easedProgress;
                const std::wstring weight = weightStream.str();
                result.state.functionExpression = L"(1-(" + weight +
                    L"))*(" + first->state.functionExpression + L")+(" +
                    weight + L")*(" + second->state.functionExpression + L")";
            }
            if (semantic.showPointAndTangent)
            {
                analysis.pointEnabled = 1;
                analysis.tangentEnabled = 1;
                analysis.firstDerivativeEnabled = 1;
                analysis.secondDerivativeEnabled = 0;
                analysis.pointSource = AnalysisParameterSource::Transition;
                analysis.pointX = semantic.pointX;
            }
            else if (semantic.showIntegral)
            {
                analysis.pointEnabled = 0;
                analysis.tangentEnabled = 0;
                analysis.firstDerivativeEnabled = 0;
                analysis.secondDerivativeEnabled = 0;
                analysis.integralEnabled = 1;
                analysis.integralUpperSource = AnalysisParameterSource::Transition;
                analysis.integralA = semantic.integralA;
                analysis.integralB = semantic.integralB;
            }
            result.analysis = analysis;
#if defined(_DEBUG)
            {
                std::wostringstream fields;
                fields << L"transition=" << DiagnosticNodeId(nodeId)
                    << L" mode=" << static_cast<int>(kind)
                    << L" t=" << generated.result->progress
                    << L" eased=" << t << L" valid=1 generated=function"
                    << L" pointX=" << analysis.pointX
                    << L" integralA=" << analysis.integralA
                    << L" integralB=" << analysis.integralB;
                LogPR61HotfixDiagnostic(L"TRANSITION_GENERATED", fields.str());
            }
#endif
            return result;
        }

        if (node->TypeIdentity() == "style" ||
            node->TypeIdentity() == "animation" ||
            node->TypeIdentity() == "statistics")
        {
            const Workflow::WorkflowConnection* input = nullptr;
            for (const auto& [id, connection] : graph.Connections())
            {
                (void)id;
                if (connection.targetNodeId != nodeId ||
                    connection.targetPortId.Value() != "visual.in") continue;
                if (input) return std::nullopt;
                input = &connection;
            }
            return input ? build(input->sourceNodeId) : std::nullopt;
        }

        const auto resolution = Workflow::ResolveVisualProjectionContext(
            graph, nodeId);
        if (!resolution.IsResolved()) return std::nullopt;
        const Workflow::NodeId& ownerNodeId = *resolution.ownerNodeId;
        const auto* visual = store->FindVisual(ownerNodeId);
        if (!visual) return std::nullopt;
        EditorState projected;
        if (const auto* saved = std::any_cast<EditorState>(
                &visual->editorSnapshot))
            projected = *saved;
        else ProjectVisualCore(projected, *visual);
        if (visual->matrixBinding)
        {
            for (const auto& [id, connection] : graph.Connections())
            {
                (void)id;
                if (connection.targetNodeId != ownerNodeId ||
                    connection.targetPortId.Value() != "matrix.in") continue;
                const auto* value = g_workflowRuntime->Output(
                    connection.sourceNodeId, connection.sourcePortId);
                if (value && value->AsMatrix())
                    ProjectWorkflowMatrix(projected, *value->AsMatrix());
                break;
            }
        }
        else if (const auto* dataset = ResolveConnectedChartDataset(ownerNodeId))
        {
            if (!ProjectWorkflowDataset(projected, *dataset,
                    visual->datasetChartMapping, failureReason))
                return std::nullopt;
        }
        else if (visual->dataBinding)
        {
            if (const auto* data = store->FindData(
                    visual->dataBinding->resourceId))
                ProjectWorkflowData(projected, *data);
        }
        return ResolvedWorkflowVisualProjection{std::move(projected),
            std::nullopt, std::nullopt};
    };
    return build(requestedNodeId);
#endif
}

std::optional<ResolvedWorkflowVisualProjection>
BuildWorkflowResolvedVisualProjection(const Workflow::NodeId& requestedNodeId)
{
    return BuildWorkflowResolvedVisualProjection(requestedNodeId,
        std::nullopt, nullptr, nullptr);
}

std::optional<EditorState> BuildWorkflowVisualProjection(
    const Workflow::NodeId& nodeId)
{
    auto result = BuildWorkflowResolvedVisualProjection(nodeId);
    return result ? std::optional<EditorState>{std::move(result->state)}
                  : std::nullopt;
}

CompositeTransport::VisualSnapshot BuildCompositeVisualTransport(
    const EditorState& state, CompositeBoundedTransport::ValidationError& error)
{
    error = CompositeBoundedTransport::ValidationError::None;
    CompositeTransport::VisualSnapshot result;
    result.chartType = state.chartType;
    result.width = state.width;
    result.height = state.height;
    if (state.data.size() > CompositeTransport::kMaximumValues)
    {
        error = CompositeBoundedTransport::ValidationError::ExcessiveValueCount;
        return result;
    }
    result.valueCount = static_cast<std::uint32_t>(state.data.size());
    result.colorMode = static_cast<std::uint32_t>(state.colorRule.mode);
    result.unifiedColor = state.colorRule.unifiedColor;
    result.palette = state.colorRule.palette;
    result.gradientStartColor = state.colorRule.gradientStartColor;
    result.gradientEndColor = state.colorRule.gradientEndColor;
    result.opacityMode = static_cast<std::uint32_t>(state.opacityRule.mode);
    result.unifiedOpacity = state.opacityRule.unifiedOpacity;
    result.indexStartOpacity = state.opacityRule.indexStartOpacity;
    result.indexEndOpacity = state.opacityRule.indexEndOpacity;
    result.valueMinOpacity = state.opacityRule.valueMinOpacity;
    result.valueMaxOpacity = state.opacityRule.valueMaxOpacity;
    result.centerOpacity = state.opacityRule.centerOpacity;
    result.edgeOpacity = state.opacityRule.edgeOpacity;
    for (std::size_t index = 0; index < result.valueCount; ++index)
    {
        result.values[index] = {state.data[index].value,
            ColorRules::PackColorOpacity(state.data[index].color,
                state.data[index].opacity)};
        result.segmentStarts[index] = state.datasetSegmentStarts.size() ==
            state.data.size() && state.datasetSegmentStarts[index] != 0 ? 1u : 0u;
    }
    if (result.valueCount != 0) result.segmentStarts[0] = 1;
    result.xMode = static_cast<int>(state.xData.mode);
    result.xData.count = result.valueCount;
    for (std::size_t index = 0; index < XData::kCapacity; ++index)
        result.xData.values[index] = state.xData.values[index];
    result.valueMode = static_cast<int>(state.valueMode);
    result.seriesColor = state.colorRule.unifiedColor;
    result.seriesWidth = state.borderThickness;
    result.markerVisible = 1;
    result.markerShape = state.markerShape;
    result.markerSize = state.markerSize;
    result.markerColor = state.colorRule.unifiedColor;
    result.backgroundColor = state.backgroundColor;
    result.backgroundOpacity = state.backgroundOpacity;
    result.backgroundBorderColor = state.backgroundBorderColor;
    result.backgroundBorderThickness = state.borderThickness;
    result.backgroundBorderOpacity = state.borderOpacity;
    result.gridVisible = state.gridVisible;
    result.gridColor = state.gridColor;
    result.gridOpacity = state.gridOpacity;
    result.gridRows = state.rows;
    result.gridColumns = state.columns;
    result.gridThickness = state.gridThickness;
    result.animationEnabled = state.animationEnabled;
    result.animationMode = state.animationMode;
    result.animationEasing = state.animationEasing;
    result.animationRevealMode = state.animationRevealMode;
    result.animationGrowMode = state.animationGrowMode;
    result.animationStart = state.animationStartValue;
    result.animationEnd = state.animationEndValue;
    result.animationCurve = state.animationCurve;
    result.heatmapRows = state.heatmapRows;
    result.heatmapColumns = state.heatmapColumns;
    result.heatmapLowColor = state.heatmapLowColor;
    result.heatmapHighColor = state.heatmapHighColor;
    result.heatmapCellSpacing = state.heatmapCellSpacing;
    result.heatmapDefaultValue = state.heatmapDefaultValue;
    result.heatmapRevealPattern = state.heatmapRevealPattern;
    result.heatmapRevealTiming = state.heatmapRevealTiming;
    result.heatmapValueLabelsEnabled = state.heatmapValueLabelsEnabled;
    result.heatmapValueLabelColor = state.heatmapValueLabelColor;
    result.heatmapValueLabelSize = state.heatmapValueLabelSize;
    result.heatmapCategoryLabelsEnabled = state.heatmapCategoryLabelsEnabled;
    result.heatmapLegendEnabled = state.heatmapLegendEnabled;
    result.heatmapLabelTiming = state.heatmapLabelTiming;

    result.axis.showXAxis = state.showXAxis;
    result.axis.showYAxis = state.showYAxis;
    result.axis.showXAxisTicks = state.showXAxisTicks;
    result.axis.showYAxisTicks = state.showYAxisTicks;
    result.axis.showXAxisLabels = state.showXAxisLabels;
    result.axis.showYAxisLabels = state.showYAxisLabels;
    result.axis.labelColorMode = state.axisLabelColorMode;
    result.axis.titleColorMode = state.axisTitleColorMode;
    result.axis.xPosition = state.xAxisPosition;
    result.axis.yPosition = state.yAxisPosition;
    result.axis.titlePosition = state.axisTitlePosition;
    result.axis.xTitleEnabled = state.xAxisTitleEnabled;
    result.axis.yTitleEnabled = state.yAxisTitleEnabled;
    result.axis.axisColor = state.axisColor;
    result.axis.labelColor = state.axisLabelColor;
    result.axis.titleColor = state.axisTitleColor;
    result.axis.xCustomValue = state.xAxisCustomValue;
    result.axis.yCustomValue = state.yAxisCustomValue;
    result.axis.width = state.axisWidth;
    result.axis.opacity = state.axisOpacity;
    result.axis.tickLength = state.axisTickLength;
    result.axis.labelSize = state.axisLabelSize;
    result.axis.titleSize = state.axisTitleSize;
    std::string firstUtf8, secondUtf8;
    if (!StrictWideToUtf8(state.xAxisTitleText, firstUtf8) ||
        !StrictWideToUtf8(state.yAxisTitleText, secondUtf8))
        error = CompositeBoundedTransport::ValidationError::InvalidUtf8;
    else if (CompositeSemanticState::EncodeBoundedUtf8(firstUtf8, secondUtf8,
        result.axisTitles) == CompositeSemanticState::TextError::TooLong)
        error = CompositeBoundedTransport::ValidationError::AxisTitleTooLong;
    else if (CompositeSemanticState::DecodeValidatedUtf8(result.axisTitles,
        firstUtf8, secondUtf8) != CompositeSemanticState::TextError::None)
        error = CompositeBoundedTransport::ValidationError::InvalidUtf8;

    auto copyMean = [&](CompositeSemanticState::MeanState& mean)
    {
        mean.enabled = state.meanLineEnabled; mean.style = state.meanLineStyle;
        mean.color = state.meanLineColor; mean.width = state.meanLineWidth;
        mean.opacity = state.meanLineOpacity;
        mean.aboveBelowEnabled = state.aboveBelowMeanEnabled;
        mean.aboveColor = state.aboveMeanColor; mean.belowColor = state.belowMeanColor;
        mean.areaEnabled = state.meanDifferenceAreaFillEnabled;
        mean.areaOpacity = state.meanAreaOpacity;
    };
    auto copyCurve = [&](CompositeSemanticState::CurveState& curve)
    {
        curve.enabled = state.curveEnabled; curve.model = state.curveModel;
        curve.fitMode = state.curveFitMode; curve.polynomialDegree = state.polynomialDegree;
        curve.movingAverageWindow = state.movingAverageWindow;
        std::copy(std::begin(state.manualCurveCoefficients),
            std::end(state.manualCurveCoefficients), curve.coefficients.begin());
        curve.color = state.curveColor; curve.width = state.curveWidth;
        curve.opacity = state.curveOpacity; curve.showEquation = state.showCurveEquation;
        curve.showRSquared = state.showCurveRSquared;
        curve.showAdjustedRSquared = state.showAdjustedCurveRSquared;
        curve.infoPosition = state.curveInfoPosition; curve.infoSize = state.curveInfoSize;
    };
    switch (static_cast<ChartType>(state.chartType))
    {
    case ChartType::Bar:
        result.chartState.bar.baselineMode = static_cast<int>(state.barBaselineMode);
        result.chartState.bar.customBaseline = state.customBarBaseline;
        result.chartState.bar.colorMode = static_cast<int>(state.barColorMode);
        result.chartState.bar.positiveColor = state.positiveBarColor;
        result.chartState.bar.negativeColor = state.negativeBarColor;
        result.chartState.bar.spacing = state.spacing;
        result.chartState.bar.width = state.borderThickness;
        result.chartState.bar.revealMode = state.animationRevealMode;
        copyMean(result.chartState.bar.mean);
        break;
    case ChartType::Line:
        result.chartState.line = {};
        result.chartState.line.lineStyle = state.lineStyle;
        copyMean(result.chartState.line.mean);
        result.chartState.line.sdEnabled = state.sdBandEnabled;
        result.chartState.line.sdMode = state.sdMode;
        result.chartState.line.sdBoundaryEnabled = state.sdBoundaryLinesEnabled;
        result.chartState.line.sdBoundaryStyle = state.sdBoundaryLineStyle;
        result.chartState.line.sdMultiplier = state.sdMultiplier;
        result.chartState.line.sdBandOpacity = state.sdBandOpacity;
        result.chartState.line.sdBoundaryWidth = state.sdBoundaryLineWidth;
        result.chartState.line.sdBandColor = state.sdBandColor;
        result.chartState.line.sdBoundaryColor = state.sdBoundaryLineColor;
        copyCurve(result.chartState.line.curve);
        break;
    case ChartType::Scatter:
        result.chartState.scatter = {};
        copyMean(result.chartState.scatter.mean);
        result.chartState.scatter.regressionEnabled = state.regressionEnabled;
        result.chartState.scatter.regressionStyle = state.regressionStyle;
        result.chartState.scatter.residualEnabled = state.residualLinesEnabled;
        result.chartState.scatter.residualStyle = state.residualLineStyle;
        result.chartState.scatter.outlierMode = state.outlierDetectionMode;
        result.chartState.scatter.formulaEnabled = state.regressionFormulaEnabled;
        result.chartState.scatter.rSquaredEnabled = state.regressionRSquaredEnabled;
        result.chartState.scatter.residualBandEnabled = state.regressionResidualBandEnabled;
        result.chartState.scatter.residualOutlierEnabled = state.regressionResidualOutlierHighlightEnabled;
        result.chartState.scatter.regressionWidth = state.regressionWidth;
        result.chartState.scatter.regressionOpacity = state.regressionOpacity;
        result.chartState.scatter.residualWidth = state.residualLineWidth;
        result.chartState.scatter.residualOpacity = state.residualLineOpacity;
        result.chartState.scatter.iqrThreshold = state.outlierIqrThreshold;
        result.chartState.scatter.zThreshold = state.outlierZThreshold;
        result.chartState.scatter.outlierSize = state.outlierSize;
        result.chartState.scatter.residualThreshold = state.regressionResidualThresholdMultiplier;
        result.chartState.scatter.residualBandOpacity = state.regressionResidualBandOpacity;
        result.chartState.scatter.regressionColor = state.regressionColor;
        result.chartState.scatter.residualColor = state.residualLineColor;
        result.chartState.scatter.outlierColor = state.outlierColor;
        result.chartState.scatter.residualBandColor = state.regressionResidualBandColor;
        copyCurve(result.chartState.scatter.curve);
        break;
    case ChartType::Polar:
        result.chartState.polar = {};
        result.chartState.polar.style = state.polarStyle;
        result.chartState.polar.direction = state.direction;
        result.chartState.polar.innerRadius = state.innerRadius;
        result.chartState.polar.borderEnabled = state.sliceBorder;
        result.chartState.polar.startAngle = state.startAngle;
        result.chartState.polar.borderWidth = state.borderWidth;
        result.chartState.polar.borderColor = state.colorRule.unifiedColor;
        break;
    case ChartType::BoxPlot:
        result.chartState.boxPlot = {};
        result.chartState.boxPlot.orientation = state.boxOrientation;
        result.chartState.boxPlot.whiskerMode = state.boxWhiskerMode;
        result.chartState.boxPlot.boxWidth = state.boxWidth;
        result.chartState.boxPlot.fillOpacity = state.boxFillOpacity;
        result.chartState.boxPlot.borderWidth = state.boxBorderWidth;
        result.chartState.boxPlot.medianWidth = state.boxMedianWidth;
        result.chartState.boxPlot.whiskerWidth = state.boxWhiskerWidth;
        result.chartState.boxPlot.capSize = state.boxWhiskerCapSize;
        result.chartState.boxPlot.fillColor = state.boxFillColor;
        result.chartState.boxPlot.borderColor = state.boxBorderColor;
        result.chartState.boxPlot.medianColor = state.boxMedianColor;
        result.chartState.boxPlot.whiskerColor = state.boxWhiskerColor;
        break;
    case ChartType::NormalDistribution:
        result.chartState.distribution = {};
        result.chartState.distribution.extent = state.distributionExtent;
        result.chartState.distribution.curveWidth = state.distributionCurveWidth;
        result.chartState.distribution.baselineWidth = state.distributionBaselineWidth;
        result.chartState.distribution.meanWidth = state.distributionMeanWidth;
        result.chartState.distribution.sigmaWidth = state.distributionSigmaWidth;
        result.chartState.distribution.fillOpacity = state.distributionFillOpacity;
        result.chartState.distribution.kdeBandwidth = state.kdeManualBandwidth;
        result.chartState.distribution.kdeCurveWidth = state.kdeCurveWidth;
        result.chartState.distribution.kdeRegionOpacity = state.kdeRegionOpacity;
        result.chartState.distribution.curveColor = state.distributionCurveColor;
        result.chartState.distribution.baselineColor = state.distributionBaselineColor;
        result.chartState.distribution.meanColor = state.distributionMeanColor;
        result.chartState.distribution.sigmaColor = state.distributionSigmaColor;
        result.chartState.distribution.fillColor = state.distributionFillColor;
        result.chartState.distribution.kdeCurveColor = state.kdeCurveColor;
        result.chartState.distribution.kdeRegionColor = state.kdeRegionColor;
        result.chartState.distribution.standardDeviationMode = state.sdMode;
        result.chartState.distribution.baselineEnabled = state.distributionBaselineEnabled;
        result.chartState.distribution.meanEnabled = state.distributionMeanEnabled;
        result.chartState.distribution.sigmaEnabled = state.distributionSigmaEnabled;
        result.chartState.distribution.fillEnabled = state.distributionFillEnabled;
        result.chartState.distribution.sigmaLabels = state.distributionSigmaLabels;
        result.chartState.distribution.percentageLabels = state.distributionPercentageLabels;
        result.chartState.distribution.percentageMode = state.distributionPercentageMode;
        result.chartState.distribution.fitMode = state.distributionFitMode;
        result.chartState.distribution.kdeBandwidthMode = state.kdeBandwidthMode;
        result.chartState.distribution.kdeRegionsEnabled = state.kdeRegionsEnabled;
        result.chartState.distribution.kdeRegionSelection = state.kdeRegionSelection;
        result.chartState.distribution.kdeBoundariesEnabled = state.kdeBoundariesEnabled;
        result.chartState.distribution.kdeLabelsEnabled = state.kdeLabelsEnabled;
        break;
    default: break;
    }

    result.function.enabled = state.functionEnabled;
    result.function.inputMode = static_cast<int>(state.functionInputMode);
    result.function.viewportMode = static_cast<int>(state.functionViewportMode);
    result.function.outputRangeEnabled = state.functionOutputRange.enabled;
    result.function.outputHasMinimum = state.functionOutputRange.hasMinimum;
    result.function.outputMinimumInclusive = state.functionOutputRange.minimumInclusive;
    result.function.outputHasMaximum = state.functionOutputRange.hasMaximum;
    result.function.outputMaximumInclusive = state.functionOutputRange.maximumInclusive;
    result.function.showAsymptotes = state.showAsymptotes;
    result.function.xMin = state.functionXMin; result.function.xMax = state.functionXMax;
    result.function.viewportYMin = state.functionViewportYMin;
    result.function.viewportYMax = state.functionViewportYMax;
    result.function.outputMin = state.functionOutputRange.minimum;
    result.function.outputMax = state.functionOutputRange.maximum;
    result.function.color = state.functionColor;
    result.function.asymptoteColor = state.asymptoteColor;
    result.function.width = state.functionWidth; result.function.opacity = state.functionOpacity;
    result.function.asymptoteWidth = state.asymptoteWidth;
    result.function.asymptoteOpacity = state.asymptoteOpacity;
    const std::wstring functionDefinition = state.functionInputMode == FunctionInputMode::Piecewise
        ? SerializePiecewiseDefinition(state.piecewiseFunction) :
        state.functionInputMode == FunctionInputMode::RelationSystem ?
            Mathematics::SerializeRelationSystem(state.relationSystem) :
            state.functionExpression;
    if (!StrictWideToUtf8(functionDefinition, firstUtf8))
        error = CompositeBoundedTransport::ValidationError::InvalidUtf8;
    else
    {
        const auto textError = CompositeSemanticState::EncodeBoundedUtf8(
            firstUtf8, result.functionDefinition);
        if (textError == CompositeSemanticState::TextError::TooLong)
            error = CompositeBoundedTransport::ValidationError::FunctionDefinitionTooLong;
        else if (textError != CompositeSemanticState::TextError::None)
            error = CompositeBoundedTransport::ValidationError::InvalidUtf8;
    }

    result.backgroundImage.enabled = state.backgroundImageEnabled;
    result.backgroundImage.fitMode = static_cast<int>(state.backgroundImageFitMode);
    result.backgroundImage.opacity = state.backgroundImageOpacity;
    result.backgroundImage.scale = state.backgroundImageScale;
    if (!StrictWideToUtf8(state.backgroundImagePath, firstUtf8))
        error = CompositeBoundedTransport::ValidationError::InvalidUtf8;
    else
    {
        const auto textError = CompositeSemanticState::EncodeBoundedUtf8(
            firstUtf8, result.backgroundPath);
        if (textError == CompositeSemanticState::TextError::TooLong)
            error = CompositeBoundedTransport::ValidationError::BackgroundPathTooLong;
        else if (textError != CompositeSemanticState::TextError::None)
            error = CompositeBoundedTransport::ValidationError::InvalidUtf8;
    }
    const std::wstring rowLabels = SerializeHeatmapCategoryLabels(state.heatmapRowLabels);
    const std::wstring columnLabels = SerializeHeatmapCategoryLabels(state.heatmapColumnLabels);
    if (!StrictWideToUtf8(rowLabels, firstUtf8) ||
        !StrictWideToUtf8(columnLabels, secondUtf8))
        error = CompositeBoundedTransport::ValidationError::InvalidUtf8;
    else
    {
        const auto textError = CompositeSemanticState::EncodeBoundedUtf8(
            firstUtf8, secondUtf8, result.heatmapLabels);
        if (textError == CompositeSemanticState::TextError::TooLong)
            error = CompositeBoundedTransport::ValidationError::HeatmapLabelsTooLong;
        else if (textError != CompositeSemanticState::TextError::None)
            error = CompositeBoundedTransport::ValidationError::InvalidUtf8;
    }
    return result;
}

std::uint64_t StableCompositeElementId(const Workflow::ConnectionId& id) noexcept
{
    std::uint64_t hash = 1469598103934665603ull;
    for (const unsigned char byte : id.Value())
    {
        hash ^= byte;
        hash *= 1099511628211ull;
    }
    return hash;
}

bool BuildCompositeTransport(CompositeTransport::Snapshot& result,
    CompositeBoundedTransport::ValidationError& validationError,
    std::size_t& failingElement)
{
    validationError = CompositeBoundedTransport::ValidationError::None;
    failingElement = static_cast<std::size_t>(-1);
    static_assert(Workflow::kMaximumCompositeElements ==
        CompositeTransport::kMaximumElements);
    const auto* composite = g_workflowBinding.FormalComposite();
    if (!composite) return false;
    if (composite->elements.size() >
        CompositeBoundedTransport::kMaximumElements)
    {
        validationError = CompositeBoundedTransport::ValidationError::ExcessiveElementCount;
        return false;
    }
    result = {};
    result.canvasWidth = composite->canvasWidth;
    result.canvasHeight = composite->canvasHeight;
    std::vector<Workflow::CompositeElementState> ordered = composite->elements;
    std::sort(ordered.begin(), ordered.end(), [](const auto& left, const auto& right)
    {
        return left.zOrder < right.zOrder ||
            (left.zOrder == right.zOrder && left.connectionId < right.connectionId);
    });
    for (std::size_t elementIndex = 0; elementIndex < ordered.size();
         ++elementIndex)
    {
        const auto& element = ordered[elementIndex];
        const auto visual = BuildWorkflowVisualProjection(element.sourceVisualNodeId);
        if (!visual)
        {
            validationError = CompositeBoundedTransport::ValidationError::MissingDescriptor;
            failingElement = elementIndex;
            return false;
        }
        auto& output = result.elements[result.elementCount++];
        output.stableId = StableCompositeElementId(element.connectionId);
        output.x = element.x; output.y = element.y;
        output.width = element.width; output.height = element.height;
        output.zOrder = element.zOrder;
        output.visible = element.visible ? 1u : 0u;
        output.visual = BuildCompositeVisualTransport(*visual, validationError);
        // The bounded schema already transports the effective background-fill
        // opacity. Override only that field; the source VisualNodeState and
        // background-image opacity remain unchanged.
        output.visual.backgroundOpacity = element.backgroundOpacity;
        if (validationError != CompositeBoundedTransport::ValidationError::None)
        {
            failingElement = elementIndex;
            return false;
        }
    }
    const auto snapshotError = CompositeTransport::Validate(result);
    if (snapshotError != CompositeTransport::ValidationError::None)
    {
        validationError = snapshotError == CompositeTransport::ValidationError::ExcessiveElementCount
            ? CompositeBoundedTransport::ValidationError::ExcessiveElementCount
            : snapshotError == CompositeTransport::ValidationError::InvalidVisual
                ? CompositeBoundedTransport::ValidationError::InvalidVisualKind
                : CompositeBoundedTransport::ValidationError::InvalidData;
        return false;
    }
    return true;
}

std::uint64_t NextCompositeTransportGeneration() noexcept
{
    const std::uint64_t result = g_nextCompositeTransportGeneration++;
    if (g_nextCompositeTransportGeneration == 0)
        g_nextCompositeTransportGeneration = 1;
    return result == 0 ? NextCompositeTransportGeneration() : result;
}

std::uint64_t NextGeneratedVisualTransportGeneration() noexcept
{
    const std::uint64_t result = g_nextGeneratedVisualTransportGeneration++;
    if (g_nextGeneratedVisualTransportGeneration == 0)
        g_nextGeneratedVisualTransportGeneration = 1;
    return result == 0 ? NextGeneratedVisualTransportGeneration() : result;
}

std::uint64_t NextMathematicalAnimationTransportGeneration() noexcept
{
    const std::uint64_t result =
        g_nextMathematicalAnimationTransportGeneration++;
    if (g_nextMathematicalAnimationTransportGeneration == 0)
        g_nextMathematicalAnimationTransportGeneration = 1;
    return result == 0 ? NextMathematicalAnimationTransportGeneration() : result;
}

void SetPendingMathematicalAnimationUnavailable()
{
    const auto generation = NextMathematicalAnimationTransportGeneration();
    g_pendingMathematicalAnimationTransport =
        Mathematics::FormalTransport::Unavailable(generation);
    g_pendingMatrixSequenceTransport =
        Mathematics::FormalTransport::UnavailableSequence(generation);
    g_pendingMatrixCalculationTransport =
        Mathematics::CalculationFormalTransport::Unavailable(generation);
}

void ResetPendingMathematicalAnimationTransport()
{
    g_pendingMathematicalAnimationTransport.reset();
    g_pendingMatrixSequenceTransport.reset();
    g_pendingMatrixCalculationTransport.reset();
}

std::optional<Workflow::NodeId> FindGeneratedTransitionProducer(
    const Workflow::NodeId& requestedNodeId)
{
    if (!g_workflowRuntime) return std::nullopt;
    const auto& graph = g_workflowRuntime->Graph();
    std::set<Workflow::NodeId> active;
    std::function<std::optional<Workflow::NodeId>(const Workflow::NodeId&)>
        find = [&](const Workflow::NodeId& nodeId)
            -> std::optional<Workflow::NodeId>
    {
        if (!active.insert(nodeId).second) return std::nullopt;
        const auto* node = graph.FindNode(nodeId);
        if (!node) return std::nullopt;
        if (node->TypeIdentity() == "transition") return nodeId;
        if (node->TypeIdentity() != "style" &&
            node->TypeIdentity() != "animation" &&
            node->TypeIdentity() != "statistics") return std::nullopt;
        const Workflow::WorkflowConnection* input = nullptr;
        for (const auto& [id, connection] : graph.Connections())
        {
            (void)id;
            if (connection.targetNodeId != nodeId ||
                connection.targetPortId.Value() != "visual.in") continue;
            if (input) return std::nullopt;
            input = &connection;
        }
        return input ? find(input->sourceNodeId) : std::nullopt;
    };
    return find(requestedNodeId);
}

enum class GeneratedTransportBuildStatus
{
    NotGenerated,
    Ready,
    Invalid
};

GeneratedTransportBuildStatus BuildMathematicalAnimationFormalTransport(
    const Workflow::NodeId& requestedNodeId,
    Mathematics::FormalTransport::TransportSet& output,
    Mathematics::FormalTransport::SequenceTransportSet& sequenceOutput,
    Mathematics::CalculationFormalTransport::TransportSet& calculationOutput,
    EditorState& representativeState, std::wstring& status)
{
    auto* store = g_workflowBinding.Store();
    if (!store || !g_workflowRuntime)
        return GeneratedTransportBuildStatus::Invalid;
    const auto transitionId = FindGeneratedTransitionProducer(requestedNodeId);
    if (!transitionId) return GeneratedTransportBuildStatus::NotGenerated;
    const auto* state = store->FindTransition(*transitionId);
    if (!state || state->mathematicalAnimation.mode ==
            Mathematics::MathematicalAnimationMode::None)
        return GeneratedTransportBuildStatus::NotGenerated;

    std::optional<Workflow::NodeId> relationA;
    std::optional<Workflow::NodeId> relationB;
    std::optional<Workflow::NodeId> matrixInput;
    for (const auto& [id, connection] :
        g_workflowRuntime->Graph().Connections())
    {
        (void)id;
        if (connection.targetNodeId != *transitionId) continue;
        if (connection.targetPortId.Value() == "relation.a")
            relationA = connection.sourceNodeId;
        else if (connection.targetPortId.Value() == "relation.b")
            relationB = connection.sourceNodeId;
        else if (connection.targetPortId.Value() == "matrix.in")
            matrixInput = connection.sourceNodeId;
    }

    std::wstring formulaA;
    std::wstring formulaB;
    const MatrixData* matrix = nullptr;
    std::optional<MatrixData> resolvedMatrix;
    if (relationA)
    {
        const auto* visual = store->FindVisual(*relationA);
        if (visual) formulaA = visual->mathematicalRelation;
    }
    if (relationB)
    {
        const auto* visual = store->FindVisual(*relationB);
        if (visual) formulaB = visual->mathematicalRelation;
    }
    if (matrixInput)
    {
        const auto* source = store->FindMatrixSource(*matrixInput);
        if (source) matrix = &source->matrix;
        else if (const auto* operation = store->FindMatrix(*matrixInput))
        {
            resolvedMatrix = operation->history.CurrentResult();
            if (resolvedMatrix) matrix = &*resolvedMatrix;
        }
    }

    const auto requiredInputs = Workflow::RequiredInputsForTransitionMode(*state);
    const bool inputsValid = requiredInputs.valid &&
        (!requiredInputs.relationA || !formulaA.empty()) &&
        (!requiredInputs.relationB || !formulaB.empty()) &&
        (!requiredInputs.matrix || matrix != nullptr);
    if (!inputsValid)
    {
        status = L"Mathematical animation input is unresolved.";
        return GeneratedTransportBuildStatus::Invalid;
    }
    auto configuration = state->mathematicalAnimation;
    configuration.easing = static_cast<std::int32_t>(state->easing);
    const auto generation = NextMathematicalAnimationTransportGeneration();
    bool encoded = false;
    if (configuration.mode ==
        Mathematics::MathematicalAnimationMode::MatrixCalculationSequence)
    {
        encoded = Mathematics::CalculationFormalTransport::Encode(
            configuration.matrixCalculationSequence, generation,
            calculationOutput);
        output = Mathematics::FormalTransport::Unavailable(generation);
        sequenceOutput =
            Mathematics::FormalTransport::UnavailableSequence(generation);
    }
    else if (configuration.mode ==
        Mathematics::MathematicalAnimationMode::MatrixTransformationSequence)
    {
        encoded = Mathematics::FormalTransport::EncodeSequence(
            configuration.matrixTransformationSequence, matrix, generation,
            sequenceOutput);
        output = Mathematics::FormalTransport::Unavailable(generation);
        Mathematics::FormalTransport::MirrorSequenceSharedPayloadToSingle(
            sequenceOutput, output);
        calculationOutput =
            Mathematics::CalculationFormalTransport::Unavailable(generation);
    }
    else
    {
        encoded = Mathematics::FormalTransport::Encode(configuration, formulaA,
            formulaB, matrix, generation, output);
        sequenceOutput =
            Mathematics::FormalTransport::UnavailableSequence(generation);
        Mathematics::FormalTransport::MirrorSingleSharedPayloadToSequence(
            output, sequenceOutput);
        calculationOutput =
            Mathematics::CalculationFormalTransport::Unavailable(generation);
    }
    if (!encoded)
    {
        status = L"Mathematical animation exceeds its bounded Formal transport.";
        return GeneratedTransportBuildStatus::Invalid;
    }
    representativeState = g_lastWorkflowFormalProjection.value_or(EditorState{});
    representativeState.width = (std::max)(representativeState.width, 600);
    representativeState.height = (std::max)(representativeState.height, 400);
    return GeneratedTransportBuildStatus::Ready;
}

GeneratedTransportBuildStatus BuildGeneratedVisualFormalTransport(
    const Workflow::NodeId& requestedNodeId,
    Workflow::GeneratedVisualFormalTransport::TransportSet& output,
    EditorState& representativeState, std::wstring& status)
{
    auto* store = g_workflowBinding.Store();
    if (!store || !g_workflowRuntime) return GeneratedTransportBuildStatus::Invalid;
    const auto transitionId = FindGeneratedTransitionProducer(requestedNodeId);
    if (!transitionId) return GeneratedTransportBuildStatus::NotGenerated;
    const auto sequenceResolution = Workflow::ResolveTemporalVisualSequence(
        g_workflowRuntime->Graph(), *store, *transitionId);
    if (!sequenceResolution.IsResolved())
    {
        status = L"Generated Formal temporal sequence is unresolved.";
        return GeneratedTransportBuildStatus::Invalid;
    }
    const auto& sequence = *sequenceResolution.sequence;
    std::vector<Workflow::TransitionGeometryInput> endpointGeometry;
    std::vector<Workflow::TransitionNodeState> transitions;
    std::vector<double> durations;
    endpointGeometry.reserve(sequence.keyVisuals.size());
    transitions.reserve(sequence.segments.size());
    durations.reserve(sequence.segments.size());
    representativeState = EditorState{};
    for (const auto& keyVisual : sequence.keyVisuals)
    {
        auto projection = BuildWorkflowResolvedVisualProjection(keyVisual,
            Workflow::TemporalEvaluationContext{0.0}, &status);
        if (!projection || projection->transitionFrame)
        {
            status = L"Temporal sequence key visual is not canonical.";
            return GeneratedTransportBuildStatus::Invalid;
        }
        auto geometry = BuildTransitionGeometryInput(projection->state);
        if (!geometry)
        {
            status = L"Generated Formal transition geometry is invalid.";
            return GeneratedTransportBuildStatus::Invalid;
        }
        endpointGeometry.push_back(std::move(*geometry));
        representativeState.width = (std::max)(representativeState.width,
            projection->state.width);
        representativeState.height = (std::max)(representativeState.height,
            projection->state.height);
        if (endpointGeometry.size() == 1)
            representativeState = projection->state;
    }
    for (std::size_t index = 0; index < sequence.segments.size(); ++index)
    {
        const auto capability = Workflow::ResolveTemporalSegmentCapabilities(
            sequence.segments[index],
            endpointGeometry[index].capabilities,
            endpointGeometry[index + 1].capabilities);
        if (capability.status == Workflow::
                TemporalSegmentCapabilityStatus::UnsupportedSpecializedMode)
        {
            status = L"This specialized Function mode has no bounded multi-segment Formal projection.";
            return GeneratedTransportBuildStatus::Invalid;
        }
        if (!capability.IsResolved())
        {
            status = L"Temporal sequence segment capabilities are incompatible.";
            return GeneratedTransportBuildStatus::Invalid;
        }
        transitions.push_back(capability.transition);
        durations.push_back(sequence.segments[index].duration);
    }
    // Stable Function endpoints are already exactly 192 u-ordered samples.
    // Non-Function dense curves use the same bounded shared path policy.
    for (auto& geometry : endpointGeometry)
        if (geometry.curve.size() >
            Workflow::kStableFunctionTransitionSampleCount)
            geometry.curve = Workflow::ResampleTransitionPath(geometry.curve,
                Workflow::kStableFunctionTransitionSampleCount, false);
    const auto error = Workflow::GeneratedVisualFormalTransport::EncodeSequence(
        endpointGeometry, transitions, durations,
        representativeState.width, representativeState.height,
        NextGeneratedVisualTransportGeneration(), output);
    if (error != Workflow::GeneratedVisualFormalTransport::ValidationError::None)
    {
        status = L"Generated Formal transition exceeds its bounded transport.";
        return GeneratedTransportBuildStatus::Invalid;
    }
    return GeneratedTransportBuildStatus::Ready;
}

bool BuildBoundedCompositeTransport(
    CompositeBoundedTransport::TransportSet& result, std::wstring& status,
    Workflow::FormalApplyFailureReason& failureReason)
{
    CompositeTransport::Snapshot sessionSnapshot;
    CompositeBoundedTransport::ValidationError buildError{};
    std::size_t failingElement = static_cast<std::size_t>(-1);
    if (!BuildCompositeTransport(sessionSnapshot, buildError, failingElement))
    {
        const auto* composite = g_workflowBinding.FormalComposite();
        switch (buildError)
        {
        case CompositeBoundedTransport::ValidationError::AxisTitleTooLong:
            failureReason = Workflow::FormalApplyFailureReason::AxisTitleLimitExceeded;
            status = std::wstring(GetString(UIStringKey::CompositeAxisTitlesTooLong)); break;
        case CompositeBoundedTransport::ValidationError::FunctionDefinitionTooLong:
            failureReason = Workflow::FormalApplyFailureReason::FunctionLimitExceeded;
            status = std::wstring(GetString(UIStringKey::CompositeFunctionTooLong)); break;
        case CompositeBoundedTransport::ValidationError::HeatmapLabelsTooLong:
            failureReason = Workflow::FormalApplyFailureReason::HeatmapLabelsLimitExceeded;
            status = std::wstring(GetString(UIStringKey::CompositeHeatmapLabelsTooLong)); break;
        case CompositeBoundedTransport::ValidationError::BackgroundPathTooLong:
            failureReason = Workflow::FormalApplyFailureReason::BackgroundPathLimitExceeded;
            status = std::wstring(GetString(UIStringKey::CompositeBackgroundPathTooLong)); break;
        case CompositeBoundedTransport::ValidationError::ExcessiveValueCount:
            failureReason = Workflow::FormalApplyFailureReason::TooManyValues;
            status = std::wstring(GetString(UIStringKey::CompositeTooManyValues)); break;
        case CompositeBoundedTransport::ValidationError::ExcessiveElementCount:
            failureReason = Workflow::FormalApplyFailureReason::TooManyElements;
            status = L"Composite Formal transport supports at most 4 elements"; break;
        case CompositeBoundedTransport::ValidationError::InvalidVisualKind:
            failureReason = Workflow::FormalApplyFailureReason::UnsupportedVisual;
            status = L"Composite contains an unsupported visual"; break;
        case CompositeBoundedTransport::ValidationError::MissingDescriptor:
            failureReason = Workflow::FormalApplyFailureReason::CompositeResolutionFailed;
            status = L"Composite element " + std::to_wstring(failingElement + 1) +
                L" could not be resolved"; break;
        default:
            failureReason = composite
                ? Workflow::FormalApplyFailureReason::CompositeStateBuildFailed
                : Workflow::FormalApplyFailureReason::CompositeResolutionFailed;
            status = composite && composite->elements.size() >
                CompositeBoundedTransport::kMaximumElements
                ? L"Composite Formal transport supports at most 4 elements"
                : L"Workflow Composite is invalid"; break;
        }
        return false;
    }
    const auto error = CompositeBoundedTransport::Encode(sessionSnapshot,
        NextCompositeTransportGeneration(), result);
    if (error != CompositeBoundedTransport::ValidationError::None)
    {
        failureReason = error == CompositeBoundedTransport::ValidationError::ExcessiveElementCount
            ? Workflow::FormalApplyFailureReason::TooManyElements
            : Workflow::FormalApplyFailureReason::DescriptorEncodeFailed;
        status = error == CompositeBoundedTransport::ValidationError::ExcessiveElementCount
            ? L"Composite Formal transport supports at most 4 elements"
            : L"Workflow Composite transport is invalid";
        return false;
    }
    return true;
}

bool ProjectWorkflowFormalState(std::wstring& status,
    Workflow::FormalApplyFailureReason& failureReason)
{
    failureReason = Workflow::FormalApplyFailureReason::None;
    std::optional<Workflow::FormalOutputResolution> formalAuthority;
    // This is called only by the explicit Output Inspector apply command. It
    // resolves and evaluates the Output dependency closure before committing
    // the resulting projection to Host-backed Formal state.
    if (g_workflowRuntime)
    {
        const auto synchronization = Workflow::SynchronizeFormalOutput(
            *g_workflowRuntime);
        formalAuthority = synchronization.authority;
        if (!synchronization.authority.IsResolved())
        {
            failureReason = synchronization.authority.status ==
                Workflow::FormalOutputStatus::MissingOutputNode
                ? Workflow::FormalApplyFailureReason::OutputMissing
                : Workflow::FormalApplyFailureReason::OutputSourceMissing;
            status = L"Workflow Formal Output is unresolved";
            return false;
        }
        if (!synchronization.execution.IsSuccess())
        {
            failureReason = Workflow::FormalApplyFailureReason::DependencyEvaluationFailed;
            status = L"Workflow Formal dependency evaluation failed";
            return false;
        }
    }
#if BASIC_S_COMPOSITE_TRANSPORT_STAGE < 0
    if (g_workflowBinding.FormalComposite())
    {
        failureReason = Workflow::FormalApplyFailureReason::CompositeResolutionFailed;
        status = L"Composite Host transport registration is disabled";
        return false;
    }
#else
    if (g_workflowBinding.FormalComposite())
    {
        const auto* composite = g_workflowBinding.FormalComposite();
        const Workflow::CompositeElementState* generatedElement = nullptr;
        std::size_t visibleCount = 0;
        for (const auto& element : composite->elements)
        {
            if (!element.visible) continue;
            ++visibleCount;
            if (FindGeneratedTransitionProducer(element.sourceVisualNodeId))
            {
                if (generatedElement)
                {
                    failureReason = Workflow::FormalApplyFailureReason::UnsupportedVisual;
                    status = L"Composite supports one generated Formal element.";
                    return false;
                }
                generatedElement = &element;
            }
        }
        if (generatedElement)
        {
            if (visibleCount != 1 || !std::isfinite(generatedElement->x) ||
                !std::isfinite(generatedElement->y) ||
                !std::isfinite(generatedElement->width) ||
                !std::isfinite(generatedElement->height) ||
                generatedElement->x < 0.0 || generatedElement->y < 0.0 ||
                generatedElement->width <= 0.0 || generatedElement->height <= 0.0 ||
                generatedElement->x + generatedElement->width > composite->canvasWidth ||
                generatedElement->y + generatedElement->height > composite->canvasHeight)
            {
                failureReason = Workflow::FormalApplyFailureReason::UnsupportedVisual;
                status = L"Generated Composite Formal placement is invalid.";
                return false;
            }
            Workflow::GeneratedVisualFormalTransport::TransportSet generated;
            EditorState representative;
            const auto generatedStatus = BuildGeneratedVisualFormalTransport(
                generatedElement->sourceVisualNodeId, generated,
                representative, status);
            if (generatedStatus != GeneratedTransportBuildStatus::Ready)
            {
                failureReason = Workflow::FormalApplyFailureReason::UnsupportedVisual;
                return false;
            }
            generated.header.logicalWidth = composite->canvasWidth;
            generated.header.logicalHeight = composite->canvasHeight;
            generated.header.viewportX = static_cast<float>(generatedElement->x);
            generated.header.viewportY = static_cast<float>(generatedElement->y);
            generated.header.viewportWidth = static_cast<float>(generatedElement->width);
            generated.header.viewportHeight = static_cast<float>(generatedElement->height);
            representative.width = composite->canvasWidth;
            representative.height = composite->canvasHeight;
            g_pendingGeneratedVisualTransport = generated;
            SetPendingMathematicalAnimationUnavailable();
            g_pendingCompositeTransport = CompositeBoundedTransport::MakeUnavailable(
                NextCompositeTransportGeneration());
            const bool written = WriteEditorState(representative, status,
                false, &failureReason);
            g_pendingGeneratedVisualTransport.reset();
            ResetPendingMathematicalAnimationTransport();
            g_pendingCompositeTransport.reset();
            if (!written) return false;
            g_lastWorkflowFormalProjection = std::move(representative);
            status = L"Generated Composite Formal output updated";
            return true;
        }
        g_pendingGeneratedVisualTransport =
            Workflow::GeneratedVisualFormalTransport::MakeUnavailable(
                NextGeneratedVisualTransportGeneration());
        SetPendingMathematicalAnimationUnavailable();
        CompositeBoundedTransport::TransportSet transport;
        if (!BuildBoundedCompositeTransport(transport, status, failureReason))
        {
            g_pendingGeneratedVisualTransport.reset();
            ResetPendingMathematicalAnimationTransport();
            return false;
        }
        g_pendingCompositeTransport = transport;
        EditorState transportState = g_lastWorkflowFormalProjection.value_or(
            EditorState{});
        transportState.width = transport.header.canvasWidth;
        transportState.height = transport.header.canvasHeight;
        const bool written = WriteEditorState(transportState, status, false,
            &failureReason);
        g_pendingCompositeTransport.reset();
        g_pendingGeneratedVisualTransport.reset();
        ResetPendingMathematicalAnimationTransport();
        if (!written) return false;
        g_lastWorkflowFormalProjection = std::move(transportState);
        status = L"Composite Formal output updated";
        return true;
    }
    g_pendingCompositeTransport = CompositeBoundedTransport::MakeUnavailable(
        NextCompositeTransportGeneration());
#endif
    if (formalAuthority && formalAuthority->producerNodeId)
    {
        Mathematics::FormalTransport::TransportSet mathematicalTransport;
        Mathematics::FormalTransport::SequenceTransportSet sequenceTransport;
        Mathematics::CalculationFormalTransport::TransportSet
            calculationTransport;
        EditorState mathematicalRepresentative;
        const auto mathematicalStatus =
            BuildMathematicalAnimationFormalTransport(
                *formalAuthority->producerNodeId, mathematicalTransport,
                sequenceTransport, calculationTransport,
                mathematicalRepresentative, status);
        if (mathematicalStatus == GeneratedTransportBuildStatus::Ready)
        {
            g_pendingMathematicalAnimationTransport = mathematicalTransport;
            g_pendingMatrixSequenceTransport = sequenceTransport;
            g_pendingMatrixCalculationTransport = calculationTransport;
            g_pendingGeneratedVisualTransport =
                Workflow::GeneratedVisualFormalTransport::MakeUnavailable(
                    NextGeneratedVisualTransportGeneration());
            const bool written = WriteEditorState(mathematicalRepresentative,
                status, false, &failureReason);
            ResetPendingMathematicalAnimationTransport();
            g_pendingGeneratedVisualTransport.reset();
#if BASIC_S_COMPOSITE_TRANSPORT_STAGE >= 0
            g_pendingCompositeTransport.reset();
#endif
            if (!written) return false;
            g_lastWorkflowFormalProjection =
                std::move(mathematicalRepresentative);
            status = L"Mathematical animation Formal output updated";
            return true;
        }
        if (mathematicalStatus == GeneratedTransportBuildStatus::Invalid)
        {
            failureReason =
                Workflow::FormalApplyFailureReason::UnsupportedVisual;
            // A broken mathematical authority must not leave an older valid
            // mathematical descriptor active. Commit the unavailable marker
            // through the same Host transaction, then report the requested
            // projection failure to the caller.
            const std::wstring mathematicalFailure = status;
            SetPendingMathematicalAnimationUnavailable();
            g_pendingGeneratedVisualTransport =
                Workflow::GeneratedVisualFormalTransport::MakeUnavailable(
                    NextGeneratedVisualTransportGeneration());
            EditorState failClosedState =
                g_lastWorkflowFormalProjection.value_or(EditorState{});
            std::wstring clearStatus;
            Workflow::FormalApplyFailureReason clearFailure =
                Workflow::FormalApplyFailureReason::None;
            const bool cleared = WriteEditorState(failClosedState,
                clearStatus, false, &clearFailure);
            ResetPendingMathematicalAnimationTransport();
            g_pendingGeneratedVisualTransport.reset();
#if BASIC_S_COMPOSITE_TRANSPORT_STAGE >= 0
            g_pendingCompositeTransport.reset();
#endif
            status = cleared ? mathematicalFailure :
                mathematicalFailure + L"; stale Formal state could not be cleared";
            return false;
        }
        Workflow::GeneratedVisualFormalTransport::TransportSet transport;
        EditorState representative;
        const auto generatedStatus = BuildGeneratedVisualFormalTransport(
            *formalAuthority->producerNodeId, transport, representative,
            status);
        if (generatedStatus == GeneratedTransportBuildStatus::Ready)
        {
            g_pendingGeneratedVisualTransport = transport;
            SetPendingMathematicalAnimationUnavailable();
            const bool written = WriteEditorState(representative, status,
                false, &failureReason);
            g_pendingGeneratedVisualTransport.reset();
            ResetPendingMathematicalAnimationTransport();
#if BASIC_S_COMPOSITE_TRANSPORT_STAGE >= 0
            g_pendingCompositeTransport.reset();
#endif
            if (!written) return false;
            g_lastWorkflowFormalProjection = std::move(representative);
            status = L"Generated Workflow Formal output updated";
            return true;
        }
        if (generatedStatus == GeneratedTransportBuildStatus::Invalid)
        {
            failureReason = Workflow::FormalApplyFailureReason::UnsupportedVisual;
#if BASIC_S_COMPOSITE_TRANSPORT_STAGE >= 0
            g_pendingCompositeTransport.reset();
#endif
            return false;
        }
    }
    g_pendingGeneratedVisualTransport =
        Workflow::GeneratedVisualFormalTransport::MakeUnavailable(
            NextGeneratedVisualTransportGeneration());
    SetPendingMathematicalAnimationUnavailable();
    EditorState projected;
    const auto generatedProjection = formalAuthority &&
        formalAuthority->producerNodeId
        ? BuildWorkflowResolvedVisualProjection(
            *formalAuthority->producerNodeId)
        : std::nullopt;
    if (generatedProjection && generatedProjection->transitionFrame)
    {
        // Host Formal state can serialize EditorState, but it has no bounded
        // transport for an immutable cross-visual geometry frame. Never drop
        // the frame and silently choose one endpoint as the Formal output.
        failureReason = Workflow::FormalApplyFailureReason::UnsupportedVisual;
        status = L"Cross-visual temporal geometry is not available for Formal output.";
        return false;
    }
    if (generatedProjection)
        projected = generatedProjection->state;
    else if (!BuildWorkflowFormalProjection(projected))
    {
        failureReason = Workflow::FormalApplyFailureReason::CompositeResolutionFailed;
        status = L"Workflow Formal Visual is unavailable";
        return false;
    }
    if (!WriteEditorState(projected, status, false, &failureReason))
    {
#if BASIC_S_COMPOSITE_TRANSPORT_STAGE >= 0
        g_pendingCompositeTransport.reset();
#endif
        g_pendingGeneratedVisualTransport.reset();
        ResetPendingMathematicalAnimationTransport();
        return false;
    }
#if BASIC_S_COMPOSITE_TRANSPORT_STAGE >= 0
    g_pendingCompositeTransport.reset();
#endif
    g_pendingGeneratedVisualTransport.reset();
    ResetPendingMathematicalAnimationTransport();
    g_lastWorkflowFormalProjection = std::move(projected);
    return true;
}

bool ClearWorkflowFormalOutput(std::wstring& status)
{
    EditorState empty = g_lastWorkflowFormalProjection.value_or(EditorState{});
    empty.data.clear();
#if BASIC_S_COMPOSITE_TRANSPORT_STAGE >= 0
    CompositeTransport::Snapshot emptyComposite;
    CompositeBoundedTransport::TransportSet emptyTransport;
    const auto emptyError = CompositeBoundedTransport::Encode(emptyComposite,
        NextCompositeTransportGeneration(), emptyTransport);
    g_pendingCompositeTransport = emptyError ==
        CompositeBoundedTransport::ValidationError::None
        ? std::optional<CompositeBoundedTransport::TransportSet>(emptyTransport)
        : std::nullopt;
#endif
    g_pendingGeneratedVisualTransport =
        Workflow::GeneratedVisualFormalTransport::MakeUnavailable(
            NextGeneratedVisualTransportGeneration());
    SetPendingMathematicalAnimationUnavailable();
    const bool written = WriteEditorState(empty, status);
#if BASIC_S_COMPOSITE_TRANSPORT_STAGE >= 0
    g_pendingCompositeTransport.reset();
#endif
    g_pendingGeneratedVisualTransport.reset();
    ResetPendingMathematicalAnimationTransport();
    if (!written) return false;
    g_lastWorkflowFormalProjection.reset();
    return true;
}

bool LoadWorkflowEditorState(EditorState& state)
{
    if (HasWorkflowDataBinding())
    {
        const auto* resource = g_workflowBinding.ActiveData();
        if (!resource) return false;
        if (!resource->editorSnapshot.has_value())
        {
            (void)SeedWorkflowDataFromLegacy(*resource);
            resource = g_workflowBinding.ActiveData();
            if (!resource) return false;
        }
        std::wstring ignored;
        return g_workflowEditorAdapter.Load(state, ignored);
    }
    if (HasWorkflowVisualBinding())
    {
        const auto* visual = g_workflowBinding.ActiveVisual();
        if (!visual) return false;
        if (!visual->editorSnapshot.has_value())
        {
            if (IsFunctionVisualNode(visual->nodeId))
                (void)InitializeFunctionWorkflowState(*visual);
            else (void)SeedWorkflowVisualFromLegacy(*visual);
            visual = g_workflowBinding.ActiveVisual();
            if (!visual) return false;
            if (visual->dataBinding)
            {
                if (const auto* resource = g_workflowBinding.Store()->FindData(
                    visual->dataBinding->resourceId))
                    (void)SeedWorkflowDataFromLegacy(*resource);
            }
        }
        std::wstring ignored;
        return g_workflowEditorAdapter.Load(state, ignored);
    }
    return false;
}

bool CommitWorkflowEditorState(const EditorState& state)
{
    std::wstring ignored;
    return g_workflowEditorAdapter.Apply(state, ignored);
}

EditorState BuildWorkflowPreviewState()
{
    EditorState preview = g_editingState;
    if (!HasWorkflowContextMode()) return preview;
    // Editor Preview follows the active editor context. Formal projection is
    // independently resolved from the graph's Output node.
    const auto* visual = g_workflowBinding.ActiveVisual();
    if (!visual) return preview;
    if (const auto* matrix = g_workflowBinding.PreviewMatrix())
    {
        ProjectWorkflowMatrix(preview, *matrix);
        return preview;
    }
    if (!visual || !visual->dataBinding)
    {
        if (!visual || !IsFunctionVisualNode(visual->nodeId))
            preview.data.clear();
        return preview;
    }
    const auto* resource = g_workflowBinding.PreviewData();
    if (!resource)
    {
        preview.data.clear();
        return preview;
    }
    ProjectWorkflowData(preview, *resource);
    return preview;
}

// Temporary PR #23 closure trace.  It is deliberately limited to Apply and
// statistical color picker events; no paint/timer path writes this file.
void TraceStatisticalColorState(const wchar_t* stage, const EditorState& state)
{
    wchar_t line[320]{};
    swprintf_s(line,
        L"PR23_APPLY_STATE seq=%llu stage=%ls mean=#%06X above=#%06X below=#%06X dirty=%d",
        static_cast<unsigned long long>(g_activeApplySequence), stage,
        state.meanLineColor & 0x00FFFFFF, state.aboveMeanColor & 0x00FFFFFF,
        state.belowMeanColor & 0x00FFFFFF, g_editorDirty ? 1 : 0);
    WritePr23RuntimeAudit(line);
}

void TraceApplyResult(const wchar_t* stage, const std::wstring& status)
{
    wchar_t line[384]{};
    swprintf_s(line, L"PR23_APPLY_RESULT seq=%llu stage=%ls status=%ls",
        static_cast<unsigned long long>(g_activeApplySequence), stage, status.c_str());
    WritePr23RuntimeAudit(line);
}

// Editor Preview is internal by default and never silently adopts the Host
// clock. The hosted Animation page explicitly maps Host Progress into the
// same manual normalized position when AviUtl2 is selected as its source.
double GetCurrentPreviewTime(const EditorState&)
{
    return g_previewTimeSource == PreviewTimeSource::LocalPlayback
        ? g_previewPlaybackTime : g_manualPreviewPosition / 100.0;
}
struct DataRowControls { HWND xLabel{}; HWND xEdit{}; HWND indexLabel{}; HWND valueEdit{}; HWND colorSwatch{}; HWND colorButton{}; HWND opacityEdit{}; HWND removeButton{}; };
std::vector<DataRowControls> g_dataRows;

bool TryResolveDataRowNotification(HWND sender, int controlId,
    size_t& index, int& kind) noexcept
{
    const int offset = controlId - kDataRowControlBaseId;
    if (offset < 0 || offset >= static_cast<int>(100 * kDataRowControlStride))
        return false;
    index = static_cast<size_t>(offset / kDataRowControlStride);
    kind = offset % kDataRowControlStride;
    if (index >= g_dataRows.size()) return false;
    const DataRowControls& row = g_dataRows[index];
    const HWND expected = kind == 0 ? row.valueEdit : kind == 1
        ? row.colorButton : kind == 2 ? row.opacityEdit : row.removeButton;
    return sender != nullptr && sender == expected;
}

bool TryResolveXDataRowNotification(HWND sender, int controlId,
    size_t& index) noexcept
{
    const int offset = controlId - kDataXRowControlBaseId;
    if (offset < 0 || offset >= static_cast<int>(XData::kCapacity))
        return false;
    index = static_cast<size_t>(offset);
    return index < g_dataRows.size() && sender != nullptr &&
        sender == g_dataRows[index].xEdit;
}

bool IsEditorColorSwatch(HWND control, UINT controlId) noexcept
{
    switch (controlId)
    {
    case kUnifiedSwatchId:
    case kGradientStartSwatchId:
    case kGradientEndSwatchId:
    case kBoxFillColorButtonId:
    case kBoxBorderColorButtonId:
    case kBoxMedianColorButtonId:
    case kBoxWhiskerColorButtonId:
    case kMeanLineColorButtonId:
    case kAboveMeanColorButtonId:
    case kBelowMeanColorButtonId:
    case kSdBandColorButtonId:
    case kSdBoundaryColorButtonId:
    case kRegressionColorButtonId:
    case kResidualLineColorButtonId:
    case kRegressionResidualBandColorButtonId:
    case kOutlierColorButtonId:
    case kAxisColorButtonId:
    case kAxisLabelColorButtonId:
    case kAxisTitleColorButtonId:
    case kPositiveBarColorButtonId:
    case kNegativeBarColorButtonId:
    case kCurveColorButtonId:
    case kFunctionColorButtonId:
    case kAsymptoteColorButtonId:
    case kHeatmapLowColorButtonId:
    case kHeatmapHighColorButtonId:
    case kHeatmapValueLabelColorButtonId:
    case kDistributionCurveColorButtonId:
    case kDistributionBaselineColorButtonId:
    case kDistributionMeanColorButtonId:
    case kDistributionSigmaColorButtonId:
    case kDistributionFillColorButtonId:
        return true;
    default:
        break;
    }
    for (const DataRowControls& row : g_dataRows)
        if (control != nullptr && control == row.colorSwatch) return true;
    return false;
}

void DestroyDataRows()
{
    for (const DataRowControls& row : g_dataRows)
        for (HWND control : { row.xLabel, row.xEdit, row.indexLabel, row.valueEdit, row.colorSwatch, row.colorButton, row.opacityEdit, row.removeButton })
            if (control) { UnregisterUIControl(control); DestroyWindow(control); }
    g_dataRows.clear();
}

void RebuildDataRows(HWND window)
{
    g_updatingControls = true; DestroyDataRows();
    if (g_currentPage == EditorPage::Data)
    {
        const HINSTANCE instance = GetModuleHandleW(nullptr);
        const HWND parent = GetUIControl(kDataPageId);
        for (size_t index = 0; index < g_editingState.data.size(); ++index)
        {
            DataRowControls row;
            const std::wstring number = std::to_wstring(index + 1);
            if (g_editingState.xData.mode == XData::Mode::Explicit)
            {
                const std::wstring xLabel = L"X" + number;
                row.xLabel = CreateWindowExW(0, L"STATIC", xLabel.c_str(), WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, parent, nullptr, instance, nullptr);
                row.xEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", std::to_wstring(g_editingState.xData.values[index]).c_str(), WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 0, 0, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDataXRowControlBaseId + static_cast<int>(index))), instance, nullptr);
                RegisterUIControl(row.xEdit);
                SetWindowSubclass(row.xEdit, ThemedInputSubclassProc, 2, 0);
                ApplyThemedInput(row.xEdit);
            }
            const std::wstring yLabel = L"Y" + number;
            row.indexLabel = CreateWindowExW(0, L"STATIC", yLabel.c_str(), WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, parent, nullptr, instance, nullptr);
            row.valueEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", std::to_wstring(g_editingState.data[index].value).c_str(), WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 0, 0, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDataRowControlBaseId + static_cast<int>(index) * kDataRowControlStride)), instance, nullptr);
            row.colorSwatch = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, parent, nullptr, instance, nullptr);
            SetWindowLongPtrW(row.colorSwatch, GWLP_USERDATA, static_cast<LONG_PTR>(g_editingState.data[index].color));
            row.colorButton = CreateWindowExW(0, L"BUTTON", GetString(UIStringKey::Color).data(), WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDataRowControlBaseId + static_cast<int>(index) * kDataRowControlStride + 1)), instance, nullptr);
            row.opacityEdit = CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",std::to_wstring(g_editingState.data[index].opacity).c_str(),WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,0,0,0,0,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDataRowControlBaseId + static_cast<int>(index) * kDataRowControlStride + 2)),instance,nullptr);
            row.removeButton = CreateWindowExW(0, L"BUTTON", GetString(UIStringKey::Remove).data(), WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDataRowControlBaseId + static_cast<int>(index) * kDataRowControlStride + 3)), instance, nullptr);
            RegisterUIControl(row.valueEdit);
            RegisterUIControl(row.colorButton);
            RegisterUIControl(row.opacityEdit);
            RegisterUIControl(row.removeButton);
            SetWindowSubclass(row.colorButton, ThemedButtonSubclassProc, 1, 0);
            SetWindowSubclass(row.removeButton, ThemedButtonSubclassProc, 1, 0);
            SetWindowSubclass(row.valueEdit, ThemedInputSubclassProc, 2, 0);
            SetWindowSubclass(row.opacityEdit, ThemedInputSubclassProc, 2, 0);
            ApplyThemedInput(row.valueEdit);
            ApplyThemedInput(row.opacityEdit);
            g_dataRows.push_back(row);
        }
    }
    g_updatingControls = false;
}

#ifndef NDEBUG
const wchar_t* InspectorControlSymbolicName(int id) noexcept
{
    switch (id)
    {
    case kCurveEnabledId: return L"CurveEnabled";
    case kCurveModelLabelId: return L"CurveModelLabel";
    case kCurveModelComboId: return L"CurveModelCombo";
    case kPolynomialDegreeLabelId: return L"PolynomialDegreeLabel";
    case kPolynomialDegreeComboId: return L"PolynomialDegreeCombo";
    case kMovingAverageWindowLabelId: return L"MovingAverageWindowLabel";
    case kMovingAverageWindowEditId: return L"MovingAverageWindowEdit";
    case kCurveSectionLabelId: return L"CurveSectionLabel";
    case kCurveColorLabelId: return L"CurveColorLabel";
    case kCurveColorButtonId: return L"CurveColorButton";
    case kCurveWidthLabelId: return L"CurveWidthLabel";
    case kCurveWidthEditId: return L"CurveWidthEdit";
    case kCurveOpacityLabelId: return L"CurveOpacityLabel";
    case kCurveOpacityEditId: return L"CurveOpacityEdit";
    case kShowCurveEquationId: return L"ShowCurveEquation";
    case kShowCurveRSquaredId: return L"ShowCurveRSquared";
    case kShowAdjustedCurveRSquaredId: return L"ShowAdjustedCurveRSquared";
    case kCurveInfoPositionLabelId: return L"CurveInfoPositionLabel";
    case kCurveInfoPositionComboId: return L"CurveInfoPositionCombo";
    case kCurveInfoSizeLabelId: return L"CurveInfoSizeLabel";
    case kCurveInfoSizeEditId: return L"CurveInfoSizeEdit";
    default:
        if (InspectorControlIds::IsDataRowControlId(id)) return L"DynamicDataRow";
        if (InspectorControlIds::IsExplicitXRowControlId(id)) return L"ExplicitXRow";
        return L"FixedOrUnknownInspectorControl";
    }
}

void DescribeDiagnosticWindow(HWND control, wchar_t* output, size_t outputCount)
{
    if (control == nullptr)
    {
        swprintf_s(output, outputCount, L"hwnd=null");
        return;
    }
    wchar_t className[64]{}, text[96]{}, parentClass[64]{};
    GetClassNameW(control, className, static_cast<int>(std::size(className)));
    GetWindowTextW(control, text, static_cast<int>(std::size(text)));
    const HWND parent = GetParent(control);
    if (parent) GetClassNameW(parent, parentClass, static_cast<int>(std::size(parentClass)));
    swprintf_s(output, outputCount,
        L"hwnd=%p isWindow=%d currentId=%d class=%ls text=\"%ls\" parent=%p parentId=%d parentClass=%ls",
        control, IsWindow(control) ? 1 : 0, GetDlgCtrlID(control), className, text,
        parent, parent ? GetDlgCtrlID(parent) : 0, parentClass);
}

void WriteInspectorDuplicateDiagnostic(int id, HWND existingControl, HWND newControl)
{
    wchar_t existing[512]{}, incoming[512]{};
    DescribeDiagnosticWindow(existingControl, existing, std::size(existing));
    DescribeDiagnosticWindow(newControl, incoming, std::size(incoming));
    wchar_t message[1536]{};
    swprintf_s(message,
        L"[INSPECTOR_DUPLICATE_ID] key=%d symbolic=%ls currentPage=%d chartType=%d\r\n"
        L"existing: %ls\r\nnew: %ls\r\n",
        id, InspectorControlSymbolicName(id), static_cast<int>(g_currentPage),
        g_editingState.chartType, existing, incoming);
    OutputDebugStringW(message);

    wchar_t tempPath[MAX_PATH]{}, logPath[MAX_PATH]{};
    const DWORD length = GetTempPathW(static_cast<DWORD>(std::size(tempPath)), tempPath);
    if (length == 0 || length >= std::size(tempPath)) return;
    if (wcscpy_s(logPath, tempPath) != 0 ||
        wcscat_s(logPath, L"Basic_S_UI_bridge_debug.log") != 0) return;
    const HANDLE file = CreateFileW(logPath, FILE_APPEND_DATA,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    const int byteCount = WideCharToMultiByte(CP_UTF8, 0, message, -1,
        nullptr, 0, nullptr, nullptr);
    if (byteCount > 1)
    {
        std::string utf8(static_cast<size_t>(byteCount), '\0');
        WideCharToMultiByte(CP_UTF8, 0, message, -1, utf8.data(), byteCount,
            nullptr, nullptr);
        DWORD written = 0;
        WriteFile(file, utf8.data(), static_cast<DWORD>(byteCount - 1), &written, nullptr);
        FlushFileBuffers(file);
    }
    CloseHandle(file);
}
#endif

void RegisterUIControl(HWND control)
{
    if (control == nullptr) return;
    const int id = GetDlgCtrlID(control);
    if (id != 0)
    {
        const auto existing = g_uiControls.find(id);
        const bool hasEntry = existing != g_uiControls.end();
        const HWND existingControl = hasEntry ? existing->second : nullptr;
        const bool existingIsWindow = hasEntry && IsWindow(existingControl);
        const int existingCurrentId = existingIsWindow ? GetDlgCtrlID(existingControl) : 0;
        const auto decision = InspectorControlRegistry::ClassifyRegistration(
            hasEntry, existingIsWindow, id, existingCurrentId,
            reinterpret_cast<std::uintptr_t>(existingControl),
            reinterpret_cast<std::uintptr_t>(control));
        if (decision == InspectorControlRegistry::RegistrationDecision::KeepSameHandle)
            return;
        if (decision == InspectorControlRegistry::RegistrationDecision::ReplaceDeadOrStale)
        {
            g_uiControls.erase(existing);
        }
        else if (decision == InspectorControlRegistry::RegistrationDecision::DuplicateLiveId)
        {
#ifndef NDEBUG
            WriteInspectorDuplicateDiagnostic(id, existingControl, control);
            assert(false && "Duplicate live Inspector control ID");
#endif
            return;
        }
        g_uiControls[id] = control;
    }
}

void UnregisterUIControl(HWND control)
{
    if (control == nullptr) return;
    for (auto it = g_uiControls.begin(); it != g_uiControls.end(); )
        it = InspectorControlRegistry::ShouldEraseForDestroyedHandle(
            reinterpret_cast<std::uintptr_t>(it->second),
            reinterpret_cast<std::uintptr_t>(control))
            ? g_uiControls.erase(it) : std::next(it);
}

bool IsOwnedImplicitInspectorClass(HWND control) noexcept
{
    wchar_t className[64]{};
    if (GetClassNameW(control, className, static_cast<int>(std::size(className))) == 0)
        return false;
    return _wcsicmp(className, L"STATIC") == 0 ||
        _wcsicmp(className, L"BUTTON") == 0 ||
        _wcsicmp(className, L"EDIT") == 0 ||
        _wcsicmp(className, L"COMBOBOX") == 0 ||
        _wcsicmp(className, L"DataVisualizationCurveEditor") == 0 ||
        _wcsicmp(className, L"DataVisualizationPageContainer") == 0;
}

bool ShouldRegisterImplicitInspectorControl(HWND root, HWND control) noexcept
{
    if (root == nullptr || control == nullptr || !IsWindow(control)) return false;
    wchar_t className[64]{}, parentClass[64]{};
    GetClassNameW(control, className, static_cast<int>(std::size(className)));
    const HWND parent = GetParent(control);
    if (parent) GetClassNameW(parent, parentClass,
        static_cast<int>(std::size(parentClass)));
    return InspectorControlRegistry::ShouldRegisterImplicitInspectorControl(
        parent == root,
        (GetWindowLongPtrW(control, GWL_STYLE) & WS_CHILD) != 0,
        IsOwnedImplicitInspectorClass(control),
        _wcsicmp(className, L"ComboLBox") == 0,
        _wcsicmp(parentClass, L"#32769") == 0);
}

HWND GetUIControl(int id)
{
    const auto found = g_uiControls.find(id);
    if (found != g_uiControls.end())
    {
        if (IsWindow(found->second) && GetDlgCtrlID(found->second) == id)
            return found->second;
        g_uiControls.erase(found);
    }
    const HWND control = g_rootWindow ? ::GetDlgItem(g_rootWindow, id) : nullptr;
    if (control) g_uiControls[id] = control;
    return control;
}

bool IsControlPresentationVisible(HWND control)
{
    // IsWindowVisible also inspects every ancestor.  During an atomic page
    // switch the target PageContainer is intentionally hidden while its
    // children are shown/hidden and laid out, so only the child's own
    // WS_VISIBLE bit represents contextual presentation state.
    return control != nullptr &&
        (GetWindowLongPtrW(control, GWL_STYLE) & WS_VISIBLE) != 0;
}

bool IsExpectedCommandSender(int controlId, HWND sender)
{
    if (sender == nullptr) return true;
    const HWND expected = GetUIControl(controlId);
    if (expected == nullptr || expected == sender) return true;
#ifndef NDEBUG
    wchar_t message[192]{};
    swprintf_s(message, L"[UI_LAYOUT_CONTRACT] command sender mismatch id=%d expected=%p actual=%p\n",
        controlId, expected, sender);
    OutputDebugStringW(message);
#endif
    return false;
}

UIStringKey ValueModeDescriptionKey(DataTransform::ValueMode mode)
{
    switch (mode)
    {
    case DataTransform::ValueMode::Difference:
        return UIStringKey::DifferenceDescription;
    case DataTransform::ValueMode::ChangeRate:
        return UIStringKey::ChangeRateDescription;
    case DataTransform::ValueMode::DifferenceFromMean:
        return UIStringKey::DifferenceFromMeanDescription;
    default:
        return UIStringKey::RawValueDescription;
    }
}

void UpdateValueModeUI()
{
    SetWindowTextW(GetUIControl(kValueModeDescriptionId),
        GetString(ValueModeDescriptionKey(g_editingState.valueMode)).data());
    EnableWindow(GetUIControl(kValueModeComboId),
        DataTransform::SupportsValueTransform(g_editingState.chartType) ? TRUE : FALSE);
}

struct InspectorPoint { int x{}, y{}; };
InspectorPoint InspectorLocalToRoot(const RECT& inspector, InspectorPoint point) { return { inspector.left + point.x, inspector.top + point.y }; }
InspectorPoint RootToInspectorLocal(const RECT& inspector, InspectorPoint point) { return { point.x - inspector.left, point.y - inspector.top }; }

LRESULT CALLBACK PageContainerWndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    const HWND root = g_rootWindow;
    switch (message)
    {
    case WM_PAINT:
    {
        PAINTSTRUCT paint{};
        const HDC dc = BeginPaint(window, &paint);
        if (!IsRectEmpty(&paint.rcPaint))
        {
            const HBRUSH brush = CreateSolidBrush(g_theme.backgroundColor);
            FillRect(dc, &paint.rcPaint, brush);
            DeleteObject(brush);
        }
        EndPaint(window, &paint);
        return 0;
    }
    case WM_ERASEBKGND:
        // WM_PAINT owns the background and BeginPaint supplies the child-clipped
        // update region.  A separate default erase must not race page children.
        return 1;
    case WM_COMMAND: case WM_DRAWITEM: case WM_MEASUREITEM: case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT: case WM_CTLCOLORBTN: case WM_CTLCOLORLISTBOX: case WM_HSCROLL: case WM_VSCROLL:
        return root ? SendMessageW(root, message, wParam, lParam) : 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

#define GetDlgItem(window, id) GetUIControl(id)

void UpdatePreview(HWND window)
{
    RECT client{}; GetClientRect(window, &client);
    const int previewLeft = g_panelLayout.navigationWidth + kSplitterVisualWidth;
    const int previewRight = (std::max)(previewLeft, static_cast<int>(client.right) - g_panelLayout.inspectorWidth);
    const RECT preview{ previewLeft, 0, previewRight, client.bottom };
    InvalidateRect(window, &preview, FALSE);
}

void SetStatus(HWND window, const std::wstring& status);
void LayoutPanels(HWND window, int width, int height);
void UpdateInspector(HWND window);
void UpdateDataRows(HWND window);
bool EnsureCurveSelection(HWND window, SerializedAnimationCurve& curve, const wchar_t* event)
{
    (void)window; (void)event;
    if (!IsValidAnimationCurve(curve)) { curve = DefaultAnimationCurve(); g_selectedCurveNode = 0; return false; }
    if (g_selectedCurveNode < 0 || static_cast<uint32_t>(g_selectedCurveNode) >= curve.count) { g_selectedCurveNode = 0; return false; }
    return true;
}

std::wstring Utf8ToWide(LPCSTR value)
{
    if (value == nullptr)
    {
        return {};
    }

    const int length = MultiByteToWideChar(CP_UTF8, 0, value, -1, nullptr, 0);
    if (length <= 1)
    {
        return {};
    }

    std::wstring result(static_cast<size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value, -1, result.data(), length);
    result.pop_back();
    return result;
}

std::string WideToUtf8(std::wstring_view value)
{
    if (value.empty()) return {};
    const int length = WideCharToMultiByte(CP_UTF8, 0, value.data(),
        static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (length <= 0) return {};
    std::string result(static_cast<size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()),
        result.data(), length, nullptr, nullptr);
    return result;
}

bool StrictWideToUtf8(std::wstring_view value, std::string& result)
{
    result.clear();
    if (value.empty()) return true;
    if (value.size() > static_cast<std::size_t>((std::numeric_limits<int>::max)()))
        return false;
    const int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (length <= 0) return false;
    result.resize(static_cast<std::size_t>(length));
    return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), length, nullptr, nullptr) == length;
}

struct DataImportDialogSession
{
    std::wstring path;
    std::wstring fileName;
    DataImport::ParsedTable table;
    bool hasTable = false;
    DataImport::HeaderMode headerMode = DataImport::HeaderMode::NoHeader;
    std::optional<size_t> xColumn;
    size_t yColumn = 0;
    std::vector<std::string> columnNames;
    DataImport::ImportResult candidate;
    std::wstring initialError;
};

bool CommitImportedDataset(HWND window, const DataImport::ImportDataset& dataset,
    std::wstring& status);

DataImportDialogSession* GetImportSession(HWND window)
{
    return reinterpret_cast<DataImportDialogSession*>(GetWindowLongPtrW(window, GWLP_USERDATA));
}

void SetImportControlFont(HWND control)
{
    SendMessageW(control, WM_SETFONT,
        reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
}

HWND CreateImportControl(HWND parent, LPCWSTR className, LPCWSTR text,
    DWORD style, int id)
{
    const HWND control = CreateWindowExW(0, className, text,
        WS_CHILD | WS_VISIBLE | style, 0, 0, 0, 0, parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(parent, GWLP_HINSTANCE)), nullptr);
    if (control) SetImportControlFont(control);
    else
    {
        wchar_t diagnostic[192]{};
        swprintf_s(diagnostic,
            L"[DataVisualization] IMPORT_CONTROL_CREATE_FAILED id=%d error=%lu\n",
            id, GetLastError());
        OutputDebugStringW(diagnostic);
    }
    return control;
}

HWND GetImportControl(HWND importWindow, int id)
{
    // WindowClient's legacy GetDlgItem macro intentionally redirects root UI
    // lookups to the cross-container registry. Parentheses prevent that macro
    // from intercepting this real Win32 direct-child lookup.
    return (::GetDlgItem)(importWindow, id);
}

std::wstring ImportLocationPrefix(size_t row, size_t column,
    const std::vector<std::string>& names)
{
    std::wstring result;
    if (row != 0) result = std::wstring(GetString(UIStringKey::ErrorRow)) + L" " + std::to_wstring(row);
    if (column != 0)
    {
        if (!result.empty()) result += L", ";
        result += GetString(UIStringKey::ErrorColumn);
        result += L" ";
        if (column <= names.size()) result += Utf8ToWide(names[column - 1].c_str());
        else result += std::to_wstring(column);
    }
    if (!result.empty()) result += L": ";
    return result;
}

std::wstring FormatLocalizedParseError(const DataImport::ParseError& error)
{
    UIStringKey key = UIStringKey::InvalidImportData;
    if (error.code == DataImport::ParseErrorCode::UnsupportedEncoding ||
        error.code == DataImport::ParseErrorCode::InvalidUtf8)
        key = UIStringKey::UnsupportedEncodingUtf8;
    else if (error.code == DataImport::ParseErrorCode::UnterminatedQuotedField)
        key = UIStringKey::UnterminatedQuoteImport;
    else if (error.code == DataImport::ParseErrorCode::InputTooLarge)
        key = UIStringKey::FileTooLarge;
    else if (error.code == DataImport::ParseErrorCode::EmptyInput)
        key = UIStringKey::NoDataRowsImport;
    return ImportLocationPrefix(error.row, error.column, {}) + std::wstring(GetString(key));
}

std::wstring FormatLocalizedImportError(const DataImport::ImportError& error,
    const std::vector<std::string>& names)
{
    UIStringKey key = UIStringKey::InvalidImportData;
    switch (error.code)
    {
    case DataImport::ImportErrorCode::MissingSelectedColumn:
    case DataImport::ImportErrorCode::InvalidColumnIndex:
        key = UIStringKey::MissingColumnImport; break;
    case DataImport::ImportErrorCode::EmptyNumericField:
        key = UIStringKey::EmptyNumericImport; break;
    case DataImport::ImportErrorCode::InvalidNumber:
    case DataImport::ImportErrorCode::NonFiniteNumber:
        key = UIStringKey::InvalidNumberImport; break;
    case DataImport::ImportErrorCode::NoDataRows:
        key = UIStringKey::NoDataRowsImport; break;
    case DataImport::ImportErrorCode::TooManyRows:
        key = UIStringKey::Maximum100ImportRows; break;
    default: break;
    }
    std::wstring message = ImportLocationPrefix(error.row, error.column, names);
    message += GetString(key);
    if (!error.fieldText.empty())
        message += L" \"" + Utf8ToWide(error.fieldText.c_str()) + L"\"";
    return message;
}

void LayoutDataImportDialog(HWND window)
{
    RECT client{}; GetClientRect(window, &client);
    const int margin = ScaleByDpi(window, 16);
    const int gap = ScaleByDpi(window, 8);
    const int rowHeight = ScaleByDpi(window, 24);
    const int width = (std::max)(0, static_cast<int>(client.right) - 2 * margin);
    const int half = (width - gap) / 2;
    int y = margin;
    MoveWindow(GetImportControl(window, kImportInfoId), margin, y, width, ScaleByDpi(window, 38), TRUE);
    y += ScaleByDpi(window, 44);
    MoveWindow(GetImportControl(window, kImportHeaderLabelId), margin, y, width, ScaleByDpi(window, 18), TRUE);
    y += ScaleByDpi(window, 20);
    MoveWindow(GetImportControl(window, kImportHeaderComboId), margin, y, width, ScaleByDpi(window, 180), TRUE);
    y += ScaleByDpi(window, 34);
    MoveWindow(GetImportControl(window, kImportXLabelId), margin, y, half, ScaleByDpi(window, 18), TRUE);
    MoveWindow(GetImportControl(window, kImportYLabelId), margin + half + gap, y, half, ScaleByDpi(window, 18), TRUE);
    y += ScaleByDpi(window, 20);
    MoveWindow(GetImportControl(window, kImportXComboId), margin, y, half, ScaleByDpi(window, 220), TRUE);
    MoveWindow(GetImportControl(window, kImportYComboId), margin + half + gap, y, half, ScaleByDpi(window, 220), TRUE);
    y += ScaleByDpi(window, 36);
    MoveWindow(GetImportControl(window, kImportPreviewLabelId), margin, y, width, ScaleByDpi(window, 18), TRUE);
    y += ScaleByDpi(window, 22);
    const int buttonTop = client.bottom - margin - rowHeight;
    const int statusTop = buttonTop - ScaleByDpi(window, 44);
    const int rowsTop = statusTop - ScaleByDpi(window, 22);
    MoveWindow(GetImportControl(window, kImportPreviewEditId), margin, y, width,
        (std::max)(ScaleByDpi(window, 90), rowsTop - gap - y), TRUE);
    MoveWindow(GetImportControl(window, kImportRowsId), margin, rowsTop, width, ScaleByDpi(window, 18), TRUE);
    MoveWindow(GetImportControl(window, kImportStatusId), margin, statusTop, width, ScaleByDpi(window, 38), TRUE);
    const int buttonWidth = ScaleByDpi(window, 110);
    MoveWindow(GetImportControl(window, kImportCancelId), client.right - margin - buttonWidth,
        buttonTop, buttonWidth, rowHeight, TRUE);
    MoveWindow(GetImportControl(window, kImportAcceptId), client.right - margin - 2 * buttonWidth - gap,
        buttonTop, buttonWidth, rowHeight, TRUE);
}

void RebuildImportColumnCombos(HWND window)
{
    auto* session = GetImportSession(window);
    if (!session || !session->hasTable) return;
    session->columnNames = DataImport::BuildColumnDisplayNames(session->table,
        session->headerMode, WideToUtf8(GetString(UIStringKey::ColumnFallback)));
    const HWND xCombo = GetImportControl(window, kImportXComboId);
    const HWND yCombo = GetImportControl(window, kImportYComboId);
    SendMessageW(xCombo, CB_RESETCONTENT, 0, 0);
    SendMessageW(yCombo, CB_RESETCONTENT, 0, 0);
    SendMessageW(xCombo, CB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(GetString(UIStringKey::NoneOrdinal).data()));
    for (const std::string& name : session->columnNames)
    {
        const std::wstring wideName = Utf8ToWide(name.c_str());
        SendMessageW(xCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(wideName.c_str()));
        SendMessageW(yCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(wideName.c_str()));
    }
    SendMessageW(xCombo, CB_SETCURSEL,
        session->xColumn ? static_cast<WPARAM>(*session->xColumn + 1) : 0, 0);
    if (session->yColumn >= session->columnNames.size()) session->yColumn = 0;
    SendMessageW(yCombo, CB_SETCURSEL, static_cast<WPARAM>(session->yColumn), 0);
}

void ValidateDataImportDialog(HWND window)
{
    auto* session = GetImportSession(window);
    if (!session) return;
    const HWND accept = GetImportControl(window, kImportAcceptId);
    if (!session->hasTable)
    {
        SetWindowTextW(GetImportControl(window, kImportStatusId), session->initialError.c_str());
        SetWindowTextW(GetImportControl(window, kImportPreviewEditId), L"");
        SetWindowTextW(GetImportControl(window, kImportRowsId), L"");
        EnableWindow(accept, FALSE);
        return;
    }

    const LRESULT xSelection = SendMessageW(GetImportControl(window, kImportXComboId), CB_GETCURSEL, 0, 0);
    const LRESULT ySelection = SendMessageW(GetImportControl(window, kImportYComboId), CB_GETCURSEL, 0, 0);
    if (xSelection == CB_ERR || ySelection == CB_ERR)
    {
        SetWindowTextW(GetImportControl(window, kImportStatusId), GetString(UIStringKey::InvalidImportData).data());
        EnableWindow(accept, FALSE);
        return;
    }
    session->xColumn = xSelection == 0 ? std::nullopt : std::optional<size_t>(static_cast<size_t>(xSelection - 1));
    session->yColumn = static_cast<size_t>(ySelection);
    session->candidate = DataImport::BuildNumericImportDataset(session->table,
        { session->xColumn, session->yColumn, session->headerMode });
    if (!session->candidate.Succeeded())
    {
        const std::wstring error = FormatLocalizedImportError(session->candidate.error, session->columnNames);
        SetWindowTextW(GetImportControl(window, kImportStatusId), error.c_str());
        SetWindowTextW(GetImportControl(window, kImportPreviewEditId), L"");
        SetWindowTextW(GetImportControl(window, kImportRowsId), L"");
        EnableWindow(accept, FALSE);
        return;
    }
    const std::wstring preview = Utf8ToWide(DataImport::FormatImportPreview(session->candidate.dataset).c_str());
    SetWindowTextW(GetImportControl(window, kImportPreviewEditId), preview.c_str());
    const std::wstring rows = std::wstring(GetString(UIStringKey::RowsToImport)) + L": " +
        std::to_wstring(session->candidate.dataset.rows.size());
    SetWindowTextW(GetImportControl(window, kImportRowsId), rows.c_str());
    SetWindowTextW(GetImportControl(window, kImportStatusId), GetString(UIStringKey::ReadyForGateD).data());
    EnableWindow(accept, TRUE);
}

LRESULT CALLBACK DataImportWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
    {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        auto* session = reinterpret_cast<DataImportDialogSession*>(create->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(session));
        CreateImportControl(window, L"STATIC", L"", SS_LEFT, kImportInfoId);
        CreateImportControl(window, L"STATIC", GetString(UIStringKey::Header).data(), SS_LEFT, kImportHeaderLabelId);
        const HWND header = CreateImportControl(window, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, kImportHeaderComboId);
        SendMessageW(header, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(GetString(UIStringKey::FirstRowIsHeader).data()));
        SendMessageW(header, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(GetString(UIStringKey::NoHeader).data()));
        CreateImportControl(window, L"STATIC", GetString(UIStringKey::XColumn).data(), SS_LEFT, kImportXLabelId);
        CreateImportControl(window, L"STATIC", GetString(UIStringKey::YColumn).data(), SS_LEFT, kImportYLabelId);
        CreateImportControl(window, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, kImportXComboId);
        CreateImportControl(window, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, kImportYComboId);
        CreateImportControl(window, L"STATIC", GetString(UIStringKey::ImportPreview).data(), SS_LEFT, kImportPreviewLabelId);
        CreateImportControl(window, L"EDIT", L"", WS_TABSTOP | WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY, kImportPreviewEditId);
        CreateImportControl(window, L"STATIC", L"", SS_LEFT, kImportRowsId);
        CreateImportControl(window, L"STATIC", L"", SS_LEFT, kImportStatusId);
        CreateImportControl(window, L"BUTTON", GetString(UIStringKey::ImportAction).data(), WS_TABSTOP | BS_DEFPUSHBUTTON, kImportAcceptId);
        CreateImportControl(window, L"BUTTON", GetString(UIStringKey::Cancel).data(), WS_TABSTOP | BS_PUSHBUTTON, kImportCancelId);

        for (const int id : { kImportInfoId, kImportHeaderLabelId,
            kImportHeaderComboId, kImportXLabelId, kImportXComboId,
            kImportYLabelId, kImportYComboId, kImportPreviewLabelId,
            kImportPreviewEditId, kImportRowsId, kImportStatusId,
            kImportAcceptId, kImportCancelId })
        {
            const HWND control = GetImportControl(window, id);
            if (control == nullptr || GetParent(control) != window)
            {
                wchar_t diagnostic[192]{};
                swprintf_s(diagnostic,
                    L"[DataVisualization] IMPORT_CONTROL_INIT_FAILED id=%d hwnd=%p parent=%p expected=%p\n",
                    id, control, control ? GetParent(control) : nullptr, window);
                OutputDebugStringW(diagnostic);
                return -1;
            }
        }

        if (session && session->hasTable)
        {
            DataImport::ImportColumnSelection suggestion{};
            suggestion.yColumn = 0;
            session->headerMode = DataImport::LooksLikeHeader(session->table, suggestion)
                ? DataImport::HeaderMode::FirstRowHeader : DataImport::HeaderMode::NoHeader;
            SendMessageW(header, CB_SETCURSEL,
                session->headerMode == DataImport::HeaderMode::FirstRowHeader ? 0 : 1, 0);
            RebuildImportColumnCombos(window);
        }
        else
        {
            SendMessageW(header, CB_SETCURSEL, 1, 0);
            for (const int id : { kImportHeaderComboId, kImportXComboId, kImportYComboId })
                EnableWindow(GetImportControl(window, id), FALSE);
        }
        if (session)
        {
            std::wstring info = std::wstring(GetString(UIStringKey::FileLabel)) + L": " + session->fileName;
            if (session->hasTable)
            {
                info += L"  |  ";
                info += GetString(session->table.delimiter == '\t' ? UIStringKey::DetectedTsv : UIStringKey::DetectedCsv);
                info += L"  |  " + std::wstring(GetString(UIStringKey::ParsedRows)) + L": " + std::to_wstring(session->table.rows.size());
                info += L"  |  " + std::wstring(GetString(UIStringKey::ColumnCount)) + L": " + std::to_wstring(session->table.columnCount);
            }
            SetWindowTextW(GetImportControl(window, kImportInfoId), info.c_str());
        }
        LayoutDataImportDialog(window);
        ValidateDataImportDialog(window);
        return 0;
    }
    case WM_SIZE:
        LayoutDataImportDialog(window); return 0;
    case WM_GETMINMAXINFO:
    {
        auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
        info->ptMinTrackSize.x = ScaleByDpi(window, 520);
        info->ptMinTrackSize.y = ScaleByDpi(window, 500);
        return 0;
    }
    case WM_DPICHANGED:
    {
        const auto* suggested = reinterpret_cast<const RECT*>(lParam);
        SetWindowPos(window, nullptr, suggested->left, suggested->top,
            suggested->right - suggested->left, suggested->bottom - suggested->top,
            SWP_NOACTIVATE | SWP_NOZORDER);
        LayoutDataImportDialog(window);
        return 0;
    }
    case WM_COMMAND:
    {
        auto* session = GetImportSession(window);
        const int id = LOWORD(wParam);
        if (id == kImportHeaderComboId && HIWORD(wParam) == CBN_SELCHANGE && session)
        {
            session->headerMode = SendMessageW(GetImportControl(window, kImportHeaderComboId), CB_GETCURSEL, 0, 0) == 0
                ? DataImport::HeaderMode::FirstRowHeader : DataImport::HeaderMode::NoHeader;
            RebuildImportColumnCombos(window);
            ValidateDataImportDialog(window);
            return 0;
        }
        if ((id == kImportXComboId || id == kImportYComboId) && HIWORD(wParam) == CBN_SELCHANGE)
        {
            ValidateDataImportDialog(window); return 0;
        }
        if (id == kImportAcceptId && HIWORD(wParam) == BN_CLICKED && session &&
            session->hasTable && session->candidate.Succeeded())
        {
            g_pendingImportDataset = session->candidate.dataset;
            std::wstring status;
            const HWND owner = GetWindow(window, GW_OWNER);
            if (owner != nullptr && CommitImportedDataset(owner, *g_pendingImportDataset, status))
            {
                g_pendingImportDataset.reset();
                DestroyWindow(window);
            }
            else
            {
                SetWindowTextW(GetImportControl(window, kImportStatusId),
                    (status.empty() ? GetString(UIStringKey::ImportFailed).data() : status.c_str()));
            }
            return 0;
        }
        if (id == kImportCancelId && HIWORD(wParam) == BN_CLICKED)
        {
            g_pendingImportDataset.reset();
            DestroyWindow(window); return 0;
        }
        break;
    }
    case WM_CLOSE:
        g_pendingImportDataset.reset();
        DestroyWindow(window); return 0;
    case WM_NCDESTROY:
        SetWindowLongPtrW(window, GWLP_USERDATA, 0); break;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

std::vector<wchar_t> BuildImportFileFilter()
{
    std::vector<wchar_t> filter;
    const auto append = [&filter](std::wstring_view text) {
        filter.insert(filter.end(), text.begin(), text.end()); filter.push_back(L'\0');
    };
    append(GetString(UIStringKey::AllSupportedFiles)); append(L"*.csv;*.tsv;*.txt");
    append(GetString(UIStringKey::CsvFiles)); append(L"*.csv");
    append(GetString(UIStringKey::TsvFiles)); append(L"*.tsv");
    append(GetString(UIStringKey::TextFiles)); append(L"*.txt");
    append(GetString(UIStringKey::AllFiles)); append(L"*.*");
    filter.push_back(L'\0');
    return filter;
}

void OpenDataImportWorkflow(HWND owner)
{
    wchar_t path[32768]{};
    const std::vector<wchar_t> filter = BuildImportFileFilter();
    OPENFILENAMEW picker{ sizeof(picker) };
    picker.hwndOwner = owner;
    picker.lpstrTitle = GetString(UIStringKey::ImportDataTitle).data();
    picker.lpstrFilter = filter.data();
    picker.lpstrFile = path;
    picker.nMaxFile = static_cast<DWORD>(std::size(path));
    picker.lpstrDefExt = L"csv";
    picker.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST |
        OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&picker)) return;

    // A new workflow owns a fresh temporary handoff. Closing or cancelling
    // this session must never leave an older dataset looking newly accepted.
    g_pendingImportDataset.reset();
    DataImportDialogSession session;
    session.path = path;
    const size_t separator = session.path.find_last_of(L"\\/");
    session.fileName = separator == std::wstring::npos ? session.path : session.path.substr(separator + 1);
    const DataImport::FileReadResult file = DataImport::ReadRawFileBytes(session.path);
    if (!file.Succeeded())
        session.initialError = GetString(file.error == DataImport::FileReadError::FileTooLarge
            ? UIStringKey::FileTooLarge : UIStringKey::FileReadFailed);
    else
    {
        DataImport::ParseResult parsed = DataImport::ParseDelimitedText(file.bytes, DataImport::DelimiterMode::Auto);
        if (parsed.Succeeded())
        {
            session.table = std::move(parsed.table);
            session.hasTable = true;
        }
        else session.initialError = FormatLocalizedParseError(parsed.error);
    }

    const HINSTANCE instance = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(owner, GWLP_HINSTANCE));
    WNDCLASSEXW windowClass{ sizeof(windowClass) };
    windowClass.lpfnWndProc = DataImportWindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszClassName = kDataImportWindowClassName;
    RegisterClassExW(&windowClass);

    RECT ownerRect{}; GetWindowRect(owner, &ownerRect);
    const int width = ScaleByDpi(owner, 620), height = ScaleByDpi(owner, 560);
    const int left = ownerRect.left + ((ownerRect.right - ownerRect.left) - width) / 2;
    const int top = ownerRect.top + ((ownerRect.bottom - ownerRect.top) - height) / 2;
    const HWND dialog = CreateWindowExW(WS_EX_DLGMODALFRAME,
        kDataImportWindowClassName, GetString(UIStringKey::ImportDataTitle).data(),
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME,
        left, top, width, height, owner, nullptr, instance, &session);
    if (!dialog) return;
    EnableWindow(owner, FALSE);
    ShowWindow(dialog, SW_SHOW);
    UpdateWindow(dialog);
    MSG message{};
    while (IsWindow(dialog))
    {
        const BOOL result = GetMessageW(&message, nullptr, 0, 0);
        if (result <= 0)
        {
            if (result == 0) PostQuitMessage(static_cast<int>(message.wParam));
            break;
        }
        if (!IsDialogMessageW(dialog, &message))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    EnableWindow(owner, TRUE);
    SetActiveWindow(owner);
}

void SetStatus(HWND window, const std::wstring& status)
{
    const HWND control = GetDlgItem(window, kStatusValueId);
    SetWindowTextW(control, status.c_str());
    InvalidateRect(control, nullptr, TRUE);
    UpdateWindow(control);
}

// Successful Apply already has the current controls and layout.  Keep its
// acknowledgement local so it cannot trigger a root/inspector resync.
void SetStatusMinimal(HWND window, const std::wstring& status)
{
    const HWND control = GetDlgItem(window, kStatusValueId);
    SetWindowTextW(control, status.c_str());
    InvalidateRect(control, nullptr, TRUE);
    UpdateWindow(control);
}

void SetControlTextAndRepaint(HWND control, LPCWSTR text)
{
    SetWindowTextW(control, text);
    InvalidateRect(control, nullptr, TRUE);
    UpdateWindow(control);
}

void RefreshInspectorPaint(HWND window, bool includeAllChildren)
{
    if (window == nullptr || !IsWindow(window)) return;
    if (includeAllChildren)
    {
        // Theme/language changes affect root-owned panels and native children,
        // but must never request the registered COLOR_WINDOW erase or force a
        // synchronous parent-before-child paint sequence.
        RedrawWindow(window, nullptr, nullptr,
            InspectorPaintPolicy::kThemeRedrawFlags);
        return;
    }

    const HWND viewport = GetUIControl(kInspectorViewportId);
    if (viewport != nullptr) InvalidateRect(viewport, nullptr, FALSE);
    const int pageId = g_currentPage == EditorPage::Data ? kDataPageId :
        g_currentPage == EditorPage::Chart ? kChartPageId :
        g_currentPage == EditorPage::Style ? kStylePageId :
        g_currentPage == EditorPage::Animation ? kAnimationPageId : kSettingsPageId;
    if (const HWND page = GetUIControl(pageId)) InvalidateRect(page, nullptr, FALSE);
}

OBJECT_HANDLE GetSelectedBasicSObject(EDIT_SECTION* edit, std::wstring& status)
{
    const OBJECT_HANDLE object = edit->get_focus_object();
    if (object == nullptr)
    {
        status = L"No Basic_S object selected";
        return nullptr;
    }

    const int effectCount = edit->count_object_effect(object, kBasicSEffectName);
    if (effectCount == 0)
    {
        status = L"Select a Basic_S object";
        return nullptr;
    }

    return object;
}

struct BasicSObjectProbeContext { std::wstring status; bool selected = false; };

void ProbeSelectedBasicSObject(void* parameter, EDIT_SECTION* edit)
{
    auto& context = *static_cast<BasicSObjectProbeContext*>(parameter);
    context.selected = GetSelectedBasicSObject(edit, context.status) != nullptr;
}

bool HasSelectedBasicSObject(std::wstring& status)
{
    if (g_editHandle == nullptr)
    {
        status = L"Editing is unavailable";
        return false;
    }
    BasicSObjectProbeContext context;
    if (!g_editHandle->call_read_section_param(&context, ProbeSelectedBasicSObject))
    {
        status = L"Failed to inspect selected object";
        return false;
    }
    status = context.status;
    return context.selected;
}

enum class FormalProgressTrackStatus { Unavailable, Static, Animated };

struct FormalProgressTrackReadContext
{
    FormalProgressTrackStatus status = FormalProgressTrackStatus::Unavailable;
    bool succeeded = false;
};

void ReadFormalProgressTrackStatus(void* parameter, EDIT_SECTION* edit)
{
    auto& context = *static_cast<FormalProgressTrackReadContext*>(parameter);
    std::wstring ignoredStatus;
    const OBJECT_HANDLE object = GetSelectedBasicSObject(edit, ignoredStatus);
    if (object == nullptr) return;

    TRACK_INFO info{};
    if (!edit->get_object_track_info(object, kBasicSEffectName, L"Progress", &info, sizeof(info))) return;
    context.status = info.mode != nullptr && info.mode[0] != L'\0'
        ? FormalProgressTrackStatus::Animated : FormalProgressTrackStatus::Static;
    context.succeeded = true;
}

FormalProgressTrackStatus GetFormalProgressTrackStatus()
{
    if (g_editHandle == nullptr) return FormalProgressTrackStatus::Unavailable;
    FormalProgressTrackReadContext context;
    if (!g_editHandle->call_read_section_param(&context, ReadFormalProgressTrackStatus) || !context.succeeded)
        return FormalProgressTrackStatus::Unavailable;
    return context.status;
}

struct HostPreviewProgressReadContext
{
    bool succeeded = false;
    int frame = INT_MIN;
    double progress = 100.0;
};

void ReadHostPreviewProgress(void* parameter, EDIT_SECTION* edit)
{
    auto& context = *static_cast<HostPreviewProgressReadContext*>(parameter);
    std::wstring ignoredStatus;
    const OBJECT_HANDLE object = GetSelectedBasicSObject(edit, ignoredStatus);
    if (object == nullptr || edit->info == nullptr || edit->get_object_track_value == nullptr)
    {
        return;
    }

    double value = 0.0;
    if (!edit->get_object_track_value(object, kBasicSEffectName, L"Progress", static_cast<double>(edit->info->frame), &value) ||
        !std::isfinite(value))
    {
        return;
    }
    context.succeeded = true;
    context.frame = edit->info->frame;
    // Keep the Host value raw. The selected Animation page maps it through
    // its explicit Host Start/End range into the shared normalized context.
    context.progress = value;
}

bool UpdateHostPreviewProgress(HWND window)
{
    if (g_editHandle == nullptr)
    {
        return false;
    }
    HostPreviewProgressReadContext context;
    const bool read = g_editHandle->call_read_section_param(&context, ReadHostPreviewProgress);
    const bool changed = read && context.succeeded &&
        (!g_hasHostPreviewProgress || context.frame != g_hostPreviewFrame ||
            std::abs(context.progress - g_hostPreviewProgress) > 1.0e-9);
    g_hasHostPreviewProgress = read && context.succeeded;
    if (!g_hasHostPreviewProgress)
    {
        UpdateWorkflowProjectionHostProgress(0.0, false);
        return false;
    }
    g_hostPreviewFrame = context.frame;
    g_hostPreviewProgress = context.progress;
    UpdateWorkflowProjectionHostProgress(context.progress, true);
    return changed;
}

int HexDigitValue(char character)
{
    if (character >= '0' && character <= '9') return character - '0';
    if (character >= 'A' && character <= 'F') return character - 'A' + 10;
    if (character >= 'a' && character <= 'f') return character - 'a' + 10;
    return -1;
}

std::string EncodeDynamicData(const SerializedDataset100& data)
{
    static constexpr char digits[] = "0123456789ABCDEF";
    const auto* bytes = reinterpret_cast<const unsigned char*>(&data);
    std::string encoded; encoded.reserve(sizeof(data) * 2);
    for (size_t index = 0; index < sizeof(data); ++index) { encoded.push_back(digits[bytes[index] >> 4]); encoded.push_back(digits[bytes[index] & 15]); }
    return encoded;
}

template<typename T>
std::string EncodeHexData(const T& data)
{
    static constexpr char digits[] = "0123456789ABCDEF";
    const auto* bytes = reinterpret_cast<const unsigned char*>(&data);
    std::string encoded; encoded.reserve(sizeof(data) * 2);
    for (size_t index = 0; index < sizeof(data); ++index) { encoded.push_back(digits[bytes[index] >> 4]); encoded.push_back(digits[bytes[index] & 15]); }
    return encoded;
}

template<typename T>
bool DecodeHexData(const char* encoded, T& data)
{
    if (encoded == nullptr || std::strlen(encoded) != sizeof(data) * 2) return false;
    unsigned char* bytes = reinterpret_cast<unsigned char*>(&data);
    for (size_t index = 0; index < sizeof(data); ++index) { const int high = HexDigitValue(encoded[index * 2]); const int low = HexDigitValue(encoded[index * 2 + 1]); if (high < 0 || low < 0) return false; bytes[index] = static_cast<unsigned char>((high << 4) | low); }
    return true;
}

bool DecodeDynamicData(const std::string& encoded, SerializedDataset100& data, std::wstring& error)
{
    if (encoded.size() != sizeof(data) * 2 && encoded.size() != sizeof(SerializedDataset100V1) * 2 && encoded.size() != sizeof(SerializedDataset100V2) * 2) { error = L"Dynamic Data has an invalid hex length"; return false; }
    unsigned char bytes[sizeof(data)]{};
    const size_t byteCount = encoded.size() / 2;
    for (size_t index = 0; index < byteCount; ++index) { const int high = HexDigitValue(encoded[index * 2]); const int low = HexDigitValue(encoded[index * 2 + 1]); if (high < 0 || low < 0) { error = L"Dynamic Data contains non-hex data"; return false; } bytes[index] = static_cast<unsigned char>((high << 4) | low); }
    if (encoded.size() == sizeof(SerializedDataset100V1) * 2)
    {
        SerializedDataset100V1 legacy{}; std::memcpy(&legacy, bytes, sizeof(legacy));
        if (legacy.version != 1 || legacy.count < 1 || legacy.count > 100) return false;
        data = {}; data.version = 1; data.count = legacy.count; std::memcpy(data.points, legacy.points, sizeof(legacy.points)); return true;
    }
    if (encoded.size() == sizeof(SerializedDataset100V2) * 2)
    {
        SerializedDataset100V2 legacy{}; std::memcpy(&legacy, bytes, sizeof(legacy));
        if (legacy.version != 2 || legacy.count < 1 || legacy.count > 100) { error = L"Dynamic Data has an invalid v2 header"; return false; }
        data = {}; data.version = 2; data.count = legacy.count; data.colorMode = legacy.colorMode; data.unifiedColor = legacy.unifiedColor; data.palette = legacy.palette; data.gradientStartColor = legacy.gradientStartColor; data.gradientEndColor = legacy.gradientEndColor; std::memcpy(data.points, legacy.points, sizeof(legacy.points)); return true;
    }
    std::memcpy(&data, bytes, sizeof(data));
    if (data.version != 3 || data.count < 1 || data.count > 100) { error = L"Dynamic Data has an invalid v3 header"; return false; }
    return true;
}

uint32_t GetDefaultDataColor(size_t index)
{
    static constexpr uint32_t palette[] = { 0x003769B9, 0x00DB7342, 0x00499A73, 0x00AA63B5, 0x00CAA63E };
    return palette[index % std::size(palette)];
}

uint32_t ResolveEditorColor(const EditorState& state, size_t index) { return ColorRules::ResolveDataColor(state.colorRule, state.data, index); }

bool TryParseInteger(const std::wstring& text, int minimum, int maximum, int& value)
{
    errno = 0;
    wchar_t* end = nullptr;
    const long parsedValue = std::wcstol(text.c_str(), &end, 10);
    while (end != nullptr && *end != L'\0' && iswspace(*end))
    {
        ++end;
    }

    if (errno == ERANGE || !std::isfinite(parsedValue) || end == text.c_str() ||
        (end != nullptr && *end != L'\0') ||
        parsedValue < minimum || parsedValue > maximum || parsedValue > INT_MAX)
    {
        return false;
    }

    value = static_cast<int>(parsedValue);
    return true;
}

bool TryParseNumber(const std::wstring& text, double minimum, double maximum, double& value)
{
    errno = 0;
    wchar_t* end = nullptr;
    const double parsedValue = std::wcstod(text.c_str(), &end);
    while (end != nullptr && *end != L'\0' && iswspace(*end)) ++end;
    if (errno == ERANGE || end == text.c_str() || (end != nullptr && *end != L'\0') ||
        parsedValue < minimum || parsedValue > maximum)
    {
        return false;
    }
    value = parsedValue;
    return true;
}

int ChartMaskFromType(int type)
{
    return IsSupportedChartTypeValue(type) ? 1 << type : 0;
}
int SafeLabelId(size_t index) { return kSafeControlBaseId + static_cast<int>(index) * 2; }
int SafeControlId(size_t index) { return SafeLabelId(index) + 1; }

struct SelectAlias
{
    int value;
    const char* text;
};

constexpr SelectAlias kChartTypeAliases[] = { { 0, "Bar Chart" }, { 1, "Line Chart" }, { 2, "Scatter Chart" }, { 3, "Polar Chart" }, { 4, "Box Plot" }, { 5, "Heatmap" }, { 6, "Normal Distribution" } };
constexpr SelectAlias kDataXModeAliases[] = { { 0, "Ordinal" }, { 1, "Explicit X" } };
constexpr SelectAlias kValueModeAliases[] = { { 0, "Raw Value" }, { 1, "Difference" }, { 2, "Change Rate (%)" }, { 3, "Difference From Mean" } };
constexpr SelectAlias kLineStyleAliases[] = { { 0, "Solid" }, { 1, "Dashed" }, { 2, "Dotted" }, { 3, "DashDot" } };
constexpr SelectAlias kMarkerShapeAliases[] = { { 0, "Circle" }, { 1, "Square" }, { 2, "Triangle" }, { 3, "Diamond" }, { 4, "Cross" } };
constexpr SelectAlias kPolarStyleAliases[] = { { 0, "Pie" }, { 1, "Rose" } };
constexpr SelectAlias kDirectionAliases[] = { { 0, "Clockwise" }, { 1, "Counterclockwise" } };
constexpr SelectAlias kBoxOrientationAliases[] = { { 0, "Vertical" }, { 1, "Horizontal" } };
constexpr SelectAlias kBoxWhiskerModeAliases[] = { { 0, "Min / Max" }, { 1, "1.5 x IQR" } };
constexpr SelectAlias kBackgroundImageFitAliases[] = { { 0, "Fit" }, { 1, "Fill" }, { 2, "Stretch" }, { 3, "Original" } };
constexpr SelectAlias kHeatmapLabelTimingAliases[] = { { 0, "With Cells" }, { 1, "After Cells" } };
constexpr SelectAlias kHeatmapRevealPatternAliases[] = {
    { 0, "Cell" }, { 1, "Row" }, { 2, "Column" } };
constexpr SelectAlias kHeatmapRevealTimingAliases[] = {
    { 0, "Together" }, { 1, "Sequential" } };
constexpr SelectAlias kBarBaselineModeAliases[] = { { 0, "Zero" }, { 1, "Mean" }, { 2, "Previous Value" }, { 3, "Custom" } };
constexpr SelectAlias kBarColorModeAliases[] = { { 0, "Series" }, { 1, "Baseline Sign" }, { 2, "Change Direction" } };
constexpr SelectAlias kReferenceLineStyleAliases[] = { { 0, "Solid" }, { 1, "Dashed" }, { 2, "Dotted" } };
constexpr SelectAlias kStandardDeviationModeAliases[] = { { 0, "Sample" }, { 1, "Population" } };
constexpr SelectAlias kDistributionPercentageModeAliases[] = { { 0, "Cumulative" }, { 1, "Region" } };
constexpr SelectAlias kDistributionFitModeAliases[] = { { 0, "Normal" },
    { 1, "Kernel Density Estimate" }, { 2, "Normal + KDE Overlay" } };
constexpr SelectAlias kKdeBandwidthModeAliases[] = { { 0, "Automatic" }, { 1, "Manual" } };
constexpr SelectAlias kKdeRegionAliases[] = { { 0, "Central 50%" }, { 1, "Central 95%" } };
constexpr SelectAlias kAxisColorModeAliases[] = { { 0, "Follow Axis Color" }, { 1, "Custom" } };
constexpr SelectAlias kXAxisPositionAliases[] = { {0, "Bottom"}, {1, "Top"},
    {2, "Zero"}, {3, "Custom"} };
constexpr SelectAlias kYAxisPositionAliases[] = { {0, "Left"}, {1, "Right"},
    {2, "Zero"}, {3, "Custom"} };
constexpr SelectAlias kAxisTitlePositionAliases[] = { {0, "Plot Edge"},
    {1, "Follow Axis"} };
constexpr SelectAlias kOutlierDetectionAliases[] = { { 0, "Off" }, { 1, "IQR" }, { 2, "Z-Score" } };
constexpr SelectAlias kAnimationAliases[] = { { 0, "None" }, { 3, "Radial Grow" }, { 4, "Directional Sweep" }, { 5, "Fade" }, { 7, "Center Expand" } };
constexpr SelectAlias kEasingAliases[] = { { 0, "Linear" }, { 1, "Ease In" }, { 2, "Ease Out" }, { 3, "Ease In Out" } };
constexpr SelectAlias kRevealModeAliases[] = { { 0, "Simultaneous" }, { 1, "Sequential" } };
constexpr SelectAlias kGrowModeAliases[] = { { 0, "Value" }, { 1, "Width" } };
constexpr SelectAlias kCurveModelAliases[] = { { 0, "None" }, { 1, "Linear" },
    { 2, "Polynomial" }, { 3, "Moving Average" } };
constexpr SelectAlias kCurveFitModeAliases[] = { { 0, "Automatic" }, { 1, "Manual" } };
constexpr SelectAlias kFunctionInputModeAliases[] = {
    { 0, "Expression" }, { 1, "Piecewise" }, { 2, "Relation System" } };
constexpr SelectAlias kFunctionViewportModeAliases[] = {
    { 0, "Auto Combined" }, { 1, "Data Only" },
    { 2, "Function Only" }, { 3, "Manual" } };
constexpr SelectAlias kPolynomialDegreeAliases[] = { { 2, "2" }, { 3, "3" },
    { 4, "4" }, { 5, "5" } };
constexpr SelectAlias kCurveInfoPositionAliases[] = { { 0, "Top Left" },
    { 1, "Top Right" }, { 2, "Bottom Left" }, { 3, "Bottom Right" } };

bool ReadObjectItem(EDIT_SECTION* edit, OBJECT_HANDLE object, LPCWSTR itemName, std::wstring& value, std::wstring& status)
{
    const LPCSTR itemValue = edit->get_object_item_value(object, kBasicSEffectName, itemName);
    value = Utf8ToWide(itemValue);
    if (value.empty())
    {
        status = L"Failed to read " + std::wstring(itemName);
        return false;
    }
    return true;
}


void UpdateDataRows(HWND window)
{
    RebuildDataRows(window);
}

HeatmapMatrixMaterialization MaterializeEditorHeatmap(const EditorState& state)
{
    std::vector<double> source;
    source.reserve(state.data.size());
    for (const EditorDataPoint& point : state.data) source.push_back(point.value);
    return MaterializeHeatmapMatrixByColumns(source,
        state.heatmapColumns > 0 ? static_cast<std::size_t>(state.heatmapColumns) : 0,
        state.heatmapDefaultValue);
}

std::wstring BuildHeatmapMatrixStatus(const EditorState& state)
{
    const auto matrix = MaterializeEditorHeatmap(state);
    if (!matrix.valid)
        return std::wstring(GetString(UIStringKey::HeatmapImportedValues)) + L": " +
            std::to_wstring(state.data.size()) + L"  |  " +
            std::wstring(GetString(UIStringKey::HeatmapCapacityExceeded));
    return std::wstring(GetString(UIStringKey::HeatmapImportedValues)) + L": " +
        std::to_wstring(matrix.sourceValueCount) + L"  |  " +
        std::wstring(GetString(UIStringKey::HeatmapMatrix)) + L": " +
        std::to_wstring(matrix.rows) + L" x " + std::to_wstring(matrix.columns) +
        L"  |  " + std::wstring(GetString(UIStringKey::HeatmapCapacity)) + L": " +
        std::to_wstring(matrix.capacity) + L"  |  " +
        std::wstring(GetString(UIStringKey::HeatmapPadding)) + L": " +
        std::to_wstring(matrix.paddingCount);
}

// Derived Heatmap controls are display-only. SetWindowTextW sends EN_CHANGE
// synchronously, so these updates must not re-enter the chart-type transition
// parser while Rows is being derived from imported data and Columns.
class ScopedProgrammaticControlUpdate
{
public:
    ScopedProgrammaticControlUpdate() noexcept : previous_(g_updatingControls)
    {
        g_updatingControls = true;
    }
    ~ScopedProgrammaticControlUpdate()
    {
        g_updatingControls = previous_;
    }

    ScopedProgrammaticControlUpdate(const ScopedProgrammaticControlUpdate&) = delete;
    ScopedProgrammaticControlUpdate& operator=(const ScopedProgrammaticControlUpdate&) = delete;

private:
    bool previous_ = false;
};

void UpdateHeatmapDerivedControls(const EditorState& state)
{
    const auto materialized = MaterializeEditorHeatmap(state);
    const std::size_t displayedRows = materialized.valid ? materialized.rows :
        static_cast<std::size_t>((std::max)(state.heatmapRows, 1));
    const ScopedProgrammaticControlUpdate guard;
    SetWindowTextW(GetUIControl(kHeatmapRowsEditId),
        std::to_wstring(displayedRows).c_str());
    SetWindowTextW(GetUIControl(kHeatmapExpectedCountId),
        BuildHeatmapMatrixStatus(state).c_str());
}

struct EditorStateReadContext { EditorState state{}; std::wstring status; bool succeeded = false; };

bool ReadStateInteger(EDIT_SECTION* edit, OBJECT_HANDLE object, LPCWSTR key, int minimum, int maximum, int& value, std::wstring& status)
{
    std::wstring text;
    if (!ReadObjectItem(edit, object, key, text, status) || !TryParseInteger(text, minimum, maximum, value)) { if (status.empty()) status = L"Invalid " + std::wstring(key); return false; }
    return true;
}

template <size_t N>
bool ReadStateSelect(EDIT_SECTION* edit, OBJECT_HANDLE object, LPCWSTR key, const SelectAlias (&aliases)[N], int& value, std::wstring& status)
{
    std::wstring text;
    if (!ReadObjectItem(edit, object, key, text, status)) return false;
    if (TryParseInteger(text, INT_MIN, INT_MAX, value))
    {
        for (const SelectAlias& alias : aliases)
        {
            if (alias.value == value) return true;
        }
    }
    for (const SelectAlias& alias : aliases)
    {
        if (text == Utf8ToWide(alias.text))
        {
            value = alias.value;
            return true;
        }
    }
    status = L"Invalid " + std::wstring(key);
    return false;
}

bool ReadStateNumber(EDIT_SECTION* edit, OBJECT_HANDLE object, LPCWSTR key, double minimum, double maximum, double& value, std::wstring& status)
{
    std::wstring text;
    if (!ReadObjectItem(edit, object, key, text, status) || !TryParseNumber(text, minimum, maximum, value)) { if (status.empty()) status = L"Invalid " + std::wstring(key); return false; }
    return true;
}

bool ReadStateColor(EDIT_SECTION* edit, OBJECT_HANDLE object, LPCWSTR key, uint32_t& color, std::wstring& status)
{
    std::wstring text;
    if (!ReadObjectItem(edit, object, key, text, status) ||
        !ColorCodec::ParseHostColorRRGGBB(text, color))
    {
        if (status.empty()) status = L"Invalid " + std::wstring(key);
        return false;
    }
    return true;
}

bool ReadChartType(EDIT_SECTION* edit, OBJECT_HANDLE object, int& value, std::wstring& status)
{
    std::wstring text;
    if (!ReadObjectItem(edit, object, kTypeItemName, text, status))
    {
        value = 0; // FilterItems default: Bar Chart.
        return true;
    }
    int numericValue = 0;
    if (TryParseInteger(text, INT_MIN, INT_MAX, numericValue) &&
        IsSupportedChartTypeValue(numericValue))
    {
        value = numericValue;
        return true;
    }
    if (TryParseChartTypeHostLabel(text, value)) return true;
    status = L"Invalid Type";
    return false;
}

void ReadEditorStateCallback(void* parameter, EDIT_SECTION* edit)
{
    auto& context = *static_cast<EditorStateReadContext*>(parameter);
    const OBJECT_HANDLE object = GetSelectedBasicSObject(edit, context.status);
    EditorState& state = context.state;
    if (object == nullptr || !ReadChartType(edit, object, state.chartType, context.status) || !ReadStateInteger(edit, object, kWidthItemName, kMinimumWidth, kMaximumWidth, state.width, context.status) || !ReadStateInteger(edit, object, kHeightItemName, kMinimumHeight, kMaximumHeight, state.height, context.status)) return;
    if (const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName, kDynamicDataItemName))
    {
        SerializedDataset100 dataset{}; std::wstring decodeError;
        if (DecodeDynamicData(raw, dataset, decodeError))
        {
            state.data.clear(); state.data.reserve(dataset.count);
            for (uint32_t index = 0; index < dataset.count; ++index) state.data.push_back({ dataset.points[index].value, dataset.version == 3 ? ColorRules::UnpackColor(dataset.points[index].color) : dataset.points[index].color, dataset.version == 3 ? ColorRules::UnpackOpacity(dataset.points[index].color) : 100 });
            if (dataset.version == 2) { state.colorRule.mode = static_cast<ColorRules::ColorMode>(dataset.colorMode); state.colorRule.unifiedColor = dataset.unifiedColor; state.colorRule.palette = dataset.palette; state.colorRule.gradientStartColor = dataset.gradientStartColor; state.colorRule.gradientEndColor = dataset.gradientEndColor; }
            if (dataset.version == 3)
            {
                state.colorRule.mode = static_cast<ColorRules::ColorMode>(dataset.colorMode); state.colorRule.unifiedColor = dataset.unifiedColor; state.colorRule.palette = dataset.palette; state.colorRule.gradientStartColor = dataset.gradientStartColor; state.colorRule.gradientEndColor = dataset.gradientEndColor;
                state.opacityRule.mode = static_cast<ColorRules::OpacityMode>(dataset.opacityMode); state.opacityRule.unifiedOpacity = static_cast<int>(dataset.unifiedOpacity); state.opacityRule.indexStartOpacity = static_cast<int>(dataset.indexStartOpacity); state.opacityRule.indexEndOpacity = static_cast<int>(dataset.indexEndOpacity); state.opacityRule.valueMinOpacity = static_cast<int>(dataset.valueMinOpacity); state.opacityRule.valueMaxOpacity = static_cast<int>(dataset.valueMaxOpacity); state.opacityRule.centerOpacity = static_cast<int>(dataset.centerOpacity); state.opacityRule.edgeOpacity = static_cast<int>(dataset.edgeOpacity);
            }
        }
    }
    if (const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName, L"Animation Curve Data"))
    {
        SerializedAnimationCurve curve{};
        if (DecodeHexData(raw, curve) && IsValidAnimationCurve(curve)) state.animationCurve = curve;
        else { SerializedBezierCurve legacy{}; if (DecodeHexData(raw, legacy)) state.animationCurve = MigrateBezierCurve(legacy); }
    }
    if (state.data.empty())
    {
        int legacyCount = 0;
        if (!ReadStateInteger(edit, object, kCountItemName, 1, 5, legacyCount, context.status)) return;
        state.data.clear(); state.data.reserve(legacyCount);
        for (int index = 0; index < 5; ++index)
        {
            int legacyValue = 0;
            const std::wstring key = L"Value " + std::to_wstring(index + 1);
            if (!ReadStateInteger(edit, object, key.c_str(), 0, 100, legacyValue, context.status)) return;
            if (index < legacyCount) state.data.push_back({ static_cast<float>(legacyValue), GetDefaultDataColor(index), 100 });
        }
    }
    {
        int mode = 0;
        std::wstring ignored;
        if (ReadStateSelect(edit, object, kDataXModeItemName, kDataXModeAliases, mode, ignored))
            state.xData.mode = static_cast<XData::Mode>(mode);
        else
            state.xData.mode = XData::Mode::Ordinal; // Backward-compatible old project fallback.

        bool hasValidStorage = false;
        if (const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName, kXDataItemName))
        {
            XData::SerializedXData100 storage{};
            if (DecodeHexData(raw, storage) && XData::IsValidStorage(storage))
            {
                for (size_t index = 0; index < XData::kCapacity; ++index)
                    state.xData.values[index] = storage.values[index];
                hasValidStorage = storage.count == state.data.size();
            }
        }
        if (state.xData.mode == XData::Mode::Explicit && !hasValidStorage)
        {
            context.status = L"Invalid X Data";
            return;
        }
    }
    state.datasetSegmentStarts.assign(state.data.size(), 0);
    if (!state.datasetSegmentStarts.empty()) state.datasetSegmentStarts[0] = 1;
    if (const LPCSTR raw = edit->get_object_item_value(object,
            kBasicSEffectName, ChartSegmentTopology::kHostItemName))
    {
        ChartSegmentTopology::Storage topology{};
        if (DecodeHexData(raw, topology) &&
            ChartSegmentTopology::IsValid(topology) &&
            topology.count == state.data.size())
        {
            for (std::size_t index = 0; index < state.data.size(); ++index)
                state.datasetSegmentStarts[index] = topology.segmentStarts[index];
        }
    }
    {
        int hostMode = 0;
        std::wstring ignored;
        if (ReadStateSelect(edit, object, kValueModeItemName, kValueModeAliases,
                hostMode, ignored))
            state.valueMode = DataTransform::ValueModeFromHostValue(hostMode);
        else
            state.valueMode = DataTransform::ValueMode::RawValue;
    }
    // Older objects can carry an invalid/unavailable Background Border value.
    // Keep the rest of the editor readable and use the FilterItems defaults.
    std::wstring borderStatus;
    if (!ReadStateNumber(edit, object, L"Border Thickness", 0, 10, state.borderThickness, borderStatus)) state.borderThickness = 1.0;
    borderStatus.clear();
    if (!ReadStateNumber(edit, object, L"Border Opacity", 0, 100, state.borderOpacity, borderStatus)) state.borderOpacity = 100.0;
    // Optional PR #36 fields. Old projects keep the disabled defaults, while a
    // missing or unreadable file remains a recoverable presentation state.
    {
        std::wstring ignored;
        if (!ReadStateInteger(edit, object, L"Background Image Enabled", 0, 1,
                state.backgroundImageEnabled, ignored))
            state.backgroundImageEnabled = 0;
        if (const LPCSTR raw = edit->get_object_item_value(object,
                kBasicSEffectName, L"Background Image Path"))
            state.backgroundImagePath = Utf8ToWide(raw);
        else
            state.backgroundImagePath.clear();
        int fitMode = 0;
        ignored.clear();
        if (!ReadStateSelect(edit, object, L"Background Image Fit Mode",
                kBackgroundImageFitAliases, fitMode, ignored)) fitMode = 0;
        state.backgroundImageFitMode = static_cast<BackgroundImageFitMode>(fitMode);
        ignored.clear();
        if (!ReadStateNumber(edit, object, L"Background Image Opacity", 0, 100,
                state.backgroundImageOpacity, ignored)) state.backgroundImageOpacity = 100.0;
        ignored.clear();
        if (!ReadStateNumber(edit, object, L"Background Image Scale", 1, 400,
                state.backgroundImageScale, ignored)) state.backgroundImageScale = 100.0;
    }
    const int mask = ChartMaskFromType(state.chartType);
    if ((mask & kChartCartesian) && (!ReadStateNumber(edit, object, L"Rows", 0, 20, state.rows, context.status) || !ReadStateNumber(edit, object, L"Columns", 1, 20, state.columns, context.status))) return;
    if (mask == kChartBar)
    {
        if (!ReadStateNumber(edit, object, L"Spacing", 0, 50, state.spacing, context.status)) return;
        int baselineMode = 0, colorMode = 0;
        std::wstring ignored;
        if (!ReadStateSelect(edit, object, L"Bar Baseline Mode", kBarBaselineModeAliases, baselineMode, ignored)) baselineMode = 0;
        ignored.clear();
        if (!ReadStateNumber(edit, object, L"Custom Bar Baseline", -1000000.0, 1000000.0, state.customBarBaseline, ignored)) state.customBarBaseline = 0.0;
        ignored.clear();
        if (!ReadStateSelect(edit, object, L"Bar Color Mode", kBarColorModeAliases, colorMode, ignored)) colorMode = 0;
        ignored.clear();
        if (!ReadStateColor(edit, object, L"Positive Bar Color", state.positiveBarColor, ignored)) state.positiveBarColor = 0x002E8B57;
        ignored.clear();
        if (!ReadStateColor(edit, object, L"Negative Bar Color", state.negativeBarColor, ignored)) state.negativeBarColor = 0x00C0392B;
        state.barBaselineMode = BarPresentation::BaselineModeFromHostValue(baselineMode);
        state.barColorMode = BarPresentation::BarColorModeFromHostValue(colorMode);
    }
    if (mask == kChartLine && (!ReadStateSelect(edit, object, L"Style", kLineStyleAliases, state.lineStyle, context.status) || !ReadStateSelect(edit, object, L"Shape", kMarkerShapeAliases, state.markerShape, context.status) || !ReadStateInteger(edit, object, L"Size", 1, 20, state.markerSize, context.status))) return;
    if (mask == kChartScatter && (!ReadStateSelect(edit, object, L"Shape", kMarkerShapeAliases, state.markerShape, context.status) || !ReadStateInteger(edit, object, L"Size", 1, 20, state.markerSize, context.status))) return;
    if (mask == kChartPolar && (!ReadStateSelect(edit, object, L"Polar Style", kPolarStyleAliases, state.polarStyle, context.status) || !ReadStateInteger(edit, object, L"Slice Border", 0, 1, state.sliceBorder, context.status) || !ReadStateNumber(edit, object, L"Border Width", .5, 10, state.borderWidth, context.status) || !ReadStateNumber(edit, object, L"Start Angle", -360, 360, state.startAngle, context.status) || !ReadStateSelect(edit, object, L"Direction", kDirectionAliases, state.direction, context.status) || !ReadStateInteger(edit, object, L"Inner Radius", 0, 95, state.innerRadius, context.status))) return;
    if (mask == kChartBoxPlot)
    {
        if (!ReadStateSelect(edit, object, L"Box Orientation", kBoxOrientationAliases, state.boxOrientation, context.status) || !ReadStateSelect(edit, object, L"Whisker Mode", kBoxWhiskerModeAliases, state.boxWhiskerMode, context.status) || !ReadStateNumber(edit, object, L"Box Width", .1, .9, state.boxWidth, context.status) || !ReadStateColor(edit, object, L"Box Fill Color", state.boxFillColor, context.status) || !ReadStateNumber(edit, object, L"Box Fill Opacity", 0, 100, state.boxFillOpacity, context.status) || !ReadStateColor(edit, object, L"Box Border Color", state.boxBorderColor, context.status) || !ReadStateNumber(edit, object, L"Box Border Width", .5, 10, state.boxBorderWidth, context.status) || !ReadStateColor(edit, object, L"Median Color", state.boxMedianColor, context.status) || !ReadStateNumber(edit, object, L"Median Width", .5, 10, state.boxMedianWidth, context.status) || !ReadStateColor(edit, object, L"Whisker Color", state.boxWhiskerColor, context.status) || !ReadStateNumber(edit, object, L"Whisker Width", .5, 10, state.boxWhiskerWidth, context.status) || !ReadStateNumber(edit, object, L"Whisker Cap Size", .05, .5, state.boxWhiskerCapSize, context.status)) return;
    }
    if (mask == kChartHeatmap)
    {
        std::wstring ignored;
        if (!ReadStateInteger(edit, object, L"Heatmap Rows", 1, 100,
                state.heatmapRows, ignored)) state.heatmapRows = 1;
        ignored.clear();
        if (!ReadStateInteger(edit, object, L"Heatmap Columns", 1, 100,
                state.heatmapColumns, ignored)) state.heatmapColumns = 5;
        ignored.clear();
        if (!ReadStateColor(edit, object, L"Heatmap Low Color",
                state.heatmapLowColor, ignored)) state.heatmapLowColor = 0x002166AC;
        ignored.clear();
        if (!ReadStateColor(edit, object, L"Heatmap High Color",
                state.heatmapHighColor, ignored)) state.heatmapHighColor = 0x00B2182B;
        ignored.clear();
        if (!ReadStateNumber(edit, object, L"Heatmap Cell Spacing", 0, 50,
                state.heatmapCellSpacing, ignored)) state.heatmapCellSpacing = 0;
        ignored.clear();
        if (!ReadStateNumber(edit, object, L"Heatmap Default Value", -1000000,
                1000000, state.heatmapDefaultValue, ignored))
            state.heatmapDefaultValue = 0;
        ignored.clear();
        if (!ReadStateSelect(edit, object, L"Heatmap Reveal Pattern",
                kHeatmapRevealPatternAliases, state.heatmapRevealPattern, ignored))
            state.heatmapRevealPattern = 0;
        ignored.clear();
        if (!ReadStateSelect(edit, object, L"Heatmap Reveal Timing",
                kHeatmapRevealTimingAliases, state.heatmapRevealTiming, ignored))
            state.heatmapRevealTiming = 1;
        ignored.clear();
        if (!ReadStateInteger(edit, object, L"Heatmap Value Labels Enabled", 0, 1,
                state.heatmapValueLabelsEnabled, ignored)) state.heatmapValueLabelsEnabled = 0;
        ignored.clear();
        if (!ReadStateColor(edit, object, L"Heatmap Value Label Color",
                state.heatmapValueLabelColor, ignored)) state.heatmapValueLabelColor = 0x00FFFFFF;
        ignored.clear();
        if (!ReadStateNumber(edit, object, L"Heatmap Value Label Size", 6, 72,
                state.heatmapValueLabelSize, ignored)) state.heatmapValueLabelSize = 18;
        ignored.clear();
        if (!ReadStateInteger(edit, object, L"Heatmap Category Labels Enabled", 0, 1,
                state.heatmapCategoryLabelsEnabled, ignored)) state.heatmapCategoryLabelsEnabled = 0;
        ignored.clear();
        if (!ReadStateInteger(edit, object, L"Heatmap Legend Enabled", 0, 1,
                state.heatmapLegendEnabled, ignored)) state.heatmapLegendEnabled = 0;
        ignored.clear();
        if (!ReadStateSelect(edit, object, L"Heatmap Label Timing",
                kHeatmapLabelTimingAliases, state.heatmapLabelTiming, ignored))
            state.heatmapLabelTiming = 0;
        std::vector<double> source;
        source.reserve(state.data.size());
        for (const EditorDataPoint& point : state.data) source.push_back(point.value);
        const auto materialized = MaterializeHeatmapMatrixByColumns(source,
            static_cast<std::size_t>(state.heatmapColumns),
            state.heatmapDefaultValue);
        if (materialized.valid)
            state.heatmapRows = static_cast<int>(materialized.rows);
        std::wstring rowText, columnText;
        if (const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName,
                L"Heatmap Row Labels")) rowText = Utf8ToWide(raw);
        if (const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName,
                L"Heatmap Column Labels")) columnText = Utf8ToWide(raw);
        state.heatmapRowLabels = ParseHeatmapCategoryLabels(rowText,
            static_cast<size_t>(state.heatmapRows), L'R');
        state.heatmapColumnLabels = ParseHeatmapCategoryLabels(columnText,
            static_cast<size_t>(state.heatmapColumns), L'C');
    }
    // Gate D fields are optional for projects created before axis titles.
    const auto readOptionalAxisTitle = [&](LPCWSTR enabledKey, LPCWSTR textKey,
        int& enabled, std::wstring& text)
    {
        std::wstring ignored;
        if (!ReadStateInteger(edit, object, enabledKey, 0, 1, enabled, ignored)) enabled = 0;
        if (const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName, textKey))
            text = Utf8ToWide(raw);
        else
            text.clear();
    };
    readOptionalAxisTitle(L"X Axis Title Enabled", L"X Axis Title Text",
        state.xAxisTitleEnabled, state.xAxisTitleText);
    readOptionalAxisTitle(L"Y Axis Title Enabled", L"Y Axis Title Text",
        state.yAxisTitleEnabled, state.yAxisTitleText);
    const auto readOptionalAxisInt = [&](LPCWSTR key, int fallback, int& value) {
        std::wstring ignored; if (!ReadStateInteger(edit, object, key, 0, 1, value, ignored)) value = fallback;
    };
    const auto readOptionalAxisNumber = [&](LPCWSTR key, double lo, double hi,
        double fallback, double& value) {
        std::wstring ignored; if (!ReadStateNumber(edit, object, key, lo, hi, value, ignored)) value = fallback;
    };
    const auto readOptionalAxisColor = [&](LPCWSTR key, uint32_t fallback,
        uint32_t& value) {
        std::wstring ignored; if (!ReadStateColor(edit, object, key, value, ignored)) value = fallback;
    };
    const auto readOptionalAxisMode = [&](LPCWSTR key, int& value) {
        std::wstring ignored; if (!ReadStateSelect(edit, object, key,
            kAxisColorModeAliases, value, ignored)) value = 0;
    };
    const auto readOptionalAxisSelect = [&](LPCWSTR key, const auto& aliases,
        int fallback, int& value) {
        std::wstring ignored;
        if (!ReadStateSelect(edit, object, key, aliases, value, ignored))
            value = fallback;
    };
    readOptionalAxisInt(L"Show X Axis", 1, state.showXAxis);
    readOptionalAxisInt(L"Show Y Axis", 1, state.showYAxis);
    readOptionalAxisColor(L"Axis Color", 0x00FFFFFF, state.axisColor);
    readOptionalAxisNumber(L"Axis Width", .1, 10, 3, state.axisWidth);
    readOptionalAxisNumber(L"Axis Opacity", 0, 100, 100, state.axisOpacity);
    readOptionalAxisInt(L"Show X Axis Ticks", 1, state.showXAxisTicks);
    readOptionalAxisInt(L"Show Y Axis Ticks", 1, state.showYAxisTicks);
    readOptionalAxisNumber(L"Axis Tick Length", 0, 30, 10, state.axisTickLength);
    readOptionalAxisInt(L"Show X Axis Labels", 1, state.showXAxisLabels);
    readOptionalAxisInt(L"Show Y Axis Labels", 1, state.showYAxisLabels);
    readOptionalAxisNumber(L"Axis Label Size", 6, 72, 13, state.axisLabelSize);
    readOptionalAxisMode(L"Axis Label Color Mode", state.axisLabelColorMode);
    readOptionalAxisColor(L"Axis Label Color", 0x00FFFFFF, state.axisLabelColor);
    readOptionalAxisNumber(L"Axis Title Size", 6, 96, 15, state.axisTitleSize);
    readOptionalAxisMode(L"Axis Title Color Mode", state.axisTitleColorMode);
    readOptionalAxisColor(L"Axis Title Color", 0x00FFFFFF, state.axisTitleColor);
    readOptionalAxisSelect(L"X Axis Position", kXAxisPositionAliases, 0,
        state.xAxisPosition);
    readOptionalAxisSelect(L"Y Axis Position", kYAxisPositionAliases, 0,
        state.yAxisPosition);
    readOptionalAxisNumber(L"X Axis Custom Value", -1000000, 1000000, 0,
        state.xAxisCustomValue);
    readOptionalAxisNumber(L"Y Axis Custom Value", -1000000, 1000000, 0,
        state.yAxisCustomValue);
    readOptionalAxisSelect(L"Axis Title Position",
        kAxisTitlePositionAliases, 0, state.axisTitlePosition);
    const auto readOptionalStatisticInt = [&](LPCWSTR key, int lo, int hi, int fallback, int& value) { std::wstring ignored; if (!ReadStateInteger(edit, object, key, lo, hi, value, ignored)) value = fallback; };
    const auto readOptionalStatisticNumber = [&](LPCWSTR key, double lo, double hi, double fallback, double& value) { std::wstring ignored; if (!ReadStateNumber(edit, object, key, lo, hi, value, ignored)) value = fallback; };
    const auto readOptionalStatisticColor = [&](LPCWSTR key, uint32_t fallback, uint32_t& value) { std::wstring ignored; if (!ReadStateColor(edit, object, key, value, ignored)) value = fallback; };
    const auto readOptionalStatisticSelect = [&](LPCWSTR key, const auto& aliases, int fallback, int& value) { std::wstring ignored; if (!ReadStateSelect(edit, object, key, aliases, value, ignored)) value = fallback; };
    readOptionalStatisticInt(L"Mean Line Enabled",0,1,0,state.meanLineEnabled); readOptionalStatisticColor(L"Mean Line Color",0x00D9534F,state.meanLineColor); readOptionalStatisticNumber(L"Mean Line Width",.5,10,1.5,state.meanLineWidth); readOptionalStatisticNumber(L"Mean Line Opacity",0,100,100,state.meanLineOpacity); readOptionalStatisticInt(L"Above Below Mean Enabled",0,1,0,state.aboveBelowMeanEnabled); readOptionalStatisticColor(L"Above Mean Color",0x002E8B57,state.aboveMeanColor); readOptionalStatisticColor(L"Below Mean Color",0x00C0392B,state.belowMeanColor); readOptionalStatisticInt(L"Mean Difference Area Fill Enabled",0,1,0,state.meanDifferenceAreaFillEnabled); readOptionalStatisticNumber(L"Mean Area Opacity",0,100,30,state.meanAreaOpacity);
    readOptionalStatisticSelect(L"Mean Line Style", kReferenceLineStyleAliases, 0, state.meanLineStyle);
    readOptionalStatisticInt(L"Standard Deviation Band Enabled",0,1,0,state.sdBandEnabled); readOptionalStatisticSelect(L"Standard Deviation Mode", kStandardDeviationModeAliases, 0, state.sdMode); readOptionalStatisticNumber(L"Standard Deviation Multiplier",0,10,1.0,state.sdMultiplier); readOptionalStatisticColor(L"Standard Deviation Band Color",0x006C8EBF,state.sdBandColor); readOptionalStatisticNumber(L"Standard Deviation Band Opacity",0,100,30,state.sdBandOpacity); readOptionalStatisticInt(L"SD Boundary Lines Enabled",0,1,0,state.sdBoundaryLinesEnabled); readOptionalStatisticColor(L"SD Boundary Line Color",0x006C8EBF,state.sdBoundaryLineColor); readOptionalStatisticNumber(L"SD Boundary Line Width",.5,10,1.0,state.sdBoundaryLineWidth); readOptionalStatisticSelect(L"SD Boundary Line Style", kReferenceLineStyleAliases, 1, state.sdBoundaryLineStyle);
    readOptionalStatisticNumber(L"Distribution Extent",1,8,4,state.distributionExtent);
    readOptionalStatisticColor(L"Distribution Curve Color",0x002E73DB,state.distributionCurveColor); readOptionalStatisticNumber(L"Distribution Curve Width",.5,20,2.5,state.distributionCurveWidth);
    readOptionalStatisticInt(L"Distribution Baseline Enabled",0,1,1,state.distributionBaselineEnabled); readOptionalStatisticColor(L"Distribution Baseline Color",0x009EA8B5,state.distributionBaselineColor); readOptionalStatisticNumber(L"Distribution Baseline Width",.5,10,1.5,state.distributionBaselineWidth);
    readOptionalStatisticInt(L"Distribution Mean Line Enabled",0,1,1,state.distributionMeanEnabled); readOptionalStatisticColor(L"Distribution Mean Line Color",0x00F28C32,state.distributionMeanColor); readOptionalStatisticNumber(L"Distribution Mean Line Width",.5,10,1.5,state.distributionMeanWidth);
    readOptionalStatisticInt(L"Distribution Sigma Boundaries Enabled",0,1,1,state.distributionSigmaEnabled); readOptionalStatisticColor(L"Distribution Sigma Boundary Color",0x008994A3,state.distributionSigmaColor); readOptionalStatisticNumber(L"Distribution Sigma Boundary Width",.5,10,1,state.distributionSigmaWidth);
    readOptionalStatisticInt(L"Distribution Interval Fill Enabled",0,1,1,state.distributionFillEnabled); readOptionalStatisticColor(L"Distribution Interval Color",0x00478FE8,state.distributionFillColor); readOptionalStatisticNumber(L"Distribution Interval Opacity",0,100,24,state.distributionFillOpacity);
    readOptionalStatisticInt(L"Distribution Sigma Labels Enabled",0,1,1,state.distributionSigmaLabels); readOptionalStatisticInt(L"Distribution Percentage Labels Enabled",0,1,0,state.distributionPercentageLabels); readOptionalStatisticSelect(L"Distribution Percentage Display",kDistributionPercentageModeAliases,0,state.distributionPercentageMode);
    readOptionalStatisticSelect(L"Distribution Fit Mode",kDistributionFitModeAliases,0,state.distributionFitMode);
    readOptionalStatisticSelect(L"KDE Bandwidth Mode",kKdeBandwidthModeAliases,0,state.kdeBandwidthMode);
    readOptionalStatisticNumber(L"KDE Manual Bandwidth",.001,100000,1,state.kdeManualBandwidth);
    readOptionalStatisticInt(L"KDE Quantile Regions Enabled",0,1,1,state.kdeRegionsEnabled);
    readOptionalStatisticSelect(L"KDE Quantile Region",kKdeRegionAliases,0,state.kdeRegionSelection);
    readOptionalStatisticInt(L"KDE Quantile Boundaries Enabled",0,1,1,state.kdeBoundariesEnabled);
    readOptionalStatisticInt(L"KDE Quantile Labels Enabled",0,1,0,state.kdeLabelsEnabled);
    readOptionalStatisticColor(L"KDE Curve Color",0x00D1495B,state.kdeCurveColor);
    readOptionalStatisticNumber(L"KDE Curve Width",.5,20,2.5,state.kdeCurveWidth);
    readOptionalStatisticColor(L"KDE Region Color",0x00E07A8A,state.kdeRegionColor);
    readOptionalStatisticNumber(L"KDE Region Opacity",0,100,20,state.kdeRegionOpacity);
    readOptionalStatisticInt(L"Regression Enabled",0,1,0,state.regressionEnabled); readOptionalStatisticColor(L"Regression Color",0x008E44AD,state.regressionColor); readOptionalStatisticNumber(L"Regression Width",.5,10,1.5,state.regressionWidth); readOptionalStatisticNumber(L"Regression Opacity",0,100,100,state.regressionOpacity); readOptionalStatisticSelect(L"Regression Style", kReferenceLineStyleAliases, 0, state.regressionStyle);
    readOptionalStatisticInt(L"Show Regression Equation", 0, 1, 0,
        state.regressionFormulaEnabled);
    readOptionalStatisticInt(L"Show Regression R Squared", 0, 1, 0,
        state.regressionRSquaredEnabled);
    readOptionalStatisticInt(L"Regression Residual Band Enabled", 0, 1, 0,
        state.regressionResidualBandEnabled);
    readOptionalStatisticNumber(L"Regression Residual Threshold Multiplier",
        0, 10, 2, state.regressionResidualThresholdMultiplier);
    readOptionalStatisticColor(L"Regression Residual Band Color", 0x003498DB,
        state.regressionResidualBandColor);
    readOptionalStatisticNumber(L"Regression Residual Band Opacity", 0, 100,
        20, state.regressionResidualBandOpacity);
    readOptionalStatisticInt(L"Regression Residual Outlier Highlight Enabled",
        0, 1, 0, state.regressionResidualOutlierHighlightEnabled);
    readOptionalStatisticInt(L"Residual Lines Enabled",0,1,0,state.residualLinesEnabled); readOptionalStatisticColor(L"Residual Line Color",0x007F8C8D,state.residualLineColor); readOptionalStatisticNumber(L"Residual Line Width",.5,10,1.0,state.residualLineWidth); readOptionalStatisticNumber(L"Residual Line Opacity",0,100,70,state.residualLineOpacity); readOptionalStatisticSelect(L"Residual Line Style", kReferenceLineStyleAliases, 1, state.residualLineStyle);
    readOptionalStatisticSelect(L"Outlier Detection Mode", kOutlierDetectionAliases, 0, state.outlierDetectionMode); readOptionalStatisticNumber(L"IQR Threshold",.1,10,1.5,state.outlierIqrThreshold); readOptionalStatisticNumber(L"Z Threshold",.1,10,3,state.outlierZThreshold); readOptionalStatisticColor(L"Outlier Color",0x00E74C3C,state.outlierColor); readOptionalStatisticNumber(L"Outlier Size",1,30,8,state.outlierSize);
    readOptionalStatisticInt(L"Curve Enabled", 0, 1, 0, state.curveEnabled);
    readOptionalStatisticSelect(L"Curve Model", kCurveModelAliases, 0, state.curveModel);
    readOptionalStatisticSelect(L"Curve Fit Mode", kCurveFitModeAliases, 0,
        state.curveFitMode);
    readOptionalStatisticSelect(L"Polynomial Degree", kPolynomialDegreeAliases, 2,
        state.polynomialDegree);
    readOptionalStatisticInt(L"Moving Average Window", 2, 100, 3,
        state.movingAverageWindow);
    for (int index = 0; index < 6; ++index)
    {
        const std::wstring key = L"Manual Curve A" + std::to_wstring(index);
        readOptionalStatisticNumber(key.c_str(), -1000000000.0, 1000000000.0,
            index == 1 ? 1.0 : 0.0, state.manualCurveCoefficients[index]);
    }
    readOptionalStatisticColor(L"Curve Color", 0x008E44AD, state.curveColor);
    readOptionalStatisticNumber(L"Curve Width", .5, 20, 2, state.curveWidth);
    readOptionalStatisticNumber(L"Curve Opacity", 0, 100, 100, state.curveOpacity);
    readOptionalStatisticInt(L"Show Curve Equation", 0, 1, 0,
        state.showCurveEquation);
    readOptionalStatisticInt(L"Show Curve R Squared", 0, 1, 0,
        state.showCurveRSquared);
    readOptionalStatisticInt(L"Show Adjusted R Squared", 0, 1, 0,
        state.showAdjustedCurveRSquared);
    readOptionalStatisticSelect(L"Curve Info Position", kCurveInfoPositionAliases,
        1, state.curveInfoPosition);
    readOptionalStatisticNumber(L"Curve Info Size", 8, 48, 13,
        state.curveInfoSize);
    readOptionalStatisticInt(L"Function Plotting Enabled", 0, 1, 0,
        state.functionEnabled);
    int functionInputMode = 0;
    readOptionalStatisticSelect(L"Function Input Mode", kFunctionInputModeAliases,
        0, functionInputMode);
    state.functionInputMode = functionInputMode == 1 ? FunctionInputMode::Piecewise :
        functionInputMode == 2 ? FunctionInputMode::RelationSystem :
        FunctionInputMode::Expression;
    std::wstring persistedFunctionExpression = L"sin(x)";
    if (const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName,
            L"Function Expression"))
        persistedFunctionExpression = Utf8ToWide(raw);
    state.functionExpression = state.functionInputMode ==
        FunctionInputMode::RelationSystem ? L"sin(x)" :
        persistedFunctionExpression;
    state.piecewiseFunction = {};
    state.relationSystem = {};
    bool piecewiseLoaded = false;
    if (const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName,
            L"Piecewise Definition"))
        piecewiseLoaded = DeserializePiecewiseDefinition(Utf8ToWide(raw),
            state.piecewiseFunction);
    if (state.functionInputMode == FunctionInputMode::Piecewise && !piecewiseLoaded)
        state.functionInputMode = FunctionInputMode::Expression;
    if (state.functionInputMode == FunctionInputMode::RelationSystem)
    {
        Mathematics::RelationSystem loaded;
        if (Mathematics::DeserializeRelationSystem(
                persistedFunctionExpression, loaded))
            state.relationSystem = std::move(loaded);
        else state.functionInputMode = FunctionInputMode::Expression;
    }
    readOptionalStatisticNumber(L"Function X Min", -1000000, 1000000, -10,
        state.functionXMin);
    readOptionalStatisticNumber(L"Function X Max", -1000000, 1000000, 10,
        state.functionXMax);
    int functionViewportMode = static_cast<int>(FunctionViewportMode::DataOnly);
    readOptionalStatisticSelect(L"Function Viewport Mode",
        kFunctionViewportModeAliases, static_cast<int>(FunctionViewportMode::DataOnly),
        functionViewportMode);
    state.functionViewportMode = static_cast<FunctionViewportMode>(functionViewportMode);
    readOptionalStatisticNumber(L"Function Viewport Y Min", -1000000, 1000000,
        -10, state.functionViewportYMin);
    readOptionalStatisticNumber(L"Function Viewport Y Max", -1000000, 1000000,
        10, state.functionViewportYMax);
    int outputRangeEnabled = 0, outputHasMinimum = 1, outputMinimumInclusive = 1,
        outputHasMaximum = 1, outputMaximumInclusive = 1;
    readOptionalStatisticInt(L"Function Output Range Enabled", 0, 1, 0,
        outputRangeEnabled);
    readOptionalStatisticInt(L"Function Output Has Minimum", 0, 1, 1,
        outputHasMinimum);
    readOptionalStatisticNumber(L"Function Output Minimum", -1000000, 1000000,
        -10, state.functionOutputRange.minimum);
    readOptionalStatisticInt(L"Function Output Minimum Inclusive", 0, 1, 1,
        outputMinimumInclusive);
    readOptionalStatisticInt(L"Function Output Has Maximum", 0, 1, 1,
        outputHasMaximum);
    readOptionalStatisticNumber(L"Function Output Maximum", -1000000, 1000000,
        10, state.functionOutputRange.maximum);
    readOptionalStatisticInt(L"Function Output Maximum Inclusive", 0, 1, 1,
        outputMaximumInclusive);
    state.functionOutputRange.enabled = outputRangeEnabled != 0;
    state.functionOutputRange.hasMinimum = outputHasMinimum != 0;
    state.functionOutputRange.minimumInclusive = outputMinimumInclusive != 0;
    state.functionOutputRange.hasMaximum = outputHasMaximum != 0;
    state.functionOutputRange.maximumInclusive = outputMaximumInclusive != 0;
    readOptionalStatisticColor(L"Function Color", 0x0000A6A6, state.functionColor);
    readOptionalStatisticNumber(L"Function Width", .5, 20, 2, state.functionWidth);
    readOptionalStatisticNumber(L"Function Opacity", 0, 100, 100, state.functionOpacity);
    readOptionalStatisticInt(L"Show Asymptotes", 0, 1, 1, state.showAsymptotes);
    readOptionalStatisticColor(L"Asymptote Color", 0x00A0A0A0, state.asymptoteColor);
    readOptionalStatisticNumber(L"Asymptote Width", .5, 20, 1, state.asymptoteWidth);
    readOptionalStatisticNumber(L"Asymptote Opacity", 0, 100, 70, state.asymptoteOpacity);
    // Animation fields are optional for older objects. Missing or malformed
    // values use the FilterItems defaults and never abort the full read.
    const auto readOptionalAnimation = [&](LPCWSTR key, int minimum, int maximum, int fallback, int& value)
    {
        std::wstring ignoredStatus;
        if (!ReadStateInteger(edit, object, key, minimum, maximum, value, ignoredStatus)) value = fallback;
    };
    readOptionalAnimation(L"Animation Enabled", 0, 1, 0, state.animationEnabled);
    { std::wstring ignoredStatus; if (!ReadStateSelect(edit, object, L"Animation", kAnimationAliases, state.animationMode, ignoredStatus)) state.animationMode = 0; }
    if (state.animationMode != 0 && state.animationMode != 3 && state.animationMode != 4 && state.animationMode != 5 && state.animationMode != 7) state.animationMode = 0;
    readOptionalAnimation(L"Progress", 0, 100, 100, state.animationProgress);
    { int value = 0; readOptionalAnimation(L"Animation Start", 0, 100, 0, value); state.animationStartValue = static_cast<float>(value); }
    { int value = 100; readOptionalAnimation(L"Animation End", 0, 100, 100, value); state.animationEndValue = static_cast<float>(value); }
    {
        std::wstring ignoredStatus;
        if (!ReadStateNumber(edit, object, L"Animation Host Start",
                -1000000.0, 1000000.0, state.animationHostStart,
                ignoredStatus)) state.animationHostStart = 0.0;
    }
    {
        std::wstring ignoredStatus;
        if (!ReadStateNumber(edit, object, L"Animation Host End",
                -1000000.0, 1000000.0, state.animationHostEnd,
                ignoredStatus)) state.animationHostEnd = 100.0;
    }
    { std::wstring ignoredStatus; if (!ReadStateSelect(edit, object, L"Easing", kEasingAliases, state.animationEasing, ignoredStatus)) state.animationEasing = 0; }
    { std::wstring ignoredStatus; if (!ReadStateSelect(edit, object, L"Reveal Mode", kRevealModeAliases, state.animationRevealMode, ignoredStatus)) state.animationRevealMode = 0; }
    { std::wstring ignoredStatus; if (!ReadStateSelect(edit, object, L"Grow Mode", kGrowModeAliases, state.animationGrowMode, ignoredStatus)) state.animationGrowMode = 0; }
    context.succeeded = ValidateEditorState(state, context.status);
}

bool ReadEditorState(EditorState& outState, std::wstring& status)
{
    if (g_editHandle == nullptr) { status = L"Editing is unavailable"; return false; }
    EditorStateReadContext context;
    if (!g_editHandle->call_read_section_param(&context, ReadEditorStateCallback) || !context.succeeded) { status = context.status.empty() ? L"Failed to read editor state" : context.status; return false; }
    outState = context.state; status = L"Ready"; return true;
}

struct EditorStateWriteContext
{
    static constexpr size_t kFormattedValueCapacity = 192;

    const EditorState* state = nullptr;
    std::wstring status;
    bool succeeded = false;
    bool forceXDataRuntimeInvalidation = false;
    std::string values[kFormattedValueCapacity];
    size_t nextFormattedValue = 0;
    bool formattedValueOverflow = false;
    std::string overflowValue;
    std::optional<CompositeBoundedTransport::TransportSet> compositeTransport;
    std::array<std::string, 25> encodedCompositeTransport;
    std::optional<Workflow::GeneratedVisualFormalTransport::TransportSet>
        generatedVisualTransport;
    std::array<std::string, 12> encodedGeneratedVisualTransport;
    std::optional<Mathematics::FormalTransport::TransportSet>
        mathematicalAnimationTransport;
    std::array<std::string, 5> encodedMathematicalAnimationTransport;
    std::optional<Mathematics::FormalTransport::SequenceTransportSet>
        matrixSequenceTransport;
    std::array<std::string, 8> encodedMatrixSequenceTransport;
    std::optional<Mathematics::CalculationFormalTransport::TransportSet>
        matrixCalculationTransport;
    std::array<std::string, 9> encodedMatrixCalculationTransport;
    Workflow::FormalApplyFailureReason failureReason =
        Workflow::FormalApplyFailureReason::None;

};

// Heatmap adds its persisted presentation fields to the complete transaction.
// Gate C adds seven regression-presentation values to the complete transaction.
// The 192-slot buffer retains more than fifty slots of future margin.
constexpr size_t kCurrentMaximumEditorStateFormattedValues = 141;
static_assert(EditorStateWriteContext::kFormattedValueCapacity >=
    kCurrentMaximumEditorStateFormattedValues + 32);
constexpr wchar_t kEditorStateFormattedValueOverflowStatus[] =
    L"Editor state formatted-value capacity exceeded";

std::string* AllocateEditorStateFormattedValue(EditorStateWriteContext& context,
    LPCWSTR)
{
    const size_t index = context.nextFormattedValue;
    if (index < std::size(context.values))
    {
        ++context.nextFormattedValue;
        return &context.values[index];
    }

    context.formattedValueOverflow = true;
    context.overflowValue.clear();
    context.status = kEditorStateFormattedValueOverflowStatus;
    return nullptr;
}

bool HasEditorStateFormattedValueOverflow(const std::wstring& status)
{
    return status == kEditorStateFormattedValueOverflowStatus;
}

bool WriteStateItem(EDIT_SECTION* edit, OBJECT_HANDLE object, LPCWSTR key, const std::string& value, std::wstring& status)
{
    if (HasEditorStateFormattedValueOverflow(status)) return false;
    const bool wrote = edit->set_object_item_value(object, kBasicSEffectName, key, value.c_str());
    if (wrote) return true;
    status = L"Failed to update " + std::wstring(key); return false;
}

bool VerifyWrittenItem(EDIT_SECTION* edit, OBJECT_HANDLE object, LPCWSTR key, const std::string& expected, std::wstring& status)
{
    const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName, key);
    const std::string actual = raw == nullptr ? std::string() : std::string(raw);
    if (raw != nullptr && actual == expected) return true;
    status = L"Failed to confirm " + std::wstring(key);
    return false;
}

template<typename T>
bool VerifyWrittenCompositeDescriptor(EDIT_SECTION* edit, OBJECT_HANDLE object,
    LPCWSTR key, const T& expected, std::wstring& status)
{
    const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName, key);
    if (raw != nullptr && CompositeBoundedTransport::HostDataReadbackMatches(
            std::string_view(raw), expected)) return true;
    status = L"Failed to confirm " + std::wstring(key);
    return false;
}

template<typename T>
bool WriteCompositeDescriptor(EDIT_SECTION* edit, OBJECT_HANDLE object,
    LPCWSTR key, const T& value, EditorStateWriteContext& context,
    std::size_t& encodedIndex, std::size_t elementIndex,
    bool header = false)
{
    if (encodedIndex >= context.encodedCompositeTransport.size())
    {
        context.status = L"Composite transport descriptor count exceeded";
        return false;
    }
    auto& encoded = context.encodedCompositeTransport[encodedIndex++];
    encoded = CompositeBoundedTransport::EncodeHostDataHex(value);
    if (!WriteStateItem(edit, object, key, encoded, context.status))
    {
        context.failureReason = header
            ? Workflow::FormalApplyFailureReason::HeaderCommitFailed
            : Workflow::FormalApplyFailureReason::DescriptorWriteFailed;
        if (!header)
            context.status += L" (Composite element " +
                std::to_wstring(elementIndex + 1) + L")";
        return false;
    }
    if (!VerifyWrittenCompositeDescriptor(edit, object, key, value,
            context.status))
    {
        context.failureReason = header
            ? Workflow::FormalApplyFailureReason::HeaderCommitFailed
            : Workflow::FormalApplyFailureReason::DescriptorReadbackFailed;
        if (!header)
            context.status += L" (Composite element " +
                std::to_wstring(elementIndex + 1) + L")";
        return false;
    }
    return true;
}

bool WriteCompositeTransport(EDIT_SECTION* edit, OBJECT_HANDLE object,
    const CompositeBoundedTransport::TransportSet& transport,
    EditorStateWriteContext& context)
{
    std::size_t encodedIndex = 0;
    for (std::size_t index = 0;
         index < CompositeBoundedTransport::kMaximumElements; ++index)
    {
        // Atomic contract: every element payload is written and confirmed
        // before the single header commit marker is updated.
        if (!WriteCompositeDescriptor(edit, object,
                CompositeBoundedTransport::kPlacementItemNames[index],
                transport.placements[index], context, encodedIndex, index) ||
            !WriteCompositeDescriptor(edit, object,
                CompositeBoundedTransport::kDataItemNames[index],
                transport.data[index], context, encodedIndex, index) ||
            !WriteCompositeDescriptor(edit, object,
                CompositeBoundedTransport::kXDataItemNames[index],
                transport.xData[index], context, encodedIndex, index) ||
            !WriteCompositeDescriptor(edit, object,
                CompositeBoundedTransport::kPresentationItemNames[index],
                transport.presentation[index], context, encodedIndex, index) ||
            !WriteCompositeDescriptor(edit, object,
                CompositeBoundedTransport::kAnimationItemNames[index],
                transport.animation[index], context, encodedIndex, index) ||
            !WriteCompositeDescriptor(edit, object,
                CompositeBoundedTransport::kHeatmapItemNames[index],
                transport.heatmap[index], context, encodedIndex, index))
            return false;
    }
    if (!WriteCompositeDescriptor(edit, object,
            CompositeBoundedTransport::kHeaderItemName,
            transport.header, context, encodedIndex, 0, true)) return false;
    if (encodedIndex != context.encodedCompositeTransport.size())
    {
        context.status = L"Composite transport descriptor count mismatch";
        context.failureReason =
            Workflow::FormalApplyFailureReason::DescriptorEncodeFailed;
        return false;
    }
    return true;
}

template<typename T>
bool WriteGeneratedVisualDescriptor(EDIT_SECTION* edit, OBJECT_HANDLE object,
    LPCWSTR key, const T& value, EditorStateWriteContext& context,
    std::size_t& encodedIndex)
{
    if (encodedIndex >= context.encodedGeneratedVisualTransport.size())
    {
        context.status = L"Generated visual descriptor count exceeded";
        return false;
    }
    auto& encoded = context.encodedGeneratedVisualTransport[encodedIndex++];
    encoded = Workflow::GeneratedVisualFormalTransport::EncodeHostDataHex(value);
    if (!WriteStateItem(edit, object, key, encoded, context.status))
    {
        context.failureReason =
            Workflow::FormalApplyFailureReason::DescriptorWriteFailed;
        return false;
    }
    const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName,
        key);
    if (raw && Workflow::GeneratedVisualFormalTransport::HostDataReadbackMatches(
            std::string_view(raw), value)) return true;
    context.status = L"Failed to confirm " + std::wstring(key);
    context.failureReason =
        Workflow::FormalApplyFailureReason::DescriptorReadbackFailed;
    return false;
}

bool WriteGeneratedVisualTransport(EDIT_SECTION* edit, OBJECT_HANDLE object,
    const Workflow::GeneratedVisualFormalTransport::TransportSet& transport,
    EditorStateWriteContext& context)
{
    std::size_t encodedIndex = 0;
    for (std::size_t index = 0; index < transport.endpoints.size(); ++index)
        if (!WriteGeneratedVisualDescriptor(edit, object,
                Workflow::GeneratedVisualFormalTransport::
                    kEndpointItemNames[index],
                transport.endpoints[index], context, encodedIndex)) return false;
    for (std::size_t index = 0; index < transport.pointChunks.size(); ++index)
        if (!WriteGeneratedVisualDescriptor(edit, object,
                Workflow::GeneratedVisualFormalTransport::kPointItemNames[index],
                transport.pointChunks[index], context, encodedIndex)) return false;
    // Header is the only commit marker and is intentionally written last.
    if (!WriteGeneratedVisualDescriptor(edit, object,
            Workflow::GeneratedVisualFormalTransport::kHeaderItemName,
            transport.header, context, encodedIndex)) return false;
    if (encodedIndex != context.encodedGeneratedVisualTransport.size())
    {
        context.status = L"Generated visual descriptor count mismatch";
        return false;
    }
    return true;
}

template<typename T>
bool WriteMathematicalAnimationDescriptor(EDIT_SECTION* edit,
    OBJECT_HANDLE object, LPCWSTR key, const T& value,
    EditorStateWriteContext& context, std::size_t& encodedIndex)
{
    if (encodedIndex >=
        context.encodedMathematicalAnimationTransport.size())
    {
        context.status = L"Mathematical animation descriptor count exceeded";
        return false;
    }
    auto& encoded =
        context.encodedMathematicalAnimationTransport[encodedIndex++];
    encoded = EncodeHexData(value);
    if (!WriteStateItem(edit, object, key, encoded, context.status))
    {
        context.failureReason =
            Workflow::FormalApplyFailureReason::DescriptorWriteFailed;
        return false;
    }
    const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName,
        key);
    T readback{};
    if (raw && DecodeHexData(raw, readback) &&
        std::memcmp(&readback, &value, sizeof(T)) == 0) return true;
    context.status = L"Failed to confirm " + std::wstring(key);
    context.failureReason =
        Workflow::FormalApplyFailureReason::DescriptorReadbackFailed;
    return false;
}

bool WriteMathematicalAnimationTransport(EDIT_SECTION* edit,
    OBJECT_HANDLE object,
    const Mathematics::FormalTransport::TransportSet& transport,
    EditorStateWriteContext& context)
{
    std::size_t encodedIndex = 0;
    // Header carries the commit marker, so shared operand and matrix payloads
    // are committed and confirmed first.
    if (!WriteMathematicalAnimationDescriptor(edit, object,
            Mathematics::FormalTransport::kMatrixItemName,
            transport.matrix, context, encodedIndex) ||
        !WriteMathematicalAnimationDescriptor(edit, object,
            Mathematics::FormalTransport::kObjectItemName,
            transport.object, context, encodedIndex) ||
        !WriteMathematicalAnimationDescriptor(edit, object,
            Mathematics::FormalTransport::kExpressionItemName,
            transport.expressions, context, encodedIndex) ||
        !WriteMathematicalAnimationDescriptor(edit, object,
            Mathematics::FormalTransport::kSemanticItemName,
            transport.semantic, context, encodedIndex) ||
        !WriteMathematicalAnimationDescriptor(edit, object,
            Mathematics::FormalTransport::kHeaderItemName,
            transport.header, context, encodedIndex)) return false;
    if (encodedIndex !=
        context.encodedMathematicalAnimationTransport.size())
    {
        context.status = L"Mathematical animation descriptor count mismatch";
        return false;
    }
    return true;
}

template<typename T>
bool WriteMatrixSequenceDescriptor(EDIT_SECTION* edit, OBJECT_HANDLE object,
    LPCWSTR key, const T& value, EditorStateWriteContext& context,
    std::size_t& encodedIndex)
{
    if (encodedIndex >= context.encodedMatrixSequenceTransport.size())
    {
        context.status = L"Matrix sequence descriptor count exceeded";
        return false;
    }
    auto& encoded = context.encodedMatrixSequenceTransport[encodedIndex++];
    encoded = EncodeHexData(value);
    if (!WriteStateItem(edit, object, key, encoded, context.status))
    {
        context.failureReason =
            Workflow::FormalApplyFailureReason::DescriptorWriteFailed;
        return false;
    }
    const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName,
        key);
    T readback{};
    if (raw && DecodeHexData(raw, readback) &&
        std::memcmp(&readback, &value, sizeof(T)) == 0) return true;
    context.status = L"Failed to confirm " + std::wstring(key);
    context.failureReason =
        Workflow::FormalApplyFailureReason::DescriptorReadbackFailed;
    return false;
}

bool WriteMatrixSequenceTransport(EDIT_SECTION* edit, OBJECT_HANDLE object,
    const Mathematics::FormalTransport::SequenceTransportSet& transport,
    EditorStateWriteContext& context)
{
    std::size_t encodedIndex = 0;
    // The shared matrix payload was committed by the v2 writer. Sequence
    // chunks are confirmed before the v3 header commit marker is written.
    for (std::size_t index = 0; index < transport.chunks.size(); ++index)
        if (!WriteMatrixSequenceDescriptor(edit, object,
                Mathematics::FormalTransport::kSequenceChunkItemNames[index],
                transport.chunks[index], context, encodedIndex)) return false;
    for (std::size_t index = 0; index < transport.expressionChunks.size(); ++index)
        if (!WriteMatrixSequenceDescriptor(edit, object,
                Mathematics::FormalTransport::
                    kSequenceExpressionChunkItemNames[index],
                transport.expressionChunks[index], context,
                encodedIndex)) return false;
    if (!WriteMatrixSequenceDescriptor(edit, object,
            Mathematics::FormalTransport::kSemanticItemName,
            transport.semantic, context, encodedIndex)) return false;
    if (!WriteMatrixSequenceDescriptor(edit, object,
            Mathematics::FormalTransport::kSequenceHeaderItemName,
            transport.header, context, encodedIndex)) return false;
    if (encodedIndex != context.encodedMatrixSequenceTransport.size())
    {
        context.status = L"Matrix sequence descriptor count mismatch";
        return false;
    }
    return true;
}

template<typename T>
bool WriteMatrixCalculationDescriptor(EDIT_SECTION* edit,
    OBJECT_HANDLE object, LPCWSTR key, const T& value,
    EditorStateWriteContext& context, std::size_t& encodedIndex)
{
    if (encodedIndex >= context.encodedMatrixCalculationTransport.size())
    {
        context.status = L"Matrix calculation descriptor count exceeded";
        return false;
    }
    auto& encoded = context.encodedMatrixCalculationTransport[encodedIndex++];
    encoded = EncodeHexData(value);
    if (!WriteStateItem(edit, object, key, encoded, context.status))
    {
        context.failureReason =
            Workflow::FormalApplyFailureReason::DescriptorWriteFailed;
        return false;
    }
    const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName,
        key);
    T readback{};
    if (raw && DecodeHexData(raw, readback) &&
        std::memcmp(&readback, &value, sizeof(T)) == 0) return true;
    context.status = L"Failed to confirm " + std::wstring(key);
    context.failureReason =
        Workflow::FormalApplyFailureReason::DescriptorReadbackFailed;
    return false;
}

bool WriteMatrixCalculationTransport(EDIT_SECTION* edit,
    OBJECT_HANDLE object,
    const Mathematics::CalculationFormalTransport::TransportSet& transport,
    EditorStateWriteContext& context)
{
    std::size_t encodedIndex = 0;
    for (std::size_t index = 0;
        index < transport.scalarOperandChunks.size(); ++index)
        if (!WriteMatrixCalculationDescriptor(edit, object,
                Mathematics::CalculationFormalTransport::
                    kScalarOperandItemNames[index],
                transport.scalarOperandChunks[index], context, encodedIndex))
            return false;
    for (std::size_t index = 0; index < transport.parameterChunks.size(); ++index)
        if (!WriteMatrixCalculationDescriptor(edit, object,
                Mathematics::CalculationFormalTransport::
                    kParameterItemNames[index],
                transport.parameterChunks[index], context, encodedIndex))
            return false;
    for (std::size_t index = 0;
        index < transport.matrixOperandChunks.size(); ++index)
        if (!WriteMatrixCalculationDescriptor(edit, object,
                Mathematics::CalculationFormalTransport::
                    kMatrixOperandItemNames[index],
                transport.matrixOperandChunks[index], context, encodedIndex))
            return false;
    for (std::size_t index = 0; index < transport.chunks.size(); ++index)
        if (!WriteMatrixCalculationDescriptor(edit, object,
                Mathematics::CalculationFormalTransport::kChunkItemNames[index],
                transport.chunks[index], context, encodedIndex)) return false;
    if (!WriteMatrixCalculationDescriptor(edit, object,
            Mathematics::CalculationFormalTransport::kHeaderItemName,
            transport.header, context, encodedIndex)) return false;
    if (encodedIndex != context.encodedMatrixCalculationTransport.size())
    {
        context.status = L"Matrix calculation descriptor count mismatch";
        return false;
    }
    return true;
}

bool VerifyWrittenColorItem(EDIT_SECTION* edit, OBJECT_HANDLE object, LPCWSTR key, uint32_t expected, std::wstring& status)
{
    const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName, key);
    uint32_t actual = 0;
    const std::wstring rawValue = raw != nullptr ? Utf8ToWide(raw) : std::wstring{};
    wchar_t audit[256]{};
    swprintf_s(audit, L"PR23_COLOR_READBACK item=%ls expected=#%06X raw=%ls parsed=#%06X", key,
        expected & 0x00FFFFFF, rawValue.c_str(), actual);
    if (raw != nullptr && ColorCodec::ParseHostColorRRGGBB(rawValue, actual) && actual == expected)
    {
        swprintf_s(audit, L"PR23_COLOR_READBACK seq=%llu item=%ls expected=#%06X raw=%ls parsed=#%06X match=1",
            static_cast<unsigned long long>(g_activeApplySequence), key, expected & 0x00FFFFFF, rawValue.c_str(), actual & 0x00FFFFFF);
        WritePr23RuntimeAudit(audit);
        return true;
    }
    swprintf_s(audit, L"PR23_COLOR_READBACK seq=%llu item=%ls expected=#%06X raw=%ls parsed=#%06X match=0",
        static_cast<unsigned long long>(g_activeApplySequence), key, expected & 0x00FFFFFF, rawValue.c_str(), actual & 0x00FFFFFF);
    WritePr23RuntimeAudit(audit);
    status = L"Failed to confirm " + std::wstring(key);
    return false;
}

bool WriteColorItem(EDIT_SECTION* edit, OBJECT_HANDLE object, LPCWSTR key, uint32_t color, std::wstring& status)
{
    return WriteStateItem(edit, object, key, ColorCodec::FormatHostColorRRGGBB(color), status) &&
        VerifyWrittenColorItem(edit, object, key, color, status);
}

bool VerifyWrittenAnimationCurve(EDIT_SECTION* edit, OBJECT_HANDLE object, const SerializedAnimationCurve& expectedCurve, std::wstring& status)
{
    const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName, L"Animation Curve Data");
    SerializedAnimationCurve readbackCurve{};
    const bool decoded = raw != nullptr && DecodeHexData(raw, readbackCurve);
    const bool validCurve = decoded && IsValidAnimationCurve(readbackCurve);
    const int binaryCompareResult = validCurve ? std::memcmp(&readbackCurve, &expectedCurve, sizeof(SerializedAnimationCurve)) : -1;
    const bool confirmed = raw != nullptr && decoded && validCurve && binaryCompareResult == 0;
    if (confirmed) return true;
    status = L"Failed to confirm Animation Curve Data";
    return false;
}

bool VerifyWrittenXData(EDIT_SECTION* edit, OBJECT_HANDLE object, const XData::SerializedXData100& expected, std::wstring& status)
{
    const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName, kXDataItemName);
    XData::SerializedXData100 actual{};
    if (raw != nullptr && DecodeHexData(raw, actual) && XData::IsValidStorage(actual) &&
        std::memcmp(&actual, &expected, sizeof(expected)) == 0) return true;
    status = L"Failed to confirm X Data";
    return false;
}

bool VerifyWrittenChartSegmentTopology(EDIT_SECTION* edit, OBJECT_HANDLE object,
    const ChartSegmentTopology::Storage& expected, std::wstring& status)
{
    const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName,
        ChartSegmentTopology::kHostItemName);
    ChartSegmentTopology::Storage actual{};
    if (raw != nullptr && DecodeHexData(raw, actual) &&
        ChartSegmentTopology::IsValid(actual) &&
        std::memcmp(&actual, &expected, sizeof(expected)) == 0) return true;
    status = L"Failed to confirm Chart Segment Topology";
    return false;
}

void WriteEditorStateCallback(void* parameter, EDIT_SECTION* edit)
{
    auto& context = *static_cast<EditorStateWriteContext*>(parameter);
    const OBJECT_HANDLE object = GetSelectedBasicSObject(edit, context.status);
    if (object == nullptr) return;
    const EditorState& state = *context.state;
    {
        wchar_t audit[256]{};
        swprintf_s(audit, L"PR23_COLOR_WRITE seq=%llu mean=#%06X above=#%06X below=#%06X",
            static_cast<unsigned long long>(g_activeApplySequence), state.meanLineColor & 0x00FFFFFF,
            state.aboveMeanColor & 0x00FFFFFF, state.belowMeanColor & 0x00FFFFFF);
        WritePr23RuntimeAudit(audit);
    }
    SerializedDataset100 dataset{};
    dataset.version = 3;
    dataset.count = static_cast<uint32_t>(state.data.size());
    dataset.colorMode = static_cast<uint32_t>(state.colorRule.mode); dataset.unifiedColor = state.colorRule.unifiedColor; dataset.palette = state.colorRule.palette; dataset.gradientStartColor = state.colorRule.gradientStartColor; dataset.gradientEndColor = state.colorRule.gradientEndColor;
    dataset.opacityMode = static_cast<uint32_t>(state.opacityRule.mode); dataset.unifiedOpacity = static_cast<uint32_t>(state.opacityRule.unifiedOpacity); dataset.indexStartOpacity = static_cast<uint32_t>(state.opacityRule.indexStartOpacity); dataset.indexEndOpacity = static_cast<uint32_t>(state.opacityRule.indexEndOpacity); dataset.valueMinOpacity = static_cast<uint32_t>(state.opacityRule.valueMinOpacity); dataset.valueMaxOpacity = static_cast<uint32_t>(state.opacityRule.valueMaxOpacity); dataset.centerOpacity = static_cast<uint32_t>(state.opacityRule.centerOpacity); dataset.edgeOpacity = static_cast<uint32_t>(state.opacityRule.edgeOpacity);
    for (size_t index = 0; index < state.data.size(); ++index) dataset.points[index] = { state.data[index].value, ColorRules::PackColorOpacity(state.data[index].color, state.data[index].opacity) };
    context.values[19] = EncodeDynamicData(dataset);
    context.values[20] = EncodeHexData(state.animationCurve);
    XData::SerializedXData100 xStorage{};
    xStorage.count = static_cast<uint32_t>(state.data.size());
    for (size_t index = 0; index < XData::kCapacity; ++index) xStorage.values[index] = state.xData.values[index];
    context.values[95] = EncodeHexData(xStorage);
    const ChartSegmentTopology::Storage segmentTopology =
        ChartSegmentTopology::Build(state.data.size(),
            state.datasetSegmentStarts);
    const std::string encodedSegmentTopology = EncodeHexData(segmentTopology);
    const auto assignValueSlot = [&](LPCWSTR kind,
        std::string value) -> const std::string&
    {
        std::string* slot = AllocateEditorStateFormattedValue(context, kind);
        if (slot == nullptr)
        {
            return context.overflowValue;
        }
        *slot = std::move(value);
        return *slot;
    };
    const auto integer = [&](int value) -> const std::string&
    {
        return assignValueSlot(L"integer", std::to_string(value));
    };
    const auto number = [&](double value) -> const std::string&
    {
        return assignValueSlot(L"number", std::to_string(value));
    };
    const auto select = [&](const SelectAlias* aliases, size_t count, int value) -> const std::string&
    {
        for (size_t index = 0; index < count; ++index)
        {
            if (aliases[index].value == value)
            {
                return assignValueSlot(L"select", aliases[index].text);
            }
        }
        return assignValueSlot(L"select-missing", {});
    };
    const std::string& typeValue = select(kChartTypeAliases, std::size(kChartTypeAliases), state.chartType);
    const std::string& widthValue = integer(state.width);
    const std::string& heightValue = integer(state.height);
    const std::string& xModeValue = select(kDataXModeAliases, std::size(kDataXModeAliases), static_cast<int>(state.xData.mode));
    const std::string& valueModeValue = select(kValueModeAliases, std::size(kValueModeAliases),
        DataTransform::ValueModeToHostValue(state.valueMode));
    if (typeValue.empty() || xModeValue.empty() || valueModeValue.empty() ||
        !WriteStateItem(edit, object, kDynamicDataItemName, context.values[19], context.status)) return;
    if (context.forceXDataRuntimeInvalidation)
    {
        // AviUtl2 persists FILTER_ITEM_DATA immediately, but an X-Data-only
        // mutation does not invalidate the formal filter result.  Reuse the
        // documented SELECT-item invalidation inside this same edit/Undo
        // transaction; the callback is synchronous, so no intermediate mode
        // escapes and the final Host state remains Explicit X.
        const std::string& ordinalMode = select(kDataXModeAliases,
            std::size(kDataXModeAliases), static_cast<int>(XData::Mode::Ordinal));
        if (ordinalMode.empty() ||
            !WriteStateItem(edit, object, kDataXModeItemName, ordinalMode, context.status)) return;
    }
    if (!WriteStateItem(edit, object, kXDataItemName, context.values[95], context.status) ||
        !VerifyWrittenXData(edit, object, xStorage, context.status) ||
        !WriteStateItem(edit, object, ChartSegmentTopology::kHostItemName,
            encodedSegmentTopology, context.status) ||
        !VerifyWrittenChartSegmentTopology(edit, object, segmentTopology,
            context.status) ||
        !WriteStateItem(edit, object, kDataXModeItemName, xModeValue, context.status) ||
        !VerifyWrittenItem(edit, object, kDataXModeItemName, xModeValue, context.status) ||
        !WriteStateItem(edit, object, kValueModeItemName, valueModeValue, context.status) ||
        !VerifyWrittenItem(edit, object, kValueModeItemName, valueModeValue, context.status)) return;
    const bool curveDirty = std::memcmp(&state.animationCurve, &g_editingState.animationCurve, sizeof(SerializedAnimationCurve)) != 0;
    if (curveDirty)
    {
        if (!WriteStateItem(edit, object, L"Animation Curve Data", context.values[20], context.status) ||
            !VerifyWrittenAnimationCurve(edit, object, state.animationCurve, context.status)) return;
    }
    if (!WriteStateItem(edit, object, kTypeItemName, typeValue, context.status) ||
        !VerifyWrittenItem(edit, object, kTypeItemName, typeValue, context.status) ||
        !WriteStateItem(edit, object, kWidthItemName, widthValue, context.status) ||
        !VerifyWrittenItem(edit, object, kWidthItemName, widthValue, context.status) ||
        !WriteStateItem(edit, object, kHeightItemName, heightValue, context.status) ||
        !VerifyWrittenItem(edit, object, kHeightItemName, heightValue, context.status)) return;
    if (!WriteStateItem(edit, object, L"Border Thickness", number(state.borderThickness), context.status) || !WriteStateItem(edit, object, L"Border Opacity", number(state.borderOpacity), context.status)) return;
    const std::string& backgroundEnabled = integer(state.backgroundImageEnabled);
    const std::string backgroundPath = WideToUtf8(state.backgroundImagePath);
    const std::string& backgroundFit = select(kBackgroundImageFitAliases,
        std::size(kBackgroundImageFitAliases),
        static_cast<int>(state.backgroundImageFitMode));
    const std::string& backgroundOpacity = number(state.backgroundImageOpacity);
    const std::string& backgroundScale = number(state.backgroundImageScale);
    if (!WriteStateItem(edit, object, L"Background Image Enabled", backgroundEnabled, context.status) ||
        !WriteStateItem(edit, object, L"Background Image Path", backgroundPath, context.status) ||
        !WriteStateItem(edit, object, L"Background Image Fit Mode", backgroundFit, context.status) ||
        !WriteStateItem(edit, object, L"Background Image Opacity", backgroundOpacity, context.status) ||
        !WriteStateItem(edit, object, L"Background Image Scale", backgroundScale, context.status))
        return;
    if (!WriteStateItem(edit, object, L"X Axis Title Enabled", integer(state.xAxisTitleEnabled), context.status) ||
        !WriteStateItem(edit, object, L"X Axis Title Text", WideToUtf8(state.xAxisTitleText), context.status) ||
        !WriteStateItem(edit, object, L"Y Axis Title Enabled", integer(state.yAxisTitleEnabled), context.status) ||
        !WriteStateItem(edit, object, L"Y Axis Title Text", WideToUtf8(state.yAxisTitleText), context.status)) return;
    if (!WriteStateItem(edit, object, L"Show X Axis", integer(state.showXAxis), context.status) ||
        !WriteStateItem(edit, object, L"Show Y Axis", integer(state.showYAxis), context.status) ||
        !WriteColorItem(edit, object, L"Axis Color", state.axisColor, context.status) ||
        !WriteStateItem(edit, object, L"Axis Width", number(state.axisWidth), context.status) ||
        !WriteStateItem(edit, object, L"Axis Opacity", number(state.axisOpacity), context.status) ||
        !WriteStateItem(edit, object, L"Show X Axis Ticks", integer(state.showXAxisTicks), context.status) ||
        !WriteStateItem(edit, object, L"Show Y Axis Ticks", integer(state.showYAxisTicks), context.status) ||
        !WriteStateItem(edit, object, L"Axis Tick Length", number(state.axisTickLength), context.status) ||
        !WriteStateItem(edit, object, L"Show X Axis Labels", integer(state.showXAxisLabels), context.status) ||
        !WriteStateItem(edit, object, L"Show Y Axis Labels", integer(state.showYAxisLabels), context.status) ||
        !WriteStateItem(edit, object, L"Axis Label Size", number(state.axisLabelSize), context.status) ||
        !WriteStateItem(edit, object, L"Axis Label Color Mode", select(kAxisColorModeAliases, std::size(kAxisColorModeAliases), state.axisLabelColorMode), context.status) ||
        !WriteColorItem(edit, object, L"Axis Label Color", state.axisLabelColor, context.status) ||
        !WriteStateItem(edit, object, L"Axis Title Size", number(state.axisTitleSize), context.status) ||
        !WriteStateItem(edit, object, L"Axis Title Color Mode", select(kAxisColorModeAliases, std::size(kAxisColorModeAliases), state.axisTitleColorMode), context.status) ||
        !WriteColorItem(edit, object, L"Axis Title Color", state.axisTitleColor, context.status) ||
        !WriteStateItem(edit, object, L"X Axis Position", select(
            kXAxisPositionAliases, std::size(kXAxisPositionAliases),
            state.xAxisPosition), context.status) ||
        !WriteStateItem(edit, object, L"Y Axis Position", select(
            kYAxisPositionAliases, std::size(kYAxisPositionAliases),
            state.yAxisPosition), context.status) ||
        !WriteStateItem(edit, object, L"X Axis Custom Value",
            number(state.xAxisCustomValue), context.status) ||
        !WriteStateItem(edit, object, L"Y Axis Custom Value",
            number(state.yAxisCustomValue), context.status) ||
        !WriteStateItem(edit, object, L"Axis Title Position", select(
            kAxisTitlePositionAliases, std::size(kAxisTitlePositionAliases),
            state.axisTitlePosition), context.status)) return;
    const int mask = ChartMaskFromType(state.chartType);
    if ((mask & kChartCartesian) && (!WriteStateItem(edit, object, L"Rows", number(state.rows), context.status) || !WriteStateItem(edit, object, L"Columns", number(state.columns), context.status))) return;
    if (mask == kChartBar)
    {
        const std::string& baselineMode = select(kBarBaselineModeAliases, std::size(kBarBaselineModeAliases), BarPresentation::BaselineModeToHostValue(state.barBaselineMode));
        const std::string& colorMode = select(kBarColorModeAliases, std::size(kBarColorModeAliases), BarPresentation::BarColorModeToHostValue(state.barColorMode));
        if (baselineMode.empty() || colorMode.empty() ||
            !WriteStateItem(edit, object, L"Spacing", number(state.spacing), context.status) ||
            !WriteStateItem(edit, object, L"Bar Baseline Mode", baselineMode, context.status) ||
            !WriteStateItem(edit, object, L"Custom Bar Baseline", number(state.customBarBaseline), context.status) ||
            !WriteStateItem(edit, object, L"Bar Color Mode", colorMode, context.status) ||
            !WriteColorItem(edit, object, L"Positive Bar Color", state.positiveBarColor, context.status) ||
            !WriteColorItem(edit, object, L"Negative Bar Color", state.negativeBarColor, context.status)) return;
    }
    if (mask == kChartLine && (!WriteStateItem(edit, object, L"Style", select(kLineStyleAliases, std::size(kLineStyleAliases), state.lineStyle), context.status) || !WriteStateItem(edit, object, L"Shape", select(kMarkerShapeAliases, std::size(kMarkerShapeAliases), state.markerShape), context.status) || !WriteStateItem(edit, object, L"Size", integer(state.markerSize), context.status))) return;
    if (mask == kChartScatter && (!WriteStateItem(edit, object, L"Shape", select(kMarkerShapeAliases, std::size(kMarkerShapeAliases), state.markerShape), context.status) || !WriteStateItem(edit, object, L"Size", integer(state.markerSize), context.status))) return;
    if (mask == kChartPolar && (!WriteStateItem(edit, object, L"Polar Style", select(kPolarStyleAliases, std::size(kPolarStyleAliases), state.polarStyle), context.status) || !WriteStateItem(edit, object, L"Slice Border", integer(state.sliceBorder), context.status) || !WriteStateItem(edit, object, L"Border Width", number(state.borderWidth), context.status) || !WriteStateItem(edit, object, L"Start Angle", number(state.startAngle), context.status) || !WriteStateItem(edit, object, L"Direction", select(kDirectionAliases, std::size(kDirectionAliases), state.direction), context.status) || !WriteStateItem(edit, object, L"Inner Radius", integer(state.innerRadius), context.status))) return;
    if (mask == kChartBoxPlot && (!WriteStateItem(edit, object, L"Box Orientation", select(kBoxOrientationAliases, std::size(kBoxOrientationAliases), state.boxOrientation), context.status) || !WriteStateItem(edit, object, L"Whisker Mode", select(kBoxWhiskerModeAliases, std::size(kBoxWhiskerModeAliases), state.boxWhiskerMode), context.status) || !WriteStateItem(edit, object, L"Box Width", number(state.boxWidth), context.status) || !WriteColorItem(edit, object, L"Box Fill Color", state.boxFillColor, context.status) || !WriteStateItem(edit, object, L"Box Fill Opacity", number(state.boxFillOpacity), context.status) || !WriteColorItem(edit, object, L"Box Border Color", state.boxBorderColor, context.status) || !WriteStateItem(edit, object, L"Box Border Width", number(state.boxBorderWidth), context.status) || !WriteColorItem(edit, object, L"Median Color", state.boxMedianColor, context.status) || !WriteStateItem(edit, object, L"Median Width", number(state.boxMedianWidth), context.status) || !WriteColorItem(edit, object, L"Whisker Color", state.boxWhiskerColor, context.status) || !WriteStateItem(edit, object, L"Whisker Width", number(state.boxWhiskerWidth), context.status) || !WriteStateItem(edit, object, L"Whisker Cap Size", number(state.boxWhiskerCapSize), context.status))) return;
    if (mask == kChartHeatmap)
    {
        const auto materialized = MaterializeEditorHeatmap(state);
        if (!materialized.valid)
        { context.status = L"Invalid Heatmap matrix capacity"; return; }
        const std::string rowLabels = WideToUtf8(
            SerializeHeatmapCategoryLabels(state.heatmapRowLabels));
        const std::string columnLabels = WideToUtf8(
            SerializeHeatmapCategoryLabels(state.heatmapColumnLabels));
        if (!WriteStateItem(edit, object, L"Heatmap Rows", integer(
                static_cast<int>(materialized.rows)), context.status) ||
            !WriteStateItem(edit, object, L"Heatmap Columns", integer(state.heatmapColumns), context.status) ||
            !WriteColorItem(edit, object, L"Heatmap Low Color", state.heatmapLowColor, context.status) ||
            !WriteColorItem(edit, object, L"Heatmap High Color", state.heatmapHighColor, context.status) ||
            !WriteStateItem(edit, object, L"Heatmap Cell Spacing", number(state.heatmapCellSpacing), context.status) ||
            !WriteStateItem(edit, object, L"Heatmap Default Value", number(state.heatmapDefaultValue), context.status) ||
            !WriteStateItem(edit, object, L"Heatmap Reveal Pattern", select(
                kHeatmapRevealPatternAliases, std::size(kHeatmapRevealPatternAliases),
                state.heatmapRevealPattern), context.status) ||
            !WriteStateItem(edit, object, L"Heatmap Reveal Timing", select(
                kHeatmapRevealTimingAliases, std::size(kHeatmapRevealTimingAliases),
                state.heatmapRevealTiming), context.status) ||
            !WriteStateItem(edit, object, L"Heatmap Value Labels Enabled", integer(state.heatmapValueLabelsEnabled), context.status) ||
            !WriteColorItem(edit, object, L"Heatmap Value Label Color", state.heatmapValueLabelColor, context.status) ||
            !WriteStateItem(edit, object, L"Heatmap Value Label Size", number(state.heatmapValueLabelSize), context.status) ||
            !WriteStateItem(edit, object, L"Heatmap Category Labels Enabled", integer(state.heatmapCategoryLabelsEnabled), context.status) ||
            !WriteStateItem(edit, object, L"Heatmap Legend Enabled", integer(state.heatmapLegendEnabled), context.status) ||
            !WriteStateItem(edit, object, L"Heatmap Row Labels", rowLabels, context.status) ||
            !WriteStateItem(edit, object, L"Heatmap Column Labels", columnLabels, context.status) ||
            !WriteStateItem(edit, object, L"Heatmap Label Timing", select(
                kHeatmapLabelTimingAliases, std::size(kHeatmapLabelTimingAliases),
                state.heatmapLabelTiming), context.status)) return;
    }
    if (!WriteStateItem(edit, object, L"Mean Line Enabled", integer(state.meanLineEnabled), context.status) || !WriteColorItem(edit, object, L"Mean Line Color", state.meanLineColor, context.status) || !WriteStateItem(edit, object, L"Mean Line Width", number(state.meanLineWidth), context.status) || !WriteStateItem(edit, object, L"Mean Line Opacity", number(state.meanLineOpacity), context.status) || !WriteStateItem(edit, object, L"Mean Line Style", select(kReferenceLineStyleAliases, std::size(kReferenceLineStyleAliases), state.meanLineStyle), context.status) || !WriteStateItem(edit, object, L"Above Below Mean Enabled", integer(state.aboveBelowMeanEnabled), context.status) || !WriteColorItem(edit, object, L"Above Mean Color", state.aboveMeanColor, context.status) || !WriteColorItem(edit, object, L"Below Mean Color", state.belowMeanColor, context.status) || !WriteStateItem(edit, object, L"Mean Difference Area Fill Enabled", integer(state.meanDifferenceAreaFillEnabled), context.status) || !WriteStateItem(edit, object, L"Mean Area Opacity", number(state.meanAreaOpacity), context.status) || !WriteStateItem(edit, object, L"Regression Enabled", integer(state.regressionEnabled), context.status) || !WriteColorItem(edit, object, L"Regression Color", state.regressionColor, context.status) || !WriteStateItem(edit, object, L"Regression Width", number(state.regressionWidth), context.status) || !WriteStateItem(edit, object, L"Regression Opacity", number(state.regressionOpacity), context.status) || !WriteStateItem(edit, object, L"Regression Style", select(kReferenceLineStyleAliases, std::size(kReferenceLineStyleAliases), state.regressionStyle), context.status) || !WriteStateItem(edit, object, L"Residual Lines Enabled", integer(state.residualLinesEnabled), context.status) || !WriteColorItem(edit, object, L"Residual Line Color", state.residualLineColor, context.status) || !WriteStateItem(edit, object, L"Residual Line Width", number(state.residualLineWidth), context.status) || !WriteStateItem(edit, object, L"Residual Line Opacity", number(state.residualLineOpacity), context.status) || !WriteStateItem(edit, object, L"Residual Line Style", select(kReferenceLineStyleAliases, std::size(kReferenceLineStyleAliases), state.residualLineStyle), context.status) || !WriteStateItem(edit, object, L"Outlier Detection Mode", select(kOutlierDetectionAliases, std::size(kOutlierDetectionAliases), state.outlierDetectionMode), context.status) || !WriteStateItem(edit, object, L"IQR Threshold", number(state.outlierIqrThreshold), context.status) || !WriteStateItem(edit, object, L"Z Threshold", number(state.outlierZThreshold), context.status) || !WriteColorItem(edit, object, L"Outlier Color", state.outlierColor, context.status) || !WriteStateItem(edit, object, L"Outlier Size", number(state.outlierSize), context.status)) return;
    if (!WriteStateItem(edit, object, L"Show Regression Equation",
            integer(state.regressionFormulaEnabled), context.status) ||
        !WriteStateItem(edit, object, L"Show Regression R Squared",
            integer(state.regressionRSquaredEnabled), context.status) ||
        !WriteStateItem(edit, object, L"Regression Residual Band Enabled",
            integer(state.regressionResidualBandEnabled), context.status) ||
        !WriteStateItem(edit, object, L"Regression Residual Threshold Multiplier",
            number(state.regressionResidualThresholdMultiplier), context.status) ||
        !WriteColorItem(edit, object, L"Regression Residual Band Color",
            state.regressionResidualBandColor, context.status) ||
        !WriteStateItem(edit, object, L"Regression Residual Band Opacity",
            number(state.regressionResidualBandOpacity), context.status) ||
        !WriteStateItem(edit, object,
            L"Regression Residual Outlier Highlight Enabled",
            integer(state.regressionResidualOutlierHighlightEnabled),
            context.status)) return;
    if (!WriteStateItem(edit, object, L"Standard Deviation Band Enabled", integer(state.sdBandEnabled), context.status) ||
        !WriteStateItem(edit, object, L"Standard Deviation Mode", select(kStandardDeviationModeAliases, std::size(kStandardDeviationModeAliases), state.sdMode), context.status) ||
        !WriteStateItem(edit, object, L"Standard Deviation Multiplier", number(state.sdMultiplier), context.status) ||
        !WriteColorItem(edit, object, L"Standard Deviation Band Color", state.sdBandColor, context.status) ||
        !WriteStateItem(edit, object, L"Standard Deviation Band Opacity", number(state.sdBandOpacity), context.status) ||
        !WriteStateItem(edit, object, L"SD Boundary Lines Enabled", integer(state.sdBoundaryLinesEnabled), context.status) ||
        !WriteColorItem(edit, object, L"SD Boundary Line Color", state.sdBoundaryLineColor, context.status) ||
        !WriteStateItem(edit, object, L"SD Boundary Line Width", number(state.sdBoundaryLineWidth), context.status) ||
        !WriteStateItem(edit, object, L"SD Boundary Line Style", select(kReferenceLineStyleAliases, std::size(kReferenceLineStyleAliases), state.sdBoundaryLineStyle), context.status)) return;
    if (!WriteStateItem(edit, object, L"Distribution Extent", number(state.distributionExtent), context.status) ||
        !WriteColorItem(edit, object, L"Distribution Curve Color", state.distributionCurveColor, context.status) ||
        !WriteStateItem(edit, object, L"Distribution Curve Width", number(state.distributionCurveWidth), context.status) ||
        !WriteStateItem(edit, object, L"Distribution Baseline Enabled", integer(state.distributionBaselineEnabled), context.status) ||
        !WriteColorItem(edit, object, L"Distribution Baseline Color", state.distributionBaselineColor, context.status) ||
        !WriteStateItem(edit, object, L"Distribution Baseline Width", number(state.distributionBaselineWidth), context.status) ||
        !WriteStateItem(edit, object, L"Distribution Mean Line Enabled", integer(state.distributionMeanEnabled), context.status) ||
        !WriteColorItem(edit, object, L"Distribution Mean Line Color", state.distributionMeanColor, context.status) ||
        !WriteStateItem(edit, object, L"Distribution Mean Line Width", number(state.distributionMeanWidth), context.status) ||
        !WriteStateItem(edit, object, L"Distribution Sigma Boundaries Enabled", integer(state.distributionSigmaEnabled), context.status) ||
        !WriteColorItem(edit, object, L"Distribution Sigma Boundary Color", state.distributionSigmaColor, context.status) ||
        !WriteStateItem(edit, object, L"Distribution Sigma Boundary Width", number(state.distributionSigmaWidth), context.status) ||
        !WriteStateItem(edit, object, L"Distribution Interval Fill Enabled", integer(state.distributionFillEnabled), context.status) ||
        !WriteColorItem(edit, object, L"Distribution Interval Color", state.distributionFillColor, context.status) ||
        !WriteStateItem(edit, object, L"Distribution Interval Opacity", number(state.distributionFillOpacity), context.status) ||
        !WriteStateItem(edit, object, L"Distribution Sigma Labels Enabled", integer(state.distributionSigmaLabels), context.status) ||
        !WriteStateItem(edit, object, L"Distribution Percentage Labels Enabled", integer(state.distributionPercentageLabels), context.status) ||
        !WriteStateItem(edit, object, L"Distribution Percentage Display", select(kDistributionPercentageModeAliases, std::size(kDistributionPercentageModeAliases), state.distributionPercentageMode), context.status) ||
        !WriteStateItem(edit, object, L"Distribution Fit Mode", select(kDistributionFitModeAliases, std::size(kDistributionFitModeAliases), state.distributionFitMode), context.status) ||
        !WriteStateItem(edit, object, L"KDE Bandwidth Mode", select(kKdeBandwidthModeAliases, std::size(kKdeBandwidthModeAliases), state.kdeBandwidthMode), context.status) ||
        !WriteStateItem(edit, object, L"KDE Manual Bandwidth", number(state.kdeManualBandwidth), context.status) ||
        !WriteStateItem(edit, object, L"KDE Quantile Regions Enabled", integer(state.kdeRegionsEnabled), context.status) ||
        !WriteStateItem(edit, object, L"KDE Quantile Region", select(kKdeRegionAliases, std::size(kKdeRegionAliases), state.kdeRegionSelection), context.status) ||
        !WriteStateItem(edit, object, L"KDE Quantile Boundaries Enabled", integer(state.kdeBoundariesEnabled), context.status) ||
        !WriteStateItem(edit, object, L"KDE Quantile Labels Enabled", integer(state.kdeLabelsEnabled), context.status) ||
        !WriteColorItem(edit, object, L"KDE Curve Color", state.kdeCurveColor, context.status) ||
        !WriteStateItem(edit, object, L"KDE Curve Width", number(state.kdeCurveWidth), context.status) ||
        !WriteColorItem(edit, object, L"KDE Region Color", state.kdeRegionColor, context.status) ||
        !WriteStateItem(edit, object, L"KDE Region Opacity", number(state.kdeRegionOpacity), context.status)) return;
    if (!WriteStateItem(edit, object, L"Curve Enabled", integer(state.curveEnabled), context.status) ||
        !WriteStateItem(edit, object, L"Curve Model", select(kCurveModelAliases,
            std::size(kCurveModelAliases), state.curveModel), context.status) ||
        !WriteStateItem(edit, object, L"Curve Fit Mode", select(kCurveFitModeAliases,
            std::size(kCurveFitModeAliases), state.curveFitMode), context.status) ||
        !WriteStateItem(edit, object, L"Polynomial Degree", select(kPolynomialDegreeAliases,
            std::size(kPolynomialDegreeAliases), state.polynomialDegree), context.status) ||
        !WriteStateItem(edit, object, L"Moving Average Window", integer(state.movingAverageWindow), context.status) ||
        !WriteStateItem(edit, object, L"Manual Curve A0", number(state.manualCurveCoefficients[0]), context.status) ||
        !WriteStateItem(edit, object, L"Manual Curve A1", number(state.manualCurveCoefficients[1]), context.status) ||
        !WriteStateItem(edit, object, L"Manual Curve A2", number(state.manualCurveCoefficients[2]), context.status) ||
        !WriteStateItem(edit, object, L"Manual Curve A3", number(state.manualCurveCoefficients[3]), context.status) ||
        !WriteStateItem(edit, object, L"Manual Curve A4", number(state.manualCurveCoefficients[4]), context.status) ||
        !WriteStateItem(edit, object, L"Manual Curve A5", number(state.manualCurveCoefficients[5]), context.status) ||
        !WriteColorItem(edit, object, L"Curve Color", state.curveColor, context.status) ||
        !WriteStateItem(edit, object, L"Curve Width", number(state.curveWidth), context.status) ||
        !WriteStateItem(edit, object, L"Curve Opacity", number(state.curveOpacity), context.status) ||
        !WriteStateItem(edit, object, L"Show Curve Equation", integer(state.showCurveEquation), context.status) ||
        !WriteStateItem(edit, object, L"Show Curve R Squared", integer(state.showCurveRSquared), context.status) ||
        !WriteStateItem(edit, object, L"Show Adjusted R Squared", integer(state.showAdjustedCurveRSquared), context.status) ||
        !WriteStateItem(edit, object, L"Curve Info Position", select(kCurveInfoPositionAliases,
            std::size(kCurveInfoPositionAliases), state.curveInfoPosition), context.status) ||
        !WriteStateItem(edit, object, L"Curve Info Size", number(state.curveInfoSize), context.status)) return;
    const std::wstring persistedFunctionExpression =
        state.functionInputMode == FunctionInputMode::RelationSystem ?
        Mathematics::SerializeRelationSystem(state.relationSystem) :
        state.functionExpression;
    if (!WriteStateItem(edit, object, L"Function Plotting Enabled", integer(state.functionEnabled), context.status) ||
        !WriteStateItem(edit, object, L"Function Input Mode", select(kFunctionInputModeAliases, std::size(kFunctionInputModeAliases), static_cast<int>(state.functionInputMode)), context.status) ||
        !WriteStateItem(edit, object, L"Function Expression", WideToUtf8(persistedFunctionExpression), context.status) ||
        !WriteStateItem(edit, object, L"Piecewise Definition", WideToUtf8(SerializePiecewiseDefinition(state.piecewiseFunction)), context.status) ||
        !WriteStateItem(edit, object, L"Function X Min", number(state.functionXMin), context.status) ||
        !WriteStateItem(edit, object, L"Function X Max", number(state.functionXMax), context.status) ||
        !WriteStateItem(edit, object, L"Function Viewport Mode", select(
            kFunctionViewportModeAliases, std::size(kFunctionViewportModeAliases),
            static_cast<int>(state.functionViewportMode)), context.status) ||
        !WriteStateItem(edit, object, L"Function Viewport Y Min", number(state.functionViewportYMin), context.status) ||
        !WriteStateItem(edit, object, L"Function Viewport Y Max", number(state.functionViewportYMax), context.status) ||
        !WriteStateItem(edit, object, L"Function Output Range Enabled", integer(state.functionOutputRange.enabled), context.status) ||
        !WriteStateItem(edit, object, L"Function Output Has Minimum", integer(state.functionOutputRange.hasMinimum), context.status) ||
        !WriteStateItem(edit, object, L"Function Output Minimum", number(state.functionOutputRange.minimum), context.status) ||
        !WriteStateItem(edit, object, L"Function Output Minimum Inclusive", integer(state.functionOutputRange.minimumInclusive), context.status) ||
        !WriteStateItem(edit, object, L"Function Output Has Maximum", integer(state.functionOutputRange.hasMaximum), context.status) ||
        !WriteStateItem(edit, object, L"Function Output Maximum", number(state.functionOutputRange.maximum), context.status) ||
        !WriteStateItem(edit, object, L"Function Output Maximum Inclusive", integer(state.functionOutputRange.maximumInclusive), context.status) ||
        !WriteColorItem(edit, object, L"Function Color", state.functionColor, context.status) ||
        !WriteStateItem(edit, object, L"Function Width", number(state.functionWidth), context.status) ||
        !WriteStateItem(edit, object, L"Function Opacity", number(state.functionOpacity), context.status) ||
        !WriteStateItem(edit, object, L"Show Asymptotes", integer(state.showAsymptotes), context.status) ||
        !WriteColorItem(edit, object, L"Asymptote Color", state.asymptoteColor, context.status) ||
        !WriteStateItem(edit, object, L"Asymptote Width", number(state.asymptoteWidth), context.status) ||
        !WriteStateItem(edit, object, L"Asymptote Opacity", number(state.asymptoteOpacity), context.status)) return;
    if (!WriteStateItem(edit, object, L"Animation Enabled", integer(state.animationEnabled), context.status) || !WriteStateItem(edit, object, L"Animation", select(kAnimationAliases, std::size(kAnimationAliases), state.animationMode), context.status) || !WriteStateItem(edit, object, L"Animation Start", number(state.animationStartValue), context.status) || !WriteStateItem(edit, object, L"Animation End", number(state.animationEndValue), context.status) || !WriteStateItem(edit, object, L"Animation Host Start", number(state.animationHostStart), context.status) || !WriteStateItem(edit, object, L"Animation Host End", number(state.animationHostEnd), context.status) || !WriteStateItem(edit, object, L"Easing", select(kEasingAliases, std::size(kEasingAliases), state.animationEasing), context.status) || !WriteStateItem(edit, object, L"Reveal Mode", select(kRevealModeAliases, std::size(kRevealModeAliases), state.animationRevealMode), context.status) || !WriteStateItem(edit, object, L"Grow Mode", select(kGrowModeAliases, std::size(kGrowModeAliases), state.animationGrowMode), context.status)) return;

#if BASIC_S_COMPOSITE_TRANSPORT_STAGE >= 0
    if (context.compositeTransport && !WriteCompositeTransport(edit, object,
            *context.compositeTransport, context)) return;
#endif
    if (context.generatedVisualTransport && !WriteGeneratedVisualTransport(
            edit, object, *context.generatedVisualTransport, context)) return;
    if (context.mathematicalAnimationTransport &&
        !WriteMathematicalAnimationTransport(edit, object,
            *context.mathematicalAnimationTransport, context)) return;
    if (context.matrixSequenceTransport &&
        !WriteMatrixSequenceTransport(edit, object,
            *context.matrixSequenceTransport, context)) return;
    if (context.matrixCalculationTransport &&
        !WriteMatrixCalculationTransport(edit, object,
            *context.matrixCalculationTransport, context)) return;

    context.succeeded = true; context.status = L"Applied";
}

bool WriteEditorState(const EditorState& state, std::wstring& status,
    bool forceXDataRuntimeInvalidation,
    Workflow::FormalApplyFailureReason* failureReason)
{
    if (!ValidateEditorState(state, status))
    {
        if (failureReason) *failureReason =
            Workflow::FormalApplyFailureReason::CompositeStateBuildFailed;
        return false;
    }
    if (g_editHandle == nullptr)
    {
        status = L"Editing is unavailable";
        if (failureReason) *failureReason =
            Workflow::FormalApplyFailureReason::HostRefreshFailed;
        return false;
    }
    EditorStateWriteContext context;
    context.state = &state;
#if BASIC_S_COMPOSITE_TRANSPORT_STAGE >= 0
    context.compositeTransport = g_pendingCompositeTransport;
#endif
    context.generatedVisualTransport = g_pendingGeneratedVisualTransport;
    context.mathematicalAnimationTransport =
        g_pendingMathematicalAnimationTransport;
    context.matrixSequenceTransport = g_pendingMatrixSequenceTransport;
    context.matrixCalculationTransport = g_pendingMatrixCalculationTransport;
    context.forceXDataRuntimeInvalidation = forceXDataRuntimeInvalidation;
    const bool callResult = g_editHandle->call_edit_section_param(
        &context, WriteEditorStateCallback);
    if (!callResult || !context.succeeded)
    {
        status = context.status.empty() ? L"Failed to apply editor state" : context.status;
        if (failureReason) *failureReason = context.failureReason ==
            Workflow::FormalApplyFailureReason::None
            ? Workflow::FormalApplyFailureReason::HostRefreshFailed
            : context.failureReason;
        return false;
    }
    if (failureReason) *failureReason = Workflow::FormalApplyFailureReason::None;
    status = context.status; return true;
}

SerializedDataset100 BuildSerializedDataset(const EditorState& state)
{
    SerializedDataset100 dataset{};
    dataset.version = 3;
    dataset.count = static_cast<uint32_t>(state.data.size());
    dataset.colorMode = static_cast<uint32_t>(state.colorRule.mode);
    dataset.unifiedColor = state.colorRule.unifiedColor;
    dataset.palette = state.colorRule.palette;
    dataset.gradientStartColor = state.colorRule.gradientStartColor;
    dataset.gradientEndColor = state.colorRule.gradientEndColor;
    dataset.opacityMode = static_cast<uint32_t>(state.opacityRule.mode);
    dataset.unifiedOpacity = static_cast<uint32_t>(state.opacityRule.unifiedOpacity);
    dataset.indexStartOpacity = static_cast<uint32_t>(state.opacityRule.indexStartOpacity);
    dataset.indexEndOpacity = static_cast<uint32_t>(state.opacityRule.indexEndOpacity);
    dataset.valueMinOpacity = static_cast<uint32_t>(state.opacityRule.valueMinOpacity);
    dataset.valueMaxOpacity = static_cast<uint32_t>(state.opacityRule.valueMaxOpacity);
    dataset.centerOpacity = static_cast<uint32_t>(state.opacityRule.centerOpacity);
    dataset.edgeOpacity = static_cast<uint32_t>(state.opacityRule.edgeOpacity);
    for (size_t index = 0; index < state.data.size(); ++index)
        dataset.points[index] = { state.data[index].value,
            ColorRules::PackColorOpacity(state.data[index].color, state.data[index].opacity) };
    return dataset;
}

bool VerifyWrittenDynamicData(EDIT_SECTION* edit, OBJECT_HANDLE object,
    const SerializedDataset100& expected, std::wstring& status)
{
    const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName,
        kDynamicDataItemName);
    SerializedDataset100 actual{};
    std::wstring decodeError;
    if (raw != nullptr && DecodeDynamicData(raw, actual, decodeError) &&
        actual.version == 3 && std::memcmp(&actual, &expected, sizeof(expected)) == 0)
        return true;
    status = L"Failed to confirm Dynamic Data";
    return false;
}

struct ImportHostWriteContext
{
    const SerializedDataset100* dataset = nullptr;
    const XData::SerializedXData100* xStorage = nullptr;
    XData::Mode finalMode = XData::Mode::Ordinal;
    bool forceXDataRuntimeInvalidation = false;
    std::wstring status;
    EditorState readback{};
    bool succeeded = false;
};

void WriteImportedDatasetCallback(void* parameter, EDIT_SECTION* edit)
{
    auto& context = *static_cast<ImportHostWriteContext*>(parameter);
    const OBJECT_HANDLE object = GetSelectedBasicSObject(edit, context.status);
    const bool writeExplicitXStorage =
        context.finalMode == XData::Mode::Explicit;
    if (object == nullptr || context.dataset == nullptr ||
        (writeExplicitXStorage && context.xStorage == nullptr)) return;

    const LPCSTR oldDynamicRaw = edit->get_object_item_value(object, kBasicSEffectName,
        kDynamicDataItemName);
    const std::string oldDynamic = oldDynamicRaw ? oldDynamicRaw : "";
    std::string oldX;
    if (writeExplicitXStorage)
    {
        const LPCSTR oldXRaw = edit->get_object_item_value(object,
            kBasicSEffectName, kXDataItemName);
        oldX = oldXRaw ? oldXRaw : "";
    }
    const LPCSTR oldModeRaw = edit->get_object_item_value(object, kBasicSEffectName,
        kDataXModeItemName);
    const std::string oldMode = oldModeRaw ? oldModeRaw : "";
    if (oldDynamic.empty() || oldMode.empty() ||
        (writeExplicitXStorage && oldX.empty()))
    {
        context.status = L"Import failed: unable to capture current Host data";
        return;
    }

    const std::string dynamicValue = EncodeDynamicData(*context.dataset);
    const std::string xValue = writeExplicitXStorage
        ? EncodeHexData(*context.xStorage) : std::string{};
    const std::string finalMode = context.finalMode == XData::Mode::Explicit
        ? "Explicit X" : "Ordinal";
    std::wstring failure;
    const auto rollback = [&]()
    {
        const bool restoredDynamic = edit->set_object_item_value(object,
            kBasicSEffectName, kDynamicDataItemName, oldDynamic.c_str());
        const bool restoredX = !writeExplicitXStorage ||
            edit->set_object_item_value(object, kBasicSEffectName,
                kXDataItemName, oldX.c_str());
        const bool restoredMode = edit->set_object_item_value(object,
            kBasicSEffectName, kDataXModeItemName, oldMode.c_str());
        const auto restoredExactly = [&](LPCWSTR key, const std::string& expected)
        {
            const LPCSTR raw = edit->get_object_item_value(object, kBasicSEffectName, key);
            return raw != nullptr && std::string(raw) == expected;
        };
        if (!restoredDynamic || !restoredX || !restoredMode ||
            !restoredExactly(kDynamicDataItemName, oldDynamic) ||
            (writeExplicitXStorage &&
                !restoredExactly(kXDataItemName, oldX)) ||
            !restoredExactly(kDataXModeItemName, oldMode))
            failure += L"; Host rollback could not be confirmed";
    };
    const auto fail = [&](std::wstring message)
    {
        failure = std::move(message);
        rollback();
        context.status = failure;
    };

    if (!WriteStateItem(edit, object, kDynamicDataItemName, dynamicValue, failure) ||
        !VerifyWrittenDynamicData(edit, object, *context.dataset, failure))
    {
        fail(failure); return;
    }
    if (writeExplicitXStorage)
    {
        if (context.forceXDataRuntimeInvalidation &&
            !WriteStateItem(edit, object, kDataXModeItemName, "Ordinal", failure))
        {
            fail(failure); return;
        }
        if (!WriteStateItem(edit, object, kXDataItemName, xValue, failure) ||
            !VerifyWrittenXData(edit, object, *context.xStorage, failure))
        {
            fail(failure); return;
        }
    }
    if (!WriteStateItem(edit, object, kDataXModeItemName, finalMode, failure) ||
        !VerifyWrittenItem(edit, object, kDataXModeItemName, finalMode, failure))
    {
        fail(failure); return;
    }
    EditorStateReadContext readbackContext;
    ReadEditorStateCallback(&readbackContext, edit);
    if (!readbackContext.succeeded)
    {
        fail(readbackContext.status.empty()
            ? L"Failed to read back imported Host state" : readbackContext.status);
        return;
    }
    context.readback = std::move(readbackContext.state);
    context.succeeded = true;
}

std::wstring FormatImportedRowsStatus(size_t count)
{
    std::wstring message(GetString(UIStringKey::ImportedRows));
    const size_t placeholder = message.find(L"{0}");
    if (placeholder != std::wstring::npos)
        message.replace(placeholder, 3, std::to_wstring(count));
    return message;
}

bool CommitImportedDataset(HWND window, const DataImport::ImportDataset& dataset,
    std::wstring& status)
{
    const DataImport::PrepareImportCommitResult prepared =
        DataImport::PrepareImportCommit(dataset);
    if (!prepared.Succeeded())
    {
        status = prepared.error == DataImport::CommitPreparationError::YOutsideFloatRange
            ? std::wstring(GetString(UIStringKey::YValueOutsideSupportedRange))
            : std::wstring(GetString(UIStringKey::InvalidImportData));
        return false;
    }
    EditorState candidate = g_editingState;
    const std::vector<EditorDataPoint> previousData = candidate.data;
    candidate.data.clear();
    candidate.data.reserve(prepared.commit.yValues.size());
    for (size_t index = 0; index < prepared.commit.yValues.size(); ++index)
    {
        const uint32_t color = index < previousData.size()
            ? previousData[index].color : GetDefaultDataColor(index);
        const int opacity = index < previousData.size()
            ? previousData[index].opacity : 100;
        candidate.data.push_back({ prepared.commit.yValues[index], color, opacity });
    }
    candidate.xData = prepared.commit.xState;
    if (!ValidateEditorState(candidate, status)) return false;

    if (HasWorkflowDataBinding())
    {
        const Workflow::ResourceId resourceId =
            *g_workflowBinding.Context().activeResourceId;
        if (Workflow::CommitWorkflowImport(prepared.commit, resourceId,
                *g_workflowBinding.Store()) != Workflow::WorkflowImportError::None ||
            g_workflowBinding.Store()->SetDataEditorSnapshot(resourceId, candidate) !=
                Workflow::InstanceStateError::None)
        {
            status = GetString(UIStringKey::ImportFailed);
            return false;
        }
        if (g_workflowRuntime)
            (void)g_workflowRuntime->MarkResourceDirty(resourceId);
        g_committedState = candidate;
        g_editingState = candidate;
        g_hasCommittedObjectState = true;
        g_editorDirty = false;
        RefreshEditorUIFromState(window, L"Workflow Import");
        status = FormatImportedRowsStatus(candidate.data.size());
        SetStatusMinimal(window, status);
        return true;
    }

    if (!HasSelectedBasicSObject(status))
    {
        status = GetString(UIStringKey::NoBasicSObjectSelected);
        return false;
    }

    std::vector<float> previousY;
    const EditorState& runtimeBefore = g_hasCommittedObjectState
        ? g_committedState : g_editingState;
    previousY.reserve(runtimeBefore.data.size());
    for (const EditorDataPoint& point : runtimeBefore.data)
        previousY.push_back(point.value);
    const bool runtimeGeometryChanged = DataImport::HasImportedRuntimeGeometryChange(
        previousY, runtimeBefore.xData, prepared.commit);
    const bool forceXInvalidation = runtimeGeometryChanged && g_hasCommittedObjectState &&
        candidate.data.size() == g_committedState.data.size() &&
        XData::HasActiveValueMutation(g_committedState.xData, candidate.xData,
            candidate.data.size());
    const SerializedDataset100 serializedDataset = BuildSerializedDataset(candidate);
    ImportHostWriteContext writeContext;
    writeContext.dataset = &serializedDataset;
    writeContext.xStorage = &prepared.commit.xStorage;
    const DataImport::ImportHostWritePlan hostWritePlan =
        DataImport::BuildImportHostWritePlan(prepared.commit);
    writeContext.finalMode = hostWritePlan.finalMode;
    writeContext.forceXDataRuntimeInvalidation = forceXInvalidation;
    if (g_editHandle == nullptr ||
        !g_editHandle->call_edit_section_param(&writeContext, WriteImportedDatasetCallback) ||
        !writeContext.succeeded)
    {
        status = writeContext.status.empty()
            ? std::wstring(GetString(UIStringKey::ImportFailed))
            : writeContext.status;
        return false;
    }

    const EditorState& readback = writeContext.readback;
    std::vector<float> readbackY;
    readbackY.reserve(readback.data.size());
    for (const EditorDataPoint& point : readback.data)
        readbackY.push_back(point.value);
    if (!DataImport::MatchesImportedReadback(readbackY, readback.xData,
            prepared.commit))
    {
        if (status.empty()) status = GetString(UIStringKey::ImportFailed);
        return false;
    }

    g_committedState = readback;
    g_editingState = readback;
    g_hasCommittedObjectState = true;
    g_editorDirty = false;
    RefreshEditorUIFromState(window, L"Import");
    status = FormatImportedRowsStatus(readback.data.size());
    SetStatusMinimal(window, status);
    return true;
}

std::wstring FormatCurveParameter(double value)
{
    if (!std::isfinite(value)) return {};
    wchar_t text[64]{};
    swprintf_s(text, L"%.15g", value);
    return text;
}

void UpdateCurveBasisDescription()
{
    UIStringKey key = UIStringKey::LinearAutomaticBasis;
    const CurveModelKind model = g_editingState.curveModel == 1
        ? CurveModelKind::Linear : g_editingState.curveModel == 2
        ? CurveModelKind::Polynomial : g_editingState.curveModel == 3
        ? CurveModelKind::MovingAverage : CurveModelKind::None;
    const CurveBasisDescription description = BuildCurveBasisDescription(model,
        g_editingState.curveFitMode == 1 ? CurveFitMode::Manual : CurveFitMode::Automatic,
        g_editingState.polynomialDegree,
        static_cast<std::size_t>((std::max)(g_editingState.movingAverageWindow, 0)));
    switch (description.kind)
    {
    case CurveBasisDescriptionKind::LinearAutomatic: key = UIStringKey::LinearAutomaticBasis; break;
    case CurveBasisDescriptionKind::PolynomialAutomatic: key = UIStringKey::PolynomialAutomaticBasis; break;
    case CurveBasisDescriptionKind::MovingAverage: key = UIStringKey::MovingAverageBasis; break;
    case CurveBasisDescriptionKind::LinearManual: key = UIStringKey::LinearManualBasis; break;
    case CurveBasisDescriptionKind::PolynomialManual: key = UIStringKey::PolynomialManualBasis; break;
    default: SetWindowTextW(GetUIControl(kCurveBasisDescriptionId), L""); return;
    }
    std::wstring text(GetString(key));
    const auto replaceToken = [&](std::wstring_view token, int value)
    {
        const std::size_t position = text.find(token);
        if (position != std::wstring::npos)
            text.replace(position, token.size(), std::to_wstring(value));
    };
    replaceToken(L"{degree}", description.polynomialDegree);
    replaceToken(L"{window}", static_cast<int>(description.movingAverageWindow));
    SetWindowTextW(GetUIControl(kCurveBasisDescriptionId), text.c_str());
    const UIStringKey coefficientKeys[] = { UIStringKey::CoefficientA0,
        UIStringKey::CoefficientA1, UIStringKey::CoefficientA2,
        UIStringKey::CoefficientA3, UIStringKey::CoefficientA4,
        UIStringKey::CoefficientA5 };
    for (int index = 0; index < 6; ++index)
    {
        UIStringKey coefficientKey = coefficientKeys[index];
        if (model == CurveModelKind::Linear && index == 0)
            coefficientKey = UIStringKey::Intercept;
        else if (model == CurveModelKind::Linear && index == 1)
            coefficientKey = UIStringKey::Slope;
        SetWindowTextW(GetUIControl(kManualCoefficientLabelBaseId + index),
            GetString(coefficientKey).data());
    }
}

const FunctionRuntimeResult& ResolvePreviewFunction(const EditorState& state)
{
    FunctionRuntimeRequest request;
    request.enabled = state.functionEnabled != 0 &&
        (state.chartType == 1 || state.chartType == 2);
    request.inputMode = state.functionInputMode;
    request.expression = state.functionExpression;
    request.piecewise = state.piecewiseFunction;
    request.relationSystem = state.relationSystem;
    request.outputRange = state.functionOutputRange;
    request.sampling.xMin = state.functionXMin;
    request.sampling.xMax = state.functionXMax;
    return g_previewFunctionCache.Resolve(request);
}

std::optional<Workflow::TransitionGeometryInput>
BuildTransitionGeometryInput(const EditorState& state)
{
    return Workflow::BuildEditorStateTransitionGeometry(state);
}
void UpdateFunctionStatus(const EditorState& state)
{
    const HWND status = GetUIControl(kFunctionStatusId);
    if (!status) return;
    const FunctionRuntimeResult& runtime = ResolvePreviewFunction(state);
    std::wstring text;
    if (runtime.status == FunctionRuntimeStatus::InvalidExpression)
        text = std::wstring(GetString(UIStringKey::InvalidExpression)) +
            L" (" + std::to_wstring(runtime.errorPosition) + L")";
    else if (runtime.status == FunctionRuntimeStatus::InvalidPiecewiseDefinition)
        text = std::wstring(GetString(UIStringKey::InvalidPiecewiseFunction)) +
            L" (" + std::to_wstring(runtime.errorBranchIndex + 1) + L")";
    else if (runtime.status == FunctionRuntimeStatus::InvalidOutputRange)
        text = GetString(UIStringKey::InvalidOutputRange);
    else if (runtime.status == FunctionRuntimeStatus::NoDrawableValues)
        text = GetString(UIStringKey::NoDrawableValues);
    else if (state.functionInputMode == FunctionInputMode::RelationSystem)
    {
        const auto result = Mathematics::SolveRelationSystem(
            state.relationSystem, state.functionXMin, state.functionXMax);
        text = std::wstring(GetString(UIStringKey::SystemRelations)) + L": " +
            std::to_wstring(state.relationSystem.relations.size()) + L"; ";
        if (result.kind == Mathematics::RelationSystemResultKind::FinitePoints)
            text += std::wstring(GetString(UIStringKey::IntersectionPoints)) +
                L": " + std::to_wstring(result.points.size());
        else if (result.kind == Mathematics::RelationSystemResultKind::None)
            text += GetString(UIStringKey::NoIntersections);
        else if (result.kind == Mathematics::RelationSystemResultKind::Overlap)
            text += GetString(UIStringKey::OverlappingRelations);
        else text += GetString(UIStringKey::RelationSystemUnsupported);
    }
    SetWindowTextW(status, text.c_str());
}

void UpdateBackgroundImageStatus(const EditorState& state)
{
    std::wstring imageStatus;
    if (state.backgroundImageEnabled && !state.backgroundImagePath.empty())
    {
        const auto image = GetSharedImageResourceCache().Resolve(state.backgroundImagePath);
        if (!image || !image->IsValid()) imageStatus = GetString(UIStringKey::ImageUnavailable);
    }
    SetWindowTextW(GetUIControl(kBackgroundImageStatusId), imageStatus.c_str());
}

Animation::CapabilityContext AnimationCapabilityContextFromState(
    const EditorState& state) noexcept
{
    ChartType chartType = ChartType::Bar;
    if (!TryGetSupportedChartType(state.chartType, chartType))
        chartType = ChartType::Bar;
    Animation::CapabilityVariant variant =
        Animation::CapabilityVariant::Default;
    if (chartType == ChartType::Polar)
        variant = state.polarStyle == 1
            ? Animation::CapabilityVariant::PolarRose
            : Animation::CapabilityVariant::PolarPie;
    else if (chartType == ChartType::Heatmap)
        variant = state.heatmapRevealPattern == 1
            ? Animation::CapabilityVariant::HeatmapRow
            : state.heatmapRevealPattern == 2
            ? Animation::CapabilityVariant::HeatmapColumn
            : Animation::CapabilityVariant::HeatmapCell;
    else if (chartType == ChartType::NormalDistribution)
        variant = state.distributionFitMode == 1
            ? Animation::CapabilityVariant::DistributionKde
            : state.distributionFitMode == 2
            ? Animation::CapabilityVariant::DistributionOverlay
            : Animation::CapabilityVariant::DistributionNormal;
    return {chartType, variant};
}

UIStringKey AnimationModeStringKey(int hostMode, ChartType chartType) noexcept
{
    switch (hostMode)
    {
    case 3:
        return chartType == ChartType::Polar
            ? UIStringKey::RadialGrow : UIStringKey::Grow;
    case 4: return UIStringKey::DirectionalSweep;
    case 5: return UIStringKey::Fade;
    case 7: return UIStringKey::CenterExpand;
    default: return UIStringKey::None;
    }
}

int SelectedAnimationHostMode(HWND combo) noexcept
{
    if (!combo) return -1;
    const LRESULT selection = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (selection == CB_ERR) return -1;
    const LRESULT value = SendMessageW(combo, CB_GETITEMDATA,
        static_cast<WPARAM>(selection), 0);
    return value == CB_ERR ? -1 : static_cast<int>(value);
}

Animation::AnimationUIPresentation PopulateAnimationModeCombo(
    const EditorState& state)
{
    const Animation::AnimationUIPresentation presentation =
        Animation::BuildAnimationUIPresentation(
            AnimationCapabilityContextFromState(state), state.animationMode);
    const HWND combo = GetUIControl(kAnimationModeId);
    if (!combo) return presentation;
    ScopedProgrammaticControlUpdate update;
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    int selectedIndex = 0;
    for (std::size_t index = 0; index < presentation.hostModes.size(); ++index)
    {
        const int hostMode = presentation.hostModes[index];
        const std::wstring_view label = GetString(AnimationModeStringKey(
            hostMode, presentation.context.chartType));
        const LRESULT item = SendMessageW(combo, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(label.data()));
        if (item != CB_ERR && item != CB_ERRSPACE)
            SendMessageW(combo, CB_SETITEMDATA, static_cast<WPARAM>(item),
                static_cast<LPARAM>(hostMode));
        if (hostMode == presentation.displayedHostMode)
            selectedIndex = static_cast<int>(index);
    }
    SendMessageW(combo, CB_SETCURSEL, selectedIndex, 0);
    return presentation;
}

void RefreshAnimationContextualControls(const EditorState& state)
{
    const Animation::AnimationUIPresentation presentation =
        PopulateAnimationModeCombo(state);
    const bool animationPage = g_currentPage == EditorPage::Animation;
    const auto show = [animationPage](int id, bool applicable)
    {
        ShowWindow(GetUIControl(id), animationPage && applicable
            ? SW_SHOW : SW_HIDE);
    };
    show(kAnimationLabelBaseId + 4, presentation.commonTimingVisible);
    show(kAnimationRevealId, presentation.commonTimingVisible);
    show(kAnimationLabelBaseId + 5, presentation.growModeVisible);
    show(kAnimationGrowModeId, presentation.growModeVisible);
}

void UpdateControlsFromState(HWND window, const EditorState& state, bool updateStructure = true)
{
    g_updatingControls = true;
    EditorState& mutableState = const_cast<EditorState&>(state); EnsureCurveSelection(window, mutableState.animationCurve, L"UpdateControls");
    SendMessageW(GetDlgItem(window, kChartTypeComboId), CB_SETCURSEL, state.chartType, 0);
    SendMessageW(GetUIControl(kDataXModeComboId), CB_SETCURSEL, static_cast<int>(state.xData.mode), 0);
    SendMessageW(GetUIControl(kValueModeComboId), CB_SETCURSEL,
        DataTransform::ValueModeToHostValue(state.valueMode), 0);
    SetWindowTextW(GetDlgItem(window, kWidthEditId), std::to_wstring(state.width).c_str());
    SetWindowTextW(GetDlgItem(window, kHeightEditId), std::to_wstring(state.height).c_str());
    SendMessageW(GetUIControl(kBackgroundImageEnabledId), BM_SETCHECK,
        state.backgroundImageEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SetWindowTextW(GetUIControl(kBackgroundImagePathEditId), state.backgroundImagePath.c_str());
    SendMessageW(GetUIControl(kBackgroundImageFitComboId), CB_SETCURSEL,
        static_cast<int>(state.backgroundImageFitMode), 0);
    SetWindowTextW(GetUIControl(kBackgroundImageOpacityEditId),
        std::to_wstring(state.backgroundImageOpacity).c_str());
    SetWindowTextW(GetUIControl(kBackgroundImageScaleEditId),
        std::to_wstring(state.backgroundImageScale).c_str());
    UpdateBackgroundImageStatus(state);
    SendMessageW(GetUIControl(kXAxisTitleEnabledId), BM_SETCHECK,
        state.xAxisTitleEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kYAxisTitleEnabledId), BM_SETCHECK,
        state.yAxisTitleEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SetWindowTextW(GetUIControl(kXAxisTitleTextId), state.xAxisTitleText.c_str());
    SetWindowTextW(GetUIControl(kYAxisTitleTextId), state.yAxisTitleText.c_str());
    for (const auto& check : { std::pair<int, int>{kShowXAxisId, state.showXAxis}, {kShowYAxisId, state.showYAxis},
        {kShowXTicksId, state.showXAxisTicks}, {kShowYTicksId, state.showYAxisTicks},
        {kShowXLabelsId, state.showXAxisLabels}, {kShowYLabelsId, state.showYAxisLabels} })
        SendMessageW(GetUIControl(check.first), BM_SETCHECK, check.second ? BST_CHECKED : BST_UNCHECKED, 0);
    for (const auto& number : { std::pair<int, double>{kAxisWidthEditId, state.axisWidth}, {kAxisOpacityEditId, state.axisOpacity},
        {kTickLengthEditId, state.axisTickLength}, {kAxisLabelSizeEditId, state.axisLabelSize}, {kAxisTitleSizeEditId, state.axisTitleSize} })
        SetWindowTextW(GetUIControl(number.first), std::to_wstring(number.second).c_str());
    SendMessageW(GetUIControl(kAxisLabelColorModeComboId), CB_SETCURSEL, state.axisLabelColorMode, 0);
    SendMessageW(GetUIControl(kAxisTitleColorModeComboId), CB_SETCURSEL, state.axisTitleColorMode, 0);
    for (const auto& swatch : { std::pair<int, uint32_t>{kAxisColorButtonId, state.axisColor},
        {kAxisLabelColorButtonId, state.axisLabelColor}, {kAxisTitleColorButtonId, state.axisTitleColor} })
    { SetWindowLongPtrW(GetUIControl(swatch.first), GWLP_USERDATA, static_cast<LONG_PTR>(swatch.second)); InvalidateRect(GetUIControl(swatch.first), nullptr, TRUE); }
    SendMessageW(GetUIControl(kBoxOrientationComboId), CB_SETCURSEL, state.boxOrientation, 0);
    SendMessageW(GetUIControl(kBoxWhiskerModeComboId), CB_SETCURSEL, state.boxWhiskerMode, 0);
    SendMessageW(GetUIControl(kBarBaselineModeComboId), CB_SETCURSEL,
        BarPresentation::BaselineModeToHostValue(state.barBaselineMode), 0);
    SetWindowTextW(GetUIControl(kCustomBarBaselineEditId), std::to_wstring(state.customBarBaseline).c_str());
    SendMessageW(GetUIControl(kBarColorModeComboId), CB_SETCURSEL,
        BarPresentation::BarColorModeToHostValue(state.barColorMode), 0);
    const std::pair<int, double> boxNumbers[] = { { kBoxWidthEditId, state.boxWidth }, { kBoxFillOpacityEditId, state.boxFillOpacity }, { kBoxBorderWidthEditId, state.boxBorderWidth }, { kBoxMedianWidthEditId, state.boxMedianWidth }, { kBoxWhiskerWidthEditId, state.boxWhiskerWidth }, { kBoxWhiskerCapSizeEditId, state.boxWhiskerCapSize } };
    for (const auto& entry : boxNumbers) SetWindowTextW(GetUIControl(entry.first), std::to_wstring(entry.second).c_str());
    for (const auto& swatch : { std::pair<int, uint32_t>{ kBoxFillColorButtonId, state.boxFillColor }, { kBoxBorderColorButtonId, state.boxBorderColor }, { kBoxMedianColorButtonId, state.boxMedianColor }, { kBoxWhiskerColorButtonId, state.boxWhiskerColor } }) { SetWindowLongPtrW(GetUIControl(swatch.first), GWLP_USERDATA, static_cast<LONG_PTR>(swatch.second)); InvalidateRect(GetUIControl(swatch.first), nullptr, TRUE); }
    for (const auto& swatch : { std::pair<int, uint32_t>{ kPositiveBarColorButtonId, state.positiveBarColor }, { kNegativeBarColorButtonId, state.negativeBarColor } })
    { SetWindowLongPtrW(GetUIControl(swatch.first), GWLP_USERDATA, static_cast<LONG_PTR>(swatch.second)); InvalidateRect(GetUIControl(swatch.first), nullptr, TRUE); }
    UpdateHeatmapDerivedControls(state);
    SetWindowTextW(GetUIControl(kHeatmapColumnsEditId), std::to_wstring(state.heatmapColumns).c_str());
    SetWindowTextW(GetUIControl(kHeatmapCellSpacingEditId), std::to_wstring(state.heatmapCellSpacing).c_str());
    SetWindowTextW(GetUIControl(kHeatmapDefaultValueEditId),
        std::to_wstring(state.heatmapDefaultValue).c_str());
    SetWindowTextW(GetUIControl(kHeatmapValueLabelSizeEditId), std::to_wstring(state.heatmapValueLabelSize).c_str());
    SetWindowTextW(GetUIControl(kHeatmapRowLabelsEditId),
        FormatHeatmapCategoryLabelsForEditor(state.heatmapRowLabels).c_str());
    SetWindowTextW(GetUIControl(kHeatmapColumnLabelsEditId),
        FormatHeatmapCategoryLabelsForEditor(state.heatmapColumnLabels).c_str());
    SendMessageW(GetUIControl(kHeatmapValueLabelsEnabledId), BM_SETCHECK,
        state.heatmapValueLabelsEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kHeatmapCategoryLabelsEnabledId), BM_SETCHECK,
        state.heatmapCategoryLabelsEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kHeatmapLegendEnabledId), BM_SETCHECK,
        state.heatmapLegendEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kHeatmapLabelTimingComboId), CB_SETCURSEL,
        state.heatmapLabelTiming, 0);
    SendMessageW(GetUIControl(kHeatmapRevealPatternComboId), CB_SETCURSEL,
        state.heatmapRevealPattern, 0);
    SendMessageW(GetUIControl(kHeatmapRevealTimingComboId), CB_SETCURSEL,
        state.heatmapRevealTiming, 0);
    for (const auto& swatch : { std::pair<int, uint32_t>{kHeatmapLowColorButtonId,
            state.heatmapLowColor}, {kHeatmapHighColorButtonId, state.heatmapHighColor},
            {kHeatmapValueLabelColorButtonId, state.heatmapValueLabelColor} })
    { SetWindowLongPtrW(GetUIControl(swatch.first), GWLP_USERDATA,
        static_cast<LONG_PTR>(swatch.second)); InvalidateRect(GetUIControl(swatch.first), nullptr, TRUE); }
    for (const auto& number : { std::pair<int, double>{kDistributionExtentEditId, state.distributionExtent},
        {kDistributionCurveWidthEditId, state.distributionCurveWidth},
        {kDistributionBaselineWidthEditId, state.distributionBaselineWidth},
        {kDistributionMeanWidthEditId, state.distributionMeanWidth},
        {kDistributionSigmaWidthEditId, state.distributionSigmaWidth},
        {kDistributionFillOpacityEditId, state.distributionFillOpacity},
        {kKdeManualBandwidthEditId, state.kdeManualBandwidth},
        {kKdeCurveWidthEditId, state.kdeCurveWidth},
        {kKdeRegionOpacityEditId, state.kdeRegionOpacity} })
        SetWindowTextW(GetUIControl(number.first), std::to_wstring(number.second).c_str());
    for (const auto& check : { std::pair<int, int>{kDistributionBaselineEnabledId, state.distributionBaselineEnabled},
        {kDistributionMeanEnabledId, state.distributionMeanEnabled}, {kDistributionSigmaEnabledId, state.distributionSigmaEnabled},
        {kDistributionFillEnabledId, state.distributionFillEnabled}, {kDistributionSigmaLabelsId, state.distributionSigmaLabels},
        {kDistributionPercentageLabelsId, state.distributionPercentageLabels},
        {kKdeRegionsEnabledId, state.kdeRegionsEnabled},
        {kKdeBoundariesEnabledId, state.kdeBoundariesEnabled},
        {kKdeLabelsEnabledId, state.kdeLabelsEnabled} })
        SendMessageW(GetUIControl(check.first), BM_SETCHECK, check.second ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kDistributionPercentageModeComboId), CB_SETCURSEL,
        state.distributionPercentageMode, 0);
    SendMessageW(GetUIControl(kDistributionFitModeComboId), CB_SETCURSEL,
        state.distributionFitMode, 0);
    SendMessageW(GetUIControl(kKdeBandwidthModeComboId), CB_SETCURSEL,
        state.kdeBandwidthMode, 0);
    SendMessageW(GetUIControl(kKdeRegionSelectionComboId), CB_SETCURSEL,
        state.kdeRegionSelection, 0);
    for (const auto& swatch : { std::pair<int, uint32_t>{kDistributionCurveColorButtonId, state.distributionCurveColor},
        {kDistributionBaselineColorButtonId, state.distributionBaselineColor}, {kDistributionMeanColorButtonId, state.distributionMeanColor},
        {kDistributionSigmaColorButtonId, state.distributionSigmaColor}, {kDistributionFillColorButtonId, state.distributionFillColor},
        {kKdeCurveColorButtonId, state.kdeCurveColor}, {kKdeRegionColorButtonId, state.kdeRegionColor} })
    { SetWindowLongPtrW(GetUIControl(swatch.first), GWLP_USERDATA, static_cast<LONG_PTR>(swatch.second)); InvalidateRect(GetUIControl(swatch.first), nullptr, TRUE); }
    const auto distributionSeries = BuildCurrentDisplayDataSeries(state);
    const std::vector<float> distributionValues = distributionSeries
        ? DataModel::ProjectYValuesToFloat(*distributionSeries) : std::vector<float>{};
    const auto distributionParameters = BuildNormalDistributionParameters(distributionValues,
        StandardDeviationModeFromValue(state.sdMode));
    SetWindowTextW(GetUIControl(kDistributionStatusId),
        state.chartType == 6 && distributionParameters.degenerate ?
            GetString(UIStringKey::DistributionDegenerate).data() : L"");
    SendMessageW(GetUIControl(kMeanLineEnabledId), BM_SETCHECK, state.meanLineEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kMeanLineStyleComboId), CB_SETCURSEL, state.meanLineStyle, 0);
    SendMessageW(GetUIControl(kAboveBelowMeanEnabledId), BM_SETCHECK, state.aboveBelowMeanEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kMeanDifferenceAreaFillEnabledId), BM_SETCHECK, state.meanDifferenceAreaFillEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kSdBandEnabledId), BM_SETCHECK, state.sdBandEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kSdModeComboId), CB_SETCURSEL, state.sdMode, 0);
    SendMessageW(GetUIControl(kSdBoundaryLinesEnabledId), BM_SETCHECK, state.sdBoundaryLinesEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kSdBoundaryStyleComboId), CB_SETCURSEL, state.sdBoundaryLineStyle, 0);
    SendMessageW(GetUIControl(kRegressionEnabledId), BM_SETCHECK, state.regressionEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kRegressionFormulaEnabledId), BM_SETCHECK,
        state.regressionFormulaEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kRegressionRSquaredEnabledId), BM_SETCHECK,
        state.regressionRSquaredEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kRegressionResidualBandEnabledId), BM_SETCHECK,
        state.regressionResidualBandEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kRegressionResidualOutlierHighlightId), BM_SETCHECK,
        state.regressionResidualOutlierHighlightEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kRegressionStyleComboId), CB_SETCURSEL, state.regressionStyle, 0);
    SendMessageW(GetUIControl(kResidualLinesEnabledId), BM_SETCHECK, state.residualLinesEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kResidualLineStyleComboId), CB_SETCURSEL, state.residualLineStyle, 0);
    SendMessageW(GetUIControl(kOutlierDetectionComboId), CB_SETCURSEL, state.outlierDetectionMode, 0);
    for (const auto& entry : { std::pair<int, double>{ kMeanLineWidthEditId, state.meanLineWidth }, { kMeanLineOpacityEditId, state.meanLineOpacity }, { kMeanAreaOpacityEditId, state.meanAreaOpacity }, { kSdCustomMultiplierEditId, state.sdMultiplier }, { kSdBandOpacityEditId, state.sdBandOpacity }, { kSdBoundaryWidthEditId, state.sdBoundaryLineWidth }, { kRegressionWidthEditId, state.regressionWidth }, { kRegressionOpacityEditId, state.regressionOpacity }, { kResidualLineWidthEditId, state.residualLineWidth }, { kResidualLineOpacityEditId, state.residualLineOpacity }, { kOutlierIqrEditId, state.outlierIqrThreshold }, { kOutlierZEditId, state.outlierZThreshold }, { kOutlierSizeEditId, state.outlierSize }, { kRegressionResidualThresholdEditId, state.regressionResidualThresholdMultiplier }, { kRegressionResidualBandOpacityEditId, state.regressionResidualBandOpacity } }) SetWindowTextW(GetUIControl(entry.first), std::to_wstring(entry.second).c_str());
    for (const auto& swatch : { std::pair<int, uint32_t>{ kMeanLineColorButtonId, state.meanLineColor }, { kAboveMeanColorButtonId, state.aboveMeanColor }, { kBelowMeanColorButtonId, state.belowMeanColor }, { kSdBandColorButtonId, state.sdBandColor }, { kSdBoundaryColorButtonId, state.sdBoundaryLineColor }, { kRegressionColorButtonId, state.regressionColor }, { kResidualLineColorButtonId, state.residualLineColor }, { kOutlierColorButtonId, state.outlierColor }, { kRegressionResidualBandColorButtonId, state.regressionResidualBandColor } }) { SetWindowLongPtrW(GetUIControl(swatch.first), GWLP_USERDATA, static_cast<LONG_PTR>(swatch.second)); InvalidateRect(GetUIControl(swatch.first), nullptr, TRUE); }
    SendMessageW(GetUIControl(kCurveEnabledId), BM_SETCHECK,
        state.curveEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kCurveModelComboId), CB_SETCURSEL,
        state.curveModel, 0);
    SendMessageW(GetUIControl(kCurveFitModeComboId), CB_SETCURSEL,
        state.curveFitMode, 0);
    SendMessageW(GetUIControl(kPolynomialDegreeComboId), CB_SETCURSEL,
        state.polynomialDegree - 2, 0);
    SetWindowTextW(GetUIControl(kMovingAverageWindowEditId),
        std::to_wstring(state.movingAverageWindow).c_str());
    for (int index = 0; index < 6; ++index)
        SetWindowTextW(GetUIControl(kManualCoefficientEditBaseId + index),
            FormatCurveParameter(state.manualCurveCoefficients[index]).c_str());
    UpdateCurveBasisDescription();
    SetWindowLongPtrW(GetUIControl(kCurveColorButtonId), GWLP_USERDATA,
        static_cast<LONG_PTR>(state.curveColor));
    InvalidateRect(GetUIControl(kCurveColorButtonId), nullptr, TRUE);
    SetWindowTextW(GetUIControl(kCurveWidthEditId),
        std::to_wstring(state.curveWidth).c_str());
    SetWindowTextW(GetUIControl(kCurveOpacityEditId),
        std::to_wstring(state.curveOpacity).c_str());
    SendMessageW(GetUIControl(kShowCurveEquationId), BM_SETCHECK,
        state.showCurveEquation ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kShowCurveRSquaredId), BM_SETCHECK,
        state.showCurveRSquared ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kShowAdjustedCurveRSquaredId), BM_SETCHECK,
        state.showAdjustedCurveRSquared ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetUIControl(kCurveInfoPositionComboId), CB_SETCURSEL,
        state.curveInfoPosition, 0);
    SetWindowTextW(GetUIControl(kCurveInfoSizeEditId),
        std::to_wstring(state.curveInfoSize).c_str());
    SendMessageW(GetUIControl(kFunctionEnabledId), BM_SETCHECK,
        state.functionEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SetWindowTextW(GetUIControl(kFunctionExpressionEditId), state.functionExpression.c_str());
    SetWindowTextW(GetUIControl(kFunctionXMinEditId), std::to_wstring(state.functionXMin).c_str());
    SetWindowTextW(GetUIControl(kFunctionXMaxEditId), std::to_wstring(state.functionXMax).c_str());
    SendMessageW(GetUIControl(kFunctionViewportModeComboId), CB_SETCURSEL,
        static_cast<int>(state.functionViewportMode), 0);
    SetWindowTextW(GetUIControl(kFunctionViewportYMinEditId),
        std::to_wstring(state.functionViewportYMin).c_str());
    SetWindowTextW(GetUIControl(kFunctionViewportYMaxEditId),
        std::to_wstring(state.functionViewportYMax).c_str());
    SetWindowLongPtrW(GetUIControl(kFunctionColorButtonId), GWLP_USERDATA,
        static_cast<LONG_PTR>(state.functionColor));
    SetWindowLongPtrW(GetUIControl(kAsymptoteColorButtonId), GWLP_USERDATA,
        static_cast<LONG_PTR>(state.asymptoteColor));
    InvalidateRect(GetUIControl(kFunctionColorButtonId), nullptr, TRUE);
    InvalidateRect(GetUIControl(kAsymptoteColorButtonId), nullptr, TRUE);
    SetWindowTextW(GetUIControl(kFunctionWidthEditId), std::to_wstring(state.functionWidth).c_str());
    SetWindowTextW(GetUIControl(kFunctionOpacityEditId), std::to_wstring(state.functionOpacity).c_str());
    SendMessageW(GetUIControl(kShowAsymptotesId), BM_SETCHECK,
        state.showAsymptotes ? BST_CHECKED : BST_UNCHECKED, 0);
    SetWindowTextW(GetUIControl(kAsymptoteWidthEditId), std::to_wstring(state.asymptoteWidth).c_str());
    SetWindowTextW(GetUIControl(kAsymptoteOpacityEditId), std::to_wstring(state.asymptoteOpacity).c_str());
    UpdateFunctionStatus(state);
    SendMessageW(GetDlgItem(window, kColorModeComboId), CB_SETCURSEL, static_cast<int>(state.colorRule.mode), 0);
    SendMessageW(GetDlgItem(window, kPaletteComboId), CB_SETCURSEL, state.colorRule.palette, 0);
    SendMessageW(GetDlgItem(window, kOpacityModeComboId), CB_SETCURSEL, static_cast<int>(state.opacityRule.mode), 0);
    const auto& selectedNode = state.animationCurve.nodes[(std::min)(static_cast<uint32_t>(g_selectedCurveNode), state.animationCurve.count - 1)];
    const float curveValues[] = { selectedNode.x, selectedNode.y, selectedNode.inDx, selectedNode.inDy };
    const int curveControls[] = { kCurvePoint1XId, kCurvePoint1YId, kCurvePoint2XId, kCurvePoint2YId };
    for (int index = 0; index < 4; ++index) SetWindowTextW(GetDlgItem(window, curveControls[index]), std::to_wstring(curveValues[index]).c_str());
    SetWindowTextW(GetDlgItem(window, kAnimationStartId), std::to_wstring(state.animationStartValue).c_str());
    SetWindowTextW(GetDlgItem(window, kAnimationEndId), std::to_wstring(state.animationEndValue).c_str());
    const TangentPolar incoming = TangentVectorToPolar(selectedNode.inDx, selectedNode.inDy), outgoing = TangentVectorToPolar(selectedNode.outDx, selectedNode.outDy);
    const int nodeControls[] = { kCurveNodeTimeId, kCurveNodeValueId, kCurveInXId, kCurveInYId, kCurveOutXId, kCurveOutYId };
    const float nodeValues[] = { selectedNode.x, selectedNode.y, incoming.angle, incoming.length, outgoing.angle, outgoing.length };
    for (int index = 0; index < 6; ++index) SetWindowTextW(GetDlgItem(window, nodeControls[index]), std::to_wstring(nodeValues[index]).c_str());
    SendMessageW(GetDlgItem(window, kCurveTangentModeId), CB_SETCURSEL, (selectedNode.flags & kCurveTangentAligned) ? 1 : 0, 0);
    InvalidateRect(GetDlgItem(window, kCurveEditorId), nullptr, FALSE);
    const auto setOpacityEdits = [&](int first, int second = 100)
    {
        SetWindowTextW(GetDlgItem(window, kOpacityValueEdit1), std::to_wstring(first).c_str());
        SetWindowTextW(GetDlgItem(window, kOpacityValueEdit2), std::to_wstring(second).c_str());
    };
    switch (state.opacityRule.mode)
    {
    case ColorRules::OpacityMode::Unified: setOpacityEdits(state.opacityRule.unifiedOpacity); break;
    case ColorRules::OpacityMode::ByIndex: setOpacityEdits(state.opacityRule.indexStartOpacity, state.opacityRule.indexEndOpacity); break;
    case ColorRules::OpacityMode::ByValue: setOpacityEdits(state.opacityRule.valueMinOpacity, state.opacityRule.valueMaxOpacity); break;
    case ColorRules::OpacityMode::CenterEmphasis: setOpacityEdits(state.opacityRule.edgeOpacity, state.opacityRule.centerOpacity); break;
    case ColorRules::OpacityMode::EdgeEmphasis: setOpacityEdits(state.opacityRule.centerOpacity, state.opacityRule.edgeOpacity); break;
    default: setOpacityEdits(100); break;
    }
    for (const auto& swatch : { std::pair<int, uint32_t>{ kUnifiedSwatchId, state.colorRule.unifiedColor }, { kGradientStartSwatchId, state.colorRule.gradientStartColor }, { kGradientEndSwatchId, state.colorRule.gradientEndColor } }) { SetWindowLongPtrW(GetDlgItem(window, swatch.first), GWLP_USERDATA, static_cast<LONG_PTR>(swatch.second)); InvalidateRect(GetDlgItem(window, swatch.first), nullptr, TRUE); }
    SendMessageW(GetDlgItem(window, kAnimationEnabledId), BM_SETCHECK, state.animationEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    PopulateAnimationModeCombo(state);
    g_animationModeControlDirty = false;
    SetWindowTextW(GetDlgItem(window, kAnimationProgressId), std::to_wstring(g_manualPreviewPosition).c_str());
    SendMessageW(GetDlgItem(window, kAnimationEasingId), CB_SETCURSEL, state.animationEasing, 0); SendMessageW(GetDlgItem(window, kAnimationRevealId), CB_SETCURSEL, state.animationRevealMode, 0); SendMessageW(GetDlgItem(window, kAnimationGrowModeId), CB_SETCURSEL, state.animationGrowMode, 0);
    const double numbers[] = { state.borderThickness, state.borderOpacity, state.rows, state.columns, state.spacing, 0, 0, static_cast<double>(state.markerSize), 0, 0, state.borderWidth, state.startAngle, 0, static_cast<double>(state.innerRadius) };
    const int selections[] = { 0, 0, 0, 0, 0, state.lineStyle, state.markerShape, 0, state.polarStyle, state.sliceBorder, 0, 0, state.direction, 0 };
    for (size_t i = 0; i < std::size(kSafeItems); ++i)
    {
        HWND control = GetDlgItem(window, SafeControlId(i));
        if (kSafeItems[i].kind == SafeControlKind::Combo) SendMessageW(control, CB_SETCURSEL, selections[i], 0);
        else if (kSafeItems[i].kind == SafeControlKind::Check) SendMessageW(control, BM_SETCHECK, selections[i] ? BST_CHECKED : BST_UNCHECKED, 0);
        else SetWindowTextW(control, std::to_wstring(numbers[i]).c_str());
    }
    // Interactive callers need contextual layout immediately.  Refresh and
    // Cancel perform their structural synchronization separately.
    if (updateStructure)
    {
        UpdateDataRows(window);
        RefreshInspectorLayout(window);
    }
    g_updatingControls = false;
    UpdateValueModeUI();
    if (IsFunctionEditorOpen())
        SynchronizeFunctionEditor(MakeFunctionEditorDocument(state));
}

FunctionEditorDocument MakeFunctionEditorDocument(const EditorState& state)
{
    FunctionEditorDocument document;
    document.inputMode = state.functionInputMode;
    document.expression = state.functionExpression;
    document.piecewise = state.piecewiseFunction;
    document.relationSystem = state.relationSystem;
    document.outputRange = state.functionOutputRange;
    return document;
}

void ApplyFunctionEditorDocument(const FunctionEditorDocument& document, void* context)
{
    const HWND window = static_cast<HWND>(context);
    if (window == nullptr || !IsWindow(window)) return;
    g_editingState.functionInputMode = document.inputMode;
    g_editingState.functionExpression = document.expression;
    g_editingState.piecewiseFunction = document.piecewise;
    g_editingState.relationSystem = document.relationSystem;
    g_editingState.functionOutputRange = document.outputRange;
    g_previewFunctionCache.Invalidate();
    g_editorDirty = true;
    if (document.inputMode == FunctionInputMode::Expression)
    {
        g_updatingControls = true;
        SetWindowTextW(GetUIControl(kFunctionExpressionEditId),
            document.expression.c_str());
        g_updatingControls = false;
    }
    UpdateFunctionStatus(g_editingState);
    UpdateChartInspector(window);
    RefreshInspectorLayout(window);
    UpdatePreview(window);
}

bool UpdateStateFromControls(HWND window, EditorState& state, std::wstring& error)
{
    EditorState candidate = state;
    const auto readInteger = [&](int controlId, int minimum, int maximum, const wchar_t* label, int& value) -> bool
    {
        wchar_t text[64]{};
        GetWindowTextW(GetUIControl(controlId), text, static_cast<int>(std::size(text)));
        if (TryParseInteger(text, minimum, maximum, value)) return true;
        error = L"Invalid " + std::wstring(label);
        return false;
    };
    if (g_currentPage == EditorPage::Chart)
    {
        const LRESULT chartType = SendMessageW(GetDlgItem(window, kChartTypeComboId), CB_GETCURSEL, 0, 0);
        if (!IsSupportedChartTypeValue(static_cast<int>(chartType))) { error = L"Select a chart type"; return false; }
        candidate.chartType = static_cast<int>(chartType);
        if (!readInteger(kWidthEditId, kMinimumWidth, kMaximumWidth, L"Width", candidate.width) || !readInteger(kHeightEditId, kMinimumHeight, kMaximumHeight, L"Height", candidate.height)) return false;
        if (candidate.chartType == 0)
        {
            const int baselineMode = static_cast<int>(SendMessageW(GetUIControl(kBarBaselineModeComboId), CB_GETCURSEL, 0, 0));
            if (baselineMode < 0 || baselineMode > 3) { error = L"Invalid Bar Baseline Mode"; return false; }
            candidate.barBaselineMode = BarPresentation::BaselineModeFromHostValue(baselineMode);
            if (candidate.barBaselineMode == BarPresentation::BaselineMode::Custom && IsControlPresentationVisible(GetUIControl(kCustomBarBaselineEditId)))
            {
                wchar_t text[64]{}; GetWindowTextW(GetUIControl(kCustomBarBaselineEditId), text, static_cast<int>(std::size(text)));
                if (!TryParseNumber(text, -1000000.0, 1000000.0, candidate.customBarBaseline)) { error = L"Invalid Custom Bar Baseline"; return false; }
            }
        }
        if (candidate.chartType == 4)
        {
            const int orientation = static_cast<int>(SendMessageW(GetUIControl(kBoxOrientationComboId), CB_GETCURSEL, 0, 0));
            const int whisker = static_cast<int>(SendMessageW(GetUIControl(kBoxWhiskerModeComboId), CB_GETCURSEL, 0, 0));
            if (orientation < 0 || orientation > 1 || whisker < 0 || whisker > 1) { error = L"Invalid box plot selection"; return false; }
            candidate.boxOrientation = orientation; candidate.boxWhiskerMode = whisker;
            wchar_t text[64]{}; GetWindowTextW(GetUIControl(kBoxWidthEditId), text, static_cast<int>(std::size(text)));
            if (!TryParseNumber(text, .1, .9, candidate.boxWidth)) { error = L"Invalid Box Width"; return false; }
        }
        if (candidate.chartType == 5)
        {
            if (!readInteger(kHeatmapColumnsEditId, 1, 100, L"Heatmap Columns",
                    candidate.heatmapColumns)) return false;
            wchar_t text[64]{};
            GetWindowTextW(GetUIControl(kHeatmapCellSpacingEditId), text,
                static_cast<int>(std::size(text)));
            if (!TryParseNumber(text, 0, 50, candidate.heatmapCellSpacing))
            { error = L"Invalid Heatmap Cell Spacing"; return false; }
            GetWindowTextW(GetUIControl(kHeatmapDefaultValueEditId), text,
                static_cast<int>(std::size(text)));
            if (!TryParseNumber(text, -1000000, 1000000,
                    candidate.heatmapDefaultValue))
            { error = L"Invalid Heatmap Default Value"; return false; }
            GetWindowTextW(GetUIControl(kHeatmapValueLabelSizeEditId), text,
                static_cast<int>(std::size(text)));
            if (!TryParseNumber(text, 6, 72, candidate.heatmapValueLabelSize))
            { error = L"Invalid Heatmap Value Label Size"; return false; }
            candidate.heatmapValueLabelsEnabled = SendMessageW(
                GetUIControl(kHeatmapValueLabelsEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            candidate.heatmapCategoryLabelsEnabled = SendMessageW(
                GetUIControl(kHeatmapCategoryLabelsEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            candidate.heatmapLegendEnabled = SendMessageW(
                GetUIControl(kHeatmapLegendEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            const int timing = static_cast<int>(SendMessageW(
                GetUIControl(kHeatmapLabelTimingComboId), CB_GETCURSEL, 0, 0));
            if (timing < 0 || timing > 1) { error = L"Invalid Heatmap Label Timing"; return false; }
            candidate.heatmapLabelTiming = timing;
            const int revealPattern = static_cast<int>(SendMessageW(
                GetUIControl(kHeatmapRevealPatternComboId), CB_GETCURSEL, 0, 0));
            const int revealTiming = static_cast<int>(SendMessageW(
                GetUIControl(kHeatmapRevealTimingComboId), CB_GETCURSEL, 0, 0));
            if (revealPattern < 0 || revealPattern > 2 ||
                revealTiming < 0 || revealTiming > 1)
            { error = L"Invalid Heatmap Reveal setting"; return false; }
            candidate.heatmapRevealPattern = revealPattern;
            candidate.heatmapRevealTiming = revealTiming;
            std::vector<double> source;
            source.reserve(candidate.data.size());
            for (const EditorDataPoint& point : candidate.data)
                source.push_back(point.value);
            const auto materialized = MaterializeHeatmapMatrixByColumns(source,
                static_cast<std::size_t>(candidate.heatmapColumns),
                candidate.heatmapDefaultValue);
            if (!materialized.valid)
            { error = L"Heatmap matrix capacity exceeds 100 cells"; return false; }
            candidate.heatmapRows = static_cast<int>(materialized.rows);
            const auto controlText = [](HWND control) {
                const int length = GetWindowTextLengthW(control);
                std::wstring value(static_cast<size_t>((std::max)(length, 0)) + 1, L'\0');
                GetWindowTextW(control, value.data(), static_cast<int>(value.size()));
                value.resize(static_cast<size_t>((std::max)(length, 0)));
                return value;
            };
            candidate.heatmapRowLabels = ParseHeatmapCategoryLabels(
                controlText(GetUIControl(kHeatmapRowLabelsEditId)),
                static_cast<size_t>(candidate.heatmapRows), L'R');
            candidate.heatmapColumnLabels = ParseHeatmapCategoryLabels(
                controlText(GetUIControl(kHeatmapColumnLabelsEditId)),
                static_cast<size_t>(candidate.heatmapColumns), L'C');
        }
        if (IsCurveApplicableChart(candidate.chartType))
        {
            candidate.curveEnabled = SendMessageW(GetUIControl(kCurveEnabledId),
                BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (candidate.curveEnabled)
            {
                const int model = static_cast<int>(SendMessageW(
                    GetUIControl(kCurveModelComboId), CB_GETCURSEL, 0, 0));
                if (model < 0 || model > 3)
                { error = L"Invalid Curve Model"; return false; }
                candidate.curveModel = model;
                if (model == 1 || model == 2)
                {
                    const int fitMode = static_cast<int>(SendMessageW(
                        GetUIControl(kCurveFitModeComboId), CB_GETCURSEL, 0, 0));
                    if (fitMode < 0 || fitMode > 1)
                    { error = L"Invalid Curve Fit Mode"; return false; }
                    candidate.curveFitMode = fitMode;
                }
                if (model == 2)
                {
                    const int degree = static_cast<int>(SendMessageW(
                        GetUIControl(kPolynomialDegreeComboId), CB_GETCURSEL, 0, 0));
                    if (degree < 0 || degree > 3)
                    { error = L"Invalid Polynomial Degree"; return false; }
                    candidate.polynomialDegree = degree + 2;
                }
                if (model == 3 && !readInteger(kMovingAverageWindowEditId,
                    2, 100, L"Moving Average Window", candidate.movingAverageWindow))
                    return false;
                if ((model == 1 || model == 2) && candidate.curveFitMode == 1)
                {
                    const int coefficientCount = model == 1 ? 2 : candidate.polynomialDegree + 1;
                    for (int index = 0; index < coefficientCount; ++index)
                    {
                        wchar_t text[96]{};
                        GetWindowTextW(GetUIControl(kManualCoefficientEditBaseId + index),
                            text, static_cast<int>(std::size(text)));
                        if (!TryParseNumber(text, -1.0e9, 1.0e9,
                            candidate.manualCurveCoefficients[index]))
                        {
                            error = L"Invalid Manual Curve Coefficient";
                            return false;
                        }
                    }
                }
            }
        }
        if (SupportsCartesianAxisText(candidate.chartType))
        {
            candidate.xAxisTitleEnabled = SendMessageW(GetUIControl(kXAxisTitleEnabledId),
                BM_GETCHECK, 0, 0) == BST_CHECKED;
            candidate.yAxisTitleEnabled = SendMessageW(GetUIControl(kYAxisTitleEnabledId),
                BM_GETCHECK, 0, 0) == BST_CHECKED;
            const auto readTitle = [&](int id, std::wstring& text) -> bool
            {
                const HWND edit = GetUIControl(id);
                const int length = GetWindowTextLengthW(edit);
                if (length < 0 || length > static_cast<int>(kAxisTitleMaximumLength))
                    return false;
                text.assign(static_cast<std::size_t>(length) + 1, L'\0');
                const int copied = GetWindowTextW(edit, text.data(), length + 1);
                text.resize(static_cast<std::size_t>((std::max)(copied, 0)));
                return IsValidAxisTitleText(text);
            };
            if (!readTitle(kXAxisTitleTextId, candidate.xAxisTitleText) ||
                !readTitle(kYAxisTitleTextId, candidate.yAxisTitleText))
            { error = L"Invalid axis title"; return false; }
        }
        const bool functionApplicable = candidate.chartType == 1 || candidate.chartType == 2;
        if (functionApplicable)
        {
            candidate.functionEnabled = SendMessageW(GetUIControl(kFunctionEnabledId),
                BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (candidate.functionEnabled)
            {
                if (candidate.functionInputMode == FunctionInputMode::Expression)
                {
                    const HWND expressionEdit = GetUIControl(kFunctionExpressionEditId);
                    const int length = GetWindowTextLengthW(expressionEdit);
                    if (length < 0 || length > 512)
                    { error = L"Invalid Function Expression"; return false; }
                    candidate.functionExpression.assign(static_cast<std::size_t>(length) + 1, L'\0');
                    const int copied = GetWindowTextW(expressionEdit,
                        candidate.functionExpression.data(), length + 1);
                    candidate.functionExpression.resize(static_cast<std::size_t>((std::max)(copied, 0)));
                    const auto parsed = Mathematics::ParseMathematicalRelation(
                        candidate.functionExpression);
                    if (!parsed.valid)
                    { error = L"Invalid Function Expression"; return false; }
                }
                wchar_t text[96]{};
                GetWindowTextW(GetUIControl(kFunctionXMinEditId), text, static_cast<int>(std::size(text)));
                if (!TryParseNumber(text, -1.0e9, 1.0e9, candidate.functionXMin))
                { error = L"Invalid Function X Minimum"; return false; }
                GetWindowTextW(GetUIControl(kFunctionXMaxEditId), text, static_cast<int>(std::size(text)));
                if (!TryParseNumber(text, -1.0e9, 1.0e9, candidate.functionXMax) ||
                    !(candidate.functionXMin < candidate.functionXMax))
                { error = L"Invalid Function X Maximum"; return false; }
                const int viewportMode = static_cast<int>(SendMessageW(
                    GetUIControl(kFunctionViewportModeComboId), CB_GETCURSEL, 0, 0));
                if (viewportMode < 0 || viewportMode > 3)
                { error = L"Invalid Function Viewport"; return false; }
                candidate.functionViewportMode = static_cast<FunctionViewportMode>(viewportMode);
                if (candidate.functionViewportMode == FunctionViewportMode::Manual)
                {
                    GetWindowTextW(GetUIControl(kFunctionViewportYMinEditId), text,
                        static_cast<int>(std::size(text)));
                    if (!TryParseNumber(text, -1.0e9, 1.0e9, candidate.functionViewportYMin))
                    { error = L"Invalid Function Viewport Y Minimum"; return false; }
                    GetWindowTextW(GetUIControl(kFunctionViewportYMaxEditId), text,
                        static_cast<int>(std::size(text)));
                    if (!TryParseNumber(text, -1.0e9, 1.0e9, candidate.functionViewportYMax) ||
                        !(candidate.functionViewportYMin < candidate.functionViewportYMax))
                    { error = L"Invalid Function Viewport Y Maximum"; return false; }
                }
            }
        }
    }
    if (g_currentPage == EditorPage::Data)
    {
        const int valueMode = static_cast<int>(SendMessageW(
            GetUIControl(kValueModeComboId), CB_GETCURSEL, 0, 0));
        if (valueMode < 0 || valueMode > 3)
        { error = L"Invalid Value Mode"; return false; }
        candidate.valueMode = DataTransform::ValueModeFromHostValue(valueMode);
        const int xMode = static_cast<int>(SendMessageW(GetUIControl(kDataXModeComboId), CB_GETCURSEL, 0, 0));
        if (xMode < 0 || xMode > 1) { error = L"Invalid X Data Mode"; return false; }
        candidate.xData.mode = static_cast<XData::Mode>(xMode);
        if (g_dataRows.size() != candidate.data.size()) { error = L"Data rows are not synchronized"; return false; }
        for (size_t index = 0; index < g_dataRows.size(); ++index)
        {
            if (candidate.xData.mode == XData::Mode::Explicit)
            {
                wchar_t xText[128]{};
                GetWindowTextW(g_dataRows[index].xEdit, xText, static_cast<int>(std::size(xText)));
                double x = 0.0;
                if (!TryParseNumber(xText, -(std::numeric_limits<double>::max)(), (std::numeric_limits<double>::max)(), x) || !std::isfinite(x))
                {
                    error = L"Invalid X " + std::to_wstring(index + 1);
                    return false;
                }
                candidate.xData.values[index] = x;
            }
            wchar_t text[64]{};
            GetWindowTextW(g_dataRows[index].valueEdit, text, static_cast<int>(std::size(text)));
            double value = 0.0;
            if (!TryParseNumber(text, 0.0, 100.0, value)) { error = L"Invalid Value " + std::to_wstring(index + 1); return false; }
            candidate.data[index].value = static_cast<float>(value);
            wchar_t opacityText[64]{}; GetWindowTextW(g_dataRows[index].opacityEdit, opacityText, static_cast<int>(std::size(opacityText)));
            int opacity = 0; if (!TryParseInteger(opacityText, 0, 100, opacity)) { error = L"Invalid Opacity " + std::to_wstring(index + 1); return false; }
            candidate.data[index].opacity = opacity;
        }
    }
    if (g_currentPage == EditorPage::Style)
    {
        const int mode = static_cast<int>(SendMessageW(GetDlgItem(window, kColorModeComboId), CB_GETCURSEL, 0, 0));
        const int palette = static_cast<int>(SendMessageW(GetDlgItem(window, kPaletteComboId), CB_GETCURSEL, 0, 0));
        if (mode < 0 || mode > 4 || palette < 0 || palette > 3) { error = L"Invalid color rule selection"; return false; }
        candidate.colorRule.mode = static_cast<ColorRules::ColorMode>(mode); candidate.colorRule.palette = static_cast<uint32_t>(palette);
        const int opacityMode = static_cast<int>(SendMessageW(GetDlgItem(window, kOpacityModeComboId), CB_GETCURSEL, 0, 0));
        if (opacityMode < 0 || opacityMode > static_cast<int>(ColorRules::OpacityMode::EdgeEmphasis)) { error = L"Invalid opacity rule selection"; return false; }
        candidate.opacityRule.mode = static_cast<ColorRules::OpacityMode>(opacityMode);
        candidate.backgroundImageEnabled = SendMessageW(
            GetUIControl(kBackgroundImageEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
        {
            const int length = GetWindowTextLengthW(GetUIControl(kBackgroundImagePathEditId));
            std::wstring path(static_cast<size_t>((std::max)(length, 0)) + 1, L'\0');
            if (length > 0) GetWindowTextW(GetUIControl(kBackgroundImagePathEditId),
                path.data(), length + 1);
            path.resize(static_cast<size_t>((std::max)(length, 0)));
            candidate.backgroundImagePath = std::move(path);
        }
        if (candidate.backgroundImageEnabled)
        {
            const int fit = static_cast<int>(SendMessageW(
                GetUIControl(kBackgroundImageFitComboId), CB_GETCURSEL, 0, 0));
            if (fit < 0 || fit > 3)
            { error = L"Invalid background image fit mode"; return false; }
            candidate.backgroundImageFitMode = static_cast<BackgroundImageFitMode>(fit);
            wchar_t text[64]{};
            GetWindowTextW(GetUIControl(kBackgroundImageOpacityEditId), text,
                static_cast<int>(std::size(text)));
            if (!TryParseNumber(text, 0, 100, candidate.backgroundImageOpacity))
            { error = L"Invalid background image opacity"; return false; }
            GetWindowTextW(GetUIControl(kBackgroundImageScaleEditId), text,
                static_cast<int>(std::size(text)));
            if (!TryParseNumber(text, 1, 400, candidate.backgroundImageScale))
            { error = L"Invalid background image scale"; return false; }
        }
        if (candidate.chartType == 0)
        {
            const int barColorMode = static_cast<int>(SendMessageW(GetUIControl(kBarColorModeComboId), CB_GETCURSEL, 0, 0));
            if (barColorMode < 0 || barColorMode > 2) { error = L"Invalid Bar Color Mode"; return false; }
            candidate.barColorMode = BarPresentation::BarColorModeFromHostValue(barColorMode);
            // Positive/negative colors are typed state maintained by ChooseColor.
        }
        int first = 0, second = 0;
        const auto readOpacity = [&](bool needSecond) -> bool
        {
            if (!readInteger(kOpacityValueEdit1, 0, 100, L"Opacity", first)) return false;
            return !needSecond || readInteger(kOpacityValueEdit2, 0, 100, L"Opacity", second);
        };
        switch (candidate.opacityRule.mode)
        {
        case ColorRules::OpacityMode::Custom: break;
        case ColorRules::OpacityMode::Unified: if (!readOpacity(false)) return false; candidate.opacityRule.unifiedOpacity = first; break;
        case ColorRules::OpacityMode::ByIndex: if (!readOpacity(true)) return false; candidate.opacityRule.indexStartOpacity = first; candidate.opacityRule.indexEndOpacity = second; break;
        case ColorRules::OpacityMode::ByValue: if (!readOpacity(true)) return false; candidate.opacityRule.valueMinOpacity = first; candidate.opacityRule.valueMaxOpacity = second; break;
        case ColorRules::OpacityMode::CenterEmphasis: if (!readOpacity(true)) return false; candidate.opacityRule.edgeOpacity = first; candidate.opacityRule.centerOpacity = second; break;
        case ColorRules::OpacityMode::EdgeEmphasis: if (!readOpacity(true)) return false; candidate.opacityRule.centerOpacity = first; candidate.opacityRule.edgeOpacity = second; break;
        }
        if (candidate.chartType == 4)
        {
            const std::pair<int, double*> fields[] = { { kBoxFillOpacityEditId, &candidate.boxFillOpacity }, { kBoxBorderWidthEditId, &candidate.boxBorderWidth }, { kBoxMedianWidthEditId, &candidate.boxMedianWidth }, { kBoxWhiskerWidthEditId, &candidate.boxWhiskerWidth }, { kBoxWhiskerCapSizeEditId, &candidate.boxWhiskerCapSize } };
            const double minima[] = { 0, .5, .5, .5, .05 }, maxima[] = { 100, 10, 10, 10, .5 };
            for (size_t i = 0; i < std::size(fields); ++i) { wchar_t text[64]{}; GetWindowTextW(GetUIControl(fields[i].first), text, static_cast<int>(std::size(text))); if (!TryParseNumber(text, minima[i], maxima[i], *fields[i].second)) { error = L"Invalid box plot style"; return false; } }
        }
        const auto parseVisibleNumber = [&](int id, double minimum, double maximum, const wchar_t* label, double& value) -> bool
        {
            const HWND control = GetUIControl(id);
            if (!IsControlPresentationVisible(control)) return true;
            wchar_t text[64]{}; GetWindowTextW(control, text, static_cast<int>(std::size(text)));
            if (TryParseNumber(text, minimum, maximum, value)) return true;
            error = L"Invalid " + std::wstring(label); return false;
        };
        const auto parseVisibleSelection = [&](int id, int minimum, int maximum, const wchar_t* label, int& value) -> bool
        {
            const HWND control = GetUIControl(id);
            if (!IsControlPresentationVisible(control)) return true;
            const int selection = static_cast<int>(SendMessageW(control, CB_GETCURSEL, 0, 0));
            if (selection >= minimum && selection <= maximum) { value = selection; return true; }
            error = L"Invalid " + std::wstring(label); return false;
        };
        const bool unifiedColors = candidate.colorRule.mode == ColorRules::ColorMode::Unified;
        const bool curveApplicable = IsCurveApplicableChart(candidate.chartType);
        if (curveApplicable && candidate.curveEnabled != 0 && candidate.curveModel != 0)
        {
            if (!parseVisibleNumber(kCurveWidthEditId, .5, 20, L"Curve Width",
                    candidate.curveWidth) ||
                !parseVisibleNumber(kCurveOpacityEditId, 0, 100, L"Curve Opacity",
                    candidate.curveOpacity)) return false;
            const bool equationApplicable = candidate.curveModel == 1 ||
                candidate.curveModel == 2;
            if (equationApplicable)
            {
                candidate.showCurveEquation = SendMessageW(GetUIControl(
                    kShowCurveEquationId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                candidate.showCurveRSquared = SendMessageW(GetUIControl(
                    kShowCurveRSquaredId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                candidate.showAdjustedCurveRSquared = candidate.curveModel == 2 &&
                    SendMessageW(GetUIControl(kShowAdjustedCurveRSquaredId),
                        BM_GETCHECK, 0, 0) == BST_CHECKED;
                if ((candidate.showCurveEquation || candidate.showCurveRSquared ||
                    candidate.showAdjustedCurveRSquared) &&
                    (!parseVisibleSelection(kCurveInfoPositionComboId, 0, 3,
                        L"Curve Info Position", candidate.curveInfoPosition) ||
                     !parseVisibleNumber(kCurveInfoSizeEditId, 8, 48,
                        L"Curve Info Size", candidate.curveInfoSize))) return false;
            }
        }
        const bool functionApplicable = candidate.chartType == 1 || candidate.chartType == 2;
        if (functionApplicable && candidate.functionEnabled != 0)
        {
            if (!parseVisibleNumber(kFunctionWidthEditId, .5, 20,
                    L"Function Width", candidate.functionWidth) ||
                !parseVisibleNumber(kFunctionOpacityEditId, 0, 100,
                    L"Function Opacity", candidate.functionOpacity)) return false;
            candidate.showAsymptotes = SendMessageW(GetUIControl(kShowAsymptotesId),
                BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (candidate.showAsymptotes &&
                (!parseVisibleNumber(kAsymptoteWidthEditId, .5, 20,
                    L"Asymptote Width", candidate.asymptoteWidth) ||
                 !parseVisibleNumber(kAsymptoteOpacityEditId, 0, 100,
                    L"Asymptote Opacity", candidate.asymptoteOpacity))) return false;
        }
        const bool meanApplicable = candidate.chartType >= 0 && candidate.chartType <= 2;
        if (meanApplicable)
        {
            candidate.meanLineEnabled = SendMessageW(GetUIControl(kMeanLineEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (candidate.meanLineEnabled && (!parseVisibleNumber(kMeanLineWidthEditId, .5, 10, L"Mean Line Width", candidate.meanLineWidth) || !parseVisibleNumber(kMeanLineOpacityEditId, 0, 100, L"Mean Line Opacity", candidate.meanLineOpacity) || !parseVisibleSelection(kMeanLineStyleComboId, 0, 2, L"Mean Line Style", candidate.meanLineStyle))) return false;
        }
        const bool aboveBelowApplicable = candidate.chartType == 0 || candidate.chartType == 1;
        if (aboveBelowApplicable) candidate.aboveBelowMeanEnabled = SendMessageW(GetUIControl(kAboveBelowMeanEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
        if (candidate.chartType == 1)
        {
            candidate.meanDifferenceAreaFillEnabled = SendMessageW(GetUIControl(kMeanDifferenceAreaFillEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (candidate.meanDifferenceAreaFillEnabled && !parseVisibleNumber(kMeanAreaOpacityEditId, 0, 100, L"Mean Area Opacity", candidate.meanAreaOpacity)) return false;

            candidate.sdBandEnabled = SendMessageW(GetUIControl(kSdBandEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (candidate.sdBandEnabled)
            {
                if (!parseVisibleSelection(kSdModeComboId, 0, 1, L"Standard Deviation Mode", candidate.sdMode) ||
                    !parseVisibleNumber(kSdCustomMultiplierEditId, 0, 10, L"Standard Deviation Multiplier", candidate.sdMultiplier)) return false;
                if (!parseVisibleNumber(kSdBandOpacityEditId, 0, 100, L"Standard Deviation Band Opacity", candidate.sdBandOpacity)) return false;

                candidate.sdBoundaryLinesEnabled = SendMessageW(GetUIControl(kSdBoundaryLinesEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                if (candidate.sdBoundaryLinesEnabled &&
                    (!parseVisibleNumber(kSdBoundaryWidthEditId, .5, 10, L"SD Boundary Line Width", candidate.sdBoundaryLineWidth) ||
                     !parseVisibleSelection(kSdBoundaryStyleComboId, 0, 2, L"SD Boundary Line Style", candidate.sdBoundaryLineStyle))) return false;
            }
        }
        if (candidate.chartType == 6)
        {
            if (!parseVisibleSelection(kDistributionFitModeComboId, 0, 2,
                    L"Distribution Fit Mode", candidate.distributionFitMode)) return false;
            const bool normalMode = candidate.distributionFitMode != 1;
            const bool kdeMode = candidate.distributionFitMode != 0;
            if (normalMode &&
                (!parseVisibleSelection(kSdModeComboId, 0, 1,
                    L"Standard Deviation Mode", candidate.sdMode) ||
                 !parseVisibleNumber(kDistributionExtentEditId, 1, 8,
                    L"Distribution Extent", candidate.distributionExtent) ||
                 !parseVisibleNumber(kDistributionCurveWidthEditId, .5, 20,
                    L"Distribution Curve Width", candidate.distributionCurveWidth))) return false;
            candidate.distributionBaselineEnabled = SendMessageW(GetUIControl(
                kDistributionBaselineEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (candidate.distributionBaselineEnabled && !parseVisibleNumber(
                    kDistributionBaselineWidthEditId, .5, 10,
                    L"Distribution Baseline Width", candidate.distributionBaselineWidth)) return false;
            if (normalMode)
            {
                candidate.distributionMeanEnabled = SendMessageW(GetUIControl(
                    kDistributionMeanEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                candidate.distributionSigmaEnabled = SendMessageW(GetUIControl(
                    kDistributionSigmaEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                candidate.distributionFillEnabled = SendMessageW(GetUIControl(
                    kDistributionFillEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                candidate.distributionSigmaLabels = SendMessageW(GetUIControl(
                    kDistributionSigmaLabelsId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                candidate.distributionPercentageLabels = SendMessageW(GetUIControl(
                    kDistributionPercentageLabelsId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            }
            if (normalMode && candidate.distributionMeanEnabled && !parseVisibleNumber(
                    kDistributionMeanWidthEditId, .5, 10,
                    L"Distribution Mean Width", candidate.distributionMeanWidth)) return false;
            if (normalMode && candidate.distributionSigmaEnabled && !parseVisibleNumber(
                    kDistributionSigmaWidthEditId, .5, 10,
                    L"Distribution Sigma Width", candidate.distributionSigmaWidth)) return false;
            if (normalMode && candidate.distributionFillEnabled && !parseVisibleNumber(
                    kDistributionFillOpacityEditId, 0, 100,
                    L"Distribution Interval Opacity", candidate.distributionFillOpacity)) return false;
            if (normalMode && candidate.distributionPercentageLabels && !parseVisibleSelection(
                    kDistributionPercentageModeComboId, 0, 1,
                    L"Distribution Percentage Display", candidate.distributionPercentageMode)) return false;
            if (kdeMode)
            {
                if (!parseVisibleSelection(kKdeBandwidthModeComboId, 0, 1,
                        L"KDE Bandwidth Mode", candidate.kdeBandwidthMode) ||
                    (candidate.kdeBandwidthMode == 1 &&
                     !parseVisibleNumber(kKdeManualBandwidthEditId, .001, 100000,
                        L"KDE Manual Bandwidth", candidate.kdeManualBandwidth)) ||
                    !parseVisibleNumber(kKdeCurveWidthEditId, .5, 20,
                        L"KDE Curve Width", candidate.kdeCurveWidth)) return false;
                candidate.kdeRegionsEnabled = SendMessageW(GetUIControl(
                    kKdeRegionsEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                candidate.kdeBoundariesEnabled = SendMessageW(GetUIControl(
                    kKdeBoundariesEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                candidate.kdeLabelsEnabled = SendMessageW(GetUIControl(
                    kKdeLabelsEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                if (candidate.kdeRegionsEnabled &&
                    (!parseVisibleSelection(kKdeRegionSelectionComboId, 0, 1,
                        L"KDE Quantile Region", candidate.kdeRegionSelection) ||
                     !parseVisibleNumber(kKdeRegionOpacityEditId, 0, 100,
                        L"KDE Region Opacity", candidate.kdeRegionOpacity))) return false;
            }
        }
        if (candidate.chartType == 2)
        {
            candidate.regressionEnabled = SendMessageW(GetUIControl(kRegressionEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (candidate.regressionEnabled && (!parseVisibleNumber(kRegressionWidthEditId, .5, 10, L"Regression Width", candidate.regressionWidth) || !parseVisibleNumber(kRegressionOpacityEditId, 0, 100, L"Regression Opacity", candidate.regressionOpacity) || !parseVisibleSelection(kRegressionStyleComboId, 0, 2, L"Regression Style", candidate.regressionStyle))) return false;
            if (candidate.regressionEnabled)
            {
                candidate.regressionFormulaEnabled = SendMessageW(
                    GetUIControl(kRegressionFormulaEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                candidate.regressionRSquaredEnabled = SendMessageW(
                    GetUIControl(kRegressionRSquaredEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                candidate.regressionResidualBandEnabled = SendMessageW(
                    GetUIControl(kRegressionResidualBandEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                candidate.regressionResidualOutlierHighlightEnabled = SendMessageW(
                    GetUIControl(kRegressionResidualOutlierHighlightId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                if ((candidate.regressionResidualBandEnabled ||
                     candidate.regressionResidualOutlierHighlightEnabled) &&
                    !parseVisibleNumber(kRegressionResidualThresholdEditId, 0, 10,
                        L"Residual Threshold Multiplier",
                        candidate.regressionResidualThresholdMultiplier)) return false;
                if (candidate.regressionResidualBandEnabled &&
                    !parseVisibleNumber(kRegressionResidualBandOpacityEditId, 0, 100,
                        L"Residual Band Opacity",
                        candidate.regressionResidualBandOpacity)) return false;
                candidate.residualLinesEnabled = SendMessageW(GetUIControl(kResidualLinesEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
                if (candidate.residualLinesEnabled &&
                    (!parseVisibleNumber(kResidualLineWidthEditId, .5, 10, L"Residual Line Width", candidate.residualLineWidth) ||
                     !parseVisibleNumber(kResidualLineOpacityEditId, 0, 100, L"Residual Line Opacity", candidate.residualLineOpacity) ||
                     !parseVisibleSelection(kResidualLineStyleComboId, 0, 2, L"Residual Line Style", candidate.residualLineStyle))) return false;
                // Residual color is typed state maintained by ChooseColor.
            }
            if (!parseVisibleSelection(kOutlierDetectionComboId, 0, 2, L"Outlier Detection", candidate.outlierDetectionMode)) return false;
            if (candidate.outlierDetectionMode == 1 && !parseVisibleNumber(kOutlierIqrEditId, .1, 10, L"IQR Threshold", candidate.outlierIqrThreshold)) return false;
            if (candidate.outlierDetectionMode == 2 && !parseVisibleNumber(kOutlierZEditId, .1, 10, L"Z Threshold", candidate.outlierZThreshold)) return false;
            if (candidate.outlierDetectionMode != 0 && !parseVisibleNumber(kOutlierSizeEditId, 1, 30, L"Outlier Size", candidate.outlierSize)) return false;
            // Color is typed state updated by ChooseColor; it is intentionally
            // never read from the owner-draw button caption.
            (void)unifiedColors;
        }
        if (SupportsAxisPresentationStyle(candidate.chartType))
        {
            candidate.showXAxis = SendMessageW(GetUIControl(kShowXAxisId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            candidate.showYAxis = SendMessageW(GetUIControl(kShowYAxisId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            candidate.showXAxisTicks = SendMessageW(GetUIControl(kShowXTicksId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            candidate.showYAxisTicks = SendMessageW(GetUIControl(kShowYTicksId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            candidate.showXAxisLabels = SendMessageW(GetUIControl(kShowXLabelsId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            candidate.showYAxisLabels = SendMessageW(GetUIControl(kShowYLabelsId), BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (!parseVisibleNumber(kAxisWidthEditId, .1, 10, L"Axis Width", candidate.axisWidth) ||
                !parseVisibleNumber(kAxisOpacityEditId, 0, 100, L"Axis Opacity", candidate.axisOpacity) ||
                !parseVisibleNumber(kTickLengthEditId, 0, 30, L"Tick Length", candidate.axisTickLength) ||
                !parseVisibleNumber(kAxisLabelSizeEditId, 6, 72, L"Label Size", candidate.axisLabelSize) ||
                !parseVisibleSelection(kAxisLabelColorModeComboId, 0, 1, L"Label Color Mode", candidate.axisLabelColorMode) ||
                !parseVisibleNumber(kAxisTitleSizeEditId, 6, 96, L"Title Size", candidate.axisTitleSize) ||
                !parseVisibleSelection(kAxisTitleColorModeComboId, 0, 1, L"Title Color Mode", candidate.axisTitleColorMode)) return false;
            // Axis colors are typed state updated by ChooseColor; hidden custom
            // swatches never participate in parsing and therefore retain state.
        }
    }
    if (g_currentPage == EditorPage::Animation)
    {
        candidate.animationEnabled = SendMessageW(GetDlgItem(window, kAnimationEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
        const Animation::AnimationUIPresentation storedPresentation =
            Animation::BuildAnimationUIPresentation(
                AnimationCapabilityContextFromState(candidate),
                candidate.animationMode);
        const int selectedAnimationMode = SelectedAnimationHostMode(
            GetUIControl(kAnimationModeId));
        const int easing = static_cast<int>(SendMessageW(GetDlgItem(window, kAnimationEasingId), CB_GETCURSEL, 0, 0));
        if (!storedPresentation.SupportsHostMode(selectedAnimationMode) ||
            easing < 0 || easing > 3)
        { error = L"Invalid animation setting"; return false; }
        if (storedPresentation.storedModeSupported ||
            g_animationModeControlDirty)
            candidate.animationMode = selectedAnimationMode;
        const Animation::AnimationUIPresentation activePresentation =
            Animation::BuildAnimationUIPresentation(
                AnimationCapabilityContextFromState(candidate),
                storedPresentation.storedModeSupported ||
                    g_animationModeControlDirty
                    ? selectedAnimationMode
                    : storedPresentation.displayedHostMode);
        candidate.animationEasing = easing;
        if (activePresentation.commonTimingVisible &&
            IsWindowVisible(GetUIControl(kAnimationRevealId)))
        {
            const int reveal = static_cast<int>(SendMessageW(
                GetUIControl(kAnimationRevealId), CB_GETCURSEL, 0, 0));
            if (reveal < 0 || reveal > 1)
            { error = L"Invalid animation setting"; return false; }
            candidate.animationRevealMode = reveal;
        }
        if (activePresentation.growModeVisible &&
            IsWindowVisible(GetUIControl(kAnimationGrowModeId)))
        {
            const int grow = static_cast<int>(SendMessageW(
                GetUIControl(kAnimationGrowModeId), CB_GETCURSEL, 0, 0));
            if (grow < 0 || grow > 1)
            { error = L"Invalid animation setting"; return false; }
            candidate.animationGrowMode = grow;
        }
        double start = 0, end = 100;
        wchar_t text[64]{}; GetWindowTextW(GetDlgItem(window, kAnimationStartId), text, static_cast<int>(std::size(text))); if (!TryParseNumber(text, 0, 100, start)) { error = L"Invalid start value"; return false; }
        GetWindowTextW(GetDlgItem(window, kAnimationEndId), text, static_cast<int>(std::size(text))); if (!TryParseNumber(text, 0, 100, end)) { error = L"Invalid end value"; return false; }
        candidate.animationStartValue = static_cast<float>(start); candidate.animationEndValue = static_cast<float>(end);
        const uint32_t nodeIndex = (std::min)(static_cast<uint32_t>(g_selectedCurveNode), candidate.animationCurve.count - 1); auto& node = candidate.animationCurve.nodes[nodeIndex];
        const int nodeControls[] = { kCurveNodeTimeId, kCurveNodeValueId, kCurveInXId, kCurveInYId, kCurveOutXId, kCurveOutYId }; double values[6]{};
        for (int index = 0; index < 6; ++index) { GetWindowTextW(GetDlgItem(window, nodeControls[index]), text, static_cast<int>(std::size(text))); if (!TryParseNumber(text, index == 1 || index == 3 || index == 5 ? 0.0 : -360.0, index == 1 ? 1.0 : index == 3 || index == 5 ? 2.0 : 360.0, values[index])) { error = L"Invalid selected curve node"; return false; } }
        node.x = ClampIntermediateNodeTime(candidate.animationCurve, nodeIndex, static_cast<float>(values[0]));
        node.y = static_cast<float>(values[1]); TangentPolarToVector(static_cast<float>(values[2]), static_cast<float>(values[3]), node.inDx, node.inDy); TangentPolarToVector(static_cast<float>(values[4]), static_cast<float>(values[5]), node.outDx, node.outDy); const int mode = static_cast<int>(SendMessageW(GetDlgItem(window, kCurveTangentModeId), CB_GETCURSEL, 0, 0)); if (mode == 1) node.flags |= kCurveTangentAligned; else node.flags &= ~kCurveTangentAligned; ConstrainNodeTangents(candidate.animationCurve, nodeIndex);
    }
    for (size_t i = 0; (g_currentPage == EditorPage::Chart || g_currentPage == EditorPage::Style) && i < std::size(kSafeItems); ++i)
    {
        const bool chartOwned = i == 4 || i == 8 || i == 11 || i == 12 || i == 13;
        const bool styleOwned = i == 0 || i == 1 || i == 2 || i == 3 || i == 5 || i == 6 || i == 7 || i == 9 || i == 10;
        if ((g_currentPage == EditorPage::Chart && !chartOwned) || (g_currentPage == EditorPage::Style && !styleOwned)) continue;
        if ((kSafeItems[i].appliesTo & ChartMaskFromType(candidate.chartType)) == 0) continue;
        HWND control = GetDlgItem(window, SafeControlId(i));
        int integer = 0; double number = 0.0; wchar_t text[64]{};
        if (kSafeItems[i].kind == SafeControlKind::Combo) { integer = static_cast<int>(SendMessageW(control, CB_GETCURSEL, 0, 0)); if (integer < kSafeItems[i].minimum || integer > kSafeItems[i].maximum) { error = L"Invalid selection"; return false; } }
        else if (kSafeItems[i].kind == SafeControlKind::Check) integer = SendMessageW(control, BM_GETCHECK, 0, 0) == BST_CHECKED;
        else { GetWindowTextW(control, text, static_cast<int>(std::size(text))); if (!TryParseNumber(text, kSafeItems[i].minimum, kSafeItems[i].maximum, number)) { error = L"Invalid " + std::wstring(kSafeItems[i].label); return false; } }
        switch (i) { case 0: candidate.borderThickness = number; break; case 1: candidate.borderOpacity = number; break; case 2: candidate.rows = number; break; case 3: candidate.columns = number; break; case 4: candidate.spacing = number; break; case 5: candidate.lineStyle = integer; break; case 6: candidate.markerShape = integer; break; case 7: candidate.markerSize = static_cast<int>(number); break; case 8: candidate.polarStyle = integer; break; case 9: candidate.sliceBorder = integer; break; case 10: candidate.borderWidth = number; break; case 11: candidate.startAngle = number; break; case 12: candidate.direction = integer; break; case 13: candidate.innerRadius = static_cast<int>(number); break; }
    }
    if (!ValidateEditorState(candidate, error)) return false;
    state = candidate; return true;
}

void RefreshEditingState(HWND window)
{
    if (HasWorkflowContextMode())
    {
        if (!HasWorkflowInstanceBinding())
        {
            SetStatusMinimal(window, L"Workflow instance is unavailable");
            return;
        }
        EditorState instanceState;
        if (!LoadWorkflowEditorState(instanceState))
        {
            SetStatusMinimal(window, L"Workflow instance is unavailable");
            return;
        }
        g_committedState = instanceState;
        g_editingState = instanceState;
        g_hasCommittedObjectState = true;
        g_editorDirty = false;
        RefreshEditorUIFromState(window, L"Workflow Refresh");
        SetStatusMinimal(window, L"Ready");
        return;
    }
    std::wstring status;
    if (!HasSelectedBasicSObject(status))
    {
        SetStatusMinimal(window, status.empty() ? L"No Basic_S object selected" : status);
        return;
    }

    EditorState newlyReadState;
    if (!ReadEditorState(newlyReadState, status))
    {
        SetStatusMinimal(window, status);
        return;
    }

    g_committedState = newlyReadState;
    g_editingState = g_committedState;
    g_hasCommittedObjectState = true;
    g_editorDirty = false;
    RefreshEditorUIFromState(window, L"Refresh");
    SetStatusMinimal(window, L"Ready");
}

void ApplyEditingState(HWND window)
{
    g_activeApplySequence = ++g_applySequence;
    TraceStatisticalColorState(L"BEGIN_EDITING", g_editingState);
    std::wstring status;
    if (HasWorkflowContextMode())
    {
        if (!HasWorkflowInstanceBinding())
        {
            SetStatusMinimal(window, L"Workflow instance is unavailable");
            return;
        }
        EditorState candidate = g_editingState;
        if (!UpdateStateFromControls(window, candidate, status) ||
            !ValidateEditorState(candidate, status))
        {
            g_editorDirty = true;
            SetStatusMinimal(window, status.empty()
                ? L"Invalid editor state" : status);
            return;
        }
        if (!CommitWorkflowEditorState(candidate))
        {
            g_editorDirty = true;
            SetStatusMinimal(window, L"Failed to update Workflow instance");
            return;
        }
        g_editingState = candidate;
        g_committedState = candidate;
        g_hasCommittedObjectState = true;
        g_editorDirty = false;
        UpdateControlsFromState(window, g_editingState, false);
        RefreshInspectorLayout(window);
        UpdatePreview(window);
        SetStatusMinimal(window, L"Applied to Workflow Draft");
        return;
    }
    if (!HasSelectedBasicSObject(status))
    {
        TraceApplyResult(L"EMPTY_OBJECT", status);
        SetStatusMinimal(window, status.empty() ? L"No Basic_S object selected" : status);
        return;
    }
    EditorState candidate = g_editingState;
    if (!UpdateStateFromControls(window, candidate, status))
    {
        g_editorDirty = true;
        TraceStatisticalColorState(L"PARSE_FAILED_CANDIDATE", candidate);
        TraceApplyResult(L"PARSE_FAILED", status);
        SetStatusMinimal(window, status.empty() ? L"Invalid editor state" : status);
        return;
    }
    TraceStatisticalColorState(L"CANDIDATE_PARSED", candidate);
    if (!ValidateEditorState(candidate, status))
    {
        g_editorDirty = true;
        TraceStatisticalColorState(L"VALIDATE_FAILED_CANDIDATE", candidate);
        TraceApplyResult(L"VALIDATE_FAILED", status);
        SetStatusMinimal(window, status.empty() ? L"Invalid editor state" : status);
        return;
    }

    const bool activeXMutation = g_hasCommittedObjectState &&
        candidate.data.size() == g_committedState.data.size() &&
        XData::HasActiveValueMutation(
            g_committedState.xData, candidate.xData, candidate.data.size());
    g_editingState = candidate;
    TraceStatisticalColorState(L"BEFORE_WRITE", g_editingState);
    if (!WriteEditorState(g_editingState, status, activeXMutation))
    {
        g_editorDirty = true;
        // A Host confirmation failure is not a request to rebuild, relayout,
        // or repaint the inspector.  Keep the user's candidate intact and
        // update only the status control.
        TraceStatisticalColorState(L"WRITE_FAILED_EDITING_PRESERVED", g_editingState);
        TraceStatisticalColorState(L"WRITE_FAILED_COMMITTED_UNCHANGED", g_committedState);
        TraceApplyResult(L"WRITE_FAILED", status);
        SetStatusMinimal(window, status.empty() ? L"Failed to apply editor state" : status);
        return;
    }

    // Commit the Host-confirmed representation, rather than retaining a
    // preview-only candidate.  This keeps Custom UI, native Host controls,
    // and the next Refresh on one typed color state.
    EditorState readbackState;
    if (!ReadEditorState(readbackState, status))
    {
        g_editorDirty = true;
        TraceStatisticalColorState(L"READBACK_FAILED_EDITING_PRESERVED", g_editingState);
        TraceStatisticalColorState(L"READBACK_FAILED_COMMITTED_UNCHANGED", g_committedState);
        TraceApplyResult(L"READBACK_FAILED", status);
        SetStatusMinimal(window, status.empty() ? L"Failed to confirm applied editor state" : status);
        return;
    }
    TraceStatisticalColorState(L"FULL_READBACK", readbackState);
    g_editingState = readbackState;
    g_committedState = readbackState;
    g_hasCommittedObjectState = true;
    g_editorDirty = false;
    UpdateControlsFromState(window, g_editingState, false);
    RefreshInspectorLayout(window);
    UpdatePreview(window);
    if (g_currentPage == EditorPage::Animation) UpdateFormalProgressTrackStatus(window);
    TraceStatisticalColorState(L"COMMITTED", g_committedState);
    TraceApplyResult(L"SUCCESS", L"Applied");
    SetStatusMinimal(window, L"Applied");
}

void CancelEditingState(HWND window)
{
    if (HasWorkflowContextMode())
    {
        if (!HasWorkflowInstanceBinding())
        {
            SetStatusMinimal(window, L"Workflow instance is unavailable");
            return;
        }
        if (!g_hasCommittedObjectState)
        {
            SetStatusMinimal(window, L"No committed Workflow state");
            return;
        }
        g_editingState = g_committedState;
        g_editorDirty = false;
        RefreshEditorUIFromState(window, L"Workflow Cancel");
        SetStatusMinimal(window, L"Cancelled");
        return;
    }
    std::wstring status;
    if (!HasSelectedBasicSObject(status))
    {
        SetStatusMinimal(window, status.empty() ? L"No Basic_S object selected" : status);
        return;
    }
    if (!g_hasCommittedObjectState)
    {
        SetStatusMinimal(window, L"No committed Basic_S state");
        return;
    }
    g_editingState = g_committedState;
    g_editorDirty = false;
    RefreshEditorUIFromState(window, L"Cancel");
    SetStatusMinimal(window, L"Cancelled");
}

bool IsSafeControlId(int controlId, SafeControlKind kind, WORD notification)
{
    for (size_t index = 0; index < std::size(kSafeItems); ++index)
    {
        if (controlId != SafeControlId(index) || kSafeItems[index].kind != kind) continue;
        return (kind == SafeControlKind::Edit && notification == EN_CHANGE) ||
            (kind == SafeControlKind::Combo && notification == CBN_SELCHANGE) ||
            (kind == SafeControlKind::Check && notification == BN_CLICKED);
    }
    return false;
}

void HandleObjectControlChange(HWND window, int controlId, WORD notification)
{
    if (g_updatingControls) return;
    if (controlId == kAnimationModeId && notification == CBN_SELCHANGE)
        g_animationModeControlDirty = true;
    if (controlId == kAnimationProgressId && notification == EN_CHANGE)
    {
        wchar_t text[64]{};
        GetWindowTextW(GetDlgItem(window, kAnimationProgressId), text, static_cast<int>(std::size(text)));
        int position = 0;
        if (TryParseInteger(text, 0, 100, position))
        {
            g_manualPreviewPosition = position;
            g_previewTimeSource = PreviewTimeSource::ManualProgress;
            UpdatePreview(window);
        }
        return;
    }
    if (controlId == kOpacityModeComboId && notification == CBN_SELCHANGE)
    {
        const int mode = static_cast<int>(SendMessageW(GetDlgItem(window, kOpacityModeComboId), CB_GETCURSEL, 0, 0));
        if (mode >= 0 && mode <= static_cast<int>(ColorRules::OpacityMode::EdgeEmphasis))
        {
            g_editingState.opacityRule.mode = static_cast<ColorRules::OpacityMode>(mode);
            g_editorDirty = true;
            RefreshInspectorLayout(window);
            UpdatePreview(window);
        }
        return;
    }
    const bool chartTypeChanged = controlId == kChartTypeComboId && notification == CBN_SELCHANGE;
    const bool commonEditChanged = (controlId == kWidthEditId || controlId == kHeightEditId) && notification == EN_CHANGE;
    const bool axisTitleChanged = ((controlId == kXAxisTitleEnabledId ||
        controlId == kYAxisTitleEnabledId) && notification == BN_CLICKED) ||
        ((controlId == kXAxisTitleTextId || controlId == kYAxisTitleTextId) &&
            notification == EN_CHANGE);
    const bool animationChanged = (controlId == kAnimationEnabledId && notification == BN_CLICKED) || ((controlId == kAnimationModeId || controlId == kAnimationEasingId || controlId == kAnimationRevealId || controlId == kAnimationGrowModeId) && notification == CBN_SELCHANGE) || ((controlId >= kCurvePoint1XId && controlId <= kCurvePoint2YId) && notification == EN_CHANGE);
    const bool opacityRuleChanged = (controlId == kOpacityModeComboId && notification == CBN_SELCHANGE) || ((controlId == kOpacityValueEdit1 || controlId == kOpacityValueEdit2) && notification == EN_CHANGE);
    const bool safeChanged = IsSafeControlId(controlId, SafeControlKind::Edit, notification) ||
        IsSafeControlId(controlId, SafeControlKind::Combo, notification) ||
        IsSafeControlId(controlId, SafeControlKind::Check, notification);
    const bool boxChanged = (controlId == kBoxOrientationComboId || controlId == kBoxWhiskerModeComboId) && notification == CBN_SELCHANGE ||
        (controlId == kBoxWidthEditId || controlId == kBoxFillOpacityEditId || controlId == kBoxBorderWidthEditId || controlId == kBoxMedianWidthEditId || controlId == kBoxWhiskerWidthEditId || controlId == kBoxWhiskerCapSizeEditId) && notification == EN_CHANGE;
    const bool statisticChanged = ((controlId == kMeanLineEnabledId || controlId == kAboveBelowMeanEnabledId || controlId == kMeanDifferenceAreaFillEnabledId || controlId == kSdBandEnabledId || controlId == kSdBoundaryLinesEnabledId || controlId == kRegressionEnabledId || controlId == kResidualLinesEnabledId || controlId == kRegressionFormulaEnabledId || controlId == kRegressionRSquaredEnabledId || controlId == kRegressionResidualBandEnabledId || controlId == kRegressionResidualOutlierHighlightId) && notification == BN_CLICKED) ||
        ((controlId == kMeanLineStyleComboId || controlId == kSdModeComboId || controlId == kSdBoundaryStyleComboId || controlId == kRegressionStyleComboId || controlId == kResidualLineStyleComboId || controlId == kOutlierDetectionComboId) && notification == CBN_SELCHANGE) ||
        ((controlId == kMeanLineWidthEditId || controlId == kMeanLineOpacityEditId || controlId == kMeanAreaOpacityEditId || controlId == kSdCustomMultiplierEditId || controlId == kSdBandOpacityEditId || controlId == kSdBoundaryWidthEditId || controlId == kRegressionWidthEditId || controlId == kRegressionOpacityEditId || controlId == kResidualLineWidthEditId || controlId == kResidualLineOpacityEditId || controlId == kOutlierIqrEditId || controlId == kOutlierZEditId || controlId == kOutlierSizeEditId || controlId == kRegressionResidualThresholdEditId || controlId == kRegressionResidualBandOpacityEditId) && notification == EN_CHANGE);
    const bool heatmapChanged = ((controlId == kHeatmapColumnsEditId ||
        controlId == kHeatmapCellSpacingEditId ||
        controlId == kHeatmapDefaultValueEditId ||
        controlId == kHeatmapValueLabelSizeEditId || controlId == kHeatmapRowLabelsEditId ||
        controlId == kHeatmapColumnLabelsEditId) && notification == EN_CHANGE) ||
        ((controlId == kHeatmapValueLabelsEnabledId ||
        controlId == kHeatmapCategoryLabelsEnabledId || controlId == kHeatmapLegendEnabledId) &&
        notification == BN_CLICKED) || ((controlId == kHeatmapLabelTimingComboId ||
        controlId == kHeatmapRevealPatternComboId ||
        controlId == kHeatmapRevealTimingComboId) &&
        notification == CBN_SELCHANGE);
    const bool distributionChanged = ((controlId == kDistributionExtentEditId ||
        controlId == kDistributionCurveWidthEditId || controlId == kDistributionBaselineWidthEditId ||
        controlId == kDistributionMeanWidthEditId || controlId == kDistributionSigmaWidthEditId ||
        controlId == kDistributionFillOpacityEditId || controlId == kKdeManualBandwidthEditId ||
        controlId == kKdeCurveWidthEditId || controlId == kKdeRegionOpacityEditId) && notification == EN_CHANGE) ||
        ((controlId == kDistributionBaselineEnabledId || controlId == kDistributionMeanEnabledId ||
        controlId == kDistributionSigmaEnabledId || controlId == kDistributionFillEnabledId ||
        controlId == kDistributionSigmaLabelsId || controlId == kDistributionPercentageLabelsId ||
        controlId == kKdeRegionsEnabledId || controlId == kKdeBoundariesEnabledId ||
        controlId == kKdeLabelsEnabledId) && notification == BN_CLICKED) ||
        ((controlId == kDistributionPercentageModeComboId ||
        controlId == kDistributionFitModeComboId || controlId == kKdeBandwidthModeComboId ||
        controlId == kKdeRegionSelectionComboId ||
        (controlId == kSdModeComboId && g_editingState.chartType == 6)) &&
        notification == CBN_SELCHANGE);
    if (!chartTypeChanged && !commonEditChanged && !axisTitleChanged && !safeChanged && !animationChanged && !opacityRuleChanged && !boxChanged && !statisticChanged && !heatmapChanged && !distributionChanged) return;

    EditorState candidate = g_editingState;
    std::wstring ignoredError;
    if (UpdateStateFromControls(window, candidate, ignoredError))
    {
        g_editingState = candidate;
        if (controlId == kAnimationModeId && notification == CBN_SELCHANGE)
            g_animationModeControlDirty = false;
        if (candidate.chartType == 5)
            UpdateHeatmapDerivedControls(candidate);
    }
    g_editorDirty = true;
    if (chartTypeChanged || controlId == kXAxisTitleEnabledId || controlId == kYAxisTitleEnabledId || controlId == kAnimationModeId || controlId == kAnimationEnabledId || controlId == kOpacityModeComboId || controlId == kBoxOrientationComboId || controlId == kBoxWhiskerModeComboId || controlId == kMeanLineEnabledId || controlId == kAboveBelowMeanEnabledId || controlId == kMeanDifferenceAreaFillEnabledId || controlId == kSdBandEnabledId || controlId == kSdBoundaryLinesEnabledId || controlId == kRegressionEnabledId || controlId == kResidualLinesEnabledId || controlId == kRegressionResidualBandEnabledId || controlId == kRegressionResidualOutlierHighlightId || controlId == kOutlierDetectionComboId || controlId == kHeatmapValueLabelsEnabledId || controlId == kHeatmapCategoryLabelsEnabledId || (distributionChanged && notification != EN_CHANGE))
        RefreshInspectorLayout(window);
    UpdatePreview(window);
}

struct PanelLayout
{
    RECT navigation{};
    RECT navigationSplitter{};
    RECT preview{};
    RECT inspectorSplitter{};
    RECT inspector{};
};

void ClampPanelWidths(int width)
{
    width = (std::max)(width, 0);
    const int splitterWidth = kSplitterVisualWidth * 2;
    const int minimumTotalWidth = kMinimumNavigationWidth + kMinimumPreviewWidth + kMinimumInspectorWidth + splitterWidth;
    if (width >= minimumTotalWidth)
    {
        const int maximumNavigation = (std::min)(kMaximumNavigationWidth, width - kMinimumPreviewWidth - kMinimumInspectorWidth - splitterWidth);
        g_panelLayout.navigationWidth = (std::clamp)(g_panelLayout.navigationWidth, kMinimumNavigationWidth, maximumNavigation);
        const int maximumInspector = (std::min)(kMaximumInspectorWidth, width - g_panelLayout.navigationWidth - kMinimumPreviewWidth - splitterWidth);
        g_panelLayout.inspectorWidth = (std::clamp)(g_panelLayout.inspectorWidth, kMinimumInspectorWidth, maximumInspector);
        return;
    }

    // A host can temporarily report a width below the combined minima while it is
    // being resized.  Keep every rectangle ordered and non-negative in that case.
    g_panelLayout.navigationWidth = (std::min)(kMinimumNavigationWidth, width);
    const int afterNavigation = (std::max)(width - g_panelLayout.navigationWidth - splitterWidth, 0);
    g_panelLayout.inspectorWidth = (std::min)(kMinimumInspectorWidth, afterNavigation);
}

PanelLayout CalculatePanelLayout(int width, int height)
{
    width = (std::max)(width, 0);
    height = (std::max)(height, 0);
    ClampPanelWidths(width);
    const int navigationWidth = g_panelLayout.navigationWidth;
    const int inspectorWidth = g_panelLayout.inspectorWidth;
    const int navigationSplitterLeft = navigationWidth;
    const int inspectorLeft = (std::max)(navigationSplitterLeft + kSplitterVisualWidth, width - inspectorWidth);

    PanelLayout layout;
    layout.navigation = { 0, 0, navigationSplitterLeft, height };
    layout.navigationSplitter = { navigationSplitterLeft, 0, navigationSplitterLeft + kSplitterVisualWidth, height };
    layout.preview = { navigationSplitterLeft + kSplitterVisualWidth, 0, inspectorLeft, height };
    layout.inspectorSplitter = { inspectorLeft, 0, (std::min)(inspectorLeft + kSplitterVisualWidth, width), height };
    layout.inspector = { layout.inspectorSplitter.right, 0, width, height };
    return layout;
}

ActiveSplitter HitTestSplitter(const PanelLayout& layout, int x, int y)
{
    if (y < 0 || y >= layout.navigation.bottom) return ActiveSplitter::None;
    const int leftX = layout.navigationSplitter.left;
    if (x >= leftX - kSplitterHitHalfWidth && x <= leftX + kSplitterHitHalfWidth) return ActiveSplitter::NavigationPreview;
    const int rightX = layout.inspectorSplitter.left;
    if (x >= rightX - kSplitterHitHalfWidth && x <= rightX + kSplitterHitHalfWidth) return ActiveSplitter::PreviewInspector;
    return ActiveSplitter::None;
}

void CreateNavigationPanel(HWND window, HINSTANCE instance)
{
    CreateWindowExW(0, L"STATIC", L"Navigation", WS_CHILD | WS_VISIBLE,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kNavigationTitleId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Data", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDataButtonId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Chart", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChartButtonId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Style", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStyleButtonId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Anim", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAnimationButtonId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Settings", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSettingsButtonId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Workflow", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kWorkflowButtonId)), instance, nullptr);
}

void CreatePreviewPanel(HWND window, HINSTANCE instance)
{
    // This child establishes the preview panel bounds, while the parent renders the
    // actual preview with GDI during WM_PAINT.  It must not paint an opaque surface.
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kPreviewLabelId)), instance, nullptr);
}

void CreateInspectorPanel(HWND window, HINSTANCE instance)
{
    CreateWindowExW(0, L"STATIC", L"Inspector", WS_CHILD | WS_VISIBLE,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInspectorTitleId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Basic_S connected", WS_CHILD | WS_VISIBLE,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConnectionLabelId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Status:", WS_CHILD | WS_VISIBLE,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStatusLabelId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Select a Basic_S object", WS_CHILD | WS_VISIBLE,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStatusValueId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Refresh", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDataRefreshButtonId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Add Row", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDataAddButtonId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Import Data...", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDataImportButtonId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDataApplyButtonId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCancelButtonId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Chart Type:", WS_CHILD | WS_VISIBLE,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChartTypeLabelId)), instance, nullptr);
    const HWND chartTypeCombo = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChartTypeComboId)), instance, nullptr);
    for (const wchar_t* chartType : { L"Bar", L"Line", L"Scatter", L"Polar" })
    {
        SendMessageW(chartTypeCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(chartType));
    }
    SendMessageW(chartTypeCombo, CB_SETCURSEL, 0, 0);
    CreateWindowExW(0, L"STATIC", L"Width:", WS_CHILD | WS_VISIBLE,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kWidthLabelId)), instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"600", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kWidthEditId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Height:", WS_CHILD | WS_VISIBLE,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kHeightLabelId)), instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"400", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kHeightEditId)), instance, nullptr);
    const auto createBoxLabel = [&](int id) { CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr); };
    const auto createBoxEdit = [&](int id) { CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr); };
    createBoxLabel(kBoxOrientationLabelId); const HWND boxOrientation = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kBoxOrientationComboId)),instance,nullptr);
    createBoxLabel(kBoxWhiskerModeLabelId); const HWND boxWhiskerMode = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kBoxWhiskerModeComboId)),instance,nullptr);
    createBoxLabel(kBoxWidthLabelId); createBoxEdit(kBoxWidthEditId);
    for (const int id : { kBoxFillColorLabelId, kBoxFillOpacityLabelId, kBoxBorderColorLabelId, kBoxBorderWidthLabelId, kBoxMedianColorLabelId, kBoxMedianWidthLabelId, kBoxWhiskerColorLabelId, kBoxWhiskerWidthLabelId, kBoxWhiskerCapSizeLabelId }) createBoxLabel(id);
    for (const int id : { kBoxFillOpacityEditId, kBoxBorderWidthEditId, kBoxMedianWidthEditId, kBoxWhiskerWidthEditId, kBoxWhiskerCapSizeEditId }) createBoxEdit(id);
    CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kBoxFillColorButtonId)),instance,nullptr);
    CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kBoxBorderColorButtonId)),instance,nullptr);
    CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kBoxMedianColorButtonId)),instance,nullptr);
    CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kBoxWhiskerColorButtonId)),instance,nullptr);
    for (size_t index = 0; index < std::size(kSafeItems); ++index)
    {
        const SafeItemDefinition& item = kSafeItems[index];
        CreateWindowExW(0, L"STATIC", item.label, WS_CHILD,
            0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(SafeLabelId(index))), instance, nullptr);
        DWORD style = WS_CHILD | WS_TABSTOP;
        LPCWSTR className = L"EDIT";
        if (item.kind == SafeControlKind::Combo) { className = L"COMBOBOX"; style |= CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS; }
        else if (item.kind == SafeControlKind::Check) { className = L"BUTTON"; style |= BS_AUTOCHECKBOX; }
        else style |= WS_BORDER | ES_AUTOHSCROLL;
        const HWND control = CreateWindowExW(0, className, L"", style,
            0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(SafeControlId(index))), instance, nullptr);
        for (int option = 0; option < item.optionCount; ++option) SendMessageW(control, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item.options[option]));
    }
    CreateWindowExW(0, L"BUTTON", L"Refresh", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRefreshButtonId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kApplyButtonId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Palette:", WS_CHILD,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kPaletteLabelId)), instance, nullptr);
    const HWND paletteCombo = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kPaletteComboId)), instance, nullptr);
    for (const wchar_t* palette : { L"Default", L"Warm", L"Cool", L"Monochrome" }) SendMessageW(paletteCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(palette));
    SendMessageW(paletteCombo, CB_SETCURSEL, 0, 0);
    CreateWindowExW(0, L"BUTTON", L"Use Palette", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kApplyPaletteButtonId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Reset Color Rule", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kResetPaletteButtonId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Color Mode:", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kColorModeLabelId)), instance, nullptr);
    const HWND colorMode = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kColorModeComboId)), instance, nullptr);
    for (const wchar_t* item : { L"Custom", L"Unified", L"Palette", L"Gradient by Index", L"Gradient by Value" }) SendMessageW(colorMode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
    CreateWindowExW(0, L"STATIC", L"Unified Color:", WS_CHILD, 0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUnifiedLabelId)),instance,nullptr);
    CreateWindowExW(0,L"BUTTON",L"",WS_CHILD|BS_OWNERDRAW,0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUnifiedSwatchId)),instance,nullptr);
    CreateWindowExW(0,L"BUTTON",L"Choose...",WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUnifiedChooseId)),instance,nullptr);
    CreateWindowExW(0,L"STATIC",L"Gradient Start:",WS_CHILD,0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGradientStartLabelId)),instance,nullptr);
    CreateWindowExW(0,L"BUTTON",L"",WS_CHILD|BS_OWNERDRAW,0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGradientStartSwatchId)),instance,nullptr);
    CreateWindowExW(0,L"BUTTON",L"Choose...",WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGradientStartChooseId)),instance,nullptr);
    CreateWindowExW(0,L"STATIC",L"Gradient End:",WS_CHILD,0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGradientEndLabelId)),instance,nullptr);
    CreateWindowExW(0,L"BUTTON",L"",WS_CHILD|BS_OWNERDRAW,0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGradientEndSwatchId)),instance,nullptr);
    CreateWindowExW(0,L"BUTTON",L"Choose...",WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,0,0,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGradientEndChooseId)),instance,nullptr);
    CreateWindowExW(0, L"STATIC", L"Opacity Mode:", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kOpacityModeLabelId)), instance, nullptr);
    const HWND opacityMode = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kOpacityModeComboId)), instance, nullptr);
    for (const wchar_t* item : { L"Custom", L"Unified", L"By Index", L"By Value", L"Center Emphasis", L"Edge Emphasis" }) SendMessageW(opacityMode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
    CreateWindowExW(0, L"STATIC", L"Uses per-data opacity from Data page", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kOpacityValueLabelId)), instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"100", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kOpacityValueEdit1)), instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"100", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kOpacityValueEdit2)), instance, nullptr);
    const wchar_t* animationLabels[] = { L"Enabled", L"Animation", L"Preview Position", L"Easing", L"Reveal Mode", L"Grow Mode" };
    const int animationControls[] = { kAnimationEnabledId, kAnimationModeId, kAnimationProgressId, kAnimationEasingId, kAnimationRevealId, kAnimationGrowModeId };
    for (int index = 0; index < 6; ++index) CreateWindowExW(0, L"STATIC", animationLabels[index], WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAnimationLabelBaseId + index)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(animationControls[0])), instance, nullptr);
    for (int index = 1; index < 6; ++index) { const HWND control = CreateWindowExW(index == 2 ? WS_EX_CLIENTEDGE : 0, index == 2 ? L"EDIT" : L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | (index == 2 ? ES_AUTOHSCROLL : CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS), 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(animationControls[index])), instance, nullptr); if (index == 1) for (const wchar_t* x : { L"None", L"Radial Grow", L"Directional Sweep", L"Fade", L"Center Expand" }) SendMessageW(control, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(x)); if (index == 3) for (const wchar_t* x : { L"Linear", L"Ease In", L"Ease Out", L"Ease In Out" }) SendMessageW(control, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(x)); if (index == 4) for (const wchar_t* x : { L"Simultaneous", L"Sequential" }) SendMessageW(control, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(x)); if (index == 5) for (const wchar_t* x : { L"Value", L"Width" }) SendMessageW(control, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(x)); }
    CreateWindowExW(0, L"STATIC", L"Curve Editor", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCurveNumericLabelBaseId)), instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"DataVisualizationCurveEditor", L"", WS_CHILD | WS_TABSTOP, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCurveEditorId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Reset Curve", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCurveResetButtonId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAnimationStartLabelId)), instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAnimationStartId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAnimationEndLabelId)), instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"100", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAnimationEndId)), instance, nullptr);
    for (const auto [id, text] : { std::pair{ kCurveAddPointId, L"Add Point" }, { kCurveRemovePointId, L"Remove Point" }, { kCurvePlayId, L"" }, { kCurveStopId, L"" } }) CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Loop", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCurveLoopId)), instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1.0", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCurveDurationId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCurveDurationLabelId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFormalAnimationTitleId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFormalProgressStatusId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFormalProgressExplanationId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEditorPreviewExplanationId)), instance, nullptr);
    const wchar_t* nodeLabels[] = { L"Time", L"Value", L"Incoming Tangent Angle", L"Incoming Tangent Length", L"Outgoing Tangent Angle", L"Outgoing Tangent Length", L"Tangent Mode" };
    const int nodeControls[] = { kCurveNodeTimeId, kCurveNodeValueId, kCurveInXId, kCurveInYId, kCurveOutXId, kCurveOutYId };
    for (int index = 0; index < 7; ++index) { CreateWindowExW(0, L"STATIC", nodeLabels[index], WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCurveNodeLabelBaseId + index)), instance, nullptr); if (index < 6) CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(nodeControls[index])), instance, nullptr); }
    const HWND tangentMode = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCurveTangentModeId)), instance, nullptr); SendMessageW(tangentMode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Free")); SendMessageW(tangentMode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Aligned"));
    const wchar_t* curveLabels[] = { L"Control Point 1 X", L"Control Point 1 Y", L"Control Point 2 X", L"Control Point 2 Y" };
    const int curveControls[] = { kCurvePoint1XId, kCurvePoint1YId, kCurvePoint2XId, kCurvePoint2YId };
    for (int index = 0; index < 4; ++index) { CreateWindowExW(0, L"STATIC", curveLabels[index], WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCurveNumericLabelBaseId + 1 + index)), instance, nullptr); CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(curveControls[index])), instance, nullptr); }
    CreateWindowExW(0, L"STATIC", L"Background Color:", WS_CHILD,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kBackgroundLabelId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kBackgroundPreviewId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Choose...", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kBackgroundChooseId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Separator Color:", WS_CHILD,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSeparatorLabelId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSeparatorPreviewId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Choose...", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSeparatorChooseId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Button Fill Color:", WS_CHILD,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kButtonFillLabelId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kButtonFillPreviewId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Choose...", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kButtonFillChooseId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Button Border Color:", WS_CHILD,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kButtonBorderLabelId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kButtonBorderPreviewId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Choose...", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kButtonBorderChooseId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Button Text Color:", WS_CHILD,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kButtonTextLabelId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kButtonTextPreviewId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Choose...", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kButtonTextChooseId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Button Corner Radius (0-20):", WS_CHILD,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kButtonCornerRadiusLabelId)), instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"5", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kButtonCornerRadiusEditId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Input Fill Color:", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInputFillLabelId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInputFillPreviewId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Choose...", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInputFillChooseId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Input Border Color:", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInputBorderLabelId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInputBorderPreviewId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Choose...", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInputBorderChooseId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Input Text Color:", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInputTextLabelId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInputTextPreviewId)), instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Choose...", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInputTextChooseId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Input Corner Radius (0-20):", WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInputCornerRadiusLabelId)), instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"5", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInputCornerRadiusEditId)), instance, nullptr);
    CreateWindowExW(0, L"STATIC", GetString(UIStringKey::UILanguageLabel).data(), WS_CHILD, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUILanguageLabelId)), instance, nullptr);
    const HWND languageCombo = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUILanguageComboId)), instance, nullptr);
    SendMessageW(languageCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(GetString(UIStringKey::English).data()));
    SendMessageW(languageCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(GetString(UIStringKey::TraditionalChinese).data()));
    SendMessageW(languageCombo, CB_SETCURSEL, GetUILanguage() == UILanguage::TraditionalChinese ? 1 : 0, 0);
    CreateWindowExW(0, L"BUTTON", L"Reset Default", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kResetThemeId)), instance, nullptr);
}

void ReplaceComboItems(HWND combo, std::initializer_list<UIStringKey> keys)
{
    if (!combo) return;
    const int selection = static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0));
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    for (const UIStringKey key : keys) SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(GetString(key).data()));
    if (selection >= 0 && selection < static_cast<int>(keys.size())) SendMessageW(combo, CB_SETCURSEL, selection, 0);
}

void UpdateFormalProgressTrackStatus(HWND window)
{
    const FormalProgressTrackStatus status = GetFormalProgressTrackStatus();
    const UIStringKey statusKey = status == FormalProgressTrackStatus::Animated ? UIStringKey::ProgressTrackAnimated :
        status == FormalProgressTrackStatus::Static ? UIStringKey::ProgressTrackStatic : UIStringKey::ProgressTrackUnavailable;
    const UIStringKey explanationKey = status == FormalProgressTrackStatus::Animated ? UIStringKey::FormalProgressAnimatedInstruction :
        status == FormalProgressTrackStatus::Static ? UIStringKey::FormalProgressStaticInstruction : UIStringKey::FormalProgressUnavailableInstruction;
    SetWindowTextW(GetUIControl(kFormalProgressStatusId), GetString(statusKey).data());
    SetWindowTextW(GetUIControl(kFormalProgressExplanationId), GetString(explanationKey).data());
}

void ApplyLocalizedStrings(HWND window)
{
    const auto set = [window](int id, UIStringKey key) { (void)window; SetWindowTextW(GetUIControl(id), GetString(key).data()); };
    set(kNavigationTitleId, UIStringKey::Navigation); set(kDataButtonId, UIStringKey::Data); set(kChartButtonId, UIStringKey::Chart); set(kStyleButtonId, UIStringKey::Style); set(kAnimationButtonId, UIStringKey::Animation); set(kSettingsButtonId, UIStringKey::Settings); set(kWorkflowButtonId, UIStringKey::Workflow);
    if (g_workflowLauncherWindow && IsWindow(g_workflowLauncherWindow))
        SetWindowTextW(GetDlgItem(g_workflowLauncherWindow,
            kOpenWorkflowButtonId), GetString(UIStringKey::OpenWorkflow).data());
    RefreshWorkflowWindowLocalization();
    RefreshCompositeEditorLocalization();
    RelocalizeMatrixEditor();
    set(kInspectorTitleId, UIStringKey::Inspector); set(kConnectionLabelId, UIStringKey::BasicSConnected); set(kStatusLabelId, UIStringKey::Status); set(kStatusValueId, UIStringKey::SelectBasicSObject);
    set(kDataRefreshButtonId, UIStringKey::Refresh); set(kDataAddButtonId, UIStringKey::AddRow); set(kDataApplyButtonId, UIStringKey::Apply); set(kDataImportButtonId, UIStringKey::ImportData); set(kCancelButtonId, UIStringKey::Cancel); set(kRefreshButtonId, UIStringKey::Refresh); set(kApplyButtonId, UIStringKey::Apply);
    set(kValueModeLabelId, UIStringKey::ValueMode);
    ReplaceComboItems(GetUIControl(kValueModeComboId), { UIStringKey::RawValueMode,
        UIStringKey::DifferenceValueMode, UIStringKey::ChangeRateValueMode,
        UIStringKey::DifferenceFromMeanValueMode });
    SendMessageW(GetUIControl(kValueModeComboId), CB_SETCURSEL,
        DataTransform::ValueModeToHostValue(g_editingState.valueMode), 0);
    UpdateValueModeUI();
    set(kDataXModeLabelId, UIStringKey::XDataMode);
    ReplaceComboItems(GetUIControl(kDataXModeComboId), { UIStringKey::Ordinal, UIStringKey::ExplicitX });
    SendMessageW(GetUIControl(kDataXModeComboId), CB_SETCURSEL, static_cast<int>(g_editingState.xData.mode), 0);
    set(kStyleApplyChangesButtonId, UIStringKey::ApplyChanges);
    set(kBackgroundImageSectionId, UIStringKey::BackgroundImage);
    set(kBackgroundImageEnabledId, UIStringKey::EnableBackgroundImage);
    set(kBackgroundImagePathLabelId, UIStringKey::ImagePath);
    set(kBackgroundImageBrowseId, UIStringKey::Browse);
    set(kBackgroundImageFitLabelId, UIStringKey::ImageFitMode);
    set(kBackgroundImageOpacityLabelId, UIStringKey::BackgroundImageOpacity);
    set(kBackgroundImageScaleLabelId, UIStringKey::BackgroundImageScale);
    ReplaceComboItems(GetUIControl(kBackgroundImageFitComboId), {
        UIStringKey::ImageFit, UIStringKey::ImageFill,
        UIStringKey::ImageStretch, UIStringKey::ImageOriginal });
    SendMessageW(GetUIControl(kBackgroundImageFitComboId), CB_SETCURSEL,
        static_cast<int>(g_editingState.backgroundImageFitMode), 0);
    const UIStringKey imageExplanationKeys[] = { UIStringKey::ImageFitExplanation,
        UIStringKey::ImageFillExplanation, UIStringKey::ImageStretchExplanation,
        UIStringKey::ImageOriginalExplanation };
    const int imageMode = (std::clamp)(static_cast<int>(
        g_editingState.backgroundImageFitMode), 0, 3);
    set(kBackgroundImageExplanationId, imageExplanationKeys[imageMode]);
    if (GetWindowTextLengthW(GetUIControl(kBackgroundImageStatusId)) > 0)
        set(kBackgroundImageStatusId, UIStringKey::ImageUnavailable);
    set(kChartTypeLabelId, UIStringKey::ChartType); set(kWidthLabelId, UIStringKey::Width); set(kHeightLabelId, UIStringKey::Height); set(kPaletteLabelId, UIStringKey::Palette); set(kApplyPaletteButtonId, UIStringKey::UsePalette); set(kResetPaletteButtonId, UIStringKey::ResetColorRule);
    set(kXAxisTitleLabelId, UIStringKey::XAxisTitle);
    set(kYAxisTitleLabelId, UIStringKey::YAxisTitle);
    set(kXAxisTitleEnabledId, UIStringKey::ShowXAxisTitle);
    set(kYAxisTitleEnabledId, UIStringKey::ShowYAxisTitle);
    const std::pair<int, UIStringKey> axisStyleStrings[] = {
        {kAxisStylingLabelId, UIStringKey::AxisStyling}, {kShowXAxisId, UIStringKey::ShowXAxis}, {kShowYAxisId, UIStringKey::ShowYAxis},
        {kAxisColorLabelId, UIStringKey::AxisColor}, {kAxisWidthLabelId, UIStringKey::AxisWidth}, {kAxisOpacityLabelId, UIStringKey::AxisOpacity},
        {kShowXTicksId, UIStringKey::ShowXTicks}, {kShowYTicksId, UIStringKey::ShowYTicks}, {kTickLengthLabelId, UIStringKey::TickLength},
        {kShowXLabelsId, UIStringKey::ShowXLabels}, {kShowYLabelsId, UIStringKey::ShowYLabels}, {kAxisLabelSizeLabelId, UIStringKey::AxisLabelSize},
        {kAxisLabelColorModeLabelId, UIStringKey::AxisLabelColorMode}, {kAxisLabelColorLabelId, UIStringKey::AxisLabelColor},
        {kAxisTitleSizeLabelId, UIStringKey::AxisTitleSize}, {kAxisTitleColorModeLabelId, UIStringKey::AxisTitleColorMode}, {kAxisTitleColorLabelId, UIStringKey::AxisTitleColor}
    };
    for (const auto& entry : axisStyleStrings) set(entry.first, entry.second);
    ReplaceComboItems(GetUIControl(kAxisLabelColorModeComboId), { UIStringKey::FollowAxisColor, UIStringKey::Custom });
    ReplaceComboItems(GetUIControl(kAxisTitleColorModeComboId), { UIStringKey::FollowAxisColor, UIStringKey::Custom });
    SendMessageW(GetUIControl(kAxisLabelColorModeComboId), CB_SETCURSEL, g_editingState.axisLabelColorMode, 0);
    SendMessageW(GetUIControl(kAxisTitleColorModeComboId), CB_SETCURSEL, g_editingState.axisTitleColorMode, 0);
    set(kColorModeLabelId, UIStringKey::ColorMode); set(kUnifiedLabelId, UIStringKey::UnifiedColor); set(kGradientStartLabelId, UIStringKey::GradientStart); set(kGradientEndLabelId, UIStringKey::GradientEnd); set(kOpacityModeLabelId, UIStringKey::OpacityMode); set(kOpacityValueLabelId, UIStringKey::UsesDataOpacity);
    set(kUnifiedChooseId, UIStringKey::Choose); set(kGradientStartChooseId, UIStringKey::Choose); set(kGradientEndChooseId, UIStringKey::Choose); set(kBackgroundChooseId, UIStringKey::Choose); set(kSeparatorChooseId, UIStringKey::Choose); set(kButtonFillChooseId, UIStringKey::Choose); set(kButtonBorderChooseId, UIStringKey::Choose); set(kButtonTextChooseId, UIStringKey::Choose); set(kInputFillChooseId, UIStringKey::Choose); set(kInputBorderChooseId, UIStringKey::Choose); set(kInputTextChooseId, UIStringKey::Choose);
    set(kBackgroundLabelId, UIStringKey::BackgroundColor); set(kSeparatorLabelId, UIStringKey::SeparatorColor); set(kButtonFillLabelId, UIStringKey::ButtonFillColor); set(kButtonBorderLabelId, UIStringKey::ButtonBorderColor); set(kButtonTextLabelId, UIStringKey::ButtonTextColor); set(kButtonCornerRadiusLabelId, UIStringKey::ButtonCornerRadius);
    set(kInputFillLabelId, UIStringKey::InputFillColor); set(kInputBorderLabelId, UIStringKey::InputBorderColor); set(kInputTextLabelId, UIStringKey::InputTextColor); set(kInputCornerRadiusLabelId, UIStringKey::InputCornerRadius); set(kResetThemeId, UIStringKey::ResetDefault);
    set(kUILanguageLabelId, UIStringKey::UILanguageLabel);
    ReplaceComboItems(GetDlgItem(window, kChartTypeComboId), { UIStringKey::Bar, UIStringKey::Line, UIStringKey::Scatter, UIStringKey::Polar, UIStringKey::BoxPlot, UIStringKey::Heatmap, UIStringKey::NormalDistribution });
    const std::pair<int, UIStringKey> distributionStrings[] = {
        {kDistributionFitModeLabelId, UIStringKey::DistributionFitMode},
        {kDistributionExtentLabelId, UIStringKey::DistributionExtent},
        {kDistributionCurveColorLabelId, UIStringKey::DistributionCurveColor},
        {kDistributionCurveWidthLabelId, UIStringKey::DistributionCurveWidth},
        {kDistributionBaselineEnabledId, UIStringKey::DistributionBaseline},
        {kDistributionBaselineColorLabelId, UIStringKey::DistributionBaselineColor},
        {kDistributionBaselineWidthLabelId, UIStringKey::DistributionBaselineWidth},
        {kDistributionMeanEnabledId, UIStringKey::DistributionMeanLine},
        {kDistributionMeanColorLabelId, UIStringKey::DistributionMeanLineColor},
        {kDistributionMeanWidthLabelId, UIStringKey::DistributionMeanLineWidth},
        {kDistributionSigmaEnabledId, UIStringKey::DistributionSigmaBoundaries},
        {kDistributionSigmaColorLabelId, UIStringKey::DistributionSigmaBoundaryColor},
        {kDistributionSigmaWidthLabelId, UIStringKey::DistributionSigmaBoundaryWidth},
        {kDistributionFillEnabledId, UIStringKey::DistributionIntervalFill},
        {kDistributionFillColorLabelId, UIStringKey::DistributionIntervalColor},
        {kDistributionFillOpacityLabelId, UIStringKey::DistributionIntervalOpacity},
        {kDistributionSigmaLabelsId, UIStringKey::DistributionSigmaLabels},
        {kDistributionPercentageLabelsId, UIStringKey::DistributionTheoreticalPercentages},
        {kDistributionPercentageModeLabelId, UIStringKey::DistributionPercentageDisplay},
        {kDistributionModelDescriptionId, UIStringKey::DistributionModelDescription},
        {kKdeBandwidthModeLabelId, UIStringKey::BandwidthMode},
        {kKdeManualBandwidthLabelId, UIStringKey::ManualBandwidth},
        {kKdeCurveColorLabelId, UIStringKey::KdeCurveColor},
        {kKdeCurveWidthLabelId, UIStringKey::KdeCurveWidth},
        {kKdeRegionsEnabledId, UIStringKey::KdeQuantileRegions},
        {kKdeRegionSelectionLabelId, UIStringKey::QuantileRegion},
        {kKdeBoundariesEnabledId, UIStringKey::QuantileBoundaries},
        {kKdeLabelsEnabledId, UIStringKey::QuantileLabels},
        {kKdeRegionColorLabelId, UIStringKey::KdeRegionColor},
        {kKdeRegionOpacityLabelId, UIStringKey::KdeRegionOpacity}
    };
    for (const auto& entry : distributionStrings) set(entry.first, entry.second);
    ReplaceComboItems(GetUIControl(kDistributionPercentageModeComboId), {
        UIStringKey::DistributionCumulative, UIStringKey::DistributionRegion });
    ReplaceComboItems(GetUIControl(kDistributionFitModeComboId), {
        UIStringKey::NormalModel, UIStringKey::KernelDensityEstimate,
        UIStringKey::NormalKdeOverlay });
    ReplaceComboItems(GetUIControl(kKdeBandwidthModeComboId), {
        UIStringKey::Automatic, UIStringKey::Manual });
    ReplaceComboItems(GetUIControl(kKdeRegionSelectionComboId), {
        UIStringKey::Central50, UIStringKey::Central95 });
    set(kDistributionStatusId, UIStringKey::DistributionDegenerate);
    set(kBoxOrientationLabelId, UIStringKey::BoxOrientation); set(kBoxWhiskerModeLabelId, UIStringKey::WhiskerMode); set(kBoxWidthLabelId, UIStringKey::BoxWidth);
    set(kHeatmapRowsLabelId, UIStringKey::HeatmapRows);
    set(kHeatmapColumnsLabelId, UIStringKey::HeatmapColumns);
    set(kHeatmapLowColorLabelId, UIStringKey::HeatmapLowColor);
    set(kHeatmapHighColorLabelId, UIStringKey::HeatmapHighColor);
    set(kHeatmapCellSpacingLabelId, UIStringKey::HeatmapCellSpacing);
    set(kHeatmapValueLabelsEnabledId, UIStringKey::HeatmapValueLabels);
    set(kHeatmapValueLabelColorLabelId, UIStringKey::HeatmapValueLabelColor);
    set(kHeatmapValueLabelSizeLabelId, UIStringKey::HeatmapValueLabelSize);
    set(kHeatmapCategoryLabelsEnabledId, UIStringKey::HeatmapCategoryLabels);
    set(kHeatmapRowLabelsLabelId, UIStringKey::HeatmapRowLabels);
    set(kHeatmapColumnLabelsLabelId, UIStringKey::HeatmapColumnLabels);
    set(kHeatmapLegendEnabledId, UIStringKey::HeatmapLegend);
    set(kHeatmapLabelTimingLabelId, UIStringKey::HeatmapLabelTiming);
    ReplaceComboItems(GetUIControl(kHeatmapLabelTimingComboId),
        { UIStringKey::HeatmapWithCells, UIStringKey::HeatmapAfterCells });
    set(kHeatmapDefaultValueLabelId, UIStringKey::HeatmapDefaultValue);
    set(kHeatmapRevealPatternLabelId, UIStringKey::HeatmapRevealPattern);
    set(kHeatmapRevealTimingLabelId, UIStringKey::HeatmapRevealTiming);
    ReplaceComboItems(GetUIControl(kHeatmapRevealPatternComboId), {
        UIStringKey::HeatmapCell, UIStringKey::HeatmapRow,
        UIStringKey::HeatmapColumn });
    ReplaceComboItems(GetUIControl(kHeatmapRevealTimingComboId), {
        UIStringKey::HeatmapTogether, UIStringKey::HeatmapSequential });
    SetWindowTextW(GetUIControl(kHeatmapExpectedCountId),
        BuildHeatmapMatrixStatus(g_editingState).c_str());
    ReplaceComboItems(GetUIControl(kBoxOrientationComboId), { UIStringKey::Vertical, UIStringKey::Horizontal });
    ReplaceComboItems(GetUIControl(kBoxWhiskerModeComboId), { UIStringKey::MinMax, UIStringKey::Iqr15 });
    set(kBarBaselineModeLabelId, UIStringKey::BarBaselineMode); set(kCustomBarBaselineLabelId, UIStringKey::CustomBarBaseline);
    ReplaceComboItems(GetUIControl(kBarBaselineModeComboId), { UIStringKey::ZeroBaseline, UIStringKey::MeanBaseline, UIStringKey::PreviousValueBaseline, UIStringKey::CustomBaselineMode });
    set(kBarColorModeLabelId, UIStringKey::BarColorMode); set(kPositiveBarColorLabelId, UIStringKey::PositiveBarColor); set(kNegativeBarColorLabelId, UIStringKey::NegativeBarColor);
    set(kCurveEnabledId, UIStringKey::EnableCurveFitting);
    set(kCurveSectionLabelId, UIStringKey::CurveFitting);
    set(kCurveModelLabelId, UIStringKey::CurveModel);
    ReplaceComboItems(GetUIControl(kCurveModelComboId), { UIStringKey::None,
        UIStringKey::Linear, UIStringKey::Polynomial, UIStringKey::MovingAverage });
    SendMessageW(GetUIControl(kCurveModelComboId), CB_SETCURSEL,
        g_editingState.curveModel, 0);
    set(kPolynomialDegreeLabelId, UIStringKey::PolynomialDegree);
    ReplaceComboItems(GetUIControl(kPolynomialDegreeComboId), {
        UIStringKey::None, UIStringKey::None, UIStringKey::None, UIStringKey::None });
    for (int index = 0; index < 4; ++index)
    {
        const std::wstring degree = std::to_wstring(index + 2);
        SendMessageW(GetUIControl(kPolynomialDegreeComboId), CB_DELETESTRING, index, 0);
        SendMessageW(GetUIControl(kPolynomialDegreeComboId), CB_INSERTSTRING, index,
            reinterpret_cast<LPARAM>(degree.c_str()));
    }
    SendMessageW(GetUIControl(kPolynomialDegreeComboId), CB_SETCURSEL,
        g_editingState.polynomialDegree - 2, 0);
    set(kMovingAverageWindowLabelId, UIStringKey::MovingAverageWindow);
    set(kCurveBasisLabelId, UIStringKey::FittingBasis);
    set(kCurveFitModeLabelId, UIStringKey::CurveFitMode);
    set(kUseFittedParametersId, UIStringKey::UseFittedParameters);
    ReplaceComboItems(GetUIControl(kCurveFitModeComboId), {
        UIStringKey::Automatic, UIStringKey::Manual });
    SendMessageW(GetUIControl(kCurveFitModeComboId), CB_SETCURSEL,
        g_editingState.curveFitMode, 0);
    UpdateCurveBasisDescription();
    const std::pair<int, UIStringKey> curveStyleStrings[] = {
        {kCurveColorLabelId, UIStringKey::CurveColor},
        {kCurveWidthLabelId, UIStringKey::CurveWidth},
        {kCurveOpacityLabelId, UIStringKey::CurveOpacity},
        {kShowCurveEquationId, UIStringKey::ShowEquation},
        {kShowCurveRSquaredId, UIStringKey::ShowCurveRSquared},
        {kShowAdjustedCurveRSquaredId, UIStringKey::ShowAdjustedRSquared},
        {kCurveInfoPositionLabelId, UIStringKey::ModelInfoPosition},
        {kCurveInfoSizeLabelId, UIStringKey::CurveInfoSize}
    };
    for (const auto& entry : curveStyleStrings) set(entry.first, entry.second);
    set(kFunctionSectionLabelId, UIStringKey::FunctionPlotting);
    set(kFunctionEnabledId, UIStringKey::EnableFunctionPlotting);
    set(kFunctionExpressionLabelId, UIStringKey::FunctionExpression);
    set(kFunctionXMinLabelId, UIStringKey::XMinimum);
    set(kFunctionXMaxLabelId, UIStringKey::XMaximum);
    set(kFunctionViewportModeLabelId, UIStringKey::FunctionViewport);
    set(kFunctionViewportYMinLabelId, UIStringKey::ViewportYMinimum);
    set(kFunctionViewportYMaxLabelId, UIStringKey::ViewportYMaximum);
    ReplaceComboItems(GetUIControl(kFunctionViewportModeComboId), {
        UIStringKey::AutoCombined, UIStringKey::DataOnly,
        UIStringKey::FunctionOnly, UIStringKey::Manual });
    SendMessageW(GetUIControl(kFunctionViewportModeComboId), CB_SETCURSEL,
        static_cast<int>(g_editingState.functionViewportMode), 0);
    set(kFunctionEditorButtonId, UIStringKey::FunctionEditor);
    const std::pair<int, UIStringKey> functionStyleStrings[] = {
        {kFunctionColorLabelId, UIStringKey::FunctionColor},
        {kFunctionWidthLabelId, UIStringKey::FunctionWidth},
        {kFunctionOpacityLabelId, UIStringKey::FunctionOpacity},
        {kShowAsymptotesId, UIStringKey::ShowAsymptotes},
        {kAsymptoteColorLabelId, UIStringKey::AsymptoteColor},
        {kAsymptoteWidthLabelId, UIStringKey::AsymptoteWidth},
        {kAsymptoteOpacityLabelId, UIStringKey::AsymptoteOpacity}
    };
    for (const auto& entry : functionStyleStrings) set(entry.first, entry.second);
    UpdateFunctionStatus(g_editingState);
    ReplaceComboItems(GetUIControl(kCurveInfoPositionComboId), {
        UIStringKey::TopLeft, UIStringKey::TopRight,
        UIStringKey::BottomLeft, UIStringKey::BottomRight });
    SendMessageW(GetUIControl(kCurveInfoPositionComboId), CB_SETCURSEL,
        g_editingState.curveInfoPosition, 0);
    ReplaceComboItems(GetUIControl(kBarColorModeComboId), { UIStringKey::SeriesBarColor, UIStringKey::BaselineSign, UIStringKey::ChangeDirection });
    const std::pair<int, UIStringKey> boxStyleLabels[] = { { kBoxFillColorLabelId, UIStringKey::BoxFillColor }, { kBoxFillOpacityLabelId, UIStringKey::BoxFillOpacity }, { kBoxBorderColorLabelId, UIStringKey::BoxBorderColor }, { kBoxBorderWidthLabelId, UIStringKey::BoxBorderWidth }, { kBoxMedianColorLabelId, UIStringKey::MedianColor }, { kBoxMedianWidthLabelId, UIStringKey::MedianWidth }, { kBoxWhiskerColorLabelId, UIStringKey::WhiskerColor }, { kBoxWhiskerWidthLabelId, UIStringKey::WhiskerWidth }, { kBoxWhiskerCapSizeLabelId, UIStringKey::WhiskerCapSize } };
    for (const auto& label : boxStyleLabels) set(label.first, label.second);
    const std::pair<int, UIStringKey> statisticLabels[] = {
        { kMeanLineEnabledId, UIStringKey::MeanLine }, { kMeanLineColorLabelId, UIStringKey::MeanLineColor }, { kMeanLineWidthLabelId, UIStringKey::MeanLineWidth }, { kMeanLineOpacityLabelId, UIStringKey::MeanLineOpacity }, { kMeanLineStyleLabelId, UIStringKey::MeanLineStyle },
        { kAboveBelowMeanEnabledId, UIStringKey::AboveBelowMeanColoring }, { kAboveMeanColorLabelId, UIStringKey::AboveMeanColor }, { kBelowMeanColorLabelId, UIStringKey::BelowMeanColor },
        { kMeanDifferenceAreaFillEnabledId, UIStringKey::MeanDifferenceAreaFill }, { kMeanAreaOpacityLabelId, UIStringKey::MeanAreaOpacity },
        { kSdBandEnabledId, UIStringKey::StandardDeviationBand }, { kSdModeLabelId, UIStringKey::StandardDeviationMode }, { kSdCustomMultiplierLabelId, UIStringKey::StandardDeviationCustomMultiplier },
        { kSdBandColorLabelId, UIStringKey::StandardDeviationBandColor }, { kSdBandOpacityLabelId, UIStringKey::StandardDeviationBandOpacity }, { kSdBoundaryLinesEnabledId, UIStringKey::StandardDeviationBoundaryLines },
        { kSdBoundaryColorLabelId, UIStringKey::StandardDeviationBoundaryLineColor }, { kSdBoundaryWidthLabelId, UIStringKey::StandardDeviationBoundaryLineWidth }, { kSdBoundaryStyleLabelId, UIStringKey::StandardDeviationBoundaryLineStyle },
        { kRegressionEnabledId, UIStringKey::RegressionLine }, { kRegressionColorLabelId, UIStringKey::RegressionColor }, { kRegressionWidthLabelId, UIStringKey::RegressionWidth }, { kRegressionOpacityLabelId, UIStringKey::RegressionOpacity }, { kRegressionStyleLabelId, UIStringKey::RegressionStyle },
        { kRegressionFormulaEnabledId, UIStringKey::RegressionFormula },
        { kRegressionRSquaredEnabledId, UIStringKey::RegressionRSquared },
        { kRegressionResidualBandEnabledId, UIStringKey::RegressionResidualBand },
        { kRegressionResidualThresholdLabelId, UIStringKey::ResidualThresholdMultiplier },
        { kRegressionResidualBandColorLabelId, UIStringKey::ResidualBandColor },
        { kRegressionResidualBandOpacityLabelId, UIStringKey::ResidualBandOpacity },
        { kRegressionResidualOutlierHighlightId, UIStringKey::OutlierHighlight },
        { kRegressionResidualThresholdHelpId, UIStringKey::ResidualThresholdHelp },
        { kRegressionResidualOutlierHelpId, UIStringKey::ResidualOutlierHelp },
        { kResidualLinesEnabledId, UIStringKey::ResidualLines }, { kResidualLineColorLabelId, UIStringKey::ResidualLineColor }, { kResidualLineWidthLabelId, UIStringKey::ResidualLineWidth }, { kResidualLineOpacityLabelId, UIStringKey::ResidualLineOpacity }, { kResidualLineStyleLabelId, UIStringKey::ResidualLineStyle },
        { kOutlierDetectionLabelId, UIStringKey::OutlierDetection }, { kOutlierIqrLabelId, UIStringKey::IqrThreshold }, { kOutlierZLabelId, UIStringKey::ZThreshold }, { kOutlierColorLabelId, UIStringKey::OutlierColor }, { kOutlierSizeLabelId, UIStringKey::OutlierSize }
    };
    for (const auto& label : statisticLabels) set(label.first, label.second);
    ReplaceComboItems(GetUIControl(kMeanLineStyleComboId), { UIStringKey::Solid, UIStringKey::Dashed, UIStringKey::Dotted });
    ReplaceComboItems(GetUIControl(kRegressionStyleComboId), { UIStringKey::Solid, UIStringKey::Dashed, UIStringKey::Dotted });
    ReplaceComboItems(GetUIControl(kResidualLineStyleComboId), { UIStringKey::Solid, UIStringKey::Dashed, UIStringKey::Dotted });
    ReplaceComboItems(GetUIControl(kSdModeComboId), { UIStringKey::SampleStandardDeviation, UIStringKey::PopulationStandardDeviation });
    ReplaceComboItems(GetUIControl(kSdBoundaryStyleComboId), { UIStringKey::Solid, UIStringKey::Dashed, UIStringKey::Dotted });
    ReplaceComboItems(GetUIControl(kOutlierDetectionComboId), { UIStringKey::Off, UIStringKey::Iqr, UIStringKey::ZScore });
    ReplaceComboItems(GetDlgItem(window, kPaletteComboId), { UIStringKey::Default, UIStringKey::Warm, UIStringKey::Cool, UIStringKey::Monochrome });
    ReplaceComboItems(GetDlgItem(window, kColorModeComboId), { UIStringKey::Custom, UIStringKey::Unified, UIStringKey::Palette, UIStringKey::GradientByIndex, UIStringKey::GradientByValue });
    ReplaceComboItems(GetDlgItem(window, kOpacityModeComboId), { UIStringKey::Custom, UIStringKey::Unified, UIStringKey::ByIndex, UIStringKey::ByValue, UIStringKey::CenterEmphasis, UIStringKey::EdgeEmphasis });
    const UIStringKey safeLabels[] = { UIStringKey::BackgroundBorderThickness, UIStringKey::BackgroundBorderOpacity, UIStringKey::GridRows, UIStringKey::GridColumns, UIStringKey::BarSpacing, UIStringKey::LineStyle, UIStringKey::MarkerShape, UIStringKey::MarkerSize, UIStringKey::PolarMode, UIStringKey::SliceBorder, UIStringKey::BorderWidth, UIStringKey::StartAngle, UIStringKey::Direction, UIStringKey::InnerRadius };
    for (size_t index = 0; index < std::size(safeLabels); ++index) set(SafeLabelId(index), safeLabels[index]);
    const UIStringKey animationLabels[] = { UIStringKey::Enabled, UIStringKey::Animation, UIStringKey::PreviewPosition, UIStringKey::Easing, UIStringKey::RevealMode, UIStringKey::GrowMode };
    for (size_t index = 0; index < std::size(animationLabels); ++index) set(kAnimationLabelBaseId + static_cast<int>(index), animationLabels[index]);
    PopulateAnimationModeCombo(g_editingState);
    ReplaceComboItems(GetDlgItem(window, kAnimationEasingId), { UIStringKey::Linear, UIStringKey::EaseIn, UIStringKey::EaseOut, UIStringKey::EaseInOut });
    ReplaceComboItems(GetDlgItem(window, kAnimationRevealId), { UIStringKey::Simultaneous, UIStringKey::Sequential });
    ReplaceComboItems(GetDlgItem(window, kAnimationGrowModeId), { UIStringKey::Value, UIStringKey::GrowWidth });
    set(kCurveNumericLabelBaseId, UIStringKey::CurveEditor); set(kCurveResetButtonId, UIStringKey::ResetCurve);
    set(kCurveNumericLabelBaseId + 1, UIStringKey::ControlPoint1X); set(kCurveNumericLabelBaseId + 2, UIStringKey::ControlPoint1Y); set(kCurveNumericLabelBaseId + 3, UIStringKey::ControlPoint2X); set(kCurveNumericLabelBaseId + 4, UIStringKey::ControlPoint2Y);
    set(kCurveAddPointId, UIStringKey::AddPoint); set(kCurveRemovePointId, UIStringKey::RemovePoint); set(kCurvePlayId, UIStringKey::PreviewPlay); set(kCurveStopId, UIStringKey::PreviewStop); set(kCurveLoopId, UIStringKey::Loop);
    set(kAnimationStartLabelId, UIStringKey::StartValue); set(kAnimationEndLabelId, UIStringKey::EndValue); set(kCurveDurationLabelId, UIStringKey::PreviewDuration);
    set(kFormalAnimationTitleId, UIStringKey::FormalAnimation); set(kEditorPreviewExplanationId, UIStringKey::EditorPreviewExplanation);
    UpdateFormalProgressTrackStatus(window);
    const UIStringKey nodeKeys[] = { UIStringKey::Time, UIStringKey::Value, UIStringKey::IncomingTangent, UIStringKey::IncomingTangent, UIStringKey::OutgoingTangent, UIStringKey::OutgoingTangent, UIStringKey::TangentMode };
    for (int index = 0; index < 7; ++index) set(kCurveNodeLabelBaseId + index, nodeKeys[index]);
    ReplaceComboItems(GetDlgItem(window, kCurveTangentModeId), { UIStringKey::Free, UIStringKey::Aligned });
    ReplaceComboItems(GetDlgItem(window, kUILanguageComboId), { UIStringKey::English, UIStringKey::TraditionalChinese });
    SendMessageW(GetDlgItem(window, kUILanguageComboId), CB_SETCURSEL, GetUILanguage() == UILanguage::TraditionalChinese ? 1 : 0, 0);
    for (const DataRowControls& row : g_dataRows) { SetWindowTextW(row.colorButton, GetString(UIStringKey::Color).data()); SetWindowTextW(row.removeButton, GetString(UIStringKey::Remove).data()); }
    RelocalizeFunctionEditor();
    RefreshInspectorPaint(window, true);
}

void CreatePanels(HWND window)
{
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    CreateNavigationPanel(window, instance);
    CreatePreviewPanel(window, instance);
    CreateInspectorPanel(window, instance);
    WNDCLASSW pageClass{}; pageClass.lpfnWndProc = PageContainerWndProc; pageClass.hInstance = instance; pageClass.lpszClassName = L"DataVisualizationPageContainer";
    RegisterClassW(&pageClass);
    const HWND viewport = CreateWindowExW(WS_EX_CONTROLPARENT, pageClass.lpszClassName, L"", WS_CHILD | WS_VISIBLE | InspectorPaintPolicy::kPageRequiredStyle,
        0, 0, 0, 0, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInspectorViewportId)), instance, nullptr);
    RegisterUIControl(viewport);
    const HWND settingsPage = CreateWindowExW(0, pageClass.lpszClassName, L"", WS_CHILD | InspectorPaintPolicy::kPageRequiredStyle,
        0, 0, 0, 0, viewport, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSettingsPageId)), instance, nullptr);
    RegisterUIControl(settingsPage);
    for (const int id : kSettingsControlIds)
    {
        const HWND control = GetUIControl(id);
        SetParent(control, settingsPage);
        RegisterUIControl(control);
        ShowWindow(control, SW_SHOW);
    }
    const HWND animationPage = CreateWindowExW(0, pageClass.lpszClassName, L"", WS_CHILD | InspectorPaintPolicy::kPageRequiredStyle,
        0, 0, 0, 0, viewport, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAnimationPageId)), instance, nullptr);
    RegisterUIControl(animationPage);
    for (const int id : kAnimationControlIds)
    {
        const HWND control = GetUIControl(id);
        SetParent(control, animationPage);
        RegisterUIControl(control);
        ShowWindow(control, SW_SHOW);
    }
    const auto createPage = [&](int id)
    {
        const HWND page = CreateWindowExW(0, pageClass.lpszClassName, L"", WS_CHILD | InspectorPaintPolicy::kPageRequiredStyle,
            0, 0, 0, 0, viewport, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
        RegisterUIControl(page);
        return page;
    };
    const HWND dataPage = createPage(kDataPageId);
    const HWND chartPage = createPage(kChartPageId);
    const HWND stylePage = createPage(kStylePageId);
    // SafeItems used to be reparented on every Chart/Style page switch.  Give
    // each HWND one permanent owner so visibility, routing, and page-local
    // geometry cannot depend on which page happened to be visited last.
    for (size_t index = 0; index < std::size(kSafeItems); ++index)
    {
        const HWND parent = IsChartOwnedSafeItem(index) ? chartPage :
            IsStyleOwnedSafeItem(index) ? stylePage : nullptr;
        assert(parent != nullptr);
        for (const int id : { SafeLabelId(index), SafeControlId(index) })
        {
            const HWND control = GetUIControl(id);
            assert(control != nullptr);
            if (control != nullptr && parent != nullptr)
            {
                SetParent(control, parent);
                RegisterUIControl(control);
                ShowWindow(control, SW_HIDE);
            }
        }
    }
    for (const int id : kDataControlIds) { const HWND control = GetUIControl(id); SetParent(control, dataPage); RegisterUIControl(control); ShowWindow(control, SW_SHOW); }
    RegisterUIControl(CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
        0, 0, 0, 0, dataPage,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kValueModeLabelId)), instance, nullptr));
    const HWND valueModeCombo = CreateWindowExW(0, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST |
        CBS_OWNERDRAWFIXED | CBS_HASSTRINGS,
        0, 0, 0, 0, dataPage,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kValueModeComboId)), instance, nullptr);
    RegisterUIControl(valueModeCombo);
    RegisterUIControl(CreateWindowExW(0, L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        0, 0, 0, 0, dataPage,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kValueModeDescriptionId)), instance, nullptr));
    RegisterUIControl(CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, dataPage,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDataXModeLabelId)), instance, nullptr));
    const HWND xModeCombo = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS,
        0, 0, 0, 0, dataPage, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDataXModeComboId)), instance, nullptr);
    RegisterUIControl(xModeCombo);
    SendMessageW(xModeCombo, CB_SETCURSEL, 0, 0);
    for (const int id : kChartControlIds) { const HWND control = GetUIControl(id); SetParent(control, chartPage); RegisterUIControl(control); ShowWindow(control, SW_SHOW); }
    const auto createHeatmapLabel = [&](int id) {
        RegisterUIControl(CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 0, 0,
            chartPage, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr));
    };
    const auto createHeatmapEdit = [&](int id, bool multiline = false) {
        DWORD style = WS_CHILD | WS_TABSTOP | (multiline
            ? ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN
            : ES_AUTOHSCROLL);
        RegisterUIControl(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", style,
            0, 0, 0, 0, chartPage,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr));
    };
    for (const int id : { kHeatmapRowsLabelId, kHeatmapColumnsLabelId,
        kHeatmapLowColorLabelId, kHeatmapHighColorLabelId,
        kHeatmapCellSpacingLabelId, kHeatmapValueLabelColorLabelId,
        kHeatmapValueLabelSizeLabelId, kHeatmapRowLabelsLabelId,
        kHeatmapColumnLabelsLabelId, kHeatmapLabelTimingLabelId,
        kHeatmapDefaultValueLabelId, kHeatmapRevealPatternLabelId,
        kHeatmapRevealTimingLabelId }) createHeatmapLabel(id);
    createHeatmapEdit(kHeatmapRowsEditId); createHeatmapEdit(kHeatmapColumnsEditId);
    createHeatmapEdit(kHeatmapCellSpacingEditId); createHeatmapEdit(kHeatmapValueLabelSizeEditId);
    createHeatmapEdit(kHeatmapDefaultValueEditId);
    createHeatmapEdit(kHeatmapRowLabelsEditId, true);
    createHeatmapEdit(kHeatmapColumnLabelsEditId, true);
    RegisterUIControl(CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 0, 0,
        chartPage, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kHeatmapExpectedCountId)), instance, nullptr));
    for (const int id : { kHeatmapLowColorButtonId, kHeatmapHighColorButtonId,
        kHeatmapValueLabelColorButtonId })
        RegisterUIControl(CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP |
            BS_OWNERDRAW, 0, 0, 0, 0, chartPage,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr));
    for (const int id : { kHeatmapValueLabelsEnabledId,
        kHeatmapCategoryLabelsEnabledId, kHeatmapLegendEnabledId })
        RegisterUIControl(CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP |
            BS_AUTOCHECKBOX, 0, 0, 0, 0, chartPage,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr));
    RegisterUIControl(CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP |
        CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 0, 0, 0, 0,
        chartPage, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kHeatmapLabelTimingComboId)),
        instance, nullptr));
    for (const int id : { kHeatmapRevealPatternComboId,
        kHeatmapRevealTimingComboId })
        RegisterUIControl(CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP |
            CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 0, 0, 0, 0,
            chartPage, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            instance, nullptr));
    SendMessageW(GetUIControl(kHeatmapRowsEditId), EM_SETREADONLY, TRUE, 0);
    const auto createBarChartLabel = [&](int id) { RegisterUIControl(CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 0, 0, chartPage, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr)); };
    const auto createBarChartCombo = [&](int id) { RegisterUIControl(CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 0, 0, 0, 0, chartPage, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr)); };
    createBarChartLabel(kBarBaselineModeLabelId); createBarChartCombo(kBarBaselineModeComboId);
    createBarChartLabel(kCustomBarBaselineLabelId);
    RegisterUIControl(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, chartPage, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCustomBarBaselineEditId)), instance, nullptr));
    const auto createAxisTitleLabel = [&](int id)
    {
        RegisterUIControl(CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
            0, 0, 0, 0, chartPage, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr));
    };
    const auto createAxisTitleCheck = [&](int id)
    {
        RegisterUIControl(CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE |
            WS_TABSTOP | BS_AUTOCHECKBOX, 0, 0, 0, 0, chartPage,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr));
    };
    const auto createAxisTitleEdit = [&](int id)
    {
        const HWND edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0,
            chartPage, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
        RegisterUIControl(edit);
        SendMessageW(edit, EM_SETLIMITTEXT, kAxisTitleMaximumLength, 0);
    };
    createAxisTitleLabel(kXAxisTitleLabelId); createAxisTitleCheck(kXAxisTitleEnabledId);
    createAxisTitleEdit(kXAxisTitleTextId); createAxisTitleLabel(kYAxisTitleLabelId);
    createAxisTitleCheck(kYAxisTitleEnabledId); createAxisTitleEdit(kYAxisTitleTextId);
    const auto createCurveChartCheck = [&](int id)
    {
        RegisterUIControl(CreateWindowExW(0, L"BUTTON", L"", WS_CHILD |
            WS_TABSTOP | BS_AUTOCHECKBOX, 0, 0, 0, 0, chartPage,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr));
    };
    const auto createCurveChartEdit = [&](int id)
    {
        RegisterUIControl(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, chartPage,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr));
    };
    createCurveChartCheck(kCurveEnabledId);
    createBarChartLabel(kCurveSectionLabelId);
    createBarChartLabel(kCurveModelLabelId); createBarChartCombo(kCurveModelComboId);
    createBarChartLabel(kCurveBasisLabelId);
    RegisterUIControl(CreateWindowExW(0, L"STATIC", L"", WS_CHILD | SS_LEFT,
        0, 0, 0, 0, chartPage,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCurveBasisDescriptionId)),
        instance, nullptr));
    createBarChartLabel(kCurveFitModeLabelId); createBarChartCombo(kCurveFitModeComboId);
    createBarChartLabel(kPolynomialDegreeLabelId); createBarChartCombo(kPolynomialDegreeComboId);
    createBarChartLabel(kMovingAverageWindowLabelId); createCurveChartEdit(kMovingAverageWindowEditId);
    for (int index = 0; index < 6; ++index)
    {
        createBarChartLabel(kManualCoefficientLabelBaseId + index);
        createCurveChartEdit(kManualCoefficientEditBaseId + index);
    }
    RegisterUIControl(CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP |
        BS_OWNERDRAW, 0, 0, 0, 0, chartPage,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUseFittedParametersId)),
        instance, nullptr));
    createBarChartLabel(kFunctionSectionLabelId);
    createCurveChartCheck(kFunctionEnabledId);
    createBarChartLabel(kFunctionExpressionLabelId);
    createCurveChartEdit(kFunctionExpressionEditId);
    SendMessageW(GetUIControl(kFunctionExpressionEditId), EM_SETLIMITTEXT, 512, 0);
    createBarChartLabel(kFunctionXMinLabelId); createCurveChartEdit(kFunctionXMinEditId);
    createBarChartLabel(kFunctionXMaxLabelId); createCurveChartEdit(kFunctionXMaxEditId);
    createBarChartLabel(kFunctionViewportModeLabelId);
    createBarChartCombo(kFunctionViewportModeComboId);
    createBarChartLabel(kFunctionViewportYMinLabelId);
    createCurveChartEdit(kFunctionViewportYMinEditId);
    createBarChartLabel(kFunctionViewportYMaxLabelId);
    createCurveChartEdit(kFunctionViewportYMaxEditId);
    RegisterUIControl(CreateWindowExW(0, L"STATIC", L"", WS_CHILD | SS_LEFT,
        0, 0, 0, 0, chartPage,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFunctionStatusId)), instance, nullptr));
    RegisterUIControl(CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP |
        BS_OWNERDRAW, 0, 0, 0, 0, chartPage,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFunctionEditorButtonId)),
        instance, nullptr));
    for (const int id : kStyleControlIds) { const HWND control = GetUIControl(id); SetParent(control, stylePage); RegisterUIControl(control); ShowWindow(control, SW_SHOW); }
    // Statistical styling controls are born in StylePage.  Their parent never
    // changes; contextual behavior is strictly ShowWindow-based.
    const auto createStatisticLabel = [&](int id)
    {
        RegisterUIControl(CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 0, 0, stylePage,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr));
    };
    const auto createStatisticEdit = [&](int id)
    {
        RegisterUIControl(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, stylePage,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr));
    };
    const auto createStatisticButton = [&](int id, DWORD style)
    {
        RegisterUIControl(CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | style, 0, 0, 0, 0, stylePage,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr));
    };
    const auto createStatisticCombo = [&](int id)
    {
        RegisterUIControl(CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, 0, 0, 0, 0, stylePage,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr));
    };
    createStatisticLabel(kBarColorModeLabelId); createStatisticCombo(kBarColorModeComboId);
    createStatisticLabel(kPositiveBarColorLabelId); createStatisticButton(kPositiveBarColorButtonId, BS_OWNERDRAW);
    createStatisticLabel(kNegativeBarColorLabelId); createStatisticButton(kNegativeBarColorButtonId, BS_OWNERDRAW);
    createStatisticLabel(kBackgroundImageSectionId);
    createStatisticButton(kBackgroundImageEnabledId, BS_AUTOCHECKBOX);
    createStatisticLabel(kBackgroundImagePathLabelId); createStatisticEdit(kBackgroundImagePathEditId);
    createStatisticButton(kBackgroundImageBrowseId, BS_OWNERDRAW);
    createStatisticLabel(kBackgroundImageFitLabelId); createStatisticCombo(kBackgroundImageFitComboId);
    createStatisticLabel(kBackgroundImageOpacityLabelId); createStatisticEdit(kBackgroundImageOpacityEditId);
    createStatisticLabel(kBackgroundImageScaleLabelId); createStatisticEdit(kBackgroundImageScaleEditId);
    createStatisticLabel(kBackgroundImageExplanationId); createStatisticLabel(kBackgroundImageStatusId);
    createStatisticLabel(kCurveColorLabelId); createStatisticButton(kCurveColorButtonId, BS_OWNERDRAW);
    createStatisticLabel(kCurveWidthLabelId); createStatisticEdit(kCurveWidthEditId);
    createStatisticLabel(kCurveOpacityLabelId); createStatisticEdit(kCurveOpacityEditId);
    createStatisticButton(kShowCurveEquationId, BS_AUTOCHECKBOX);
    createStatisticButton(kShowCurveRSquaredId, BS_AUTOCHECKBOX);
    createStatisticButton(kShowAdjustedCurveRSquaredId, BS_AUTOCHECKBOX);
    createStatisticLabel(kCurveInfoPositionLabelId); createStatisticCombo(kCurveInfoPositionComboId);
    createStatisticLabel(kCurveInfoSizeLabelId); createStatisticEdit(kCurveInfoSizeEditId);
    createStatisticLabel(kFunctionColorLabelId); createStatisticButton(kFunctionColorButtonId, BS_OWNERDRAW);
    createStatisticLabel(kFunctionWidthLabelId); createStatisticEdit(kFunctionWidthEditId);
    createStatisticLabel(kFunctionOpacityLabelId); createStatisticEdit(kFunctionOpacityEditId);
    createStatisticButton(kShowAsymptotesId, BS_AUTOCHECKBOX);
    createStatisticLabel(kAsymptoteColorLabelId); createStatisticButton(kAsymptoteColorButtonId, BS_OWNERDRAW);
    createStatisticLabel(kAsymptoteWidthLabelId); createStatisticEdit(kAsymptoteWidthEditId);
    createStatisticLabel(kAsymptoteOpacityLabelId); createStatisticEdit(kAsymptoteOpacityEditId);
    createStatisticButton(kMeanLineEnabledId, BS_AUTOCHECKBOX); createStatisticLabel(kMeanLineColorLabelId); createStatisticButton(kMeanLineColorButtonId, BS_OWNERDRAW); createStatisticLabel(kMeanLineWidthLabelId); createStatisticEdit(kMeanLineWidthEditId); createStatisticLabel(kMeanLineOpacityLabelId); createStatisticEdit(kMeanLineOpacityEditId); createStatisticLabel(kMeanLineStyleLabelId); createStatisticCombo(kMeanLineStyleComboId);
    createStatisticButton(kAboveBelowMeanEnabledId, BS_AUTOCHECKBOX); createStatisticLabel(kAboveMeanColorLabelId); createStatisticButton(kAboveMeanColorButtonId, BS_OWNERDRAW); createStatisticLabel(kBelowMeanColorLabelId); createStatisticButton(kBelowMeanColorButtonId, BS_OWNERDRAW);
    createStatisticButton(kMeanDifferenceAreaFillEnabledId, BS_AUTOCHECKBOX); createStatisticLabel(kMeanAreaOpacityLabelId); createStatisticEdit(kMeanAreaOpacityEditId);
    createStatisticButton(kSdBandEnabledId, BS_AUTOCHECKBOX); createStatisticLabel(kSdModeLabelId); createStatisticCombo(kSdModeComboId); createStatisticLabel(kSdCustomMultiplierLabelId); createStatisticEdit(kSdCustomMultiplierEditId); createStatisticLabel(kSdBandColorLabelId); createStatisticButton(kSdBandColorButtonId, BS_OWNERDRAW); createStatisticLabel(kSdBandOpacityLabelId); createStatisticEdit(kSdBandOpacityEditId); createStatisticButton(kSdBoundaryLinesEnabledId, BS_AUTOCHECKBOX); createStatisticLabel(kSdBoundaryColorLabelId); createStatisticButton(kSdBoundaryColorButtonId, BS_OWNERDRAW); createStatisticLabel(kSdBoundaryWidthLabelId); createStatisticEdit(kSdBoundaryWidthEditId); createStatisticLabel(kSdBoundaryStyleLabelId); createStatisticCombo(kSdBoundaryStyleComboId);
    createStatisticButton(kStyleApplyChangesButtonId, BS_OWNERDRAW);
    createStatisticButton(kRegressionEnabledId, BS_AUTOCHECKBOX); createStatisticLabel(kRegressionColorLabelId); createStatisticButton(kRegressionColorButtonId, BS_OWNERDRAW); createStatisticLabel(kRegressionWidthLabelId); createStatisticEdit(kRegressionWidthEditId); createStatisticLabel(kRegressionOpacityLabelId); createStatisticEdit(kRegressionOpacityEditId); createStatisticLabel(kRegressionStyleLabelId); createStatisticCombo(kRegressionStyleComboId);
    createStatisticButton(kRegressionFormulaEnabledId, BS_AUTOCHECKBOX);
    createStatisticButton(kRegressionRSquaredEnabledId, BS_AUTOCHECKBOX);
    createStatisticButton(kRegressionResidualBandEnabledId, BS_AUTOCHECKBOX);
    createStatisticLabel(kRegressionResidualThresholdLabelId); createStatisticEdit(kRegressionResidualThresholdEditId);
    createStatisticLabel(kRegressionResidualBandColorLabelId); createStatisticButton(kRegressionResidualBandColorButtonId, BS_OWNERDRAW);
    createStatisticLabel(kRegressionResidualBandOpacityLabelId); createStatisticEdit(kRegressionResidualBandOpacityEditId);
    createStatisticButton(kRegressionResidualOutlierHighlightId, BS_AUTOCHECKBOX);
    createStatisticLabel(kRegressionResidualThresholdHelpId);
    createStatisticLabel(kRegressionResidualOutlierHelpId);
    createStatisticButton(kResidualLinesEnabledId, BS_AUTOCHECKBOX); createStatisticLabel(kResidualLineColorLabelId); createStatisticButton(kResidualLineColorButtonId, BS_OWNERDRAW); createStatisticLabel(kResidualLineWidthLabelId); createStatisticEdit(kResidualLineWidthEditId); createStatisticLabel(kResidualLineOpacityLabelId); createStatisticEdit(kResidualLineOpacityEditId); createStatisticLabel(kResidualLineStyleLabelId); createStatisticCombo(kResidualLineStyleComboId);
    createStatisticLabel(kOutlierDetectionLabelId); createStatisticCombo(kOutlierDetectionComboId); createStatisticLabel(kOutlierIqrLabelId); createStatisticEdit(kOutlierIqrEditId); createStatisticLabel(kOutlierZLabelId); createStatisticEdit(kOutlierZEditId); createStatisticLabel(kOutlierColorLabelId); createStatisticButton(kOutlierColorButtonId, BS_OWNERDRAW); createStatisticLabel(kOutlierSizeLabelId); createStatisticEdit(kOutlierSizeEditId);
    createStatisticLabel(kDistributionExtentLabelId); createStatisticEdit(kDistributionExtentEditId);
    createStatisticLabel(kDistributionFitModeLabelId); createStatisticCombo(kDistributionFitModeComboId);
    createStatisticLabel(kDistributionCurveColorLabelId); createStatisticButton(kDistributionCurveColorButtonId, BS_OWNERDRAW); createStatisticLabel(kDistributionCurveWidthLabelId); createStatisticEdit(kDistributionCurveWidthEditId);
    createStatisticButton(kDistributionBaselineEnabledId, BS_AUTOCHECKBOX); createStatisticLabel(kDistributionBaselineColorLabelId); createStatisticButton(kDistributionBaselineColorButtonId, BS_OWNERDRAW); createStatisticLabel(kDistributionBaselineWidthLabelId); createStatisticEdit(kDistributionBaselineWidthEditId);
    createStatisticButton(kDistributionMeanEnabledId, BS_AUTOCHECKBOX); createStatisticLabel(kDistributionMeanColorLabelId); createStatisticButton(kDistributionMeanColorButtonId, BS_OWNERDRAW); createStatisticLabel(kDistributionMeanWidthLabelId); createStatisticEdit(kDistributionMeanWidthEditId);
    createStatisticButton(kDistributionSigmaEnabledId, BS_AUTOCHECKBOX); createStatisticLabel(kDistributionSigmaColorLabelId); createStatisticButton(kDistributionSigmaColorButtonId, BS_OWNERDRAW); createStatisticLabel(kDistributionSigmaWidthLabelId); createStatisticEdit(kDistributionSigmaWidthEditId);
    createStatisticButton(kDistributionFillEnabledId, BS_AUTOCHECKBOX); createStatisticLabel(kDistributionFillColorLabelId); createStatisticButton(kDistributionFillColorButtonId, BS_OWNERDRAW); createStatisticLabel(kDistributionFillOpacityLabelId); createStatisticEdit(kDistributionFillOpacityEditId);
    createStatisticButton(kDistributionSigmaLabelsId, BS_AUTOCHECKBOX); createStatisticButton(kDistributionPercentageLabelsId, BS_AUTOCHECKBOX); createStatisticLabel(kDistributionPercentageModeLabelId); createStatisticCombo(kDistributionPercentageModeComboId);
    createStatisticLabel(kDistributionModelDescriptionId); createStatisticLabel(kDistributionStatusId);
    createStatisticLabel(kKdeBandwidthModeLabelId); createStatisticCombo(kKdeBandwidthModeComboId);
    createStatisticLabel(kKdeManualBandwidthLabelId); createStatisticEdit(kKdeManualBandwidthEditId);
    createStatisticLabel(kKdeBandwidthStatusId);
    createStatisticLabel(kKdeCurveColorLabelId); createStatisticButton(kKdeCurveColorButtonId, BS_OWNERDRAW);
    createStatisticLabel(kKdeCurveWidthLabelId); createStatisticEdit(kKdeCurveWidthEditId);
    createStatisticButton(kKdeRegionsEnabledId, BS_AUTOCHECKBOX);
    createStatisticLabel(kKdeRegionSelectionLabelId); createStatisticCombo(kKdeRegionSelectionComboId);
    createStatisticButton(kKdeBoundariesEnabledId, BS_AUTOCHECKBOX);
    createStatisticButton(kKdeLabelsEnabledId, BS_AUTOCHECKBOX);
    createStatisticLabel(kKdeRegionColorLabelId); createStatisticButton(kKdeRegionColorButtonId, BS_OWNERDRAW);
    createStatisticLabel(kKdeRegionOpacityLabelId); createStatisticEdit(kKdeRegionOpacityEditId);
    createStatisticLabel(kAxisStylingLabelId);
    createStatisticButton(kShowXAxisId, BS_AUTOCHECKBOX); createStatisticButton(kShowYAxisId, BS_AUTOCHECKBOX);
    createStatisticLabel(kAxisColorLabelId); createStatisticButton(kAxisColorButtonId, BS_OWNERDRAW);
    createStatisticLabel(kAxisWidthLabelId); createStatisticEdit(kAxisWidthEditId); createStatisticLabel(kAxisOpacityLabelId); createStatisticEdit(kAxisOpacityEditId);
    createStatisticButton(kShowXTicksId, BS_AUTOCHECKBOX); createStatisticButton(kShowYTicksId, BS_AUTOCHECKBOX); createStatisticLabel(kTickLengthLabelId); createStatisticEdit(kTickLengthEditId);
    createStatisticButton(kShowXLabelsId, BS_AUTOCHECKBOX); createStatisticButton(kShowYLabelsId, BS_AUTOCHECKBOX); createStatisticLabel(kAxisLabelSizeLabelId); createStatisticEdit(kAxisLabelSizeEditId);
    createStatisticLabel(kAxisLabelColorModeLabelId); createStatisticCombo(kAxisLabelColorModeComboId); createStatisticLabel(kAxisLabelColorLabelId); createStatisticButton(kAxisLabelColorButtonId, BS_OWNERDRAW);
    createStatisticLabel(kAxisTitleSizeLabelId); createStatisticEdit(kAxisTitleSizeEditId); createStatisticLabel(kAxisTitleColorModeLabelId); createStatisticCombo(kAxisTitleColorModeComboId); createStatisticLabel(kAxisTitleColorLabelId); createStatisticButton(kAxisTitleColorButtonId, BS_OWNERDRAW);
    EnumChildWindows(window, InstallThemedButtonTracking, 0);
    EnumChildWindows(window, InstallThemedInput, 0);
    ApplyLocalizedStrings(window);
}

const wchar_t* PageTitle(EditorPage page)
{
    switch (page) { case EditorPage::Data: return GetString(UIStringKey::Data).data(); case EditorPage::Chart: return GetString(UIStringKey::Chart).data(); case EditorPage::Style: return GetString(UIStringKey::Style).data(); case EditorPage::Animation: return GetString(UIStringKey::Animation).data(); case EditorPage::Settings: return GetString(UIStringKey::Settings).data(); }
    return GetString(UIStringKey::Inspector).data();
}

const wchar_t* PageMessage(EditorPage page)
{
    return GetString(UIStringKey::BasicSConnected).data();
}

void ShowSafeControls(HWND window, int chartMask)
{
    (void)window;
    for (size_t index = 0; index < std::size(kSafeItems); ++index)
    {
        const int show = chartMask != 0 && (kSafeItems[index].appliesTo & chartMask) != 0 ? SW_SHOW : SW_HIDE;
        ShowWindow(GetUIControl(SafeLabelId(index)), show);
        ShowWindow(GetUIControl(SafeControlId(index)), show);
    }
}

void UpdateChartInspector(HWND window)
{
    if (g_currentPage != EditorPage::Chart)
    {
        ShowSafeControls(window, 0);
        return;
    }
    const int selectedType = static_cast<int>(SendMessageW(GetDlgItem(window, kChartTypeComboId), CB_GETCURSEL, 0, 0));
    const int chartMask = ChartMaskFromType(selectedType);
    for (size_t index = 0; index < std::size(kSafeItems); ++index)
    {
        const bool chartOwned = IsChartOwnedSafeItem(index);
        const int show = chartOwned && (kSafeItems[index].appliesTo & chartMask) != 0 ? SW_SHOW : SW_HIDE;
        ShowWindow(GetUIControl(SafeLabelId(index)), show);
        ShowWindow(GetUIControl(SafeControlId(index)), show);
    }
    for (const int id : kBoxChartControlIds) ShowWindow(GetUIControl(id), selectedType == 4 ? SW_SHOW : SW_HIDE);
    const bool heatmap = selectedType == 5;
    if (heatmap)
        UpdateHeatmapDerivedControls(g_editingState);
    for (const int id : kHeatmapChartControlIds) ShowWindow(GetUIControl(id), SW_HIDE);
    for (const int id : { kHeatmapRowsLabelId, kHeatmapRowsEditId,
        kHeatmapColumnsLabelId, kHeatmapColumnsEditId, kHeatmapExpectedCountId,
        kHeatmapLowColorLabelId, kHeatmapLowColorButtonId,
        kHeatmapHighColorLabelId, kHeatmapHighColorButtonId,
        kHeatmapCellSpacingLabelId, kHeatmapCellSpacingEditId,
        kHeatmapDefaultValueLabelId, kHeatmapDefaultValueEditId,
        kHeatmapRevealPatternLabelId, kHeatmapRevealPatternComboId,
        kHeatmapRevealTimingLabelId, kHeatmapRevealTimingComboId,
        kHeatmapValueLabelsEnabledId, kHeatmapCategoryLabelsEnabledId,
        kHeatmapLegendEnabledId }) ShowWindow(GetUIControl(id), heatmap ? SW_SHOW : SW_HIDE);
    const bool valueLabels = heatmap && SendMessageW(GetUIControl(
        kHeatmapValueLabelsEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
    for (const int id : { kHeatmapValueLabelColorLabelId,
        kHeatmapValueLabelColorButtonId, kHeatmapValueLabelSizeLabelId,
        kHeatmapValueLabelSizeEditId, kHeatmapLabelTimingLabelId,
        kHeatmapLabelTimingComboId }) ShowWindow(GetUIControl(id), valueLabels ? SW_SHOW : SW_HIDE);
    const bool categoryLabels = heatmap && SendMessageW(GetUIControl(
        kHeatmapCategoryLabelsEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
    for (const int id : { kHeatmapRowLabelsLabelId, kHeatmapRowLabelsEditId,
        kHeatmapColumnLabelsLabelId, kHeatmapColumnLabelsEditId })
        ShowWindow(GetUIControl(id), categoryLabels ? SW_SHOW : SW_HIDE);
    const bool bar = selectedType == 0;
    for (const int id : kBarChartControlIds) ShowWindow(GetUIControl(id), SW_HIDE);
    ShowWindow(GetUIControl(kBarBaselineModeLabelId), bar ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kBarBaselineModeComboId), bar ? SW_SHOW : SW_HIDE);
    const bool customBaseline = bar && SendMessageW(GetUIControl(kBarBaselineModeComboId), CB_GETCURSEL, 0, 0) == 3;
    ShowWindow(GetUIControl(kCustomBarBaselineLabelId), customBaseline ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kCustomBarBaselineEditId), customBaseline ? SW_SHOW : SW_HIDE);
    const bool curveApplicable = IsCurveApplicableChart(selectedType);
    ShowWindow(GetUIControl(kCurveSectionLabelId), curveApplicable ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kCurveEnabledId), curveApplicable ? SW_SHOW : SW_HIDE);
    const bool curveEnabled = curveApplicable &&
        SendMessageW(GetUIControl(kCurveEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
    ShowWindow(GetUIControl(kCurveModelLabelId), curveEnabled ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kCurveModelComboId), curveEnabled ? SW_SHOW : SW_HIDE);
    const int curveModel = static_cast<int>(SendMessageW(GetUIControl(
        kCurveModelComboId), CB_GETCURSEL, 0, 0));
    const bool fittedModel = curveModel == 1 || curveModel == 2;
    const int fitMode = static_cast<int>(SendMessageW(GetUIControl(
        kCurveFitModeComboId), CB_GETCURSEL, 0, 0));
    const bool manualMode = fittedModel && fitMode == 1;
    ShowWindow(GetUIControl(kCurveBasisLabelId),
        curveEnabled && curveModel != 0 ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kCurveBasisDescriptionId),
        curveEnabled && curveModel != 0 ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kCurveFitModeLabelId),
        curveEnabled && fittedModel ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kCurveFitModeComboId),
        curveEnabled && fittedModel ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kPolynomialDegreeLabelId),
        curveEnabled && curveModel == 2 ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kPolynomialDegreeComboId),
        curveEnabled && curveModel == 2 ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kMovingAverageWindowLabelId),
        curveEnabled && curveModel == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kMovingAverageWindowEditId),
        curveEnabled && curveModel == 3 ? SW_SHOW : SW_HIDE);
    const int coefficientCount = curveModel == 1 ? 2 : curveModel == 2
        ? (std::clamp)(g_editingState.polynomialDegree + 1, 0, 6) : 0;
    for (int index = 0; index < 6; ++index)
    {
        const int show = curveEnabled && manualMode && index < coefficientCount
            ? SW_SHOW : SW_HIDE;
        ShowWindow(GetUIControl(kManualCoefficientLabelBaseId + index), show);
        ShowWindow(GetUIControl(kManualCoefficientEditBaseId + index), show);
    }
    const bool automaticFitted = curveEnabled && fittedModel && !manualMode;
    ShowWindow(GetUIControl(kUseFittedParametersId), automaticFitted ? SW_SHOW : SW_HIDE);
    bool validAutomaticFit = false;
    if (automaticFitted)
    {
        if (const auto series = BuildCurrentDisplayDataSeries(g_editingState))
        {
            EditorState automaticState = g_editingState;
            automaticState.curveFitMode = 0;
            validAutomaticFit = BuildPreviewCurve(automaticState, *series).valid;
        }
    }
    EnableWindow(GetUIControl(kUseFittedParametersId), validAutomaticFit);
    UpdateCurveBasisDescription();
    const bool functionApplicable = selectedType == 1 || selectedType == 2;
    ShowWindow(GetUIControl(kFunctionSectionLabelId), functionApplicable ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kFunctionEnabledId), functionApplicable ? SW_SHOW : SW_HIDE);
    const bool functionEnabled = functionApplicable &&
        SendMessageW(GetUIControl(kFunctionEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED;
    const bool expressionMode = g_editingState.functionInputMode ==
        FunctionInputMode::Expression;
    ShowWindow(GetUIControl(kFunctionExpressionLabelId),
        functionEnabled && expressionMode ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kFunctionExpressionEditId),
        functionEnabled && expressionMode ? SW_SHOW : SW_HIDE);
    for (const int id : { kFunctionXMinLabelId, kFunctionXMinEditId,
        kFunctionXMaxLabelId, kFunctionXMaxEditId, kFunctionStatusId,
        kFunctionEditorButtonId, kFunctionViewportModeLabelId,
        kFunctionViewportModeComboId })
        ShowWindow(GetUIControl(id), functionEnabled ? SW_SHOW : SW_HIDE);
    const bool manualViewport = functionEnabled && g_editingState.functionViewportMode ==
        FunctionViewportMode::Manual;
    for (const int id : {kFunctionViewportYMinLabelId, kFunctionViewportYMinEditId,
        kFunctionViewportYMaxLabelId, kFunctionViewportYMaxEditId})
        ShowWindow(GetUIControl(id), manualViewport ? SW_SHOW : SW_HIDE);
    const bool cartesian = (chartMask & kChartCartesian) != 0;
    for (const int id : kAxisTitleControlIds)
        ShowWindow(GetUIControl(id), cartesian ? SW_SHOW : SW_HIDE);
    EnableWindow(GetUIControl(kXAxisTitleTextId), cartesian &&
        SendMessageW(GetUIControl(kXAxisTitleEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED);
    EnableWindow(GetUIControl(kYAxisTitleTextId), cartesian &&
        SendMessageW(GetUIControl(kYAxisTitleEnabledId), BM_GETCHECK, 0, 0) == BST_CHECKED);
}

void UpdateStyleInspector(HWND window)
{
    if (g_currentPage != EditorPage::Style) return;
    const bool backgroundImageEnabled = g_editingState.backgroundImageEnabled != 0;
    for (const int id : { kBackgroundImageSectionId, kBackgroundImageEnabledId,
        kBackgroundImagePathLabelId, kBackgroundImagePathEditId,
        kBackgroundImageBrowseId, kBackgroundImageFitLabelId,
        kBackgroundImageFitComboId, kBackgroundImageOpacityLabelId,
        kBackgroundImageOpacityEditId, kBackgroundImageScaleLabelId,
        kBackgroundImageScaleEditId, kBackgroundImageExplanationId,
        kBackgroundImageStatusId })
        ShowWindow(GetUIControl(id), SW_SHOW);
    for (const int id : { kBackgroundImagePathEditId, kBackgroundImageBrowseId,
        kBackgroundImageFitComboId, kBackgroundImageOpacityEditId,
        kBackgroundImageScaleEditId })
        EnableWindow(GetUIControl(id), backgroundImageEnabled);
    const bool paletteMode = g_editingState.colorRule.mode == ColorRules::ColorMode::Palette;
    for (const int id : { kPaletteLabelId, kPaletteComboId, kApplyPaletteButtonId }) ShowWindow(GetDlgItem(window, id), paletteMode ? SW_SHOW : SW_HIDE);
    const int chartMask = ChartMaskFromType(g_editingState.chartType);
    for (size_t index = 0; index < std::size(kSafeItems); ++index)
    {
        const bool styleOwned = IsStyleOwnedSafeItem(index);
        const int show = styleOwned && (kSafeItems[index].appliesTo & chartMask) != 0 ? SW_SHOW : SW_HIDE;
        ShowWindow(GetUIControl(SafeLabelId(index)), show);
        ShowWindow(GetUIControl(SafeControlId(index)), show);
    }
    const auto mode = g_editingState.opacityRule.mode;
    const bool custom = mode == ColorRules::OpacityMode::Custom;
    const bool paired = mode == ColorRules::OpacityMode::ByIndex || mode == ColorRules::OpacityMode::ByValue || mode == ColorRules::OpacityMode::CenterEmphasis || mode == ColorRules::OpacityMode::EdgeEmphasis;
    const wchar_t* label = custom ? L"Uses per-data opacity from Data page" : mode == ColorRules::OpacityMode::Unified ? L"Opacity:" : mode == ColorRules::OpacityMode::ByIndex ? L"Start / End Opacity:" : mode == ColorRules::OpacityMode::ByValue ? L"Low / High Value Opacity:" : mode == ColorRules::OpacityMode::CenterEmphasis ? L"Edge / Center Opacity:" : L"Center / Edge Opacity:";
    SetWindowTextW(GetDlgItem(window, kOpacityValueLabelId), label);
    ShowWindow(GetDlgItem(window, kOpacityModeLabelId), SW_SHOW);
    ShowWindow(GetDlgItem(window, kOpacityModeComboId), SW_SHOW);
    ShowWindow(GetDlgItem(window, kOpacityValueLabelId), SW_SHOW);
    ShowWindow(GetDlgItem(window, kOpacityValueEdit1), custom ? SW_HIDE : SW_SHOW);
    ShowWindow(GetDlgItem(window, kOpacityValueEdit2), paired ? SW_SHOW : SW_HIDE);
    for (const int id : kBoxStyleControlIds) ShowWindow(GetUIControl(id), g_editingState.chartType == 4 ? SW_SHOW : SW_HIDE);
    const bool barStyle = g_editingState.chartType == 0;
    for (const int id : kBarStyleControlIds) ShowWindow(GetUIControl(id), SW_HIDE);
    ShowWindow(GetUIControl(kBarColorModeLabelId), barStyle ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kBarColorModeComboId), barStyle ? SW_SHOW : SW_HIDE);
    const bool directionalBarColors = barStyle && g_editingState.barColorMode != BarPresentation::BarColorMode::Series;
    for (const int id : { kPositiveBarColorLabelId, kPositiveBarColorButtonId, kNegativeBarColorLabelId, kNegativeBarColorButtonId })
        ShowWindow(GetUIControl(id), directionalBarColors ? SW_SHOW : SW_HIDE);
    const bool meanApplicable = g_editingState.chartType >= 0 && g_editingState.chartType <= 2;
    const bool aboveBelowApplicable = g_editingState.chartType == 0 || g_editingState.chartType == 1;
    const bool regressionApplicable = g_editingState.chartType == 2;
    const bool unifiedColors = g_editingState.colorRule.mode == ColorRules::ColorMode::Unified;
    const auto show = [](int id, bool visible) { ShowWindow(GetUIControl(id), visible ? SW_SHOW : SW_HIDE); };
    const bool curveApplicable = IsCurveApplicableChart(g_editingState.chartType) &&
        g_editingState.curveEnabled != 0 && g_editingState.curveModel != 0;
    for (const int id : { kCurveColorLabelId, kCurveColorButtonId,
        kCurveWidthLabelId, kCurveWidthEditId, kCurveOpacityLabelId,
        kCurveOpacityEditId }) show(id, curveApplicable);
    const bool curveModelInfo = curveApplicable &&
        (g_editingState.curveModel == 1 || g_editingState.curveModel == 2);
    show(kShowCurveEquationId, curveModelInfo);
    show(kShowCurveRSquaredId, curveModelInfo);
    show(kShowAdjustedCurveRSquaredId,
        curveModelInfo && g_editingState.curveModel == 2);
    const bool showCurveInfoPlacement = curveModelInfo &&
        (g_editingState.showCurveEquation != 0 ||
         g_editingState.showCurveRSquared != 0 ||
         (g_editingState.curveModel == 2 &&
          g_editingState.showAdjustedCurveRSquared != 0));
    show(kCurveInfoPositionLabelId, showCurveInfoPlacement);
    show(kCurveInfoPositionComboId, showCurveInfoPlacement);
    show(kCurveInfoSizeLabelId, showCurveInfoPlacement);
    show(kCurveInfoSizeEditId, showCurveInfoPlacement);
    const bool functionApplicable = (g_editingState.chartType == 1 ||
        g_editingState.chartType == 2) && g_editingState.functionEnabled != 0;
    for (const int id : { kFunctionColorLabelId, kFunctionColorButtonId,
        kFunctionWidthLabelId, kFunctionWidthEditId, kFunctionOpacityLabelId,
        kFunctionOpacityEditId, kShowAsymptotesId }) show(id, functionApplicable);
    const bool showAsymptoteStyle = functionApplicable &&
        g_editingState.showAsymptotes != 0;
    for (const int id : { kAsymptoteColorLabelId, kAsymptoteColorButtonId,
        kAsymptoteWidthLabelId, kAsymptoteWidthEditId,
        kAsymptoteOpacityLabelId, kAsymptoteOpacityEditId })
        show(id, showAsymptoteStyle);
    show(kMeanLineEnabledId, meanApplicable);
    const bool showMeanDetails = meanApplicable && g_editingState.meanLineEnabled != 0;
    for (const int id : { kMeanLineColorLabelId, kMeanLineColorButtonId, kMeanLineWidthLabelId, kMeanLineWidthEditId, kMeanLineOpacityLabelId, kMeanLineOpacityEditId, kMeanLineStyleLabelId, kMeanLineStyleComboId }) show(id, showMeanDetails);
    show(kAboveBelowMeanEnabledId, aboveBelowApplicable);
    const bool showAboveBelowColors = aboveBelowApplicable && g_editingState.aboveBelowMeanEnabled != 0 && unifiedColors;
    for (const int id : { kAboveMeanColorLabelId, kAboveMeanColorButtonId, kBelowMeanColorLabelId, kBelowMeanColorButtonId }) show(id, showAboveBelowColors);
    const bool areaApplicable = g_editingState.chartType == 1;
    const bool areaPrerequisitesMet = areaApplicable && g_editingState.aboveBelowMeanEnabled != 0 && unifiedColors;
    show(kMeanDifferenceAreaFillEnabledId, areaApplicable);
    EnableWindow(GetUIControl(kMeanDifferenceAreaFillEnabledId), areaPrerequisitesMet ? TRUE : FALSE);
    const bool showAreaOpacity = areaApplicable && g_editingState.meanDifferenceAreaFillEnabled != 0;
    show(kMeanAreaOpacityLabelId, showAreaOpacity);
    show(kMeanAreaOpacityEditId, showAreaOpacity);
    EnableWindow(GetUIControl(kMeanAreaOpacityEditId), areaPrerequisitesMet && showAreaOpacity ? TRUE : FALSE);
    const bool sdApplicable = g_editingState.chartType == 1;
    show(kSdBandEnabledId, sdApplicable);
    const bool showSdDetails = sdApplicable && g_editingState.sdBandEnabled != 0;
    const bool distributionNormal = g_editingState.chartType == 6 &&
        g_editingState.distributionFitMode != 1;
    show(kSdModeLabelId, showSdDetails || distributionNormal);
    show(kSdModeComboId, showSdDetails || distributionNormal);
    for (const int id : { kSdCustomMultiplierLabelId, kSdCustomMultiplierEditId, kSdBandColorLabelId, kSdBandColorButtonId,
        kSdBandOpacityLabelId, kSdBandOpacityEditId, kSdBoundaryLinesEnabledId }) show(id, showSdDetails);
    const bool showSdBoundaryDetails = showSdDetails && g_editingState.sdBoundaryLinesEnabled != 0;
    for (const int id : { kSdBoundaryColorLabelId, kSdBoundaryColorButtonId, kSdBoundaryWidthLabelId,
        kSdBoundaryWidthEditId, kSdBoundaryStyleLabelId, kSdBoundaryStyleComboId }) show(id, showSdBoundaryDetails);
    show(kRegressionEnabledId, regressionApplicable);
    const bool showRegressionDetails = regressionApplicable && g_editingState.regressionEnabled != 0;
    for (const int id : { kRegressionColorLabelId, kRegressionColorButtonId, kRegressionWidthLabelId, kRegressionWidthEditId, kRegressionOpacityLabelId, kRegressionOpacityEditId, kRegressionStyleLabelId, kRegressionStyleComboId }) show(id, showRegressionDetails);
    show(kRegressionFormulaEnabledId, showRegressionDetails);
    show(kRegressionRSquaredEnabledId, showRegressionDetails);
    show(kRegressionResidualBandEnabledId, showRegressionDetails);
    show(kRegressionResidualOutlierHighlightId, showRegressionDetails);
    const bool showRegressionThreshold = showRegressionDetails &&
        (g_editingState.regressionResidualBandEnabled != 0 ||
         g_editingState.regressionResidualOutlierHighlightEnabled != 0);
    show(kRegressionResidualThresholdLabelId, showRegressionThreshold);
    show(kRegressionResidualThresholdEditId, showRegressionThreshold);
    show(kRegressionResidualThresholdHelpId, showRegressionThreshold);
    const bool showRegressionBandDetails = showRegressionDetails &&
        g_editingState.regressionResidualBandEnabled != 0;
    for (const int id : {kRegressionResidualBandColorLabelId,
        kRegressionResidualBandColorButtonId, kRegressionResidualBandOpacityLabelId,
        kRegressionResidualBandOpacityEditId}) show(id, showRegressionBandDetails);
    show(kRegressionResidualOutlierHelpId, showRegressionDetails &&
        g_editingState.regressionResidualOutlierHighlightEnabled != 0);
    show(kResidualLinesEnabledId, showRegressionDetails);
    const bool showResidualDetails = showRegressionDetails && g_editingState.residualLinesEnabled != 0;
    for (const int id : { kResidualLineColorLabelId, kResidualLineColorButtonId, kResidualLineWidthLabelId, kResidualLineWidthEditId, kResidualLineOpacityLabelId, kResidualLineOpacityEditId, kResidualLineStyleLabelId, kResidualLineStyleComboId }) show(id, showResidualDetails);
    show(kOutlierDetectionLabelId, regressionApplicable); show(kOutlierDetectionComboId, regressionApplicable);
    const int outlierMode = g_editingState.outlierDetectionMode;
    show(kOutlierIqrLabelId, regressionApplicable && outlierMode == 1); show(kOutlierIqrEditId, regressionApplicable && outlierMode == 1);
    show(kOutlierZLabelId, regressionApplicable && outlierMode == 2); show(kOutlierZEditId, regressionApplicable && outlierMode == 2);
    const bool showOutlierStyle = regressionApplicable && outlierMode != 0;
    show(kOutlierSizeLabelId, showOutlierStyle); show(kOutlierSizeEditId, showOutlierStyle);
    const bool showOutlierColor = regressionApplicable &&
        ((showOutlierStyle && unifiedColors) || (showRegressionDetails &&
            g_editingState.regressionResidualOutlierHighlightEnabled != 0));
    show(kOutlierColorLabelId, showOutlierColor); show(kOutlierColorButtonId, showOutlierColor);

    const bool distribution = g_editingState.chartType == 6;
    for (const int id : kDistributionStyleControlIds) show(id, distribution);
    if (distribution)
    {
        const bool normalMode = g_editingState.distributionFitMode != 1;
        const bool kdeMode = g_editingState.distributionFitMode != 0;
        SetWindowTextW(GetUIControl(kDistributionModelDescriptionId),
            GetString(g_editingState.distributionFitMode == 0
                ? UIStringKey::NormalModelGuidance
                : g_editingState.distributionFitMode == 1
                    ? UIStringKey::KdeModelGuidance
                    : UIStringKey::OverlayModelGuidance).data());
        for (const int id : {kDistributionExtentLabelId, kDistributionExtentEditId,
            kDistributionCurveColorLabelId, kDistributionCurveColorButtonId,
            kDistributionCurveWidthLabelId, kDistributionCurveWidthEditId,
            kDistributionMeanEnabledId, kDistributionSigmaEnabledId,
            kDistributionFillEnabledId, kDistributionSigmaLabelsId,
            kDistributionPercentageLabelsId}) show(id, normalMode);
        for (const int id : {kKdeBandwidthModeLabelId, kKdeBandwidthModeComboId,
            kKdeBandwidthStatusId, kKdeCurveColorLabelId, kKdeCurveColorButtonId,
            kKdeCurveWidthLabelId, kKdeCurveWidthEditId, kKdeRegionsEnabledId,
            kKdeBoundariesEnabledId, kKdeLabelsEnabledId}) show(id, kdeMode);
        show(kKdeManualBandwidthLabelId, kdeMode && g_editingState.kdeBandwidthMode == 1);
        show(kKdeManualBandwidthEditId, kdeMode && g_editingState.kdeBandwidthMode == 1);
        const bool kdeRegions = kdeMode && g_editingState.kdeRegionsEnabled != 0;
        for (const int id : {kKdeRegionSelectionLabelId, kKdeRegionSelectionComboId,
            kKdeRegionColorLabelId, kKdeRegionColorButtonId,
            kKdeRegionOpacityLabelId, kKdeRegionOpacityEditId}) show(id, kdeRegions);
        const bool baseline = g_editingState.distributionBaselineEnabled != 0;
        show(kDistributionBaselineColorLabelId, baseline); show(kDistributionBaselineColorButtonId, baseline);
        show(kDistributionBaselineWidthLabelId, baseline); show(kDistributionBaselineWidthEditId, baseline);
        const bool mean = normalMode && g_editingState.distributionMeanEnabled != 0;
        show(kDistributionMeanColorLabelId, mean); show(kDistributionMeanColorButtonId, mean);
        show(kDistributionMeanWidthLabelId, mean); show(kDistributionMeanWidthEditId, mean);
        const bool sigma = normalMode && g_editingState.distributionSigmaEnabled != 0;
        show(kDistributionSigmaColorLabelId, sigma); show(kDistributionSigmaColorButtonId, sigma);
        show(kDistributionSigmaWidthLabelId, sigma); show(kDistributionSigmaWidthEditId, sigma);
        const bool fill = normalMode && g_editingState.distributionFillEnabled != 0;
        show(kDistributionFillColorLabelId, fill); show(kDistributionFillColorButtonId, fill);
        show(kDistributionFillOpacityLabelId, fill); show(kDistributionFillOpacityEditId, fill);
        const bool percentage = normalMode && g_editingState.distributionPercentageLabels != 0;
        show(kDistributionPercentageModeLabelId, percentage);
        show(kDistributionPercentageModeComboId, percentage);
        const auto displaySeries = BuildCurrentDisplayDataSeries(g_editingState);
        const std::vector<float> values = displaySeries
            ? DataModel::ProjectYValuesToFloat(*displaySeries) : std::vector<float>{};
        const auto models = BuildDistributionFitModels(values,
            StandardDeviationModeFromValue(g_editingState.sdMode),
            g_editingState.kdeBandwidthMode == 1
                ? KernelDensityBandwidthMode::Explicit
                : KernelDensityBandwidthMode::AutomaticSilverman,
            g_editingState.kdeManualBandwidth, g_editingState.distributionExtent);
        const bool normalInvalid = normalMode && !models.normalParameters.valid;
        const bool kdeInvalid = kdeMode && !models.kdeEstimate.valid;
        SetWindowTextW(GetUIControl(kDistributionStatusId),
            normalInvalid && kdeInvalid ? GetString(UIStringKey::DistributionDegenerate).data() :
            kdeInvalid ? GetString(UIStringKey::KdeUnavailable).data() : L"");
        show(kDistributionStatusId, normalInvalid || kdeInvalid);
        if (kdeMode && models.kdeEstimate.valid)
        {
            wchar_t status[96]{};
            swprintf_s(status, L"%s: %.6g (%s)",
                GetString(UIStringKey::Bandwidth).data(), models.kdeEstimate.bandwidth,
                GetString(g_editingState.kdeBandwidthMode == 0
                    ? UIStringKey::Automatic : UIStringKey::Manual).data());
            SetWindowTextW(GetUIControl(kKdeBandwidthStatusId), status);
        }
        else if (kdeMode)
            SetWindowTextW(GetUIControl(kKdeBandwidthStatusId),
                GetString(UIStringKey::KdeUnavailable).data());
    }

    const bool axisApplicable = SupportsAxisPresentationStyle(g_editingState.chartType);
    for (const int id : kAxisStyleControlIds) show(id, axisApplicable);
    if (axisApplicable)
    {
        const bool xAxis = g_editingState.showXAxis != 0, yAxis = g_editingState.showYAxis != 0;
        EnableWindow(GetUIControl(kShowXTicksId), xAxis); EnableWindow(GetUIControl(kShowXLabelsId), xAxis);
        EnableWindow(GetUIControl(kShowYTicksId), yAxis); EnableWindow(GetUIControl(kShowYLabelsId), yAxis);
        const bool anyTicks = (xAxis && g_editingState.showXAxisTicks != 0) || (yAxis && g_editingState.showYAxisTicks != 0);
        show(kTickLengthLabelId, anyTicks); show(kTickLengthEditId, anyTicks);
        const bool anyLabels = (xAxis && g_editingState.showXAxisLabels != 0) || (yAxis && g_editingState.showYAxisLabels != 0);
        for (const int id : {kAxisLabelSizeLabelId, kAxisLabelSizeEditId, kAxisLabelColorModeLabelId, kAxisLabelColorModeComboId}) show(id, anyLabels);
        show(kAxisLabelColorLabelId, anyLabels && g_editingState.axisLabelColorMode == 1);
        show(kAxisLabelColorButtonId, anyLabels && g_editingState.axisLabelColorMode == 1);
        const bool anyTitle = (xAxis && g_editingState.xAxisTitleEnabled != 0) || (yAxis && g_editingState.yAxisTitleEnabled != 0);
        for (const int id : {kAxisTitleSizeLabelId, kAxisTitleSizeEditId, kAxisTitleColorModeLabelId, kAxisTitleColorModeComboId}) show(id, anyTitle);
        show(kAxisTitleColorLabelId, anyTitle && g_editingState.axisTitleColorMode == 1);
        show(kAxisTitleColorButtonId, anyTitle && g_editingState.axisTitleColorMode == 1);
    }
}

void SetAnimationControlsVisible(HWND window, bool visible)
{
    const HWND animationPage = GetUIControl(kAnimationPageId);
    if (animationPage) { ShowWindow(animationPage, visible && !g_deferPageContainerShow ? SW_SHOW : SW_HIDE); return; }
    for (const int id : kAnimationControlIds) ShowWindow(GetDlgItem(window, id), visible ? SW_SHOW : SW_HIDE);
}

void SetSettingsControlsVisible(HWND window, bool visible)
{
    const HWND settingsPage = GetUIControl(kSettingsPageId);
    if (settingsPage) { ShowWindow(settingsPage, visible && !g_deferPageContainerShow ? SW_SHOW : SW_HIDE); return; }
    for (const int id : kSettingsControlIds) ShowWindow(GetDlgItem(window, id), visible ? SW_SHOW : SW_HIDE);
}

void HideAllPageSpecificControls(HWND window)
{
    for (const int id : { kChartTypeLabelId, kChartTypeComboId, kWidthLabelId, kWidthEditId, kHeightLabelId, kHeightEditId, kRefreshButtonId, kApplyButtonId,
                          kDataRefreshButtonId, kDataApplyButtonId, kDataAddButtonId, kCancelButtonId,
                          kPaletteLabelId, kPaletteComboId, kApplyPaletteButtonId, kResetPaletteButtonId, kColorModeLabelId, kColorModeComboId, kUnifiedLabelId, kUnifiedSwatchId, kUnifiedChooseId, kGradientStartLabelId, kGradientStartSwatchId, kGradientStartChooseId, kGradientEndLabelId, kGradientEndSwatchId, kGradientEndChooseId, kOpacityModeLabelId, kOpacityModeComboId, kOpacityValueLabelId, kOpacityValueEdit1, kOpacityValueEdit2,
                          })
    {
        ShowWindow(GetDlgItem(window, id), SW_HIDE);
    }
    SetAnimationControlsVisible(window, false);
    SetSettingsControlsVisible(window, false);
    ShowSafeControls(window, 0);
}

void UpdateInspector(HWND window)
{
    const bool chart = g_currentPage == EditorPage::Chart;
    const bool data = g_currentPage == EditorPage::Data;
    const bool style = g_currentPage == EditorPage::Style;
    const bool animation = g_currentPage == EditorPage::Animation;
    const bool settings = g_currentPage == EditorPage::Settings;
    SetWindowTextW(GetDlgItem(window, kInspectorTitleId), PageTitle(g_currentPage));
    if (HasWorkflowInstanceBinding() && !settings)
    {
        std::wstring context(GetString(UIStringKey::Workflow));
        context += L" > " + g_workflowActiveName + L" > ";
        context += PageTitle(g_currentPage);
        if (!g_workflowFormalName.empty())
            context += L" | Formal: " + g_workflowFormalName;
        SetWindowTextW(GetDlgItem(window, kConnectionLabelId), context.c_str());
    }
    else SetWindowTextW(GetDlgItem(window, kConnectionLabelId), PageMessage(g_currentPage));
    if (settings)
    {
        SetWindowTextW(GetDlgItem(window, kButtonCornerRadiusEditId), std::to_wstring(g_theme.buttonCornerRadius).c_str());
        SetWindowTextW(GetDlgItem(window, kInputCornerRadiusEditId), std::to_wstring(g_theme.inputCornerRadius).c_str());
    }
    if (animation) UpdateFormalProgressTrackStatus(window);
    HideAllPageSpecificControls(window);
    const int activeContainer = data ? kDataPageId : chart ? kChartPageId : style ? kStylePageId : 0;
    for (const int id : { kDataPageId, kChartPageId, kStylePageId })
        ShowWindow(GetUIControl(id), !g_deferPageContainerShow && id == activeContainer ? SW_SHOW : SW_HIDE);
    for (const int id : { kStatusLabelId, kStatusValueId }) ShowWindow(GetDlgItem(window, id), SW_SHOW);
    for (const int id : { kChartTypeLabelId, kChartTypeComboId, kWidthLabelId, kWidthEditId, kHeightLabelId, kHeightEditId }) ShowWindow(GetUIControl(id), chart ? SW_SHOW : SW_HIDE);
    for (const int id : kBoxChartControlIds) ShowWindow(GetUIControl(id), chart && g_editingState.chartType == 4 ? SW_SHOW : SW_HIDE);
    for (const int id : { kDataRefreshButtonId, kDataApplyButtonId, kDataAddButtonId, kDataImportButtonId }) ShowWindow(GetDlgItem(window, id), data ? SW_SHOW : SW_HIDE);
    EnableWindow(GetUIControl(kDataImportButtonId), data);
    for (const int id : { kPaletteLabelId, kPaletteComboId, kApplyPaletteButtonId, kResetPaletteButtonId }) ShowWindow(GetUIControl(id), style ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kStyleApplyChangesButtonId), style ? SW_SHOW : SW_HIDE);
    for (const int id : { kColorModeLabelId, kColorModeComboId }) ShowWindow(GetDlgItem(window, id), style ? SW_SHOW : SW_HIDE);
    for (const int id : { kOpacityModeLabelId, kOpacityModeComboId, kOpacityValueLabelId }) ShowWindow(GetDlgItem(window, id), style ? SW_SHOW : SW_HIDE);
    for (const int id : kBoxStyleControlIds) ShowWindow(GetUIControl(id), style && g_editingState.chartType == 4 ? SW_SHOW : SW_HIDE);
    SetAnimationControlsVisible(window, animation);
    if (animation) RefreshAnimationContextualControls(g_editingState);
    // Shared action visibility has one authority.  Earlier code wrote these
    // HWNDs several times per refresh, with the final Animation-only write
    // hiding valid Chart/Style actions on a cold page entry.
    ShowWindow(GetUIControl(kRefreshButtonId), chart || style || animation ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kApplyButtonId), chart || animation ? SW_SHOW : SW_HIDE);
    ShowWindow(GetUIControl(kCancelButtonId), data || chart || style || animation ? SW_SHOW : SW_HIDE);
    SetSettingsControlsVisible(window, settings);
    EnableWindow(GetDlgItem(window, kDataButtonId), g_currentPage != EditorPage::Data);
    EnableWindow(GetDlgItem(window, kChartButtonId), g_currentPage != EditorPage::Chart);
    EnableWindow(GetDlgItem(window, kStyleButtonId), g_currentPage != EditorPage::Style);
    EnableWindow(GetDlgItem(window, kAnimationButtonId), g_currentPage != EditorPage::Animation);
    EnableWindow(GetDlgItem(window, kSettingsButtonId), g_currentPage != EditorPage::Settings);
    if (chart)
    {
        UpdateChartInspector(window);
    }
    if (style) UpdateStyleInspector(window);
    UpdateDataRows(window);
}

void RefreshInspectorLayout(HWND window)
{
    // Single presentation authority for state/page/mode changes.
    UpdateInspector(window);
    RECT client{};
    GetClientRect(window, &client);
    LayoutPanels(window, client.right - client.left, client.bottom - client.top);
    RefreshInspectorPaint(window, false);
}

void RefreshEditorUIFromState(HWND window, const wchar_t* source)
{
    (void)source;
    UpdateControlsFromState(window, g_editingState, false);
    RefreshInspectorLayout(window);
    UpdatePreview(window);
    // The active page paints its own background.  Do not force its native
    // children through a root-wide redraw while their values are synchronized.
    const int pageId = g_currentPage == EditorPage::Data ? kDataPageId : g_currentPage == EditorPage::Chart ? kChartPageId : g_currentPage == EditorPage::Style ? kStylePageId : g_currentPage == EditorPage::Animation ? kAnimationPageId : kSettingsPageId;
    if (const HWND page = GetUIControl(pageId))
        InvalidateRect(page, nullptr, FALSE);
}

void SetCurrentPage(HWND window, EditorPage page)
{
    const EditorPage previousPage = g_currentPage;
    const int previousPageId = previousPage == EditorPage::Data ? kDataPageId : previousPage == EditorPage::Chart ? kChartPageId : previousPage == EditorPage::Style ? kStylePageId : previousPage == EditorPage::Animation ? kAnimationPageId : kSettingsPageId;
    const HWND viewport = GetUIControl(kInspectorViewportId);
    const HWND previousPageWindow = GetUIControl(previousPageId);
    RECT exposedViewportRect{};
    if (viewport != nullptr && previousPageWindow != nullptr)
    {
        GetWindowRect(previousPageWindow, &exposedViewportRect);
        MapWindowPoints(nullptr, viewport, reinterpret_cast<POINT*>(&exposedViewportRect), 2);
        RECT viewportClient{};
        GetClientRect(viewport, &viewportClient);
        IntersectRect(&exposedViewportRect, &exposedViewportRect, &viewportClient);
        ShowWindow(previousPageWindow, SW_HIDE);
    }

    g_currentPage = page;
    g_inspectorScrollOffset = 0;
    // Keep the target hidden until UpdateInspector/LayoutPanels has resolved
    // contextual visibility, scrollbar state, and the final root client width.
    g_deferPageContainerShow = true;
    RefreshInspectorLayout(window);
    g_deferPageContainerShow = false;
    const int pageId = page == EditorPage::Data ? kDataPageId : page == EditorPage::Chart ? kChartPageId : page == EditorPage::Style ? kStylePageId : page == EditorPage::Animation ? kAnimationPageId : kSettingsPageId;
    if (const HWND targetPage = GetUIControl(pageId))
        ShowWindow(targetPage, SW_SHOW);
    if (viewport != nullptr && !IsRectEmpty(&exposedViewportRect))
        InvalidateRect(viewport, &exposedViewportRect, FALSE);
    if (const HWND targetPage = GetUIControl(pageId))
        InvalidateRect(targetPage, nullptr, FALSE);
}

COLORREF PreviewStateColor(uint32_t color, double opacity);

class PreviewMathematicalBackend final : public Mathematics::IMathematicalAnimationRenderBackend
{
public:
    PreviewMathematicalBackend(HDC dc, RECT viewport,
        Mathematics::MathRectD source) : dc_(dc), viewport_(viewport), transform_(
            Mathematics::CalculateMathematicalViewportTransform(source,
                {static_cast<double>(viewport.left),
                 static_cast<double>(viewport.top),
                 static_cast<double>(viewport.right),
                 static_cast<double>(viewport.bottom)}))
    {
    }
    void DrawMathematicalText(std::wstring_view text,
        Mathematics::MathRectD bounds, double baseline, std::uint32_t color,
        double opacity, double scale) override
    {
        if (text.empty()) return;
        const int height = (std::max)(8, static_cast<int>(std::lround(
            bounds.Height() / Mathematics::kMathematicalTextLineBoxEm *
                transform_.scale * scale)));
        HFONT font = CreateFontW(-height, 0, 0, 0, FW_NORMAL, FALSE, FALSE,
            FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Cambria Math");
        const HGDIOBJ old = SelectObject(dc_, font);
        SetBkMode(dc_, TRANSPARENT);
        SetTextColor(dc_, PreviewStateColor(color, opacity * 100.0));
        TEXTMETRICW metrics{};
        GetTextMetricsW(dc_, &metrics);
        const int baselineY = Y(baseline);
        RECT rect{X(bounds.left), baselineY - metrics.tmAscent,
            X(bounds.right), baselineY + metrics.tmDescent};
        DrawTextW(dc_, text.data(), static_cast<int>(text.size()), &rect,
            DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX | DT_NOCLIP);
        SelectObject(dc_, old); DeleteObject(font);
    }
    void DrawMathematicalPath(std::span<const std::pair<double,double>> path,
        std::uint32_t color, double opacity, double reveal) override
    {
        if (path.size() < 2 || reveal <= 0.0) return;
        HPEN pen = CreatePen(PS_SOLID, (std::max)(1,
            static_cast<int>(std::lround(transform_.scale * 0.06))),
            PreviewStateColor(color, opacity * 100.0));
        const HGDIOBJ old = SelectObject(dc_, pen);
        const std::size_t segmentCount = path.size() - 1;
        const double extent = reveal * segmentCount;
        MoveToEx(dc_, X(path[0].first), Y(path[0].second), nullptr);
        for (std::size_t i = 0; i < segmentCount; ++i)
        {
            if (extent <= static_cast<double>(i)) break;
            const double part = (std::min)(extent - i, 1.0);
            const double x = path[i].first + (path[i+1].first-path[i].first)*part;
            const double y = path[i].second + (path[i+1].second-path[i].second)*part;
            LineTo(dc_, X(x), Y(y));
        }
        SelectObject(dc_, old); DeleteObject(pen);
    }
    void DrawMathematicalImage(std::wstring_view resourcePath,
        std::span<const std::pair<double,double>,4> quad,
        double opacity) override
    {
        const auto resource = GetSharedImageResourceCache().Resolve(
            std::wstring(resourcePath));
        if (!resource || !resource->IsValid() || opacity <= 0.0) return;
        struct PointD { double x=0.0,y=0.0; };
        std::array<PointD,4> mapped{};
        for (std::size_t i=0;i<mapped.size();++i)
            mapped[i]={transform_.MapX(quad[i].first),
                transform_.MapY(quad[i].second)};
        const double ux=mapped[1].x-mapped[0].x;
        const double uy=mapped[1].y-mapped[0].y;
        const double vx=mapped[3].x-mapped[0].x;
        const double vy=mapped[3].y-mapped[0].y;
        const double determinant=ux*vy-uy*vx;
        if (!std::isfinite(determinant) || std::abs(determinant)<1.0e-8) return;
        int left=viewport_.right,top=viewport_.bottom,right=viewport_.left,
            bottom=viewport_.top;
        for (const auto& point:mapped)
        {
            left=(std::min)(left,static_cast<int>(std::floor(point.x)));
            top=(std::min)(top,static_cast<int>(std::floor(point.y)));
            right=(std::max)(right,static_cast<int>(std::ceil(point.x)));
            bottom=(std::max)(bottom,static_cast<int>(std::ceil(point.y)));
        }
        left=(std::max)(left,static_cast<int>(viewport_.left));
        top=(std::max)(top,static_cast<int>(viewport_.top));
        right=(std::min)(right,static_cast<int>(viewport_.right));
        bottom=(std::min)(bottom,static_cast<int>(viewport_.bottom));
        const int width=right-left,height=bottom-top;
        if (width<=0 || height<=0 || width>8192 || height>8192) return;
        BITMAPINFO info{}; info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth=width; info.bmiHeader.biHeight=-height;
        info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32;
        info.bmiHeader.biCompression=BI_RGB;
        void* bits=nullptr;
        HBITMAP bitmap=CreateDIBSection(dc_,&info,DIB_RGB_COLORS,&bits,nullptr,0);
        if (!bitmap || !bits) { if(bitmap) DeleteObject(bitmap); return; }
        auto* destination=static_cast<std::uint8_t*>(bits);
        const double global=(std::clamp)(opacity,0.0,1.0);
        for(int y=0;y<height;++y) for(int x=0;x<width;++x)
        {
            const double dx=left+x+0.5-mapped[0].x;
            const double dy=top+y+0.5-mapped[0].y;
            const double u=(dx*vy-dy*vx)/determinant;
            const double v=(ux*dy-uy*dx)/determinant;
            if(u<0.0||u>1.0||v<0.0||v>1.0) continue;
            const auto sx=(std::min)(resource->width-1,
                static_cast<std::uint32_t>(u*resource->width));
            const auto sy=(std::min)(resource->height-1,
                static_cast<std::uint32_t>(v*resource->height));
            const std::size_t sourceIndex=(static_cast<std::size_t>(sy)*
                resource->width+sx)*4;
            const std::size_t targetIndex=(static_cast<std::size_t>(y)*width+x)*4;
            const double alpha=resource->pixels[sourceIndex+3]/255.0*global;
            const auto premultiply=[&](std::uint8_t channel){return
                static_cast<std::uint8_t>(std::lround(channel*alpha));};
            destination[targetIndex+0]=premultiply(resource->pixels[sourceIndex+2]);
            destination[targetIndex+1]=premultiply(resource->pixels[sourceIndex+1]);
            destination[targetIndex+2]=premultiply(resource->pixels[sourceIndex+0]);
            destination[targetIndex+3]=static_cast<std::uint8_t>(std::lround(alpha*255.0));
        }
        HDC memory=CreateCompatibleDC(dc_);
        if(memory)
        {
            const auto old=SelectObject(memory,bitmap);
            const BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
            AlphaBlend(dc_,left,top,width,height,memory,0,0,width,height,blend);
            SelectObject(memory,old); DeleteDC(memory);
        }
        DeleteObject(bitmap);
    }
private:
    int X(double value) const { return static_cast<int>(std::lround(transform_.MapX(value))); }
    int Y(double value) const { return static_cast<int>(std::lround(transform_.MapY(value))); }
    HDC dc_;
    RECT viewport_{};
    Mathematics::MathematicalViewportTransform transform_;
};

void RenderPreview(HDC hdc, const RECT& previewRect, const EditorState& state,
    double backgroundFillOpacity = 100.0, bool useOuterPreviewMargin = true,
    const MathematicalAnalysisState* functionAnalysis = nullptr,
    WorkflowProjectionPageValues* projectionValues = nullptr,
    std::wstring_view diagnosticPath = L"Preview",
    const Workflow::CrossVisualTransitionFrame* transitionFrame = nullptr,
    const Mathematics::EvaluatedMathematicalGeometry* mathematicalGeometry = nullptr,
    const MathematicalAnalysisResult* resolvedAnalysisResult = nullptr);

std::optional<std::vector<Workflow::NodeId>> ResolveProjectionTargets(
    const Workflow::WorkflowEditorContext& context)
{
    if (!g_workflowRuntime || !g_workflowBinding.Store() ||
        !context.activeNodeId) return std::nullopt;
    const auto resolved = Workflow::ResolveVisualTargetSet(
        g_workflowRuntime->Graph(), *context.activeNodeId);
    if (!resolved.IsResolved()) return std::nullopt;
    for (const Workflow::NodeId& target : resolved.ownerNodeIds)
        if (!g_workflowBinding.Store()->FindVisual(target)) return std::nullopt;
    return resolved.ownerNodeIds;
}

std::optional<std::vector<Workflow::NodeId>> ResolveSelectedProjectionTargets(
    const Workflow::WorkflowEditorContext& context,
    const WorkflowProjectionPageValues& values)
{
    const auto candidates = ResolveProjectionTargets(context);
    if (!candidates) return std::nullopt;
    if (candidates->size() <= 1) return candidates;
    std::vector<Workflow::NodeId> selected;
    selected.reserve(values.selectedTargetNodeIds.size());
    for (const Workflow::NodeId& candidate : *candidates)
        if (std::find(values.selectedTargetNodeIds.begin(),
            values.selectedTargetNodeIds.end(), candidate) !=
            values.selectedTargetNodeIds.end())
            selected.push_back(candidate);
    return selected;
}

void PatchStyleProjection(EditorState& state,
    const WorkflowProjectionPageValues& values)
{
    if (values.styleDirtyMask & WorkflowPropertyBit(
        WorkflowStyleProperty::ColorMode))
        state.colorRule.mode = values.colorMode;
    if (values.styleDirtyMask & WorkflowPropertyBit(
        WorkflowStyleProperty::Palette))
        state.colorRule.palette = values.palette;
    if (values.styleDirtyMask & WorkflowPropertyBit(
        WorkflowStyleProperty::PrimaryColor))
        state.colorRule.unifiedColor = values.primaryColor;
    if (values.styleDirtyMask & WorkflowPropertyBit(
        WorkflowStyleProperty::BorderColor))
    {
        // The full EditorState has no separate generic border-color member;
        // canonical StyleInstanceState carries this property.
    }
    if (values.styleDirtyMask & WorkflowPropertyBit(
        WorkflowStyleProperty::BorderWidth))
        state.borderWidth = values.borderWidth;
    if (values.styleDirtyMask & WorkflowPropertyBit(
        WorkflowStyleProperty::Opacity))
        state.opacityRule.unifiedOpacity = static_cast<int>(
            std::lround(values.opacity));
}

void PatchAnimationProjection(EditorState& state,
    const WorkflowProjectionPageValues& values)
{
    state.animationTemporalSource = values.animationTemporalSource;
    state.animationPreviewDuration = values.animationPreviewDuration;
    state.animationHostStart = values.animationHostStart;
    state.animationHostEnd = values.animationHostEnd;
    if (values.animationDirtyMask & WorkflowPropertyBit(
        WorkflowAnimationProperty::Enabled))
        state.animationEnabled = values.animationEnabled;
    if (values.animationDirtyMask & WorkflowPropertyBit(
        WorkflowAnimationProperty::Mode))
        state.animationMode = values.animationMode;
    if (values.animationDirtyMask & WorkflowPropertyBit(
        WorkflowAnimationProperty::Easing))
        state.animationEasing = values.animationEasing;
    if (values.animationDirtyMask & WorkflowPropertyBit(
        WorkflowAnimationProperty::RevealMode))
        state.animationRevealMode = values.animationRevealMode;
    if (values.animationDirtyMask & WorkflowPropertyBit(
        WorkflowAnimationProperty::GrowMode))
        state.animationGrowMode = values.animationGrowMode;
    if (values.animationDirtyMask & WorkflowPropertyBit(
        WorkflowAnimationProperty::StartValue))
        state.animationStartValue = static_cast<float>(values.animationStartValue);
    if (values.animationDirtyMask & WorkflowPropertyBit(
        WorkflowAnimationProperty::EndValue))
        state.animationEndValue = static_cast<float>(values.animationEndValue);
    if (values.animationDirtyMask & WorkflowPropertyBit(
        WorkflowAnimationProperty::Curve))
        state.animationCurve = g_editingState.animationCurve;
}

bool RenderMultiTargetProjectionPreview(HDC hdc, const RECT& bounds,
    const Workflow::WorkflowEditorContext& context,
    const WorkflowProjectionPageValues& values)
{
    const auto targets = ResolveSelectedProjectionTargets(context, values);
    if (!targets) return false;
    if (targets->empty()) return true;
    const int columns = static_cast<int>(std::ceil(std::sqrt(
        static_cast<double>(targets->size()))));
    const int rows = static_cast<int>((targets->size() + columns - 1) / columns);
    const int width = (std::max)(1L, bounds.right - bounds.left) / columns;
    const int height = (std::max)(1L, bounds.bottom - bounds.top) / rows;
    for (std::size_t index = 0; index < targets->size(); ++index)
    {
        auto projected = BuildWorkflowVisualProjection((*targets)[index]);
        if (!projected) return false;
        if (context.editorTarget == Workflow::EditorTarget::Style)
            PatchStyleProjection(*projected, values);
        else if (context.editorTarget == Workflow::EditorTarget::Animation)
            PatchAnimationProjection(*projected, values);
        const int column = static_cast<int>(index) % columns;
        const int row = static_cast<int>(index) / columns;
        RECT tile{bounds.left + column * width, bounds.top + row * height,
            column + 1 == columns ? bounds.right : bounds.left + (column + 1) * width,
            row + 1 == rows ? bounds.bottom : bounds.top + (row + 1) * height};
        InflateRect(&tile, -2, -2);
        RenderPreview(hdc, tile, *projected, 100.0, true);
    }
    return true;
}

bool ApplyMultiTargetProjection(
    const Workflow::WorkflowEditorContext& context,
    const WorkflowProjectionPageValues& values, std::wstring& status)
{
    const auto targets = ResolveSelectedProjectionTargets(context, values);
    auto* store = g_workflowBinding.Store();
    if (!targets || !store) return false;
    if (targets->empty())
    {
        status = L"Select at least one visual target";
        return false;
    }

    std::vector<std::pair<Workflow::NodeId, EditorState>> candidates;
    candidates.reserve(targets->size());
    for (const Workflow::NodeId& target : *targets)
    {
        auto candidate = BuildWorkflowVisualProjection(target);
        if (!candidate)
        {
            status = L"A visual target disappeared";
            return false;
        }
        if (context.editorTarget == Workflow::EditorTarget::Style)
            PatchStyleProjection(*candidate, values);
        else PatchAnimationProjection(*candidate, values);
        std::wstring validation;
        if (!ValidateEditorState(*candidate, validation))
        {
            status = validation.empty() ? L"A visual target is invalid" : validation;
            return false;
        }
        candidates.emplace_back(target, std::move(*candidate));
    }

    // All nodes and candidates are validated before the deterministic commit.
    // WorkflowInstanceStore is single-threaded here; its setters cannot fail
    // after the node-existence preflight above.
    for (auto& [target, candidate] : candidates)
    {
        const Workflow::VisualNodeState* visual = store->FindVisual(target);
        if (!visual) return false;
        if (context.editorTarget == Workflow::EditorTarget::Style)
        {
            Workflow::StyleInstanceState style = visual->style;
            if (values.styleDirtyMask & WorkflowPropertyBit(
                WorkflowStyleProperty::ColorMode))
                style.colorMode = values.colorMode;
            if (values.styleDirtyMask & WorkflowPropertyBit(
                WorkflowStyleProperty::Palette))
                style.palette = values.palette;
            if (values.styleDirtyMask & WorkflowPropertyBit(
                WorkflowStyleProperty::PrimaryColor))
                style.primaryColor = values.primaryColor;
            if (values.styleDirtyMask & WorkflowPropertyBit(
                WorkflowStyleProperty::BorderColor))
                style.borderColor = values.borderColor;
            if (values.styleDirtyMask & WorkflowPropertyBit(
                WorkflowStyleProperty::BorderWidth))
                style.borderWidth = values.borderWidth;
            if (values.styleDirtyMask & WorkflowPropertyBit(
                WorkflowStyleProperty::Opacity))
                style.opacity = values.opacity;
            if (store->SetStyleState(target, style) !=
                Workflow::InstanceStateError::None) return false;
        }
        else
        {
            Workflow::AnimationInstanceState animation = visual->animation;
            animation.previewTemporalSource = values.animationTemporalSource;
            animation.previewDurationSeconds = values.animationPreviewDuration;
            animation.hostRangeStart = values.animationHostStart;
            animation.hostRangeEnd = values.animationHostEnd;
            if (values.animationDirtyMask & WorkflowPropertyBit(
                WorkflowAnimationProperty::Enabled))
                animation.enabled = values.animationEnabled != 0;
            if (values.animationDirtyMask & WorkflowPropertyBit(
                WorkflowAnimationProperty::Mode)) animation.mode = values.animationMode;
            if (values.animationDirtyMask & WorkflowPropertyBit(
                WorkflowAnimationProperty::Easing)) animation.easing = values.animationEasing;
            if (values.animationDirtyMask & WorkflowPropertyBit(
                WorkflowAnimationProperty::RevealMode)) animation.revealMode = values.animationRevealMode;
            if (values.animationDirtyMask & WorkflowPropertyBit(
                WorkflowAnimationProperty::GrowMode)) animation.growMode = values.animationGrowMode;
            if (values.animationDirtyMask & WorkflowPropertyBit(
                WorkflowAnimationProperty::StartValue)) animation.startValue = static_cast<float>(values.animationStartValue);
            if (values.animationDirtyMask & WorkflowPropertyBit(
                WorkflowAnimationProperty::EndValue)) animation.endValue = static_cast<float>(values.animationEndValue);
            if (values.animationDirtyMask & WorkflowPropertyBit(
                WorkflowAnimationProperty::Curve)) animation.curve = g_editingState.animationCurve;
            if (store->SetAnimationState(target, animation) !=
                Workflow::InstanceStateError::None) return false;
        }
        if (!StoreWorkflowMathematicalRelation(*store, target, candidate) ||
            store->SetVisualEditorSnapshot(target, candidate) !=
            Workflow::InstanceStateError::None) return false;
        if (g_workflowRuntime) (void)g_workflowRuntime->MarkNodeDirty(target);
    }
    g_editingState = candidates.front().second;
    g_committedState = g_editingState;
    g_hasCommittedObjectState = true;
    g_editorDirty = false;
    status = L"Applied to selected Workflow targets";
    return true;
}

void UpdateMatrixCalculationSequenceSummary(
    WorkflowProjectionPageValues& values, double progressPercent)
{
    const auto context = Workflow::TemporalEvaluationContext::FromPercent(
        progressPercent);
    const auto frame = context
        ? Mathematics::EvaluateMatrixCalculationSequence(
            values.matrixCalculationSequence, *context)
        : Mathematics::EvaluatedMatrixCalculationFrame{};
    values.matrixCalculationActiveOperationId =
        frame.valid && frame.hasActiveOperation
            ? frame.activeOperationId : 0;

    std::wostringstream summary;
    summary << L"Active operation: ";
    if (frame.valid && frame.hasActiveOperation)
    {
        summary << (frame.activeResolvedIndex + 1) << L"    Step: "
            << (frame.activePresentationStepIndex + 1) << L" / "
            << frame.activePlan.presentationSteps.size()
            << L"    Local: " << std::fixed << std::setprecision(3)
            << frame.presentationProgress;
    }
    else summary << L"none";
    summary << L"    Total: " << frame.totalDuration << L"s";
    if (frame.valid && frame.finalResult &&
        frame.finalResult->type == Mathematics::CalculationValueType::Vector)
    {
        summary << L"\r\nFinal: [";
        for (std::size_t index = 0;
             index < frame.finalResult->vector.size(); ++index)
        {
            if (index != 0) summary << L", ";
            summary << Mathematics::FormatCalculationNumber(
                frame.finalResult->vector[index]);
        }
        summary << L"]";
    }
    values.matrixCalculationSummary = summary.str();
}

bool BuildTransitionPreviewProjection(
    const Workflow::WorkflowEditorContext& context,
    WorkflowProjectionPageValues& values, EditorState& projected,
    MathematicalAnalysisState& analysis,
    std::optional<MathematicalAnalysisResult>& analysisResult,
    std::optional<Workflow::CrossVisualTransitionFrame>& transitionFrame,
    std::optional<Mathematics::EvaluatedMathematicalGeometry>& mathematicalGeometry,
    std::wstring& status)
{
    if (!g_workflowRuntime || !context.activeNodeId)
        return status = L"Transition context is unavailable", false;
    // The page values are the typed draft. Synchronize them into the one
    // Transition state consumed by the shared generated-visual resolver before
    // evaluating the Preview frame.
    auto* store = g_workflowBinding.Store();
    auto* current = store ? store->FindTransition(*context.activeNodeId) : nullptr;
    if (!current) return status = L"Transition state is unavailable", false;
    Workflow::TransitionNodeState draft = *current;
    draft.mode = static_cast<Workflow::TransitionMode>((std::clamp)(
        values.transitionMode, 0, 5));
    draft.previewProgress = NormalizedProgress::FromPercent(
        values.transitionProgress).value;
    draft.easing = static_cast<Animation::AnimationCurve>((std::clamp)(
        values.transitionEasing, 0, 3));
    draft.pointStart = values.transitionPointStart;
    draft.pointEnd = values.transitionPointEnd;
    draft.integralUpperStart = values.transitionIntegralUpperStart;
    draft.integralUpperEnd = values.transitionIntegralUpperEnd;
    draft.previewDurationSeconds = values.transitionPreviewDuration;
    const auto mathematicalMode = Mathematics::
        MathematicalAnimationModeFromValue(values.mathematicalAnimationMode);
    if (!mathematicalMode)
        return status = L"Mathematical Animation mode is invalid", false;
    draft.mathematicalAnimation.mode = *mathematicalMode;
    draft.mathematicalAnimation.constructionStyle = static_cast<
        Mathematics::FormulaConstructionStyle>((std::clamp)(
            values.mathematicalConstructionStyle, 0, 2));
    draft.mathematicalAnimation.durationSeconds = values.transitionPreviewDuration;
    draft.mathematicalAnimation.easing = values.transitionEasing;
    draft.mathematicalAnimation.formulaStepDelay = values.mathematicalFormulaStepDelay;
    draft.mathematicalAnimation.matrixCellStepDelay = values.mathematicalMatrixCellStepDelay;
    draft.mathematicalAnimation.frameElementOffset = values.mathematicalFrameElementOffset;
    draft.mathematicalAnimation.cellOrder = static_cast<Mathematics::MatrixCellOrder>(
        (std::clamp)(values.mathematicalMatrixCellOrder, 0, 1));
    if (draft.mathematicalAnimation.mode ==
        Mathematics::MathematicalAnimationMode::LinearTransformation)
    {
        auto& linear = draft.mathematicalAnimation.linearTransformation;
        linear.source = static_cast<Mathematics::MatrixTransformationSource>((std::clamp)(values.matrixTransformationSource,0,5));
        linear.customTarget = {values.matrixA,values.matrixB,values.matrixC,values.matrixD};
        linear.customExpressionsEnabled = values.matrixTransformationSource == 0;
        linear.customExpressions = {values.matrixExpressionA,
            values.matrixExpressionB,values.matrixExpressionC,
            values.matrixExpressionD};
        linear.rotationDegrees=values.matrixRotationDegrees; linear.scaleX=values.matrixScaleX; linear.scaleY=values.matrixScaleY;
        linear.shearAxis=static_cast<Mathematics::MatrixShearAxis>((std::clamp)(values.matrixShearAxis,0,1));
        linear.shearFactor=values.matrixShearFactor;
        linear.reflectionAxis=static_cast<Mathematics::MatrixReflectionAxis>((std::clamp)(values.matrixReflectionAxis,0,2));
        linear.view.showBasisGrid=values.matrixShowBasisGrid!=0;
        linear.view.showReferenceGrid=values.matrixShowReferenceGrid!=0;
        linear.view.showReferenceAxes=values.matrixShowReferenceAxes!=0;
        linear.view.showBasisVectors=values.matrixShowBasisVectors!=0;
        linear.view.showObject=values.matrixShowObject!=0;
        linear.view.showSourceGhost=values.matrixShowSourceGhost!=0;
        linear.shape=static_cast<Mathematics::LinearTransformShape>((std::clamp)(values.matrixShape,0,1));
        linear.gridExtent=static_cast<std::uint8_t>((std::clamp)(values.matrixGridExtent,1,12));
        auto& object=linear.object;
        object.type=static_cast<Mathematics::MatrixTransformObjectType>(
            (std::clamp)(values.matrixObjectType,0,4));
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
    }
    if (draft.mathematicalAnimation.mode == Mathematics::
            MathematicalAnimationMode::MatrixTransformationSequence)
        draft.mathematicalAnimation.matrixTransformationSequence =
            values.matrixTransformationSequence;
    else if (draft.mathematicalAnimation.mode == Mathematics::
            MathematicalAnimationMode::MatrixCalculationSequence)
        draft.mathematicalAnimation.matrixCalculationSequence =
            values.matrixCalculationSequence;
    draft.strategySelection = static_cast<
        Workflow::TransitionStrategySelection>((std::clamp)(
            values.transitionStrategySelection, 0, 9));
    draft.appearance.mode = static_cast<Workflow::TransitionAppearanceMode>(
        (std::clamp)(values.transitionAppearanceMode, 0, 1));
    draft.appearance.fluidity = values.transitionFluidity / 100.0;
    draft.appearance.quality = static_cast<Workflow::LiquidQuality>(
        (std::clamp)(values.transitionLiquidQuality, 0, 3));
    draft.appearance.splitMergeEventProgress =
        values.transitionSplitMergeEvent / 100.0;
    draft.motion.profile = static_cast<Workflow::MotionProfile>((std::clamp)(
        values.transitionMotionProfile, 0, 2));
    draft.motion.stagger = values.transitionMotionStagger / 100.0;
    if (!store->SetTransitionState(*context.activeNodeId, draft))
        return status = L"Transition draft is unavailable", false;
    const auto temporalContext = Workflow::TemporalEvaluationContext::FromPercent(
        values.transitionProgress);
    if (!temporalContext)
        return status = L"Transition time is invalid.", false;
    std::wstring failure;
    const auto resolved = BuildWorkflowResolvedVisualProjection(
        *context.activeNodeId, *temporalContext, &failure,
        &*context.activeNodeId);
    if (!resolved)
        return status = failure.empty()
            ? L"Transition inputs are incompatible or unavailable" : failure,
            false;
    projected = resolved->state;
    analysis = resolved->analysis.value_or(MathematicalAnalysisState{});
    analysisResult = resolved->analysisResult;
    transitionFrame = resolved->transitionFrame;
    mathematicalGeometry = resolved->mathematicalGeometry;
    if (draft.mathematicalAnimation.mode ==
        Mathematics::MathematicalAnimationMode::MatrixTransformationSequence)
    {
        const auto frame=Mathematics::EvaluateMatrixTransformationSequence(
            values.matrixTransformationSequence,nullptr,*temporalContext);
        values.matrixActiveStepId=frame.valid&&frame.hasActiveStep?
            frame.activeStepId:0;
        std::wostringstream summary;
        summary<<L"Active step: ";
        if(frame.valid && frame.hasActiveStep)
            summary<<(frame.activeStepIndex+1)<<L" / "
                <<values.matrixTransformationSequence.steps.size()
                <<L"    Local: "<<std::fixed<<std::setprecision(3)
                <<frame.localProgress;
        else summary<<L"none";
        summary<<L"    Total: "<<frame.totalDuration<<L"s";
        if(frame.valid) summary<<L"\r\nFinal: ["<<frame.finalCumulative.a<<L" "
            <<frame.finalCumulative.b<<L"; "<<frame.finalCumulative.c<<L" "
            <<frame.finalCumulative.d<<L"]";
        values.matrixSequenceSummary=summary.str();
        if(frame.valid)
        {
            std::wostringstream matrix;
            matrix<<std::fixed<<std::setprecision(3)<<L"C(t) = ["
                <<frame.currentCumulative.a<<L"  "<<frame.currentCumulative.b
                <<L"]  ["<<frame.currentCumulative.c<<L"  "
                <<frame.currentCumulative.d<<L"]";
            values.matrixCurrentReadout=matrix.str();
        }
    }
    else if (draft.mathematicalAnimation.mode ==
        Mathematics::MathematicalAnimationMode::MatrixCalculationSequence)
    {
        UpdateMatrixCalculationSequenceSummary(values,
            values.transitionProgress);
    }
    status = L"Editor-local generated Visual Preview";
    return true;
}

void PopulateTransitionEditorMetadata(
    const Workflow::WorkflowEditorContext& context,
    const Workflow::TransitionNodeState& transition,
    WorkflowProjectionPageValues& values)
{
    values.transitionPlan.reset();
    values.transitionModeOptions.clear();
    values.transitionStrategyOptions = {
        Workflow::TransitionStrategySelection::Automatic};
    values.transitionResolvedStrategy.reset();
    values.transitionSourceName.clear();
    values.transitionTargetName.clear();
    values.transitionSourceDetail.clear();
    values.transitionTargetDetail.clear();
    if (!g_workflowRuntime || !context.activeNodeId) return;
    auto* store = g_workflowBinding.Store();
    if (!store) return;
    const auto& graph = g_workflowRuntime->Graph();
    const auto sequenceResolution = Workflow::ResolveTemporalVisualSequence(
        graph, *store, *context.activeNodeId);
    if (!sequenceResolution.IsResolved()) return;
    const auto& sequence = *sequenceResolution.sequence;
    const auto segmentIt = std::find_if(sequence.segments.begin(),
        sequence.segments.end(), [&](const Workflow::TemporalVisualSegment& value)
        {
            return value.transitionNodeId == *context.activeNodeId;
        });
    if (segmentIt == sequence.segments.end()) return;
    const Workflow::NodeId& sourceKey = segmentIt->sourceVisualNodeId;
    const Workflow::NodeId& targetKey = segmentIt->targetVisualNodeId;
    if (const auto* source = graph.FindNode(sourceKey))
        values.transitionSourceName = Utf8ToWide(source->Name().c_str());
    if (const auto* target = graph.FindNode(targetKey))
        values.transitionTargetName = Utf8ToWide(target->Name().c_str());
    const auto functionDetail = [](const Workflow::NodeId& nodeId)
    {
        const auto projection = BuildWorkflowVisualProjection(nodeId);
        if (!projection || !projection->functionEnabled) return std::wstring{};
        std::wostringstream text;
        text << L"f(x)=" << projection->functionExpression << L"  ["
            << projection->functionXMin << L", "
            << projection->functionXMax << L"]";
        return text.str();
    };
    values.transitionSourceDetail = functionDetail(sourceKey);
    values.transitionTargetDetail = functionDetail(targetKey);
    const auto sourceProjection = BuildWorkflowVisualProjection(sourceKey);
    const auto targetProjection = BuildWorkflowVisualProjection(targetKey);
    const auto sourceGeometry = sourceProjection
        ? BuildTransitionGeometryInput(*sourceProjection) : std::nullopt;
    const auto targetGeometry = targetProjection
        ? BuildTransitionGeometryInput(*targetProjection) : std::nullopt;
    if (!sourceGeometry || !targetGeometry) return;
    const auto capability = Workflow::ResolveTemporalSegmentCapabilities(
        *segmentIt, sourceGeometry->capabilities, targetGeometry->capabilities);
    if (!capability.plan.IsValid()) return;
    values.transitionPlan = capability.plan;
    values.transitionModeOptions = Workflow::BuildCompatibleTransitionModes(
        *values.transitionPlan);
    values.transitionMode = static_cast<int>(capability.transition.mode);
    values.transitionStrategyOptions =
        Workflow::BuildCompatibleStrategySelections(*values.transitionPlan);
    values.transitionResolvedStrategy = Workflow::ResolveTransitionStrategy(
        *values.transitionPlan, transition.strategySelection);
}

bool HandleWorkflowProjectionPage(WorkflowProjectionPageEvent event,
    const Workflow::WorkflowEditorContext& context,
    WorkflowProjectionPageValues& values, std::wstring& status, void* callbackContext)
{
    const HWND window = reinterpret_cast<HWND>(callbackContext);
    if (!window || !IsWindow(window) || !context.IsActive() ||
        g_workflowBinding.Context().activeNodeId != context.activeNodeId ||
        g_workflowBinding.Context().editorTarget != context.editorTarget)
    {
        status = L"Workflow projection context is no longer active";
        return false;
    }

    if (event == WorkflowProjectionPageEvent::RenderPreview)
    {
        if (!values.previewHdc || IsRectEmpty(&values.previewRect)) return false;
        if (context.editorTarget == Workflow::EditorTarget::Transition)
        {
            EditorState projected;
            MathematicalAnalysisState analysis;
            std::optional<MathematicalAnalysisResult> analysisResult;
            std::optional<Workflow::CrossVisualTransitionFrame> transitionFrame;
            std::optional<Mathematics::EvaluatedMathematicalGeometry> mathematicalGeometry;
            if (!BuildTransitionPreviewProjection(context, values, projected,
                    analysis, analysisResult, transitionFrame,
                    mathematicalGeometry, status))
            {
#if defined(_DEBUG)
                std::wostringstream fields;
                fields << L"node=" << DiagnosticNodeId(*context.activeNodeId)
                    << L" valid=0 draw=skipped reason=" << status;
                LogPR61HotfixDiagnostic(L"TRANSITION_PREVIEW_DRAW", fields.str());
#endif
                return false;
            }
#if defined(_DEBUG)
            {
                std::wostringstream fields;
                fields << L"node=" << DiagnosticNodeId(*context.activeNodeId)
                    << L" valid=1 draw=entered chartType="
                    << projected.chartType << L" function="
                    << projected.functionEnabled << L" dataCount="
                    << projected.data.size() << L" point="
                    << analysis.pointEnabled << L" tangent="
                    << analysis.tangentEnabled;
                LogPR61HotfixDiagnostic(L"TRANSITION_PREVIEW_DRAW", fields.str());
            }
#endif
            RenderPreview(values.previewHdc, values.previewRect, projected,
                100.0, true, &analysis, nullptr, L"Transition",
                transitionFrame ? &*transitionFrame : nullptr,
                mathematicalGeometry ? &*mathematicalGeometry : nullptr,
                analysisResult ? &*analysisResult : nullptr);
            return true;
        }
        if ((context.editorTarget == Workflow::EditorTarget::Style ||
             context.editorTarget == Workflow::EditorTarget::Animation) &&
            values.candidateTargetCount > 1)
            return RenderMultiTargetProjectionPreview(values.previewHdc,
                values.previewRect, context, values);
        RenderPreview(values.previewHdc, values.previewRect, g_editingState,
            100.0, true,
            context.editorTarget == Workflow::EditorTarget::Function
                ? &values.functionAnalysis : nullptr,
            context.editorTarget == Workflow::EditorTarget::Function
                ? &values : nullptr,
            context.editorTarget == Workflow::EditorTarget::Function
                ? L"Function" : L"Projection");
        return true;
    }

    if (context.editorTarget == Workflow::EditorTarget::RelationSampling)
    {
        auto* store = g_workflowBinding.Store();
        auto* runtime = g_workflowRuntime;
        auto sampling = store && context.activeNodeId
            ? store->FindRelationSampling(*context.activeNodeId) : nullptr;
        if (!sampling || !runtime)
            return status = L"Relation Sampling state is unavailable", false;

        const auto refreshPreview = [&]()
        {
            values.relationSamplingPreview.clear();
            values.relationSamplingRowCount = 0;
            values.relationSamplingPreviewTruncated = false;
            const Mathematics::MathematicalRelation* relation = nullptr;
            for (const auto& [connectionId, connection] :
                runtime->Graph().Connections())
            {
                (void)connectionId;
                if (connection.targetNodeId != *context.activeNodeId ||
                    connection.targetPortId !=
                        Workflow::kRelationSamplingInputPortId) continue;
                (void)runtime->Execute(connection.sourceNodeId);
                if (const auto* output = runtime->Output(connection.sourceNodeId,
                        connection.sourcePortId))
                    relation = output->AsRelation();
                break;
            }
            if (!relation)
            {
                values.relationSamplingPreview =
                    L"Connect a Function / Mathematical Relation input.";
                return;
            }
            const auto sampled = Mathematics::SampleRelationToDataset(
                *relation, values.relationSampling);
            if (!sampled.dataset)
            {
                values.relationSamplingPreview = sampled.status ==
                    Mathematics::RelationDatasetStatus::UnsupportedRelation
                    ? L"This relation mode is explicitly unsupported."
                    : L"The sampling specification is invalid.";
                return;
            }
            const auto& dataset = *sampled.dataset;
            values.relationSamplingRowCount = dataset.rows.size();
            constexpr std::size_t kPreviewRows = 12;
            values.relationSamplingPreviewTruncated =
                dataset.rows.size() > kPreviewRows;
            std::wostringstream text;
            for (std::size_t column = 0; column < dataset.columns.size(); ++column)
            {
                if (column) text << L'\t';
                const auto& name = dataset.columns[column].displayName;
                text << std::wstring(name.begin(), name.end());
            }
            text << L"\r\n";
            const auto cellText = [](const DataModel::DatasetCell& cell)
            {
                if (cell.status == DataModel::DatasetCellStatus::Finite)
                {
                    std::wostringstream value;
                    value << std::setprecision(8) << cell.value;
                    return value.str();
                }
                switch (cell.status)
                {
                case DataModel::DatasetCellStatus::Missing: return std::wstring(L"Missing");
                case DataModel::DatasetCellStatus::Undefined: return std::wstring(L"Undefined");
                case DataModel::DatasetCellStatus::PositiveInfinity: return std::wstring(L"+Infinity");
                case DataModel::DatasetCellStatus::NegativeInfinity: return std::wstring(L"-Infinity");
                case DataModel::DatasetCellStatus::DoesNotExist: return std::wstring(L"DoesNotExist");
                case DataModel::DatasetCellStatus::Unsupported: return std::wstring(L"Unsupported");
                case DataModel::DatasetCellStatus::Indeterminate: return std::wstring(L"Indeterminate");
                default: return std::wstring(L"?");
                }
            };
            const std::size_t shown = (std::min)(dataset.rows.size(), kPreviewRows);
            for (std::size_t row = 0; row < shown; ++row)
            {
                for (std::size_t column = 0;
                    column < dataset.rows[row].cells.size(); ++column)
                {
                    if (column) text << L'\t';
                    text << cellText(dataset.rows[row].cells[column]);
                }
                text << L"\r\n";
            }
            if (values.relationSamplingPreviewTruncated) text << L"…";
            values.relationSamplingPreview = text.str();
        };

        if (event == WorkflowProjectionPageEvent::Load)
        {
            values.relationSampling = sampling->specification;
            refreshPreview();
            status = L"Ready";
            return true;
        }
        if (event == WorkflowProjectionPageEvent::PreviewStateChanged)
        {
            refreshPreview();
            status = L"Editor-local Dataset Preview";
            return true;
        }
        if (event == WorkflowProjectionPageEvent::Apply)
        {
            Workflow::RelationSamplingNodeController controller(
                *context.activeNodeId, sampling, *runtime);
            if (!controller.Apply(values.relationSampling))
                return status = L"Failed to apply Relation Sampling settings", false;
            refreshPreview();
            status = L"Applied to Workflow Draft";
            return true;
        }
        return false;
    }

    if (context.editorTarget == Workflow::EditorTarget::Transition)
    {
        auto* store = g_workflowBinding.Store();
        auto* transition = store && context.activeNodeId
            ? store->FindTransition(*context.activeNodeId) : nullptr;
        if (!transition)
            return status = L"Transition state is unavailable", false;
        if (event == WorkflowProjectionPageEvent::
                MathematicalAnimationModeChanged)
        {
            const auto mode = Mathematics::
                MathematicalAnimationModeFromValue(
                    values.mathematicalAnimationMode);
            if (!mode)
                return status = L"Mathematical Animation mode is invalid",
                    false;
            Workflow::TransitionNodeState next = *transition;
            next.mathematicalAnimation.mode = *mode;
            if (!store->SetTransitionState(*context.activeNodeId,
                    std::move(next)))
                return status = L"Failed to change Mathematical Animation mode",
                    false;
            if (g_workflowRuntime)
                (void)g_workflowRuntime->MarkNodeDirty(
                    *context.activeNodeId);
            status = L"Mathematical Animation mode changed";
            return true;
        }
        if (event == WorkflowProjectionPageEvent::Load)
        {
            values.transitionMode = static_cast<int>(transition->mode);
            values.transitionProgress = NormalizedProgress::FromUnit(
                transition->previewProgress).value * 100.0;
            values.transitionEasing = static_cast<int>(transition->easing);
            values.transitionPointStart = transition->pointStart;
            values.transitionPointEnd = transition->pointEnd;
            values.transitionIntegralUpperStart =
                transition->integralUpperStart;
            values.transitionIntegralUpperEnd = transition->integralUpperEnd;
            values.transitionPreviewDuration =
                transition->previewDurationSeconds;
            values.transitionStrategySelection = static_cast<int>(
                transition->strategySelection);
            values.transitionAppearanceMode = static_cast<int>(
                transition->appearance.mode);
            values.transitionFluidity = transition->appearance.fluidity * 100.0;
            values.transitionLiquidQuality = static_cast<int>(
                transition->appearance.quality);
            values.transitionSplitMergeEvent =
                transition->appearance.splitMergeEventProgress * 100.0;
            values.transitionMotionProfile = static_cast<int>(
                transition->motion.profile);
            values.transitionMotionStagger = transition->motion.stagger * 100.0;
            values.mathematicalAnimationMode = static_cast<int>(
                transition->mathematicalAnimation.mode);
            values.mathematicalConstructionStyle = static_cast<int>(
                transition->mathematicalAnimation.constructionStyle);
            values.mathematicalFormulaStepDelay =
                transition->mathematicalAnimation.formulaStepDelay;
            values.mathematicalMatrixCellOrder = static_cast<int>(
                transition->mathematicalAnimation.cellOrder);
            values.mathematicalMatrixCellStepDelay =
                transition->mathematicalAnimation.matrixCellStepDelay;
            values.mathematicalFrameElementOffset =
                transition->mathematicalAnimation.frameElementOffset;
            values.matrixTransformationSequence =
                transition->mathematicalAnimation.matrixTransformationSequence;
            values.matrixCalculationSequence =
                transition->mathematicalAnimation.matrixCalculationSequence;
            if (!values.matrixCalculationSequence.operations.empty() &&
                std::none_of(values.matrixCalculationSequence.operations.begin(),
                    values.matrixCalculationSequence.operations.end(),
                    [&](const auto& operation) {
                        return operation.id ==
                            values.matrixCalculationSelectedOperationId;
                    }))
                values.matrixCalculationSelectedOperationId =
                    values.matrixCalculationSequence.operations.front().id;
            if (!values.matrixTransformationSequence.steps.empty() &&
                std::none_of(values.matrixTransformationSequence.steps.begin(),
                    values.matrixTransformationSequence.steps.end(),
                    [&](const auto& step) {
                        return step.id == values.matrixSelectedStepId;
                    }))
                values.matrixSelectedStepId =
                    values.matrixTransformationSequence.steps.front().id;
            {
                const bool sequenceMode=transition->mathematicalAnimation.mode==
                    Mathematics::MathematicalAnimationMode::MatrixTransformationSequence;
                const auto selected=sequenceMode?std::find_if(
                    values.matrixTransformationSequence.steps.begin(),
                    values.matrixTransformationSequence.steps.end(),
                    [&](const auto& step){return step.id==values.matrixSelectedStepId;}):
                    values.matrixTransformationSequence.steps.end();
                auto linear=transition->mathematicalAnimation.linearTransformation;
                if(sequenceMode && selected!=
                    values.matrixTransformationSequence.steps.end())
                {
                    linear.source=selected->operation.source;
                    linear.customTarget=selected->operation.customTarget;
                    linear.rotationDegrees=selected->operation.rotationDegrees;
                    linear.scaleX=selected->operation.scaleX;
                    linear.scaleY=selected->operation.scaleY;
                    linear.shearAxis=selected->operation.shearAxis;
                    linear.shearFactor=selected->operation.shearFactor;
                    linear.reflectionAxis=selected->operation.reflectionAxis;
                    linear.customExpressionsEnabled=
                        selected->operation.customExpressionsEnabled;
                    linear.customExpressions=selected->operation.customExpressions;
                }
                values.matrixTransformationSource=static_cast<int>(linear.source);
                values.matrixA=linear.customTarget.a; values.matrixB=linear.customTarget.b;
                values.matrixC=linear.customTarget.c; values.matrixD=linear.customTarget.d;
                const auto expressions=linear.customExpressionsEnabled?
                    linear.customExpressions:Mathematics::MatrixExpression2x2{
                        FormatCurveParameter(values.matrixA),
                        FormatCurveParameter(values.matrixB),
                        FormatCurveParameter(values.matrixC),
                        FormatCurveParameter(values.matrixD)};
                values.matrixExpressionA=expressions.a;
                values.matrixExpressionB=expressions.b;
                values.matrixExpressionC=expressions.c;
                values.matrixExpressionD=expressions.d;
                values.matrixRotationDegrees=linear.rotationDegrees; values.matrixScaleX=linear.scaleX; values.matrixScaleY=linear.scaleY;
                values.matrixShearAxis=static_cast<int>(linear.shearAxis); values.matrixShearFactor=linear.shearFactor;
                values.matrixReflectionAxis=static_cast<int>(linear.reflectionAxis);
                const auto presentation=sequenceMode?
                    values.matrixTransformationSequence.presentation:
                    Mathematics::MakeLinearTransformationPresentation(
                        transition->mathematicalAnimation.linearTransformation);
                values.matrixShowBasisGrid=presentation.view.showBasisGrid;
                values.matrixShowReferenceGrid=presentation.view.showReferenceGrid;
                values.matrixShowReferenceAxes=presentation.view.showReferenceAxes;
                values.matrixShowBasisVectors=presentation.view.showBasisVectors;
                values.matrixShowObject=presentation.view.showObject;
                values.matrixShowSourceGhost=presentation.view.showSourceGhost;
                values.matrixShape=static_cast<int>(presentation.shape); values.matrixGridExtent=presentation.gridExtent;
                const auto& object=sequenceMode?
                    values.matrixTransformationSequence.object:
                    transition->mathematicalAnimation.linearTransformation.object;
                values.matrixObjectType=static_cast<int>(object.type);
                values.matrixPointX=object.point.x; values.matrixPointY=object.point.y;
                values.matrixVectorOperationMode=static_cast<int>(object.vectorMode);
                const auto vectorSource=object.vectorMode==
                        Mathematics::VectorTransformationMode::DirectTransition
                    ? object.vectorTransition.source : object.vector;
                values.matrixVectorX=vectorSource.x;
                values.matrixVectorY=vectorSource.y;
                values.matrixVectorTargetX=object.vectorTransition.target.x;
                values.matrixVectorTargetY=object.vectorTransition.target.y;
                values.matrixFunctionExpression=object.functionExpression;
                values.matrixFunctionXMin=object.functionXMin;
                values.matrixFunctionXMax=object.functionXMax;
                values.matrixImagePath=object.imagePath;
                values.matrixImageCenterX=object.imageCenter.x;
                values.matrixImageCenterY=object.imageCenter.y;
                values.matrixImageWidth=object.imageWidth;
                values.matrixImageHeight=object.imageHeight;
                values.matrixImageOpacity=object.imageOpacity;
                const auto evaluated=sequenceMode?
                    Mathematics::EvaluateMatrixTransformationSequence(
                        values.matrixTransformationSequence,nullptr,
                        Workflow::TemporalEvaluationContext{transition->previewProgress}):
                    Mathematics::EvaluatedMatrixSequenceFrame{};
                values.matrixActiveStepId=sequenceMode&&evaluated.valid&&
                    evaluated.hasActiveStep?evaluated.activeStepId:0;
                const auto single=sequenceMode?Mathematics::EvaluatedLinearTransformFrame{}:
                    Mathematics::EvaluateTemporalMatrixTransformation(linear,nullptr,
                        Workflow::TemporalEvaluationContext{transition->previewProgress});
                const auto matrix=sequenceMode?evaluated.currentCumulative:single.matrix;
                if((sequenceMode&&evaluated.valid)||(!sequenceMode&&single.valid)){ std::wostringstream text; text<<std::fixed<<std::setprecision(3)
                    <<L"A(t) = ["<<matrix.a<<L"  "<<matrix.b<<L"]  ["
                    <<matrix.c<<L"  "<<matrix.d<<L"]"; values.matrixCurrentReadout=text.str();
                    if(sequenceMode){std::wostringstream summary; summary<<L"Active step: ";
                        if(evaluated.hasActiveStep) summary<<(evaluated.activeStepIndex+1)<<L" / "<<values.matrixTransformationSequence.steps.size()
                            <<L"    Local: "<<std::fixed<<std::setprecision(3)
                            <<evaluated.localProgress;
                        else summary<<L"none"; summary<<L"    Total: "<<evaluated.totalDuration<<L"s"
                            <<L"\r\nFinal: ["<<evaluated.finalCumulative.a<<L" "
                            <<evaluated.finalCumulative.b<<L"; "
                            <<evaluated.finalCumulative.c<<L" "
                            <<evaluated.finalCumulative.d<<L"]";
                        values.matrixSequenceSummary=summary.str();}}
                else values.matrixCurrentReadout=L"A(t): connected 2x2 matrix required";
            }
            if (transition->mathematicalAnimation.mode == Mathematics::
                MathematicalAnimationMode::MatrixCalculationSequence)
                UpdateMatrixCalculationSequenceSummary(values,
                    values.transitionProgress);
            values.animationHostStart = g_editingState.animationHostStart;
            values.animationHostEnd = g_editingState.animationHostEnd;
            values.observedHostProgress = g_hostPreviewProgress;
            values.hostProgressAvailable = g_hasHostPreviewProgress;
            PopulateTransitionEditorMetadata(context, *transition, values);
            status = L"Transition uses shared normalized time for Preview and Formal projection";
            return true;
        }
        if (event == WorkflowProjectionPageEvent::PreviewStateChanged ||
            event == WorkflowProjectionPageEvent::Apply)
        {
            Workflow::TransitionNodeState next = *transition;
            next.mode = static_cast<Workflow::TransitionMode>(
                (std::clamp)(values.transitionMode, 0, 5));
            next.previewProgress = NormalizedProgress::FromPercent(
                values.transitionProgress).value;
            next.easing = static_cast<Animation::AnimationCurve>(
                (std::clamp)(values.transitionEasing, 0, 3));
            next.pointStart = values.transitionPointStart;
            next.pointEnd = values.transitionPointEnd;
            next.integralUpperStart = values.transitionIntegralUpperStart;
            next.integralUpperEnd = values.transitionIntegralUpperEnd;
            next.previewDurationSeconds = values.transitionPreviewDuration;
            next.strategySelection = static_cast<
                Workflow::TransitionStrategySelection>((std::clamp)(
                    values.transitionStrategySelection, 0, 9));
            next.appearance.mode = static_cast<
                Workflow::TransitionAppearanceMode>((std::clamp)(
                    values.transitionAppearanceMode, 0, 1));
            next.appearance.fluidity = values.transitionFluidity / 100.0;
            next.appearance.quality = static_cast<Workflow::LiquidQuality>(
                (std::clamp)(values.transitionLiquidQuality, 0, 3));
            next.appearance.splitMergeEventProgress =
                values.transitionSplitMergeEvent / 100.0;
            next.motion.profile = static_cast<Workflow::MotionProfile>(
                (std::clamp)(values.transitionMotionProfile, 0, 2));
            next.motion.stagger = values.transitionMotionStagger / 100.0;
            const auto mathematicalMode = Mathematics::
                MathematicalAnimationModeFromValue(
                    values.mathematicalAnimationMode);
            if (!mathematicalMode)
                return status = L"Mathematical Animation mode is invalid",
                    false;
            next.mathematicalAnimation.mode = *mathematicalMode;
            next.mathematicalAnimation.constructionStyle = static_cast<
                Mathematics::FormulaConstructionStyle>((std::clamp)(
                    values.mathematicalConstructionStyle, 0, 2));
            next.mathematicalAnimation.durationSeconds = values.transitionPreviewDuration;
            next.mathematicalAnimation.easing = values.transitionEasing;
            next.mathematicalAnimation.formulaStepDelay = values.mathematicalFormulaStepDelay;
            next.mathematicalAnimation.matrixCellStepDelay = values.mathematicalMatrixCellStepDelay;
            next.mathematicalAnimation.frameElementOffset = values.mathematicalFrameElementOffset;
            next.mathematicalAnimation.cellOrder = static_cast<
                Mathematics::MatrixCellOrder>((std::clamp)(
                    values.mathematicalMatrixCellOrder, 0, 1));
            if (next.mathematicalAnimation.mode == Mathematics::
                MathematicalAnimationMode::LinearTransformation)
            {
                auto& linear=next.mathematicalAnimation.linearTransformation;
                linear.source=static_cast<Mathematics::MatrixTransformationSource>((std::clamp)(values.matrixTransformationSource,0,5));
                linear.customTarget={values.matrixA,values.matrixB,values.matrixC,values.matrixD};
                linear.customExpressionsEnabled=values.matrixTransformationSource==0;
                linear.customExpressions={values.matrixExpressionA,
                    values.matrixExpressionB,values.matrixExpressionC,
                    values.matrixExpressionD};
                linear.rotationDegrees=values.matrixRotationDegrees; linear.scaleX=values.matrixScaleX; linear.scaleY=values.matrixScaleY;
                linear.shearAxis=static_cast<Mathematics::MatrixShearAxis>((std::clamp)(values.matrixShearAxis,0,1)); linear.shearFactor=values.matrixShearFactor;
                linear.reflectionAxis=static_cast<Mathematics::MatrixReflectionAxis>((std::clamp)(values.matrixReflectionAxis,0,2));
                linear.view.showBasisGrid=values.matrixShowBasisGrid!=0;
                linear.view.showReferenceGrid=values.matrixShowReferenceGrid!=0;
                linear.view.showReferenceAxes=values.matrixShowReferenceAxes!=0;
                linear.view.showBasisVectors=values.matrixShowBasisVectors!=0;
                linear.view.showObject=values.matrixShowObject!=0;
                linear.view.showSourceGhost=values.matrixShowSourceGhost!=0;
                linear.shape=static_cast<Mathematics::LinearTransformShape>((std::clamp)(values.matrixShape,0,1)); linear.gridExtent=static_cast<std::uint8_t>((std::clamp)(values.matrixGridExtent,1,12));
                auto& object=linear.object;
                object.type=static_cast<Mathematics::MatrixTransformObjectType>(
                    (std::clamp)(values.matrixObjectType,0,4));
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
            }
            if (next.mathematicalAnimation.mode == Mathematics::
                    MathematicalAnimationMode::MatrixTransformationSequence)
                next.mathematicalAnimation.matrixTransformationSequence =
                    values.matrixTransformationSequence;
            else if (next.mathematicalAnimation.mode == Mathematics::
                    MathematicalAnimationMode::MatrixCalculationSequence)
                next.mathematicalAnimation.matrixCalculationSequence =
                    values.matrixCalculationSequence;
            if(next.mathematicalAnimation.mode==Mathematics::
                MathematicalAnimationMode::MatrixTransformationSequence)
            {
                const auto context=Workflow::TemporalEvaluationContext::FromPercent(
                    values.transitionProgress);
                const auto frame=context?Mathematics::EvaluateMatrixTransformationSequence(
                    values.matrixTransformationSequence,nullptr,*context):
                    Mathematics::EvaluatedMatrixSequenceFrame{};
                values.matrixActiveStepId=frame.valid&&frame.hasActiveStep?
                    frame.activeStepId:0;
                std::wostringstream summary;
                summary<<L"Active step: ";
                if(frame.valid&&frame.hasActiveStep)
                    summary<<(frame.activeStepIndex+1)<<L" / "
                        <<values.matrixTransformationSequence.steps.size()
                        <<L"    Local: "<<std::fixed<<std::setprecision(3)
                        <<frame.localProgress;
                else summary<<L"none";
                summary<<L"    Total: "<<frame.totalDuration<<L"s";
                if(frame.valid) summary<<L"\r\nFinal: ["
                    <<frame.finalCumulative.a<<L" "<<frame.finalCumulative.b
                    <<L"; "<<frame.finalCumulative.c<<L" "
                    <<frame.finalCumulative.d<<L"]";
                values.matrixSequenceSummary=summary.str();
                if(frame.valid)
                {
                    std::wostringstream matrix;
                    matrix<<std::fixed<<std::setprecision(3)<<L"C(t) = ["
                        <<frame.currentCumulative.a<<L"  "
                        <<frame.currentCumulative.b<<L"]  ["
                        <<frame.currentCumulative.c<<L"  "
                        <<frame.currentCumulative.d<<L"]";
                    values.matrixCurrentReadout=matrix.str();
                }
            }
            else if (next.mathematicalAnimation.mode == Mathematics::
                MathematicalAnimationMode::MatrixCalculationSequence)
            {
                UpdateMatrixCalculationSequenceSummary(values,
                    values.transitionProgress);
            }
            if (!store->SetTransitionState(*context.activeNodeId,
                    std::move(next)))
                return status = L"Failed to update Transition state", false;
            status = event == WorkflowProjectionPageEvent::Apply
                ? L"Applied to Workflow Draft"
                : L"Editor-local Transition Preview";
            return true;
        }
        return false;
    }

    const auto candidateTargets = (context.editorTarget ==
            Workflow::EditorTarget::Style || context.editorTarget ==
            Workflow::EditorTarget::Animation)
        ? ResolveProjectionTargets(context) : std::nullopt;
    const bool targetSelector = candidateTargets && candidateTargets->size() > 1;
    const auto projectionTargets = candidateTargets
        ? ResolveSelectedProjectionTargets(context, values) : std::nullopt;
    const bool mixedTargets = projectionTargets && projectionTargets->size() > 1;
    EditorState state;
    if (targetSelector)
    {
        const auto& representativeTargets = projectionTargets &&
            !projectionTargets->empty() ? *projectionTargets : *candidateTargets;
        const auto first = BuildWorkflowVisualProjection(
            representativeTargets.front());
        if (first) state = *first;
        else
        {
            status = L"Workflow canonical state is unavailable";
            return false;
        }
    }
    else if (!LoadWorkflowEditorState(state))
    {
        status = L"Workflow canonical state is unavailable";
        return false;
    }
    if (event == WorkflowProjectionPageEvent::ImportData)
    {
        OpenDataImportWorkflow(window);
        status = L"Data Import closed";
        return true;
    }
    if (event == WorkflowProjectionPageEvent::Load)
    {
        values.candidateTargetCount = candidateTargets
            ? candidateTargets->size() : 1;
        values.targetCount = projectionTargets ? projectionTargets->size() : 1;
        values.dataValues.reserve(state.data.size());
        for (const EditorDataPoint& point : state.data)
            values.dataValues.push_back(point.value);
        values.xMode = static_cast<int>(state.xData.mode);
        values.valueMode = DataTransform::ValueModeToHostValue(state.valueMode);
        values.explicitXValues.assign(state.xData.values.begin(),
            state.xData.values.begin() + (std::min)(state.data.size(),
                state.xData.values.size()));
        values.chartType = state.chartType;
        values.width = state.width;
        values.height = state.height;
        values.barBaselineMode = static_cast<int>(state.barBaselineMode);
        values.customBarBaseline = state.customBarBaseline;
        values.barSpacing = state.spacing;
        values.polarStyle = state.polarStyle;
        values.polarDirection = state.direction;
        values.polarStartAngle = state.startAngle;
        values.polarInnerRadius = state.innerRadius;
        values.boxOrientation = state.boxOrientation;
        values.boxWhiskerMode = state.boxWhiskerMode;
        values.boxWidth = state.boxWidth;
        values.heatmapRows = state.heatmapRows;
        values.heatmapColumns = state.heatmapColumns;
        values.heatmapCellSpacing = state.heatmapCellSpacing;
        values.heatmapDefaultValue = state.heatmapDefaultValue;
        values.distributionFitMode = state.distributionFitMode;
        values.kdeBandwidthMode = state.kdeBandwidthMode;
        values.distributionExtent = state.distributionExtent;
        values.kdeManualBandwidth = state.kdeManualBandwidth;
        values.primaryColor = state.colorRule.unifiedColor;
        values.colorMode = state.colorRule.mode;
        values.palette = state.colorRule.palette;
        const Workflow::VisualNodeState* firstVisual = projectionTargets &&
            !projectionTargets->empty() && g_workflowBinding.Store()
            ? g_workflowBinding.Store()->FindVisual(projectionTargets->front())
            : g_workflowBinding.ActiveVisual();
        if (context.editorTarget == Workflow::EditorTarget::Chart &&
            firstVisual && context.activeNodeId)
        {
            if (const auto* dataset = ResolveConnectedChartDataset(
                    *context.activeNodeId))
            {
                values.datasetConnected = true;
                values.datasetColumns = dataset->columns;
                values.datasetChartMapping = firstVisual->datasetChartMapping;
                values.datasetPresentationView.mode =
                    values.datasetChartMapping.parallelPresentationMode;
                values.datasetPresentationView.activeSeriesIdentity =
                    values.datasetChartMapping.activeSeriesIdentity;
                if (values.datasetChartMapping.mode ==
                    DataModel::DatasetChartMappingMode::Auto)
                {
                    const auto previousMapping = values.datasetChartMapping;
                    const auto analysisSource =
                        values.datasetChartMapping.source;
                    const auto legendMode = values.datasetChartMapping.legendMode;
                    const auto labels = values.datasetChartMapping.seriesLabelOverrides;
                    const auto parallel = values.datasetChartMapping.
                        parallelPresentationMode;
                    const auto activeSeries = values.datasetChartMapping.
                        activeSeriesIdentity;
                    const auto barLayout = values.datasetChartMapping.barLayoutMode;
                    const auto histogramMode = values.datasetChartMapping.histogramMode;
                    const auto histogramBinCount =
                        values.datasetChartMapping.histogramBinCount;
                    const auto histogramEdges =
                        values.datasetChartMapping.histogramEdges;
                    if (const auto automatic =
                        DataModel::ResolveAutomaticChartMapping(*dataset))
                    {
                        values.datasetChartMapping = *automatic;
                        values.datasetChartMapping.source = analysisSource;
                        values.datasetChartMapping.legendMode = legendMode;
                        values.datasetChartMapping.seriesLabelOverrides = labels;
                        values.datasetChartMapping.parallelPresentationMode = parallel;
                        values.datasetChartMapping.activeSeriesIdentity = activeSeries;
                        values.datasetChartMapping.barLayoutMode = barLayout;
                        values.datasetChartMapping.histogramMode = histogramMode;
                        values.datasetChartMapping.histogramBinCount =
                            histogramBinCount;
                        values.datasetChartMapping.histogramEdges = histogramEdges;
                        values.datasetChartMapping.tabType = previousMapping.tabType;
                        values.datasetChartMapping.dataViewDimensionColumnId =
                            previousMapping.dataViewDimensionColumnId;
                        values.datasetChartMapping.activeDataViewIdentity =
                            previousMapping.activeDataViewIdentity;
                        values.datasetChartMapping.dataViewOrdering =
                            previousMapping.dataViewOrdering;
                        values.datasetChartMapping.dataViewMissingKeyPolicy =
                            previousMapping.dataViewMissingKeyPolicy;
                        values.datasetChartMapping.dataViewTransitionEffect =
                            previousMapping.dataViewTransitionEffect;
                        values.datasetChartMapping.
                            dataViewTransitionDurationMilliseconds =
                            previousMapping.dataViewTransitionDurationMilliseconds;
                        values.datasetChartMapping.dataViewTransitionEasing =
                            previousMapping.dataViewTransitionEasing;
                    }
                }
                values.datasetPresentationViews.clear();
                std::string mappingDiagnostic;
                if (values.datasetChartMapping.tabType ==
                    DataModel::DatasetTabType::DataView)
                {
                    const auto partitions = DataModel::ResolveDataViewPartitions(
                        *dataset, values.datasetChartMapping);
                    if (partitions.IsReady())
                    {
                        if (values.datasetChartMapping.activeDataViewIdentity.empty())
                            values.datasetChartMapping.activeDataViewIdentity =
                                partitions.selectedPartitionIdentity;
                        for (const auto& partition : partitions.partitions)
                            values.datasetPresentationViews.push_back({
                                partition.stableIdentity,
                                Utf8ToWide(partition.displayLabel.c_str())});
                    }
                    else mappingDiagnostic = partitions.diagnostic;
                }
                else
                {
                    const auto presentation = DataModel::ResolveChartPresentation(
                        *dataset, values.datasetChartMapping);
                    if (presentation.IsReady())
                        for (const auto& series : presentation.series)
                            values.datasetPresentationViews.push_back({
                                series.stableSeriesIdentity,
                                Utf8ToWide(series.displayName.c_str())});
                    else mappingDiagnostic = presentation.diagnostic;
                }
                values.datasetMappingStatus = mappingDiagnostic.empty()
                    ? L"Dataset mapping is valid"
                    : Utf8ToWide(mappingDiagnostic.c_str());
            }
        }
        values.borderColor = firstVisual
            ? firstVisual->style.borderColor : state.colorRule.unifiedColor;
        values.borderWidth = state.borderWidth;
        values.opacity = state.opacityRule.unifiedOpacity;
        values.lineStyle = state.lineStyle;
        values.markerShape = state.markerShape;
        values.markerSize = state.markerSize;
        values.axisColor = state.axisColor;
        values.axisWidth = state.axisWidth;
        values.axisOpacity = state.axisOpacity;
        values.showXAxis = state.showXAxis;
        values.showYAxis = state.showYAxis;
        values.showXAxisTicks = state.showXAxisTicks;
        values.showYAxisTicks = state.showYAxisTicks;
        values.showXAxisLabels = state.showXAxisLabels;
        values.showYAxisLabels = state.showYAxisLabels;
        values.axisTickLength = state.axisTickLength;
        values.axisLabelSize = state.axisLabelSize;
        values.axisLabelColorMode = state.axisLabelColorMode;
        values.axisLabelColor = state.axisLabelColor;
        values.xAxisTitleEnabled = state.xAxisTitleEnabled;
        values.xAxisTitleText = state.xAxisTitleText;
        values.yAxisTitleEnabled = state.yAxisTitleEnabled;
        values.yAxisTitleText = state.yAxisTitleText;
        values.axisTitleSize = state.axisTitleSize;
        values.axisTitleColorMode = state.axisTitleColorMode;
        values.axisTitleColor = state.axisTitleColor;
        values.xAxisPosition = state.xAxisPosition;
        values.yAxisPosition = state.yAxisPosition;
        values.xAxisCustomValue = state.xAxisCustomValue;
        values.yAxisCustomValue = state.yAxisCustomValue;
        values.axisTitlePosition = state.axisTitlePosition;
        values.backgroundImageEnabled = state.backgroundImageEnabled;
        values.backgroundImagePath = state.backgroundImagePath;
        values.backgroundImageFitMode = static_cast<int>(state.backgroundImageFitMode);
        values.backgroundImageOpacity = state.backgroundImageOpacity;
        values.backgroundImageScale = state.backgroundImageScale;
        values.barColorMode = static_cast<int>(state.barColorMode);
        values.positiveBarColor = state.positiveBarColor;
        values.negativeBarColor = state.negativeBarColor;
        values.polarSliceBorderEnabled = state.sliceBorder;
        values.boxFillColor = state.boxFillColor;
        values.boxFillOpacity = state.boxFillOpacity;
        values.boxBorderColor = state.boxBorderColor;
        values.boxBorderWidth = state.boxBorderWidth;
        values.boxMedianColor = state.boxMedianColor;
        values.boxMedianWidth = state.boxMedianWidth;
        values.boxWhiskerColor = state.boxWhiskerColor;
        values.boxWhiskerWidth = state.boxWhiskerWidth;
        values.boxWhiskerCapSize = state.boxWhiskerCapSize;
        values.heatmapLowColor = state.heatmapLowColor;
        values.heatmapHighColor = state.heatmapHighColor;
        values.heatmapValueLabelsEnabled = state.heatmapValueLabelsEnabled;
        values.heatmapValueLabelColor = state.heatmapValueLabelColor;
        values.heatmapValueLabelSize = state.heatmapValueLabelSize;
        values.heatmapCategoryLabelsEnabled = state.heatmapCategoryLabelsEnabled;
        values.heatmapLegendEnabled = state.heatmapLegendEnabled;
        values.distributionCurveColor = state.distributionCurveColor;
        values.distributionCurveWidth = state.distributionCurveWidth;
        values.kdeCurveColor = state.kdeCurveColor;
        values.kdeCurveWidth = state.kdeCurveWidth;
        values.kdeRegionOpacity = state.kdeRegionOpacity;
        values.meanLineEnabled = state.meanLineEnabled;
        values.aboveBelowMeanEnabled = state.aboveBelowMeanEnabled;
        values.meanDifferenceAreaFillEnabled =
            state.meanDifferenceAreaFillEnabled;
        values.meanAreaOpacity = state.meanAreaOpacity;
        values.sdBandEnabled = state.sdBandEnabled;
        values.sdMultiplier = state.sdMultiplier;
        values.regressionEnabled = state.regressionEnabled;
        values.residualLinesEnabled = state.residualLinesEnabled;
        values.outlierDetectionMode = state.outlierDetectionMode;
        values.outlierIqrThreshold = state.outlierIqrThreshold;
        values.outlierZThreshold = state.outlierZThreshold;
        values.outlierSize = state.outlierSize;
        values.curveEnabled = state.curveEnabled;
        values.curveModel = state.curveModel;
        values.curveFitMode = state.curveFitMode;
        values.polynomialDegree = state.polynomialDegree;
        values.movingAverageWindow = state.movingAverageWindow;
        std::copy(std::begin(state.manualCurveCoefficients),
            std::end(state.manualCurveCoefficients),
            std::begin(values.manualCurveCoefficients));
        values.curveColor = state.curveColor;
        values.curveWidth = state.curveWidth;
        values.curveOpacity = state.curveOpacity;
        values.animationEnabled = state.animationEnabled;
        values.animationMode = state.animationMode;
        values.animationEasing = state.animationEasing;
        values.animationRevealMode = state.animationRevealMode;
        values.animationGrowMode = state.animationGrowMode;
        values.animationStartValue = state.animationStartValue;
        values.animationEndValue = state.animationEndValue;
        values.previewProgress = g_manualPreviewPosition;
        values.previewTemporalContext = Workflow::TemporalEvaluationContext{
            GetCurrentPreviewTime(state)};
        values.animationTemporalSource = state.animationTemporalSource;
        values.animationPreviewDuration = state.animationPreviewDuration;
        values.animationHostStart = state.animationHostStart;
        values.animationHostEnd = state.animationHostEnd;
        values.observedHostProgress = g_hostPreviewProgress;
        values.hostProgressAvailable = g_hasHostPreviewProgress;
        values.animationCurve = state.animationCurve;
        values.functionDocument = MakeFunctionEditorDocument(state);
        values.functionExpression = values.functionDocument.expression;
        values.functionXMin = state.functionXMin;
        values.functionXMax = state.functionXMax;
        values.functionViewportMode = static_cast<int>(state.functionViewportMode);
        values.functionViewportYMin = state.functionViewportYMin;
        values.functionViewportYMax = state.functionViewportYMax;
        values.functionColor = state.functionColor;
        values.functionWidth = state.functionWidth;
        values.functionOpacity = state.functionOpacity;
        values.functionShowAsymptotes = state.showAsymptotes;
        if (mixedTargets)
        {
            std::vector<const Workflow::VisualNodeState*> visuals;
            visuals.reserve(projectionTargets->size());
            for (const auto& target : *projectionTargets)
                visuals.push_back(g_workflowBinding.Store()->FindVisual(target));
            if (context.editorTarget == Workflow::EditorTarget::Style)
            {
                const auto draft = Workflow::BuildStyleModifierDraft(visuals);
                if (!draft) return false;
                values.colorMode = draft->colorMode.value;
                values.palette = draft->palette.value;
                values.primaryColor = draft->primaryColor.value;
                values.borderColor = draft->borderColor.value;
                values.borderWidth = draft->borderWidth.value;
                values.opacity = draft->opacity.value;
                if (draft->primaryColor.mixed) values.styleMixedMask |= WorkflowPropertyBit(WorkflowStyleProperty::PrimaryColor);
                if (draft->colorMode.mixed) values.styleMixedMask |= WorkflowPropertyBit(WorkflowStyleProperty::ColorMode);
                if (draft->palette.mixed) values.styleMixedMask |= WorkflowPropertyBit(WorkflowStyleProperty::Palette);
                if (draft->borderColor.mixed) values.styleMixedMask |= WorkflowPropertyBit(WorkflowStyleProperty::BorderColor);
                if (draft->borderWidth.mixed) values.styleMixedMask |= WorkflowPropertyBit(WorkflowStyleProperty::BorderWidth);
                if (draft->opacity.mixed) values.styleMixedMask |= WorkflowPropertyBit(WorkflowStyleProperty::Opacity);
            }
            else
            {
                const auto draft = Workflow::BuildAnimationModifierDraft(visuals);
                if (!draft) return false;
                values.animationEnabled = draft->enabled.value ? 1 : 0;
                values.animationMode = draft->mode.value;
                values.animationEasing = draft->easing.value;
                values.animationRevealMode = draft->revealMode.value;
                values.animationGrowMode = draft->growMode.value;
                values.animationStartValue = draft->startValue.value;
                values.animationEndValue = draft->endValue.value;
                values.animationCurve = draft->curve.value;
                if (draft->enabled.mixed) values.animationMixedMask |= WorkflowPropertyBit(WorkflowAnimationProperty::Enabled);
                if (draft->mode.mixed) values.animationMixedMask |= WorkflowPropertyBit(WorkflowAnimationProperty::Mode);
                if (draft->easing.mixed) values.animationMixedMask |= WorkflowPropertyBit(WorkflowAnimationProperty::Easing);
                if (draft->revealMode.mixed) values.animationMixedMask |= WorkflowPropertyBit(WorkflowAnimationProperty::RevealMode);
                if (draft->growMode.mixed) values.animationMixedMask |= WorkflowPropertyBit(WorkflowAnimationProperty::GrowMode);
                if (draft->startValue.mixed) values.animationMixedMask |= WorkflowPropertyBit(WorkflowAnimationProperty::StartValue);
                if (draft->endValue.mixed) values.animationMixedMask |= WorkflowPropertyBit(WorkflowAnimationProperty::EndValue);
                if (draft->curve.mixed) values.animationMixedMask |= WorkflowPropertyBit(WorkflowAnimationProperty::Curve);
            }
        }
        // The projection is the active editor view, but the value authority is
        // still the canonical workflow snapshot. Keeping the shared preview
        // projection current is state-to-view synchronization, not HWND copying.
        g_editingState = state;
        g_committedState = state;
        g_hasCommittedObjectState = true;
        g_editorDirty = false;
        UpdatePreview(window);
        status = L"Ready";
        return true;
    }

    if (targetSelector && event == WorkflowProjectionPageEvent::Apply)
        return ApplyMultiTargetProjection(context, values, status);

    if (targetSelector && event ==
        WorkflowProjectionPageEvent::PreviewStateChanged)
    {
        if (context.editorTarget == Workflow::EditorTarget::Animation)
        {
            g_previewPlaybackTime = values.previewTemporalContext.normalizedProgress;
            g_previewTimeSource = PreviewTimeSource::LocalPlayback;
            g_previewPlaying = false;
            g_manualPreviewPosition = values.previewProgress;
        }
        UpdatePreview(window);
        return true;
    }

    if (event == WorkflowProjectionPageEvent::PreviewStateChanged)
    {
        // The Workflow preview edits the same draft authority as the classic
        // editor, but does not invoke CommitWorkflowEditorState or Host writes.
        // Preserve curve edits made by the shared CurveEditor child surface.
        state = g_editingState;
        if (context.editorTarget == Workflow::EditorTarget::Chart)
        {
            state.chartType = values.chartType;
            state.width = values.width;
            state.height = values.height;
            state.barBaselineMode = static_cast<BarPresentation::BaselineMode>(
                values.barBaselineMode);
            state.customBarBaseline = values.customBarBaseline;
            state.spacing = values.barSpacing;
            state.polarStyle = values.polarStyle;
            state.direction = values.polarDirection;
            state.startAngle = values.polarStartAngle;
            state.innerRadius = values.polarInnerRadius;
            state.boxOrientation = values.boxOrientation;
            state.boxWhiskerMode = values.boxWhiskerMode;
            state.boxWidth = values.boxWidth;
            state.heatmapRows = values.heatmapRows;
            state.heatmapColumns = values.heatmapColumns;
            state.heatmapCellSpacing = values.heatmapCellSpacing;
            state.heatmapDefaultValue = values.heatmapDefaultValue;
            state.distributionFitMode = values.distributionFitMode;
            state.kdeBandwidthMode = values.kdeBandwidthMode;
            state.distributionExtent = values.distributionExtent;
            state.kdeManualBandwidth = values.kdeManualBandwidth;
            if (values.datasetConnected && context.activeNodeId)
            {
                const auto* dataset = ResolveConnectedChartDataset(
                    *context.activeNodeId);
                if (!dataset || !ProjectWorkflowDataset(state, *dataset,
                        values.datasetChartMapping, &status))
                    return false;
            }
            g_editingState = state;
#if defined(_DEBUG)
            if (state.chartType == static_cast<int>(ChartType::Bar))
            {
                std::wostringstream fields;
                fields << L"node=" << DiagnosticNodeId(*context.activeNodeId)
                    << L" mode=" << static_cast<int>(state.barBaselineMode)
                    << L" value=" << state.customBarBaseline
                    << L" editingMode="
                    << static_cast<int>(g_editingState.barBaselineMode)
                    << L" editingValue=" << g_editingState.customBarBaseline;
                LogPR61HotfixDiagnostic(L"BASELINE_PREVIEW_CANDIDATE",
                    fields.str());
            }
#endif
            UpdatePreview(window);
            return true;
        }
        if (context.editorTarget == Workflow::EditorTarget::Style)
        {
            state.colorRule.mode = values.colorMode;
            state.colorRule.palette = values.palette;
            state.colorRule.unifiedColor = values.primaryColor;
            state.borderWidth = values.borderWidth;
            state.opacityRule.unifiedOpacity = static_cast<int>(
                std::lround(values.opacity));
            state.lineStyle = values.lineStyle;
            state.markerShape = values.markerShape;
            state.markerSize = values.markerSize;
            state.axisColor = values.axisColor;
            state.axisWidth = values.axisWidth;
            state.axisOpacity = values.axisOpacity;
            state.showXAxis = values.showXAxis;
            state.showYAxis = values.showYAxis;
            state.showXAxisTicks = values.showXAxisTicks;
            state.showYAxisTicks = values.showYAxisTicks;
            state.showXAxisLabels = values.showXAxisLabels;
            state.showYAxisLabels = values.showYAxisLabels;
            state.axisTickLength = values.axisTickLength;
            state.axisLabelSize = values.axisLabelSize;
            state.axisLabelColorMode = values.axisLabelColorMode;
            state.axisLabelColor = values.axisLabelColor;
            state.xAxisTitleEnabled = values.xAxisTitleEnabled;
            state.xAxisTitleText = values.xAxisTitleText;
            state.yAxisTitleEnabled = values.yAxisTitleEnabled;
            state.yAxisTitleText = values.yAxisTitleText;
            state.axisTitleSize = values.axisTitleSize;
            state.axisTitleColorMode = values.axisTitleColorMode;
            state.axisTitleColor = values.axisTitleColor;
            state.xAxisPosition = values.xAxisPosition;
            state.yAxisPosition = values.yAxisPosition;
            state.xAxisCustomValue = values.xAxisCustomValue;
            state.yAxisCustomValue = values.yAxisCustomValue;
            state.axisTitlePosition = values.axisTitlePosition;
            state.backgroundImageEnabled = values.backgroundImageEnabled;
            state.backgroundImagePath = values.backgroundImagePath;
            state.backgroundImageFitMode = static_cast<BackgroundImageFitMode>(values.backgroundImageFitMode);
            state.backgroundImageOpacity = values.backgroundImageOpacity;
            state.backgroundImageScale = values.backgroundImageScale;
            state.barColorMode = static_cast<BarPresentation::BarColorMode>(values.barColorMode);
            state.positiveBarColor = values.positiveBarColor;
            state.negativeBarColor = values.negativeBarColor;
            state.sliceBorder = values.polarSliceBorderEnabled;
            state.boxFillColor = values.boxFillColor;
            state.boxFillOpacity = values.boxFillOpacity;
            state.boxBorderColor = values.boxBorderColor;
            state.boxBorderWidth = values.boxBorderWidth;
            state.boxMedianColor = values.boxMedianColor;
            state.boxMedianWidth = values.boxMedianWidth;
            state.boxWhiskerColor = values.boxWhiskerColor;
            state.boxWhiskerWidth = values.boxWhiskerWidth;
            state.boxWhiskerCapSize = values.boxWhiskerCapSize;
            state.heatmapLowColor = values.heatmapLowColor;
            state.heatmapHighColor = values.heatmapHighColor;
            state.heatmapValueLabelsEnabled = values.heatmapValueLabelsEnabled;
            state.heatmapValueLabelColor = values.heatmapValueLabelColor;
            state.heatmapValueLabelSize = values.heatmapValueLabelSize;
            state.heatmapCategoryLabelsEnabled = values.heatmapCategoryLabelsEnabled;
            state.heatmapLegendEnabled = values.heatmapLegendEnabled;
            state.distributionCurveColor = values.distributionCurveColor;
            state.distributionCurveWidth = values.distributionCurveWidth;
            state.kdeCurveColor = values.kdeCurveColor;
            state.kdeCurveWidth = values.kdeCurveWidth;
            state.kdeRegionOpacity = values.kdeRegionOpacity;
            g_editingState = state;
            UpdatePreview(window);
            return true;
        }
        if (context.editorTarget == Workflow::EditorTarget::Animation)
        {
            state.animationEnabled = values.animationEnabled;
            state.animationMode = values.animationMode;
            state.animationEasing = values.animationEasing;
            state.animationRevealMode = values.animationRevealMode;
            state.animationGrowMode = values.animationGrowMode;
            state.animationStartValue = static_cast<float>(values.animationStartValue);
            state.animationEndValue = static_cast<float>(values.animationEndValue);
            state.animationTemporalSource = values.animationTemporalSource;
            state.animationPreviewDuration = values.animationPreviewDuration;
            state.animationHostStart = values.animationHostStart;
            state.animationHostEnd = values.animationHostEnd;
            g_manualPreviewPosition = Workflow::ClampProjectionPreviewPosition(
                values.previewProgress);
            g_previewPlaybackTime = values.previewTemporalContext.normalizedProgress;
            g_previewTimeSource = PreviewTimeSource::LocalPlayback;
            g_previewPlaying = false;
            g_editorDirty = true;
            g_editingState = state;
            UpdatePreview(window);
            return true;
        }
        if (context.editorTarget == Workflow::EditorTarget::Function)
        {
            state.functionEnabled = 1;
            state.functionInputMode = values.functionDocument.inputMode;
            state.functionExpression = values.functionDocument.expression;
            state.piecewiseFunction = values.functionDocument.piecewise;
            state.relationSystem = values.functionDocument.relationSystem;
            state.functionOutputRange = values.functionDocument.outputRange;
            state.functionXMin = values.functionXMin;
            state.functionXMax = values.functionXMax;
            state.functionViewportMode = static_cast<FunctionViewportMode>(
                values.functionViewportMode);
            state.functionViewportYMin = values.functionViewportYMin;
            state.functionViewportYMax = values.functionViewportYMax;
            state.functionColor = values.functionColor;
            state.functionWidth = values.functionWidth;
            state.functionOpacity = values.functionOpacity;
            state.showAsymptotes = values.functionShowAsymptotes;
            std::wstring validation;
            if (!ValidateEditorState(state, validation))
            {
                status = validation;
                return false;
            }
            g_editorDirty = true;
            g_editingState = state;
            UpdatePreview(window);
            return true;
        }
        if (context.editorTarget == Workflow::EditorTarget::Analysis)
        {
            state.meanLineEnabled = values.meanLineEnabled;
            state.aboveBelowMeanEnabled = values.aboveBelowMeanEnabled;
            state.meanDifferenceAreaFillEnabled =
                values.meanDifferenceAreaFillEnabled;
            state.meanAreaOpacity = values.meanAreaOpacity;
            state.sdBandEnabled = values.sdBandEnabled;
            state.sdMultiplier = values.sdMultiplier;
            state.regressionEnabled = values.regressionEnabled;
            state.residualLinesEnabled = values.residualLinesEnabled;
            state.outlierDetectionMode = values.outlierDetectionMode;
            state.outlierIqrThreshold = values.outlierIqrThreshold;
            state.outlierZThreshold = values.outlierZThreshold;
            state.outlierSize = values.outlierSize;
            state.curveEnabled = values.curveEnabled;
            state.curveModel = values.curveModel;
            state.curveFitMode = values.curveFitMode;
            state.polynomialDegree = values.polynomialDegree;
            state.movingAverageWindow = values.movingAverageWindow;
            std::copy(std::begin(values.manualCurveCoefficients),
                std::end(values.manualCurveCoefficients),
                std::begin(state.manualCurveCoefficients));
            state.curveColor = values.curveColor;
            state.curveWidth = values.curveWidth;
            state.curveOpacity = values.curveOpacity;
            g_editorDirty = true;
            g_editingState = state;
            UpdatePreview(window);
            return true;
        }
        return false;
    }

    switch (context.editorTarget)
    {
    case Workflow::EditorTarget::Data:
        if (values.dataValues.empty() || values.dataValues.size() > XData::kCapacity)
        {
            status = L"Data requires 1-100 values";
            return false;
        }
        {
            const auto previous = state.data;
            state.data.clear();
            state.data.reserve(values.dataValues.size());
            for (std::size_t index = 0; index < values.dataValues.size(); ++index)
            {
                const std::uint32_t color = index < previous.size()
                    ? previous[index].color : ColorRules::PaletteColor(0, index);
                const int opacity = index < previous.size()
                    ? previous[index].opacity : 100;
                state.data.push_back({static_cast<float>(values.dataValues[index]),
                    color, opacity});
            }
            if (state.xData.mode == XData::Mode::Explicit &&
                previous.size() != state.data.size())
                state.xData = XData::State{};
            state.xData.mode = values.xMode == 1
                ? XData::Mode::Explicit : XData::Mode::Ordinal;
            if (state.xData.mode == XData::Mode::Explicit)
                for (std::size_t index = 0; index < values.explicitXValues.size(); ++index)
                    state.xData.values[index] = values.explicitXValues[index];
            state.valueMode = DataTransform::ValueModeFromHostValue(values.valueMode);
        }
        break;
    case Workflow::EditorTarget::Chart:
        state.chartType = values.chartType;
        state.width = values.width;
        state.height = values.height;
        state.barBaselineMode = static_cast<BarPresentation::BaselineMode>(
            values.barBaselineMode);
        state.customBarBaseline = values.customBarBaseline;
        state.spacing = values.barSpacing;
        state.polarStyle = values.polarStyle;
        state.direction = values.polarDirection;
        state.startAngle = values.polarStartAngle;
        state.innerRadius = values.polarInnerRadius;
        state.boxOrientation = values.boxOrientation;
        state.boxWhiskerMode = values.boxWhiskerMode;
        state.boxWidth = values.boxWidth;
        state.heatmapRows = values.heatmapRows;
        state.heatmapColumns = values.heatmapColumns;
        state.heatmapCellSpacing = values.heatmapCellSpacing;
        state.heatmapDefaultValue = values.heatmapDefaultValue;
        state.distributionFitMode = values.distributionFitMode;
        state.kdeBandwidthMode = values.kdeBandwidthMode;
        state.distributionExtent = values.distributionExtent;
        state.kdeManualBandwidth = values.kdeManualBandwidth;
        if (values.datasetConnected && context.activeNodeId)
        {
            const auto* dataset = ResolveConnectedChartDataset(
                *context.activeNodeId);
            if (!dataset || !ProjectWorkflowDataset(state, *dataset,
                    values.datasetChartMapping, &status))
                return false;
        }
        break;
    case Workflow::EditorTarget::Style:
        state.colorRule.mode = values.colorMode;
        state.colorRule.palette = values.palette;
        state.colorRule.unifiedColor = values.primaryColor;
        state.borderWidth = values.borderWidth;
        state.opacityRule.unifiedOpacity = static_cast<int>(std::lround(values.opacity));
        state.lineStyle = values.lineStyle;
        state.markerShape = values.markerShape;
        state.markerSize = values.markerSize;
        state.axisColor = values.axisColor;
        state.axisWidth = values.axisWidth;
        state.axisOpacity = values.axisOpacity;
        state.showXAxis = values.showXAxis;
        state.showYAxis = values.showYAxis;
        state.showXAxisTicks = values.showXAxisTicks;
        state.showYAxisTicks = values.showYAxisTicks;
        state.showXAxisLabels = values.showXAxisLabels;
        state.showYAxisLabels = values.showYAxisLabels;
        state.axisTickLength = values.axisTickLength;
        state.axisLabelSize = values.axisLabelSize;
        state.axisLabelColorMode = values.axisLabelColorMode;
        state.axisLabelColor = values.axisLabelColor;
        state.xAxisTitleEnabled = values.xAxisTitleEnabled;
        state.xAxisTitleText = values.xAxisTitleText;
        state.yAxisTitleEnabled = values.yAxisTitleEnabled;
        state.yAxisTitleText = values.yAxisTitleText;
        state.axisTitleSize = values.axisTitleSize;
        state.axisTitleColorMode = values.axisTitleColorMode;
        state.axisTitleColor = values.axisTitleColor;
        state.xAxisPosition = values.xAxisPosition;
        state.yAxisPosition = values.yAxisPosition;
        state.xAxisCustomValue = values.xAxisCustomValue;
        state.yAxisCustomValue = values.yAxisCustomValue;
        state.axisTitlePosition = values.axisTitlePosition;
        state.backgroundImageEnabled = values.backgroundImageEnabled;
        state.backgroundImagePath = values.backgroundImagePath;
        state.backgroundImageFitMode = static_cast<BackgroundImageFitMode>(values.backgroundImageFitMode);
        state.backgroundImageOpacity = values.backgroundImageOpacity;
        state.backgroundImageScale = values.backgroundImageScale;
        state.barColorMode = static_cast<BarPresentation::BarColorMode>(values.barColorMode);
        state.positiveBarColor = values.positiveBarColor;
        state.negativeBarColor = values.negativeBarColor;
        state.sliceBorder = values.polarSliceBorderEnabled;
        state.boxFillColor = values.boxFillColor;
        state.boxFillOpacity = values.boxFillOpacity;
        state.boxBorderColor = values.boxBorderColor;
        state.boxBorderWidth = values.boxBorderWidth;
        state.boxMedianColor = values.boxMedianColor;
        state.boxMedianWidth = values.boxMedianWidth;
        state.boxWhiskerColor = values.boxWhiskerColor;
        state.boxWhiskerWidth = values.boxWhiskerWidth;
        state.boxWhiskerCapSize = values.boxWhiskerCapSize;
        state.heatmapLowColor = values.heatmapLowColor;
        state.heatmapHighColor = values.heatmapHighColor;
        state.heatmapValueLabelsEnabled = values.heatmapValueLabelsEnabled;
        state.heatmapValueLabelColor = values.heatmapValueLabelColor;
        state.heatmapValueLabelSize = values.heatmapValueLabelSize;
        state.heatmapCategoryLabelsEnabled = values.heatmapCategoryLabelsEnabled;
        state.heatmapLegendEnabled = values.heatmapLegendEnabled;
        state.distributionCurveColor = values.distributionCurveColor;
        state.distributionCurveWidth = values.distributionCurveWidth;
        state.kdeCurveColor = values.kdeCurveColor;
        state.kdeCurveWidth = values.kdeCurveWidth;
        state.kdeRegionOpacity = values.kdeRegionOpacity;
        break;
    case Workflow::EditorTarget::Animation:
        state.animationEnabled = values.animationEnabled;
        state.animationMode = values.animationMode;
        state.animationEasing = values.animationEasing;
        state.animationRevealMode = values.animationRevealMode;
        state.animationGrowMode = values.animationGrowMode;
        state.animationStartValue = static_cast<float>(values.animationStartValue);
        state.animationEndValue = static_cast<float>(values.animationEndValue);
        state.animationTemporalSource = values.animationTemporalSource;
        state.animationPreviewDuration = values.animationPreviewDuration;
        state.animationHostStart = values.animationHostStart;
        state.animationHostEnd = values.animationHostEnd;
        // The shared CurveEditor surface edits the existing editor Draft.
        // Carry that authoritative draft curve into the explicit Apply only.
        state.animationCurve = g_editingState.animationCurve;
        // This is the established editor-local preview clock. It is deliberately
        // not captured by VisualNodeState and never writes Host Progress.
        g_manualPreviewPosition = values.previewProgress;
        g_previewPlaybackTime = values.previewTemporalContext.normalizedProgress;
        g_previewTimeSource = PreviewTimeSource::LocalPlayback;
        g_previewPlaying = false;
        break;
    case Workflow::EditorTarget::Function:
        state.functionEnabled = 1;
        state.functionInputMode = values.functionDocument.inputMode;
        state.functionExpression = values.functionDocument.expression;
        state.piecewiseFunction = values.functionDocument.piecewise;
        state.relationSystem = values.functionDocument.relationSystem;
        state.functionOutputRange = values.functionDocument.outputRange;
        state.functionXMin = values.functionXMin;
        state.functionXMax = values.functionXMax;
        state.functionViewportMode = static_cast<FunctionViewportMode>(
            values.functionViewportMode);
        state.functionViewportYMin = values.functionViewportYMin;
        state.functionViewportYMax = values.functionViewportYMax;
        state.functionColor = values.functionColor;
        state.functionWidth = values.functionWidth;
        state.functionOpacity = values.functionOpacity;
        state.showAsymptotes = values.functionShowAsymptotes;
        break;
    case Workflow::EditorTarget::Analysis:
        state.meanLineEnabled = values.meanLineEnabled;
        state.aboveBelowMeanEnabled = values.aboveBelowMeanEnabled;
        state.meanDifferenceAreaFillEnabled =
            values.meanDifferenceAreaFillEnabled;
        state.meanAreaOpacity = values.meanAreaOpacity;
        state.sdBandEnabled = values.sdBandEnabled;
        state.sdMultiplier = values.sdMultiplier;
        state.regressionEnabled = values.regressionEnabled;
        state.residualLinesEnabled = values.residualLinesEnabled;
        state.outlierDetectionMode = values.outlierDetectionMode;
        state.outlierIqrThreshold = values.outlierIqrThreshold;
        state.outlierZThreshold = values.outlierZThreshold;
        state.outlierSize = values.outlierSize;
        state.curveEnabled = values.curveEnabled;
        state.curveModel = values.curveModel;
        state.curveFitMode = values.curveFitMode;
        state.polynomialDegree = values.polynomialDegree;
        state.movingAverageWindow = values.movingAverageWindow;
        std::copy(std::begin(values.manualCurveCoefficients),
            std::end(values.manualCurveCoefficients),
            std::begin(state.manualCurveCoefficients));
        state.curveColor = values.curveColor;
        state.curveWidth = values.curveWidth;
        state.curveOpacity = values.curveOpacity;
        break;
    default:
        status = L"Unsupported Workflow projection page";
        return false;
    }
    if (!ValidateEditorState(state, status) || !CommitWorkflowEditorState(state))
    {
        if (status.empty()) status = L"Failed to update Workflow instance";
        return false;
    }
    if (context.editorTarget == Workflow::EditorTarget::Chart &&
        values.datasetConnected && context.activeNodeId &&
        g_workflowBinding.Store()->SetDatasetChartMapping(
            *context.activeNodeId, values.datasetChartMapping) !=
                Workflow::InstanceStateError::None)
    {
        status = L"Failed to update Dataset chart mapping";
        return false;
    }
    if (context.editorTarget == Workflow::EditorTarget::Style)
    {
        const Workflow::VisualNodeState* visual = g_workflowBinding.ActiveVisual();
        if (!visual)
        {
            status = L"Resolved visual owner disappeared";
            return false;
        }
        Workflow::StyleInstanceState canonicalStyle = visual->style;
        canonicalStyle.borderColor = values.borderColor;
        if (g_workflowBinding.Store()->SetStyleState(
            visual->nodeId, canonicalStyle) != Workflow::InstanceStateError::None)
        {
            status = L"Failed to update Workflow style";
            return false;
        }
    }
    g_editingState = state;
    g_committedState = state;
    g_hasCommittedObjectState = true;
    g_editorDirty = false;
    UpdateControlsFromState(window, state, false);
    UpdatePreview(window);
    status = L"Applied to Workflow Draft";
    return true;
}

void NavigateFromWorkflow(WorkflowWindowEvent event,
    const Workflow::WorkflowEditorContext& workflowContext,
    Workflow::WorkflowInstanceStore& store, Workflow::WorkflowRuntime& runtime,
    const Workflow::NodeId* affectedNode,
    const char* nodeName, void* context)
{
    const HWND window = reinterpret_cast<HWND>(context);
    if (!window || !IsWindow(window)) return;
    g_workflowRuntime = &runtime;
    if (event != WorkflowWindowEvent::Navigate)
    {
        if (g_workflowBinding.Store() != &store)
            g_workflowEditorAdapter.Activate(g_workflowBinding.Context(),
                store, runtime);
        if (event == WorkflowWindowEvent::ApplyFormalOutput)
        {
            std::wstring status;
            Workflow::FormalApplyFailureReason failureReason =
                Workflow::FormalApplyFailureReason::None;
            if (ProjectWorkflowFormalState(status, failureReason))
            {
                runtime.FormalApplication().MarkApplied();
                SetStatusMinimal(window,
                    std::wstring(GetString(UIStringKey::FormalApplied)));
            }
            else
            {
                runtime.FormalApplication().MarkApplyFailed(
                    failureReason, status);
                std::wstring message(GetString(UIStringKey::FormalApplyFailed));
                if (!status.empty()) message += L" " + status;
                SetStatusMinimal(window, message);
            }
            UpdatePreview(window);
            UpdateInspector(window);
            return;
        }
        if (event == WorkflowWindowEvent::ClearFormalOutput ||
            event == WorkflowWindowEvent::OutputDeleted)
        {
            std::wstring status;
            if (ClearWorkflowFormalOutput(status))
            {
                runtime.FormalApplication().MarkCleared();
                SetStatusMinimal(window,
                    std::wstring(GetString(UIStringKey::FormalOutputCleared)));
            }
            else
            {
                runtime.FormalApplication().MarkApplyFailed();
                std::wstring message(GetString(UIStringKey::FormalApplyFailed));
                if (!status.empty()) message += L" " + status;
                SetStatusMinimal(window, message);
            }
            if (event == WorkflowWindowEvent::OutputDeleted)
                g_workflowFormalName.clear();
            UpdatePreview(window);
            UpdateInspector(window);
            return;
        }
        if (event == WorkflowWindowEvent::NodeRenamed && affectedNode)
        {
            if (g_workflowBinding.Context().activeNodeId ==
                std::optional<Workflow::NodeId>{*affectedNode})
                g_workflowActiveName = Utf8ToWide(nodeName);
            if (g_workflowBinding.Context().activeNodeId ==
                    std::optional<Workflow::NodeId>{*affectedNode} &&
                g_workflowBinding.Context().activeNodeKind == Workflow::NodeKind::Matrix)
            {
                HWND host = nullptr;
                RECT bounds{};
                if (TryGetWorkflowHostedEditorBounds(*affectedNode,
                    Workflow::EditorTarget::Matrix, host, bounds))
                    ShowMatrixEditorHosted(host, bounds,
                        g_workflowBinding.Context(), store, runtime,
                        g_workflowActiveName);
                else ShowMatrixEditor(window, g_workflowBinding.Context(), store,
                    runtime, g_workflowActiveName);
            }
            if (g_workflowBinding.FormalVisualId() ==
                std::optional<Workflow::NodeId>{*affectedNode})
                g_workflowFormalName = Utf8ToWide(nodeName);
            if (g_workflowBinding.Context().activeNodeId ==
                    std::optional<Workflow::NodeId>{*affectedNode} &&
                Workflow::IsWorkflowProjectionEditorTarget(
                    g_workflowBinding.Context().editorTarget))
            {
                HWND host = nullptr;
                RECT bounds{};
                if (TryGetWorkflowHostedEditorBounds(*affectedNode,
                    g_workflowBinding.Context().editorTarget, host, bounds))
                    ShowWorkflowProjectionPageHosted(host, bounds,
                        g_workflowBinding.Context(), store, runtime,
                        g_workflowActiveName, HandleWorkflowProjectionPage, window);
            }
            UpdateInspector(window);
            return;
        }
        if (event == WorkflowWindowEvent::NodeDeleted && affectedNode)
        {
            const bool deletedEditor = g_workflowBinding.Context().activeNodeId ==
                std::optional<Workflow::NodeId>{*affectedNode};
            if (deletedEditor)
            {
                g_workflowEditorAdapter.Activate(workflowContext, store, runtime);
                g_workflowActiveName.clear();
                CloseMatrixEditor();
                CloseCompositeEditor();
                CloseWorkflowProjectionPage();
            }
            (void)g_workflowBinding.ReconcileFormalVisual();
            if (const auto formalId = g_workflowBinding.FormalVisualId())
            {
                const auto* formalNode = runtime.Graph().FindNode(*formalId);
                g_workflowFormalName = formalNode
                    ? Utf8ToWide(formalNode->Name().c_str()) : L"";
            }
            else g_workflowFormalName.clear();
            UpdatePreview(window);
            UpdateInspector(window);
            SetStatusMinimal(window, deletedEditor
                ? L"Workflow instance was deleted" : L"Ready");
            return;
        }
        if (event == WorkflowWindowEvent::GraphBindingChanged)
        {
            if (const auto formalId = g_workflowBinding.FormalVisualId())
            {
                const auto* formalNode = runtime.Graph().FindNode(*formalId);
                g_workflowFormalName = formalNode
                    ? Utf8ToWide(formalNode->Name().c_str()) : L"";
            }
            else g_workflowFormalName.clear();
            UpdatePreview(window);
            SynchronizeMatrixEditor();
            SynchronizeCompositeEditor();
            SynchronizeWorkflowProjectionPage();
            return;
        }
        return;
    }
    g_workflowEditorAdapter.Activate(workflowContext, store, runtime);
    g_workflowActiveName = Utf8ToWide(nodeName);
    if (workflowContext.editorTarget == Workflow::EditorTarget::Matrix)
    {
        HWND host = nullptr;
        RECT bounds{};
        if (TryGetWorkflowHostedEditorBounds(*workflowContext.activeNodeId,
            Workflow::EditorTarget::Matrix, host, bounds))
            ShowMatrixEditorHosted(host, bounds, workflowContext, store, runtime,
                g_workflowActiveName);
        else ShowMatrixEditor(window, workflowContext, store, runtime,
            g_workflowActiveName);
        return;
    }
    if (workflowContext.editorTarget == Workflow::EditorTarget::Composite)
    {
        const EditorState& outputGeometry = g_lastWorkflowFormalProjection
            ? *g_lastWorkflowFormalProjection : g_editingState;
        (void)store.SetCompositeCanvasSize(*workflowContext.activeNodeId,
            outputGeometry.width, outputGeometry.height);
        HWND host = nullptr;
        RECT bounds{};
        const bool hosted = TryGetWorkflowHostedEditorBounds(
            *workflowContext.activeNodeId, Workflow::EditorTarget::Composite,
            host, bounds);
        const auto showComposite = [&](CompositeEditorCallback callback,
            CompositePreviewCallback preview)
        {
            if (hosted)
                ShowCompositeEditorHosted(host, bounds, workflowContext,
                    store, runtime, callback, preview, window);
            else ShowCompositeEditor(window, workflowContext, store, runtime,
                callback, preview, window);
        };
        showComposite(
            [](CompositeEditorEvent compositeEvent,
                const Workflow::NodeId& nodeId, void* callbackContext)
            {
                const HWND editor = reinterpret_cast<HWND>(callbackContext);
                if (!editor || !IsWindow(editor)) return;
                if (compositeEvent == CompositeEditorEvent::Changed)
                {
                    if (g_workflowRuntime)
                        (void)g_workflowRuntime->MarkNodeDirty(nodeId);
                    UpdatePreview(editor);
                    // The Composite editor already committed this mutation,
                    // updated its property controls, and invalidated its own
                    // canvas. Re-entering its full Layout/Synchronize path for
                    // every drag sample caused duplicate layout and repaint
                    // work. External graph/state changes still synchronize via
                    // GraphBindingChanged.
                    return;
                }
                auto* activeStore = g_workflowBinding.Store();
                if (!activeStore || !g_workflowRuntime) return;
                const auto* node = g_workflowRuntime->Graph().FindNode(nodeId);
                const auto* visual = activeStore->FindVisual(nodeId);
                if (!node || !visual) return;
                Workflow::WorkflowEditorContext child;
                child.workflowId = g_workflowBinding.Context().workflowId;
                child.activeNodeId = nodeId;
                child.activeNodeKind = Workflow::NodeKind::Visual;
                child.activeResourceId.reset();
                child.editorTarget = Workflow::EditorTarget::Chart;
                child.status = Workflow::EditorContextStatus::Active;
                NavigateFromWorkflow(WorkflowWindowEvent::Navigate, child,
                    *activeStore, *g_workflowRuntime, &nodeId,
                    node->Name().c_str(), callbackContext);
            },
            [](HDC hdc, const RECT& rectangle,
                const Workflow::NodeId& nodeId,
                Workflow::WorkflowInstanceStore&,
                Workflow::WorkflowRuntime&, int logicalWidth, int logicalHeight,
                double backgroundOpacity,
                void*) -> bool
            {
                auto visual = BuildWorkflowResolvedVisualProjection(nodeId);
                if (!visual) return false;
                // EditorState has no source background-fill opacity field;
                // BuildWorkflowVisualProjection initializes the effective
                // Composite fill to 100. RenderPreview consumes the override
                // through its dedicated argument below.
                visual->state.width = (std::max)(logicalWidth, 1);
                visual->state.height = (std::max)(logicalHeight, 1);
                RenderPreview(hdc, rectangle, visual->state,
                    backgroundOpacity, false,
                    visual->analysis ? &*visual->analysis : nullptr, nullptr,
                    L"Composite",
                    visual->transitionFrame ? &*visual->transitionFrame : nullptr,
                    visual->mathematicalGeometry ? &*visual->mathematicalGeometry : nullptr);
                return true;
            });
        return;
    }
    if (Workflow::IsWorkflowProjectionEditorTarget(
        workflowContext.editorTarget))
    {
        HWND host = nullptr;
        RECT bounds{};
        if (!TryGetWorkflowHostedEditorBounds(*workflowContext.activeNodeId,
            workflowContext.editorTarget, host, bounds))
        {
            SetStatusMinimal(window, L"Workflow workspace page is unavailable");
            return;
        }
        ShowWorkflowProjectionPageHosted(host, bounds, workflowContext, store,
            runtime, g_workflowActiveName, HandleWorkflowProjectionPage, window);
        return;
    }
    EditorState instanceState;
    if (!LoadWorkflowEditorState(instanceState))
    {
        SetStatusMinimal(window, L"Workflow instance is unavailable");
        return;
    }
    g_editingState = instanceState;
    g_committedState = instanceState;
    g_hasCommittedObjectState = true;
    g_editorDirty = false;
    if (const auto formalId = g_workflowBinding.FormalVisualId())
    {
        const auto* formalNode = runtime.Graph().FindNode(*formalId);
        g_workflowFormalName = formalNode
            ? Utf8ToWide(formalNode->Name().c_str()) : L"";
    }
    else g_workflowFormalName.clear();
    switch (workflowContext.editorTarget)
    {
    case Workflow::EditorTarget::Data: SetCurrentPage(window, EditorPage::Data); break;
    case Workflow::EditorTarget::Chart: SetCurrentPage(window, EditorPage::Chart); break;
    case Workflow::EditorTarget::Style: SetCurrentPage(window, EditorPage::Style); break;
    case Workflow::EditorTarget::Animation: SetCurrentPage(window, EditorPage::Animation); break;
    default: return;
    }
    UpdateControlsFromState(window, g_editingState, false);
    RefreshInspectorLayout(window);
    UpdatePreview(window);
    SetStatusMinimal(window, L"Ready");
    ShowWindow(window, SW_SHOW);
    SetForegroundWindow(window);
}
void LayoutPanels(HWND window, int width, int height)
{
    if (g_batchInspectorLayout)
        for (HWND child = GetWindow(window, GW_CHILD); child != nullptr; child = GetWindow(child, GW_HWNDNEXT)) SendMessageW(child, WM_SETREDRAW, FALSE, 0);
    const PanelLayout layout = CalculatePanelLayout(width, height);
    const int navigationInnerWidth = (std::max)(static_cast<int>(layout.navigation.right - layout.navigation.left) - 20, 0);
    const int inspectorInnerWidth = (std::max)(static_cast<int>(layout.inspector.right - layout.inspector.left) - 32, 0);
    const int rootInspectorLeft = static_cast<int>(layout.inspector.left) + 16;
    // All page controls are children of a page container, so their geometry is
    // page-local.  Only shared header/actions use root inspector coordinates.
    const int inspectorLeft = 16;
    const int buttonWidth = (std::max)((inspectorInnerWidth - 16) / 3, 0);
    constexpr int sharedHeaderBottom = 120;
    constexpr int sharedBandMargin = 12;
    const int viewportTop = sharedHeaderBottom + sharedBandMargin;
    const int actionTop = (std::max)(viewportTop + sharedBandMargin, height - 40);
    const int viewportBottom = (std::max)(viewportTop, actionTop - sharedBandMargin);
    const int viewportHeight = viewportBottom - viewportTop;

    MoveWindow(GetDlgItem(window, kNavigationTitleId), layout.navigation.left + 10, 14, navigationInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kDataButtonId), layout.navigation.left + 10, 46, navigationInnerWidth, 28, TRUE);
    MoveWindow(GetDlgItem(window, kChartButtonId), layout.navigation.left + 10, 80, navigationInnerWidth, 28, TRUE);
    MoveWindow(GetDlgItem(window, kStyleButtonId), layout.navigation.left + 10, 114, navigationInnerWidth, 28, TRUE);
    MoveWindow(GetDlgItem(window, kAnimationButtonId), layout.navigation.left + 10, 148, navigationInnerWidth, 28, TRUE);
    MoveWindow(GetDlgItem(window, kSettingsButtonId), layout.navigation.left + 10, 182, navigationInnerWidth, 28, TRUE);
    MoveWindow(GetDlgItem(window, kWorkflowButtonId), layout.navigation.left + 10, 216, navigationInnerWidth, 28, TRUE);

    MoveWindow(GetDlgItem(window, kPreviewLabelId), layout.preview.left, layout.preview.top,
        (std::max)(static_cast<int>(layout.preview.right - layout.preview.left), 0), (std::max)(static_cast<int>(layout.preview.bottom - layout.preview.top), 0), TRUE);

    MoveWindow(GetDlgItem(window, kInspectorTitleId), rootInspectorLeft, 14, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kConnectionLabelId), rootInspectorLeft, 42, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kStatusLabelId), rootInspectorLeft, 78, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kStatusValueId), rootInspectorLeft, 100, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kDataRefreshButtonId), inspectorLeft, 424, buttonWidth, 28, TRUE);
    MoveWindow(GetDlgItem(window, kDataApplyButtonId), inspectorLeft + buttonWidth + 8, 424, buttonWidth, 28, TRUE);
    MoveWindow(GetDlgItem(window, kDataAddButtonId), inspectorLeft + buttonWidth * 2 + 16, 424, buttonWidth, 28, TRUE);
    UpdateValueModeUI();
    MoveWindow(GetUIControl(kValueModeLabelId), inspectorLeft, 14, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetUIControl(kValueModeComboId), inspectorLeft, 36, inspectorInnerWidth, 200, TRUE);
    const int valueModeDescriptionTop = 70;
    const int valueModeDescriptionHeight = MeasureWrappedStaticHeight(
        GetUIControl(kValueModeDescriptionId), inspectorInnerWidth);
    MoveWindow(GetUIControl(kValueModeDescriptionId), inspectorLeft,
        valueModeDescriptionTop, inspectorInnerWidth, valueModeDescriptionHeight, TRUE);
    const int xModeLabelTop = valueModeDescriptionTop + valueModeDescriptionHeight + 10;
    MoveWindow(GetUIControl(kDataXModeLabelId), inspectorLeft, xModeLabelTop, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetUIControl(kDataXModeComboId), inspectorLeft, xModeLabelTop + 22, inspectorInnerWidth, 200, TRUE);
    const bool explicitX = g_editingState.xData.mode == XData::Mode::Explicit;
    const int importButtonTop = xModeLabelTop + 60;
    MoveWindow(GetUIControl(kDataImportButtonId), inspectorLeft, importButtonTop, inspectorInnerWidth, 28, TRUE);
    const int dataRowsTop = importButtonTop + 38;
    const int dataRowHeight = explicitX ? 64 : 34;
    for (size_t index = 0; index < g_dataRows.size(); ++index)
    {
        const int top = dataRowsTop + static_cast<int>(index) * dataRowHeight;
        const DataRowControls& row = g_dataRows[index];
        const int colorButtonWidth = 48, opacityWidth = 38, removeButtonWidth = 48;
        const int fixedRowWidth = 22 + 4 + 28 + 4 + colorButtonWidth + 4 + opacityWidth + 4 + removeButtonWidth;
        // At the 280 px inspector minimum all fixed affordances still fit; the
        // remaining width belongs to Value and expands first as the splitter moves.
        const int valueWidth = (std::max)(inspectorInnerWidth - fixedRowWidth, 24);
        const int valueLeft = inspectorLeft + 26;
        const int swatchLeft = valueLeft + valueWidth + 4;
        const int colorButtonLeft = swatchLeft + 32;
        const int opacityLeft = colorButtonLeft + colorButtonWidth + 4;
        const int removeButtonLeft = opacityLeft + opacityWidth + 4;
        if (explicitX)
        {
            MoveWindow(row.xLabel, inspectorLeft, top + 3, 22, 22, TRUE);
            MoveWindow(row.xEdit, valueLeft, top, inspectorInnerWidth - 26, 24, TRUE);
        }
        const int yTop = top + (explicitX ? 30 : 0);
        MoveWindow(row.indexLabel, inspectorLeft, yTop + 3, 22, 22, TRUE);
        MoveWindow(row.valueEdit, valueLeft, yTop, valueWidth, 24, TRUE);
        MoveWindow(row.colorSwatch, swatchLeft, yTop, 28, 24, TRUE);
        MoveWindow(row.colorButton, colorButtonLeft, yTop, colorButtonWidth, 24, TRUE);
        MoveWindow(row.opacityEdit, opacityLeft, yTop, opacityWidth, 24, TRUE);
        MoveWindow(row.removeButton, removeButtonLeft, yTop, removeButtonWidth, 24, TRUE);
    }
    const int dataActionTop = dataRowsTop + static_cast<int>(g_dataRows.size()) * dataRowHeight + 8;
    if (g_currentPage == EditorPage::Data)
    {
        MoveWindow(GetDlgItem(window, kDataRefreshButtonId), inspectorLeft, dataActionTop, buttonWidth, 28, TRUE);
        MoveWindow(GetDlgItem(window, kDataApplyButtonId), inspectorLeft + buttonWidth + 8, dataActionTop, buttonWidth, 28, TRUE);
        MoveWindow(GetDlgItem(window, kDataAddButtonId), inspectorLeft + buttonWidth * 2 + 16, dataActionTop, buttonWidth, 28, TRUE);
    }
    MoveWindow(GetDlgItem(window, kChartTypeLabelId), inspectorLeft, 126, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kChartTypeComboId), inspectorLeft, 148, inspectorInnerWidth, 200, TRUE);
    MoveWindow(GetDlgItem(window, kWidthLabelId), inspectorLeft, 180, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kWidthEditId), inspectorLeft, 202, inspectorInnerWidth, 24, TRUE);
    MoveWindow(GetDlgItem(window, kHeightLabelId), inspectorLeft, 234, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kHeightEditId), inspectorLeft, 256, inspectorInnerWidth, 24, TRUE);
    MoveWindow(GetDlgItem(window, kRefreshButtonId), inspectorLeft, 294, buttonWidth, 28, TRUE);
    MoveWindow(GetDlgItem(window, kApplyButtonId), inspectorLeft + buttonWidth + 8, 294, buttonWidth, 28, TRUE);
    const int cancelTop = g_currentPage == EditorPage::Data ? 424 : 294;
    MoveWindow(GetDlgItem(window, kCancelButtonId), inspectorLeft + (buttonWidth + 8) * 2, cancelTop, buttonWidth, 28, TRUE);
    // Page-local vertical flow.  Chart contextual SafeItems start immediately
    // after Height; actions are laid out after the visible contextual controls.
    int safeControlTop = g_currentPage == EditorPage::Style ? 178 :
        g_currentPage == EditorPage::Chart ? 288 : 374;
    const int selectedType = static_cast<int>(SendMessageW(GetDlgItem(window, kChartTypeComboId), CB_GETCURSEL, 0, 0));
    const int chartMask = ChartMaskFromType(selectedType);
    for (size_t index = 0; index < std::size(kSafeItems); ++index)
    {
        const bool chartOwned = IsChartOwnedSafeItem(index);
        const bool styleOwned = IsStyleOwnedSafeItem(index);
        const bool showOnPage = (g_currentPage == EditorPage::Chart && chartOwned) || (g_currentPage == EditorPage::Style && styleOwned);
        if (!showOnPage || (kSafeItems[index].appliesTo & chartMask) == 0) continue;
        MoveWindow(GetUIControl(SafeLabelId(index)), inspectorLeft, safeControlTop, inspectorInnerWidth, 20, TRUE);
        MoveWindow(GetUIControl(SafeControlId(index)), inspectorLeft, safeControlTop + 20, inspectorInnerWidth, 24, TRUE);
        safeControlTop += 52;
    }
    if (g_currentPage == EditorPage::Chart)
    {
        if (selectedType == 0)
        {
            const std::pair<int, int> rows[] = { { kBarBaselineModeLabelId, kBarBaselineModeComboId }, { kCustomBarBaselineLabelId, kCustomBarBaselineEditId } };
            for (const auto& row : rows)
            {
                if (!IsControlPresentationVisible(GetUIControl(row.first))) continue;
                MoveWindow(GetUIControl(row.first), inspectorLeft, safeControlTop, inspectorInnerWidth, 20, TRUE);
                MoveWindow(GetUIControl(row.second), inspectorLeft, safeControlTop + 20, inspectorInnerWidth, 24, TRUE);
                safeControlTop += 52;
            }
        }
        if (selectedType == 4)
        {
            const std::pair<int, int> rows[] = { { kBoxOrientationLabelId, kBoxOrientationComboId }, { kBoxWhiskerModeLabelId, kBoxWhiskerModeComboId }, { kBoxWidthLabelId, kBoxWidthEditId } };
            for (const auto& row : rows) { MoveWindow(GetUIControl(row.first), inspectorLeft, safeControlTop, inspectorInnerWidth, 20, TRUE); MoveWindow(GetUIControl(row.second), inspectorLeft, safeControlTop + 20, inspectorInnerWidth, 24, TRUE); safeControlTop += 52; }
        }
        if (selectedType == 5)
        {
            const auto layoutPair = [&](int labelId, int controlId, int controlHeight = 24)
            {
                if (!IsControlPresentationVisible(GetUIControl(labelId)) ||
                    !IsControlPresentationVisible(GetUIControl(controlId))) return;
                MoveWindow(GetUIControl(labelId), inspectorLeft, safeControlTop,
                    inspectorInnerWidth, 20, TRUE);
                MoveWindow(GetUIControl(controlId), inspectorLeft, safeControlTop + 20,
                    inspectorInnerWidth, controlHeight, TRUE);
                safeControlTop += 28 + controlHeight;
            };
            layoutPair(kHeatmapRowsLabelId, kHeatmapRowsEditId);
            layoutPair(kHeatmapColumnsLabelId, kHeatmapColumnsEditId);
            if (IsControlPresentationVisible(GetUIControl(kHeatmapExpectedCountId)))
            {
                MoveWindow(GetUIControl(kHeatmapExpectedCountId), inspectorLeft,
                    safeControlTop, inspectorInnerWidth, 32, TRUE);
                safeControlTop += 40;
            }
            layoutPair(kHeatmapLowColorLabelId, kHeatmapLowColorButtonId);
            layoutPair(kHeatmapHighColorLabelId, kHeatmapHighColorButtonId);
            layoutPair(kHeatmapCellSpacingLabelId, kHeatmapCellSpacingEditId);
            layoutPair(kHeatmapDefaultValueLabelId, kHeatmapDefaultValueEditId);
            layoutPair(kHeatmapRevealPatternLabelId, kHeatmapRevealPatternComboId);
            layoutPair(kHeatmapRevealTimingLabelId, kHeatmapRevealTimingComboId);
            for (const int id : { kHeatmapValueLabelsEnabledId,
                kHeatmapCategoryLabelsEnabledId, kHeatmapLegendEnabledId })
            {
                if (!IsControlPresentationVisible(GetUIControl(id))) continue;
                MoveWindow(GetUIControl(id), inspectorLeft, safeControlTop,
                    inspectorInnerWidth, 24, TRUE); safeControlTop += 32;
            }
            layoutPair(kHeatmapValueLabelColorLabelId, kHeatmapValueLabelColorButtonId);
            layoutPair(kHeatmapValueLabelSizeLabelId, kHeatmapValueLabelSizeEditId);
            layoutPair(kHeatmapLabelTimingLabelId, kHeatmapLabelTimingComboId);
            layoutPair(kHeatmapRowLabelsLabelId, kHeatmapRowLabelsEditId, 72);
            layoutPair(kHeatmapColumnLabelsLabelId, kHeatmapColumnLabelsEditId, 72);
        }
        if (IsControlPresentationVisible(GetUIControl(kCurveSectionLabelId)))
        {
            safeControlTop += 8;
            MoveWindow(GetUIControl(kCurveSectionLabelId), inspectorLeft,
                safeControlTop, inspectorInnerWidth, 22, TRUE);
            safeControlTop += 28;
        }
        if (IsControlPresentationVisible(GetUIControl(kCurveEnabledId)))
        {
            MoveWindow(GetUIControl(kCurveEnabledId), inspectorLeft, safeControlTop,
                inspectorInnerWidth, 24, TRUE);
            safeControlTop += 32;
        }
        for (const auto& row : { std::pair<int, int>{ kCurveModelLabelId,
                kCurveModelComboId } })
        {
            if (!IsControlPresentationVisible(GetUIControl(row.first)) ||
                !IsControlPresentationVisible(GetUIControl(row.second))) continue;
            MoveWindow(GetUIControl(row.first), inspectorLeft, safeControlTop,
                inspectorInnerWidth, 20, TRUE);
            MoveWindow(GetUIControl(row.second), inspectorLeft, safeControlTop + 20,
                inspectorInnerWidth, 24, TRUE);
            safeControlTop += 52;
        }
        if (IsControlPresentationVisible(GetUIControl(kCurveBasisLabelId)))
        {
            MoveWindow(GetUIControl(kCurveBasisLabelId), inspectorLeft,
                safeControlTop, inspectorInnerWidth, 20, TRUE);
            safeControlTop += 22;
            const int basisHeight = MeasureWrappedStaticHeight(
                GetUIControl(kCurveBasisDescriptionId), inspectorInnerWidth);
            MoveWindow(GetUIControl(kCurveBasisDescriptionId), inspectorLeft,
                safeControlTop, inspectorInnerWidth, basisHeight, TRUE);
            safeControlTop += basisHeight + 8;
        }
        for (const auto& row : { std::pair<int, int>{ kCurveFitModeLabelId,
                kCurveFitModeComboId },
            { kPolynomialDegreeLabelId, kPolynomialDegreeComboId },
            { kMovingAverageWindowLabelId, kMovingAverageWindowEditId } })
        {
            if (!IsControlPresentationVisible(GetUIControl(row.first)) ||
                !IsControlPresentationVisible(GetUIControl(row.second))) continue;
            MoveWindow(GetUIControl(row.first), inspectorLeft, safeControlTop,
                inspectorInnerWidth, 20, TRUE);
            MoveWindow(GetUIControl(row.second), inspectorLeft, safeControlTop + 20,
                inspectorInnerWidth, 24, TRUE);
            safeControlTop += 52;
        }
        for (int index = 0; index < 6; ++index)
        {
            const HWND label = GetUIControl(kManualCoefficientLabelBaseId + index);
            const HWND edit = GetUIControl(kManualCoefficientEditBaseId + index);
            if (!IsControlPresentationVisible(label) ||
                !IsControlPresentationVisible(edit)) continue;
            MoveWindow(label, inspectorLeft, safeControlTop, inspectorInnerWidth, 20, TRUE);
            MoveWindow(edit, inspectorLeft, safeControlTop + 20, inspectorInnerWidth, 24, TRUE);
            safeControlTop += 52;
        }
        if (IsControlPresentationVisible(GetUIControl(kUseFittedParametersId)))
        {
            MoveWindow(GetUIControl(kUseFittedParametersId), inspectorLeft,
                safeControlTop, inspectorInnerWidth, 28, TRUE);
            safeControlTop += 36;
        }
        if (IsControlPresentationVisible(GetUIControl(kFunctionSectionLabelId)))
        {
            safeControlTop += 8;
            MoveWindow(GetUIControl(kFunctionSectionLabelId), inspectorLeft,
                safeControlTop, inspectorInnerWidth, 22, TRUE);
            safeControlTop += 28;
        }
        if (IsControlPresentationVisible(GetUIControl(kFunctionEnabledId)))
        {
            MoveWindow(GetUIControl(kFunctionEnabledId), inspectorLeft,
                safeControlTop, inspectorInnerWidth, 24, TRUE);
            safeControlTop += 32;
        }
        for (const auto& row : { std::pair<int, int>{kFunctionExpressionLabelId,
                kFunctionExpressionEditId},
            {kFunctionXMinLabelId, kFunctionXMinEditId},
            {kFunctionXMaxLabelId, kFunctionXMaxEditId},
            {kFunctionViewportModeLabelId, kFunctionViewportModeComboId},
            {kFunctionViewportYMinLabelId, kFunctionViewportYMinEditId},
            {kFunctionViewportYMaxLabelId, kFunctionViewportYMaxEditId} })
        {
            if (!IsControlPresentationVisible(GetUIControl(row.first))) continue;
            MoveWindow(GetUIControl(row.first), inspectorLeft, safeControlTop,
                inspectorInnerWidth, 20, TRUE);
            MoveWindow(GetUIControl(row.second), inspectorLeft, safeControlTop + 20,
                inspectorInnerWidth, 24, TRUE);
            safeControlTop += 52;
        }
        if (IsControlPresentationVisible(GetUIControl(kFunctionStatusId)))
        {
            const int statusHeight = MeasureWrappedStaticHeight(
                GetUIControl(kFunctionStatusId), inspectorInnerWidth);
            MoveWindow(GetUIControl(kFunctionStatusId), inspectorLeft,
                safeControlTop, inspectorInnerWidth, statusHeight, TRUE);
            safeControlTop += statusHeight + 8;
        }
        if (IsControlPresentationVisible(GetUIControl(kFunctionEditorButtonId)))
        {
            MoveWindow(GetUIControl(kFunctionEditorButtonId), inspectorLeft,
                safeControlTop, inspectorInnerWidth, 28, TRUE);
            safeControlTop += 36;
        }
        if ((chartMask & kChartCartesian) != 0)
        {
            const struct { int label; int check; int edit; } rows[] = {
                { kXAxisTitleLabelId, kXAxisTitleEnabledId, kXAxisTitleTextId },
                { kYAxisTitleLabelId, kYAxisTitleEnabledId, kYAxisTitleTextId }
            };
            for (const auto& row : rows)
            {
                MoveWindow(GetUIControl(row.label), inspectorLeft, safeControlTop,
                    inspectorInnerWidth, 20, TRUE);
                MoveWindow(GetUIControl(row.check), inspectorLeft, safeControlTop + 20,
                    inspectorInnerWidth, 24, TRUE);
                MoveWindow(GetUIControl(row.edit), inspectorLeft, safeControlTop + 48,
                    inspectorInnerWidth, 24, TRUE);
                safeControlTop += 80;
            }
        }
        MoveWindow(GetDlgItem(window, kRefreshButtonId), inspectorLeft, safeControlTop, buttonWidth, 28, TRUE);
        MoveWindow(GetDlgItem(window, kApplyButtonId), inspectorLeft + buttonWidth + 8, safeControlTop, buttonWidth, 28, TRUE);
        MoveWindow(GetDlgItem(window, kCancelButtonId), inspectorLeft + (buttonWidth + 8) * 2, safeControlTop, buttonWidth, 28, TRUE);
        safeControlTop += 36;
    }
    if (g_currentPage == EditorPage::Style)
    {
        MoveWindow(GetDlgItem(window, kColorModeLabelId), inspectorLeft, 126, inspectorInnerWidth, 20, TRUE);
        MoveWindow(GetDlgItem(window, kColorModeComboId), inspectorLeft, 148, inspectorInnerWidth, 200, TRUE);
        const int mode = static_cast<int>(g_editingState.colorRule.mode);
        const bool unified = mode == 1, gradient = mode == 3 || mode == 4;
        for (const int id : { kUnifiedLabelId, kUnifiedSwatchId, kUnifiedChooseId }) ShowWindow(GetDlgItem(window,id), unified ? SW_SHOW : SW_HIDE);
        for (const int id : { kGradientStartLabelId,kGradientStartSwatchId,kGradientStartChooseId,kGradientEndLabelId,kGradientEndSwatchId,kGradientEndChooseId }) ShowWindow(GetDlgItem(window,id), gradient ? SW_SHOW : SW_HIDE);
        const int ruleTop = safeControlTop;
        MoveWindow(GetDlgItem(window,kUnifiedLabelId),inspectorLeft,ruleTop,inspectorInnerWidth,20,TRUE); MoveWindow(GetDlgItem(window,kUnifiedSwatchId),inspectorLeft,ruleTop+22,inspectorInnerWidth-100,28,TRUE); MoveWindow(GetDlgItem(window,kUnifiedChooseId),inspectorLeft+inspectorInnerWidth-92,ruleTop+22,92,28,TRUE);
        MoveWindow(GetDlgItem(window,kGradientStartLabelId),inspectorLeft,ruleTop,inspectorInnerWidth,20,TRUE); MoveWindow(GetDlgItem(window,kGradientStartSwatchId),inspectorLeft,ruleTop+22,inspectorInnerWidth-100,28,TRUE); MoveWindow(GetDlgItem(window,kGradientStartChooseId),inspectorLeft+inspectorInnerWidth-92,ruleTop+22,92,28,TRUE); MoveWindow(GetDlgItem(window,kGradientEndLabelId),inspectorLeft,ruleTop+54,inspectorInnerWidth,20,TRUE); MoveWindow(GetDlgItem(window,kGradientEndSwatchId),inspectorLeft,ruleTop+76,inspectorInnerWidth-100,28,TRUE); MoveWindow(GetDlgItem(window,kGradientEndChooseId),inspectorLeft+inspectorInnerWidth-92,ruleTop+76,92,28,TRUE);
        safeControlTop += unified ? 60 : gradient ? 114 : 0;
        const auto opacityMode = g_editingState.opacityRule.mode;
        const bool opacityCustom = opacityMode == ColorRules::OpacityMode::Custom;
        const bool opacityPaired = opacityMode == ColorRules::OpacityMode::ByIndex || opacityMode == ColorRules::OpacityMode::ByValue || opacityMode == ColorRules::OpacityMode::CenterEmphasis || opacityMode == ColorRules::OpacityMode::EdgeEmphasis;
        MoveWindow(GetDlgItem(window, kOpacityModeLabelId), inspectorLeft, safeControlTop, inspectorInnerWidth, 20, TRUE);
        MoveWindow(GetDlgItem(window, kOpacityModeComboId), inspectorLeft, safeControlTop + 22, inspectorInnerWidth, 200, TRUE);
        MoveWindow(GetDlgItem(window, kOpacityValueLabelId), inspectorLeft, safeControlTop + 54, inspectorInnerWidth, 20, TRUE);
        const int opacityEditWidth = opacityPaired ? (std::max)((inspectorInnerWidth - 8) / 2, 1) : inspectorInnerWidth;
        MoveWindow(GetDlgItem(window, kOpacityValueEdit1), inspectorLeft, safeControlTop + 76, opacityEditWidth, 24, TRUE);
        MoveWindow(GetDlgItem(window, kOpacityValueEdit2), inspectorLeft + opacityEditWidth + 8, safeControlTop + 76, opacityEditWidth, 24, TRUE);
        safeControlTop += opacityCustom ? 82 : 112;
        MoveWindow(GetDlgItem(window, kPaletteLabelId), inspectorLeft, safeControlTop, inspectorInnerWidth, 20, TRUE);
        MoveWindow(GetDlgItem(window, kPaletteComboId), inspectorLeft, safeControlTop + 22, inspectorInnerWidth, 200, TRUE);
        MoveWindow(GetDlgItem(window, kApplyPaletteButtonId), inspectorLeft, safeControlTop + 54, buttonWidth + 8, 28, TRUE);
        MoveWindow(GetDlgItem(window, kResetPaletteButtonId), inspectorLeft + buttonWidth + 16, safeControlTop + 54, buttonWidth + 8, 28, TRUE);
        safeControlTop += 90;
        if (g_editingState.chartType == 4)
        {
            const std::pair<int, int> boxRows[] = { { kBoxFillColorLabelId, kBoxFillColorButtonId }, { kBoxFillOpacityLabelId, kBoxFillOpacityEditId }, { kBoxBorderColorLabelId, kBoxBorderColorButtonId }, { kBoxBorderWidthLabelId, kBoxBorderWidthEditId }, { kBoxMedianColorLabelId, kBoxMedianColorButtonId }, { kBoxMedianWidthLabelId, kBoxMedianWidthEditId }, { kBoxWhiskerColorLabelId, kBoxWhiskerColorButtonId }, { kBoxWhiskerWidthLabelId, kBoxWhiskerWidthEditId }, { kBoxWhiskerCapSizeLabelId, kBoxWhiskerCapSizeEditId } };
            for (const auto& row : boxRows) { MoveWindow(GetUIControl(row.first), inspectorLeft, safeControlTop, inspectorInnerWidth, 20, TRUE); MoveWindow(GetUIControl(row.second), inspectorLeft, safeControlTop + 20, inspectorInnerWidth, 24, TRUE); safeControlTop += 52; }
        }
        const auto layoutStatisticCheck = [&](int id)
        {
            if (!IsControlPresentationVisible(GetUIControl(id))) return;
            MoveWindow(GetUIControl(id), inspectorLeft, safeControlTop, inspectorInnerWidth, 24, TRUE); safeControlTop += 32;
        };
        const auto layoutStatisticPair = [&](int labelId, int controlId)
        {
            if (!IsControlPresentationVisible(GetUIControl(labelId)) || !IsControlPresentationVisible(GetUIControl(controlId))) return;
            MoveWindow(GetUIControl(labelId), inspectorLeft, safeControlTop, inspectorInnerWidth, 20, TRUE);
            MoveWindow(GetUIControl(controlId), inspectorLeft, safeControlTop + 20, inspectorInnerWidth, 24, TRUE); safeControlTop += 52;
        };
        MoveWindow(GetUIControl(kBackgroundImageSectionId), inspectorLeft,
            safeControlTop, inspectorInnerWidth, 22, TRUE); safeControlTop += 30;
        layoutStatisticCheck(kBackgroundImageEnabledId);
        MoveWindow(GetUIControl(kBackgroundImagePathLabelId), inspectorLeft,
            safeControlTop, inspectorInnerWidth, 20, TRUE);
        const int browseWidth = ScaleByDpi(window, 82);
        MoveWindow(GetUIControl(kBackgroundImagePathEditId), inspectorLeft,
            safeControlTop + 20, (std::max)(inspectorInnerWidth - browseWidth - 8, 1), 24, TRUE);
        MoveWindow(GetUIControl(kBackgroundImageBrowseId),
            inspectorLeft + (std::max)(inspectorInnerWidth - browseWidth, 1),
            safeControlTop + 20, browseWidth, 24, TRUE); safeControlTop += 52;
        layoutStatisticPair(kBackgroundImageFitLabelId, kBackgroundImageFitComboId);
        layoutStatisticPair(kBackgroundImageOpacityLabelId, kBackgroundImageOpacityEditId);
        layoutStatisticPair(kBackgroundImageScaleLabelId, kBackgroundImageScaleEditId);
        for (const int id : { kBackgroundImageExplanationId, kBackgroundImageStatusId })
        {
            const int textHeight = MeasureWrappedStaticHeight(GetUIControl(id), inspectorInnerWidth);
            MoveWindow(GetUIControl(id), inspectorLeft, safeControlTop,
                inspectorInnerWidth, textHeight, TRUE);
            safeControlTop += textHeight + ScaleByDpi(window, 6);
        }
        safeControlTop += ScaleByDpi(window, 8);
        layoutStatisticPair(kBarColorModeLabelId, kBarColorModeComboId);
        layoutStatisticPair(kPositiveBarColorLabelId, kPositiveBarColorButtonId);
        layoutStatisticPair(kNegativeBarColorLabelId, kNegativeBarColorButtonId);
        layoutStatisticPair(kCurveColorLabelId, kCurveColorButtonId);
        layoutStatisticPair(kCurveWidthLabelId, kCurveWidthEditId);
        layoutStatisticPair(kCurveOpacityLabelId, kCurveOpacityEditId);
        layoutStatisticCheck(kShowCurveEquationId);
        layoutStatisticCheck(kShowCurveRSquaredId);
        layoutStatisticCheck(kShowAdjustedCurveRSquaredId);
        layoutStatisticPair(kCurveInfoPositionLabelId, kCurveInfoPositionComboId);
        layoutStatisticPair(kCurveInfoSizeLabelId, kCurveInfoSizeEditId);
        layoutStatisticPair(kFunctionColorLabelId, kFunctionColorButtonId);
        layoutStatisticPair(kFunctionWidthLabelId, kFunctionWidthEditId);
        layoutStatisticPair(kFunctionOpacityLabelId, kFunctionOpacityEditId);
        layoutStatisticCheck(kShowAsymptotesId);
        layoutStatisticPair(kAsymptoteColorLabelId, kAsymptoteColorButtonId);
        layoutStatisticPair(kAsymptoteWidthLabelId, kAsymptoteWidthEditId);
        layoutStatisticPair(kAsymptoteOpacityLabelId, kAsymptoteOpacityEditId);
        layoutStatisticPair(kDistributionFitModeLabelId, kDistributionFitModeComboId);
        layoutStatisticPair(kDistributionExtentLabelId, kDistributionExtentEditId);
        layoutStatisticPair(kDistributionCurveColorLabelId, kDistributionCurveColorButtonId);
        layoutStatisticPair(kDistributionCurveWidthLabelId, kDistributionCurveWidthEditId);
        layoutStatisticCheck(kDistributionBaselineEnabledId);
        layoutStatisticPair(kDistributionBaselineColorLabelId, kDistributionBaselineColorButtonId);
        layoutStatisticPair(kDistributionBaselineWidthLabelId, kDistributionBaselineWidthEditId);
        layoutStatisticCheck(kDistributionMeanEnabledId);
        layoutStatisticPair(kDistributionMeanColorLabelId, kDistributionMeanColorButtonId);
        layoutStatisticPair(kDistributionMeanWidthLabelId, kDistributionMeanWidthEditId);
        layoutStatisticCheck(kDistributionSigmaEnabledId);
        layoutStatisticPair(kDistributionSigmaColorLabelId, kDistributionSigmaColorButtonId);
        layoutStatisticPair(kDistributionSigmaWidthLabelId, kDistributionSigmaWidthEditId);
        layoutStatisticCheck(kDistributionFillEnabledId);
        layoutStatisticPair(kDistributionFillColorLabelId, kDistributionFillColorButtonId);
        layoutStatisticPair(kDistributionFillOpacityLabelId, kDistributionFillOpacityEditId);
        layoutStatisticCheck(kDistributionSigmaLabelsId);
        layoutStatisticCheck(kDistributionPercentageLabelsId);
        layoutStatisticPair(kDistributionPercentageModeLabelId, kDistributionPercentageModeComboId);
        layoutStatisticPair(kKdeBandwidthModeLabelId, kKdeBandwidthModeComboId);
        layoutStatisticPair(kKdeManualBandwidthLabelId, kKdeManualBandwidthEditId);
        layoutStatisticPair(kKdeCurveColorLabelId, kKdeCurveColorButtonId);
        layoutStatisticPair(kKdeCurveWidthLabelId, kKdeCurveWidthEditId);
        layoutStatisticCheck(kKdeRegionsEnabledId);
        layoutStatisticPair(kKdeRegionSelectionLabelId, kKdeRegionSelectionComboId);
        layoutStatisticCheck(kKdeBoundariesEnabledId);
        layoutStatisticCheck(kKdeLabelsEnabledId);
        layoutStatisticPair(kKdeRegionColorLabelId, kKdeRegionColorButtonId);
        layoutStatisticPair(kKdeRegionOpacityLabelId, kKdeRegionOpacityEditId);
        for (const int id : {kDistributionModelDescriptionId, kKdeBandwidthStatusId,
            kDistributionStatusId})
        {
            if (!IsControlPresentationVisible(GetUIControl(id))) continue;
            const int textHeight = MeasureWrappedStaticHeight(GetUIControl(id), inspectorInnerWidth);
            MoveWindow(GetUIControl(id), inspectorLeft, safeControlTop, inspectorInnerWidth, textHeight, TRUE);
            safeControlTop += textHeight + ScaleByDpi(window, 6);
        }
        layoutStatisticCheck(kMeanLineEnabledId);
        layoutStatisticPair(kMeanLineColorLabelId, kMeanLineColorButtonId); layoutStatisticPair(kMeanLineWidthLabelId, kMeanLineWidthEditId); layoutStatisticPair(kMeanLineOpacityLabelId, kMeanLineOpacityEditId); layoutStatisticPair(kMeanLineStyleLabelId, kMeanLineStyleComboId);
        layoutStatisticCheck(kAboveBelowMeanEnabledId);
        layoutStatisticPair(kAboveMeanColorLabelId, kAboveMeanColorButtonId); layoutStatisticPair(kBelowMeanColorLabelId, kBelowMeanColorButtonId);
        layoutStatisticCheck(kMeanDifferenceAreaFillEnabledId); layoutStatisticPair(kMeanAreaOpacityLabelId, kMeanAreaOpacityEditId);
        layoutStatisticCheck(kSdBandEnabledId);
        layoutStatisticPair(kSdModeLabelId, kSdModeComboId); layoutStatisticPair(kSdCustomMultiplierLabelId, kSdCustomMultiplierEditId);
        layoutStatisticPair(kSdBandColorLabelId, kSdBandColorButtonId); layoutStatisticPair(kSdBandOpacityLabelId, kSdBandOpacityEditId);
        layoutStatisticCheck(kSdBoundaryLinesEnabledId);
        layoutStatisticPair(kSdBoundaryColorLabelId, kSdBoundaryColorButtonId); layoutStatisticPair(kSdBoundaryWidthLabelId, kSdBoundaryWidthEditId); layoutStatisticPair(kSdBoundaryStyleLabelId, kSdBoundaryStyleComboId);
        layoutStatisticCheck(kRegressionEnabledId);
        layoutStatisticPair(kRegressionColorLabelId, kRegressionColorButtonId); layoutStatisticPair(kRegressionWidthLabelId, kRegressionWidthEditId); layoutStatisticPair(kRegressionOpacityLabelId, kRegressionOpacityEditId); layoutStatisticPair(kRegressionStyleLabelId, kRegressionStyleComboId);
        layoutStatisticCheck(kRegressionFormulaEnabledId);
        layoutStatisticCheck(kRegressionRSquaredEnabledId);
        layoutStatisticCheck(kRegressionResidualBandEnabledId);
        layoutStatisticPair(kRegressionResidualThresholdLabelId, kRegressionResidualThresholdEditId);
        if (IsControlPresentationVisible(GetUIControl(kRegressionResidualThresholdHelpId)))
        {
            const int textHeight = MeasureWrappedStaticHeight(
                GetUIControl(kRegressionResidualThresholdHelpId), inspectorInnerWidth);
            MoveWindow(GetUIControl(kRegressionResidualThresholdHelpId), inspectorLeft,
                safeControlTop, inspectorInnerWidth, textHeight, TRUE);
            safeControlTop += textHeight + ScaleByDpi(window, 6);
        }
        layoutStatisticPair(kRegressionResidualBandColorLabelId, kRegressionResidualBandColorButtonId);
        layoutStatisticPair(kRegressionResidualBandOpacityLabelId, kRegressionResidualBandOpacityEditId);
        layoutStatisticCheck(kRegressionResidualOutlierHighlightId);
        if (IsControlPresentationVisible(GetUIControl(kRegressionResidualOutlierHelpId)))
        {
            const int textHeight = MeasureWrappedStaticHeight(
                GetUIControl(kRegressionResidualOutlierHelpId), inspectorInnerWidth);
            MoveWindow(GetUIControl(kRegressionResidualOutlierHelpId), inspectorLeft,
                safeControlTop, inspectorInnerWidth, textHeight, TRUE);
            safeControlTop += textHeight + ScaleByDpi(window, 6);
        }
        layoutStatisticCheck(kResidualLinesEnabledId);
        layoutStatisticPair(kResidualLineColorLabelId, kResidualLineColorButtonId); layoutStatisticPair(kResidualLineWidthLabelId, kResidualLineWidthEditId); layoutStatisticPair(kResidualLineOpacityLabelId, kResidualLineOpacityEditId); layoutStatisticPair(kResidualLineStyleLabelId, kResidualLineStyleComboId);
        layoutStatisticPair(kOutlierDetectionLabelId, kOutlierDetectionComboId); layoutStatisticPair(kOutlierIqrLabelId, kOutlierIqrEditId); layoutStatisticPair(kOutlierZLabelId, kOutlierZEditId); layoutStatisticPair(kOutlierColorLabelId, kOutlierColorButtonId); layoutStatisticPair(kOutlierSizeLabelId, kOutlierSizeEditId);
        if (SupportsAxisPresentationStyle(g_editingState.chartType))
        {
            safeControlTop += 12;
            MoveWindow(GetUIControl(kAxisStylingLabelId), inspectorLeft, safeControlTop, inspectorInnerWidth, 22, TRUE); safeControlTop += 28;
            layoutStatisticCheck(kShowXAxisId); layoutStatisticCheck(kShowYAxisId);
            layoutStatisticPair(kAxisColorLabelId, kAxisColorButtonId); layoutStatisticPair(kAxisWidthLabelId, kAxisWidthEditId); layoutStatisticPair(kAxisOpacityLabelId, kAxisOpacityEditId);
            layoutStatisticCheck(kShowXTicksId); layoutStatisticCheck(kShowYTicksId); layoutStatisticPair(kTickLengthLabelId, kTickLengthEditId);
            layoutStatisticCheck(kShowXLabelsId); layoutStatisticCheck(kShowYLabelsId); layoutStatisticPair(kAxisLabelSizeLabelId, kAxisLabelSizeEditId);
            layoutStatisticPair(kAxisLabelColorModeLabelId, kAxisLabelColorModeComboId); layoutStatisticPair(kAxisLabelColorLabelId, kAxisLabelColorButtonId);
            layoutStatisticPair(kAxisTitleSizeLabelId, kAxisTitleSizeEditId); layoutStatisticPair(kAxisTitleColorModeLabelId, kAxisTitleColorModeComboId); layoutStatisticPair(kAxisTitleColorLabelId, kAxisTitleColorButtonId);
        }
        safeControlTop += 12;
        MoveWindow(GetUIControl(kStyleApplyChangesButtonId), inspectorLeft, safeControlTop, inspectorInnerWidth, 28, TRUE);
        safeControlTop += 36;
        MoveWindow(GetDlgItem(window, kRefreshButtonId), inspectorLeft, safeControlTop, buttonWidth, 28, TRUE);
        MoveWindow(GetDlgItem(window, kApplyButtonId), inspectorLeft + buttonWidth + 8, safeControlTop, buttonWidth, 28, TRUE);
        MoveWindow(GetDlgItem(window, kCancelButtonId), inspectorLeft + (buttonWidth + 8) * 2, safeControlTop, buttonWidth, 28, TRUE);
        safeControlTop += 36;
    }
    if (g_currentPage == EditorPage::Animation)
    {
        // AnimationPage is positioned by the viewport.  Its children therefore use
        // page-local coordinates and remain stationary while the page scrolls.
        const int pageLeft = 16;
        int animationCursor = 126;
        const auto layoutAnimationControl = [&](int index)
        {
            MoveWindow(GetUIControl(kAnimationLabelBaseId + index), pageLeft,
                animationCursor, inspectorInnerWidth, 20, TRUE);
            MoveWindow(GetUIControl(kAnimationEnabledId + index), pageLeft,
                animationCursor + 22, inspectorInnerWidth, 24, TRUE);
            animationCursor += 52;
        };
        for (int index = 0; index < 4; ++index)
            layoutAnimationControl(index);
        if (IsWindowVisible(GetUIControl(kAnimationRevealId)))
            layoutAnimationControl(4);
        if (IsWindowVisible(GetUIControl(kAnimationGrowModeId)))
            layoutAnimationControl(5);
        const int curveTop = animationCursor;
        MoveWindow(GetDlgItem(window, kCurveNumericLabelBaseId), pageLeft, curveTop, inspectorInnerWidth, 20, TRUE);
        MoveWindow(GetDlgItem(window, kCurveEditorId), pageLeft, curveTop + 22, inspectorInnerWidth, ScaleByDpi(window, 180), TRUE);
        const int curveEditWidth = (std::max)((inspectorInnerWidth - 8) / 2, 1);
        for (int index = 0; index < 4; ++index) { const int row = index / 2, column = index % 2; const int left = pageLeft + column * (curveEditWidth + 8); const int top = curveTop + ScaleByDpi(window, 208) + row * 46; MoveWindow(GetDlgItem(window, kCurveNumericLabelBaseId + 1 + index), left, top, curveEditWidth, 20, TRUE); MoveWindow(GetDlgItem(window, kCurvePoint1XId + index), left, top + 20, curveEditWidth, 24, TRUE); }
        const int buttonTop = curveTop + ScaleByDpi(window, 308);
        MoveWindow(GetDlgItem(window, kCurveResetButtonId), pageLeft, buttonTop, inspectorInnerWidth, 28, TRUE);
        const int halfWidth = (std::max)((inspectorInnerWidth - 8) / 2, 1);
        MoveWindow(GetDlgItem(window, kAnimationStartId), pageLeft, buttonTop + 36, halfWidth, 24, TRUE);
        MoveWindow(GetDlgItem(window, kAnimationEndId), pageLeft + halfWidth + 8, buttonTop + 36, halfWidth, 24, TRUE);
        MoveWindow(GetDlgItem(window, kCurveAddPointId), pageLeft, buttonTop + 68, halfWidth, 28, TRUE); MoveWindow(GetDlgItem(window, kCurveRemovePointId), pageLeft + halfWidth + 8, buttonTop + 68, halfWidth, 28, TRUE);
        MoveWindow(GetDlgItem(window, kCurvePlayId), pageLeft, buttonTop + 104, halfWidth, 28, TRUE); MoveWindow(GetDlgItem(window, kCurveStopId), pageLeft + halfWidth + 8, buttonTop + 104, halfWidth, 28, TRUE);
        MoveWindow(GetDlgItem(window, kCurveLoopId), pageLeft, buttonTop + 140, halfWidth, 24, TRUE);
        MoveWindow(GetDlgItem(window, kCurveDurationLabelId), pageLeft + halfWidth + 8, buttonTop + 140, halfWidth, 18, TRUE);
        MoveWindow(GetDlgItem(window, kCurveDurationId), pageLeft + halfWidth + 8, buttonTop + 158, halfWidth, 24, TRUE);
        const int explanationSpacing = ScaleByDpi(window, 6);
        int explanationTop = buttonTop + ScaleByDpi(window, 190);
        const auto layoutExplanation = [&](int controlId)
        {
            const HWND control = GetUIControl(controlId);
            const int height = MeasureWrappedStaticHeight(control, inspectorInnerWidth);
            MoveWindow(control, pageLeft, explanationTop, inspectorInnerWidth, height, TRUE);
            explanationTop += height + explanationSpacing;
        };
        layoutExplanation(kFormalAnimationTitleId);
        layoutExplanation(kFormalProgressStatusId);
        layoutExplanation(kFormalProgressExplanationId);
        layoutExplanation(kEditorPreviewExplanationId);
        const int nodeControls[] = { kCurveNodeTimeId, kCurveNodeValueId, kCurveInXId, kCurveInYId, kCurveOutXId, kCurveOutYId };
        const int nodeInspectorTop = explanationTop;
        for (int index = 0; index < 7; ++index) { const int top = nodeInspectorTop + index * 46; MoveWindow(GetDlgItem(window, kCurveNodeLabelBaseId + index), pageLeft, top, inspectorInnerWidth, 18, TRUE); if (index < 6) MoveWindow(GetDlgItem(window, nodeControls[index]), pageLeft, top + 18, inspectorInnerWidth, 24, TRUE); }
        const int tangentModeTop = nodeInspectorTop + 7 * 46 + 18;
        MoveWindow(GetDlgItem(window, kCurveTangentModeId), pageLeft, tangentModeTop, inspectorInnerWidth, 24, TRUE);
        const int animationActionTop = tangentModeTop + 32;
        MoveWindow(GetDlgItem(window, kRefreshButtonId), inspectorLeft, animationActionTop, buttonWidth, 28, TRUE); MoveWindow(GetDlgItem(window, kApplyButtonId), inspectorLeft + buttonWidth + 8, animationActionTop, buttonWidth, 28, TRUE); MoveWindow(GetDlgItem(window, kCancelButtonId), inspectorLeft + (buttonWidth + 8) * 2, animationActionTop, buttonWidth, 28, TRUE);
        safeControlTop = animationActionTop + 36;
    }
    {
    const int inspectorLeft = 16;
    MoveWindow(GetDlgItem(window, kBackgroundLabelId), inspectorLeft, 84, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kBackgroundPreviewId), inspectorLeft, 106, inspectorInnerWidth - 100, 28, TRUE);
    MoveWindow(GetDlgItem(window, kBackgroundChooseId), inspectorLeft + inspectorInnerWidth - 92, 106, 92, 28, TRUE);
    MoveWindow(GetDlgItem(window, kSeparatorLabelId), inspectorLeft, 148, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kSeparatorPreviewId), inspectorLeft, 170, inspectorInnerWidth - 100, 28, TRUE);
    MoveWindow(GetDlgItem(window, kSeparatorChooseId), inspectorLeft + inspectorInnerWidth - 92, 170, 92, 28, TRUE);
    MoveWindow(GetDlgItem(window, kButtonFillLabelId), inspectorLeft, 212, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kButtonFillPreviewId), inspectorLeft, 234, inspectorInnerWidth - 100, 28, TRUE);
    MoveWindow(GetDlgItem(window, kButtonFillChooseId), inspectorLeft + inspectorInnerWidth - 92, 234, 92, 28, TRUE);
    MoveWindow(GetDlgItem(window, kButtonBorderLabelId), inspectorLeft, 276, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kButtonBorderPreviewId), inspectorLeft, 298, inspectorInnerWidth - 100, 28, TRUE);
    MoveWindow(GetDlgItem(window, kButtonBorderChooseId), inspectorLeft + inspectorInnerWidth - 92, 298, 92, 28, TRUE);
    MoveWindow(GetDlgItem(window, kButtonTextLabelId), inspectorLeft, 340, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kButtonTextPreviewId), inspectorLeft, 362, inspectorInnerWidth - 100, 28, TRUE);
    MoveWindow(GetDlgItem(window, kButtonTextChooseId), inspectorLeft + inspectorInnerWidth - 92, 362, 92, 28, TRUE);
    MoveWindow(GetDlgItem(window, kButtonCornerRadiusLabelId), inspectorLeft, 404, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kButtonCornerRadiusEditId), inspectorLeft, 426, inspectorInnerWidth, 24, TRUE);
    MoveWindow(GetDlgItem(window, kInputFillLabelId), inspectorLeft, 462, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kInputFillPreviewId), inspectorLeft, 484, inspectorInnerWidth - 100, 28, TRUE);
    MoveWindow(GetDlgItem(window, kInputFillChooseId), inspectorLeft + inspectorInnerWidth - 92, 484, 92, 28, TRUE);
    MoveWindow(GetDlgItem(window, kInputBorderLabelId), inspectorLeft, 526, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kInputBorderPreviewId), inspectorLeft, 548, inspectorInnerWidth - 100, 28, TRUE);
    MoveWindow(GetDlgItem(window, kInputBorderChooseId), inspectorLeft + inspectorInnerWidth - 92, 548, 92, 28, TRUE);
    MoveWindow(GetDlgItem(window, kInputTextLabelId), inspectorLeft, 590, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kInputTextPreviewId), inspectorLeft, 612, inspectorInnerWidth - 100, 28, TRUE);
    MoveWindow(GetDlgItem(window, kInputTextChooseId), inspectorLeft + inspectorInnerWidth - 92, 612, 92, 28, TRUE);
    MoveWindow(GetDlgItem(window, kInputCornerRadiusLabelId), inspectorLeft, 654, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kInputCornerRadiusEditId), inspectorLeft, 676, inspectorInnerWidth, 24, TRUE);
    MoveWindow(GetDlgItem(window, kUILanguageLabelId), inspectorLeft, 712, inspectorInnerWidth, 20, TRUE);
    MoveWindow(GetDlgItem(window, kUILanguageComboId), inspectorLeft, 734, inspectorInnerWidth, 200, TRUE);
    MoveWindow(GetDlgItem(window, kResetThemeId), inspectorLeft, 770, inspectorInnerWidth, 28, TRUE);
    }

    // These are inspector-level transaction actions, never page children and
    // never part of a page scroll offset.
    MoveWindow(GetDlgItem(window, kRefreshButtonId), rootInspectorLeft, actionTop, buttonWidth, 28, TRUE);
    MoveWindow(GetDlgItem(window, kApplyButtonId), rootInspectorLeft + buttonWidth + 8, actionTop, buttonWidth, 28, TRUE);
    MoveWindow(GetDlgItem(window, kCancelButtonId), rootInspectorLeft + (buttonWidth + 8) * 2, actionTop, buttonWidth, 28, TRUE);
    // Shared inspector controls must remain above the page viewport after a
    // page/container redraw or Apply-triggered refresh.
    for (const int id : { kInspectorTitleId, kConnectionLabelId, kStatusLabelId, kStatusValueId, kRefreshButtonId, kApplyButtonId, kCancelButtonId })
        SetWindowPos(GetUIControl(id), HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

    const int contentHeight = g_currentPage == EditorPage::Chart ? safeControlTop + 36 :
        (g_currentPage == EditorPage::Data ? dataActionTop + 40 : ((g_currentPage == EditorPage::Style || g_currentPage == EditorPage::Animation) ? safeControlTop + 24 : (g_currentPage == EditorPage::Settings ? 810 : 80)));
    if (g_currentPage == EditorPage::Animation) g_animationContentHeight = contentHeight;
    const InspectorScrollState scrollState = ResolveInspectorScrollState(
        contentHeight, viewportHeight, g_inspectorScrollOffset);
    g_inspectorScrollMaximum = scrollState.maximum;
    g_inspectorScrollOffset = scrollState.position;
    SCROLLINFO scrollInfo{ sizeof(scrollInfo), SIF_RANGE | SIF_PAGE | SIF_POS };
    // Win32's effective maximum is nMax - nPage + 1, so nMax is the last
    // content pixel rather than the content height.
    scrollInfo.nMin = 0; scrollInfo.nMax = (std::max)(contentHeight - 1, 0); scrollInfo.nPage = (std::max)(viewportHeight, 1); scrollInfo.nPos = g_inspectorScrollOffset;
    SetScrollInfo(window, SB_VERT, &scrollInfo, TRUE);
    ShowScrollBar(window, SB_VERT, scrollState.visible);

    // The vertical scrollbar belongs to the root WindowClient. Showing or
    // hiding it changes the root client width.  Discard this pass if it was
    // calculated from the previous width, and rerun the same layout contract
    // once with the final client rectangle.  This also makes contextual
    // Show/Hide, page switching, Refresh, and WM_SIZE converge on one result.
    RECT finalRootClient{};
    GetClientRect(window, &finalRootClient);
    const int finalRootWidth = finalRootClient.right - finalRootClient.left;
    const int finalRootHeight = finalRootClient.bottom - finalRootClient.top;
    if (finalRootWidth != width || finalRootHeight != height)
    {
        LayoutPanels(window, finalRootWidth, finalRootHeight);
        return;
    }

    const int viewportWidth = (std::max)(static_cast<int>(layout.inspector.right - layout.inspector.left), 0);
    const HWND viewport = GetUIControl(kInspectorViewportId);
    MoveWindow(viewport, layout.inspector.left, viewportTop, viewportWidth, viewportHeight, TRUE);
    RECT viewportClient{};
    GetClientRect(viewport, &viewportClient);
    const int pageWidth = (std::max)(static_cast<int>(viewportClient.right - viewportClient.left), 0);
    const int currentPageHeight = (std::max)(contentHeight, viewportHeight);
    g_settingsContentHeight = 810;
    SetWindowPos(GetUIControl(kSettingsPageId), nullptr, 0, -g_inspectorScrollOffset, pageWidth, (std::max)(g_settingsContentHeight, viewportHeight), SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
    SetWindowPos(GetUIControl(kAnimationPageId), nullptr, 0, -g_inspectorScrollOffset, pageWidth, (std::max)(g_animationContentHeight, viewportHeight), SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
    for (const int id : { kDataPageId, kChartPageId, kStylePageId }) SetWindowPos(GetUIControl(id), nullptr, 0, -g_inspectorScrollOffset, pageWidth, currentPageHeight, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
#ifndef NDEBUG
    if (!g_deferPageContainerShow)
    {
        const int currentPageId = g_currentPage == EditorPage::Data ? kDataPageId :
            g_currentPage == EditorPage::Chart ? kChartPageId :
            g_currentPage == EditorPage::Style ? kStylePageId :
            g_currentPage == EditorPage::Animation ? kAnimationPageId : kSettingsPageId;
        const HWND currentPage = GetUIControl(currentPageId);
        const bool pageContractFailed = currentPage == nullptr ||
            GetParent(currentPage) != viewport || !IsWindowVisible(currentPage) ||
            g_inspectorScrollOffset < 0 ||
            g_inspectorScrollOffset > g_inspectorScrollMaximum;
        if (pageContractFailed)
        {
            wchar_t message[320]{};
            swprintf_s(message,
                L"[UI_LAYOUT_CONTRACT] page=%d chart=%d hwnd=%p parent=%p visible=%d contentHeight=%d scrollPos=%d scrollMax=%d clientHeight=%d\n",
                static_cast<int>(g_currentPage), g_editingState.chartType, currentPage,
                currentPage ? GetParent(currentPage) : nullptr,
                currentPage ? IsWindowVisible(currentPage) : FALSE, contentHeight,
                g_inspectorScrollOffset, g_inspectorScrollMaximum, viewportHeight);
            OutputDebugStringW(message);
        }
        if (currentPage != nullptr)
        {
            for (HWND child = GetWindow(currentPage, GW_CHILD); child != nullptr;
                child = GetWindow(child, GW_HWNDNEXT))
            {
                if (!IsWindowVisible(child)) continue;
                RECT rect{};
                GetWindowRect(child, &rect);
                if (rect.right > rect.left && rect.bottom > rect.top) continue;
                wchar_t message[256]{};
                swprintf_s(message,
                    L"[UI_LAYOUT_CONTRACT] page=%d chart=%d control=%d hwnd=%p parent=%p visible=1 enabled=%d rect=%ld,%ld,%ld,%ld\n",
                    static_cast<int>(g_currentPage), g_editingState.chartType,
                    GetDlgCtrlID(child), child, GetParent(child), IsWindowEnabled(child),
                    rect.left, rect.top, rect.right, rect.bottom);
                OutputDebugStringW(message);
            }
        }
    }
#endif
    if (g_batchInspectorLayout)
        for (HWND child = GetWindow(window, GW_CHILD); child != nullptr; child = GetWindow(child, GW_HWNDNEXT)) SendMessageW(child, WM_SETREDRAW, TRUE, 0);
}

COLORREF BlendColorWithBackground(COLORREF color, COLORREF background, double opacity)
{
    const double alpha = (std::clamp)(opacity, 0.0, 100.0) / 100.0;
    return RGB(static_cast<BYTE>(GetRValue(background) + (GetRValue(color) - GetRValue(background)) * alpha),
        static_cast<BYTE>(GetGValue(background) + (GetGValue(color) - GetGValue(background)) * alpha),
        static_cast<BYTE>(GetBValue(background) + (GetBValue(color) - GetBValue(background)) * alpha));
}

COLORREF BlendWithWhite(COLORREF color, double opacity) { return BlendColorWithBackground(color, RGB(255, 255, 255), opacity); }

POINT PolarPoint(int centerX, int centerY, double radius, double angleDegrees)
{
    constexpr double pi = 3.14159265358979323846;
    const double radians = angleDegrees * pi / 180.0;
    return { centerX + static_cast<LONG>(std::lround(std::cos(radians) * radius)), centerY + static_cast<LONG>(std::lround(std::sin(radians) * radius)) };
}

void DrawMarker(HDC hdc, int x, int y, int shape, int size, COLORREF color)
{
    const int radius = (std::max)(size / 2, 2);
    const HPEN pen = CreatePen(PS_SOLID, 1, color);
    const HBRUSH brush = CreateSolidBrush(color);
    const HGDIOBJ oldPen = SelectObject(hdc, pen);
    const HGDIOBJ oldBrush = SelectObject(hdc, brush);
    switch (shape)
    {
    case 1: Rectangle(hdc, x - radius, y - radius, x + radius + 1, y + radius + 1); break;
    case 2: { POINT points[] = { { x, y - radius }, { x - radius, y + radius }, { x + radius, y + radius } }; Polygon(hdc, points, 3); break; }
    case 3: { POINT points[] = { { x, y - radius }, { x - radius, y }, { x, y + radius }, { x + radius, y } }; Polygon(hdc, points, 4); break; }
    case 4: SelectObject(hdc, GetStockObject(NULL_BRUSH)); MoveToEx(hdc, x - radius, y - radius, nullptr); LineTo(hdc, x + radius, y + radius); MoveToEx(hdc, x - radius, y + radius, nullptr); LineTo(hdc, x + radius, y - radius); break;
    default: Ellipse(hdc, x - radius, y - radius, x + radius + 1, y + radius + 1); break;
    }
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

void DrawPolarSector(HDC hdc, int centerX, int centerY, double innerRadius, double outerRadius, double startAngle, double endAngle, COLORREF fillColor, bool drawBorder, int borderWidth)
{
    POINT points[128]{};
    const int segments = (std::clamp)(static_cast<int>(std::ceil(std::abs(endAngle - startAngle) / 5.0)), 2, 60);
    int pointCount = 0;
    if (innerRadius <= 0.5) points[pointCount++] = { centerX, centerY };
    for (int index = 0; index <= segments; ++index) points[pointCount++] = PolarPoint(centerX, centerY, outerRadius, startAngle + (endAngle - startAngle) * index / segments);
    if (innerRadius > 0.5) for (int index = segments; index >= 0; --index) points[pointCount++] = PolarPoint(centerX, centerY, innerRadius, startAngle + (endAngle - startAngle) * index / segments);
    const HPEN pen = drawBorder ? CreatePen(PS_SOLID, (std::max)(borderWidth, 1), RGB(92, 92, 92)) : static_cast<HPEN>(GetStockObject(NULL_PEN));
    const HBRUSH brush = CreateSolidBrush(fillColor);
    const HGDIOBJ oldPen = SelectObject(hdc, pen);
    const HGDIOBJ oldBrush = SelectObject(hdc, brush);
    Polygon(hdc, points, pointCount);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    if (drawBorder) DeleteObject(pen);
}

struct PreviewAxisTextData
{
    NumericYAxisLayout y;
    ExplicitXAxisLayout x;
    bool explicitX = false;
};

COLORREF PreviewStateColor(uint32_t color, double opacity);

AxisPresentationStyle BuildEditorAxisPresentationStyle(const EditorState& state)
{
    AxisPresentationStyle style;
    style.showXAxis = state.showXAxis != 0; style.showYAxis = state.showYAxis != 0;
    style.axisColor = state.axisColor; style.axisWidth = static_cast<float>(state.axisWidth); style.axisOpacity = static_cast<float>(state.axisOpacity);
    style.showXTicks = state.showXAxisTicks != 0; style.showYTicks = state.showYAxisTicks != 0; style.tickLength = static_cast<float>(state.axisTickLength);
    style.showXLabels = state.showXAxisLabels != 0; style.showYLabels = state.showYAxisLabels != 0; style.labelSize = static_cast<float>(state.axisLabelSize);
    style.followAxisColorForLabels = state.axisLabelColorMode == 0; style.labelColor = state.axisLabelColor;
    style.titleSize = static_cast<float>(state.axisTitleSize); style.followAxisColorForTitles = state.axisTitleColorMode == 0; style.titleColor = state.axisTitleColor;
    style.xPosition = static_cast<XAxisPosition>(state.xAxisPosition);
    style.yPosition = static_cast<YAxisPosition>(state.yAxisPosition);
    style.xCustomValue = state.xAxisCustomValue;
    style.yCustomValue = state.yAxisCustomValue;
    style.titlePosition = static_cast<AxisTitlePosition>(state.axisTitlePosition);
    return SanitizeAxisPresentationStyle(style);
}

std::pair<AxisLinePlacement, AxisLinePlacement> ResolvePreviewAxisPlacement(
    const RECT& plot, const EditorState& state, const PreviewAxisTextData& data)
{
    const AxisPresentationStyle style = BuildEditorAxisPresentationStyle(state);
    const double yMinimum = data.y.scaleDomain.valid
        ? data.y.scaleDomain.minimum : 0.0;
    const double yMaximum = data.y.scaleDomain.valid
        ? data.y.scaleDomain.maximum : 100.0;
    const double xMinimum = data.explicitX && data.x.dataDomain.valid
        ? data.x.dataDomain.minimum : 0.0;
    const double xMaximum = data.explicitX && data.x.dataDomain.valid
        ? data.x.dataDomain.maximum
        : (state.data.empty() ? 0.0 : static_cast<double>(state.data.size() - 1));
    return {ResolveXAxisPlacement(style.xPosition, style.xCustomValue,
                yMinimum, yMaximum, static_cast<float>(plot.top),
                static_cast<float>(plot.bottom)),
        ResolveYAxisPlacement(style.yPosition, style.yCustomValue,
                xMinimum, xMaximum, static_cast<float>(plot.left),
                static_cast<float>(plot.right))};
}

void DrawCartesianGrid(HDC hdc, const RECT& plot, const EditorState& state,
    double scale, double renderAlpha,
    const PreviewAxisTextData* axisText = nullptr)
{
    if (!state.gridVisible || state.gridOpacity <= 0.0 ||
        renderAlpha <= 0.0) return;
    const int width = (std::max)(1, static_cast<int>(std::lround(
        state.gridThickness * scale)));
    const COLORREF color = PreviewStateColor(state.gridColor,
        ComposePresentationOpacity(state.gridOpacity, renderAlpha));
    const HPEN pen = CreatePen(PS_SOLID, width, color);
    const HGDIOBJ oldPen = SelectObject(hdc, pen);
    const int rows = (std::clamp)(static_cast<int>(std::lround(state.rows)), 0, 20);
    const int columns = (std::clamp)(static_cast<int>(std::lround(state.columns)), 1, 20);
    if (axisText != nullptr && axisText->y.valid)
        for (const auto& tick : axisText->y.visibleTicks) { const int y = static_cast<int>(std::lround(tick.pixelY)); MoveToEx(hdc, plot.left, y, nullptr); LineTo(hdc, plot.right, y); }
    else
        for (int row = 1; row < rows; ++row) { const int y = plot.bottom - (plot.bottom - plot.top) * row / rows; MoveToEx(hdc, plot.left, y, nullptr); LineTo(hdc, plot.right, y); }
    if (axisText != nullptr && axisText->explicitX && axisText->x.valid)
        for (const auto& tick : axisText->x.visibleTicks) { const int x = plot.left + static_cast<int>(std::lround((plot.right - plot.left) * tick.normalizedPosition)); MoveToEx(hdc, x, plot.top, nullptr); LineTo(hdc, x, plot.bottom); }
    else
        for (int column = 1; column < columns; ++column) { const int x = plot.left + (plot.right - plot.left) * column / columns; MoveToEx(hdc, x, plot.top, nullptr); LineTo(hdc, x, plot.bottom); }
    SelectObject(hdc, oldPen);
    DeleteObject(pen);

}

void DrawPreviewAxes(HDC hdc, const RECT& plot, const EditorState& state,
    const PreviewAxisTextData& data, double scale, double renderAlpha)
{
    const AxisPresentationStyle style = BuildEditorAxisPresentationStyle(state);
    const COLORREF axisColor = PreviewStateColor(style.axisColor,
        ComposeAxisAlpha(1.0f, style.axisOpacity, static_cast<float>(renderAlpha)) * 100.0f);
    const int width = (std::max)(static_cast<int>(std::lround(style.axisWidth * scale)), 1);
    const int tick = (std::max)(static_cast<int>(std::lround(style.tickLength * scale)), 0);
    const HPEN pen = CreatePen(PS_SOLID, width, axisColor);
    const HGDIOBJ oldPen = SelectObject(hdc, pen);
    const auto [xPlacement, yPlacement] = ResolvePreviewAxisPlacement(
        plot, state, data);
    const int xAxisY = static_cast<int>(std::lround(xPlacement.coordinate));
    const int yAxisX = static_cast<int>(std::lround(yPlacement.coordinate));
    const int xTick = static_cast<int>(std::lround(
        tick * xPlacement.annotationDirection));
    const int yTick = static_cast<int>(std::lround(
        tick * yPlacement.annotationDirection));
    if (style.showXAxis)
    {
        MoveToEx(hdc, plot.left, xAxisY, nullptr); LineTo(hdc, plot.right, xAxisY);
        if (style.showXTicks)
        {
            if (data.explicitX && data.x.valid)
                for (const auto& item : data.x.visibleTicks) { const int x = plot.left + static_cast<int>(std::lround((plot.right - plot.left) * item.normalizedPosition)); MoveToEx(hdc, x, xAxisY, nullptr); LineTo(hdc, x, xAxisY + xTick); }
            else
                for (int i = 0; i <= 5; ++i) { const int x = plot.left + (plot.right - plot.left) * i / 5; MoveToEx(hdc, x, xAxisY, nullptr); LineTo(hdc, x, xAxisY + xTick); }
        }
    }
    if (style.showYAxis)
    {
        MoveToEx(hdc, yAxisX, plot.top, nullptr); LineTo(hdc, yAxisX, plot.bottom);
        if (style.showYTicks && data.y.valid)
            for (const auto& item : data.y.visibleTicks) { const int y = static_cast<int>(std::lround(item.pixelY)); MoveToEx(hdc, yAxisX, y, nullptr); LineTo(hdc, yAxisX + yTick, y); }
    }
    SelectObject(hdc, oldPen); DeleteObject(pen);
}

void DrawPreviewAxisText(HDC hdc, const RECT& canvas, const RECT& plot,
    const EditorState& state, const PreviewAxisTextData& data,
    double scale, double renderAlpha)
{
    const int saved = SaveDC(hdc);
    const AxisPresentationStyle style = BuildEditorAxisPresentationStyle(state);
    const auto [xPlacement, yPlacement] = ResolvePreviewAxisPlacement(
        plot, state, data);
    const auto xVisibility = ResolveAxisPresentationVisibility(style.showXAxis, style.showXTicks, style.showXLabels, state.xAxisTitleEnabled != 0, IsDrawableText(state.xAxisTitleText));
    const auto yVisibility = ResolveAxisPresentationVisibility(style.showYAxis, style.showYTicks, style.showYLabels, state.yAxisTitleEnabled != 0, IsDrawableText(state.yAxisTitleText));
    IntersectClipRect(hdc, canvas.left, canvas.top, canvas.right, canvas.bottom);
    SetBkMode(hdc, TRANSPARENT);
    const uint32_t labelRgb = ResolveAxisLabelColor(style);
    SetTextColor(hdc, PreviewStateColor(labelRgb, ComposeAxisAlpha(1.0f, style.axisOpacity, static_cast<float>(renderAlpha)) * 100.0f));
    const int labelPixels = (std::max)(static_cast<int>(std::lround(style.labelSize * scale)), 6);
    const HFONT labelFont = CreateFontW(-labelPixels, 0, 0, 0, FW_NORMAL, FALSE, FALSE,
        FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Microsoft JhengHei UI");
    const HGDIOBJ oldFont = SelectObject(hdc, labelFont);
    if (yVisibility.labels) for (const auto& tick : data.y.visibleTicks)
    {
        const std::wstring label = Utf8ToWide(tick.label.c_str());
        const int axisX = static_cast<int>(std::lround(yPlacement.coordinate));
        const int gap = (std::max)(static_cast<int>(std::lround(
            style.tickLength * scale)), 0) + 4;
        RECT rect = yPlacement.annotationDirection < 0.0f
            ? RECT{canvas.left + 2, static_cast<LONG>(std::lround(tick.pixelY)) - labelPixels,
                axisX - gap, static_cast<LONG>(std::lround(tick.pixelY)) + labelPixels}
            : RECT{axisX + gap, static_cast<LONG>(std::lround(tick.pixelY)) - labelPixels,
                canvas.right - 2, static_cast<LONG>(std::lround(tick.pixelY)) + labelPixels};
        DrawTextW(hdc, label.c_str(), -1, &rect,
            (yPlacement.annotationDirection < 0.0f ? DT_RIGHT : DT_LEFT) |
            DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
    if (xVisibility.labels && data.explicitX && data.x.valid)
    {
        int maximumWidth = 0;
        for (const auto& tick : data.x.visibleTicks) { SIZE extent{}; const std::wstring label = Utf8ToWide(tick.label.c_str()); GetTextExtentPoint32W(hdc, label.c_str(), static_cast<int>(label.size()), &extent); maximumWidth = (std::max)(maximumWidth, static_cast<int>(extent.cx)); }
        const float spacing = data.x.visibleTicks.size() > 1 ? static_cast<float>(plot.right - plot.left) / static_cast<float>(data.x.visibleTicks.size() - 1) : static_cast<float>(plot.right - plot.left);
        const int skip = ComputeAxisLabelSkipFactor(static_cast<float>(maximumWidth), spacing);
        for (size_t index = 0; index < data.x.visibleTicks.size(); ++index)
        {
            if (index % static_cast<size_t>(skip) != 0 && index + 1 != data.x.visibleTicks.size()) continue;
            const auto& tick = data.x.visibleTicks[index];
            const int x = plot.left + static_cast<int>(std::lround((plot.right - plot.left) * tick.normalizedPosition));
            const std::wstring label = Utf8ToWide(tick.label.c_str());
            const int axisY = static_cast<int>(std::lround(xPlacement.coordinate));
            const int gap = (std::max)(static_cast<int>(std::lround(
                style.tickLength * scale)), 0) + 4;
            RECT rect{x - maximumWidth / 2 - 2,
                xPlacement.annotationDirection < 0.0f ? canvas.top : axisY + gap,
                x + maximumWidth / 2 + 2,
                xPlacement.annotationDirection < 0.0f ? axisY - gap : canvas.bottom};
            DrawTextW(hdc, label.c_str(), -1, &rect, DT_CENTER |
                (xPlacement.annotationDirection < 0.0f ? DT_BOTTOM : DT_TOP) |
                DT_SINGLELINE | DT_NOPREFIX);
        }
    }
    SelectObject(hdc, oldFont);
    DeleteObject(labelFont);

    const uint32_t titleRgb = ResolveAxisTitleColor(style);
    SetTextColor(hdc, PreviewStateColor(titleRgb, ComposeAxisAlpha(1.0f, style.axisOpacity, static_cast<float>(renderAlpha)) * 100.0f));
    const int titlePixels = (std::max)(static_cast<int>(std::lround(style.titleSize * scale)), 6);
    const HFONT titleFont = CreateFontW(-titlePixels, 0, 0, 0, FW_NORMAL, FALSE, FALSE,
        FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Microsoft JhengHei UI");
    const HGDIOBJ oldTitleFont = SelectObject(hdc, titleFont);
    if (xVisibility.title)
    {
        const int followY = static_cast<int>(std::lround(xPlacement.coordinate));
        const bool above = xPlacement.annotationDirection < 0.0f;
        const int anchor = style.titlePosition == AxisTitlePosition::FollowAxis
            ? followY : (above ? plot.top : plot.bottom);
        RECT rect{plot.left, above ? canvas.top : anchor + labelPixels + 10,
            plot.right, above ? anchor - labelPixels - 10 : canvas.bottom};
        DrawTextW(hdc, state.xAxisTitleText.c_str(), -1, &rect,
            DT_CENTER | (above ? DT_BOTTOM : DT_TOP) | DT_SINGLELINE |
            DT_NOPREFIX | DT_END_ELLIPSIS);
    }
    SelectObject(hdc, oldTitleFont);
    DeleteObject(titleFont);
    if (yVisibility.title)
    {
        const HFONT verticalFont = CreateFontW(-titlePixels, 0, 900, 900, FW_NORMAL,
            FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH,
            L"Microsoft JhengHei UI");
        const HGDIOBJ oldVertical = SelectObject(hdc, verticalFont);
        SIZE extent{}; GetTextExtentPoint32W(hdc, state.yAxisTitleText.c_str(),
            static_cast<int>(state.yAxisTitleText.size()), &extent);
        const int followX = static_cast<int>(std::lround(yPlacement.coordinate));
        const bool left = yPlacement.annotationDirection < 0.0f;
        const int titleX = style.titlePosition == AxisTitlePosition::FollowAxis
            ? followX + static_cast<int>(yPlacement.annotationDirection *
                (titlePixels + labelPixels + 10))
            : (left ? canvas.left + titlePixels + 3
                    : canvas.right - titlePixels - 3);
        TextOutW(hdc, titleX,
            (plot.top + plot.bottom + extent.cx) / 2,
            state.yAxisTitleText.c_str(), static_cast<int>(state.yAxisTitleText.size()));
        SelectObject(hdc, oldVertical); DeleteObject(verticalFont);
    }
    RestoreDC(hdc, saved);
}

COLORREF PreviewBoxColor(uint32_t color, double opacity)
{
    return BlendColorWithBackground(
        static_cast<COLORREF>(ColorCodec::InternalRgbToColorRef(color)),
        RGB(255, 255, 255), opacity);
}

void DrawPreviewBoxPlot(HDC hdc, const RECT& plot, const EditorState& state, double animationProgress, double scale)
{
    std::vector<float> values;
    values.reserve(state.data.size());
    for (const EditorDataPoint& point : state.data) values.push_back(point.value);
    const BoxPlotStats stats = CalculateBoxPlotStats(std::move(values), state.boxWhiskerMode == 0 ? BoxWhiskerMode::MinMax : BoxWhiskerMode::Iqr15);
    if (stats.count == 0) return;

    const float span = (std::max)(stats.maximum - stats.minimum, 1.0f);
    const float low = stats.minimum - span * .1f, high = stats.maximum + span * .1f;
    const bool horizontal = state.boxOrientation == 1;
    const auto map = [&](float value) -> int
    {
        const double ratio = (value - low) / (high - low);
        return horizontal ? static_cast<int>(std::lround(plot.left + ratio * (plot.right - plot.left))) : static_cast<int>(std::lround(plot.bottom - ratio * (plot.bottom - plot.top)));
    };
    const int center = horizontal ? (plot.top + plot.bottom) / 2 : (plot.left + plot.right) / 2;
    const int crossSize = horizontal ? plot.bottom - plot.top : plot.right - plot.left;
    const int half = (std::max)(static_cast<int>(std::lround(crossSize * (std::clamp)(state.boxWidth, .1, .9) * .5)), 1);
    const int cap = (std::max)(static_cast<int>(std::lround(half * state.boxWhiskerCapSize / .45)), 1);
    const double fade = state.animationEnabled && state.animationMode == 5 ? (std::clamp)(animationProgress, 0.0, 1.0) : 1.0;
    const BoxPlotRevealState reveal = BuildBoxPlotRevealState(
        static_cast<float>(animationProgress),
        state.animationEnabled && state.animationMode == 3);
    const HPEN borderPen = CreatePen(PS_SOLID, (std::max)(static_cast<int>(std::lround(state.boxBorderWidth * scale)), 1), PreviewBoxColor(state.boxBorderColor, fade * reveal.box * 100.0));
    const HPEN medianPen = CreatePen(PS_SOLID, (std::max)(static_cast<int>(std::lround(state.boxMedianWidth * scale)), 1), PreviewBoxColor(state.boxMedianColor, fade * reveal.median * 100.0));
    const HPEN whiskerPen = CreatePen(PS_SOLID, (std::max)(static_cast<int>(std::lround(state.boxWhiskerWidth * scale)), 1), PreviewBoxColor(state.boxWhiskerColor, fade * reveal.whiskers * 100.0));
    const HBRUSH fillBrush = CreateSolidBrush(PreviewBoxColor(state.boxFillColor, state.boxFillOpacity * fade * reveal.box));
    const int q1 = map(stats.q1), q3 = map(stats.q3), median = map(stats.median), lower = map(stats.lowerWhisker), upper = map(stats.upperWhisker);
    const HGDIOBJ oldPen = SelectObject(hdc, borderPen), oldBrush = SelectObject(hdc, fillBrush);
    if (horizontal) Rectangle(hdc, (std::min)(q1, q3), center - half, (std::max)(q1, q3) + 1, center + half + 1);
    else Rectangle(hdc, center - half, (std::min)(q1, q3), center + half + 1, (std::max)(q1, q3) + 1);
    SelectObject(hdc, medianPen);
    if (horizontal) { MoveToEx(hdc, median, center - half, nullptr); LineTo(hdc, median, center + half); }
    else { MoveToEx(hdc, center - half, median, nullptr); LineTo(hdc, center + half, median); }
    SelectObject(hdc, whiskerPen);
    if (horizontal)
    {
        MoveToEx(hdc, lower, center, nullptr); LineTo(hdc, q1, center); MoveToEx(hdc, q3, center, nullptr); LineTo(hdc, upper, center);
        MoveToEx(hdc, lower, center - cap, nullptr); LineTo(hdc, lower, center + cap); MoveToEx(hdc, upper, center - cap, nullptr); LineTo(hdc, upper, center + cap);
    }
    else
    {
        MoveToEx(hdc, center, q1, nullptr); LineTo(hdc, center, lower); MoveToEx(hdc, center, q3, nullptr); LineTo(hdc, center, upper);
        MoveToEx(hdc, center - cap, lower, nullptr); LineTo(hdc, center + cap, lower); MoveToEx(hdc, center - cap, upper, nullptr); LineTo(hdc, center + cap, upper);
    }
    SelectObject(hdc, oldBrush); SelectObject(hdc, oldPen);
    DeleteObject(fillBrush); DeleteObject(whiskerPen); DeleteObject(medianPen); DeleteObject(borderPen);
}

COLORREF PreviewStateColor(uint32_t color, double opacity)
{
    return BlendColorWithBackground(
        static_cast<COLORREF>(ColorCodec::InternalRgbToColorRef(color)),
        RGB(255, 255, 255), opacity);
}

void DrawCrossVisualTransitionFrame(HDC hdc, const RECT& plot,
    const Workflow::CrossVisualTransitionFrame& frame, double renderAlpha)
{
    if (!frame.valid) return;
    const int savedDc = SaveDC(hdc);
    if (savedDc != 0)
        IntersectClipRect(hdc, plot.left, plot.top, plot.right, plot.bottom);
    const double width = static_cast<double>(plot.right - plot.left);
    const double height = static_cast<double>(plot.bottom - plot.top);
    for (const auto& element : frame.elements)
    {
        if (element.points.empty()) continue;
        std::vector<POINT> points;
        points.reserve(element.points.size());
        for (const auto point : element.points)
            points.push_back({
                static_cast<LONG>(std::lround(plot.left + point.x * width)),
                static_cast<LONG>(std::lround(plot.top + point.y * height))});
        const double opacity = (std::clamp)(element.opacity * renderAlpha,
            0.0, 1.0) * 100.0;
        const COLORREF color = PreviewStateColor(element.color, opacity);
        if (element.closed && points.size() >= 3)
        {
            const HBRUSH brush = CreateSolidBrush(color);
            const HPEN pen = CreatePen(PS_SOLID, 1, color);
            const HGDIOBJ oldBrush = SelectObject(hdc, brush);
            const HGDIOBJ oldPen = SelectObject(hdc, pen);
            Polygon(hdc, points.data(), static_cast<int>(points.size()));
            SelectObject(hdc, oldPen);
            SelectObject(hdc, oldBrush);
            DeleteObject(pen);
            DeleteObject(brush);
        }
        else if (points.size() >= 2)
        {
            const HPEN pen = CreatePen(PS_SOLID, 2, color);
            const HGDIOBJ oldPen = SelectObject(hdc, pen);
            Polyline(hdc, points.data(), static_cast<int>(points.size()));
            SelectObject(hdc, oldPen);
            DeleteObject(pen);
        }
        else
        {
            const HBRUSH brush = CreateSolidBrush(color);
            const HGDIOBJ oldBrush = SelectObject(hdc, brush);
            const HGDIOBJ oldPen = SelectObject(hdc, GetStockObject(NULL_PEN));
            const POINT point = points.front();
            Ellipse(hdc, point.x - 4, point.y - 4, point.x + 5, point.y + 5);
            SelectObject(hdc, oldPen);
            SelectObject(hdc, oldBrush);
            DeleteObject(brush);
        }
    }
    if (savedDc != 0) RestoreDC(hdc, savedDc);
}

void DrawPreviewMeanDifferenceArea(HDC hdc, const RECT& plot,
    const std::vector<Animation::AnimatedLinePoint>& animatedPoints,
    const EditorState& state, float mean, int meanY, double overlayAlpha)
{
    MeanDifferenceAreaStyle style;
    style.enabled = ShouldEnableMeanDifferenceAreaFill(
        state.meanDifferenceAreaFillEnabled != 0,
        state.aboveBelowMeanEnabled != 0,
        state.colorRule.mode,
        std::isfinite(mean));
    style.opacity = static_cast<float>(state.meanAreaOpacity / 100.0);
    if (!CanDrawMeanDifferenceArea(style) || animatedPoints.size() < 2)
    {
        return;
    }

    std::vector<MeanValuePoint> meanPoints;
    meanPoints.reserve(animatedPoints.size());
    for (const Animation::AnimatedLinePoint& point : animatedPoints)
    {
        meanPoints.push_back({ point.x, point.y, point.value });
    }

    const int savedDc = SaveDC(hdc);
    IntersectClipRect(hdc, plot.left, plot.top, plot.right, plot.bottom);
    for (const MeanDifferenceRegion& region : BuildMeanDifferenceRegions(meanPoints, mean, static_cast<float>(meanY)))
    {
        const std::vector<AreaPoint> clipped = ClipAreaPolygonToRect(region.polygon,
            static_cast<float>(plot.left), static_cast<float>(plot.top), static_cast<float>(plot.right), static_cast<float>(plot.bottom));
        if (clipped.size() < 3)
        {
            continue;
        }

        std::vector<POINT> polygon;
        polygon.reserve(clipped.size());
        for (const AreaPoint& point : clipped)
        {
            polygon.push_back({ static_cast<LONG>(std::lround(point.x)), static_cast<LONG>(std::lround(point.y)) });
        }
        const uint32_t color = region.side == MeanSide::Above ? state.aboveMeanColor : state.belowMeanColor;
        const HBRUSH brush = CreateSolidBrush(PreviewStateColor(color, style.opacity * 100.0 * overlayAlpha));
        const HGDIOBJ oldBrush = SelectObject(hdc, brush);
        const HGDIOBJ oldPen = SelectObject(hdc, GetStockObject(NULL_PEN));
        Polygon(hdc, polygon.data(), static_cast<int>(polygon.size()));
        SelectObject(hdc, oldPen);
        SelectObject(hdc, oldBrush);
        DeleteObject(brush);
    }
    RestoreDC(hdc, savedDc);
}

void DrawPreviewStyledLine(HDC hdc, int style, int x0, int y0, int x1, int y1, int width, COLORREF color)
{
    const auto drawSolidSegment = [&](float from, float to, float dx, float dy)
    {
        const HPEN pen = CreatePen(PS_SOLID, (std::max)(width, 1), color);
        const HGDIOBJ oldPen = SelectObject(hdc, pen);
        MoveToEx(hdc, static_cast<int>(std::lround(x0 + dx * from)), static_cast<int>(std::lround(y0 + dy * from)), nullptr);
        LineTo(hdc, static_cast<int>(std::lround(x0 + dx * to)), static_cast<int>(std::lround(y0 + dy * to)));
        SelectObject(hdc, oldPen); DeleteObject(pen);
    };
    const float deltaX = static_cast<float>(x1 - x0), deltaY = static_cast<float>(y1 - y0);
    const float length = std::sqrt(deltaX * deltaX + deltaY * deltaY);
    if (length <= 1.0e-5f) return;
    const float dx = deltaX / length, dy = deltaY / length;
    if (style == 0) { drawSolidSegment(0.0f, length, dx, dy); return; }
    // Match the formal DrawLineByStyle cadence.  This explicit segment path
    // avoids GDI converting wide PS_DASH/PS_DOT pens back to solid pens.
    const float markLength = style == 1 ? 6.0f : 1.0f;
    const float gapLength = style == 1 ? 4.0f : 4.0f;
    for (float position = 0.0f; position < length; position += markLength + gapLength)
        drawSolidSegment(position, (std::min)(position + markLength, length), dx, dy);
}

void DrawPreviewStandardDeviationBandFill(HDC hdc, const RECT& plot,
    const EditorState& state, const StandardDeviationBandGeometry& geometry,
    double overlayAlpha)
{
    StandardDeviationBandStyle style;
    style.enabled = IsStandardDeviationBandApplicableToChart(state.chartType) &&
        state.sdBandEnabled != 0;
    style.opacity = NormalizeStandardDeviationBandOpacity(state.sdBandOpacity);
    if (!ShouldDrawStandardDeviationBandFill(style, geometry.valid,
            geometry.valid) || geometry.fillPolygon.size() < 3 ||
        std::abs(geometry.upperY - geometry.lowerY) <= 1.0e-5f)
    {
        return;
    }

    std::vector<POINT> screenPolygon;
    screenPolygon.reserve(geometry.fillPolygon.size());
    for (const AreaPoint& point : geometry.fillPolygon)
        screenPolygon.push_back({ static_cast<LONG>(std::lround(point.x)), static_cast<LONG>(std::lround(point.y)) });

    const int savedDc = SaveDC(hdc);
    IntersectClipRect(hdc, plot.left, plot.top, plot.right, plot.bottom);
    const HBRUSH brush = CreateSolidBrush(PreviewStateColor(state.sdBandColor,
        state.sdBandOpacity * overlayAlpha));
    const HGDIOBJ oldBrush = SelectObject(hdc, brush);
    const HGDIOBJ oldPen = SelectObject(hdc, GetStockObject(NULL_PEN));
    Polygon(hdc, screenPolygon.data(), static_cast<int>(screenPolygon.size()));
    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(brush);
    RestoreDC(hdc, savedDc);
}

void DrawPreviewStandardDeviationBoundaries(HDC hdc,
    const EditorState& state, const StandardDeviationBandGeometry& geometry,
    const StatisticalInterval& interval,
    double scale, double overlayAlpha)
{
    StandardDeviationBandStyle style;
    style.enabled = IsStandardDeviationBandApplicableToChart(state.chartType) &&
        state.sdBandEnabled != 0;
    style.boundaryLinesEnabled = state.sdBoundaryLinesEnabled != 0;
    if (!ShouldDrawStandardDeviationBandBoundaries(style, geometry.valid,
            geometry.valid))
    {
        return;
    }

    const int width = (std::max)(static_cast<int>(std::lround(state.sdBoundaryLineWidth * scale)), 1);
    const COLORREF color = PreviewStateColor(state.sdBoundaryLineColor, overlayAlpha * 100.0);
    const auto drawBoundary = [&](float y, bool visible)
    {
        if (!visible) return;
        DrawPreviewStyledLine(hdc, state.sdBoundaryLineStyle,
            static_cast<int>(std::lround(geometry.left)), static_cast<int>(std::lround(y)),
            static_cast<int>(std::lround(geometry.right)), static_cast<int>(std::lround(y)), width, color);
    };

    drawBoundary(geometry.upperY, geometry.upperBoundaryVisible);
    if (std::abs(interval.upper - interval.lower) > 1.0e-9)
        drawBoundary(geometry.lowerY, geometry.lowerBoundaryVisible);
}

#ifdef _DEBUG
void ReportPreviewVectorContractFailure(const wchar_t* reason,
    const EditorState& state, size_t rawCount, size_t displayCount,
    size_t sourceCount, size_t styleCount, size_t offendingIndex)
{
    wchar_t diagnostic[512]{};
    swprintf_s(diagnostic,
        L"[PR31_C2_PREVIEW_CONTRACT] reason=%ls raw=%zu display=%zu "
        L"sourceIndices=%zu styles=%zu colors=%zu opacities=%zu "
        L"offending=%zu valueMode=%d opacityMode=%u chartType=%d\n",
        reason, rawCount, displayCount, sourceCount, styleCount, styleCount,
        styleCount, offendingIndex, DataTransform::ValueModeToHostValue(
            state.valueMode), static_cast<unsigned>(state.opacityRule.mode),
        state.chartType);
    OutputDebugStringW(diagnostic);
}
#endif

std::optional<DataModel::DataSeries> BuildCurrentDisplayDataSeries(const EditorState& state)
{
    std::vector<double> yValues;
    yValues.reserve(state.data.size());
    for (const EditorDataPoint& point : state.data) yValues.push_back(point.value);
    std::optional<DataModel::DataSeries> rawSeries;
    const bool xyChart = state.chartType == 1 || state.chartType == 2;
    if (xyChart && state.xData.mode == XData::Mode::Explicit &&
        XData::ValidateActiveValues(state.xData, state.data.size()))
        rawSeries = DataModel::BuildXYDataSeries(
            std::span<const double>(state.xData.values.data(), state.data.size()), yValues);
    if (!rawSeries) rawSeries = DataModel::BuildOrdinalDataSeries(yValues);
    if (!rawSeries) return std::nullopt;
    const DataTransform::DataTransformResult transformed =
        DataTransform::BuildDisplayDataSeries(*rawSeries, state.valueMode, state.chartType);
    if (!transformed.valid) return std::nullopt;
    return transformed.series;
}

CurveResult BuildPreviewCurve(const EditorState& state,
    const DataModel::DataSeries& series)
{
    CurveRequest request;
    request.sampleCount = 128;
    request.fitMode = state.curveFitMode == 1 ? CurveFitMode::Manual :
        CurveFitMode::Automatic;
    request.manualCoefficients.assign(std::begin(state.manualCurveCoefficients),
        std::end(state.manualCurveCoefficients));
    switch (state.curveModel)
    {
    case 1: request.source = CurveSourceKind::DataFit;
        request.model = CurveModelKind::Linear; break;
    case 2: request.source = CurveSourceKind::DataFit;
        request.model = CurveModelKind::Polynomial;
        request.polynomialDegree = state.polynomialDegree; break;
    case 3: request.source = CurveSourceKind::Smoothing;
        request.model = CurveModelKind::MovingAverage;
        request.movingAverageWindow = state.movingAverageWindow >= 2
            ? static_cast<std::size_t>(state.movingAverageWindow) : 0u; break;
    default: request.model = CurveModelKind::None; break;
    }
    return BuildCurveLayer(series, request);
}

void DrawPreviewCurve(HDC hdc, const RECT& plot, const EditorState& state,
    const DataModel::XPlotLayout& xLayout, float minimumValue,
    float maximumValue, const CurveResult& curve, double scale,
    double overlayAlpha)
{
    if (!curve.valid || curve.sampledPoints.size() < 2 || !xLayout.valid ||
        !xLayout.domain.valid || !(xLayout.domain.maximum > xLayout.domain.minimum)) return;
    const auto mapX = [&](double x)
    {
        return xLayout.dataLeft + (x - xLayout.domain.minimum) /
            (xLayout.domain.maximum - xLayout.domain.minimum) *
            (xLayout.dataRight - xLayout.dataLeft);
    };
    const auto mapY = [&](double y)
    {
        return plot.bottom - (plot.bottom - plot.top) *
            (y - minimumValue) / (maximumValue - minimumValue);
    };
    const PlotArea previewPlot{static_cast<float>(plot.left),
        static_cast<float>(plot.top), static_cast<float>(plot.right - plot.left),
        static_cast<float>(plot.bottom - plot.top)};
    const int width = (std::max)(static_cast<int>(std::lround(
        state.curveWidth * scale)), 1);
    const COLORREF color = PreviewStateColor(state.curveColor,
        state.curveOpacity * overlayAlpha);
    for (std::size_t index = 1; index < curve.sampledPoints.size(); ++index)
    {
        float x0 = static_cast<float>(mapX(curve.sampledPoints[index - 1].x));
        float y0 = static_cast<float>(mapY(curve.sampledPoints[index - 1].y));
        float x1 = static_cast<float>(mapX(curve.sampledPoints[index].x));
        float y1 = static_cast<float>(mapY(curve.sampledPoints[index].y));
        if (!std::isfinite(x0) || !std::isfinite(y0) || !std::isfinite(x1) ||
            !std::isfinite(y1) ||
            !ClipLineSegmentToPlotArea(previewPlot, x0, y0, x1, y1)) continue;
        DrawPreviewStyledLine(hdc, 0, static_cast<int>(std::lround(x0)),
            static_cast<int>(std::lround(y0)), static_cast<int>(std::lround(x1)),
            static_cast<int>(std::lround(y1)), width, color);
    }
}

void DrawPreviewCurveInfo(HDC hdc, const RECT& plot, const EditorState& state,
    const CurveResult& curve, double scale, double overlayAlpha)
{
    CurveModelInfoOptions options;
    options.showEquation = state.showCurveEquation != 0;
    options.showRSquared = state.showCurveRSquared != 0;
    options.showAdjustedRSquared = state.showAdjustedCurveRSquared != 0;
    options.position = static_cast<CurveModelInfoPosition>(state.curveInfoPosition);
    options.fontSize = static_cast<float>(state.curveInfoSize);
    const auto lines = BuildCurveModelInfoLines(curve, options);
    if (lines.empty()) return;
    std::wstring text;
    for (std::size_t index = 0; index < lines.size(); ++index)
    { if (index != 0) text += L'\n'; text += lines[index]; }
    const int fontHeight = -(std::max)(static_cast<int>(std::lround(
        state.curveInfoSize * scale)), 8);
    const HFONT font = CreateFontW(fontHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE,
        FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    const HGDIOBJ oldFont = SelectObject(hdc, font);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, PreviewStateColor(state.curveColor, 100.0 * overlayAlpha));
    RECT textRect = plot;
    const int padding = (std::max)(static_cast<int>(std::lround(8.0 * scale)), 4);
    InflateRect(&textRect, -padding, -padding);
    UINT flags = DT_NOPREFIX | DT_WORDBREAK;
    if (options.position == CurveModelInfoPosition::TopRight ||
        options.position == CurveModelInfoPosition::BottomRight) flags |= DT_RIGHT;
    else flags |= DT_LEFT;
    if (options.position == CurveModelInfoPosition::BottomLeft ||
        options.position == CurveModelInfoPosition::BottomRight) flags |= DT_BOTTOM;
    else flags |= DT_TOP;
    const int saved = SaveDC(hdc);
    IntersectClipRect(hdc, plot.left, plot.top, plot.right, plot.bottom);
    DrawTextW(hdc, text.c_str(), static_cast<int>(text.size()), &textRect, flags);
    RestoreDC(hdc, saved);
    SelectObject(hdc, oldFont); DeleteObject(font);
}

void DrawPreviewRegressionInfo(HDC hdc, const RECT& plot,
    const EditorState& state, const LinearRegressionResult& fit,
    double scale, double annotationAlpha)
{
    const std::vector<std::wstring> lines = BuildRegressionInfoLines(fit,
        {state.regressionFormulaEnabled != 0,
         state.regressionRSquaredEnabled != 0});
    if (lines.empty() || annotationAlpha <= 0.0) return;
    std::wstring text;
    for (std::size_t index = 0; index < lines.size(); ++index)
    {
        if (index != 0) text += L'\n';
        text += lines[index];
    }
    const int fontHeight = -(std::max)(static_cast<int>(std::lround(
        13.0 * scale)), 8);
    const HFONT font = CreateFontW(fontHeight, 0, 0, 0, FW_NORMAL, FALSE,
        FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    const HGDIOBJ oldFont = SelectObject(hdc, font);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, PreviewStateColor(state.regressionColor,
        annotationAlpha * 100.0));
    RECT textRect = plot;
    const int padding = (std::max)(static_cast<int>(std::lround(8.0 * scale)), 4);
    InflateRect(&textRect, -padding, -padding);
    const int saved = SaveDC(hdc);
    IntersectClipRect(hdc, plot.left, plot.top, plot.right, plot.bottom);
    DrawTextW(hdc, text.c_str(), static_cast<int>(text.size()), &textRect,
        DT_NOPREFIX | DT_LEFT | DT_TOP | DT_WORDBREAK);
    RestoreDC(hdc, saved);
    SelectObject(hdc, oldFont);
    DeleteObject(font);
}

void DrawPreviewFunction(HDC hdc, const RECT& plot, const EditorState& state,
    const CartesianNumericMapper& mapper,
    const FunctionRuntimeResult& runtime, double scale,
    double overlayAlpha, const Animation::RenderState& renderState)
{
    if (runtime.status != FunctionRuntimeStatus::Ready) return;
    if (!mapper.IsValid())
    {
        if (state.showAsymptotes && !runtime.sample.geometry.asymptotes.empty())
        {
            const FunctionAsymptoteViewport invalidViewport{
                static_cast<double>(plot.left), static_cast<double>(plot.top),
                static_cast<double>(plot.right), static_cast<double>(plot.bottom),
                mapper.x.minimum, mapper.x.maximum,
                mapper.plot.left, mapper.plot.right,
                mapper.y.minimum, mapper.y.maximum};
            const auto rejected = BuildFunctionAsymptoteRenderGeometry(
                runtime.sample.geometry, invalidViewport, 6.0, 4.0);
            ReportFunctionAsymptoteRenderFailure(L"Preview",
                state.functionExpression, state.functionXMin,
                state.functionXMax, invalidViewport, rejected);
        }
        return;
    }
    const PlotArea previewPlot{static_cast<float>(plot.left), static_cast<float>(plot.top),
        static_cast<float>(plot.right - plot.left), static_cast<float>(plot.bottom - plot.top)};
    const int functionWidth = (std::max)(static_cast<int>(std::lround(
        state.functionWidth * scale)), 1);
    const COLORREF functionColor = PreviewStateColor(state.functionColor,
        state.functionOpacity * overlayAlpha);
    const auto drawClipped = [&](double x0Value, double y0Value, double x1Value,
        double y1Value, int width, COLORREF color)
    {
        const auto mappedX0 = mapper.MapX(x0Value);
        const auto mappedY0 = mapper.MapY(y0Value);
        const auto mappedX1 = mapper.MapX(x1Value);
        const auto mappedY1 = mapper.MapY(y1Value);
        if (!mappedX0 || !mappedY0 || !mappedX1 || !mappedY1) return;
        float x0 = static_cast<float>(*mappedX0);
        float y0 = static_cast<float>(*mappedY0);
        float x1 = static_cast<float>(*mappedX1);
        float y1 = static_cast<float>(*mappedY1);
        if (!std::isfinite(x0) || !std::isfinite(y0) || !std::isfinite(x1) ||
            !std::isfinite(y1) || !ClipLineSegmentToPlotArea(previewPlot, x0, y0, x1, y1)) return;
        const HPEN pen = CreatePen(PS_SOLID, width, color);
        const HGDIOBJ old = SelectObject(hdc, pen);
        MoveToEx(hdc, static_cast<int>(std::lround(x0)), static_cast<int>(std::lround(y0)), nullptr);
        LineTo(hdc, static_cast<int>(std::lround(x1)), static_cast<int>(std::lround(y1)));
        SelectObject(hdc, old); DeleteObject(pen);
    };
    const FunctionAsymptoteStyle previewAsymptoteStyle{
        state.showAsymptotes != 0, state.asymptoteColor,
        state.asymptoteWidth, state.asymptoteOpacity};
    if (ShouldDrawFunctionAsymptotes(previewAsymptoteStyle,
        runtime.sample.geometry))
    {
        const int asymptoteWidth = (std::max)(static_cast<int>(std::lround(
            state.asymptoteWidth * scale)), 1);
        const COLORREF asymptoteColor = PreviewStateColor(state.asymptoteColor,
            ComposeFunctionAsymptoteAlpha(state.asymptoteOpacity,
                overlayAlpha) * 100.0);
        const double dashLength = (std::max)(6.0 * scale, 2.0);
        const double gapLength = (std::max)(4.0 * scale, 1.0);
        const FunctionAsymptoteViewport viewport{
            static_cast<double>(plot.left), static_cast<double>(plot.top),
            static_cast<double>(plot.right), static_cast<double>(plot.bottom),
            mapper.x.minimum, mapper.x.maximum,
            mapper.plot.left, mapper.plot.right,
            mapper.y.minimum, mapper.y.maximum};
        const auto renderGeometry = BuildFunctionAsymptoteRenderGeometry(
            runtime.sample.geometry, viewport, dashLength, gapLength);
        const HPEN pen = CreatePen(PS_SOLID, asymptoteWidth, asymptoteColor);
        const HGDIOBJ old = SelectObject(hdc, pen);
        const int saved = SaveDC(hdc);
        IntersectClipRect(hdc, plot.left, plot.top, plot.right, plot.bottom);
        for (const auto& item : renderGeometry.items)
        {
            for (const auto& dash : item.dashes)
            { MoveToEx(hdc, static_cast<int>(std::lround(dash.start.x)),
                static_cast<int>(std::lround(dash.start.y)), nullptr);
              LineTo(hdc, static_cast<int>(std::lround(dash.end.x)),
                static_cast<int>(std::lround(dash.end.y))); }
        }
        RestoreDC(hdc, saved); SelectObject(hdc, old); DeleteObject(pen);
        ReportFunctionAsymptoteRenderFailure(L"Preview",
            state.functionInputMode == FunctionInputMode::Expression ?
                std::wstring_view(state.functionExpression) :
                state.functionInputMode == FunctionInputMode::Piecewise ?
                    std::wstring_view(L"<piecewise>") :
                    std::wstring_view(L"<relation-system>"),
            state.functionXMin, state.functionXMax, viewport, renderGeometry);
    }
    const auto visibleGeometry = BuildAnimatedFunctionCurveGeometry(
        runtime.sample.geometry, renderState);
    for (const auto& segment : visibleGeometry.segments)
        for (std::size_t index = 1; index < segment.points.size(); ++index)
            drawClipped(segment.points[index - 1].x, segment.points[index - 1].y,
                segment.points[index].x, segment.points[index].y,
                functionWidth, functionColor);
    for (const auto& special : runtime.specialPoints)
    {
        const auto x = mapper.MapX(special.point.x);
        const auto y = mapper.MapY(special.point.y);
        if (!x || !y || *x < plot.left || *x > plot.right ||
            *y < plot.top || *y > plot.bottom) continue;
        const int radius = (std::max)(static_cast<int>(std::lround(4.0 * scale)), 3);
        const HPEN pen = CreatePen(PS_SOLID, (std::max)(functionWidth, 1),
            functionColor);
        const HBRUSH brush = special.presentation ==
            Mathematics::SpecialPointPresentation::Closed ?
            CreateSolidBrush(functionColor) : CreateSolidBrush(
                g_theme.backgroundColor);
        const HGDIOBJ oldPen = SelectObject(hdc, pen);
        const HGDIOBJ oldBrush = SelectObject(hdc, brush);
        Ellipse(hdc, static_cast<int>(std::lround(*x)) - radius,
            static_cast<int>(std::lround(*y)) - radius,
            static_cast<int>(std::lround(*x)) + radius + 1,
            static_cast<int>(std::lround(*y)) + radius + 1);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);
    }
}

void DrawPreviewFunctionIntegral(HDC hdc, const RECT& plot,
    const EditorState& state, const CartesianNumericMapper& mapper,
    const MathematicalAnalysisState& analysis,
    const MathematicalAnalysisResult& result, double overlayAlpha)
{
    if (!analysis.integralEnabled || !result.integralValid ||
        result.integralSamples.size() < 2 || !mapper.IsValid()) return;
    std::vector<POINT> polygon;
    polygon.reserve(result.integralSamples.size() + 2);
    const auto baseline = mapper.MapY(0.0);
    const auto firstX = mapper.MapX(result.integralSamples.front().x);
    const auto lastX = mapper.MapX(result.integralSamples.back().x);
    if (!baseline || !firstX || !lastX) return;
    polygon.push_back({static_cast<LONG>(std::lround(*firstX)),
        static_cast<LONG>(std::lround(*baseline))});
    for (const auto& sample : result.integralSamples)
    {
        const auto x = mapper.MapX(sample.x);
        const auto y = mapper.MapY(sample.y);
        if (!x || !y) return;
        polygon.push_back({static_cast<LONG>(std::lround(*x)),
            static_cast<LONG>(std::lround(*y))});
    }
    polygon.push_back({static_cast<LONG>(std::lround(*lastX)),
        static_cast<LONG>(std::lround(*baseline))});
    const int saved = SaveDC(hdc);
    IntersectClipRect(hdc, plot.left, plot.top, plot.right, plot.bottom);
    const HBRUSH brush = CreateSolidBrush(PreviewStateColor(
        state.functionColor, 24.0 * overlayAlpha));
    const HGDIOBJ oldBrush = SelectObject(hdc, brush);
    const HGDIOBJ oldPen = SelectObject(hdc, GetStockObject(NULL_PEN));
    Polygon(hdc, polygon.data(), static_cast<int>(polygon.size()));
    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(brush);
    RestoreDC(hdc, saved);
}

void DrawPreviewFunctionAnalysisAnnotations(HDC hdc, const RECT& plot,
    const CartesianNumericMapper& mapper,
    const MathematicalAnalysisState& analysis,
    const Mathematics::RelationPointAnalysis& result, double scale,
    double overlayAlpha)
{
    if (!mapper.IsValid() || !result.pointDefined) return;
    const int saved = SaveDC(hdc);
    IntersectClipRect(hdc, plot.left, plot.top, plot.right, plot.bottom);
    if (analysis.tangentEnabled && result.tangent.kind !=
        Mathematics::TangentKind::None)
    {
        const double xSpan = mapper.x.maximum - mapper.x.minimum;
        const double ySpan = mapper.y.maximum - mapper.y.minimum;
        const double directionMagnitude = (std::max)(
            std::abs(result.tangent.directionX) / (std::max)(xSpan, 1.0e-12),
            std::abs(result.tangent.directionY) / (std::max)(ySpan, 1.0e-12));
        const double extent = directionMagnitude > 0.0 ?
            2.0 / directionMagnitude : 0.0;
        const double x0Value = result.tangent.pointX -
            result.tangent.directionX * extent;
        const double x1Value = result.tangent.pointX +
            result.tangent.directionX * extent;
        const double y0Value = result.tangent.pointY -
            result.tangent.directionY * extent;
        const double y1Value = result.tangent.pointY +
            result.tangent.directionY * extent;
        const auto x0 = mapper.MapX(x0Value);
        const auto x1 = mapper.MapX(x1Value);
        const auto y0 = mapper.MapY(y0Value);
        const auto y1 = mapper.MapY(y1Value);
        if (x0 && x1 && y0 && y1)
        {
            float left = static_cast<float>(*x0);
            float top = static_cast<float>(*y0);
            float right = static_cast<float>(*x1);
            float bottom = static_cast<float>(*y1);
            const PlotArea previewPlot{static_cast<float>(plot.left),
                static_cast<float>(plot.top),
                static_cast<float>(plot.right - plot.left),
                static_cast<float>(plot.bottom - plot.top)};
            if (ClipLineSegmentToPlotArea(previewPlot, left, top, right, bottom))
            {
                const HPEN pen = CreatePen(PS_DASH,
                    (std::max)(static_cast<int>(std::lround(scale)), 1),
                    PreviewStateColor(0x00E67E22, 100.0 * overlayAlpha));
                const HGDIOBJ old = SelectObject(hdc, pen);
                MoveToEx(hdc, static_cast<int>(std::lround(left)),
                    static_cast<int>(std::lround(top)), nullptr);
                LineTo(hdc, static_cast<int>(std::lround(right)),
                    static_cast<int>(std::lround(bottom)));
                SelectObject(hdc, old);
                DeleteObject(pen);
            }
        }
    }
    if (analysis.pointEnabled)
    {
        const auto x = mapper.MapX(result.pointX);
        const auto y = mapper.MapY(result.pointY);
        if (x && y)
        {
            const int radius = (std::max)(static_cast<int>(
                std::lround(5.0 * scale)), 3);
            const HBRUSH brush = CreateSolidBrush(PreviewStateColor(
                0x00F39C12, 100.0 * overlayAlpha));
            const HGDIOBJ oldBrush = SelectObject(hdc, brush);
            const HGDIOBJ oldPen = SelectObject(hdc, GetStockObject(NULL_PEN));
            Ellipse(hdc, static_cast<int>(std::lround(*x)) - radius,
                static_cast<int>(std::lround(*y)) - radius,
                static_cast<int>(std::lround(*x)) + radius + 1,
                static_cast<int>(std::lround(*y)) + radius + 1);
            SelectObject(hdc, oldPen);
            SelectObject(hdc, oldBrush);
            DeleteObject(brush);
        }
    }
    RestoreDC(hdc, saved);
}

void DrawPreviewBackgroundImage(HDC hdc, const RECT& target,
    const EditorState& state, double globalAlpha)
{
    const BackgroundImageRequestState request{state.backgroundImageEnabled != 0,
        state.backgroundImagePath, state.backgroundImageOpacity};
    if (!ShouldRequestBackgroundImageResource(request)) return;
    const auto image = GetSharedImageResourceCache().Resolve(state.backgroundImagePath);
    if (!ShouldDrawBackgroundImage(request, image.get())) return;
    const ImagePlacement placement = CalculateImagePlacement(image->width, image->height,
        {static_cast<double>(target.left), static_cast<double>(target.top),
         static_cast<double>(target.right), static_cast<double>(target.bottom)},
        state.backgroundImageFitMode, BackgroundImageAlignment::Center,
        state.backgroundImageScale);
    const double alpha = ComposeBackgroundImageAlpha(state.backgroundImageOpacity,
        globalAlpha);
    if (!placement.valid || alpha <= 0) return;

    BITMAPINFO bitmap{}; bitmap.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmap.bmiHeader.biWidth = static_cast<LONG>(image->width);
    bitmap.bmiHeader.biHeight = -static_cast<LONG>(image->height);
    bitmap.bmiHeader.biPlanes = 1; bitmap.bmiHeader.biBitCount = 32;
    bitmap.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP dib = CreateDIBSection(hdc, &bitmap, DIB_RGB_COLORS, &bits, nullptr, 0);
    HDC memory = dib ? CreateCompatibleDC(hdc) : nullptr;
    if (!dib || !memory || !bits)
    { if (memory) DeleteDC(memory); if (dib) DeleteObject(dib); return; }
    auto* destination = static_cast<std::uint8_t*>(bits);
    for (size_t index = 0; index < static_cast<size_t>(image->width) * image->height; ++index)
    {
        const std::uint8_t red = image->pixels[index * 4];
        const std::uint8_t green = image->pixels[index * 4 + 1];
        const std::uint8_t blue = image->pixels[index * 4 + 2];
        const std::uint8_t pixelAlpha = image->pixels[index * 4 + 3];
        destination[index * 4] = static_cast<std::uint8_t>(blue * pixelAlpha / 255);
        destination[index * 4 + 1] = static_cast<std::uint8_t>(green * pixelAlpha / 255);
        destination[index * 4 + 2] = static_cast<std::uint8_t>(red * pixelAlpha / 255);
        destination[index * 4 + 3] = pixelAlpha;
    }
    const HGDIOBJ old = SelectObject(memory, dib);
    const int dx = static_cast<int>(std::lround(placement.destination.left));
    const int dy = static_cast<int>(std::lround(placement.destination.top));
    const int dw = (std::max)(static_cast<int>(std::lround(placement.destination.Width())), 1);
    const int dh = (std::max)(static_cast<int>(std::lround(placement.destination.Height())), 1);
    const int sx = static_cast<int>(std::floor(placement.source.left));
    const int sy = static_cast<int>(std::floor(placement.source.top));
    const int sw = (std::max)(static_cast<int>(std::ceil(placement.source.Width())), 1);
    const int sh = (std::max)(static_cast<int>(std::ceil(placement.source.Height())), 1);
    BLENDFUNCTION blend{AC_SRC_OVER, 0,
        static_cast<BYTE>(std::lround(alpha * 255.0)), AC_SRC_ALPHA};
    AlphaBlend(hdc, dx, dy, dw, dh, memory, sx, sy, sw, sh, blend);
    SelectObject(memory, old); DeleteDC(memory); DeleteObject(dib);
}

void DrawPreviewHeatmap(HDC hdc, const RECT& outer, const EditorState& state,
    const Animation::RenderState& renderState, double scale)
{
    const auto materialized = MaterializeEditorHeatmap(state);
    if (!materialized.valid) return;
    const MatrixData& matrix = materialized.matrix;
    if (!matrix.IsValid()) return;
    const PlotArea outerPlot{static_cast<float>(outer.left), static_cast<float>(outer.top),
        static_cast<float>(outer.right - outer.left), static_cast<float>(outer.bottom - outer.top)};
    const float labelSize = static_cast<float>((std::max)(state.heatmapValueLabelSize * scale, 8.0));
    const HeatmapPresentationLayout layout = BuildHeatmapPresentationLayout(outerPlot,
        state.heatmapCategoryLabelsEnabled != 0, state.heatmapLegendEnabled != 0,
        72.0f * static_cast<float>(scale), labelSize + 4.0f, labelSize + 4.0f);
    if (!layout.valid) return;
    const auto cells = BuildHeatmapCells(matrix, layout.cellPlot,
        Colors::FromInt(static_cast<int>(state.heatmapLowColor)),
        Colors::FromInt(static_cast<int>(state.heatmapHighColor)),
        state.heatmapCellSpacing * scale);
    const auto reveal = BuildHeatmapRevealState(cells, renderState.progress,
        static_cast<HeatmapRevealPattern>(state.heatmapRevealPattern),
        static_cast<HeatmapRevealTiming>(state.heatmapRevealTiming),
        static_cast<HeatmapLabelTiming>(state.heatmapLabelTiming));
    const double annotationAlpha = Animation::ComposeSemanticLayerAlpha(
        1.0f, renderState, Animation::SemanticLayer::Annotation);
    const double regionProgress = Animation::CalculateSemanticLayerProgress(
        renderState, Animation::SemanticLayer::Region);
    const auto toColor = [&](const Color& color, double alpha) {
        const double effective = (std::clamp)(alpha * renderState.alpha, 0.0, 1.0);
        const auto channel = [&](float value) { return static_cast<BYTE>(std::lround(
            255.0 - (255.0 - value * 255.0) * effective)); };
        return RGB(channel(color.r), channel(color.g), channel(color.b));
    };
    const HFONT font = CreateFontW(-static_cast<int>(std::lround(labelSize)), 0, 0, 0,
        FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    const HGDIOBJ oldFont = SelectObject(hdc, font);
    SetBkMode(hdc, TRANSPARENT);
    for (size_t index = 0; index < cells.size(); ++index)
    {
        const float alpha = index < reveal.cellAlpha.size() ? reveal.cellAlpha[index] : 0.0f;
        if (alpha <= 0) continue;
        const auto& cell = cells[index];
        RECT bounds{static_cast<LONG>(std::lround(cell.bounds.x)),
            static_cast<LONG>(std::lround(cell.bounds.y)),
            static_cast<LONG>(std::lround(cell.bounds.x + cell.bounds.width)),
            static_cast<LONG>(std::lround(cell.bounds.y + cell.bounds.height))};
        const HBRUSH brush = CreateSolidBrush(toColor(cell.color, alpha));
        FillRect(hdc, &bounds, brush); DeleteObject(brush);
        const float labelAlpha = index < reveal.labelAlpha.size() ? reveal.labelAlpha[index] : 0.0f;
        if (state.heatmapValueLabelsEnabled && labelAlpha > 0)
        {
            const std::wstring label = FormatHeatmapValue(cell.value);
            SIZE measured{}; GetTextExtentPoint32W(hdc, label.c_str(),
                static_cast<int>(label.size()), &measured);
            if (CanFitHeatmapCellLabel(cell.bounds, static_cast<float>(measured.cx),
                    static_cast<float>(measured.cy)))
            {
                SetTextColor(hdc, PreviewStateColor(state.heatmapValueLabelColor,
                    100.0 * labelAlpha * renderState.alpha));
                DrawTextW(hdc, label.c_str(), static_cast<int>(label.size()), &bounds,
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            }
        }
    }
    if (state.heatmapCategoryLabelsEnabled)
    {
        SetTextColor(hdc, PreviewStateColor(0x282828,
            100.0 * annotationAlpha));
        const auto rows = ParseHeatmapCategoryLabels(
            SerializeHeatmapCategoryLabels(state.heatmapRowLabels), matrix.Rows(), L'R');
        const auto columns = ParseHeatmapCategoryLabels(
            SerializeHeatmapCategoryLabels(state.heatmapColumnLabels), matrix.Columns(), L'C');
        for (size_t row = 0; row < rows.size(); ++row)
        {
            const auto anchor = GetHeatmapRowLabelAnchor(layout, row, rows.size());
            RECT text{static_cast<LONG>(outer.left), static_cast<LONG>(anchor.y - labelSize),
                static_cast<LONG>(anchor.x), static_cast<LONG>(anchor.y + labelSize)};
            DrawTextW(hdc, rows[row].c_str(), static_cast<int>(rows[row].size()), &text,
                DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        }
        for (size_t column = 0; column < columns.size(); ++column)
        {
            const auto anchor = GetHeatmapColumnLabelAnchor(layout, column, columns.size());
            RECT text{static_cast<LONG>(anchor.x - layout.cellPlot.width / columns.size() / 2),
                static_cast<LONG>(outer.top),
                static_cast<LONG>(anchor.x + layout.cellPlot.width / columns.size() / 2),
                static_cast<LONG>(anchor.y)};
            DrawTextW(hdc, columns[column].c_str(), static_cast<int>(columns[column].size()),
                &text, DT_CENTER | DT_BOTTOM | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        }
    }
    if (state.heatmapLegendEnabled)
    {
        const auto legend = BuildHeatmapLegend(matrix, layout.legendBar,
            Colors::FromInt(static_cast<int>(state.heatmapLowColor)),
            Colors::FromInt(static_cast<int>(state.heatmapHighColor)));
        for (const auto& segment : legend.segments)
        {
            RECT bounds{static_cast<LONG>(std::lround(segment.bounds.x)),
                static_cast<LONG>(std::lround(segment.bounds.y)),
                static_cast<LONG>(std::lround(segment.bounds.x + segment.bounds.width)),
                static_cast<LONG>(std::lround(segment.bounds.y + segment.bounds.height))};
            const HBRUSH brush = CreateSolidBrush(toColor(segment.color,
                regionProgress));
            FillRect(hdc, &bounds, brush); DeleteObject(brush);
        }
    }
    SelectObject(hdc, oldFont); DeleteObject(font);
}

void DrawPreviewNormalDistribution(HDC hdc, const RECT& plot,
    const EditorState& state, const Animation::RenderState& renderState,
    double scale)
{
    const auto displaySeries = BuildCurrentDisplayDataSeries(state);
    if (!displaySeries) return;
    const std::vector<float> values = DataModel::ProjectYValuesToFloat(*displaySeries);
    const auto parameters = BuildNormalDistributionParameters(values,
        StandardDeviationModeFromValue(state.sdMode));
    const auto curve = BuildNormalDistributionCurve(parameters,
        kNormalDistributionDefaultSegments, state.distributionExtent);
    const PlotArea area{static_cast<float>(plot.left), static_cast<float>(plot.top),
        static_cast<float>(plot.right - plot.left), static_cast<float>(plot.bottom - plot.top)};
    const auto geometry = BuildNormalDistributionGeometry(parameters, curve, area);
    if (!geometry.valid) return;
    const auto visibility = BuildAnimatedDistributionVisibility(
        geometry.curvePoints.front().x, geometry.curvePoints.back().x,
        geometry.meanX, renderState);
    const auto visible = BuildVisibleNormalDistributionGeometry(geometry, visibility);
    if (!visible.valid) return;
    NormalDistributionStyle style;
    style.extent = state.distributionExtent; style.curveColor = state.distributionCurveColor;
    style.curveWidth = static_cast<float>(state.distributionCurveWidth);
    style.baselineEnabled = state.distributionBaselineEnabled != 0; style.baselineColor = state.distributionBaselineColor; style.baselineWidth = static_cast<float>(state.distributionBaselineWidth);
    style.meanLineEnabled = state.distributionMeanEnabled != 0; style.meanLineColor = state.distributionMeanColor; style.meanLineWidth = static_cast<float>(state.distributionMeanWidth);
    style.sigmaBoundariesEnabled = state.distributionSigmaEnabled != 0; style.sigmaBoundaryColor = state.distributionSigmaColor; style.sigmaBoundaryWidth = static_cast<float>(state.distributionSigmaWidth);
    style.intervalFillEnabled = state.distributionFillEnabled != 0; style.intervalColor = state.distributionFillColor; style.intervalOpacity = static_cast<float>(state.distributionFillOpacity);
    style.sigmaLabelsEnabled = state.distributionSigmaLabels != 0; style.percentageLabelsEnabled = state.distributionPercentageLabels != 0;
    style.percentageDisplay = static_cast<DistributionPercentageDisplayMode>(state.distributionPercentageMode);
    if (style.intervalFillEnabled) for (const auto& region : visible.intervalRegions)
    {
        if (region.polygon.size() < 3) continue;
        std::vector<POINT> points; points.reserve(region.polygon.size());
        for (const auto& p : region.polygon) points.push_back({static_cast<LONG>(std::lround(p.x)), static_cast<LONG>(std::lround(p.y))});
        const Color fill = DistributionIntervalColor(style, region, renderState.alpha);
        const uint32_t rgb = (static_cast<uint32_t>(fill.r * 255) << 16) |
            (static_cast<uint32_t>(fill.g * 255) << 8) | static_cast<uint32_t>(fill.b * 255);
        const HBRUSH brush = CreateSolidBrush(PreviewStateColor(rgb, fill.a * 100.0));
        const HGDIOBJ oldBrush = SelectObject(hdc, brush); const HGDIOBJ oldPen = SelectObject(hdc, GetStockObject(NULL_PEN));
        Polygon(hdc, points.data(), static_cast<int>(points.size()));
        SelectObject(hdc, oldPen); SelectObject(hdc, oldBrush); DeleteObject(brush);
    }
    const auto drawLine = [&](float x0, float y0, float x1, float y1, double width, uint32_t color, double opacity=100.0) {
        DrawPreviewStyledLine(hdc, 0, static_cast<int>(std::lround(x0)), static_cast<int>(std::lround(y0)), static_cast<int>(std::lround(x1)), static_cast<int>(std::lround(y1)),
            (std::max)(1, static_cast<int>(std::lround(width * scale))), PreviewStateColor(color, opacity * renderState.alpha)); };
    if (style.baselineEnabled) drawLine(visibility.left, geometry.baselineY, visibility.right, geometry.baselineY, style.baselineWidth, style.baselineColor);
    if (style.sigmaBoundariesEnabled) for (size_t index=0; index<7; ++index) if (index!=3 && geometry.sigmaBoundaryX[index]>=visibility.left && geometry.sigmaBoundaryX[index]<=visibility.right) drawLine(geometry.sigmaBoundaryX[index], area.y, geometry.sigmaBoundaryX[index], geometry.baselineY, style.sigmaBoundaryWidth, style.sigmaBoundaryColor, 45);
    if (style.meanLineEnabled && geometry.meanX>=visibility.left && geometry.meanX<=visibility.right) drawLine(geometry.meanX, area.y, geometry.meanX, geometry.baselineY, style.meanLineWidth, style.meanLineColor);
    for (size_t index=1; index<visible.curvePoints.size(); ++index) drawLine(visible.curvePoints[index-1].x, visible.curvePoints[index-1].y, visible.curvePoints[index].x, visible.curvePoints[index].y, style.curveWidth, style.curveColor);
    const HFONT font = CreateFontW(-(std::max)(9, static_cast<int>(std::lround(12*scale))),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");
    const HGDIOBJ oldFont=SelectObject(hdc,font); SetBkMode(hdc,TRANSPARENT); SetTextColor(hdc,PreviewStateColor(style.curveColor,100*renderState.alpha));
    if (style.sigmaLabelsEnabled) { static const wchar_t* notation[]={L"-3\u03c3",L"-2\u03c3",L"-1\u03c3",L"\u03bc",L"+1\u03c3",L"+2\u03c3",L"+3\u03c3"}; for(size_t i=0;i<7;++i) if(geometry.sigmaBoundaryX[i]>=visibility.left&&geometry.sigmaBoundaryX[i]<=visibility.right){const int sigma=static_cast<int>(i)-3;wchar_t label[64]{};swprintf_s(label,L"%ls %.3g",notation[i],parameters.mean+sigma*parameters.standardDeviation);RECT r{static_cast<LONG>(geometry.sigmaBoundaryX[i]-42),static_cast<LONG>(geometry.baselineY-19),static_cast<LONG>(geometry.sigmaBoundaryX[i]+42),static_cast<LONG>(geometry.baselineY)};DrawTextW(hdc,label,-1,&r,DT_CENTER|DT_SINGLELINE|DT_NOPREFIX);}}
    if (style.percentageLabelsEnabled)
    {
        if (style.percentageDisplay == DistributionPercentageDisplayMode::Cumulative)
        {
            const wchar_t* labels[]={L"68.27%",L"95.45%",L"99.73%"};
            for(int sigma=1;sigma<=3;++sigma){float l=geometry.sigmaBoundaryX[3-sigma],r=geometry.sigmaBoundaryX[3+sigma];if(l>=visibility.left&&r<=visibility.right){RECT tr{static_cast<LONG>(l),plot.top+4+(sigma-1)*16,static_cast<LONG>(r),plot.top+22+(sigma-1)*16};DrawTextW(hdc,labels[sigma-1],-1,&tr,DT_CENTER|DT_SINGLELINE|DT_NOPREFIX);}}
        }
        else for (const auto& region : visible.intervalRegions)
        {
            float left=region.polygon.front().x,right=left;
            for(const auto& p:region.polygon){left=(std::min)(left,p.x);right=(std::max)(right,p.x);}
            if (right-left < 24) continue;
            wchar_t label[32]{}; swprintf_s(label,L"%.3g%%",region.theoreticalPercentage);
            RECT tr{static_cast<LONG>(left),plot.top+4,static_cast<LONG>(right),plot.top+22};
            DrawTextW(hdc,label,-1,&tr,DT_CENTER|DT_SINGLELINE|DT_NOPREFIX);
        }
    }
    SelectObject(hdc,oldFont); DeleteObject(font);
}

void DrawPreviewFittedDistribution(HDC hdc, const RECT& plot,
    const EditorState& state, const Animation::RenderState& renderState,
    double previewScale)
{
    if (state.distributionFitMode == 0)
    {
        DrawPreviewNormalDistribution(hdc, plot, state, renderState, previewScale);
        return;
    }
    const auto displaySeries = BuildCurrentDisplayDataSeries(state);
    if (!displaySeries) return;
    const std::vector<float> values = DataModel::ProjectYValuesToFloat(*displaySeries);
    const DistributionFitModels models = BuildDistributionFitModels(values,
        StandardDeviationModeFromValue(state.sdMode),
        state.kdeBandwidthMode == 1 ? KernelDensityBandwidthMode::Explicit
                                    : KernelDensityBandwidthMode::AutomaticSilverman,
        state.kdeManualBandwidth, state.distributionExtent);
    KdeDistributionStyle kdeStyle;
    kdeStyle.curveColor = state.kdeCurveColor;
    kdeStyle.curveWidth = static_cast<float>(state.kdeCurveWidth);
    kdeStyle.quantileRegionsEnabled = state.kdeRegionsEnabled != 0;
    kdeStyle.quantileRegion = static_cast<KdeQuantileRegionSelection>(state.kdeRegionSelection);
    kdeStyle.quantileBoundariesEnabled = state.kdeBoundariesEnabled != 0;
    kdeStyle.quantileLabelsEnabled = state.kdeLabelsEnabled != 0;
    kdeStyle.regionColor = state.kdeRegionColor;
    kdeStyle.regionOpacity = static_cast<float>(state.kdeRegionOpacity);
    const auto presentation = BuildDistributionPresentationState(models,
        static_cast<DistributionDisplayMode>(state.distributionFitMode),
        state.distributionFillEnabled != 0, kdeStyle, renderState);
    if (!presentation.valid) return;
    const PlotArea area{static_cast<float>(plot.left), static_cast<float>(plot.top),
        static_cast<float>(plot.right - plot.left), static_cast<float>(plot.bottom - plot.top)};
    const auto normalGeometry = presentation.normalCurve.valid
        ? BuildFittedDensityPlotGeometry(presentation.normalCurve,
            presentation.normalRegions, presentation.scale, area)
        : FittedDensityPlotGeometry{};
    const auto kdeGeometry = presentation.kdeCurve.valid
        ? BuildFittedDensityPlotGeometry(presentation.kdeCurve,
            presentation.kdeRegions, presentation.scale, area)
        : FittedDensityPlotGeometry{};
    const float baselineY = kdeGeometry.valid ? kdeGeometry.baselineY : normalGeometry.baselineY;
    const auto fillRegions = [&](const FittedDensityPlotGeometry& geometry,
        uint32_t color, double opacity)
    {
        for (const auto& region : geometry.regions)
        {
            if (region.polygon.size() < 4) continue;
            std::vector<POINT> points;
            points.reserve(region.polygon.size());
            for (const auto& point : region.polygon)
                points.push_back({static_cast<LONG>(std::lround(point.x)),
                    static_cast<LONG>(std::lround(point.y))});
            const HBRUSH brush = CreateSolidBrush(PreviewStateColor(color,
                opacity * renderState.alpha));
            const HGDIOBJ oldBrush = SelectObject(hdc, brush);
            const HGDIOBJ oldPen = SelectObject(hdc, GetStockObject(NULL_PEN));
            Polygon(hdc, points.data(), static_cast<int>(points.size()));
            SelectObject(hdc, oldPen); SelectObject(hdc, oldBrush); DeleteObject(brush);
        }
    };
    if (normalGeometry.valid && state.distributionFillEnabled)
        fillRegions(normalGeometry, state.distributionFillColor, state.distributionFillOpacity);
    if (kdeGeometry.valid && state.kdeRegionsEnabled)
        fillRegions(kdeGeometry, state.kdeRegionColor, state.kdeRegionOpacity);
    const auto draw = [&](float x0, float y0, float x1, float y1,
        double width, uint32_t color, double opacity = 100.0)
    {
        DrawPreviewStyledLine(hdc, 0, static_cast<int>(std::lround(x0)),
            static_cast<int>(std::lround(y0)), static_cast<int>(std::lround(x1)),
            static_cast<int>(std::lround(y1)),
            (std::max)(1, static_cast<int>(std::lround(width * previewScale))),
            PreviewStateColor(color, opacity * renderState.alpha));
    };
    const auto mapX = [&](double x)
    {
        return area.x + static_cast<float>((x - presentation.scale.domainMinimum) /
            (presentation.scale.domainMaximum - presentation.scale.domainMinimum)) * area.width;
    };
    if (state.distributionBaselineEnabled)
        draw(mapX(presentation.visibility.left), baselineY,
            mapX(presentation.visibility.right), baselineY,
            state.distributionBaselineWidth, state.distributionBaselineColor);
    if (normalGeometry.valid && state.distributionSigmaEnabled)
        for (int sigma = -3; sigma <= 3; ++sigma)
        {
            if (sigma == 0) continue;
            const double x = models.normalParameters.mean + sigma * models.normalParameters.standardDeviation;
            if (x >= presentation.visibility.left && x <= presentation.visibility.right)
                draw(mapX(x), area.y, mapX(x), baselineY,
                    state.distributionSigmaWidth, state.distributionSigmaColor, 45);
        }
    if (normalGeometry.valid && state.distributionMeanEnabled &&
        models.normalParameters.mean >= presentation.visibility.left &&
        models.normalParameters.mean <= presentation.visibility.right)
        draw(mapX(models.normalParameters.mean), area.y,
            mapX(models.normalParameters.mean), baselineY,
            state.distributionMeanWidth, state.distributionMeanColor);
    if (kdeGeometry.valid && state.kdeBoundariesEnabled && presentation.quantiles.valid)
    {
        const double references[] = {presentation.quantiles.lower95.x,
            presentation.quantiles.firstQuartile.x, presentation.quantiles.median.x,
            presentation.quantiles.thirdQuartile.x, presentation.quantiles.upper95.x};
        for (std::size_t index = 0; index < std::size(references); ++index)
            if (references[index] >= presentation.visibility.left &&
                references[index] <= presentation.visibility.right)
                draw(mapX(references[index]), area.y, mapX(references[index]), baselineY,
                    index == 2 ? 1.5 : 1.0, state.kdeCurveColor,
                    index == 2 ? 100 : 50);
    }
    const auto drawCurve = [&](const FittedDensityPlotGeometry& geometry,
        double width, uint32_t color)
    {
        for (std::size_t index = 1; index < geometry.curvePoints.size(); ++index)
            draw(geometry.curvePoints[index - 1].x, geometry.curvePoints[index - 1].y,
                geometry.curvePoints[index].x, geometry.curvePoints[index].y,
                width, color);
    };
    if (normalGeometry.valid)
        drawCurve(normalGeometry, state.distributionCurveWidth, state.distributionCurveColor);
    if (kdeGeometry.valid) drawCurve(kdeGeometry, state.kdeCurveWidth, state.kdeCurveColor);
    if (normalGeometry.valid &&
        (state.distributionSigmaLabels || state.distributionPercentageLabels))
    {
        const HFONT font = CreateFontW(-(std::max)(9, static_cast<int>(std::lround(11 * previewScale))),
            0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");
        const HGDIOBJ oldFont = SelectObject(hdc, font); SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, PreviewStateColor(state.distributionCurveColor,
            100 * renderState.alpha));
        if (state.distributionSigmaLabels)
        {
            static const wchar_t* notation[] = {L"-3\u03c3",L"-2\u03c3",L"-1\u03c3",L"\u03bc",L"+1\u03c3",L"+2\u03c3",L"+3\u03c3"};
            for (int sigma = -3; sigma <= 3; ++sigma)
            {
                const double value = models.normalParameters.mean + sigma * models.normalParameters.standardDeviation;
                if (value < presentation.visibility.left || value > presentation.visibility.right) continue;
                const LONG x = static_cast<LONG>(std::lround(mapX(value)));
                wchar_t label[48]{}; swprintf_s(label, L"%ls %.3g", notation[sigma + 3], value);
                RECT text{x - 42, static_cast<LONG>(baselineY - 18), x + 42, static_cast<LONG>(baselineY)};
                DrawTextW(hdc, label, -1, &text, DT_CENTER | DT_SINGLELINE | DT_NOPREFIX);
            }
        }
        if (state.distributionPercentageLabels &&
            state.distributionPercentageMode == 0)
        {
            const wchar_t* labels[] = {L"68.27%", L"95.45%", L"99.73%"};
            for (int sigma = 1; sigma <= 3; ++sigma)
            {
                const double left = models.normalParameters.mean - sigma * models.normalParameters.standardDeviation;
                const double right = models.normalParameters.mean + sigma * models.normalParameters.standardDeviation;
                if (left < presentation.visibility.left || right > presentation.visibility.right) continue;
                RECT text{static_cast<LONG>(mapX(left)), plot.top + 4 + (sigma - 1) * 15,
                    static_cast<LONG>(mapX(right)), plot.top + 21 + (sigma - 1) * 15};
                DrawTextW(hdc, labels[sigma - 1], -1, &text,
                    DT_CENTER | DT_SINGLELINE | DT_NOPREFIX);
            }
        }
        SelectObject(hdc, oldFont); DeleteObject(font);
    }
    if (kdeGeometry.valid && state.kdeLabelsEnabled && presentation.quantiles.valid)
    {
        const double references[] = {presentation.quantiles.lower95.x,
            presentation.quantiles.firstQuartile.x, presentation.quantiles.median.x,
            presentation.quantiles.thirdQuartile.x, presentation.quantiles.upper95.x};
        const wchar_t* labels[] = {L"Q2.5", L"Q25", L"Median", L"Q75", L"Q97.5"};
        const HFONT font = CreateFontW(-(std::max)(9, static_cast<int>(std::lround(11 * previewScale))),
            0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");
        const HGDIOBJ oldFont = SelectObject(hdc, font); SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, PreviewStateColor(state.kdeCurveColor, 100 * renderState.alpha));
        for (std::size_t index = 0; index < std::size(references); ++index)
            if (references[index] >= presentation.visibility.left &&
                references[index] <= presentation.visibility.right)
            {
                const LONG x = static_cast<LONG>(std::lround(mapX(references[index])));
                RECT text{x - 35, static_cast<LONG>(baselineY - 18), x + 35,
                    static_cast<LONG>(baselineY)};
                DrawTextW(hdc, labels[index], -1, &text,
                    DT_CENTER | DT_SINGLELINE | DT_NOPREFIX);
            }
        SelectObject(hdc, oldFont); DeleteObject(font);
    }
}

void RenderPreview(HDC hdc, const RECT& previewRect, const EditorState& state,
    double backgroundFillOpacity, bool useOuterPreviewMargin,
    const MathematicalAnalysisState* functionAnalysis,
    WorkflowProjectionPageValues* projectionValues,
    std::wstring_view diagnosticPath,
    const Workflow::CrossVisualTransitionFrame* transitionFrame,
    const Mathematics::EvaluatedMathematicalGeometry* mathematicalGeometry,
    const MathematicalAnalysisResult* resolvedAnalysisResult)
{
    constexpr COLORREF primary = RGB(55, 105, 185);
    Animation::RuntimeSettings animationSettings;
    animationSettings.enabled = state.animationEnabled != 0;
    animationSettings.mode = state.animationMode;
    animationSettings.easing = state.animationEasing;
    animationSettings.revealMode = state.animationRevealMode;
    animationSettings.rawProgress = static_cast<float>(GetCurrentPreviewTime(state));
    animationSettings.startValue = state.animationStartValue;
    animationSettings.endValue = state.animationEndValue;
    animationSettings.curve = &state.animationCurve;
    animationSettings.polarChart = state.chartType == 3;
    animationSettings.lineChart = state.chartType == 1 || state.chartType == 6;
    const Animation::RenderState renderState = Animation::BuildRenderState(animationSettings);
    // Composite supplies an already-fitted element viewport. Applying the
    // root Preview's editor-only 16px margin again shrinks every child and
    // breaks the shared Composite canvas transform used by Formal output.
    const int outerInset = useOuterPreviewMargin ? 32 : 0;
    const int availableWidth = (std::max)(static_cast<int>(
        previewRect.right - previewRect.left) - outerInset, 1);
    const int availableHeight = (std::max)(static_cast<int>(
        previewRect.bottom - previewRect.top) - outerInset, 1);
    const double scale = (std::min)(static_cast<double>(availableWidth) / (std::max)(state.width, 1), static_cast<double>(availableHeight) / (std::max)(state.height, 1));
    const int canvasWidth = (std::max)(static_cast<int>(std::lround(state.width * scale)), 1);
    const int canvasHeight = (std::max)(static_cast<int>(std::lround(state.height * scale)), 1);
    RECT canvas{ previewRect.left + (previewRect.right - previewRect.left - canvasWidth) / 2, previewRect.top + (previewRect.bottom - previewRect.top - canvasHeight) / 2, 0, 0 };
    canvas.right = canvas.left + canvasWidth;
    canvas.bottom = canvas.top + canvasHeight;
    const double effectiveBackgroundOpacity = ComposePresentationOpacity(
        state.backgroundOpacity, backgroundFillOpacity, renderState.alpha);
    const BYTE fillAlpha = static_cast<BYTE>(std::lround(
        effectiveBackgroundOpacity * 2.55));
    if (fillAlpha != 0)
    {
        const int width = canvas.right - canvas.left;
        const int height = canvas.bottom - canvas.top;
        const HDC fillDc = CreateCompatibleDC(hdc);
        const HBITMAP fillBitmap = CreateCompatibleBitmap(hdc, width, height);
        const HGDIOBJ oldBitmap = SelectObject(fillDc, fillBitmap);
        RECT fillRect{0, 0, width, height};
        const HBRUSH fillBrush = CreateSolidBrush(static_cast<COLORREF>(
            ColorCodec::InternalRgbToColorRef(state.backgroundColor)));
        FillRect(fillDc, &fillRect, fillBrush);
        DeleteObject(fillBrush);
        BLENDFUNCTION blend{AC_SRC_OVER, 0, fillAlpha, 0};
        AlphaBlend(hdc, canvas.left, canvas.top, width, height,
            fillDc, 0, 0, width, height, blend);
        SelectObject(fillDc, oldBitmap);
        DeleteObject(fillBitmap);
        DeleteDC(fillDc);
    }
    DrawPreviewBackgroundImage(hdc, canvas, state, renderState.alpha);
    const int frameWidth = (std::max)(static_cast<int>(std::lround(state.borderThickness * scale)), 1);
    const HPEN framePen = CreatePen(PS_SOLID, frameWidth,
        PreviewStateColor(state.backgroundBorderColor,
            ComposePresentationOpacity(state.borderOpacity,
                renderState.alpha)));
    const HGDIOBJ oldFramePen = SelectObject(hdc, framePen);
    const HGDIOBJ oldFrameBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, canvas.left, canvas.top, canvas.right, canvas.bottom);
    SelectObject(hdc, oldFrameBrush);
    SelectObject(hdc, oldFramePen);
    DeleteObject(framePen);

    const int inset = (std::max)(static_cast<int>(std::lround(20.0 * scale)), 8);
    const bool cartesianPreview = SupportsCartesianAxisText(state.chartType);
    const AxisPresentationStyle previewAxisStyle = BuildEditorAxisPresentationStyle(state);
    const AxisTitleState previewTitles{state.xAxisTitleEnabled != 0, state.xAxisTitleText,
        state.yAxisTitleEnabled != 0, state.yAxisTitleText};
    const PlotArea provisionalPlot{96.0f, 20.0f, (std::max)(static_cast<float>(state.width) - 116.0f, 1.0f),
        (std::max)(static_cast<float>(state.height) - 60.0f, 1.0f)};
    const float previewXDirection = previewAxisStyle.xPosition ==
        XAxisPosition::Top ? -1.0f : 1.0f;
    const float previewYDirection = previewAxisStyle.yPosition ==
        YAxisPosition::Right ? -1.0f : 1.0f;
    auto previewTextLayout = BuildCartesianAxisTextLayout(
        {0, 0, static_cast<float>(state.width), static_cast<float>(state.height)}, provisionalPlot,
        previewAxisStyle.tickLength, previewAxisStyle.labelSize * 4.0f, previewAxisStyle.labelSize,
        {previewAxisStyle.titleSize * 4.0f, previewAxisStyle.titleSize, previewAxisStyle.titleSize},
        {previewAxisStyle.titleSize * 4.0f, previewAxisStyle.titleSize, previewAxisStyle.titleSize},
        previewTitles, previewAxisStyle, previewXDirection,
        previewYDirection);
    // Zero/Custom can resolve to either half after the data domain is known.
    // Reserve the measured annotation extent on both candidate sides so a
    // later domain-dependent placement cannot clip the preview.
    if (previewAxisStyle.xPosition == XAxisPosition::Zero ||
        previewAxisStyle.xPosition == XAxisPosition::Custom)
        previewTextLayout.topMargin = previewTextLayout.bottomMargin =
            (std::max)(previewTextLayout.topMargin,
                previewTextLayout.bottomMargin);
    if (previewAxisStyle.yPosition == YAxisPosition::Zero ||
        previewAxisStyle.yPosition == YAxisPosition::Custom)
        previewTextLayout.leftMargin = previewTextLayout.rightMargin =
            (std::max)(previewTextLayout.leftMargin,
                previewTextLayout.rightMargin);
    const int leftInset = cartesianPreview
        ? (std::max)(static_cast<int>(std::lround(previewTextLayout.leftMargin * scale)), inset)
        : inset;
    const int bottomInset = cartesianPreview
        ? (std::max)(static_cast<int>(std::lround(previewTextLayout.bottomMargin * scale)), inset)
        : inset;
    const int topInset = cartesianPreview
        ? (std::max)(static_cast<int>(std::lround(
            previewTextLayout.topMargin * scale)), inset) : inset;
    const int rightInset = cartesianPreview
        ? (std::max)(static_cast<int>(std::lround(
            previewTextLayout.rightMargin * scale)), inset) : inset;
    RECT plot{ canvas.left + leftInset, canvas.top + topInset,
        canvas.right - rightInset, canvas.bottom - bottomInset };
    if (mathematicalGeometry && mathematicalGeometry->valid)
    {
        const int savedDc = SaveDC(hdc);
        // Mathematical output owns no Cartesian axes.  Use the same complete
        // object viewport as Formal output; the shared viewport transform is
        // the single authority for its group-level padding and fit.
        IntersectClipRect(hdc, canvas.left, canvas.top, canvas.right, canvas.bottom);
        PreviewMathematicalBackend backend(hdc, canvas,
            mathematicalGeometry->bounds);
        Mathematics::MathematicalRenderStyle style;
        // The Preview canvas has one established white background authority.
        // Reuse the existing Function/primary style colors instead of the
        // renderer's Formal-oriented white default.
        style.color = state.functionColor;
        style.highlightColor = state.colorRule.unifiedColor;
        style.globalOpacity = renderState.alpha;
        (void)Mathematics::RenderEvaluatedMathematicalGeometry(
            *mathematicalGeometry, backend, style);
        RestoreDC(hdc, savedDc);
        return;
    }
    if (plot.right <= plot.left || plot.bottom <= plot.top) return;
    if (transitionFrame && transitionFrame->valid)
    {
        DrawCrossVisualTransitionFrame(hdc, plot, *transitionFrame,
            renderState.alpha);
        return;
    }
    if (state.chartType == 5)
    {
        DrawPreviewHeatmap(hdc, plot, state, renderState, scale);
        return;
    }
    if (state.chartType == 6)
    {
        DrawPreviewFittedDistribution(hdc, plot, state, renderState, scale);
        return;
    }
    const double progress = renderState.progress;
    std::vector<double> rawYValues;
    rawYValues.reserve(state.data.size());
    for (const EditorDataPoint& point : state.data) rawYValues.push_back(point.value);
    std::optional<DataModel::DataSeries> rawPreviewDataSeries;
    DataModel::XLayoutMode previewXMode = DataModel::XLayoutMode::Ordinal;
    const bool xyChart = state.chartType == 1 || state.chartType == 2;
    if (xyChart && state.xData.mode == XData::Mode::Explicit && XData::ValidateActiveValues(state.xData, state.data.size()))
    {
        rawPreviewDataSeries = DataModel::BuildXYDataSeries(
            std::span<const double>(state.xData.values.data(), state.data.size()), rawYValues);
        if (rawPreviewDataSeries) previewXMode = DataModel::XLayoutMode::Numeric;
    }
    if (!rawPreviewDataSeries) rawPreviewDataSeries = DataModel::BuildOrdinalDataSeries(rawYValues);
    const DataTransform::DataTransformResult transformed = rawPreviewDataSeries
        ? DataTransform::BuildDisplayDataSeries(*rawPreviewDataSeries, state.valueMode, state.chartType)
        : DataTransform::DataTransformResult{};
    std::optional<DataModel::DataSeries> previewDataSeries = transformed.valid
        ? std::optional<DataModel::DataSeries>(transformed.series) : std::nullopt;
    std::vector<ObservationStyle::ResolvedStyle> displayStyles;
    if (previewDataSeries &&
        !ObservationStyle::BuildDisplayStyles(state.colorRule,
            state.opacityRule, state.data, previewDataSeries->points.size(),
            transformed.sourceIndices, displayStyles))
    {
#ifdef _DEBUG
        size_t offendingIndex = 0;
        if (transformed.sourceIndices.size() == previewDataSeries->points.size())
        {
            while (offendingIndex < transformed.sourceIndices.size() &&
                transformed.sourceIndices[offendingIndex] < state.data.size())
                ++offendingIndex;
        }
        ReportPreviewVectorContractFailure(L"source mapping",
            state, state.data.size(), previewDataSeries->points.size(),
            transformed.sourceIndices.size(), displayStyles.size(),
            offendingIndex);
#endif
        // Reject the complete display result.  Drawing a partially mapped
        // series would separate geometry from its raw observation identity.
        previewDataSeries.reset();
    }
    std::vector<float> values = previewDataSeries
        ? DataModel::ProjectYValuesToFloat(*previewDataSeries) : std::vector<float>{};
    std::vector<std::uint8_t> displaySegmentStarts(values.size(), 0);
    if (!displaySegmentStarts.empty()) displaySegmentStarts[0] = 1;
    if (state.datasetSegmentStarts.size() == state.data.size() &&
        transformed.sourceIndices.size() == values.size())
    {
        for (std::size_t index = 0; index < values.size(); ++index)
        {
            const std::size_t sourceIndex = transformed.sourceIndices[index];
            if (sourceIndex < state.datasetSegmentStarts.size())
                displaySegmentStarts[index] =
                    state.datasetSegmentStarts[sourceIndex] != 0 ? 1u : 0u;
        }
        if (!displaySegmentStarts.empty()) displaySegmentStarts[0] = 1;
    }
    const int count = static_cast<int>(values.size());
#ifdef _DEBUG
    if (previewDataSeries && (displayStyles.size() != values.size() ||
        transformed.sourceIndices.size() != values.size()))
    {
        ReportPreviewVectorContractFailure(L"parallel vector count",
            state, state.data.size(), values.size(),
            transformed.sourceIndices.size(), displayStyles.size(),
            (std::min)(displayStyles.size(), values.size()));
        return;
    }
#endif
    const BarPresentation::BaselineResult barBaselines = state.chartType == 0 && previewDataSeries
        ? BarPresentation::BuildBarBaseline(*previewDataSeries, state.barBaselineMode, state.customBarBaseline)
        : BarPresentation::BaselineResult{};
#if defined(_DEBUG)
    if (state.chartType == static_cast<int>(ChartType::Bar))
    {
        std::wostringstream fields;
        fields << L"path=" << diagnosticPath
            << L" mode=" << static_cast<int>(state.barBaselineMode)
            << L" value=" << state.customBarBaseline
            << L" dataCount=" << values.size()
            << L" baselineCount=" << barBaselines.baselineValues.size()
            << L" valid=" << (barBaselines.valid ? 1 : 0);
        if (!barBaselines.baselineValues.empty())
            fields << L" first=" << barBaselines.baselineValues.front();
        LogPR61HotfixDiagnostic(L"BASELINE_RENDER_VALUE", fields.str());
    }
#endif
    const BarPresentation::ScaleDomain barDomain = state.chartType == 0 && barBaselines.valid
        ? BarPresentation::BuildBarScaleDomain(values, barBaselines.baselineValues)
        : BarPresentation::ScaleDomain{};
    const FunctionRuntimeResult& previewFunction = ResolvePreviewFunction(state);
    const StatisticsRange valueRange = CalculateFiniteRange(values);
    std::vector<double> viewportData(values.begin(), values.end());
    const FunctionSampling::FunctionCurveGeometry emptyFunctionGeometry;
    const auto& viewportFunctionGeometry = previewFunction.status ==
        FunctionRuntimeStatus::Ready ? previewFunction.sample.geometry :
        emptyFunctionGeometry;
    const FunctionViewportDomain viewportDomain = xyChart ?
        BuildFunctionViewportDomain(viewportData, viewportFunctionGeometry,
            {state.functionViewportMode, state.functionViewportYMin,
                state.functionViewportYMax}) : FunctionViewportDomain{};
    const float minimumValue = barDomain.valid ? static_cast<float>(barDomain.minimum) :
        viewportDomain.valid ? static_cast<float>(viewportDomain.minimum) :
        valueRange.valid ? valueRange.minimum : 0.0f;
    float maximumValue = barDomain.valid ? static_cast<float>(barDomain.maximum) :
        viewportDomain.valid ? static_cast<float>(viewportDomain.maximum) :
        valueRange.valid ? valueRange.maximum : 1.0f;
    if (maximumValue <= minimumValue) maximumValue = minimumValue + 1.0f;
    PreviewAxisTextData previewAxisText;
    if (cartesianPreview)
    {
        Scale previewYScale;
        previewYScale.SetRange(minimumValue, maximumValue);
        previewYScale.SetArea(static_cast<float>(plot.top), static_cast<float>(plot.bottom - plot.top));
        previewAxisText.y = BuildNumericYAxisTicks(previewYScale,
            {static_cast<float>(plot.left), static_cast<float>(plot.top),
             static_cast<float>(plot.right - plot.left), static_cast<float>(plot.bottom - plot.top)},
            (std::max)(2, static_cast<int>(std::lround(state.rows)) + 1));
        if (state.chartType == 1 || state.chartType == 2)
        {
            DataModel::NumericXDomain numericDomain;
            if (previewXMode == DataModel::XLayoutMode::Numeric &&
                previewDataSeries.has_value())
            {
                numericDomain = DataModel::CalculateNumericXDomain(
                    *previewDataSeries);
            }
            if ((!numericDomain.valid || !numericDomain.hasSpan) &&
                previewFunction.status == FunctionRuntimeStatus::Ready)
            {
                const CartesianNumericDomain functionDomain =
                    ResolveFunctionNumericXDomain(previewDataSeries ?
                        &*previewDataSeries : nullptr, previewXMode,
                        state.functionXMin, state.functionXMax);
                numericDomain = {functionDomain.minimum, functionDomain.maximum,
                    functionDomain.valid, functionDomain.valid};
            }
            previewAxisText.explicitX = numericDomain.valid &&
                numericDomain.hasSpan;
            if (previewAxisText.explicitX)
                previewAxisText.x = BuildVisibleExplicitXTicks(numericDomain, 6);
        }
    }
    const auto staticValueY = [&](double value) { return plot.bottom - (plot.bottom - plot.top) * (value - minimumValue) / (maximumValue - minimumValue); };
    const double baselineY = staticValueY(0.0);
    const auto itemProgress = [&](int index) { return renderState.GetItemProgress(static_cast<size_t>(index), static_cast<size_t>(count)); };
    const auto valueY = [&](int index) { const double reveal = state.animationMode == 3 ? itemProgress(index) : 1.0; return baselineY + (staticValueY(values[static_cast<size_t>(index)]) - baselineY) * reveal; };
    const auto pointColor = [&](int index)
    {
        const ObservationStyle::ResolvedStyle& style =
            displayStyles[static_cast<size_t>(index)];
        const uint32_t color = style.color;
        const COLORREF result = static_cast<COLORREF>(
            ColorCodec::InternalRgbToColorRef(color));
        const double baseOpacity = style.opacity;
        const double animationOpacity = state.animationEnabled && state.animationMode == 5 ? itemProgress(index) : 1.0;
        return BlendColorWithBackground(result, RGB(255, 255, 255), baseOpacity * animationOpacity);
    };
    const StatisticsSummary statistics = CalculateStatisticsSummary(values);
    const bool validMean = statistics.count != 0 && std::isfinite(statistics.mean);
    const StandardDeviationResult standardDeviationStatistics = CalculateStandardDeviation(
        values, StandardDeviationModeFromValue(state.sdMode), state.sdMultiplier);
    const StatisticalInterval standardDeviationInterval =
        BuildGlobalStandardDeviationInterval(standardDeviationStatistics);
    StandardDeviationBandGeometry previewStandardDeviationGeometry;
    const CurveResult previewCurve = previewDataSeries && state.curveEnabled &&
        IsCurveApplicableChart(state.chartType)
        ? BuildPreviewCurve(state, *previewDataSeries) : CurveResult{};
    const double overlayAlpha = renderState.alpha;
    const double regionAlpha = Animation::ComposeSemanticLayerAlpha(
        1.0f, renderState, Animation::SemanticLayer::Region);
    const double annotationAlpha = Animation::ComposeSemanticLayerAlpha(
        1.0f, renderState, Animation::SemanticLayer::Annotation);
    const double fitAlpha = Animation::ComposeSemanticLayerAlpha(
        1.0f, renderState, Animation::SemanticLayer::Fit);
    const auto meanY = [&]() { return static_cast<int>(std::lround(staticValueY(statistics.mean))); };
    const auto drawMeanLine = [&]()
    {
        if (!state.meanLineEnabled || !validMean) return;
        DrawPreviewStyledLine(hdc, state.meanLineStyle, plot.left, meanY(), plot.right, meanY(),
            (std::max)(static_cast<int>(std::lround(state.meanLineWidth * scale)), 1), PreviewStateColor(state.meanLineColor, state.meanLineOpacity * annotationAlpha));
    };

    if (state.chartType == 4)
    {
        DrawPreviewBoxPlot(hdc, plot, state, progress, scale);
        return;
    }

    if (state.chartType == 0)
    {
        DrawCartesianGrid(hdc, plot, state, scale, renderState.alpha,
            &previewAxisText);
        DrawPreviewAxes(hdc, plot, state, previewAxisText, scale, overlayAlpha);
        if (count < 1 || !barBaselines.valid || barBaselines.baselineValues.size() != values.size()) { DrawPreviewAxisText(hdc, canvas, plot, state, previewAxisText, scale, overlayAlpha); return; }
        const int plotWidth = static_cast<int>(plot.right - plot.left);
        const int maximumGap = (std::max)(plotWidth / (count * 2), 1);
        const int gap = (std::clamp)(static_cast<int>(std::lround(state.spacing * scale)), 1, maximumGap);
        const int barWidth = (std::max)((plotWidth - gap * (count + 1)) / count, 1);
        const bool aboveBelow = state.barColorMode == BarPresentation::BarColorMode::Series && state.aboveBelowMeanEnabled && state.colorRule.mode == ColorRules::ColorMode::Unified && validMean;
        std::vector<BarPresentation::ResolvedBarStyle> sourceStyles;
        sourceStyles.reserve(displayStyles.size());
        for (const auto& style : displayStyles)
            sourceStyles.push_back({style.color, style.opacity});
        const auto resolvedStyles = BarPresentation::BuildResolvedBarStyles(
            *previewDataSeries, barBaselines, state.barColorMode, sourceStyles,
            state.positiveBarColor, state.negativeBarColor);
        if (resolvedStyles.size() != values.size()) return;
        for (int index = 0; index < count; ++index)
        {
            const int left = plot.left + gap + index * (barWidth + gap);
            const size_t item = static_cast<size_t>(index);
            const BarPresentation::BarValueGeometry geometry = BarPresentation::BuildBarValueGeometry(values[item], barBaselines.baselineValues[item]);
            if (!geometry.valid) return;
            const double animatedValue = state.animationEnabled && state.animationMode == 3
                ? BarPresentation::InterpolateBarValue(geometry, itemProgress(index)) : geometry.value;
            const int valueTop = static_cast<int>(std::lround(staticValueY(animatedValue)));
            const int base = static_cast<int>(std::lround(staticValueY(geometry.baseline)));
            if (valueTop == base) continue;
            RECT bar{ left, (std::min)(valueTop, base), left + barWidth, (std::max)(valueTop, base) };
            const auto& resolved = resolvedStyles[item];
            const double animationOpacity = state.animationEnabled && state.animationMode == 5 ? itemProgress(index) : 1.0;
            const COLORREF color = aboveBelow ? PreviewStateColor(ClassifyMeanSide(values[item], static_cast<float>(statistics.mean)) == MeanSide::Above ? state.aboveMeanColor : state.belowMeanColor,
                displayStyles[item].opacity * animationOpacity) : PreviewStateColor(resolved.color, resolved.opacity * animationOpacity);
            const HBRUSH brush = CreateSolidBrush(color);
            FillRect(hdc, &bar, brush);
            DeleteObject(brush);
        }
        if (state.barBaselineMode == BarPresentation::BaselineMode::Zero)
        {
            const HPEN baseline = CreatePen(PS_SOLID, 1, RGB(105, 105, 105));
            const HGDIOBJ oldPen = SelectObject(hdc, baseline); MoveToEx(hdc, plot.left, static_cast<int>(std::lround(baselineY)), nullptr); LineTo(hdc, plot.right, static_cast<int>(std::lround(baselineY))); SelectObject(hdc, oldPen); DeleteObject(baseline);
        }
        drawMeanLine();
        DrawPreviewAxisText(hdc, canvas, plot, state, previewAxisText, scale, overlayAlpha);
        return;
    }

    if (state.chartType == 1 || state.chartType == 2)
    {
        DrawCartesianGrid(hdc, plot, state, scale, renderState.alpha,
            &previewAxisText);
        DrawPreviewAxes(hdc, plot, state, previewAxisText, scale, overlayAlpha);
        DataModel::XPlotLayout previewXLayout = previewDataSeries
            ? DataModel::BuildXPlotLayout(*previewDataSeries, previewXMode, plot.left, plot.right - plot.left)
            : DataModel::XPlotLayout{};
        if (!previewDataSeries && previewFunction.status == FunctionRuntimeStatus::Ready)
        {
            DataModel::DataSeries functionDomain{{{state.functionXMin, 0.0},
                {state.functionXMax, 0.0}}};
            previewXLayout = DataModel::BuildXPlotLayout(functionDomain,
                DataModel::XLayoutMode::Numeric, plot.left, plot.right - plot.left);
        }
        if (!previewXLayout.valid || (previewDataSeries &&
            previewXLayout.positions.size() != static_cast<size_t>(count))) return;
        const CartesianNumericMapper previewFunctionMapper =
            BuildFunctionCartesianMapper(previewDataSeries ? &*previewDataSeries : nullptr,
                previewXMode, state.functionXMin, state.functionXMax,
                minimumValue, maximumValue,
                {static_cast<double>(plot.left), static_cast<double>(plot.top),
                    static_cast<double>(plot.right), static_cast<double>(plot.bottom)});
#if defined(_DEBUG)
        if (functionAnalysis && state.functionEnabled)
        {
            const auto mappedX = previewFunctionMapper.MapX(
                functionAnalysis->pointX);
            const auto evaluated = EvaluableFunction::Create(
                state.functionExpression, state.functionXMin,
                state.functionXMax);
            const auto evaluation = evaluated
                ? evaluated->Evaluate(functionAnalysis->pointX)
                : FunctionExpression::EvaluationResult{};
            const std::optional<double> pointY = evaluation.valid
                ? std::optional<double>{evaluation.value} : std::nullopt;
            const auto mappedY = pointY
                ? previewFunctionMapper.MapY(*pointY) : std::nullopt;
            std::wostringstream fields;
            fields << L"path=" << diagnosticPath
                << L" domain=[" << state.functionXMin << L","
                << state.functionXMax << L"] display=["
                << previewFunctionMapper.y.minimum << L","
                << previewFunctionMapper.y.maximum << L"] plot=["
                << plot.left << L"," << plot.top << L","
                << plot.right << L"," << plot.bottom << L"] client=["
                << previewRect.left << L"," << previewRect.top << L","
                << previewRect.right << L"," << previewRect.bottom << L"]"
                << L" pointMath=(" << functionAnalysis->pointX << L","
                << pointY.value_or(NAN) << L") pointPixel=("
                << mappedX.value_or(NAN) << L"," << mappedY.value_or(NAN)
                << L") mapperValid=" << (previewFunctionMapper.IsValid() ? 1 : 0);
            LogPR61HotfixDiagnostic(diagnosticPath == L"Transition"
                ? L"TRANSITION_FUNCTION_GEOMETRY"
                : L"FUNCTION_SOURCE_GEOMETRY", fields.str());
        }
#endif
        std::optional<MathematicalAnalysisResult> functionAnalysisResult =
            resolvedAnalysisResult
                ? std::optional<MathematicalAnalysisResult>{
                    *resolvedAnalysisResult}
                : std::nullopt;
        std::optional<Mathematics::RelationPointAnalysis>
            relationAnalysisResult;
        Mathematics::RelationProjectionContext relationProjection;
        const auto parsedPreviewRelation =
            Mathematics::ParseMathematicalRelation(state.functionExpression);
        if (parsedPreviewRelation.valid)
            relationProjection = Mathematics::ResolveRelationProjectionContext(
                parsedPreviewRelation.relation);
        if (projectionValues)
        {
            projectionValues->functionPreviewPlot = {plot.left, plot.top,
                plot.right - plot.left, plot.bottom - plot.top};
            projectionValues->functionPreviewXMinimum =
                previewFunctionMapper.x.minimum;
            projectionValues->functionPreviewXMaximum =
                previewFunctionMapper.x.maximum;
            projectionValues->functionPreviewYMinimum =
                previewFunctionMapper.y.minimum;
            projectionValues->functionPreviewYMaximum =
                previewFunctionMapper.y.maximum;
            projectionValues->functionPreviewIndependentMinimum =
                state.functionXMin;
            projectionValues->functionPreviewIndependentMaximum =
                state.functionXMax;
            projectionValues->functionPreviewProjection =
                relationProjection.kind;
            projectionValues->functionPreviewInteractionValid =
                previewFunctionMapper.IsValid() && functionAnalysis != nullptr &&
                relationProjection.scalarAnalysisSupported;
        }
        if (functionAnalysis && previewFunction.status ==
            FunctionRuntimeStatus::Ready)
        {
            if (parsedPreviewRelation.valid)
            {
                relationAnalysisResult = Mathematics::AnalyzeRelationPoint(
                    parsedPreviewRelation.relation, functionAnalysis->pointX,
                    state.functionXMin, state.functionXMax);
                if (relationProjection.kind == Mathematics::
                        RelationProjectionKind::ExplicitYFromX ||
                    relationProjection.kind == Mathematics::
                        RelationProjectionKind::PiecewiseYFromX)
                {
                    const auto evaluable = EvaluableFunction::Create(
                        state.functionExpression, state.functionXMin,
                        state.functionXMax);
                    if (evaluable && !functionAnalysisResult)
                        functionAnalysisResult = EvaluateAnalysis(*evaluable,
                            *functionAnalysis);
                }
            }
        }
        if (previewFunction.status == FunctionRuntimeStatus::Ready &&
            !previewFunction.sample.geometry.segments.empty() &&
            !previewFunction.sample.geometry.segments.front().points.empty())
        {
            const auto& sample =
                previewFunction.sample.geometry.segments.front().points.front();
            FunctionCartesianDiagnosticContext diagnostic{L"Preview",
                state.chartType, previewXMode, previewDataSeries ?
                    previewDataSeries->points.size() : 0,
                state.functionXMin, state.functionXMax,
                sample.x, sample.y,
                static_cast<int>(state.functionViewportMode)};
            for (const auto& asymptote :
                previewFunction.sample.geometry.asymptotes)
            {
                if (asymptote.kind == FunctionSampling::FunctionAsymptoteKind::Vertical &&
                    !std::isfinite(diagnostic.verticalAsymptote))
                    diagnostic.verticalAsymptote = asymptote.value;
                if (asymptote.kind == FunctionSampling::FunctionAsymptoteKind::Horizontal &&
                    !std::isfinite(diagnostic.horizontalAsymptote))
                    diagnostic.horizontalAsymptote = asymptote.value;
            }
            ReportFunctionCartesianMappingContractFailure(diagnostic,
                previewFunctionMapper);
        }
        std::vector<POINT> points(static_cast<size_t>(count));
        for (int index = 0; index < count; ++index)
        {
            const double pointY = state.chartType == 2
                ? staticValueY(values[static_cast<size_t>(index)]) : valueY(index);
            points[index] = { static_cast<LONG>(std::lround(previewXLayout.positions[index])), static_cast<LONG>(std::lround(pointY)) };
        }
        std::vector<Animation::AnimatedLinePoint> lineAnimatedGeometry;
        if (state.chartType == 1)
        {
            const bool aboveBelow = state.aboveBelowMeanEnabled && state.colorRule.mode == ColorRules::ColorMode::Unified && validMean;
            std::vector<POINT> areaPoints(static_cast<size_t>(count));
            for (int index = 0; index < count; ++index)
            {
                areaPoints[index] = { points[index].x, static_cast<LONG>(std::lround(staticValueY(values[static_cast<size_t>(index)]))) };
            }

            std::vector<Animation::AnimatedLinePoint> lineSource;
            lineSource.reserve(areaPoints.size());
            for (int index = 0; index < count; ++index)
            {
                lineSource.push_back({ static_cast<float>(areaPoints[index].x), static_cast<float>(areaPoints[index].y), values[static_cast<size_t>(index)] });
            }
            std::vector<std::vector<Animation::AnimatedLinePoint>> animatedSegments;
            std::size_t segmentBegin = 0;
            for (std::size_t index = 1; index <= lineSource.size(); ++index)
            {
                if (index != lineSource.size() &&
                    displaySegmentStarts[index] == 0) continue;
                std::vector<Animation::AnimatedLinePoint> sourceSegment(
                    lineSource.begin() + segmentBegin,
                    lineSource.begin() + index);
                auto animated = Animation::BuildAnimatedLineGeometry(
                    sourceSegment, renderState, static_cast<float>(plot.left),
                    static_cast<float>(plot.right),
                    static_cast<float>(plot.bottom), minimumValue);
                lineAnimatedGeometry.insert(lineAnimatedGeometry.end(),
                    animated.begin(), animated.end());
                animatedSegments.push_back(std::move(animated));
                segmentBegin = index;
            }
            const Animation::AnimatedLineDomain sdDomain =
                Animation::ResolveAnimatedLineDomain(lineAnimatedGeometry);
            if (state.sdBandEnabled && standardDeviationInterval.valid && sdDomain.valid)
            {
                Scale previewScale;
                previewScale.SetRange(minimumValue, maximumValue);
                previewScale.SetArea(static_cast<float>(plot.top),
                    static_cast<float>(plot.bottom - plot.top));
                previewStandardDeviationGeometry = BuildStandardDeviationBandGeometry(
                    standardDeviationInterval, sdDomain.left, sdDomain.right,
                    previewScale, {static_cast<float>(plot.left), static_cast<float>(plot.top),
                        static_cast<float>(plot.right - plot.left), static_cast<float>(plot.bottom - plot.top)});
            }
            DrawPreviewStandardDeviationBandFill(hdc, plot, state,
                previewStandardDeviationGeometry, regionAlpha);
            for (const auto& animatedSegment : animatedSegments)
            {
                DrawPreviewMeanDifferenceArea(hdc, plot, animatedSegment, state,
                    static_cast<float>(statistics.mean), meanY(), regionAlpha);
                for (size_t index = 1; index < animatedSegment.size(); ++index)
                {
                    const auto& start = animatedSegment[index - 1];
                    const auto& end = animatedSegment[index];
                    if (!aboveBelow) DrawPreviewStyledLine(hdc, state.lineStyle, static_cast<int>(std::lround(start.x)), static_cast<int>(std::lround(start.y)), static_cast<int>(std::lround(end.x)), static_cast<int>(std::lround(end.y)), 1, primary);
                    else
                    {
                        const MeanSegmentSplit split = SplitLineSegmentAtMean({ start.x, start.y, start.value }, { end.x, end.y, end.value }, static_cast<float>(statistics.mean));
                        for (int segmentIndex = 0; segmentIndex < split.count; ++segmentIndex)
                        {
                            const MeanColoredSegment& segment = split.segments[segmentIndex];
                            DrawPreviewStyledLine(hdc, state.lineStyle, static_cast<int>(std::lround(segment.x0)), static_cast<int>(std::lround(segment.y0)), static_cast<int>(std::lround(segment.x1)), static_cast<int>(std::lround(segment.y1)), 1,
                                PreviewStateColor(segment.side == MeanSide::Above ? state.aboveMeanColor : state.belowMeanColor, overlayAlpha * 100.0));
                        }
                    }
                }
            }
        }
        std::vector<bool> outliers;
        if (state.chartType == 2) outliers = DetectOutliers(values, OutlierDetectionModeFromFilterValue(state.outlierDetectionMode), static_cast<float>(state.outlierIqrThreshold), static_cast<float>(state.outlierZThreshold));

        std::vector<double> regressionX;
        LinearRegressionResult scatterRegression;
        RegressionPresentationState scatterRegressionPresentation;
        std::vector<ResidualSegment> scatterResiduals;
        if (state.chartType == 2 && count >= 2)
        {
            regressionX.reserve(values.size());
            for (const auto& point : previewDataSeries->points) regressionX.push_back(point.x);
            scatterRegressionPresentation = BuildRegressionPresentationState(
                regressionX, values, state.regressionResidualThresholdMultiplier,
                values.size());
            scatterRegression = scatterRegressionPresentation.fit;
            if (ShouldEnableResidualLines(state.regressionEnabled != 0,
                    state.residualLinesEnabled != 0, scatterRegression.valid))
            {
                scatterResiduals = BuildResidualSegments(regressionX, values, scatterRegression);
            }
        }

        const auto scatterPointProgress = [&](size_t index)
        {
            float localProgress = renderState.GetItemProgress(index, static_cast<size_t>(count));
            if (renderState.style == Animation::AnimationStyle::Sweep &&
                renderState.revealMode == Animation::RevealMode::Simultaneous)
            {
                if (previewXMode == DataModel::XLayoutMode::Numeric)
                {
                    const float frontierIndex = count > 1 ? renderState.progress * static_cast<float>(count - 1) : 0.0f;
                    localProgress = static_cast<float>(index) <= frontierIndex ? 1.0f : 0.0f;
                }
                else
                {
                    const float frontier = static_cast<float>(plot.left) +
                        static_cast<float>(plot.right - plot.left) * renderState.progress;
                    localProgress = static_cast<float>(points[index].x) <= frontier ? 1.0f : 0.0f;
                }
            }
            return localProgress;
        };

        // Match ScatterChart's overlay order and current logical-X domain:
        // regression, residuals, observations, then the mean overlay.
        if (state.chartType == 2 && state.regressionEnabled && scatterRegression.valid &&
            std::isfinite(scatterRegression.slope) && std::isfinite(scatterRegression.intercept))
        {
            const PlotArea previewPlot{ static_cast<float>(plot.left), static_cast<float>(plot.top),
                static_cast<float>(plot.right - plot.left), static_cast<float>(plot.bottom - plot.top) };
            const AnimatedRegressionVisibility regressionVisibility =
                BuildAnimatedRegressionVisibility(renderState,
                    previewXLayout.domain.minimum, previewXLayout.domain.maximum,
                    static_cast<float>(previewXLayout.dataLeft),
                    static_cast<float>(previewXLayout.dataRight));
            Scale regressionScale;
            regressionScale.SetRange(minimumValue, maximumValue);
            regressionScale.SetArea(static_cast<float>(plot.top),
                static_cast<float>(plot.bottom - plot.top));
            if (regressionVisibility.visible &&
                state.regressionResidualBandEnabled &&
                scatterRegressionPresentation.residualSpread.valid)
            {
                const RegressionResidualBandGeometry band =
                    BuildRegressionResidualBandGeometry(scatterRegression,
                        scatterRegressionPresentation.residualSpread,
                        state.regressionResidualThresholdMultiplier,
                        regressionVisibility.logicalLeft,
                        regressionVisibility.logicalRight,
                        regressionVisibility.screenLeft,
                        regressionVisibility.screenRight, regressionScale,
                        previewPlot);
                if (band.fillPolygon.size() >= 3 &&
                    state.regressionResidualBandOpacity > 0.0)
                {
                    std::vector<POINT> polygon;
                    polygon.reserve(band.fillPolygon.size());
                    for (const AreaPoint& point : band.fillPolygon)
                        polygon.push_back({static_cast<LONG>(std::lround(point.x)),
                            static_cast<LONG>(std::lround(point.y))});
                    const COLORREF fillColor = PreviewStateColor(
                        state.regressionResidualBandColor,
                        state.regressionResidualBandOpacity *
                            regressionVisibility.overlayAlpha * overlayAlpha);
                    const HBRUSH brush = CreateSolidBrush(fillColor);
                    const HPEN pen = CreatePen(PS_NULL, 0, fillColor);
                    const HGDIOBJ oldBrush = SelectObject(hdc, brush);
                    const HGDIOBJ oldPen = SelectObject(hdc, pen);
                    Polygon(hdc, polygon.data(), static_cast<int>(polygon.size()));
                    SelectObject(hdc, oldPen); SelectObject(hdc, oldBrush);
                    DeleteObject(pen); DeleteObject(brush);
                }
                const auto drawBoundary = [&](const RegressionLineGeometry& boundary)
                {
                    if (!boundary.valid) return;
                    DrawPreviewStyledLine(hdc, 0,
                        static_cast<int>(std::lround(boundary.x0)),
                        static_cast<int>(std::lround(boundary.y0)),
                        static_cast<int>(std::lround(boundary.x1)),
                        static_cast<int>(std::lround(boundary.y1)),
                        (std::max)(static_cast<int>(std::lround(scale)), 1),
                        PreviewStateColor(state.regressionResidualBandColor,
                            regressionVisibility.overlayAlpha * overlayAlpha * 100.0));
                };
                drawBoundary(band.upperBoundary);
                drawBoundary(band.lowerBoundary);
            }
            const RegressionLineGeometry lineGeometry = regressionVisibility.visible
                ? BuildRegressionLineGeometry(scatterRegression,
                    regressionVisibility.logicalLeft,
                    regressionVisibility.logicalRight,
                    regressionVisibility.screenLeft,
                    regressionVisibility.screenRight, regressionScale,
                    previewPlot) : RegressionLineGeometry{};
            if (lineGeometry.valid)
            {
                DrawPreviewStyledLine(hdc, state.regressionStyle,
                    static_cast<int>(std::lround(lineGeometry.x0)), static_cast<int>(std::lround(lineGeometry.y0)),
                    static_cast<int>(std::lround(lineGeometry.x1)), static_cast<int>(std::lround(lineGeometry.y1)),
                    (std::max)(static_cast<int>(std::lround(state.regressionWidth * scale)), 1),
                    PreviewStateColor(state.regressionColor,
                        state.regressionOpacity * regressionVisibility.overlayAlpha * overlayAlpha));
            }

            const int residualWidth = (std::max)(static_cast<int>(std::lround(state.residualLineWidth * scale)), 1);
            for (const ResidualSegment& segment : scatterResiduals)
            {
                if (segment.index >= points.size() || scatterPointProgress(segment.index) <= 0.0f) continue;

                float residualX0 = static_cast<float>(points[segment.index].x);
                float residualY0 = static_cast<float>(points[segment.index].y);
                float residualX1 = residualX0;
                float residualY1 = static_cast<float>(staticValueY(segment.fittedY));
                if (!std::isfinite(residualY0) || !std::isfinite(residualY1) ||
                    !ClipLineSegmentToPlotArea(previewPlot, residualX0, residualY0, residualX1, residualY1))
                {
                    continue;
                }

                const double residualAlpha = state.residualLineOpacity *
                    renderState.GetItemAlpha(segment.index, static_cast<size_t>(count)) * fitAlpha;
                if (residualAlpha <= 0.0) continue;
                DrawPreviewStyledLine(hdc, state.residualLineStyle,
                    static_cast<int>(std::lround(residualX0)), static_cast<int>(std::lround(residualY0)),
                    static_cast<int>(std::lround(residualX1)), static_cast<int>(std::lround(residualY1)),
                    residualWidth, PreviewStateColor(state.residualLineColor, residualAlpha));
            }
        }

        bool hasVisibleLineMarkers = true;
        float visibleLineLeft = static_cast<float>(plot.left);
        float visibleLineRight = static_cast<float>(plot.right);
        if (state.chartType == 1)
        {
            hasVisibleLineMarkers = renderState.style == Animation::AnimationStyle::Grow
                ? lineAnimatedGeometry.size() == static_cast<size_t>(count)
                : lineAnimatedGeometry.size() >= 2;
            if (hasVisibleLineMarkers)
            {
                visibleLineLeft = lineAnimatedGeometry.front().x;
                visibleLineRight = lineAnimatedGeometry.back().x;
            }
        }
        bool strictlyIncreasingLineX = true;
        for (int index = 1; index < count; ++index)
            if (points[index].x <= points[index - 1].x) { strictlyIncreasingLineX = false; break; }
        const float observationSpan = count > 1 ? static_cast<float>(count - 1) : 0.0f;
        const float observationBegin = renderState.style == Animation::AnimationStyle::CenterExpand
            ? observationSpan * (0.5f - renderState.progress * 0.5f) : 0.0f;
        const float observationEnd = renderState.style == Animation::AnimationStyle::CenterExpand
            ? observationSpan * (0.5f + renderState.progress * 0.5f) : observationSpan * renderState.progress;
        for (int index = 0; index < count; ++index)
        {
            const bool lineMarkerInRange = strictlyIncreasingLineX
                ? points[index].x >= visibleLineLeft && points[index].x <= visibleLineRight
                : static_cast<float>(index) >= observationBegin && static_cast<float>(index) <= observationEnd;
            if (state.chartType == 1 && (!hasVisibleLineMarkers || !lineMarkerInRange))
            {
                continue;
            }
            const float scatterProgress = state.chartType == 2 ? scatterPointProgress(static_cast<size_t>(index)) : 1.0f;
            if (state.chartType == 2 && scatterProgress <= 0.0f) continue;
            const bool isOutlier = index < static_cast<int>(outliers.size()) && outliers[index];
            const bool isRegressionOutlier = state.chartType == 2 &&
                state.regressionEnabled &&
                state.regressionResidualOutlierHighlightEnabled &&
                static_cast<std::size_t>(index) <
                    scatterRegressionPresentation.outlierFlags.size() &&
                scatterRegressionPresentation.outlierFlags[static_cast<std::size_t>(index)];
            int markerSize = isOutlier ? (std::max)(static_cast<int>(std::lround(state.outlierSize * scale)), 1) : (std::max)(static_cast<int>(std::lround(state.markerSize * scale)), 4);
            if (state.chartType == 2 && (renderState.style == Animation::AnimationStyle::Grow ||
                (renderState.style == Animation::AnimationStyle::Sweep &&
                 renderState.revealMode == Animation::RevealMode::Sequential)))
            {
                markerSize = (std::max)(static_cast<int>(std::lround(markerSize * scatterProgress)), 1);
            }
            COLORREF color = pointColor(index);
            if (state.chartType == 1 && state.aboveBelowMeanEnabled && state.colorRule.mode == ColorRules::ColorMode::Unified && validMean)
            {
                const float markerValue = renderState.style == Animation::AnimationStyle::Grow
                    ? lineAnimatedGeometry[static_cast<size_t>(index)].value
                    : values[static_cast<size_t>(index)];
                color = PreviewStateColor(ClassifyMeanSide(markerValue, static_cast<float>(statistics.mean)) == MeanSide::Above ? state.aboveMeanColor : state.belowMeanColor, overlayAlpha * 100.0);
            }
            if (state.chartType == 2 && isOutlier && state.colorRule.mode == ColorRules::ColorMode::Unified)
                color = PreviewStateColor(state.outlierColor, displayStyles[static_cast<size_t>(index)].opacity * (state.animationEnabled && state.animationMode == 5 ? itemProgress(index) : 1.0));
            if (isRegressionOutlier)
                color = PreviewStateColor(state.outlierColor,
                    displayStyles[static_cast<size_t>(index)].opacity *
                    (state.animationEnabled && state.animationMode == 5 ?
                        itemProgress(index) : 1.0));
            const int markerX = state.chartType == 1 && renderState.style == Animation::AnimationStyle::Grow
                ? static_cast<int>(std::lround(lineAnimatedGeometry[static_cast<size_t>(index)].x)) : points[index].x;
            const int markerY = state.chartType == 1 && renderState.style == Animation::AnimationStyle::Grow
                ? static_cast<int>(std::lround(lineAnimatedGeometry[static_cast<size_t>(index)].y)) : points[index].y;
            DrawMarker(hdc, markerX, markerY, state.markerShape, markerSize, color);
        }
        if (state.curveEnabled && state.curveModel != 0)
        {
            DrawPreviewCurve(hdc, plot, state, previewXLayout, minimumValue,
                maximumValue, previewCurve, scale, overlayAlpha);
            DrawPreviewCurveInfo(hdc, plot, state, previewCurve, scale,
                overlayAlpha);
        }
        if (functionAnalysis && functionAnalysisResult)
            DrawPreviewFunctionIntegral(hdc, plot, state,
                previewFunctionMapper, *functionAnalysis,
                *functionAnalysisResult, overlayAlpha);
        DrawPreviewFunction(hdc, plot, state, previewFunctionMapper,
            previewFunction, scale, overlayAlpha, renderState);
        if (functionAnalysis && relationAnalysisResult)
            DrawPreviewFunctionAnalysisAnnotations(hdc, plot,
                previewFunctionMapper, *functionAnalysis,
                *relationAnalysisResult, scale, overlayAlpha);
        if (state.chartType == 1)
        {
            DrawPreviewStandardDeviationBoundaries(hdc, state,
                previewStandardDeviationGeometry, standardDeviationInterval,
                scale, regionAlpha);
        }
        drawMeanLine();
        if (state.chartType == 2 && state.regressionEnabled &&
            scatterRegression.valid)
        {
            const AnimatedRegressionVisibility visibility =
                BuildAnimatedRegressionVisibility(renderState,
                    previewXLayout.domain.minimum, previewXLayout.domain.maximum,
                    static_cast<float>(previewXLayout.dataLeft),
                    static_cast<float>(previewXLayout.dataRight));
            DrawPreviewRegressionInfo(hdc, plot, state, scatterRegression,
                scale, visibility.annotationAlpha *
                    (state.regressionOpacity / 100.0));
        }
        DrawPreviewAxisText(hdc, canvas, plot, state, previewAxisText, scale, overlayAlpha);
        return;
    }

    const int centerX = (canvas.left + canvas.right) / 2;
    const int centerY = (canvas.top + canvas.bottom) / 2;
    const double outerRadius = (std::max)(static_cast<double>((std::min)(canvasWidth, canvasHeight) / 2 - inset), 2.0);
    const double innerRadius = outerRadius * (std::clamp)(state.innerRadius, 0, 95) / 100.0;
    const double direction = state.direction == 0 ? 1.0 : -1.0;
    const bool drawBorder = state.sliceBorder != 0;
    const int borderWidth = (std::max)(static_cast<int>(std::lround(state.borderWidth * scale)), 1);
    double angle = state.startAngle;
    const auto drawAnimatedSector = [&](int index, double fullInnerRadius, double fullOuterRadius, double sectorStart, double sectorEnd)
    {
        const double localProgress = itemProgress(index);
        if (localProgress <= 0.0 && (state.animationMode == 3 || state.animationMode == 4 || state.animationMode == 7)) return;

        double inner = fullInnerRadius;
        double outer = fullOuterRadius;
        double start = sectorStart;
        double end = sectorEnd;
        if (state.animationMode == 3) // Grow: matches PolarChart::DrawChart().
        {
            outer = inner + (outer - inner) * localProgress;
        }
        else if (state.animationMode == 4) // Sweep: preserve the signed sector span.
        {
            end = start + (end - start) * localProgress;
        }
        else if (state.animationMode == 7) // CenterExpand: expand symmetrically from sector centre.
        {
            const double center = (start + end) * 0.5;
            const double halfSpan = (end - start) * localProgress * 0.5;
            start = center - halfSpan;
            end = center + halfSpan;
        }
        DrawPolarSector(hdc, centerX, centerY, inner, outer, start, end, pointColor(index), drawBorder, borderWidth);
    };
    if (state.polarStyle == 0)
    {
        float total = 0; for (int index = 0; index < count; ++index) total += (std::max)(state.data[index].value, 0.0f);
        for (int index = 0; index < count; ++index)
        {
            const double sweep = 360.0 * (total > 0 ? (std::max)(state.data[index].value, 0.0f) / static_cast<double>(total) : 1.0 / count);
            drawAnimatedSector(index, innerRadius, outerRadius, angle, angle + direction * sweep);
            angle += direction * sweep;
        }
    }
    else
    {
        const double sweep = 360.0 / count;
        for (int index = 0; index < count; ++index)
        {
            const double radius = innerRadius + (outerRadius - innerRadius) * (std::clamp)(state.data[index].value, 0.0f, 100.0f) / 100.0;
            drawAnimatedSector(index, innerRadius, radius, angle, angle + direction * sweep);
            angle += direction * sweep;
        }
    }
}

void PaintPanels(HWND window)
{
    PAINTSTRUCT paint{};
    const HDC deviceContext = BeginPaint(window, &paint);
    RECT client{};
    GetClientRect(window, &client);
    const int width = (std::max)(static_cast<int>(client.right - client.left), 1), height = (std::max)(static_cast<int>(client.bottom - client.top), 1);
    const HDC memoryDC = CreateCompatibleDC(deviceContext);
    const HBITMAP bitmap = CreateCompatibleBitmap(deviceContext, width, height);
    const HGDIOBJ oldBitmap = SelectObject(memoryDC, bitmap);
    const PanelLayout layout = CalculatePanelLayout(client.right - client.left, client.bottom - client.top);

    const HBRUSH navigationBrush = CreateSolidBrush(g_theme.backgroundColor);
    const HBRUSH previewBrush = CreateSolidBrush(g_theme.backgroundColor);
    const HBRUSH inspectorBrush = CreateSolidBrush(g_theme.backgroundColor);
    const HBRUSH separatorBrush = CreateSolidBrush(g_theme.separatorColor);
    FillRect(memoryDC, &layout.navigation, navigationBrush);
    FillRect(memoryDC, &layout.preview, previewBrush);
    FillRect(memoryDC, &layout.inspector, inspectorBrush);

    const EditorState previewState = BuildWorkflowPreviewState();
    RenderPreview(memoryDC, layout.preview, previewState);

    FillRect(memoryDC, &layout.navigationSplitter, separatorBrush);
    FillRect(memoryDC, &layout.inspectorSplitter, separatorBrush);

    DeleteObject(navigationBrush);
    DeleteObject(previewBrush);
    DeleteObject(inspectorBrush);
    DeleteObject(separatorBrush);

    // The preview is deliberately root-rendered behind its transparent STATIC
    // bounds.  Every other root child owns its own surface, so exclude those
    // rectangles from the destination DC before the root memory-DC blit.
    const int savedClip = SaveDC(deviceContext);
    const HWND previewBounds = GetUIControl(kPreviewLabelId);
    for (HWND child = GetWindow(window, GW_CHILD); child != nullptr; child = GetWindow(child, GW_HWNDNEXT))
    {
        if (child == previewBounds || !IsWindowVisible(child)) continue;
        RECT childRect{};
        GetWindowRect(child, &childRect);
        MapWindowPoints(nullptr, window, reinterpret_cast<POINT*>(&childRect), 2);
        ExcludeClipRect(deviceContext, childRect.left, childRect.top, childRect.right, childRect.bottom);
    }
    if (!IsRectEmpty(&paint.rcPaint))
        BitBlt(deviceContext, paint.rcPaint.left, paint.rcPaint.top,
            paint.rcPaint.right - paint.rcPaint.left,
            paint.rcPaint.bottom - paint.rcPaint.top, memoryDC,
            paint.rcPaint.left, paint.rcPaint.top, SRCCOPY);
    RestoreDC(deviceContext, savedClip);
    SelectObject(memoryDC, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(memoryDC);
    EndPaint(window, &paint);
}

void RepaintTheme(HWND window)
{
    RecreateInputFillBrush();
    EnumChildWindows(window, InstallThemedInput, 0);
    RefreshInspectorPaint(window, true);
}
void ChooseThemeColor(HWND window, COLORREF& color)
{
    CHOOSECOLORW dialog{ sizeof(dialog) }; dialog.hwndOwner = window; dialog.rgbResult = color; dialog.lpCustColors = g_customColors; dialog.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (ChooseColorW(&dialog)) { color = dialog.rgbResult; RepaintTheme(window); MarkUIPreferencesDirty(); }
}

POINT CurvePointToClient(HWND window, const RECT& rect, float x, float y)
{
    const int inset = ScaleByDpi(window, 12);
    return { rect.left + inset + static_cast<int>(std::lround(x * ((rect.right - rect.left) - inset * 2))),
        rect.bottom - inset - static_cast<int>(std::lround(y * ((rect.bottom - rect.top) - inset * 2))) };
}

TangentPolar TangentVectorToPolar(float dx, float dy)
{
    return { static_cast<float>(std::atan2(dy, dx) * 180.0 / 3.14159265358979323846), std::sqrt(dx * dx + dy * dy) };
}
void TangentPolarToVector(float angle, float length, float& dx, float& dy)
{
    const float radians = angle * 3.14159265358979323846f / 180.0f; dx = std::cos(radians) * length; dy = std::sin(radians) * length;
}
void ConstrainNodeTangents(SerializedAnimationCurve& curve, uint32_t index)
{
    auto& node = curve.nodes[index];
    if (index) { const float low = curve.nodes[index - 1].x - node.x; node.inDx = low <= 0.0f ? std::clamp(node.inDx, low, 0.0f) : 0.0f; } else { node.inDx = 0; node.inDy = 0; }
    if (index + 1 < curve.count) { const float high = curve.nodes[index + 1].x - node.x; node.outDx = high >= 0.0f ? std::clamp(node.outDx, 0.0f, high) : 0.0f; } else { node.outDx = 0; node.outDy = 0; }
    node.y = std::clamp(node.y, 0.0f, 1.0f);
}

float ClampIntermediateNodeTime(const SerializedAnimationCurve& curve, uint32_t index, float requested)
{
    constexpr float epsilon = .01f;
    if (index == 0) return 0.0f;
    if (index + 1 >= curve.count) return 1.0f;
    const float previous = curve.nodes[index - 1].x, next = curve.nodes[index + 1].x;
    const float low = previous + epsilon, high = next - epsilon;
    if (!std::isfinite(requested) || low > high)
    {
        return curve.nodes[index].x;
    }
    return std::clamp(requested, low, high);
}

LRESULT CALLBACK CurveEditorProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    const auto isWorkflowHosted = [window]()
    {
        wchar_t className[64]{};
        const HWND parent = GetParent(window);
        return parent && GetClassNameW(parent, className,
            static_cast<int>(std::size(className))) > 0 &&
            wcscmp(className, L"BasicS.WorkflowProjectionPage") == 0;
    };
    const auto updateCurve = [window, &isWorkflowHosted](int x, int y)
    {
        RECT rect{}; GetClientRect(window, &rect);
        const float inset = static_cast<float>(ScaleByDpi(window, 12));
        const float width = (std::max)(static_cast<float>(rect.right - rect.left) - inset * 2.0f, 1.0f);
        const float height = (std::max)(static_cast<float>(rect.bottom - rect.top) - inset * 2.0f, 1.0f);
        const float normalizedX = std::clamp((x - inset) / width, 0.0f, 1.0f);
        const float normalizedY = std::clamp((rect.bottom - inset - y) / height, 0.0f, 1.0f);
        const LONG_PTR dragged = GetWindowLongPtrW(window, GWLP_USERDATA);
        const auto cancelInvalidDrag = [window]() { if (GetCapture() == window) ReleaseCapture(); SetWindowLongPtrW(window, GWLP_USERDATA, 0); };
        const uint32_t count = g_editingState.animationCurve.count;
        if (!EnsureCurveSelection(window, g_editingState.animationCurve, L"DragMove") || (dragged >= 100 && dragged < 200 && static_cast<uint32_t>(dragged - 100) >= count) || (dragged == 200 && g_selectedCurveNode <= 0) || (dragged == 201 && static_cast<uint32_t>(g_selectedCurveNode + 1) >= count)) { cancelInvalidDrag(); return; }
        if (dragged >= 100 && dragged < 200)
        {
            const uint32_t index = static_cast<uint32_t>(dragged - 100); auto& node = g_editingState.animationCurve.nodes[index];
            node.x = ClampIntermediateNodeTime(g_editingState.animationCurve, index, normalizedX); node.y = normalizedY; g_selectedCurveNode = static_cast<int>(index);
        }
        else if (dragged == 200 || dragged == 201)
        {
            auto& node = g_editingState.animationCurve.nodes[g_selectedCurveNode]; float dx = normalizedX - node.x, dy = normalizedY - node.y;
            if (dragged == 200) { node.inDx = dx; node.inDy = dy; if ((node.flags & kCurveTangentAligned) && g_selectedCurveNode + 1 < static_cast<int>(count)) { const float length = std::sqrt(node.outDx * node.outDx + node.outDy * node.outDy); const float magnitude = std::sqrt(dx * dx + dy * dy); if (magnitude > 1e-5f) { node.outDx = -dx / magnitude * length; node.outDy = -dy / magnitude * length; } } }
            else { node.outDx = dx; node.outDy = dy; if ((node.flags & kCurveTangentAligned) && g_selectedCurveNode > 0) { const float length = std::sqrt(node.inDx * node.inDx + node.inDy * node.inDy); const float magnitude = std::sqrt(dx * dx + dy * dy); if (magnitude > 1e-5f) { node.inDx = -dx / magnitude * length; node.inDy = -dy / magnitude * length; } } }
            ConstrainNodeTangents(g_editingState.animationCurve, static_cast<uint32_t>(g_selectedCurveNode));
        }
        else if (dragged == 1)
        {
            g_editingState.animationCurve.nodes[0].outDx = std::clamp(normalizedX, 0.0f, 1.0f);
            g_editingState.animationCurve.nodes[0].outDy = normalizedY;
        }
        else
        {
            g_editingState.animationCurve.nodes[1].inDx = std::clamp(normalizedX - 1.0f, -1.0f, 0.0f);
            g_editingState.animationCurve.nodes[1].inDy = normalizedY - 1.0f;
        }
        g_editorDirty = true;
        const HWND root = g_rootWindow; const auto& selectedNode = g_editingState.animationCurve.nodes[g_selectedCurveNode]; const TangentPolar incoming = TangentVectorToPolar(selectedNode.inDx, selectedNode.inDy), outgoing = TangentVectorToPolar(selectedNode.outDx, selectedNode.outDy);
        const int controls[] = { kCurveNodeTimeId, kCurveNodeValueId, kCurveInXId, kCurveInYId, kCurveOutXId, kCurveOutYId };
        const float values[] = { selectedNode.x, selectedNode.y, incoming.angle, incoming.length, outgoing.angle, outgoing.length };
        g_updatingControls = true; for (int index = 0; index < 6; ++index) if (IsWindow(GetUIControl(controls[index]))) SetWindowTextW(GetUIControl(controls[index]), std::to_wstring(values[index]).c_str()); g_updatingControls = false;
        InvalidateRect(window, nullptr, FALSE);
        if (!isWorkflowHosted()) { RECT rootClient{}; GetClientRect(root, &rootClient); const int previewLeft = g_panelLayout.navigationWidth + kSplitterVisualWidth; const int previewRight = (std::max)(previewLeft, static_cast<int>(rootClient.right) - g_panelLayout.inspectorWidth); const RECT previewRect{ previewLeft, 0, previewRight, rootClient.bottom }; InvalidateRect(root, &previewRect, FALSE); }
        SendMessageW(GetParent(window), WM_COMMAND,
            MAKEWPARAM(GetDlgCtrlID(window), EN_CHANGE),
            reinterpret_cast<LPARAM>(window));
    };
    switch (message)
    {
    case WM_PAINT:
    {
        if (!EnsureCurveSelection(window, g_editingState.animationCurve, L"CurvePaint")) { InvalidateRect(window, nullptr, FALSE); }
        PAINTSTRUCT paint{}; HDC screenDC = BeginPaint(window, &paint); RECT rect{}; GetClientRect(window, &rect);
        const int width = (std::max)(static_cast<int>(rect.right - rect.left), 1), height = (std::max)(static_cast<int>(rect.bottom - rect.top), 1);
        HDC dc = CreateCompatibleDC(screenDC); HBITMAP bitmap = CreateCompatibleBitmap(screenDC, width, height); HGDIOBJ oldBitmap = SelectObject(dc, bitmap);
        HBRUSH background = CreateSolidBrush(g_theme.inputFillColor); FillRect(dc, &rect, background); DeleteObject(background);
        HPEN grid = CreatePen(PS_SOLID, 1, g_theme.separatorColor); HGDIOBJ old = SelectObject(dc, grid);
        for (int index = 1; index < 4; ++index) { const int x = rect.left + (rect.right - rect.left) * index / 4; const int y = rect.top + (rect.bottom - rect.top) * index / 4; MoveToEx(dc, x, rect.top, nullptr); LineTo(dc, x, rect.bottom); MoveToEx(dc, rect.left, y, nullptr); LineTo(dc, rect.right, y); }
        SelectObject(dc, old); DeleteObject(grid);
        const int inset = ScaleByDpi(window, 12), handleRadius = ScaleByDpi(window, 4);
        HPEN reference = CreatePen(PS_DOT, 1, g_theme.buttonBorderColor); old = SelectObject(dc, reference); MoveToEx(dc, inset, rect.bottom - inset, nullptr); LineTo(dc, rect.right - inset, inset); SelectObject(dc, old); DeleteObject(reference);
        const auto& first = g_editingState.animationCurve.nodes[0]; const auto& last = g_editingState.animationCurve.nodes[g_editingState.animationCurve.count - 1];
        const POINT p0 = CurvePointToClient(window, rect, first.x, first.y), p1 = CurvePointToClient(window, rect, first.x + first.outDx, first.y + first.outDy), p2 = CurvePointToClient(window, rect, last.x + last.inDx, last.y + last.inDy), p3 = CurvePointToClient(window, rect, last.x, last.y);
        HPEN tangent = CreatePen(PS_SOLID, 1, g_theme.buttonBorderColor); old = SelectObject(dc, tangent); MoveToEx(dc, p0.x, p0.y, nullptr); LineTo(dc, p1.x, p1.y); MoveToEx(dc, p2.x, p2.y, nullptr); LineTo(dc, p3.x, p3.y); SelectObject(dc, old); DeleteObject(tangent);
        HPEN curve = CreatePen(PS_SOLID, 2, g_theme.inputTextColor); old = SelectObject(dc, curve); POINT previous = p0;
        for (int index = 1; index <= 64; ++index) { const float x = static_cast<float>(index) / 64.0f; const POINT point = CurvePointToClient(window, rect, x, EvaluateAnimationCurve(g_editingState.animationCurve, x)); MoveToEx(dc, previous.x, previous.y, nullptr); LineTo(dc, point.x, point.y); previous = point; }
        SelectObject(dc, old); DeleteObject(curve);
        HBRUSH handle = CreateSolidBrush(g_theme.buttonFillColor); for (const POINT point : { p0, p1, p2, p3 }) { RECT handleRect{ point.x - handleRadius, point.y - handleRadius, point.x + handleRadius + 1, point.y + handleRadius + 1 }; FillRect(dc, &handleRect, handle); FrameRect(dc, &handleRect, reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH))); }
        const auto& selected = g_editingState.animationCurve.nodes[g_selectedCurveNode]; const POINT selectedPoint = CurvePointToClient(window, rect, selected.x, selected.y), selectedIn = CurvePointToClient(window, rect, selected.x + selected.inDx, selected.y + selected.inDy), selectedOut = CurvePointToClient(window, rect, selected.x + selected.outDx, selected.y + selected.outDy); MoveToEx(dc, selectedPoint.x, selectedPoint.y, nullptr); LineTo(dc, selectedIn.x, selectedIn.y); MoveToEx(dc, selectedPoint.x, selectedPoint.y, nullptr); LineTo(dc, selectedOut.x, selectedOut.y); Ellipse(dc, selectedIn.x-handleRadius, selectedIn.y-handleRadius, selectedIn.x+handleRadius+1, selectedIn.y+handleRadius+1); Ellipse(dc, selectedOut.x-handleRadius, selectedOut.y-handleRadius, selectedOut.x+handleRadius+1, selectedOut.y+handleRadius+1);
        for (uint32_t index = 0; index < g_editingState.animationCurve.count; ++index) { const auto& node = g_editingState.animationCurve.nodes[index]; const POINT point = CurvePointToClient(window, rect, node.x, node.y); RECT nodeRect{ point.x - handleRadius - 1, point.y - handleRadius - 1, point.x + handleRadius + 2, point.y + handleRadius + 2 }; FillRect(dc, &nodeRect, index == static_cast<uint32_t>(g_selectedCurveNode) ? reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)) : handle); FrameRect(dc, &nodeRect, reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH))); }
        const float markerTime = static_cast<float>(GetCurrentPreviewTime(g_editingState)); const POINT marker = CurvePointToClient(window, rect, markerTime, EvaluateAnimationCurve(g_editingState.animationCurve, markerTime)); Ellipse(dc, marker.x - handleRadius, marker.y - handleRadius, marker.x + handleRadius + 1, marker.y + handleRadius + 1); DeleteObject(handle);
        BitBlt(screenDC, 0, 0, width, height, dc, 0, 0, SRCCOPY); SelectObject(dc, oldBitmap); DeleteObject(bitmap); DeleteDC(dc);
        EndPaint(window, &paint); return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_LBUTTONDOWN:
    {
        if (!EnsureCurveSelection(window, g_editingState.animationCurve, L"MouseDown")) return 0;
        RECT rect{}; GetClientRect(window, &rect); const auto& first = g_editingState.animationCurve.nodes[0]; const auto& last = g_editingState.animationCurve.nodes[g_editingState.animationCurve.count - 1]; const POINT p1 = CurvePointToClient(window, rect, first.x + first.outDx, first.y + first.outDy), p2 = CurvePointToClient(window, rect, last.x + last.inDx, last.y + last.inDy);
        const int x = static_cast<int>(static_cast<short>(LOWORD(lParam))), y = static_cast<int>(static_cast<short>(HIWORD(lParam))); const auto distance = [x,y](POINT p) { const int dx=x-p.x, dy=y-p.y; return dx*dx+dy*dy; };
        const int hitRadius = ScaleByDpi(window, 12); const auto& selected = g_editingState.animationCurve.nodes[g_selectedCurveNode]; if (distance(CurvePointToClient(window, rect, selected.x + selected.inDx, selected.y + selected.inDy)) <= hitRadius * hitRadius) { SetWindowLongPtrW(window, GWLP_USERDATA, 200); SetCapture(window); return 0; } if (distance(CurvePointToClient(window, rect, selected.x + selected.outDx, selected.y + selected.outDy)) <= hitRadius * hitRadius) { SetWindowLongPtrW(window, GWLP_USERDATA, 201); SetCapture(window); return 0; } for (uint32_t index = 0; index < g_editingState.animationCurve.count; ++index) { if (distance(CurvePointToClient(window, rect, g_editingState.animationCurve.nodes[index].x, g_editingState.animationCurve.nodes[index].y)) <= hitRadius * hitRadius) { g_selectedCurveNode = static_cast<int>(index); if (!isWorkflowHosted()) { UpdateControlsFromState(g_rootWindow, g_editingState); RefreshInspectorLayout(g_rootWindow); } SetWindowLongPtrW(window, GWLP_USERDATA, 100 + index); SetCapture(window); return 0; } } if (distance(p1) <= hitRadius * hitRadius || distance(p2) <= hitRadius * hitRadius) { SetWindowLongPtrW(window, GWLP_USERDATA, distance(p1) <= distance(p2) ? 1 : 2); SetCapture(window); return 0; }
        break;
    }
    case WM_LBUTTONDBLCLK:
        SendMessageW(g_rootWindow, WM_COMMAND,
            MAKEWPARAM(kCurveAddPointId, BN_CLICKED), 0);
        SendMessageW(GetParent(window), WM_COMMAND,
            MAKEWPARAM(GetDlgCtrlID(window), EN_CHANGE),
            reinterpret_cast<LPARAM>(window));
        return 0;
    case WM_MOUSEMOVE: if (GetCapture() == window) { updateCurve(static_cast<int>(static_cast<short>(LOWORD(lParam))), static_cast<int>(static_cast<short>(HIWORD(lParam)))); return 0; } break;
    case WM_LBUTTONUP: if (GetCapture() == window) { updateCurve(static_cast<int>(static_cast<short>(LOWORD(lParam))), static_cast<int>(static_cast<short>(HIWORD(lParam)))); ReleaseCapture(); SetWindowLongPtrW(window, GWLP_USERDATA, 0); return 0; } break;
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
        // The shared curve editor has no middle-button gesture. In a hosted
        // workspace tab, consume it here so Canvas pan can never steal capture.
        return 0;
    case WM_CAPTURECHANGED: case WM_CANCELMODE: SetWindowLongPtrW(window, GWLP_USERDATA, 0); return 0;
    case WM_NCDESTROY: SetWindowLongPtrW(window, GWLP_USERDATA, 0); return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (g_openEditorMessage != 0 && message == g_openEditorMessage)
    {
        if (IsIconic(window)) ShowWindow(window, SW_RESTORE);
        else ShowWindow(window, SW_SHOW);
        BringWindowToTop(window);
        SetForegroundWindow(window);
        SetFocus(window);
        return 0;
    }

    switch (message)
    {
    case WM_NCCREATE:
    {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        const auto* role = static_cast<const Workflow::WindowClientRole*>(
            create ? create->lpCreateParams : nullptr);
        return role && *role == Workflow::WindowClientRole::LegacyEditor
            ? TRUE : FALSE;
    }
    case WM_CREATE:
    {
        const auto policy = Workflow::ChildPolicyFor(
            Workflow::WindowClientRole::LegacyEditor);
        if (!policy.createLegacyControls || policy.createOpenWorkflowButton)
            return -1;
        g_rootWindow = window;
        g_uiControls.clear();
        RecreateInputFillBrush();
        CreatePanels(window);
        RefreshInspectorLayout(window);
        return 0;
    }

    case WM_PARENTNOTIFY:
        if (LOWORD(wParam) == WM_CREATE)
        {
            const HWND created = reinterpret_cast<HWND>(lParam);
            // This is the only implicit registry path.  It exists for legacy
            // controls born directly under the root before PageContainer
            // migration.  ComboBox implementation windows (ComboLBox/edit
            // children/popups) and all other descendants must never enter the
            // Inspector registry; page/dynamic controls register explicitly.
            if (ShouldRegisterImplicitInspectorControl(window, created))
                RegisterUIControl(created);
        }
        else if (LOWORD(wParam) == WM_DESTROY)
            for (auto it = g_uiControls.begin(); it != g_uiControls.end(); ) it = it->second == reinterpret_cast<HWND>(lParam) ? g_uiControls.erase(it) : std::next(it);
        break;

    case WM_SIZE:
        RefreshInspectorLayout(window);
        InvalidateRect(window, nullptr, FALSE);
        return 0;

    case WM_DPICHANGED:
        // ScaleByDpi and wrapped-text measurement query the current HWND DPI.
        // Re-run the same visibility/layout/scroll pipeline after it changes.
        RefreshInspectorLayout(window);
        InvalidateRect(window, nullptr, FALSE);
        return 0;

    case WM_SETCURSOR:
    {
        if (g_activeSplitter != ActiveSplitter::None)
        {
            SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(kSizeWeCursorResourceId)));
            return TRUE;
        }
        POINT point{};
        GetCursorPos(&point);
        ScreenToClient(window, &point);
        RECT client{};
        GetClientRect(window, &client);
        if (HitTestSplitter(CalculatePanelLayout(client.right, client.bottom), point.x, point.y) != ActiveSplitter::None)
        {
            SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(kSizeWeCursorResourceId)));
            return TRUE;
        }
        break;
    }

    case WM_LBUTTONDOWN:
    {
        const int mouseX = static_cast<int>(static_cast<short>(LOWORD(lParam)));
        const int mouseY = static_cast<int>(static_cast<short>(HIWORD(lParam)));
        RECT client{};
        GetClientRect(window, &client);
        const ActiveSplitter splitter = HitTestSplitter(CalculatePanelLayout(client.right, client.bottom), mouseX, mouseY);
        if (splitter == ActiveSplitter::None) break;
        g_activeSplitter = splitter;
        g_splitterDragStartX = mouseX;
        g_splitterDragStartNavigationWidth = g_panelLayout.navigationWidth;
        g_splitterDragStartInspectorWidth = g_panelLayout.inspectorWidth;
        SetCapture(window);
        return 0;
    }

    case WM_MOUSEMOVE:
        if (g_activeSplitter != ActiveSplitter::None)
        {
            const int mouseX = static_cast<int>(static_cast<short>(LOWORD(lParam)));
            const int delta = mouseX - g_splitterDragStartX;
            if (g_activeSplitter == ActiveSplitter::NavigationPreview)
                g_panelLayout.navigationWidth = g_splitterDragStartNavigationWidth + delta;
            else
                g_panelLayout.inspectorWidth = g_splitterDragStartInspectorWidth - delta;
            RECT client{};
            GetClientRect(window, &client);
            ClampPanelWidths(client.right);
            LayoutPanels(window, client.right, client.bottom);
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        break;

    case WM_LBUTTONUP:
        if (g_activeSplitter != ActiveSplitter::None)
        {
            g_activeSplitter = ActiveSplitter::None;
            if (GetCapture() == window) ReleaseCapture();
            MarkUIPreferencesDirty();
            return 0;
        }
        break;

    case WM_CAPTURECHANGED:
    case WM_CANCELMODE:
        g_activeSplitter = ActiveSplitter::None;
        return 0;

    case WM_VSCROLL:
    {
        int position = g_inspectorScrollOffset;
        switch (LOWORD(wParam)) { case SB_LINEUP: position -= 24; break; case SB_LINEDOWN: position += 24; break; case SB_PAGEUP: position -= 120; break; case SB_PAGEDOWN: position += 120; break; case SB_THUMBTRACK: case SB_THUMBPOSITION: position = HIWORD(wParam); break; }
        g_inspectorScrollOffset = (std::clamp)(position, 0, g_inspectorScrollMaximum);
        if (g_currentPage == EditorPage::Settings || g_currentPage == EditorPage::Animation || g_currentPage == EditorPage::Data || g_currentPage == EditorPage::Chart || g_currentPage == EditorPage::Style)
        {
            const int pageId = g_currentPage == EditorPage::Settings ? kSettingsPageId : g_currentPage == EditorPage::Animation ? kAnimationPageId : g_currentPage == EditorPage::Data ? kDataPageId : g_currentPage == EditorPage::Chart ? kChartPageId : kStylePageId;
            SetWindowPos(GetUIControl(pageId), nullptr, 0, -g_inspectorScrollOffset, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            if (const HWND viewport = GetUIControl(kInspectorViewportId))
                InvalidateRect(viewport, nullptr, FALSE);
            return 0;
        }
        RECT client{}; GetClientRect(window, &client); g_batchInspectorLayout = true; LayoutPanels(window, client.right, client.bottom); g_batchInspectorLayout = false;
        const PanelLayout layout = CalculatePanelLayout(client.right, client.bottom); RedrawWindow(window, &layout.inspector, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN); return 0;
    }

    case WM_MOUSEWHEEL:
        g_inspectorScrollOffset = (std::clamp)(g_inspectorScrollOffset - GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA * 48, 0, g_inspectorScrollMaximum);
        if (g_currentPage == EditorPage::Settings || g_currentPage == EditorPage::Animation || g_currentPage == EditorPage::Data || g_currentPage == EditorPage::Chart || g_currentPage == EditorPage::Style)
        {
            const int pageId = g_currentPage == EditorPage::Settings ? kSettingsPageId : g_currentPage == EditorPage::Animation ? kAnimationPageId : g_currentPage == EditorPage::Data ? kDataPageId : g_currentPage == EditorPage::Chart ? kChartPageId : kStylePageId;
            SetWindowPos(GetUIControl(pageId), nullptr, 0, -g_inspectorScrollOffset, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            if (const HWND viewport = GetUIControl(kInspectorViewportId))
                InvalidateRect(viewport, nullptr, FALSE);
            return 0;
        }
        { RECT client{}; GetClientRect(window, &client); g_batchInspectorLayout = true; LayoutPanels(window, client.right, client.bottom); g_batchInspectorLayout = false; const PanelLayout layout = CalculatePanelLayout(client.right, client.bottom); RedrawWindow(window, &layout.inspector, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN); }
        return 0;

    case WM_PAINT:
        PaintPanels(window);
        return 0;

    case WM_ERASEBKGND:
        // PaintPanels owns every root-rendered pixel. Suppress the registered
        // class brush so no COLOR_WINDOW frame can appear before the themed
        // double-buffered paint; PaintPanels explicitly clips native child HWNDs.
        return 1;

    case WM_DESTROY:
        g_workflowBinding.Clear();
        g_workflowRuntime = nullptr;
        g_workflowActiveName.clear();
        g_workflowFormalName.clear();
        g_workflowLegacySeed.reset();
        g_lastWorkflowFormalProjection.reset();
        g_workflowSeedCaptureAttempted = false;
        g_workflowSeedPolicy.Reset();
        CloseWorkflowWindow();
        CloseFunctionEditor();
        CloseMatrixEditor();
        KillTimer(window, kPreviewTimerId);
        KillTimer(window, kHostPreviewPollTimerId);
        g_hostPreviewPollingStarted = false;
        g_previewPlaying = false;
        if (g_preferencesDirty) SaveUIPreferences();
        if (g_inputFillBrush) { DeleteObject(g_inputFillBrush); g_inputFillBrush = nullptr; }
        return 0;

    case WM_NCDESTROY:
        RemovePropW(window, kDataVisualizationEditorWindowMarker);
        if (window == g_rootWindow) { g_uiControls.clear(); g_rootWindow = nullptr; }
        break;

    case WM_CTLCOLOREDIT:
    {
        const HWND control = reinterpret_cast<HWND>(lParam);
        if (IsInputControl(control))
        {
            const bool disabled = !IsWindowEnabled(control);
            const bool readOnly = (GetWindowLongPtrW(control, GWL_STYLE) & ES_READONLY) != 0;
            const COLORREF fill = disabled ? BlendColors(g_theme.inputFillColor, g_theme.backgroundColor, 45) : (readOnly ? BlendColors(g_theme.inputFillColor, g_theme.backgroundColor, 82) : g_theme.inputFillColor);
            const COLORREF text = disabled ? BlendColors(g_theme.inputTextColor, g_theme.backgroundColor, 45) : g_theme.inputTextColor;
            SetBkMode(reinterpret_cast<HDC>(wParam), OPAQUE);
            SetBkColor(reinterpret_cast<HDC>(wParam), fill);
            SetTextColor(reinterpret_cast<HDC>(wParam), text);
            if (!disabled && g_inputFillBrush) return reinterpret_cast<LRESULT>(g_inputFillBrush);
            SetDCBrushColor(reinterpret_cast<HDC>(wParam), fill);
            return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
        }
        break;
    }

    case WM_CTLCOLORLISTBOX:
        SetBkMode(reinterpret_cast<HDC>(wParam), OPAQUE);
        SetBkColor(reinterpret_cast<HDC>(wParam), g_theme.inputFillColor);
        SetTextColor(reinterpret_cast<HDC>(wParam), g_theme.inputTextColor);
        return reinterpret_cast<LRESULT>(g_inputFillBrush ? g_inputFillBrush : GetStockObject(WHITE_BRUSH));

    case WM_CTLCOLORBTN:
        SetBkMode(reinterpret_cast<HDC>(wParam), OPAQUE);
        SetBkColor(reinterpret_cast<HDC>(wParam), g_theme.buttonFillColor);
        SetTextColor(reinterpret_cast<HDC>(wParam), g_theme.buttonTextColor);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam), g_theme.buttonFillColor);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));

    case WM_CTLCOLORSTATIC:
        if (reinterpret_cast<HWND>(lParam) == GetDlgItem(window, kPreviewLabelId))
        {
            SetBkMode(reinterpret_cast<HDC>(wParam), TRANSPARENT);
            return reinterpret_cast<LRESULT>(GetStockObject(NULL_BRUSH));
        }
        SetBkMode(reinterpret_cast<HDC>(wParam), OPAQUE);
        SetBkColor(reinterpret_cast<HDC>(wParam), g_theme.backgroundColor);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam), g_theme.backgroundColor);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));

    case WM_DRAWITEM:
    {
        const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
        if (item->CtlID == kBackgroundPreviewId || item->CtlID == kSeparatorPreviewId || item->CtlID == kButtonFillPreviewId || item->CtlID == kButtonBorderPreviewId || item->CtlID == kButtonTextPreviewId || item->CtlID == kInputFillPreviewId || item->CtlID == kInputBorderPreviewId || item->CtlID == kInputTextPreviewId)
        {
            COLORREF color = g_theme.backgroundColor;
            if (item->CtlID == kSeparatorPreviewId) color = g_theme.separatorColor;
            else if (item->CtlID == kButtonFillPreviewId) color = g_theme.buttonFillColor;
            else if (item->CtlID == kButtonBorderPreviewId) color = g_theme.buttonBorderColor;
            else if (item->CtlID == kButtonTextPreviewId) color = g_theme.buttonTextColor;
            else if (item->CtlID == kInputFillPreviewId) color = g_theme.inputFillColor;
            else if (item->CtlID == kInputBorderPreviewId) color = g_theme.inputBorderColor;
            else if (item->CtlID == kInputTextPreviewId) color = g_theme.inputTextColor;
            const HBRUSH brush = CreateSolidBrush(color);
            FillRect(item->hDC, &item->rcItem, brush); DeleteObject(brush); FrameRect(item->hDC, &item->rcItem, reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH))); return TRUE;
        }
        if (item->CtlType == ODT_BUTTON &&
            IsEditorColorSwatch(item->hwndItem, item->CtlID))
        {
            const uint32_t color = static_cast<uint32_t>(GetWindowLongPtrW(item->hwndItem, GWLP_USERDATA));
            const HBRUSH brush = CreateSolidBrush(static_cast<COLORREF>(
                ColorCodec::InternalRgbToColorRef(color)));
            FillRect(item->hDC, &item->rcItem, brush); DeleteObject(brush); FrameRect(item->hDC, &item->rcItem, reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH))); return TRUE;
        }
        if (item->CtlType == ODT_BUTTON)
        {
            DrawThemedButton(*item, g_theme);
            return TRUE;
        }
        if (item->CtlType == ODT_COMBOBOX)
        {
            DrawThemedComboItem(*item, g_theme);
            return TRUE;
        }
        break;
    }

    case WM_MEASUREITEM:
    {
        auto* item = reinterpret_cast<MEASUREITEMSTRUCT*>(lParam);
        if (item->CtlType == ODT_COMBOBOX) { item->itemHeight = ScaleByDpi(window, 20); return TRUE; }
        break;
    }

    case WM_TIMER:
        if (wParam == kHostPreviewPollTimerId)
        {
            if (IsWindowVisible(window) || WorkflowProjectionNeedsHostProgress())
                UpdateHostPreviewProgress(window);
            return 0;
        }
        if (wParam == kPreviewTimerId && g_previewPlaying)
        {
            const ULONGLONG now = GetTickCount64();
            g_previewPlaybackTime += static_cast<double>(now - g_previewPlaybackTick) / 1000.0 / g_previewDurationSeconds;
            g_previewPlaybackTick = now;
            if (g_previewPlaybackTime >= 1.0) { if (g_previewLoop) g_previewPlaybackTime = std::fmod(g_previewPlaybackTime, 1.0); else { g_previewPlaybackTime = 1.0; g_previewPlaying = false; KillTimer(window, kPreviewTimerId); } }
            InvalidateRect(GetDlgItem(window, kCurveEditorId), nullptr, FALSE); RECT client{}; GetClientRect(window, &client); const PanelLayout layout = CalculatePanelLayout(client.right, client.bottom); InvalidateRect(window, &layout.preview, FALSE);
            return 0;
        }
        break;

    case kStartHostPreviewSynchronizationMessage:
        // RegisterPlugin is registration-only.  Defer all focus-object and
        // track reads until InitializePlugin has completed and the Host has
        // returned to its normal message loop.
        if (g_pluginInitialized && window == g_rootWindow && IsWindow(window) &&
            g_editHandle != nullptr && !g_hostPreviewPollingStarted)
        {
            g_hostPreviewPollingStarted = true;
            SetTimer(window, kHostPreviewPollTimerId, 100, nullptr);
            UpdateHostPreviewProgress(window);
        }
        return 0;

    case WM_COMMAND:
    {
        const int controlId = LOWORD(wParam);
        const HWND commandSender = reinterpret_cast<HWND>(lParam);
        // PageContainer forwards the original sender HWND.  Reject a live-ID
        // collision instead of routing a notification by numeric ID alone.
        if (!IsExpectedCommandSender(controlId, commandSender)) return 0;
        if (controlId == kUILanguageComboId && HIWORD(wParam) == CBN_SELCHANGE)
        {
            SetUILanguage(SendMessageW(GetDlgItem(window, kUILanguageComboId), CB_GETCURSEL, 0, 0) == 1 ? UILanguage::TraditionalChinese : UILanguage::English);
            ApplyLocalizedStrings(window);
            RebuildDataRows(window);
            RefreshInspectorLayout(window);
            MarkUIPreferencesDirty();
            return 0;
        }
        if (!g_updatingControls && controlId == kBackgroundImageEnabledId &&
            HIWORD(wParam) == BN_CLICKED)
        {
            g_editingState.backgroundImageEnabled = SendMessageW(commandSender,
                BM_GETCHECK, 0, 0) == BST_CHECKED;
            g_editorDirty = true; UpdateControlsFromState(window, g_editingState, false);
            RefreshInspectorLayout(window); UpdatePreview(window); return 0;
        }
        if (!g_updatingControls && controlId == kBackgroundImageFitComboId &&
            HIWORD(wParam) == CBN_SELCHANGE)
        {
            const int selection = static_cast<int>(SendMessageW(commandSender,
                CB_GETCURSEL, 0, 0));
            if (selection >= 0 && selection <= 3)
            {
                g_editingState.backgroundImageFitMode =
                    static_cast<BackgroundImageFitMode>(selection);
                g_editorDirty = true; ApplyLocalizedStrings(window);
                RefreshInspectorLayout(window); UpdatePreview(window);
            }
            return 0;
        }
        if (!g_updatingControls && controlId == kBackgroundImagePathEditId &&
            HIWORD(wParam) == EN_CHANGE)
        {
            const int length = GetWindowTextLengthW(commandSender);
            std::wstring path(static_cast<size_t>((std::max)(length, 0)) + 1, L'\0');
            if (length > 0) GetWindowTextW(commandSender, path.data(), length + 1);
            path.resize(static_cast<size_t>((std::max)(length, 0)));
            g_editingState.backgroundImagePath = std::move(path);
            g_editorDirty = true; UpdateBackgroundImageStatus(g_editingState);
            UpdatePreview(window); return 0;
        }
        if (!g_updatingControls &&
            (controlId == kBackgroundImageOpacityEditId ||
             controlId == kBackgroundImageScaleEditId) && HIWORD(wParam) == EN_CHANGE)
        {
            wchar_t text[64]{}; GetWindowTextW(commandSender, text,
                static_cast<int>(std::size(text)));
            double value = 0;
            const double minimum = controlId == kBackgroundImageOpacityEditId ? 0 : 1;
            const double maximum = controlId == kBackgroundImageOpacityEditId ? 100 : 400;
            if (TryParseNumber(text, minimum, maximum, value))
            {
                if (controlId == kBackgroundImageOpacityEditId)
                    g_editingState.backgroundImageOpacity = value;
                else g_editingState.backgroundImageScale = value;
                g_editorDirty = true; UpdatePreview(window);
            }
            return 0;
        }
        if (controlId == kBackgroundImageBrowseId && HIWORD(wParam) == BN_CLICKED)
        {
            wchar_t path[32768]{};
            if (!g_editingState.backgroundImagePath.empty())
                wcsncpy_s(path, g_editingState.backgroundImagePath.c_str(), _TRUNCATE);
            const wchar_t filter[] = L"Image Files (*.png;*.jpg;*.jpeg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0PNG Files (*.png)\0*.png\0JPEG Files (*.jpg;*.jpeg)\0*.jpg;*.jpeg\0BMP Files (*.bmp)\0*.bmp\0All Files (*.*)\0*.*\0\0";
            OPENFILENAMEW dialog{ sizeof(dialog) }; dialog.hwndOwner = window;
            dialog.lpstrFilter = filter; dialog.lpstrFile = path;
            dialog.nMaxFile = static_cast<DWORD>(std::size(path));
            dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
            if (GetOpenFileNameW(&dialog))
            {
                g_editingState.backgroundImagePath = path;
                g_editingState.backgroundImageEnabled = 1;
                g_editorDirty = true; UpdateControlsFromState(window, g_editingState, false);
                RefreshInspectorLayout(window); UpdatePreview(window);
            }
            return 0;
        }
        if (!g_updatingControls && controlId == kValueModeComboId &&
            HIWORD(wParam) == CBN_SELCHANGE)
        {
            const int selection = static_cast<int>(SendMessageW(
                GetUIControl(kValueModeComboId), CB_GETCURSEL, 0, 0));
            if (selection >= 0 && selection <= 3)
            {
                g_editingState.valueMode =
                    DataTransform::ValueModeFromHostValue(selection);
                g_editorDirty = true;
                UpdateValueModeUI();
                RefreshInspectorLayout(window);
                UpdatePreview(window);
            }
            return 0;
        }
        if (!g_updatingControls && controlId == kDataXModeComboId && HIWORD(wParam) == CBN_SELCHANGE)
        {
            const int selection = static_cast<int>(SendMessageW(GetUIControl(kDataXModeComboId), CB_GETCURSEL, 0, 0));
            if (selection >= 0 && selection <= 1)
            {
                // Mode changes never mutate stored X values.  A fresh state is
                // already initialized to ordinal 0..N-1 by XData::State.
                g_editingState.xData.mode = static_cast<XData::Mode>(selection);
                g_editorDirty = true;
                RebuildDataRows(window);
                RefreshInspectorLayout(window);
                UpdatePreview(window); // Gate C preview intentionally remains ordinal.
            }
            return 0;
        }
        if (!g_updatingControls && controlId == kCurveEnabledId &&
            HIWORD(wParam) == BN_CLICKED)
        {
            g_editingState.curveEnabled = SendMessageW(GetUIControl(controlId),
                BM_GETCHECK, 0, 0) == BST_CHECKED;
            g_editorDirty = true; RefreshInspectorLayout(window); UpdatePreview(window);
            return 0;
        }
        if (!g_updatingControls && controlId == kCurveModelComboId &&
            HIWORD(wParam) == CBN_SELCHANGE)
        {
            const int selection = static_cast<int>(SendMessageW(GetUIControl(controlId),
                CB_GETCURSEL, 0, 0));
            if (selection >= 0 && selection <= 3)
            {
                g_editingState.curveModel = selection; g_editorDirty = true;
                RefreshInspectorLayout(window); UpdatePreview(window);
            }
            return 0;
        }
        if (!g_updatingControls && controlId == kCurveFitModeComboId &&
            HIWORD(wParam) == CBN_SELCHANGE)
        {
            const int selection = static_cast<int>(SendMessageW(GetUIControl(controlId),
                CB_GETCURSEL, 0, 0));
            if (selection >= 0 && selection <= 1)
            {
                g_editingState.curveFitMode = selection;
                g_editorDirty = true;
                RefreshInspectorLayout(window);
                UpdatePreview(window);
            }
            return 0;
        }
        if (!g_updatingControls && controlId == kPolynomialDegreeComboId &&
            HIWORD(wParam) == CBN_SELCHANGE)
        {
            const int selection = static_cast<int>(SendMessageW(GetUIControl(controlId),
                CB_GETCURSEL, 0, 0));
            if (selection >= 0 && selection <= 3)
            { g_editingState.polynomialDegree = selection + 2; g_editorDirty = true;
              RefreshInspectorLayout(window); UpdatePreview(window); }
            return 0;
        }
        if (!g_updatingControls && HIWORD(wParam) == EN_CHANGE &&
            controlId >= kManualCoefficientEditBaseId &&
            controlId < kManualCoefficientEditBaseId + 6)
        {
            const int index = controlId - kManualCoefficientEditBaseId;
            wchar_t text[96]{};
            GetWindowTextW(GetUIControl(controlId), text, static_cast<int>(std::size(text)));
            double value = 0.0;
            if (TryParseNumber(text, -1.0e9, 1.0e9, value))
            {
                g_editingState.manualCurveCoefficients[index] = value;
                g_editorDirty = true;
                UpdatePreview(window);
            }
            return 0;
        }
        if (!g_updatingControls && controlId == kUseFittedParametersId &&
            HIWORD(wParam) == BN_CLICKED)
        {
            if (g_editingState.curveModel == 1 || g_editingState.curveModel == 2)
            {
                if (const auto series = BuildCurrentDisplayDataSeries(g_editingState))
                {
                    EditorState automaticState = g_editingState;
                    automaticState.curveFitMode = 0;
                    const CurveResult fitted = BuildPreviewCurve(automaticState, *series);
                    const int coefficientCount = g_editingState.curveModel == 1 ? 2 :
                        g_editingState.polynomialDegree + 1;
                    if (fitted.valid && fitted.metadata.coefficients.size() >=
                        static_cast<std::size_t>(coefficientCount))
                    {
                        for (int index = 0; index < coefficientCount; ++index)
                            g_editingState.manualCurveCoefficients[index] =
                                fitted.metadata.coefficients[static_cast<std::size_t>(index)];
                        g_editingState.curveFitMode = 1;
                        g_editorDirty = true;
                        UpdateControlsFromState(window, g_editingState, false);
                        RefreshInspectorLayout(window);
                        UpdatePreview(window);
                    }
                }
            }
            return 0;
        }
        if (!g_updatingControls && controlId == kMovingAverageWindowEditId &&
            HIWORD(wParam) == EN_CHANGE)
        {
            wchar_t text[32]{}; GetWindowTextW(GetUIControl(controlId), text,
                static_cast<int>(std::size(text)));
            int value = 0;
            if (TryParseInteger(text, 2, 100, value))
            { g_editingState.movingAverageWindow = value; g_editorDirty = true; UpdatePreview(window); }
            return 0;
        }
        if (!g_updatingControls && HIWORD(wParam) == BN_CLICKED &&
            (controlId == kShowCurveEquationId ||
             controlId == kShowCurveRSquaredId ||
             controlId == kShowAdjustedCurveRSquaredId))
        {
            const int checked = SendMessageW(GetUIControl(controlId), BM_GETCHECK,
                0, 0) == BST_CHECKED;
            if (controlId == kShowCurveEquationId) g_editingState.showCurveEquation = checked;
            else if (controlId == kShowCurveRSquaredId) g_editingState.showCurveRSquared = checked;
            else g_editingState.showAdjustedCurveRSquared = checked;
            g_editorDirty = true; RefreshInspectorLayout(window); UpdatePreview(window);
            return 0;
        }
        if (!g_updatingControls && controlId == kCurveInfoPositionComboId &&
            HIWORD(wParam) == CBN_SELCHANGE)
        {
            const int selection = static_cast<int>(SendMessageW(GetUIControl(controlId),
                CB_GETCURSEL, 0, 0));
            if (selection >= 0 && selection <= 3)
            { g_editingState.curveInfoPosition = selection; g_editorDirty = true; UpdatePreview(window); }
            return 0;
        }
        if (!g_updatingControls && HIWORD(wParam) == EN_CHANGE &&
            (controlId == kCurveWidthEditId || controlId == kCurveOpacityEditId ||
             controlId == kCurveInfoSizeEditId))
        {
            wchar_t text[32]{}; GetWindowTextW(GetUIControl(controlId), text,
                static_cast<int>(std::size(text)));
            double value = 0.0;
            const double minimum = controlId == kCurveWidthEditId ? .5 :
                controlId == kCurveOpacityEditId ? 0.0 : 8.0;
            const double maximum = controlId == kCurveWidthEditId ? 20.0 :
                controlId == kCurveOpacityEditId ? 100.0 : 48.0;
            if (TryParseNumber(text, minimum, maximum, value))
            {
                if (controlId == kCurveWidthEditId) g_editingState.curveWidth = value;
                else if (controlId == kCurveOpacityEditId) g_editingState.curveOpacity = value;
                else g_editingState.curveInfoSize = value;
                g_editorDirty = true; UpdatePreview(window);
            }
            return 0;
        }
        if (!g_updatingControls && controlId == kBarBaselineModeComboId && HIWORD(wParam) == CBN_SELCHANGE)
        {
            const int selection = static_cast<int>(SendMessageW(GetUIControl(controlId), CB_GETCURSEL, 0, 0));
            if (selection >= 0 && selection <= 3)
            {
                g_editingState.barBaselineMode = BarPresentation::BaselineModeFromHostValue(selection);
                g_editorDirty = true; RefreshInspectorLayout(window); UpdatePreview(window);
            }
            return 0;
        }
        if (!g_updatingControls && controlId == kCustomBarBaselineEditId && HIWORD(wParam) == EN_CHANGE)
        {
            wchar_t text[64]{}; GetWindowTextW(GetUIControl(controlId), text, static_cast<int>(std::size(text)));
            double value = 0.0;
            if (TryParseNumber(text, -1000000.0, 1000000.0, value))
            { g_editingState.customBarBaseline = value; g_editorDirty = true; UpdatePreview(window); }
            return 0;
        }
        if (!g_updatingControls && controlId == kBarColorModeComboId && HIWORD(wParam) == CBN_SELCHANGE)
        {
            const int selection = static_cast<int>(SendMessageW(GetUIControl(controlId), CB_GETCURSEL, 0, 0));
            if (selection >= 0 && selection <= 2)
            {
                g_editingState.barColorMode = BarPresentation::BarColorModeFromHostValue(selection);
                g_editorDirty = true; RefreshInspectorLayout(window); UpdatePreview(window);
            }
            return 0;
        }
        size_t xRowIndex = 0;
        if (!g_updatingControls && HIWORD(wParam) == EN_CHANGE &&
            TryResolveXDataRowNotification(commandSender, controlId,
                xRowIndex))
        {
            const size_t index = xRowIndex;
            if (index < g_editingState.data.size())
            {
                wchar_t text[128]{}; GetWindowTextW(g_dataRows[index].xEdit, text, static_cast<int>(std::size(text)));
                double value = 0.0;
                if (TryParseNumber(text, -(std::numeric_limits<double>::max)(), (std::numeric_limits<double>::max)(), value) && std::isfinite(value))
                {
                    if (g_editingState.xData.values[index] != value)
                    {
                        g_editingState.xData.values[index] = value;
                        g_editorDirty = true;
                        // RenderPreview rebuilds DataSeries, NumericXDomain,
                        // regression, residuals, Mean Area and SD span from
                        // editingState on every invalidated preview paint.
                        UpdatePreview(window);
                    }
                }
            }
            return 0;
        }
        size_t dataRowIndex = 0;
        int dataRowKind = -1;
        if (!g_updatingControls && TryResolveDataRowNotification(commandSender,
                controlId, dataRowIndex, dataRowKind))
        {
            const size_t index = dataRowIndex;
            const int kind = dataRowKind;
            if (index < g_editingState.data.size())
            {
                if (kind == 0 && HIWORD(wParam) == EN_CHANGE)
                {
                    wchar_t text[64]{}; GetWindowTextW(g_dataRows[index].valueEdit, text, 64); double value = 0.0;
                    const double floatLimit = static_cast<double>((std::numeric_limits<float>::max)());
                    if (TryParseNumber(text, -floatLimit, floatLimit, value))
                    {
                        const float converted = static_cast<float>(value);
                        if (std::isfinite(converted)) { g_editingState.data[index].value = converted; g_editorDirty = true; UpdatePreview(window); }
                    }
                    return 0;
                }
                if (kind == 1 && HIWORD(wParam) == BN_CLICKED)
                {
                    COLORREF color = static_cast<COLORREF>(ColorCodec::InternalRgbToColorRef(
                        g_editingState.data[index].color));
                    CHOOSECOLORW dialog{ sizeof(dialog) }; dialog.hwndOwner = window; dialog.rgbResult = color; dialog.lpCustColors = g_customColors; dialog.Flags = CC_FULLOPEN | CC_RGBINIT;
                    if (ChooseColorW(&dialog)) { g_editingState.data[index].color = ColorCodec::ColorRefToInternalRgb(static_cast<uint32_t>(dialog.rgbResult)); g_editorDirty = true; RebuildDataRows(window); UpdatePreview(window); }
                    return 0;
                }
                if (kind == 2 && HIWORD(wParam) == EN_CHANGE)
                {
                    wchar_t text[64]{}; GetWindowTextW(g_dataRows[index].opacityEdit, text, 64); int opacity = 0;
                    if (TryParseInteger(text, 0, 100, opacity)) { g_editingState.data[index].opacity = opacity; g_editorDirty = true; UpdatePreview(window); }
                    return 0;
                }
                if (kind == 3 && HIWORD(wParam) == BN_CLICKED)
                {
                    if (g_editingState.data.size() == 1) { SetStatus(window, L"At least one data row is required"); return 0; }
                    for (size_t xIndex = index; xIndex + 1 < g_editingState.data.size(); ++xIndex)
                        g_editingState.xData.values[xIndex] = g_editingState.xData.values[xIndex + 1];
                    g_editingState.xData.values[g_editingState.data.size() - 1] = static_cast<double>(g_editingState.data.size() - 1);
                    g_editingState.data.erase(g_editingState.data.begin() + index); g_editorDirty = true; RebuildDataRows(window); RefreshInspectorLayout(window); UpdatePreview(window); return 0;
                }
            }
        }
        if (!g_updatingControls && controlId == kButtonCornerRadiusEditId && HIWORD(wParam) == EN_CHANGE)
        {
            wchar_t text[16]{};
            GetWindowTextW(GetDlgItem(window, kButtonCornerRadiusEditId), text, static_cast<int>(std::size(text)));
            int radius = 0;
            if (TryParseInteger(text, 0, 20, radius)) { g_theme.buttonCornerRadius = radius; RepaintTheme(window); MarkUIPreferencesDirty(); }
            return 0;
        }
        if (!g_updatingControls && controlId == kInputCornerRadiusEditId && HIWORD(wParam) == EN_CHANGE)
        {
            wchar_t text[16]{};
            GetWindowTextW(GetDlgItem(window, kInputCornerRadiusEditId), text, static_cast<int>(std::size(text)));
            int radius = 0;
            if (TryParseInteger(text, 0, 20, radius)) { g_theme.inputCornerRadius = radius; RepaintTheme(window); MarkUIPreferencesDirty(); }
            return 0;
        }
        if (HIWORD(wParam) == BN_CLICKED)
        {
            switch (LOWORD(wParam))
            {
            case kBackgroundChooseId: ChooseThemeColor(window, g_theme.backgroundColor); return 0;
            case kSeparatorChooseId: ChooseThemeColor(window, g_theme.separatorColor); return 0;
            case kButtonFillChooseId: ChooseThemeColor(window, g_theme.buttonFillColor); return 0;
            case kButtonBorderChooseId: ChooseThemeColor(window, g_theme.buttonBorderColor); return 0;
            case kButtonTextChooseId: ChooseThemeColor(window, g_theme.buttonTextColor); return 0;
            case kInputFillChooseId: ChooseThemeColor(window, g_theme.inputFillColor); return 0;
            case kInputBorderChooseId: ChooseThemeColor(window, g_theme.inputBorderColor); return 0;
            case kInputTextChooseId: ChooseThemeColor(window, g_theme.inputTextColor); return 0;
            case kResetThemeId:
            {
                g_theme = DefaultUITheme();
                g_panelLayout = {};
                RefreshInspectorLayout(window);
                RepaintTheme(window);
                MarkUIPreferencesDirty();
                return 0;
            }

            case kDataButtonId: SetCurrentPage(window, EditorPage::Data); return 0;
            case kChartButtonId: SetCurrentPage(window, EditorPage::Chart); return 0;
            case kStyleButtonId: SetCurrentPage(window, EditorPage::Style); return 0;
            case kAnimationButtonId: SetCurrentPage(window, EditorPage::Animation); return 0;
            case kSettingsButtonId: SetCurrentPage(window, EditorPage::Settings); return 0;
            case kWorkflowButtonId:
                CaptureWorkflowLegacySeedOnce();
                ShowWorkflowWindow(window, NavigateFromWorkflow, window);
                return 0;

            case kRefreshButtonId:
                KillTimer(window, kPreviewTimerId); g_previewPlaying = false;
                RefreshEditingState(window);
                return 0;

            case kApplyButtonId:
                KillTimer(window, kPreviewTimerId); g_previewPlaying = false;
                ApplyEditingState(window);
                return 0;

            case kStyleApplyChangesButtonId:
                KillTimer(window, kPreviewTimerId); g_previewPlaying = false;
                ApplyEditingState(window);
                return 0;

            case kDataRefreshButtonId:
                RefreshEditingState(window);
                return 0;

            case kDataApplyButtonId:
                ApplyEditingState(window);
                return 0;

            case kDataAddButtonId:
                if (g_editingState.data.size() >= 100) { SetStatus(window, L"Maximum 100 data rows"); return 0; }
                g_editingState.data.push_back({ 0.0f, GetDefaultDataColor(g_editingState.data.size()) }); g_editorDirty = true; RebuildDataRows(window); RefreshInspectorLayout(window); UpdatePreview(window); return 0;

            case kDataImportButtonId:
                OpenDataImportWorkflow(window);
                return 0;

            case kCurveResetButtonId:
                g_editingState.animationCurve = DefaultAnimationCurve(); g_selectedCurveNode = 0; g_editorDirty = true; UpdateControlsFromState(window, g_editingState); UpdatePreview(window); return 0;

            case kCurveAddPointId:
            {
                auto& curve = g_editingState.animationCurve;
                if (curve.count < MaxCurveNodes)
                {
                    const uint32_t left = (std::min)(static_cast<uint32_t>(g_selectedCurveNode), curve.count - 2); const auto& a = curve.nodes[left]; const auto& b = curve.nodes[left + 1]; if (b.x - a.x <= .02f) return 0;
                    for (uint32_t i = curve.count; i > left + 1; --i) curve.nodes[i] = curve.nodes[i - 1];
                    const float x = (a.x + b.x) * .5f; curve.nodes[left + 1] = { x, EvaluateAnimationCurve(curve, x), -.08f, 0, .08f, 0, 0 }; ++curve.count; g_selectedCurveNode = static_cast<int>(left + 1); g_editorDirty = true; UpdateControlsFromState(window, g_editingState); UpdatePreview(window);
                }
                return 0;
            }
            case kCurveRemovePointId:
            {
                auto& curve = g_editingState.animationCurve; if (g_selectedCurveNode > 0 && static_cast<uint32_t>(g_selectedCurveNode + 1) < curve.count) { for (uint32_t i = static_cast<uint32_t>(g_selectedCurveNode); i + 1 < curve.count; ++i) curve.nodes[i] = curve.nodes[i + 1]; --curve.count; --g_selectedCurveNode; g_editorDirty = true; UpdateControlsFromState(window, g_editingState); UpdatePreview(window); } return 0;
            }
            case kCurvePlayId:
            {
                wchar_t duration[32]{}; GetWindowTextW(GetDlgItem(window, kCurveDurationId), duration, 32); double value = 0; if (TryParseNumber(duration, .1, 10, value)) g_previewDurationSeconds = value; g_previewLoop = SendMessageW(GetDlgItem(window, kCurveLoopId), BM_GETCHECK, 0, 0) == BST_CHECKED; g_previewPlaybackTime = 0.0; g_previewTimeSource = PreviewTimeSource::LocalPlayback; g_previewPlaying = true; g_previewPlaybackTick = GetTickCount64();
                SetTimer(window, kPreviewTimerId, 16, nullptr); UpdatePreview(window); return 0;
            }
            case kCurveStopId: KillTimer(window, kPreviewTimerId); g_previewPlaying = false; g_previewTimeSource = PreviewTimeSource::ManualProgress; UpdatePreview(window); return 0;

            case kApplyPaletteButtonId:
            {
                const int palette = static_cast<int>(SendMessageW(GetDlgItem(window, kPaletteComboId), CB_GETCURSEL, 0, 0));
                g_editingState.colorRule.mode = ColorRules::ColorMode::Palette; g_editingState.colorRule.palette = palette < 0 ? 0 : static_cast<uint32_t>(palette); g_editorDirty = true; RefreshInspectorLayout(window); UpdatePreview(window);
                return 0;
            }

            case kResetPaletteButtonId:
                g_editingState.colorRule = {}; g_editorDirty = true; UpdateControlsFromState(window, g_editingState); RefreshInspectorLayout(window); UpdatePreview(window);
                return 0;

            case kUnifiedChooseId:
            case kGradientStartChooseId:
            case kGradientEndChooseId:
            {
                uint32_t* target = LOWORD(wParam) == kUnifiedChooseId ? &g_editingState.colorRule.unifiedColor : LOWORD(wParam) == kGradientStartChooseId ? &g_editingState.colorRule.gradientStartColor : &g_editingState.colorRule.gradientEndColor;
                CHOOSECOLORW dialog{ sizeof(dialog) }; dialog.hwndOwner = window; dialog.rgbResult = static_cast<COLORREF>(ColorCodec::InternalRgbToColorRef(*target)); dialog.lpCustColors = g_customColors; dialog.Flags = CC_FULLOPEN | CC_RGBINIT;
                if (ChooseColorW(&dialog)) { *target = ColorCodec::ColorRefToInternalRgb(static_cast<uint32_t>(dialog.rgbResult)); g_editorDirty = true; UpdateControlsFromState(window,g_editingState); UpdatePreview(window); }
                return 0;
            }

            case kBoxFillColorButtonId:
            case kBoxBorderColorButtonId:
            case kBoxMedianColorButtonId:
            case kBoxWhiskerColorButtonId:
            case kMeanLineColorButtonId:
            case kAboveMeanColorButtonId:
            case kBelowMeanColorButtonId:
            case kSdBandColorButtonId:
            case kSdBoundaryColorButtonId:
            case kRegressionColorButtonId:
            case kResidualLineColorButtonId:
            case kRegressionResidualBandColorButtonId:
            case kOutlierColorButtonId:
            case kAxisColorButtonId:
            case kAxisLabelColorButtonId:
            case kAxisTitleColorButtonId:
            case kPositiveBarColorButtonId:
            case kNegativeBarColorButtonId:
            case kCurveColorButtonId:
            case kFunctionColorButtonId:
            case kAsymptoteColorButtonId:
            case kHeatmapLowColorButtonId:
            case kHeatmapHighColorButtonId:
            case kHeatmapValueLabelColorButtonId:
            case kDistributionCurveColorButtonId:
            case kDistributionBaselineColorButtonId:
            case kDistributionMeanColorButtonId:
            case kDistributionSigmaColorButtonId:
            case kDistributionFillColorButtonId:
            case kKdeCurveColorButtonId:
            case kKdeRegionColorButtonId:
            {
                uint32_t* target = controlId == kHeatmapLowColorButtonId ? &g_editingState.heatmapLowColor : controlId == kHeatmapHighColorButtonId ? &g_editingState.heatmapHighColor : controlId == kHeatmapValueLabelColorButtonId ? &g_editingState.heatmapValueLabelColor : controlId == kFunctionColorButtonId ? &g_editingState.functionColor : controlId == kAsymptoteColorButtonId ? &g_editingState.asymptoteColor : controlId == kCurveColorButtonId ? &g_editingState.curveColor : controlId == kPositiveBarColorButtonId ? &g_editingState.positiveBarColor : controlId == kNegativeBarColorButtonId ? &g_editingState.negativeBarColor : controlId == kBoxFillColorButtonId ? &g_editingState.boxFillColor : controlId == kBoxBorderColorButtonId ? &g_editingState.boxBorderColor : controlId == kBoxMedianColorButtonId ? &g_editingState.boxMedianColor : controlId == kBoxWhiskerColorButtonId ? &g_editingState.boxWhiskerColor : controlId == kMeanLineColorButtonId ? &g_editingState.meanLineColor : controlId == kAboveMeanColorButtonId ? &g_editingState.aboveMeanColor : controlId == kBelowMeanColorButtonId ? &g_editingState.belowMeanColor : controlId == kSdBandColorButtonId ? &g_editingState.sdBandColor : controlId == kSdBoundaryColorButtonId ? &g_editingState.sdBoundaryLineColor : controlId == kRegressionColorButtonId ? &g_editingState.regressionColor : controlId == kResidualLineColorButtonId ? &g_editingState.residualLineColor : controlId == kAxisColorButtonId ? &g_editingState.axisColor : controlId == kAxisLabelColorButtonId ? &g_editingState.axisLabelColor : controlId == kAxisTitleColorButtonId ? &g_editingState.axisTitleColor : &g_editingState.outlierColor;
                if (controlId == kDistributionCurveColorButtonId) target = &g_editingState.distributionCurveColor;
                else if (controlId == kDistributionBaselineColorButtonId) target = &g_editingState.distributionBaselineColor;
                else if (controlId == kDistributionMeanColorButtonId) target = &g_editingState.distributionMeanColor;
                else if (controlId == kDistributionSigmaColorButtonId) target = &g_editingState.distributionSigmaColor;
                else if (controlId == kDistributionFillColorButtonId) target = &g_editingState.distributionFillColor;
                else if (controlId == kKdeCurveColorButtonId) target = &g_editingState.kdeCurveColor;
                else if (controlId == kKdeRegionColorButtonId) target = &g_editingState.kdeRegionColor;
                else if (controlId == kRegressionResidualBandColorButtonId)
                    target = &g_editingState.regressionResidualBandColor;
                const bool statisticalColor = controlId == kMeanLineColorButtonId || controlId == kAboveMeanColorButtonId || controlId == kBelowMeanColorButtonId;
                if (statisticalColor) TraceStatisticalColorState(L"PICKER_BEFORE", g_editingState);
                CHOOSECOLORW dialog{ sizeof(dialog) };
                dialog.hwndOwner = window;
                dialog.rgbResult = static_cast<COLORREF>(
                    ColorCodec::InternalRgbToColorRef(*target));
                dialog.lpCustColors = g_customColors;
                dialog.Flags = CC_FULLOPEN | CC_RGBINIT;
                if (ChooseColorW(&dialog))
                {
                    *target = ColorCodec::ColorRefToInternalRgb(
                        static_cast<uint32_t>(dialog.rgbResult));
                    g_editorDirty = true;
                    if (statisticalColor) TraceStatisticalColorState(L"PICKER_AFTER", g_editingState);
                    UpdateControlsFromState(window, g_editingState);
                    UpdatePreview(window);
                }
                return 0;
            }

            case kCancelButtonId:
                KillTimer(window, kPreviewTimerId); g_previewPlaying = false;
                CancelEditingState(window);
                return 0;

            case kFunctionEditorButtonId:
                ShowFunctionEditor(window, MakeFunctionEditorDocument(g_editingState),
                    ApplyFunctionEditorDocument, window);
                return 0;

            }
        }
        if (!g_updatingControls && HIWORD(wParam) == EN_CHANGE && LOWORD(wParam) >= kCurveNodeTimeId && LOWORD(wParam) <= kCurveOutYId)
        {
            const int controlId = LOWORD(wParam); const int controls[] = { kCurveNodeTimeId, kCurveNodeValueId, kCurveInXId, kCurveInYId, kCurveOutXId, kCurveOutYId }; int field = -1; for (int i = 0; i < 6; ++i) if (controls[i] == controlId) field = i;
            wchar_t text[64]{}; GetWindowTextW(GetDlgItem(window, controlId), text, 64); double value = 0; const bool polar = field >= 2; if (field >= 0 && TryParseNumber(text, polar && (field == 2 || field == 4) ? -360.0 : 0.0, polar && (field == 2 || field == 4) ? 360.0 : field == 3 || field == 5 ? 2.0 : 1.0, value))
            {
                auto& curve = g_editingState.animationCurve; auto& node = curve.nodes[g_selectedCurveNode]; if (field == 0) { if (g_selectedCurveNode == 0 || g_selectedCurveNode + 1 == static_cast<int>(curve.count) || value <= curve.nodes[g_selectedCurveNode - 1].x + .01 || value >= curve.nodes[g_selectedCurveNode + 1].x - .01) return 0; node.x = static_cast<float>(value); } else if (field == 1) node.y = static_cast<float>(value); else { TangentPolar in = TangentVectorToPolar(node.inDx,node.inDy), out = TangentVectorToPolar(node.outDx,node.outDy); if (field == 2) in.angle = static_cast<float>(value); if (field == 3) in.length = static_cast<float>(value); if (field == 4) out.angle = static_cast<float>(value); if (field == 5) out.length = static_cast<float>(value); TangentPolarToVector(in.angle,in.length,node.inDx,node.inDy); TangentPolarToVector(out.angle,out.length,node.outDx,node.outDy); } ConstrainNodeTangents(curve, g_selectedCurveNode); g_editorDirty = true; InvalidateRect(GetDlgItem(window,kCurveEditorId),nullptr,FALSE); UpdatePreview(window);
            }
            return 0;
        }
        HandleObjectControlChange(window, LOWORD(wParam), HIWORD(wParam));
        if (!g_updatingControls && g_currentPage == EditorPage::Chart)
        {
            const int id = LOWORD(wParam), notification = HIWORD(wParam);
            if (id == kFunctionEnabledId && notification == BN_CLICKED)
            {
                g_editingState.functionEnabled = SendMessageW(GetUIControl(id),
                    BM_GETCHECK, 0, 0) == BST_CHECKED;
                g_editorDirty = true; UpdateFunctionStatus(g_editingState);
                RefreshInspectorLayout(window); UpdatePreview(window); return 0;
            }
            if (id == kFunctionViewportModeComboId && notification == CBN_SELCHANGE)
            {
                const int selected = static_cast<int>(SendMessageW(GetUIControl(id),
                    CB_GETCURSEL, 0, 0));
                if (selected >= 0 && selected <= 3)
                {
                    g_editingState.functionViewportMode =
                        static_cast<FunctionViewportMode>(selected);
                    g_editorDirty = true;
                    RefreshInspectorLayout(window);
                    UpdatePreview(window);
                }
                return 0;
            }
            if ((id == kFunctionExpressionEditId || id == kFunctionXMinEditId ||
                id == kFunctionXMaxEditId || id == kFunctionViewportYMinEditId ||
                id == kFunctionViewportYMaxEditId) && notification == EN_CHANGE)
            {
                EditorState candidate = g_editingState;
                if (id == kFunctionExpressionEditId)
                {
                    const int length = GetWindowTextLengthW(GetUIControl(id));
                    if (length >= 0 && length <= 512)
                    {
                        candidate.functionExpression.assign(static_cast<std::size_t>(length) + 1, L'\0');
                        const int copied = GetWindowTextW(GetUIControl(id),
                            candidate.functionExpression.data(), length + 1);
                        candidate.functionExpression.resize(static_cast<std::size_t>((std::max)(copied, 0)));
                        g_editingState.functionExpression = candidate.functionExpression;
                        g_editorDirty = true;
                    }
                }
                else
                {
                    wchar_t text[96]{}; GetWindowTextW(GetUIControl(id), text,
                        static_cast<int>(std::size(text))); double value = 0.0;
                    if (TryParseNumber(text, -1.0e9, 1.0e9, value))
                    {
                        if (id == kFunctionXMinEditId) candidate.functionXMin = value;
                        else if (id == kFunctionXMaxEditId) candidate.functionXMax = value;
                        else if (id == kFunctionViewportYMinEditId) candidate.functionViewportYMin = value;
                        else candidate.functionViewportYMax = value;
                        if (candidate.functionXMin < candidate.functionXMax &&
                            candidate.functionViewportYMin < candidate.functionViewportYMax)
                        { g_editingState = candidate; g_editorDirty = true; }
                    }
                }
                UpdateFunctionStatus(g_editingState); UpdatePreview(window); return 0;
            }
        }
        if (!g_updatingControls && g_currentPage == EditorPage::Style)
        {
            const int id = LOWORD(wParam), notification = HIWORD(wParam);
            int* flag = id == kShowXAxisId ? &g_editingState.showXAxis : id == kShowYAxisId ? &g_editingState.showYAxis :
                id == kShowXTicksId ? &g_editingState.showXAxisTicks : id == kShowYTicksId ? &g_editingState.showYAxisTicks :
                id == kShowXLabelsId ? &g_editingState.showXAxisLabels : id == kShowYLabelsId ? &g_editingState.showYAxisLabels : nullptr;
            if (flag != nullptr && notification == BN_CLICKED)
            {
                *flag = SendMessageW(GetUIControl(id), BM_GETCHECK, 0, 0) == BST_CHECKED;
                g_editorDirty = true; RefreshInspectorLayout(window); UpdatePreview(window); return 0;
            }
            if (id == kShowAsymptotesId && notification == BN_CLICKED)
            {
                g_editingState.showAsymptotes = SendMessageW(GetUIControl(id),
                    BM_GETCHECK, 0, 0) == BST_CHECKED;
                g_editorDirty = true; RefreshInspectorLayout(window); UpdatePreview(window); return 0;
            }
            int* mode = id == kAxisLabelColorModeComboId ? &g_editingState.axisLabelColorMode : id == kAxisTitleColorModeComboId ? &g_editingState.axisTitleColorMode : nullptr;
            if (mode != nullptr && notification == CBN_SELCHANGE)
            {
                const int selected = static_cast<int>(SendMessageW(GetUIControl(id), CB_GETCURSEL, 0, 0));
                if (selected >= 0 && selected <= 1) { *mode = selected; g_editorDirty = true; RefreshInspectorLayout(window); UpdatePreview(window); }
                return 0;
            }
            if (notification == EN_CHANGE)
            {
                double* value = id == kAxisWidthEditId ? &g_editingState.axisWidth : id == kAxisOpacityEditId ? &g_editingState.axisOpacity :
                    id == kTickLengthEditId ? &g_editingState.axisTickLength : id == kAxisLabelSizeEditId ? &g_editingState.axisLabelSize : id == kAxisTitleSizeEditId ? &g_editingState.axisTitleSize : nullptr;
                if (value != nullptr)
                {
                    const double minimum = id == kAxisWidthEditId ? .1 : id == kAxisLabelSizeEditId || id == kAxisTitleSizeEditId ? 6.0 : 0.0;
                    const double maximum = id == kAxisWidthEditId ? 10.0 : id == kTickLengthEditId ? 30.0 : id == kAxisLabelSizeEditId ? 72.0 : id == kAxisTitleSizeEditId ? 96.0 : 100.0;
                    wchar_t text[64]{}; GetWindowTextW(GetUIControl(id), text, static_cast<int>(std::size(text))); double parsed = 0;
                    if (TryParseNumber(text, minimum, maximum, parsed)) { *value = parsed; g_editorDirty = true; UpdatePreview(window); }
                    return 0;
                }
            }
        }
        if (!g_updatingControls && LOWORD(wParam) == kColorModeComboId && HIWORD(wParam) == CBN_SELCHANGE)
        {
            const int mode = static_cast<int>(SendMessageW(GetDlgItem(window,kColorModeComboId),CB_GETCURSEL,0,0)); if (mode >= 0 && mode <= 4) { g_editingState.colorRule.mode = static_cast<ColorRules::ColorMode>(mode); g_editorDirty = true; RefreshInspectorLayout(window); UpdatePreview(window); }
        }
        if (!g_updatingControls && LOWORD(wParam) == kPaletteComboId && HIWORD(wParam) == CBN_SELCHANGE && g_editingState.colorRule.mode == ColorRules::ColorMode::Palette)
        {
            const int palette = static_cast<int>(SendMessageW(GetDlgItem(window,kPaletteComboId),CB_GETCURSEL,0,0)); if (palette >= 0 && palette <= 3) { g_editingState.colorRule.palette = static_cast<uint32_t>(palette); g_editorDirty = true; UpdatePreview(window); }
        }
        break;
    }
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

LRESULT CALLBACK WorkflowLauncherProc(HWND window, UINT message,
    WPARAM wParam, LPARAM lParam)
{
    const auto getButton = [window]() noexcept
    {
        return reinterpret_cast<HWND>(GetPropW(window,
            kWorkflowLauncherButtonProperty));
    };
    const auto layoutButton = [window, &getButton]() noexcept
    {
        const HWND button = getButton();
        if (!button || !IsWindow(button)) return;
        RECT client{};
        GetClientRect(window, &client);
        const auto layout = Workflow::CalculateWorkflowLauncherLayout(
            client.right - client.left, client.bottom - client.top,
            GetDpiForWindow(window));
        if (!layout.visible) return;
        MoveWindow(button, layout.x, layout.y, layout.width, layout.height,
            TRUE);
    };

    switch (message)
    {
    case WM_NCCREATE:
    {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        const auto* role = static_cast<const Workflow::WindowClientRole*>(
            create ? create->lpCreateParams : nullptr);
        return role && *role == Workflow::WindowClientRole::WorkflowLauncher
            ? TRUE : FALSE;
    }
    case WM_CREATE:
    {
        const auto policy = Workflow::ChildPolicyFor(
            Workflow::WindowClientRole::WorkflowLauncher);
        if (policy.createLegacyControls || !policy.createOpenWorkflowButton)
            return -1;
        const HWND button = CreateWindowExW(0, L"BUTTON",
            GetString(UIStringKey::OpenWorkflow).data(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(
                kOpenWorkflowButtonId)), GetModuleHandleW(nullptr), nullptr);
        if (!button || !SetPropW(window, kWorkflowLauncherButtonProperty,
                reinterpret_cast<HANDLE>(button)))
        {
            if (button) DestroyWindow(button);
            return -1;
        }
        layoutButton();
        return 0;
    }
    case WM_SIZE:
    case WM_DPICHANGED:
        layoutButton();
        return 0;
    case WM_PAINT:
    {
        PAINTSTRUCT paint{};
        const HDC dc = BeginPaint(window, &paint);
        RECT client{};
        GetClientRect(window, &client);
        const HBRUSH background = CreateSolidBrush(g_theme.backgroundColor);
        if (background)
        {
            FillRect(dc, &client, background);
            DeleteObject(background);
        }
        EndPaint(window, &paint);
        return 0;
    }
    case WM_ERASEBKGND:
        // Launcher WM_PAINT owns its complete client background. Without this
        // authority, Host dock resizing can expose stale pixels from another
        // window client and make legacy controls appear to belong here.
        return 1;
    case WM_COMMAND:
        if (Workflow::IsOpenWorkflowCommand(
                Workflow::WindowClientRole::WorkflowLauncher,
                LOWORD(wParam), HIWORD(wParam), kOpenWorkflowButtonId,
                BN_CLICKED) && reinterpret_cast<HWND>(lParam) == getButton())
        {
            // This host-integrated entry is a stateless launcher. The existing
            // Workflow window remains the sole model/window authority.
            if (g_rootWindow && IsWindow(g_rootWindow))
            {
                CaptureWorkflowLegacySeedOnce();
                ShowWorkflowWindow(g_rootWindow, NavigateFromWorkflow,
                    g_rootWindow);
            }
            return 0;
        }
        break;
    case WM_CLOSE:
        ShowWindow(window, SW_HIDE);
        return 0;
    case WM_NCDESTROY:
        RemovePropW(window, kWorkflowLauncherButtonProperty);
        if (g_workflowLauncherWindow == window)
            g_workflowLauncherWindow = nullptr;
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

COMMON_PLUGIN_TABLE g_commonPluginTable = {
    L"DataVisualization UI",
    L"DataVisualization UI Window Client"
};
}

EXTERN_C __declspec(dllexport) bool InitializePlugin(DWORD version)
{
    g_pluginInitialized = true;
    if (g_rootWindow != nullptr && IsWindow(g_rootWindow))
    {
        PostMessageW(g_rootWindow, kStartHostPreviewSynchronizationMessage, 0, 0);
    }
    return true;
}

EXTERN_C __declspec(dllexport) void UninitializePlugin()
{
    g_pluginInitialized = false;
    if (g_rootWindow != nullptr && IsWindow(g_rootWindow))
    {
        KillTimer(g_rootWindow, kHostPreviewPollTimerId);
    }
    g_hostPreviewPollingStarted = false;
    g_hasHostPreviewProgress = false;
}

EXTERN_C __declspec(dllexport) COMMON_PLUGIN_TABLE* GetCommonPluginTable()
{
    return &g_commonPluginTable;
}

EXTERN_C __declspec(dllexport) void RegisterPlugin(HOST_APP_TABLE* host)
{
    WNDCLASSEXW curveClass{};
    curveClass.cbSize = sizeof(curveClass);
    curveClass.lpszClassName = L"DataVisualizationCurveEditor";
    curveClass.lpfnWndProc = CurveEditorProc;
    curveClass.hInstance = GetModuleHandleW(nullptr);
    curveClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    RegisterClassExW(&curveClass);

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpszClassName = kWindowClassName;
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    // Root WM_PAINT is the sole background authority. A class brush would
    // expose COLOR_WINDOW white between erase and the themed memory-DC blit.
    windowClass.hbrBackground = nullptr;
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    if (!RegisterClassExW(&windowClass))
    {
        return;
    }

    LoadUIPreferences();
    const HWND window = CreateWindowExW(
        0,
        kWindowClassName,
        kWindowTitle,
        WS_POPUP | WS_VSCROLL,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        420,
        850,
        nullptr,
        nullptr,
        GetModuleHandleW(nullptr),
        const_cast<Workflow::WindowClientRole*>(&kLegacyWindowClientRole));
    if (window == nullptr)
    {
        return;
    }

    if (!SetPropW(window, kDataVisualizationEditorWindowMarker, reinterpret_cast<HANDLE>(static_cast<INT_PTR>(1))))
    {
        DestroyWindow(window);
        return;
    }

    host->register_window_client(kWindowTitle, window);

    WNDCLASSEXW launcherClass{};
    launcherClass.cbSize = sizeof(launcherClass);
    launcherClass.lpszClassName = kWorkflowLauncherClassName;
    launcherClass.lpfnWndProc = WorkflowLauncherProc;
    launcherClass.hInstance = GetModuleHandleW(nullptr);
    launcherClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    if (RegisterClassExW(&launcherClass) ||
        GetLastError() == ERROR_CLASS_ALREADY_EXISTS)
    {
        g_workflowLauncherWindow = CreateWindowExW(0,
            kWorkflowLauncherClassName, kWorkflowLauncherTitle,
            WS_POPUP | WS_CLIPCHILDREN,
            CW_USEDEFAULT, CW_USEDEFAULT, 300, 92, nullptr, nullptr,
            GetModuleHandleW(nullptr),
            const_cast<Workflow::WindowClientRole*>(&kWorkflowLauncherRole));
        if (g_workflowLauncherWindow)
            host->register_window_client(kWorkflowLauncherTitle,
                g_workflowLauncherWindow);
    }
    g_editHandle = host->create_edit_handle();
    g_openEditorMessage = RegisterWindowMessageW(kDataVisualizationOpenEditorMessage);
    if (g_pluginInitialized)
    {
        PostMessageW(window, kStartHostPreviewSynchronizationMessage, 0, 0);
    }
}
