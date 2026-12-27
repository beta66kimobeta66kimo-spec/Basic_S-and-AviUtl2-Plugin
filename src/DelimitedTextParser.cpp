#include "DelimitedTextParser.h"
#include "PackedImport.h"

#include <algorithm>
#include <cstdint>
#include <chrono>
#include <stdexcept>

namespace DataImport
{
namespace
{
constexpr unsigned char kUtf8Bom[] = {0xEF, 0xBB, 0xBF};

bool StartsWith(std::string_view text, const unsigned char* bytes, std::size_t size) noexcept
{
    if (text.size() < size) return false;
    for (std::size_t index = 0; index < size; ++index)
        if (static_cast<unsigned char>(text[index]) != bytes[index]) return false;
    return true;
}

bool ValidateUtf8(std::string_view text, std::size_t& invalidOffset) noexcept
{
    const auto continuation = [&](std::size_t index) {
        return index < text.size() &&
            (static_cast<unsigned char>(text[index]) & 0xC0u) == 0x80u;
    };
    for (std::size_t index = 0; index < text.size();)
    {
        const auto lead = static_cast<unsigned char>(text[index]);
        if (lead <= 0x7Fu) { ++index; continue; }
        if (lead >= 0xC2u && lead <= 0xDFu && continuation(index + 1)) { index += 2; continue; }
        if (lead == 0xE0u && index + 2 < text.size() &&
            static_cast<unsigned char>(text[index + 1]) >= 0xA0u &&
            static_cast<unsigned char>(text[index + 1]) <= 0xBFu && continuation(index + 2))
        { index += 3; continue; }
        if (((lead >= 0xE1u && lead <= 0xECu) || (lead >= 0xEEu && lead <= 0xEFu)) &&
            continuation(index + 1) && continuation(index + 2))
        { index += 3; continue; }
        if (lead == 0xEDu && index + 2 < text.size() &&
            static_cast<unsigned char>(text[index + 1]) >= 0x80u &&
            static_cast<unsigned char>(text[index + 1]) <= 0x9Fu && continuation(index + 2))
        { index += 3; continue; }
        if (lead == 0xF0u && index + 3 < text.size() &&
            static_cast<unsigned char>(text[index + 1]) >= 0x90u &&
            static_cast<unsigned char>(text[index + 1]) <= 0xBFu &&
            continuation(index + 2) && continuation(index + 3))
        { index += 4; continue; }
        if (lead >= 0xF1u && lead <= 0xF3u && continuation(index + 1) &&
            continuation(index + 2) && continuation(index + 3))
        { index += 4; continue; }
        if (lead == 0xF4u && index + 3 < text.size() &&
            static_cast<unsigned char>(text[index + 1]) >= 0x80u &&
            static_cast<unsigned char>(text[index + 1]) <= 0x8Fu &&
            continuation(index + 2) && continuation(index + 3))
        { index += 4; continue; }
        invalidOffset = index;
        return false;
    }
    return true;
}

ParseResult Failure(ParseErrorCode code, std::size_t offset,
    std::size_t row, std::size_t column)
{
    ParseResult result;
    result.error = {code, offset, row, column};
    return result;
}
}

DelimiterMode DetectDelimiter(std::string_view text) noexcept
{
    if (StartsWith(text, kUtf8Bom, std::size(kUtf8Bom))) text.remove_prefix(3);
    std::size_t commas = 0;
    std::size_t tabs = 0;
    std::size_t logicalRows = 0;
    bool quoted = false;
    for (std::size_t index = 0; index < text.size() && logicalRows < 8; ++index)
    {
        const char character = text[index];
        if (character == '"')
        {
            if (quoted && index + 1 < text.size() && text[index + 1] == '"') ++index;
            else quoted = !quoted;
            continue;
        }
        if (quoted) continue;
        if (character == ',') ++commas;
        else if (character == '\t') ++tabs;
        else if (character == '\r' || character == '\n')
        {
            ++logicalRows;
            if (character == '\r' && index + 1 < text.size() && text[index + 1] == '\n') ++index;
        }
    }
    return tabs > commas ? DelimiterMode::Tab : DelimiterMode::Comma;
}

static ParseResult ParseBlock(std::string_view text, DelimiterMode delimiterMode,
    const ParseLimits& limits, const ParseControl* control,bool firstBlock,bool packed=false)
{
    if(control && control->cancelled && control->cancelled())return Failure(ParseErrorCode::Cancelled,0,1,1);
    if (text.empty()) return Failure(ParseErrorCode::EmptyInput, 0, 1, 1);
    if (text.size() > limits.maximumInputBytes)
        return Failure(ParseErrorCode::InputTooLarge, limits.maximumInputBytes, 1, 1);

    constexpr unsigned char utf16Le[] = {0xFF, 0xFE};
    constexpr unsigned char utf16Be[] = {0xFE, 0xFF};
    if (StartsWith(text, utf16Le, std::size(utf16Le)) ||
        StartsWith(text, utf16Be, std::size(utf16Be)))
        return Failure(ParseErrorCode::UnsupportedEncoding, 0, 1, 1);

    std::size_t baseOffset = 0;
    if (firstBlock && StartsWith(text, kUtf8Bom, std::size(kUtf8Bom)))
    {
        text.remove_prefix(3);
        baseOffset = 3;
        if (text.empty()) return Failure(ParseErrorCode::EmptyInput, 3, 1, 1);
    }
    if (const std::size_t nul = text.find('\0'); nul != std::string_view::npos)
        return Failure(ParseErrorCode::EmbeddedNull, baseOffset + nul, 1, 1);
    std::size_t invalidUtf8 = 0;
    if (!ValidateUtf8(text, invalidUtf8))
        return Failure(ParseErrorCode::InvalidUtf8, baseOffset + invalidUtf8, 1, 1);

    if (delimiterMode == DelimiterMode::Auto) delimiterMode = DetectDelimiter(text);
    const char delimiter = delimiterMode == DelimiterMode::Tab ? '\t' : ',';

    ParseResult result;
    result.table.delimiter = delimiter;
    std::vector<std::string> row;
    std::string field;
    bool inQuotedField = false;
    bool afterClosingQuote = false;
    bool fieldWasQuoted = false;
    bool rowOpen = false;
    std::size_t totalFields = 0;
    std::size_t logicalRow = 1;
    std::size_t fieldColumn = 1;

    const auto fail = [&](ParseErrorCode code, std::size_t offset) {
        return Failure(code, baseOffset + offset, logicalRow, fieldColumn);
    };
    const auto append = [&](char character, std::size_t offset, ParseResult& errorResult) {
        if (field.size() >= limits.maximumFieldBytes)
        {
            errorResult = fail(ParseErrorCode::FieldTooLong, offset);
            return false;
        }
        field.push_back(character);
        return true;
    };
    const auto finishField = [&](std::size_t offset, ParseResult& errorResult) {
        if(packed&&row.size()>=10000)throw std::length_error("Dataset exceeds 10,000 columns");
        if (++totalFields > limits.maximumFields)
        {
            errorResult = fail(ParseErrorCode::TooManyFields, offset);
            return false;
        }
        if(fieldWasQuoted&&field.empty()){
            auto& mask=result.table.quotedEmpty;
            mask.resize(logicalRow);
            mask.back().resize(fieldColumn);
            mask.back().back()=true;
        }
        row.push_back(std::move(field));
        field.clear();
        fieldWasQuoted = false;
        afterClosingQuote = false;
        ++fieldColumn;
        return true;
    };
    const auto finishRow = [&](std::size_t offset, ParseResult& errorResult) {
        if (!finishField(offset, errorResult)) return false;
        if (result.table.rows.size() >= limits.maximumRows)
        {
            errorResult = fail(ParseErrorCode::TooManyRows, offset);
            return false;
        }
        result.table.columnCount = (std::max)(result.table.columnCount, row.size());
        result.table.rows.push_back(std::move(row));
        row.clear();
        rowOpen = false;
        ++logicalRow;
        fieldColumn = 1;
        return true;
    };

    ParseResult errorResult; // Only populated on failure; avoid one vector-bearing object per byte.
    for (std::size_t index = 0; index < text.size(); ++index)
    {
        if(control && index%4096==0) {
            if(control->cancelled && control->cancelled())return fail(ParseErrorCode::Cancelled,index);
            if(control->progress)control->progress(index,text.size());
        }
        const char character = text[index];
        if (inQuotedField)
        {
            if (character == '"')
            {
                if (index + 1 < text.size() && text[index + 1] == '"')
                {
                    if (!append('"', index, errorResult)) return errorResult;
                    ++index;
                }
                else
                {
                    inQuotedField = false;
                    afterClosingQuote = true;
                }
            }
            else
            {
                if (!append(character, index, errorResult)) return errorResult;
            }
            rowOpen = true;
            continue;
        }

        if (afterClosingQuote && character != delimiter && character != '\r' && character != '\n')
            return fail(ParseErrorCode::InvalidQuoteSequence, index);
        if (character == delimiter)
        {
            if (!finishField(index, errorResult)) return errorResult;
            rowOpen = true;
            continue;
        }
        if (character == '\r' || character == '\n')
        {
            if (!finishRow(index, errorResult)) return errorResult;
            if (character == '\r' && index + 1 < text.size() && text[index + 1] == '\n') ++index;
            continue;
        }
        if (character == '"')
        {
            if (!field.empty() || fieldWasQuoted)
                return fail(ParseErrorCode::InvalidQuoteSequence, index);
            fieldWasQuoted = true;
            inQuotedField = true;
            rowOpen = true;
            continue;
        }
        if (!append(character, index, errorResult)) return errorResult;
        rowOpen = true;
    }

    if (inQuotedField) return fail(ParseErrorCode::UnterminatedQuotedField, text.size());
    if (rowOpen || !row.empty() || !field.empty())
    {
        ParseResult errorResult;
        if (!finishRow(text.size(), errorResult)) return errorResult;
    }
    return result;
}
}

