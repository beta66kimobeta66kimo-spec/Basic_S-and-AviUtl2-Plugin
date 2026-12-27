#include "Application/ProjectSerializer.h"
#include "BoardContentValidation.h"
#include "Application/PersistentValueRecords.h"

#include <algorithm>
#include <any>
#include <array>
#include <atomic>
#include <bit>
#include <charconv>
#include <chrono>
#include <cmath>
#include <codecvt>
#include <fstream>
#include <limits>
#include <locale>
#include <memory>
#include <optional>
#include <set>
#include <type_traits>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace Application
{
namespace
{
constexpr std::array<std::byte, 8> kMagic{
    std::byte{0x42}, std::byte{0x53}, std::byte{0x50}, std::byte{0x4a},
    std::byte{13}, std::byte{10}, std::byte{26}, std::byte{10}};
// The current project format stores the chart snapshot alongside registered data.
// Bound capacity for a 100K-row source + derived dataset + chart snapshot.
// This is a reader/writer admission limit, not a wire-format change.
// Source (3.2M cells), packed scores and one materialized score table can
// coexist. Keep the encoded cap below the shared 512 MiB background budget.
// A 1M x 10 schema-34 table needs ~298 MB (28 bytes/cell plus
// row IDs, length fields and text). Preserve the old ceiling on x86.
constexpr std::size_t kMaximumProjectBytes = (sizeof(void*)==8?320:256) * 1024 * 1024;
static bool LargeArchiveFits(std::size_t bytes,bool reading){
#ifdef _WIN32
    if(bytes>(256ULL<<20)){
        MEMORYSTATUSEX m{sizeof(m)};
        // Reserve input plus expansion to typed cells and validation scratch.
        const auto required=bytes*(reading?6ULL:2ULL)+(512ULL<<20);
        return GlobalMemoryStatusEx(&m)&&m.ullAvailPhys>=required&&
               m.ullAvailPageFile>=required&&m.ullAvailVirtual>=required;
    }
#endif
    return true;
}
constexpr std::size_t kMaximumStringBytes = 1024 * 1024;
constexpr std::size_t kMaximumCollectionEntries = 10000;
constexpr std::size_t kMaximumDatasetRows = 1'000'000;

enum class CodecFailure { None, Truncated, Limit, Invalid, Unsupported };

template<typename T, bool = std::is_enum_v<T>> struct StoredScalar { using type = T; };
template<typename T> struct StoredScalar<T, true> { using type = std::underlying_type_t<T>; };

class Writer
{
public:
    static constexpr bool reading = false;
    std::vector<std::byte> bytes;
    CodecFailure failure = CodecFailure::None;
    const char* context = "";
    std::uint32_t projectSchema = ProjectSerializer::kSchemaVersion;

    template<typename T> bool Scalar(T& value)
    {
        static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>);
        using Stored = typename StoredScalar<T>::type;
        Stored stored = static_cast<Stored>(value);
        if constexpr (std::is_floating_point_v<Stored>)
            if (!std::isfinite(stored)) { failure = CodecFailure::Invalid; return false; }
        if constexpr (std::is_same_v<Stored, bool>)
        {
            bytes.push_back(stored ? std::byte{1} : std::byte{0});
        }
        else
        {
            using Bits = std::conditional_t<sizeof(Stored) == 1, std::uint8_t,
                std::conditional_t<sizeof(Stored) == 2, std::uint16_t,
                std::conditional_t<sizeof(Stored) == 4, std::uint32_t,
                std::uint64_t>>>;
            const Bits bits = std::bit_cast<Bits>(stored);
            for (std::size_t index = 0; index < sizeof(Stored); ++index)
                bytes.push_back(static_cast<std::byte>(
                    (bits >> (index * 8)) & static_cast<Bits>(0xff)));
        }
        return bytes.size() <= kMaximumProjectBytes ||
            (failure = CodecFailure::Limit, false);
    }
};

class Reader
{
public:
    static constexpr bool reading = true;
    std::span<const std::byte> bytes;
    std::size_t offset = 0;
    CodecFailure failure = CodecFailure::None;
    const char* context = "";
    std::uint32_t projectSchema = 0;

    template<typename T> bool Scalar(T& value)
    {
        static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>);
        using Stored = typename StoredScalar<T>::type;
        if (sizeof(Stored) > bytes.size() - (std::min)(offset, bytes.size()))
        { failure = CodecFailure::Truncated; return false; }
        Stored stored{};
        if constexpr (std::is_same_v<Stored, bool>)
        {
            const auto raw = std::to_integer<unsigned int>(bytes[offset++]);
            if (raw > 1) { failure = CodecFailure::Invalid; return false; }
            stored = raw != 0;
        }
        else
        {
            using Bits = std::conditional_t<sizeof(Stored) == 1, std::uint8_t,
                std::conditional_t<sizeof(Stored) == 2, std::uint16_t,
                std::conditional_t<sizeof(Stored) == 4, std::uint32_t,
                std::uint64_t>>>;
            Bits bits = 0;
            for (std::size_t index = 0; index < sizeof(Stored); ++index)
                bits |= static_cast<Bits>(
                    std::to_integer<unsigned int>(bytes[offset++])) <<
                    (index * 8);
            stored = std::bit_cast<Stored>(bits);
        }
        if constexpr (std::is_floating_point_v<Stored>)
            if (!std::isfinite(stored)) { failure = CodecFailure::Invalid; return false; }
        value = static_cast<T>(stored);
        return true;
    }
};

template<typename A, typename T>
requires (std::is_arithmetic_v<T> || std::is_enum_v<T>)
bool Io(A& archive, T& value) { return archive.Scalar(value); }

template<typename A>
bool Io(A& archive, std::string& value)
{
    if constexpr (!A::reading)
        if (value.size() > kMaximumStringBytes)
        { archive.failure = CodecFailure::Limit; return false; }
    std::uint32_t size = static_cast<std::uint32_t>(value.size());
    if (!Io(archive, size) || size > kMaximumStringBytes)
    { archive.failure = CodecFailure::Limit; return false; }
    if constexpr (A::reading)
    {
        if (size > archive.bytes.size() -
            (std::min)(archive.offset, archive.bytes.size()))
        { archive.failure = CodecFailure::Truncated; return false; }
        value.resize(size);
        for (std::size_t index = 0; index < size; ++index)
            value[index] = static_cast<char>(std::to_integer<unsigned char>(
                archive.bytes[archive.offset + index]));
        archive.offset += size;
    }
    else
    {
        if(size>kMaximumProjectBytes-archive.bytes.size()){
            archive.failure=CodecFailure::Limit;return false;
        }
        for (const unsigned char character : value)
            archive.bytes.push_back(static_cast<std::byte>(character));
        if (archive.bytes.size() > kMaximumProjectBytes)
        { archive.failure = CodecFailure::Limit; return false; }
    }
    return true;
}

template<typename A>
bool Io(A& archive, std::wstring& value)
{
    std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;
    std::string utf8;
    try
    {
        if constexpr (!A::reading) utf8 = converter.to_bytes(value);
        if (!Io(archive, utf8)) return false;
        if constexpr (A::reading) value = converter.from_bytes(utf8);
    }
    catch (...) { archive.failure = CodecFailure::Invalid; return false; }
    return true;
}

template<typename A, typename T>
bool Io(A& archive, std::optional<T>& value)
{
    bool present = value.has_value();
    if (!Io(archive, present)) return false;
    if constexpr (A::reading) { if (present) value.emplace(); else value.reset(); }
    return !present || Io(archive, *value);
}

template<typename A, typename T>
bool Io(A& archive, std::vector<T>& values,
    std::size_t maximum = kMaximumCollectionEntries)
{
    if constexpr (!A::reading)
        if (values.size() > maximum ||
            values.size() > (std::numeric_limits<std::uint32_t>::max)())
        { archive.failure = CodecFailure::Limit; return false; }
    std::uint32_t count = static_cast<std::uint32_t>(values.size());
    if (!Io(archive, count) || count > maximum)
    { archive.failure = CodecFailure::Limit; return false; }
    if constexpr (A::reading) values.resize(count);
    for (auto& value : values) if (!Io(archive, value)) return false;
    return true;
}

template<typename A, typename T, std::size_t N>
bool Io(A& archive, std::array<T, N>& values)
{ for (auto& value : values) if (!Io(archive, value)) return false; return true; }

template<typename A, typename T, std::size_t N>
bool Io(A& archive, T (&values)[N])
{ for (auto& value : values) if (!Io(archive, value)) return false; return true; }

template<typename A, typename T>
bool Io(A& archive, std::set<T>& values)
{
    std::vector<T> ordered;
    if constexpr (!A::reading) ordered.assign(values.begin(), values.end());
    if (!Io(archive, ordered, kMaximumCollectionEntries)) return false;
    if constexpr (A::reading)
    {
        values = {ordered.begin(), ordered.end()};
        if (values.size() != ordered.size())
        { archive.failure = CodecFailure::Invalid; return false; }
    }
    return true;
}
template<typename A, typename K, typename V>
bool Io(A& archive, std::map<K,V>& values)
{
    if constexpr(!A::reading)
        if(values.size()>kMaximumCollectionEntries)
        {archive.failure=CodecFailure::Limit;return false;}
    std::uint32_t count=static_cast<std::uint32_t>(values.size());
    if(!Io(archive,count)||count>kMaximumCollectionEntries)
    {archive.failure=CodecFailure::Limit;return false;}
    if constexpr(A::reading)
    {
        values.clear();for(std::uint32_t i=0;i<count;++i)
        {K key;V value;if(!Io(archive,key)||!Io(archive,value))return false;
            if(!values.emplace(std::move(key),std::move(value)).second)
            {archive.failure=CodecFailure::Invalid;return false;}
        }
    }
    else for(auto& [key,value]:values)
    {auto copy=key;if(!Io(archive,copy)||!Io(archive,value))return false;}
    return true;
}

#define IO_FIELD(value, field) archive.context = #field; if (!Io(archive, value.field)) return false

template<typename A> bool Io(A& archive, EditorDataPoint& value)
{ IO_FIELD(value, value); IO_FIELD(value, color); IO_FIELD(value, opacity); return true; }

template<typename A> bool Io(A& archive, SerializedCurveNode& value)
{
    IO_FIELD(value, x); IO_FIELD(value, y); IO_FIELD(value, inDx);
    IO_FIELD(value, inDy); IO_FIELD(value, outDx); IO_FIELD(value, outDy);
    IO_FIELD(value, flags); return true;
}

template<typename A> bool Io(A& archive, SerializedAnimationCurve& value)
{
    IO_FIELD(value, version); IO_FIELD(value, count); IO_FIELD(value, nodes);
    if constexpr (A::reading) if (!IsValidAnimationCurve(value))
    { archive.failure = CodecFailure::Invalid; return false; }
    return true;
}

template<typename A> bool Io(A& archive, XData::State& value)
{ IO_FIELD(value, mode); IO_FIELD(value, values); return true; }

template<typename A> bool Io(A& archive, ColorRules::ColorRuleState& value)
{
    IO_FIELD(value, mode); IO_FIELD(value, unifiedColor); IO_FIELD(value, palette);
    IO_FIELD(value, gradientStartColor); IO_FIELD(value, gradientEndColor); return true;
}

template<typename A> bool Io(A& archive, ColorRules::OpacityRuleState& value)
{
    IO_FIELD(value, mode); IO_FIELD(value, unifiedOpacity);
    IO_FIELD(value, indexStartOpacity); IO_FIELD(value, indexEndOpacity);
    IO_FIELD(value, valueMinOpacity); IO_FIELD(value, valueMaxOpacity);
    IO_FIELD(value, centerOpacity); IO_FIELD(value, edgeOpacity); return true;
}

template<typename A> bool Io(A& archive, FunctionOutputRange& value)
{
    IO_FIELD(value, enabled); IO_FIELD(value, hasMinimum); IO_FIELD(value, minimum);
    IO_FIELD(value, minimumInclusive); IO_FIELD(value, hasMaximum);
    IO_FIELD(value, maximum); IO_FIELD(value, maximumInclusive); return true;
}

template<typename A> bool Io(A& archive, PiecewiseFunctionDefinition& value)
{
    std::wstring encoded;
    if constexpr (!A::reading) encoded = SerializePiecewiseDefinition(value);
    if (!Io(archive, encoded)) return false;
    if constexpr (A::reading) if (!DeserializePiecewiseDefinition(encoded, value))
    { archive.failure = CodecFailure::Invalid; return false; }
    return true;
}

template<typename A> bool Io(A& archive, Mathematics::RelationSystem& value)
{
    std::wstring encoded;
    if constexpr (!A::reading) encoded = Mathematics::SerializeRelationSystem(value);
    if (!Io(archive, encoded)) return false;
    if constexpr (A::reading) if (!Mathematics::DeserializeRelationSystem(encoded, value))
    { archive.failure = CodecFailure::Invalid; return false; }
    return true;
}

template<typename A> bool Io(A& archive, SeriesVisualStyle& value)
{
    IO_FIELD(value,stableSeriesIdentity);IO_FIELD(value,strokeColor);
    IO_FIELD(value,strokeWidth);IO_FIELD(value,strokePattern);
    IO_FIELD(value,fillColor);IO_FIELD(value,fillOpacity);
    IO_FIELD(value,markerShape);IO_FIELD(value,markerSize);
    IO_FIELD(value,visible);return true;
}

