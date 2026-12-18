#include "DatasetInspection.h"
#define WIN32_LEAN_AND_MEAN
#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/StandaloneDatasetChartDialog.h"
#include "Standalone/StandaloneDataOperationsDialog.h"
#include "Standalone/StandaloneDataPipelineDialog.h"
#include "Standalone/StandaloneDatasetChartUI.h"

#include "ResolvedChartPresentation.h"
#include "DataViewPresentation.h"
#include "ResolvedAnalysisData.h"
#include "UIStrings.h"
#include "Workflow/WorkflowProjectionPageModel.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <commctrl.h>
#include <uxtheme.h>

#include <algorithm>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace
{
constexpr wchar_t kClassName[] = L"BasicSStandaloneDatasetChartDialog";
enum : int
{
    IdTabs = 1, IdSource = 9, IdX = 10, IdY, IdValues, IdPresentation,
    IdTabType, IdDimension,
    IdView, IdOrdering, IdMissing, IdTransition, IdTransitionDuration,
    IdTransitionEasing, IdBars, IdHistogram, IdBins, IdLegend, IdLabels,
    IdStatus, IdOk, IdCancel, IdSourceIdentity, IdOperations, IdPipeline,
    IdPreview, IdPreviewMeta, IdInspector, IdPartition
};

const wchar_t* Tr(const wchar_t* english,
    const wchar_t* traditionalChinese) noexcept
{
    return GetUILanguage() == UILanguage::TraditionalChinese
        ? traditionalChinese : english;
}

std::wstring Wide(std::string_view text)
{
    if (text.empty()) return {};
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (count <= 0) return {};
    std::wstring result(static_cast<std::size_t>(count), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
        static_cast<int>(text.size()), result.data(), count);
    return result;
}

std::string Narrow(std::wstring_view text)
{
    if (text.empty()) return {};
    const int count = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (count <= 0) return {};
    std::string result(static_cast<std::size_t>(count), '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
        static_cast<int>(text.size()), result.data(), count, nullptr, nullptr);
    return result;
}

std::wstring LocalizedDiagnostic(std::string_view diagnostic)
{
    if (GetUILanguage() != UILanguage::TraditionalChinese)
        return Wide(diagnostic);
    if (diagnostic == "Dataset is invalid.")
        return L"\u8cc7\u6599\u96c6\u7121\u6548\u3002";
    if (diagnostic == "The Data View dimension column is missing.")
        return L"\u8cc7\u6599\u6aa2\u8996\u7dad\u5ea6\u6b04\u4e0d\u5b58\u5728\u3002";
    if (diagnostic == "The Data View dimension has no selectable values.")
        return L"\u8cc7\u6599\u6aa2\u8996\u7dad\u5ea6\u6c92\u6709\u53ef\u9078\u503c\u3002";
    if (diagnostic == "The selected Data View is no longer available.")
        return L"\u9078\u53d6\u7684\u8cc7\u6599\u6aa2\u8996\u5df2\u4e0d\u53ef\u7528\u3002";
    if (diagnostic == "Chart presentation requires a numeric value column.")
        return L"\u5716\u8868\u5448\u73fe\u9700\u8981\u6578\u503c\u6b04\u3002";
    if (diagnostic == "Histogram requires a primary numeric Y/value column.")
        return L"\u76f4\u65b9\u5716\u9700\u8981\u4e3b\u8981\u6578\u503c Y \u6b04\u3002";
    if (diagnostic == "Histogram has no finite observations.")
        return L"\u76f4\u65b9\u5716\u6c92\u6709\u6709\u9650\u6578\u503c\u89c0\u6e2c\u3002";
    if (diagnostic == "Repeated category observations within a series require explicit aggregation.")
        return L"\u540c\u4e00\u6578\u5217\u7684\u91cd\u8907\u985e\u5225\u89c0\u6e2c\u9700\u8981\u660e\u78ba\u7684\u5f59\u7e3d\u65b9\u5f0f\u3002";
    if (diagnostic ==
        "The X/category dimension cannot also be a Y/value series.")
        return L"X\uff0f\u985e\u5225\u7dad\u5ea6\u4e0d\u80fd\u540c\u6642\u4f5c\u70ba Y\uff0f\u6578\u503c\u6578\u5217\u3002";
    return Wide(diagnostic);
}

std::wstring Text(HWND control)
{
    const int length = GetWindowTextLengthW(control);
    std::wstring result(static_cast<std::size_t>(length) + 1, L'\0');
    if (length) GetWindowTextW(control, result.data(), length + 1);
    result.resize(static_cast<std::size_t>(length));
    return result;
}

struct Session
{
    Application::EditorStateSession::DatasetChartState candidate;
    std::optional<Application::EditorStateSession::DatasetChartState> accepted;
    DataModel::TypedDataset resolvedDataset;
    StandaloneDatasetChartUI::DialogModel model;
    HWND window{}, tabs{}, source{}, x{}, y{}, values{}, partition{}, presentation{}, tabType{}, dimension{},
        view{}, ordering{}, missing{}, transition{}, transitionDuration{},
        transitionEasing{}, bars{}, histogram{}, bins{}, legend{}, labels{},
        sourceIdentity{}, operations{}, inspector{}, pipeline{}, preview{}, previewMeta{},
        status{}, ok{}, cancel{};
    std::array<std::vector<HWND>, 4> pageControls;
    std::vector<std::string> columnChoiceIds;
    std::vector<Workflow::DatasetAdditionalValueChoice> choices;

    std::vector<std::string> viewIdentities;
    std::optional<DataModel::DatasetChartMapping> validatedCombined;
    bool initialized=false;
    int chartType = 0;
    bool done = false;
};

Session* State(HWND window) noexcept
{ return reinterpret_cast<Session*>(GetWindowLongPtrW(window, GWLP_USERDATA)); }

HWND Add(HWND parent, const wchar_t* kind, const wchar_t* text,
    DWORD style, int id, DWORD extended = 0)
{
    HWND control = CreateWindowExW(extended, kind, text,
        WS_CHILD | WS_VISIBLE | style, 0, 0, 1, 1, parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    if (control)
    {
        Workflow::WorkspaceUI::Native::ApplyControl(control);
        SetWindowTheme(control, Workflow::WorkspaceUI::Native::ThemeName(), nullptr);
    }
    return control;
}

HWND AddPage(Session& state, StandaloneDatasetChartUI::Page page,
    const wchar_t* kind, const wchar_t* text, DWORD style, int id,
    DWORD extended = 0)
{
    HWND control = Add(state.window, kind, text, style, id, extended);
    state.pageControls[static_cast<std::size_t>(page)].push_back(control);
    return control;
}

HWND AddPageLabel(Session& state, StandaloneDatasetChartUI::Page page,
    const wchar_t* text, int id)
{
    return AddPage(state, page, L"STATIC", text, SS_LEFT | SS_CENTERIMAGE, id);
}

void ComboAdd(HWND combo, const wchar_t* text, LPARAM value)
{
    const LRESULT index = SendMessageW(combo, CB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(text));
    if (index >= 0) SendMessageW(combo, CB_SETITEMDATA, index, value);
}

int ComboData(HWND combo, int fallback = 0)
{
    const LRESULT selected = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (selected < 0) return fallback;
    const LRESULT data = SendMessageW(combo, CB_GETITEMDATA, selected, 0);
    return data == CB_ERR ? fallback : static_cast<int>(data);
}

std::optional<std::string_view> ComboColumnId(const Session& state,
    HWND combo)
{
    const LRESULT selected = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (selected < 0) return std::nullopt;
    const LRESULT token = SendMessageW(combo, CB_GETITEMDATA, selected, 0);
    if (token == CB_ERR) return std::nullopt;
    return StandaloneDatasetChartUI::ResolveColumnChoiceId(
        state.columnChoiceIds, static_cast<std::intptr_t>(token));
}

void SelectColumn(const Session& state, HWND combo,
    const std::string& id)
{
    const LRESULT count = SendMessageW(combo, CB_GETCOUNT, 0, 0);
    for (LRESULT index = 0; index < count; ++index)
    {
        const LRESULT token = SendMessageW(combo, CB_GETITEMDATA, index, 0);
        if (token == CB_ERR) continue;
        const auto columnId = StandaloneDatasetChartUI::ResolveColumnChoiceId(
            state.columnChoiceIds, static_cast<std::intptr_t>(token));
        if (columnId && *columnId == id)
        { SendMessageW(combo, CB_SETCURSEL, index, 0); return; }
    }
}

const DataModel::DatasetColumn* FindColumn(
    const DataModel::TypedDataset& dataset, std::string_view id) noexcept
{
    const auto found = std::find_if(dataset.columns.begin(),
        dataset.columns.end(), [id](const auto& column)
        { return column.id == id; });
    return found == dataset.columns.end() ? nullptr : &*found;
}

bool ApplyAxisSelections(const Session& state,
    DataModel::DatasetChartMapping& mapping, std::wstring& error)
{
    const auto xId = ComboColumnId(state, state.x);
    const auto yId = ComboColumnId(state, state.y);
    const bool rowAxis = SendMessageW(state.x, CB_GETCURSEL, 0, 0) ==
        SendMessageW(state.x, CB_GETCOUNT, 0, 0)-1;
    if ((!xId && !rowAxis) || !yId)
    {
        error = Tr(L"Select valid X and Y columns.",
            L"\u8acb\u9078\u64c7\u6709\u6548\u7684 X \u8207 Y \u6b04\u3002");
        return false;
    }
    if (const auto* y = FindColumn(state.resolvedDataset, *yId);
        y && !DataModel::IsAnalyticalNumeric(y->valueType))
    {
        error = Tr(L"Y needs an Int64 or Float64 measure.", L"Y 請選擇 Int64 或 Float64 數值欄位。");
        return false;
    }
    if (rowAxis)
    {
        mapping.xColumnId.clear();
        mapping.categoryColumnId.clear();
    }
    else if (const auto* xColumn = FindColumn(state.resolvedDataset, *xId))
    {
        mapping.xColumnId = xColumn->id;
        mapping.categoryColumnId.clear();
        if (xColumn->valueType == DataModel::DatasetValueType::Categorical ||
            xColumn->valueType == DataModel::DatasetValueType::Ordinal)
        {
            mapping.xColumnId.clear();
            mapping.categoryColumnId = xColumn->id;
        }
        else if (!DataModel::IsAnalyticalNumeric(xColumn->valueType))
        {
            error = Tr(L"X must be numeric, categorical, or ordinal.",
                L"X \u5fc5\u9808\u662f\u6578\u503c\u3001\u985e\u5225\u6216\u5e8f\u4f4d\u6b04\u4f4d\u3002");
            return false;
        }
    }
    else
    {
        // A persisted unavailable selection remains explicit and visible. Its
        // former X role is preserved so validation can identify it precisely.
        if (mapping.categoryColumnId == *xId)
        {
            mapping.xColumnId.clear();
            mapping.categoryColumnId = std::string(*xId);
        }
        else
        {
            mapping.xColumnId = std::string(*xId);
            mapping.categoryColumnId.clear();
        }
    }
    mapping.yColumnId = std::string(*yId);
    return true;
}

std::vector<std::string> SelectedValueIds(const Session& state)
{
    std::vector<std::size_t> selected;
    const LRESULT count = SendMessageW(state.values, LB_GETCOUNT, 0, 0);
    for (LRESULT index = 0; index < count; ++index)
        if (SendMessageW(state.values, LB_GETSEL, index, 0) > 0)
            selected.push_back(static_cast<std::size_t>(index));
    return Workflow::ResolveDatasetAdditionalValueSelection(
        state.choices, selected);
}

void RebuildAdditionalValueChoices(Session& state)
{
    const auto previouslySelected = state.choices.empty()
        ? state.candidate.mapping.additionalValueColumnIds
        : SelectedValueIds(state);
    auto mapping = state.candidate.mapping;
    std::wstring ignored;
    (void)ApplyAxisSelections(state, mapping, ignored);
    mapping.additionalValueColumnIds = previouslySelected;

    state.choices = Workflow::BuildDatasetAdditionalValueChoices(
        state.resolvedDataset.columns, mapping);
    SendMessageW(state.values, LB_RESETCONTENT, 0, 0);
    for (std::size_t index = 0; index < state.choices.size(); ++index)
    {
        const auto name = Wide(state.choices[index].displayName);
        SendMessageW(state.values, LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(name.c_str()));
        if (state.choices[index].selected)
            SendMessageW(state.values, LB_SETSEL, TRUE, index);
    }
}

std::vector<std::string> SplitLabels(std::wstring value)
{
    for (auto& character : value)
        if (character == L'\r' || character == L'\n' || character == L';')
            character = L',';
    std::vector<std::string> result;
    std::wstringstream stream(value);
    std::wstring part;
    while (std::getline(stream, part, L','))
    {
        const auto first = part.find_first_not_of(L" \t");
        const auto last = part.find_last_not_of(L" \t");
        if (first != std::wstring::npos)
            result.push_back(Narrow(part.substr(first, last - first + 1)));
    }
    return result;
}

int Scale(HWND window, int value) noexcept
{
    return Workflow::WorkspaceUI::Scale(value,
        static_cast<int>(GetDpiForWindow(window)));
}

void Move(HWND control, int x, int y, int width, int height)
{
    SetWindowPos(control, nullptr, x, y, (std::max)(1, width),
        (std::max)(1, height), SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
}

void StyleList(HWND list)
{
    SetWindowTheme(list, Workflow::WorkspaceUI::Native::ThemeName(), nullptr);
    ListView_SetExtendedListViewStyle(list,
        LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(list, Workflow::WorkspaceUI::Current::Input);
    ListView_SetTextBkColor(list, Workflow::WorkspaceUI::Current::Input);
    ListView_SetTextColor(list, Workflow::WorkspaceUI::Current::Text);
}


std::wstring CellText(const DataModel::DatasetColumn& column,
    const DataModel::DatasetCell& cell)
{
    return Wide(DataModel::FormatDatasetCell(column,cell));
}

std::wstring SourceName(DataModel::DatasetChartSource source)
{
    using Source = DataModel::DatasetChartSource;
    switch (source)
    {
    case Source::Original:
        return Tr(L"Original Dataset", L"\u539f\u59cb\u8cc7\u6599\u96c6");
    case Source::Derived:
        return Tr(L"Dataset with Derived Columns",
            L"\u542b\u884d\u751f\u6b04\u4f4d\u7684\u8cc7\u6599\u96c6");
    case Source::Filtered:
        return Tr(L"Filtered Dataset", L"\u7be9\u9078\u5f8c\u8cc7\u6599\u96c6");
    case Source::GroupedAggregated:
        return Tr(L"Grouped / Aggregated Result",
            L"\u5206\u7d44\uff0f\u5f59\u7e3d\u7d50\u679c");
    }
    return L"?";
}

std::wstring AggregationName(DataModel::DatasetAggregationKind kind)
{
    using Kind = DataModel::DatasetAggregationKind;
    switch (kind)
    {
    case Kind::Count: return Tr(L"Count", L"\u8a08\u6578");
    case Kind::Sum: return Tr(L"Sum", L"\u52a0\u7e3d");
    case Kind::Mean: return Tr(L"Mean", L"\u5e73\u5747\u503c");
    case Kind::Minimum: return Tr(L"Minimum", L"\u6700\u5c0f\u503c");
    case Kind::Maximum: return Tr(L"Maximum", L"\u6700\u5927\u503c");
    case Kind::SampleStandardDeviation:
        return Tr(L"Sample standard deviation", L"\u6a23\u672c\u6a19\u6e96\u5dee");
    }
    return L"?";
}

std::wstring ColumnName(const DataModel::TypedDataset& dataset,
    std::string_view columnId)
{
    for (const auto& column : dataset.columns)
        if (column.id == columnId)
            return Wide(column.displayName.empty() ? column.id :
                column.displayName);
    return columnId.empty() ? L"-" : Wide(columnId);
}

std::wstring MappingRoleName(DataModel::DatasetChartMappingRole role)
{
    using Role = DataModel::DatasetChartMappingRole;
    switch (role)
    {
    case Role::X: return L"X";
    case Role::Y: return Tr(L"Primary Y", L"\u4e3b\u8981 Y");
    case Role::Value: return Tr(L"Additional Y", L"\u5176\u4ed6 Y \u6578\u5217");
    case Role::Category: return Tr(L"Category/X", L"\u985e\u5225\uff0fX");
    case Role::Group: return Tr(L"Group", L"\u5206\u7d44");
    case Role::Series: return Tr(L"Series", L"\u6578\u5217");
    case Role::Time: return Tr(L"Data-Time", L"\u8cc7\u6599\u6642\u9593");
    case Role::Label: return Tr(L"Label", L"\u6a19\u7c64");
    case Role::Facet: return Tr(L"Facet", L"\u5206\u9762");
    }
    return L"?";
}

std::wstring ActionableMappingDiagnostic(
    const DataModel::DatasetChartMappingValidation& validation)
{
    if (validation.conflictingColumnId.empty())
        return LocalizedDiagnostic(validation.diagnostic);
    std::wostringstream output;
    output << Tr(L"Column \"", L"\u6b04\u4f4d\u300c")
        << Wide(validation.conflictingColumnDisplayName)
        << (GetUILanguage() == UILanguage::TraditionalChinese ? L"\u300d [" : L"\" [")
        << Wide(validation.conflictingColumnId) << L"] "
        << Tr(L"is assigned to incompatible roles: ",
            L"\u540c\u6642\u6307\u6d3e\u70ba\u4e0d\u76f8\u5bb9\u89d2\u8272\uff1a");
    for (std::size_t index = 0; index < validation.conflictingRoles.size(); ++index)
    {
        if (index) output << L" + ";
        output << MappingRoleName(validation.conflictingRoles[index]);
    }
    if (!validation.resolutionHint.empty())
        output << L". " << (GetUILanguage() == UILanguage::TraditionalChinese
            ? L"\u8acb\u5728\u5c0d\u61c9\u6216\u6578\u5217\u9801\u53d6\u6d88\u5176\u4e2d\u4e00\u500b\u89d2\u8272\u3002"
            : Wide(validation.resolutionHint));
    return output.str();
}

int MeasureTextWidth(HWND control, std::wstring_view text)
{
    HDC dc = GetDC(control);
    if (!dc) return 0;
    HFONT font = reinterpret_cast<HFONT>(SendMessageW(control,
        WM_GETFONT, 0, 0));
    HGDIOBJ previous = font ? SelectObject(dc, font) : nullptr;
    SIZE size{};
    GetTextExtentPoint32W(dc, text.data(), static_cast<int>(text.size()),
        &size);
    if (previous) SelectObject(dc, previous);
    ReleaseDC(control, dc);
    return size.cx;
}

std::wstring BuildPipelineSummary(const Session& state, bool mappingValid,
    std::wstring_view diagnostic)
{
    const auto source = static_cast<DataModel::DatasetChartSource>(
        ComboData(state.source));
    const auto active = StandaloneDatasetChartUI::ActivePipelineStages(source);
    std::wostringstream output;
    output << Tr(L"Selected source: ", L"\u9078\u53d6\u4f86\u6e90\uff1a")
        << SourceName(source);
    if (source == DataModel::DatasetChartSource::Original &&
        (!state.candidate.operations.empty() || state.candidate.filter ||
            state.candidate.grouping))
        output << L"\r\n" << Tr(
            L"Configured analysis stages are not active for this chart source.",
            L"\u5df2\u8a2d\u5b9a\u7684\u5206\u6790\u968e\u6bb5\u4e0d\u6703\u5957\u7528\u5230\u9019\u500b\u5716\u8868\u4f86\u6e90\u3002");
    if (active.derived)
        for (const auto& operation : state.candidate.operations)
            output << L"\r\n- " << Tr(L"Derived: ", L"\u884d\u751f\uff1a")
                << Wide(operation.outputDisplayName.empty()
                    ? operation.outputColumnId : operation.outputDisplayName);
    if (active.filtered && state.candidate.filter)
        output << L"\r\n- " << Tr(L"Filter: ", L"\u7be9\u9078\uff1a")
            << Wide(state.candidate.filter->columnId);
    if (active.grouped && state.candidate.grouping)
        output << L"\r\n- " << Tr(L"Group: ", L"\u5206\u7d44\uff1a")
            << Wide(state.candidate.grouping->dimensionColumnId) << L"; "
            << AggregationName(state.candidate.grouping->aggregation) << L"("
            << Wide(state.candidate.grouping->valueColumnId) << L")";
    if (!state.resolvedDataset.columns.empty())
        output << L"\r\n- " << Tr(L"Resolved: ", L"\u89e3\u6790\u7d50\u679c\uff1a")
            << state.resolvedDataset.rows.size() << Tr(L" rows x ", L" \u5217 \u00d7 ")
            << state.resolvedDataset.columns.size() << Tr(L" columns", L" \u6b04");
    output << L"\r\n- " << Tr(L"Chart mapping: ", L"\u5716\u8868\u5c0d\u61c9\uff1a")
        << (mappingValid ? Tr(L"valid", L"\u6709\u6548") :
            Tr(L"invalid", L"\u7121\u6548"));
    const auto& mapping = state.candidate.mapping;
    const auto& x = mapping.xColumnId.empty()
        ? mapping.categoryColumnId : mapping.xColumnId;
    output << L" (X=" << ColumnName(state.resolvedDataset, x)
        << L" [" << Wide(x) << L"], Y="
        << ColumnName(state.resolvedDataset, mapping.yColumnId)
        << L" [" << Wide(mapping.yColumnId) << L"]";
    if (!mapping.additionalValueColumnIds.empty())
        output << Tr(L", additional series: ", L"\uff0c\u5176\u4ed6\u6578\u5217\uff1a")
            << mapping.additionalValueColumnIds.size();
    output << L")";
    if (!mappingValid && !diagnostic.empty()) output << L" - " << diagnostic;
    return output.str();
}

void RefreshResolvedPreview(Session& state)
{
    ListView_DeleteAllItems(state.preview);
    while (ListView_DeleteColumn(state.preview, 0)) {}
    constexpr std::size_t kMaximumColumns = 6;
    constexpr std::size_t kMaximumRows = 8;
    const auto columns = (std::min)(state.resolvedDataset.columns.size(),
        kMaximumColumns);
    const auto rows = (std::min)(state.resolvedDataset.rows.size(), kMaximumRows);
    std::vector<std::vector<std::wstring>> values(rows,
        std::vector<std::wstring>(columns));
    for (std::size_t row = 0; row < rows; ++row)
        for (std::size_t column = 0; column < columns; ++column)
        {
            const auto& observation = state.resolvedDataset.rows[row];
            values[row][column] = column < observation.cells.size()
                ? CellText(state.resolvedDataset.columns[column],
                    observation.cells[column])
                : Tr(L"<absent>", L"\u4e0d\u5b58\u5728");
        }
    for (std::size_t column = 0; column < columns; ++column)
    {
        const auto& metadata = state.resolvedDataset.columns[column];
        auto name = Wide(metadata.displayName.empty() ? metadata.id :
            metadata.displayName);
        LVCOLUMNW item{LVCF_TEXT | LVCF_WIDTH};
        item.pszText = name.data();
        int measured = MeasureTextWidth(state.preview, name);
        for (std::size_t row = 0; row < rows; ++row)
            measured = (std::max)(measured,
                MeasureTextWidth(state.preview, values[row][column]));
        item.cx = StandaloneDatasetChartUI::CalculatePreviewColumnWidth(
            measured, static_cast<int>(GetDpiForWindow(state.window)));
        // Do not use the charset-dependent ListView_InsertColumn macro with
        // an explicitly wide structure. In non-UNICODE targets it treats the
        // UTF-16 buffer as ANSI and displays only Y/P/2 for Year/Product/2020.
        SendMessageW(state.preview, LVM_INSERTCOLUMNW,
            static_cast<WPARAM>(column), reinterpret_cast<LPARAM>(&item));
    }
    for (std::size_t row = 0; row < rows; ++row)
    {
        for (std::size_t column = 0; column < columns; ++column)
        {
            const auto& value = values[row][column];
            if (column == 0)
            {
                LVITEMW item{LVIF_TEXT};
                item.iItem = static_cast<int>(row);
                item.pszText = const_cast<wchar_t*>(value.c_str());
                SendMessageW(state.preview, LVM_INSERTITEMW, 0,
                    reinterpret_cast<LPARAM>(&item));
            }
            else
            {
                LVITEMW item{LVIF_TEXT};
                item.iSubItem = static_cast<int>(column);
                item.pszText = const_cast<wchar_t*>(value.c_str());
                SendMessageW(state.preview, LVM_SETITEMTEXTW,
                    static_cast<WPARAM>(row),
                    reinterpret_cast<LPARAM>(&item));
            }
        }
    }
    std::wostringstream meta;
    meta << Tr(L"Rows: ", L"\u5217\u6578\uff1a") << state.resolvedDataset.rows.size()
        << Tr(L"   Columns: ", L"   \u6b04\u6578\uff1a")
        << state.resolvedDataset.columns.size();
    if (state.resolvedDataset.rows.size() > rows ||
        state.resolvedDataset.columns.size() > columns)
        meta << Tr(L"   Preview truncated", L"   \u9810\u89bd\u5df2\u622a\u65b7");
    SetWindowTextW(state.previewMeta, meta.str().c_str());
}

bool ReadCandidate(Session& state, std::wstring& error)
{
    auto mapping = state.candidate.mapping;
    const auto fail = [&](std::wstring message)
    {
        // The dialog-local draft always reflects its visible controls, even
        // while invalid.  The caller only promotes a fully valid draft, so
        // Main candidate/canonical state and the last valid Preview remain
        // untouched.
        state.candidate.mapping = mapping;
        error = std::move(message);
        return false;
    };
    mapping.source = static_cast<DataModel::DatasetChartSource>(
        ComboData(state.source));
    mapping.mode = DataModel::DatasetChartMappingMode::Explicit;
    std::wstring axisError;
    if (!ApplyAxisSelections(state, mapping, axisError))
        return fail(std::move(axisError));
    mapping.additionalValueColumnIds = SelectedValueIds(state);
    const auto partition = ComboColumnId(state, state.partition);
    if (SendMessageW(state.partition, CB_GETCURSEL, 0, 0) == 0)
    {
        mapping.seriesColumnId.clear();
        mapping.groupColumnId.clear();
    }
    else if (partition)
    {
        if (!mapping.groupColumnId.empty()) mapping.groupColumnId = *partition;
        else mapping.seriesColumnId = *partition;
    }
    mapping.parallelPresentationMode = static_cast<
        DataModel::DatasetParallelPresentationMode>(ComboData(state.presentation));
    mapping.tabType = static_cast<DataModel::DatasetTabType>(
        ComboData(state.tabType));
    mapping.dataViewDimensionColumnId.clear();
    if (mapping.tabType == DataModel::DatasetTabType::DataView)
    {
        const auto dimensionId = ComboColumnId(state, state.dimension);
        if (!dimensionId)
            return fail(Tr(L"Select a Data View dimension.",
                L"\u8acb\u9078\u64c7\u8cc7\u6599\u6aa2\u8996\u7dad\u5ea6\u3002"));
        mapping.dataViewDimensionColumnId = std::string(*dimensionId);
    }
    mapping.dataViewOrdering = static_cast<DataModel::DatasetViewOrdering>(
        ComboData(state.ordering));
    mapping.dataViewMissingKeyPolicy = static_cast<
        DataModel::DatasetMissingKeyPolicy>(ComboData(state.missing));
    mapping.dataViewTransitionEffect = static_cast<
        DataModel::DatasetViewTransitionEffect>(ComboData(state.transition));
    BOOL validDuration = FALSE;
    mapping.dataViewTransitionDurationMilliseconds = GetDlgItemInt(
        state.window, IdTransitionDuration, &validDuration, FALSE);
    mapping.dataViewTransitionEasing = ComboData(state.transitionEasing);
    if (!validDuration || mapping.dataViewTransitionDurationMilliseconds > 60000)
        return fail(Tr(L"Transition duration must be between 0 and 60000 ms.",
            L"\u8f49\u5834\u6301\u7e8c\u6642\u9593\u5fc5\u9808\u4ecb\u65bc 0 \u5230 60000 \u6beb\u79d2\u3002"));
    mapping.barLayoutMode = static_cast<DataModel::DatasetBarLayoutMode>(
        ComboData(state.bars));
    mapping.histogramMode = static_cast<DataModel::DatasetHistogramMode>(
        ComboData(state.histogram));
    BOOL validInteger = FALSE;
    const UINT bins = GetDlgItemInt(state.window, IdBins, &validInteger, FALSE);
    if (!validInteger || bins < 1 || bins > 512)
        return fail(Tr(L"Histogram bins must be between 1 and 512.",
            L"\u76f4\u65b9\u5716\u5206\u7bb1\u6578\u5fc5\u9808\u4ecb\u65bc 1 \u5230 512\u3002"));
    mapping.histogramBinCount = bins;
    mapping.legendMode = static_cast<DataModel::DatasetSemanticPresentationMode>(
        ComboData(state.legend));
    mapping.seriesLabelOverrides.clear();
    if (mapping.legendMode == DataModel::DatasetSemanticPresentationMode::Custom)
    {
        auto labels = SplitLabels(Text(state.labels));
        std::vector<std::string> selected{mapping.yColumnId};
        selected.insert(selected.end(), mapping.additionalValueColumnIds.begin(),
            mapping.additionalValueColumnIds.end());
        if (labels.size() != selected.size())
            return fail(Tr(L"Custom legend needs one comma-separated name per selected value.",
                L"\u81ea\u8a02\u5716\u4f8b\u5fc5\u9808\u70ba\u6bcf\u500b\u5df2\u9078\u6578\u503c\u63d0\u4f9b\u4e00\u500b\u4ee5\u9017\u865f\u5206\u9694\u7684\u540d\u7a31\u3002"));
        for (std::size_t index = 0; index < selected.size(); ++index)
            mapping.seriesLabelOverrides.push_back({selected[index], labels[index]});
    }
    // Validation, the pipeline summary, and the Inspector all consume this
    // exact dialog-local snapshot.  Promotion still occurs only through OK.
    state.candidate.mapping = mapping;
    // No active-view selection is read in a combined series presentation.
    // Only reuse a successful check for this exact resolved source.
    if(state.validatedCombined && *state.validatedCombined==mapping)
        return true;
    state.validatedCombined.reset();
    const auto mappingValidation = DataModel::ValidateDatasetChartMapping(
        state.resolvedDataset, state.candidate.mapping);
    if (!mappingValidation.IsValid())
        return fail(ActionableMappingDiagnostic(mappingValidation));
    std::string selectedIdentity = mapping.tabType ==
        DataModel::DatasetTabType::DataView
        ? mapping.activeDataViewIdentity : mapping.activeSeriesIdentity;
    const int previousView = static_cast<int>(SendMessageW(
        state.view, CB_GETCURSEL, 0, 0));
    if (previousView >= 0 &&
        static_cast<std::size_t>(previousView) < state.viewIdentities.size())
        selectedIdentity = state.viewIdentities[static_cast<std::size_t>(previousView)];

    state.viewIdentities.clear();
    SendMessageW(state.view, CB_RESETCONTENT, 0, 0);
    int selectedView = -1;
    if (mapping.tabType == DataModel::DatasetTabType::DataView)
    {
        const auto partitions = DataModel::ResolveDataViewPartitions(
            state.resolvedDataset, mapping);
        if (!partitions.IsReady())
            return fail(LocalizedDiagnostic(partitions.diagnostic));
        for (std::size_t index = 0; index < partitions.partitions.size(); ++index)
        {
            const auto name = Wide(partitions.partitions[index].displayLabel);
            ComboAdd(state.view, name.c_str(), 0);
            state.viewIdentities.push_back(
                partitions.partitions[index].stableIdentity);
            if (partitions.partitions[index].stableIdentity == selectedIdentity)
                selectedView = static_cast<int>(index);
        }
        if (selectedView < 0) selectedView = 0;
        SendMessageW(state.view, CB_SETCURSEL, selectedView, 0);
        mapping.activeDataViewIdentity = partitions.partitions[
            static_cast<std::size_t>(selectedView)].stableIdentity;
        mapping.activeSeriesIdentity.clear();
    }
    else
    {
        const auto resolved = DataModel::ResolveChartPresentation(
            state.resolvedDataset, mapping, state.candidate.dataset.sourceId);
        if (!resolved.IsReady())
            return fail(LocalizedDiagnostic(resolved.diagnostic));

        for (std::size_t index = 0; index < resolved.series.size(); ++index)
        {
            const auto name = Wide(resolved.series[index].displayName);
            ComboAdd(state.view, name.c_str(), 0);
            state.viewIdentities.push_back(
                resolved.series[index].stableSeriesIdentity);
            if (resolved.series[index].stableSeriesIdentity == selectedIdentity)
                selectedView = static_cast<int>(index);
        }
        if (selectedView < 0 && !resolved.series.empty()) selectedView = 0;
        SendMessageW(state.view, CB_SETCURSEL, selectedView, 0);
        if (mapping.parallelPresentationMode ==
            DataModel::DatasetParallelPresentationMode::Tabbed)
        {
            if (selectedView < 0 || static_cast<std::size_t>(selectedView) >=
                    resolved.series.size())
                return fail(Tr(L"Select the active series for Tabbed presentation.",
                    L"\u8acb\u9078\u64c7\u5206\u9801\u5448\u73fe\u7684\u4f5c\u7528\u4e2d\u6578\u5217\u3002"));
            mapping.activeSeriesIdentity =
                resolved.series[static_cast<std::size_t>(selectedView)].stableSeriesIdentity;
        }
        else mapping.activeSeriesIdentity.clear();
        mapping.activeDataViewIdentity.clear();
    }
    // The series branch already resolved every value and checked the tab ID.
    // A data-view tab additionally needs the selected partition projected.
    if (mapping.tabType == DataModel::DatasetTabType::DataView)
    {
        const auto selectedPresentation = DataModel::ResolveDatasetChartView(
            state.resolvedDataset, mapping, state.candidate.dataset.sourceId);
        if (!selectedPresentation.IsReady())
            return fail(LocalizedDiagnostic(selectedPresentation.diagnostic));
    }
    if(mapping.parallelPresentationMode==DataModel::DatasetParallelPresentationMode::Combined &&
       mapping.tabType==DataModel::DatasetTabType::Series)
        state.validatedCombined=mapping;
    state.candidate.mapping = std::move(mapping);
    return true;
}

bool RefreshResolvedDataset(Session& state, std::wstring& error)
{
    state.validatedCombined.reset();
    const auto source = static_cast<DataModel::DatasetChartSource>(
        ComboData(state.source));
    const auto resolved = DataModel::ResolveAnalysisData(state.candidate.dataset,
        state.candidate.filter, state.candidate.grouping,
        state.candidate.operations, source);
    if (!resolved.IsReady())
    {
        state.resolvedDataset = {};
        ListView_DeleteAllItems(state.preview);
        while (ListView_DeleteColumn(state.preview, 0)) {}
        SetWindowTextW(state.previewMeta, LocalizedDiagnostic(
            resolved.diagnostic).c_str());
        error = LocalizedDiagnostic(resolved.diagnostic);
        return false;
    }
    state.resolvedDataset = resolved.dataset;
    for (HWND combo : {state.x, state.y, state.dimension, state.partition})
        SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    ComboAdd(state.partition, Tr(L"None",L"無"), 0);
    SendMessageW(state.partition, CB_SETCURSEL, 0, 0);
    state.columnChoiceIds.clear();
    state.columnChoiceIds.reserve(state.resolvedDataset.columns.size() + 3);
    for (const auto& column : state.resolvedDataset.columns)
        state.columnChoiceIds.push_back(column.id);
    for (std::size_t index = 0; index < state.resolvedDataset.columns.size();
        ++index)
    {
        const auto& column = state.resolvedDataset.columns[index];
        const auto name = Wide(column.displayName.empty() ? column.id :
            column.displayName)+L"  ["+Wide(column.valueType==DataModel::DatasetValueType::Numeric?"Float64":DataModel::DatasetValueTypeName(column.valueType))+L"]"+
            (column.unit ? L" · "+Wide(*column.unit) : L"");
        const auto token = static_cast<LPARAM>(
            StandaloneDatasetChartUI::EncodeColumnChoiceToken(index));
        ComboAdd(state.x, name.c_str(), token);
        ComboAdd(state.y, name.c_str(), token);
        ComboAdd(state.dimension, name.c_str(), token);
        if (DataModel::IsAnalyticalNumeric(column.valueType) ||
            column.valueType == DataModel::DatasetValueType::Categorical ||
            column.valueType == DataModel::DatasetValueType::Ordinal)
            ComboAdd(state.partition, name.c_str(), token);
    }
    const auto selectedX = state.candidate.mapping.xColumnId.empty()
        ? state.candidate.mapping.categoryColumnId
        : state.candidate.mapping.xColumnId;
    const auto ensureVisible = [&](HWND combo, const std::string& id)
    {
        if (id.empty()) return;
        if (combo == state.partition)
        {
            SelectColumn(state, combo, id);
            if (SendMessageW(combo, CB_GETCURSEL, 0, 0) > 0) return;
        }
        else if (FindColumn(state.resolvedDataset, id)) return;
        auto found = std::find(state.columnChoiceIds.begin(),
            state.columnChoiceIds.end(), id);
        if (found == state.columnChoiceIds.end())
        {
            state.columnChoiceIds.push_back(id);
            found = std::prev(state.columnChoiceIds.end());
        }
        const auto index = static_cast<std::size_t>(std::distance(
            state.columnChoiceIds.begin(), found));
        const auto label = Tr(L"Unavailable column [", L"\u4e0d\u53ef\u7528\u6b04\u4f4d [") +
            Wide(id) + L"]";
        ComboAdd(combo, label.c_str(), static_cast<LPARAM>(
            StandaloneDatasetChartUI::EncodeColumnChoiceToken(index)));
    };
    // Invalid persisted IDs remain visible for diagnosis and explicit repair;
    // a source rebuild never silently substitutes a different column.
    const auto& partition = state.candidate.mapping.seriesColumnId.empty()
        ? state.candidate.mapping.groupColumnId : state.candidate.mapping.seriesColumnId;
    ensureVisible(state.partition, partition);
    if (!partition.empty()) SelectColumn(state, state.partition, partition);
    ensureVisible(state.x, selectedX);
    ensureVisible(state.y, state.candidate.mapping.yColumnId);
    ensureVisible(state.dimension,
        state.candidate.mapping.dataViewDimensionColumnId);
    ComboAdd(state.x, Tr(L"Row order", L"資料列順序"), 0);
    SelectColumn(state, state.x, selectedX);
    SelectColumn(state, state.y, state.candidate.mapping.yColumnId);
    SelectColumn(state, state.dimension,
        state.candidate.mapping.dataViewDimensionColumnId);
    // Defaults are only for an unconfigured mapping.  A source switch must
    // not silently replace a stable column identity that is unavailable in
    // the selected analysis result.
    if (selectedX.empty() && SendMessageW(state.x, CB_GETCURSEL, 0, 0) < 0)
        SendMessageW(state.x, CB_SETCURSEL,
            state.candidate.mapping.yColumnId.empty()?0:
                SendMessageW(state.x,CB_GETCOUNT,0,0)-1, 0);
    if (state.candidate.mapping.yColumnId.empty() &&
        SendMessageW(state.y, CB_GETCURSEL, 0, 0) < 0)
        SendMessageW(state.y, CB_SETCURSEL,
            state.resolvedDataset.columns.size() > 1 ? 1 : 0, 0);
    if (state.candidate.mapping.dataViewDimensionColumnId.empty() &&
        SendMessageW(state.dimension, CB_GETCURSEL, 0, 0) < 0)
        SendMessageW(state.dimension, CB_SETCURSEL, 0, 0);
    RebuildAdditionalValueChoices(state);
    const auto identity = Wide(state.candidate.dataset.sourceId.empty()
        ? std::string{"(unnamed Dataset)"} : state.candidate.dataset.sourceId);
    SetWindowTextW(state.sourceIdentity, (Tr(L"Dataset: ",
        L"\u8cc7\u6599\u96c6\uff1a") +
        identity).c_str());
    RefreshResolvedPreview(state);
    return true;
}


void RefreshValidation(Session& state)
{
    const bool custom = ComboData(state.legend) == static_cast<int>(
        DataModel::DatasetSemanticPresentationMode::Custom);
    EnableWindow(state.labels, custom);
    EnableWindow(state.view, ComboData(state.presentation) == static_cast<int>(
        DataModel::DatasetParallelPresentationMode::Tabbed));
    const bool dataView = ComboData(state.tabType) == static_cast<int>(
        DataModel::DatasetTabType::DataView);
    EnableWindow(state.dimension, dataView);
    EnableWindow(state.ordering, dataView);
    EnableWindow(state.missing, dataView);
    const bool barChart = state.chartType == 0;
    EnableWindow(state.bars, barChart);
    EnableWindow(state.histogram, barChart);
    const bool histogram = barChart && ComboData(state.histogram) != 0;
    EnableWindow(state.bins, histogram);
    EnableWindow(GetDlgItem(state.window, 113), barChart);
    EnableWindow(GetDlgItem(state.window, 114), barChart);
    EnableWindow(GetDlgItem(state.window, 115), histogram);
    std::wstring error;
    const bool valid = ReadCandidate(state, error);
    const auto pipeline = BuildPipelineSummary(state, valid, error);
    SetWindowTextW(state.pipeline, pipeline.c_str());
    const std::wstring status = valid
        ? Tr(L"Preview changes only. Choose OK, then Apply in the Main Editor to commit them.",
            L"\u53ea\u6703\u66f4\u65b0\u9810\u89bd\u3002\u8acb\u5148\u9078\u64c7\u300c\u78ba\u5b9a\u300d\uff0c\u518d\u5728\u4e3b\u7de8\u8f2f\u5668\u6309\u300c\u5957\u7528\u300d\u4ee5\u63d0\u4ea4\u8b8a\u66f4\u3002")
        : error + Tr(L" Main Preview remains on the last accepted valid state.",
            L" \u4e3b\u9810\u89bd\u6703\u4fdd\u7559\u4e0a\u4e00\u500b\u5df2\u63a5\u53d7\u7684\u6709\u6548\u72c0\u614b\u3002");
    SetWindowTextW(state.status, status.c_str());
    EnableWindow(state.ok, valid);
}

void Layout(Session& state)
{
    RECT client{}; GetClientRect(state.window, &client);
    const int margin = Scale(state.window, 14), gap = Scale(state.window, 8);
    const int row = Scale(state.window, Workflow::WorkspaceUI::Current::metrics.controlHeight), labelWidth = Scale(state.window, 176);
    const int buttonHeight = Scale(state.window, Workflow::WorkspaceUI::Current::metrics.controlHeight), buttonWidth = Scale(state.window, 120);
    const int dropdown = Scale(state.window, 150);
    const int bottom = client.bottom - margin - buttonHeight;
    const int statusHeight = Scale(state.window, 38);
    const int statusY = bottom - gap - statusHeight;
    const int tabBottom = statusY - gap;
    Move(state.tabs, margin, margin, client.right - margin * 2,
        tabBottom - margin);
    RECT page{margin, margin, client.right - margin, tabBottom};
    TabCtrl_AdjustRect(state.tabs, FALSE, &page);
    page.left += gap; page.right -= gap; page.top += gap; page.bottom -= gap;
    auto pair = [&](HWND label, HWND control, int& y, bool comboBox)
    {
        const auto geometry = StandaloneDatasetChartUI::CalculateFieldRow(
            page.left, page.right, y, labelWidth, row, gap, dropdown, comboBox);
        Move(label, geometry.label.x, geometry.label.y,
            geometry.label.width, geometry.label.height);
        Move(control, geometry.control.x, geometry.control.y,
            geometry.control.width, geometry.control.height);
        y = geometry.nextY;
    };

    int y = page.top;
    pair(GetDlgItem(state.window, 100), state.source, y, true);
    Move(state.sourceIdentity, page.left, y, page.right - page.left, row);
    y += row + gap;
    pair(GetDlgItem(state.window, 101), state.x, y, true);
    pair(GetDlgItem(state.window, 102), state.y, y, true);
    const int operationWidth = (page.right - page.left - gap) / 2;
    Move(state.operations, page.left, y, operationWidth, buttonHeight);
    Move(state.inspector, page.left + operationWidth + gap, y,
        page.right - page.left - operationWidth - gap, buttonHeight);
    y += buttonHeight + gap;
    const int pipelineHeight = Scale(state.window, 104);
    Move(state.pipeline, page.left, y, page.right - page.left, pipelineHeight);
    y += pipelineHeight + gap;
    Move(state.previewMeta, page.left, y, page.right - page.left, row);
    y += row;
    Move(state.preview, static_cast<int>(page.left), y,
        static_cast<int>(page.right - page.left),
        (std::max)(Scale(state.window, 90),
            static_cast<int>(page.bottom) - y));

    y = page.top;
    const int valuesHeight = (std::min)(Scale(state.window, 190),
        (std::max)(Scale(state.window, 100),
            static_cast<int>(page.bottom - page.top) / 3));
    Move(GetDlgItem(state.window, 103), page.left, y, labelWidth - gap, row);
    Move(state.values, page.left + labelWidth, y,
        page.right - page.left - labelWidth, valuesHeight);
    y += valuesHeight + gap;
    pair(GetDlgItem(state.window, 118), state.partition, y, true);
    pair(GetDlgItem(state.window, 104), state.presentation, y, true);
    pair(GetDlgItem(state.window, 116), state.legend, y, true);
    Move(GetDlgItem(state.window, 117), page.left, y, labelWidth - gap, row);
    Move(state.labels, page.left + labelWidth, y,
        page.right - page.left - labelWidth, Scale(state.window, 72));

    y = page.top;
    pair(GetDlgItem(state.window, 105), state.tabType, y, true);
    pair(GetDlgItem(state.window, 106), state.dimension, y, true);
    pair(GetDlgItem(state.window, 107), state.view, y, true);
    pair(GetDlgItem(state.window, 108), state.ordering, y, true);
    pair(GetDlgItem(state.window, 109), state.missing, y, true);
    pair(GetDlgItem(state.window, 110), state.transition, y, true);
    pair(GetDlgItem(state.window, 111), state.transitionDuration, y, false);
    pair(GetDlgItem(state.window, 112), state.transitionEasing, y, true);

    y = page.top;
    pair(GetDlgItem(state.window, 113), state.bars, y, true);
    pair(GetDlgItem(state.window, 114), state.histogram, y, true);
    pair(GetDlgItem(state.window, 115), state.bins, y, false);

    Move(state.status, margin, statusY, client.right - margin * 2,
        statusHeight);
    Move(state.cancel, client.right - margin - buttonWidth, bottom,
        buttonWidth, buttonHeight);
    Move(state.ok, client.right - margin - buttonWidth * 2 - gap, bottom,
        buttonWidth, buttonHeight);
    RedrawWindow(state.window, nullptr, nullptr,
        RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

void ShowActivePage(Session& state)
{
    for (std::size_t page = 0; page < state.pageControls.size(); ++page)
        for (HWND control : state.pageControls[page])
            ShowWindow(control, StandaloneDatasetChartUI::IsPageControlVisible(
                state.model.activePage,
                static_cast<StandaloneDatasetChartUI::Page>(page))
                    ? SW_SHOW : SW_HIDE);
}

LRESULT CALLBACK Procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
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
        INITCOMMONCONTROLSEX common{sizeof(common),
            ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES};
        InitCommonControlsEx(&common);
        constexpr DWORD combo = CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL;
        const wchar_t* labels[]{
            Tr(L"Chart data source", L"\u5716\u8868\u8cc7\u6599\u4f86\u6e90"),
            Tr(L"X column", L"X \u6b04"),
            Tr(L"Primary Y/value", L"\u4e3b\u8981 Y\uff0f\u6578\u503c"),
            Tr(L"Additional values", L"\u5176\u4ed6\u6578\u503c"),
            Tr(L"Presentation", L"\u5448\u73fe\u65b9\u5f0f"),
            Tr(L"Tab type", L"\u5206\u9801\u985e\u578b"),
            Tr(L"Data View dimension", L"\u8cc7\u6599\u6aa2\u8996\u7dad\u5ea6"),
            Tr(L"Active tab", L"\u4f5c\u7528\u4e2d\u5206\u9801"),
            Tr(L"View ordering", L"\u6aa2\u8996\u6392\u5e8f"),
            Tr(L"Missing key", L"\u7f3a\u5931\u9375"),
            Tr(L"Transition", L"\u8f49\u5834"),
            Tr(L"Duration (ms)", L"\u6301\u7e8c\u6642\u9593\uff08\u6beb\u79d2\uff09"),
            Tr(L"Easing", L"\u7de9\u52d5"),
            Tr(L"Bar layout", L"\u9577\u689d\u6392\u5217"),
            Tr(L"Histogram", L"\u76f4\u65b9\u5716"),
            Tr(L"Histogram bins", L"\u76f4\u65b9\u5716\u5206\u7bb1\u6578"),
            Tr(L"Legend", L"\u5716\u4f8b"),
            Tr(L"Custom legend names", L"\u81ea\u8a02\u5716\u4f8b\u540d\u7a31")};
        using Page = StandaloneDatasetChartUI::Page;
        state->tabs = Add(window, WC_TABCONTROLW, L"", WS_TABSTOP, IdTabs);
        const auto tabLabels = StandaloneDatasetChartUI::TabLabels(GetUILanguage());
        for (int index = 0; index < 4; ++index)
        {
            TCITEMW item{TCIF_TEXT};
            item.pszText = const_cast<wchar_t*>(tabLabels[index]);
            SendMessageW(state->tabs, TCM_INSERTITEMW, index,
                reinterpret_cast<LPARAM>(&item));
        }
        TabCtrl_SetCurSel(state->tabs,
            static_cast<int>(state->model.activePage));
        const Page pages[]{Page::Mapping, Page::Mapping, Page::Mapping,
            Page::Series, Page::Series, Page::DataViews, Page::DataViews,
            Page::DataViews, Page::DataViews, Page::DataViews, Page::DataViews,
            Page::DataViews, Page::DataViews, Page::ChartOptions,
            Page::ChartOptions, Page::ChartOptions, Page::Series, Page::Series};
        for (int index = 0; index < 18; ++index)
            AddPageLabel(*state, pages[index], labels[index], 100 + index);
        state->source=AddPage(*state,Page::Mapping,WC_COMBOBOXW,L"",combo,IdSource);
        state->x=AddPage(*state,Page::Mapping,WC_COMBOBOXW,L"",combo,IdX);
        state->y=AddPage(*state,Page::Mapping,WC_COMBOBOXW,L"",combo,IdY);
        state->values=AddPage(*state,Page::Series,L"LISTBOX",L"",
            LBS_EXTENDEDSEL|WS_VSCROLL|WS_BORDER|WS_TABSTOP,IdValues,
            WS_EX_CLIENTEDGE);
        AddPageLabel(*state,Page::Series,Tr(L"Series / group", L"數列／分組"),118);
        state->partition=AddPage(*state,Page::Series,WC_COMBOBOXW,L"",combo,IdPartition);
        state->presentation=AddPage(*state,Page::Series,WC_COMBOBOXW,L"",combo,IdPresentation);
        state->tabType=AddPage(*state,Page::DataViews,WC_COMBOBOXW,L"",combo,IdTabType);
        state->dimension=AddPage(*state,Page::DataViews,WC_COMBOBOXW,L"",combo,IdDimension);
        state->view=AddPage(*state,Page::DataViews,WC_COMBOBOXW,L"",combo,IdView);
        state->ordering=AddPage(*state,Page::DataViews,WC_COMBOBOXW,L"",combo,IdOrdering);
        state->missing=AddPage(*state,Page::DataViews,WC_COMBOBOXW,L"",combo,IdMissing);
        state->transition=AddPage(*state,Page::DataViews,WC_COMBOBOXW,L"",combo,IdTransition);
        state->transitionDuration=AddPage(*state,Page::DataViews,L"EDIT",L"300",
            ES_NUMBER|WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,IdTransitionDuration,
            WS_EX_CLIENTEDGE);
        state->transitionEasing=AddPage(*state,Page::DataViews,WC_COMBOBOXW,L"",combo,IdTransitionEasing);
        state->bars=AddPage(*state,Page::ChartOptions,WC_COMBOBOXW,L"",combo,IdBars);
        state->histogram=AddPage(*state,Page::ChartOptions,WC_COMBOBOXW,L"",combo,IdHistogram);
        state->bins=AddPage(*state,Page::ChartOptions,L"EDIT",L"10",
            ES_NUMBER|WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,IdBins,
            WS_EX_CLIENTEDGE);
        state->legend=AddPage(*state,Page::Series,WC_COMBOBOXW,L"",combo,IdLegend);
        state->labels=AddPage(*state,Page::Series,L"EDIT",L"",
            ES_MULTILINE|WS_BORDER|WS_TABSTOP|WS_VSCROLL,IdLabels,
            WS_EX_CLIENTEDGE);
        state->sourceIdentity=AddPage(*state,Page::Mapping,L"STATIC",L"",
            SS_LEFT|SS_CENTERIMAGE,IdSourceIdentity);
        state->operations=AddPage(*state,Page::Mapping,L"BUTTON",
            Tr(L"Edit Data Operations...",
                L"\u7de8\u8f2f\u8cc7\u6599\u904b\u7b97\u2026"),
            BS_PUSHBUTTON|WS_TABSTOP,IdOperations);
        state->inspector=AddPage(*state,Page::Mapping,L"BUTTON",
            Tr(L"Open Pipeline Inspector...",
                L"\u958b\u555f\u8cc7\u6599\u7ba1\u7dda\u6aa2\u8996\u5668\u2026"),
            BS_PUSHBUTTON|WS_TABSTOP,IdInspector);
        state->pipeline=AddPage(*state,Page::Mapping,L"EDIT",L"",
            ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_BORDER,
            IdPipeline,WS_EX_CLIENTEDGE);
        state->preview=AddPage(*state,Page::Mapping,WC_LISTVIEWW,L"",
            LVS_REPORT|LVS_SHOWSELALWAYS|WS_BORDER,IdPreview,WS_EX_CLIENTEDGE);
        StyleList(state->preview);
        state->previewMeta=AddPage(*state,Page::Mapping,L"STATIC",L"",
            SS_LEFT|SS_CENTERIMAGE,IdPreviewMeta);
        state->status=Add(window,L"STATIC",L"",SS_LEFT,IdStatus);
        state->ok=Add(window,L"BUTTON",Tr(L"OK",L"\u78ba\u5b9a"),BS_DEFPUSHBUTTON,IdOk);
        state->cancel=Add(window,L"BUTTON",Tr(L"Cancel",L"\u53d6\u6d88"),BS_PUSHBUTTON,IdCancel);
        ComboAdd(state->source,Tr(L"Original Dataset",L"\u539f\u59cb\u8cc7\u6599\u96c6"),0);
        ComboAdd(state->source,Tr(L"Filtered Dataset",L"\u7be9\u9078\u5f8c\u8cc7\u6599\u96c6"),1);
        ComboAdd(state->source,Tr(L"Dataset with Derived Columns",L"\u542b\u884d\u751f\u6b04\u4f4d\u7684\u8cc7\u6599\u96c6"),2);
        ComboAdd(state->source,Tr(L"Grouped / Aggregated Result",L"\u5206\u7d44\uff0f\u5f59\u7e3d\u7d50\u679c"),3);
        SendMessageW(state->source,CB_SETCURSEL,
            static_cast<int>(state->candidate.mapping.source),0);
        ComboAdd(state->presentation,Tr(L"Combined",L"\u5408\u4f75"),0);ComboAdd(state->presentation,Tr(L"Tabbed",L"\u5206\u9801"),1);ComboAdd(state->presentation,Tr(L"Comparison",L"\u6bd4\u8f03"),2);
        SendMessageW(state->presentation,CB_SETCURSEL,static_cast<int>(state->candidate.mapping.parallelPresentationMode),0);
        ComboAdd(state->tabType,Tr(L"Series",L"\u6578\u5217"),0);ComboAdd(state->tabType,Tr(L"Data View",L"\u8cc7\u6599\u6aa2\u8996"),1);
        SendMessageW(state->tabType,CB_SETCURSEL,static_cast<int>(state->candidate.mapping.tabType),0);
        std::wstring sourceError;
        (void)RefreshResolvedDataset(*state, sourceError);
        ComboAdd(state->ordering,Tr(L"Source order",L"\u4f86\u6e90\u9806\u5e8f"),0);ComboAdd(state->ordering,Tr(L"Key ascending",L"\u9375\u503c\u905e\u589e"),1);
        SendMessageW(state->ordering,CB_SETCURSEL,static_cast<int>(state->candidate.mapping.dataViewOrdering),0);
        ComboAdd(state->missing,Tr(L"Exclude missing",L"\u6392\u9664\u7f3a\u5931\u503c"),0);ComboAdd(state->missing,Tr(L"Separate Missing tab",L"\u7f3a\u5931\u503c\u7368\u7acb\u5206\u9801"),1);
        SendMessageW(state->missing,CB_SETCURSEL,static_cast<int>(state->candidate.mapping.dataViewMissingKeyPolicy),0);
        ComboAdd(state->transition,Tr(L"Instant",L"\u7acb\u5373"),0);ComboAdd(state->transition,Tr(L"Crossfade",L"\u4ea4\u53c9\u6de1\u5316"),1);ComboAdd(state->transition,Tr(L"Slide",L"\u6ed1\u52d5"),2);ComboAdd(state->transition,Tr(L"Reveal",L"\u63ed\u793a"),3);
        SendMessageW(state->transition,CB_SETCURSEL,static_cast<int>(state->candidate.mapping.dataViewTransitionEffect),0);
        SetWindowTextW(state->transitionDuration,std::to_wstring(state->candidate.mapping.dataViewTransitionDurationMilliseconds).c_str());
        ComboAdd(state->transitionEasing,Tr(L"Linear",L"\u7dda\u6027"),0);ComboAdd(state->transitionEasing,Tr(L"Ease In",L"\u7de9\u5165"),1);ComboAdd(state->transitionEasing,Tr(L"Ease Out",L"\u7de9\u51fa"),2);ComboAdd(state->transitionEasing,Tr(L"Ease In Out",L"\u7de9\u5165\u7de9\u51fa"),3);
        SendMessageW(state->transitionEasing,CB_SETCURSEL,state->candidate.mapping.dataViewTransitionEasing,0);
        ComboAdd(state->bars,Tr(L"Grouped",L"\u7fa4\u7d44"),0);ComboAdd(state->bars,Tr(L"Stacked",L"\u5806\u758a"),1);
        SendMessageW(state->bars,CB_SETCURSEL,static_cast<int>(state->candidate.mapping.barLayoutMode),0);
        ComboAdd(state->histogram,Tr(L"Off",L"\u95dc\u9589"),0);ComboAdd(state->histogram,Tr(L"Frequency",L"\u983b\u6578"),1);ComboAdd(state->histogram,Tr(L"Relative frequency",L"\u76f8\u5c0d\u983b\u7387"),2);ComboAdd(state->histogram,Tr(L"Density",L"\u5bc6\u5ea6"),3);
        SendMessageW(state->histogram,CB_SETCURSEL,static_cast<int>(state->candidate.mapping.histogramMode),0);
        SetWindowTextW(state->bins,std::to_wstring(state->candidate.mapping.histogramBinCount).c_str());
        ComboAdd(state->legend,Tr(L"Auto",L"\u81ea\u52d5"),0);ComboAdd(state->legend,Tr(L"Custom",L"\u81ea\u8a02"),1);ComboAdd(state->legend,Tr(L"Hidden",L"\u96b1\u85cf"),2);
        SendMessageW(state->legend,CB_SETCURSEL,static_cast<int>(state->candidate.mapping.legendMode),0);
        std::wstring custom;
        for(const auto& item:state->candidate.mapping.seriesLabelOverrides){if(!custom.empty())custom+=L", ";custom+=Wide(item.displayName);}
        SetWindowTextW(state->labels,custom.c_str());
        state->initialized=true;
        ShowActivePage(*state);
        RefreshValidation(*state); Layout(*state); return 0;
    }
    case WM_SIZE: if(state)Layout(*state); return 0;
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
            info->ptMinTrackSize = {Scale(window, 720), Scale(window, 650)};
        }
        return 0;
    case WM_NOTIFY:
        if (state && reinterpret_cast<NMHDR*>(lParam)->hwndFrom == state->tabs &&
            reinterpret_cast<NMHDR*>(lParam)->code == TCN_SELCHANGE)
        {
            const int selected = TabCtrl_GetCurSel(state->tabs);
            if (selected >= 0 && selected < 4)
                state->model.SelectPage(
                    static_cast<StandaloneDatasetChartUI::Page>(selected));
            ShowActivePage(*state);
            Layout(*state);
            return 0;
        }
        break;
    case WM_COMMAND:
        if(!state || !state->initialized)break;
        if(LOWORD(wParam)==IdCancel){state->done=true;DestroyWindow(window);return 0;}
        if(LOWORD(wParam)==IdOk)
        {
            std::wstring error;
            if(ReadCandidate(*state,error)){state->accepted=state->candidate;state->done=true;DestroyWindow(window);}
            else SetWindowTextW(state->status,error.c_str());
            return 0;
        }
        if (LOWORD(wParam) == IdOperations && HIWORD(wParam) == BN_CLICKED)
        {
            if (const auto edited = ShowStandaloneDataOperationsDialog(
                    window, state->candidate))
            {
                state->candidate = *edited;
                std::wstring sourceError;
                if (!RefreshResolvedDataset(*state, sourceError))
                    SetWindowTextW(state->status, sourceError.c_str());
                RefreshValidation(*state);
            }
            return 0;
        }
        if (LOWORD(wParam) == IdInspector && HIWORD(wParam) == BN_CLICKED)
        {
            std::wstring candidateError;
            // Preserve an invalid persisted selection for inspection. Valid
            // controls are read first so the inspector sees the latest local
            // candidate, but failure never commits or silently repairs it.
            (void)ReadCandidate(*state, candidateError);
            if (const auto inspected = ShowStandaloneDataPipelineDialog(
                    window, state->candidate))
            {
                state->candidate = *inspected;
                std::wstring sourceError;
                (void)RefreshResolvedDataset(*state, sourceError);
                RefreshValidation(*state);
            }
            return 0;
        }
        // Focus, dropdown open/close and edit redraws do not change the mapping.
        if(HIWORD(wParam)!=CBN_SELCHANGE && HIWORD(wParam)!=EN_CHANGE)return 0;
        if (LOWORD(wParam) == IdSource && HIWORD(wParam) == CBN_SELCHANGE)
        {
            state->candidate.mapping.source = static_cast<
                DataModel::DatasetChartSource>(ComboData(state->source));
            std::wstring sourceError;
            if (!RefreshResolvedDataset(*state, sourceError))
                SetWindowTextW(state->status, sourceError.c_str());
        }
        if ((LOWORD(wParam) == IdX || LOWORD(wParam) == IdY) &&
            HIWORD(wParam) == CBN_SELCHANGE)
            RebuildAdditionalValueChoices(*state);
        RefreshValidation(*state); return 0;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, IsWindowEnabled(reinterpret_cast<HWND>(lParam))
            ? Workflow::WorkspaceUI::Current::Text : Workflow::WorkspaceUI::Current::DisabledText);
        SetBkColor(dc, Workflow::WorkspaceUI::Current::Panel);
        SetDCBrushColor(dc, Workflow::WorkspaceUI::Current::Panel);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, IsWindowEnabled(reinterpret_cast<HWND>(lParam))
            ? Workflow::WorkspaceUI::Current::Text : Workflow::WorkspaceUI::Current::DisabledText);
        SetBkColor(dc, Workflow::WorkspaceUI::Current::Input);
        SetDCBrushColor(dc, Workflow::WorkspaceUI::Current::Input);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    case WM_ERASEBKGND:
    {
        RECT client{}; GetClientRect(window, &client);
        HBRUSH brush = CreateSolidBrush(Workflow::WorkspaceUI::Current::Panel);
        FillRect(reinterpret_cast<HDC>(wParam), &client, brush);
        DeleteObject(brush);
        return 1;
    }
    case WM_CLOSE: if(state)state->done=true;DestroyWindow(window);return 0;
    case WM_DESTROY: if (state) state->window = nullptr; return 0;
    }
    return DefWindowProcW(window,message,wParam,lParam);
}
}

