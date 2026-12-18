#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <functional>
#include <string>
namespace Application { class LiveDocumentController; }
namespace Standalone
{
void OpenChartProbe(HWND,Application::LiveDocumentController&,HWND data,HWND study,bool board,std::string card);
HWND CreateStatisticsWorkspace(HWND,Application::LiveDocumentController&,std::function<void()>,std::function<void(std::string)>);
bool TranslateDataWorkspaceMessage(MSG& message);
HWND CreateDataWorkspace(HWND owner,Application::LiveDocumentController& document,
    UINT saveCommand,UINT openCommand,std::function<void()> changed,
    std::function<void(std::string)> manage);
void RefreshDataWorkspace(HWND workspace);
void TransformDataWorkspace(HWND workspace);
bool CanChangeDataWorkspaceProject(HWND workspace);
}
