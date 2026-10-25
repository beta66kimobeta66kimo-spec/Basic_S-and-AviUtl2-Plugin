#pragma once

#include "PiecewiseFunction.h"
#include "RelationSystem.h"

#include <windows.h>
#include <string>

struct FunctionEditorDocument
{
    FunctionInputMode inputMode = FunctionInputMode::Expression;
    std::wstring expression = L"sin(x)";
    PiecewiseFunctionDefinition piecewise;
    Mathematics::RelationSystem relationSystem;
    FunctionOutputRange outputRange;
};

using FunctionEditorApplyCallback = void(*)(const FunctionEditorDocument&, void*);

inline constexpr int kFunctionEditorLocalControlIdBase = 20000;
inline constexpr int kFunctionEditorLocalControlIdEnd = 20200;
inline constexpr UINT kNaturalFunctionEditorChangedMessage = WM_APP + 0x372;

void ShowFunctionEditor(HWND owner, const FunctionEditorDocument& document,
    FunctionEditorApplyCallback callback, void* context);
void SynchronizeFunctionEditor(const FunctionEditorDocument& document);
void RelocalizeFunctionEditor();
void CloseFunctionEditor();
bool IsFunctionEditorOpen() noexcept;

// The Workflow Function page embeds the same natural definition editor used by
// the standalone shell.  The hosted surface owns its draft and HWND children;
// its parent remains responsible for Preview, Analysis, Appearance and commit.
HWND CreateNaturalFunctionEditorSurface(HWND parent,
    const FunctionEditorDocument& document);
void SynchronizeNaturalFunctionEditorSurface(HWND surface,
    const FunctionEditorDocument& document);
bool CollectNaturalFunctionEditorSurface(HWND surface,
    FunctionEditorDocument& document);
int NaturalFunctionEditorSurfacePreferredHeight(HWND surface, int width);
void RelocalizeNaturalFunctionEditorSurface(HWND surface);
