#include "RelationSystem.h"

#include <cassert>
#include <cmath>

namespace
{
Mathematics::RelationSystem System(std::initializer_list<const wchar_t*> sources)
{
    Mathematics::RelationSystem system;
    std::uint64_t id = 1;
    for (const auto* source : sources)
    {
        auto parsed = Mathematics::ParseMathematicalRelation(source);
        assert(parsed.valid);
        system.relations.push_back({id++, std::move(parsed.relation)});
    }
    return system;
}

bool Near(double left, double right, double tolerance = 1.0e-5)
{
    return std::abs(left - right) <= tolerance;
}
}

int main()
{
    {
        const auto result = Mathematics::SolveRelationSystem(
            System({L"y=x", L"y=-x"}), -4.0, 4.0);
        assert(result.kind == Mathematics::RelationSystemResultKind::FinitePoints);
        assert(result.points.size() == 1);
        assert(Near(result.points[0].x, 0.0));
        assert(Near(result.points[0].y, 0.0));
        assert(result.points[0].kind == Mathematics::IntersectionKind::Tangential ||
            result.points[0].kind == Mathematics::IntersectionKind::Crossing);
    }
    {
        const auto result = Mathematics::SolveRelationSystem(
            System({L"y=x^2", L"y=1"}), -3.0, 3.0);
        assert(result.kind == Mathematics::RelationSystemResultKind::FinitePoints);
        assert(result.points.size() == 2);
        assert(Near(result.points[0].x, -1.0));
        assert(Near(result.points[1].x, 1.0));
    }
    {
        const auto result = Mathematics::SolveRelationSystem(
            System({L"y=2*x", L"x=y+1"}), -3.0, 3.0);
        assert(result.kind == Mathematics::RelationSystemResultKind::FinitePoints);
        assert(result.points.size() == 1);
        assert(Near(result.points[0].x, -1.0));
        assert(Near(result.points[0].y, -2.0));
    }
    {
        const auto result = Mathematics::SolveRelationSystem(
            System({L"y=x", L"y=x+1"}), -3.0, 3.0);
        assert(result.kind == Mathematics::RelationSystemResultKind::None);
    }
    {
        const auto result = Mathematics::SolveRelationSystem(
            System({L"y=x^2", L"y=0"}), -2.0, 2.0);
        assert(result.kind == Mathematics::RelationSystemResultKind::FinitePoints);
        assert(result.points.size() == 1);
        assert(result.points[0].kind == Mathematics::IntersectionKind::Tangential);
    }
    {
        const auto result = Mathematics::SolveRelationSystem(
            System({L"y=x", L"y=x"}), -2.0, 2.0);
        assert(result.kind == Mathematics::RelationSystemResultKind::Overlap);
    }
    {
        auto system = System({L"y=x", L"y=1"});
        system.relations[0].relation.domain.exclusions.push_back(
            {Mathematics::DomainExclusionKind::Point, 1.0, {}});
        const auto result = Mathematics::SolveRelationSystem(system, -2.0, 2.0);
        assert(result.kind == Mathematics::RelationSystemResultKind::None);
    }
    {
        auto ordered = System({L"y=x^2", L"y=2*x+1"});
        std::swap(ordered.relations[0], ordered.relations[1]);
        const auto source = Mathematics::SerializeRelationSystem(ordered);
        Mathematics::RelationSystem restored;
        assert(Mathematics::DeserializeRelationSystem(source, restored));
        assert(restored.relations.size() == 2);
        assert(restored.relations[0].id == 2 && restored.relations[1].id == 1);
        assert(Mathematics::SerializeRelationSystem(restored) == source);
        assert(!Mathematics::DeserializeRelationSystem(L"RS2|0|", restored));
        assert(!Mathematics::DeserializeRelationSystem(L"RS1|1|1|999#x", restored));
        const auto duplicateIds = Mathematics::SerializeRelationSystem(
            System({L"y=x", L"y=-x"}));
        const auto duplicatePosition = duplicateIds.find(L"2|", 6);
        if (duplicatePosition != std::wstring::npos)
        {
            auto malformed = duplicateIds;
            malformed[duplicatePosition] = L'1';
            assert(!Mathematics::DeserializeRelationSystem(malformed, restored));
        }
    }
    {
        auto bounded = System({L"y=x", L"y=x+1", L"y=x+2", L"y=x+3",
            L"y=x+4", L"y=x+5", L"y=x+6", L"y=x+7"});
        assert(bounded.relations.size() ==
            Mathematics::kMaximumRelationSystemSize);
        std::swap(bounded.relations[1], bounded.relations[6]);
        const auto encoded = Mathematics::SerializeRelationSystem(bounded);
        Mathematics::RelationSystem decoded;
        assert(!encoded.empty() &&
            Mathematics::DeserializeRelationSystem(encoded, decoded));
        assert(decoded.relations[1].id == 7 && decoded.relations[6].id == 2);
        auto ninth = System({L"y=9"});
        bounded.relations.push_back({9,
            std::move(ninth.relations.front().relation)});
        assert(Mathematics::SerializeRelationSystem(bounded).empty());
    }
}
