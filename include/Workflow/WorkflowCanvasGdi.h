#pragma once

#include "WorkflowCanvasScene.h"

#include <windows.h>

namespace Workflow
{
void DrawWorkflowSceneGdi(HDC dc, const WorkflowScene& scene) noexcept;
}
