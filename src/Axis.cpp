#include "Axis.h"
#include "ChartRenderer.h"
#include "LineShape.h"
#include <cmath>

void Axis::SetStart(float x, float y)
{
    x1 = x;
    y1 = y;
}

void Axis::SetEnd(float x, float y)
{
    x2 = x;
    y2 = y;
}

void Axis::SetTickCount(int count)
{
    tickCount = count;
}

void Axis::SetTickLength(float length)
{
    tickLength = length;
}

void Axis::SetThickness(float t)
{
    thickness = t;
}

void Axis::SetColor(const Color& c)
{
    color = c;
}
void Axis::SetOpacity(int value)
{
    opacity = value;
}
void Axis::SetTickDirection(float value)
{
    tickDirection = value < 0.0f ? -1.0f : 1.0f;
}

void Axis::SetNormalizedTickPositions(const std::vector<float>& positions)
{
    normalizedTickPositions = positions;
    usesCustomTickPositions = true;
}

void Axis::ClearNormalizedTickPositions()
{
    normalizedTickPositions.clear();
    usesCustomTickPositions = false;
}

void Axis::Draw(ChartRenderer& renderer)
{
    if (!visible)
    return;
    // 避免沒有 Tick
    if (tickCount < 1)
        tickCount = 1;

    // 畫主軸
    LineShape axisLine;

    axisLine.SetStart(x1, y1);
    axisLine.SetEnd(x2, y2);
    axisLine.SetThickness(thickness);

    Color axisColor = color;
    axisColor.a = static_cast<float>(opacity) / 100.0f;

    axisLine.SetColor(axisColor);

    axisLine.Draw(renderer);

    float dx = x2 - x1;
    float dy = y2 - y1;

    float length = std::sqrt(dx * dx + dy * dy);

    // 主軸長度為 0 就不用畫 Tick
    if (length <= 0.0001f)
        return;

    // 單位方向向量
    float nx = dx / length;
    float ny = dy / length;

    // 垂直方向向量
    float px = -ny;
    float py = nx;

    if (!ticksVisible)
        return;

    const int drawTickCount = usesCustomTickPositions
        ? static_cast<int>(normalizedTickPositions.size()) : tickCount;
    for (int i = 0; i < drawTickCount; i++)
    {
        float t = 0.0f;
        if (usesCustomTickPositions)
            t = normalizedTickPositions[static_cast<std::size_t>(i)];
        else if (tickCount == 1)
            t = 0.0f;
        else
            t = static_cast<float>(i) / static_cast<float>(tickCount - 1);

        float cx = x1 + dx * t;
        float cy = y1 + dy * t;

        LineShape tickLine;

        tickLine.SetStart(cx, cy);
        tickLine.SetEnd(
            cx + px * tickLength * tickDirection,
            cy + py * tickLength * tickDirection
        );
        tickLine.SetThickness(tickThickness);
        Color resolvedTickColor = tickColor;
        resolvedTickColor.a *= static_cast<float>(opacity) / 100.0f;
        tickLine.SetColor(resolvedTickColor);
        tickLine.Draw(renderer);
    }
}
void Axis::SetVisible(bool value)
{
    visible = value;
}

void Axis::SetTicksVisible(bool value)
{
    ticksVisible = value;
}

void Axis::SetTickColor(const Color& value) { tickColor = value; }
void Axis::SetTickThickness(float value) { tickThickness = value; }


bool Axis::IsVisible() const
{
    return visible;
}

bool Axis::AreTicksVisible() const
{
    return ticksVisible;
}

float Axis::GetTickLength() const
{
    return tickLength;
}
float Axis::GetTickDirection() const
{
    return tickDirection;
}

Color Axis::GetColor() const
{
    return color;
}

int Axis::GetOpacity() const
{
    return opacity;
}

float Axis::GetBaselineY() const
{
    return y1;
}

float Axis::GetBaselineX() const
{
    return x1;
}

const std::vector<float>& Axis::GetNormalizedTickPositions() const
{
    return normalizedTickPositions;
}
