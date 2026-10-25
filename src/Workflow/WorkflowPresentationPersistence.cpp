#include "Workflow/WorkflowPresentationPersistence.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>
#include <map>
#include <set>
#include <type_traits>

namespace Workflow
{
namespace
{
constexpr std::uint32_t kMagic = 0x31505057; // WPP1
constexpr std::size_t kMaximumStringBytes = 4096;
constexpr std::size_t kMaximumRoutePoints = 4096;

bool Finite(WorkflowPoint value) noexcept
{ return std::isfinite(value.x) && std::isfinite(value.y); }

bool ValidRoute(const EdgeRoutePresentation& route) noexcept
{
    if (route.mode != EdgeRouteMode::Auto && route.mode != EdgeRouteMode::Manual)
        return false;
    if (route.curve)
    {
        if (route.curve->segments.empty() ||
            route.curve->segments.size() > kMaximumRoutePoints) return false;
        for (const auto& segment : route.curve->segments)
            if (!Finite(segment.control1) || !Finite(segment.control2) ||
                !Finite(segment.endAnchor)) return false;
    }
    if (route.orthogonal)
    {
        if (route.orthogonal->interiorPoints.size() < 2 ||
            route.orthogonal->interiorPoints.size() > kMaximumRoutePoints)
            return false;
        for (const auto point : route.orthogonal->interiorPoints)
            if (!Finite(point)) return false;
    }
    return true;
}

class Writer
{
public:
    template<class T> void Scalar(T value)
    {
        static_assert(std::is_trivially_copyable_v<T>);
        const auto* first = reinterpret_cast<const std::byte*>(&value);
        bytes.insert(bytes.end(), first, first + sizeof(T));
    }
    void String(const std::string& value)
    {
        Scalar(static_cast<std::uint32_t>(value.size()));
        const auto* first = reinterpret_cast<const std::byte*>(value.data());
        bytes.insert(bytes.end(), first, first + value.size());
    }
    void Point(WorkflowPoint value) { Scalar(value.x); Scalar(value.y); }
    std::vector<std::byte> bytes;
};

class Reader
{
public:
    explicit Reader(std::span<const std::byte> source) : source_(source) {}
    template<class T> bool Scalar(T& value)
    {
        static_assert(std::is_trivially_copyable_v<T>);
        if (offset_ > source_.size() || source_.size() - offset_ < sizeof(T))
            return false;
        std::memcpy(&value, source_.data() + offset_, sizeof(T));
        offset_ += sizeof(T);
        return true;
    }
    bool String(std::string& value)
    {
        std::uint32_t size = 0;
        if (!Scalar(size) || size > kMaximumStringBytes ||
            offset_ > source_.size() || source_.size() - offset_ < size) return false;
        value.assign(reinterpret_cast<const char*>(source_.data() + offset_), size);
        offset_ += size;
        return true;
    }
    bool Point(WorkflowPoint& value)
    { return Scalar(value.x) && Scalar(value.y) && Finite(value); }
    [[nodiscard]] bool Done() const noexcept { return offset_ == source_.size(); }
private:
    std::span<const std::byte> source_;
    std::size_t offset_ = 0;
};

void WriteColor(Writer& writer, WorkflowPresentationColor color)
{ writer.Scalar(color.red); writer.Scalar(color.green); writer.Scalar(color.blue); }
bool ReadColor(Reader& reader, WorkflowPresentationColor& color)
{ return reader.Scalar(color.red) && reader.Scalar(color.green) && reader.Scalar(color.blue); }

void WriteRoute(Writer& writer, const EdgeRoutePresentation& route)
{
    writer.Scalar(static_cast<std::uint8_t>(route.mode));
    writer.Scalar(static_cast<std::uint8_t>(route.curve.has_value()));
    if (route.curve)
    {
        writer.Scalar(static_cast<std::uint32_t>(route.curve->segments.size()));
        for (const auto& segment : route.curve->segments)
        { writer.Point(segment.control1); writer.Point(segment.control2); writer.Point(segment.endAnchor); }
    }
    writer.Scalar(static_cast<std::uint8_t>(route.orthogonal.has_value()));
    if (route.orthogonal)
    {
        writer.Scalar(static_cast<std::uint32_t>(route.orthogonal->interiorPoints.size()));
        writer.Scalar(static_cast<std::uint8_t>(route.orthogonal->firstSegmentHorizontal));
        writer.Scalar(static_cast<std::uint8_t>(route.orthogonal->lastSegmentHorizontal));
        for (const auto point : route.orthogonal->interiorPoints) writer.Point(point);
    }
}

bool ReadRoute(Reader& reader, EdgeRoutePresentation& route)
{
    std::uint8_t mode = 0, hasCurve = 0, hasOrthogonal = 0;
    if (!reader.Scalar(mode) || mode > static_cast<std::uint8_t>(EdgeRouteMode::Manual) ||
        !reader.Scalar(hasCurve) || hasCurve > 1) return false;
    route.mode = static_cast<EdgeRouteMode>(mode);
    if (hasCurve)
    {
        std::uint32_t count = 0;
        if (!reader.Scalar(count) || count == 0 || count > kMaximumRoutePoints) return false;
        auto& segments = route.curve.emplace().segments;
        segments.resize(count);
        for (auto& segment : segments)
            if (!reader.Point(segment.control1) || !reader.Point(segment.control2) ||
                !reader.Point(segment.endAnchor)) return false;
    }
    if (!reader.Scalar(hasOrthogonal) || hasOrthogonal > 1) return false;
    if (hasOrthogonal)
    {
        std::uint32_t count = 0;
        std::uint8_t first = 0, last = 0;
        if (!reader.Scalar(count) || count < 2 || count > kMaximumRoutePoints ||
            !reader.Scalar(first) || first > 1 || !reader.Scalar(last) || last > 1)
            return false;
        auto& orthogonal = route.orthogonal.emplace();
        orthogonal.firstSegmentHorizontal = first != 0;
        orthogonal.lastSegmentHorizontal = last != 0;
        orthogonal.interiorPoints.resize(count);
        for (auto& point : orthogonal.interiorPoints)
            if (!reader.Point(point)) return false;
    }
    return ValidRoute(route);
}
}

WorkflowPresentationDocument CaptureWorkflowPresentation(
    const WorkflowCanvasModel& model)
{
    WorkflowPresentationDocument result;
    for (const auto& [id, presentation] : model.presentations_)
    { (void)id; result.nodes.push_back(presentation); }
    for (const auto& [id, connection] : model.runtime_.Graph().Connections())
    {
        (void)connection;
        result.connections.push_back({id, model.ConnectionStyle(id),
            model.ConnectionRoute(id)});
    }
    for (const auto& [id, section] : model.sections_)
    { (void)id; result.sections.push_back(section); }
    result.viewportPan = model.viewport_.Pan();
    result.viewportZoom = model.viewport_.Zoom();
    return result;
}

WorkflowPresentationLoadResult RestoreWorkflowPresentation(
    WorkflowCanvasModel& model, const WorkflowPresentationDocument& document)
{
    if (document.schemaVersion != kWorkflowPresentationSchemaVersion)
        return {WorkflowPresentationLoadStatus::UnsupportedVersion};
    if (document.nodes.size() > kMaximumWorkflowPresentationEntries ||
        document.connections.size() > kMaximumWorkflowPresentationEntries ||
        document.sections.size() > kMaximumWorkflowPresentationEntries ||
        !Finite(document.viewportPan) || !std::isfinite(document.viewportZoom) ||
        document.viewportZoom < WorkflowViewport::kMinimumZoom ||
        document.viewportZoom > WorkflowViewport::kMaximumZoom)
        return {WorkflowPresentationLoadStatus::Malformed};

    if (document.nodes.size() != model.presentations_.size() ||
        document.connections.size() != model.runtime_.Graph().Connections().size())
        return {WorkflowPresentationLoadStatus::IdentityMismatch};
    auto nodes = model.presentations_;
    std::set<NodeId> nodeIds;
    for (const auto& entry : document.nodes)
    {
        if (!nodeIds.insert(entry.nodeId).second || !model.runtime_.Graph().FindNode(entry.nodeId) ||
            !Finite(entry.position) || !std::isfinite(entry.width) ||
            !std::isfinite(entry.height) || entry.width < NodePresentation::kMinimumWidth ||
            entry.width > NodePresentation::kMaximumWidth ||
            entry.height < NodePresentation::kMinimumHeight ||
            entry.height > NodePresentation::kMaximumHeight)
            return {WorkflowPresentationLoadStatus::IdentityMismatch};
        nodes[entry.nodeId] = entry;
    }

    std::map<ConnectionId, WorkflowConnectionStyle> styles;
    std::map<ConnectionId, EdgeRoutePresentation> routes;
    std::set<ConnectionId> connectionIds;
    std::size_t recovered = 0;
    for (const auto& entry : document.connections)
    {
        if (!connectionIds.insert(entry.connectionId).second ||
            !model.runtime_.Graph().FindConnection(entry.connectionId))
            return {WorkflowPresentationLoadStatus::IdentityMismatch};
        if (entry.style != WorkflowConnectionStyle::Curve &&
            entry.style != WorkflowConnectionStyle::Orthogonal)
            return {WorkflowPresentationLoadStatus::Malformed};
        styles.emplace(entry.connectionId, entry.style);
        if (ValidRoute(entry.route) &&
            (entry.route.mode == EdgeRouteMode::Auto ||
             (entry.style == WorkflowConnectionStyle::Curve && entry.route.curve) ||
             (entry.style == WorkflowConnectionStyle::Orthogonal && entry.route.orthogonal)))
            routes.emplace(entry.connectionId, entry.route);
        else
        {
            routes.emplace(entry.connectionId, EdgeRoutePresentation{});
            ++recovered;
        }
    }

    std::map<WorkflowSectionId, WorkflowSectionPresentation> sections;
    std::set<NodeId> assignedMembers;
    for (const auto& section : document.sections)
    {
        if (section.id.value.empty() || section.id.value.size() > kMaximumStringBytes ||
            sections.contains(section.id) || !Finite(section.position) ||
            !std::isfinite(section.width) || !std::isfinite(section.height) ||
            section.width < WorkflowSectionPresentation::kMinimumWidth ||
            section.width > WorkflowSectionPresentation::kMaximumWidth ||
            section.height < WorkflowSectionPresentation::kMinimumHeight ||
            section.height > WorkflowSectionPresentation::kMaximumHeight ||
            section.title.size() > kMaximumStringBytes ||
            !std::isfinite(section.style.backgroundOpacity) ||
            !std::isfinite(section.style.borderOpacity) ||
            !std::isfinite(section.style.borderWidth))
            return {WorkflowPresentationLoadStatus::Malformed};
        for (const auto& member : section.members)
            if (!model.runtime_.Graph().FindNode(member) ||
                !assignedMembers.insert(member).second)
                return {WorkflowPresentationLoadStatus::IdentityMismatch};
        sections.emplace(section.id, section);
    }

    model.presentations_ = std::move(nodes);
    model.connectionStyles_ = std::move(styles);
    model.connectionRoutes_ = std::move(routes);
    model.sections_ = std::move(sections);
    model.viewport_.SetView(document.viewportPan, document.viewportZoom);
    return {WorkflowPresentationLoadStatus::Success, recovered};
}

std::vector<std::byte> SerializeWorkflowPresentation(
    const WorkflowPresentationDocument& document)
{
    if (document.schemaVersion != kWorkflowPresentationSchemaVersion ||
        document.nodes.size() > kMaximumWorkflowPresentationEntries ||
        document.connections.size() > kMaximumWorkflowPresentationEntries ||
        document.sections.size() > kMaximumWorkflowPresentationEntries ||
        !Finite(document.viewportPan) || !std::isfinite(document.viewportZoom) ||
        document.viewportZoom < WorkflowViewport::kMinimumZoom ||
        document.viewportZoom > WorkflowViewport::kMaximumZoom)
        return {};
    for (const auto& node : document.nodes)
        if (node.nodeId.Value().empty() || node.nodeId.Value().size() > kMaximumStringBytes ||
            !Finite(node.position) || !std::isfinite(node.width) ||
            !std::isfinite(node.height)) return {};
    for (const auto& edge : document.connections)
        if (edge.connectionId.Value().empty() ||
            edge.connectionId.Value().size() > kMaximumStringBytes ||
            (edge.style != WorkflowConnectionStyle::Curve &&
                edge.style != WorkflowConnectionStyle::Orthogonal) ||
            !ValidRoute(edge.route)) return {};
    for (const auto& section : document.sections)
        if (section.id.value.empty() || section.id.value.size() > kMaximumStringBytes ||
            section.title.size() > kMaximumStringBytes ||
            section.members.size() > kMaximumWorkflowPresentationEntries ||
            !Finite(section.position) || !std::isfinite(section.width) ||
            !std::isfinite(section.height) ||
            !std::isfinite(section.style.backgroundOpacity) ||
            !std::isfinite(section.style.borderOpacity) ||
            !std::isfinite(section.style.borderWidth)) return {};
    Writer writer;
    writer.Scalar(kMagic);
    writer.Scalar(document.schemaVersion);
    writer.Scalar(static_cast<std::uint32_t>(document.nodes.size()));
    for (const auto& node : document.nodes)
    {
        writer.String(node.nodeId.Value()); writer.Point(node.position);
        writer.Scalar(node.width); writer.Scalar(node.height);
    }
    writer.Scalar(static_cast<std::uint32_t>(document.connections.size()));
    for (const auto& edge : document.connections)
    {
        writer.String(edge.connectionId.Value());
        writer.Scalar(static_cast<std::uint8_t>(edge.style));
        WriteRoute(writer, edge.route);
    }
    writer.Scalar(static_cast<std::uint32_t>(document.sections.size()));
    for (const auto& section : document.sections)
    {
        writer.String(section.id.value); writer.String(section.title);
        writer.Point(section.position); writer.Scalar(section.width); writer.Scalar(section.height);
        writer.Scalar(static_cast<std::uint8_t>(section.collapsed));
        WriteColor(writer, section.style.backgroundColor);
        writer.Scalar(section.style.backgroundOpacity);
        WriteColor(writer, section.style.borderColor);
        writer.Scalar(section.style.borderOpacity); writer.Scalar(section.style.borderWidth);
        WriteColor(writer, section.style.titleColor);
        writer.Scalar(static_cast<std::uint32_t>(section.members.size()));
        for (const auto& member : section.members) writer.String(member.Value());
    }
    writer.Point(document.viewportPan); writer.Scalar(document.viewportZoom);
    if (writer.bytes.size() > kMaximumWorkflowPresentationBytes) return {};
    return std::move(writer.bytes);
}

WorkflowPresentationLoadResult DeserializeWorkflowPresentation(
    std::span<const std::byte> bytes, WorkflowPresentationDocument& document)
{
    if (bytes.empty()) return {WorkflowPresentationLoadStatus::NotPresent};
    if (bytes.size() > kMaximumWorkflowPresentationBytes)
        return {WorkflowPresentationLoadStatus::Malformed};
    Reader reader(bytes);
    WorkflowPresentationDocument parsed;
    std::uint32_t magic = 0;
    if (!reader.Scalar(magic) || magic != kMagic || !reader.Scalar(parsed.schemaVersion))
        return {WorkflowPresentationLoadStatus::Malformed};
    if (parsed.schemaVersion != kWorkflowPresentationSchemaVersion)
        return {WorkflowPresentationLoadStatus::UnsupportedVersion};
    std::uint32_t count = 0;
    if (!reader.Scalar(count) || count > kMaximumWorkflowPresentationEntries)
        return {WorkflowPresentationLoadStatus::Malformed};
    parsed.nodes.resize(count);
    for (auto& node : parsed.nodes)
    {
        std::string id;
        if (!reader.String(id) || !reader.Point(node.position) ||
            !reader.Scalar(node.width) || !reader.Scalar(node.height))
            return {WorkflowPresentationLoadStatus::Malformed};
        node.nodeId = NodeId{std::move(id)};
    }
    if (!reader.Scalar(count) || count > kMaximumWorkflowPresentationEntries)
        return {WorkflowPresentationLoadStatus::Malformed};
    parsed.connections.resize(count);
    for (auto& edge : parsed.connections)
    {
        std::uint8_t style = 0;
        std::string id;
        if (!reader.String(id) || !reader.Scalar(style) || style > 1 ||
            !ReadRoute(reader, edge.route)) return {WorkflowPresentationLoadStatus::Malformed};
        edge.connectionId = ConnectionId{std::move(id)};
        edge.style = static_cast<WorkflowConnectionStyle>(style);
    }
    if (!reader.Scalar(count) || count > kMaximumWorkflowPresentationEntries)
        return {WorkflowPresentationLoadStatus::Malformed};
    parsed.sections.resize(count);
    for (auto& section : parsed.sections)
    {
        std::uint8_t collapsed = 0;
        std::uint32_t members = 0;
        if (!reader.String(section.id.value) || !reader.String(section.title) ||
            !reader.Point(section.position) || !reader.Scalar(section.width) ||
            !reader.Scalar(section.height) || !reader.Scalar(collapsed) || collapsed > 1 ||
            !ReadColor(reader, section.style.backgroundColor) ||
            !reader.Scalar(section.style.backgroundOpacity) ||
            !ReadColor(reader, section.style.borderColor) ||
            !reader.Scalar(section.style.borderOpacity) ||
            !reader.Scalar(section.style.borderWidth) ||
            !ReadColor(reader, section.style.titleColor) ||
            !reader.Scalar(members) || members > kMaximumWorkflowPresentationEntries)
            return {WorkflowPresentationLoadStatus::Malformed};
        section.collapsed = collapsed != 0;
        for (std::uint32_t index = 0; index < members; ++index)
        {
            std::string id;
            if (!reader.String(id) ||
                !section.members.insert(NodeId{std::move(id)}).second)
                return {WorkflowPresentationLoadStatus::Malformed};
        }
    }
    if (!reader.Point(parsed.viewportPan) || !reader.Scalar(parsed.viewportZoom) ||
        !reader.Done()) return {WorkflowPresentationLoadStatus::Malformed};
    document = std::move(parsed);
    return {WorkflowPresentationLoadStatus::Success};
}
}
