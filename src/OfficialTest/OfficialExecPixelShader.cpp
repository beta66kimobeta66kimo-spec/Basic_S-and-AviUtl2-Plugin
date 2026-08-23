#include "OfficialExecPixelShader.h"
#include "OfficialMediaObjectInterface.h"
bool OfficialExecPixelShader(
    FILTER_PROC_VIDEO* video,
    int width,
    int height,
    const wchar_t* resource)
{
    video->set_image_data(nullptr, width, height);

    struct CONSTANT
    {
        float r, g, b, a;
    };

    CONSTANT constant =
    {
        color.value.r / 255.0f,
        color.value.g / 255.0f,
        color.value.b / 255.0f,
        1.0f
    };

    LPCWSTR resources[] =
    {
        resource
    };

    video->exec_pixelshader_file(
        L"MediaObject.cso",
        nullptr,
        resources,
        1,
        &constant,
        sizeof(constant),
        nullptr,
        nullptr);

    return true;
}