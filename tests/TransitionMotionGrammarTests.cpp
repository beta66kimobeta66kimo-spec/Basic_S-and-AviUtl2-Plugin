#include "Workflow/LiquidTransitionAppearance.h"
#include "Workflow/TransitionMotionGrammar.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
using namespace Workflow;
[[noreturn]] void Fail(const char* message)
{
    std::cerr << message << '\n';
    std::exit(1);
}
void Require(bool value, const char* message) { if (!value) Fail(message); }

TransitionGeometryInput Geometry(VisualEndpointKind kind, std::size_t count)
{
    TransitionGeometryInput result;
    result.capabilities = DescribeVisualEndpoint(kind, count);
    for (std::size_t index = 0; index < count; ++index)
    {
        const double x = count == 1 ? .5 :
            static_cast<double>(index) / static_cast<double>(count - 1);
        const TransitionPoint2D anchor{x, .15 + .65 * x};
        TransitionElementGeometry element;
        element.anchor = anchor;
        element.color = 0x00206080u + static_cast<std::uint32_t>(index);
        if (HasRepresentation(result.capabilities.representations,
                VisualRepresentation::Regions2D))
            element.boundary = {{x - .04, anchor.y - .08},
                {x + .04, anchor.y - .08}, {x + .04, anchor.y + .08},
                {x - .04, anchor.y + .08}};
        result.elements.push_back(element);
        if (HasRepresentation(result.capabilities.representations,
                VisualRepresentation::Curves1D))
            result.curve.push_back(anchor);
    }
    if (result.curve.size() == 1)
        result.curve.push_back({result.curve.front().x + .01,
            result.curve.front().y});
    return result;
}

bool Has(const MotionPlan& plan, MotionPrimitive primitive)
{
    return std::any_of(plan.phases.begin(), plan.phases.end(),
        [primitive](const MotionPhase& phase) {
            return phase.primitive == primitive;
        });
}

void TestHintsAndGenericPlan()
{
    const auto bar = DescribeVisualEndpoint(VisualEndpointKind::Bar, 4);
    const auto pie = DescribeVisualEndpoint(VisualEndpointKind::Pie, 6);
    const auto line = DescribeVisualEndpoint(VisualEndpointKind::Line, 6);
    const auto scatter = DescribeVisualEndpoint(VisualEndpointKind::Scatter, 6);
    Require(HasMotionHint(ResolveVisualMotionHints(bar).flags,
                VisualMotionHint::BaselineAnchored) &&
            HasMotionHint(ResolveVisualMotionHints(pie).flags,
                VisualMotionHint::SharedCenter) &&
            HasMotionHint(ResolveVisualMotionHints(line).flags,
                VisualMotionHint::Directional) &&
            HasMotionHint(ResolveVisualMotionHints(scatter).flags,
                VisualMotionHint::DiscreteElements),
        "typed motion hints describe each visual itself");

    const auto splitTransition = ResolveUniversalVisualTransition(bar, pie);
    const TransitionMotionSettings settings;
    const auto split = ResolveTransitionMotionPlan(splitTransition,
        VisualTransitionStrategy::RegionMorph, settings);
    Require(split.IsValid() && Has(split, MotionPrimitive::Release) &&
            Has(split, MotionPrimitive::Split) &&
            Has(split, MotionPrimitive::Travel) &&
            Has(split, MotionPrimitive::Reassemble) &&
            Has(split, MotionPrimitive::Settle) &&
            split == ResolveTransitionMotionPlan(splitTransition,
                VisualTransitionStrategy::RegionMorph, settings),
        "1:N plan is deterministic and structurally staged");
    for (const auto& phase : split.phases)
        Require(phase.start >= 0.0 && phase.start <= phase.end &&
                phase.end <= 1.0,
            "motion phases remain normalized and may overlap safely");

    const auto mergeTransition = ResolveUniversalVisualTransition(pie, bar);
    Require(Has(ResolveTransitionMotionPlan(mergeTransition,
                VisualTransitionStrategy::RegionMorph, settings),
            MotionPrimitive::Merge),
        "N:1 plan contains a typed Merge phase");
    Require(Has(ResolveTransitionMotionPlan(
                ResolveUniversalVisualTransition(scatter, line),
                VisualTransitionStrategy::Connect, settings),
            MotionPrimitive::Connect) &&
            Has(ResolveTransitionMotionPlan(
                ResolveUniversalVisualTransition(line, scatter),
                VisualTransitionStrategy::Disconnect, settings),
            MotionPrimitive::Disconnect),
        "topology hints resolve Connect and Disconnect phases");
}

