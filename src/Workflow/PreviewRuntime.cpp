#include "Workflow/PreviewRuntime.h"

#include <algorithm>
#include <cmath>

namespace Workflow
{
void PreviewDirtyState::Mark(PreviewDirtyReason reason) noexcept
{
    reasons_ = reasons_ | reason;
}

bool PreviewDirtyState::IsDirty() const noexcept
{
    return reasons_ != PreviewDirtyReason::None;
}

PreviewDirtyReason PreviewDirtyState::Consume() noexcept
{
    const PreviewDirtyReason result = reasons_;
    reasons_ = PreviewDirtyReason::None;
    return result;
}

double PreviewPlaybackState::Progress() const noexcept { return progress_; }
double PreviewPlaybackState::DurationSeconds() const noexcept
{
    return durationSeconds_;
}
bool PreviewPlaybackState::IsPlaying() const noexcept { return playing_; }
bool PreviewPlaybackState::IsDirty() const noexcept { return dirty_; }
TemporalEvaluationContext PreviewPlaybackState::EvaluationContext() const noexcept
{
    return TemporalEvaluationContext{progress_};
}

void PreviewPlaybackState::SetProgress(double progress) noexcept
{
    const double next = std::clamp(std::isfinite(progress) ? progress : 0.0,
        0.0, 1.0);
    if (next == progress_) return;
    progress_ = next;
    dirty_ = true;
}

void PreviewPlaybackState::SetDurationSeconds(double duration) noexcept
{
    const double next = std::clamp(std::isfinite(duration) ? duration : 3.0,
        0.1, 3600.0);
    if (next == durationSeconds_) return;
    durationSeconds_ = next;
    dirty_ = true;
}

void PreviewPlaybackState::Play() noexcept
{
    if (progress_ >= 1.0) progress_ = 0.0;
    playing_ = true;
    dirty_ = true;
}

void PreviewPlaybackState::Stop() noexcept
{
    playing_ = false;
}

bool PreviewPlaybackState::Advance(double elapsedSeconds) noexcept
{
    if (!playing_ || !std::isfinite(elapsedSeconds) || elapsedSeconds <= 0.0)
        return false;
    const double before = progress_;
    progress_ = std::min(1.0, progress_ + elapsedSeconds / durationSeconds_);
    if (progress_ >= 1.0) playing_ = false;
    dirty_ = dirty_ || progress_ != before;
    return progress_ != before;
}

void PreviewPlaybackState::ClearDirty() noexcept { dirty_ = false; }
}