template<typename A> bool Io(A& archive, EditorState& s)
{
    IO_FIELD(s, chartType); IO_FIELD(s, backgroundImageEnabled);
    IO_FIELD(s, backgroundImagePath); IO_FIELD(s, backgroundImageFitMode);
    IO_FIELD(s, backgroundImageOpacity); IO_FIELD(s, backgroundImageScale);
    IO_FIELD(s, valueMode); IO_FIELD(s, width); IO_FIELD(s, height);
    if (!Io(archive, s.data, XData::kCapacity) ||
        !Io(archive, s.datasetSegmentStarts, XData::kCapacity)) return false;
    IO_FIELD(s, xData); IO_FIELD(s, colorRule); IO_FIELD(s, opacityRule);
#define E(field) IO_FIELD(s, field);
    E(backgroundColor) E(backgroundBorderColor) E(backgroundOpacity)
    E(gridVisible) E(gridColor) E(gridOpacity) E(gridThickness)
    E(borderThickness) E(borderOpacity) E(rows) E(columns) E(spacing)
    E(barBaselineMode) E(customBarBaseline) E(barColorMode)
    E(positiveBarColor) E(negativeBarColor) E(lineStyle) E(markerShape)
    E(markerSize) E(polarStyle) E(sliceBorder) E(direction) E(innerRadius)
    E(borderWidth) E(startAngle) E(boxOrientation) E(boxWhiskerMode)
    E(boxWidth) E(boxFillOpacity) E(boxBorderWidth) E(boxMedianWidth)
    E(boxWhiskerWidth) E(boxWhiskerCapSize) E(boxFillColor)
    E(boxBorderColor) E(boxMedianColor) E(boxWhiskerColor)
    E(heatmapRows) E(heatmapColumns) E(heatmapCellSpacing)
    E(heatmapValueLabelSize) E(heatmapDefaultValue) E(heatmapLowColor)
    E(heatmapHighColor) E(heatmapValueLabelColor)
    E(heatmapValueLabelsEnabled) E(heatmapCategoryLabelsEnabled)
    E(heatmapLegendEnabled) E(heatmapLabelTiming) E(heatmapRevealPattern)
    E(heatmapRevealTiming)
    if (!Io(archive, s.heatmapRowLabels, 4096) ||
        !Io(archive, s.heatmapColumnLabels, 4096)) return false;
    E(distributionExtent) E(distributionCurveWidth) E(distributionBaselineWidth)
    E(distributionMeanWidth) E(distributionSigmaWidth) E(distributionFillOpacity)
    E(kdeManualBandwidth) E(kdeCurveWidth) E(kdeRegionOpacity)
    E(distributionCurveColor) E(distributionBaselineColor)
    E(distributionMeanColor) E(distributionSigmaColor) E(distributionFillColor)
    E(kdeCurveColor) E(kdeRegionColor) E(distributionBaselineEnabled)
    E(distributionMeanEnabled) E(distributionSigmaEnabled)
    E(distributionFillEnabled) E(distributionSigmaLabels)
    E(distributionPercentageLabels) E(distributionPercentageMode)
    E(distributionFitMode) E(kdeBandwidthMode) E(kdeRegionsEnabled)
    E(kdeRegionSelection) E(kdeBoundariesEnabled) E(kdeLabelsEnabled)
    E(meanLineEnabled) E(meanLineStyle) E(aboveBelowMeanEnabled)
    E(meanDifferenceAreaFillEnabled) E(meanLineWidth) E(meanLineOpacity)
    E(meanAreaOpacity) E(meanLineColor) E(aboveMeanColor) E(belowMeanColor)
    E(sdBandEnabled) E(sdMode) E(sdBoundaryLinesEnabled)
    E(sdBoundaryLineStyle) E(sdMultiplier) E(sdBandOpacity)
    E(sdBoundaryLineWidth) E(sdBandColor) E(sdBoundaryLineColor)
    E(regressionEnabled) E(regressionStyle) E(residualLinesEnabled)
    E(residualLineStyle) E(outlierDetectionMode) E(regressionFormulaEnabled)
    E(regressionRSquaredEnabled) E(regressionResidualBandEnabled)
    E(regressionResidualOutlierHighlightEnabled) E(regressionWidth)
    E(regressionOpacity) E(residualLineWidth) E(residualLineOpacity)
    E(outlierIqrThreshold) E(outlierZThreshold) E(outlierSize)
    E(regressionResidualThresholdMultiplier) E(regressionResidualBandOpacity)
    E(regressionColor) E(residualLineColor) E(outlierColor)
    E(regressionResidualBandColor) E(curveEnabled) E(curveModel)
    E(curveFitMode) E(polynomialDegree) E(movingAverageWindow)
    E(manualCurveCoefficients) E(curveColor) E(curveWidth) E(curveOpacity)
    E(curveInfoSize) E(showCurveEquation) E(showCurveRSquared)
    E(showAdjustedCurveRSquared) E(curveInfoPosition) E(functionEnabled)
    E(showAsymptotes) E(functionInputMode) E(functionExpression)
    E(piecewiseFunction) E(relationSystem) E(functionOutputRange)
    E(functionXMin) E(functionXMax) E(functionViewportMode)
    E(functionViewportYMin) E(functionViewportYMax) E(functionColor)
    E(asymptoteColor) E(functionWidth) E(functionOpacity)
    E(asymptoteWidth) E(asymptoteOpacity) E(xAxisTitleEnabled)
    E(yAxisTitleEnabled) E(xAxisTitleText) E(yAxisTitleText)
    E(showXAxis) E(showYAxis) E(showXAxisTicks) E(showYAxisTicks)
    E(showXAxisLabels) E(showYAxisLabels) E(axisLabelColorMode)
    E(axisTitleColorMode) E(xAxisPosition) E(yAxisPosition)
    E(axisTitlePosition) E(xAxisCustomValue) E(yAxisCustomValue)
    E(axisWidth) E(axisOpacity) E(axisTickLength) E(axisLabelSize)
    E(axisTitleSize) E(axisColor) E(axisLabelColor) E(axisTitleColor)
    if (archive.projectSchema >= ProjectSerializer::kChartStyleSchemaVersion)
    {
        E(xAxisStyleOverride) E(yAxisStyleOverride) E(tickStyleOverride)
        E(xAxisColor) E(yAxisColor) E(axisTickColor)
        E(xAxisWidth) E(yAxisWidth) E(xAxisOpacity) E(yAxisOpacity)
        E(axisTickWidth) E(areaFillOpacity) E(areaStrokeOpacity)
        E(areaStrokeWidth)
    }
    else if constexpr (A::reading)
    {
        s.xAxisStyleOverride = s.yAxisStyleOverride = s.tickStyleOverride = 0;
        s.xAxisColor = s.yAxisColor = s.axisTickColor = s.axisColor;
        s.xAxisWidth = s.yAxisWidth = s.axisTickWidth = s.axisWidth;
        s.xAxisOpacity = s.yAxisOpacity = s.axisOpacity;
        s.areaFillOpacity = 45.0; s.areaStrokeOpacity = 100.0;
        s.areaStrokeWidth = 2.0;
    }
    if(archive.projectSchema>=ProjectSerializer::kAdvancedPresentationSchemaVersion)
    {
        E(chartTitle) E(chartSubtitle) E(chartTitleSize) E(chartSubtitleSize)
        E(legendTextSize) E(legendSwatchSize) E(chartPadding)
        E(chartTitleColor) E(chartSubtitleColor) E(legendPosition)
        E(boxWhiskerMultiplier)
        if(!Io(archive,s.seriesStyles,256))return false;
    }
    else if constexpr(A::reading)
    {
        s.chartTitle.clear();s.chartSubtitle.clear();s.chartTitleSize=20.0;
        s.chartSubtitleSize=13.0;s.legendTextSize=12.0;
        s.legendSwatchSize=12.0;s.chartPadding=12.0;
        s.chartTitleColor=0x00FFFFFF;s.chartSubtitleColor=0x00C8C8C8;
        s.legendPosition=ChartLegendPosition::Automatic;
        s.boxWhiskerMultiplier=1.5;s.seriesStyles.clear();
    }
    E(animationEnabled) E(animationMode) E(animationProgress)
    E(animationEasing) E(animationRevealMode) E(animationGrowMode)
    E(animationStartValue) E(animationEndValue) E(animationTemporalSource)
    E(animationPreviewDuration) E(animationHostStart) E(animationHostEnd)
    E(animationCurve)
    if (archive.projectSchema >= ProjectSerializer::kAnimationRefinementSchemaVersion)
    {
        E(animationMaskAngle) E(animationStaggerFraction)
        E(animationStaggerOrder)
    }
    else if constexpr (A::reading)
    {
        s.animationMaskAngle = 0.0;
        s.animationStaggerFraction = 0.0;
        s.animationStaggerOrder = 0;
    }
#undef E
    if constexpr (A::reading)
    {
        std::wstring error;
        if (!ValidateEditorState(s, error))
        { archive.failure = CodecFailure::Invalid; return false; }
    }
    return true;
}

template<typename A, typename Tag>
bool Io(A& archive, Workflow::StableId<Tag>& value)
{
    std::string text;
    if constexpr (!A::reading) text = value.Value();
    if (!Io(archive, text)) return false;
    if constexpr (A::reading)
    {
        value = Workflow::StableId<Tag>{std::move(text)};
        if (!value.IsValid()) { archive.failure = CodecFailure::Invalid; return false; }
    }
    return true;
}

template<typename A> bool Io(A& archive, DataModel::DataPoint& value)
{ IO_FIELD(value, x); IO_FIELD(value, y); return true; }
template<typename A> bool Io(A& archive, DataModel::DataSeries& value)
{
    if (!Io(archive, value.points, XData::kCapacity)) return false;
    if constexpr (A::reading) if (!DataModel::ValidateDataSeries(value))
    { archive.failure = CodecFailure::Invalid; return false; }
    return true;
}

template<typename A> bool Io(A& archive, MatrixData& value)
{
    std::uint32_t rows = static_cast<std::uint32_t>(value.Rows());
    std::uint32_t columns = static_cast<std::uint32_t>(value.Columns());
    std::vector<double> cells;
    if constexpr (!A::reading) cells = value.Values();
    if (!Io(archive, rows) || !Io(archive, columns) ||
        rows > 4096 || columns > 4096 ||
        (rows && columns > kMaximumCollectionEntries / rows) ||
        !Io(archive, cells, kMaximumCollectionEntries) ||
        cells.size() != static_cast<std::size_t>(rows) * columns)
    { archive.failure = CodecFailure::Invalid; return false; }
    if constexpr (A::reading)
    {
        if (rows == 0 && columns == 0 && cells.empty()) value = MatrixData{};
        else
        {
            value = MatrixData(rows, columns, std::move(cells));
            if (!value.IsValid())
            { archive.failure = CodecFailure::Invalid; return false; }
        }
    }
    return true;
}

template<typename A> bool Io(A& archive, Workflow::DataReference& value)
{ IO_FIELD(value, resourceId); IO_FIELD(value, type); return true; }
template<typename A> bool Io(A& archive,
    DataModel::DatasetSeriesLabelOverride& value)
{ IO_FIELD(value, valueColumnId); IO_FIELD(value, displayName); return true; }
template<typename A> bool Io(A& archive, DataModel::DatasetChartMapping& value)
{
    IO_FIELD(value, mode); IO_FIELD(value, xColumnId); IO_FIELD(value, yColumnId);
    if (archive.projectSchema >=
        ProjectSerializer::kAnalysisChartSourceSchemaVersion)
    {
        IO_FIELD(value, source);
        if constexpr (A::reading)
            if (value.source < DataModel::DatasetChartSource::Original ||
                value.source > DataModel::DatasetChartSource::GroupedAggregated)
            { archive.failure = CodecFailure::Invalid; return false; }
    }
    else if constexpr (A::reading)
        value.source = DataModel::DatasetChartSource::Original;
    IO_FIELD(value, groupColumnId);
    if (archive.projectSchema >=
        ProjectSerializer::kExtendedMappingSchemaVersion)
    {
        IO_FIELD(value, additionalValueColumnIds);
        IO_FIELD(value, categoryColumnId); IO_FIELD(value, seriesColumnId);
        IO_FIELD(value, timeColumnId); IO_FIELD(value, labelColumnId);
        IO_FIELD(value, facetColumnId);
    }
    else if constexpr (A::reading)
    {
        value.additionalValueColumnIds.clear();
        value.categoryColumnId.clear(); value.seriesColumnId.clear();
        value.timeColumnId.clear(); value.labelColumnId.clear();
        value.facetColumnId.clear();
    }
    if (archive.projectSchema >=
        ProjectSerializer::kSemanticPresentationSchemaVersion)
    {
        IO_FIELD(value, legendMode); IO_FIELD(value, seriesLabelOverrides);
        if constexpr (A::reading)
            if (value.legendMode <
                    DataModel::DatasetSemanticPresentationMode::Auto ||
                value.legendMode >
                    DataModel::DatasetSemanticPresentationMode::Hidden)
            { archive.failure = CodecFailure::Invalid; return false; }
    }
    else if constexpr (A::reading)
    {
        value.legendMode = DataModel::DatasetSemanticPresentationMode::Auto;
        value.seriesLabelOverrides.clear();
    }
    if (archive.projectSchema >=
        ProjectSerializer::kParallelPresentationSchemaVersion)
    {
        IO_FIELD(value, parallelPresentationMode);
        IO_FIELD(value, activeSeriesIdentity);
        IO_FIELD(value, barLayoutMode); IO_FIELD(value, histogramMode);
        std::uint64_t binCount = value.histogramBinCount;
        if (!Io(archive, binCount) || binCount == 0 || binCount > 512)
        { archive.failure = CodecFailure::Invalid; return false; }
        if constexpr (A::reading) value.histogramBinCount =
            static_cast<std::size_t>(binCount);
        IO_FIELD(value, histogramEdges);
        if (value.histogramEdges.size() > 513 ||
            (!value.histogramEdges.empty() &&
                (value.histogramEdges.size() < 2 ||
                 !std::all_of(value.histogramEdges.begin(),
                    value.histogramEdges.end(),
                    [](double edge) { return std::isfinite(edge); }) ||
                 std::adjacent_find(value.histogramEdges.begin(),
                    value.histogramEdges.end(),
                    [](double left, double right)
                    { return !(right > left); }) !=
                        value.histogramEdges.end())))
        { archive.failure = CodecFailure::Invalid; return false; }
        if constexpr (A::reading)
            if (value.parallelPresentationMode <
                    DataModel::DatasetParallelPresentationMode::Combined ||
                value.parallelPresentationMode >
                    DataModel::DatasetParallelPresentationMode::Comparison ||
                value.barLayoutMode < DataModel::DatasetBarLayoutMode::Grouped ||
                value.barLayoutMode > DataModel::DatasetBarLayoutMode::Stacked ||
                value.histogramMode < DataModel::DatasetHistogramMode::None ||
                value.histogramMode > DataModel::DatasetHistogramMode::Density)
            { archive.failure = CodecFailure::Invalid; return false; }
    }
    else if constexpr (A::reading)
    {
        value.parallelPresentationMode =
            DataModel::DatasetParallelPresentationMode::Combined;
        value.activeSeriesIdentity.clear();
        value.barLayoutMode = DataModel::DatasetBarLayoutMode::Grouped;
        value.histogramMode = DataModel::DatasetHistogramMode::None;
        value.histogramBinCount = 10;
        value.histogramEdges.clear();
    }
    if (archive.projectSchema >= ProjectSerializer::kDataViewSchemaVersion)
    {
        IO_FIELD(value, tabType);
        IO_FIELD(value, dataViewDimensionColumnId);
        IO_FIELD(value, activeDataViewIdentity);
        IO_FIELD(value, dataViewOrdering);
        IO_FIELD(value, dataViewMissingKeyPolicy);
        IO_FIELD(value, dataViewTransitionEffect);
        IO_FIELD(value, dataViewTransitionDurationMilliseconds);
        IO_FIELD(value, dataViewTransitionEasing);
        if constexpr (A::reading)
            if (value.tabType < DataModel::DatasetTabType::Series ||
                value.tabType > DataModel::DatasetTabType::DataView ||
                value.dataViewOrdering < DataModel::DatasetViewOrdering::SourceOrder ||
                value.dataViewOrdering > DataModel::DatasetViewOrdering::KeyAscending ||
                value.dataViewMissingKeyPolicy < DataModel::DatasetMissingKeyPolicy::Exclude ||
                value.dataViewMissingKeyPolicy > DataModel::DatasetMissingKeyPolicy::SeparateTab ||
                value.dataViewTransitionEffect < DataModel::DatasetViewTransitionEffect::None ||
                value.dataViewTransitionEffect > DataModel::DatasetViewTransitionEffect::Reveal ||
                value.dataViewTransitionDurationMilliseconds > 60000 ||
                value.dataViewTransitionEasing < 0 ||
                value.dataViewTransitionEasing > 3)
            { archive.failure = CodecFailure::Invalid; return false; }
    }
    else if constexpr (A::reading)
    {
        value.tabType = DataModel::DatasetTabType::Series;
        value.dataViewDimensionColumnId.clear();
        value.activeDataViewIdentity.clear();
        value.dataViewOrdering = DataModel::DatasetViewOrdering::SourceOrder;
        value.dataViewMissingKeyPolicy = DataModel::DatasetMissingKeyPolicy::Exclude;
        value.dataViewTransitionEffect = DataModel::DatasetViewTransitionEffect::Crossfade;
        value.dataViewTransitionDurationMilliseconds = 300;
        value.dataViewTransitionEasing = 3;
    }
    return true;
}
template<typename A> bool Io(A& archive, Workflow::ChartInstanceState& value)
{ IO_FIELD(value, chartType); IO_FIELD(value, width); IO_FIELD(value, height); IO_FIELD(value, polarStyle); return true; }
template<typename A> bool Io(A& archive, Workflow::StyleInstanceState& value)
{
    IO_FIELD(value, colorMode); IO_FIELD(value, palette); IO_FIELD(value, primaryColor);
    IO_FIELD(value, borderColor); IO_FIELD(value, borderWidth); IO_FIELD(value, opacity); return true;
}
template<typename A> bool Io(A& archive, Workflow::AnimationInstanceState& value)
{
    IO_FIELD(value, enabled); IO_FIELD(value, mode); IO_FIELD(value, easing);
    IO_FIELD(value, revealMode); IO_FIELD(value, growMode); IO_FIELD(value, startValue);
    IO_FIELD(value, endValue); IO_FIELD(value, previewTemporalSource);
    IO_FIELD(value, previewDurationSeconds); IO_FIELD(value, hostRangeStart);
    IO_FIELD(value, hostRangeEnd); IO_FIELD(value, curve); return true;
}
template<typename A> bool Io(A& archive, Workflow::MatrixNodeState::InputSource& value)
{ IO_FIELD(value, nodeId); IO_FIELD(value, portId); return true; }

