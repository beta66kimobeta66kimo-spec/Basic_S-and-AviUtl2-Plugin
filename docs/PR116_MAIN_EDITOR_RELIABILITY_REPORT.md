# PR #116 Main Editor Reliability Report

Date: 2026-10-29

Manual Runtime Acceptance: **PENDING**

No deployment was performed. The legacy Basic_S v1.1 project was not modified.

## Status by gate

| Gate | Status | Evidence |
| --- | --- | --- |
| A - Responsive layout | Implemented and automatically tested; visual inspection PENDING | Fixed header/content/status/footer geometry, per-page Inspector scroll state, wheel scrolling, DPI/intermediate-size containment tests |
| B - Localization and data presentation | Implemented and automatically tested; live update of an already-open modal dialog is unsupported | Shared localization keys for the Data Table Editor, complete header fixtures, Unicode-safe ListView setup, category display-name resolution without canonical mutation |
| C - Runtime stability | Behavioral regression tests PASS; subjective smoothness and native latency measurements PENDING | Existing controls are reused during page changes, layout is recomputed once after context population, per-page scroll state is retained, all playback/timeline service tests pass |
| D - Statistical UX | Implemented for numeric-result presentation; graphical analysis continues to reuse the existing analysis/chart integration | Small nonzero p-values use scientific notation; non-finite results are not displayed as zero; regression coefficient p-values use the same formatter |
| E - Unified acceptance | Automated regression PASS; end-to-end GUI acceptance PENDING | Full Debug CTest and affected release-style build pass |
| Final | PASS for automated validation | 96/96 Debug CTests pass, including both architecture boundaries |

## Confirmed root causes and fixes

### Inspector overlap

The Main Editor page controls were direct children of the main window and were positioned independently of the fixed status/Apply region. There was no shared content viewport or per-page scroll range, so short windows allowed late controls (notably Animation FPS and Presentation language controls) to occupy the footer region.

The Main Editor now derives a fixed header, scrollable content viewport, fixed status area, and fixed Apply footer from the existing WorkspaceUI layout. Page controls are clipped by visibility to the content viewport, mouse-wheel scrolling changes only the active page's offset, and the range is recalculated after resize or page population.

ComboBox popup height was also unsuitable as a content-row height. A ComboBox now contributes its collapsed logical height to Inspector reachability calculations while retaining the native popup height for its drop-down. This removes the false extra region implicated in the white area beside/around selectors.

### CSV headers

The import model preserved the complete UTF-8 header in `TypedDataset::DatasetColumn::displayName`; the canonical metadata was not abbreviated. The fault was therefore presentation-side. The Data Table Editor now initializes Unicode ListView columns with explicit text length/subitem metadata, adaptive bounded widths, horizontal scrolling, resizable/reorderable headers, and the original display name. Automated fixtures cover:

`PatientID, Group, Age, BMI, Glucose, SystolicBP, ExerciseHours`

### Category labels

CSV category labels were also preserved. Cells store stable values such as `category.1`, while each column retains the original display label such as `A` or `B`. The old table/preview presentation rendered `cell.textValue` directly and exposed the internal ID.

A shared presentation-only formatter now resolves a stable category ID through the column's category metadata. The Data Table Editor, transformation-stage preview, and dataset inspection use it. Canonical cell values and stable IDs remain unchanged.

### Missing and special values

The shared formatter keeps missing, absent, undefined, positive/negative infinity, and invalid values distinct. The Data Table Editor supplies these terms from the shared English/Traditional Chinese localization authority.

## Localization coverage and limitation

The Data Table Editor title, actions, validation/selection diagnostics, and special-value terms now use `UIStringKey`/`GetString`. Newly opened dialogs use the currently selected application language. Existing transformation and analysis surfaces continue to use the established application language authority.

The Main Editor is disabled while these Win32 dialogs run modally, so the language selector cannot be changed behind an already-open modal dialog. Consequently, in-place relocalization of that open modal is not supported; close and reopen it after changing language. This is documented rather than presenting mixed-language behavior as supported.

## Page switching, Timeline, timers, and redraw

Page changes reuse the existing HWND controls and do not create a document transaction. After the active page is populated, one final layout pass recalculates the Inspector viewport and scroll range. Scroll position is retained independently for Data, Chart, Analysis, Animation, and Presentation pages.

The production Timeline and `TemporalPlaybackController` remain the single animation-clock path. The full suite verifies playback stop/elapsed-time semantics, Dashboard state, persistence, history, layout, and rendering. No second timer, renderer, canonical dataset, localization authority, or theme authority was introduced.

Native page-switch latency, Timeline-toggle latency, WM_PAINT counts, and HWND/resource-count before/after figures were not captured in this non-interactive validation run. No benchmark numbers are claimed. Subjective flicker/smoothness, timer inspection in a live session, and the performance log under repeated real interactions remain **PENDING**.

## Statistical and visualization changes

