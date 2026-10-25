#include "Workflow/GeneratedVisualFormalTransport.h"
#include "Workflow/LiquidTransitionAppearance.h"
#include "Workflow/TemporalEvaluationContext.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
void Require(bool value, const char* message)
{
    if (!value)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}

bool Near(double a, double b, double epsilon = 1.0e-4)
{
    return std::abs(a - b) <= epsilon;
}

Workflow::TransitionGeometryInput Bars(std::size_t count)
{
    Workflow::TransitionGeometryInput input;
    input.capabilities = Workflow::DescribeVisualEndpoint(
        Workflow::VisualEndpointKind::Bar, count);
    for (std::size_t index = 0; index < count; ++index)
    {
        const double x = (index + .5) / count;
        const double half = .35 / count;
        const double y = .2 + .5 * index / (std::max<std::size_t>)(1, count - 1);
        input.elements.push_back({{{x - half, .9}, {x - half, y},
            {x + half, y}, {x + half, .9}}, {x, y},
            0x00205080u + static_cast<std::uint32_t>(index)});
    }
    return input;
}

Workflow::TransitionGeometryInput Pie(std::size_t count)
{
    Workflow::TransitionGeometryInput input;
    input.capabilities = Workflow::DescribeVisualEndpoint(
        Workflow::VisualEndpointKind::Pie, count);
    constexpr double pi = 3.14159265358979323846;
    for (std::size_t index = 0; index < count; ++index)
    {
        const double a0 = 2 * pi * index / count;
        const double a1 = 2 * pi * (index + 1) / count;
        input.elements.push_back({{{.5, .5},
            {.5 + .42 * std::cos(a0), .5 + .42 * std::sin(a0)},
            {.5 + .42 * std::cos(a1), .5 + .42 * std::sin(a1)}},
            {.5 + .28 * std::cos((a0 + a1) * .5),
                .5 + .28 * std::sin((a0 + a1) * .5)},
            0x00805020u + static_cast<std::uint32_t>(index)});
    }
    return input;
}

Workflow::TransitionGeometryInput FunctionCurve(std::size_t count)
{
    Workflow::TransitionGeometryInput input;
    input.capabilities = Workflow::DescribeVisualEndpoint(
        Workflow::VisualEndpointKind::Function, 1);
    for (std::size_t index = 0; index < count; ++index)
    {
        const double x = count > 1 ? static_cast<double>(index) / (count - 1) : .5;
        input.curve.push_back({x, .5 + .3 * std::sin(x * 6.0)});
    }
    input.elements.push_back({{}, input.curve.front(), 0x003080D0u});
    return input;
}

Workflow::TransitionGeometryInput Line(std::size_t count,
    Workflow::VisualEndpointKind kind = Workflow::VisualEndpointKind::Line)
{
    Workflow::TransitionGeometryInput input;
    input.capabilities = Workflow::DescribeVisualEndpoint(kind, count);
    for (std::size_t index = 0; index < count; ++index)
    {
        const double x = count > 1 ? static_cast<double>(index) / (count - 1) : .5;
        const Workflow::TransitionPoint2D point{x, .2 + .6 * x};
        input.elements.push_back({{}, point,
            0x004080C0u + static_cast<std::uint32_t>(index)});
        if (kind == Workflow::VisualEndpointKind::Line)
            input.curve.push_back(point);
    }
    return input;
}

void RequireSameFrame(const Workflow::CrossVisualTransitionFrame& expected,
    const Workflow::CrossVisualTransitionFrame& actual)
{
    Require(expected.valid && actual.valid, "both transition frames valid");
    Require(expected.strategy == actual.strategy, "strategy preserved");
    Require(expected.appearance == actual.appearance, "appearance preserved");
    Require(expected.elements.size() == actual.elements.size(),
        "element count preserved");
    for (std::size_t index = 0; index < expected.elements.size(); ++index)
    {
        const auto& a = expected.elements[index];
        const auto& b = actual.elements[index];
        Require(a.closed == b.closed && a.color == b.color &&
            Near(a.opacity, b.opacity), "element presentation preserved");
        Require(a.points.size() == b.points.size(), "point count preserved");
        for (std::size_t point = 0; point < a.points.size(); ++point)
        {
            if (!Near(a.points[point].x, b.points[point].x) ||
                !Near(a.points[point].y, b.points[point].y))
            {
                std::cerr << "geometry mismatch element=" << index <<
                    " point=" << point << " expected=(" <<
                    a.points[point].x << ',' << a.points[point].y <<
                    ") actual=(" << b.points[point].x << ',' <<
                    b.points[point].y << ")\n";
                Require(false, "point geometry preserved");
            }
        }
    }
}
}