template<typename A> bool Io(A& archive, MatrixOperations::MatrixOperationRecord& value)
{ IO_FIELD(value, operation); IO_FIELD(value, inputA); IO_FIELD(value, inputB); return true; }
template<typename A> bool Io(A& archive, MatrixOperations::MatrixOperationHistoryRecord& value)
{
    IO_FIELD(value, version);
    if (!Io(archive, value.entries, 4096)) return false;
    std::uint64_t index = value.currentIndex;
    if (!Io(archive, index)) return false;
    if constexpr (A::reading) value.currentIndex = static_cast<std::size_t>(index);
    IO_FIELD(value, latestAppliedMatrix); return true;
}

template<typename A> bool Io(A& archive, Mathematics::Matrix2x2& value)
{ IO_FIELD(value, a); IO_FIELD(value, b); IO_FIELD(value, c); IO_FIELD(value, d); return true; }
template<typename A> bool Io(A& archive, Mathematics::MatrixExpression2x2& value)
{ IO_FIELD(value, a); IO_FIELD(value, b); IO_FIELD(value, c); IO_FIELD(value, d); return true; }
template<typename A> bool Io(A& archive, Mathematics::Vector2& value)
{ IO_FIELD(value, x); IO_FIELD(value, y); return true; }
template<typename A> bool Io(A& archive, Mathematics::VectorTransitionConfiguration& value)
{ IO_FIELD(value, source); IO_FIELD(value, target); return true; }
template<typename A> bool Io(A& archive, Mathematics::LinearTransformationViewConfiguration& value)
{
    IO_FIELD(value, showReferenceAxes); IO_FIELD(value, showReferenceGrid);
    IO_FIELD(value, showBasisVectors); IO_FIELD(value, showBasisGrid);
    IO_FIELD(value, showObject); IO_FIELD(value, showSourceGhost); return true;
}
template<typename A> bool Io(A& archive, Mathematics::MatrixTransformObjectConfiguration& value)
{
    IO_FIELD(value, type); IO_FIELD(value, point); IO_FIELD(value, vector);
    IO_FIELD(value, vectorMode); IO_FIELD(value, vectorTransition);
    IO_FIELD(value, functionExpression); IO_FIELD(value, functionXMin);
    IO_FIELD(value, functionXMax); IO_FIELD(value, imagePath);
    IO_FIELD(value, imageCenter); IO_FIELD(value, imageWidth);
    IO_FIELD(value, imageHeight); IO_FIELD(value, imageOpacity); return true;
}
template<typename A> bool Io(A& archive, Mathematics::TemporalMatrixTransformationConfiguration& value)
{
    IO_FIELD(value, source); IO_FIELD(value, customTarget); IO_FIELD(value, rotationDegrees);
    IO_FIELD(value, scaleX); IO_FIELD(value, scaleY); IO_FIELD(value, shearAxis);
    IO_FIELD(value, shearFactor); IO_FIELD(value, reflectionAxis); IO_FIELD(value, view);
    IO_FIELD(value, shape); IO_FIELD(value, gridExtent); IO_FIELD(value, object);
    IO_FIELD(value, customExpressionsEnabled); IO_FIELD(value, customExpressions); return true;
}
template<typename A> bool Io(A& archive, Mathematics::LinearTransformationPresentation& value)
{ IO_FIELD(value, view); IO_FIELD(value, shape); IO_FIELD(value, gridExtent); return true; }
template<typename A> bool Io(A& archive, Mathematics::MatrixTransformationOperator& value)
{
    IO_FIELD(value, source); IO_FIELD(value, customTarget); IO_FIELD(value, rotationDegrees);
    IO_FIELD(value, scaleX); IO_FIELD(value, scaleY); IO_FIELD(value, shearAxis);
    IO_FIELD(value, shearFactor); IO_FIELD(value, reflectionAxis);
    IO_FIELD(value, customExpressionsEnabled); IO_FIELD(value, customExpressions); return true;
}
template<typename A> bool Io(A& archive, Mathematics::MatrixTransformationStep& value)
{
    IO_FIELD(value, id); IO_FIELD(value, enabled); IO_FIELD(value, operation);
    IO_FIELD(value, durationSeconds); IO_FIELD(value, easing); return true;
}
template<typename A> bool Io(A& archive, Mathematics::MatrixTransformationSequence& value)
{
    IO_FIELD(value, nextStepId);
    if (!Io(archive, value.steps, Mathematics::kMaximumMatrixTransformationSteps)) return false;
    IO_FIELD(value, presentation); IO_FIELD(value, object); return true;
}
template<typename A> bool Io(A& archive, Mathematics::MatrixVectorMultiplyConfiguration& value)
{ IO_FIELD(value, matrix); IO_FIELD(value, vectorSource); return Io(archive, value.manualVector, 16); }
template<typename A> bool Io(A& archive, Mathematics::MatrixMatrixMultiplyConfiguration& value)
{ IO_FIELD(value, matrixA); IO_FIELD(value, matrixBSource); IO_FIELD(value, manualMatrixB); return true; }
template<typename A> bool Io(A& archive, Mathematics::MatrixCalculationOperation& value)
{
    IO_FIELD(value, id); IO_FIELD(value, enabled); IO_FIELD(value, type);
    IO_FIELD(value, durationSeconds); IO_FIELD(value, easing);
    IO_FIELD(value, matrixASource); IO_FIELD(value, scalarSource);
    IO_FIELD(value, manualScalar); IO_FIELD(value, matrixPowerExponent);
    IO_FIELD(value, matrixVector); IO_FIELD(value, matrixMatrix); return true;
}
template<typename A> bool Io(A& archive, Mathematics::CalculationPresentationConfiguration& value)
{ IO_FIELD(value, fontSize); return true; }
template<typename A> bool Io(A& archive, Mathematics::MatrixCalculationSequence& value)
{
    IO_FIELD(value, nextOperationId);
    if (!Io(archive, value.operations, Mathematics::kMaximumCalculationOperations)) return false;
    IO_FIELD(value, presentation); return true;
}
template<typename A> bool Io(A& archive, Mathematics::MathematicalAnimationConfiguration& value)
{
    IO_FIELD(value, mode); IO_FIELD(value, constructionStyle);
    IO_FIELD(value, durationSeconds); IO_FIELD(value, formulaStepDelay);
    IO_FIELD(value, matrixCellStepDelay); IO_FIELD(value, frameElementOffset);
    IO_FIELD(value, cellOrder); IO_FIELD(value, easing);
    IO_FIELD(value, linearTransformation); IO_FIELD(value, matrixTransformationSequence);
    IO_FIELD(value, matrixCalculationSequence); return true;
}

template<typename A> bool Io(A& archive, Workflow::SpatialColorInteractionPlan& value)
{ IO_FIELD(value, mode); IO_FIELD(value, strength); IO_FIELD(value, interactionRange); IO_FIELD(value, propagation); return true; }
template<typename A> bool Io(A& archive, Workflow::TransitionAppearanceSettings& value)
{ IO_FIELD(value, mode); IO_FIELD(value, fluidity); IO_FIELD(value, quality); IO_FIELD(value, splitMergeEventProgress); IO_FIELD(value, colorInteraction); return true; }
template<typename A> bool Io(A& archive, Workflow::TransitionMotionSettings& value)
{ IO_FIELD(value, profile); IO_FIELD(value, stagger); IO_FIELD(value, travelArc); IO_FIELD(value, settle); return true; }
template<typename A> bool Io(A& archive, Mathematics::RelationSamplingSpecification& value)
{
    IO_FIELD(value, start); IO_FIELD(value, end); IO_FIELD(value, mode);
    IO_FIELD(value, stepSize); std::uint64_t count = value.sampleCount;
    if (!Io(archive, count) || count > Mathematics::kMaximumRelationDatasetSamples)
    { archive.failure = CodecFailure::Limit; return false; }
    if constexpr (A::reading) value.sampleCount = static_cast<std::size_t>(count);
    IO_FIELD(value, endpointPolicy); return true;
}

template<typename A> bool Io(A& archive, DataModel::DatasetCategory& value)
{ IO_FIELD(value, id); IO_FIELD(value, displayName); return true; }
template<typename A> bool Io(A& archive, DataModel::DatasetColumn& value)
{
    IO_FIELD(value, id); IO_FIELD(value, displayName); IO_FIELD(value, role);
    IO_FIELD(value, valueType); IO_FIELD(value, unit); IO_FIELD(value, categories);
    IO_FIELD(value, temporalKind); return true;
}
template<typename A> bool Io(A& archive, DataModel::DatasetCell& value)
{
    IO_FIELD(value, status); IO_FIELD(value, value); IO_FIELD(value, payloadKind);
    IO_FIELD(value, textValue); IO_FIELD(value, temporalValue); return true;
}
template<typename A> bool Io(A& archive, DataModel::DatasetRowProvenance& value)
{
    IO_FIELD(value, sourceId); IO_FIELD(value, relationId);
    IO_FIELD(value, branchId); return true;
}
template<typename A> bool Io(A& archive, DataModel::DatasetRow& value)
{
    IO_FIELD(value, stableId); IO_FIELD(value, cells);
    IO_FIELD(value, provenance); return true;
}
template<typename A> bool Io(A& archive, DataModel::DatasetLineageEntry& value)
{ IO_FIELD(value, sourceDatasetId); IO_FIELD(value, transformationId); return true; }
template<typename A> bool Io(A& archive,
    DataModel::DatasetRowStorage<DataModel::DatasetRow>& rows)
{
    if(rows.size()>kMaximumDatasetRows ||
        rows.size()>(std::numeric_limits<std::uint32_t>::max)())
    {archive.failure=CodecFailure::Limit;return false;}
    std::uint32_t count=static_cast<std::uint32_t>(rows.size());
    if(!Io(archive,count) || count>kMaximumDatasetRows)
    {archive.failure=CodecFailure::Limit;return false;}
    if constexpr(A::reading)
    {
        // Every encoded row needs at least ID + cell count + provenance count.
        // Reject impossible counts before allocating chunk metadata.
        if(count>(archive.bytes.size()-(std::min)(archive.offset,archive.bytes.size()))/16)
        {archive.failure=CodecFailure::Truncated;return false;}
        DataModel::DatasetRowStorage<DataModel::DatasetRow> decoded;
        decoded.reserve(count);
        for(std::uint32_t i=0;i<count;++i)
        {DataModel::DatasetRow row;if(!Io(archive,row))return false;decoded.push_back(std::move(row));}
        rows=std::move(decoded);
    }
    else
        for(const auto& source:std::as_const(rows))
        {auto row=source;if(!Io(archive,row))return false;}
    return true;
}
template<typename A> bool Io(A& archive, DataModel::TypedDataset& value)
{
    IO_FIELD(value, schemaVersion); IO_FIELD(value, columns); IO_FIELD(value, rows);
    IO_FIELD(value, sourceId); IO_FIELD(value, origin); IO_FIELD(value, lineage);
    IO_FIELD(value, originalObservationCount);
    if constexpr (A::reading)
    {
        if (value.schemaVersion != DataModel::kTypedDatasetSchemaVersionV1 &&
            value.schemaVersion != DataModel::kTypedDatasetSchemaVersionV2 &&
            value.schemaVersion != DataModel::kTypedDatasetSchemaVersion)
        { archive.failure = CodecFailure::Unsupported; return false; }
        if (!value.IsValid())
        { archive.failure = CodecFailure::Invalid; return false; }
    }
    return true;
}
template<typename A> bool Io(A& archive,
    DataModel::DatasetOperationSpecification& value)
{
    IO_FIELD(value, operationId); IO_FIELD(value, kind);
    IO_FIELD(value, inputColumnIds); IO_FIELD(value, constant);
    IO_FIELD(value, missingPolicy); IO_FIELD(value, outputColumnId);
    IO_FIELD(value, outputDisplayName); IO_FIELD(value, outputUnit);
    if constexpr (A::reading)
    {
        if (value.operationId.empty() || value.outputColumnId.empty() ||
            value.outputDisplayName.empty() ||
            value.inputColumnIds.empty() || value.inputColumnIds.size() > 2 ||
            !std::isfinite(value.constant) ||
            value.kind < DataModel::DerivedColumnOperationKind::AddConstant ||
            value.kind > DataModel::DerivedColumnOperationKind::MeanCenter ||
            value.missingPolicy < DataModel::MissingValuePolicy::Exclude ||
            value.missingPolicy > DataModel::MissingValuePolicy::Fail)
        { archive.failure = CodecFailure::Invalid; return false; }
    }
    return true;
}
template<typename A> bool Io(A& archive,
    DataModel::DatasetFilterSpecification& value)
{
    IO_FIELD(value, columnId); IO_FIELD(value, comparison);
    IO_FIELD(value, operand);
    if constexpr (A::reading)
        if (value.columnId.empty() ||
            value.comparison < DataModel::DatasetFilterComparison::Equal ||
            value.comparison > DataModel::DatasetFilterComparison::IsNotMissing)
        { archive.failure = CodecFailure::Invalid; return false; }
    return true;
}
template<typename A> bool Io(A& archive,
    DataModel::DatasetGroupingSpecification& value)
{
    IO_FIELD(value, dimensionColumnId); IO_FIELD(value, valueColumnId);
    IO_FIELD(value, aggregation); IO_FIELD(value, includeMissingGroup);
    if constexpr (A::reading)
        if (value.dimensionColumnId.empty() || value.valueColumnId.empty() ||
            value.aggregation < DataModel::DatasetAggregationKind::Count ||
            value.aggregation > DataModel::DatasetAggregationKind::SampleStandardDeviation)
        { archive.failure = CodecFailure::Invalid; return false; }
    return true;
}

