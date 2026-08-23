#pragma once

struct Color
{
    float r;
    float g;
    float b;
    float a;
};

namespace Colors
{
    inline Color FromInt(int code)
    {
        unsigned char b = code & 0xff;
        unsigned char g = (code >> 8) & 0xff;
        unsigned char r = (code >> 16) & 0xff;

        return Color{
            r / 255.0f,
            g / 255.0f,
            b / 255.0f,
            1.0f
        };
    }


    inline constexpr Color Red
    {
        1.0f,0.0f,0.0f,1.0f
    };

    inline constexpr Color Green
    {
        0.0f,1.0f,0.0f,1.0f
    };

    inline constexpr Color Blue
    {
        0.0f,0.0f,1.0f,1.0f
    };

    inline constexpr Color White
    {
        1.0f,1.0f,1.0f,1.0f
    };

    inline constexpr Color Black
    {
        0.0f,0.0f,0.0f,1.0f
    };
}