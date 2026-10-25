#pragma once

#include "CurveLayer.h"
#include "FunctionExpression.h"

#include <cstddef>
#include <functional>
#include <vector>

namespace FunctionSampling
{
using FunctionEvaluator = std::function<FunctionExpression::EvaluationResult(
    double)>;
enum class FunctionAsymptoteKind { Vertical, Horizontal };
enum class FunctionAsymptoteDirection
{
    NotApplicable,
    PositiveInfinity,
    NegativeInfinity,
    Both
};
enum class FunctionAsymptoteConfidence { Low, Medium, High };

struct FunctionAsymptote
{
    FunctionAsymptoteKind kind = FunctionAsymptoteKind::Vertical;
    // Vertical: x=value. Horizontal: y=value.
    double value = 0.0;
    FunctionAsymptoteDirection direction =
        FunctionAsymptoteDirection::NotApplicable;
    FunctionAsymptoteConfidence confidence = FunctionAsymptoteConfidence::Low;
};

struct FunctionCurveSegment
{
    std::vector<CurvePoint> points;
};

struct FunctionCurveGeometry
{
    std::vector<FunctionCurveSegment> segments;
    std::vector<FunctionAsymptote> asymptotes;
};

struct FunctionSamplingRequest
{
    double xMin = -10.0;
    double xMax = 10.0;
    std::size_t initialSampleCount = 128;
    std::size_t maxSamples = 8192;
    int maxRecursionDepth = 12;
    bool adaptiveEnabled = true;
    double absoluteTolerance = 1.0e-6;
    double relativeTolerance = 1.0e-4;

    // Numerical discontinuity/asymptote analysis limits. These are analysis
    // controls, not renderer style.
    double discontinuityRelativeJump = 8.0;
    double asymptoteMagnitude = 8.0;
    int maxAsymptoteRefinementIterations = 48;
    int horizontalTailProbeLevels = 10;

    // Reserved for a future user-domain condition layer. Gate B accepts only
    // a caller-supplied predicate; it does not parse condition syntax.
    std::function<bool(double)> domainFilter;
};

struct FunctionSamplingDiagnostics
{
    std::size_t evaluationCount = 0;
    std::size_t validPointCount = 0;
    std::size_t invalidPointCount = 0;
    std::size_t domainErrorCount = 0;
    std::size_t divisionByZeroCount = 0;
    std::size_t overflowCount = 0;
    std::size_t nonFiniteCount = 0;
    std::size_t segmentCount = 0;
    std::size_t candidateIntervalCount = 0;
    std::size_t asymptoteCount = 0;
    bool hitMaxSamples = false;
    bool hitMaxDepth = false;
};

struct FunctionSamplingMetadata
{
    double xMin = 0.0;
    double xMax = 0.0;
    std::size_t requestedInitialSampleCount = 0;
    std::size_t generatedSampleCount = 0;
    int maximumDepthVisited = 0;
    bool adaptiveEnabled = false;
};

struct FunctionSampleResult
{
    bool requestValid = false;
    FunctionCurveGeometry geometry;
    FunctionSamplingDiagnostics diagnostics;
    FunctionSamplingMetadata metadata;

    bool HasDrawableSegments() const noexcept { return !geometry.segments.empty(); }
};

bool IsValidFunctionSamplingRequest(const FunctionSamplingRequest& request) noexcept;
FunctionSampleResult SampleFunction(const FunctionExpression::ExpressionAst& expression,
    const FunctionSamplingRequest& request);
FunctionSampleResult SampleFunctionEvaluator(const FunctionEvaluator& evaluator,
    const FunctionSamplingRequest& request);
}
