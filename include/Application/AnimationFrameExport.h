#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace Application
{
enum class PreviewFrameRate { Auto = 0, Fps30 = 30, Fps60 = 60, Fps120 = 120 };
[[nodiscard]] constexpr int PreviewWakeIntervalMilliseconds(
    PreviewFrameRate rate) noexcept
{
    // Auto is a bounded high-refresh request policy.  It never becomes the
    // animation clock; elapsed monotonic time remains authoritative.
    return rate == PreviewFrameRate::Auto ? 8 :
        (1000 + static_cast<int>(rate) - 1) / static_cast<int>(rate);
}
[[nodiscard]] constexpr int ExportFrameRateValue(PreviewFrameRate rate) noexcept
{ return rate == PreviewFrameRate::Auto ? 60 : static_cast<int>(rate); }
enum class AnimationExportFormat { PngSequence, AnimatedGif, Mp4H264 };
enum class AnimationExportStatus
{
    Success, InvalidRequest, Cancelled, RenderFailed, EncoderNotFound,
    EncoderFailed, IoError
};

struct AnimationFramePlan
{
    int width = 0, height = 0, fps = 30;
    double durationSeconds = 3.0;
    std::size_t frameCount = 0;
};

struct AnimationExportRequest
{
    AnimationExportFormat format = AnimationExportFormat::PngSequence;
    std::filesystem::path output;
    std::filesystem::path encoderExecutable;
    int width = 0, height = 0, fps = 30;
    double durationSeconds = 3.0;
    bool transparentBackground = false;
    bool loopGif = true;
};

struct AnimationExportResult
{
    AnimationExportStatus status = AnimationExportStatus::InvalidRequest;
    std::size_t framesWritten = 0;
    std::wstring diagnostic;
    [[nodiscard]] bool Succeeded() const noexcept
    { return status == AnimationExportStatus::Success; }
};

// Pixel memory is top-down 0xAARRGGBB (BGRA byte order on Windows).
using AnimationFrameRenderer = std::function<bool(std::size_t frameIndex,
    double seconds, double normalizedProgress,
    std::vector<std::uint32_t>& pixels, std::wstring& diagnostic)>;
using AnimationExportProgress = std::function<bool(std::size_t completed,
    std::size_t total)>; // false requests cancellation

[[nodiscard]] bool BuildAnimationFramePlan(const AnimationExportRequest&,
    AnimationFramePlan&, std::wstring& diagnostic) noexcept;
[[nodiscard]] double AnimationFrameTimeSeconds(
    const AnimationFramePlan&, std::size_t frameIndex) noexcept;
[[nodiscard]] std::wstring PngSequenceFrameName(std::size_t frameIndex,
    std::size_t frameCount);
[[nodiscard]] AnimationExportResult ExportAnimationFrames(
    const AnimationExportRequest&, const AnimationFrameRenderer&,
    const AnimationExportProgress& progress = {});
}
