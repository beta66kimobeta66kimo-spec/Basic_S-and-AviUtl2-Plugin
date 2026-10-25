#pragma once

#include "EditorState.h"
#include "ResolvedChartPresentation.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

using StandalonePresentationCandidateCallback = void (*)(const EditorState&,void*);

void ShowStandalonePresentationDialog(HWND owner,const EditorState& initial,
    const DataModel::ResolvedChartPresentation* presentation,
    StandalonePresentationCandidateCallback callback,void* context);
