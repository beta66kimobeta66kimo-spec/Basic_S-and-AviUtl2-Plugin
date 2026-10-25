#include "FunctionSampling.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string_view>

#undef assert
#define assert(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "Assertion failed at line %d: %s\n", __LINE__, #condition); \
    std::_Exit(3); } } while (false)

using namespace FunctionExpression;
using namespace FunctionSampling;

namespace
{
ExpressionAst Parse(std::wstring_view source)
{
    auto parsed = ParseExpression(source);
    assert(parsed.valid);
    return std::move(parsed.ast);
}

FunctionSampleResult Sample(std::wstring_view source, double minimum, double maximum,
    std::size_t initial = 65)
{
    auto expression = Parse(source);
    FunctionSamplingRequest request;
    request.xMin = minimum;
    request.xMax = maximum;
    request.initialSampleCount = initial;
    return SampleFunction(expression, request);
}

const FunctionAsymptote* FindAsymptote(const FunctionSampleResult& result,
    FunctionAsymptoteKind kind, double value, double tolerance)
{
    for (const auto& asymptote : result.geometry.asymptotes)
        if (asymptote.kind == kind && std::abs(asymptote.value - value) <= tolerance)
            return &asymptote;
    return nullptr;
}

void AssertOrdered(const FunctionSampleResult& result)
{
    double priorSegmentEnd = -std::numeric_limits<double>::infinity();
    for (const auto& segment : result.geometry.segments)
    {
        assert(segment.points.size() >= 2);
        assert(segment.points.front().x >= priorSegmentEnd);
        for (std::size_t index = 1; index < segment.points.size(); ++index)
        {
            assert(segment.points[index - 1].x < segment.points[index].x);
            assert(std::isfinite(segment.points[index].x));
            assert(std::isfinite(segment.points[index].y));
        }
        priorSegmentEnd = segment.points.back().x;
    }
}
}

