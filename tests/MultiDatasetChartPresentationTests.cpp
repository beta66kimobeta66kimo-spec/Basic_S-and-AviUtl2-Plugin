#include "MultiDatasetChartPresentation.h"
#include "EditorStateChartBuilder.h"
#include "EditorState.h"
#include "Chart.h"

#include <cassert>
#include <cstdlib>
#include <cmath>
#include <array>

// This test deliberately exercises mutations inside assertions. Keep those
// expressions active in optimized validation builds where the CRT assert
// macro would otherwise erase the operation itself.
#ifdef NDEBUG
#undef assert
#define assert(expression) do { if(!(expression)) std::abort(); } while(false)
#endif

using namespace DataModel;
namespace
{
TypedDataset Make(std::string source,std::optional<std::string> unit,
    double a,double b)
{
    TypedDataset d;d.sourceId=source;d.columns={
        {"category","Category",DatasetColumnRole::IndependentVariable,
            DatasetValueType::Categorical},
        {"value","Value",DatasetColumnRole::DependentVariable,
            DatasetValueType::Numeric,unit}};
    d.columns[0].categories={{"a","A"},{"b","B"}};
    d.rows={{1,{DatasetCell::Category("a"),DatasetCell::Finite(a)}},
        {2,{DatasetCell::Category("b"),DatasetCell::Finite(b)}}};return d;
}
TypedDataset MakeXY(std::string source,double x0,double y0,double x1,double y1)
{
    TypedDataset d;d.sourceId=source;d.columns={
        {"x","X",DatasetColumnRole::IndependentVariable,DatasetValueType::Numeric},
        {"y","Y",DatasetColumnRole::DependentVariable,DatasetValueType::Numeric,
            std::string{"kg"}}};
    d.rows={{1,{DatasetCell::Finite(x0),DatasetCell::Finite(y0)}},
        {2,{DatasetCell::Finite(x1),DatasetCell::Finite(y1)}}};return d;
}
TypedDataset MakeHistogram(std::string source,std::vector<double> values)
{
    TypedDataset d;d.sourceId=source;d.columns={{"value","Value",
        DatasetColumnRole::DependentVariable,DatasetValueType::Numeric,
        std::string{"kg"}}};
    std::uint64_t id=1;for(double value:values)
        d.rows.push_back({id++,{DatasetCell::Finite(value)}});return d;
}
DatasetChartMapping Mapping()
{DatasetChartMapping m;m.mode=DatasetChartMappingMode::Explicit;
 m.categoryColumnId="category";m.yColumnId="value";return m;}
DatasetChartMapping XYMapping()
{DatasetChartMapping m;m.mode=DatasetChartMappingMode::Explicit;
 m.xColumnId="x";m.yColumnId="y";return m;}
DatasetChartMapping HistogramMapping(DatasetHistogramMode mode)
{DatasetChartMapping m;m.mode=DatasetChartMappingMode::Explicit;
 m.yColumnId="value";m.histogramMode=mode;m.histogramEdges={0,2,5};return m;}
}

