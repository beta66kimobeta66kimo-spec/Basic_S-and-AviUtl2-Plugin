#pragma once
#include "DataTransformationPipeline.h"
#include <algorithm>

namespace DataModel {
inline bool HasOrderedCategoryFilter(const TransformationPipeline& pipeline){
    return std::any_of(pipeline.steps.begin(),pipeline.steps.end(),[](const auto& step){
        return step.enabled && step.kind==TransformationStepKind::FilterRows &&
            std::any_of(step.filters.begin(),step.filters.end(),[](const auto& f){
                using C=DatasetFilterComparison;
                return f.operand.HasCategoryValue() && f.comparison>=C::Less && f.comparison<=C::GreaterOrEqual;
            });
    });
}
inline DatasetLineageEntry OrderPolicy(const TransformationPipeline& pipeline){
    return {pipeline.sourceDatasetId.value,"basic.filter.ordinal.v1."+pipeline.stableId};
}
inline bool NeedsOrderingReview(const TransformationPipeline& pipeline,const TypedDataset& output){
    return HasOrderedCategoryFilter(pipeline) &&
        std::find(output.lineage.begin(),output.lineage.end(),OrderPolicy(pipeline))==output.lineage.end();
}
}
