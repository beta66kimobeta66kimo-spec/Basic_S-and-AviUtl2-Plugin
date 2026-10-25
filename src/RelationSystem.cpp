#include "RelationSystem.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>

namespace Mathematics
{
namespace
{
struct ResidualSample
{
    bool valid = false;
    double independent = 0.0;
    double residual = 0.0;
    double dependent = 0.0;
    double x = 0.0;
    double y = 0.0;
};

bool ReadUnsigned(std::wstring_view source, std::size_t& position,
    std::uint64_t& value)
{
    const auto end = source.find(L'|', position);
    if (end == std::wstring_view::npos) return false;
    try
    {
        std::size_t used = 0;
        value = std::stoull(std::wstring(source.substr(position,
            end - position)), &used);
        if (used != end - position) return false;
    }
    catch (...) { return false; }
    position = end + 1;
    return true;
}

ResidualSample EvaluatePair(const RelationSystem& system,
    double independent)
{
    ResidualSample sample;
    sample.independent = independent;
    if (system.relations.size() < 2) return sample;
    const auto firstContext = ResolveRelationProjectionContext(
        system.relations[0].relation);
    const auto secondContext = ResolveRelationProjectionContext(
        system.relations[1].relation);
    if (firstContext.axisMapping != secondContext.axisMapping)
    {
        const std::size_t yIndex = firstContext.axisMapping ==
            RelationAxisMapping::IndependentToCartesianX ? 0 : 1;
        const std::size_t xIndex = yIndex == 0 ? 1 : 0;
        const auto y = EvaluateExplicitRelation(
            system.relations[yIndex].relation, independent);
        if (y.status != RelationEvaluationStatus::Finite) return sample;
        const auto x = EvaluateExplicitRelation(
            system.relations[xIndex].relation, y.value);
        if (x.status != RelationEvaluationStatus::Finite) return sample;
        sample.residual = x.value - independent;
        sample.dependent = y.value;
        sample.x = independent;
        sample.y = y.value;
        sample.valid = std::isfinite(sample.residual) &&
            std::isfinite(sample.y);
        return sample;
    }
    const auto first = EvaluateExplicitRelation(system.relations[0].relation,
        independent);
    const auto second = EvaluateExplicitRelation(system.relations[1].relation,
        independent);
    if (first.status != RelationEvaluationStatus::Finite ||
        second.status != RelationEvaluationStatus::Finite) return sample;
    sample.residual = first.value - second.value;
    sample.dependent = (first.value + second.value) * 0.5;
    if (firstContext.axisMapping ==
        RelationAxisMapping::IndependentToCartesianX)
    { sample.x = independent; sample.y = sample.dependent; }
    else
    { sample.x = sample.dependent; sample.y = independent; }
    sample.valid = std::isfinite(sample.residual) &&
        std::isfinite(sample.dependent);
    return sample;
}

bool SatisfiesAll(const RelationSystem& system, double x, double y,
    double tolerance)
{
    for (std::size_t index = 2; index < system.relations.size(); ++index)
    {
        const auto context = ResolveRelationProjectionContext(
            system.relations[index].relation);
        const bool yFromX = context.axisMapping ==
            RelationAxisMapping::IndependentToCartesianX;
        const auto value = EvaluateExplicitRelation(
            system.relations[index].relation, yFromX ? x : y);
        const double expected = yFromX ? y : x;
        if (value.status != RelationEvaluationStatus::Finite ||
            std::abs(value.value - expected) > tolerance *
                (std::max)({1.0, std::abs(value.value), std::abs(expected)}))
            return false;
    }
    return true;
}

ResidualSample RefineBracket(const RelationSystem& system,
    ResidualSample left, ResidualSample right, int iterations)
{
    ResidualSample best = std::abs(left.residual) < std::abs(right.residual) ?
        left : right;
    for (int iteration = 0; iteration < iterations; ++iteration)
    {
        const double middleValue = left.independent +
            (right.independent - left.independent) * 0.5;
        if (middleValue == left.independent || middleValue == right.independent)
            break;
        const auto middle = EvaluatePair(system, middleValue);
        if (!middle.valid) break;
        if (std::abs(middle.residual) < std::abs(best.residual)) best = middle;
        if (std::signbit(left.residual) != std::signbit(middle.residual))
            right = middle;
        else left = middle;
    }
    return best;
}

std::uint64_t PointIdentity(double x, double y)
{
    const auto xi = static_cast<std::int64_t>(std::llround(x * 1.0e9));
    const auto yi = static_cast<std::int64_t>(std::llround(y * 1.0e9));
    std::uint64_t hash = 1469598103934665603ull;
    hash = (hash ^ static_cast<std::uint64_t>(xi)) * 1099511628211ull;
    return (hash ^ static_cast<std::uint64_t>(yi)) * 1099511628211ull;
}
}

RelationSystemEntry::RelationSystemEntry(const RelationSystemEntry& other) :
    id(other.id)
{
    auto parsed = DeserializeMathematicalRelation(
        SerializeMathematicalRelation(other.relation));
    if (parsed.valid) relation = std::move(parsed.relation);
}

RelationSystemEntry& RelationSystemEntry::operator=(
    const RelationSystemEntry& other)
{
    if (this == &other) return *this;
    auto parsed = DeserializeMathematicalRelation(
        SerializeMathematicalRelation(other.relation));
    if (parsed.valid)
    {
        id = other.id;
        relation = std::move(parsed.relation);
    }
    return *this;
}

RelationSystemResult SolveRelationSystem(const RelationSystem& system,
    double independentMinimum, double independentMaximum,
    const RelationSystemSolveOptions& options)
{
    RelationSystemResult result;
    if (system.relations.size() < 2 ||
        system.relations.size() > kMaximumRelationSystemSize ||
        !std::isfinite(independentMinimum) ||
        !std::isfinite(independentMaximum) ||
        !(independentMaximum > independentMinimum) ||
        options.scanIntervals < 16 || options.scanIntervals > 8192 ||
        options.maximumSolutions == 0 || options.maximumSolutions > 256 ||
        options.refinementIterations < 1 || options.refinementIterations > 128 ||
        !std::isfinite(options.relativeTolerance) ||
        options.relativeTolerance <= 0.0)
        return result;

    const auto projection = ResolveRelationProjectionContext(
        system.relations.front().relation);
    if (!projection.scalarAnalysisSupported)
        return result;
    for (const auto& entry : system.relations)
    {
        const auto current = ResolveRelationProjectionContext(entry.relation);
        if (!current.scalarAnalysisSupported ||
            (current.axisMapping != RelationAxisMapping::IndependentToCartesianX &&
             current.axisMapping != RelationAxisMapping::IndependentToCartesianY))
            return result;
    }

    const auto firstSerialized = SerializeMathematicalRelation(
        system.relations.front().relation);
    if (std::all_of(system.relations.begin() + 1, system.relations.end(),
        [&firstSerialized](const RelationSystemEntry& entry)
        { return SerializeMathematicalRelation(entry.relation) == firstSerialized; }))
    {
        result.kind = RelationSystemResultKind::Overlap;
        return result;
    }

    const double span = independentMaximum - independentMinimum;
    const double coordinateTolerance = (std::max)(1.0, span) *
        options.relativeTolerance;
    std::vector<ResidualSample> samples;
    samples.reserve(options.scanIntervals + 1);
    for (std::size_t index = 0; index <= options.scanIntervals; ++index)
    {
        const double independent = independentMinimum + span *
            static_cast<double>(index) /
            static_cast<double>(options.scanIntervals);
        samples.push_back(EvaluatePair(system, independent));
    }

    auto add = [&](const ResidualSample& sample, IntersectionKind kind)
    {
        if (!sample.valid || !SatisfiesAll(system, sample.x,
                sample.y, options.relativeTolerance)) return;
        const double x = sample.x;
        const double y = sample.y;
        if (std::any_of(result.points.begin(), result.points.end(),
            [&](const RelationIntersection& point)
            { return std::hypot(point.x - x, point.y - y) <=
                coordinateTolerance * 4.0; })) return;
        result.points.push_back({PointIdentity(x, y), x, y, kind});
    };

    for (std::size_t index = 0; index + 1 < samples.size() &&
        result.points.size() < options.maximumSolutions; ++index)
    {
        const auto& left = samples[index];
        const auto& right = samples[index + 1];
        if (!left.valid || !right.valid) continue;
        const double residualScale = (std::max)({1.0,
            std::abs(left.dependent), std::abs(right.dependent)});
        const double zeroTolerance = residualScale *
            options.relativeTolerance * 8.0;
        if (std::abs(left.residual) <= zeroTolerance)
        {
            const bool tangential = index > 0 && samples[index - 1].valid &&
                std::abs(samples[index - 1].residual) > zeroTolerance &&
                std::abs(right.residual) > zeroTolerance &&
                std::signbit(samples[index - 1].residual) ==
                    std::signbit(right.residual);
            add(left, index == 0 ? IntersectionKind::Endpoint :
                tangential ? IntersectionKind::Tangential :
                    IntersectionKind::Crossing);
        }
        if (std::signbit(left.residual) != std::signbit(right.residual))
            add(RefineBracket(system, left, right,
                options.refinementIterations), IntersectionKind::Crossing);
    }

    if (!samples.empty() && samples.back().valid)
    {
        const double scale = (std::max)(1.0,
            std::abs(samples.back().dependent));
        if (std::abs(samples.back().residual) <= scale *
                options.relativeTolerance * 8.0)
            add(samples.back(), IntersectionKind::Endpoint);
    }

    // Bounded tangential-root detection: only accept a sampled local absolute
    // residual minimum that is numerically zero.  This catches x^2=0 without
    // claiming completeness for arbitrary nonlinear systems.
    for (std::size_t index = 1; index + 1 < samples.size() &&
        result.points.size() < options.maximumSolutions; ++index)
    {
        const auto& left = samples[index - 1];
        const auto& middle = samples[index];
        const auto& right = samples[index + 1];
        if (!left.valid || !middle.valid || !right.valid) continue;
        const double scale = (std::max)({1.0, std::abs(middle.dependent),
            std::abs(left.dependent), std::abs(right.dependent)});
        if (std::abs(middle.residual) <= scale *
                options.relativeTolerance * 8.0 &&
            std::abs(middle.residual) <= std::abs(left.residual) &&
            std::abs(middle.residual) <= std::abs(right.residual))
            add(middle, IntersectionKind::Tangential);
    }

    std::sort(result.points.begin(), result.points.end(),
        [](const auto& left, const auto& right)
        { return left.x < right.x || (left.x == right.x && left.y < right.y); });
    result.kind = result.points.empty() ? RelationSystemResultKind::None :
        RelationSystemResultKind::FinitePoints;
    return result;
}

std::wstring SerializeRelationSystem(const RelationSystem& system)
{
    if (system.relations.size() > kMaximumRelationSystemSize) return {};
    std::wostringstream stream;
    stream << L"RS1|" << system.relations.size() << L'|';
    for (const auto& entry : system.relations)
    {
        const auto relation = SerializeMathematicalRelation(entry.relation);
        stream << entry.id << L'|' << relation.size() << L'#' << relation;
    }
    return stream.str();
}

bool DeserializeRelationSystem(std::wstring_view source,
    RelationSystem& system)
{
    if (!source.starts_with(L"RS1|")) return false;
    std::size_t position = 4;
    std::uint64_t count = 0;
    if (!ReadUnsigned(source, position, count) ||
        count > kMaximumRelationSystemSize) return false;
    RelationSystem candidate;
    for (std::uint64_t index = 0; index < count; ++index)
    {
        std::uint64_t id = 0, length = 0;
        if (!ReadUnsigned(source, position, id)) return false;
        const auto hash = source.find(L'#', position);
        if (hash == std::wstring_view::npos) return false;
        try
        {
            std::size_t used = 0;
            length = std::stoull(std::wstring(source.substr(position,
                hash - position)), &used);
            if (used != hash - position) return false;
        }
        catch (...) { return false; }
        position = hash + 1;
        if (length > 16384 || position + length > source.size()) return false;
        auto parsed = DeserializeMathematicalRelation(
            source.substr(position, static_cast<std::size_t>(length)));
        if (!parsed.valid || id == 0 || std::any_of(
            candidate.relations.begin(), candidate.relations.end(),
            [id](const auto& entry) { return entry.id == id; })) return false;
        candidate.relations.push_back({id, std::move(parsed.relation)});
        position += static_cast<std::size_t>(length);
    }
    if (position != source.size()) return false;
    system = std::move(candidate);
    return true;
}
}
