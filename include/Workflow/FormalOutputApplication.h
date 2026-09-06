#pragma once

#include <cstdint>
#include <string>
#include <utility>

namespace Workflow
{
enum class FormalApplicationStatus
{
    NeverApplied,
    Applied,
    ChangesPending,
    ApplyFailed,
    AppliedEmpty
};

enum class FormalApplyFailureReason
{
    None,
    OutputMissing,
    OutputSourceMissing,
    DependencyEvaluationFailed,
    CompositeResolutionFailed,
    CompositeStateBuildFailed,
    UnsupportedVisual,
    TooManyElements,
    TooManyValues,
    AxisTitleLimitExceeded,
    FunctionLimitExceeded,
    HeatmapLabelsLimitExceeded,
    BackgroundPathLimitExceeded,
    DescriptorEncodeFailed,
    DescriptorWriteFailed,
    DescriptorReadbackFailed,
    HeaderCommitFailed,
    HostRefreshFailed
};

// Revision-only Draft/Applied tracker. Host state remains the authority for
// the applied payload; this class deliberately stores no snapshot copy.
class FormalOutputApplicationState
{
public:
    void MarkDraftChanged() noexcept
    {
        ++draftRevision_;
        if (draftRevision_ == 0) draftRevision_ = 1;
        status_ = FormalApplicationStatus::ChangesPending;
        failureReason_ = FormalApplyFailureReason::None;
        failureMessage_.clear();
    }

    void MarkApplied() noexcept
    {
        appliedRevision_ = draftRevision_;
        status_ = FormalApplicationStatus::Applied;
        hasAppliedPayload_ = true;
        failureReason_ = FormalApplyFailureReason::None;
        failureMessage_.clear();
    }

    void MarkCleared() noexcept
    {
        appliedRevision_ = draftRevision_;
        status_ = FormalApplicationStatus::AppliedEmpty;
        hasAppliedPayload_ = false;
        failureReason_ = FormalApplyFailureReason::None;
        failureMessage_.clear();
    }

    void MarkApplyFailed(FormalApplyFailureReason reason =
            FormalApplyFailureReason::HostRefreshFailed,
        std::wstring message = {})
    {
        status_ = FormalApplicationStatus::ApplyFailed;
        failureReason_ = reason;
        failureMessage_ = std::move(message);
    }

    [[nodiscard]] FormalApplicationStatus Status() const noexcept
    {
        if (status_ == FormalApplicationStatus::ApplyFailed)
            return status_;
        if (draftRevision_ != appliedRevision_)
            return FormalApplicationStatus::ChangesPending;
        return status_;
    }

    [[nodiscard]] bool HasPendingChanges() const noexcept
    {
        return draftRevision_ != appliedRevision_;
    }

    [[nodiscard]] bool HasAppliedPayload() const noexcept
    {
        return hasAppliedPayload_;
    }

    [[nodiscard]] FormalApplyFailureReason FailureReason() const noexcept
    {
        return failureReason_;
    }

    [[nodiscard]] const std::wstring& FailureMessage() const noexcept
    {
        return failureMessage_;
    }

    [[nodiscard]] std::uint64_t DraftRevision() const noexcept
    {
        return draftRevision_;
    }

    [[nodiscard]] std::uint64_t AppliedRevision() const noexcept
    {
        return appliedRevision_;
    }

private:
    std::uint64_t draftRevision_ = 0;
    std::uint64_t appliedRevision_ = 0;
    FormalApplicationStatus status_ = FormalApplicationStatus::NeverApplied;
    bool hasAppliedPayload_ = false;
    FormalApplyFailureReason failureReason_ = FormalApplyFailureReason::None;
    std::wstring failureMessage_;
};
}
