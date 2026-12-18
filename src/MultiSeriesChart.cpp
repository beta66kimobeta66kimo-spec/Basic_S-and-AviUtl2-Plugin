#include "MultiSeriesChart.h"

#include "Animation/AnimatedLineGeometry.h"
#include "ChartRenderer.h"
#include "ExplicitXAxisLabels.h"
#include "RectShape.h"
#include "TextRenderer.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <charconv>

namespace
{
bool Finite(const DataModel::ResolvedChartValue& value) noexcept
{ return value.status == DataModel::ResolvedChartValueStatus::Finite &&
    std::isfinite(value.value); }
}

std::uint32_t ResolveMultiSeriesLegendTextColor(const Color& background,
    const AxisPresentationStyle& axis) noexcept
{
    if (!axis.followAxisColorForLabels) return axis.labelColor;
    const float luminance = .2126f * background.r + .7152f * background.g +
        .0722f * background.b;
    return luminance > .52f ? 0x00181818u : 0x00FFFFFFu;
}

MultiSeriesChart::MultiSeriesChart(MultiSeriesChartKind kind) : kind_(kind)
{
    padding = WithNumericYAxisLabelMargin(padding);
    grid_ = std::make_shared<Grid>();
    xAxis_ = std::make_shared<Axis>();
    yAxis_ = std::make_shared<Axis>();
    AddComponent(grid_); AddComponent(xAxis_); AddComponent(yAxis_);
}

void MultiSeriesChart::SetPresentation(
    DataModel::ResolvedChartPresentation presentation,
    std::vector<Color> colors)
{
    presentation_ = std::move(presentation);
    colors_ = std::move(colors);
}

void MultiSeriesChart::SetMarker(MarkerShape shape, float size, bool visible)
{ markerShape_ = shape; markerSize_ = size; markerVisible_ = visible; }
void MultiSeriesChart::SetLineWidth(float value) { lineWidth_ = value; }
void MultiSeriesChart::SetAreaStyle(float fillOpacity, float strokeOpacity,
    float strokeWidth)
{
    areaFillOpacity_ = (std::clamp)(fillOpacity, 0.0f, 1.0f);
    areaStrokeOpacity_ = (std::clamp)(strokeOpacity, 0.0f, 1.0f);
    lineWidth_ = (std::max)(0.0f, strokeWidth);
}
void MultiSeriesChart::SetBarSpacing(float value) { barSpacing_ = value; }
void MultiSeriesChart::SetSeriesStyles(std::vector<MultiSeriesVisualStyle> value)
{ seriesStyles_ = std::move(value); }
void MultiSeriesChart::SetLegendStyle(MultiSeriesLegendPosition position,
    float textSize,float swatchSize)
{
    legendPosition_=position;legendTextSize_=(std::clamp)(textSize,8.0f,72.0f);
    legendSwatchSize_=(std::clamp)(swatchSize,4.0f,48.0f);
}
void MultiSeriesChart::SetHeading(std::wstring title,std::wstring subtitle,
    float titleSize,float subtitleSize,std::uint32_t titleColor,
    std::uint32_t subtitleColor,float outerPadding)
{
    title_=std::move(title);subtitle_=std::move(subtitle);
    titleSize_=(std::clamp)(titleSize,8.0f,96.0f);
    subtitleSize_=(std::clamp)(subtitleSize,8.0f,72.0f);
    titleColor_=titleColor;subtitleColor_=subtitleColor;
    outerPadding_=(std::clamp)(outerPadding,0.0f,100.0f);
}

const MultiSeriesVisualStyle* MultiSeriesChart::StyleFor(
    const DataModel::ChartSeriesPresentation& series) const noexcept
{
    const auto found=std::find_if(seriesStyles_.begin(),seriesStyles_.end(),
        [&](const auto& style)
        {return style.stableSeriesIdentity==series.stableSeriesIdentity;});
    return found==seriesStyles_.end()?nullptr:&*found;
}

float MultiSeriesChart::CategoryX(std::size_t index) const noexcept
{
    const auto count = presentation_.categories.size();
    if (count == 0) return plotArea.x;
    if (kind_ == MultiSeriesChartKind::Bar)
        return plotArea.x + (static_cast<float>(index) + 0.5f) *
            plotArea.width / static_cast<float>(count);
    if (count == 1) return plotArea.x + plotArea.width * 0.5f;
    return plotArea.x + static_cast<float>(index) * plotArea.width /
        static_cast<float>(count - 1);
}

