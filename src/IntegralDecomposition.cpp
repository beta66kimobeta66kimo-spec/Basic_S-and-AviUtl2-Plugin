#include "IntegralDecomposition.h"

#include <algorithm>
#include <cmath>

namespace Mathematics
{
namespace
{
constexpr double kPointEpsilon = 1.0e-10;

void AddPoint(std::vector<double>& points, double value, double low, double high)
{
    if (std::isfinite(value) && value > low + kPointEpsilon &&
        value < high - kPointEpsilon) points.push_back(value);
}

void AddDomainPoints(const MathematicalDomain& domain,
    std::vector<double>& points, double low, double high)
{
    for (const auto& interval : domain.includedIntervals)
    {
        if (interval.hasLower) AddPoint(points, interval.lower, low, high);
        if (interval.hasUpper) AddPoint(points, interval.upper, low, high);
    }
    for (const auto& exclusion : domain.exclusions)
    {
        if (exclusion.kind == DomainExclusionKind::Point)
            AddPoint(points, exclusion.point, low, high);
        else
        {
            if (exclusion.interval.hasLower)
                AddPoint(points, exclusion.interval.lower, low, high);
            if (exclusion.interval.hasUpper)
                AddPoint(points, exclusion.interval.upper, low, high);
        }
    }
}

bool FiniteAt(const MathematicalRelation& relation, double value) noexcept
{
    return EvaluateExplicitRelation(relation, value).status ==
        RelationEvaluationStatus::Finite;
}

void AddBoundedAutomaticPoints(const MathematicalRelation& relation,
    std::vector<double>& points, double low, double high)
{
    constexpr std::size_t probes = 256;
    double previousX = low;
    auto previous = EvaluateExplicitRelation(relation, previousX);
    for (std::size_t index = 1; index <= probes; ++index)
    {
        const double x = low + (high - low) * static_cast<double>(index) / probes;
        const auto current = EvaluateExplicitRelation(relation, x);
        if (current.status != RelationEvaluationStatus::Finite)
            AddPoint(points, x, low, high);
        if (previous.status == RelationEvaluationStatus::Finite &&
            current.status == RelationEvaluationStatus::Finite &&
            std::signbit(previous.value) != std::signbit(current.value))
        {
            double a = previousX, b = x;
            for (int iteration = 0; iteration < 48; ++iteration)
            {
                const double middle = (a + b) * 0.5;
                const auto value = EvaluateExplicitRelation(relation, middle);
                if (value.status != RelationEvaluationStatus::Finite)
                { a = b = middle; break; }
                if (std::signbit(value.value) == std::signbit(previous.value)) a = middle;
                else b = middle;
            }
            AddPoint(points, (a + b) * 0.5, low, high);
        }
        if (previous.status == RelationEvaluationStatus::Finite &&
            current.status != RelationEvaluationStatus::Finite)
        {
            double a = previousX, b = x;
            for (int iteration = 0; iteration < 48; ++iteration)
            {
                const double middle = (a + b) * 0.5;
                if (FiniteAt(relation, middle)) a = middle; else b = middle;
            }
            AddPoint(points, b, low, high);
        }
        previousX = x;
        previous = current;
    }
}

int IntegralSign(const IntegralResult& result) noexcept
{
    return result.kind == IntegralResultKind::Finite ?
        (result.value > 0.0 ? 1 : result.value < 0.0 ? -1 : 0) : 0;
}
}

IntegralDecompositionResult DecomposeIntegral(
    const MathematicalRelation& relation,
    const IntegralDecompositionSpecification& specification)
{
    IntegralDecompositionResult result;
    if (!std::isfinite(specification.start) || !std::isfinite(specification.end))
        return result;
    const double low = std::min(specification.start, specification.end);
    const double high = std::max(specification.start, specification.end);
    result.track.range = {low == high ? low - 1.0 : low,
        low == high ? high + 1.0 : high,
        ResolveRelationProjectionContext(relation).independentVariable};
    result.track.handles = {{"integral.start", specification.start,
        ParameterHandleRole::Start, true}, {"integral.end", specification.end,
        ParameterHandleRole::End, true}};
    if (low == high)
    {
        result.total = {IntegralResultKind::Finite, 0.0};
        result.valid = true;
        return result;
    }

    std::vector<double> points;
    for (double point : specification.manualSplitPoints)
        AddPoint(points, point, low, high);
    if (specification.mode != IntegralDecompositionMode::Manual)
    {
        AddDomainPoints(relation.domain, points, low, high);
        for (const auto& branch : relation.branches)
            AddDomainPoints(branch.domain, points, low, high);
    }
    if (specification.mode == IntegralDecompositionMode::Automatic)
    {
        AddBoundedAutomaticPoints(relation, points, low, high);
        result.automaticRootDetectionLimited = true;
    }
    std::sort(points.begin(), points.end());
    points.erase(std::unique(points.begin(), points.end(), [](double a, double b)
        { return std::abs(a - b) <= kPointEpsilon; }), points.end());
    for (std::size_t index = 0; index < points.size(); ++index)
    {
        const bool manual = std::any_of(specification.manualSplitPoints.begin(),
            specification.manualSplitPoints.end(), [value = points[index]](double item)
            { return std::abs(item - value) <= kPointEpsilon; });
        result.track.markers.push_back({manual ? "manual.split." +
            std::to_string(index + 1) : "structural.split." +
            std::to_string(index + 1), points[index], manual ?
            ParameterMarkerKind::ManualSplit : ParameterMarkerKind::Structural,
            manual});
    }

    std::vector<double> ordered{low};
    ordered.insert(ordered.end(), points.begin(), points.end());
    ordered.push_back(high);
    const double orientation = specification.end >= specification.start ? 1.0 : -1.0;
    double finiteTotal = 0.0;
    bool totalFinite = true;
    for (std::size_t index = 0; index + 1 < ordered.size(); ++index)
    {
        const double a = orientation > 0.0 ? ordered[index] :
            ordered[ordered.size() - 1 - index];
        const double b = orientation > 0.0 ? ordered[index + 1] :
            ordered[ordered.size() - 2 - index];
        IntegralSegmentResult segment{a, b,
            IntegrateMathematicalRelation(relation, a, b)};
        segment.sign = IntegralSign(segment.integral);
        if (segment.integral.kind == IntegralResultKind::Finite)
            finiteTotal += segment.integral.value;
        else totalFinite = false;
        result.track.intervals.push_back({a, b, segment.integral});
        result.segments.push_back(std::move(segment));
    }
    result.total = totalFinite ? IntegralResult{IntegralResultKind::Finite,
        finiteTotal} : IntegralResult{IntegralResultKind::Divergent};
    result.valid = result.track.IsValid();
    return result;
}
}
