#pragma once

#include "IAnimationStrategy.h"

namespace Animation
{
    class GrowStrategy : public IAnimationStrategy
    {
    public:
        GrowStrategy() = default;
        virtual ~GrowStrategy() = default;

        void Execute(
            const AnimationContext& context,
            RenderState& state
        ) const override;
    };
}
