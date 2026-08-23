#pragma once

#include "AnimationTypes.h"

namespace Animation
{
    class IAnimationStrategy
    {
    public:
        virtual ~IAnimationStrategy() = default;

        virtual void Execute(
            const AnimationContext& context,
            RenderState& state
        ) const = 0;
    };
}
