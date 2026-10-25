#include "ExploratoryChart.h"

#include "ChartRenderer.h"
#include "DistributionFit.h"
#include "ExploratoryStatistics.h"
#include "TextRenderer.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
std::wstring Wide(std::string_view value)
{ return std::wstring(value.begin(), value.end()); }

std::vector<double> FiniteValues(const DataModel::ChartSeriesPresentation& series)
{
    std::vector<double> values;
    for (const auto& value : series.alignedValues)
        if (value.status == DataModel::ResolvedChartValueStatus::Finite &&
            std::isfinite(value.value)) values.push_back(value.value);
    return values;
}

float Map(double value, double minimum, double maximum, float start, float length)
{
    if (!(maximum > minimum)) return start + length * .5f;
    return start + static_cast<float>((value - minimum) / (maximum - minimum)) * length;
}
}

ViolinChartPresentation BuildViolinPresentation(
    const DataModel::ResolvedChartPresentation& source,
    KernelDensityBandwidthMode bandwidthMode, double manualBandwidth,
    std::size_t segments)
{
    ViolinChartPresentation result;
    if (!source.IsReady() || source.series.empty())
    { result.diagnostic = L"Violin Plot requires resolved numeric observations."; return result; }
    result.yMinimum = std::numeric_limits<double>::infinity();
    result.yMaximum = -std::numeric_limits<double>::infinity();
    for (const auto& series : source.series)
    {
        auto values = FiniteValues(series);
        const auto estimate = BuildKernelDensityEstimate(
            BuildDistributionObservationSet(values), bandwidthMode, manualBandwidth);
        const auto curve = SampleKernelDensity(estimate, segments);
        if (!estimate.valid || !curve.valid || !(curve.peakDensity > 0.0)) continue;
        ViolinPresentationGroup group;
        group.identity = series.stableSeriesIdentity;
        group.label = Wide(series.displayName);
        group.q1 = *CalculateLinearQuantile(values, .25);
        group.median = *CalculateLinearQuantile(values, .5);
        group.q3 = *CalculateLinearQuantile(values, .75);
        for (const auto& sample : curve.samples)
        {
            group.sampleY.push_back(sample.x);
            group.normalizedHalfWidth.push_back(sample.density / curve.peakDensity);
            result.yMinimum = (std::min)(result.yMinimum, sample.x);
            result.yMaximum = (std::max)(result.yMaximum, sample.x);
        }
        result.groups.push_back(std::move(group));
    }
    result.valid = !result.groups.empty() && result.yMaximum > result.yMinimum;
    if (!result.valid) result.diagnostic = L"No Violin group has a valid KDE.";
    return result;
}

CorrelationChartPresentation BuildCorrelationPresentation(
    const DataModel::ResolvedChartPresentation& source)
{
    CorrelationChartPresentation result;
    if (!source.IsReady() || source.series.empty())
    { result.diagnostic = L"Correlation requires resolved numeric series."; return result; }
    const auto n = source.series.size();
    result.cells.resize(n * n);
    for (const auto& series : source.series) result.labels.push_back(Wide(series.displayName));
    for (std::size_t a = 0; a < n; ++a)
        for (std::size_t b = a; b < n; ++b)
        {
            const auto countValues = (std::min)(source.series[a].alignedValues.size(),
                source.series[b].alignedValues.size());
            std::vector<std::pair<double, double>> pairs;
            pairs.reserve(countValues);
            for (std::size_t i=0; i<countValues; ++i)
            {
                const auto& va=source.series[a].alignedValues[i];
                const auto& vb=source.series[b].alignedValues[i];
                if (va.status != DataModel::ResolvedChartValueStatus::Finite ||
                    vb.status != DataModel::ResolvedChartValueStatus::Finite) continue;
                pairs.emplace_back(va.value, vb.value);
            }
            const auto correlation = DataModel::ComputePearsonFromFinitePairs(
                pairs, countValues);
            CorrelationChartCell cell;
            cell.pairedCount=correlation.provenance.validObservationCount;
            cell.valid=correlation.IsReady();
            if (cell.valid) cell.coefficient=correlation.coefficient;
            result.cells[a*n+b]=cell; result.cells[b*n+a]=cell;
        }
    result.valid=true;
    return result;
}