std::optional<Application::EditorStateSession::DatasetChartState>
ShowStandaloneDatasetChartDialog(HWND owner,
    const Application::EditorStateSession::DatasetChartState& current,
    int chartType, StandaloneDatasetChartUI::Page initialPage)
{
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc=Procedure;windowClass.hInstance=GetModuleHandleW(nullptr);
    windowClass.lpszClassName=kClassName;windowClass.hCursor=LoadCursorW(
        nullptr, MAKEINTRESOURCEW(32512));
    RegisterClassW(&windowClass);
    Session state;state.candidate=current;state.chartType=chartType;
    state.model.candidate=current;
    state.model.activePage=initialPage;
    const int dpi = owner ? static_cast<int>(GetDpiForWindow(owner)) : 96;
    HWND window=CreateWindowExW(WS_EX_DLGMODALFRAME,kClassName,
        Tr(L"Dataset chart settings",L"\u8cc7\u6599\u96c6\u5716\u8868\u8a2d\u5b9a"),
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_THICKFRAME|WS_VISIBLE,
        CW_USEDEFAULT,CW_USEDEFAULT,Workflow::WorkspaceUI::Scale(800,dpi),
        Workflow::WorkspaceUI::Scale(720,dpi),owner,nullptr,
        windowClass.hInstance,&state);
    if(!window)return std::nullopt;
    EnableWindow(owner,FALSE);
    MSG message{};
    while(!state.done&&GetMessageW(&message,nullptr,0,0)>0)
    {if(!IsDialogMessageW(window,&message)){TranslateMessage(&message);DispatchMessageW(&message);}}
    EnableWindow(owner,TRUE);SetForegroundWindow(owner);
    return state.accepted;
}
