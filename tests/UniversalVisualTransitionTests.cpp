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
}

int main()
{
    TestRepresentationAndTopology();
    TestBalancedCorrespondence();
    TestExplicitManyToManyAndFailure();
    TestCapabilityDrivenStrategies();
    std::cout << "UniversalVisualTransitionTests PASS\n";
}
