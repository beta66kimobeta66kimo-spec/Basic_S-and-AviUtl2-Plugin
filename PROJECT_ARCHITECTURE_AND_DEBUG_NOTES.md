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
| Visual Transition | Universal geometry, Liquid, and bounded Formal temporal runtime implemented | Canonical Workflow-to-Formal temporal projection authority | Preview evaluates canonical graph state directly. Explicit Output Apply serializes immutable typed endpoint geometry into seven append-only Host descriptors (each <=1024 bytes); Formal reconstructs the same capability plan and evaluates it from Host Progress through `TemporalEvaluationContext`. Unsupported or malformed transports fail closed. |
| Temporal Mapping/Workspace | Deferred | Typed temporal resource and ownership model | Host Progress alone supplies a full temporal graph. |
| Dashboard | Standalone fixed-layout foundation implemented; Runtime Acceptance Pending | Cards derive independent mapping/style from the shared canonical `TypedDataset`; Preview and PNG share `RenderDashboardFrame` | Freeform/nested layouts, interactive filtering, Dashboard video timeline, and AviUtl2 Formal transport are not part of PR #107. |
| Global Settings | Legacy/global intentionally | Process-level settings workspace | Language/theme/preferences belong to a selected visual. |
| Matrix Operation clone issue | Needs verification before redesign | Audit editor/controller ownership and actual runtime reproduction | Historical reports prove a current clone defect. |
| Rotation | Deferred | Composite/visual transform schema and renderer support | Placement currently includes rotation. |
| Workflow organization and presentation history | Typed persistence/history foundation implemented; Runtime Acceptance Pending | `WorkflowCanvasModel` owns live presentation; `WorkflowPresentationDocument` is the versioned durable representation; `WorkflowPresentationHistory` owns the bounded editor-local transaction stack | Collapsed proxies remain derived. Presentation load/undo never mutates `WorkflowGraph`, runtime, Temporal, Preview, Composite, or Formal authority. Canonical project-file/Host transport and atomic semantic Duplicate history remain deferred until their owning persistence/semantic-command authorities exist. |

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
| Function is an independent Visual Producer | Established | It owns stable node identity and canonical visual state, while reusing the existing Function engine and Formal/Preview renderer path. Its mathematical definition is parsed through `MathematicalRelation`; Function is an explicit visual projection rather than a second mathematical authority. |
| MathematicalRelation is the mathematical semantic authority | Implemented foundation; Runtime Acceptance Pending | One shared expression AST recognizes typed x/y/z/t variables. Equality clauses classify Explicit Y-from-X, Explicit X-from-Y, Implicit residual, Piecewise Exclusive, MultiBranch Concurrent, or bounded 2D Parametric relations. Legacy expression-only state is deterministically interpreted as `y = expression`. General implicit solving, nonlinear systems, CAS, and 3D projection fail closed and remain deferred. |
| RelationProjectionContext is the analysis/presentation authority | Implemented; Runtime Acceptance Pending | One derived context identifies the independent/dependent/parameter variables and Cartesian axis mapping for Y-from-X, X-from-Y, Piecewise, bounded MultiBranch, Parametric2D, and valid-but-not-projectable Implicit relations. Analysis labels, domain meaning, Preview point interaction, derivative notation, tangent geometry, and integral meaning consume this context instead of rediscovering an `f(x)` orientation. Tangents use a Cartesian direction vector: `(1,dy/dx)`, `(dx/dy,1)`, or `(dx/dt,dy/dt)`. |
| Domain and analytical outcomes are typed | Implemented foundation; Runtime Acceptance Pending | Included/open/closed intervals and point/interval exclusions distinguish outside-domain, explicitly excluded, undefined-expression, and finite values. Numeric one-sided limits, continuity, derivative/tangent, and integral results retain finite/infinite/does-not-exist/undefined/unsupported distinctions; classifications are bounded heuristics, not symbolic proof. |
| Singular analysis and presentation use separate evidence | Implemented; Runtime Acceptance Pending | One-sided infinite limits require scale-aware, multi-sample directional growth evidence rather than a fixed magnitude threshold. A non-finite point value makes the derivative undefined. Independently confirmed vertical asymptotes may trim only rapidly diverging branch tails near the asymptote; steep continuous curves retain their sampled geometry. |
| RelationSystem is a bounded typed mathematical aggregate | Implemented; Runtime Acceptance Pending | A system owns 2-8 stable relation identities and a versioned representation. Its numerical solver supports explicit Y-from-X pairs, explicit X-from-Y pairs, and bounded mixed Y-from-X/X-from-Y composition with deterministic scanning, refinement, domain filtering, tangential-root detection, and duplicate merging. Structural overlap is distinguished from no finite intersection; general implicit/nonlinear systems fail closed. |
| MathPresentation is derived, never canonical | Implemented bounded foundation; Runtime Acceptance Pending | A stable semantic presentation tree is derived from MathematicalRelation AST/domain and RelationSystem state. It provides identifiers, operators, superscripts, fractions, radicals, parentheses, relation operators, sequences, domain notation, and shared brace-row structures for Piecewise and systems. Source text/AST/domain remain authoritative; presentation is excluded from persistence and currently supplies bounded semantic/layout metadata rather than a TeX engine or full caret geometry. |
| Formula animation has a typed future boundary | Deferred | Stable MathPresentation semantic identities are intended to support future AST rewrite, symbol correspondence, and temporal formula layout. PR72 adds no formula animation, transition clock, matrix animation, CAS, or rich-text authority. |
| Fitting projects into MathematicalRelation | Implemented bounded adapter | Linear and Polynomial 2-5 results construct the same typed polynomial relation and retain fit metadata. Moving Average remains a non-algebraic smoothing model and is never represented as a fake equation. A canonical Workflow model-resource port remains deferred. |
| Workflow Function input shares the Legacy edit core | Established | The hosted page consumes the shared math-pad catalog, delimiter editing, selection replacement, and parser/evaluator authority. It must not create a second expression language or canonical draft state. |
| Function Domain and Display Range are distinct | Established | Domain Minimum/Maximum apply to the resolved independent variable (`x`, `y`, or parameter `t`); Display Range remains the existing Cartesian viewport policy. UI wording and state mapping must preserve this distinction. |
| Function analysis state is editor-local and typed | Established; Runtime Acceptance Pending | The legacy `pointX` storage member now means one canonical independent scalar resolved through `RelationProjectionContext`; it is not an additional x/y/t state. Overlay toggles and integral bounds are analysis parameters, not Function definition or Host state. Per-node state is shared by mouse and numeric input and does not mutate canonical `EditorState`. |
| Mathematical analysis is time-source independent | Established | `EvaluateAnalysis(function, parameters)` receives no clock. Gate B implements Manual/Interactive input; future Animation/Transition sources must drive the same point parameter rather than bind it to Host Progress. |
| Analysis animation consumes normalized progress | Established; Runtime Acceptance Pending | Manual scrub, internal animation, future Transition, and Host compatibility cross a `NormalizedProgress` boundary. `HostProgressAdapter` is the only Host-percent adapter; analysis channels do not read or write Host Progress. |
| Analysis parameters are independent animation channels | Established; Runtime Acceptance Pending | Point X and integral upper bound each own target/start/end/progress/easing and resolve into one `MathematicalAnalysisState` before the sole `EvaluateAnalysis()` path. |
| Function workspace logical layout authority | Production fix complete; Runtime Acceptance pending | Definition section extent and child placement share width/DPI-aware metrics; Narrow Analysis reserves stacked rows. One scroll projection and one deferred HWND commit remain authoritative. Tests require both section non-overlap and child-content containment. |
| Transition is a typed generated-Visual processor | Implemented; Runtime Acceptance Pending | Stable `visual.a` top input, `visual.b` bottom input, and `visual.out` right output identities feed an immutable editor-runtime descriptor. The shared projection resolver supports Function Morph, Tangent Motion, Synchronized, Integral Animation, and compatible same-family Bar/Line/Scatter transitions. |
| Universal Transition representation is capability-based | Foundation implemented; Runtime Acceptance Pending | Endpoints advertise any combination of 0D anchors, 1D curves, and 2D regions plus typed Independent/Ordered/Chain-connected/Continuous/Closed topology. Bar, Line, Scatter, Polar/Pie, Function, and region-backed producers adapt into this model without a chart-pair class matrix. |
| Transition semantic identity is separate from geometry representation | Implemented; Runtime Acceptance Pending | Bar, Line, Scatter, Pie, Function, Box Plot, Heatmap, Normal Distribution, and Generic Region retain distinct typed identities even when they expose overlapping Anchor/Curve/Region geometry. AxisAnchored, AreaCapable, GridStructured, and CompositeGeometry are minimal structural constraints. Function-Chart generated results retain their dedicated typed identity; Normal Distribution is never classified as Function, while Box Plot/Heatmap reject inappropriate automatic generic region morphs. |
| Representation Bridge is typed and appearance-independent | Implemented; Runtime Acceptance Pending | Capability/correspondence resolution inserts immutable Extrude (Curve/Anchor to Bar Region), Absorb (Bar Region to Anchor/Curve), or bounded Fuse (simple Region to Region) intent between Strategy and Motion Grammar. Area-capable curves and generic degenerate-region fallback share one engine; target Bar geometry owns baseline/value endpoints. Fuse normalizes simple rings deterministically and falls back to the pre-bridge safe evaluator for unsupported/degenerate topology. Standard and Liquid consume the same bridge, correspondence, and MotionPlan. |
| Spatial Interaction separates geometry ownership from correspondence | Implemented; Runtime Acceptance Pending | An immutable bounded `SpatialInteractionPlan` resolves PointTransfer/Split/Merge/Blend, CoherentExtrude/Absorb, or SpatialFuse after Representation Bridge and before Motion Grammar presentation. Curve/Region uses paired scalar boundaries tessellated into non-overlapping ordered strips; adjacent partitions share ownership until the profile-aware mask opens real target gaps, so gaps never become fake baseline samples. Reverse evaluation closes those gaps before the field collapses toward the curve. Region Fuse uses canonical rings, centroid distance, bbox overlap, and a deterministic local ownership front; secondary split branches remain transparent until separation. Exact endpoints and random/reverse seek are stateless. Standard and Liquid consume the same base evaluator; Box Plot/Heatmap retain conservative Crossfade. |
| Spatial color interaction is presentation-only | Implemented typed default; Runtime Acceptance Pending | `SpatialColorInteractionPlan` provides bounded None, Blend, and GradientFuse policies over already-resolved endpoint colors. Time, correspondence ownership, and normalized contact distance determine deterministic local color acquisition; 1:N delays independent target color, N:1 converges source colors, coherent field strips inherit local target ownership, and SpatialFuse may use at most twelve renderer-facing sectors per ring. No canonical Style/palette color is mutated, no per-frame history or shader is introduced, and exact endpoint colors remain unchanged. Preview, Composite, and Formal evaluate the same default Blend policy from the shared presentation path. A user-selectable Color Fusion control is deferred because persisting non-default modes would require a separately reviewed bounded Formal schema extension. |
| Transition correspondence is weighted and data-independent | Foundation implemented | `CorrespondenceEdge` stores stable source/target indices and a positive relative-contribution weight. Explicit correspondence supports 1:1, 1:N, N:1, and N:M; weights never mutate canonical data values. Invalid indices, weights, coverage, and empty endpoints fail closed. |
| Automatic correspondence is center-balanced | Foundation implemented | Contiguous groups use `q=floor(items/groups)` and distribute remainders to mirrored center groups before moving outward. Balance (`max-min<=1`), symmetry, centrality, deterministic tie-break, and linear complexity are preserved; 4-to-6 is `[1,2,2,1]` and 8-to-3 is `[3,2,3]`. |
| Transition strategies resolve from capabilities | Foundation implemented | Automatic uses endpoint representation/topology context: region pairs prefer Region Morph, independent-to-chain/chain-to-independent prefer Connect/Disconnect, curve pairs prefer Curve Morph, and region/anchor boundaries prefer Collapse/Expand before generic Position/Direct/Crossfade fallback. Explicit typed selections remain stable and fail closed when endpoint changes make them incompatible. |
| Transition Appearance is orthogonal typed state | Liquid MVP implemented; Runtime Acceptance Pending | Strategy selection remains capability-driven and independent from appearance. Standard preserves PR64 frame geometry exactly. Liquid adds deterministic, stateless spatial propagation plus bounded closed-region deformation for Region Morph, Collapse, Expand, and Direct Reassemble; unsupported strategies explicitly retain Standard geometry. Fluidity, bounded quality, and split/merge event progress are canonical Transition state, not a second mapping authority. |
| Transition motion grammar is capability-driven | Implemented; Runtime Acceptance Pending | A visual contributes typed self-description hints (baseline anchored, radial/shared-center, discrete, directional, continuous); it never names a source-target chart pair. Existing correspondence and explicit Strategy resolve an immutable `MotionPlan` containing bounded, overlapping Release/Split/Merge/Connect/Disconnect/Collapse/Travel/Expand/Reassemble/Settle phases. Evaluation is stateless for reverse/random seek and preserves exact endpoints. Correspondence weight affects presentation timing only, never data semantics. Strategy, Representation Bridge, Motion Grammar, and Standard/Liquid Appearance remain orthogonal; Liquid consumes the same plan and unsupported primitives retain Standard presentation. `TemporalVisualSequence` selects one segment before evaluating that segment's plan. Formal transport schema v4 packs bounded semantic identity plus structural traits without increasing descriptor size; v1/v2/v3 remain readable with legacy-derived traits and safe motion defaults. Invalid plans fall back through simpler Standard behavior or fail closed rather than emitting invalid geometry. |
| Function–Chart Transition is a contextual universal mode | Implemented; Runtime Acceptance Pending | Exactly one Function endpoint resolves a dedicated typed mode and reuses the universal capability/correspondence runtime. Function–Function retains specialized modes; Chart–Chart resolves Chart Transition instead of inheriting the legacy Tangent Motion default. No fitting or second mapping system is introduced. |
| Cross-visual geometry is transition-owned and immutable | Implemented; Runtime Acceptance Pending | `CrossVisualTransitionRuntime` adapts canonical Chart/Function output to normalized anchors, curves, or regions, then evaluates correspondence branches at an explicit eased time. Transition-only resampling never changes Data, Function definitions, or renderer-owned source geometry. Bar 4 to Pie 6 uses the shared center-balanced `[1,2,2,1]` mapping rather than a pair-specific engine. |
| Native Workflow entry is a stateless Host window client | Implemented; Runtime Acceptance Pending | The SDK-supported `register_window_client` launcher owns only an `Open Workflow` button. Activation delegates to the existing single Workflow window/model authority; registration performs no object, timeline, Progress, or other runtime Host-state access. |
| Transition downstream Preview is generic | Implemented; Runtime Acceptance Pending | Style/Animation target resolution traverses Transition to stable canonical owners, while Composite receives an already resolved projected Visual plus optional analysis overlay. Neither consumer interprets Transition modes, and no ephemeral graph nodes are created. |
| Transition Formal temporal output requires explicit time | Implemented for bounded universal transitions | Runtime `VisualOutput` remains a reference to canonical visual state. Preview receives editor-local `TemporalEvaluationContext`; Formal receives Host Progress mapped by Host Start/End. Neither path selects A/B or introduces a hidden clock. |
| Workflow-to-Formal Projection Independence | Resolved for bounded universal transition geometry and linear temporal sequences | Explicit Output Apply transports canonical key geometry plus per-segment typed transition metadata, never an editor-local evaluated frame. Formal independently selects one active segment from Host time and evaluates it. Descriptor generation/commit mismatches, cycles, ambiguous/non-linear ancestry, excessive topology, and unsupported specialized temporal overlays fail closed. |
| Temporal visual chains normalize before evaluation | Implemented; Runtime Acceptance Pending | A linear chain is an immutable `TemporalVisualSequence` of shared key visuals and per-transition segments, never nested intermediate-frame morphing. Positive finite Transition preview duration is the segment weight. Global normalized time selects a segment first, then applies only that segment's easing. Exact internal boundaries select the next segment at local zero, which is the same canonical shared key as the preceding segment at local one. Resolution is cycle-safe, bounded to three segments/four keys, stateless under reverse/random seek, and fails closed for missing, ambiguous, branching-target, invalid-duration, or oversized chains. |
| Temporal segment endpoint identity | Implemented; Runtime Acceptance Pending | A Transition producer connected to the next Transition's A port is ancestry, not that segment's visual endpoint. Editor metadata, contextual Function/Chart mode selection, Preview, and Formal transport classify each segment from its flattened `sourceVisualNodeId` / `targetVisualNodeId`. The Transition Editor is segment-local (0..1 for its own B-to-C segment); Output and Formal remain sequence-global. Multi-segment Tangent Motion, Synchronized, and Integral Animation remain explicitly fail-closed. |
| Function transition samples have stable relation-aware parameter identity | Implemented; Runtime Acceptance Pending | Canonical resolved Function geometry is normalized and sampled on one deterministic bounded 192-point grid before transition correspondence or Host transport. YFromX follows Cartesian X, XFromY follows its resolved independent-Y ordering, and Parametric2D follows ordered path/parameter geometry. The current universal transport represents one ordered curve; disconnected Piecewise geometry and multi-component Relation Systems therefore return typed `SegmentedTopology` fail-closed rather than selecting a longest segment or inventing bridge edges. Non-finite or incompatible geometry fails closed. |
| Function animation consumes resolved segmented relation geometry | Implemented; Runtime Acceptance Pending | `FunctionRuntimeResult` carries immutable `RelationProjectionContext` plus stable component-to-segment ranges. Preview and Formal call the same pure animated-geometry helper with their existing `Animation::RenderState`; Reveal/Grow/CenterExpand slice each segment independently, simultaneous mode applies one normalized progress to every component, explicit sequential mode retains existing sequencing, and Fade retains shared alpha. Discontinuities, true gaps, Parametric ordering, and Relation System component boundaries are never flattened. General Implicit remains projection-unavailable and no second timer, parser, or AST exists. |
| Temporal source UX is read-only across the Host boundary | Implemented foundation; Runtime Acceptance Pending | Transition Timing identifies Internal Preview as the editor clock and AviUtl2 Host as the Formal clock, and displays Host Start/End plus normalized Host time when available. Internal Play/Stop/Scrub traverses the sequence's global 0..1 context; it never writes or moves native Host Progress. A full timeline remains deferred. |
| Editor Preview playback has one local normalized-time authority | Implemented; Runtime Acceptance Pending | `PreviewPlaybackState` owns progress, duration, playing state, and dirty state. Play continues, Play at 100% restarts, Stop holds, scrub shares the same progress, and the 17 ms timer exists only while playing. Preview duration changes speed only and never reads/writes Host Progress. |
| Preview invalidation is dirty-driven | Implemented; Runtime Acceptance Pending | Chart (including Bar baseline), Style, Analysis, Transition time, and Composite graph changes enter explicit invalidation paths. Static Transition Preview has no timer. Hosted Preview and Composite continue to render complete off-screen frames and present once. |
| Full Temporal scheduling remains deferred | Established boundary | No global timeline, clip sequencing, segment scheduling, or Formal duration remapping exists. PR61's controller is editor-local groundwork only. |
| Future temporal producers remain proposed | Deferred | Formula Transformation Animation requires AST rewrite/symbol correspondence; Matrix Animation requires a separate temporal Matrix producer; advanced Workflow connector routing remains dedicated future work rather than an addition to `TemporalVisualSequence`. |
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
| 2026-09-08 | PR66 | Added an append-only bounded generated-visual Host transport and Formal evaluator. Explicit Output Apply commits canonical normalized source/target geometry and typed Strategy/Appearance/Easing; `FrameProcessor` evaluates Standard or supported Liquid frames from Host Progress/Host Start/End without UI state or a hidden clock. Direct transitions and a single generated Composite element are supported; nested/mixed generated composites, oversized topology, and Tangent/Synchronized/Integral overlays fail closed. Transition Preview uses the same universal frame path for compatible same-family and cross-visual cases. The hosted Transition Preview viewport is clamped to the visible Wide/Medium client area while Narrow scrolling remains unchanged. Runtime Acceptance is pending. |
| 2026-09-08 | PR67 | Replaced nested intermediate-frame semantics with a bounded, cycle-safe `TemporalVisualSequence`: up to four shared key visuals and three independently styled/eased/duration-weighted segments. Preview and Formal use the same global-to-segment mapping; the append-only Host extension carries canonical endpoint geometry and per-segment metadata within 1024-byte descriptors. Function transition curves use a deterministic 192-sample normalized parameter grid. Transition Timing exposes the Internal/Host source boundary and read-only Host range/current normalized time; native Progress is never authored. Runtime Acceptance is pending. |
| 2026-09-08 | PR67 Runtime Hotfix A | Corrected chained Transition endpoint classification to use flattened key visuals instead of the previous Transition producer identity. Transition Editor playback now evaluates its owned segment locally, while Output/Formal evaluate the whole sequence globally. Contextual Function/Chart mode resolution is shared across Editor metadata, Preview, and bounded Formal transport; specialized multi-segment Function overlays remain fail-closed. Runtime Acceptance is pending. |
| 2026-09-08 | PR68 | Added presentation-only workflow organization: explicit Section membership, collapse/expand and merge, deterministic boundary proxies, typed Auto/Manual edge routes with canvas-space handles, multi-selection alignment/distribution/fit, create-section-from-selection, and safe duplicate selection. The semantic graph, temporal evaluation, Preview/Formal visual authority, and Host schema are unchanged. Runtime Acceptance is pending. |
| 2026-09-08 | PR68 Hotfix A | Replaced the shared two-point manual-route model with style-specific typed presentation state. Curve Manual stores a variable piecewise cubic chain with De Casteljau insertion, removable interior anchors, selected-only DPI-aware control guides, and exact endpoint attachment. Orthogonal Manual stores ordered interior bends and exposes only interior segment grips with axis-constrained movement. Curve and Orthogonal edits coexist without reinterpretation across style switches; Reset Auto changes the active mode while retaining both manual drafts, duplicate offsets both drafts, and collapsed boundary proxies never mutate canonical routes. Canvas rendering, hit testing, Composite Preview, and export resolve the same route geometry; guides/handles remain editor-only. Workflow semantics, runtime/temporal dirtiness, Host schema, and project persistence are unchanged. Runtime Acceptance is pending. |
| 2026-09-09 | PR69 | Added a versioned, deterministic, bounded Workflow presentation document for node geometry, both style-specific edge-route drafts, Section identity/style/membership/collapse, and viewport state. Restore validates schema, identities, finite/bounded geometry, duplicate membership, and malformed route data before atomic commit; an absent payload is an explicit legacy no-op. Added a bounded typed before/after presentation transaction history with drag coalescing, no-op suppression, redo invalidation, save/load revision state, and Ctrl+Z/Ctrl+Y/Ctrl+Shift+Z integration. Presentation history never snapshots or mutates semantic Workflow runtime state. Existing safe semantic Duplicate remains outside this presentation-only history because atomic semantic graph/resource restoration requires a dedicated stable-identity command authority. Project-file/Host transport remains a verified architecture boundary: the repository currently exposes no canonical Workflow document persistence owner, so PR69 provides the typed codec and load/reset contract without inventing a private second project format. Runtime Acceptance is pending. |
| 2026-09-09 | PR70 Runtime Hotfix A | Separated typed visual semantic identity from Anchor/Curve/Region representation and added immutable Extrude, Absorb, and bounded Fuse bridge plans. Function-Chart identity now survives generated result, temporal segment, Preview/Composite resolution, and bounded Formal reconstruction. Formal schema v4 reuses bounded endpoint storage for structural traits while preserving v1/v2/v3 decode. Box Plot/Heatmap structural transitions remain conservative; advanced composite/grid morph and a broad logical-element model remain deferred. Runtime Acceptance is pending. |
| 2026-09-09 | PR70 Runtime Hotfix B | Added the typed immutable Spatial Interaction layer between Representation Bridge and Motion Grammar. Point groups now delay split/merge separation; area-capable Curve-to-Region transitions form a shared curve-bounded envelope before progressive target segmentation, with reverse coherent absorption; Region-to-Region Fuse delays duplicate ownership and propagates locally using bounded distance/overlap metrics. The same evaluator remains authoritative for Standard/Liquid, Preview/Composite/Formal, and stateless temporal seeking. Runtime Acceptance is pending. |
| 2026-09-09 | PR70 Runtime Hotfix C | Replaced the arc-length-resampled Bar-center curtain with a bounded `ContinuousAreaField`: one normalized ordered parameter drives paired curve/value and baseline boundaries, actual target Bar rectangles supply value endpoints, baseline endpoints, interval widths and sign, plateau ownership is acquired independently from late gap separation, and invalid/non-monotonic structures fall back safely. Polar remains one ChartType, while canonical workflow state now retains its Pie/Rose subtype; both expose distinct semantic identities with shared radial region capabilities and therefore use the existing RegionMorph/SpatialFuse correspondence path. No Host schema or temporal authority changed. Runtime Acceptance is pending. |
| 2026-09-10 | PR70 Final Visual Quality Pass | Reconstructed Curve/Region presentation as bounded non-overlapping scalar-field strips instead of a translucent monolithic envelope plus independently overlaid branches. Bar plateaus come from real value/baseline intervals; gap transitions bridge neighboring values and ownership masking opens the physical gaps, including mixed-sign baselines without a self-intersecting ring. Added typed deterministic presentation-only spatial color interaction: the shared Standard/Liquid output blends resolved endpoint colors by temporal progress, correspondence ownership, and contact distance, while optional GradientFuse uses bounded local sectors. Endpoint geometry/colors, Hotfix B correspondence, Pie/Rose radial identity, Host time, and Formal transport remain unchanged; Runtime Acceptance is pending. |
| 2026-09-12 | PR72 | Added `MathematicalRelation` as the typed equation/domain authority over the shared expression AST, deterministic legacy `y=` adaptation, Piecewise versus Concurrent MultiBranch semantics, bounded inverse-axis/parametric sampling, implicit residual evaluation, typed discontinuity/derivative/tangent/integral results, stable versioned source persistence, and a fitting-to-relation adapter. The Runtime Completion pass derives one `RelationProjectionContext`; hosted Analysis now presents Y-from-X, X-from-Y, Parametric, MultiBranch, and valid Implicit states without hard-coded `f(x)` semantics. Final completion adds scale-aware singular-limit evidence, undefined-point derivative guards, independently confirmed asymptote-tail stabilization, a bounded typed `RelationSystem` with deterministic explicit-system intersections, and derived `MathPresentation` brace/domain/equation structures. The Natural Math Editor hotfix replaces the permanent Piecewise/System form-list surface with one measured brace group, formatted idle rows, bounded expression/condition hit regions, contextual source edits, dynamic stable-ID rows, and atomic canonical Apply. Hotfix B makes that natural definition editor one reusable child surface hosted by both the standalone shell and the Workflow Function page; both adapters bind the same typed `FunctionEditorDocument`, use the same responsive Math Pad/layout authority, and the old Workflow multiline editor plus hosted-only Math Pad are no longer production controls. Hotfix C makes contextual editing transactional: `EN_CHANGE` remains edit-local, valid Enter commits only to `FunctionEditorDocument`, invalid Enter preserves the last valid draft, Escape restores the pre-edit value, and Tab/Shift+Tab use one shared Piecewise/System navigation authority without invoking outer Apply. The shared surface now consumes the existing `Workflow::WorkspaceUI` semantic palette for its background, presentation, contextual edits, native controls, brace group, selection, borders, and validation state; no Function-specific palette was added. Piecewise conditions map directly to `FunctionDomain`; Preview/Formal Piecewise sampling now consumes the same relation sampler so gaps and open/closed endpoints are retained. General set syntax, symbol-level formatted caret placement, full TeX/CAS, general implicit/nonlinear systems, proof-grade analysis, formula animation, and 3D remain fail-closed debt. Runtime Acceptance is pending. |
| 2026-09-16 | PR72 Hotfix D | Made resolved MathematicalRelation visual components the Function animation/transition boundary. Preview and Formal share segment-preserving Reveal/Grow/CenterExpand geometry driven by the existing RenderState/TemporalEvaluationContext. YFromX, XFromY, Piecewise, Parametric2D, and bounded Relation Systems animate without syntax reinterpretation or artificial segment bridges; general Implicit remains typed projection-unavailable. The single-curve universal transition adapter now uses relation ordering and fails closed for losslessly unrepresentable segmented/multi-component topology. Runtime Acceptance is pending. |
| 2026-09-19 | PR73 | Added `TypedDataset` as the canonical heterogeneous mathematical-data payload, while retaining `DataSeries` as a chart adapter and `MatrixData` as a distinct rectangular authority. Added a shared `MathematicalParameterTrack` and typed `IntegralDecomposition` over `MathematicalRelation`; Function Analysis presents synchronized Start/End handles, manual/structural markers, typed segment results, and reversed-bound semantics without principal-value integration. Added the typed `MathematicalRelation -> Relation Sampling -> Dataset` Workflow path, bounded deterministic sampling, provenance/status-preserving rows, a hosted projection page, Node Library exposure, draft/Apply separation, and versioned sampling-specification persistence. General implicit solving and consumers that cannot losslessly accept `TypedDataset` remain fail-closed. Runtime Acceptance is pending. |

