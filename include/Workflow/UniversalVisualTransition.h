#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace Workflow
{
enum class VisualRepresentation : std::uint8_t
{
    None = 0,
    Anchors0D = 1u << 0,
    Curves1D = 1u << 1,
    Regions2D = 1u << 2
};

constexpr VisualRepresentation operator|(VisualRepresentation left,
    VisualRepresentation right) noexcept
{
    return static_cast<VisualRepresentation>(
        static_cast<std::uint8_t>(left) |
        static_cast<std::uint8_t>(right));
}

[[nodiscard]] constexpr bool HasRepresentation(
    VisualRepresentation value, VisualRepresentation flag) noexcept
{
    return (static_cast<std::uint8_t>(value) &
        static_cast<std::uint8_t>(flag)) != 0;
}

enum class VisualTopology : std::uint8_t
{
    None = 0,
    Independent = 1u << 0,
    Ordered = 1u << 1,
    ChainConnected = 1u << 2,
    Continuous = 1u << 3,
    Closed = 1u << 4
};

constexpr VisualTopology operator|(VisualTopology left,
    VisualTopology right) noexcept
{
    return static_cast<VisualTopology>(static_cast<std::uint8_t>(left) |
        static_cast<std::uint8_t>(right));
}

[[nodiscard]] constexpr bool HasTopology(
    VisualTopology value, VisualTopology flag) noexcept
{
    return (static_cast<std::uint8_t>(value) &
        static_cast<std::uint8_t>(flag)) != 0;
}

enum class VisualEndpointKind : std::uint8_t
{
    Bar,
    Line,
    Scatter,
    Pie,
    Function,
    Region,
    // Semantic identities are intentionally distinct even when their
    // transition representations overlap an existing geometry family.
    BoxPlot,
    Heatmap,
    NormalDistribution,
    // Appended to preserve every existing serialized endpoint ordinal. Pie and
    // Rose remain distinct semantics while sharing radial region geometry.
    Rose,
    Unsupported = 255
};

enum class VisualStructuralTrait : std::uint8_t
{
    None = 0,
    AxisAnchored = 1u << 0,
    AreaCapable = 1u << 1,
    GridStructured = 1u << 2,
    CompositeGeometry = 1u << 3,
    CellStructured = 1u << 4,
    IntervalStructured = 1u << 5
};

constexpr VisualStructuralTrait operator|(VisualStructuralTrait left,
    VisualStructuralTrait right) noexcept
{
    return static_cast<VisualStructuralTrait>(
        static_cast<std::uint8_t>(left) |
        static_cast<std::uint8_t>(right));
}

[[nodiscard]] constexpr bool HasStructuralTrait(
    VisualStructuralTrait value, VisualStructuralTrait flag) noexcept
{
    return (static_cast<std::uint8_t>(value) &
        static_cast<std::uint8_t>(flag)) != 0;
}

struct VisualEndpointCapabilities
{
    VisualEndpointKind kind = VisualEndpointKind::Unsupported;
    VisualRepresentation representations = VisualRepresentation::None;
    VisualTopology topology = VisualTopology::None;
    VisualStructuralTrait structuralTraits = VisualStructuralTrait::None;
    std::size_t elementCount = 0;
    // Optional semantic dimensions. They are zero for unstructured visuals.
    // Heatmap adapters provide rows/columns; composite adapters may use the
    // first value as their stable component-schema revision.
    std::size_t structurePrimary = 0;
    std::size_t structureSecondary = 0;
    bool renderable = false;

    [[nodiscard]] bool IsValid() const noexcept;
};

enum class RepresentationBridgeKind : std::uint8_t
{
    None,
    Extrude,
    Absorb,
    Fuse
};

enum class RepresentationBridgePolicy : std::uint8_t
{
    None,
    AreaCapableCurve,
    GenericDegenerateRegions,
    SimpleRegionFusion
};

struct RepresentationBridgePlan
{
    RepresentationBridgeKind kind = RepresentationBridgeKind::None;
    RepresentationBridgePolicy policy = RepresentationBridgePolicy::None;
    VisualRepresentation sourceRepresentation = VisualRepresentation::None;
    VisualRepresentation targetRepresentation = VisualRepresentation::None;
    VisualStructuralTrait sourceTraits = VisualStructuralTrait::None;
    VisualStructuralTrait targetTraits = VisualStructuralTrait::None;
    std::size_t correspondenceCount = 0;
    std::size_t sampleBudget = 0;
    bool fallbackToStandard = false;

    [[nodiscard]] bool IsValid() const noexcept;
    bool operator==(const RepresentationBridgePlan&) const = default;
};

enum class SpatialInteractionKind : std::uint8_t
{
    None,
    PointTransfer,
    PointSplit,
    PointMerge,
    PointBlend,
    CoherentExtrude,
    CoherentAbsorb,
    SpatialFuse
};

// Immutable, bounded intent resolved with semantic correspondence. Per-frame
// geometry is derived from this plan and never retained here.
struct SpatialInteractionPlan
{
    SpatialInteractionKind kind = SpatialInteractionKind::None;
    std::size_t correspondenceCount = 0;
    std::size_t sampleBudget = 0;
    double ownershipStart = 0.12;
    double ownershipEnd = 0.90;
    double separationStart = 0.28;
    double separationEnd = 0.86;

    [[nodiscard]] bool IsValid() const noexcept;
    bool operator==(const SpatialInteractionPlan&) const = default;
};

[[nodiscard]] VisualEndpointCapabilities DescribeVisualEndpoint(
    VisualEndpointKind kind, std::size_t elementCount) noexcept;

struct CorrespondenceEdge
{
    std::size_t sourceIndex = 0;
    std::size_t targetIndex = 0;
    double weight = 1.0;

    bool operator==(const CorrespondenceEdge&) const = default;
};

enum class CorrespondenceStatus : std::uint8_t
{
    Resolved,
    EmptyEndpoint,
    InvalidEdge,
    IncompleteCoverage,
    TooLarge
};

struct VisualCorrespondence
{
    std::size_t sourceCount = 0;
    std::size_t targetCount = 0;
    std::vector<CorrespondenceEdge> edges;
    CorrespondenceStatus status = CorrespondenceStatus::EmptyEndpoint;

    [[nodiscard]] bool IsResolved() const noexcept
    {
        return status == CorrespondenceStatus::Resolved;
    }
};

// The explicit form is the common 1:1, 1:N, N:1 and N:M authority. Weights
// describe relative contribution only; they never scale or mutate source data.
[[nodiscard]] VisualCorrespondence BuildExplicitCorrespondence(
    std::size_t sourceCount, std::size_t targetCount,
    std::span<const CorrespondenceEdge> edges);

// Automatic matching is deterministic and contiguous. Remainders are placed
// in center-balanced mirrored groups before moving outward.
[[nodiscard]] VisualCorrespondence BuildCenterBalancedCorrespondence(
    std::size_t sourceCount, std::size_t targetCount);

[[nodiscard]] std::vector<std::size_t> BuildCenterBalancedGroupSizes(
    std::size_t groupCount, std::size_t itemCount);

enum class VisualTransitionStrategy : std::uint8_t
{
    PositionMorph,
    CurveMorph,
    RegionMorph,
    Collapse,
    Expand,
    Connect,
    Disconnect,
    DirectReassemble,
    Crossfade
};

// Appearance is deliberately separate from geometry/correspondence. It is a
// narrow extension seam for future deformable appearance work; PR #63 does
// not define or execute Liquid Morph.
struct TransitionAppearanceBoundary
{
    bool standardAppearance = true;
    bool deformableGeometryAvailable = false;
};

struct UniversalVisualTransitionPlan
{
    VisualEndpointCapabilities source;
    VisualEndpointCapabilities target;
    VisualCorrespondence correspondence;
    std::vector<VisualTransitionStrategy> strategies;
    RepresentationBridgePlan bridge;
    SpatialInteractionPlan spatialInteraction;
    TransitionAppearanceBoundary appearance;

    [[nodiscard]] bool IsValid() const noexcept;
    [[nodiscard]] bool Supports(VisualTransitionStrategy strategy) const noexcept;
};

[[nodiscard]] UniversalVisualTransitionPlan ResolveUniversalVisualTransition(
    VisualEndpointCapabilities source,
    VisualEndpointCapabilities target);
}
