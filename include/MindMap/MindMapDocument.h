#pragma once

#include "Workflow/WorkflowIdentity.h"

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace MindMap
{
struct MapIdTag;
struct NodeIdTag;
struct LinkIdTag;
struct ImageIdTag;
struct PageIdTag;
using MapId = Workflow::StableId<MapIdTag>;
using NodeId = Workflow::StableId<NodeIdTag>;
using LinkId = Workflow::StableId<LinkIdTag>;
using ImageId = Workflow::StableId<ImageIdTag>;
using PageId = Workflow::StableId<PageIdTag>;

struct Point { double x=0.0,y=0.0; auto operator<=>(const Point&) const=default; };
struct Geometry
{
    static constexpr double kMinimumWidth=48.0,kMaximumWidth=1600.0;
    static constexpr double kMinimumHeight=32.0,kMaximumHeight=1200.0;
    double width=180.0,height=56.0;
    auto operator<=>(const Geometry&) const=default;
};
enum class NodeShape : std::uint8_t
{ Rectangle,RoundedRectangle,Diamond,Ellipse,Capsule,PlainText };
enum class ContentType : std::uint8_t { Text,Table,Image,Container };
enum class NodeSizeMode : std::uint8_t { AutoFitContent,Manual,Minimum,Crop };
enum class TextAlignment : std::uint8_t { Left,Center,Right };
enum class LayoutMode : std::uint8_t
{ Rightward,Leftward,Downward,Upward,Bilateral,Radial,Freeform };
enum class ConnectionRouting : std::uint8_t { Straight,Bezier,Orthogonal };
enum class ConnectorAnchor : std::uint8_t { Automatic,Top,Bottom,Left,Right };
enum class LineDash : std::uint8_t { Solid,Dash,Dot };

struct NodeStyle
{
    std::uint32_t fillColor=0x002b3440u,borderColor=0x006b7788u,
        textColor=0x00f1f4f8u;
    double borderWidth=1.0,cornerRadius=12.0,fontSize=14.0;
    TextAlignment alignment=TextAlignment::Center;
    // Screen-space degrees clockwise, 0 points right. Solid is the legacy default.
    bool gradient=false;
    bool transparentStart=false,transparentEnd=false;
    std::uint32_t gradientEnd=0x00845766u;
    std::uint32_t gradientDegrees=90;
    auto operator<=>(const NodeStyle&) const=default;
};
struct StaticTable
{
    bool headerRow=true;
    std::vector<std::vector<std::wstring>> cells{{L"Header",L"Value"},{L"",L""}};
    auto operator<=>(const StaticTable&) const=default;
};
struct EmbeddedImage
{
    ImageId id; std::wstring name,mediaType; std::uint32_t width=0,height=0;
    std::vector<std::uint8_t> encodedBytes;
    auto operator<=>(const EmbeddedImage&) const=default;
};
struct ConnectorStyle
{
    ConnectionRouting routing=ConnectionRouting::Bezier;
    ConnectorAnchor sourceAnchor=ConnectorAnchor::Automatic,
        targetAnchor=ConnectorAnchor::Automatic;
    std::uint32_t color=0x006b7788u; double width=2.0;
    LineDash dash=LineDash::Solid; bool arrowhead=false;
    auto operator<=>(const ConnectorStyle&) const=default;
};
struct ConnectorStyleOverrides
{
    std::optional<ConnectionRouting> routing;
    std::optional<ConnectorAnchor> sourceAnchor,targetAnchor;
    std::optional<std::uint32_t> color;
    std::optional<double> width;
    std::optional<LineDash> dash;
    std::optional<bool> arrowhead;
    [[nodiscard]] bool Empty() const noexcept
    {return !routing&&!sourceAnchor&&!targetAnchor&&!color&&!width&&!dash&&!arrowhead;}
    auto operator<=>(const ConnectorStyleOverrides&) const=default;
};

class Viewport
{
public:
    static constexpr double kMinimumZoom=0.25,kMaximumZoom=2.5;
    [[nodiscard]] Point WorldToScreen(Point point) const noexcept;
    [[nodiscard]] Point ScreenToWorld(Point point) const noexcept;
    void PanBy(Point screenDelta) noexcept;
    [[nodiscard]] bool ZoomAt(Point screenAnchor,double factor) noexcept;
    void SetView(Point pan,double zoom) noexcept;
    [[nodiscard]] Point Pan() const noexcept{return pan_;}
    [[nodiscard]] double Zoom() const noexcept{return zoom_;}
    auto operator<=>(const Viewport&) const=default;
private: Point pan_{}; double zoom_=1.0;
};

struct Node
{
    NodeId id; std::wstring title; Point position{}; std::optional<NodeId> parent;
    bool collapsed=false; Geometry geometry{};
    NodeShape shape=NodeShape::RoundedRectangle; ContentType contentType=ContentType::Text;
    NodeStyle style; StaticTable table; std::optional<ImageId> image;
    bool preserveImageAspect=true; NodeSizeMode sizeMode=NodeSizeMode::AutoFitContent;
    bool lockAspectRatio=false; std::vector<NodeId> members;
    auto operator<=>(const Node&) const=default;
};
struct ReferenceLink
{
    LinkId id; NodeId source,target; ConnectorStyle style;
    auto operator<=>(const ReferenceLink&) const=default;
};

// An inactive page owns the same semantic graph payload as the active page.
// The active page remains in Document's established fields for source and
// binary compatibility; SwitchPage swaps payloads, so no page is duplicated.
struct StoredPage
{
    PageId id; std::wstring name;
    MapId mapId; std::map<NodeId,Node> nodes;
    std::map<LinkId,ReferenceLink> referenceLinks;
    std::map<ImageId,EmbeddedImage> images;
    std::uint64_t nextNodeOrdinal=1,nextLinkOrdinal=1,nextImageOrdinal=1;
    Viewport viewport; LayoutMode layoutMode=LayoutMode::Rightward;
    ConnectorStyle parentConnector; bool showGrid=false;
    std::map<NodeId,ConnectorStyleOverrides> parentConnectorOverrides;
    auto operator<=>(const StoredPage&) const=default;
};

struct Document
{
    static constexpr std::uint32_t kVersion=3;
    std::uint32_t version=kVersion; MapId id{std::string("mindmap.main")};
    std::map<NodeId,Node> nodes; std::map<LinkId,ReferenceLink> referenceLinks;
    std::map<ImageId,EmbeddedImage> images;
    std::uint64_t nextNodeOrdinal=1,nextLinkOrdinal=1,nextImageOrdinal=1;
    Viewport viewport; LayoutMode layoutMode=LayoutMode::Rightward;
    ConnectorStyle parentConnector; bool showGrid=false;
    // A parent edge is identified by its child NodeId. Only explicitly
    // overridden properties are stored; all others inherit parentConnector.
    std::map<NodeId,ConnectorStyleOverrides> parentConnectorOverrides;
    PageId activePageId{std::string("mindmap.page.1")};
    std::wstring activePageName=L"Mind Map 1";
    std::vector<StoredPage> inactivePages;
    std::vector<PageId> pageOrder{activePageId};
    std::uint64_t nextPageOrdinal=2;

    [[nodiscard]] bool IsValid(std::wstring* diagnostic=nullptr) const;
    [[nodiscard]] std::optional<NodeId> CreateRoot(std::wstring title,Point position={});
    [[nodiscard]] std::optional<NodeId> CreateChild(const NodeId& parent,std::wstring title);
    [[nodiscard]] bool Rename(const NodeId& node,std::wstring title);
    [[nodiscard]] bool Move(const NodeId& node,Point delta);
    [[nodiscard]] bool SetGeometry(const NodeId& node,Point position,Geometry geometry);
    [[nodiscard]] bool SetShape(const NodeId& node,NodeShape shape);
    [[nodiscard]] bool SetStyle(const NodeId& node,NodeStyle style);
    [[nodiscard]] bool SetContentType(const NodeId& node,ContentType type);
    [[nodiscard]] bool SetCollapsed(const NodeId& node,bool collapsed);
    [[nodiscard]] bool Reparent(const NodeId& node,std::optional<NodeId> parent);
    [[nodiscard]] bool DeleteSubtree(const NodeId& node);
    [[nodiscard]] std::optional<LinkId> AddReferenceLink(const NodeId& source,const NodeId& target);
    [[nodiscard]] bool RemoveReferenceLink(const LinkId& link);
    [[nodiscard]] ConnectorStyle EffectiveParentConnector(const NodeId& child) const;
    [[nodiscard]] bool SetParentConnectorOverrides(const NodeId& child,
        ConnectorStyleOverrides overrides);
    [[nodiscard]] bool ResetParentConnectorOverrides(const NodeId& child);
    [[nodiscard]] std::vector<NodeId> DuplicateNodes(const std::vector<NodeId>& source,
        Point offset={24.0,24.0});
    [[nodiscard]] std::vector<NodeId> CopyNodesFrom(const Document& sourceDocument,
        const std::vector<NodeId>& source,Point offset={24.0,24.0});
    [[nodiscard]] std::optional<ImageId> AddImage(EmbeddedImage image);
    [[nodiscard]] bool BindImage(const NodeId& node,std::optional<ImageId> image,
        bool preserveAspect=true);
    [[nodiscard]] bool InsertTableRow(const NodeId& node,std::size_t index);
    [[nodiscard]] bool DeleteTableRow(const NodeId& node,std::size_t index);
    [[nodiscard]] bool InsertTableColumn(const NodeId& node,std::size_t index);
    [[nodiscard]] bool DeleteTableColumn(const NodeId& node,std::size_t index);
    [[nodiscard]] bool SetTableCell(const NodeId& node,std::size_t row,
        std::size_t column,std::wstring text);
    [[nodiscard]] static double ContentScale(NodeShape shape) noexcept;
    [[nodiscard]] bool SetNodeSizeMode(const NodeId& node,NodeSizeMode mode);
    [[nodiscard]] bool SetLockAspectRatio(const NodeId& node,bool locked);
    [[nodiscard]] bool AutoFitNode(const NodeId& node);
    [[nodiscard]] bool SetContainerMembers(const NodeId& container,
        std::vector<NodeId> members);
    [[nodiscard]] bool RemoveFromContainer(const NodeId& container,const NodeId& member);
    [[nodiscard]] std::vector<NodeId> Children(const NodeId& parent) const;
    [[nodiscard]] bool IsVisible(const NodeId& node) const;
    [[nodiscard]] bool HitTest(const NodeId& node,Point world) const;
    [[nodiscard]] Point ConnectionAnchor(const NodeId& node,Point toward,
        ConnectorAnchor anchor=ConnectorAnchor::Automatic) const;
    void ApplyTreeLayout(std::optional<NodeId> branch=std::nullopt,
        double horizontalSpacing=80.0,double verticalSpacing=32.0);
    [[nodiscard]] bool FitToContent(double width,double height,double padding=60.0) noexcept;
    [[nodiscard]] std::vector<PageId> Pages() const;
    [[nodiscard]] std::wstring PageName(const PageId& page) const;
    [[nodiscard]] std::optional<PageId> AddPage(std::wstring name);
    [[nodiscard]] std::optional<PageId> DuplicatePage(const PageId& source,
        std::wstring name);
    [[nodiscard]] bool RenamePage(const PageId& page,std::wstring name);
    [[nodiscard]] bool DeletePage(const PageId& page);
    [[nodiscard]] bool MovePage(const PageId& page,std::size_t index);
    [[nodiscard]] bool SwitchPage(const PageId& page);
    auto operator<=>(const Document&) const=default;
};
}