### Maintenance policy

Update this file when a canonical owner changes, a node family/typed-port
contract is added, a confirmed root cause has reusable diagnostic value, a
deferred blocker changes, or a note becomes obsolete. Do not update it for
ordinary spacing/wording changes, routine build logs, every commit, or trivial
compile fixes. Patch the relevant section; do not append a second version of
the same architecture. Runtime-dependent issues may be marked `Resolved` only
after AviUtl2 Runtime Acceptance.

## PR #71 - Workflow Feature Parity & Capability Restoration

- Legacy palette authority is `ColorRules::ColorMode` plus the append-stable
  palette ordinal used by `ColorRules::PaletteColor()`. Workflow Style now
  carries those same typed values (`colorMode`, `palette`) beside primary
  color. The hosted Style page exposes Data colors / Primary color / Palette
  and Default / Warm / Cool / Monochrome using combo item data, not localized
  text or combo indices. Multi-target mixed/dirty application patches only
  explicitly edited properties. Preview, Composite projection, and explicit
  Formal apply continue through the existing EditorState color rule.
- Fitting remains an Analysis/Model Producer concern. The existing CurveLayer
  engine already owns Linear, Polynomial 2-5, manual coefficients, Moving
  Average, sampled output, equation metadata, R-squared, and adjusted
  R-squared. `Workflow/FittingWorkflowAdapter.h` supplies the bounded typed
  `FittingInput -> FittedModelResult` seam and reuses that engine. A Workflow
  model-resource port, persistence schema, and node editor are deferred: adding
  those here would violate the Gate STOP RULE and create a new graph contract.
- Heatmap transition geometry is now row-major ordered cell regions with
  canonical row/column dimensions attached to its semantic endpoint. Exact
  same-grid Heatmap pairs receive deterministic one-to-one RegionMorph;
  differing grids and Heatmap/non-Heatmap pairs remain explicit Crossfade.
  Cell value/color meaning remains Heatmap-owned and is not conflated with the
  generic Style palette.
- Box Plot transition geometry is a stable v1 component schema: IQR box,
  median, lower/upper whiskers, and lower/upper caps. Same-schema Box Plot
  pairs receive deterministic component correspondence; statistics are
  calculated only for each endpoint and are never recomputed during morph.
  Cross-kind structural transitions stay Crossfade.
- Box Plot Grow is a presentation-only staged reveal (box, median, then
  whiskers/caps) driven by the existing Animation RenderState. Fade keeps the
  shared global-alpha path. Preview and Formal use the same pure reveal helper;
  no clock or statistical state was added. Heatmap retains its existing shared
  Pattern x Timing implementation and TemporalEvaluationContext.
- Remaining capability debt: Fitting model resources/ports and hosted Analysis
  node UI; unequal-grid Heatmap correspondence; unequal Box Plot component
  schemas; labels/annotations as transition elements; and runtime acceptance
  of Workflow palette and structured transitions. Formal generated geometry
  remains bounded by the existing explicit Workflow-to-Formal transport.

## PR #73 - Mathematical Parameter Track, Integral Decomposition, and Dataset

- `DataModel::TypedDataset` owns schema, typed cell status, stable row identity,
  and source/relation/branch provenance. Undefined, missing, infinite,
  unsupported, and indeterminate values are never coerced to numeric zero.
- `Mathematics::MathematicalParameterTrack` is the shared range/handle/marker/
  interval model. Function Analysis is only its Win32 presentation: dragging
  updates the typed page draft, preserves Start/End roles when handles cross,
  and reaches the per-node editor state only after successful Apply.
- `IntegralDecomposition` consumes `MathematicalRelation`. Manual markers and
  structural domain boundaries split oriented intervals; each segment and the
  total retain `IntegralResultKind`. Reversed bounds retain orientation, and a
  singular `1/x` interval is divergent rather than an implicit principal value.
- Relation Sampling is a typed Workflow node with a
  `MathematicalRelation` input and `Dataset` output. Step/count modes, endpoint
  policy, finite bounds, and maximum sample count are validated before
  evaluation. Preview truncation is presentation-only and never truncates the
  canonical Dataset.
- `VisualOutput`, `Dataset`, and `Matrix` remain incompatible typed contracts.
  No implicit visual-to-data or dataset-to-matrix conversion was introduced;
  downstream nodes without a lossless Dataset adapter remain unavailable.
- PR73 Hotfix A makes Chart a real typed Dataset consumer without changing
  renderer ownership. `DatasetChartMapping` persists Auto or stable-ID
  Explicit X/Y/group selection on the canonical Visual node;
  `DatasetChartAdapter` converts the connected `TypedDataset` into ordered
  finite `DataSeries` segments. Missing/undefined/non-finite cells terminate a
  segment, provenance/group changes start a new segment, and parametric or
  reversed row order is never sorted. The existing manual/Series binding is
  retained while Dataset is connected and becomes active again on disconnect.
- Preview, Composite, and Formal consume the same adapted finite values and a
  bounded segment-start topology. The append-only 108-byte Formal descriptor
  and the 1000-byte Composite Data descriptor remain below the SDK 1024-byte
  DATA limit; Line, Mean-Difference Area, and existing animation build each
  contiguous segment independently, so discontinuities are never bridged.
  Scatter simply omits invalid observations. Dataset adaptation owns no time.
- Heatmap remains deferred at the consumer boundary. Its current canonical
  `MatrixData` contract requires a dense rectangular grid, while
  `TypedDataset` may carry missing statuses, duplicate categorical cell keys,
  branches, and no lossless row/column/value aggregation policy. A future
  explicit `DatasetMatrixMapping` may adapt it; Dataset is not silently treated
  as Matrix in this hotfix.
# PR #74 mathematical animation foundation

- Canonical math remains `MathematicalRelation` / `RelationSystem` / `MatrixData`.
  `MathPresentationTree -> MathLayoutResult -> MathematicalGeometry` is a
  deterministic, bounded, derived pipeline; pixel geometry is never persisted.
- `MathSemanticKey` combines relation/branch identity, presentation kind,
  symbol, structural path, occurrence and optional explicit rewrite identity.
  It is correspondence metadata, not a second mathematical authority.
- Formula Construction and Formula Transition are separate. Construction uses
  immutable `Sequence` / `Parallel` / `Offset` / `Action` plans. Formula step
  delay is strictly sequential (`next = previous end + delay`) and cannot
  reorder or overlap semantic actions. Fractions construct the numerator at a
  temporary pose, move it upward, draw the bar, construct the denominator and
  settle. Superscripts construct base before exponent.
- Transition correspondence is deterministic and bounded: explicit typed
  rewrite hints, exact semantic identity, kind/symbol occurrence matching,
  then explicit Appear/Disappear. It deliberately performs no CAS or guessed
  algebra. Motion evaluation is a separate immutable plan.
- Matrix presentation derives stable row/column cell identities. Brackets are
  parallel vector-path actions in opposite directions; cells remain in
  row-major order by default and recursively reuse formula construction.
  Signed frame-element offset changes only the relative start of the two
  parallel groups.
- `TemporalEvaluationContext` is the only normalized time authority.
  `RenderEvaluatedMathematicalGeometry` is the single renderer-neutral
  primitive submission contract for Preview/Formal adapters. Ordinary glyphs
  use Element Reveal/Fade; structural fraction/radical/bracket geometry uses
  Vector Path Draw. This is not advertised as handwriting.
- PR #74 does not extend the nearly-full Composite bounded transport. Derived
  mathematical frames are not serialized into Composite data. Unsupported
  transport/mapping paths fail closed rather than exceeding the SDK limit.
- Production Workflow wiring stores `MathematicalAnimationConfiguration` on
  the existing canonical `TransitionNodeState`. The Transition node exposes
  optional typed `MathematicalRelation` A/B and `Matrix` inputs; hosted controls
  edit mode/style/duration/easing/delays/cell order/signed frame-element offset
  through the existing typed draft and Apply boundary.
- Preview and Formal both call `EvaluateMathematicalAnimation`; it is the one
  authority for easing, semantic plan construction, correspondence, and frame
  evaluation. They differ only in the final HDC/AviUtl2 render backend.
- Direct Formal Output uses two append-only bounded canonical descriptors:
  `Workflow Math Animation Header` (848 bytes on Win64) and `Workflow Math
  Animation Matrix` (544 bytes). Formula/configuration and at most 64 numeric
  matrix values are transported; layouts, plans, semantic geometry and frames
  remain derived. The header is the commit marker and is written last.
- Non-mathematical Output Apply writes an unavailable mathematical header so a
  prior math output cannot remain authoritative. Invalid mathematical Apply
  also clears the prior header and fails closed. Composite Preview may consume
  the resolved frame, but Composite Formal mathematical transport is deferred;
  the existing 1000/1024-byte Composite descriptor is unchanged.
- Runtime Acceptance remains pending until Preview/Formal construction,
  formula-transition, and matrix timing are verified in AviUtl2.
- Deferred to PR #75+: Dataset-to-Matrix mapping, matrix geometric transforms,
  coordinate/basis/grid deformation, complex plane, 2D integration and 3D.

## PR #74 Runtime Hotfix A - Mode-aware Transition inputs

- Transition input validity is derived from canonical `TransitionNodeState` by
  `RequiredInputsForTransitionMode`. Formula Construction requires only
  `relation.a`; Formula Transition requires `relation.a` and `relation.b`;
  Matrix Construction requires `matrix.in`; legacy visual transitions retain
  their two-endpoint `visual.a` plus `visual.b` contract.
- The Workflow evaluator, generated-visual resolver, and direct Formal math
  transport consume that same contract. Optional static port descriptors no
  longer make the generic evaluator accept an input family that does not match
  the selected mode.
- Function keeps distinct typed `visual.out` and `relation.out` authorities.
  The canvas now labels the latter `FORMULA`; no implicit VisualOutput-to-
  MathematicalRelation conversion or global port guessing was introduced.
- Hosted Transition controls are contextual presentation only: formula delay
  is shown for Formula Construction, while cell order/delay/frame offset are
  shown for Matrix Construction. Their values remain in the existing typed
  draft and canonical Apply path.

## PR #74 Runtime Hotfix B - Typed-port canvas interaction

- The failed human path was presentation geometry: legacy `visual.a` and
  mathematical `relation.a` shared the same explicit Top anchor, while their B
  counterparts shared Bottom. Canvas hit testing returned the first matching
  port, so an overlapped target selected the legacy visual port before the
  relation port. The visible edge was consequently `visual.out -> visual.a`,
  which correctly cannot satisfy Formula Construction.
- Transition inputs now retain their stable IDs/types but use five distributed
  left-side connector positions. New Transition nodes use a compact 220 x 190
  presentation, and dense input labels use the existing compact typography.
  Function visibly exposes `OUT` and `FORMULA`; Transition visibly exposes
  `VISUAL A`, `VISUAL B`, `FORMULA A`, `FORMULA B`, and `MATRIX`.
- Canvas hit testing selects the nearest connector inside the existing hit
  radius instead of the first enumerated connector. Drag completion still
  passes the exact source/target port IDs to the typed graph validator; no
  compatibility heuristic or implicit conversion was added.
- Canonical Transition mode only changes emphasis. Required typed ports are
  highlighted through `RequiredInputsForTransitionMode`; other and previously
  connected ports remain visible for correction. Mode changes never rebind or
  reinterpret an edge.
# PR #74 Runtime Hotfix B: mathematical viewport and baseline parity

- `MathPresentationTree -> MathLayoutResult -> MathematicalGeometry` remains
  the sole mathematical layout/geometry authority. Fraction construction and
  animation scheduling are unchanged.
- Horizontal mathematical groups now align children by their shared baseline.
  A fraction baseline is derived from its math-axis/bar position rather than
  the denominator box bottom, so adjacent tokens such as `y =` align with the
  complete fraction group.
- `CalculateMathematicalViewportTransform()` is the single aspect-preserving,
  group-level fit policy for both Workflow Preview and Formal adapters.
  Mathematical Preview uses the complete preview canvas (not Cartesian-axis
  margins); Formal uses the complete object-local viewport.
- The Preview canvas remains owned by the existing white preview-background
  policy. Mathematical Preview foreground/highlight colors reuse existing
  Function/primary style state and compose evaluated opacity; no Formula-only
  background or second renderer was introduced.
- The prior blank Preview was white mathematical default text on the existing
  white canvas. The prior fraction/layout mismatch was caused by bottom-edge
  fraction baselines plus top-aligned horizontal children. Both causes are now
  covered by deterministic layout/viewport tests.
# PR #74 Runtime Hotfix C: stable transition frame projection

- Runtime evidence showed Formula Transition children near the Preview edge
  even though static Hotfix B layout was correct. The motion evaluator was
  interpolating element rectangles while switching the frame bounds abruptly
  from source to target at 50%, so the one-frame/one-transform invariant was
  violated.
- Formula Transition now uses the deterministic union of source and target
  group bounds for every progress value. All interpolated elements therefore
  share one stable viewport transform without per-frame zoom pumping.
- Mathematical baselines interpolate with their matched elements. Preview GDI
  and Formal DirectWrite adapters now anchor text using their measured raster
  ascent/baseline rather than treating the normalized logical top as the font
  baseline. The shared normalized line box remains 0.92em ascent plus 0.28em
  descent.
- The Transition Preview surface was verified to pass a child-local owner-draw
  rectangle; no parent, scroll, Cartesian plot, or DPI coordinate is part of
  the mathematical viewport.
