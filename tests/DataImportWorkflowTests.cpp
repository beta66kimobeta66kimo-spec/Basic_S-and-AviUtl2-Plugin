#include "DataImportWorkflow.h"

#include <windows.h>

#include <cassert>

namespace
{
struct TemporaryFile
{
    std::wstring path;
    explicit TemporaryFile(std::string_view bytes)
    {
        wchar_t directory[MAX_PATH]{};
        assert(GetTempPathW(MAX_PATH, directory) != 0);
        wchar_t name[MAX_PATH]{};
        assert(GetTempFileNameW(directory, L"B27", 0, name) != 0);
        path = name;
        const HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
            CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, nullptr);
        assert(file != INVALID_HANDLE_VALUE);
        DWORD written = 0;
        assert(WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr));
        assert(written == bytes.size());
        CloseHandle(file);
    }
    ~TemporaryFile() { DeleteFileW(path.c_str()); }
};
}

int main()
{
    using namespace DataImport;
    TemporaryFile csv("X,Y\n1,2\n3,4");
    const auto csvBytes = ReadRawFileBytes(csv.path);
    assert(csvBytes.Succeeded());
    const auto csvTable = ParseDelimitedText(csvBytes.bytes, DelimiterMode::Auto);
    assert(csvTable.Succeeded() && csvTable.table.delimiter == ',');
    const auto patients = BuildTypedDataset(csvTable.table,
        {HeaderMode::FirstRowHeader});
    assert(patients.Succeeded() && patients.dataset.columns[0].displayName ==
        "X" && patients.dataset.columns[1].displayName == "Y");

    TemporaryFile bom(std::string("\xEF\xBB\xBF") + "A\tB\n1\t2");
    const auto bomBytes = ReadRawFileBytes(bom.path);
    const auto tsvTable = ParseDelimitedText(bomBytes.bytes, DelimiterMode::Auto);
    assert(tsvTable.Succeeded() && tsvTable.table.delimiter == '\t' &&
        tsvTable.table.rows[0][0] == "A");
    assert(ReadRawFileBytes(csv.path, 3).error == FileReadError::FileTooLarge);

    ImportColumnSelection selection{0, 1, HeaderMode::NoHeader};
    assert(LooksLikeHeader(csvTable.table, selection));
    const auto headerNames = BuildColumnDisplayNames(csvTable.table,
        HeaderMode::FirstRowHeader, "Column");
    assert(headerNames[0] == "X" && headerNames[1] == "Y");
    const auto fallbackNames = BuildColumnDisplayNames(csvTable.table,
        HeaderMode::NoHeader, "Column");
    assert(fallbackNames[0] == "Column 1" && fallbackNames[1] == "Column 2");

    selection.headerMode = HeaderMode::FirstRowHeader;
    const auto imported = BuildNumericImportDataset(csvTable.table, selection);
    assert(imported.Succeeded());
    const std::string preview = FormatImportPreview(imported.dataset, 1);
    assert(preview.find("X | Y") != std::string::npos &&
        preview.find("1 | 2") != std::string::npos &&
        preview.find("...") != std::string::npos);

    const auto parseMessage = FormatParseErrorEnglish(
        {ParseErrorCode::UnterminatedQuotedField, 9, 4, 2});
    assert(parseMessage.find("Row 4, column 2") != std::string::npos);
    const auto importMessage = FormatImportErrorEnglish(
        {ImportErrorCode::InvalidNumber, 17, 2, "abc"}, "Weight");
    assert(importMessage.find("Row 17, column Weight") != std::string::npos &&
        importMessage.find("abc") != std::string::npos);

    const auto chinese = ParseDelimitedText(
        "\xE6\x99\x82\xE9\x96\x93,\xE6\x95\xB8\xE5\x80\xBC\n1,2\n2,3");
    const auto chineseNames = BuildColumnDisplayNames(
        chinese.table, HeaderMode::FirstRowHeader, "Column");
    assert(chineseNames[0] == "\xE6\x99\x82\xE9\x96\x93");
    const auto chineseDataset = BuildTypedDataset(chinese.table,
        {HeaderMode::FirstRowHeader});
    assert(chineseDataset.Succeeded() &&
        chineseDataset.dataset.columns[0].displayName ==
            "\xE6\x99\x82\xE9\x96\x93" &&
        chineseDataset.dataset.columns[1].displayName ==
            "\xE6\x95\xB8\xE5\x80\xBC");

    // A .txt frontend uses the same delimiter/parser/mapping authority.  One
    // column remains a first-class ordinal-X dataset.
    TemporaryFile text("Value\n10\n20\n30");
    const auto textBytes = ReadRawFileBytes(text.path);
    const auto textTable = ParseDelimitedText(textBytes.bytes,
        DelimiterMode::Auto);
    assert(textTable.Succeeded());
    ImportColumnSelection textSelection;
    textSelection.headerMode = HeaderMode::FirstRowHeader;
    textSelection.yColumn = 0;
    const auto textImport = BuildNumericImportDataset(textTable.table,
        textSelection);
    assert(textImport.Succeeded());
    assert(textImport.dataset.xMode == XData::Mode::Ordinal);
    assert(textImport.dataset.yValues == std::vector<double>({10,20,30}));
    return 0;
}