ErrorBarChartPresentation BuildErrorBarPresentation(
    const DataModel::ResolvedChartPresentation& source)
{
    ErrorBarChartPresentation result;
    if (!source.IsReady() || source.series.size() != 3)
    { result.diagnostic=L"Error Bar requires exactly central, lower, and upper series."; return result; }
    for (std::size_t i=0; i<source.categories.size(); ++i)
    {
        const auto& c=source.series[0].alignedValues[i];
        const auto& l=source.series[1].alignedValues[i];
        const auto& u=source.series[2].alignedValues[i];
        if (c.status!=DataModel::ResolvedChartValueStatus::Finite ||
            l.status!=DataModel::ResolvedChartValueStatus::Finite ||
            u.status!=DataModel::ResolvedChartValueStatus::Finite) continue;
        if (l.value>c.value || c.value>u.value)
        { result.diagnostic=L"Every error interval must satisfy lower <= central <= upper."; return result; }
        result.observations.push_back({source.categories[i].numericX.value_or(
            static_cast<double>(i)),c.value,l.value,u.value,
            Wide(source.categories[i].displayLabel)});
    }
    result.valid=!result.observations.empty();
    if(!result.valid && result.diagnostic.empty()) result.diagnostic=L"No finite error intervals are available.";
    return result;
}

void ViolinChart::SetPresentation(ViolinChartPresentation value){presentation_=std::move(value);}
void ViolinChart::SetStyle(Color fill,Color stroke,float width,float opacity,
    float strokeWidth)
{fill_=fill;stroke_=stroke;width_=(std::clamp)(width,.1f,1.f);
 fill_.a=(std::clamp)(opacity,0.f,1.f);
 strokeWidth_=(std::clamp)(strokeWidth,.1f,20.f);}
void ViolinChart::DrawChart(ChartRenderer& renderer)
{
    if(!presentation_.valid)return;
    const float groupWidth=plotArea.width/static_cast<float>(presentation_.groups.size());
    for(std::size_t g=0;g<presentation_.groups.size();++g)
    {
        const auto& group=presentation_.groups[g];
        const float local=renderer.GetRenderState().GetItemProgress(
            g,presentation_.groups.size());
        if(local<=0.0f)continue;
        Color groupFill=fill_;groupFill.a*=local;
        Color groupStroke=stroke_;groupStroke.a*=local;
        const float center=plotArea.x+(static_cast<float>(g)+.5f)*groupWidth;
        const float maxHalf=groupWidth*.5f*width_;
        for(std::size_t i=1;i<group.sampleY.size();++i)
        {
            const float y0=plotArea.y+plotArea.height-Map(group.sampleY[i-1],presentation_.yMinimum,presentation_.yMaximum,0,plotArea.height);
            const float y1=plotArea.y+plotArea.height-Map(group.sampleY[i],presentation_.yMinimum,presentation_.yMaximum,0,plotArea.height);
            const float w0=maxHalf*static_cast<float>(group.normalizedHalfWidth[i-1]);
            const float w1=maxHalf*static_cast<float>(group.normalizedHalfWidth[i]);
            renderer.DrawTriangle(center-w0,y0,center+w0,y0,center+w1,y1,groupFill);
            renderer.DrawTriangle(center-w0,y0,center+w1,y1,center-w1,y1,groupFill);
            renderer.DrawLine(center-w0,y0,center-w1,y1,strokeWidth_,groupStroke);
            renderer.DrawLine(center+w0,y0,center+w1,y1,strokeWidth_,groupStroke);
        }
        const float q1=plotArea.y+plotArea.height-Map(group.q1,presentation_.yMinimum,presentation_.yMaximum,0,plotArea.height);
        const float q3=plotArea.y+plotArea.height-Map(group.q3,presentation_.yMinimum,presentation_.yMaximum,0,plotArea.height);
        const float median=plotArea.y+plotArea.height-Map(group.median,presentation_.yMinimum,presentation_.yMaximum,0,plotArea.height);
        renderer.DrawLine(center,q1,center,q3,3.f,groupStroke);
        renderer.DrawLine(center-maxHalf*.35f,median,center+maxHalf*.35f,median,2.f,groupStroke);
        if(local>=.5f)if(auto* text=renderer.GetTextRenderBackend())
        { TextStyle style;style.fontSize=12;style.color=0x00FFFFFF;
          style.horizontalAlignment=TextHorizontalAlignment::Center;
          style.verticalAlignment=TextVerticalAlignment::Top;
          text->DrawFormalText({group.label,{center,plotArea.y+plotArea.height+4},style}); }
    }
}

