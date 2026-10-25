#include "FunctionRuntime.h"
#include "MathematicalRelation.h"
#include "MathematicalRelationSampling.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#if defined(_WIN32) && !defined(NDEBUG)
#include <windows.h>
#endif

namespace
{
FunctionRuntimeCacheKey MakeKey(const FunctionRuntimeRequest& request)
{
    return {request.expression, request.inputMode,
        SerializePiecewiseDefinition(request.piecewise),
        Mathematics::SerializeRelationSystem(request.relationSystem),
        request.outputRange,
        request.sampling.xMin, request.sampling.xMax,
        request.sampling.initialSampleCount, request.sampling.maxSamples,
        request.sampling.maxRecursionDepth, request.sampling.adaptiveEnabled,
        request.sampling.absoluteTolerance, request.sampling.relativeTolerance,
        request.sampling.discontinuityRelativeJump,
        request.sampling.asymptoteMagnitude,
        request.sampling.maxAsymptoteRefinementIterations,
        request.sampling.horizontalTailProbeLevels};
}
}

const FunctionRuntimeResult& FunctionRuntimeCache::Resolve(
    const FunctionRuntimeRequest& request)
{
    if (!request.enabled)
    {
        result_ = {};
        result_.status = FunctionRuntimeStatus::Disabled;
        hasKey_ = false;
        return result_;
    }
    const auto key = MakeKey(request);
    if (hasKey_ && key_ == key) return result_;
    key_ = key;
    hasKey_ = true;
    result_ = {};
    if (!FunctionSampling::IsValidFunctionSamplingRequest(request.sampling))
    {
        result_.status = FunctionRuntimeStatus::InvalidSamplingRequest;
        return result_;
    }
    if (!IsValidFunctionOutputRange(request.outputRange))
    {
        result_.status = FunctionRuntimeStatus::InvalidOutputRange;
        return result_;
    }
    ++parseCount_;
    ++sampleCount_;
    if (request.inputMode == FunctionInputMode::Expression)
    {
        auto parsed = Mathematics::ParseMathematicalRelation(request.expression);
        if (!parsed.valid)
        {
            result_.status = FunctionRuntimeStatus::InvalidExpression;
            result_.errorPosition = parsed.errorPosition;
            return result_;
        }
        auto sampled = Mathematics::SampleMathematicalRelation(
            parsed.relation, request.sampling);
        if (sampled.status == Mathematics::RelationSampleStatus::UnsupportedRelation)
        {
            result_.status = FunctionRuntimeStatus::UnsupportedRelation;
            return result_;
        }
        result_.sample = std::move(sampled.sample);
        result_.specialPoints = std::move(sampled.specialPoints);
        if (request.outputRange.enabled)
        {
            const auto projection =
                Mathematics::TryProjectAsExplicitFunction(parsed.relation);
            if (!projection || projection->kind !=
                    Mathematics::ExplicitProjectionKind::YFromX)
            {
                result_.status = FunctionRuntimeStatus::UnsupportedRelation;
                return result_;
            }
            PiecewiseFunctionDefinition single;
            single.branches.push_back({true, projection->expression, {}});
            const auto validation = ValidatePiecewiseDefinition(single, request.outputRange);
            if (!validation.valid)
            {
                result_.status = FunctionRuntimeStatus::InvalidOutputRange;
                return result_;
            }
            result_.sample = SamplePiecewiseFunction(single, request.outputRange,
                request.sampling);
        }
        if (result_.sample.HasDrawableSegments())
            result_.visualComponents.push_back({0,
                Mathematics::ResolveRelationProjectionContext(parsed.relation),
                0, result_.sample.geometry.segments.size()});
    }
    else if (request.inputMode == FunctionInputMode::Piecewise)
    {
        const auto validation = ValidatePiecewiseDefinition(request.piecewise,
            request.outputRange);
        if (!validation.valid)
        {
            result_.status = validation.error == PiecewiseValidationError::InvalidOutputRange ?
                FunctionRuntimeStatus::InvalidOutputRange :
                FunctionRuntimeStatus::InvalidPiecewiseDefinition;
            result_.errorBranchIndex = validation.branchIndex;
            result_.errorPosition = validation.expressionErrorPosition;
            return result_;
        }
        const auto relation = Mathematics::BuildPiecewiseMathematicalRelation(
            request.piecewise, request.outputRange);
        if (!relation.valid)
        {
            result_.status = FunctionRuntimeStatus::InvalidPiecewiseDefinition;
            return result_;
        }
        auto semanticSample = Mathematics::SampleMathematicalRelation(
            relation.relation, request.sampling);
        if (!semanticSample.IsReady())
        {
            result_.status = FunctionRuntimeStatus::NoDrawableValues;
            return result_;
        }
        result_.specialPoints = std::move(semanticSample.specialPoints);
        if (!request.outputRange.enabled)
            result_.sample = std::move(semanticSample.sample);
        else
        {
            result_.sample = SamplePiecewiseFunction(request.piecewise,
                request.outputRange, request.sampling);
            std::erase_if(result_.specialPoints, [&](const auto& point)
            { return !request.outputRange.Contains(point.point.y); });
        }
        if (result_.sample.HasDrawableSegments())
            result_.visualComponents.push_back({0,
                Mathematics::ResolveRelationProjectionContext(relation.relation),
                0, result_.sample.geometry.segments.size()});
    }
    else
    {
        if (request.outputRange.enabled)
        {
            result_.status = FunctionRuntimeStatus::InvalidOutputRange;
            return result_;
        }
        if (request.relationSystem.relations.size() < 2 ||
            request.relationSystem.relations.size() >
                Mathematics::kMaximumRelationSystemSize)
        {
            result_.status = FunctionRuntimeStatus::UnsupportedRelation;
            return result_;
        }
        result_.sample.requestValid = true;
        result_.sample.metadata.xMin = request.sampling.xMin;
        result_.sample.metadata.xMax = request.sampling.xMax;
        for (const auto& entry : request.relationSystem.relations)
        {
            const std::size_t firstSegment =
                result_.sample.geometry.segments.size();
            auto sampled = Mathematics::SampleMathematicalRelation(
                entry.relation, request.sampling);
            if (!sampled.IsReady())
            {
                result_.status = FunctionRuntimeStatus::UnsupportedRelation;
                return result_;
            }
            auto& target = result_.sample;
            target.geometry.segments.insert(target.geometry.segments.end(),
                std::make_move_iterator(sampled.sample.geometry.segments.begin()),
                std::make_move_iterator(sampled.sample.geometry.segments.end()));
            target.geometry.asymptotes.insert(target.geometry.asymptotes.end(),
                sampled.sample.geometry.asymptotes.begin(),
                sampled.sample.geometry.asymptotes.end());
            result_.specialPoints.insert(result_.specialPoints.end(),
                sampled.specialPoints.begin(), sampled.specialPoints.end());
            result_.visualComponents.push_back({entry.id,
                Mathematics::ResolveRelationProjectionContext(entry.relation),
                firstSegment,
                result_.sample.geometry.segments.size() - firstSegment});
            target.diagnostics.evaluationCount +=
                sampled.sample.diagnostics.evaluationCount;
            target.diagnostics.validPointCount +=
                sampled.sample.diagnostics.validPointCount;
            target.diagnostics.invalidPointCount +=
                sampled.sample.diagnostics.invalidPointCount;
        }
        const auto intersections = Mathematics::SolveRelationSystem(
            request.relationSystem, request.sampling.xMin,
            request.sampling.xMax);
        if (intersections.kind ==
            Mathematics::RelationSystemResultKind::FinitePoints)
            for (const auto& point : intersections.points)
                result_.specialPoints.push_back({{point.x, point.y},
                    Mathematics::SpecialPointPresentation::Closed});
        result_.sample.diagnostics.segmentCount =
            result_.sample.geometry.segments.size();
    }
    result_.status = result_.sample.HasDrawableSegments()
        ? FunctionRuntimeStatus::Ready : FunctionRuntimeStatus::NoDrawableValues;
#if defined(_WIN32) && !defined(NDEBUG)
    if (result_.status == FunctionRuntimeStatus::NoDrawableValues &&
        result_.sample.requestValid && result_.sample.diagnostics.validPointCount > 0)
    {
        wchar_t message[640]{};
        swprintf_s(message,
            L"[FUNCTION_SAMPLING_EMPTY_GEOMETRY] expression=%s xMin=%.12g xMax=%.12g valid=%zu invalid=%zu samples=%zu segments=%zu candidates=%zu asymptotes=%zu hitMaxSamples=%d hitMaxDepth=%d\n",
            request.inputMode == FunctionInputMode::Expression ? request.expression.c_str() :
                request.inputMode == FunctionInputMode::Piecewise ? L"<piecewise>" :
                L"<relation-system>",
            request.sampling.xMin, request.sampling.xMax,
            result_.sample.diagnostics.validPointCount,
            result_.sample.diagnostics.invalidPointCount,
            result_.sample.metadata.generatedSampleCount,
            result_.sample.geometry.segments.size(),
            result_.sample.diagnostics.candidateIntervalCount,
            result_.sample.geometry.asymptotes.size(),
            result_.sample.diagnostics.hitMaxSamples ? 1 : 0,
            result_.sample.diagnostics.hitMaxDepth ? 1 : 0);
        OutputDebugStringW(message);
    }
#endif
    return result_;
}