- Regression coverage checks 0/25/50/75/100% containment and stable framing,
  landscape/square/narrow viewport mapping, fraction/common-baseline geometry,
  horizontal expressions, and invalid finite/zero-size bounds.
# PR #75 — Temporal 2D Matrix Transformation / Linear Transform Visualizer

- `MathematicalAnimationMode::LinearTransformation` is a mathematical-state animation, not a Universal Visual Transition or renderer effect. `TemporalMatrixTransformationConfiguration` is copied with `TransitionNodeState` and is the canonical authority for source family, target parameters, visualization flags, shape, and bounded grid density.
- The shared evaluator owns all semantics: Custom/Connected use `A(t)=(1-t)I+tA`; Rotation uses an angle family so intermediate frames remain orthogonal; Scale and Shear use their natural parameter families; bounded Reflection presets use the continuous element path and may legitimately pass through a singular matrix. Singular finite matrices are valid; non-finite or non-2x2 connected matrices fail closed.
- `EvaluateTemporalMatrixTransformation()` produces one immutable evaluated matrix/basis frame. `BuildLinearTransformGeometry()` derives bounded axes, Cartesian grids, basis arrows, outline geometry, and optional source ghosts as shared mathematical vector paths. Preview and Formal consume the same `EvaluatedMathematicalGeometry`; render backends do not know preset identity.
- Framing is stable across progress. Bounds are derived from the source extent and target-family envelope, then mapped by the existing `CalculateMathematicalViewportTransform()` authority. Animation moves mathematical geometry; it does not chase the camera.
- Formal transport schema v2 carries canonical transform parameters and visualization flags in the bounded header (936 bytes) plus the existing bounded Matrix descriptor (544 bytes). Connected Matrix input remains `ValueType::Matrix`; only finite 2x2 input is accepted by the transform evaluator. No Dataset-to-Matrix conversion exists.
- Workflow Projection exposes typed combo item-data for mode/source/preset selectors, contextual Custom/Rotation/Scale/Shear/Reflection/Connected controls, visualization toggles, shape/grid controls, and compact current-matrix readout. Hidden preset fields do not participate in active validation.
- Clone/copy/snapshot preserve the configuration through value-semantic `TransitionNodeState`. Full cross-process semantic Workflow persistence remains limited by the existing Workflow semantic persistence boundary; no HWND/editor-local state is treated as canonical.
- Final automated validation: Debug x64 `ALL_BUILD` passed after serializing one transient OneDrive/MSVC PDB-contention retry; focused matrix/mathematical tests and the full CTest suite passed (60/60); `git diff --check` passed with only line-ending notices. The matched Formal/UI binaries were deployed through `DeployDataVisualization` and their build/deployed SHA-256 values were identical.
- Deferred: arbitrary dimensions, projection/basis-change presets, matrix A-to-B editor, filled polygons, correspondence view, row-reduction/eigen visualization, 3D/camera, advanced timeline, and implicit Dataset conversion.

# PR #76 - Matrix Transformation Sequence

- `MatrixTransformationSequence` on the value-semantic `TransitionNodeState`
  is the canonical authority. It is bounded to 16 ordered steps; stable
  node-local `StepId` values survive reorder/copy, while duplicate receives a
  fresh ID. Grid/axes/basis/shape/source-ghost presentation remains global to
  the sequence rather than being copied into each step.
- Steps are relative operators with column-vector composition
  `C0 = I`, `Ck = Ak C(k-1)`. The active frame is `Ak(u) C(k-1)`, so operator
  order is observable and deterministic. Single Linear Transformation remains
  supported and its one-step Sequence adapter is regression-equivalent.
- `Workflow::TemporalStepTiming` is renderer-neutral timing infrastructure.
  Enabled positive durations define linear sequence time; disabled steps use
  no duration; an exact internal boundary selects the next enabled step at
  local `u=0`; normalized `t=1` selects the last enabled step at `u=1`.
  Easing is applied once, locally to the active step. Evaluation is stateless,
  so forward, backward, and random seeks produce identical frames.
- View framing uses one conservative whole-sequence envelope. It includes
  intermediate rotation expansion and remains independent of progress/active
  step, preventing camera pumping.
- Formal schema v3 uses a 56-byte commit header and up to two 856-byte chunks,
  each carrying eight steps. Generation, version, chunk indices/count, step
  count, and operator values are validated; the header is committed last.
  Missing/corrupt/mismatched data fails closed, 17 steps are rejected without
  truncation, and v2 single-transform descriptors remain readable.
- Sequence may reference the existing `matrix.in` authority from at most one
  step. Only finite 2x2 input is valid; missing, wrong-sized, non-finite, or
  multiple connected-matrix configurations fail closed. Dynamic ports and
  Dataset-to-Matrix conversion are not introduced.
- The hosted Workflow editor exposes ordered add/delete/duplicate/reorder,
  enable, duration, easing, typed family parameters, active-step indication,
  and cumulative/final matrix readouts through the existing Preview/Apply
  boundary. Preview, Composite Preview, and Formal use the same canonical
  evaluator and geometry builder.
- The neutral timing/composition boundary is reusable by a future Matrix
  Calculation Animation, but PR #76 does not add calculation/projection,
  row-reduction, eigen, 3D, dynamic-port, or advanced-timeline features.

## PR #76 Runtime Hotfix A - Sequence semantic-toggle wiring

- The Sequence Enabled control is an owner-draw semantic toggle. Its Win32
  `BS_AUTOCHECKBOX` request is intentionally converted by the shared dark-theme
  control helper, so typed draft state—not native auto-check behavior—is the
  authority. The control was missing from that semantic-toggle resolver:
  `BN_CLICKED` arrived, but no step changed and the later refresh restored the
  unchecked presentation.
- The bounded repair resolves the selected stable `StepId`, toggles that
  canonical draft step through `ToggleMatrixTransformationStepEnabled`, keeps
  `BM_SETCHECK` presentation synchronized, and recomputes the list/timing/
  matrix summary through the existing Preview-state callback. No Host/Formal
  or mathematical timing/composition semantics changed.
- Per-step easing now stores and reads typed combo item data rather than using
  the visual combo index as semantic authority. Add/delete/duplicate/reorder,
  duration, family parameters, Apply, and Refresh continue through the same
  Workflow draft and existing commit pipeline.

## PR #77 - Transformable Objects and Natural Matrix Editor

- Linear Transformation and Matrix Transformation Sequence now share one
  typed `MatrixTransformObjectConfiguration`.  `BuiltInShape`, `Point`,
  `Vector`, `FunctionCurve`, and `Image` supply canonical source-space
  geometry; they do not own time, easing, or matrix composition.
- The established convention remains row-major storage with column-vector
  evaluation.  A sequence still composes `Ck = Ak C(k-1)`.  Grid, basis, and
  the selected operand are evaluated from the same single/sequence matrix at
  the same temporal context, so seek and scrub remain stateless.
- Function operands reuse `FunctionExpression` and `FunctionSampling`, then
  transform sampled parametric points.  They are never rewritten into a new
  `y=f(x)` equation, so rotated curves that fail the vertical-line test remain
  drawable.
- Image operands reuse the shared `ImageResourceCache`/WIC resource authority
  but remain semantically independent from Background Image.  The evaluated
  mathematical geometry carries an affine TL/TR/BR/BL quad.  Preview performs
  clipped inverse-affine RGBA sampling; Formal submits the same mapped quad to
  the existing Host image-resource path.  Singular quads safely draw nothing.
- Object source geometry contributes to the conservative single/sequence
  viewport envelope.  Playback therefore does not chase a point, vector,
  sampled function, or image corner.
- Custom matrices are presented as a compact 2x2 editor with normal edit
  controls, stable row/column identity, and bracket framing.  Storage and Tab order
  remain `a11, a12, a21, a22`; preset-specific controls remain unchanged.
- Formal transport adds one append-only, versioned 1000-byte operand
  descriptor shared by v2 single-transform and v3 sequence commits.  It
  transports canonical configuration rather than per-frame sampled geometry,
  rejects over-limit expression/path state without truncation, and decodes an
  absent legacy descriptor as `BuiltInShape`.
- Future work: expression-valued matrix entries must use the shared Expression
  AST/evaluator; Complex Plane is an interpretation layer (`[a -b; b a]`) over
  this 2D foundation; Matrix Calculation Animation remains a separate
  calculation-plan/presentation layer and must not enter the temporal matrix
  evaluator.

## PR #77 Runtime/UI Hotfix A - Shared Math Input and Expression Matrix

- Custom Matrix canonical state now separates four expression strings from the
  evaluated numeric `Matrix2x2`.  The shared `FunctionExpression` parser/AST is
  the only syntax authority; matrix expressions accept constants and typed
  temporal variable `t`, reject unrelated `x/y/z`, and evaluate statelessly for
  every requested frame.  Trigonometry remains radians, with both `pi` and
  `π` using the parser's established constant semantics.
- A Custom expression that references `t` is the current `A(t)` directly.  A
  constant-only expression preserves legacy numeric Custom behavior by using
  the established identity-to-target interpolation.  Legacy states without an
  expression descriptor continue to use their numeric matrix unchanged.
- In a Transformation Sequence, expression `t` is the active step's local
  eased progress.  The sequence timing layer applies easing once; the matrix
  evaluator does not ease again.  Disabled steps consume no time, and
  cumulative composition remains `Ck = Ak C(k-1)`.
- The hosted Transformation page reuses `FunctionMathPadButtons` and
  `ApplyMathPadAction` through one typed active-expression target covering the
  Function operand and all four matrix cells.  Context filtering exposes `x`
  only for Function input and `t` only for Matrix input.  The same buttons and
  edit engine remain authoritative for the standalone Function Editor.
- Custom Matrix presentation is a compact bracketed `A(t) = [ ][ ]; [ ][ ]`
  structure without persistent a11/a12/a21/a22 property labels.  Stable control
  IDs retain row-major identity and Tab order while normal Edit controls keep
  typing, selection, clipboard, and future expression editing behavior.
- Formal transport is append-only and bounded.  A 936-byte single-transform
  expression descriptor and four 992-byte sequence-expression chunks are
  committed before the existing header marker.  Version/generation, step IDs,
  lengths, and syntax are validated; missing descriptors mean legacy numeric
  state, while malformed or over-limit descriptors fail closed.
- Dynamic expression matrices contribute sampled temporal extrema to the
  conservative stable viewport envelope.  Point, Vector, Function, Image,
  grid, and basis still consume the same evaluated matrix in Preview/Formal.
- Complex Plane interpretation, symbolic analysis, expression-valued preset
  parameters, and Matrix Calculation Animation remain separate future work.

## PR #77 Runtime/UI Hotfix B - Natural Matrix Editor Layout

- The Natural Matrix Editor is one structured mathematical component, not
  four independently positioned property fields.  Its single layout authority
  derives `Cell Grid -> Matrix Body Bounds -> Bracket Bounds -> Mathematical
  Editor Bounds`; following controls advance from the complete editor bottom.
- `CalculateMatrixEditorLayout` accepts row/column dimensions and DPI-aware
  available width.  PR #77 presents 2x2, while the layout contract avoids
  baking four fixed coordinates into sizing or bracket geometry so future
  3x3/general matrix presentation can reuse the same bounded foundation.
- Cells use equal compact preferred dimensions and deliberate row/column gaps.
  Wide space does not stretch the matrix.  Narrow layout wraps only the
  `A(t) =` label when necessary and preserves two mathematical columns.
- Both brackets are deterministic owner-drawn geometry derived from the full
  matrix-body bounds, with explicit inner and vertical padding.  They use the
  existing `Workflow::WorkspaceUI` semantic palette and DPI scale rather than
  font-dependent bracket glyphs or a Matrix-specific color authority.
- The equation-system UI principle reused here is coherent group-first layout:
  structural punctuation is drawn from the measured group bounds, while child
  editors remain embedded controls.  Expression state, row-major Tab order,
  active Math Pad target, evaluation, Sequence semantics, and Formal transport
  are unchanged.
- Broader Linear Transformation Workspace work remains deferred: reference /
  object / basis layer separation, vector transitions, direct basis editing,
  Matrix-to-Basis synchronization, Complex Plane, and Matrix Calculation
  Animation.
# PR #78 — Linear Transformation Workspace Foundation

- Linear-transformation presentation has one canonical
  `LinearTransformationViewConfiguration` with three independent semantic
  layers. Reference axes/grid are fixed world-space comparison geometry;
  basis vectors/grid are evaluated through `A(t)`; the transformable object
  is its own layer and Source Ghost means only the original object geometry.
- `EvaluatedMathematicalGeometry` carries a lightweight scene-layer tag.
  Preview and Formal render the same resolved geometry; no per-layer renderer
  or duplicate coordinate authority was introduced.
- Vector objects have a typed `VectorTransformationMode`. `MatrixTransform`
  evaluates `A(t)v`; `DirectTransition` evaluates
  `(1-u)vA + u vB` using the existing mathematical-animation temporal/easing
  boundary. Direct transition never infers a matrix and creates no timer.
- The stable transformation envelope includes both direct-vector endpoints,
  so scrub/play does not make the viewport chase the animated vector.
- Formal persistence uses the append-only, versioned, bounded
  `Workflow Linear Transform View` DATA descriptor. It carries view flags,
  vector operation, and numeric vA/vB. Existing headers retain their legacy
  flags; when the new descriptor is missing they map deterministically as:
  old Grid -> Basis Grid, old Source Grid -> Reference Grid, old Axes ->
  Reference Axes, old Basis -> Basis Vectors, old Geometry -> Object, and old
  Source Ghost -> Source Ghost. Malformed present descriptors fail closed.
- Workflow Projection exposes explicit Reference/Basis/Object controls and a
  typed vector-operation selector. Vector inputs use compact paired component
  rows; selecting a mode only edits canonical draft state and the existing
  Apply pipeline remains the commit authority.
- Runtime Hotfix A: single and sequence mathematical transports share the
  Matrix/Object/Linear-Transform-View Host items and both writers run in one
  Apply transaction. The inactive transport must mirror the active shared
  payloads. Writing an unavailable/default shared descriptor after the active
  descriptor silently forced legacy reconstruction (`DirectTransition` ->
  `MatrixTransform`). Shared payload mirroring now preserves one generation
  and one semantic state across the pair; the inactive header alone remains
  unavailable.

## PR #79 - Editable Matrix Calculation Sequence Foundation

- Matrix Calculation Sequence has two deliberately separate semantic levels.
  `MatrixCalculationOperation` is canonical, user-editable state with stable
  node-local identity, ordering, enabled state, typed operands, duration, and
  easing. `MatrixCalculationPlan` and its typed
  `CalculationPresentationStep` list are deterministic derived state and are
  never persisted as authority.
- The canonical pipeline is: Calculation Sequence -> resolve typed inputs ->
  derive Calculation Plan -> stateless temporal presentation -> mathematical
  geometry -> shared Preview/Formal rendering. The v1 arithmetic primitive is
  general finite `m x n` Matrix-by-`n`-Vector multiplication within bounded
  transport limits; invalid dimensions never truncate, pad, or reshape.
- Sequence order does not imply a data dependency. A vector operand explicitly
  selects either Manual or PreviousResult. PreviousResult means the last
  enabled, successfully resolved typed result; disabled operations consume no
  duration and are absent from the dependency chain. Random seeks reconstruct
  preceding final mathematical results directly rather than replaying frames.
- Neutral `TemporalStepTiming` provides duration weighting, exact-boundary
  behavior, operation-local easing, reverse scrub, and stateless evaluation.
  At an internal boundary the next enabled operation owns local progress zero;
  at global one the final enabled operation owns local progress one.
- Operation IDs are monotonically allocated and survive reorder, copy, and
  clone. Duplicate Operation copies configuration but receives a fresh ID.
  Selection reconciliation uses the ID rather than the list index.
- Preview and Formal rebuild the same typed plan and progressively reveal row,
  term, product, sum, component, and assembled-result presentation. A derived
  complete-sequence envelope remains the viewport authority so operation and
  presentation-step changes do not cause camera pumping.
- Formal persistence is an independent append-only versioned transport: two
  operation chunks are written before one header commit marker. V1 bounds are
  eight operations, 4x4 matrices, and length-four vectors; every DATA payload
  is within the 1024-byte Host limit. Generation, chunk count, IDs, enums,
  dimensions, finite values, and limits are validated, with malformed or
  oversized state failing closed and never being silently truncated.
- The calculation transport owns separate Host items from the older single and
  transformation-sequence modes. Inactive writers therefore cannot overwrite
  an active calculation payload; production ordering remains chunks first and
  header last, preserving the PR #78 shared-writer lesson.
- Deferred operation types include Matrix-by-Matrix, matrix arithmetic,
  determinant/inverse/row reduction, symbolic operands, arbitrary dependency
  references, graph branching, and elaborate number-flight animation.

### PR #79 Runtime/UI Hotfix A - Sequence Editor Projection Isolation

- Mathematical Animation combo item data is decoded through the typed mode
  conversion; invalid values fail closed instead of being clamped into a
  different mode. A mode change commits only the canonical mode, then reloads
  and projects the new mode's canonical state before visibility and layout are
  recomputed.
- Calculation and Transformation sequences retain independent canonical
  containers. Their mode-local UI selections are reconciled by stable
  `OperationId` / step ID after reload; list indices and presentation labels
  never act as state authority.
- The Calculation inspector is derived from canonical mode, selected
  operation ID, and typed operation kind. Matrix-by-Vector exposes Enabled,
  read-only Operation Type, Matrix A, Vector Source, conditional manual vector,
  Duration, Easing, and its derived summary. Shared matrix/vector HWNDs no
  longer write inactive-mode state during Preview or Apply.

### PR #79 Runtime/UI Hotfix B - Accessible Empty Calculation Sequence

- An empty Calculation Sequence is valid canonical state. Validation and
  Preview accept it without fabricating geometry or implicitly inserting a
  default operation. A missing selection remains an error only when the
  canonical sequence is nonempty.
- Outer-editor projection is independent from selected-operation projection:
  Calculation mode always exposes the list, Add action, management controls,
  and empty-state summary. Inspector fields appear only for a typed operation
  resolved by stable `OperationId`.
- Add uses the existing canonical default Matrix-by-Vector operation and
  selects its fresh ID. Deleting the last operation reconciles selection to
  zero and returns to the accessible empty editor. Management enablement is
  derived from the selected ID and its current position, never a list index.

### PR #79 Runtime/UI Hotfix C - Calculation Control Identity

- Runtime HWND correlation confirmed that the Calculation operation ListBox
  ID `24840` collided with the Matrix Grid Extent label generated by the
  page's historical `controlId + 100` convention. The same allocation also
  collided at `24849` and `24850` with Matrix Sequence duration/easing labels.
  `GetDlgItem` therefore returned an unintended sibling, so visibility and
  layout left the real ListBox hidden at its creation rectangle even though
  canonical projection requested the outer editor.
- Calculation Sequence now owns dedicated, disjoint control blocks:
  interactive controls `25200..25299` and generated labels `25300..25399`.
  The allocation is shared with a compile-time/focused-test uniqueness guard;
  semantic mode, stable OperationId, empty-state, planner, Preview/Formal, and
  transport authorities are unchanged.
- The temporary `CALC_RUNTIME_*`/`CALC_HWND_*` file diagnostics are compile-
  disabled by default after confirming the first broken edge. They do not log
  during normal Debug or production runtime.

### PR #79 Presentation Hotfix D - Structured Calculation Geometry

- Matrix Calculation presentation is derived from the existing typed
  `MatrixCalculationPlan`; arithmetic, dependency resolution, operation IDs,
  and temporal ownership remain unchanged. The previous flattened horizontal
  text sequence was replaced by shared structured two-dimensional geometry.
- Operands occupy the upper-left region, the active row derivation occupies a
  lower working region, and a reserved result vector occupies the right side.
  Stable semantic geometry roles identify matrix/vector values, brackets,
  pair connectors, products, sums, resolved components, and result slots.
- The typed stages remain `ShowOperands`, `SelectRow`, `PairTerms`,
  `MultiplyTerms`, `SumTerms`, `ResolveComponent`, `AssembleResult`, and
  `Complete`. PreviousResult operations use the same presentation path.
- Layout is computed from the full resolved sequence, including maximum
  dimensions and formatted expression widths. This produces one stable
  sequence envelope across stage changes, random seeks, and operation changes
  without viewport pumping. Invalid or non-finite geometry fails closed.
- Preview and Formal continue to call the same
  `BuildMatrixCalculationGeometry()` authority; no renderer-specific
  derivation or arithmetic path was introduced.

## PR #80 - Matrix-by-Matrix Calculation Animation

- `MatrixCalculationOperationType` and `CalculationValue` now carry Matrix-
  by-Matrix operations and typed Matrix results without flattening them into
  Vector semantics.  B is explicitly Manual or PreviousResult; the latter
  accepts only the immediately previous successful enabled Matrix result with
  compatible dimensions.  Vector/Matrix cross-type dependencies fail closed
  and never search farther backward or convert implicitly.
- Finite bounded arithmetic supports rectangular `m x n` by `n x p`
  multiplication through 4x4.  The existing plan vocabulary is generalized
  to row-major result cells.  Each cell derives a typed A-row/B-column term
  pairing, products, sum, resolved value, and fixed progressive C slot.
