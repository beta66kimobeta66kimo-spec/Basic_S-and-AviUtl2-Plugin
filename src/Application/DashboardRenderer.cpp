#include "Application/DashboardRenderer.h"
#include "Animation/AnimationTypes.h"

#include <algorithm>
#include <cmath>

namespace Application
{
DashboardRenderResult RenderDashboardFrame(const DashboardState& dashboard,
    int width, int height, double normalizedTime,
    const DashboardCardRenderer& renderer)
{
    DashboardRenderResult result;
    if (!renderer || width < 64 || height < 64 || width > 8192 || height > 8192 ||
        !std::isfinite(normalizedTime) || normalizedTime < 0.0 || normalizedTime > 1.0)
    { result.diagnostic = L"Invalid Dashboard render request."; return result; }
    if (!result.surface.Resize(width, height))
    { result.diagnostic = L"Unable to allocate Dashboard surface."; return result; }
    result.surface.Clear({static_cast<std::uint8_t>((dashboard.backgroundColor >> 16) & 0xff),
        static_cast<std::uint8_t>((dashboard.backgroundColor >> 8) & 0xff),
        static_cast<std::uint8_t>(dashboard.backgroundColor & 0xff), 255});
    const auto layouts = ResolveDashboardLayout(dashboard, width, height);
    for (std::size_t layoutIndex = 0; layoutIndex < layouts.size(); ++layoutIndex)
    {
        const auto& layout = layouts[layoutIndex];
        const auto found = std::find_if(dashboard.cards.begin(), dashboard.cards.end(),
            [&](const DashboardCard& card){ return card.stableId == layout.stableId; });
        if (found == dashboard.cards.end()) continue;
        Rendering::RgbaSurface cardSurface; std::wstring diagnostic;
        const double cardTime = Animation::CalculateStaggeredProgress(
            static_cast<float>(normalizedTime), layoutIndex, layouts.size(),
            static_cast<float>(dashboard.staggerFraction),
            static_cast<Animation::StaggerOrder>(dashboard.staggerOrder));
        if (!renderer(*found, layout.width, layout.height, cardTime,
                cardSurface, diagnostic) ||
            cardSurface.Width() != layout.width || cardSurface.Height() != layout.height)
        { result.failingCardId = found->stableId;
          result.diagnostic = diagnostic.empty() ? L"Dashboard card rendering failed." : diagnostic;
          return result; }
        if (!result.surface.Composite(cardSurface, layout.x, layout.y))
        { result.failingCardId = found->stableId;
          result.diagnostic = L"Dashboard card composition failed."; return result; }
    }
    result.success = true;
    return result;
}

DashboardRenderResult RenderDashboardFrameAtTime(const DashboardState& dashboard,
    int width,int height,double timeSeconds,
    const EvaluatedDashboardCardRenderer& renderer)
{
    DashboardRenderResult result;
    if(!renderer||width<64||height<64||width>8192||height>8192)
    {result.diagnostic=L"Invalid Dashboard render request.";return result;}
    const auto timeline=EvaluateDashboardAtTime(dashboard,timeSeconds);
    if(!timeline.IsReady())
    {result.diagnostic=timeline.diagnostic;return result;}
    if(!result.surface.Resize(width,height))
    {result.diagnostic=L"Unable to allocate Dashboard surface.";return result;}
    result.surface.Clear({static_cast<std::uint8_t>((dashboard.backgroundColor>>16)&0xff),
        static_cast<std::uint8_t>((dashboard.backgroundColor>>8)&0xff),
        static_cast<std::uint8_t>(dashboard.backgroundColor&0xff),255});
    const auto layouts=ResolveDashboardLayout(dashboard,width,height);
    for(const auto& layout:layouts)
    {
        const auto card=std::find_if(dashboard.cards.begin(),dashboard.cards.end(),
            [&](const DashboardCard& value){return value.stableId==layout.stableId;});
        const auto animation=std::find_if(timeline.cards.begin(),timeline.cards.end(),
            [&](const EvaluatedDashboardCardAnimation& value)
            {return value.cardId==layout.stableId;});
        if(card==dashboard.cards.end()||animation==timeline.cards.end())continue;
        if(!animation->visible)continue;
        Rendering::RgbaSurface cardSurface;std::wstring diagnostic;
        if(!renderer(*card,*animation,layout.width,layout.height,cardSurface,diagnostic)||
            cardSurface.Width()!=layout.width||cardSurface.Height()!=layout.height)
        {result.failingCardId=card->stableId;result.diagnostic=diagnostic.empty()
            ?L"Dashboard card rendering failed.":diagnostic;return result;}
        int x=layout.x;
        double opacity=1.0;
        if(animation->type==DashboardAnimationType::Fade)
            opacity=animation->easedProgress;
        else if(animation->type==DashboardAnimationType::Slide)
            x-=static_cast<int>(std::lround(layout.width*(1.0-animation->easedProgress)));
        if(!result.surface.Composite(cardSurface,x,layout.y,opacity,
            Rendering::IntRect{layout.x,layout.y,layout.x+layout.width,
                layout.y+layout.height}))
        {result.failingCardId=card->stableId;
         result.diagnostic=L"Dashboard card composition failed.";return result;}
    }
    result.success=true;return result;
}
}