void TestStatelessEndpointsAndStagger()
{
    const auto source = Geometry(VisualEndpointKind::Bar, 4);
    const auto target = Geometry(VisualEndpointKind::Pie, 6);
    const auto transition = ResolveUniversalVisualTransition(
        source.capabilities, target.capabilities);
    TransitionMotionSettings settings;
    settings.profile = MotionProfile::Expressive;
    settings.stagger = .8;
    settings.travelArc = .3;
    settings.settle = .15;
    const auto plan = ResolveTransitionMotionPlan(transition,
        VisualTransitionStrategy::RegionMorph, settings);
    const auto at = [&](double t) {
        return EvaluatePresentedTransition(transition, source, target, t,
            TransitionStrategySelection::RegionMorph, {}, settings);
    };
    const auto start = at(0.0);
    const auto end = at(1.0);
    Require(start.valid && end.valid &&
            start.elements.size() == source.elements.size() &&
            end.elements.size() == target.elements.size() + 1 &&
            start.elements.front().points ==
                source.elements.front().boundary &&
            end.elements[target.elements.size() - 1].points ==
                target.elements.back().boundary &&
            end.elements.back().points == target.curve,
        "motion grammar preserves exact source and target endpoints");

    const auto first = at(.63);
    (void)at(.19);
    (void)at(.91);
    const auto repeated = at(.63);
    Require(first.elements == repeated.elements,
        "random and reverse seek order cannot affect stateless evaluation");
    Require(first.valid && first.elements.size() == 6 &&
            first.elements[1].points != first.elements[4].points,
        "stable branch order and stagger create distinct split timing");
    for (const auto& element : first.elements)
        for (const auto point : element.points)
            Require(std::isfinite(point.x) && std::isfinite(point.y) &&
                    std::abs(point.x) < 8.0 && std::abs(point.y) < 8.0,
                "intermediate geometry remains finite and bounded");
    Require(plan.correspondenceCount ==
            transition.correspondence.edges.size(),
        "MotionPlan consumes the existing correspondence authority");
}

void TestStrategyAppearanceAndDirectionalRegression()
{
    const auto line = Geometry(VisualEndpointKind::Line, 5);
    const auto function = Geometry(VisualEndpointKind::Function, 5);
    const auto transition = ResolveUniversalVisualTransition(
        line.capabilities, function.capabilities);
    TransitionMotionSettings direct;
    direct.profile = MotionProfile::Direct;
    direct.stagger = direct.travelArc = direct.settle = 0.0;
    const auto existing = EvaluateCrossVisualTransition(transition, line,
        function, .47, VisualTransitionStrategy::CurveMorph);
    const auto compatible = EvaluatePresentedTransition(transition, line,
        function, .47, TransitionStrategySelection::CurveMorph, {}, direct);
    Require(existing.elements == compatible.elements,
        "Direct profile preserves the successful ordered curve path");

    const auto directional = ResolveTransitionMotionPlan(transition,
        VisualTransitionStrategy::CurveMorph, {});
    Require(directional.IsValid() &&
            !Has(directional, MotionPrimitive::Collapse) &&
            !Has(directional, MotionPrimitive::Expand),
        "Directional-to-directional motion is never forced through center collapse");

    TransitionAppearanceSettings liquid;
    liquid.mode = TransitionAppearanceMode::Liquid;
    const auto crossfade = EvaluatePresentedTransition(transition, line,
        function, .5, TransitionStrategySelection::Crossfade, liquid,
        TransitionMotionSettings{});
    Require(crossfade.valid && !crossfade.appearanceApplied &&
            crossfade.strategy == VisualTransitionStrategy::Crossfade,
        "explicit Crossfade remains Crossfade and unsupported Liquid falls back to Standard");

    TransitionMotionSettings invalid;
    invalid.stagger = 2.0;
    Require(!ResolveTransitionMotionPlan(transition,
                VisualTransitionStrategy::CurveMorph, invalid).IsValid(),
        "invalid motion settings fail closed");
}
}

int main()
{
    TestHintsAndGenericPlan();
    TestStatelessEndpointsAndStagger();
    TestStrategyAppearanceAndDirectionalRegression();
    std::cout << "TransitionMotionGrammarTests PASS\n";
}
