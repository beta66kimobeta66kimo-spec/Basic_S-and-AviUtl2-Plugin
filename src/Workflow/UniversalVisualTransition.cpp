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

bool RepresentationBridgePlan::IsValid() const noexcept
{
    if (kind == RepresentationBridgeKind::None)
        return policy == RepresentationBridgePolicy::None;
    return policy != RepresentationBridgePolicy::None &&
        sourceRepresentation != VisualRepresentation::None &&
        targetRepresentation != VisualRepresentation::None &&
        correspondenceCount > 0 && sampleBudget >= 3 && sampleBudget <= 64;
}

bool SpatialInteractionPlan::IsValid() const noexcept
{
    if (kind == SpatialInteractionKind::None)
        return correspondenceCount == 0 && sampleBudget == 0;
    return correspondenceCount > 0 && sampleBudget >= 3 && sampleBudget <= 64 &&
        std::isfinite(ownershipStart) && std::isfinite(ownershipEnd) &&
        std::isfinite(separationStart) && std::isfinite(separationEnd) &&
        ownershipStart >= 0.0 && ownershipStart <= ownershipEnd &&
        ownershipEnd <= 1.0 && separationStart >= 0.0 &&
        separationStart <= separationEnd && separationEnd <= 1.0;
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
        result.structuralTraits = VisualStructuralTrait::AxisAnchored;
        break;
    case VisualEndpointKind::Line:
        result.representations = VisualRepresentation::Anchors0D |
            VisualRepresentation::Curves1D;
        result.topology = VisualTopology::Ordered |
            VisualTopology::ChainConnected;
        result.structuralTraits = VisualStructuralTrait::AxisAnchored |
            VisualStructuralTrait::AreaCapable;
        break;
    case VisualEndpointKind::Scatter:
        result.representations = VisualRepresentation::Anchors0D;
        result.topology = VisualTopology::Independent;
        break;
    case VisualEndpointKind::Pie:
    case VisualEndpointKind::Rose:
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
        result.structuralTraits = VisualStructuralTrait::AxisAnchored |
            VisualStructuralTrait::AreaCapable;
        break;
    case VisualEndpointKind::Region:
        result.representations = VisualRepresentation::Regions2D;
        result.topology = VisualTopology::Ordered |
            VisualTopology::Continuous;
        break;
    case VisualEndpointKind::BoxPlot:
        result.representations = VisualRepresentation::Anchors0D |
            VisualRepresentation::Curves1D |
            VisualRepresentation::Regions2D;
        result.topology = VisualTopology::Ordered;
        result.structuralTraits = VisualStructuralTrait::AxisAnchored |
            VisualStructuralTrait::CompositeGeometry |
            VisualStructuralTrait::IntervalStructured;
        break;
    case VisualEndpointKind::Heatmap:
        result.representations = VisualRepresentation::Anchors0D |
            VisualRepresentation::Regions2D;
        result.topology = VisualTopology::Ordered;
        result.structuralTraits = VisualStructuralTrait::GridStructured |
            VisualStructuralTrait::CellStructured;
        break;
    case VisualEndpointKind::NormalDistribution:
        result.representations = VisualRepresentation::Anchors0D |
            VisualRepresentation::Curves1D;
        result.topology = VisualTopology::Ordered |
            VisualTopology::ChainConnected | VisualTopology::Continuous;
        result.structuralTraits = VisualStructuralTrait::AxisAnchored |
            VisualStructuralTrait::AreaCapable;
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
        Supports(VisualTransitionStrategy::Crossfade) && bridge.IsValid() &&
        spatialInteraction.IsValid();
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

    const bool sameHeatmapStructure =
        source.kind == VisualEndpointKind::Heatmap &&
        target.kind == VisualEndpointKind::Heatmap &&
        source.structurePrimary != 0 && source.structureSecondary != 0 &&
        source.structurePrimary == target.structurePrimary &&
        source.structureSecondary == target.structureSecondary;
    const bool sameBoxPlotStructure =
        source.kind == VisualEndpointKind::BoxPlot &&
        target.kind == VisualEndpointKind::BoxPlot &&
        source.elementCount == target.elementCount;
    const bool structuralRegionBarrier = !sameHeatmapStructure &&
        !sameBoxPlotStructure && (
        HasStructuralTrait(source.structuralTraits,
            VisualStructuralTrait::GridStructured) ||
        HasStructuralTrait(target.structuralTraits,
            VisualStructuralTrait::GridStructured) ||
        HasStructuralTrait(source.structuralTraits,
            VisualStructuralTrait::CompositeGeometry) ||
        HasStructuralTrait(target.structuralTraits,
            VisualStructuralTrait::CompositeGeometry));
    const bool sourceRegion = HasRepresentation(source.representations,
        VisualRepresentation::Regions2D);
    const bool targetRegion = HasRepresentation(target.representations,
        VisualRepresentation::Regions2D);
    const bool sourceAnchor = HasRepresentation(source.representations,
        VisualRepresentation::Anchors0D);
    const bool targetAnchor = HasRepresentation(target.representations,
        VisualRepresentation::Anchors0D);

    if (!structuralRegionBarrier && targetRegion && !sourceRegion &&
        sourceAnchor)
    {
        plan.bridge.kind = RepresentationBridgeKind::Extrude;
        plan.bridge.policy = HasRepresentation(source.representations,
                VisualRepresentation::Curves1D) &&
            HasStructuralTrait(source.structuralTraits,
                VisualStructuralTrait::AreaCapable)
            ? RepresentationBridgePolicy::AreaCapableCurve
            : RepresentationBridgePolicy::GenericDegenerateRegions;
        plan.bridge.sourceRepresentation = HasRepresentation(
                source.representations, VisualRepresentation::Curves1D)
            ? VisualRepresentation::Curves1D : VisualRepresentation::Anchors0D;
        plan.bridge.targetRepresentation = VisualRepresentation::Regions2D;
    }
    else if (!structuralRegionBarrier && sourceRegion && targetAnchor &&
        !targetRegion)
    {
        plan.bridge.kind = RepresentationBridgeKind::Absorb;
        plan.bridge.policy = RepresentationBridgePolicy::GenericDegenerateRegions;
        plan.bridge.sourceRepresentation = VisualRepresentation::Regions2D;
        plan.bridge.targetRepresentation = HasRepresentation(
                target.representations, VisualRepresentation::Curves1D)
            ? VisualRepresentation::Curves1D : VisualRepresentation::Anchors0D;
    }
    else if (!structuralRegionBarrier && sourceRegion && targetRegion &&
        source.kind != target.kind)
    {
        plan.bridge.kind = RepresentationBridgeKind::Fuse;
        plan.bridge.policy = RepresentationBridgePolicy::SimpleRegionFusion;
        plan.bridge.sourceRepresentation = VisualRepresentation::Regions2D;
        plan.bridge.targetRepresentation = VisualRepresentation::Regions2D;
    }
    plan.bridge.sourceTraits = source.structuralTraits;
    plan.bridge.targetTraits = target.structuralTraits;
    plan.bridge.correspondenceCount = plan.correspondence.edges.size();
    plan.bridge.sampleBudget = plan.bridge.kind == RepresentationBridgeKind::None
        ? 0 : 32;
    plan.spatialInteraction.correspondenceCount =
        plan.correspondence.edges.size();
    plan.spatialInteraction.sampleBudget = 32;
    switch (plan.bridge.kind)
    {
    case RepresentationBridgeKind::Extrude:
        plan.spatialInteraction.kind = SpatialInteractionKind::CoherentExtrude;
        break;
    case RepresentationBridgeKind::Absorb:
        plan.spatialInteraction.kind = SpatialInteractionKind::CoherentAbsorb;
        break;
    case RepresentationBridgeKind::Fuse:
        plan.spatialInteraction.kind = SpatialInteractionKind::SpatialFuse;
        break;
    case RepresentationBridgeKind::None:
        if (plan.correspondence.sourceCount == 1 &&
            plan.correspondence.targetCount > 1)
            plan.spatialInteraction.kind = SpatialInteractionKind::PointSplit;
        else if (plan.correspondence.sourceCount > 1 &&
            plan.correspondence.targetCount == 1)
            plan.spatialInteraction.kind = SpatialInteractionKind::PointMerge;
        else if (plan.correspondence.sourceCount ==
            plan.correspondence.targetCount)
            plan.spatialInteraction.kind = SpatialInteractionKind::PointTransfer;
        else
            plan.spatialInteraction.kind = SpatialInteractionKind::PointBlend;
        break;
    }

    // Grid and composite visuals require structure-specific correspondence
    // that this bounded hotfix does not invent. Retain their semantic
    // identity and fail safely to the universal presentation fallback.
    if (structuralRegionBarrier)
    {
        plan.spatialInteraction = {};
        AddStrategy(plan.strategies, VisualTransitionStrategy::Crossfade);
        return plan;
    }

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
    if (!structuralRegionBarrier && HasRepresentation(source.representations,
            VisualRepresentation::Regions2D) &&
        HasRepresentation(target.representations,
            VisualRepresentation::Regions2D))
        AddStrategy(plan.strategies, VisualTransitionStrategy::RegionMorph);
    if (!structuralRegionBarrier && HasRepresentation(source.representations,
            VisualRepresentation::Regions2D) &&
        HasRepresentation(target.representations,
            VisualRepresentation::Anchors0D))
        AddStrategy(plan.strategies, VisualTransitionStrategy::Collapse);
    if (!structuralRegionBarrier && HasRepresentation(source.representations,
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
