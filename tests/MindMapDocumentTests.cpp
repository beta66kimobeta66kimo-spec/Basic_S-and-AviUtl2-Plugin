#include "MindMap/MindMapDocument.h"
#include "MindMap/FillContrast.h"
#include "Application/EditorApplicationServices.h"
#include "Application/ProjectSerializer.h"
#include "Application/PersistentValueRecords.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>

// Keep setup expressions and verification active in optimized test builds.
// This suite historically uses assertion expressions for both operations;
// allowing NDEBUG to erase them leaves later stable-ID lookups invalid.
#undef assert
#define assert(expression) do { if(!(expression)) { \
    std::cerr<<"Assertion failed: " #expression " at "<<__FILE__<<':'<<__LINE__<<'\n'; \
    std::abort(); } } while(false)

int main()
{
    MindMap::Document document;
    auto root=document.CreateRoot(L"Root");assert(root);
    assert(!document.Rename(*root,L"Root"));
    auto first=document.CreateChild(*root,L"First");
    auto second=document.CreateChild(*root,L"Second");assert(first&&second);
    auto sibling=document.CreateChild(*root,L"Sibling");assert(sibling);
    assert(document.nodes.at(*sibling).parent==root);
    auto leaf=document.CreateChild(*first,L"Leaf");assert(leaf);
    assert(!document.Reparent(*root,*leaf));
    assert(document.IsValid());
    MindMap::ConnectorStyleOverrides firstOverride;
    firstOverride.routing=MindMap::ConnectionRouting::Straight;
    firstOverride.color=0x00123456u;
    assert(document.SetParentConnectorOverrides(*first,firstOverride));
    assert(document.EffectiveParentConnector(*first).routing==MindMap::ConnectionRouting::Straight);
    assert(document.EffectiveParentConnector(*second).routing==document.parentConnector.routing);
    document.parentConnector.routing=MindMap::ConnectionRouting::Orthogonal;
    document.parentConnector.width=4.0;
    assert(document.EffectiveParentConnector(*first).routing==MindMap::ConnectionRouting::Straight);
    assert(document.EffectiveParentConnector(*first).width==4.0);
    assert(document.EffectiveParentConnector(*second).routing==MindMap::ConnectionRouting::Orthogonal);
    assert(document.ResetParentConnectorOverrides(*first));
    assert(document.EffectiveParentConnector(*first)==document.parentConnector);
    MindMap::ConnectorStyleOverrides siblingOverride;
    siblingOverride.dash=MindMap::LineDash::Dot;
    siblingOverride.arrowhead=true;
    assert(document.SetParentConnectorOverrides(*sibling,siblingOverride));
    document.ApplyTreeLayout();const auto layout=document;
    document.ApplyTreeLayout();assert(document==layout);
    assert(document.SetCollapsed(*first,true)&&!document.IsVisible(*leaf));
    assert(document.SetCollapsed(*first,false)&&document.IsVisible(*leaf));
    const auto link=document.AddReferenceLink(*first,*second);assert(link);
    document.referenceLinks.at(*link).style.routing=MindMap::ConnectionRouting::Orthogonal;
    document.referenceLinks.at(*link).style.arrowhead=true;
    assert(document.SetGeometry(*second,{320.0,120.0},{240.0,96.0}));
    assert(document.SetShape(*second,MindMap::NodeShape::Ellipse));
    auto style=document.nodes.at(*second).style;style.fillColor=0x00112233u;
    style.fontSize=18.0;assert(document.SetStyle(*second,style));
    assert(document.HitTest(*second,{440.0,168.0}));
    assert(!document.HitTest(*second,{320.0,120.0}));
    const auto rightAnchor=document.ConnectionAnchor(*second,{1000.0,168.0});
    assert(std::abs(rightAnchor.x-560.0)<1e-9);
    assert(document.SetContentType(*first,MindMap::ContentType::Table));
    assert(document.InsertTableRow(*first,1));
    assert(document.SetTableCell(*first,1,0,L"Group A"));
    assert(document.InsertTableColumn(*first,2));
    assert(document.SetTableCell(*first,0,2,L"Mean"));
    MindMap::EmbeddedImage image;image.name=L"figure.png";image.mediaType=L"image/png";
    image.width=2;image.height=2;image.encodedBytes={1,2,3,4};
    const auto imageId=document.AddImage(std::move(image));assert(imageId);
    assert(document.BindImage(*second,*imageId));
    const auto container=document.CreateRoot(L"Container",{20.0,300.0});assert(container);
    assert(document.SetContentType(*container,MindMap::ContentType::Container));
    assert(document.SetContainerMembers(*container,{*second}));
    assert(!document.SetContainerMembers(*second,{*container}));
    const auto containedBefore=document.nodes.at(*second).position;
    assert(document.Move(*container,{15.0,20.0}));
    assert((document.nodes.at(*second).position==MindMap::Point{containedBefore.x+15.0,containedBefore.y+20.0}));
    const auto mediaDocument=document;
    const auto before=document.nodes.size();assert(document.DeleteSubtree(*first));
    assert(document.nodes.size()+2==before&&document.referenceLinks.empty());
    const auto world=MindMap::Point{17,-4};
    document.viewport.SetView({30,40},1.5);
    const auto round=document.viewport.ScreenToWorld(document.viewport.WorldToScreen(world));
    assert(std::abs(round.x-world.x)<1e-9&&std::abs(round.y-world.y)<1e-9);

    MindMap::Document layoutDocument;const auto layoutRoot=layoutDocument.CreateRoot(L"Layout");
    const auto layoutA=layoutDocument.CreateChild(*layoutRoot,L"A");
    const auto layoutB=layoutDocument.CreateChild(*layoutRoot,L"B");assert(layoutA&&layoutB);
    for(const auto mode:{MindMap::LayoutMode::Rightward,MindMap::LayoutMode::Leftward,
        MindMap::LayoutMode::Downward,MindMap::LayoutMode::Upward,
        MindMap::LayoutMode::Bilateral,MindMap::LayoutMode::Radial})
    {
        layoutDocument.layoutMode=mode;layoutDocument.ApplyTreeLayout();const auto once=layoutDocument;
        layoutDocument.ApplyTreeLayout();assert(layoutDocument==once&&layoutDocument.IsValid());
        assert(layoutDocument.nodes.at(*layoutA).position!=layoutDocument.nodes.at(*layoutB).position);
    }
    layoutDocument.layoutMode=MindMap::LayoutMode::Freeform;
    const auto freeform=layoutDocument;layoutDocument.ApplyTreeLayout();assert(layoutDocument==freeform);

    MindMap::Document copyDocument;const auto copyRoot=copyDocument.CreateRoot(L"Copy root");
    const auto copyChild=copyDocument.CreateChild(*copyRoot,L"Copy child");assert(copyChild);
    MindMap::ConnectorStyleOverrides copyOverride;copyOverride.routing=MindMap::ConnectionRouting::Straight;
    assert(copyDocument.SetParentConnectorOverrides(*copyChild,copyOverride));
    const auto copied=copyDocument.DuplicateNodes({*copyRoot,*copyChild});assert(copied.size()==2);
    assert(copied[0]!=*copyRoot&&copied[1]!=*copyChild);
    const auto copiedChild=std::find_if(copied.begin(),copied.end(),[&](const auto& id)
        {return copyDocument.nodes.at(id).parent.has_value();});
    assert(copiedChild!=copied.end()&&copyDocument.parentConnectorOverrides.contains(*copiedChild));
    assert(copyDocument.IsValid());

    Application::EditorStateSession editor;
    Application::WorkflowDocumentController workflow{Workflow::WorkflowId{"mindmap.test"}};
    Application::LiveDocumentController live{editor,workflow};
    const auto workflowBefore=live.Capture().workflow;
    assert(live.BeginTransaction("Create Mind Map").Succeeded());
    assert(live.PrepareTransaction([&](auto& snapshot,std::wstring&)
        {snapshot.mindMap=document;return true;}).Succeeded());
    assert(live.CommitTransaction().Succeeded()&&live.Capture().mindMap);
    const auto workflowAfter=live.Capture().workflow;
    assert(workflowAfter.workflowId==workflowBefore.workflowId);
    assert(workflowAfter.nodes.size()==workflowBefore.nodes.size());
    assert(workflowAfter.connections.size()==workflowBefore.connections.size());
    assert(live.BeginTransaction("Crop image and table").Succeeded());
    assert(live.PrepareTransaction([&](auto& snapshot,std::wstring&){
        snapshot.mindMap=mediaDocument;
        return snapshot.mindMap->SetNodeSizeMode(*first,MindMap::NodeSizeMode::Crop)&&
            snapshot.mindMap->SetNodeSizeMode(*second,MindMap::NodeSizeMode::Crop);
    }).Succeeded());
    assert(live.CommitTransaction().Succeeded());
    assert(live.Undo()&&live.Capture().mindMap==document);
    assert(live.Redo());
    const auto saved=live.Capture();
    assert(live.BeginTransaction("Clear Mind Map").Succeeded());
    assert(live.PrepareTransaction([](auto& snapshot,std::wstring&)
        {snapshot.mindMap.reset();return true;}).Succeeded());
    assert(live.CommitTransaction().Succeeded()&&!live.Capture().mindMap);
    assert(live.Undo()&&live.Capture().mindMap==saved.mindMap);
    assert(live.Redo()&&!live.Capture().mindMap);

    std::vector<std::byte> bytes,oldBytes;
    Application::BasicSProjectRecord record;
    assert(Application::CapturePersistentProjectRecord(saved,record).IsSuccess());
    assert(record.mindMap==saved.mindMap);
    Application::BasicSDocumentSnapshot rebuilt;
    assert(Application::BuildDocumentSnapshot(record,rebuilt).IsSuccess());
    assert(rebuilt.mindMap==saved.mindMap);
    assert(Application::ProjectSerializer::Encode(saved,bytes).IsSuccess());
    assert(!Application::ProjectSerializer::EncodeCompatible(saved,
        Application::ProjectSerializer::kMindMapAdvancedSchemaVersion,oldBytes).IsSuccess());
    auto schema22Snapshot=saved;schema22Snapshot.mindMap->parentConnectorOverrides.clear();
    for(auto& [_,node]:schema22Snapshot.mindMap->nodes)
    {node.sizeMode=MindMap::NodeSizeMode::Manual;node.lockAspectRatio=false;}
    assert(Application::ProjectSerializer::EncodeCompatible(schema22Snapshot,
        Application::ProjectSerializer::kMindMapAdvancedSchemaVersion,oldBytes).IsSuccess());
    Application::BasicSDocumentSnapshot schema22Decoded;
    assert(Application::ProjectSerializer::Decode(oldBytes,schema22Decoded).IsSuccess());
    assert(schema22Decoded.mindMap&&schema22Decoded.mindMap->parentConnectorOverrides.empty());
    oldBytes.clear();
    assert(!Application::ProjectSerializer::EncodeCompatible(saved,20,oldBytes).IsSuccess());
    Application::BasicSDocumentSnapshot decoded;
    assert(Application::ProjectSerializer::Decode(bytes,decoded).IsSuccess());
    assert(decoded.mindMap&&saved.mindMap);
    assert(decoded.mindMap->parentConnectorOverrides==saved.mindMap->parentConnectorOverrides);
    assert(decoded.mindMap->nodes==saved.mindMap->nodes);
    assert(decoded.mindMap->referenceLinks==saved.mindMap->referenceLinks);
    assert(decoded.mindMap->images==saved.mindMap->images);
    assert(decoded.mindMap->viewport==saved.mindMap->viewport);
    assert(decoded.mindMap==saved.mindMap);
    auto legacyMap=saved;legacyMap.mindMap=MindMap::Document{};
    const auto legacyRoot=legacyMap.mindMap->CreateRoot(L"Legacy");assert(legacyRoot);
    legacyMap.mindMap->nodes.at(*legacyRoot).sizeMode=MindMap::NodeSizeMode::Manual;
    std::vector<std::byte> schema21;
    assert(Application::ProjectSerializer::EncodeCompatible(legacyMap,
        Application::ProjectSerializer::kMindMapSchemaVersion,schema21).IsSuccess());
    Application::BasicSDocumentSnapshot migrated;
    assert(Application::ProjectSerializer::Decode(schema21,migrated).IsSuccess());
    assert(migrated.mindMap&&migrated.mindMap->version==MindMap::Document::kVersion&&
        migrated.mindMap->nodes.at(*legacyRoot).geometry==MindMap::Geometry{});
    assert(!Application::ProjectSerializer::EncodeCompatible(saved,
        Application::ProjectSerializer::kMindMapSchemaVersion,schema21).IsSuccess());
    auto invalidEnum=saved;invalidEnum.mindMap->nodes.begin()->second.shape=
        static_cast<MindMap::NodeShape>(255);
    assert(!invalidEnum.mindMap->IsValid());
    auto truncated=bytes;truncated.pop_back();const auto decodedBefore=decoded;
    assert(!Application::ProjectSerializer::Decode(truncated,decoded).IsSuccess());
    assert(decoded.mindMap==decodedBefore.mindMap);
    auto invalid=saved;
    invalid.mindMap->nodes.at(*second).parent=*second;
    Application::BasicSProjectRecord invalidRecord;
    assert(!Application::CapturePersistentProjectRecord(invalid,invalidRecord).IsSuccess());

    // Content sizing is canonical once per edit; presentation animation never
    // writes intermediate geometry into the document.
    MindMap::Document sizing;const auto sized=sizing.CreateRoot(L"A");assert(sized);
    const auto narrow=sizing.nodes.at(*sized).geometry;
    assert(sizing.Rename(*sized,L"A substantially longer research topic"));
    assert(sizing.nodes.at(*sized).geometry.width>narrow.width);
    assert(sizing.SetContentType(*sized,MindMap::ContentType::Table));
    const auto tableHeight=sizing.nodes.at(*sized).geometry.height;
    assert(sizing.InsertTableRow(*sized,2));
    assert(sizing.nodes.at(*sized).geometry.height>tableHeight);
    assert(sizing.SetNodeSizeMode(*sized,MindMap::NodeSizeMode::Manual));
    const auto manual=sizing.nodes.at(*sized).geometry;
    assert(sizing.SetTableCell(*sized,0,0,L"A very long header that must not resize manual nodes"));
    assert(sizing.nodes.at(*sized).geometry==manual);

    for(auto shape:{MindMap::NodeShape::Rectangle,MindMap::NodeShape::RoundedRectangle,
        MindMap::NodeShape::Diamond,MindMap::NodeShape::Ellipse,MindMap::NodeShape::Capsule,
        MindMap::NodeShape::PlainText}){
        auto copy=mediaDocument;
        for(auto id:{*first,*second}){
            (void)copy.SetShape(id,shape);
            assert(copy.SetNodeSizeMode(id,MindMap::NodeSizeMode::Crop));
            auto& item=copy.nodes.at(id);
            assert(copy.SetGeometry(id,item.position,{100,80}));
            assert(!copy.AutoFitNode(id)&&item.sizeMode==MindMap::NodeSizeMode::Crop);
            assert(copy.SetNodeSizeMode(id,MindMap::NodeSizeMode::AutoFitContent));
            assert(item.image==mediaDocument.nodes.at(id).image&&item.table==mediaDocument.nodes.at(id).table);
            assert(item.geometry.width*MindMap::Document::ContentScale(shape)>=139.99);
        }
        assert(copy.IsValid());
    }

    // Stable page identity, graph isolation, ordering and current v24 codec.
    MindMap::Document pages;const auto pageOneRoot=pages.CreateRoot(L"Page one");assert(pageOneRoot);
    const auto pageTwo=pages.AddPage(L"Research");assert(pageTwo);
    assert(pages.SwitchPage(*pageTwo)&&pages.nodes.empty());
    const auto pageTwoRoot=pages.CreateRoot(L"Page two");assert(pageTwoRoot);
    pages.viewport.SetView({42.0,18.0},1.4);
    const auto pageThree=pages.DuplicatePage(*pageTwo,L"Research copy");assert(pageThree);
    assert(pages.RenamePage(*pageThree,L"Results"));
    assert(pages.MovePage(*pageThree,0));
    assert(pages.SwitchPage(MindMap::PageId{"mindmap.page.1"}));
    assert(pages.nodes.at(*pageOneRoot).title==L"Page one");
    assert(pages.SwitchPage(*pageTwo)&&pages.nodes.at(*pageTwoRoot).title==L"Page two");
    assert(pages.viewport.Zoom()==1.4&&pages.IsValid());
    auto paged=saved;paged.mindMap=pages;std::vector<std::byte> pagedBytes;
    assert(Application::ProjectSerializer::Encode(paged,pagedBytes).IsSuccess());
    Application::BasicSDocumentSnapshot pagedDecoded;
    assert(Application::ProjectSerializer::Decode(pagedBytes,pagedDecoded).IsSuccess());
    assert(pagedDecoded.mindMap==paged.mindMap);
    assert(!Application::ProjectSerializer::EncodeCompatible(paged,
        Application::ProjectSerializer::kMindMapConnectorOverridesSchemaVersion,oldBytes).IsSuccess());
    assert(Application::ProjectSerializer::EncodeCompatible(paged,34,oldBytes).IsSuccess());
    assert(Application::ProjectSerializer::Decode(oldBytes,pagedDecoded).IsSuccess());
    assert(pagedDecoded.mindMap==paged.mindMap);
    MindMap::NodeStyle contrast;
    contrast.fillColor=0;contrast.textColor=0xffffff;
    assert(MindMap::SampledContrast(contrast)==21.);
    contrast.gradient=true;contrast.gradientEnd=0xffffff;
    contrast.textColor=0x777777;
    assert(MindMap::SampledContrast(contrast)==1.);
    auto gradient=saved;
    auto& tint=gradient.mindMap->nodes.at(*second).style;
    tint.gradient=true;tint.gradientEnd=0x00302010;tint.gradientDegrees=317;
    assert(gradient.mindMap->IsValid());
    assert(!Application::ProjectSerializer::EncodeCompatible(gradient,34,oldBytes).IsSuccess());
    assert(Application::ProjectSerializer::Encode(gradient,pagedBytes).IsSuccess());
    assert(Application::ProjectSerializer::Decode(pagedBytes,pagedDecoded).IsSuccess());
    assert(pagedDecoded.mindMap==gradient.mindMap);
    for(unsigned flags=2;flags<8;++flags){
        tint.gradient=(flags&1)!=0;
        tint.transparentStart=(flags&2)!=0;
        tint.transparentEnd=(flags&4)!=0;
        assert(!Application::ProjectSerializer::EncodeCompatible(gradient,34,oldBytes).IsSuccess());
        assert(Application::ProjectSerializer::Encode(gradient,pagedBytes).IsSuccess());
        assert(Application::ProjectSerializer::Decode(pagedBytes,pagedDecoded).IsSuccess());
        assert(pagedDecoded.mindMap==gradient.mindMap);
    }
    tint.gradientDegrees=360;
    assert(!gradient.mindMap->IsValid());
    tint.gradientDegrees=0;tint.gradientEnd=0x1000000;
    assert(!gradient.mindMap->IsValid());
    assert(pages.DeletePage(*pageThree)&&pages.Pages().size()==2&&pages.IsValid());
    std::cout<<"Mind Map document tests passed\n";
}
