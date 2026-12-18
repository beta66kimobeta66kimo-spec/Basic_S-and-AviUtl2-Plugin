# Unified Research Workspace — approved visual baseline

Design ID: UI-G-REF-01. User-provided and confirmed in the Phase G UI Visual Reference Addendum (2026-12-05 session). Reference: [original image](BASIC_S_UNIFIED_WORKSPACE_REFERENCE.png). Functional/interaction requirements are the user's UI-G1–UI-G7 instructions; tokens and component behavior remain governed by `../MINIMAL_RESEARCH_DESIGN_SYSTEM.md`.

## Gap assessment before implementation

The current child-window integration is not visual acceptance. Mode switching is menu-only; Visualization owns the apparent application hierarchy; Data puts fifteen commands on equal footing; explorer/inspector have no visible headings; no-dataset state is blank; central editing and summaries require a separate dialog. These conflict with the approved reference.

Target structure: persistent top-level mode navigation; contextual workspace content underneath; Data explorer at left, grouped toolbar/tabs/virtual grid centrally, metadata and asynchronous statistics at right, and a bottom status area. Visualization's existing Data/Chart/Analysis/Animation/Presentation pages become internal navigation, with Data renamed Data Binding. Dataset management moves to explorer/context actions; project commands remain global. Unsupported dedicated modes must be visibly disabled or identified as existing auxiliary-window tools.

The image's records, statistics, project name, future functionality and three example datasets are illustrative. They are not fixtures or production defaults.

## Interaction / motion baseline

Switch Data and Visualization without rebuilding controls or committing/discarding drafts. Preserve focus, dataset selection, scroll and revision-aware jobs. Reuse UIMotion preferences and interruption semantics. Native focus/IME behavior takes priority over decorative transitions. Dataset switching must preserve a draft or require an explicit Apply/Discard/Cancel decision. Statistical scans run on the shared AREM executor; Paint and selection only read cached results/metadata. Empty, loading, ready, error and cancelled states remain distinct.

## Visual acceptance matrix

### Control-quality correction after rejected runtime review

The user's latest runtime feedback reports one-letter Header/tab text, white unused Header area, mismatched Explorer selection and an unstructured Inspector. This overrides any visual acceptance implied by the prior 103/103 regression. No latest runtime image file is available to this turn; these findings are attributed to user feedback rather than an invented screenshot comparison.

Keep UI-G-REF-01 and current three-panel architecture. Correct ANSI/Wide common-control message mismatch before width tuning. Cover the entire Header surface, including no columns and the area after the final column. Retain native hit-testing, resizing and keyboard behavior. Use measured tab width with ellipsis/full-name tooltip, shared Explorer selection tokens, and a structured property/value Inspector with section rows and explicit Float64/Int64/Boolean type labels. Counts and summaries come from the existing accepted AREM job, not Paint or selection scans. The Inspector remains read-only; advanced property editing keeps the existing transactional editor.

Visual adaptations: measured tabs share a bounded width (up to 240 logical pixels); native property lists allow scrolling/label tips rather than custom card controls. Header/custom-draw tests are offscreen pixel/API evidence only. Actual screenshot comparison, theme/density/DPI, horizontal scroll, focus/IME and motion are still MANUAL PENDING.

### Implementation comparison checkpoint

| Reference area | Current implementation | Difference / acceptance |
|---|---|---|
| Global modes | Persistent six-button shell; Data/Visualization switch in-place | Statistics disabled; Workflow/Mind Map labelled auxiliary; Dashboard keeps existing preview. Runtime pending. |
| Explorer | Heading, search, New, dataset counts and context management | Flat project/derived labels rather than a full expandable tree. |
| Central editing | Grouped five-command toolbar, tabs, owner-data grid, double-click/F2 native editor, per-dataset drafts | Advanced paste/column operations retain the existing editor; image's per-cell chips/icons are not yet reproduced. |
| Inspector | Metadata/column/unit/source/provenance and explicit asynchronous Summary | Read-only property presentation; advanced editing remains in editor. No synchronous full-data scan on selection. |
| Empty state | Data icon, explanation, Create/Import | No sample records or fake summary values inserted. |
| Status | Counts, revision, selected rows, draft, task status/cancel | Text progress rather than the reference's integrated graphical progress bar. |
| Dark surfaces | Shared rounded controls; semantic tab/header surfaces and themed context menus | User-reported white areas remain unverified until correct runtime captures are available. Native scrollbar/non-client rendering may vary with Windows. |

Shell motion flow: on Data/Visualization selection, preserve controls and drafts, switch visible content, and retarget the shared indicator from its current sampled position to the new button. Normal uses 200 ms EaseInOut; Reduced/Disabled and Windows preferences follow shared UIMotion policy. Rapid reversal retargets the same value, with no queued transitions. Existing chrome timer stops when all active transitions finish. This is an interaction specification/code mapping, not a measured presentation rate. Dataset-tab indicator/Inspector-collapse parity remains unfinished.

After the user reports a white region, check both initial Dark startup and Light→Dark switching, populated and empty grid, unused header area, context menus, read-only Inspector and scrollbars. Distinguish intended chart/export white backgrounds from an unthemed application surface; do not change exported scientific chart semantics merely to hide a UI defect.

Compare actual application captures with UI-G-REF-01 for: Visualization; empty Data; loaded Data; multiple dataset tabs; column/inspector selection; cleaning/transform flow; summary progress/cancel; both themes; both languages and 100/125/150/200% DPI; rapid switches. Record build, window dimensions and density. Check clipping, grouping, panel proportions, focus/selection and state preservation separately from automated tests.

Native menu/ComboBox/tab behavior and narrow-window wrapping may differ from the image. Record actual adaptations and reasons in the integration report. GUI evidence is currently MANUAL PENDING because the prior Computer Use capture showed another window and activation failed. Do not use that capture as Basic_S visual evidence or repeatedly retry without new evidence.
