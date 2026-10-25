#include "Application/ApplicationPreferences.h"

#include <cassert>
#include <chrono>
#include <fstream>

int main()
{
    const auto root=std::filesystem::temp_directory_path()/
        ("basic_s_preferences_"+std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto path=root/"preferences.bin";
    Application::ApplicationPreferences input;
    input.ffmpegExecutable=std::filesystem::path(L"C:\\Tools\\FFmpeg\\ffmpeg.exe");
    std::string diagnostic;
    assert(Application::ApplicationPreferencesStore::Save(path,input,diagnostic));
    Application::ApplicationPreferences output;
    assert(Application::ApplicationPreferencesStore::Load(path,output,diagnostic));
    assert(output==input);
    {std::ofstream corrupt(path,std::ios::binary|std::ios::trunc);corrupt<<"bad";}
    const auto preserved=output;
    assert(!Application::ApplicationPreferencesStore::Load(path,output,diagnostic));
    assert(!output.ffmpegExecutable);
    std::error_code error;std::filesystem::remove_all(root,error);
}
