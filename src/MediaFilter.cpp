//----------------------------------------------------------------------------------
//	?????(?) for AviUtl ExEdit2
//----------------------------------------------------------------------------------

#include <windows.h>
#include <memory>
#include <algorithm>
#include <cwchar>
#include "filter2.h"
#include "PluginInfo.h"
#include "FilterItems.h"
#include "OpenEditorProtocol.h"
#include "FrameProcessor.h"
#include "AviUtlRenderBackend.h"

bool func_proc_video(FILTER_PROC_VIDEO* video);

namespace
{
struct EditorWindowSearch
{
    HWND window = nullptr;
    DWORD processId = GetCurrentProcessId();
};

BOOL CALLBACK FindEditorWindow(HWND window, LPARAM parameter)
{
    auto& search = *reinterpret_cast<EditorWindowSearch*>(parameter);
    DWORD processId = 0;
    GetWindowThreadProcessId(window, &processId);
    if (processId != search.processId) return TRUE;

    wchar_t className[64]{};
    GetClassNameW(window, className, static_cast<int>(std::size(className)));
    if (wcscmp(className, kDataVisualizationEditorWindowClass) == 0 &&
        GetPropW(window, kDataVisualizationEditorWindowMarker) != nullptr)
    {
        search.window = window;
        return FALSE;
    }
    return TRUE;
}

BOOL CALLBACK FindEditorWindowInProcess(HWND window, LPARAM parameter)
{
    auto& search = *reinterpret_cast<EditorWindowSearch*>(parameter);
    if (!FindEditorWindow(window, parameter)) return FALSE;
    EnumChildWindows(window, FindEditorWindow, parameter);
    return search.window == nullptr;
}

void LogOpenEditorFailure()
{
    OutputDebugStringW(L"[DataVisualization] Open Editor target not found.\n");
}
}

void OpenDataVisualizationEditor(EDIT_SECTION* edit)
{
    (void)edit;
    const UINT message = RegisterWindowMessageW(kDataVisualizationOpenEditorMessage);
    if (message == 0)
    {
        LogOpenEditorFailure();
        return;
    }

    EditorWindowSearch search;
    EnumWindows(FindEditorWindowInProcess, reinterpret_cast<LPARAM>(&search));
    if (search.window == nullptr || !IsWindow(search.window) ||
        !PostMessageW(search.window, message, 0, 0))
    {
        LogOpenEditorFailure();
    }
}


//---------------------------------------------------------------------
//	??
//---------------------------------------------------------------------

//---------------------------------------------------------------------
//	???
//---------------------------------------------------------------------
FILTER_PLUGIN_TABLE filter_plugin_table = {
    FILTER_PLUGIN_TABLE::FLAG_VIDEO |
    FILTER_PLUGIN_TABLE::FLAG_INPUT,

    PluginInfo::Name,
    PluginInfo::Label,
    PluginInfo::Description,

    FilterItems::ItemList,

    func_proc_video,
    nullptr
};
//---------------------------------------------------------------------
//	??DLL?? ()
//---------------------------------------------------------------------
EXTERN_C __declspec(dllexport) bool InitializePlugin(DWORD version) { // version???
	return true;
}

//---------------------------------------------------------------------
//	??DLL? ()
//---------------------------------------------------------------------
EXTERN_C __declspec(dllexport) void UninitializePlugin() {
    AviUtlRenderBackend::ClearDevicePipelineCache();
}

//---------------------------------------------------------------------
//	???
//---------------------------------------------------------------------
EXTERN_C __declspec(dllexport) FILTER_PLUGIN_TABLE* GetFilterPluginTable(void) {
	return &filter_plugin_table;
}

//---------------------------------------------------------------------
// Video processing callback
//---------------------------------------------------------------------
bool func_proc_video(FILTER_PROC_VIDEO* video)
{
    FrameProcessor processor;
    return processor.Process(video);
}

