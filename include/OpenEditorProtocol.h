#pragma once

#include <windows.h>

// Private, process-local protocol between DataVisualization.auf2 and the
// DataVisualizationUI.aux2 window client. It contains no localized caption
// and no persistent state.
inline constexpr wchar_t kDataVisualizationEditorWindowClass[] = L"DataVisualizationUIWindowClient";
inline constexpr wchar_t kDataVisualizationEditorWindowMarker[] = L"DataVisualization.EditorWindow.v1";
inline constexpr wchar_t kDataVisualizationOpenEditorMessage[] = L"DataVisualization.OpenEditor.v1";

struct EDIT_SECTION;
void OpenDataVisualizationEditor(EDIT_SECTION* edit);
