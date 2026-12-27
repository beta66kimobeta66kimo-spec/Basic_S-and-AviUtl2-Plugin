#define WIN32_LEAN_AND_MEAN
#include "Workflow/WorkspaceAppearance.h"
#include "Standalone/StandaloneImportDialog.h"
#include "Standalone/ImportDiagnostics.h"
#include "Standalone/DatasetManagerPresentation.h"

#include "DataImportWorkflow.h"
#include "Application/DataTaskExecutor.h"
#include "DelimitedTextParser.h"
#include "PackedImport.h"
#include <psapi.h>

static void CheckImportBudget(uint64_t additional) {
    MEMORYSTATUSEX m{sizeof(m)};
    PROCESS_MEMORY_COUNTERS_EX p{};
    constexpr uint64_t mib=1048576;
    if(!GlobalMemoryStatusEx(&m) ||
       !K32GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&p),sizeof(p)) ||
       additional>(sizeof(void*)==8?1536:480)*mib ||
       p.PrivateUsage+additional>(sizeof(void*)==8?4096:1400)*mib ||
       additional+512*mib>m.ullAvailVirtual ||
       additional+512*mib+(std::max)(additional,512*mib)>(std::min)(m.ullAvailPhys,m.ullAvailPageFile))
        throw std::length_error("Insufficient memory for safe import and rollback. Close other applications or split the dataset.");
}
#include "DatasetInspection.h"
#include "UIStrings.h"
#include "XDataStorage.h"
#include "Workflow/WorkflowWorkspaceUI.h"

#include <commdlg.h>
#include <commctrl.h>
#include <uxtheme.h>

#include <algorithm>
#include <charconv>
#include <share.h>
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

