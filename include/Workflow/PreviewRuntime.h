#pragma once

#include <cstdint>

#include "TemporalEvaluationContext.h"

namespace Workflow
{
enum class PreviewDirtyReason : std::uint32_t
{
    None = 0,
    Visual = 1u << 0,
    Style = 1u << 1,
    Animation = 1u << 2,
    TransitionTime = 1u << 3,
    Analysis = 1u << 4,
    Composite = 1u << 5
};

constexpr PreviewDirtyReason operator|(
    PreviewDirtyReason left, PreviewDirtyReason right) noexcept
{
    return static_cast<PreviewDirtyReason>(
        static_cast<std::uint32_t>(left) |
        static_cast<std::uint32_t>(right));
}

class PreviewDirtyState
{
public:
    void Mark(PreviewDirtyReason reason) noexcept;
    [[nodiscard]] bool IsDirty() const noexcept;
    [[nodiscard]] PreviewDirtyReason Consume() noexcept;

private:
    PreviewDirtyReason reasons_ = PreviewDirtyReason::None;
};

// Editor-local playback controller. Wall-clock advancement and scrub state
// are exposed only as the shared normalized temporal evaluation context.
class PreviewPlaybackState
{
public:
    [[nodiscard]] double Progress() const noexcept;
    [[nodiscard]] double DurationSeconds() const noexcept;
    [[nodiscard]] bool IsPlaying() const noexcept;
    [[nodiscard]] bool IsDirty() const noexcept;
    [[nodiscard]] TemporalEvaluationContext EvaluationContext() const noexcept;
    void SetProgress(double progress) noexcept;
    void SetDurationSeconds(double duration) noexcept;
    void Play() noexcept;
    void Stop() noexcept;
    [[nodiscard]] bool Advance(double elapsedSeconds) noexcept;
    void ClearDirty() noexcept;

private:
    double progress_ = 0.0;
    double durationSeconds_ = 3.0;
    bool playing_ = false;
    bool dirty_ = true;
};
}
