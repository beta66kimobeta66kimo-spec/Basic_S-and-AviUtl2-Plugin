#pragma once

// ----------------------------------------
// SDK Interface Compatibility Layer
// ----------------------------------------

struct OfficialTrack
{
    float value;
};

struct OfficialSelect
{
    int value;
};

struct OfficialFile
{
    const wchar_t* value;
};

//----------------------------------------
// SDK-compatible interface variables
//----------------------------------------

inline OfficialTrack width{ 100.0f };
inline OfficialTrack height{ 100.0f };

inline OfficialFile file{ nullptr };

inline OfficialSelect sample_type{1};

struct OfficialColor
{
    struct
    {
        int r = 255;
        int g = 255;
        int b = 255;
    } value;
};

inline OfficialColor color{};