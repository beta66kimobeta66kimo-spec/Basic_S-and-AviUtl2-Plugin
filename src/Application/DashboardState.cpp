#include "Application/DashboardState.h"
#include "BoardContentValidation.h"
#include "Application/ResearchPageJob.h"

#include "DataViewPresentation.h"
#include "../ValidatedChartInput.h"
#include "Animation/AnimationCapabilities.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace Application
{
namespace
{
bool ValidateDashboardStructure(const DashboardState& dashboard,
    std::wstring& diagnostic)
{
    if (dashboard.width < 64 || dashboard.height < 64 ||
        dashboard.width > 8192 || dashboard.height > 8192)
    { diagnostic = L"Dashboard dimensions must be between 64 and 8192 pixels."; return false; }
    if (!std::isfinite(dashboard.staggerFraction) ||
        dashboard.staggerFraction < 0.0 || dashboard.staggerFraction > 0.95 ||
        dashboard.staggerOrder < 0 || dashboard.staggerOrder > 2)
    { diagnostic = L"Invalid Dashboard stagger settings."; return false; }
    const auto validRatio=[](const std::optional<double>& value)
    {return !value||(std::isfinite(*value)&&*value>=0.05&&*value<=0.95);};
    if(!validRatio(dashboard.columnSplitRatio)||
        !validRatio(dashboard.rowSplitRatio))
    {diagnostic=L"Dashboard split ratios must be finite normalized values.";
     return false;}
    if(!std::isfinite(dashboard.timelineDurationSeconds)||
        dashboard.timelineDurationSeconds<=0.0||
        dashboard.timelineDurationSeconds>3600.0)
    {diagnostic=L"Dashboard timeline duration must be between 0 and 3600 seconds.";
     return false;}
    const std::size_t capacity = DashboardLayoutCapacity(dashboard.layout);
    if(capacity==0)
    { diagnostic=L"Dashboard layout preset is invalid.";return false; }
    if (dashboard.cards.size() > capacity)
    { diagnostic = L"Dashboard contains more cards than its fixed layout."; return false; }
    std::set<std::string> ids; std::set<std::uint32_t> slots;
    std::size_t visibleCount=0;
    for (const auto& card : dashboard.cards)
    {
        const auto placement=card.usesExplicitPlacement?card.placement:
            ResolveDashboardCardPlacement(dashboard.layout,card.slot);
        if(dashboard.layout==DashboardLayout::Research&&
            (placement.row>=100||placement.column>=100||placement.rowSpan>100-placement.row||
             placement.columnSpan>100-placement.column||(card.visible&&++visibleCount>4))){
            diagnostic=L"Invalid research placement or more than four visible charts.";return false;
        }
        if (card.stableId.empty() || !ids.insert(card.stableId).second ||
            card.slot >= capacity || !slots.insert(card.slot).second ||
            placement.rowSpan==0||placement.columnSpan==0)
        { diagnostic = L"Dashboard card identities and slots must be unique."; return false; }
        std::wstring editorError;
        if(!ValidBoardContent(card)){
            diagnostic=L"Invalid research item or unsupported filter.";return false;
        }
        if (!ValidateEditorState(card.chart, editorError))
        { diagnostic = L"Dashboard card state is invalid: " + editorError; return false; }
    }
    std::set<std::string> trackCards,clipIds;
    for(const auto& track:dashboard.animationTracks)
    {
        if(track.cardId.empty()||!ids.contains(track.cardId)||
            !trackCards.insert(track.cardId).second||track.clips.size()>1)
        {diagnostic=L"Dashboard animation tracks must bind one-to-one to existing CardIds.";
         return false;}
        for(const auto& clip:track.clips)
        {
            if(static_cast<unsigned>(clip.type)>
                    static_cast<unsigned>(DashboardAnimationType::Slide)||
                static_cast<unsigned>(clip.easing)>
                    static_cast<unsigned>(Animation::AnimationCurve::EaseInOut)||
                clip.stableId.empty()||!clipIds.insert(clip.stableId).second||
                !std::isfinite(clip.startSeconds)||clip.startSeconds<0.0||
                !std::isfinite(clip.durationSeconds)||clip.durationSeconds<=0.0||
                clip.startSeconds+clip.durationSeconds>
                    dashboard.timelineDurationSeconds+1e-9||
                !IsValidAnimationCurve(clip.customCurve))
            {diagnostic=L"Dashboard animation clip timing or identity is invalid.";
             return false;}
            const auto card=std::find_if(dashboard.cards.begin(),dashboard.cards.end(),
                [&](const DashboardCard& value){return value.stableId==track.cardId;});
            if(card==dashboard.cards.end()||
                !IsDashboardAnimationSupported(*card,clip.type))
            {diagnostic=L"Dashboard animation is unsupported for its chart.";
             return false;}
        }
    }
    return true;
}

double ColumnRatio(const DashboardState& dashboard) noexcept
{
    const double fallback=dashboard.layout==DashboardLayout::MainWithSideCharts?
        2.0/3.0:0.5;
    return (std::clamp)(dashboard.columnSplitRatio.value_or(fallback),.05,.95);
}

bool IsDashboardAnimationSupportedImpl(const DashboardCard& card,
    DashboardAnimationType type) noexcept
{
    if(type==DashboardAnimationType::None||type==DashboardAnimationType::Fade||
        type==DashboardAnimationType::Slide)return true;
    const auto capabilities=Animation::GetAnimationCapabilities(
        {static_cast<ChartType>(card.chart.chartType),
         card.chart.chartType==static_cast<int>(ChartType::Polar)
            ?(card.chart.polarStyle==0?Animation::CapabilityVariant::PolarPie:
                Animation::CapabilityVariant::PolarRose)
            :Animation::CapabilityVariant::Default});
    return capabilities.Supports(type==DashboardAnimationType::Grow?
        Animation::SemanticRevealMode::Grow:Animation::SemanticRevealMode::Sweep);
}

EvaluatedDashboardTimeline EvaluateDashboardAtTimeImpl(
    const DashboardState& dashboard,double timeSeconds)
{
    EvaluatedDashboardTimeline result;result.timeSeconds=timeSeconds;
    if(!std::isfinite(timeSeconds)||timeSeconds<0.0||
        !std::isfinite(dashboard.timelineDurationSeconds)||
        dashboard.timelineDurationSeconds<=0.0||
        timeSeconds>dashboard.timelineDurationSeconds+1e-9)
    {result.status=DashboardTimelineStatus::InvalidTime;
     result.diagnostic=L"Dashboard time is outside the configured timeline.";return result;}
    std::set<std::string> seen;
    for(const auto& track:dashboard.animationTracks)
    {
        if(!seen.insert(track.cardId).second)
        {result.status=DashboardTimelineStatus::DuplicateTrack;
         result.diagnostic=L"A Dashboard CardId has duplicate animation tracks.";return result;}
        const auto card=std::find_if(dashboard.cards.begin(),dashboard.cards.end(),
            [&](const DashboardCard& value){return value.stableId==track.cardId;});
        if(card==dashboard.cards.end())
        {result.status=DashboardTimelineStatus::MissingCard;
         result.diagnostic=L"A Dashboard animation track references a missing CardId.";return result;}
        if(track.clips.size()>1)
        {result.status=DashboardTimelineStatus::InvalidClip;
         result.diagnostic=L"This Dashboard version supports one primary clip per card.";return result;}
    }
    for(const auto& card:dashboard.cards)
    {
        EvaluatedDashboardCardAnimation evaluated;
        evaluated.cardId=card.stableId;
        const auto track=std::find_if(dashboard.animationTracks.begin(),
            dashboard.animationTracks.end(),[&](const DashboardAnimationTrack& value)
            {return value.cardId==card.stableId;});
        if(track==dashboard.animationTracks.end()||track->clips.empty()||
            !track->clips.front().enabled||
            track->clips.front().type==DashboardAnimationType::None)
        {result.cards.push_back(std::move(evaluated));continue;}
        const auto& clip=track->clips.front();
        if(static_cast<unsigned>(clip.type)>
                static_cast<unsigned>(DashboardAnimationType::Slide)||
            static_cast<unsigned>(clip.easing)>
                static_cast<unsigned>(Animation::AnimationCurve::EaseInOut)||
            !std::isfinite(clip.startSeconds)||clip.startSeconds<0.0||
            !std::isfinite(clip.durationSeconds)||clip.durationSeconds<=0.0||
            clip.startSeconds+clip.durationSeconds>
                dashboard.timelineDurationSeconds+1e-9||
            !IsValidAnimationCurve(clip.customCurve))
        {result.status=DashboardTimelineStatus::InvalidClip;
         result.diagnostic=L"Dashboard animation clip timing is invalid.";return result;}
        if(!IsDashboardAnimationSupportedImpl(card,clip.type))
        {result.status=DashboardTimelineStatus::UnsupportedAnimation;
         result.diagnostic=L"Dashboard animation is unsupported for its chart.";return result;}
        evaluated.type=clip.type;
        evaluated.beforeStart=timeSeconds<clip.startSeconds;
        evaluated.afterEnd=timeSeconds>=clip.startSeconds+clip.durationSeconds;
        evaluated.visible=!evaluated.beforeStart;
        evaluated.linearProgress=(std::clamp)(
            (timeSeconds-clip.startSeconds)/clip.durationSeconds,0.0,1.0);
        evaluated.easedProgress=clip.useCustomCurve
            ?EvaluateAnimationCurve(clip.customCurve,
                static_cast<float>(evaluated.linearProgress))
            :Animation::Evaluate(clip.easing,
                static_cast<float>(evaluated.linearProgress));
        result.cards.push_back(std::move(evaluated));
    }
    result.status=DashboardTimelineStatus::Ready;
    return result;
}

double RowRatio(const DashboardState& dashboard) noexcept
{return (std::clamp)(dashboard.rowSplitRatio.value_or(.5),.05,.95);}

struct AxisCells{std::vector<int> starts,ends;};
AxisCells EqualCells(int extent,int padding,int gap,int count)
{
    AxisCells cells;const int available=extent-padding*2-gap*(count-1);
    for(int index=0;index<count;++index)
    {const int start=padding+index*available/count+index*gap;
     const int end=padding+(index+1)*available/count+index*gap;
     cells.starts.push_back(start);cells.ends.push_back(end);}
    return cells;
}
AxisCells SplitCells(int extent,int padding,int gap,double ratio)
{
    AxisCells cells;const int available=(std::max)(0,extent-padding*2-gap);
    const int first=static_cast<int>(std::lround(available*ratio));
    cells.starts={padding,padding+first+gap};
    cells.ends={padding+first,extent-padding};return cells;
}
}

bool IsDashboardAnimationSupported(const DashboardCard& card,
    DashboardAnimationType type) noexcept
{return IsDashboardAnimationSupportedImpl(card,type);}

EvaluatedDashboardTimeline EvaluateDashboardAtTime(
    const DashboardState& dashboard,double timeSeconds)
{return EvaluateDashboardAtTimeImpl(dashboard,timeSeconds);}

bool ValidateDashboardState(const DashboardState& dashboard,
    const std::optional<DataModel::TypedDataset>& dataset,
    std::wstring& diagnostic)
{
    if (!ValidateDashboardStructure(dashboard, diagnostic)) return false;
    for (const auto& card : dashboard.cards)
    {
        if (card.visible)
        {
            if(!card.multiDatasetSources.empty())
            {diagnostic=L"Multi-Dataset Dashboard cards require the canonical Dataset Registry.";return false;}
            if (!dataset)
            { diagnostic = L"A visible Dashboard card requires a Dataset source."; return false; }
            if (!DataModel::ResolveDatasetChartView(*dataset, card.mapping).IsReady())
            { diagnostic = L"A Dashboard card mapping is invalid for the shared Dataset."; return false; }
        }
    }
    diagnostic.clear(); return true;
}

static bool ValidateBoundPage(const DashboardState& dashboard,
    const DatasetRegistry& datasets,
    const DatasetConsumerBindings& bindings,
    std::wstring& diagnostic,
    std::map<std::string,DataModel::ResolvedChartPresentation>* prepared,
    const std::atomic<bool>* cancel)
{
    std::map<DatasetId,DataModel::Detail::ValidatedChartInput> inputs;
    if (!ValidateDashboardStructure(dashboard, diagnostic)) return false;
    for (const auto& card : dashboard.cards)
    {
        if (!card.visible) continue;
        if(card.boardFilter || card.localFilter){
            auto binding=bindings.dashboardCards.find(card.stableId);
            if(binding==bindings.dashboardCards.end() || binding->second!=card.predicateSource ||
                !card.multiDatasetSources.empty()){
                diagnostic=L"Clear filters before changing the source.";return false;
            }
        }
        if(!card.multiDatasetSources.empty())
        {
            const auto resolved=DataModel::ResolveMultiDatasetPresentation(
                datasets,static_cast<ChartType>(card.chart.chartType),
                card.chart.polarStyle,card.multiDatasetMode,
                card.multiDatasetSources);
            if(!resolved.IsReady())
            {diagnostic=std::wstring(resolved.diagnostic.begin(),resolved.diagnostic.end());return false;}
            const auto plan=DataModel::BuildMultiDatasetRenderPlan(resolved);
            if(!plan.IsReady())
            {diagnostic=L"The selected Multi-Dataset mode has no shared renderer adapter.";return false;}
            continue;
        }
        const auto binding = bindings.dashboardCards.find(card.stableId);
        if (binding == bindings.dashboardCards.end())
        { diagnostic = L"A visible Dashboard card requires a Dataset binding."; return false; }
        const auto* record = datasets.Resolve(binding->second);
        if (!record)
        { diagnostic = L"A Dashboard card Dataset binding is unresolved."; return false; }
        if(card.content!=BoardContent::Chart){
            if(card.content==BoardContent::Value||card.content==BoardContent::Table){
                auto exists=[&](const auto& id){return std::any_of(record->dataset.columns.begin(),
                    record->dataset.columns.end(),[&](auto& c){return c.id==id;});};
                if(!exists(card.mapping.yColumnId)||
                   (card.content==BoardContent::Table&&!exists(card.mapping.xColumnId))){
                    diagnostic=L"Research item column missing.";return false;
                }
            }
            continue;
        }
        if(cancel && cancel->load())return false;
        auto origin=prepared?std::optional<std::string>(record->dataset.sourceId):std::nullopt;
        auto projection=card.mapping.parallelPresentationMode==DataModel::DatasetParallelPresentationMode::Tabbed
            ? DataModel::ResolveDatasetChartView(record->dataset,card.mapping,origin)
            : inputs.try_emplace(binding->second,record->dataset).first->second.Project(card.mapping,origin);
        if (!projection.IsReady())
        { diagnostic = L"A Dashboard card mapping is invalid for its Dataset."; return false; }
        if(prepared)prepared->emplace(card.stableId,std::move(projection));
    }
    diagnostic.clear(); return true;
}

bool ValidateDashboardState(const DashboardState& dashboard,const DatasetRegistry& datasets,
    const DatasetConsumerBindings& bindings,std::wstring& diagnostic){
    return ValidateBoundPage(dashboard,datasets,bindings,diagnostic,nullptr,nullptr);
}
void ResearchPageJob::run() noexcept {
    if(started.exchange(true))return;
    try {
        valid=!cancelled && eligible() && ValidateBoundPage(page,data,bindings,error,&views,&cancelled);
    } catch(...) { valid=false; }
    finished.store(true,std::memory_order_release);
}

std::vector<DashboardCardLayout> ResolveDashboardLayout(
    const DashboardState& dashboard, int width, int height, int padding, int gap)
{
    std::vector<DashboardCardLayout> result;
    if (width <= padding * 2 || height <= padding * 2) return result;
    if(dashboard.layout==DashboardLayout::Research){
        for(const auto& c:dashboard.cards){
            if(!c.visible)continue;
            auto p=c.usesExplicitPlacement?c.placement:ResolveDashboardCardPlacement(dashboard.layout,c.slot);
            if(p.column>=100||p.row>=100||p.columnSpan>100-p.column||p.rowSpan>100-p.row)continue;
            auto scale=[](int pixels,unsigned percent){return int(int64_t(pixels)*percent/100);};
            int w=width-padding*2,h=height-padding*2;
            int x=scale(w,p.column),y=scale(h,p.row);
            int dx=scale(w,p.column+p.columnSpan)-x-gap,dy=scale(h,p.row+p.rowSpan)-y-gap;
            if(dx>0&&dy>0)result.push_back({c.stableId,padding+x,padding+y,dx,dy});
        }
        return result;
    }
    int columns = 1, rows = 1;
    switch (dashboard.layout)
    {
    case DashboardLayout::OneByTwo: columns = 2; break;
    case DashboardLayout::TwoByTwo: columns = 2; rows = 2; break;
    case DashboardLayout::TwoByOne: rows = 2; break;
    case DashboardLayout::Single: break;
    case DashboardLayout::ThreeAboveTwoBelow:
    case DashboardLayout::TwoAboveThreeBelow: columns=6;rows=2;break;
    case DashboardLayout::MainWithSideCharts: columns=3;rows=2;break;
    }
    AxisCells xCells,yCells;
    if(columns==2)xCells=SplitCells(width,padding,gap,ColumnRatio(dashboard));
    else if(columns==3&&dashboard.layout==DashboardLayout::MainWithSideCharts)
    {
        const auto major=SplitCells(width,padding,gap,ColumnRatio(dashboard));
        const int firstWidth=major.ends[0]-major.starts[0];
        const int half=(std::max)(0,firstWidth-gap)/2;
        xCells.starts={major.starts[0],major.starts[0]+half+gap,major.starts[1]};
        xCells.ends={major.starts[0]+half,major.ends[0],major.ends[1]};
    }
    else xCells=EqualCells(width,padding,gap,columns);
    if(rows==2)yCells=SplitCells(height,padding,gap,RowRatio(dashboard));
    else yCells=EqualCells(height,padding,gap,rows);
    for (const auto& card : dashboard.cards)
    {
        if (!card.visible) continue;
        const auto placement=card.usesExplicitPlacement?card.placement:
            ResolveDashboardCardPlacement(dashboard.layout,card.slot);
        const int row=static_cast<int>(placement.row),column=static_cast<int>(placement.column);
        const int rowSpan=static_cast<int>(placement.rowSpan),columnSpan=static_cast<int>(placement.columnSpan);
        if(row<0||column<0||row+rowSpan>rows||column+columnSpan>columns)continue;
        const int left=xCells.starts[column];
        const int right=xCells.ends[column+columnSpan-1];
        const int top=yCells.starts[row];
        const int bottom=yCells.ends[row+rowSpan-1];
        result.push_back({card.stableId,left,top,right-left,bottom-top});
    }
    return result;
}

std::vector<DashboardDividerLayout> ResolveDashboardDividers(
    const DashboardState& dashboard,int width,int height,int padding,int gap)
{
    std::vector<DashboardDividerLayout> result;
    if(width<=padding*2||height<=padding*2)return result;
    const auto addColumn=[&](int x,int y,int dividerHeight)
    {result.push_back({DashboardDividerKind::Column,x,y,gap,dividerHeight});};
    const auto addRow=[&](int x,int y,int dividerWidth)
    {result.push_back({DashboardDividerKind::Row,x,y,dividerWidth,gap});};
    if(dashboard.layout==DashboardLayout::OneByTwo||
       dashboard.layout==DashboardLayout::TwoByTwo)
    {const auto cells=SplitCells(width,padding,gap,ColumnRatio(dashboard));
     addColumn(cells.ends[0],padding,height-padding*2);}
    else if(dashboard.layout==DashboardLayout::MainWithSideCharts)
    {const auto cells=SplitCells(width,padding,gap,ColumnRatio(dashboard));
     addColumn(cells.ends[0],padding,height-padding*2);}
    if(dashboard.layout==DashboardLayout::TwoByOne||
       dashboard.layout==DashboardLayout::TwoByTwo||
       dashboard.layout==DashboardLayout::ThreeAboveTwoBelow||
       dashboard.layout==DashboardLayout::TwoAboveThreeBelow)
    {const auto cells=SplitCells(height,padding,gap,RowRatio(dashboard));
     addRow(padding,cells.ends[0],width-padding*2);}
    else if(dashboard.layout==DashboardLayout::MainWithSideCharts)
    {const auto x=SplitCells(width,padding,gap,ColumnRatio(dashboard));
     const auto y=SplitCells(height,padding,gap,RowRatio(dashboard));
     addRow(x.starts[1],y.ends[0],x.ends[1]-x.starts[1]);}
    return result;
}

bool SetDashboardDividerRatio(DashboardState& dashboard,
    DashboardDividerKind divider,int coordinate,int width,int height,
    int padding,int gap,int minimumCardSize) noexcept
{
    const int extent=divider==DashboardDividerKind::Column?width:height;
    const int available=extent-padding*2-gap;
    if(available<=0)return false;
    const double minimum=(std::min)(.45,(std::max)(.05,
        static_cast<double>(minimumCardSize)/available));
    const double ratio=(std::clamp)(
        static_cast<double>(coordinate-padding-gap/2)/available,
        minimum,1.0-minimum);
    if(divider==DashboardDividerKind::Column)
        dashboard.columnSplitRatio=ratio;
    else dashboard.rowSplitRatio=ratio;
    return true;
}

void ResetDashboardDividerRatio(DashboardState& dashboard,
    DashboardDividerKind divider) noexcept
{
    if(divider==DashboardDividerKind::Column)
        dashboard.columnSplitRatio.reset();
    else dashboard.rowSplitRatio.reset();
}

std::size_t DashboardLayoutCapacity(DashboardLayout layout) noexcept
{
    switch(layout)
    {
    case DashboardLayout::Single:return 1;
    case DashboardLayout::Research:return 50;
    case DashboardLayout::OneByTwo:case DashboardLayout::TwoByOne:return 2;
    case DashboardLayout::MainWithSideCharts:return 3;
    case DashboardLayout::TwoByTwo:return 4;
    case DashboardLayout::ThreeAboveTwoBelow:
    case DashboardLayout::TwoAboveThreeBelow:return 5;
    }
    return 0;
}

DashboardGridPlacement ResolveDashboardCardPlacement(DashboardLayout layout,
    std::uint32_t slot) noexcept
{
    switch(layout)
    {
    case DashboardLayout::OneByTwo:return {0,slot,1,1};
    case DashboardLayout::TwoByOne:return {slot,0,1,1};
    case DashboardLayout::TwoByTwo:return {slot/2,slot%2,1,1};
    case DashboardLayout::Single:return {0,0,1,1};
    case DashboardLayout::Research:return {(slot%4)/2*50,(slot%2)*50,50,50};
    case DashboardLayout::ThreeAboveTwoBelow:
        return slot<3?DashboardGridPlacement{0,slot*2,1,2}:
            DashboardGridPlacement{1,(slot-3)*3,1,3};
    case DashboardLayout::TwoAboveThreeBelow:
        return slot<2?DashboardGridPlacement{0,slot*3,1,3}:
            DashboardGridPlacement{1,(slot-2)*2,1,2};
    case DashboardLayout::MainWithSideCharts:
        return slot==0?DashboardGridPlacement{0,0,2,2}:
            DashboardGridPlacement{slot-1,2,1,1};
    }
    return {};
}
}
