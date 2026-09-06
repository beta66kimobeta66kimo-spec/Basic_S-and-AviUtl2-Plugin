# Basic_S Architecture & Engineering Notes

This file is an orientation and diagnostic aid for Basic_S v2.0. It is not a
replacement for the source, tests, or runtime evidence. The truth priority is:

1. current AviUtl2 runtime evidence;
2. current source code;
3. current tests;
4. current project documentation;
5. historical notes in this file.

Historical similarity is not root-cause proof. When this document disagrees
with current evidence, update the document rather than adapting the code to it.

## 1. How to Use This Document

Use these notes to choose the first files and contracts to inspect. Then verify
the relevant claim against current source before changing behavior. Do not use
an old incident as permission to repeat an old fix.

Recommended workflow:

```text
Notes orientation
  -> source/test verification
  -> local deep dive
  -> minimal implementation
  -> build and focused/full tests
  -> AviUtl2 Runtime Acceptance
  -> notes update only if reusable knowledge changed
```

Rules:

- The canonical owner named here is a navigation hint until current code
  confirms it.
- Diagnose the earliest divergence in a pipeline. Do not patch the last visible
  symptom first.
- Preserve fail-closed behavior. Missing, ambiguous, cyclic, or invalid graph
  state must not be guessed into a valid-looking result.
- Automated test success is not Runtime Acceptance. Mark an issue `Resolved`
  only after the relevant AviUtl2 scenario is verified.
- Do not turn temporary diagnostics, process-wide exception handlers, polling,
  or private Host assumptions into production architecture.

Issue status vocabulary:

```text
Observed -> Investigating -> Fix Implemented -> Build/Test PASS
         -> Runtime Verified -> Resolved
```

## 2. Current Architecture

### 2.1 System map

```text
AviUtl2 Host / Basic_S object
        | Host items, Progress track, edit-section transaction
        v
Legacy editor bridge <---- shared EditorState snapshot ----> Workflow pages
                                                       |
Data / Import -> Matrix Source / Matrix Operation      |
        |                    |                          |
        +------ typed graph and runtime ----------------+
                             v
                 Visual Producer (Chart / Heatmap)
                             v
                 Statistical Analysis modifier
                             v
                        Style modifier
                             v
                     Animation modifier
                             v
                         Composite
                             v
                    Output authority / Apply
                             v
                  Formal Host state and renderer

Workflow graph + presentation state -> Workflow scene -> PNG / SVG
```

The diagram is conceptual. The current implementation can resolve several
Workflow-native modifier nodes back to one upstream `VisualNodeState`; it does
not manufacture an independent renderer state for every box on the canvas.

### 2.2 Major components

| Component | Purpose and canonical authority | Input / output | Main files and constraints |
|---|---|---|---|
| Host boundary | Connect the `.aux2` editor and `.auf2` formal object through supported AviUtl2 item/edit APIs. Formal time comes from the Host `Progress` track. | Host object items -> frame state -> object image resource | `src/UIPlugin/WindowClient.cpp`, `src/FrameProcessor.cpp`, `src/AviUtlRenderBackend.cpp`, `include/FilterItems.h`. Registration must not perform premature Host-state work. |
| Workflow graph | Stable node/port/connection identities and typed connectivity. `WorkflowGraph` owns graph structure. | Typed ports and connections -> dependency structure | `WorkflowIdentity.h`, `WorkflowPort.h`, `WorkflowGraph.h`. IDs are strongly tagged; connection validation enforces type, direction, and cardinality. |
| Workflow runtime | Plan and execute only valid dependency closures, cache node results, and report failures. | Graph plus evaluators -> `RuntimeValue` outputs/status | `WorkflowExecutionPlan.*`, `WorkflowEvaluator.*`, `WorkflowRuntime.*`. Invalid or missing values fail closed. |
| Workspace | Canvas, Node Library, tabs, hosted native pages, selection, navigation, and presentation. | Active `NodeId`/editor target -> hosted page | `WorkflowWindow.cpp`, `WorkflowCanvasModel.*`, `WorkflowWorkspaceTabs.*`. Presentation/scroll state is not canonical chart state. |
| Canonical instance state | Own per-instance Data, Visual, Matrix, Matrix Source, and Composite state. | Stable IDs -> typed state and revisions | `WorkflowInstanceState.*`. `VisualNodeState::editorSnapshot` carries the complete editor value snapshot; page HWNDs do not own it. |
| Editor binding | Resolve the active Workflow target to Data or the one upstream Visual owner. | `WorkflowEditorContext` -> `EditorStateSource` and canonical state | `WorkflowEditorContext.*`, `WorkflowEditorBinding.*`, `VisualProjectionContextResolver.*`. Missing/ambiguous/cyclic/invalid chains are rejected. |
| Data layer | Import/reload Series, explicit X, transformations, matrix reshape and operations. | Series/Matrix typed resources -> downstream ports | `DataWorkflowNode.*`, `MatrixSourceWorkflowNode.*`, `MatrixWorkflowNode.*`, `XYDataModel.*`, Matrix controllers. Rectangular import shape remains authoritative; one-dimensional reshape is explicit. |
| Visual producers | Produce a `VisualOutput` reference while retaining existing EditorState/render authority. | Series or Matrix -> `VisualOutput` | `OutputWorkflowNode.h`, `HeatmapWorkflowNode.*`, `FunctionWorkflowNode.h`. Chart, Heatmap, and Function are current producers. |
| Visual modifiers | Resolve and edit one upstream visual rather than cloning its state. Current families include Statistical Analysis, Style, and Animation. | `VisualOutput` -> `VisualOutput` | `VisualModifierWorkflowNode.h`, resolver/binding, projection page model/window. Applicability is contextual; unsupported combinations must remain inactive. |
| Composition | Combine bounded visual inputs with per-element placement, visibility, background-opacity override, and z-order. | Multiple `VisualOutput` -> `VisualOutput` | `CompositeWorkflowNode.h`, `CompositeEditorWindow.cpp`, `CompositeBoundedTransport.h`, formal layout/renderer. Store-owned `CompositeNodeState` is canonical. Host descriptors stay within the SDK payload limit. |
| Output | Select one explicit formal authority and synchronize only its dependency closure. | Exactly one `VisualOutput` -> explicit Apply/Clear | `OutputWorkflowNode.h`, `FormalOutputApplication.h`, UI Host adapter. Selection or node names never substitute for graph authority. |
| Preview / Formal | Preview uses current draft for editor feedback; Formal uses applied Host state. Both reuse existing chart/geometry/render semantics where possible. | Editor draft or Host frame state -> visual pixels | `WindowClient.cpp`, chart renderers, `FrameProcessor.cpp`, `AviUtlRenderBackend.cpp`. Preview Position is local; Host Progress drives formal animation. |
| Export | Convert Workflow presentation to a scene, then raster PNG or vector SVG. | Canvas model/presentation -> scene commands -> file | `WorkflowCanvasScene.*`, `WorkflowCanvasExport.*`, `WorkflowCanvasExportSystem.cpp`. Export authority is the scene, not a screenshot of child HWNDs. |

### 2.3 Draft, preview, and apply

