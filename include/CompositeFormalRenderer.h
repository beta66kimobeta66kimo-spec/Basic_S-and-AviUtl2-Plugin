#pragma once

#include <windows.h>

#include "CompositeSnapshot.h"
#include "filter2.h"

namespace CompositeFormal
{
// Renders an already-decoded immutable v2 snapshot. No Workflow/UI/editor
// state is consulted; Host Progress is the sole shared time input.
[[nodiscard]] bool Render(FILTER_PROC_VIDEO* video,
    const CompositeTransport::Snapshot& snapshot,
    int outputWidth, int outputHeight, float hostProgress);
}