template<typename A> bool Io(A& archive,
    EditorStateSession::DatasetChartState& value)
{
    IO_FIELD(value, dataset);
    IO_FIELD(value, mapping);
    if (archive.projectSchema >=
        ProjectSerializer::kAnalysisOperationsSchemaVersion)
    {
        IO_FIELD(value, filter); IO_FIELD(value, grouping);
        IO_FIELD(value, operations);
    }
    else if constexpr (A::reading)
    {
        value.filter.reset(); value.grouping.reset();
        value.operations.clear();
    }
    return true;
}

template<typename A> bool Io(A& archive, DatasetId& value)
{ IO_FIELD(value,value); if constexpr(A::reading) if(!value.IsValid())
    {archive.failure=CodecFailure::Invalid;return false;} return true; }
template<typename A> bool Io(A& archive,
    DataModel::TransformationSortKey& value)
{
    IO_FIELD(value,columnId);IO_FIELD(value,direction);
    IO_FIELD(value,missingOrder);
    if constexpr(A::reading)
        if(value.columnId.empty()||
            value.direction<DataModel::SortDirection::Ascending||
            value.direction>DataModel::SortDirection::Descending||
            value.missingOrder<DataModel::MissingSortOrder::First||
            value.missingOrder>DataModel::MissingSortOrder::Last)
        {archive.failure=CodecFailure::Invalid;return false;}
    return true;
}
template<typename A> bool Io(A& archive,
    DataModel::DatasetJoinSpecification& value)
{
    IO_FIELD(value,mode);IO_FIELD(value,leftKeyColumnIds);
    IO_FIELD(value,rightKeyColumnIds);IO_FIELD(value,rightColumnIdSuffix);
    IO_FIELD(value,rightDisplayNameSuffix);IO_FIELD(value,matchMissingKeys);
    if constexpr(A::reading)
        if(value.mode<DataModel::DatasetJoinMode::Inner||
            value.mode>DataModel::DatasetJoinMode::Left||
            value.leftKeyColumnIds.size()!=value.rightKeyColumnIds.size()||
            value.rightColumnIdSuffix.empty()||value.matchMissingKeys)
        {archive.failure=CodecFailure::Invalid;return false;}
    return true;
}
template<typename A> bool Io(A& archive,
    DataModel::GroupAggregationSpecification& value)
{
    IO_FIELD(value,kind);IO_FIELD(value,valueColumnId);
    IO_FIELD(value,outputColumnId);IO_FIELD(value,outputDisplayName);
    IO_FIELD(value,missingPolicy);
    if constexpr(A::reading)
        if(value.kind<DataModel::GroupAggregationKind::CountRows||
            value.kind>DataModel::GroupAggregationKind::Median||
            value.outputColumnId.empty()||value.outputDisplayName.empty()||
            (value.kind!=DataModel::GroupAggregationKind::CountRows&&
                value.valueColumnId.empty()))
        {archive.failure=CodecFailure::Invalid;return false;}
    return true;
}
template<typename A> bool Io(A& archive,
    DataModel::DatasetGroupedAggregationSpecification& value)
{
    IO_FIELD(value,groupColumnIds);IO_FIELD(value,aggregations);
    IO_FIELD(value,includeMissingGroups);
    return true;
}
template<typename A> bool Io(A& archive,
    DataModel::DatasetTemporalParseSpecification& value)
{
    IO_FIELD(value,sourceColumnId);IO_FIELD(value,outputColumnId);
    IO_FIELD(value,outputDisplayName);IO_FIELD(value,format);
    IO_FIELD(value,missingPolicy);
    if constexpr(A::reading)
        if(value.format<DataModel::TemporalInputFormat::IsoDate||
            value.format>DataModel::TemporalInputFormat::IsoUtcDateTime)
        {archive.failure=CodecFailure::Invalid;return false;}
    return true;
}
template<typename A> bool Io(A& archive,
    DataModel::TransformationStep& value)
{
    if constexpr(!A::reading)
        if(value.kind>DataModel::TransformationStepKind::ParseTemporal &&
            archive.projectSchema<ProjectSerializer::kMindMapPagesSchemaVersion)
        {archive.failure=CodecFailure::Unsupported;return false;}
    IO_FIELD(value,stableId);IO_FIELD(value,kind);IO_FIELD(value,enabled);
    IO_FIELD(value,columnIds);IO_FIELD(value,missingMethod);
    IO_FIELD(value,constant);IO_FIELD(value,filters);
    IO_FIELD(value,filterCombination);IO_FIELD(value,sortKeys);
    IO_FIELD(value,duplicateKeep);IO_FIELD(value,targetType);
    IO_FIELD(value,outputColumnId);IO_FIELD(value,outputDisplayName);
    IO_FIELD(value,outputUnit);IO_FIELD(value,standardDeviation);
    IO_FIELD(value,outputMinimum);IO_FIELD(value,outputMaximum);
    IO_FIELD(value,logarithmBase);IO_FIELD(value,expression);
    IO_FIELD(value,scale);IO_FIELD(value,offset);IO_FIELD(value,binEdges);
    IO_FIELD(value,outlierRule);IO_FIELD(value,threshold);
    if(archive.projectSchema>=ProjectSerializer::kRelationalTemporalSchemaVersion)
    {IO_FIELD(value,join);IO_FIELD(value,grouping);IO_FIELD(value,temporal);}
    else if constexpr(A::reading)
    {value.join={};value.grouping={};value.temporal={};}
    if constexpr(A::reading)
        if(value.stableId.empty()||
            value.kind<DataModel::TransformationStepKind::MissingValues||
            value.kind>(archive.projectSchema>=ProjectSerializer::kMindMapPagesSchemaVersion?
                DataModel::TransformationStepKind::ReverseCumulativeSum:
                archive.projectSchema>=ProjectSerializer::kRelationalTemporalSchemaVersion?
                DataModel::TransformationStepKind::ParseTemporal:DataModel::TransformationStepKind::BinNumeric)||
            !std::isfinite(value.constant)||!std::isfinite(value.outputMinimum)||
            !std::isfinite(value.outputMaximum)||!std::isfinite(value.scale)||
            !std::isfinite(value.offset)||!std::isfinite(value.threshold)||
            std::any_of(value.binEdges.begin(),value.binEdges.end(),
                [](double edge){return !std::isfinite(edge);})||
            (value.kind==DataModel::TransformationStepKind::JoinDatasets&&
                value.join.leftKeyColumnIds.empty())||
            (value.kind==DataModel::TransformationStepKind::GroupAggregate&&
                (value.grouping.groupColumnIds.empty()||
                 value.grouping.aggregations.empty()))||
            (value.kind==DataModel::TransformationStepKind::ParseTemporal&&
                (value.temporal.sourceColumnId.empty()||
                 value.temporal.outputColumnId.empty()||
                 value.temporal.outputDisplayName.empty())))
        {archive.failure=CodecFailure::Invalid;return false;}
    return true;
}
template<typename A> bool Io(A& archive,
    DataModel::TransformationPipeline& value)
{
    IO_FIELD(value,stableId);IO_FIELD(value,sourceDatasetId);
    if(archive.projectSchema>=ProjectSerializer::kRelationalTemporalSchemaVersion)
    {
        IO_FIELD(value,secondarySourceDatasetId);
    }
    else if constexpr(A::reading)value.secondarySourceDatasetId.reset();
    IO_FIELD(value,outputDatasetId);IO_FIELD(value,outputDisplayName);
    IO_FIELD(value,steps);
    if constexpr(A::reading)
    {std::string diagnostic;if(!DataModel::ValidateTransformationPipeline(
        value,diagnostic)){archive.failure=CodecFailure::Invalid;return false;}}
    return true;
}
template<typename A> bool Io(A& archive, DatasetDependency& value)
{ IO_FIELD(value,kind);IO_FIELD(value,ownerId);if constexpr(A::reading)
  if(value.kind<DatasetDependencyKind::MainChart||
     value.kind>DatasetDependencyKind::StatisticalInference||value.ownerId.empty())
  {archive.failure=CodecFailure::Invalid;return false;}return true; }
template<typename A> bool Io(A& archive, DatasetRecord& value)
{
    IO_FIELD(value,id);IO_FIELD(value,displayName);IO_FIELD(value,revision);
    IO_FIELD(value,dataset);IO_FIELD(value,dependencies);
    if(archive.projectSchema>=ProjectSerializer::kAnalysisRecordSchemaVersion)
    {
        archive.context="analysis";
        if constexpr(A::reading){
            AnalysisPayload::Storage fields;
            if(!Io(archive,fields))return false;
            value.analysis=std::move(fields);
        }else{
            // Preserve the vector wire format. Bound scratch to a single field.
            const auto& fields=value.analysis.Fields();
            if(fields.size()>kMaximumCollectionEntries){archive.failure=CodecFailure::Limit;return false;}
            auto count=static_cast<std::uint32_t>(fields.size());
            if(!Io(archive,count))return false;
            for(auto field:fields)if(!Io(archive,field))return false;
        }
    }
    else if constexpr(A::reading)value.analysis=AnalysisPayload{};
    if constexpr(A::reading) if(value.revision==0||!value.dataset.IsValid())
    {archive.failure=CodecFailure::Invalid;return false;} return true;
}
template<typename A> bool Io(A& archive, ProbePin& value)
{
    IO_FIELD(value,id);IO_FIELD(value,x);IO_FIELD(value,y);
    IO_FIELD(value,locked);IO_FIELD(value,visible);
    return true;
}
template<typename A> bool Io(A& archive, ProbeRange& value)
{
    IO_FIELD(value,source.chart);IO_FIELD(value,source.dataset);
    IO_FIELD(value,source.x);IO_FIELD(value,source.y);IO_FIELD(value,source.semantics);
    IO_FIELD(value,left);IO_FIELD(value,right);IO_FIELD(value,bottom);IO_FIELD(value,top);
    return true;
}
template<typename A> bool Io(A& archive, ChartProbe& value)
{
    IO_FIELD(value,source.chart);IO_FIELD(value,source.dataset);
    IO_FIELD(value,source.x);IO_FIELD(value,source.y);IO_FIELD(value,source.semantics);
    IO_FIELD(value,revision);IO_FIELD(value,id);IO_FIELD(value,x);IO_FIELD(value,y);
    IO_FIELD(value,tick);IO_FIELD(value,locked);IO_FIELD(value,visible);IO_FIELD(value,anchor);
    return true;
}
template<typename A> bool Io(A& archive, DatasetConsumerBindings& value)
{
    if(archive.projectSchema>=ProjectSerializer::kProbeSchemaVersion){
        auto& probe=value.halfLife;
        IO_FIELD(probe,initial);IO_FIELD(probe,period);IO_FIELD(probe,unit);
        IO_FIELD(probe,nextId);
        for(auto& label:probe.labels)if(!Io(archive,label))return false;
        IO_FIELD(probe,points);
        if(!probe.valid()){archive.failure=CodecFailure::Invalid;return false;}
    }else if constexpr(A::reading)value.halfLife={};
    if(archive.projectSchema>=ProjectSerializer::kChartProbeSchemaVersion){
        IO_FIELD(value,probes.next);IO_FIELD(value,probes.items);
        if(archive.projectSchema>=ProjectSerializer::kViewportSchemaVersion){
            IO_FIELD(value,probes.ranges);
        }else if constexpr(A::reading)value.probes.ranges.clear();
        if(!value.probes.valid()){archive.failure=CodecFailure::Invalid;return false;}
    }else if constexpr(A::reading)value.probes={};
    if(archive.projectSchema>=ProjectSerializer::kScientificSchemaVersion){
        auto& view=value.scientific;
        auto& c=view.camera;
        IO_FIELD(c,yaw);IO_FIELD(c,pitch);IO_FIELD(c,x);IO_FIELD(c,y);IO_FIELD(c,zoom);
        IO_FIELD(c,ortho);IO_FIELD(c,axes);IO_FIELD(c,grid);
        IO_FIELD(view,equal);
        for(auto& a:view.axes){
            IO_FIELD(a,log);IO_FIELD(a,custom);IO_FIELD(a,lo);IO_FIELD(a,hi);IO_FIELD(a,label);
        }
        auto& s=view.study;
        if(archive.projectSchema>=32){
            IO_FIELD(s,type);IO_FIELD(s,name);IO_FIELD(s,source);IO_FIELD(s,revision);
            IO_FIELD(s,result);IO_FIELD(s,resultRevision);IO_FIELD(s,cluster);IO_FIELD(s,clusterRevision);
            IO_FIELD(s,second);IO_FIELD(s,secondRevision);IO_FIELD(s,series);IO_FIELD(s,row);
            IO_FIELD(s,visible);IO_FIELD(s,size);
            for(auto& id:s.columns)if(!Io(archive,id))return false;
            for(auto& f:s.formula)if(!Io(archive,f))return false;
            IO_FIELD(s,a);IO_FIELD(s,b);IO_FIELD(s,c);IO_FIELD(s,d);IO_FIELD(s,samples);
            if(archive.projectSchema>=34){
                auto& m=s.model;
                IO_FIELD(m,kind);IO_FIELD(m,space);IO_FIELD(m,residuals);
                for(auto& x:m.beta)if(!Io(archive,x))return false;
                for(auto& x:m.se)if(!Io(archive,x))return false;
                IO_FIELD(m,sse);IO_FIELD(m,condition);IO_FIELD(m,count);
            }else if constexpr(A::reading)s.model={};
        }else if constexpr(A::reading)s={};
        if(!view.valid()){archive.failure=CodecFailure::Invalid;return false;}
    }else if constexpr(A::reading)value.scientific={};
    if(archive.projectSchema>=33){
        auto& s=value.simulation;
        IO_FIELD(s,id);IO_FIELD(s,revision);IO_FIELD(s,oscillator);IO_FIELD(s,rk4);IO_FIELD(s,space);
        if(archive.projectSchema>=34){IO_FIELD(s,adaptive);}
        else if constexpr(A::reading)s.adaptive=false;
        IO_FIELD(s,start);IO_FIELD(s,end);IO_FIELD(s,step);IO_FIELD(s,x);IO_FIELD(s,v);
        IO_FIELD(s,rate);IO_FIELD(s,time);IO_FIELD(s,speed);
        auto& c=s.camera;
        IO_FIELD(c,yaw);IO_FIELD(c,pitch);IO_FIELD(c,x);IO_FIELD(c,y);IO_FIELD(c,zoom);
        IO_FIELD(c,ortho);IO_FIELD(c,axes);IO_FIELD(c,grid);
        if(!s.valid()){archive.failure=CodecFailure::Invalid;return false;}
    }else if constexpr(A::reading)value.simulation={};
    IO_FIELD(value,mainChart);IO_FIELD(value,mainAnalysis);
    IO_FIELD(value,statisticalInference);
    std::vector<std::string> dashboardKeys;
    std::vector<DatasetId> dashboardValues;
    std::vector<Workflow::ResourceId> workflowKeys;
    std::vector<DatasetId> workflowValues;
    if constexpr(!A::reading)
    {
        for(const auto& [key,id]:value.dashboardCards)
        {dashboardKeys.push_back(key);dashboardValues.push_back(id);}
        for(const auto& [key,id]:value.workflowResources)
        {workflowKeys.push_back(key);workflowValues.push_back(id);}
    }
    if(!Io(archive,dashboardKeys)||!Io(archive,dashboardValues)||
        !Io(archive,workflowKeys)||!Io(archive,workflowValues))return false;
    if constexpr(A::reading)
    {
        if(dashboardKeys.size()!=dashboardValues.size()||
            workflowKeys.size()!=workflowValues.size())
        {archive.failure=CodecFailure::Invalid;return false;}
        value.dashboardCards.clear();value.workflowResources.clear();
        for(std::size_t i=0;i<dashboardKeys.size();++i)
            if(!value.dashboardCards.emplace(dashboardKeys[i],dashboardValues[i]).second)
            {archive.failure=CodecFailure::Invalid;return false;}
        for(std::size_t i=0;i<workflowKeys.size();++i)
            if(!value.workflowResources.emplace(workflowKeys[i],workflowValues[i]).second)
            {archive.failure=CodecFailure::Invalid;return false;}
    }
    return true;
}

