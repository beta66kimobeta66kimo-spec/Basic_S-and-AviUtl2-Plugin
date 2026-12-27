#include "MindMap/MindMapDocument.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <set>

namespace MindMap
{
namespace
{
constexpr std::size_t kMaximumTableRows=100,kMaximumTableColumns=50;
constexpr std::size_t kMaximumImageBytes=32u*1024u*1024u;
constexpr std::size_t kMaximumPages=64;

Geometry ContentGeometry(const Node& node,const EmbeddedImage* image=nullptr)
{
    if(node.contentType==ContentType::Table)
    {
        std::size_t columns=0,longest=0;
        for(const auto& row:node.table.cells)
        {columns=(std::max)(columns,row.size());for(const auto& value:row)
            longest=(std::max)(longest,value.size());}
        const double column=std::clamp(44.0+static_cast<double>(longest)*6.5,76.0,220.0);
        return {std::clamp(column*static_cast<double>((std::max<std::size_t>)(1,columns))+20.0,
            180.0,960.0),std::clamp(42.0+static_cast<double>(node.table.cells.size())*30.0,
            86.0,640.0)};
    }
    if(node.contentType==ContentType::Image&&image&&image->width&&image->height)
    {
        const double maximum=520.0,minimum=140.0;
        const double scale=(std::min)(1.0,maximum/(std::max)(image->width,image->height));
        return {std::clamp(image->width*scale+16.0,minimum,Geometry::kMaximumWidth),
            std::clamp(image->height*scale+44.0,96.0,Geometry::kMaximumHeight)};
    }
    const double width=std::clamp(72.0+static_cast<double>(node.title.size())*7.5,
        140.0,420.0);
    return {width,node.contentType==ContentType::Container?72.0:56.0};
}
std::wstring Trim(std::wstring value)
{
    const auto visible=[](wchar_t c){return !iswspace(c);};
    const auto first=std::find_if(value.begin(),value.end(),visible);
    const auto last=std::find_if(value.rbegin(),value.rend(),visible).base();
    return first<last?std::wstring(first,last):std::wstring{};
}
bool ValidGeometry(Point p,const Geometry& g)
{
    return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(g.width)&&
        std::isfinite(g.height)&&g.width>=Geometry::kMinimumWidth&&
        g.width<=Geometry::kMaximumWidth&&g.height>=Geometry::kMinimumHeight&&
        g.height<=Geometry::kMaximumHeight;
}
bool ValidStyle(const NodeStyle& s)
{
    return s.gradientEnd<=0xffffffu&&s.gradientDegrees<360&&
        s.fillColor<=0xffffffu&&s.borderColor<=0xffffffu&&
        s.textColor<=0xffffffu&&std::isfinite(s.borderWidth)&&
        std::isfinite(s.cornerRadius)&&std::isfinite(s.fontSize)&&
        s.borderWidth>=0.0&&s.borderWidth<=32.0&&s.cornerRadius>=0.0&&
        s.cornerRadius<=400.0&&s.fontSize>=6.0&&s.fontSize<=96.0&&
        s.alignment>=TextAlignment::Left&&s.alignment<=TextAlignment::Right;
}
bool ValidConnector(const ConnectorStyle& s)
{
    return s.color<=0xffffffu&&std::isfinite(s.width)&&s.width>=0.5&&s.width<=32.0&&
        s.routing>=ConnectionRouting::Straight&&s.routing<=ConnectionRouting::Orthogonal&&
        s.sourceAnchor>=ConnectorAnchor::Automatic&&s.sourceAnchor<=ConnectorAnchor::Right&&
        s.targetAnchor>=ConnectorAnchor::Automatic&&s.targetAnchor<=ConnectorAnchor::Right&&
        s.dash>=LineDash::Solid&&s.dash<=LineDash::Dot;
}
bool ValidConnectorOverrides(const ConnectorStyleOverrides& s)
{
    ConnectorStyle effective;
    if(s.routing)effective.routing=*s.routing;
    if(s.sourceAnchor)effective.sourceAnchor=*s.sourceAnchor;
    if(s.targetAnchor)effective.targetAnchor=*s.targetAnchor;
    if(s.color)effective.color=*s.color;
    if(s.width)effective.width=*s.width;
    if(s.dash)effective.dash=*s.dash;
    if(s.arrowhead)effective.arrowhead=*s.arrowhead;
    return !s.Empty()&&ValidConnector(effective);
}
}

Point Viewport::WorldToScreen(Point point) const noexcept
{return {point.x*zoom_+pan_.x,point.y*zoom_+pan_.y};}
Point Viewport::ScreenToWorld(Point point) const noexcept
{return {(point.x-pan_.x)/zoom_,(point.y-pan_.y)/zoom_};}
void Viewport::PanBy(Point delta) noexcept
{if(std::isfinite(delta.x)&&std::isfinite(delta.y)){pan_.x+=delta.x;pan_.y+=delta.y;}}
bool Viewport::ZoomAt(Point anchor,double factor) noexcept
{
    if(!std::isfinite(factor)||factor<=0.0)return false;
    const Point world=ScreenToWorld(anchor);
    const double next=std::clamp(zoom_*factor,kMinimumZoom,kMaximumZoom);
    if(next==zoom_)return false;
    zoom_=next;pan_={anchor.x-world.x*zoom_,anchor.y-world.y*zoom_};return true;
}
void Viewport::SetView(Point pan,double zoom) noexcept
{
    if(std::isfinite(pan.x)&&std::isfinite(pan.y))pan_=pan;
    if(std::isfinite(zoom))zoom_=std::clamp(zoom,kMinimumZoom,kMaximumZoom);
}

bool Document::IsValid(std::wstring* diagnostic) const
{
    const auto fail=[&](const wchar_t* text){if(diagnostic)*diagnostic=text;return false;};
    if(version!=kVersion||!id.IsValid()||!activePageId.IsValid()||
        Trim(activePageName).empty()||pageOrder.empty()||pageOrder.size()>kMaximumPages||
        layoutMode<LayoutMode::Rightward||
        layoutMode>LayoutMode::Freeform)return fail(L"Unsupported Mind Map document.");
    if(!ValidConnector(parentConnector))return fail(L"Invalid Mind Map connector style.");
    std::map<NodeId,NodeId> membership;
    for(const auto& [key,node]:nodes)
    {
        if(!key.IsValid()||key!=node.id||Trim(node.title).empty()||
            node.shape<NodeShape::Rectangle||node.shape>NodeShape::PlainText||
            node.contentType<ContentType::Text||node.contentType>ContentType::Container||
            node.sizeMode<NodeSizeMode::AutoFitContent||node.sizeMode>NodeSizeMode::Crop||
            !ValidGeometry(node.position,node.geometry)||!ValidStyle(node.style))
            return fail(L"Invalid Mind Map node.");
        if(node.parent&&!nodes.contains(*node.parent))return fail(L"Missing parent node.");
        std::set<NodeId> visited;auto current=node.parent;
        while(current)
        {
            if(*current==key||!visited.insert(*current).second)
                return fail(L"Mind Map parent cycle.");
            current=nodes.at(*current).parent;
        }
        if(node.table.cells.empty()||node.table.cells.size()>kMaximumTableRows)
            return fail(L"Invalid Mind Map table.");
        const auto columns=node.table.cells.front().size();
        if(columns==0||columns>kMaximumTableColumns)return fail(L"Invalid Mind Map table.");
        for(const auto& row:node.table.cells)if(row.size()!=columns)
            return fail(L"Mind Map table rows have inconsistent widths.");
        if(node.image&&!images.contains(*node.image))return fail(L"Missing Mind Map image resource.");
        if(node.contentType==ContentType::Image&&!node.image)
            return fail(L"Image block has no resource.");
        if(node.contentType!=ContentType::Container&&!node.members.empty())
            return fail(L"Only container blocks may contain members.");
        std::set<NodeId> local;
        for(const auto& member:node.members)
        {
            if(member==key||!nodes.contains(member)||!local.insert(member).second)
                return fail(L"Invalid Mind Map container member.");
            if(const auto inserted=membership.emplace(member,key);!inserted.second)
                return fail(L"A node belongs to multiple Mind Map containers.");
        }
    }
    for(const auto& [member,container]:membership)
    {
        std::set<NodeId> visited{member};auto current=container;
        while(true)
        {
            if(!visited.insert(current).second)return fail(L"Mind Map containment cycle.");
            const auto next=membership.find(current);if(next==membership.end())break;
            current=next->second;
        }
    }
    for(const auto& [key,link]:referenceLinks)
        if(!key.IsValid()||key!=link.id||link.source==link.target||
            !nodes.contains(link.source)||!nodes.contains(link.target)||!ValidConnector(link.style))
            return fail(L"Invalid Mind Map reference link.");
    for(const auto& [child,overrides]:parentConnectorOverrides)
    {
        const auto found=nodes.find(child);
        if(found==nodes.end()||!found->second.parent||!ValidConnectorOverrides(overrides))
            return fail(L"Invalid Mind Map parent connector override.");
    }
    for(const auto& [key,image]:images)
        if(!key.IsValid()||key!=image.id||image.name.empty()||image.mediaType.empty()||
            image.width==0||image.height==0||image.width>16384||image.height>16384||
            image.encodedBytes.empty()||image.encodedBytes.size()>kMaximumImageBytes)
            return fail(L"Invalid Mind Map image resource.");
    std::set<PageId> pageIds;
    if(!pageIds.insert(activePageId).second)return fail(L"Duplicate Mind Map page.");
    for(const auto& page:inactivePages)
    {
        if(!page.id.IsValid()||Trim(page.name).empty()||!pageIds.insert(page.id).second)
            return fail(L"Invalid Mind Map page.");
        Document probe;probe.id=page.mapId;probe.nodes=page.nodes;
        probe.referenceLinks=page.referenceLinks;probe.images=page.images;
        probe.nextNodeOrdinal=page.nextNodeOrdinal;probe.nextLinkOrdinal=page.nextLinkOrdinal;
        probe.nextImageOrdinal=page.nextImageOrdinal;probe.viewport=page.viewport;
        probe.layoutMode=page.layoutMode;probe.parentConnector=page.parentConnector;
        probe.showGrid=page.showGrid;probe.parentConnectorOverrides=page.parentConnectorOverrides;
        if(!probe.IsValid())return fail(L"Invalid inactive Mind Map page.");
    }
    if(pageIds.size()!=pageOrder.size())return fail(L"Invalid Mind Map page order.");
    std::set<PageId> ordered(pageOrder.begin(),pageOrder.end());
    if(ordered!=pageIds)return fail(L"Invalid Mind Map page order.");
    return true;
}

std::optional<NodeId> Document::CreateRoot(std::wstring title,Point position)
{
    title=Trim(std::move(title));if(title.empty()||!std::isfinite(position.x)||!std::isfinite(position.y))return std::nullopt;
    NodeId idValue;do{idValue=NodeId{"mindmap.node."+std::to_string(nextNodeOrdinal++)};}while(nodes.contains(idValue));
    Node node;node.id=idValue;node.title=std::move(title);node.position=position;
    nodes.emplace(idValue,std::move(node));return idValue;
}
std::optional<NodeId> Document::CreateChild(const NodeId& parent,std::wstring title)
{
    const auto found=nodes.find(parent);if(found==nodes.end())return std::nullopt;
    Point p=found->second.position;const double gap=80.0;
    switch(layoutMode)
    {
    case LayoutMode::Leftward:p.x-=180.0+gap;break;
    case LayoutMode::Downward:p.y+=found->second.geometry.height+gap;break;
    case LayoutMode::Upward:p.y-=56.0+gap;break;
    default:p.x+=found->second.geometry.width+gap;break;
    }
    const auto result=CreateRoot(std::move(title),p);
    if(result)nodes.at(*result).parent=parent;return result;
}
bool Document::Rename(const NodeId& idValue,std::wstring title)
{auto found=nodes.find(idValue);title=Trim(std::move(title));if(found==nodes.end()||title.empty()||found->second.title==title)return false;found->second.title=std::move(title);if(found->second.sizeMode==NodeSizeMode::AutoFitContent)(void)AutoFitNode(idValue);return true;}
bool Document::Move(const NodeId& idValue,Point delta)
{
    if(!nodes.contains(idValue)||!std::isfinite(delta.x)||!std::isfinite(delta.y)||(delta.x==0&&delta.y==0))return false;
    std::set<NodeId> moved;
    const auto move=[&](auto&& self,const NodeId& id)->void
    {
        if(!moved.insert(id).second)return;auto& node=nodes.at(id);
        node.position.x+=delta.x;node.position.y+=delta.y;
        if(node.contentType==ContentType::Container)for(const auto& member:node.members)self(self,member);
    };
    move(move,idValue);return true;
}
bool Document::SetGeometry(const NodeId& idValue,Point position,Geometry geometry)
{
    auto found=nodes.find(idValue);if(found==nodes.end()||!ValidGeometry(position,geometry))return false;
    if(found->second.position==position&&found->second.geometry==geometry)return false;
    found->second.position=position;found->second.geometry=geometry;
    if(found->second.sizeMode!=NodeSizeMode::Crop)found->second.sizeMode=NodeSizeMode::Manual;
    return true;
}
bool Document::SetShape(const NodeId& idValue,NodeShape shape)
{auto found=nodes.find(idValue);if(found==nodes.end()||found->second.shape==shape)return false;found->second.shape=shape;
    if(found->second.sizeMode==NodeSizeMode::AutoFitContent &&
        (found->second.contentType==ContentType::Table||found->second.contentType==ContentType::Image))
        (void)AutoFitNode(idValue);
    return true;}
bool Document::SetStyle(const NodeId& idValue,NodeStyle style)
{auto found=nodes.find(idValue);if(found==nodes.end()||!ValidStyle(style)||found->second.style==style)return false;found->second.style=style;return true;}
bool Document::SetContentType(const NodeId& idValue,ContentType type)
{
    auto found=nodes.find(idValue);if(found==nodes.end()||found->second.contentType==type)return false;
    if(type==ContentType::Image&&!found->second.image)return false;
    if(type!=ContentType::Container)found->second.members.clear();
    found->second.contentType=type;
    if(found->second.sizeMode==NodeSizeMode::AutoFitContent)(void)AutoFitNode(idValue);
    return true;
}
bool Document::SetCollapsed(const NodeId& idValue,bool collapsed)
{auto found=nodes.find(idValue);if(found==nodes.end()||found->second.collapsed==collapsed)return false;found->second.collapsed=collapsed;return true;}
bool Document::Reparent(const NodeId& idValue,std::optional<NodeId> parent)
{
    auto found=nodes.find(idValue);if(found==nodes.end()||(parent&&!nodes.contains(*parent))||parent==idValue)return false;
    auto current=parent;while(current){if(*current==idValue)return false;current=nodes.at(*current).parent;}
    if(found->second.parent==parent)return false;
    found->second.parent=std::move(parent);
    // Reparenting creates a different structural edge. Do not silently carry
    // styling that belonged to the old parent-child relationship.
    parentConnectorOverrides.erase(idValue);return true;
}
bool Document::DeleteSubtree(const NodeId& idValue)
{
    if(!nodes.contains(idValue))return false;std::set<NodeId> doomed{idValue};
    bool changed=true;while(changed){changed=false;for(const auto& [id,node]:nodes)
        if(node.parent&&doomed.contains(*node.parent)&&doomed.insert(id).second)changed=true;}
    for(auto& [_,node]:nodes)node.members.erase(std::remove_if(node.members.begin(),node.members.end(),
        [&](const NodeId& id){return doomed.contains(id);}),node.members.end());
    for(auto it=referenceLinks.begin();it!=referenceLinks.end();)
        if(doomed.contains(it->second.source)||doomed.contains(it->second.target))it=referenceLinks.erase(it);else++it;
    for(const auto& id:doomed)parentConnectorOverrides.erase(id);
    for(const auto& id:doomed)nodes.erase(id);return true;
}
std::optional<LinkId> Document::AddReferenceLink(const NodeId& source,const NodeId& target)
{
    if(source==target||!nodes.contains(source)||!nodes.contains(target))return std::nullopt;
    for(const auto& [_,link]:referenceLinks)if(link.source==source&&link.target==target)return std::nullopt;
    LinkId idValue;do{idValue=LinkId{"mindmap.link."+std::to_string(nextLinkOrdinal++)};}while(referenceLinks.contains(idValue));
    referenceLinks.emplace(idValue,ReferenceLink{idValue,source,target,parentConnector});return idValue;
}
bool Document::RemoveReferenceLink(const LinkId& link){return referenceLinks.erase(link)>0;}
ConnectorStyle Document::EffectiveParentConnector(const NodeId& child) const
{
    ConnectorStyle result=parentConnector;
    const auto found=parentConnectorOverrides.find(child);
    if(found==parentConnectorOverrides.end())return result;
    const auto& value=found->second;
    if(value.routing)result.routing=*value.routing;
    if(value.sourceAnchor)result.sourceAnchor=*value.sourceAnchor;
    if(value.targetAnchor)result.targetAnchor=*value.targetAnchor;
    if(value.color)result.color=*value.color;
    if(value.width)result.width=*value.width;
    if(value.dash)result.dash=*value.dash;
    if(value.arrowhead)result.arrowhead=*value.arrowhead;
    return result;
}
bool Document::SetParentConnectorOverrides(const NodeId& child,ConnectorStyleOverrides overrides)
{
    const auto node=nodes.find(child);
    if(node==nodes.end()||!node->second.parent||!ValidConnectorOverrides(overrides))return false;
    const auto found=parentConnectorOverrides.find(child);
    if(found!=parentConnectorOverrides.end()&&found->second==overrides)return false;
    parentConnectorOverrides[child]=std::move(overrides);return true;
}
bool Document::ResetParentConnectorOverrides(const NodeId& child)
{return parentConnectorOverrides.erase(child)>0;}
std::vector<NodeId> Document::DuplicateNodes(const std::vector<NodeId>& source,Point offset)
{const Document snapshot=*this;return CopyNodesFrom(snapshot,source,offset);}
std::vector<NodeId> Document::CopyNodesFrom(const Document& sourceDocument,
    const std::vector<NodeId>& source,Point offset)
{
    if(!std::isfinite(offset.x)||!std::isfinite(offset.y))return {};
    std::set<NodeId> unique;for(const auto& id:source)if(sourceDocument.nodes.contains(id))unique.insert(id);
    if(unique.empty())return {};
    std::map<NodeId,NodeId> remap;
    for(const auto& old:unique)
    {
        const auto created=CreateRoot(sourceDocument.nodes.at(old).title,
            {sourceDocument.nodes.at(old).position.x+offset.x,sourceDocument.nodes.at(old).position.y+offset.y});
        if(!created)return {};
        remap.emplace(old,*created);
    }
    for(const auto& [old,idValue]:remap)
    {
        const auto& original=sourceDocument.nodes.at(old);auto copy=original;
        copy.id=idValue;copy.position.x+=offset.x;copy.position.y+=offset.y;
        if(copy.parent)
        {
            const auto mapped=remap.find(*copy.parent);
            if(mapped!=remap.end())copy.parent=mapped->second;
        }
        std::vector<NodeId> members;
        for(const auto& member:copy.members)if(const auto mapped=remap.find(member);mapped!=remap.end())
            members.push_back(mapped->second);
        copy.members=std::move(members);nodes.at(idValue)=std::move(copy);
        if(const auto override=sourceDocument.parentConnectorOverrides.find(old);
            override!=sourceDocument.parentConnectorOverrides.end()&&nodes.at(idValue).parent)
            parentConnectorOverrides[idValue]=override->second;
    }
    for(const auto& [_,link]:sourceDocument.referenceLinks)
    {
        const auto sourceId=remap.find(link.source),targetId=remap.find(link.target);
        if(sourceId==remap.end()||targetId==remap.end())continue;
        const auto created=AddReferenceLink(sourceId->second,targetId->second);
        if(created)referenceLinks.at(*created).style=link.style;
    }
    std::vector<NodeId> result;result.reserve(remap.size());
    for(const auto& [_,idValue]:remap)result.push_back(idValue);return result;
}
std::optional<ImageId> Document::AddImage(EmbeddedImage image)
{
    if(image.encodedBytes.empty()||image.encodedBytes.size()>kMaximumImageBytes||image.width==0||image.height==0)return std::nullopt;
    ImageId idValue;do{idValue=ImageId{"mindmap.image."+std::to_string(nextImageOrdinal++)};}while(images.contains(idValue));
    image.id=idValue;images.emplace(idValue,std::move(image));return idValue;
}
bool Document::BindImage(const NodeId& idValue,std::optional<ImageId> image,bool preserveAspect)
{
    auto found=nodes.find(idValue);if(found==nodes.end()||(image&&!images.contains(*image)))return false;
    if(found->second.image==image&&found->second.preserveImageAspect==preserveAspect)return false;
    found->second.image=image;found->second.preserveImageAspect=preserveAspect;
    if(image){found->second.contentType=ContentType::Image;found->second.lockAspectRatio=preserveAspect;
        if(found->second.sizeMode==NodeSizeMode::AutoFitContent)(void)AutoFitNode(idValue);}return true;
}
bool Document::InsertTableRow(const NodeId& idValue,std::size_t index)
{
    auto found=nodes.find(idValue);if(found==nodes.end()||found->second.table.cells.size()>=kMaximumTableRows||index>found->second.table.cells.size())return false;
    const auto columns=found->second.table.cells.front().size();found->second.table.cells.insert(found->second.table.cells.begin()+index,std::vector<std::wstring>(columns));if(found->second.sizeMode==NodeSizeMode::AutoFitContent)(void)AutoFitNode(idValue);return true;
}
bool Document::DeleteTableRow(const NodeId& idValue,std::size_t index)
{auto found=nodes.find(idValue);if(found==nodes.end()||found->second.table.cells.size()<=1||index>=found->second.table.cells.size())return false;found->second.table.cells.erase(found->second.table.cells.begin()+index);if(found->second.sizeMode==NodeSizeMode::AutoFitContent)(void)AutoFitNode(idValue);return true;}
bool Document::InsertTableColumn(const NodeId& idValue,std::size_t index)
{
    auto found=nodes.find(idValue);if(found==nodes.end()||index>found->second.table.cells.front().size()||found->second.table.cells.front().size()>=kMaximumTableColumns)return false;
    for(auto& row:found->second.table.cells)row.insert(row.begin()+index,L"");if(found->second.sizeMode==NodeSizeMode::AutoFitContent)(void)AutoFitNode(idValue);return true;
}
bool Document::DeleteTableColumn(const NodeId& idValue,std::size_t index)
{
    auto found=nodes.find(idValue);if(found==nodes.end()||found->second.table.cells.front().size()<=1||index>=found->second.table.cells.front().size())return false;
    for(auto& row:found->second.table.cells)row.erase(row.begin()+index);if(found->second.sizeMode==NodeSizeMode::AutoFitContent)(void)AutoFitNode(idValue);return true;
}
bool Document::SetTableCell(const NodeId& idValue,std::size_t row,std::size_t column,std::wstring text)
{
    auto found=nodes.find(idValue);if(found==nodes.end()||row>=found->second.table.cells.size()||column>=found->second.table.cells[row].size()||found->second.table.cells[row][column]==text)return false;
    found->second.table.cells[row][column]=std::move(text);found->second.contentType=ContentType::Table;if(found->second.sizeMode==NodeSizeMode::AutoFitContent)(void)AutoFitNode(idValue);return true;
}
bool Document::SetNodeSizeMode(const NodeId& idValue,NodeSizeMode mode)
{auto found=nodes.find(idValue);if(found==nodes.end()||mode<NodeSizeMode::AutoFitContent||mode>NodeSizeMode::Crop||found->second.sizeMode==mode)return false;found->second.sizeMode=mode;if(mode!=NodeSizeMode::Manual)(void)AutoFitNode(idValue);return true;}
bool Document::SetLockAspectRatio(const NodeId& idValue,bool locked)
{auto found=nodes.find(idValue);if(found==nodes.end()||found->second.lockAspectRatio==locked)return false;found->second.lockAspectRatio=locked;return true;}
double Document::ContentScale(NodeShape shape) noexcept
{
    if(shape==NodeShape::Diamond)return 0.5;
    if(shape==NodeShape::Ellipse||shape==NodeShape::Capsule)return std::sqrt(0.5);
    return 1.0;
}
bool Document::AutoFitNode(const NodeId& idValue)
{
    auto found=nodes.find(idValue);if(found==nodes.end()||found->second.sizeMode==NodeSizeMode::Manual||
       found->second.sizeMode==NodeSizeMode::Crop)return false;
    const EmbeddedImage* image=nullptr;if(found->second.image)
    {const auto resource=images.find(*found->second.image);if(resource!=images.end())image=&resource->second;}
    Geometry next=ContentGeometry(found->second,image);
    auto& node=found->second;
    if(node.contentType==ContentType::Table||node.contentType==ContentType::Image){
        double scale=ContentScale(node.shape);
        next.width=(std::min)(Geometry::kMaximumWidth,next.width/scale);
        next.height=(std::min)(Geometry::kMaximumHeight,next.height/scale);
    }
    if(found->second.sizeMode==NodeSizeMode::Minimum)
    {next.width=(std::max)(found->second.geometry.width,next.width);next.height=(std::max)(found->second.geometry.height,next.height);}
    if(next==found->second.geometry)return false;found->second.geometry=next;return true;
}
bool Document::SetContainerMembers(const NodeId& container,std::vector<NodeId> members)
{
    auto found=nodes.find(container);if(found==nodes.end())return false;
    const auto before=found->second;found->second.contentType=ContentType::Container;
    std::sort(members.begin(),members.end());members.erase(std::unique(members.begin(),members.end()),members.end());
    found->second.members=std::move(members);if(!IsValid()){found->second=before;return false;}return found->second!=before;
}
bool Document::RemoveFromContainer(const NodeId& container,const NodeId& member)
{auto found=nodes.find(container);if(found==nodes.end())return false;const auto old=found->second.members.size();std::erase(found->second.members,member);return found->second.members.size()!=old;}
std::vector<NodeId> Document::Children(const NodeId& parent) const
{std::vector<NodeId> result;for(const auto& [id,node]:nodes)if(node.parent==parent)result.push_back(id);return result;}
bool Document::IsVisible(const NodeId& idValue) const
{
    auto found=nodes.find(idValue);if(found==nodes.end())return false;auto parent=found->second.parent;
    while(parent){const auto& ancestor=nodes.at(*parent);if(ancestor.collapsed)return false;parent=ancestor.parent;}
    for(const auto& [containerId,container]:nodes)
        if(container.contentType==ContentType::Container&&container.collapsed&&containerId!=idValue&&
            std::find(container.members.begin(),container.members.end(),idValue)!=container.members.end())return false;
    return true;
}
bool Document::HitTest(const NodeId& idValue,Point p) const
{
    const auto found=nodes.find(idValue);if(found==nodes.end())return false;const auto& n=found->second;
    const double x=p.x-n.position.x,y=p.y-n.position.y,w=n.geometry.width,h=n.geometry.height;
    if(x<0||y<0||x>w||y>h)return false;
    const double nx=(x-w/2)/(w/2),ny=(y-h/2)/(h/2);
    switch(n.shape)
    {
    case NodeShape::Diamond:return std::abs(nx)+std::abs(ny)<=1.0;
    case NodeShape::Ellipse:return nx*nx+ny*ny<=1.0;
    case NodeShape::Capsule:
    {const double r=h/2;if(w<=h)return nx*nx+ny*ny<=1.0;
     if(x>=r&&x<=w-r)return true;const double cx=x<r?r:w-r,dx=x-cx,dy=y-r;return dx*dx+dy*dy<=r*r;}
    default:return true;
    }
}
Point Document::ConnectionAnchor(const NodeId& idValue,Point toward,ConnectorAnchor anchor) const
{
    const auto& n=nodes.at(idValue);const double w=n.geometry.width,h=n.geometry.height;
    const Point center{n.position.x+w/2,n.position.y+h/2};
    if(anchor==ConnectorAnchor::Top)return {center.x,n.position.y};
    if(anchor==ConnectorAnchor::Bottom)return {center.x,n.position.y+h};
    if(anchor==ConnectorAnchor::Left)return {n.position.x,center.y};
    if(anchor==ConnectorAnchor::Right)return {n.position.x+w,center.y};
    double dx=toward.x-center.x,dy=toward.y-center.y;if(dx==0&&dy==0)return center;
    if(n.shape==NodeShape::Ellipse||n.shape==NodeShape::Capsule)
    {const double scale=1.0/std::sqrt(dx*dx/(w*w/4)+dy*dy/(h*h/4));return {center.x+dx*scale,center.y+dy*scale};}
    if(n.shape==NodeShape::Diamond)
    {const double scale=1.0/(std::abs(dx)/(w/2)+std::abs(dy)/(h/2));return {center.x+dx*scale,center.y+dy*scale};}
    const double scale=std::min((w/2)/std::max(1e-9,std::abs(dx)),(h/2)/std::max(1e-9,std::abs(dy)));
    return {center.x+dx*scale,center.y+dy*scale};
}

void Document::ApplyTreeLayout(std::optional<NodeId> branch,double horizontalSpacing,double verticalSpacing)
{
    if(layoutMode==LayoutMode::Freeform||!std::isfinite(horizontalSpacing)||horizontalSpacing<=0||!std::isfinite(verticalSpacing)||verticalSpacing<=0)return;
    std::vector<NodeId> roots;
    if(branch&&nodes.contains(*branch))roots.push_back(*branch);
    else for(const auto& [id,node]:nodes)if(!node.parent)roots.push_back(id);
    if(layoutMode==LayoutMode::Radial)
    {
        for(std::size_t rootIndex=0;rootIndex<roots.size();++rootIndex)
        {
            const auto origin=nodes.at(roots[rootIndex]).position;std::vector<std::vector<NodeId>> levels{{roots[rootIndex]}};
            for(std::size_t depth=0;depth<levels.size();++depth)
            {std::vector<NodeId> next;for(const auto& id:levels[depth]){auto children=Children(id);next.insert(next.end(),children.begin(),children.end());}if(!next.empty())levels.push_back(std::move(next));}
            for(std::size_t depth=1;depth<levels.size();++depth)
                for(std::size_t i=0;i<levels[depth].size();++i)
                {const double angle=2*std::numbers::pi*i/levels[depth].size();const double radius=depth*(220.0+horizontalSpacing);
                 nodes.at(levels[depth][i]).position={origin.x+std::cos(angle)*radius,origin.y+std::sin(angle)*radius};}
        }
        return;
    }
    const auto horizontal=[&](const NodeId& root,bool right,double& cursor)
    {
        const double rootX=nodes.at(root).position.x;
        const auto place=[&](auto&& self,const NodeId& id,double x)->double
        {
            auto& node=nodes.at(id);auto children=Children(id);double center;
            if(children.empty()){center=cursor+node.geometry.height/2;cursor+=node.geometry.height+verticalSpacing;}
            else{double first=0,last=0;for(std::size_t i=0;i<children.size();++i)
                {auto& child=nodes.at(children[i]);const double childX=right?x+node.geometry.width+horizontalSpacing:x-horizontalSpacing-child.geometry.width;
                 const double childCenter=self(self,children[i],childX);if(i==0)first=childCenter;last=childCenter;}center=(first+last)/2;}
            node.position={x,center-node.geometry.height/2};return center;
        };
        (void)rootX;place(place,root,nodes.at(root).position.x);
    };
    if(layoutMode==LayoutMode::Bilateral)
    {
        for(const auto& root:roots)
        {
            auto children=Children(root);double rightCursor=nodes.at(root).position.y,leftCursor=rightCursor;
            for(std::size_t i=0;i<children.size();++i)
            {auto& child=nodes.at(children[i]);const bool right=i%2==0;
             child.position.x=right?nodes.at(root).position.x+nodes.at(root).geometry.width+horizontalSpacing:
                 nodes.at(root).position.x-horizontalSpacing-child.geometry.width;
             double& cursor=right?rightCursor:leftCursor;horizontal(children[i],right,cursor);}
        }
        return;
    }
    if(layoutMode==LayoutMode::Rightward||layoutMode==LayoutMode::Leftward)
    {double cursor=branch?nodes.at(*branch).position.y:0.0;for(const auto& root:roots)horizontal(root,layoutMode==LayoutMode::Rightward,cursor);return;}
    // Vertical layouts reuse a size-aware recursive pass with X as the packing axis.
    double cursor=branch?nodes.at(*branch).position.x:0.0;const bool down=layoutMode==LayoutMode::Downward;
    const auto place=[&](auto&& self,const NodeId& id,double y)->double
    {
        auto& node=nodes.at(id);auto children=Children(id);double center;
        if(children.empty()){center=cursor+node.geometry.width/2;cursor+=node.geometry.width+verticalSpacing;}
        else{double first=0,last=0;for(std::size_t i=0;i<children.size();++i)
            {auto& child=nodes.at(children[i]);const double childY=down?y+node.geometry.height+horizontalSpacing:y-horizontalSpacing-child.geometry.height;
             const double childCenter=self(self,children[i],childY);if(i==0)first=childCenter;last=childCenter;}center=(first+last)/2;}
        node.position={center-node.geometry.width/2,y};return center;
    };
    for(const auto& root:roots)place(place,root,nodes.at(root).position.y);
}

bool Document::FitToContent(double width,double height,double padding) noexcept
{
    if(nodes.empty()||width<=padding*2||height<=padding*2)return false;
    bool first=true;double minX=0,maxX=0,minY=0,maxY=0;
    for(const auto& [_,node]:nodes)if(IsVisible(node.id))
    {const double right=node.position.x+node.geometry.width,bottom=node.position.y+node.geometry.height;
     if(first){minX=node.position.x;maxX=right;minY=node.position.y;maxY=bottom;first=false;}
     else{minX=std::min(minX,node.position.x);maxX=std::max(maxX,right);minY=std::min(minY,node.position.y);maxY=std::max(maxY,bottom);}}
    if(first)return false;const double zoom=std::min((width-2*padding)/std::max(1.0,maxX-minX),(height-2*padding)/std::max(1.0,maxY-minY));
    viewport.SetView({padding-minX*zoom,padding-minY*zoom},zoom);return true;
}

std::vector<PageId> Document::Pages() const{return pageOrder;}
std::wstring Document::PageName(const PageId& page) const
{if(page==activePageId)return activePageName;for(const auto& item:inactivePages)if(item.id==page)return item.name;return {};}
namespace
{
StoredPage CapturePage(const Document& d)
{StoredPage p;p.id=d.activePageId;p.name=d.activePageName;p.mapId=d.id;p.nodes=d.nodes;
 p.referenceLinks=d.referenceLinks;p.images=d.images;p.nextNodeOrdinal=d.nextNodeOrdinal;
 p.nextLinkOrdinal=d.nextLinkOrdinal;p.nextImageOrdinal=d.nextImageOrdinal;p.viewport=d.viewport;
 p.layoutMode=d.layoutMode;p.parentConnector=d.parentConnector;p.showGrid=d.showGrid;
 p.parentConnectorOverrides=d.parentConnectorOverrides;return p;}
void RestorePage(Document& d,StoredPage p)
{d.activePageId=p.id;d.activePageName=std::move(p.name);d.id=p.mapId;d.nodes=std::move(p.nodes);
 d.referenceLinks=std::move(p.referenceLinks);d.images=std::move(p.images);
 d.nextNodeOrdinal=p.nextNodeOrdinal;d.nextLinkOrdinal=p.nextLinkOrdinal;
 d.nextImageOrdinal=p.nextImageOrdinal;d.viewport=p.viewport;d.layoutMode=p.layoutMode;
 d.parentConnector=p.parentConnector;d.showGrid=p.showGrid;
 d.parentConnectorOverrides=std::move(p.parentConnectorOverrides);}
}
std::optional<PageId> Document::AddPage(std::wstring name)
{
    name=Trim(std::move(name));if(name.empty()||pageOrder.size()>=kMaximumPages)return std::nullopt;
    PageId page;do{page=PageId{"mindmap.page."+std::to_string(nextPageOrdinal++)};}
    while(std::find(pageOrder.begin(),pageOrder.end(),page)!=pageOrder.end());
    StoredPage created;created.id=page;created.name=std::move(name);
    created.mapId=MapId{"mindmap.map."+page.Value()};inactivePages.push_back(std::move(created));
    pageOrder.push_back(page);return page;
}
std::optional<PageId> Document::DuplicatePage(const PageId& source,std::wstring name)
{
    if(pageOrder.size()>=kMaximumPages)return std::nullopt;StoredPage copy;
    if(source==activePageId)copy=CapturePage(*this);else
    {const auto found=std::find_if(inactivePages.begin(),inactivePages.end(),[&](const auto& p){return p.id==source;});if(found==inactivePages.end())return std::nullopt;copy=*found;}
    const auto page=AddPage(std::move(name));if(!page)return std::nullopt;
    auto& target=*std::find_if(inactivePages.begin(),inactivePages.end(),[&](const auto& p){return p.id==*page;});
    const auto idValue=target.id;const auto pageName=target.name;target=std::move(copy);
    target.id=idValue;target.name=pageName;target.mapId=MapId{"mindmap.map."+idValue.Value()};return page;
}
bool Document::RenamePage(const PageId& page,std::wstring name)
{name=Trim(std::move(name));if(name.empty())return false;if(page==activePageId){if(activePageName==name)return false;activePageName=std::move(name);return true;}for(auto& item:inactivePages)if(item.id==page){if(item.name==name)return false;item.name=std::move(name);return true;}return false;}
bool Document::DeletePage(const PageId& page)
{
    if(pageOrder.size()<=1)return false;if(page==activePageId)
    {const auto replacement=*std::find_if(pageOrder.begin(),pageOrder.end(),[&](const auto& idValue){return idValue!=page;});if(!SwitchPage(replacement))return false;}
    std::erase_if(inactivePages,[&](const auto& item){return item.id==page;});
    std::erase(pageOrder,page);return true;
}
bool Document::MovePage(const PageId& page,std::size_t index)
{const auto found=std::find(pageOrder.begin(),pageOrder.end(),page);if(found==pageOrder.end()||index>=pageOrder.size())return false;const auto old=static_cast<std::size_t>(found-pageOrder.begin());if(old==index)return false;pageOrder.erase(found);pageOrder.insert(pageOrder.begin()+index,page);return true;}
bool Document::SwitchPage(const PageId& page)
{
    if(page==activePageId)return false;const auto found=std::find_if(inactivePages.begin(),inactivePages.end(),[&](const auto& item){return item.id==page;});if(found==inactivePages.end())return false;
    StoredPage previous=CapturePage(*this),next=std::move(*found);*found=std::move(previous);RestorePage(*this,std::move(next));return true;
}
}
