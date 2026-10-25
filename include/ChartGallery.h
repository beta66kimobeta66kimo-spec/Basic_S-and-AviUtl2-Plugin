#pragma once

#include "ChartType.h"
#include "DatasetChartAdapter.h"
#include "TypedDataset.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace ChartGallery
{
enum class Category : std::uint32_t
{
    Comparison = 1u << 0,
    Trend = 1u << 1,
    Distribution = 1u << 2,
    Relationship = 1u << 3,
    Composition = 1u << 4,
    StatisticalAnalysis = 1u << 5,
    Specialized = 1u << 6
};

using CategoryMask = std::uint32_t;

[[nodiscard]] constexpr CategoryMask Mask(Category value) noexcept
{ return static_cast<CategoryMask>(value); }

enum class DataRole : std::uint8_t
{
    NumericObservation,
    IndependentVariable,
    Category,
    Group,
    Matrix
};

struct Descriptor
{
    ChartType type = ChartType::Bar;
    // Polar currently has two mature configurations.  The stable ChartType is
    // still authoritative; subtype only preserves the existing Pie/Rose UI.
    int subtype = 0;
    std::string_view stableId;
    std::wstring_view englishName;
    std::wstring_view traditionalChineseName;
    std::wstring_view englishDescription;
    std::wstring_view traditionalChineseDescription;
    CategoryMask categories = 0;
    std::span<const DataRole> requiredRoles;
    std::span<const DataRole> optionalRoles;
    std::wstring_view statistic;
    std::wstring_view limitation;
    bool thumbnailAvailable = true;
};

enum class CompatibilityStatus : std::uint8_t
{
    Compatible,
    CompatibleWithWarnings,
    Incompatible
};

enum class CompatibilitySource : std::uint8_t
{
    Legacy,
    TypedDataset
};

enum class ThumbnailKind : std::uint8_t
{
    Bar, Line, Scatter, Pie, Rose, BoxPlot, Heatmap, Distribution,
    Area, StackedArea, Violin, CorrelationMatrix, Residual, ErrorBar
};

struct Compatibility
{
    CompatibilityStatus status = CompatibilityStatus::CompatibleWithWarnings;
    std::wstring summary;
    std::size_t usableObservationCount = 0;
    std::size_t excludedObservationCount = 0;
    bool mappingValid = false;
    CompatibilitySource source = CompatibilitySource::TypedDataset;
};

[[nodiscard]] std::span<const Descriptor> Descriptors() noexcept;
[[nodiscard]] const Descriptor* Find(ChartType type, int subtype = 0) noexcept;
[[nodiscard]] std::vector<const Descriptor*> Filter(std::wstring_view query,
    std::optional<Category> category, bool traditionalChinese);
[[nodiscard]] Compatibility InspectCompatibility(const Descriptor& descriptor,
    const DataModel::TypedDataset* dataset,
    const DataModel::DatasetChartMapping* mapping);
[[nodiscard]] ThumbnailKind ThumbnailFor(const Descriptor& descriptor) noexcept;
[[nodiscard]] std::wstring CategoryName(Category category,
    bool traditionalChinese);
}
