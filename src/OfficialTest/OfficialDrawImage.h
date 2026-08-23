#pragma once
#include <windows.h>
#include "filter2.h"

bool OfficialDrawImage(
    FILTER_PROC_VIDEO* video,
    float width,
    float height,
    const wchar_t* resource);