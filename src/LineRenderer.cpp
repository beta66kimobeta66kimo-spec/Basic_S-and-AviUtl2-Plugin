#include "LineRenderer.h"
#include <cmath>

void DrawSolidLine(ChartRenderer& renderer, float x1, float y1, float x2, float y2, float thickness, Color color)
{
    renderer.DrawLine(x1, y1, x2, y2, thickness, color);
}

void DrawDashedLine(ChartRenderer& renderer, float x1, float y1, float x2, float y2, float thickness, Color color)
{
    // Simple dashed implementation: dash length and gap length in pixels
    // TODO: Make `dashLength` and `gapLength` configurable style parameters
    // (e.g., part of LineStyle/Chart style settings) in a future PR.
    const float dashLength = 6.0f;
    const float gapLength = 4.0f;

    float dx = x2 - x1;
    float dy = y2 - y1;
    float length = std::sqrt(dx * dx + dy * dy);
    if (length <= 1e-6f)
        return;

    dx /= length;
    dy /= length;

    float pos = 0.0f;
    while (pos < length)
    {
        float segStart = pos;
        float segEnd = (length < pos + dashLength) ? length : (pos + dashLength);

        float sx = x1 + dx * segStart;
        float sy = y1 + dy * segStart;
        float ex = x1 + dx * segEnd;
        float ey = y1 + dy * segEnd;

        // draw this dash segment
        renderer.DrawLine(sx, sy, ex, ey, thickness, color);

        pos += dashLength + gapLength;
    }
}

void DrawDottedLine(ChartRenderer& renderer, float x1, float y1, float x2, float y2, float thickness, Color color)
{
    // Dotted: small dot segments separated by gaps
    const float dotLength = 1.0f;
    const float gapLength = 4.0f;

    float dx = x2 - x1;
    float dy = y2 - y1;
    float length = std::sqrt(dx * dx + dy * dy);
    if (length <= 1e-6f)
        return;

    dx /= length;
    dy /= length;

    float pos = 0.0f;
    while (pos < length)
    {
        float segStart = pos;
        float segEnd = (length < pos + dotLength) ? length : (pos + dotLength);

        float sx = x1 + dx * segStart;
        float sy = y1 + dy * segStart;
        float ex = x1 + dx * segEnd;
        float ey = y1 + dy * segEnd;

        renderer.DrawLine(sx, sy, ex, ey, thickness, color);

        pos += dotLength + gapLength;
    }
}

void DrawLineByStyle(ChartRenderer& renderer, LineStyle style, float x1, float y1, float x2, float y2, float thickness, Color color)
{
    switch (style)
    {
    case LineStyle::Solid:
        DrawSolidLine(renderer, x1, y1, x2, y2, thickness, color);
        break;
    case LineStyle::Dashed:
        DrawDashedLine(renderer, x1, y1, x2, y2, thickness, color);
        break;
    case LineStyle::Dotted:
        DrawDottedLine(renderer, x1, y1, x2, y2, thickness, color);
        break;
    default:
        DrawSolidLine(renderer, x1, y1, x2, y2, thickness, color);
        break;
    }
}