- Structured geometry reserves complete A, B, and C matrices from the first
  frame.  Row and column emphasis, term derivation, and progressive C reuse
  the same sequence-wide stable envelope.  Preview and Formal both consume
  `BuildMatrixCalculationGeometry()`; animation remains stateless and uses
  the existing duration/easing authority.
- The Calculation inspector uses typed combo item data for operation kind and
  Matrix-B source.  Matrix A/B editors reuse `MatrixEditorLayout`; hidden
  mode-local operands are preserved and are not parsed into the active type.
  New HWND IDs remain inside the Calculation-owned `25200..25299` and
  `25300..25399` ranges and participate in the uniqueness guard.
- Formal transport evolves append-only to version 2.  Existing Header (48
  bytes), OperationRecord (208 bytes), and main Chunk (856 bytes) remain; two
  Matrix-B companion chunks carry MatrixOperandRecord (152 bytes) in a
  MatrixOperandChunk (632 bytes).  Each Host DATA payload remains below 1024
  bytes.  Header commit is written last.  Generation, chunk position/count,
  stable OperationId association, enums, dimensions, finite values, and
  companion presence are validated; malformed or stale state fails closed.

## PR #81 - Typed Calculation Operation Framework

- `CalculationOperationSignature` is the bounded authority for each executable
  operation's typed input roles, PreviousResult capability, and output type.
  The only registered signatures remain Matrix-by-Vector
  `(Matrix, Vector) -> Vector` and Matrix-by-Matrix
  `(Matrix, Matrix) -> Matrix`; it is not a dynamic operation registry.
- `ResolveCalculationInputs` separates operand meaning from operand source.
  It resolves Manual or the immediately previous successful enabled typed
  result against the signature.  Type mismatch fails before arithmetic;
  operation evaluators continue to own dimensional, finite, and mathematical
  validity.  No Matrix/Vector conversion or farther-back search exists.
- The Calculation inspector derives its bounded operand projections from the
  same signature.  Existing static Win32 controls remain adapters: Matrix A,
  Vector, and Matrix B roles determine editor kind, source-selector relevance,
  and manual-editor visibility.  Hidden mode-local canonical values remain
  preserved.
- Matrix A and Matrix B use the same `MatrixEditorLayout` authority.  Optional
  dimension-selector bounds are now part of the complete operand-editor
  bounds, while bracket and cell geometry remains derived from the complete
  grid.  The following section starts after that full responsive/DPI-aware
  extent.
- Arithmetic, calculation plans, structured geometry, temporal scheduling,
  operation identity, and Preview/Formal authority are unchanged.  Formal
  transport remains concrete v2 serialization rather than signature
  reflection; descriptor sizes and Host item ordering are unchanged.

## PR #82 - Complete Matrix Operations Foundation

- The typed Calculation family now includes binary Matrix Multiply, Add,
  Subtract, and Hadamard Product plus unary Transpose and bounded integer
  Power (`0..8`). All return `CalculationValueType::Matrix`; scalar-valued
  operations intentionally remain deferred.
- Every source-capable Matrix signature slot resolves through the shared
  Manual/PreviousResult resolver. Matrix A is source-capable for Matrix-result
  operations, enabling Add -> Transpose -> Power chains without backward
  search or Matrix/Vector conversion. Swap A/B is an editor command only and
  is available only when both binary operands are Manual.
- Presentation retains one stateless temporal authority and four pedagogical
  families: row-by-column, element-wise, transpose index remapping, and
  repeated Matrix composition. Each plan reserves a stable complete operand
  and result envelope before evaluation; Preview and Formal consume the same
  derived geometry.
- Formal transport v3 appends two 88-byte parameter companions carrying
  stable OperationId, Matrix-A source, and bounded exponent. Existing Header
  (48), OperationRecord (208), main Chunk (856), MatrixOperandRecord (152),
  and MatrixOperandChunk (632) layouts and ordinals remain unchanged. v1/v2
  decode compatibility is retained, the header remains the last commit, and
  malformed association/enums/dimensions/finite values/exponents fail closed.

## Scalar Calculation and Matrix-to-Scalar Boundary

- Calculation sequence values are explicitly typed as Scalar, Vector, or
  Matrix. Scalar is finite-only and is never represented as a 1x1 Matrix.
  The shared immediate-previous resolver performs no implicit conversion.
- The canonical signatures now include `(Scalar, Matrix) -> Matrix` for
  Scalar multiplication and `(Matrix) -> Scalar` for Determinant and Trace.
  This permits a typed `Matrix -> Scalar -> Matrix` chain while preserving the
  established disabled-step, reorder, duration, easing, and stateless-seek
  semantics.
- Trace presentation collects diagonal terms. Determinant uses deterministic
  bounded pivoted elimination for evaluation; 1x1/2x2 receive direct
  pedagogical plans and 3x3/4x4 expose bounded working-matrix pivot stages.
  Preview and Formal derive the same stable Scalar/result geometry.
- Formal transport v4 appends two bounded Scalar companions containing
  OperationId, Manual/PreviousResult source, and the finite manual value.
  v1/v2/v3 decoding remains supported and the existing header remains the
  commit-last authority. Matrix inverse and general row-operation/solver UI
  remain deferred.

## Bounded Mathematical Expressions and Row Reduction

- Calculation presentation uses a small presentation-only expression layout:
  typed ordered tokens are measured, advanced left-to-right, and reported as
  one complete group bound. It is not a parser or symbolic-algebra authority.
  Scalar multiplication, Scalar results, and row-operation notation therefore
  do not derive later token positions from unrelated fixed anchors.
- `ElementaryRowOperation` is the typed authority for Swap, non-zero Scale,
  and non-zero Replacement. Operations are finite-safe, preserve rectangular
  matrices, and return new values rather than mutating canonical input.
- REF, RREF, and Matrix Inverse share one deterministic partial-pivot
  elimination trace with tolerance `1e-10`. REF performs forward elimination;
  RREF performs normalized Gauss-Jordan reduction; Inverse applies the same
  row operations to `[A | I]` and succeeds only when the left half reaches the
  identity.
- Elimination steps and augmented working matrices are derived plan state.
  Formal transport v5 adds only the operation enum range and regenerates the
  trace from canonical Matrix/source/timing state; descriptor layouts remain
  unchanged and bounded below 1024 bytes. Legacy v1-v4 decoding remains
  supported.
- Determinant and Trace final results use one shared ordered expression group:
  function token, equality token, then Scalar value. Each token advances from
  measured bounds; the sequence-wide envelope reserves the widest complete
  group. The commit stage does not emit a second stitched expression, so
  random seek and Preview/Formal reconstruction cannot retain an orphan
  equality or reorder the Scalar value.

## PR #85 - Presentation Parity and Preview Refresh Stabilization

- Custom Preview and bounded Composite snapshots now carry the same chart
  background, background-border, and grid presentation defaults used by the
  Formal renderer. Background/grid/border opacity is composed with the
  existing global animation alpha through the shared `PresentationOpacity`
  helper; no presentation layer may bypass Fade/global alpha.
- Composite drag/resize state remains owned by the Composite editor. Its
  change callback marks the runtime node and root Preview dirty without
  redundantly resynchronizing and relaying out the originating editor on
  every pointer sample. External graph changes still use the existing
  graph-binding synchronization path.
- The AviUtl2 Common Plugin item API addresses fields by effect and item name,
  but the legacy Host schema repeats generic names such as `Color`, `Opacity`,
  `Visible`, and `Thickness` across groups. The Custom UI must not issue
  ambiguous writes for those grouped items. Full custom editing of those
  fields requires an append-only uniquely named Host-schema migration;
  Preview/Composite mirrors are not a second Host persistence authority.

## PR #86 - Runtime Polish, Fitting Accessibility, and Axis Layout

- Composite Editor painting is atomic: the complete background, layer
  previews, selection chrome, and interaction overlays are rendered to one
  compatible back buffer and copied during `WM_PAINT`. Background erase stays
  suppressed. Pointer edits remain event-driven; the originating editor marks
  Preview/runtime dirty without performing a second graph-to-editor sync and
  layout for every drag sample. External graph changes retain the established
  synchronization path.
- Curve/Data Fitting remains owned by the existing `EditorState` and curve
  runtime. The Workflow Analysis projection exposes that authority for Line
  and Scatter through contextual model, fit-mode, coefficient/window, and
  style controls. Draft changes use the normal Preview path and Apply uses the
  existing validation and Host transaction; no fitting node or duplicate
  canonical state was introduced.
- Cartesian axis placement is a typed presentation policy independent from
  tick layout, title layout, and presentation margins. X supports Bottom,
  Top, Zero, and Custom; Y supports Left, Right, Zero, and Custom. Zero and
  Custom map through the active numeric/ordinal domain and clamp to the
  nearest plot edge when outside it. Existing projects retain Bottom/Left and
  Plot Edge title defaults.
- Tick direction, numeric/category label alignment, and optional Follow Axis
  titles derive from the resolved axis side. Top and Right annotation margins
  are calculated from measured tick, label, and title bounds; no fixed pixel
  compensation is used. Formal, Custom Preview, and bounded Composite state
  share the same axis fields and placement policy.
- Host compatibility remains append-only. The seven PR #86 tail entries are
  the `Axis Layout` group, X/Y Axis Position, X/Y Axis Custom Value, Axis
  Title Position, and the closing empty group descriptor. Inventory tests
  verify their identities and order rather than only the aggregate count.

## PR #87 - Standalone Architecture Foundation / Host Decoupling

### CURRENT dependency boundary

- Host-independent data and mathematics already include `DataSeries`,
  `TypedDataset`, XY data, transforms, Matrix data/operations, import parsing
  and modeling, statistics/fitting geometry, mathematical relations,
  sampling, calculation sequences, and image placement/resource values.
  These modules are exercised by ordinary test executables with no AviUtl2
  process or Host object.
- Host-independent visualization and temporal semantics include chart models,
  scales, axes, layout/geometry, presentation state, animation runtime,
  generated visuals, transitions, and the Workflow graph/evaluator/instance
  store. `TemporalEvaluationContext` accepts a normalized value; mapping an
  AviUtl2 range is an adapter operation and the resolver owns no clock.
- Workflow is primarily a Basic_S visualization workflow rather than an
  AviUtl2 workflow. Graphs, typed ports, immutable runtime values, Composite
  layout, transitions, and persistence/history do not use the Host SDK.
  Win32 canvas/export presentation and Formal generated-visual rendering are
  platform/Host adapters layered around that model.
- AviUtl2-specific code is concentrated in `MediaFilter`, `Frame`,
  `FrameProcessor`, `FilterItems`, `AviUtlRenderBackend`, Formal transport
  consumers/renderers, and the Common Plugin Host transaction/lifecycle code
  in `UIPlugin/WindowClient.cpp`. These own SDK types, object/frame access,
  registration, item serialization, and the final object-resource target.
- Mixed boundaries remain. `WindowClient.cpp` contains both the complete
  editor value model/validation/Preview orchestration and AviUtl2 read/write
  transactions. Text rendering has a host-neutral command interface but its
  current concrete service is DirectWrite/D3D. Workflow canvas export and
  hosted editor windows use Win32/GDI. Composite bounded snapshots and Formal
  transports are portable value packets, but exist specifically to project
  canonical UI/Workflow state into the Host object and are not authorities.

### State authority

- The persisted AviUtl2 object fields (`FilterItems`) are authoritative for
  Formal legacy-object rendering. `g_committedState` is a readback-confirmed
  UI mirror; `g_editingState` is the uncommitted candidate. Preview consumes
  the candidate and never becomes persistence authority.
- Workflow canonical state remains `WorkflowInstanceStore` resources,
  `VisualNodeState`, `CompositeNodeState`, transition/temporal state, and the
  existing value authorities stored by those nodes. `editorSnapshot` retains
  the established complete editor-value projection; it is not a Host object.
- Fitting and animation retain their existing EditorState/VisualNodeState
  ownership. Runtime render states, generated geometry, Preview geometry,
  Composite snapshots, and bounded Formal packets are derived projections.
  PR #87 adds no Standalone state, no second EditorState, and no global state.

### Dependency cut performed

- `IRenderBackend` and `ChartRenderer` no longer include `filter2.h`, Win32
  declarations, `VERTEX_TYPE`, `VERTEX_COLOR`, or an AviUtl2 texture-name
  parameter. Core submits typed `RenderColorVertex` triangle/quad lists
  through the host-neutral `RenderPrimitive` contract. Images continue to use
  the existing host-neutral `IImageRenderBackend` path.
- `AviUtlRenderBackend` explicitly owns the SDK include and adapts the neutral
  colored primitives to its D3D/AviUtl2 target. This preserves geometry,
  alpha composition, object-resource output, text/image behavior, and all
  Host serialization. A mock backend test verifies primitive topology,
  coordinates, and render-alpha composition without any Host SDK dependency.

### TARGET / FUTURE minimum standalone milestone

- First create a `BasicSCore` build target from the already host-independent
  source set; do not copy those sources or fork Workflow. Move/generalize the
  existing EditorState value/validation definition out of `WindowClient.cpp`
  only when the standalone shell needs it, preserving that same authority.
- Add one small application shell that supplies data, the existing canonical
  editor/Workflow state, normalized time, and implementations of
  `IRenderBackend`, `ITextRenderBackend`, and `IImageRenderBackend`. On Windows
  the existing D3D/DirectWrite machinery may be adapted; it need not be
  rewritten merely to prove standalone execution.
- Keep AviUtl2 registration, FilterItems, object/frame access, Host
  transactions, bounded Host transports, and object-resource rendering in an
  AviUtl2 adapter target. The first standalone vertical slice should be one
  existing dataset -> existing chart -> existing animation progress -> render
  target, with no second UI, renderer, Workflow, or canonical state.
- Remaining blockers are build-target separation, the mixed EditorState/UI
  transaction unit, and selection of a standalone window/render target. They
  do not require replacing Chart, Workflow, Composite, or serialization.
  New statistical analysis can remain entirely in Core and be projected by
  either UI/Host adapter later.

## PR #88 - Core Assembly and Editor State Boundary

### CURRENT

- `BasicSCore` is the reusable static Core assembly.  It directly compiles the
  existing data/XY/transform, statistics and fitting, mathematical relation,
  sampling, Matrix/calculation, chart/axis/layout, animation/transition,
  Workflow graph/runtime/typed-value, rendering-contract, and editor-state
  validation implementations.  It is not a copy or a second implementation.
- The Core target and its public boundary contain no AviUtl2 SDK headers,
  `FILTER_PROC_VIDEO`, Host primitive types, registration entry points, or
  lifecycle calls.  A CTest guard scans both selected public headers and the
  actual CMake source manifest.  `CoreAssemblyTests` links only `BasicSCore`
  and instantiates the real `EditorState`, validation, Workflow runtime,
  TypedDataset, rendering primitive, and `BarChart` implementation.
- Windows-specific services remain distinct from AviUtl2 integration.
  Current WIC image loading and Win32-assisted numeric/layout implementations
  may be reused by a Windows standalone application; concrete D3D/DirectWrite
  text rendering and Win32/GDI application windows remain outside Core.
- AviUtl2 adapter ownership remains unchanged: `MediaFilter`, `Frame`,
  `FrameProcessor`, `FilterItems`, `AviUtlRenderBackend`, plugin registration,
  object/frame access, Host item serialization, bounded Formal transport, and
  Common Plugin transactions/lifecycle stay in Formal/UI targets.
- The single `EditorState` value definition now lives in `EditorState.h` and
  its host-independent range/consistency validation lives in
  `EditorStateValidation.cpp`.  `WindowClient` still owns
  `g_committedState` (readback-confirmed mirror), `g_editingState` (candidate),
  Preview orchestration, and Host read/write/Apply.  No `CoreState`,
  Standalone state, synchronization layer, persistence change, or semantic
  default change was introduced.
- Target dependency direction is `BasicSCore <- DataVisualization` and
  `BasicSCore <- DataVisualizationUI`; tests may link Core directly.  The
  legacy plugin source lists still compile some Core sources in parallel to
  avoid an aggressive one-PR target reorganization.  Reducing that remaining
  duplicate compilation is build hygiene, not a second runtime authority.

### DEFERRED

- Fully deduplicating the Formal/UI/test source inventories is deferred until
  each residual mixed dependency can move without linker or lifecycle risk.
- DirectWrite/D3D text services, WIC packaging, and Win32/GDI windows/export
  may receive explicit platform-service targets later; cross-platform support
  is not implied.
- A standalone renderer/backend, application window, input loop, persistence
  format, and full standalone UI are intentionally not part of PR #88.

### NEXT MILESTONE

- PR #89 can add a minimal `BasicS.exe` linked to `BasicSCore`, provide one
  fixed/input dataset, instantiate an existing Chart, and implement a small
  standalone render target behind the existing `IRenderBackend`,
  `ITextRenderBackend`, and `IImageRenderBackend` contracts.  It should prove
  one standalone render path, not migrate the full application or fork state.

## PR #89 - First Standalone Bootstrap

### CURRENT

- `BasicSStandalone` produces `BasicS.exe` and links directly to
  `BasicSCore`; it does not link either AviUtl2 plugin or any Host
  registration/lifecycle implementation.  Its only application dependencies
  are the Windows window/GDI presentation libraries plus the existing WIC/COM
  platform dependencies reached by Core chart code.
- The first standalone visual is the existing `BarChart`, populated with the
  deterministic values 10, 25, 15, and 30.  `BarChart` owns scale, layout,
  grid, axes, and bar geometry; the application shell does not draw a second
  set of fake bars.
- `StandaloneRenderBackend` implements the PR #87 `IRenderBackend` contract.
  It rasterizes the same `RenderPrimitiveType` / `RenderColorVertex` triangle
  and quad submissions into an opaque 32-bit framebuffer with source-alpha
  blending.  The Win32 shell only presents that buffer through a top-down DIB.
- Window lifetime is a normal event-driven `wWinMain`/message-loop contract.
  `WM_PAINT` derives chart size from the current client rectangle, `WM_SIZE`
  invalidates once, background erase is suppressed, minimize/restore follows
  the normal paint path, and `WM_DESTROY` exits cleanly.  There is no timer,
  polling loop, hidden AviUtl2 dependency, or standalone clock.
- Animation is intentionally static at normalized progress 1.0.  Text and
  image backends are not attached in this first proof; chart geometry, grid,
  border, axes, and colors are sufficient to prove Core rendering outside the
  Host.  Core still queries the same optional text/image interfaces, so their
  absence changes no Core contract.

### DEFERRED TO PR #90

- Standalone EditorState controls, persistence, data import, Workflow UI,
  animation controls, text service integration, image presentation, and a
  GPU-backed standalone renderer remain application-migration work.
- The software backend is deliberately a bounded bootstrap adapter.  It is
  not a replacement rendering architecture and does not alter
  `AviUtlRenderBackend` or Core geometry semantics.

## PR #90 - Standalone Feature Parity Migration Baseline

### CURRENT

- `EditorStateChartBuilder` is the Host-neutral assembly boundary from the
  single canonical `EditorState` value into existing `BarChart`, `LineChart`,
  `ScatterChart`, and `PolarChart` objects plus the existing animation
  `RenderState`.  It reuses `DataTransform`, explicit/ordinal X semantics,
  `ObservationStyle`, Bar baseline/color policy, Axis Presentation,
  statistics, regression/outlier presentation, fitting, and animation
  runtime.  It does not use FilterItems, Composite transport, or Host state.
- `BasicS.exe` now has a deliberately utilitarian migration surface for
  Bar/Line/Scatter/Pie/Rose selection, direct numeric data, CSV/TSV import,
  grid and axis position controls, existing fitted-curve models, existing
  animation modes/progress, and background image selection.  UI edits are
  parsed into a candidate `EditorState`, validated by
  `ValidateEditorState`, then replace the application-owned canonical
  `EditorState`; there is no fake Host Apply transaction or second state.
- `DelimitedTextParser` and `DataImportModel` are included in `BasicSCore`.
  One-column imports retain ordinal X; two-column imports use explicit X/Y.
  The existing capacity, finite-number, and header-detection policies remain
  authoritative.
- `StandaloneRenderBackend` now also implements the existing optional
  `ITextRenderBackend` and `IImageRenderBackend` contracts.  GDI provides the
  Windows text platform service; decoded `ImageResource` RGBA data is sampled
  through the existing `ImagePlacement`.  Neither service introduces Host
  primitives into Core or standalone state.
- Standalone remains event-driven.  Apply/import/resize invalidate the
  preview; there is no polling, hidden clock, or AviUtl2 dependency.

### LIMITED / BLOCKED

- Box Plot, Heatmap, and Normal Distribution remain available in Core and the
  plugin, but are not exposed by this first standalone migration surface.
  Their chart-specific editor contracts require a further bounded UI pass;
  no standalone-specific implementation was added.
- Workflow and Composite graph/runtime are reusable in `BasicSCore`, but the
  mature editors still depend on `WindowClient` global callbacks, active Host
  session binding, and plugin-owned window orchestration.  They are blocked
  from the PR #90 standalone surface until those application services have a
  Host-neutral owner.  Core graph/Composite semantics were not duplicated or
  routed through Formal transport.
- Standalone project persistence, final navigation/visual design, export,
  installer, and new analytical/chart functionality remain deferred by the
  PR #90 contract.

### RUNTIME COMPLETION GATE

- The apparent Bar-only Chart selector was a Win32 presentation defect, not a
  chart-builder limitation: the `CBS_DROPDOWNLIST` window was laid out at the
  closed-control height, which also constrained the popup list to roughly one
  visible row.  The selector now uses a bounded drop height sized for all five
  existing choices.
