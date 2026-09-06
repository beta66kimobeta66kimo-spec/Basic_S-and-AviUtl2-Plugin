#include "Workflow/CrossVisualTransitionRuntime.h"
#include "Workflow/LiquidTransitionAppearance.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace
{
using namespace Workflow;
[[noreturn]] void Fail(const char* message) { std::cerr << message << '\n'; std::exit(1); }
void Require(bool value, const char* message) { if (!value) Fail(message); }
bool Near(TransitionPoint2D a, TransitionPoint2D b)
{
    return std::abs(a.x-b.x)<=1.0e-12&&std::abs(a.y-b.y)<=1.0e-12;
}
double GeometryDelta(const CrossVisualTransitionFrame& a,
    const CrossVisualTransitionFrame& b)
{
    if(a.elements.size()!=b.elements.size()) return 1.0e9;
    double total=0;
    for(std::size_t i=0;i<a.elements.size();++i)
    {
        if(a.elements[i].points.size()!=b.elements[i].points.size()) return 1.0e9;
        for(std::size_t j=0;j<a.elements[i].points.size();++j)
            total+=std::hypot(a.elements[i].points[j].x-b.elements[i].points[j].x,
                a.elements[i].points[j].y-b.elements[i].points[j].y);
    }
    return total;
}

TransitionElementGeometry Region(double x0, double y0, double x1, double y1,
    std::uint32_t color)
{
    return {{{x0,y0},{x1,y0},{x1,y1},{x0,y1}},
        {(x0+x1)*.5,(y0+y1)*.5},color};
}

TransitionGeometryInput Regions(VisualEndpointKind kind, std::size_t count)
{
    TransitionGeometryInput result;
    result.capabilities = DescribeVisualEndpoint(kind, count);
    for (std::size_t i=0;i<count;++i)
    {
        const double x0=static_cast<double>(i)/count;
        result.elements.push_back(Region(x0,.2,x0+.8/count,.9,
            0x00101010u+static_cast<std::uint32_t>(i)));
    }
    return result;
}

TransitionGeometryInput Anchors(VisualEndpointKind kind, std::size_t count)
{
    TransitionGeometryInput result;
    result.capabilities = DescribeVisualEndpoint(kind, count);
    for (std::size_t i=0;i<count;++i)
    {
        const TransitionPoint2D point{count==1?.5:static_cast<double>(i)/(count-1),
            .2+.6*static_cast<double>(i)/(std::max<std::size_t>)(count,1)};
        result.elements.push_back({{},point,0x003769B9u});
        result.curve.push_back(point);
    }
    return result;
}

void TestBarPieSplit()
{
    auto bar=Regions(VisualEndpointKind::Bar,4);
    auto pie=Regions(VisualEndpointKind::Pie,6);
    const auto originalBar=bar;
    const auto originalPie=pie;
    const auto plan=ResolveUniversalVisualTransition(bar.capabilities,pie.capabilities);
    const auto start=EvaluateCrossVisualTransition(plan,bar,pie,0);
    const auto mid=EvaluateCrossVisualTransition(plan,bar,pie,.5);
    const auto end=EvaluateCrossVisualTransition(plan,bar,pie,1);
    Require(start.valid&&mid.valid&&end.valid&&mid.strategy==VisualTransitionStrategy::RegionMorph,
        "Bar/Pie must resolve RegionMorph runtime");
    Require(mid.elements.size()==6,"4 to 6 must produce six stable split branches");
    std::vector<std::size_t> sourceGroups(4);
    for (const auto& edge:plan.correspondence.edges) ++sourceGroups[edge.sourceIndex];
    Require(sourceGroups==std::vector<std::size_t>({1,2,2,1}),
        "Bar 4 to Pie 6 must use center-balanced 1/2/2/1 assignment");
    for (std::size_t i=0;i<mid.elements.size();++i)
        Require(mid.elements[i].points.size()==32,"region topology must remain frame-stable");
    for (std::size_t i=0;i<plan.correspondence.edges.size();++i)
    {
        const auto edge=plan.correspondence.edges[i];
        Require(start.elements[i].points==ResampleTransitionPath(
                    bar.elements[edge.sourceIndex].boundary,32,true),
            "split branch must start at its assigned source region");
        Require(end.elements[i].points==ResampleTransitionPath(
                    pie.elements[edge.targetIndex].boundary,32,true),
            "split branch must end at its assigned target region");
    }
    Require(EvaluateCrossVisualTransition(plan,bar,pie,.5).elements==mid.elements,
        "repeated evaluation must be deterministic");
    Require(bar.elements==originalBar.elements&&pie.elements==originalPie.elements,
        "transition evaluation must not mutate source or target geometry");
}

void TestMergeAndPositionEndpoints()
{
    auto source=Regions(VisualEndpointKind::Pie,6);
    auto target=Regions(VisualEndpointKind::Bar,4);
    const auto mergePlan=ResolveUniversalVisualTransition(
        source.capabilities,target.capabilities);
    std::vector<std::size_t> targetGroups(4);
    for (const auto& edge:mergePlan.correspondence.edges)
        ++targetGroups[edge.targetIndex];
    Require(targetGroups==std::vector<std::size_t>({1,2,2,1}),
        "Pie 6 to Bar 4 must preserve center-balanced merge assignment");

    auto a=Anchors(VisualEndpointKind::Scatter,2);
    auto b=Anchors(VisualEndpointKind::Scatter,3);
    const auto plan=ResolveUniversalVisualTransition(a.capabilities,b.capabilities);
    const auto start=EvaluateCrossVisualTransition(plan,a,b,0);
    const auto mid=EvaluateCrossVisualTransition(plan,a,b,.5);
    const auto end=EvaluateCrossVisualTransition(plan,a,b,1);
    Require(start.valid&&mid.valid&&end.valid&&
            start.strategy==VisualTransitionStrategy::PositionMorph,
        "anchor transitions must resolve PositionMorph");
    for(std::size_t i=0;i<plan.correspondence.edges.size();++i)
    {
        const auto edge=plan.correspondence.edges[i];
        Require(start.elements[i].points.front()==a.elements[edge.sourceIndex].anchor&&
                end.elements[i].points.front()==b.elements[edge.targetIndex].anchor,
            "PositionMorph endpoints must preserve correspondence identity");
        const auto p=mid.elements[i].points.front();
        const auto pa=a.elements[edge.sourceIndex].anchor;
        const auto pb=b.elements[edge.targetIndex].anchor;
        Require(p==TransitionPoint2D{(pa.x+pb.x)*.5,(pa.y+pb.y)*.5},
            "PositionMorph midpoint must be deterministic interpolation");
    }
}

void TestCurveDirectAndCrossfadeFallback()
{
    auto line=Anchors(VisualEndpointKind::Line,3);
    auto function=Anchors(VisualEndpointKind::Function,5);
    const auto curvePlan=ResolveUniversalVisualTransition(
        line.capabilities,function.capabilities);
    const auto curveStart=EvaluateCrossVisualTransition(
        curvePlan,line,function,0);
    const auto curveEnd=EvaluateCrossVisualTransition(
        curvePlan,line,function,1);
    Require(curveStart.valid&&curveEnd.valid&&
            curveStart.strategy==VisualTransitionStrategy::CurveMorph&&
            curveStart.elements.front().points==ResampleTransitionPath(
                line.curve,32,false)&&
            curveEnd.elements.front().points==ResampleTransitionPath(
                function.curve,32,false),
        "CurveMorph must use deterministic common normalized sampling");

    auto source=Regions(VisualEndpointKind::Region,2);
    auto target=Anchors(VisualEndpointKind::Function,1);
    UniversalVisualTransitionPlan directPlan;
    directPlan.source=source.capabilities;
    directPlan.target=target.capabilities;
    directPlan.correspondence=BuildCenterBalancedCorrespondence(2,1);
    directPlan.strategies={VisualTransitionStrategy::DirectReassemble,
        VisualTransitionStrategy::Crossfade};
    const auto direct=EvaluateCrossVisualTransition(
        directPlan,source,target,.5);
    Require(direct.valid&&direct.strategy==
            VisualTransitionStrategy::DirectReassemble,
        "geometry without a direct common representation uses DirectReassemble");
    for(const auto& element:direct.elements)
        for(const auto point:element.points)
            Require(Near(point,target.elements.front().anchor),
                "DirectReassemble midpoint must be the mapped target anchor");

    UniversalVisualTransitionPlan crossfadePlan=directPlan;
    crossfadePlan.strategies={VisualTransitionStrategy::Crossfade};
    const auto crossfade=EvaluateCrossVisualTransition(
        crossfadePlan,source,target,.25);
    Require(crossfade.valid&&crossfade.strategy==
            VisualTransitionStrategy::Crossfade&&
            crossfade.elements.size()==source.elements.size()+target.elements.size(),
        "Crossfade must remain a renderable universal fallback");
    for(std::size_t i=0;i<source.elements.size();++i)
        Require(crossfade.elements[i].opacity==.75,
            "Crossfade source opacity must be one minus progress");
    Require(crossfade.elements.back().opacity==.25,
        "Crossfade target opacity must equal progress");
}

void TestConnectDisconnect()
{
    auto scatter=Anchors(VisualEndpointKind::Scatter,4);
    auto line=Anchors(VisualEndpointKind::Line,4);
    const auto connectPlan=ResolveUniversalVisualTransition(
        scatter.capabilities,line.capabilities);
    const auto connectStart=EvaluateCrossVisualTransition(
        connectPlan,scatter,line,0);
    const auto connectEnd=EvaluateCrossVisualTransition(
        connectPlan,scatter,line,1);
    Require(connectStart.valid&&connectEnd.valid&&
            connectStart.strategy==VisualTransitionStrategy::Connect&&
            connectStart.elements.back().opacity==0&&
            connectEnd.elements.back().opacity==1,
        "Scatter to Line Connect must reveal the target chain deterministically");

    const auto disconnectPlan=ResolveUniversalVisualTransition(
        line.capabilities,scatter.capabilities);
    const auto disconnectStart=EvaluateCrossVisualTransition(
        disconnectPlan,line,scatter,0);
    const auto disconnectEnd=EvaluateCrossVisualTransition(
        disconnectPlan,line,scatter,1);
    Require(disconnectStart.valid&&disconnectEnd.valid&&
            disconnectStart.strategy==VisualTransitionStrategy::Disconnect&&
            disconnectStart.elements.back().opacity==1&&
            disconnectEnd.elements.back().opacity==0,
        "Line to Scatter Disconnect must remove the source chain deterministically");
}

void TestPositionCurveCollapseExpand()
{
    auto scatter=Anchors(VisualEndpointKind::Scatter,5);
    auto line=Anchors(VisualEndpointKind::Line,3);
    auto bar=Regions(VisualEndpointKind::Bar,3);
    auto function=Anchors(VisualEndpointKind::Function,7);
    Require(EvaluateCrossVisualTransition(
        ResolveUniversalVisualTransition(scatter.capabilities,scatter.capabilities),
        scatter,scatter,.5).strategy==VisualTransitionStrategy::PositionMorph,
        "Scatter/Scatter uses PositionMorph");
    Require(EvaluateCrossVisualTransition(
        ResolveUniversalVisualTransition(line.capabilities,function.capabilities),
        line,function,.5).strategy==VisualTransitionStrategy::CurveMorph,
        "Line/Function uses CurveMorph");
    Require(EvaluateCrossVisualTransition(
        ResolveUniversalVisualTransition(bar.capabilities,scatter.capabilities),
        bar,scatter,.5).strategy==VisualTransitionStrategy::Collapse,
        "Bar/Scatter uses Collapse");
    Require(EvaluateCrossVisualTransition(
        ResolveUniversalVisualTransition(scatter.capabilities,bar.capabilities),
        scatter,bar,.5).strategy==VisualTransitionStrategy::Expand,
        "Scatter/Bar uses Expand");
}

void TestTypedStrategySelection()
{
    for(const auto strategy:{VisualTransitionStrategy::PositionMorph,
        VisualTransitionStrategy::CurveMorph,VisualTransitionStrategy::RegionMorph,
        VisualTransitionStrategy::Collapse,VisualTransitionStrategy::Expand,
        VisualTransitionStrategy::Connect,VisualTransitionStrategy::Disconnect,
        VisualTransitionStrategy::DirectReassemble,
        VisualTransitionStrategy::Crossfade})
        Require(StrategyForSelection(SelectionForStrategy(strategy))==strategy,
            "typed UI strategy mapping must round-trip without combo-index casts");
    Require(!StrategyForSelection(static_cast<
                TransitionStrategySelection>(255)).has_value(),
        "invalid typed strategy selection must fail closed");
    Require(ClampLiquidFluidity(-1)==0&&ClampLiquidFluidity(.4)==.4&&
            ClampLiquidFluidity(3)==1,
        "Fluidity normalization must clamp to the canonical zero-to-one range");
    const auto source=Regions(VisualEndpointKind::Bar,4);
    const auto target=Regions(VisualEndpointKind::Pie,6);
    const auto plan=ResolveUniversalVisualTransition(
        source.capabilities,target.capabilities);
    const auto options=BuildCompatibleStrategySelections(plan);
    Require(!options.empty()&&options.front()==
            TransitionStrategySelection::Automatic,
        "strategy options must begin with typed Automatic policy");
    const auto explicitCrossfade=EvaluatePresentedTransition(plan,source,target,
        .5,TransitionStrategySelection::Crossfade,{});
    Require(explicitCrossfade.valid&&explicitCrossfade.strategy==
            VisualTransitionStrategy::Crossfade,
        "explicit compatible strategy must override Automatic");
    const auto invalid=EvaluatePresentedTransition(plan,source,target,.5,
        TransitionStrategySelection::CurveMorph,{});
    Require(!invalid.valid,
        "incompatible explicit strategy must fail closed");
}

void TestContextualAutomaticAndModes()
{
    const auto bar=Regions(VisualEndpointKind::Bar,4);
    const auto pie=Regions(VisualEndpointKind::Pie,6);
    const auto scatter=Anchors(VisualEndpointKind::Scatter,4);
    const auto line=Anchors(VisualEndpointKind::Line,4);
    const auto function=Anchors(VisualEndpointKind::Function,7);
    const auto barPie=ResolveUniversalVisualTransition(
        bar.capabilities,pie.capabilities);
    Require(ResolveTransitionStrategy(barPie,
            TransitionStrategySelection::Automatic)==
            VisualTransitionStrategy::RegionMorph,
        "Automatic must choose RegionMorph for structural region pairs");
    Require(ResolveTransitionStrategy(ResolveUniversalVisualTransition(
            scatter.capabilities,line.capabilities),
            TransitionStrategySelection::Automatic)==
            VisualTransitionStrategy::Connect,
        "Automatic must choose Connect when independent anchors become a chain");
    Require(ResolveTransitionStrategy(ResolveUniversalVisualTransition(
            line.capabilities,scatter.capabilities),
            TransitionStrategySelection::Automatic)==
            VisualTransitionStrategy::Disconnect,
        "Automatic must choose Disconnect when a chain becomes independent anchors");
    const auto functionChart=ResolveUniversalVisualTransition(
        function.capabilities,bar.capabilities);
    Require(BuildCompatibleTransitionModes(functionChart)==
            std::vector<TransitionMode>{TransitionMode::FunctionChartTransition}&&
            ResolveContextualTransitionMode(functionChart,
                TransitionMode::TangentMotion)==
                TransitionMode::FunctionChartTransition,
        "one Function endpoint must resolve the dedicated Function-Chart mode");
    Require(BuildCompatibleTransitionModes(barPie)==
            std::vector<TransitionMode>{TransitionMode::ChartTransition}&&
            ResolveContextualTransitionMode(barPie,
                TransitionMode::TangentMotion)==TransitionMode::ChartTransition,
        "Chart pairs must not inherit the legacy Tangent Motion default");
    const auto functionPair=ResolveUniversalVisualTransition(
        function.capabilities,function.capabilities);
    const auto functionModes=BuildCompatibleTransitionModes(functionPair);
    Require(std::find(functionModes.begin(),functionModes.end(),
                TransitionMode::TangentMotion)!=functionModes.end()&&
            std::find(functionModes.begin(),functionModes.end(),
                TransitionMode::FunctionChartTransition)==functionModes.end(),
        "Function pairs retain specialized modes without Function-Chart mode");
}

void TestLiquidAppearance()
{
    const auto source=Regions(VisualEndpointKind::Bar,4);
    const auto target=Regions(VisualEndpointKind::Pie,6);
    const auto plan=ResolveUniversalVisualTransition(
        source.capabilities,target.capabilities);
    TransitionAppearanceSettings standard;
    const auto base=EvaluatePresentedTransition(plan,source,target,.5,
        TransitionStrategySelection::RegionMorph,standard);
    Require(base.valid&&!base.appearanceApplied,
        "Standard appearance must preserve PR64 runtime output");

    TransitionAppearanceSettings liquid;
    liquid.mode=TransitionAppearanceMode::Liquid;
    liquid.fluidity=.8;
    liquid.quality=LiquidQuality::High;
    const auto start=EvaluatePresentedTransition(plan,source,target,0,
        TransitionStrategySelection::RegionMorph,liquid);
    const auto mid=EvaluatePresentedTransition(plan,source,target,.5,
        TransitionStrategySelection::RegionMorph,liquid);
    const auto repeat=EvaluatePresentedTransition(plan,source,target,.5,
        TransitionStrategySelection::RegionMorph,liquid);
    const auto end=EvaluatePresentedTransition(plan,source,target,1,
        TransitionStrategySelection::RegionMorph,liquid);
    Require(start.elements==EvaluateCrossVisualTransition(plan,source,target,0,
                VisualTransitionStrategy::RegionMorph).elements&&
            end.elements==EvaluateCrossVisualTransition(plan,source,target,1,
                VisualTransitionStrategy::RegionMorph).elements,
        "Liquid endpoints must remain source/target compatible");
    Require(mid.valid&&mid.appearanceApplied&&
            mid.appearance==TransitionAppearanceMode::Liquid&&
            mid.elements.size()==plan.correspondence.edges.size(),
        "Liquid split/merge must retain deterministic correspondence branches");
    Require(mid.elements==repeat.elements,
        "Liquid evaluation must be deterministic and stateless");
    Require(mid.elements!=base.elements,
        "non-zero fluidity must visibly deform supported region geometry");
    const auto standardMid=ResampleTransitionPath(base.elements.front().points,
        mid.elements.front().points.size(),true);
    double minimumDisplacement=1.0e9;
    double maximumDisplacement=0.0;
    for(std::size_t index=0;index<standardMid.size();++index)
    {
        const double displacement=std::hypot(
            mid.elements.front().points[index].x-standardMid[index].x,
            mid.elements.front().points[index].y-standardMid[index].y);
        minimumDisplacement=(std::min)(minimumDisplacement,displacement);
        maximumDisplacement=(std::max)(maximumDisplacement,displacement);
    }
    Require(maximumDisplacement-minimumDisplacement>1.0e-5,
        "Liquid must propagate spatially instead of applying one rigid translate/scale");
    for(const auto& element:mid.elements)
    {
        Require(element.closed&&element.points.size()==64,
            "High quality must use the bounded 64-sample region budget");
        for(const auto point:element.points)
            Require(std::isfinite(point.x)&&std::isfinite(point.y),
                "Liquid geometry must remain finite");
    }

    liquid.fluidity=0;
    const auto zero=EvaluatePresentedTransition(plan,source,target,.5,
        TransitionStrategySelection::RegionMorph,liquid);
    Require(zero.elements==base.elements&&!zero.appearanceApplied,
        "zero fluidity must be exactly Standard");
    liquid.quality=LiquidQuality::Medium;
    liquid.fluidity=.25;
    const auto low=EvaluatePresentedTransition(plan,source,target,.5,
        TransitionStrategySelection::RegionMorph,liquid);
    liquid.fluidity=.75;
    const auto high=EvaluatePresentedTransition(plan,source,target,.5,
        TransitionStrategySelection::RegionMorph,liquid);
    Require(GeometryDelta(high,base)>GeometryDelta(low,base)&&
            GeometryDelta(high,base)<10.0,
        "Fluidity must increase deformation monotonically within a bounded envelope");
    liquid.fluidity=.8;
    liquid.splitMergeEventProgress=.2;
    const auto eventA=EvaluatePresentedTransition(plan,source,target,.35,
        TransitionStrategySelection::RegionMorph,liquid);
    liquid.splitMergeEventProgress=.8;
    const auto eventB=EvaluatePresentedTransition(plan,source,target,.35,
        TransitionStrategySelection::RegionMorph,liquid);
    Require(eventA.elements!=eventB.elements,
        "split/merge event scalar must deterministically shape the deformation envelope");
}

void TestLiquidFallbackAndQualityBounds()
{
    const auto line=Anchors(VisualEndpointKind::Line,4);
    const auto function=Anchors(VisualEndpointKind::Function,6);
    const auto plan=ResolveUniversalVisualTransition(
        line.capabilities,function.capabilities);
    TransitionAppearanceSettings liquid;
    liquid.mode=TransitionAppearanceMode::Liquid;
    const auto base=EvaluateCrossVisualTransition(plan,line,function,.5,
        VisualTransitionStrategy::CurveMorph);
    const auto presented=EvaluatePresentedTransition(plan,line,function,.5,
        TransitionStrategySelection::CurveMorph,liquid);
    Require(presented.elements==base.elements&&!presented.appearanceApplied,
        "P1 curve strategy must explicitly fall back to Standard appearance");
    const auto crossfade=EvaluatePresentedTransition(plan,line,function,.5,
        TransitionStrategySelection::Crossfade,liquid);
    const auto standardCrossfade=EvaluateCrossVisualTransition(plan,line,function,
        .5,VisualTransitionStrategy::Crossfade);
    Require(crossfade.elements==standardCrossfade.elements&&
            !crossfade.appearanceApplied,
        "Crossfade must cleanly ignore Liquid appearance");
    Require(ResolveLiquidSampleBudget(LiquidQuality::Low,1)==16&&
            ResolveLiquidSampleBudget(LiquidQuality::Medium,1)==32&&
            ResolveLiquidSampleBudget(LiquidQuality::High,1)==64&&
            ResolveLiquidSampleBudget(LiquidQuality::Automatic,100)==16,
        "Liquid quality budgets must remain bounded");
    Require(UseHorizontalTransitionEditorLayout(900,96)&&
            UseHorizontalTransitionEditorLayout(700,96)&&
            !UseHorizontalTransitionEditorLayout(500,96)&&
            UseHorizontalTransitionEditorLayout(930,144)&&
            !UseHorizontalTransitionEditorLayout(800,144),
        "Transition editor must stay horizontal at wide/medium widths and use a DPI-aware narrow fallback");
}

void TestLiquidMergeCollapseExpandAndDirect()
{
    TransitionAppearanceSettings liquid;
    liquid.mode=TransitionAppearanceMode::Liquid;
    liquid.fluidity=.7;
    const auto pie=Regions(VisualEndpointKind::Pie,6);
    const auto bar=Regions(VisualEndpointKind::Bar,4);
    const auto scatter=Anchors(VisualEndpointKind::Scatter,4);
    const auto function=Anchors(VisualEndpointKind::Function,1);
    const auto mergePlan=ResolveUniversalVisualTransition(
        pie.capabilities,bar.capabilities);
    const auto merge=EvaluatePresentedTransition(mergePlan,pie,bar,.55,
        TransitionStrategySelection::RegionMorph,liquid);
    Require(merge.valid&&merge.appearanceApplied&&
            merge.elements.size()==mergePlan.correspondence.edges.size(),
        "Liquid merge must preserve deterministic convergence branches");
    const auto collapsePlan=ResolveUniversalVisualTransition(
        bar.capabilities,scatter.capabilities);
    const auto collapse=EvaluatePresentedTransition(collapsePlan,bar,scatter,.4,
        TransitionStrategySelection::Collapse,liquid);
    const auto expandPlan=ResolveUniversalVisualTransition(
        scatter.capabilities,bar.capabilities);
    const auto expand=EvaluatePresentedTransition(expandPlan,scatter,bar,.6,
        TransitionStrategySelection::Expand,liquid);
    Require(collapse.valid&&collapse.appearanceApplied&&expand.valid&&
            expand.appearanceApplied,
        "Collapse and Expand must support the same bounded Liquid region pass");
    const auto directPlan=ResolveUniversalVisualTransition(
        bar.capabilities,function.capabilities);
    const auto direct=EvaluatePresentedTransition(directPlan,bar,function,.3,
        TransitionStrategySelection::DirectReassemble,liquid);
    Require(direct.valid&&direct.appearanceApplied,
        "Direct Reassemble region phase must support Liquid appearance");

    const auto before=EvaluatePresentedTransition(mergePlan,pie,bar,.49,
        TransitionStrategySelection::RegionMorph,liquid);
    const auto after=EvaluatePresentedTransition(mergePlan,pie,bar,.51,
        TransitionStrategySelection::RegionMorph,liquid);
    Require(before.valid&&after.valid&&GeometryDelta(before,after)<5.0,
        "Liquid temporal propagation must remain continuous around split/merge events");
}
}

int main(){TestBarPieSplit();TestMergeAndPositionEndpoints();
    TestCurveDirectAndCrossfadeFallback();TestPositionCurveCollapseExpand();
    TestConnectDisconnect();TestTypedStrategySelection();
    TestContextualAutomaticAndModes();
    TestLiquidAppearance();TestLiquidFallbackAndQualityBounds();
    TestLiquidMergeCollapseExpandAndDirect();
    std::cout<<"CrossVisualTransitionRuntimeTests PASS\n";}
