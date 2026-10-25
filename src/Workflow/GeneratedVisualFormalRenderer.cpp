#include "Workflow/GeneratedVisualFormalRenderer.h"

#include "Animation/AnimationTypes.h"
#include "AviUtlRenderBackend.h"
#include "ChartRenderer.h"
#include "Color.h"
#include "Workflow/TransitionPresentation.h"
#include "Workflow/LiquidTransitionAppearance.h"

#include <algorithm>
#include <cmath>

namespace Workflow::GeneratedVisualFormal
{
namespace
{
bool Finite(TransitionPoint2D point) noexcept
{
    return std::isfinite(point.x) && std::isfinite(point.y);
}
}

bool Render(FILTER_PROC_VIDEO* video,
    const GeneratedVisualFormalTransport::Decoded& decoded,
    TemporalEvaluationContext temporalContext, int outputWidth,
    int outputHeight) noexcept
{
    if (!video || !decoded.IsAvailable() || outputWidth < 1 ||
        outputHeight < 1 || !std::isfinite(temporalContext.normalizedProgress))
        return false;
    TemporalVisualSequence sequence;
    for (std::size_t index = 0; index < decoded.keyVisualCount; ++index)
        sequence.keyVisuals.emplace_back("formal.key." + std::to_string(index));
    for (std::size_t index = 0; index < decoded.segmentCount; ++index)
    {
        sequence.segments.push_back({NodeId{"formal.segment." +
                std::to_string(index)}, sequence.keyVisuals[index],
            sequence.keyVisuals[index + 1], decoded.transitions[index],
            decoded.durations[index]});
        sequence.totalDuration += decoded.durations[index];
    }
    const auto active = EvaluateTemporalVisualSequence(sequence,
        temporalContext);
    if (!active) return false;
    const auto& source = decoded.endpoints[active->segmentIndex];
    const auto& target = decoded.endpoints[active->segmentIndex + 1];
    const auto& transition = decoded.transitions[active->segmentIndex];
    const auto plan = ResolveUniversalVisualTransition(
        source.capabilities, target.capabilities);
    const auto strategy = ResolveTransitionStrategy(plan,
        transition.strategySelection);
    if (!plan.IsValid() || !strategy) return false;
    const auto frame = EvaluatePresentedTransition(plan, source,
        target, active->easedProgress, transition.strategySelection,
        transition.appearance, transition.motion);
    if (!frame.valid) return false;

    AviUtlRenderBackend backend(video, outputWidth, outputHeight);
    if (!backend.IsReady()) return false;
    ChartRenderer renderer(&backend);
    const float inset = 8.0f;
    const float logicalScaleX = static_cast<float>(outputWidth) /
        decoded.header.logicalWidth;
    const float logicalScaleY = static_cast<float>(outputHeight) /
        decoded.header.logicalHeight;
    const float left = -outputWidth * 0.5f +
        decoded.header.viewportX * logicalScaleX + inset;
    const float top = -outputHeight * 0.5f +
        decoded.header.viewportY * logicalScaleY + inset;
    const float width = (std::max)(1.0f,
        decoded.header.viewportWidth * logicalScaleX - inset * 2.0f);
    const float height = (std::max)(1.0f,
        decoded.header.viewportHeight * logicalScaleY - inset * 2.0f);
    const auto mapX = [&](double value) {
        return left + static_cast<float>(value) * width;
    };
    const auto mapY = [&](double value) {
        return top + static_cast<float>(value) * height;
    };
    for (const auto& element : frame.elements)
    {
        if (element.points.empty() || !std::isfinite(element.opacity))
            continue;
        Color color = Colors::FromInt(static_cast<int>(element.color));
        color.a = static_cast<float>((std::clamp)(element.opacity, 0.0, 1.0));
        bool valid = true;
        for (const auto point : element.points) valid = valid && Finite(point);
        if (!valid) return false;
        if (element.closed && element.points.size() >= 3)
        {
            const auto& origin = element.points.front();
            for (std::size_t index = 1; index + 1 < element.points.size(); ++index)
                renderer.DrawTriangle(mapX(origin.x), mapY(origin.y),
                    mapX(element.points[index].x), mapY(element.points[index].y),
                    mapX(element.points[index + 1].x),
                    mapY(element.points[index + 1].y), color);
        }
        else if (element.points.size() >= 2)
        {
            for (std::size_t index = 1; index < element.points.size(); ++index)
                renderer.DrawLine(mapX(element.points[index - 1].x),
                    mapY(element.points[index - 1].y),
                    mapX(element.points[index].x),
                    mapY(element.points[index].y), 2.0f, color);
        }
        else
        {
            const float x = mapX(element.points.front().x);
            const float y = mapY(element.points.front().y);
            renderer.DrawRectangle(x - 2.0f, y - 2.0f, x + 2.0f,
                y + 2.0f, color);
        }
    }
    return true;
}
}
