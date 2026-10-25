#include "Application/DashboardRenderer.h"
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
