#pragma once

namespace Animation
{
    class AnimationProcessor
    {
    public:
        AnimationProcessor() = default;
        ~AnimationProcessor() = default;

        void Update(float progress);
    };
}