float MultiSeriesChart::NumericX(double value) const noexcept
{
    if (!numericX_ || !(xMaximum_ > xMinimum_)) return plotArea.x;
    return plotArea.x + static_cast<float>((value - xMinimum_) /
        (xMaximum_ - xMinimum_)) * plotArea.width;
}

void MultiSeriesChart::LayoutComponents()
{
    if(visibleRange&&plotArea.height>48){plotArea.y+=20;plotArea.height-=20;}
    grid_->SetBounds(plotArea);
    const bool baselineChart = kind_ == MultiSeriesChartKind::Bar ||
        kind_ == MultiSeriesChartKind::Area ||
        kind_ == MultiSeriesChartKind::StackedArea;
    double low = baselineChart ? 0.0 :
        std::numeric_limits<double>::infinity();
    double high = baselineChart ? 0.0 :
        -std::numeric_limits<double>::infinity();
    if (kind_ == MultiSeriesChartKind::StackedArea ||
        (kind_ == MultiSeriesChartKind::Bar &&
         presentation_.resolvedMapping.barLayoutMode ==
            DataModel::DatasetBarLayoutMode::Stacked))
    {
        for (std::size_t category = 0;
            category < presentation_.categories.size(); ++category)
        {
            double negative = 0.0, positive = 0.0;
            for (const auto& series : presentation_.series)
                if(!StyleFor(series)||StyleFor(series)->visible)
                if (category < series.alignedValues.size() &&
                    Finite(series.alignedValues[category]))
                {
                    const double value = series.alignedValues[category].value;
                    (value < 0.0 ? negative : positive) += value;
                }
            low = (std::min)(low, negative);
            high = (std::max)(high, positive);
        }
    }
    else
        for (const auto& series : presentation_.series)
        {
            if(const auto* style=StyleFor(series);style&&!style->visible)continue;
            for (const auto& value : series.alignedValues)
                if (Finite(value)) { low = (std::min)(low, value.value);
                    high = (std::max)(high, value.value); }
        }
    if (!std::isfinite(low) || !std::isfinite(high)) { low = 0.0; high = 1.0; }
    if (!(high > low)) { low -= 0.5; high += 0.5; }
    if(visibleRange){low=visibleRange->bottom;high=visibleRange->top;}
    scale_.SetRange(static_cast<float>(low), static_cast<float>(high));
    scale_.SetArea(plotArea.y, plotArea.height);
    yLayout_ = BuildNumericYAxisTicks(scale_, plotArea,
        (std::max)(2, grid_->GetRows() + 1));
    ApplyNumericYAxisGeometry(yLayout_, *grid_, *yAxis_);

    numericX_ = !presentation_.categories.empty() &&
        std::all_of(presentation_.categories.begin(),
            presentation_.categories.end(), [](const auto& category)
            { return category.numericX && std::isfinite(*category.numericX); });
    if (numericX_)
    {
        xMinimum_ = xMaximum_ = *presentation_.categories.front().numericX;
        for (const auto& category : presentation_.categories)
        { xMinimum_ = (std::min)(xMinimum_, *category.numericX);
          xMaximum_ = (std::max)(xMaximum_, *category.numericX); }
        if (!(xMaximum_ > xMinimum_)) { xMinimum_ -= .5; xMaximum_ += .5; }
    }
    if(visibleRange){xMinimum_=visibleRange->left;xMaximum_=visibleRange->right;}
    ConfigureAxisPlacement(*xAxis_, *yAxis_, low, high,
        numericX_ ? xMinimum_ : 0.0,
        numericX_ ? xMaximum_ : static_cast<double>(
            presentation_.categories.empty() ? 0 : presentation_.categories.size() - 1));
}

// Measurement and drawing must visit exactly the same tick labels.
static std::size_t VisibleLabelStride(std::size_t count)
{
    return count > 12 ? (count + 11) / 12 : 1;
}

