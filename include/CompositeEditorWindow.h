#pragma once

#include "Workflow/WorkflowEditorContext.h"
#include "Workflow/WorkflowInstanceState.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

enum class CompositeEditorEvent
{
    Changed,
    EditVisual
};

using CompositeEditorCallback = void (*)(CompositeEditorEvent,
    const Workflow::NodeId&, void*);
using CompositePreviewCallback = bool (*)(HDC, const RECT&,
    const Workflow::NodeId&, Workflow::WorkflowInstanceStore&,
    Workflow::WorkflowRuntime&, int logicalWidth, int logicalHeight,
    double backgroundOpacity, void*);

void ShowCompositeEditor(HWND owner,
    const Workflow::WorkflowEditorContext& context,
    Workflow::WorkflowInstanceStore& store, Workflow::WorkflowRuntime& runtime,
    CompositeEditorCallback callback, CompositePreviewCallback preview,
    void* callbackContext);
void ShowCompositeEditorHosted(HWND parent, const RECT& bounds,
    const Workflow::WorkflowEditorContext& context,
    Workflow::WorkflowInstanceStore& store, Workflow::WorkflowRuntime& runtime,
    CompositeEditorCallback callback, CompositePreviewCallback preview,
    void* callbackContext);
void SetCompositeEditorHostedBounds(const RECT& bounds);
void HideCompositeEditor();
void RefreshCompositeEditorLocalization();
void SynchronizeCompositeEditor();
void CloseCompositeEditor();
