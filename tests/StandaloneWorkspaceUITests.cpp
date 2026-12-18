#include "Workflow/WorkspaceAppearance.h"
#include "Chart.h"
#include "EditorStateChartBuilder.h"
#include "DatasetInspection.h"
#include "MultiSeriesChart.h"
#include "Standalone/StandaloneAnimationCurveUI.h"
#include "Standalone/StandaloneDataOperationsDialog.h"
#include "Standalone/StandaloneDataPipelineDialog.h"
#include "Standalone/StandaloneDatasetChartUI.h"
#include "Standalone/StandaloneWorkspaceUI.h"
#include "Standalone/MindMapWindow.h"
#include "Standalone/UIMotion.h"
#include "Workflow/WorkflowControlLayout.h"
#include "Workflow/WorkflowCanvasPresentation.h"
#include "Workflow/WorkflowWin32Layout.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#ifdef _MSC_VER
#include <crtdbg.h>
#endif
#include <cmath>
#include <set>
#include <string>
#include <vector>

#include <commctrl.h>

namespace
{
RECT ChildRect(HWND child, HWND parent)
{
    RECT rectangle{};
    GetWindowRect(child, &rectangle);
    MapWindowPoints(nullptr, parent,
        reinterpret_cast<POINT*>(&rectangle), 2);
    return rectangle;
}
}

