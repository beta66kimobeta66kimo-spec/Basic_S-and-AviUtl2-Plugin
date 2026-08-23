#include "Animation/GrowStrategy.h"

namespace Animation
{
    void GrowStrategy::Execute(
        const AnimationContext& context,
        RenderState& state
    ) const
    {
        state.progress = Evaluate(context.curve, context.progress);
        state.alpha = 1.0f;
    }
}
