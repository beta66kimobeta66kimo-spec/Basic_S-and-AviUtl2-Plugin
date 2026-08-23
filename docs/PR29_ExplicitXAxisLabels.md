# PR #29 Gate B3 - Explicit X Axis Labels Integration

Status: **WAITING FOR RUNTIME ACCEPTANCE**

## Scope and authority

Formal numeric labels are active only for Line or Scatter with a real
`DataSeries`, numeric `XLayoutMode`, a valid `ExplicitXAxisLayout`, and a
visible X axis. Ordinal rendering is untouched.

`ExplicitXAxisTick::label` remains the only label source. The shared B3 helper
performs only the caller-side UTF-8 to UTF-16 adapter required by the B2
renderer; it never reformats values, scans X data, or calculates precision.
`ExplicitXAxisTick::normalizedPosition` is also the single position source for
the grid line, tick mark, and label centre.

## Placement and presentation

- X: `plotArea.x + normalizedPosition * plotArea.width`
- Y: actual X-axis baseline + actual tick length + 5 px
- alignment: Center / Top
- font size: 13 DirectWrite units (object pixels at the current 96-DPI texture
  contract)
- color: current X-axis internal RGB
- opacity: X-axis opacity multiplied in the B2 shader by render-state/Fade alpha
- clip: whole chart/object bounds, never the plot rectangle

The existing target of six ticks does not justify collision suppression in
B3. Every authoritative visible tick is drawn; edge labels stay centred and
are clipped only at the chart/object boundary.

## Render and failure behavior

Line and Scatter call one `DrawExplicitXAxisLabels()` helper at the end of
their chart draw path, after fills, geometry, markers, statistical overlays,
and the pre-existing axis/grid component pass. The helper obtains the optional
segregated `ITextRenderBackend` from `ChartRenderer`. A missing formal text
backend or any per-label text failure skips only that label; chart, grid, and
axis geometry remain valid.

Repeated labels use the B2 device-scoped texture cache. B3 creates no axis
texture cache and emits no per-frame diagnostics. Device replacement remains
owned entirely by `TextRenderer`.

## Runtime acceptance still required

Verify Line and Scatter with explicit datasets covering irregular spacing,
negative/zero values, all-equal X, and scientific notation. Confirm static,
playback, scrub, Fade, Line/Scatter switching, Explicit/Ordinal switching, and
clean host shutdown. Gate B3 is not Runtime PASS until AviUtl2 smoke testing is
completed.
