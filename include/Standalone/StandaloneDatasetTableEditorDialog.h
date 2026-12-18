#pragma once

#include "Application/DatasetRegistry.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <optional>

[[nodiscard]] std::optional<Application::DatasetTableDraft>
ShowStandaloneDatasetTableEditorDialog(HWND owner,
    const Application::DatasetRecord& record,int pasteRow=-1,int pasteColumn=-1,
    bool validateOnRegistryApply=false);