Workflow projection pages edit a draft derived from the upstream visual's
`editorSnapshot`. Live Preview consumes that draft. Apply uses the existing
validation and Host transaction, then synchronizes the canonical snapshot.
`FormalOutputApplicationState` tracks draft/applied revisions and status, not a
second payload copy. Legacy and Workflow editors therefore project the same
state authority.

## 3. Stable Engineering Contracts

| Contract | Why it exists | Do not violate | Verify in |
|---|---|---|---|
| Stable, tagged IDs | Prevent node/port/resource identity interchange and unstable lookup. | Do not key canonical state by labels, selection order, HWND, or container index. | `WorkflowIdentity.h`, `WorkflowCoreTests.cpp` |
| Typed port semantics | Make invalid graph topology detectable before evaluation. | Do not add implicit Series/Matrix/Visual conversions or bypass direction/cardinality validation. | `WorkflowPort.h`, `WorkflowGraph.*`, Workflow tests |
| One canonical instance store | Prevent multi-instance leakage and editor/runtime drift. | Do not store authoritative Data/Visual/Matrix/Composite payloads in page globals. | `WorkflowInstanceState.*`, `WorkflowInstanceStateTests.cpp` |
| Draft versus Applied | Preview may change before Host state does. | Do not make a UI click silently equivalent to Formal Apply; do not overwrite draft with stale canonical values during Apply. | `FormalOutputApplication.h`, projection window, output tests |
| HWND is a view/editor | Win32 controls are presentation and input surfaces. | Do not use owner-draw checkbox state, captions, or visibility as the value source. | `WorkflowWorkspaceUI.h`, `WorkflowProjectionPageWindow.cpp` |
| Legacy/Workflow shared authority | Avoid two products inside one plugin. | Do not add Workflow-only EditorState or renderer forks for projected legacy features. | `WorkflowEditorBinding.*`, PR57 coverage |
| Visual resolver is authoritative | Modifiers can sit downstream of a producer without owning a clone. | Never guess an owner from proximity or last selection. Missing, Ambiguous, Cycle, and InvalidType fail closed. | `VisualProjectionContextResolver.*`, canvas/output tests |
| Statistical Analysis is a pure visual modifier | Mean/SD/regression state remains in the upstream editor snapshot/runtime. | Do not create a duplicate analytical canonical payload on the Statistics node. | modifier/resolver code, `WorkflowCanvasModelTests.cpp` |
| Style/Animation have one upstream owner | Multiple modifier boxes must not fork visual state. | Current architecture does not promise multi-target editing; do not silently add it. | resolver, binding, projection tests |
| Semantic toggles use typed draft state | Owner-draw buttons do not supply checkbox semantics. | Do not reintroduce `BM_GETCHECK`/`BM_SETCHECK` as authority; mouse and Space must share one activation path. | `WorkflowWorkspaceUI.h`, projection window/tests |
| Typed colors are `0x00RRGGBB` internally | Win32 `COLORREF` is BGR and is only a UI boundary representation. | Do not parse owner-draw captions or serialize raw `COLORREF` as RGB. | EditorState bridge, shared color helpers |
| Preview and Formal preserve renderer semantics | Visual parity requires shared calculations, not tuned approximations. | Do not create Preview-only statistics, geometry, animation curves, or color contracts. | chart/statistics/animation helpers and tests |
| Formal Output is explicit graph authority | Formal export must be deterministic. | Do not use active node, display order, cached iteration order, or labels as Output. Multiple/missing/disconnected Output fails. | `ResolveFormalOutput`, `WorkflowOutputTests.cpp` |
| Host Progress and Preview Position are different clocks | Editor-local playback must not author Host animation. | Do not write Preview Position to Host Progress or create a second formal clock. | animation runtime/UI and capability tests |
| Animation Curve ownership | The serialized curve is part of the visual editor state. | Do not confuse it with Function/Curve-Fitting evaluation architecture. | `AnimationInstanceState`, animation tests |
| Matrix state is store-owned and explicit | Reshape/operation history must be deterministic and reversible. | Do not clone Matrix controller state into hosted HWNDs; do not pad/truncate implicit Series conversion. | Matrix workflow/controllers/tests |
| Composite state and transport are bounded | Host `FILTER_ITEM_DATA` payload is limited. | Do not register oversized snapshots, pointers, or UI memory; preserve per-element isolation and descriptor validation. | `CompositeBoundedTransport.h`, transport tests |
| Workflow scene is export authority | PNG/SVG should match presentation without HWND capture artifacts. | Do not export by automating or screenshotting child windows. | canvas scene/export files and tests |
| Formal image draws to the object resource | Basic_S output is backed by Host resource `object`. | Do not replace `draw_poly_to_resource(L"object", ...)` with framebuffer-only `draw_poly`. | `AviUtlRenderBackend::DrawImageResource` |
| Deployment is explicit and paired | Prevent stale Formal/UI binary mismatches. | Do not copy from another tree or deploy while AviUtl2 holds the plugins. | `DeployDataVisualization` in `CMakeLists.txt` |

## 4. Current Known Constraints / Deferred Architecture

| Item | Status / reason | Prerequisite or blocker | Do not assume |
|---|---|---|---|
| Multi-target Style/Animation | Editor-complete; Formal collection deferred | Editor-local stable-NodeId target selection plus mixed/dirty patch policy | Only selected targets participate in Preview/Apply; Formal output still fails closed when a visual collection would be required. |
| Independent Grid state | Deferred | Complete canonical Grid state/schema | Renderer-derived Grid behavior is already a Workflow control model. |
| Solid background color/opacity | Deferred | Independent canonical background authority | Primary color is a valid alias. |
| Heatmap multiline labels | Legacy-only intentionally | Dedicated collection editor UX | Existing scalar projection edits full row/column vectors. |
| Dense Distribution details | Legacy-only intentionally | Focused distribution-page UX | Baseline/mean/sigma/fill/percentage controls disappeared from runtime. |
| Function Visual Producer | Gate A workspace completion implemented; runtime acceptance pending | Independent typed producer reusing the existing Function expression/runtime/viewport and canonical EditorState; the hosted page and Legacy editor now share the same math-input catalog and caret-aware edit helpers | Direct typing and math-pad input edit one draft; Domain controls X evaluation, Display Range controls the Y viewport, local Preview validates the draft, and Apply commits canonical state. Function -> Style -> Animation -> Output remains supported. |
| EvaluableCurve | Deferred foundation | Shared curve evaluation contract | Animation Curve supplies general mathematical evaluation. |
| Curve Fitting | Deferred | EvaluableCurve-like authority | Legacy fitting UI equals future Workflow architecture. |
| Mathematical Analysis | Gate B editor/Preview foundation implemented; Runtime Acceptance Pending | `EvaluableFunction` reuses the existing parser/evaluator; `MathematicalAnalysisState` is editor-local and time-source independent | Numerical first/second derivatives, tangent, definite integral, mouse/manual point editing, and Function Preview overlays are available. No Host schema or symbolic CAS was added. |
| Visual Transition | Universal geometry and Liquid Preview runtime implemented; Formal temporal output deferred | Canonical Workflow-to-Formal temporal projection authority | Generated descriptors bridge typed anchor/curve/region endpoints through stable correspondence into Position/Curve/Region morph, Collapse/Expand, Connect/Disconnect, Direct Reassemble, or Crossfade geometry. Supported closed-region strategies may apply the deterministic Liquid appearance post-process. Preview and Composite consume the same immutable frame without graph/source mutation. Formal temporal execution remains fail-closed. |
| Temporal Mapping/Workspace | Deferred | Typed temporal resource and ownership model | Host Progress alone supplies a full temporal graph. |
| Dashboard | Deferred | Multi-output/container ownership and formal composition policy | Composite is already a general dashboard. |
| Global Settings | Legacy/global intentionally | Process-level settings workspace | Language/theme/preferences belong to a selected visual. |
| Matrix Operation clone issue | Needs verification before redesign | Audit editor/controller ownership and actual runtime reproduction | Historical reports prove a current clone defect. |
| Rotation | Deferred | Composite/visual transform schema and renderer support | Placement currently includes rotation. |
| Section Union | Deferred | Section model semantics beyond presentation grouping | Current sections are boolean/geometry union operations. |