void MultiSeriesChart::PrepareAxisTextLayout(ChartRenderer& renderer)
{
    std::vector<std::wstring> xLabels, yLabels;
    const auto stride = VisibleLabelStride(presentation_.categories.size());
    for (std::size_t i = 0; i < presentation_.categories.size(); i += stride)
        xLabels.push_back(Utf8AxisLabel(presentation_.categories[i].displayLabel));
    for (const auto& tick : yLayout_.visibleTicks)
        yLabels.push_back(Utf8AxisLabel(tick.label));
    ConfigureAxisTextLayout(renderer, xLabels, yLabels, *xAxis_, *yAxis_);
    legendColumnWidth_ = 0.0f;
    legendRowsPerColumn_ = 1;
    if (IsLegendVisible())
        if (auto* text = renderer.GetTextRenderBackend())
        {
            TextStyle style;
            style.fontSize = legendTextSize_;
            for (const auto& series : presentation_.series)
            {
                if(!StyleFor(series)||StyleFor(series)->visible)
                    legendColumnWidth_ = (std::max)(legendColumnWidth_,
                        text->MeasureText(Utf8AxisLabel(series.displayName),
                            style).width);
            }
            const float rowHeight=(std::max)(legendTextSize_+8.0f,
                legendSwatchSize_+8.0f);
            const auto position=legendPosition_==MultiSeriesLegendPosition::Automatic
                ?MultiSeriesLegendPosition::Right:legendPosition_;
            const std::size_t visibleCount=static_cast<std::size_t>(std::count_if(
                presentation_.series.begin(),presentation_.series.end(),
                [&](const auto& series){const auto* value=StyleFor(series);
                    return !value||value->visible;}));
            if(position==MultiSeriesLegendPosition::Top||
                position==MultiSeriesLegendPosition::Bottom)
            {
                const std::size_t perRow=(std::max)(std::size_t{1},
                    static_cast<std::size_t>((std::max)(1.0f,width-outerPadding_*2)/
                        (std::max)(1.0f,legendColumnWidth_+legendSwatchSize_+22.0f)));
                const float requested=(visibleCount+perRow-1)/perRow*rowHeight+8.0f;
                if(position==MultiSeriesLegendPosition::Top)
                    padding.top+=requested;
                else padding.bottom+=requested;
                legendRowsPerColumn_=perRow;
                return;
            }
            legendRowsPerColumn_ = (std::max)(std::size_t{1},
                static_cast<std::size_t>((std::max)(rowHeight,
                    height - padding.top - padding.bottom) / rowHeight));
            const std::size_t columns = (visibleCount +
                legendRowsPerColumn_ - 1) / legendRowsPerColumn_;
            const float requested = static_cast<float>(columns) *
                (legendColumnWidth_ + legendSwatchSize_ + 22.0f) + 12.0f;
            if(position==MultiSeriesLegendPosition::Left)
                padding.left+=(std::min)(requested,width*.48f);
            else padding.right+=(std::min)(requested,width*.48f);
        }
}

