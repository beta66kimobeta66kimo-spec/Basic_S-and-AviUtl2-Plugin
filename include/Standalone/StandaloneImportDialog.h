#pragma once

#include "DataImportModel.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <optional>
#include <string>

enum class StandaloneImportMode
{
    LegacySingleSeries,
    MainDataset,
    WorkflowDataset
};

enum class StandaloneImportDestination
{
    MainDataset,
    ReplaceSelectedWorkflowDataNode,
    CreateWorkflowDataNode
};

// Standalone Win32 presentation for the existing shared parser/mapping model.
// The dialog owns no dataset semantics and returns a validated ImportDataset;
// cancel returns nullopt and cannot mutate application state.
struct StandaloneImportResult
{
    DataImport::ImportDataset legacy;
    DataModel::TypedDataset dataset;
    DataImport::ImportColumnSelection selection;
    StandaloneImportDestination destination =
        StandaloneImportDestination::MainDataset;
    // Presentation metadata only; the destination still owns DatasetId.
    std::wstring suggestedDisplayName;
};

[[nodiscard]] std::optional<StandaloneImportResult>
ShowStandaloneImportDialog(HWND owner, StandaloneImportMode mode);
