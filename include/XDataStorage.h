#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace XData
{
constexpr std::size_t kCapacity = 100;
constexpr std::uint32_t kStorageVersion = 1;

enum class Mode : int
{
    Ordinal = 0,
    Explicit = 1
};

struct SerializedXData100
{
    std::uint32_t version = kStorageVersion;
    std::uint32_t count = 0;
    double values[kCapacity]{};
};

static_assert(std::is_standard_layout_v<SerializedXData100>);
static_assert(std::is_trivially_copyable_v<SerializedXData100>);
static_assert(sizeof(SerializedXData100) == 808);
static_assert(sizeof(SerializedXData100) <= 1024);

inline std::array<double, kCapacity> MakeOrdinalValues() noexcept
{
    std::array<double, kCapacity> values{};
    for (std::size_t index = 0; index < values.size(); ++index)
        values[index] = static_cast<double>(index);
    return values;
}

struct State
{
    Mode mode = Mode::Ordinal;
    std::array<double, kCapacity> values = MakeOrdinalValues();
};

inline bool IsValidMode(Mode mode) noexcept
{
    return mode == Mode::Ordinal || mode == Mode::Explicit;
}

inline bool ValidateActiveValues(const State& state, std::size_t activeCount) noexcept
{
    if (!IsValidMode(state.mode) || activeCount == 0 || activeCount > kCapacity)
        return false;
    if (state.mode == Mode::Ordinal)
        return true;
    for (std::size_t index = 0; index < activeCount; ++index)
        if (!std::isfinite(state.values[index])) return false;
    return true;
}

inline bool HasActiveValueMutation(
    const State& before, const State& after, std::size_t activeCount) noexcept
{
    if (activeCount == 0 || activeCount > kCapacity ||
        before.mode != Mode::Explicit || after.mode != Mode::Explicit)
        return false;
    for (std::size_t index = 0; index < activeCount; ++index)
        if (before.values[index] != after.values[index]) return true;
    return false;
}

inline bool HasRuntimeGeometryChange(
    const State& before, std::size_t beforeCount,
    const State& after, std::size_t afterCount) noexcept
{
    if (before.mode != after.mode || beforeCount != afterCount) return true;
    return HasActiveValueMutation(before, after, afterCount);
}

inline bool IsValidStorage(const SerializedXData100& storage) noexcept
{
    if (storage.version != kStorageVersion || storage.count == 0 || storage.count > kCapacity)
        return false;
    for (std::size_t index = 0; index < storage.count; ++index)
        if (!std::isfinite(storage.values[index])) return false;
    return true;
}
}