void MultiSeriesChart::DrawChart(ChartRenderer& renderer)
{
    const auto& animation = renderer.GetRenderState();
    const std::size_t categoryCount = presentation_.categories.size();
    const std::size_t seriesCount = presentation_.series.size();
    if (categoryCount == 0 || seriesCount == 0) return;
    const auto colorFor = [&](std::size_t index)
    {const auto* style=StyleFor(presentation_.series[index]);
     return style?style->strokeColor:(colors_.empty()?Colors::White:
        colors_[index%colors_.size()]);};
    const auto drawSeriesLine=[&](float x0,float y0,float x1,float y1,
        float thickness,Color color,int pattern)
    {
        if(visibleRange){
            Rendering::VisibleRange box{plotArea.x,plotArea.x+plotArea.width,plotArea.y,plotArea.y+plotArea.height};
            double ax=x0,ay=y0,bx=x1,by=y1;
            if(!box.clip(ax,ay,bx,by))return;
            x0=float(ax);y0=float(ay);x1=float(bx);y1=float(by);
        }
        if(pattern<=0){renderer.DrawLine(x0,y0,x1,y1,thickness,color);return;}
        const float dx=x1-x0,dy=y1-y0,length=std::hypot(dx,dy);
        if(length<=0.001f)return;
        const float dash=pattern==1?8.0f:2.0f;
        const float gap=pattern==1?5.0f:4.0f;
        for(float offset=0.0f;offset<length;offset+=dash+gap)
        {
            const float end=(std::min)(length,offset+dash);
            renderer.DrawLine(x0+dx*(offset/length),y0+dy*(offset/length),
                x0+dx*(end/length),y0+dy*(end/length),thickness,color);
        }
    };
    const std::size_t visibleSeries=static_cast<std::size_t>(std::count_if(
        presentation_.series.begin(),presentation_.series.end(),
        [&](const auto& series){const auto* style=StyleFor(series);
            return !style||style->visible;}));
    if(visibleSeries==0)return;
    if (kind_ == MultiSeriesChartKind::Bar)
    {
        const float slot = plotArea.width / static_cast<float>(categoryCount);
        const bool stacked = presentation_.resolvedMapping.barLayoutMode ==
            DataModel::DatasetBarLayoutMode::Stacked;
        const bool histogram = presentation_.resolvedMapping.histogramMode !=
            DataModel::DatasetHistogramMode::None;
        const float groupWidth = histogram ? slot :
            (std::max)(1.0f, slot - barSpacing_);
        const float barWidth = stacked ? groupWidth :
            groupWidth / static_cast<float>(visibleSeries);
        const float baseline = scale_.ValueToY(0.0f);
        // A dense single series already has a one-pixel minimum bar width.
        // Keep its signed envelope per screen column only at rest. Leave
        // stacked totals, histogram bins and per-item animations untouched.
        const bool envelope = seriesCount == 1 && !stacked && !histogram &&
            slot > 0 && slot < .25f && animation.progress >= 1.0f;
        std::size_t low = categoryCount, high = categoryCount, next = 0;
        for (std::size_t category = 0; category < categoryCount; ++category)
        {
            if (envelope)
            {
                if (category == next)
                {
                    const auto& values = presentation_.series.front().alignedValues;
                    low = high = categoryCount;
                    const float pixel = std::floor((category + .5f) * slot);
                    while (next < categoryCount &&
                        std::floor((next + .5f) * slot) == pixel)
                    {
                        const auto index = next++;
                        if (index >= values.size() || !Finite(values[index])) continue;
                        if (low == categoryCount || values[index].value < values[low].value)
                            low = index;
                        if (high == categoryCount || values[index].value > values[high].value)
                            high = index;
                    }
                }
                if (category != low && category != high) continue;
            }
            double positive = 0.0, negative = 0.0;
            std::size_t visibleIndex=0;
            for (std::size_t seriesIndex = 0; seriesIndex < seriesCount; ++seriesIndex)
            {
                const auto& series = presentation_.series[seriesIndex];
                const auto* seriesStyle=StyleFor(series);
                if(seriesStyle&&!seriesStyle->visible)continue;
                if (category >= series.alignedValues.size() ||
                    !Finite(series.alignedValues[category])) continue;
                const auto progress = animation.GetItemProgress(category,
                    categoryCount);
                if (progress <= 0.0f) continue;
                const float value = static_cast<float>(
                    series.alignedValues[category].value);
                const double startValue = stacked
                    ? (value < 0.0f ? negative : positive) : 0.0;
                const double endValue = startValue + value;
                if (stacked)
                    (value < 0.0f ? negative : positive) = endValue;
                const double animatedEnd = animation.style ==
                    Animation::AnimationStyle::Grow
                    ? startValue + value * progress : endValue;
                const float startY = scale_.ValueToY(
                    static_cast<float>(startValue));
                const float endY = scale_.ValueToY(
                    static_cast<float>(animatedEnd));
                Color color = seriesStyle?seriesStyle->fillColor:colorFor(seriesIndex);
                if(seriesStyle)color.a*=seriesStyle->fillOpacity;
                color.a *= animation.GetItemAlpha(category, categoryCount);
                const float left = plotArea.x + category * slot +
                    (slot - groupWidth) * .5f +
                    (stacked ? 0.0f : visibleIndex * barWidth);
                float right = left + barWidth;
                if (animation.style == Animation::AnimationStyle::Sweep)
                {
                    if (animation.revealMode == Animation::RevealMode::Simultaneous)
                        right = (std::min)(right, plotArea.x +
                            plotArea.width * animation.progress);
                    else right = left + barWidth * progress;
                }
                if (right > left)
                    renderer.DrawRectangle(left,
                        (std::min)(stacked ? startY : baseline, endY), right,
                        (std::max)(stacked ? startY : baseline, endY), color);
                ++visibleIndex;
            }
        }
    }
    else if (kind_ == MultiSeriesChartKind::Line)
    {
        for (std::size_t seriesIndex = 0; seriesIndex < seriesCount; ++seriesIndex)
        {
            const auto& series = presentation_.series[seriesIndex];
            const auto* seriesStyle=StyleFor(series);
            if(seriesStyle&&!seriesStyle->visible)continue;
            Color color = colorFor(seriesIndex);
            std::vector<Animation::AnimatedLinePoint> segment;
            const auto drawSegment = [&]
            {
                if (segment.empty()) return;
                auto animated = Animation::BuildAnimatedLineGeometry(
                    segment, animation, plotArea.x, plotArea.x + plotArea.width,
                    scale_.ValueToY(0.0f), 0.0f);
                // Reduce only the animated screen path. Keep gaps and order:
                // never connect across missing rows or sort by numeric X.
                if(interactiveDetail_ && animated.size()>10000 &&
                    animated.size()>plotArea.width*8)
                {
                    std::size_t write=0;
                    for(std::size_t first=0;first<animated.size();)
                    {
                        auto end=first+1,lo=first,hi=first;
                        const auto pixel=std::floor(animated[first].x);
                        while(end<animated.size() && std::floor(animated[end].x)==pixel)
                        {
                            if(animated[end].y<animated[lo].y)lo=end;
                            if(animated[end].y>animated[hi].y)hi=end;
                            ++end;
                        }
                        if(lo>hi)std::swap(lo,hi);
                        animated[write++]=animated[first];
                        if(lo>first && lo+1<end)animated[write++]=animated[lo];
                        if(hi!=lo && hi>first && hi+1<end)animated[write++]=animated[hi];
                        if(end>first+1)animated[write++]=animated[end-1];
                        first=end;
                    }
                    animated.resize(write);
                }
                for (std::size_t index = 1; index < animated.size(); ++index)
                    drawSeriesLine(animated[index - 1].x,
                        animated[index - 1].y, animated[index].x,
                        animated[index].y, seriesStyle?seriesStyle->strokeWidth:
                            lineWidth_, color,seriesStyle?seriesStyle->strokePattern:0);
                if (markerVisible_)
                    for (const auto& point : animated)
                        if(!visibleRange||(point.x>=plotArea.x&&point.x<=plotArea.x+plotArea.width&&
                           point.y>=plotArea.y&&point.y<=plotArea.y+plotArea.height))
                        DrawMarker(renderer,seriesStyle?seriesStyle->markerShape:
                            markerShape_,point.x,point.y,seriesStyle?
                            seriesStyle->markerSize:markerSize_,color);
                segment.clear();
            };
            for (std::size_t category = 0; category < categoryCount; ++category)
            {
                if (category >= series.alignedValues.size() ||
                    !Finite(series.alignedValues[category]))
                { drawSegment(); continue; }
                const float px = numericX_
                    ? NumericX(*presentation_.categories[category].numericX)
                    : CategoryX(category);
                const float py = scale_.ValueToY(static_cast<float>(
                    series.alignedValues[category].value));
                segment.push_back({px, py, static_cast<float>(
                    series.alignedValues[category].value)});
            }
            drawSegment();
        }
    }
    else if (kind_ == MultiSeriesChartKind::Area ||
        kind_ == MultiSeriesChartKind::StackedArea)
    {
        // Each adjacent valid pair produces one region strip. Missing or
        // non-finite observations break the strip instead of becoming zero.
        std::vector<double> positive(categoryCount, 0.0);
        std::vector<double> negative(categoryCount, 0.0);
        for (std::size_t seriesIndex = 0; seriesIndex < seriesCount; ++seriesIndex)
        {
            const auto& series = presentation_.series[seriesIndex];
            const auto* seriesStyle=StyleFor(series);
            if(seriesStyle&&!seriesStyle->visible)continue;
            std::vector<double> lower(categoryCount, 0.0), upper(categoryCount, 0.0);
            std::vector<bool> valid(categoryCount, false);
            for (std::size_t category = 0; category < categoryCount; ++category)
            {
                if (category >= series.alignedValues.size() ||
                    !Finite(series.alignedValues[category])) continue;
                const double value = series.alignedValues[category].value;
                if (kind_ == MultiSeriesChartKind::StackedArea)
                {
                    double& base = value < 0.0 ? negative[category] : positive[category];
                    lower[category] = base; upper[category] = base + value; base += value;
                }
                else { lower[category] = 0.0; upper[category] = value; }
                valid[category] = true;
            }
            Color fill=seriesStyle?seriesStyle->fillColor:colorFor(seriesIndex);
            fill.a*=seriesStyle?seriesStyle->fillOpacity:areaFillOpacity_;
            Color stroke = colorFor(seriesIndex); stroke.a *= areaStrokeOpacity_;
            for (std::size_t category = 1; category < categoryCount; ++category)
            {
                if (!valid[category - 1] || !valid[category]) continue;
                const float p0 = animation.GetItemProgress(category - 1, categoryCount);
                const float p1 = animation.GetItemProgress(category, categoryCount);
                if (p0 <= 0.0f && p1 <= 0.0f) continue;
                const float x0 = numericX_ ? NumericX(
                    *presentation_.categories[category - 1].numericX) :
                    CategoryX(category - 1);
                const float x1 = numericX_ ? NumericX(
                    *presentation_.categories[category].numericX) : CategoryX(category);
                const auto animated = [&](double lo, double hi, float progress)
                    { return lo + (hi - lo) * static_cast<double>(progress); };
                const float l0 = scale_.ValueToY(static_cast<float>(lower[category - 1]));
                const float l1 = scale_.ValueToY(static_cast<float>(lower[category]));
                const float u0 = scale_.ValueToY(static_cast<float>(animated(
                    lower[category - 1], upper[category - 1], p0)));
                const float u1 = scale_.ValueToY(static_cast<float>(animated(
                    lower[category], upper[category], p1)));
                renderer.DrawTriangle(x0, l0, x0, u0, x1, u1, fill);
                renderer.DrawTriangle(x0, l0, x1, u1, x1, l1, fill);
                const float width=seriesStyle?seriesStyle->strokeWidth:lineWidth_;
                if (width > 0.0f)
                    drawSeriesLine(x0,u0,x1,u1,width,stroke,
                        seriesStyle?seriesStyle->strokePattern:0);
            }
        }
    }
    else
    {
        for (std::size_t seriesIndex = 0; seriesIndex < seriesCount; ++seriesIndex)
        {
            const auto& series = presentation_.series[seriesIndex];
            const auto* seriesStyle=StyleFor(series);
            if(seriesStyle&&!seriesStyle->visible)continue;
            // Opaque overlapping marker centres within half a marker diameter
            // share a screen cell. Never merge across series or fade levels.
            const float step=(std::clamp)((seriesStyle?seriesStyle->markerSize:markerSize_)*.5f,1.f,4.f);
            int cols=0,rows=0;
            std::vector<unsigned char> occupied;
            if(interactiveDetail_ && markerVisible_ && categoryCount>=10000 &&
                plotArea.width>0 && plotArea.height>0 &&
                plotArea.width<=8192 && plotArea.height<=8192)
            {
                cols=1+int(plotArea.width/step);
                rows=1+int(plotArea.height/step);
                if(cols*rows<=4194304)occupied.resize(cols*rows);
            }
            for (std::size_t category = 0; category < categoryCount; ++category)
            {
                if (category >= series.alignedValues.size() ||
                    !Finite(series.alignedValues[category])) continue;
                float progress = animation.GetItemProgress(category,
                    categoryCount);
                if (animation.style == Animation::AnimationStyle::Sweep &&
                    animation.revealMode == Animation::RevealMode::Simultaneous)
                    progress = categoryCount <= 1 ||
                        static_cast<float>(category) <= animation.progress *
                            static_cast<float>(categoryCount - 1) ? 1.0f : 0.0f;
                if (progress <= 0.0f) continue;
                const float px = numericX_
                    ? NumericX(*presentation_.categories[category].numericX)
                    : CategoryX(category);
                float py = scale_.ValueToY(static_cast<float>(
                    series.alignedValues[category].value));
                if (animation.style == Animation::AnimationStyle::Grow)
                {
                    const float baseline = scale_.ValueToY(0.0f);
                    py = baseline + (py - baseline) * progress;
                }
                Color color = colorFor(seriesIndex);
                color.a *= animation.GetItemAlpha(category, categoryCount);
                if(visibleRange&&!(px>=plotArea.x&&px<=plotArea.x+plotArea.width&&
                    py>=plotArea.y&&py<=plotArea.y+plotArea.height))continue;
                if (!occupied.empty() && color.a>=.999f &&
                    px>=plotArea.x && px<=plotArea.x+plotArea.width &&
                    py>=plotArea.y && py<=plotArea.y+plotArea.height)
                {
                    const int col=int((px-plotArea.x)/step),row=int((py-plotArea.y)/step);
                    if(col<cols && row<rows) {
                        auto& used=occupied[row*cols+col];
                        if(used)continue;
                        used=1;
                    }
                }
                if (markerVisible_)
                    DrawMarker(renderer,seriesStyle?seriesStyle->markerShape:
                        markerShape_,px,py,seriesStyle?seriesStyle->markerSize:
                        markerSize_,color);
            }
        }
    }
    if (showPerSeriesMean_)
        for (std::size_t seriesIndex = 0;
            seriesIndex < seriesCount; ++seriesIndex)
        {
            if(const auto* style=StyleFor(presentation_.series[seriesIndex]);
                style&&!style->visible)continue;
            double total = 0.0;
            std::size_t count = 0;
            for (const auto& value :
                presentation_.series[seriesIndex].alignedValues)
                if (Finite(value)) { total += value.value; ++count; }
            if (count == 0) continue;
            Color color = colorFor(seriesIndex);
            color.a *= .65f;
            const float yValue = scale_.ValueToY(static_cast<float>(
                total / static_cast<double>(count)));
            renderer.DrawLine(plotArea.x, yValue,
                plotArea.x + plotArea.width, yValue, 1.0f, color);
        }
    if (showPerSeriesRegression_ &&
        kind_ == MultiSeriesChartKind::Scatter)
        for (std::size_t seriesIndex = 0;
            seriesIndex < seriesCount; ++seriesIndex)
        {
            if(const auto* style=StyleFor(presentation_.series[seriesIndex]);
                style&&!style->visible)continue;
            double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
            std::size_t count = 0;
            const auto& series = presentation_.series[seriesIndex];
            for (std::size_t category = 0; category < categoryCount; ++category)
            {
                if (category >= series.alignedValues.size() ||
                    !Finite(series.alignedValues[category])) continue;
                const double xv = numericX_
                    ? *presentation_.categories[category].numericX
                    : static_cast<double>(category);
                const double yv = series.alignedValues[category].value;
                sx += xv; sy += yv; sxx += xv * xv; sxy += xv * yv; ++count;
            }
            const double denominator = count * sxx - sx * sx;
            if (count < 2 || std::abs(denominator) <= 1.0e-12) continue;
            const double slope = (count * sxy - sx * sy) / denominator;
            const double intercept = (sy - slope * sx) / count;
            const double firstX = numericX_ ? xMinimum_ : 0.0;
            const double lastX = numericX_ ? xMaximum_
                : static_cast<double>(categoryCount - 1);
            Color color = colorFor(seriesIndex);
            color.a *= .8f;
            renderer.DrawLine(numericX_ ? NumericX(firstX) : CategoryX(0),
                scale_.ValueToY(static_cast<float>(intercept + slope * firstX)),
                numericX_ ? NumericX(lastX) : CategoryX(categoryCount - 1),
                scale_.ValueToY(static_cast<float>(intercept + slope * lastX)),
                lineWidth_, color);
        }
    Color labelColor = Colors::FromInt(static_cast<int>(
        ResolveAxisLabelColor(axisPresentationStyle)));
    if(visibleRange&&axisPresentationStyle.followAxisColorForLabels&&background.IsVisible()&&
       !background.IsImageEnabled()&&background.GetOpacity()==100){
        auto light=[](Color c){return .2126*c.r+.7152*c.g+.0722*c.b;};
        const auto bg=light(background.GetFillColor());
        if(std::abs(bg-light(labelColor))<.28)
            labelColor=Colors::FromInt(bg>.5?0x383347:0xefe9fa);
    }
    if (axisTextLayout.drawYLabels)
        DrawNumericYAxisLabels(renderer,
            kind_ == MultiSeriesChartKind::Bar ? NumericYAxisChartKind::Bar :
            (kind_ == MultiSeriesChartKind::Line ||
             kind_ == MultiSeriesChartKind::Area ||
             kind_ == MultiSeriesChartKind::StackedArea) ?
                NumericYAxisChartKind::Line :
                NumericYAxisChartKind::Scatter,
            yLayout_, *yAxis_, {x, y, x + width, y + height}, labelColor,
            axisPresentationStyle.labelSize);
    if (axisTextLayout.drawXLabels)
        if (auto* text = renderer.GetTextRenderBackend())
        {
            const float alpha = renderer.GetRenderState().alpha;
            const std::size_t skip = VisibleLabelStride(presentation_.categories.size());
            // A regular row stride need not yield regularly spaced X positions.
            // At most twelve candidates, in source order, independent of point LOD.
            std::pair<float,float> occupied[12]{};
            size_t used=0;
            // Local X ticks use the visible domain. Sampling every Nth
            // source row can miss the entire zoomed interval.
            const size_t divisions=std::clamp(size_t(plotArea.width/78),size_t(1),size_t(10));
            for (std::size_t index = 0;
                index < (visibleRange?divisions+1:presentation_.categories.size()); index += visibleRange?1:skip)
            {
                TextStyle style;
                style.fontSize = axisPresentationStyle.labelSize;
                style.color = PackTextRgb(labelColor);
                style.opacity = static_cast<float>(xAxis_->GetOpacity()) / 100.0f;
                style.renderAlpha = alpha;
                style.horizontalAlignment = TextHorizontalAlignment::Center;
                style.verticalAlignment = TextVerticalAlignment::Top;
                style.clipRect = {x, y, x + width, y + height};
                float px;
                std::wstring label;
                if(visibleRange){
                    double tick=std::lerp(xMinimum_,xMaximum_,double(index)/divisions);
                    px=NumericX(tick);
                    char buf[64];
                    auto end=std::to_chars(buf,buf+sizeof(buf),tick).ptr;
                    label.assign(buf,end);
                }else{
                    px=numericX_?NumericX(*presentation_.categories[index].numericX):CategoryX(index);
                    label=Utf8AxisLabel(presentation_.categories[index].displayLabel);
                }
                if(numericX_){
                    const float half=text->MeasureText(label,style).width*.5f+3.f;
                    if(std::any_of(occupied,occupied+used,[&](auto span){
                        return px+half>span.first && px-half<span.second;
                    }))continue;
                    occupied[used++]={px-half,px+half};
                }
                text->DrawFormalText({label,
                    {px, xAxis_->GetBaselineY() + xAxis_->GetTickLength() + 3.0f},
                    style});
            }
        }
    DrawCartesianAxisTitles(renderer, axisTitles, axisTextLayout,
        *xAxis_, *yAxis_, axisPresentationStyle, {x, y, x + width, y + height});
    DrawLegend(renderer);
}