template<typename A> bool Io(A& archive, DataModel::MultiDatasetSourceSelection& value)
{IO_FIELD(value,datasetId);IO_FIELD(value,mapping);return true;}

template<typename A> bool Io(A& archive, DashboardAnimationClip& value)
{
    IO_FIELD(value,stableId);IO_FIELD(value,startSeconds);
    IO_FIELD(value,durationSeconds);IO_FIELD(value,type);IO_FIELD(value,easing);
    IO_FIELD(value,enabled);IO_FIELD(value,useCustomCurve);
    IO_FIELD(value,customCurve);return true;
}
template<typename A> bool Io(A& archive, DashboardAnimationTrack& value)
{IO_FIELD(value,cardId);return Io(archive,value.clips,1);}

template<typename A> bool Io(A& archive, DashboardCard& value)
{
    IO_FIELD(value, stableId); IO_FIELD(value, slot); IO_FIELD(value, visible);
    IO_FIELD(value, title); IO_FIELD(value, chart); IO_FIELD(value, mapping);
    if(archive.projectSchema>=ProjectSerializer::kDashboardWorkspaceSchemaVersion)
    {
        IO_FIELD(value,placement.row);IO_FIELD(value,placement.column);
        IO_FIELD(value,placement.rowSpan);IO_FIELD(value,placement.columnSpan);
        IO_FIELD(value,usesExplicitPlacement);
        IO_FIELD(value,multiDatasetMode);IO_FIELD(value,multiDatasetSources);
    }
    else if constexpr(A::reading)
    {value.placement={};value.usesExplicitPlacement=false;}
    if(archive.projectSchema>=ProjectSerializer::kDashboardPredicatesSchemaVersion){
        IO_FIELD(value,predicateSource.value);
        IO_FIELD(value,boardFilter);IO_FIELD(value,localFilter);
    }
    if(archive.projectSchema>=ProjectSerializer::kBoardContentSchemaVersion){
        IO_FIELD(value,content);IO_FIELD(value,annotation);IO_FIELD(value,valueRow);
        if(!ValidBoardContent(value))return false;
    }else if constexpr(A::reading){
        value.content=BoardContent::Chart;value.annotation.clear();value.valueRow.reset();
    }
    return true;
}
template<typename A> bool Io(A& archive, DashboardState& value)
{
    IO_FIELD(value, layout); IO_FIELD(value, width); IO_FIELD(value, height);
    IO_FIELD(value, backgroundColor); IO_FIELD(value, cards);
    if (archive.projectSchema >= ProjectSerializer::kAnimationRefinementSchemaVersion)
    { IO_FIELD(value, staggerFraction); IO_FIELD(value, staggerOrder); }
    else if constexpr (A::reading)
    { value.staggerFraction = 0.0; value.staggerOrder = 0; }
    if (archive.projectSchema >= ProjectSerializer::kDashboardResizableSchemaVersion)
    { IO_FIELD(value, columnSplitRatio); IO_FIELD(value, rowSplitRatio); }
    else if constexpr (A::reading)
    { value.columnSplitRatio.reset(); value.rowSplitRatio.reset(); }
    if(archive.projectSchema>=ProjectSerializer::kDashboardTimelineSchemaVersion)
    {IO_FIELD(value,timelineDurationSeconds);IO_FIELD(value,timelineLoop);
     IO_FIELD(value,animationTracks);}
    else if constexpr(A::reading)
    {value.timelineDurationSeconds=3.0;value.timelineLoop=false;
     value.animationTracks.clear();}
    return true;
}

template<typename A> bool Io(A& archive, PersistentEditorStateRecord& value)
{ IO_FIELD(value, version); IO_FIELD(value, kind); IO_FIELD(value, value); return true; }
template<typename A> bool Io(A& archive, PersistentDataResourceRecord& value)
{
    IO_FIELD(value, resourceId);
    if (archive.projectSchema == ProjectSerializer::kLegacySchemaVersion)
    {
        if constexpr (A::reading)
        {
            value.version = kPersistentValueRecordVersion;
            value.kind = PersistentDataResourceKind::DataSeries;
            value.dataset = {};
        }
        IO_FIELD(value, series); IO_FIELD(value, editor); return true;
    }
    IO_FIELD(value, version); IO_FIELD(value, kind);
    switch (value.kind)
    {
    case PersistentDataResourceKind::DataSeries:
        IO_FIELD(value, series); break;
    case PersistentDataResourceKind::TypedDataset:
        IO_FIELD(value, dataset);
        if (archive.projectSchema >=
            ProjectSerializer::kAnalysisOperationsSchemaVersion)
        {
            IO_FIELD(value, filter); IO_FIELD(value, grouping);
            IO_FIELD(value, operations);
        }
        else if constexpr (A::reading)
        {
            value.filter.reset(); value.grouping.reset();
            value.operations.clear();
        }
        break;
    default:
        archive.failure = CodecFailure::Invalid; return false;
    }
    IO_FIELD(value, editor); return true;
}
template<typename A> bool Io(A& archive, PersistentDataNodeRecord& value)
{ IO_FIELD(value, nodeId); IO_FIELD(value, resourceId); return true; }
template<typename A> bool Io(A& archive, PersistentVisualNodeRecord& value)
{
    IO_FIELD(value, nodeId); IO_FIELD(value, chart); IO_FIELD(value, style);
    IO_FIELD(value, animation); IO_FIELD(value, dataBinding); IO_FIELD(value, matrixBinding);
    IO_FIELD(value, datasetChartMapping); IO_FIELD(value, editor);
    IO_FIELD(value, mathematicalRelation); return true;
}
template<typename A> bool Io(A& archive, PersistentMatrixNodeRecord& value)
{
    IO_FIELD(value, nodeId); IO_FIELD(value, outputResourceId); IO_FIELD(value, history);
    IO_FIELD(value, upstreamA); IO_FIELD(value, upstreamB);
    IO_FIELD(value, upstreamASource); IO_FIELD(value, upstreamBSource); IO_FIELD(value, localB); return true;
}
template<typename A> bool Io(A& archive, Workflow::MatrixReshapeState& value)
{
    IO_FIELD(value, sourceResourceId); IO_FIELD(value, builtSourceRevision);
    std::uint64_t rows = value.rows, columns = value.columns;
    if (!Io(archive, rows) || !Io(archive, columns)) return false;
    if constexpr (A::reading) { value.rows = rows; value.columns = columns; }
    IO_FIELD(value, validation); return true;
}
template<typename A> bool Io(A& archive, PersistentMatrixSourceRecord& value)
{
    IO_FIELD(value, nodeId); IO_FIELD(value, outputResourceId); IO_FIELD(value, matrix);
    IO_FIELD(value, mode); IO_FIELD(value, importedOneDimensional); IO_FIELD(value, reshape); return true;
}
template<typename A> bool Io(A& archive, PersistentCompositeElementRecord& value)
{
    IO_FIELD(value, connectionId); IO_FIELD(value, sourceVisualNodeId);
    IO_FIELD(value, x); IO_FIELD(value, y); IO_FIELD(value, width); IO_FIELD(value, height);
    IO_FIELD(value, zOrder); IO_FIELD(value, visible); IO_FIELD(value, backgroundOpacity); return true;
}
template<typename A> bool Io(A& archive, PersistentCompositeRecord& value)
{
    IO_FIELD(value, version); IO_FIELD(value, nodeId); IO_FIELD(value, canvasWidth);
    IO_FIELD(value, canvasHeight); return Io(archive, value.elements, Workflow::kMaximumCompositeElements);
}
template<typename A> bool Io(A& archive, PersistentTransitionRecord& value)
{
    IO_FIELD(value, version); IO_FIELD(value, nodeId); IO_FIELD(value, mode);
    IO_FIELD(value, previewProgress); IO_FIELD(value, easing); IO_FIELD(value, pointStart);
    IO_FIELD(value, pointEnd); IO_FIELD(value, integralUpperStart); IO_FIELD(value, integralUpperEnd);
    IO_FIELD(value, previewDurationSeconds); IO_FIELD(value, strategySelection);
    IO_FIELD(value, appearance); IO_FIELD(value, motion); IO_FIELD(value, mathematicalAnimation); return true;
}
template<typename A> bool Io(A& archive, PersistentRelationSamplingRecord& value)
{ IO_FIELD(value, version); IO_FIELD(value, nodeId); IO_FIELD(value, specification); return true; }
template<typename A> bool Io(A& archive, PersistentDatasetTransformationRecord& value)
{
    IO_FIELD(value, version); IO_FIELD(value, nodeId); IO_FIELD(value, pipeline);
    IO_FIELD(value, revision);
    if(value.version==1)return value.research==Workflow::ResearchBinding{};
    if(value.version!=2||!value.revision||!value.pipeline.steps.empty())return false;
    IO_FIELD(value, research.method);
    IO_FIELD(value, research.time);
    IO_FIELD(value, research.response);
    return value.research.valid();
}
template<typename A> bool Io(A& archive, PersistentDatasetStatisticsRecord& value)
{
    IO_FIELD(value, version); IO_FIELD(value, nodeId); IO_FIELD(value, columnId);
    if (!Io(archive, value.percentiles, 64)) return false;
    IO_FIELD(value, missingPolicy); IO_FIELD(value, revision); return true;
}

