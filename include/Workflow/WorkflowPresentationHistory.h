#pragma once

#include "WorkflowDocumentSnapshot.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace Workflow
{
class WorkflowPresentationHistory
{
public:
    enum class HistoryOperation : std::uint8_t { Commit, Undo, Redo, Reset };
    struct HistoryEvent
    {
        HistoryOperation operation = HistoryOperation::Commit;
        std::uint64_t beforeState = 0;
        std::uint64_t afterState = 0;
    };
    using HistoryObserver = std::function<void(const HistoryEvent&)>;
    static constexpr std::size_t kMaximumTransactions = 128;

    explicit WorkflowPresentationHistory(WorkflowCanvasModel& model) noexcept;
    [[nodiscard]] bool Begin(std::string label);
    [[nodiscard]] bool Commit();
    void Cancel() noexcept;
    [[nodiscard]] bool Execute(std::string label,
        const std::function<bool()>& mutation);
    // Adopts a mutation already applied by a legacy hosted editor. The
    // history-owned last snapshot supplies the pre-operation boundary.
    [[nodiscard]] bool RecordObservedMutation(std::string label);
    [[nodiscard]] bool Undo();
    [[nodiscard]] bool Redo();
    [[nodiscard]] bool CanUndo() const noexcept;
    [[nodiscard]] bool CanRedo() const noexcept;
    [[nodiscard]] std::size_t UndoCount() const noexcept;
    [[nodiscard]] std::size_t RedoCount() const noexcept;
    [[nodiscard]] bool IsPersistenceDirty() const noexcept;
    void MarkSaved() noexcept;
    void ResetAfterLoad() noexcept;
    [[nodiscard]] std::uint64_t CurrentState() const noexcept
    { return currentRevision_; }
    void SetHistoryObserver(HistoryObserver observer)
    { observer_ = std::move(observer); }

private:
    struct Transaction
    {
        std::string label;
        WorkflowDocumentSnapshot before;
        WorkflowDocumentSnapshot after;
        std::uint64_t beforeRevision = 0;
        std::uint64_t afterRevision = 0;
    };
    struct Pending
    {
        std::string label;
        WorkflowDocumentSnapshot before;
        std::uint64_t beforeRevision = 0;
    };

    WorkflowCanvasModel* model_ = nullptr;
    std::vector<Transaction> undo_;
    std::vector<Transaction> redo_;
    std::optional<Pending> pending_;
    std::uint64_t nextRevision_ = 1;
    std::uint64_t currentRevision_ = 0;
    std::uint64_t savedRevision_ = 0;
    HistoryObserver observer_;
    WorkflowDocumentSnapshot observed_;
};
}
