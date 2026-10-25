#pragma once

#include "FunctionSampling.h"
#include "MathematicalRelationSampling.h"
#include "PiecewiseFunction.h"
#include "RelationSystem.h"

#include <cstddef>
#include <cstdint>
#include <string>

struct FunctionLayerStyle
{
    std::uint32_t color = 0x0000A6A6;
    double width = 2.0;
    double opacity = 100.0;
};

struct FunctionAsymptoteStyle
{
    bool enabled = true;
    std::uint32_t color = 0x00A0A0A0;
    double width = 1.0;
    double opacity = 70.0;
    double dashLength = 6.0;
    double gapLength = 4.0;
};

struct FunctionRuntimeRequest
{
    bool enabled = false;
    FunctionInputMode inputMode = FunctionInputMode::Expression;
    std::wstring expression;
    PiecewiseFunctionDefinition piecewise;
    Mathematics::RelationSystem relationSystem;
    FunctionOutputRange outputRange;
    FunctionSampling::FunctionSamplingRequest sampling;
};

enum class FunctionRuntimeStatus
{
    Disabled,
    InvalidExpression,
    InvalidPiecewiseDefinition,
    InvalidOutputRange,
    InvalidSamplingRequest,
    UnsupportedRelation,
    NoDrawableValues,
    Ready
};

struct FunctionRuntimeResult
{
    struct VisualComponent
    {
        std::uint64_t stableId = 0;
        Mathematics::RelationProjectionContext projection;
        std::size_t firstSegment = 0;
        std::size_t segmentCount = 0;
    };

    FunctionRuntimeStatus status = FunctionRuntimeStatus::Disabled;
    FunctionExpression::ParseError parseError = FunctionExpression::ParseError::None;
    std::size_t errorPosition = 0;
    std::size_t errorBranchIndex = 0;
    FunctionSampling::FunctionSampleResult sample;
    // Semantic endpoint/hole metadata remains separate from stroke segments.
    // Existing renderers may ignore it; future relation presentation can draw
    // open/closed points without inferring them from broken geometry.
    std::vector<Mathematics::RelationSpecialPoint> specialPoints;
    // Immutable relation-aware visual descriptor. Segment ranges point into
    // sample.geometry and preserve system membership without flattening or
    // requiring Animation/Transition to parse the source relation again.
    std::vector<VisualComponent> visualComponents;
};

struct FunctionRuntimeCacheKey
{
    std::wstring expression;
    FunctionInputMode inputMode = FunctionInputMode::Expression;
    std::wstring serializedPiecewise;
    std::wstring serializedRelationSystem;
    FunctionOutputRange outputRange;
    double xMin = 0.0;
    double xMax = 0.0;
    std::size_t initialSampleCount = 0;
    std::size_t maxSamples = 0;
    int maxRecursionDepth = 0;
    bool adaptiveEnabled = false;
    double absoluteTolerance = 0.0;
    double relativeTolerance = 0.0;
    double discontinuityRelativeJump = 0.0;
    double asymptoteMagnitude = 0.0;
    int maxAsymptoteRefinementIterations = 0;
    int horizontalTailProbeLevels = 0;

    bool operator==(const FunctionRuntimeCacheKey&) const = default;
};

class FunctionRuntimeCache
{
public:
    const FunctionRuntimeResult& Resolve(const FunctionRuntimeRequest& request);
    void Invalidate() noexcept;
    std::size_t ParseCount() const noexcept { return parseCount_; }
    std::size_t SampleCount() const noexcept { return sampleCount_; }

private:
    FunctionRuntimeCacheKey key_;
    bool hasKey_ = false;
    FunctionRuntimeResult result_;
    std::size_t parseCount_ = 0;
    std::size_t sampleCount_ = 0;
};

bool IsValidFunctionLayerStyle(const FunctionLayerStyle& style) noexcept;
bool IsValidFunctionAsymptoteStyle(const FunctionAsymptoteStyle& style) noexcept;
bool ShouldDrawFunctionAsymptotes(const FunctionAsymptoteStyle& style,
    const FunctionSampling::FunctionCurveGeometry& geometry) noexcept;
double ComposeFunctionAsymptoteAlpha(double opacityPercent,
    double renderAlpha) noexcept;
