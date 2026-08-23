#include "OfficialDrawPoly.h"
#include <DirectXMath.h>
#include <vector>
#include <string>
bool OfficialDrawPoly(FILTER_PROC_VIDEO* video)
{
    return OfficialDrawPoly(
        video,
        100.0f,
        100.0f,
        nullptr);
}
bool OfficialDrawPoly(
    FILTER_PROC_VIDEO* video,
    float width,
    float height,
    const wchar_t* resource)
{

   

    int num = 20;

    std::vector<VERTEX_TEXTURE_NORM> vertex;
vertex.reserve(num * num * 4);

for (int y = 0; y < num; y++)
{
    auto y0 = -height * cosf(DirectX::XM_PI * y / num);
    auto r0 = +width  * sinf(DirectX::XM_PI * y / num);

    auto y1 = -height * cosf(DirectX::XM_PI * (y + 1) / num);
    auto r1 = +width  * sinf(DirectX::XM_PI * (y + 1) / num);
    auto v0 = (float)y / num;
    auto v1 = (float)(y + 1) / num;
 for (int x = 0; x < num; x++)
{
    auto x0 = +r0 * sinf(DirectX::XM_PI * 2 * x / num);
    auto x1 = +r0 * sinf(DirectX::XM_PI * 2 * (x + 1) / num);
    auto x2 = +r1 * sinf(DirectX::XM_PI * 2 * (x + 1) / num);
    auto x3 = +r1 * sinf(DirectX::XM_PI * 2 * x / num);

    auto z0 = -r0 * cosf(DirectX::XM_PI * 2 * x / num);
    auto z1 = -r0 * cosf(DirectX::XM_PI * 2 * (x + 1) / num);
    auto z2 = -r1 * cosf(DirectX::XM_PI * 2 * (x + 1) / num);
    auto z3 = -r1 * cosf(DirectX::XM_PI * 2 * x / num);

    auto u0 = (float)x / num;
    auto u1 = (float)(x + 1) / num;

    vertex.push_back({ x0, y0, z0, u0, v0, 1, x0, y0, z0 });
    vertex.push_back({ x1, y0, z1, u1, v0, 1, x1, y0, z1 });
    vertex.push_back({ x2, y1, z2, u1, v1, 1, x2, y1, z2 });
    vertex.push_back({ x3, y1, z3, u0, v1, 1, x3, y1, z3 });
}

}
 video->set_material_shine(0.5f);
 
 video->draw_poly(
    VERTEX_TYPE::QUAD_TEXTURE_NORM,
    vertex.data(),
    (int)vertex.size(),
    resource);
    video->set_default_anchor(
    (int)width * 2,
    (int)height * 2);


return true;
    
}
