#include "Application/ApplicationPreferences.h"

#include <array>
#include <cstdint>
#include <fstream>
#include <limits>

namespace Application
{
namespace
{
constexpr std::array<char,8> kMagic{'B','A','S','I','C','S','P','1'};

void PutU32(std::ostream& output,std::uint32_t value)
{
    const std::array<char,4> bytes{static_cast<char>(value&0xffu),
        static_cast<char>((value>>8u)&0xffu),static_cast<char>((value>>16u)&0xffu),
        static_cast<char>((value>>24u)&0xffu)};
    output.write(bytes.data(),bytes.size());
}

bool GetU32(std::istream& input,std::uint32_t& value)
{
    std::array<unsigned char,4> bytes{};
    input.read(reinterpret_cast<char*>(bytes.data()),bytes.size());
    if(!input)return false;
    value=static_cast<std::uint32_t>(bytes[0])|
        static_cast<std::uint32_t>(bytes[1])<<8u|
        static_cast<std::uint32_t>(bytes[2])<<16u|
        static_cast<std::uint32_t>(bytes[3])<<24u;return true;
}
}

bool ApplicationPreferencesStore::Load(const std::filesystem::path& path,
    ApplicationPreferences& result,std::string& diagnostic)
{
    result={};diagnostic.clear();
    std::ifstream input(path,std::ios::binary);
    if(!input){diagnostic="preferences file does not exist";return false;}
    std::array<char,kMagic.size()> magic{};input.read(magic.data(),magic.size());
    std::uint32_t length=0;
    if(!input||magic!=kMagic||!GetU32(input,length)||length>32768u)
    {diagnostic="invalid preferences file";return false;}
    std::string utf8(length,'\0');input.read(utf8.data(),length);
    if(!input||input.peek()!=std::char_traits<char>::eof())
    {diagnostic="truncated or trailing preferences data";return false;}
    if(!utf8.empty())result.ffmpegExecutable=std::filesystem::u8path(utf8);
    return true;
}

bool ApplicationPreferencesStore::Save(const std::filesystem::path& path,
    const ApplicationPreferences& value,std::string& diagnostic)
{
    diagnostic.clear();std::error_code error;
    if(!path.parent_path().empty())
        std::filesystem::create_directories(path.parent_path(),error);
    if(error){diagnostic="unable to create preferences directory";return false;}
    const auto temporary=path.wstring()+L".tmp";
    std::ofstream output(temporary,std::ios::binary|std::ios::trunc);
    if(!output){diagnostic="unable to create preferences temporary file";return false;}
    std::string utf8;
    if(value.ffmpegExecutable)
    {
        const auto bytes=value.ffmpegExecutable->u8string();
        utf8.assign(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    }
    if(utf8.size()>(std::numeric_limits<std::uint32_t>::max)())
    {diagnostic="preferences value is too large";return false;}
    output.write(kMagic.data(),kMagic.size());PutU32(output,
        static_cast<std::uint32_t>(utf8.size()));output.write(utf8.data(),utf8.size());
    output.flush();if(!output){diagnostic="unable to write preferences";return false;}
    output.close();
    const auto backup=path.wstring()+L".bak";
    const bool hadExisting=std::filesystem::exists(path,error)&&!error;
    error.clear();std::filesystem::remove(backup,error);error.clear();
    if(hadExisting)std::filesystem::rename(path,backup,error);
    if(error){std::filesystem::remove(temporary,error);
        diagnostic="unable to preserve previous preferences";return false;}
    std::filesystem::rename(temporary,path,error);
    if(error)
    {
        std::error_code restore;
        if(hadExisting)std::filesystem::rename(backup,path,restore);
        std::filesystem::remove(temporary,restore);
        diagnostic="unable to replace preferences file";return false;
    }
    std::filesystem::remove(backup,error);
    return true;
}
}
