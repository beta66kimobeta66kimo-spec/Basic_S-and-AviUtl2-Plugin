#include "Workflow/WorkflowNode.h"

#include <algorithm>
#include <utility>

namespace Workflow
{
WorkflowNode::WorkflowNode(NodeId id, std::string typeIdentity,
    std::string label, std::string name)
    : id_(std::move(id)), typeIdentity_(std::move(typeIdentity)),
      label_(std::move(label)), name_(std::move(name))
{
}

const NodeId& WorkflowNode::Id() const noexcept { return id_; }
const std::string& WorkflowNode::TypeIdentity() const noexcept { return typeIdentity_; }
const std::string& WorkflowNode::Label() const noexcept { return label_; }
const std::string& WorkflowNode::Name() const noexcept { return name_; }
const std::optional<DataReference>& WorkflowNode::Data() const noexcept { return data_; }
const std::vector<PortDescriptor>& WorkflowNode::Ports() const noexcept { return ports_; }

bool WorkflowNode::IsValid() const noexcept
{
    if (!id_.IsValid() || !IsValidStableIdText(typeIdentity_) || label_.empty())
        return false;
    if (data_ && !data_->IsValid()) return false;
    for (const PortDescriptor& port : ports_)
    {
        if (!port.IsValid() || port.ownerNodeId != id_) return false;
    }
    return true;
}

void WorkflowNode::SetLabel(std::string label) { label_ = std::move(label); }
void WorkflowNode::SetName(std::string name) { name_ = std::move(name); }

bool WorkflowNode::SetDataReference(DataReference reference)
{
    if (!reference.IsValid()) return false;
    data_ = std::move(reference);
    return true;
}

void WorkflowNode::ClearDataReference() noexcept { data_.reset(); }

bool WorkflowNode::AddPort(PortDescriptor port)
{
    if (!port.IsValid() || port.ownerNodeId != id_ || FindPort(port.id))
        return false;
    ports_.push_back(std::move(port));
    return true;
}

bool WorkflowNode::RemovePort(const PortId& portId)
{
    const auto iterator = std::find_if(ports_.begin(), ports_.end(),
        [&portId](const PortDescriptor& port) { return port.id == portId; });
    if (iterator == ports_.end()) return false;
    ports_.erase(iterator);
    return true;
}

const PortDescriptor* WorkflowNode::FindPort(
    const PortId& portId) const noexcept
{
    const auto iterator = std::find_if(ports_.begin(), ports_.end(),
        [&portId](const PortDescriptor& port) { return port.id == portId; });
    return iterator == ports_.end() ? nullptr : &*iterator;
}
}
