#include "Workflow/WorkflowGraph.h"

#include <algorithm>
#include <utility>

namespace Workflow
{
namespace
{
bool HasSameEndpoints(const WorkflowConnection& left,
    const WorkflowConnection& right) noexcept
{
    return left.sourceNodeId == right.sourceNodeId &&
        left.sourcePortId == right.sourcePortId &&
        left.targetNodeId == right.targetNodeId &&
        left.targetPortId == right.targetPortId;
}
}

NodeAddError WorkflowGraph::AddNode(WorkflowNode node)
{
    if (!node.IsValid()) return NodeAddError::InvalidNode;
    if (nodes_.contains(node.Id())) return NodeAddError::DuplicateNodeId;
    nodes_.emplace(node.Id(), std::move(node));
    return NodeAddError::None;
}

bool WorkflowGraph::RemoveNode(const NodeId& nodeId)
{
    if (nodes_.erase(nodeId) == 0) return false;
    std::erase_if(connections_, [&nodeId](const auto& entry)
    {
        return entry.second.sourceNodeId == nodeId ||
            entry.second.targetNodeId == nodeId;
    });
    return true;
}

bool WorkflowGraph::RemovePort(const NodeId& nodeId, const PortId& portId)
{
    WorkflowNode* node = FindNode(nodeId);
    if (!node || !node->RemovePort(portId)) return false;
    std::erase_if(connections_, [&nodeId, &portId](const auto& entry)
    {
        const WorkflowConnection& connection = entry.second;
        return (connection.sourceNodeId == nodeId &&
                connection.sourcePortId == portId) ||
            (connection.targetNodeId == nodeId &&
                connection.targetPortId == portId);
    });
    return true;
}

WorkflowNode* WorkflowGraph::FindNode(const NodeId& nodeId) noexcept
{
    const auto iterator = nodes_.find(nodeId);
    return iterator == nodes_.end() ? nullptr : &iterator->second;
}

const WorkflowNode* WorkflowGraph::FindNode(const NodeId& nodeId) const noexcept
{
    const auto iterator = nodes_.find(nodeId);
    return iterator == nodes_.end() ? nullptr : &iterator->second;
}

const WorkflowConnection* WorkflowGraph::FindConnection(
    const ConnectionId& connectionId) const noexcept
{
    const auto iterator = connections_.find(connectionId);
    return iterator == connections_.end() ? nullptr : &iterator->second;
}

ConnectionValidation WorkflowGraph::ValidateConnection(
    const WorkflowConnection& connection) const noexcept
{
    const ConnectionValidation structure = ValidateConnectionStructure(connection);
    if (!structure.IsValid()) return structure;

    const WorkflowNode* targetNode = FindNode(connection.targetNodeId);
    const PortDescriptor* targetPort = targetNode->FindPort(connection.targetPortId);
    if (connections_.contains(connection.id))
        return {ConnectionError::DuplicateConnectionId};
    for (const auto& [id, existing] : connections_)
    {
        (void)id;
        if (HasSameEndpoints(existing, connection))
            return {ConnectionError::DuplicateConnection};
        if (targetPort->cardinality == ConnectionCardinality::Single &&
            existing.targetNodeId == connection.targetNodeId &&
            existing.targetPortId == connection.targetPortId)
            return {ConnectionError::SingleInputCardinalityViolation};
    }
    return {};
}

ConnectionValidation WorkflowGraph::ValidateConnectionStructure(
    const WorkflowConnection& connection) const noexcept
{
    if (!connection.id.IsValid() || !connection.sourceNodeId.IsValid() ||
        !connection.sourcePortId.IsValid() ||
        !connection.targetNodeId.IsValid() ||
        !connection.targetPortId.IsValid())
        return {ConnectionError::MalformedId};

    const WorkflowNode* sourceNode = FindNode(connection.sourceNodeId);
    if (!sourceNode) return {ConnectionError::MissingSourceNode};
    const WorkflowNode* targetNode = FindNode(connection.targetNodeId);
    if (!targetNode) return {ConnectionError::MissingTargetNode};
    const PortDescriptor* sourcePort = sourceNode->FindPort(connection.sourcePortId);
    if (!sourcePort) return {ConnectionError::MissingSourcePort};
    const PortDescriptor* targetPort = targetNode->FindPort(connection.targetPortId);
    if (!targetPort) return {ConnectionError::MissingTargetPort};
    if (sourcePort->direction != PortDirection::Output)
        return {ConnectionError::SourcePortNotOutput};
    if (targetPort->direction != PortDirection::Input)
        return {ConnectionError::TargetPortNotInput};
    if (sourcePort->type != targetPort->type)
        return {ConnectionError::IncompatibleDataType};
    return {};
}

ConnectionValidation WorkflowGraph::AddConnection(
    WorkflowConnection connection)
{
    const ConnectionValidation validation = ValidateConnection(connection);
    if (!validation.IsValid()) return validation;
    connections_.emplace(connection.id, std::move(connection));
    return {};
}

bool WorkflowGraph::RemoveConnection(const ConnectionId& connectionId)
{
    return connections_.erase(connectionId) != 0;
}

std::size_t WorkflowGraph::NodeCount() const noexcept { return nodes_.size(); }
std::size_t WorkflowGraph::ConnectionCount() const noexcept
{
    return connections_.size();
}

const std::map<NodeId, WorkflowNode>& WorkflowGraph::Nodes() const noexcept
{
    return nodes_;
}

const std::map<ConnectionId, WorkflowConnection>&
WorkflowGraph::Connections() const noexcept
{
    return connections_;
}
}
