#pragma once

#include "PiecewiseFunction.h"

#include <windows.h>
#include <string>

struct FunctionEditorDocument
{
    FunctionInputMode inputMode = FunctionInputMode::Expression;
    std::wstring expression = L"sin(x)";
    PiecewiseFunctionDefinition piecewise;
    FunctionOutputRange outputRange;
};

using FunctionEditorApplyCallback = void(*)(const FunctionEditorDocument&, void*);

inline constexpr int kFunctionEditorLocalControlIdBase = 20000;
inline constexpr int kFunctionEditorLocalControlIdEnd = 20200;

void ShowFunctionEditor(HWND owner, const FunctionEditorDocument& document,
    FunctionEditorApplyCallback callback, void* context);
void SynchronizeFunctionEditor(const FunctionEditorDocument& document);
void RelocalizeFunctionEditor();
void CloseFunctionEditor();
bool IsFunctionEditorOpen() noexcept;
