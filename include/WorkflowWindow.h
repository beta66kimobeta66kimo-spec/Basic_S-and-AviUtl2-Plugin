#pragma once

#include "Workflow/WorkflowEditorContext.h"
#include "Workflow/WorkflowInstanceState.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

enum class WorkflowWindowEvent
{
    Navigate,
    GraphBindingChanged,
    NodeDeleted,
    OutputDeleted,
    ApplyFormalOutput,
    ClearFormalOutput,
    NodeRenamed
};

using WorkflowNavigateCallback = void (*)(
    WorkflowWindowEvent,
    const Workflow::WorkflowEditorContext&,
    Workflow::WorkflowInstanceStore&, Workflow::WorkflowRuntime&,
    const Workflow::NodeId*, const char*, void*);

void ShowWorkflowWindow(HWND owner, WorkflowNavigateCallback callback,
    void* callbackContext);
void RefreshWorkflowWindowLocalization();
void CloseWorkflowWindow();
bool TryGetWorkflowHostedEditorBounds(const Workflow::NodeId& nodeId,
    Workflow::EditorTarget pageKind, HWND& parent, RECT& bounds) noexcept;
bool OpenOrActivateWorkflowWorkspaceTab(const Workflow::NodeId& nodeId,
    Workflow::EditorTarget pageKind) noexcept;
void InstallWorkflowHostedShortcutForwarding(HWND hostedRoot);
