#pragma once

#include "Application/DatasetRegistry.h"

#include <optional>

struct HWND__;
using HWND=HWND__*;

struct StandaloneDatasetManagerResult
{
    Application::DatasetRegistry registry;
    Application::DatasetConsumerBindings bindings;
    bool chartRequested=false;
};

[[nodiscard]] std::optional<StandaloneDatasetManagerResult>
ShowStandaloneDatasetManagerDialog(HWND owner,
    const Application::DatasetRegistry& registry,
    const Application::DatasetConsumerBindings& bindings);
