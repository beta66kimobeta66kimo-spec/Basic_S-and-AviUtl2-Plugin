#pragma once

#include <cstdint>
#include <type_traits>

#include "filter2.h"
#include "OpenEditorProtocol.h"
#include "BezierCurve.h"
#include "XDataStorage.h"
#include "ChartSegmentTopology.h"
#include "CompositeBoundedTransport.h"
#include "Workflow/GeneratedVisualFormalTransport.h"
#include "MathematicalAnimationFormalTransport.h"
#include "MatrixCalculationFormalTransport.h"
#include "CompositeTransportStage.h"


namespace FilterItems
{

struct SerializedDataPoint
{
    float value = 0.0f;
    uint32_t color = 0;
};

template <size_t Capacity>
struct SerializedDatasetV1
{
    uint32_t version = 1;
    uint32_t count = 0;
    SerializedDataPoint points[Capacity]{};
};

template <size_t Capacity>
struct SerializedDatasetV2
{
    uint32_t version = 2;
    uint32_t count = 0;
    uint32_t colorMode = 0;
    uint32_t unifiedColor = 0x003769B9;
    uint32_t palette = 0;
    uint32_t gradientStartColor = 0x003769B9;
    uint32_t gradientEndColor = 0x00DB7342;
    SerializedDataPoint points[Capacity]{};
};
template <size_t Capacity>
struct SerializedDatasetV3
{
    uint32_t version = 3, count = 0, colorMode = 0, unifiedColor = 0x003769B9, palette = 0, gradientStartColor = 0x003769B9, gradientEndColor = 0x00DB7342;
    uint32_t opacityMode = 0, unifiedOpacity = 100, indexStartOpacity = 100, indexEndOpacity = 100, valueMinOpacity = 100, valueMaxOpacity = 100, centerOpacity = 100, edgeOpacity = 100;
    SerializedDataPoint points[Capacity]{};
};

using SerializedDataset100V1 = SerializedDatasetV1<100>;
using SerializedDataset100V2 = SerializedDatasetV2<100>;
using SerializedDataset100 = SerializedDatasetV3<100>;
static_assert(std::is_standard_layout_v<SerializedDataset100>);
static_assert(std::is_trivially_copyable_v<SerializedDataset100>);
static_assert(sizeof(SerializedDataset100V1) == 808);
static_assert(sizeof(SerializedDataset100V2) == 828);
static_assert(sizeof(SerializedDataset100) == 860);
static_assert(sizeof(SerializedDataset100) <= 1024);

//--------------------------------
// Chart
//--------------------------------

inline auto chartGroup =
    FILTER_ITEM_GROUP(L"Chart");

// Additional UI groups for better organization (ordered for UX)
inline auto dataGroup =
    FILTER_ITEM_GROUP(L"Data");

inline auto appearanceGroup =
    FILTER_ITEM_GROUP(L"Appearance");

inline auto seriesGroup =
    FILTER_ITEM_GROUP(L"Series");

inline auto markerGroup =
    FILTER_ITEM_GROUP(L"Marker");

inline auto axisGroup =
    FILTER_ITEM_GROUP(L"Axis");

inline auto gridGroup =
    FILTER_ITEM_GROUP(L"Grid");

inline auto backgroundGroup =
    FILTER_ITEM_GROUP(L"Background");
inline auto backgroundImageGroup = FILTER_ITEM_GROUP(L"Background Image");

inline auto animationGroup =
    FILTER_ITEM_GROUP(L"Animation");

inline auto barGroup =
    FILTER_ITEM_GROUP(L"Bar");

inline auto lineGroup =
    FILTER_ITEM_GROUP(L"Line");

inline auto referenceLineGroup =
    FILTER_ITEM_GROUP(L"Mean Line");

inline auto regressionGroup =
    FILTER_ITEM_GROUP(L"Scatter Statistics");
inline auto regressionResidualBandGroup =
    FILTER_ITEM_GROUP(L"Regression Residual Band");

inline auto curveFittingGroup =
    FILTER_ITEM_GROUP(L"Curve Fitting");
inline auto functionPlottingGroup =
    FILTER_ITEM_GROUP(L"Function Plotting");

inline auto polarGroup =
    FILTER_ITEM_GROUP(L"Polar");

inline auto heatmapGroup =
    FILTER_ITEM_GROUP(L"Heatmap");
inline auto distributionGroup = FILTER_ITEM_GROUP(L"Normal Distribution");

inline auto groupEnd =
    FILTER_ITEM_GROUP(L"");


//--------------------------------
// Chart Type
//--------------------------------

inline FILTER_ITEM_SELECT::ITEM chartTypeList[] =
{
    { L"Bar Chart", 0 },
    { L"Line Chart", 1 },
    { L"Scatter Chart", 2 },
    { L"Polar Chart", 3 },
    { L"Box Plot", 4 },
    { L"Heatmap", 5 },
    { L"Normal Distribution", 6 },
    { nullptr }
};

inline auto chartType =
    FILTER_ITEM_SELECT(
        L"Type",
        0,
        chartTypeList
    );

// UI navigation only. Invoking this button does not alter object state.
inline auto openEditor =
    FILTER_ITEM_BUTTON(
        L"Open Editor",
        OpenDataVisualizationEditor
    );

// MediaObject output dimensions are the single source of truth for the
// object image, render target, anchor, and automatic chart layout.
inline auto outputWidth =
    FILTER_ITEM_TRACK(
        L"Width",
        600,
        200,
        3840,
        1
    );

inline auto outputHeight =
    FILTER_ITEM_TRACK(
        L"Height",
        400,
        200,
        2160,
        1
    );

// revealMode will be declared in the Animation section to reflect grouping


//--------------------------------
// Series
//--------------------------------

inline auto barColor =
    FILTER_ITEM_COLOR(
        L"Color",
        0xFF0000
    );

inline auto barWidth =
    FILTER_ITEM_TRACK(
        L"Width",
        0.8,
        0.1,
        1.0,
        0.05
    );

// Line style selector - for future line style options
inline FILTER_ITEM_SELECT::ITEM lineStyleList[] =
{
    { L"Solid", 0 },
    { L"Dashed", 1 },
    { L"Dotted", 2 },
    { L"DashDot", 3 },
    { nullptr }
};

inline auto lineStyle =
    FILTER_ITEM_SELECT(
        L"Style",
        0,
        lineStyleList
    );

inline auto barSpacing =
    FILTER_ITEM_TRACK(
        L"Spacing",
        10.0,
        0.0,
        50.0,
        1.0
    );

//--------------------------------
// Marker
//--------------------------------

inline auto markerVisible =
    FILTER_ITEM_CHECK(
        L"Visible",
        true
    );

inline auto markerSize =
    FILTER_ITEM_TRACK(
        L"Size",
        4,
        1,
        20,
        1
    );

inline auto markerColor =
    FILTER_ITEM_COLOR(
        L"Color",
        0xFFFFFF
    );

// Marker shape selector - prepares for future shapes; only Circle implemented now
inline FILTER_ITEM_SELECT::ITEM markerShapeList[] =
{
    { L"Circle", 0 },
    { L"Square", 1 },
    { L"Triangle", 2 },
    { L"Diamond", 3 },
    { L"Cross", 4 },
    { nullptr }
};

inline auto markerShape =
    FILTER_ITEM_SELECT(
        L"Shape",
        0,
        markerShapeList
    );


//--------------------------------
// Data
//--------------------------------

inline auto dataCount =
    FILTER_ITEM_TRACK(
        L"Count",
        3,
        1,
        5,
        1
    );
    

inline auto value1 =
    FILTER_ITEM_TRACK(
        L"Value 1",
        30,
        0,
        100,
        1
    );

inline auto value2 =
    FILTER_ITEM_TRACK(
        L"Value 2",
        70,
        0,
        100,
        1
    );

inline auto value3 =
    FILTER_ITEM_TRACK(
        L"Value 3",
        45,
        0,
        100,
        1
    );

inline auto value4 =
    FILTER_ITEM_TRACK(
        L"Value 4",
        80,
        0,
        100,
        1
    );

inline auto value5 =
    FILTER_ITEM_TRACK(
        L"Value 5",
        15,
        0,
        100,
        1
    );


//--------------------------------
// Background
//--------------------------------

inline auto backgroundColor =
    FILTER_ITEM_COLOR(
        L"Color",
        0xFFFFFF
    );

inline auto backgroundOpacity =
    FILTER_ITEM_TRACK(
        L"Opacity",
        100,
        0,
        100,
        1
    );

inline auto backgroundBorderColor =
    FILTER_ITEM_COLOR(
        L"Border Color",
        0x000000
    );

inline auto backgroundBorderThickness =
    FILTER_ITEM_TRACK(
        L"Border Thickness",
        1.0,
        0.0,
        10.0,
        0.1
    );

inline auto backgroundBorderOpacity =
    FILTER_ITEM_TRACK(
        L"Border Opacity",
        100,
        0,
        100,
        1
    );


//--------------------------------
// Grid
//--------------------------------

inline auto gridVisible =
    FILTER_ITEM_CHECK(
        L"Visible",
        true
    );

inline auto gridColor =
    FILTER_ITEM_COLOR(
        L"Color",
        0x808080
    );

inline auto gridOpacity =
    FILTER_ITEM_TRACK(
        L"Opacity",
        50,
        0,
        100,
        1
    );

inline auto gridRows =
    FILTER_ITEM_TRACK(
        L"Rows",
        5,
        0,
        20,
        1
    );

inline auto gridColumns =
    FILTER_ITEM_TRACK(
        L"Columns",
        5,
        1,
        20,
        1
    );

inline auto gridThickness =
    FILTER_ITEM_TRACK(
        L"Thickness",
        1.0,
        0.1,
        10.0,
        0.1
    );


//--------------------------------
// Axis
//--------------------------------

inline auto axisColor =
    FILTER_ITEM_COLOR(
        L"Axis Color",
        0xFFFFFF
    );

inline auto axisThickness =
    FILTER_ITEM_TRACK(
        L"Axis Width",
        3.0,
        0.1,
        10.0,
        0.1
    );

inline auto axisOpacity =
    FILTER_ITEM_TRACK(
        L"Axis Opacity",
        100,
        0,
        100,
        1
    );

//--------------------------------
// Animation
//--------------------------------

// Preview progress for animation.
// Used to preview the current animation state in the editor.

inline auto displayProgress =
    FILTER_ITEM_TRACK(
        L"Progress",
        100,
        0,
        100,
        1
    );

inline auto animationEnabled =
    FILTER_ITEM_CHECK(
        L"Animation Enabled",
        false
    );
// Animation strategy.
inline FILTER_ITEM_SELECT::ITEM animationRevealModeList[] =
{
    { L"None", 0 },
    { L"Radial Grow", 3 },
    { L"Directional Sweep", 4 },
    { L"Fade", 5 },
    { L"Center Expand", 7 },
    { nullptr }
};

inline auto animationRevealMode =
    FILTER_ITEM_SELECT(
       L"Animation",
        0,
        animationRevealModeList
    );
// Grow behavior for supported chart types.
inline FILTER_ITEM_SELECT::ITEM revealModeList[] =
{
    { L"Value", 0 },
    { L"Width", 1 },
    { nullptr }
};
// Rendering style for Polar Chart.
inline FILTER_ITEM_SELECT::ITEM polarStyleList[] =
{
    { L"Pie", 0 },
    { L"Rose", 1 },
    { nullptr }
};

inline auto polarStyle =
    FILTER_ITEM_SELECT(
        L"Polar Style",
        0,
        polarStyleList
    );

inline auto polarBorderEnabled =
    FILTER_ITEM_CHECK(
        L"Slice Border",
        true
    );

inline auto polarBorderColor =
    FILTER_ITEM_COLOR(
        L"Border Color",
        0xFFFFFF
    );

inline auto polarBorderWidth =
    FILTER_ITEM_TRACK(
        L"Border Width",
        1.0,
        0.5,
        10.0,
        0.5
    );

inline FILTER_ITEM_SELECT::ITEM backgroundImageFitModeList[] = {
    {L"Fit",0},{L"Fill",1},{L"Stretch",2},{L"Original",3},{nullptr}
};
inline auto backgroundImageEnabled = FILTER_ITEM_CHECK(L"Background Image Enabled", false);
// Persist the path as ordinary object text. The custom editor owns file
// selection; registering a host FILE item needlessly creates host-side file UI
// during object construction and violates the Gate B storage contract.
inline auto backgroundImagePath = FILTER_ITEM_TEXT(L"Background Image Path", L"");
static_assert(std::is_same_v<decltype(backgroundImagePath), FILTER_ITEM_TEXT>);
inline auto backgroundImageFitMode = FILTER_ITEM_SELECT(L"Background Image Fit Mode",0,backgroundImageFitModeList);
inline auto backgroundImageOpacity = FILTER_ITEM_TRACK(L"Background Image Opacity",100,0,100,1);
inline auto backgroundImageScale = FILTER_ITEM_TRACK(L"Background Image Scale",100,1,400,1);

inline FILTER_ITEM_SELECT::ITEM barBaselineModeList[] =
{
    { L"Zero", 0 },
    { L"Mean", 1 },
    { L"Previous Value", 2 },
    { L"Custom", 3 },
    { nullptr }
};

inline auto barBaselineMode = FILTER_ITEM_SELECT(
    L"Bar Baseline Mode", 0, barBaselineModeList);

inline auto customBarBaseline = FILTER_ITEM_TRACK(
    L"Custom Bar Baseline", 0.0, -1000000.0, 1000000.0, 1.0);

inline FILTER_ITEM_SELECT::ITEM barColorModeList[] =
{
    { L"Series", 0 },
    { L"Baseline Sign", 1 },
    { L"Change Direction", 2 },
    { nullptr }
};

inline auto barColorMode = FILTER_ITEM_SELECT(
    L"Bar Color Mode", 0, barColorModeList);
inline auto positiveBarColor = FILTER_ITEM_COLOR(
    L"Positive Bar Color", 0x2E8B57);
inline auto negativeBarColor = FILTER_ITEM_COLOR(
    L"Negative Bar Color", 0xC0392B);

inline auto showXAxis = FILTER_ITEM_CHECK(L"Show X Axis", true);
inline auto showYAxis = FILTER_ITEM_CHECK(L"Show Y Axis", true);
inline auto showXAxisTicks = FILTER_ITEM_CHECK(L"Show X Axis Ticks", true);
inline auto showYAxisTicks = FILTER_ITEM_CHECK(L"Show Y Axis Ticks", true);
inline auto axisTickLength = FILTER_ITEM_TRACK(L"Axis Tick Length", 10.0, 0.0, 30.0, 0.5);
inline auto showXAxisLabels = FILTER_ITEM_CHECK(L"Show X Axis Labels", true);
inline auto showYAxisLabels = FILTER_ITEM_CHECK(L"Show Y Axis Labels", true);
inline auto axisLabelSize = FILTER_ITEM_TRACK(L"Axis Label Size", 13.0, 6.0, 72.0, 1.0);
inline FILTER_ITEM_SELECT::ITEM axisColorModeList[] = {
    { L"Follow Axis Color", 0 }, { L"Custom", 1 }, { nullptr }
};
inline auto axisLabelColorMode = FILTER_ITEM_SELECT(L"Axis Label Color Mode", 0, axisColorModeList);
inline auto axisLabelColor = FILTER_ITEM_COLOR(L"Axis Label Color", 0xFFFFFF);
inline auto axisTitleSize = FILTER_ITEM_TRACK(L"Axis Title Size", 15.0, 6.0, 96.0, 1.0);
inline auto axisTitleColorMode = FILTER_ITEM_SELECT(L"Axis Title Color Mode", 0, axisColorModeList);
inline auto axisTitleColor = FILTER_ITEM_COLOR(L"Axis Title Color", 0xFFFFFF);

// Unicode axis titles. Disabled defaults preserve the appearance of existing
// projects; an enabled empty title is intentionally a no-op.
inline auto xAxisTitleEnabled = FILTER_ITEM_CHECK(L"X Axis Title Enabled", false);
inline auto xAxisTitleText = FILTER_ITEM_TEXT(L"X Axis Title Text", L"");
inline auto yAxisTitleEnabled = FILTER_ITEM_CHECK(L"Y Axis Title Enabled", false);
inline auto yAxisTitleText = FILTER_ITEM_TEXT(L"Y Axis Title Text", L"");

inline auto axisLayoutGroup = FILTER_ITEM_GROUP(L"Axis Layout");
inline FILTER_ITEM_SELECT::ITEM xAxisPositionList[] = {
    {L"Bottom", 0}, {L"Top", 1}, {L"Zero", 2}, {L"Custom", 3}, {nullptr}};
inline FILTER_ITEM_SELECT::ITEM yAxisPositionList[] = {
    {L"Left", 0}, {L"Right", 1}, {L"Zero", 2}, {L"Custom", 3}, {nullptr}};
inline FILTER_ITEM_SELECT::ITEM axisTitlePositionList[] = {
    {L"Plot Edge", 0}, {L"Follow Axis", 1}, {nullptr}};
inline auto xAxisPosition = FILTER_ITEM_SELECT(
    L"X Axis Position", 0, xAxisPositionList);
inline auto yAxisPosition = FILTER_ITEM_SELECT(
    L"Y Axis Position", 0, yAxisPositionList);
inline auto xAxisCustomValue = FILTER_ITEM_TRACK(
    L"X Axis Custom Value", 0.0, -1000000.0, 1000000.0, 0.1);
inline auto yAxisCustomValue = FILTER_ITEM_TRACK(
    L"Y Axis Custom Value", 0.0, -1000000.0, 1000000.0, 0.1);
inline auto axisTitlePosition = FILTER_ITEM_SELECT(
    L"Axis Title Position", 0, axisTitlePositionList);

// Object-side animation range. Progress remains the host timeline input.
inline auto animationStartValue =
    FILTER_ITEM_TRACK(
        L"Animation Start",
        0,
        0,
        100,
        1
    );
inline auto animationEndValue =
    FILTER_ITEM_TRACK(
        L"Animation End",
        100,
        0,
        100,
        1
    );

// Host Progress is an input source, not the normalized animation authority.
// These append-only mapping endpoints let Formal evaluation adapt any finite
// Host range (including reverse ranges) into normalized 0..1 time.
inline auto animationHostStart = FILTER_ITEM_TRACK(
    L"Animation Host Start", 0, -1000000, 1000000, 1);
inline auto animationHostEnd = FILTER_ITEM_TRACK(
    L"Animation Host End", 100, -1000000, 1000000, 1);

// Case C fallback: the public SDK exposes no documented native curve write
// representation, so this is the authoritative persisted Bezier curve.
inline auto animationCurveData =
    FILTER_ITEM_DATA<SerializedAnimationCurve>(
        L"Animation Curve Data"
    );

// Authoritative persistent dataset. Colors are stored explicitly as 0x00RRGGBB.
inline auto dynamicData =
    FILTER_ITEM_DATA<SerializedDataset100>(
        L"Dynamic Data"
    );
inline FILTER_ITEM_SELECT::ITEM dataXModeList[] =
{
    { L"Ordinal", static_cast<int>(XData::Mode::Ordinal) },
    { L"Explicit X", static_cast<int>(XData::Mode::Explicit) },
    { nullptr }
};
inline auto dataXMode = FILTER_ITEM_SELECT(L"Data X Mode", 0, dataXModeList);
inline auto explicitXData = FILTER_ITEM_DATA<XData::SerializedXData100>(L"X Data");
inline auto chartSegmentTopology =
    FILTER_ITEM_DATA<ChartSegmentTopology::Storage>(
        ChartSegmentTopology::kHostItemName);
// PR #46 append-only transport. Workflow state remains UI-owned; this POD is
// only the immutable Formal rendering snapshot selected by Output authority.
// PR #48 bounded Composite Formal transport.  Every registered payload has a
// semantic type and is independently constrained by the SDK's 1024-byte DATA
// limit.  The former 19KB Composite Snapshot is intentionally not declared as
// a Host item.
inline auto compositeHeader = FILTER_ITEM_DATA<
    CompositeBoundedTransport::CompositeHeader>(
        CompositeBoundedTransport::kHeaderItemName);

inline FILTER_ITEM_DATA<CompositeBoundedTransport::CompositePlacement>
    compositePlacements[] = {
        {CompositeBoundedTransport::kPlacementItemNames[0]},
        {CompositeBoundedTransport::kPlacementItemNames[1]},
        {CompositeBoundedTransport::kPlacementItemNames[2]},
        {CompositeBoundedTransport::kPlacementItemNames[3]}};
inline FILTER_ITEM_DATA<CompositeBoundedTransport::CompositeData>
    compositeData[] = {
        {CompositeBoundedTransport::kDataItemNames[0]},
        {CompositeBoundedTransport::kDataItemNames[1]},
        {CompositeBoundedTransport::kDataItemNames[2]},
        {CompositeBoundedTransport::kDataItemNames[3]}};
inline FILTER_ITEM_DATA<CompositeBoundedTransport::CompositeXData>
    compositeXData[] = {
        {CompositeBoundedTransport::kXDataItemNames[0]},
        {CompositeBoundedTransport::kXDataItemNames[1]},
        {CompositeBoundedTransport::kXDataItemNames[2]},
        {CompositeBoundedTransport::kXDataItemNames[3]}};
inline FILTER_ITEM_DATA<CompositeBoundedTransport::CompositePresentation>
    compositePresentation[] = {
        {CompositeBoundedTransport::kPresentationItemNames[0]},
        {CompositeBoundedTransport::kPresentationItemNames[1]},
        {CompositeBoundedTransport::kPresentationItemNames[2]},
        {CompositeBoundedTransport::kPresentationItemNames[3]}};
inline FILTER_ITEM_DATA<CompositeBoundedTransport::CompositeAnimation>
    compositeAnimation[] = {
        {CompositeBoundedTransport::kAnimationItemNames[0]},
        {CompositeBoundedTransport::kAnimationItemNames[1]},
        {CompositeBoundedTransport::kAnimationItemNames[2]},
        {CompositeBoundedTransport::kAnimationItemNames[3]}};
inline FILTER_ITEM_DATA<CompositeBoundedTransport::CompositeHeatmap>
    compositeHeatmap[] = {
        {CompositeBoundedTransport::kHeatmapItemNames[0]},
        {CompositeBoundedTransport::kHeatmapItemNames[1]},
        {CompositeBoundedTransport::kHeatmapItemNames[2]},
        {CompositeBoundedTransport::kHeatmapItemNames[3]}};

// PR #66 append-only immutable generated-visual transport. Every descriptor
// independently obeys AviUtl2's 1024-byte FILTER_ITEM_DATA payload limit.
inline auto workflowGeneratedHeader = FILTER_ITEM_DATA<
    Workflow::GeneratedVisualFormalTransport::Header>(
        Workflow::GeneratedVisualFormalTransport::kHeaderItemName);
inline FILTER_ITEM_DATA<Workflow::GeneratedVisualFormalTransport::Endpoint>
    workflowGeneratedEndpoints[] = {
        {Workflow::GeneratedVisualFormalTransport::kEndpointItemNames[0]},
        {Workflow::GeneratedVisualFormalTransport::kEndpointItemNames[1]},
        {Workflow::GeneratedVisualFormalTransport::kEndpointItemNames[2]},
        {Workflow::GeneratedVisualFormalTransport::kEndpointItemNames[3]}};
inline FILTER_ITEM_DATA<Workflow::GeneratedVisualFormalTransport::PointChunk>
    workflowGeneratedPointChunks[] = {
        {Workflow::GeneratedVisualFormalTransport::kPointItemNames[0]},
        {Workflow::GeneratedVisualFormalTransport::kPointItemNames[1]},
        {Workflow::GeneratedVisualFormalTransport::kPointItemNames[2]},
        {Workflow::GeneratedVisualFormalTransport::kPointItemNames[3]},
        {Workflow::GeneratedVisualFormalTransport::kPointItemNames[4]},
        {Workflow::GeneratedVisualFormalTransport::kPointItemNames[5]},
        {Workflow::GeneratedVisualFormalTransport::kPointItemNames[6]}};
inline auto workflowMathAnimationHeader = FILTER_ITEM_DATA<
    Mathematics::FormalTransport::Header>(
        Mathematics::FormalTransport::kHeaderItemName);
inline auto workflowMathAnimationMatrix = FILTER_ITEM_DATA<
    Mathematics::FormalTransport::Matrix>(
        Mathematics::FormalTransport::kMatrixItemName);
inline auto workflowMatrixSequenceHeader = FILTER_ITEM_DATA<
    Mathematics::FormalTransport::SequenceHeader>(
        Mathematics::FormalTransport::kSequenceHeaderItemName);
inline FILTER_ITEM_DATA<Mathematics::FormalTransport::SequenceStepChunk>
    workflowMatrixSequenceChunks[] = {
        {Mathematics::FormalTransport::kSequenceChunkItemNames[0]},
        {Mathematics::FormalTransport::kSequenceChunkItemNames[1]}};
inline auto workflowMatrixTransformObject = FILTER_ITEM_DATA<
    Mathematics::FormalTransport::TransformObject>(
        Mathematics::FormalTransport::kObjectItemName);
inline auto workflowMatrixExpressions = FILTER_ITEM_DATA<
    Mathematics::FormalTransport::MatrixExpressions>(
        Mathematics::FormalTransport::kExpressionItemName);
inline FILTER_ITEM_DATA<Mathematics::FormalTransport::SequenceExpressionChunk>
    workflowMatrixSequenceExpressionChunks[] = {
        {Mathematics::FormalTransport::kSequenceExpressionChunkItemNames[0]},
        {Mathematics::FormalTransport::kSequenceExpressionChunkItemNames[1]},
        {Mathematics::FormalTransport::kSequenceExpressionChunkItemNames[2]},
        {Mathematics::FormalTransport::kSequenceExpressionChunkItemNames[3]}};
inline auto workflowLinearTransformSemantic = FILTER_ITEM_DATA<
    Mathematics::FormalTransport::LinearTransformationSemanticState>(
        Mathematics::FormalTransport::kSemanticItemName);
inline auto workflowMatrixCalculationHeader = FILTER_ITEM_DATA<
    Mathematics::CalculationFormalTransport::Header>(
        Mathematics::CalculationFormalTransport::kHeaderItemName);
inline FILTER_ITEM_DATA<Mathematics::CalculationFormalTransport::Chunk>
    workflowMatrixCalculationChunks[] = {
        {Mathematics::CalculationFormalTransport::kChunkItemNames[0]},
        {Mathematics::CalculationFormalTransport::kChunkItemNames[1]}};
inline FILTER_ITEM_DATA<Mathematics::CalculationFormalTransport::MatrixOperandChunk>
    workflowMatrixCalculationMatrixOperandChunks[] = {
        {Mathematics::CalculationFormalTransport::kMatrixOperandItemNames[0]},
        {Mathematics::CalculationFormalTransport::kMatrixOperandItemNames[1]}};
inline FILTER_ITEM_DATA<Mathematics::CalculationFormalTransport::OperationParameterChunk>
    workflowMatrixCalculationParameterChunks[] = {
        {Mathematics::CalculationFormalTransport::kParameterItemNames[0]},
        {Mathematics::CalculationFormalTransport::kParameterItemNames[1]}};
inline FILTER_ITEM_DATA<Mathematics::CalculationFormalTransport::ScalarOperandChunk>
    workflowMatrixCalculationScalarOperandChunks[] = {
        {Mathematics::CalculationFormalTransport::kScalarOperandItemNames[0]},
        {Mathematics::CalculationFormalTransport::kScalarOperandItemNames[1]}};

inline FILTER_ITEM_SELECT::ITEM valueModeList[] =
{
    { L"Raw Value", 0 },
    { L"Difference", 1 },
    { L"Change Rate (%)", 2 },
    { L"Difference From Mean", 3 },
    { nullptr }
};
inline auto valueMode = FILTER_ITEM_SELECT(L"Value Mode", 0, valueModeList);
inline auto polarStartAngle =
    FILTER_ITEM_TRACK(
        L"Start Angle",
        0.0,
        -360.0,
        360.0,
        1.0
    );

inline FILTER_ITEM_SELECT::ITEM polarDirectionList[] =
{
    { L"Clockwise", 0 },
    { L"Counterclockwise", 1 },
    { nullptr }
};

inline auto polarDirection =
    FILTER_ITEM_SELECT(
        L"Direction",
        0,
        polarDirectionList
    );

inline auto polarInnerRadius =
    FILTER_ITEM_TRACK(
        L"Inner Radius",
        0,
        0,
        95,
        1
    );


inline FILTER_ITEM_SELECT::ITEM animationEasingList[] =
{
    { L"Linear", 0 },
    { L"Ease In", 1 },
    { L"Ease Out", 2 },
    { L"Ease In Out", 3 },
    { nullptr }
};

inline auto animationEasing =
    FILTER_ITEM_SELECT(
        L"Easing",
        0,
        animationEasingList
    );
inline FILTER_ITEM_SELECT::ITEM animationDataRevealModeList[] =
{
    { L"Simultaneous", 0 },
    { L"Sequential", 1 },
    { nullptr }
};

inline auto animationDataRevealMode =
    FILTER_ITEM_SELECT(
        L"Reveal Mode",
        0,
        animationDataRevealModeList
    );

inline FILTER_ITEM_SELECT::ITEM boxOrientationList[] = { { L"Vertical", 0 }, { L"Horizontal", 1 }, { nullptr } };
inline FILTER_ITEM_SELECT::ITEM boxWhiskerModeList[] = { { L"Min / Max", 0 }, { L"1.5 x IQR", 1 }, { nullptr } };
inline auto boxOrientation = FILTER_ITEM_SELECT(L"Box Orientation", 0, boxOrientationList);
inline auto boxWhiskerMode = FILTER_ITEM_SELECT(L"Whisker Mode", 1, boxWhiskerModeList);
inline auto boxWidth = FILTER_ITEM_TRACK(L"Box Width", .45, .1, .9, .05);
inline auto boxFillColor = FILTER_ITEM_COLOR(L"Box Fill Color", 0x3769B9);
inline auto boxFillOpacity = FILTER_ITEM_TRACK(L"Box Fill Opacity", 70, 0, 100, 1);
inline auto boxBorderColor = FILTER_ITEM_COLOR(L"Box Border Color", 0x000000);
inline auto boxBorderWidth = FILTER_ITEM_TRACK(L"Box Border Width", 1, .5, 10, .5);
inline auto boxMedianColor = FILTER_ITEM_COLOR(L"Median Color", 0x000000);
inline auto boxMedianWidth = FILTER_ITEM_TRACK(L"Median Width", 2, .5, 10, .5);
inline auto boxWhiskerColor = FILTER_ITEM_COLOR(L"Whisker Color", 0x000000);
inline auto boxWhiskerWidth = FILTER_ITEM_TRACK(L"Whisker Width", 1, .5, 10, .5);
inline auto boxWhiskerCapSize = FILTER_ITEM_TRACK(L"Whisker Cap Size", .18, .05, .5, .01);

// Part 1 preliminary Host input. Matrix values reuse Dynamic Data in row-major
// order, so the bridge supports arbitrary matrices up to its existing capacity
// without introducing a second serialized data format.
inline auto heatmapRows = FILTER_ITEM_TRACK(L"Heatmap Rows", 1, 1, 100, 1);
inline auto heatmapColumns = FILTER_ITEM_TRACK(L"Heatmap Columns", 5, 1, 100, 1);
inline auto heatmapLowColor = FILTER_ITEM_COLOR(L"Heatmap Low Color", 0x2166AC);
inline auto heatmapHighColor = FILTER_ITEM_COLOR(L"Heatmap High Color", 0xB2182B);
inline auto heatmapCellSpacing = FILTER_ITEM_TRACK(L"Heatmap Cell Spacing", 0, 0, 50, 1);
inline auto heatmapDefaultValue = FILTER_ITEM_TRACK(
    L"Heatmap Default Value", 0, -1000000, 1000000, .1);
inline FILTER_ITEM_SELECT::ITEM heatmapRevealPatternList[] = {
    { L"Cell", 0 }, { L"Row", 1 }, { L"Column", 2 }, { nullptr } };
inline auto heatmapRevealPattern = FILTER_ITEM_SELECT(
    L"Heatmap Reveal Pattern", 0, heatmapRevealPatternList);
inline FILTER_ITEM_SELECT::ITEM heatmapRevealTimingList[] = {
    { L"Together", 0 }, { L"Sequential", 1 }, { nullptr } };
inline auto heatmapRevealTiming = FILTER_ITEM_SELECT(
    L"Heatmap Reveal Timing", 1, heatmapRevealTimingList);
// Part 2 presentation remains opt-in so Part 1 and existing projects retain
// their exact appearance until the final Custom UI arrives in Part 3.
inline auto heatmapValueLabelsEnabled = FILTER_ITEM_CHECK(
    L"Heatmap Value Labels Enabled", false);
inline auto heatmapValueLabelColor = FILTER_ITEM_COLOR(
    L"Heatmap Value Label Color", 0xFFFFFF);
inline auto heatmapValueLabelSize = FILTER_ITEM_TRACK(
    L"Heatmap Value Label Size", 18, 6, 72, 1);
inline auto heatmapCategoryLabelsEnabled = FILTER_ITEM_CHECK(
    L"Heatmap Category Labels Enabled", false);
inline auto heatmapLegendEnabled = FILTER_ITEM_CHECK(
    L"Heatmap Legend Enabled", false);
inline auto heatmapRowLabels = FILTER_ITEM_TEXT(L"Heatmap Row Labels", L"");
inline auto heatmapColumnLabels = FILTER_ITEM_TEXT(L"Heatmap Column Labels", L"");
inline FILTER_ITEM_SELECT::ITEM heatmapLabelTimingList[] = {
    { L"With Cells", 0 }, { L"After Cells", 1 }, { nullptr } };
inline auto heatmapLabelTiming = FILTER_ITEM_SELECT(
    L"Heatmap Label Timing", 0, heatmapLabelTimingList);

inline FILTER_ITEM_SELECT::ITEM meanLineStyleList[] =
{
    { L"Solid", 0 },
    { L"Dashed", 1 },
    { L"Dotted", 2 },
    { nullptr }
};

// Gate B formal-runtime fields. Custom Window controls are intentionally
// deferred to Gate E; default disabled preserves all existing projects.
inline auto meanLineEnabled = FILTER_ITEM_CHECK(L"Mean Line Enabled", false);
inline auto meanLineColor = FILTER_ITEM_COLOR(L"Mean Line Color", 0xD9534F);
inline auto meanLineWidth = FILTER_ITEM_TRACK(L"Mean Line Width", 1.5, .5, 10.0, .5);
inline auto meanLineOpacity = FILTER_ITEM_TRACK(L"Mean Line Opacity", 100, 0, 100, 1);
inline auto meanLineStyle = FILTER_ITEM_SELECT(L"Mean Line Style", 0, meanLineStyleList);
inline auto meanLineShowLabel = FILTER_ITEM_CHECK(L"Mean Line Show Label", true);
inline auto meanLineLabelPrecision = FILTER_ITEM_TRACK(L"Mean Line Label Precision", 2, 0, 6, 1);
inline auto aboveBelowMeanEnabled = FILTER_ITEM_CHECK(L"Above Below Mean Enabled", false);
inline auto aboveMeanColor = FILTER_ITEM_COLOR(L"Above Mean Color", 0x2E8B57);
inline auto belowMeanColor = FILTER_ITEM_COLOR(L"Below Mean Color", 0xC0392B);
inline auto meanDifferenceAreaFillEnabled = FILTER_ITEM_CHECK(L"Mean Difference Area Fill Enabled", false);
inline auto meanAreaOpacity = FILTER_ITEM_TRACK(L"Mean Area Opacity", 30, 0, 100, 1);
inline auto standardDeviationBandEnabled = FILTER_ITEM_CHECK(L"Standard Deviation Band Enabled", false);
inline auto standardDeviationMultiplier = FILTER_ITEM_TRACK(L"Standard Deviation Multiplier", 1.0, 0.0, 10.0, .1);
inline auto standardDeviationBandColor = FILTER_ITEM_COLOR(L"Standard Deviation Band Color", 0x6C8EBF);
inline auto standardDeviationBandOpacity = FILTER_ITEM_TRACK(L"Standard Deviation Band Opacity", 30, 0, 100, 1);
inline auto standardDeviationBoundaryLinesEnabled = FILTER_ITEM_CHECK(L"SD Boundary Lines Enabled", false);
inline auto standardDeviationBoundaryLineColor = FILTER_ITEM_COLOR(L"SD Boundary Line Color", 0x6C8EBF);
inline auto standardDeviationBoundaryLineWidth = FILTER_ITEM_TRACK(L"SD Boundary Line Width", 1.0, .5, 10.0, .5);
inline FILTER_ITEM_SELECT::ITEM standardDeviationBoundaryLineStyleList[] = { { L"Solid", 0 }, { L"Dashed", 1 }, { L"Dotted", 2 }, { nullptr } };
inline auto standardDeviationBoundaryLineStyle = FILTER_ITEM_SELECT(L"SD Boundary Line Style", 1, standardDeviationBoundaryLineStyleList);
inline FILTER_ITEM_SELECT::ITEM standardDeviationModeList[] = { { L"Sample", 0 }, { L"Population", 1 }, { nullptr } };
// Appended to ItemList for Host schema compatibility; do not move this into
// the visual reference-line group above existing fields.
inline auto standardDeviationMode = FILTER_ITEM_SELECT(L"Standard Deviation Mode", 0, standardDeviationModeList);
inline auto distributionExtent = FILTER_ITEM_TRACK(L"Distribution Extent", 4.0, 1.0, 8.0, .5);
inline auto distributionCurveColor = FILTER_ITEM_COLOR(L"Distribution Curve Color", 0x2E73DB);
inline auto distributionCurveWidth = FILTER_ITEM_TRACK(L"Distribution Curve Width", 2.5, .5, 20.0, .5);
inline auto distributionBaselineEnabled = FILTER_ITEM_CHECK(L"Distribution Baseline Enabled", true);
inline auto distributionBaselineColor = FILTER_ITEM_COLOR(L"Distribution Baseline Color", 0x9EA8B5);
inline auto distributionBaselineWidth = FILTER_ITEM_TRACK(L"Distribution Baseline Width", 1.5, .5, 10.0, .5);
inline auto distributionMeanLineEnabled = FILTER_ITEM_CHECK(L"Distribution Mean Line Enabled", true);
inline auto distributionMeanLineColor = FILTER_ITEM_COLOR(L"Distribution Mean Line Color", 0xF28C32);
inline auto distributionMeanLineWidth = FILTER_ITEM_TRACK(L"Distribution Mean Line Width", 1.5, .5, 10.0, .5);
inline auto distributionSigmaBoundariesEnabled = FILTER_ITEM_CHECK(L"Distribution Sigma Boundaries Enabled", true);
inline auto distributionSigmaBoundaryColor = FILTER_ITEM_COLOR(L"Distribution Sigma Boundary Color", 0x8994A3);
inline auto distributionSigmaBoundaryWidth = FILTER_ITEM_TRACK(L"Distribution Sigma Boundary Width", 1.0, .5, 10.0, .5);
inline auto distributionIntervalFillEnabled = FILTER_ITEM_CHECK(L"Distribution Interval Fill Enabled", true);
inline auto distributionIntervalColor = FILTER_ITEM_COLOR(L"Distribution Interval Color", 0x478FE8);
inline auto distributionIntervalOpacity = FILTER_ITEM_TRACK(L"Distribution Interval Opacity", 24, 0, 100, 1);
inline auto distributionSigmaLabelsEnabled = FILTER_ITEM_CHECK(L"Distribution Sigma Labels Enabled", true);
inline auto distributionPercentageLabelsEnabled = FILTER_ITEM_CHECK(L"Distribution Percentage Labels Enabled", false);
inline FILTER_ITEM_SELECT::ITEM distributionPercentageDisplayList[] = { { L"Cumulative", 0 }, { L"Region", 1 }, { nullptr } };
inline auto distributionPercentageDisplay = FILTER_ITEM_SELECT(L"Distribution Percentage Display", 0, distributionPercentageDisplayList);
inline FILTER_ITEM_SELECT::ITEM distributionFitModeList[] = {
    { L"Normal", 0 }, { L"Kernel Density Estimate", 1 },
    { L"Normal + KDE Overlay", 2 }, { nullptr }
};
// Gate B append-only Formal selector. Gate C owns the Custom UI bridge.
inline auto distributionFitMode = FILTER_ITEM_SELECT(
    L"Distribution Fit Mode", 0, distributionFitModeList);
inline FILTER_ITEM_SELECT::ITEM kdeBandwidthModeList[] = {
    { L"Automatic", 0 }, { L"Manual", 1 }, { nullptr }
};
inline auto kdeBandwidthMode = FILTER_ITEM_SELECT(
    L"KDE Bandwidth Mode", 0, kdeBandwidthModeList);
inline auto kdeManualBandwidth = FILTER_ITEM_TRACK(
    L"KDE Manual Bandwidth", 1.0, .001, 100000.0, .1);
inline auto kdeQuantileRegionsEnabled = FILTER_ITEM_CHECK(
    L"KDE Quantile Regions Enabled", true);
inline FILTER_ITEM_SELECT::ITEM kdeQuantileRegionList[] = {
    { L"Central 50%", 0 }, { L"Central 95%", 1 }, { nullptr }
};
inline auto kdeQuantileRegion = FILTER_ITEM_SELECT(
    L"KDE Quantile Region", 0, kdeQuantileRegionList);
inline auto kdeQuantileBoundariesEnabled = FILTER_ITEM_CHECK(
    L"KDE Quantile Boundaries Enabled", true);
inline auto kdeQuantileLabelsEnabled = FILTER_ITEM_CHECK(
    L"KDE Quantile Labels Enabled", false);
inline auto kdeCurveColor = FILTER_ITEM_COLOR(L"KDE Curve Color", 0xD1495B);
inline auto kdeCurveWidth = FILTER_ITEM_TRACK(L"KDE Curve Width", 2.5, .5, 20.0, .5);
inline auto kdeRegionColor = FILTER_ITEM_COLOR(L"KDE Region Color", 0xE07A8A);
inline auto kdeRegionOpacity = FILTER_ITEM_TRACK(L"KDE Region Opacity", 20, 0, 100, 1);
inline FILTER_ITEM_SELECT::ITEM regressionStyleList[] = { { L"Solid", 0 }, { L"Dashed", 1 }, { L"Dotted", 2 }, { nullptr } };
inline auto regressionEnabled = FILTER_ITEM_CHECK(L"Regression Enabled", false);
inline auto regressionColor = FILTER_ITEM_COLOR(L"Regression Color", 0x8E44AD);
inline auto regressionWidth = FILTER_ITEM_TRACK(L"Regression Width", 1.5, .5, 10.0, .5);
inline auto regressionOpacity = FILTER_ITEM_TRACK(L"Regression Opacity", 100, 0, 100, 1);
inline auto regressionStyle = FILTER_ITEM_SELECT(L"Regression Style", 0, regressionStyleList);
inline FILTER_ITEM_SELECT::ITEM residualLineStyleList[] = { { L"Solid", 0 }, { L"Dashed", 1 }, { L"Dotted", 2 }, { nullptr } };
inline auto residualLinesEnabled = FILTER_ITEM_CHECK(L"Residual Lines Enabled", false);
inline auto residualLineColor = FILTER_ITEM_COLOR(L"Residual Line Color", 0x7F8C8D);
inline auto residualLineWidth = FILTER_ITEM_TRACK(L"Residual Line Width", 1.0, .5, 10.0, .5);
inline auto residualLineOpacity = FILTER_ITEM_TRACK(L"Residual Line Opacity", 70, 0, 100, 1);
inline auto residualLineStyle = FILTER_ITEM_SELECT(L"Residual Line Style", 1, residualLineStyleList);
inline auto showRegressionEquation = FILTER_ITEM_CHECK(L"Show Regression Equation", false);
inline FILTER_ITEM_SELECT::ITEM outlierDetectionModeList[] = { { L"Off", 0 }, { L"IQR", 1 }, { L"Z-Score", 2 }, { nullptr } };
inline auto outlierDetectionMode = FILTER_ITEM_SELECT(L"Outlier Detection Mode", 0, outlierDetectionModeList);
inline auto outlierIqrThreshold = FILTER_ITEM_TRACK(L"IQR Threshold", 1.5, .1, 10.0, .1);
inline auto outlierZThreshold = FILTER_ITEM_TRACK(L"Z Threshold", 3.0, .1, 10.0, .1);
inline auto outlierColor = FILTER_ITEM_COLOR(L"Outlier Color", 0xE74C3C);
inline auto outlierSize = FILTER_ITEM_TRACK(L"Outlier Size", 8.0, 1.0, 30.0, 1.0);
inline auto regressionResidualBandEnabled = FILTER_ITEM_CHECK(L"Regression Residual Band Enabled", false);
inline auto regressionResidualThresholdMultiplier = FILTER_ITEM_TRACK(L"Regression Residual Threshold Multiplier", 2.0, 0.0, 10.0, .1);
inline auto regressionResidualBandColor = FILTER_ITEM_COLOR(L"Regression Residual Band Color", 0x3498DB);
inline auto regressionResidualBandOpacity = FILTER_ITEM_TRACK(L"Regression Residual Band Opacity", 20, 0, 100, 1);
inline auto regressionResidualOutlierHighlightEnabled = FILTER_ITEM_CHECK(L"Regression Residual Outlier Highlight Enabled", false);
inline auto showRegressionRSquared = FILTER_ITEM_CHECK(L"Show Regression R Squared", false);

inline FILTER_ITEM_SELECT::ITEM curveModelList[] =
{
    { L"None", 0 }, { L"Linear", 1 }, { L"Polynomial", 2 },
    { L"Moving Average", 3 }, { nullptr }
};
inline FILTER_ITEM_SELECT::ITEM polynomialDegreeList[] =
{
    { L"2", 2 }, { L"3", 3 }, { L"4", 4 }, { L"5", 5 }, { nullptr }
};
inline FILTER_ITEM_SELECT::ITEM curveInfoPositionList[] =
{
    { L"Top Left", 0 }, { L"Top Right", 1 },
    { L"Bottom Left", 2 }, { L"Bottom Right", 3 }, { nullptr }
};
inline FILTER_ITEM_SELECT::ITEM curveFitModeList[] =
{
    { L"Automatic", 0 }, { L"Manual", 1 }, { nullptr }
};
inline auto curveEnabled = FILTER_ITEM_CHECK(L"Curve Enabled", false);
inline auto curveModel = FILTER_ITEM_SELECT(L"Curve Model", 0, curveModelList);
inline auto curveFitMode = FILTER_ITEM_SELECT(L"Curve Fit Mode", 0, curveFitModeList);
inline auto polynomialDegree = FILTER_ITEM_SELECT(L"Polynomial Degree", 2, polynomialDegreeList);
inline auto movingAverageWindow = FILTER_ITEM_TRACK(L"Moving Average Window", 3, 2, 100, 1);
inline auto manualCurveA0 = FILTER_ITEM_TRACK(L"Manual Curve A0", 0, -1000000000.0, 1000000000.0, .01);
inline auto manualCurveA1 = FILTER_ITEM_TRACK(L"Manual Curve A1", 1, -1000000000.0, 1000000000.0, .01);
inline auto manualCurveA2 = FILTER_ITEM_TRACK(L"Manual Curve A2", 0, -1000000000.0, 1000000000.0, .01);
inline auto manualCurveA3 = FILTER_ITEM_TRACK(L"Manual Curve A3", 0, -1000000000.0, 1000000000.0, .01);
inline auto manualCurveA4 = FILTER_ITEM_TRACK(L"Manual Curve A4", 0, -1000000000.0, 1000000000.0, .01);
inline auto manualCurveA5 = FILTER_ITEM_TRACK(L"Manual Curve A5", 0, -1000000000.0, 1000000000.0, .01);
inline auto curveColor = FILTER_ITEM_COLOR(L"Curve Color", 0x8E44AD);
inline auto curveWidth = FILTER_ITEM_TRACK(L"Curve Width", 2.0, .5, 20.0, .5);
inline auto curveOpacity = FILTER_ITEM_TRACK(L"Curve Opacity", 100, 0, 100, 1);
inline auto showCurveEquation = FILTER_ITEM_CHECK(L"Show Curve Equation", false);
inline auto showCurveRSquared = FILTER_ITEM_CHECK(L"Show Curve R Squared", false);
inline auto showAdjustedCurveRSquared = FILTER_ITEM_CHECK(L"Show Adjusted R Squared", false);
inline auto curveInfoPosition = FILTER_ITEM_SELECT(L"Curve Info Position", 1, curveInfoPositionList);
inline auto curveInfoSize = FILTER_ITEM_TRACK(L"Curve Info Size", 13, 8, 48, 1);
inline auto functionPlottingEnabled = FILTER_ITEM_CHECK(L"Function Plotting Enabled", false);
inline FILTER_ITEM_SELECT::ITEM functionInputModeList[] =
{
    { L"Expression", 0 }, { L"Piecewise", 1 }, { L"Relation System", 2 },
    { nullptr }
};
inline auto functionInputMode = FILTER_ITEM_SELECT(
    L"Function Input Mode", 0, functionInputModeList);
inline auto functionExpression = FILTER_ITEM_TEXT(L"Function Expression", L"sin(x)");
inline auto piecewiseDefinition = FILTER_ITEM_TEXT(L"Piecewise Definition", L"PW1|0|");
inline auto functionXMin = FILTER_ITEM_TRACK(L"Function X Min", -10, -1000000, 1000000, .1);
inline auto functionXMax = FILTER_ITEM_TRACK(L"Function X Max", 10, -1000000, 1000000, .1);
inline FILTER_ITEM_SELECT::ITEM functionViewportModeList[] =
{
    { L"Auto Combined", 0 }, { L"Data Only", 1 },
    { L"Function Only", 2 }, { L"Manual", 3 }, { nullptr }
};
inline auto functionViewportMode = FILTER_ITEM_SELECT(
    L"Function Viewport Mode", 0, functionViewportModeList);
inline auto functionViewportYMin = FILTER_ITEM_TRACK(
    L"Function Viewport Y Min", -10, -1000000, 1000000, .1);
inline auto functionViewportYMax = FILTER_ITEM_TRACK(
    L"Function Viewport Y Max", 10, -1000000, 1000000, .1);
inline auto functionOutputRangeEnabled = FILTER_ITEM_CHECK(L"Function Output Range Enabled", false);
inline auto functionOutputHasMinimum = FILTER_ITEM_CHECK(L"Function Output Has Minimum", true);
inline auto functionOutputMinimum = FILTER_ITEM_TRACK(L"Function Output Minimum", -10, -1000000, 1000000, .1);
inline auto functionOutputMinimumInclusive = FILTER_ITEM_CHECK(L"Function Output Minimum Inclusive", true);
inline auto functionOutputHasMaximum = FILTER_ITEM_CHECK(L"Function Output Has Maximum", true);
inline auto functionOutputMaximum = FILTER_ITEM_TRACK(L"Function Output Maximum", 10, -1000000, 1000000, .1);
inline auto functionOutputMaximumInclusive = FILTER_ITEM_CHECK(L"Function Output Maximum Inclusive", true);
inline auto functionColor = FILTER_ITEM_COLOR(L"Function Color", 0x00A6A6);
inline auto functionWidth = FILTER_ITEM_TRACK(L"Function Width", 2, .5, 20, .5);
inline auto functionOpacity = FILTER_ITEM_TRACK(L"Function Opacity", 100, 0, 100, 1);
inline auto showFunctionAsymptotes = FILTER_ITEM_CHECK(L"Show Asymptotes", true);
inline auto functionAsymptoteColor = FILTER_ITEM_COLOR(L"Asymptote Color", 0xA0A0A0);
inline auto functionAsymptoteWidth = FILTER_ITEM_TRACK(L"Asymptote Width", 1, .5, 20, .5);
inline auto functionAsymptoteOpacity = FILTER_ITEM_TRACK(L"Asymptote Opacity", 70, 0, 100, 1);
inline auto revealMode =
    FILTER_ITEM_SELECT(
        L"Grow Mode",
        0,
        revealModeList
    );

// End of Animation Section

//--------------------------------
// Item List
//--------------------------------

inline void* ItemList[] =
{
    &chartGroup,
    &chartType,
    &openEditor,
    &outputWidth,
    &outputHeight,
    &groupEnd,

    &dataGroup,
    &dataCount,
    &value1,
    &value2,
    &value3,
    &value4,
    &value5,
    &dynamicData,
    &dataXMode,
    &explicitXData,
    &valueMode,
    &groupEnd,

    &appearanceGroup,

    &backgroundGroup,
    &backgroundColor,
    &backgroundOpacity,
    &backgroundBorderColor,
    &backgroundBorderThickness,
    &backgroundBorderOpacity,
    &groupEnd,

    &gridGroup,
    &gridVisible,
    &gridColor,
    &gridOpacity,
    &gridRows,
    &gridColumns,
    &gridThickness,
    &groupEnd,

    &axisGroup,
    &axisColor,
    &axisThickness,
    &axisOpacity,
    &showXAxis,
    &showYAxis,
    &showXAxisTicks,
    &showYAxisTicks,
    &axisTickLength,
    &showXAxisLabels,
    &showYAxisLabels,
    &axisLabelSize,
    &axisLabelColorMode,
    &axisLabelColor,
    &axisTitleSize,
    &axisTitleColorMode,
    &axisTitleColor,
    &xAxisTitleEnabled,
    &xAxisTitleText,
    &yAxisTitleEnabled,
    &yAxisTitleText,
    &groupEnd,
    &groupEnd,

    &seriesGroup,
    &barColor,
    &barWidth,

    &markerGroup,
    &markerVisible,
    &markerShape,
    &markerSize,
    &markerColor,
    &groupEnd,
    &groupEnd,

    &animationGroup,
    &animationEnabled,
    &animationRevealMode,
    &displayProgress,
    &animationStartValue,
    &animationEndValue,
    &animationCurveData,
        &animationEasing,
        &animationDataRevealMode,
    &groupEnd,

    &barGroup,
    &barSpacing,
    &barBaselineMode,
    &customBarBaseline,
    &barColorMode,
    &positiveBarColor,
    &negativeBarColor,
    &revealMode,
    &groupEnd,

    &lineGroup,
    &lineStyle,
    &groupEnd,

    &referenceLineGroup,
    &meanLineEnabled,
    &meanLineColor,
    &meanLineWidth,
    &meanLineOpacity,
    &meanLineStyle,
    &meanLineShowLabel,
    &meanLineLabelPrecision,
    &aboveBelowMeanEnabled,
    &aboveMeanColor,
    &belowMeanColor,
    &meanDifferenceAreaFillEnabled,
    &meanAreaOpacity,
    &standardDeviationBandEnabled,
    &standardDeviationMultiplier,
    &standardDeviationBandColor,
    &standardDeviationBandOpacity,
    &standardDeviationBoundaryLinesEnabled,
    &standardDeviationBoundaryLineColor,
    &standardDeviationBoundaryLineWidth,
    &standardDeviationBoundaryLineStyle,
    &groupEnd,

    &regressionGroup,
    &regressionEnabled,
    &regressionColor,
    &regressionWidth,
    &regressionOpacity,
    &regressionStyle,
    &residualLinesEnabled,
    &residualLineColor,
    &residualLineWidth,
    &residualLineOpacity,
    &residualLineStyle,
    &showRegressionEquation,
    &outlierDetectionMode,
    &outlierIqrThreshold,
    &outlierZThreshold,
    &outlierColor,
    &outlierSize,
    &groupEnd,

    &curveFittingGroup,
    &curveEnabled,
    &curveModel,
    &curveFitMode,
    &polynomialDegree,
    &movingAverageWindow,
    &manualCurveA0,
    &manualCurveA1,
    &manualCurveA2,
    &manualCurveA3,
    &manualCurveA4,
    &manualCurveA5,
    &curveColor,
    &curveWidth,
    &curveOpacity,
    &showCurveEquation,
    &showCurveRSquared,
    &showAdjustedCurveRSquared,
    &curveInfoPosition,
    &curveInfoSize,
    &groupEnd,

    &functionPlottingGroup,
    &functionPlottingEnabled,
    &functionInputMode,
    &functionExpression,
    &piecewiseDefinition,
    &functionXMin,
    &functionXMax,
    &functionViewportMode,
    &functionViewportYMin,
    &functionViewportYMax,
    &functionOutputRangeEnabled,
    &functionOutputHasMinimum,
    &functionOutputMinimum,
    &functionOutputMinimumInclusive,
    &functionOutputHasMaximum,
    &functionOutputMaximum,
    &functionOutputMaximumInclusive,
    &functionColor,
    &functionWidth,
    &functionOpacity,
    &showFunctionAsymptotes,
    &functionAsymptoteColor,
    &functionAsymptoteWidth,
    &functionAsymptoteOpacity,
    &groupEnd,

    &polarGroup,
    &polarStyle,
    &polarBorderEnabled,
    &polarBorderColor,
    &polarBorderWidth,
        &polarStartAngle,
    &polarDirection,
    &polarInnerRadius,
    &boxOrientation,
    &boxWhiskerMode,
    &boxWidth,
    &boxFillColor,
    &boxFillOpacity,
    &boxBorderColor,
    &boxBorderWidth,
    &boxMedianColor,
    &boxMedianWidth,
    &boxWhiskerColor,
    &boxWhiskerWidth,
    &boxWhiskerCapSize,
    &groupEnd,

    &backgroundImageGroup,
    &backgroundImageEnabled,
    &backgroundImagePath,
    &backgroundImageFitMode,
    &backgroundImageOpacity,
    &backgroundImageScale,
    &groupEnd,

    // Append-only Part 1 registration preserves every pre-existing item
    // position and project default. Custom UI integration is deferred.
    &heatmapGroup,
    &heatmapRows,
    &heatmapColumns,
    &heatmapLowColor,
    &heatmapHighColor,
    &heatmapCellSpacing,
    &heatmapDefaultValue,
    &heatmapRevealPattern,
    &heatmapRevealTiming,
    &heatmapValueLabelsEnabled,
    &heatmapValueLabelColor,
    &heatmapValueLabelSize,
    &heatmapCategoryLabelsEnabled,
    &heatmapLegendEnabled,
    &heatmapRowLabels,
    &heatmapColumnLabels,
    &heatmapLabelTiming,
    &groupEnd,

    // PR #38 append-only Host field. Keeping this after every existing item
    // preserves all pre-existing positional storage indices.
    &standardDeviationMode,

    // PR #39 append-only Normal Distribution presentation fields.
    &distributionGroup,
    &distributionExtent,
    &distributionCurveColor,
    &distributionCurveWidth,
    &distributionBaselineEnabled,
    &distributionBaselineColor,
    &distributionBaselineWidth,
    &distributionMeanLineEnabled,
    &distributionMeanLineColor,
    &distributionMeanLineWidth,
    &distributionSigmaBoundariesEnabled,
    &distributionSigmaBoundaryColor,
    &distributionSigmaBoundaryWidth,
    &distributionIntervalFillEnabled,
    &distributionIntervalColor,
    &distributionIntervalOpacity,
    &distributionSigmaLabelsEnabled,
    &distributionPercentageLabelsEnabled,
    &distributionPercentageDisplay,
    &groupEnd,

    // PR #40 Gate B append-only residual-distance presentation fields.
    &regressionResidualBandGroup,
    &regressionResidualBandEnabled,
    &regressionResidualThresholdMultiplier,
    &regressionResidualBandColor,
    &regressionResidualBandOpacity,
    &regressionResidualOutlierHighlightEnabled,
    &groupEnd,

    // PR #40 Gate C append-only regression annotation field.  The existing
    // Show Regression Equation item remains the formula authority.
    &showRegressionRSquared,

    // PR #41 Gate B append-only Formal distribution selector. Default Normal
    // preserves PR #39 and all existing project visuals.
    &distributionFitMode,
    // PR #41 Gate C append-only KDE presentation state.
    &kdeBandwidthMode,
    &kdeManualBandwidth,
    &kdeQuantileRegionsEnabled,
    &kdeQuantileRegion,
    &kdeQuantileBoundariesEnabled,
    &kdeQuantileLabelsEnabled,
    &kdeCurveColor,
    &kdeCurveWidth,
    &kdeRegionColor,
    &kdeRegionOpacity,

#if BASIC_S_COMPOSITE_TRANSPORT_STAGE >= 0
    // PR #48 append-only bounded transport. Element descriptors are committed
    // first by the UI; Composite Header is written last as the atomic marker.
    &compositePlacements[0], &compositeData[0], &compositeXData[0],
    &compositePresentation[0], &compositeAnimation[0], &compositeHeatmap[0],
    &compositePlacements[1], &compositeData[1], &compositeXData[1],
    &compositePresentation[1], &compositeAnimation[1], &compositeHeatmap[1],
    &compositePlacements[2], &compositeData[2], &compositeXData[2],
    &compositePresentation[2], &compositeAnimation[2], &compositeHeatmap[2],
    &compositePlacements[3], &compositeData[3], &compositeXData[3],
    &compositePresentation[3], &compositeAnimation[3], &compositeHeatmap[3],
    &compositeHeader,
#endif

    // PR #62 Hotfix B append-only Host temporal mapping fields. They remain
    // after every pre-existing descriptor to preserve project ordinals.
    &animationHostStart,
    &animationHostEnd,

    // PR #66 remains append-only after the PR #62 Host range fields.
    &workflowGeneratedEndpoints[0],
    &workflowGeneratedEndpoints[1],
    &workflowGeneratedPointChunks[0],
    &workflowGeneratedPointChunks[1],
    &workflowGeneratedPointChunks[2],
    &workflowGeneratedPointChunks[3],
    &workflowGeneratedHeader,

    // PR #67 append-only sequence capacity. Keep every PR #66 ordinal above.
    &workflowGeneratedEndpoints[2],
    &workflowGeneratedEndpoints[3],
    &workflowGeneratedPointChunks[4],
    &workflowGeneratedPointChunks[5],
    &workflowGeneratedPointChunks[6],

    // PR #73 Hotfix A append-only Chart consumer topology. This derived
    // renderer transport preserves Dataset gaps/groups without changing the
    // canonical TypedDataset or the existing Dynamic Data descriptor.
    &chartSegmentTopology,

    // PR #74 append-only bounded canonical mathematical-animation transport.
    &workflowMathAnimationHeader,
    &workflowMathAnimationMatrix,

    // PR #76 append-only bounded matrix-transformation sequence transport.
    // The v2 descriptors above remain in place for backward compatibility.
    &workflowMatrixSequenceChunks[0],
    &workflowMatrixSequenceChunks[1],
    &workflowMatrixSequenceHeader,

    // PR #77 append-only operand descriptor shared by v2 single transform
    // and v3 sequence transport.  Legacy projects omit it and decode to the
    // established built-in shape.
    &workflowMatrixTransformObject,

    // PR #77 Hotfix A append-only expression state.  Each payload remains
    // independently bounded by the Host 1024-byte DATA limit.
    &workflowMatrixExpressions,
    &workflowMatrixSequenceExpressionChunks[0],
    &workflowMatrixSequenceExpressionChunks[1],
    &workflowMatrixSequenceExpressionChunks[2],
    &workflowMatrixSequenceExpressionChunks[3],

    // PR #78 append-only semantic view/vector-operation descriptor shared by
    // single and sequence linear-transformation transports.
    &workflowLinearTransformSemantic,

    // PR #79 append-only bounded canonical calculation-sequence transport.
    // Chunks are written before the header commit marker.
    &workflowMatrixCalculationChunks[0],
    &workflowMatrixCalculationChunks[1],
    &workflowMatrixCalculationHeader,

    // PR #80 append-only Matrix-B companion payloads.  The existing PR #79
    // descriptors retain their binary size and ordinal; v2 headers commit the
    // companion generation only after both bounded chunks are written.
    &workflowMatrixCalculationMatrixOperandChunks[0],
    &workflowMatrixCalculationMatrixOperandChunks[1],

    // PR #82 append-only Matrix-A source and bounded power parameter state.
    &workflowMatrixCalculationParameterChunks[0],
    &workflowMatrixCalculationParameterChunks[1],

    // PR #83 append-only first-class Scalar operand/source state.
    &workflowMatrixCalculationScalarOperandChunks[0],
    &workflowMatrixCalculationScalarOperandChunks[1],

    // PR #86 append-only axis-layout state. Defaults retain Bottom/Left and
    // Plot Edge, so legacy projects preserve their presentation.
    &axisLayoutGroup,
    &xAxisPosition,
    &yAxisPosition,
    &xAxisCustomValue,
    &yAxisCustomValue,
    &axisTitlePosition,
    &groupEnd,

    nullptr
};

}
