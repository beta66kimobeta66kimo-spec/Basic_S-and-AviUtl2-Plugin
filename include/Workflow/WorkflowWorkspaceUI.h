#pragma once

#include <cstdint>
#include <cmath>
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
inline constexpr Color Background = Rgb(36, 35, 43);
inline constexpr Color Panel = Rgb(48, 45, 56);
inline constexpr Color Input = Rgb(43, 40, 51);
inline constexpr Color Header = Rgb(55, 51, 63);
inline constexpr Color Border = Rgb(72, 66, 79);
inline constexpr Color Text = Rgb(232, 228, 237);
inline constexpr Color SecondaryText = Rgb(184, 176, 195);
inline constexpr Color DisabledText = Rgb(163, 154, 170);
inline constexpr Color Accent = Rgb(189, 171, 210);
inline constexpr Color Error = Rgb(239, 155, 170);
inline constexpr Color ControlBackground = Rgb(43, 40, 51);
inline constexpr Color ControlBorder = Rgb(133, 121, 143);
inline constexpr Color Hover = Rgb(64, 57, 75);
inline constexpr Color Pressed = Rgb(80, 68, 93);
inline constexpr Color Selected = Rgb(75, 62, 90);

enum class ThemeMode
{
    Dark,
    Light
};

// Shared semantic palette; legacy constants remain the default dark values.
struct DesignTokens
{
    Color windowBackground{};
    Color canvasBackground{};
    Color panelSurface{};
    Color elevatedSurface{};
    Color inputSurface{};
    Color border{};
    Color separator{};
    Color primaryText{};
    Color secondaryText{};
    Color disabledText{};
    Color accent{};
    Color hover{};
    Color pressed{};
    Color selected{};
    Color focus{};
    Color error{};
    Color warning{};
    Color controlBorder{};
    Color onAccent{};
    Color success{};
};

inline constexpr DesignTokens DarkDesignTokens{
    Rgb(36, 35, 43),
    Rgb(41, 39, 48),
    Rgb(48, 45, 56),
    Rgb(55, 51, 63),
    Rgb(43, 40, 51),
    Rgb(72, 66, 79),
    Rgb(72, 66, 79),
    Rgb(232, 228, 237),
    Rgb(184, 176, 195),
    Rgb(163, 154, 170),
    Rgb(189, 171, 210),
    Rgb(64, 57, 75),
    Rgb(80, 68, 93),
    Rgb(75, 62, 90),
    Rgb(197, 175, 224),
    Rgb(239, 155, 170),
    Rgb(215, 183, 120),
    Rgb(133, 121, 143),
    Rgb(41, 34, 51),
    Rgb(155, 195, 171)};

inline constexpr DesignTokens LightDesignTokens{
    Rgb(238, 237, 242),
    Rgb(247, 246, 249),
    Rgb(243, 242, 246),
    Rgb(250, 249, 252),
    Rgb(248, 247, 250),
    Rgb(212, 208, 220),
    Rgb(212, 208, 220),
    Rgb(48, 45, 57),
    Rgb(104, 99, 114),
    Rgb(120, 114, 127),
    Rgb(104, 87, 128),
    Rgb(231, 227, 238),
    Rgb(219, 211, 230),
    Rgb(224, 216, 237),
    Rgb(119, 96, 143),
    Rgb(161, 63, 80),
    Rgb(128, 94, 38),
    Rgb(138, 132, 150),
    Rgb(250, 248, 255),
    Rgb(65, 105, 84)};

[[nodiscard]] inline constexpr const DesignTokens& ResolveDesignTokens(
    ThemeMode mode) noexcept
{
    return mode == ThemeMode::Light ? LightDesignTokens : DarkDesignTokens;
}

struct DesignMetrics
{
    int spacingSmall = 4;
    int spacing = 8;
    int spacingLarge = 12;
    int panelPadding = 16;
    int cornerRadius = 6;
    int controlHeight = 32;
    int compactControlHeight = 28;
    int iconSize = 16;
    int rowHeight = 36;
    int toolbarHeight = 44;
    int navigationHeight = 36;
};

inline constexpr DesignMetrics Metrics{};
enum class Density { Comfortable, Compact };
[[nodiscard]] inline constexpr DesignMetrics ResolveMetrics(Density density) noexcept
{
    DesignMetrics result;
    if (density == Density::Compact) {
        result.panelPadding=12; result.spacingLarge=8; result.controlHeight=28;
        result.rowHeight=28; result.toolbarHeight=36; result.navigationHeight=30;
    }
    return result;
}
// Presentation preferences live on the UI thread, outside document persistence.
namespace Current {
inline ThemeMode theme = ThemeMode::Dark;
inline Density density = Density::Comfortable;
inline DesignTokens tokens = DarkDesignTokens;
inline DesignMetrics metrics = Metrics;
inline const Color& Background = tokens.windowBackground;
inline const Color& Panel = tokens.panelSurface;
inline const Color& Input = tokens.inputSurface;
inline const Color& Header = tokens.elevatedSurface;
inline const Color& Border = tokens.border;
inline const Color& Text = tokens.primaryText;
inline const Color& SecondaryText = tokens.secondaryText;
inline const Color& DisabledText = tokens.disabledText;
inline const Color& Accent = tokens.accent;
inline const Color& Error = tokens.error;
inline const Color& ControlBackground = tokens.inputSurface;
inline const Color& ControlBorder = tokens.controlBorder;
inline const Color& Hover = tokens.hover;
inline const Color& Pressed = tokens.pressed;
inline const Color& Selected = tokens.selected;
inline const Color& Focus = tokens.focus;
inline const Color& OnAccent = tokens.onAccent;
inline const Color& Canvas = tokens.canvasBackground;
inline const Color& Success = tokens.success;
inline const Color& Warning = tokens.warning;
inline void SetTheme(ThemeMode value) noexcept { theme=value; tokens=ResolveDesignTokens(value); }
inline void SetDensity(Density value) noexcept { density=value; metrics=ResolveMetrics(value); }
}


[[nodiscard]] inline double SrgbLinear(unsigned component) noexcept
{
    const double value=static_cast<double>(component)/255.0;
    return value<=0.04045?value/12.92:
        std::pow((value+0.055)/1.055,2.4);
}

[[nodiscard]] inline double RelativeLuminance(Color color) noexcept
{
    return 0.2126*SrgbLinear(color&0xffu)+
        0.7152*SrgbLinear((color>>8u)&0xffu)+
        0.0722*SrgbLinear((color>>16u)&0xffu);
}

[[nodiscard]] inline double ContrastRatio(Color first,Color second) noexcept
{
    const double a=RelativeLuminance(first),b=RelativeLuminance(second);
    return (a>b?(a+0.05)/(b+0.05):(b+0.05)/(a+0.05));
}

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
