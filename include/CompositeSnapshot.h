#pragma once

#include "BezierCurve.h"
#include "XDataStorage.h"
#include "ChartType.h"
#include "CompositeSemanticState.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <cmath>

namespace CompositeTransport
{
inline constexpr std::uint32_t kMagic = 0x43534942u; // "BISC"
inline constexpr std::uint32_t kVersion = 2;
inline constexpr std::size_t kMaximumElements = 8;
inline constexpr std::size_t kMaximumValues = 100;

struct DataPoint
{
    float value = 0.0f;
    std::uint32_t packedColorOpacity = 0;
};

// Portable value snapshot used only to transport an already-resolved visual
// from the Workflow UI DLL to the Formal DLL. It contains no pointer, HWND,
// Workflow identity, or editor authority.
struct VisualSnapshot
{
    std::int32_t chartType = 0;
    std::int32_t width = 600;
    std::int32_t height = 400;
    std::uint32_t valueCount = 0;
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
    std::array<DataPoint, kMaximumValues> values{};
    std::array<std::uint8_t, kMaximumValues> segmentStarts{};
    std::int32_t xMode = 0;
    XData::SerializedXData100 xData{};
    std::int32_t valueMode = 0;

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
    CompositeSemanticState::BoundedUtf8Pair<
        CompositeSemanticState::kAxisTitleUtf8Budget> axisTitles{};
    CompositeSemanticState::ChartState chartState{};

    std::int32_t animationEnabled = 0;
    std::int32_t animationMode = 0;
    std::int32_t animationEasing = 0;
    std::int32_t animationRevealMode = 0;
    std::int32_t animationGrowMode = 0;
    double animationStart = 0.0;
    double animationEnd = 100.0;
    SerializedAnimationCurve animationCurve = DefaultAnimationCurve();
    CompositeSemanticState::FunctionState function{};
    CompositeSemanticState::BoundedUtf8<
        CompositeSemanticState::kFunctionDefinitionUtf8Budget>
        functionDefinition{};

    std::int32_t heatmapRows = 1;
    std::int32_t heatmapColumns = 1;
    std::uint32_t heatmapLowColor = 0x002C7BB6u;
    std::uint32_t heatmapHighColor = 0x00D7191Cu;
    double heatmapCellSpacing = 2.0;
    double heatmapDefaultValue = 0.0;
    std::int32_t heatmapRevealPattern = 0;
    std::int32_t heatmapRevealTiming = 0;
    std::int32_t heatmapValueLabelsEnabled = 0;
    std::uint32_t heatmapValueLabelColor = 0;
    double heatmapValueLabelSize = 12.0;
    std::int32_t heatmapCategoryLabelsEnabled = 0;
    std::int32_t heatmapLegendEnabled = 0;
    std::int32_t heatmapLabelTiming = 0;
    CompositeSemanticState::BoundedUtf8Pair<
        CompositeSemanticState::kHeatmapLabelUtf8Budget> heatmapLabels{};
    CompositeSemanticState::BackgroundImageState backgroundImage{};
    CompositeSemanticState::BoundedUtf8<
        CompositeSemanticState::kBackgroundPathUtf8Budget> backgroundPath{};
};

struct Element
{
    std::uint64_t stableId = 0;
    double x = 0.0;
    double y = 0.0;
    double width = 300.0;
    double height = 200.0;
    std::int32_t zOrder = 0;
    std::uint32_t visible = 1;
    VisualSnapshot visual{};
};

struct Snapshot
{
    std::uint32_t magic = kMagic;
    std::uint32_t version = kVersion;
    std::uint32_t byteSize = sizeof(Snapshot);
    std::uint32_t elementCount = 0;
    std::int32_t canvasWidth = 600;
    std::int32_t canvasHeight = 400;
    std::array<Element, kMaximumElements> elements{};
};

enum class ValidationError
{
    None,
    InvalidMagic,
    UnsupportedVersion,
    InvalidByteSize,
    ExcessiveElementCount,
    InvalidCanvas,
    InvalidPlacement,
    InvalidVisual
};

[[nodiscard]] inline ValidationError Validate(const Snapshot& value) noexcept
{
    if (value.magic != kMagic) return ValidationError::InvalidMagic;
    if (value.version != kVersion) return ValidationError::UnsupportedVersion;
    if (value.byteSize != sizeof(Snapshot)) return ValidationError::InvalidByteSize;
    if (value.elementCount > kMaximumElements)
        return ValidationError::ExcessiveElementCount;
    if (value.canvasWidth < 1 || value.canvasWidth > 3840 ||
        value.canvasHeight < 1 || value.canvasHeight > 2160)
        return ValidationError::InvalidCanvas;
    for (std::size_t index = 0; index < value.elementCount; ++index)
    {
        const Element& element = value.elements[index];
        if (!std::isfinite(element.x) || !std::isfinite(element.y) ||
            !std::isfinite(element.width) || !std::isfinite(element.height) ||
            element.width < 32.0 || element.height < 32.0 ||
            element.x < 0.0 || element.y < 0.0 ||
            element.x + element.width > value.canvasWidth ||
            element.y + element.height > value.canvasHeight)
            return ValidationError::InvalidPlacement;
        ChartType type{};
        if (!TryGetSupportedChartType(element.visual.chartType, type) ||
            element.visual.valueCount > kMaximumValues ||
            element.visual.width < 1 || element.visual.height < 1)
            return ValidationError::InvalidVisual;
    }
    return ValidationError::None;
}

[[nodiscard]] inline bool IsDrawable(const Snapshot& value) noexcept
{
    if (Validate(value) != ValidationError::None) return false;
    for (std::size_t index = 0; index < value.elementCount; ++index)
        if (value.elements[index].visible != 0) return true;
    return false;
}
}


// Old Snapshot structure preserved for compatibility with session-side code
static_assert(std::is_standard_layout_v<CompositeTransport::Snapshot>);
static_assert(std::is_trivially_copyable_v<CompositeTransport::Snapshot>);
