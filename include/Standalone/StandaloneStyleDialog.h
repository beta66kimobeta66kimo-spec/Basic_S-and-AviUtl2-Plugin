#pragma once

#include "EditorState.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

using StandaloneStyleCandidateCallback = void (*)(const EditorState&, void*);

// Edits the one EditorState candidate and publishes validated snapshots.  The
// caller remains the canonical Apply authority.
void ShowStandaloneStyleDialog(HWND owner, const EditorState& initial,
    StandaloneStyleCandidateCallback callback, void* context);
