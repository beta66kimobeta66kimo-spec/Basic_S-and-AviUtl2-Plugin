#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>
#include <utility>

namespace ChartSegmentTopology
{
constexpr std::size_t kCapacity = 100;
constexpr std::uint32_t kVersion = 1;
constexpr wchar_t kHostItemName[] = L"Chart Segment Topology";

struct Storage
{
    std::uint32_t version = kVersion;
    std::uint32_t count = 0;
    std::uint8_t segmentStarts[kCapacity]{};
};

static_assert(std::is_standard_layout_v<Storage>);
static_assert(std::is_trivially_copyable_v<Storage>);
static_assert(sizeof(Storage) == 108);
static_assert(sizeof(Storage) <= 1024);

inline Storage Build(std::size_t count, const std::vector<std::uint8_t>& starts)
{
    Storage storage;
    if (count == 0 || count > kCapacity) return storage;
    storage.count = static_cast<std::uint32_t>(count);
    storage.segmentStarts[0] = 1;
    if (starts.size() == count)
        for (std::size_t index = 0; index < count; ++index)
            storage.segmentStarts[index] = starts[index] != 0 ? 1u : 0u;
    storage.segmentStarts[0] = 1;
    return storage;
}

inline bool IsValid(const Storage& storage) noexcept
{
    if (storage.version != kVersion || storage.count > kCapacity)
        return false;
    if (storage.count == 0) return true;
    if (storage.segmentStarts[0] != 1) return false;
    for (std::size_t index = 0; index < storage.count; ++index)
        if (storage.segmentStarts[index] > 1) return false;
    return true;
}

inline std::vector<std::pair<std::size_t, std::size_t>> BuildRanges(
    std::size_t count, const std::vector<std::uint8_t>& starts)
{
    std::vector<std::pair<std::size_t, std::size_t>> ranges;
    if (count == 0) return ranges;
    std::size_t begin = 0;
    for (std::size_t index = 1; index < count; ++index)
    {
        if (starts.size() == count && starts[index] != 0)
        {
            ranges.emplace_back(begin, index);
            begin = index;
        }
    }
    ranges.emplace_back(begin, count);
    return ranges;
}
}
