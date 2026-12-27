#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <functional>
#include <cstdint>
#include <string>
#include <vector>
namespace Application { struct DatasetRecord; class LiveDocumentController; }
namespace Standalone
{
enum class StudyAction { Fit, Compare, Grid, Derivative, Integral, Agreement, Spectrum };
bool AddWorkflowStudy(const Application::DatasetRecord&,StudyAction,const std::string&,const std::string&,bool liveBinding=false);
void OpenChartProbe(HWND,Application::LiveDocumentController&,HWND data,HWND study,bool board,std::string card);
HWND CreateStatisticsWorkspace(HWND,Application::LiveDocumentController&,std::function<void()>,std::function<void(std::string)>);
bool TranslateDataWorkspaceMessage(MSG& message);
HWND CreateDataWorkspace(HWND owner,Application::LiveDocumentController& document,
    UINT saveCommand,UINT openCommand,std::function<void()> changed,
    std::function<void(std::string)> manage);
void RefreshDataWorkspace(HWND workspace);
std::vector<uint32_t> ScientificSnapshotPixels(const Application::DatasetRecord&,int width,int height,double progress=1.);
bool SelectDataSource(HWND,const std::string&,std::uint64_t);
bool LocateStudyRow(HWND,const std::string&,std::uint64_t,std::uint64_t,bool motion=false);
bool SelectStatisticsSource(HWND,const std::string&,std::uint64_t);
bool SelectedStudyRow(HWND,std::string&,std::uint64_t&,std::uint64_t&);
void TransformDataWorkspace(HWND workspace);
bool CanChangeDataWorkspaceProject(HWND workspace);
}
