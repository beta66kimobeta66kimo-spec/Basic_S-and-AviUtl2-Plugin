#pragma once

#include "Application/EditorApplicationServices.h"
#include "Standalone/StandaloneDatasetChartUI.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <optional>

// Edits only a transient copy. OK returns a validated candidate; Cancel never
// mutates the document/session authority.
[[nodiscard]] std::optional<Application::EditorStateSession::DatasetChartState>
ShowStandaloneDatasetChartDialog(HWND owner,
    const Application::EditorStateSession::DatasetChartState& current,
    int chartType = 0,
    StandaloneDatasetChartUI::Page initialPage =
        StandaloneDatasetChartUI::Page::Mapping);