void MultiSeriesChart::DrawLegend(ChartRenderer& renderer) const
{
    if (!IsLegendVisible()) return;
    auto* text = renderer.GetTextRenderBackend();
    if (!text) return;
    const float alpha = renderer.GetRenderState().alpha;
    const float rowHeight=(std::max)(legendTextSize_+8.0f,
        legendSwatchSize_+8.0f);
    const float columnWidth=legendColumnWidth_+legendSwatchSize_+22.0f;
    const auto position=legendPosition_==MultiSeriesLegendPosition::Automatic
        ?MultiSeriesLegendPosition::Right:legendPosition_;
    const float legendLeft=position==MultiSeriesLegendPosition::Left?
        x+outerPadding_:position==MultiSeriesLegendPosition::Right?
        plotArea.x+plotArea.width+12.0f:plotArea.x;
    const float legendTop=position==MultiSeriesLegendPosition::Top?
        y+outerPadding_+(!title_.empty()?titleSize_+4.0f:0.0f)+
            (!subtitle_.empty()?subtitleSize_+4.0f:0.0f):
        position==MultiSeriesLegendPosition::Bottom?
            plotArea.y+plotArea.height+8.0f:plotArea.y;
    const std::uint32_t textColor = ResolveMultiSeriesLegendTextColor(
        background.GetFillColor(), axisPresentationStyle);
    std::size_t visibleIndex=0;
    for (std::size_t index = 0; index < presentation_.series.size(); ++index)
    {
        const auto* seriesStyle=StyleFor(presentation_.series[index]);
        if(seriesStyle&&!seriesStyle->visible)continue;
        const bool horizontal=position==MultiSeriesLegendPosition::Top||
            position==MultiSeriesLegendPosition::Bottom;
        const std::size_t column=horizontal?visibleIndex%legendRowsPerColumn_:
            visibleIndex/legendRowsPerColumn_;
        const std::size_t row=horizontal?visibleIndex/legendRowsPerColumn_:
            visibleIndex%legendRowsPerColumn_;
        const float left = legendLeft + static_cast<float>(column) * columnWidth;
        const float top=legendTop+static_cast<float>(row)*rowHeight;
        Color color=seriesStyle?seriesStyle->strokeColor:
            (colors_.empty()?Colors::White:colors_[index%colors_.size()]);
        color.a *= alpha;
        renderer.DrawRectangle(left, top + 3.0f,
            left + legendSwatchSize_, top + 3.0f+legendSwatchSize_, color);
        TextStyle style;
        style.fontSize = legendTextSize_;
        style.color = textColor;
        style.renderAlpha = alpha;
        style.clipRect = {x, y, x + width, y + height};
        text->DrawFormalText({Utf8AxisLabel(
            presentation_.series[index].displayName),
            {left + legendSwatchSize_+6.0f, top}, style});
        ++visibleIndex;
    }
}

void MultiSeriesChart::DrawHeading(ChartRenderer& renderer) const
{
    auto* text=renderer.GetTextRenderBackend();if(!text)return;
    const float alpha=renderer.GetRenderState().alpha;
    float top=y+outerPadding_;
    const auto draw=[&](const std::wstring& value,float size,
        std::uint32_t color)
    {
        if(value.empty())return;
        TextStyle style;style.fontSize=size;style.color=color;
        style.renderAlpha=alpha;style.horizontalAlignment=
            TextHorizontalAlignment::Center;style.verticalAlignment=
            TextVerticalAlignment::Top;style.clipRect={x,y,x+width,y+height};
        text->DrawFormalText({value,{x+width*.5f,top},style});top+=size+4.0f;
    };
    draw(title_,titleSize_,titleColor_);draw(subtitle_,subtitleSize_,
        subtitleColor_);
}
