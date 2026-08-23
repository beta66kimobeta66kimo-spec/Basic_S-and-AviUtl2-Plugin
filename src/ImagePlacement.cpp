#include "ImagePlacement.h"
#include <algorithm>
#include <cmath>

ImagePlacement CalculateImagePlacement(std::uint32_t sw, std::uint32_t sh,
    const ImageRect& target, BackgroundImageFitMode mode,
    BackgroundImageAlignment alignment, double scalePercent) noexcept
{
    ImagePlacement result;
    const double tw=target.Width(), th=target.Height();
    if (!sw || !sh || !std::isfinite(target.left) || !std::isfinite(target.top) ||
        !std::isfinite(target.right) || !std::isfinite(target.bottom) || tw<=0 || th<=0 ||
        !IsValidBackgroundImageFitMode(mode) || alignment!=BackgroundImageAlignment::Center ||
        !IsValidBackgroundImageScale(scalePercent)) return result;
    const double user=scalePercent/100.0;
    double dw=0, dh=0;
    if (mode==BackgroundImageFitMode::Stretch) { dw=tw*user; dh=th*user; }
    else { double base=1.0; if(mode==BackgroundImageFitMode::Fit) base=(std::min)(tw/sw,th/sh); else if(mode==BackgroundImageFitMode::Fill) base=(std::max)(tw/sw,th/sh); dw=sw*base*user; dh=sh*base*user; }
    if (!std::isfinite(dw)||!std::isfinite(dh)||dw<=0||dh<=0) return result;
    const ImageRect raw{target.left+(tw-dw)/2,target.top+(th-dh)/2,target.left+(tw+dw)/2,target.top+(th+dh)/2};
    result.destination={(std::max)(raw.left,target.left),(std::max)(raw.top,target.top),(std::min)(raw.right,target.right),(std::min)(raw.bottom,target.bottom)};
    if(result.destination.Width()<=0||result.destination.Height()<=0) return {};
    result.source={(result.destination.left-raw.left)/dw*sw,(result.destination.top-raw.top)/dh*sh,(result.destination.right-raw.left)/dw*sw,(result.destination.bottom-raw.top)/dh*sh};
    result.valid=true; return result;
}