Source orientation: `PR57_GATE_C_COVERAGE.md` and
`PR59_GATE_A_LEGACY_FINAL_CHECK.md`. “Deferred” records a boundary, not an
approved future design.

## 5. Debug Knowledge Base

### DBG-001 Registration must not consume runtime Host state

**Status:** Established contract. **Area:** Runtime/lifecycle. **Confidence:**
High for the lifecycle rule; individual historical crash details may vary.

- **Symptom:** AviUtl2 crashes while loading a plugin, before an object/editor is
  used.
- **Evidence/root cause pattern:** Registration-time Host pointers, selected
  objects, timers, or callbacks may not yet be valid. Current formal
  `InitializePlugin` is intentionally minimal; editor opening is posted to an
  existing window rather than performed as registration work.
- **Resolution/protection:** Register only SDK-declared structures. Defer
  Host-dependent synchronization until initialized/window-created state; stop
  timers at destruction.
- **Diagnostic hint:** First split registration, initialization, WM_CREATE, and
  first Host callback. Log PID/thread and lifecycle stage without swallowing the
  exception.
- **Do not assume:** A crash instruction inside `aviutl2.exe` proves a Host bug.

### DBG-002 Background image investigation crossed two independent boundaries

**Status:** Resolved and Runtime Verified historically. **Area:** Rendering and
build/link. **Confidence:** High for retained production fixes.

- **Symptom:** Earlier investigations included startup crashes and later a
  Preview-visible/Formal-invisible image.
- **Evidence/root causes:** Isolation showed a safe formal WIC/COM link
  configuration; it did not prove one library was the sole atomic cause. The
  final visibility defect was textured `draw_poly` targeting the framebuffer
  while Basic_S Formal output used the Host `object` image resource.
- **Resolution/protection:** Formal target retains the proven-safe link layout;
  image submission uses `draw_poly_to_resource(L"object", ...)`. WIC decode,
  cache, placement, and upload have focused tests.
- **Diagnostic hint:** Separate state read, predicate, decode/cache, placement,
  upload/readback, texture binding, submission target, and later overdraw.
- **Do not assume:** WIC decode is the cause merely because the feature uses WIC,
  or that a successful draw call proves the correct render target.

### DBG-003 Owner-draw semantic toggle did not change typed state

**Status:** Fix Implemented; Build/Test PASS; PR59 Runtime Acceptance pending at
the time of this bootstrap. **Area:** Win32/state binding. **Confidence:** High.

- **Symptom:** Animation/statistical checkboxes looked interactive but Preview,
  Apply, or Formal state did not change reliably.
- **Root cause:** Converting a checkbox to `BS_OWNERDRAW` removes native
  checkbox state maintenance. Reading `BM_GETCHECK` therefore returned stale
  state. Apply also rebuilt a candidate from canonical state without copying
  current page toggle drafts.
- **Resolution/protection:** One typed semantic activation helper owns mouse and
  Space behavior; owner-draw reads typed draft state; Apply copies applicable
  typed toggles. Disabled controls cannot mutate state.
- **Diagnostic hint:** Trace click -> typed draft -> Preview -> candidate -> Host
  write -> canonical readback. Never stop at paint state.
- **Do not assume:** A checkmark or `BN_CLICKED` means the model changed.

### DBG-004 Statistical Apply lost page draft

**Status:** Same acceptance status as DBG-003. **Area:** State/binding.
**Confidence:** High.

- **Symptom:** Statistical toggle changed locally, then reverted or failed to
  reach Formal output after Apply.
- **Root cause/resolution:** The Host-loaded candidate was authoritative for
  unrelated fields but had to receive current Analysis-page typed drafts before
  validation/write. Hidden/inapplicable controls must not parse into it.
- **Regression protection:** Shared toggle tests cover Mean, SD, Regression,
  Animation, Axis, Heatmap, and Background activation plus disabled guards.
- **Do not assume:** Immediate readback of an old value validates the intended
  draft transaction.

### DBG-005 Curve editor gestures must remain child-local

**Status:** Historical lesson; current specific bug needs verification before
new changes. **Area:** UI/Win32. **Confidence:** Medium.

- **Symptom pattern:** Middle-mouse or repaint activity in a hosted curve editor
  can disturb workspace layout if the parent interprets child gestures/state.
- **Resolution principle:** Curve gesture ownership belongs to the curve child;
  hosted-page layout belongs to the projection/workspace. Repaint the smallest
  affected surface and use atomic child positioning.
- **Diagnostic hint:** Identify capture owner, coordinate conversion, and the
  first window receiving the gesture before editing layout code.
- **Do not assume:** Any present curve-layout issue has the same historical root
  cause.

### DBG-006 Node Library scroll triggered full workspace layout

**Status:** Fix Implemented and previously build/test/deploy verified.
**Area:** UI performance. **Confidence:** High.

- **Symptom:** Library wheel/expand animation felt janky.
- **Root cause/resolution:** Presentation-only scroll/transition updates were
  coupled to full workspace layout. They now update the Node Library viewport,
  use deferred child-window positioning, and repaint only the library region.
- **Protection:** Library scrolling/expansion and canvas model tests.
- **Do not assume:** Every library content change is presentation-only; actual
  workspace geometry changes still require layout.

### DBG-007 Node Library white flash or ghost rows

**Status:** Fix Implemented in the established presentation path.
**Area:** UI paint. **Confidence:** High for the contract.

- **Symptom:** White strips, ghost rows, or stale pixels during category
  expansion/collapse.
- **Root cause pattern/resolution:** Exposing intermediate child HWND states and
  erase/copy-bits behavior. Show/hide/move rows in one deferred batch, use
  `NOCOPYBITS`/no-erase dark repaint, and invalidate only the viewport.
- **Diagnostic hint:** Inspect intermediate z-order/visibility and erase flags,
  not only final rectangles.

### DBG-008 Dark-theme checkbox text and state

**Status:** Fix Implemented; Build/Test PASS; current runtime appearance must be
accepted manually. **Area:** UI/theme. **Confidence:** High.

- **Symptom:** Native themed checkbox text or background rendered inconsistently
  on dark pages.
