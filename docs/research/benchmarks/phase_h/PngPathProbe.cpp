// Local Release harness only. Replace the path picker in the main TU.
// F8's own export uses the real picker in the separate DataWorkspace TU.
#define WIN32_LEAN_AND_MEAN
#include "Workflow/WorkspaceAppearance.h"
#include <windows.h>
#include <commdlg.h>
#include <cwchar>
static BOOL WINAPI SaveTestPath(LPOPENFILENAMEW dialog) {
    if(!dialog||!dialog->lpstrFile)return FALSE;
    if(wcscmp(dialog->lpstrFile,L"chart.png"))return GetSaveFileNameW(dialog);
    static unsigned count=0;
    if(++count>2)return FALSE;
    DWORD n=GetEnvironmentVariableW(count==1?L"BASIC_TEST_MAIN":L"BASIC_TEST_BOARD",
        dialog->lpstrFile,dialog->nMaxFile);
    return n && n<dialog->nMaxFile && GetFileAttributesW(dialog->lpstrFile)==INVALID_FILE_ATTRIBUTES &&
        GetLastError()==ERROR_FILE_NOT_FOUND;
}
#define GetSaveFileNameW SaveTestPath
#include "../../../../src/Standalone/BasicSMain.cpp"
