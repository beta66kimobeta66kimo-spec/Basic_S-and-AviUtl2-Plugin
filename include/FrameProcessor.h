#pragma once

#include <cstdint>
#include <windows.h>
#include "Rendering/RenderContext.h"
#include "filter2.h"
#include "Frame.h"
class FrameProcessor
{
public:
    bool Process(FILTER_PROC_VIDEO* video);

private:
    Frame frame;

    bool LoadImage(FILTER_PROC_VIDEO* video);
    bool Render(FILTER_PROC_VIDEO* video);
    bool SaveImage(FILTER_PROC_VIDEO* video);
};