- **Resolution:** Shared owner-draw semantic palette, readable disabled text,
  typed-state check rendering, and focus/hover/pressed cues. Matrix and
  Composite reuse the palette where appropriate without changing semantics.
- **Do not assume:** `WM_CTLCOLORBTN` alone controls every native themed pixel.

### DBG-009 Matrix editor/result defects: locate authority first

**Status:** General diagnostic contract; individual historical defects vary.
**Area:** Matrix. **Confidence:** High for ownership, low for unspecified bugs.

- **Symptom pattern:** Wrong result, stale connected input, or editor/runtime
  disagreement.
- **First inspection:** `MatrixSourceNodeState`/`MatrixNodeState`, connected
  source identity and revision, controller transaction, runtime invalidation,
  then hosted view. Invalid dimensions/counts must fail without replacing the
  existing matrix.
- **Protection:** Matrix operation, workflow, editor, I/O, and integration tests.
- **Do not assume:** Theme/layout code or a cloned HWND buffer is canonical, or
  that one-dimensional Series may be reshaped implicitly.

### DBG-010 Composite Preview blank behind visual modifiers

**Status:** Fix Implemented; focused Build/Test PASS; Runtime Acceptance
Pending. **Area:** Workflow projection. **Confidence:** High.

- **Symptom:** A direct Chart input rendered in Composite Preview, while the
  same visual connected through Style and/or Animation produced a blank layer.
- **Root cause/resolution:** The Composite Preview projection used the input
  node ID as a direct `WorkflowInstanceStore::FindVisual()` key. Modifier nodes
  intentionally own no duplicate visual snapshot, so lookup failed. The shared
  projection entry now resolves the canonical visual owner through
  `ResolveVisualProjectionContext()` before loading `editorSnapshot` and data or
  matrix bindings.
- **Protection:** Direct Chart and Chart -> Style -> Animation resolution tests;
  Missing/Ambiguous/Cycle/InvalidType continue to fail closed.

### DBG-011 Function hosted editor and blank Node Library row

**Status:** Fix Implemented; Build/Test PASS; Runtime Acceptance Pending.
**Area:** Workflow navigation/presentation. **Confidence:** High.

- **Symptom:** A Function node was created and recognized by the Inspector, but
  navigation did not open its hosted projection page. The corresponding Node
  Library row appeared blank.
- **Root cause/resolution:** Function was absent from the Workflow projection
  target allowlist used by tab open/close routing, and its owner-draw button ID
  was absent from the Node Library `WM_DRAWITEM` dispatch. A shared
  `IsWorkflowProjectionEditorTarget()` predicate now includes Function for both
  lifecycle paths, while the owner-draw registry and a dedicated localized
  `Function` / `函數` label restore the library row.
- **Protection:** Workflow canvas tests cover Function tab navigation, target
  classification, bilingual labeling, Function production, and the existing
  Function -> Style -> Animation -> Output chain.

### DBG-012 Hosted Preview moved but retained stale child rendering

- **Status:** Fix implemented; Runtime Acceptance Pending. **Area:** Workflow
  hosted-page geometry/repaint. **Confidence:** High from source contract and
  deterministic geometry tests.
- **Root cause:** Hosted content/scroll coordinates and Preview child-local
  coordinates had no explicit shared contract. The fallback move suppressed
  redraw, while page scrolling invalidated the parent but did not explicitly
  invalidate the moved owner-draw Preview child.
- **Resolution:** `BuildHostedPreviewGeometry()` is the coordinate authority:
  content coordinates minus scroll produce viewport placement; the renderer
  and hit testing always use `(0,0,width,height)` child-client coordinates.
  Moved Preview children are explicitly invalidated and fallback positioning
  no longer suppresses redraw.
- **Protection:** Initial/repeated/down/up scrolling, resize-after-scroll,
  scroll-after-resize, Wide/Medium/Narrow, DPI, child-bound equality, and
  mathematical-X round trips have deterministic coverage.

### DBG-013 Interactive Function Preview flashed during point drag

**Status:** Fix implemented; Build/Test PASS; Runtime Acceptance Pending.
**Area:** Hosted Function Preview repaint. **Confidence:** High.

- **Root cause/resolution:** one analysis gesture invalidated the same owner-draw
  Preview more than once, while the child erased before the complete base
  Function plus dynamic analysis overlay had been presented. The child now
  suppresses erase, the redundant invalidation is removed, and one compatible
  memory surface composes/presents the complete frame.
- **Protection:** the existing Function renderer remains the only drawing
  authority; the change is repaint policy, not a second static/dynamic renderer.

### DBG-014 PR60 Gate C hosted lifecycle, scroll and analysis-channel runtime gaps

**Status:** Historical partial fix; focused Build/Test passed, but Runtime
Acceptance found remaining Function layout overlap. **Area:** Workflow hosted
projection lifecycle and Function editor presentation/state wiring.
**Confidence:** Transition lifecycle and typed analysis-toggle fixes remain
source-confirmed; the Function layout conclusion requires re-verification after
DBG-015.

- **Transition symptom/root cause:** the shared projection-target predicate and
  tab model included `Transition`, but `WindowClient` still had separate
  hand-written Navigate and rename allowlists that stopped at Analysis. The tab
  therefore became active while the central hosted projection HWND was never
  shown. Both paths now consume `IsWorkflowProjectionEditorTarget()`.
- **Function scroll partial fix:** Function controls were positioned from
  an already-scrolled workspace origin while the page also maintained hosted
  content coordinates, leaving two implicit coordinate conventions and stale
  placement after scroll-range re-clamping. Function controls now have stable
  logical content rectangles and cross one `ProjectHostedContentRect()` boundary
  before `DeferWindowPos`. This corrected one projection defect but did not prove
  the section rectangles themselves were disjoint; Runtime Acceptance later
  exposed a separate logical-region overlap documented in DBG-015.
- **Compact layout:** Wide/Medium use paired point/integral fields and a two-column
  analysis-toggle grid. Narrow safely falls back to one column. Analysis Results
  is a separate region; numeric result updates do not relayout the page.
- **Integral animation symptom/root cause:** `Animate upper bound` was an
  owner-draw semantic toggle but was omitted from typed-toggle handling, while
  its event path read `BM_GETCHECK`. Owner-draw HWND state consequently did not
  update `integralUpperSource`. The toggle now updates typed
  `MathematicalAnalysisState` directly; progress/easing resolves through
  `ResolveAnimatedAnalysisState()` and the existing `EvaluateAnalysis()` path.
- **Protection:** Transition hosted allowlist/close-reopen, deterministic hosted
  control scroll projection, Manual/Animation source switching, 0/50/100 upper
  bound animation, existing easing, x-squared integral, invalid bounds, and Point
  X animation remain covered. Formal/Composite Transition stays fail-closed.

### DBG-015 Function hosted page had split layout/visibility authority and overlapping logical regions

**Status:** Historical partial fix; deterministic Build/Test PASS, Runtime
Acceptance FAIL. **Area:** Workflow Function hosted page layout, contextual
visibility, and scrolling. **Confidence:** High only for logical-model
non-overlap; the missing child-containment invariant was later resolved by
DBG-016.

