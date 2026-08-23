#include <string>
#include "OfficialFuncProcVideo.h"
#include "OfficialDrawPoly.h"
#include "OfficialRuntime.h"
#include "OfficialMediaObjectInterface.h"
#include "OfficialDrawImage.h"
#include "OfficialExecPixelShader.h"
#include "OfficialTexture2D.h"
bool OfficialFuncProcVideo(FILTER_PROC_VIDEO* video)
{
    wchar_t text[64];

swprintf_s(
    text,
    L"sample_type = %d",
    sample_type.value);


    // ===== Runtime (Temporary Stub) =====
    auto w = (int)width.value;
auto h = (int)height.value;

if (w <= 0 || h <= 0)
    return false;


    // 後續會在這裡建立官方 Runtime：
    // width.value
    // height.value
    // file.value -> resource

    

switch (sample_type.value)
{
case 0:
{
    if (file.value == nullptr || *file.value == L'\0')
        return false;

    std::wstring resource = std::wstring(L"image:") + file.value;

    return OfficialDrawImage(
        video,
        width.value,
        height.value,
        resource.c_str());
}

case 1:
{
    return OfficialDrawPoly(
        video,
        width.value,
        height.value,
        nullptr);
}

case 2:
{
    if (file.value == nullptr || *file.value == L'\0')
        return false;

    std::wstring resource = std::wstring(L"image:") + file.value;

    return OfficialExecPixelShader(
        video,
        (int)width.value,
        (int)height.value,
        resource.c_str());
}

case 3:
{
    return OfficialTexture2D(
        video,
        (int)width.value,
        (int)height.value);
}

default:
    return false;
}
}