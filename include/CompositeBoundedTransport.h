#pragma once

#include "CompositeSnapshot.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <type_traits>

namespace CompositeBoundedTransport
{
inline constexpr std::size_t kMaximumElements = 4;
inline constexpr std::size_t kMaximumValues = 100;
inline constexpr std::size_t kHostDataPayloadLimit = 1024;
inline constexpr std::uint32_t kSchemaVersion = 2;
inline constexpr std::uint32_t kPayloadVersion = 2;
inline constexpr std::uint32_t kCommitMarker = 0x54494D43u; // "CMIT"

// Fixed Host item names are shared by the Formal registration and the UI
// writer without making the UI instantiate the Formal ItemList.
inline constexpr const wchar_t* kHeaderItemName = L"Composite Header";
inline constexpr std::array<const wchar_t*, kMaximumElements> kPlacementItemNames{
    L"Composite 1 Placement", L"Composite 2 Placement",
    L"Composite 3 Placement", L"Composite 4 Placement"};
inline constexpr std::array<const wchar_t*, kMaximumElements> kDataItemNames{
    L"Composite 1 Data", L"Composite 2 Data",
    L"Composite 3 Data", L"Composite 4 Data"};
inline constexpr std::array<const wchar_t*, kMaximumElements> kXDataItemNames{
    L"Composite 1 X Data", L"Composite 2 X Data",
    L"Composite 3 X Data", L"Composite 4 X Data"};
inline constexpr std::array<const wchar_t*, kMaximumElements> kPresentationItemNames{
    L"Composite 1 Presentation", L"Composite 2 Presentation",
    L"Composite 3 Presentation", L"Composite 4 Presentation"};
inline constexpr std::array<const wchar_t*, kMaximumElements> kAnimationItemNames{
    L"Composite 1 Animation", L"Composite 2 Animation",
    L"Composite 3 Animation", L"Composite 4 Animation"};
inline constexpr std::array<const wchar_t*, kMaximumElements> kHeatmapItemNames{
    L"Composite 1 Heatmap", L"Composite 2 Heatmap",
    L"Composite 3 Heatmap", L"Composite 4 Heatmap"};

inline constexpr std::uint32_t kHeaderMagic = 0x484D4F43u;
inline constexpr std::uint32_t kPlacementMagic = 0x504D4F43u;
inline constexpr std::uint32_t kDataMagic = 0x444D4F43u;
inline constexpr std::uint32_t kXDataMagic = 0x584D4F43u;
inline constexpr std::uint32_t kPresentationMagic = 0x534D4F43u;
inline constexpr std::uint32_t kAnimationMagic = 0x414D4F43u;
inline constexpr std::uint32_t kHeatmapMagic = 0x544D4F43u;

struct DescriptorMetadata
{
    std::uint32_t magic = 0;
    std::uint32_t schemaVersion = kSchemaVersion;
    std::uint64_t generation = 0;
    std::uint32_t payloadVersion = kPayloadVersion;
    std::uint32_t elementIndex = 0;
    std::uint32_t valid = 0;
    std::uint32_t visualKind = 0;
};

struct CompositeHeader
{
    std::uint32_t magic = kHeaderMagic;
    std::uint32_t schemaVersion = kSchemaVersion;
    std::uint64_t generation = 0;
    std::uint32_t payloadVersion = kPayloadVersion;
    std::uint32_t elementCount = 0;
    std::int32_t canvasWidth = 600;
    std::int32_t canvasHeight = 400;
    std::uint32_t valid = 0;
    std::uint32_t commitMarker = 0;
};

struct CompositePlacement
{
    DescriptorMetadata metadata{};
    std::uint64_t stableId = 0;
    double x = 0.0;
    double y = 0.0;
    double width = 300.0;
    double height = 200.0;
    std::int32_t zOrder = 0;
    std::uint32_t visible = 1;
};

struct CompositeDataPoint
{
    float value = 0.0f;
    std::uint32_t packedColorOpacity = 0;
};

struct CompositeData
{
    DescriptorMetadata metadata{};
    std::int32_t visualWidth = 600;
    std::int32_t visualHeight = 400;
    std::uint32_t count = 0;
    std::uint32_t colorMode = 0;
    std::uint32_t unifiedColor = 0x003769B9u;
    std::uint32_t palette = 0;
    std::uint32_t gradientStartColor = 0x003769B9u;
    std::uint32_t gradientEndColor = 0x00DB7342u;
    std::uint32_t opacityMode = 0;
    std::uint32_t unifiedOpacity = 100;
    std::uint32_t indexStartOpacity = 100;
    std::uint32_t indexEndOpacity = 100;
    std::uint32_t valueMinOpacity = 100;
    std::uint32_t valueMaxOpacity = 100;
    std::uint32_t centerOpacity = 100;
    std::uint32_t edgeOpacity = 100;
    std::array<CompositeDataPoint, kMaximumValues> values{};
    std::array<std::uint8_t, kMaximumValues> segmentStarts{};
};

struct CompositeXData
{
    DescriptorMetadata metadata{};
    std::int32_t xMode = 0;
    std::int32_t valueMode = 0;
    std::uint32_t count = 0;
    std::uint32_t reserved = 0;
    std::array<double, kMaximumValues> values{};
};

struct CompositePresentation
{
    DescriptorMetadata metadata{};
    std::uint32_t seriesColor = 0x003769B9u;
    double seriesWidth = 24.0;
    std::int32_t markerVisible = 1;
    std::int32_t markerShape = 0;
    double markerSize = 6.0;
    std::uint32_t markerColor = 0x003769B9u;
    std::uint32_t backgroundColor = 0x00FFFFFFu;
    double backgroundOpacity = 100.0;
    std::uint32_t backgroundBorderColor = 0;
    double backgroundBorderThickness = 0.0;
    double backgroundBorderOpacity = 100.0;
    std::int32_t gridVisible = 1;
    std::uint32_t gridColor = 0x00808080u;
    double gridOpacity = 50.0;
    double gridRows = 5.0;
    double gridColumns = 5.0;
    double gridThickness = 1.0;
    CompositeSemanticState::AxisState axis{};
    CompositeSemanticState::ChartState chartState{};
    CompositeSemanticState::BoundedUtf8Pair<
        CompositeSemanticState::kAxisTitleUtf8Budget> axisTitles{};
};

struct CompositeAnimation
{
    DescriptorMetadata metadata{};
    std::int32_t enabled = 0;
    std::int32_t mode = 0;
    std::int32_t easing = 0;
    std::int32_t revealMode = 0;
    std::int32_t growMode = 0;
    std::int32_t reserved = 0;
    double start = 0.0;
    double end = 100.0;
    SerializedAnimationCurve curve = DefaultAnimationCurve();
    CompositeSemanticState::FunctionState function{};
    CompositeSemanticState::BoundedUtf8<
        CompositeSemanticState::kFunctionDefinitionUtf8Budget>
        functionDefinition{};
};

struct CompositeHeatmap
{
    DescriptorMetadata metadata{};
    std::int32_t rows = 1;
    std::int32_t columns = 1;
    std::uint32_t lowColor = 0x002C7BB6u;
    std::uint32_t highColor = 0x00D7191Cu;
    double cellSpacing = 2.0;
    double defaultValue = 0.0;
    std::int32_t revealPattern = 0;
    std::int32_t revealTiming = 0;
    std::int32_t valueLabelsEnabled = 0;
    std::uint32_t valueLabelColor = 0;
    double valueLabelSize = 12.0;
    std::int32_t categoryLabelsEnabled = 0;
    std::int32_t legendEnabled = 0;
    std::int32_t labelTiming = 0;
    CompositeSemanticState::BackgroundImageState backgroundImage{};
    CompositeSemanticState::BoundedUtf8<
        CompositeSemanticState::kBackgroundPathUtf8Budget> backgroundPath{};
    CompositeSemanticState::BoundedUtf8Pair<
        CompositeSemanticState::kHeatmapLabelUtf8Budget> categoryLabels{};
};

struct TransportSet
{
    CompositeHeader header{};
    std::array<CompositePlacement, kMaximumElements> placements{};
    std::array<CompositeData, kMaximumElements> data{};
    std::array<CompositeXData, kMaximumElements> xData{};
    std::array<CompositePresentation, kMaximumElements> presentation{};
    std::array<CompositeAnimation, kMaximumElements> animation{};
    std::array<CompositeHeatmap, kMaximumElements> heatmap{};
};

[[nodiscard]] inline int HostHexDigit(char value) noexcept
{
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    return -1;
}

template<typename T>
[[nodiscard]] inline std::string EncodeHostDataHex(const T& value)
{
    static_assert(std::is_trivially_copyable_v<T>);
    static constexpr char digits[] = "0123456789ABCDEF";
    const auto* bytes = reinterpret_cast<const unsigned char*>(&value);
    std::string result;
    result.reserve(sizeof(T) * 2);
    for (std::size_t index = 0; index < sizeof(T); ++index)
    {
        result.push_back(digits[bytes[index] >> 4]);
        result.push_back(digits[bytes[index] & 15]);
    }
    return result;
}

template<typename T>
[[nodiscard]] inline bool DecodeHostDataHex(std::string_view encoded,
    T& value) noexcept
{
    static_assert(std::is_trivially_copyable_v<T>);
    if (encoded.size() != sizeof(T) * 2) return false;
    auto* bytes = reinterpret_cast<unsigned char*>(&value);
    for (std::size_t index = 0; index < sizeof(T); ++index)
    {
        const int high = HostHexDigit(encoded[index * 2]);
        const int low = HostHexDigit(encoded[index * 2 + 1]);
        if (high < 0 || low < 0) return false;
        bytes[index] = static_cast<unsigned char>((high << 4) | low);
    }
    return true;
}

template<typename T>
[[nodiscard]] inline bool HostDataReadbackMatches(std::string_view encoded,
    const T& expected) noexcept
{
    T actual{};
    return DecodeHostDataHex(encoded, actual) &&
        std::memcmp(&actual, &expected, sizeof(T)) == 0;
}

enum class ValidationError
{
    None,
    Unavailable,
    InvalidHeader,
    UnsupportedVersion,
    ExcessiveElementCount,
    ExcessiveValueCount,
    InvalidCanvas,
    MissingDescriptor,
    GenerationMismatch,
    InvalidVisualKind,
    InvalidPlacement,
    InvalidData,
    InvalidXData,
    InvalidPresentation,
    InvalidAnimation,
    InvalidHeatmap,
    InvalidUtf8,
    AxisTitleTooLong,
    FunctionDefinitionTooLong,
    HeatmapLabelsTooLong,
    BackgroundPathTooLong
};

struct DecodeResult
{
    ValidationError error = ValidationError::Unavailable;
    CompositeTransport::Snapshot snapshot{};

