# PR #42 Gate A/B animation capability and completion audit

## Runtime authority and progress contract

Formal state enters `FrameProcessor`, which builds `Animation::RuntimeSettings`
from the existing Host fields and calls `BuildRenderState()`. The path is
`AnimationRuntime -> AnimationContext -> AnimationExecutor -> RenderState`.
The Custom Preview builds the same `RuntimeSettings` and consumes the same
`RenderState`; chart-specific geometry remains in existing helpers.

`Progress` is the AviUtl2 Host track for Formal output. Editor Preview Position
is local transient input. Enabled input is clamped to `[0, 1]`; the persisted
Bezier curve remaps Start/End first, the selected easing is then applied by the
strategy. Disabled/None yields static-equivalent progress/alpha. At progress
zero an implemented reveal is at its start/invisible state, intermediate
progress is partial, and progress one is full static-equivalent geometry.
Animation never changes the observation set used for statistics.

## Actual capability table

The authoritative machine-readable table is `GetAnimationCapabilities()`.
This table records implemented behavior, not every value currently visible in
the common UI.

| Chart/context | Modes | Unit | Timing | Actual behavior |
|---|---|---|---|---|
| Bar | Fade, Grow, Sweep | Whole/Series/Bar | Together, Sequential | Grow changes value or width; Sweep Together uses an X frontier and Sequential uses per-bar width; Fade is global or per-bar. |
| Line | Fade, Grow, Sweep, Center Expand | Whole/Curve/Point | Together; Sequential only for Fade | Grow interpolates every Y from the baseline; Sweep clips left-to-right; Center Expand clips symmetrically; geometric timing is curve-domain, while sequential Fade affects segments/markers. |
| Scatter | Fade, Grow, Sweep | Whole/Point | Together, Sequential | Grow scales markers, Sweep Together uses the X/observation frontier, Sweep Sequential grows points, Fade is global or per-point. |
| Polar Pie | Fade, Grow, Sweep, Center Expand | Whole/Series/Sector | Together, Sequential | Grow is radial, Sweep is angular from sector start, Center Expand is angular from sector center. |
| Polar Rose | Fade, Grow, Sweep, Center Expand | Whole/Series/Sector | Together, Sequential | Same reveal contract as Pie while retaining value-scaled petal radii. |
| Box Plot | Fade | Whole | Together | Geometry ignores reveal progress; only renderer global alpha is implemented. |
| Heatmap Cell | Fade, Grow, Sweep | Cell | Together, Sequential | Existing Pattern/Timing helper controls cell alpha/order; common style supplies eased progress/global Fade. |
| Heatmap Row | Fade, Grow, Sweep | Row | Together, Sequential | Rows are groups; entirely non-finite groups do not consume a stage. |
| Heatmap Column | Fade, Grow, Sweep | Column | Together, Sequential | Columns are groups; member sequencing remains chart-specific. |
| Distribution Normal | Fade, Sweep, Center Expand | Whole/Curve/Region | Together | Sweep clips from domain minimum; Center Expand grows around Normal mean; regions and curve share visibility. |
| Distribution KDE | Fade, Sweep, Center Expand | Whole/Curve/Region | Together | Same domain clipping, with empirical median as Center Expand center. |
| Distribution Overlay | Fade, Sweep, Center Expand | Whole/Curve/Region | Together | Normal and KDE share one scale/window; KDE median is the center when KDE is valid. |

Unsupported chart/variant pairs and unsupported request combinations return
false. The capability layer does not reinterpret them. Existing renderer-side
safe fallback remains unchanged for malformed/legacy Host state.

## Host compatibility

No Host field, SELECT value, or `ChartType` value changed. Existing decoding is:

- animation 0 -> None
- 1 and 4 -> Sweep
- 2, 3 and 6 -> Grow; value 6 forces Sequential
- 5 -> Fade
- 7 -> Center Expand
- other values -> None
- timing 1 -> Sequential; other values -> Simultaneous/Together

`ChartType` remains Bar=0, Line=1, Scatter=2, Polar=3, BoxPlot=4,
Heatmap=5, NormalDistribution=6. Heatmap Pattern remains Cell=0, Row=1,
Column=2 and Timing remains Together=0, Sequential=1. Distribution display
remains Normal=0, KDE=1, Overlay=2. `BuildAnimationRequest()` is only a semantic
adapter over the existing runtime state; current renderers do not consume it.

## Overlay and statistical-layer audit

Classification used for Gate B planning:

| Layer | Current relationship |
|---|---|
| Bar/Line/Scatter Mean Line | Static overlay for geometric reveals; renderer global-alpha overlay for Together Fade. |
| Line Mean Difference Area | Follows primary visible/animated line geometry, including partial endpoints and Grow values. |
| Line SD Band fill/boundaries | Follows the animated line's resolved horizontal domain; statistics remain full-data. |
| Scatter Regression Line | Own helper: Sweep clips its domain, Fade uses global alpha; Grow/Center do not change its domain. |
| Scatter Residual Band | Same regression visibility helper and global alpha. |
| Scatter Residual Lines | Sequential point-bound visibility and per-item Fade alpha. |
| Scatter Outlier Highlight | Point-bound; classification is fixed and only marker visibility/size/alpha changes. |
| Regression equation/R-squared | Annotation alpha follows global Fade and otherwise multiplies progress; it is not independently sequenced. |
| Normal sigma regions | Follow the same distribution visibility window as the curve; statistics stay fixed. |
| KDE quantile regions | Follow the KDE curve visibility window; quantiles and bandwidth stay fixed. |
| Normal/KDE Overlay | Both fitted curves and both region sets use the same animated domain window. |
| Curve/function overlays on Line/Scatter | Static geometry with renderer global Fade alpha; no dedicated semantic reveal. |
| Axis/value/category labels | Mostly global-alpha/static; Heatmap labels alone use With Cells/After Cells timing. |

## Gate B completion

Gate B keeps each chart's established geometry authority and adds one shared
timing/semantic-layer contract. `CalculateUnitProgress()` is now the sole
Together/Sequential unit calculation used by `RenderState`, so Bar, Scatter,
and Polar retain their existing distinct unit behavior without parallel timing
math. `CalculateSemanticLayerProgress()` and
`ComposeSemanticLayerAlpha()` consume the already-eased `RenderState` and
synchronize Fit, Region, and Annotation layers without changing statistics.

- Bar retains distinct global/per-bar Fade, value/width Grow, and Together-X
  versus Sequential-width Sweep.
- Line retains baseline Grow, left-to-right Sweep, center-out expansion, and
  Together-only geometric reveal. Mean Difference Area continues to consume
  final animated line points. SD fill/boundaries consume the same visible
  domain. Mean, SD, and region alpha cannot independently appear at 0%.
- Scatter regression line and residual band share one fit visibility state;
  residual lines remain observation-bound. Regression coefficients, residual
  spread, outlier flags, equation, and R-squared are never recalculated from a
  partial dataset. Formal Fade alpha is composed once rather than squared.
- Heatmap `BuildHeatmapRevealState()` is unchanged. Cell/value-label timing
  remains chart-specific; category labels and legend use deterministic common
  annotation/region visibility.
- Polar keeps radial Grow, directional Sweep, and sector-center expansion.
- Box Plot intentionally remains Fade-only; no animated quartile/statistic
  recomputation or fake geometry mode was added.
- Normal/KDE/Overlay retain their existing common animated visibility domain;
  fitted models, bandwidth, quantiles, mean, and sigma stay fixed.

At progress 0, active geometric modes have a coherent hidden/start state for
their semantic overlays. At progress 1, geometry and semantic layers are
static-equivalent. No Host field, enum ordinal, UI, localization, Preview clock,
or Apply/Refresh/Cancel contract changed in Gate B.

## Current UI audit

Common Animation Page controls are Enabled, Animation, Preview Position,
Easing, Reveal Mode, Grow Mode, Start/End curve range, curve editor, Preview
Play/Stop/Duration, and Formal Progress status. They are created once and are
not capability-filtered by chart type.

Duplicated/chart-specific controls are Heatmap Reveal Pattern, Heatmap Reveal
Timing, and Heatmap Label Timing on the chart/style pages in addition to the
common Animation/Reveal Mode controls. Distribution mode is selected on its
contextual chart/style UI but uses the same common Animation mode.

Current inconsistencies to address only in Gate C:

- Center Expand is shown for every chart although runtime downgrades it to Grow
  outside Line/Polar; it is meaningful for Distribution through the
  distribution helper but the shared runtime line-chart flag is also used to
  prevent that downgrade.
- Grow Mode (Value/Width) is shown globally but only Bar consumes it.
- Sequential is shown globally; Line geometric Grow/Sweep/Center ignore it and
  Box Plot has no sequential implementation.
- Grow is visible for Distribution but its geometry does not consume Grow
  progress.
- Heatmap Pattern/Timing is separate from common Reveal Mode; the common timing
  does not select Heatmap grouping/order.
- Box Plot exposes common geometric modes that do not animate its geometry.
- Curve/function overlays and several annotations have only global Fade/static
  behavior; no UI exposes an independent Fit/Region/Annotation phase.

No implemented animation was found to be inaccessible at the Host enum level;
the problem is over-exposure and duplicated semantics rather than a missing
selector. The new `SemanticLayer` and `ElementKind` vocabularies are metadata
only, preparing Fit/Region/Annotation phases and future composite elements
without implementing VisualElement or changing runtime behavior.