void CorrelationMatrixChart::SetPresentation(CorrelationChartPresentation value){presentation_=std::move(value);}
void CorrelationMatrixChart::DrawChart(ChartRenderer& renderer)
{
    if(!presentation_.valid)return; const auto n=presentation_.labels.size();
    const float w=plotArea.width/static_cast<float>(n), h=plotArea.height/static_cast<float>(n);
    for(std::size_t r=0;r<n;++r)for(std::size_t c=0;c<n;++c)
    {
        const float local=renderer.GetRenderState().GetItemProgress(r*n+c,n*n);
        if(local<=0.0f)continue;
        const auto& cell=presentation_.cells[r*n+c];
        Color color{.32f,.32f,.34f,1.f};
        if(cell.valid){const float v=static_cast<float>((cell.coefficient+1.0)*.5);
            color={v, .25f+(1.f-std::abs(2.f*v-1.f))*.65f, 1.f-v,1.f};}
        color.a*=local;
        renderer.DrawRectangle(plotArea.x+c*w,plotArea.y+r*h,
            plotArea.x+(c+1)*w-1,plotArea.y+(r+1)*h-1,color);
    }
    if(auto* text=renderer.GetTextRenderBackend())
    {
        TextStyle label;label.fontSize=11;label.color=0x00FFFFFF;
        label.horizontalAlignment=TextHorizontalAlignment::Center;
        label.verticalAlignment=TextVerticalAlignment::Middle;
        for(std::size_t r=0;r<n;++r)for(std::size_t c=0;c<n;++c)
        {
            if(renderer.GetRenderState().GetItemProgress(r*n+c,n*n)<.5f)continue;
            const auto& cell=presentation_.cells[r*n+c];
            std::wstring value=cell.valid?std::to_wstring(cell.coefficient).substr(0,5):L"N/A";
            text->DrawFormalText({value,{plotArea.x+(c+.5f)*w,
                plotArea.y+(r+.5f)*h},label});
        }
        label.verticalAlignment=TextVerticalAlignment::Top;
        for(std::size_t c=0;c<n;++c)
            text->DrawFormalText({presentation_.labels[c],
                {plotArea.x+(c+.5f)*w,plotArea.y+plotArea.height+3},label});
        label.horizontalAlignment=TextHorizontalAlignment::Right;
        label.verticalAlignment=TextVerticalAlignment::Middle;
        for(std::size_t r=0;r<n;++r)
            text->DrawFormalText({presentation_.labels[r],
                {plotArea.x-5,plotArea.y+(r+.5f)*h},label});
    }
}

void ErrorBarChart::SetPresentation(ErrorBarChartPresentation value){presentation_=std::move(value);}
void ErrorBarChart::SetStyle(Color color,float width,float capSize,float markerSize)
{color_=color;width_=width;capSize_=capSize;markerSize_=markerSize;}
void ErrorBarChart::DrawChart(ChartRenderer& renderer)
{
    if(!presentation_.valid)return;
    double xMin=presentation_.observations.front().x,xMax=xMin,yMin=presentation_.observations.front().lower,yMax=presentation_.observations.front().upper;
    for(const auto& p:presentation_.observations){xMin=(std::min)(xMin,p.x);xMax=(std::max)(xMax,p.x);yMin=(std::min)(yMin,p.lower);yMax=(std::max)(yMax,p.upper);}
    if(xMax==xMin){xMin-=.5;xMax+=.5;} if(yMax==yMin){yMin-=.5;yMax+=.5;}
    for(const auto& p:presentation_.observations){const float x=Map(p.x,xMin,xMax,plotArea.x,plotArea.width);
        const float lo=plotArea.y+plotArea.height-Map(p.lower,yMin,yMax,0,plotArea.height);
        const float hi=plotArea.y+plotArea.height-Map(p.upper,yMin,yMax,0,plotArea.height);
        const float mid=plotArea.y+plotArea.height-Map(p.central,yMin,yMax,0,plotArea.height);
        renderer.DrawLine(x,lo,x,hi,width_,color_); renderer.DrawLine(x-capSize_,lo,x+capSize_,lo,width_,color_);
        renderer.DrawLine(x-capSize_,hi,x+capSize_,hi,width_,color_);
        renderer.DrawRectangle(x-markerSize_,mid-markerSize_,x+markerSize_,mid+markerSize_,color_);}
}
