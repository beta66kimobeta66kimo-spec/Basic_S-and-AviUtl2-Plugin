#pragma once

#include "WorkflowIdentity.h"

namespace Workflow
{
// Structural connection only. Screen position, Bezier geometry, selection,
// hover, pan, and zoom belong to the future presentation layer.
struct WorkflowConnection
{
    ConnectionId id;
    NodeId sourceNodeId;
    PortId sourcePortId;
    NodeId targetNodeId;
    PortId targetPortId;
};

enum class ConnectionError
{
    None,
    MalformedId,
    MissingSourceNode,
    MissingTargetNode,
    MissingSourcePort,
    MissingTargetPort,
    SourcePortNotOutput,
    TargetPortNotInput,
    IncompatibleDataType,
    DuplicateConnectionId,
    DuplicateConnection,
    SingleInputCardinalityViolation
};

struct ConnectionValidation
{
    ConnectionError error = ConnectionError::None;
    [[nodiscard]] bool IsValid() const noexcept
    {
        return error == ConnectionError::None;
    }
};
}