- `StandaloneWorkspaceUI` owns only UI projection metadata.  It explicitly
  maps Bar, Line, Scatter, Pie, and Rose to the existing canonical
  `EditorState` fields (`chartType` plus `polarStyle`) and never casts a combo
  index into a runtime enum.  Every choice is regression-tested through
  `BuildEditorStateChart`.
- `BasicS.exe` now reuses the Host-neutral Workflow presentation foundation:
  `WorkflowWorkspaceUI` remains the semantic palette authority and
  `CalculateWorkflowWindowLayout` supplies the Navigation / Preview /
  Inspector shell geometry.  The standalone window does not copy the plugin
  Workflow editor, session owner, or Host callbacks.
- The Inspector uses permanent child controls and contextual show/hide.  Apply
  parses only the active page (Data, Chart, Analysis, Animation, or
  Presentation), so hidden controls cannot invalidate an unrelated edit.
  The one application-owned `EditorState` remains the sole canonical state.
- Workflow graph and Composite editing remain blocked on Host-neutral editor
  services; this gate deliberately migrates presentation conventions rather
  than creating a second editor architecture.

## PR #91 - Standalone Migration Completion

### Inspector layout and Windows presentation

- The Data Inspector overlap was caused by a mixed-height cursor bug:
  `BasicSMain` gave the multiline edit a 118-DIP rectangle but advanced the
  shared layout cursor by the normal 27-DIP control height.  The Import button
  was consequently placed inside the edit and its native scrollbar area.
- `CalculateStandaloneDataPageLayout` is now the single pure layout contract
  for the Data label, multiline editor, and Import button.  It accounts for
  the editor's real height, DPI scale, lower actions, and minimum content
  height; resize and representative 100%/150% DPI layouts are regression
  tested.
- The multiline edit remains a native Win32 EDIT, but requests the supported
  `DarkMode_Explorer` visual style for its non-client scrollbar.  Track and
  text colors still derive from `WorkflowWorkspaceUI`; native scrollbar
  internals remain owned by Windows and are not replaced by a second widget
  toolkit.

### Localization authority

- `UIStrings` remains the only English/Traditional-Chinese resource table.
  Its Host-independent implementation is now built as `BasicSLocalization`
  and linked by both `BasicS.exe` and `DataVisualizationUI.aux2`; Standalone
  does not carry a parallel translation database.
- Standalone exposes runtime language selection on Presentation and
  relocalizes Navigation, Inspector labels, chart/axis/fitting/animation
  choices, commands, status messages, and its window title.  There is still
  no standalone application/project persistence service, so this first
  Standalone language selection is process-local; the plugin retains its
  existing JSON preference behavior.

### Custom animation curve

- The editor changes the existing v2 `SerializedAnimationCurve` stored in the
  one canonical `EditorState`.  Its two endpoint tangent handles are clamped
  to the normalized unit square; endpoints remain fixed at `(0,0)` and
  `(1,1)`, and `IsValidAnimationCurve` remains the validation authority.
- Dragging commits a validated candidate immediately for preview and Reset
  restores `DefaultAnimationCurve`.  `EditorStateChartBuilder` continues to
  pass this curve to `AnimationRuntime`; no Standalone animation engine or
  alternate evaluator exists.

### Remaining mature chart wiring

- The Host-neutral builder now assembles the existing Box Plot, Heatmap, and
  Normal Distribution charts in addition to Bar, Line, Scatter, Pie, and
  Rose.  It uses the existing matrix materialization, distribution fitting,
  chart style, animation, and rendering contracts.  Standalone-specific chart
  classes were not introduced.

### Editor decoupling result and migration matrix

- Workflow editor: **BLOCKED**.  Core graph/evaluator/store are Host-neutral,
  but the mature window is an orchestration unit that directly hosts
  WorkflowProjectionPage, MatrixEditor, and CompositeEditor and exposes
  plugin formal-apply/Host-progress callbacks.  Moving it would require a
  reusable application-services owner and a bounded source-target split, not
  merely adding one source file to Standalone.
- Composite editor: **BLOCKED** by the same hosted Workflow window ownership
  and shortcut/preview callback authority.  Composite model/render semantics
  remain shared; no duplicate editor was created.
- Matrix/calculation editor: **SHARED CORE - NO STANDALONE UI YET**.  Matrix
  data, operations, calculation sequence, and editor model are reusable, but
  the mature window is node/context driven and hosted through WorkflowWindow.
- Data and CSV/TSV, Bar/Line/Scatter/Pie/Rose/Box Plot/Heatmap/Normal
  Distribution, Axis/Grid, Background/Text/Image, fitting/statistics,
  animation/custom curve, and localization are **STANDALONE MIGRATED**.
- Workflow/Composite formal application and AviUtl2 project serialization are
  **HOST-ONLY BY DESIGN**.  Standalone project persistence is **NOT IMPLEMENTED
  YET** because no reusable project-format authority exists.
- Workflow PNG/SVG export has reusable Core/system pieces but no Standalone
  graph editor owner, so it is **SHARED CORE - NO STANDALONE UI YET**.  A
  general Standalone chart/project exporter is **NOT IMPLEMENTED YET**.

The dependency direction remains:

```text
BasicSCore          BasicSLocalization
     \                 /
      BasicS.exe Windows UI

BasicSCore + BasicSLocalization + AviUtl2 adapters -> DataVisualizationUI.aux2
```

`BasicS.exe` does not link the AviUtl2 SDK, FilterItems, Formal transport, or
either plugin binary.

## PR #92 — Standalone connectivity and application services

### Application boundaries

- `Application::EditorStateSession` is the Standalone state-commit authority:
  every candidate passes through `ValidateEditorState` before replacing the
  single `EditorState` snapshot.  It does not emulate Host EDIT_SECTION or
  readback.
- `TemporalPlaybackController` owns normalized application time only.  A Play
  or Resume captures the starting progress, and each presentation wake-up
  projects total monotonic elapsed time from that anchor.  Win32 currently
  requests an active presentation opportunity every 8 ms and kills the timer
  on Pause, Stop, completion, and shutdown; cadence is not the animation
  clock and idle UI remains event-driven.
- `PreviewVisualOutputSink` receives validated `EditorState` snapshots and has
  no `FILTER_ITEM` or plugin dependency.
- `WorkflowDocumentController` owns the existing `WorkflowCanvasModel`,
  runtime, instance store, and editor session without AviUtl2.  This proves
  the application ownership boundary, but does not duplicate the editor.

### Runtime Hotfix — live candidate preview and frame pacing

- Standalone Inspector edits now build a page candidate from the latest valid
  preview snapshot, run the shared `ValidateEditorState`, and replace only the
  `PreviewVisualOutputSink` snapshot.  `EditorStateSession` changes only when
  Apply succeeds.  Invalid intermediate text therefore leaves both canonical
  state and the last valid preview intact; a subsequent valid edit resumes
  live preview without a second state authority.
- Data, Chart, Analysis, Animation, Presentation and the shared Function /
  Relation editor callback all use that candidate-preview boundary.  Curve
  handle drags likewise update the same candidate curve immediately and are
  committed only by the existing page Apply operation.
- Win32 invalidation is asynchronous and naturally coalesced, while the sink
  stores one latest snapshot: obsolete mouse/timer presentations are not
  queued.  Playback and curve-only changes reuse the assembled `Chart` and
  shared Function/statistical geometry, rebuilding only the existing shared
  `Animation::RenderState`; semantic edits and viewport changes invalidate the
  assembly cache.
- The existing Function runtime cache remains the sole parsing/sampling cache.
  No Standalone renderer, chart state, animation clock, or curve authority was
  added.

### Connectivity baseline

| Capability | PR #92 state | Durable boundary/result |
|---|---|---|
| CSV/TSV parser and one/two-column import | FULLY CONNECTED | Existing parser/model; compact Standalone auto mapping |
| Mature import mapping dialog | BLOCKED | Dialog and transaction are still a large private `WindowClient.cpp` unit |
| Manual explicit X | FULLY CONNECTED | Ordinal/Explicit selector and exact-count validation use `XData::State` |
| Value transforms | FULLY CONNECTED | Raw/Difference/Rate/Mean Difference use existing `DataTransform` |
| Color/opacity rules | BLOCKED | Canonical rules render, but the mature typed color UI remains plugin-owned |
| Eight chart types | BLOCKED (runtime connected; full editor parity not migrated) | Existing chart classes plus one canonical representative contextual field per type; remaining dense controls are private `WindowClient` UI |
| Grid / Axis / titles | BLOCKED (bounded controls connected) | Rows/columns, side/zero/custom values and X/Y titles feed shared state/builder; full tick/typography/color editor is still plugin-private |
| Background image | BLOCKED (bounded controls connected) | Path, fit, opacity, scale and border thickness reuse shared image path; full typed fill/border color UI is still plugin-private |
| Statistics overlays | BLOCKED (enablement connected) | Mean, above/below, mean area, SD, regression, residual and outlier enablement; thresholds/style editors remain plugin-private |
| Curve fitting | BLOCKED (substantial controls connected) | Model, auto/manual, degree/window, equation and R-squared; manual coefficient and full presentation editor remain plugin-private |
| Function / Piecewise / Relation System | FULLY CONNECTED | Reuses `FunctionEditorWindow`, document, parser/runtime and Line/Scatter overlays |
| Standalone playback | FULLY CONNECTED | Play/Pause/Stop, duration, progress and existing custom curve/runtime |
| Mathematical animation / transitions | BLOCKED | Workflow editor migration boundary below |
| Workflow editor | BLOCKED | Window navigation callback still delegates hosted load/apply/preview mapping to `WindowClient` |
| Composite editor | BLOCKED | Hosted by the same Workflow/WindowClient orchestration; model is shared |
| Matrix / Calculation editor | BLOCKED | Hosted node/context editor requires the same callback extraction |
| Workflow PNG / SVG | BLOCKED | Exporters are reusable, but no Standalone active Workflow editor/document UI exists yet |
| General chart PNG | DEFERRED NEW CAPABILITY | Requires a bounded application export service |
| General chart SVG | NOT IMPLEMENTED | No canonical vector-document authority; raster embedding is not accepted |
| Project persistence | DEFERRED NEW CAPABILITY | Explicitly reserved for PR #93+ |

The Workflow STOP rule was reached after the controller extraction: wiring the
current window with a null callback produces a canvas whose hosted projection
pages cannot load or commit; implementing a Standalone callback would copy the
large `WindowClient` mapping authority.  The next safe step is to extract that
mapping into one shared Workflow editor adapter, not to create
`StandaloneWorkflow` or duplicate Composite/Matrix editors.

### Core assembly consolidation

- `WorkflowCanvasModel.cpp` now belongs to `BasicSCore`; Formal and UI link the
  shared object instead of compiling their own copies.
- Mixed Host/UI orchestration sources remain in their frontend targets.  They
  must not be moved merely to reduce a source-list count.

## PR #93 — Standalone migration completion pass

### Safe connectivity completed

- Standalone text import now uses the existing `DelimitedTextParser`,
  `DataImportWorkflow`, and `DataImportModel` through a mapping dialog with
  header/no-header, ordinal/explicit X, Y selection, validated preview and
  cancel-without-mutation semantics.  TXT, CSV and TSV are file-entry variants
  over the same parser/model, not separate parsers.
- `StandaloneStyleDialog` is an editing-candidate frontend over the one
  `EditorState`.  It exposes canonical series/background/border/grid/axis,
  analysis overlay, fitting/function, Box, Heatmap and Distribution color
  fields plus only the opacity/width fields that already exist.  Valid changes
  publish through `PreviewVisualOutputSink`; outer Apply remains the canonical
  `EditorStateSession` commit.
- `Application::EncodePngBgra` is the bounded image-export service for an
  already-rendered BGRA surface.  Single Chart PNG exports the current
  Standalone preview without rebuilding another renderer.  The mature
  Workflow PNG encoder delegates to the same service; Workflow SVG remains its
  existing true vector document implementation.
- `PresentationRequestGate` makes the latest-state policy explicit: one dirty
  transition schedules presentation, further input replaces the candidate but
  does not queue another frame, and paint consumes the pending request.  Idle
  remains event-driven and playback time remains monotonic elapsed time.

### Workflow hosting STOP rule

The application-owned `WorkflowDocumentController` remains valid and
Host-independent, but the mature Win32 Workflow window cannot yet be linked to
`BasicS.exe` without violating the migration boundary.  Its callback enters
`WindowClient.cpp::NavigateFromWorkflow`, whose load/apply/preview mapping uses
global Host editor state, Host formal projection, Host readback and private
Matrix/Composite callbacks.  Passing a null callback leaves hosted pages
unusable; copying that mapping would create a Standalone-specific semantic
authority; linking `WindowClient` would introduce AviUtl2 lifecycle/SDK state.

The smallest future unblocker is one shared application-owned Workflow editor
adapter that owns node-to-editor draft mapping and accepts separate output
adapters: `EditorStateSession`/`IVisualOutputSink` for Standalone and Host
transaction/formal projection for AviUtl2.  Until that extraction is complete,
Standalone Workflow Canvas/Projection, Matrix/Calculation, Composite and
Workflow PNG/SVG UI entry points are correctly reported BLOCKED rather than
presented as partial or fake Host functionality.  Their Core models, runtime,
exporters and automated tests remain shared and intact.

### Explicit deferrals

- General Chart SVG has no canonical vector-document authority and remains a
  new product feature; PNG-in-SVG is forbidden.
- Project New/Open/Save, schema/versioning, asset packaging, preferences and
  whole-project undo/redo remain PR #94+ application capabilities.
- No FILTER_ITEM, Host Progress, plugin binary, second Workflow/Matrix/
  Composite model, second parser, or second animation runtime entered the
  Standalone boundary.

## PR #94 — Workflow editor mapping extraction and Standalone hosting

### Shared application mapping authority

- `Application::WorkflowEditorAdapter` is the Host-neutral node-to-`EditorState`
  mapping authority for Data and resolved Visual owners. It loads canonical
  Workflow snapshots, validates editor-local candidates, publishes Preview
  through an application frontend boundary, and commits Apply back to the one
  `WorkflowInstanceStore` authority. Multi-target Style/Animation resolution
  uses the existing `ResolveVisualTargetSet`; it does not create modifier-local
  copies of visual semantics.
- `WindowClient` now delegates its established Workflow Data/Visual Load and
  Apply operations to this adapter after its legacy-Host seed compatibility
  step. FILTER_ITEM transactions, Formal transport/readback and Host Progress
  remain in the AviUtl2 frontend.
- `WorkflowWindow` accepts an externally owned `WorkflowCanvasModel` in
  addition to its legacy plugin-session overload. `BasicS.exe` supplies the
  model owned by `WorkflowDocumentController`; the window never silently swaps
  document authority while live.

### Standalone mature-window hosting

- The existing Workflow Canvas, Node Library, workspace tabs, Projection page,
  Matrix editor and Composite editor now link into `BasicS.exe`; no simplified
  canvas or second Matrix/Composite document was introduced.
- Standalone navigation activates the shared adapter. Matrix and Composite
  pages retain their canonical `WorkflowInstanceStore` callbacks. Common
  Data/Chart/Function/Style/Analysis/Animation projection candidates use the
  shared adapter's validate/Preview/Apply boundary. Workflow PNG/SVG remain the
  existing exporters owned by the mature Workflow window.
- Standalone Output resolves the existing unique Output producer and publishes
  a resolved visual `EditorState` through `PreviewVisualOutputSink`. It never
  invokes Formal transport or FILTER_ITEM.

### Remaining bounded limitations

- The oversized legacy `HandleWorkflowProjectionPage` still contains advanced
  projection-value presentation mapping and Transition preview construction
  coupled to WindowClient rendering helpers. Data/Visual canonical Load/Apply
  no longer belongs exclusively to it, but a complete extraction of every
  advanced Projection control and generated Transition/Composite output frame
  is not yet finished.
- Standalone Transition typed state is loadable/applyable without Host state,
  but editor-local generated transition Preview remains limited. Composite
  editing and element Preview are hosted; publishing a complete Composite as
  the main Standalone output still requires a generic application visual-result
  sink rather than an `EditorState`-only sink.
- Consequently PR #94 is reported PARTIAL. The next smallest extraction is a
  shared `WorkflowProjectionController` plus a generic application
  `ResolvedVisualOutput` sink, leaving only HDC/Host presentation adapters in
  each frontend. This is extraction debt, not permission to copy
  `HandleWorkflowProjectionPage` into Standalone.

## PR #94 Runtime Hotfix — Workflow control/layout normalization

- `WorkflowControlLayout` separates the logical one-row ComboBox height from
  the Win32 dropped-list window height. Workflow selectors show up to eight
  choices at once (short lists show all items) while their containing editor
  row and scroll extent remain unchanged. The same sizing calculation is used
  by the Standalone inspector and hosted Workflow Projection, Function,
  Matrix and presentation controls.
- `WindowLayoutTransaction` batches related child-HWND geometry updates with
  `BeginDeferWindowPos` and suppresses intermediate child repaint. Workflow,
  Matrix and Composite layouts now publish their final geometry and then issue
  one coalescible invalidation; Projection keeps its existing batched layout
  and no longer forces erase/synchronous intermediate paints.
- Captured Workflow and Composite drags materialize the button-up coordinate
  through the same drag update path before committing. This closes the
  coalesced-mouse-message gap where persisted geometry could otherwise trail
  the position displayed at release. No polling, FPS loop, timer repair or
  alternate candidate/Preview/Apply authority was introduced.

## PR #95 checkpoint: layout, frame telemetry, resolved-output boundary

- Node Library logical rows are projected to client coordinates by
  `ProjectNodeLibraryRowToViewport()` exactly once. The same projection now
  supplies visibility, native child placement, and partial-row clipping.
  Direct child HWNDs retain their row geometry but receive a viewport-relative
  window region, preventing a partially visible row from painting below the
  Node Library viewport. Layout commits remain batched and revisioned.
- Standalone frame profiling is bounded to the latest 240 samples per phase.
  Debug shutdown output reports candidate, chart assembly, animation-state,
  rasterization, presentation, and frame-interval average/p95/worst values,
  plus requested/painted/coalesced counts. The profiler owns no timer.
- Animation-independent chart assembly remains cached. The standalone pixel
  backend now also reuses its allocation when dimensions are unchanged;
  timer cadence and monotonic playback semantics are unchanged.
- `WorkflowProjectionController` is the Host-independent tagged resolution
  boundary for Chart, Generated, and Composite canonical results. Shared
  Workflow-to-EditorState primitives live in `WorkflowEditorAdapter`; the
  controller contains no FILTER_ITEM, edit section, HWND, or Host progress.
- The tagged Generated/Composite results are resolved but their Standalone
  presentation adapters are not yet complete. Full Basic_S project
  persistence is also not present at this checkpoint; do not claim PR #95
  document/runtime completion until those affected gates are implemented.

## PR #96 runtime correction checkpoint

- Runtime evidence rejected #95's per-child `SetWindowRgn` strategy. Native
  owner-draw Node Library buttons are still direct children of the Workflow
  window, so a partially visible button plus a separately mutated window
  region can expose geometry from two layout revisions. PR #96 preserves the
  shared logical projection and batched placement, removes all per-child
  regions, and only shows native rows whose complete rectangle belongs to the
  current viewport. Partially visible rows appear on the next scroll revision.
- Debug builds retain at most 32 representative Workflow layout snapshots in
  memory and write `%TEMP%\\BasicS_WorkflowLayout.log` when the Workflow HWND
  is destroyed. Runtime correlation showed that identical projected geometry
  could still alternate between visible and hidden because both the tab-level
  control helper and `ApplyNodeLibraryPresentation()` wrote native visibility.
  Node Library rows, category headers, and its scrollbar now have one writer:
  the batched projection commit. Diagnostics include `workflowActive`, desired
  visibility, child `WS_VISIBLE`, effective visibility, parent visibility, and
  the Begin/Defer/End commit result. A failed Win32 deferred-position batch is
  replayed from the same final placement snapshot with `SetWindowPos`; it does
  not fall back to a second geometry calculation. No per-scroll disk I/O or
  polling is introduced.
- Standalone performance telemetry is now directly observable. A normal Debug
  session creates `%TEMP%\\BasicS_Performance.log` immediately with an active
  session marker, then replaces it on normal shutdown with a flushed summary
  containing the PID, bounded sample counts, average/p95/worst phase costs,
  frame intervals, and requested/painted/coalesced counters. This uses the
  same proven diagnostic-directory policy as the Workflow layout log;
  OutputDebugString and a debugger are not required.
- Rasterization telemetry is subdivided without changing animation cadence:
  resize/reuse, clear, primitive rasterization, text (framebuffer copy/GDI/
  composite), image rendering, DIB submission, window buffer creation, and
  final BitBlt are measured separately. Pixel blend/translucency counts provide
  context without installing a per-pixel timer. Playback-to-playback intervals
  are reported separately from inactive/user-driven paint gaps.

## PR #96 completion checkpoint

- The final Node Library presentation bug was downstream of layout math. Row
  HWNDs were moved with `SWP_NOREDRAW`, but the enclosing layout completed with
  parent-only invalidation; owner-draw children could retain pixels from the
  prior revision while queried rectangles were already correct. The final
  layout commit now invalidates parent and children together with
  `RDW_ALLCHILDREN`. Layout, placement, paint, and the optional
  `BASIC_S_NODE_LIBRARY_OVERLAY` diagnostic consume one monotonically
  increasing revision. No scroll formula, polling, or repaint timer changed.
