#define WIN32_LEAN_AND_MEAN
#include "Workflow/WorkspaceAppearance.h"
#include "Workflow/WorkflowDatasetAnalysisDialog.h"

#include "UIStrings.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <commctrl.h>
#include <uxtheme.h>

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace Workflow
{
namespace
{
constexpr wchar_t kTransformClass[] = L"BasicSWorkflowDatasetTransformDialog";
constexpr wchar_t kStatisticsClass[] = L"BasicSWorkflowDatasetStatisticsDialog";
enum : int
{
    kPipelineList = 46000, kOperation, kColumn, kPrimary, kSecondary,
    kTertiary, kValueOne, kValueTwo, kOutputId, kOutputName, kAdd, kUpdate, kRemove,
    kIdentity, kDiagnostic, kApply, kCancel,
    kPipelineLabel, kOperationLabel, kColumnLabel, kPrimaryLabel,
    kSecondaryLabel, kTertiaryLabel, kValueOneLabel, kValueTwoLabel, kOutputIdLabel,
    kOutputNameLabel,
    kStatisticsColumn = 46100, kStatisticsMissing, kStatisticsResult,
    kStatisticsDiagnostic, kStatisticsApply, kStatisticsCancel,
    kStatisticsColumnLabel, kStatisticsMissingLabel, kStatisticsResultLabel
};

const wchar_t* Tr(const wchar_t* english, const wchar_t* traditionalChinese) noexcept
{
    return GetUILanguage() == UILanguage::TraditionalChinese
        ? traditionalChinese : english;
}

int Scale(HWND window, int value) noexcept
{
    return WorkspaceUI::Scale(value, static_cast<int>(GetDpiForWindow(window)));
}

std::wstring Wide(std::string_view value)
{
    if (value.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (size <= 0) return {};
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), size);
    return result;
}

std::string Utf8(std::wstring_view value)
{
    if (value.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) return {};
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), size, nullptr, nullptr);
    return result;
}

std::wstring ControlText(HWND control)
{
    const int size = GetWindowTextLengthW(control);
    std::wstring result(static_cast<std::size_t>((std::max)(size, 0)) + 1, L'\0');
    GetWindowTextW(control, result.data(), size + 1);
    result.resize(static_cast<std::size_t>((std::max)(size, 0)));
    return result;
}

bool ParseDouble(std::wstring_view text, double& value)
{
    std::wstring copy(text);
    wchar_t* end = nullptr;
    value = std::wcstod(copy.c_str(), &end);
    return end == copy.c_str() + copy.size() && std::isfinite(value);
}

