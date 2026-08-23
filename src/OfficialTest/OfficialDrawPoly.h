#pragma once

#include <windows.h>
#include "filter2.h"

bool OfficialDrawPoly(FILTER_PROC_VIDEO* video);

bool OfficialDrawPoly(
    FILTER_PROC_VIDEO* video,
    float width,
    float height,
    const wchar_t* resource);