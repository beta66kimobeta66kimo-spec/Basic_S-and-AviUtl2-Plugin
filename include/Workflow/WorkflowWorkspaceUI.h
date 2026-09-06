#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace Workflow::WorkspaceUI
{
using Color = std::uint32_t;
inline constexpr Color Rgb(unsigned red, unsigned green, unsigned blue) noexcept
{
    return (red & 0xffu) | ((green & 0xffu) << 8u) |
        ((blue & 0xffu) << 16u);
}
inline constexpr Color Background = Rgb(28, 31, 38);
inline constexpr Color Panel = Rgb(35, 38, 45);
inline constexpr Color Input = Rgb(42, 46, 55);
inline constexpr Color Header = Rgb(48, 53, 63);
inline constexpr Color Border = Rgb(75, 80, 92);
inline constexpr Color Text = Rgb(230, 233, 239);
inline constexpr Color SecondaryText = Rgb(157, 166, 180);
inline constexpr Color DisabledText = Rgb(105, 112, 124);
inline constexpr Color Accent = Rgb(86, 156, 255);
inline constexpr Color Error = Rgb(245, 125, 125);
inline constexpr Color ControlBackground = Input;
inline constexpr Color ControlBorder = Border;
inline constexpr Color Hover = Rgb(58, 65, 78);
inline constexpr Color Pressed = Rgb(55, 68, 88);
inline constexpr Color Selected = Rgb(58, 75, 104);

enum class SemanticColor
{
    NormalText,
    SecondaryText,
    DisabledText,
    AccentText,
    ErrorText,
    ControlBackground,
    ControlBorder,
    Hover,
    Pressed,
    Selected
};

struct SemanticToggleState
{
    bool value = false;
    bool enabled = true;
};

// A Workflow toggle is a view over typed draft state. Activation changes the
// typed value only when the view is enabled; HWND check state is never the
// canonical owner.
[[nodiscard]] inline constexpr bool ActivateSemanticToggle(
    SemanticToggleState& state) noexcept
{
    if (!state.enabled) return false;
    state.value = !state.value;
    return true;
}

// File-pickers are transient views over the typed Workflow draft. A cancelled
// picker must not mutate either the path or the enabled flag.
[[nodiscard]] inline bool ApplyBackgroundImageSelection(
    std::wstring& path, int& enabled, std::wstring_view selectedPath,
    bool accepted)
{
    if (!accepted || selectedPath.empty()) return false;
    path.assign(selectedPath);
    enabled = 1;
    return true;
}

[[nodiscard]] inline constexpr Color ResolveSemanticColor(
    SemanticColor role) noexcept
{
    switch (role)
    {
    case SemanticColor::NormalText: return Text;
    case SemanticColor::SecondaryText: return SecondaryText;
    case SemanticColor::DisabledText: return DisabledText;
    case SemanticColor::AccentText: return Accent;
    case SemanticColor::ErrorText: return Error;
    case SemanticColor::ControlBackground: return ControlBackground;
    case SemanticColor::ControlBorder: return ControlBorder;
    case SemanticColor::Hover: return Hover;
    case SemanticColor::Pressed: return Pressed;
    case SemanticColor::Selected: return Selected;
    default: return Text;
    }
}

// Canonical editor colors are packed as 0x00RRGGBB. Win32 COLORREF is
// 0x00BBGGRR; keep conversion independent of owner-draw button captions.
inline constexpr std::uint32_t ColorRefFromTypedRgb(
    std::uint32_t typedRgb) noexcept
{
    return ((typedRgb >> 16u) & 0xffu) | (typedRgb & 0x00ff00u) |
        ((typedRgb & 0xffu) << 16u);
}

inline constexpr std::uint32_t TypedRgbFromColorRef(
    std::uint32_t colorRef) noexcept
{
    return ((colorRef & 0xffu) << 16u) | (colorRef & 0x00ff00u) |
        ((colorRef >> 16u) & 0xffu);
}

inline int Scale(int logicalPixels, int dpi) noexcept
{
    const int safeDpi = dpi > 0 ? dpi : 96;
    return (logicalPixels * safeDpi + 48) / 96;
}

inline constexpr bool CanvasOwnsMiddleGesture(bool workflowTabActive,
    bool pointInsideCanvas) noexcept
{
    return workflowTabActive && pointInsideCanvas;
}
}
