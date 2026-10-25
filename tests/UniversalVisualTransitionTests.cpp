#include "Workflow/UniversalVisualTransition.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace
{
using namespace Workflow;

[[noreturn]] void Fail(const std::string& message)
{
    std::cerr << "UniversalVisualTransitionTests FAILED: " << message << '\n';
    std::exit(1);
}

void Require(bool condition, const std::string& message)
{
    if (!condition) Fail(message);
}

std::vector<std::size_t> SourceGroups(const VisualCorrespondence& value)
{
    std::vector<std::size_t> groups(value.sourceCount, 0);
    for (const auto& edge : value.edges) ++groups[edge.sourceIndex];
    return groups;
}

std::vector<std::size_t> TargetGroups(const VisualCorrespondence& value)
{
    std::vector<std::size_t> groups(value.targetCount, 0);
    for (const auto& edge : value.edges) ++groups[edge.targetIndex];
    return groups;
}

void TestRepresentationAndTopology()
{
    const auto bar = DescribeVisualEndpoint(VisualEndpointKind::Bar, 4);
    const auto line = DescribeVisualEndpoint(VisualEndpointKind::Line, 4);
    const auto scatter = DescribeVisualEndpoint(VisualEndpointKind::Scatter, 4);
    const auto pie = DescribeVisualEndpoint(VisualEndpointKind::Pie, 4);
    const auto rose = DescribeVisualEndpoint(VisualEndpointKind::Rose, 4);
    const auto function = DescribeVisualEndpoint(VisualEndpointKind::Function, 1);
    Require(HasRepresentation(bar.representations,
                VisualRepresentation::Anchors0D) &&
            HasRepresentation(bar.representations,
                VisualRepresentation::Regions2D) &&
            !HasTopology(bar.topology, VisualTopology::ChainConnected),
        "Bar exposes ordered anchors/regions without fake chain topology");
    Require(HasRepresentation(line.representations,
                VisualRepresentation::Anchors0D) &&
            HasRepresentation(line.representations,
                VisualRepresentation::Curves1D) &&
            HasTopology(line.topology, VisualTopology::ChainConnected),
        "Line exposes anchors and a chain-connected curve");
    Require(HasTopology(scatter.topology, VisualTopology::Independent) &&
            !HasTopology(scatter.topology, VisualTopology::Ordered),
        "Scatter remains an independent anchor set");
    Require(HasTopology(pie.topology, VisualTopology::Ordered) &&
            HasTopology(pie.topology, VisualTopology::Closed) &&
            HasRepresentation(pie.representations,
                VisualRepresentation::Regions2D),
        "Pie exposes ordered closed curve/region capabilities");
    Require(rose.kind != pie.kind &&
            rose.representations == pie.representations &&
            rose.topology == pie.topology,
        "Rose retains distinct semantic identity with the same radial region capabilities");
    Require(HasTopology(function.topology, VisualTopology::Continuous) &&
            HasRepresentation(function.representations,
                VisualRepresentation::Curves1D),
        "Function exposes an ordered continuous curve");
}

void TestBalancedCorrespondence()
{
    const auto expand = BuildCenterBalancedCorrespondence(4, 6);
    const auto merge = BuildCenterBalancedCorrespondence(6, 4);
    const auto uneven = BuildCenterBalancedCorrespondence(8, 3);
    Require(expand.IsResolved() && SourceGroups(expand) ==
            std::vector<std::size_t>({1, 2, 2, 1}),
        "4 to 6 distributes the remainder symmetrically at center");
    Require(merge.IsResolved() && TargetGroups(merge) ==
            std::vector<std::size_t>({1, 2, 2, 1}),
        "6 to 4 uses the same center-balanced merge contract");
    Require(uneven.IsResolved() && TargetGroups(uneven) ==
            std::vector<std::size_t>({3, 2, 3}),
        "8 to 3 minimizes symmetry cost before centrality");
    Require(BuildCenterBalancedCorrespondence(1, 1).edges.size() == 1 &&
            BuildCenterBalancedCorrespondence(1, 5).edges.size() == 5 &&
            BuildCenterBalancedCorrespondence(5, 1).edges.size() == 5,
        "automatic mapping covers 1:1, 1:N and N:1");
    Require(SourceGroups(BuildCenterBalancedCorrespondence(4, 6)) ==
            SourceGroups(BuildCenterBalancedCorrespondence(4, 6)),
        "automatic correspondence is deterministic");
    for (const auto [groups, items] : {
             std::pair<std::size_t, std::size_t>{4, 7}, {5, 8}, {6, 11}})
    {
        const auto sizes = BuildCenterBalancedGroupSizes(groups, items);
        Require(sizes.size() == groups &&
                *std::max_element(sizes.begin(), sizes.end()) -
                    *std::min_element(sizes.begin(), sizes.end()) <= 1 &&
                sizes == BuildCenterBalancedGroupSizes(groups, items),
            "odd/even remainder cases stay balanced and deterministic");
    }
    Require(BuildCenterBalancedGroupSizes(0, 4).empty() &&
            BuildCenterBalancedGroupSizes(5, 4).empty(),
        "invalid grouping cardinalities fail closed");
}

void TestExplicitManyToManyAndFailure()
{
    const std::vector<CorrespondenceEdge> manyToMany{
        {0, 0, 0.75}, {0, 1, 0.25}, {1, 1, 0.4}, {1, 2, 0.6}};
    const auto resolved = BuildExplicitCorrespondence(2, 3, manyToMany);
    Require(resolved.IsResolved() && resolved.edges == manyToMany,
        "typed weighted edges preserve a genuine N:M correspondence");
    const std::vector<CorrespondenceEdge> invalidIndex{{0, 3, 1.0}};
    const std::vector<CorrespondenceEdge> invalidWeight{{0, 0,
        std::numeric_limits<double>::quiet_NaN()}};
    Require(BuildExplicitCorrespondence(1, 1, invalidIndex).status ==
            CorrespondenceStatus::InvalidEdge &&
        BuildExplicitCorrespondence(1, 1, invalidWeight).status ==
            CorrespondenceStatus::InvalidEdge &&
        BuildExplicitCorrespondence(0, 1, {}).status ==
            CorrespondenceStatus::EmptyEndpoint,
        "invalid indices, weights, and empty endpoints fail closed");
}

void TestCapabilityDrivenStrategies()
{
    const auto barScatter = ResolveUniversalVisualTransition(
        DescribeVisualEndpoint(VisualEndpointKind::Bar, 4),
        DescribeVisualEndpoint(VisualEndpointKind::Scatter, 6));
    Require(barScatter.IsValid() &&
            barScatter.Supports(VisualTransitionStrategy::PositionMorph) &&
            barScatter.Supports(VisualTransitionStrategy::Collapse) &&
            barScatter.Supports(VisualTransitionStrategy::DirectReassemble),
        "Bar to Scatter resolves from shared anchor/region capabilities");

    const auto scatterLine = ResolveUniversalVisualTransition(
        DescribeVisualEndpoint(VisualEndpointKind::Scatter, 6),
        DescribeVisualEndpoint(VisualEndpointKind::Line, 4));
    Require(scatterLine.Supports(VisualTransitionStrategy::Connect) &&
            scatterLine.Supports(VisualTransitionStrategy::PositionMorph),
        "Scatter to Line adds topology-driven Connect");

    const auto lineScatter = ResolveUniversalVisualTransition(
        DescribeVisualEndpoint(VisualEndpointKind::Line, 4),
        DescribeVisualEndpoint(VisualEndpointKind::Scatter, 6));
    Require(lineScatter.Supports(VisualTransitionStrategy::Disconnect),
        "Line to Scatter adds topology-driven Disconnect");

    const auto barLine = ResolveUniversalVisualTransition(
        DescribeVisualEndpoint(VisualEndpointKind::Bar, 4),
        DescribeVisualEndpoint(VisualEndpointKind::Line, 4));
    Require(barLine.Supports(VisualTransitionStrategy::PositionMorph) &&
            !barLine.Supports(VisualTransitionStrategy::CurveMorph),
        "Bar to Line does not invent a shared curve representation");

    const auto lineFunction = ResolveUniversalVisualTransition(
        DescribeVisualEndpoint(VisualEndpointKind::Line, 4),
        DescribeVisualEndpoint(VisualEndpointKind::Function, 1));
    Require(lineFunction.Supports(VisualTransitionStrategy::CurveMorph),
        "Line to Function resolves a shared 1D curve strategy");

    const auto pieScatter = ResolveUniversalVisualTransition(
        DescribeVisualEndpoint(VisualEndpointKind::Pie, 5),
        DescribeVisualEndpoint(VisualEndpointKind::Scatter, 3));
    Require(pieScatter.Supports(VisualTransitionStrategy::Collapse) &&
            pieScatter.Supports(VisualTransitionStrategy::PositionMorph),
        "Pie to Scatter uses region collapse plus shared anchors");

    for (const auto& plan : {barScatter, scatterLine, lineScatter, barLine,
             lineFunction, pieScatter})
        Require(plan.Supports(VisualTransitionStrategy::Crossfade),
            "every renderable pair retains Crossfade as universal fallback");

    const auto invalid = ResolveUniversalVisualTransition(
        DescribeVisualEndpoint(VisualEndpointKind::Unsupported, 1),
        DescribeVisualEndpoint(VisualEndpointKind::Line, 1));
    Require(!invalid.IsValid() && invalid.strategies.empty(),
        "unsupported representation fails closed without fabricated output");
}

void TestSemanticIdentityAndRepresentationBridges()
{
    const auto line = DescribeVisualEndpoint(VisualEndpointKind::Line, 5);
    const auto function = DescribeVisualEndpoint(VisualEndpointKind::Function, 1);
    const auto distribution = DescribeVisualEndpoint(
        VisualEndpointKind::NormalDistribution, 1);
    const auto boxPlot = DescribeVisualEndpoint(VisualEndpointKind::BoxPlot, 4);
    const auto heatmap = DescribeVisualEndpoint(VisualEndpointKind::Heatmap, 12);
    const auto region = DescribeVisualEndpoint(VisualEndpointKind::Region, 4);
    Require(line.kind != function.kind && function.kind != distribution.kind &&
            boxPlot.kind != region.kind && heatmap.kind != region.kind,
        "semantic identities remain distinct from geometry families");
    Require(HasRepresentation(line.representations,
                VisualRepresentation::Curves1D) &&
            HasRepresentation(function.representations,
                VisualRepresentation::Curves1D) &&
            HasRepresentation(distribution.representations,
                VisualRepresentation::Curves1D),
        "distinct Line, Function and Distribution semantics may share curves");
    Require(HasStructuralTrait(boxPlot.structuralTraits,
                VisualStructuralTrait::CompositeGeometry) &&
            HasStructuralTrait(heatmap.structuralTraits,
                VisualStructuralTrait::GridStructured),
        "Box Plot and Heatmap retain structural constraints");

    const auto bar = DescribeVisualEndpoint(VisualEndpointKind::Bar, 6);
    const auto lineBar = ResolveUniversalVisualTransition(line, bar);
    const auto functionBar = ResolveUniversalVisualTransition(function, bar);
    const auto scatterBar = ResolveUniversalVisualTransition(
        DescribeVisualEndpoint(VisualEndpointKind::Scatter, 5), bar);
    Require(lineBar.bridge.kind == RepresentationBridgeKind::Extrude &&
            lineBar.bridge.policy ==
                RepresentationBridgePolicy::AreaCapableCurve &&
            functionBar.bridge.kind == RepresentationBridgeKind::Extrude &&
            functionBar.bridge.policy ==
                RepresentationBridgePolicy::AreaCapableCurve &&
            scatterBar.bridge.kind == RepresentationBridgeKind::Extrude &&
            scatterBar.bridge.policy ==
                RepresentationBridgePolicy::GenericDegenerateRegions,
        "capabilities resolve area-capable and generic Extrude policies");

    for (const auto target : {line, function,
             DescribeVisualEndpoint(VisualEndpointKind::Scatter, 5)})
    {
        const auto plan = ResolveUniversalVisualTransition(bar, target);
        Require(plan.IsValid() &&
                plan.bridge.kind == RepresentationBridgeKind::Absorb,
            "Bar to lower-dimensional geometry resolves shared Absorb");
    }

    const auto pie = DescribeVisualEndpoint(VisualEndpointKind::Pie, 4);
    Require(ResolveUniversalVisualTransition(bar, pie).bridge.kind ==
            RepresentationBridgeKind::Fuse &&
        ResolveUniversalVisualTransition(pie, bar).bridge.kind ==
            RepresentationBridgeKind::Fuse,
        "simple compatible region sets resolve bounded Fuse");
    for (const auto constrained : {boxPlot, heatmap})
    {
        const auto plan = ResolveUniversalVisualTransition(constrained, bar);
        Require(plan.IsValid() && plan.bridge.kind ==
                RepresentationBridgeKind::None &&
                plan.strategies == std::vector<VisualTransitionStrategy>{
                    VisualTransitionStrategy::Crossfade},
            "grid/composite semantics reject inappropriate generic region morph");

    auto heatmapSameA = DescribeVisualEndpoint(
        VisualEndpointKind::Heatmap, 12);
    auto heatmapSameB = heatmapSameA;
    heatmapSameA.structurePrimary = heatmapSameB.structurePrimary = 3;
    heatmapSameA.structureSecondary = heatmapSameB.structureSecondary = 4;
    const auto sameGrid = ResolveUniversalVisualTransition(
        heatmapSameA, heatmapSameB);
    Require(sameGrid.IsValid() &&
            sameGrid.Supports(VisualTransitionStrategy::RegionMorph),
        "same-grid Heatmap resolves deterministic cell correspondence");
    heatmapSameB.structurePrimary = 2;
    heatmapSameB.structureSecondary = 6;
    const auto changedGrid = ResolveUniversalVisualTransition(
        heatmapSameA, heatmapSameB);
    Require(changedGrid.IsValid() &&
            changedGrid.strategies == std::vector<VisualTransitionStrategy>{
                VisualTransitionStrategy::Crossfade},
        "different Heatmap grids fail safely to Crossfade");

    auto boxA = DescribeVisualEndpoint(VisualEndpointKind::BoxPlot, 6);
    auto boxB = boxA;
    boxA.structurePrimary = boxB.structurePrimary = 1;
    const auto sameBox = ResolveUniversalVisualTransition(boxA, boxB);
    Require(sameBox.IsValid() &&
            sameBox.Supports(VisualTransitionStrategy::RegionMorph),
        "Box Plot v1 components retain structural one-to-one correspondence");
    }
    const auto distributionLine = ResolveUniversalVisualTransition(
        distribution, line);
    Require(distributionLine.IsValid() &&
            distributionLine.Supports(VisualTransitionStrategy::CurveMorph),
        "Normal Distribution remains semantic Distribution while sharing CurveMorph");
}

void TestSpatialInteractionPlanning()
{
    const auto function = DescribeVisualEndpoint(VisualEndpointKind::Function, 1);
    const auto bars = DescribeVisualEndpoint(VisualEndpointKind::Bar, 6);
    const auto extrude = ResolveUniversalVisualTransition(function, bars);
    Require(extrude.spatialInteraction.kind ==
            SpatialInteractionKind::CoherentExtrude &&
            extrude.spatialInteraction.correspondenceCount ==
                extrude.correspondence.edges.size() &&
            extrude.spatialInteraction.sampleBudget == 32,
        "Function to Bar resolves one bounded coherent extrusion intent");
    const auto absorb = ResolveUniversalVisualTransition(bars, function);
    Require(absorb.spatialInteraction.kind ==
            SpatialInteractionKind::CoherentAbsorb,
        "Bar to Function resolves the reverse coherent absorption intent");
    const auto fuse = ResolveUniversalVisualTransition(
        DescribeVisualEndpoint(VisualEndpointKind::Pie, 4), bars);
    Require(fuse.spatialInteraction.kind == SpatialInteractionKind::SpatialFuse,
        "region representation change resolves spatial ownership fusion");
    const auto split = ResolveUniversalVisualTransition(
        DescribeVisualEndpoint(VisualEndpointKind::Scatter, 1),
        DescribeVisualEndpoint(VisualEndpointKind::Line, 4));
    const auto merge = ResolveUniversalVisualTransition(
        DescribeVisualEndpoint(VisualEndpointKind::Scatter, 4),
        DescribeVisualEndpoint(VisualEndpointKind::Line, 1));
    Require(split.spatialInteraction.kind == SpatialInteractionKind::PointSplit &&
            merge.spatialInteraction.kind == SpatialInteractionKind::PointMerge,
        "point cardinality resolves explicit split and merge intent");
    const auto heatmap = ResolveUniversalVisualTransition(
        DescribeVisualEndpoint(VisualEndpointKind::Heatmap, 12), bars);
    Require(heatmap.spatialInteraction.kind == SpatialInteractionKind::None &&
            heatmap.IsValid(),
        "grid structural barriers remain safe Crossfade without spatial invention");
}
}

int main()
{
    TestRepresentationAndTopology();
    TestBalancedCorrespondence();
    TestExplicitManyToManyAndFailure();
    TestCapabilityDrivenStrategies();
    TestSemanticIdentityAndRepresentationBridges();
    TestSpatialInteractionPlanning();
    std::cout << "UniversalVisualTransitionTests PASS\n";
}