int main()
{
    Application::DatasetRegistry registry;Application::DatasetId a{"a"},b{"b"};
    assert(registry.Create({a,L"A",1,Make("a","kg",2,3),{}}).Succeeded());
    assert(registry.Create({b,L"B",1,Make("b","kg",4,6),{}}).Succeeded());
    const std::vector<MultiDatasetSourceSelection> sources{{a,Mapping()},{b,Mapping()}};

    auto grouped=ResolveMultiDatasetPresentation(registry,ChartType::Bar,0,
        MultiDatasetPresentationMode::Grouped,sources);
    assert(grouped.IsReady()&&grouped.sources.size()==2);
    auto groupedPlan=BuildMultiDatasetRenderPlan(grouped);
    assert(groupedPlan.IsReady()&&groupedPlan.adapter==
        MultiDatasetRenderAdapter::Combined&&
        groupedPlan.presentations[0].series.size()==2&&
        groupedPlan.presentations[0].series[0].sourceResourceId=="a"&&
        groupedPlan.presentations[0].series[1].sourceResourceId=="b"&&
        groupedPlan.presentations[0].resolvedMapping.barLayoutMode==
            DatasetBarLayoutMode::Grouped);

    auto percent=ResolveMultiDatasetPresentation(registry,ChartType::Bar,0,
        MultiDatasetPresentationMode::PercentStacked,sources);
    auto percentFrame=BuildMultiDatasetRenderPlan(percent).presentations.front();
    assert(percentFrame.IsReady()&&percentFrame.resolvedMapping.barLayoutMode==
        DatasetBarLayoutMode::Stacked&&
        std::abs(percentFrame.series[0].alignedValues[0].value-100.0/3.0)<1e-9&&
        std::abs(percentFrame.series[1].alignedValues[0].value-200.0/3.0)<1e-9&&
        grouped.sources[0].series[0].alignedValues[0].value==2.0);

    auto bad=registry;assert(bad.Replace(b,bad.Resolve(b)->revision,
        Make("b","m",4,6)).Succeeded());
    assert(ResolveMultiDatasetPresentation(bad,ChartType::Bar,0,
        MultiDatasetPresentationMode::Grouped,sources).status==
            MultiDatasetResolutionStatus::IncompatibleUnits);

    auto sideBySide=ResolveMultiDatasetPresentation(registry,ChartType::Polar,0,
        MultiDatasetPresentationMode::SideBySidePies,sources);
    assert(BuildMultiDatasetRenderPlan(sideBySide).adapter==
        MultiDatasetRenderAdapter::Faceted);
    auto rings=ResolveMultiDatasetPresentation(registry,ChartType::Polar,0,
        MultiDatasetPresentationMode::ConcentricRings,sources);
    assert(BuildMultiDatasetRenderPlan(rings).adapter==
        MultiDatasetRenderAdapter::ConcentricRings);
    auto partialCategories=registry;
    auto partial=Make("b","kg",4,6);
    partial.columns[0].categories={{"b","B"},{"c","C"}};
    partial.rows={{1,{DatasetCell::Category("b"),DatasetCell::Finite(4)}},
        {2,{DatasetCell::Category("c"),DatasetCell::Finite(6)}}};
    assert(partialCategories.Replace(b,partialCategories.Resolve(b)->revision,
        partial).Succeeded());
    const auto partialPie=BuildMultiDatasetRenderPlan(
        ResolveMultiDatasetPresentation(partialCategories,ChartType::Polar,0,
            MultiDatasetPresentationMode::ConcentricRings,sources));
    assert(partialPie.IsReady()&&partialPie.presentations.size()==2&&
        partialPie.presentations[0].categories.size()==3&&
        partialPie.presentations[0].series[0].alignedValues[2].status==
            ResolvedChartValueStatus::MissingObservation&&
        partialPie.presentations[1].series[0].alignedValues[0].status==
            ResolvedChartValueStatus::MissingObservation);
    const std::array<Color,3> categoryColors{{
        {1,0,0,1},{0,1,0,1},{0,0,1,1}}};
    const auto sideGeometry=BuildMultiDatasetPolarGeometry(
        BuildMultiDatasetRenderPlan(sideBySide),
        MultiDatasetPresentationMode::SideBySidePies,800,420,categoryColors);
    assert(sideGeometry.IsReady()&&sideGeometry.sources.size()==2&&
        sideGeometry.sources[0].sourceLabel==L"A"&&
        sideGeometry.sources[1].sourceLabel==L"B"&&
        sideGeometry.sources[0].viewportRight<=
            sideGeometry.sources[1].viewportLeft&&
        sideGeometry.sources[0].innerRadius==0&&
        sideGeometry.sources[1].innerRadius==0);
    const auto ringGeometry=BuildMultiDatasetPolarGeometry(
        BuildMultiDatasetRenderPlan(rings),
        MultiDatasetPresentationMode::ConcentricRings,640,420,categoryColors);
    assert(ringGeometry.IsReady()&&ringGeometry.sources.size()==2&&
        ringGeometry.sources[0].centerX==ringGeometry.sources[1].centerX&&
        ringGeometry.sources[0].centerY==ringGeometry.sources[1].centerY&&
        ringGeometry.sources[1].outerRadius<ringGeometry.sources[0].innerRadius&&
        ringGeometry.sources[0].innerRadius<ringGeometry.sources[0].outerRadius&&
        ringGeometry.sources[1].innerRadius<ringGeometry.sources[1].outerRadius);
    auto threeRegistry=registry;
    const Application::DatasetId c{"c"};
    assert(threeRegistry.Create({c,L"C",1,Make("c","kg",5,7),{}}).Succeeded());
    const std::vector<MultiDatasetSourceSelection> threeSources{
        {a,Mapping()},{b,Mapping()},{c,Mapping()}};
    const auto threeGeometry=BuildMultiDatasetPolarGeometry(
        BuildMultiDatasetRenderPlan(ResolveMultiDatasetPresentation(threeRegistry,
            ChartType::Polar,0,MultiDatasetPresentationMode::ConcentricRings,
            threeSources)),MultiDatasetPresentationMode::ConcentricRings,
            320,220,categoryColors);
    assert(threeGeometry.IsReady()&&threeGeometry.sources.size()==3&&
        threeGeometry.sources[1].outerRadius<threeGeometry.sources[0].innerRadius&&
        threeGeometry.sources[2].outerRadius<threeGeometry.sources[1].innerRadius&&
        threeGeometry.sources[2].innerRadius>=0.0f);
    const auto partialGeometry=BuildMultiDatasetPolarGeometry(partialPie,
        MultiDatasetPresentationMode::ConcentricRings,640,420,categoryColors);
    assert(partialGeometry.IsReady()&&
        partialGeometry.sources[0].sectors.size()==2&&
        partialGeometry.sources[1].sectors.size()==2);
    const auto& sharedA=partialGeometry.sources[0].sectors[1].color;
    const auto& sharedB=partialGeometry.sources[1].sectors[0].color;
    assert(sharedA.r==sharedB.r&&sharedA.g==sharedB.g&&sharedA.b==sharedB.b&&
        sharedA.a==sharedB.a);
    const auto spanSum=[](const MultiDatasetPolarSourceGeometry& source)
    {double sum=0;for(const auto& sector:source.sectors)
        sum+=std::abs(sector.endAngle-sector.startAngle);return sum;};
    assert(std::abs(spanSum(partialGeometry.sources[0])-2.0*3.141592653589793)<1e-4&&
        std::abs(spanSum(partialGeometry.sources[1])-2.0*3.141592653589793)<1e-4);
    auto zeroCategory=registry;assert(zeroCategory.Replace(b,
        zeroCategory.Resolve(b)->revision,Make("b","kg",0,6)).Succeeded());
    assert(ResolveMultiDatasetPresentation(zeroCategory,ChartType::Polar,0,
        MultiDatasetPresentationMode::SideBySidePies,sources).IsReady());
    auto negative=registry;assert(negative.Replace(b,negative.Resolve(b)->revision,
        Make("b","kg",-1,1)).Succeeded());
    assert(ResolveMultiDatasetPresentation(negative,ChartType::Polar,0,
        MultiDatasetPresentationMode::SideBySidePies,sources).status==
            MultiDatasetResolutionStatus::InvalidPercentageDomain);
    auto zeroTotal=registry;assert(zeroTotal.Replace(b,zeroTotal.Resolve(b)->revision,
        Make("b","kg",0,0)).Succeeded());
    assert(ResolveMultiDatasetPresentation(zeroTotal,ChartType::Polar,0,
        MultiDatasetPresentationMode::ConcentricRings,sources).status==
            MultiDatasetResolutionStatus::InvalidPercentageDomain);
    assert(BuildMultiDatasetRenderPlan(ResolveMultiDatasetPresentation(registry,
        ChartType::Polar,1,MultiDatasetPresentationMode::Faceted,sources)).IsReady());

    Application::DatasetRegistry scatterRegistry;
    assert(scatterRegistry.Create({a,L"A",1,MakeXY("a",1,10,3,30),{}}).Succeeded());
    assert(scatterRegistry.Create({b,L"B",1,MakeXY("b",2,20,4,40),{}}).Succeeded());
    const std::vector<MultiDatasetSourceSelection> scatterSources{
        {a,XYMapping()},{b,XYMapping()}};
    const auto scatterPlan=BuildMultiDatasetRenderPlan(
        ResolveMultiDatasetPresentation(scatterRegistry,ChartType::Scatter,0,
            MultiDatasetPresentationMode::Overlay,scatterSources));
    assert(scatterPlan.IsReady()&&scatterPlan.presentations[0].categories.size()==4&&
        scatterPlan.presentations[0].series.size()==2&&
        scatterPlan.presentations[0].categories[0].numericX==1.0&&
        scatterPlan.presentations[0].categories[2].numericX==2.0&&
        scatterPlan.presentations[0].series[0].alignedValues[2].status==
            ResolvedChartValueStatus::MissingObservation&&
        scatterPlan.presentations[0].series[1].alignedValues[0].status==
            ResolvedChartValueStatus::MissingObservation);

    Application::DatasetRegistry histogramRegistry;
    assert(histogramRegistry.Create({a,L"A",1,
        MakeHistogram("a",{1,2,5}),{}}).Succeeded());
    assert(histogramRegistry.Create({b,L"B",1,
        MakeHistogram("b",{1.5,2.5,4.5}),{}}).Succeeded());
    const std::vector<MultiDatasetSourceSelection> histogramSources{
        {a,HistogramMapping(DatasetHistogramMode::Density)},
        {b,HistogramMapping(DatasetHistogramMode::Density)}};
    const auto histogram=ResolveMultiDatasetPresentation(histogramRegistry,
        ChartType::Bar,0,MultiDatasetPresentationMode::CommonBins,histogramSources);
    const auto histogramPlan=BuildMultiDatasetRenderPlan(histogram);
    assert(histogramPlan.IsReady()&&histogramPlan.presentations[0].series.size()==2&&
        std::abs(histogram.sources[0].series[0].alignedValues[0].value-1.0/6.0)<1e-9&&
        std::abs(histogram.sources[0].series[0].alignedValues[1].value-2.0/9.0)<1e-9);

    assert(BuildMultiDatasetRenderPlan(ResolveMultiDatasetPresentation(registry,
        ChartType::BoxPlot,0,MultiDatasetPresentationMode::Faceted,sources)).IsReady());
    const auto violinPlan=BuildMultiDatasetRenderPlan(
        ResolveMultiDatasetPresentation(registry,ChartType::Violin,0,
            MultiDatasetPresentationMode::Grouped,sources));
    assert(violinPlan.IsReady()&&violinPlan.presentations[0].series.size()==2);
    const auto differencePlan=BuildMultiDatasetRenderPlan(
        ResolveMultiDatasetPresentation(registry,ChartType::Heatmap,0,
            MultiDatasetPresentationMode::Difference,sources));
    assert(differencePlan.IsReady()&&
        differencePlan.presentations[0].series[0].alignedValues[0].value==-2&&
        differencePlan.presentations[0].series[0].alignedValues[1].value==-3);
    assert(BuildMultiDatasetRenderPlan(ResolveMultiDatasetPresentation(registry,
        ChartType::NormalDistribution,0,MultiDatasetPresentationMode::Faceted,
        sources)).IsReady());
    assert(BuildMultiDatasetRenderPlan(ResolveMultiDatasetPresentation(registry,
        ChartType::Line,0,MultiDatasetPresentationMode::Faceted,sources)).IsReady());

    assert(ResolveMultiDatasetPresentation(registry,ChartType::Scatter,0,
        MultiDatasetPresentationMode::ConcentricRings,sources).status==
            MultiDatasetResolutionStatus::UnsupportedMode);

    // Every advertised adapter must feed the production chart builder.  This
    // guards against capability-only modes with no actual rendering path.
    const auto builds=[&](ChartType type,const ResolvedMultiDatasetRenderPlan& plan)
    {
        EditorState state;state.chartType=static_cast<int>(type);
        for(const auto& presentation:plan.presentations)
            assert(BuildEditorStateChart(state,480,300,nullptr,nullptr,
                &presentation).IsReady());
    };
    builds(ChartType::Bar,groupedPlan);
    builds(ChartType::Scatter,scatterPlan);
    builds(ChartType::Bar,histogramPlan);
    builds(ChartType::Polar,BuildMultiDatasetRenderPlan(sideBySide));
    builds(ChartType::Polar,BuildMultiDatasetRenderPlan(rings));
    builds(ChartType::Heatmap,differencePlan);
}
