// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>
#include <functional>
#include <memory>
#include <cstdint>
struct HWND__;
namespace Application {struct DatasetRecord;class DatasetRegistry;class LiveDocumentController;}
namespace Scientific3D {
bool SupportsDataset(const Application::DatasetRecord& record);
inline constexpr int MenuId=40982;
inline constexpr int NumericalMenu=40983;
inline constexpr int MotionMenu=40987;
inline constexpr int RestoreMenu=40988;
inline constexpr int StackMenu=40990;
inline constexpr int MaskMenu=40991;
inline constexpr int EmptySceneMenu=40989;
inline constexpr int GeometryMenu=40984;
inline constexpr int ConstructMenu=40985;
inline constexpr int OrthogonalMenu=40986;
bool OpenGeometry(HWND__*,Application::LiveDocumentController&,const Application::DatasetRegistry&,bool,std::string&,const struct Study*,const struct Simulation&,struct Locate&,bool);
inline constexpr int FinishModel=40967;
HWND__* ModelPage();
HWND__* MountModel(HWND__*,Application::LiveDocumentController&,const Application::DatasetRegistry&,bool,const Simulation&);
bool LeaveModel(Simulation&,uint64_t&,bool discard=false);
void DisposeModel();
void ReleaseDevice() noexcept;
struct Settings;
struct Locate {std::string source;uint64_t revision{},row{};bool motion=false;int nextTool{};std::shared_ptr<struct RegionOutput> region;bool reuse{},statistics{},emptyScene{},mask{};};
struct FieldLink {
    std::string source;
    std::function<std::string()> presented;
    std::function<void(bool)> play;
    std::function<bool()> running;
};
inline constexpr int FinishView=40974;
HWND__* Mounted();
void Suspend();
void DisposeView();
bool Finish(Settings&,Locate&,uint64_t);
void Mount(HWND__*,const Application::DatasetRegistry&,bool,const Settings&,uint64_t,
           std::string,std::string,FieldLink,int top);
}