- **Confirmed root cause:** `CalculateFunctionWorkspaceLayout()` placed Analysis
  from the maximum of Domain and Preview bottoms but omitted the Display Range /
  Appearance bottom. The HWND projection therefore received already-overlapping
  logical rectangles. Hotfix A's correct scroll projection could not repair that
  upstream geometry. Contextual `ShowWindow()` calls were also a second
  visibility authority outside the placement pass.
- **Single authority:** one Function layout pass now builds a per-control logical
  rectangle plus typed visibility. It computes all section bottoms and content
  height, clamps scroll once, projects content coordinates once, then applies
  position and show/hide state together in one `DeferWindowPos` batch. Creation
  coordinates and current HWND visibility are not layout inputs.
- **Responsive contract:** Wide uses two paired property rows beside Preview;
  Medium keeps Domain/Display Range paired and flows Appearance then Analysis;
  Narrow stacks Definition, Preview, Domain, Display Range, Appearance,
  Analysis controls, and Results. Every section participates in content height.
- **Protection:** all seven regions are positive and pairwise disjoint at Wide,
  Medium, Narrow, and representative high DPI; resize round trips are
  deterministic; scroll projection and negative-offset clamping are covered.
  These tests prove the logical model only. Runtime Acceptance still showed
  Domain/Display Range and Appearance/Analysis misplacement, so they do not
  prove complete live-child ownership, projected-to-actual HWND equality, or
  stale-paint correctness. Transition behavior remains unchanged.

### DBG-016 Function hosted page runtime geometry truth audit

**Status:** Production minimal fix implemented; Runtime Acceptance pending.
**Area:** Function live child ownership, coordinate projection, HWND commit,
and logical section containment. **Confidence:** High from one correlated
runtime pass plus source-level geometry reconstruction.

- **Runtime truth:** the correlated pass contained 112 live children and 112
  managed placements, with zero unmanaged, duplicate, stale, wrong-parent, or
  visibility cases. Projected and actual HWND rectangles agreed apart from the
  native Win32 ComboBox height convention. Ownership, scroll projection,
  `DeferWindowPos`, and repaint were therefore excluded.
- **Root cause:** section-vs-section non-overlap was too weak an invariant.
  Definition used a fixed 390-DPI-unit budget while its 39-button Math Pad has
  a width-dependent row count. Helper value, Coefficient, and Exponent were
  consequently placed beyond Definition's bottom and into Domain even though
  the section rectangles themselves were disjoint.
- **Production fix:** `FunctionEditorCore` now owns a pure Definition panel
  metric covering Expression, Math Pad, and one/two-row helper geometry. Both
  the workspace section budget and HWND placement consume that metric. Narrow
  Analysis similarly reserves its stacked point/integral rows. Projection and
  the single deferred HWND commit remain unchanged.
- **Diagnostic contract:** after each Function layout commit, Debug builds
  inventory every direct live child and correlate semantic ID, HWND, parent,
  class, section, logical rect, projected rect, actual parent-client rect,
  visibility, responsive tier, scroll, and DPI. Summary counters identify
  unmanaged, duplicate, stale, wrong-parent, rect-mismatch, and visibility-
  mismatch cases, now including child-to-owner-section containment. Actual
  screen rectangles are mapped into the hosted page client coordinate space
  before comparison. Native ComboBox-selected-item height is recorded but is
  not treated as a layout mismatch because Win32 controls that height.
- **Prevention:** section pairwise non-overlap and visible-child containment are
  both required. Responsive and visibility variants must satisfy the latter;
  fixed section constants alone are not sufficient proof.

### DBG-017 Function hosted page retained stale pixels after scroll

**Status:** Production fix implemented; Runtime Acceptance pending. **Area:**
Function hosted-page scroll, visibility changes, responsive resize, and
owner-draw presentation. **Confidence:** High from the DBG-016 geometry truth
and the current Win32 repaint transaction.

- **Classification:** Hotfix C substantially corrected the initial geometry,
  while residual artifacts appeared only after scroll or interaction. The
  correlated geometry pass still reported 112/112 managed children, matching
  projected/actual rectangles, correct parents, and zero containment mismatch.
  The residual defect is therefore presentation/repaint divergence, not a new
  layout or projection defect.
- **Root cause:** the atomic `DeferWindowPos` commit was followed only by
  `InvalidateRect(root, nullptr, FALSE)`. The hosted root has no class
  background brush or independent full-frame `WM_PAINT`, so exposed pixels at
  old child positions were not guaranteed to be erased. Win32 could also copy
  child bits while moving dark owner-draw controls.
- **Damage contract:** changed controls contribute their old visible rectangle
  and new visible rectangle; hide contributes the old rectangle and show the
  new rectangle. The rectangles are merged into one clipped HRGN after the
  geometry commit, then invalidated once with erase and child propagation.
  Resize/first layout alone may damage the full client. Unchanged local layout
  does not become a full-page redraw.
- **Owner-draw rule:** changed children use `SWP_NOCOPYBITS`; unchanged HWNDs
  are not repositioned. Parent `WM_ERASEBKGND` fills only the invalid paint
  clip for Function. Preview remains independently invalidated and retains its
  off-screen composition plus single `BitBlt` presentation.
- **Protection:** deterministic damage tests cover moved old/new rectangles,
  hidden/shown controls, unchanged local geometry, and independent Preview
  damage. DBG-016 geometry and containment diagnostics remain enabled until
  Runtime Acceptance.

### DBG-018 Generated Transition Preview and baseline invalidation authority

**Status:** Production implementation complete; Runtime Acceptance pending.
**Area:** Workflow Transition, downstream Preview resolution, Bar baseline
draft projection, and editor-local playback. **Confidence:** High from source
trace and deterministic tests; live timing/presentation remains user-verified.

- **Visual authority:** canonical Chart/Function state remains in
  `VisualNodeState.editorSnapshot`. A Transition frame is an immutable
  `GeneratedVisualResult` descriptor referencing stable A/B producer IDs and
  normalized/eased progress; it is an evaluation result, not another canonical
  state or an ephemeral graph node.
- **Projection contract:** one cycle-safe resolver materializes Function Morph,
  Tangent Motion, Synchronized, Integral Animation, or compatible same-family
  Bar/Line/Scatter state. Transition Preview and Composite consume that same
  result. Invalid topology, mixed representations, mismatched chart families,
  mismatched point counts/domains, and non-finite inputs fail closed.
- **Baseline Preview root cause/repair (PR62 Hotfix B):** the two-row hosted
  combo (Zero/Custom) used its row index as the four-value runtime enum
  (Zero/Mean/Previous/Custom). Custom therefore became Mean, and enum Custom=3
  could not populate a two-row combo. `BaselineModeFromProjectionSelection`
  maps 0->Zero and 1->Custom; `ProjectionSelectionFromBaselineMode` performs
  the inverse. Mean/Previous intentionally have no selected UI row and are
  preserved until an explicit supported choice. The existing page-owned typed
  draft drives live Preview; explicit Apply alone commits canonical state.
  Invalid custom input preserves the last valid candidate.
- **Playback contract:** `PreviewPlaybackState` is editor-local and owns one
  normalized time. Duration maps elapsed seconds only; evaluation at a given
  normalized value is duration-independent. A 17 ms UI timer is created only
  during Play and destroyed on Stop/end/page rebuild/destruction. Each changed
  frame is rendered off-screen and presented once; static state does not poll.
