#include "Animation/AnimationRefinement.h"
#include "Rendering/RgbaSurface.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace Animation
{
namespace
{
struct DirectionalFrontier
{
    double dx{}, dy{}, threshold{};
};

bool BuildFrontier(int width, int height, double progress,
    double angleDegrees, DirectionalFrontier& output) noexcept
{
    if (width <= 0 || height <= 0 || !std::isfinite(progress) ||
        !std::isfinite(angleDegrees)) return false;
    constexpr double pi = 3.14159265358979323846;
    const double radians = NormalizeAngleDegrees(angleDegrees) * pi / 180.0;
    output.dx = std::cos(radians);
    output.dy = -std::sin(radians);
    const double maxX = static_cast<double>(width - 1);
    const double maxY = static_cast<double>(height - 1);
    const double corners[4]{0.0, output.dx * maxX, output.dy * maxY,
        output.dx * maxX + output.dy * maxY};
    const auto [minimum, maximum] = std::minmax_element(
        std::begin(corners), std::end(corners));
    output.threshold = *minimum + (*maximum - *minimum) *
        std::clamp(progress, 0.0, 1.0);
    return true;
}

bool IsRevealed(const DirectionalFrontier& frontier, int x, int y) noexcept
{
    return frontier.dx * x + frontier.dy * y <= frontier.threshold;
}
}

double NormalizeAngleDegrees(double angle) noexcept
{
    if (!std::isfinite(angle)) return 0.0;
    angle = std::fmod(angle, 360.0);
    return angle < 0.0 ? angle + 360.0 : angle;
}

bool ApplyDirectionalReveal(std::span<std::uint32_t> pixels, int width,
    int height, double progress, double angleDegrees,
    std::uint32_t hiddenBackground) noexcept
{
    if (width <= 0 || height <= 0 ||
        pixels.size() != static_cast<std::size_t>(width) * height ||
        !std::isfinite(progress) || !std::isfinite(angleDegrees)) return false;
    const double p = std::clamp(progress, 0.0, 1.0);
    if (p >= 1.0) return true;
    if (p <= 0.0)
    { std::fill(pixels.begin(), pixels.end(), hiddenBackground); return true; }
    DirectionalFrontier frontier;
    if (!BuildFrontier(width, height, p, angleDegrees, frontier)) return false;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            if (!IsRevealed(frontier, x, y))
                pixels[static_cast<std::size_t>(y) * width + x] =
                    hiddenBackground;
    return true;
}

bool ApplyDirectionalReveal(Rendering::RgbaSurface& surface,
    double progress, double angleDegrees) noexcept
{
    const int width = surface.Width();
    const int height = surface.Height();
    if (width <= 0 || height <= 0 || !std::isfinite(progress) ||
        !std::isfinite(angleDegrees)) return false;
    const double p = std::clamp(progress, 0.0, 1.0);
    if (p >= 1.0) return true;
    if (p <= 0.0) {
        surface.Clear({0, 0, 0, 0});
        return true;
    }
    DirectionalFrontier frontier;
    if (!BuildFrontier(width, height, p, angleDegrees, frontier)) return false;
    Rendering::RgbaSurface masked;
    if (!masked.Resize(width, height)) return false;
    masked.Clear({0, 0, 0, 0});
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            if (IsRevealed(frontier, x, y))
                masked.BlendPixel(x, y, surface.Pixel(x, y));
    surface = std::move(masked);
    return true;
}

bool ComposeDirectionalDataReveal(
    std::span<const std::uint32_t> staticPixels,
    std::span<const std::uint32_t> fullPixels,
    std::span<std::uint32_t> output, int width, int height,
    double progress, double angleDegrees) noexcept
{
    const std::size_t count = width > 0 && height > 0
        ? static_cast<std::size_t>(width) * height : 0;
    if (count == 0 || staticPixels.size() != count ||
        fullPixels.size() != count || output.size() != count) return false;
    if (!std::isfinite(progress) || !std::isfinite(angleDegrees)) return false;
    if (progress <= 0.0) { std::copy(staticPixels.begin(), staticPixels.end(),
        output.begin()); return true; }
    if (progress >= 1.0) { std::copy(fullPixels.begin(), fullPixels.end(),
        output.begin()); return true; }
    DirectionalFrontier frontier;
    if (!BuildFrontier(width, height, progress, angleDegrees, frontier))
        return false;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const auto index = static_cast<std::size_t>(y) * width + x;
            output[index] = IsRevealed(frontier, x, y)
                ? fullPixels[index] : staticPixels[index];
        }
    return true;
}

