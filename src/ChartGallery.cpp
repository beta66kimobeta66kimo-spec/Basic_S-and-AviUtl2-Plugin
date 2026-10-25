#include "ChartGallery.h"

#include "DatasetChartRecommendation.h"

#include <algorithm>
#include <array>
#include <cwctype>

namespace ChartGallery
{
namespace
{
constexpr std::array<DataRole, 1> kNumeric{DataRole::NumericObservation};
constexpr std::array<DataRole, 2> kXY{DataRole::IndependentVariable,
    DataRole::NumericObservation};
constexpr std::array<DataRole, 1> kCategory{DataRole::Category};
constexpr std::array<DataRole, 1> kGroup{DataRole::Group};
constexpr std::array<DataRole, 1> kMatrix{DataRole::Matrix};
constexpr std::array<DataRole, 0> kNone{};

constexpr CategoryMask C(Category a) noexcept { return Mask(a); }
constexpr CategoryMask C(Category a, Category b) noexcept
{ return Mask(a) | Mask(b); }
constexpr CategoryMask C(Category a, Category b, Category c) noexcept
{ return Mask(a) | Mask(b) | Mask(c); }

constexpr std::array<Descriptor, 14> kDescriptors{{
    {ChartType::Bar,0,"bar",L"Bar Chart",L"\u9577\u689d\u5716",
        L"Compare numeric values across ordered categories.",
        L"\u6bd4\u8f03\u5404\u985e\u5225\u7684\u6578\u503c\u3002",
        C(Category::Comparison),kNumeric,kCategory,L"",L""},
    {ChartType::Line,0,"line",L"Line Chart",L"\u6298\u7dda\u5716",
        L"Show change across an ordered or continuous dimension.",
        L"\u986f\u793a\u6709\u5e8f\u6216\u9023\u7e8c\u7dad\u5ea6\u4e0a\u7684\u8b8a\u5316\u3002",
        C(Category::Trend),kXY,kGroup,L"",L""},
    {ChartType::Scatter,0,"scatter",L"Scatter Plot",L"\u6563\u4f48\u5716",
        L"Inspect the relationship between two numeric variables.",
        L"\u89c0\u5bdf\u5169\u500b\u6578\u503c\u8b8a\u6578\u7684\u95dc\u4fc2\u3002",
        C(Category::Relationship,Category::StatisticalAnalysis),kXY,kGroup,
        L"Correlation / regression overlays",L""},
    {ChartType::Polar,0,"pie",L"Pie Chart",L"\u5713\u9905\u5716",
        L"Show part-to-whole composition for non-negative values.",
        L"\u5448\u73fe\u975e\u8ca0\u6578\u503c\u7684\u90e8\u5206\u8207\u6574\u9ad4\u3002",
        C(Category::Composition),kNumeric,kCategory,L"",L"Negative values are unsupported."},
    {ChartType::Polar,1,"rose",L"Rose Chart",L"\u73ab\u7470\u5716",
        L"Compare magnitudes using radial sectors.",
        L"\u4f7f\u7528\u5f91\u5411\u6247\u5f62\u6bd4\u8f03\u6578\u503c\u3002",
        C(Category::Comparison,Category::Composition),kNumeric,kCategory,L"",L""},
    {ChartType::BoxPlot,0,"box-plot",L"Box Plot",L"\u7bb1\u578b\u5716",
        L"Summarize observations using quartiles, median, IQR, whiskers and outliers.",
        L"\u4ee5\u56db\u5206\u4f4d\u6578\u3001\u4e2d\u4f4d\u6578\u3001IQR\u3001\u9b0d\u8207\u96e2\u7fa4\u503c\u6458\u8981\u89c0\u6e2c\u503c\u3002",
        C(Category::Distribution,Category::Comparison,
            Category::StatisticalAnalysis),kNumeric,kGroup,
        L"IQR = Q3 - Q1; Tukey fences use k = 1.5 by default.",
        L"Requires raw numeric observations; aggregate means/counts are not substitutes."},
    {ChartType::Heatmap,0,"heatmap",L"Heatmap",L"\u71b1\u5716",
        L"Encode a numeric matrix with color.",L"\u4ee5\u984f\u8272\u7de8\u78bc\u6578\u503c\u77e9\u9663\u3002",
        C(Category::Comparison,Category::Specialized),kMatrix,kNone,L"",L"Requires a valid matrix layout."},
    {ChartType::NormalDistribution,0,"distribution",L"Distribution",L"\u5206\u4f48\u5716",
        L"Present normal or empirical density estimates.",L"\u5448\u73fe\u5e38\u614b\u6216\u7d93\u9a57\u5bc6\u5ea6\u4f30\u8a08\u3002",
        C(Category::Distribution,Category::StatisticalAnalysis),kNumeric,kNone,
        L"Normal model / KDE",L"Degenerate samples fail closed."},
    {ChartType::Area,0,"area",L"Area Chart",L"\u9762\u7a4d\u5716",
        L"Emphasize magnitude over an ordered dimension.",L"\u5f37\u8abf\u6709\u5e8f\u7dad\u5ea6\u4e0a\u7684\u91cf\u503c\u3002",
        C(Category::Trend,Category::Composition),kXY,kGroup,L"",L""},
    {ChartType::StackedArea,0,"stacked-area",L"Stacked Area Chart",L"\u5806\u758a\u9762\u7a4d\u5716",
        L"Show changing composition across an ordered dimension.",L"\u986f\u793a\u7d44\u6210\u96a8\u6709\u5e8f\u7dad\u5ea6\u7684\u8b8a\u5316\u3002",
        C(Category::Trend,Category::Composition),kXY,kGroup,L"",L"Mixed signs use separate positive and negative stacks."},
    {ChartType::Violin,0,"violin",L"Violin Plot",L"\u5c0f\u63d0\u7434\u5716",
        L"Compare empirical density and summary statistics by group.",L"\u6bd4\u8f03\u5404\u7d44\u7d93\u9a57\u5bc6\u5ea6\u8207\u7d71\u8a08\u6458\u8981\u3002",
        C(Category::Distribution,Category::Comparison,
            Category::StatisticalAnalysis),kNumeric,kGroup,L"Kernel density estimate",L"Bandwidth must remain statistically valid."},
    {ChartType::CorrelationMatrix,0,"correlation",L"Correlation Matrix",L"\u76f8\u95dc\u77e9\u9663",
        L"Compare pairwise correlation across numeric variables.",L"\u6bd4\u8f03\u591a\u500b\u6578\u503c\u8b8a\u6578\u7684\u6210\u5c0d\u76f8\u95dc\u3002",
        C(Category::Relationship,Category::StatisticalAnalysis),kNumeric,kNone,L"Correlation",L"Requires at least two usable numeric variables."},
    {ChartType::Residual,0,"residual",L"Residual Plot",L"\u6b98\u5dee\u5716",
        L"Inspect fitted values against regression residuals.",L"\u89c0\u5bdf\u62df\u5408\u503c\u8207\u8ff4\u6b78\u6b98\u5dee\u3002",
        C(Category::Relationship,Category::StatisticalAnalysis),kXY,kNone,L"Regression residuals",L"Requires a valid fitted model."},
    {ChartType::ErrorBar,0,"error-bar",L"Error Bar Chart",L"\u8aa4\u5dee\u689d\u5716",
        L"Show estimates with uncertainty intervals.",L"\u5448\u73fe\u4f30\u8a08\u503c\u8207\u4e0d\u78ba\u5b9a\u5340\u9593\u3002",
        C(Category::Comparison,Category::StatisticalAnalysis),kNumeric,kGroup,L"Uncertainty interval",L"Requires an explicit supported interval source."}
}};

std::wstring Fold(std::wstring_view value)
{
    std::wstring result(value);
    std::transform(result.begin(), result.end(), result.begin(),
        [](wchar_t value) { return static_cast<wchar_t>(std::towlower(value)); });
    return result;
}

bool HasNumeric(const DataModel::TypedDataset& dataset) noexcept
{
    return std::any_of(dataset.columns.begin(), dataset.columns.end(),
        [](const auto& column)
        { return column.valueType == DataModel::DatasetValueType::Numeric; });
}

std::pair<std::size_t, std::size_t> NumericCounts(
    const DataModel::TypedDataset& dataset,
    const DataModel::DatasetChartMapping* mapping)
{
    std::string id;
    if (mapping) id = mapping->yColumnId;
    auto column = dataset.columns.end();
    if (!id.empty()) column = std::find_if(dataset.columns.begin(),
        dataset.columns.end(), [&](const auto& value) { return value.id == id; });
    if (column == dataset.columns.end()) column = std::find_if(
        dataset.columns.begin(), dataset.columns.end(), [](const auto& value)
        { return value.valueType == DataModel::DatasetValueType::Numeric; });
    if (column == dataset.columns.end()) return {};
    const auto index = static_cast<std::size_t>(std::distance(
        dataset.columns.begin(), column));
    std::size_t usable = 0;
    for (const auto& row : dataset.rows)
        if (index < row.cells.size() && row.cells[index].HasFiniteValue()) ++usable;
    return {usable, dataset.rows.size() - usable};
}
}

std::span<const Descriptor> Descriptors() noexcept { return kDescriptors; }

const Descriptor* Find(ChartType type, int subtype) noexcept
{
    const auto found = std::find_if(kDescriptors.begin(), kDescriptors.end(),
        [&](const Descriptor& descriptor)
        { return descriptor.type == type && descriptor.subtype == subtype; });
    if (found != kDescriptors.end()) return &*found;
    return type == ChartType::Polar ? nullptr : [&]() -> const Descriptor*
    {
        const auto byType = std::find_if(kDescriptors.begin(), kDescriptors.end(),
            [&](const Descriptor& descriptor) { return descriptor.type == type; });
        return byType == kDescriptors.end() ? nullptr : &*byType;
    }();
}

std::vector<const Descriptor*> Filter(std::wstring_view query,
    std::optional<Category> category, bool traditionalChinese)
{
    const auto needle = Fold(query);
    std::vector<const Descriptor*> result;
    for (const auto& descriptor : kDescriptors)
    {
        if (category && (descriptor.categories & Mask(*category)) == 0) continue;
        const std::wstring haystack = Fold(std::wstring(descriptor.englishName) +
            L" " + std::wstring(descriptor.traditionalChineseName) + L" " +
            std::wstring(traditionalChinese ? descriptor.traditionalChineseDescription :
                descriptor.englishDescription));
        if (needle.empty() || haystack.find(needle) != std::wstring::npos)
            result.push_back(&descriptor);
    }
    return result;
}

Compatibility InspectCompatibility(const Descriptor& descriptor,
    const DataModel::TypedDataset* dataset,
    const DataModel::DatasetChartMapping* mapping)
{
    if (!dataset)
        return {CompatibilityStatus::CompatibleWithWarnings,
            L"No TypedDataset is connected; legacy values remain available.",0,0,false,
            CompatibilitySource::Legacy};
    if (!dataset->IsValid())
        return {CompatibilityStatus::Incompatible,L"The Dataset is invalid."};
    if (!HasNumeric(*dataset))
        return {CompatibilityStatus::Incompatible,
            L"No usable numeric observation column is available."};
    if (descriptor.type == ChartType::BoxPlot && mapping &&
        mapping->source == DataModel::DatasetChartSource::GroupedAggregated)
        return {CompatibilityStatus::Incompatible,
            L"Box Plot requires raw observations; grouped aggregates are not a substitute."};
    Compatibility result;
    const auto [usable, excluded] = NumericCounts(*dataset, mapping);
    result.usableObservationCount = usable;
    result.excludedObservationCount = excluded;
    if (mapping)
    {
        result.mappingValid = DataModel::ValidateDatasetChartMapping(
            *dataset, *mapping).IsValid();
    }
    if (usable == 0)
        return {CompatibilityStatus::Incompatible,
            L"The selected numeric column contains no finite observations.",0,
            excluded,result.mappingValid};
    if (descriptor.type == ChartType::CorrelationMatrix)
    {
        const auto numeric = std::count_if(dataset->columns.begin(),
            dataset->columns.end(), [](const auto& column)
            { return column.valueType == DataModel::DatasetValueType::Numeric; });
        if (numeric < 2)
            return {CompatibilityStatus::Incompatible,
                L"Correlation Matrix requires two numeric columns.",usable,
                excluded,result.mappingValid};
    }
    if (descriptor.type == ChartType::BoxPlot && usable < 5)
    {
        result.status = CompatibilityStatus::CompatibleWithWarnings;
        result.summary = L"Compatible, but the selected sample is very small.";
        return result;
    }
    if (excluded > 0 || (mapping && !result.mappingValid))
    {
        result.status = CompatibilityStatus::CompatibleWithWarnings;
        result.summary = !result.mappingValid
            ? L"A compatible mapping must be completed in Dataset Chart Settings."
            : L"Compatible; missing or non-finite observations will be excluded.";
        return result;
    }
    result.status = CompatibilityStatus::Compatible;
    result.summary = L"Compatible with the current Dataset and mapping.";
    return result;
}

ThumbnailKind ThumbnailFor(const Descriptor& descriptor) noexcept
{
    if (descriptor.type == ChartType::Polar)
        return descriptor.subtype == 1 ? ThumbnailKind::Rose : ThumbnailKind::Pie;
    switch (descriptor.type)
    {
    case ChartType::Bar: return ThumbnailKind::Bar;
    case ChartType::Line: return ThumbnailKind::Line;
    case ChartType::Scatter: return ThumbnailKind::Scatter;
    case ChartType::BoxPlot: return ThumbnailKind::BoxPlot;
    case ChartType::Heatmap: return ThumbnailKind::Heatmap;
    case ChartType::NormalDistribution: return ThumbnailKind::Distribution;
    case ChartType::Area: return ThumbnailKind::Area;
    case ChartType::StackedArea: return ThumbnailKind::StackedArea;
    case ChartType::Violin: return ThumbnailKind::Violin;
    case ChartType::CorrelationMatrix: return ThumbnailKind::CorrelationMatrix;
    case ChartType::Residual: return ThumbnailKind::Residual;
    case ChartType::ErrorBar: return ThumbnailKind::ErrorBar;
    default: return ThumbnailKind::Line;
    }
}

std::wstring CategoryName(Category category, bool traditionalChinese)
{
    switch (category)
    {
    case Category::Comparison: return traditionalChinese ? L"\u6bd4\u8f03" : L"Comparison";
    case Category::Trend: return traditionalChinese ? L"\u8da8\u52e2" : L"Trend";
    case Category::Distribution: return traditionalChinese ? L"\u5206\u4f48" : L"Distribution";
    case Category::Relationship: return traditionalChinese ? L"\u95dc\u4fc2" : L"Relationship";
    case Category::Composition: return traditionalChinese ? L"\u7d44\u6210" : L"Composition";
    case Category::StatisticalAnalysis: return traditionalChinese ? L"\u7d71\u8a08\u5206\u6790" : L"Statistical Analysis";
    case Category::Specialized: return traditionalChinese ? L"\u5c08\u9580 / \u5176\u4ed6" : L"Specialized / Other";
    }
    return {};
}
}
