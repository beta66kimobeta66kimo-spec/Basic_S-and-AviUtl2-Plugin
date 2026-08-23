#include "FunctionRuntime.h"

#include <algorithm>
#include <cmath>
#if defined(_WIN32) && !defined(NDEBUG)
#include <windows.h>
#endif

namespace
{
FunctionRuntimeCacheKey MakeKey(const FunctionRuntimeRequest& request)
{
    return {request.expression, request.inputMode,
        SerializePiecewiseDefinition(request.piecewise), request.outputRange,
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
    ++parseCount_;
    ++sampleCount_;
    if (request.inputMode == FunctionInputMode::Expression)
    {
        auto parsed = FunctionExpression::ParseExpression(request.expression);
        if (!parsed.valid)
        {
            result_.status = FunctionRuntimeStatus::InvalidExpression;
            result_.parseError = parsed.error;
            result_.errorPosition = parsed.errorPosition;
            return result_;
        }
        result_.sample = FunctionSampling::SampleFunction(parsed.ast, request.sampling);
        if (request.outputRange.enabled)
        {
            PiecewiseFunctionDefinition single;
            single.branches.push_back({true, request.expression, {}});
            const auto validation = ValidatePiecewiseDefinition(single, request.outputRange);
            if (!validation.valid)
            {
                result_.status = FunctionRuntimeStatus::InvalidOutputRange;
                return result_;
            }
            result_.sample = SamplePiecewiseFunction(single, request.outputRange,
                request.sampling);
        }
    }
    else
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
        result_.sample = SamplePiecewiseFunction(request.piecewise,
            request.outputRange, request.sampling);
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
            request.inputMode == FunctionInputMode::Expression ? request.expression.c_str() : L"<piecewise>",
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