Statistical output now preserves small nonzero p-values using scientific notation below `0.0001`. Undefined/non-finite numeric output is explicitly unavailable rather than `0`. Existing regression, residual, correlation/heatmap, descriptive visualization, chart, Dashboard, preview, and export infrastructure is reused; this change does not add a parallel plot renderer or alter source datasets.

No persistence schema change was required; `.bspj` remains version 18.

## Automated validation

- Debug x64 `ALL_BUILD`: PASS (0 errors; two pre-existing C4819 warnings in `include/plugin2.h`)
- RelWithDebInfo affected targets: PASS, 0 warnings / 0 errors
- Focused `StandaloneWorkspaceUITests`: PASS
- Focused `DataImportModelTests`: PASS
- Focused `StatisticalInferenceTests`: PASS
- Full Debug CTest: **96/96 PASS** in 37.78 seconds
- `BasicSCorePublicHeaderBoundary`: PASS
- `BasicSStandaloneBoundary`: PASS
- Data transformation, Dashboard, Timeline/application services, chart rendering, persistence/migration, and document history tests are included in the passing full suite

## Manual acceptance still required

Run `build/RelWithDebInfo/BasicS.exe` and verify both English and Traditional Chinese at 100%, 125%, 150%, and 200% DPI:

1. Resize the Main Editor continuously through short, narrow, normal, and maximized sizes on every page.
2. On Animation, scroll to FPS and confirm it never enters the Apply/status region.
3. On Presentation, verify the language selector and status text remain separated.
4. Import the clinical-header CSV and verify full headers plus category values `A`/`B` in Dataset Manager, Data Table Editor, Transform Dataset preview, chart, and analysis.
5. Open each child dialog after changing language; verify labels, diagnostics, focus order, dark theme, and Cancel/Apply semantics.
6. Repeatedly switch all five Main Editor pages while resizing and inspect flicker, focus, stale controls, Undo/Redo, and resource counts.
7. Enable/disable Dashboard; expand/collapse Timeline; play, seek, resize while playing, stop, then confirm no timer/redraw activity remains.
8. Save/open a Dashboard Timeline project and verify time, card IDs, expanded state, and Undo/Redo.
9. Run statistical analyses with long names, missing values, undefined results, and very small p-values; inspect report and supported visualizations in preview/export.

Do not mark Manual Runtime Acceptance PASS until the user explicitly confirms these checks.

## Closure hotfix: statistical inputs and page-switch flicker

### Statistical Analysis Workspace input geometry

Confirmed cause: the dialog's former shared row-placement lambda assigned
`row height + 100 px` to every control. That extra height is valid for a
ComboBox popup window, but it was also applied to single-line numeric EDIT
controls. Consequently the F-distribution value and degrees-of-freedom fields
were physically tall child windows that covered later rows.

The production layout is now calculated by the pure
`StandaloneInferenceUI::CalculateWorkspaceLayout` helper. It distinguishes
collapsed ComboBox geometry, single-row numeric EDIT geometry, and the
multi-select predictor ListBox. Hidden method-specific fields no longer consume
rows. The same method visibility model drives both HWND visibility and geometry.
The dialog also responds to DPI changes and enforces a 700 x 560 DIP minimum.

Automated coverage iterates all 18 methods at 100%, 125%, 150%, and 200% DPI
for 760 x 660 and 1100 x 720 DIP windows. It checks containment, logical-row
non-overlap, numeric EDIT height, method visibility, Run/report/footer
separation, and the four required F-distribution inputs. F-distribution CDF and
quantile reference values pass with positive degrees of freedom; zero degrees
of freedom remains an invalid, recoverable request. Distribution-domain and
probability-range diagnostics now use shared English/Traditional Chinese keys.

### Main Editor page-switch flicker

Confirmed first unnecessary visible state: `ShowControls` made the next page's
children visible before `LayoutControls` positioned and clipped them. Native
`ShowWindow` could therefore paint stale/initial child geometry, followed by a
second final Inspector frame. Every control also received a ShowWindow request
even when its visibility was already correct.

`UpdateContext` now performs page visibility, population, layout, scrolling,
and clipping inside one scoped parent `WM_SETREDRAW` transaction. Redraw is
restored immediately after the final layout and one non-erasing child-inclusive
invalidation presents the completed frame. `ShowControls` skips unchanged
visibility. No redraw timer, global paint suppression, HWND recreation,
document transaction, or new preview renderer was introduced.

For an ordinary page switch with unchanged Dashboard chrome, source inspection
confirms one final `LayoutControls` invocation. Native elapsed time, WM_PAINT /
WM_ERASEBKGND counts, resource counts, and subjective flicker remain manual
runtime measurements and are not claimed by headless tests.

Manual Runtime Acceptance remains **PENDING** for both closure defects.

## P0 Inspector visibility regression hotfix

### Confirmed root cause

