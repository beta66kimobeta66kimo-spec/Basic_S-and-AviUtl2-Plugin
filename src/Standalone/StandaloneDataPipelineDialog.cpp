#define WIN32_LEAN_AND_MEAN
#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/StandaloneDataPipelineDialog.h"
#include "Standalone/StandaloneDataOperationsDialog.h"
#include "Standalone/StandaloneDatasetChartDialog.h"
#include "Standalone/StandaloneImportDialog.h"

#include "DatasetPipelineInspection.h"
#include "DatasetPipelineWorkspace.h"
#include "DatasetInspection.h"
#include "UIStrings.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <commctrl.h>
#include <commdlg.h>
#include <uxtheme.h>

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace
{
constexpr wchar_t kClassName[] = L"BasicSStandaloneDataPipelineDialog";
enum : int { IdStages = 1, IdSummary, IdRoles, IdPreview, IdMeta,
    IdEditStage, IdOk, IdCancel, IdCompareA, IdCompareB, IdComparison,
    IdHistory, IdExport, IdStatus };
inline constexpr int IdOperations = IdEditStage;

const wchar_t* Tr(const wchar_t* en, const wchar_t* zh) noexcept
{ return GetUILanguage() == UILanguage::TraditionalChinese ? zh : en; }

std::wstring Wide(std::string_view text)
{
    if (text.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (size <= 0) return {};
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
        static_cast<int>(text.size()), result.data(), size);
    return result;
}

int Scale(HWND window, int value)
{ return Workflow::WorkspaceUI::Scale(value,
    static_cast<int>(GetDpiForWindow(window))); }

struct Session
{
    Application::EditorStateSession::DatasetChartState candidate;
    std::optional<Application::EditorStateSession::DatasetChartState> accepted;
    DataModel::DatasetPipelineInspection inspection;
    std::vector<DataModel::DatasetAnalysisOperationEntry> history;
    HWND window{}, stages{}, summary{}, roles{}, preview{}, meta{}, operations{},
        compareA{}, compareB{}, comparison{}, historyList{}, exportStage{},
        status{}, ok{}, cancel{};
    bool done = false;
};

Session* State(HWND window) noexcept
{ return reinterpret_cast<Session*>(GetWindowLongPtrW(window, GWLP_USERDATA)); }

HWND Add(HWND parent, const wchar_t* kind, const wchar_t* text, DWORD style,
    int id, DWORD extended = 0)
{
    HWND result = CreateWindowExW(extended, kind, text,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | style, 0, 0, 1, 1, parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    Workflow::WorkspaceUI::Native::ApplyControl(result);
    SetWindowTheme(result, Workflow::WorkspaceUI::Native::ThemeName(), nullptr);
    return result;
}

void AddColumn(HWND list, int index, const wchar_t* text, int width)
{
    LVCOLUMNW item{}; item.mask = LVCF_TEXT | LVCF_WIDTH;
    item.pszText = const_cast<wchar_t*>(text); item.cx = width;
    SendMessageW(list, LVM_INSERTCOLUMNW, index,
        reinterpret_cast<LPARAM>(&item));
}

void AddRow(HWND list, int row, const std::vector<std::wstring>& values)
{
    if (values.empty()) return;
    LVITEMW item{}; item.mask = LVIF_TEXT; item.iItem = row;
    item.pszText = const_cast<wchar_t*>(values.front().c_str());
    const int inserted = static_cast<int>(SendMessageW(list, LVM_INSERTITEMW,
        0, reinterpret_cast<LPARAM>(&item)));
    for (std::size_t column = 1; column < values.size(); ++column)
    {
        LVITEMW sub{}; sub.iSubItem = static_cast<int>(column);
        sub.pszText = const_cast<wchar_t*>(values[column].c_str());
        SendMessageW(list, LVM_SETITEMTEXTW, inserted,
            reinterpret_cast<LPARAM>(&sub));
    }
}

void ComboAdd(HWND combo, const wchar_t* text, LPARAM value)
{
    const auto index = SendMessageW(combo, CB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(text));
    if (index >= 0) SendMessageW(combo, CB_SETITEMDATA, index, value);
}

int ComboData(HWND combo, int fallback = 0)
{
    const auto selected = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (selected < 0) return fallback;
    const auto data = SendMessageW(combo, CB_GETITEMDATA, selected, 0);
    return data == CB_ERR ? fallback : static_cast<int>(data);
}

const wchar_t* StageName(DataModel::DatasetPipelineStageKind kind) noexcept
{
    using Kind = DataModel::DatasetPipelineStageKind;
    switch (kind)
    {
    case Kind::Original: return Tr(L"Original Dataset", L"原始資料集");
    case Kind::Derived: return Tr(L"Derived Columns", L"衍生欄位");
    case Kind::Filtered: return Tr(L"Filtered Result", L"篩選結果");
    case Kind::GroupedAggregated:
        return Tr(L"Grouped / Aggregated", L"分組／彙總");
    case Kind::ChartMapping: return Tr(L"Chart Mapping", L"圖表對應");
    }
    return L"?";
}

const wchar_t* StatusName(DataModel::DatasetPipelineStageStatus status) noexcept
{
    using Status = DataModel::DatasetPipelineStageStatus;
    switch (status)
    {
    case Status::Ready: return Tr(L"Ready", L"就緒");
    case Status::Inactive: return Tr(L"Inactive", L"未啟用");
    case Status::Invalid: return Tr(L"Invalid", L"無效");
    }
    return L"?";
}

std::wstring PhysicalType(DataModel::DatasetValueType type)
{
    using Type = DataModel::DatasetValueType;
    switch (type)
    {
    case Type::Numeric: return Tr(L"Number", L"數值");
    case Type::Categorical: return Tr(L"Category", L"類別");
    case Type::Ordinal: return Tr(L"Ordinal", L"序位");
    case Type::Temporal: return Tr(L"Time", L"時間");
    case Type::Textual: return Tr(L"Text", L"文字");
    }
    return L"?";
}

std::wstring AnalysisRoles(
    const std::vector<DataModel::DatasetAnalysisRole>& roles)
{
    std::wstring output;
    for (const auto role : roles)
    {
        if (!output.empty()) output += L", ";
        using Role = DataModel::DatasetAnalysisRole;
        switch (role)
        {
        case Role::Source: output += L"Source"; break;
        case Role::DerivedInput: output += L"Derived input"; break;
        case Role::DerivedOutput: output += L"Derived output"; break;
        case Role::FilterPredicate: output += L"Filter"; break;
        case Role::GroupDimension: output += L"Group dimension"; break;
        case Role::AggregateValue: output += L"Aggregate value"; break;
        case Role::AggregateOutput: output += L"Aggregate output"; break;
        }
    }
    return output.empty() ? L"-" : output;
}

std::wstring ChartRoles(
    const std::vector<DataModel::DatasetChartMappingRole>& roles)
{
    std::wstring output;
    for (const auto role : roles)
    {
        if (!output.empty()) output += L", ";
        using Role = DataModel::DatasetChartMappingRole;
        switch (role)
        {
        case Role::X: output += L"X"; break;
        case Role::Y: output += L"Primary Y"; break;
        case Role::Value: output += L"Additional Y"; break;
        case Role::Category: output += L"Category/X"; break;
        case Role::Group: output += L"Group"; break;
        case Role::Series: output += L"Series"; break;
        case Role::Time: output += L"Data-Time"; break;
        case Role::Label: output += L"Label"; break;
        case Role::Facet: output += L"Facet"; break;
        }
    }
    return output.empty() ? L"-" : output;
}

std::wstring CellText(const DataModel::DatasetCell& cell)
{
    using Status = DataModel::DatasetCellStatus;
    if (cell.status == Status::Missing) return L"<missing>";
    if (cell.status == Status::DoesNotExist) return L"<absent>";
    if (cell.status == Status::Undefined) return L"<undefined>";
    if (cell.status == Status::PositiveInfinity) return L"+inf";
    if (cell.status == Status::NegativeInfinity) return L"-inf";
    if (cell.status != Status::Finite) return L"<invalid>";
    using Payload = DataModel::DatasetCellPayloadKind;
    if (cell.payloadKind == Payload::Numeric)
    { std::wostringstream out; out << std::setprecision(12) << cell.value;
      return out.str(); }
    if (cell.payloadKind == Payload::Temporal)
        return std::to_wstring(cell.temporalValue);
    return Wide(cell.textValue);
}

std::wstring CellText(const DataModel::DatasetColumn& column,
    const DataModel::DatasetCell& cell)
{
    return Wide(DataModel::FormatDatasetCell(column, cell));
}

std::wstring Join(const std::vector<std::string>& values)
{
    std::wstring result;
    for (const auto& value : values)
    {
        if (!result.empty()) result += L", ";
        result += Wide(value);
    }
    return result.empty() ? L"-" : result;
}

std::wstring ReadableColumns(const Session& state,
    const std::vector<std::string>& values)
{
    std::wstring result;
    for (const auto& value : values)
    {
        if (!result.empty()) result += L", ";
        const auto found = std::find_if(state.inspection.columns.begin(),
            state.inspection.columns.end(), [&](const auto& column)
            { return column.columnId == value; });
        result += found == state.inspection.columns.end()
            ? Wide(value) : Wide(found->displayName);
    }
    return result.empty() ? L"-" : result;
}

void RefreshComparison(Session& state)
{
    const auto before = static_cast<DataModel::DatasetPipelineStageKind>(
        ComboData(state.compareA));
    const auto after = static_cast<DataModel::DatasetPipelineStageKind>(
        ComboData(state.compareB));
    const auto comparison = DataModel::CompareDatasetPipelineStages(
        state.candidate.dataset, state.candidate.filter,
        state.candidate.grouping, state.candidate.operations,
        state.candidate.mapping, before, after, 24);
    std::wostringstream output;
    output << StageName(before) << L" -> " << StageName(after);
    if (!comparison.IsReady())
    {
        output << L"\r\n" << Wide(comparison.diagnostic);
        SetWindowTextW(state.comparison, output.str().c_str());
        return;
    }
    output << L"\r\nRows: " << comparison.beforeRows << L" -> "
        << comparison.afterRows << L" (matched " << comparison.matchedRows
        << L", +" << comparison.addedRows << L", -"
        << comparison.removedRows << L")"
        << L"\r\nColumns: " << comparison.beforeColumns << L" -> "
        << comparison.afterColumns << L"; added: "
        << Join(comparison.addedColumnIds) << L"; removed: "
        << Join(comparison.removedColumnIds) << L"; shared: "
        << Join(comparison.sharedColumnIds);
    const auto appendGroups = [&](const wchar_t* label,
        const std::vector<DataModel::DatasetPipelineAggregateRowSummary>& rows)
    {
        for (const auto& row : rows)
        {
            output << L"\r\n" << label << Wide(row.groupIdentity) << L" ("
                << row.sourceObservationCount << Tr(L" observations; source rows: ",
                    L" \u7b46\u89c0\u6e2c\uff1b\u4f86\u6e90\u5217\uff1a");
            for (std::size_t index = 0; index < row.sourceRowIds.size(); ++index)
            {
                if (index) output << L", ";
                output << row.sourceRowIds[index];
            }
            output << L")";
        }
    };
    appendGroups(L"A: ", comparison.beforeAggregateRows);
    appendGroups(L"B: ", comparison.afterAggregateRows);
    if (comparison.aggregateRowsTruncated)
        output << L"\r\n" << Tr(L"Additional aggregate groups omitted.",
            L"\u5176\u4ed6\u5f59\u7e3d\u7fa4\u7d44\u5df2\u7701\u7565\u3002");
    if (comparison.oneToOneComparisonUnavailable)
        output << L"\r\n" << Wide(comparison.diagnostic);
    else
    {
        for (const auto& change : comparison.changedCells)
        {
            output << L"\r\n" << Wide(change.rowIdentity) << L" / "
                << Wide(change.columnId) << L": " << CellText(change.before)
                << L" -> " << CellText(change.after);
            if (change.numericDelta) output << L" (delta=" <<
                std::setprecision(12) << *change.numericDelta << L")";
        }
        if (comparison.changesTruncated)
            output << L"\r\n" << Tr(L"Additional changes omitted (bounded view).",
                L"\u5176\u4ed6\u8b8a\u66f4\u5df2\u7701\u7565\uff08\u6709\u754c\u6aa2\u8996\uff09\u3002");
    }
    SetWindowTextW(state.comparison, output.str().c_str());
}

void RefreshHistory(Session& state)
{
    state.history = DataModel::BuildDatasetAnalysisOperations(
        state.candidate.dataset, state.candidate.filter,
        state.candidate.grouping, state.candidate.operations,
        state.candidate.mapping);
    ListView_DeleteAllItems(state.historyList);
    for (std::size_t index = 0; index < state.history.size(); ++index)
    {
        const auto& item = state.history[index];
        AddRow(state.historyList, static_cast<int>(index), {
            std::to_wstring(item.executionOrder + 1), Wide(item.displayName),
            item.active ? Tr(L"Active", L"\u555f\u7528") :
                Tr(L"Configured / inactive", L"\u5df2\u8a2d\u5b9a\uff0f\u672a\u555f\u7528"),
            item.valid ? Tr(L"Valid", L"\u6709\u6548") :
                Tr(L"Invalid", L"\u7121\u6548"),
            ReadableColumns(state, item.inputColumnIds),
            ReadableColumns(state, item.outputColumnIds),
            Wide(item.parameters), Wide(item.diagnostic)});
    }
}

void RefreshStage(Session& state)
{
    int selected = static_cast<int>(SendMessageW(state.stages,
        LB_GETCURSEL, 0, 0));
    if (selected < 0 || static_cast<std::size_t>(selected) >=
            state.inspection.stages.size()) selected = 0;
    const auto& stage = state.inspection.stages[static_cast<std::size_t>(selected)];
    EnableWindow(state.exportStage,
        stage.status == DataModel::DatasetPipelineStageStatus::Ready &&
        StandaloneDataPipelineUI::IsTabularExportStage(stage.kind));
    std::wostringstream summary;
    summary << StageName(stage.kind) << L" — " << StatusName(stage.status)
        << (stage.selectedForChart ? Tr(L" (selected)", L"（圖表選用）") : L"")
        << L"\r\n" << stage.inputRowCount << L" × " << stage.inputColumnCount
        << L"  →  " << stage.outputRowCount << L" × "
        << stage.outputColumnCount;
    if (!stage.diagnostic.empty()) summary << L"\r\n" << Wide(stage.diagnostic);
    if (stage.kind == DataModel::DatasetPipelineStageKind::ChartMapping &&
        !state.inspection.mappingValidation.IsValid())
    {
        const auto& validation = state.inspection.mappingValidation;
        if (!validation.conflictingColumnDisplayName.empty())
            summary << L"\r\n" << Tr(L"Column: ", L"欄位：")
                << Wide(validation.conflictingColumnDisplayName) << L" ["
                << Wide(validation.conflictingColumnId) << L"]";
        if (!validation.resolutionHint.empty())
            summary << L"\r\n" << Tr(L"Resolve: ", L"解決方式：")
                << Wide(validation.resolutionHint);
    }
    SetWindowTextW(state.summary, summary.str().c_str());

    ListView_DeleteAllItems(state.preview);
    while (ListView_DeleteColumn(state.preview, 0)) {}
    AddColumn(state.preview, 0, Tr(L"Source / provenance",
        L"\u4f86\u6e90\uff0f\u6eaf\u6e90"), Scale(state.window, 155));
    for (std::size_t column = 0; column < stage.preview.columns.size(); ++column)
    {
        const auto& metadata = stage.preview.columns[column];
        auto name = Wide(metadata.displayName.empty() ? metadata.id :
            metadata.displayName);
        AddColumn(state.preview, static_cast<int>(column + 1), name.c_str(),
            Scale(state.window, 150));
    }
    for (std::size_t row = 0; row < stage.preview.rows.size(); ++row)
    {
        std::vector<std::wstring> cells;
        std::wstring provenance;
        const auto& previewRow = stage.preview.rows[row];
        if (!previewRow.groupIdentity.empty())
            provenance = Wide(previewRow.groupIdentity);
        else if (!previewRow.sourceRowIds.empty())
        {
            for (const auto id : previewRow.sourceRowIds)
            {
                if (!provenance.empty()) provenance += L", ";
                provenance += std::to_wstring(id);
            }
        }
        else provenance = std::to_wstring(previewRow.stableRowId);
        cells.push_back(std::move(provenance));
        for (std::size_t column = 0;
            column < stage.preview.columns.size(); ++column)
            cells.push_back(column < stage.preview.rows[row].cells.size()
                ? CellText(stage.preview.columns[column],
                    stage.preview.rows[row].cells[column])
                : L"<absent>");
        AddRow(state.preview, static_cast<int>(row), cells);
    }
    std::wostringstream meta;
    meta << Tr(L"Rows: ", L"列數：") << stage.preview.totalRowCount
        << Tr(L"   Columns: ", L"   欄數：")
        << stage.preview.totalColumnCount;
    if (stage.preview.rowsTruncated || stage.preview.columnsTruncated)
        meta << Tr(L"   Bounded preview", L"   有界預覽");
    SetWindowTextW(state.meta, meta.str().c_str());
}

void Refresh(Session& state)
{
    int selectedStage = static_cast<int>(SendMessageW(state.stages,
        LB_GETCURSEL, 0, 0));
    const int compareBefore = ComboData(state.compareA,
        static_cast<int>(DataModel::DatasetPipelineStageKind::Original));
    const int compareAfter = ComboData(state.compareB,
        static_cast<int>(DataModel::DatasetPipelineStageKind::ChartMapping));
    state.inspection = DataModel::InspectDatasetPipeline(state.candidate.dataset,
        state.candidate.filter, state.candidate.grouping,
        state.candidate.operations, state.candidate.mapping);
    SendMessageW(state.stages, LB_RESETCONTENT, 0, 0);
    for (const auto& stage : state.inspection.stages)
    {
        std::wstring label = stage.selectedForChart ? L"▶ " : L"  ";
        label += StageName(stage.kind); label += L"  [";
        label += StatusName(stage.status); label += L"]";
        SendMessageW(state.stages, LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(label.c_str()));
    }
    if (selectedStage < 0 || static_cast<std::size_t>(selectedStage) >=
            state.inspection.stages.size())
        selectedStage = static_cast<int>(state.inspection.stages.size() - 1);
    SendMessageW(state.stages, LB_SETCURSEL, selectedStage, 0);

    for (HWND combo : {state.compareA, state.compareB})
        SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    for (const auto& stage : state.inspection.stages)
    {
        if (stage.status != DataModel::DatasetPipelineStageStatus::Ready)
            continue;
        ComboAdd(state.compareA, StageName(stage.kind),
            static_cast<LPARAM>(stage.kind));
        ComboAdd(state.compareB, StageName(stage.kind),
            static_cast<LPARAM>(stage.kind));
    }
    const auto selectData = [](HWND combo, int value)
    {
        const int count = static_cast<int>(SendMessageW(combo, CB_GETCOUNT, 0, 0));
        for (int index = 0; index < count; ++index)
            if (static_cast<int>(SendMessageW(combo, CB_GETITEMDATA, index, 0)) == value)
            { SendMessageW(combo, CB_SETCURSEL, index, 0); return; }
        if (count) SendMessageW(combo, CB_SETCURSEL, 0, 0);
    };
    selectData(state.compareA, compareBefore);
    selectData(state.compareB, compareAfter);

    ListView_DeleteAllItems(state.roles);
    for (std::size_t row = 0; row < state.inspection.columns.size(); ++row)
    {
        const auto& column = state.inspection.columns[row];
        AddRow(state.roles, static_cast<int>(row), {Wide(column.displayName),
            Wide(column.columnId), PhysicalType(column.physicalType),
            AnalysisRoles(column.analysisRoles), ChartRoles(column.chartRoles)});
    }
    RefreshHistory(state);
    RefreshComparison(state);
    RefreshStage(state);
}

std::optional<DataModel::DatasetPipelineStageKind> SelectedStage(
    const Session& state)
{
    const int selected = static_cast<int>(SendMessageW(state.stages,
        LB_GETCURSEL, 0, 0));
    if (selected < 0 || static_cast<std::size_t>(selected) >=
            state.inspection.stages.size())
        return std::nullopt;
    return state.inspection.stages[static_cast<std::size_t>(selected)].kind;
}

void EditSelectedStage(Session& state)
{
    const auto stage = SelectedStage(state);
    if (!stage) return;
    const auto navigation = StandaloneDataPipelineUI::NavigationFor(*stage);
    std::optional<Application::EditorStateSession::DatasetChartState> edited;
    switch (navigation.target)
    {
    case StandaloneDataPipelineUI::EditorTarget::DatasetImport:
        if (const auto imported = ShowStandaloneImportDialog(state.window,
                StandaloneImportMode::MainDataset))
        {
            // Replace only the candidate Dataset authority. Existing typed
            // operation/mapping specifications retain their stable IDs and
            // are revalidated explicitly; this path never silently repairs
            // or commits them.
            state.candidate.dataset = imported->dataset;
            SetWindowTextW(state.status, Tr(
                L"Original Dataset candidate replaced; downstream specifications were retained for validation.",
                L"\u539f\u59cb Dataset \u5019\u9078\u5167\u5bb9\u5df2\u66ff\u63db\uff1b\u4e0b\u6e38\u898f\u683c\u4fdd\u7559\u4e26\u91cd\u65b0\u9a57\u8b49\u3002"));
            Refresh(state);
        }
        return;
    case StandaloneDataPipelineUI::EditorTarget::DataOperations:
        edited = ShowStandaloneDataOperationsDialog(state.window,
            state.candidate, navigation.operationsPage);
        break;
    case StandaloneDataPipelineUI::EditorTarget::DatasetChart:
        edited = ShowStandaloneDatasetChartDialog(state.window,
            state.candidate, 0, navigation.chartPage);
        break;
    }
    if (edited)
    {
        state.candidate = std::move(*edited);
        SetWindowTextW(state.status, Tr(
            L"Candidate updated. Main Apply is still required.",
            L"\u5019\u9078\u5167\u5bb9\u5df2\u66f4\u65b0\uff1b\u4ecd\u9700\u4e3b\u7de8\u8f2f\u5668\u300c\u5957\u7528\u300d\u3002"));
        Refresh(state);
    }
}

void ExportSelectedStage(Session& state)
{
    const auto stage = SelectedStage(state);
    if (!stage) return;
    if (!StandaloneDataPipelineUI::IsTabularExportStage(*stage))
    {
        SetWindowTextW(state.status, Tr(
            L"Chart Mapping is a presentation stage and cannot be exported as tabular data.",
            L"\u5716\u8868\u5c0d\u61c9\u662f\u5448\u73fe\u968e\u6bb5\uff0c\u7121\u6cd5\u532f\u51fa\u70ba\u8868\u683c\u8cc7\u6599\u3002"));
        return;
    }
    const auto resolved = DataModel::ResolveDatasetPipelineStage(
        state.candidate.dataset, state.candidate.filter,
        state.candidate.grouping, state.candidate.operations,
        state.candidate.mapping, *stage);
    if (!resolved.IsReady())
    {
        const auto message = Tr(L"Selected stage is not exportable: ",
            L"\u9078\u53d6\u968e\u6bb5\u7121\u6cd5\u532f\u51fa\uff1a") + Wide(resolved.diagnostic);
        SetWindowTextW(state.status, message.c_str());
        return;
    }
    wchar_t path[MAX_PATH] = L"dataset-stage.csv";
    constexpr wchar_t filter[] =
        L"CSV (UTF-8) (*.csv)\0*.csv\0TSV (UTF-8) (*.tsv)\0*.tsv\0\0";
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = state.window;
    dialog.lpstrFilter = filter;
    dialog.nFilterIndex = 1;
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrDefExt = L"csv";
    dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&dialog)) return;
    DataModel::DatasetDelimitedExportOptions options;
    options.format = dialog.nFilterIndex == 2
        ? DataModel::DatasetDelimitedFormat::Tsv
        : DataModel::DatasetDelimitedFormat::Csv;
    const auto result = DataModel::WriteDatasetDelimitedFile(
        resolved.dataset, options, std::filesystem::path(path), true);
    std::wostringstream status;
    if (result.IsSuccess())
        status << Tr(L"Exported candidate stage: ",
            L"\u5df2\u532f\u51fa\u5019\u9078\u968e\u6bb5\uff1a") << StageName(*stage)
            << L" (" << resolved.dataset.rows.size() << L" x "
            << resolved.dataset.columns.size() << L")";
    else
        status << Tr(L"Export failed: ", L"\u532f\u51fa\u5931\u6557\uff1a")
            << Wide(result.diagnostic);
    SetWindowTextW(state.status, status.str().c_str());
}

