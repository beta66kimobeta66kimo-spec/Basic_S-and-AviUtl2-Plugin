#include "Animation/FadeStrategy.h"

namespace Animation
{
    void FadeStrategy::Execute(
        const AnimationContext& context,
        RenderState& state
    ) const
    {
        state.progress = Evaluate(context.curve, context.progress);
        state.alpha = context.revealMode == RevealMode::Simultaneous
            ? state.progress
            : 1.0f;
    }
}
