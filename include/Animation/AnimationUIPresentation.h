#pragma once

#include "AnimationCapabilities.h"

#include <vector>

namespace Animation
{
    // Presentation-only projection of the shared capability descriptor. Host
    // values remain the existing Animation SELECT ordinals and are never
    // rewritten merely because a chart cannot currently present one of them.
    struct AnimationUIPresentation
    {
        CapabilityContext context{};
        std::vector<int> hostModes;
        int storedHostMode = 0;
        int displayedHostMode = 0;
        bool storedModeSupported = true;
        bool commonTimingVisible = false;
        bool growModeVisible = false;
        bool chartOwnsTiming = false;

        [[nodiscard]] bool SupportsHostMode(int hostMode) const noexcept;
    };

    [[nodiscard]] AnimationUIPresentation BuildAnimationUIPresentation(
        CapabilityContext context, int storedHostMode);
}
