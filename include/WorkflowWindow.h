#pragma once

#include "Workflow/WorkflowEditorContext.h"
#include "Workflow/WorkflowInstanceState.h"
#include "Workflow/WorkflowCanvasModel.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace Workflow { class WorkflowPresentationHistory; }

enum class WorkflowWindowEvent
{
    Navigate,
    GraphBindingChanged,
    NodeDeleted,
    OutputDeleted,
    ApplyFormalOutput,
    ClearFormalOutput,
    NodeRenamed,
    PersistentPresentationChanged,
    HistoryRestored
};

using WorkflowNavigateCallback = void (*)(
    WorkflowWindowEvent,
    const Workflow::WorkflowEditorContext&,
    Workflow::WorkflowInstanceStore&, Workflow::WorkflowRuntime&,
    const Workflow::NodeId*, const char*, void*);
using WorkflowHistoryCommandCallback = bool (*)(bool redo, void*);

void ShowWorkflowWindow(HWND owner, WorkflowNavigateCallback callback,
    void* callbackContext);
HWND ShowWorkflowWindow(HWND owner, Workflow::WorkflowCanvasModel& model,
    WorkflowNavigateCallback callback, void* callbackContext,
    Workflow::WorkflowPresentationHistory* externalHistory = nullptr,
    WorkflowHistoryCommandCallback historyCommand = nullptr,
    void* historyContext = nullptr, UINT dockCloseCommand = 0);
void RefreshWorkflowWindowLocalization();
void CloseWorkflowWindow();
bool TryGetWorkflowHostedEditorBounds(const Workflow::NodeId& nodeId,
    Workflow::EditorTarget pageKind, HWND& parent, RECT& bounds) noexcept;
bool OpenOrActivateWorkflowWorkspaceTab(const Workflow::NodeId& nodeId,
    Workflow::EditorTarget pageKind) noexcept;
void InstallWorkflowHostedShortcutForwarding(HWND hostedRoot);
// Binds mutations initiated by hosted editor pages to the one canonical
// Workflow history owned by the active Workflow window.
bool BeginWorkflowHostedMutation(const char* label) noexcept;
bool CommitWorkflowHostedMutation() noexcept;
void CancelWorkflowHostedMutation() noexcept;
bool RecordWorkflowHostedMutation(const char* label) noexcept;

// Route menu commands through the same reconciliation as keyboard shortcuts.
void RouteEmbeddedWorkflowHistory(HWND page, bool redo);