    [[nodiscard]] bool IsAvailable() const noexcept
    {
        return error == ValidationError::None;
    }
};

[[nodiscard]] inline DescriptorMetadata MakeMetadata(std::uint32_t magic,
    std::uint64_t generation, std::uint32_t index, std::uint32_t visualKind,
    bool valid) noexcept
{
    DescriptorMetadata result;
    result.magic = magic;
    result.generation = generation;
    result.elementIndex = index;
    result.valid = valid ? 1u : 0u;
    result.visualKind = visualKind;
    return result;
}

[[nodiscard]] inline bool ValidateMetadata(const DescriptorMetadata& metadata,
    std::uint32_t magic, std::uint64_t generation, std::uint32_t index,
    std::uint32_t visualKind) noexcept
{
    return metadata.magic == magic && metadata.schemaVersion == kSchemaVersion &&
        metadata.payloadVersion == kPayloadVersion &&
        metadata.generation == generation && metadata.elementIndex == index &&
        metadata.valid == 1 && metadata.visualKind == visualKind;
}

template<typename... Values>
[[nodiscard]] inline bool AllFinite(Values... values) noexcept
{
    return (... && std::isfinite(static_cast<double>(values)));
}

[[nodiscard]] inline bool ValidateCurveState(
    const CompositeSemanticState::CurveState& curve) noexcept
{
    if (!AllFinite(curve.width, curve.opacity, curve.infoSize)) return false;
    for (double coefficient : curve.coefficients)
        if (!std::isfinite(coefficient)) return false;
    return true;
}

[[nodiscard]] inline bool ValidateChartState(ChartType type,
    const CompositeSemanticState::ChartState& state) noexcept
{
    switch (type)
    {
    case ChartType::Bar:
        return AllFinite(state.bar.customBaseline, state.bar.spacing,
            state.bar.width, state.bar.mean.width, state.bar.mean.opacity,
            state.bar.mean.areaOpacity);
    case ChartType::Line:
        return AllFinite(state.line.mean.width, state.line.mean.opacity,
            state.line.mean.areaOpacity, state.line.sdMultiplier,
            state.line.sdBandOpacity, state.line.sdBoundaryWidth) &&
            ValidateCurveState(state.line.curve);
    case ChartType::Scatter:
        return AllFinite(state.scatter.mean.width, state.scatter.mean.opacity,
            state.scatter.mean.areaOpacity, state.scatter.regressionWidth,
            state.scatter.regressionOpacity, state.scatter.residualWidth,
            state.scatter.residualOpacity, state.scatter.iqrThreshold,
            state.scatter.zThreshold, state.scatter.outlierSize,
            state.scatter.residualThreshold,
            state.scatter.residualBandOpacity) &&
            ValidateCurveState(state.scatter.curve);
    case ChartType::Polar:
        return AllFinite(state.polar.startAngle, state.polar.borderWidth);
    case ChartType::BoxPlot:
        return AllFinite(state.boxPlot.boxWidth, state.boxPlot.fillOpacity,
            state.boxPlot.borderWidth, state.boxPlot.medianWidth,
            state.boxPlot.whiskerWidth, state.boxPlot.capSize);
    case ChartType::NormalDistribution:
        return AllFinite(state.distribution.extent,
            state.distribution.curveWidth, state.distribution.baselineWidth,
            state.distribution.meanWidth, state.distribution.sigmaWidth,
            state.distribution.fillOpacity, state.distribution.kdeBandwidth,
            state.distribution.kdeCurveWidth,
            state.distribution.kdeRegionOpacity);
    case ChartType::Heatmap:
        return true;
    }
    return false;
}

[[nodiscard]] inline TransportSet MakeUnavailable(std::uint64_t generation) noexcept
{
    TransportSet result;
    result.header.generation = generation;
    for (std::uint32_t index = 0; index < kMaximumElements; ++index)
    {
        result.placements[index].metadata = MakeMetadata(
            kPlacementMagic, generation, index, 0, false);
        result.data[index].metadata = MakeMetadata(
            kDataMagic, generation, index, 0, false);
        result.xData[index].metadata = MakeMetadata(
            kXDataMagic, generation, index, 0, false);
        result.presentation[index].metadata = MakeMetadata(
            kPresentationMagic, generation, index, 0, false);
        result.animation[index].metadata = MakeMetadata(
            kAnimationMagic, generation, index, 0, false);
        result.heatmap[index].metadata = MakeMetadata(
            kHeatmapMagic, generation, index, 0, false);
    }
    return result;
}

[[nodiscard]] inline ValidationError Encode(
    const CompositeTransport::Snapshot& source, std::uint64_t generation,
    TransportSet& result) noexcept
{
    result = MakeUnavailable(generation);
    if (generation == 0 || source.magic != CompositeTransport::kMagic ||
        source.version != CompositeTransport::kVersion ||
        source.byteSize != sizeof(CompositeTransport::Snapshot))
        return ValidationError::InvalidHeader;
    if (source.elementCount > kMaximumElements)
        return ValidationError::ExcessiveElementCount;
    if (source.canvasWidth < 1 || source.canvasWidth > 3840 ||
        source.canvasHeight < 1 || source.canvasHeight > 2160)
        return ValidationError::InvalidCanvas;

    for (std::uint32_t index = 0; index < source.elementCount; ++index)
    {
        const auto& element = source.elements[index];
        const auto& visual = element.visual;
        ChartType chartType{};
        if (!TryGetSupportedChartType(visual.chartType, chartType))
            return ValidationError::InvalidVisualKind;
        const auto kind = static_cast<std::uint32_t>(visual.chartType);

        auto& placement = result.placements[index];
        placement.metadata = MakeMetadata(kPlacementMagic, generation,
            index, kind, true);
        placement.stableId = element.stableId;
        placement.x = element.x; placement.y = element.y;
        placement.width = element.width; placement.height = element.height;
        placement.zOrder = element.zOrder;
        placement.visible = element.visible;

        auto& data = result.data[index];
        data.metadata = MakeMetadata(kDataMagic, generation, index, kind, true);
        data.visualWidth = visual.width; data.visualHeight = visual.height;
        data.count = visual.valueCount; data.colorMode = visual.colorMode;
        data.unifiedColor = visual.unifiedColor; data.palette = visual.palette;
        data.gradientStartColor = visual.gradientStartColor;
        data.gradientEndColor = visual.gradientEndColor;
        data.opacityMode = visual.opacityMode;
        data.unifiedOpacity = visual.unifiedOpacity;
        data.indexStartOpacity = visual.indexStartOpacity;
        data.indexEndOpacity = visual.indexEndOpacity;
        data.valueMinOpacity = visual.valueMinOpacity;
        data.valueMaxOpacity = visual.valueMaxOpacity;
        data.centerOpacity = visual.centerOpacity;
        data.edgeOpacity = visual.edgeOpacity;
        if (visual.valueCount > kMaximumValues)
            return ValidationError::InvalidData;
        for (std::size_t valueIndex = 0; valueIndex < visual.valueCount; ++valueIndex)
        {
            data.values[valueIndex] = {visual.values[valueIndex].value,
                visual.values[valueIndex].packedColorOpacity};
            data.segmentStarts[valueIndex] = visual.segmentStarts[valueIndex];
        }

        auto& xData = result.xData[index];
        xData.metadata = MakeMetadata(kXDataMagic, generation, index, kind, true);
        xData.xMode = visual.xMode; xData.valueMode = visual.valueMode;
        xData.count = visual.valueCount;
        for (std::size_t valueIndex = 0; valueIndex < visual.valueCount; ++valueIndex)
            xData.values[valueIndex] = visual.xData.values[valueIndex];

        auto& presentation = result.presentation[index];
        presentation.metadata = MakeMetadata(kPresentationMagic, generation,
            index, kind, true);
        presentation.seriesColor = visual.seriesColor;
        presentation.seriesWidth = visual.seriesWidth;
        presentation.markerVisible = visual.markerVisible;
        presentation.markerShape = visual.markerShape;
        presentation.markerSize = visual.markerSize;
        presentation.markerColor = visual.markerColor;
        presentation.backgroundColor = visual.backgroundColor;
        presentation.backgroundOpacity = visual.backgroundOpacity;
        presentation.backgroundBorderColor = visual.backgroundBorderColor;
        presentation.backgroundBorderThickness = visual.backgroundBorderThickness;
        presentation.backgroundBorderOpacity = visual.backgroundBorderOpacity;
        presentation.gridVisible = visual.gridVisible;
        presentation.gridColor = visual.gridColor;
        presentation.gridOpacity = visual.gridOpacity;
        presentation.gridRows = visual.gridRows;
        presentation.gridColumns = visual.gridColumns;
        presentation.gridThickness = visual.gridThickness;
        presentation.axis = visual.axis;
        presentation.chartState = visual.chartState;
        presentation.axisTitles = visual.axisTitles;
        std::string firstText, secondText;
        const auto axisTextError = CompositeSemanticState::DecodeValidatedUtf8(
            presentation.axisTitles, firstText, secondText);
        if (axisTextError == CompositeSemanticState::TextError::InvalidBoundary)
            return ValidationError::AxisTitleTooLong;
        if (axisTextError != CompositeSemanticState::TextError::None)
            return ValidationError::InvalidUtf8;

        auto& animation = result.animation[index];
        animation.metadata = MakeMetadata(kAnimationMagic, generation,
            index, kind, true);
        animation.enabled = visual.animationEnabled;
        animation.mode = visual.animationMode;
        animation.easing = visual.animationEasing;
        animation.revealMode = visual.animationRevealMode;
        animation.growMode = visual.animationGrowMode;
        animation.start = visual.animationStart;
        animation.end = visual.animationEnd;
        animation.curve = visual.animationCurve;
        animation.function = visual.function;
        animation.functionDefinition = visual.functionDefinition;
        std::string functionText;
        const auto functionTextError =
            CompositeSemanticState::DecodeValidatedUtf8(
                animation.functionDefinition, functionText);
        if (functionTextError == CompositeSemanticState::TextError::InvalidBoundary)
            return ValidationError::FunctionDefinitionTooLong;
        if (functionTextError != CompositeSemanticState::TextError::None)
            return ValidationError::InvalidUtf8;

        auto& heatmap = result.heatmap[index];
        heatmap.metadata = MakeMetadata(kHeatmapMagic, generation,
            index, kind, true);
        heatmap.rows = visual.heatmapRows;
        heatmap.columns = visual.heatmapColumns;
        heatmap.lowColor = visual.heatmapLowColor;
        heatmap.highColor = visual.heatmapHighColor;
        heatmap.cellSpacing = visual.heatmapCellSpacing;
        heatmap.defaultValue = visual.heatmapDefaultValue;
        heatmap.revealPattern = visual.heatmapRevealPattern;
        heatmap.revealTiming = visual.heatmapRevealTiming;
        heatmap.valueLabelsEnabled = visual.heatmapValueLabelsEnabled;
        heatmap.valueLabelColor = visual.heatmapValueLabelColor;
        heatmap.valueLabelSize = visual.heatmapValueLabelSize;
        heatmap.categoryLabelsEnabled = visual.heatmapCategoryLabelsEnabled;
        heatmap.legendEnabled = visual.heatmapLegendEnabled;
        heatmap.labelTiming = visual.heatmapLabelTiming;
        heatmap.backgroundImage = visual.backgroundImage;
        heatmap.backgroundPath = visual.backgroundPath;
        heatmap.categoryLabels = visual.heatmapLabels;
        std::string pathText;
        const auto pathError = CompositeSemanticState::DecodeValidatedUtf8(
            heatmap.backgroundPath, pathText);
        if (pathError == CompositeSemanticState::TextError::InvalidBoundary)
            return ValidationError::BackgroundPathTooLong;
        if (pathError != CompositeSemanticState::TextError::None)
            return ValidationError::InvalidUtf8;
        const auto labelError = CompositeSemanticState::DecodeValidatedUtf8(
            heatmap.categoryLabels, firstText, secondText);
        if (labelError == CompositeSemanticState::TextError::InvalidBoundary)
            return ValidationError::HeatmapLabelsTooLong;
        if (labelError != CompositeSemanticState::TextError::None)
            return ValidationError::InvalidUtf8;
    }

    result.header.generation = generation;
    result.header.elementCount = source.elementCount;
    result.header.canvasWidth = source.canvasWidth;
    result.header.canvasHeight = source.canvasHeight;
    result.header.valid = 1;
    result.header.commitMarker = kCommitMarker;
    return ValidationError::None;
}

[[nodiscard]] inline DecodeResult Decode(const TransportSet& source) noexcept
{
    DecodeResult result;
    const auto& header = source.header;
    if (header.valid == 0) return result;
    if (header.magic != kHeaderMagic || header.commitMarker != kCommitMarker)
    { result.error = ValidationError::InvalidHeader; return result; }
    if (header.schemaVersion != kSchemaVersion ||
        header.payloadVersion != kPayloadVersion)
    { result.error = ValidationError::UnsupportedVersion; return result; }
    if (header.generation == 0)
    { result.error = ValidationError::InvalidHeader; return result; }
    if (header.elementCount > kMaximumElements)
    { result.error = ValidationError::ExcessiveElementCount; return result; }
    if (header.canvasWidth < 1 || header.canvasWidth > 3840 ||
        header.canvasHeight < 1 || header.canvasHeight > 2160)
    { result.error = ValidationError::InvalidCanvas; return result; }
    auto& snapshot = result.snapshot;
    snapshot.canvasWidth = header.canvasWidth;
    snapshot.canvasHeight = header.canvasHeight;
    snapshot.elementCount = header.elementCount;
    for (std::uint32_t index = 0; index < header.elementCount; ++index)
    {
        const auto& placement = source.placements[index];
        const auto kind = placement.metadata.visualKind;
        if (!ValidateMetadata(placement.metadata, kPlacementMagic,
                header.generation, index, kind) ||
            !ValidateMetadata(source.data[index].metadata, kDataMagic,
                header.generation, index, kind) ||
            !ValidateMetadata(source.xData[index].metadata, kXDataMagic,
                header.generation, index, kind) ||
            !ValidateMetadata(source.presentation[index].metadata,
                kPresentationMagic, header.generation, index, kind) ||
            !ValidateMetadata(source.animation[index].metadata, kAnimationMagic,
                header.generation, index, kind) ||
            !ValidateMetadata(source.heatmap[index].metadata, kHeatmapMagic,
                header.generation, index, kind))
        { result.error = ValidationError::GenerationMismatch; return result; }
        ChartType chartType{};
        if (!TryGetSupportedChartType(static_cast<int>(kind), chartType))
        { result.error = ValidationError::InvalidVisualKind; return result; }

        const auto& data = source.data[index];
        if (data.count > kMaximumValues || data.visualWidth < 1 ||
            data.visualHeight < 1)
        { result.error = ValidationError::InvalidData; return result; }
        for (std::size_t valueIndex = 0; valueIndex < data.count; ++valueIndex)
            if (!std::isfinite(data.values[valueIndex].value) ||
                data.segmentStarts[valueIndex] > 1)
            { result.error = ValidationError::InvalidData; return result; }
        const auto& xData = source.xData[index];
        if ((xData.xMode != 0 && xData.xMode != 1) ||
            xData.count != data.count)
        { result.error = ValidationError::InvalidXData; return result; }
        if (xData.xMode == 1)
            for (std::size_t valueIndex = 0; valueIndex < xData.count; ++valueIndex)
                if (!std::isfinite(xData.values[valueIndex]))
                { result.error = ValidationError::InvalidXData; return result; }
        if (!std::isfinite(placement.x) || !std::isfinite(placement.y) ||
            !std::isfinite(placement.width) || !std::isfinite(placement.height) ||
            placement.width <= 0 || placement.height <= 0 ||
            placement.x < 0 || placement.y < 0 ||
            placement.x + placement.width > header.canvasWidth ||
            placement.y + placement.height > header.canvasHeight)
        { result.error = ValidationError::InvalidPlacement; return result; }
        const auto& presentation = source.presentation[index];
        if (!std::isfinite(presentation.seriesWidth) ||
            !std::isfinite(presentation.markerSize) ||
            !std::isfinite(presentation.backgroundOpacity) ||
            !std::isfinite(presentation.backgroundBorderThickness) ||
            !std::isfinite(presentation.backgroundBorderOpacity) ||
            !std::isfinite(presentation.gridOpacity) ||
            !std::isfinite(presentation.gridRows) ||
            !std::isfinite(presentation.gridColumns) ||
            !std::isfinite(presentation.gridThickness) ||
            !std::isfinite(presentation.axis.width) ||
            !std::isfinite(presentation.axis.opacity) ||
            !std::isfinite(presentation.axis.tickLength) ||
            !std::isfinite(presentation.axis.labelSize) ||
            !std::isfinite(presentation.axis.titleSize) ||
            !std::isfinite(presentation.axis.xCustomValue) ||
            !std::isfinite(presentation.axis.yCustomValue) ||
            presentation.axis.xPosition < 0 || presentation.axis.xPosition > 3 ||
            presentation.axis.yPosition < 0 || presentation.axis.yPosition > 3 ||
            presentation.axis.titlePosition < 0 ||
            presentation.axis.titlePosition > 1 ||
            !ValidateChartState(chartType, presentation.chartState))
        { result.error = ValidationError::InvalidPresentation; return result; }
        std::string firstText, secondText;
        if (CompositeSemanticState::DecodeValidatedUtf8(
                presentation.axisTitles, firstText, secondText) !=
            CompositeSemanticState::TextError::None)
        { result.error = ValidationError::InvalidUtf8; return result; }
        const auto& animation = source.animation[index];
        if (!std::isfinite(animation.start) || !std::isfinite(animation.end) ||
            !IsValidAnimationCurve(animation.curve) ||
            !std::isfinite(animation.function.xMin) ||
            !std::isfinite(animation.function.xMax) ||
            !std::isfinite(animation.function.viewportYMin) ||
            !std::isfinite(animation.function.viewportYMax) ||
            !std::isfinite(animation.function.outputMin) ||
            !std::isfinite(animation.function.outputMax) ||
            !std::isfinite(animation.function.width) ||
            !std::isfinite(animation.function.opacity) ||
            !std::isfinite(animation.function.asymptoteWidth) ||
            !std::isfinite(animation.function.asymptoteOpacity))
        { result.error = ValidationError::InvalidAnimation; return result; }
        std::string functionText;
        if (CompositeSemanticState::DecodeValidatedUtf8(
                animation.functionDefinition, functionText) !=
            CompositeSemanticState::TextError::None)
        { result.error = ValidationError::InvalidUtf8; return result; }
        const auto& heatmap = source.heatmap[index];
        if (!std::isfinite(heatmap.cellSpacing) ||
            !std::isfinite(heatmap.defaultValue) ||
            !std::isfinite(heatmap.valueLabelSize) ||
            !std::isfinite(heatmap.backgroundImage.opacity) ||
            !std::isfinite(heatmap.backgroundImage.scale))
        { result.error = ValidationError::InvalidHeatmap; return result; }
        std::string pathText;
        if (CompositeSemanticState::DecodeValidatedUtf8(
                heatmap.backgroundPath, pathText) !=
                CompositeSemanticState::TextError::None ||
            CompositeSemanticState::DecodeValidatedUtf8(
                heatmap.categoryLabels, firstText, secondText) !=
                CompositeSemanticState::TextError::None)
        { result.error = ValidationError::InvalidUtf8; return result; }
        if (chartType == ChartType::Heatmap &&
            (heatmap.rows < 1 || heatmap.columns < 1 ||
             static_cast<std::uint64_t>(heatmap.rows) *
                 static_cast<std::uint64_t>(heatmap.columns) < data.count))
        { result.error = ValidationError::InvalidHeatmap; return result; }

        auto& element = snapshot.elements[index];
        element.stableId = placement.stableId;
        element.x = placement.x; element.y = placement.y;
        element.width = placement.width; element.height = placement.height;
        element.zOrder = placement.zOrder; element.visible = placement.visible;
        auto& visual = element.visual;
        visual.chartType = static_cast<int>(kind);
        visual.width = data.visualWidth; visual.height = data.visualHeight;
        visual.valueCount = data.count; visual.colorMode = data.colorMode;
        visual.unifiedColor = data.unifiedColor; visual.palette = data.palette;
        visual.gradientStartColor = data.gradientStartColor;
        visual.gradientEndColor = data.gradientEndColor;
        visual.opacityMode = data.opacityMode;
        visual.unifiedOpacity = data.unifiedOpacity;
        visual.indexStartOpacity = data.indexStartOpacity;
        visual.indexEndOpacity = data.indexEndOpacity;
        visual.valueMinOpacity = data.valueMinOpacity;
        visual.valueMaxOpacity = data.valueMaxOpacity;
        visual.centerOpacity = data.centerOpacity;
        visual.edgeOpacity = data.edgeOpacity;
        for (std::size_t valueIndex = 0; valueIndex < data.count; ++valueIndex)
        {
            visual.values[valueIndex] = {data.values[valueIndex].value,
                data.values[valueIndex].packedColorOpacity};
            visual.segmentStarts[valueIndex] = data.segmentStarts[valueIndex];
        }
        visual.xMode = xData.xMode; visual.valueMode = xData.valueMode;
        visual.xData.count = xData.count;
        for (std::size_t valueIndex = 0; valueIndex < xData.count; ++valueIndex)
            visual.xData.values[valueIndex] = xData.values[valueIndex];
        visual.seriesColor = presentation.seriesColor;
        visual.seriesWidth = presentation.seriesWidth;
        visual.markerVisible = presentation.markerVisible;
        visual.markerShape = presentation.markerShape;
        visual.markerSize = presentation.markerSize;
        visual.markerColor = presentation.markerColor;
        visual.backgroundColor = presentation.backgroundColor;
        visual.backgroundOpacity = presentation.backgroundOpacity;
        visual.backgroundBorderColor = presentation.backgroundBorderColor;
        visual.backgroundBorderThickness = presentation.backgroundBorderThickness;
        visual.backgroundBorderOpacity = presentation.backgroundBorderOpacity;
        visual.gridVisible = presentation.gridVisible;
        visual.gridColor = presentation.gridColor;
        visual.gridOpacity = presentation.gridOpacity;
        visual.gridRows = presentation.gridRows;
        visual.gridColumns = presentation.gridColumns;
        visual.gridThickness = presentation.gridThickness;
        visual.axis = presentation.axis;
        visual.chartState = presentation.chartState;
        visual.axisTitles = presentation.axisTitles;
        visual.animationEnabled = animation.enabled;
        visual.animationMode = animation.mode;
        visual.animationEasing = animation.easing;
        visual.animationRevealMode = animation.revealMode;
        visual.animationGrowMode = animation.growMode;
        visual.animationStart = animation.start;
        visual.animationEnd = animation.end;
        visual.animationCurve = animation.curve;
        visual.function = animation.function;
        visual.functionDefinition = animation.functionDefinition;
        visual.heatmapRows = heatmap.rows;
        visual.heatmapColumns = heatmap.columns;
        visual.heatmapLowColor = heatmap.lowColor;
        visual.heatmapHighColor = heatmap.highColor;
        visual.heatmapCellSpacing = heatmap.cellSpacing;
        visual.heatmapDefaultValue = heatmap.defaultValue;
        visual.heatmapRevealPattern = heatmap.revealPattern;
        visual.heatmapRevealTiming = heatmap.revealTiming;
        visual.heatmapValueLabelsEnabled = heatmap.valueLabelsEnabled;
        visual.heatmapValueLabelColor = heatmap.valueLabelColor;
        visual.heatmapValueLabelSize = heatmap.valueLabelSize;
        visual.heatmapCategoryLabelsEnabled = heatmap.categoryLabelsEnabled;
        visual.heatmapLegendEnabled = heatmap.legendEnabled;
        visual.heatmapLabelTiming = heatmap.labelTiming;
        visual.backgroundImage = heatmap.backgroundImage;
        visual.backgroundPath = heatmap.backgroundPath;
        visual.heatmapLabels = heatmap.categoryLabels;
    }
    // A committed zero-element v2 header is an authoritative empty Output.
    // It is distinct from valid=0 (no Composite authority) and lets
    // disconnect/delete clear stale Formal pixels without a fallback source.
    result.error = ValidationError::None;
    return result;
}

template<typename T>
inline constexpr bool IsHostDescriptor = std::is_standard_layout_v<T> &&
    std::is_trivially_copyable_v<T> && sizeof(T) <= kHostDataPayloadLimit;

static_assert(IsHostDescriptor<CompositeHeader>);
static_assert(IsHostDescriptor<CompositePlacement>);
static_assert(IsHostDescriptor<CompositeData>);
static_assert(IsHostDescriptor<CompositeXData>);
static_assert(IsHostDescriptor<CompositePresentation>);
static_assert(IsHostDescriptor<CompositeAnimation>);
static_assert(IsHostDescriptor<CompositeHeatmap>);
}
