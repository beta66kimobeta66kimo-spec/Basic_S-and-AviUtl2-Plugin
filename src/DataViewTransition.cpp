#include "DataViewTransition.h"

#include "Animation/AnimationTypes.h"

#include <algorithm>
#include <cmath>

namespace DataModel
{
double EvaluateDataViewTransitionProgress(
    const DataViewTransitionSpecification& specification,
    double elapsedMilliseconds) noexcept
{
    if (!std::isfinite(elapsedMilliseconds)) elapsedMilliseconds = 0.0;
    if (specification.durationMilliseconds == 0)
        return elapsedMilliseconds <= 0.0 ? 0.0 : 1.0;
    const double unit = std::clamp(elapsedMilliseconds /
        static_cast<double>(specification.durationMilliseconds), 0.0, 1.0);
    const auto curve = static_cast<Animation::AnimationCurve>(
        std::clamp(specification.easing, 0, 3));
    return Animation::Evaluate(curve, static_cast<float>(unit));
}

bool EvaluateDataViewTransition(const Rendering::RgbaSurface& source,
    const Rendering::RgbaSurface& destination,
    const DataViewTransitionSpecification& specification,
    double elapsedMilliseconds, Rendering::RgbaSurface& output) noexcept
{
    if (source.Width() != destination.Width() ||
        source.Height() != destination.Height() || source.Width() < 0 ||
        source.Height() < 0) return false;
    Rendering::RgbaSurface frame;
    if (!frame.Resize(source.Width(), source.Height())) return false;
    frame.Clear({0, 0, 0, 0});
    const double progress = EvaluateDataViewTransitionProgress(
        specification, elapsedMilliseconds);
    if (progress <= 0.0)
    { if (!frame.Composite(source, 0, 0)) return false; output = std::move(frame); return true; }
    if (progress >= 1.0 || specification.effect == DatasetViewTransitionEffect::None)
    { if (!frame.Composite(destination, 0, 0)) return false; output = std::move(frame); return true; }
    switch (specification.effect)
    {
    case DatasetViewTransitionEffect::Crossfade:
        if (!frame.Composite(source, 0, 0, 1.0 - progress) ||
            !frame.Composite(destination, 0, 0, progress)) return false;
        break;
    case DatasetViewTransitionEffect::Slide:
    {
        const int offset = static_cast<int>(std::lround(
            progress * static_cast<double>(source.Width())));
        if (!frame.Composite(source, -offset, 0) ||
            !frame.Composite(destination, source.Width() - offset, 0)) return false;
        break;
    }
    case DatasetViewTransitionEffect::Reveal:
    {
        if (!frame.Composite(source, 0, 0)) return false;
        const int edge = static_cast<int>(std::lround(
            progress * static_cast<double>(source.Width())));
        if (!frame.Composite(destination, 0, 0, 1.0,
            Rendering::IntRect{0, 0, edge, source.Height()})) return false;
        break;
    }
    case DatasetViewTransitionEffect::None: break;
    }
    output = std::move(frame);
    return true;
}
}
