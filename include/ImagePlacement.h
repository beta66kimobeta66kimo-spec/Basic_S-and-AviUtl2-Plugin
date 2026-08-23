#pragma once

#include <cstdint>
#include <algorithm>
#include <cmath>

enum class BackgroundImageFitMode { Fit = 0, Fill = 1, Stretch = 2, Original = 3 };
enum class BackgroundImageAlignment { Center = 0 };
struct ImageRect { double left=0, top=0, right=0, bottom=0; double Width() const { return right-left; } double Height() const { return bottom-top; } };
struct ImagePlacement { bool valid=false; ImageRect source; ImageRect destination; };

inline bool IsValidBackgroundImageFitMode(BackgroundImageFitMode mode) noexcept
{ return mode >= BackgroundImageFitMode::Fit && mode <= BackgroundImageFitMode::Original; }
inline bool IsValidBackgroundImageOpacity(double percent) noexcept
{ return std::isfinite(percent) && percent >= 0.0 && percent <= 100.0; }
inline bool IsValidBackgroundImageScale(double percent) noexcept
{ return std::isfinite(percent) && percent >= 1.0 && percent <= 400.0; }
inline double ComposeBackgroundImageAlpha(double opacityPercent, double globalAlpha) noexcept
{
    return IsValidBackgroundImageOpacity(opacityPercent) && std::isfinite(globalAlpha)
        ? (std::clamp)(opacityPercent / 100.0 * globalAlpha, 0.0, 1.0) : 0.0;
}
ImagePlacement CalculateImagePlacement(std::uint32_t sourceWidth,
    std::uint32_t sourceHeight, const ImageRect& target,
    BackgroundImageFitMode mode, BackgroundImageAlignment alignment,
    double scalePercent) noexcept;