bool ComposeDirectionalDataReveal(
    const Rendering::RgbaSurface& staticFrame,
    const Rendering::RgbaSurface& fullFrame,
    Rendering::RgbaSurface& output, double progress,
    double angleDegrees) noexcept
{
    const int width = staticFrame.Width(), height = staticFrame.Height();
    if (width <= 0 || height <= 0 || fullFrame.Width() != width ||
        fullFrame.Height() != height) return false;
    if (!std::isfinite(progress) || !std::isfinite(angleDegrees)) return false;
    if (progress <= 0.0) { output = staticFrame; return true; }
    if (progress >= 1.0) { output = fullFrame; return true; }
    DirectionalFrontier frontier;
    if (!BuildFrontier(width, height, progress, angleDegrees, frontier) ||
        !output.Resize(width, height)) return false;
    output.Clear({0, 0, 0, 0});
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            output.BlendPixel(x, y, IsRevealed(frontier, x, y)
                ? fullFrame.Pixel(x, y) : staticFrame.Pixel(x, y));
    return true;
}

MorphCompatibility InterpolateStableMorph(ChartType chart,
    std::span<const StableMorphPoint> source,
    std::span<const StableMorphPoint> destination, double progress,
    std::vector<StableMorphPoint>& output) noexcept
{
    output.clear();
    if (chart != ChartType::Bar && chart != ChartType::Line &&
        chart != ChartType::Area) return MorphCompatibility::UnsupportedChart;
    if (!std::isfinite(progress) || source.size() != destination.size())
        return MorphCompatibility::GeometryMismatch;
    std::unordered_map<std::string, const StableMorphPoint*> target;
    target.reserve(destination.size());
    for (const auto& point : destination)
        if (point.identity.empty() || !target.emplace(point.identity, &point).second)
            return MorphCompatibility::IdentityMismatch;
    output.reserve(source.size());
    const double t = std::clamp(progress, 0.0, 1.0);
    for (const auto& point : source)
    {
        const auto found = target.find(point.identity);
        if (point.identity.empty() || found == target.end())
        { output.clear(); return MorphCompatibility::IdentityMismatch; }
        const auto& end = *found->second;
        output.push_back({point.identity,
            point.x + (end.x - point.x) * t,
            point.y + (end.y - point.y) * t});
    }
    return MorphCompatibility::Compatible;
}

std::vector<AnimationCompatibilityEntry> BuildAnimationCompatibilityMatrix()
{
    std::vector<AnimationCompatibilityEntry> result;
    result.reserve(kSupportedChartTypes.size());
    for (const auto& descriptor : kSupportedChartTypes)
    {
        const auto capabilities = GetAnimationCapabilities({descriptor.type,
            CapabilityVariant::Default});
        const bool stagger = descriptor.type == ChartType::Bar ||
            descriptor.type == ChartType::Scatter ||
            descriptor.type == ChartType::Violin ||
            descriptor.type == ChartType::CorrelationMatrix;
        const bool morph = descriptor.type == ChartType::Bar ||
            descriptor.type == ChartType::Line ||
            descriptor.type == ChartType::Area;
        result.push_back({descriptor.type, capabilities, stagger,
            capabilities.Supports(SemanticRevealMode::Sweep), morph});
    }
    return result;
}
}
