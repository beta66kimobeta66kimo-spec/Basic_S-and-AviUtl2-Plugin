# Animation Composition Plan

## Current coupling

PR #10 stores `Grow`, `LeftToRight`, `Sequential`, and `Fade` in one `AnimationStrategy` enum. This couples *how* geometry appears with *whether* data items play together or in data order. `RenderState` only contains `reveal`, `alpha`, and that mixed strategy, so each chart must infer both concerns from one value.

## Target model

- `AnimationStyle`: `None`, `Grow`, `Sweep`, `Fade`.
- `Animation::RevealMode`: `Simultaneous`, `Sequential`.
- `RenderState`: evaluated global `progress`, global `alpha`, style, and reveal mode. It provides a shared `GetItemProgress(index, count)` helper, so every chart receives the same local item progress rule without reading FilterItems.

The executor evaluates and clamps Easing once. For simultaneous Fade, `alpha = progress`; for sequential Fade, global alpha remains `1` and charts multiply each item colour by its local progress. This preserves source alpha and avoids making all items fade together.

## UI and compatibility

The existing `Animation` FilterItem keeps its identity and becomes the Animation Style selector. Its established values are retained where possible:

| Stored legacy value | Existing meaning | New mapping |
|---:|---|---|
| 0 | None | None + Simultaneous |
| 1 | historical Sweep | Sweep + Simultaneous |
| 2 | historical SectorGrow | Grow + Simultaneous |
| 3 | Grow | Grow + Simultaneous |
| 4 | Left To Right | Sweep + Simultaneous |
| 5 | Fade | Fade + Simultaneous |
| 6 | PR #10 Sequential | Grow + Sequential |

A new `Reveal Mode` FilterItem is appended to the Animation group, defaulting to Simultaneous. Values 1, 2, and 6 remain handled by FrameProcessor even though they are not ordinary new-style selector choices. This gives old projects a deterministic, non-None result while new projects use Style plus Reveal Mode explicitly.

## Style × Reveal semantics

| Style | Simultaneous | Sequential |
|---|---|---|
| None | Full geometry; reveal mode ignored. | Same fallback: full geometry. |
| Grow | All data grows with global progress. | Each item uses shared local progress. |
| Sweep | Cartesian charts use one X frontier; Polar uses an angular sweep from Start Angle along Direction. | Each data item gets local sweep progress; the current item is partial. |
| Fade | Full geometry with one global alpha. | Full geometry; each item colour uses local alpha. |

Chart-specific details:

- Bar Grow retains Value/Width Grow Mode; Sweep clips width. 
- Line Grow vertically interpolates points from the plot baseline; Sweep follows its existing spatial/path reveal semantics.
- Scatter Grow scales markers; Sweep uses the X frontier.
- Pie/Rose Grow scales inner and outer radii; Sweep exposes angular spans. For Donut, both radii scale together.
- Fade has no geometry clipping. Sequential Fade assigns local alpha to Bar, Line segments/markers, Scatter markers, and Polar sectors.

## Fallbacks and safety

Style None and Animation Enabled off always force full visibility. For item count zero, `GetItemProgress` returns zero; for one item it returns the clamped global progress. All global and local progress values are clamped to `[0, 1]`; preview is stateless, so decreasing Progress naturally renders the earlier state.

No renderer, D3D11, layout, or tessellation change is required.
