#pragma once

#include "MathematicalRelation.h"
#include "TypedDataset.h"

#include <cstddef>
#include <optional>

namespace Mathematics
{
enum class RelationSamplingMode { StepSize, SampleCount };
enum class SamplingEndpointPolicy
{
    IncludeBoth,
    IncludeStart,
    IncludeEnd,
    ExcludeBoth
};

struct RelationSamplingSpecification
{
    double start = -1.0;
    double end = 1.0;
    RelationSamplingMode mode = RelationSamplingMode::SampleCount;
    double stepSize = 0.1;
    std::size_t sampleCount = 21;
    SamplingEndpointPolicy endpointPolicy = SamplingEndpointPolicy::IncludeBoth;
};

enum class RelationDatasetStatus
{
    Ready,
    InvalidSpecification,
    TooManySamples,
    UnsupportedRelation
};

struct RelationDatasetResult
{
    RelationDatasetStatus status = RelationDatasetStatus::InvalidSpecification;
    std::optional<DataModel::TypedDataset> dataset;
    std::size_t requestedSampleCount = 0;
};

inline constexpr std::size_t kMaximumRelationDatasetSamples = 16384;

[[nodiscard]] RelationDatasetResult SampleRelationToDataset(
    const MathematicalRelation& relation,
    const RelationSamplingSpecification& specification);
}
