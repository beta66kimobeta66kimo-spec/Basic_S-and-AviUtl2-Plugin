#include "InspectorLayoutState.h"
#include "InspectorPaintPolicy.h"

#include <cassert>

int main()
{
    static_assert(InspectorPaintPolicy::kRootUsesExplicitChildClip);
    static_assert((InspectorPaintPolicy::kPageRequiredStyle & WS_CLIPCHILDREN) != 0);
    static_assert((InspectorPaintPolicy::kPageRequiredStyle & WS_CLIPSIBLINGS) != 0);
    static_assert(InspectorPaintPolicy::IsEraseFreeRedraw(
        InspectorPaintPolicy::kThemeRedrawFlags));
    static_assert(!InspectorPaintPolicy::IsEraseFreeRedraw(
        RDW_INVALIDATE | RDW_ERASE));
    static_assert(!InspectorPaintPolicy::IsEraseFreeRedraw(
        RDW_INVALIDATE | RDW_UPDATENOW));

    const auto fits = ResolveInspectorScrollState(400, 500, 120);
    assert(fits.contentHeight == 400);
    assert(fits.viewportHeight == 500);
    assert(fits.maximum == 0);
    assert(fits.position == 0);
    assert(!fits.visible);

    const auto exact = ResolveInspectorScrollState(500, 500, 30);
    assert(exact.maximum == 0 && exact.position == 0 && !exact.visible);

    const auto scrollable = ResolveInspectorScrollState(900, 500, 240);
    assert(scrollable.maximum == 400);
    assert(scrollable.position == 240);
    assert(scrollable.visible);

    const auto clampedAfterCollapse = ResolveInspectorScrollState(620, 500, 390);
    assert(clampedAfterCollapse.maximum == 120);
    assert(clampedAfterCollapse.position == 120);

    const auto negative = ResolveInspectorScrollState(-1, -1, -50);
    assert(negative.contentHeight == 0);
    assert(negative.viewportHeight == 0);
    assert(negative.maximum == 0 && negative.position == 0 && !negative.visible);
}
