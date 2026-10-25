#pragma once

#include "Workflow/GeneratedVisualFormalTransport.h"
#include "Workflow/TemporalEvaluationContext.h"

struct FILTER_PROC_VIDEO;

namespace Workflow::GeneratedVisualFormal
{
[[nodiscard]] bool Render(FILTER_PROC_VIDEO* video,
    const GeneratedVisualFormalTransport::Decoded& decoded,
    TemporalEvaluationContext temporalContext, int outputWidth,
    int outputHeight) noexcept;
}
