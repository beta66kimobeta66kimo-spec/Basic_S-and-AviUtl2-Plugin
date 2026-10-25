#pragma once

#include "WorkflowCanvasModel.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace Workflow
{
inline constexpr std::uint32_t kWorkflowPresentationSchemaVersion = 1;
inline constexpr std::size_t kMaximumWorkflowPresentationEntries = 10000;
inline constexpr std::size_t kMaximumWorkflowPresentationBytes = 4 * 1024 * 1024;

struct WorkflowConnectionPresentationRecord
{
    ConnectionId connectionId;
    WorkflowConnectionStyle style = WorkflowConnectionStyle::Curve;
    EdgeRoutePresentation route{};
    auto operator<=>(const WorkflowConnectionPresentationRecord&) const = default;
};

struct WorkflowPresentationDocument
{
    std::uint32_t schemaVersion = kWorkflowPresentationSchemaVersion;
    std::vector<NodePresentation> nodes;
    std::vector<WorkflowConnectionPresentationRecord> connections;
    std::vector<WorkflowSectionPresentation> sections;
    WorkflowPoint viewportPan{};
    double viewportZoom = 1.0;
    auto operator<=>(const WorkflowPresentationDocument&) const = default;
};

enum class WorkflowPresentationLoadStatus
{
    Success,
    NotPresent,
    UnsupportedVersion,
    Malformed,
    IdentityMismatch
};

struct WorkflowPresentationLoadResult
{
    WorkflowPresentationLoadStatus status = WorkflowPresentationLoadStatus::Malformed;
    std::size_t recoveredAutoRoutes = 0;
    [[nodiscard]] bool IsSuccess() const noexcept
    { return status == WorkflowPresentationLoadStatus::Success; }
};

[[nodiscard]] WorkflowPresentationDocument CaptureWorkflowPresentation(
    const WorkflowCanvasModel& model);
[[nodiscard]] WorkflowPresentationLoadResult RestoreWorkflowPresentation(
    WorkflowCanvasModel& model, const WorkflowPresentationDocument& document);
[[nodiscard]] std::vector<std::byte> SerializeWorkflowPresentation(
    const WorkflowPresentationDocument& document);
[[nodiscard]] WorkflowPresentationLoadResult DeserializeWorkflowPresentation(
    std::span<const std::byte> bytes, WorkflowPresentationDocument& document);
}