namespace DataImport {
ParseResult ParseDelimitedText(std::string_view text,DelimiterMode mode,const ParseLimits& limits,
                               const ParseControl* control){
    return ParseBlock(text,mode,limits,control,true);
}

// Split only after complete records. Quote parity survives buffer boundaries,
// including a doubled quote split across two reads. ParseBlock checks grammar.
static ParseResult Stream(std::istream& in,size_t bytes,DelimiterMode mode,
                               const ParseControl* control,StreamProfile* profile,PackedImport* compact){
    using Clock=std::chrono::steady_clock;
    if(profile)*profile={};
    if(bytes>datasetFileLimit)throw std::length_error("Dataset input exceeds 128 MiB. Split the file.");
    if(!bytes)return Failure(ParseErrorCode::EmptyInput,0,1,1);
    ParseResult out;
    ParseLimits remaining;
    if(compact){
        remaining.maximumFields=10010000;
        remaining.maximumRows=1000001;
        compact->rows.data.reserve(bytes);
        compact->rows.ends.reserve((std::min)(bytes+1,size_t(10010001)));
        compact->rows.starts.reserve((std::min)(bytes+1,size_t(1000002)));
    }
    std::string buffer(256u<<10,0),batch;
    bool quoted=false;
    size_t consumed=0,base=0,record=0;
    double estimate=0;
    auto flush=[&](){
        ParseControl inner;
        if(control)inner.cancelled=control->cancelled;
        auto part=ParseBlock(batch,mode,remaining,&inner,base==0,compact!=nullptr);
        if(!part.Succeeded()){
            out.error=part.error;out.error.byteOffset+=base;out.error.row+=compact?compact->rows.size():out.table.rows.size();
            out.table={};return false;
        }
        out.table.delimiter=part.table.delimiter;
        mode=out.table.delimiter==','?DelimiterMode::Comma:DelimiterMode::Tab;
        out.table.columnCount=(std::max)(out.table.columnCount,part.table.columnCount);
        if(out.table.columnCount>10000)throw std::length_error("Dataset exceeds 10,000 columns");
        for(size_t i=0;i<part.table.rows.size();++i){
            auto& row=part.table.rows[i];
            remaining.maximumFields-=row.size();--remaining.maximumRows;
            if(compact){
                auto& r=compact->rows;
                compact->columnCount=out.table.columnCount;
                for(size_t j=0;j<row.size();++j){
                    r.data.append(row[j]);
                    r.ends.push_back(uint32_t(r.data.size())|(part.table.ExplicitEmpty(i,j)?PackedImport::quoted:0));
                    if(row[j].size()>15)compact->externalBytes+=row[j].size()+48;
                }
                r.starts.push_back(uint32_t(r.ends.size()-1));
                if(compact->storage()>(240u<<20))throw std::length_error("Packed CSV exceeds parsing budget");
                // A bounded header probe only. Never expose it as the full dataset.
                if(r.size()>32||base>=(1u<<20))continue;
            }
            estimate+=256.+row.capacity()*sizeof(std::string)+row.size()*80.;
            for(auto& field:row)if(field.capacity()>15)estimate+=2.*(field.capacity()+32.);
            if(estimate>480.*1024*1024)throw std::length_error("Dataset exceeds 480 MiB estimated working budget. Split the file.");
            if(i<part.table.quotedEmpty.size()&&!part.table.quotedEmpty[i].empty()){
                out.table.quotedEmpty.resize(out.table.rows.size()+1);
                out.table.quotedEmpty.back()=std::move(part.table.quotedEmpty[i]);
            }
            out.table.rows.push_back(std::move(row));
        }
        base+=batch.size();batch.clear();return true;
    };
    while(consumed<bytes){
        if(control&&control->cancelled&&control->cancelled())return Failure(ParseErrorCode::Cancelled,consumed,0,0);
        auto start=Clock::now();
        const auto want=(std::min)(buffer.size(),bytes-consumed);
        if(!in.read(buffer.data(),want))throw std::runtime_error("Short read or file changed during import");
        auto parsed=Clock::now();
        if(profile)profile->readMs+=std::chrono::duration<double,std::milli>(parsed-start).count();
        for(size_t i=0;i<want;++i){
            const char c=buffer[i];
            if(!quoted&&!batch.empty()&&batch.back()=='\r'&&c!='\n'&&batch.size()>=(256u<<10)&&!flush())return out;
            batch+=c;
            if(c=='"')quoted=!quoted;
            if(!quoted&&(c=='\r'||c=='\n')){
                record=0;
                if(c=='\n'&&batch.size()>=(256u<<10)&&!flush())return out;
            }else if(++record>(8u<<20))throw std::length_error("CSV record exceeds 8 MiB");
        }
        consumed+=want;
        if(consumed==bytes&&!batch.empty()&&!flush())return out;
        if(profile)profile->parseMs+=std::chrono::duration<double,std::milli>(Clock::now()-parsed).count();
        if(control&&control->progress)control->progress(consumed,bytes);
    }
    if(in.peek()!=std::char_traits<char>::eof()||in.bad())throw std::runtime_error("File changed or unreadable");
    if(control&&control->cancelled&&control->cancelled())return Failure(ParseErrorCode::Cancelled,bytes,0,0);
    return out;
}
ParseResult ParseDatasetStream(std::istream& in,size_t bytes,DelimiterMode mode,
                               const ParseControl* control,StreamProfile* profile){
    return Stream(in,bytes,mode,control,profile,nullptr);
}
ParseResult ParsePacked(std::istream& in,size_t bytes,DelimiterMode mode,PackedImport& dest,
                        const ParseControl* control,StreamProfile* profile){
    PackedImport scratch;
    auto out=Stream(in,bytes,mode,control,profile,&scratch);
    if(out.Succeeded())dest=std::move(scratch);
    return out;
}
}
