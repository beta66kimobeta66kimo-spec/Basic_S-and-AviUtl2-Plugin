#include "Workflow/VisualProjectionContextResolver.h"

#include "Workflow/VisualModifierWorkflowNode.h"

#include <algorithm>
#include <functional>
#include <set>

namespace Workflow
{
namespace
{
bool IsCanonicalVisualOwner(const WorkflowNode& node) noexcept
{
    return node.TypeIdentity() == "chart" ||
        node.TypeIdentity() == "function" ||
        node.TypeIdentity() == "heatmap" ||
        node.TypeIdentity() == "visual";
}

bool IsVisualModifier(const WorkflowNode& node) noexcept
{
    return node.TypeIdentity() == "style" ||
        node.TypeIdentity() == "animation" ||
        node.TypeIdentity() == "statistics" ||
        node.TypeIdentity() == "transition";
}

bool AllowsMultipleVisualInputs(const WorkflowNode& node) noexcept
{
    return node.TypeIdentity() == "style" ||
        node.TypeIdentity() == "animation" ||
        node.TypeIdentity() == "transition";
}

bool IsValidVisualConnection(const WorkflowGraph& graph,
    const WorkflowNode& target, const WorkflowConnection& connection) noexcept
{
    const WorkflowNode* source = graph.FindNode(connection.sourceNodeId);
    const PortDescriptor* sourcePort = source
        ? source->FindPort(connection.sourcePortId) : nullptr;
    const PortDescriptor* targetPort = target.FindPort(connection.targetPortId);
    return source && sourcePort && targetPort &&
        sourcePort->direction == PortDirection::Output &&
        targetPort->direction == PortDirection::Input &&
        sourcePort->type == ValueType::VisualOutput &&
        targetPort->type == ValueType::VisualOutput;
}
}

VisualTargetSetResolution ResolveVisualTargetSet(
    const WorkflowGraph& graph, const NodeId& requestedNodeId) noexcept
{
    VisualTargetSetResolution result;
    result.requestedNodeId = requestedNodeId;
    if (!requestedNodeId.IsValid())
    {
        result.status = VisualProjectionResolutionStatus::InvalidType;
        return result;
    }

    std::set<NodeId> activePath;
    std::set<NodeId> traversed;
    std::set<NodeId> owners;
    std::function<bool(const NodeId&)> visit = [&](const NodeId& current)
    {
        if (activePath.contains(current))
        {
            result.status = VisualProjectionResolutionStatus::Cycle;
            return false;
        }
        if (traversed.contains(current)) return true;
        activePath.insert(current);
        traversed.insert(current);
        result.upstreamChain.push_back(current);

        const WorkflowNode* node = graph.FindNode(current);
        if (!node)
        {
            result.status = VisualProjectionResolutionStatus::Missing;
            return false;
        }
        if (IsCanonicalVisualOwner(*node))
        {
            owners.insert(current);
            activePath.erase(current);
            return true;
        }
        if (!IsVisualModifier(*node))
        {
            result.status = VisualProjectionResolutionStatus::InvalidType;
            return false;
        }

        std::vector<const WorkflowConnection*> upstream;
        for (const auto& [connectionId, connection] : graph.Connections())
        {
            (void)connectionId;
            if (connection.targetNodeId == current &&
                (connection.targetPortId == kVisualModifierInputPortId ||
                 (node->TypeIdentity() == "transition" &&
                  (connection.targetPortId.Value() == "visual.a" ||
                   connection.targetPortId.Value() == "visual.b"))))
                upstream.push_back(&connection);
        }
        if (upstream.empty())
        {
            result.status = VisualProjectionResolutionStatus::Missing;
            return false;
        }
        std::sort(upstream.begin(), upstream.end(),
            [](const WorkflowConnection* left,
               const WorkflowConnection* right)
            {
                if (left->sourceNodeId != right->sourceNodeId)
                    return left->sourceNodeId < right->sourceNodeId;
                if (left->sourcePortId != right->sourcePortId)
                    return left->sourcePortId < right->sourcePortId;
                return left->id < right->id;
            });
        if (!AllowsMultipleVisualInputs(*node) && upstream.size() != 1)
        {
            result.status = VisualProjectionResolutionStatus::Ambiguous;
            for (const WorkflowConnection* connection : upstream)
                result.candidateOwnerNodeIds.push_back(connection->sourceNodeId);
            std::sort(result.candidateOwnerNodeIds.begin(),
                result.candidateOwnerNodeIds.end());
            result.candidateOwnerNodeIds.erase(std::unique(
                result.candidateOwnerNodeIds.begin(),
                result.candidateOwnerNodeIds.end()),
                result.candidateOwnerNodeIds.end());
            return false;
        }

        for (const WorkflowConnection* connection : upstream)
        {
            if (!IsValidVisualConnection(graph, *node, *connection))
            {
                result.status = VisualProjectionResolutionStatus::InvalidType;
                return false;
            }
            if (!visit(connection->sourceNodeId)) return false;
        }
        activePath.erase(current);
        return true;
    };

    if (!visit(requestedNodeId)) return result;
    result.ownerNodeIds.assign(owners.begin(), owners.end());
    result.candidateOwnerNodeIds = result.ownerNodeIds;
    if (result.ownerNodeIds.empty())
        result.status = VisualProjectionResolutionStatus::Missing;
    else result.status = VisualProjectionResolutionStatus::Resolved;
    return result;
}

VisualProjectionContextResolution ResolveVisualProjectionContext(
    const WorkflowGraph& graph, const NodeId& requestedNodeId) noexcept
{
    const auto targets = ResolveVisualTargetSet(graph, requestedNodeId);
    VisualProjectionContextResolution result;
    result.requestedNodeId = requestedNodeId;
    result.status = targets.status;
    result.upstreamChain = targets.upstreamChain;
    result.candidateOwnerNodeIds = targets.candidateOwnerNodeIds;
    if (!targets.IsResolved()) return result;
    if (targets.ownerNodeIds.size() != 1)
    {
        result.status = VisualProjectionResolutionStatus::Ambiguous;
        return result;
    }
    result.ownerNodeId = targets.ownerNodeIds.front();
    result.status = VisualProjectionResolutionStatus::Resolved;
    return result;
}
}
