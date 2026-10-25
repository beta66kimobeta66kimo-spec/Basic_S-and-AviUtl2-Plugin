#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace Application
{
// Host-independent application export boundary for an already-rendered BGRA
// surface.  It owns encoding only and never rebuilds chart semantics.
[[nodiscard]] bool EncodePngBgra(const std::wstring& path, int width,
    int height, const std::uint8_t* pixels, std::size_t stride) noexcept;
}