- **Formal boundary:** editor-local preview time is not a Formal clock.
  PR62's explicit generated Output evaluation uses normalized temporal context;
  no resolver reads a wall clock or UI playback controller.
- **Dual source boundary (PR62 Hotfix B):** hosted Animation selects Internal
  Playback or AviUtl2 Host. Both produce `TemporalEvaluationContext`; percent
  text/slider display is rounded, while evaluation retains full normalized
  precision. `PreviewPlaybackState` owns Internal progress/duration/play/stop;
  the 17 ms timer exists only during playback and stops when the page hides.
  Internal playback never authors the native Progress track. Curve placement
  uses the existing responsive right Preview column, stacking at narrow widths.
- **Host range mapping:** `FromHostRange(value,start,end)` maps ordered endpoints
  to 0..1 and clamps. Reverse ranges are supported; equal/nonfinite ranges fail
  closed. Host Start/End are canonical animation settings, appended as
  `Animation Host Start` / `Animation Host End` Host fields (defaults 0/100).
  FrameProcessor maps raw Host Progress before animation/Composite consumption.
  Source selector and preview duration remain editor-local; Formal does not
  consult them. Invalid Host mapping holds the last Preview and rejects the
  Formal frame rather than inventing a temporal endpoint.
- **Legacy Host Progress debt:** `WindowClient.cpp` retains the lifecycle-safe
  100 ms native track reader/status poll, now passing raw values to visible
  Host-source hosted Animation pages. It still follows the selected Basic_S
  object; native timeline/object-binding improvements are separate work.
  Legacy preview globals and `AnalysisAnimation::HostProgressAdapter` retain
  percent compatibility; migrate callers individually to normalized context.
  `FrameProcessor.cpp` still logs raw Progress in the pre-existing PR23 audit.
  Native `FilterItems::displayProgress` remains the Host input contract.

### DBG-019 Native launcher stale pixels can mimic foreign child controls

**Status:** Production fix implemented; Runtime Acceptance pending. **Area:**
Host window-client child ownership and paint. **Confidence:** High from focused
source trace and deterministic ownership/layout tests; dock presentation remains
user-verified.

- **Symptom:** The SDK-registered Workflow launcher appeared to contain repeated
  Legacy labels/edits while docked or resized.
- **Root cause:** Legacy controls were not children of the launcher: their sole
  creation path remained `WindowProc -> CreatePanels(legacyRoot)`. The launcher
  class had no background brush and its procedure handled neither `WM_PAINT` nor
  `WM_ERASEBKGND`, so Host dock composition exposed stale pixels from previously
  drawn client surfaces.
- **Resolution/protection:** Legacy and launcher windows now receive explicit
  typed roles at `WM_NCCREATE`. The launcher owns one window-local Open Workflow
  button handle, paints its complete background, and applies one DPI-aware
  button layout. Destruction removes the window-local handle; no shared legacy
  child registry or reparenting is used.
- **Diagnostic hint:** Before treating repeated UI as HWND ownership, prove the
  child parent chain and then check whether the apparent controls survive a
  complete background repaint.

## 6. Architecture Decisions

