#include "Workflow/WorkflowCanvasScene.h"
#include "Workflow/TransitionWorkflowNode.h"

#include <algorithm>
#include <cmath>
#include <limits>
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
    if (port.id.Value() == "visual.a") return "VISUAL A";
    if (port.id.Value() == "visual.b") return "VISUAL B";
    if (port.id.Value() == "relation.a") return "FORMULA A";
    if (port.id.Value() == "relation.b") return "FORMULA B";
    if (port.id.Value() == "relation.out") return "FORMULA";
    return {};
}

bool IsTransitionPortEmphasized(const WorkflowCanvasModel& model,
    const WorkflowNode& node, const PortDescriptor& port) noexcept
{
    if (node.TypeIdentity() != "transition" ||
        port.direction == PortDirection::Output) return true;
    const auto* state = model.InstanceStore().FindTransition(node.Id());
    if (!state) return false;
    const auto required = RequiredInputsForTransitionMode(*state);
    if (!required.valid) return false;
    if (port.id == kTransitionInputAPortId) return required.visualA;
    if (port.id == kTransitionInputBPortId) return required.visualB;
    if (port.id == kTransitionRelationInputAPortId) return required.relationA;
    if (port.id == kTransitionRelationInputBPortId) return required.relationB;
    if (port.id == kTransitionMatrixInputPortId) return required.matrix;
    return false;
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

WorkflowPoint WorldPortPoint(const NodePresentation& presentation,
    const WorkflowNode& node, const PortDescriptor& selected) noexcept
{
    std::size_t index = 0, count = 0;
    for (const auto& port : node.Ports())
        if (port.direction == selected.direction)
        {
            if (port.id == selected.id) index = count;
            ++count;
        }
    return CalculateNodePortAnchor(presentation, selected.direction,
        index, count, selected.side);
}

WorkflowPoint BoundaryPoint(WorkflowSceneRect rectangle, WorkflowPoint toward) noexcept
{
    const WorkflowPoint center{(rectangle.left + rectangle.right) * 0.5,
        (rectangle.top + rectangle.bottom) * 0.5};
    const double dx = toward.x - center.x;
    const double dy = toward.y - center.y;
    if (dx == 0.0 && dy == 0.0) return {rectangle.right, center.y};
    const double tx = dx == 0.0 ? std::numeric_limits<double>::infinity()
        : (dx > 0.0 ? rectangle.right - center.x : rectangle.left - center.x) / dx;
    const double ty = dy == 0.0 ? std::numeric_limits<double>::infinity()
        : (dy > 0.0 ? rectangle.bottom - center.y : rectangle.top - center.y) / dy;
    const double t = (std::min)(std::abs(tx), std::abs(ty));
    return {center.x + dx * t, center.y + dy * t};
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

EdgeRoutePresentation MaterializeManualRoute(
    WorkflowConnectionStyle style, WorkflowPoint source, WorkflowPoint target,
    const WorkflowConnectionRoute& automaticRoute)
{
    EdgeRoutePresentation state;
    state.mode = EdgeRouteMode::Manual;
    if (style == WorkflowConnectionStyle::Curve)
    {
        WorkflowPoint control1{};
        WorkflowPoint control2{};
        if (automaticRoute.pointCount >= 4)
        {
            control1 = automaticRoute.points[1];
            control2 = automaticRoute.points[2];
        }
        else
        {
            const auto controls = CalculateWorkflowConnectionBezier(source, target);
            control1 = controls[1];
            control2 = controls[2];
        }
        state.curve.emplace().segments.push_back(
            {control1, control2, target});
    }
    else
    {
        auto& orthogonal = state.orthogonal.emplace();
        if (automaticRoute.pointCount >= 4)
            orthogonal.interiorPoints.assign(automaticRoute.points.begin() + 1,
                automaticRoute.points.begin() + automaticRoute.pointCount - 1);
        orthogonal.firstSegmentHorizontal = orthogonal.interiorPoints.empty() ||
            std::abs(orthogonal.interiorPoints.front().y - source.y) <= 1e-9;
        orthogonal.lastSegmentHorizontal = orthogonal.interiorPoints.empty() ||
            std::abs(orthogonal.interiorPoints.back().y - target.y) <= 1e-9;
    }
    return state;
}

bool MoveCurveManualHandle(EdgeRoutePresentation& route,
    WorkflowConnectionPresentation::HandleKind kind,
    std::size_t segmentIndex, WorkflowPoint point) noexcept
{
    if (!route.curve || segmentIndex >= route.curve->segments.size() ||
        !std::isfinite(point.x) || !std::isfinite(point.y)) return false;
    auto& segment = route.curve->segments[segmentIndex];
    if (kind == WorkflowConnectionPresentation::HandleKind::CurveControl1)
        segment.control1 = point;
    else if (kind == WorkflowConnectionPresentation::HandleKind::CurveControl2)
        segment.control2 = point;
    else if (kind == WorkflowConnectionPresentation::HandleKind::CurveAnchor &&
        segmentIndex + 1 < route.curve->segments.size())
        segment.endAnchor = point;
    else return false;
    return true;
}

bool InsertCurveManualAnchor(EdgeRoutePresentation& route,
    WorkflowPoint source, WorkflowPoint target, WorkflowPoint nearPoint) noexcept
{
    if (!route.curve || route.curve->segments.empty() ||
        !std::isfinite(nearPoint.x) || !std::isfinite(nearPoint.y)) return false;
    std::size_t bestSegment = 0;
    double bestT = 0.5;
    double bestDistance = std::numeric_limits<double>::infinity();
    WorkflowPoint start = source;
    for (std::size_t segmentIndex = 0;
        segmentIndex < route.curve->segments.size(); ++segmentIndex)
    {
        const auto& segment = route.curve->segments[segmentIndex];
        const WorkflowPoint end = segmentIndex + 1 == route.curve->segments.size()
            ? target : segment.endAnchor;
        std::array<WorkflowPoint, 6> cubic{start, segment.control1,
            segment.control2, end};
        for (int sample = 1; sample < 32; ++sample)
        {
            const double t = static_cast<double>(sample) / 32.0;
            const WorkflowPoint point = CubicPoint(cubic, t);
            const double distance = std::hypot(point.x - nearPoint.x,
                point.y - nearPoint.y);
            if (distance < bestDistance)
            {
                bestDistance = distance;
                bestSegment = segmentIndex;
                bestT = t;
            }
        }
        start = end;
    }
    auto& segments = route.curve->segments;
    const WorkflowPoint p0 = bestSegment == 0
        ? source : segments[bestSegment - 1].endAnchor;
    const WorkflowPoint p1 = segments[bestSegment].control1;
    const WorkflowPoint p2 = segments[bestSegment].control2;
    const WorkflowPoint p3 = bestSegment + 1 == segments.size()
        ? target : segments[bestSegment].endAnchor;
    const auto lerp = [](WorkflowPoint a, WorkflowPoint b, double t)
    { return WorkflowPoint{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t}; };
    const WorkflowPoint q0 = lerp(p0, p1, bestT);
    const WorkflowPoint q1 = lerp(p1, p2, bestT);
    const WorkflowPoint q2 = lerp(p2, p3, bestT);
    const WorkflowPoint r0 = lerp(q0, q1, bestT);
    const WorkflowPoint r1 = lerp(q1, q2, bestT);
    const WorkflowPoint split = lerp(r0, r1, bestT);
    const EdgeRoutePresentation::CurveSegment left{q0, r0, split};
    const EdgeRoutePresentation::CurveSegment right{r1, q2, p3};
    segments[bestSegment] = left;
    segments.insert(segments.begin() + static_cast<std::ptrdiff_t>(bestSegment + 1), right);
    return true;
}

bool RemoveCurveManualAnchor(EdgeRoutePresentation& route,
    std::size_t segmentIndex) noexcept
{
    if (!route.curve || segmentIndex + 1 >= route.curve->segments.size()) return false;
    auto& segments = route.curve->segments;
    segments[segmentIndex] = {segments[segmentIndex].control1,
        segments[segmentIndex + 1].control2,
        segments[segmentIndex + 1].endAnchor};
    segments.erase(segments.begin() + static_cast<std::ptrdiff_t>(segmentIndex + 1));
    return true;
}

bool MoveOrthogonalManualSegment(EdgeRoutePresentation& route,
    std::size_t segmentIndex, double coordinate) noexcept
{
    if (!route.orthogonal || !std::isfinite(coordinate) || segmentIndex == 0 ||
        segmentIndex >= route.orthogonal->interiorPoints.size()) return false;
    auto& points = route.orthogonal->interiorPoints;
    WorkflowPoint& first = points[segmentIndex - 1];
    WorkflowPoint& second = points[segmentIndex];
    if (std::abs(first.y - second.y) <= std::abs(first.x - second.x))
        first.y = second.y = coordinate;
    else first.x = second.x = coordinate;
    return true;
}

WorkflowConnectionPresentation ResolveWorkflowConnectionPresentation(
    const WorkflowCanvasModel& model, const WorkflowConnection& connection,
    const WorkflowSceneTransform& transform) noexcept
{
    WorkflowConnectionPresentation result;
    const auto sourcePresentation = model.Presentations().find(connection.sourceNodeId);
    const auto targetPresentation = model.Presentations().find(connection.targetNodeId);
    const WorkflowNode* sourceNode = model.Runtime().Graph().FindNode(connection.sourceNodeId);
    const WorkflowNode* targetNode = model.Runtime().Graph().FindNode(connection.targetNodeId);
    const PortDescriptor* sourcePort = sourceNode
        ? sourceNode->FindPort(connection.sourcePortId) : nullptr;
    const PortDescriptor* targetPort = targetNode
        ? targetNode->FindPort(connection.targetPortId) : nullptr;
    if (sourcePresentation == model.Presentations().end() ||
        targetPresentation == model.Presentations().end() || !sourceNode ||
        !targetNode || !sourcePort || !targetPort) return result;

    const WorkflowPoint sourceWorld = WorldPortPoint(sourcePresentation->second,
        *sourceNode, *sourcePort);
    const WorkflowPoint targetWorld = WorldPortPoint(targetPresentation->second,
        *targetNode, *targetPort);
    WorkflowPoint source = TransformWorkflowScenePoint(transform, sourceWorld);
    WorkflowPoint target = TransformWorkflowScenePoint(transform, targetWorld);
    const auto sourceSection = model.SectionForNode(connection.sourceNodeId);
    const auto targetSection = model.SectionForNode(connection.targetNodeId);
    const bool sourceHidden = sourceSection &&
        model.Sections().at(*sourceSection).collapsed;
    const bool targetHidden = targetSection &&
        model.Sections().at(*targetSection).collapsed;
    if (sourceHidden && targetHidden && sourceSection == targetSection) return result;
    if (sourceHidden)
    {
        source = BoundaryPoint(TransformRect(transform,
            SectionPresentationBounds(model.Sections().at(*sourceSection))), target);
        result.boundaryProxies[result.boundaryProxyCount++] = source;
    }
    if (targetHidden)
    {
        target = BoundaryPoint(TransformRect(transform,
            SectionPresentationBounds(model.Sections().at(*targetSection))), source);
        result.boundaryProxies[result.boundaryProxyCount++] = target;
    }

    const WorkflowConnectionStyle style = model.ConnectionStyle(connection.id);
    const EdgeRoutePresentation routeState = model.ConnectionRoute(connection.id);
    if (routeState.mode == EdgeRouteMode::Manual && !sourceHidden && !targetHidden &&
        style == WorkflowConnectionStyle::Curve && routeState.curve &&
        !routeState.curve->segments.empty())
    {
        WorkflowPoint start = source;
        for (std::size_t index = 0; index < routeState.curve->segments.size(); ++index)
        {
            const auto& stateSegment = routeState.curve->segments[index];
            const WorkflowPoint control1 = TransformWorkflowScenePoint(
                transform, stateSegment.control1);
            const WorkflowPoint control2 = TransformWorkflowScenePoint(
                transform, stateSegment.control2);
            const WorkflowPoint end = index + 1 == routeState.curve->segments.size()
                ? target : TransformWorkflowScenePoint(transform, stateSegment.endAnchor);
            WorkflowConnectionRoute segment;
            segment.style = WorkflowConnectionStyle::Curve;
            segment.points = {start, control1, control2, end};
            segment.pointCount = 4;
            result.curveSegments.push_back(segment);
            result.controlGuides.push_back({start, control1});
            result.controlGuides.push_back({end, control2});
            result.manualHandles.push_back({control1,
                WorkflowConnectionPresentation::HandleKind::CurveControl1, index});
            result.manualHandles.push_back({control2,
                WorkflowConnectionPresentation::HandleKind::CurveControl2, index});
            if (index + 1 < routeState.curve->segments.size())
                result.manualHandles.push_back({end,
                    WorkflowConnectionPresentation::HandleKind::CurveAnchor, index});
            start = end;
        }
        result.route = result.curveSegments.front();
    }
    else if (routeState.mode == EdgeRouteMode::Manual && !sourceHidden &&
        !targetHidden && style == WorkflowConnectionStyle::Orthogonal &&
        routeState.orthogonal && routeState.orthogonal->interiorPoints.size() >= 2)
    {
        auto interior = routeState.orthogonal->interiorPoints;
        if (routeState.orthogonal->firstSegmentHorizontal)
            interior.front().y = sourceWorld.y;
        else interior.front().x = sourceWorld.x;
        if (routeState.orthogonal->lastSegmentHorizontal)
            interior.back().y = targetWorld.y;
        else interior.back().x = targetWorld.x;
        result.route.style = WorkflowConnectionStyle::Orthogonal;
        result.route.points[0] = source;
        std::size_t count = 1;
        for (const auto& point : interior)
            if (count + 1 < result.route.points.size())
                result.route.points[count++] = TransformWorkflowScenePoint(transform, point);
        result.route.points[count++] = target;
        result.route.pointCount = count;
        for (std::size_t index = 1; index + 2 < count; ++index)
        {
            const WorkflowPoint a = result.route.points[index];
            const WorkflowPoint b = result.route.points[index + 1];
            result.manualHandles.push_back({{(a.x + b.x) * 0.5,
                (a.y + b.y) * 0.5},
                WorkflowConnectionPresentation::HandleKind::OrthogonalSegment, index});
        }
    }
    else result.route = CalculateWorkflowConnectionRoute(source, target,
        style, 40.0 * transform.scale);
    result.visible = result.route.pointCount >= 2;
    return result;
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
    const auto theme=[&](WorkspaceUI::Color WorkspaceUI::DesignTokens::*role,WorkflowSceneColor fallback) {
        if(!editorDecorations||!options.tokens)return fallback;
        const auto value=options.tokens->*role;
        return Color(value&255,(value>>8)&255,(value>>16)&255);
    };
    if (options.showGrid)
    {
        WorkflowSceneCommand grid;
        grid.primitive = WorkflowScenePrimitive::Grid;
        grid.role = WorkflowSceneRole::Grid;
        grid.rectangle = options.clip;
        grid.gridOrigin = TransformWorkflowScenePoint(options.transform, {0, 0});
        grid.gridSpacing = 32.0 * options.transform.scale * policy.gridStepMultiplier;
        grid.color = policy.lod == WorkflowCanvasLod::Overview
            ? theme(&WorkspaceUI::DesignTokens::separator,Color(38, 41, 48)) : theme(&WorkspaceUI::DesignTokens::separator,Color(42, 45, 53));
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
        const bool selected = (options.selectedSections &&
            options.selectedSections->contains(sectionId)) ||
            (options.selectedSection && *options.selectedSection == sectionId);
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
                WorkflowSceneRole::Section, rectangle, theme(&WorkspaceUI::DesignTokens::focus,Color(110, 180, 255)),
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
                    rectangle.right, rectangle.bottom}, theme(&WorkspaceUI::DesignTokens::focus,Color(110, 180, 255)));
        }
        ++scene.sectionCount;
    }

    for (const auto& [id, connection] : model.Runtime().Graph().Connections())
    {
        const auto presentation = ResolveWorkflowConnectionPresentation(
            model, connection, options.transform);
        if (!presentation.visible) continue;
        const bool selected = options.selectedConnection &&
            *options.selectedConnection == id && editorDecorations;
        const auto appendRoute = [&](const WorkflowConnectionRoute& route)
        {
            WorkflowSceneCommand command;
            command.primitive = route.style == WorkflowConnectionStyle::Curve
                ? WorkflowScenePrimitive::CubicBezier
                : WorkflowScenePrimitive::Polyline;
            command.role = WorkflowSceneRole::Connection;
            command.points = route.points;
            command.pointCount = route.pointCount;
            command.color = selected ? theme(&WorkspaceUI::DesignTokens::focus,Color(170, 215, 255)) : theme(&WorkspaceUI::DesignTokens::accent,Color(94, 158, 230));
            command.strokeWidth = selected
                ? policy.connectionWidth + policy.selectionWidth
                : policy.connectionWidth;
            scene.commands.push_back(std::move(command));
        };
        if (presentation.curveSegments.empty()) appendRoute(presentation.route);
        else for (const auto& segment : presentation.curveSegments) appendRoute(segment);
        for (std::size_t index = 0; index < presentation.boundaryProxyCount; ++index)
        {
            WorkflowSceneCommand proxy;
            proxy.primitive = WorkflowScenePrimitive::Circle;
            proxy.role = WorkflowSceneRole::BoundaryProxy;
            proxy.points[0] = presentation.boundaryProxies[index];
            proxy.radius = ScaleWorkflowPixel(options.dpiScale, 5);
            proxy.color = theme(&WorkspaceUI::DesignTokens::accent,Color(94, 158, 230));
            scene.commands.push_back(std::move(proxy));
        }
        if (selected)
        {
            for (const auto& guidePoints : presentation.controlGuides)
            {
                WorkflowSceneCommand guide;
                guide.primitive = WorkflowScenePrimitive::Polyline;
                guide.role = WorkflowSceneRole::RouteGuide;
                guide.points[0] = guidePoints[0];
                guide.points[1] = guidePoints[1];
                guide.pointCount = 2;
                guide.color = Color(132, 143, 158, 150);
                guide.strokeWidth = ScaleWorkflowPixel(options.dpiScale, 1);
                scene.commands.push_back(std::move(guide));
            }
            for (const auto& routeHandle : presentation.manualHandles)
            {
                WorkflowSceneCommand handle;
                handle.primitive = WorkflowScenePrimitive::Circle;
                handle.role = WorkflowSceneRole::RouteHandle;
                handle.points[0] = routeHandle.point;
                handle.radius = ScaleWorkflowPixel(options.dpiScale,
                    routeHandle.kind == WorkflowConnectionPresentation::HandleKind::CurveAnchor
                        ? 7 : 6);
                handle.color = routeHandle.kind ==
                    WorkflowConnectionPresentation::HandleKind::OrthogonalSegment
                    ? Color(110, 205, 180) : Color(245, 184, 72);
                scene.commands.push_back(std::move(handle));
            }
        }
        ++scene.connectionCount;
    }

    for (const auto& [nodeId, presentation] : model.Presentations())
    {
        if (!model.IsNodeVisible(nodeId)) continue;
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
            WorkflowSceneRole::Node, rectangle, theme(&WorkspaceUI::DesignTokens::panelSurface,Color(50, 54, 64)));
        AddRectangle(scene, WorkflowScenePrimitive::StrokedRectangle,
            WorkflowSceneRole::Node, rectangle,
            selected && editorDecorations ? theme(&WorkspaceUI::DesignTokens::accent,Color(90, 170, 255)) : theme(&WorkspaceUI::DesignTokens::controlBorder,Color(90, 95, 108)),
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
                node->Name(), theme(&WorkspaceUI::DesignTokens::primaryText,Color(248, 248, 250)), fontSize,
                WorkflowSceneTextAlignment::Left, rectangle);
        if (content.showSecondary)
        {
            std::string label = textProvider.secondaryLabel
                ? textProvider.secondaryLabel(*node) : node->Label();
            AddText(scene, WorkflowSceneRole::Node, PixelRect(content.secondary),
                std::move(label), theme(&WorkspaceUI::DesignTokens::secondaryText,Color(155, 180, 215)), fontSize,
                WorkflowSceneTextAlignment::Left, rectangle);
        }
        if (content.showStatus)
        {
            std::string text = textProvider.statusText
                ? textProvider.statusText(status) : DefaultStatusText(status);
            AddText(scene, WorkflowSceneRole::Node, PixelRect(content.status),
                std::move(text), theme(&WorkspaceUI::DesignTokens::secondaryText,Color(145, 150, 162)), fontSize,
                WorkflowSceneTextAlignment::Left, rectangle);
        }
        for (const auto& port : node->Ports())
        {
            const WorkflowPoint center = PortPoint(
                options.transform, presentation, *node, port);
            const bool emphasized = IsTransitionPortEmphasized(
                model, *node, port);
            WorkflowSceneCommand circle;
            circle.primitive = WorkflowScenePrimitive::Circle;
            circle.role = WorkflowSceneRole::Node;
            circle.points[0] = center;
            circle.radius = policy.portRadius;
            circle.color = emphasized
                ? Color(105, 175, 235) : Color(82, 91, 108);
            circle.clip = rectangle;
            scene.commands.push_back(std::move(circle));
            const bool showLabel = port.direction == PortDirection::Input
                ? content.showInputLabels : content.showOutputLabels;
            std::string label = PortLabel(port);
            if (!showLabel || label.empty()) continue;
            const auto& column = port.direction == PortDirection::Input
                ? content.inputLabels : content.outputLabels;
            const bool compactPortLabel = port.direction == PortDirection::Input
                ? inputCount > 2 : outputCount > 2;
            const int halfHeight = ScaleWorkflowPixel(options.dpiScale,
                compactPortLabel ? 6 : 9);
            const double portFontSize = ScaleWorkflowPixel(options.dpiScale,
                compactPortLabel ? 11 : 14);
            AddText(scene, WorkflowSceneRole::Node,
                {static_cast<double>(column.left), center.y - halfHeight,
                    static_cast<double>(column.right), center.y + halfHeight + 1.0},
                std::move(label), emphasized
                    ? Color(185, 205, 230) : Color(120, 128, 145), portFontSize,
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
                    rectangle.right, rectangle.bottom}, theme(&WorkspaceUI::DesignTokens::accent,Color(90, 170, 255)));
        }
        ++scene.nodeCount;
    }
    return scene;
}
}
