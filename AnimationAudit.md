# Animation Audit

## Current UI and mapping

| UI value | Current label | FrameProcessor strategy | Actual executor strategy |
|---:|---|---|---|
| 0 | None | None | No registered strategy; returns full reveal and alpha. |
| 1 | Sweep | Sweep | Registered as `GrowStrategy`. |
| 2 | SectorGrow | Grow | Registered as `GrowStrategy`. |
| 3 | Grow | Grow | Registered as `GrowStrategy`. |
| 4 | Left To Right | LeftToRight | Registered as `GrowStrategy`. |
| 5 | Fade | Fade | `FadeStrategy`. |

`AnimationCurve` already defines Linear, Ease In, Ease Out, and Ease In Out, but FrameProcessor always supplies Linear and no FilterItem exposes the choice.

## Current RenderState effects

- `GrowStrategy` assigns `reveal = Evaluate(curve, progress)` and `alpha = 1`.
- `FadeStrategy` assigns `alpha = Evaluate(curve, progress)` and leaves the default `reveal = 1`.
- `ChartRenderer` multiplies every submitted colour alpha by `RenderState::alpha`; this also preserves each source colour's own opacity.
- No strategy currently identifies itself in RenderState, so charts cannot distinguish Grow from Left To Right.

## Current chart behaviour

| Chart | Reveal behaviour today |
|---|---|
| Bar | Reveals data in order. The current bar uses a fractional value or width growth according to Grow Mode. |
| Line | Draws a progressive polyline by total path length; completed markers appear in path order. |
| Scatter | Shows `floor(reveal * count)` full markers; markers jump in rather than grow. |
| Pie / Rose | Shows `floor(reveal * count)` whole sectors; sectors jump in rather than grow. |

The same reveal behaviour is used for Sweep, SectorGrow, Grow, and Left To Right. Consequently Left To Right is only a label alias, while Sweep and SectorGrow duplicate Grow.

## Boundary results today

- None or Animation Enabled off: full reveal / full alpha, independent of Progress.
- Grow-family at 0%: Bar can issue a zero-height/zero-width current bar; Line draws nothing; Scatter and Polar show no item.
- Grow-family at intermediate progress: Bar partially grows one current item, Line partially draws the current path segment, Scatter and Polar jump by complete item count.
- Grow-family at 100%: all data is visible.
- Fade: all geometry is fully present; alpha is 0 / eased intermediate / 1 at 0 / intermediate / 100%.

`Evaluate()` already clamps progress to `[0, 1]` for registered strategies. UI Progress is also constrained to 0–100, but code should still clamp before it reaches the executor.

## v1.2 target semantics

The UI will be reduced to the clear basic set: None, Grow, Left To Right, Sequential, Fade. Legacy saved values 1 (former Sweep) and 2 (former SectorGrow) will be interpreted as Sequential and Grow respectively, preserving their closest established intent.

| Mode | Bar | Line | Scatter | Pie / Rose |
|---|---|---|---|---|
| None | Full | Full | Full | Full |
| Grow | All bars grow together using Value/Width Grow Mode | Progressive path | All markers scale from zero | All sectors grow radially; donut inner and outer radius scale together |
| Left To Right | Clip each bar at a shared X frontier | Clip path segments at that X frontier | Reveal markers whose centres pass that frontier | Explicit polar angular sweep in sector/data order |
| Sequential | Prior items complete; current item fractionally grows | Complete prior segments and fractionally draw current segment | Prior markers full; current marker scales | Prior sectors complete; current sector grows by its angle |
| Fade | Full geometry, animation alpha multiplies original alpha | Same | Same | Same |

## Easing

Easing is evaluated in `Animation::Evaluate()` before chart geometry reads `RenderState::reveal` or alpha:

- Linear: `t`
- Ease In: `t²`
- Ease Out: `1 - (1 - t)²`
- Ease In Out: quadratic ease-in for first half and quadratic ease-out for second half.

Input and output are clamped to `[0, 1]`.
