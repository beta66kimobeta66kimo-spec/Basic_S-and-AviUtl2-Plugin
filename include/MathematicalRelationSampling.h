#pragma once

#include "FunctionSampling.h"
#include "MathematicalRelation.h"

#include <vector>

namespace Mathematics
{
enum class RelationSampleStatus
{
    Ready,
    InvalidRequest,
    UnsupportedRelation,
    NoDrawableValues
};

enum class SpecialPointPresentation { Open, Closed };

struct RelationSpecialPoint
{
    CurvePoint point;
    SpecialPointPresentation presentation = SpecialPointPresentation::Closed;
};

struct RelationSampleResult
{
    RelationSampleStatus status = RelationSampleStatus::InvalidRequest;
    FunctionSampling::FunctionSampleResult sample;
    std::vector<RelationSpecialPoint> specialPoints;

    [[nodiscard]] bool IsReady() const noexcept
    {
        return status == RelationSampleStatus::Ready;
    }
};

[[nodiscard]] RelationSampleResult SampleMathematicalRelation(
    const MathematicalRelation& relation,
    const FunctionSampling::FunctionSamplingRequest& request);
}
