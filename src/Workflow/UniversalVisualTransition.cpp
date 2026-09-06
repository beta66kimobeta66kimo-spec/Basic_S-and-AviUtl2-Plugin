#include "Workflow/UniversalVisualTransition.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Workflow
{
namespace
{
bool HasAnyGeometry(VisualRepresentation value) noexcept
{
    return value != VisualRepresentation::None;
}

void AddStrategy(std::vector<VisualTransitionStrategy>& strategies,
    VisualTransitionStrategy strategy)
{
    if (std::find(strategies.begin(), strategies.end(), strategy) ==
        strategies.end())
        strategies.push_back(strategy);
}
}

bool VisualEndpointCapabilities::IsValid() const noexcept
{
    return kind != VisualEndpointKind::Unsupported && renderable &&
        elementCount > 0 && HasAnyGeometry(representations);
}

VisualEndpointCapabilities DescribeVisualEndpoint(
    VisualEndpointKind kind, std::size_t elementCount) noexcept
{
    VisualEndpointCapabilities result;
    result.kind = kind;
    result.elementCount = elementCount;
    result.renderable = kind != VisualEndpointKind::Unsupported;
    switch (kind)
    {
    case VisualEndpointKind::Bar:
        result.representations = VisualRepresentation::Anchors0D |
            VisualRepresentation::Regions2D;
        result.topology = VisualTopology::Ordered;
        break;
    case VisualEndpointKind::Line:
        result.representations = VisualRepresentation::Anchors0D |
            VisualRepresentation::Curves1D;
        result.topology = VisualTopology::Ordered |
            VisualTopology::ChainConnected;
        break;
    case VisualEndpointKind::Scatter:
        result.representations = VisualRepresentation::Anchors0D;
        result.topology = VisualTopology::Independent;
        break;
    case VisualEndpointKind::Pie:
        result.representations = VisualRepresentation::Anchors0D |
            VisualRepresentation::Curves1D |
            VisualRepresentation::Regions2D;
        result.topology = VisualTopology::Ordered |
            VisualTopology::Continuous | VisualTopology::Closed;
        break;
    case VisualEndpointKind::Function:
        result.representations = VisualRepresentation::Anchors0D |
            VisualRepresentation::Curves1D;
        result.topology = VisualTopology::Ordered |
            VisualTopology::ChainConnected | VisualTopology::Continuous;
        break;
    case VisualEndpointKind::Region:
        result.representations = VisualRepresentation::Regions2D;
        result.topology = VisualTopology::Ordered |
            VisualTopology::Continuous;
        break;
    case VisualEndpointKind::Unsupported:
    default:
        result.renderable = false;
        break;
    }
    return result;
}

std::vector<std::size_t> BuildCenterBalancedGroupSizes(
    std::size_t groupCount, std::size_t itemCount)
{
    if (groupCount == 0 || itemCount < groupCount) return {};
    const std::size_t quotient = itemCount / groupCount;
    std::size_t remainder = itemCount % groupCount;
    std::vector<std::size_t> sizes(groupCount, quotient);
    std::vector<bool> selected(groupCount, false);

    // Odd remainder can occupy the exact center without breaking symmetry.
    if ((remainder & 1u) != 0 && (groupCount & 1u) != 0)
    {
        selected[groupCount / 2] = true;
        --remainder;
    }
    const std::size_t leftCenter = (groupCount - 1) / 2;
    const std::size_t rightCenter = groupCount / 2;
    for (std::size_t offset = 0; remainder >= 2 &&
         offset <= leftCenter; ++offset)
    {
        const std::size_t left = leftCenter - offset;
        const std::size_t right = rightCenter + offset;
        if (left == right || right >= groupCount) continue;
        selected[left] = true;
        selected[right] = true;
        remainder -= 2;
    }
    // Exact symmetry is impossible for an even group count and odd
    // remainder. The stable center-left choice minimizes centrality cost.
    if (remainder != 0)
    {
        for (std::size_t offset = 0; offset < groupCount; ++offset)
        {
            const std::size_t left = leftCenter >= offset
                ? leftCenter - offset : groupCount;
            const std::size_t right = rightCenter + offset;
            if (left < groupCount && !selected[left])
            {
                selected[left] = true;
                break;
            }
            if (right < groupCount && !selected[right])
            {
                selected[right] = true;
                break;
            }
        }
    }
    for (std::size_t index = 0; index < groupCount; ++index)
        if (selected[index]) ++sizes[index];
    return sizes;
}

VisualCorrespondence BuildExplicitCorrespondence(std::size_t sourceCount,
    std::size_t targetCount, std::span<const CorrespondenceEdge> edges)
{
    VisualCorrespondence result;
    result.sourceCount = sourceCount;
    result.targetCount = targetCount;
    if (sourceCount == 0 || targetCount == 0) return result;
    if (sourceCount > std::vector<bool>{}.max_size() ||
        targetCount > std::vector<bool>{}.max_size() ||
        edges.size() > result.edges.max_size())
    {
        result.status = CorrespondenceStatus::TooLarge;
        return result;
    }
    std::vector<bool> sourceCovered(sourceCount, false);
    std::vector<bool> targetCovered(targetCount, false);
    result.edges.reserve(edges.size());
    for (const auto& edge : edges)
    {
        if (edge.sourceIndex >= sourceCount || edge.targetIndex >= targetCount ||
            !std::isfinite(edge.weight) || edge.weight <= 0.0)
        {
            result.edges.clear();
            result.status = CorrespondenceStatus::InvalidEdge;
            return result;
        }
        sourceCovered[edge.sourceIndex] = true;
        targetCovered[edge.targetIndex] = true;
        result.edges.push_back(edge);
    }
    if (std::find(sourceCovered.begin(), sourceCovered.end(), false) !=
            sourceCovered.end() ||
        std::find(targetCovered.begin(), targetCovered.end(), false) !=
            targetCovered.end())
    {
        result.edges.clear();
        result.status = CorrespondenceStatus::IncompleteCoverage;
        return result;
    }
    result.status = CorrespondenceStatus::Resolved;
    return result;
}

VisualCorrespondence BuildCenterBalancedCorrespondence(
    std::size_t sourceCount, std::size_t targetCount)
{
    if (sourceCount == 0 || targetCount == 0)
        return {sourceCount, targetCount, {},
            CorrespondenceStatus::EmptyEndpoint};
    const std::size_t edgeCount = std::max(sourceCount, targetCount);
    if (edgeCount > std::vector<CorrespondenceEdge>{}.max_size())
        return {sourceCount, targetCount, {}, CorrespondenceStatus::TooLarge};

    std::vector<CorrespondenceEdge> edges;
    edges.reserve(edgeCount);
    if (sourceCount <= targetCount)
    {
        const auto groups = BuildCenterBalancedGroupSizes(
            sourceCount, targetCount);
        std::size_t target = 0;
        for (std::size_t source = 0; source < groups.size(); ++source)
            for (std::size_t count = 0; count < groups[source]; ++count)
                edges.push_back({source, target++, 1.0});
    }
    else
    {
        const auto groups = BuildCenterBalancedGroupSizes(
            targetCount, sourceCount);
        std::size_t source = 0;
        for (std::size_t target = 0; target < groups.size(); ++target)
        {
            const double weight = 1.0 / static_cast<double>(groups[target]);
            for (std::size_t count = 0; count < groups[target]; ++count)
                edges.push_back({source++, target, weight});
        }
    }
    return BuildExplicitCorrespondence(sourceCount, targetCount, edges);
}

bool UniversalVisualTransitionPlan::IsValid() const noexcept
{
    return source.IsValid() && target.IsValid() &&
        correspondence.IsResolved() && !strategies.empty() &&
        Supports(VisualTransitionStrategy::Crossfade);
}

bool UniversalVisualTransitionPlan::Supports(
    VisualTransitionStrategy strategy) const noexcept
{
    return std::find(strategies.begin(), strategies.end(), strategy) !=
        strategies.end();
}

UniversalVisualTransitionPlan ResolveUniversalVisualTransition(
    VisualEndpointCapabilities source, VisualEndpointCapabilities target)
{
    UniversalVisualTransitionPlan plan;
    plan.source = source;
    plan.target = target;
    if (!source.IsValid() || !target.IsValid()) return plan;
    plan.correspondence = BuildCenterBalancedCorrespondence(
        source.elementCount, target.elementCount);
    if (!plan.correspondence.IsResolved()) return plan;

    if (HasRepresentation(source.representations,
            VisualRepresentation::Anchors0D) &&
        HasRepresentation(target.representations,
            VisualRepresentation::Anchors0D))
        AddStrategy(plan.strategies, VisualTransitionStrategy::PositionMorph);
    if (HasRepresentation(source.representations,
            VisualRepresentation::Curves1D) &&
        HasRepresentation(target.representations,
            VisualRepresentation::Curves1D))
        AddStrategy(plan.strategies, VisualTransitionStrategy::CurveMorph);
    if (HasRepresentation(source.representations,
            VisualRepresentation::Regions2D) &&
        HasRepresentation(target.representations,
            VisualRepresentation::Regions2D))
        AddStrategy(plan.strategies, VisualTransitionStrategy::RegionMorph);
    if (HasRepresentation(source.representations,
            VisualRepresentation::Regions2D) &&
        HasRepresentation(target.representations,
            VisualRepresentation::Anchors0D))
        AddStrategy(plan.strategies, VisualTransitionStrategy::Collapse);
    if (HasRepresentation(source.representations,
            VisualRepresentation::Anchors0D) &&
        HasRepresentation(target.representations,
            VisualRepresentation::Regions2D))
        AddStrategy(plan.strategies, VisualTransitionStrategy::Expand);
    if (HasTopology(source.topology, VisualTopology::Independent) &&
        HasTopology(target.topology, VisualTopology::ChainConnected))
        AddStrategy(plan.strategies, VisualTransitionStrategy::Connect);
    if (HasTopology(source.topology, VisualTopology::ChainConnected) &&
        HasTopology(target.topology, VisualTopology::Independent))
        AddStrategy(plan.strategies, VisualTransitionStrategy::Disconnect);
    if (HasAnyGeometry(source.representations) &&
        HasAnyGeometry(target.representations))
        AddStrategy(plan.strategies, VisualTransitionStrategy::DirectReassemble);
    AddStrategy(plan.strategies, VisualTransitionStrategy::Crossfade);
    plan.appearance.deformableGeometryAvailable =
        plan.Supports(VisualTransitionStrategy::RegionMorph) ||
        plan.Supports(VisualTransitionStrategy::Collapse) ||
        plan.Supports(VisualTransitionStrategy::Expand) ||
        plan.Supports(VisualTransitionStrategy::DirectReassemble);
    return plan;
}
}
