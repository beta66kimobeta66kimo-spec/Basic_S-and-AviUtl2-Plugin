#pragma once

#include <compare>
#include <string>

namespace DataModel
{
struct DatasetId
{
    std::string value;
    [[nodiscard]] bool IsValid() const noexcept { return !value.empty(); }
    auto operator<=>(const DatasetId&) const = default;
};
}
