#pragma once
#include <windows.h>
#include "filter2.h"

class IRenderBackend
{
public:
    virtual ~IRenderBackend() = default;

    virtual void DrawPolygon(
        VERTEX_TYPE type,
        const void* vertices,
        int vertexCount,
        LPCWSTR texture = nullptr
    ) = 0;
    
};