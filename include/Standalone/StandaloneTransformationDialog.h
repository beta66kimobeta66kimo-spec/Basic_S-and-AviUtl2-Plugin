#pragma once

#include "Application/DatasetRegistry.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <optional>

// Edits a transient transformation definition.  The supplied registry is
// read-only; the caller remains the sole authority that may commit the
// returned pipeline to the live document.
[[nodiscard]] std::optional<DataModel::TransformationPipeline>
ShowStandaloneTransformationDialog(HWND owner,
    const Application::DatasetRegistry& registry);
