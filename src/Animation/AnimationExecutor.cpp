#include "Animation/AnimationExecutor.h"
#include "Animation/FadeStrategy.h"
#include "Animation/GrowStrategy.h"

#include <algorithm>

namespace Animation
{
    AnimationExecutor::AnimationExecutor()
    {
        factory.Register(
            AnimationStyle::Grow,
            []
            {
                return std::make_unique<GrowStrategy>();
            }
        );

        factory.Register(
            AnimationStyle::Sweep,
            []
            {
                return std::make_unique<GrowStrategy>();
            }
        );

        factory.Register(
            AnimationStyle::Fade,
            []
            {
                return std::make_unique<FadeStrategy>();
            }
        );

        factory.Register(
            AnimationStyle::CenterExpand,
            []
            {
                return std::make_unique<GrowStrategy>();
            }
        );
    }

    AnimationExecutor::~AnimationExecutor() = default;

    RenderState AnimationExecutor::Execute(const AnimationContext& context) const
    {
        RenderState state{};
        state.style = context.style;
        state.revealMode = context.revealMode;
        state.staggerFraction = context.staggerFraction;
        state.staggerOrder = context.staggerOrder;

        const auto strategy = factory.Create(context.style);
        if (!strategy)
        {
            return state;
        }

        strategy->Execute(context, state);
        state.progress = std::clamp(state.progress, 0.0f, 1.0f);
        state.alpha = std::clamp(state.alpha, 0.0f, 1.0f);
        return state;
    }
}
