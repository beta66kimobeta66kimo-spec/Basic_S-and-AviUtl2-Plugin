# Polar Animation Plan (PR #12)

## Scope

This PR changes only Polar animation interpretation plus the animation-style registration and the existing Animation UI selector. It does not modify the D3D11 backend, layout, tessellation, renderer, or Bar/Line/Scatter animation paths.

## Current behavior and root cause

`FrameProcessor` already maps the Animation selector to `AnimationStyle`, and `AnimationExecutor` evaluates the eased global progress into `RenderState`. `RenderState::GetItemProgress()` already supplies the required simultaneous or per-item sequential local progress.

`PolarChart::DrawChart()` currently handles `Grow` by multiplying both `innerRadius` and `outerRadius`. This incorrectly collapses a donut's inner radius to the center during growth. Its simultaneous `Sweep` instead consumes one global angular budget from the first sector onward, so it is a chart-wide frontier rather than every sector sweeping at the same time.

## Planned semantics

- **Radial Grow:** retain each sector's complete angle. Keep `innerRadius` fixed and interpolate only `outerRadius` from `innerRadius` to its final radius. This preserves a donut hole and naturally supports each Rose sector's own final radius.
- **Directional Sweep:** retain both radii. For every visible sector, interpolate `endAngle` from its own `startAngle` along its signed final angle span. Simultaneous mode gives every sector the same global progress; Sequential uses `GetItemProgress()`.
- **Center Expand:** add one appended selector value and a new `AnimationStyle::CenterExpand`. Interpolate the sector's signed angular span symmetrically about its center. Direction remains encoded in the final signed span and only determines order/direction; it does not bias the symmetric shape.
- **Fade:** leave the existing alpha multiplication path unchanged.

For sequential mode, `GetItemProgress()` yields completed earlier sectors, a partially animated current sector, and hidden later sectors. Progress is already eased and clamped by `AnimationExecutor` before Polar-specific geometry is interpreted.

## UI and compatibility

The SDK selector uses explicit integer values. Existing values are retained without reordering: None=0, historical Sweep=1, SectorGrow=2, Grow=3, Left To Right/Sweep=4, Fade=5, legacy Sequential=6. `Center Expand=7` is appended. The existing display labels for values 3 and 4 become **Radial Grow** and **Directional Sweep** to clarify the preserved behaviors.

`FrameProcessor` retains historical mappings: 1 and 4 map to Sweep; 2 and 3 map to Grow; 5 maps to Fade; 6 maps to Grow plus Sequential; 7 maps to CenterExpand. CenterExpand is intentionally given Grow as the fallback for non-Polar charts so the new selection cannot alter their established animation handling.

## Implementation boundaries

`AnimationExecutor` registers CenterExpand with the existing progress-evaluating strategy. `PolarChart` alone converts the evaluated state into sector geometry. `PolarRenderer` receives only final sector geometry and remains unchanged.