- The CPU rasterizer retains one primitive contract while rejecting empty,
  offscreen, and degenerate triangles before the pixel loop, clamping bounds,
  stepping edge equations incrementally, directly storing opaque pixels,
  skipping transparent pixels, and span-filling uniform opaque axis-aligned
  quads. Translucent quads retain the original two-triangle source-over path.
  `%TEMP%\\BasicS_Performance.log` records primitive mix, tested/covered/
  opaque/translucent pixels, fast-quad count, and overdraw ratio. Equivalent-
  workload improvement remains a manual acceptance measurement.
- `BasicSDocumentSnapshot` and `WorkflowDocumentSnapshot` are Host-free value
  snapshots over the existing `EditorStateSession`, graph, instance store,
  and presentation authorities. `WorkflowInstanceStore` exposes const
  persistent inventories and deep-copy relation-sampling semantics. Restore
  first builds and validates a complete replacement, then commits the already
  validated chart state and swaps the Workflow model. Failed validation leaves
  both live authorities untouched. Tests cover Data, visual Style, Matrix,
  Composite geometry, Transition appearance, Relation Sampling, typed
  connections, and presentation.
- `.bspj` and shell New/Open/Save/Save As remain deferred at this checkpoint.
  Mature snapshot values still lack stable public schema records for all
  nested types, notably `MatrixOperationHistory` and typed `std::any` editor
  snapshots. Raw object dumps and serializer-side private reconstruction are
  forbidden; the remaining persistence work must expose explicit value
  records first.
- `ResolvedVisualOutput` truthfully resolves tagged Chart, Generated, and
  Composite results. Standalone Chart presentation works. Complete Generated
  presentation still requires extracting the Host-independent endpoint-
  geometry projection currently owned by `WindowClient`; Composite main
  output requires recursive tagged-layer resolution. Standalone remains
  fail-closed rather than masquerading either payload as `EditorState` or
  duplicating those semantic paths.

## PR #97 persistence and Node Library checkpoint

- The remaining Node Library corruption was architectural: each logical row
  was simultaneously represented by `NodeLibraryLayout`, parent painting,
  an owner-draw BUTTON HWND, native placement/visibility, and (historically)
  child clipping. Correct rectangles therefore did not guarantee a coherent
  presented row. Category headers and node rows are now painted and hit-tested
  by the Workflow parent from the same `NodeLibraryLayout` projection. Only
  the native vertical scrollbar remains. Scroll offset is interpreted once;
  hover/press and category/node activation are parent-owned. First layout is
  constructed before the first visible parent paint, with no zero-sized row
  HWND phase or delayed repair timer.
- `MatrixOperationHistoryRecord` is a versioned semantic record containing
  only tagged operations and operand matrices plus the current/applied cursor.
  Derived validation, dimension metadata, and results are recomputed through
  the existing Matrix operation authority when restored and are never trusted
  as persisted output.
- `PersistentValueRecords` is the explicit Host-free boundary between
  `BasicSDocumentSnapshot` and a future file codec. The only persistent
  `std::any` payload currently reachable from the instance inventories is an
  `EditorState`; it is captured under an explicit tag. Empty is supported and
  every other runtime type fails closed with an owner-specific diagnostic.
  Data, Visual/Chart/Style/Animation/Function/Relation, Matrix Source,
  Matrix Operation, Composite, Transition/Mathematical Animation, Relation
  Sampling, graph connections, and Workflow presentation have versioned or
  explicit value records. Composite/Transition/Relation Sampling do not dump
  live instance objects or transient revision/dirty state.

## PR #97 Runtime Hotfix E: coherent native child layout commits

- The shared Win32 layout failure was downstream of layout calculation. The
  former `WindowLayoutTransaction` submitted placements while they were being
  calculated. If any `DeferWindowPos()` call failed, Windows invalidated that
  batch; only the current and subsequent controls were then moved directly,
  while the already-deferred prefix remained at its previous revision.
  `EndDeferWindowPos()` failure was also ignored. A single visible frame could
  therefore contain correct logical rectangles but a mixture of old and new
  native HWND geometry.
- `WindowLayoutTransaction` now stores one complete final-placement snapshot,
  coalesces repeated HWND entries with latest-placement-wins semantics, and
  attempts the native batch only at commit. Begin/Defer/End failure replays the
  entire snapshot with `SetWindowPos`; it never repairs only a suffix. Workflow,
  Matrix, Composite, and hosted Projection pages consume this authority. The
  Function/Animation projection page no longer owns a second raw-HDWP path.

## PR #97 Runtime Hotfix F: hosted projection background restoration

- Runtime correlation proved that Function child HWND rectangles, visibility,
  parents, and scroll projection were correct while old Preview pixels remained
  at vacated positions. The hosted projection root has no class brush or
  `WM_PAINT` authority; its existing `WM_ERASEBKGND` handler is therefore the
  sole background-restoration owner.
- Hotfix E correctly committed one complete final HWND placement snapshot with
  `SWP_NOREDRAW`, but the post-commit call used `RDW_NOERASE`, which prevented
  that owner from clearing old child regions. Page hide/show cleared the residue
  because it forced a complete presentation, confirming a presentation defect
  rather than another geometry defect.
- Hosted pages now compare the last presented child snapshot with the newly
  committed snapshot. Move damages old and new rectangles, hide damages old,
  show damages new, and first layout/client resize damages the client. The
  bounded union is submitted once with `RDW_INVALIDATE | RDW_ERASE |
  RDW_ALLCHILDREN`; unchanged geometry produces no parent redraw. Function
  Preview retains its buffered child rendering, and Node Library painting is
  unchanged.
- A Win32 regression test deliberately inserts an invalid HWND between two
  valid controls. It proves that the prefix and suffix both reach their final
  rectangles after fallback. Node Library rows remain parent-painted from one
  logical projection; the native scrollbar and any neighboring Workflow child
  controls participate in coherent layout commits. No polling, repaint timer,
  sleep, or coordinate compensation was added.
- Record restoration constructs a clean `WorkflowInstanceStore`; transition
  state is accepted only through the canonical validator and Matrix history
  is recomputed. The result remains a value snapshot and uses the existing
  transactional document replacement for the live commit.
- The `.bspj` file codec and Standalone New/Open/Save/Save As/dirty lifecycle
  are not yet implemented at this checkpoint. Do not serialize these records
  as raw object bytes or claim project persistence complete merely because the
  in-memory record round trip passes.

## PR #97-C persistence engine checkpoint

- `.bspj` schema v1 is implemented by the Host-free
  `Application::ProjectSerializer`. Its fixed magic/version envelope and all
  primitive scalars use explicit little-endian encoding; strings are bounded
  UTF-8, collections are bounded before allocation, floating values must be
  finite, and trailing bytes fail closed. The recursively grouped schema
  inventory and resource policy are documented in `docs/BSPJ_SCHEMA_V1.md`.
- The codec is field-by-field over `BasicSProjectRecord` and the Gate B value
  records. It covers the complete current `EditorState`, canonical imported
  data, X semantics, Function/Piecewise/Relation, custom animation curves,
  Mathematical Animation, semantic Matrix history, Workflow graph and
  presentation, Composite, Transition and Relation Sampling. It does not dump
  aggregates, private runtime objects, `std::any`, pointers, native windows,
  Host structures, playback clocks or render caches. Empty `0 x 0`
  `MatrixData` is accepted only as the existing missing Matrix operand value;
  non-empty matrices retain normal validity and size checks.
- Decode is transactional: bytes first produce local persistent records, then
  a local `BasicSDocumentSnapshot`, then a complete
  `BuildWorkflowDocumentReplacement` validation. The caller's snapshot is
  replaced only after all stages succeed. Unsupported editor payloads remain
  an owner-identified hard failure at capture.
- Save encodes fully before touching the target, writes and flushes a unique
  sibling temporary, preserves an existing target as a sibling backup during
  replacement, and restores that backup on replacement failure. Relative
  image references are preserved/preferred; absolute references remain the
  schema-v1 fallback and assets are not embedded.
- `ProjectSerializerTests` verifies deterministic bytes, Unicode and broad
  EditorState coverage, all current Workflow instance categories, canonical
  imported-data independence, clean-runtime transactional restore/recapture,
  wrong magic/version, truncation, excessive strings/collections, invalid
  enum/NaN, invalid graph references, unsupported `std::any`, safe failed
  replacement and successful file round-trip. New/Open/Save/Save As commands,
  dirty indicators and unsaved-change lifecycle remain explicitly deferred to
  PR #97-D/E.

## PR #97-D/E — Standalone document lifecycle

- `Application::DocumentSession` is the sole owner of project path, Untitled
  identity, and dirty metadata. It owns no `EditorState`, Workflow model, or
  persistence snapshot.
- BasicS.exe document commands use the canonical pipeline
  `EditorStateSession + WorkflowDocumentController -> BasicSDocumentSnapshot
  -> ProjectSerializer -> .bspj`. Open restores through
  `RestoreBasicSDocumentTransactional`; no live semantic authority is mutated
  before decode/validation succeeds.
- Dirty is an explicit successful-canonical-mutation notification. Candidate
  Preview, playback, scrolling, navigation, and paint do not set it. Main
  Inspector Apply/import and Workflow projection, graph, node-presentation,
  Matrix, and Composite commits all converge on the same document session.
- Save/Save As use the serializer's sibling-temp replacement. Failed/cancelled
  saves retain path and dirty state. New/Open/WM_CLOSE share one localized
  Save / Don't Save / Cancel policy.
- External background image paths inside the project tree are stored relative
  to the `.bspj` directory; Open resolves them to runtime absolute paths.
  Assets are referenced only—never embedded or copied. Imported numeric data
  remains canonical in the project and does not reconnect its source file.

## PR #98: explicit-time visual-output presentation

- `Workflow::ResolvedVisualPresentation` is the host-independent derived-frame
  authority for Transition output. It resolves the active temporal segment,
  universal/cross-visual geometry, mathematical geometry, Function morph
  expression, and the existing `EvaluateAnalysis` tangent/integral result from
  one caller-supplied `TemporalEvaluationContext`. It owns no canonical state
  and never commits preview time into Workflow or Editor state.
- Both the hosted UI path and `Application::WorkflowProjectionController`
  consume that resolver. Platform adapters retain only base-state acquisition
  and drawing. `FunctionAnalysisRenderer` executes the shared evaluated
  tangent/point/integral instructions through the existing Chart renderer;
  it does not reimplement Function evaluation.
- Standalone visual output uses one premultiplied-alpha `RgbaSurface` contract.
  Chart, Generated mathematical/cross-visual output, and recursively evaluated
  Composite children share the same explicit time. Composite preserves stable
  z-order, placement, clipping, layer opacity and transparent intermediates;
  Composite-to-Composite remains fail-closed under the current graph contract.
- Standalone Preview and visual-output PNG export both call the same
  `RenderPreviewSurface`/`RenderWorkflowFrame` path with a captured explicit
  time. Export does not advance playback, mutate canonical state, or reuse
  stale Preview pixels. Workflow-canvas PNG/SVG remains a separate feature.

## PR #100 Gate C2/G: transient multi-series presentation

- `TypedDataset + DatasetChartMapping -> ResolvedChartPresentation` is the
  single derived multi-series boundary. It preserves resource/column/row and
  category identities, declared ordinal order, explicit missing observations,
  Group/Series partitions, units and display names. It is rebuilt
  deterministically and is neither canonical nor persisted.
- Standalone Workflow Preview and explicit-time PNG output pass that transient
  presentation to the shared `EditorStateChartBuilder`. `MultiSeriesChart`
  renders Bar, Line and Scatter through the existing `ChartRenderer`, keeping
  independent series topology and one synchronized animation progress.
  Mean and Scatter regression are explicitly per-series; overlays without a
  defined multi-series scope fail closed instead of silently pooling values.
- Cartesian auto titles derive from Dataset/mapping metadata when the existing
  persisted title is enabled and empty. Non-empty text remains the user Custom
  override and disabled remains Hidden. Shared-axis units are emitted only
  when every series has the same unit. Category labels and legend entries use
  the same resolved identities/display names.
- Legend Auto / Custom / Hidden is consumer-owned mapping state, not a second
  presentation authority. Custom names are keyed by stable value-column ID;
  partition suffixes still come from canonical category identity. `.bspj`
  schema v4 persists this policy and its overrides, while v1-v3 continue to
  decode with Auto legend defaults and compatibility export fails explicitly
  when an older schema cannot represent non-default legend semantics.
- AviUtl Formal multi-series transport remains an explicit architecture
  boundary: the current Host contract carries the legacy bounded flat
  `EditorState.data`/X arrays and cannot preserve variable series identity,
  missing-observation state, category identity or unit metadata. That path
  rejects unsupported multi-value mappings rather than flattening them. A
  bounded, versioned Host transport is required before Formal parity can be
  claimed; no UI-process memory or duplicate canonical Dataset is used as a
  workaround.

## PR #100 Gate D/E: parallel views and projection-page disclosure

- Parallel Dataset views remain a pure layer over
  `ResolvedChartPresentation`. Combined and Comparison retain the resolved
  deterministic series order; Tabbed selects exactly one stable series
  identity and fails closed if that identity is stale. The selector never
  mutates Dataset values, mapping semantics, animation time, or canonical
  Workflow resource state. Presentation mode and stable Tabbed selection are
  consumer-owned `DatasetChartMapping` fields, participate in the existing
  Workflow history, and persist in `.bspj` schema v5. Schemas v1-v4 remain
  readable with Combined/default presentation settings; compatibility export
  rejects v5-only state instead of losing it.
- The initial comparison integration reuses the existing multi-series chart:
  Bar is grouped and Line/Scatter are overlaid by the shared renderer. It does
  not pool statistical populations, normalize units, aggregate duplicate
  categories, or invent cross-Dataset identity. Multi-Dataset binding and
  Small Multiples remain outside this slice.
- Chart projection sections use session-local
  `ProjectionSectionVisibility`. Section toggles only change HWND visibility
  and the final batched layout snapshot; controls and unapplied candidate
  values stay alive, and no Preview/Apply/canonical mutation is issued.
  Visibility is retained per Workflow node/page for the active application
  session and is deliberately absent from project persistence/history.
- Standalone Workflow ImportData now returns both the established legacy X/Y
  view and one canonical rectangular `TypedDataset`. All physical numeric
  columns, stable row/column identity, metadata, and cardinality are retained.
  Existing Dataset Data nodes are replaced transactionally; importing from a
  legacy Series node creates a new adjacent Dataset node rather than changing
  an existing node's typed port/evaluator contract in place.

## PR #100 Gate F/H: histogram, bar layout, and temporal semantics

- Histogram is a pure derived `ResolvedChartPresentation` transform. It never
  rewrites the canonical Dataset. Explicit bins use `[left,right)` with the
  final bin closed; automatic bins are deterministic and constant-valued data
  receives a finite symmetric range. Missing/non-finite observations are not
  counted. Frequency, relative frequency, and density are distinct; density
  divides by both finite observation count and each bin width, so unequal bins
  integrate correctly. Source row identities are retained per bin.
- Multi-series Bar reuses `MultiSeriesChart`. Grouped preserves one slot per
  series; Stacked maintains independent positive and negative accumulators and
  derives the numeric Y extent from category totals. Missing observations do
  not create a segment, while explicit zero remains a zero-height observation.
  Animation changes segment endpoints without changing category/series order.
- Histogram/bar settings, bin count, and optional bin edges are consumer-owned
  mapping state in `.bspj` schema v5 and the existing Undo/Redo authority.
  Invalid edges, counts, enum values, or Histogram+Stacked combinations fail
  validation. The legacy AviUtl flat Dataset adapter explicitly rejects these
  v5 presentation settings rather than silently flattening them.
- Dataset time and animation time are separate authorities. A temporal column
  can only bind the typed Time role; it cannot masquerade as numeric X.
  Because a temporal-axis projection is not yet implemented, a non-empty Time
  mapping fails with `UnsupportedTemporalMapping`. Explicit playback time only
  updates a detached `EditorState` render frame and never mutates Dataset
  values, row provenance, temporal metadata, or the persisted mapping. Preview
  and PNG export both call the same explicit-time frame evaluation path.

## PR #100 follow-up: direct Standalone Dataset chart document

- The legacy Main Editor remains a supported single-series `EditorState`
  surface, while complete CSV/TSV import can now create an optional canonical
  Standalone Dataset chart document: `TypedDataset + DatasetChartMapping`.
  The derived `ResolvedChartPresentation` is shared by live Preview and PNG
  export; no Dataset values or renderer semantics are duplicated.
- Dataset chart settings expose human-readable X/Y and multi-select value
  columns while storing stable column IDs. Combined/Tabbed/Comparison,
  Grouped/Stacked Bar, Histogram, and semantic legend policy are candidate
  edits. They update Preview immediately but enter canonical state only with
  the Main Editor Apply transaction.
- `EditorStateSession::CommitDocument()` validates and commits `EditorState`
  and the optional Dataset chart atomically. Its document history restores the
  pair together, invalidates Redo after a branch, and is reset by New/Open so
  Undo cannot cross document identity.
- `.bspj` schema v6 appends the optional direct Standalone Dataset chart.
  Schemas v1-v5 remain readable with that field absent; compatibility export
  to an older schema rejects v6-only state rather than discarding it.
- Main Editor and Workflow Data pages use the same read-only Dataset inspection
  formatter. Missing/undefined/non-finite cells remain visibly distinct from
  numeric zero, and inspection never becomes a second editable Dataset model.
- Multi-series legend text uses measured layout outside the plot and derives
  automatic contrast from the chart background. A Custom legend/axis-label
  color reuses the existing `axisLabelColor` authority.

## PR #100: typed Data View tabs and explicit-time transitions

- Series Tabs select an existing stable series identity. Data View Tabs first
  partition the canonical `TypedDataset` by a typed dimension key, retain the
  original row identities and observation order, and only then apply the
  chart-specific `DatasetChartMapping`. Repeated X/dimension observations are
  not globally rejected or aggregated; unsupported endpoint mappings fail
  closed after partition resolution.
- Tab configuration is consumer-owned mapping state. Stable selected view
  identity, ordering, missing-key policy, transition effect, duration and
  easing participate in the existing candidate/Apply and Workflow history
  boundaries. `.bspj` schema v7 persists these fields; v1-v6 decode with
  Series/default transition semantics, and compatibility export rejects v7
  state instead of silently dropping it.
- None, Crossfade, Slide and Reveal use one deterministic RGBA-surface
  evaluator driven by explicit elapsed time. Main Editor Preview, hosted
  Workflow Preview and PNG frame rendering share that evaluator. UI timers
  only request presentation; they do not mutate canonical state, and idle
  views stop requesting frames. Rapid selection keeps at most the latest
  queued destination so obsolete intermediate frames do not accumulate.

### Manual Runtime GUI hotfix

- Histogram materialization now occurs from the selected partition's primary
  Y/value observations before ordinary X/category alignment. Repeated numeric
  X values retain distinct stable row identities, while categorical duplicate
  observations still require an explicit aggregation policy. Additional value
  selections never get silently pooled into the primary histogram.
- Hosted Preview render failures paint their diagnostic in the Preview surface
  instead of presenting an unexplained blank panel. Candidate dimension or
  missing-key changes discard stale active partition identity and resolve a
  valid first partition without mutating the canonical Dataset.
- Expanding a Workflow projection section reruns contextual chart-type
  visibility and then applies collapse masking; it no longer unconditionally
  shows every HWND owned by that section. Combined/Comparison preserve tab
  configuration but deactivate tab-only controls, while Tabbed re-enables the
  shared Series/Data View and transition controls.
- The Standalone Dataset Chart Settings dialog uses the application language
  authority for its title, labels, enum display names, buttons, validation and
  status messages. Stable enum values, column IDs and serializer keys remain
  language-neutral.
# PR #101 statistical computation and data operations foundation

- `DataModel::TypedDataset` remains the only observation authority.
  `DatasetStatistics` is a host-neutral derived computation service: stable
  descriptive statistics (compensated sum + Welford variance, explicit
  population/sample results, type-7 quantiles), typed row filtering,
  deterministic typed grouping/explicit aggregation, and bounded arithmetic
  derived columns.
- Missing/non-finite observations are never converted to zero. Exclude and
  fail policies are explicit; sample variance/SD are unavailable for `n < 2`;
  division by zero produces an invalid/undefined derived cell rather than a
  valid infinity.
- Filter/group/derived specifications are provenance only. Derived values live
  in the canonical Dataset, preserve stable row IDs, append stable Column IDs,
  and retain source lineage. Unknown original cardinality stays unknown.
- Standalone exposes `Data operations & statistics...` on Analysis. The modal
  is candidate-only; the existing main Apply transaction commits Dataset,
  mapping and provenance atomically. Workflow typed Data pages expose the same
  shared service through the hosted mutation/history boundary.
- `.bspj` schema v8 appends the analysis specifications for Standalone and
  Workflow Dataset resources. v1-v7 remain readable; compatibility writers
  reject analysis-bearing documents rather than dropping provenance.
