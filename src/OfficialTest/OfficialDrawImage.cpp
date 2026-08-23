#include "OfficialDrawImage.h"

#include <DirectXMath.h>
#include <cmath>
bool OfficialDrawImage(
    FILTER_PROC_VIDEO* video,
    float width,
    float height,
    const wchar_t* resource)
{
if (!resource)
    return false;

for (int i = 0; i < 16; i++)
{
    auto rz = 360.0f * i / 16.0f;
    auto rad = DirectX::XMConvertToRadians(rz);

    auto x = width * cosf(rad);
    auto y = height * sinf(rad);

    video->draw_image(
        resource,
        x,
        y,
        0,
        0,
        0,
        rz,
        1,
        1,
        1,
        1);
}

video->set_default_anchor(0, 0);

return false;
}