The closure flicker optimization changed `ShowControls` to skip redundant
`ShowWindow` calls by querying `IsWindowVisible`. During `WM_CREATE`, however,
the top-level Main Editor is still hidden. `IsWindowVisible` includes ancestor
visibility, so it returned false for every child even when a child retained its
own `WS_VISIBLE` style. Inactive-page controls were therefore never explicitly
hidden. Once the parent appeared, controls from all five pages appeared
together at their independent rectangles, producing the reported overlap and
thin strips.

The first violated invariant was active-page visibility, before scrolling or
coordinate conversion ran. `ApplyInspectorViewport` then operated only on the
declared active-page vector and could not repair the other visible children.
The `WM_SETREDRAW` transaction was not the geometry cause; it merely presented
the already-invalid final visibility state atomically.

Previous tests missed this because they tested pure region geometry and normal
visible-window transitions. They did not create a real hidden parent with a
`WS_VISIBLE` child and distinguish the child's explicit style from effective
ancestor visibility.

### Production correction and native regression coverage

`ShowControls` now reconciles against `Workflow::HasExplicitVisibleStyle`,
which reads the child HWND's own `GWL_STYLE / WS_VISIBLE` bit. It therefore
hides inactive controls correctly both before the parent is first shown and
during later page switches. The scoped redraw transaction remains in place.

The native Win32 regression test creates an actual hidden parent HWND and an
actual `WS_VISIBLE` child HWND. It proves that `IsWindowVisible(child)` is false
while the explicit child style is true, verifies the child's mapped parent
rectangle (23,29,97,25), hides it, and verifies the explicit style clears. This
directly covers the startup condition that produced the P0 regression.

### Actual Debug runtime inspection

The rebuilt `build/Debug/BasicS.exe` was launched and inspected through the
real Windows UI. At a short 930 x 570 window:

- Data showed only Data controls.
- Chart showed only Chart controls.
- Analysis showed only Analysis controls.
- Animation showed only Animation controls; after scrolling to the bottom,
  Preview FPS 60 and Export FPS 30 were fully visible above the fixed status
  and Apply footer.
- Presentation showed only Presentation controls, with normal EDIT, ComboBox,
  checkbox and button geometry.
- Returning to Presentation after visiting other pages remained correct.
- Scrolling Presentation exposed the language selector without moving the
  footer.
- Runtime switching from English to Traditional Chinese relocalized and
  relaid out Presentation without reintroducing stale-page controls.

These are actual GUI observations, not synthetic screenshots. Dashboard and
Timeline remain covered by automated regression tests; a live Dashboard was
not created during this visual pass because the default document has no
Dashboard.

Production fix: implemented. Native HWND regression test: passed. Real Debug
GUI inspection: passed for the scenarios above. User Manual Runtime Acceptance
remains **PENDING**.

## Final validation continuation (2026-10-30)

The interrupted P0 closure was resumed without changing production behavior.
The four P0-scope files were re-audited: the shared explicit-child-visibility
helper, its Main Editor call site, the native HWND regression, and this report.
The broader dirty tree remains the accumulated PR #116 work described above;
no unrelated file was reset or folded into the P0 correction.

The regression uses the same inline `Workflow::HasExplicitVisibleStyle()`
function called by production `ShowControls()`. It creates a real hidden parent
and `WS_VISIBLE` child, proves effective `IsWindowVisible()` is false while the
child's explicit style is true, then verifies `SW_HIDE` clears that style. It
therefore exercises the exact visibility decision that failed during startup,
not a duplicate test-only predicate.

The `WM_SETREDRAW` scope remains bounded to `UpdateContext()`. It is enabled
only for an already-visible top-level window; the function has no early return
between redraw suspension and restoration. Visibility reconciliation,
candidate population, Dashboard chrome synchronization, and the final
`LayoutControls()` pass all complete before redraw is restored and one final
child-inclusive invalidation is submitted. Startup uses the non-suspended path,
and neither `LayoutControls()` nor the visibility helper recursively enters
`UpdateContext()`.

Final evidence from this continuation:

- Debug x64 `ALL_BUILD`: PASS.
- RelWithDebInfo `BasicSStandalone`, `DataVisualizationUI`,
  `StandaloneWorkspaceUITests`, `DataImportModelTests`, and
  `StatisticalInferenceTests`: PASS.
- Focused tests: 3/3 PASS.
- Full Debug CTest: 96/96 PASS in 16.19 seconds.
- `BasicSCorePublicHeaderBoundary`: PASS (CTest #50).
- `BasicSStandaloneBoundary`: PASS (CTest #54).
- Warning comparison: only the two established `plugin2.h` C4819 warnings;
  no new warning type.
- `git diff --check`: PASS after this report update.
- Deployment, commit, and push: not performed.

No source changed after the already completed real Debug GUI verification, so
that verification was not repeated. The remaining limitation is user Manual
Runtime Acceptance across the user's own DPI/window/data combinations; it
remains **PENDING**.