template<typename A> bool Io(A& archive, Workflow::WorkflowPoint& value)
{ IO_FIELD(value, x); IO_FIELD(value, y); return true; }
template<typename A> bool Io(A& archive, Workflow::NodePresentation& value)
{
    IO_FIELD(value, nodeId); IO_FIELD(value, position); IO_FIELD(value, width);
    IO_FIELD(value, height); return true;
}
template<typename A> bool Io(A& archive, Workflow::WorkflowPresentationColor& value)
{ IO_FIELD(value, red); IO_FIELD(value, green); IO_FIELD(value, blue); return true; }
template<typename A> bool Io(A& archive, Workflow::WorkflowSectionStyle& value)
{
    IO_FIELD(value, backgroundColor); IO_FIELD(value, backgroundOpacity);
    IO_FIELD(value, borderColor); IO_FIELD(value, borderOpacity);
    IO_FIELD(value, borderWidth); IO_FIELD(value, titleColor); return true;
}
template<typename A> bool Io(A& archive, Workflow::WorkflowSectionId& value)
{ IO_FIELD(value, value); return true; }
template<typename A> bool Io(A& archive, Workflow::EdgeRoutePresentation::CurveSegment& value)
{ IO_FIELD(value, control1); IO_FIELD(value, control2); IO_FIELD(value, endAnchor); return true; }
template<typename A> bool Io(A& archive, Workflow::EdgeRoutePresentation::CurveManualRoute& value)
{ return Io(archive, value.segments, kMaximumCollectionEntries); }
template<typename A> bool Io(A& archive, Workflow::EdgeRoutePresentation::OrthogonalManualRoute& value)
{
    if (!Io(archive, value.interiorPoints, kMaximumCollectionEntries)) return false;
    IO_FIELD(value, firstSegmentHorizontal); IO_FIELD(value, lastSegmentHorizontal); return true;
}
template<typename A> bool Io(A& archive, Workflow::EdgeRoutePresentation& value)
{ IO_FIELD(value, mode); IO_FIELD(value, curve); IO_FIELD(value, orthogonal); return true; }
template<typename A> bool Io(A& archive, Workflow::WorkflowSectionPresentation& value)
{
    IO_FIELD(value, id); IO_FIELD(value, position); IO_FIELD(value, width);
    IO_FIELD(value, height); IO_FIELD(value, title); IO_FIELD(value, members);
    IO_FIELD(value, style); IO_FIELD(value, collapsed); return true;
}
template<typename A> bool Io(A& archive, Workflow::WorkflowConnection& value)
{
    IO_FIELD(value, id); IO_FIELD(value, sourceNodeId); IO_FIELD(value, sourcePortId);
    IO_FIELD(value, targetNodeId); IO_FIELD(value, targetPortId); return true;
}
template<typename A> bool Io(A& archive, Workflow::WorkflowDocumentNodeRecord& value)
{ IO_FIELD(value, kind); IO_FIELD(value, id); IO_FIELD(value, label); IO_FIELD(value, name); return true; }
template<typename A> bool Io(A& archive, Workflow::WorkflowDocumentConnectionRecord& value)
{ IO_FIELD(value, connection); IO_FIELD(value, style); IO_FIELD(value, route); return true; }
template<typename A> bool Io(A& archive, Workflow::WorkflowPresentationDocument& value)
{
    std::vector<std::byte> payload;
    if constexpr (!A::reading) payload = Workflow::SerializeWorkflowPresentation(value);
    if (!Io(archive, payload, Workflow::kMaximumWorkflowPresentationBytes)) return false;
    if constexpr (A::reading)
    {
        const auto decoded = Workflow::DeserializeWorkflowPresentation(payload, value);
        if (!decoded.IsSuccess()) { archive.failure = CodecFailure::Invalid; return false; }
    }
    return true;
}
template<typename A> bool Io(A& archive, PersistentWorkflowInstanceRecord& value)
{
    IO_FIELD(value, version);
    if (!Io(archive, value.dataResources) || !Io(archive, value.dataNodes) ||
        !Io(archive, value.visuals) || !Io(archive, value.matrices) ||
        !Io(archive, value.matrixSources) || !Io(archive, value.composites) ||
        !Io(archive, value.transitions) || !Io(archive, value.relationSampling))
        return false;
    if (archive.projectSchema >= ProjectSerializer::kWorkflowAnalysisSchemaVersion)
    {
        if (!Io(archive, value.datasetTransformations) ||
            !Io(archive, value.datasetStatistics)) return false;
    }
    else if constexpr (A::reading)
    {
        value.datasetTransformations.clear();
        value.datasetStatistics.clear();
    }
    return true;
}
template<typename A> bool Io(A& archive, PersistentWorkflowDocumentRecord& value)
{
    IO_FIELD(value, version); IO_FIELD(value, workflowId);
    if (!Io(archive, value.nodes) || !Io(archive, value.connections)) return false;
    IO_FIELD(value, instances); IO_FIELD(value, presentation); return true;
}
template<typename A> bool Io(A& archive, MindMap::Point& value)
{ IO_FIELD(value,x);IO_FIELD(value,y);return true; }
template<typename A> bool Io(A& archive, MindMap::Viewport& value)
{
    auto pan=value.Pan();auto zoom=value.Zoom();IO_FIELD(pan,x);IO_FIELD(pan,y);
    archive.context="zoom";if(!Io(archive,zoom))return false;
    if constexpr(A::reading)value.SetView(pan,zoom);return true;
}
template<typename A> bool Io(A& archive, MindMap::Geometry& value)
{ IO_FIELD(value,width);IO_FIELD(value,height);return true; }
template<typename A> bool Io(A& archive, MindMap::NodeStyle& value)
{
    IO_FIELD(value,fillColor);IO_FIELD(value,borderColor);IO_FIELD(value,textColor);
    IO_FIELD(value,borderWidth);IO_FIELD(value,cornerRadius);IO_FIELD(value,fontSize);
    IO_FIELD(value,alignment);
    if(archive.projectSchema>=35){
        // Preserve v35 solid/gradient (0/1), with independent transparent stops.
        std::uint8_t flags=static_cast<std::uint8_t>(value.gradient | (value.transparentStart<<1) | (value.transparentEnd<<2));
        if(!Io(archive,flags)||flags>7)return false;
        if constexpr(A::reading){
            value.gradient=(flags&1)!=0;
            value.transparentStart=(flags&2)!=0;
            value.transparentEnd=(flags&4)!=0;
        }
        IO_FIELD(value,gradientEnd);IO_FIELD(value,gradientDegrees);
        if(value.gradientEnd>0xffffffu||value.gradientDegrees>=360)return false;
    }
    return true;
}
template<typename A> bool Io(A& archive, MindMap::StaticTable& value)
{ IO_FIELD(value,headerRow);IO_FIELD(value,cells);return true; }
template<typename A> bool Io(A& archive, MindMap::EmbeddedImage& value)
{
    IO_FIELD(value,id);IO_FIELD(value,name);IO_FIELD(value,mediaType);
    IO_FIELD(value,width);IO_FIELD(value,height);IO_FIELD(value,encodedBytes);return true;
}
template<typename A> bool Io(A& archive, MindMap::ConnectorStyle& value)
{
    IO_FIELD(value,routing);IO_FIELD(value,sourceAnchor);IO_FIELD(value,targetAnchor);
    IO_FIELD(value,color);IO_FIELD(value,width);IO_FIELD(value,dash);
    IO_FIELD(value,arrowhead);return true;
}
template<typename A> bool Io(A& archive, MindMap::ConnectorStyleOverrides& value)
{
    IO_FIELD(value,routing);IO_FIELD(value,sourceAnchor);IO_FIELD(value,targetAnchor);
    IO_FIELD(value,color);IO_FIELD(value,width);IO_FIELD(value,dash);
    IO_FIELD(value,arrowhead);return true;
}
template<typename A> bool Io(A& archive, MindMap::Node& value)
{
    IO_FIELD(value,id);IO_FIELD(value,title);IO_FIELD(value,position);
    IO_FIELD(value,parent);IO_FIELD(value,collapsed);
    if(archive.projectSchema>=ProjectSerializer::kMindMapAdvancedSchemaVersion)
    {
        IO_FIELD(value,geometry);IO_FIELD(value,shape);IO_FIELD(value,contentType);
        IO_FIELD(value,style);IO_FIELD(value,table);IO_FIELD(value,image);
        IO_FIELD(value,preserveImageAspect);IO_FIELD(value,members);
        if(archive.projectSchema>=ProjectSerializer::kMindMapPagesSchemaVersion)
        {IO_FIELD(value,sizeMode);IO_FIELD(value,lockAspectRatio);}
        else if constexpr(A::reading)
        {value.sizeMode=MindMap::NodeSizeMode::Manual;value.lockAspectRatio=value.preserveImageAspect;}
    }
    return true;
}
template<typename A> bool Io(A& archive, MindMap::ReferenceLink& value)
{
    IO_FIELD(value,id);IO_FIELD(value,source);IO_FIELD(value,target);
    if(archive.projectSchema>=ProjectSerializer::kMindMapAdvancedSchemaVersion)
        IO_FIELD(value,style);
    return true;
}
template<typename A> bool Io(A& archive, MindMap::StoredPage& value)
{
    IO_FIELD(value,id);IO_FIELD(value,name);IO_FIELD(value,mapId);IO_FIELD(value,nodes);
    IO_FIELD(value,referenceLinks);IO_FIELD(value,images);IO_FIELD(value,nextNodeOrdinal);
    IO_FIELD(value,nextLinkOrdinal);IO_FIELD(value,nextImageOrdinal);IO_FIELD(value,viewport);
    IO_FIELD(value,layoutMode);IO_FIELD(value,parentConnector);IO_FIELD(value,showGrid);
    IO_FIELD(value,parentConnectorOverrides);return true;
}
template<typename A> bool Io(A& archive, MindMap::Document& value)
{
    IO_FIELD(value,version);IO_FIELD(value,id);IO_FIELD(value,nodes);
    IO_FIELD(value,referenceLinks);IO_FIELD(value,nextNodeOrdinal);
    IO_FIELD(value,nextLinkOrdinal);IO_FIELD(value,viewport);
    if(archive.projectSchema>=ProjectSerializer::kMindMapAdvancedSchemaVersion)
    {
        IO_FIELD(value,images);IO_FIELD(value,nextImageOrdinal);
        IO_FIELD(value,layoutMode);IO_FIELD(value,parentConnector);
        if(archive.projectSchema>=ProjectSerializer::kMindMapConnectorOverridesSchemaVersion)
        {
            IO_FIELD(value,parentConnectorOverrides);
            IO_FIELD(value,showGrid);
        }
        else if constexpr(A::reading){value.parentConnectorOverrides.clear();value.showGrid=false;}
        if(archive.projectSchema>=ProjectSerializer::kMindMapPagesSchemaVersion)
        {
            IO_FIELD(value,activePageId);IO_FIELD(value,activePageName);
            IO_FIELD(value,inactivePages);IO_FIELD(value,pageOrder);IO_FIELD(value,nextPageOrdinal);
        }
        else if constexpr(A::reading)
        {
            value.version=MindMap::Document::kVersion;
            value.activePageId=MindMap::PageId{"mindmap.page.1"};
            value.activePageName=L"Mind Map 1";value.inactivePages.clear();
            value.pageOrder={value.activePageId};value.nextPageOrdinal=2;
        }
    }
    else if constexpr(A::reading)
    {
        value.version=MindMap::Document::kVersion;
        value.images.clear();value.nextImageOrdinal=1;
        value.layoutMode=MindMap::LayoutMode::Rightward;
        value.parentConnector={};
        value.activePageId=MindMap::PageId{"mindmap.page.1"};
        value.activePageName=L"Mind Map 1";value.inactivePages.clear();
        value.pageOrder={value.activePageId};value.nextPageOrdinal=2;
    }
    return true;
}
template<typename A> bool Io(A& archive, BasicSProjectRecord& value)
{
    IO_FIELD(value, schemaVersion);
    IO_FIELD(value, singleChart);
    if (archive.projectSchema >=
        ProjectSerializer::kStandaloneDatasetSchemaVersion)
    {
        IO_FIELD(value, singleChartDataset);
    }
    else if constexpr (A::reading) value.singleChartDataset.reset();
    IO_FIELD(value, workflow);
    if (archive.projectSchema >= ProjectSerializer::kDashboardSchemaVersion)
    {
        IO_FIELD(value, dashboard);
    }
    else if constexpr (A::reading) value.dashboard.reset();
    if (archive.projectSchema >= ProjectSerializer::kDatasetRegistrySchemaVersion)
    {
        IO_FIELD(value,datasets);IO_FIELD(value,activeDatasetId);
        IO_FIELD(value,datasetBindings);
    }
    else if constexpr(A::reading)
    {
        value.datasets.clear();value.activeDatasetId.reset();
        value.datasetBindings={};
    }
    if(archive.projectSchema>=ProjectSerializer::kTransformationPipelineSchemaVersion)
    {
        IO_FIELD(value,transformationPipelines);
    }
    else if constexpr(A::reading)value.transformationPipelines.clear();
    if(archive.projectSchema>=ProjectSerializer::kMindMapSchemaVersion)
    {
        IO_FIELD(value,mindMap);
    }
    else if constexpr(A::reading)value.mindMap.reset();
    return true;
}

#undef IO_FIELD

ProjectSerializerResult CodecError(CodecFailure failure,
    std::string diagnostic)
{
    switch (failure)
    {
    case CodecFailure::Truncated:
        return {ProjectSerializerStatus::Malformed, std::move(diagnostic)};
    case CodecFailure::Limit:
        return {ProjectSerializerStatus::LimitExceeded, std::move(diagnostic)};
    case CodecFailure::Invalid:
        return {ProjectSerializerStatus::InvalidValue, std::move(diagnostic)};
    case CodecFailure::Unsupported:
        return {ProjectSerializerStatus::UnsupportedSchema, std::move(diagnostic)};
    case CodecFailure::None:
        break;
    }
    return {ProjectSerializerStatus::Malformed, std::move(diagnostic)};
}

ProjectSerializerResult PersistentError(const PersistentRecordResult& result)
{
    if (result.status == PersistentRecordStatus::UnsupportedEditorState)
        return {ProjectSerializerStatus::UnsupportedPersistentState,
            result.diagnostic};
    if (result.status == PersistentRecordStatus::UnsupportedVersion)
        return {ProjectSerializerStatus::UnsupportedSchema, result.diagnostic};
    return {ProjectSerializerStatus::InvalidSnapshot, result.diagnostic};
}

std::filesystem::path SiblingTemporaryPath(
    const std::filesystem::path& destination, std::string_view suffix)
{
    static std::atomic<std::uint64_t> sequence{0};
    auto result = destination;
    result += std::filesystem::path{
        std::string{suffix} + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()) +
            "-" + std::to_string(++sequence)};
    return result;
}
}

ProjectSerializerResult ProjectSerializer::Encode(
    const BasicSDocumentSnapshot& snapshot, std::vector<std::byte>& bytes)
{
    return EncodeCompatible(snapshot, kSchemaVersion, bytes);
}

