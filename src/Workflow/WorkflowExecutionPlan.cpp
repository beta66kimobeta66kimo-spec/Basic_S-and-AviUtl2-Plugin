#include "Workflow/WorkflowExecutionPlan.h"

#include <map>
#include <set>
#include <vector>

namespace Workflow
{
WorkflowExecutionPlan BuildExecutionPlan(const WorkflowGraph& graph,
    std::optional<NodeId> target)
{
    WorkflowExecutionPlan plan;
    plan.target = target;
    if (target && !target->IsValid())
    {
        plan.error = PlanError::MalformedTarget;
        return plan;
    }
    if (target && !graph.FindNode(*target))
    {
        plan.error = PlanError::MissingTargetNode;
        return plan;
    }

    std::set<NodeId> selected;
    if (target)
    {
        selected.insert(*target);
        std::vector<NodeId> pending{*target};
        while (!pending.empty())
        {
            const NodeId current = pending.back();
            pending.pop_back();
            for (const auto& [connectionId, connection] : graph.Connections())
            {
                (void)connectionId;
                if (connection.targetNodeId == current &&
                    selected.insert(connection.sourceNodeId).second)
                    pending.push_back(connection.sourceNodeId);
            }
        }
    }
    else
    {
        for (const auto& [nodeId, node] : graph.Nodes())
        {
            (void)node;
            selected.insert(nodeId);
        }
    }

    std::map<NodeId, std::size_t> indegree;
    std::map<NodeId, std::vector<NodeId>> downstream;
    for (const NodeId& nodeId : selected) indegree.emplace(nodeId, 0);

    std::map<std::pair<NodeId, PortId>, std::size_t> inputCounts;
    for (const auto& [connectionId, connection] : graph.Connections())
    {
        (void)connectionId;
        if (!selected.contains(connection.sourceNodeId) ||
            !selected.contains(connection.targetNodeId)) continue;
        if (!graph.ValidateConnectionStructure(connection).IsValid())
        {
            plan.error = PlanError::InvalidConnection;
            return plan;
        }
        const WorkflowNode* targetNode = graph.FindNode(connection.targetNodeId);
        const PortDescriptor* targetPort = targetNode->FindPort(connection.targetPortId);
        const auto key = std::make_pair(connection.targetNodeId,
            connection.targetPortId);
        const std::size_t count = ++inputCounts[key];
        if (targetPort->cardinality == ConnectionCardinality::Single && count > 1)
        {
            plan.error = PlanError::CardinalityViolation;
            return plan;
        }
        downstream[connection.sourceNodeId].push_back(connection.targetNodeId);
        ++indegree[connection.targetNodeId];
    }

    std::set<NodeId> ready;
    for (const auto& [nodeId, count] : indegree)
        if (count == 0) ready.insert(nodeId);

    while (!ready.empty())
    {
        const NodeId nodeId = *ready.begin();
        ready.erase(ready.begin());
        plan.order.push_back(nodeId);
        for (const NodeId& dependent : downstream[nodeId])
        {
            std::size_t& count = indegree[dependent];
            if (--count == 0) ready.insert(dependent);
        }
    }

    if (plan.order.size() != selected.size())
    {
        plan.error = PlanError::CycleDetected;
        plan.order.clear();
        for (const auto& [nodeId, count] : indegree)
            if (count != 0) plan.cycleNodes.push_back(nodeId);
    }
    return plan;
}
}
