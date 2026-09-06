#include "Workflow/WorkflowCanvasScene.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Workflow
{
namespace
{
constexpr WorkflowSceneColor Color(
    std::uint8_t red, std::uint8_t green, std::uint8_t blue,
    double opacity = 1.0) noexcept
{
    return {red, green, blue, opacity};
}

WorkflowSceneRect TransformRect(const WorkflowSceneTransform& transform,
    WorkflowRect rectangle) noexcept
{
    const auto topLeft = TransformWorkflowScenePoint(
        transform, {rectangle.left, rectangle.top});
    const auto bottomRight = TransformWorkflowScenePoint(
        transform, {rectangle.right, rectangle.bottom});
    return {topLeft.x, topLeft.y, bottomRight.x, bottomRight.y};
}

WorkflowSceneRect PixelRect(const WorkflowPixelRect& rectangle) noexcept
{
    return {static_cast<double>(rectangle.left),
        static_cast<double>(rectangle.top),
        static_cast<double>(rectangle.right),
        static_cast<double>(rectangle.bottom)};
}

WorkflowPixelRect RoundedRect(WorkflowSceneRect rectangle) noexcept
{
    return {static_cast<int>(std::lround(rectangle.left)),
        static_cast<int>(std::lround(rectangle.top)),
        static_cast<int>(std::lround(rectangle.right)),
        static_cast<int>(std::lround(rectangle.bottom))};
}

WorkflowSceneColor StatusColor(const NodeExecutionStatus* status) noexcept
{
    if (!status) return Color(120, 120, 120);
    switch (status->state)
    {
    case NodeExecutionState::Succeeded: return Color(58, 180, 112);
    case NodeExecutionState::Failed: return Color(220, 70, 70);
    case NodeExecutionState::Blocked: return Color(220, 160, 60);
    case NodeExecutionState::Evaluating: return Color(80, 150, 230);
    default: return Color(145, 145, 155);
    }
}

double PointSegmentDistance(WorkflowPoint point,
    WorkflowPoint first, WorkflowPoint second) noexcept
{
    const double dx = second.x - first.x;
    const double dy = second.y - first.y;
    const double lengthSquared = dx * dx + dy * dy;
    if (lengthSquared <= 0.0)
        return std::hypot(point.x - first.x, point.y - first.y);
    const double position = std::clamp(
        ((point.x - first.x) * dx + (point.y - first.y) * dy) /
            lengthSquared, 0.0, 1.0);
    return std::hypot(point.x - (first.x + position * dx),
        point.y - (first.y + position * dy));
}

WorkflowPoint CubicPoint(const std::array<WorkflowPoint, 6>& points,
    double t) noexcept
{
    const double inverse = 1.0 - t;
    const double a = inverse * inverse * inverse;
    const double b = 3.0 * inverse * inverse * t;
    const double c = 3.0 * inverse * t * t;
    const double d = t * t * t;
    return {a * points[0].x + b * points[1].x + c * points[2].x + d * points[3].x,
        a * points[0].y + b * points[1].y + c * points[2].y + d * points[3].y};
}

std::string DefaultStatusText(const NodeExecutionStatus* status)
{
    if (!status) return "--";
    switch (status->state)
    {
    case NodeExecutionState::Dirty: return "Dirty";
    case NodeExecutionState::Evaluating: return "Evaluating";
    case NodeExecutionState::Succeeded: return "Succeeded";
    case NodeExecutionState::Failed: return "Failed";
    case NodeExecutionState::Blocked: return "Blocked";
    }
    return "--";
}

std::string PortLabel(const PortDescriptor& port)
{
    if (port.id.Value() == "matrix.a") return "A";
    if (port.id.Value() == "matrix.b") return "B";
    if (port.id.Value() == "matrix.out") return "OUT";
    if (port.id.Value() == "matrix.in") return "MATRIX";
    if (port.id.Value() == "series.in") return "DATA";
    if (port.id.Value() == "visual.out") return "OUT";
    if (port.id.Value() == "visual.in") return "VISUAL";
    if (port.id.Value() == "visual.a") return "A";
    if (port.id.Value() == "visual.b") return "B";
    return {};
}

WorkflowPoint PortPoint(const WorkflowSceneTransform& transform,
    const NodePresentation& presentation, const WorkflowNode& node,
    const PortDescriptor& selected) noexcept
{
    std::size_t index = 0, count = 0;
    for (const auto& port : node.Ports())
        if (port.direction == selected.direction)
        {
            if (port.id == selected.id) index = count;
            ++count;
        }
    return TransformWorkflowScenePoint(transform, CalculateNodePortAnchor(
        presentation, selected.direction, index, count, selected.side));
}

void AddRectangle(WorkflowScene& scene, WorkflowScenePrimitive primitive,
    WorkflowSceneRole role, WorkflowSceneRect rectangle,
    WorkflowSceneColor color, double width = 1.0,
    std::optional<WorkflowSceneRect> clip = std::nullopt)
{
    WorkflowSceneCommand command;
    command.primitive = primitive;
    command.role = role;
    command.rectangle = rectangle;
    command.color = color;
    command.strokeWidth = width;
    command.clip = clip;
    scene.commands.push_back(std::move(command));
}

void AddText(WorkflowScene& scene, WorkflowSceneRole role,
    WorkflowSceneRect rectangle, std::string text, WorkflowSceneColor color,
    double fontSize, WorkflowSceneTextAlignment alignment,
    WorkflowSceneRect clip)
{
    if (text.empty()) return;
    WorkflowSceneCommand command;
    command.primitive = WorkflowScenePrimitive::Text;
    command.role = role;
    command.rectangle = rectangle;
    command.color = color;
    command.text = std::move(text);
    command.fontSize = fontSize;
    command.textAlignment = alignment;
    command.clip = clip;
    scene.commands.push_back(std::move(command));
}
}

bool WorkflowSceneRect::IsFinite() const noexcept
{
    return std::isfinite(left) && std::isfinite(top) &&
        std::isfinite(right) && std::isfinite(bottom) &&
        right >= left && bottom >= top;
}

WorkflowPoint TransformWorkflowScenePoint(
    const WorkflowSceneTransform& transform, WorkflowPoint world) noexcept
{
    return {transform.origin.x + world.x * transform.scale + transform.pan.x,
        transform.origin.y + world.y * transform.scale + transform.pan.y};
}

std::array<WorkflowPoint, 4> CalculateWorkflowConnectionBezier(
    WorkflowPoint source, WorkflowPoint target) noexcept
{
    const double offset = (std::max)(40.0,
        std::abs(target.x - source.x) / 2.0);
    return {source, {source.x + offset, source.y},
        {target.x - offset, target.y}, target};
}

WorkflowConnectionRoute CalculateWorkflowConnectionRoute(
    WorkflowPoint source, WorkflowPoint target,
    WorkflowConnectionStyle style, double orthogonalOutwardOffset) noexcept
{
    WorkflowConnectionRoute route;
    route.style = style;
    if (style == WorkflowConnectionStyle::Curve)
    {
        const auto curve = CalculateWorkflowConnectionBezier(source, target);
        std::copy(curve.begin(), curve.end(), route.points.begin());
        route.pointCount = curve.size();
        return route;
    }
    const double outwardOffset = std::isfinite(orthogonalOutwardOffset) &&
        orthogonalOutwardOffset > 0.0 ? orthogonalOutwardOffset : 40.0;
    if (target.x > source.x)
    {
        const double middle = (source.x + target.x) * 0.5;
        route.points = {source, {middle, source.y}, {middle, target.y}, target};
        route.pointCount = 4;
    }
    else
    {
        const double sourceOut = source.x + outwardOffset;
        const double targetOut = target.x - outwardOffset;
        const double middleY = (source.y + target.y) * 0.5;
        route.points = {source, {sourceOut, source.y}, {sourceOut, middleY},
            {targetOut, middleY}, {targetOut, target.y}, target};
        route.pointCount = 6;
    }
    return route;
}

bool HitTestWorkflowConnectionRoute(const WorkflowConnectionRoute& route,
    WorkflowPoint point, double tolerance) noexcept
{
    if (!std::isfinite(point.x) || !std::isfinite(point.y) ||
        !std::isfinite(tolerance) || tolerance < 0.0 ||
        route.pointCount < 2 || route.pointCount > route.points.size()) return false;
    if (route.style == WorkflowConnectionStyle::Curve && route.pointCount >= 4)
    {
        WorkflowPoint previous = route.points[0];
        constexpr int samples = 32;
        for (int index = 1; index <= samples; ++index)
        {
            const WorkflowPoint current = CubicPoint(
                route.points, static_cast<double>(index) / samples);
            if (PointSegmentDistance(point, previous, current) <= tolerance)
                return true;
            previous = current;
        }
        return false;
    }
    for (std::size_t index = 1; index < route.pointCount; ++index)
        if (PointSegmentDistance(point, route.points[index - 1],
            route.points[index]) <= tolerance) return true;
    return false;
}

WorkflowScene BuildWorkflowScene(const WorkflowCanvasModel& model,
    const WorkflowSceneBuildOptions& options,
    const WorkflowSceneTextProvider& textProvider)
{
    WorkflowScene scene;
    if (!options.clip.IsFinite() ||
        !std::isfinite(options.transform.scale) || options.transform.scale <= 0.0)
        return scene;

    const auto policy = ResolveWorkflowCanvasPresentation(
        options.transform.scale, options.dpiScale);
    const bool editorDecorations = ShouldDrawWorkflowEditorDecorations(options.target);
    if (options.showGrid)
    {
        WorkflowSceneCommand grid;
        grid.primitive = WorkflowScenePrimitive::Grid;
        grid.role = WorkflowSceneRole::Grid;
        grid.rectangle = options.clip;
        grid.gridOrigin = TransformWorkflowScenePoint(options.transform, {0, 0});
        grid.gridSpacing = 32.0 * options.transform.scale * policy.gridStepMultiplier;
        grid.color = policy.lod == WorkflowCanvasLod::Overview
            ? Color(38, 41, 48) : Color(42, 45, 53);
        grid.strokeWidth = ScaleWorkflowPixel(options.dpiScale, 1);
        if (grid.gridSpacing >= 12.0) scene.commands.push_back(std::move(grid));
    }

    for (const auto& [sectionId, section] : model.Sections())
    {
        const WorkflowSceneRect rectangle = TransformRect(
            options.transform, SectionPresentationBounds(section));
        if (!rectangle.IsFinite()) continue;
        const auto content = ResolveWorkflowSectionContentLayout(
            RoundedRect(rectangle), policy.lod, options.dpiScale);
        const bool selected = options.selectedSection &&
            *options.selectedSection == sectionId;
        const auto& style = section.style;
        const auto background = Color(style.backgroundColor.red,
            style.backgroundColor.green, style.backgroundColor.blue,
            style.backgroundOpacity);
        const auto header = Color(
            static_cast<std::uint8_t>((std::min)(255, style.backgroundColor.red + 11)),
            static_cast<std::uint8_t>((std::min)(255, style.backgroundColor.green + 12)),
            static_cast<std::uint8_t>((std::min)(255, style.backgroundColor.blue + 15)),
            style.backgroundOpacity);
        AddRectangle(scene, WorkflowScenePrimitive::FilledRectangle,
            WorkflowSceneRole::Section,
            {rectangle.left, static_cast<double>(content.header.bottom),
                rectangle.right, rectangle.bottom}, background);
        AddRectangle(scene, WorkflowScenePrimitive::FilledRectangle,
            WorkflowSceneRole::Section, PixelRect(content.header), header);
        if (style.borderWidth > 0.0)
            AddRectangle(scene, WorkflowScenePrimitive::StrokedRectangle,
                WorkflowSceneRole::Section, rectangle,
                Color(style.borderColor.red, style.borderColor.green,
                    style.borderColor.blue, style.borderOpacity),
                style.borderWidth * options.dpiScale);
        if (selected && editorDecorations)
            AddRectangle(scene, WorkflowScenePrimitive::StrokedRectangle,
                WorkflowSceneRole::Section, rectangle, Color(110, 180, 255),
                policy.selectionWidth);
        if (content.showTitle)
            AddText(scene, WorkflowSceneRole::Section, PixelRect(content.title),
                section.title, Color(style.titleColor.red,
                    style.titleColor.green, style.titleColor.blue),
                ScaleWorkflowPixel(options.dpiScale, 14),
                WorkflowSceneTextAlignment::Left, rectangle);
        if (selected && editorDecorations)
        {
            const double handle = ScaleWorkflowPixel(options.dpiScale, 7);
            AddRectangle(scene, WorkflowScenePrimitive::FilledRectangle,
                WorkflowSceneRole::Section,
                {rectangle.right - handle, rectangle.bottom - handle,
                    rectangle.right, rectangle.bottom}, Color(110, 180, 255));
        }
        ++scene.sectionCount;
    }

    for (const auto& [id, connection] : model.Runtime().Graph().Connections())
    {
        const auto sourcePresentation = model.Presentations().find(connection.sourceNodeId);
        const auto targetPresentation = model.Presentations().find(connection.targetNodeId);
        const WorkflowNode* sourceNode = model.Runtime().Graph().FindNode(
            connection.sourceNodeId);
        const WorkflowNode* targetNode = model.Runtime().Graph().FindNode(
            connection.targetNodeId);
        const PortDescriptor* sourcePort = sourceNode
            ? sourceNode->FindPort(connection.sourcePortId) : nullptr;
        const PortDescriptor* targetPort = targetNode
            ? targetNode->FindPort(connection.targetPortId) : nullptr;
        if (sourcePresentation == model.Presentations().end() ||
            targetPresentation == model.Presentations().end() || !sourceNode ||
            !targetNode || !sourcePort || !targetPort) continue;
        WorkflowSceneCommand command;
        const bool selected = options.selectedConnection &&
            *options.selectedConnection == id && editorDecorations;
        const auto route = CalculateWorkflowConnectionRoute(
            PortPoint(options.transform, sourcePresentation->second,
                *sourceNode, *sourcePort),
            PortPoint(options.transform, targetPresentation->second,
            *targetNode, *targetPort), model.ConnectionStyle(id),
            40.0 * options.transform.scale);
        command.primitive = route.style == WorkflowConnectionStyle::Curve
            ? WorkflowScenePrimitive::CubicBezier
            : WorkflowScenePrimitive::Polyline;
        command.role = WorkflowSceneRole::Connection;
        command.points = route.points;
        command.pointCount = route.pointCount;
        command.color = selected ? Color(170, 215, 255) : Color(94, 158, 230);
        command.strokeWidth = selected
            ? policy.connectionWidth + policy.selectionWidth
            : policy.connectionWidth;
        scene.commands.push_back(std::move(command));
        ++scene.connectionCount;
    }

    for (const auto& [nodeId, presentation] : model.Presentations())
    {
        const WorkflowNode* node = model.Runtime().Graph().FindNode(nodeId);
        if (!node) continue;
        std::size_t inputCount = 0, outputCount = 0;
        for (const auto& port : node->Ports())
            (port.direction == PortDirection::Input ? inputCount : outputCount)++;
        const WorkflowSceneRect rectangle = TransformRect(
            options.transform, NodePresentationBounds(presentation));
        if (!rectangle.IsFinite()) continue;
        const auto content = ResolveWorkflowNodeContentLayout(
            RoundedRect(rectangle), policy, inputCount, outputCount,
            options.dpiScale);
        const bool selected = options.selectedNodes &&
            options.selectedNodes->contains(nodeId);
        AddRectangle(scene, WorkflowScenePrimitive::FilledRectangle,
            WorkflowSceneRole::Node, rectangle, Color(50, 54, 64));
        AddRectangle(scene, WorkflowScenePrimitive::StrokedRectangle,
            WorkflowSceneRole::Node, rectangle,
            selected && editorDecorations ? Color(90, 170, 255) : Color(90, 95, 108),
            selected && editorDecorations ? policy.selectionWidth
                : ScaleWorkflowPixel(options.dpiScale, 1));
        const NodeExecutionStatus* status = model.Runtime().Status(nodeId);
        const double inset = ScaleWorkflowPixel(options.dpiScale, 7);
        const double dotSize = ScaleWorkflowPixel(options.dpiScale, 6);
        AddRectangle(scene, WorkflowScenePrimitive::FilledRectangle,
            WorkflowSceneRole::Node,
            {rectangle.right - inset - dotSize, rectangle.top + inset,
                rectangle.right - inset, rectangle.top + inset + dotSize},
            StatusColor(status), 1.0, rectangle);
        const double fontSize = ScaleWorkflowPixel(options.dpiScale, 14);
        if (content.showTitle)
            AddText(scene, WorkflowSceneRole::Node, PixelRect(content.title),
                node->Name(), Color(248, 248, 250), fontSize,
                WorkflowSceneTextAlignment::Left, rectangle);
        if (content.showSecondary)
        {
            std::string label = textProvider.secondaryLabel
                ? textProvider.secondaryLabel(*node) : node->Label();
            AddText(scene, WorkflowSceneRole::Node, PixelRect(content.secondary),
                std::move(label), Color(155, 180, 215), fontSize,
                WorkflowSceneTextAlignment::Left, rectangle);
        }
        if (content.showStatus)
        {
            std::string text = textProvider.statusText
                ? textProvider.statusText(status) : DefaultStatusText(status);
            AddText(scene, WorkflowSceneRole::Node, PixelRect(content.status),
                std::move(text), Color(145, 150, 162), fontSize,
                WorkflowSceneTextAlignment::Left, rectangle);
        }
        for (const auto& port : node->Ports())
        {
            const WorkflowPoint center = PortPoint(
                options.transform, presentation, *node, port);
            WorkflowSceneCommand circle;
            circle.primitive = WorkflowScenePrimitive::Circle;
            circle.role = WorkflowSceneRole::Node;
            circle.points[0] = center;
            circle.radius = policy.portRadius;
            circle.color = Color(105, 175, 235);
            circle.clip = rectangle;
            scene.commands.push_back(std::move(circle));
            const bool showLabel = port.direction == PortDirection::Input
                ? content.showInputLabels : content.showOutputLabels;
            std::string label = PortLabel(port);
            if (!showLabel || label.empty()) continue;
            const auto& column = port.direction == PortDirection::Input
                ? content.inputLabels : content.outputLabels;
            const int halfHeight = ScaleWorkflowPixel(options.dpiScale, 9);
            AddText(scene, WorkflowSceneRole::Node,
                {static_cast<double>(column.left), center.y - halfHeight,
                    static_cast<double>(column.right), center.y + halfHeight + 1.0},
                std::move(label), Color(185, 205, 230), fontSize,
                port.direction == PortDirection::Input
                    ? WorkflowSceneTextAlignment::Left
                    : WorkflowSceneTextAlignment::Right,
                rectangle);
        }
        if (selected && editorDecorations)
        {
            const double handle = ScaleWorkflowPixel(options.dpiScale, 7);
            AddRectangle(scene, WorkflowScenePrimitive::FilledRectangle,
                WorkflowSceneRole::Node,
                {rectangle.right - handle, rectangle.bottom - handle,
                    rectangle.right, rectangle.bottom}, Color(90, 170, 255));
        }
        ++scene.nodeCount;
    }
    return scene;
}
}
