#pragma once

#include <compare>
#include <string>
#include <string_view>
#include <utility>

namespace Workflow
{
// Stable IDs are persisted/transported as text, but distinct tag types prevent
// accidental node/port/resource interchange at compile time.
bool IsValidStableIdText(std::string_view value) noexcept;

template <typename Tag>
class StableId
{
public:
    StableId() = default;
    explicit StableId(std::string value) : value_(std::move(value)) {}

    [[nodiscard]] const std::string& Value() const noexcept { return value_; }
    [[nodiscard]] bool IsValid() const noexcept
    {
        return IsValidStableIdText(value_);
    }

    auto operator<=>(const StableId&) const = default;

private:
    std::string value_;
};

struct NodeIdTag;
struct PortIdTag;
struct ConnectionIdTag;
struct ResourceIdTag;
struct WorkflowIdTag;

using NodeId = StableId<NodeIdTag>;
using PortId = StableId<PortIdTag>;
using ConnectionId = StableId<ConnectionIdTag>;
using ResourceId = StableId<ResourceIdTag>;
using WorkflowId = StableId<WorkflowIdTag>;
}
