#pragma once
#include "MathematicalAnimationFormalTransport.h"
#include "Workflow/TemporalEvaluationContext.h"
struct FILTER_PROC_VIDEO;
namespace Mathematics::Formal
{
[[nodiscard]] bool Render(FILTER_PROC_VIDEO* video,
    const FormalTransport::Decoded& decoded,
    Workflow::TemporalEvaluationContext context,
    int width, int height) noexcept;
}