void Layout(Session& state)
{
    RECT client{}; GetClientRect(state.window, &client);
    const int margin = Scale(state.window, 12), gap = Scale(state.window, 8);
    const int buttonH = Scale(state.window, 29), buttonW = Scale(state.window, 128);
    const int bottom = client.bottom - margin - buttonH;
    const int leftW = (std::max)(Scale(state.window, 210),
        static_cast<int>(client.right / 4));
    const int leftHistoryY = margin + (bottom - margin - gap) / 2 + gap;
    MoveWindow(state.stages, margin, margin, leftW,
        leftHistoryY - margin - gap, TRUE);
    MoveWindow(state.historyList, margin, leftHistoryY, leftW,
        bottom - leftHistoryY - gap, TRUE);
    const int x = margin + leftW + gap, width = client.right - x - margin;
    const int summaryH = Scale(state.window, 66);
    MoveWindow(state.summary, x, margin, width, summaryH, TRUE);
    const int compareY = margin + summaryH + gap;
    const int comboH = Scale(state.window, 27);
    const int comboW = (width - gap) / 2;
    MoveWindow(state.compareA, x, compareY, comboW,
        comboH + Scale(state.window, 130), TRUE);
    MoveWindow(state.compareB, x + comboW + gap, compareY, comboW,
        comboH + Scale(state.window, 130), TRUE);
    const int comparisonY = compareY + comboH + gap;
    const int comparisonH = Scale(state.window, 96);
    MoveWindow(state.comparison, x, comparisonY, width, comparisonH, TRUE);
    const int rolesY = comparisonY + comparisonH + gap;
    const int rolesH = Scale(state.window, 105);
    MoveWindow(state.roles, x, rolesY, width, rolesH, TRUE);
    const int metaY = rolesY + rolesH + gap;
    MoveWindow(state.meta, x, metaY, width, Scale(state.window, 24), TRUE);
    const int previewY = metaY + Scale(state.window, 24);
    MoveWindow(state.preview, x, previewY, width,
        (std::max)(Scale(state.window, 80), bottom - previewY - gap), TRUE);
    MoveWindow(state.operations, margin, bottom, Scale(state.window, 180),
        buttonH, TRUE);
    MoveWindow(state.exportStage, margin + Scale(state.window, 180) + gap,
        bottom, Scale(state.window, 170), buttonH, TRUE);
    MoveWindow(state.status, margin + Scale(state.window, 350) + gap * 2,
        bottom, (std::max)(Scale(state.window, 80),
            static_cast<int>(client.right) - margin * 2 - buttonW * 2 -
                gap * 4 - Scale(state.window, 350)), buttonH, TRUE);
    MoveWindow(state.cancel, client.right - margin - buttonW, bottom,
        buttonW, buttonH, TRUE);
    MoveWindow(state.ok, client.right - margin - buttonW * 2 - gap, bottom,
        buttonW, buttonH, TRUE);
}

