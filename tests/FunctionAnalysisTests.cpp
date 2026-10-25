#include "FunctionAnalysis.h"
#include "AnalysisAnimation.h"
#include "FunctionTransition.h"
#include "Workflow/WorkflowPreviewGeometry.h"

#include <cassert>
#include <cmath>

namespace
{
bool Near(double actual, double expected, double tolerance)
{
    return std::abs(actual - expected) <= tolerance;
}
}

int main()
{
    const auto quadratic = EvaluableFunction::Create(L"x^2", -10.0, 10.0);
    assert(quadratic);
    assert(Near(quadratic->Evaluate(3.0).value, 9.0, 1.0e-12));
    assert(!quadratic->Evaluate(11.0).valid);
    assert(!EvaluableFunction::Create(L"sin(", -1.0, 1.0));
    assert(!EvaluableFunction::Create(L"x", 1.0, 1.0));
    const auto equationQuadratic = EvaluableFunction::Create(
        L"y=x^2", -10.0, 10.0);
    assert(equationQuadratic &&
        Near(equationQuadratic->Evaluate(3.0).value, 9.0, 1.0e-12));
    const auto reversedQuadratic = EvaluableFunction::Create(
        L"x=y^2", -10.0, 10.0);
    assert(reversedQuadratic &&
        Near(reversedQuadratic->Evaluate(3.0).value, 9.0, 1.0e-12));
    assert(!EvaluableFunction::Create(L"x^2+y^2=1", -10.0, 10.0));

    assert(quadratic->FirstDerivative(3.0));
    assert(Near(*quadratic->FirstDerivative(3.0), 6.0, 1.0e-5));
    assert(quadratic->SecondDerivative(3.0));
    assert(Near(*quadratic->SecondDerivative(3.0), 2.0, 2.0e-5));
    assert(quadratic->FirstDerivative(-10.0));
    assert(Near(*quadratic->FirstDerivative(-10.0), -20.0, 2.0e-4));
    assert(quadratic->SecondDerivative(10.0));
    assert(Near(*quadratic->SecondDerivative(10.0), 2.0, 2.0e-3));

    const auto sine = EvaluableFunction::Create(L"sin(x)", -4.0, 4.0);
    assert(sine);
    assert(Near(*sine->FirstDerivative(0.0), 1.0, 1.0e-6));
    assert(Near(*sine->SecondDerivative(1.0), -std::sin(1.0), 2.0e-4));

    const auto exponential = EvaluableFunction::Create(L"exp(x)", -5.0, 5.0);
    assert(exponential);
    assert(Near(*exponential->FirstDerivative(1.0), std::exp(1.0), 1.0e-4));

    MathematicalAnalysisState analysis;
    analysis.pointX = 2.0;
    analysis.integralEnabled = 1;
    analysis.integralA = 0.0;
    analysis.integralB = 3.0;
    const auto result = EvaluateAnalysis(*quadratic, analysis);
    assert(result.pointValid);
    assert(Near(result.value, 4.0, 1.0e-12));
    assert(result.tangent.valid);
    assert(Near(result.tangent.slope, 4.0, 1.0e-5));
    assert(Near(*result.tangent.Evaluate(2.0), 4.0, 1.0e-12));
    assert(result.integralValid);
    assert(Near(result.integral, 9.0, 1.0e-7));
    assert(result.integralSamples.size() == 129);
    assert(Near(*quadratic->DefiniteIntegral(2.0, 2.0), 0.0, 0.0));
    assert(Near(*quadratic->DefiniteIntegral(3.0, 0.0), -9.0, 1.0e-7));
    assert(Near(*sine->DefiniteIntegral(0.0, 3.14159265358979323846),
        2.0, 1.0e-7));

    const auto discontinuous = EvaluableFunction::Create(L"1/x", -1.0, 1.0);
    assert(discontinuous);
    assert(!discontinuous->Evaluate(0.0).valid);
    assert(!discontinuous->FirstDerivative(0.0));
    assert(!discontinuous->DefiniteIntegral(-1.0, 1.0));

    MathematicalAnalysisState independent = analysis;
    independent.pointSource = AnalysisParameterSource::Manual;
    const auto before = independent;
    (void)EvaluateAnalysis(*quadratic, independent);
    assert(independent.pointX == before.pointX);
    assert(independent.integralA == before.integralA);
    MathematicalAnalysisState sharedInput;
    assert(SetAnalysisPoint(sharedInput, 2.5, -10.0, 10.0));
    assert(Near(sharedInput.pointX, 2.5, 0.0));
    assert(SetAnalysisPoint(sharedInput, 50.0, -10.0, 10.0));
    assert(Near(sharedInput.pointX, 10.0, 0.0));
    assert(SetAnalysisPoint(sharedInput, -3.25, -10.0, 10.0));
    assert(Near(sharedInput.pointX, -3.25, 0.0));

    using namespace Workflow;
    const PreviewRect content{24, 480, 640, 300};
    const auto initial = BuildHostedPreviewGeometry(content, 0);
    const auto down = BuildHostedPreviewGeometry(content, 220);
    const auto up = BuildHostedPreviewGeometry(content, 40);
    const auto repeated = BuildHostedPreviewGeometry(content, 220);
    assert(initial.IsValid() && down.IsValid() && up.IsValid());
    assert(initial.viewport.y == 480);
    assert(down.viewport.y == 260);
    assert(up.viewport.y == 440);
    assert(repeated.viewport.y == down.viewport.y);
    assert(down.client.x == 0 && down.client.y == 0);
    assert(down.client.width == content.width &&
        down.client.height == content.height);

    const PreviewRect plot{72, 30, 520, 220};
    const auto mapped = PreviewClientXToMathematicalX(332.0, plot,
        -10.0, 10.0);
    assert(mapped && Near(*mapped, 0.0, 1.0e-12));
    const auto roundTrip = MathematicalXToPreviewClientX(*mapped, plot,
        -10.0, 10.0);
    assert(roundTrip && Near(*roundTrip, 332.0, 1.0e-12));
    assert(Near(*PreviewClientXToMathematicalX(-500.0, plot, -10.0, 10.0),
        -10.0, 0.0));
    assert(Near(*PreviewClientXToMathematicalX(5000.0, plot, -10.0, 10.0),
        10.0, 0.0));
    const auto mappedY = PreviewClientYToMathematicalY(140.0, plot,
        -10.0, 10.0);
    assert(mappedY && Near(*mappedY, 0.0, 1.0e-12));
    assert(Near(*PreviewClientYToMathematicalY(-500.0, plot, -10.0, 10.0),
        10.0, 0.0));
    assert(Near(*PreviewClientYToMathematicalY(5000.0, plot, -10.0, 10.0),
        -10.0, 0.0));

    // Gate C: all time sources cross one normalized-progress boundary.
    assert(Near(NormalizedProgress::FromUnit(-2.0).value, 0.0, 0.0));
    assert(Near(NormalizedProgress::FromUnit(0.5).value, 0.5, 0.0));
    assert(Near(NormalizedProgress::FromUnit(4.0).value, 1.0, 0.0));
    assert(Near(HostProgressAdapter::FromHostPercent(50.0).value, 0.5, 0.0));

    MathematicalAnalysisState animatedBase;
    animatedBase.integralEnabled = 1;
    animatedBase.integralA = 0.0;
    const std::vector<AnalysisParameterChannel> channels{
        {AnalysisParameterTarget::PointX, 0.0, 4.0,
            Animation::AnimationCurve::Linear, true},
        {AnalysisParameterTarget::IntegralUpperBound, 1.0, 3.0,
            Animation::AnimationCurve::Linear, true}};
    for (const double progress : {0.0, 0.5, 1.0})
    {
        const auto resolved = ResolveAnalysisParameterChannels(animatedBase,
            -10.0, 10.0, NormalizedProgress::FromUnit(progress), channels,
            AnalysisParameterSource::Animation);
        assert(resolved);
        assert(Near(resolved->state.pointX, 4.0 * progress, 1.0e-12));
        assert(Near(resolved->state.integralB, 1.0 + 2.0 * progress,
            1.0e-12));
        const auto frame = EvaluateAnalysis(*quadratic, resolved->state);
        assert(frame.pointValid && frame.tangent.valid && frame.integralValid);
        // Every intermediate tangent is recomputed at the actual function
        // point; it is never an interpolation of endpoint line geometry.
        assert(Near(*frame.tangent.Evaluate(resolved->state.pointX),
            frame.value, 1.0e-10));
        assert(Near(frame.tangent.slope,
            2.0 * resolved->state.pointX, 2.0e-5));
    }
    const auto manual = ResolveAnalysisParameterChannels(animatedBase,
        -10.0, 10.0, NormalizedProgress::FromUnit(0.5), channels,
        AnalysisParameterSource::Manual);
    const auto animation = ResolveAnalysisParameterChannels(animatedBase,
        -10.0, 10.0, NormalizedProgress::FromUnit(0.5), channels,
        AnalysisParameterSource::Animation);
    assert(manual && animation &&
        Near(manual->state.pointX, animation->state.pointX, 0.0));
    assert(Near(EvaluateAnalysis(*quadratic, manual->state).integral,
        EvaluateAnalysis(*quadratic, animation->state).integral, 0.0));

    // Runtime Hotfix A: the owner-draw Integral Upper Bound toggle edits the
    // typed channel state; HWND check state is not an authority.
    MathematicalAnalysisState upperBoundAnimation;
    upperBoundAnimation.integralEnabled = 1;
    upperBoundAnimation.integralA = 0.0;
    upperBoundAnimation.integralUpperStart = 0.0;
    upperBoundAnimation.integralUpperEnd = 3.0;
    SetIntegralUpperAnimationEnabled(upperBoundAnimation, true);
    assert(IsIntegralUpperAnimationEnabled(upperBoundAnimation));
    for (const double progress : {0.0, 0.5, 1.0})
    {
        upperBoundAnimation.animationProgress = progress;
        upperBoundAnimation.animationEasing = static_cast<int>(
            Animation::AnimationCurve::Linear);
        const auto resolved = ResolveAnimatedAnalysisState(
            upperBoundAnimation, -10.0, 10.0);
        assert(resolved);
        assert(Near(resolved->state.integralB, 3.0 * progress, 1.0e-12));
        const auto integralFrame = EvaluateAnalysis(*quadratic,
            resolved->state);
        assert(integralFrame.integralValid);
        if (progress == 1.0)
            assert(Near(integralFrame.integral, 9.0, 1.0e-7));
    }
    upperBoundAnimation.animationProgress = 0.5;
    upperBoundAnimation.animationEasing = static_cast<int>(
        Animation::AnimationCurve::EaseIn);
    const auto easedUpper = ResolveAnimatedAnalysisState(
        upperBoundAnimation, -10.0, 10.0);
    assert(easedUpper);
    const double expectedEasedUpper = 3.0 * Animation::Evaluate(
        Animation::AnimationCurve::EaseIn, 0.5f);
    assert(Near(easedUpper->state.integralB, expectedEasedUpper, 1.0e-7));
    SetIntegralUpperAnimationEnabled(upperBoundAnimation, false);
    assert(!IsIntegralUpperAnimationEnabled(upperBoundAnimation));
    upperBoundAnimation.integralB = 2.0;
    const auto manualUpper = ResolveAnimatedAnalysisState(
        upperBoundAnimation, -10.0, 10.0);
    assert(manualUpper && Near(manualUpper->state.integralB, 2.0, 0.0));
    assert(!ResolveAnimatedAnalysisState(upperBoundAnimation, 1.0, 1.0));

    // Reversed animated bounds preserve signed-integral semantics.
    const std::vector<AnalysisParameterChannel> reversedChannel{
        {AnalysisParameterTarget::IntegralUpperBound, 3.0, -2.0,
            Animation::AnimationCurve::Linear, true}};
    const auto reversed = ResolveAnalysisParameterChannels(animatedBase,
        -10.0, 10.0, NormalizedProgress::FromUnit(1.0), reversedChannel,
        AnalysisParameterSource::Animation);
    assert(reversed);
    const auto reversedResult = EvaluateAnalysis(*quadratic, reversed->state);
    assert(reversedResult.integralValid && reversedResult.integral < 0.0);

    // Transition prototype: evaluator-level numerical blending keeps the
    // current Function(t) authoritative for derivative and tangent analysis.
    const auto linear = EvaluableFunction::Create(L"2*x+1", -10.0, 10.0);
    assert(linear);
    MathematicalAnalysisState synchronized;
    synchronized.pointSource = AnalysisParameterSource::Transition;
    synchronized.pointStart = -2.0;
    synchronized.pointEnd = 2.0;
    synchronized.integralEnabled = 1;
    synchronized.integralA = 0.0;
    synchronized.integralUpperSource = AnalysisParameterSource::Transition;
    synchronized.integralUpperStart = 1.0;
    synchronized.integralUpperEnd = 3.0;
    for (const double progress : {0.0, 0.5, 1.0})
    {
        const auto frame = EvaluateFunctionTransitionFrame(*quadratic,
            *linear, NormalizedProgress::FromUnit(progress), 0,
            synchronized, 33);
        assert(frame.valid && frame.samples.size() == 33);
        assert(frame.analysis.pointValid && frame.analysis.tangent.valid);
        const double x = std::lerp(-2.0, 2.0, progress);
        const double expected = std::lerp(x * x, 2.0 * x + 1.0, progress);
        const double expectedSlope = std::lerp(2.0 * x, 2.0, progress);
        assert(Near(frame.analysis.value, expected, 1.0e-8));
        assert(Near(frame.analysis.tangent.slope, expectedSlope, 2.0e-4));
        assert(Near(*frame.analysis.tangent.Evaluate(x), expected, 1.0e-8));
    }
    const auto incompatible = EvaluableFunction::Create(L"x", -2.0, 2.0);
    assert(incompatible);
    assert(!EvaluateFunctionTransitionFrame(*quadratic, *incompatible,
        NormalizedProgress::FromUnit(0.5), 0, synchronized).valid);

    // Equivalent logical geometry remains equivalent after DPI scaling.
    const PreviewRect plot144{108, 45, 780, 330};
    const auto highDpi = PreviewClientXToMathematicalX(498.0, plot144,
        -10.0, 10.0);
    assert(highDpi && Near(*highDpi, 0.0, 1.0e-12));

    // Resize-after-scroll and scroll-after-resize preserve child-local origin.
    const auto resized = BuildHostedPreviewGeometry({24, 480, 900, 360}, 220);
    const auto resizedScrolled = BuildHostedPreviewGeometry(
        {24, 480, 900, 360}, 360);
    assert(resized.client.x == 0 && resized.client.y == 0);
    assert(resized.client.width == 900 && resized.client.height == 360);
    assert(resizedScrolled.viewport.y == 120);
    return 0;
}