void FunctionRuntimeCache::Invalidate() noexcept
{
    hasKey_ = false;
    result_ = {};
}

bool IsValidFunctionLayerStyle(const FunctionLayerStyle& style) noexcept
{
    return style.color <= 0x00FFFFFFu && std::isfinite(style.width) &&
        style.width >= 0.5 && style.width <= 20.0 &&
        std::isfinite(style.opacity) && style.opacity >= 0.0 && style.opacity <= 100.0;
}

bool IsValidFunctionAsymptoteStyle(const FunctionAsymptoteStyle& style) noexcept
{
    return style.color <= 0x00FFFFFFu && std::isfinite(style.width) &&
        style.width >= 0.5 && style.width <= 20.0 &&
        std::isfinite(style.opacity) && style.opacity >= 0.0 && style.opacity <= 100.0 &&
        std::isfinite(style.dashLength) && style.dashLength > 0.0 &&
        std::isfinite(style.gapLength) && style.gapLength >= 0.0;
}

bool ShouldDrawFunctionAsymptotes(const FunctionAsymptoteStyle& style,
    const FunctionSampling::FunctionCurveGeometry& geometry) noexcept
{
    return style.enabled && IsValidFunctionAsymptoteStyle(style) &&
        style.opacity > 0.0 && !geometry.asymptotes.empty();
}

double ComposeFunctionAsymptoteAlpha(double opacityPercent,
    double renderAlpha) noexcept
{
    if (!std::isfinite(opacityPercent) || !std::isfinite(renderAlpha)) return 0.0;
    return (std::clamp)(opacityPercent / 100.0, 0.0, 1.0) *
        (std::clamp)(renderAlpha, 0.0, 1.0);
}