- PR #101 UI refinement keeps the same modal candidate authority but presents
  it through four native tabs: Statistics, Filtering, Grouping/Aggregation and
  Derived Columns. Tab selection is presentation-only. Statistics/grouped and
  before/after results use structured list views; raw diagnostics are opt-in.
  Derived operations remain ordered and can be added/removed by replaying the
  existing specifications from the original Dataset candidate. `Use Candidate`
  still returns only to the Main Editor candidate; Main Apply remains the sole
  canonical document/history commit.
- PR #101 UI Runtime Hotfix B: this target is not globally guaranteed to map
  generic common-control macros to Unicode. Native tab items therefore use
  `TCITEMW` with explicit `TCM_INSERTITEMW`. Dialog row layout also distinguishes
  ComboBox popup capacity from the closed-row height of single-line EDIT HWNDs;
  applying ComboBox height to EDIT controls caused the Derived page overlap.

# PR #102 analysis-to-visualization integration

- Chart consumers now persist an explicit analysis source in
  `DatasetChartMapping`: Original, Derived, Filtered, or Grouped/Aggregated.
  `ResolvedAnalysisData` is the single host-neutral transient resolver.  It
  replays ordered derived operations, applies filtering, then performs an
  explicit aggregation; it never becomes a second Dataset authority.
- Main Editor and hosted Workflow mapping controls expose the same source
  choice and rebuild human-readable column choices from that selected result.
  Stable Column IDs remain canonical.  An unavailable result or incompatible
  stable selection fails closed instead of falling back to unrelated columns.
- Dataset-to-Chart connections retain only the canonical resource identity.
  This gives runtime evaluators access to the resource-owned analysis specs
  without copying the Dataset and preserves the PR #99 stable-store lifetime
  boundary across snapshots and Undo/Redo.
- Grouped output carries explicit many-source row provenance.  The aggregate
  value column has a deterministic ID, meaningful aggregation/display name,
  and preserves the source unit.  Original, missing and zero observations
  remain distinguishable.
- Shared Main Preview, Workflow Preview and explicit-time frame/export paths
  resolve the same transient presentation before entering existing renderers.
  Unsupported combinations remain explicit failures; canonical data and
  candidate/Apply semantics are unchanged.
- `.bspj` schema v9 persists only the source selector.  Schemas v1-v8 remain
  readable, schema-v8 derived mappings are migrated when unambiguous, and
  compatibility export rejects non-Original source semantics rather than
  discarding them.

# PR #103 data-pipeline and chart-configuration UX

- Dataset Chart Settings remains a candidate-only view over the existing
  `EditorStateSession::DatasetChartState`. Four native tabs organize Mapping,
  Series, Data Views and chart-specific options; tab selection is strictly
  presentation state and never becomes a second mapping authority.
- ComboBox popup capacity and single-line EDIT geometry are separate layout
  concepts. Duration and bin-count EDIT controls occupy one row, while native
  ComboBoxes retain a bounded multi-row popup. The DPI-scaled resizable layout
  and dark `EDIT`/`LISTBOX` brushes eliminate the former overlapping white
  control islands.
- The Mapping page derives its pipeline summary and bounded structured table
  from `ResolvedAnalysisData`. It reports the selected source, only active
  analysis stages, result dimensions, stable X/Y mapping and diagnostics.
  Switching sources or returning from Data Operations refreshes that derived
  view without silently replacing unavailable stable Column IDs.
- `Edit Data Operations...` opens the existing candidate editor. Returning
  from it updates only the enclosing dialog candidate; OK returns that
  candidate to Main Editor Preview, and Main Apply remains the sole canonical
  document/history commit. Workflow continues to consume the same resolver,
  resource provenance and stable identities rather than a Workflow-specific
  analysis implementation.
- Mapping/presentation hotfix: `ResolvedChartPresentation` never implicitly
  selects every numeric column; its series authority is exactly Primary Y
  followed by explicit Additional Value IDs. The shared Main/Workflow choice
  builder now offers only numeric measures and excludes both numeric X and
  categorical/ordinal X plus Primary Y. Pre-existing conflicting selections
  remain visible for correction, while shared mapping validation fails closed
  if an X/category dimension is also selected as a Y/value series. This keeps
  Year-like dimensions out of ordinary Bar/Line value series without silently
  rewriting candidate or canonical state.

# PR #104 data-pipeline and semantic-mapping workspace

- The apparent one-character Dataset preview (`Y`, `P`, `2`) was not data
  corruption. `StandaloneDatasetChartDialog` supplied `LVCOLUMNW`/`LVITEMW`
  to charset-dependent ListView macros in a non-UNICODE target. The preview
  now sends explicit `LVM_INSERTCOLUMNW`/`LVM_INSERTITEMW` messages, measures
  Unicode headers and bounded cell content, applies DPI-aware min/max widths,
  and relies on report-view horizontal scrolling for wide data.
- `DatasetChartMappingValidation` retains structured invalid-selection context:
  stable Column ID, display name, incompatible chart roles and a resolution
  hint. Persisted invalid selections remain visible and fail closed; neither
  the validator nor the UI silently repairs canonical mapping state.
- `InspectDatasetPipeline` is a host-neutral derived view over the canonical
  TypedDataset, ordered operation/filter/grouping specifications and consumer
  mapping. It uses `ResolveAnalysisData` plus the shared chart resolver,
  exposes Original/Derived/Filtered/Grouped/Chart-Mapping status and exact
  dimensions, and copies only bounded preview rows/columns. It is transient,
  unpersisted and never becomes a Dataset, mapping or renderer authority.
- Physical storage type, analysis role and chart-mapping role are separate in
  the semantic column view. Stable IDs, row identities and cell status remain
  intact through inspection; aggregate provenance continues to come from the
  existing shared resolver.
- Standalone Dataset Chart Settings keeps its four focused tabs and links to a
  dedicated, resizable dark-theme Data Pipeline Inspector. The inspector can
  invoke the existing Data Operations editor, but all changes remain in the
  same outer candidate and Main Apply remains the canonical document/history
  transaction. No `.bspj` schema change is required.
- Standalone Workflow Chart projection consumes the same Core inspection and
  exposes the selected stage chain beside its mapping status. The bounded
  preview retains stable result-row identity plus shared aggregate source-row
  provenance; no Workflow-specific pipeline or semantic-role engine exists.

## PR #104 mapping-state consistency hotfix

- Dataset-column ComboBoxes bind each visible row to a non-zero item-data
  token that resolves through one dialog-local table of stable Column IDs.
  Display text and dataset position are presentation details only. The prior
  implementation stored item data `0` for every X/Y/Dimension entry, so a
  visible Product_B selection was read back as the first column (Year).
- Rebuilding Original/Derived/Filtered/Grouped choices rebinds controls by
  stable ID. Unavailable persisted X/Y/Dimension and Additional Value IDs stay
  visible as unavailable repair choices; they are not silently substituted or
  discarded.
- `ReadCandidate` first publishes the coherent dialog-local draft consumed by
  validation, pipeline summary and the inspector. Only a fully valid draft can
  leave the modal dialog through OK; Main Apply remains the sole canonical
  commit/history boundary. While the local draft is invalid, Main Preview
  explicitly remains on the last accepted valid Main candidate/state.
- Resolved presentation continues to use the shared mapping authority. For
  Year X, Product_B primary Y and Product_A/Product_C additional values, the
  deterministic series order is Product_B, Product_A, Product_C; Year remains
  an axis dimension and is never an implicit value series.

# PR #105 interactive data-pipeline and analysis utilities

- `DatasetPipelineWorkspace` is a host-neutral derived service over the one
  canonical `TypedDataset`, ordered analysis specifications and
  `DatasetChartMapping`. It resolves an explicitly selected stage through
  `ResolvedAnalysisData`; it does not persist, cache or own another Dataset.
- Stage comparison aligns ordinary rows by stable Row ID and columns by stable
  Column ID. Aggregate comparisons use group identity and expose bounded
  source-row provenance. Aggregate-to-observation comparisons explicitly
  reject fabricated one-to-one deltas; numeric deltas require finite values
  and compatible units.
- Analysis Operations is a read-only projection of the current specification
  order, dependencies, activity and validation. It is not Undo/Redo history.
  Existing Filter/Grouping/Derived/Mapping editors remain the only editing
  controls. Updating a derived operation preserves its stable operation and
  output-column identities, then rebuilds the ordered candidate pipeline.
- The Data Pipeline Inspector owns only a dialog-local candidate. Typed stage
  navigation opens the existing editor on the corresponding page; Cancel is
  non-mutating, accepted nested edits update the outer candidate, and Main
  Apply remains the canonical document/history commit.
- CSV/TSV export serializes the explicitly selected valid candidate stage as
  deterministic UTF-8 without BOM by default, using CRLF and classic-locale
  `max_digits10` numeric formatting. CSV quoting covers delimiters, quotes and
  embedded newlines. Empty text is quoted; missing, undefined and absent use
  distinct documented sentinels (`<missing>`, `<undefined>`, `<absent>`).
  Export uses a sibling temporary plus recoverable replacement and never
  commits state or creates a history entry. Plain delimited output remains a
  semantic interchange representation, not a lossless TypedDataset format.
- Workflow retains the same resource identities, analysis resolver and chart
  presentation semantics. The full interactive pipeline workspace is a Main
  Standalone UI surface; no Workflow-specific statistics/export engine or
  `.bspj` schema change was introduced.
# PR #106 Chart Styling and Area presentation

- `EditorState` remains the single persisted Standalone chart-style authority.
  The historical shared axis style remains the fallback; optional X-axis,
  Y-axis, and tick overrides add independent color/width/opacity without
  changing Dataset or statistical state.
- The normal Standalone Style dialog owns a local candidate, previews valid
  edits, restores its opening candidate on Cancel, and exposes Default, Light,
  Dark, and Publication presentation-only presets. Cartesian-only and
  Area-only controls are filtered by chart capability.
- `Area` (append-only ChartType 7) and `StackedArea` (8) reuse
  `ResolvedChartPresentation` and `MultiSeriesChart`. Missing/non-finite
  observations break a region. Stacked Area reuses deterministic aligned
  categories and separate positive/negative cumulative baselines; it never
  treats missing observations as zero.
- `.bspj` schema v10 appends the axis/tick override and Area appearance fields.
  v1-v9 remain readable; compatibility export rejects v10-only presentation
  instead of silently discarding it. This guard covers the Standalone chart
  and every persisted Workflow Data/Visual `EditorState` snapshot, not only
  the compact canonical Workflow chart descriptor.
- AviUtl2 Host `FILTER_ITEM` transport and chart SVG export do not yet expose
  the new Area chart types. Standalone Main/Workflow preview and explicit-time
  PNG use the shared chart builder; unsupported Host/SVG paths remain
  fail-closed rather than substituting another chart.
# PR #107 exploratory analysis and Dashboard foundation (2026-10-17)

- `ExploratoryStatistics` is the host-neutral statistical boundary for
  Dataset KDE, pairwise-complete Pearson correlation/matrices, Violin
  quantiles, regression diagnostics, and explicit/summary intervals. KDE
  reuses `DistributionFit`; regression reuses `CalculateLinearRegression`.
- `ExploratoryChart` derives Violin, fixed-scale correlation-matrix, Residual,
  and explicit Error Bar presentations from `ResolvedChartPresentation` and
  draws through the existing `Chart`/`ChartRenderer` pipeline.
- Dashboard cards contain only stable card identity, per-card mapping/style,
  slot and visibility. All cards share the canonical Standalone
  `TypedDataset`; no card owns observations or derived statistical results.
- `RenderDashboardFrame` is the one explicit-time composition path used by
  Standalone Preview and PNG export. Fixed layouts are deterministic and
  composited with the existing premultiplied-alpha `RgbaSurface` contract.
- Dashboard participates in `EditorStateSession` Candidate/Apply and the same
  Undo/Redo history. BSPJ schema v11 appends optional Dashboard state and
  rejects lossy v1-v10 compatibility export.
- PR #107 exploratory charts and Dashboard are supported by Standalone Main,
  hosted Workflow Preview, and explicit-time PNG through `BasicSCore`. The
  bounded AviUtl2 Formal transport still has no canonical `TypedDataset` or
  Dashboard payload; those paths remain fail-closed rather than flattening or
  silently substituting legacy single-series state.

# PR #108 animation refinement and deterministic media export (2026-10-18)

- `Animation::RenderState` remains the chart animation authority. Optional
  bounded stagger parameters derive stable per-item local progress from the
  explicit global progress; zero preserves the pre-PR #108 sequential
  schedule. Violin groups, correlation cells, Bar/Scatter items and Dashboard
  cards consume stable source/layout ordering rather than container iteration.
- Arbitrary-angle Reveal is a resolution-independent half-plane mask over the
  existing rendered frame. Public angles use 0=right, 90=up, 180=left and
  270=down; screen-Y conversion occurs only at the mask boundary. No second
  chart renderer or geometry authority was introduced.
- Bounded Morph interpolation accepts only Bar, Line and Area with complete,
  unique stable identities and compatible topology. Ambiguous or unsupported
  inputs fail explicitly; this is not a universal chart-to-chart morph engine.
- Standalone angle and stagger edits are candidate-only until Apply. The angle
  dial and draggable numeric edits share the same candidate fields; Alt-drag
  adjusts values, Shift provides fine numeric adjustment / 45-degree dial
  snapping, Ctrl provides numeric / 15-degree snapping, and middle click
  resets a numeric value.
- `AnimationFrameExport` is the single streaming explicit-time frame source
  for PNG sequences, WIC animated GIF and external FFmpeg H.264. It validates
  dimensions/FPS/duration/frame count, includes exact start/end frames,
  supports cancellation and bounded memory, and cleans partial output.
  FFmpeg remains an application-only external dependency selected explicitly
  by the user; it is neither downloaded nor linked into `BasicSCore`.
- Dashboard export reuses `RenderDashboardFrame` with one explicit clock and
  optional stable-card stagger. BSPJ schema v12 persists mask/stagger settings;
  v1-v11 remain readable and compatibility export rejects lossy v12 state.
- AviUtl2 Formal TypedDataset/Dashboard transport remains unsupported and
  fail-closed. PR #108 does not add a Host transport protocol.

## PR #108 Runtime Hotfix: DataGeometry wipe and popup angle editor

- Chart-entry directional wipe is explicitly `AnimationScope::DataGeometry`.
  The shared renderer evaluates a deterministic 0% static frame and 100%
  complete frame, then selects between them at the arbitrary-angle frontier.
  Background, axes, grid, tick/title text, legends, and unchanged annotations
  stay visible; final-surface clearing is reserved for `WholeVisual` effects.
- Main Preview, Workflow frames, Dashboard card rendering, and explicit-time
  media export use `ComposeDirectionalDataReveal`. Exact 0%/100% endpoints
  and premultiplied RGBA are preserved.
- The Inspector contains a compact angle value, display-only direction
  indicator, and launcher. `ShowAngleEditor` owns transient interaction:
  drag/numeric/snap updates the existing candidate preview, OK accepts into
  that candidate, and Cancel/Escape/close restores the opening candidate.
  Canonical state changes only through the existing Apply transaction.
# PR #109 chart presentation boundary

- Chart Gallery metadata and compatibility inspection are Core services;
  browsing is noncommittal and Main/Dashboard confirmation writes the existing
  chart candidate only.
- Advanced presentation is `EditorState` v13 state.  Series customization is
  keyed by `ResolvedChartPresentation::stableSeriesIdentity`; the resolved
  presentation remains transient and is never another Dataset authority.
- Chart title/subtitle layout is shared by the existing `Chart` renderer, while
  multi-series legend placement and per-series visual styling remain within
  `MultiSeriesChart`.
- Box Plot whisker multiplier feeds the existing Tukey calculation and is
  independent from box visual styling.
- FFmpeg executable configuration is application preference state under the
  per-user LocalAppData directory, not portable `.bspj` state.

## PR #109 UI refinement

- Chart Gallery presentation is a responsive, DPI-scaled card grid with a
  horizontally navigable category tab strip, vertical viewport scrolling and
  a separate hierarchical details panel. `ChartGallery::Descriptor` and the
  existing compatibility inspector remain the only chart metadata and
  validation authorities.
- Thumbnail classification is a lightweight presentation mapping over the
  existing chart/configuration identity; it performs no Dataset computation
  and creates no additional `ChartType` values.
- Presentation editing is split into Titles/Legend, Series Styling and
  Layout/Theme pages. Page switching is presentation-only; all controls still
  edit one transient candidate and canonical commit remains Main Apply.
- Numeric compaction (`20.000000` -> `20`, `1.500000` -> `1.5`) is display-only
  and does not change `EditorState`, statistics or BSPJ v13 precision.
# PR #109 UI Polish Hotfix B: Chart Gallery presentation contract

- Chart Gallery category navigation is a Gallery-owned dark, DPI-aware chip
  surface.  It filters the existing `ChartGallery` descriptors and never owns
  chart identity or compatibility semantics.
- The details surface measures wrapped text with the active Win32 fonts and
  lays out only non-empty sections.  Its scrollbar represents measured content
  height; optional statistics/limitations do not reserve blank cards.
- Gallery body layout is derived once from available client geometry: a
  readable approximately 62/38 grid/details split at desktop widths and a
  bounded vertical stack before either column becomes unreadable.
- Card selection remains transient.  Confirm returns the existing stable
  chart/configuration identity; Cancel performs no candidate or canonical
  mutation.  No persistence schema or renderer authority changed.
# PR #110 Statistical Inference Foundation

- `StatisticalInference` is the host-neutral numerical authority for Normal,
  Student t, chi-square and F PDF/CDF/SF/quantiles, mean/proportion confidence
  intervals, and one-sample/Welch/paired t-tests. Results use typed numeric
  `StatisticalResult`; localized strings are presentation-only.
- Paired inference aligns by stable Dataset row identity and excludes an
  incomplete pair as one unit. Degenerate zero-standard-error samples are
  explicit and never reported as misleading infinite t statistics.
- Standalone Main Analysis exposes a read-only inference session over the
  current Dataset candidate and selected analysis stage. Running a report does
  not commit canonical state or create Undo history. Inference settings/results
  are therefore intentionally not part of `.bspj` v13.
- Confidence intervals have a transient three-series adapter for the existing
  Error Bar presentation; no Dashboard card schema or renderer was duplicated.
- Chart Gallery cards now have one content-to-viewport transform (one scroll
  offset plus a fixed viewport inset), consistent hit testing, scroll extent,
  and clipping. Dashboard popup labels use a complete runtime-selected English
  or Traditional Chinese label table without changing command IDs.

## PR #110 Runtime Hotfix: complete Dataset import and ownership

- Delimited import has one mixed-type `TypedDataset` construction boundary.
  It deterministically distinguishes numeric, categorical and textual columns;
  preserves leading-zero identifiers; and represents empty/`NA`/`NULL` cells
  as missing rather than zero. Invalid forced numeric conversions and ragged
  records fail with source row/column diagnostics.
- Complete Dataset validity is independent from legacy X/Y chart import. The
  import preview exposes the parsed table, inferred physical types, cardinality
  and missing counts. Main import commits to
  `EditorStateSession::DatasetChartState`; it never creates a Workflow node.
- Workflow import has explicit New and Replace destinations. New creates an
  independent Data resource. Replace is transactional and retains NodeId and
  ResourceId only when stable column IDs and physical types are compatible;
  the existing Workflow history transaction remains the sole Undo/Redo owner.
- Main candidate state and Workflow resources are separate canonical dataset
  owners by design. `ResolvedAnalysisData`, chart presentations and runtime
  values are derived consumers; none is a fallback dataset authority.
- A future multi-dataset Main Editor should introduce a document-owned registry
  keyed by stable DatasetId. Charts, analyses, dashboard cards and Workflow Data
  nodes should hold explicit references, with transactional edits, dependency
  checks on deletion and a versioned migration from the existing embedded Main
  and Workflow datasets. This registry/editor is deferred to PR #111.

## PR #111-A: live document transaction foundation

- `LiveDocumentController` coordinates the existing `EditorStateSession` and
  `WorkflowDocumentController` by reference. It does not own EditorState,
  TypedDataset, Workflow resources, Dashboard state, or a duplicate snapshot.
- Cross-domain transaction state is bounded to `Begin -> Prepare -> Validate ->
  Commit` or `Cancel`. Prepare works on a detached `BasicSDocumentSnapshot`;
  failed preparation resets that private candidate and no validation callback
  can mutate live state. Nested transactions are rejected.
- Commit reuses complete document validation and transactional restore. Workflow
  restore is in-place after validation, preserving the stable live
  `WorkflowCanvasModel` address required by evaluator/editor bindings. Main
  replacement is the final non-fallible step, so a failed restore cannot expose
  a half-restored document.
- Document revision changes only after a successful transaction/restore or an
  explicit notification that an existing local authority committed a mutation.
  `TransientEpoch` changes after restore so presentation owners can discard
  candidate/preview state. `DocumentSession` remains the dirty/path authority.
- Main and Workflow local histories remain their established authorities. This
  foundation intentionally adds no third Undo stack. Cross-domain Undo/Redo is
  conditional until the Workflow history participant can be reset/captured by
  the document coordinator as one boundary; sequential pushes are forbidden.
- PR #111-B may attach the future sole-owner DatasetRegistry to the live
  document controller. Consumers must resolve stable DatasetId values on demand;
  no registry mirror of `DatasetChartState::dataset` or
  `DataResourceState::dataset` is permitted during migration.
