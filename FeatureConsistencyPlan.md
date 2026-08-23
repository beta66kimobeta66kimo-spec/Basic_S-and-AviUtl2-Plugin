# Feature Consistency Plan

## Scope

This plan covers three existing consistency defects only. It does not add FilterItems, modify the D3D11 backend, add a chart type, or redesign animation.

## Legacy comparison

`Basic_S v0.60 --copy` is available beside this project, but it predates PolarChart, LineChart, ScatterChart, the current AnimationExecutor strategy registration, and the Left To Right UI entry. Therefore no older implementation exists there to establish an exact historical behavior for these three features. The expected behavior below is derived from the current UI labels and existing Object-version architecture, not an invented legacy implementation.

## 1. Polar series colour

### Root cause

`FrameProcessor` passes `FilterItems::barColor` to `PolarChart::SetSeriesColor`, and PolarChart stores it in `seriesColor`. `BuildSectors()` ignores that member and always assigns colours from the fixed `kPalette` array.

### Current Object behavior

Pie and Rose remain multi-colour, but changing the Series Color FilterItem has no visible effect on Polar sectors.

### Minimal change

Use `seriesColor` for sector zero and preserve `kPalette` for all remaining sectors. This makes Series Color the predictable palette base/first colour without collapsing the chart to one colour. Pie and Rose share `BuildSectors()`, so their colour assignment remains identical.

## 2. Polar Grid and Axis

### Root cause

PolarChart constructs Cartesian `Grid`, `XAxis`, and `YAxis` components but does not provide a Polar-specific component layout. FrameProcessor then applies the shared Cartesian configuration and overrides Polar axis opacity to zero as a workaround.

### Current Object behavior

The Polar path creates Cartesian-oriented components that are not meaningful for Pie/Rose, then makes axes transparent. This is both ineffective and inconsistent with the fixed UI.

### Minimal change

Treat Cartesian Grid and Axis as explicitly not applicable to Polar in this PR:

1. Do not configure Cartesian Grid/Axis in FrameProcessor's Polar path.
2. Remove the unused Cartesian component construction from PolarChart.
3. Retain PolarChart's existing Grid/Axis wrapper methods as explicit no-ops for compatibility; do not create a fake circular grid, radial grid, labels, ticks, or a new outline feature.
4. Remove the forced `SetAxisOpacity(0)` workaround.

Background and slice borders remain the Polar visual boundaries.

## 3. Left To Right animation

### Root cause

`FilterItems::animationRevealMode` assigns Left To Right the value 4, but FrameProcessor's switch has no case 4 and therefore selects `AnimationStrategy::None`. `AnimationStrategy::LeftToRight` is declared but not registered by AnimationExecutor.

### Current Object behavior

Selecting Left To Right bypasses animation and produces a fully revealed result.

### Minimal change

Map value 4 to `AnimationStrategy::LeftToRight` and register that strategy with the existing GrowStrategy. GrowStrategy already maps progress to `RenderState::reveal`, which existing charts consume as follows:

- Bar: current sequential reveal, retaining the user's existing Value/Width Grow Mode.
- Line: existing progressive path drawing.
- Scatter: existing ordered point reveal.
- Polar: existing ordered sector reveal.

No renderer or new chart-specific animation algorithm is required.

## Logical commit split

If Git becomes available, this work naturally separates into three commits: Polar palette base colour, Polar Cartesian-component cleanup, and Left To Right strategy registration/mapping. Git is unavailable in the current environment, so no commits will be created.

## Verification plan

1. Build Debug x64 with zero errors.
2. Statically verify FrameProcessor injects Cartesian Grid/Axis only into Bar/Line/Scatter.
3. Statically verify no Polar `SetAxisOpacity(0)` remains.
4. Verify `LeftToRight` is registered and mode 4 maps to it.
5. Manually in AviUtl2: test Pie and Rose first-sector colour, all chart types at Left To Right progress 0/intermediate/100, and confirm Bar/Line/Scatter regressions are absent.
