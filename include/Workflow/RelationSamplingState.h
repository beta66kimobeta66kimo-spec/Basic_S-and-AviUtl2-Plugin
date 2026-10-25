#pragma once

#include "RelationDatasetSampling.h"

#include <cstdint>

namespace Workflow
{
struct RelationSamplingNodeState
{
    Mathematics::RelationSamplingSpecification specification;
    std::uint64_t revision = 0;
};
}
