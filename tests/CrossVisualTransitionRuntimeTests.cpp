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

double ClosedWidth(const CrossVisualTransitionFrame& frame)
{
    double result = 0.0;
    for (const auto& element : frame.elements)
    {
        if (!element.closed || element.points.empty()) continue;
        double left = element.points.front().x;
        double right = left;
        for (const auto point : element.points)
        {
            left = (std::min)(left, point.x);
            right = (std::max)(right, point.x);
        }
        result += right - left;
    }
    return result;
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
        auto region = Region(x0,.2,x0+.8/count,.9,
            0x00101010u+static_cast<std::uint32_t>(i));
        if (kind == VisualEndpointKind::Bar)
            region.anchor = {(region.boundary[0].x + region.boundary[1].x) * .5,
                region.boundary[0].y};
        result.elements.push_back(std::move(region));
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

TransitionGeometryInput Curve(VisualEndpointKind kind, std::size_t samples,
    std::size_t logicalElements)
{
    TransitionGeometryInput result;
    result.capabilities = DescribeVisualEndpoint(kind, logicalElements);
    for (std::size_t index = 0; index < samples; ++index)
    {
        const double x = samples <= 1 ? .5 :
            static_cast<double>(index) / (samples - 1);
        result.curve.push_back({x, .25 + .45 * x});
    }
    for (std::size_t index = 0; index < logicalElements; ++index)
    {
        const double ratio = logicalElements <= 1 ? .5 :
            static_cast<double>(index) / (logicalElements - 1);
        const std::size_t point = static_cast<std::size_t>(std::lround(
            ratio * static_cast<double>(samples - 1)));
        result.elements.push_back({{}, result.curve[point], 0x003769B9u});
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
    const auto distributionLine=ResolveUniversalVisualTransition(
        DescribeVisualEndpoint(VisualEndpointKind::NormalDistribution,1),
        line.capabilities);
    Require(BuildCompatibleTransitionModes(distributionLine)==
            std::vector<TransitionMode>{TransitionMode::ChartTransition},
        "Normal Distribution curve compatibility must not imply Function identity");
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
    Require(start.elements==EvaluatePresentedTransition(plan,source,target,0,
                TransitionStrategySelection::RegionMorph,{}).elements&&
            end.elements==EvaluatePresentedTransition(plan,source,target,1,
                TransitionStrategySelection::RegionMorph,{}).elements,
        "Liquid endpoints must remain exact Standard source/target geometry");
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
    const auto wideViewport = CalculateTransitionPreviewViewport(
        470,72,410,420,900,520,18);
    Require(wideViewport.IsValid()&&wideViewport.x==470&&
            wideViewport.y==72&&wideViewport.width==410&&
            wideViewport.height==420&&wideViewport.y+wideViewport.height<=502,
        "wide Transition Preview stays inside the visible viewport");
    const auto shortViewport = CalculateTransitionPreviewViewport(
        370,96,310,500,700,360,18);
    Require(shortViewport.IsValid()&&shortViewport.x==370&&
            shortViewport.width==310&&shortViewport.height==246&&
            shortViewport.y+shortViewport.height==342,
        "medium Transition Preview height clamps to a short client");
    const auto scrolledViewport = CalculateTransitionPreviewViewport(
        370,-140,310,400,700,360,18);
    Require(scrolledViewport.IsValid()&&scrolledViewport.y==18&&
            scrolledViewport.y+scrolledViewport.height<=342,
        "scrolled Transition Preview top clamps to the visible client");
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

void TestRepresentationBridgeRuntime()
{
    const auto bars = Regions(VisualEndpointKind::Bar, 6);
    const auto line = Curve(VisualEndpointKind::Line, 9, 6);
    const auto function = Curve(VisualEndpointKind::Function, 17, 1);
    const auto scatter = Anchors(VisualEndpointKind::Scatter, 4);
    for (const auto& source : {line, function, scatter})
    {
        const auto plan = ResolveUniversalVisualTransition(
            source.capabilities, bars.capabilities);
        const auto start = EvaluatePresentedTransition(plan, source, bars, 0.0,
            TransitionStrategySelection::Automatic, {});
        const auto mid = EvaluatePresentedTransition(plan, source, bars, .5,
            TransitionStrategySelection::Automatic, {});
        const auto end = EvaluatePresentedTransition(plan, source, bars, 1.0,
            TransitionStrategySelection::Automatic, {});
        Require(plan.bridge.kind == RepresentationBridgeKind::Extrude &&
                start.valid && mid.valid && end.valid &&
                end.elements.size() == bars.elements.size(),
            "Line/Function/Scatter to Bar share bounded Extrude runtime");
        Require(EvaluatePresentedTransition(plan, source, bars, .7,
                    TransitionStrategySelection::Automatic, {}).elements ==
                EvaluatePresentedTransition(plan, source, bars, .7,
                    TransitionStrategySelection::Automatic, {}).elements,
            "Extrude evaluation is stateless and deterministic");
    }
    const auto functionPlan = ResolveUniversalVisualTransition(
        function.capabilities, bars.capabilities);
    const auto functionMid = EvaluatePresentedTransition(functionPlan,
        function, bars, .2, TransitionStrategySelection::Automatic, {});
    Require(functionMid.valid && functionMid.elements.size() !=
                bars.elements.size() &&
            functionMid.elements.front().closed &&
            std::any_of(functionMid.elements.begin(), functionMid.elements.end(),
                [](const TransitionDrawElement& element) {
                    return !element.closed && element.points.size() >= 2;
                }),
        "one logical Function remains a coherent envelope before correspondence separation");

    for (const auto& target : {line, function, scatter})
    {
        const auto plan = ResolveUniversalVisualTransition(
            bars.capabilities, target.capabilities);
        const auto frame = EvaluatePresentedTransition(plan, bars, target, .5,
            TransitionStrategySelection::Automatic, {});
        Require(plan.bridge.kind == RepresentationBridgeKind::Absorb &&
                frame.valid,
            "Bar to Line/Function/Scatter shares Absorb runtime");
    }
    auto anchoredBars = bars;
    anchoredBars.elements.front().anchor = {
        (bars.elements.front().boundary[1].x +
            bars.elements.front().boundary[2].x) * .5,
        bars.elements.front().boundary[1].y};
    const auto anchoredPlan = ResolveUniversalVisualTransition(
        anchoredBars.capabilities, scatter.capabilities);
    const auto anchoredFrame = EvaluatePresentedTransition(anchoredPlan,
        anchoredBars, scatter, .5, TransitionStrategySelection::Automatic, {});
    Require(anchoredFrame.valid &&
            anchoredFrame.elements.front().points.front().y < .55,
        "Absorb contracts toward the Bar value anchor rather than centroid");

    const auto pie = Regions(VisualEndpointKind::Pie, 4);
    for (const auto pair : {std::pair<std::size_t, std::size_t>{1, 1},
             {1, 4}, {4, 1}, {4, 6}})
    {
        const auto from = Regions(VisualEndpointKind::Bar, pair.first);
        const auto to = Regions(VisualEndpointKind::Pie, pair.second);
        const auto plan = ResolveUniversalVisualTransition(
            from.capabilities, to.capabilities);
        const auto frame = EvaluatePresentedTransition(plan, from, to, .55,
            TransitionStrategySelection::Automatic, {});
        Require(plan.bridge.kind == RepresentationBridgeKind::Fuse &&
                frame.valid && frame.elements.size() ==
                    plan.correspondence.edges.size() &&
                frame.elements == EvaluatePresentedTransition(plan, from, to,
                    .55, TransitionStrategySelection::Automatic, {}).elements,
            "Fuse supports deterministic 1:1, 1:N, N:1 and N:M correspondence");
    }
    auto degenerate = Regions(VisualEndpointKind::Bar, 1);
    for (auto& point : degenerate.elements.front().boundary)
        point = degenerate.elements.front().anchor;
    const auto fallbackPlan = ResolveUniversalVisualTransition(
        degenerate.capabilities, pie.capabilities);
    Require(EvaluatePresentedTransition(fallbackPlan, degenerate, pie, .4,
                TransitionStrategySelection::Automatic, {}).valid,
        "degenerate Fuse geometry falls back safely instead of blanking");

    TransitionAppearanceSettings liquid;
    liquid.mode = TransitionAppearanceMode::Liquid;
    liquid.fluidity = .7;
    const auto standard = EvaluatePresentedTransition(functionPlan, function,
        bars, .5, TransitionStrategySelection::Automatic, {});
    const auto presented = EvaluatePresentedTransition(functionPlan, function,
        bars, .5, TransitionStrategySelection::Automatic, liquid);
    const auto standardMotion = ResolveTransitionMotionPlan(functionPlan,
        VisualTransitionStrategy::Expand, {});
    Require(standard.valid && presented.valid &&
            standardMotion.bridge == functionPlan.bridge,
        "Standard and Liquid consume the same immutable bridge/MotionPlan");
}

void TestCoherentSpatialInteractionRuntime()
{
    const auto function = Curve(VisualEndpointKind::Function, 17, 1);
    const auto bars = Regions(VisualEndpointKind::Bar, 6);
    const auto plan = ResolveUniversalVisualTransition(
        function.capabilities, bars.capabilities);
    const auto early = EvaluatePresentedTransition(plan, function, bars, .10,
        TransitionStrategySelection::Automatic, {});
    const auto middle = EvaluatePresentedTransition(plan, function, bars, .55,
        TransitionStrategySelection::Automatic, {});
    const auto late = EvaluatePresentedTransition(plan, function, bars, .90,
        TransitionStrategySelection::Automatic, {});
    Require(early.valid && early.elements.size() > bars.elements.size() &&
            early.elements.front().closed && !early.elements.back().closed,
        "early Function-to-Bar is a bounded ordered strip field with its live boundary");
    Require(middle.valid && late.valid &&
            ClosedWidth(early) > ClosedWidth(middle) &&
            ClosedWidth(middle) > ClosedWidth(late),
        "Bar gap ownership opens progressively without translucent branch overdraw");

    const auto reversePlan = ResolveUniversalVisualTransition(
        bars.capabilities, function.capabilities);
    const auto reverse = EvaluatePresentedTransition(reversePlan, bars,
        function, .72, TransitionStrategySelection::Automatic, {});
    Require(reverse.valid && reversePlan.spatialInteraction.kind ==
            SpatialInteractionKind::CoherentAbsorb,
        "reverse Bar-to-Function reuses coherent area absorption");
    Require(EvaluatePresentedTransition(plan, function, bars, .55,
                TransitionStrategySelection::Automatic, {}).elements ==
            middle.elements,
        "spatial interaction is stateless under repeated/random seek");

    TransitionMotionSettings direct;
    direct.profile = MotionProfile::Direct;
    direct.stagger = direct.travelArc = direct.settle = 0.0;
    TransitionMotionSettings expressive;
    expressive.profile = MotionProfile::Expressive;
    const auto directFrame = EvaluatePresentedTransition(plan, function, bars,
        .30, TransitionStrategySelection::Automatic, {}, direct);
    const auto expressiveFrame = EvaluatePresentedTransition(plan, function,
        bars, .30, TransitionStrategySelection::Automatic, {}, expressive);
    Require(directFrame.valid && expressiveFrame.valid &&
            ClosedWidth(directFrame) < ClosedWidth(expressiveFrame),
        "Direct opens ownership gaps sooner while Expressive preserves field cohesion");

    auto invalidCurve = function;
    invalidCurve.curve.resize(1);
    Require(EvaluatePresentedTransition(plan, invalidCurve, bars, .4,
                TransitionStrategySelection::Automatic, {}).valid,
        "invalid coherent curve input retains the safe pre-bridge fallback");

    const auto one = Anchors(VisualEndpointKind::Scatter, 1);
    const auto many = Anchors(VisualEndpointKind::Line, 4);
    const auto splitPlan = ResolveUniversalVisualTransition(
        one.capabilities, many.capabilities);
    TransitionMotionSettings settings;
    settings.profile = MotionProfile::Expressive;
    const auto splitEarly = EvaluatePresentedTransition(splitPlan, one, many,
        .12, TransitionStrategySelection::Connect, {}, settings);
    const auto splitLate = EvaluatePresentedTransition(splitPlan, one, many,
        .82, TransitionStrategySelection::Connect, {}, settings);
    Require(splitEarly.valid && splitLate.valid &&
            splitEarly.elements.size() >= 4 && splitLate.elements.size() >= 4,
        "point split keeps explicit branch identity");
    const double earlySpread = std::hypot(
        splitEarly.elements[0].points[0].x -
            splitEarly.elements[3].points[0].x,
        splitEarly.elements[0].points[0].y -
            splitEarly.elements[3].points[0].y);
    const double lateSpread = std::hypot(
        splitLate.elements[0].points[0].x -
            splitLate.elements[3].points[0].x,
        splitLate.elements[0].points[0].y -
            splitLate.elements[3].points[0].y);
    Require(earlySpread < lateSpread,
        "Expressive point split delays visual separation while preserving targets");

    const auto mergePlan = ResolveUniversalVisualTransition(
        many.capabilities, one.capabilities);
    const auto mergeEarly = EvaluatePresentedTransition(mergePlan, many, one,
        .12, TransitionStrategySelection::Disconnect, {}, settings);
    const auto mergeLate = EvaluatePresentedTransition(mergePlan, many, one,
        .82, TransitionStrategySelection::Disconnect, {}, settings);
    Require(mergeEarly.valid && mergeLate.valid &&
            mergeEarly.elements.size() >= 4 && mergeLate.elements.size() >= 4,
        "point merge preserves all source branches during convergence");
    const double mergeEarlySpread = std::hypot(
        mergeEarly.elements[0].points[0].x -
            mergeEarly.elements[3].points[0].x,
        mergeEarly.elements[0].points[0].y -
            mergeEarly.elements[3].points[0].y);
    const double mergeLateSpread = std::hypot(
        mergeLate.elements[0].points[0].x -
            mergeLate.elements[3].points[0].x,
        mergeLate.elements[0].points[0].y -
            mergeLate.elements[3].points[0].y);
    Require(mergeLateSpread < mergeEarlySpread,
        "N:1 branches converge progressively instead of disappearing");

    const auto pie = Regions(VisualEndpointKind::Pie, 6);
    const auto scatter = Anchors(VisualEndpointKind::Scatter, 4);
    Require(ResolveUniversalVisualTransition(pie.capabilities,
                scatter.capabilities).bridge.kind ==
            RepresentationBridgeKind::Absorb &&
            ResolveUniversalVisualTransition(scatter.capabilities,
                pie.capabilities).bridge.kind ==
            RepresentationBridgeKind::Extrude,
        "Pie and Scatter composition uses the same spatial bridge vocabulary");

    const auto oneRegion = Regions(VisualEndpointKind::Bar, 1);
    const auto manyRegions = Regions(VisualEndpointKind::Pie, 4);
    const auto fusePlan = ResolveUniversalVisualTransition(
        oneRegion.capabilities, manyRegions.capabilities);
    const auto fuseEarly = EvaluatePresentedTransition(fusePlan, oneRegion,
        manyRegions, .10, TransitionStrategySelection::Automatic, {});
    const auto fuseLate = EvaluatePresentedTransition(fusePlan, oneRegion,
        manyRegions, .85, TransitionStrategySelection::Automatic, {});
    Require(fuseEarly.valid && fuseLate.valid &&
            fuseEarly.elements.size() == fuseLate.elements.size() &&
            fuseEarly.elements[1].opacity < fuseLate.elements[1].opacity,
        "1:N SpatialFuse delays duplicate target ownership while preserving branches");
}

void TestContinuousAreaFieldGeometry()
{
    const auto function = Curve(VisualEndpointKind::Function, 19, 1);
    auto bars = Regions(VisualEndpointKind::Bar, 4);
    // Exercise both signs and a non-screen-edge custom baseline. The value
    // anchor, not rectangle winding or screen bottom, defines each side.
    bars.elements[0] = {{{0.00,.55},{0.00,.20},{0.20,.20},{0.20,.55}},
        {.10,.20},0x00112233u};
    bars.elements[1] = {{{0.25,.55},{0.25,.82},{0.45,.82},{0.45,.55}},
        {.35,.82},0x00223344u};
    bars.elements[2] = {{{0.50,.55},{0.50,.32},{0.70,.32},{0.70,.55}},
        {.60,.32},0x00334455u};
    bars.elements[3] = {{{0.75,.55},{0.75,.68},{0.95,.68},{0.95,.55}},
        {.85,.68},0x00445566u};
    const auto plan = ResolveUniversalVisualTransition(function.capabilities,
        bars.capabilities);
    const auto early = EvaluatePresentedTransition(plan, function, bars, .12,
        TransitionStrategySelection::Automatic, {});
    const auto middle = EvaluatePresentedTransition(plan, function, bars, .55,
        TransitionStrategySelection::Automatic, {});
    const auto late = EvaluatePresentedTransition(plan, function, bars, .90,
        TransitionStrategySelection::Automatic, {});
    Require(early.valid && middle.valid && late.valid &&
            early.elements.size() <= 65 && middle.elements.size() <= 65 &&
            late.elements.size() <= 65,
        "continuous field uses a strict bounded strip budget");
    for (const auto* frame : {&early, &middle, &late})
        for (const auto& element : frame->elements)
        {
            if (!element.closed) continue;
            Require(element.points.size() == 4 &&
                    element.points[0].x <= element.points[1].x + 1.0e-10 &&
                    std::abs(element.points[0].x - element.points[3].x) < .02 &&
                    std::abs(element.points[1].x - element.points[2].x) < .02,
                "each strip shares paired scalar-field parameters without diagonal closure fans");
        }
    Require(ClosedWidth(early) > ClosedWidth(middle) &&
            ClosedWidth(middle) > ClosedWidth(late),
        "target gaps are acquired only by the ownership mask");
    const auto end = EvaluatePresentedTransition(plan, function, bars, 1.0,
        TransitionStrategySelection::Automatic, {});
    Require(end.valid && end.elements.size() == bars.elements.size(),
        "continuous field terminates with only exact target regions");
    for (std::size_t index = 0; index < bars.elements.size(); ++index)
        Require(end.elements[index].points == bars.elements[index].boundary,
            "mixed-sign custom-baseline field preserves exact Bar geometry");

    const auto reversePlan = ResolveUniversalVisualTransition(
        bars.capabilities, function.capabilities);
    const auto reverseEarly = EvaluatePresentedTransition(reversePlan, bars,
        function, .15, TransitionStrategySelection::Automatic, {});
    const auto reverseMiddle = EvaluatePresentedTransition(reversePlan, bars,
        function, .55, TransitionStrategySelection::Automatic, {});
    const auto reverseLate = EvaluatePresentedTransition(reversePlan, bars,
        function, .85, TransitionStrategySelection::Automatic, {});
    Require(reverseEarly.valid && reverseMiddle.valid && reverseLate.valid &&
            ClosedWidth(reverseEarly) < ClosedWidth(reverseMiddle) &&
            ClosedWidth(reverseMiddle) < ClosedWidth(reverseLate) &&
            EvaluatePresentedTransition(reversePlan, bars, function, .55,
                TransitionStrategySelection::Automatic, {}).elements ==
                reverseMiddle.elements,
        "Bar-to-Function closes gaps before the continuous field collapses to the curve");

    auto unordered = function;
    std::swap(unordered.curve[3], unordered.curve[15]);
    Require(EvaluatePresentedTransition(plan, unordered, bars, .4,
                TransitionStrategySelection::Automatic, {}).valid,
        "unordered curves fail out of the field path into the safe bridge fallback");
}

void TestSpatialColorInteraction()
{
    auto one = Regions(VisualEndpointKind::Bar, 1);
    auto many = Regions(VisualEndpointKind::Pie, 4);
    one.elements[0].color = 0x00FF0000u;
    for (std::size_t index = 0; index < many.elements.size(); ++index)
        many.elements[index].color = 0x00000040u +
            static_cast<std::uint32_t>(index * 0x00003000u);
    const auto plan = ResolveUniversalVisualTransition(one.capabilities,
        many.capabilities);
    TransitionAppearanceSettings blend;
    blend.colorInteraction.mode = SpatialColorInteractionMode::Blend;
    const auto start = EvaluatePresentedTransition(plan, one, many, 0.0,
        TransitionStrategySelection::Automatic, blend);
    const auto middle = EvaluatePresentedTransition(plan, one, many, 0.45,
        TransitionStrategySelection::Automatic, blend);
    const auto end = EvaluatePresentedTransition(plan, one, many, 1.0,
        TransitionStrategySelection::Automatic, blend);
    Require(start.elements.front().color == one.elements.front().color &&
            end.elements.back().color == many.elements.back().color &&
            middle.elements.front().color != one.elements.front().color,
        "spatial color Blend preserves exact endpoints and mixes intermediate ownership");

    auto gradient = blend;
    gradient.colorInteraction.mode = SpatialColorInteractionMode::GradientFuse;
    const auto fused = EvaluatePresentedTransition(plan, one, many, 0.55,
        TransitionStrategySelection::Automatic, gradient);
    Require(fused.valid && fused.elements.size() <=
            plan.correspondence.edges.size() * 12,
        "GradientFuse uses bounded renderer-facing local sectors");
    Require(fused.elements == EvaluatePresentedTransition(plan, one, many,
                0.55, TransitionStrategySelection::Automatic, gradient).elements,
        "GradientFuse is deterministic under random/repeated seek");

    const auto reversePlan = ResolveUniversalVisualTransition(
        many.capabilities, one.capabilities);
    const auto merging = EvaluatePresentedTransition(reversePlan, many, one,
        0.55, TransitionStrategySelection::Automatic, gradient);
    Require(merging.valid && merging.elements.size() <=
            reversePlan.correspondence.edges.size() * 12,
        "N:1 colors converge through the same bounded correspondence-aware pass");

    auto onePoint = Anchors(VisualEndpointKind::Scatter, 1);
    auto manyPoints = Anchors(VisualEndpointKind::Line, 4);
    onePoint.elements[0].color = 0x00FF0000u;
    for (std::size_t index = 0; index < manyPoints.elements.size(); ++index)
        manyPoints.elements[index].color = 0x000000FFu +
            static_cast<std::uint32_t>(index << 8);
    const auto pointPlan = ResolveUniversalVisualTransition(
        onePoint.capabilities, manyPoints.capabilities);
    const auto pointEarly = EvaluatePresentedTransition(pointPlan, onePoint,
        manyPoints, .1, TransitionStrategySelection::Connect, blend);
    const auto pointLate = EvaluatePresentedTransition(pointPlan, onePoint,
        manyPoints, .85, TransitionStrategySelection::Connect, blend);
    Require(pointEarly.valid && pointLate.valid &&
            pointEarly.elements.front().color !=
                manyPoints.elements.front().color &&
            pointLate.elements.front().color != onePoint.elements.front().color,
        "point 1:N keeps shared source influence early and differentiates toward targets late");

    auto none = blend;
    none.colorInteraction.mode = SpatialColorInteractionMode::None;
    TransitionMotionSettings balancedMotion;
    const auto balancedPlan = ResolveTransitionMotionPlan(plan,
        VisualTransitionStrategy::RegionMorph, balancedMotion);
    Require(EvaluatePresentedTransition(plan, one, many, .55,
                TransitionStrategySelection::Automatic, none,
                balancedMotion).elements ==
            EvaluateCrossVisualTransition(plan, one, many, .55,
                VisualTransitionStrategy::RegionMorph,
                balancedPlan).elements,
        "Color interaction None preserves the existing presented colors");
}

void TestPieRoseRadialCompatibility()
{
    const auto pie = Regions(VisualEndpointKind::Pie, 4);
    const auto rose = Regions(VisualEndpointKind::Rose, 6);
    for (const auto pair : {std::pair{pie, rose}, std::pair{rose, pie}})
    {
        const auto plan = ResolveUniversalVisualTransition(
            pair.first.capabilities, pair.second.capabilities);
        const auto start = EvaluatePresentedTransition(plan, pair.first,
            pair.second, 0.0, TransitionStrategySelection::Automatic, {});
        const auto middle = EvaluatePresentedTransition(plan, pair.first,
            pair.second, .5, TransitionStrategySelection::Automatic, {});
        const auto end = EvaluatePresentedTransition(plan, pair.first,
            pair.second, 1.0, TransitionStrategySelection::Automatic, {});
        Require(plan.bridge.kind == RepresentationBridgeKind::Fuse &&
                plan.spatialInteraction.kind == SpatialInteractionKind::SpatialFuse &&
                plan.Supports(VisualTransitionStrategy::RegionMorph) &&
                start.valid && middle.valid && end.valid,
            "Pie/Rose semantic subtypes share generic radial Region/SpatialFuse capability");
        Require(middle.elements == EvaluatePresentedTransition(plan,
                    pair.first, pair.second, .5,
                    TransitionStrategySelection::Automatic, {}).elements,
            "Pie/Rose unequal-cardinality seek remains deterministic");
    }
    TransitionAppearanceSettings liquid;
    liquid.mode = TransitionAppearanceMode::Liquid;
    const auto plan = ResolveUniversalVisualTransition(pie.capabilities,
        rose.capabilities);
    const auto standard = EvaluatePresentedTransition(plan, pie, rose, .6,
        TransitionStrategySelection::Automatic, {});
    const auto presented = EvaluatePresentedTransition(plan, pie, rose, .6,
        TransitionStrategySelection::Automatic, liquid);
    Require(standard.valid && presented.valid && presented.appearanceApplied,
        "Standard and Liquid consume the same Pie/Rose SpatialFuse mapping");
}

void TestStructuredHeatmapAndBoxPlotRuntime()
{
    auto heatmapA = Regions(VisualEndpointKind::Heatmap, 6);
    auto heatmapB = Regions(VisualEndpointKind::Heatmap, 6);
    heatmapA.capabilities.structurePrimary =
        heatmapB.capabilities.structurePrimary = 2;
    heatmapA.capabilities.structureSecondary =
        heatmapB.capabilities.structureSecondary = 3;
    for (std::size_t index = 0; index < heatmapB.elements.size(); ++index)
        heatmapB.elements[index].color = 0x00001000u +
            static_cast<std::uint32_t>(index);
    const auto heatmapPlan = ResolveUniversalVisualTransition(
        heatmapA.capabilities, heatmapB.capabilities);
    const auto heatmapFrame = EvaluateCrossVisualTransition(heatmapPlan,
        heatmapA, heatmapB, .5, VisualTransitionStrategy::RegionMorph);
    Require(heatmapFrame.valid && heatmapFrame.elements.size() == 6 &&
            heatmapFrame.elements == EvaluateCrossVisualTransition(heatmapPlan,
                heatmapA, heatmapB, .5,
                VisualTransitionStrategy::RegionMorph).elements,
        "same-grid Heatmap morph is deterministic and preserves every cell");

    auto changedGrid = heatmapB;
    changedGrid.capabilities.structurePrimary = 3;
    changedGrid.capabilities.structureSecondary = 2;
    const auto changedPlan = ResolveUniversalVisualTransition(
        heatmapA.capabilities, changedGrid.capabilities);
    Require(changedPlan.IsValid() &&
            !changedPlan.Supports(VisualTransitionStrategy::RegionMorph) &&
            changedPlan.Supports(VisualTransitionStrategy::Crossfade),
        "different Heatmap grids remain explicit safe fallback");

    auto boxA = Regions(VisualEndpointKind::BoxPlot, 6);
    auto boxB = Regions(VisualEndpointKind::BoxPlot, 6);
    boxA.capabilities.structurePrimary = boxB.capabilities.structurePrimary = 1;
    const auto boxPlan = ResolveUniversalVisualTransition(
        boxA.capabilities, boxB.capabilities);
    const auto boxFrame = EvaluateCrossVisualTransition(boxPlan, boxA, boxB,
        .5, VisualTransitionStrategy::RegionMorph);
    Require(boxFrame.valid && boxFrame.elements.size() == 6,
        "Box Plot component schema morphs one-to-one without recomputing statistics");
}
}

int main(){TestBarPieSplit();TestMergeAndPositionEndpoints();
    TestCurveDirectAndCrossfadeFallback();TestPositionCurveCollapseExpand();
    TestConnectDisconnect();TestTypedStrategySelection();
    TestContextualAutomaticAndModes();
    TestLiquidAppearance();TestLiquidFallbackAndQualityBounds();
    TestLiquidMergeCollapseExpandAndDirect();
    TestRepresentationBridgeRuntime();
    TestCoherentSpatialInteractionRuntime();
    TestContinuousAreaFieldGeometry();
    TestSpatialColorInteraction();
    TestPieRoseRadialCompatibility();
    TestStructuredHeatmapAndBoxPlotRuntime();
    std::cout<<"CrossVisualTransitionRuntimeTests PASS\n";}