| Decision | Status | Rationale |
|---|---|---|
| Workflow UI does not duplicate canonical EditorState | Established | Legacy and Workflow must edit the same object semantics and renderer path. |
| Style/Animation modifiers resolve a deterministic Visual target set | Established; Runtime Acceptance Pending | Editor projection supports stable NodeId ordering, deduplication, cycle-safe resolution, mixed-value display, and dirty-property patching without duplicating canonical `editorSnapshot` state. |
| Statistical modifiers remain single-target | Established | Analytical applicability and ownership remain tied to one canonical upstream Visual owner; multi-target Statistical behavior is deferred. |
| Multi-target Formal output fails closed | Established boundary | Runtime `VisualOutput` and Output/Composite authority still represent one visual. Supporting a formal visual collection would require a new scene/collection contract, so the editor must not silently choose the first target. |
| Statistical Analysis is a `VisualOutput` modifier | Established | Existing statistics and Host fields remain in the upstream editor snapshot/runtime. |
| Function is an independent Visual Producer | Established | It owns stable node identity and canonical visual state, while reusing the existing Function engine and Formal/Preview renderer path rather than duplicating mathematics. |
| Workflow Function input shares the Legacy edit core | Established | The hosted page consumes the shared math-pad catalog, delimiter editing, selection replacement, and parser/evaluator authority. It must not create a second expression language or canonical draft state. |
| Function Domain and Display Range are distinct | Established | Domain Minimum/Maximum are X sampling bounds; Display Range is the Y viewport policy and bounds. UI wording and state mapping must preserve this distinction. |
| Function analysis state is editor-local and typed | Established; Runtime Acceptance Pending | Point X, overlay toggles, and integral bounds are analysis parameters, not Function definition or Host state. Per-node state is shared by mouse and numeric input and does not mutate canonical `EditorState`. |
| Mathematical analysis is time-source independent | Established | `EvaluateAnalysis(function, parameters)` receives no clock. Gate B implements Manual/Interactive input; future Animation/Transition sources must drive the same point parameter rather than bind it to Host Progress. |
| Analysis animation consumes normalized progress | Established; Runtime Acceptance Pending | Manual scrub, internal animation, future Transition, and Host compatibility cross a `NormalizedProgress` boundary. `HostProgressAdapter` is the only Host-percent adapter; analysis channels do not read or write Host Progress. |
| Analysis parameters are independent animation channels | Established; Runtime Acceptance Pending | Point X and integral upper bound each own target/start/end/progress/easing and resolve into one `MathematicalAnalysisState` before the sole `EvaluateAnalysis()` path. |
| Function workspace logical layout authority | Production fix complete; Runtime Acceptance pending | Definition section extent and child placement share width/DPI-aware metrics; Narrow Analysis reserves stacked rows. One scroll projection and one deferred HWND commit remain authoritative. Tests require both section non-overlap and child-content containment. |
| Transition is a typed generated-Visual processor | Implemented; Runtime Acceptance Pending | Stable `visual.a` top input, `visual.b` bottom input, and `visual.out` right output identities feed an immutable editor-runtime descriptor. The shared projection resolver supports Function Morph, Tangent Motion, Synchronized, Integral Animation, and compatible same-family Bar/Line/Scatter transitions. |
| Universal Transition representation is capability-based | Foundation implemented; Runtime Acceptance Pending | Endpoints advertise any combination of 0D anchors, 1D curves, and 2D regions plus typed Independent/Ordered/Chain-connected/Continuous/Closed topology. Bar, Line, Scatter, Polar/Pie, Function, and region-backed producers adapt into this model without a chart-pair class matrix. |
| Transition correspondence is weighted and data-independent | Foundation implemented | `CorrespondenceEdge` stores stable source/target indices and a positive relative-contribution weight. Explicit correspondence supports 1:1, 1:N, N:1, and N:M; weights never mutate canonical data values. Invalid indices, weights, coverage, and empty endpoints fail closed. |
| Automatic correspondence is center-balanced | Foundation implemented | Contiguous groups use `q=floor(items/groups)` and distribute remainders to mirrored center groups before moving outward. Balance (`max-min<=1`), symmetry, centrality, deterministic tie-break, and linear complexity are preserved; 4-to-6 is `[1,2,2,1]` and 8-to-3 is `[3,2,3]`. |
| Transition strategies resolve from capabilities | Foundation implemented | Automatic uses endpoint representation/topology context: region pairs prefer Region Morph, independent-to-chain/chain-to-independent prefer Connect/Disconnect, curve pairs prefer Curve Morph, and region/anchor boundaries prefer Collapse/Expand before generic Position/Direct/Crossfade fallback. Explicit typed selections remain stable and fail closed when endpoint changes make them incompatible. |
| Transition Appearance is orthogonal typed state | Liquid MVP implemented; Runtime Acceptance Pending | Strategy selection remains capability-driven and independent from appearance. Standard preserves PR64 frame geometry exactly. Liquid adds deterministic, stateless spatial propagation plus bounded closed-region deformation for Region Morph, Collapse, Expand, and Direct Reassemble; unsupported strategies explicitly retain Standard geometry. Fluidity, bounded quality, and split/merge event progress are canonical Transition state, not a second mapping authority. |
| Function–Chart Transition is a contextual universal mode | Implemented; Runtime Acceptance Pending | Exactly one Function endpoint resolves a dedicated typed mode and reuses the universal capability/correspondence runtime. Function–Function retains specialized modes; Chart–Chart resolves Chart Transition instead of inheriting the legacy Tangent Motion default. No fitting or second mapping system is introduced. |
| Cross-visual geometry is transition-owned and immutable | Implemented; Runtime Acceptance Pending | `CrossVisualTransitionRuntime` adapts canonical Chart/Function output to normalized anchors, curves, or regions, then evaluates correspondence branches at an explicit eased time. Transition-only resampling never changes Data, Function definitions, or renderer-owned source geometry. Bar 4 to Pie 6 uses the shared center-balanced `[1,2,2,1]` mapping rather than a pair-specific engine. |
| Native Workflow entry is a stateless Host window client | Implemented; Runtime Acceptance Pending | The SDK-supported `register_window_client` launcher owns only an `Open Workflow` button. Activation delegates to the existing single Workflow window/model authority; registration performs no object, timeline, Progress, or other runtime Host-state access. |
| Transition downstream Preview is generic | Implemented; Runtime Acceptance Pending | Style/Animation target resolution traverses Transition to stable canonical owners, while Composite receives an already resolved projected Visual plus optional analysis overlay. Neither consumer interprets Transition modes, and no ephemeral graph nodes are created. |
| Transition Formal temporal output requires explicit time | Established boundary | Runtime `VisualOutput` remains a reference to canonical visual state. A generated Formal frame must receive caller-supplied `TemporalEvaluationContext`; resolution never selects A/B, reads editor-local playback implicitly, or introduces a hidden clock. |
| Workflow-to-Formal Projection Independence | Known v2.0 integration debt | Preview/Composite can consume generated immutable transition geometry, while Host Formal projection still serializes legacy-compatible `EditorState` and has no bounded canonical transport for a temporal geometry frame. PR64 deliberately does not bypass this boundary or introduce a hidden clock. |
| Editor Preview playback has one local normalized-time authority | Implemented; Runtime Acceptance Pending | `PreviewPlaybackState` owns progress, duration, playing state, and dirty state. Play continues, Play at 100% restarts, Stop holds, scrub shares the same progress, and the 17 ms timer exists only while playing. Preview duration changes speed only and never reads/writes Host Progress. |
| Preview invalidation is dirty-driven | Implemented; Runtime Acceptance Pending | Chart (including Bar baseline), Style, Analysis, Transition time, and Composite graph changes enter explicit invalidation paths. Static Transition Preview has no timer. Hosted Preview and Composite continue to render complete off-screen frames and present once. |
| Full Temporal scheduling remains deferred | Established boundary | No global timeline, clip sequencing, segment scheduling, or Formal duration remapping exists. PR61's controller is editor-local groundwork only. |
| Function numerical analysis fails closed | Established | First/second derivatives use scale-aware central or boundary-safe one-sided differences; definite integration uses adaptive Simpson evaluation. Invalid expressions, domain violations, discontinuities, and non-finite samples yield no overlay/result rather than NaN geometry. |
| Curve Fitting is separate from Animation Curve | Established boundary | Fitting requires evaluable mathematical curve semantics; animation curve maps time/progress. |
| Preview and Formal share calculations/render semantics | Established | Parity defects are fixed at shared state/geometry authority, not by visual tuning. |
| Matrix hosted editor does not own calculation semantics | Established | Store/controller/runtime remain authoritative; the HWND is an editor. |
| Node Library Tools are not graph Nodes | Established | Presentation/export/settings tools must not masquerade as executable typed nodes. |
| Output Apply is explicit | Established | Draft edits and graph evaluation do not silently mutate Host formal state. |

## 7. Problem Location Index

| Symptom | First places to inspect | Diagnostic priority, not guaranteed cause |
|---|---|---|
| Toggle visible but no state change | semantic toggle binding; typed projection draft; page-specific candidate copy; Apply mapping | Prove typed state changed before paint/Host investigation. |
| Preview correct, Formal wrong | draft vs applied revision; Host write/readback; Output authority; formal binding and FrameProcessor | Find the first differing value, then renderer. |
| Workflow page blank after modifier | `ResolveVisualProjectionContext`; upstream connection/type; store visual owner; applicability | Missing/ambiguous/cycle/invalid must remain blank/fail closed. |
| Multi-target Style/Animation overwrites unrelated values | `ResolveVisualTargetSet`; mixed/dirty masks; draft patch preflight; deterministic target order | Mixed is not default. Only explicitly dirty properties may patch every resolved canonical target; missing targets must abort before any commit. |
| Node Library scrolling is slow | library-local scroll state; full `Layout`; transition timer; invalidation region | Separate presentation update from workspace geometry update. |
| Node Library flashes/ghosts | deferred child HWND batch; show/hide order; erase/copy-bits; dark background paint | Inspect intermediate frames. |
| Curve interaction corrupts layout | mouse capture/gesture owner; child-to-parent coordinates; hosted page layout; repaint scope | Do not patch curve math first. |
| Matrix editor result is wrong | store-owned matrix state; input source IDs/revisions; controller commit; runtime invalidation; operation core | Verify source A/B and history before UI. |
| Background image crashes or is absent | Host state -> predicate -> resource/cache -> placement -> upload -> texture -> object-resource draw -> overdraw; formal link/deploy identity | Do not collapse all stages into “WIC issue.” |
| Apply crashes late in a large transaction | formatted-value allocator/capacity guard; callback lifetime; first failing Host call | Never disable debug bounds checks or clamp silently. |
| UI and Formal appear to use different objects | PID/session, object/effect identity, active Workflow owner, deployed Formal/UI hashes | Correlate one clean session before changing persistence. |
| Composite Formal output is missing | unique Output authority; composite store state; bounded transport validation/readback; element visibility/z-order; formal target clipping | Respect payload and element/value limits. |
| Export differs from canvas | Workflow scene construction, export plan bounds/scale/background/grid, PNG rasterizer or SVG serializer | Export does not capture HWNDs. |

