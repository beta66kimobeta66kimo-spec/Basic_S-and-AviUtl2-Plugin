#define WIN32_LEAN_AND_MEAN
#include "Standalone/StandaloneImportDialog.h"

#include "DataImportWorkflow.h"
#include "DelimitedTextParser.h"
#include "UIStrings.h"
#include "XDataStorage.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <commdlg.h>
#include <commctrl.h>
#include <uxtheme.h>

#include <algorithm>
#include <charconv>
#include <string>
#include <vector>

namespace
{
constexpr wchar_t kClassName[] = L"BasicSStandaloneImportDialog";
enum : int { IdHeader = 1, IdX, IdY, IdPreview, IdStatus, IdImport, IdCancel,
    IdTypeColumn, IdType, IdTypeColumnLabel, IdTypeLabel, IdDestination,
    IdDestinationLabel };

std::wstring Utf8ToWide(std::string_view text)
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

struct Session
{
    StandaloneImportMode mode = StandaloneImportMode::LegacySingleSeries;
    DataImport::ParsedTable table;
    DataImport::ImportResult candidate;
    DataImport::TypedImportResult typedCandidate;
    DataImport::ImportColumnSelection selection;
    std::vector<DataImport::ImportColumnType> columnTypes;
    std::optional<StandaloneImportResult> accepted;
    HWND window{}, header{}, x{}, y{}, typeColumn{}, type{}, destination{},
        preview{}, status{}, importButton{};
    bool done = false;
};

std::wstring Tr(std::wstring_view english, std::wstring_view chinese)
{
    return std::wstring(GetUILanguage() == UILanguage::TraditionalChinese
        ? chinese : english);
}

std::string FormatNumber(double value)
{
    char buffer[64]{};
    const auto converted = std::to_chars(buffer, buffer + sizeof(buffer), value,
        std::chars_format::general, 6);
    return converted.ec == std::errc{}
        ? std::string(buffer, converted.ptr) : std::string("?");
}

std::string FormatTypedPreview(const DataModel::TypedDataset& dataset,
    const std::vector<std::size_t>& missingCounts, std::size_t maximumRows = 12)
{
    const auto typeName = [](DataModel::DatasetValueType type) {
        switch (type)
        {
        case DataModel::DatasetValueType::Numeric: return "numeric";
        case DataModel::DatasetValueType::Categorical: return "category";
        case DataModel::DatasetValueType::Ordinal: return "ordinal";
        case DataModel::DatasetValueType::Temporal: return "temporal";
        case DataModel::DatasetValueType::Textual: return "text";
        }
        return "unknown";
    };
    std::string result;
    for (std::size_t column = 0; column < dataset.columns.size(); ++column)
    {
        if (column != 0) result += " | ";
        result += dataset.columns[column].displayName;
    }
    result += "\r\n";
    for (std::size_t column = 0; column < dataset.columns.size(); ++column)
    {
        if (column != 0) result += " | ";
        result += "[";
        result += typeName(dataset.columns[column].valueType);
        result += ", missing=" + std::to_string(column < missingCounts.size()
            ? missingCounts[column] : 0) + "]";
    }
    result += "\r\n";
    const std::size_t rowCount = (std::min)(dataset.rows.size(), maximumRows);
    for (std::size_t row = 0; row < rowCount; ++row)
    {
        for (std::size_t column = 0;
            column < dataset.rows[row].cells.size(); ++column)
        {
            if (column != 0) result += " | ";
            const auto& cell = dataset.rows[row].cells[column];
            if (cell.status == DataModel::DatasetCellStatus::Missing)
                result += "<missing>";
            else if (cell.HasFiniteValue()) result += FormatNumber(cell.value);
            else if (cell.HasTextValue()) result += cell.textValue;
            else if (cell.HasCategoryValue())
            {
                const auto& categories = dataset.columns[column].categories;
                const auto found = std::find_if(categories.begin(), categories.end(),
                    [&](const auto& category) { return category.id == cell.textValue; });
                result += found == categories.end() ? cell.textValue
                    : found->displayName;
            }
            else result += "?";
        }
        result += "\r\n";
    }
    if (dataset.rows.size() > rowCount) result += "...";
    return result;
}

Session* State(HWND window) noexcept
{
    return reinterpret_cast<Session*>(GetWindowLongPtrW(window, GWLP_USERDATA));
}

void AddComboItem(HWND combo, std::wstring_view text, LPARAM data)
{
    const std::wstring value(text);
    const LRESULT index = SendMessageW(combo, CB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(value.c_str()));
    if (index >= 0) SendMessageW(combo, CB_SETITEMDATA, index, data);
}

int ComboData(HWND combo, int fallback)
{
    const LRESULT index = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (index < 0) return fallback;
    const LRESULT value = SendMessageW(combo, CB_GETITEMDATA, index, 0);
    return value == CB_ERR ? fallback : static_cast<int>(value);
}

void SetComboData(HWND combo, int value)
{
    const int count = static_cast<int>(SendMessageW(combo, CB_GETCOUNT, 0, 0));
    for (int index = 0; index < count; ++index)
        if (SendMessageW(combo, CB_GETITEMDATA, index, 0) == value)
        { SendMessageW(combo, CB_SETCURSEL, index, 0); return; }
}

HWND CreateControl(HWND parent, const wchar_t* kind, const wchar_t* text,
    DWORD style, int id)
{
    HWND control = CreateWindowExW(0, kind, text, WS_CHILD | WS_VISIBLE | style,
        0, 0, 1, 1, parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    if (control) SendMessageW(control, WM_SETFONT,
        reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    if (control) SetWindowTheme(control, L"DarkMode_Explorer", nullptr);
    return control;
}

void PopulateColumns(Session& state)
{
    SendMessageW(state.x, CB_RESETCONTENT, 0, 0);
    SendMessageW(state.y, CB_RESETCONTENT, 0, 0);
    AddComboItem(state.x, GetString(UIStringKey::NoneOrdinal), -1);
    DataImport::ImportColumnSelection probe;
    probe.headerMode = ComboData(state.header, 0) == 1
        ? DataImport::HeaderMode::FirstRowHeader
        : DataImport::HeaderMode::NoHeader;
    const auto names = DataImport::BuildColumnDisplayNames(state.table,
        probe.headerMode, "Column");
    for (std::size_t index = 0; index < names.size(); ++index)
    {
        const std::wstring name = Utf8ToWide(names[index]);
        AddComboItem(state.x, name, static_cast<LPARAM>(index));
        AddComboItem(state.y, name, static_cast<LPARAM>(index));
    }
    SendMessageW(state.x, CB_SETCURSEL, 0, 0);
    SendMessageW(state.y, CB_SETCURSEL, 0, 0);
    if (state.mode == StandaloneImportMode::LegacySingleSeries)
    {
        SendMessageW(state.x, CB_SETCURSEL,
            state.table.columnCount >= 2 ? 1 : 0, 0);
        SendMessageW(state.y, CB_SETCURSEL,
            state.table.columnCount >= 2 ? 2 : 0, 0);
    }

    if (state.columnTypes.size() != state.table.columnCount)
        state.columnTypes.assign(state.table.columnCount,
            DataImport::ImportColumnType::Auto);
    if (state.typeColumn)
    {
        SendMessageW(state.typeColumn, CB_RESETCONTENT, 0, 0);
        for (std::size_t index = 0; index < names.size(); ++index)
            AddComboItem(state.typeColumn, Utf8ToWide(names[index]),
                static_cast<LPARAM>(index));
        SendMessageW(state.typeColumn, CB_SETCURSEL, 0, 0);
        SendMessageW(state.type, CB_SETCURSEL, 0, 0);
    }
}

void SelectSuggestedNumericMapping(Session& state)
{
    DataImport::TypedImportOptions options;
    options.headerMode = ComboData(state.header, 0) == 1
        ? DataImport::HeaderMode::FirstRowHeader
        : DataImport::HeaderMode::NoHeader;
    options.columnTypes = state.columnTypes;
    const auto typed = DataImport::BuildTypedDataset(state.table, options);
    if (!typed.Succeeded()) return;
    std::vector<std::size_t> numeric;
    for (std::size_t index = 0; index < typed.dataset.columns.size(); ++index)
        if (typed.dataset.columns[index].valueType ==
            DataModel::DatasetValueType::Numeric) numeric.push_back(index);
    SendMessageW(state.x, CB_SETCURSEL, 0, 0); // ordinal unless requested
    if (!numeric.empty())
        SendMessageW(state.y, CB_SETCURSEL,
            static_cast<WPARAM>(numeric.front()), 0);
}

void Validate(Session& state)
{
    DataImport::ImportColumnSelection selection;
    selection.headerMode = ComboData(state.header, 0) == 1
        ? DataImport::HeaderMode::FirstRowHeader
        : DataImport::HeaderMode::NoHeader;
    const int x = ComboData(state.x, -1);
    if (x >= 0) selection.xColumn = static_cast<std::size_t>(x);
    selection.yColumn = static_cast<std::size_t>((std::max)(0,
        ComboData(state.y, 0)));
    state.candidate = DataImport::BuildNumericImportDataset(state.table,
        selection, XData::kCapacity);
    DataImport::TypedImportOptions typedOptions;
    typedOptions.headerMode = selection.headerMode;
    typedOptions.xColumn = selection.xColumn;
    typedOptions.yColumn = selection.yColumn;
    typedOptions.columnTypes = state.columnTypes;
    state.typedCandidate = DataImport::BuildTypedDataset(state.table,
        typedOptions);
    state.selection = selection;
    const bool valid = state.typedCandidate.Succeeded() &&
        (state.mode != StandaloneImportMode::LegacySingleSeries ||
            state.candidate.Succeeded());
    if (valid)
    {
        const std::string previewText = state.mode ==
                StandaloneImportMode::LegacySingleSeries
            ? DataImport::FormatImportPreview(state.candidate.dataset)
            : FormatTypedPreview(state.typedCandidate.dataset,
                state.typedCandidate.missingValueCounts);
        const std::wstring text = Utf8ToWide(previewText);
        SetWindowTextW(state.preview, text.c_str());
        std::wstring status;
        if (state.mode != StandaloneImportMode::LegacySingleSeries)
        {
            status = Tr(L"Dataset parsed successfully. Rows: ",
                L"Dataset \u89e3\u6790\u6210\u529f\u3002\u5217\u6578\uff1a");
            status += std::to_wstring(state.typedCandidate.dataset.rows.size());
            status += Tr(L", columns: ", L"\uff0c\u6b04\u6578\uff1a");
            status += std::to_wstring(state.typedCandidate.dataset.columns.size());
        }
        else if (state.table.columnCount > 2)
        {
            status = Tr(
                L"Legacy chart import applies selected X/Y only. Use Workflow Dataset to retain all columns.",
                L"\u820a\u7248\u5716\u8868\u532f\u5165\u53ea\u5957\u7528\u9078\u5b9a\u7684 X/Y\uff1b\u82e5\u8981\u4fdd\u7559\u5168\u90e8\u6b04\u4f4d\uff0c\u8acb\u4f7f\u7528 Workflow Dataset\u3002");
        }
        else
        {
            status = std::wstring(GetString(UIStringKey::ParsedRows));
            status += L": " + std::to_wstring(state.candidate.dataset.rows.size());
        }
        SetWindowTextW(state.status, status.c_str());
        EnableWindow(state.importButton, TRUE);
    }
    else
    {
        UIStringKey key = UIStringKey::InvalidImportData;
        const auto& failed = !state.typedCandidate.Succeeded()
            ? state.typedCandidate.error : state.candidate.error;
        switch (failed.code)
        {
        case DataImport::ImportErrorCode::NoDataRows:
            key = UIStringKey::NoDataRowsImport; break;
        case DataImport::ImportErrorCode::EmptyNumericField:
            key = UIStringKey::EmptyNumericImport; break;
        case DataImport::ImportErrorCode::InvalidNumber:
        case DataImport::ImportErrorCode::NonFiniteNumber:
            key = UIStringKey::InvalidNumberImport; break;
        case DataImport::ImportErrorCode::MissingSelectedColumn:
        case DataImport::ImportErrorCode::InvalidColumnIndex:
            key = UIStringKey::MissingColumnImport; break;
        case DataImport::ImportErrorCode::TooManyRows:
            key = UIStringKey::Maximum100ImportRows; break;
        default: break;
        }
        std::wstring error(GetString(key));
        const std::string detailed = DataImport::FormatImportErrorEnglish(failed);
        if (!detailed.empty()) error += L" - " + Utf8ToWide(detailed);
        SetWindowTextW(state.preview, L"");
        SetWindowTextW(state.status, error.c_str());
        EnableWindow(state.importButton, FALSE);
    }
}

void Layout(Session& state)
{
    RECT client{}; GetClientRect(state.window, &client);
    const int margin = 14, label = 18, control = 28, gap = 8;
    const int width = (std::max)(1L, client.right - margin * 2);
    const int third = (width - gap * 2) / 3;
    int y = margin;
    const HWND labels[] = {GetDlgItem(state.window, 20),
        GetDlgItem(state.window, 21), GetDlgItem(state.window, 22)};
    for (int index = 0; index < 3; ++index)
        MoveWindow(labels[index], margin + index * (third + gap), y,
            third, label, TRUE);
    y += label + 3;
    MoveWindow(state.header, margin, y, third, 100, TRUE);
    MoveWindow(state.x, margin + third + gap, y, third, 180, TRUE);
    MoveWindow(state.y, margin + (third + gap) * 2, y, third, 180, TRUE);
    y += control + gap;
    if (state.mode != StandaloneImportMode::LegacySingleSeries)
    {
        const int half = (width - gap) / 2;
        MoveWindow(GetDlgItem(state.window, IdTypeColumnLabel), margin, y,
            half, label, TRUE);
        MoveWindow(GetDlgItem(state.window, IdTypeLabel), margin + half + gap,
            y, half, label, TRUE);
        y += label + 3;
        MoveWindow(state.typeColumn, margin, y, half, 180, TRUE);
        MoveWindow(state.type, margin + half + gap, y, half, 180, TRUE);
        y += control + gap;
    }
    if (state.mode == StandaloneImportMode::WorkflowDataset)
    {
        MoveWindow(GetDlgItem(state.window, IdDestinationLabel), margin, y,
            width, label, TRUE);
        y += label + 3;
        MoveWindow(state.destination, margin, y, width, 120, TRUE);
        y += control + gap;
    }
    MoveWindow(state.preview, margin, y, width,
        (std::max)(80L, client.bottom - y - 84), TRUE);
    MoveWindow(state.status, margin, client.bottom - 70, width, 24, TRUE);
    const int buttonWidth = 120;
    MoveWindow(state.importButton, client.right - margin - buttonWidth * 2 - gap,
        client.bottom - 40, buttonWidth, control, TRUE);
    MoveWindow(GetDlgItem(state.window, IdCancel),
        client.right - margin - buttonWidth, client.bottom - 40,
        buttonWidth, control, TRUE);
}

LRESULT CALLBACK Procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    Session* state = State(window);
    switch (message)
    {
    case WM_CREATE:
    {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        state = static_cast<Session*>(create->lpCreateParams);
        state->window = window;
        SetWindowLongPtrW(window, GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(state));
        constexpr DWORD combo = CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL;
        CreateControl(window, L"STATIC", GetString(UIStringKey::Header).data(),
            SS_LEFT, 20);
        CreateControl(window, L"STATIC", GetString(UIStringKey::XColumn).data(),
            SS_LEFT, 21);
        CreateControl(window, L"STATIC", GetString(UIStringKey::YColumn).data(),
            SS_LEFT, 22);
        state->header = CreateControl(window, WC_COMBOBOXW, L"", combo, IdHeader);
        state->x = CreateControl(window, WC_COMBOBOXW, L"", combo, IdX);
        state->y = CreateControl(window, WC_COMBOBOXW, L"", combo, IdY);
        if (state->mode != StandaloneImportMode::LegacySingleSeries)
        {
            /* Replaced below with escaped Unicode literals so this source is
               safe under the existing MSVC Traditional-Chinese code page.
            CreateControl(window, L"STATIC",
                Tr(L"Column type override", L"欄位型別覆寫").c_str(), SS_LEFT,
                IdTypeColumnLabel);
            CreateControl(window, L"STATIC",
                Tr(L"Type", L"型別").c_str(), SS_LEFT, IdTypeLabel);
            state->typeColumn = CreateControl(window, WC_COMBOBOXW, L"", combo,
                IdTypeColumn);
            state->type = CreateControl(window, WC_COMBOBOXW, L"", combo, IdType);
            AddComboItem(state->type, Tr(L"Auto", L"自動"),
                static_cast<LPARAM>(DataImport::ImportColumnType::Auto));
            AddComboItem(state->type, Tr(L"Numeric", L"數值"),
                static_cast<LPARAM>(DataImport::ImportColumnType::Numeric));
            AddComboItem(state->type, Tr(L"Category", L"類別"),
                static_cast<LPARAM>(DataImport::ImportColumnType::Categorical));
            AddComboItem(state->type, Tr(L"Text", L"文字"),
                static_cast<LPARAM>(DataImport::ImportColumnType::Textual));
            */
            CreateControl(window, L"STATIC",
                Tr(L"Column type override", L"\u6b04\u4f4d\u578b\u5225\u8986\u5beb").c_str(),
                SS_LEFT, IdTypeColumnLabel);
            CreateControl(window, L"STATIC", Tr(L"Type", L"\u578b\u5225").c_str(),
                SS_LEFT, IdTypeLabel);
            state->typeColumn = CreateControl(window, WC_COMBOBOXW, L"", combo,
                IdTypeColumn);
            state->type = CreateControl(window, WC_COMBOBOXW, L"", combo, IdType);
            AddComboItem(state->type, Tr(L"Auto", L"\u81ea\u52d5"),
                static_cast<LPARAM>(DataImport::ImportColumnType::Auto));
            AddComboItem(state->type, Tr(L"Numeric", L"\u6578\u503c"),
                static_cast<LPARAM>(DataImport::ImportColumnType::Numeric));
            AddComboItem(state->type, Tr(L"Category", L"\u985e\u5225"),
                static_cast<LPARAM>(DataImport::ImportColumnType::Categorical));
            AddComboItem(state->type, Tr(L"Text", L"\u6587\u5b57"),
                static_cast<LPARAM>(DataImport::ImportColumnType::Textual));
        }
        if (state->mode == StandaloneImportMode::WorkflowDataset)
        {
            /* Replaced below with escaped Unicode literals.
            CreateControl(window, L"STATIC",
                Tr(L"Workflow destination", L"Workflow 匯入目的地").c_str(),
                SS_LEFT, IdDestinationLabel);
            state->destination = CreateControl(window, WC_COMBOBOXW, L"", combo,
                IdDestination);
            AddComboItem(state->destination,
                Tr(L"Replace selected Data node", L"取代已選取的 Data 節點"),
                static_cast<LPARAM>(StandaloneImportDestination::
                    ReplaceSelectedWorkflowDataNode));
            AddComboItem(state->destination,
                Tr(L"Create new Data node", L"建立新的 Data 節點"),
                static_cast<LPARAM>(StandaloneImportDestination::
                    CreateWorkflowDataNode));
            SendMessageW(state->destination, CB_SETCURSEL, 0, 0);
            */
            CreateControl(window, L"STATIC",
                Tr(L"Workflow destination", L"Workflow \u532f\u5165\u76ee\u7684\u5730").c_str(),
                SS_LEFT, IdDestinationLabel);
            state->destination = CreateControl(window, WC_COMBOBOXW, L"", combo,
                IdDestination);
            AddComboItem(state->destination,
                Tr(L"Replace selected Data node",
                    L"\u53d6\u4ee3\u5df2\u9078\u53d6\u7684 Data \u7bc0\u9ede"),
                static_cast<LPARAM>(StandaloneImportDestination::
                    ReplaceSelectedWorkflowDataNode));
            AddComboItem(state->destination,
                Tr(L"Create new Data node", L"\u5efa\u7acb\u65b0\u7684 Data \u7bc0\u9ede"),
                static_cast<LPARAM>(StandaloneImportDestination::
                    CreateWorkflowDataNode));
            SendMessageW(state->destination, CB_SETCURSEL, 0, 0);
        }
        state->preview = CreateControl(window, L"EDIT", L"",
            ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL |
            WS_BORDER, IdPreview);
        state->status = CreateControl(window, L"STATIC", L"", SS_LEFT, IdStatus);
        state->importButton = CreateControl(window, L"BUTTON",
            state->mode != StandaloneImportMode::LegacySingleSeries
                ? Tr(L"Import Dataset", L"\u532f\u5165 Dataset").c_str()
                : Tr(L"Import X/Y", L"\u532f\u5165 X/Y").c_str(),
            BS_DEFPUSHBUTTON, IdImport);
        CreateControl(window, L"BUTTON", GetString(UIStringKey::Cancel).data(),
            BS_PUSHBUTTON, IdCancel);
        AddComboItem(state->header, GetString(UIStringKey::NoHeader), 0);
        AddComboItem(state->header, GetString(UIStringKey::FirstRowIsHeader), 1);
        DataImport::ImportColumnSelection suggestion;
        suggestion.xColumn = state->table.columnCount >= 2
            ? std::optional<std::size_t>{0} : std::nullopt;
        suggestion.yColumn = state->table.columnCount >= 2 ? 1 : 0;
        const bool header = state->mode == StandaloneImportMode::LegacySingleSeries
            ? DataImport::LooksLikeHeader(state->table, suggestion)
            : DataImport::LooksLikeTypedHeader(state->table);
        SendMessageW(state->header, CB_SETCURSEL, header ? 1 : 0, 0);
        PopulateColumns(*state);
        if (state->mode != StandaloneImportMode::LegacySingleSeries)
            SelectSuggestedNumericMapping(*state);
        Validate(*state);
        Layout(*state);
        return 0;
    }
    case WM_SIZE: if (state) Layout(*state); return 0;
    case WM_COMMAND:
        if (!state) break;
        if (LOWORD(wParam) == IdHeader && HIWORD(wParam) == CBN_SELCHANGE)
        {
            PopulateColumns(*state);
            if (state->mode != StandaloneImportMode::LegacySingleSeries)
                SelectSuggestedNumericMapping(*state);
            Validate(*state); return 0;
        }
        if ((LOWORD(wParam) == IdX || LOWORD(wParam) == IdY) &&
            HIWORD(wParam) == CBN_SELCHANGE)
        { Validate(*state); return 0; }
        if (LOWORD(wParam) == IdTypeColumn && HIWORD(wParam) == CBN_SELCHANGE)
        {
            const int column = ComboData(state->typeColumn, 0);
            if (column >= 0 && static_cast<std::size_t>(column) <
                    state->columnTypes.size())
                SetComboData(state->type, static_cast<int>(
                    state->columnTypes[static_cast<std::size_t>(column)]));
            return 0;
        }
        if (LOWORD(wParam) == IdType && HIWORD(wParam) == CBN_SELCHANGE)
        {
            const int column = ComboData(state->typeColumn, 0);
            if (column >= 0 && static_cast<std::size_t>(column) <
                    state->columnTypes.size())
                state->columnTypes[static_cast<std::size_t>(column)] =
                    static_cast<DataImport::ImportColumnType>(ComboData(
                        state->type, 0));
            Validate(*state); return 0;
        }
        if (LOWORD(wParam) == IdImport && HIWORD(wParam) == BN_CLICKED &&
            state->typedCandidate.Succeeded() &&
            (state->mode != StandaloneImportMode::LegacySingleSeries ||
                state->candidate.Succeeded()))
        {
            const auto destination = state->mode == StandaloneImportMode::WorkflowDataset
                ? static_cast<StandaloneImportDestination>(ComboData(
                    state->destination, static_cast<int>(StandaloneImportDestination::
                        ReplaceSelectedWorkflowDataNode)))
                : StandaloneImportDestination::MainDataset;
            state->accepted = StandaloneImportResult{state->candidate.dataset,
                state->typedCandidate.dataset, state->selection, destination};
            state->done = true;
            DestroyWindow(window); return 0; }
        if (LOWORD(wParam) == IdCancel && HIWORD(wParam) == BN_CLICKED)
        { state->done = true; DestroyWindow(window); return 0; }
        break;
    case WM_CLOSE:
        if (state) state->done = true;
        DestroyWindow(window); return 0;
    case WM_ERASEBKGND:
        if (state)
        {
            RECT client{}; GetClientRect(window, &client);
            HBRUSH brush=CreateSolidBrush(Workflow::WorkspaceUI::Panel);
            FillRect(reinterpret_cast<HDC>(wParam),&client,brush);
            DeleteObject(brush); return 1;
        }break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
        SetTextColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Panel);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Panel);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetTextColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Input);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Input);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
}

