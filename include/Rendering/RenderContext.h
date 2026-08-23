#pragma once

class IRenderBackend;

struct RenderContext
{
    IRenderBackend* backend = nullptr;
};