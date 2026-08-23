#pragma once

#include <windows.h>

namespace InspectorPaintPolicy
{
// The central preview is root-rendered behind a transparent STATIC bounds HWND,
// so WS_CLIPCHILDREN cannot be used on root. Root WM_PAINT instead excludes
// every visible child rectangle except that preview bounds window.
inline constexpr bool kRootUsesExplicitChildClip = true;

// Viewport/page containers own their themed background and clip both their
// children and neighbouring page surfaces.
inline constexpr DWORD kPageRequiredStyle = WS_CLIPCHILDREN | WS_CLIPSIBLINGS;

// Theme/language refresh is asynchronous and erase-free. WM_PAINT remains the
// sole background authority for root and page containers.
inline constexpr UINT kThemeRedrawFlags =
    RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_NOERASE;

constexpr bool IsEraseFreeRedraw(UINT flags) noexcept
{
    return (flags & (RDW_ERASE | RDW_UPDATENOW)) == 0 &&
        (flags & RDW_INVALIDATE) != 0;
}
}
