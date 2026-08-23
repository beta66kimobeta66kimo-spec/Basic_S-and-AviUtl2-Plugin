#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace ColorRules
{
enum class ColorMode : uint32_t { Custom = 0, Unified = 1, Palette = 2, GradientByIndex = 3, GradientByValue = 4 };
struct ColorRuleState
{
    ColorMode mode = ColorMode::Custom;
    uint32_t unifiedColor = 0x003769B9;
    uint32_t palette = 0;
    uint32_t gradientStartColor = 0x003769B9;
    uint32_t gradientEndColor = 0x00DB7342;
};
enum class OpacityMode : uint32_t { Custom = 0, Unified = 1, ByIndex = 2, ByValue = 3, CenterEmphasis = 4, EdgeEmphasis = 5 };
struct OpacityRuleState { OpacityMode mode = OpacityMode::Custom; int unifiedOpacity = 100, indexStartOpacity = 100, indexEndOpacity = 100, valueMinOpacity = 100, valueMaxOpacity = 100, centerOpacity = 100, edgeOpacity = 100; };

inline uint32_t PaletteColor(uint32_t palette, size_t index)
{
    static constexpr uint32_t defaults[] = { 0x003769B9, 0x00DB7342, 0x00499A73, 0x00AA63B5, 0x00CAA63E };
    static constexpr uint32_t warm[] = { 0x00C83E3E, 0x00E67E22, 0x00F1C40F, 0x00D35400, 0x009B59B6 };
    static constexpr uint32_t cool[] = { 0x001F77B4, 0x0017BECF, 0x002CA02C, 0x009467BD, 0x000E5A8A };
    static constexpr uint32_t monochrome[] = { 0x001A1A1A, 0x004D4D4D, 0x00808080, 0x00B3B3B3, 0x00E0E0E0 };
    const uint32_t* colors = defaults; size_t count = std::size(defaults);
    if (palette == 1) { colors = warm; count = std::size(warm); }
    else if (palette == 2) { colors = cool; count = std::size(cool); }
    else if (palette == 3) { colors = monochrome; count = std::size(monochrome); }
    return colors[index % count];
}

inline uint32_t LerpRgb(uint32_t start, uint32_t end, double t)
{
    t = std::clamp(t, 0.0, 1.0);
    const auto channel = [t](uint32_t a, uint32_t b) { return static_cast<uint32_t>(a + (b - a) * t + .5); };
    return (channel((start >> 16) & 255, (end >> 16) & 255) << 16) | (channel((start >> 8) & 255, (end >> 8) & 255) << 8) | channel(start & 255, end & 255);
}

template <typename Point>
uint32_t ResolveDataColor(const ColorRuleState& rule, const std::vector<Point>& data, size_t index)
{
    if (index >= data.size()) return 0;
    if (rule.mode == ColorMode::Custom) return data[index].color;
    if (rule.mode == ColorMode::Unified) return rule.unifiedColor;
    if (rule.mode == ColorMode::Palette) return PaletteColor(rule.palette, index);
    if (rule.mode == ColorMode::GradientByIndex) return LerpRgb(rule.gradientStartColor, rule.gradientEndColor, data.size() <= 1 ? 0.0 : static_cast<double>(index) / (data.size() - 1));
    float low = data[0].value, high = data[0].value;
    for (const Point& point : data) { low = (std::min)(low, point.value); high = (std::max)(high, point.value); }
    return LerpRgb(rule.gradientStartColor, rule.gradientEndColor, high == low ? .5 : (data[index].value - low) / (high - low));
}

template <typename Point>
int ResolveDataOpacity(const OpacityRuleState& rule, const std::vector<Point>& data, size_t index)
{
    if (index >= data.size()) return 0;
    const auto lerp = [](int a, int b, double t) { return static_cast<int>(a + (b - a) * std::clamp(t, 0.0, 1.0) + .5); };
    if (rule.mode == OpacityMode::Custom) return data[index].opacity;
    if (rule.mode == OpacityMode::Unified) return rule.unifiedOpacity;
    const double x = data.size() <= 1 ? 0.0 : static_cast<double>(index) / (data.size() - 1);
    if (rule.mode == OpacityMode::ByIndex) return lerp(rule.indexStartOpacity, rule.indexEndOpacity, x);
    if (rule.mode == OpacityMode::CenterEmphasis) return lerp(rule.edgeOpacity, rule.centerOpacity, 1.0 - std::abs(2.0 * x - 1.0));
    if (rule.mode == OpacityMode::EdgeEmphasis) return lerp(rule.centerOpacity, rule.edgeOpacity, std::abs(2.0 * x - 1.0));
    float low = data[0].value, high = data[0].value; for (const Point& p : data) { low = (std::min)(low,p.value); high = (std::max)(high,p.value); }
    return lerp(rule.valueMinOpacity, rule.valueMaxOpacity, high == low ? .5 : (data[index].value-low)/(high-low));
}

inline uint32_t PackColorOpacity(uint32_t color, int opacity) { return (static_cast<uint32_t>((std::clamp)(opacity,0,100) * 255 + 50) / 100 << 24) | (color & 0x00FFFFFF); }
inline uint32_t UnpackColor(uint32_t packed) { return packed & 0x00FFFFFF; }
inline int UnpackOpacity(uint32_t packed) { return static_cast<int>(((packed >> 24) * 100 + 127) / 255); }
}
