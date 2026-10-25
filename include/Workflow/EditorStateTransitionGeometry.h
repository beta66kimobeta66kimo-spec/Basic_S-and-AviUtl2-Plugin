#pragma once

#include "Workflow/CrossVisualTransitionRuntime.h"

#include <optional>

struct EditorState;

namespace Workflow {
[[nodiscard]] std::optional<TransitionGeometryInput>
BuildEditorStateTransitionGeometry(const EditorState& state);
}