HWND AddControl(HWND parent, const wchar_t* kind, const wchar_t* text,
    DWORD style, int id)
{
    HWND control = CreateWindowExW(kind == std::wstring_view(L"EDIT")
            || kind == std::wstring_view(L"LISTBOX") ? WS_EX_CLIENTEDGE : 0,
        kind, text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | style,
        0, 0, 1, 1, parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    if (control)
    {
        Workflow::WorkspaceUI::Native::ApplyControl(control);
        SetWindowTheme(control, Workflow::WorkspaceUI::Native::ThemeName(), nullptr);
    }
    return control;
}

void AddComboItem(HWND combo, const wchar_t* text, LPARAM data)
{
    const auto item = SendMessageW(combo, CB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(text));
    if (item >= 0) SendMessageW(combo, CB_SETITEMDATA, item, data);
}

int ComboData(HWND combo, int fallback = -1)
{
    const auto selection = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (selection < 0) return fallback;
    const auto data = SendMessageW(combo, CB_GETITEMDATA, selection, 0);
    return data == CB_ERR ? fallback : static_cast<int>(data);
}

void SelectComboData(HWND combo, int data)
{
    const int count = static_cast<int>(SendMessageW(combo, CB_GETCOUNT, 0, 0));
    for (int index = 0; index < count; ++index)
        if (SendMessageW(combo, CB_GETITEMDATA, index, 0) == data)
        {
            SendMessageW(combo, CB_SETCURSEL, index, 0);
            return;
        }
    SendMessageW(combo, CB_SETCURSEL, -1, 0);
}

void PaintDarkBackground(HWND window, HDC dc)
{
    RECT client{};
    GetClientRect(window, &client);
    const HBRUSH brush = CreateSolidBrush(WorkspaceUI::Current::Panel);
    FillRect(dc, &client, brush);
    DeleteObject(brush);
}

LRESULT DarkControlColor(UINT message, WPARAM wParam)
{
    HDC dc = reinterpret_cast<HDC>(wParam);
    const bool input = message == WM_CTLCOLOREDIT || message == WM_CTLCOLORLISTBOX;
    const COLORREF background = input ? WorkspaceUI::Current::Input : WorkspaceUI::Current::Panel;
    SetTextColor(dc, WorkspaceUI::Current::Text);
    SetBkColor(dc, background);
    SetDCBrushColor(dc, background);
    return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
}

struct TransformDialogState
{
    const DataModel::TypedDataset* sourceInput = nullptr;
    const DataModel::TypedDataset* input = nullptr;
    const DataModel::TypedDataset* secondaryInput = nullptr;
    DataModel::TypedDataset resolvedInput;
    std::size_t inputPrefixLength = 0;
    std::optional<DataModel::TransformationStepKind> initialKind;
    DataModel::TransformationPipeline candidate;
    std::optional<DataModel::TransformationPipeline> accepted;
    HWND window = nullptr;
    HWND list = nullptr;
    HWND operation = nullptr;
    HWND column = nullptr;
    HWND primary = nullptr;
    HWND secondary = nullptr;
    HWND tertiary = nullptr;
    HWND valueOne = nullptr;
    HWND valueTwo = nullptr;
    HWND outputId = nullptr;
    HWND outputName = nullptr;
    HWND diagnostic = nullptr;
    bool finished = false;
    std::uint64_t nextStep = 1;
};

TransformDialogState* TransformState(HWND window)
{
    return reinterpret_cast<TransformDialogState*>(
        GetWindowLongPtrW(window, GWLP_USERDATA));
}

const wchar_t* StepName(DataModel::TransformationStepKind kind) noexcept
{
    using Kind = DataModel::TransformationStepKind;
    switch (kind)
    {
    case Kind::MissingValues: return Tr(L"Missing values", L"\u7f3a\u5931\u503c\u8655\u7406");
    case Kind::FilterRows: return Tr(L"Filter rows", L"\u7be9\u9078\u5217");
    case Kind::SortRows: return Tr(L"Sort rows", L"\u6392\u5e8f\u5217");
    case Kind::ScaleOffset: return Tr(L"Derived scale / offset", L"\u6bd4\u4f8b\uff0f\u504f\u79fb\u884d\u751f\u6b04\u4f4d");
    case Kind::JoinDatasets: return Tr(L"Join datasets", L"\u9023\u63a5\u8cc7\u6599\u96c6");
    case Kind::GroupAggregate: return Tr(L"Group and aggregate", L"\u5206\u7d44\u8207\u5f59\u7e3d");
    case Kind::ParseTemporal: return Tr(L"Parse date / datetime", L"\u89e3\u6790\u65e5\u671f\uff0f\u65e5\u671f\u6642\u9593");
    default: return Tr(L"Existing advanced step", L"\u73fe\u6709\u9032\u968e\u6b65\u9a5f");
    }
}

std::optional<std::size_t> SelectedColumnIndex(const TransformDialogState& state)
{
    const int data = ComboData(state.column);
    if (data < 0 || !state.input ||
        static_cast<std::size_t>(data) >= state.input->columns.size()) return {};
    return static_cast<std::size_t>(data);
}

void SetDiagnostic(TransformDialogState& state, std::wstring message)
{
    SetWindowTextW(state.diagnostic, message.c_str());
}

bool ResolveTransformInput(TransformDialogState& state,
    std::size_t prefixLength, std::string_view preferredColumnId = {},
    bool announce = true)
{
    if (!state.sourceInput) return false;
    auto resolved = DataModel::EvaluateTransformationPipelinePrefix(
        *state.sourceInput, state.secondaryInput, state.candidate, prefixLength);
    SendMessageW(state.column, CB_RESETCONTENT, 0, 0);
    const bool requestedReady = resolved.IsReady();
    std::wstring failure;
    if (!resolved.IsReady())
    {
        failure = Tr(
            L"The selected step has no valid input schema. Fix the earlier step: ",
            L"\u6240\u9078\u6b65\u9a5f\u6c92\u6709\u6709\u6548\u7684\u8f38\u5165\u7d50\u69cb\u3002\u8acb\u5148\u4fee\u6b63\u524d\u7f6e\u6b65\u9a5f\uff1a");
        if (!resolved.diagnostics.empty()) failure += Wide(resolved.diagnostics.front());
        while (prefixLength > 0)
        {
            --prefixLength;
            resolved = DataModel::EvaluateTransformationPipelinePrefix(
                *state.sourceInput, state.secondaryInput, state.candidate,
                prefixLength);
            if (resolved.IsReady()) break;
        }
        if (!resolved.IsReady()) { state.input = nullptr; SetDiagnostic(state,
            std::move(failure)); return false; }
    }
    state.resolvedInput = resolved.dataset;
    state.input = &state.resolvedInput;
    state.inputPrefixLength = prefixLength;
    int selection = 0;
    for (std::size_t index = 0; index < state.input->columns.size(); ++index)
    {
        const auto& metadata = state.input->columns[index];
        std::wstring name = Wide(metadata.displayName.empty()
            ? metadata.id : metadata.displayName);
        name += L"  [" + Wide(metadata.id) + L"]";
        AddComboItem(state.column, name.c_str(), static_cast<LPARAM>(index));
        if (!preferredColumnId.empty() && metadata.id == preferredColumnId)
            selection = static_cast<int>(index);
    }
    SendMessageW(state.column, CB_SETCURSEL,
        state.input->columns.empty() ? -1 : selection, 0);
    if (!failure.empty()) SetDiagnostic(state, std::move(failure));
    else if (announce)
    {
        std::wostringstream summary;
        summary << Tr(L"Input schema after ", L"\u8f38\u5165\u7d50\u69cb\uff1a\u524d ") << prefixLength
            << Tr(L" step(s): ", L" \u500b\u6b65\u9a5f\u5f8c\uff1a")
            << state.input->rows.size() << Tr(L" rows x ", L" \u5217 x ")
            << state.input->columns.size() << Tr(L" columns.", L" \u6b04\u3002");
        SetDiagnostic(state, summary.str());
    }
    return requestedReady;
}

const wchar_t* ValueTypeLabel(DataModel::DatasetValueType value) noexcept
{
    using Type = DataModel::DatasetValueType;
    switch (value)
    {
    case Type::Numeric: return Tr(L"Numeric", L"\u6578\u503c");
    case Type::Categorical: return Tr(L"Categorical", L"\u985e\u5225");
    case Type::Ordinal: return Tr(L"Ordinal", L"\u6b21\u5e8f");
    case Type::Temporal: return Tr(L"Temporal", L"\u6642\u9593");
    case Type::Textual: return Tr(L"Textual", L"\u6587\u5b57");
    }
    return Tr(L"Unknown", L"\u672a\u77e5");
}

const wchar_t* TemporalKindLabel(DataModel::DatasetTemporalKind value) noexcept
{
    using Kind = DataModel::DatasetTemporalKind;
    switch (value)
    {
    case Kind::InstantUnixNanoseconds: return L"InstantUnixNanoseconds";
    case Kind::DateDaysSinceUnixEpoch: return L"DateDaysSinceUnixEpoch";
    case Kind::DurationNanoseconds: return L"DurationNanoseconds";
    case Kind::LocalDateTimeNanoseconds: return L"LocalDateTimeNanoseconds";
    }
    return Tr(L"Unknown", L"\u672a\u77e5");
}

std::wstring JoinColumnMetadata(const wchar_t* side,
    const DataModel::TypedDataset& dataset,
    const DataModel::DatasetColumn& column)
{
    std::wstring result(side);
    result += Tr(L" dataset '", L" \u8cc7\u6599\u96c6 '");
    result += Wide(dataset.sourceId.empty() ? "<unnamed>" : dataset.sourceId);
    result += Tr(L"', column '", L"'\uff0c\u6b04\u4f4d '");
    result += Wide(column.displayName.empty() ? column.id : column.displayName);
    result += L"' [" + Wide(column.id) + L"]: ";
    result += Tr(L"type=", L"\u578b\u5225=");
    result += ValueTypeLabel(column.valueType);
    result += Tr(L", temporal=", L"\uff0c\u6642\u9593\u7a2e\u985e=");
    result += column.valueType == DataModel::DatasetValueType::Temporal
        ? TemporalKindLabel(column.temporalKind) : L"n/a";
    result += Tr(L", unit=", L"\uff0c\u55ae\u4f4d=");
    result += Wide(column.unit.value_or("<none>"));
    return result;
}

std::wstring JoinCompatibilityDiagnostic(const DataModel::TypedDataset& left,
    const DataModel::DatasetColumn& leftColumn,
    const DataModel::TypedDataset& right,
    const DataModel::DatasetColumn& rightColumn)
{
    if (leftColumn.valueType == rightColumn.valueType &&
        leftColumn.unit == rightColumn.unit &&
        (leftColumn.valueType != DataModel::DatasetValueType::Temporal ||
            leftColumn.temporalKind == rightColumn.temporalKind)) return {};
    std::wstring result = Tr(L"Join key mismatch:\r\n",
        L"\u9023\u63a5\u9375\u4e0d\u76f8\u5bb9\uff1a\r\n");
    result += JoinColumnMetadata(Tr(L"Left", L"\u5de6\u5074"), left, leftColumn);
    result += L"\r\n";
    result += JoinColumnMetadata(Tr(L"Right", L"\u53f3\u5074"), right, rightColumn);
    result += L"\r\n" + std::wstring(Tr(L"Reason: ", L"\u539f\u56e0\uff1a"));
    if (leftColumn.valueType != rightColumn.valueType)
        result += Tr(L"physical types differ.", L"\u5be6\u9ad4\u578b\u5225\u4e0d\u540c\u3002");
    else if (leftColumn.valueType == DataModel::DatasetValueType::Temporal &&
        leftColumn.temporalKind != rightColumn.temporalKind)
        result += Tr(L"temporal kinds differ.", L"\u6642\u9593\u7a2e\u985e\u4e0d\u540c\u3002");
    else result += Tr(L"units differ.", L"\u55ae\u4f4d\u4e0d\u540c\u3002");
    return result;
}

void RefreshTransformList(TransformDialogState& state)
{
    const int previous = static_cast<int>(SendMessageW(state.list,
        LB_GETCURSEL, 0, 0));
    const std::string selectedId = previous >= 0 &&
        static_cast<std::size_t>(previous) < state.candidate.steps.size()
        ? state.candidate.steps[static_cast<std::size_t>(previous)].stableId
        : std::string{};
    SendMessageW(state.list, LB_RESETCONTENT, 0, 0);
    int restored = -1;
    for (std::size_t index = 0; index < state.candidate.steps.size(); ++index)
    {
        const auto& step = state.candidate.steps[index];
        std::wstring text = step.enabled ? L"[x] " : L"[ ] ";
        text += StepName(step.kind);
        if (!step.columnIds.empty()) text += L"  \u00b7  " + Wide(step.columnIds.front());
        const auto output = state.sourceInput
            ? DataModel::EvaluateTransformationPipelinePrefix(*state.sourceInput,
                state.secondaryInput, state.candidate, index + 1)
            : DataModel::TransformationResult{};
        if (output.IsReady())
            text += L"  [OK: " + std::to_wstring(output.outputRows) + L" x " +
                std::to_wstring(output.outputColumns) + L"]";
        else text += L"  [" + std::wstring(Tr(L"invalid", L"\u7121\u6548")) + L"]";
        SendMessageW(state.list, LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(text.c_str()));
        if (!selectedId.empty() && step.stableId == selectedId)
            restored = static_cast<int>(index);
    }
    if (state.candidate.steps.empty())
        SendMessageW(state.list, LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(Tr(L"Identity (no steps)",
                L"\u539f\u6a23\u8f38\u51fa\uff08\u7121\u6b65\u9a5f\uff09")));
    if (restored >= 0) SendMessageW(state.list, LB_SETCURSEL, restored, 0);
}

void PopulateTransformModes(TransformDialogState& state)
{
    SendMessageW(state.primary, CB_RESETCONTENT, 0, 0);
    SendMessageW(state.secondary, CB_RESETCONTENT, 0, 0);
    SendMessageW(state.tertiary, CB_RESETCONTENT, 0, 0);
    const auto kind = static_cast<DataModel::TransformationStepKind>(
        ComboData(state.operation, static_cast<int>(DataModel::TransformationStepKind::MissingValues)));
    using Kind = DataModel::TransformationStepKind;
    if (kind == Kind::MissingValues)
    {
        AddComboItem(state.primary, Tr(L"Keep", L"\u4fdd\u7559"),
            static_cast<int>(DataModel::MissingValueMethod::Keep));
        AddComboItem(state.primary, Tr(L"Drop rows", L"\u522a\u9664\u8cc7\u6599\u5217"),
            static_cast<int>(DataModel::MissingValueMethod::DropRows));
        AddComboItem(state.primary, Tr(L"Replace with constant", L"\u4ee5\u5e38\u6578\u53d6\u4ee3"),
            static_cast<int>(DataModel::MissingValueMethod::ReplaceConstant));
        AddComboItem(state.primary, Tr(L"Replace with mean", L"\u4ee5\u5e73\u5747\u6578\u53d6\u4ee3"),
            static_cast<int>(DataModel::MissingValueMethod::ReplaceMean));
        AddComboItem(state.primary, Tr(L"Replace with median", L"\u4ee5\u4e2d\u4f4d\u6578\u53d6\u4ee3"),
            static_cast<int>(DataModel::MissingValueMethod::ReplaceMedian));
    }
    else if (kind == Kind::FilterRows)
    {
        const std::pair<const wchar_t*, DataModel::DatasetFilterComparison> items[]{
            {L"=", DataModel::DatasetFilterComparison::Equal},
            {L"!=", DataModel::DatasetFilterComparison::NotEqual},
            {L"<", DataModel::DatasetFilterComparison::Less},
            {L"<=", DataModel::DatasetFilterComparison::LessOrEqual},
            {L">", DataModel::DatasetFilterComparison::Greater},
            {L">=", DataModel::DatasetFilterComparison::GreaterOrEqual},
            {Tr(L"Is missing", L"\u662f\u7f3a\u5931\u503c"), DataModel::DatasetFilterComparison::IsMissing},
            {Tr(L"Is not missing", L"\u4e0d\u662f\u7f3a\u5931\u503c"), DataModel::DatasetFilterComparison::IsNotMissing}};
        for (const auto& [text, comparison] : items)
            AddComboItem(state.primary, text, static_cast<int>(comparison));
    }
    else if (kind == Kind::SortRows)
    {
        AddComboItem(state.primary, Tr(L"Ascending", L"\u905e\u589e"),
            static_cast<int>(DataModel::SortDirection::Ascending));
        AddComboItem(state.primary, Tr(L"Descending", L"\u905e\u6e1b"),
            static_cast<int>(DataModel::SortDirection::Descending));
        AddComboItem(state.secondary, Tr(L"Missing last", L"\u7f3a\u5931\u503c\u7f6e\u5f8c"),
            static_cast<int>(DataModel::MissingSortOrder::Last));
        AddComboItem(state.secondary, Tr(L"Missing first", L"\u7f3a\u5931\u503c\u7f6e\u524d"),
            static_cast<int>(DataModel::MissingSortOrder::First));
    }
    else if (kind == Kind::JoinDatasets)
    {
        if (state.secondaryInput)
            for (std::size_t index = 0; index < state.secondaryInput->columns.size(); ++index)
            {
                const auto& metadata = state.secondaryInput->columns[index];
                const auto name = Wide(metadata.displayName.empty()
                    ? metadata.id : metadata.displayName);
                AddComboItem(state.primary, name.c_str(), static_cast<LPARAM>(index));
            }
        AddComboItem(state.secondary, Tr(L"Inner join", L"\u5167\u9023\u63a5"),
            static_cast<int>(DataModel::DatasetJoinMode::Inner));
        AddComboItem(state.secondary, Tr(L"Left join", L"\u5de6\u9023\u63a5"),
            static_cast<int>(DataModel::DatasetJoinMode::Left));
    }
    else if (kind == Kind::GroupAggregate)
    {
        const std::pair<const wchar_t*, DataModel::GroupAggregationKind> items[]{
            {Tr(L"Count rows", L"\u8cc7\u6599\u5217\u6578"), DataModel::GroupAggregationKind::CountRows},
            {Tr(L"Count valid", L"\u6709\u6548\u89c0\u5bdf\u6578"), DataModel::GroupAggregationKind::CountValid},
            {Tr(L"Sum", L"\u7e3d\u548c"), DataModel::GroupAggregationKind::Sum},
            {Tr(L"Mean", L"\u5e73\u5747\u6578"), DataModel::GroupAggregationKind::Mean},
            {Tr(L"Minimum", L"\u6700\u5c0f\u503c"), DataModel::GroupAggregationKind::Minimum},
            {Tr(L"Maximum", L"\u6700\u5927\u503c"), DataModel::GroupAggregationKind::Maximum},
            {Tr(L"Median", L"\u4e2d\u4f4d\u6578"), DataModel::GroupAggregationKind::Median}};
        for (const auto& [text, aggregation] : items)
            AddComboItem(state.primary, text, static_cast<int>(aggregation));
        for (std::size_t index = 0; index < state.input->columns.size(); ++index)
        {
            const auto& metadata = state.input->columns[index];
            const auto name = Wide(metadata.displayName.empty()
                ? metadata.id : metadata.displayName);
            AddComboItem(state.secondary, name.c_str(), static_cast<LPARAM>(index));
        }
        AddComboItem(state.tertiary, Tr(L"Skip missing values", L"\u7565\u904e\u7f3a\u5931\u503c"),
            static_cast<int>(DataModel::MissingValuePolicy::Exclude));
        AddComboItem(state.tertiary, Tr(L"Fail on missing values", L"\u9047\u5230\u7f3a\u5931\u503c\u6642\u5931\u6557"),
            static_cast<int>(DataModel::MissingValuePolicy::Fail));
    }
    else if (kind == Kind::ParseTemporal)
    {
        AddComboItem(state.primary, L"YYYY-MM-DD",
            static_cast<int>(DataModel::TemporalInputFormat::IsoDate));
        AddComboItem(state.primary, L"YYYY-MM-DDTHH:MM:SS",
            static_cast<int>(DataModel::TemporalInputFormat::IsoLocalDateTime));
        AddComboItem(state.primary, L"YYYY-MM-DDTHH:MM:SSZ",
            static_cast<int>(DataModel::TemporalInputFormat::IsoUtcDateTime));
        AddComboItem(state.secondary, Tr(L"Preserve missing", L"\u4fdd\u7559\u7f3a\u5931\u503c"),
            static_cast<int>(DataModel::MissingValuePolicy::Exclude));
        AddComboItem(state.secondary, Tr(L"Fail on missing", L"\u9047\u5230\u7f3a\u5931\u503c\u6642\u5931\u6557"),
            static_cast<int>(DataModel::MissingValuePolicy::Fail));
    }
    SendMessageW(state.primary, CB_SETCURSEL, 0, 0);
    SendMessageW(state.secondary, CB_SETCURSEL, 0, 0);
    SendMessageW(state.tertiary, CB_SETCURSEL, 0, 0);
}

void RefreshTransformFieldVisibility(TransformDialogState& state)
{
    using Kind = DataModel::TransformationStepKind;
    const auto kind = static_cast<Kind>(ComboData(state.operation,
        static_cast<int>(Kind::MissingValues)));
    const bool missing = kind == Kind::MissingValues;
    const bool filter = kind == Kind::FilterRows;
    const bool sort = kind == Kind::SortRows;
    const bool derived = kind == Kind::ScaleOffset;
    const bool join = kind == Kind::JoinDatasets;
    const bool group = kind == Kind::GroupAggregate;
    const bool temporal = kind == Kind::ParseTemporal;
    const bool primary = missing || filter || sort || join || group || temporal;
    const bool secondary = sort || join || temporal || (group &&
        ComboData(state.primary) !=
            static_cast<int>(DataModel::GroupAggregationKind::CountRows));
    const bool tertiary = group;
    const bool valueOne = filter || derived || (missing &&
        ComboData(state.primary) == static_cast<int>(DataModel::MissingValueMethod::ReplaceConstant));
    const bool valueTwo = derived;
    const bool output = derived || group || temporal;
    const std::pair<int, bool> visibility[]{
        {kPrimaryLabel, primary}, {kPrimary, primary},
        {kSecondaryLabel, secondary}, {kSecondary, secondary},
        {kTertiaryLabel, tertiary}, {kTertiary, tertiary},
        {kValueOneLabel, valueOne}, {kValueOne, valueOne},
        {kValueTwoLabel, valueTwo}, {kValueTwo, valueTwo},
        {kOutputIdLabel, output}, {kOutputId, output},
        {kOutputNameLabel, output}, {kOutputName, output}};
    for (const auto [id, visible] : visibility)
        ShowWindow(GetDlgItem(state.window, id), visible ? SW_SHOW : SW_HIDE);
    SetWindowTextW(GetDlgItem(state.window, kPrimaryLabel), join
        ? Tr(L"Right key", L"\u53f3\u5074\u9023\u63a5\u9375") : group
        ? Tr(L"Aggregation", L"\u5f59\u7e3d\u65b9\u6cd5") : temporal
        ? Tr(L"Input format", L"\u8f38\u5165\u683c\u5f0f") : filter
        ? Tr(L"Comparison", L"\u6bd4\u8f03") : sort
        ? Tr(L"Direction", L"\u65b9\u5411")
        : Tr(L"Missing-value method", L"\u7f3a\u5931\u503c\u65b9\u6cd5"));
    SetWindowTextW(GetDlgItem(state.window, kSecondaryLabel), join
        ? Tr(L"Join mode", L"\u9023\u63a5\u6a21\u5f0f") : group
        ? Tr(L"Value column", L"\u6578\u503c\u6b04\u4f4d") : temporal
        ? Tr(L"Missing timestamps", L"\u7f3a\u5931\u6642\u9593\u6233")
        : Tr(L"Missing-value order", L"\u7f3a\u5931\u503c\u9806\u5e8f"));
    SetWindowTextW(GetDlgItem(state.window, kTertiaryLabel),
        Tr(L"Missing values", L"\u7f3a\u5931\u503c"));
    SetWindowTextW(GetDlgItem(state.window, kValueOneLabel), derived
        ? Tr(L"Scale", L"\u6bd4\u4f8b") : filter
        ? Tr(L"Filter value", L"\u7be9\u9078\u503c")
        : Tr(L"Replacement", L"\u53d6\u4ee3\u503c"));
    SetWindowTextW(GetDlgItem(state.window, kValueTwoLabel),
        Tr(L"Offset", L"\u504f\u79fb"));
}

std::optional<DataModel::TransformationStep> BuildTransformStep(
    TransformDialogState& state, std::wstring& diagnostic)
{
    const auto columnIndex = SelectedColumnIndex(state);
    if (!columnIndex)
    {
        diagnostic = Tr(L"Select an input column.", L"\u8acb\u9078\u64c7\u8f38\u5165\u6b04\u4f4d\u3002");
        return {};
    }
    const auto& column = state.input->columns[*columnIndex];
    using Kind = DataModel::TransformationStepKind;
    DataModel::TransformationStep step;
    step.stableId = "workflow.inspector.step." + std::to_string(state.nextStep++);
    step.kind = static_cast<Kind>(ComboData(state.operation,
        static_cast<int>(Kind::MissingValues)));
    step.columnIds = {column.id};
    if (step.kind == Kind::MissingValues)
    {
        step.missingMethod = static_cast<DataModel::MissingValueMethod>(
            ComboData(state.primary, static_cast<int>(DataModel::MissingValueMethod::Keep)));
        if (step.missingMethod == DataModel::MissingValueMethod::ReplaceConstant &&
            !ParseDouble(ControlText(state.valueOne), step.constant))
        {
            diagnostic = Tr(L"The replacement constant must be a finite number.",
                L"\u53d6\u4ee3\u5e38\u6578\u5fc5\u9808\u662f\u6709\u9650\u6578\u503c\u3002");
            return {};
        }
    }
    else if (step.kind == Kind::FilterRows)
    {
        DataModel::DatasetFilterSpecification filter;
        filter.columnId = column.id;
        filter.comparison = static_cast<DataModel::DatasetFilterComparison>(
            ComboData(state.primary, static_cast<int>(DataModel::DatasetFilterComparison::Equal)));
        if (filter.comparison != DataModel::DatasetFilterComparison::IsMissing &&
            filter.comparison != DataModel::DatasetFilterComparison::IsNotMissing)
        {
            const std::wstring operand = ControlText(state.valueOne);
            if (column.valueType == DataModel::DatasetValueType::Numeric)
            {
                double value = 0.0;
                if (!ParseDouble(operand, value))
                {
                    diagnostic = Tr(L"The filter value must be a finite number.",
                        L"\u7be9\u9078\u503c\u5fc5\u9808\u662f\u6709\u9650\u6578\u503c\u3002");
                    return {};
                }
                filter.operand = DataModel::DatasetCell::Finite(value);
            }
            else if (column.valueType == DataModel::DatasetValueType::Temporal)
            {
                wchar_t* end = nullptr;
                const long long value = std::wcstoll(operand.c_str(), &end, 10);
                if (end != operand.c_str() + operand.size())
                {
                    diagnostic = Tr(L"The temporal filter value must be an integer.",
                        L"\u6642\u9593\u7be9\u9078\u503c\u5fc5\u9808\u662f\u6574\u6578\u3002");
                    return {};
                }
                filter.operand = DataModel::DatasetCell::Temporal(value);
            }
            else if (column.valueType == DataModel::DatasetValueType::Textual)
                filter.operand = DataModel::DatasetCell::Text(Utf8(operand));
            else filter.operand = DataModel::DatasetCell::Category(Utf8(operand));
        }
        step.filters = {std::move(filter)};
    }
    else if (step.kind == Kind::SortRows)
    {
        step.sortKeys = {{column.id,
            static_cast<DataModel::SortDirection>(ComboData(state.primary,
                static_cast<int>(DataModel::SortDirection::Ascending))),
            static_cast<DataModel::MissingSortOrder>(ComboData(state.secondary,
                static_cast<int>(DataModel::MissingSortOrder::Last)))}};
    }
    else if (step.kind == Kind::JoinDatasets)
    {
        const int rightIndex = ComboData(state.primary);
        if (!state.secondaryInput || rightIndex < 0 ||
            static_cast<std::size_t>(rightIndex) >= state.secondaryInput->columns.size())
        {
            diagnostic = Tr(L"Connect a second Dataset and select its join key.",
                L"\u8acb\u9023\u63a5\u7b2c\u4e8c\u500b Dataset \u4e26\u9078\u64c7\u53f3\u5074\u9023\u63a5\u9375\u3002");
            return {};
        }
        step.join.mode = static_cast<DataModel::DatasetJoinMode>(
            ComboData(state.secondary, static_cast<int>(DataModel::DatasetJoinMode::Inner)));
        step.join.leftKeyColumnIds = {column.id};
        const auto& rightColumn = state.secondaryInput->columns[
            static_cast<std::size_t>(rightIndex)];
        if (auto mismatch = JoinCompatibilityDiagnostic(*state.input, column,
                *state.secondaryInput, rightColumn); !mismatch.empty())
        {
            diagnostic = std::move(mismatch);
            return {};
        }
        step.join.rightKeyColumnIds = {rightColumn.id};
    }
    else if (step.kind == Kind::GroupAggregate)
    {
        const auto aggregation = static_cast<DataModel::GroupAggregationKind>(
            ComboData(state.primary, static_cast<int>(DataModel::GroupAggregationKind::CountRows)));
        const int valueIndex = ComboData(state.secondary);
        DataModel::GroupAggregationSpecification value;
        value.kind = aggregation;
        if (aggregation != DataModel::GroupAggregationKind::CountRows)
        {
            if (valueIndex < 0 || static_cast<std::size_t>(valueIndex) >=
                state.input->columns.size())
            {
                diagnostic = Tr(L"Select the numeric value column.",
                    L"\u8acb\u9078\u64c7\u6578\u503c\u6b04\u4f4d\u3002");
                return {};
            }
            value.valueColumnId = state.input->columns[
                static_cast<std::size_t>(valueIndex)].id;
        }
        value.outputColumnId = Utf8(ControlText(state.outputId));
        value.outputDisplayName = Utf8(ControlText(state.outputName));
        value.missingPolicy = static_cast<DataModel::MissingValuePolicy>(
            ComboData(state.tertiary, static_cast<int>(DataModel::MissingValuePolicy::Exclude)));
        if (value.outputColumnId.empty() || value.outputDisplayName.empty())
        {
            diagnostic = Tr(L"Provide a stable summary column ID and display name.",
                L"\u8acb\u8f38\u5165\u7a69\u5b9a\u7684\u5f59\u7e3d\u6b04\u4f4d ID \u8207\u986f\u793a\u540d\u7a31\u3002");
            return {};
        }
        step.grouping.groupColumnIds = {column.id};
        step.grouping.aggregations = {std::move(value)};
    }
    else if (step.kind == Kind::ParseTemporal)
    {
        if (column.valueType != DataModel::DatasetValueType::Textual)
        {
            diagnostic = Tr(L"Date parsing requires a textual source column.",
                L"\u65e5\u671f\u89e3\u6790\u9700\u8981\u6587\u5b57\u4f86\u6e90\u6b04\u4f4d\u3002");
            return {};
        }
        step.temporal.sourceColumnId = column.id;
        step.temporal.outputColumnId = Utf8(ControlText(state.outputId));
        step.temporal.outputDisplayName = Utf8(ControlText(state.outputName));
        step.temporal.format = static_cast<DataModel::TemporalInputFormat>(
            ComboData(state.primary, static_cast<int>(DataModel::TemporalInputFormat::IsoDate)));
        step.temporal.missingPolicy = static_cast<DataModel::MissingValuePolicy>(
            ComboData(state.secondary, static_cast<int>(DataModel::MissingValuePolicy::Exclude)));
        if (step.temporal.outputColumnId.empty() || step.temporal.outputDisplayName.empty())
        {
            diagnostic = Tr(L"Provide a stable temporal column ID and display name.",
                L"\u8acb\u8f38\u5165\u7a69\u5b9a\u7684\u6642\u9593\u6b04\u4f4d ID \u8207\u986f\u793a\u540d\u7a31\u3002");
            return {};
        }
    }
    else
    {
        if (column.valueType != DataModel::DatasetValueType::Numeric)
        {
            diagnostic = Tr(L"Scale / offset requires a numeric column.",
                L"\u6bd4\u4f8b\uff0f\u504f\u79fb\u9700\u8981\u6578\u503c\u6b04\u4f4d\u3002");
            return {};
        }
        if (!ParseDouble(ControlText(state.valueOne), step.scale) ||
            !ParseDouble(ControlText(state.valueTwo), step.offset))
        {
            diagnostic = Tr(L"Scale and offset must be finite numbers.",
                L"\u6bd4\u4f8b\u8207\u504f\u79fb\u5fc5\u9808\u662f\u6709\u9650\u6578\u503c\u3002");
            return {};
        }
        step.outputColumnId = Utf8(ControlText(state.outputId));
        step.outputDisplayName = Utf8(ControlText(state.outputName));
        if (step.outputColumnId.empty() || step.outputDisplayName.empty())
        {
            diagnostic = Tr(L"Provide a stable output column ID and display name.",
                L"\u8acb\u8f38\u5165\u7a69\u5b9a\u7684\u8f38\u51fa\u6b04\u4f4d ID \u8207\u986f\u793a\u540d\u7a31\u3002");
            return {};
        }
    }
    return step;
}

bool ValidateTransformCandidate(TransformDialogState& state,
    const DataModel::TransformationPipeline& pipeline, std::wstring& diagnostic)
{
    if (!state.sourceInput)
    {
        diagnostic = Tr(L"The source Dataset is unavailable.",
            L"\u627e\u4e0d\u5230\u4f86\u6e90\u8cc7\u6599\u96c6\u3002");
        return false;
    }
    const auto evaluated = DataModel::EvaluateTransformationPipeline(
        *state.sourceInput, state.secondaryInput, pipeline);
    if (evaluated.IsReady()) return true;
    diagnostic = Tr(L"Candidate rejected: ", L"\u8a2d\u5b9a\u7121\u6548\uff1a");
    diagnostic += evaluated.diagnostics.empty()
        ? Tr(L"the transformation could not be evaluated.",
            L"\u7121\u6cd5\u8a08\u7b97\u8f49\u63db\u3002")
        : Wide(evaluated.diagnostics.front());
    return false;
}

void LoadTransformStep(TransformDialogState& state)
{
    const int selected = static_cast<int>(SendMessageW(state.list,
        LB_GETCURSEL, 0, 0));
    if (selected < 0 || static_cast<std::size_t>(selected) >=
        state.candidate.steps.size()) return;
    const auto& step = state.candidate.steps[static_cast<std::size_t>(selected)];
    const std::string preferredColumn = step.columnIds.empty()
        ? std::string{} : step.columnIds.front();
    if (!ResolveTransformInput(state, static_cast<std::size_t>(selected),
            preferredColumn)) return;
    using Kind = DataModel::TransformationStepKind;
    if (step.kind != Kind::MissingValues && step.kind != Kind::FilterRows &&
        step.kind != Kind::SortRows && step.kind != Kind::ScaleOffset &&
        step.kind != Kind::JoinDatasets && step.kind != Kind::GroupAggregate &&
        step.kind != Kind::ParseTemporal)
    {
        SetDiagnostic(state, Tr(
            L"This existing advanced step remains active but is not editable in this focused Inspector.",
            L"\u6b64\u73fe\u6709\u9032\u968e\u6b65\u9a5f\u4ecd\u6703\u57f7\u884c\uff0c\u4f46\u672c Inspector \u4e0d\u7de8\u8f2f\u5b83\u3002"));
        return;
    }
    SelectComboData(state.operation, static_cast<int>(step.kind));
    PopulateTransformModes(state);
    if (!step.columnIds.empty())
        for (std::size_t index = 0; index < state.input->columns.size(); ++index)
            if (state.input->columns[index].id == step.columnIds.front())
                SelectComboData(state.column, static_cast<int>(index));
    if (step.kind == Kind::MissingValues)
    {
        SelectComboData(state.primary, static_cast<int>(step.missingMethod));
        SetWindowTextW(state.valueOne, std::to_wstring(step.constant).c_str());
    }
    else if (step.kind == Kind::FilterRows && !step.filters.empty())
    {
        const auto& filter = step.filters.front();
        SelectComboData(state.primary, static_cast<int>(filter.comparison));
        const auto& operand = filter.operand;
        std::wstring text = operand.payloadKind == DataModel::DatasetCellPayloadKind::Numeric
            ? std::to_wstring(operand.value) : operand.payloadKind ==
                DataModel::DatasetCellPayloadKind::Temporal
                ? std::to_wstring(operand.temporalValue) : Wide(operand.textValue);
        SetWindowTextW(state.valueOne, text.c_str());
    }
    else if (step.kind == Kind::SortRows && !step.sortKeys.empty())
    {
        SelectComboData(state.primary, static_cast<int>(step.sortKeys.front().direction));
        SelectComboData(state.secondary, static_cast<int>(step.sortKeys.front().missingOrder));
    }
    else if (step.kind == Kind::ScaleOffset)
    {
        SetWindowTextW(state.valueOne, std::to_wstring(step.scale).c_str());
        SetWindowTextW(state.valueTwo, std::to_wstring(step.offset).c_str());
        SetWindowTextW(state.outputId, Wide(step.outputColumnId).c_str());
        SetWindowTextW(state.outputName, Wide(step.outputDisplayName).c_str());
    }
    else if (step.kind == Kind::JoinDatasets)
    {
        SelectComboData(state.secondary, static_cast<int>(step.join.mode));
        if (state.secondaryInput && !step.join.rightKeyColumnIds.empty())
            for (std::size_t index = 0; index < state.secondaryInput->columns.size(); ++index)
                if (state.secondaryInput->columns[index].id ==
                    step.join.rightKeyColumnIds.front())
                    SelectComboData(state.primary, static_cast<int>(index));
    }
    else if (step.kind == Kind::GroupAggregate &&
        !step.grouping.aggregations.empty())
    {
        const auto& value = step.grouping.aggregations.front();
        SelectComboData(state.primary, static_cast<int>(value.kind));
        for (std::size_t index = 0; index < state.input->columns.size(); ++index)
            if (state.input->columns[index].id == value.valueColumnId)
                SelectComboData(state.secondary, static_cast<int>(index));
        SelectComboData(state.tertiary, static_cast<int>(value.missingPolicy));
        SetWindowTextW(state.outputId, Wide(value.outputColumnId).c_str());
        SetWindowTextW(state.outputName, Wide(value.outputDisplayName).c_str());
    }
    else if (step.kind == Kind::ParseTemporal)
    {
        SelectComboData(state.primary, static_cast<int>(step.temporal.format));
        SelectComboData(state.secondary,
            static_cast<int>(step.temporal.missingPolicy));
        SetWindowTextW(state.outputId,
            Wide(step.temporal.outputColumnId).c_str());
        SetWindowTextW(state.outputName,
            Wide(step.temporal.outputDisplayName).c_str());
    }
    RefreshTransformFieldVisibility(state);
}

void LayoutTransformDialog(TransformDialogState& state)
{
    RECT client{};
    GetClientRect(state.window, &client);
    const int margin = Scale(state.window, 16);
    const int gap = Scale(state.window, 10);
    const int row = Scale(state.window, 30);
    const int labelWidth = Scale(state.window, 142);
    const int footerHeight = Scale(state.window, 78);
    const int contentBottom = client.bottom - footerHeight;
    const int clientWidth = static_cast<int>(client.right - client.left);
    const int leftWidth = (std::max)(Scale(state.window, 220),
        (clientWidth - 3 * margin) * 36 / 100);
    MoveWindow(GetDlgItem(state.window, kPipelineLabel), margin, margin,
        leftWidth, row, FALSE);
    MoveWindow(state.list, margin, margin + row,
        leftWidth, (std::max)(contentBottom - margin - row, 1), FALSE);
    const int editorLeft = margin * 2 + leftWidth;
    const int editorWidth = (std::max)(clientWidth - editorLeft - margin, 1);
    const int controlLeft = editorLeft + labelWidth;
    const int controlWidth = (std::max)(editorWidth - labelWidth, 1);
    const int labelIds[]{kOperationLabel, kColumnLabel, kPrimaryLabel,
        kSecondaryLabel, kTertiaryLabel, kValueOneLabel, kValueTwoLabel, kOutputIdLabel,
        kOutputNameLabel};
    const int controlIds[]{kOperation, kColumn, kPrimary, kSecondary,
        kTertiary, kValueOne, kValueTwo, kOutputId, kOutputName};
    for (int index = 0; index < 9; ++index)
    {
        const int y = margin + index * (row + Scale(state.window, 7));
        MoveWindow(GetDlgItem(state.window, labelIds[index]), editorLeft, y,
            labelWidth - gap, row, FALSE);
        const bool combo = index < 5;
        MoveWindow(GetDlgItem(state.window, controlIds[index]), controlLeft, y,
            controlWidth, combo ? Scale(state.window, 180) : row, FALSE);
    }
    const int actionY = (std::min)(contentBottom - row,
        margin + 9 * (row + Scale(state.window, 7)) + gap);
    const int small = (std::max)((editorWidth - 3 * gap) / 4, 1);
    const int actions[]{kAdd, kUpdate, kRemove, kIdentity};
    for (int index = 0; index < 4; ++index)
        MoveWindow(GetDlgItem(state.window, actions[index]),
            editorLeft + index * (small + gap), actionY, small, row, FALSE);
    MoveWindow(state.diagnostic, margin, client.bottom - footerHeight + gap,
        client.right - 2 * margin - 2 * Scale(state.window, 112) - gap,
        footerHeight - 2 * gap, FALSE);
    MoveWindow(GetDlgItem(state.window, kCancel),
        client.right - margin - 2 * Scale(state.window, 112) - gap,
        client.bottom - margin - row, Scale(state.window, 112), row, FALSE);
    MoveWindow(GetDlgItem(state.window, kApply),
        client.right - margin - Scale(state.window, 112),
        client.bottom - margin - row, Scale(state.window, 112), row, FALSE);
    RedrawWindow(state.window, nullptr, nullptr,
        RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

LRESULT CALLBACK TransformDialogProc(HWND window, UINT message,
    WPARAM wParam, LPARAM lParam)
{
    auto* state = TransformState(window);
    if (message == WM_CREATE)
    {
        state = static_cast<TransformDialogState*>(
            reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
        state->window = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
        AddControl(window, L"STATIC", Tr(L"Current pipeline",
            L"\u76ee\u524d\u8f49\u63db\u6b65\u9a5f"), SS_LEFT, kPipelineLabel);
        state->list = AddControl(window, L"LISTBOX", L"",
            LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_VSCROLL, kPipelineList);
        const std::pair<int, const wchar_t*> labels[]{
            {kOperationLabel, Tr(L"Operation", L"\u64cd\u4f5c")},
            {kColumnLabel, Tr(L"Input column", L"\u8f38\u5165\u6b04\u4f4d")},
            {kPrimaryLabel, L""}, {kSecondaryLabel, L""}, {kTertiaryLabel, L""},
            {kValueOneLabel, L""}, {kValueTwoLabel, L""},
            {kOutputIdLabel, Tr(L"Output column ID", L"\u8f38\u51fa\u6b04\u4f4d ID")},
            {kOutputNameLabel, Tr(L"Output name", L"\u8f38\u51fa\u540d\u7a31")}};
        for (const auto& [id, text] : labels)
            AddControl(window, L"STATIC", text, SS_LEFT | SS_CENTERIMAGE, id);
        constexpr DWORD combo = CBS_DROPDOWNLIST | WS_VSCROLL;
        state->operation = AddControl(window, WC_COMBOBOXW, L"", combo, kOperation);
        state->column = AddControl(window, WC_COMBOBOXW, L"", combo, kColumn);
        state->primary = AddControl(window, WC_COMBOBOXW, L"", combo, kPrimary);
        state->secondary = AddControl(window, WC_COMBOBOXW, L"", combo, kSecondary);
        state->tertiary = AddControl(window, WC_COMBOBOXW, L"", combo, kTertiary);
        state->valueOne = AddControl(window, L"EDIT", L"", ES_AUTOHSCROLL, kValueOne);
        state->valueTwo = AddControl(window, L"EDIT", L"0", ES_AUTOHSCROLL, kValueTwo);
        state->outputId = AddControl(window, L"EDIT", L"derived.value",
            ES_AUTOHSCROLL, kOutputId);
        state->outputName = AddControl(window, L"EDIT", Tr(L"Derived value",
            L"\u884d\u751f\u503c"), ES_AUTOHSCROLL, kOutputName);
        using Kind = DataModel::TransformationStepKind;
        AddComboItem(state->operation, StepName(Kind::MissingValues),
            static_cast<int>(Kind::MissingValues));
        AddComboItem(state->operation, StepName(Kind::FilterRows),
            static_cast<int>(Kind::FilterRows));
        AddComboItem(state->operation, StepName(Kind::SortRows),
            static_cast<int>(Kind::SortRows));
        AddComboItem(state->operation, StepName(Kind::ScaleOffset),
            static_cast<int>(Kind::ScaleOffset));
        AddComboItem(state->operation, StepName(Kind::JoinDatasets),
            static_cast<int>(Kind::JoinDatasets));
        AddComboItem(state->operation, StepName(Kind::GroupAggregate),
            static_cast<int>(Kind::GroupAggregate));
        AddComboItem(state->operation, StepName(Kind::ParseTemporal),
            static_cast<int>(Kind::ParseTemporal));
        if (state->initialKind)
            SelectComboData(state->operation, static_cast<int>(*state->initialKind));
        else SendMessageW(state->operation, CB_SETCURSEL, 0, 0);
        state->diagnostic = AddControl(window, L"STATIC", L"", SS_LEFT,
            kDiagnostic);
        (void)ResolveTransformInput(*state, state->candidate.steps.size(), {}, false);
        PopulateTransformModes(*state);
        const std::pair<int, const wchar_t*> buttons[]{
            {kAdd, Tr(L"Add", L"\u65b0\u589e")},
            {kUpdate, Tr(L"Update", L"\u66f4\u65b0")},
            {kRemove, Tr(L"Remove", L"\u79fb\u9664")},
            {kIdentity, Tr(L"Reset identity", L"\u91cd\u8a2d\u70ba\u539f\u6a23\u8f38\u51fa")},
            {kApply, Tr(L"Apply", L"\u5957\u7528")},
            {kCancel, Tr(L"Cancel", L"\u53d6\u6d88")}};
        for (const auto& [id, text] : buttons)
            AddControl(window, L"BUTTON", text,
                id == kApply ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON, id);
        RefreshTransformList(*state);
        RefreshTransformFieldVisibility(*state);
        SetDiagnostic(*state, Tr(
            L"Edit a transient candidate. Apply creates one Workflow history operation.",
            L"\u6b64\u8655\u7de8\u8f2f\u66ab\u5b58\u8a2d\u5b9a\uff1b\u5957\u7528\u5f8c\u53ea\u5efa\u7acb\u4e00\u7b46 Workflow \u6b77\u7a0b\u3002"));
        LayoutTransformDialog(*state);
        return 0;
    }
    if (!state) return DefWindowProcW(window, message, wParam, lParam);
    switch (message)
    {
    case WM_SIZE:
        LayoutTransformDialog(*state);
        return 0;
    case WM_GETMINMAXINFO:
        if (auto* info = reinterpret_cast<MINMAXINFO*>(lParam))
        {
            info->ptMinTrackSize.x = Scale(window, 760);
            info->ptMinTrackSize.y = Scale(window, 480);
        }
        return 0;
    case WM_COMMAND:
    {
        const int id = LOWORD(wParam);
        if (id == kOperation && HIWORD(wParam) == CBN_SELCHANGE)
        {
            PopulateTransformModes(*state);
            RefreshTransformFieldVisibility(*state);
            LayoutTransformDialog(*state);
            return 0;
        }
        if (id == kPrimary && HIWORD(wParam) == CBN_SELCHANGE)
        {
            RefreshTransformFieldVisibility(*state);
            LayoutTransformDialog(*state);
            return 0;
        }
        if (id == kPipelineList && HIWORD(wParam) == LBN_SELCHANGE)
        {
            LoadTransformStep(*state);
            return 0;
        }
        if (id == kAdd || id == kUpdate)
        {
            std::wstring diagnostic;
            auto step = BuildTransformStep(*state, diagnostic);
            if (!step) { SetDiagnostic(*state, std::move(diagnostic)); return 0; }
            auto candidate = state->candidate;
            const int selected = static_cast<int>(SendMessageW(state->list,
                LB_GETCURSEL, 0, 0));
            if (id == kUpdate)
            {
                if (selected < 0 || static_cast<std::size_t>(selected) >=
                    candidate.steps.size())
                {
                    SetDiagnostic(*state, Tr(L"Select a step to update.",
                        L"\u8acb\u9078\u64c7\u8981\u66f4\u65b0\u7684\u6b65\u9a5f\u3002"));
                    return 0;
                }
                step->stableId = candidate.steps[static_cast<std::size_t>(selected)].stableId;
                candidate.steps[static_cast<std::size_t>(selected)] = *step;
            }
            else candidate.steps.push_back(*step);
            if (!ValidateTransformCandidate(*state, candidate, diagnostic))
            { SetDiagnostic(*state, std::move(diagnostic)); return 0; }
            state->candidate = std::move(candidate);
            RefreshTransformList(*state);
            if (id == kAdd)
            {
                SendMessageW(state->list, LB_SETCURSEL, -1, 0);
                (void)ResolveTransformInput(*state,
                    state->candidate.steps.size());
            }
            else
            {
                SendMessageW(state->list, LB_SETCURSEL, selected, 0);
                LoadTransformStep(*state);
            }
            return 0;
        }
        if (id == kRemove)
        {
            const int selected = static_cast<int>(SendMessageW(state->list,
                LB_GETCURSEL, 0, 0));
            if (selected >= 0 && static_cast<std::size_t>(selected) <
                state->candidate.steps.size())
            {
                state->candidate.steps.erase(state->candidate.steps.begin() + selected);
                RefreshTransformList(*state);
                SendMessageW(state->list, LB_SETCURSEL, -1, 0);
                (void)ResolveTransformInput(*state,
                    state->candidate.steps.size());
            }
            return 0;
        }
        if (id == kIdentity)
        {
            state->candidate.steps.clear();
            RefreshTransformList(*state);
            (void)ResolveTransformInput(*state, 0);
            return 0;
        }
        if (id == kApply)
        {
            std::wstring diagnostic;
            if (!ValidateTransformCandidate(*state, state->candidate, diagnostic))
            { SetDiagnostic(*state, std::move(diagnostic)); return 0; }
            state->accepted = state->candidate;
            state->finished = true;
            DestroyWindow(window);
            return 0;
        }
        if (id == kCancel)
        {
            state->finished = true;
            DestroyWindow(window);
            return 0;
        }
        break;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        return DarkControlColor(message, wParam);
    case WM_ERASEBKGND:
        PaintDarkBackground(window, reinterpret_cast<HDC>(wParam));
        return 1;
    case WM_CLOSE:
        state->finished = true;
        DestroyWindow(window);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

struct StatisticsDialogState
{
    const DataModel::TypedDataset* input = nullptr;
    DatasetStatisticsNodeState candidate;
    std::optional<DatasetStatisticsNodeState> accepted;
    HWND window = nullptr;
    HWND column = nullptr;
    HWND missing = nullptr;
    HWND result = nullptr;
    HWND diagnostic = nullptr;
    std::vector<std::size_t> numericColumns;
    bool finished = false;
};

StatisticsDialogState* StatisticsState(HWND window)
{
    return reinterpret_cast<StatisticsDialogState*>(
        GetWindowLongPtrW(window, GWLP_USERDATA));
}

std::optional<DataModel::DescriptiveStatisticsResult> RefreshStatisticsResult(
    StatisticsDialogState& state)
{
    const int selected = ComboData(state.column);
    if (selected < 0 || static_cast<std::size_t>(selected) >=
        state.numericColumns.size())
    {
        SetWindowTextW(state.diagnostic, Tr(L"No numeric column is available.",
            L"\u6c92\u6709\u53ef\u7528\u7684\u6578\u503c\u6b04\u4f4d\u3002"));
        return {};
    }
    const auto& column = state.input->columns[
        state.numericColumns[static_cast<std::size_t>(selected)]];
    state.candidate.columnId = column.id;
    state.candidate.missingPolicy = static_cast<DataModel::MissingValuePolicy>(
        ComboData(state.missing, static_cast<int>(DataModel::MissingValuePolicy::Exclude)));
    const auto computed = DataModel::ComputeDescriptiveStatistics(*state.input,
        state.candidate.columnId, state.candidate.percentiles,
        state.candidate.missingPolicy);
    if (!computed.IsReady())
    {
        SetWindowTextW(state.result, L"--");
        std::wstring diagnostic = Tr(L"Cannot evaluate: ", L"\u7121\u6cd5\u8a08\u7b97\uff1a");
        diagnostic += Wide(computed.diagnostic);
        SetWindowTextW(state.diagnostic, diagnostic.c_str());
        return {};
    }
    std::wostringstream text;
    text.precision(9);
    text << Tr(L"Column", L"\u6b04\u4f4d") << L": "
         << Wide(column.displayName.empty() ? column.id : column.displayName)
         << L"\r\n" << Tr(L"Total", L"\u7e3d\u6a23\u672c") << L": " << computed.count
         << L"    " << Tr(L"Valid", L"\u6709\u6548") << L": " << computed.validCount
         << L"    " << Tr(L"Missing / excluded", L"\u7f3a\u5931\uff0f\u6392\u9664")
         << L": " << (computed.missingCount + computed.nonFiniteCount)
         << L"\r\n" << Tr(L"Mean", L"\u5e73\u5747\u6578") << L": " << computed.mean
         << L"    " << Tr(L"Median", L"\u4e2d\u4f4d\u6578") << L": " << computed.median
         << L"\r\n" << Tr(L"Population variance", L"\u6bcd\u9ad4\u8b8a\u7570\u6578")
         << L": " << computed.populationVariance.value_or(0.0)
         << L"\r\n" << Tr(L"Population standard deviation",
            L"\u6bcd\u9ad4\u6a19\u6e96\u5dee") << L": "
         << computed.populationStandardDeviation.value_or(0.0);
    SetWindowTextW(state.result, text.str().c_str());
    SetWindowTextW(state.diagnostic, Tr(L"Candidate is valid. Apply to reevaluate the Workflow node.",
        L"\u8a2d\u5b9a\u6709\u6548\u3002\u5957\u7528\u5f8c\u6703\u91cd\u65b0\u8a08\u7b97 Workflow \u7bc0\u9ede\u3002"));
    return computed;
}

void LayoutStatisticsDialog(StatisticsDialogState& state)
{
    RECT client{};
    GetClientRect(state.window, &client);
    const int margin = Scale(state.window, 18);
    const int row = Scale(state.window, 30);
    const int labelWidth = Scale(state.window, 150);
    const int controlLeft = margin + labelWidth;
    const int clientWidth = static_cast<int>(client.right - client.left);
    const int controlWidth = (std::max)(clientWidth - controlLeft - margin, 1);
    const int rows[][2]{{kStatisticsColumnLabel, kStatisticsColumn},
        {kStatisticsMissingLabel, kStatisticsMissing}};
    for (int index = 0; index < 2; ++index)
    {
        const int y = margin + index * Scale(state.window, 44);
        MoveWindow(GetDlgItem(state.window, rows[index][0]), margin, y,
            labelWidth - Scale(state.window, 8), row, FALSE);
        MoveWindow(GetDlgItem(state.window, rows[index][1]), controlLeft, y,
            controlWidth, Scale(state.window, 180), FALSE);
    }
    const int resultY = margin + Scale(state.window, 92);
    MoveWindow(GetDlgItem(state.window, kStatisticsResultLabel), margin, resultY,
        client.right - 2 * margin, row, FALSE);
    MoveWindow(state.result, margin, resultY + row,
        client.right - 2 * margin, Scale(state.window, 126), FALSE);
    const int buttonWidth = Scale(state.window, 110);
    const int buttonY = client.bottom - margin - row;
    MoveWindow(state.diagnostic, margin, resultY + row + Scale(state.window, 134),
        client.right - 2 * margin, (std::max)(buttonY -
            (resultY + row + Scale(state.window, 138)), Scale(state.window, 34)), FALSE);
    MoveWindow(GetDlgItem(state.window, kStatisticsCancel),
        client.right - margin - 2 * buttonWidth - Scale(state.window, 10),
        buttonY, buttonWidth, row, FALSE);
    MoveWindow(GetDlgItem(state.window, kStatisticsApply),
        client.right - margin - buttonWidth, buttonY, buttonWidth, row, FALSE);
    RedrawWindow(state.window, nullptr, nullptr,
        RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

LRESULT CALLBACK StatisticsDialogProc(HWND window, UINT message,
    WPARAM wParam, LPARAM lParam)
{
    auto* state = StatisticsState(window);
    if (message == WM_CREATE)
    {
        state = static_cast<StatisticsDialogState*>(
            reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
        state->window = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
        AddControl(window, L"STATIC", Tr(L"Numeric column", L"\u6578\u503c\u6b04\u4f4d"),
            SS_LEFT | SS_CENTERIMAGE, kStatisticsColumnLabel);
        AddControl(window, L"STATIC", Tr(L"Missing-value policy", L"\u7f3a\u5931\u503c\u653f\u7b56"),
            SS_LEFT | SS_CENTERIMAGE, kStatisticsMissingLabel);
        AddControl(window, L"STATIC", Tr(L"Result preview", L"\u7d50\u679c\u9810\u89bd"),
            SS_LEFT | SS_CENTERIMAGE, kStatisticsResultLabel);
        constexpr DWORD combo = CBS_DROPDOWNLIST | WS_VSCROLL;
        state->column = AddControl(window, WC_COMBOBOXW, L"", combo,
            kStatisticsColumn);
        state->missing = AddControl(window, WC_COMBOBOXW, L"", combo,
            kStatisticsMissing);
        AddComboItem(state->missing, Tr(L"Exclude missing values",
            L"\u6392\u9664\u7f3a\u5931\u503c"),
            static_cast<int>(DataModel::MissingValuePolicy::Exclude));
        AddComboItem(state->missing, Tr(L"Fail if missing", L"\u9047\u5230\u7f3a\u5931\u503c\u5373\u5931\u6557"),
            static_cast<int>(DataModel::MissingValuePolicy::Fail));
        SelectComboData(state->missing, static_cast<int>(state->candidate.missingPolicy));
        for (std::size_t index = 0; index < state->input->columns.size(); ++index)
            if (state->input->columns[index].valueType ==
                DataModel::DatasetValueType::Numeric)
            {
                const auto& column = state->input->columns[index];
                state->numericColumns.push_back(index);
                std::wstring label = Wide(column.displayName.empty()
                    ? column.id : column.displayName);
                AddComboItem(state->column, label.c_str(),
                    static_cast<LPARAM>(state->numericColumns.size() - 1));
            }
        int initial = 0;
        for (std::size_t index = 0; index < state->numericColumns.size(); ++index)
            if (state->input->columns[state->numericColumns[index]].id ==
                state->candidate.columnId) initial = static_cast<int>(index);
        SendMessageW(state->column, CB_SETCURSEL,
            state->numericColumns.empty() ? -1 : initial, 0);
        state->result = AddControl(window, L"EDIT", L"",
            ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
            kStatisticsResult);
        state->diagnostic = AddControl(window, L"STATIC", L"", SS_LEFT,
            kStatisticsDiagnostic);
        AddControl(window, L"BUTTON", Tr(L"Apply", L"\u5957\u7528"),
            BS_DEFPUSHBUTTON, kStatisticsApply);
        AddControl(window, L"BUTTON", Tr(L"Cancel", L"\u53d6\u6d88"),
            BS_PUSHBUTTON, kStatisticsCancel);
        LayoutStatisticsDialog(*state);
        (void)RefreshStatisticsResult(*state);
        return 0;
    }
    if (!state) return DefWindowProcW(window, message, wParam, lParam);
    switch (message)
    {
    case WM_SIZE:
        LayoutStatisticsDialog(*state);
        return 0;
    case WM_GETMINMAXINFO:
        if (auto* info = reinterpret_cast<MINMAXINFO*>(lParam))
        {
            info->ptMinTrackSize.x = Scale(window, 560);
            info->ptMinTrackSize.y = Scale(window, 410);
        }
        return 0;
    case WM_COMMAND:
        if ((LOWORD(wParam) == kStatisticsColumn ||
            LOWORD(wParam) == kStatisticsMissing) &&
            HIWORD(wParam) == CBN_SELCHANGE)
        {
            (void)RefreshStatisticsResult(*state);
            return 0;
        }
        if (LOWORD(wParam) == kStatisticsApply)
        {
            if (!RefreshStatisticsResult(*state)) return 0;
            state->accepted = state->candidate;
            state->finished = true;
            DestroyWindow(window);
            return 0;
        }
        if (LOWORD(wParam) == kStatisticsCancel)
        {
            state->finished = true;
            DestroyWindow(window);
            return 0;
        }
        break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        return DarkControlColor(message, wParam);
    case WM_ERASEBKGND:
        PaintDarkBackground(window, reinterpret_cast<HDC>(wParam));
        return 1;
    case WM_CLOSE:
        state->finished = true;
        DestroyWindow(window);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

template <typename State>
bool RunModal(HWND owner, const wchar_t* className, WNDPROC procedure,
    const wchar_t* title, int logicalWidth, int logicalHeight, State& state)
{
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = procedure;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.lpszClassName = className;
    if (!RegisterClassW(&windowClass) &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    const int dpi = owner ? static_cast<int>(GetDpiForWindow(owner)) : 96;
    RECT work{};
    const HMONITOR monitor = MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST);
    MONITORINFO monitorInfo{sizeof(monitorInfo)};
    if (monitor && GetMonitorInfoW(monitor, &monitorInfo)) work = monitorInfo.rcWork;
    else SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    const int width = (std::min)(WorkspaceUI::Scale(logicalWidth, dpi),
        static_cast<int>(work.right - work.left) - WorkspaceUI::Scale(24, dpi));
    const int height = (std::min)(WorkspaceUI::Scale(logicalHeight, dpi),
        static_cast<int>(work.bottom - work.top) - WorkspaceUI::Scale(24, dpi));
    RECT ownerRect{};
    GetWindowRect(owner, &ownerRect);
    const int x = (std::max)(work.left,
        ownerRect.left + ((ownerRect.right - ownerRect.left) - width) / 2);
    const int y = (std::max)(work.top,
        ownerRect.top + ((ownerRect.bottom - ownerRect.top) - height) / 2);
    HWND dialog = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT,
        className, title, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU |
            WS_THICKFRAME | WS_CLIPCHILDREN,
        x, y, width, height, owner, nullptr, GetModuleHandleW(nullptr), &state);
    if (!dialog) return false;
    EnableWindow(owner, FALSE);
    ShowWindow(dialog, SW_SHOW);
    MSG message{};
    while (!state.finished)
    {
        const BOOL result = GetMessageW(&message, nullptr, 0, 0);
        if (result <= 0)
        {
            if (result == 0) PostQuitMessage(static_cast<int>(message.wParam));
            break;
        }
        if (!IsDialogMessageW(dialog, &message))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    if (IsWindow(dialog)) DestroyWindow(dialog);
    EnableWindow(owner, TRUE);
    SetActiveWindow(owner);
    return true;
}
}

std::optional<DataModel::TransformationPipeline>
ShowWorkflowDatasetTransformationDialog(HWND owner,
    const DataModel::TypedDataset& input,
    const DataModel::TransformationPipeline& current,
    const DataModel::TypedDataset* secondaryInput,
    std::optional<DataModel::TransformationStepKind> initialKind)
{
    if (!owner || !input.IsValid()) return {};
    TransformDialogState state;
    state.sourceInput = &input;
    state.input = &input;
    state.secondaryInput = secondaryInput;
    state.initialKind = initialKind;
    state.candidate = current;
    if (!RunModal(owner, kTransformClass, TransformDialogProc,
        Tr(L"Transform Dataset settings", L"\u8f49\u63db\u8cc7\u6599\u96c6\u8a2d\u5b9a"),
        900, 560, state)) return {};
    return state.accepted;
}

std::optional<DatasetStatisticsNodeState>
ShowWorkflowDatasetStatisticsDialog(HWND owner,
    const DataModel::TypedDataset& input,
    const DatasetStatisticsNodeState& current)
{
    if (!owner || !input.IsValid()) return {};
    StatisticsDialogState state;
    state.input = &input;
    state.candidate = current;
    if (!RunModal(owner, kStatisticsClass, StatisticsDialogProc,
        Tr(L"Descriptive Statistics settings", L"\u6558\u8ff0\u7d71\u8a08\u8a2d\u5b9a"),
        620, 460, state)) return {};
    return state.accepted;
}
}