int main()
{
    using namespace Workflow;
    using namespace Workflow::GeneratedVisualFormalTransport;
    Require(sizeof(Header) <= kHostDataPayloadLimit &&
        sizeof(Endpoint) <= kHostDataPayloadLimit &&
        sizeof(PointChunk) <= kHostDataPayloadLimit,
        "all generated descriptors obey Host payload limit");

    const auto source = Bars(4);
    const auto target = Pie(6);
    TransitionNodeState state;
    state.mode = TransitionMode::ChartTransition;
    state.easing = Animation::AnimationCurve::EaseInOut;
    state.strategySelection = TransitionStrategySelection::Automatic;
    state.motion.profile = MotionProfile::Expressive;
    state.motion.stagger = .35;
    state.motion.travelArc = .2;
    state.motion.settle = .12;
    TransportSet transport;
    Require(Encode(source, target, state, 640, 360, 11, transport) ==
        ValidationError::None, "Bar to Pie transport encodes");
    const auto decoded = Decode(transport);
    Require(decoded.IsAvailable(), "transport decodes");
    auto legacy = transport;
    legacy.header.schemaVersion = 1;
    legacy.header.keyVisualCount = 0;
    legacy.header.segmentCount = 0;
    for (std::size_t index = 0; index < 2; ++index)
    {
        legacy.endpoints[index].schemaVersion = 1;
        legacy.endpoints[index].topology &= 0xffu;
    }
    for (std::size_t index = 0; index < 4; ++index)
        legacy.pointChunks[index].schemaVersion = 1;
    Require(Decode(legacy).IsAvailable(),
        "PR #66 single-transition schema remains readable");
    auto legacySequence = transport;
    legacySequence.header.schemaVersion = 2;
    for (std::size_t index = 0; index < 2; ++index)
    {
        legacySequence.endpoints[index].schemaVersion = 2;
        legacySequence.endpoints[index].topology &= 0xffu;
    }
    for (auto& chunk : legacySequence.pointChunks)
        chunk.schemaVersion = 2;
    const auto legacySequenceDecoded = Decode(legacySequence);
    Require(legacySequenceDecoded.IsAvailable() &&
            legacySequenceDecoded.transition.motion ==
                TransitionMotionSettings{},
        "PR #67 schema defaults missing motion metadata safely");
    auto legacyV3 = transport;
    legacyV3.header.schemaVersion = 3;
    for (auto& endpoint : legacyV3.endpoints)
    {
        endpoint.schemaVersion = 3;
        endpoint.topology &= 0xffu;
    }
    for (auto& chunk : legacyV3.pointChunks) chunk.schemaVersion = 3;
    Require(Decode(legacyV3).IsAvailable(),
        "PR #69 v3 transport remains readable without structural-trait bits");
    const std::string encodedHeader = EncodeHostDataHex(transport.header);
    Require(encodedHeader.size() == sizeof(Header) * 2 &&
        HostDataReadbackMatches(encodedHeader, transport.header),
        "Host hex readback is exact");
    std::string malformed = encodedHeader;
    malformed[0] = 'Z';
    Require(!HostDataReadbackMatches(malformed, transport.header),
        "malformed Host data is rejected");
    const auto plan = ResolveUniversalVisualTransition(source.capabilities,
        target.capabilities);
    const auto decodedPlan = ResolveUniversalVisualTransition(
        decoded.source.capabilities, decoded.target.capabilities);
    Require(plan.correspondence.sourceCount ==
            decodedPlan.correspondence.sourceCount &&
        plan.correspondence.targetCount ==
            decodedPlan.correspondence.targetCount &&
        plan.correspondence.edges == decodedPlan.correspondence.edges,
        "Bar 4 to Pie 6 correspondence survives transport");
    Require(decoded.transition.appearance.colorInteraction ==
            state.appearance.colorInteraction &&
            decoded.transition.appearance.colorInteraction.mode ==
                SpatialColorInteractionMode::Blend,
        "Preview and Formal reconstruction share the bounded default color-interaction policy");
    Require(BuildCenterBalancedGroupSizes(4, 6) ==
        std::vector<std::size_t>({1, 2, 2, 1}),
        "Bar 4 to Pie 6 uses deterministic 1,2,2,1 branches");

    for (double progress : {0.0, .25, .5, .75, 1.0})
    {
        const double eased = Animation::Evaluate(state.easing,
            static_cast<float>(progress));
        RequireSameFrame(EvaluatePresentedTransition(plan, source, target,
            eased, state.strategySelection, state.appearance, state.motion),
            EvaluatePresentedTransition(decodedPlan, decoded.source,
                decoded.target, eased, decoded.transition.strategySelection,
                decoded.transition.appearance, decoded.transition.motion));
    }

    state.appearance.mode = TransitionAppearanceMode::Liquid;
    state.appearance.fluidity = .7;
    state.appearance.quality = LiquidQuality::Medium;
    Require(Encode(source, target, state, 640, 360, 12, transport) ==
        ValidationError::None, "Liquid transport encodes");
    const auto liquid = Decode(transport);
    Require(liquid.IsAvailable(), "Liquid transport decodes");
    RequireSameFrame(EvaluatePresentedTransition(plan, source, target, .5,
        state.strategySelection, state.appearance, state.motion),
        EvaluatePresentedTransition(decodedPlan, liquid.source, liquid.target,
            .5, liquid.transition.strategySelection,
            liquid.transition.appearance, liquid.transition.motion));

    transport.header.generation++;
    Require(Decode(transport).error == ValidationError::GenerationMismatch,
        "mixed generations fail closed");
    Require(Decode(MakeUnavailable(21)).error == ValidationError::Unavailable,
        "unavailable transport preserves legacy fallback");

    auto excessive = Bars(kMaximumElements + 1);
    Require(Encode(excessive, target, state, 640, 360, 13, transport) ==
        ValidationError::TooManyElements, "excessive elements fail closed");
    auto excessivePoints = FunctionCurve(kMaximumPoints + 1);
    Require(Encode(excessivePoints, target, state, 640, 360, 15,
            transport) == ValidationError::TooManyPoints,
        "excessive point topology fails closed");

    auto function = FunctionCurve(120);
    state.mode = TransitionMode::FunctionChartTransition;
    state.appearance.mode = TransitionAppearanceMode::Standard;
    Require(Encode(function, source, state, 640, 360, 16, transport) ==
        ValidationError::None && Decode(transport).IsAvailable() &&
        Decode(transport).source.capabilities.kind ==
            VisualEndpointKind::Function &&
        Decode(transport).target.capabilities.kind ==
            VisualEndpointKind::Bar,
        "Function to Chart endpoint transport is supported");
    auto distribution = FunctionCurve(120);
    distribution.capabilities = DescribeVisualEndpoint(
        VisualEndpointKind::NormalDistribution, 1);
    auto boxPlot = Bars(4);
    boxPlot.capabilities = DescribeVisualEndpoint(
        VisualEndpointKind::BoxPlot, boxPlot.elements.size());
    auto heatmap = Bars(6);
    heatmap.capabilities = DescribeVisualEndpoint(
        VisualEndpointKind::Heatmap, heatmap.elements.size());
    heatmap.capabilities.structurePrimary = 2;
    heatmap.capabilities.structureSecondary = 3;
    auto rose = Bars(5);
    rose.capabilities = DescribeVisualEndpoint(
        VisualEndpointKind::Rose, rose.elements.size());
    state.mode = TransitionMode::ChartTransition;
    for (const auto& semantic : {distribution, boxPlot, heatmap, rose})
    {
        Require(Encode(semantic, source, state, 640, 360, 17, transport) ==
                ValidationError::None,
            "v4 semantic endpoint encodes within bounded schema");
        const auto semanticDecoded = Decode(transport);
        Require(semanticDecoded.IsAvailable() &&
                semanticDecoded.source.capabilities.kind ==
                    semantic.capabilities.kind &&
                semanticDecoded.source.capabilities.structuralTraits ==
                    semantic.capabilities.structuralTraits &&
                semanticDecoded.source.capabilities.structurePrimary ==
                    semantic.capabilities.structurePrimary &&
                semanticDecoded.source.capabilities.structureSecondary ==
                    semantic.capabilities.structureSecondary,
            "v4 semantic identity and structural traits survive Formal reconstruction");
    }
    auto invalid = source;
    invalid.elements[0].anchor.x = std::numeric_limits<double>::infinity();
    const auto invalidError = Encode(invalid, target, state, 640, 360, 14,
        transport);
    Require(invalidError == ValidationError::InvalidPoint ||
        invalidError == ValidationError::InvalidEndpoint,
        "non-finite geometry fails closed");

    const auto forward = TemporalEvaluationContext::FromHostRange(25, 0, 100);
    const auto reverse = TemporalEvaluationContext::FromHostRange(75, 100, 0);
    Require(forward && reverse && Near(forward->normalizedProgress, .25) &&
        Near(reverse->normalizedProgress, .25),
        "forward and reverse Host ranges share normalized time");

    state.mode = TransitionMode::ChartTransition;
    std::vector<TransitionGeometryInput> keys{source, target, source, target};
    std::vector<TransitionNodeState> transitions(3, state);
    transitions[0].easing = Animation::AnimationCurve::EaseIn;
    transitions[1].easing = Animation::AnimationCurve::EaseOut;
    transitions[2].appearance.mode = TransitionAppearanceMode::Liquid;
    const std::vector<double> durations{2.0, 3.0, 1.0};
    TransportSet sequenceTransport;
    Require(EncodeSequence(keys, transitions, durations, 600, 400, 19,
        sequenceTransport) == ValidationError::None,
        "bounded four-key sequence encodes");
    const auto sequenceDecoded = Decode(sequenceTransport);
    Require(sequenceDecoded.IsAvailable() &&
        sequenceDecoded.keyVisualCount == 4 &&
        sequenceDecoded.segmentCount == 3 &&
        Near(sequenceDecoded.durations[0], 2.0) &&
        Near(sequenceDecoded.durations[1], 3.0) &&
        sequenceDecoded.transitions[2].appearance.mode ==
            TransitionAppearanceMode::Liquid &&
        sequenceDecoded.transitions[0].motion == transitions[0].motion,
        "per-segment duration/easing/appearance/motion round-trip");
    Require(sizeof(Header) <= kHostDataPayloadLimit &&
        sizeof(Endpoint) <= kHostDataPayloadLimit &&
        sizeof(PointChunk) <= kHostDataPayloadLimit,
        "every expanded sequence descriptor remains <=1024 bytes");

    auto encodeHero = [&](std::vector<TransitionGeometryInput> endpoints,
        const char* message)
    {
        std::vector<TransitionNodeState> heroTransitions(
            endpoints.size() - 1, state);
        std::vector<double> heroDurations(endpoints.size() - 1, 1.0);
        TransportSet hero;
        Require(EncodeSequence(endpoints, heroTransitions, heroDurations,
            640, 360, 30 + endpoints.size(), hero) == ValidationError::None &&
            Decode(hero).IsAvailable(), message);
    };
    encodeHero({Bars(4), Pie(6), Line(5)},
        "Bar-Pie-Line Formal hero is bounded");
    encodeHero({Bars(4), Pie(6), Line(5,
        VisualEndpointKind::Scatter)},
        "Bar-Pie-Scatter Formal hero is bounded");
    encodeHero({FunctionCurve(192), FunctionCurve(192), FunctionCurve(192)},
        "Function A-B-C Formal hero is bounded");
    encodeHero({Line(8), FunctionCurve(192), Bars(6)},
        "Line-Function-Chart Formal hero is bounded");

    std::cout << "GeneratedVisualFormalTransportTests PASS\n";
}
