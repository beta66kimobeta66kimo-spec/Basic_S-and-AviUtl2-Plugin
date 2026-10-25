#include "Workflow/FunctionTransitionGeometry.h"

#include "Workflow/StableFunctionSampling.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Workflow
{
FunctionTransitionGeometryResult BuildFunctionTransitionGeometry(
    const FunctionRuntimeResult& runtime, std::uint32_t color)
{
    FunctionTransitionGeometryResult result;
    if (runtime.status == FunctionRuntimeStatus::UnsupportedRelation)
    {
        result.status = FunctionTransitionGeometryStatus::UnsupportedProjection;
        return result;
    }
    if (runtime.status != FunctionRuntimeStatus::Ready)
        return result;
    if (runtime.visualComponents.size() != 1 ||
        runtime.visualComponents.front().segmentCount != 1 ||
        runtime.sample.geometry.segments.size() != 1)
    {
        result.status = FunctionTransitionGeometryStatus::SegmentedTopology;
        return result;
    }
    const auto& component = runtime.visualComponents.front();
    if (component.firstSegment >= runtime.sample.geometry.segments.size())
    {
        result.status = FunctionTransitionGeometryStatus::InvalidGeometry;
        return result;
    }
    const auto& segment = runtime.sample.geometry.segments[
        component.firstSegment];
    if (segment.points.size() < 2)
    {
        result.status = FunctionTransitionGeometryStatus::InvalidGeometry;
        return result;
    }

    double minimumX = std::numeric_limits<double>::infinity();
    double maximumX = -std::numeric_limits<double>::infinity();
    double minimumY = std::numeric_limits<double>::infinity();
    double maximumY = -std::numeric_limits<double>::infinity();
    for (const auto& point : segment.points)
    {
        if (!std::isfinite(point.x) || !std::isfinite(point.y))
        {
            result.status = FunctionTransitionGeometryStatus::InvalidGeometry;
            return result;
        }
        minimumX = (std::min)(minimumX, point.x);
        maximumX = (std::max)(maximumX, point.x);
        minimumY = (std::min)(minimumY, point.y);
        maximumY = (std::max)(maximumY, point.y);
    }
    const double xSpan = maximumX - minimumX;
    const double ySpan = maximumY - minimumY;
    std::vector<TransitionPoint2D> normalized;
    normalized.reserve(segment.points.size());
    for (const auto& point : segment.points)
        normalized.push_back({xSpan > 1.0e-12
                ? (point.x - minimumX) / xSpan : .5,
            ySpan > 1.0e-12
                ? 1.0 - (point.y - minimumY) / ySpan : .5});

    StableFunctionCurveOrdering ordering;
    switch (component.projection.axisMapping)
    {
    case Mathematics::RelationAxisMapping::IndependentToCartesianX:
        ordering = StableFunctionCurveOrdering::CartesianX;
        break;
    case Mathematics::RelationAxisMapping::IndependentToCartesianY:
        ordering = StableFunctionCurveOrdering::CartesianY;
        break;
    case Mathematics::RelationAxisMapping::ParameterToCartesianPoint:
        ordering = StableFunctionCurveOrdering::OrderedPath;
        break;
    default:
        result.status = FunctionTransitionGeometryStatus::UnsupportedProjection;
        return result;
    }
    auto stable = BuildStableFunctionTransitionSamples(normalized, ordering);
    if (!stable)
    {
        result.status = FunctionTransitionGeometryStatus::InvalidGeometry;
        return result;
    }

    TransitionGeometryInput geometry;
    geometry.curve = std::move(*stable);
    geometry.elements.push_back({{}, geometry.curve.front(), color});
    geometry.capabilities = DescribeVisualEndpoint(
        VisualEndpointKind::Function, 1);
    if (!geometry.capabilities.IsValid() || geometry.curve.size() < 2)
    {
        result.status = FunctionTransitionGeometryStatus::InvalidGeometry;
        return result;
    }
    result.status = FunctionTransitionGeometryStatus::Ready;
    result.geometry = std::move(geometry);
    return result;
}
}
