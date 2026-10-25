#include "Workflow/GeneratedVisualFormalTransport.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace Workflow::GeneratedVisualFormalTransport
{
namespace
{
bool Finite(TransitionPoint2D point) noexcept
{
    return std::isfinite(point.x) && std::isfinite(point.y) &&
        point.x >= -4.0 && point.x <= 4.0 &&
        point.y >= -4.0 && point.y <= 4.0;
}

ValidationError AppendPoint(TransportSet& result, std::size_t& pointCount,
    TransitionPoint2D point) noexcept
{
    if (!Finite(point)) return ValidationError::InvalidPoint;
    if (pointCount >= kMaximumPoints) return ValidationError::TooManyPoints;
    auto& chunk = result.pointChunks[pointCount / kPointsPerChunk];
    auto& output = chunk.points[pointCount % kPointsPerChunk];
    output = {static_cast<float>(point.x), static_cast<float>(point.y)};
    ++chunk.count;
    ++pointCount;
    return ValidationError::None;
}

ValidationError EncodeEndpoint(const TransitionGeometryInput& input,
    std::size_t endpointIndex, std::uint64_t generation,
    TransportSet& result, std::size_t& pointCount) noexcept
{
    if (!input.IsValid()) return ValidationError::InvalidEndpoint;
    if (input.elements.size() > kMaximumElements)
        return ValidationError::TooManyElements;
    auto& output = result.endpoints[endpointIndex];
    output.generation = generation;
    output.endpointIndex = static_cast<std::uint32_t>(endpointIndex);
    output.valid = 1;
    output.kind = static_cast<std::int32_t>(input.capabilities.kind);
    output.representations = static_cast<std::uint32_t>(
        input.capabilities.representations);
    // Schema v4 uses the previously-unused upper bytes of the fixed topology
    // word for structural traits and bounded structural dimensions. Descriptor
    // size and Host item inventory do not change; v1-v3 decode derives traits
    // from the legacy endpoint kind.
    if (input.capabilities.structurePrimary > 0xffu ||
        input.capabilities.structureSecondary > 0xffu)
        return ValidationError::InvalidEndpoint;
    output.topology = static_cast<std::uint32_t>(input.capabilities.topology) |
        (static_cast<std::uint32_t>(input.capabilities.structuralTraits) << 8) |
        (static_cast<std::uint32_t>(input.capabilities.structurePrimary) << 16) |
        (static_cast<std::uint32_t>(input.capabilities.structureSecondary) << 24);
    output.elementCount = static_cast<std::uint32_t>(input.elements.size());
    for (std::size_t index = 0; index < input.elements.size(); ++index)
    {
        const auto& element = input.elements[index];
        if (!Finite(element.anchor)) return ValidationError::InvalidPoint;
        auto& record = output.elements[index];
        record.anchorX = static_cast<float>(element.anchor.x);
        record.anchorY = static_cast<float>(element.anchor.y);
        record.color = element.color;
        record.boundaryOffset = static_cast<std::uint32_t>(pointCount);
        for (const auto point : element.boundary)
        {
            const auto error = AppendPoint(result, pointCount, point);
            if (error != ValidationError::None) return error;
        }
        record.boundaryCount = static_cast<std::uint32_t>(
            pointCount - record.boundaryOffset);
    }
    output.curveOffset = static_cast<std::uint32_t>(pointCount);
    for (const auto point : input.curve)
    {
        const auto error = AppendPoint(result, pointCount, point);
        if (error != ValidationError::None) return error;
    }
    output.curveCount = static_cast<std::uint32_t>(
        pointCount - output.curveOffset);
    return ValidationError::None;
}

bool ValidRange(std::uint32_t offset, std::uint32_t count,
    std::uint32_t total) noexcept
{
    return offset <= total && count <= total - offset;
}
}

ValidationError Encode(const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, const TransitionNodeState& transition,
    int logicalWidth, int logicalHeight, std::uint64_t generation,
    TransportSet& result) noexcept
{
    return EncodeSequence({source, target}, {transition},
        {transition.previewDurationSeconds}, logicalWidth, logicalHeight,
        generation, result);
}

ValidationError EncodeSequence(
    const std::vector<TransitionGeometryInput>& keyVisuals,
    const std::vector<TransitionNodeState>& transitions,
    const std::vector<double>& durations, int logicalWidth, int logicalHeight,
    std::uint64_t generation, TransportSet& result) noexcept
{
    result = MakeUnavailable(generation);
    if (generation == 0 || logicalWidth < 1 || logicalWidth > 3840 ||
        logicalHeight < 1 || logicalHeight > 2160 || keyVisuals.size() < 2 ||
        keyVisuals.size() > kEndpointCount ||
        transitions.size() + 1 != keyVisuals.size() ||
        transitions.size() > kMaximumTemporalSequenceSegments ||
        durations.size() != transitions.size())
        return ValidationError::InvalidSequence;

    std::size_t pointCount = 0;
    for (std::size_t index = 0; index < keyVisuals.size(); ++index)
    {
        const auto error = EncodeEndpoint(keyVisuals[index], index, generation,
            result, pointCount);
        if (error != ValidationError::None) return error;
    }

    auto& header = result.header;
    header.generation = generation;
    header.valid = 1;
    header.commitMarker = kCommitMarker;
    header.logicalWidth = logicalWidth;
    header.logicalHeight = logicalHeight;
    header.viewportWidth = static_cast<float>(logicalWidth);
    header.viewportHeight = static_cast<float>(logicalHeight);
    header.pointCount = static_cast<std::uint32_t>(pointCount);
    header.keyVisualCount = static_cast<std::uint32_t>(keyVisuals.size());
    header.segmentCount = static_cast<std::uint32_t>(transitions.size());
    for (std::size_t index = 0; index < transitions.size(); ++index)
    {
        const auto& transition = transitions[index];
        const int mode = static_cast<int>(transition.mode);
        const int easing = static_cast<int>(transition.easing);
        const int selection = static_cast<int>(transition.strategySelection);
        const int appearance = static_cast<int>(transition.appearance.mode);
        const int quality = static_cast<int>(transition.appearance.quality);
        if (!ValidateTransitionAppearanceSettings(transition.appearance) ||
            !std::isfinite(durations[index]) || durations[index] <= 0.0 ||
            mode < 0 || mode > static_cast<int>(TransitionMode::FunctionChartTransition) ||
            easing < 0 || easing > static_cast<int>(Animation::AnimationCurve::EaseInOut) ||
            selection < 0 || selection > static_cast<int>(TransitionStrategySelection::Crossfade) ||
            appearance < 0 || appearance > static_cast<int>(TransitionAppearanceMode::Liquid) ||
            quality < 0 || quality > static_cast<int>(LiquidQuality::High) ||
            !ValidateTransitionMotionSettings(transition.motion))
            return ValidationError::InvalidTransition;
        auto& record = header.segments[index];
        record.mode = mode;
        record.easing = easing;
        record.strategySelection = selection;
        record.appearanceMode = appearance;
        record.quality = quality;
        record.sourceEndpointIndex = static_cast<std::uint32_t>(index);
        record.targetEndpointIndex = static_cast<std::uint32_t>(index + 1);
        record.duration = durations[index];
        record.fluidity = transition.appearance.fluidity;
        record.splitMergeEventProgress =
            transition.appearance.splitMergeEventProgress;
        auto& motion = header.motion[index];
        motion.profile = static_cast<std::int32_t>(transition.motion.profile);
        motion.stagger = transition.motion.stagger;
        motion.travelArc = transition.motion.travelArc;
        motion.settle = transition.motion.settle;
    }
    // Keep the PR #66 header prefix meaningful for one-segment readers.
    const auto& first = header.segments[0];
    header.mode = first.mode;
    header.easing = first.easing;
    header.strategySelection = first.strategySelection;
    header.appearanceMode = first.appearanceMode;
    header.quality = first.quality;
    header.fluidity = first.fluidity;
    header.splitMergeEventProgress = first.splitMergeEventProgress;
    return ValidationError::None;
}

Decoded Decode(const TransportSet& transport) noexcept
{
    Decoded result;
    const auto& header = transport.header;
    if (header.valid == 0) return result;
    const bool legacySingleSegment = header.schemaVersion == 1;
    const bool legacyWithoutMotion = header.schemaVersion <= 2;
    const std::size_t keyVisualCount = legacySingleSegment ? 2 :
        header.keyVisualCount;
    const std::size_t segmentCount = legacySingleSegment ? 1 :
        header.segmentCount;
    if (header.magic != kHeaderMagic ||
        (header.schemaVersion < 1 || header.schemaVersion > kSchemaVersion) ||
        header.generation == 0 || header.commitMarker != kCommitMarker ||
        header.logicalWidth < 1 || header.logicalWidth > 3840 ||
        header.logicalHeight < 1 || header.logicalHeight > 2160 ||
        !std::isfinite(header.viewportX) ||
        !std::isfinite(header.viewportY) ||
        !std::isfinite(header.viewportWidth) ||
        !std::isfinite(header.viewportHeight) ||
        header.viewportWidth <= 0.0f || header.viewportHeight <= 0.0f ||
        header.viewportX < 0.0f || header.viewportY < 0.0f ||
        header.viewportX + header.viewportWidth > header.logicalWidth + 0.5f ||
        header.viewportY + header.viewportHeight > header.logicalHeight + 0.5f ||
        header.pointCount > kMaximumPoints || keyVisualCount < 2 ||
        keyVisualCount > kEndpointCount || segmentCount < 1 ||
        segmentCount > kMaximumTemporalSequenceSegments ||
        keyVisualCount != segmentCount + 1)
    {
        result.error = ValidationError::InvalidHeader;
        return result;
    }
    std::array<TransitionPoint2D, kMaximumPoints> points{};
    std::size_t copied = 0;
    const std::size_t chunkCount = legacySingleSegment ? 4 :
        transport.pointChunks.size();
    for (std::size_t chunkIndex = 0; chunkIndex < chunkCount; ++chunkIndex)
    {
        const auto& chunk = transport.pointChunks[chunkIndex];
        if (chunk.magic != kPointMagic ||
            chunk.schemaVersion != header.schemaVersion ||
            chunk.generation != header.generation ||
            chunk.chunkIndex != chunkIndex ||
            chunk.count > kPointsPerChunk ||
            copied + chunk.count > header.pointCount)
        {
            result.error = ValidationError::GenerationMismatch;
            return result;
        }
        for (std::size_t index = 0; index < chunk.count; ++index)
        {
            const TransitionPoint2D point{chunk.points[index].x,
                chunk.points[index].y};
            if (!Finite(point))
            {
                result.error = ValidationError::InvalidPoint;
                return result;
            }
            points[copied++] = point;
        }
    }
    if (copied != header.pointCount)
    {
        result.error = ValidationError::InvalidPoint;
        return result;
    }

    auto decodeEndpoint = [&](std::size_t endpointIndex,
        TransitionGeometryInput& output) -> bool
    {
        const auto& endpoint = transport.endpoints[endpointIndex];
        if (endpoint.magic != kEndpointMagic ||
            endpoint.schemaVersion != header.schemaVersion ||
            endpoint.generation != header.generation ||
            endpoint.endpointIndex != endpointIndex || endpoint.valid != 1 ||
            endpoint.elementCount > kMaximumElements ||
            !ValidRange(endpoint.curveOffset, endpoint.curveCount,
                header.pointCount)) return false;
        const bool legacySemantic = header.schemaVersion <= 3;
        const bool knownLegacyKind = endpoint.kind >=
                static_cast<std::int32_t>(VisualEndpointKind::Bar) &&
            endpoint.kind <= static_cast<std::int32_t>(VisualEndpointKind::Region);
        const bool knownV4Kind = knownLegacyKind ||
            endpoint.kind == static_cast<std::int32_t>(VisualEndpointKind::BoxPlot) ||
            endpoint.kind == static_cast<std::int32_t>(VisualEndpointKind::Heatmap) ||
            endpoint.kind == static_cast<std::int32_t>(VisualEndpointKind::NormalDistribution) ||
            endpoint.kind == static_cast<std::int32_t>(VisualEndpointKind::Rose);
        if ((legacySemantic && !knownLegacyKind) ||
            (!legacySemantic && !knownV4Kind)) return false;
        output.capabilities.kind = static_cast<VisualEndpointKind>(endpoint.kind);
        output.capabilities.representations =
            static_cast<VisualRepresentation>(endpoint.representations);
        output.capabilities.topology =
            static_cast<VisualTopology>(endpoint.topology & 0xffu);
        output.capabilities.structuralTraits = legacySemantic
            ? DescribeVisualEndpoint(output.capabilities.kind,
                endpoint.elementCount).structuralTraits
            : static_cast<VisualStructuralTrait>((endpoint.topology >> 8) & 0xffu);
        if (!legacySemantic)
        {
            output.capabilities.structurePrimary =
                (endpoint.topology >> 16) & 0xffu;
            output.capabilities.structureSecondary =
                (endpoint.topology >> 24) & 0xffu;
        }
        output.capabilities.elementCount = endpoint.elementCount;
        output.capabilities.renderable = true;
        if (endpoint.representations == 0 ||
            (endpoint.representations & ~0x07u) != 0 ||
            (endpoint.topology & 0xffu & ~0x1fu) != 0 ||
            (!legacySemantic &&
                (((endpoint.topology >> 8) & 0xffu) & ~0x3fu) != 0) ||
            (legacySemantic && (endpoint.topology & ~0x1fu) != 0)) return false;
        output.elements.reserve(endpoint.elementCount);
        for (std::size_t index = 0; index < endpoint.elementCount; ++index)
        {
            const auto& record = endpoint.elements[index];
            if (!ValidRange(record.boundaryOffset, record.boundaryCount,
                    header.pointCount)) return false;
            TransitionElementGeometry element;
            element.anchor = {record.anchorX, record.anchorY};
            element.color = record.color;
            element.boundary.assign(points.begin() + record.boundaryOffset,
                points.begin() + record.boundaryOffset + record.boundaryCount);
            output.elements.push_back(std::move(element));
        }
        output.curve.assign(points.begin() + endpoint.curveOffset,
            points.begin() + endpoint.curveOffset + endpoint.curveCount);
        return output.IsValid();
    };
    for (std::size_t index = 0; index < keyVisualCount; ++index)
    {
        if (!decodeEndpoint(index, result.endpoints[index]))
        {
            result.error = ValidationError::InvalidEndpoint;
            return result;
        }
    }
    result.header = header;
    result.keyVisualCount = keyVisualCount;
    result.segmentCount = segmentCount;
    for (std::size_t index = 0; index < result.segmentCount; ++index)
    {
        SegmentRecord record = header.segments[index];
        if (legacySingleSegment)
        {
            record.mode = header.mode;
            record.easing = header.easing;
            record.strategySelection = header.strategySelection;
            record.appearanceMode = header.appearanceMode;
            record.quality = header.quality;
            record.sourceEndpointIndex = 0;
            record.targetEndpointIndex = 1;
            record.duration = 1.0;
            record.fluidity = header.fluidity;
            record.splitMergeEventProgress =
                header.splitMergeEventProgress;
        }
        if (record.sourceEndpointIndex != index ||
            record.targetEndpointIndex != index + 1 ||
            !std::isfinite(record.duration) || record.duration <= 0.0 ||
            record.mode < 0 || record.mode > static_cast<int>(TransitionMode::FunctionChartTransition) ||
            record.easing < 0 || record.easing > static_cast<int>(Animation::AnimationCurve::EaseInOut) ||
            record.strategySelection < 0 || record.strategySelection > static_cast<int>(TransitionStrategySelection::Crossfade) ||
            record.appearanceMode < 0 || record.appearanceMode > static_cast<int>(TransitionAppearanceMode::Liquid) ||
            record.quality < 0 || record.quality > static_cast<int>(LiquidQuality::High))
        {
            result.error = ValidationError::InvalidTransition;
            return result;
        }
        auto& transition = result.transitions[index];
        transition.mode = static_cast<TransitionMode>(record.mode);
        transition.easing = static_cast<Animation::AnimationCurve>(record.easing);
        transition.strategySelection = static_cast<TransitionStrategySelection>(record.strategySelection);
        transition.appearance.mode = static_cast<TransitionAppearanceMode>(record.appearanceMode);
        transition.appearance.quality = static_cast<LiquidQuality>(record.quality);
        transition.appearance.fluidity = record.fluidity;
        transition.appearance.splitMergeEventProgress = record.splitMergeEventProgress;
        if (!legacyWithoutMotion)
        {
            const auto& motion = header.motion[index];
            transition.motion.profile = static_cast<MotionProfile>(motion.profile);
            transition.motion.stagger = motion.stagger;
            transition.motion.travelArc = motion.travelArc;
            transition.motion.settle = motion.settle;
        }
        transition.previewDurationSeconds = record.duration;
        result.durations[index] = record.duration;
        if (!ValidateTransitionAppearanceSettings(transition.appearance) ||
            !ValidateTransitionMotionSettings(transition.motion))
        {
            result.error = ValidationError::InvalidTransition;
            return result;
        }
        const auto plan = ResolveUniversalVisualTransition(
            result.endpoints[index].capabilities,
            result.endpoints[index + 1].capabilities);
        if (!plan.IsValid() || !ResolveTransitionStrategy(plan,
                transition.strategySelection))
        {
            result.error = ValidationError::InvalidTransition;
            return result;
        }
    }
    result.source = result.endpoints[0];
    result.target = result.endpoints[1];
    result.transition = result.transitions[0];
    result.error = ValidationError::None;
    return result;
}
}
