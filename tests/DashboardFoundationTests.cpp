#include "Application/DashboardRenderer.h"
#include "VisibleRange.h"
#include "Application/ResearchPageJob.h"
#include "Application/ChartProbe.h"
#include "Application/ProjectSerializer.h"
#include "Application/EditorApplicationServices.h"
#include "ExploratoryChart.h"
#include "EditorStateChartBuilder.h"
#include "Standalone/StandaloneDashboardMenu.h"

#include <iostream>

namespace { int failures=0; void Check(bool v,const char* m){if(!v){++failures;std::cerr<<m<<'\n';}}
DataModel::ResolvedChartPresentation Presentation()
{
    DataModel::ResolvedChartPresentation p; p.status=DataModel::ResolvedChartPresentationStatus::Ready;
    p.categories={ {"r1","","A",{},1.0},{"r2","","B",{},2.0},{"r3","","C",{},3.0} };
    const auto series=[&](std::string id,std::vector<double> values){DataModel::ChartSeriesPresentation s;
        s.stableSeriesIdentity=id;s.sourceColumnId=id;s.displayName=id;
        for(std::size_t i=0;i<values.size();++i)s.alignedValues.push_back({DataModel::ResolvedChartValueStatus::Finite,values[i],i+1,{i+1}});
        return s;};
    p.series={series("central",{2,4,6}),series("lower",{1,3,5}),series("upper",{3,5,7})};return p;
}
DataModel::TypedDataset Dataset(std::string source,double first,double second)
{
    DataModel::TypedDataset d;d.sourceId=source;d.columns={
        {"category","Category",DataModel::DatasetColumnRole::IndependentVariable,
            DataModel::DatasetValueType::Categorical},
        {"value","Value",DataModel::DatasetColumnRole::DependentVariable,
            DataModel::DatasetValueType::Numeric,std::string{"kg"}}};
    d.columns[0].categories={{"a","A"},{"b","B"}};
    d.rows={{1,{DataModel::DatasetCell::Category("a"),
        DataModel::DatasetCell::Finite(first)}},
        {2,{DataModel::DatasetCell::Category("b"),
        DataModel::DatasetCell::Finite(second)}}};return d;
}
DataModel::DatasetChartMapping Mapping()
{DataModel::DatasetChartMapping m;m.mode=DataModel::DatasetChartMappingMode::Explicit;
 m.categoryColumnId="category";m.yColumnId="value";return m;}
}
int main()
{
    const auto& english=Standalone::DashboardMenu::Labels(false);
    const auto& chinese=Standalone::DashboardMenu::Labels(true);
    Check(english.size()==19&&chinese.size()==19&&
        std::wstring_view(english[2])==L"Add current chart"&&
        std::wstring_view(chinese[2])==L"新增目前圖表"&&
        std::wstring_view(chinese[18])==L"停用儀表板",
        "Dashboard menu labels must switch completely with runtime language");
    const auto p=Presentation();
    Check(BuildViolinPresentation(p,KernelDensityBandwidthMode::AutomaticSilverman,0,32).valid,
        "Violin presentation must resolve shared series");
    const auto corr=BuildCorrelationPresentation(p);
    Check(corr.valid&&corr.cells.size()==9&&corr.cells[1].pairedCount==3,
        "correlation presentation must preserve pair counts");
    Check(BuildErrorBarPresentation(p).valid,"explicit error bars must validate");
    EditorState chartState;
    chartState.chartType=static_cast<int>(ChartType::Violin);
    Check(BuildEditorStateChart(chartState,640,360,nullptr,nullptr,&p).IsReady(),
        "Violin must use the shared chart builder");
    chartState.chartType=static_cast<int>(ChartType::CorrelationMatrix);
    Check(BuildEditorStateChart(chartState,640,360,nullptr,nullptr,&p).IsReady(),
        "Correlation Matrix must use the shared chart builder");
    chartState.chartType=static_cast<int>(ChartType::ErrorBar);
    Check(BuildEditorStateChart(chartState,640,360,nullptr,nullptr,&p).IsReady(),
        "Error Bar must use the shared chart builder");
    chartState.chartType=static_cast<int>(ChartType::Residual);
    Check(BuildEditorStateChart(chartState,640,360,nullptr,nullptr,&p).IsReady(),
        "Residual Plot must use the shared chart builder");

    Application::DashboardState dashboard; dashboard.layout=Application::DashboardLayout::OneByTwo;
    dashboard.cards={ {"card.a",0,true,L"A",EditorState{},{}},
        {"card.b",1,true,L"B",EditorState{},{} } };
    const auto layout=Application::ResolveDashboardLayout(dashboard,1000,500);
    Check(layout.size()==2&&layout[0].x<layout[1].x,"1x2 layout must be deterministic");
    Application::DashboardState five;five.layout=
        Application::DashboardLayout::ThreeAboveTwoBelow;
    for(std::uint32_t i=0;i<5;++i)five.cards.push_back({
        "card."+std::to_string(i),i,true,L"",EditorState{},{} });
    const auto fiveLayout=Application::ResolveDashboardLayout(five,1200,700);
    auto research=five;
    research.layout=Application::DashboardLayout::Research;
    for(unsigned i=5;i<50;++i)research.cards.push_back({"card."+std::to_string(i),i,false,L"",EditorState{},{}});
    for(auto& c:research.cards)c.visible=c.slot>=4&&c.slot<8;
    research.cards[4].usesExplicitPlacement=true;
    research.cards[4].placement={10,10,25,30};
    auto visible=Application::ResolveDashboardLayout(research,1000,600,0,0);
    Check(visible.size()==4&&visible[0].width==300&&visible[0].height==150,"Research page and custom grid");
    {
        Application::EditorStateSession editor;
        Application::DatasetRegistry source;
        Application::DatasetConsumerBindings refs;
        Application::DatasetId ref{"research.data"};
        Check(source.Create({ref,L"Test",1,Dataset("research.data",2,3),{}}).Succeeded(),"Board source");
        for(auto& card:research.cards){card.mapping=Mapping();refs.dashboardCards[card.stableId]=ref;}
        Check(editor.CommitDocument(editor.State(),editor.DatasetChart(),research,source,refs).Applied(),"Research board document transaction");
        {
            using namespace Application;
            EditorStateSession s;
            auto data=Dataset("research.data",2,3);
            data.columns[0]={"x","X",DataModel::DatasetColumnRole::IndependentVariable,DataModel::DatasetValueType::Numeric};
            data.rows[0].cells[0]=DataModel::DatasetCell::Finite(1);
            data.rows[1].cells[0]=DataModel::DatasetCell::Finite(2);
            auto ds=source;
            Check(ds.Replace(*ds.Capture(ref),data).Succeeded(),"Pair data");
            auto pairs=research;DatasetConsumerBindings b;
            for(auto& c:pairs.cards){
                c.stableId="pairs."+std::to_string(c.slot);b.dashboardCards[c.stableId]=ref;
                c.mapping.categoryColumnId.clear();c.mapping.xColumnId="x";
            }
            Check(s.CommitDocument(s.State(),s.DatasetChart(),pairs,ds,b).Applied(),"Pair fixture");
            ResearchPageJob first(s,0),cancelled(s,2),old(s,2);
            cancelled.cancel();cancelled.run();Check(!cancelled.publish(s).Applied(),"Cancelled selection");
            first.run();old.run();
            Check(first.publish(s).Applied()&&!old.publish(s).Applied(),"Latest validated page");
            const auto& card=pairs.cards.front();
            const auto pageKey=first.rasterKey(s);
            auto cached=first.find(s,card,ref);
            Check(cached && cached->IsReady(),"Shared validation projection");
            ResearchPageJob next(s,1);next.run();
            Check(next.publish(s).Applied(),"Second validated page");
            next.carry(first);
            ResearchPageJob revisit(s,0);
            // A pointer to the old map is not a durable result contract.
            auto baseline=cached?*cached:DataModel::ResolvedChartPresentation{};
            Check(revisit.reuse(first)&&revisit.publish(s).Applied(),"Validated page revisit");
            Check(pageKey && revisit.rasterKey(s)==pageKey && !next.rasterKey(s),"Only same page raster identity");
            revisit.carry(next);
            data.rows[0].cells[1]=DataModel::DatasetCell::Finite(42);
            Check(ds.Replace(*ds.Capture(ref),data).Succeeded(),"Versioned edit");
            Check(s.CommitDatasetRegistry(ds,b).Applied()&&!first.find(s,card,ref),"Invalidate on edit");
            ResearchPageJob stale(s,1);
            Check(!stale.reuse(next)&&!revisit.find(s,card,ref)&&!revisit.rasterKey(s),"No carry across Dataset edit");
            const auto unchanged=s.Revision();
            ResearchPageJob refresh(s),aborted(s),expired(s);
            aborted.cancel();aborted.run();expired.run();
            Check(!aborted.acceptRefresh(s)&&!refresh.acceptRefresh(s),"No incomplete view");
            refresh.run();
            Check(!refresh.publish(s).Applied()&&refresh.acceptRefresh(s)&&!refresh.acceptRefresh(s)&&
                s.Revision()==unchanged&&refresh.find(s,card,ref)&&*refresh.find(s,card,ref)!=baseline,
                "Updated visible projections have no history entry");
            ResearchPageJob updated(s,0);updated.run();
            Check(updated.publish(s).Applied() && updated.find(s,card,ref) &&
                *updated.find(s,card,ref)!=baseline,"Refresh changed projection");
            Check(s.Undo()&&!updated.find(s,card,ref)&&!refresh.find(s,card,ref)&&!expired.acceptRefresh(s)&&s.Redo(),"No stale history hit");
        }
        for(int cycle=0;cycle<3;++cycle){
            Check(editor.CommitResearchPage("card.49").Applied()&&editor.Dashboard()->cards[49].visible,"Last partial page");
            Check(editor.CommitResearchPage(research.cards[4].stableId).Applied()&&!editor.Dashboard()->cards[49].visible,"Return to checked page");
        }
        Check(editor.Undo()&&editor.Dashboard()->cards[49].visible&&editor.Redo(),"Page history");
        Check(editor.CommitResearchPage("card.49").Applied()&&editor.CommitResearchPage(research.cards[4].stableId).Applied(),"Revalidate after history");
        auto broken=research;
        broken.cards[49].mapping.yColumnId="deleted";
        Check(editor.CommitDocument(editor.State(),editor.DatasetChart(),broken,source,refs).Applied(),"Edit hidden mapping");
        const auto rev=editor.Revision();
        Check(!editor.CommitResearchPage("card.49").Applied()&&!editor.CommitResearchPage("unknown").Applied()&&editor.Revision()==rev,"Never reuse validation across edits");
        Check(editor.Undo(),"Restore valid mapping");
        Application::WorkflowDocumentController flow{Workflow::WorkflowId{"research"}};
        auto snap=Application::CaptureBasicSDocument(editor,flow);
        Application::BasicSDocumentSnapshot restored;
        std::vector<std::byte> bytes;
        Check(Application::ProjectSerializer::EncodeCompatible(snap,26,bytes).IsSuccess() &&
            Application::ProjectSerializer::Decode(bytes,restored).IsSuccess() &&
            restored.datasetBindings.halfLife==Application::HalfLifeBinding{}, "Legacy ICIA defaults");
        auto& model=snap.datasetBindings.halfLife;
        model.period=2;model.unit=L"days";model.labels[0]=L"half";
        model.points.push_back({1.5,35.355339,true,false,model.nextId++});
        Check(!Application::ProjectSerializer::EncodeCompatible(snap,26,bytes).IsSuccess(),"No lossy ICIA downgrade");
        Check(Application::ProjectSerializer::Encode(snap,bytes).IsSuccess() &&
            Application::ProjectSerializer::Decode(bytes,restored).IsSuccess() &&
            restored.datasetBindings.halfLife==model,"ICIA round trip");
        model.points.push_back(model.points.front());
        Check(!Application::ProjectSerializer::Encode(snap,bytes).IsSuccess(),"Duplicate pin rejected");
        model.points.pop_back();
        {
            using namespace Research::ICIA;
            auto normal=Research::ICIA::model(true,0,1);
            QueryRequest request{normal.key,normal.revision,0.24197072451914337,true};
            Check(inspect(normal,request,false).status==QueryStatus::Denied,"No permission");
            auto reply=inspect(normal,request,true);
            Check(reply.status==QueryStatus::Ok&&reply.density,"Density query contract");
            auto roots=reply.hits;
            ++request.revision;
            Check(inspect(normal,request,true).status==QueryStatus::Stale,"Stale contract");
            Check(inspect(normal,{normal.key,1,0,true},true).status==QueryStatus::NoHit,"PDF no finite crossing");
            Check(inspect(normal,{normal.key,1,normal.peak,true},true).hits.size()==1,"PDF tangent");
            Check(roots.size()==2&&std::abs(roots[0].x+1)<1e-12&&std::abs(roots[1].x-1)<1e-12,"Both PDF intersections");
            auto decay=Research::ICIA::model(false,100,1);
            Check(std::abs(decay.query(1.5,false)[0].y-35.35533905932738)<1e-11&&
                std::abs(decay.query(1,true)[0].x-6.643856189774724)<1e-12,"Analytic beyond viewport");
            auto data=*source.Resolve(ref);
            for(auto& row:data.dataset.rows)row.cells[0]=DataModel::DatasetCell::Finite(double(row.stableId));
            Application::ProbeSource key{"dashboard:card.4",ref.value,"category","value","scatter"};
            auto points=samples(key,data,Kind::Discrete);
            {
                Rendering::VisibleRange limits{-2,2,-3,3};
                Rendering::RangeCounts count;
                for(auto [x,y]:std::vector<std::pair<double,double>>{{0,0},{-2,3},{2,-3},{-1e12,1e15},{1e12,-1e15}})
                    count.account(limits,x,y);
                Check(count.total==5&&count.outside==2&&count.lowX==1&&count.highX==1&&
                    count.lowY==1&&count.highY==1,"Unique outside count, inclusive edges and directions");
                double a=-100,b=-100,c=100,d=100;
                Check(limits.clip(a,b,c,d)&&a==-2&&c==2&&std::abs(b+2)<1e-12&&std::abs(d-2)<1e-12,"Crossing segment");
                auto cropped=snap;
                Check(Application::ProjectSerializer::EncodeCompatible(cropped,29,bytes).IsSuccess()&&
                    Application::ProjectSerializer::Decode(bytes,restored).IsSuccess()&&
                    restored.datasetBindings.probes.ranges.empty(),"Legacy viewport defaults");
                cropped.datasetBindings.probes.ranges.push_back({key,1.5,2.5,-3,3});
                Check(!Application::ProjectSerializer::EncodeCompatible(cropped,29,bytes).IsSuccess(),"Refuse lost bounds");
                Check(Application::ProjectSerializer::Encode(cropped,bytes).IsSuccess()&&
                    Application::ProjectSerializer::Decode(bytes,restored).IsSuccess()&&
                    restored.datasetBindings.probes.ranges==cropped.datasetBindings.probes.ranges&&
                    restored.datasets==snap.datasets&&points.query(1,false).at(0).y==2,"Range independent of source and query");
                cropped.datasetBindings.probes.ranges.front().right=1.5;
                Check(!Application::ProjectSerializer::Encode(cropped,bytes).IsSuccess(),"Reject collapsed range");
            }
            Check(points.query(1.5,false).empty(),"Discrete gap");
            auto gap=data;
            gap.dataset.rows[0].cells[0].status=DataModel::DatasetCellStatus::Missing;
            auto subset=samples(key,gap,Kind::Discrete);
            auto excluded=inspect(subset,{key,subset.revision,1,false},true);
            Check(excluded.status==QueryStatus::NoHit&&excluded.excludedPairs==1,"Report pair exclusions");
            bool refused=false;
            try{(void)samples(key,gap,Kind::Linear);}catch(const std::invalid_argument&){refused=true;}
            Check(refused,"Never bridge missing points");
            Check(samples(key,data,Kind::Linear).query(1.5,false).at(0).y==2.5,"Linear");
            auto step=samples(key,data,Kind::Step);
            Check(step.query(1.5,false).at(0).y==2&&step.query(2,true).at(0).throughX==2&&step.query(3,false).empty(),"Step support");
            Application::LiveDocumentController live(editor,flow);
            Application::ChartProbe pin{decay.key,1,0,1.5,35.35533905932738,L"fixed"};
            auto epoch=live.Revision();
            Check(edit(live,epoch,decay,Action::Add,pin,false).status==Status::Denied,"Denied");
            auto saved=edit(live,epoch,decay,Action::Add,pin,true);
            Check(saved.status==Status::Applied,"Document pin");
            Check(edit(live,epoch,decay,Action::Add,pin,true).status==Status::Stale,"Stale");
            pin.id=saved.id;pin.anchor="ratio";pin.y=.5;
            Check(edit(live,live.Revision(),decay,Action::Change,pin,true).status==Status::Applied,"Dynamic condition");
            Check(Research::ICIA::model(false,100,2).locate(pin).at(0).x==2,"Live ratio");
            Check(edit(live,live.Revision(),decay,Action::Lock,pin,true).status==Status::Applied&&
                edit(live,live.Revision(),decay,Action::Remove,pin,true).status==Status::Locked&&
                edit(live,live.Revision(),decay,Action::Lock,pin,true).status==Status::Applied,"Lock enforced");
            Application::ChartProbe pdfMark{normal.key,normal.revision,0,0,request.coordinate,L"PDF"};
            pdfMark.anchor="y";
            Check(edit(live,live.Revision(),normal,Action::Add,pdfMark,true).status==Status::Applied,"Pin both PDF roots");
            auto document=live.Capture();
            Check(!Application::ProjectSerializer::EncodeCompatible(document,27,bytes).IsSuccess(),"No pin loss");
            Check(Application::ProjectSerializer::Encode(document,bytes).IsSuccess()&&
                Application::ProjectSerializer::Decode(bytes,restored).IsSuccess()&&
                restored.datasetBindings.probes==document.datasetBindings.probes,"Probe round trip");
            Check(normal.locate(restored.datasetBindings.probes.items.back()).size()==2,"PDF markers restored");
            Check(live.Undo(),"Undo density pin");
            Check(edit(live,live.Revision(),decay,Action::Remove,pin,true).status==Status::Applied&&
                live.Undo()&&live.Capture().datasetBindings.probes.items.size()==1&&live.Redo(),"Remove and history");
            Check(Application::ProjectSerializer::EncodeCompatible(snap,27,bytes).IsSuccess()&&
                Application::ProjectSerializer::Decode(bytes,restored).IsSuccess()&&
                restored.datasetBindings.probes.items.empty(),"Read 27");
        }
        {
            Application::EditorStateSession store;
            Application::WorkflowDocumentController graph{Workflow::WorkflowId{"probe"}};
            Application::LiveDocumentController live(store,graph);
            auto change=[&](bool remove){
                return live.BeginTransaction("test source").Succeeded()&&live.PrepareTransaction(
                    [&](auto& doc,std::wstring&){
                        if(remove){doc.dashboard.reset();doc.datasetBindings.dashboardCards.clear();return true;}
                        auto d=Dataset("research.data",2,3);
                        d.columns[0].categories.clear();d.columns[0].valueType=DataModel::DatasetValueType::Numeric;
                        for(auto& row:d.rows)row.cells[0]=DataModel::DatasetCell::Finite(double(row.stableId));
                        if(!doc.datasets.Resolve(ref)&&!doc.datasets.Create({ref,L"Test",1,d,{}}).Succeeded())return false;
                        Application::DashboardState board;
                        auto mapping=Mapping();mapping.xColumnId="category";mapping.categoryColumnId.clear();
                        board.cards.push_back({"probe",0,true,L"Source",EditorState{},mapping});
                        board.cards[0].chart.chartType=2;
                        doc.dashboard=board;doc.datasetBindings.dashboardCards["probe"]=ref;
                        return true;
                    }).Succeeded()&&live.CommitTransaction().Succeeded();
            };
            if(change(false)){
                using namespace Research::ICIA;
                auto doc=live.Capture();
                auto v=samples({"card:probe",ref.value,"category","value","scatter"},*doc.datasets.Resolve(ref),Kind::Discrete);
                Application::ChartProbe mark{v.key,v.revision,0,1,2,L"A"};
                Check(edit(live,live.Revision(),v,Action::Add,mark,true).status==Status::Applied,"Board mark");
                auto current=[&]{return live.Capture().datasetBindings.probes.items.at(0).source;};
                Check(change(true)&&current()!=v.key&&live.Undo()&&current()==v.key&&live.Redo()&&
                    change(false)&&current()!=v.key,"Removed chart identity must stay detached on reuse");
            }else Check(false,"Create test scatter");
        }
        snap.datasetBindings.halfLife={};
        Check(Application::ProjectSerializer::EncodeCompatible(snap,28,bytes).IsSuccess() &&
              Application::ProjectSerializer::Decode(bytes,restored).IsSuccess() &&
              restored.dashboard->cards.at(4).content==Application::BoardContent::Chart,"Legacy board defaults");
        auto mixed=snap;
        auto& cards=mixed.dashboard->cards;
        using Application::BoardContent;
        cards[4].content=BoardContent::Note;
        cards[4].annotation=L"Research \u7814\u7a76";
        cards[5].content=BoardContent::Math;
        cards[5].annotation=L"x\u00b2";
        cards[6].content=BoardContent::Table;
        cards[6].mapping.xColumnId="category";
        cards[7].content=BoardContent::Value;
        Check(!Application::ProjectSerializer::Encode(mixed,bytes).IsSuccess(),"Value requires row identity");
        cards[7].valueRow=1;
        Check(!Application::ProjectSerializer::EncodeCompatible(mixed,28,bytes).IsSuccess(),"No mixed board downgrade");
        Check(Application::ProjectSerializer::Encode(mixed,bytes).IsSuccess() &&
              Application::ProjectSerializer::Decode(bytes,restored).IsSuccess() &&
              restored.dashboard && restored.dashboard->cards.size()==cards.size() &&
              restored.dashboard->cards[4].annotation==cards[4].annotation &&
              restored.dashboard->cards[5].content==BoardContent::Math &&
              restored.dashboard->cards[5].annotation==cards[5].annotation &&
              restored.dashboard->cards[6].content==BoardContent::Table &&
              restored.dashboard->cards[7].valueRow==cards[7].valueRow,"Mixed research page round trip");
        Check(!Application::ProjectSerializer::EncodeCompatible(snap,25,bytes).IsSuccess(),"Refuse older board format");
        Check(Application::ProjectSerializer::Encode(snap,bytes).IsSuccess()&&
            Application::ProjectSerializer::Decode(bytes,restored).IsSuccess()&&restored.dashboard&&
            restored.dashboard->cards.size()==50&&restored.dashboard->cards[4].placement==research.cards[4].placement&&
            !restored.dashboard->cards[0].visible,"Persist research placements and visible page");
    }
    Check(fiveLayout.size()==5&&fiveLayout[0].y==fiveLayout[2].y&&
        fiveLayout[3].y>fiveLayout[0].y&&fiveLayout[3].width>fiveLayout[0].width,
        "three-above/two-below preset must use deterministic grid spans");
    five.layout=Application::DashboardLayout::MainWithSideCharts;
    five.cards.resize(3);const auto mainLayout=
        Application::ResolveDashboardLayout(five,1200,700);
    Check(mainLayout.size()==3&&mainLayout[0].width>mainLayout[1].width&&
        mainLayout[0].height>mainLayout[1].height,
        "main-with-side preset must give the stable first CardId the main cell");
    const auto firstId=five.cards[0].stableId;
    std::swap(five.cards[0].slot,five.cards[1].slot);
    Check(five.cards[0].stableId==firstId,
        "reordering placement must never rewrite stable CardId");
    const auto frame=Application::RenderDashboardFrame(dashboard,1000,500,.25,
        [](const Application::DashboardCard&,int w,int h,double,
            Rendering::RgbaSurface& surface,std::wstring&){if(!surface.Resize(w,h))return false;surface.Clear({40,80,120,255});return true;});
    Check(frame.success&&frame.surface.Width()==1000&&frame.surface.Height()==500,
        "Dashboard frame composition must share one output surface");
    const auto again=Application::RenderDashboardFrame(dashboard,1000,500,.25,
        [](const Application::DashboardCard&,int w,int h,double,
            Rendering::RgbaSurface& surface,std::wstring&){if(!surface.Resize(w,h))return false;surface.Clear({40,80,120,255});return true;});
    Check(again.success&&frame.surface.Pixel(100,100)==again.surface.Pixel(100,100),
        "Dashboard explicit-time rendering must be deterministic");
    Application::DashboardState gridDashboard = dashboard;
    gridDashboard.layout = Application::DashboardLayout::TwoByTwo;
    gridDashboard.cards[0].chart.chartType = static_cast<int>(ChartType::Line);
    gridDashboard.cards[1].chart.chartType = static_cast<int>(ChartType::Bar);
    gridDashboard.cards[0].mapping.yColumnId = "central";
    gridDashboard.cards[1].mapping.yColumnId = "upper";
    const auto gridLayout = Application::ResolveDashboardLayout(
        gridDashboard, 1000, 700);
    Check(gridLayout.size() == 2 && gridLayout[0].y == gridLayout[1].y &&
        gridDashboard.cards[0].mapping != gridDashboard.cards[1].mapping,
        "Dashboard cards must preserve independent configuration and stable slots");
    std::wstring dashboardError;
    Check(!Application::ValidateDashboardState(gridDashboard, std::nullopt,
        dashboardError),
        "visible Dashboard cards must fail clearly without a Dataset source");
    auto failedFrame = Application::RenderDashboardFrame(dashboard, 1000, 500,
        .25, [](const Application::DashboardCard&, int, int, double,
            Rendering::RgbaSurface&, std::wstring& diagnostic)
        { diagnostic = L"missing source"; return false; });
    Check(!failedFrame.success && failedFrame.failingCardId == "card.a",
        "Dashboard rendering must identify the first invalid card");
    Application::EditorStateSession session;
    Application::DashboardState emptyDashboard;
    emptyDashboard.layout=Application::DashboardLayout::TwoByTwo;
    Check(session.CommitDashboard(emptyDashboard).Applied()&&session.Dashboard(),
        "Dashboard must participate in the canonical document transaction");
    Check(session.Undo()&&!session.Dashboard(),"Dashboard Undo must restore absence");
    Check(session.Redo()&&session.Dashboard()&&
        session.Dashboard()->layout==Application::DashboardLayout::TwoByTwo,
        "Dashboard Redo must restore canonical layout");
    Application::DatasetRegistry registry;
    const Application::DatasetId datasetA{"dataset.a"},datasetB{"dataset.b"};
    Check(registry.Create({datasetA,L"A",1,Dataset("a",2,3),{}}).Succeeded()&&
        registry.Create({datasetB,L"B",1,Dataset("b",4,6),{}}).Succeeded(),
        "Dashboard test registry must own both canonical Datasets");
    Application::DashboardState multi;multi.layout=Application::DashboardLayout::TwoByTwo;
    Application::DashboardCard multiCard{"card.multi",0,true,L"Comparison",
        EditorState{},Mapping()};
    multiCard.multiDatasetMode=DataModel::MultiDatasetPresentationMode::Grouped;
    multiCard.multiDatasetSources={{datasetA,Mapping()},{datasetB,Mapping()}};
    multi.cards.push_back(multiCard);
    Application::DatasetConsumerBindings bindings;
    bindings.dashboardCards[multiCard.stableId]=datasetA;
    Check(session.CommitDocument(session.State(),session.DatasetChart(),multi,
            registry,bindings).Applied(),
        "Multi-Dataset Dashboard must commit atomically with explicit DatasetIds");
    Check(session.Dashboard()->cards[0].multiDatasetSources.size()==2&&
        session.Undo()&&session.Redo()&&
        session.Dashboard()->cards[0].multiDatasetSources[1].datasetId==datasetB,
        "Dashboard source selection and stable CardId binding must survive Undo/Redo");
    Application::DashboardState resized=dashboard;
    const auto defaults=Application::ResolveDashboardLayout(resized,1000,600);
    Check(defaults.size()==2&&defaults[0].width==defaults[1].width,
        "legacy Dashboard layouts must retain the historical equal split");
    Check(Application::SetDashboardDividerRatio(resized,
        Application::DashboardDividerKind::Column,650,1000,600),
        "a column divider gesture must resolve a normalized ratio");
    const auto resizedLayout=Application::ResolveDashboardLayout(resized,1000,600);
    const auto resizedLarge=Application::ResolveDashboardLayout(resized,1600,900);
    Check(resized.columnSplitRatio&&resizedLayout[0].width>resizedLayout[1].width&&
        resizedLarge[0].width>resizedLarge[1].width,
        "normalized column proportions must survive window resizing");
    Check(resizedLayout[0].x+resizedLayout[0].width<=resizedLayout[1].x,
        "resized Dashboard cards must never overlap");
    const auto dividers=Application::ResolveDashboardDividers(resized,1000,600);
    Check(dividers.size()==1&&dividers[0].kind==
        Application::DashboardDividerKind::Column,
        "one-by-two must expose exactly one vertical divider");
    Application::ResetDashboardDividerRatio(resized,
        Application::DashboardDividerKind::Column);
    Check(!resized.columnSplitRatio&&
        Application::ResolveDashboardLayout(resized,1000,600)[0].width==
        Application::ResolveDashboardLayout(resized,1000,600)[1].width,
        "divider reset must restore the preset ratio");
    Application::DashboardState asymmetric=five;
    asymmetric.layout=Application::DashboardLayout::ThreeAboveTwoBelow;
    Check(Application::ResolveDashboardDividers(asymmetric,1200,700).size()==1&&
        Application::ResolveDashboardDividers(asymmetric,1200,700)[0].kind==
            Application::DashboardDividerKind::Row,
        "asymmetric presets must expose only their unambiguous shared row divider");
    Application::DashboardState mainAndSide=five;
    mainAndSide.layout=Application::DashboardLayout::MainWithSideCharts;
    Check(Application::ResolveDashboardDividers(mainAndSide,1200,700).size()==2,
        "main-with-side must expose its main column and side-row dividers");
    Application::EditorStateSession resizeHistory;
    auto historyDashboard=dashboard;
    for(auto& card:historyDashboard.cards)card.visible=false;
    Check(resizeHistory.CommitDashboard(historyDashboard).Applied(),
        "resize history fixture must commit its initial Dashboard");
    resized=historyDashboard;resized.columnSplitRatio=.63;
    Check(resizeHistory.CommitDashboard(resized).Applied()&&
        resizeHistory.Undo()&&!resizeHistory.Dashboard()->columnSplitRatio&&
        resizeHistory.Redo()&&resizeHistory.Dashboard()->columnSplitRatio==.63,
        "one completed resize must be one atomic Undo/Redo checkpoint");
    Application::DashboardState animated=dashboard;
    animated.timelineDurationSeconds=6.0;
    animated.animationTracks={
        {"card.a",{{"clip.a",1.0,2.0,
            Application::DashboardAnimationType::Fade,
            Animation::AnimationCurve::Linear,true}}},
        {"card.b",{{"clip.b",2.0,2.0,
            Application::DashboardAnimationType::Slide,
            Animation::AnimationCurve::EaseInOut,true}}}};
    const auto before=Application::EvaluateDashboardAtTime(animated,.5);
    const auto start=Application::EvaluateDashboardAtTime(animated,1.0);
    const auto middle=Application::EvaluateDashboardAtTime(animated,2.0);
    const auto after=Application::EvaluateDashboardAtTime(animated,5.0);
    Check(before.IsReady()&&!before.cards[0].visible&&
        start.cards[0].visible&&start.cards[0].easedProgress==0.0&&
        middle.cards[0].easedProgress==.5&&after.cards[0].easedProgress==1.0,
        "Dashboard timeline must define deterministic before/start/middle/after states");
    const auto reverse=Application::EvaluateDashboardAtTime(animated,2.0);
    Check(reverse.IsReady()&&reverse.cards==middle.cards,
        "seeking backward must reproduce the identical explicit-time state");
    auto invalidClip=animated;invalidClip.animationTracks[0].clips[0].durationSeconds=0;
    Check(!Application::EvaluateDashboardAtTime(invalidClip,1.0).IsReady(),
        "zero-duration clips must fail closed");
    auto invalidType=animated;invalidType.animationTracks[0].clips[0].type=
        static_cast<Application::DashboardAnimationType>(255);
    Check(!Application::EvaluateDashboardAtTime(invalidType,1.0).IsReady(),
        "invalid persisted animation enums must fail closed");
    auto missingTrack=animated;missingTrack.animationTracks[0].cardId="missing";
    Check(!Application::EvaluateDashboardAtTime(missingTrack,1.0).IsReady(),
        "missing CardId tracks must fail closed");
    auto disabled=animated;disabled.animationTracks[0].clips[0].enabled=false;
    const auto disabledFrame=Application::EvaluateDashboardAtTime(disabled,0.0);
    Check(disabledFrame.IsReady()&&disabledFrame.cards[0].visible&&
        disabledFrame.cards[0].easedProgress==1.0,
        "disabled clips must leave their cards fully presented");
    std::vector<double> renderedProgress;
    const auto animatedFrame=Application::RenderDashboardFrameAtTime(animated,
        1000,500,2.0,[&](const Application::DashboardCard&,
            const Application::EvaluatedDashboardCardAnimation& animation,
            int w,int h,Rendering::RgbaSurface& surface,std::wstring&)
        {renderedProgress.push_back(animation.easedProgress);
         if(!surface.Resize(w,h))return false;surface.Clear({40,80,120,255});return true;});
    Check(animatedFrame.success&&renderedProgress.size()==2&&
        renderedProgress[0]==.5&&renderedProgress[1]==0.0,
        "the shared evaluator must drive real Dashboard card rendering");
    Application::EditorStateSession timelineHistory;
    for(auto& card:animated.cards)card.visible=false;
    Check(timelineHistory.CommitDashboard(animated).Applied(),
        "timeline state must commit through the canonical Dashboard document");
    auto moved=animated;moved.animationTracks[0].clips[0].startSeconds=1.5;
    Check(timelineHistory.CommitDashboard(moved).Applied()&&timelineHistory.Undo()&&
        timelineHistory.Dashboard()->animationTracks[0].clips[0].startSeconds==1.0&&
        timelineHistory.Redo()&&
        timelineHistory.Dashboard()->animationTracks[0].clips[0].startSeconds==1.5,
        "one clip edit must be one atomic Dashboard Undo/Redo checkpoint");
    return failures?1:0;
}