std::optional<StandaloneImportResult> ShowStandaloneImportDialog(HWND owner,
    StandaloneImportMode mode)
{
    wchar_t path[MAX_PATH]{};
    OPENFILENAMEW file{sizeof(file)};
    file.hwndOwner = owner;
    std::wstring filter;
    const auto addFilter = [&filter](std::wstring_view label,
        std::wstring_view pattern)
    {
        filter.append(label); filter.push_back(L'\0');
        filter.append(pattern); filter.push_back(L'\0');
    };
    addFilter(GetString(UIStringKey::AllSupportedFiles), L"*.txt;*.csv;*.tsv");
    addFilter(GetString(UIStringKey::CsvFiles), L"*.csv");
    addFilter(GetString(UIStringKey::TsvFiles), L"*.tsv");
    addFilter(GetString(UIStringKey::TextFiles), L"*.txt");
    addFilter(GetString(UIStringKey::AllFiles), L"*.*");
    filter.push_back(L'\0');
    file.lpstrFilter = filter.c_str();
    file.lpstrFile = path;
    file.nMaxFile = MAX_PATH;
    file.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameW(&file)) return std::nullopt;
    const auto bytes = DataImport::ReadRawFileBytes(path);
    if (!bytes.Succeeded())
    {
        MessageBoxW(owner, GetString(UIStringKey::FileReadFailed).data(),
            GetString(UIStringKey::ImportDataTitle).data(), MB_OK | MB_ICONERROR);
        return std::nullopt;
    }
    const auto parsed = DataImport::ParseDelimitedText(bytes.bytes,
        DataImport::DelimiterMode::Auto);
    if (!parsed.Succeeded())
    {
        std::wstring message(GetString(UIStringKey::InvalidImportData));
        message += L"\n" + Utf8ToWide(
            DataImport::FormatParseErrorEnglish(parsed.error));
        MessageBoxW(owner, message.c_str(),
            GetString(UIStringKey::ImportDataTitle).data(), MB_OK | MB_ICONERROR);
        return std::nullopt;
    }

    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = Procedure;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.hbrBackground = nullptr;
    windowClass.lpszClassName = kClassName;
    RegisterClassW(&windowClass);
    Session session;
    session.mode = mode;
    session.table = parsed.table;
    HWND window = CreateWindowExW(WS_EX_DLGMODALFRAME, kClassName,
        mode == StandaloneImportMode::WorkflowDataset
            ? Tr(L"Import Complete Dataset", L"\u532f\u5165\u5b8c\u6574 Dataset").c_str()
            : GetString(UIStringKey::ImportDataTitle).data(),
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME,
        CW_USEDEFAULT, CW_USEDEFAULT, 660, 480, owner, nullptr,
        GetModuleHandleW(nullptr), &session);
    if (!window) return std::nullopt;
    EnableWindow(owner, FALSE);
    ShowWindow(window, SW_SHOW);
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
