#pragma once

#include "WorkflowCanvasModel.h"
#include "WorkflowPresentationPersistence.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Workflow
{
inline constexpr std::uint32_t kWorkflowDocumentSnapshotVersion = 1;

struct WorkflowDocumentNodeRecord
{
    WorkflowNodeFactoryKind kind = WorkflowNodeFactoryKind::Data;
    NodeId id;
    std::string label;
    std::string name;
};

struct WorkflowDocumentConnectionRecord
{
    WorkflowConnection connection;
    WorkflowConnectionStyle style = WorkflowConnectionStyle::Curve;
    EdgeRoutePresentation route;
};

// Host-free value snapshot. Runtime evaluators/caches and HWND state are not
// captured. WorkflowInstanceStore copy semantics deep-copy mutable shared
// relation-sampling state, so this object cannot mutate the live document.
struct WorkflowDocumentSnapshot
{
    std::uint32_t schemaVersion = kWorkflowDocumentSnapshotVersion;
    WorkflowId workflowId;
    std::vector<WorkflowDocumentNodeRecord> nodes;
    std::vector<WorkflowDocumentConnectionRecord> connections;
    WorkflowInstanceStore instances;
    WorkflowPresentationDocument presentation;
};

enum class WorkflowDocumentRestoreStatus
{
    Success,
    UnsupportedVersion,
    InvalidIdentity,
    InvalidNode,
    InvalidConnection,
    InvalidInstanceState,
    InvalidPresentation
};

struct WorkflowDocumentRestoreResult
{
    WorkflowDocumentRestoreStatus status =
        WorkflowDocumentRestoreStatus::InvalidIdentity;
    [[nodiscard]] bool IsSuccess() const noexcept
    { return status == WorkflowDocumentRestoreStatus::Success; }
};

[[nodiscard]] WorkflowDocumentSnapshot CaptureWorkflowDocumentSnapshot(
    const WorkflowCanvasModel& model);
[[nodiscard]] WorkflowDocumentRestoreResult BuildWorkflowDocumentReplacement(
    const WorkflowDocumentSnapshot& snapshot,
    std::unique_ptr<WorkflowCanvasModel>& replacement);
// Transactional in-place restore for model-bound editor services such as the
// Workflow window and its single history authority. The replacement is fully
// validated before the live model changes.
[[nodiscard]] WorkflowDocumentRestoreResult RestoreWorkflowDocumentSnapshot(
    WorkflowCanvasModel& model, const WorkflowDocumentSnapshot& snapshot);
}
