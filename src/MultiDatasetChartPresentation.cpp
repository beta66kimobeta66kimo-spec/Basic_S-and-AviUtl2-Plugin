#include "MultiDatasetChartPresentation.h"
#include "DataViewPresentation.h"

#include <algorithm>
#include <cmath>

namespace DataModel
{
namespace
{
bool Has(std::span<const MultiDatasetPresentationMode> values,
    MultiDatasetPresentationMode value)
{return std::find(values.begin(),values.end(),value)!=values.end();}
bool SameCategories(const ResolvedChartPresentation& a,
    const ResolvedChartPresentation& b)
{
    if(a.categories.size()!=b.categories.size())return false;
    for(std::size_t i=0;i<a.categories.size();++i)
        if(a.categories[i].sourceCategoryId!=b.categories[i].sourceCategoryId)
            return false;
    return true;
}
bool ValidPositiveDenominators(const ResolvedChartPresentation& value)
{
    double total=0.0;bool any=false;
    for(const auto& series:value.series)
        for(const auto& cell:series.alignedValues)
            if(cell.status==ResolvedChartValueStatus::Finite)
            {
                if(!std::isfinite(cell.value)||cell.value<0.0)return false;
                total+=cell.value;any=true;
            }
    return any&&total>0.0;
}
ResolvedChartPresentation CombineIndependentSources(
    const ResolvedMultiDatasetPresentation& source)
{
    ResolvedChartPresentation result=source.sources.front();
    result.categories.clear();result.series.clear();
    std::size_t totalCategories=0;
    for(const auto& presentation:source.sources)
        totalCategories+=presentation.categories.size();
    std::size_t categoryOffset=0;
    for(std::size_t sourceIndex=0;sourceIndex<source.sources.size();++sourceIndex)
    {
        const auto& presentation=source.sources[sourceIndex];
        const std::string prefix=source.datasetIds[sourceIndex].value+"\x1e";
        for(auto category:presentation.categories)
        {
            category.stableIdentity=prefix+category.stableIdentity;
            result.categories.push_back(std::move(category));
        }
        for(auto series:presentation.series)
        {
            std::vector<ResolvedChartValue> aligned(totalCategories);
            std::copy(series.alignedValues.begin(),series.alignedValues.end(),
                aligned.begin()+static_cast<std::ptrdiff_t>(categoryOffset));
            series.alignedValues=std::move(aligned);
            series.stableSeriesIdentity=prefix+series.stableSeriesIdentity;
            series.sourceResourceId=source.datasetIds[sourceIndex].value;
            series.displayName=source.datasetIds[sourceIndex].value+" - "+
                series.displayName;
            result.series.push_back(std::move(series));
        }
        categoryOffset+=presentation.categories.size();
    }
    result.status=ResolvedChartPresentationStatus::Ready;
    result.diagnostic.clear();return result;
}
ResolvedChartPresentation BuildDifference(
    const ResolvedMultiDatasetPresentation& source)
{
    ResolvedChartPresentation result;
    if(source.sources.size()!=2||source.sources[0].series.size()!=1||
        source.sources[1].series.size()!=1||
        !SameCategories(source.sources[0],source.sources[1]))
    {result.diagnostic="Difference requires exactly two aligned single-series sources.";return result;}
    result=source.sources[0];
    auto& output=result.series.front();
    const auto& right=source.sources[1].series.front();
    output.stableSeriesIdentity=source.datasetIds[0].value+"-"+
        source.datasetIds[1].value+":difference";
    output.sourceResourceId.reset();
    output.displayName=source.datasetIds[0].value+" - "+source.datasetIds[1].value;
    for(std::size_t index=0;index<output.alignedValues.size();++index)
    {
        auto& left=output.alignedValues[index];const auto& rhs=right.alignedValues[index];
        if(left.status==ResolvedChartValueStatus::Finite&&
            rhs.status==ResolvedChartValueStatus::Finite)
        {left.value-=rhs.value;left.sourceRowIds.insert(left.sourceRowIds.end(),
            rhs.sourceRowIds.begin(),rhs.sourceRowIds.end());}
        else if(left.status==ResolvedChartValueStatus::NonFiniteValue||
            rhs.status==ResolvedChartValueStatus::NonFiniteValue)
            left.status=ResolvedChartValueStatus::NonFiniteValue;
        else left.status=ResolvedChartValueStatus::MissingObservation;
    }
    result.yAxisDisplayName="Difference";result.status=
        ResolvedChartPresentationStatus::Ready;result.diagnostic.clear();return result;
}

std::vector<ResolvedChartPresentation> AlignCategoryUnion(
    const ResolvedMultiDatasetPresentation& source)
{
    std::vector<ResolvedChartCategory> categories;
    for(const auto& presentation:source.sources)
        for(const auto& category:presentation.categories)
            if(std::none_of(categories.begin(),categories.end(),
                [&](const auto& existing)
                {return existing.sourceCategoryId==category.sourceCategoryId;}))
                categories.push_back(category);
    std::vector<ResolvedChartPresentation> result;
    result.reserve(source.sources.size());
    for(auto presentation:source.sources)
    {
        const auto originalCategories=presentation.categories;
        for(auto& series:presentation.series)
        {
            const auto originalValues=series.alignedValues;
            series.alignedValues.assign(categories.size(),ResolvedChartValue{});
            for(std::size_t unionIndex=0;unionIndex<categories.size();++unionIndex)
            {
                const auto found=std::find_if(originalCategories.begin(),
                    originalCategories.end(),[&](const auto& candidate)
                    {return candidate.sourceCategoryId==
                        categories[unionIndex].sourceCategoryId;});
                if(found==originalCategories.end())continue;
                const auto sourceIndex=static_cast<std::size_t>(
                    std::distance(originalCategories.begin(),found));
                if(sourceIndex<originalValues.size())
                    series.alignedValues[unionIndex]=originalValues[sourceIndex];
            }
        }
        presentation.categories=categories;
        result.push_back(std::move(presentation));
    }
    return result;
}
}

ChartMultiDatasetCapability MultiDatasetCapabilityFor(ChartType type,int polarStyle)
{
    using M=MultiDatasetPresentationMode;
    switch(type)
    {
    case ChartType::Bar:return {type,{M::Grouped,M::Stacked,M::PercentStacked,
        M::Overlay,M::Faceted,M::CommonBins},false,true,true};
    case ChartType::Line:return {type,{M::Overlay,M::Faceted},true,true,true};
    case ChartType::Scatter:return {type,{M::Overlay,M::Faceted},false,true,true};
    case ChartType::Polar:return polarStyle==0?
        ChartMultiDatasetCapability{type,{M::SideBySidePies,M::ConcentricRings},true,true,true}:
        ChartMultiDatasetCapability{type,{M::Faceted},true,true,true};
    case ChartType::Area:case ChartType::StackedArea:return
        {type,{M::Overlay,M::Faceted,M::Stacked,M::PercentStacked},true,true,true};
    case ChartType::BoxPlot:return {type,{M::Faceted},false,true,true};
    case ChartType::Violin:return {type,{M::Grouped,M::Faceted},false,true,true};
    case ChartType::Heatmap:return {type,{M::Faceted,M::Difference},false,true,true};
    case ChartType::NormalDistribution:return {type,{M::Faceted},false,true,true};
    default:return {type,{},false,false,false};
    }
}

ResolvedMultiDatasetPresentation ResolveMultiDatasetPresentation(
    const Application::DatasetRegistry& registry,ChartType type,int polarStyle,
    MultiDatasetPresentationMode mode,
    std::span<const MultiDatasetSourceSelection> selections)
{
    ResolvedMultiDatasetPresentation result;result.chartType=type;result.mode=mode;
    if(selections.size()<2){result.diagnostic="Multi-Dataset presentation requires at least two explicit sources.";return result;}
    const auto capability=MultiDatasetCapabilityFor(type,polarStyle);
    if(!Has(capability.supportedModes,mode))
    {result.status=MultiDatasetResolutionStatus::UnsupportedMode;result.diagnostic="The selected chart family does not support this Multi-Dataset mode.";return result;}
    for(const auto& selection:selections)
    {
        const auto* record=registry.Resolve(selection.datasetId);
        if(!record){result.status=MultiDatasetResolutionStatus::MissingDataset;result.diagnostic="A selected DatasetId is unresolved.";return result;}
        auto presentation=ResolveDatasetChartView(record->dataset,
            selection.mapping,std::string(selection.datasetId.value));
        if(!presentation.IsReady())
        {result.status=MultiDatasetResolutionStatus::InvalidMapping;result.diagnostic=presentation.diagnostic;return result;}
        result.datasetIds.push_back(selection.datasetId);
        result.sourceLabels.push_back(record->displayName.empty()?
            std::wstring(selection.datasetId.value.begin(),
                selection.datasetId.value.end()):record->displayName);
        result.sources.push_back(std::move(presentation));
    }
    if(capability.requiresCompatibleUnits)
    {
        const auto unit=result.sources.front().yAxisUnit;
        if(std::any_of(result.sources.begin()+1,result.sources.end(),
            [&](const auto& value){return value.yAxisUnit!=unit;}))
        {result.status=MultiDatasetResolutionStatus::IncompatibleUnits;result.diagnostic="Compared value axes require identical explicit units.";return result;}
    }
    if(capability.requiresAlignedCategories&&
       mode!=MultiDatasetPresentationMode::Faceted&&type!=ChartType::Polar)
        for(std::size_t i=1;i<result.sources.size();++i)
            if(!SameCategories(result.sources.front(),result.sources[i]))
            {result.status=MultiDatasetResolutionStatus::UnalignedCategories;result.diagnostic="Category alignment requires equal stable category identities and order.";return result;}
    if(mode==MultiDatasetPresentationMode::PercentStacked||
       mode==MultiDatasetPresentationMode::SideBySidePies||
       mode==MultiDatasetPresentationMode::ConcentricRings)
        if(std::any_of(result.sources.begin(),result.sources.end(),
            [](const auto& value){return !ValidPositiveDenominators(value);}))
        {result.status=MultiDatasetResolutionStatus::InvalidPercentageDomain;result.diagnostic="Percentage and polar denominators require non-negative finite values and a positive total.";return result;}
    if(mode==MultiDatasetPresentationMode::CommonBins)
    {
        if(std::any_of(result.sources.begin(),result.sources.end(),[](const auto& value)
            {return value.resolvedMapping.histogramMode==DatasetHistogramMode::None;}))
        {result.status=MultiDatasetResolutionStatus::MissingCommonBins;
         result.diagnostic="Common-bin comparison requires Histogram mapping for every source.";return result;}
        const auto& edges=result.sources.front().resolvedMapping.histogramEdges;
        if(edges.size()<2||std::any_of(result.sources.begin()+1,result.sources.end(),
            [&](const auto& value){return value.resolvedMapping.histogramEdges!=edges;}))
        {result.status=MultiDatasetResolutionStatus::MissingCommonBins;result.diagnostic="Histogram overlay requires identical explicit bin edges.";return result;}
    }
    result.status=MultiDatasetResolutionStatus::Ready;return result;
}

ResolvedChartPresentation CombineAlignedMultiDatasetPresentation(
    const ResolvedMultiDatasetPresentation& source)
{
    ResolvedChartPresentation result;
    if(!source.IsReady()||source.sources.empty())
    {result.diagnostic=source.diagnostic.empty()?"Multi-Dataset presentation is not ready.":source.diagnostic;return result;}
    using M=MultiDatasetPresentationMode;
    if(source.mode!=M::Overlay&&source.mode!=M::Grouped&&
       source.mode!=M::Stacked&&source.mode!=M::PercentStacked&&
       source.mode!=M::CommonBins)
    {result.diagnostic="The selected Multi-Dataset mode requires a chart-family presentation adapter.";return result;}
    result=source.sources.front();result.series.clear();
    for(std::size_t index=0;index<source.sources.size();++index)
    {
        const auto& presentation=source.sources[index];
        if(!SameCategories(source.sources.front(),presentation))
        {result.status=ResolvedChartPresentationStatus::InvalidMapping;
         result.diagnostic="Cartesian Multi-Dataset rendering requires aligned stable category identities.";return result;}
        for(auto series:presentation.series)
        {
            const std::string dataset=source.datasetIds[index].value;
            series.stableSeriesIdentity=dataset+"\x1e"+series.stableSeriesIdentity;
            series.sourceResourceId=dataset;
            series.displayName=dataset+" - "+series.displayName;
            result.series.push_back(std::move(series));
        }
    }
    if(source.mode==M::PercentStacked)
        for(std::size_t category=0;category<result.categories.size();++category)
        {
            double denominator=0.0;
            for(const auto& series:result.series)
                if(category<series.alignedValues.size()&&
                   series.alignedValues[category].status==ResolvedChartValueStatus::Finite)
                    denominator+=series.alignedValues[category].value;
            if(!(denominator>0.0))
            {result.status=ResolvedChartPresentationStatus::InvalidMapping;
             result.diagnostic="100% stacking requires a positive denominator for every populated category.";return result;}
            for(auto& series:result.series)
                if(category<series.alignedValues.size()&&
                   series.alignedValues[category].status==ResolvedChartValueStatus::Finite)
                    series.alignedValues[category].value=
                        series.alignedValues[category].value/denominator*100.0;
        }
    if(source.mode==M::Stacked||source.mode==M::PercentStacked)
        result.resolvedMapping.barLayoutMode=DatasetBarLayoutMode::Stacked;
    else if(source.mode==M::Grouped)
        result.resolvedMapping.barLayoutMode=DatasetBarLayoutMode::Grouped;
    result.yAxisDisplayName=source.mode==M::PercentStacked?"Percent":"Value";
    if(source.mode==M::PercentStacked)result.yAxisUnit=std::string{"%"};
    result.status=ResolvedChartPresentationStatus::Ready;
    result.diagnostic.clear();return result;
}

ResolvedMultiDatasetRenderPlan BuildMultiDatasetRenderPlan(
    const ResolvedMultiDatasetPresentation& source)
{
    ResolvedMultiDatasetRenderPlan result;result.datasetIds=source.datasetIds;
    result.sourceLabels=source.sourceLabels;
    if(!source.IsReady()){result.status=source.status;result.diagnostic=source.diagnostic;return result;}
    using M=MultiDatasetPresentationMode;
    if(source.mode==M::Faceted)
    {result.adapter=MultiDatasetRenderAdapter::Faceted;
     result.presentations=source.sources;result.status=MultiDatasetResolutionStatus::Ready;return result;}
    if(source.mode==M::SideBySidePies)
    {result.adapter=MultiDatasetRenderAdapter::Faceted;
     result.presentations=AlignCategoryUnion(source);
     result.status=MultiDatasetResolutionStatus::Ready;return result;}
    if(source.mode==M::ConcentricRings)
    {result.adapter=MultiDatasetRenderAdapter::ConcentricRings;
     result.presentations=AlignCategoryUnion(source);
     result.status=MultiDatasetResolutionStatus::Ready;return result;}
    ResolvedChartPresentation combined;
    if(source.mode==M::Difference)combined=BuildDifference(source);
    else if(source.chartType==ChartType::Scatter&&source.mode==M::Overlay)
        combined=CombineIndependentSources(source);
    else if(source.chartType==ChartType::Violin&&source.mode==M::Grouped)
        combined=CombineIndependentSources(source);
    else combined=CombineAlignedMultiDatasetPresentation(source);
    if(!combined.IsReady())
    {result.status=source.mode==M::Difference?
        MultiDatasetResolutionStatus::AmbiguousDifference:
        MultiDatasetResolutionStatus::UnsupportedMode;
     result.diagnostic=combined.diagnostic;return result;}
    result.adapter=MultiDatasetRenderAdapter::Combined;
    result.presentations.push_back(std::move(combined));
    result.status=MultiDatasetResolutionStatus::Ready;return result;
}

MultiDatasetPolarGeometry BuildMultiDatasetPolarGeometry(
    const ResolvedMultiDatasetRenderPlan& plan,
    MultiDatasetPresentationMode mode,int width,int height,
    std::span<const Color> categoryColors,float startAngleDegrees,
    bool clockwise,bool borderEnabled,Color borderColor,float borderWidth,
    float topReserve)
{
    MultiDatasetPolarGeometry result;
    if(!plan.IsReady()||plan.presentations.size()!=plan.datasetIds.size()||
        (mode!=MultiDatasetPresentationMode::SideBySidePies&&
         mode!=MultiDatasetPresentationMode::ConcentricRings))
    {result.diagnostic="The polar render plan is invalid.";return result;}
    if(width<96||height<96)
    {result.diagnostic="The polar viewport is too small.";return result;}
    result.categories=plan.presentations.front().categories;
    const float direction=clockwise?1.0f:-1.0f;
    constexpr float pi=3.14159265358979323846f;
    constexpr float padding=12.0f;
    topReserve=(std::clamp)(topReserve,0.0f,
        static_cast<float>(height)*.3f);
    const float contentTop=padding+topReserve;
    constexpr float sourceLabelHeight=20.0f;
    constexpr float legendReserve=24.0f;
    const std::size_t count=plan.presentations.size();
    result.sources.reserve(count);
    const auto appendSectors=[&](MultiDatasetPolarSourceGeometry& geometry,
        const ResolvedChartPresentation& presentation)
    {
        if(presentation.series.empty())return false;
        const auto& values=presentation.series.front().alignedValues;
        double denominator=0.0;
        for(const auto& value:values)
            if(value.status==ResolvedChartValueStatus::Finite)
            {if(!std::isfinite(value.value)||value.value<0.0)return false;
             denominator+=value.value;}
        if(!(denominator>0.0))return false;
        float angle=startAngleDegrees*pi/180.0f;
        for(std::size_t index=0;index<result.categories.size();++index)
        {
            if(index>=values.size()||values[index].status!=
                    ResolvedChartValueStatus::Finite)continue;
            const float span=static_cast<float>(values[index].value/
                denominator*2.0*pi)*direction;
            if(std::abs(span)<=1.0e-7f)continue;
            const Color color=index<categoryColors.size()?categoryColors[index]:
                Color{1.0f,1.0f,1.0f,1.0f};
            geometry.sectors.push_back({angle,angle+span,
                geometry.innerRadius,geometry.outerRadius,color,borderEnabled,
                borderColor,(std::max)(0.0f,borderWidth)});
            angle+=span;
        }
        return !geometry.sectors.empty();
    };
    if(mode==MultiDatasetPresentationMode::SideBySidePies)
    {
        const float usableHeight=static_cast<float>(height)-padding*2.0f-
            topReserve-sourceLabelHeight-legendReserve;
        const float panelWidth=(static_cast<float>(width)-padding*2.0f)/
            static_cast<float>(count);
        for(std::size_t index=0;index<count;++index)
        {
            MultiDatasetPolarSourceGeometry geometry;
            geometry.datasetId=plan.datasetIds[index];
            geometry.sourceLabel=index<plan.sourceLabels.size()?
                plan.sourceLabels[index]:std::wstring(plan.datasetIds[index].value.begin(),
                    plan.datasetIds[index].value.end());
            geometry.viewportLeft=padding+panelWidth*static_cast<float>(index);
            geometry.viewportRight=padding+panelWidth*static_cast<float>(index+1);
            geometry.viewportTop=contentTop;
            geometry.viewportBottom=contentTop+usableHeight+sourceLabelHeight;
            geometry.centerX=(geometry.viewportLeft+geometry.viewportRight)*.5f;
            geometry.centerY=contentTop+sourceLabelHeight+usableHeight*.5f;
            geometry.labelX=geometry.centerX;geometry.labelY=geometry.viewportTop;
            geometry.outerRadius=(std::min)(panelWidth*.5f-padding,
                usableHeight*.5f-padding);
            geometry.innerRadius=0.0f;
            if(geometry.outerRadius<8.0f||
                !appendSectors(geometry,plan.presentations[index]))
            {result.diagnostic="A side-by-side Pie has no valid visible geometry.";
             result.sources.clear();return result;}
            result.sources.push_back(std::move(geometry));
        }
    }
    else
    {
        const float usableHeight=static_cast<float>(height)-padding*2.0f-
            topReserve-legendReserve;
        const float centerX=static_cast<float>(width)*.5f;
        const float centerY=contentTop+usableHeight*.5f;
        const float maximumRadius=(std::min)(
            static_cast<float>(width)*.5f-padding,usableHeight*.5f-padding);
        const float centerHole=(std::max)(8.0f,maximumRadius*.16f);
        const float available=maximumRadius-centerHole;
        const float gap=(std::min)(4.0f,available/
            (static_cast<float>(count)*8.0f));
        const float thickness=(available-gap*static_cast<float>(count-1))/
            static_cast<float>(count);
        if(thickness<3.0f)
        {result.diagnostic="The viewport cannot fit distinct concentric rings.";
         return result;}
        float outer=maximumRadius;
        for(std::size_t index=0;index<count;++index)
        {
            MultiDatasetPolarSourceGeometry geometry;
            geometry.datasetId=plan.datasetIds[index];
            geometry.sourceLabel=index<plan.sourceLabels.size()?
                plan.sourceLabels[index]:std::wstring(plan.datasetIds[index].value.begin(),
                    plan.datasetIds[index].value.end());
            geometry.viewportLeft=centerX-maximumRadius;
            geometry.viewportRight=centerX+maximumRadius;
            geometry.viewportTop=centerY-maximumRadius;
            geometry.viewportBottom=centerY+maximumRadius;
            geometry.centerX=centerX;geometry.centerY=centerY;
            geometry.labelX=static_cast<float>(width)-70.0f;
            geometry.labelY=contentTop+static_cast<float>(index)*15.0f;
            geometry.outerRadius=outer;
            geometry.innerRadius=outer-thickness;
            if(!appendSectors(geometry,plan.presentations[index]))
            {result.diagnostic="A concentric Pie source has no valid denominator.";
             result.sources.clear();return result;}
            result.sources.push_back(std::move(geometry));
            outer-=thickness+gap;
        }
    }
    result.status=MultiDatasetResolutionStatus::Ready;
    return result;
}
}
