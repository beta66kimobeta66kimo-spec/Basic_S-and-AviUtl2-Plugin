#pragma once

#include "Application/EditorApplicationServices.h"
#include "DatasetPipelineInspection.h"
#include "Standalone/StandaloneDataOperationsDialog.h"
#include "Standalone/StandaloneDatasetChartUI.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <optional>

namespace StandaloneDataPipelineUI
{
enum class EditorTarget { DatasetImport, DataOperations, DatasetChart };

struct StageEditorNavigation
{
    EditorTarget target = EditorTarget::DatasetImport;
    StandaloneDataOperationsUI::Page operationsPage =
        StandaloneDataOperationsUI::Page::Statistics;
    StandaloneDatasetChartUI::Page chartPage =
        StandaloneDatasetChartUI::Page::Mapping;
};

[[nodiscard]] inline constexpr StageEditorNavigation NavigationFor(
    DataModel::DatasetPipelineStageKind stage) noexcept
{
    using Stage = DataModel::DatasetPipelineStageKind;
    switch (stage)
    {
    case Stage::Original:
        return {EditorTarget::DatasetImport};
    case Stage::Derived:
        return {EditorTarget::DataOperations,
            StandaloneDataOperationsUI::Page::Derived};
    case Stage::Filtered:
        return {EditorTarget::DataOperations,
            StandaloneDataOperationsUI::Page::Filtering};
    case Stage::GroupedAggregated:
        return {EditorTarget::DataOperations,
            StandaloneDataOperationsUI::Page::Grouping};
    case Stage::ChartMapping:
        return {EditorTarget::DatasetChart,
            StandaloneDataOperationsUI::Page::Statistics,
            StandaloneDatasetChartUI::Page::Mapping};
    }
    return {};
}

[[nodiscard]] inline constexpr bool IsTabularExportStage(
    DataModel::DatasetPipelineStageKind stage) noexcept
{
    return stage != DataModel::DatasetPipelineStageKind::ChartMapping;
}
}

// Dedicated, candidate-only pipeline workspace.  It consumes the shared Core
// inspection view and may invoke the existing operation editor; the document
// remains untouched until the outer Main Editor Apply transaction.
[[nodiscard]] std::optional<Application::EditorStateSession::DatasetChartState>
ShowStandaloneDataPipelineDialog(HWND owner,
    const Application::EditorStateSession::DatasetChartState& current);
