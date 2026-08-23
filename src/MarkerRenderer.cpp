#include "MarkerRenderer.h"
#include <cmath>

static void DrawCircle(ChartRenderer& renderer, float cx, float cy, float diameter, Color color)
{
    // diameter interpreted as pixels; draw filled circle by horizontal spans
    const float radius = diameter * 0.5f;
    const int r = static_cast<int>(std::ceil(radius));

    for (int dy = -r; dy <= r; ++dy)
    {
        float fy = cy + static_cast<float>(dy);
        float absdy = static_cast<float>(dy);
        float inside = radius * radius - absdy * absdy;
        if (inside <= 0.0f)
            continue;
        float halfWidth = std::sqrt(inside);

        float x1 = cx - halfWidth;
        float x2 = cx + halfWidth;

        // draw horizontal span; thickness 1 to keep filled
        renderer.DrawLine(x1, fy, x2, fy, 1.0f, color);
    }
}

void DrawMarker(ChartRenderer& renderer, MarkerShape shape, float cx, float cy, float diameter, Color color)
{
    switch (shape)
    {
    case MarkerShape::Circle:
        DrawCircle(renderer, cx, cy, diameter, color);
        break;
    case MarkerShape::Square:
    {
        float half = diameter * 0.5f;
        renderer.DrawRectangle(cx - half, cy - half, cx + half, cy + half, color);
        break;
    }
    case MarkerShape::Diamond:
    {
        // diamond (rotated square) filled by horizontal spans using L1 norm
        const float radius = diameter * 0.5f;
        const int r = static_cast<int>(std::ceil(radius));
        for (int dy = -r; dy <= r; ++dy)
        {
            float absdy = static_cast<float>(std::abs(dy));
            float halfWidth = radius - absdy;
            if (halfWidth <= 0.0f) continue;
            float y = cy + static_cast<float>(dy);
            float x1 = cx - halfWidth;
            float x2 = cx + halfWidth;
            renderer.DrawLine(x1, y, x2, y, 1.0f, color);
        }
        break;
    }
    case MarkerShape::Triangle:
    {
        // isosceles triangle pointing up, height = diameter
        const float radius = diameter * 0.5f;
        const int r = static_cast<int>(std::ceil(radius));
        for (int dy = -r; dy <= r; ++dy)
        {
            float relativeY = static_cast<float>(dy + r); // 0..2r
            float halfWidth = (relativeY * 0.5f);
            float y = cy + static_cast<float>(dy);
            float x1 = cx - halfWidth;
            float x2 = cx + halfWidth;
            renderer.DrawLine(x1, y, x2, y, 1.0f, color);
        }
        break;
    }
    case MarkerShape::Cross:
    {
        float half = diameter * 0.5f;
        // vertical
        renderer.DrawLine(cx, cy - half, cx, cy + half, 1.0f, color);
        // horizontal
        renderer.DrawLine(cx - half, cy, cx + half, cy, 1.0f, color);
        break;
    }
    default:
        // unsupported shapes: fall back to circle
        DrawCircle(renderer, cx, cy, diameter, color);
        break;
    }
}