- STOP if registry migration would expose both by-value payload and registry
  payload as writable authorities, invalidate the live Workflow model address,
  or persist references before v13 migration has been transactionally validated.
## PR #111-B0 — Unified document history (2026-10-21)

- `LiveDocumentController` is the Standalone document-history coordinator. It
  stores only the bounded global logical order and branch-unique document state
  tokens; ordinary Main and Workflow snapshots remain in their existing local
  participant histories.
- `EditorStateSession` and `WorkflowPresentationHistory` publish typed
  Commit/Undo/Redo/Reset events with before/after state identities.
- `WorkflowDocumentController` owns the Standalone Workflow history. The
  Workflow window consumes that injected participant and delegates Undo/Redo
  to the document coordinator. Plugin-only Workflow windows still create and
  use their original local-history fallback.
- Cross-domain commits validate both domains before mutation, preserve the live
  `WorkflowCanvasModel` address, add coordinated checkpoints to both
  participants, and create exactly one global logical history entry.
- Savepoints use branch-unique document state tokens. `DocumentSession` remains
  the only public dirty/path lifecycle authority; Undo back to the saved token
  is clean and a new branch cannot alias an old savepoint by history depth.
- Main/Workflow candidate state is refreshed after coordinated restoration.
  Native Edit/RichEdit Ctrl+Z/Ctrl+Y routing remains outside document history.
- No DatasetRegistry, DatasetId migration, or `.bspj` schema change belongs to
  this prerequisite.
# PR #111 integrated multi-Dataset authority (2026-10-22)

- `Application::DatasetRegistry` is the document-owned canonical authority for
  typed Dataset payloads. Consumers retain stable `DatasetId` bindings; active
  Dataset selection is presentation context and does not silently rebind them.
- Main Chart/Analysis, Statistical Inference, Dashboard cards and Workflow
  resources share the registry. Workflow evaluators resolve registered payloads
  through the stable `WorkflowInstanceStore` resolver; snapshot restore retains
  the live store/model addresses established by PR #99.
- Dataset registry/bindings now participate in the PR #111-B0 coordinated
  checkpoint. Candidate validation completes before either Main or Workflow
  authority is committed; Undo/Redo restores both domains together.
- `.bspj` v14 persists ordered Dataset records and explicit consumer bindings.
  v13 migration is deterministic by legacy location and never content-dedups.
- Dataset Manager edits a private registry draft. The independent owner-data
  table editor keeps cell edits local, validates physical types/missing values,
  uses optimistic record revisions and applies once through the document
  transaction. Invalid or stale drafts do not mutate canonical data.
- Statistical Inference remains a derived consumer of the existing numerical
  algorithms. Its Standalone dialog exposes explicit Dataset, source stage and
  variable selection with method-specific controls and bilingual reporting.
# PR #112 Gallery / Multi-Dataset / Dashboard checkpoint

- Gallery thumbnails own an independent clipped GDI state. Thumbnail bounds
  are inset first and their geometry is then recomputed; card text and preview
  cannot paint outside the card. Gallery card height is DPI-scaled and reserves
  two category-description lines.
- `ResolveMultiDatasetPresentation()` remains the central capability and
  validation boundary for independent `DatasetId` sources. The transient
  render plan selects combined, faceted, or concentric adapters. It preserves
  per-source Scatter X/Y pairing, independent polar denominators, explicit
  common Histogram bins, missing observations, source identity, and stable
  category IDs; it never writes a derived presentation back to a Dataset.
- Dashboard `CardId` is stable and independent from grid placement. Presets use
  row/column spans, while each card retains its Dataset binding, mapping, style
  and optional explicit multi-Dataset source selection. Candidate bindings and
  card state commit together through the existing document transaction/history.
- `.bspj` schema v15 appends Dashboard grid and multi-Dataset presentation
  fields. v1-v14 decode remains supported; compatibility export rejects state
  that an older schema cannot represent.
- PNG and SVG export resolve Main Chart, one stable selected CardId, a
  deterministic layout of Ctrl-selected cards, or the complete Dashboard.
  SVG uses the same `Chart::Draw` geometry through a vector primitive/text
  backend with per-card clipping. Raster background images and intermediate
  directional-wipe frames fail explicitly instead of being mislabeled as
  vector output.
- Dashboard candidate editing exposes per-source mapping and ordering,
  capability-filtered multi-source modes, card-local Style/Title/Legend
  editors, stable-card context export, Ctrl multi-selection, and header-only
  drag initiation. Apply remains the only canonical commit boundary.
# PR #112 runtime hotfix: polar comparison geometry and resizable Dashboard

- Multi-Dataset Side-by-Side Pie and Concentric Rings now resolve a shared,
  host-neutral polar geometry contract. Side-by-Side allocates independent
  non-overlapping viewports; Concentric uses disjoint annular bands with one
  denominator per Dataset and stable category colors. Standalone raster and
  SVG presentation consume that same geometry.
- Dashboard split resizing stores optional normalized column/row ratios in
  `.bspj` schema v16. Preview, hit testing, Dashboard raster export, and SVG
  export all resolve the same `ResolveDashboardLayout()` geometry. A completed
  divider gesture commits once; pointer movement remains transient candidate
  state. Legacy v15 and earlier documents retain preset defaults.

## PR #112 P0: Main Dataset Pie preview reconstruction

- Main Dataset imports retain Additional Y columns for multi-series chart
  families. Pie/Rose now derives its single measure from the mapping's explicit
  Primary Y during transient chart assembly; it does not rewrite Dataset or
  mapping state.
- Main Preview distinguishes an absent Dataset from an invalid Dataset
  presentation. Resolution/build failures clear and present the current frame
  and publish the concrete diagnostic instead of returning before Win32 DIB
  presentation. PNG and SVG continue through the same chart builder.

## PR #113 Dashboard timeline and multi-card animation

- `DashboardState` owns one global duration and stable `CardId`-bound tracks;
  each track currently has at most one bounded clip. Clip types are None,
  Fade, Grow, Reveal, and Slide, with standard or existing card custom-curve
  easing. This state is part of the existing document transaction/history.
- `EvaluateDashboardAtTime()` is the host-neutral deterministic time boundary.
  It validates track/card identity and chart capability, then produces only
  transient per-card progress/visibility. It never commits per-frame state.
- Preview, Dashboard raster export, and Dashboard video frames consume
  `RenderDashboardFrameAtTime()` and the existing card render callback. The
  timer remains a wake-up mechanism; `TemporalPlaybackController` remains the
  sole elapsed-time clock. Idle and stopped states do not redraw continuously.
- Main Chart and Dashboard animation exports have distinct commands so a
  Dashboard document does not make legacy single-chart animation export
  unreachable. SVG uses the same explicit-time evaluation for supported
  primitives; unsupported vector cases fail with a diagnostic.
- `.bspj` schema v17 persists the timeline. v1-v16 decode to a static timeline;
  compatibility export rejects non-default timeline state rather than losing
  it.

## PR #114 typed Dataset transformations and frame-rate policy

- `TransformationPipeline` is a shared Core specification evaluated from a
  canonical Registry source into a deterministic derived `TypedDataset`.
  Steps retain stable identities; source row IDs, missing/status distinctions,
  units and lineage are preserved. Disabled steps are non-destructive.
- `DatasetRegistry` owns pipeline definitions and materialized derived outputs.
  Source replacement transactionally refreshes downstream pipelines, rejects
  cycles and invalid parameters, and never creates another writable Dataset
  authority. The Main transformation workspace evaluates a private candidate;
  Apply uses one `LiveDocument` transaction and one history operation.
- `.bspj` schema v18 serializes explicit pipeline definitions. v1-v17 decode
  with an empty pipeline set; compatibility export rejects lossy downgrade.
- Standalone Preview exposes Auto/30/60/120 wake-up policies (60 default) and
  Export exposes independent 30/60/120 sampling. Playback remains monotonic
  elapsed-time based and export timestamps remain deterministic. GIF timing
  quantization is presented explicitly before using a representable rate.
# PR #115 Statistical Analysis Workspace foundation

- `DatasetStatistics` remains the descriptive-statistics authority. Type-7
  quartiles now expose Q1/Q3/IQR, and bias-corrected Fisher-Pearson sample
  skewness / excess kurtosis are explicit optional results with their sample
  size requirements.
- Pairwise covariance, Pearson and tie-aware Spearman correlation operate on
  finite paired observations and report exclusions; constant-column
  correlations fail closed.
- Mean inference continues through `StatisticalInference`. Pooled two-sample
  t and chi-square kernels use the same Student-t/chi-square probability
  implementation and retain alternatives, degrees of freedom, assumptions,
  warnings and diagnostics in result objects.
- Multiple ordinary least squares is solved by Householder QR in
  `StatisticalRegression`; it never forms or inverts `X'X`. Rank-deficient
  designs fail explicitly. Coefficients, standard errors, t/p/CI, fitted and
  residual vectors, R2/adjusted R2, residual SE and residual df are transient
  derived results.
- The Standalone Statistical Analysis Workspace consumes the live
  `DatasetRegistry` binding and derived analysis stages. Results are derived,
  copyable/exportable, and never create a second Dataset authority.
- Transform Dataset candidates receive stable pipeline/output identities
  before Preview evaluation. A zero-step pipeline is a valid identity
  transform; Apply remains the only canonical document transaction.

## PR #115 Transform Dataset presentation hotfix

- Transform Dataset layout is resolved from one DPI-scaled region model for
  Pipeline, Step configuration, Before/After tables, and the fixed footer.
  Closed-row control geometry is independent from ComboBox drop capacity, so
  editor controls and Add/Update actions cannot consume one another's rows.
- Before/After presentation uses dark-themed virtual report ListViews. Every
  source/result row and column remains addressable with horizontal/vertical
  scrolling; missing and non-finite states remain explicit. The tables are
  derived views over the private transformation candidate and never become a
  Dataset authority.
- Layout invariants are tested at 100/125/150/200% DPI, minimum/normal/large
  clients, and a work-area-constrained 200% DPI client. Empty pipelines retain
  the identity-preview and Apply transaction established by PR #115.

## PR #119 relational, grouped, and temporal Dataset foundation

- `DataTransformationPipeline` remains the single calculation authority for
  Main Editor and Workflow. It now accepts an optional explicit secondary
  `DatasetId` and evaluates Inner/Left Join, grouped aggregation, and strict
  ISO temporal parsing without adding another writable Dataset authority.
- Join keys require identical physical types, temporal kinds, and units.
  Missing keys never match. Many-to-many matches expand deterministically in
  left-row/right-row order; derived row IDs are stable hashes of both source
  row identities, and lineage records both input Datasets.
- Grouped summaries support multiple typed keys and row count, valid count,
  sum, mean, minimum, maximum, and type-7 median. Missing-value policy is
  explicit, units propagate only where dimensionally valid, and summary rows
  are marked derived rather than represented as original observations.
- Temporal parsing is format-selected: ISO date, ISO local datetime, or ISO
  UTC datetime (`Z`). Local datetime is stored as a distinct civil-time kind;
  no timezone or ambiguous locale format is inferred. Ordering, intervals,
  duplicates, missing timestamps, and explicit-frequency gaps are derived
  diagnostics; resampling and forecasting remain out of scope.
- `.bspj` schema v20 appends relational/temporal pipeline state. v18/v19 remain
  readable. Compatibility export rejects v20-only pipelines and local civil
  datetime values instead of silently discarding or reinterpreting them.

## PR #120 Mind Map advanced research canvas

- `MindMap::Document` remains independent from executable Workflow semantics.
  It is the sole authority for graph identity, world-space position/size,
  shape, content, style, layout mode, connector presentation, embedded image
  resources, static tables, and visual-container membership.
- Node position and `Geometry` form one world-space layout snapshot. Shape hit
  testing, resize handles, connector boundary anchors, painting, automatic
  layout, and Fit-to-Content all consume that same geometry. A completed drag
  or resize is one `LiveDocumentController` transaction; cancellation restores
  the captured document.
- Rightward, leftward, upward, downward, bilateral, radial, and freeform modes
  are deterministic and size-aware. Parent/child identity is unchanged by
  spatial layout. Connector routing is a bounded straight/Bezier/orthogonal
  presentation policy, not a general obstacle router.
- Static tables and embedded images are Mind Map content, not TypedDataset
  state. Projects persist encoded image bytes; the Standalone view keeps a
  noncanonical decoded WIC cache so history snapshots do not duplicate decoded
  framebuffers. Container membership is independent from parent/child links,
  is single-owner, cycle-checked, and preserves members when ungrouped/deleted.
- `.bspj` schema v22 appends advanced Mind Map fields. Genuine schema v21 maps
  decode transactionally with advanced defaults. Compatibility export to v21
  rejects advanced state rather than dropping it.

## PR #120 Mind Map UI design and motion foundation

- Mind Map paint, native-child placement, Inspector scrolling and canvas hit
  testing consume one `CalculateMindMapWorkspaceLayout()` snapshot.  The
  Inspector background is presentation state, not conditional on node
  selection, and visible child regions are clipped to its content viewport.
- `Workflow::WorkspaceUI::DesignTokens` extends the existing palette authority
  with dark/light semantic tokens and shared density metrics; it does not add a
  second theme authority.  Mind Map is the first production consumer.
- Safe discrete Inspector changes commit immediately through the existing
  `LiveDocumentController`. Numeric edits remain local while typing, commit on
  Enter/focus loss, and Escape restores canonical values. Batch changes apply
  only explicitly dirty properties.
- `Standalone::UIMotion::Value` is an elapsed-time, interruptible/retargetable
  UI-only interpolation primitive. Mind Map uses one bounded window timer for
  Inspector reveal, respects Windows client-area animation preference, and
  stops the timer at completion, resize, or destruction. UI motion is separate
  from chart, Dashboard and Workflow animation clocks and is never serialized.

## PR #120 Mind Map visual and motion refinement follow-up

- Mind Map presentation uses the shared `WorkspaceUI::DesignTokens` contrast
  hierarchy for canvas, toolbar, panel, controls, status, focus and selection.
  WCAG contrast calculations are covered by focused tests.  The Mind Map
  window uses Unicode Win32 APIs end-to-end and a Traditional-Chinese-capable
  UI font; Mind Map toolbar strings no longer consume known-corrupt legacy
  general-purpose Traditional Chinese literals.
- Global/Individual is an owner-drawn segmented control, Inspector categories
  are owner-drawn section headers, and toolbar/action controls share the same
  dark surface, border, focus and pressed presentation. Combo boxes use the
  Windows dark CFD theme plus Unicode owner-drawn list items; numeric edits use
  a single subtle border rather than a recessed client edge.
- `UIMotion` owns shared duration/easing presets. Mind Map production uses one
  event-driven timer for a 300 ms Inspector slide, 200 ms scope/selection
  feedback, 260 ms section height/chevron transition, 340 ms node/layout/fit
  interpolation and 140 ms grid feedback. Motion is presentation-only,
  interruptible and elapsed-time based; hit testing consumes the same
  intermediate node/viewport geometry, while document/history state commits
  only the final semantic operation.
- The design adaptation was informed by LucianLabs' sliding pill tabs,
  accordion, context-menu, tooltip and live-settings-panel patterns, plus
  established WinUI/Avalonia/Qt interruption semantics. Web-only glass,
  continuous decorative motion and duplicated animation authorities were not
  adopted. Native menu/dialog animation and app-wide workspace navigation are
  deferred to a shared cross-workspace presentation layer.
- Owner-drawn Mind Map buttons use `BN_CLICKED` as their only semantic
  activation. Focus/highlight notifications are presentation events and are
  rejected by the parent `WM_COMMAND` route; menu and accelerator commands
  retain their `lParam == 0` path. A document mutation starts presentation
  motion only after its single canonical transaction commits, so animation
  cannot repeat a command or create an additional history entry.
- Mind Map text remains UTF-16 from localization through native HWND and GDI
  presentation. Owner-drawn Inspector combo boxes use `CBS_HASSTRINGS`, so the
  control owns real Unicode labels rather than transient item-data pointers.
  Canvas nodes, rename/table editors and native controls use the
  Traditional-Chinese-capable Microsoft JhengHei UI face; layout choices and
  container annotations follow the active English/Traditional Chinese locale.
- Mind Map animation presentation commits native Inspector geometry as one
  cached `DeferWindowPos` transaction with `SWP_NOREDRAW`; unchanged child
  placement, visibility and clip regions are not resubmitted. Parent and child
  damage is then coalesced through one no-erase redraw opportunity. Only
  Inspector/section geometry motion runs Inspector layout; selection, grid and
  canvas presentation motion repaint without moving native children. The
  persistent full-client backbuffer remains authoritative for parent paint,
  `WM_ERASEBKGND` remains suppressed, and the repeating timer is started and
  stopped only on active-motion transitions. Motion values continue to use
  monotonic elapsed time rather than callback counts.

## PR #120 final Mind Map feature freeze: navigation, sizing and pages

- Mind Map schema v24 extends the existing canonical `MindMap::Document`; it
  does not add a second canvas or history authority.  The active page occupies
  the established graph fields and inactive pages own `StoredPage` payloads.
  `SwitchPage()` swaps those payloads, so every page has exactly one writable
  representation.  Legacy v21-v23 single-page documents migrate to the stable
  default `mindmap.page.1` page without changing node/link/image identity.
- Page create, duplicate, delete, rename and reorder are canonical document
  transactions.  Page navigation and camera pan/zoom use the bounded
  `UpdateMindMapView` path: they persist the current page viewport without an
  Undo entry, while the current history snapshot follows the same view state.
- Nodes carry an explicit `AutoFitContent`, `Manual`, or `Minimum` sizing mode
  plus an independent aspect-lock flag. Table/image/text edits compute one
  final canonical geometry per transaction. Presentation interpolation remains
  transient and never writes per-frame geometry into the document.
- The Mind Map toolbar is a single-row owner-drawn vector-icon strip with
  DPI-scaled circular hit targets, localized tooltips/status help, explicit
  Select/Pan navigation, cursor-centred zoom, reset and fit commands. Direct
  dragging follows the pointer; programmatic camera and page navigation reuse
  the shared monotonic `UIMotion` lifecycle.
- The bottom page strip adapts the continuity principles of sliding-pill and
  underline tabs: stable surrounding chrome, persistent active indication,
  direction-aware canvas entry and latest active-page command routing. No Web
  code, external package, or independent animation framework is used.

## PR #120 final integration audit

- Narrow Mind Map windows keep every visible circular toolbar control inside
  the toolbar. Tail commands move into one owner-drawn overflow popup and
  continue through the same `WM_COMMAND`/transaction authority; they are not a
  second command implementation. Active page tabs are automatically scrolled
  into view and tab scrolling is bounded by the resolved strip geometry.
- Mind Map popup menus retain native `TrackPopupMenu` interaction, keyboard
  navigation and system entrance/exit motion, but their items are owner-drawn
  from `WorkspaceUI` semantic colors. This removes the light popup surface
  from the otherwise dark workspace without relying on undocumented theme
  ordinals. Disabled, checked, shortcut, separator and submenu states share
  the same presentation contract.
- Path highlighting is derived from current active-page selection and parent
  identity; it does not add persistent edge state. Selected or hovered object
  glow is likewise transient presentation feedback. Durable node/connector
  styles, including per-parent-edge property overrides, remain the only style
  state serialized by schema v24.
- `UIMotion::Value` rejects out-of-order time samples so a queued paint and an
  input retarget cannot move a transition backwards. Runtime tests sample the
  same production value at an explicit elapsed time rather than assuming a
  scheduler callback will arrive inside a narrow polling window.


## Minimal Research production appearance contracts (2026-12-03)

WorkspaceUI::Current is UI-thread-only presentation state. Theme/density/motion do not belong to DatasetRegistry, EditorState, project serialization or scientific chart palettes. Existing constexpr colors remain default dark aliases; native chrome uses Current tokens. WorkflowSceneBuildOptions::tokens is optional and honored only for Editor, never Export. WorkspaceAppearance subclasses native controls, owns their DPI fonts and optional ListView row image lists, and releases them at WM_NCDESTROY. Popup presentation restores menu item metadata before dispatching a command. UIMotion Reduced spatial motion settles immediately; feedback may run for at most 80 ms. See docs/UI_UX_PHASE_CD_INTEGRATION.md for actual build/runtime acceptance and remaining manual checks.


### UI fidelity follow-up (2026-12-03)

- WorkspaceAppearance::PaintBuffer owns a compatible DC/bitmap per UI window and recreates only on size change. No sharing across threads; HWND owner destruction releases it. Main uses WS_CLIPCHILDREN and navigation-only invalidation to avoid repainting the chart for child-only animation.
- DrawRoundedSurface uses a 12 DIP ellipse diameter for 6 DIP corner radius and fills exterior with the parent surface. Native single-line bordered EDIT customizes only nonclient sizing/painting; multiline/scrollbar/in-place editors remain native. CBS_DROPDOWNLIST customizes only the closed face; native dropdown and command handling remain authoritative.
- UIMotion::NowMilliseconds is the shared monotonic high-resolution clock. All Start/Retarget/Sample calls for a motion must use the same clock epoch. Timer callbacks request updates; timer interval and BitBlt duration are not actual presentation FPS.
- User rejected prior visual acceptance. See UI_UX_PHASE_CD_INTEGRATION.md follow-up for partial fidelity items and MANUAL PENDING; test counts do not establish visual parity.
