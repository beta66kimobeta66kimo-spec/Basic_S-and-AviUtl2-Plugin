#include "PolarRenderer.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
constexpr float kAngleStep = 0.02f;
constexpr float kAngleEpsilon = 1e-6f;
constexpr float kPointEpsilon = 1e-4f;

struct Point
{
    float x;
    float y;
};

Point PointAt(float centerX, float centerY, float angle, float radius)
{
    return {
        centerX + std::cos(angle) * radius,
        centerY + std::sin(angle) * radius
    };
}

void AppendArc(
    std::vector<Point>& boundary,
    float centerX,
    float centerY,
    float startAngle,
    float endAngle,
    float radius)
{
    const float angleSpan = endAngle - startAngle;
    const int segmentCount = (std::max)(
        1,
        static_cast<int>(std::ceil(std::abs(angleSpan) / kAngleStep)));

    for (int segment = 0; segment <= segmentCount; ++segment)
    {
        const float angle = startAngle + angleSpan
            * static_cast<float>(segment) / static_cast<float>(segmentCount);
        boundary.push_back(PointAt(centerX, centerY, angle, radius));
    }
}

std::vector<Point> BuildSectorBoundary(
    const PolarSector& sector,
    float centerX,
    float centerY)
{
    std::vector<Point> boundary;
    const float angleSpan = sector.endAngle - sector.startAngle;
    const int segmentCount = (std::max)(
        1,
        static_cast<int>(std::ceil(std::abs(angleSpan) / kAngleStep)));

    boundary.reserve(static_cast<size_t>(segmentCount + 1) * 2);
    AppendArc(
        boundary,
        centerX,
        centerY,
        sector.startAngle,
        sector.endAngle,
        sector.outerRadius);

    for (int segment = segmentCount; segment >= 0; --segment)
    {
        const float angle = sector.startAngle + angleSpan
            * static_cast<float>(segment) / static_cast<float>(segmentCount);
        boundary.push_back(PointAt(centerX, centerY, angle, sector.innerRadius));
    }

    return boundary;
}

void FillSector(
    ChartRenderer& renderer,
    const std::vector<Point>& boundary,
    const Color& color)
{
    if (boundary.size() < 3)
    {
        return;
    }

    float minY = boundary.front().y;
    float maxY = minY;
    for (const Point& point : boundary)
    {
        minY = (std::min)(minY, point.y);
        maxY = (std::max)(maxY, point.y);
    }

    const int firstRow = static_cast<int>(std::ceil(minY));
    const int lastRow = static_cast<int>(std::floor(maxY));
    std::vector<float> intersections;
    intersections.reserve(boundary.size());

    for (int row = firstRow; row <= lastRow; ++row)
    {
        const float y = static_cast<float>(row);
        intersections.clear();

        for (size_t index = 0; index < boundary.size(); ++index)
        {
            const Point& start = boundary[index];
            const Point& end = boundary[(index + 1) % boundary.size()];
            if (std::abs(end.y - start.y) <= kPointEpsilon)
            {
                continue;
            }

            const bool crossesRow =
                (start.y <= y && end.y > y) ||
                (end.y <= y && start.y > y);
            if (!crossesRow)
            {
                continue;
            }

            const float t = (y - start.y) / (end.y - start.y);
            intersections.push_back(start.x + (end.x - start.x) * t);
        }

        std::sort(intersections.begin(), intersections.end());
        for (size_t index = 0; index + 1 < intersections.size(); index += 2)
        {
            const float left = intersections[index];
            const float right = intersections[index + 1];
            if (right - left > kPointEpsilon)
            {
                renderer.DrawLine(left, y, right, y, 1.0f, color);
            }
        }
    }
}

void DrawSectorBorder(
    ChartRenderer& renderer,
    const std::vector<Point>& boundary,
    const PolarSector& sector)
{
    if (!sector.borderEnabled || boundary.size() < 2)
    {
        return;
    }

    for (size_t index = 0; index < boundary.size(); ++index)
    {
        const Point& start = boundary[index];
        const Point& end = boundary[(index + 1) % boundary.size()];
        const float dx = end.x - start.x;
        const float dy = end.y - start.y;
        if (dx * dx + dy * dy <= kPointEpsilon * kPointEpsilon)
        {
            continue;
        }

        renderer.DrawLine(
            start.x,
            start.y,
            end.x,
            end.y,
            sector.borderWidth,
            sector.borderColor);
    }
}
}

void DrawPolarSectors(
    ChartRenderer& renderer,
    const std::vector<PolarSector>& sectors,
    float centerX,
    float centerY)
{
    for (const PolarSector& sector : sectors)
    {
        if (std::abs(sector.endAngle - sector.startAngle) <= kAngleEpsilon)
        {
            continue;
        }

        const std::vector<Point> boundary = BuildSectorBoundary(
            sector,
            centerX,
            centerY);
        FillSector(renderer, boundary, sector.color);
        DrawSectorBorder(renderer, boundary, sector);
    }
}
