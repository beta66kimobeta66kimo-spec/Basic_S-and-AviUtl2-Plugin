#pragma once

#include "IAnimationStrategy.h"

namespace Animation
{
    class FadeStrategy : public IAnimationStrategy
    {
    public:
        void Execute(
            const AnimationContext& context,
            RenderState& state
        ) const override;
    };
}