int main()
{
    FunctionSamplingRequest invalid;
    auto expression = Parse(L"x");
    invalid.xMin = 1;
    invalid.xMax = 1;
    assert(!SampleFunction(expression, invalid).requestValid);
    invalid.xMin = std::numeric_limits<double>::quiet_NaN();
    invalid.xMax = 1;
    assert(!SampleFunction(expression, invalid).requestValid);

    const auto constant = Sample(L"5", -10, 10);
    assert(constant.requestValid && constant.geometry.segments.size() == 1);
    assert(constant.geometry.asymptotes.empty());
    AssertOrdered(constant);

    const auto linear = Sample(L"2*x+1", -10, 10);
    assert(linear.geometry.segments.size() == 1 && linear.geometry.asymptotes.empty());
    AssertOrdered(linear);
    const auto quadratic = Sample(L"x^2", -10, 10);
    assert(quadratic.geometry.segments.size() == 1 && quadratic.geometry.asymptotes.empty());
    const auto cusp = Sample(L"abs(x)", -10, 10);
    assert(cusp.geometry.segments.size() == 1 && cusp.geometry.asymptotes.empty());

    const auto reciprocal = Sample(L"1/x", -1, 1);
    assert(reciprocal.geometry.segments.size() >= 2);
    const auto reciprocalVertical = FindAsymptote(reciprocal,
        FunctionAsymptoteKind::Vertical, 0, 1.0e-3);
    const auto reciprocalHorizontal = FindAsymptote(reciprocal,
        FunctionAsymptoteKind::Horizontal, 0, 1.0e-3);
    assert(reciprocalVertical && reciprocalHorizontal);
    assert(reciprocalHorizontal->direction == FunctionAsymptoteDirection::Both);
    for (const auto& segment : reciprocal.geometry.segments)
        assert(!(segment.points.front().x < 0 && segment.points.back().x > 0));
    AssertOrdered(reciprocal);

    const auto shifted = Sample(L"1/(x-1)+2", 0, 2);
    assert(FindAsymptote(shifted, FunctionAsymptoteKind::Vertical, 1, 1.0e-3));
    const auto shiftedHorizontal = FindAsymptote(shifted,
        FunctionAsymptoteKind::Horizontal, 2, 1.0e-3);
    assert(shiftedHorizontal && shiftedHorizontal->direction == FunctionAsymptoteDirection::Both);

    // The initial grid deliberately excludes x=1; adaptive finite-sample
    // analysis must still split and locate the pole.
    const auto missedPole = Sample(L"1/(x-1)", 0, 2, 64);
    assert(missedPole.geometry.segments.size() >= 2);
    assert(FindAsymptote(missedPole, FunctionAsymptoteKind::Vertical, 1, 2.0e-3));
    for (const auto& segment : missedPole.geometry.segments)
        assert(!(segment.points.front().x < 1 && segment.points.back().x > 1));

    const double pi = std::acos(-1.0);
    const auto tangent = Sample(L"tan(x)", -pi, pi, 65);
    assert(FindAsymptote(tangent, FunctionAsymptoteKind::Vertical, -pi / 2, 2.0e-3));
    assert(FindAsymptote(tangent, FunctionAsymptoteKind::Vertical, pi / 2, 2.0e-3));
    assert(!FindAsymptote(tangent, FunctionAsymptoteKind::Horizontal, 0, 100));

    const auto squareRoot = Sample(L"sqrt(x)", -1, 4);
    assert(squareRoot.requestValid && squareRoot.HasDrawableSegments());
    for (const auto& segment : squareRoot.geometry.segments)
        assert(segment.points.front().x >= 0);
    assert(!FindAsymptote(squareRoot, FunctionAsymptoteKind::Vertical, 0, 0.1));

    const auto logarithm = Sample(L"ln(x)", -1, 4);
    assert(logarithm.HasDrawableSegments());
    assert(FindAsymptote(logarithm, FunctionAsymptoteKind::Vertical, 0, 2.0e-3));
    assert(!FindAsymptote(logarithm, FunctionAsymptoteKind::Horizontal, 0, 100));

    const auto exponentialDecay = Sample(L"exp(-x)", -4, 4);
    const auto decayHorizontal = FindAsymptote(exponentialDecay,
        FunctionAsymptoteKind::Horizontal, 0, 1.0e-3);
    assert(decayHorizontal);
    assert(decayHorizontal->direction == FunctionAsymptoteDirection::PositiveInfinity);

    const auto rational = Sample(L"x^2/(x^2+1)", -4, 4);
    const auto rationalHorizontal = FindAsymptote(rational,
        FunctionAsymptoteKind::Horizontal, 1, 1.0e-3);
    assert(rationalHorizontal &&
        rationalHorizontal->direction == FunctionAsymptoteDirection::Both);

    assert(Sample(L"sin(x)", -10, 10).geometry.asymptotes.empty());
    assert(Sample(L"cos(x)", -10, 10).geometry.asymptotes.empty());
    assert(Sample(L"x", -10, 10).geometry.asymptotes.empty());

    const auto tanPi = Sample(L"tan(pi*x)", -2, 2, 129);
    assert(tanPi.HasDrawableSegments());
    for (const double pole : {-1.5, -0.5, 0.5, 1.5})
        assert(FindAsymptote(tanPi, FunctionAsymptoteKind::Vertical,
            pole, 3.0e-3));
    const auto tanTwoPi = Sample(L"tan(2*pi*x)", -2, 2, 257);
    assert(tanTwoPi.HasDrawableSegments());
    std::size_t tanTwoPiPoles = 0;
    for (const auto& asymptote : tanTwoPi.geometry.asymptotes)
        if (asymptote.kind == FunctionAsymptoteKind::Vertical) ++tanTwoPiPoles;
    assert(tanTwoPiPoles >= 8);
    const auto tanTen = Sample(L"tan(10*x)", -2, 2, 257);
    assert(tanTen.HasDrawableSegments());
    assert(tanTen.metadata.generatedSampleCount <= 8192);
    std::size_t tanTenPoles = 0;
    for (const auto& asymptote : tanTen.geometry.asymptotes)
        if (asymptote.kind == FunctionAsymptoteKind::Vertical) ++tanTenPoles;
    assert(tanTenPoles >= 8);
    const auto reciprocalSin = Sample(L"1/sin(x)", -4, 4, 129);
    const auto reciprocalCos = Sample(L"1/cos(x)", -4, 4, 129);
    assert(reciprocalSin.HasDrawableSegments() && reciprocalCos.HasDrawableSegments());
    assert(reciprocalSin.geometry.segments.size() >= 3);
    assert(reciprocalCos.geometry.segments.size() >= 3);
    const auto smoothHighFrequency = Sample(L"sin(100*x)", -2, 2, 257);
    assert(smoothHighFrequency.HasDrawableSegments());
    for (const auto& asymptote : smoothHighFrequency.geometry.asymptotes)
        assert(asymptote.kind != FunctionAsymptoteKind::Vertical);

    // A confirmed reciprocal pole must not leave an exploding finite tail
    // for viewport clipping to present as a false vertical stroke.
    const auto reciprocalPresentation = Sample(L"1/x", -10, 10, 128);
    assert(reciprocalPresentation.HasDrawableSegments());
    for (const auto& segment : reciprocalPresentation.geometry.segments)
    {
        const auto& nearest = std::abs(segment.points.front().x) <
            std::abs(segment.points.back().x) ? segment.points.front() :
            segment.points.back();
        assert(std::abs(nearest.y) <= 16.0);
    }

    // Steep but continuous geometry is not trimmed without independent pole
    // evidence.
    const auto steepContinuous = Sample(L"1000*x", -1, 1, 65);
    assert(steepContinuous.geometry.asymptotes.empty());
    assert(steepContinuous.geometry.segments.size() == 1);
    assert(steepContinuous.geometry.segments.front().points.front().x == -1.0);
    assert(steepContinuous.geometry.segments.front().points.back().x == 1.0);

    const auto entirelyInvalid = Sample(L"sqrt(x)", -4, -1);
    assert(entirelyInvalid.requestValid && !entirelyInvalid.HasDrawableSegments());
    assert(entirelyInvalid.geometry.asymptotes.empty());
    assert(entirelyInvalid.diagnostics.domainErrorCount > 0);

    FunctionSamplingRequest bounded;
    bounded.xMin = -1;
    bounded.xMax = 1;
    bounded.initialSampleCount = 8;
    bounded.maxSamples = 32;
    bounded.maxRecursionDepth = 2;
    const auto highFrequencyExpression = Parse(L"sin(100*x)");
    const auto boundedResult = SampleFunction(highFrequencyExpression, bounded);
    assert(boundedResult.requestValid);
    assert(boundedResult.metadata.generatedSampleCount <= bounded.maxSamples);
    assert(boundedResult.diagnostics.hitMaxDepth || boundedResult.diagnostics.hitMaxSamples);
    AssertOrdered(boundedResult);

    const auto overflowTail = Sample(L"exp(x)", -2, 2);
    const auto expHorizontal = FindAsymptote(overflowTail,
        FunctionAsymptoteKind::Horizontal, 0, 1.0e-3);
    assert(expHorizontal &&
        expHorizontal->direction == FunctionAsymptoteDirection::NegativeInfinity);

    FunctionSamplingRequest filtered;
    filtered.xMin = -1;
    filtered.xMax = 1;
    filtered.domainFilter = [](double x) { return x >= 0; };
    const auto filteredResult = SampleFunction(expression, filtered);
    assert(filteredResult.requestValid && filteredResult.HasDrawableSegments());
    for (const auto& segment : filteredResult.geometry.segments)
        assert(segment.points.front().x >= 0);
    return 0;
}
