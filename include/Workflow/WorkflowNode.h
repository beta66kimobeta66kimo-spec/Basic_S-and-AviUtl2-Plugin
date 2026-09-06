#pragma once

#include "WorkflowPort.h"

#include <optional>
#include <string>
#include <vector>

namespace Workflow
{
class WorkflowNode
{
public:
    WorkflowNode(NodeId id, std::string typeIdentity,
        std::string label, std::string name);

    [[nodiscard]] const NodeId& Id() const noexcept;
    [[nodiscard]] const std::string& TypeIdentity() const noexcept;
    [[nodiscard]] const std::string& Label() const noexcept;
    [[nodiscard]] const std::string& Name() const noexcept;
    [[nodiscard]] const std::optional<DataReference>& Data() const noexcept;
    [[nodiscard]] const std::vector<PortDescriptor>& Ports() const noexcept;
    [[nodiscard]] bool IsValid() const noexcept;

    void SetLabel(std::string label);
    void SetName(std::string name);
    bool SetDataReference(DataReference reference);
    void ClearDataReference() noexcept;

    bool AddPort(PortDescriptor port);
    bool RemovePort(const PortId& portId);
    [[nodiscard]] const PortDescriptor* FindPort(
        const PortId& portId) const noexcept;

private:
    NodeId id_;
    std::string typeIdentity_;
    std::string label_;
    std::string name_;
    std::optional<DataReference> data_;
    std::vector<PortDescriptor> ports_;
};
}
