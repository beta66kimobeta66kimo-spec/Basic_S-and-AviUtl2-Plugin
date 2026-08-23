#pragma once

#include "AnimationTypes.h"
#include "AnimationFactory.h"

namespace Animation
{
    class AnimationExecutor
    {
    public:
        AnimationExecutor();
        ~AnimationExecutor();

        RenderState Execute(const AnimationContext& context) const;

    private:
        AnimationFactory factory;
    };
}
