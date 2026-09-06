#pragma once

#include "WorkflowCanvasModel.h"
#include "WorkflowCanvasPresentation.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace Workflow
{
struct WorkflowSceneTransform
{
    WorkflowPoint origin{};
    WorkflowPoint pan{};
    double scale = 1.0;
};

struct WorkflowSceneRect
{
    double left = 0.0;
    double top = 0.0;
    double right = 0.0;
    double bottom = 0.0;

    [[nodiscard]] double Width() const noexcept { return right - left; }
    [[nodiscard]] double Height() const noexcept { return bottom - top; }
    [[nodiscard]] bool IsFinite() const noexcept;
};

struct WorkflowSceneColor
{
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
    double opacity = 1.0;

    auto operator<=>(const WorkflowSceneColor&) const = default;
};

enum class WorkflowSceneRole { Grid, Section, Connection, Node };
enum class WorkflowScenePrimitive { Grid, FilledRectangle, StrokedRectangle,
    CubicBezier, Polyline, Circle, Text };
enum class WorkflowSceneTextAlignment { Left, Right };

struct WorkflowSceneCommand
{
    WorkflowScenePrimitive primitive = WorkflowScenePrimitive::FilledRectangle;
    WorkflowSceneRole role = WorkflowSceneRole::Node;
    WorkflowSceneRect rectangle{};
    std::array<WorkflowPoint, 6> points{};
    std::size_t pointCount = 0;
    WorkflowSceneColor color{};
    double strokeWidth = 1.0;
    double radius = 0.0;
    double gridSpacing = 0.0;
    WorkflowPoint gridOrigin{};
    std::string text;
    double fontSize = 14.0;
    WorkflowSceneTextAlignment textAlignment = WorkflowSceneTextAlignment::Left;
    std::optional<WorkflowSceneRect> clip;
};

struct WorkflowSceneTextProvider
{
    std::function<std::string(const WorkflowNode&)> secondaryLabel;
    std::function<std::string(const NodeExecutionStatus*)> statusText;
};

struct WorkflowSceneBuildOptions
{
    WorkflowSceneTransform transform{};
    WorkflowSceneRect clip{};
    double dpiScale = 1.0;
    bool showGrid = true;
    WorkflowPresentationTarget target = WorkflowPresentationTarget::Export;
    const std::set<NodeId>* selectedNodes = nullptr;
    const std::optional<WorkflowSectionId>* selectedSection = nullptr;
    const std::optional<ConnectionId>* selectedConnection = nullptr;
};

struct WorkflowScene
{
    std::vector<WorkflowSceneCommand> commands;
    std::size_t sectionCount = 0;
    std::size_t connectionCount = 0;
    std::size_t nodeCount = 0;
};

[[nodiscard]] WorkflowPoint TransformWorkflowScenePoint(
    const WorkflowSceneTransform& transform, WorkflowPoint world) noexcept;

[[nodiscard]] std::array<WorkflowPoint, 4> CalculateWorkflowConnectionBezier(
    WorkflowPoint source, WorkflowPoint target) noexcept;

struct WorkflowConnectionRoute
{
    WorkflowConnectionStyle style = WorkflowConnectionStyle::Curve;
    std::array<WorkflowPoint, 6> points{};
    std::size_t pointCount = 0;
};

[[nodiscard]] WorkflowConnectionRoute CalculateWorkflowConnectionRoute(
    WorkflowPoint source, WorkflowPoint target,
    WorkflowConnectionStyle style, double orthogonalOutwardOffset = 40.0) noexcept;
[[nodiscard]] bool HitTestWorkflowConnectionRoute(
    const WorkflowConnectionRoute& route, WorkflowPoint point,
    double tolerance) noexcept;

[[nodiscard]] WorkflowScene BuildWorkflowScene(
    const WorkflowCanvasModel& model,
    const WorkflowSceneBuildOptions& options,
    const WorkflowSceneTextProvider& textProvider = {});
}
