#pragma once

#include "ChartGallery.h"

#include <optional>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace Standalone
{
enum class GalleryRoute { Chart, ScientificTools, SpatialData, Statistics };
struct ChartGallerySelection
{
    ChartType type = ChartType::Bar;
    int subtype = 0;
};

[[nodiscard]] std::optional<ChartGallerySelection> ShowChartGallery(
    HWND owner, ChartGallerySelection current,
    const DataModel::TypedDataset* dataset,
    const DataModel::DatasetChartMapping* mapping,
    bool traditionalChinese, GalleryRoute* route=nullptr) noexcept;
}
