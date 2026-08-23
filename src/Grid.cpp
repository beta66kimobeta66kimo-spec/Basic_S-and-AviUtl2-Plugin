#include "Grid.h"
#include "ChartRenderer.h"
#include "LineShape.h"
#include <cmath>


void Grid::SetRows(int r)
{
    rows = r;
}


void Grid::SetColumns(int c)
{
    columns = c;
}


void Grid::SetColor(const Color& c)
{
    color = c;
}


void Grid::SetThickness(float t)
{
    thickness = t;
}
void Grid::SetOpacity(int value)
{
    opacity = value;
}

int Grid::GetRows() const
{
    return rows;
}


int Grid::GetColumns() const
{
    return columns;
}


Color Grid::GetColor() const
{
    return color;
}


float Grid::GetThickness() const
{
    return thickness;
}
int Grid::GetOpacity() const
{
    return opacity;
}

void Grid::Draw(ChartRenderer& renderer)
{
    if (!visible)
        return;

    if (usesCustomVerticalLines)
    {
        for (const float position : normalizedVerticalLines)
        {
            LineShape line;
            const float xPos = x + position * width;
            line.SetStart(xPos, y);
            line.SetEnd(xPos, y + height);
            line.SetThickness(thickness);
            Color lineColor = color;
            lineColor.a *= static_cast<float>(opacity) / 100.0f;
            line.SetColor(lineColor);
            line.Draw(renderer);
        }
    }
    else if (columns > 1)
    {
        const float dx = width / static_cast<float>(columns);
        for (int i = 1; i < columns; ++i)
        {
            const float xPos = x + i * dx;
            LineShape line;
            line.SetStart(xPos, y);
            line.SetEnd(xPos, y + height);
            line.SetThickness(thickness);
            Color lineColor = color;
            lineColor.a *= static_cast<float>(opacity) / 100.0f;
            line.SetColor(lineColor);
            line.Draw(renderer);
        }
    }


    for (const float yPos : horizontalLines)
    {
        // The axes already own the plot boundary. Nice numeric ticks do not
        // necessarily include those boundaries, so skip by geometry rather
        // than by vector position.
        constexpr float boundaryEpsilon = 0.001f;
        if (std::abs(yPos - y) <= boundaryEpsilon ||
            std::abs(yPos - (y + height)) <= boundaryEpsilon)
            continue;

        LineShape line;

        line.SetStart(x, yPos);
        line.SetEnd(x + width, yPos);
        line.SetThickness(thickness);

        Color lineColor = color;
        lineColor.a *= static_cast<float>(opacity) / 100.0f;

        line.SetColor(lineColor);

        line.Draw(renderer);
    }

}
void Grid::SetVisible(bool value)
{
    visible = value;
}


bool Grid::IsVisible() const
{
    return visible;
}
void Grid::SetHorizontalLines(
    const std::vector<float>& positions
)
{
    horizontalLines = positions;
}

const std::vector<float>& Grid::GetHorizontalLines() const
{
    return horizontalLines;
}

void Grid::SetNormalizedVerticalLines(const std::vector<float>& positions)
{
    normalizedVerticalLines = positions;
    usesCustomVerticalLines = true;
}

void Grid::ClearNormalizedVerticalLines()
{
    normalizedVerticalLines.clear();
    usesCustomVerticalLines = false;
}
