#pragma once

#include "Workflow/WorkflowEditorContext.h"
#include "Workflow/WorkflowInstanceState.h"
#include "Workflow/WorkflowRuntime.h"

#include <windows.h>
#include <string_view>

inline constexpr int kMatrixEditorLocalControlIdBase = 23000;
inline constexpr int kMatrixEditorLocalControlIdEnd = 23200;

using MatrixEditorCommitCallback = void (*)(const Workflow::NodeId&, void*);

void ShowMatrixEditor(HWND owner,
    const Workflow::WorkflowEditorContext& context,
    Workflow::WorkflowInstanceStore& store, Workflow::WorkflowRuntime& runtime,
    std::wstring_view nodeName,
    MatrixEditorCommitCallback commitCallback = nullptr,
    void* callbackContext = nullptr);
void ShowMatrixEditorHosted(HWND parent, const RECT& bounds,
    const Workflow::WorkflowEditorContext& context,
    Workflow::WorkflowInstanceStore& store, Workflow::WorkflowRuntime& runtime,
    std::wstring_view nodeName,
    MatrixEditorCommitCallback commitCallback = nullptr,
    void* callbackContext = nullptr);
void SetMatrixEditorHostedBounds(const RECT& bounds);
void HideMatrixEditor();
void SynchronizeMatrixEditor();
void RelocalizeMatrixEditor();
void CloseMatrixEditor();
bool IsMatrixEditorOpen() noexcept;