int main()
{
#ifdef _MSC_VER
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
    static_assert(Standalone::kMindMapToolbarDefinitionCount==25); // 17 retained + eight rail/header commands
    using PipelineStage = DataModel::DatasetPipelineStageKind;
    using PipelineTarget = StandaloneDataPipelineUI::EditorTarget;
    static_assert(StandaloneDataPipelineUI::NavigationFor(
        PipelineStage::Original).target == PipelineTarget::DatasetImport);
    static_assert(StandaloneDataPipelineUI::NavigationFor(
        PipelineStage::Derived).operationsPage ==
        StandaloneDataOperationsUI::Page::Derived);
    static_assert(StandaloneDataPipelineUI::NavigationFor(
        PipelineStage::Filtered).operationsPage ==
        StandaloneDataOperationsUI::Page::Filtering);
    static_assert(StandaloneDataPipelineUI::NavigationFor(
        PipelineStage::GroupedAggregated).operationsPage ==
        StandaloneDataOperationsUI::Page::Grouping);
    static_assert(StandaloneDataPipelineUI::NavigationFor(
        PipelineStage::ChartMapping).target == PipelineTarget::DatasetChart);
    static_assert(StandaloneDataPipelineUI::IsTabularExportStage(
        PipelineStage::GroupedAggregated));
    static_assert(!StandaloneDataPipelineUI::IsTabularExportStage(
        PipelineStage::ChartMapping));
    std::vector<DataModel::DatasetOperationSpecification> operations{{
        "operation.stable", DataModel::DerivedColumnOperationKind::AddConstant,
        {"sales"}, 1.0, DataModel::MissingValuePolicy::Exclude,
        "column.stable", "Adjusted Sales", std::nullopt}};
    auto replacement = operations.front();
    replacement.operationId = "temporary.operation";
    replacement.outputColumnId = "temporary.column";
    replacement.constant = 2.0;
    assert(StandaloneDataOperationsUI::ReplaceOperationPreservingIdentity(
        operations, 0, replacement));
    assert(operations[0].operationId == "operation.stable" &&
        operations[0].outputColumnId == "column.stable" &&
        operations[0].constant == 2.0);
    assert(!StandaloneDataOperationsUI::ReplaceOperationPreservingIdentity(
        operations, 1, replacement));
    using Workflow::WorkspaceUI::DisabledText;
    using Workflow::WorkspaceUI::Error;
    using Workflow::WorkspaceUI::Text;
    AxisPresentationStyle legendStyle;
    legendStyle.followAxisColorForLabels = true;
    assert(ResolveMultiSeriesLegendTextColor(Colors::White, legendStyle) ==
        0x00181818u);
    assert(ResolveMultiSeriesLegendTextColor(Colors::Black, legendStyle) ==
        0x00FFFFFFu);
    legendStyle.followAxisColorForLabels = false;
    legendStyle.labelColor = 0x00123456u;
    assert(ResolveMultiSeriesLegendTextColor(Colors::White, legendStyle) ==
        0x00123456u);

    DataModel::TypedDataset inspection;
    inspection.sourceId = "inspection";
    inspection.columns = {{"value", "Value", DataModel::DatasetColumnRole::Value,
        DataModel::DatasetValueType::Numeric}};
    inspection.rows = {{1, {DataModel::DatasetCell::Finite(0.0)}},
        {2, {DataModel::DatasetCell::Missing()}}};
    const auto inspectionText = DataModel::FormatDatasetInspection(inspection);
    assert(inspectionText.find("Value [Number]") != std::string::npos);
    assert(inspectionText.find("\r\n0\r\n<missing>") != std::string::npos);
    for (const auto role : {StandaloneDarkTextRole::InspectorLabel,
             StandaloneDarkTextRole::Edit, StandaloneDarkTextRole::Button,
             StandaloneDarkTextRole::ComboItem,
             StandaloneDarkTextRole::AxisTitleColorControl})
    {
        assert(ResolveStandaloneDarkTextColor(role) == Text);
        assert(ResolveStandaloneDarkTextColor(role, false) == DisabledText);
        assert(ResolveStandaloneDarkTextColor(role, true, true) == Error);
    }
    assert(ShouldDisableSystemButtonTheme(true, false));
    assert(!ShouldDisableSystemButtonTheme(false, false));
    assert(!ShouldDisableSystemButtonTheme(true, true));

    // PR #101 UI refinement: tab navigation owns presentation only. It must
    // preserve the single shared candidate, and unavailable statistical
    // values must remain distinguishable from a valid numeric zero.
    static_assert(StandaloneDataOperationsUI::kPages.size() == 4);
    const auto englishTabs = StandaloneDataOperationsUI::TabLabels(
        UILanguage::English);
    const auto chineseTabs = StandaloneDataOperationsUI::TabLabels(
        UILanguage::TraditionalChinese);
    assert(std::wstring(englishTabs[0]) == L"Descriptive Statistics");
    assert(std::wstring(chineseTabs[0]) == L"\u6558\u8ff0\u7d71\u8a08");
    assert(std::wstring(chineseTabs[1]) == L"\u7be9\u9078");
    assert(std::wstring(chineseTabs[2]) == L"\u5206\u7d44\u8207\u5f59\u7e3d");
    assert(std::wstring(chineseTabs[3]) == L"\u884d\u751f\u6b04\u4f4d");
    for (const auto active : StandaloneDataOperationsUI::kPages)
    {
        std::size_t visible = 0;
        for (const auto page : StandaloneDataOperationsUI::kPages)
            visible += StandaloneDataOperationsUI::IsPageControlVisible(
                active, page) ? 1u : 0u;
        assert(visible == 1);
    }
    StandaloneDataOperationsUI::DialogModel dataOperationsModel;
    dataOperationsModel.candidate.operations.push_back({
        "derive.1", DataModel::DerivedColumnOperationKind::AddConstant,
        {"value"}, 1.0, DataModel::MissingValuePolicy::Exclude,
        "derived.1", "Derived value", std::nullopt});
    const auto preservedCandidate = dataOperationsModel.candidate;
    for (const auto page : StandaloneDataOperationsUI::kPages)
        dataOperationsModel.SelectPage(page);
    assert(dataOperationsModel.candidate == preservedCandidate);

    // PR #103 Dataset Chart settings use the same presentation-only tab
    // contract. Page navigation cannot become a second candidate authority.
    static_assert(StandaloneDatasetChartUI::kPages.size() == 4);
    const auto datasetEnglishTabs = StandaloneDatasetChartUI::TabLabels(
        UILanguage::English);
    const auto datasetChineseTabs = StandaloneDatasetChartUI::TabLabels(
        UILanguage::TraditionalChinese);
    assert(std::wstring(datasetEnglishTabs[0]) == L"Data Source & Mapping");
    assert(std::wstring(datasetEnglishTabs[3]) == L"Chart-Specific Options");
    assert(std::wstring(datasetChineseTabs[0]) ==
        L"\u8cc7\u6599\u4f86\u6e90\u8207\u5c0d\u61c9");
    assert(std::wstring(datasetChineseTabs[3]) ==
        L"\u5716\u8868\u7279\u5b9a\u9078\u9805");
    StandaloneDatasetChartUI::DialogModel datasetChartModel;
    datasetChartModel.candidate.mapping.yColumnId = "value";
    const auto preservedDatasetChartCandidate = datasetChartModel.candidate;
    for (const auto active : StandaloneDatasetChartUI::kPages)
    {
        datasetChartModel.SelectPage(active);
        std::size_t visible = 0;
        for (const auto owner : StandaloneDatasetChartUI::kPages)
            visible += StandaloneDatasetChartUI::IsPageControlVisible(
                active, owner) ? 1u : 0u;
        assert(visible == 1);
    }
    assert(datasetChartModel.candidate == preservedDatasetChartCandidate);

    using Source = DataModel::DatasetChartSource;
    constexpr auto originalPipeline =
        StandaloneDatasetChartUI::ActivePipelineStages(Source::Original);
    constexpr auto derivedPipeline =
        StandaloneDatasetChartUI::ActivePipelineStages(Source::Derived);
    constexpr auto filteredPipeline =
        StandaloneDatasetChartUI::ActivePipelineStages(Source::Filtered);
    constexpr auto groupedPipeline =
        StandaloneDatasetChartUI::ActivePipelineStages(
            Source::GroupedAggregated);
    static_assert(!originalPipeline.derived && !originalPipeline.filtered &&
        !originalPipeline.grouped);
    static_assert(derivedPipeline.derived && !derivedPipeline.filtered &&
        !derivedPipeline.grouped);
    static_assert(filteredPipeline.derived && filteredPipeline.filtered &&
        !filteredPipeline.grouped);
    static_assert(groupedPipeline.derived && groupedPipeline.filtered &&
        groupedPipeline.grouped);
    static_assert(StandaloneDatasetChartUI::CalculatePreviewColumnWidth(
        4, 96) == 88);
    static_assert(StandaloneDatasetChartUI::CalculatePreviewColumnWidth(
        100, 96) == 128);
    static_assert(StandaloneDatasetChartUI::CalculatePreviewColumnWidth(
        1000, 96) == 280);

    // PR #104: item data resolves to stable Column IDs instead of every
    // displayed choice accidentally resolving to dataset position zero.
    const std::vector<std::string> mappingColumnIds{
        "column.1", "column.2", "column.3", "column.4"};
    for (std::size_t index = 0; index < mappingColumnIds.size(); ++index)
    {
        const auto token = StandaloneDatasetChartUI::EncodeColumnChoiceToken(
            index);
        const auto resolved = StandaloneDatasetChartUI::ResolveColumnChoiceId(
            mappingColumnIds, token);
        assert(resolved && *resolved == mappingColumnIds[index]);
    }
    assert(!StandaloneDatasetChartUI::ResolveColumnChoiceId(
        mappingColumnIds, 0));
    assert(!StandaloneDatasetChartUI::ResolveColumnChoiceId(
        mappingColumnIds, 99));

    for (const int dpi : {96, 120, 144})
    {
        const auto scaled = [dpi](int value)
            { return Workflow::WorkspaceUI::Scale(value, dpi); };
        const int left = scaled(20), right = scaled(760);
        const int labelWidth = scaled(176), rowHeight = scaled(27);
        const int gap = scaled(8), dropdown = scaled(150);
        const auto comboGeometry =
            StandaloneDatasetChartUI::CalculateFieldRow(left, right,
                scaled(70), labelWidth, rowHeight, gap, dropdown, true);
        const auto editGeometry =
            StandaloneDatasetChartUI::CalculateFieldRow(left, right,
                comboGeometry.nextY, labelWidth, rowHeight, gap, dropdown,
                false);
        const auto nextGeometry =
            StandaloneDatasetChartUI::CalculateFieldRow(left, right,
                editGeometry.nextY, labelWidth, rowHeight, gap, dropdown,
                false);
        assert(comboGeometry.control.height == rowHeight + dropdown);
        assert(editGeometry.control.height == rowHeight);
        assert(comboGeometry.control.HasPositiveArea());
        assert(editGeometry.control.HasPositiveArea());
        assert(!StandaloneDatasetChartUI::Overlaps(
            editGeometry.control, nextGeometry.control));
        assert(nextGeometry.control.Right() <= right);
    }

    DataModel::DescriptiveStatisticsResult statistics;
    statistics.status = DataModel::StatisticalStatus::Ready;
    statistics.count = statistics.validCount = 1;
    statistics.sum = statistics.mean = statistics.median = 0.0;
    statistics.minimum = statistics.maximum = statistics.range = 0.0;
    statistics.populationVariance = 0.0;
    statistics.populationStandardDeviation = 0.0;
    statistics.quantiles = {0.0, 0.0, 0.0};
    const auto statisticsRows =
        StandaloneDataOperationsUI::BuildStatisticsValues(statistics);
    assert(statisticsRows.size() == 17);
    assert(statisticsRows[10].available && statisticsRows[10].value == L"0");
    assert(!statisticsRows[11].available &&
        statisticsRows[11].value == L"Unavailable");
    using DerivedKind = DataModel::DerivedColumnOperationKind;
    const auto constantFields =
        StandaloneDataOperationsUI::FieldsForDerivedOperation(
            DerivedKind::AddConstant);
    const auto binaryFields =
        StandaloneDataOperationsUI::FieldsForDerivedOperation(
            DerivedKind::AddColumns);
    const auto centeredFields =
        StandaloneDataOperationsUI::FieldsForDerivedOperation(
            DerivedKind::MeanCenter);
    assert(constantFields.constant && !constantFields.secondColumn);
    assert(!binaryFields.constant && binaryFields.secondColumn);
    assert(!centeredFields.constant && !centeredFields.secondColumn);
    for (const int dpi : {96, 120, 144})
    {
        const auto scaled = [dpi](int value)
            { return Workflow::WorkspaceUI::Scale(value, dpi); };
        for (const int pageWidth : {scaled(660), scaled(920)})
        {
            const int left = scaled(20);
            const int right = pageWidth - scaled(20);
            const int labelWidth = scaled(176);
            const int rowHeight = scaled(27);
            const int gap = scaled(8);
            const int dropdown = scaled(120);
            int y = scaled(70);
            const auto operation = StandaloneDataOperationsUI::CalculateFieldRow(
                left, right, y, labelWidth, rowHeight, gap, dropdown, true);
            y = operation.nextY;
            const auto first = StandaloneDataOperationsUI::CalculateFieldRow(
                left, right, y, labelWidth, rowHeight, gap, dropdown, true);
            y = first.nextY;
            const auto constant = StandaloneDataOperationsUI::CalculateFieldRow(
                left, right, y, labelWidth, rowHeight, gap, dropdown, false);
            y = constant.nextY;
            const auto outputName = StandaloneDataOperationsUI::CalculateFieldRow(
                left, right, y, labelWidth, rowHeight, gap, dropdown, false);
            const StandaloneDataOperationsUI::ControlRectangle addButton{
                left, outputName.nextY, right - left, scaled(29)};
            assert(operation.control.height == rowHeight + dropdown);
            assert(first.control.height == rowHeight + dropdown);
            assert(constant.control.height == rowHeight);
            assert(outputName.control.height == rowHeight);
            assert(constant.control.HasPositiveArea());
            assert(outputName.control.HasPositiveArea());
            assert(addButton.HasPositiveArea());
            assert(!StandaloneDataOperationsUI::Overlaps(
                constant.control, outputName.control));
            assert(!StandaloneDataOperationsUI::Overlaps(
                outputName.control, addButton));
        }
    }

    static_assert(kStandaloneChartChoices.size() == 14);
    std::set<std::pair<int, int>> identities;
    EditorState state;
    for (std::size_t index = 0; index < kStandaloneChartChoices.size(); ++index)
    {
        assert(!StandaloneChartChoiceLabel(kStandaloneChartChoices[index]).empty());
        assert(ApplyStandaloneChartChoice(state, index));
        assert(StandaloneChartChoiceIndex(state) == index);
        identities.emplace(state.chartType, state.polarStyle);
        auto built = BuildEditorStateChart(state, 800, 500);
        if (index < 10) assert(built.IsReady());
        else assert(!built.IsReady()); // exploratory charts require Dataset mapping
    }
    assert(identities.size() == kStandaloneChartChoices.size());
    assert(!ApplyStandaloneChartChoice(state, kStandaloneChartChoices.size()));
    assert(StandaloneComboDropHeight(kStandaloneChartChoices.size()) >=
        Workflow::kWorkflowComboMaximumVisibleRows *
            kStandaloneComboItemHeight);
    constexpr int closedComboHeight = 28;
    constexpr int comboItemHeight = 20;
    static_assert(Workflow::CalculateComboBoxWindowHeight(
        closedComboHeight, comboItemHeight, 2) > closedComboHeight);
    static_assert(Workflow::CalculateComboBoxWindowHeight(
        closedComboHeight, comboItemHeight, 8) >=
        closedComboHeight + comboItemHeight * 8);
    static_assert(Workflow::CalculateComboBoxWindowHeight(
        closedComboHeight, comboItemHeight, 20) ==
        Workflow::CalculateComboBoxWindowHeight(
            closedComboHeight, comboItemHeight, 8));
    static_assert(kStandaloneActiveRefreshIntervalMs > 0);
    static_assert(kStandaloneActiveRefreshIntervalMs < 16);
    // PR #113 hotfix: Dashboard availability changes require exactly one
    // Main Window layout commit when native Timeline visibility is stale.
    constexpr auto noDashboard = ResolveStandaloneDashboardChromeVisibility(
        false, false, false, false);
    static_assert(!noDashboard.showTimelineToggle &&
        !noDashboard.showTimelinePanel &&
        !noDashboard.requiresLayoutCommit);
    constexpr auto createdDashboard =
        ResolveStandaloneDashboardChromeVisibility(true, false, false, false);
    static_assert(createdDashboard.showTimelineToggle &&
        !createdDashboard.showTimelinePanel &&
        createdDashboard.requiresLayoutCommit);
    constexpr auto repeatedLayoutSelection =
        ResolveStandaloneDashboardChromeVisibility(true, false, true, false);
    static_assert(!repeatedLayoutSelection.requiresLayoutCommit);
    constexpr auto expandedTimeline =
        ResolveStandaloneDashboardChromeVisibility(true, true, true, false);
    static_assert(expandedTimeline.showTimelinePanel &&
        expandedTimeline.requiresLayoutCommit);
    constexpr auto removedDashboard =
        ResolveStandaloneDashboardChromeVisibility(false, true, true, true);
    static_assert(!removedDashboard.showTimelineToggle &&
        !removedDashboard.showTimelinePanel &&
        removedDashboard.requiresLayoutCommit);
    static_assert((Workflow::kHostedProjectionPresentationFlags &
        RDW_INVALIDATE) != 0);
    static_assert((Workflow::kHostedProjectionPresentationFlags &
        RDW_ERASE) != 0);
    static_assert((Workflow::kHostedProjectionPresentationFlags &
        RDW_ALLCHILDREN) != 0);
    static_assert((Workflow::kHostedProjectionPresentationFlags &
        RDW_NOERASE) == 0);

    // A failed native DeferWindowPos batch must replay the entire final
    // placement snapshot. The invalid middle HWND deliberately breaks the
    // batch; both valid controls (including the already-deferred prefix) must
    // still reach their requested rectangles.
    const wchar_t* layoutClass = L"BasicSLayoutTransactionTest";
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = DefWindowProcW;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = layoutClass;
    RegisterClassW(&windowClass);
    HWND parent = CreateWindowExW(0, layoutClass, L"", WS_OVERLAPPED,
        0, 0, 400, 300, nullptr, nullptr, windowClass.hInstance, nullptr);
    HWND first = CreateWindowExW(0, L"STATIC", L"", WS_CHILD,
        0, 0, 10, 10, parent, nullptr, windowClass.hInstance, nullptr);
    HWND second = CreateWindowExW(0, L"STATIC", L"", WS_CHILD,
        0, 0, 10, 10, parent, nullptr, windowClass.hInstance, nullptr);
    HWND explicitlyVisible = CreateWindowExW(0, L"STATIC", L"",
        WS_CHILD | WS_VISIBLE, 23, 29, 97, 25, parent, nullptr,
        windowClass.hInstance, nullptr);
    assert(parent && first && second && explicitlyVisible);
    // Regression: IsWindowVisible includes the hidden top-level parent and is
    // false here even though this child will appear when the parent is shown.
    // Main Editor page reconciliation must inspect the child's own style.
    assert(IsWindowVisible(explicitlyVisible) == FALSE);
    assert(Workflow::HasExplicitVisibleStyle(explicitlyVisible));
    const RECT explicitRect = ChildRect(explicitlyVisible, parent);
    assert(explicitRect.left == 23 && explicitRect.top == 29 &&
        explicitRect.right - explicitRect.left == 97 &&
        explicitRect.bottom - explicitRect.top == 25);
    ShowWindow(explicitlyVisible, SW_HIDE);
    assert(!Workflow::HasExplicitVisibleStyle(explicitlyVisible));
    INITCOMMONCONTROLSEX commonControls{sizeof(commonControls), ICC_TAB_CLASSES|ICC_LISTVIEW_CLASSES};
    assert(InitCommonControlsEx(&commonControls));
    HWND unicodeTab = CreateWindowExW(0, WC_TABCONTROLW, L"", WS_CHILD,
        0, 0, 300, 100, parent, nullptr, windowClass.hInstance, nullptr);
    assert(unicodeTab);
    for (int index = 0; index < 4; ++index)
    {
        TCITEMW item{TCIF_TEXT};
        item.pszText = const_cast<wchar_t*>(chineseTabs[index]);
        assert(SendMessageW(unicodeTab, TCM_INSERTITEMW, index,
            reinterpret_cast<LPARAM>(&item)) == index);
        wchar_t buffer[64]{};
        TCITEMW readback{TCIF_TEXT};
        readback.pszText = buffer;
        readback.cchTextMax = static_cast<int>(std::size(buffer));
        assert(SendMessageW(unicodeTab, TCM_GETITEMW, index,
            reinterpret_cast<LPARAM>(&readback)) != FALSE);
        assert(std::wstring(buffer) == chineseTabs[index]);
    }
    // Explicit wide column messages must retain both full English and CJK names,
    // even when this translation unit is built without UNICODE.
    HWND typedGrid=CreateWindowExW(0,WC_LISTVIEWW,L"",WS_CHILD|LVS_REPORT,
        0,0,400,100,parent,nullptr,windowClass.hInstance,nullptr);
    assert(typedGrid);
    const wchar_t* columnNames[]={L"Row identifier",L"\u8cc7\u6599\u6b04\u4f4d Int64"};
    for(int i=0;i<2;++i) {
        LVCOLUMNW column{};column.mask=LVCF_TEXT|LVCF_WIDTH;column.cx=100;column.pszText=const_cast<wchar_t*>(columnNames[i]);
        assert(SendMessageW(typedGrid,LVM_INSERTCOLUMNW,i,reinterpret_cast<LPARAM>(&column))==i);
        wchar_t name[128]{};HDITEMW read{};read.mask=HDI_TEXT;read.pszText=name;read.cchTextMax=128;
        assert(SendMessageW(ListView_GetHeader(typedGrid),HDM_GETITEMW,i,reinterpret_cast<LPARAM>(&read)));
        assert(std::wstring(name)==columnNames[i]);
    }
    Workflow::WorkspaceUI::Native::ApplyControl(typedGrid);
    HWND header=ListView_GetHeader(typedGrid);
    SetWindowPos(header,nullptr,0,0,400,30,SWP_NOZORDER|SWP_NOACTIVATE);
    HDC surface=CreateCompatibleDC(nullptr);BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=400;info.bmiHeader.biHeight=-30;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
    void* pixels=nullptr;HBITMAP bitmap=CreateDIBSection(surface,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
    assert(bitmap);auto oldBitmap=SelectObject(surface,bitmap);
    // Exercise the actual Header subclass, including native painting after the last item.
    PatBlt(surface,0,0,400,30,WHITENESS);
    SendMessageW(header,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface),PRF_CLIENT|PRF_ERASEBKGND);
    assert(GetPixel(surface,350,10)==Workflow::WorkspaceUI::Current::Header);
    for(const auto theme:{Workflow::WorkspaceUI::ThemeMode::Light,Workflow::WorkspaceUI::ThemeMode::Dark}) {
        Workflow::WorkspaceUI::Current::SetTheme(theme);
        Workflow::WorkspaceUI::Native::ApplyControl(typedGrid);
        SetWindowPos(header,nullptr,0,0,300,30,SWP_NOZORDER|SWP_NOACTIVATE);
        PatBlt(surface,0,0,400,30,WHITENESS);
        SendMessageW(header,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface),PRF_CLIENT|PRF_ERASEBKGND);
        assert(GetPixel(surface,290,10)==Workflow::WorkspaceUI::Current::Header);
    }
    SetWindowPos(header,nullptr,0,0,400,30,SWP_NOZORDER|SWP_NOACTIVATE);
    ListView_DeleteColumn(typedGrid,1);ListView_DeleteColumn(typedGrid,0);
    PatBlt(surface,0,0,400,30,WHITENESS);
    SendMessageW(header,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(surface),PRF_CLIENT|PRF_ERASEBKGND);
    assert(GetPixel(surface,10,10)==Workflow::WorkspaceUI::Current::Header);
    assert(GetPixel(surface,390,10)==Workflow::WorkspaceUI::Current::Header);
    SelectObject(surface,oldBitmap);DeleteObject(bitmap);DeleteDC(surface);
    Workflow::WindowLayoutTransaction failedBatch(3);
    failedBatch.Move(first, 11, 17, 101, 27);
    failedBatch.Move(reinterpret_cast<HWND>(static_cast<INT_PTR>(1)),
        0, 0, 1, 1);
    failedBatch.Move(second, 37, 59, 113, 31);
    const auto fallback = failedBatch.Commit();
    const RECT firstRect = ChildRect(first, parent);
    const RECT secondRect = ChildRect(second, parent);
    assert(!fallback.deferCommitted && fallback.fallbackApplied);
    assert(firstRect.left == 11 && firstRect.top == 17 &&
        firstRect.right - firstRect.left == 101 &&
        firstRect.bottom - firstRect.top == 27);
    assert(secondRect.left == 37 && secondRect.top == 59 &&
        secondRect.right - secondRect.left == 113 &&
        secondRect.bottom - secondRect.top == 31);

    Workflow::WindowLayoutTransaction latestWins(2);
    latestWins.Move(first, 1, 2, 30, 40);
    latestWins.Move(first, 51, 52, 130, 140);
    const auto latestCommit = latestWins.Commit();
    const RECT latestRect = ChildRect(first, parent);
    assert(latestCommit.Succeeded());
    assert(latestRect.left == 51 && latestRect.top == 52 &&
        latestRect.right - latestRect.left == 130 &&
        latestRect.bottom - latestRect.top == 140);
    DestroyWindow(parent);
    UnregisterClassW(layoutClass, windowClass.hInstance);

    for (const int scale : {100, 150})
    {
        const auto layout = CalculateStandaloneDataPageLayout(
            {900, 0, 1180, 650}, scale);
        assert(layout.label.Width() > 0 && layout.label.Height() > 0);
        assert(layout.editor.Width() > 0 && layout.editor.Height() >= 80);
        assert(layout.label.bottom <= layout.editor.top);
        assert(layout.editor.bottom < layout.importButton.top);
        assert(layout.importButton.bottom < layout.workflowImportButton.top);
        assert(layout.workflowImportButton.bottom <= 650);
    }

    // Mind Map paint, hit testing, scrolling and native child layout consume
    // one bounded geometry snapshot at every supported DPI.
    for (const int dpi : {96, 120, 144, 192})
    {
        for (const int width : {720, 1024, 1600})
        {
            const auto closed = CalculateMindMapWorkspaceLayout(
                {0, 0, width, 700}, 52 * dpi / 96, 0.0, dpi);
            assert(closed.inspectorPanel.Width() == 0);
            assert(closed.canvasViewport.right == width);
            const auto open = CalculateMindMapWorkspaceLayout(
                {0, 0, width, 700}, 52 * dpi / 96, 1.0, dpi);
            assert(open.canvasViewport.right == open.inspectorPanel.left);
            assert(open.inspectorPanel.right == width);
            assert(open.canvasViewport.Width() >= 240 * dpi / 96 ||
                width < 240 * dpi / 96);
            assert(IsMindMapRectContained(open.inspectorContentViewport,
                open.inspectorPanel));
            const auto half = CalculateMindMapWorkspaceLayout(
                {0, 0, width, 700}, 52 * dpi / 96, 0.5, dpi);
            assert(half.inspectorPanel.Width() <= open.inspectorPanel.Width());
            assert(half.canvasViewport.right == half.inspectorPanel.left);
        }
    }

    Standalone::UIMotion::Value motion;
    motion.Start(0.0, 1.0, 1000.0, 200.0,
        Standalone::UIMotion::Easing::EaseOut,
        Standalone::UIMotion::Preference::Normal);
    assert(motion.Active() && motion.Sample(1000.0) == 0.0);
    const double midpoint = motion.Sample(1100.0);
    assert(midpoint > 0.5 && midpoint < 1.0);
    motion.Retarget(0.0, 1100.0, 200.0,
        Standalone::UIMotion::Easing::EaseInOut,
        Standalone::UIMotion::Preference::Normal);
    assert(motion.Active() && motion.Sample(1100.0) == midpoint);
    assert(motion.Sample(1300.0) == 0.0 && !motion.Active());
    motion.Start(0.0, 1.0, 0.0, 200.0,
        Standalone::UIMotion::Easing::EaseOut,
        Standalone::UIMotion::Preference::Disabled);
    assert(!motion.Active() && motion.Current() == 1.0);
    motion.Start(0.0, 1.0, 0.0, 200.0,
        Standalone::UIMotion::Easing::EaseOut,
        Standalone::UIMotion::Preference::Reduced);
    assert(!motion.Active() && motion.Current() == 1.0);
    motion.Start(0.0,1.0,0.0,200.0,Standalone::UIMotion::Easing::EaseOut,
        Standalone::UIMotion::Preference::Reduced,Standalone::UIMotion::Kind::Feedback);
    assert(motion.Active() && motion.Sample(80.0)==1.0 && !motion.Active());
    constexpr auto darkTokens=Workflow::WorkspaceUI::ResolveDesignTokens(
        Workflow::WorkspaceUI::ThemeMode::Dark);
    constexpr auto lightTokens=Workflow::WorkspaceUI::ResolveDesignTokens(
        Workflow::WorkspaceUI::ThemeMode::Light);
    static_assert(darkTokens.panelSurface==Workflow::WorkspaceUI::Panel);
    static_assert(darkTokens.primaryText!=lightTokens.primaryText);
    for(const auto theme:{Workflow::WorkspaceUI::ThemeMode::Dark,Workflow::WorkspaceUI::ThemeMode::Light}) {
        const auto& tokens=Workflow::WorkspaceUI::ResolveDesignTokens(theme);
        assert(Workflow::WorkspaceUI::ContrastRatio(tokens.primaryText,tokens.panelSurface)>=4.5);
        assert(Workflow::WorkspaceUI::ContrastRatio(tokens.secondaryText,tokens.panelSurface)>=4.5);
        assert(Workflow::WorkspaceUI::ContrastRatio(tokens.onAccent,tokens.accent)>=4.5);
        assert(Workflow::WorkspaceUI::ContrastRatio(tokens.controlBorder,tokens.inputSurface)>=3.0);
        Workflow::WorkspaceUI::Current::SetTheme(theme);
        assert(ResolveStandaloneDarkTextColor(StandaloneDarkTextRole::Edit)==tokens.primaryText);
    }
    Workflow::WorkspaceUI::Current::SetTheme(Workflow::WorkspaceUI::ThemeMode::Dark);
    for(const auto density:{Workflow::WorkspaceUI::Density::Comfortable,Workflow::WorkspaceUI::Density::Compact}) {
        const auto metrics=Workflow::WorkspaceUI::ResolveMetrics(density);
        for(const int dpi:{96,120,144,192}) {
            assert(Workflow::WorkspaceUI::Scale(metrics.controlHeight,dpi)>=Workflow::WorkspaceUI::Scale(28,dpi));
            assert(Workflow::WorkspaceUI::Scale(metrics.rowHeight,dpi)>=Workflow::WorkspaceUI::Scale(28,dpi));
        }
    }
    static_assert(Workflow::WorkspaceUI::Metrics.controlHeight>
        Workflow::WorkspaceUI::Metrics.iconSize);
    assert(Workflow::WorkspaceUI::ContrastRatio(
        darkTokens.primaryText,darkTokens.panelSurface)>=4.5);
    assert(Workflow::WorkspaceUI::ContrastRatio(
        darkTokens.secondaryText,darkTokens.panelSurface)>=4.5);
    assert(Workflow::WorkspaceUI::ContrastRatio(
        darkTokens.accent,darkTokens.windowBackground)>=3.0);
    static_assert(Standalone::UIMotion::PanelPreset.durationMilliseconds>=250.0);
    static_assert(Standalone::UIMotion::SectionPreset.durationMilliseconds>=220.0);

    // PR #116: fixed header + scrollable content + fixed status/footer must
    // remain ordered at intermediate sizes and supported DPI scales.
    for (const int scale : {100, 125, 150, 200})
    {
        for (const auto [width, height] : {
                std::pair{900, 560}, std::pair{1040, 640},
                std::pair{1180, 720}, std::pair{1460, 880}})
        {
            const double dpi = static_cast<double>(scale) / 100.0;
            const auto window = Workflow::CalculateWorkflowWindowLayout(
                width * scale / 100, height * scale / 100, dpi, 1);
            const StandaloneRect inspector{window.right.left, window.right.top,
                window.right.right, window.right.bottom};
            const StandaloneRect footer{window.lowerAction.left,
                window.lowerAction.top, window.lowerAction.right,
                window.lowerAction.bottom};
            const auto chrome = CalculateStandaloneInspectorChromeLayout(
                inspector, footer, scale);
            assert(chrome.header.bottom <= chrome.contentViewport.top);
            assert(chrome.contentViewport.bottom <= chrome.status.top);
            assert(chrome.status.bottom <= chrome.footer.top);
            assert(chrome.footer.bottom <= inspector.bottom);
            assert(chrome.contentViewport.Width() > 0);
            const int contentTop = inspector.top + 54 * scale / 100;
            const auto scrolling = ResolveStandaloneInspectorScroll(contentTop,
                contentTop + 720 * scale / 100, chrome.contentViewport,
                100000);
            assert(scrolling.position == scrolling.maximum);
            const int expectedMaximum = (std::max)(
                720 * scale / 100 - chrome.contentViewport.Height(), 0);
            assert(scrolling.maximum == expectedMaximum);
            assert(scrolling.visible == (expectedMaximum > 0));
            const StandaloneRect contained{chrome.contentViewport.left,
                chrome.contentViewport.top, chrome.contentViewport.right,
                chrome.contentViewport.bottom};
            assert(IsFullyInside(contained, chrome.contentViewport));
            const StandaloneRect footerOverlap{contained.left,
                chrome.status.top, contained.right, chrome.status.bottom};
            assert(!IsFullyInside(footerOverlap, chrome.contentViewport));
        }
    }

    auto curve = DefaultAnimationCurve();
    assert(SetStandaloneCurveHandle(curve,
        StandaloneCurveHandle::FirstOutgoing, .2f, .8f));
    assert(SetStandaloneCurveHandle(curve,
        StandaloneCurveHandle::LastIncoming, .8f, .2f));
    assert(IsValidAnimationCurve(curve));
    assert(EvaluateAnimationCurve(curve, 0.0f) == 0.0f);
    assert(EvaluateAnimationCurve(curve, 1.0f) == 1.0f);
    const float middle = EvaluateAnimationCurve(curve, .5f);
    assert(std::isfinite(middle) && middle >= 0.0f && middle <= 1.0f);
    state.animationEnabled = 1;
    state.chartType = static_cast<int>(ChartType::Bar);
    state.animationMode = 5;
    state.animationProgress = 50;
    state.animationEasing = 0;
    state.animationCurve = curve;
    const auto animated = BuildEditorStateChart(state, 800, 500);
    assert(animated.IsReady());
    assert(std::fabs(animated.renderState.progress - middle) < 1.0e-4f);
    // High-frequency curve interaction updates the shared RenderState without
    // requiring a second Chart assembly authority.
    const auto renderOnly = BuildEditorStateRenderState(state);
    assert(std::fabs(renderOnly.progress - animated.renderState.progress) <
        1.0e-4f);
    assert(SetStandaloneCurveHandle(curve,
        StandaloneCurveHandle::FirstOutgoing, -10.0f, 10.0f));
    assert(IsValidAnimationCurve(curve));

    SetUILanguage(UILanguage::TraditionalChinese);
    assert(GetString(UIStringKey::StandaloneTitle) == L"Basic_S \u7368\u7acb\u7248");
    constexpr std::array mindMapTraditionalChinese{
        L"\u5fc3\u667a\u5716",L"Basic_S - \u5fc3\u667a\u5716",L"\u65b0\u589e\u6839\u7bc0\u9ede",L"\u65b0\u589e\u5b50\u7bc0\u9ede",
        L"\u65b0\u589e\u540c\u5c64\u7bc0\u9ede",L"\u91cd\u65b0\u547d\u540d",L"\u522a\u9664\u5206\u652f",L"\u6536\u5408",L"\u5c55\u958b",
        L"\u81ea\u52d5\u6392\u7248",L"\u7e2e\u653e\u81f3\u5168\u90e8\u5167\u5bb9",L"\u653e\u5927",L"\u7e2e\u5c0f",L"\u5fa9\u539f",L"\u91cd\u505a",
        L"\u65b0\u4e3b\u984c",L"\u8981\u522a\u9664\u9078\u53d6\u7684\u7bc0\u9ede\u53ca\u6240\u6709\u5f8c\u4ee3\u55ce\uff1f",
        L"\u7121\u6cd5\u5b8c\u6210\u5fc3\u667a\u5716\u64cd\u4f5c\u3002"};
    for(std::size_t index=0;index<mindMapTraditionalChinese.size();++index)
        assert(GetString(static_cast<UIStringKey>(
            static_cast<std::size_t>(UIStringKey::MindMap)+index))==
            mindMapTraditionalChinese[index]);
    assert(GetString(UIStringKey::MindMapDeleteConfirmation).find(
        L"\u6240\u6709\u5f8c\u4ee3")!=std::wstring_view::npos);
    assert(GetString(UIStringKey::DistributionDomainError) ==
        L"\u5206\u914d\u53c3\u6578\u8d85\u51fa\u6578\u5b78\u5b9a\u7fa9\u57df\u3002");
    assert(GetString(UIStringKey::ProbabilityRangeError) ==
        L"\u6a5f\u7387\u5fc5\u9808\u4ecb\u65bc 0 \u8207 1 \u4e4b\u9593\u3002");
    SetUILanguage(UILanguage::English);
    assert(GetString(UIStringKey::StandaloneTitle) == L"Basic_S Standalone");
    constexpr std::array mindMapEnglish{
        L"Mind Map",L"Basic_S - Mind Map",L"Add root",L"Add child",L"Add sibling",L"Rename",
        L"Delete subtree",L"Collapse",L"Expand",L"Auto layout",L"Fit to content",L"Zoom in",
        L"Zoom out",L"Undo",L"Redo",L"New topic",
        L"Delete the selected node and all descendants?",
        L"The Mind Map operation could not be completed."};
    for(std::size_t index=0;index<mindMapEnglish.size();++index)
        assert(GetString(static_cast<UIStringKey>(
            static_cast<std::size_t>(UIStringKey::MindMap)+index))==mindMapEnglish[index]);
    assert(GetString(UIStringKey::DistributionDomainError) ==
        L"Distribution parameters are outside their mathematical domain.");
}