## 8. Notes Change Log

| Date | PR / Gate | Change |
|---|---|---|
| 2026-08-31 | Documentation bootstrap after PR57/PR59 Gate A work | Created current architecture map, stable contracts, deferred index, debug knowledge base, architecture decisions, and problem-location index. |
| 2026-08-31 | PR59 Runtime Hotfix A | Recorded the confirmed Composite Preview modifier-chain lookup failure and canonical resolver fix; runtime acceptance remains pending. |
| 2026-08-31 | PR59 Gate B | Recorded the multi-target Style/Animation editor foundation, canonical mixed/dirty patch contract, renderer-reuse tiled Preview adapter, single-target Statistical boundary, and fail-closed Formal collection limitation; runtime acceptance remains pending. |
| 2026-09-01 | PR59 Gate C | Recorded editor-local stable-NodeId target selection and the independent Function Visual Producer/hosted page; selected-only Preview/Apply and Function -> Style -> Animation -> Output are implemented, while multi-target Formal collections remain fail-closed. |
| 2026-09-01 | PR59 Runtime Hotfix B | Recorded the missing Function projection-target routing and Node Library owner-draw registration; shared tab lifecycle classification and bilingual Function labeling are implemented, with runtime acceptance pending. |
| 2026-09-01 | PR60 Gate A | Embedded the shared Legacy math-input panel into the hosted Function page, preserved one expression draft/parser/evaluator authority, clarified Domain versus Display Range, retained the existing appearance and Preview/Apply pipelines, and added responsive input-panel coverage; runtime acceptance remains pending. |
| 2026-09-01 | PR60 Gate B | Established hosted Preview content→viewport→child-client→plot→mathematical coordinate authority, fixed moved-child repaint, compacted the Animation Curve surface, added time-independent numerical Function analysis and editor-local per-node state, and integrated point/tangent/derivative/integral interaction overlays; runtime acceptance remains pending. Gate C animation/transition semantics remain deferred. |
| 2026-09-01 | PR60 Gate C | Added the responsive Function/Analysis spatial workspace and buffered non-erasing interactive Preview; established normalized progress, Host adapter, multi-channel point/integral animation, and the Transition prototype with top/bottom/right ports and editor-local Function/Tangent/Synchronized Preview. Formal/Composite Transition output and full Temporal scheduling remain fail-closed/deferred; runtime acceptance is pending. |
| 2026-09-02 | PR60 Gate C Runtime Hotfix A | Unified Transition hosted lifecycle routing, projected all Function child controls from stable content geometry, compacted analysis controls/results, and repaired the typed Integral Upper Bound animation toggle. Focused validation passes; runtime acceptance remains pending. |
| 2026-09-02 | PR60 Runtime Hotfix B | Downgraded Hotfix A's Function layout conclusion to a historical partial fix; corrected the omitted Display Range/Appearance boundary, unified Function position and visibility into one post-clamp deferred placement authority, and added complete responsive region regression coverage. Runtime acceptance remains pending. |
| 2026-09-02 | PR60 Runtime Hotfix C diagnostic | Marked Hotfix B as model-level only after Runtime Acceptance still failed, and added Debug-only post-commit live-child/parent/projected/actual/visibility geometry correlation. Root cause and production fix remain pending one correlated AviUtl2 run. |
| 2026-09-04 | PR61 | Added immutable generated-Visual descriptors, shared Function/integral/compatible-chart Transition projection for editor and Composite Preview, multi-owner downstream modifier resolution, centralized dirty reasons, and one editor-local Play/Stop/scrub/duration controller. Formal temporal output remains explicitly fail-closed pending a canonical time authority; Runtime Acceptance is pending. |
| 2026-09-04 | PR62 | Added explicit `TemporalEvaluationContext` as the clock-free normalized-time authority; Preview playback/scrub and explicit Formal Output projection now use the same generated-Visual resolver and easing path. Transition emits its own producer identity through typed `VisualOutput` rather than selecting A/B. Baseline Preview uses a dedicated typed draft path, Function morph/tangent/integral semantics share one eased time, and incompatible cross-chart morphs report an explicit unsupported status. PR61 file diagnostics are compile-disabled in production. Runtime Acceptance is pending. |
| 2026-09-05 | PR63 | Added typed multi-representation/topology endpoint capabilities, weighted 1:1/1:N/N:1/N:M correspondence, deterministic center-balanced automatic grouping, and capability-driven strategy resolution with Crossfade fallback. `GeneratedVisualResult` carries the resolved plan as immutable metadata while existing Function/Chart executors and `TemporalEvaluationContext` remain authoritative. Appearance has a narrow deformable-geometry seam; Liquid and full cross-visual geometry execution remain future work. Runtime Acceptance is pending. |
| 2026-09-05 | PR64 | Connected universal correspondence to deterministic normalized Anchor/Curve/Region geometry execution, including split/merge, Position/Curve/Region morph, Collapse/Expand, Connect/Disconnect, Direct Reassemble, and Crossfade. Transition and Composite Preview consume the same immutable frame and explicit `TemporalEvaluationContext`; Liquid remains outside the Appearance boundary. Added an SDK-registered stateless `Open Workflow` launcher that delegates to the existing Show-or-Activate authority. Workflow-to-Formal temporal projection independence remains explicitly deferred; Runtime Acceptance is pending. |
| 2026-09-05 | PR64 Runtime Hotfix A | Isolated the Native Workflow launcher from Legacy editor children with typed window-client roles and window-local button ownership. Added complete launcher background paint and DPI-aware dock layout so stale Host-composition pixels cannot masquerade as repeated Legacy controls; Runtime Acceptance is pending. |
| 2026-09-06 | PR65 | Added the six-section Transition Editor, capability-derived typed Strategy selection, orthogonal Standard/Liquid Appearance state, Fluidity, bounded Quality, and typed Split/Merge event progress. Liquid deterministically deforms supported immutable closed-region frames while preserving endpoints, correspondence branches, and Standard geometry; Preview and Composite consume the same presented frame. Position, Curve, Connect, Disconnect, Crossfade, specialized Function modes, and Formal temporal output retain explicit Standard/fail-closed boundaries. Runtime Acceptance is pending. |
| 2026-09-06 | PR65 Runtime Hotfix A | Added deterministic Liquid spatial propagation through the existing strategy runtime, contextual Automatic resolution with visible resolved strategy, and a dedicated Function–Chart universal mode. Corrected hosted Function footer controls to use the same content-coordinate layout and single scroll projection as Appearance and other sections. Formal generated-geometry transport remains deferred; Runtime Acceptance is pending. |

### Maintenance policy

Update this file when a canonical owner changes, a node family/typed-port
contract is added, a confirmed root cause has reusable diagnostic value, a
deferred blocker changes, or a note becomes obsolete. Do not update it for
ordinary spacing/wording changes, routine build logs, every commit, or trivial
compile fixes. Patch the relevant section; do not append a second version of
the same architecture. Runtime-dependent issues may be marked `Resolved` only
after AviUtl2 Runtime Acceptance.