struct ImportJob {
    DataImport::TypedImportResult result;
    std::atomic<bool> done=false;
    std::atomic<unsigned> progress=0;
    std::stop_source stop;
    std::string error;
};
struct LoadJob {
    std::shared_ptr<const DataImport::ParsedTable> table;
    std::shared_ptr<const DataImport::PackedImport> packed;
    std::atomic<bool> done=false;
    std::atomic<unsigned> progress=0;
    std::stop_source stop;
    std::string error;
};
struct Session
{
    StandaloneImportMode mode = StandaloneImportMode::LegacySingleSeries;
    std::shared_ptr<const DataImport::ParsedTable> table;
    std::shared_ptr<const DataImport::PackedImport> packed;
    std::shared_ptr<ImportJob> job;
    std::shared_ptr<LoadJob> load;
    std::wstring path;
    bool pendingValidation=false;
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
        case DataModel::DatasetValueType::Numeric: return "Float64";
        case DataModel::DatasetValueType::Int64: return "Int64";
        case DataModel::DatasetValueType::Boolean: return "Boolean";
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
            else result += DataModel::FormatDatasetCell(dataset.columns[column],cell);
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
    if (control) Workflow::WorkspaceUI::Native::ApplyControl(control);
    if (control) SetWindowTheme(control, Workflow::WorkspaceUI::Native::ThemeName(), nullptr);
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
    const auto names = DataImport::BuildColumnDisplayNames(*state.table,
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
            state.table->columnCount >= 2 ? 1 : 0, 0);
        SendMessageW(state.y, CB_SETCURSEL,
            state.table->columnCount >= 2 ? 2 : 0, 0);
    }

    if (state.columnTypes.size() != state.table->columnCount)
        state.columnTypes.assign(state.table->columnCount,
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
    // Mapping is presentation only. Build the full typed candidate once in Validate.
    SendMessageW(state.x,CB_SETCURSEL,0,0);
    SendMessageW(state.y,CB_SETCURSEL,0,0);
}
void PresentValidation(Session& state);
void Validate(Session& state)
{
    EnableWindow(state.importButton,FALSE);
    if(!state.table)return;
    if(state.job) {state.job->stop.request_stop();state.pendingValidation=true;return;}
    DataImport::ImportColumnSelection selection;
    selection.headerMode=ComboData(state.header,0)==1?DataImport::HeaderMode::FirstRowHeader:DataImport::HeaderMode::NoHeader;
    const int x=ComboData(state.x,-1);if(x>=0)selection.xColumn=std::size_t(x);
    selection.yColumn=std::size_t((std::max)(0,ComboData(state.y,0)));state.selection=selection;
    if(state.mode==StandaloneImportMode::LegacySingleSeries)
        state.candidate=DataImport::BuildNumericImportDataset(*state.table,selection,XData::kCapacity);
    DataImport::TypedImportOptions options;options.headerMode=selection.headerMode;
    options.xColumn=selection.xColumn;options.yColumn=selection.yColumn;options.columnTypes=state.columnTypes;
    auto job=std::make_shared<ImportJob>();auto table=state.table;
    state.typedCandidate={};
    const bool submitted=Application::SharedDataTaskExecutor().Submit([job,table,packed=state.packed,options=std::move(options)](std::stop_token shuttingDown)mutable {
        try {
            options.cancelled=[&]{return shuttingDown.stop_requested() || job->stop.stop_requested();};
            options.progress=[&](std::size_t done,std::size_t total){if(done%65536==0)Standalone::ImportDiagnostics::Record("rows",double(done));
                job->progress.store(total?unsigned(done*100/total):100);};
            DataImport::ImportProfile profile;options.profile=&profile;
            if(packed)CheckImportBudget(packed->persistent()+(64ULL<<20));
            job->result=packed?DataImport::BuildPacked(*packed,options):DataImport::BuildTypedDataset(*table,options);
            Standalone::ImportDiagnostics::Record("type_inference",profile.inferenceMs);
            Standalone::ImportDiagnostics::Record("category_domain",profile.categoryMs);
            Standalone::ImportDiagnostics::Record("cells_and_storage",profile.cellsAndStorageMs);
            Standalone::ImportDiagnostics::Record("dataset_validation",profile.validationMs);
        }catch(const std::exception& error){job->error=error.what();}catch(...){job->error="Import failed";}
        job->done.store(true,std::memory_order_release);
    },512ULL*1024*1024,Application::DataTaskExecutor::Priority::Interactive);
    if(!submitted){state.pendingValidation=true;SetTimer(state.window,2,50,nullptr);SetWindowTextW(state.status,Tr(L"Import queue or memory budget is full. Retry after the current task finishes.",L"\u532f\u5165\u4f47\u5217\u6216\u8a18\u61b6\u9ad4\u9810\u7b97\u5df2\u6eff\u3002").c_str());return;}
    state.pendingValidation=false;state.job=std::move(job);SetTimer(state.window,2,50,nullptr);
    SetWindowTextW(state.status,Tr(L"Preparing typed import... Cancel keeps the project unchanged.",L"\u6b63\u5728\u6e96\u5099\u532f\u5165\uff0c\u53d6\u6d88\u4e0d\u6703\u8b8a\u66f4\u5c08\u6848\u3002").c_str());
}
void PresentValidation(Session& state)
{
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
        const auto previewBegin=Standalone::ImportDiagnostics::Clock::now();
        const std::wstring text = Utf8ToWide(previewText);
        Standalone::ImportDiagnostics::Record("preview_utf8_to_utf16",previewBegin);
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
        else if (state.table->columnCount > 2)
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

void PrepareLoadedTable(Session& state)
{
        DataImport::ImportColumnSelection suggestion;
        suggestion.xColumn = state.table->columnCount >= 2
            ? std::optional<std::size_t>{0} : std::nullopt;
        suggestion.yColumn = state.table->columnCount >= 2 ? 1 : 0;
        const bool header = state.mode == StandaloneImportMode::LegacySingleSeries
            ? DataImport::LooksLikeHeader(*state.table, suggestion)
            : DataImport::LooksLikeTypedHeader(*state.table);
        SendMessageW(state.header, CB_SETCURSEL, header ? 1 : 0, 0);
        PopulateColumns(state);
        if (state.mode != StandaloneImportMode::LegacySingleSeries)
            SelectSuggestedNumericMapping(state);
        Validate(state);
}
void StartLoad(Session& state)
{
    for(HWND control:{state.header,state.x,state.y,state.type,state.typeColumn,state.importButton})EnableWindow(control,FALSE);
    auto job=std::make_shared<LoadJob>();auto path=state.path;
    const bool submitted=Application::SharedDataTaskExecutor().Submit([job,path,legacy=state.mode==StandaloneImportMode::LegacySingleSeries](std::stop_token stopping){
        try {
            if(!legacy){
                DataImport::ParseControl control;
                control.cancelled=[&]{return stopping.stop_requested()||job->stop.stop_requested();};
                control.progress=[&](size_t done,size_t total){job->progress.store(unsigned(done*100/total));};
                std::ifstream in(path.c_str(),std::ios::binary|std::ios::ate,_SH_DENYWR);
                if(!in||in.tellg()<0)throw std::runtime_error("Cannot open dataset for stable reading");
                if(in.tellg()>std::streamoff(DataImport::datasetFileLimit))
                    throw std::length_error("Dataset input exceeds 128 MiB. Split the file.");
                const auto length=static_cast<size_t>(in.tellg());
                in.seekg(0);
                DataImport::StreamProfile profile;
                CheckImportBudget((std::min<uint64_t>)(length*6,240ULL<<20)+(64ULL<<20));
                Standalone::ImportDiagnostics::Record("before_parse",0.);
                auto packed=std::make_shared<DataImport::PackedImport>();
                auto parsed=DataImport::ParsePacked(in,length,DataImport::DelimiterMode::Auto,*packed,&control,&profile);
                if(parsed.Succeeded())job->packed=std::move(packed);
                Standalone::ImportDiagnostics::Record("file_io",profile.readMs);
                Standalone::ImportDiagnostics::Record("parse_and_utf8_validation",profile.parseMs);
                if(parsed.Succeeded())job->table=std::make_shared<const DataImport::ParsedTable>(std::move(parsed.table));
                else {
                    job->error=DataImport::FormatParseErrorEnglish(parsed.error);
                    if(parsed.error.code==DataImport::ParseErrorCode::TooManyFields)job->error+=" Limit 10,010,000 fields including headers.";
                    if(parsed.error.code==DataImport::ParseErrorCode::TooManyRows)job->error+=" Limit 1,000,000 data rows plus one optional header.";
                    if(parsed.error.code==DataImport::ParseErrorCode::FieldTooLong)job->error+=" Limit 1 MiB per field.";
                }
            }else{
            const auto ioBegin=Standalone::ImportDiagnostics::Clock::now();
            const auto bytes=DataImport::ReadRawFileBytes(path);
            Standalone::ImportDiagnostics::Record("file_io",ioBegin);
            if(!bytes.Succeeded())job->error="Unable to read file";
            else {
                DataImport::ParseControl control;
                control.cancelled=[&]{return stopping.stop_requested() || job->stop.stop_requested();};
                control.progress=[&](std::size_t done,std::size_t total){if(done%65536==0)Standalone::ImportDiagnostics::Record("rows",double(done));
                job->progress.store(total?unsigned(done*100/total):100);};
                const auto parseBegin=Standalone::ImportDiagnostics::Clock::now();
                auto parsed=DataImport::ParseDelimitedText(bytes.bytes,DataImport::DelimiterMode::Auto,{},&control);
                Standalone::ImportDiagnostics::Record("parse_and_utf8_validation",parseBegin);
                if(parsed.Succeeded())job->table=std::make_shared<const DataImport::ParsedTable>(std::move(parsed.table));
                else job->error=DataImport::FormatParseErrorEnglish(parsed.error);
            }
            }
        }catch(const std::exception& e){job->error=e.what();}catch(...){job->error="Import read/parse failed";}
        job->done.store(true,std::memory_order_release);
    },512ULL*1024*1024,Application::DataTaskExecutor::Priority::Interactive);
    if(!submitted){SetWindowTextW(state.status,L"Import queue or memory budget is full.");return;}
    state.load=std::move(job);SetTimer(state.window,1,50,nullptr);
}

void Layout(Session& state)
{
    RECT client{}; GetClientRect(state.window, &client);
    const int margin = 14, gap = 8;
    const int label = MulDiv(20, GetDpiForWindow(state.window), 96);
    const int control = label + 8;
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
    const int buttonsY = client.bottom - control - 12;
    const int statusY = buttonsY - label - gap;
    MoveWindow(state.preview, margin, y, width, (std::max)(1, statusY-y-gap), TRUE);
    MoveWindow(state.status, margin, statusY, width, label+2, TRUE);
    const int buttonWidth = (std::min)((width-gap)/2, MulDiv(152,GetDpiForWindow(state.window),96));
    MoveWindow(state.importButton, client.right - margin - buttonWidth * 2 - gap,
        buttonsY, buttonWidth, control, TRUE);
    MoveWindow(GetDlgItem(state.window, IdCancel),
        client.right - margin - buttonWidth, buttonsY,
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
            AddComboItem(state->type, Tr(L"Float64", L"Float64"),
                static_cast<LPARAM>(DataImport::ImportColumnType::Numeric));
            AddComboItem(state->type, Tr(L"Category", L"\u985e\u5225"),
                static_cast<LPARAM>(DataImport::ImportColumnType::Categorical));
            AddComboItem(state->type, Tr(L"Text", L"\u6587\u5b57"),
                static_cast<LPARAM>(DataImport::ImportColumnType::Textual));
              AddComboItem(state->type, L"Int64",
                  static_cast<LPARAM>(DataImport::ImportColumnType::Int64));
              AddComboItem(state->type, Tr(L"Boolean", L"\u5e03\u6797\u503c"),
                  static_cast<LPARAM>(DataImport::ImportColumnType::Boolean));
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
        StartLoad(*state);
        Layout(*state);
        return 0;
    }
    case WM_TIMER:
        if(state && wParam==1 && state->load) {
            const auto job=state->load;
            if(!job->done.load(std::memory_order_acquire)) {
                const auto text=Tr(L"Reading / parsing: ",L"\u8b80\u53d6\uff0f\u89e3\u6790\uff1a")+std::to_wstring(job->progress.load())+L"%";
                SetWindowTextW(state->status,text.c_str());return 0;
            }
            KillTimer(window,1);state->load.reset();
            if(job->stop.stop_requested())return 0;
            if(!job->table){SetWindowTextW(state->status,Utf8ToWide(job->error).c_str());return 0;}
            state->table=job->table;state->packed=job->packed;
            for(HWND control:{state->header,state->x,state->y,state->type,state->typeColumn})EnableWindow(control,TRUE);
            PrepareLoadedTable(*state);return 0;
        }
        if(state && wParam==2 && !state->job && state->pendingValidation){Validate(*state);return 0;}
        if(state && wParam==2 && state->job) {
            const auto job=state->job;
            if(!job->done.load(std::memory_order_acquire)) {
                const auto text=Tr(L"Import: ",L"\u532f\u5165\uff1a")+std::to_wstring(job->progress.load())+L"%";
                SetWindowTextW(state->status,text.c_str());return 0;
            }
            KillTimer(window,2);state->job.reset();
            if(state->pendingValidation){state->pendingValidation=false;Validate(*state);return 0;}
            if(job->stop.stop_requested())return 0;
            if(!job->error.empty()){SetWindowTextW(state->status,Utf8ToWide(job->error).c_str());return 0;}
            state->typedCandidate=std::move(job->result);PresentValidation(*state);return 0;
        }
        break;
    case WM_DESTROY:if(state){KillTimer(window,1);KillTimer(window,2);if(state->load)state->load->stop.request_stop();if(state->job)state->job->stop.request_stop();}break;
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
            !state->job && !state->pendingValidation && state->typedCandidate.Succeeded() &&
            (state->mode != StandaloneImportMode::LegacySingleSeries ||
                state->candidate.Succeeded()))
        {
            const auto destination = state->mode == StandaloneImportMode::WorkflowDataset
                ? static_cast<StandaloneImportDestination>(ComboData(
                    state->destination, static_cast<int>(StandaloneImportDestination::
                        ReplaceSelectedWorkflowDataNode)))
                : StandaloneImportDestination::MainDataset;
            state->accepted = StandaloneImportResult{std::move(state->candidate.dataset),
                std::move(state->typedCandidate.dataset), state->selection, destination};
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
            HBRUSH brush=CreateSolidBrush(Workflow::WorkspaceUI::Current::Panel);
            FillRect(reinterpret_cast<HDC>(wParam),&client,brush);
            DeleteObject(brush); return 1;
        }break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
        SetTextColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Panel);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Panel);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetTextColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Input);
        SetDCBrushColor(reinterpret_cast<HDC>(wParam),Workflow::WorkspaceUI::Current::Input);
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
#ifdef BASIC_S_NATIVE_PROBE
    if (!GetFullPathNameW(L"Basic_S_Test_100000.csv",MAX_PATH,path,nullptr)) return std::nullopt;
#else
    if (!GetOpenFileNameW(&file)) return std::nullopt;
#endif
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = Procedure;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.hbrBackground = nullptr;
    windowClass.lpszClassName = kClassName;
    RegisterClassW(&windowClass);
    Session session;
    session.mode = mode;
    session.path=path;
    HWND window = CreateWindowExW(WS_EX_DLGMODALFRAME, kClassName,
        mode == StandaloneImportMode::WorkflowDataset
            ? Tr(L"Import Complete Dataset", L"\u532f\u5165\u5b8c\u6574 Dataset").c_str()
            : GetString(UIStringKey::ImportDataTitle).data(),
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME,
        CW_USEDEFAULT, CW_USEDEFAULT, MulDiv(660,owner?GetDpiForWindow(owner):96,96),
        MulDiv(480,owner?GetDpiForWindow(owner):96,96), owner, nullptr,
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
    if (session.accepted)
        session.accepted->suggestedDisplayName =
            Standalone::DatasetManagerPresentation::SuggestedDisplayName(path);
    return session.accepted;
}
