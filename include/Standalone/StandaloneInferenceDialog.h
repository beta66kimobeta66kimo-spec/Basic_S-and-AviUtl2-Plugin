#pragma once

#include "Application/EditorApplicationServices.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

// Runs a read-only inferential analysis session against the current Dataset
// candidate. The dialog never commits EditorState, Dataset state, or history;
// its report is a derived consumer of the candidate selected by the caller.
void ShowStandaloneInferenceDialog(HWND owner,
    const Application::EditorStateSession& session);
