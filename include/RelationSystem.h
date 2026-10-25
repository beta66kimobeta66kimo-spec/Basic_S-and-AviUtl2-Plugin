#pragma once

#include "MathematicalRelation.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Mathematics
{
struct RelationSystemEntry
{
    std::uint64_t id = 0;
    MathematicalRelation relation;

    RelationSystemEntry() = default;
    RelationSystemEntry(std::uint64_t entryId, MathematicalRelation value) :
        id(entryId), relation(std::move(value)) {}
    RelationSystemEntry(const RelationSystemEntry& other);
    RelationSystemEntry& operator=(const RelationSystemEntry& other);
    RelationSystemEntry(RelationSystemEntry&&) noexcept = default;
    RelationSystemEntry& operator=(RelationSystemEntry&&) noexcept = default;
};

struct RelationSystem
{
    std::uint32_t schemaVersion = 1;
    std::vector<RelationSystemEntry> relations;
};

enum class IntersectionKind { Crossing, Tangential, Endpoint, LimitOnly };

struct RelationIntersection
{
    std::uint64_t id = 0;
    double x = 0.0;
    double y = 0.0;
    IntersectionKind kind = IntersectionKind::Crossing;
};

enum class RelationSystemResultKind
{
    FinitePoints,
    None,
    Infinite,
    Overlap,
    Unsupported,
    Indeterminate
};

struct RelationSystemResult
{
    RelationSystemResultKind kind = RelationSystemResultKind::Unsupported;
    std::vector<RelationIntersection> points;
};

struct RelationSystemSolveOptions
{
    std::size_t scanIntervals = 1024;
    std::size_t maximumSolutions = 64;
    int refinementIterations = 64;
    double relativeTolerance = 1.0e-8;
};

inline constexpr std::size_t kMaximumRelationSystemSize = 8;

[[nodiscard]] RelationSystemResult SolveRelationSystem(
    const RelationSystem& system, double independentMinimum,
    double independentMaximum,
    const RelationSystemSolveOptions& options = {});
[[nodiscard]] std::wstring SerializeRelationSystem(
    const RelationSystem& system);
[[nodiscard]] bool DeserializeRelationSystem(std::wstring_view source,
    RelationSystem& system);
}
