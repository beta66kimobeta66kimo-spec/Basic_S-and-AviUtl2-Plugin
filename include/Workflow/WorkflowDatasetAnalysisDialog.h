#pragma once

#include "Workflow/DatasetAnalysisWorkflowNode.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <optional>

namespace Workflow
{
// Both dialogs edit transient candidates only.  The caller remains the sole
// authority that may commit the returned state through WorkflowCanvasModel.
[[nodiscard]] std::optional<DataModel::TransformationPipeline>
ShowWorkflowDatasetTransformationDialog(HWND owner,
    const DataModel::TypedDataset& input,
    const DataModel::TransformationPipeline& current,
    const DataModel::TypedDataset* secondaryInput = nullptr,
    std::optional<DataModel::TransformationStepKind> initialKind = std::nullopt);

[[nodiscard]] std::optional<DatasetStatisticsNodeState>
ShowWorkflowDatasetStatisticsDialog(HWND owner,
    const DataModel::TypedDataset& input,
    const DatasetStatisticsNodeState& current);
}
