#define WIN32_LEAN_AND_MEAN
#include "Workflow/WorkspaceAppearance.h"
#include "ShellSurfaces.h"
#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <shlobj.h>
#include <uxtheme.h>
#include <windowsx.h>

// TaskDialogIndirect is exported only by Common Controls v6. Embed the
// activation dependency in BasicS.exe so the loader resolves the correct
// side-by-side assembly before wWinMain/import initialization.
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#include "Chart.h"
#include "PreviewProjection.h"
#include "Application/ResearchPageJob.h"
#include "Application/ResearchAssistant.h"
#include "Application/NonlinearStudy.h"
#include "Standalone/ChatGPTConnection.h"
#include "Application/DataTaskExecutor.h"
#include "DatasetInspection.h"
#include "MultiSeriesChart.h"
#include "ChartRenderer.h"
#include "ColorCodec.h"
#include "Application/EditorApplicationServices.h"
#include "Application/DocumentSession.h"
#include "Application/ProjectSerializer.h"
#include "Application/WorkflowEditorAdapter.h"
#include "Application/RasterImageExport.h"
#include "ImageResource.h"
#include <map>
#include "Application/AnimationFrameExport.h"
#include "Application/ApplicationPreferences.h"
#include "Application/DashboardRenderer.h"
#include "Animation/AnimationRefinement.h"
#include "DataImportModel.h"
#include "DatasetInspection.h"
#include "Application/DashboardPairs.h"
#include "DatasetPipelineInspection.h"
#include "DataViewPresentation.h"
#include "DataViewTransition.h"
#include "DelimitedTextParser.h"
#include "EditorState.h"
#include "EditorStateChartBuilder.h"
#include "PolarRenderer.h"
#include "FunctionEditorWindow.h"
#include "Standalone/StandaloneRenderBackend.h"
#include "Application/ChartProbe.h"
#include "Application/ResearchBoard.h"
#include <set>
#include "DatasetInspection.h"
#include "Standalone/StandaloneSvgRenderBackend.h"
#include "Standalone/StandaloneAnimationCurveUI.h"
#include "Standalone/StandaloneParametricControls.h"
#include "Standalone/StandaloneChartGallery.h"
#include "Standalone/StandaloneImportDialog.h"
#include "Standalone/StandaloneDatasetChartDialog.h"
#include "Standalone/StandaloneDatasetManagerDialog.h"
#include "Standalone/DataWorkspace.h"
#include "Workflow/DataWorkflowNode.h"
#include "Standalone/ScientificView.h"
#include "Application/ResearchSnapshot.h"
#include "Standalone/KineticChart.h"
#include "Application/FieldHistory.h"
#include "Standalone/ScientificRegion.h"
#include "Application/ScientificSettings.h"
#include "Standalone/DatasetManagerPresentation.h"
#include "Standalone/StandaloneDataOperationsDialog.h"
#include "Standalone/StandaloneTransformationDialog.h"
#include "Standalone/StandaloneInferenceDialog.h"
#include "Standalone/StandaloneDashboardMenu.h"
#include "Standalone/StandaloneStyleDialog.h"
#include "Standalone/StandalonePresentationDialog.h"
#include "Standalone/StandaloneWorkspaceUI.h"
#include "Standalone/MindMapWindow.h"
#include "Standalone/WorkflowFrameRenderer.h"
#include "UIStrings.h"
#include "Workflow/WorkflowCanvasPresentation.h"
#include "Workflow/WorkflowWin32Layout.h"
#include "Workflow/WorkflowWorkspaceUI.h"
#include "Workflow/OutputWorkflowNode.h"
#include "Workflow/RelationSamplingWorkflowNode.h"
#include "Workflow/VisualProjectionContextResolver.h"
#include "WorkflowWindow.h"
#include "WorkflowProjectionPageWindow.h"
#include "MatrixEditorWindow.h"
#include "CompositeEditorWindow.h"

#include <algorithm>
#include <any>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace
{
using Workflow::WorkspaceUI::Current::Background;
using Workflow::WorkspaceUI::Current::Panel;
using Workflow::WorkspaceUI::Current::Input;
using Workflow::WorkspaceUI::Current::Border;
using Workflow::WorkspaceUI::Current::Text;
using Workflow::WorkspaceUI::Current::SecondaryText;
using Workflow::WorkspaceUI::Current::DisabledText;
using Workflow::WorkspaceUI::Current::Accent;
using Workflow::WorkspaceUI::Current::Error;
using Workflow::WorkspaceUI::Current::ControlBackground;
using Workflow::WorkspaceUI::Current::Hover;
using Workflow::WorkspaceUI::Current::Pressed;
using Workflow::WorkspaceUI::Current::Selected;

constexpr wchar_t kWindowClass[] = L"BasicSStandaloneWindow";
constexpr wchar_t kCurveClass[] = L"BasicSStandaloneCurveEditor";
enum ControlId
{
    IdNavData = 100, IdNavChart, IdNavAnalysis, IdNavAnimation,
    IdNavPresentation,
    IdChart = 200, IdChartCurrent, IdChangeChart, IdData, IdApply, IdImport,
    IdImportWorkflow, IdGrid,
    IdXAxis, IdYAxis,
    IdXDataMode, IdExplicitX, IdValueMode, IdGridRows, IdGridColumns,
    IdXAxisCustom, IdYAxisCustom, IdChartOption, IdDatasetChartSettings,
    IdDatasetOperations, IdStatisticalInference, IdDatasetManager,
    IdDatasetTransform,
    IdShowXAxisTitle, IdXAxisTitle, IdShowYAxisTitle, IdYAxisTitle,
    IdAxisTitleColorMode, IdAxisTitleColor,
    IdFitEnabled, IdFitModel, IdAnimationEnabled, IdAnimationMode,
    IdFunctionEnabled, IdFunctionEditor,
    IdMeanLine, IdAboveBelow, IdMeanArea, IdSdBand, IdRegression,
    IdResiduals, IdOutliers, IdFitMode, IdFitDegree, IdFitWindow,
    IdCurveEquation, IdCurveRSquared,
    IdProgress, IdBackgroundEnabled, IdBackgroundPath, IdBrowse, IdStatus,
    IdBackgroundFit, IdBackgroundOpacity, IdBackgroundScale, IdBorderThickness,
    IdDataLabel, IdChartLabel, IdXAxisLabel, IdYAxisLabel, IdFitLabel,
    IdAnimationLabel, IdProgressLabel, IdBackgroundLabel,
    IdCurveLabel, IdCurveEditor, IdCurveReset, IdPlay, IdPause, IdStop,
    IdPreviewFpsLabel, IdPreviewFps, IdExportFpsLabel, IdExportFps,
    IdMaskAngleLabel, IdMaskAngle, IdAngleDial, IdAngleEditor,
    IdStaggerLabel, IdStagger,
    IdStaggerOrderLabel, IdStaggerOrder,
    IdDurationLabel, IdDuration, IdXDataModeLabel, IdExplicitXLabel,
    IdValueModeLabel, IdGridRowsLabel, IdGridColumnsLabel,
    IdFitModeLabel, IdFitDegreeLabel, IdFitWindowLabel,
    IdXAxisCustomLabel, IdYAxisCustomLabel, IdChartOptionLabel,
    IdBackgroundFitLabel, IdBackgroundOpacityLabel, IdBackgroundScaleLabel,
    IdBorderThicknessLabel, IdAxisTitleColorModeLabel, IdAxisTitleColorLabel,
    IdLanguageLabel, IdLanguage, IdExportPng, IdStyleEditor, IdWorkflow,
    IdMindMapButton,
    IdDashboard, IdPresentationEditor, IdTimelineToggle,
    IdTimelinePlay, IdTimelinePause, IdTimelineStop, IdTimelineStart,
    IdTimelineLoop, IdTimelineType, IdTimelineEasing,
    IdTimelineClipStart, IdTimelineClipDuration, IdTimelineClipEnabled,
    IdTimelineDuration, IdTimelineTime,
    IdProjectMenuButton
};

enum CommandId
{
    IdProjectNew = 40001,
    IdProjectOpen,
    IdProjectSave,
    IdProjectSaveAs,
    IdMindMap,
    IdEditUndo,
    IdEditRedo,
    IdThemeDark, IdThemeLight, IdDensityComfortable, IdDensityCompact,
    IdMotionNormal, IdMotionReduced, IdMotionDisabled, IdInspectorToggle,
    IdWorkspaceVisualization, IdWorkspaceData,
    IdScientificModels=40995,IdPlotTools=40996,IdPlotSpatial,IdPlotStats,
    IdShellData=40100,IdShellVisualization,IdShellStatistics,IdShellWorkflow,IdShellDashboard,IdShellMindMap,IdShellScientific,
    IdShellModel=40107,IdResearchHelp,IdVisualMenu,IdResults,IdOriginal,IdRecalculate,IdCompatibility,IdReverse,IdLoopChart,IdPingChart,IdModelMenu=40117,IdModelLibrary=40118,IdModelStudio=40119,IdPaperPreview=40120,IdLeaveFlow=40121,IdCompareFit=40122,IdExploreFit=40123
};

struct StandaloneApplication
{
    Application::DocumentSession document;
    Application::EditorStateSession session;
    Application::WorkflowDocumentController workflow{
        Workflow::WorkflowId{"standalone.workflow"}};
    Application::LiveDocumentController liveDocument{
        session, workflow, &document};
    std::optional<Application::EditorStateSession::DatasetChartState>
        datasetCandidate;
    std::optional<Application::DashboardState> dashboardCandidate;
    // Only committed previews may share the base image across workspace switches.
    // Overlay selection never enters that image. A local draft revokes the key.
    std::optional<uint64_t> dashboardSourceRevision;
    void RestoreDashboardCandidate(){
        dashboardCandidate=session.Dashboard();
        dashboardSourceRevision=session.Revision();
    }
    bool CurrentDashboardSource()const{
        return dashboardSourceRevision==session.Revision() &&
            datasetBindingsCandidate.dashboardCards==session.DatasetBindings().dashboardCards;
    }
    Application::DatasetConsumerBindings datasetBindingsCandidate;
    std::string selectedDashboardCard;
    std::vector<std::string> selectedDashboardCards;
    std::string dashboardDragCard;
    POINT dashboardDragOrigin{};
    std::optional<Application::DashboardDividerKind> dashboardResizeDivider;
    std::optional<Application::DashboardState> dashboardResizeStart;
    bool dashboardResizeMoved = false;
    bool timelineExpanded = false;
    Standalone::UIMotion::Value timelineReveal;
    Standalone::UIMotion::Value inspectorReveal;
    bool inspectorExpanded=true;
    Standalone::UIMotion::Value navigationIndicator;
    std::array<HWND,5> pageFocus{};
    RECT timelineRect{}, timelineRowsRect{};
    int timelineScrollPixels = 0;
    enum class TimelineDragKind { None, Move, ResizeStart, ResizeEnd, Seek };
    TimelineDragKind timelineDrag = TimelineDragKind::None;
    POINT timelineDragOrigin{};
    std::optional<Application::DashboardState> timelineDragStart;
    double timelineDragClipStart = 0.0, timelineDragClipDuration = 0.0;
    Application::TemporalPlaybackController playback;
    Application::PreviewVisualOutputSink outputSink;
    Application::PresentationRequestGate presentationGate;
    Application::FramePerformanceProfiler performance;
    Workflow::WorkflowEditorBinding workflowBinding;
    Application::WorkflowEditorAdapter workflowEditor{workflowBinding};
    Application::WorkflowProjectionController workflowProjection;
    StandaloneRenderBackend backend;
    StandaloneInspectorPage page = StandaloneInspectorPage::Data;
    HWND window{};
    std::array<HWND, 5> navigation{};
    HWND chart{}, chartCurrent{}, changeChart{}, data{}, apply{}, importData{},
        importWorkflowDataset{},
        datasetChartSettings{}, datasetOperations{}, statisticalInference{},
        datasetManager{}, datasetTransform{},
        grid{}, xAxis{}, yAxis{},
        xDataMode{}, explicitX{}, valueMode{}, gridRows{}, gridColumns{},
        xAxisCustom{}, yAxisCustom{}, chartOption{}, showXAxisTitle{},
        xAxisTitle{}, showYAxisTitle{}, yAxisTitle{}, axisTitleColorMode{},
        axisTitleColor{},
        fitEnabled{}, fitModel{}, functionEnabled{}, functionEditor{},
        meanLine{}, aboveBelow{}, meanArea{}, sdBand{}, regression{},
        residuals{}, outliers{}, fitMode{}, fitDegree{}, fitWindow{},
        curveEquation{}, curveRSquared{},
        animationEnabled{}, animationMode{}, maskAngle{}, angleDial{},
        angleEditor{}, stagger{},
        staggerOrder{},
        progress{}, curveEditor{}, curveReset{}, play{}, pause{}, stop{},
        duration{}, previewFps{}, exportFps{}, language{}, exportPng{}, styleEditor{}, presentationEditor{},
        workflowButton{},mindMapButton{},
        dashboardButton{},timelineToggle{},timelinePlay{},timelinePause{},
        timelineStop{},timelineStart{},timelineLoop{},timelineType{},
        timelineEasing{},timelineClipStart{},timelineClipDuration{},
        timelineClipEnabled{},timelineDuration{},timelineTime{},
        projectMenuButton{},
        backgroundEnabled{}, backgroundPath{}, backgroundFit{},
        backgroundOpacity{}, backgroundScale{}, borderThickness{}, browse{}, status{};
    HWND modelReport{};
    HWND dataLabel{}, chartLabel{}, xAxisLabel{}, yAxisLabel{}, fitLabel{},
        xDataModeLabel{}, explicitXLabel{}, valueModeLabel{},
        gridRowsLabel{}, gridColumnsLabel{}, xAxisCustomLabel{},
        yAxisCustomLabel{}, chartOptionLabel{}, axisTitleColorModeLabel{},
        axisTitleColorLabel{},
        fitModeLabel{}, fitDegreeLabel{}, fitWindowLabel{},
        animationLabel{}, progressLabel{}, curveLabel{}, durationLabel{},
        maskAngleLabel{}, staggerLabel{}, staggerOrderLabel{}, previewFpsLabel{},
        exportFpsLabel{},
        languageLabel{},
        backgroundLabel{}, backgroundFitLabel{}, backgroundOpacityLabel{},
        backgroundScaleLabel{}, borderThicknessLabel{};
    std::chrono::steady_clock::time_point playbackStartTick{};
    std::chrono::steady_clock::time_point lastPaintTick{};
    bool lastPaintWasActivePlayback = false;
    std::uint64_t rasterProfileFrames = 0;
    std::uint64_t rasterDrawCalls = 0;
    std::uint64_t rasterTriangles = 0;
    std::uint64_t rasterQuads = 0;
    std::uint64_t rasterAxisAlignedOpaqueQuads = 0;
    std::uint64_t rasterRejectedTriangles = 0;
    std::uint64_t rasterTestedPixels = 0;
    std::uint64_t rasterCoveredPixels = 0;
    std::uint64_t rasterBlendedPixels = 0;
    std::uint64_t rasterTranslucentPixels = 0;
    std::uint64_t rasterOpaquePixels = 0;
    bool synchronizingControls = false;
    bool previewChartDirty = true;
    int previewChartWidth = 0;
    int previewChartHeight = 0;
    EditorStateChartBuildResult previewBuild;
    struct DatasetTabItem
    {
        std::string identity;
        std::wstring label;
        RECT bounds{};
    };
    std::vector<DatasetTabItem> datasetTabs;
    int datasetTabScroll = 0;
    std::array<int, 5> inspectorScroll{};
    std::vector<HWND> visibleInspectorControls;
    RECT datasetTabStrip{};
    bool dataViewTransitionActive = false;
    std::chrono::steady_clock::time_point dataViewTransitionStart{};
    DataModel::DatasetChartMapping dataViewTransitionSourceMapping;
    DataModel::DatasetChartMapping dataViewTransitionDestinationMapping;
    std::optional<std::string> queuedDatasetTabIdentity;
    Rendering::RgbaSurface dataViewTransitionSourceSurface;
    Rendering::RgbaSurface dataViewTransitionDestinationSurface;
    bool dataViewTransitionSurfacesReady = false;
    int dataViewTransitionWidth = 0;
    int dataViewTransitionHeight = 0;
    RECT left{}, preview{}, inspector{};
    Application::PreviewFrameRate previewFrameRate=Application::PreviewFrameRate::Fps60;
    Application::PreviewFrameRate exportFrameRate=Application::PreviewFrameRate::Fps30;
} g_app;

HWND g_dataWorkspace{},g_editorFocus{},g_dataFocus{};
HWND g_statsWorkspace{};
bool g_statsMode{};
bool g_dataMode=false;
static Standalone::PreviewProjection previewProjection;
namespace Board {
// Opt-in UI-thread timeline. QPC timestamps share a clock with the native test driver.
struct Trace {
    const char* phase;
    LARGE_INTEGER begin{};
    static HANDLE sink(){
        static HANDLE file=[]{
            wchar_t name[MAX_PATH]{};
            auto n=GetEnvironmentVariableW(L"BASICS_BOARD_TRACE",name,MAX_PATH);
            return n&&n<MAX_PATH?CreateFileW(name,GENERIC_WRITE,FILE_SHARE_READ,nullptr,
                CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr):INVALID_HANDLE_VALUE;
        }();
        return file;
    }
    explicit Trace(const char* name):phase(name){if(sink()!=INVALID_HANDLE_VALUE)QueryPerformanceCounter(&begin);}
    void mark(const char* next,double value=0){
        if(!begin.QuadPart)return;
        LARGE_INTEGER end;QueryPerformanceCounter(&end);
        char line[180];DWORD written;
        auto n=sprintf_s(line,"%lld,%lld,%s,%.5f\n",begin.QuadPart,end.QuadPart,phase,value);
        if(n>0)WriteFile(sink(),line,n,&written,nullptr);
        begin=end;phase=next;
    }
    ~Trace(){if(phase)mark(nullptr);}
};
constexpr UINT_PTR timer=47;
bool preparing=false,interactiveResize=false;
uint64_t previewRevision=0;
struct Slot {
    Application::DatasetId id;
    DataModel::DatasetChartMapping mapping;
    std::optional<DataModel::DatasetFilterSpecification> global,local;
    Standalone::PreviewProjection projection;
    bool visible=false;
};
std::vector<Slot> slots;
void Reset(){
    KillTimer(g_app.window,timer);
    for(auto& slot:slots)slot.projection.reset();
    slots.clear();
}
}
static constexpr UINT_PTR projectionTimer=44;
static bool awaitingProjection=false;
std::array<HWND,7> g_shellModes{};
HWND researchHelp{},visualMenu{},shellTip{};
namespace AssistantPane { HWND panel{}; extern HWND host; int reserve(int,int,int); void clearDocument(); void layout(); void showText(); void open(); }
constexpr int AIStart=40240;
std::array<HWND,3> aiTools{};
std::array<HWND,3> visualShortcuts{};
HWND paperPreview{};
bool paperColors=false;
void LabelPaperPreview(){
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    SetWindowTextW(paperPreview,paperColors?(zh?L"返回深色預覽":L"Dark preview"):(zh?L"輸出配色":L"Output colors"));
}
namespace ResearchNav { inline HWND nav{}; void dismiss(); }
void ShellHint(HWND button,const wchar_t* hint,bool create=false){
    TOOLINFOW ti{sizeof(ti)};
    ti.uFlags=TTF_IDISHWND|TTF_SUBCLASS;
    ti.hwnd=g_app.window;ti.uId=(UINT_PTR)button;ti.lpszText=const_cast<wchar_t*>(hint);
    SendMessageW(shellTip,create?TTM_ADDTOOLW:TTM_UPDATETIPTEXTW,0,(LPARAM)&ti);
}
HWND flowPage{};
std::optional<std::uint64_t> flowPausedPreview;
std::array<HWND,9> flowTools{};
constexpr int flowStart=40140;
// IDs 41xxx belong to the embedded Workflow window. Shell routes never
// imply a graph edit. A zero target documents an unavailable capability.
void ShowStudyModules(HWND owner,HWND page,HWND anchor)
{
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    struct Entry { UINT id; const wchar_t* zh; const wchar_t* en; };
    const Entry catalog[]={
        {1,L"資料來源",L"Sources"},
        {41001,L"資料",L"Data"},{41005,L"矩陣",L"Matrix"},{IdShellData,L"匯入與選取資料",L"Import or select data"},
        {1,L"資料前處理",L"Preparation"},
        {41026,L"資料轉換與合併",L"Transform or join datasets"},
        {1,L"數學運算",L"Mathematics"},
        {41023,L"函數",L"Function"},{41006,L"矩陣運算",L"Matrix operation"},{41025,L"關係採樣",L"Relation sampling"},
        {1,L"統計分析",L"Statistics"},
        {41027,L"資料集單欄摘要",L"Column summary"},{41022,L"圖表統計修飾",L"Chart statistics modifier"},{IdShellStatistics,L"統計工作區",L"Statistics workspace"},
        {1,L"數學建模",L"Modeling"},
        {IdCompareFit,L"配適或比較 → 加入快照",L"Fit or compare → add snapshot"},{IdExploreFit,L"參數掃描 → 加入快照",L"RMSE grid → add snapshot"},
        {1,L"模擬與驗證",L"Simulation and validation"},
        {IdModelStudio,L"建模與模擬",L"Modeling studio"},{0,L"模擬自動執行",L"Simulation node"},
        {1,L"視覺化",L"Visualization"},
        {41002,L"圖表",L"Chart"},{41008,L"熱圖",L"Heatmap"},{41020,L"樣式",L"Style"},{41021,L"動畫",L"Animation"},{41024,L"轉場",L"Transition"},{41014,L"合成",L"Composite"},
        {1,L"研究輸出",L"Research output"},
        {41009,L"正式輸出",L"Output"},{IdResults,L"結果歷史",L"Result history"},{IdShellDashboard,L"儀表板",L"Dashboard"},
        {1,L"AI 研究輔助 · 規劃",L"AI assistance · planned"},
        {0,L"流程生成與方法建議",L"Workflow and method suggestions"}
    };
    auto root=CreatePopupMenu();
    if(!root)return;
    HMENU group=nullptr;
    for(const auto& item:catalog){
        auto label=zh?item.zh:item.en;
        if(item.id==1){
            group=CreatePopupMenu();
            if(!group||!AppendMenuW(root,MF_POPUP,UINT_PTR(group),label)){
                if(group)DestroyMenu(group);
                DestroyMenu(root);return;
            }
        }else{
            std::wstring prefix=!item.id?(zh?L"規劃 · ":L"Planned · "):
                item.id>=41000?(zh?L"新增 · ":L"Add · "):(zh?L"開啟 · ":L"Open · ");
            AppendMenuW(group,item.id?MF_STRING:MF_GRAYED,item.id,(prefix+label).c_str());
        }
    }
    AppendMenuW(root,MF_SEPARATOR,0,nullptr);
    AppendMenuW(root,MF_STRING,41030,zh?L"執行所選節點與下游":L"Run selection and downstream");
    AppendMenuW(root,MF_STRING,41029,zh?L"執行完整流程":L"Run entire graph");
    AppendMenuW(root,MF_STRING|(GetPropW(page,L"StudyWatch")?MF_CHECKED:0),41032,
        zh?L"自動更新所選研究節點（本次檢視）":L"Auto-update selected study (this view)");
    AppendMenuW(root,MF_STRING,41031,zh?L"取消背景執行":L"Cancel background run");
    RECT rect{};GetWindowRect(anchor,&rect);
    auto cmd=Workflow::WorkspaceUI::Native::TrackMenu(root,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTALIGN,
        rect.right,rect.bottom,0,owner,nullptr);
    DestroyMenu(root);
    if(cmd&&page==flowPage&&IsWindowVisible(page))
        SendMessageW(cmd>=41000?page:owner,WM_COMMAND,cmd,0);
}

constexpr int flowRoutes[]{IdShellData,IdCompareFit,IdExploreFit,IdModelStudio,IdModelLibrary,IdResults,IdOriginal,IdRecalculate};
void HideFlowTools(){
    for(auto tool:flowTools)if(tool)ShowWindow(tool,SW_HIDE);
}
void RestoreChartControls(HWND window);
Standalone::UIMotion::Value g_shellIndicator;
bool IsShellModeControl(HWND window)
{return window==AssistantPane::panel||std::find(aiTools.begin(),aiTools.end(),window)!=aiTools.end()||window==ResearchNav::nav||window==researchHelp||std::find(g_shellModes.begin(),g_shellModes.end(),window)!=g_shellModes.end();}
bool g_resumeEditorPlayback=false;
bool g_deferredBoardExit=false;
std::uint64_t g_workspaceEntryRevision=0;
std::vector<HWND> g_editorVisibleControls;
void SwitchWorkspace(bool dataMode,bool statistics=false);

void UpdateDocumentTitle();
void RebuildApplicationMenu();
#ifdef BASIC_S_NATIVE_PROBE
#include "../../docs/research/benchmarks/phase_g/ui_counters.inl"
#else
#define UI_SAMPLE(field)
#endif
void LayoutControls(int width, int height);
void SynchronizeDashboardChromeVisibility();
void PopulateTimelineControls();
bool UpdateTimelineCandidateFromControls();
const Application::DashboardState* PreviewDashboard() noexcept;
const EditorState& CurrentState() noexcept;
const EditorState& PreviewState() noexcept;
const std::optional<Application::EditorStateSession::DatasetChartState>&
PreviewDatasetChart() noexcept;
void SetComboValue(HWND combo, LPARAM value);
int ComboValue(HWND combo, int fallback);
void SetStatus(std::wstring text, bool error);
void UpdateChartOptionPresentation();
void PreviewCurrentPage();
void StandaloneWorkflowNavigate(WorkflowWindowEvent event,
    const Workflow::WorkflowEditorContext& context,
    Workflow::WorkflowInstanceStore& store, Workflow::WorkflowRuntime& runtime,
    const Workflow::NodeId* affectedNode, const char* nodeName, void*);

void MarkDocumentDirty()
{
    // History entries are recorded by the Main/Workflow participant
    // callbacks. This helper is presentation/lifecycle-only for legacy edit
    // sites and must not manufacture a second logical operation.
    g_app.document.MarkCanonicalMutation();
    UpdateDocumentTitle();
}

std::optional<std::size_t> StandaloneChoiceIndex(
    ChartType type, int subtype) noexcept
{
    for (std::size_t index = 0; index < kStandaloneChartChoices.size(); ++index)
        if (kStandaloneChartChoices[index].chartType == static_cast<int>(type) &&
            (type != ChartType::Polar ||
             kStandaloneChartChoices[index].polarStyle == subtype))
            return index;
    return std::nullopt;
}

// Read the fixed result already bound to the preview. Never fit plotted samples.
std::wstring BoundModelReport(){
    const auto& chart=PreviewDatasetChart();
    auto& id=g_app.datasetBindingsCandidate.mainChart;
    if(!chart||!id||chart->filter||chart->grouping||!chart->operations.empty()||
        !KineticChart::matches(chart->dataset,chart->mapping))return {};
    auto& d=chart->dataset;
    int type=KineticChart::kind(d);
    const auto& line=d.lineage.front();
    const bool weighted=line.transformationId.starts_with("Fit.ExponentialWNLS.v1@");
    const bool raw=weighted||line.transformationId.starts_with("Fit.ExponentialNLS.v1@");
    const bool exponential=raw||line.transformationId.starts_with("Fit.ExponentialLogOLS.v1@");
    if(type!=1&&type!=2&&!exponential)return {};
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    auto unavailable=zh?L"結果已變更，請重新計算。":L"Result changed. Recalculate.";
    auto record=g_app.session.Datasets().Resolve(*id);
    if(!record||record->revision!=1||d.rows.empty()||d.columns.size()!=(exponential?8:type==2?12:10))return unavailable;
    auto source=g_app.session.Datasets().Resolve(Application::DatasetId{line.sourceDatasetId});
    auto rev=line.transformationId.find('@')+1;
    auto version=line.transformationId.substr(rev,line.transformationId.find('/',rev)-rev);
    auto widen=[](const std::string& s){
        int n=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0);
        std::wstring out(n,0);if(n)MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),out.data(),n);return out;
    };
    std::wostringstream w;w<<std::setprecision(8);
    w<<(raw?L"y = A exp(r(t − t₀))":exponential?L"ln y = ln A + r(t − t₀)":type==2?L"v = Vmax S / (Km(1+I/Ki)+S)":L"v = Vmax S / (Km+S)")<<L"\r\n";
    if(!source||version!=std::to_string(source->revision)||
        (exponential&&Application::SnapshotHistory::status(g_app.session.Datasets(),*record,
            Application::SnapshotHistory::describe(*record))!=Application::SnapshotHistory::State::Current))
        w<<(zh?L"來源失效或已變更 · 歷史結果":L"Source changed or missing · historical")<<L"\r\n";
    w<<(weighted?(zh?L"加權原尺度 NLS":L"Weighted NLS"):raw?(zh?L"原尺度 NLS":L"Unweighted NLS"):exponential?L"log-OLS":zh?L"原尺度非線性最小平方法":L"Unweighted NLS")<<L"   n = "<<d.rows.size()<<L"\r\n";
    auto& cells=d.rows.front().cells;
    if(cells.size()!=d.columns.size())return unavailable;
    auto item=[&](size_t j){w<<widen(d.columns[j].displayName)<<L" = "<<cells[j].value<<L" "<<widen(d.columns[j].unit.value_or(""))<<L"\r\n";};
    if(exponential)w<<L"A = "<<cells[2].value<<L" "<<widen(d.columns[2].unit.value_or(""))<<L"\r\n";
    if(raw)w<<(zh?L"局部配適 · |r Δt| < 32":L"Local fit · |r Δt| < 32")<<L"\r\n";
    item(4);
    if(!exponential){item(5);if(type==2)item(11);}
    item(exponential?6:7);
    double mae=0;size_t n=0;
    for(auto& row:d.rows){
        if(row.cells.size()!=cells.size()||!std::isfinite(row.cells[3].value))return unavailable;
        mae+=(std::abs(row.cells[3].value)-mae)/++n;
    }
    w<<(weighted?L"Unweighted MAE = ":L"MAE = ")<<mae<<L" "<<widen(d.columns[3].unit.value_or(""))<<L"\r\n";
    if(!exponential)w<<(cells[9].value==1?(zh?L"已收斂":L"Converged"):(zh?L"未收斂":L"Not converged"))<<L" · "<<cells[8].value<<L"\r\n";
    w<<(zh?L"殘差 = 觀測 − 配適":L"Residual = observed − fitted")<<L"\r\n"<<widen(line.sourceDatasetId)<<L" @ "<<widen(version);
    return w.str();
}

bool IsPhaseDiagram(){
    const auto& chart=PreviewDatasetChart();
    auto& id=g_app.datasetBindingsCandidate.mainChart;
    auto record=id?g_app.session.Datasets().Resolve(*id):nullptr;
    return chart&&record&&record->revision==1&&!chart->filter&&!chart->grouping&&chart->operations.empty()
        &&KineticChart::kind(chart->dataset)==3&&KineticChart::matches(chart->dataset,chart->mapping);
}
void UpdateCurrentChartCaption()
{
    const int choice = ComboValue(g_app.chart, 0);
    const std::size_t index = choice >= 0 ? static_cast<std::size_t>(choice) : 0;
    const auto label = index < kStandaloneChartChoices.size()
        ? StandaloneChartChoiceLabel(kStandaloneChartChoices[index]) : L"";
    bool phase=index<kStandaloneChartChoices.size()&&kStandaloneChartChoices[index].chartType==int(ChartType::Line)&&IsPhaseDiagram();
    const auto& current=PreviewDatasetChart();
    if(!phase&&current&&index<kStandaloneChartChoices.size()&&kStandaloneChartChoices[index].chartType==int(ChartType::Line)&&
        KineticChart::matches(current->dataset,current->mapping)&&!current->filter&&!current->grouping&&current->operations.empty()){
        int kind=KineticChart::kind(current->dataset);
        const wchar_t* names[]={L"Series · 級數",L"Signal · 訊號",L"Contour · 等值線",L"Vectors · 向量場",L"STFT · 時頻譜",L"Approximation · 近似",L"Observations · 觀測圖"};
        if(kind>=4&&kind<=10){SetWindowTextW(g_app.chartCurrent,names[kind-4]);return;}
    }
    SetWindowTextW(g_app.chartCurrent,phase?(GetUILanguage()==UILanguage::TraditionalChinese?L"相圖 · T–P":L"Phase diagram"):label.data());
}

void OpenChartGallery()
{
    ChartType type = ChartType::Bar;
    const EditorState& state = PreviewState();
    (void)TryGetSupportedChartType(state.chartType, type);
    const auto& datasetState = PreviewDatasetChart();
    auto route=Standalone::GalleryRoute::Chart;
    auto revision=g_app.liveDocument.Revision();
    const auto selection = Standalone::ShowChartGallery(g_app.window,
        {type,state.polarStyle},datasetState ? &datasetState->dataset : nullptr,
        datasetState ? &datasetState->mapping : nullptr,
        GetUILanguage() == UILanguage::TraditionalChinese,&route);
    if(route!=Standalone::GalleryRoute::Chart){
        if(revision!=g_app.liveDocument.Revision()){SetStatus(L"Dataset changed. Reopen the gallery.",true);return;}
        SendMessageW(g_app.window,WM_COMMAND,route==Standalone::GalleryRoute::SpatialData?IdPlotSpatial:
            route==Standalone::GalleryRoute::Statistics?IdPlotStats:IdPlotTools,0);
        return;
    }
    if (!selection) return;
    const auto index = StandaloneChoiceIndex(selection->type, selection->subtype);
    if (!index)
    {
        SetStatus(L"The selected chart has no Standalone editor mapping.", true);
        return;
    }
    SetComboValue(g_app.chart, static_cast<LPARAM>(*index));
    UpdateCurrentChartCaption();
    UpdateChartOptionPresentation();
    PreviewCurrentPage();
}

const EditorState& CurrentState() noexcept
{
    return g_app.session.State();
}

const EditorState& PreviewState() noexcept
{
    if (const EditorState* state = g_app.outputSink.Current()) return *state;
    return CurrentState();
}

const std::optional<Application::EditorStateSession::DatasetChartState>&
PreviewDatasetChart() noexcept
{
    return g_app.datasetCandidate ? g_app.datasetCandidate :
        g_app.session.DatasetChart();
}

std::optional<DataModel::ResolvedChartPresentation>
ResolveStandaloneDatasetPresentation(std::wstring* diagnostic=nullptr)
{
    const auto& state = PreviewDatasetChart();
    if (!state) return std::nullopt;
    UI_SAMPLE(projection);
    auto result = DataModel::ResolveDatasetChartView(
        state->dataset, state->filter, state->grouping, state->operations,
        state->mapping, state->dataset.sourceId);
    if(!result.IsReady())
    {
        if(diagnostic)*diagnostic=std::wstring(result.diagnostic.begin(),
            result.diagnostic.end());
        return std::nullopt;
    }
    return result;
}

bool BuildStandaloneDatasetTabs()
{
    g_app.datasetTabs.clear();
    const auto& state = PreviewDatasetChart();
    if (!state || state->mapping.parallelPresentationMode !=
            DataModel::DatasetParallelPresentationMode::Tabbed ||
        Workflow::ResolveFormalOutput(
            g_app.workflow.Model().Runtime().Graph()).IsResolved()) return false;
    if (state->mapping.tabType == DataModel::DatasetTabType::DataView)
    {
        const auto analysis = DataModel::ResolveAnalysisData(state->dataset,
            state->filter, state->grouping, state->operations,
            state->mapping.source);
        if (!analysis.IsReady()) return false;
        const auto views = DataModel::ResolveDataViewPartitions(
            analysis.dataset, state->mapping);
        if (!views.IsReady()) return false;
        for (const auto& view : views.partitions)
            g_app.datasetTabs.push_back({view.stableIdentity,
                Utf8AxisLabel(view.displayLabel), {}});
    }
    else
    {
        auto resolved = DataModel::ResolveDatasetChartView(state->dataset,
            state->filter, state->grouping, state->operations, state->mapping,
            state->dataset.sourceId);
        if (!resolved.IsReady()) return false;
        for (const auto& series : resolved.series)
            g_app.datasetTabs.push_back({series.stableSeriesIdentity,
                Utf8AxisLabel(series.displayName), {}});
    }
    g_app.datasetTabScroll = (std::clamp)(g_app.datasetTabScroll, 0,
        (std::max)(0, static_cast<int>(g_app.datasetTabs.size()) - 1));
    return !g_app.datasetTabs.empty();
}

std::string ActiveStandaloneDatasetTabIdentity()
{
    const auto& state = PreviewDatasetChart();
    if (!state) return {};
    std::string identity = state->mapping.tabType == DataModel::DatasetTabType::DataView
        ? state->mapping.activeDataViewIdentity
        : state->mapping.activeSeriesIdentity;
    if (identity.empty() && !g_app.datasetTabs.empty())
        identity = g_app.datasetTabs.front().identity;
    return identity;
}

void RequestPreviewPresentation(bool chartAssemblyChanged)
{
    g_app.previewChartDirty = g_app.previewChartDirty || chartAssemblyChanged;
    const bool requested = g_app.presentationGate.Request();
    g_app.performance.RecordPresentationRequest(!requested);
    if (g_app.window && requested)
        InvalidateRect(g_app.window, &g_app.preview, FALSE);
}

bool SelectStandaloneDatasetTab(std::string identity)
{
    if (g_app.dataViewTransitionActive)
    {
        g_app.queuedDatasetTabIdentity = std::move(identity);
        return true;
    }
    const auto& current = PreviewDatasetChart();
    if (!current) return false;
    auto destination = *current;
    const auto sourceMapping = destination.mapping;
    std::string* active = destination.mapping.tabType ==
        DataModel::DatasetTabType::DataView
        ? &destination.mapping.activeDataViewIdentity
        : &destination.mapping.activeSeriesIdentity;
    if (*active == identity) return true;
    *active = std::move(identity);
    if (!DataModel::ResolveDatasetChartView(destination.dataset,
            destination.filter, destination.grouping, destination.operations,
            destination.mapping, destination.dataset.sourceId).IsReady())
        return false;
    const bool unappliedCandidate = g_app.datasetCandidate !=
        g_app.session.DatasetChart();
    if (unappliedCandidate)
        g_app.datasetCandidate = destination;
    else
    {
        const auto commit = g_app.session.CommitDocument(g_app.session.State(),
            destination);
        if (!commit.Applied()) return false;
        g_app.datasetCandidate = g_app.session.DatasetChart();
        g_app.outputSink.Present(CurrentState());
        MarkDocumentDirty();
    }
    g_app.dataViewTransitionSourceMapping = sourceMapping;
    g_app.dataViewTransitionDestinationMapping = destination.mapping;
    g_app.dataViewTransitionSurfacesReady = false;
    g_app.dataViewTransitionStart = std::chrono::steady_clock::now();
    g_app.dataViewTransitionActive = destination.mapping.
        dataViewTransitionEffect != DataModel::DatasetViewTransitionEffect::None &&
        destination.mapping.dataViewTransitionDurationMilliseconds > 0;
    if (g_app.dataViewTransitionActive)
        SetTimer(g_app.window, 2, 8, nullptr);
    g_app.previewChartDirty = true;
    RequestPreviewPresentation(true);
    InvalidateRect(g_app.window, &g_app.datasetTabStrip, FALSE);
    return true;
}

void AdvanceStandaloneDatasetTabTransition()
{
    if(g_dataMode){KillTimer(g_app.window,2);return;}
    if (!g_app.dataViewTransitionActive)
    { KillTimer(g_app.window, 2); return; }
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - g_app.dataViewTransitionStart).count();
    RequestPreviewPresentation(false);
    if (elapsed < static_cast<long long>(g_app.dataViewTransitionDestinationMapping.
            dataViewTransitionDurationMilliseconds)) return;
    g_app.dataViewTransitionActive = false;
    KillTimer(g_app.window, 2);
    g_app.dataViewTransitionSurfacesReady = false;
    g_app.previewChartDirty = true;
    RequestPreviewPresentation(true);
    if (g_app.queuedDatasetTabIdentity)
    {
        auto queued = std::move(*g_app.queuedDatasetTabIdentity);
        g_app.queuedDatasetTabIdentity.reset();
        (void)SelectStandaloneDatasetTab(std::move(queued));
    }
}

bool PresentPreviewCandidate(const EditorState& candidate,
    bool chartAssemblyChanged = true)
{
    const auto start = std::chrono::steady_clock::now();
    if (!g_app.outputSink.Present(candidate))
    {
        g_app.performance.Record(Application::FramePhase::Candidate,
            std::chrono::steady_clock::now() - start);
        return false;
    }
    g_app.performance.Record(Application::FramePhase::Candidate,
        std::chrono::steady_clock::now() - start);
    RequestPreviewPresentation(chartAssemblyChanged);
    return true;
}

bool CommitCandidate(EditorState candidate, std::wstring* error = nullptr)
{
    auto result = g_app.session.CommitDocument(std::move(candidate),
        g_app.datasetCandidate, g_app.dashboardCandidate,
        g_app.session.Datasets(), g_app.datasetBindingsCandidate);
    if (!result.Applied())
    {
        if (error) *error = std::move(result.error);
        return false;
    }
    g_app.datasetCandidate = g_app.session.DatasetChart();
    g_app.RestoreDashboardCandidate();
    g_app.datasetBindingsCandidate = g_app.session.DatasetBindings();
    SynchronizeDashboardChromeVisibility();
    g_app.outputSink.Present(CurrentState());
    g_app.previewChartDirty = true;
    MarkDocumentDirty();
    return true;
}

int Scale(int value) noexcept
{
    return Workflow::WorkspaceUI::Scale(value,
        g_app.window ? static_cast<int>(GetDpiForWindow(g_app.window)) : 96);
}

HWND AddControl(const wchar_t* kind, const wchar_t* text, DWORD style, int id)
{
    HWND control = CreateWindowExW(0, kind, text,
        WS_CHILD | WS_VISIBLE | style, 0, 0, 1, 1, g_app.window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    if (control)
    {
        Workflow::WorkspaceUI::Native::ApplyControl(control);
        const bool button = _wcsicmp(kind, L"BUTTON") == 0;
        const bool semanticCheckbox = button &&
            (style & BS_TYPEMASK) == BS_AUTOCHECKBOX;
        const bool ownerDraw = button && (style & BS_TYPEMASK) == BS_OWNERDRAW;
        if (ShouldDisableSystemButtonTheme(semanticCheckbox, ownerDraw))
            SetWindowTheme(control, L"", L"");
    }
    return control;
}

HWND AddLabel(const wchar_t* text, int id)
{
    return AddControl(L"STATIC", text, SS_LEFT, id);
}

void AddComboItem(HWND combo, std::wstring_view text, LPARAM value)
{
    std::wstring owned(text);
    const LRESULT index = SendMessageW(combo, CB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(owned.c_str()));
    if (index >= 0) SendMessageW(combo, CB_SETITEMDATA, index, value);
}

void SetComboValue(HWND combo, LPARAM value)
{
    const int count = static_cast<int>(SendMessageW(combo, CB_GETCOUNT, 0, 0));
    for (int index = 0; index < count; ++index)
        if (SendMessageW(combo, CB_GETITEMDATA, index, 0) == value)
        { SendMessageW(combo, CB_SETCURSEL, index, 0); return; }
}

int ComboValue(HWND combo, int fallback)
{
    const LRESULT index = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (index < 0) return fallback;
    const LRESULT value = SendMessageW(combo, CB_GETITEMDATA, index, 0);
    return value == CB_ERR ? fallback : static_cast<int>(value);
}

void SetStatus(std::wstring text, bool error = false);
void UpdateChartOptionPresentation();
void UpdateContext();
enum class StillExportTarget{MainChart,SelectedDashboardCard,
    SelectedDashboardCards,EntireDashboard};
void ExportPreviewPng(StillExportTarget target);
void ExportPreviewSvg(StillExportTarget target);

void ResetLocalizedCombo(HWND combo,
    std::initializer_list<std::pair<UIStringKey, int>> items, int selected)
{
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    for (const auto& [key, value] : items)
        AddComboItem(combo, GetString(key), value);
    SetComboValue(combo, selected);
}

void PopulateStandaloneAnimationModes()
{
    ChartType type=ChartType::Bar;
    if(!TryGetSupportedChartType(CurrentState().chartType,type))type=ChartType::Bar;
    const auto capabilities=Animation::GetAnimationCapabilities({type,
        Animation::CapabilityVariant::Default});
    SendMessageW(g_app.animationMode,CB_RESETCONTENT,0,0);
    AddComboItem(g_app.animationMode,GetString(UIStringKey::None),0);
    if(capabilities.Supports(Animation::SemanticRevealMode::Grow))
        AddComboItem(g_app.animationMode,GetString(UIStringKey::Grow),3);
    if(capabilities.Supports(Animation::SemanticRevealMode::Sweep))
        AddComboItem(g_app.animationMode,GetString(UIStringKey::DirectionalSweep),4);
    if(capabilities.Supports(Animation::SemanticRevealMode::Fade))
        AddComboItem(g_app.animationMode,GetString(UIStringKey::Fade),5);
    if(capabilities.Supports(Animation::SemanticRevealMode::CenterExpand))
        AddComboItem(g_app.animationMode,GetString(UIStringKey::CenterExpand),7);
    SetComboValue(g_app.animationMode,CurrentState().animationMode);
}

void UpdateDocumentTitle()
{
    if (!g_app.window) return;
    std::wstring identity = g_app.document.IsUntitled()
        ? std::wstring(GetString(UIStringKey::Untitled))
        : g_app.document.Path()->filename().wstring();
    std::wstring title = L"Basic_S \u2014 " + identity;
    if (g_app.document.IsDirty()) title += L" *";
    SetWindowTextW(g_app.window, title.c_str());
}

extern bool g_boardMode;
static HMENU ScientificMenu(){
    HMENU science=CreatePopupMenu();
    AppendMenuW(science,MF_STRING,Scientific3D::MenuId,GetUILanguage()==UILanguage::TraditionalChinese?
        L"XYZ 資料、函數曲面與曲線…":L"XYZ data, function surfaces and curves…");
    AppendMenuW(science,MF_SEPARATOR,0,nullptr);
    AppendMenuW(science,MF_STRING,Scientific3D::MotionMenu,GetUILanguage()==UILanguage::TraditionalChinese?
        L"資料 → 三維動畫 · 選取列…":L"Data → 3D animation · Selected row…");
    AppendMenuW(science,MF_STRING,Scientific3D::RestoreMenu,GetUILanguage()==UILanguage::TraditionalChinese?
        L"資料／區域 → 回到 3D 編輯…":L"Data / region → Return to 3D editor…");
    AppendMenuW(science,MF_STRING,Scientific3D::EmptySceneMenu,GetUILanguage()==UILanguage::TraditionalChinese?
        L"三維科學工作區 · 空白場景":L"Scientific 3D Workspace · Empty scene");
    AppendMenuW(science,MF_STRING,Scientific3D::GeometryMenu,GetUILanguage()==UILanguage::TraditionalChinese?
        L"三維科學工作區 · 匯入模型與切片…":L"Scientific 3D Workspace · Import model and slices…");
    AppendMenuW(science,MF_STRING,Scientific3D::ConstructMenu,GetUILanguage()==UILanguage::TraditionalChinese?
        L"資料 → 幾何 · 已套用的三維研究…":L"Data → Geometry · Applied 3D study…");
    AppendMenuW(science,MF_STRING,Scientific3D::OrthogonalMenu,GetUILanguage()==UILanguage::TraditionalChinese?
        L"物理 XYZ → 正交平面投影與距離…":L"Physical XYZ → Orthogonal plane projections and distances…");
    return science;
}


// Keep the native keyboard/menu loop and own only the presentation.
struct ShellMenuStyle {
    // Windows paints a COLOR_3DFACE seam just outside the client area, even
    // with owner-drawn items. Match the header without changing non-client size.
    static LRESULT CALLBACK edge(HWND window,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR){
        const LRESULT result=DefSubclassProc(window,msg,wp,lp);
        const bool printing=msg==WM_PRINT&&(lp&PRF_NONCLIENT);
        if(!printing&&msg!=WM_NCPAINT&&msg!=WM_NCACTIVATE)return result;
        WINDOWINFO wi{sizeof(wi)};
        HIGHCONTRASTW contrast{sizeof(contrast)};
        if(!GetMenu(window)||IsIconic(window)||!GetWindowInfo(window,&wi)||
           !SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(contrast),&contrast,0)||
           (contrast.dwFlags&HCF_HIGHCONTRASTON))return result;
        RECT edge=wi.rcClient;
        OffsetRect(&edge,-wi.rcWindow.left,-wi.rcWindow.top);
        if(edge.top<1)return result;
        edge.bottom=edge.top;
        --edge.top;
        HDC dc=printing?reinterpret_cast<HDC>(wp):GetWindowDC(window);
        if(dc){
            using namespace Workflow::WorkspaceUI::Current;
            auto old=SetDCBrushColor(dc,Header);
            FillRect(dc,&edge,HBRUSH(GetStockObject(DC_BRUSH)));
            SetDCBrushColor(dc,old);
            if(!printing)ReleaseDC(window,dc);
        }
        return result;
    }
    std::vector<std::unique_ptr<Workflow::WorkspaceUI::Native::MenuItem>> items;
    HBRUSH brush{}; HFONT font{};
    void clear(){
        auto& entries=Workflow::WorkspaceUI::Native::menuItems;
        for(auto& entry:items)std::erase(entries,entry.get());
        items.clear();
        if(brush)DeleteObject(brush);
        if(font)DeleteObject(font);
        brush=nullptr;font=nullptr;
    }
    void install(HWND window,HMENU menu){
        namespace N=Workflow::WorkspaceUI::Native;
        auto dpi=GetDpiForWindow(window);
        brush=CreateSolidBrush(Workflow::WorkspaceUI::Current::Header);
        font=CreateFontW(-MulDiv(14,dpi,96),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        if(!brush||!font||!SetWindowSubclass(window,N::MenuProcedure,0xBA54,0))return;
        SetWindowSubclass(window,edge,0xBA55,0);
        MENUINFO info{sizeof(info),MIM_BACKGROUND|MIM_APPLYTOSUBMENUS};
        info.hbrBack=brush;
        SetMenuInfo(menu,&info);
        N::PrepareMenu(menu,font,dpi,items,true);
    }
} shellMenuStyle;
void RebuildApplicationMenu()
{
    if (!g_app.window) return;
    HMENU menu = CreateMenu();
    HMENU file = CreatePopupMenu();
    if (!menu || !file)
    {
        if (file) DestroyMenu(file);
        if (menu) DestroyMenu(menu);
        return;
    }
    AppendMenuW(file, MF_STRING, IdProjectNew,
        (std::wstring(GetString(UIStringKey::NewProject)) + L"\tCtrl+N").c_str());
    AppendMenuW(file, MF_STRING, IdProjectOpen,
        (std::wstring(GetString(UIStringKey::OpenProject)) + L"\tCtrl+O").c_str());
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(file, MF_STRING, IdProjectSave,
        (std::wstring(GetString(UIStringKey::SaveProject)) + L"\tCtrl+S").c_str());
    AppendMenuW(file, MF_STRING, IdProjectSaveAs,
        (std::wstring(GetString(UIStringKey::SaveProjectAs)) +
            L"\tCtrl+Shift+S").c_str());
    AppendMenuW(file,MF_SEPARATOR,0,nullptr);
    AppendMenuW(file,MF_STRING,40978,GetUILanguage()==UILanguage::TraditionalChinese?
        L"檢查與重新定位背景圖片…":L"Check and relink background images…");
    AppendMenuW(file,MF_STRING,40980,GetUILanguage()==UILanguage::TraditionalChinese?
        L"匯出目前圖表或儀表板 PNG…":L"Export current chart or dashboard PNG…");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(file),
        GetString(UIStringKey::ProjectMenu).data());
    HMENU edit = CreatePopupMenu();
    if (edit)
    {
        AppendMenuW(edit, MF_STRING, IdEditUndo, GetUILanguage()==UILanguage::TraditionalChinese?L"復原\tCtrl+Z":L"Undo\tCtrl+Z");
        AppendMenuW(edit, MF_STRING, IdEditRedo, GetUILanguage()==UILanguage::TraditionalChinese?L"重做\tCtrl+Y":L"Redo\tCtrl+Y");
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(edit), GetUILanguage()==UILanguage::TraditionalChinese?L"編輯":L"Edit");
    }
    HMENU appearance=CreatePopupMenu();
    if(appearance) {
        const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
        const auto item=[&](int id,const wchar_t* label,bool selected) { AppendMenuW(appearance,MF_STRING|(selected?MF_CHECKED:0),id,label); };
        using namespace Workflow::WorkspaceUI;
        item(IdThemeDark,zh?L"深色主題":L"Dark theme",Current::theme==ThemeMode::Dark);
        item(IdThemeLight,zh?L"淺色主題":L"Light theme",Current::theme==ThemeMode::Light);
        AppendMenuW(appearance,MF_SEPARATOR,0,nullptr);
        item(IdDensityComfortable,zh?L"舒適密度":L"Comfortable density",Current::density==Density::Comfortable);
        item(IdDensityCompact,zh?L"緊湊密度":L"Compact density",Current::density==Density::Compact);
        AppendMenuW(appearance,MF_SEPARATOR,0,nullptr);
        item(IdMotionNormal,zh?L"一般動態效果":L"Normal motion",Native::motion==Standalone::UIMotion::Preference::Normal);
        item(IdMotionReduced,zh?L"減少動態效果":L"Reduced motion",Native::motion==Standalone::UIMotion::Preference::Reduced);
        item(IdMotionDisabled,zh?L"停用介面動畫":L"Disabled motion",Native::motion==Standalone::UIMotion::Preference::Disabled);
        AppendMenuW(appearance,MF_SEPARATOR,0,nullptr);
        item(IdInspectorToggle,zh?L"顯示屬性面板":L"Show Inspector",g_app.inspectorExpanded);
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(appearance),zh?L"介面":L"Appearance");
    }
    HMENU modes=CreatePopupMenu();
    const bool twCharts=GetUILanguage()==UILanguage::TraditionalChinese;
    AppendMenuW(modes,MF_STRING,IdPlotTools,twCharts?L"視覺化 → 科學製圖與計算…":L"Visualization → Scientific plots and calculations…");
    AppendMenuW(modes,MF_STRING,IdPlotSpatial,twCharts?L"視覺化 → 主要圖表來源轉 XYZ…":L"Visualization → Main chart source to XYZ…");
    AppendMenuW(modes,MF_SEPARATOR,0,nullptr);
    HMENU science=ScientificMenu();
    AppendMenuW(modes,MF_POPUP,reinterpret_cast<UINT_PTR>(science),GetUILanguage()==UILanguage::TraditionalChinese?L"視覺化 → 三維":L"Visualization → 3D");
    AppendMenuW(modes,MF_STRING,IdScientificModels,GetUILanguage()==UILanguage::TraditionalChinese?
        L"資料 → 科學模型、非線性擬合與製圖…":L"Data → Scientific models, nonlinear fit and plots…");
    AppendMenuW(modes,MF_STRING,Scientific3D::NumericalMenu,GetUILanguage()==UILanguage::TraditionalChinese?
        L"數值模擬與時間軸…":L"Numerical simulation…");
    AppendMenuW(modes,MF_STRING|(!g_dataMode&&!g_boardMode?MF_CHECKED:0),IdWorkspaceVisualization,twCharts?L"視覺化 · 圖表與動畫":L"Visualization · Charts and animation");
    AppendMenuW(modes,MF_STRING|(g_dataMode&&!g_statsMode&&!g_boardMode?MF_CHECKED:0),IdWorkspaceData,twCharts?L"資料 · 匯入與整理":L"Data · Import and prepare");
    const bool twModes=GetUILanguage()==UILanguage::TraditionalChinese;
    AppendMenuW(modes,MF_STRING|(g_statsMode?MF_CHECKED:0),IdShellStatistics,twModes?L"統計 · 分析與診斷":L"Statistics · Analysis and diagnostics");
    AppendMenuW(modes,MF_STRING|(g_boardMode?MF_CHECKED:0),IdShellDashboard,twModes?L"儀表板 · 多圖比較":L"Dashboard · Compare charts");
    AppendMenuW(modes,MF_STRING,IdShellWorkflow,twModes?L"工作流":L"Workflow");
    AppendMenuW(modes,MF_STRING,IdShellMindMap,twModes?L"心智圖":L"Mind Map");
    AppendMenuW(modes,MF_SEPARATOR,0,nullptr);
    AppendMenuW(modes,MF_STRING,40979,GetUILanguage()==UILanguage::TraditionalChinese?
        L"ICIA \u5ea7\u6a19\u63a2\u67e5\tF8":L"ICIA coordinate probe\tF8");
    AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(modes),
        GetUILanguage()==UILanguage::TraditionalChinese?L"\u5de5\u4f5c\u6a21\u5f0f":L"Workspace");
    HMENU previous = GetMenu(g_app.window);
    if(!SetMenu(g_app.window,menu)){DestroyMenu(menu);return;}
    if(previous)DestroyMenu(previous);
    shellMenuStyle.clear();
    shellMenuStyle.install(g_app.window,menu);
    if(auto dwm=GetModuleHandleW(L"dwmapi.dll")){
        using Setter=HRESULT(WINAPI*)(HWND,DWORD,LPCVOID,DWORD);
        if(auto setAttribute=reinterpret_cast<Setter>(GetProcAddress(dwm,"DwmSetWindowAttribute"))){
            BOOL dark=Workflow::WorkspaceUI::Current::theme==Workflow::WorkspaceUI::ThemeMode::Dark;
            setAttribute(g_app.window,20,&dark,sizeof(dark));
            if(AssistantPane::host)setAttribute(AssistantPane::host,20,&dark,sizeof(dark));
        }
    }
    DrawMenuBar(g_app.window);
}

void ShowProjectMenu()
{
    const HMENU menu = GetMenu(g_app.window);
    const HMENU file = menu ? GetSubMenu(menu, 0) : nullptr;
    if (!file || !g_app.projectMenuButton) return;
    RECT button{};
    GetWindowRect(g_app.projectMenuButton, &button);
    Workflow::WorkspaceUI::Native::TrackMenu(file, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON,
        button.left, button.bottom, 0, g_app.window, nullptr);
}

void Relocalize()
{
    const bool previousSynchronization = g_app.synchronizingControls;
    g_app.synchronizingControls = true;
    UpdateDocumentTitle();
    RebuildApplicationMenu();
    const UIStringKey navigation[]{UIStringKey::Data, UIStringKey::Chart,
        UIStringKey::AnalysisPage, UIStringKey::Animation,
        UIStringKey::Presentation};
    for (std::size_t index = 0; index < g_app.navigation.size(); ++index)
        SetWindowTextW(g_app.navigation[index], GetString(navigation[index]).data());
    SetWindowTextW(g_app.navigation[0],GetUILanguage()==UILanguage::TraditionalChinese?L"\u8cc7\u6599\u7d81\u5b9a":L"Data Binding");
    bool chineseShell=GetUILanguage()==UILanguage::TraditionalChinese;
    SetWindowTextW(researchHelp,L"?");
    const wchar_t* titles[]={chineseShell?L"本機研究工具":L"Local research tools",chineseShell?L"English":L"繁體中文",
        Workflow::WorkspaceUI::Current::theme==Workflow::WorkspaceUI::ThemeMode::Dark?
        (chineseShell?L"切換淺色":L"Light mode"):(chineseShell?L"切換深色":L"Dark mode")};
    for(int i=0;i<3;i++){SetWindowTextW(aiTools[i],titles[i]);ShellHint(aiTools[i],titles[i]);}
    AssistantPane::showText();
    ShellHint(researchHelp,chineseShell?L"研究導覽 (F1)":L"Research Navigator (F1)");
    ShellHint(g_shellModes[6],chineseShell?L"數學建模與模擬 · 建立模型":L"Mathematical Modeling & Simulation");
    LabelPaperPreview();
    const wchar_t* quickNames[]{chineseShell?L"科學圖表":L"Scientific tools",chineseShell?L"三維檢視":L"3D view",chineseShell?L"結果與歷史":L"Result history"};
    for(int n=0;n<3;++n)SetWindowTextW(visualShortcuts[n],quickNames[n]);
    ShellHint(visualMenu,chineseShell?L"視覺化 · 2D / 3D 與匯出":L"Visualization · 2D / 3D and export");
    SetWindowTextW(visualMenu,chineseShell?L"視覺化工具…":L"Visual tools…");
    const std::array<const wchar_t*,7> modeEnglish{L"Data",L"Visualization",L"Statistics",L"Workflow",L"Dashboard",L"Mind Map",L"Modeling"};
    const std::array<const wchar_t*,7> modeChinese{L"\u8cc7\u6599",L"\u8996\u89ba\u5316",L"\u7d71\u8a08",L"\u5de5\u4f5c\u6d41",L"\u5100\u8868\u677f",L"\u5fc3\u667a\u5716 \u2197",L"數學建模"};
    for(std::size_t i=0;i<g_shellModes.size();++i)SetWindowTextW(g_shellModes[i],
        GetUILanguage()==UILanguage::TraditionalChinese?modeChinese[i]:modeEnglish[i]);
    SetWindowTextW(g_app.dataLabel, GetString(UIStringKey::NumericData).data());
    SetWindowTextW(g_app.importData,
        GetUILanguage() == UILanguage::TraditionalChinese
            ? L"\u532f\u5165\u55ae\u4e00 X/Y\uff08\u820a\u7248\uff09..."
            : L"Import single X/Y (legacy)...");
    SetWindowTextW(g_app.importWorkflowDataset,
        GetUILanguage() == UILanguage::TraditionalChinese
            ? L"\u532f\u5165\u5b8c\u6574 Dataset..." : L"Import complete Dataset...");
    SetWindowTextW(g_app.datasetChartSettings,
        GetUILanguage() == UILanguage::TraditionalChinese
            ? L"Dataset \u5716\u8868\u8a2d\u5b9a..." : L"Dataset chart settings...");
    SetWindowTextW(g_app.datasetOperations,
        GetUILanguage() == UILanguage::TraditionalChinese
            ? L"\u8cc7\u6599\u904b\u7b97\u8207\u7d71\u8a08..."
            : L"Data operations & statistics...");
    SetWindowTextW(g_app.statisticalInference,
        GetUILanguage() == UILanguage::TraditionalChinese
            ? L"統計分析工作區..." : L"Statistical analysis workspace...");
    SetWindowTextW(g_app.datasetManager,
        GetUILanguage()==UILanguage::TraditionalChinese?L"資料集管理...":
            L"Manage Datasets...");
    SetWindowTextW(g_app.datasetTransform,
        GetUILanguage()==UILanguage::TraditionalChinese?
            L"\u8f49\u63db\u8cc7\u6599\u96c6...":L"Transform Dataset...");
    SetWindowTextW(g_app.chartLabel, GetString(UIStringKey::ChartType).data());
    SetWindowTextW(g_app.grid, GetString(UIStringKey::ShowGrid).data());
    SetWindowTextW(g_app.xAxisLabel, GetString(UIStringKey::XAxisPosition).data());
    SetWindowTextW(g_app.yAxisLabel, GetString(UIStringKey::YAxisPosition).data());
    SetWindowTextW(g_app.xDataModeLabel, GetString(UIStringKey::XDataMode).data());
    SetWindowTextW(g_app.explicitXLabel, GetString(UIStringKey::ExplicitX).data());
    SetWindowTextW(g_app.valueModeLabel, GetString(UIStringKey::ValueMode).data());
    SetWindowTextW(g_app.gridRowsLabel, GetString(UIStringKey::GridRows).data());
    SetWindowTextW(g_app.gridColumnsLabel, GetString(UIStringKey::GridColumns).data());
    SetWindowTextW(g_app.xAxisCustomLabel, GetString(UIStringKey::CustomAxis).data());
    SetWindowTextW(g_app.yAxisCustomLabel, GetString(UIStringKey::CustomAxis).data());
    SetWindowTextW(g_app.showXAxisTitle, GetString(UIStringKey::ShowXAxisTitle).data());
    SetWindowTextW(g_app.showYAxisTitle, GetString(UIStringKey::ShowYAxisTitle).data());
    SetWindowTextW(g_app.axisTitleColorModeLabel,
        GetString(UIStringKey::AxisTitleColorMode).data());
    SetWindowTextW(g_app.axisTitleColorLabel,
        GetString(UIStringKey::AxisTitleColor).data());
    SetWindowTextW(g_app.fitLabel, GetString(UIStringKey::CurveFitting).data());
    SetWindowTextW(g_app.fitEnabled, GetString(UIStringKey::EnableCurveFitting).data());
    SetWindowTextW(g_app.meanLine, GetString(UIStringKey::MeanLine).data());
    SetWindowTextW(g_app.aboveBelow, GetString(UIStringKey::AboveBelowMeanColoring).data());
    SetWindowTextW(g_app.meanArea, GetString(UIStringKey::MeanDifferenceAreaFill).data());
    SetWindowTextW(g_app.sdBand, GetString(UIStringKey::StandardDeviationBand).data());
    SetWindowTextW(g_app.regression, GetString(UIStringKey::RegressionLine).data());
    SetWindowTextW(g_app.residuals, GetString(UIStringKey::ResidualLines).data());
    SetWindowTextW(g_app.outliers, GetString(UIStringKey::OutlierDetection).data());
    SetWindowTextW(g_app.fitModeLabel, GetString(UIStringKey::CurveFitMode).data());
    SetWindowTextW(g_app.fitDegreeLabel, GetString(UIStringKey::PolynomialDegree).data());
    SetWindowTextW(g_app.fitWindowLabel, GetString(UIStringKey::MovingAverageWindow).data());
    SetWindowTextW(g_app.curveEquation, GetString(UIStringKey::ShowEquation).data());
    SetWindowTextW(g_app.curveRSquared, GetString(UIStringKey::ShowCurveRSquared).data());
    SetWindowTextW(g_app.functionEnabled,
        GetString(UIStringKey::EnableFunctionPlotting).data());
    SetWindowTextW(g_app.functionEditor,
        GetString(UIStringKey::FunctionEditor).data());
    SetWindowTextW(g_app.animationLabel, GetString(UIStringKey::Animation).data());
    SetWindowTextW(g_app.animationEnabled, GetString(UIStringKey::EnableAnimation).data());
    SetWindowTextW(g_app.progressLabel, GetString(UIStringKey::ProgressRange).data());
    SetWindowTextW(g_app.curveLabel, GetString(UIStringKey::CustomAnimationCurve).data());
    SetWindowTextW(g_app.curveReset, GetString(UIStringKey::ResetCurve).data());
    SetWindowTextW(g_app.play, GetString(UIStringKey::Play).data());
    SetWindowTextW(g_app.pause, GetString(UIStringKey::Pause).data());
    SetWindowTextW(g_app.stop, GetString(UIStringKey::Stop).data());
    SetWindowTextW(g_app.durationLabel, GetString(UIStringKey::PreviewDuration).data());
    SetWindowTextW(g_app.previewFpsLabel,
        GetUILanguage()==UILanguage::TraditionalChinese?L"\u9810\u89bd FPS":L"Preview FPS");
    SetWindowTextW(g_app.exportFpsLabel,
        GetUILanguage()==UILanguage::TraditionalChinese?L"\u532f\u51fa FPS":L"Export FPS");
    const bool chinese = GetUILanguage() == UILanguage::TraditionalChinese;
    SetWindowTextW(g_app.maskAngleLabel,
        chinese ? L"\u63ed\u793a\u89d2\u5ea6 (\u5ea6)" : L"Reveal angle (degrees)");
    SetWindowTextW(g_app.angleEditor,
        chinese ? L"\u958b\u555f\u89d2\u5ea6\u7de8\u8f2f\u5668..." : L"Open Angle Editor...");
    SetWindowTextW(g_app.staggerLabel,
        chinese ? L"\u932f\u958b\u6bd4\u4f8b" : L"Stagger fraction");
    SetWindowTextW(g_app.staggerOrderLabel,
        chinese ? L"\u932f\u958b\u9806\u5e8f" : L"Stagger order");
    SetWindowTextW(g_app.backgroundLabel, GetString(UIStringKey::BackgroundImage).data());
    SetWindowTextW(g_app.backgroundEnabled,
        GetString(UIStringKey::EnableBackgroundImage).data());
    SetWindowTextW(g_app.backgroundFitLabel, GetString(UIStringKey::ImageFit).data());
    SetWindowTextW(g_app.backgroundOpacityLabel,
        GetString(UIStringKey::BackgroundImageOpacity).data());
    SetWindowTextW(g_app.backgroundScaleLabel,
        GetString(UIStringKey::BackgroundImageScale).data());
    SetWindowTextW(g_app.borderThicknessLabel,
        GetString(UIStringKey::BackgroundBorderThickness).data());
    SetWindowTextW(g_app.languageLabel, GetString(UIStringKey::UILanguageLabel).data());
    SetWindowTextW(g_app.apply, GetString(UIStringKey::ApplyChanges).data());
    SetWindowTextW(g_app.exportPng,
        chinese ? L"\u532f\u51fa..." : L"Export...");
    SetWindowTextW(g_app.styleEditor, GetString(UIStringKey::Style).data());
    SetWindowTextW(g_app.presentationEditor,chinese?
        L"\u6a19\u984c\u3001\u5716\u4f8b\u8207\u7cfb\u5217...":L"Titles, Legend & Series...");
    SetWindowTextW(g_app.changeChart, chinese ? L"\u8b8a\u66f4\u5716\u8868\u985e\u578b..." :
        L"Change Chart Type...");
    SetWindowTextW(g_app.workflowButton, GetString(UIStringKey::Workflow).data());
    SetWindowTextW(g_app.mindMapButton,GetString(UIStringKey::MindMap).data());
    Standalone::RelocalizeMindMapWindow();
    SetWindowTextW(g_app.dashboardButton, L"Dashboard");
    SetWindowTextW(g_app.timelineToggle,chinese?L"時間軸":L"Timeline");
    SetWindowTextW(g_app.timelinePlay,chinese?L"播放":L"Play");
    SetWindowTextW(g_app.timelinePause,chinese?L"暫停":L"Pause");
    SetWindowTextW(g_app.timelineStop,chinese?L"停止":L"Stop");
    SetWindowTextW(g_app.timelineStart,chinese?L"回到開頭":L"To Start");
    SetWindowTextW(g_app.timelineLoop,chinese?L"循環":L"Loop");
    SetWindowTextW(g_app.timelineClipEnabled,chinese?L"啟用 Clip":L"Enable Clip");
    SetWindowTextW(g_app.projectMenuButton,
        GetString(UIStringKey::ProjectMenu).data());

    SendMessageW(g_app.timelineType,CB_RESETCONTENT,0,0);
    AddComboItem(g_app.timelineType,L"None",static_cast<LPARAM>(Application::DashboardAnimationType::None));
    AddComboItem(g_app.timelineType,L"Fade",static_cast<LPARAM>(Application::DashboardAnimationType::Fade));
    AddComboItem(g_app.timelineType,L"Grow",static_cast<LPARAM>(Application::DashboardAnimationType::Grow));
    AddComboItem(g_app.timelineType,L"Reveal",static_cast<LPARAM>(Application::DashboardAnimationType::Reveal));
    AddComboItem(g_app.timelineType,L"Slide",static_cast<LPARAM>(Application::DashboardAnimationType::Slide));
    SendMessageW(g_app.timelineEasing,CB_RESETCONTENT,0,0);
    AddComboItem(g_app.timelineEasing,L"Linear",static_cast<LPARAM>(Animation::AnimationCurve::Linear));
    AddComboItem(g_app.timelineEasing,L"Ease In",static_cast<LPARAM>(Animation::AnimationCurve::EaseIn));
    AddComboItem(g_app.timelineEasing,L"Ease Out",static_cast<LPARAM>(Animation::AnimationCurve::EaseOut));
    AddComboItem(g_app.timelineEasing,L"Ease In/Out",static_cast<LPARAM>(Animation::AnimationCurve::EaseInOut));
    AddComboItem(g_app.timelineEasing,L"Card custom curve",4);

    SendMessageW(g_app.chart, CB_RESETCONTENT, 0, 0);
    for (std::size_t index = 0; index < kStandaloneChartChoices.size(); ++index)
        AddComboItem(g_app.chart, StandaloneChartChoiceLabel(
            kStandaloneChartChoices[index]),
            static_cast<LPARAM>(index));
    SetComboValue(g_app.chart, static_cast<LPARAM>(StandaloneChartChoiceIndex(CurrentState())));
    UpdateCurrentChartCaption();
    ResetLocalizedCombo(g_app.xAxis, {{UIStringKey::BottomAxis,0},
        {UIStringKey::TopAxis,1},{UIStringKey::ZeroAxis,2},
        {UIStringKey::CustomAxis,3}}, CurrentState().xAxisPosition);
    ResetLocalizedCombo(g_app.yAxis, {{UIStringKey::LeftAxis,0},
        {UIStringKey::RightAxis,1},{UIStringKey::ZeroAxis,2},
        {UIStringKey::CustomAxis,3}}, CurrentState().yAxisPosition);
    ResetLocalizedCombo(g_app.axisTitleColorMode,
        {{UIStringKey::FollowAxisColor,0},{UIStringKey::Custom,1}},
        CurrentState().axisTitleColorMode);
    ResetLocalizedCombo(g_app.fitModel, {{UIStringKey::None,0},
        {UIStringKey::Linear,1},{UIStringKey::Polynomial,2},
        {UIStringKey::MovingAverage,3}}, CurrentState().curveModel);
    ResetLocalizedCombo(g_app.fitMode, {{UIStringKey::Automatic,0},
        {UIStringKey::Manual,1}}, CurrentState().curveFitMode);
    PopulateStandaloneAnimationModes();
    SendMessageW(g_app.staggerOrder, CB_RESETCONTENT, 0, 0);
    for (const auto& item : {std::pair{chinese ? L"\u6b63\u5411" : L"Forward",0},
        std::pair{chinese ? L"\u53cd\u5411" : L"Reverse",1},
        std::pair{chinese ? L"\u4e2d\u5fc3\u5411\u5916" : L"Center out",2}})
        AddComboItem(g_app.staggerOrder, item.first, item.second);
    SetComboValue(g_app.staggerOrder, CurrentState().animationStaggerOrder);
    ResetLocalizedCombo(g_app.language, {{UIStringKey::English,0},
        {UIStringKey::TraditionalChinese,1}},
        GetUILanguage() == UILanguage::TraditionalChinese ? 1 : 0);
    ResetLocalizedCombo(g_app.backgroundFit, {{UIStringKey::ImageFit,0},
        {UIStringKey::ImageFill,1},{UIStringKey::ImageStretch,2},
        {UIStringKey::ImageOriginal,3}},
        static_cast<int>(CurrentState().backgroundImageFitMode));
    ResetLocalizedCombo(g_app.xDataMode, {{UIStringKey::Ordinal,0},
        {UIStringKey::ExplicitX,1}},
        CurrentState().xData.mode == XData::Mode::Explicit ? 1 : 0);
    ResetLocalizedCombo(g_app.valueMode, {{UIStringKey::RawValueMode,0},
        {UIStringKey::DifferenceValueMode,1},{UIStringKey::ChangeRateValueMode,2},
        {UIStringKey::DifferenceFromMeanValueMode,3}},
        static_cast<int>(CurrentState().valueMode));
    UpdateChartOptionPresentation();
    SetStatus(std::wstring(GetString(UIStringKey::Ready)));
    InvalidateRect(g_app.window, nullptr, FALSE);
    g_app.synchronizingControls = previousSynchronization;
}

std::wstring WindowText(HWND control)
{
    const int length = GetWindowTextLengthW(control);
    std::wstring text(static_cast<std::size_t>((std::max)(length, 0)) + 1, L'\0');
    GetWindowTextW(control, text.data(), length + 1);
    text.resize(static_cast<std::size_t>((std::max)(length, 0)));
    return text;
}

std::wstring ColorText(std::uint32_t color)
{
    const std::string encoded = ColorCodec::FormatHostColorRRGGBB(color);
    return L"#" + std::wstring(encoded.begin(), encoded.end());
}

bool ReadColorButton(HWND control, std::uint32_t& color)
{
    std::wstring text = WindowText(control);
    if (!text.empty() && text.front() == L'#') text.erase(text.begin());
    return ColorCodec::ParseHostColorRRGGBB(text, color);
}

void UpdateAxisTitleColorAvailability()
{
    EnableWindow(g_app.axisTitleColor,
        ComboValue(g_app.axisTitleColorMode, 0) == 1);
    InvalidateRect(g_app.axisTitleColor, nullptr, FALSE);
}

bool ParseNumber(HWND control, double& value)
{
    const std::wstring text = WindowText(control);
    wchar_t* end = nullptr;
    value = wcstod(text.c_str(), &end);
    return end != text.c_str() && *end == L'\0' && std::isfinite(value);
}

bool ParseNumbers(std::wstring text, std::vector<double>& output)
{
    for (wchar_t& character : text)
        if (character == L',' || character == L';' || character == L'\r' ||
            character == L'\n' || character == L'\t') character = L' ';
    std::wistringstream stream(text);
    std::vector<double> parsed;
    double value = 0.0;
    while (stream >> value)
    {
        if (!std::isfinite(value) || parsed.size() >= XData::kCapacity) return false;
        parsed.push_back(value);
    }
    if (!stream.eof() || parsed.empty()) return false;
    output = std::move(parsed);
    return true;
}

UIStringKey ChartOptionKey(std::size_t choice)
{
    switch (choice)
    {
    case 0: return UIStringKey::BarSpacing;
    case 1: case 2: return UIStringKey::MarkerSize;
    case 3: case 4: return UIStringKey::InnerRadius;
    case 5: return UIStringKey::BoxWidth;
    case 6: return UIStringKey::HeatmapColumns;
    case 7: return UIStringKey::DistributionExtent;
    default: return UIStringKey::Value;
    }
}

double ChartOptionValue(const EditorState& state, std::size_t choice)
{
    switch (choice)
    {
    case 0: return state.spacing;
    case 1: case 2: return state.markerSize;
    case 3: case 4: return state.innerRadius;
    case 5: return state.boxWidth;
    case 6: return state.heatmapColumns;
    case 7: return state.distributionExtent;
    default: return 0.0;
    }
}

void UpdateChartOptionPresentation()
{
    if (!g_app.chartOptionLabel || !g_app.chartOption) return;
    const auto choice = static_cast<std::size_t>(ComboValue(g_app.chart,
        static_cast<int>(StandaloneChartChoiceIndex(CurrentState()))));
    SetWindowTextW(g_app.chartOptionLabel, GetString(ChartOptionKey(choice)).data());
    std::wostringstream text; text << ChartOptionValue(CurrentState(), choice);
    SetWindowTextW(g_app.chartOption, text.str().c_str());
}

void SetStatus(std::wstring text, bool error)
{
    if (error) text = L"Error: " + text;
    SetWindowTextW(g_app.status, text.c_str());
    SetPropW(g_app.status, L"BasicSStatusError",
        reinterpret_cast<HANDLE>(static_cast<INT_PTR>(error ? 1 : 0)));
    InvalidateRect(g_app.status, nullptr, TRUE);
}

std::wstring WorkflowPipelineStatus(
    const DataModel::DatasetPipelineInspection& inspection)
{
    const bool zh = GetUILanguage() == UILanguage::TraditionalChinese;
    const wchar_t* namesEn[]{L"Original", L"Derived", L"Filtered",
        L"Grouped", L"Mapping"};
    const wchar_t* namesZh[]{L"\u539f\u59cb", L"\u884d\u751f", L"\u7be9\u9078",
        L"\u5206\u7d44", L"\u5c0d\u61c9"};
    std::wstring output = zh ? std::wstring{L"\u7ba1\u7dda\uff1a"}
                             : std::wstring{L"Pipeline: "};
    for (std::size_t index = 0; index < inspection.stages.size(); ++index)
    {
        if (index) output += L" \u2192 ";
        output += (zh ? namesZh : namesEn)[index];
        output += L" ";
        using Status = DataModel::DatasetPipelineStageStatus;
        switch (inspection.stages[index].status)
        {
        case Status::Ready: output += zh ? L"\u5c31\u7dd2" : L"ready"; break;
        case Status::Inactive: output += zh ? L"\u672a\u555f\u7528" : L"inactive"; break;
        case Status::Invalid: output += zh ? L"\u7121\u6548" : L"invalid"; break;
        }
    }
    return output;
}

void PopulateControls()
{
    UI_SAMPLE(controls);
    const bool previousSynchronization = g_app.synchronizingControls;
    g_app.synchronizingControls = true;
    SetComboValue(g_app.chart, static_cast<LPARAM>(
        StandaloneChartChoiceIndex(CurrentState())));
    UpdateCurrentChartCaption();
    if (const auto& datasetState = PreviewDatasetChart())
    {
        auto text = Utf8AxisLabel(DataModel::FormatDatasetInspection(
            datasetState->dataset));
        if(IsPhaseDiagram()&&CurrentState().chartType==int(ChartType::Line)){
            bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
            auto& d=datasetState->dataset;
            auto& op=d.lineage.front().transformationId;
            std::wstring detail=zh?L"溫度 K · 壓力 Pa":L"Temperature K · Pressure Pa";
            detail+=op.find("/log/")==op.find('/')?(zh?L" · 對數":L" · log"):(zh?L" · 線性":L" · linear");
            std::map<std::string,size_t> counts;
            for(auto& row:d.rows)if(row.cells.size()==3)++counts[row.cells[2].textValue];
            for(auto& [name,count]:counts)detail+=L"\r\n"+Utf8AxisLabel(name)+L"  n = "+std::to_wstring(count);
            text=detail+L"\r\n"+(zh?L"未定義相區為未知":L"Unspecified regions: unknown")+L"\r\n"+text;
        }
        // WM_SETTEXT reformats the entire multiline edit, even when the
        // read-only sample is unchanged across inspector pages.
        if (GetWindowTextLengthW(g_app.data)!=static_cast<int>(text.size()) ||
            [&]{
                std::wstring shown(text.size()+1,L'\0');
                shown.resize(GetWindowTextW(g_app.data,shown.data(),static_cast<int>(shown.size())));
                return shown!=text;
            }())
            SetWindowTextW(g_app.data, text.c_str());
        SendMessageW(g_app.data, EM_SETREADONLY, TRUE, 0);
        std::wstring label = L"Dataset: " + std::to_wstring(
            datasetState->dataset.rows.size()) + L" rows \u00d7 " +
            std::to_wstring(datasetState->dataset.columns.size()) + L" columns";
        SetWindowTextW(g_app.dataLabel, label.c_str());
    }
    else
    {
        std::wostringstream values;
        for (std::size_t index = 0; index < CurrentState().data.size(); ++index)
        { if (index) values << L", "; values << CurrentState().data[index].value; }
        SetWindowTextW(g_app.data, values.str().c_str());
        SendMessageW(g_app.data, EM_SETREADONLY, FALSE, 0);
        SetWindowTextW(g_app.dataLabel, GetString(UIStringKey::NumericData).data());
    }
    SetComboValue(g_app.xDataMode,
        CurrentState().xData.mode == XData::Mode::Explicit ? 1 : 0);
    std::wostringstream xValues;
    if (CurrentState().xData.mode == XData::Mode::Explicit)
        for (std::size_t index = 0; index < CurrentState().data.size(); ++index)
        { if (index) xValues << L", "; xValues << CurrentState().xData.values[index]; }
    SetWindowTextW(g_app.explicitX, xValues.str().c_str());
    EnableWindow(g_app.explicitX,
        CurrentState().xData.mode == XData::Mode::Explicit);
    SetComboValue(g_app.valueMode, static_cast<int>(CurrentState().valueMode));
    SendMessageW(g_app.grid, BM_SETCHECK,
        CurrentState().gridVisible ? BST_CHECKED : BST_UNCHECKED, 0);
    SetComboValue(g_app.xAxis, CurrentState().xAxisPosition);
    SetComboValue(g_app.yAxis, CurrentState().yAxisPosition);
    SetWindowTextW(g_app.gridRows, std::to_wstring(
        static_cast<int>(CurrentState().rows)).c_str());
    SetWindowTextW(g_app.gridColumns, std::to_wstring(
        static_cast<int>(CurrentState().columns)).c_str());
    SetWindowTextW(g_app.xAxisCustom,
        std::to_wstring(CurrentState().xAxisCustomValue).c_str());
    SetWindowTextW(g_app.yAxisCustom,
        std::to_wstring(CurrentState().yAxisCustomValue).c_str());
    SendMessageW(g_app.showXAxisTitle,BM_SETCHECK,
        CurrentState().xAxisTitleEnabled?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(g_app.showYAxisTitle,BM_SETCHECK,
        CurrentState().yAxisTitleEnabled?BST_CHECKED:BST_UNCHECKED,0);
    SetWindowTextW(g_app.xAxisTitle,CurrentState().xAxisTitleText.c_str());
    SetWindowTextW(g_app.yAxisTitle,CurrentState().yAxisTitleText.c_str());
    SetComboValue(g_app.axisTitleColorMode, CurrentState().axisTitleColorMode);
    SetWindowTextW(g_app.axisTitleColor,
        ColorText(CurrentState().axisTitleColor).c_str());
    UpdateAxisTitleColorAvailability();
    UpdateChartOptionPresentation();
    SendMessageW(g_app.fitEnabled, BM_SETCHECK,
        CurrentState().curveEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SetComboValue(g_app.fitModel, CurrentState().curveModel);
    SendMessageW(g_app.functionEnabled, BM_SETCHECK,
        CurrentState().functionEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_app.meanLine,BM_SETCHECK,CurrentState().meanLineEnabled?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(g_app.aboveBelow,BM_SETCHECK,CurrentState().aboveBelowMeanEnabled?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(g_app.meanArea,BM_SETCHECK,CurrentState().meanDifferenceAreaFillEnabled?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(g_app.sdBand,BM_SETCHECK,CurrentState().sdBandEnabled?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(g_app.regression,BM_SETCHECK,CurrentState().regressionEnabled?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(g_app.residuals,BM_SETCHECK,CurrentState().residualLinesEnabled?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(g_app.outliers,BM_SETCHECK,CurrentState().outlierDetectionMode?BST_CHECKED:BST_UNCHECKED,0);
    SetComboValue(g_app.fitMode,CurrentState().curveFitMode);
    SetWindowTextW(g_app.fitDegree,std::to_wstring(CurrentState().polynomialDegree).c_str());
    SetWindowTextW(g_app.fitWindow,std::to_wstring(CurrentState().movingAverageWindow).c_str());
    SendMessageW(g_app.curveEquation,BM_SETCHECK,CurrentState().showCurveEquation?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(g_app.curveRSquared,BM_SETCHECK,CurrentState().showCurveRSquared?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(g_app.animationEnabled, BM_SETCHECK,
        CurrentState().animationEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SetComboValue(g_app.animationMode, CurrentState().animationMode);
    SetWindowTextW(g_app.progress,
        std::to_wstring(CurrentState().animationProgress).c_str());
    SetWindowTextW(g_app.maskAngle,
        std::to_wstring(CurrentState().animationMaskAngle).c_str());
    Standalone::ParametricControls::SetAngleDialValue(g_app.angleDial,
        CurrentState().animationMaskAngle);
    SetWindowTextW(g_app.stagger,
        std::to_wstring(CurrentState().animationStaggerFraction).c_str());
    SetComboValue(g_app.staggerOrder, CurrentState().animationStaggerOrder);
    SendMessageW(g_app.backgroundEnabled, BM_SETCHECK,
        CurrentState().backgroundImageEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SetWindowTextW(g_app.backgroundPath, CurrentState().backgroundImagePath.c_str());
    SetComboValue(g_app.backgroundFit,
        static_cast<int>(CurrentState().backgroundImageFitMode));
    SetWindowTextW(g_app.backgroundOpacity,
        std::to_wstring(CurrentState().backgroundImageOpacity).c_str());
    SetWindowTextW(g_app.backgroundScale,
        std::to_wstring(CurrentState().backgroundImageScale).c_str());
    SetWindowTextW(g_app.borderThickness,
        std::to_wstring(CurrentState().borderThickness).c_str());
    EnableWindow(g_app.datasetChartSettings,
        PreviewDatasetChart().has_value() ? TRUE : FALSE);
    PopulateTimelineControls();
    g_app.synchronizingControls = previousSynchronization;
}

bool ParseData(std::wstring text, std::vector<EditorDataPoint>& output)
{
    for (wchar_t& character : text)
        if (character == L',' || character == L';' || character == L'\r' ||
            character == L'\n' || character == L'\t') character = L' ';
    std::wistringstream stream(text);
    std::vector<EditorDataPoint> parsed;
    double value = 0.0;
    while (stream >> value)
    {
        if (parsed.size() >= XData::kCapacity) return false;
        parsed.push_back({static_cast<float>(value),
            ColorRules::PaletteColor(0, parsed.size()), 100});
    }
    if (!stream.eof() || parsed.empty()) return false;
    output = std::move(parsed);
    return true;
}

bool ReadCurrentPage(EditorState& candidate, std::wstring& error)
{
    // The active page edits the latest validated preview candidate.  The
    // canonical session remains unchanged until Apply.
    candidate = PreviewState();
    switch (g_app.page)
    {
    case StandaloneInspectorPage::Data:
    {
        if (PreviewDatasetChart()) break; // read-only Typed Dataset inspection
        std::vector<EditorDataPoint> parsed;
        if (!ParseData(WindowText(g_app.data), parsed))
        { error = GetString(UIStringKey::DataInputError); return false; }
        const bool changed = parsed.size() != candidate.data.size() ||
            !std::equal(parsed.begin(), parsed.end(), candidate.data.begin(),
                [](const EditorDataPoint& left, const EditorDataPoint& right)
                { return left.value == right.value; });
        candidate.data = std::move(parsed);
        candidate.valueMode = static_cast<DataTransform::ValueMode>(
            (std::clamp)(ComboValue(g_app.valueMode, 0), 0, 3));
        const bool explicitMode = ComboValue(g_app.xDataMode, 0) == 1;
        if (explicitMode)
        {
            std::vector<double> parsedX;
            if (!ParseNumbers(WindowText(g_app.explicitX), parsedX) ||
                parsedX.size() != candidate.data.size())
            { error = GetString(UIStringKey::DataRowsNotSynchronized); return false; }
            candidate.xData.mode = XData::Mode::Explicit;
            std::copy(parsedX.begin(), parsedX.end(), candidate.xData.values.begin());
        }
        else if (changed || candidate.xData.mode != XData::Mode::Ordinal)
            candidate.xData.mode = XData::Mode::Ordinal;
        break;
    }
    case StandaloneInspectorPage::Chart:
    {
        const int choice = ComboValue(g_app.chart, 0);
        if (choice < 0 || !ApplyStandaloneChartChoice(candidate,
                static_cast<std::size_t>(choice)))
        { error = GetString(UIStringKey::InvalidChartSelection); return false; }
        candidate.gridVisible = SendMessageW(g_app.grid, BM_GETCHECK, 0, 0) == BST_CHECKED;
        candidate.xAxisPosition = ComboValue(g_app.xAxis, 0);
        candidate.yAxisPosition = ComboValue(g_app.yAxis, 0);
        double rows = 0.0, columns = 0.0, xCustom = 0.0, yCustom = 0.0,
            chartOption = 0.0;
        if (!ParseNumber(g_app.gridRows, rows) ||
            !ParseNumber(g_app.gridColumns, columns) ||
            !ParseNumber(g_app.xAxisCustom, xCustom) ||
            !ParseNumber(g_app.yAxisCustom, yCustom) ||
            !ParseNumber(g_app.chartOption, chartOption))
        { error = GetString(UIStringKey::InvalidType); return false; }
        candidate.rows = rows; candidate.columns = columns;
        candidate.xAxisCustomValue = xCustom;
        candidate.yAxisCustomValue = yCustom;
        candidate.xAxisTitleEnabled=SendMessageW(g_app.showXAxisTitle,
            BM_GETCHECK,0,0)==BST_CHECKED;
        candidate.yAxisTitleEnabled=SendMessageW(g_app.showYAxisTitle,
            BM_GETCHECK,0,0)==BST_CHECKED;
        candidate.xAxisTitleText=WindowText(g_app.xAxisTitle);
        candidate.yAxisTitleText=WindowText(g_app.yAxisTitle);
        candidate.axisTitleColorMode = ComboValue(g_app.axisTitleColorMode, 0);
        if (!ReadColorButton(g_app.axisTitleColor, candidate.axisTitleColor))
        { error = GetString(UIStringKey::InvalidType); return false; }
        switch (choice)
        {
        case 0: candidate.spacing = chartOption; break;
        case 1: case 2: candidate.markerSize = static_cast<int>(std::lround(chartOption)); break;
        case 3: case 4: candidate.innerRadius = static_cast<int>(std::lround(chartOption)); break;
        case 5: candidate.boxWidth = chartOption; break;
        case 6: candidate.heatmapColumns = static_cast<int>(std::lround(chartOption)); break;
        case 7: candidate.distributionExtent = chartOption; break;
        }
        break;
    }
    case StandaloneInspectorPage::Analysis:
    {
        if(!BoundModelReport().empty())return false;
        candidate.curveEnabled = SendMessageW(g_app.fitEnabled,
            BM_GETCHECK, 0, 0) == BST_CHECKED;
        candidate.curveModel = ComboValue(g_app.fitModel, 0);
        candidate.curveFitMode = ComboValue(g_app.fitMode, 0);
        double degree = 0.0, window = 0.0;
        if (!ParseNumber(g_app.fitDegree, degree) ||
            !ParseNumber(g_app.fitWindow, window))
        { error = GetString(UIStringKey::InvalidType); return false; }
        candidate.polynomialDegree = static_cast<int>(std::lround(degree));
        candidate.movingAverageWindow = static_cast<int>(std::lround(window));
        candidate.showCurveEquation = SendMessageW(g_app.curveEquation,
            BM_GETCHECK, 0, 0) == BST_CHECKED;
        candidate.showCurveRSquared = SendMessageW(g_app.curveRSquared,
            BM_GETCHECK, 0, 0) == BST_CHECKED;
        candidate.meanLineEnabled = SendMessageW(g_app.meanLine,
            BM_GETCHECK, 0, 0) == BST_CHECKED;
        candidate.aboveBelowMeanEnabled = SendMessageW(g_app.aboveBelow,
            BM_GETCHECK, 0, 0) == BST_CHECKED;
        candidate.meanDifferenceAreaFillEnabled = SendMessageW(g_app.meanArea,
            BM_GETCHECK, 0, 0) == BST_CHECKED;
        candidate.sdBandEnabled = SendMessageW(g_app.sdBand,
            BM_GETCHECK, 0, 0) == BST_CHECKED;
        candidate.regressionEnabled = SendMessageW(g_app.regression,
            BM_GETCHECK, 0, 0) == BST_CHECKED;
        candidate.residualLinesEnabled = SendMessageW(g_app.residuals,
            BM_GETCHECK, 0, 0) == BST_CHECKED;
        candidate.outlierDetectionMode = SendMessageW(g_app.outliers,
            BM_GETCHECK, 0, 0) == BST_CHECKED ? 1 : 0;
        candidate.functionEnabled = SendMessageW(g_app.functionEnabled,
            BM_GETCHECK, 0, 0) == BST_CHECKED;
        break;
    }
    case StandaloneInspectorPage::Animation:
    {
        candidate.animationEnabled = SendMessageW(g_app.animationEnabled,
            BM_GETCHECK, 0, 0) == BST_CHECKED;
        candidate.animationMode = ComboValue(g_app.animationMode, 0);
        const std::wstring text = WindowText(g_app.progress);
        wchar_t* end = nullptr;
        const long value = wcstol(text.c_str(), &end, 10);
        if (end == text.c_str() || *end != L'\0' || value < 0 || value > 100)
        { error = GetString(UIStringKey::AnimationProgressError); return false; }
        candidate.animationProgress = static_cast<int>(value);
        double angle = 0.0, stagger = 0.0;
        if (!ParseNumber(g_app.maskAngle, angle) ||
            !ParseNumber(g_app.stagger, stagger))
        { error = GetString(UIStringKey::InvalidType); return false; }
        candidate.animationMaskAngle = Animation::NormalizeAngleDegrees(angle);
        candidate.animationStaggerFraction = stagger;
        candidate.animationStaggerOrder = ComboValue(g_app.staggerOrder, 0);
        break;
    }
    case StandaloneInspectorPage::Presentation:
    {
        candidate.backgroundImageEnabled = SendMessageW(g_app.backgroundEnabled,
            BM_GETCHECK, 0, 0) == BST_CHECKED;
        candidate.backgroundImagePath = WindowText(g_app.backgroundPath);
        candidate.backgroundImageFitMode = static_cast<BackgroundImageFitMode>(
            (std::clamp)(ComboValue(g_app.backgroundFit, 0), 0, 3));
        double opacity = 0.0, scale = 0.0, border = 0.0;
        if (!ParseNumber(g_app.backgroundOpacity, opacity) ||
            !ParseNumber(g_app.backgroundScale, scale) ||
            !ParseNumber(g_app.borderThickness, border))
        { error = GetString(UIStringKey::InvalidType); return false; }
        candidate.backgroundImageOpacity = opacity;
        candidate.backgroundImageScale = scale;
        candidate.borderThickness = border;
        break;
    }
    }
    return ValidateEditorState(candidate, error);
}

void PreviewCurrentPage()
{
    if (g_app.synchronizingControls) return;
    EditorState candidate;
    std::wstring error;
    if (!ReadCurrentPage(candidate, error))
    {
        // Preserve the last valid preview and canonical state while a text
        // field contains an incomplete/invalid intermediate value.
        SetStatus(error, true);
        return;
    }
    const bool animationOnly = g_app.page == StandaloneInspectorPage::Animation;
    if (!PresentPreviewCandidate(candidate, !animationOnly)) return;
    SetStatus(std::wstring(GetString(UIStringKey::Ready)));
    if (animationOnly) InvalidateRect(g_app.curveEditor, nullptr, FALSE);
}

void OpenAngleEditor()
{
    const double opening = PreviewState().animationMaskAngle;
    const auto present = [](double angle)
    {
        const bool previous = g_app.synchronizingControls;
        g_app.synchronizingControls = true;
        wchar_t text[64]{};swprintf_s(text,L"%.1f",
            Animation::NormalizeAngleDegrees(angle));
        SetWindowTextW(g_app.maskAngle,text);
        Standalone::ParametricControls::SetAngleDialValue(g_app.angleDial,angle);
        g_app.synchronizingControls = previous;
        PreviewCurrentPage();
    };
    Standalone::ParametricControls::AngleEditorOptions options;
    options.initialAngle=opening;options.defaultAngle=0.0;options.precision=1;
    options.traditionalChinese=GetUILanguage()==UILanguage::TraditionalChinese;
    options.preview=present;
    double accepted=opening;
    if(Standalone::ParametricControls::ShowAngleEditor(g_app.window,options,
            accepted))
        present(accepted);
}

void CommitCurrentPage()
{
    EditorState candidate;
    std::wstring error;
    if (!ReadCurrentPage(candidate, error)) { SetStatus(error, true); return; }
    if (!CommitCandidate(std::move(candidate), &error))
    { SetStatus(error, true); return; }
    if (g_app.page == StandaloneInspectorPage::Animation)
        g_app.playback.SetProgress(CurrentState().animationProgress / 100.0);
    SetStatus(std::wstring(GetString(UIStringKey::StandaloneApplied)));
    InvalidateRect(g_app.window, &g_app.preview, FALSE);
}

bool ReadPlaybackDuration(double& duration)
{
    const std::wstring text = WindowText(g_app.duration);
    wchar_t* end = nullptr;
    duration = wcstod(text.c_str(), &end);
    return end != text.c_str() && *end == L'\0' &&
        std::isfinite(duration) && duration > 0.0;
}

void PresentPlaybackProgress()
{
    if(g_app.timelineExpanded&&PreviewDashboard())
    {
        PopulateTimelineControls();
        RequestPreviewPresentation(false);
        InvalidateRect(g_app.window,&g_app.timelineRect,FALSE);
        return;
    }
    EditorState candidate = PreviewState();
    candidate.animationProgress = static_cast<int>(std::lround(
        g_app.playback.Progress() * 100.0));
    if (!PresentPreviewCandidate(candidate, false)) return;
    const bool previousSynchronization = g_app.synchronizingControls;
    g_app.synchronizingControls = true;
    SetWindowTextW(g_app.progress,
        std::to_wstring(candidate.animationProgress).c_str());
    g_app.synchronizingControls = previousSynchronization;
}

// A 17 ms WM_TIMER may be rounded up to two Windows scheduler ticks.
// Wake earlier at 60 Hz and gate by elapsed time, never by timer count.
static std::int64_t lastPlaybackFrame=-1;
static void ArmPreviewClock()
{
    lastPlaybackFrame=-1;
    const auto rate=g_app.previewFrameRate;
    SetTimer(g_app.window,1,rate==Application::PreviewFrameRate::Fps60
        ? USER_TIMER_MINIMUM : Application::PreviewWakeIntervalMilliseconds(rate),nullptr);
}

void PlayPreview(Application::TemporalPlaybackController::Motion direction=Application::TemporalPlaybackController::Motion::Forward)
{
    if(g_app.timelineExpanded&&PreviewDashboard())
    {
        const auto* dashboard=PreviewDashboard();
        g_app.playback.SetDuration(dashboard->timelineDurationSeconds);
        g_app.playback.Play();g_app.playbackStartTick=std::chrono::steady_clock::now();
        ArmPreviewClock();return;
    }
    double duration = 0.0;
    if (!ReadPlaybackDuration(duration))
    {
        SetStatus(std::wstring(GetString(UIStringKey::PreviewDuration)) + L" > 0", true);
        return;
    }
    EditorState candidate;
    std::wstring error;
    if (!ReadCurrentPage(candidate, error))
    {
        SetStatus(error, true);
        return;
    }
    if (!PresentPreviewCandidate(candidate, false)) return;
    g_app.playback.SetDuration(duration);
    g_app.playback.SetProgress(candidate.animationProgress / 100.0);
    g_app.playback.Play(direction);
    g_app.playbackStartTick = std::chrono::steady_clock::now();
    // The timer is a bounded presentation wake-up only.  Invalidations are
    // coalesced by Win32 and the latest preview snapshot wins.
    ArmPreviewClock();
}

void PausePreview()
{
    g_app.playback.Pause();
    KillTimer(g_app.window, 1);
}

void StopPreview()
{
    g_app.playback.Stop();
    KillTimer(g_app.window, 1);
    PresentPlaybackProgress();
}

void AdvancePreviewPlayback()
{
    if(g_dataMode||!g_app.playback.NeedsPresentationWakeups()){
        KillTimer(g_app.window,1);
        return;
    }
    const auto now = std::chrono::steady_clock::now();
    const auto elapsed = now - g_app.playbackStartTick;
    if(g_app.previewFrameRate==Application::PreviewFrameRate::Fps60){
        const auto frame=static_cast<std::int64_t>(std::chrono::duration<double>(elapsed).count()*60.);
        if(lastPlaybackFrame==frame)return;
        lastPlaybackFrame=frame;
    }
    if (g_app.playback.AdvanceFromPlayStart(elapsed)) PresentPlaybackProgress();
    if (!g_app.playback.NeedsPresentationWakeups())
    {
        const auto* dashboard=PreviewDashboard();
        if(g_app.timelineExpanded&&dashboard&&dashboard->timelineLoop)
        {g_app.playback.SetProgress(0.0);g_app.playback.Play();
         g_app.playbackStartTick=now;PresentPlaybackProgress();}
        else KillTimer(g_app.window, 1);
    }
}

FunctionEditorDocument MakeFunctionDocument(const EditorState& state)
{
    FunctionEditorDocument document;
    document.inputMode = state.functionInputMode;
    document.expression = state.functionExpression;
    document.piecewise = state.piecewiseFunction;
    document.relationSystem = state.relationSystem;
    document.outputRange = state.functionOutputRange;
    return document;
}

void ApplyFunctionDocument(const FunctionEditorDocument& document, void*)
{
    EditorState candidate = PreviewState();
    candidate.functionInputMode = document.inputMode;
    candidate.functionExpression = document.expression;
    candidate.piecewiseFunction = document.piecewise;
    candidate.relationSystem = document.relationSystem;
    candidate.functionOutputRange = document.outputRange;
    if (!PresentPreviewCandidate(candidate)) return;
    SetStatus(std::wstring(GetString(UIStringKey::Ready)));
}

void OpenFunctionEditor()
{
    ShowFunctionEditor(g_app.window, MakeFunctionDocument(PreviewState()),
        ApplyFunctionDocument, nullptr);
}

void ImportDataFile()
{
    const auto imported = ShowStandaloneImportDialog(g_app.window,
        StandaloneImportMode::LegacySingleSeries);
    if (!imported) return;
    EditorState candidate = PreviewState();
    candidate.data.clear();
    for (std::size_t index = 0; index < imported->legacy.yValues.size(); ++index)
        candidate.data.push_back({static_cast<float>(imported->legacy.yValues[index]),
            ColorRules::PaletteColor(0, index), 100});
    candidate.xData.mode = imported->legacy.xMode;
    if (candidate.xData.mode == XData::Mode::Explicit)
        std::copy(imported->legacy.xValues.begin(), imported->legacy.xValues.end(),
            candidate.xData.values.begin());
    std::wstring error;
    if (!ValidateEditorState(candidate, error)) { SetStatus(error, true); return; }
    g_app.datasetCandidate.reset();
    if (!CommitCandidate(std::move(candidate), &error))
    { SetStatus(error, true); return; }
    PopulateControls();
    SetStatus(std::wstring(GetString(UIStringKey::ImportedData)));
    InvalidateRect(g_app.window, &g_app.preview, FALSE);
}

DataModel::DatasetChartMapping ImportedDatasetMapping(
    const StandaloneImportResult& imported)
{
    DataModel::DatasetChartMapping mapping;
    mapping.mode = DataModel::DatasetChartMappingMode::Explicit;
    if (imported.selection.xColumn)
        mapping.xColumnId = imported.dataset.columns[
            *imported.selection.xColumn].id;
    mapping.yColumnId = imported.dataset.columns[
        imported.selection.yColumn].id;
    for (std::size_t index = 0; index < imported.dataset.columns.size(); ++index)
        if ((!imported.selection.xColumn || index != *imported.selection.xColumn) &&
            index != imported.selection.yColumn &&
            imported.dataset.columns[index].valueType ==
                DataModel::DatasetValueType::Numeric)
            mapping.additionalValueColumnIds.push_back(
                imported.dataset.columns[index].id);
    return mapping;
}

void ImportStandaloneDatasetFile()
{
    const auto imported = ShowStandaloneImportDialog(g_app.window,
        StandaloneImportMode::MainDataset);
    if (!imported) return;

    Application::EditorStateSession::DatasetChartState state{
        imported->dataset, ImportedDatasetMapping(*imported)};
    const auto committed = g_app.session.CommitDatasetChart(state);
    if (!committed.Applied())
    { SetStatus(committed.error, true); return; }
    g_app.datasetCandidate = g_app.session.DatasetChart();
    g_app.RestoreDashboardCandidate();
    g_app.datasetBindingsCandidate = g_app.session.DatasetBindings();
    MarkDocumentDirty();
    RequestPreviewPresentation(true);
    PopulateControls();
    RECT client{}; GetClientRect(g_app.window, &client);
    LayoutControls(client.right, client.bottom);
    SetStatus(L"Complete Dataset imported into the Standalone chart");
}

DataModel::DatasetChartMapping DefaultRegistryMapping(
    const DataModel::TypedDataset& dataset)
{
    DataModel::DatasetChartMapping mapping;
    mapping.mode=DataModel::DatasetChartMappingMode::Explicit;
    for(const auto& column:dataset.columns)
    {
        if(DataModel::SuggestRole(column)!=DataModel::SuggestedRole::Quantitative)continue;
        if(mapping.xColumnId.empty())mapping.xColumnId=column.id;
        else if(mapping.yColumnId.empty())mapping.yColumnId=column.id;
        else break; // Start with one series; additional series remain explicitly selectable.
    }
    if(mapping.yColumnId.empty()&&!mapping.xColumnId.empty())
    {mapping.yColumnId=mapping.xColumnId;mapping.xColumnId.clear();}
    if(KineticChart::kind(dataset)==2&&mapping.xColumnId=="S"&&mapping.yColumnId=="Fitted")
        mapping.groupColumnId="I";
    return mapping;
}

void OpenDatasetManager(std::string selected={})
{
    if(!Standalone::CanChangeDataWorkspaceProject(g_dataWorkspace))return;
    const auto revision=g_app.liveDocument.Revision();
    std::optional<StandaloneDatasetManagerResult> edited;
    if(selected.empty())
        edited=ShowStandaloneDatasetManagerDialog(g_app.window,g_app.session.Datasets(),g_app.session.DatasetBindings());
    else
    {
        edited=StandaloneDatasetManagerResult{g_app.session.Datasets(),g_app.session.DatasetBindings(),true};
        edited->bindings.mainChart=Application::DatasetId{selected};
        Application::SynchronizeDatasetDependencies(edited->registry,edited->bindings);
    }
    if(!edited)return;
    std::optional<Application::EditorStateSession::DatasetChartState> mapped;
    if(edited->chartRequested && edited->bindings.mainChart)
    {
        const auto* record=edited->registry.Resolve(*edited->bindings.mainChart);
        if(!record){SetStatus(L"Dataset binding is unresolved.",true);return;}
        Application::EditorStateSession::DatasetChartState chart;
        if(edited->bindings.mainChart==g_app.session.DatasetBindings().mainChart && g_app.session.DatasetChart())
            chart=*g_app.session.DatasetChart();
        else chart.mapping=DefaultRegistryMapping(record->dataset);
        chart.dataset=record->dataset;
        const bool kinetic=record->revision==1&&KineticChart::matches(chart.dataset,chart.mapping);
        mapped=ShowStandaloneDatasetChartDialog(g_app.window,chart,kinetic?int(ChartType::Line):PreviewState().chartType);
        if(!mapped)return;
    }
    if(revision!=g_app.liveDocument.Revision()){SetStatus(L"Document changed. Reopen Dataset binding.",true);return;}
    const auto begun=g_app.liveDocument.BeginTransaction("Manage Datasets");
    if(!begun.Succeeded()){SetStatus(begun.error,true);return;}
    const auto prepared=g_app.liveDocument.PrepareTransaction(
        [&](Application::BasicSDocumentSnapshot& candidate,std::wstring& error)
        {
            candidate.datasets=edited->registry;
            candidate.datasetBindings=edited->bindings;
            if(edited->bindings.mainChart)
            {
                const auto* record=edited->registry.Resolve(
                    *edited->bindings.mainChart);
                if(!record){error=L"Main Dataset binding is unresolved.";return false;}
                if(mapped){
                    candidate.singleChartDataset=*mapped;
                    if(record->revision==1&&KineticChart::matches(mapped->dataset,mapped->mapping))
                        candidate.singleChart.chartType=int(ChartType::Line);
                }
                else if(candidate.singleChartDataset)candidate.singleChartDataset->dataset=record->dataset;
            }
            return true;
        });
    if(!prepared.Succeeded()){g_app.liveDocument.CancelTransaction();SetStatus(prepared.error,true);return;}
    const auto committed=g_app.liveDocument.CommitTransaction();
    if(!committed.Succeeded()){SetStatus(committed.error,true);return;}
    g_app.datasetCandidate=g_app.session.DatasetChart();
    g_app.datasetBindingsCandidate=g_app.session.DatasetBindings();
    // Publish the committed chart type together with its new dataset mapping.
    if(mapped)(void)g_app.outputSink.Present(CurrentState());
    if(g_dataMode && mapped)SwitchWorkspace(false);
    RequestPreviewPresentation(true);PopulateControls();
    SetStatus(GetUILanguage()==UILanguage::TraditionalChinese?
        L"資料集變更已套用。":L"Dataset changes applied.");
}

void OpenDatasetTransformationWorkspace()
{
    SwitchWorkspace(true);
    Standalone::TransformDataWorkspace(g_dataWorkspace);
}

void EditStandaloneDatasetChart()
{
    const auto& source = PreviewDatasetChart();
    if (!source)
    {
        SetStatus(L"Import a complete Dataset first.", true);
        return;
    }
    const auto edited = ShowStandaloneDatasetChartDialog(g_app.window, *source,
        PreviewState().chartType);
    if (!edited) return;
    g_app.datasetCandidate = *edited;
    RECT client{}; GetClientRect(g_app.window, &client);
    LayoutControls(client.right, client.bottom);
    RequestPreviewPresentation(true);
    SetStatus(L"Dataset chart candidate ready; choose Apply to commit.");
}

void EditStandaloneDatasetOperations()
{
    const auto& source = PreviewDatasetChart();
    if (!source)
    {
        SetStatus(GetUILanguage() == UILanguage::TraditionalChinese
            ? L"\u8acb\u5148\u532f\u5165\u5b8c\u6574 Dataset\u3002"
            : L"Import a complete Dataset first.", true);
        return;
    }
    const auto edited = ShowStandaloneDataOperationsDialog(g_app.window, *source);
    if (!edited) return;
    g_app.datasetCandidate = *edited;
    RequestPreviewPresentation(true);
    SetStatus(GetUILanguage() == UILanguage::TraditionalChinese
        ? L"\u8cc7\u6599\u904b\u7b97\u5019\u9078\u7d50\u679c\u5df2\u5c31\u7dd2\uff1b\u8acb\u6309\u5957\u7528\u4ee5\u63d0\u4ea4\u3002"
        : L"Data operation candidate ready; choose Apply to commit.");
}

void BrowseBackground()
{
    wchar_t path[MAX_PATH]{};
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.hwndOwner = g_app.window;
    dialog.lpstrFilter = L"Images\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff\0All files\0*.*\0";
    dialog.lpstrFile = path; dialog.nMaxFile = MAX_PATH;
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&dialog)) SetWindowTextW(g_app.backgroundPath, path);
}

enum class ResourcePathDirection { ForSave, ForOpen };

void TransformResourcePath(EditorState& state,
    const std::filesystem::path& projectPath, ResourcePathDirection direction)
{
    if (state.backgroundImagePath.empty()) return;
    std::filesystem::path resource(state.backgroundImagePath);
    state.backgroundImagePath = (direction == ResourcePathDirection::ForOpen
        ? Application::ResolveProjectResourcePath(resource, projectPath)
        : Application::MakeProjectRelativeResourcePath(resource, projectPath)).wstring();
}

template<class Visitor>
void VisitProjectImages(Application::BasicSDocumentSnapshot& snapshot, Visitor visit)
{
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    visit(snapshot.singleChart,zh?L"視覺化":L"Visualization");
    if(snapshot.dashboard) for(auto& card:snapshot.dashboard->cards)
        visit(card.chart,(zh?L"儀表板 #":L"Dashboard #")+std::to_wstring(card.slot+1)+L" "+card.title);
    auto& store=snapshot.workflow.instances;
    auto label=[zh](const auto& id){
        const auto& key=id.Value();
        return (zh?L"工作流程 ":L"Workflow ")+std::wstring(key.begin(),key.end());
    };
    for(const auto& [id,item]:store.DataResources()){
        if(auto editor=std::any_cast<EditorState>(&item.editorSnapshot)){
            auto copy=*editor;
            visit(copy,label(id));
            if(copy.backgroundImagePath!=editor->backgroundImagePath)
                (void)store.SetDataEditorSnapshot(id,std::move(copy));
        }
    }
    for(const auto& [id,item]:store.VisualInstances())
        if(auto editor=std::any_cast<EditorState>(&store.FindVisual(id)->editorSnapshot))
            visit(*editor,label(id));
}

void TransformSnapshotResourcePaths(Application::BasicSDocumentSnapshot& snapshot,
    const std::filesystem::path& projectPath, ResourcePathDirection direction)
{
    VisitProjectImages(snapshot,[&](EditorState& state,const auto&){
        TransformResourcePath(state,projectPath,direction);
    });
}

std::wstring ProjectDialogFilter()
{
    std::wstring filter(GetString(UIStringKey::BasicSProject));
    filter += L" (*.bspj)";
    filter.push_back(L'\0');
    filter += L"*.bspj";
    filter.push_back(L'\0');
    filter.push_back(L'\0');
    return filter;
}

#ifdef BASIC_S_NATIVE_PROBE
static std::filesystem::path probeProjectPath;
#endif
std::optional<std::filesystem::path> SelectProjectPath(bool save)
{
#ifdef BASIC_S_NATIVE_PROBE
    if(!probeProjectPath.empty())return probeProjectPath;
#endif
    std::array<wchar_t, 32768> path{};
    const std::wstring filter = ProjectDialogFilter();
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.hwndOwner = g_app.window;
    dialog.lpstrFilter = filter.c_str();
    dialog.lpstrFile = path.data();
    dialog.nMaxFile = static_cast<DWORD>(path.size());
    dialog.lpstrDefExt = L"bspj";
    dialog.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR |
        (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    const BOOL accepted = save ? GetSaveFileNameW(&dialog) :
        GetOpenFileNameW(&dialog);
    return accepted ? std::optional<std::filesystem::path>(path.data()) :
        std::nullopt;
}

void ShowProjectError(UIStringKey titleKey,
    const Application::ProjectSerializerResult& result)
{
    UIStringKey detail = UIStringKey::InvalidBasicSProject;
    if (result.status == Application::ProjectSerializerStatus::UnsupportedSchema)
        detail = UIStringKey::UnsupportedProjectVersion;
    std::wstring message(GetString(detail));
    if (!result.diagnostic.empty())
    {
        message += L"\n\n";
        message.append(result.diagnostic.begin(), result.diagnostic.end());
    }
    MessageBoxW(g_app.window, message.c_str(), GetString(titleKey).data(),
        MB_OK | MB_ICONERROR);
}

void RefreshAfterDocumentReplacement()
{
    g_app.workflowEditor.Clear();
    g_app.playback.Stop();
    KillTimer(g_app.window, 1);
    (void)g_app.outputSink.Present(CurrentState());
    g_app.datasetCandidate = g_app.session.DatasetChart();
    g_app.RestoreDashboardCandidate();
    g_app.datasetBindingsCandidate = g_app.session.DatasetBindings();
    g_app.previewChartDirty = true;
    PopulateControls();
    UpdateContext();
    UpdateDocumentTitle();
    RequestPreviewPresentation(true);
}

bool RestoreStandaloneChartHistory(bool redo)
{
    const bool changed = redo ? g_app.liveDocument.Redo() :
        g_app.liveDocument.Undo();
    if (!changed) return false;
    g_app.datasetCandidate = g_app.session.DatasetChart();
    g_app.RestoreDashboardCandidate();
    g_app.datasetBindingsCandidate = g_app.session.DatasetBindings();
    (void)g_app.outputSink.Present(CurrentState());
    g_app.previewChartDirty = true;
    PopulateControls();
    SynchronizeDashboardChromeVisibility();
    RequestPreviewPresentation(true);
    UpdateDocumentTitle();
    RECT bounds{};GetClientRect(g_app.window,&bounds);LayoutControls(bounds.right,bounds.bottom);
    return true;
}

bool StandaloneWorkflowHistoryCommand(bool redo, void*)
{
    return RestoreStandaloneChartHistory(redo);
}

bool SaveProjectTo(const std::filesystem::path& path)
{
    auto snapshot = g_app.liveDocument.Capture();
    TransformSnapshotResourcePaths(snapshot, path, ResourcePathDirection::ForSave);
    const auto result = Application::ProjectSerializer::Save(snapshot, path);
    if (!result.IsSuccess())
    {
        ShowProjectError(UIStringKey::SaveFailed, result);
        return false;
    }
    g_app.document.MarkSaved(std::filesystem::absolute(path).lexically_normal());
    g_app.liveDocument.MarkSavepoint();
    UpdateDocumentTitle();
    return true;
}

bool SaveProjectAs()
{
    const auto path = SelectProjectPath(true);
    return path && SaveProjectTo(*path);
}

bool SaveProject()
{
    return g_app.document.Path() ? SaveProjectTo(*g_app.document.Path()) :
        SaveProjectAs();
}

bool ConfirmUnsavedChanges()
{
    if (!g_app.document.IsDirty()) return true;
    TASKDIALOG_BUTTON buttons[]{
        {1001, GetString(UIStringKey::SaveProject).data()},
        {1002, GetString(UIStringKey::DontSave).data()}};
    TASKDIALOGCONFIG config{sizeof(config)};
    config.hwndParent = g_app.window;
    config.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_POSITION_RELATIVE_TO_WINDOW;
    config.dwCommonButtons = TDCBF_CANCEL_BUTTON;
    config.pszWindowTitle = GetString(UIStringKey::UnsavedChanges).data();
    config.pszMainInstruction = GetString(UIStringKey::UnsavedChanges).data();
    config.pszContent = GetString(UIStringKey::SaveChangesBeforeContinuing).data();
    config.cButtons = static_cast<UINT>(std::size(buttons));
    config.pButtons = buttons;
    config.nDefaultButton = 1001;
    int selected = IDCANCEL;
    if (FAILED(TaskDialogIndirect(&config, &selected, nullptr, nullptr)))
    {
        const int fallback = MessageBoxW(g_app.window,
            GetString(UIStringKey::SaveChangesBeforeContinuing).data(),
            GetString(UIStringKey::UnsavedChanges).data(),
            MB_YESNOCANCEL | MB_ICONWARNING);
        selected = fallback == IDYES ? 1001 : fallback == IDNO ? 1002 : IDCANCEL;
    }
    const auto choice = selected == 1001 ? Application::UnsavedChangesChoice::Save :
        selected == 1002 ? Application::UnsavedChangesChoice::DontSave :
        Application::UnsavedChangesChoice::Cancel;
    return Application::MayContinueDestructiveAction(choice,
        choice == Application::UnsavedChangesChoice::Save && SaveProject());
}

void CloseDocumentEditors()
{
    AssistantPane::clearDocument();
    // Hidden pages retain renderer resources and references into the old registry.
    Scientific3D::DisposeView();
    CloseMatrixEditor();
    CloseCompositeEditor();
    Scientific3D::DisposeModel();
    HideFlowTools();flowPage=nullptr;flowPausedPreview.reset();
    CloseWorkflowWindow();
    CloseFunctionEditor();
}

void NewProject()
{
    if (!ConfirmUnsavedChanges()) return;
    Application::EditorStateSession defaultEditor;
    Application::WorkflowDocumentController defaultWorkflow(
        Workflow::WorkflowId{"standalone.workflow"});
    const auto snapshot = Application::CaptureBasicSDocument(
        defaultEditor, defaultWorkflow);
    CloseDocumentEditors();
    const auto restored = g_app.liveDocument.RestoreSnapshot(snapshot);
    if (!restored.Succeeded()) return;
    GetSharedImageResourceCache().Clear();
    g_app.document.ResetUntitled();
    RefreshAfterDocumentReplacement();
}

// Open is non-destructive. Only an explicit file choice creates an undoable edit.
void CheckProjectImages(Application::BasicSDocumentSnapshot& snapshot,bool automatic)
{
    const auto epoch=g_app.liveDocument.Revision();
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    auto title=zh?L"專案背景圖片":L"Project background images";
    std::map<std::wstring,std::wstring> refs;
    VisitProjectImages(snapshot,[&](const EditorState& chart,const std::wstring& object){
        if(ShouldRequestBackgroundImageResource({chart.backgroundImageEnabled!=0,
            chart.backgroundImagePath,chart.backgroundImageOpacity})){
            auto& owners=refs[chart.backgroundImagePath];
            if(!owners.empty())owners+=L", ";
            owners+=object;
        }
    });
    std::vector<std::wstring> missing;
    for(const auto& [path,owners]:refs){
        // Preflight also visits off-page cards. Keep at most one decoded image
        // alive here, independent of the cache for actually rendered charts.
        try {
            ImageResourceCache probe;
            auto image=probe.Resolve(path);
            if(!image||!image->IsValid())missing.push_back(path);
        } catch(const std::bad_alloc&) {
            missing.push_back(path);
        }
    }
    if(missing.empty()){
        if(!automatic)MessageBoxW(g_app.window,zh?L"未發現遺失的使用中圖片。":L"No missing active images.",title,MB_OK);
        return;
    }
    size_t index=0;
    if(!automatic && missing.size()>1){
        HMENU menu=CreatePopupMenu();
        if(!menu)return;
        for(size_t i=0;i<missing.size();++i)
            AppendMenuW(menu,MF_STRING,i+1,(std::to_wstring(i+1)+L"  "+missing[i]).c_str());
        POINT p{};GetCursorPos(&p);
        auto n=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,g_app.window,nullptr);
        DestroyMenu(menu);
        if(!n)return;
        index=n-1;
    }
    const auto& original=missing[index];
    auto text=(zh?L"遺失或無法解碼的背景圖片數量：":L"Missing or unreadable background images: ")
        +std::to_wstring(missing.size())+L"\n"+refs.at(original)+L"\n"+original+
        (zh?L"\n\n要重新定位上述引用嗎？選否保留原參照。可從檔案選單逐一修復。":
            L"\n\nRelink the listed references? No keeps the original path. Use File to review remaining images.");
    if(MessageBoxW(g_app.window,text.c_str(),title,MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)!=IDYES)return;
    wchar_t file[32768]{};
    OPENFILENAMEW dlg{sizeof(dlg)};dlg.hwndOwner=g_app.window;
    dlg.lpstrFilter=L"Images\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff\0All files\0*.*\0";
    dlg.lpstrFile=file;dlg.nMaxFile=32768;
    dlg.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&dlg))return;
    bool valid=false;
    try {
        ImageResourceCache probe;
        auto replacement=probe.Resolve(file);
        valid=replacement && replacement->IsValid();
    } catch(const std::bad_alloc&) {}
    if(!valid){
        MessageBoxW(g_app.window,zh?L"無法解碼，已保留原參照。":L"Cannot decode image. Original path retained.",title,MB_ICONERROR);
        return;
    }
    auto& live=g_app.liveDocument;
    if(epoch!=live.Revision()){SetStatus(L"Document changed. Retry.",true);return;}
    auto status=live.BeginTransaction("Relink background image");
    if(!status.Succeeded()){SetStatus(status.error,true);return;}
    status=live.PrepareTransaction([&](Application::BasicSDocumentSnapshot& candidate,std::wstring& error){
        bool changed=false;
        VisitProjectImages(candidate,[&](EditorState& chart,const auto&){
            if(chart.backgroundImagePath==original&&chart.backgroundImageEnabled&&chart.backgroundImageOpacity>0){
                chart.backgroundImagePath=file;changed=true;
            }
        });
        if(!changed)error=L"Resource changed";
        return changed;
    });
    if(status.Succeeded())status=live.CommitTransaction();
    if(!status.Succeeded()){live.CancelTransaction();SetStatus(status.error,true);return;}
    GetSharedImageResourceCache().Clear();
    RefreshAfterDocumentReplacement();
    SetStatus(original+L" → "+file);
}

void OpenProject()
{
    if (!ConfirmUnsavedChanges()) return;
    const auto path = SelectProjectPath(false);
    if (!path) return;
    Application::BasicSDocumentSnapshot snapshot;
    const auto loaded = Application::ProjectSerializer::Load(*path, snapshot);
    if (!loaded.IsSuccess())
    {
        ShowProjectError(UIStringKey::OpenFailed, loaded);
        return;
    }
    TransformSnapshotResourcePaths(snapshot, *path, ResourcePathDirection::ForOpen);
    CloseDocumentEditors();
    const auto restored = g_app.liveDocument.RestoreSnapshot(snapshot);
    if (!restored.Succeeded())
    {
        Application::ProjectSerializerResult result{
            Application::ProjectSerializerStatus::InvalidSnapshot, "restore failed"};
        ShowProjectError(UIStringKey::OpenFailed, result);
        return;
    }
    g_app.document.MarkOpened(std::filesystem::absolute(*path).lexically_normal());
    GetSharedImageResourceCache().Clear();
    RefreshAfterDocumentReplacement();
    CheckProjectImages(snapshot,true);
}

void ApplyStyleCandidate(const EditorState& candidate, void*)
{
    if (!PresentPreviewCandidate(candidate)) return;
    SetStatus(std::wstring(GetString(UIStringKey::Ready)));
}

void OpenStyleEditor()
{
    ShowStandaloneStyleDialog(g_app.window, PreviewState(),
        ApplyStyleCandidate, nullptr);
}

void OpenPresentationEditor()
{
    const auto presentation=ResolveStandaloneDatasetPresentation();
    ShowStandalonePresentationDialog(g_app.window,PreviewState(),
        presentation?&*presentation:nullptr,ApplyStyleCandidate,nullptr);
}

void ApplyDashboardCardStyleCandidate(const EditorState& candidate,void* context)
{
    if(!context||!g_app.dashboardCandidate)return;
    const auto& cardId=*static_cast<const std::string*>(context);
    const auto card=std::find_if(g_app.dashboardCandidate->cards.begin(),
        g_app.dashboardCandidate->cards.end(),[&](const auto& value)
        {return value.stableId==cardId;});
    if(card==g_app.dashboardCandidate->cards.end())return;
    g_app.dashboardSourceRevision.reset();
    card->chart=candidate;
    RequestPreviewPresentation(true);
    SetStatus(L"Dashboard card candidate updated; choose Apply to commit.");
}

void OpenDashboardCardStyleEditor(bool presentation)
{
    if(!g_app.dashboardCandidate||g_app.selectedDashboardCard.empty())return;
    std::string cardId=g_app.selectedDashboardCard;
    const auto card=std::find_if(g_app.dashboardCandidate->cards.begin(),
        g_app.dashboardCandidate->cards.end(),[&](const auto& value)
        {return value.stableId==cardId;});
    if(card==g_app.dashboardCandidate->cards.end())return;
    if(presentation)
        ShowStandalonePresentationDialog(g_app.window,card->chart,nullptr,
            ApplyDashboardCardStyleCandidate,&cardId);
    else
        ShowStandaloneStyleDialog(g_app.window,card->chart,
            ApplyDashboardCardStyleCandidate,&cardId);
}

#include "DashboardBatch.inl"
void ShowDashboardMenu(std::optional<POINT> contextPoint={})
{
    enum : UINT { EnableTwoByTwo=51001,EnableThreeAboveTwoBelow,
        EnableTwoAboveThreeBelow,EnableMainWithSide, AddCurrent,
        AddFromGallery, UpdateSelected, ChangeSelectedChart, DuplicateSelected,
        RemoveSelected,EditSelectedStyle,EditSelectedPresentation,
        SelectFirst, SelectSecond,
        SelectThird, SelectFourth, DashboardSizePreview, DashboardSizeHd,
        DashboardSizeFullHd, StaggerOff, StaggerForward, StaggerReverse,
        StaggerCenterOut, MultiGrouped, MultiStacked, MultiPercent,
        MultiOverlay,MultiFaceted,MultiSideBySidePies,MultiConcentricRings,
        MultiCommonBins,MultiDifference,ExportSelectedCard,
        ExportSelectedCardSvg,DisableDashboard };
    constexpr UINT DatasetCommandBase=52000;
    constexpr UINT MultiDatasetCommandBase=53000;
    constexpr UINT EditSourceCommandBase=54000;
    constexpr UINT MoveSourceUpCommandBase=55000;
    constexpr UINT MoveSourceDownCommandBase=56000;
    HMENU menu=CreatePopupMenu(); if(!menu)return;
    AppendMenuW(menu,MF_STRING,50980,GetUILanguage()==UILanguage::TraditionalChinese?
        L"\u591a\u8b8a\u6578\u6563\u9ede\u5716\u2026":L"Explore scatter pairs...");
    const auto& label=Standalone::DashboardMenu::Labels(
        GetUILanguage()==UILanguage::TraditionalChinese);
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    AppendMenuW(menu,MF_STRING,EnableTwoByTwo,zh?L"2 × 2":L"2 × 2");
    AppendMenuW(menu,MF_STRING,EnableThreeAboveTwoBelow,
        zh?L"上三下二":L"Three Above / Two Below");
    AppendMenuW(menu,MF_STRING,EnableTwoAboveThreeBelow,
        zh?L"上二下三":L"Two Above / Three Below");
    AppendMenuW(menu,MF_STRING,EnableMainWithSide,
        zh?L"主圖 + 側邊圖":L"Main Chart + Side Charts");
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING,AddCurrent,label[2]);
    AppendMenuW(menu,MF_STRING,AddFromGallery,label[3]);
    AppendMenuW(menu,MF_STRING,UpdateSelected,label[4]);
    AppendMenuW(menu,MF_STRING,ChangeSelectedChart,label[5]);
    AppendMenuW(menu,MF_STRING,EditSelectedStyle,L"Edit Card Style...");
    AppendMenuW(menu,MF_STRING,EditSelectedPresentation,
        L"Edit Card Title / Legend...");
    AppendMenuW(menu,MF_STRING,DuplicateSelected,
        zh?L"複製選取卡片":L"Duplicate Selected Card");
    HMENU datasetMenu=CreatePopupMenu();
    std::vector<Application::DatasetId> datasetCommands;
    if(datasetMenu)
    {
        for(const auto& id:g_app.session.Datasets().OrderedIds())
            if(const auto* record=g_app.session.Datasets().Resolve(id))
            {
                const UINT item=DatasetCommandBase+
                    static_cast<UINT>(datasetCommands.size());
                AppendMenuW(datasetMenu,MF_STRING,item,record->displayName.c_str());
                datasetCommands.push_back(id);
            }
        if(datasetCommands.empty())AppendMenuW(datasetMenu,MF_STRING|MF_GRAYED,
            DatasetCommandBase,zh?L"沒有可用資料集":L"No Datasets available");
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(datasetMenu),
            zh?L"變更資料集":L"Change Dataset");
    }
    HMENU multiDatasetMenu=CreatePopupMenu();
    if(multiDatasetMenu)
    {
        std::size_t sourceIndex=0;
        for(const auto& id:g_app.session.Datasets().OrderedIds())
            if(const auto* record=g_app.session.Datasets().Resolve(id))
            {
                AppendMenuW(multiDatasetMenu,MF_STRING,
                    MultiDatasetCommandBase+static_cast<UINT>(sourceIndex++),
                    record->displayName.c_str());
            }
        if(sourceIndex==0)AppendMenuW(multiDatasetMenu,MF_STRING|MF_GRAYED,
            MultiDatasetCommandBase,zh?L"沒有可用資料集":L"No Datasets available");
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(multiDatasetMenu),
            zh?L"切換比較資料來源":L"Toggle Comparison Source");
    }
    HMENU modeMenu=CreatePopupMenu();
    if(modeMenu)
    {
        const auto* currentDashboard=g_app.dashboardCandidate?
            &*g_app.dashboardCandidate:(g_app.session.Dashboard()?
                &*g_app.session.Dashboard():nullptr);
        const Application::DashboardCard* currentCard=nullptr;
        if(currentDashboard)
        {const auto found=std::find_if(currentDashboard->cards.begin(),
            currentDashboard->cards.end(),[&](const auto& card)
            {return card.stableId==g_app.selectedDashboardCard;});
         if(found!=currentDashboard->cards.end())currentCard=&*found;}
        const auto capability=currentCard?DataModel::MultiDatasetCapabilityFor(
            static_cast<ChartType>(currentCard->chart.chartType),
            currentCard->chart.polarStyle):DataModel::ChartMultiDatasetCapability{};
        const auto appendMode=[&](DataModel::MultiDatasetPresentationMode mode,
            UINT item,const wchar_t* text)
        {if(std::find(capability.supportedModes.begin(),capability.supportedModes.end(),
                mode)!=capability.supportedModes.end())
             AppendMenuW(modeMenu,MF_STRING,item,text);};
        appendMode(DataModel::MultiDatasetPresentationMode::Grouped,MultiGrouped,L"Grouped");
        appendMode(DataModel::MultiDatasetPresentationMode::Stacked,MultiStacked,L"Stacked");
        appendMode(DataModel::MultiDatasetPresentationMode::PercentStacked,MultiPercent,L"100% Stacked");
        appendMode(DataModel::MultiDatasetPresentationMode::Overlay,MultiOverlay,L"Overlay");
        appendMode(DataModel::MultiDatasetPresentationMode::Faceted,MultiFaceted,L"Faceted");
        appendMode(DataModel::MultiDatasetPresentationMode::SideBySidePies,MultiSideBySidePies,L"Side-by-Side Pies");
        appendMode(DataModel::MultiDatasetPresentationMode::ConcentricRings,MultiConcentricRings,L"Concentric Donut Rings");
        appendMode(DataModel::MultiDatasetPresentationMode::CommonBins,MultiCommonBins,L"Common Bins");
        appendMode(DataModel::MultiDatasetPresentationMode::Difference,MultiDifference,L"Difference");
        if(GetMenuItemCount(modeMenu)==0)AppendMenuW(modeMenu,MF_STRING|MF_GRAYED,
            MultiGrouped,L"No supported Multi-Dataset mode");
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(modeMenu),
            zh?L"多資料集模式":L"Multi-Dataset Mode");
    }
    HMENU editSourceMenu=CreatePopupMenu();
    if(editSourceMenu)
    {
        const auto* currentDashboard=g_app.dashboardCandidate?
            &*g_app.dashboardCandidate:(g_app.session.Dashboard()?
                &*g_app.session.Dashboard():nullptr);
        std::size_t sourceIndex=0;
        if(currentDashboard)
        {const auto card=std::find_if(currentDashboard->cards.begin(),
            currentDashboard->cards.end(),[&](const auto& value)
            {return value.stableId==g_app.selectedDashboardCard;});
         if(card!=currentDashboard->cards.end())
            for(const auto& source:card->multiDatasetSources)
            {const auto* record=g_app.session.Datasets().Resolve(source.datasetId);
             const std::wstring text=record?record->displayName:
                 std::wstring(source.datasetId.value.begin(),source.datasetId.value.end());
             HMENU sourceMenu=CreatePopupMenu();
             if(sourceMenu)
             {AppendMenuW(sourceMenu,MF_STRING,
                  EditSourceCommandBase+static_cast<UINT>(sourceIndex),L"Edit Mapping...");
              AppendMenuW(sourceMenu,MF_STRING|(sourceIndex==0?MF_GRAYED:0),
                  MoveSourceUpCommandBase+static_cast<UINT>(sourceIndex),L"Move Earlier");
              AppendMenuW(sourceMenu,MF_STRING|(
                  sourceIndex+1==card->multiDatasetSources.size()?MF_GRAYED:0),
                  MoveSourceDownCommandBase+static_cast<UINT>(sourceIndex),L"Move Later");
              AppendMenuW(editSourceMenu,MF_POPUP,
                  reinterpret_cast<UINT_PTR>(sourceMenu),text.c_str());}
             ++sourceIndex;}}
        if(sourceIndex==0)AppendMenuW(editSourceMenu,MF_STRING|MF_GRAYED,
            EditSourceCommandBase,L"No comparison sources");
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(editSourceMenu),
            L"Edit Source Mapping");
    }
    AppendMenuW(menu,MF_STRING,ExportSelectedCard,L"Export This Card as PNG...");
    AppendMenuW(menu,MF_STRING,ExportSelectedCardSvg,L"Export This Card as SVG...");
    AppendMenuW(menu,MF_STRING,RemoveSelected,label[6]);
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING,SelectFirst,label[7]);
    AppendMenuW(menu,MF_STRING,SelectSecond,label[8]);
    AppendMenuW(menu,MF_STRING,SelectThird,label[9]);
    AppendMenuW(menu,MF_STRING,SelectFourth,label[10]);
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING,DashboardSizePreview,label[11]);
    AppendMenuW(menu,MF_STRING,DashboardSizeHd,label[12]);
    AppendMenuW(menu,MF_STRING,DashboardSizeFullHd,label[13]);
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING,StaggerOff,label[14]);
    AppendMenuW(menu,MF_STRING,StaggerForward,label[15]);
    AppendMenuW(menu,MF_STRING,StaggerReverse,label[16]);
    AppendMenuW(menu,MF_STRING,StaggerCenterOut,label[17]);
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING,DisableDashboard,label[18]);
    RECT anchor{};GetWindowRect(g_app.dashboardButton,&anchor);
    const int menuX=contextPoint?contextPoint->x:anchor.left;
    const int menuY=contextPoint?contextPoint->y:anchor.bottom;
    const UINT command=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_LEFTALIGN|TPM_TOPALIGN,
        menuX,menuY,0,g_app.window,nullptr);DestroyMenu(menu);
    if(!command)return;
    if(command==50980){ExploreDashboardPairs();return;}
    g_app.dashboardSourceRevision.reset();
    if(command==DisableDashboard){g_app.dashboardCandidate.reset();
        g_app.datasetBindingsCandidate.dashboardCards.clear();
        g_app.selectedDashboardCard.clear();g_app.selectedDashboardCards.clear();
        SynchronizeDashboardChromeVisibility();
        RequestPreviewPresentation(true);return;}
    if(command>=EnableTwoByTwo&&command<=EnableMainWithSide)
    {
        if(!g_app.dashboardCandidate)
            g_app.dashboardCandidate=Application::DashboardState{};
        auto& candidate=*g_app.dashboardCandidate;
        const auto desired=command==EnableThreeAboveTwoBelow
            ? Application::DashboardLayout::ThreeAboveTwoBelow:
            command==EnableTwoAboveThreeBelow
            ? Application::DashboardLayout::TwoAboveThreeBelow:
            command==EnableMainWithSide
            ? Application::DashboardLayout::MainWithSideCharts:
              Application::DashboardLayout::TwoByTwo;
        const std::size_t desiredCapacity=Application::DashboardLayoutCapacity(desired);
        if(candidate.cards.size()>desiredCapacity)
        {SetStatus(GetUILanguage()==UILanguage::TraditionalChinese?
            L"請先移除儀表板卡片，再切換為較小佈局。":
            L"Remove Dashboard cards before choosing the smaller layout.",true);return;}
        candidate.layout=desired;
        for(std::size_t index=0;index<candidate.cards.size();++index)
            candidate.cards[index].slot=static_cast<std::uint32_t>(index);
    }
    if(!g_app.dashboardCandidate) g_app.dashboardCandidate=Application::DashboardState{};
    auto& dashboard=*g_app.dashboardCandidate;
    const std::size_t capacity=Application::DashboardLayoutCapacity(dashboard.layout);
    const auto selectIndex=[&](std::size_t index){if(index<dashboard.cards.size())
    {g_app.selectedDashboardCard=dashboard.cards[index].stableId;
     g_app.selectedDashboardCards={g_app.selectedDashboardCard};}};
    if(command>=SelectFirst&&command<=SelectFourth)
        selectIndex(command-SelectFirst);
    if(command==DashboardSizePreview)
    {
        dashboard.width=(std::max)(64,
            static_cast<int>(g_app.preview.right-g_app.preview.left));
        dashboard.height=(std::max)(64,
            static_cast<int>(g_app.preview.bottom-g_app.preview.top));
    }
    else if(command==DashboardSizeHd)
    { dashboard.width=1280; dashboard.height=720; }
    else if(command==DashboardSizeFullHd)
    { dashboard.width=1920; dashboard.height=1080; }
    else if(command>=StaggerOff&&command<=StaggerCenterOut)
    {
        dashboard.staggerFraction=command==StaggerOff?0.0:0.6;
        dashboard.staggerOrder=command==StaggerReverse?1:
            command==StaggerCenterOut?2:0;
    }
    auto selected=std::find_if(dashboard.cards.begin(),dashboard.cards.end(),
        [&](const auto& card){return card.stableId==g_app.selectedDashboardCard;});
    const auto chooseDashboardChart=[&](EditorState& chart)->bool
    {
        ChartType current=ChartType::Bar;
        (void)TryGetSupportedChartType(chart.chartType,current);
        const auto& dataset=PreviewDatasetChart();
        const auto selectedChart=Standalone::ShowChartGallery(g_app.window,
            {current,chart.polarStyle},dataset?&dataset->dataset:nullptr,
            dataset?&dataset->mapping:nullptr,
            GetUILanguage()==UILanguage::TraditionalChinese);
        if(!selectedChart)return false;
        chart.chartType=static_cast<int>(selectedChart->type);
        if(selectedChart->type==ChartType::Polar)
            chart.polarStyle=selectedChart->subtype;
        return true;
    };
    if(command==AddCurrent||command==AddFromGallery)
    {
        const auto& dataset=PreviewDatasetChart();
        if(!dataset||dashboard.cards.size()>=capacity)
        {SetStatus(L"Dashboard needs a Dataset and an available slot.",true);return;}
        EditorState chart=PreviewState();
        if(command==AddFromGallery&&!chooseDashboardChart(chart))return;
        std::uint32_t slot=0;while(std::any_of(dashboard.cards.begin(),dashboard.cards.end(),
            [&](const auto& card){return card.slot==slot;}))++slot;
        std::string id;for(std::uint64_t suffix=1;;++suffix)
        {id="dashboard.card."+std::to_string(static_cast<unsigned long long>(
            g_app.session.Revision()))+"."+std::to_string(suffix);
         if(std::none_of(dashboard.cards.begin(),dashboard.cards.end(),
            [&](const auto& card){return card.stableId==id;}))break;}
        dashboard.cards.push_back({id,slot,true,L"",std::move(chart),dataset->mapping});
        if(!g_app.datasetBindingsCandidate.mainChart)
        {SetStatus(L"The current chart has no canonical Dataset binding.",true);
         dashboard.cards.pop_back();return;}
        g_app.datasetBindingsCandidate.dashboardCards[id]=
            *g_app.datasetBindingsCandidate.mainChart;
        g_app.selectedDashboardCard=id;
        g_app.selectedDashboardCards={id};
    }
    else if(command==UpdateSelected&&selected!=dashboard.cards.end())
    {
        selected->chart=PreviewState();
        if(const auto& dataset=PreviewDatasetChart())selected->mapping=dataset->mapping;
        if(g_app.datasetBindingsCandidate.mainChart)
            g_app.datasetBindingsCandidate.dashboardCards[selected->stableId]=
                *g_app.datasetBindingsCandidate.mainChart;
    }
    else if(command==ChangeSelectedChart&&selected!=dashboard.cards.end())
    {
        if(!chooseDashboardChart(selected->chart))return;
    }
    else if(command==EditSelectedStyle&&selected!=dashboard.cards.end())
    {OpenDashboardCardStyleEditor(false);return;}
    else if(command==EditSelectedPresentation&&selected!=dashboard.cards.end())
    {OpenDashboardCardStyleEditor(true);return;}
    else if(command==DuplicateSelected&&selected!=dashboard.cards.end())
    {
        if(dashboard.cards.size()>=capacity)
        {SetStatus(L"The current Dashboard layout has no free slot.",true);return;}
        auto duplicate=*selected;
        std::uint32_t slot=0;while(std::any_of(dashboard.cards.begin(),dashboard.cards.end(),
            [&](const auto& card){return card.slot==slot;}))++slot;
        duplicate.slot=slot;duplicate.usesExplicitPlacement=false;
        for(std::uint64_t suffix=1;;++suffix)
        {
            duplicate.stableId=selected->stableId+".copy."+std::to_string(suffix);
            if(std::none_of(dashboard.cards.begin(),dashboard.cards.end(),
                [&](const auto& card){return card.stableId==duplicate.stableId;}))break;
        }
        const auto sourceBinding=g_app.datasetBindingsCandidate.dashboardCards.find(
            selected->stableId);
        if(sourceBinding==g_app.datasetBindingsCandidate.dashboardCards.end())
        {SetStatus(L"The selected card has no Dataset binding.",true);return;}
        g_app.datasetBindingsCandidate.dashboardCards[duplicate.stableId]=
            sourceBinding->second;
        g_app.selectedDashboardCard=duplicate.stableId;
        g_app.selectedDashboardCards={duplicate.stableId};
        dashboard.cards.push_back(std::move(duplicate));
    }
    else if(command>=DatasetCommandBase&&
        command<DatasetCommandBase+datasetCommands.size()&&
        selected!=dashboard.cards.end())
    {
        const auto& id=datasetCommands[command-DatasetCommandBase];
        const auto* record=g_app.session.Datasets().Resolve(id);
        if(!record){SetStatus(L"The selected Dataset is unavailable.",true);return;}
        auto mapping=DefaultRegistryMapping(record->dataset);
        if(!DataModel::ResolveDatasetChartView(record->dataset,mapping).IsReady())
        {SetStatus(L"The selected Dataset has no compatible default chart mapping.",true);return;}
        selected->mapping=std::move(mapping);
        selected->multiDatasetSources.clear();
        g_app.datasetBindingsCandidate.dashboardCards[selected->stableId]=id;
    }
    else if(command>=MultiDatasetCommandBase&&
        command<MultiDatasetCommandBase+g_app.session.Datasets().OrderedIds().size()&&
        selected!=dashboard.cards.end())
    {
        const auto& ordered=g_app.session.Datasets().OrderedIds();
        const auto& id=ordered[command-MultiDatasetCommandBase];
        auto found=std::find_if(selected->multiDatasetSources.begin(),
            selected->multiDatasetSources.end(),[&](const auto& source)
            {return source.datasetId==id;});
        if(found!=selected->multiDatasetSources.end())
            selected->multiDatasetSources.erase(found);
        else
        {
            if(selected->multiDatasetSources.empty())
            {
                const auto base=g_app.datasetBindingsCandidate.dashboardCards.find(
                    selected->stableId);
                if(base!=g_app.datasetBindingsCandidate.dashboardCards.end())
                    selected->multiDatasetSources.push_back({base->second,
                        selected->mapping});
            }
            const auto* record=g_app.session.Datasets().Resolve(id);
            if(!record){SetStatus(L"The selected Dataset is unavailable.",true);return;}
            selected->multiDatasetSources.push_back({id,
                DefaultRegistryMapping(record->dataset)});
        }
        if(selected->multiDatasetSources.size()<2)
            selected->multiDatasetSources.clear();
    }
    else if(command>=MultiGrouped&&command<=MultiDifference&&
        selected!=dashboard.cards.end())
    {
        using M=DataModel::MultiDatasetPresentationMode;
        selected->multiDatasetMode=command==MultiStacked?M::Stacked:
            command==MultiPercent?M::PercentStacked:
            command==MultiOverlay?M::Overlay:
            command==MultiFaceted?M::Faceted:
            command==MultiSideBySidePies?M::SideBySidePies:
            command==MultiConcentricRings?M::ConcentricRings:
            command==MultiCommonBins?M::CommonBins:
            command==MultiDifference?M::Difference:M::Grouped;
    }
    else if(command>=EditSourceCommandBase&&selected!=dashboard.cards.end()&&
        command<EditSourceCommandBase+selected->multiDatasetSources.size())
    {
        auto& source=selected->multiDatasetSources[command-EditSourceCommandBase];
        const auto* record=g_app.session.Datasets().Resolve(source.datasetId);
        if(!record){SetStatus(L"The selected comparison Dataset is unavailable.",true);return;}
        Application::EditorStateSession::DatasetChartState state;
        state.dataset=record->dataset;state.mapping=source.mapping;
        const auto edited=ShowStandaloneDatasetChartDialog(g_app.window,state,
            selected->chart.chartType);
        if(!edited)return;
        source.mapping=edited->mapping;
    }
    else if(command>=MoveSourceUpCommandBase&&selected!=dashboard.cards.end()&&
        command<MoveSourceUpCommandBase+selected->multiDatasetSources.size())
    {
        const std::size_t index=command-MoveSourceUpCommandBase;
        if(index>0)std::swap(selected->multiDatasetSources[index-1],
            selected->multiDatasetSources[index]);
    }
    else if(command>=MoveSourceDownCommandBase&&selected!=dashboard.cards.end()&&
        command<MoveSourceDownCommandBase+selected->multiDatasetSources.size())
    {
        const std::size_t index=command-MoveSourceDownCommandBase;
        if(index+1<selected->multiDatasetSources.size())
            std::swap(selected->multiDatasetSources[index],
                selected->multiDatasetSources[index+1]);
    }
    else if(command==RemoveSelected&&selected!=dashboard.cards.end())
    {const auto removedCardId=selected->stableId;
     g_app.datasetBindingsCandidate.dashboardCards.erase(removedCardId);
     dashboard.cards.erase(selected);g_app.selectedDashboardCard.clear();
     g_app.selectedDashboardCards.clear();
     std::erase_if(dashboard.animationTracks,[&](const auto& track)
        {return track.cardId==removedCardId;});}
    else if(command==ExportSelectedCard&&selected!=dashboard.cards.end())
    {ExportPreviewPng(StillExportTarget::SelectedDashboardCard);return;}
    else if(command==ExportSelectedCardSvg&&selected!=dashboard.cards.end())
    {ExportPreviewSvg(StillExportTarget::SelectedDashboardCard);return;}
    SynchronizeDashboardChromeVisibility();
    RequestPreviewPresentation(true);
    SetStatus(L"Dashboard candidate updated; choose Apply to commit.");
}

const Application::DashboardState* PreviewDashboard() noexcept
{
    return g_app.dashboardCandidate ? &*g_app.dashboardCandidate : nullptr;
}

void SynchronizeDashboardChromeVisibility()
{
    if(!g_app.window||!g_app.timelineToggle)return;
    const bool dashboardAvailable=PreviewDashboard()!=nullptr;
    if(!dashboardAvailable){g_app.timelineExpanded=false;g_app.timelineReveal.Start(0,0,0,0,Standalone::UIMotion::Easing::Linear,Standalone::UIMotion::Preference::Disabled);}
    const bool toggleVisible=IsWindowVisible(g_app.timelineToggle)!=FALSE;
    const bool panelVisible=g_app.timelinePlay&&
        IsWindowVisible(g_app.timelinePlay)!=FALSE;
    const auto visibility=ResolveStandaloneDashboardChromeVisibility(
        dashboardAvailable,g_app.timelineExpanded,toggleVisible,panelVisible);
    if(!visibility.requiresLayoutCommit)return;
    RECT client{};
    if(GetClientRect(g_app.window,&client))
        LayoutControls(client.right-client.left,client.bottom-client.top);
}

Application::DashboardAnimationTrack* SelectedTimelineTrack(bool create)
{
    if(!g_app.dashboardCandidate&&create)
        g_app.RestoreDashboardCandidate();
    if(!g_app.dashboardCandidate||g_app.selectedDashboardCard.empty())return nullptr;
    auto& tracks=g_app.dashboardCandidate->animationTracks;
    auto found=std::find_if(tracks.begin(),tracks.end(),[&](const auto& track)
        {return track.cardId==g_app.selectedDashboardCard;});
    if(found!=tracks.end())return &*found;
    if(!create)return nullptr;
    g_app.dashboardSourceRevision.reset();
    tracks.push_back({g_app.selectedDashboardCard,{{
        "clip."+g_app.selectedDashboardCard,0.0,
        (std::min)(1.0,g_app.dashboardCandidate->timelineDurationSeconds),
        Application::DashboardAnimationType::Fade,
        Animation::AnimationCurve::Linear,true}}});
    return &tracks.back();
}

void PopulateTimelineControls()
{
    const bool previous=g_app.synchronizingControls;g_app.synchronizingControls=true;
    const auto* dashboard=PreviewDashboard();
    wchar_t text[64]{};
    if(dashboard)
    {
        swprintf_s(text,L"%.2f",dashboard->timelineDurationSeconds);
        SetWindowTextW(g_app.timelineDuration,text);
        SendMessageW(g_app.timelineLoop,BM_SETCHECK,
            dashboard->timelineLoop?BST_CHECKED:BST_UNCHECKED,0);
    }
    const auto* track=SelectedTimelineTrack(false);
    const auto* clip=track&&!track->clips.empty()?&track->clips.front():nullptr;
    const bool hasSelection=dashboard&&!g_app.selectedDashboardCard.empty();
    EnableWindow(g_app.timelineType,hasSelection);
    EnableWindow(g_app.timelineEasing,hasSelection);
    EnableWindow(g_app.timelineClipStart,hasSelection);
    EnableWindow(g_app.timelineClipDuration,hasSelection);
    EnableWindow(g_app.timelineClipEnabled,hasSelection);
    if(clip)
    {
        SetComboValue(g_app.timelineType,static_cast<LPARAM>(clip->type));
        SetComboValue(g_app.timelineEasing,clip->useCustomCurve?4:
            static_cast<LPARAM>(clip->easing));
        swprintf_s(text,L"%.2f",clip->startSeconds);
        SetWindowTextW(g_app.timelineClipStart,text);
        swprintf_s(text,L"%.2f",clip->durationSeconds);
        SetWindowTextW(g_app.timelineClipDuration,text);
        SendMessageW(g_app.timelineClipEnabled,BM_SETCHECK,
            clip->enabled?BST_CHECKED:BST_UNCHECKED,0);
    }
    else if(hasSelection)
    {
        SetComboValue(g_app.timelineType,
            static_cast<LPARAM>(Application::DashboardAnimationType::Fade));
        SetComboValue(g_app.timelineEasing,
            static_cast<LPARAM>(Animation::AnimationCurve::Linear));
        SetWindowTextW(g_app.timelineClipStart,L"0.00");
        swprintf_s(text,L"%.2f",(std::min)(1.0,dashboard->timelineDurationSeconds));
        SetWindowTextW(g_app.timelineClipDuration,text);
        SendMessageW(g_app.timelineClipEnabled,BM_SETCHECK,BST_UNCHECKED,0);
    }
    swprintf_s(text,L"%.2f / %.2f s",g_app.playback.Progress()*
        (dashboard?dashboard->timelineDurationSeconds:g_app.playback.Duration()),
        dashboard?dashboard->timelineDurationSeconds:g_app.playback.Duration());
    SetWindowTextW(g_app.timelineTime,text);
    g_app.synchronizingControls=previous;
}

bool UpdateTimelineCandidateFromControls()
{
    if(g_app.synchronizingControls)return false;
    if(!g_app.dashboardCandidate)g_app.RestoreDashboardCandidate();
    if(!g_app.dashboardCandidate||g_app.selectedDashboardCard.empty())return false;
    wchar_t* end=nullptr;
    const std::wstring durationText=WindowText(g_app.timelineDuration);
    const double timelineDuration=wcstod(durationText.c_str(),&end);
    if(end==durationText.c_str()||*end||!std::isfinite(timelineDuration)||
        timelineDuration<=0.0||timelineDuration>3600.0)return false;
    auto candidate=*g_app.dashboardCandidate;
    candidate.timelineDurationSeconds=timelineDuration;
    candidate.timelineLoop=SendMessageW(g_app.timelineLoop,BM_GETCHECK,0,0)==BST_CHECKED;
    auto track=std::find_if(candidate.animationTracks.begin(),
        candidate.animationTracks.end(),[&](const auto& value)
        {return value.cardId==g_app.selectedDashboardCard;});
    if(track==candidate.animationTracks.end())
    {
        candidate.animationTracks.push_back({g_app.selectedDashboardCard,{{
            "clip."+g_app.selectedDashboardCard,0.0,
            (std::min)(1.0,timelineDuration),
            Application::DashboardAnimationType::Fade,
            Animation::AnimationCurve::Linear,true}}});
        track=std::prev(candidate.animationTracks.end());
    }
    if(track->clips.empty())return false;
    auto clip=track->clips.front();
    const std::wstring startText=WindowText(g_app.timelineClipStart);
    end=nullptr;const double start=wcstod(startText.c_str(),&end);
    if(end==startText.c_str()||*end||!std::isfinite(start)||start<0.0)return false;
    const std::wstring clipDurationText=WindowText(g_app.timelineClipDuration);
    end=nullptr;const double clipDuration=wcstod(clipDurationText.c_str(),&end);
    if(end==clipDurationText.c_str()||*end||!std::isfinite(clipDuration)||
        clipDuration<=0.0||start+clipDuration>timelineDuration)return false;
    clip.startSeconds=start;clip.durationSeconds=clipDuration;
    clip.type=static_cast<Application::DashboardAnimationType>(
        ComboValue(g_app.timelineType,static_cast<int>(clip.type)));
    const int easingValue=ComboValue(g_app.timelineEasing,
        static_cast<int>(clip.easing));
    clip.useCustomCurve=easingValue==4;
    clip.enabled=SendMessageW(g_app.timelineClipEnabled,BM_GETCHECK,0,0)==BST_CHECKED;
    const auto card=std::find_if(candidate.cards.begin(),
        candidate.cards.end(),[&](const auto& value)
        {return value.stableId==track->cardId;});
    if(card!=candidate.cards.end()&&clip.useCustomCurve)
        clip.customCurve=card->chart.animationCurve;
    else if(!clip.useCustomCurve)
        clip.easing=static_cast<Animation::AnimationCurve>(easingValue);
    if(card==candidate.cards.end()||
        !Application::IsDashboardAnimationSupported(*card,clip.type))
    {SetStatus(L"The selected animation is not supported by this chart.",true);return false;}
    track->clips.front()=std::move(clip);
    for(const auto& value:candidate.animationTracks)
        for(const auto& item:value.clips)
            if(item.startSeconds+item.durationSeconds>timelineDuration)
            {SetStatus(L"Timeline duration cannot end before an existing clip.",true);
             return false;}
    g_app.dashboardSourceRevision.reset();
    g_app.dashboardCandidate=std::move(candidate);
    g_app.playback.SetDuration(timelineDuration);
    RequestPreviewPresentation(false);InvalidateRect(g_app.window,&g_app.timelineRect,FALSE);
    SetStatus(L"Timeline candidate updated; choose Apply to commit.");return true;
}

std::string DashboardCardAtPoint(POINT point)
{
    const auto* dashboard=PreviewDashboard();if(!dashboard||
        !PtInRect(&g_app.preview,point))return {};
    const int previewWidth=g_app.preview.right-g_app.preview.left;
    const int previewHeight=g_app.preview.bottom-g_app.preview.top;
    if(previewWidth<=0||previewHeight<=0)return {};
    const int x=point.x-g_app.preview.left;
    const int y=point.y-g_app.preview.top;
    for(const auto& layout:Application::ResolveDashboardLayout(*dashboard,
        previewWidth,previewHeight))
        if(x>=layout.x&&x<layout.x+layout.width&&y>=layout.y&&
            y<layout.y+layout.height)return layout.stableId;
    return {};
}

std::optional<Application::DashboardDividerKind> DashboardDividerAtPoint(
    POINT point)
{
    const auto* dashboard=PreviewDashboard();
    if(!dashboard||!PtInRect(&g_app.preview,point))return std::nullopt;
    const int previewWidth=g_app.preview.right-g_app.preview.left;
    const int previewHeight=g_app.preview.bottom-g_app.preview.top;
    if(previewWidth<=0||previewHeight<=0)return std::nullopt;
    const int x=point.x-g_app.preview.left;
    const int y=point.y-g_app.preview.top;
    const int tolerance=Scale(5);
    for(const auto& divider:Application::ResolveDashboardDividers(*dashboard,
        previewWidth,previewHeight))
    {
        RECT hit{divider.x-tolerance,divider.y-tolerance,
            divider.x+divider.width+tolerance,
            divider.y+divider.height+tolerance};
        if(PtInRect(&hit,POINT{x,y}))return divider.kind;
    }
    return std::nullopt;
}

void CancelDashboardResize()
{
    if(!g_app.dashboardResizeDivider)return;
    if(g_app.dashboardResizeStart)
        g_app.dashboardCandidate=std::move(g_app.dashboardResizeStart);
    g_app.dashboardResizeDivider.reset();
    g_app.dashboardResizeStart.reset();
    g_app.dashboardResizeMoved=false;
    RequestPreviewPresentation(true);
}

bool UpdateDashboardResize(POINT point)
{
    if(!g_app.dashboardResizeDivider||!g_app.dashboardCandidate)return false;
    const int width=g_app.preview.right-g_app.preview.left;
    const int height=g_app.preview.bottom-g_app.preview.top;
    if(width<=0||height<=0)return false;
    const int coordinate=*g_app.dashboardResizeDivider==
        Application::DashboardDividerKind::Column?
        point.x-g_app.preview.left:point.y-g_app.preview.top;
    const bool changed=Application::SetDashboardDividerRatio(
        *g_app.dashboardCandidate,*g_app.dashboardResizeDivider,coordinate,
        width,height,12,12,Scale(96));
    if(changed){g_app.dashboardSourceRevision.reset();g_app.dashboardResizeMoved=true;RequestPreviewPresentation(true);}
    return changed;
}

void SelectDashboardCard(std::string cardId,bool extend)
{
    g_app.selectedDashboardCard=cardId;
    if(!extend)g_app.selectedDashboardCards={std::move(cardId)};
    else
    {
        const auto found=std::find(g_app.selectedDashboardCards.begin(),
            g_app.selectedDashboardCards.end(),cardId);
        if(found==g_app.selectedDashboardCards.end())
            g_app.selectedDashboardCards.push_back(std::move(cardId));
        else g_app.selectedDashboardCards.erase(found);
    }
    PopulateTimelineControls();
}

bool DashboardCardHeaderAtPoint(std::string_view cardId,POINT point)
{
    const auto* dashboard=PreviewDashboard();if(!dashboard||cardId.empty()||
        !PtInRect(&g_app.preview,point))return false;
    const int previewWidth=g_app.preview.right-g_app.preview.left;
    const int previewHeight=g_app.preview.bottom-g_app.preview.top;
    if(previewWidth<=0||previewHeight<=0)return false;
    const int x=point.x-g_app.preview.left;
    const int y=point.y-g_app.preview.top;
    for(const auto& layout:Application::ResolveDashboardLayout(*dashboard,
        previewWidth,previewHeight))
        if(layout.stableId==cardId)
        {
            const int headerHeight=(std::clamp)(layout.height/8,24,48);
            return x>=layout.x&&x<layout.x+layout.width&&y>=layout.y&&
                y<layout.y+headerHeight;
        }
    return false;
}

void EditSelectedDashboardCard()
{
    if(!g_app.dashboardCandidate)
        g_app.RestoreDashboardCandidate();
    if(!g_app.dashboardCandidate)return;
    auto card=std::find_if(g_app.dashboardCandidate->cards.begin(),
        g_app.dashboardCandidate->cards.end(),[&](const auto& value)
        {return value.stableId==g_app.selectedDashboardCard;});
    if(card==g_app.dashboardCandidate->cards.end())return;
    const auto binding=g_app.datasetBindingsCandidate.dashboardCards.find(card->stableId);
    if(binding==g_app.datasetBindingsCandidate.dashboardCards.end())
    {SetStatus(L"Dashboard card Dataset binding is unavailable.",true);return;}
    const auto* record=g_app.session.Datasets().Resolve(binding->second);
    if(!record){SetStatus(L"Dashboard card Dataset is unavailable.",true);return;}
    Application::EditorStateSession::DatasetChartState source;
    source.dataset=record->dataset;source.mapping=card->mapping;
    const auto edited=ShowStandaloneDatasetChartDialog(g_app.window,source,
        card->chart.chartType);
    if(!edited)return;
    g_app.dashboardSourceRevision.reset();
    card->mapping=edited->mapping;RequestPreviewPresentation(true);
    SetStatus(L"Dashboard card candidate updated; choose Apply to commit.");
}

void ChooseAxisTitleColor()
{
    std::uint32_t current = PreviewState().axisTitleColor;
    (void)ReadColorButton(g_app.axisTitleColor, current);
    static COLORREF customColors[16]{};
    CHOOSECOLORW picker{sizeof(picker)};
    picker.hwndOwner = g_app.window;
    picker.rgbResult = ColorCodec::InternalRgbToColorRef(current);
    picker.lpCustColors = customColors;
    picker.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (!ChooseColorW(&picker)) return;
    const auto selected = ColorCodec::ColorRefToInternalRgb(
        static_cast<std::uint32_t>(picker.rgbResult));
    SetWindowTextW(g_app.axisTitleColor, ColorText(selected).c_str());
    InvalidateRect(g_app.axisTitleColor, nullptr, FALSE);
    PreviewCurrentPage();
}

void ShowControls(const std::vector<HWND>& visible)
{
    g_app.visibleInspectorControls = visible;
    const HWND all[]{g_app.modelReport,g_app.dataLabel,g_app.data,g_app.importData,
        g_app.importWorkflowDataset,
        g_app.xDataModeLabel,g_app.xDataMode,g_app.explicitXLabel,g_app.explicitX,
        g_app.valueModeLabel,g_app.valueMode,
        g_app.chartLabel,g_app.chart,g_app.chartCurrent,g_app.changeChart,
        g_app.grid,g_app.xAxisLabel,g_app.xAxis,
        g_app.yAxisLabel,g_app.yAxis,g_app.gridRowsLabel,g_app.gridRows,
        g_app.gridColumnsLabel,g_app.gridColumns,g_app.xAxisCustomLabel,
        g_app.xAxisCustom,g_app.yAxisCustomLabel,g_app.yAxisCustom,
        g_app.chartOptionLabel,g_app.chartOption,
        g_app.showXAxisTitle,g_app.xAxisTitle,g_app.showYAxisTitle,g_app.yAxisTitle,
        g_app.axisTitleColorModeLabel,g_app.axisTitleColorMode,
        g_app.axisTitleColorLabel,g_app.axisTitleColor,
        g_app.fitLabel,g_app.fitEnabled,g_app.fitModel,
        g_app.meanLine,g_app.aboveBelow,g_app.meanArea,g_app.sdBand,
        g_app.regression,g_app.residuals,g_app.outliers,g_app.fitModeLabel,
        g_app.fitMode,g_app.fitDegreeLabel,g_app.fitDegree,g_app.fitWindowLabel,
        g_app.fitWindow,g_app.curveEquation,g_app.curveRSquared,
        g_app.functionEnabled,g_app.functionEditor,
        g_app.animationLabel,g_app.animationEnabled,g_app.animationMode,
        g_app.progressLabel,g_app.progress,g_app.curveLabel,g_app.curveEditor,
        g_app.maskAngleLabel,g_app.maskAngle,g_app.angleDial,g_app.angleEditor,
        g_app.staggerLabel,g_app.stagger,
        g_app.staggerOrderLabel,g_app.staggerOrder,
        g_app.curveReset,g_app.play,g_app.pause,g_app.stop,
        g_app.durationLabel,g_app.duration,g_app.previewFpsLabel,g_app.previewFps,
        g_app.exportFpsLabel,g_app.exportFps,g_app.backgroundLabel,g_app.backgroundEnabled,
        g_app.backgroundPath,g_app.backgroundFitLabel,g_app.backgroundFit,
        g_app.backgroundOpacityLabel,g_app.backgroundOpacity,
        g_app.backgroundScaleLabel,g_app.backgroundScale,
        g_app.borderThicknessLabel,g_app.borderThickness,g_app.browse,
        g_app.languageLabel,g_app.language,g_app.styleEditor,
        g_app.presentationEditor,
        g_app.datasetChartSettings,g_app.datasetOperations,
        g_app.statisticalInference,g_app.datasetManager,g_app.datasetTransform};
    for (HWND control : all)
    {
        const bool shouldShow=std::find(visible.begin(),visible.end(),control)!=
            visible.end();
        if(Workflow::HasExplicitVisibleStyle(control)!=shouldShow)
            ShowWindow(control,shouldShow?SW_SHOW:SW_HIDE);
    }
}

void UpdateContext()
{
    // Show/hide and geometry changes must become visible as one final frame.
    // Without this scoped redraw transaction ShowWindow paints newly selected
    // page controls at their previous 1x1/stale positions before LayoutControls
    // commits the new geometry, producing the user-visible blank/flash frame.
    const bool batchRedraw=g_app.window&&IsWindowVisible(g_app.window)!=FALSE;
    if(batchRedraw)SendMessageW(g_app.window,WM_SETREDRAW,FALSE,0);
    // Page navigation discards uncommitted page-local candidates and derives
    // the next preview from the single canonical session snapshot.
    g_app.outputSink.Present(CurrentState());
    g_app.datasetCandidate = g_app.session.DatasetChart();
    g_app.RestoreDashboardCandidate();
    g_app.datasetBindingsCandidate = g_app.session.DatasetBindings();
    g_app.previewChartDirty = true;
    switch (g_app.page)
    {
    case StandaloneInspectorPage::Data:
        ShowControls({g_app.dataLabel,g_app.data,g_app.importData,
            g_app.importWorkflowDataset,g_app.datasetManager,g_app.datasetTransform,
            g_app.xDataModeLabel,g_app.xDataMode,g_app.explicitXLabel,
            g_app.explicitX,g_app.valueModeLabel,g_app.valueMode}); break;
    case StandaloneInspectorPage::Chart:
        ShowControls({g_app.chartLabel,g_app.chartCurrent,g_app.changeChart,
            g_app.datasetChartSettings,
            g_app.grid,g_app.xAxisLabel,
            g_app.xAxis,g_app.yAxisLabel,g_app.yAxis,g_app.gridRowsLabel,
            g_app.gridRows,g_app.gridColumnsLabel,g_app.gridColumns,
            g_app.xAxisCustomLabel,g_app.xAxisCustom,g_app.yAxisCustomLabel,
            g_app.yAxisCustom,g_app.chartOptionLabel,g_app.chartOption,
            g_app.showXAxisTitle,g_app.xAxisTitle,g_app.showYAxisTitle,
            g_app.yAxisTitle,g_app.axisTitleColorModeLabel,
            g_app.axisTitleColorMode,g_app.axisTitleColorLabel,
            g_app.axisTitleColor}); break;
    case StandaloneInspectorPage::Analysis:
    {
        if(auto report=BoundModelReport();!report.empty()){
            SetWindowTextW(g_app.modelReport,report.c_str());
            ShowControls({g_app.modelReport,g_app.datasetOperations,g_app.statisticalInference});
            break;
        }
        std::vector<HWND> controls{g_app.fitLabel,g_app.fitEnabled,g_app.fitModel,
            g_app.fitModeLabel,g_app.fitMode,g_app.fitDegreeLabel,g_app.fitDegree,
            g_app.fitWindowLabel,g_app.fitWindow,g_app.curveEquation,
            g_app.curveRSquared,g_app.datasetOperations,
            g_app.statisticalInference};
        const int chartType=CurrentState().chartType;
        if(chartType==0||chartType==1||chartType==2)controls.push_back(g_app.meanLine);
        if(chartType==0||chartType==1)controls.push_back(g_app.aboveBelow);
        if(chartType==1){controls.push_back(g_app.meanArea);controls.push_back(g_app.sdBand);}
        if(chartType==2){controls.push_back(g_app.regression);controls.push_back(g_app.residuals);controls.push_back(g_app.outliers);}
        if(chartType==1||chartType==2){controls.push_back(g_app.functionEnabled);controls.push_back(g_app.functionEditor);}
        ShowControls(controls); break;
    }
    case StandaloneInspectorPage::Animation:
        ShowControls({g_app.animationLabel,g_app.animationEnabled,
            g_app.animationMode,g_app.progressLabel,g_app.progress,
            g_app.maskAngleLabel,g_app.maskAngle,g_app.angleDial,g_app.angleEditor,
            g_app.staggerLabel,
            g_app.stagger,g_app.staggerOrderLabel,g_app.staggerOrder,
            g_app.curveLabel,g_app.curveEditor,g_app.curveReset,g_app.play,
            g_app.pause,g_app.stop,g_app.durationLabel,g_app.duration,
            g_app.previewFpsLabel,g_app.previewFps,g_app.exportFpsLabel,
            g_app.exportFps}); break;
    case StandaloneInspectorPage::Presentation:
        ShowControls({g_app.backgroundLabel,g_app.backgroundEnabled,
            g_app.backgroundPath,g_app.browse,g_app.backgroundFitLabel,
            g_app.backgroundFit,g_app.backgroundOpacityLabel,
            g_app.backgroundOpacity,g_app.backgroundScaleLabel,
            g_app.backgroundScale,g_app.borderThicknessLabel,
            g_app.borderThickness,g_app.styleEditor,g_app.presentationEditor,
            g_app.languageLabel,
            g_app.language}); break;
    }
    PopulateControls();
    // LayoutControls below commits dashboard chrome together with the page.
    if(!PreviewDashboard()){g_app.timelineExpanded=false;g_app.timelineReveal.Cancel(false);g_app.timelineReveal.Start(0,0,0,0,Standalone::UIMotion::Easing::Linear,Standalone::UIMotion::Preference::Disabled);}
    RECT client{};
    GetClientRect(g_app.window, &client);
    LayoutControls(client.right, client.bottom);
    if(batchRedraw)
    {
        SendMessageW(g_app.window,WM_SETREDRAW,TRUE,0);
        RedrawWindow(g_app.window,nullptr,nullptr,
            RDW_INVALIDATE|RDW_ALLCHILDREN);
    }
    else InvalidateRect(g_app.window,nullptr,FALSE);
}

void Move(HWND control, int x, int y, int width, int height)
{
    const int w=(std::max)(width,0),h=(std::max)(height,0);
    RECT previous{};GetWindowRect(control,&previous);
    MapWindowPoints(nullptr,GetParent(control),reinterpret_cast<POINT*>(&previous),2);
    if(previous.left==x&&previous.top==y&&previous.right-previous.left==w&&previous.bottom-previous.top==h)return;
    MoveWindow(control,x,y,w,h,FALSE);
}

void ApplyInspectorViewport(const StandaloneInspectorChromeLayout& chrome,
    int contentTop)
{
    if (g_app.visibleInspectorControls.empty()) return;
    struct Placement { HWND control{}; RECT rectangle{}; int logicalBottom=0; };
    std::vector<Placement> placements;
    placements.reserve(g_app.visibleInspectorControls.size());
    int contentBottom = contentTop;
    for (const HWND control : g_app.visibleInspectorControls)
    {
        RECT rectangle{};
        if (!GetWindowRect(control, &rectangle)) continue;
        MapWindowPoints(HWND_DESKTOP, g_app.window,
            reinterpret_cast<POINT*>(&rectangle), 2);
        const int logicalBottom = rectangle.top +
            (Workflow::IsComboBoxControl(control)
                ? Scale(Workflow::WorkspaceUI::Current::metrics.controlHeight) : rectangle.bottom - rectangle.top);
        contentBottom = (std::max)(contentBottom, logicalBottom + Scale(8));
        placements.push_back({control, rectangle, logicalBottom});
    }
    auto& requested = g_app.inspectorScroll[static_cast<std::size_t>(g_app.page)];
    const auto scroll = ResolveStandaloneInspectorScroll(contentTop,
        contentBottom, chrome.contentViewport, requested);
    requested = scroll.position;
    for (const auto& placement : placements)
    {
        const int height = placement.rectangle.bottom - placement.rectangle.top;
        SetWindowPos(placement.control, nullptr, placement.rectangle.left,
            placement.rectangle.top - scroll.position,
            placement.rectangle.right - placement.rectangle.left, height,
            SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOOWNERZORDER |
                SWP_NOCOPYBITS | SWP_NOREDRAW);
        const StandaloneRect logical{placement.rectangle.left,
            placement.rectangle.top - scroll.position,
            placement.rectangle.right,
            placement.logicalBottom - scroll.position};
        ShowWindow(placement.control,
            IsFullyInside(logical, chrome.contentViewport) ? SW_SHOW : SW_HIDE);
    }
}

#include "DashboardPanel.inl"
int LayoutShellModes(int width)
{
    const int gap=Scale(6),margin=Scale(12),row=Scale(36);
    const int cols=width>=Scale(1030)?7:4;
    const int slot=(std::max)(1,(width-margin*2-4*(row+gap))/cols);
    int i=0,x=margin;
    for(int k:{0,2,6,1,4,3,5}){
        if(i%cols==0)x=margin;
        const int y=margin+i/cols*(row+gap);
        // Reserve extra space for the split button and long English labels.
        constexpr int extra[]{-32,35,-7,-5,-8,-4,21};
        const int span=slot+(cols==7?Scale(extra[k]):0);
        int w=span-gap;
        MoveWindow(g_shellModes[k],x,y,w,row,FALSE);

        x+=span;++i;
    }
    MoveWindow(researchHelp,width-margin-row,margin,row,row,FALSE);
    for(int i=0;i<3;i++)MoveWindow(aiTools[i],width-margin-row-(3-i)*(row+gap),margin,row,row,FALSE);
    return margin*2+(cols==7?row:2*row+gap);
}
void LayoutControls(int width, int height)
{
    Board::Trace metrics("layout");
    UI_SAMPLE(layout);
    const int shellHeight=LayoutShellModes(width);
    width-=AssistantPane::reserve(width,height,shellHeight);
    if(ResearchNav::nav){
        SetWindowPos(ResearchNav::nav,HWND_TOP,0,shellHeight,width,(std::max)(1,height-shellHeight),SWP_NOACTIVATE);
        return;
    }
    if(flowPage){
        int y=shellHeight+Scale(3),h=Scale(30);
        for(int i=0;i<int(flowTools.size());++i){
            int x=Scale(10)+i*(width-Scale(20))/int(flowTools.size());
            SetWindowPos(flowTools[i],HWND_TOP,x,y,(width-Scale(20))/int(flowTools.size())-Scale(4),h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
        }
        y+=h+Scale(5);
        SetWindowPos(flowPage,HWND_TOP,0,y,width,(std::max)(1,height-y),SWP_NOACTIVATE);
        return;
    }
    bool visual=!ResearchNav::nav&&!Scientific3D::ModelPage()&&!Scientific3D::Mounted()&&!g_boardMode&&!g_dataMode;
    ShowWindow(visualMenu,visual?SW_SHOWNA:SW_HIDE);
    if(!visual){
        for(auto quick:visualShortcuts)ShowWindow(quick,SW_HIDE);
        ShowWindow(paperPreview,SW_HIDE);
    }
    if(auto page=Scientific3D::ModelPage()){
        SetWindowPos(page,HWND_TOP,0,shellHeight,width,(std::max)(1,height-shellHeight),SWP_NOACTIVATE);
        return;
    }
    if(auto page=Scientific3D::Mounted()){
        SetWindowPos(page,ResearchNav::nav?ResearchNav::nav:HWND_TOP,0,shellHeight,width,(std::max)(1,height-shellHeight),SWP_NOACTIVATE);
        return;
    }
    if(g_dataMode && g_statsMode && g_statsWorkspace)
    {
        for(HWND child=GetWindow(g_app.window,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT))
            if(child!=g_statsWorkspace && !IsShellModeControl(child) && Workflow::HasExplicitVisibleStyle(child))ShowWindow(child,SW_HIDE);
        MoveWindow(g_statsWorkspace,0,shellHeight,width,(std::max)(0,height-shellHeight),TRUE);
        SendMessageW(g_statsWorkspace,WM_APP+93,0,0);
        return;
    }
    if(g_dataMode && g_dataWorkspace)
    {
        for(HWND child=GetWindow(g_app.window,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT))
            if(child!=g_dataWorkspace && !IsShellModeControl(child) && Workflow::HasExplicitVisibleStyle(child))ShowWindow(child,SW_HIDE);
        MoveWindow(g_dataWorkspace,0,shellHeight,width,(std::max)(0,height-shellHeight),FALSE);
        Standalone::RefreshDataWorkspace(g_dataWorkspace);
        return;
    }
    const double dpi = static_cast<double>(GetDpiForWindow(g_app.window)) / 96.0;
    auto layout = Workflow::CalculateWorkflowWindowLayout(width, (std::max)(0,height-shellHeight),
        dpi, 1,Workflow::WorkspaceUI::Current::density,g_app.inspectorReveal.Current());
    for(auto* area:{&layout.left,&layout.canvas,&layout.right,&layout.upperAction,&layout.lowerAction})
    {area->top+=shellHeight;area->bottom+=shellHeight;}
    g_app.left = {layout.left.left,layout.left.top,layout.left.right,layout.left.bottom};
    g_app.inspector = {layout.right.left,layout.right.top,layout.right.right,layout.right.bottom};
    const int previewInset = Scale(14);
    const int previewTitle = Scale(42);
    const bool datasetTabs = !g_boardMode && BuildStandaloneDatasetTabs();
    const int tabStripHeight = datasetTabs ? Scale(38) : 0;
    const bool showTimeline=(g_app.timelineExpanded||g_app.timelineReveal.Active())&&PreviewDashboard();
    const int timelineHeight=showTimeline?static_cast<int>(Scale(190)*g_app.timelineReveal.Current()):0;
    g_app.preview = {layout.canvas.left + previewInset,
        layout.canvas.top + previewTitle,
        layout.canvas.right - previewInset,
        layout.canvas.bottom - previewInset - tabStripHeight - timelineHeight};
    if(g_boardMode && Board::panel.presenting){g_app.preview.left=previewInset;g_app.preview.right=width-previewInset;}
    g_app.datasetTabStrip = datasetTabs
        ? RECT{g_app.preview.left, g_app.preview.bottom + Scale(6),
            g_app.preview.right, g_app.preview.bottom+Scale(6)+tabStripHeight}
        : RECT{};
    g_app.timelineRect=showTimeline?RECT{g_app.preview.left,
        layout.canvas.bottom-previewInset-timelineHeight+Scale(6),
        g_app.preview.right,layout.canvas.bottom-previewInset}:RECT{};
    g_app.timelineRowsRect=showTimeline?RECT{g_app.timelineRect.left,
        g_app.timelineRect.top+Scale(72),g_app.timelineRect.right,
        g_app.timelineRect.bottom}:RECT{};

    // Board::panel owns both sidebars. LeaveBoard performs a full editor layout.
    const StandaloneRect editorBounds{layout.right.left, layout.right.top,
        layout.right.right, layout.right.bottom};
    const StandaloneRect editorFooter{layout.lowerAction.left,layout.lowerAction.top,
        layout.lowerAction.right,layout.lowerAction.bottom};
    const auto inspectorChrome=CalculateStandaloneInspectorChromeLayout(
        editorBounds,editorFooter,static_cast<int>(dpi*100.0));
    if(!g_boardMode){
    const int leftX = layout.left.left + Scale(12);
    const int leftWidth = layout.left.Width() - Scale(24);
    int navY = shellHeight+Scale(52);
    for (HWND button : g_app.navigation)
    {
        Move(button, leftX, navY, leftWidth, Scale(Workflow::WorkspaceUI::Current::metrics.navigationHeight));
        navY += Scale(Workflow::WorkspaceUI::Current::metrics.navigationHeight+8);
    }

    navY+=Scale(12);
    for(auto quick:visualShortcuts){
        bool fits=navY+Scale(84)<height;
        ShowWindow(quick,fits?SW_SHOWNA:SW_HIDE);
        if(fits){Move(quick,leftX,navY,leftWidth,Scale(34));navY+=Scale(39);}
    }
    Move(visualMenu,leftX,navY,leftWidth,Scale(34));
    const int x = layout.right.left + Scale(14);
    const int inspectorWidth = layout.right.Width() - Scale(28);
    const int labelHeight = Scale(18);
    const int controlHeight = Scale(Workflow::WorkspaceUI::Current::metrics.controlHeight);
    const int gap = Scale(Workflow::WorkspaceUI::Current::metrics.spacingLarge);
    int y = layout.right.top + Scale(54);
    const auto label = [&](HWND control)
        { Move(control,x,y,inspectorWidth,labelHeight); y += labelHeight + Scale(3); };
    const auto control = [&](HWND value, int heightValue = -1)
        { Move(value,x,y,inspectorWidth,heightValue < 0 ? controlHeight : heightValue); y += controlHeight + gap; };
    const StandaloneRect inspectorBounds{layout.right.left, layout.right.top,
        layout.right.right, layout.right.bottom};
    const auto dataLayout = CalculateStandaloneDataPageLayout(inspectorBounds,
        static_cast<int>(dpi * 100.0));
    Move(g_app.dataLabel, dataLayout.label.left, dataLayout.label.top,
        dataLayout.label.Width(), dataLayout.label.Height());
    Move(g_app.data, dataLayout.editor.left, dataLayout.editor.top,
        dataLayout.editor.Width(), dataLayout.editor.Height());
    Move(g_app.importData, dataLayout.importButton.left,
        dataLayout.importButton.top, dataLayout.importButton.Width(),
        dataLayout.importButton.Height());
    Move(g_app.importWorkflowDataset, dataLayout.workflowImportButton.left,
        dataLayout.workflowImportButton.top,
        dataLayout.workflowImportButton.Width(),
        dataLayout.workflowImportButton.Height());
    Move(g_app.datasetManager,dataLayout.workflowImportButton.left,
        dataLayout.workflowImportButton.bottom+gap,
        dataLayout.workflowImportButton.Width(),controlHeight);
    Move(g_app.datasetTransform,dataLayout.workflowImportButton.left,
        dataLayout.workflowImportButton.bottom+gap+controlHeight+Scale(3),
        dataLayout.workflowImportButton.Width(),controlHeight);
    y = dataLayout.workflowImportButton.bottom + gap + controlHeight*2 +
        Scale(3) + gap;
    label(g_app.xDataModeLabel); Move(g_app.xDataMode,x,y,inspectorWidth,Scale(96));
    y += controlHeight + gap; label(g_app.explicitXLabel); control(g_app.explicitX);
    label(g_app.valueModeLabel); Move(g_app.valueMode,x,y,inspectorWidth,Scale(128));

    y = layout.right.top + Scale(54); label(g_app.chartLabel);
    const int chartButtonWidth = Scale(124);
    Move(g_app.chartCurrent,x,y,inspectorWidth-chartButtonWidth-Scale(7),
        controlHeight);
    Move(g_app.changeChart,x+inspectorWidth-chartButtonWidth,y,
        chartButtonWidth,controlHeight);
    // The legacy ComboBox remains a hidden value adapter while Gallery owns
    // chart discovery. This preserves mature read/apply mapping semantics.
    Move(g_app.chart,x,y,1,1);
    y += controlHeight + gap;
    Move(g_app.datasetChartSettings,x,y,inspectorWidth,controlHeight);
    y += controlHeight + gap;
    Move(g_app.grid,x,y,inspectorWidth,controlHeight); y += controlHeight + gap;
    label(g_app.xAxisLabel); Move(g_app.xAxis,x,y,inspectorWidth,Scale(128));
    y += controlHeight + gap; label(g_app.yAxisLabel);
    Move(g_app.yAxis,x,y,inspectorWidth,Scale(128)); y += controlHeight + gap;
    const int halfGap = Scale(8);
    const int half = (inspectorWidth-halfGap)/2;
    Move(g_app.gridRowsLabel,x,y,half,labelHeight);
    Move(g_app.gridColumnsLabel,x+half+halfGap,y,half,labelHeight); y += labelHeight+Scale(3);
    Move(g_app.gridRows,x,y,half,controlHeight);
    Move(g_app.gridColumns,x+half+halfGap,y,half,controlHeight); y += controlHeight+gap;
    Move(g_app.xAxisCustomLabel,x,y,half,labelHeight);
    Move(g_app.yAxisCustomLabel,x+half+halfGap,y,half,labelHeight); y += labelHeight+Scale(3);
    Move(g_app.xAxisCustom,x,y,half,controlHeight);
    Move(g_app.yAxisCustom,x+half+halfGap,y,half,controlHeight); y += controlHeight+gap;
    label(g_app.chartOptionLabel); control(g_app.chartOption);
    Move(g_app.showXAxisTitle,x,y,half,controlHeight);
    Move(g_app.xAxisTitle,x+half+halfGap,y,half,controlHeight); y+=controlHeight+Scale(3);
    Move(g_app.showYAxisTitle,x,y,half,controlHeight);
    Move(g_app.yAxisTitle,x+half+halfGap,y,half,controlHeight);
    y += controlHeight + gap;
    Move(g_app.axisTitleColorModeLabel,x,y,half,labelHeight);
    Move(g_app.axisTitleColorLabel,x+half+halfGap,y,half,labelHeight);
    y += labelHeight + Scale(3);
    Move(g_app.axisTitleColorMode,x,y,half,
        Scale(StandaloneComboDropHeight(2)));
    Move(g_app.axisTitleColor,x+half+halfGap,y,half,controlHeight);

    y = layout.right.top + Scale(54);
    Move(g_app.datasetOperations,x,y,inspectorWidth,controlHeight);
    y += controlHeight + gap;
    Move(g_app.statisticalInference,x,y,inspectorWidth,controlHeight);
    y += controlHeight + gap;
    Move(g_app.modelReport,x,y,inspectorWidth,(std::max)(Scale(76),int(inspectorChrome.contentViewport.bottom)-y-Scale(10)));
    label(g_app.fitLabel);
    Move(g_app.fitEnabled,x,y,inspectorWidth,controlHeight); y += controlHeight + gap;
    Move(g_app.fitModel,x,y,inspectorWidth,Scale(128)); y += controlHeight + gap;
    label(g_app.fitModeLabel); Move(g_app.fitMode,x,y,inspectorWidth,Scale(96));
    y += controlHeight+gap;
    Move(g_app.fitDegreeLabel,x,y,half,labelHeight);
    Move(g_app.fitWindowLabel,x+half+halfGap,y,half,labelHeight); y+=labelHeight+Scale(3);
    Move(g_app.fitDegree,x,y,half,controlHeight);
    Move(g_app.fitWindow,x+half+halfGap,y,half,controlHeight); y+=controlHeight+gap;
    Move(g_app.curveEquation,x,y,half,controlHeight);
    Move(g_app.curveRSquared,x+half+halfGap,y,half,controlHeight); y+=controlHeight+gap;
    for(HWND controlValue:{g_app.meanLine,g_app.aboveBelow,g_app.meanArea,
        g_app.sdBand,g_app.regression,g_app.residuals,g_app.outliers})
    {Move(controlValue,x,y,inspectorWidth,controlHeight);y+=controlHeight+Scale(3);}
    Move(g_app.functionEnabled,x,y,inspectorWidth,controlHeight); y += controlHeight + gap;
    Move(g_app.functionEditor,x,y,inspectorWidth,controlHeight);

    y = layout.right.top + Scale(54); label(g_app.animationLabel);
    Move(g_app.animationEnabled,x,y,inspectorWidth,controlHeight); y += controlHeight + gap;
    Move(g_app.animationMode,x,y,inspectorWidth,Scale(154)); y += controlHeight + gap;
    label(g_app.progressLabel); control(g_app.progress);
    label(g_app.durationLabel); control(g_app.duration);
    label(g_app.maskAngleLabel);
    Move(g_app.angleDial,x,y,controlHeight,controlHeight);
    Move(g_app.maskAngle,x+controlHeight+Scale(6),y,
        inspectorWidth-controlHeight-Scale(6),controlHeight);
    y += controlHeight + gap;
    Move(g_app.angleEditor,x,y,inspectorWidth,controlHeight);
    y += controlHeight + gap;
    label(g_app.staggerLabel); control(g_app.stagger);
    label(g_app.staggerOrderLabel);
    Move(g_app.staggerOrder,x,y,inspectorWidth,Scale(112));
    y += controlHeight + gap;
    label(g_app.curveLabel);
    Move(g_app.curveEditor,x,y,inspectorWidth,Scale(105)); y += Scale(105) + gap;
    Move(g_app.curveReset,x,y,inspectorWidth,controlHeight); y += controlHeight + gap;
    const int playbackGap = Scale(5);
    const int playbackWidth = (inspectorWidth - playbackGap * 2) / 3;
    Move(g_app.play,x,y,playbackWidth,controlHeight);
    Move(g_app.pause,x+playbackWidth+playbackGap,y,playbackWidth,controlHeight);
    Move(g_app.stop,x+(playbackWidth+playbackGap)*2,y,
        inspectorWidth-playbackWidth*2-playbackGap*2,controlHeight);
    y += controlHeight + gap;
    Move(g_app.previewFpsLabel,x,y,half,labelHeight);
    Move(g_app.exportFpsLabel,x+half+halfGap,y,half,labelHeight);
    y += labelHeight+Scale(3);
    Move(g_app.previewFps,x,y,half,Scale(StandaloneComboDropHeight(4)));
    Move(g_app.exportFps,x+half+halfGap,y,half,
        Scale(StandaloneComboDropHeight(3)));

    y = layout.right.top + Scale(54); label(g_app.backgroundLabel);
    Move(g_app.backgroundEnabled,x,y,inspectorWidth,controlHeight); y += controlHeight + gap;
    Move(g_app.backgroundPath,x,y,inspectorWidth-Scale(38),controlHeight);
    Move(g_app.browse,x+inspectorWidth-Scale(34),y,Scale(34),controlHeight);
    y += controlHeight + gap; label(g_app.backgroundFitLabel);
    Move(g_app.backgroundFit,x,y,inspectorWidth,Scale(128)); y+=controlHeight+gap;
    Move(g_app.backgroundOpacityLabel,x,y,half,labelHeight);
    Move(g_app.backgroundScaleLabel,x+half+halfGap,y,half,labelHeight); y+=labelHeight+Scale(3);
    Move(g_app.backgroundOpacity,x,y,half,controlHeight);
    Move(g_app.backgroundScale,x+half+halfGap,y,half,controlHeight); y+=controlHeight+gap;
    label(g_app.borderThicknessLabel); control(g_app.borderThickness);
    control(g_app.styleEditor);
    control(g_app.presentationEditor);
    label(g_app.languageLabel);
    Move(g_app.language,x,y,inspectorWidth,Scale(96));


    Move(g_app.status,inspectorChrome.status.left,inspectorChrome.status.top,
        inspectorChrome.status.Width(),inspectorChrome.status.Height());
    Move(g_app.apply,inspectorChrome.footer.left,inspectorChrome.footer.top,
        inspectorChrome.footer.Width(),inspectorChrome.footer.Height());
    }
    if(visual){
        const bool showPaper=Workflow::WorkspaceUI::Current::theme==Workflow::WorkspaceUI::ThemeMode::Dark&&
            !PreviewDashboard() && g_app.preview.right-g_app.preview.left>=Scale(365);
        Move(paperPreview,g_app.preview.right-Scale(264),g_app.preview.top-Scale(36),Scale(122),Scale(27));
        ShowWindow(paperPreview,showPaper?SW_SHOWNA:SW_HIDE);
    }
    Move(g_app.exportPng, g_app.preview.right-Scale(132),
        g_app.preview.top-Scale(36), Scale(132), Scale(27));
    Move(g_app.projectMenuButton, g_app.preview.left,
        g_app.preview.top-Scale(36), Scale(84), Scale(27));
    Move(g_app.workflowButton, g_app.preview.left+Scale(92),
        g_app.preview.top-Scale(36), Scale(112), Scale(27));
    Move(g_app.mindMapButton,g_app.preview.left+Scale(212),
        g_app.preview.top-Scale(36),Scale(108),Scale(27));
    Move(g_app.dashboardButton, g_app.preview.left+Scale(328),
        g_app.preview.top-Scale(36), Scale(104), Scale(27));
    if(!g_boardMode)Move(g_app.timelineToggle,g_app.preview.right-Scale(236),
        g_app.preview.top-Scale(36),Scale(96),Scale(27));
    int timelineX=g_app.timelineRect.left+Scale(6);
    const auto timelineControl=[&](HWND controlValue,int controlWidth,int row)
    {Move(controlValue,timelineX,g_app.timelineRect.top+Scale(5+row*32),
        Scale(controlWidth),Scale(27));timelineX+=Scale(controlWidth+5);};
    timelineControl(g_app.timelineStart,66,0);timelineControl(g_app.timelinePlay,52,0);
    timelineControl(g_app.timelinePause,56,0);timelineControl(g_app.timelineStop,52,0);
    timelineControl(g_app.timelineTime,92,0);timelineControl(g_app.timelineLoop,56,0);
    timelineX=g_app.timelineRect.left+Scale(6);
    timelineControl(g_app.timelineType,82,1);timelineControl(g_app.timelineEasing,110,1);
    timelineControl(g_app.timelineClipStart,54,1);
    timelineControl(g_app.timelineClipDuration,54,1);
    timelineControl(g_app.timelineClipEnabled,84,1);
    timelineControl(g_app.timelineDuration,56,1);
    for(HWND controlValue:{g_app.timelinePlay,g_app.timelinePause,g_app.timelineStop,
        g_app.timelineStart,g_app.timelineTime,g_app.timelineLoop,g_app.timelineType,
        g_app.timelineEasing,g_app.timelineClipStart,g_app.timelineClipDuration,
        g_app.timelineClipEnabled,g_app.timelineDuration})
        ShowWindow(controlValue,showTimeline&&timelineHeight>=Scale(110)?SW_SHOW:SW_HIDE);
    ShowWindow(g_app.timelineToggle,PreviewDashboard()?SW_SHOW:SW_HIDE);
    if(!g_boardMode)ApplyInspectorViewport(inspectorChrome, layout.right.top + Scale(54));
    const bool inspectorVisible=!g_boardMode&&g_app.inspectorReveal.Current()>=0.999;
    if(!inspectorVisible)for(HWND control:g_app.visibleInspectorControls)ShowWindow(control,SW_HIDE);
    ShowWindow(g_app.apply,inspectorVisible&&std::find(g_app.visibleInspectorControls.begin(),g_app.visibleInspectorControls.end(),g_app.modelReport)==g_app.visibleInspectorControls.end()?SW_SHOW:SW_HIDE);ShowWindow(g_app.status,inspectorVisible?SW_SHOW:SW_HIDE);
    for(HWND oldEntry:{g_app.workflowButton,g_app.mindMapButton,g_app.dashboardButton,g_app.projectMenuButton})ShowWindow(oldEntry,SW_HIDE);
    if(g_boardMode)Board::panel.Layout();
    RedrawWindow(g_app.window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_NOERASE);
}

void SwitchWorkspace(bool dataMode,bool statistics)
{
    Board::Trace metrics(dataMode?(statistics?"toStats":"toData"):"toEditor");
    if(!dataMode)LeaveBoard();
    if(dataMode==g_dataMode && statistics==g_statsMode)return;
    if(statistics && !g_statsWorkspace)
        g_statsWorkspace=Standalone::CreateStatisticsWorkspace(g_app.window,g_app.liveDocument,[]{
            g_app.datasetCandidate=g_app.session.DatasetChart();
            g_app.datasetBindingsCandidate=g_app.session.DatasetBindings();
            g_app.RestoreDashboardCandidate();
            PopulateControls();
        },[](std::string id){OpenDatasetManager(std::move(id));});
    if(statistics && !g_statsWorkspace)return;
    bool switching=dataMode && g_dataMode;
    if(g_statsMode)ShowWindow(g_statsWorkspace,SW_HIDE);
    g_statsMode=statistics;
    if(dataMode)
    {
        // Keep completed projections across a short mode switch. Never poll hidden work.
        if(g_boardMode){
            KillTimer(g_app.window,Board::timer);
            // Let the already admitted immutable projection finish. No new work
            // or polling while hidden. A changed document is reset on re-entry.
        }else if(!g_deferredBoardExit || g_workspaceEntryRevision!=g_app.liveDocument.Revision())Board::Reset();
        if(!statistics && !g_dataWorkspace)g_dataWorkspace=Standalone::CreateDataWorkspace(g_app.window,g_app.liveDocument,
            IdProjectSave,IdProjectOpen,
            []{
                g_app.datasetCandidate=g_app.session.DatasetChart();
                g_app.datasetBindingsCandidate=g_app.session.DatasetBindings();
                g_app.RestoreDashboardCandidate();
                (void)g_app.outputSink.Present(CurrentState());
                RequestPreviewPresentation(true);
                PopulateControls();
            },
            [](std::string id){OpenDatasetManager(std::move(id));});
        if(!statistics && !g_dataWorkspace)return;
        if(!switching){
        KillTimer(g_app.window,projectionTimer);
        awaitingProjection=false;
        KillTimer(g_app.window,2);
        g_deferredBoardExit=g_boardMode;
        g_editorFocus=g_boardMode?nullptr:GetFocus();
        g_editorVisibleControls.clear();
        if(g_deferredBoardExit){
            LeaveBoard(true);
            g_editorVisibleControls=Board::panel.restore;
        }
        g_workspaceEntryRevision=g_app.liveDocument.Revision();
        g_resumeEditorPlayback=g_app.playback.NeedsPresentationWakeups();
        if(g_resumeEditorPlayback)PausePreview();
        for(HWND child=GetWindow(g_app.window,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT))
            if(child!=g_dataWorkspace && !IsShellModeControl(child) && Workflow::HasExplicitVisibleStyle(child))g_editorVisibleControls.push_back(child);
        }
        g_dataMode=true;
        RECT rect{};GetClientRect(g_app.window,&rect);LayoutControls(rect.right,rect.bottom);
        auto host=statistics?g_statsWorkspace:g_dataWorkspace;
        ShowWindow(host,SW_SHOW);
        SetFocus(!statistics && g_dataFocus && IsChild(host,g_dataFocus)?g_dataFocus:GetNextDlgTabItem(host,nullptr,FALSE));
    }
    else
    {
        g_dataFocus=GetFocus();g_dataMode=false;
        for(HWND control:g_editorVisibleControls)if(IsWindow(control))ShowWindow(control,SW_SHOWNA);
        RECT rect{};GetClientRect(g_app.window,&rect);LayoutControls(rect.right,rect.bottom);
        ShowWindow(g_dataWorkspace,SW_HIDE);
        const bool refreshAfterBoard=g_deferredBoardExit;
        if(refreshAfterBoard)Board::Reset();
        g_deferredBoardExit=false;
        if(g_app.dataViewTransitionActive){
            if(g_workspaceEntryRevision==g_app.liveDocument.Revision()){
                SetTimer(g_app.window,2,8,nullptr);
                AdvanceStandaloneDatasetTabTransition();
            }else{
                g_app.dataViewTransitionActive=false;
                g_app.dataViewTransitionSurfacesReady=false;
                g_app.queuedDatasetTabIdentity.reset();
                RequestPreviewPresentation(true);
            }
        }else if(refreshAfterBoard)RequestPreviewPresentation(true);
        if(g_resumeEditorPlayback && g_workspaceEntryRevision==g_app.liveDocument.Revision())
        {
            g_app.playback.Play();g_app.playbackStartTick=std::chrono::steady_clock::now();
            ArmPreviewClock();
        }
        g_resumeEditorPlayback=false;
        SetFocus(g_editorFocus && IsWindowVisible(g_editorFocus)?g_editorFocus:g_app.navigation[static_cast<int>(g_app.page)]);
    }
    g_shellIndicator.Retarget(g_statsMode?1.0:g_dataMode?0.0:3.0,Standalone::UIMotion::NowMilliseconds(),
        Standalone::UIMotion::Duration::Selection,Standalone::UIMotion::Easing::EaseInOut,
        Workflow::WorkspaceUI::Native::MotionPreference());
    if(g_shellIndicator.Active())SetTimer(g_app.window,3,15,nullptr);
    RebuildApplicationMenu();
    RedrawWindow(g_app.window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_NOERASE);
}

void CreateControls()
{
    g_shellIndicator.Start(3,3,0,0,Standalone::UIMotion::Easing::Linear,Standalone::UIMotion::Preference::Disabled);
    for(std::size_t i=0;i<g_shellModes.size();++i)g_shellModes[i]=AddControl(L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,i==6?IdModelStudio:IdShellData+int(i));
    researchHelp=AddControl(L"BUTTON",L"Help  F1",BS_OWNERDRAW|WS_TABSTOP,IdResearchHelp);
    visualMenu=AddControl(L"BUTTON",L"▾",BS_OWNERDRAW|WS_TABSTOP,IdVisualMenu);
    paperPreview=AddControl(L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,IdPaperPreview);
    const int quickIds[]{IdPlotTools,Scientific3D::MenuId,IdResults};
    for(int n=0;n<3;++n)visualShortcuts[n]=AddControl(L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,quickIds[n]);
    shellTip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP,0,0,0,0,g_app.window,nullptr,GetModuleHandleW(nullptr),nullptr);
    ShellHint(g_shellModes[6],L"Mathematical Modeling & Simulation",true);

    ShellHint(researchHelp,L"F1",true);ShellHint(visualMenu,L"2D / 3D",true);
    for(int i=0;i<3;i++){
        aiTools[i]=AddControl(L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,AIStart+i);
        ShellHint(aiTools[i],L"Basic_S",true);
    }
    for (int index = 0; index < 5; ++index)
        g_app.navigation[index] = AddControl(L"BUTTON",L"",
            BS_OWNERDRAW | WS_TABSTOP, IdNavData + index);

    constexpr DWORD comboStyle = CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED |
        CBS_HASSTRINGS | WS_VSCROLL | WS_TABSTOP;
    g_app.chart = AddControl(WC_COMBOBOXW,L"",comboStyle,IdChart);
    g_app.chartCurrent = AddControl(L"STATIC",L"",SS_LEFT|SS_CENTERIMAGE,
        IdChartCurrent);
    g_app.changeChart = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdChangeChart);
    g_app.datasetChartSettings = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdDatasetChartSettings);
    g_app.datasetOperations = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdDatasetOperations);
    g_app.statisticalInference = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdStatisticalInference);
    g_app.datasetManager = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdDatasetManager);
    g_app.datasetTransform = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdDatasetTransform);
    g_app.data = AddControl(L"EDIT",L"",ES_MULTILINE|ES_AUTOVSCROLL|
        WS_VSCROLL|WS_BORDER|WS_TABSTOP,IdData);
    SetWindowTheme(g_app.data, Workflow::WorkspaceUI::Native::ThemeName(), nullptr);
    g_app.importData = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdImport);
    g_app.importWorkflowDataset = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdImportWorkflow);
    g_app.xDataMode = AddControl(WC_COMBOBOXW,L"",comboStyle,IdXDataMode);
    g_app.explicitX = AddControl(L"EDIT",L"",WS_BORDER|WS_TABSTOP,IdExplicitX);
    g_app.valueMode = AddControl(WC_COMBOBOXW,L"",comboStyle,IdValueMode);
    g_app.apply = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdApply);
    g_app.grid = AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdGrid);
    g_app.xAxis = AddControl(WC_COMBOBOXW,L"",comboStyle,IdXAxis);
    g_app.yAxis = AddControl(WC_COMBOBOXW,L"",comboStyle,IdYAxis);
    g_app.gridRows = AddControl(L"EDIT",L"5",ES_NUMBER|WS_BORDER|WS_TABSTOP,IdGridRows);
    g_app.gridColumns = AddControl(L"EDIT",L"5",ES_NUMBER|WS_BORDER|WS_TABSTOP,IdGridColumns);
    g_app.xAxisCustom = AddControl(L"EDIT",L"0",WS_BORDER|WS_TABSTOP,IdXAxisCustom);
    g_app.yAxisCustom = AddControl(L"EDIT",L"0",WS_BORDER|WS_TABSTOP,IdYAxisCustom);
    g_app.chartOption = AddControl(L"EDIT",L"0",WS_BORDER|WS_TABSTOP,IdChartOption);
    g_app.showXAxisTitle=AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdShowXAxisTitle);
    g_app.xAxisTitle=AddControl(L"EDIT",L"",WS_BORDER|WS_TABSTOP,IdXAxisTitle);
    g_app.showYAxisTitle=AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdShowYAxisTitle);
    g_app.yAxisTitle=AddControl(L"EDIT",L"",WS_BORDER|WS_TABSTOP,IdYAxisTitle);
    g_app.axisTitleColorMode = AddControl(WC_COMBOBOXW,L"",comboStyle,
        IdAxisTitleColorMode);
    g_app.axisTitleColor = AddControl(L"BUTTON",L"#FFFFFF",
        BS_OWNERDRAW|WS_TABSTOP,IdAxisTitleColor);
    g_app.fitEnabled = AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdFitEnabled);
    g_app.fitModel = AddControl(WC_COMBOBOXW,L"",comboStyle,IdFitModel);
    g_app.fitMode = AddControl(WC_COMBOBOXW,L"",comboStyle,IdFitMode);
    g_app.fitDegree = AddControl(L"EDIT",L"2",ES_NUMBER|WS_BORDER|WS_TABSTOP,IdFitDegree);
    g_app.fitWindow = AddControl(L"EDIT",L"3",ES_NUMBER|WS_BORDER|WS_TABSTOP,IdFitWindow);
    g_app.curveEquation=AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdCurveEquation);
    g_app.curveRSquared=AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdCurveRSquared);
    g_app.meanLine=AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdMeanLine);
    g_app.aboveBelow=AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdAboveBelow);
    g_app.meanArea=AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdMeanArea);
    g_app.sdBand=AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdSdBand);
    g_app.regression=AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdRegression);
    g_app.residuals=AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdResiduals);
    g_app.outliers=AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdOutliers);
    g_app.functionEnabled = AddControl(L"BUTTON",L"",
        BS_AUTOCHECKBOX|WS_TABSTOP,IdFunctionEnabled);
    g_app.functionEditor = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdFunctionEditor);
    g_app.animationEnabled = AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdAnimationEnabled);
    g_app.animationMode = AddControl(WC_COMBOBOXW,L"",comboStyle,IdAnimationMode);
    g_app.progress = AddControl(L"EDIT",L"100",ES_NUMBER|WS_BORDER|WS_TABSTOP,IdProgress);
    g_app.curveEditor = AddControl(kCurveClass,L"",WS_TABSTOP,IdCurveEditor);
    g_app.curveReset = AddControl(L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,IdCurveReset);
    g_app.play = AddControl(L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,IdPlay);
    g_app.pause = AddControl(L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,IdPause);
    g_app.stop = AddControl(L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,IdStop);
    g_app.duration = AddControl(L"EDIT",L"3.0",WS_BORDER|WS_TABSTOP,IdDuration);
    g_app.previewFpsLabel=AddLabel(L"Preview FPS",IdPreviewFpsLabel);
    g_app.previewFps=AddControl(WC_COMBOBOXW,L"",comboStyle,IdPreviewFps);
    g_app.exportFpsLabel=AddLabel(L"Export FPS",IdExportFpsLabel);
    g_app.exportFps=AddControl(WC_COMBOBOXW,L"",comboStyle,IdExportFps);
    AddComboItem(g_app.previewFps,L"Auto",0);
    AddComboItem(g_app.previewFps,L"30",30);
    AddComboItem(g_app.previewFps,L"60",60);
    AddComboItem(g_app.previewFps,L"120",120);
    AddComboItem(g_app.exportFps,L"30",30);
    AddComboItem(g_app.exportFps,L"60",60);
    AddComboItem(g_app.exportFps,L"120",120);
    SetComboValue(g_app.previewFps,60);SetComboValue(g_app.exportFps,30);
    g_app.maskAngle = AddControl(L"EDIT",L"0",WS_BORDER|WS_TABSTOP,IdMaskAngle);
    g_app.angleDial = AddControl(L"BasicS.AngleDial",L"",WS_DISABLED,IdAngleDial);
    g_app.angleEditor = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdAngleEditor);
    g_app.stagger = AddControl(L"EDIT",L"0",WS_BORDER|WS_TABSTOP,IdStagger);
    g_app.staggerOrder = AddControl(WC_COMBOBOXW,L"",comboStyle,IdStaggerOrder);
    (void)Standalone::ParametricControls::AttachDraggableNumericEdit(
        g_app.maskAngle,{-36000.0,36000.0,1.0,0.0,1});
    (void)Standalone::ParametricControls::AttachDraggableNumericEdit(
        g_app.stagger,{0.0,0.95,0.01,0.0,2});
    g_app.backgroundEnabled = AddControl(L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,IdBackgroundEnabled);
    g_app.backgroundPath = AddControl(L"EDIT",L"",WS_BORDER|WS_TABSTOP,IdBackgroundPath);
    g_app.backgroundFit = AddControl(WC_COMBOBOXW,L"",comboStyle,IdBackgroundFit);
    g_app.backgroundOpacity = AddControl(L"EDIT",L"100",WS_BORDER|WS_TABSTOP,IdBackgroundOpacity);
    g_app.backgroundScale = AddControl(L"EDIT",L"100",WS_BORDER|WS_TABSTOP,IdBackgroundScale);
    g_app.borderThickness = AddControl(L"EDIT",L"1",WS_BORDER|WS_TABSTOP,IdBorderThickness);
    g_app.browse = AddControl(L"BUTTON",L"...",BS_OWNERDRAW|WS_TABSTOP,IdBrowse);
    g_app.language = AddControl(WC_COMBOBOXW,L"",comboStyle,IdLanguage);
    g_app.status = AddControl(L"STATIC",L"Ready",SS_LEFT,IdStatus);
    g_app.exportPng = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdExportPng);
    g_app.styleEditor = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdStyleEditor);
    g_app.presentationEditor = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdPresentationEditor);
    g_app.workflowButton = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdWorkflow);
    g_app.mindMapButton=AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdMindMapButton);
    g_app.dashboardButton = AddControl(L"BUTTON",L"Dashboard",
        BS_OWNERDRAW|WS_TABSTOP,IdDashboard);
    g_app.timelineToggle=AddControl(L"BUTTON",L"Timeline",
        BS_OWNERDRAW|WS_TABSTOP,IdTimelineToggle);
    g_app.timelinePlay=AddControl(L"BUTTON",L"Play",BS_OWNERDRAW|WS_TABSTOP,IdTimelinePlay);
    g_app.timelinePause=AddControl(L"BUTTON",L"Pause",BS_OWNERDRAW|WS_TABSTOP,IdTimelinePause);
    g_app.timelineStop=AddControl(L"BUTTON",L"Stop",BS_OWNERDRAW|WS_TABSTOP,IdTimelineStop);
    g_app.timelineStart=AddControl(L"BUTTON",L"To Start",BS_OWNERDRAW|WS_TABSTOP,IdTimelineStart);
    g_app.timelineLoop=AddControl(L"BUTTON",L"Loop",BS_AUTOCHECKBOX|WS_TABSTOP,IdTimelineLoop);
    g_app.timelineType=AddControl(WC_COMBOBOXW,L"",comboStyle,IdTimelineType);
    g_app.timelineEasing=AddControl(WC_COMBOBOXW,L"",comboStyle,IdTimelineEasing);
    g_app.timelineClipStart=AddControl(L"EDIT",L"0",WS_BORDER|WS_TABSTOP,IdTimelineClipStart);
    g_app.timelineClipDuration=AddControl(L"EDIT",L"1",WS_BORDER|WS_TABSTOP,IdTimelineClipDuration);
    g_app.timelineClipEnabled=AddControl(L"BUTTON",L"Enable Clip",BS_AUTOCHECKBOX|WS_TABSTOP,IdTimelineClipEnabled);
    g_app.timelineDuration=AddControl(L"EDIT",L"3",WS_BORDER|WS_TABSTOP,IdTimelineDuration);
    g_app.timelineTime=AddControl(L"STATIC",L"0 / 3 s",SS_CENTER|SS_CENTERIMAGE,IdTimelineTime);
    g_app.projectMenuButton = AddControl(L"BUTTON",L"",
        BS_OWNERDRAW|WS_TABSTOP,IdProjectMenuButton);
    g_app.dataLabel=AddLabel(L"",IdDataLabel);
    g_app.xDataModeLabel=AddLabel(L"",IdXDataModeLabel);
    g_app.explicitXLabel=AddLabel(L"",IdExplicitXLabel);
    g_app.valueModeLabel=AddLabel(L"",IdValueModeLabel);
    g_app.chartLabel=AddLabel(L"",IdChartLabel);
    g_app.xAxisLabel=AddLabel(L"",IdXAxisLabel);
    g_app.yAxisLabel=AddLabel(L"",IdYAxisLabel);
    g_app.gridRowsLabel=AddLabel(L"",IdGridRowsLabel);
    g_app.gridColumnsLabel=AddLabel(L"",IdGridColumnsLabel);
    g_app.xAxisCustomLabel=AddLabel(L"",IdXAxisCustomLabel);
    g_app.yAxisCustomLabel=AddLabel(L"",IdYAxisCustomLabel);
    g_app.chartOptionLabel=AddLabel(L"",IdChartOptionLabel);
    g_app.axisTitleColorModeLabel=AddLabel(L"",IdAxisTitleColorModeLabel);
    g_app.axisTitleColorLabel=AddLabel(L"",IdAxisTitleColorLabel);
    g_app.modelReport=AddControl(L"EDIT",L"",ES_MULTILINE|ES_READONLY|WS_VSCROLL|WS_TABSTOP,9201);
    g_app.fitLabel=AddLabel(L"",IdFitLabel);
    g_app.fitModeLabel=AddLabel(L"",IdFitModeLabel);
    g_app.fitDegreeLabel=AddLabel(L"",IdFitDegreeLabel);
    g_app.fitWindowLabel=AddLabel(L"",IdFitWindowLabel);
    g_app.animationLabel=AddLabel(L"",IdAnimationLabel);
    g_app.progressLabel=AddLabel(L"",IdProgressLabel);
    g_app.curveLabel=AddLabel(L"",IdCurveLabel);
    g_app.durationLabel=AddLabel(L"",IdDurationLabel);
    g_app.maskAngleLabel=AddLabel(L"",IdMaskAngleLabel);
    g_app.staggerLabel=AddLabel(L"",IdStaggerLabel);
    g_app.staggerOrderLabel=AddLabel(L"",IdStaggerOrderLabel);
    g_app.backgroundLabel=AddLabel(L"",IdBackgroundLabel);
    g_app.backgroundFitLabel=AddLabel(L"",IdBackgroundFitLabel);
    g_app.backgroundOpacityLabel=AddLabel(L"",IdBackgroundOpacityLabel);
    g_app.backgroundScaleLabel=AddLabel(L"",IdBackgroundScaleLabel);
    g_app.borderThicknessLabel=AddLabel(L"",IdBorderThicknessLabel);
    g_app.languageLabel=AddLabel(L"",IdLanguageLabel);
    Relocalize();
    PopulateControls();
    UpdateContext();
}

void DrawTextLine(HDC dc, const wchar_t* text, RECT rectangle,
    COLORREF color, UINT format)
{
    const auto font=reinterpret_cast<HFONT>(SendMessageW(g_app.navigation[0],WM_GETFONT,0,0));
    const auto oldFont=font?SelectObject(dc,font):nullptr;
    SetBkMode(dc, TRANSPARENT); SetTextColor(dc, color);
    DrawTextW(dc,text,-1,&rectangle,format);
    if(oldFont)SelectObject(dc,oldFont);
}

void DrawOwnerButton(const DRAWITEMSTRUCT& item)
{
    const bool navigation = item.CtlID >= IdNavData &&
        item.CtlID <= IdNavPresentation;
    const bool shell=(item.CtlID>=IdShellData && item.CtlID<=IdShellModel)||item.CtlID==IdModelStudio;
    const bool selected = (item.hwndItem==paperPreview&&paperColors)||(navigation && static_cast<int>(g_app.page) ==
        static_cast<int>(item.CtlID - IdNavData)) ||
        (shell && item.CtlID==(flowPage?IdShellWorkflow:Scientific3D::ModelPage()?IdModelStudio:g_boardMode?IdShellDashboard:g_statsMode?IdShellStatistics:g_dataMode?(IsWindowVisible(GetDlgItem(g_dataWorkspace,491))?IdModelStudio:IdShellData):IdShellVisualization));
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    const COLORREF fillColor = pressed ? Pressed : selected ? Selected :
        !disabled&&GetPropW(item.hwndItem,L"BasicS.Hover")?Hover:ControlBackground;
    const bool quick=std::find(visualShortcuts.begin(),visualShortcuts.end(),item.hwndItem)!=visualShortcuts.end();
    const bool primary=item.hwndItem==g_app.exportPng||item.hwndItem==g_app.apply;
    const bool flat=shell||navigation||quick||item.hwndItem==visualMenu||item.hwndItem==researchHelp;
    const bool plainTab=flat&&!selected&&!pressed&&!GetPropW(item.hwndItem,L"BasicS.Hover");
    if(!disabled&&!pressed&&(shell||navigation||primary)&& (selected||primary)){
        ShellSurfaces::active(item.hDC,item.rcItem,GetDpiForWindow(item.hwndItem),
            shell||item.hwndItem==g_app.exportPng?Background:Panel);
    }else if(plainTab){
        SetDCBrushColor(item.hDC,shell||item.hwndItem==researchHelp?Background:Panel);
        FillRect(item.hDC,&item.rcItem,HBRUSH(GetStockObject(DC_BRUSH)));
    }else Workflow::WorkspaceUI::Native::DrawRoundedSurface(item.hDC,item.rcItem,
        GetDpiForWindow(item.hwndItem),primary&&!disabled&&!pressed?Selected:fillColor,
        primary&&!disabled?Accent:flat?fillColor:(item.itemState&ODS_FOCUS)?Accent:Workflow::WorkspaceUI::Current::ControlBorder,
        shell||item.hwndItem==researchHelp?Background:Panel);
    wchar_t caption[128]{};GetWindowTextW(item.hwndItem,caption,128);
    if(item.itemState&ODS_FOCUS){RECT focus=item.rcItem;InflateRect(&focus,-3,-3);DrawFocusRect(item.hDC,&focus);}
    if(navigation) {
        const double location=g_app.navigationIndicator.Current();
        const int stride=Scale(Workflow::WorkspaceUI::Current::metrics.navigationHeight+8);
        const int top=static_cast<int>((location-(item.CtlID-IdNavData))*stride);
        RECT indicator{item.rcItem.left,top,item.rcItem.left+Scale(3),top+Scale(Workflow::WorkspaceUI::Current::metrics.navigationHeight)};
        RECT clipped{};if(IntersectRect(&clipped,&indicator,&item.rcItem)){SetDCBrushColor(item.hDC,Workflow::WorkspaceUI::Current::Accent);FillRect(item.hDC,&clipped,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));}
    }
    if(shell&&!Scientific3D::ModelPage())
    {
        RECT first{},second{},own{};GetWindowRect(g_shellModes[0],&first);GetWindowRect(g_shellModes[1],&second);GetWindowRect(item.hwndItem,&own);
        const double value=flowPage?5.0:g_boardMode?4.0:g_dataMode&&!g_statsMode&&IsWindowVisible(GetDlgItem(g_dataWorkspace,491))?2.0:g_shellIndicator.Current();
        const auto idx=static_cast<size_t>(std::clamp(value,0.,6.));
        constexpr int order[]{0,2,6,1,4,3,5};
        GetWindowRect(g_shellModes[order[idx]],&first);GetWindowRect(g_shellModes[order[(std::min)(idx+1,size_t(6))]],&second);
        const auto blend=[&](LONG a,LONG b){return static_cast<LONG>(a+(b-a)*(value-idx));};
        RECT indicator{blend(first.left,second.left)-own.left+Scale(5),blend(first.bottom,second.bottom)-own.top-Scale(4),
            blend(first.right,second.right)-own.left-Scale(5),blend(first.bottom,second.bottom)-own.top-Scale(2)};
        RECT clipped{};if(IntersectRect(&clipped,&indicator,&item.rcItem))
        {SetDCBrushColor(item.hDC,Accent);FillRect(item.hDC,&clipped,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));}
    }
    RECT text=item.rcItem;text.left+=Scale(navigation?12:4);
    using Workflow::WorkspaceUI::Native::LineIcon;
    const bool workspace=item.CtlID==IdWorkflow||item.CtlID==IdMindMapButton||item.CtlID==IdDashboard;
    if(navigation||workspace||shell||quick) {
        const std::array icons{LineIcon::Data,LineIcon::Chart,LineIcon::Analysis,LineIcon::Workflow,LineIcon::Dashboard,LineIcon::MindMap,LineIcon::Model};
        const auto icon=quick?(item.CtlID==IdPlotTools?LineIcon::Model:item.CtlID==IdResults?LineIcon::Data:LineIcon::Dashboard):shell?icons[item.CtlID==IdModelStudio||item.CtlID==IdShellModel?6:item.CtlID-IdShellData]:navigation?static_cast<LineIcon>(item.CtlID-IdNavData):
            item.CtlID==IdWorkflow?LineIcon::Workflow:item.CtlID==IdMindMapButton?LineIcon::MindMap:LineIcon::Dashboard;
        SIZE captionSize{};
        if(shell){
            auto font=HFONT(SendMessageW(g_app.navigation[0],WM_GETFONT,0,0));
            auto old=font?SelectObject(item.hDC,font):nullptr;
            GetTextExtentPoint32W(item.hDC,caption,int(wcslen(caption)),&captionSize);
            if(old)SelectObject(item.hDC,old);
        }
        const int left=item.rcItem.left+(shell?std::max<int>(Scale(4),(item.rcItem.right-captionSize.cx-Scale(23))/2):Scale(10)),top=(item.rcItem.top+item.rcItem.bottom-Scale(18))/2;
        RECT area{left,top,left+Scale(18),top+Scale(18)};
        Workflow::WorkspaceUI::Native::DrawLineIcon(item.hDC,area,icon,disabled?Workflow::WorkspaceUI::Current::DisabledText:Text);
        text.left=area.right+Scale(shell?5:8);
    }
    if (item.CtlID == IdAxisTitleColor)
    {
        std::uint32_t color = PreviewState().axisTitleColor;
        (void)ReadColorButton(item.hwndItem, color);
        RECT swatch = item.rcItem;
        swatch.left += Scale(7); swatch.right = swatch.left + Scale(22);
        swatch.top += Scale(5); swatch.bottom -= Scale(5);
        const HBRUSH colorBrush = CreateSolidBrush(
            ColorCodec::InternalRgbToColorRef(color));
        FillRect(item.hDC, &swatch, colorBrush); DeleteObject(colorBrush);
        FrameRect(item.hDC, &swatch,
            reinterpret_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));
        text.left = swatch.right + Scale(5);
    }
    DrawTextLine(item.hDC,caption,text,ResolveStandaloneDarkTextColor(
        item.CtlID == IdAxisTitleColor
            ? StandaloneDarkTextRole::AxisTitleColorControl
            : StandaloneDarkTextRole::Button,
        !disabled),
        ((navigation||shell||quick)?DT_LEFT:DT_CENTER)|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
}

void DrawOwnerCombo(const DRAWITEMSTRUCT& item)
{
    const bool selected = (item.itemState & ODS_SELECTED) != 0;
    const HBRUSH fill=CreateSolidBrush(selected?Selected:Input);
    FillRect(item.hDC,&item.rcItem,fill);DeleteObject(fill);
    if(item.itemID==static_cast<UINT>(-1))return;
    const LRESULT length=SendMessageW(item.hwndItem,CB_GETLBTEXTLEN,item.itemID,0);
    if(length==CB_ERR)return;
    std::wstring text(static_cast<size_t>(length)+1,L'\0');
    SendMessageW(item.hwndItem,CB_GETLBTEXT,item.itemID,reinterpret_cast<LPARAM>(text.data()));
    RECT rectangle=item.rcItem;rectangle.left+=Scale(8);
    DrawTextLine(item.hDC,text.c_str(),rectangle,ResolveStandaloneDarkTextColor(
        StandaloneDarkTextRole::ComboItem,
        (item.itemState & ODS_DISABLED) == 0),
        DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
}

bool RenderChartDataGeometryWipe(Chart& chart,
    const Animation::RenderState& state, double angleDegrees,
    int width, int height, std::uint32_t background,
    StandaloneRenderBackend& output)
{
    StandaloneRenderBackend staticFrame(width, height), fullFrame(width, height);
    staticFrame.Clear(background); fullFrame.Clear(background);
    auto staticState = state, fullState = state;
    staticState.progress = 0.0f; fullState.progress = 1.0f;
    ChartRenderer staticRenderer(&staticFrame), fullRenderer(&fullFrame);
    staticRenderer.SetRenderState(staticState);
    fullRenderer.SetRenderState(fullState);
    chart.Draw(staticRenderer); chart.Draw(fullRenderer);
    std::vector<std::uint32_t> composed(staticFrame.Pixels().size());
    if (!Animation::ComposeDirectionalDataReveal(staticFrame.Pixels(),
            fullFrame.Pixels(), composed, width, height, state.progress,
            angleDegrees)) return false;
    return output.LoadOpaquePixels(width, height, std::move(composed));
}

#include "ProbeOverlay.inl"
#include "BoardBrush.inl"
#include "BoardContent.inl"
bool RenderStandalonePresentationEndpoint(const EditorState& editor,
    const DataModel::ResolvedChartPresentation& presentation,int width,
    int height,Rendering::RgbaSurface& surface,const Application::DashboardCard* owner=nullptr)
{
    if (!presentation.IsReady()) return false;
    Board::Trace cardTrace("allocation");
    StandaloneRenderBackend endpoint;
    endpoint.Resize(width, height);
    endpoint.Clear(Workflow::WorkspaceUI::TypedRgbFromColorRef(Background));
    cardTrace.mark("geometry");
    auto build = BuildEditorStateChart(editor, width, height, nullptr, nullptr,
        &presentation);
    cardTrace.mark("draw");
    if (!build.IsReady()) return false;
    if(owner)ProbeOverlay::configure(*build.chart,editor,owner->mapping,owner);
    const auto renderState = BuildEditorStateRenderState(editor);
    if (editor.animationEnabled && editor.animationMode == 4) {
        if (!RenderChartDataGeometryWipe(*build.chart, renderState,
                editor.animationMaskAngle, width, height,
                Workflow::WorkspaceUI::TypedRgbFromColorRef(Background),
                endpoint)) return false;
    } else {
        ChartRenderer renderer(&endpoint);
        renderer.SetRenderState(renderState);
        build.chart->Draw(renderer);
    }
    cardTrace.mark("overlay_surface");
    if(owner)ProbeOverlay::draw(*build.chart,endpoint,editor,owner->mapping,owner);
    return surface.ImportOpaqueRgb(endpoint.Pixels(), width, height);
}

std::vector<Color> MultiDatasetPolarColors(const EditorState& editor,
    std::size_t count)
{
    std::vector<Color> colors;colors.reserve(count);
    for(std::size_t index=0;index<count;++index)
    {
        std::uint32_t rgb=ColorRules::PaletteColor(editor.colorRule.palette,index);
        if(editor.colorRule.mode==ColorRules::ColorMode::Unified)
            rgb=editor.colorRule.unifiedColor;
        else if(editor.colorRule.mode==ColorRules::ColorMode::Custom&&
            !editor.data.empty())
            rgb=editor.data[index%editor.data.size()].color;
        Color color=Colors::FromInt(static_cast<int>(rgb));
        if(editor.opacityRule.mode==ColorRules::OpacityMode::Unified)
            color.a=static_cast<float>((std::clamp)(
                editor.opacityRule.unifiedOpacity,0,100))/100.0f;
        colors.push_back(color);
    }
    return colors;
}

bool DrawMultiDatasetPolarGeometry(ChartRenderer& renderer,
    const DataModel::MultiDatasetPolarGeometry& geometry,int width,int height,
    const EditorState& editor)
{
    if(!geometry.IsReady())return false;
    Color background=Colors::FromInt(static_cast<int>(editor.backgroundColor));
    background.a=static_cast<float>((std::clamp)(editor.backgroundOpacity,
        0.0,100.0)/100.0);
    renderer.DrawRectangle(0.0f,0.0f,static_cast<float>(width),
        static_cast<float>(height),background);
    for(const auto& source:geometry.sources)
        DrawPolarSectors(renderer,source.sectors,source.centerX,source.centerY);
    auto* text=renderer.GetTextRenderBackend();
    if(!text)return true;
    float titleY=4.0f;
    if(!editor.chartTitle.empty())
    {
        TextStyle titleStyle;titleStyle.fontSize=static_cast<float>(editor.chartTitleSize);
        titleStyle.color=editor.chartTitleColor;
        titleStyle.renderAlpha=renderer.GetRenderState().alpha;
        titleStyle.horizontalAlignment=TextHorizontalAlignment::Center;
        titleStyle.verticalAlignment=TextVerticalAlignment::Top;
        text->DrawFormalText({editor.chartTitle,
            {static_cast<float>(width)*.5f,titleY},titleStyle});
        titleY+=titleStyle.fontSize+3.0f;
    }
    if(!editor.chartSubtitle.empty())
    {
        TextStyle subtitleStyle;subtitleStyle.fontSize=
            static_cast<float>(editor.chartSubtitleSize);
        subtitleStyle.color=editor.chartSubtitleColor;
        subtitleStyle.renderAlpha=renderer.GetRenderState().alpha;
        subtitleStyle.horizontalAlignment=TextHorizontalAlignment::Center;
        subtitleStyle.verticalAlignment=TextVerticalAlignment::Top;
        text->DrawFormalText({editor.chartSubtitle,
            {static_cast<float>(width)*.5f,titleY},subtitleStyle});
    }
    TextStyle sourceStyle;sourceStyle.fontSize=12.0f;
    sourceStyle.color=editor.chartSubtitleColor;
    sourceStyle.renderAlpha=renderer.GetRenderState().alpha;
    sourceStyle.horizontalAlignment=TextHorizontalAlignment::Center;
    sourceStyle.verticalAlignment=TextVerticalAlignment::Top;
    for(const auto& source:geometry.sources)
        text->DrawFormalText({source.sourceLabel,
            {source.labelX,source.labelY},sourceStyle});
    const auto colors=MultiDatasetPolarColors(editor,geometry.categories.size());
    const float itemWidth=geometry.categories.empty()?0.0f:
        static_cast<float>(width)/static_cast<float>(geometry.categories.size());
    TextStyle legendStyle=sourceStyle;legendStyle.fontSize=11.0f;
    legendStyle.verticalAlignment=TextVerticalAlignment::Middle;
    for(std::size_t index=0;index<geometry.categories.size();++index)
    {
        const float center=itemWidth*(static_cast<float>(index)+.5f);
        renderer.DrawRectangle(center-itemWidth*.35f,
            static_cast<float>(height)-18.0f,center-itemWidth*.35f+9.0f,
            static_cast<float>(height)-9.0f,colors[index]);
        text->DrawFormalText({std::wstring(
            geometry.categories[index].displayLabel.begin(),
            geometry.categories[index].displayLabel.end()),
            {center,static_cast<float>(height)-13.0f},legendStyle});
    }
    return true;
}

bool RenderStandaloneMultiDatasetPolarEndpoint(const EditorState& editor,
    const DataModel::ResolvedMultiDatasetRenderPlan& plan,
    DataModel::MultiDatasetPresentationMode mode,int width,int height,
    Rendering::RgbaSurface& surface,std::wstring& diagnostic)
{
    const auto colors=MultiDatasetPolarColors(editor,
        plan.presentations.empty()?0:plan.presentations.front().categories.size());
    const auto geometry=DataModel::BuildMultiDatasetPolarGeometry(plan,mode,
        width,height,colors,static_cast<float>(editor.startAngle),
        editor.direction==0,editor.sliceBorder!=0,
        Colors::FromInt(static_cast<int>(editor.backgroundBorderColor)),
        static_cast<float>(editor.borderWidth),
        static_cast<float>((editor.chartTitle.empty()?0.0:editor.chartTitleSize+4.0)+
            (editor.chartSubtitle.empty()?0.0:editor.chartSubtitleSize+3.0)));
    if(!geometry.IsReady())
    {diagnostic=std::wstring(geometry.diagnostic.begin(),geometry.diagnostic.end());
     return false;}
    if(!surface.Resize(width,height))return false;
    StandaloneRenderBackend backend(surface);
    backend.Clear(Workflow::WorkspaceUI::TypedRgbFromColorRef(Background));
    ChartRenderer renderer(&backend);
    renderer.SetRenderState(BuildEditorStateRenderState(editor));
    return DrawMultiDatasetPolarGeometry(renderer,geometry,width,height,editor);
}

bool RenderStandaloneMultiDatasetEndpoint(const EditorState& editor,
    const DataModel::ResolvedMultiDatasetPresentation& resolved,int width,
    int height,Rendering::RgbaSurface& surface,std::wstring& diagnostic)
{
    const auto plan=DataModel::BuildMultiDatasetRenderPlan(resolved);
    if(!plan.IsReady())
    {diagnostic=std::wstring(plan.diagnostic.begin(),plan.diagnostic.end());return false;}
    if(resolved.chartType==ChartType::Polar&&editor.polarStyle==0&&
        (resolved.mode==DataModel::MultiDatasetPresentationMode::SideBySidePies||
         resolved.mode==DataModel::MultiDatasetPresentationMode::ConcentricRings))
        return RenderStandaloneMultiDatasetPolarEndpoint(editor,plan,resolved.mode,
            width,height,surface,diagnostic);
    if(plan.adapter==DataModel::MultiDatasetRenderAdapter::Combined)
        return RenderStandalonePresentationEndpoint(editor,
            plan.presentations.front(),width,height,surface);
    const std::uint32_t packed=
        Workflow::WorkspaceUI::TypedRgbFromColorRef(Background);
    const Rendering::Rgba8 background{
        static_cast<std::uint8_t>((packed>>16)&0xff),
        static_cast<std::uint8_t>((packed>>8)&0xff),
        static_cast<std::uint8_t>(packed&0xff),255};
    if(!surface.Resize(width,height))return false;surface.Clear(background);
    if(plan.adapter==DataModel::MultiDatasetRenderAdapter::Faceted)
    {
        const std::size_t count=plan.presentations.size();
        const int columns=static_cast<int>(std::ceil(std::sqrt(
            static_cast<double>(count))));
        const int rows=static_cast<int>((count+columns-1)/columns);
        constexpr int gap=8;
        for(std::size_t index=0;index<count;++index)
        {
            const int column=static_cast<int>(index)%columns;
            const int row=static_cast<int>(index)/columns;
            const int left=column*width/columns+gap/2;
            const int right=(column+1)*width/columns-gap/2;
            const int top=row*height/rows+gap/2;
            const int bottom=(row+1)*height/rows-gap/2;
            Rendering::RgbaSurface panel;
            if(right<=left||bottom<=top||!RenderStandalonePresentationEndpoint(
                    editor,plan.presentations[index],right-left,bottom-top,panel))
            {diagnostic=L"A Multi-Dataset facet could not be rendered.";return false;}
            if(!surface.Composite(panel,left,top))return false;
        }
        return true;
    }
    diagnostic=L"The selected Multi-Dataset renderer adapter is unsupported.";
    return false;
}

bool RenderStandaloneDatasetEndpoint(const EditorState& editor,
    const Application::EditorStateSession::DatasetChartState& datasetState,
    const DataModel::DatasetChartMapping& mapping, int width, int height,
    Rendering::RgbaSurface& surface,const Application::DashboardCard* owner=nullptr)
{
    const auto presentation = DataModel::ResolveDatasetChartView(
        datasetState.dataset, datasetState.filter, datasetState.grouping,
        datasetState.operations, mapping, datasetState.dataset.sourceId);
    return RenderStandalonePresentationEndpoint(editor,presentation,width,height,
        surface,owner);
}

struct KineticPickState {
    std::vector<KineticChart::Hit> hits;
    std::string source;
    uint64_t revision{};
    int width{},height{};
    std::optional<KineticChart::Model> regions;
} kineticPick;
struct PresentedField {
    std::string source,column;
    uint64_t revision{};
} presentedField;
bool RenderPreviewSurface(int width, int height,
    Workflow::TemporalEvaluationContext frameTime,
    std::optional<double> dataViewTransitionElapsedMilliseconds = std::nullopt,
    bool showDashboardSelection = true,
    const Application::DashboardState* dashboardOverride = nullptr,
    bool suppressDashboard = false, bool interactive = false)
{
    const auto rasterStart = std::chrono::steady_clock::now();
    (void)g_app.presentationGate.Consume();
    if(width<=0||height<=0)return false;
    if(interactive){presentedField={};kineticPick.hits.clear();kineticPick.regions.reset();}
    g_app.backend.ResetProfile();
    const Application::DashboardState* dashboard=dashboardOverride;
    if(!dashboard&&!suppressDashboard)
        dashboard=PreviewDashboard();
    if (!dashboard)
    {
        (void)g_app.workflow.Evaluate();
        const auto workflowOutput = Workflow::ResolveFormalOutput(
            g_app.workflow.Model().Runtime().Graph());
        if (workflowOutput.IsResolved())
        {
            const auto& runtime = g_app.workflow.Model().Runtime();
            const auto& store = g_app.workflow.Model().InstanceStore();
            auto workflowFrame = Standalone::RenderWorkflowFrame(runtime, store,
                *workflowOutput.producerNodeId, frameTime, width, height);
            if (workflowFrame.IsRendered())
            {
                auto pixels = workflowFrame.surface.FlattenRgb(
                    Workflow::WorkspaceUI::TypedRgbFromColorRef(Background) == 0
                        ? Rendering::Rgba8{0, 0, 0, 255}
                        : Rendering::Rgba8{
                            static_cast<std::uint8_t>((Workflow::WorkspaceUI::TypedRgbFromColorRef(Background) >> 16u) & 0xffu),
                            static_cast<std::uint8_t>((Workflow::WorkspaceUI::TypedRgbFromColorRef(Background) >> 8u) & 0xffu),
                            static_cast<std::uint8_t>(Workflow::WorkspaceUI::TypedRgbFromColorRef(Background) & 0xffu), 255});
                if (g_app.backend.LoadOpaquePixels(width, height, std::move(pixels)))
                {
                    g_app.performance.Record(Application::FramePhase::Rasterization,
                        std::chrono::steady_clock::now() - rasterStart);
                    return true;
                }
            }
            // A selected but unsupported Workflow visual fails closed. Never
            // substitute the unrelated Single Chart preview or preserve stale
            // pixels from a previous output.
            g_app.backend.Resize(width, height);
            g_app.backend.Clear(
                Workflow::WorkspaceUI::TypedRgbFromColorRef(Background));
            g_app.performance.Record(Application::FramePhase::Rasterization,
                std::chrono::steady_clock::now() - rasterStart);
            return true;
        }
    }
    g_app.backend.Resize(width,height);
    Board::previewRevision=0;
    g_app.backend.Clear(Workflow::WorkspaceUI::TypedRgbFromColorRef(Background));
    EditorState state = PreviewState();
    if(!dashboard&&state.chartType==int(ChartType::Line)){
        const auto& chart=PreviewDatasetChart();
        const auto& id=g_app.datasetBindingsCandidate.mainChart;
        auto record=id?g_app.session.Datasets().Resolve(*id):nullptr;
        if(chart&&KineticChart::kind(chart->dataset)==3&&!IsPhaseDiagram()){
            SetStatus(GetUILanguage()==UILanguage::TraditionalChinese?L"相圖需未修改的 T、P 與相界快照。請重新建立相圖。":L"Recreate the phase diagram from an unmodified T/P/boundary snapshot.",true);
            return false;
        }
        if(chart&&record&&record->revision==1&&!chart->filter&&!chart->grouping&&chart->operations.empty()
           &&KineticChart::matches(chart->dataset,chart->mapping)){
            try{
                if(KineticChart::kind(chart->dataset)>=6){
                    if(record->dataset.lineage.size()!=1||chart->dataset.lineage.front().transformationId!=record->dataset.lineage.front().transformationId||chart->dataset.lineage.front().sourceDatasetId!=record->dataset.lineage.front().sourceDatasetId)
                        throw std::invalid_argument("Scientific source changed. Rebind the chart.");
                    double progress=state.animationEnabled?frameTime.normalizedProgress:1.;
                    bool ok=g_app.backend.LoadOpaquePixels(width,height,Standalone::ScientificSnapshotPixels(*record,width,height,progress));
                    if(ok&&interactive&&record->dataset.columns.size()>6&&record->dataset.lineage.front().transformationId.starts_with("PDE.")){
                        auto selected=Numerical::Cartesian::selectTime(record->dataset.columns,progress);
                        presentedField={id->value,record->dataset.columns.at(selected.column).id,g_app.liveDocument.Revision()};
                    }
                    if(ok&&interactive&&record->dataset.lineage.front().transformationId.starts_with("Frames.Grid.")){
                        auto selected=ScientificData::Models::observationAt(record->dataset,2,progress);
                        presentedField={id->value,record->dataset.columns.at(selected.column).id,g_app.liveDocument.Revision()};
                    }
                    return ok;
                }
                auto model=KineticChart::make(chart->dataset);
                KineticPickState next{{},model.source,g_app.liveDocument.Revision(),width,height};
                KineticChart::render(model,width,height,interactive&&Workflow::WorkspaceUI::Current::theme==Workflow::WorkspaceUI::ThemeMode::Dark,
                    GetUILanguage()==UILanguage::TraditionalChinese,g_app.backend.MutablePixels(),interactive?&next.hits:nullptr,
                    state.animationEnabled?frameTime.normalizedProgress:1.);
                if(interactive&&model.tp&&std::any_of(model.groups.begin(),model.groups.end(),[](auto& g){return g.region;}))
                    next.regions=std::move(model);
                if(interactive)kineticPick=std::move(next);
                return true;
            }catch(const std::exception& e){
                std::string msg=e.what();SetStatus(std::wstring(msg.begin(),msg.end()),true);
                return false;
            }
        }
    }
    if (state.animationEnabled)
        state.animationProgress = static_cast<int>(std::lround(
            std::clamp(frameTime.normalizedProgress, 0.0, 1.0) * 100.0));
    if (dashboard)
    {
        Board::Trace frameTrace("prepare");
        if(interactive){
            Board::preparing=g_boardMode && Board::panel.pendingPage!=nullptr;
            if(Board::preparing)return true;
        }
        // Bounded unadorned board images. Selection and brush overlays
        // are transient. Never cache playback, exports, drag drafts or filters in flight.
        struct CachedFrame {
            uint64_t revision{};
            int w{},h{};
            COLORREF background{},text{};
            double progress{};
            UILanguage language{};
            UINT dpi{};
            int density{};
            Application::DashboardRenderResult rendered;
            decltype(ProbeOverlay::frames) axes;
            std::weak_ptr<const int> page;
        };
        static CachedFrame cache;
        static std::array<CachedFrame,2> recentFrames;
        const bool reusable=interactive && !dashboardOverride && g_app.CurrentDashboardSource() &&
            (g_boardMode || (Board::panel.activePage && Board::panel.activePage->rasterKey(g_app.session))) &&
            (dashboard->layout==Application::DashboardLayout::Research ||
             dashboard->layout==Application::DashboardLayout::Single) &&
            dashboard->animationTracks.empty() && !g_app.playback.NeedsPresentationWakeups() &&
            !g_app.dashboardResizeStart && !g_app.timelineDragStart && g_app.dashboardDragCard.empty() &&
            int64_t(width)*height<=4000000 && g_app.session.Dashboard() &&
            std::all_of(dashboard->cards.begin(),dashboard->cards.end(),[](const auto& c){
                return !c.visible || (c.content==Application::BoardContent::Chart &&
                    c.stableId.starts_with("pairs.") && c.multiDatasetSources.empty());
            });
        const auto pageKey=reusable && Board::panel.activePage
            ?Board::panel.activePage->rasterKey(g_app.session):nullptr;
        auto matches=[&](const CachedFrame& f){
            return f.rendered.success && (f.revision==g_app.session.Revision() ||
                (pageKey && f.page.lock()==pageKey)) &&
                f.w==width && f.h==height && f.background==Background && f.text==Text &&
                f.language==GetUILanguage() && f.progress==frameTime.normalizedProgress &&
                f.dpi==GetDpiForWindow(g_app.window) && f.density==int(Workflow::WorkspaceUI::Current::density);
        };
        if(interactive)for(auto& f:recentFrames){
            if(!reusable || (f.page.expired() && f.revision!=g_app.session.Revision()))f={};
            else if(!matches(cache) && matches(f))std::swap(cache,f);
        }
        const bool reuse=reusable && matches(cache);
        Application::DashboardRenderResult frame;
        if(reuse){
            frameTrace.mark("surfaceHit");
            frame=cache.rendered;
            ProbeOverlay::frames=cache.axes;
        }else{
        if(interactive){
            if(reusable && cache.rendered.success &&
               (cache.revision==g_app.session.Revision() || !cache.page.expired())){
                recentFrames[1]=std::move(recentFrames[0]);
                recentFrames[0]=std::move(cache);
            }
            cache={};
        }
        std::map<std::string,const DataModel::ResolvedChartPresentation*> prepared;
        if(interactive){
            for(auto& slot:Board::slots)slot.visible=false;
            bool pending=false,failed=false;
            for(const auto& card:dashboard->cards){
                if(card.content!=Application::BoardContent::Chart||!card.visible || !card.stableId.starts_with("pairs.") || !card.multiDatasetSources.empty())continue;
                Board::Trace lookup("lookup");
                auto& bindings=g_app.datasetBindingsCandidate.dashboardCards;
                auto it=bindings.find(card.stableId);
                if(it==bindings.end()){failed=true;continue;}
                auto record=g_app.session.Datasets().Resolve(it->second);
                if(!record || ((card.boardFilter||card.localFilter)&&record->id!=card.predicateSource)){
                    failed=true;continue;
                }
                if(Board::panel.activePage){
                    if(auto view=Board::panel.activePage->find(g_app.session,card,it->second)){
                        prepared.emplace(card.stableId,view);lookup.mark("validatedHit");continue;
                    }
                }
                auto slot=std::find_if(Board::slots.begin(),Board::slots.end(),[&](const auto& s){
                    return s.id==it->second && s.mapping==card.mapping &&
                        s.global==card.boardFilter && s.local==card.localFilter;
                });
                if(slot==Board::slots.end()){
                    Board::slots.push_back({it->second,card.mapping,card.boardFilter,card.localFilter,{},true});
                    slot=std::prev(Board::slots.end());
                }
                slot->visible=true;
                Application::EditorStateSession::DatasetChartState input;
                input.dataset=record->dataset;input.mapping=card.mapping;
                input.filter=card.localFilter;
                if(input.filter)input.mapping.source=DataModel::DatasetChartSource::Filtered;
                if(pending && !slot->projection.pending())continue;
                lookup.mark("projection");
                auto result=slot->projection.get(input,g_app.session.Revision(),it->second,record->revision,card.boardFilter);
                lookup.mark(result.hit?"hit":result.view?"completed":"waiting",result.elapsed);
                using Status=Standalone::PreviewProjection::Status;
                if(result.status==Status::Waiting)pending=true;
                else if(result.status==Status::Failed)failed=true;
                else prepared.emplace(card.stableId,result.view);
            }
            std::erase_if(Board::slots,[](auto& s){
                if(!s.visible)s.projection.reset();
                return !s.visible;
            });
            if(pending || failed){
                Board::preparing=!failed;
                if(failed || !SetTimer(g_app.window,Board::timer,16,nullptr))
                    SetStatus(L"Dashboard projection unavailable. Check mapping or resource budget.",true);
                return true;
            }
        }
        frameTrace.mark("boardRaster");
        const bool hasDashboardTimeline=!dashboard->animationTracks.empty();
        const double dashboardSeconds=(std::clamp)(frameTime.normalizedProgress,
            0.0,1.0)*dashboard->timelineDurationSeconds;
        auto renderCard=[&](const Application::DashboardCard& card,
                const Application::EvaluatedDashboardCardAnimation& animation,
                int cardWidth,int cardHeight,Rendering::RgbaSurface& surface,
                std::wstring& diagnostic)
            {
                if(card.content!=Application::BoardContent::Chart)
                    return DrawBoardContent(card,cardWidth,cardHeight,surface,diagnostic);
                EditorState cardState = card.chart;
                cardState.animationProgress=static_cast<int>(std::lround(
                    (std::clamp)(animation.easedProgress,0.0,1.0)*100.0));
                if(hasDashboardTimeline)
                {
                    cardState.animationCurve=DefaultAnimationCurve();
                    cardState.animationEasing=0;
                    cardState.animationEnabled=animation.type==
                            Application::DashboardAnimationType::Grow||
                        animation.type==Application::DashboardAnimationType::Reveal;
                    cardState.animationMode=animation.type==
                        Application::DashboardAnimationType::Grow?3:
                        animation.type==Application::DashboardAnimationType::Reveal?4:0;
                }
                if(!card.multiDatasetSources.empty())
                {
                    const auto multi=DataModel::ResolveMultiDatasetPresentation(
                        g_app.session.Datasets(),
                        static_cast<ChartType>(cardState.chartType),
                        cardState.polarStyle,card.multiDatasetMode,
                        card.multiDatasetSources);
                    if(!RenderStandaloneMultiDatasetEndpoint(cardState,multi,
                            cardWidth,cardHeight,surface,diagnostic))
                    {if(diagnostic.empty())diagnostic=std::wstring(
                        multi.diagnostic.begin(),multi.diagnostic.end());return false;}
                    return true;
                }
                if(auto view=prepared.find(card.stableId);view!=prepared.end())
                    return RenderStandalonePresentationEndpoint(cardState,*view->second,cardWidth,cardHeight,surface,&card);
                std::optional<Application::EditorStateSession::DatasetChartState>
                    cardDataset;
                const auto& bindings=g_app.datasetBindingsCandidate;
                auto binding=bindings.dashboardCards.find(card.stableId);
                const Application::DatasetId* id=binding==bindings.dashboardCards.end()
                    ? (bindings.mainChart?&*bindings.mainChart:nullptr)
                    : &binding->second;
                const auto* record=id?g_app.session.Datasets().Resolve(*id):nullptr;
                if(record)
                {
                    if(!card.stableId.starts_with("pairs.") && bindings.mainChart==*id && PreviewDatasetChart())
                        cardDataset=*PreviewDatasetChart();
                    else cardDataset.emplace();
                    cardDataset->dataset=record->dataset;
                }
                if (!cardDataset) { diagnostic = L"Dashboard Dataset binding is unavailable."; return false; }
                if(card.boardFilter||card.localFilter){
                    if(record->id!=card.predicateSource)return false;
                    cardDataset->mapping=card.mapping;cardDataset->filter=card.localFilter;
                    if(card.localFilter)cardDataset->mapping.source=DataModel::DatasetChartSource::Filtered;
                    auto view=Standalone::ResolveBoardProjection(*cardDataset,card.boardFilter);
                    return RenderStandalonePresentationEndpoint(cardState,view,cardWidth,cardHeight,surface);
                }
                if (!RenderStandaloneDatasetEndpoint(cardState, *cardDataset,
                        card.mapping, cardWidth, cardHeight, surface,&card))
                { diagnostic = L"Dashboard card mapping or rendering failed."; return false; }
                return true;
            };
        if(hasDashboardTimeline)
            frame=Application::RenderDashboardFrameAtTime(*dashboard,width,height,
                dashboardSeconds,renderCard);
        else
            frame=Application::RenderDashboardFrame(*dashboard,width,height,
                frameTime.normalizedProgress,
                [&](const Application::DashboardCard& card,int cardWidth,
                    int cardHeight,double time,Rendering::RgbaSurface& surface,
                    std::wstring& diagnostic)
                {
                    Application::EvaluatedDashboardCardAnimation animation;
                    animation.cardId=card.stableId;animation.easedProgress=time;
                    const auto result=renderCard(card,animation,cardWidth,cardHeight,
                        surface,diagnostic);
                    return result;
                });
        if (!frame.success)
        {
            SetStatus(frame.diagnostic.empty()
                ? L"Dashboard preview is unavailable." : frame.diagnostic, true);
            g_app.performance.Record(Application::FramePhase::Rasterization,
                std::chrono::steady_clock::now() - rasterStart);
            return true; // present the already-cleared surface; never retain stale pixels
        }
        if(reusable)cache={g_app.session.Revision(),width,height,Background,Text,
            frameTime.normalizedProgress,GetUILanguage(),GetDpiForWindow(g_app.window),
            int(Workflow::WorkspaceUI::Current::density),frame,ProbeOverlay::frames,pageKey};
        }
        if(showDashboardSelection&&!g_app.selectedDashboardCard.empty())
            for(const auto& layout:Application::ResolveDashboardLayout(*dashboard,
                width,height))if(layout.stableId==g_app.selectedDashboardCard||
                    std::find(g_app.selectedDashboardCards.begin(),
                        g_app.selectedDashboardCards.end(),layout.stableId)!=
                            g_app.selectedDashboardCards.end())
            {
                const std::array<std::pair<double,double>,4> outline{{
                    {static_cast<double>(layout.x),static_cast<double>(layout.y)},
                    {static_cast<double>(layout.x+layout.width-1),static_cast<double>(layout.y)},
                    {static_cast<double>(layout.x+layout.width-1),static_cast<double>(layout.y+layout.height-1)},
                    {static_cast<double>(layout.x),static_cast<double>(layout.y+layout.height-1)}}};
                frame.surface.StrokePath(outline,{66,153,225,255},1.0,true);
            }
        frameTrace.mark("flatten");
        auto pixels = frame.surface.FlattenRgb({24,24,27,255});
        const bool loaded = g_app.backend.LoadOpaquePixels(width, height,
            std::move(pixels));
        g_app.performance.Record(Application::FramePhase::Rasterization,
            std::chrono::steady_clock::now() - rasterStart);
        if(loaded && interactive && reusable)Board::previewRevision=g_app.session.Revision();
        if(loaded)frameTrace.mark("ready");
        return loaded;
    }
    if (g_app.dataViewTransitionActive && PreviewDatasetChart())
    {
        if (!g_app.dataViewTransitionSurfacesReady ||
            g_app.dataViewTransitionWidth != width ||
            g_app.dataViewTransitionHeight != height)
        {
            const auto& dataset = *PreviewDatasetChart();
            g_app.dataViewTransitionSurfacesReady =
                RenderStandaloneDatasetEndpoint(state, dataset,
                    g_app.dataViewTransitionSourceMapping, width, height,
                    g_app.dataViewTransitionSourceSurface) &&
                RenderStandaloneDatasetEndpoint(state, dataset,
                    g_app.dataViewTransitionDestinationMapping, width, height,
                    g_app.dataViewTransitionDestinationSurface);
            g_app.dataViewTransitionWidth = width;
            g_app.dataViewTransitionHeight = height;
        }
        if (g_app.dataViewTransitionSurfacesReady)
        {
            const auto elapsed = dataViewTransitionElapsedMilliseconds.value_or(
                std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() -
                        g_app.dataViewTransitionStart).count());
            const DataModel::DataViewTransitionSpecification specification{
                g_app.dataViewTransitionDestinationMapping.
                    dataViewTransitionEffect,
                g_app.dataViewTransitionDestinationMapping.
                    dataViewTransitionDurationMilliseconds,
                g_app.dataViewTransitionDestinationMapping.
                    dataViewTransitionEasing};
            Rendering::RgbaSurface frame;
            if (DataModel::EvaluateDataViewTransition(
                    g_app.dataViewTransitionSourceSurface,
                    g_app.dataViewTransitionDestinationSurface,
                    specification, elapsed, frame))
            {
                auto pixels = frame.FlattenRgb({
                    static_cast<std::uint8_t>((Workflow::WorkspaceUI::TypedRgbFromColorRef(Background) >> 16u) & 0xffu),
                    static_cast<std::uint8_t>((Workflow::WorkspaceUI::TypedRgbFromColorRef(Background) >> 8u) & 0xffu),
                    static_cast<std::uint8_t>(Workflow::WorkspaceUI::TypedRgbFromColorRef(Background) & 0xffu), 255});
                if (g_app.backend.LoadOpaquePixels(width, height,
                        std::move(pixels)))
                {
                    g_app.performance.Record(Application::FramePhase::Rasterization,
                        std::chrono::steady_clock::now() - rasterStart);
                    return true;
                }
            }
        }
    }
    if(interactive && awaitingProjection && !previewProjection.pending()){
        KillTimer(g_app.window,projectionTimer);
        awaitingProjection=false;
        g_app.previewChartDirty=true;
    }
    // Only the on-screen default chart paper follows the shell. Export receives
    // the document colours, including when its dimensions match the preview.
    const bool darkPaper=interactive && !paperColors && !dashboard && !state.backgroundImageEnabled &&
        Workflow::WorkspaceUI::Current::theme==Workflow::WorkspaceUI::ThemeMode::Dark &&
        state.backgroundColor==0xFFFFFF && state.backgroundOpacity==100 &&
        (state.chartType==int(ChartType::Bar)||state.chartType==int(ChartType::Line));
    static bool cachedDarkPaper=false;
    if(darkPaper){
        state.backgroundColor=Workflow::WorkspaceUI::TypedRgbFromColorRef(Panel);
        if(!state.backgroundBorderColor)state.backgroundBorderColor=Workflow::WorkspaceUI::TypedRgbFromColorRef(Workflow::WorkspaceUI::Current::Border);
        if(state.gridColor==0x808080)state.gridColor=Workflow::WorkspaceUI::TypedRgbFromColorRef(Workflow::WorkspaceUI::Current::ControlBorder);
    }
    if(cachedDarkPaper!=darkPaper){cachedDarkPaper=darkPaper;g_app.previewChartDirty=true;}
    if (g_app.previewChartDirty || g_app.previewChartWidth != width ||
        g_app.previewChartHeight != height)
    {
        const auto assemblyStart = std::chrono::steady_clock::now();
        std::wstring presentationDiagnostic;
        std::optional<DataModel::ResolvedChartPresentation> local;
        const DataModel::ResolvedChartPresentation* presentation=nullptr;
        const auto& source=PreviewDatasetChart();
        if(interactive && source && source->dataset.rows.size()>=10000)
        {
            using Status=Standalone::PreviewProjection::Status;
            const auto& binding=g_app.datasetBindingsCandidate.mainChart;
            const auto* record=binding?g_app.session.Datasets().Resolve(*binding):nullptr;
            auto result=previewProjection.get(*source,g_app.session.Revision(),
                binding,record?record->revision:0);
            if(result.status==Status::Waiting)
            {
                if(!awaitingProjection)
                    awaitingProjection=SetTimer(g_app.window,projectionTimer,16,nullptr)!=0;
                if(awaitingProjection){
                    g_app.previewChartDirty=true;
                    g_app.previewBuild={};
                    return true;
                }
                previewProjection.reset();
                result.status=Status::Failed;
            }
#ifdef BASIC_S_NATIVE_PROBE
            if(result.hit)++uiCounters.hits;
            else if(result.view){++uiCounters.projection.n;uiCounters.projection.ms+=result.elapsed;}
#endif
            if(result.status==Status::Ready)presentation=result.view;
            else presentationDiagnostic=result.view&&!result.view->diagnostic.empty()
                ?Utf8AxisLabel(result.view->diagnostic)
                :L"Preview unavailable. Check memory budget or retry after other tasks finish.";
        }
        else
        {
            if(interactive)previewProjection.reset();
            local=ResolveStandaloneDatasetPresentation(&presentationDiagnostic);
            if(local)presentation=&*local;
        }
        if(PreviewDatasetChart()&&!presentation)
        {
            g_app.previewBuild={};
            g_app.previewChartWidth=width;g_app.previewChartHeight=height;
            g_app.previewChartDirty=false;
            SetStatus(presentationDiagnostic.empty()?
                L"The Dataset mapping cannot be presented.":
                presentationDiagnostic,true);
            g_app.performance.Record(Application::FramePhase::ChartAssembly,
                std::chrono::steady_clock::now()-assemblyStart);
            g_app.performance.Record(Application::FramePhase::Rasterization,
                std::chrono::steady_clock::now()-rasterStart);
            return true;
        }
        UI_SAMPLE(geometry);
        g_app.previewBuild = BuildEditorStateChart(state, width, height,
            nullptr, nullptr, presentation);
        g_app.performance.Record(Application::FramePhase::ChartAssembly,
            std::chrono::steady_clock::now() - assemblyStart);
        g_app.previewChartWidth = width;
        g_app.previewChartHeight = height;
        g_app.previewChartDirty = false;
    }
    if(!g_app.previewBuild.IsReady())
    {
        SetStatus(g_app.previewBuild.error.empty()?
            L"The chart preview could not be rendered.":g_app.previewBuild.error,
            true);
        g_app.performance.Record(Application::FramePhase::Rasterization,
            std::chrono::steady_clock::now()-rasterStart);
        return true;
    }
    if(g_app.previewBuild.IsReady())
    {
        // Playback progress and custom easing handles change only the shared
        // RenderState.  Reuse animation-independent chart/function/statistical
        // geometry instead of rebuilding it for every wake-up.
        const auto animationStart = std::chrono::steady_clock::now();
        if(auto* series=dynamic_cast<MultiSeriesChart*>(g_app.previewBuild.chart.get()))
            series->SetInteractiveDetail(interactive);
        g_app.previewBuild.renderState = BuildEditorStateRenderState(state);
        g_app.performance.Record(Application::FramePhase::AnimationState,
            std::chrono::steady_clock::now() - animationStart);
        if(auto& ds=PreviewDatasetChart();ds)
            ProbeOverlay::configure(*g_app.previewBuild.chart,state,ds->mapping,nullptr);
        if (state.animationEnabled && state.animationMode == 4) {
            if (!RenderChartDataGeometryWipe(*g_app.previewBuild.chart,
                    g_app.previewBuild.renderState, state.animationMaskAngle,
                    width, height,
                    Workflow::WorkspaceUI::TypedRgbFromColorRef(Background),
                    g_app.backend)) return false;
        } else {
            ChartRenderer renderer(&g_app.backend);
            renderer.SetRenderState(g_app.previewBuild.renderState);
            g_app.previewBuild.chart->Draw(renderer);
        }
        if(auto& dataset=PreviewDatasetChart();dataset)
            ProbeOverlay::draw(*g_app.previewBuild.chart,g_app.backend,state,dataset->mapping,nullptr);
    }
    const auto& profile = g_app.backend.Profile();
    const auto recordMilliseconds = [](Application::FramePhase phase,
        double milliseconds)
    {
        g_app.performance.Record(phase,
            std::chrono::duration<double>(milliseconds / 1000.0));
    };
    recordMilliseconds(Application::FramePhase::FramebufferResize,
        profile.resizeMilliseconds);
    recordMilliseconds(Application::FramePhase::FramebufferClear,
        profile.clearMilliseconds);
    recordMilliseconds(Application::FramePhase::PrimitiveRasterization,
        profile.primitiveMilliseconds);
    recordMilliseconds(Application::FramePhase::TextRendering,
        profile.textMilliseconds);
    recordMilliseconds(Application::FramePhase::TextFramebufferCopy,
        profile.textFramebufferCopyMilliseconds);
    recordMilliseconds(Application::FramePhase::TextGdi,
        profile.textGdiMilliseconds);
    recordMilliseconds(Application::FramePhase::TextComposite,
        profile.textCompositeMilliseconds);
    recordMilliseconds(Application::FramePhase::ImageRendering,
        profile.imageMilliseconds);
    ++g_app.rasterProfileFrames;
    g_app.rasterDrawCalls += profile.drawCalls;
    g_app.rasterTriangles += profile.triangles;
    g_app.rasterQuads += profile.quads;
    g_app.rasterAxisAlignedOpaqueQuads += profile.axisAlignedOpaqueQuads;
    g_app.rasterRejectedTriangles += profile.rejectedTriangles;
    g_app.rasterTestedPixels += profile.testedPixels;
    g_app.rasterCoveredPixels += profile.coveredPixels;
    g_app.rasterBlendedPixels += profile.blendedPixels;
    g_app.rasterTranslucentPixels += profile.translucentPixels;
    g_app.rasterOpaquePixels += profile.opaquePixels;
    g_app.performance.Record(Application::FramePhase::Rasterization,
        std::chrono::steady_clock::now() - rasterStart);
    return g_app.previewBuild.IsReady();
}

void BlitBoardViewport(HDC dc,int width,int height);
void RenderPreview(HDC dc)
{
    const int width=g_app.preview.right-g_app.preview.left;
    const int height=g_app.preview.bottom-g_app.preview.top;
    // During native sizing, display only a completed same-revision surface.
    // WM_EXITSIZEMOVE invalidates for exact axes and final geometry.
    if(Board::interactiveResize && g_boardMode && g_app.CurrentDashboardSource() && !Board::panel.pendingPage &&
       Board::previewRevision && Board::previewRevision==g_app.session.Revision() &&
       !g_app.playback.NeedsPresentationWakeups() && !Board::preparing &&
       g_app.backend.Width()>0 && g_app.backend.Height()>0 && width>0 && height>0){
        Board::Trace sizing("resizePreview");
        const int w=g_app.backend.Width(),h=g_app.backend.Height();
        BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth=w;info.bmiHeader.biHeight=-h;
        info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
        StretchDIBits(dc,g_app.preview.left,g_app.preview.top,width,height,
            int(Board::panel.panX*w),int(Board::panel.panY*h),
            std::max(1,int(w/Board::panel.zoom)),std::max(1,int(h/Board::panel.zoom)),
            g_app.backend.Pixels().data(),&info,DIB_RGB_COLORS,SRCCOPY);
        return;
    }
    ProbeOverlay::frames.clear();
    ProbeOverlay::capturing=true;
    const bool rendered=RenderPreviewSurface(width,height,g_app.playback.Context(),std::nullopt,true,nullptr,false,true);
    ProbeOverlay::capturing=false;
    if(!rendered)return;
    if(g_boardMode && PreviewDashboard() && Board::preparing){
        DrawTextLine(dc,GetUILanguage()==UILanguage::TraditionalChinese?
            L"正在準備儀表板圖表…":L"Preparing dashboard charts…",
            g_app.preview,Text,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        return;
    }
    Board::Trace present("blit");
    BlitBoardViewport(dc,width,height);
}
void BlitBoardViewport(HDC dc,int width,int height){
    if(width<=0||height<=0)return;
    if(g_app.backend.Width()!=width||g_app.backend.Height()!=height){
        InvalidateRect(g_app.window,&g_app.preview,FALSE);
        return;
    }
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=width;info.bmiHeader.biHeight=-height;
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    const auto dibStart = std::chrono::steady_clock::now();
    StretchDIBits(dc,g_app.preview.left,g_app.preview.top,width,height,
        int(Board::panel.panX*width),int(Board::panel.panY*height),
        std::max(1,int(width/Board::panel.zoom)),std::max(1,int(height/Board::panel.zoom)),
        g_app.backend.Pixels().data(),&info,DIB_RGB_COLORS,SRCCOPY);
    BoardBrush::overlay(dc,width,height);
    g_app.performance.Record(Application::FramePhase::DibPresentation,
        std::chrono::steady_clock::now() - dibStart);
    FrameRect(dc,&g_app.preview,reinterpret_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));
}

bool ResolveStillExportTarget(StillExportTarget target,int& width,int& height,
    std::optional<Application::DashboardState>& ownedDashboard,
    const Application::DashboardState*& dashboard,bool& suppressDashboard,
    std::wstring& diagnostic)
{
    width=g_app.preview.right-g_app.preview.left;
    height=g_app.preview.bottom-g_app.preview.top;
    dashboard=PreviewDashboard();
    suppressDashboard=target==StillExportTarget::MainChart;
    if(target==StillExportTarget::SelectedDashboardCard)
    {
        if(!dashboard||g_app.selectedDashboardCard.empty())
        {diagnostic=L"Select a Dashboard card before exporting it.";return false;}
        const auto card=std::find_if(dashboard->cards.begin(),dashboard->cards.end(),
            [&](const auto& value){return value.stableId==g_app.selectedDashboardCard;});
        if(card==dashboard->cards.end())
        {diagnostic=L"The selected Dashboard CardId is unresolved.";return false;}
        ownedDashboard=*dashboard;
        ownedDashboard->layout=Application::DashboardLayout::Single;
        ownedDashboard->cards={*card};ownedDashboard->cards[0].slot=0;
        ownedDashboard->cards[0].usesExplicitPlacement=false;
        width=(std::max)(320,dashboard->width/2);
        height=(std::max)(240,dashboard->height/2);
        dashboard=&*ownedDashboard;
    }
    else if(target==StillExportTarget::SelectedDashboardCards)
    {
        if(!dashboard||g_app.selectedDashboardCards.size()<2)
        {diagnostic=L"Select at least two Dashboard cards with Ctrl+Click.";return false;}
        ownedDashboard=*dashboard;ownedDashboard->cards.clear();
        for(const auto& card:dashboard->cards)
            if(std::find(g_app.selectedDashboardCards.begin(),
                    g_app.selectedDashboardCards.end(),card.stableId)!=
                    g_app.selectedDashboardCards.end())
                ownedDashboard->cards.push_back(card);
        if(ownedDashboard->cards.size()<2)
        {diagnostic=L"A selected Dashboard CardId is unresolved.";return false;}
        const std::size_t count=ownedDashboard->cards.size();
        ownedDashboard->layout=count==2?Application::DashboardLayout::OneByTwo:
            count==3?Application::DashboardLayout::MainWithSideCharts:
            count==4?Application::DashboardLayout::TwoByTwo:
                     Application::DashboardLayout::ThreeAboveTwoBelow;
        if(count>Application::DashboardLayoutCapacity(ownedDashboard->layout))
        {diagnostic=L"Too many Dashboard cards are selected for combined export.";return false;}
        for(std::size_t index=0;index<count;++index)
        {ownedDashboard->cards[index].slot=static_cast<std::uint32_t>(index);
         ownedDashboard->cards[index].usesExplicitPlacement=false;}
        width=dashboard->width;height=dashboard->height;
        dashboard=&*ownedDashboard;
    }
    else if(target==StillExportTarget::EntireDashboard)
    {
        if(!dashboard)
        {diagnostic=L"No Dashboard is available for export.";return false;}
        width=dashboard->width;height=dashboard->height;
    }
    if(width<=0||height<=0)
    {diagnostic=L"The export dimensions are invalid.";return false;}
    return true;
}

bool DrawPresentationSvg(const EditorState& editor,
    const DataModel::ResolvedChartPresentation& presentation,
    Standalone::SvgRenderBackend& backend,int left,int top,int width,int height,
    std::wstring& diagnostic,bool transparentBackground=false,
    const RECT* clipRect=nullptr)
{
    if(!presentation.IsReady()||width<=0||height<=0)
    {diagnostic=L"The chart presentation is invalid.";return false;}
    if(editor.animationEnabled&&editor.animationMode==4&&
        editor.animationProgress>0&&editor.animationProgress<100)
    {diagnostic=L"Directional data wipe has no vector SVG primitive.";return false;}
    EditorState state=editor;
    if(transparentBackground)
    {state.backgroundOpacity=0.0;state.borderOpacity=0.0;
     state.backgroundImageEnabled=0;}
    auto build=BuildEditorStateChart(state,width,height,nullptr,nullptr,&presentation);
    if(!build.IsReady())
    {diagnostic=build.error.empty()?L"The chart could not be built.":build.error;return false;}
    if(clipRect)backend.SetViewportClipped(static_cast<float>(left),
        static_cast<float>(top),static_cast<float>(clipRect->left),
        static_cast<float>(clipRect->top),
        static_cast<float>(clipRect->right-clipRect->left),
        static_cast<float>(clipRect->bottom-clipRect->top));
    else backend.SetViewport(static_cast<float>(left),static_cast<float>(top),
        static_cast<float>(width),static_cast<float>(height));
    ChartRenderer renderer(&backend);
    renderer.SetRenderState(BuildEditorStateRenderState(state));
    build.chart->Draw(renderer);
    if(backend.HasUnsupportedImage())
    {diagnostic=L"SVG export does not embed raster Background Images.";return false;}
    return true;
}

bool DrawMultiDatasetSvg(const EditorState& editor,
    const DataModel::ResolvedMultiDatasetPresentation& resolved,
    Standalone::SvgRenderBackend& backend,int left,int top,int width,int height,
    std::wstring& diagnostic)
{
    const auto plan=DataModel::BuildMultiDatasetRenderPlan(resolved);
    if(!plan.IsReady())
    {diagnostic=std::wstring(plan.diagnostic.begin(),plan.diagnostic.end());return false;}
    if(resolved.chartType==ChartType::Polar&&editor.polarStyle==0&&
        (resolved.mode==DataModel::MultiDatasetPresentationMode::SideBySidePies||
         resolved.mode==DataModel::MultiDatasetPresentationMode::ConcentricRings))
    {
        const auto colors=MultiDatasetPolarColors(editor,
            plan.presentations.front().categories.size());
        const auto geometry=DataModel::BuildMultiDatasetPolarGeometry(plan,
            resolved.mode,width,height,colors,static_cast<float>(editor.startAngle),
            editor.direction==0,editor.sliceBorder!=0,
            Colors::FromInt(static_cast<int>(editor.backgroundBorderColor)),
            static_cast<float>(editor.borderWidth),
            static_cast<float>((editor.chartTitle.empty()?0.0:editor.chartTitleSize+4.0)+
                (editor.chartSubtitle.empty()?0.0:editor.chartSubtitleSize+3.0)));
        if(!geometry.IsReady())
        {diagnostic=std::wstring(geometry.diagnostic.begin(),
             geometry.diagnostic.end());return false;}
        backend.SetViewport(static_cast<float>(left),static_cast<float>(top),
            static_cast<float>(width),static_cast<float>(height));
        ChartRenderer renderer(&backend);
        renderer.SetRenderState(BuildEditorStateRenderState(editor));
        return DrawMultiDatasetPolarGeometry(renderer,geometry,width,height,editor);
    }
    if(plan.adapter==DataModel::MultiDatasetRenderAdapter::Combined)
        return DrawPresentationSvg(editor,plan.presentations.front(),backend,
            left,top,width,height,diagnostic);
    if(plan.adapter==DataModel::MultiDatasetRenderAdapter::Faceted)
    {
        const std::size_t count=plan.presentations.size();
        const int columns=static_cast<int>(std::ceil(std::sqrt(
            static_cast<double>(count))));
        const int rows=static_cast<int>((count+columns-1)/columns);
        constexpr int gap=8;
        for(std::size_t index=0;index<count;++index)
        {
            const int column=static_cast<int>(index)%columns;
            const int row=static_cast<int>(index)/columns;
            const int panelLeft=left+column*width/columns+gap/2;
            const int panelRight=left+(column+1)*width/columns-gap/2;
            const int panelTop=top+row*height/rows+gap/2;
            const int panelBottom=top+(row+1)*height/rows-gap/2;
            if(!DrawPresentationSvg(editor,plan.presentations[index],backend,
                    panelLeft,panelTop,panelRight-panelLeft,
                    panelBottom-panelTop,diagnostic))return false;
        }
        return true;
    }
    diagnostic=L"The selected Multi-Dataset SVG adapter is unsupported.";
    return false;
}

bool DrawDashboardSvg(const Application::DashboardState& dashboard,int width,
    int height,double timeSeconds,Standalone::SvgRenderBackend& backend,
    std::wstring& diagnostic)
{
    const auto timeline=Application::EvaluateDashboardAtTime(dashboard,timeSeconds);
    if(!timeline.IsReady())
    {diagnostic=timeline.diagnostic;return false;}
    for(const auto& placement:Application::ResolveDashboardLayout(
            dashboard,width,height))
    {
        const auto card=std::find_if(dashboard.cards.begin(),dashboard.cards.end(),
            [&](const auto& value){return value.stableId==placement.stableId;});
        if(card==dashboard.cards.end())
        {diagnostic=L"A Dashboard CardId is unresolved.";return false;}
        if(card->content!=Application::BoardContent::Chart){
            diagnostic=GetUILanguage()==UILanguage::TraditionalChinese?
                L"混合容器請使用 PNG 匯出。":L"Use PNG export for mixed research pages.";
            return false;
        }
        const auto evaluated=std::find_if(timeline.cards.begin(),timeline.cards.end(),
            [&](const auto& value){return value.cardId==card->stableId;});
        if(evaluated==timeline.cards.end()||!evaluated->visible)continue;
        EditorState state=card->chart;
        state.animationEnabled=evaluated->type==Application::DashboardAnimationType::Fade||
            evaluated->type==Application::DashboardAnimationType::Grow||
            evaluated->type==Application::DashboardAnimationType::Reveal;
        state.animationMode=evaluated->type==Application::DashboardAnimationType::Fade?5:
            evaluated->type==Application::DashboardAnimationType::Grow?3:
            evaluated->type==Application::DashboardAnimationType::Reveal?4:0;
        state.animationCurve=DefaultAnimationCurve();state.animationEasing=0;
        state.animationProgress=static_cast<int>(std::lround(
            (std::clamp)(evaluated->easedProgress,0.0,1.0)*100.0));
        const int slideOffset=evaluated->type==Application::DashboardAnimationType::Slide
            ?static_cast<int>(std::lround((1.0-evaluated->easedProgress)*
                placement.width)):0;
        const RECT clip{placement.x,placement.y,placement.x+placement.width,
            placement.y+placement.height};
        if(!card->multiDatasetSources.empty())
        {
            if(slideOffset!=0)
            {diagnostic=L"Dashboard Slide SVG is not available for Multi-Dataset cards.";
             return false;}
            const auto multi=DataModel::ResolveMultiDatasetPresentation(
                g_app.session.Datasets(),static_cast<ChartType>(state.chartType),
                state.polarStyle,card->multiDatasetMode,card->multiDatasetSources);
            if(!DrawMultiDatasetSvg(state,multi,backend,placement.x,placement.y,
                    placement.width,placement.height,diagnostic))return false;
            continue;
        }
        const auto& bindings=g_app.datasetBindingsCandidate;
        const auto binding=bindings.dashboardCards.find(card->stableId);
        const Application::DatasetId* id=binding==bindings.dashboardCards.end()
            ?(bindings.mainChart?&*bindings.mainChart:nullptr):&binding->second;
        const auto* record=id?g_app.session.Datasets().Resolve(*id):nullptr;
        if(!record)
        {diagnostic=L"Dashboard Dataset binding is unavailable.";return false;}
        const auto datasetState=PreviewDatasetChart().value_or(
            Application::EditorStateSession::DatasetChartState{});
        const auto presentation=DataModel::ResolveDatasetChartView(record->dataset,
            datasetState.filter,datasetState.grouping,datasetState.operations,
            card->mapping,record->id.value);
        if(!DrawPresentationSvg(state,presentation,backend,
                placement.x-slideOffset,placement.y,placement.width,
                placement.height,diagnostic,false,slideOffset?&clip:nullptr))return false;
    }
    return true;
}

void ExportPreviewSvg(StillExportTarget target)
{
    for(auto& r:g_app.session.DatasetBindings().probes.ranges)
        if(target==StillExportTarget::MainChart?r.source.chart=="main":r.source.chart.starts_with("card:")){
            SetStatus(GetUILanguage()==UILanguage::TraditionalChinese?L"局部範圍請匯出 PNG。":L"Use PNG for custom ranges.",true);
            return;
        }
    wchar_t path[MAX_PATH]=L"chart.svg";
    const wchar_t filter[]=L"SVG (*.svg)\0*.svg\0All files (*.*)\0*.*\0\0";
    OPENFILENAMEW dialog{sizeof(dialog)};dialog.hwndOwner=g_app.window;
    dialog.lpstrFilter=filter;dialog.lpstrFile=path;dialog.nMaxFile=MAX_PATH;
    dialog.lpstrDefExt=L"svg";dialog.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST;
    if(!GetSaveFileNameW(&dialog))return;
    int width=0,height=0;bool suppress=false;std::wstring diagnostic;
    std::optional<Application::DashboardState> ownedDashboard;
    const Application::DashboardState* dashboard=nullptr;
    if(!ResolveStillExportTarget(target,width,height,ownedDashboard,dashboard,
            suppress,diagnostic))
    {SetStatus(diagnostic,true);return;}
    Standalone::SvgRenderBackend backend(width,height,
        Workflow::WorkspaceUI::TypedRgbFromColorRef(Background));
    bool success=false;
    if(target!=StillExportTarget::MainChart&&dashboard)
        success=DrawDashboardSvg(*dashboard,width,height,
            g_app.playback.Progress()*dashboard->timelineDurationSeconds,
            backend,diagnostic);
    else if(PreviewDatasetChart())
    {
        const auto presentation=ResolveStandaloneDatasetPresentation(&diagnostic);
        success=presentation&&DrawPresentationSvg(PreviewState(),*presentation,
            backend,0,0,width,height,diagnostic);
        if(!success&&diagnostic.empty())
            diagnostic=L"The Dataset mapping cannot be exported.";
    }
    else
    {
        auto build=BuildEditorStateChart(PreviewState(),width,height);
        if(build.IsReady())
        {
            backend.SetViewport(0,0,static_cast<float>(width),static_cast<float>(height));
            ChartRenderer renderer(&backend);
            renderer.SetRenderState(BuildEditorStateRenderState(PreviewState()));
            build.chart->Draw(renderer);success=!backend.HasUnsupportedImage();
            if(!success)diagnostic=L"SVG export does not embed raster Background Images.";
        }
        else diagnostic=build.error;
    }
    if(success)
    {
        std::ofstream output(std::filesystem::path(path),std::ios::binary);
        const auto document=backend.Document();
        output.write(document.data(),static_cast<std::streamsize>(document.size()));
        success=static_cast<bool>(output);
    }
    if(!success)
    {SetStatus(diagnostic.empty()?L"SVG export failed.":diagnostic,true);return;}
    SetStatus(std::wstring(GetString(UIStringKey::WorkflowExportSucceeded)));
}

void ExportPreviewPng(StillExportTarget target)
{
    wchar_t path[MAX_PATH] = L"chart.png";
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.hwndOwner = g_app.window;
    std::wstring filter(GetString(UIStringKey::ExportPng));
    filter += L" (*.png)"; filter.push_back(L'\0');
    filter += L"*.png"; filter.push_back(L'\0');
    filter += GetString(UIStringKey::AllFiles); filter.push_back(L'\0');
    filter += L"*.*"; filter.push_back(L'\0'); filter.push_back(L'\0');
    dialog.lpstrFilter = filter.c_str();
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrDefExt = L"png";
    dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (!GetSaveFileNameW(&dialog)) return;
    int width=0,height=0;std::wstring diagnostic;
    std::optional<Application::DashboardState> selectedDashboard;
    const Application::DashboardState* dashboard=nullptr;
    bool suppressDashboard=false;
    if(!ResolveStillExportTarget(target,width,height,selectedDashboard,dashboard,
            suppressDashboard,diagnostic))
    {SetStatus(diagnostic,true);return;}
    // Capture one explicit time after the file dialog. Export evaluates that
    // deterministic frame and never advances or mutates playback state.
    const auto exportTime = g_app.playback.Context();
    const std::optional<double> transitionTime =
        g_app.dataViewTransitionActive
        ? std::optional<double>(std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() -
                g_app.dataViewTransitionStart).count())
        : std::nullopt;
    if (!RenderPreviewSurface(width,height,exportTime,transitionTime,false,
            target==StillExportTarget::EntireDashboard||
            target==StillExportTarget::SelectedDashboardCard||
            target==StillExportTarget::SelectedDashboardCards?dashboard:nullptr,
            suppressDashboard))
    {
        SetStatus(std::wstring(GetString(UIStringKey::WorkflowExportFailed)), true);
        return;
    }
    // The standalone surface is a flattened Windows BGRX bitmap. X is
    // padding, not transparency. Normalize only this still export boundary.
    auto& pixels=g_app.backend.MutablePixels();
    if(pixels.size()!=size_t(width)*size_t(height)){
        SetStatus(std::wstring(GetString(UIStringKey::WorkflowExportFailed)),true);
        return;
    }
    for(auto& pixel:pixels)pixel|=0xff000000u;
    if (!Application::EncodePngBgra(path, width, height,
            reinterpret_cast<const std::uint8_t*>(g_app.backend.Pixels().data()),
            static_cast<std::size_t>(width) * 4u))
    {
        SetStatus(std::wstring(GetString(UIStringKey::WorkflowExportFailed)), true);
        return;
    }
    SetStatus(std::wstring(GetString(UIStringKey::WorkflowExportSucceeded)));
}

std::optional<std::filesystem::path> ChooseAnimationOutput(
    Application::AnimationExportFormat format)
{
    if (format == Application::AnimationExportFormat::PngSequence)
    {
        BROWSEINFOW browse{}; browse.hwndOwner = g_app.window;
        browse.lpszTitle = L"Select PNG sequence output directory";
        browse.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        PIDLIST_ABSOLUTE item = SHBrowseForFolderW(&browse);
        if (!item) return std::nullopt;
        wchar_t path[MAX_PATH]{}; const bool ok = SHGetPathFromIDListW(item,path)!=FALSE;
        CoTaskMemFree(item); return ok ? std::optional<std::filesystem::path>(path)
            : std::nullopt;
    }
    wchar_t path[MAX_PATH]{};
    // Require an explicit name. A stale picker location must never silently
    // become an output just because an encoder was located beforehand.
    const wchar_t* filter = format == Application::AnimationExportFormat::AnimatedGif
        ? L"Animated GIF (*.gif)\0*.gif\0All files (*.*)\0*.*\0\0"
        : L"MP4 video (*.mp4)\0*.mp4\0All files (*.*)\0*.*\0\0";
    OPENFILENAMEW dialog{sizeof(dialog)}; dialog.hwndOwner=g_app.window;
    dialog.lpstrFilter=filter;dialog.lpstrFile=path;dialog.nMaxFile=MAX_PATH;
    // Do not inherit the executable picker directory.
    static std::wstring lastMovieFolder;
    if(lastMovieFolder.empty()){
        PWSTR folder{};
        if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Videos,0,nullptr,&folder))){
            lastMovieFolder=folder;CoTaskMemFree(folder);
        }
    }
    if(!lastMovieFolder.empty()){
        dialog.lpstrInitialDir=lastMovieFolder.c_str();
        dialog.lpstrTitle=GetUILanguage()==UILanguage::TraditionalChinese?
            L"選擇動畫輸出位置與檔名":L"Choose animation destination and file name";
    }
    dialog.lpstrDefExt=format==Application::AnimationExportFormat::AnimatedGif
        ? L"gif":L"mp4"; dialog.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetSaveFileNameW(&dialog))return std::nullopt;
    lastMovieFolder=std::filesystem::path(path).parent_path().wstring();
    return std::filesystem::path(path);
}

std::optional<std::filesystem::path> ChooseFfmpegExecutable()
{
    wchar_t path[MAX_PATH]=L"ffmpeg.exe";
    const wchar_t filter[]=L"FFmpeg executable (ffmpeg.exe)\0ffmpeg.exe\0Executable (*.exe)\0*.exe\0\0";
    OPENFILENAMEW dialog{sizeof(dialog)};dialog.hwndOwner=g_app.window;
    dialog.lpstrFilter=filter;dialog.lpstrFile=path;dialog.nMaxFile=MAX_PATH;
    dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&dialog) ? std::optional<std::filesystem::path>(path)
        : std::nullopt;
}

std::filesystem::path ApplicationPreferencesPath()
{
    PWSTR directory=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,KF_FLAG_CREATE,
            nullptr,&directory))||!directory)return {};
    const std::filesystem::path result=std::filesystem::path(directory)/
        L"Basic_S"/L"preferences.bin";
    CoTaskMemFree(directory);return result;
}

bool IsValidFfmpegExecutable(const std::filesystem::path& path)
{
    std::error_code error;
    if(!std::filesystem::is_regular_file(path,error)||error)return false;
    std::wstring name=path.filename().wstring();
    std::transform(name.begin(),name.end(),name.begin(),::towlower);
    return name==L"ffmpeg.exe";
}

bool SaveFfmpegPreference(const std::filesystem::path& path)
{
    Application::ApplicationPreferences preferences;
    preferences.ffmpegExecutable=std::filesystem::absolute(path).lexically_normal();
    std::string diagnostic;
    if(Application::ApplicationPreferencesStore::Save(ApplicationPreferencesPath(),
            preferences,diagnostic))return true;
    SetStatus(L"FFmpeg was selected, but its application preference could not be saved.",
        true);return false;
}

std::optional<std::filesystem::path> ConfigureFfmpegExecutable(bool firstUse)
{
    const bool chinese=GetUILanguage()==UILanguage::TraditionalChinese;
    if(firstUse)MessageBoxW(g_app.window,
        chinese?L"MP4 \u532f\u51fa\u9700\u8981 FFmpeg\u3002\u4e0b\u4e00\u500b\u5c0d\u8a71\u65b9\u584a\u662f\u9078\u64c7 ffmpeg.exe\uff0c\u4e0d\u662f\u9078\u64c7\u8f38\u51fa MP4 \u6a94\u6848\u3002\u8a2d\u5b9a\u5c07\u5132\u5b58\u5728\u61c9\u7528\u7a0b\u5f0f\u504f\u597d\u8a2d\u5b9a\u4e2d\uff0c\u4e0d\u6703\u5beb\u5165 .bspj\u3002":
        L"MP4 export requires FFmpeg. The next dialog selects ffmpeg.exe; it does not select the destination MP4 file. This machine-specific setting is stored in application preferences, never in .bspj.",
        chinese?L"\u8a2d\u5b9a FFmpeg":L"Configure FFmpeg",MB_OK|MB_ICONINFORMATION);
    const auto selected=ChooseFfmpegExecutable();if(!selected)return std::nullopt;
    if(!IsValidFfmpegExecutable(*selected))
    {MessageBoxW(g_app.window,chinese?L"\u9078\u64c7\u7684\u6a94\u6848\u4e0d\u662f\u53ef\u7528\u7684 ffmpeg.exe\u3002":
        L"The selected file is not a usable ffmpeg.exe.",
        chinese?L"FFmpeg \u7121\u6548":L"Invalid FFmpeg",MB_OK|MB_ICONERROR);
     return std::nullopt;}
    (void)SaveFfmpegPreference(*selected);return selected;
}

std::optional<std::filesystem::path> ResolveFfmpegExecutable()
{
    Application::ApplicationPreferences preferences;std::string diagnostic;
    const bool loaded=Application::ApplicationPreferencesStore::Load(
        ApplicationPreferencesPath(),preferences,diagnostic);
    if(loaded&&preferences.ffmpegExecutable&&
        IsValidFfmpegExecutable(*preferences.ffmpegExecutable))
        return preferences.ffmpegExecutable;
    if(loaded&&preferences.ffmpegExecutable)
    {
        const bool chinese=GetUILanguage()==UILanguage::TraditionalChinese;
        MessageBoxW(g_app.window,chinese?
            L"\u5148\u524d\u8a2d\u5b9a\u7684 FFmpeg \u5df2\u4e0d\u53ef\u7528\u3002\u8acb\u91cd\u65b0\u9078\u64c7 ffmpeg.exe\u3002":
            L"The configured FFmpeg executable is no longer available. Select ffmpeg.exe again.",
            chinese?L"FFmpeg \u9700\u8981\u91cd\u65b0\u8a2d\u5b9a":L"FFmpeg configuration unavailable",
            MB_OK|MB_ICONWARNING);
    }
    return ConfigureFfmpegExecutable(!loaded||!preferences.ffmpegExecutable);
}

void ExportAnimation(Application::AnimationExportFormat format,bool dashboardExport)
{
    std::optional<std::filesystem::path> encoder;
    if(format==Application::AnimationExportFormat::Mp4H264)
    {encoder=ResolveFfmpegExecutable();if(!encoder)return;}
    const auto output=ChooseAnimationOutput(format); if(!output)return;
    int width=g_app.preview.right-g_app.preview.left;
    int height=g_app.preview.bottom-g_app.preview.top;
    const auto& availableDashboard=g_app.dashboardCandidate?g_app.dashboardCandidate:
        g_app.session.Dashboard();
    const Application::DashboardState* dashboard=dashboardExport&&availableDashboard
        ?&*availableDashboard:nullptr;
    if(dashboard){width=dashboard->width;height=dashboard->height;}
    // Preview pixels follow the window, so odd sizes are common. Render the
    // full chart at even dimensions for 4:2:0; do not crop or change the view.
    else if(format==Application::AnimationExportFormat::Mp4H264&&width>0&&height>0){
        width+=width%2;
        height+=height%2;
    }
    Application::AnimationExportRequest request;
    request.format=format;request.output=*output;request.width=width;
    request.height=height;request.fps=Application::ExportFrameRateValue(
        g_app.exportFrameRate);
    if(format==Application::AnimationExportFormat::AnimatedGif)
    {
        const int effective=request.fps<=30?25:50;
        const std::wstring message=L"GIF timing uses centisecond delays and cannot "
            L"represent the selected rate exactly. Export at "+
            std::to_wstring(effective)+L" FPS instead?";
        if(MessageBoxW(g_app.window,message.c_str(),L"GIF frame-rate limitation",
                MB_OKCANCEL|MB_ICONINFORMATION)!=IDOK)return;
        request.fps=effective;
    }
    request.durationSeconds=dashboard?dashboard->timelineDurationSeconds:
        PreviewState().animationPreviewDuration;
    if(encoder)request.encoderExecutable=*encoder;
    const auto result=Application::ExportAnimationFrames(request,
        [width,height,dashboard,dashboardExport](std::size_t,double,double progress,
            std::vector<std::uint32_t>& pixels,std::wstring& diagnostic)
        {
            if(!RenderPreviewSurface(width,height,
                Workflow::TemporalEvaluationContext{progress},std::nullopt,false,
                dashboard,!dashboardExport))
            {diagnostic=L"The explicit-time frame could not be rendered.";return false;}
            pixels=g_app.backend.Pixels(); return true;
        },
        [](std::size_t completed,std::size_t total)
        {
            SetStatus(L"Exporting animation " + std::to_wstring(completed) +
                L" / " + std::to_wstring(total));
            UpdateWindow(g_app.window); return true;
        });
    SetStatus(result.Succeeded()
        ? L"Animation export completed."
        : (result.diagnostic.empty()?L"Animation export failed.":result.diagnostic),
        !result.Succeeded());
    RequestPreviewPresentation(true);
}

void ShowExportMenu()
{
    enum : UINT { Still=1,StillSvg,SelectedCard,SelectedCardSvg,
        SelectedCards,SelectedCardsSvg,EntireDashboard,EntireDashboardSvg,
        Sequence,Gif,Mp4,DashboardSequence,DashboardGif,DashboardMp4,
        ConfigureFfmpeg };
    HMENU menu=CreatePopupMenu(); if(!menu)return;
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    AppendMenuW(menu,MF_STRING,Still,zh?L"\u532f\u51fa\u4e3b\u5716 PNG":L"Export Main Chart PNG");
    AppendMenuW(menu,MF_STRING,StillSvg,zh?L"\u532f\u51fa\u4e3b\u5716 SVG":L"Export Main Chart SVG");
    if(PreviewDashboard())
    {
        AppendMenuW(menu,MF_STRING,SelectedCard,zh?L"\u532f\u51fa\u9078\u53d6\u5361\u7247 PNG":L"Export Selected Card PNG");
        AppendMenuW(menu,MF_STRING,SelectedCardSvg,zh?L"\u532f\u51fa\u9078\u53d6\u5361\u7247 SVG":L"Export Selected Card SVG");
        if(g_app.selectedDashboardCards.size()>1)
        {
            AppendMenuW(menu,MF_STRING,SelectedCards,zh?
                L"\u532f\u51fa\u591a\u5f35\u9078\u53d6\u5361\u7247 PNG":
                L"Export Selected Cards PNG");
            AppendMenuW(menu,MF_STRING,SelectedCardsSvg,zh?
                L"\u532f\u51fa\u591a\u5f35\u9078\u53d6\u5361\u7247 SVG":
                L"Export Selected Cards SVG");
        }
        AppendMenuW(menu,MF_STRING,EntireDashboard,zh?L"\u532f\u51fa\u5b8c\u6574\u5100\u8868\u677f PNG":L"Export Entire Dashboard PNG");
        AppendMenuW(menu,MF_STRING,EntireDashboardSvg,zh?L"\u532f\u51fa\u5b8c\u6574\u5100\u8868\u677f SVG":L"Export Entire Dashboard SVG");
    }
    AppendMenuW(menu,MF_STRING,Sequence,zh?L"\u532f\u51fa PNG \u5e8f\u5217":L"Export PNG sequence");
    AppendMenuW(menu,MF_STRING,Gif,zh?L"\u532f\u51fa GIF \u52d5\u756b":L"Export animated GIF");
    AppendMenuW(menu,MF_STRING,Mp4,zh?L"\u532f\u51fa MP4 (H.264)":L"Export MP4 (H.264)");
    if(PreviewDashboard())
    {
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,DashboardSequence,zh?
            L"\u532f\u51fa\u5100\u8868\u677f PNG \u5e8f\u5217":L"Export Dashboard PNG sequence");
        AppendMenuW(menu,MF_STRING,DashboardGif,zh?
            L"\u532f\u51fa\u5100\u8868\u677f GIF":L"Export Dashboard animated GIF");
        AppendMenuW(menu,MF_STRING,DashboardMp4,zh?
            L"\u532f\u51fa\u5100\u8868\u677f MP4 (H.264)":L"Export Dashboard MP4 (H.264)");
    }
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING,ConfigureFfmpeg,zh?L"\u8a2d\u5b9a FFmpeg...":
        L"Configure FFmpeg...");
    RECT rectangle{};GetWindowRect(g_app.exportPng,&rectangle);
    const UINT selected=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_LEFTALIGN,
        rectangle.left,rectangle.bottom,0,g_app.window,nullptr);DestroyMenu(menu);
    if(selected==Still)ExportPreviewPng(StillExportTarget::MainChart);
    else if(selected==StillSvg)ExportPreviewSvg(StillExportTarget::MainChart);
    else if(selected==SelectedCard)ExportPreviewPng(StillExportTarget::SelectedDashboardCard);
    else if(selected==SelectedCardSvg)ExportPreviewSvg(StillExportTarget::SelectedDashboardCard);
    else if(selected==SelectedCards)ExportPreviewPng(StillExportTarget::SelectedDashboardCards);
    else if(selected==SelectedCardsSvg)ExportPreviewSvg(StillExportTarget::SelectedDashboardCards);
    else if(selected==EntireDashboard)ExportPreviewPng(StillExportTarget::EntireDashboard);
    else if(selected==EntireDashboardSvg)ExportPreviewSvg(StillExportTarget::EntireDashboard);
    else if(selected==Sequence)ExportAnimation(Application::AnimationExportFormat::PngSequence,false);
    else if(selected==Gif)ExportAnimation(Application::AnimationExportFormat::AnimatedGif,false);
    else if(selected==Mp4)ExportAnimation(Application::AnimationExportFormat::Mp4H264,false);
    else if(selected==DashboardSequence)ExportAnimation(Application::AnimationExportFormat::PngSequence,true);
    else if(selected==DashboardGif)ExportAnimation(Application::AnimationExportFormat::AnimatedGif,true);
    else if(selected==DashboardMp4)ExportAnimation(Application::AnimationExportFormat::Mp4H264,true);
    else if(selected==ConfigureFfmpeg)(void)ConfigureFfmpegExecutable(false);
}

bool BuildWorkflowEditorSurface(int width, int height,
    const EditorState& state,
    const DataModel::ResolvedChartPresentation* presentation,
    Rendering::RgbaSurface& surface)
{
    if (width <= 0 || height <= 0) return false;
    StandaloneRenderBackend backend;
    backend.Resize(width, height);
    backend.Clear(Workflow::WorkspaceUI::TypedRgbFromColorRef(Background));
    auto build = BuildEditorStateChart(state, width, height, nullptr, nullptr,
        presentation);
    if (!build.IsReady()) return false;
    ChartRenderer renderer(&backend);
    renderer.SetRenderState(BuildEditorStateRenderState(state));
    build.chart->Draw(renderer);
    return surface.ImportOpaqueRgb(backend.Pixels(), width, height);
}

bool PresentWorkflowEditorSurface(HDC dc, const RECT& bounds,
    const Rendering::RgbaSurface& surface)
{
    const int width = bounds.right - bounds.left;
    const int height = bounds.bottom - bounds.top;
    if (!dc || width <= 0 || height <= 0 || surface.Width() != width ||
        surface.Height() != height) return false;
    const auto pixels = surface.FlattenRgb({
        static_cast<std::uint8_t>((Workflow::WorkspaceUI::TypedRgbFromColorRef(
            Background) >> 16u) & 0xffu),
        static_cast<std::uint8_t>((Workflow::WorkspaceUI::TypedRgbFromColorRef(
            Background) >> 8u) & 0xffu),
        static_cast<std::uint8_t>(Workflow::WorkspaceUI::TypedRgbFromColorRef(
            Background) & 0xffu), 255});
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    return StretchDIBits(dc, bounds.left, bounds.top, width, height,
        0, 0, width, height, pixels.data(), &info,
        DIB_RGB_COLORS, SRCCOPY) != GDI_ERROR;
}

bool RenderWorkflowEditorState(HDC dc, const RECT& bounds,
    const EditorState& state,
    const DataModel::ResolvedChartPresentation* presentation = nullptr)
{
    Rendering::RgbaSurface surface;
    return BuildWorkflowEditorSurface(bounds.right - bounds.left,
        bounds.bottom - bounds.top, state, presentation, surface) &&
        PresentWorkflowEditorSurface(dc, bounds, surface);
}

void LoadProjectionValues(const EditorState& state,
    WorkflowProjectionPageValues& values)
{
    values.dataValues.clear();
    for (const auto& point : state.data) values.dataValues.push_back(point.value);
    values.explicitXValues.assign(state.xData.values.begin(),
        state.xData.values.begin() + (std::min)(state.data.size(),
            state.xData.values.size()));
    values.xMode = static_cast<int>(state.xData.mode);
    values.valueMode = DataTransform::ValueModeToHostValue(state.valueMode);
    values.chartType = state.chartType;
    values.width = state.width;
    values.height = state.height;
    values.primaryColor = state.colorRule.unifiedColor;
    values.colorMode = state.colorRule.mode;
    values.palette = state.colorRule.palette;
    values.borderWidth = state.borderWidth;
    values.opacity = state.opacityRule.unifiedOpacity;
    values.animationEnabled = state.animationEnabled;
    values.animationMode = state.animationMode;
    values.animationEasing = state.animationEasing;
    values.animationRevealMode = state.animationRevealMode;
    values.animationGrowMode = state.animationGrowMode;
    values.animationStartValue = state.animationStartValue;
    values.animationEndValue = state.animationEndValue;
    values.animationTemporalSource = state.animationTemporalSource;
    values.animationPreviewDuration = state.animationPreviewDuration;
    values.animationHostStart = state.animationHostStart;
    values.animationHostEnd = state.animationHostEnd;
    values.animationCurve = state.animationCurve;
    values.functionDocument.inputMode = state.functionInputMode;
    values.functionDocument.expression = state.functionExpression;
    values.functionDocument.piecewise = state.piecewiseFunction;
    values.functionDocument.relationSystem = state.relationSystem;
    values.functionDocument.outputRange = state.functionOutputRange;
    values.functionExpression = state.functionExpression;
    values.functionXMin = state.functionXMin;
    values.functionXMax = state.functionXMax;
    values.functionViewportMode = static_cast<int>(state.functionViewportMode);
    values.functionViewportYMin = state.functionViewportYMin;
    values.functionViewportYMax = state.functionViewportYMax;
    values.functionColor = state.functionColor;
    values.functionWidth = state.functionWidth;
    values.functionOpacity = state.functionOpacity;
    values.meanLineEnabled = state.meanLineEnabled;
    values.aboveBelowMeanEnabled = state.aboveBelowMeanEnabled;
    values.sdBandEnabled = state.sdBandEnabled;
    values.regressionEnabled = state.regressionEnabled;
    values.outlierDetectionMode = state.outlierDetectionMode;
}

bool CaptureProjectionValues(const WorkflowProjectionPageValues& values,
    EditorState& state, std::wstring& error)
{
    state.data.clear();
    for (std::size_t index = 0; index < values.dataValues.size(); ++index)
        state.data.push_back({static_cast<float>(values.dataValues[index]),
            ColorRules::PaletteColor(0, index), 100});
    state.xData.mode = values.xMode == 1 ? XData::Mode::Explicit
        : XData::Mode::Ordinal;
    for (std::size_t index = 0; index < values.explicitXValues.size() &&
        index < state.xData.values.size(); ++index)
        state.xData.values[index] = values.explicitXValues[index];
    state.valueMode = DataTransform::ValueModeFromHostValue(values.valueMode);
    state.chartType = values.chartType;
    state.width = values.width;
    state.height = values.height;
    state.colorRule.unifiedColor = values.primaryColor;
    state.colorRule.mode = values.colorMode;
    state.colorRule.palette = values.palette;
    state.borderWidth = values.borderWidth;
    state.opacityRule.unifiedOpacity = static_cast<int>(values.opacity);
    state.animationEnabled = values.animationEnabled;
    state.animationMode = values.animationMode;
    state.animationEasing = values.animationEasing;
    state.animationRevealMode = values.animationRevealMode;
    state.animationGrowMode = values.animationGrowMode;
    state.animationStartValue = static_cast<float>(values.animationStartValue);
    state.animationEndValue = static_cast<float>(values.animationEndValue);
    state.animationTemporalSource = values.animationTemporalSource;
    state.animationPreviewDuration = values.animationPreviewDuration;
    state.animationHostStart = values.animationHostStart;
    state.animationHostEnd = values.animationHostEnd;
    state.animationCurve = values.animationCurve;
    state.functionInputMode = values.functionDocument.inputMode;
    state.functionExpression = values.functionDocument.expression;
    state.piecewiseFunction = values.functionDocument.piecewise;
    state.relationSystem = values.functionDocument.relationSystem;
    state.functionOutputRange = values.functionDocument.outputRange;
    state.functionExpression = values.functionExpression;
    state.functionXMin = values.functionXMin;
    state.functionXMax = values.functionXMax;
    state.functionViewportMode = static_cast<FunctionViewportMode>(
        values.functionViewportMode);
    state.functionViewportYMin = values.functionViewportYMin;
    state.functionViewportYMax = values.functionViewportYMax;
    state.functionColor = values.functionColor;
    state.functionWidth = values.functionWidth;
    state.functionOpacity = values.functionOpacity;
    state.meanLineEnabled = values.meanLineEnabled;
    state.aboveBelowMeanEnabled = values.aboveBelowMeanEnabled;
    state.sdBandEnabled = values.sdBandEnabled;
    state.regressionEnabled = values.regressionEnabled;
    state.outlierDetectionMode = values.outlierDetectionMode;
    return ValidateEditorState(state, error);
}

bool CaptureTransitionCandidate(const WorkflowProjectionPageValues& values,
    const Workflow::TransitionNodeState& current,
    Workflow::TransitionNodeState& candidate, std::wstring& status)
{
    candidate = current;
    candidate.mode = static_cast<Workflow::TransitionMode>((std::clamp)(
        values.transitionMode, 0, 5));
    candidate.previewProgress = (std::clamp)(values.transitionProgress /
        100.0, 0.0, 1.0);
    candidate.easing = static_cast<Animation::AnimationCurve>((std::clamp)(
        values.transitionEasing, 0, 3));
    candidate.pointStart = values.transitionPointStart;
    candidate.pointEnd = values.transitionPointEnd;
    candidate.integralUpperStart = values.transitionIntegralUpperStart;
    candidate.integralUpperEnd = values.transitionIntegralUpperEnd;
    candidate.previewDurationSeconds = values.transitionPreviewDuration;
    candidate.strategySelection = static_cast<
        Workflow::TransitionStrategySelection>((std::clamp)(
            values.transitionStrategySelection, 0, 9));
    candidate.appearance.mode = static_cast<
        Workflow::TransitionAppearanceMode>((std::clamp)(
            values.transitionAppearanceMode, 0, 1));
    candidate.appearance.fluidity = (std::clamp)(values.transitionFluidity /
        100.0, 0.0, 1.0);
    candidate.appearance.quality = static_cast<Workflow::LiquidQuality>(
        (std::clamp)(values.transitionLiquidQuality, 0, 3));
    candidate.appearance.splitMergeEventProgress = (std::clamp)(
        values.transitionSplitMergeEvent / 100.0, 0.0, 1.0);
    candidate.motion.profile = static_cast<Workflow::MotionProfile>(
        (std::clamp)(values.transitionMotionProfile, 0, 2));
    candidate.motion.stagger = (std::clamp)(values.transitionMotionStagger /
        100.0, 0.0, 1.0);
    const auto mathematicalMode = Mathematics::
        MathematicalAnimationModeFromValue(values.mathematicalAnimationMode);
    if (!mathematicalMode)
        return status = L"Invalid Mathematical Animation mode", false;
    candidate.mathematicalAnimation.mode = *mathematicalMode;
    candidate.mathematicalAnimation.constructionStyle = static_cast<
        Mathematics::FormulaConstructionStyle>((std::clamp)(
            values.mathematicalConstructionStyle, 0, 2));
    candidate.mathematicalAnimation.formulaStepDelay =
        values.mathematicalFormulaStepDelay;
    candidate.mathematicalAnimation.matrixCellStepDelay =
        values.mathematicalMatrixCellStepDelay;
    candidate.mathematicalAnimation.frameElementOffset =
        values.mathematicalFrameElementOffset;
    candidate.mathematicalAnimation.matrixTransformationSequence =
        values.matrixTransformationSequence;
    candidate.mathematicalAnimation.matrixCalculationSequence =
        values.matrixCalculationSequence;
    return true;
}

struct StandaloneDatasetBinding
{
    Workflow::VisualNodeState* visual = nullptr;
    const Workflow::DataResourceState* resource = nullptr;
};

const DataModel::TypedDataset* ResolveWorkflowDataset(
    const Workflow::DataResourceState* resource)
{
    return resource?g_app.workflow.Model().InstanceStore().ResolveDataset(*resource):
        nullptr;
}

bool RegisterWorkflowDataset(const Workflow::ResourceId& resourceId,
    const DataModel::TypedDataset& dataset,std::wstring name,std::wstring& status)
{
    const auto begun=g_app.liveDocument.BeginTransaction("Update Workflow Dataset");
    if(!begun.Succeeded()){status=begun.error;return false;}
    const auto prepared=g_app.liveDocument.PrepareTransaction(
        [&](Application::BasicSDocumentSnapshot& candidate,std::wstring& error)
        {
            auto found=candidate.datasetBindings.workflowResources.find(resourceId);
            Application::DatasetId id;
            Application::DatasetRegistryResult changed;
            if(found!=candidate.datasetBindings.workflowResources.end())
            {
                id=found->second;const auto* current=candidate.datasets.Resolve(id);
                if(!current){error=L"Workflow Dataset binding is unresolved";return false;}
                auto stored=dataset;stored.sourceId=id.value;
                changed=candidate.datasets.Replace(id,current->revision,std::move(stored));
            }
            else
            {
                id=Application::DeterministicDatasetId("workflow.resource."+
                    resourceId.Value());
                name=Standalone::DatasetManagerPresentation::UniqueDisplayName(
                    candidate.datasets,std::move(name));
                auto stored=dataset;stored.sourceId=id.value;
                changed=candidate.datasets.Create({id,std::move(name),1,std::move(stored),
                    {{Application::DatasetDependencyKind::WorkflowResource,
                        resourceId.Value()}}});
                candidate.datasetBindings.workflowResources[resourceId]=id;
            }
            if(changed.status!=Application::DatasetRegistryStatus::Success&&
                changed.status!=Application::DatasetRegistryStatus::NoChange)
            {error=L"Dataset Registry update failed";return false;}
            if(candidate.workflow.instances.BindRegisteredDataset(resourceId,id)!=
                Workflow::InstanceStateError::None)
            {error=L"Workflow Dataset binding failed";return false;}
            return true;
        });
    if(!prepared.Succeeded())
    {g_app.liveDocument.CancelTransaction();status=prepared.error;return false;}
    const auto committed=g_app.liveDocument.CommitTransaction();
    if(!committed.Succeeded()){status=committed.error;return false;}
    return true;
}

StandaloneDatasetBinding ResolveStandaloneDatasetBinding(
    const Workflow::WorkflowEditorContext& context)
{
    if (!context.activeNodeId) return {};
    auto& model = g_app.workflow.Model();
    auto* visual = model.InstanceStore().FindVisual(*context.activeNodeId);
    if (!visual) return {};
    for (const auto& [connectionId, connection] :
        model.Runtime().Graph().Connections())
    {
        (void)connectionId;
        if (connection.targetNodeId != *context.activeNodeId ||
            connection.targetPortId != Workflow::kChartDatasetInputPortId)
            continue;
        const auto* resource = model.InstanceStore().FindDataForNode(
            connection.sourceNodeId);
        return ResolveWorkflowDataset(resource)
            ? StandaloneDatasetBinding{visual, resource}
            : StandaloneDatasetBinding{};
    }
    return {};
}

bool StandaloneWorkflowProjection(WorkflowProjectionPageEvent event,
    const Workflow::WorkflowEditorContext& context,
    WorkflowProjectionPageValues& values, std::wstring& status, void*)
{
    if (!context.IsActive() ||
        g_app.workflowEditor.Context().activeNodeId != context.activeNodeId)
        return status = L"Workflow projection context changed", false;
    if (context.editorTarget == Workflow::EditorTarget::RelationSampling)
    {
        auto sampling = context.activeNodeId
            ? g_app.workflow.Model().InstanceStore().FindRelationSampling(
                *context.activeNodeId) : nullptr;
        if (!sampling) return status = L"Relation Sampling is unavailable", false;
        if (event == WorkflowProjectionPageEvent::Load)
        {
            values.relationSampling = sampling->specification;
            status = L"Ready";
            return true;
        }
        if (event == WorkflowProjectionPageEvent::Apply)
        {
            Workflow::RelationSamplingNodeController controller(
                *context.activeNodeId, sampling, g_app.workflow.Model().Runtime());
            if (!controller.Apply(values.relationSampling))
                return status = L"Invalid Relation Sampling specification", false;
            MarkDocumentDirty();
            status = L"Applied to Workflow Draft";
            return true;
        }
        if (event == WorkflowProjectionPageEvent::PreviewStateChanged)
        {
            status = L"Relation Sampling candidate is valid";
            return true;
        }
        return false;
    }
    if (context.editorTarget == Workflow::EditorTarget::Transition)
    {
        auto* transition = context.activeNodeId
            ? g_app.workflow.Model().InstanceStore().FindTransition(
                *context.activeNodeId) : nullptr;
        if (!transition) return status = L"Transition state is unavailable", false;
        if (event == WorkflowProjectionPageEvent::Load)
        {
            values.transitionMode = static_cast<int>(transition->mode);
            values.transitionProgress = transition->previewProgress * 100.0;
            values.transitionEasing = static_cast<int>(transition->easing);
            values.transitionPointStart = transition->pointStart;
            values.transitionPointEnd = transition->pointEnd;
            values.transitionIntegralUpperStart = transition->integralUpperStart;
            values.transitionIntegralUpperEnd = transition->integralUpperEnd;
            values.transitionPreviewDuration = transition->previewDurationSeconds;
            values.transitionStrategySelection = static_cast<int>(
                transition->strategySelection);
            values.transitionAppearanceMode = static_cast<int>(
                transition->appearance.mode);
            values.transitionFluidity = transition->appearance.fluidity * 100.0;
            values.transitionLiquidQuality = static_cast<int>(
                transition->appearance.quality);
            values.transitionSplitMergeEvent =
                transition->appearance.splitMergeEventProgress * 100.0;
            values.transitionMotionProfile = static_cast<int>(
                transition->motion.profile);
            values.transitionMotionStagger = transition->motion.stagger * 100.0;
            values.mathematicalAnimationMode = static_cast<int>(
                transition->mathematicalAnimation.mode);
            values.mathematicalConstructionStyle = static_cast<int>(
                transition->mathematicalAnimation.constructionStyle);
            values.mathematicalFormulaStepDelay =
                transition->mathematicalAnimation.formulaStepDelay;
            values.mathematicalMatrixCellStepDelay =
                transition->mathematicalAnimation.matrixCellStepDelay;
            values.mathematicalFrameElementOffset =
                transition->mathematicalAnimation.frameElementOffset;
            values.matrixTransformationSequence = transition->
                mathematicalAnimation.matrixTransformationSequence;
            values.matrixCalculationSequence = transition->
                mathematicalAnimation.matrixCalculationSequence;
            status = L"Ready";
            return true;
        }
        if (event == WorkflowProjectionPageEvent::PreviewStateChanged ||
            event == WorkflowProjectionPageEvent::MathematicalAnimationModeChanged)
        {
            status = L"Transition candidate retained locally";
            return true;
        }
        Workflow::TransitionNodeState candidate;
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
        const auto candidateStart = event == WorkflowProjectionPageEvent::RenderPreview
            ? std::chrono::steady_clock::now()
            : std::chrono::steady_clock::time_point{};
#endif
        if (!CaptureTransitionCandidate(values, *transition, candidate, status))
            return false;
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
        if (event == WorkflowProjectionPageEvent::RenderPreview)
            RecordHostedTransitionPreviewPhase(
                HostedTransitionPreviewPhase::CandidateMapping,
                std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() - candidateStart).count());
#endif
        if (event == WorkflowProjectionPageEvent::RenderPreview)
        {
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
            const auto hostedStart = std::chrono::steady_clock::now();
#endif
            const int width = values.previewRect.right - values.previewRect.left;
            const int height = values.previewRect.bottom - values.previewRect.top;
            if (!values.previewHdc || width <= 0 || height <= 0)
                return status = L"Transition preview surface is unavailable", false;
            const auto temporal = Workflow::TemporalEvaluationContext::
                FromPercent(values.transitionProgress);
            if (!temporal)
                return status = L"Transition preview time is invalid", false;
            Standalone::WorkflowTransitionPreviewTiming renderTiming;
            auto frame = Standalone::RenderWorkflowTransitionPreviewFrame(
                g_app.workflow.Model().Runtime(),
                g_app.workflow.Model().InstanceStore(), *context.activeNodeId,
                candidate, *temporal, width, height,
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
                &renderTiming
#else
                nullptr
#endif
                );
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
            RecordHostedTransitionPreviewPhase(
                HostedTransitionPreviewPhase::StoreCopy,
                renderTiming.storeCopyMilliseconds);
            RecordHostedTransitionPreviewPhase(
                HostedTransitionPreviewPhase::InputResolution,
                renderTiming.inputResolutionMilliseconds);
            RecordHostedTransitionPreviewPhase(
                HostedTransitionPreviewPhase::GeometryGeneration,
                renderTiming.geometryGenerationMilliseconds);
            RecordHostedTransitionPreviewPhase(
                HostedTransitionPreviewPhase::TransitionEvaluation,
                renderTiming.transitionEvaluationMilliseconds);
            RecordHostedTransitionPreviewPhase(
                HostedTransitionPreviewPhase::Rasterization,
                renderTiming.rasterizationMilliseconds);
#endif
            if (!frame.IsRendered())
                return status = L"Transition inputs are unavailable or cannot be rendered",
                    false;
            bool hasVisiblePixel = false;
            for (int y = 0; y < height && !hasVisiblePixel; ++y)
                for (int x = 0; x < width; ++x)
                    if (frame.surface.Pixel(x, y).alpha != 0)
                    {
                        hasVisiblePixel = true;
                        break;
                    }
            if (!hasVisiblePixel)
                return status = L"Transition preview produced no visible content",
                    false;
            const std::uint32_t background =
                Workflow::WorkspaceUI::TypedRgbFromColorRef(Background);
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
            const auto flattenStart = std::chrono::steady_clock::now();
#endif
            constexpr std::size_t kMaximumRetainedHostedPreviewPixels =
                4096u * 4096u;
            const auto pixelCount = static_cast<std::size_t>(width) *
                static_cast<std::size_t>(height);
            std::vector<std::uint32_t> temporaryPixels;
            std::vector<std::uint32_t>* pixels =
                values.previewDibPixels &&
                    pixelCount <= kMaximumRetainedHostedPreviewPixels
                ? values.previewDibPixels : &temporaryPixels;
            try
            {
                if (pixels->size() != pixelCount)
                    pixels->resize(pixelCount);
            }
            catch (const std::bad_alloc&)
            {
                return status = L"Transition preview pixel buffer allocation failed",
                    false;
            }
            catch (const std::length_error&)
            {
                return status = L"Transition preview pixel buffer is too large",
                    false;
            }
            if (!frame.surface.FlattenRgbInto({
                static_cast<std::uint8_t>((background >> 16u) & 0xffu),
                static_cast<std::uint8_t>((background >> 8u) & 0xffu),
                static_cast<std::uint8_t>(background & 0xffu), 255}, *pixels))
                return status = L"Transition preview pixel conversion failed", false;
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
            RecordHostedTransitionPreviewPhase(
                HostedTransitionPreviewPhase::RgbaFlatten,
                std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() - flattenStart).count());
#endif
            BITMAPINFO info{};
            info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth = width;
            info.bmiHeader.biHeight = -height;
            info.bmiHeader.biPlanes = 1;
            info.bmiHeader.biBitCount = 32;
            info.bmiHeader.biCompression = BI_RGB;
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
            const auto dibStart = std::chrono::steady_clock::now();
#endif
            const int presented = StretchDIBits(values.previewHdc,
                values.previewRect.left, values.previewRect.top, width, height,
                0, 0, width, height, pixels->data(), &info,
                DIB_RGB_COLORS, SRCCOPY);
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
            RecordHostedTransitionPreviewPhase(
                HostedTransitionPreviewPhase::DibPresentation,
                std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() - dibStart).count());
            RecordHostedTransitionPreviewPhase(
                HostedTransitionPreviewPhase::TotalPresentation,
                std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() - hostedStart).count());
#endif
            if (presented == GDI_ERROR)
                return status = L"Transition preview presentation failed", false;
            status = L"Editor-local Transition Preview";
            return true;
        }
        if (event == WorkflowProjectionPageEvent::Apply)
        {
            if (!g_app.workflow.Model().InstanceStore().SetTransitionState(
                    *context.activeNodeId, std::move(candidate)))
                return status = L"Failed to update Transition state", false;
            (void)g_app.workflow.Model().Runtime().MarkNodeDirty(
                *context.activeNodeId);
            MarkDocumentDirty();
            status = L"Applied to Workflow Draft";
            RequestPreviewPresentation(true);
            return true;
        }
        return false;
    }
    if (event == WorkflowProjectionPageEvent::EditDataOperations)
    {
        if (!context.activeNodeId)
            return status = L"Data operations require an active Data node", false;
        auto& model = g_app.workflow.Model();
        const auto* resource = model.InstanceStore().FindDataForNode(
            *context.activeNodeId);
        const auto* resourceDataset=ResolveWorkflowDataset(resource);
        if (!resourceDataset)
            return status = L"Data operations require a typed Dataset resource", false;
        Application::EditorStateSession::DatasetChartState candidate;
        candidate.dataset = *resourceDataset;
        candidate.filter = resource->filter;
        candidate.grouping = resource->grouping;
        candidate.operations = resource->operations;
        const auto edited = ShowStandaloneDataOperationsDialog(
            g_app.window, candidate);
        if (!edited) return status = L"Data operations cancelled", false;
        if(!RegisterWorkflowDataset(resource->resourceId,edited->dataset,
                L"Workflow Dataset",status))return false;
        if (model.InstanceStore().SetDatasetAnalysis(resource->resourceId,
                edited->dataset, edited->filter, edited->grouping,
                edited->operations) != Workflow::InstanceStateError::None)
            return status = L"Failed to update Dataset operations", false;
        (void)model.Runtime().MarkResourceDirty(resource->resourceId);
        MarkDocumentDirty();
        RequestPreviewPresentation(true);
        status = L"Dataset operations applied";
        return true;
    }
    if (event == WorkflowProjectionPageEvent::ImportData)
    {
        const auto imported = ShowStandaloneImportDialog(g_app.window,
            StandaloneImportMode::WorkflowDataset);
        if (!imported) return status = L"Data Import cancelled", true;
        auto& model = g_app.workflow.Model();
        if (imported->destination == StandaloneImportDestination::
                ReplaceSelectedWorkflowDataNode)
        {
            if (!context.activeNodeId)
                return status = L"Select a Dataset-backed Data node to replace", false;
            auto* resource = model.InstanceStore().FindDataForNode(
                *context.activeNodeId);
            const auto* currentDataset=ResolveWorkflowDataset(resource);
            if (!currentDataset)
                return status = L"The selected node is not a Dataset-backed Data source", false;
            // Column identity is ordinal and file-local today. Preserve graph
            // bindings only when every existing column keeps its stable ID and
            // physical type; otherwise fail without mutating the resource.
            if (DataImport::CheckDatasetReplacementCompatibility(
                    *currentDataset, imported->dataset) !=
                DataImport::DatasetReplacementCompatibility::Compatible)
                return status = L"Replacement rejected: column identities or types are incompatible", false;
            const auto resourceId = resource->resourceId;
            if(!RegisterWorkflowDataset(resourceId,imported->dataset,
                    L"Workflow Dataset",status))return false;
            (void)model.Runtime().MarkResourceDirty(resourceId);
            status = L"Selected Data node Dataset replaced";
        }
        else
        {
            Workflow::WorkflowPoint preferred{40.0, 40.0};
            if (context.activeNodeId)
                if (const auto found = model.Presentations().find(
                        *context.activeNodeId); found != model.Presentations().end())
                    preferred = {found->second.position.x + found->second.width + 24.0,
                        found->second.position.y};
            preferred = model.AvailableInsertionPosition(
                Workflow::WorkflowNodeFactoryKind::Data, preferred);
            const auto created = model.CreateDatasetNode(imported->dataset,
                preferred);
            if (!created)
                return status = L"Failed to create a Dataset-backed Data node", false;
            const auto* createdResource=model.InstanceStore().FindDataForNode(*created);
            if(!createdResource || !RegisterWorkflowDataset(
                    createdResource->resourceId,imported->dataset,
                    imported->suggestedDisplayName,status))
                return false;
            status = L"Dataset imported as a new typed Data node";
        }
        MarkDocumentDirty();
        RequestPreviewPresentation(true);
        return true;
    }
    EditorState state;
    if (!g_app.workflowEditor.Load(state, status)) return false;
    if (event == WorkflowProjectionPageEvent::Load)
    {
        LoadProjectionValues(state, values);
        if (context.editorTarget == Workflow::EditorTarget::Data &&
            context.activeNodeId)
        {
            const auto* resource = g_app.workflow.Model().InstanceStore().
                FindDataForNode(*context.activeNodeId);
            const auto* workflowDataset=ResolveWorkflowDataset(resource);
            if (workflowDataset)
            {
                values.datasetConnected = true;
                values.datasetOperationsAvailable = true;
                values.datasetColumns = workflowDataset->columns;
                values.datasetRowCount = workflowDataset->rows.size();
                values.datasetInspectionText = Utf8AxisLabel(
                    DataModel::FormatDatasetInspection(*workflowDataset));
            }
        }
        if (context.editorTarget == Workflow::EditorTarget::Chart &&
            context.activeNodeId)
        {
            const auto binding = ResolveStandaloneDatasetBinding(context);
            const auto* workflowDataset=ResolveWorkflowDataset(binding.resource);
            if (binding.visual && workflowDataset)
            {
                values.datasetConnected = true;
                values.datasetChartMapping = binding.visual->datasetChartMapping;
                values.datasetPresentationView.mode =
                    values.datasetChartMapping.parallelPresentationMode;
                values.datasetPresentationView.activeSeriesIdentity =
                    values.datasetChartMapping.activeSeriesIdentity;
                const auto analysis = DataModel::ResolveAnalysisData(
                    *workflowDataset, binding.resource->filter,
                    binding.resource->grouping, binding.resource->operations,
                    values.datasetChartMapping.source);
                values.datasetColumns = analysis.IsReady()
                    ? analysis.dataset.columns
                    : workflowDataset->columns;
                values.datasetPresentationViews.clear();
                std::string mappingDiagnostic;
                if (values.datasetChartMapping.tabType ==
                    DataModel::DatasetTabType::DataView)
                {
                    auto partitions = DataModel::ResolveDataViewPartitions(
                        analysis.IsReady() ? analysis.dataset :
                            *workflowDataset,
                        values.datasetChartMapping);
                    if (partitions.status ==
                        DataModel::DataViewResolutionStatus::InvalidSelection)
                    {
                        values.datasetChartMapping.activeDataViewIdentity.clear();
                        partitions = DataModel::ResolveDataViewPartitions(
                            analysis.IsReady() ? analysis.dataset :
                                *workflowDataset,
                            values.datasetChartMapping);
                    }
                    if (partitions.IsReady())
                    {
                        if (values.datasetChartMapping.activeDataViewIdentity.empty())
                            values.datasetChartMapping.activeDataViewIdentity =
                                partitions.selectedPartitionIdentity;
                        for (const auto& partition : partitions.partitions)
                            values.datasetPresentationViews.push_back({
                                partition.stableIdentity,
                                Utf8AxisLabel(partition.displayLabel)});
                    }
                    else mappingDiagnostic = partitions.diagnostic;
                }
                else
                {
                    const auto resolved = DataModel::ResolveDatasetChartView(
                        *workflowDataset, binding.resource->filter,
                        binding.resource->grouping,
                        binding.resource->operations,
                        values.datasetChartMapping,
                        binding.resource->resourceId.Value());
                    if (resolved.IsReady())
                        for (const auto& series : resolved.series)
                            values.datasetPresentationViews.push_back({
                                series.stableSeriesIdentity,
                                Utf8AxisLabel(series.displayName)});
                    else mappingDiagnostic = resolved.diagnostic;
                }
                values.datasetMappingStatus = mappingDiagnostic.empty()
                    ? L"Dataset mapping ready" : Utf8AxisLabel(mappingDiagnostic);
                values.datasetPipelineStatus = WorkflowPipelineStatus(
                    DataModel::InspectDatasetPipeline(
                        *workflowDataset, binding.resource->filter,
                        binding.resource->grouping,
                        binding.resource->operations,
                        values.datasetChartMapping));
            }
        }
        status = L"Ready";
        return true;
    }
    if (event == WorkflowProjectionPageEvent::RenderPreview)
    {
        (void)CaptureProjectionValues(values, state, status);
        // The page's clock is an isolated editor-preview context.  Project it
        // into a frame copy only; Apply continues to commit the semantic
        // animation configuration without authoring playback position.
        if (!Application::ApplyWorkflowPreviewTime(state,
                values.previewTemporalContext))
            return false;
        std::optional<DataModel::ResolvedChartPresentation> presentation;
        if (values.datasetConnected && context.activeNodeId)
        {
            const auto binding = ResolveStandaloneDatasetBinding(context);
            const auto* workflowDataset=ResolveWorkflowDataset(binding.resource);
            if (!workflowDataset)
                return status = L"Dataset resource is unavailable", false;
            presentation = DataModel::ResolveDatasetChartView(
                *workflowDataset, binding.resource->filter,
                binding.resource->grouping, binding.resource->operations,
                values.datasetChartMapping,
                binding.resource->resourceId.Value());
            if (!presentation->IsReady())
                return status = Utf8AxisLabel(presentation->diagnostic), false;
            if (values.datasetViewTransitionActive)
            {
                const auto source = DataModel::ResolveDatasetChartView(
                    *workflowDataset, binding.resource->filter,
                    binding.resource->grouping, binding.resource->operations,
                    values.datasetViewTransitionSourceMapping,
                    binding.resource->resourceId.Value());
                if (!source.IsReady())
                    return status = Utf8AxisLabel(source.diagnostic), false;
                const int width = values.previewRect.right -
                    values.previewRect.left;
                const int height = values.previewRect.bottom -
                    values.previewRect.top;
                Rendering::RgbaSurface sourceSurface, destinationSurface, frame;
                if (!BuildWorkflowEditorSurface(width, height, state, &source,
                        sourceSurface) ||
                    !BuildWorkflowEditorSurface(width, height, state,
                        &*presentation, destinationSurface))
                    return status = L"Data View transition endpoint failed to render",
                        false;
                const DataModel::DataViewTransitionSpecification specification{
                    values.datasetChartMapping.dataViewTransitionEffect,
                    values.datasetChartMapping.
                        dataViewTransitionDurationMilliseconds,
                    values.datasetChartMapping.dataViewTransitionEasing};
                if (!DataModel::EvaluateDataViewTransition(sourceSurface,
                        destinationSurface, specification,
                        values.datasetViewTransitionElapsedMilliseconds, frame) ||
                    !PresentWorkflowEditorSurface(values.previewHdc,
                        values.previewRect, frame))
                    return status = L"Data View transition frame failed to render",
                        false;
                return true;
            }
        }
        return RenderWorkflowEditorState(values.previewHdc, values.previewRect,
            state, presentation ? &*presentation : nullptr);
    }
    if (event == WorkflowProjectionPageEvent::PreviewStateChanged ||
        event == WorkflowProjectionPageEvent::Apply)
    {
        if (!CaptureProjectionValues(values, state, status)) return false;
        if (values.datasetConnected && context.activeNodeId)
        {
            const auto binding = ResolveStandaloneDatasetBinding(context);
            const auto* workflowDataset=ResolveWorkflowDataset(binding.resource);
            if (!workflowDataset)
                return status = L"Dataset resource is unavailable", false;
            values.datasetPresentationViews.clear();
            const auto analysis = DataModel::ResolveAnalysisData(
                *workflowDataset, binding.resource->filter,
                binding.resource->grouping, binding.resource->operations,
                values.datasetChartMapping.source);
            if (!analysis.IsReady())
                return status = Utf8AxisLabel(analysis.diagnostic), false;
            values.datasetColumns = analysis.dataset.columns;
            if (values.datasetChartMapping.tabType ==
                DataModel::DatasetTabType::DataView)
            {
                auto partitions = DataModel::ResolveDataViewPartitions(
                    analysis.dataset, values.datasetChartMapping);
                if (partitions.status ==
                    DataModel::DataViewResolutionStatus::InvalidSelection)
                {
                    values.datasetChartMapping.activeDataViewIdentity.clear();
                    partitions = DataModel::ResolveDataViewPartitions(
                        analysis.dataset,
                        values.datasetChartMapping);
                }
                if (!partitions.IsReady())
                    return status = Utf8AxisLabel(partitions.diagnostic), false;
                if (values.datasetChartMapping.activeDataViewIdentity.empty())
                    values.datasetChartMapping.activeDataViewIdentity =
                        partitions.selectedPartitionIdentity;
                for (const auto& partition : partitions.partitions)
                    values.datasetPresentationViews.push_back({
                        partition.stableIdentity,
                        Utf8AxisLabel(partition.displayLabel)});
            }
            else
            {
                const auto allSeries = DataModel::ResolveDatasetChartView(
                    *workflowDataset, binding.resource->filter,
                    binding.resource->grouping,
                    binding.resource->operations,
                    values.datasetChartMapping,
                    binding.resource->resourceId.Value());
                if (!allSeries.IsReady())
                    return status = Utf8AxisLabel(allSeries.diagnostic), false;
                for (const auto& series : allSeries.series)
                    values.datasetPresentationViews.push_back({
                        series.stableSeriesIdentity,
                        Utf8AxisLabel(series.displayName)});
            }
            const auto candidate = DataModel::ResolveDatasetChartView(
                *workflowDataset, binding.resource->filter,
                binding.resource->grouping, binding.resource->operations,
                values.datasetChartMapping,
                binding.resource->resourceId.Value());
            if (!candidate.IsReady())
                return status = Utf8AxisLabel(candidate.diagnostic), false;
        }
        const bool ok = event == WorkflowProjectionPageEvent::Apply
            ? g_app.workflowEditor.Apply(state, status)
            : g_app.workflowEditor.Preview(state, status);
        if (!ok) return false;
        if (event == WorkflowProjectionPageEvent::Apply)
        {
            values.datasetChartMapping.parallelPresentationMode =
                values.datasetPresentationView.mode;
            if (values.datasetChartMapping.tabType ==
                DataModel::DatasetTabType::Series)
                values.datasetChartMapping.activeSeriesIdentity =
                    values.datasetPresentationView.activeSeriesIdentity;
            if (values.datasetConnected && context.activeNodeId &&
                g_app.workflow.Model().InstanceStore().SetDatasetChartMapping(
                    *context.activeNodeId, values.datasetChartMapping) !=
                        Workflow::InstanceStateError::None)
                return status = L"Failed to update Dataset mapping", false;
            MarkDocumentDirty();
        }
        EditorState previewState = state;
        if (!Application::ApplyWorkflowPreviewTime(previewState,
                values.previewTemporalContext))
            return false;
        (void)g_app.outputSink.Present(previewState);
        RequestPreviewPresentation(true);
        status = event == WorkflowProjectionPageEvent::Apply
            ? L"Applied to Workflow Draft" : L"Workflow candidate Preview";
        return true;
    }
    status = L"This Workflow projection event is not available in Standalone";
    return false;
}

bool StandaloneCompositePreview(HDC dc, const RECT& bounds,
    const Workflow::NodeId& nodeId, Workflow::WorkflowInstanceStore& store,
    Workflow::WorkflowRuntime& runtime, int, int, double, void*)
{
    Workflow::WorkflowEditorContext context;
    context.workflowId = Workflow::WorkflowId{"standalone.workflow"};
    context.activeNodeId = nodeId;
    context.activeNodeKind = Workflow::NodeKind::Chart;
    context.editorTarget = Workflow::EditorTarget::Chart;
    context.status = Workflow::EditorContextStatus::Active;
    g_app.workflowEditor.Activate(context, store, runtime);
    EditorState state;
    std::wstring error;
    return g_app.workflowEditor.Load(state, error) &&
        RenderWorkflowEditorState(dc, bounds, state);
}

void StandaloneCompositeEvent(CompositeEditorEvent event,
    const Workflow::NodeId& nodeId, void*)
{
    if (event == CompositeEditorEvent::Changed)
    {
        (void)RecordWorkflowHostedMutation("Composite edit");
        (void)g_app.workflow.Model().Runtime().MarkNodeDirty(nodeId);
        MarkDocumentDirty();
        RequestPreviewPresentation(true);
    }
}

void StandaloneMatrixCommitted(const Workflow::NodeId& nodeId, void*)
{
    (void)RecordWorkflowHostedMutation("Matrix edit");
    (void)g_app.workflow.Model().Runtime().MarkNodeDirty(nodeId);
    MarkDocumentDirty();
    RequestPreviewPresentation(true);
}

void StandaloneWorkflowNavigate(WorkflowWindowEvent event,
    const Workflow::WorkflowEditorContext& context,
    Workflow::WorkflowInstanceStore& store, Workflow::WorkflowRuntime& runtime,
    const Workflow::NodeId* affectedNode, const char* nodeName, void*)
{
    if (event == WorkflowWindowEvent::HistoryRestored)
    {
        RequestPreviewPresentation(true);
        SynchronizeMatrixEditor();
        SynchronizeCompositeEditor();
        SynchronizeWorkflowProjectionPage();
        UpdateDocumentTitle();
        return;
    }
    if (event == WorkflowWindowEvent::GraphBindingChanged ||
        event == WorkflowWindowEvent::NodeDeleted ||
        event == WorkflowWindowEvent::OutputDeleted ||
        event == WorkflowWindowEvent::NodeRenamed ||
        event == WorkflowWindowEvent::PersistentPresentationChanged)
    {
        MarkDocumentDirty();
        RequestPreviewPresentation(true);
        SynchronizeMatrixEditor();
        SynchronizeCompositeEditor();
        SynchronizeWorkflowProjectionPage();
        return;
    }
    if (event == WorkflowWindowEvent::ClearFormalOutput)
    {
        (void)g_app.outputSink.Present(CurrentState());
        RequestPreviewPresentation(true);
        return;
    }
    if (event == WorkflowWindowEvent::ApplyFormalOutput)
    {
        (void)g_app.workflow.Evaluate();
        const auto output = Workflow::ResolveFormalOutput(runtime.Graph());
        if (!output.IsResolved()) { SetStatus(L"Workflow Output is unresolved", true); return; }
        const auto resolved = g_app.workflowProjection.Resolve(runtime, store,
            *output.producerNodeId, g_app.playback.Context());
        const auto* chart = std::get_if<Application::ResolvedChartOutput>(
            &resolved.payload);
        if (!resolved.IsResolved() || !chart)
        {
            SetStatus((std::holds_alternative<Application::ResolvedGeneratedOutput>(
                    resolved.payload) ||
                    std::holds_alternative<Application::ResolvedPresentationOutput>(
                        resolved.payload))
                ? L"Generated Workflow Output is resolved; presentation adapter is unavailable"
                : std::holds_alternative<Application::ResolvedCompositeOutput>(
                    resolved.payload)
                ? L"Composite Workflow Output is resolved; presentation adapter is unavailable"
                : L"Workflow Output is not a resolved visual", true);
            return;
        }
        if (!g_app.outputSink.Present(chart->state))
        { SetStatus(L"Workflow Output failed", true); return; }
        RequestPreviewPresentation(true);
        SetStatus(L"Workflow Output applied");
        return;
    }
    if (event != WorkflowWindowEvent::Navigate || !context.IsActive()) return;
    g_app.workflowEditor.Activate(context, store, runtime);
    std::wstring title;
    if (nodeName)
        while (*nodeName) title.push_back(static_cast<unsigned char>(*nodeName++));
    HWND host = nullptr;
    RECT bounds{};
    if (!affectedNode || !TryGetWorkflowHostedEditorBounds(*affectedNode,
        context.editorTarget, host, bounds)) return;
    if (context.editorTarget == Workflow::EditorTarget::Matrix)
        ShowMatrixEditorHosted(host, bounds, context, store, runtime, title,
            StandaloneMatrixCommitted, nullptr);
    else if (context.editorTarget == Workflow::EditorTarget::Composite)
        ShowCompositeEditorHosted(host, bounds, context, store, runtime,
            StandaloneCompositeEvent, StandaloneCompositePreview, nullptr);
    else if (Workflow::IsWorkflowProjectionEditorTarget(context.editorTarget))
        ShowWorkflowProjectionPageHosted(host, bounds, context, store, runtime,
            title, StandaloneWorkflowProjection, nullptr);
}

void DrawStandaloneDatasetTabs(HDC dc)
{
    if (g_app.datasetTabStrip.right <= g_app.datasetTabStrip.left ||
        !BuildStandaloneDatasetTabs()) return;
    const int arrow = Scale(26), gap = Scale(4), height = Scale(28);
    const int top = g_app.datasetTabStrip.top;
    const int availableRight = g_app.datasetTabStrip.right - arrow;
    RECT leftArrow{g_app.datasetTabStrip.left, top,
        g_app.datasetTabStrip.left + arrow, top + height};
    RECT rightArrow{g_app.datasetTabStrip.right - arrow, top,
        g_app.datasetTabStrip.right, top + height};
    DrawTextLine(dc, L"\u2039", leftArrow,
        g_app.datasetTabScroll > 0 ? Text : DisabledText,
        DT_CENTER | DT_SINGLELINE | DT_VCENTER);
    int x = leftArrow.right + gap;
    const auto active = ActiveStandaloneDatasetTabIdentity();
    for (auto& tab : g_app.datasetTabs) tab.bounds = {};
    for (std::size_t index = static_cast<std::size_t>(g_app.datasetTabScroll);
        index < g_app.datasetTabs.size(); ++index)
    {
        SIZE measured{};
        GetTextExtentPoint32W(dc, g_app.datasetTabs[index].label.c_str(),
            static_cast<int>(g_app.datasetTabs[index].label.size()), &measured);
        const int width = (std::clamp)(static_cast<int>(measured.cx) + Scale(24),
            Scale(70), Scale(180));
        if (x + width > availableRight) break;
        auto& bounds = g_app.datasetTabs[index].bounds;
        bounds = {x, top, x + width, top + height};
        const bool selected = g_app.datasetTabs[index].identity == active;
        HBRUSH fill = CreateSolidBrush(selected ? Selected : ControlBackground);
        FillRect(dc, &bounds, fill); DeleteObject(fill);
        FrameRect(dc, &bounds, reinterpret_cast<HBRUSH>(
            GetStockObject(selected ? WHITE_BRUSH : GRAY_BRUSH)));
        RECT text = bounds; text.left += Scale(7); text.right -= Scale(7);
        DrawTextLine(dc, g_app.datasetTabs[index].label.c_str(), text, Text,
            DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
        x = bounds.right + gap;
    }
    const bool more = !g_app.datasetTabs.empty() &&
        g_app.datasetTabs.back().bounds.right == 0;
    DrawTextLine(dc, L"\u203a", rightArrow, more ? Text : DisabledText,
        DT_CENTER | DT_SINGLELINE | DT_VCENTER);
}

bool HandleStandaloneDatasetTabClick(POINT point)
{
    if (!PtInRect(&g_app.datasetTabStrip, point) ||
        g_app.datasetTabs.empty()) return false;
    const int arrow = Scale(26);
    if (point.x < g_app.datasetTabStrip.left + arrow)
    {
        if (g_app.datasetTabScroll > 0) --g_app.datasetTabScroll;
        InvalidateRect(g_app.window, &g_app.datasetTabStrip, FALSE);
        return true;
    }
    if (point.x >= g_app.datasetTabStrip.right - arrow)
    {
        if (g_app.datasetTabScroll + 1 <
            static_cast<int>(g_app.datasetTabs.size())) ++g_app.datasetTabScroll;
        InvalidateRect(g_app.window, &g_app.datasetTabStrip, FALSE);
        return true;
    }
    for (const auto& tab : g_app.datasetTabs)
        if (PtInRect(&tab.bounds, point))
            return SelectStandaloneDatasetTab(tab.identity);
    return true;
}

bool NavigateStandaloneDatasetTab(int delta)
{
    if (!BuildStandaloneDatasetTabs() || g_app.datasetTabs.empty()) return false;
    const auto active = ActiveStandaloneDatasetTabIdentity();
    auto found = std::find_if(g_app.datasetTabs.begin(), g_app.datasetTabs.end(),
        [&](const auto& tab) { return tab.identity == active; });
    int index = found == g_app.datasetTabs.end() ? 0 :
        static_cast<int>(std::distance(g_app.datasetTabs.begin(), found));
    index = (std::clamp)(index + delta, 0,
        static_cast<int>(g_app.datasetTabs.size()) - 1);
    if (index < g_app.datasetTabScroll ||
        g_app.datasetTabs[static_cast<std::size_t>(index)].bounds.right == 0)
        g_app.datasetTabScroll = index;
    return SelectStandaloneDatasetTab(g_app.datasetTabs[
        static_cast<std::size_t>(index)].identity);
}

double TimelinePixelsPerSecond() noexcept
{
    const auto* dashboard=PreviewDashboard();
    const int width=g_app.timelineRowsRect.right-g_app.timelineRowsRect.left-Scale(118);
    if(!dashboard||width<=0)return 1.0;
    return (std::max)(static_cast<double>(Scale(54)),
        width/dashboard->timelineDurationSeconds);
}

int TimelineTimeX(double seconds) noexcept
{
    return g_app.timelineRowsRect.left+Scale(112)+
        static_cast<int>(std::lround(seconds*TimelinePixelsPerSecond()))-
        g_app.timelineScrollPixels;
}

double TimelineXTime(int x) noexcept
{
    const auto* dashboard=PreviewDashboard();if(!dashboard)return 0.0;
    return (std::clamp)((x-(g_app.timelineRowsRect.left+Scale(112))+
        g_app.timelineScrollPixels)/TimelinePixelsPerSecond(),0.0,
        dashboard->timelineDurationSeconds);
}

void DrawDashboardTimeline(HDC dc)
{
    if(!g_app.timelineExpanded||!PreviewDashboard()||
        IsRectEmpty(&g_app.timelineRect))return;
    const auto& dashboard=*PreviewDashboard();
    HBRUSH panel=CreateSolidBrush(Panel);FillRect(dc,&g_app.timelineRect,panel);
    DeleteObject(panel);FrameRect(dc,&g_app.timelineRect,
        reinterpret_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));
    const int rulerTop=g_app.timelineRowsRect.top;
    const int rowHeight=Scale(27);
    const double pixels=TimelinePixelsPerSecond();
    const int firstSecond=(std::max)(0,static_cast<int>(std::floor(
        g_app.timelineScrollPixels/pixels)));
    const int lastSecond=static_cast<int>(std::ceil(dashboard.timelineDurationSeconds));
    for(int second=firstSecond;second<=lastSecond;++second)
    {
        const int x=TimelineTimeX(second);
        if(x<g_app.timelineRowsRect.left+Scale(112)||x>g_app.timelineRowsRect.right)continue;
        MoveToEx(dc,x,rulerTop,nullptr);LineTo(dc,x,g_app.timelineRowsRect.bottom);
        RECT label{x+Scale(2),rulerTop,x+Scale(48),rulerTop+Scale(18)};
        const auto value=std::to_wstring(second)+L"s";
        DrawTextLine(dc,value.c_str(),label,SecondaryText,
            DT_LEFT|DT_SINGLELINE|DT_VCENTER);
    }
    int rowTop=rulerTop+Scale(20);
    for(const auto& card:dashboard.cards)
    {
        if(rowTop+rowHeight>g_app.timelineRowsRect.bottom)break;
        RECT row{g_app.timelineRowsRect.left,rowTop,g_app.timelineRowsRect.right,
            rowTop+rowHeight};
        if(card.stableId==g_app.selectedDashboardCard)
        {HBRUSH selected=CreateSolidBrush(Selected);FillRect(dc,&row,selected);
         DeleteObject(selected);}
        RECT title=row;title.left+=Scale(6);title.right=title.left+Scale(102);
        const std::wstring titleText=card.title.empty()
            ?std::wstring(card.stableId.begin(),card.stableId.end()):card.title;
        DrawTextLine(dc,titleText.c_str(),title,Text,
            DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
        const auto track=std::find_if(dashboard.animationTracks.begin(),
            dashboard.animationTracks.end(),[&](const auto& value)
            {return value.cardId==card.stableId;});
        if(track!=dashboard.animationTracks.end()&&!track->clips.empty())
        {
            const auto& clip=track->clips.front();
            RECT bar{TimelineTimeX(clip.startSeconds),rowTop+Scale(4),
                TimelineTimeX(clip.startSeconds+clip.durationSeconds),
                rowTop+rowHeight-Scale(4)};
            RECT clipped=bar;IntersectRect(&clipped,&bar,&row);
            HBRUSH fill=CreateSolidBrush(clip.enabled?Accent:DisabledText);
            FillRect(dc,&clipped,fill);DeleteObject(fill);
            FrameRect(dc,&clipped,reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
        }
        rowTop+=rowHeight;
    }
    const int playhead=TimelineTimeX(g_app.playback.Progress()*
        dashboard.timelineDurationSeconds);
    if(playhead>=g_app.timelineRowsRect.left+Scale(112)&&
        playhead<=g_app.timelineRowsRect.right)
    {HPEN pen=CreatePen(PS_SOLID,Scale(2),RGB(255,92,92));
     const auto old=SelectObject(dc,pen);MoveToEx(dc,playhead,rulerTop,nullptr);
     LineTo(dc,playhead,g_app.timelineRowsRect.bottom);SelectObject(dc,old);DeleteObject(pen);}
}

bool BeginTimelineInteraction(POINT point)
{
    if(!g_app.timelineExpanded||!PreviewDashboard()||
        !PtInRect(&g_app.timelineRowsRect,point))return false;
    const auto& dashboard=*PreviewDashboard();
    const int rowHeight=Scale(27);
    const int rowIndex=(point.y-(g_app.timelineRowsRect.top+Scale(20)))/rowHeight;
    if(rowIndex>=0&&rowIndex<static_cast<int>(dashboard.cards.size()))
    {
        const auto& card=dashboard.cards[static_cast<std::size_t>(rowIndex)];
        SelectDashboardCard(card.stableId,false);
        auto* track=SelectedTimelineTrack(false);
        if(track&&!track->clips.empty())
        {
            const auto& clip=track->clips.front();
            const int left=TimelineTimeX(clip.startSeconds);
            const int right=TimelineTimeX(clip.startSeconds+clip.durationSeconds);
            if(point.x>=left-Scale(5)&&point.x<=right+Scale(5))
            {
                g_app.timelineDrag=std::abs(point.x-left)<=Scale(6)
                    ?StandaloneApplication::TimelineDragKind::ResizeStart:
                    std::abs(point.x-right)<=Scale(6)
                    ?StandaloneApplication::TimelineDragKind::ResizeEnd:
                     StandaloneApplication::TimelineDragKind::Move;
                g_app.timelineDragOrigin=point;
                g_app.timelineDragStart=g_app.dashboardCandidate;
                g_app.timelineDragClipStart=clip.startSeconds;
                g_app.timelineDragClipDuration=clip.durationSeconds;
                SetCapture(g_app.window);SetFocus(g_app.window);return true;
            }
        }
    }
    g_app.timelineDrag=StandaloneApplication::TimelineDragKind::Seek;
    g_app.playback.SetProgress(TimelineXTime(point.x)/dashboard.timelineDurationSeconds);
    PresentPlaybackProgress();SetCapture(g_app.window);SetFocus(g_app.window);return true;
}

bool UpdateTimelineInteraction(POINT point)
{
    if(g_app.timelineDrag==StandaloneApplication::TimelineDragKind::None||
        !PreviewDashboard())return false;
    if(g_app.timelineDrag==StandaloneApplication::TimelineDragKind::Seek)
    {
        g_app.playback.SetProgress(TimelineXTime(point.x)/
            PreviewDashboard()->timelineDurationSeconds);
        PresentPlaybackProgress();return true;
    }
    if(!g_app.timelineDragStart)return false;
    g_app.dashboardSourceRevision.reset();
    g_app.dashboardCandidate=*g_app.timelineDragStart;
    auto* track=SelectedTimelineTrack(false);
    if(!track||track->clips.empty())return false;
    auto& clip=track->clips.front();
    const double delta=(point.x-g_app.timelineDragOrigin.x)/TimelinePixelsPerSecond();
    const double maximum=g_app.dashboardCandidate->timelineDurationSeconds;
    constexpr double minimum=.05;
    if(g_app.timelineDrag==StandaloneApplication::TimelineDragKind::Move)
        clip.startSeconds=(std::clamp)(g_app.timelineDragClipStart+delta,0.0,
            maximum-g_app.timelineDragClipDuration);
    else if(g_app.timelineDrag==StandaloneApplication::TimelineDragKind::ResizeStart)
    {
        const double end=g_app.timelineDragClipStart+g_app.timelineDragClipDuration;
        clip.startSeconds=(std::clamp)(g_app.timelineDragClipStart+delta,0.0,
            end-minimum);clip.durationSeconds=end-clip.startSeconds;
    }
    else
        clip.durationSeconds=(std::clamp)(g_app.timelineDragClipDuration+delta,
            minimum,maximum-g_app.timelineDragClipStart);
    PopulateTimelineControls();RequestPreviewPresentation(false);
    InvalidateRect(g_app.window,&g_app.timelineRect,FALSE);return true;
}

void CancelTimelineInteraction()
{
    if(g_app.timelineDragStart)g_app.dashboardCandidate=g_app.timelineDragStart;
    g_app.timelineDragStart.reset();
    g_app.timelineDrag=StandaloneApplication::TimelineDragKind::None;
    PopulateTimelineControls();RequestPreviewPresentation(false);
    InvalidateRect(g_app.window,&g_app.timelineRect,FALSE);
}

void FinishTimelineInteraction(POINT point)
{
    const auto kind=g_app.timelineDrag;(void)UpdateTimelineInteraction(point);
    g_app.timelineDrag=StandaloneApplication::TimelineDragKind::None;
    g_app.timelineDragStart.reset();if(GetCapture()==g_app.window)ReleaseCapture();
    if(kind!=StandaloneApplication::TimelineDragKind::Seek&&
        kind!=StandaloneApplication::TimelineDragKind::None)
    {
        std::wstring error;
        if(!CommitCandidate(CurrentState(),&error))SetStatus(error,true);
        else SetStatus(L"Timeline clip edit committed.");
    }
}

Workflow::WorkspaceUI::Native::PaintBuffer mainPaintBuffer;
Application::FramePerformanceProfiler chromeMotionProfile;
std::chrono::steady_clock::time_point lastChromeUpdate{};

// Use the existing top margin only. No bitmap allocation or animation timer.
void PaintMenuTransition(HDC dc,const RECT& dirty){
    const auto height=Scale(12);
    if(dirty.top>=height||dirty.bottom<=0||!GetMenu(g_app.window))return;
    using namespace Workflow::WorkspaceUI::Current;
    const auto old=GetDCBrushColor(dc);
    for(int y=0;y<height;++y){
        RECT band{dirty.left,y,dirty.right,y+1};
        const double t=double(y+1)/height;
        SetDCBrushColor(dc,ShellSurfaces::mix(Header,Background,int(100*t*t*(3-2*t)+.5)));
        FillRect(dc,&band,HBRUSH(GetStockObject(DC_BRUSH)));
    }
    SetDCBrushColor(dc,old);
}

void Paint(HWND window)
{
    Board::Trace paintTrace("paint");
    UI_SAMPLE(paint);
    if(flowPage||g_dataMode||Scientific3D::ModelPage())
    {
        PAINTSTRUCT paint{};const auto dc=BeginPaint(window,&paint);
        SetDCBrushColor(dc,Workflow::WorkspaceUI::Current::Background);
        FillRect(dc,&paint.rcPaint,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        PaintMenuTransition(dc,paint.rcPaint);
        EndPaint(window,&paint);return;
    }
    const auto presentationStart = std::chrono::steady_clock::now();
    const bool activePlayback = g_app.playback.NeedsPresentationWakeups();
    if (g_app.lastPaintTick.time_since_epoch().count() != 0)
        g_app.performance.Record(activePlayback &&
            g_app.lastPaintWasActivePlayback
                ? Application::FramePhase::ActiveFrameInterval
                : Application::FramePhase::InactiveFrameInterval,
            presentationStart - g_app.lastPaintTick);
    g_app.lastPaintTick = presentationStart;
    g_app.lastPaintWasActivePlayback = activePlayback;
    g_app.performance.RecordPaint();
    PAINTSTRUCT paint{};const HDC target=BeginPaint(window,&paint);
    RECT client{};GetClientRect(window,&client);
    const auto bufferStart = std::chrono::steady_clock::now();
    const HDC buffered=mainPaintBuffer.Ensure(target,client.right,client.bottom);
    const HDC dc=buffered?buffered:target;
    g_app.performance.Record(Application::FramePhase::ChromeBufferCreation,
        std::chrono::steady_clock::now() - bufferStart);
    HBRUSH brush=CreateSolidBrush(Background);FillRect(dc,&client,brush);DeleteObject(brush);
    brush=CreateSolidBrush(Panel);FillRect(dc,&g_app.left,brush);FillRect(dc,&g_app.inspector,brush);DeleteObject(brush);
    RECT navigationTitle{g_app.left.left+Scale(12),g_app.left.top+Scale(15),g_app.left.right-Scale(8),g_app.left.top+Scale(39)};
    DrawTextLine(dc,g_boardMode?GetString(UIStringKey::Navigation).data():
        GetUILanguage()==UILanguage::TraditionalChinese?L"圖表編輯":L"Chart editor",navigationTitle,Text,DT_LEFT|DT_SINGLELINE|DT_VCENTER);
    if(!g_boardMode){
        const int divider=g_app.left.top+Scale(52)+5*Scale(Workflow::WorkspaceUI::Current::metrics.navigationHeight+8)+Scale(2);
        RECT separator{g_app.left.left+Scale(16),divider,g_app.left.right-Scale(16),divider+1};
        SetDCBrushColor(dc,Workflow::WorkspaceUI::Current::ControlBorder);
        FillRect(dc,&separator,HBRUSH(GetStockObject(DC_BRUSH)));
    }
    RECT previewTitle{g_app.preview.left,g_app.preview.top-Scale(34),g_app.preview.right,g_app.preview.top-Scale(8)};
    DrawTextLine(dc,GetString(UIStringKey::Preview).data(),previewTitle,Text,DT_LEFT|DT_SINGLELINE|DT_VCENTER);
    RECT inspectorTitle{g_app.inspector.left+Scale(14),g_app.inspector.top+Scale(15),g_app.inspector.right-Scale(12),g_app.inspector.top+Scale(39)};
    if(g_app.inspectorExpanded&&!g_boardMode)DrawTextLine(dc,GetString(UIStringKey::Inspector).data(),inspectorTitle,Text,DT_LEFT|DT_SINGLELINE|DT_VCENTER);
    if(g_boardMode && (!PreviewDashboard() || PreviewDashboard()->cards.empty())){
        DrawTextLine(dc,GetUILanguage()==UILanguage::TraditionalChinese?L"\u9078\u64c7\u8cc7\u6599\u8207\u6b04\u4f4d\u914d\u5c0d":L"Select a dataset and quantitative pairs",g_app.preview,Text,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }else{
        RECT invalidPreview{};
        if(!g_boardMode || IntersectRect(&invalidPreview,&paint.rcPaint,&g_app.preview))
            RenderPreview(dc);
    }
    DrawStandaloneDatasetTabs(dc);
    DrawDashboardTimeline(dc);
    const auto bitBltStart = std::chrono::steady_clock::now();
    PaintMenuTransition(dc,paint.rcPaint);
    if(buffered)BitBlt(target,paint.rcPaint.left,paint.rcPaint.top,
        paint.rcPaint.right-paint.rcPaint.left,paint.rcPaint.bottom-paint.rcPaint.top,
        dc,paint.rcPaint.left,paint.rcPaint.top,SRCCOPY);
    g_app.performance.Record(Application::FramePhase::ChromeBitBlt,
        std::chrono::steady_clock::now() - bitBltStart);
    EndPaint(window,&paint);
    g_app.performance.Record(Application::FramePhase::Presentation,
        std::chrono::steady_clock::now() - presentationStart);
}

#if defined(_DEBUG) || defined(BASIC_S_PR98_T2_DIAGNOSTICS)
std::filesystem::path PerformanceLogPath()
{
    wchar_t directory[MAX_PATH]{};
    const DWORD length = GetTempPathW(MAX_PATH, directory);
    if (length == 0 || length >= MAX_PATH) return {};
    return std::filesystem::path(directory) / L"BasicS_Performance.log";
}

void BeginPerformanceProfileSession()
{
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
    ResetHostedTransitionPreviewDiagnostics();
#endif
    const std::filesystem::path logPath = PerformanceLogPath();
    if (logPath.empty()) return;
    std::ofstream output(logPath, std::ios::out | std::ios::trunc);
    if (!output) return;
    output << "[BASICS_PERF_SESSION]\n"
        << "pid=" << GetCurrentProcessId() << "\n"
        << "status=active\n";
    output.flush();
}

void ReportPerformanceProfile()
{
    const std::filesystem::path logPath = PerformanceLogPath();
    if (logPath.empty()) return;
    std::ofstream output(logPath, std::ios::out | std::ios::trunc);
    if (!output) return;
    output << "[BASICS_PERF]\n"
        << "pid=" << GetCurrentProcessId() << "\n"
        << "status=shutdown_summary\n"
        << "samples_capacity=" << Application::FramePerformanceProfiler::kSampleCapacity
        << "\n" << std::fixed << std::setprecision(3);
    const auto emit = [&output](const char* name,
        Application::FramePhaseStatistics value)
    {
        if (value.sampleCount == 0) return;
        output << name << ": samples=" << value.sampleCount
            << " avg_ms=" << value.averageMilliseconds
            << " p95_ms=" << value.p95Milliseconds
            << " worst_ms=" << value.worstMilliseconds << "\n";
    };
    output << "presentation_interval=unavailable (BitBlt is submission, not display presentation)\n";
    emit("chrome_animation_update_interval",chromeMotionProfile.Statistics(Application::FramePhase::ActiveFrameInterval));
    emit("candidate", g_app.performance.Statistics(
        Application::FramePhase::Candidate));
    emit("chart_assembly", g_app.performance.Statistics(
        Application::FramePhase::ChartAssembly));
    emit("animation_state", g_app.performance.Statistics(
        Application::FramePhase::AnimationState));
    emit("rasterization", g_app.performance.Statistics(
        Application::FramePhase::Rasterization));
    emit("framebuffer_resize", g_app.performance.Statistics(
        Application::FramePhase::FramebufferResize));
    emit("framebuffer_clear", g_app.performance.Statistics(
        Application::FramePhase::FramebufferClear));
    emit("primitive_rasterization", g_app.performance.Statistics(
        Application::FramePhase::PrimitiveRasterization));
    emit("text_rendering", g_app.performance.Statistics(
        Application::FramePhase::TextRendering));
    emit("text_framebuffer_copy", g_app.performance.Statistics(
        Application::FramePhase::TextFramebufferCopy));
    emit("text_gdi", g_app.performance.Statistics(
        Application::FramePhase::TextGdi));
    emit("text_composite", g_app.performance.Statistics(
        Application::FramePhase::TextComposite));
    emit("image_rendering", g_app.performance.Statistics(
        Application::FramePhase::ImageRendering));
    emit("dib_presentation", g_app.performance.Statistics(
        Application::FramePhase::DibPresentation));
    emit("chrome_buffer_creation", g_app.performance.Statistics(
        Application::FramePhase::ChromeBufferCreation));
    emit("chrome_bitblt", g_app.performance.Statistics(
        Application::FramePhase::ChromeBitBlt));
    emit("presentation", g_app.performance.Statistics(
        Application::FramePhase::Presentation));
    emit("active_playback_frame_interval", g_app.performance.Statistics(
        Application::FramePhase::ActiveFrameInterval));
    emit("inactive_frame_interval", g_app.performance.Statistics(
        Application::FramePhase::InactiveFrameInterval));
    output << "requests=" << g_app.performance.PresentationRequests() << "\n"
        << "paints=" << g_app.performance.Paints() << "\n"
        << "coalesced=" << g_app.performance.CoalescedRequests() << "\n"
        << "raster_profile_frames=" << g_app.rasterProfileFrames << "\n"
        << "framebuffer=" << g_app.backend.Width() << 'x'
        << g_app.backend.Height() << "\n"
        << "draw_calls=" << g_app.rasterDrawCalls << "\n"
        << "triangles=" << g_app.rasterTriangles << "\n"
        << "quads=" << g_app.rasterQuads << "\n"
        << "axis_aligned_opaque_quads=" <<
            g_app.rasterAxisAlignedOpaqueQuads << "\n"
        << "rejected_triangles=" << g_app.rasterRejectedTriangles << "\n"
        << "tested_pixels=" << g_app.rasterTestedPixels << "\n"
        << "covered_pixels=" << g_app.rasterCoveredPixels << "\n"
        << "blended_pixels=" << g_app.rasterBlendedPixels << "\n"
        << "opaque_pixels=" << g_app.rasterOpaquePixels << "\n"
        << "translucent_pixels=" << g_app.rasterTranslucentPixels << "\n";
    const auto framebufferPixels = static_cast<double>((std::max)(
        g_app.backend.Width(), 0)) * (std::max)(g_app.backend.Height(), 0) *
        static_cast<double>((std::max)(g_app.rasterProfileFrames,
            std::uint64_t{1}));
    if (framebufferPixels > 0.0)
        output << "covered_overdraw=" <<
            static_cast<double>(g_app.rasterCoveredPixels) /
                framebufferPixels << "\n";
#if defined(BASIC_S_PR98_T2_DIAGNOSTICS)
    const auto hosted = GetHostedTransitionPreviewDiagnostics();
    const auto emitHosted = [&output](const char* name,
        HostedTransitionPreviewStatistics value)
    {
        if (value.sampleCount == 0) return;
        output << name << ": samples=" << value.sampleCount
            << " avg_ms=" << value.averageMilliseconds
            << " p95_ms=" << value.p95Milliseconds
            << " worst_ms=" << value.maximumMilliseconds << "\n";
    };
    constexpr std::array<const char*, static_cast<std::size_t>(
        HostedTransitionPreviewPhase::Count)> hostedNames{
        "hosted_transition_candidate_mapping",
        "hosted_transition_store_copy",
        "hosted_transition_input_resolution",
        "hosted_transition_geometry_generation",
        "hosted_transition_evaluation",
        "hosted_transition_rasterization",
        "hosted_transition_rgba_flatten",
        "hosted_transition_stretch_dibits",
        "hosted_transition_total_presentation"};
    for (std::size_t index = 0; index < hostedNames.size(); ++index)
        emitHosted(hostedNames[index], hosted.phases[index]);
    emitHosted("hosted_transition_timer_interval", hosted.timerIntervals);
    emitHosted("hosted_transition_invalidation_interval",
        hosted.invalidationIntervals);
    emitHosted("hosted_transition_active_drawitem_entry_interval",
        hosted.presentationEntryIntervals);
    emitHosted("hosted_transition_active_completed_present_interval",
        hosted.presentationCompleteIntervals);
    emitHosted("hosted_transition_active_drawitem_duration",
        hosted.drawItemDurations);
    emitHosted("hosted_transition_progress_lag_percent",
        hosted.progressLagPercent);
    const double hostedFps =
        hosted.presentationCompleteIntervals.averageMilliseconds > 0.0
        ? 1000.0 /
            hosted.presentationCompleteIntervals.averageMilliseconds : 0.0;
    output << "hosted_transition_timer_callbacks=" << hosted.timerCallbacks << "\n"
        << "hosted_transition_invalidation_requests=" <<
            hosted.invalidationRequests << "\n"
        << "hosted_transition_coalesced_invalidations=" <<
            hosted.coalescedInvalidations << "\n"
        << "hosted_transition_presentations=" << hosted.presentations << "\n"
        << "hosted_transition_active_presentations=" <<
            hosted.activePresentations << "\n"
        << "hosted_transition_repeated_progress_presentations=" <<
            hosted.repeatedProgressPresentations << "\n"
        << "hosted_transition_effective_fps=" << hostedFps << "\n"
        << "hosted_transition_preview=" << hosted.lastWidth << 'x' <<
            hosted.lastHeight << "\n";
#endif
    output.flush();
}
#endif

RECT CurvePlotRect(HWND window)
{
    RECT rectangle{}; GetClientRect(window, &rectangle);
    const int inset = Scale(12);
    InflateRect(&rectangle, -inset, -inset);
    return rectangle;
}

POINT CurveClientPoint(const RECT& rectangle, float x, float y)
{
    return {rectangle.left + static_cast<int>(x * (rectangle.right - rectangle.left)),
        rectangle.bottom - static_cast<int>(y * (rectangle.bottom - rectangle.top))};
}

void UpdateCurveHandle(HWND window, LPARAM coordinates)
{
    const auto encoded = static_cast<int>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (encoded < 1 || encoded > 2) return;
    const RECT plot = CurvePlotRect(window);
    const float width = static_cast<float>((std::max)(1L, plot.right - plot.left));
    const float height = static_cast<float>((std::max)(1L, plot.bottom - plot.top));
    const float x = (static_cast<float>(GET_X_LPARAM(coordinates)) - plot.left) / width;
    const float y = (plot.bottom - static_cast<float>(GET_Y_LPARAM(coordinates))) / height;
    EditorState candidate = PreviewState();
    const auto handle = encoded == 1 ? StandaloneCurveHandle::FirstOutgoing :
        StandaloneCurveHandle::LastIncoming;
    if (!SetStandaloneCurveHandle(candidate.animationCurve, handle, x, y)) return;
    if (!PresentPreviewCandidate(candidate, false)) return;
    InvalidateRect(window, nullptr, FALSE);
}

void PaintCurve(HWND window)
{
    PAINTSTRUCT paint{}; const HDC dc = BeginPaint(window, &paint);
    RECT client{}; GetClientRect(window, &client);
    HBRUSH brush = CreateSolidBrush(Input); FillRect(dc, &client, brush); DeleteObject(brush);
    const RECT plot = CurvePlotRect(window);
    HPEN grid = CreatePen(PS_SOLID, 1, Border); HGDIOBJ oldPen = SelectObject(dc, grid);
    for (int index = 0; index <= 4; ++index)
    {
        const int x = plot.left + (plot.right - plot.left) * index / 4;
        const int y = plot.top + (plot.bottom - plot.top) * index / 4;
        MoveToEx(dc, x, plot.top, nullptr); LineTo(dc, x, plot.bottom);
        MoveToEx(dc, plot.left, y, nullptr); LineTo(dc, plot.right, y);
    }
    HPEN tangent = CreatePen(PS_SOLID, 1, SecondaryText);
    SelectObject(dc, tangent);
    const POINT start = CurveClientPoint(plot, 0.0f, 0.0f);
    const POINT end = CurveClientPoint(plot, 1.0f, 1.0f);
    const auto firstHandle = StandaloneCurveHandlePoint(PreviewState().animationCurve,
        StandaloneCurveHandle::FirstOutgoing);
    const auto lastHandle = StandaloneCurveHandlePoint(PreviewState().animationCurve,
        StandaloneCurveHandle::LastIncoming);
    const POINT first = CurveClientPoint(plot, firstHandle.x, firstHandle.y);
    const POINT last = CurveClientPoint(plot, lastHandle.x, lastHandle.y);
    MoveToEx(dc, start.x, start.y, nullptr); LineTo(dc, first.x, first.y);
    MoveToEx(dc, end.x, end.y, nullptr); LineTo(dc, last.x, last.y);
    HPEN curvePen = CreatePen(PS_SOLID, 2, Accent);
    SelectObject(dc, curvePen);
    POINT previous = start;
    for (int index = 1; index <= 64; ++index)
    {
        const float x = static_cast<float>(index) / 64.0f;
        const POINT point = CurveClientPoint(plot, x,
            EvaluateAnimationCurve(PreviewState().animationCurve, x));
        MoveToEx(dc, previous.x, previous.y, nullptr); LineTo(dc, point.x, point.y);
        previous = point;
    }
    brush = CreateSolidBrush(Accent); HGDIOBJ oldBrush = SelectObject(dc, brush);
    for (const POINT point : {first, last})
        Ellipse(dc, point.x - Scale(5), point.y - Scale(5),
            point.x + Scale(6), point.y + Scale(6));
    SelectObject(dc, oldBrush); DeleteObject(brush);
    SelectObject(dc, oldPen); DeleteObject(curvePen); DeleteObject(tangent);
    DeleteObject(grid);
    EndPaint(window, &paint);
}

LRESULT CALLBACK CurveProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: PaintCurve(window); return 0;
    case WM_LBUTTONDOWN:
    {
        const RECT plot = CurvePlotRect(window);
        const auto firstValue = StandaloneCurveHandlePoint(PreviewState().animationCurve,
            StandaloneCurveHandle::FirstOutgoing);
        const auto lastValue = StandaloneCurveHandlePoint(PreviewState().animationCurve,
            StandaloneCurveHandle::LastIncoming);
        const POINT first = CurveClientPoint(plot, firstValue.x, firstValue.y);
        const POINT last = CurveClientPoint(plot, lastValue.x, lastValue.y);
        const int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
        const auto distance = [x, y](POINT point)
            { const int dx=x-point.x, dy=y-point.y; return dx*dx+dy*dy; };
        SetWindowLongPtrW(window, GWLP_USERDATA, distance(first) <= distance(last) ? 1 : 2);
        SetCapture(window); UpdateCurveHandle(window, lParam); return 0;
    }
    case WM_MOUSEMOVE:
        if (GetCapture() == window) { UpdateCurveHandle(window, lParam); return 0; }
        break;
    case WM_LBUTTONUP:
        if (GetCapture() == window) { UpdateCurveHandle(window, lParam); ReleaseCapture(); return 0; }
        break;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

bool IsLivePreviewNotification(UINT id, UINT notification) noexcept
{
    if (notification != EN_CHANGE && notification != CBN_SELCHANGE &&
        notification != BN_CLICKED)
        return false;
    if (id >= IdNavData && id <= IdNavPresentation) return false;
    switch (id)
    {
    case IdApply: case IdImport: case IdImportWorkflow: case IdFunctionEditor:
    case IdBrowse:
    case IdCurveReset: case IdPlay: case IdPause: case IdStop:
    case IdLanguage:
        return false;
    default:
        return id >= IdChart && id <= IdLanguage;
    }
}

// An explicit Data destination also exits the embedded pad using its normal
// Back path (cancels its preview and keeps a compatible draft in the cache).
void ShowResearchData(){
    SwitchWorkspace(true);
    if(g_dataMode&&!g_statsMode&&IsWindowVisible(g_dataWorkspace))
        if(auto pad=GetDlgItem(g_dataWorkspace,491))SendMessageW(pad,WM_COMMAND,500,0);
}
std::vector<HWND> spatialRestore;
void RestoreChartControls(HWND window){
    for(HWND control:spatialRestore)if(IsWindow(control)&&GetParent(control)==window)
        ShowWindow(control,SW_SHOWNA);
    spatialRestore.clear();
    RECT r{};GetClientRect(window,&r);LayoutControls(r.right,r.bottom);
    InvalidateRect(window,nullptr,FALSE);
}
void openGeometry(HWND window,int cmd,Scientific3D::Locate link){
            std::string source;
            auto study=g_app.session.DatasetBindings().scientific.study;
            auto simulation=g_app.session.DatasetBindings().simulation;
            if(link.source.empty())Standalone::SelectedStudyRow(g_dataWorkspace,link.source,link.revision,link.row);
            link.reuse=cmd==Scientific3D::RestoreMenu;
            if(cmd==Scientific3D::MaskMenu){link.mask=true;cmd=Scientific3D::StackMenu;}
            if(cmd==Scientific3D::StackMenu)link.nextTool=cmd;
            if(cmd==Scientific3D::EmptySceneMenu){link={};link.emptyScene=true;}
            if(cmd==Scientific3D::MotionMenu){
                if(link.source.empty()){
                    MessageBoxW(window,L"Select a committed Data row (Time, X, Y, Z). / 請選取已套用資料列。",L"Basic_S",MB_OK);return;
                }
                link.motion=true;study={};study.type=1;study.source=link.source;study.revision=link.revision;
            }
            if(Scientific3D::OpenGeometry(window,g_app.liveDocument,g_app.session.Datasets(),GetUILanguage()==UILanguage::TraditionalChinese,source,(link.reuse||cmd==Scientific3D::StackMenu||cmd==Scientific3D::GeometryMenu)?nullptr:&study,simulation,link,cmd==Scientific3D::OrthogonalMenu)){
                if(link.statistics){
                    SwitchWorkspace(true,true);
                    if(!Standalone::SelectStatisticsSource(g_statsWorkspace,link.source,link.revision))
                        MessageBoxW(window,L"Source unavailable or analysis busy. / 來源已變更或分析執行中。",L"Basic_S",MB_OK);
                    return;
                }
                SwitchWorkspace(true);
                if(!source.empty()){
                    Standalone::RefreshDataWorkspace(g_dataWorkspace);
                    auto record=g_app.session.Datasets().Resolve({source});
                    if(record&&!record->dataset.rows.empty())Standalone::LocateStudyRow(g_dataWorkspace,source,record->revision,record->dataset.rows[0].stableId);
                }else if(!Standalone::LocateStudyRow(g_dataWorkspace,link.source,link.revision,link.row,link.motion))
                    MessageBoxW(window,L"Cannot locate row. Check selection, draft and revision. / 請檢查選取、草稿與版本。",L"Basic_S",MB_OK);
            }
}
#include "ResearchNavigator.inl"
namespace AppearanceFade { void begin(HWND,int);void finish(HWND); }
#include "AssistantPanel.inl"
void AssistantPane::layout(){
    RECT r{};GetClientRect(g_app.window,&r);
    g_app.previewChartDirty=true;
    LayoutControls(r.right,r.bottom);
    InvalidateRect(g_app.window,nullptr,FALSE);
}
// A single client-only snapshot fades over the already updated native controls.
// No desktop capture, file output, model requests or input interception.
namespace AppearanceFade {
HWND layer{};
RECT original{};
ULONGLONG start{};
constexpr UINT_PTR timer=40247;
HDC frame{};HBITMAP pixels{};HGDIOBJ previous{};
void stop(HWND owner){
    KillTimer(owner,timer);
    if(auto old=std::exchange(layer,nullptr))DestroyWindow(old);
    if(frame){SelectObject(frame,previous);DeleteDC(frame);DeleteObject(pixels);frame=nullptr;pixels=nullptr;}
    RemovePropW(owner,L"BasicS.FadeOpacity");
}
bool allowed(){
    BOOL enabled=TRUE;
    return Workflow::WorkspaceUI::Native::MotionPreference()==Standalone::UIMotion::Preference::Normal&&
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enabled,0)&&enabled;
}
void checkBounds(HWND owner){
    if(!layer)return;
    RECT now{};GetClientRect(owner,&now);MapWindowPoints(owner,nullptr,(POINT*)&now,2);
    if(IsIconic(owner)||!EqualRect(&now,&original))stop(owner);
}
void begin(HWND owner,int action){
    stop(owner);
    GetClientRect(owner,&original);MapWindowPoints(owner,nullptr,(POINT*)&original,2);
    if(!IsWindowVisible(owner)||IsIconic(owner)||!allowed())return;
    RECT r{};GetClientRect(owner,&r);
    if(r.right<=0||r.bottom<=0||1LL*r.right*r.bottom>9000000)return;
    HDC src=GetDC(owner);
    if(!src)return;
    auto mem=CreateCompatibleDC(src);
    auto bmp=CreateCompatibleBitmap(src,r.right,r.bottom);
    ReleaseDC(owner,src);
    if(mem&&bmp){
        auto saved=SelectObject(mem,bmp);
        SetDCBrushColor(mem,Workflow::WorkspaceUI::Current::Background);
        FillRect(mem,&r,(HBRUSH)GetStockObject(DC_BRUSH));
        if(PrintWindow(owner,mem,PW_CLIENTONLY|2)){
            // DX surfaces cannot always be captured by GDI. Fade just the header there.
            if(Scientific3D::Mounted())r.bottom=(std::min)(r.bottom,LONG(Scale(48)));
            layer=CreateWindowExW(WS_EX_TRANSPARENT|WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",L"",
                WS_POPUP|WS_DISABLED,0,0,r.right,r.bottom,owner,nullptr,GetModuleHandleW(nullptr),nullptr);
            POINT zero{};SIZE sz{r.right,r.bottom};BLENDFUNCTION blend{AC_SRC_OVER,0,255,0};
            POINT origin{};ClientToScreen(owner,&origin);
            if(layer&&UpdateLayeredWindow(layer,nullptr,&origin,&sz,mem,&zero,0,&blend,ULW_ALPHA)){
                frame=mem;pixels=bmp;previous=saved;
                static UINT_PTR serial=0;
                SetPropW(owner,L"BasicS.FadeId",HANDLE(++serial));
                SetPropW(owner,L"BasicS.FadeAction",HANDLE(UINT_PTR(action)));
                SetPropW(owner,L"BasicS.FadeOpacity",HANDLE(255));
                SetWindowPos(layer,HWND_TOP,0,0,0,0,SWP_SHOWWINDOW|SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE);
                return;
            }
            else stop(owner);
        }
        SelectObject(mem,saved);
    }
    if(bmp)DeleteObject(bmp);
    if(mem)DeleteDC(mem);
}
void finish(HWND owner){
    checkBounds(owner);
    if(!layer)return;
    SetWindowPos(layer,HWND_TOP,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW);
    start=GetTickCount64();
    if(!SetTimer(owner,timer,16,nullptr))stop(owner);
}
void tick(HWND owner){
    double u=(GetTickCount64()-start)/195.;
    if(!layer||u>=1||!IsWindowVisible(owner)){stop(owner);return;}
    BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(255*(1-u*u*(3-2*u))),0};
    POINT zero{};
    if(!UpdateLayeredWindow(layer,nullptr,nullptr,nullptr,frame,&zero,0,&blend,ULW_ALPHA))stop(owner);
    else SetPropW(owner,L"BasicS.FadeOpacity",HANDLE(UINT_PTR(blend.SourceConstantAlpha)));
}
}
ULONGLONG toolStart{};
void AnimateTools(){
    if(Workflow::WorkspaceUI::Native::MotionPreference()==Standalone::UIMotion::Preference::Normal&&
       SetTimer(g_app.window,40244,16,nullptr))toolStart=GetTickCount64();
    else toolStart=0;
}
void DrawGlobalTool(const DRAWITEMSTRUCT& d){
    using namespace Workflow::WorkspaceUI::Current;
    RECT r=d.rcItem;auto dc=d.hDC;
    const int id=d.CtlID-AIStart,x=r.right/2,y=r.bottom/2;
    COLORREF bg=(d.itemState&ODS_SELECTED)?Pressed:GetPropW(d.hwndItem,L"BasicS.Hover")?Hover:
        id==0&&IsWindowVisible(AssistantPane::panel)?Selected:Background;
    int save=SaveDC(dc);
    SetDCBrushColor(dc,bg);FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
    bool dark=theme==Workflow::WorkspaceUI::ThemeMode::Dark;
    COLORREF ink=id==2?(dark?RGB(196,182,255):RGB(186,100,12)):Accent;
    double t=toolStart?(std::min)(1.,(GetTickCount64()-toolStart)/220.):1.;
    auto blend=[&](COLORREF target){
        auto channel=[&](int a,int b){return int(a+(b-a)*(.55+.45*t*(2-t)));};
        return RGB(channel(GetRValue(bg),GetRValue(target)),channel(GetGValue(bg),GetGValue(target)),channel(GetBValue(bg),GetBValue(target)));
    };
    ink=blend(ink);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,blend(Text));
    SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,GetStockObject(DC_BRUSH));SetDCBrushColor(dc,ink);
    if(id==0){
        auto star=[&](int a,int b,int h){
            int m=h/3;POINT p[]={{a,b-h},{a+m,b-m},{a+h,b},{a+m,b+m},{a,b+h},{a-m,b+m},{a-h,b},{a-m,b-m}};
            Polygon(dc,p,8);
        };
        star(x-Scale(2),y+Scale(2),Scale(10));star(x+Scale(7),y-Scale(6),Scale(5));
    }else if(id==1)DrawTextW(dc,GetUILanguage()==UILanguage::English?L"A文":L"文A",-1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER);
    else{
        int h=Scale(dark?10:6);
        Ellipse(dc,x-h,y-h,x+h,y+h);
        if(dark){SetDCBrushColor(dc,bg);Ellipse(dc,x-h/2,y-h-h/2,x+h+h/2,y+h/2);}
        else for(int i=0;i<8;i++){int a=x+int(Scale(10)*cos(i*.78539816)),b=y+int(Scale(10)*sin(i*.78539816)),k=Scale(2);Ellipse(dc,a-k,b-k,a+k,b+k);}
    }
    if(d.itemState&ODS_FOCUS)DrawFocusRect(dc,&r);
    RestoreDC(dc,save);
}
LRESULT CALLBACK WindowProcedure(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    struct PageMotion {
        HWND owner;
        ~PageMotion(){if(owner&&IsWindow(owner))AppearanceFade::finish(owner);}
    } motion{};
    if(message==WM_COMMAND&&HIWORD(wParam)==BN_CLICKED){
        const int action=LOWORD(wParam);
        if((action>=IdShellData&&action<=IdShellDashboard)||action==IdModelStudio||
            action==IdResearchHelp||action==AIStart||action==IdInspectorToggle||action==IdTimelineToggle){
            motion.owner=window;AppearanceFade::begin(window,LOWORD(wParam));
        }
    }
    switch(message)
    {
    case WM_CREATE:g_app.window=window;g_app.inspectorReveal.Start(1,1,0,0,Standalone::UIMotion::Easing::Linear,Standalone::UIMotion::Preference::Disabled);CreateControls();return 0;
    case WM_ERASEBKGND:return 1;
    case WM_MOVE:AppearanceFade::checkBounds(window);break;
    case WM_ENTERSIZEMOVE:Board::interactiveResize=true;break;
    case WM_EXITSIZEMOVE:
        Board::interactiveResize=false;
        if(g_boardMode)InvalidateRect(window,&g_app.preview,FALSE);
        break;
    case WM_SIZE:AppearanceFade::checkBounds(window);if(wParam!=SIZE_MINIMIZED){g_app.previewChartDirty=true;LayoutControls(LOWORD(lParam),HIWORD(lParam));InvalidateRect(window,nullptr,FALSE);}return 0;
    case WM_DPICHANGED:
        RebuildApplicationMenu();
        if(const RECT* suggested=reinterpret_cast<const RECT*>(lParam))
            SetWindowPos(window,nullptr,suggested->left,suggested->top,
                suggested->right-suggested->left,suggested->bottom-suggested->top,
                SWP_NOACTIVATE|SWP_NOZORDER);
        return 0;
    case WM_INITMENUPOPUP:
        EnableMenuItem(reinterpret_cast<HMENU>(wParam),40980,MF_BYCOMMAND|((g_dataMode||g_statsMode)?MF_GRAYED:MF_ENABLED));
        break;
    case WM_COMMAND:
        if(ResearchNav::nav&&LOWORD(wParam)!=IdResearchHelp&&(!lParam||IsShellModeControl(HWND(lParam))))
            ResearchNav::dismiss();
        if(LOWORD(wParam)>=IdThemeDark&&LOWORD(wParam)<=IdMotionDisabled) {
            using namespace Workflow::WorkspaceUI;
            const int id=LOWORD(wParam);
            if(id==IdThemeDark||id==IdThemeLight)AppearanceFade::begin(window,LOWORD(wParam));else AppearanceFade::stop(window);
            if(id==IdThemeDark||id==IdThemeLight)Current::SetTheme(id==IdThemeLight?ThemeMode::Light:ThemeMode::Dark);
            else if(id==IdDensityComfortable||id==IdDensityCompact)Current::SetDensity(id==IdDensityCompact?Density::Compact:Density::Comfortable);
            else Native::motion=static_cast<Standalone::UIMotion::Preference>(id-IdMotionNormal);
            AnimateTools();Native::RefreshThreadWindows();RebuildApplicationMenu();Relocalize();AppearanceFade::finish(window);return 0;
        }
        if(LOWORD(wParam)==AIStart){
            if(!lParam&&IsWindowVisible(AssistantPane::panel))SetFocus(AssistantPane::ui[AssistantPane::tab==0?7:AssistantPane::tab==1?10:19]);
            else AssistantPane::open();
            return 0;
        }
        if(LOWORD(wParam)==AIStart+1){
            AppearanceFade::begin(window,LOWORD(wParam));
            bool chinese=GetUILanguage()!=UILanguage::TraditionalChinese;
            SetUILanguage(chinese?UILanguage::TraditionalChinese:UILanguage::English);
            SendMessageW(g_app.language,CB_SETCURSEL,chinese?1:0,0);
            AnimateTools();Relocalize();AssistantPane::layout();AppearanceFade::finish(window);return 0;
        }
        if(LOWORD(wParam)==AIStart+2){
            using namespace Workflow::WorkspaceUI;
            SendMessageW(window,WM_COMMAND,Current::theme==ThemeMode::Dark?IdThemeLight:IdThemeDark,0);
            return 0;
        }
        if(LOWORD(wParam)>=flowStart&&LOWORD(wParam)<flowStart+flowTools.size()){
            const int i=LOWORD(wParam)-flowStart;
            if(i==8){
                if(flowPage&&HWND(lParam)==flowTools[i]&&HIWORD(wParam)==BN_CLICKED)
                    ShowStudyModules(window,flowPage,flowTools[i]);
                return 0;
            }
            if(flowPage&&HWND(lParam)==flowTools[i]&&HIWORD(wParam)==BN_CLICKED)
                SendMessageW(window,WM_COMMAND,flowRoutes[i],0);
            return 0;
        }
        if(LOWORD(wParam)==IdLeaveFlow&&(!flowPage||HWND(lParam)!=flowPage))return 0;
        if(flowPage&&(LOWORD(wParam)==IdEditUndo||LOWORD(wParam)==IdEditRedo)){
            RouteEmbeddedWorkflowHistory(flowPage,LOWORD(wParam)==IdEditRedo);
            return 0;
        }
        if(flowPage&&LOWORD(wParam)!=IdResearchHelp&&
            (LOWORD(wParam)==IdLeaveFlow||!lParam||IsShellModeControl(HWND(lParam)))){
            if(LOWORD(wParam)==IdWorkflow||LOWORD(wParam)==IdShellWorkflow){SetFocus(flowPage);return 0;}
            HideFlowTools();ShowWindow(flowPage,SW_HIDE);
            flowPage=nullptr;
            RestoreChartControls(window);
            if(flowPausedPreview&&*flowPausedPreview==g_app.liveDocument.Revision()){
                g_app.playback.Play();g_app.playbackStartTick=std::chrono::steady_clock::now();
                ArmPreviewClock();
            }
            flowPausedPreview.reset();
            SetFocus(window);
            for(auto button:g_shellModes)InvalidateRect(button,nullptr,FALSE);
            if(LOWORD(wParam)==IdLeaveFlow)return 0;
        }
        if(LOWORD(wParam)==Scientific3D::FinishModel&&
           (!lParam||HWND(lParam)!=Scientific3D::ModelPage()))return 0;
        if(auto model=Scientific3D::ModelPage()){
            const int cmd=LOWORD(wParam);
            if(cmd==IdModelStudio||cmd==Scientific3D::NumericalMenu){SetFocus(GetDlgItem(model,10));return 0;}
            if(cmd!=IdModelMenu&&cmd!=IdResearchHelp&&(cmd==Scientific3D::FinishModel||!lParam||IsShellModeControl(HWND(lParam)))){
                auto run=g_app.session.DatasetBindings().simulation;
                uint64_t motionRow{};
                bool saved=Scientific3D::LeaveModel(run,motionRow);
                RestoreChartControls(window);
                SetFocus(window);
                if(saved){
                    g_app.datasetBindingsCandidate.simulation=run;
                    ShowResearchData();
                    Standalone::RefreshDataWorkspace(g_dataWorkspace);
                    if(!Standalone::LocateStudyRow(g_dataWorkspace,run.id,run.revision,motionRow?motionRow:1))
                        SetStatus(GetUILanguage()==UILanguage::TraditionalChinese?L"模擬已儲存，請在資料集清單選取。":L"Simulation saved. Select it in Data.");
                    else if(motionRow)openGeometry(window,Scientific3D::MotionMenu,{run.id,run.revision,motionRow,true});
                }
                if(cmd==Scientific3D::FinishModel)return 0;
            }
        }
        if(Scientific3D::Mounted()&&LOWORD(wParam)!=Scientific3D::FinishView&&
           LOWORD(wParam)!=IdVisualMenu&&LOWORD(wParam)!=IdResearchHelp&&
           (!lParam||IsShellModeControl(HWND(lParam)))){
            Scientific3D::Suspend();
            RestoreChartControls(window);
            SetFocus(window);
        }
        if(g_boardMode && Board::panel.pendingPage && LOWORD(wParam)!=Board::Cards){
            if(LOWORD(wParam)==40980 || LOWORD(wParam)==40979){
                SetStatus(L"Wait for the selected page to load.",true);return 0;
            }
        }
        if(LOWORD(wParam)==40980){
            if(!g_dataMode&&!g_statsMode)
                ExportPreviewPng(g_boardMode?StillExportTarget::EntireDashboard:StillExportTarget::MainChart);
            return 0;
        }
        if(LOWORD(wParam)==40979){
            auto revision=g_app.liveDocument.Revision();
            Standalone::OpenChartProbe(window,g_app.liveDocument,g_dataMode&&!g_statsMode?g_dataWorkspace:nullptr,
                g_statsMode?g_statsWorkspace:nullptr,g_boardMode,g_app.selectedDashboardCard);
            if(g_app.liveDocument.Revision()!=revision){
                g_app.datasetBindingsCandidate=g_app.session.DatasetBindings();
                if(g_boardMode)Board::panel.Refresh();
                if(!g_dataMode)RequestPreviewPresentation(false);
            }
            return 0;
        }
        if(g_boardMode && LOWORD(wParam)>=Board::Source && LOWORD(wParam)<Board::Last){
            Board::panel.Command(LOWORD(wParam),HIWORD(wParam));return 0;
        }
        if(LOWORD(wParam)>=IdProjectNew && LOWORD(wParam)<=IdProjectSaveAs &&
            !Standalone::CanChangeDataWorkspaceProject(g_dataWorkspace))
        {SwitchWorkspace(true);return 0;}
        if(LOWORD(wParam)==IdPlotTools||LOWORD(wParam)==IdPlotStats){
            bool stats=LOWORD(wParam)==IdPlotStats;
            auto id=g_app.session.DatasetBindings().mainChart;
            if(g_boardMode)LeaveBoard();
            SwitchWorkspace(true,stats);
            auto host=stats?g_statsWorkspace:g_dataWorkspace;
            if(!host||!IsWindowVisible(host))return 0;
            if(id){
                auto r=g_app.session.Datasets().Resolve(*id);
                if(!r||!(stats?Standalone::SelectStatisticsSource(host,id->value,r->revision):
                              Standalone::SelectDataSource(host,id->value,r->revision))){
                    MessageBoxW(window,GetUILanguage()==UILanguage::TraditionalChinese?
                        L"無法安全切換至主圖來源。請檢查資料版本、草稿及選取。":
                        L"Cannot safely select the main source. Check revision, drafts and selection.",L"Basic_S",MB_ICONWARNING);
                    return 0;
                }
            }
            if(!stats)SendMessageW(host,WM_COMMAND,530,0);
            return 0;
        }
        if(LOWORD(wParam)==IdResearchHelp){ResearchNav::open(window);return 0;}
        if(LOWORD(wParam)==IdModelMenu){
            bool tw=GetUILanguage()==UILanguage::TraditionalChinese;
            HMENU menu=CreatePopupMenu();
            if(!menu)return 0;
            AppendMenuW(menu,MF_STRING|MF_GRAYED,0,tw?L"數學建模與模擬":L"Mathematical Modeling & Simulation");
            AppendMenuW(menu,MF_STRING,IdShellModel,tw?L"函數與方程式 · 數學編輯器":L"Functions and equations · Math Pad");
            AppendMenuW(menu,MF_STRING,IdModelLibrary,tw?L"微積分與向量分析 · 科學工具庫…":L"Calculus and fields · Scientific tools…");
            AppendMenuW(menu,MF_STRING,Scientific3D::NumericalMenu,tw?L"動態系統 · ODE 與模擬採樣…":L"Dynamics · ODE and simulation…");
            AppendMenuW(menu,MF_STRING|MF_GRAYED,0,tw?L"機率與隨機模型 · 規劃中":L"Stochastic models · Planned");
            AppendMenuW(menu,MF_STRING,IdCompareFit,tw?L"比較模型 · 線性與指數":L"Compare models · Linear vs exponential");
            AppendMenuW(menu,MF_STRING,IdExploreFit,tw?L"參數探索 · RMSE 熱圖":L"Parameter scan · RMSE grid");
            AppendMenuW(menu,MF_STRING,IdScientificModels,tw?L"領域模型 · 酵素與藥物動力學…":L"Domain models · Enzyme kinetics and PK…");
            RECT anchor{};GetWindowRect(Scientific3D::ModelPage()?GetDlgItem(Scientific3D::ModelPage(),47):g_shellModes[6],&anchor);
            int cmd=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,anchor.left,anchor.bottom,0,window,nullptr);
            DestroyMenu(menu);
            if(cmd)PostMessageW(window,WM_COMMAND,cmd,0);
            return 0;
        }
        if(LOWORD(wParam)==IdModelLibrary||LOWORD(wParam)==IdCompareFit||LOWORD(wParam)==IdExploreFit){
            ShowResearchData();
            if(g_dataMode&&!g_statsMode&&IsWindowVisible(g_dataWorkspace))SendMessageW(g_dataWorkspace,WM_COMMAND,LOWORD(wParam)==IdCompareFit?585:LOWORD(wParam)==IdExploreFit?586:530,0);
            return 0;
        }
        if(LOWORD(wParam)==IdShellModel){
            SwitchWorkspace(true);
            if(g_dataMode&&!g_statsMode&&IsWindowVisible(g_dataWorkspace))
                SendMessageW(g_dataWorkspace,WM_COMMAND,490,0);
            return 0;
        }
        if(g_boardMode&&LOWORD(wParam)==IdOriginal){
            const auto& cards=g_app.datasetBindingsCandidate.dashboardCards;
            if(g_app.selectedDashboardCards.size()==1){
                auto it=cards.find(g_app.selectedDashboardCards.front());
                if(it!=cards.end()){
                    // Leaving the board may invalidate candidate iterators. Navigation
                    // must not rebind the main chart or create a document edit.
                    const auto id=it->second;
                    if(auto r=g_app.session.Datasets().Resolve(id)){
                        const auto revision=r->revision;
                        ShowResearchData();
                        if(!g_dataMode||g_statsMode||!IsWindowVisible(g_dataWorkspace)||
                           !Standalone::SelectDataSource(g_dataWorkspace,id.value,revision)){
                            MessageBoxW(window,GetUILanguage()==UILanguage::TraditionalChinese?
                                L"無法安全開啟圖卡來源。請檢查資料版本、草稿及選取。":
                                L"Cannot open the card source safely. Check revision, drafts and selection.",
                                L"Basic_S",MB_ICONWARNING);
                        }
                        return 0;
                    }
                }
            }
            SetStatus(GetUILanguage()==UILanguage::TraditionalChinese?L"請選擇一張有有效資料來源的圖卡":L"Select one card with a valid source.",true);
            return 0;
        }
        if(LOWORD(wParam)>=IdResults&&LOWORD(wParam)<=IdCompatibility){
            ShowResearchData();
            if(g_dataMode&&!g_statsMode&&IsWindowVisible(g_dataWorkspace))
                SendMessageW(g_dataWorkspace,WM_COMMAND,576+LOWORD(wParam)-IdResults,0);
            return 0;
        }
        if(LOWORD(wParam)>=IdReverse&&LOWORD(wParam)<=IdPingChart){
            using Motion=Application::TemporalPlaybackController::Motion;
            SwitchWorkspace(false);
            PlayPreview(LOWORD(wParam)==IdReverse?Motion::Reverse:LOWORD(wParam)==IdLoopChart?Motion::Loop:Motion::PingPong);
            return 0;
        }
        if(LOWORD(wParam)==IdVisualMenu){
            bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
            auto menu=CreatePopupMenu();
            AppendMenuW(menu,MF_STRING,IdShellVisualization,zh?L"二維資料視覺化":L"2D data visualization");
            AppendMenuW(menu,MF_STRING,IdPlotStats,zh?L"統計圖表…":L"Statistical charts…");
            AppendMenuW(menu,MF_STRING,Scientific3D::NumericalMenu,zh?L"時空場與數值模擬…":L"Fields and numerical simulation…");
            AppendMenuW(menu,MF_STRING,Scientific3D::MenuId,zh?L"3D 檢視 · 返回場景":L"3D view · Resume scene");
            AppendMenuW(menu,MF_POPUP,(UINT_PTR)ScientificMenu(),zh?L"3D 場景與切片":L"3D scene and slices");
            AppendMenuW(menu,MF_STRING,IdPlotSpatial,zh?L"目前主圖 → 3D 資料":L"Current chart → 3D data");
            AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
            AppendMenuW(menu,MF_STRING,IdResults,zh?L"研究結果與歷史…":L"Research results and history…");
            AppendMenuW(menu,MF_STRING,IdOriginal,g_boardMode?(zh?L"圖卡 → 綁定資料集":L"Card → bound dataset"):
                (zh?L"目前結果 → 來源資料":L"Selected result → source data"));
            AppendMenuW(menu,MF_STRING,IdRecalculate,zh?L"從來源重新計算快照…":L"Recalculate snapshot from source…");
            AppendMenuW(menu,MF_STRING,IdCompatibility,zh?L"資料與圖表相容性…":L"Dataset and chart compatibility…");
            AppendMenuW(menu,MF_STRING,IdPlotTools,zh?L"科學工具庫":L"Scientific tools");
            AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
            AppendMenuW(menu,MF_STRING,IdNavAnimation,zh?L"主圖動畫與時間軸":L"Chart animation and timeline");
            AppendMenuW(menu,MF_STRING,IdReverse,zh?L"主圖預覽 · 反向播放":L"Chart preview · Reverse");
            AppendMenuW(menu,MF_STRING,IdLoopChart,zh?L"主圖預覽 · 循環":L"Chart preview · Loop");
            AppendMenuW(menu,MF_STRING,IdPingChart,zh?L"主圖預覽 · 往返":L"Chart preview · Ping-pong");
            AppendMenuW(menu,MF_STRING,IdExportPng,zh?L"主圖匯出…":L"Export chart…");
            RECT r{};GetWindowRect(visualMenu,&r);
            auto action=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,r.left,r.bottom,0,window,nullptr);
            DestroyMenu(menu);
            if(action==IdNavAnimation||action==IdExportPng)SwitchWorkspace(false);
            if(action)SendMessageW(window,WM_COMMAND,action,0);
            return 0;
        }
        if(LOWORD(wParam)==IdScientificModels){
            if(g_boardMode)LeaveBoard();
            SwitchWorkspace(true);
            if(g_dataWorkspace&&IsWindowVisible(g_dataWorkspace))
                SendMessageW(g_dataWorkspace,WM_COMMAND,528,0);
            return 0;
        }
        if(LOWORD(wParam)>=IdShellData && LOWORD(wParam)<=IdShellScientific)
        {
            switch(LOWORD(wParam))
            {
            case IdShellData:ShowResearchData();break;
            case IdShellStatistics:SwitchWorkspace(true,true);break;
            case IdShellVisualization:SwitchWorkspace(false);break;
            case IdShellWorkflow:SendMessageW(window,WM_COMMAND,IdWorkflow,0);break;
            case IdShellDashboard:EnterBoard();break;
            case IdShellScientific:{
                RECT r{};GetWindowRect(visualMenu,&r);
                auto menu=ScientificMenu();
                auto action=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,r.left,r.bottom,0,window,nullptr);
                DestroyMenu(menu);
                if(action)SendMessageW(window,WM_COMMAND,action,0);
                break;
            }
            case IdShellMindMap:SendMessageW(window,WM_COMMAND,IdMindMapButton,0);break;
            }
            return 0;
        }
        {
        if(LOWORD(wParam)==Scientific3D::MaskMenu||LOWORD(wParam)==Scientific3D::StackMenu||LOWORD(wParam)==Scientific3D::EmptySceneMenu||LOWORD(wParam)==Scientific3D::RestoreMenu||LOWORD(wParam)==Scientific3D::MotionMenu||LOWORD(wParam)==Scientific3D::GeometryMenu||LOWORD(wParam)==Scientific3D::ConstructMenu||LOWORD(wParam)==Scientific3D::OrthogonalMenu){
            openGeometry(window,LOWORD(wParam),{});return 0;
        }
        if(LOWORD(wParam)==Scientific3D::NumericalMenu||LOWORD(wParam)==IdModelStudio){
            auto run=g_app.session.DatasetBindings().simulation;
            bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
            if(auto page=Scientific3D::MountModel(window,g_app.liveDocument,g_app.session.Datasets(),zh,run)){
                spatialRestore.clear();
                for(HWND child=GetWindow(window,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT))
                    if(child!=page&&!IsShellModeControl(child)&&Workflow::HasExplicitVisibleStyle(child))spatialRestore.push_back(child);
                for(auto child:spatialRestore)ShowWindow(child,SW_HIDE);
                RECT area{};GetClientRect(window,&area);LayoutControls(area.right,area.bottom);
                ShowWindow(page,SW_SHOWNA);SetFocus(GetDlgItem(page,10));
                RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
            }else SetStatus(zh?L"無法開啟建模工作區":L"Cannot open modeling workspace",true);
            return 0;
        }
        if(LOWORD(wParam)==Scientific3D::FinishView||LOWORD(wParam)==Scientific3D::MenuId||LOWORD(wParam)==IdPlotSpatial){
            auto preset=g_app.session.DatasetBindings().scientific;
            auto revision=g_app.liveDocument.Revision();
            bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
            Scientific3D::Locate locate;
            std::string preferred,preferredZ;
            if(LOWORD(wParam)==IdPlotSpatial){
                auto id=g_app.session.DatasetBindings().mainChart;
                auto r=id?g_app.session.Datasets().Resolve(*id):nullptr;
                if(!r||id!=g_app.datasetBindingsCandidate.mainChart){
                    MessageBoxW(window,zh?L"請先套用主圖資料集綁定，或由 3D 選單直接選擇資料。":
                        L"Apply the main dataset binding first or select data directly from 3D.",L"Basic_S",MB_ICONINFORMATION);
                    return 0;
                }
                auto& fields=r->analysis.Fields();
                if(!fields.empty()&&!(fields.size()>6&&fields[0]=="H1"&&(fields[2]=="pca.cov"||fields[2]=="pca.cor"))){
                    MessageBoxW(window,zh?L"請先建立數值資料集。":L"Create a numeric dataset first.",L"Basic_S",MB_ICONWARNING);return 0;
                }
                preferred=id->value;
                if(r->dataset.lineage.size()==1&&((r->dataset.columns.size()>6&&r->dataset.lineage.front().transformationId.starts_with("PDE."))||r->dataset.lineage.front().transformationId.starts_with("Frames.Grid."))){
                    if(r->revision!=1||presentedField.source!=preferred||presentedField.revision!=revision){
                        MessageBoxW(window,zh?L"來源或影格已變更，請重新套用模擬圖。":L"Source or frame changed. Reapply the simulation chart.",L"Basic_S",MB_ICONWARNING);
                        return 0;
                    }
                    preferredZ=presentedField.column;
                }
            }
            Scientific3D::FieldLink link;
            if(!preferredZ.empty()&&!g_dataMode&&!g_boardMode&&CurrentState().animationEnabled){
                link.source=preferred;
                link.presented=[revision,preferred]()->std::string{
                    if(revision!=g_app.liveDocument.Revision()||revision!=presentedField.revision||
                        preferred!=presentedField.source||g_dataMode||g_boardMode)return {};
                    return presentedField.column;
                };
                link.play=[](bool on){if(on)PlayPreview();else PausePreview();};
                link.running=[](){return g_app.playback.NeedsPresentationWakeups();};
            }
            if(LOWORD(wParam)!=Scientific3D::FinishView){
                SwitchWorkspace(false);
                if(g_dataMode||g_boardMode)return 0;
                RECT area{};GetClientRect(window,&area);
                spatialRestore.clear();
                for(auto child=GetWindow(window,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT))
                    if(!IsShellModeControl(child)&&Workflow::HasExplicitVisibleStyle(child))spatialRestore.push_back(child);
                for(HWND child:spatialRestore)ShowWindow(child,SW_HIDE);
                Scientific3D::Mount(window,g_app.session.Datasets(),zh,preset,revision,preferred,preferredZ,
                    std::move(link),LayoutShellModes(area.right));
                if(!Scientific3D::Mounted())RestoreChartControls(window);
                else if(IsWindowVisible(AssistantPane::panel))LayoutControls(area.right,area.bottom);
                return 0;
            }
            if(!Scientific3D::Mounted())return 0;
            bool applyView=Scientific3D::Finish(preset,locate,revision);
            if(Scientific3D::Mounted())return 0;
            RestoreChartControls(window);
            if(!locate.source.empty()&&revision==g_app.liveDocument.Revision()){
                SwitchWorkspace(true);
                if(!Standalone::LocateStudyRow(g_dataWorkspace,locate.source,locate.revision,locate.row))
                    MessageBoxW(window,zh?L"請確認資料版本、草稿及既有選取後重試。":L"Check source version, drafts and existing selection.",L"Basic_S",MB_ICONINFORMATION);
                return 0;
            }
            if(!applyView)return 0;
            if(revision!=g_app.liveDocument.Revision()){
                SetStatus(zh?L"專案已變更，未套用視角":L"Document changed. View not applied.",true);return 0;
            }
            auto continueStudy=[&]{
                if(locate.nextTool==Scientific3D::MotionMenu){
                    auto& s=preset.study;
                    if(s.type!=1||!s.second.empty()||!s.row)return;
                    openGeometry(window,locate.nextTool,{s.source,s.revision,s.row,true});
                }else if(locate.nextTool==Scientific3D::NumericalMenu)SendMessageW(window,WM_COMMAND,locate.nextTool,0);
                else if(locate.nextTool)openGeometry(window,locate.nextTool,{});
            };
            if(!locate.region&&preset==g_app.session.DatasetBindings().scientific){continueStudy();return 0;}
            const auto begun=g_app.liveDocument.BeginTransaction("Scientific view");
            if(!begun.Succeeded()){SetStatus(begun.error,true);return 0;}
            const auto prepared=g_app.liveDocument.PrepareTransaction(
                [&](Application::BasicSDocumentSnapshot& candidate,std::wstring&){
                    candidate.datasetBindings.scientific=preset;return preset.valid()&&(!locate.region||locate.region->commit(candidate.datasets));
                });
            if(!prepared.Succeeded()){g_app.liveDocument.CancelTransaction();SetStatus(prepared.error,true);return 0;}
            const auto committed=g_app.liveDocument.CommitTransaction();
            if(!committed.Succeeded()){SetStatus(committed.error,true);return 0;}
            g_app.datasetBindingsCandidate.scientific=preset;
            if(locate.region){
                SwitchWorkspace(true);
                Standalone::LocateStudyRow(g_dataWorkspace,locate.region->summary.sourceId,1,1);
                SetStatus(zh?L"已建立區域摘要，原始資料保留。":L"Region summary created. Original data retained.");
                return 0;
            }
            SetStatus(zh?L"三維檢視設定已套用，請儲存專案。":L"3D preset applied. Save the project.");
            continueStudy();
            return 0;
        }
        }
        if(LOWORD(wParam)==IdWorkspaceVisualization || LOWORD(wParam)==IdWorkspaceData)
        {SwitchWorkspace(LOWORD(wParam)==IdWorkspaceData);return 0;}
        if(LOWORD(wParam)==IdPaperPreview){
            paperColors=!paperColors;LabelPaperPreview();g_app.previewChartDirty=true;
            InvalidateRect(window,&g_app.preview,FALSE);return 0;
        }
        if(LOWORD(wParam)==IdInspectorToggle) {
            g_app.inspectorExpanded=!g_app.inspectorExpanded;
            if(!g_app.inspectorExpanded)SetFocus(g_app.navigation[static_cast<int>(g_app.page)]);
            g_app.inspectorReveal.Retarget(g_app.inspectorExpanded?1.0:0.0,Standalone::UIMotion::NowMilliseconds(),
                Standalone::UIMotion::Duration::Panel,Standalone::UIMotion::Easing::EaseInOut,Workflow::WorkspaceUI::Native::MotionPreference());
            if(g_app.inspectorReveal.Active())SetTimer(window,3,15,nullptr);
            RECT r{};GetClientRect(window,&r);LayoutControls(r.right,r.bottom);RebuildApplicationMenu();return 0;
        }
        if(LOWORD(wParam)==40978){
            if(!Standalone::CanChangeDataWorkspaceProject(g_dataWorkspace)){SwitchWorkspace(true);return 0;}
            auto snapshot=g_app.liveDocument.Capture();
            CheckProjectImages(snapshot,false);return 0;
        }
        if (LOWORD(wParam) == IdProjectNew) NewProject();
        else if (LOWORD(wParam) == IdProjectOpen) OpenProject();
        else if (LOWORD(wParam) == IdProjectSave) (void)SaveProject();
        else if (LOWORD(wParam) == IdProjectSaveAs) (void)SaveProjectAs();
        else if (LOWORD(wParam) == IdMindMap)
            Standalone::ShowMindMapWindow(window,g_app.liveDocument);
        else if (LOWORD(wParam) == IdEditUndo) RestoreStandaloneChartHistory(false);
        else if (LOWORD(wParam) == IdEditRedo) RestoreStandaloneChartHistory(true);
        else if(LOWORD(wParam)>=IdNavData&&LOWORD(wParam)<=IdNavPresentation&&HIWORD(wParam)==BN_CLICKED)
        {
            const HWND focus=GetFocus();
            if(focus&&IsChild(window,focus))g_app.pageFocus[static_cast<int>(g_app.page)]=focus;
            g_app.page=static_cast<StandaloneInspectorPage>(LOWORD(wParam)-IdNavData);
            g_app.navigationIndicator.Retarget(static_cast<int>(g_app.page),Standalone::UIMotion::NowMilliseconds(),
                Standalone::UIMotion::Duration::Selection,Standalone::UIMotion::Easing::EaseInOut,Workflow::WorkspaceUI::Native::MotionPreference());
            if(g_app.navigationIndicator.Active())SetTimer(window,3,15,nullptr);
            UpdateContext();
            if(focus&&!IsWindowVisible(focus)) {
                const HWND previous=g_app.pageFocus[static_cast<int>(g_app.page)];
                SetFocus(previous&&IsWindowVisible(previous)&&IsWindowEnabled(previous)?previous:g_app.navigation[static_cast<int>(g_app.page)]);
            }
        }
        else if(LOWORD(wParam)==IdApply&&HIWORD(wParam)==BN_CLICKED)CommitCurrentPage();
        else if(LOWORD(wParam)==IdImport&&HIWORD(wParam)==BN_CLICKED)ImportDataFile();
        else if(LOWORD(wParam)==IdImportWorkflow&&HIWORD(wParam)==BN_CLICKED)
            ImportStandaloneDatasetFile();
        else if(LOWORD(wParam)==IdDatasetManager&&HIWORD(wParam)==BN_CLICKED)
            OpenDatasetManager();
        else if(LOWORD(wParam)==IdDatasetTransform&&HIWORD(wParam)==BN_CLICKED)
            OpenDatasetTransformationWorkspace();
        else if(LOWORD(wParam)==IdDatasetChartSettings&&HIWORD(wParam)==BN_CLICKED)
            EditStandaloneDatasetChart();
        else if(LOWORD(wParam)==IdDatasetOperations&&HIWORD(wParam)==BN_CLICKED)
            EditStandaloneDatasetOperations();
        else if(LOWORD(wParam)==IdStatisticalInference&&HIWORD(wParam)==BN_CLICKED)
        {
            if(!g_app.session.Datasets().OrderedIds().empty())ShowStandaloneInferenceDialog(g_app.window,g_app.session);
            else SetStatus(GetUILanguage()==UILanguage::TraditionalChinese?
                L"請先匯入完整 Dataset。":
                L"Import a complete Dataset before running inference.",true);
        }
        else if(LOWORD(wParam)==IdChangeChart&&HIWORD(wParam)==BN_CLICKED)
            OpenChartGallery();
        else if(LOWORD(wParam)==IdFunctionEditor&&HIWORD(wParam)==BN_CLICKED)
            OpenFunctionEditor();
        else if(LOWORD(wParam)==IdBrowse&&HIWORD(wParam)==BN_CLICKED)BrowseBackground();
        else if(LOWORD(wParam)==IdCurveReset&&HIWORD(wParam)==BN_CLICKED)
        {
            EditorState candidate=PreviewState();
            candidate.animationCurve=DefaultAnimationCurve();
            if(PresentPreviewCandidate(candidate,false))
            InvalidateRect(g_app.curveEditor,nullptr,FALSE);
        }
        else if(LOWORD(wParam)==IdPlay&&HIWORD(wParam)==BN_CLICKED)PlayPreview();
        else if(LOWORD(wParam)==IdPause&&HIWORD(wParam)==BN_CLICKED)PausePreview();
        else if(LOWORD(wParam)==IdStop&&HIWORD(wParam)==BN_CLICKED)StopPreview();
        else if(LOWORD(wParam)==IdPreviewFps&&HIWORD(wParam)==CBN_SELCHANGE)
        {
            g_app.previewFrameRate=static_cast<Application::PreviewFrameRate>(
                ComboValue(g_app.previewFps,60));
            if(g_app.playback.NeedsPresentationWakeups())
                ArmPreviewClock();
        }
        else if(LOWORD(wParam)==IdExportFps&&HIWORD(wParam)==CBN_SELCHANGE)
            g_app.exportFrameRate=static_cast<Application::PreviewFrameRate>(
                ComboValue(g_app.exportFps,30));
        else if(LOWORD(wParam)==IdExportPng&&HIWORD(wParam)==BN_CLICKED)
            ShowExportMenu();
        else if(LOWORD(wParam)==IdStyleEditor&&HIWORD(wParam)==BN_CLICKED)
            OpenStyleEditor();
        else if(LOWORD(wParam)==IdPresentationEditor&&HIWORD(wParam)==BN_CLICKED)
            OpenPresentationEditor();
        else if(LOWORD(wParam)==IdProjectMenuButton&&HIWORD(wParam)==BN_CLICKED)
            ShowProjectMenu();
        else if(LOWORD(wParam)==IdWorkflow&&HIWORD(wParam)==BN_CLICKED)
            {
            auto page=ShowWorkflowWindow(g_app.window, g_app.workflow.Model(),
                StandaloneWorkflowNavigate, g_app.window,
                &g_app.workflow.History(), StandaloneWorkflowHistoryCommand,
                g_app.window,IdLeaveFlow);
            if(!page)return 0;
            if(!g_boardMode&&!g_dataMode&&g_app.playback.NeedsPresentationWakeups()){
                flowPausedPreview=g_app.liveDocument.Revision();
                PausePreview();
            }
            flowPage=page;
            spatialRestore.clear();
            for(HWND child=GetWindow(window,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT))
                if(child!=page&&!IsShellModeControl(child)&&Workflow::HasExplicitVisibleStyle(child))spatialRestore.push_back(child);
            for(auto child:spatialRestore)ShowWindow(child,SW_HIDE);
            const bool tw=GetUILanguage()==UILanguage::TraditionalChinese;
            const wchar_t* labelsZh[]={L"選擇資料",L"模型比較",L"參數掃描",L"建模模擬",L"科學工具",L"結果歷史",L"回查來源",L"另存重算",L"模組 ▾"};
            const wchar_t* labelsEn[]={L"Data",L"Compare",L"RMSE grid",L"Simulate",L"Tools",L"History",L"Source",L"Recompute",L"Modules ▾"};
            for(int i=0;i<int(flowTools.size());++i){
                if(!flowTools[i]){
                    flowTools[i]=AddControl(L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,flowStart+i);
                    ShellHint(flowTools[i],i==8?(tw?L"新增節點或開啟工具":L"Add a node or open a tool"):tw?L"開啟目前資料集的研究工具，不執行流程節點":L"Open tools for the current dataset, without running graph nodes",true);
                }
                SetWindowTextW(flowTools[i],tw?labelsZh[i]:labelsEn[i]);
            }
            RECT area{};GetClientRect(window,&area);LayoutControls(area.right,area.bottom);
            ShowWindow(page,SW_SHOWNA);SetFocus(page);
            InvalidateRect(window,nullptr,FALSE);
            for(auto button:g_shellModes)InvalidateRect(button,nullptr,FALSE);
            }
        else if(LOWORD(wParam)==IdMindMapButton&&HIWORD(wParam)==BN_CLICKED)
            Standalone::ShowMindMapWindow(window,g_app.liveDocument);
        else if(LOWORD(wParam)==IdDashboard&&HIWORD(wParam)==BN_CLICKED)
            ShowDashboardMenu();
        else if(LOWORD(wParam)==IdTimelineToggle&&HIWORD(wParam)==BN_CLICKED)
        {
            g_app.timelineExpanded=!g_app.timelineExpanded;
            g_app.timelineReveal.Retarget(g_app.timelineExpanded?1.0:0.0,Standalone::UIMotion::NowMilliseconds(),
                Standalone::UIMotion::Duration::Panel,Standalone::UIMotion::Easing::EaseInOut,Workflow::WorkspaceUI::Native::MotionPreference());
            if(g_app.timelineReveal.Active())SetTimer(window,3,15,nullptr);
            if(g_app.timelineExpanded&&PreviewDashboard())
            {
                if(!g_app.dashboardCandidate)
                    g_app.RestoreDashboardCandidate();
                if(g_app.selectedDashboardCard.empty()&&
                    !PreviewDashboard()->cards.empty())
                    g_app.selectedDashboardCard=PreviewDashboard()->cards.front().stableId;
                g_app.playback.SetDuration(PreviewDashboard()->timelineDurationSeconds);
                PopulateTimelineControls();
            }
            RECT client{};GetClientRect(window,&client);
            LayoutControls(client.right,client.bottom);InvalidateRect(window,nullptr,FALSE);
        }
        else if(LOWORD(wParam)==IdTimelinePlay&&HIWORD(wParam)==BN_CLICKED)
            PlayPreview();
        else if(LOWORD(wParam)==IdTimelinePause&&HIWORD(wParam)==BN_CLICKED)
            PausePreview();
        else if(LOWORD(wParam)==IdTimelineStop&&HIWORD(wParam)==BN_CLICKED)
            StopPreview();
        else if(LOWORD(wParam)==IdTimelineStart&&HIWORD(wParam)==BN_CLICKED)
        {g_app.playback.SetProgress(0.0);PresentPlaybackProgress();}
        else if((LOWORD(wParam)==IdTimelineLoop&&HIWORD(wParam)==BN_CLICKED)||
            ((LOWORD(wParam)==IdTimelineType||LOWORD(wParam)==IdTimelineEasing)&&
             HIWORD(wParam)==CBN_SELCHANGE)||
            ((LOWORD(wParam)==IdTimelineClipStart||
              LOWORD(wParam)==IdTimelineClipDuration||
              LOWORD(wParam)==IdTimelineDuration)&&HIWORD(wParam)==EN_CHANGE)||
            (LOWORD(wParam)==IdTimelineClipEnabled&&HIWORD(wParam)==BN_CLICKED))
            (void)UpdateTimelineCandidateFromControls();
        else if(LOWORD(wParam)==IdChart&&HIWORD(wParam)==CBN_SELCHANGE)
        {UpdateCurrentChartCaption();UpdateChartOptionPresentation();PreviewCurrentPage();}
        else if(LOWORD(wParam)==IdXDataMode&&HIWORD(wParam)==CBN_SELCHANGE)
        {EnableWindow(g_app.explicitX,ComboValue(g_app.xDataMode,0)==1);PreviewCurrentPage();}
        else if(LOWORD(wParam)==IdAxisTitleColorMode&&
            HIWORD(wParam)==CBN_SELCHANGE)
        {UpdateAxisTitleColorAvailability();PreviewCurrentPage();}
        else if(LOWORD(wParam)==IdAxisTitleColor&&HIWORD(wParam)==BN_CLICKED)
            ChooseAxisTitleColor();
        else if(LOWORD(wParam)==IdAngleEditor&&HIWORD(wParam)==BN_CLICKED)
            OpenAngleEditor();
        else if(LOWORD(wParam)==IdLanguage&&HIWORD(wParam)==CBN_SELCHANGE)
        {AppearanceFade::begin(window,LOWORD(wParam));SetUILanguage(ComboValue(g_app.language,0)==1?UILanguage::TraditionalChinese:UILanguage::English);Relocalize();PopulateControls();UpdateContext();AppearanceFade::finish(window);}
        else if(!g_app.synchronizingControls&&IsLivePreviewNotification(
            LOWORD(wParam),HIWORD(wParam)))PreviewCurrentPage();
        return 0;
    case WM_LBUTTONDOWN:
    {
        const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        if(BeginTimelineInteraction(point))return 0;
        if(!g_boardMode&&!g_dataMode&&!kineticPick.hits.empty()&&PtInRect(&g_app.preview,point)&&
           kineticPick.revision==g_app.liveDocument.Revision()&&kineticPick.width==g_app.preview.right-g_app.preview.left&&
           kineticPick.height==g_app.preview.bottom-g_app.preview.top){
            double best=10;const KineticChart::Hit* picked=nullptr;
            for(auto& h:kineticPick.hits){
                auto distance=std::hypot(point.x-g_app.preview.left-h.x,point.y-g_app.preview.top-h.y);
                if(distance<best){best=distance;picked=&h;}
            }
            if(picked){
                std::wstring msg=GetUILanguage()==UILanguage::TraditionalChinese?L"來源列 ":L"Source row ";
                auto region=kineticPick.regions?KineticChart::regionAt(*kineticPick.regions,picked->s,picked->v):std::wstring{};
                if(region.empty())region=GetUILanguage()==UILanguage::TraditionalChinese?L"相區未知":L"Unknown region";
                SetStatus(msg+std::to_wstring(picked->row)+L" · "+std::wstring(kineticPick.source.begin(),kineticPick.source.end())+
                    (picked->trace?L" · "+picked->group+(picked->trace==4?L" · n=":L" · t (s)=")+KineticChart::number(picked->s)+L" · y="+KineticChart::number(picked->v):
                    picked->phase?L" · T (K)="+KineticChart::number(picked->s)+L" · P (Pa)="+KineticChart::number(picked->v)+L" · "+picked->group+L" · "+region:
                    L" · S="+KineticChart::number(picked->s)+L" · I="+KineticChart::number(picked->level)+L" · v="+KineticChart::number(picked->v)));
                return 0;
            }
        }
        if(g_boardMode&&(wParam&MK_SHIFT)&&PtInRect(&g_app.preview,point)){
            try{
                SetFocus(window);
                BoardBrush::pick(Board::panel.inverse(point));
                auto& selected=BoardBrush::current;
                const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
                std::wstring status=selected?std::to_wstring(selected->selection.members.size())+
                    (zh?L" 筆連動觀測":L" linked observations"):(zh?L"未選取可連動觀測":L"No linked observations");
                if(selected&&selected->limited)status+=zh?L" · 每圖最多顯示 2048 點":L" · up to 2048 marks per chart";
                SetStatus(status,false);
            }catch(const std::exception&){BoardBrush::current.reset();SetStatus(L"Selection source unavailable",true);}
            auto r=g_app.preview;HDC dc=GetDC(window);
            if(dc){BlitBoardViewport(dc,r.right-r.left,r.bottom-r.top);ReleaseDC(window,dc);}
            return 0;
        }
        if(g_boardMode&&Board::panel.presenting&&PtInRect(&g_app.preview,point))return 0;
        if(Board::panel.zoom==1)if(const auto divider=DashboardDividerAtPoint(point))
        {
            if(!g_app.dashboardCandidate)
                g_app.RestoreDashboardCandidate();
            if(g_app.dashboardCandidate)
            {
                g_app.dashboardResizeDivider=divider;
                g_app.dashboardResizeStart=g_app.dashboardCandidate;
                g_app.dashboardResizeMoved=false;
                SetCapture(window);SetFocus(window);return 0;
            }
        }
        if(const auto card=DashboardCardAtPoint(Board::panel.inverse(point));!card.empty())
        {
            SelectDashboardCard(card,(GetKeyState(VK_CONTROL)&0x8000)!=0);
            if(g_boardMode)Board::panel.Inspect();
            if(DashboardCardHeaderAtPoint(card,Board::panel.inverse(point))||
                (g_boardMode&&!Board::panel.presenting&&PreviewDashboard()&&
                 PreviewDashboard()->layout==Application::DashboardLayout::Research))
            {g_app.dashboardDragCard=card;g_app.dashboardDragOrigin=point;
             SetCapture(window);}
            InvalidateRect(window,&g_app.preview,FALSE);
            SetFocus(window);return 0;
        }
        if (HandleStandaloneDatasetTabClick(point))
        { SetFocus(window); return 0; }
        break;
    }
    case WM_LBUTTONDBLCLK:
    {
        const POINT point{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
        if(const auto divider=DashboardDividerAtPoint(point))
        {
            if(!g_app.dashboardCandidate)
                g_app.RestoreDashboardCandidate();
            if(g_app.dashboardCandidate)
            {
                Application::ResetDashboardDividerRatio(
                    *g_app.dashboardCandidate,*divider);
                std::wstring error;
                if(!CommitCandidate(CurrentState(),&error))
                    SetStatus(error,true);
                else {RequestPreviewPresentation(true);
                    SetStatus(L"Dashboard divider reset to the preset ratio.");}
            }
            return 0;
        }
        if(const auto card=DashboardCardAtPoint(Board::panel.inverse(point));!card.empty())
        {SelectDashboardCard(card,false);EditSelectedDashboardCard();return 0;}
        break;
    }
    case WM_RBUTTONUP:
    {
        const POINT point{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
        if(const auto card=DashboardCardAtPoint(Board::panel.inverse(point));!card.empty())
        {SelectDashboardCard(card,false);POINT screen=point;
         ClientToScreen(window,&screen);ShowDashboardMenu(screen);return 0;}
        break;
    }
    case WM_LBUTTONUP:
        if(GetCapture()==window&&
            g_app.timelineDrag!=StandaloneApplication::TimelineDragKind::None)
        {FinishTimelineInteraction({GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)});
         return 0;}
        if(GetCapture()==window&&g_app.dashboardResizeDivider)
        {
            const POINT point{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
            (void)UpdateDashboardResize(point);
            const bool changed=g_app.dashboardResizeMoved;
            const auto original=g_app.dashboardResizeStart;
            g_app.dashboardResizeDivider.reset();
            g_app.dashboardResizeStart.reset();
            g_app.dashboardResizeMoved=false;
            ReleaseCapture();
            if(changed)
            {
                std::wstring error;
                if(!CommitCandidate(CurrentState(),&error))
                {g_app.dashboardCandidate=original;RequestPreviewPresentation(true);
                 SetStatus(error,true);}
                else SetStatus(L"Dashboard divider resized.");
            }
            return 0;
        }
        if(GetCapture()==window&&!g_app.dashboardDragCard.empty())
        {
            ReleaseCapture();const POINT point{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
            const auto target=DashboardCardAtPoint(Board::panel.inverse(point));
            const bool dragged=std::abs(point.x-g_app.dashboardDragOrigin.x)>=
                GetSystemMetrics(SM_CXDRAG)||std::abs(point.y-g_app.dashboardDragOrigin.y)>=
                GetSystemMetrics(SM_CYDRAG);
            if(dragged&&g_boardMode&&!Board::panel.presenting&&PreviewDashboard()&&
                (PreviewDashboard()->layout==Application::DashboardLayout::Research||
                 (PreviewDashboard()->cards.size()<=4&&(GetKeyState(VK_SHIFT)&0x8000)))){
                auto board=*PreviewDashboard();
                auto dragId=g_app.dashboardDragCard;g_app.dashboardDragCard.clear();
                if(board.layout!=Application::DashboardLayout::Research){
                    board.layout=Application::DashboardLayout::Research;
                    board.columnSplitRatio.reset();board.rowSplitRatio.reset();
                    unsigned slot=0;
                    for(auto& item:board.cards){item.slot=slot++;item.usesExplicitPlacement=false;}
                }
                auto snap=[](int delta,int length){
                    return 2*int(std::round(50.*delta/(Board::panel.zoom*std::max(1,length))));
                };
                int dx=snap(point.x-g_app.dashboardDragOrigin.x,g_app.preview.right-g_app.preview.left);
                int dy=snap(point.y-g_app.dashboardDragOrigin.y,g_app.preview.bottom-g_app.preview.top);
                for(auto& c:board.cards)if(c.visible&&(c.stableId==dragId||Board::panel.Chosen(c))){
                    auto p=c.usesExplicitPlacement?c.placement:Application::ResolveDashboardCardPlacement(board.layout,c.slot);
                    if(GetKeyState(VK_SHIFT)&0x8000){
                        p.columnSpan=std::clamp(int(p.columnSpan)+dx,std::min(18,100-int(p.column)),100-int(p.column));
                        p.rowSpan=std::clamp(int(p.rowSpan)+dy,std::min(18,100-int(p.row)),100-int(p.row));
                    }else{
                        p.column=std::clamp(int(p.column)+dx,0,100-int(p.columnSpan));
                        p.row=std::clamp(int(p.row)+dy,0,100-int(p.rowSpan));
                    }
                    c.placement=p;c.usesExplicitPlacement=true;
                }
                Board::panel.Save(std::move(board),g_app.datasetBindingsCandidate);
                SelectDashboardCard(dragId,false);Board::panel.Inspect();return 0;
            }
            if(dragged&&!target.empty()&&target!=g_app.dashboardDragCard)
            {
                if(!g_app.dashboardCandidate)
                    g_app.RestoreDashboardCandidate();
                auto& cards=g_app.dashboardCandidate->cards;
                const auto source=std::find_if(cards.begin(),cards.end(),[&](const auto& c)
                    {return c.stableId==g_app.dashboardDragCard;});
                const auto destination=std::find_if(cards.begin(),cards.end(),[&](const auto& c)
                    {return c.stableId==target;});
                if(source!=cards.end()&&destination!=cards.end())
                {g_app.dashboardSourceRevision.reset();std::swap(source->slot,destination->slot);g_app.selectedDashboardCard=source->stableId;
                 g_app.selectedDashboardCards={source->stableId};
                 RequestPreviewPresentation(true);SetStatus(L"Dashboard order candidate updated; choose Apply to commit.");}
            }
            g_app.dashboardDragCard.clear();return 0;
        }
        break;
    case WM_MOUSEMOVE:
    {
        const POINT point{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
        if(GetCapture()==window&&
            g_app.timelineDrag!=StandaloneApplication::TimelineDragKind::None)
        {(void)UpdateTimelineInteraction(point);return 0;}
        if(GetCapture()==window&&g_app.dashboardResizeDivider)
        {(void)UpdateDashboardResize(point);return 0;}
        if(Board::panel.panning&&GetCapture()==window){
            auto& p=Board::panel;auto r=g_app.preview;
            p.panX+=(p.lastPan.x-point.x)/(p.zoom*std::max(1L,r.right-r.left));
            p.panY+=(p.lastPan.y-point.y)/(p.zoom*std::max(1L,r.bottom-r.top));
            p.lastPan=point;p.constrain();
            if(g_app.backend.Width()==r.right-r.left&&g_app.backend.Height()==r.bottom-r.top){
                HDC dc=GetDC(window);BlitBoardViewport(dc,r.right-r.left,r.bottom-r.top);ReleaseDC(window,dc);
            }
            return 0;
        }
        if((wParam&MK_CONTROL)&&GetCapture()!=window&&PtInRect(&g_app.preview,point))ProbeOverlay::hover(Board::panel.inverse(point));
        if(const auto divider=DashboardDividerAtPoint(point))
        {SetCursor(LoadCursorA(nullptr,*divider==
            Application::DashboardDividerKind::Column?IDC_SIZEWE:IDC_SIZENS));
         return 0;}
        break;
    }
    case WM_MBUTTONDOWN:{
        POINT pt{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
        if(g_boardMode&&Board::panel.zoom>1&&PtInRect(&g_app.preview,pt)){
            Board::panel.panning=true;Board::panel.lastPan=pt;SetCapture(window);return 0;
        }break;
    }
    case WM_MBUTTONUP:
        if(Board::panel.panning){Board::panel.panning=false;ReleaseCapture();return 0;}break;
    case WM_CAPTURECHANGED:
        Board::panel.panning=false;
        if(g_app.timelineDrag!=StandaloneApplication::TimelineDragKind::None)
        {CancelTimelineInteraction();return 0;}
        if(g_app.dashboardResizeDivider)
        {CancelDashboardResize();return 0;}
        break;
    case WM_CANCELMODE:
        if(g_app.timelineDrag!=StandaloneApplication::TimelineDragKind::None)
        {CancelTimelineInteraction();return 0;}
        if(g_app.dashboardResizeDivider)
        {CancelDashboardResize();if(GetCapture()==window)ReleaseCapture();return 0;}
        break;
    case WM_MOUSEWHEEL:
    {
        POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        ScreenToClient(window, &point);
        if(g_boardMode&&PtInRect(&g_app.preview,point)&&(GET_KEYSTATE_WPARAM(wParam)&MK_CONTROL)){
            Board::panel.zoomAt(point,GET_WHEEL_DELTA_WPARAM(wParam)>0?1.25:.8);
            InvalidateRect(window,&g_app.preview,FALSE);return 0;
        }
        if(g_app.timelineExpanded&&PtInRect(&g_app.timelineRect,point)&&
            PreviewDashboard())
        {
            const int content=static_cast<int>(std::ceil(
                PreviewDashboard()->timelineDurationSeconds*
                TimelinePixelsPerSecond()));
            const int viewport=(std::max)(0,static_cast<int>(
                g_app.timelineRowsRect.right-g_app.timelineRowsRect.left)-Scale(112));
            g_app.timelineScrollPixels=(std::clamp)(g_app.timelineScrollPixels+
                (GET_WHEEL_DELTA_WPARAM(wParam)>0?-Scale(72):Scale(72)),0,
                (std::max)(0,content-viewport));
            InvalidateRect(window,&g_app.timelineRect,FALSE);return 0;
        }
        if (PtInRect(&g_app.datasetTabStrip, point))
        {
            (void)NavigateStandaloneDatasetTab(
                GET_WHEEL_DELTA_WPARAM(wParam) > 0 ? -1 : 1);
            return 0;
        }
        if (PtInRect(&g_app.inspector, point))
        {
            auto& scroll = g_app.inspectorScroll[
                static_cast<std::size_t>(g_app.page)];
            const int notches = GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
            scroll -= notches * Scale(72);
            RECT client{}; GetClientRect(window, &client);
            LayoutControls(client.right, client.bottom);
            InvalidateRect(window, &g_app.inspector, FALSE);
            return 0;
        }
        break;
    }
    case WM_KEYDOWN:
        if(wParam==VK_ESCAPE&&
            g_app.timelineDrag!=StandaloneApplication::TimelineDragKind::None)
        {CancelTimelineInteraction();if(GetCapture()==window)ReleaseCapture();return 0;}
        if(wParam==VK_ESCAPE&&g_app.dashboardResizeDivider)
        {CancelDashboardResize();if(GetCapture()==window)ReleaseCapture();return 0;}
        if(wParam==VK_ESCAPE&&g_boardMode&&BoardBrush::current){
            BoardBrush::current.reset();
            SetStatus(GetUILanguage()==UILanguage::TraditionalChinese?L"已清除連動選取":L"Linked selection cleared",false);
            InvalidateRect(window,&g_app.preview,FALSE);
            return 0;
        }
        if (wParam == VK_LEFT && NavigateStandaloneDatasetTab(-1)) return 0;
        if (wParam == VK_RIGHT && NavigateStandaloneDatasetTab(1)) return 0;
        break;
    case WM_TIMER:
        if(wParam==AppearanceFade::timer){AppearanceFade::tick(window);return 0;}
        if(wParam==40244){
            if(!toolStart||GetTickCount64()-toolStart>=220){KillTimer(window,40244);toolStart=0;}
            for(HWND tool:aiTools)InvalidateRect(tool,nullptr,FALSE);
            return 0;
        }
        if(wParam==Board::Panel::pageTimer){Board::panel.pollPage();return 0;}
        if(wParam==Board::timer){
            if(!std::any_of(Board::slots.begin(),Board::slots.end(),[](const auto& s){return s.projection.pending();})){
                KillTimer(window,Board::timer);
                if(!g_dataMode)RequestPreviewPresentation(true);
            }
            return 0;
        }
        if(wParam==projectionTimer){
            if(!previewProjection.pending()||g_dataMode){
                KillTimer(window,projectionTimer);
                if(awaitingProjection&&!g_dataMode)RequestPreviewPresentation(true);
                awaitingProjection=false;
            }
            return 0;
        }
        if(wParam==3) {
            const auto updateTime=std::chrono::steady_clock::now();
            if(lastChromeUpdate.time_since_epoch().count())chromeMotionProfile.Record(Application::FramePhase::ActiveFrameInterval,updateTime-lastChromeUpdate);
            lastChromeUpdate=updateTime;
            const double now=Standalone::UIMotion::NowMilliseconds();
            const double before=g_app.timelineReveal.Current();
            const double inspectorBefore=g_app.inspectorReveal.Current();
            if(Workflow::WorkspaceUI::Native::MotionPreference()!=Standalone::UIMotion::Preference::Normal) {
                g_app.timelineReveal.Cancel(true);g_app.navigationIndicator.Cancel(true);g_app.inspectorReveal.Cancel(true);g_shellIndicator.Cancel(true);
            }
            (void)g_app.inspectorReveal.Sample(now);(void)g_app.timelineReveal.Sample(now);(void)g_app.navigationIndicator.Sample(now);
            (void)g_shellIndicator.Sample(now);
            if(inspectorBefore!=g_app.inspectorReveal.Current()||static_cast<int>(Scale(190)*before)!=static_cast<int>(Scale(190)*g_app.timelineReveal.Current())) {
                RECT r{};GetClientRect(window,&r);LayoutControls(r.right,r.bottom);
            }
            // Navigation motion affects child buttons only; do not rasterize the chart.
            for(HWND button:g_app.navigation)InvalidateRect(button,nullptr,FALSE);
            for(HWND button:g_shellModes)InvalidateRect(button,nullptr,FALSE);
            if(!g_app.timelineReveal.Active()&&!g_app.navigationIndicator.Active()&&!g_app.inspectorReveal.Active()&&!g_shellIndicator.Active()){KillTimer(window,3);lastChromeUpdate={};}
            return 0;
        }
        if(wParam==1){AdvancePreviewPlayback();return 0;}
        if(wParam==2){AdvanceStandaloneDatasetTabTransition();return 0;}
        break;
    case WM_MEASUREITEM:
        reinterpret_cast<MEASUREITEMSTRUCT*>(lParam)->itemHeight=Scale(kStandaloneComboItemHeight);
        return TRUE;
    case WM_DRAWITEM:
    {
        const auto* item=reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
        if(!item)return FALSE;
        if(item->CtlType==ODT_BUTTON&&item->CtlID>=AIStart&&item->CtlID<AIStart+3){DrawGlobalTool(*item);return TRUE;}
        if(item->CtlType==ODT_BUTTON){DrawOwnerButton(*item);return TRUE;}
        if(item->CtlType==ODT_COMBOBOX){DrawOwnerCombo(*item);return TRUE;}
        return FALSE;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    {
        const HWND control=reinterpret_cast<HWND>(lParam);
        const bool statusError=control==g_app.status&&
            reinterpret_cast<INT_PTR>(GetPropW(control,L"BasicSStatusError"))!=0;
        SetTextColor(reinterpret_cast<HDC>(wParam),
            ResolveStandaloneDarkTextColor(
                message == WM_CTLCOLORSTATIC
                    ? StandaloneDarkTextRole::InspectorLabel
                    : StandaloneDarkTextRole::Button,
                IsWindowEnabled(control) != FALSE, statusError));
        SetBkMode(reinterpret_cast<HDC>(wParam), TRANSPARENT);
        SetBkColor(reinterpret_cast<HDC>(wParam),Panel);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam),Panel);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetTextColor(reinterpret_cast<HDC>(wParam),
            ResolveStandaloneDarkTextColor(
                message == WM_CTLCOLOREDIT ? StandaloneDarkTextRole::Edit :
                    StandaloneDarkTextRole::ComboItem,
                IsWindowEnabled(reinterpret_cast<HWND>(lParam)) != FALSE));
        SetBkColor(reinterpret_cast<HDC>(wParam),Input);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam),Input);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(lParam)->ptMinTrackSize={Scale(900),Scale(Scientific3D::ModelPage()?645:560)};return 0;
    case WM_PAINT:Paint(window);return 0;
    case WM_CLOSE:
        if(!Standalone::CanChangeDataWorkspaceProject(g_dataWorkspace)){SwitchWorkspace(true);return 0;}
        if (ConfirmUnsavedChanges()) DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        AppearanceFade::stop(window);
        RemovePropW(window,L"BasicS.FadeId");RemovePropW(window,L"BasicS.FadeAction");
        Scientific3D::DisposeModel();
        Scientific3D::DisposeView();
        Scientific3D::ReleaseDevice();
        KillTimer(window,projectionTimer);
        previewProjection.reset();
        Board::Reset();
        mainPaintBuffer.Reset();
        KillTimer(window,1);
        KillTimer(window,2);
        KillTimer(window,3);
#if defined(_DEBUG) || defined(BASIC_S_PR98_T2_DIAGNOSTICS)
        ReportPerformanceProfile();
#endif
        CloseMatrixEditor();
        CloseCompositeEditor();
        CloseWorkflowWindow();
        CloseFunctionEditor();
        PostQuitMessage(0);
        return 0;
    default:return DefWindowProcW(window,message,wParam,lParam);
    }
    return DefWindowProcW(window,message,wParam,lParam);
}
}

#ifdef BASIC_S_NATIVE_PROBE
#include "../../docs/research/benchmarks/phase_g/native_probe.inl"
#include "../../docs/research/benchmarks/phase_g/responsiveness.inl"
#endif
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int showCommand)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.style=CS_HREDRAW|CS_VREDRAW|CS_DBLCLKS;
    wc.lpfnWndProc=WindowProcedure;wc.hInstance=instance;
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    wc.hbrBackground=nullptr;
    wc.lpszClassName=kWindowClass;
    if(!RegisterClassExW(&wc))return 1;
    WNDCLASSEXW curveClass{};curveClass.cbSize=sizeof(curveClass);
    curveClass.style=CS_HREDRAW|CS_VREDRAW;curveClass.lpfnWndProc=CurveProcedure;
    curveClass.hInstance=instance;curveClass.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32515));
    curveClass.hbrBackground=nullptr;
    curveClass.lpszClassName=kCurveClass;
    if(!RegisterClassExW(&curveClass))return 1;
    if(!Standalone::ParametricControls::RegisterAngleDialClass(instance))return 1;
    HWND window=CreateWindowExW(0,kWindowClass,GetString(UIStringKey::StandaloneTitle).data(),WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,1180,720,nullptr,nullptr,instance,nullptr);
    if(!window)return 2;
#if defined(_DEBUG) || defined(BASIC_S_PR98_T2_DIAGNOSTICS)
    BeginPerformanceProfileSession();
#endif
    ShowWindow(window,showCommand);UpdateWindow(window);
#ifdef BASIC_S_NATIVE_PROBE
    if(GetEnvironmentVariableW(L"BASIC_S_RESPONSIVENESS",nullptr,0))return ProbeResponsiveness(window);
    return NativeChartProbe(window);
#endif
    ACCEL accelerators[]{
        {FVIRTKEY | FCONTROL, 'N', IdProjectNew},
        {FVIRTKEY | FCONTROL, 'O', IdProjectOpen},
        {FVIRTKEY | FCONTROL | FSHIFT, 'S', IdProjectSaveAs},
        {FVIRTKEY | FCONTROL, 'S', IdProjectSave},
        {FVIRTKEY | FCONTROL, 'M', IdMindMap}};
    HACCEL acceleratorTable = CreateAcceleratorTableW(accelerators,
        static_cast<int>(std::size(accelerators)));
    MSG message{};while(GetMessageW(&message,nullptr,0,0)>0)
    {
        // WM_TIMER is low priority. Retire stale frames even during input/paint bursts.
        if(AppearanceFade::layer&&(GetTickCount64()-AppearanceFade::start>=195||
            message.message==WM_LBUTTONDOWN||message.message==WM_KEYDOWN))
            AppearanceFade::stop(window);
        if(AssistantPane::panel&&IsChild(AssistantPane::panel,message.hwnd)){
            if(!IsDialogMessageW(AssistantPane::panel,&message)){TranslateMessage(&message);DispatchMessageW(&message);}
            continue;
        }
        if(ResearchNav::handle(message,window))continue;
        if(auto scene=flowPage?flowPage:Scientific3D::ModelPage()?Scientific3D::ModelPage():Scientific3D::Mounted();scene&&(scene==message.hwnd||IsChild(scene,message.hwnd))){
            if((flowPage&&message.message==WM_KEYDOWN&&message.wParam!=VK_TAB)||!IsDialogMessageW(scene,&message)){
                TranslateMessage(&message);DispatchMessageW(&message);
            }
            continue;
        }
        if(message.message==WM_KEYDOWN&&message.wParam==VK_F8&&!(message.lParam&(1LL<<30))){
            SendMessageW(window,WM_COMMAND,40979,0);continue;
        }
        if(g_statsMode && IsDialogMessageW(g_statsWorkspace,&message))continue;
        if(Standalone::TranslateDataWorkspaceMessage(message))continue;
        bool handledHistory = false;
        if (message.message == WM_KEYDOWN &&
            (GetKeyState(VK_CONTROL) & 0x8000) != 0 &&
            (message.wParam == 'Z' || message.wParam == 'Y'))
        {
            const HWND focus = GetFocus();
            wchar_t kind[32]{};
            if (focus) GetClassNameW(focus, kind, static_cast<int>(std::size(kind)));
            const bool mainContext = focus == window || (focus && IsChild(window, focus));
            const bool nativeText = _wcsicmp(kind, L"Edit") == 0 ||
                _wcsicmp(kind, L"RichEdit20W") == 0 ||
                _wcsicmp(kind, L"RICHEDIT50W") == 0;
            if (mainContext && !nativeText)
            {
                SendMessageW(window, WM_COMMAND,
                    message.wParam == 'Z' ? IdEditUndo : IdEditRedo, 0);
                handledHistory = true;
            }
        }
        const bool handledMindMap=!handledHistory&&
            Standalone::TranslateMindMapMessage(message);
        if (!handledHistory&&!handledMindMap&&(!acceleratorTable || !TranslateAcceleratorW(window, acceleratorTable,
        &message)) && !IsDialogMessageW(window,&message))
        {TranslateMessage(&message);DispatchMessageW(&message);}}
    shellMenuStyle.clear();
    if (acceleratorTable) DestroyAcceleratorTable(acceleratorTable);
    return static_cast<int>(message.wParam);
}

bool Standalone::AddWorkflowStudy(const Application::DatasetRecord& record,
    StudyAction action,const std::string& time,const std::string& response,bool liveBinding)
{
    using namespace Workflow;
    const auto* live=g_app.session.Datasets().Resolve(record.id);
    if(!live||live->revision!=record.revision||live->dataset.rows.size()>(action==StudyAction::Grid?32000u:131072u)||
       !liveBinding&&
       live->dataset.rows.size()>1000000/(std::max)(size_t{1},live->dataset.columns.size()))return false;
    auto& model=g_app.workflow.Model();
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    const auto method=action==StudyAction::Derivative?ResearchOperation::Derivative:
        action==StudyAction::Integral?ResearchOperation::Integral:
        action==StudyAction::Agreement?ResearchOperation::Agreement:
        action==StudyAction::Spectrum?ResearchOperation::Spectrum:
        action==StudyAction::Compare?ResearchOperation::Compare:
        action==StudyAction::Grid?ResearchOperation::Grid:ResearchOperation::Fit;
    const bool added=g_app.workflow.History().Execute(liveBinding?"Add live study":"Add fixed research snapshot",[&]{
        auto d=live->dataset;
        d.schemaVersion=DataModel::kTypedDatasetSchemaVersion;
        d.origin=DataModel::DatasetOrigin::Derived;
        d.sourceId="workflow.fixed."+live->id.value+"@"+std::to_string(live->revision);
        d.lineage.push_back({live->id.value,"Workflow.Fixed.v1@"+std::to_string(live->revision)});
        const auto start=model.AvailableInsertionPosition(WorkflowNodeFactoryKind::Data,{40,80});
        const auto input=model.CreateDatasetNode(d,start);
        if(!input)return false;
        if(liveBinding){
            auto* resource=model.InstanceStore().FindDataForNode(*input);
            if(!resource||model.InstanceStore().BindRegisteredDataset(resource->resourceId,live->id)!=InstanceStateError::None)return false;
        }
        constexpr auto kind=WorkflowNodeFactoryKind::DatasetTransformation;
        const auto node=model.CreateNode(kind,model.AvailableInsertionPosition(kind,{start.x+320,start.y}));
        const char* label=action==StudyAction::Derivative?(zh?"數值微分":"Derivative"):
            action==StudyAction::Integral?(zh?"累積積分":"Integral"):
            action==StudyAction::Agreement?(zh?"配對差":"Paired difference"):
            action==StudyAction::Spectrum?(zh?"頻譜":"Spectrum"):
            action==StudyAction::Compare?(zh?"線性與指數比較":"Compare models"):
            action==StudyAction::Grid?(zh?"局部 RMSE 掃描":"Local RMSE grid"):(zh?"指數配適":"Exponential fit");
        return node&&model.ConfigureResearch(*node,{method,time,response})&&
            model.BeginConnectionDrag(*input,kDataDatasetOutputPortId)&&
            model.CompleteConnectionDrag(*node,kDatasetTransformInputPortId).IsValid()&&
            model.Runtime().SetNodeName(*input,liveBinding?std::string(zh?"即時來源 · ":"Live · ")+live->id.value:std::string(zh?"固定快照 v":"Snapshot v")+std::to_string(live->revision))&&
            model.Runtime().SetNodeName(*node,label)&&model.Session().SetActiveNode(*node).IsSuccess();
    });
    if(added){
        MarkDocumentDirty();
        PostMessageW(g_app.window,WM_COMMAND,IdShellWorkflow,0);
    }
    return added;
}
