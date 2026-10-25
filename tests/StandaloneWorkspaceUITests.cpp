#include "Chart.h"
#include "EditorStateChartBuilder.h"
#include "DatasetInspection.h"
#include "MultiSeriesChart.h"
#include "Standalone/StandaloneAnimationCurveUI.h"
#include "Standalone/StandaloneDataOperationsDialog.h"
#include "Standalone/StandaloneDataPipelineDialog.h"
#include "Standalone/StandaloneDatasetChartUI.h"
#include "Standalone/StandaloneWorkspaceUI.h"
#include "Workflow/WorkflowControlLayout.h"
#include "Workflow/WorkflowWin32Layout.h"

#include <cassert>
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
    assert(parent && first && second);
    INITCOMMONCONTROLSEX commonControls{sizeof(commonControls), ICC_TAB_CLASSES};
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
    SetUILanguage(UILanguage::English);
    assert(GetString(UIStringKey::StandaloneTitle) == L"Basic_S Standalone");
}