LRESULT CALLBACK Procedure(HWND window, UINT message, WPARAM wParam,
    LPARAM lParam)
{
    Session* state = State(window);
    switch (message)
    {
    case WM_CREATE:
    {
        state = static_cast<Session*>(
            reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
        state->window = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
        INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_LISTVIEW_CLASSES};
        InitCommonControlsEx(&controls);
        state->stages = Add(window, L"LISTBOX", L"",
            LBS_NOTIFY | WS_BORDER | WS_VSCROLL, IdStages, WS_EX_CLIENTEDGE);
        state->summary = Add(window, L"EDIT", L"",
            ES_MULTILINE | ES_READONLY | WS_BORDER, IdSummary,
            WS_EX_CLIENTEDGE);
        constexpr DWORD combo = CBS_DROPDOWNLIST | WS_VSCROLL;
        state->compareA = Add(window, WC_COMBOBOXW, L"", combo,
            IdCompareA, WS_EX_CLIENTEDGE);
        state->compareB = Add(window, WC_COMBOBOXW, L"", combo,
            IdCompareB, WS_EX_CLIENTEDGE);
        state->comparison = Add(window, L"EDIT", L"",
            ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL |
                WS_BORDER, IdComparison, WS_EX_CLIENTEDGE);
        state->roles = Add(window, WC_LISTVIEWW, L"",
            LVS_REPORT | LVS_SHOWSELALWAYS | WS_BORDER, IdRoles,
            WS_EX_CLIENTEDGE);
        state->preview = Add(window, WC_LISTVIEWW, L"",
            LVS_REPORT | LVS_SHOWSELALWAYS | WS_BORDER, IdPreview,
            WS_EX_CLIENTEDGE);
        for (HWND list : {state->roles, state->preview})
            ListView_SetExtendedListViewStyle(list,
                LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES);
        AddColumn(state->roles, 0, Tr(L"Column", L"欄位"), Scale(window, 130));
        AddColumn(state->roles, 1, L"ID", Scale(window, 130));
        AddColumn(state->roles, 2, Tr(L"Storage", L"儲存類型"), Scale(window, 90));
        AddColumn(state->roles, 3, Tr(L"Analysis role", L"分析角色"), Scale(window, 160));
        AddColumn(state->roles, 4, Tr(L"Chart role", L"圖表角色"), Scale(window, 160));
        state->meta = Add(window, L"STATIC", L"", SS_LEFT | SS_CENTERIMAGE,
            IdMeta);
        state->operations = Add(window, L"BUTTON",
            Tr(L"Edit Data Operations...", L"編輯資料運算…"),
            BS_PUSHBUTTON, IdOperations);
        state->ok = Add(window, L"BUTTON", Tr(L"Use Candidate", L"使用候選狀態"),
            BS_DEFPUSHBUTTON, IdOk);
        state->cancel = Add(window, L"BUTTON", Tr(L"Cancel", L"取消"),
            BS_PUSHBUTTON, IdCancel);
        state->historyList = Add(window, WC_LISTVIEWW, L"",
            LVS_REPORT | LVS_SHOWSELALWAYS | LVS_SINGLESEL | WS_BORDER,
            IdHistory, WS_EX_CLIENTEDGE);
        ListView_SetExtendedListViewStyle(state->historyList,
            LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES);
        AddColumn(state->historyList, 0, L"#", Scale(window, 38));
        AddColumn(state->historyList, 1, Tr(L"Analysis operation",
            L"\u5206\u6790\u904b\u7b97"), Scale(window, 150));
        AddColumn(state->historyList, 2, Tr(L"State", L"\u72c0\u614b"),
            Scale(window, 105));
        AddColumn(state->historyList, 3, Tr(L"Validation", L"\u9a57\u8b49"),
            Scale(window, 80));
        AddColumn(state->historyList, 4, Tr(L"Inputs", L"\u8f38\u5165"),
            Scale(window, 150));
        AddColumn(state->historyList, 5, Tr(L"Outputs", L"\u8f38\u51fa"),
            Scale(window, 150));
        AddColumn(state->historyList, 6, Tr(L"Parameters", L"\u53c3\u6578"),
            Scale(window, 170));
        AddColumn(state->historyList, 7, Tr(L"Diagnostic", L"\u8a3a\u65b7"),
            Scale(window, 210));
        state->exportStage = Add(window, L"BUTTON",
            Tr(L"Export Selected Stage...", L"\u532f\u51fa\u9078\u53d6\u968e\u6bb5..."),
            BS_PUSHBUTTON, IdExport);
        state->status = Add(window, L"STATIC", Tr(
            L"Inspection is candidate-only; Main Apply commits changes.",
            L"\u6b64\u8655\u6aa2\u8996\u5019\u9078\u5167\u5bb9\uff1b\u4e3b\u7de8\u8f2f\u5668\u300c\u5957\u7528\u300d\u624d\u63d0\u4ea4\u3002"),
            SS_LEFT | SS_CENTERIMAGE, IdStatus);
        SetWindowTextW(state->operations, Tr(L"Edit Selected Stage...",
            L"\u7de8\u8f2f\u9078\u53d6\u968e\u6bb5..."));
        Refresh(*state); Layout(*state); return 0;
    }
    case WM_SIZE: if (state) Layout(*state); return 0;
    case WM_DPICHANGED:
        if (state)
        {
            const auto* suggested = reinterpret_cast<const RECT*>(lParam);
            SetWindowPos(window, nullptr, suggested->left, suggested->top,
                suggested->right - suggested->left,
                suggested->bottom - suggested->top,
                SWP_NOZORDER | SWP_NOACTIVATE);
            Layout(*state);
        }
        return 0;
    case WM_GETMINMAXINFO:
        if (state)
        {
            auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
            info->ptMinTrackSize = {Scale(window, 980), Scale(window, 700)};
        }
        return 0;
    case WM_COMMAND:
        if (!state) break;
        if (LOWORD(wParam) == IdStages && HIWORD(wParam) == LBN_SELCHANGE)
        { RefreshStage(*state); return 0; }
        if ((LOWORD(wParam) == IdCompareA || LOWORD(wParam) == IdCompareB) &&
            HIWORD(wParam) == CBN_SELCHANGE)
        { RefreshComparison(*state); return 0; }
        if (LOWORD(wParam) == IdOperations && HIWORD(wParam) == BN_CLICKED)
        {
            EditSelectedStage(*state);
            return 0;
        }
        if (LOWORD(wParam) == IdExport && HIWORD(wParam) == BN_CLICKED)
        { ExportSelectedStage(*state); return 0; }
        if (LOWORD(wParam) == IdOk)
        { state->accepted = state->candidate; state->done = true;
          DestroyWindow(window); return 0; }
        if (LOWORD(wParam) == IdCancel)
        { state->done = true; DestroyWindow(window); return 0; }
        break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, Workflow::WorkspaceUI::Current::Text);
        SetBkColor(dc, Workflow::WorkspaceUI::Current::Panel);
        SetDCBrushColor(dc, Workflow::WorkspaceUI::Current::Panel);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, Workflow::WorkspaceUI::Current::Text);
        SetBkColor(dc, Workflow::WorkspaceUI::Current::Input);
        SetDCBrushColor(dc, Workflow::WorkspaceUI::Current::Input);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    case WM_ERASEBKGND:
    {
        RECT rectangle{}; GetClientRect(window, &rectangle);
        HBRUSH brush = CreateSolidBrush(Workflow::WorkspaceUI::Current::Panel);
        FillRect(reinterpret_cast<HDC>(wParam), &rectangle, brush);
        DeleteObject(brush); return 1;
    }
    case WM_CLOSE: if (state) state->done = true; DestroyWindow(window); return 0;
    case WM_DESTROY: if (state) state->window = nullptr; return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
}

std::optional<Application::EditorStateSession::DatasetChartState>
ShowStandaloneDataPipelineDialog(HWND owner,
    const Application::EditorStateSession::DatasetChartState& current)
{
    WNDCLASSW windowClass{}; windowClass.lpfnWndProc = Procedure;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = kClassName;
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    RegisterClassW(&windowClass);
    Session state; state.candidate = current;
    const int dpi = owner ? static_cast<int>(GetDpiForWindow(owner)) : 96;
    HWND window = CreateWindowExW(WS_EX_DLGMODALFRAME, kClassName,
        Tr(L"Data Pipeline Inspector", L"資料管線檢視器"),
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, Workflow::WorkspaceUI::Scale(1120, dpi),
        Workflow::WorkspaceUI::Scale(800, dpi), owner, nullptr,
        windowClass.hInstance, &state);
    if (!window) return std::nullopt;
    EnableWindow(owner, FALSE);
    MSG message{};
    while (!state.done && GetMessageW(&message, nullptr, 0, 0) > 0)
        if (!IsDialogMessageW(window, &message))
        { TranslateMessage(&message); DispatchMessageW(&message); }
    EnableWindow(owner, TRUE); SetForegroundWindow(owner);
    return state.accepted;
}
