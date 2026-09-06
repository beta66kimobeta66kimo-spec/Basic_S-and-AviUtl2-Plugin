#include "Workflow/WorkflowImportAdapter.h"

#include <cmath>

namespace Workflow
{
WorkflowImportError CommitWorkflowImport(
    const DataImport::PreparedImportCommit& prepared,
    const ResourceId& resourceId, WorkflowInstanceStore& store)
{
    if (!store.FindData(resourceId)) return WorkflowImportError::ResourceMissing;
    const std::size_t count = prepared.yValues.size();
    if (count == 0 || count > XData::kCapacity ||
        !XData::IsValidMode(prepared.xState.mode) ||
        !XData::ValidateActiveValues(prepared.xState, count))
        return WorkflowImportError::InvalidPreparedData;

    DataModel::DataSeries series;
    series.points.reserve(count);
    for (std::size_t index = 0; index < count; ++index)
    {
        const double y = prepared.yValues[index];
        const double x = prepared.xState.mode == XData::Mode::Explicit
            ? prepared.xState.values[index] : static_cast<double>(index);
        if (!std::isfinite(x) || !std::isfinite(y))
            return WorkflowImportError::InvalidPreparedData;
        series.points.push_back({x, y});
    }
    return store.SetData(resourceId, std::move(series)) == InstanceStateError::None
        ? WorkflowImportError::None : WorkflowImportError::InvalidPreparedData;
}
}
