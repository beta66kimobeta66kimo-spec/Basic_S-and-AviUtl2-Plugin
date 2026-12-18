# Phase B.2 Validation Record

2026-12-02 · Local prototype only. No native Basic_S acceptance claim.

## Passed in this refinement

- JavaScript syntax compiled with the existing Node `vm.Script` runtime.
- Actual `chartState` / `sameChart` / `renderChart` functions executed in an isolated VM with minimal element doubles: initial Applied, modified Draft, reverted Applied, Scatter markers forced visible, return to Line preserving the prior marker preference.
- Actual `formatNumber` executed: Missing, zero, tiny nonzero, raw 33.123456789, negative scientific representation. Raw data is not changed by display mode.
- Actual `transition` executed with a controllable animation double: previous animation cancellation, old callback removal, reverse from sampled opacity, one completion, Reduced opacity-only at 80ms, Disabled immediate completion without animation.
- Static HTML: seven pages; unique IDs; SVG and ARIA ID references resolve; local script/style/specification references exist.
- CSS: balanced braces; `td.missing` matches the generated cell class. This is a structural check, not a CSS rendering test.
- No external assets, fetch/WebSocket, browser storage or interval animation loops in prototype source. No package installation.

These isolated function checks do not execute the whole DOM or validate browser layout, focus containment, CSS interpolation, actual event ordering, or accessibility output.

## Palette calculations retained from Phase B

Palette values unchanged in B.2. Flat opaque sRGB token-pair calculations; not a claim that all rendered/native states pass.

| Pair | Light | Dark | Design target |
|---|---:|---:|---:|
| text / canvas | 12.50:1 | 11.74:1 | 4.5:1 |
| secondary / panel | 5.21:1 | 6.44:1 | 4.5:1 |
| accent / selected | 4.66:1 | 4.64:1 | 4.5:1 |
| on-accent / accent | 6.11:1 | 7.24:1 | 4.5:1 |
| error / input | 5.89:1 | 6.84:1 | 4.5:1 |
| focus / canvas | 5.06:1 | 7.41:1 | 3:1 |
| control-border / input | 3.38:1 | 3.53:1 | 3:1 |

## Runtime limitation

In B.2 the browser access host remained unavailable. An existing Chrome new-tab window was found, but native capture returned: `window is minimized; call activate_window, refresh with get_window, then retry get_window_state`. The bound CUA surface did not expose that activation method; no guessed API, repeat launch, dependency install or unrelated browser debugging was attempted. No B.2 screenshots were captured.

## Focused manual review still needed

1. Open `index.html` locally. Main is default. Review tools are above the product shell; Components and Shell anatomy are selected there, not from product workspace navigation.
2. Check Main, Dataset, Dashboard, Workflow and Mind Map in Light/Dark × Comfortable/Compact at 1280×800 and 1600×1000; check 900px fallback, local table scroll and fixed status/footer reachability. Browser zoom is not native per-monitor DPI acceptance.
3. Change a chart title, revert it, Apply and Reset. Hide Line markers then switch to Scatter: markers remain visible and line-only controls are disabled. Switch back: original preference returns.
4. Dataset: switch between the two synthetic datasets; change Auto/Raw/Scientific; inspect tiny/negative/zero/Missing values; open an edit, cancel/Escape, verify no revision change; submit a valid value and verify only the selected dataset changed. Import/export must only explain their placeholder status.
5. Toggle Inspector rapidly in both directions. Alternate tabs; reverse section expansion. Switch workspaces during transitions. No queued animation or stale completion may hide current content.
6. Open context menu by button or Shift+F10 on a row, close/reopen during fade, use arrow keys/Escape, then open a dialog. Check inert/focus restoration and that an exiting dialog cannot submit twice.
7. Repeat with Reduced, Disabled and OS reduced-motion. Reduced removes geometric motion; Disabled settles instantly. No idle animation loop.
8. Keyboard traversal, screen-reader row selection, native dropdown appearance, focus clipping and contrast of all states remain unverified.

No production build/CTest or statistical-engine validation was run because only prototype and design documents changed. Existing dirty production files were not edited. Phase C awaits user confirmation.
