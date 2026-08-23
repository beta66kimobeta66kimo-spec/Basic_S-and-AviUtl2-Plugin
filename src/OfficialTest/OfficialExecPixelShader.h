#pragma once

#include <windows.h>
#include "filter2.h"

bool OfficialExecPixelShader(
    FILTER_PROC_VIDEO* video,
    int width,
    int height,
    const wchar_t* resource);