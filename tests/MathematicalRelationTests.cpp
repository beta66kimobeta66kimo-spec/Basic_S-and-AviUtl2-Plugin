#include "MathematicalRelation.h"
#include "MathematicalRelationAnalysis.h"
#include "MathematicalRelationSampling.h"
#include "PiecewiseFunction.h"
#include "Workflow/FittingWorkflowAdapter.h"

#include <cassert>
#include <cmath>

namespace
{
bool Near(double actual, double expected, double tolerance = 1.0e-6)
{
    return std::abs(actual - expected) <= tolerance;
}

FunctionSampling::FunctionSamplingRequest Request(double low = -2.0,
    double high = 2.0)
{
    FunctionSampling::FunctionSamplingRequest request;
    request.xMin = low;
    request.xMax = high;
    request.initialSampleCount = 65;
    request.maxSamples = 1024;
    return request;
}
}

int main()
{
    using namespace Mathematics;
    using Variable = FunctionExpression::VariableIdentifier;

    const auto legacy = ParseMathematicalRelation(L"x^2");
    assert(legacy.valid && legacy.relation.legacyExpressionShorthand);
    assert(legacy.relation.kind == RelationKind::Explicit);
    assert(legacy.relation.explicitProjection == ExplicitProjectionKind::YFromX);
    assert(Near(EvaluateExplicitRelation(legacy.relation, 3.0).value, 9.0));

    const auto explicitY = ParseMathematicalRelation(L"y = sin(x)");
    const auto polynomialSyntax = ParseMathematicalRelation(
        L"y=x^2+3x+1");
    const auto explicitX = ParseMathematicalRelation(L"x = y^2");
    const auto implicit = ParseMathematicalRelation(L"x^2+y^2=1");
    assert(explicitY.valid && explicitY.relation.kind == RelationKind::Explicit);
    assert(polynomialSyntax.valid && Near(EvaluateExplicitRelation(
        polynomialSyntax.relation, 2.0).value, 11.0));
    assert(explicitX.valid && explicitX.relation.explicitProjection ==
        ExplicitProjectionKind::XFromY);
    assert(implicit.valid && implicit.relation.kind == RelationKind::Implicit);
    const auto yFromXContext = ResolveRelationProjectionContext(
        explicitY.relation);
    assert(yFromXContext.kind == RelationProjectionKind::ExplicitYFromX &&
        yFromXContext.independentVariable == Variable::X &&
        yFromXContext.dependentVariable == Variable::Y);
    const auto xFromYContext = ResolveRelationProjectionContext(
        explicitX.relation);
    assert(xFromYContext.kind == RelationProjectionKind::ExplicitXFromY &&
        xFromYContext.independentVariable == Variable::Y &&
        xFromYContext.dependentVariable == Variable::X &&
        xFromYContext.axisMapping == RelationAxisMapping::IndependentToCartesianY);
    assert(ResolveRelationProjectionContext(implicit.relation).kind ==
        RelationProjectionKind::UnsupportedImplicit);
    FunctionExpression::VariableBindings bindings;
    bindings.Set(Variable::X, 0.0);
    bindings.Set(Variable::Y, 1.0);
    assert(Near(EvaluateResidual(implicit.relation, bindings).value, 0.0));
    assert(!ParseMathematicalRelation(L"x=y=z").valid);
    assert(!ParseMathematicalRelation(L"y=1e9999").valid);

    const auto concurrent = ParseMathematicalRelation(L"y=x; y=-x");
    assert(concurrent.valid &&
        concurrent.relation.kind == RelationKind::MultiBranch &&
        concurrent.relation.branchSemantics == BranchSemantics::Concurrent);
    const auto concurrentSample = SampleMathematicalRelation(
        concurrent.relation, Request());
    assert(concurrentSample.IsReady());
    assert(concurrentSample.sample.geometry.segments.size() == 2);
    const auto concurrentAnalysis = AnalyzeRelationPoint(concurrent.relation,
        1.0, -2.0, 2.0);
    assert(concurrentAnalysis.branchValues.size() == 2 &&
        concurrentAnalysis.functionValue.kind == ExtendedRealKind::Indeterminate);

    const auto variables = FunctionExpression::ParseExpression(L"x+y+z+t");
    assert(variables.valid);
    const auto used = FunctionExpression::CollectVariables(variables.ast);
    assert(used.size() == 4);
    FunctionExpression::VariableBindings all;
    all.Set(Variable::X, 1.0);
    all.Set(Variable::Y, 2.0);
    all.Set(Variable::Z, 3.0);
    all.Set(Variable::T, 4.0);
    assert(Near(FunctionExpression::EvaluateExpression(variables.ast, all).value,
        10.0));
    FunctionExpression::VariableBindings missing;
    missing.Set(Variable::X, 1.0);
    assert(!FunctionExpression::EvaluateExpression(variables.ast, missing).valid);

    MathematicalDomain domain;
    domain.includedIntervals.push_back({true, -1.0, false, true, 1.0, true});
    domain.exclusions.push_back({DomainExclusionKind::Point, 0.0, {}});
    assert(domain.Classify(-1.0) == DomainMembership::OutsideDeclaredDomain);
    assert(domain.Classify(1.0) == DomainMembership::Included);
    assert(domain.Classify(0.0) == DomainMembership::ExplicitlyExcluded);
    auto bounded = ParseMathematicalRelation(L"y=x^2");
    bounded.relation.domain = domain;
    const auto boundedSample = SampleMathematicalRelation(bounded.relation,
        Request(-2.0, 2.0));
    assert(boundedSample.IsReady());
    assert(!boundedSample.specialPoints.empty());
    assert(boundedSample.sample.geometry.segments.size() >= 2);
    assert(EvaluateExplicitRelation(bounded.relation, 2.0).status ==
        RelationEvaluationStatus::OutsideDomain);
    auto undefinedInside = ParseMathematicalRelation(L"y=1/x");
    assert(EvaluateExplicitRelation(undefinedInside.relation, 0.0).status ==
        RelationEvaluationStatus::Undefined);

    PiecewiseFunctionDefinition piecewise;
    PiecewiseBranch left;
    left.expression = L"y=-1";
    left.domain = {true, -2.0, true, true, 0.0, false};
    PiecewiseBranch right;
    right.expression = L"y=1";
    right.domain = {true, 0.0, true, true, 2.0, true};
    piecewise.branches = {left, right};
    FunctionOutputRange outputRange;
    const auto piecewiseRelation = BuildPiecewiseMathematicalRelation(
        piecewise, outputRange);
    assert(piecewiseRelation.valid);
    assert(ResolveRelationProjectionContext(piecewiseRelation.relation).kind ==
        RelationProjectionKind::PiecewiseYFromX);
    assert(Near(EvaluateExplicitRelation(piecewiseRelation.relation, -0.5).value,
        -1.0));
    assert(Near(EvaluateExplicitRelation(piecewiseRelation.relation, 0.0).value,
        1.0));
    const auto jump = AnalyzeRelationPoint(piecewiseRelation.relation, 0.0,
        -2.0, 2.0);
    assert(jump.continuity == ContinuityClassification::Jump);
    const auto piecewiseIntegral = IntegrateMathematicalRelation(
        piecewiseRelation.relation, -2.0, 2.0);
    assert(piecewiseIntegral.kind == IntegralResultKind::Finite);
    assert(Near(piecewiseIntegral.value, 0.0));
    auto gappedDefinition = piecewise;
    gappedDefinition.branches[0].domain.upperBound = -0.25;
    gappedDefinition.branches[1].domain.lowerBound = 0.25;
    const auto gapped = BuildPiecewiseMathematicalRelation(
        gappedDefinition, outputRange);
    assert(gapped.valid);
    assert(EvaluateExplicitRelation(gapped.relation, 0.0).status ==
        RelationEvaluationStatus::OutsideDomain);
    assert(IntegrateMathematicalRelation(gapped.relation, -1.0, 1.0).kind ==
        IntegralResultKind::DoesNotExist);
    auto overlappingDefinition = piecewise;
    overlappingDefinition.branches[0].domain.upperInclusive = true;
    assert(!BuildPiecewiseMathematicalRelation(overlappingDefinition,
        outputRange).valid);
    const auto piecewiseSample = SampleMathematicalRelation(
        piecewiseRelation.relation, Request());
    bool sawOpen = false, sawClosed = false;
    for (const auto& point : piecewiseSample.specialPoints)
    {
        sawOpen = sawOpen || point.presentation ==
            SpecialPointPresentation::Open;
        sawClosed = sawClosed || point.presentation ==
            SpecialPointPresentation::Closed;
    }
    assert(sawOpen && sawClosed);

    const auto parametric = ParseMathematicalRelation(
        L"x=cos(t); y=sin(t)");
    assert(parametric.valid && parametric.relation.kind == RelationKind::Parametric);
    const auto parametricSample = SampleMathematicalRelation(parametric.relation,
        Request(0.0, 6.283185307179586));
    assert(parametricSample.IsReady());
    assert(parametricSample.sample.geometry.segments.size() == 1);
    const auto parametricContext = ResolveRelationProjectionContext(
        parametric.relation);
    assert(parametricContext.kind == RelationProjectionKind::Parametric2D &&
        parametricContext.independentVariable == Variable::T &&
        parametricContext.parameterVariable == Variable::T);
    const auto parametricAnalysis = AnalyzeRelationPoint(parametric.relation,
        0.0, 0.0, 6.283185307179586);
    assert(parametricAnalysis.pointDefined);
    assert(Near(parametricAnalysis.pointX, 1.0, 1.0e-8));
    assert(Near(parametricAnalysis.pointY, 0.0, 1.0e-8));
    assert(parametricAnalysis.parametricDx.kind == DerivativeKind::Finite);
    assert(parametricAnalysis.parametricDy.kind == DerivativeKind::Finite);
    assert(parametricAnalysis.tangent.kind == TangentKind::Vertical);
    const auto parametricQuarter = AnalyzeRelationPoint(parametric.relation,
        1.5707963267948966, 0.0, 6.283185307179586);
    assert(parametricQuarter.tangent.kind == TangentKind::Horizontal);
    assert(IntegrateMathematicalRelation(parametric.relation, 0.0, 1.0).kind ==
        IntegralResultKind::Unsupported);

    const auto continuous = AnalyzeRelationPoint(legacy.relation, 2.0,
        -10.0, 10.0);
    assert(continuous.continuity == ContinuityClassification::Continuous);
    assert(continuous.derivative.kind == DerivativeKind::Finite);
    assert(Near(continuous.derivative.value, 4.0, 1.0e-3));
    assert(continuous.tangent.kind == TangentKind::Ordinary);
    assert(Near(continuous.tangent.directionX, 1.0) &&
        Near(continuous.tangent.directionY, 4.0, 1.0e-3));
    const auto endpoint = AnalyzeRelationPoint(legacy.relation, -10.0,
        -10.0, 10.0);
    assert(endpoint.continuity == ContinuityClassification::Continuous);
    assert(endpoint.tangent.kind == TangentKind::OneSided);
    auto removableRelation = ParseMathematicalRelation(L"y=x^2");
    removableRelation.relation.domain.exclusions.push_back(
        {DomainExclusionKind::Point, 0.0, {}});
    const auto removable = AnalyzeRelationPoint(removableRelation.relation,
        0.0, -1.0, 1.0);
    assert(removable.domainMembership == DomainMembership::ExplicitlyExcluded);
    assert(removable.continuity == ContinuityClassification::Removable);
    auto removableQuotient = ParseMathematicalRelation(
        L"y=(x^2-1)/(x-1)");
    removableQuotient.relation.domain.exclusions.push_back(
        {DomainExclusionKind::Point, 1.0, {}});
    const auto quotientHole = AnalyzeRelationPoint(
        removableQuotient.relation, 1.0, -2.0, 2.0);
    assert(quotientHole.domainMembership ==
        DomainMembership::ExplicitlyExcluded);
    assert(quotientHole.continuity == ContinuityClassification::Removable);
    assert(quotientHole.leftLimit.kind == ExtendedRealKind::Finite &&
        quotientHole.rightLimit.kind == ExtendedRealKind::Finite &&
        Near(quotientHole.leftLimit.value, 2.0, 1.0e-4) &&
        Near(quotientHole.rightLimit.value, 2.0, 1.0e-4));
    const auto singular = ParseMathematicalRelation(L"y=1/x");
    const auto infinite = AnalyzeRelationPoint(singular.relation, 0.0,
        -1.0, 1.0);
    assert(infinite.continuity == ContinuityClassification::Infinite);
    assert(infinite.functionValue.kind == ExtendedRealKind::Undefined);
    assert(infinite.leftLimit.kind == ExtendedRealKind::NegativeInfinity);
    assert(infinite.rightLimit.kind == ExtendedRealKind::PositiveInfinity);
    assert(infinite.derivative.kind == DerivativeKind::Undefined);
    assert(infinite.tangent.kind == TangentKind::None);
    const auto wideDomainInfinite = AnalyzeRelationPoint(singular.relation, 0.0,
        -10.0, 10.0);
    assert(wideDomainInfinite.leftLimit.kind ==
        ExtendedRealKind::NegativeInfinity);
    assert(wideDomainInfinite.rightLimit.kind ==
        ExtendedRealKind::PositiveInfinity);
    assert(wideDomainInfinite.continuity ==
        ContinuityClassification::Infinite);
    assert(wideDomainInfinite.derivative.kind == DerivativeKind::Undefined);
    const auto singularSample = SampleMathematicalRelation(singular.relation,
        Request(-1.0, 1.0));
    assert(singularSample.IsReady());
    auto assertNoCrossingSegment = [](const auto& sample)
    {
        for (const auto& segment : sample.sample.geometry.segments)
        {
            bool negative = false, positive = false;
            for (const auto& point : segment.points)
            {
                negative = negative || point.x < 0.0;
                positive = positive || point.x > 0.0;
            }
            assert(!(negative && positive));
        }
    };
    assertNoCrossingSegment(singularSample);
    auto offsetSingularityRequest = Request(-1.0, 1.0);
    offsetSingularityRequest.initialSampleCount = 64;
    const auto offsetSingularSample = SampleMathematicalRelation(
        singular.relation, offsetSingularityRequest);
    assert(offsetSingularSample.IsReady());
    assertNoCrossingSegment(offsetSingularSample);

    const auto reversed = AnalyzeRelationPoint(explicitX.relation, 2.0,
        -4.0, 4.0);
    assert(reversed.pointDefined && Near(reversed.pointX, 4.0) &&
        Near(reversed.pointY, 2.0));
    assert(reversed.derivative.kind == DerivativeKind::Finite &&
        Near(reversed.derivative.value, 4.0, 1.0e-3));
    assert(reversed.secondDerivative.kind == DerivativeKind::Finite &&
        Near(reversed.secondDerivative.value, 2.0, 1.0e-3));
    assert(Near(reversed.tangent.directionX, 4.0, 1.0e-3) &&
        Near(reversed.tangent.directionY, 1.0));
    const auto reversedVertex = AnalyzeRelationPoint(explicitX.relation, 0.0,
        -4.0, 4.0);
    assert(reversedVertex.tangent.kind == TangentKind::Vertical);
    const auto reversedIntegral = IntegrateMathematicalRelation(
        explicitX.relation, 0.0, 3.0);
    assert(reversedIntegral.kind == IntegralResultKind::Finite &&
        Near(reversedIntegral.value, 9.0, 1.0e-6));
    const auto integral = IntegrateMathematicalRelation(legacy.relation, 0.0, 3.0);
    assert(integral.kind == IntegralResultKind::Finite);
    assert(Near(integral.value, 9.0, 1.0e-6));
    const auto reverseIntegral = IntegrateMathematicalRelation(
        legacy.relation, 3.0, 0.0);
    assert(Near(reverseIntegral.value, -9.0, 1.0e-6));
    const auto removableIntegral = IntegrateMathematicalRelation(
        removableRelation.relation, -1.0, 1.0);
    assert(removableIntegral.kind == IntegralResultKind::Finite);
    assert(Near(removableIntegral.value, 2.0 / 3.0, 1.0e-6));
    assert(IntegrateMathematicalRelation(singular.relation, -1.0, 1.0).kind ==
        IntegralResultKind::DoesNotExist);

    const auto serialized = SerializeMathematicalRelation(explicitY.relation);
    const auto restored = DeserializeMathematicalRelation(serialized);
    assert(restored.valid && restored.relation.kind == RelationKind::Explicit);
    const auto boundedSerialized = SerializeMathematicalRelation(
        removableRelation.relation);
    const auto boundedRestored = DeserializeMathematicalRelation(
        boundedSerialized);
    assert(boundedRestored.valid &&
        boundedRestored.relation.domain.exclusions.size() == 1);
    const auto piecewiseSerialized = SerializeMathematicalRelation(
        piecewiseRelation.relation);
    assert(DeserializeMathematicalRelation(piecewiseSerialized).valid);
    assert(!DeserializeMathematicalRelation(L"MR1|broken").valid);
    assert(!DeserializeMathematicalRelation(L"MR9|0|0|0|0#").valid);
    assert(!DeserializeMathematicalRelation(L"MR2|99|0|0|0|0#").valid);

    Workflow::FittingInput fitting;
    fitting.displaySeries.points = {{0.0, 1.0}, {1.0, 3.0}, {2.0, 5.0}};
    fitting.request.model = CurveModelKind::Linear;
    fitting.request.sampleCount = 32;
    const auto fitted = Workflow::EvaluateFitting(fitting);
    const auto fittedRelation = Workflow::ProjectFittedModelToRelation(fitted);
    assert(fittedRelation.status == Workflow::FittedRelationStatus::Ready);
    assert(fittedRelation.relation);
    assert(Near(EvaluateExplicitRelation(*fittedRelation.relation, 3.0).value,
        7.0, 1.0e-5));
    fitting.request.model = CurveModelKind::MovingAverage;
    fitting.request.source = CurveSourceKind::Smoothing;
    fitting.request.movingAverageWindow = 2;
    const auto moving = Workflow::ProjectFittedModelToRelation(
        Workflow::EvaluateFitting(fitting));
    assert(moving.status == Workflow::FittedRelationStatus::NonAlgebraicModel);
    assert(!moving.relation);

    fitting.request.source = CurveSourceKind::DataFit;
    fitting.request.model = CurveModelKind::Polynomial;
    fitting.request.polynomialDegree = 2;
    fitting.displaySeries.points = {{-2.0, 4.0}, {-1.0, 1.0},
        {0.0, 0.0}, {1.0, 1.0}, {2.0, 4.0}};
    const auto polynomialFit = Workflow::ProjectFittedModelToRelation(
        Workflow::EvaluateFitting(fitting));
    assert(polynomialFit.status == Workflow::FittedRelationStatus::Ready);
    assert(polynomialFit.metadata.hasRSquared);
    assert(Near(polynomialFit.metadata.rSquared, 1.0, 1.0e-9));
    assert(Near(EvaluateExplicitRelation(*polynomialFit.relation, 3.0).value,
        9.0, 1.0e-5));
}
