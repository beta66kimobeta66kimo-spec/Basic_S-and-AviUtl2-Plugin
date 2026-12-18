#pragma once
#include "ResolvedChartPresentation.h"

namespace DataModel::Detail {
// Internal loan only, scoped to an immutable snapshot during a single page validation.
// Every card still validates its own mapping. No result survives a source change.
struct ValidatedChartInput final {
    const TypedDataset& dataset;
    const bool valid;
    explicit ValidatedChartInput(const TypedDataset& source)
        : dataset(source), valid(source.IsValid()) {}
    ValidatedChartInput(TypedDataset&&) = delete;
    DatasetChartMappingValidation Validate(const DatasetChartMapping&) const;
    ResolvedChartPresentation Project(const DatasetChartMapping&,std::optional<std::string>) const;
};
}
