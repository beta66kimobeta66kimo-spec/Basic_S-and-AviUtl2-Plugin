#define WIN32_LEAN_AND_MEAN
#include "Standalone/StandaloneDataOperationsDialog.h"

#include "UIStrings.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <commctrl.h>
#include <uxtheme.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cwchar>
#include <sstream>
#include <string>
#include <unordered_set>

namespace
{
using Page = StandaloneDataOperationsUI::Page;
using Kind = DataModel::DerivedColumnOperationKind;
constexpr wchar_t kClassName[] = L"BasicSStandaloneDataOperationsDialog";

enum : int
{
    IdTabs = 10, IdStatisticsColumn, IdStatisticsList,
    IdFilterEnabled, IdFilterColumn, IdFilterComparison, IdFilterOperand,
    IdFilterStatus, IdGroupEnabled, IdGroupDimension, IdGroupTarget,
    IdAggregation, IdGroupInterpretation, IdGroupList, IdDerivedEnabled,
    IdDerivedKind, IdDerivedFirst, IdDerivedSecond, IdDerivedConstant,
    IdDerivedName, IdDerivedAdd, IdDerivedRemove, IdOperationList,
    IdDerivedPreview, IdRefresh, IdDetails, IdDiagnostic, IdStatus, IdOk,
    IdCancel, IdFirstLabel = 200
};

const wchar_t* Tr(const wchar_t* en, const wchar_t* zh) noexcept
{ return GetUILanguage() == UILanguage::TraditionalChinese ? zh : en; }

std::wstring Wide(std::string_view text)
{
    if (text.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (size <= 0) return {};
    std::wstring value(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
        static_cast<int>(text.size()), value.data(), size);
    return value;
}

std::string Narrow(std::wstring_view text)
{
    if (text.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) return {};
    std::string value(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
        static_cast<int>(text.size()), value.data(), size, nullptr, nullptr);
    return value;
}

std::wstring Text(HWND control)
{
    const int length = GetWindowTextLengthW(control);
    std::wstring value(static_cast<std::size_t>(length) + 1, L'\0');
    if (length) GetWindowTextW(control, value.data(), length + 1);
    value.resize(static_cast<std::size_t>(length));
    return value;
}

int Scale(HWND window, int value)
{
    return Workflow::WorkspaceUI::Scale(value,
        static_cast<int>(GetDpiForWindow(window)));
}

struct Session
{
    StandaloneDataOperationsUI::DialogModel model;
    DataModel::TypedDataset baseDataset;
    std::optional<Application::EditorStateSession::DatasetChartState> accepted;
    HWND window{}, tabs{};
    HWND statisticsLabel{}, statisticsColumn{}, statisticsList{};
    HWND filterEnabled{}, filterColumnLabel{}, filterColumn{}, comparisonLabel{},
        filterComparison{}, operandLabel{}, filterOperand{}, filterStatus{};
    HWND groupEnabled{}, dimensionLabel{}, groupDimension{}, targetLabel{},
        groupTarget{}, aggregationLabel{}, aggregation{}, groupInterpretation{},
        groupList{};
    HWND derivedEnabled{}, kindLabel{}, derivedKind{}, firstLabel{},
        derivedFirst{}, secondLabel{}, derivedSecond{}, constantLabel{},
        derivedConstant{}, nameLabel{}, derivedName{}, derivedAdd{},
        derivedRemove{}, operationList{}, derivedPreview{};
    HWND refresh{}, details{}, diagnostic{}, status{}, ok{}, cancel{};
    std::array<std::vector<HWND>, 4> pageControls;
    bool detailsVisible = false;
    bool initialized = false;
    bool done = false;
    std::size_t nextOperationSerial = 1;
    std::optional<std::size_t> editingOperationIndex;
};

Session* State(HWND window) noexcept
{ return reinterpret_cast<Session*>(GetWindowLongPtrW(window, GWLP_USERDATA)); }

constexpr std::size_t PageIndex(Page page) noexcept
{ return static_cast<std::size_t>(page); }

HWND Add(HWND parent, const wchar_t* kind, const wchar_t* text, DWORD style,
    int id, DWORD extended = 0)
{
    const DWORD tabStyle = std::wcscmp(kind, L"STATIC") == 0 ? 0 : WS_TABSTOP;
    HWND result = CreateWindowExW(extended, kind, text,
        WS_CHILD | WS_VISIBLE | tabStyle | style, 0, 0, 1, 1, parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    SendMessageW(result, WM_SETFONT,
        reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    SetWindowTheme(result, L"DarkMode_Explorer", nullptr);
    return result;
}

HWND AddPage(Session& state, Page page, const wchar_t* kind,
    const wchar_t* text, DWORD style, int id, DWORD extended = 0)
{
    HWND result = Add(state.window, kind, text, style, id, extended);
    state.pageControls[PageIndex(page)].push_back(result);
    return result;
}

HWND AddLabel(Session& state, Page page, const wchar_t* text, int id)
{ return AddPage(state, page, L"STATIC", text, SS_LEFT | SS_CENTERIMAGE, id); }

void AddCombo(HWND combo, const wchar_t* text, LPARAM data)
{
    const auto index = SendMessageW(combo, CB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(text));
    if (index >= 0) SendMessageW(combo, CB_SETITEMDATA, index, data);
}

int ComboData(HWND combo, int fallback = 0)
{
    const auto index = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (index < 0) return fallback;
    const auto data = SendMessageW(combo, CB_GETITEMDATA, index, 0);
    return data == CB_ERR ? fallback : static_cast<int>(data);
}

void SelectComboData(HWND combo, int value)
{
    const auto count = SendMessageW(combo, CB_GETCOUNT, 0, 0);
    for (LRESULT index = 0; index < count; ++index)
        if (SendMessageW(combo, CB_GETITEMDATA, index, 0) == value)
        { SendMessageW(combo, CB_SETCURSEL, index, 0); return; }
}

std::optional<std::size_t> FindColumn(
    const DataModel::TypedDataset& dataset, const std::string& id)
{
    for (std::size_t index = 0; index < dataset.columns.size(); ++index)
        if (dataset.columns[index].id == id) return index;
    return std::nullopt;
}

std::optional<std::size_t> ColumnFromCombo(const Session& state, HWND combo)
{
    const int index = ComboData(combo, -1);
    if (index < 0 || static_cast<std::size_t>(index) >=
            state.model.candidate.dataset.columns.size()) return std::nullopt;
    return static_cast<std::size_t>(index);
}

std::optional<std::string> SelectedColumnId(const Session& state, HWND combo)
{
    const auto index = ColumnFromCombo(state, combo);
    if (!index) return std::nullopt;
    return state.model.candidate.dataset.columns[*index].id;
}

bool Checked(HWND control) noexcept
{ return SendMessageW(control, BM_GETCHECK, 0, 0) == BST_CHECKED; }

bool ParseDouble(HWND control, double& value)
{
    const auto text = Text(control);
    wchar_t* end = nullptr;
    value = std::wcstod(text.c_str(), &end);
    return end && end != text.c_str() && *end == L'\0' && std::isfinite(value);
}

void SetStatus(Session& state, const std::wstring& status,
    const std::wstring& diagnostic = {})
{
    SetWindowTextW(state.status, status.c_str());
    SetWindowTextW(state.diagnostic,
        diagnostic.empty() ? status.c_str() : diagnostic.c_str());
}

void ClearList(HWND list) { ListView_DeleteAllItems(list); }

void AddListRow(HWND list, int row, std::initializer_list<std::wstring> values)
{
    auto value = values.begin();
    if (value == values.end()) return;
    LVITEMW item{};
    item.mask = LVIF_TEXT;
    item.iItem = row;
    item.pszText = const_cast<wchar_t*>(value->c_str());
    const int inserted = static_cast<int>(SendMessageW(list,
        LVM_INSERTITEMW, 0, reinterpret_cast<LPARAM>(&item)));
    for (int column = 1; ++value != values.end(); ++column)
    {
        LVITEMW subitem{};
        subitem.iSubItem = column;
        subitem.pszText = const_cast<wchar_t*>(value->c_str());
        SendMessageW(list, LVM_SETITEMTEXTW, inserted,
            reinterpret_cast<LPARAM>(&subitem));
    }
}

void AddListColumn(HWND list, int index, const wchar_t* label, int width)
{
    LVCOLUMNW column{};
    column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    column.pszText = const_cast<wchar_t*>(label);
    column.cx = width;
    column.iSubItem = index;
    SendMessageW(list, LVM_INSERTCOLUMNW, index,
        reinterpret_cast<LPARAM>(&column));
}

void StyleList(HWND list)
{
    ListView_SetExtendedListViewStyle(list,
        LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES);
    ListView_SetBkColor(list, Workflow::WorkspaceUI::Input);
    ListView_SetTextBkColor(list, Workflow::WorkspaceUI::Input);
    ListView_SetTextColor(list, Workflow::WorkspaceUI::Text);
}

const wchar_t* StatisticLabel(
    StandaloneDataOperationsUI::StatisticsValue::Field field)
{
    using Field = StandaloneDataOperationsUI::StatisticsValue::Field;
    switch (field)
    {
    case Field::Total: return Tr(L"Total observations", L"\u7e3d\u89c0\u6e2c\u6578");
    case Field::Valid: return Tr(L"Valid observations", L"\u6709\u6548\u89c0\u6e2c\u6578");
    case Field::Missing: return Tr(L"Missing observations", L"\u907a\u6f0f\u89c0\u6e2c\u6578");
    case Field::NonFinite: return Tr(L"Non-finite observations", L"\u975e\u6709\u9650\u89c0\u6e2c\u6578");
    case Field::Sum: return Tr(L"Sum", L"\u7e3d\u548c");
    case Field::Mean: return Tr(L"Mean", L"\u5e73\u5747\u6578");
    case Field::Median: return Tr(L"Median", L"\u4e2d\u4f4d\u6578");
    case Field::Minimum: return Tr(L"Minimum", L"\u6700\u5c0f\u503c");
    case Field::Maximum: return Tr(L"Maximum", L"\u6700\u5927\u503c");
    case Field::Range: return Tr(L"Range", L"\u5168\u8ddd");
    case Field::PopulationVariance: return Tr(L"Population variance", L"\u6bcd\u9ad4\u8b8a\u7570\u6578");
    case Field::SampleVariance: return Tr(L"Sample variance", L"\u6a23\u672c\u8b8a\u7570\u6578");
    case Field::PopulationStandardDeviation: return Tr(L"Population standard deviation", L"\u6bcd\u9ad4\u6a19\u6e96\u5dee");
    case Field::SampleStandardDeviation: return Tr(L"Sample standard deviation", L"\u6a23\u672c\u6a19\u6e96\u5dee");
    case Field::Q1: return L"Q1";
    case Field::Q2: return Tr(L"Median / Q2", L"\u4e2d\u4f4d\u6578 / Q2");
    case Field::Q3: return L"Q3";
    }
    return L"";
}

std::wstring CellText(const DataModel::DatasetCell& cell)
{
    if (cell.HasFiniteValue())
        return StandaloneDataOperationsUI::FormatNumber(cell.value);
    if (cell.status == DataModel::DatasetCellStatus::Missing)
        return Tr(L"Missing", L"\u907a\u6f0f");
    if (cell.status == DataModel::DatasetCellStatus::Undefined)
        return Tr(L"Undefined", L"\u672a\u5b9a\u7fa9");
    if (cell.status == DataModel::DatasetCellStatus::PositiveInfinity) return L"+Infinity";
    if (cell.status == DataModel::DatasetCellStatus::NegativeInfinity) return L"-Infinity";
    if (cell.HasTemporalValue()) return std::to_wstring(cell.temporalValue);
    if (cell.HasCategoryValue() || cell.HasTextValue()) return Wide(cell.textValue);
    return Tr(L"Unavailable", L"\u7121\u6cd5\u8a08\u7b97");
}

DataModel::DatasetCell OperandFor(const DataModel::DatasetColumn& column,
    const std::wstring& text, bool& valid)
{
    valid = true;
    if (column.valueType == DataModel::DatasetValueType::Numeric)
    {
        wchar_t* end = nullptr;
        const double number = std::wcstod(text.c_str(), &end);
        valid = end && end != text.c_str() && *end == L'\0' && std::isfinite(number);
        return valid ? DataModel::DatasetCell::Finite(number) : DataModel::DatasetCell{};
    }
    if (column.valueType == DataModel::DatasetValueType::Temporal)
    {
        wchar_t* end = nullptr;
        const auto number = std::wcstoll(text.c_str(), &end, 10);
        valid = end && end != text.c_str() && *end == L'\0';
        return valid ? DataModel::DatasetCell::Temporal(number) : DataModel::DatasetCell{};
    }
    const auto value = Narrow(text);
    valid = !value.empty();
    return column.valueType == DataModel::DatasetValueType::Textual
        ? DataModel::DatasetCell::Text(value)
        : DataModel::DatasetCell::Category(value);
}

std::wstring SelectedComboText(HWND combo)
{
    const int selected = static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0));
    if (selected < 0) return {};
    const int length = static_cast<int>(SendMessageW(combo, CB_GETLBTEXTLEN,
        static_cast<WPARAM>(selected), 0));
    std::wstring value(static_cast<std::size_t>((std::max)(length, 0)) + 1, L'\0');
    SendMessageW(combo, CB_GETLBTEXT, static_cast<WPARAM>(selected),
        reinterpret_cast<LPARAM>(value.data()));
    value.resize(static_cast<std::size_t>((std::max)(length, 0)));
    return value;
}

void PopulateColumnCombo(Session& state, HWND combo, bool numericOnly,
    const std::optional<std::string>& preferred = std::nullopt)
{
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    int preferredIndex = -1;
    for (std::size_t index = 0; index < state.model.candidate.dataset.columns.size(); ++index)
    {
        const auto& column = state.model.candidate.dataset.columns[index];
        if (numericOnly && column.valueType != DataModel::DatasetValueType::Numeric)
            continue;
        const auto display = Wide(column.displayName);
        const int added = static_cast<int>(SendMessageW(combo, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(display.c_str())));
        if (added >= 0)
        {
            SendMessageW(combo, CB_SETITEMDATA, added, static_cast<LPARAM>(index));
            if (preferred && column.id == *preferred) preferredIndex = added;
        }
    }
    const int count = static_cast<int>(SendMessageW(combo, CB_GETCOUNT, 0, 0));
    if (count > 0) SendMessageW(combo, CB_SETCURSEL,
        preferredIndex >= 0 ? preferredIndex : 0, 0);
}

void RepopulateColumnCombos(Session& state)
{
    const std::array<std::pair<HWND, bool>, 6> combos{{
        {state.statisticsColumn, true}, {state.filterColumn, false},
        {state.groupDimension, false}, {state.groupTarget, true},
        {state.derivedFirst, true}, {state.derivedSecond, true}}};
    std::array<std::optional<std::string>, 6> selected{};
    for (std::size_t index = 0; index < combos.size(); ++index)
        selected[index] = SelectedColumnId(state, combos[index].first);
    for (std::size_t index = 0; index < combos.size(); ++index)
        PopulateColumnCombo(state, combos[index].first, combos[index].second,
            selected[index]);
}

DataModel::TypedDataset ExtractBaseDataset(
    const Application::EditorStateSession::DatasetChartState& candidate)
{
    auto base = candidate.dataset;
    std::unordered_set<std::string> outputs, operationIds;
    for (const auto& operation : candidate.operations)
    {
        outputs.insert(operation.outputColumnId);
        operationIds.insert(operation.operationId);
    }
    if (outputs.empty()) return base;
    std::vector<std::size_t> retained;
    std::vector<DataModel::DatasetColumn> columns;
    for (std::size_t index = 0; index < base.columns.size(); ++index)
        if (!outputs.contains(base.columns[index].id))
        { retained.push_back(index); columns.push_back(base.columns[index]); }
    for (auto& row : base.rows)
    {
        std::vector<DataModel::DatasetCell> cells;
        for (const auto index : retained)
            if (index < row.cells.size()) cells.push_back(row.cells[index]);
        row.cells = std::move(cells);
    }
    base.columns = std::move(columns);
    std::erase_if(base.lineage, [&](const auto& entry)
        { return operationIds.contains(entry.transformationId); });
    if (base.lineage.empty()) base.origin = DataModel::DatasetOrigin::Raw;
    return base;
}

void UpdateAvailability(Session& state);
void Layout(Session& state);
bool PreviewDerived(Session& state,
    std::optional<DataModel::DatasetOperationSpecification>* output = nullptr);
bool RebuildOperations(Session& state,
    const std::vector<DataModel::DatasetOperationSpecification>& operations,
    DataModel::TypedDataset& rebuilt, std::wstring& diagnostic);

void RefreshOperationList(Session& state)
{
    ClearList(state.operationList);
    int row = 0;
    for (const auto& operation : state.model.candidate.operations)
    {
        std::wstring description;
        if (!operation.inputColumnIds.empty())
            if (const auto column = FindColumn(state.model.candidate.dataset,
                    operation.inputColumnIds.front()))
                description = Wide(state.model.candidate.dataset.columns[*column].displayName);
        description += L"  \u2192  " + Wide(operation.outputDisplayName);
        const int displayIndex = row + 1;
        AddListRow(state.operationList, row++, {
            std::to_wstring(displayIndex), description});
    }
}

void LoadDerivedOperation(Session& state, std::size_t index)
{
    if (index >= state.model.candidate.operations.size()) return;
    const auto& operation = state.model.candidate.operations[index];
    state.editingOperationIndex = index;
    SendMessageW(state.derivedEnabled, BM_SETCHECK, BST_CHECKED, 0);
    SelectComboData(state.derivedKind, static_cast<int>(operation.kind));
    if (!operation.inputColumnIds.empty())
        if (const auto column = FindColumn(state.model.candidate.dataset,
                operation.inputColumnIds[0]))
            SelectComboData(state.derivedFirst, static_cast<int>(*column));
    if (operation.inputColumnIds.size() > 1)
        if (const auto column = FindColumn(state.model.candidate.dataset,
                operation.inputColumnIds[1]))
            SelectComboData(state.derivedSecond, static_cast<int>(*column));
    const auto constant = StandaloneDataOperationsUI::FormatNumber(
        operation.constant);
    SetWindowTextW(state.derivedConstant, constant.c_str());
    SetWindowTextW(state.derivedName,
        Wide(operation.outputDisplayName).c_str());
    SetWindowTextW(state.derivedAdd,
        Tr(L"Update operation", L"\u66f4\u65b0\u904b\u7b97"));
    UpdateAvailability(state);
    Layout(state);
    PreviewDerived(state);
}

bool RefreshStatistics(Session& state)
{
    const auto source = SelectedColumnId(state, state.statisticsColumn);
    if (!source)
    { SetStatus(state, Tr(L"Select a numeric statistics column.", L"\u8acb\u9078\u64c7\u6578\u503c\u7d71\u8a08\u6b04\u4f4d\u3002")); return false; }
    const auto result = DataModel::ComputeDescriptiveStatistics(
        state.model.candidate.dataset, *source);
    if (!result.IsReady())
    { SetStatus(state, Tr(L"Statistics are unavailable.", L"\u7121\u6cd5\u8a08\u7b97\u7d71\u8a08\u7d50\u679c\u3002"), Wide(result.diagnostic)); return false; }
    ClearList(state.statisticsList);
    int index = 0;
    for (const auto& row : StandaloneDataOperationsUI::BuildStatisticsValues(result))
        AddListRow(state.statisticsList, index++, {StatisticLabel(row.field),
            row.available ? row.value : Tr(L"Unavailable", L"\u7121\u6cd5\u8a08\u7b97")});
    SetStatus(state, Tr(L"Statistics preview is current. Type-7 quantiles are used.",
        L"\u7d71\u8a08\u9810\u89bd\u5df2\u66f4\u65b0\uff0c\u5206\u4f4d\u6578\u4f7f\u7528 Type-7 \u5b9a\u7fa9\u3002"), Wide(result.diagnostic));
    return true;
}

bool RefreshFilter(Session& state)
{
    if (!Checked(state.filterEnabled))
    {
        state.model.candidate.filter.reset();
        const auto message = Tr(L"Filtering is disabled; all rows remain selected.",
            L"\u7be9\u9078\u5df2\u505c\u7528\uff0c\u4fdd\u7559\u5168\u90e8\u8cc7\u6599\u5217\u3002");
        SetWindowTextW(state.filterStatus, message);
        SetStatus(state, message);
        return true;
    }
    const auto columnIndex = ColumnFromCombo(state, state.filterColumn);
    if (!columnIndex) return false;
    DataModel::DatasetFilterSpecification specification;
    specification.columnId = state.model.candidate.dataset.columns[*columnIndex].id;
    specification.comparison = static_cast<DataModel::DatasetFilterComparison>(
        ComboData(state.filterComparison));
    bool operandValid = true;
    if (specification.comparison != DataModel::DatasetFilterComparison::IsMissing &&
        specification.comparison != DataModel::DatasetFilterComparison::IsNotMissing)
        specification.operand = OperandFor(
            state.model.candidate.dataset.columns[*columnIndex],
            Text(state.filterOperand), operandValid);
    if (!operandValid)
    {
        const auto message = Tr(L"The filter value is incompatible with the column type.",
            L"\u7be9\u9078\u503c\u8207\u6b04\u4f4d\u985e\u578b\u4e0d\u76f8\u5bb9\u3002");
        SetWindowTextW(state.filterStatus, message);
        SetStatus(state, message);
        return false;
    }
    const auto result = DataModel::FilterDatasetRows(
        state.model.candidate.dataset, specification);
    if (!result.IsReady())
    { SetStatus(state, Tr(L"Filter validation failed.", L"\u7be9\u9078\u689d\u4ef6\u9a57\u8b49\u5931\u6557\u3002"), Wide(result.diagnostic)); return false; }
    state.model.candidate.filter = std::move(specification);
    std::wostringstream message;
    message << Tr(L"Selected rows: ", L"\u9078\u53d6\u8cc7\u6599\u5217\uff1a")
        << result.sourceRowIds.size() << L" / " << state.model.candidate.dataset.rows.size();
    SetWindowTextW(state.filterStatus, message.str().c_str());
    SetStatus(state, Tr(L"Valid filter candidate; canonical data is unchanged.",
        L"\u7be9\u9078\u5019\u9078\u8a2d\u5b9a\u6709\u6548\uff1b\u6b63\u5f0f\u8cc7\u6599\u5c1a\u672a\u8b8a\u66f4\u3002"), Wide(result.diagnostic));
    return true;
}

bool RefreshGrouping(Session& state)
{
    ClearList(state.groupList);
    if (!Checked(state.groupEnabled))
    {
        state.model.candidate.grouping.reset();
        const auto message = Tr(L"Grouping is disabled.", L"\u5206\u7d44\u5df2\u505c\u7528\u3002");
        SetWindowTextW(state.groupInterpretation, message);
        SetStatus(state, message);
        return true;
    }
    const auto dimension = ColumnFromCombo(state, state.groupDimension);
    const auto target = ColumnFromCombo(state, state.groupTarget);
    if (!dimension || !target) return false;
    DataModel::DatasetGroupingSpecification specification{
        state.model.candidate.dataset.columns[*dimension].id,
        state.model.candidate.dataset.columns[*target].id,
        static_cast<DataModel::DatasetAggregationKind>(ComboData(state.aggregation)), false};
    const auto result = DataModel::AggregateDatasetGroups(
        state.model.candidate.dataset, specification);
    if (!result.IsReady())
    { SetStatus(state, Tr(L"Grouping validation failed.", L"\u5206\u7d44\u8a2d\u5b9a\u9a57\u8b49\u5931\u6557\u3002"), Wide(result.diagnostic)); return false; }
    state.model.candidate.grouping = std::move(specification);
    std::wostringstream interpretation;
    interpretation << Tr(L"For each ", L"\u5c0d\u6bcf\u500b ")
        << SelectedComboText(state.groupDimension)
        << Tr(L" group, calculate ", L" \u7fa4\u7d44\uff0c\u8a08\u7b97 ")
        << SelectedComboText(state.aggregation) << L" ("
        << SelectedComboText(state.groupTarget) << L").";
    SetWindowTextW(state.groupInterpretation, interpretation.str().c_str());
    int row = 0;
    for (const auto& group : result.groups)
        AddListRow(state.groupList, row++, {Wide(group.displayLabel),
            std::to_wstring(group.sourceRowIds.size()), CellText(group.value)});
    SetStatus(state, Tr(L"Grouped preview is current; chart mapping is unchanged.",
        L"\u5206\u7d44\u9810\u89bd\u5df2\u66f4\u65b0\uff1b\u5716\u8868\u5c0d\u61c9\u672a\u8b8a\u66f4\u3002"), Wide(result.diagnostic));
    return true;
}

std::optional<DataModel::DatasetOperationSpecification> BuildDerivedSpec(
    Session& state, std::wstring& diagnostic)
{
    const auto first = ColumnFromCombo(state, state.derivedFirst);
    if (!first)
    { diagnostic = Tr(L"Select the first numeric input column.", L"\u8acb\u9078\u64c7\u7b2c\u4e00\u500b\u6578\u503c\u8f38\u5165\u6b04\u4f4d\u3002"); return std::nullopt; }
    DataModel::DatasetOperationSpecification specification;
    specification.kind = static_cast<Kind>(ComboData(state.derivedKind));
    specification.inputColumnIds.push_back(
        state.model.candidate.dataset.columns[*first].id);
    const auto fields = StandaloneDataOperationsUI::FieldsForDerivedOperation(
        specification.kind);
    if (fields.secondColumn)
    {
        const auto second = ColumnFromCombo(state, state.derivedSecond);
        if (!second)
        { diagnostic = Tr(L"Select the second numeric input column.", L"\u8acb\u9078\u64c7\u7b2c\u4e8c\u500b\u6578\u503c\u8f38\u5165\u6b04\u4f4d\u3002"); return std::nullopt; }
        specification.inputColumnIds.push_back(
            state.model.candidate.dataset.columns[*second].id);
    }
    if (fields.constant && !ParseDouble(state.derivedConstant, specification.constant))
    { diagnostic = Tr(L"Enter a finite constant.", L"\u8acb\u8f38\u5165\u6709\u9650\u7684\u5e38\u6578\u3002"); return std::nullopt; }
    specification.outputDisplayName = Narrow(Text(state.derivedName));
    if (specification.outputDisplayName.empty())
    { diagnostic = Tr(L"Enter an output column name.", L"\u8acb\u8f38\u5165\u8f38\u51fa\u6b04\u4f4d\u540d\u7a31\u3002"); return std::nullopt; }
    std::size_t serial = state.nextOperationSerial;
    do
    {
        specification.operationId = "derive." + std::to_string(serial);
        specification.outputColumnId = "derived." + std::to_string(serial++);
    }
    while (FindColumn(state.model.candidate.dataset,
        specification.outputColumnId).has_value());
    return specification;
}

bool PreviewDerived(Session& state,
    std::optional<DataModel::DatasetOperationSpecification>* output)
{
    ClearList(state.derivedPreview);
    if (!Checked(state.derivedEnabled))
    { SetStatus(state, Tr(L"Derived operation entry is disabled.", L"\u65b0\u589e\u884d\u751f\u904b\u7b97\u5df2\u505c\u7528\u3002")); return true; }
    std::wstring diagnostic;
    auto specification = BuildDerivedSpec(state, diagnostic);
    if (!specification) { SetStatus(state, diagnostic); return false; }
    const auto result = DataModel::DeriveDatasetColumn(
        state.model.candidate.dataset, *specification);
    if (!result.IsReady())
    { SetStatus(state, Tr(L"Derived operation validation failed.", L"\u884d\u751f\u904b\u7b97\u9a57\u8b49\u5931\u6557\u3002"), Wide(result.diagnostic)); return false; }
    const auto sourceIndex = FindColumn(state.model.candidate.dataset,
        specification->inputColumnIds.front());
    const std::size_t resultIndex = result.dataset.columns.size() - 1;
    const std::size_t limit = (std::min<std::size_t>)(result.dataset.rows.size(), 200);
    for (std::size_t index = 0; index < limit; ++index)
        AddListRow(state.derivedPreview, static_cast<int>(index), {
            std::to_wstring(result.dataset.rows[index].stableId),
            sourceIndex ? CellText(state.model.candidate.dataset.rows[index].cells[*sourceIndex]) : L"",
            CellText(result.dataset.rows[index].cells[resultIndex])});
    SetStatus(state, Tr(L"Derived preview is valid; Add operation keeps it in the candidate.",
        L"\u884d\u751f\u9810\u89bd\u6709\u6548\uff1b\u6309\u300c\u65b0\u589e\u904b\u7b97\u300d\u624d\u6703\u52a0\u5165\u5019\u9078\u5167\u5bb9\u3002"), Wide(result.diagnostic));
    if (output) *output = std::move(*specification);
    return true;
}

bool AddDerivedOperation(Session& state)
{
    std::optional<DataModel::DatasetOperationSpecification> specification;
    if (!PreviewDerived(state, &specification) || !specification) return false;
    auto operations = state.model.candidate.operations;
    const bool updating = state.editingOperationIndex &&
        *state.editingOperationIndex < operations.size();
    if (updating)
    {
        if (!StandaloneDataOperationsUI::ReplaceOperationPreservingIdentity(
                operations, *state.editingOperationIndex, *specification))
            return false;
    }
    else
        operations.push_back(*specification);
    DataModel::TypedDataset rebuilt;
    std::wstring diagnostic;
    if (!RebuildOperations(state, operations, rebuilt, diagnostic))
    {
        SetStatus(state, Tr(L"The operation sequence is invalid.",
            L"\u904b\u7b97\u9806\u5e8f\u7121\u6548\u3002"), diagnostic);
        return false;
    }
    if (!updating) ++state.nextOperationSerial;
    state.model.candidate.dataset = std::move(rebuilt);
    state.model.candidate.operations = std::move(operations);
    state.editingOperationIndex.reset();
    SetWindowTextW(state.derivedAdd,
        Tr(L"Add operation", L"\u65b0\u589e\u904b\u7b97"));
    RepopulateColumnCombos(state);
    RefreshOperationList(state);
    SetStatus(state, updating
        ? Tr(L"Operation updated in the local candidate. Main Apply is still required.",
            L"\u904b\u7b97\u5df2\u5728\u672c\u5730\u5019\u9078\u5167\u5bb9\u4e2d\u66f4\u65b0\uff1b\u4ecd\u9700\u4e3b\u7de8\u8f2f\u5668\u300c\u5957\u7528\u300d\u3002")
        : Tr(L"Operation added to the local candidate. Main Apply is still required.",
            L"\u904b\u7b97\u5df2\u52a0\u5165\u672c\u5730\u5019\u9078\u5167\u5bb9\uff1b\u4ecd\u9700\u4e3b\u7de8\u8f2f\u5668\u300c\u5957\u7528\u300d\u3002"));
    return true;
}

bool RebuildOperations(Session& state,
    const std::vector<DataModel::DatasetOperationSpecification>& operations,
    DataModel::TypedDataset& rebuilt, std::wstring& diagnostic)
{
    rebuilt = state.baseDataset;
    for (const auto& operation : operations)
    {
        const auto result = DataModel::DeriveDatasetColumn(rebuilt, operation);
        if (!result.IsReady()) { diagnostic = Wide(result.diagnostic); return false; }
        rebuilt = result.dataset;
    }
    const auto contains = [&](const std::string& id)
        { return FindColumn(rebuilt, id).has_value(); };
    if (state.model.candidate.filter &&
        !contains(state.model.candidate.filter->columnId))
    { diagnostic = Tr(L"The filter depends on the removed column.", L"\u7be9\u9078\u689d\u4ef6\u4f9d\u8cf4\u5df2\u79fb\u9664\u7684\u6b04\u4f4d\u3002"); return false; }
    if (state.model.candidate.grouping &&
        (!contains(state.model.candidate.grouping->dimensionColumnId) ||
         !contains(state.model.candidate.grouping->valueColumnId)))
    { diagnostic = Tr(L"Grouping depends on the removed column.", L"\u5206\u7d44\u8a2d\u5b9a\u4f9d\u8cf4\u5df2\u79fb\u9664\u7684\u6b04\u4f4d\u3002"); return false; }
    return true;
}

bool RemoveDerivedOperation(Session& state)
{
    const int selected = ListView_GetNextItem(state.operationList, -1, LVNI_SELECTED);
    if (selected < 0 || static_cast<std::size_t>(selected) >=
            state.model.candidate.operations.size())
    { SetStatus(state, Tr(L"Select an operation to remove.", L"\u8acb\u9078\u64c7\u8981\u79fb\u9664\u7684\u904b\u7b97\u3002")); return false; }
    auto operations = state.model.candidate.operations;
    operations.erase(operations.begin() + selected);
    DataModel::TypedDataset rebuilt;
    std::wstring diagnostic;
    if (!RebuildOperations(state, operations, rebuilt, diagnostic))
    { SetStatus(state, Tr(L"Another candidate setting depends on this operation.", L"\u5176\u4ed6\u5019\u9078\u8a2d\u5b9a\u4ecd\u4f9d\u8cf4\u6b64\u904b\u7b97\u3002"), diagnostic); return false; }
    state.model.candidate.operations = std::move(operations);
    state.model.candidate.dataset = std::move(rebuilt);
    state.editingOperationIndex.reset();
    SetWindowTextW(state.derivedAdd,
        Tr(L"Add operation", L"\u65b0\u589e\u904b\u7b97"));
    RepopulateColumnCombos(state);
    RefreshOperationList(state);
    ClearList(state.derivedPreview);
    SetStatus(state, Tr(L"Operation removed from the local candidate.", L"\u904b\u7b97\u5df2\u5f9e\u672c\u5730\u5019\u9078\u5167\u5bb9\u79fb\u9664\u3002"));
    return true;
}

void UpdateAvailability(Session& state)
{
    const bool filter = Checked(state.filterEnabled);
    EnableWindow(state.filterColumn, filter);
    EnableWindow(state.filterComparison, filter);
    EnableWindow(state.filterOperand, filter && ComboData(state.filterComparison) <
        static_cast<int>(DataModel::DatasetFilterComparison::IsMissing));
    const bool group = Checked(state.groupEnabled);
    EnableWindow(state.groupDimension, group);
    EnableWindow(state.groupTarget, group);
    EnableWindow(state.aggregation, group);
    const bool derived = Checked(state.derivedEnabled);
    const auto fields = StandaloneDataOperationsUI::FieldsForDerivedOperation(
        static_cast<Kind>(ComboData(state.derivedKind)));
    for (HWND control : {state.derivedKind, state.derivedFirst,
             state.derivedName, state.derivedAdd}) EnableWindow(control, derived);
    const bool derivedPage = state.model.activePage == Page::Derived;
    ShowWindow(state.secondLabel,
        derivedPage && fields.secondColumn ? SW_SHOW : SW_HIDE);
    ShowWindow(state.derivedSecond,
        derivedPage && fields.secondColumn ? SW_SHOW : SW_HIDE);
    ShowWindow(state.constantLabel,
        derivedPage && fields.constant ? SW_SHOW : SW_HIDE);
    ShowWindow(state.derivedConstant,
        derivedPage && fields.constant ? SW_SHOW : SW_HIDE);
    EnableWindow(state.derivedSecond, derived && fields.secondColumn);
    EnableWindow(state.derivedConstant, derived && fields.constant);
}

bool RefreshActive(Session& state)
{
    switch (state.model.activePage)
    {
    case Page::Statistics: return RefreshStatistics(state);
    case Page::Filtering: return RefreshFilter(state);
    case Page::Grouping: return RefreshGrouping(state);
    case Page::Derived: return PreviewDerived(state);
    }
    return false;
}

bool ValidateCandidateControls(Session& state)
{
    // Statistics is derived-only presentation, and a not-yet-added derived
    // draft is intentionally noncommittal. Filter/group controls, however,
    // represent candidate state and must both be valid before it is returned.
    if (!RefreshFilter(state)) return false;
    if (!RefreshGrouping(state)) return false;
    return true;
}

void ShowActivePage(Session& state)
{
    for (std::size_t page = 0; page < state.pageControls.size(); ++page)
        for (HWND control : state.pageControls[page])
            ShowWindow(control,
                StandaloneDataOperationsUI::IsPageControlVisible(
                    state.model.activePage, static_cast<Page>(page))
                    ? SW_SHOW : SW_HIDE);
    UpdateAvailability(state);
}

void Move(HWND control, int x, int y, int width, int height)
{
    SetWindowPos(control, nullptr, x, y, (std::max)(width, 1),
        (std::max)(height, 1), SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
}

void Layout(Session& state)
{
    RECT client{};
    GetClientRect(state.window, &client);
    const int margin = Scale(state.window, 14), gap = Scale(state.window, 8);
    const int row = Scale(state.window, 27), buttonHeight = Scale(state.window, 29);
    const int labelWidth = Scale(state.window, 176), buttonWidth = Scale(state.window, 120);
    const int bottom = client.bottom - margin - buttonHeight;
    const int statusHeight = Scale(state.window, 24);
    const int detailsHeight = state.detailsVisible ? Scale(state.window, 88) : 0;
    const int detailsY = bottom - gap - detailsHeight;
    const int statusY = detailsY - gap - statusHeight;
    const int tabBottom = statusY - gap;
    Move(state.tabs, margin, margin, client.right - margin * 2, tabBottom - margin);
    RECT page{margin, margin, client.right - margin, tabBottom};
    TabCtrl_AdjustRect(state.tabs, FALSE, &page);
    page.left += gap; page.right -= gap; page.top += gap; page.bottom -= gap;
    auto pair = [&](HWND label, HWND control, int& y, bool comboBox)
    {
        const auto geometry = StandaloneDataOperationsUI::CalculateFieldRow(
            page.left, page.right, y, labelWidth, row, gap,
            Scale(state.window, 120), comboBox);
        Move(label, geometry.label.x, geometry.label.y,
            geometry.label.width, geometry.label.height);
        Move(control, geometry.control.x, geometry.control.y,
            geometry.control.width, geometry.control.height);
        y = geometry.nextY;
    };
    int y = page.top;
    pair(state.statisticsLabel, state.statisticsColumn, y, true);
    Move(state.statisticsList, page.left, y, page.right - page.left, page.bottom - y);
    y = page.top;
    Move(state.filterEnabled, page.left, y, page.right - page.left, row); y += row + gap;
    pair(state.filterColumnLabel, state.filterColumn, y, true);
    pair(state.comparisonLabel, state.filterComparison, y, true);
    pair(state.operandLabel, state.filterOperand, y, false);
    Move(state.filterStatus, page.left, y, page.right - page.left, page.bottom - y);
    y = page.top;
    Move(state.groupEnabled, page.left, y, page.right - page.left, row); y += row + gap;
    pair(state.dimensionLabel, state.groupDimension, y, true);
    pair(state.targetLabel, state.groupTarget, y, true);
    pair(state.aggregationLabel, state.aggregation, y, true);
    Move(state.groupInterpretation, page.left, y, page.right - page.left, row * 2);
    y += row * 2 + gap;
    Move(state.groupList, page.left, y, page.right - page.left, page.bottom - y);
    y = page.top;
    Move(state.derivedEnabled, page.left, y, page.right - page.left, row); y += row + gap;
    pair(state.kindLabel, state.derivedKind, y, true);
    pair(state.firstLabel, state.derivedFirst, y, true);
    const auto derivedFields =
        StandaloneDataOperationsUI::FieldsForDerivedOperation(
            static_cast<Kind>(ComboData(state.derivedKind)));
    if (derivedFields.secondColumn)
        pair(state.secondLabel, state.derivedSecond, y, true);
    if (derivedFields.constant)
        pair(state.constantLabel, state.derivedConstant, y, false);
    pair(state.nameLabel, state.derivedName, y, false);
    const int half = (page.right - page.left - gap) / 2;
    Move(state.derivedAdd, page.left, y, half, buttonHeight);
    Move(state.derivedRemove, page.left + half + gap, y, half, buttonHeight);
    y += buttonHeight + gap;
    const int remaining = page.bottom - y;
    const int operationHeight = (std::max)(Scale(state.window, 70), remaining / 2);
    Move(state.operationList, page.left, y, page.right - page.left, operationHeight);
    y += operationHeight + gap;
    Move(state.derivedPreview, page.left, y, page.right - page.left, page.bottom - y);
    Move(state.status, margin, statusY,
        client.right - margin * 2 - Scale(state.window, 110), statusHeight);
    Move(state.details, client.right - margin - Scale(state.window, 100), statusY,
        Scale(state.window, 100), statusHeight);
    Move(state.diagnostic, margin, detailsY, client.right - margin * 2, detailsHeight);
    ShowWindow(state.diagnostic, state.detailsVisible ? SW_SHOW : SW_HIDE);
    Move(state.refresh, margin, bottom, buttonWidth, buttonHeight);
    Move(state.cancel, client.right - margin - buttonWidth, bottom, buttonWidth, buttonHeight);
    Move(state.ok, client.right - margin - buttonWidth * 2 - gap, bottom,
        buttonWidth, buttonHeight);
    RedrawWindow(state.window, nullptr, nullptr,
        RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

void InitializeControls(Session& state)
{
    INITCOMMONCONTROLSEX common{sizeof(common), ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&common);
    constexpr DWORD combo = CBS_DROPDOWNLIST | WS_VSCROLL;
    constexpr DWORD list = LVS_REPORT | LVS_SHOWSELALWAYS | WS_BORDER;
    int labelId = IdFirstLabel;
    state.tabs = Add(state.window, WC_TABCONTROLW, L"", 0, IdTabs);
    const auto tabs = StandaloneDataOperationsUI::TabLabels(GetUILanguage());
    for (int index = 0; index < 4; ++index)
    {
        TCITEMW item{TCIF_TEXT};
        item.pszText = const_cast<wchar_t*>(tabs[index]);
        SendMessageW(state.tabs, TCM_INSERTITEMW, index,
            reinterpret_cast<LPARAM>(&item));
    }
    TabCtrl_SetCurSel(state.tabs, static_cast<int>(state.model.activePage));
    state.statisticsLabel = AddLabel(state, Page::Statistics,
        Tr(L"Statistics column", L"\u7d71\u8a08\u6b04\u4f4d"), labelId++);
    state.statisticsColumn = AddPage(state, Page::Statistics, WC_COMBOBOXW, L"", combo, IdStatisticsColumn);
    state.statisticsList = AddPage(state, Page::Statistics, WC_LISTVIEWW, L"", list, IdStatisticsList, WS_EX_CLIENTEDGE);
    StyleList(state.statisticsList);
    AddListColumn(state.statisticsList, 0, Tr(L"Statistic", L"\u7d71\u8a08\u91cf"), Scale(state.window, 280));
    AddListColumn(state.statisticsList, 1, Tr(L"Value", L"\u6578\u503c"), Scale(state.window, 240));
    state.filterEnabled = AddPage(state, Page::Filtering, L"BUTTON", Tr(L"Enable filtering", L"\u555f\u7528\u7be9\u9078"), BS_AUTOCHECKBOX, IdFilterEnabled);
    state.filterColumnLabel = AddLabel(state, Page::Filtering, Tr(L"Filter column", L"\u7be9\u9078\u6b04\u4f4d"), labelId++);
    state.filterColumn = AddPage(state, Page::Filtering, WC_COMBOBOXW, L"", combo, IdFilterColumn);
    state.comparisonLabel = AddLabel(state, Page::Filtering, Tr(L"Comparison operator", L"\u6bd4\u8f03\u904b\u7b97\u5b50"), labelId++);
    state.filterComparison = AddPage(state, Page::Filtering, WC_COMBOBOXW, L"", combo, IdFilterComparison);
    state.operandLabel = AddLabel(state, Page::Filtering, Tr(L"Filter value", L"\u7be9\u9078\u503c"), labelId++);
    state.filterOperand = AddPage(state, Page::Filtering, L"EDIT", L"0", WS_BORDER | ES_AUTOHSCROLL, IdFilterOperand, WS_EX_CLIENTEDGE);
    state.filterStatus = AddPage(state, Page::Filtering, L"STATIC", L"", SS_LEFT, IdFilterStatus);
    state.groupEnabled = AddPage(state, Page::Grouping, L"BUTTON", Tr(L"Enable grouping", L"\u555f\u7528\u5206\u7d44"), BS_AUTOCHECKBOX, IdGroupEnabled);
    state.dimensionLabel = AddLabel(state, Page::Grouping, Tr(L"Grouping dimension", L"\u5206\u7d44\u7dad\u5ea6"), labelId++);
    state.groupDimension = AddPage(state, Page::Grouping, WC_COMBOBOXW, L"", combo, IdGroupDimension);
    state.targetLabel = AddLabel(state, Page::Grouping, Tr(L"Target numeric column", L"\u5206\u6790\u6578\u503c\u6b04\u4f4d"), labelId++);
    state.groupTarget = AddPage(state, Page::Grouping, WC_COMBOBOXW, L"", combo, IdGroupTarget);
    state.aggregationLabel = AddLabel(state, Page::Grouping, Tr(L"Aggregation method", L"\u5f59\u7e3d\u65b9\u6cd5"), labelId++);
    state.aggregation = AddPage(state, Page::Grouping, WC_COMBOBOXW, L"", combo, IdAggregation);
    state.groupInterpretation = AddPage(state, Page::Grouping, L"STATIC", L"", SS_LEFT, IdGroupInterpretation);
    state.groupList = AddPage(state, Page::Grouping, WC_LISTVIEWW, L"", list, IdGroupList, WS_EX_CLIENTEDGE);
    StyleList(state.groupList);
    AddListColumn(state.groupList, 0, Tr(L"Group", L"\u7fa4\u7d44"), Scale(state.window, 230));
    AddListColumn(state.groupList, 1, Tr(L"Count", L"\u7b46\u6578"), Scale(state.window, 100));
    AddListColumn(state.groupList, 2, Tr(L"Result", L"\u7d50\u679c"), Scale(state.window, 210));
    state.derivedEnabled = AddPage(state, Page::Derived, L"BUTTON", Tr(L"Enable adding a derived operation", L"\u555f\u7528\u65b0\u589e\u884d\u751f\u904b\u7b97"), BS_AUTOCHECKBOX, IdDerivedEnabled);
    state.kindLabel = AddLabel(state, Page::Derived, Tr(L"Operation type", L"\u904b\u7b97\u985e\u578b"), labelId++);
    state.derivedKind = AddPage(state, Page::Derived, WC_COMBOBOXW, L"", combo, IdDerivedKind);
    state.firstLabel = AddLabel(state, Page::Derived, Tr(L"First input column", L"\u7b2c\u4e00\u8f38\u5165\u6b04\u4f4d"), labelId++);
    state.derivedFirst = AddPage(state, Page::Derived, WC_COMBOBOXW, L"", combo, IdDerivedFirst);
    state.secondLabel = AddLabel(state, Page::Derived, Tr(L"Second input column", L"\u7b2c\u4e8c\u8f38\u5165\u6b04\u4f4d"), labelId++);
    state.derivedSecond = AddPage(state, Page::Derived, WC_COMBOBOXW, L"", combo, IdDerivedSecond);
    state.constantLabel = AddLabel(state, Page::Derived, Tr(L"Constant", L"\u5e38\u6578"), labelId++);
    state.derivedConstant = AddPage(state, Page::Derived, L"EDIT", L"1", WS_BORDER | ES_AUTOHSCROLL, IdDerivedConstant, WS_EX_CLIENTEDGE);
    state.nameLabel = AddLabel(state, Page::Derived, Tr(L"Output column name", L"\u8f38\u51fa\u6b04\u4f4d\u540d\u7a31"), labelId++);
    state.derivedName = AddPage(state, Page::Derived, L"EDIT", Tr(L"Derived value", L"\u884d\u751f\u6578\u503c"), WS_BORDER | ES_AUTOHSCROLL, IdDerivedName, WS_EX_CLIENTEDGE);
    state.derivedAdd = AddPage(state, Page::Derived, L"BUTTON", Tr(L"Add operation", L"\u65b0\u589e\u904b\u7b97"), 0, IdDerivedAdd);
    state.derivedRemove = AddPage(state, Page::Derived, L"BUTTON", Tr(L"Remove selected", L"\u79fb\u9664\u9078\u53d6\u904b\u7b97"), 0, IdDerivedRemove);
    state.operationList = AddPage(state, Page::Derived, WC_LISTVIEWW, L"", list | LVS_SINGLESEL, IdOperationList, WS_EX_CLIENTEDGE);
    StyleList(state.operationList);
    AddListColumn(state.operationList, 0, L"#", Scale(state.window, 48));
    AddListColumn(state.operationList, 1, Tr(L"Ordered operations", L"\u5df2\u52a0\u5165\u7684\u904b\u7b97\u9806\u5e8f"), Scale(state.window, 500));
    state.derivedPreview = AddPage(state, Page::Derived, WC_LISTVIEWW, L"", list, IdDerivedPreview, WS_EX_CLIENTEDGE);
    StyleList(state.derivedPreview);
    AddListColumn(state.derivedPreview, 0, Tr(L"Source row", L"\u4f86\u6e90\u8cc7\u6599\u5217"), Scale(state.window, 130));
    AddListColumn(state.derivedPreview, 1, Tr(L"Original value", L"\u539f\u59cb\u6578\u503c"), Scale(state.window, 180));
    AddListColumn(state.derivedPreview, 2, Tr(L"Derived value", L"\u884d\u751f\u6578\u503c"), Scale(state.window, 180));
    state.status = Add(state.window, L"STATIC", Tr(L"Preview-only editing; Main Apply commits the candidate.", L"\u76ee\u524d\u53ea\u7de8\u8f2f\u5019\u9078\u5167\u5bb9\uff1b\u4e3b\u7de8\u8f2f\u5668\u7684\u300c\u5957\u7528\u300d\u624d\u6703\u63d0\u4ea4\u3002"), SS_LEFT | SS_CENTERIMAGE, IdStatus);
    state.details = Add(state.window, L"BUTTON", Tr(L"Details", L"\u8a73\u7d30\u8cc7\u8a0a"), BS_AUTOCHECKBOX, IdDetails);
    state.diagnostic = Add(state.window, L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER, IdDiagnostic, WS_EX_CLIENTEDGE);
    state.refresh = Add(state.window, L"BUTTON", Tr(L"Refresh Preview", L"\u66f4\u65b0\u9810\u89bd"), 0, IdRefresh);
    state.ok = Add(state.window, L"BUTTON", Tr(L"Use Candidate", L"\u4f7f\u7528\u5019\u9078\u5167\u5bb9"), 0, IdOk);
    state.cancel = Add(state.window, L"BUTTON", Tr(L"Cancel", L"\u53d6\u6d88"), 0, IdCancel);
    const wchar_t* comparisons[]{L"=", L"!=", L"<", L"<=", L">", L">=", Tr(L"is missing", L"\u662f\u907a\u6f0f\u503c"), Tr(L"is not missing", L"\u4e0d\u662f\u907a\u6f0f\u503c")};
    for (int index = 0; index < 8; ++index) AddCombo(state.filterComparison, comparisons[index], index);
    const wchar_t* aggregations[]{Tr(L"Count", L"\u8a08\u6578"), Tr(L"Sum", L"\u7e3d\u548c"), Tr(L"Mean", L"\u5e73\u5747\u6578"), Tr(L"Minimum", L"\u6700\u5c0f\u503c"), Tr(L"Maximum", L"\u6700\u5927\u503c"), Tr(L"Sample standard deviation", L"\u6a23\u672c\u6a19\u6e96\u5dee")};
    for (int index = 0; index < 6; ++index) AddCombo(state.aggregation, aggregations[index], index);
    const wchar_t* operations[]{L"X + c", L"X - c", L"X \u00d7 c", L"X \u00f7 c", L"X + Y", L"X - Y", L"X \u00d7 Y", L"X \u00f7 Y", Tr(L"Mean centering", L"\u5e73\u5747\u4e2d\u5fc3\u5316")};
    for (int index = 0; index < 9; ++index) AddCombo(state.derivedKind, operations[index], index);
    SendMessageW(state.filterComparison, CB_SETCURSEL, 0, 0);
    SendMessageW(state.aggregation, CB_SETCURSEL, 2, 0);
    SendMessageW(state.derivedKind, CB_SETCURSEL, 0, 0);
    RepopulateColumnCombos(state);
}

void RestoreControls(Session& state)
{
    if (state.model.candidate.filter)
    {
        SendMessageW(state.filterEnabled, BM_SETCHECK, BST_CHECKED, 0);
        if (const auto column = FindColumn(state.model.candidate.dataset,
                state.model.candidate.filter->columnId))
            SelectComboData(state.filterColumn, static_cast<int>(*column));
        SelectComboData(state.filterComparison,
            static_cast<int>(state.model.candidate.filter->comparison));
        const auto& operand = state.model.candidate.filter->operand;
        const auto value = operand.HasFiniteValue()
            ? StandaloneDataOperationsUI::FormatNumber(operand.value)
            : operand.HasTemporalValue() ? std::to_wstring(operand.temporalValue)
            : Wide(operand.textValue);
        SetWindowTextW(state.filterOperand, value.c_str());
    }
    if (state.model.candidate.grouping)
    {
        SendMessageW(state.groupEnabled, BM_SETCHECK, BST_CHECKED, 0);
        if (const auto column = FindColumn(state.model.candidate.dataset,
                state.model.candidate.grouping->dimensionColumnId))
            SelectComboData(state.groupDimension, static_cast<int>(*column));
        if (const auto column = FindColumn(state.model.candidate.dataset,
                state.model.candidate.grouping->valueColumnId))
            SelectComboData(state.groupTarget, static_cast<int>(*column));
        SelectComboData(state.aggregation,
            static_cast<int>(state.model.candidate.grouping->aggregation));
    }
    SendMessageW(state.derivedEnabled, BM_SETCHECK, BST_CHECKED, 0);
    RefreshOperationList(state);
    UpdateAvailability(state);
}

LRESULT CALLBACK Procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    Session* state = State(window);
    switch (message)
    {
    case WM_CREATE:
    {
        state = static_cast<Session*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
        state->window = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
        state->baseDataset = ExtractBaseDataset(state->model.candidate);
        for (const auto& operation : state->model.candidate.operations)
        {
            const auto dot = operation.operationId.rfind('.');
            if (dot == std::string::npos) continue;
            std::size_t value = 0;
            std::istringstream input(operation.operationId.substr(dot + 1));
            if (input >> value) state->nextOperationSerial = (std::max)(state->nextOperationSerial, value + 1);
        }
        InitializeControls(*state);
        RestoreControls(*state);
        ShowActivePage(*state);
        RefreshStatistics(*state);
        state->initialized = true;
        return 0;
    }
    case WM_SIZE: if (state) Layout(*state); return 0;
    case WM_DPICHANGED:
        if (state)
        {
            const auto* suggested = reinterpret_cast<const RECT*>(lParam);
            SetWindowPos(window, nullptr, suggested->left, suggested->top,
                suggested->right - suggested->left, suggested->bottom - suggested->top,
                SWP_NOZORDER | SWP_NOACTIVATE);
            Layout(*state);
        }
        return 0;
    case WM_GETMINMAXINFO:
        if (state)
        {
            auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
            info->ptMinTrackSize = {Scale(window, 700), Scale(window, 580)};
        }
        return 0;
    case WM_NOTIFY:
        if (state && reinterpret_cast<NMHDR*>(lParam)->hwndFrom == state->tabs &&
            reinterpret_cast<NMHDR*>(lParam)->code == TCN_SELCHANGE)
        {
            const int selected = TabCtrl_GetCurSel(state->tabs);
            if (selected >= 0 && selected < 4)
                state->model.SelectPage(static_cast<Page>(selected));
            ShowActivePage(*state);
            Layout(*state);
            return 0;
        }
        if (state &&
            reinterpret_cast<NMHDR*>(lParam)->hwndFrom == state->operationList &&
            reinterpret_cast<NMHDR*>(lParam)->code == NM_DBLCLK)
        {
            const int selected = ListView_GetNextItem(state->operationList,
                -1, LVNI_SELECTED);
            if (selected >= 0)
                LoadDerivedOperation(*state,
                    static_cast<std::size_t>(selected));
            return 0;
        }
        break;
    case WM_COMMAND:
        if (!state) break;
        switch (LOWORD(wParam))
        {
        case IdCancel: state->done = true; DestroyWindow(window); return 0;
        case IdOk:
            if (!ValidateCandidateControls(*state)) return 0;
            state->accepted = state->model.candidate;
            state->done = true;
            DestroyWindow(window);
            return 0;
        case IdRefresh: RefreshActive(*state); return 0;
        case IdStatisticsColumn:
            if (state->initialized && state->model.activePage == Page::Statistics &&
                HIWORD(wParam) == CBN_SELCHANGE)
                RefreshStatistics(*state);
            return 0;
        case IdDetails:
            state->detailsVisible = Checked(state->details);
            Layout(*state);
            return 0;
        case IdDerivedAdd: AddDerivedOperation(*state); return 0;
        case IdDerivedRemove: RemoveDerivedOperation(*state); return 0;
        case IdFilterEnabled: case IdFilterColumn: case IdFilterComparison:
        case IdFilterOperand:
            UpdateAvailability(*state);
            if (state->initialized && state->model.activePage == Page::Filtering)
                RefreshFilter(*state);
            return 0;
        case IdGroupEnabled: case IdGroupDimension: case IdGroupTarget:
        case IdAggregation:
            UpdateAvailability(*state);
            if (state->initialized && state->model.activePage == Page::Grouping)
                RefreshGrouping(*state);
            return 0;
        case IdDerivedEnabled: case IdDerivedKind: case IdDerivedFirst:
        case IdDerivedSecond: case IdDerivedConstant: case IdDerivedName:
            UpdateAvailability(*state);
            if (LOWORD(wParam) == IdDerivedKind) Layout(*state);
            if (state->initialized && state->model.activePage == Page::Derived)
                PreviewDerived(*state);
            return 0;
        default: break;
        }
        break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, IsWindowEnabled(reinterpret_cast<HWND>(lParam))
            ? Workflow::WorkspaceUI::Text : Workflow::WorkspaceUI::DisabledText);
        SetBkColor(dc, Workflow::WorkspaceUI::Panel);
        SetDCBrushColor(dc, Workflow::WorkspaceUI::Panel);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    case WM_CTLCOLOREDIT:
    {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, IsWindowEnabled(reinterpret_cast<HWND>(lParam))
            ? Workflow::WorkspaceUI::Text : Workflow::WorkspaceUI::DisabledText);
        SetBkColor(dc, Workflow::WorkspaceUI::Input);
        SetDCBrushColor(dc, Workflow::WorkspaceUI::Input);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    case WM_ERASEBKGND:
    {
        RECT client{};
        GetClientRect(window, &client);
        HBRUSH brush = CreateSolidBrush(Workflow::WorkspaceUI::Panel);
        FillRect(reinterpret_cast<HDC>(wParam), &client, brush);
        DeleteObject(brush);
        return 1;
    }
    case WM_CLOSE: if (state) state->done = true; DestroyWindow(window); return 0;
    case WM_DESTROY: if (state) state->window = nullptr; return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
}

std::optional<Application::EditorStateSession::DatasetChartState>
ShowStandaloneDataOperationsDialog(HWND owner,
    const Application::EditorStateSession::DatasetChartState& current,
    StandaloneDataOperationsUI::Page initialPage)
{
    Session session;
    session.model.candidate = current;
    session.model.activePage = initialPage;
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = Procedure;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = kClassName;
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    RegisterClassW(&windowClass);
    const int dpi = owner ? static_cast<int>(GetDpiForWindow(owner)) : 96;
    HWND window = CreateWindowExW(WS_EX_DLGMODALFRAME, kClassName,
        Tr(L"Data Operations & Statistics", L"\u8cc7\u6599\u64cd\u4f5c\u8207\u7d71\u8a08"),
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME,
        CW_USEDEFAULT, CW_USEDEFAULT, Workflow::WorkspaceUI::Scale(780, dpi),
        Workflow::WorkspaceUI::Scale(650, dpi), owner, nullptr,
        GetModuleHandleW(nullptr), &session);
    if (!window) return std::nullopt;
    EnableWindow(owner, FALSE);
    ShowWindow(window, SW_SHOW);
    UpdateWindow(window);
    MSG message{};
    while (!session.done && GetMessageW(&message, nullptr, 0, 0) > 0)
    {
        if (!IsDialogMessageW(window, &message))
        { TranslateMessage(&message); DispatchMessageW(&message); }
    }
    EnableWindow(owner, TRUE);
    SetForegroundWindow(owner);
    return session.accepted;
}
