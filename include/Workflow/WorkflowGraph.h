#pragma once

#include "WorkflowConnection.h"
#include "WorkflowNode.h"

#include <cstddef>
#include <map>
#include <utility>

namespace Workflow
{
enum class NodeAddError
{
    None,
    InvalidNode,
    DuplicateNodeId
};

class WorkflowGraph
{
public:
    [[nodiscard]] NodeAddError AddNode(WorkflowNode node);
    [[nodiscard]] bool RemoveNode(const NodeId& nodeId);
    [[nodiscard]] bool RemovePort(
        const NodeId& nodeId, const PortId& portId);

    [[nodiscard]] WorkflowNode* FindNode(const NodeId& nodeId) noexcept;
    [[nodiscard]] const WorkflowNode* FindNode(
        const NodeId& nodeId) const noexcept;
    [[nodiscard]] const WorkflowConnection* FindConnection(
        const ConnectionId& connectionId) const noexcept;

    [[nodiscard]] ConnectionValidation ValidateConnectionStructure(
        const WorkflowConnection& connection) const noexcept;
    [[nodiscard]] ConnectionValidation ValidateConnection(
        const WorkflowConnection& connection) const noexcept;
    [[nodiscard]] ConnectionValidation AddConnection(
        WorkflowConnection connection);
    [[nodiscard]] bool RemoveConnection(
        const ConnectionId& connectionId);

    [[nodiscard]] std::size_t NodeCount() const noexcept;
    [[nodiscard]] std::size_t ConnectionCount() const noexcept;
    [[nodiscard]] const std::map<NodeId, WorkflowNode>& Nodes() const noexcept;
    [[nodiscard]] const std::map<ConnectionId, WorkflowConnection>&
        Connections() const noexcept;

private:
    std::map<NodeId, WorkflowNode> nodes_;
    std::map<ConnectionId, WorkflowConnection> connections_;
};
}
