#pragma once

#include "DataImportCommit.h"
#include "WorkflowInstanceState.h"

namespace Workflow
{
enum class WorkflowImportError
{
    None,
    ResourceMissing,
    InvalidPreparedData
};

// Host-neutral destination adapter. Parsing and numeric preflight remain in
// DataImport; this function only materializes a validated import into one
// explicitly identified Workflow resource.
[[nodiscard]] WorkflowImportError CommitWorkflowImport(
    const DataImport::PreparedImportCommit& prepared,
    const ResourceId& resourceId, WorkflowInstanceStore& store);
}
