#pragma once

#include <functional>
#include <memory>
#include <unordered_map>

#include "AnimationTypes.h"
#include "IAnimationStrategy.h"

namespace Animation
{
    class AnimationFactory
    {
    public:
        using Creator = std::function<std::unique_ptr<IAnimationStrategy>()>;

        void Register(AnimationStyle style, Creator creator)
        {
            creators[style] = std::move(creator);
        }

        std::unique_ptr<IAnimationStrategy> Create(
            AnimationStyle style
        ) const
        {
            const auto it = creators.find(style);

            if (it == creators.end())
                return nullptr;

            return it->second();
        }

    private:
        std::unordered_map<AnimationStyle, Creator> creators;
    };
}


