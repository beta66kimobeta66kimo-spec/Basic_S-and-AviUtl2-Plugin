#pragma once

#include "WorkflowIdentity.h"
#include "WorkflowValue.h"

namespace Workflow
{
enum class PortDirection
{
    Input,
    Output
};

enum class PortSide
{
    Automatic,
    Left,
    Right,
    Top,
    Bottom
};

enum class ConnectionCardinality
{
    Single,
    Multiple
};

struct PortDescriptor
{
    PortId id;
    NodeId ownerNodeId;
    PortDirection direction = PortDirection::Input;
    ValueType type = ValueType::Scalar;
    bool required = false;
    ConnectionCardinality cardinality = ConnectionCardinality::Single;
    PortSide side = PortSide::Automatic;

    [[nodiscard]] bool IsValid() const noexcept
    {
        const bool knownDirection = direction == PortDirection::Input ||
            direction == PortDirection::Output;
        const bool knownCardinality = cardinality == ConnectionCardinality::Single ||
            cardinality == ConnectionCardinality::Multiple;
        const bool knownSide = side == PortSide::Automatic ||
            side == PortSide::Left || side == PortSide::Right ||
            side == PortSide::Top || side == PortSide::Bottom;
        return id.IsValid() && ownerNodeId.IsValid() && knownSide &&
            IsKnownValueType(type) && knownDirection && knownCardinality;
    }
};
}