ProjectSerializerResult ProjectSerializer::EncodeCompatible(
    const BasicSDocumentSnapshot& snapshot, std::uint32_t schemaVersion,
    std::vector<std::byte>& bytes)
{
    if (schemaVersion != kLegacySchemaVersion &&
        schemaVersion != kDatasetSchemaVersion &&
        schemaVersion != kExtendedMappingSchemaVersion &&
        schemaVersion != kSemanticPresentationSchemaVersion &&
        schemaVersion != kParallelPresentationSchemaVersion &&
        schemaVersion != kStandaloneDatasetSchemaVersion &&
        schemaVersion != kDataViewSchemaVersion &&
        schemaVersion != kAnalysisOperationsSchemaVersion &&
        schemaVersion != kAnalysisChartSourceSchemaVersion &&
        schemaVersion != kChartStyleSchemaVersion &&
        schemaVersion != kDashboardSchemaVersion &&
        schemaVersion != kAnimationRefinementSchemaVersion &&
        schemaVersion != kAdvancedPresentationSchemaVersion &&
        schemaVersion != kDatasetRegistrySchemaVersion &&
        schemaVersion != kDashboardWorkspaceSchemaVersion &&
        schemaVersion != kDashboardResizableSchemaVersion &&
        schemaVersion != kDashboardTimelineSchemaVersion &&
        schemaVersion != kTransformationPipelineSchemaVersion &&
        schemaVersion != kWorkflowAnalysisSchemaVersion &&
        schemaVersion != kRelationalTemporalSchemaVersion &&
        schemaVersion != kMindMapSchemaVersion &&
        schemaVersion != kMindMapAdvancedSchemaVersion &&
        schemaVersion != kMindMapConnectorOverridesSchemaVersion &&
        schemaVersion != kMindMapPagesSchemaVersion &&
        schemaVersion != kAnalysisRecordSchemaVersion &&
        schemaVersion != kDashboardPredicatesSchemaVersion &&
        schemaVersion != kProbeSchemaVersion &&
        schemaVersion != kChartProbeSchemaVersion &&
        schemaVersion != kBoardContentSchemaVersion &&
        schemaVersion != kViewportSchemaVersion &&
        schemaVersion != kScientificSchemaVersion &&
        schemaVersion != 32 && schemaVersion != 33 && schemaVersion != 34 &&
        schemaVersion != kSchemaVersion)
        return {ProjectSerializerStatus::UnsupportedSchema,
            "unsupported compatibility project schema version"};
    if(schemaVersion<35&&snapshot.mindMap){
        auto requiresGradient=[](const auto& page){
            const MindMap::NodeStyle defaults;
            for(auto& [id,node]:page.nodes)
                if(node.style.transparentStart||node.style.transparentEnd||node.style.gradient||node.style.gradientEnd!=defaults.gradientEnd||
                   node.style.gradientDegrees!=defaults.gradientDegrees)return true;
            return false;
        };
        if(requiresGradient(*snapshot.mindMap)||std::any_of(snapshot.mindMap->inactivePages.begin(),
           snapshot.mindMap->inactivePages.end(),requiresGradient))
            return {ProjectSerializerStatus::UnsupportedPersistentState,"Mind map gradient settings require schema 35"};
    }
    if(schemaVersion<34&&(snapshot.datasetBindings.scientific.study.model.kind||snapshot.datasetBindings.simulation.adaptive))
        return {ProjectSerializerStatus::UnsupportedPersistentState,"Spatial regression and RK45 require schema 34"};
    if(schemaVersion<33&&snapshot.datasetBindings.simulation!=Scientific3D::Simulation{})
        return {ProjectSerializerStatus::UnsupportedPersistentState,"Simulation requires schema 33"};
    if(schemaVersion<32&&snapshot.datasetBindings.scientific.study!=Scientific3D::Study{})
        return {ProjectSerializerStatus::UnsupportedPersistentState,"Research scene requires schema 32"};
    if(schemaVersion<kScientificSchemaVersion&&snapshot.datasetBindings.scientific!=Scientific3D::Settings{})
        return {ProjectSerializerStatus::UnsupportedPersistentState,"Scientific view requires schema 31"};
    if(schemaVersion<kViewportSchemaVersion&&!snapshot.datasetBindings.probes.ranges.empty())
        return {ProjectSerializerStatus::UnsupportedPersistentState,"Viewport requires schema 30"};
    if(schemaVersion<kBoardContentSchemaVersion&&snapshot.dashboard)
        for(const auto& c:snapshot.dashboard->cards)
            if(c.content!=BoardContent::Chart||c.valueRow||!c.annotation.empty())
                return {ProjectSerializerStatus::UnsupportedPersistentState,"Mixed board requires schema 29"};
    if(schemaVersion<kChartProbeSchemaVersion && snapshot.datasetBindings.probes!=ProbeCollection{})
        return {ProjectSerializerStatus::UnsupportedPersistentState,"Chart probes require schema 28"};
    if(schemaVersion<kProbeSchemaVersion && snapshot.datasetBindings.halfLife!=HalfLifeBinding{})
        return {ProjectSerializerStatus::UnsupportedPersistentState,"ICIA model requires schema 27"};
    if(schemaVersion<kDashboardPredicatesSchemaVersion)
        for(const auto& [_,record]:snapshot.datasets.Records())
            for(const auto& entry:record.dataset.lineage)
                if(entry.transformationId.starts_with("basic.formula."))
                    return {ProjectSerializerStatus::UnsupportedPersistentState,"Formula lineage requires schema 26"};
    if(schemaVersion<kDashboardPredicatesSchemaVersion && snapshot.dashboard&&
       snapshot.dashboard->layout==DashboardLayout::Research)
        return {ProjectSerializerStatus::UnsupportedPersistentState,"Research board requires schema 26"};
    if(schemaVersion<kDashboardPredicatesSchemaVersion && snapshot.dashboard)
        for(const auto& card:snapshot.dashboard->cards)
            if(card.boardFilter || card.localFilter)
                return {ProjectSerializerStatus::UnsupportedPersistentState,"Dashboard predicates require schema 26"};
    if(schemaVersion<kAnalysisRecordSchemaVersion)
        for(const auto& item:snapshot.datasets.Records())
            if(!item.second.analysis.empty())
                return {ProjectSerializerStatus::UnsupportedPersistentState,"Analysis records require schema 25"};
    if(schemaVersion<kMindMapSchemaVersion&&snapshot.mindMap)
        return {ProjectSerializerStatus::UnsupportedPersistentState,
            "project schema predates Mind Map documents"};
    if(schemaVersion<kMindMapAdvancedSchemaVersion&&snapshot.mindMap)
    {
        const MindMap::Document defaults;
        const auto& map=*snapshot.mindMap;
        if(!map.images.empty()||map.nextImageOrdinal!=1||
            map.layoutMode!=MindMap::LayoutMode::Rightward||
            map.parentConnector!=defaults.parentConnector)
            return {ProjectSerializerStatus::UnsupportedPersistentState,
                "project schema predates advanced Mind Map state"};
        for(const auto& [_,node]:map.nodes)
            if(node.geometry!=MindMap::Geometry{}||
                node.shape!=MindMap::NodeShape::RoundedRectangle||
                node.contentType!=MindMap::ContentType::Text||
                node.style!=MindMap::NodeStyle{}||node.table!=MindMap::StaticTable{}||
                node.image||!node.preserveImageAspect||!node.members.empty())
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates advanced Mind Map nodes"};
        for(const auto& [_,link]:map.referenceLinks)
            if(link.style!=MindMap::ConnectorStyle{})
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates advanced Mind Map connectors"};
    }
    if(schemaVersion<kMindMapConnectorOverridesSchemaVersion&&snapshot.mindMap&&
        (!snapshot.mindMap->parentConnectorOverrides.empty()||snapshot.mindMap->showGrid))
        return {ProjectSerializerStatus::UnsupportedPersistentState,
            "project schema predates Mind Map connector overrides"};
    if(schemaVersion<kMindMapPagesSchemaVersion&&snapshot.mindMap&&
        (snapshot.mindMap->pageOrder.size()!=1||!snapshot.mindMap->inactivePages.empty()||
         snapshot.mindMap->nodes.end()!=std::find_if(snapshot.mindMap->nodes.begin(),
            snapshot.mindMap->nodes.end(),[](const auto& item)
            {return item.second.sizeMode!=MindMap::NodeSizeMode::Manual||item.second.lockAspectRatio;})))
        return {ProjectSerializerStatus::UnsupportedPersistentState,
            "project schema predates Mind Map pages and content sizing"};
    if (schemaVersion == kLegacySchemaVersion)
        for (const auto& [id, resource] : snapshot.workflow.instances.DataResources())
        {
            (void)id;
            if (resource.dataset)
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "schema v1 cannot represent TypedDataset resources"};
        }
    if (schemaVersion < kExtendedMappingSchemaVersion)
        for (const auto& [id, visual] : snapshot.workflow.instances.VisualInstances())
        {
            (void)id;
            const auto& mapping = visual.datasetChartMapping;
            if (!mapping.additionalValueColumnIds.empty() ||
                !mapping.categoryColumnId.empty() ||
                !mapping.seriesColumnId.empty() || !mapping.timeColumnId.empty() ||
                !mapping.labelColumnId.empty() || !mapping.facetColumnId.empty())
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates extended Dataset chart mappings"};
        }
    if (schemaVersion < kSemanticPresentationSchemaVersion)
        for (const auto& [id, visual] : snapshot.workflow.instances.VisualInstances())
        {
            (void)id;
            const auto& mapping = visual.datasetChartMapping;
            if (mapping.legendMode !=
                    DataModel::DatasetSemanticPresentationMode::Auto ||
                !mapping.seriesLabelOverrides.empty())
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates Dataset semantic presentation settings"};
        }
    if (schemaVersion < kParallelPresentationSchemaVersion)
        for (const auto& [id, visual] : snapshot.workflow.instances.VisualInstances())
        {
            (void)id;
            const auto& mapping = visual.datasetChartMapping;
            if (mapping.parallelPresentationMode !=
                    DataModel::DatasetParallelPresentationMode::Combined ||
                !mapping.activeSeriesIdentity.empty() ||
                mapping.barLayoutMode != DataModel::DatasetBarLayoutMode::Grouped ||
                mapping.histogramMode != DataModel::DatasetHistogramMode::None ||
                mapping.histogramBinCount != 10 || !mapping.histogramEdges.empty())
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates Dataset parallel presentation settings"};
        }
    if (schemaVersion < kStandaloneDatasetSchemaVersion &&
        snapshot.singleChartDataset)
        return {ProjectSerializerStatus::UnsupportedPersistentState,
            "project schema predates Standalone Dataset Chart state"};
    if (schemaVersion < kDatasetRegistrySchemaVersion &&
        snapshot.datasets.Size()!=0)
        return {ProjectSerializerStatus::UnsupportedPersistentState,
            "project schema predates the canonical Dataset Registry"};
    if(schemaVersion<kDashboardWorkspaceSchemaVersion&&snapshot.dashboard&&
        (snapshot.dashboard->layout==DashboardLayout::ThreeAboveTwoBelow||
         snapshot.dashboard->layout==DashboardLayout::TwoAboveThreeBelow||
         snapshot.dashboard->layout==DashboardLayout::MainWithSideCharts||
         std::any_of(snapshot.dashboard->cards.begin(),snapshot.dashboard->cards.end(),
            [](const DashboardCard& card){return card.usesExplicitPlacement||
                !card.multiDatasetSources.empty();})))
        return {ProjectSerializerStatus::UnsupportedPersistentState,
            "project schema predates Dashboard workspace layouts"};
    if(schemaVersion<kDashboardResizableSchemaVersion&&snapshot.dashboard&&
        (snapshot.dashboard->columnSplitRatio||snapshot.dashboard->rowSplitRatio))
        return {ProjectSerializerStatus::UnsupportedPersistentState,
            "project schema predates resizable Dashboard split ratios"};
    if(schemaVersion<kDashboardTimelineSchemaVersion&&snapshot.dashboard&&
        (snapshot.dashboard->timelineDurationSeconds!=3.0||
         snapshot.dashboard->timelineLoop||
         !snapshot.dashboard->animationTracks.empty()))
        return {ProjectSerializerStatus::UnsupportedPersistentState,
            "project schema predates Dashboard timeline state"};
    if (schemaVersion < kSchemaVersion)
        for (const auto& [id,state] : snapshot.workflow.instances.DatasetTransformationInstances())
            if (state && state->research.method != Workflow::ResearchOperation::None)
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "Legacy schema cannot store workflow research bindings."};
    if (schemaVersion < kWorkflowAnalysisSchemaVersion &&
        (!snapshot.workflow.instances.DatasetTransformationInstances().empty() ||
         !snapshot.workflow.instances.DatasetStatisticsInstances().empty()))
        return {ProjectSerializerStatus::UnsupportedPersistentState,
            "project schema predates Workflow Dataset analysis nodes"};
    if (schemaVersion < kRelationalTemporalSchemaVersion)
    {
        const auto usesLocalDateTime = [](const DataModel::TypedDataset& dataset)
        {
            return std::any_of(dataset.columns.begin(), dataset.columns.end(),
                [](const auto& column)
                {
                    return column.valueType == DataModel::DatasetValueType::Temporal &&
                        column.temporalKind ==
                            DataModel::DatasetTemporalKind::LocalDateTimeNanoseconds;
                });
        };
        for (const auto& [id, record] : snapshot.datasets.Records())
        {
            (void)id;
            if (usesLocalDateTime(record.dataset))
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates local datetime Dataset values"};
        }
        for (const auto& [id, resource] :
            snapshot.workflow.instances.DataResources())
        {
            (void)id;
            if (resource.dataset && usesLocalDateTime(*resource.dataset))
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates Workflow local datetime Dataset values"};
        }
        const auto usesRelationalTemporalPipeline = [](const auto& pipeline)
        {
            return pipeline.secondarySourceDatasetId.has_value() ||
                std::any_of(pipeline.steps.begin(), pipeline.steps.end(),
                    [](const auto& step)
                    {
                        return step.kind >
                            DataModel::TransformationStepKind::BinNumeric;
                    });
        };
        for (const auto& [id, pipeline] : snapshot.datasets.Pipelines())
        {
            (void)id;
            if (usesRelationalTemporalPipeline(pipeline))
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates relational and temporal transformations"};
        }
        for (const auto& [id, state] :
            snapshot.workflow.instances.DatasetTransformationInstances())
        {
            (void)id;
            if (state && usesRelationalTemporalPipeline(state->pipeline))
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates Workflow relational and temporal transformations"};
        }
    }
    if(schemaVersion<kTransformationPipelineSchemaVersion&&
        !snapshot.datasets.Pipelines().empty())
        return {ProjectSerializerStatus::UnsupportedPersistentState,
            "project schema predates Dataset transformation pipelines"};
    if (schemaVersion < kChartStyleSchemaVersion)
    {
        const auto usesNewStyle = [](const EditorState& state)
        {
            return state.chartType >= static_cast<int>(ChartType::Area) ||
                state.xAxisStyleOverride != 0 || state.yAxisStyleOverride != 0 ||
                state.tickStyleOverride != 0 || state.areaFillOpacity != 45.0 ||
                state.areaStrokeOpacity != 100.0 || state.areaStrokeWidth != 2.0;
        };
        if (usesNewStyle(snapshot.singleChart))
            return {ProjectSerializerStatus::UnsupportedPersistentState,
                "project schema predates chart style and Area presentation"};
        for (const auto& [id, data] : snapshot.workflow.instances.DataResources())
        {
            (void)id;
            const auto* editor = std::any_cast<EditorState>(&data.editorSnapshot);
            if (editor && usesNewStyle(*editor))
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates Workflow editor chart style"};
        }
        for (const auto& [id, visual] : snapshot.workflow.instances.VisualInstances())
        {
            (void)id;
            if (static_cast<int>(visual.chart.chartType) >=
                    static_cast<int>(ChartType::Area) ||
                (std::any_cast<EditorState>(&visual.editorSnapshot) != nullptr &&
                 usesNewStyle(*std::any_cast<EditorState>(
                     &visual.editorSnapshot))))
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates chart style and Area presentation"};
        }
    }
    if (schemaVersion < kAnimationRefinementSchemaVersion)
    {
        const auto usesAnimationRefinement = [](const EditorState& state)
        {
            return state.animationMaskAngle != 0.0 ||
                state.animationStaggerFraction != 0.0 ||
                state.animationStaggerOrder != 0;
        };
        if (usesAnimationRefinement(snapshot.singleChart))
            return {ProjectSerializerStatus::UnsupportedPersistentState,
                "project schema predates animation refinement settings"};
        for (const auto& [id, data] : snapshot.workflow.instances.DataResources())
        {
            (void)id;
            if (const auto* state = std::any_cast<EditorState>(&data.editorSnapshot);
                state && usesAnimationRefinement(*state))
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates Workflow animation refinement settings"};
        }
        for (const auto& [id, visual] : snapshot.workflow.instances.VisualInstances())
        {
            (void)id;
            if (const auto* state = std::any_cast<EditorState>(&visual.editorSnapshot);
                state && usesAnimationRefinement(*state))
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates Workflow animation refinement settings"};
        }
        if (snapshot.dashboard &&
            (snapshot.dashboard->staggerFraction != 0.0 ||
             snapshot.dashboard->staggerOrder != 0 ||
             std::any_of(snapshot.dashboard->cards.begin(),
                snapshot.dashboard->cards.end(), [&](const DashboardCard& card)
                { return usesAnimationRefinement(card.chart); })))
            return {ProjectSerializerStatus::UnsupportedPersistentState,
                "project schema predates Dashboard animation settings"};
    }
    if(schemaVersion<kAdvancedPresentationSchemaVersion)
    {
        const auto usesAdvancedPresentation=[](const EditorState& state)
        {return !state.chartTitle.empty()||!state.chartSubtitle.empty()||
            state.chartTitleSize!=20.0||state.chartSubtitleSize!=13.0||
            state.legendTextSize!=12.0||state.legendSwatchSize!=12.0||
            state.chartPadding!=12.0||state.chartTitleColor!=0x00FFFFFFu||
            state.chartSubtitleColor!=0x00C8C8C8u||
            state.legendPosition!=ChartLegendPosition::Automatic||
            state.boxWhiskerMultiplier!=1.5||
            !state.seriesStyles.empty();};
        if(usesAdvancedPresentation(snapshot.singleChart))
            return {ProjectSerializerStatus::UnsupportedPersistentState,
                "project schema predates advanced chart presentation"};
        for(const auto& [id,data]:snapshot.workflow.instances.DataResources())
        { (void)id;if(const auto* state=std::any_cast<EditorState>(&data.editorSnapshot);
            state&&usesAdvancedPresentation(*state))
            return {ProjectSerializerStatus::UnsupportedPersistentState,
                "project schema predates Workflow advanced chart presentation"}; }
        for(const auto& [id,visual]:snapshot.workflow.instances.VisualInstances())
        { (void)id;if(const auto* state=std::any_cast<EditorState>(&visual.editorSnapshot);
            state&&usesAdvancedPresentation(*state))
            return {ProjectSerializerStatus::UnsupportedPersistentState,
                "project schema predates Workflow advanced chart presentation"}; }
        if(snapshot.dashboard&&std::any_of(snapshot.dashboard->cards.begin(),
            snapshot.dashboard->cards.end(),[&](const DashboardCard& card)
            {return usesAdvancedPresentation(card.chart);} ))
            return {ProjectSerializerStatus::UnsupportedPersistentState,
                "project schema predates Dashboard advanced chart presentation"};
    }
    if (schemaVersion < kDashboardSchemaVersion)
    {
        if (snapshot.dashboard)
            return {ProjectSerializerStatus::UnsupportedPersistentState,
                "project schema predates Dashboard state"};
        const auto usesExploratoryChart = [](const EditorState& state)
        { return state.chartType >= static_cast<int>(ChartType::Violin); };
        if (usesExploratoryChart(snapshot.singleChart))
            return {ProjectSerializerStatus::UnsupportedPersistentState,
                "project schema predates exploratory chart types"};
        for (const auto& [id, visual] : snapshot.workflow.instances.VisualInstances())
        {
            (void)id;
            if (const auto* state = std::any_cast<EditorState>(&visual.editorSnapshot);
                state && usesExploratoryChart(*state))
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates exploratory Workflow charts"};
        }
    }
    if (schemaVersion < kDataViewSchemaVersion)
    {
        const auto usesDataViews = [](const DataModel::DatasetChartMapping& mapping)
        {
            return mapping.tabType != DataModel::DatasetTabType::Series ||
                !mapping.dataViewDimensionColumnId.empty() ||
                !mapping.activeDataViewIdentity.empty() ||
                mapping.dataViewOrdering != DataModel::DatasetViewOrdering::SourceOrder ||
                mapping.dataViewMissingKeyPolicy != DataModel::DatasetMissingKeyPolicy::Exclude ||
                mapping.dataViewTransitionEffect != DataModel::DatasetViewTransitionEffect::Crossfade ||
                mapping.dataViewTransitionDurationMilliseconds != 300 ||
                mapping.dataViewTransitionEasing != 3;
        };
        if (snapshot.singleChartDataset &&
            usesDataViews(snapshot.singleChartDataset->mapping))
            return {ProjectSerializerStatus::UnsupportedPersistentState,
                "project schema predates Dataset Data View tabs"};
        for (const auto& [id, visual] : snapshot.workflow.instances.VisualInstances())
        {
            (void)id;
            if (usesDataViews(visual.datasetChartMapping))
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates Dataset Data View tabs"};
        }
    }
    if (schemaVersion < kAnalysisOperationsSchemaVersion &&
        snapshot.singleChartDataset &&
        (snapshot.singleChartDataset->filter ||
         snapshot.singleChartDataset->grouping ||
         !snapshot.singleChartDataset->operations.empty()))
        return {ProjectSerializerStatus::UnsupportedPersistentState,
            "project schema predates Dataset operation provenance"};
    if (schemaVersion < kAnalysisChartSourceSchemaVersion)
    {
        if (snapshot.singleChartDataset &&
            snapshot.singleChartDataset->mapping.source !=
                DataModel::DatasetChartSource::Original)
            return {ProjectSerializerStatus::UnsupportedPersistentState,
                "project schema predates analysis chart-source selection"};
        for (const auto& [id, visual] :
            snapshot.workflow.instances.VisualInstances())
        {
            (void)id;
            if (visual.datasetChartMapping.source !=
                    DataModel::DatasetChartSource::Original)
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates Workflow analysis chart-source selection"};
        }
    }
    if (schemaVersion < kAnalysisOperationsSchemaVersion)
        for (const auto& [id, resource] :
            snapshot.workflow.instances.DataResources())
        {
            (void)id;
            if (resource.filter || resource.grouping ||
                !resource.operations.empty())
                return {ProjectSerializerStatus::UnsupportedPersistentState,
                    "project schema predates Workflow Dataset operation provenance"};
        }
    BasicSProjectRecord record;
    const auto captured = CapturePersistentProjectRecord(snapshot, record);
    if (!captured.IsSuccess()) return PersistentError(captured);
    if (schemaVersion < kAnalysisOperationsSchemaVersion)
        for (auto& resource : record.workflow.instances.dataResources)
            resource.version = 2;

    Writer writer;
    writer.projectSchema = schemaVersion;
    for(const auto& item:snapshot.datasets.Records()){
        const auto& d=item.second.dataset;
        if(d.rows.size()*(16ULL+28ULL*d.columns.size())>(256ULL<<20)){
            if(!LargeArchiveFits(kMaximumProjectBytes,false))
                return {ProjectSerializerStatus::LimitExceeded,"insufficient memory for large project save"};
            writer.bytes.reserve(kMaximumProjectBytes);
            break;
        }
    }
    writer.bytes.insert(writer.bytes.end(), kMagic.begin(), kMagic.end());
    auto schema = schemaVersion;
    if (!Io(writer, schema) || !Io(writer, record))
        return CodecError(writer.failure, "failed to encode project record at " +
            std::string(writer.context) + " after " + std::to_string(writer.bytes.size()) +
            " bytes" + (writer.failure==CodecFailure::Limit ? " (configured size/count limit)" : ""));
    bytes = std::move(writer.bytes);
    return {ProjectSerializerStatus::Success, {}};
}
ProjectSerializerResult ProjectSerializer::Decode(
    std::span<const std::byte> bytes, BasicSDocumentSnapshot& snapshot)
{
    if (bytes.size() > kMaximumProjectBytes || !LargeArchiveFits(bytes.size(),true))
        return {ProjectSerializerStatus::LimitExceeded,
            "project exceeds the maximum encoded size"};
    if (bytes.size() < kMagic.size() ||
        !std::equal(kMagic.begin(), kMagic.end(), bytes.begin()))
        return {ProjectSerializerStatus::WrongMagic,
            "project magic does not match BSPJ"};

    Reader reader{bytes, kMagic.size()};
    std::uint32_t schema = 0;
    if (!Io(reader, schema))
        return CodecError(reader.failure, "truncated project envelope");
    if (schema != kLegacySchemaVersion && schema != kDatasetSchemaVersion &&
        schema != kExtendedMappingSchemaVersion &&
        schema != kSemanticPresentationSchemaVersion &&
        schema != kParallelPresentationSchemaVersion &&
        schema != kStandaloneDatasetSchemaVersion &&
        schema != kDataViewSchemaVersion &&
        schema != kAnalysisOperationsSchemaVersion &&
        schema != kAnalysisChartSourceSchemaVersion &&
        schema != kChartStyleSchemaVersion &&
        schema != kDashboardSchemaVersion &&
        schema != kAnimationRefinementSchemaVersion &&
        schema != kAdvancedPresentationSchemaVersion &&
        schema != kDatasetRegistrySchemaVersion &&
        schema != kDashboardWorkspaceSchemaVersion &&
        schema != kDashboardResizableSchemaVersion &&
        schema != kDashboardTimelineSchemaVersion &&
        schema != kTransformationPipelineSchemaVersion &&
        schema != kWorkflowAnalysisSchemaVersion &&
        schema != kRelationalTemporalSchemaVersion &&
        schema != kMindMapSchemaVersion &&
        schema != kMindMapAdvancedSchemaVersion &&
        schema != kMindMapConnectorOverridesSchemaVersion &&
        schema != kMindMapPagesSchemaVersion &&
        schema != kAnalysisRecordSchemaVersion &&
        schema != kDashboardPredicatesSchemaVersion &&
        schema != kProbeSchemaVersion &&
        schema != kChartProbeSchemaVersion &&
        schema != kBoardContentSchemaVersion &&
        schema != kViewportSchemaVersion &&
        schema != kScientificSchemaVersion &&
        schema != 32 && schema != 33 && schema != 34 &&
        schema != kSchemaVersion)
        return {ProjectSerializerStatus::UnsupportedSchema,
            "unsupported project schema version"};

    reader.projectSchema = schema;
    BasicSProjectRecord record;
    if (!Io(reader, record))
        return CodecError(reader.failure, "invalid project payload at byte " +
            std::to_string(reader.offset) + " near " + reader.context);
    if (reader.offset != bytes.size())
        return {ProjectSerializerStatus::Malformed,
            "project contains trailing bytes"};

    // v8 could persist derived operations and mappings but had no explicit
    // chart-source discriminator. Preserve a mapping that selected a derived
    // output by upgrading only that unambiguous legacy case; all other older
    // mappings retain the safe Original default.
    if (schema < kAnalysisChartSourceSchemaVersion)
    {
        const auto usesDerivedOutput = [](const DataModel::DatasetChartMapping& mapping,
            const std::vector<DataModel::DatasetOperationSpecification>& operations)
        {
            std::set<std::string> selected;
            for (const auto* id : {&mapping.xColumnId, &mapping.yColumnId,
                &mapping.groupColumnId, &mapping.categoryColumnId,
                &mapping.seriesColumnId, &mapping.timeColumnId,
                &mapping.labelColumnId, &mapping.facetColumnId,
                &mapping.dataViewDimensionColumnId})
                if (!id->empty()) selected.insert(*id);
            selected.insert(mapping.additionalValueColumnIds.begin(),
                mapping.additionalValueColumnIds.end());
            return std::any_of(operations.begin(), operations.end(),
                [&](const auto& operation)
                { return selected.contains(operation.outputColumnId); });
        };
        if (record.singleChartDataset && usesDerivedOutput(
                record.singleChartDataset->mapping,
                record.singleChartDataset->operations))
            record.singleChartDataset->mapping.source =
                DataModel::DatasetChartSource::Derived;
        for (auto& visual : record.workflow.instances.visuals)
        {
            if (!visual.dataBinding) continue;
            const auto resource = std::find_if(
                record.workflow.instances.dataResources.begin(),
                record.workflow.instances.dataResources.end(),
                [&](const auto& item)
                { return item.resourceId == visual.dataBinding->resourceId; });
            if (resource != record.workflow.instances.dataResources.end() &&
                usesDerivedOutput(visual.datasetChartMapping,
                    resource->operations))
                visual.datasetChartMapping.source =
                    DataModel::DatasetChartSource::Derived;
        }
    }

    if(schema<kDatasetRegistrySchemaVersion)
        MigrateLegacyDatasetRegistry(record);

    BasicSDocumentSnapshot candidate;
    const auto built = BuildDocumentSnapshot(record, candidate);
    if (!built.IsSuccess()) return PersistentError(built);
    std::unique_ptr<Workflow::WorkflowCanvasModel> validatedWorkflow;
    if (!Workflow::BuildWorkflowDocumentReplacement(
            candidate.workflow, validatedWorkflow).IsSuccess())
        return {ProjectSerializerStatus::InvalidSnapshot,
            "workflow graph or instance state is inconsistent"};

    snapshot = std::move(candidate);
    return {ProjectSerializerStatus::Success, {}};
}
ProjectSerializerResult ProjectSerializer::Save(
    const BasicSDocumentSnapshot& snapshot, const std::filesystem::path& path)
{
    if (path.empty())
        return {ProjectSerializerStatus::IoError, "project path is empty"};
    std::vector<std::byte> bytes;
    const auto encoded = Encode(snapshot, bytes);
    if (!encoded.IsSuccess()) return encoded;

    std::error_code error;
    if (std::filesystem::is_directory(path, error))
        return {ProjectSerializerStatus::IoError,
            "project path names a directory"};
    const auto temporary = SiblingTemporaryPath(path, ".write-");
    const auto backup = SiblingTemporaryPath(path, ".backup-");
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (!stream)
            return {ProjectSerializerStatus::IoError,
                "could not create sibling temporary project"};
        std::vector<char> fileBytes(bytes.size());
        std::transform(bytes.begin(), bytes.end(), fileBytes.begin(),
            [](std::byte value)
            { return static_cast<char>(std::to_integer<unsigned char>(value)); });
        stream.write(fileBytes.data(),
            static_cast<std::streamsize>(fileBytes.size()));
        stream.flush();
        if (!stream)
        {
            stream.close();
            std::filesystem::remove(temporary, error);
            return {ProjectSerializerStatus::IoError,
                "could not write complete temporary project"};
        }
    }

    const bool hadDestination = std::filesystem::exists(path, error);
    if (error)
    {
        std::filesystem::remove(temporary, error);
        return {ProjectSerializerStatus::IoError,
            "could not inspect destination project"};
    }
    if (hadDestination)
    {
        std::filesystem::rename(path, backup, error);
        if (error)
        {
            std::filesystem::remove(temporary, error);
            return {ProjectSerializerStatus::IoError,
                "could not preserve existing project"};
        }
    }
    std::filesystem::rename(temporary, path, error);
    if (error)
    {
        const auto replacementError = error;
        if (hadDestination)
        {
            std::error_code restoreError;
            std::filesystem::rename(backup, path, restoreError);
        }
        std::filesystem::remove(temporary, error);
        return {ProjectSerializerStatus::IoError,
            "could not replace destination project: " +
                replacementError.message()};
    }
    if (hadDestination) std::filesystem::remove(backup, error);
    return {ProjectSerializerStatus::Success, {}};
}
ProjectSerializerResult ProjectSerializer::Load(
    const std::filesystem::path& path, BasicSDocumentSnapshot& snapshot)
{
    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    if (error)
        return {ProjectSerializerStatus::IoError,
            "could not inspect project file"};
    if (size > kMaximumProjectBytes || !LargeArchiveFits(size,true))
        return {ProjectSerializerStatus::LimitExceeded,
            "project exceeds the maximum encoded size"};
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
        return {ProjectSerializerStatus::IoError,
            "could not open project file"};
    std::vector<std::byte> bytes(static_cast<std::size_t>(size));
    stream.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    if ((!stream && !bytes.empty())||stream.peek()!=std::char_traits<char>::eof()||stream.bad())
        return {ProjectSerializerStatus::IoError,
            "could not read complete project file"};
    return Decode(bytes, snapshot);
}
}
