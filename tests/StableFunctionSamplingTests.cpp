#include "Workflow/StableFunctionSampling.h"

#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
void Require(bool value, const char* message)
{
    if (!value) { std::cerr << "FAILED: " << message << '\n'; std::exit(1); }
}
}

int main()
{
    using namespace Workflow;
    const std::vector<TransitionPoint2D> curve{{0, .5}, {.25, .2},
        {.5, .8}, {.75, .1}, {1, .5}};
    const auto first = BuildStableFunctionTransitionSamples(curve);
    const auto second = BuildStableFunctionTransitionSamples(curve);
    Require(first && second && *first == *second,
        "repeated sampling is byte-order deterministic");
    Require(first->size() == kStableFunctionTransitionSampleCount &&
        first->front().x == 0.0 && first->back().x == 1.0,
        "bounded stable u identity");
    auto changed = curve;
    changed[2].y = .4;
    const auto domainResult = BuildStableFunctionTransitionSamples(changed);
    Require(domainResult && *domainResult != *first,
        "explicit function change deterministically resamples");
    auto invalid = curve;
    invalid[2].y = std::numeric_limits<double>::infinity();
    Require(!BuildStableFunctionTransitionSamples(invalid),
        "non-finite samples fail closed");
    Require(!BuildStableFunctionTransitionSamples({{0,0}}),
        "insufficient samples fail closed");
    const std::vector<TransitionPoint2D> xFromY{{.5, 1.0}, {.2, .5},
        {0.0, 0.0}, {.2, -.5}, {.5, -1.0}};
    const auto vertical = BuildStableFunctionTransitionSamples(xFromY,
        StableFunctionCurveOrdering::CartesianY);
    Require(vertical && vertical->front() == xFromY.front() &&
        vertical->back() == xFromY.back(),
        "XFromY preserves canonical decreasing-screen-Y order");
    const std::vector<TransitionPoint2D> parametric{{1, .5}, {.5, 0},
        {0, .5}, {.5, 1}, {1, .5}};
    const auto ordered = BuildStableFunctionTransitionSamples(parametric,
        StableFunctionCurveOrdering::OrderedPath);
    Require(ordered && ordered->front() == parametric.front() &&
        ordered->back() == parametric.back(),
        "parametric curves use ordered path instead of Cartesian X");
    Require(!BuildStableFunctionTransitionSamples(xFromY,
        StableFunctionCurveOrdering::CartesianX),
        "legacy X ordering fails closed for nonmonotonic relation geometry");
    std::cout << "StableFunctionSamplingTests PASS\n";
}
