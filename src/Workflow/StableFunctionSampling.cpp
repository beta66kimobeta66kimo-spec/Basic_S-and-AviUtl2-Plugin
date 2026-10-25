#include "Workflow/StableFunctionSampling.h"

#include <algorithm>
#include <cmath>

namespace Workflow
{
std::optional<std::vector<TransitionPoint2D>>
BuildStableFunctionTransitionSamples(
    const std::vector<TransitionPoint2D>& input,
    std::size_t sampleCount) noexcept
{
    return BuildStableFunctionTransitionSamples(input,
        StableFunctionCurveOrdering::CartesianX, sampleCount);
}

std::optional<std::vector<TransitionPoint2D>>
BuildStableFunctionTransitionSamples(
    const std::vector<TransitionPoint2D>& input,
    StableFunctionCurveOrdering ordering,
    std::size_t sampleCount) noexcept
{
    if (input.size() < 2 || sampleCount < 2 ||
        sampleCount > kStableFunctionTransitionSampleCount) return std::nullopt;
    std::vector<double> parameter(input.size(), 0.0);
    if (ordering == StableFunctionCurveOrdering::CartesianX)
        parameter.front() = input.front().x;
    else if (ordering == StableFunctionCurveOrdering::CartesianY)
        parameter.front() = input.front().y;
    for (std::size_t index = 0; index < input.size(); ++index)
    {
        if (!std::isfinite(input[index].x) || !std::isfinite(input[index].y))
            return std::nullopt;
        if (index == 0) continue;
        if (ordering == StableFunctionCurveOrdering::CartesianX)
            parameter[index] = input[index].x;
        else if (ordering == StableFunctionCurveOrdering::CartesianY)
            parameter[index] = input[index].y;
        else
            parameter[index] = parameter[index - 1] + std::hypot(
                input[index].x - input[index - 1].x,
                input[index].y - input[index - 1].y);
    }
    if (ordering != StableFunctionCurveOrdering::OrderedPath)
    {
        const bool decreasing = parameter.back() < parameter.front();
        for (double& value : parameter) if (decreasing) value = -value;
        for (std::size_t index = 1; index < parameter.size(); ++index)
            if (parameter[index] < parameter[index - 1]) return std::nullopt;
    }
    const double minimum = parameter.front();
    const double maximum = parameter.back();
    if (!(maximum > minimum)) return std::nullopt;
    std::vector<TransitionPoint2D> result;
    result.reserve(sampleCount);
    std::size_t right = 1;
    for (std::size_t index = 0; index < sampleCount; ++index)
    {
        const double u = static_cast<double>(index) /
            static_cast<double>(sampleCount - 1);
        const double value = minimum + (maximum - minimum) * u;
        while (right + 1 < input.size() && parameter[right] < value) ++right;
        const auto& a = input[right - 1];
        const auto& b = input[right];
        const double span = parameter[right] - parameter[right - 1];
        const double local = span > 1.0e-15
            ? (std::clamp)((value - parameter[right - 1]) / span,
                0.0, 1.0) : 1.0;
        const double x = a.x + (b.x - a.x) * local;
        const double y = a.y + (b.y - a.y) * local;
        if (!std::isfinite(x) || !std::isfinite(y)) return std::nullopt;
        result.push_back({x, y});
    }
    return result;
}
}
