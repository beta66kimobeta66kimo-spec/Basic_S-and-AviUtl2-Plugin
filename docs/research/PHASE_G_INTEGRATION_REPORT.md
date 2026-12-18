# Phase G integration — working checkpoint

Status: **IN PROGRESS, not a final acceptance report**. Phase F CONDITIONAL PASS and production integration authorization are recorded in the user's Phase G request. Preserve the existing dirty working tree; no reset/checkout of earlier changes.

## Gate matrix

### 2026-12-12 chart binding delivery — supersedes earlier pending build notes

Both builds succeeded. Debug and Release each passed 2/2 focused pipeline/presentation tests and 103/103 full tests (77.20 s and 160.43 s). See `build_pr120/cross_binding_{Debug,Release}.tests` and `cross_binding_release_relink.log`. Release DataWorkspace was explicitly recompiled after overlapping edits. An earlier interrupted CTest launch and intermediate callback signature mismatch were superseded by these successful runs.

Explorer right-click selects the clicked Dataset and opens mapping directly. Visualization → Manage Datasets opens the project list. Explicit chart binding opens typed column choices before committing. Cancellation discards staged manager edits, switching sources resets source-specific operations, and stale document revisions are rejected. Missing cleanup preserves Invalid and nonfinite cells. Outlier/bin categories retain a diagnostic when numeric nonfinite states cannot be represented.

Release DATA-G04 verification in `benchmarks/phase_g/chart_binding_verified.txt` confirms the edited chart value, stable Dataset and Y column IDs through Undo/Redo, restored disk mapping, and alignment of all 100,000 plotted rows with their underlying derived data. GUI controls, visible rendering and interactive lifecycle remain **MANUAL PENDING**. See `PHASE_G_CROSS_WORKSPACE_AUDIT.md` for the updated checklist.

### 2026-12-12 cross-workspace verification continuation

Latest Debug full build **PASS** and full regression **103/103 PASS, 120.99 s** (`phase_g_cross_workspace_final_debug_build.log`, `phase_g_cross_workspace_final_debug_ctest.log`). Latest focused checks including legacy Int64 arithmetic/typed filtering passed **4/4, 4.49 s** (`phase_g_cross_workspace_latest_focused_ctest.log`). Earlier failed compile/link logs are historical, not current failures.

DATA-G04 SHA-256 remains `1DD3FA4B622DFDFA1391F6D477CB68436C045DEEF0F7FD8E888296FBC7DF5B5F`. The Release Core integration runner completed with exit 0 and **PASS**, including all 100K rows × 12 original cells and derived values, binding the existing/derived Dataset, editing and snapshot isolation, Undo/Redo, Encode/Decode, actual temporary-file disk Save/Open, and invalid Column ID refusal. Raw output: `benchmarks/phase_g/cross_workspace_release_disk_verified.txt`; error log empty. This is Core API integration, not a GUI recording or performance measurement.

Found and fixed capacity failure: source + derived + chart snapshot could not fit the former 64 MiB serialization bound (failure after 67,108,871 bytes). New synchronized reader/writer bound is 128 MiB; the actual project encodes to **122,605,661 bytes**. Schema/wire layout is unchanged (project 24 / Dataset 3); old readers may safely reject larger files. Added pre-parse rejection test for >128 MiB input. This is bounded compatibility work, not deduplicated persistence or unlimited multi-dataset capacity.

Release test executables now retain assertions in optimized configurations; production compiler settings are unchanged. At this checkpoint the final Release full build/regression is still running (`phase_g_cross_workspace_final_release_build.log`, `phase_g_cross_workspace_final_release_ctest.log`). Collect its final status before delivery. Do not repeat the successful full Debug suite without a new functional change. Final binary paths remain `build_pr120/Release/BasicS.exe` and `build_pr120/Debug/BasicS.exe`.

| Request | Implementation / evidence | Acceptance remaining |
|---|---|---|
| A Transform regression | Wide headers; shared typed formatting/parsing; exact Int64 transformations and preserved IDs/values; AREM preview/Apply | Native visual comparison and actual cancellation latency MANUAL PENDING; prefix schema evaluation remains synchronous |
| B Authority | Shared Registry/LiveDocument, explicit COW/Draft/derived ownership; bound main snapshot refreshed at shared commit | Workflow/Dashboard interactive synchronization matrix MANUAL PENDING |
| C Import / binding | Existing importer retained; Explorer existing-Dataset binding entry; no automatic chart on transform/import; explicit mapping IDs | Existing manager/settings interaction and visual design MANUAL PENDING |
| D Synchronization | Revision/Draft guards, shared commit snapshot refresh, history/persistence integration | Broken mapping is rejected atomically, not persisted as a placeholder; bound column must be repaired/unbound before deletion |
| E Consumers | Exact numeric projection for chart/analysis/transform paths, exact IDs/group keys; explicit unsafe-value rejection | Unsupported conversion semantics stay explicit; category filter input still uses canonical IDs |
| F Integration | 100K Core pipeline including disk Save/Open PASS; Debug 103/103 PASS | Release verdict pending below; ten GUI scenarios not claimed as executed |
| G UI | Local preview/selector/labels only; previous Inspector spacing retained | Light/Dark/DPI/bilingual/focus/scroll/frame-pacing MANUAL PENDING |

Full audit and actionable runtime checklist: `PHASE_G_CROSS_WORKSPACE_AUDIT.md`; decision ADR-G08. No paid service, dependency installation, external data upload or Phase H feature. Phase G overall is not declared visually accepted.

### 2026-12-06 cross-workspace Dataset audit (latest work)

User-reported Transform defects supersede previous automated UI acceptance. Scope and source-level authority matrix: `PHASE_G_CROSS_WORKSPACE_AUDIT.md`; decision ADR-G08. Preserve prior import performance artifacts and all COW/AREM work.

Implemented in this working tree: Wide Transform headers, shared Int64/Boolean/status formatting, bounded width sampling, source selector/operation-label correction; exact Float64 projection guards for Int64 analytical/rendering consumers; exact typed filter parsing; main-chart snapshot refresh at Registry commit; no implicit remap of removed columns; explicit existing-Dataset binding entry from Explorer; shared AREM Transform preview/publication with stale-result guards; no automatic chart creation on transformation; bounded grouped chart projection. Existing history and Registry ownership remain authoritative.

First focused check passed the new import → typed transform → rendering boundary case. Later focused Debug build/test set passed **3/3, 31.70 s** (pipeline, Registry, resolved presentation), before subsequent legacy arithmetic compatibility additions. During development, one compile error (private cell validator misuse) was corrected using public Dataset validation; stale DataWorkspace object timing caused an unresolved new entry point, fixed by recompiling that source. Keep failed logs as historical evidence. No final-code full regression is claimed yet.

Precise continuation: finish the current Release build (`phase_g_cross_workspace_release_build.log`), run `PhaseGCrossWorkspaceEvidence` with DATA-G04, then rebuild affected Debug targets and run focused checks including DatasetStatistics. After these pass, perform final full Debug/Release builds and full regression. Do not use the previous import-only 103/103 result as current acceptance. Refresh final evidence and executable paths below once obtained. GUI remains MANUAL PENDING; no correct new application screenshots are available.

### 2026-12-06 import performance/type-inference continuation (current work)

User reports 66 s Debug import for `Basic_S_Test_100000.csv` (100K × 12, 6,697,147 bytes), smooth post-import scrolling and improved UI. This is user-observed application time, not a locally reproduced GUI timing. BENCH-G03 uses that exact local file (SHA256 and reproducible procedure in `benchmarks/phase_g/IMPORT_README.md`). Preserve all prior work and do not repeat Phase F research.

Implemented: remove duplicate complete Dataset construction for suggested mapping; move bounded read/parse and candidate building to the existing shared AREM executor; progress/cancel and stale-candidate guards, with no HWND/Registry worker access; retain the parsed table through shared const ownership; move the accepted result rather than copy it. Parser no longer constructs a vector-bearing error result per character. Numeric inference avoids unique-string sets; category lookup uses a hash index while domain IDs retain source order; chunk pointer capacity is reserved. Exact types and transaction/history authority are retained.

Type policy is content-based: Int64 for integral tokens, Boolean for explicit true/false, Float64 for remaining numeric tokens, Text for leading-zero identifiers, unsafe mixed large integers/decimals and ISO-looking date/time strings. Small repeated label domains may become Category. Header names never force type. Existing manual overrides remain available. Date/DateTime calendar/timezone import remains **NOT IMPLEMENTED** and is not disguised as Category/Temporal. Some chart-only consumers still require an explicit supported Float64 mapping; no lossy integer adapter was introduced.

Profiling: optional `BASICS_IMPORT_PROFILE_PATH` adds local application stage diagnostics. Core benchmark reports I/O, parse/UTF-8 validation, inference, domains, cells+storage, validation, COW snapshot, Registry and history, plus process peak RAM and optimized-run C++ new counts. GUI stage logs and Core benchmark are distinct. Encoding conversion and cells/storage are not falsely presented as independently measured where combined. Baseline allocation counts are unavailable; Debug baseline overlapped a Release build, limiting controlled speedup inference.

Important validation finding: the first optimized Debug benchmark completed three import/history samples but then **FAILED project round-trip** because Dataset rows still shared a 10,000-entry serializer bound. Raw `import_after_debug.csv` is retained as performance evidence from that failed overall run. Fix: Dataset-only bound 1M rows; retain the 64 MiB encoded project limit and unchanged schema/wire layout; reject impossible decoded row counts before allocating chunk metadata. Added >10K exact-Int64 round-trip/truncation regression. Older application versions retain their lower reader limit and may reject these larger projects safely. Full 100K round-trip recheck and latest results must be recorded after execution; do not count the failed run as passed.

Inspector/Explorer local correction uses existing 12-DIP `Metrics.spacingLarge`: title/name/property panels inset, available content widths reduced accordingly, Explorer text inset adjusted. No global redesign. Actual DPI/density/bilingual clipping remains MANUAL PENDING.

Latest verification: full Debug build **PASS**, complete regression **103/103 PASS, 103.92 s** (`build_pr120/phase_g_import_verified_full_build.log`, `phase_g_import_verified_full_ctest.log`). The preceding full run had three failures after Auto Int64: aggregation and paired inference did not accept integral columns, and a Workflow test still inserted Float64 into an Int64 fixture. Fixed compatible extraction with explicit ±2^53 analytical guards, kept estimator formulas unchanged, and corrected the fixture. Focused serializer/transformation/inference/Workflow checks then passed **4/4, 9.65 s** before the final complete regression. Both failed and passing logs are retained; the old UI-only 103/103 result is not substituted.

Release application and both benchmark configurations rebuilt successfully (`phase_g_import_delivery_release_build.log`, `phase_g_import_delivery_debug_build.log`). Release three-sample Core import chain: **365.932 / 373.064 / 406.866 ms**, median **373.064 ms**. Corrected Debug single-sample recheck: **5308.58 ms**. Both verified all 1.2M cells, exact Undo/Redo, complete Encode/Decode, and temporary-file disk Save/Load against the supplied CSV. These are production Core/serializer API checks, not GUI command-routing measurements. The earlier failed Debug round-trip is now covered by a successful corrected recheck, without erasing its raw evidence.

Actual application end-to-end import, interactive cancellation/failure recovery, UI responsiveness/scrolling, GUI Save/Open/Undo/Redo and 12-DIP layout at different DPI/density/languages remain **MANUAL PENDING** under the existing wrong-window capture limitation. The Release <10 s GUI goal is **NOT YET VERIFIED**. Optional local stage logging and the Release executable are available for runtime acceptance. Allocation counts are benchmark-only; stage-specific peak RAM and actual compositor latency were not measured. No paid service or external upload.

Final repeated corrected Debug run also exited **0** with complete integrity/history/serialization/disk round-trip PASS: **5908.74 / 6481.02 / 14337.1 ms**, median **6481.02 ms**, nearest-rank P95 **14337.1 ms** (only three samples). The large sample variation is retained, not discarded. Corrected Release median/P95: **373.064 / 406.866 ms**. Recorded process high-water mark up to **457,764,864 bytes Debug / 157,347,840 bytes Release**, sampled before final persistence validation. Full per-stage table: `benchmarks/phase_g/IMPORT_RESULTS.md`; machine-readable statistics: `import_summary.json`; raw CSV and type/verdict logs are alongside it. Baseline medians were 19,977.4 ms Debug / 1,433.05 ms Release, but concurrent baseline workloads and differing allocation instrumentation prevent a controlled speedup claim.

Delivery candidates: `build_pr120/Release/BasicS.exe` (4,710,912 bytes) and `build_pr120/Debug/BasicS.exe` (15,955,456 bytes). No production-code edits followed the passing complete regression; later rebuilds refreshed Release and benchmark binaries. This import correction's automated work is complete; Phase G overall remains pending its recorded runtime and remaining feature acceptance. Next runtime step: launch the Release candidate with optional `BASICS_IMPORT_PROFILE_PATH`, import DATA-G04, record elapsed time/progress/cancel/failure recovery, then check Save/Open/Undo/Redo and panel alignment. Do not repeat Phase F or unaffected regression tests merely to resume.

### 2026-12-05 final UI quality correction (current checkpoint)

Final automated verification for this correction: full Debug build **PASS** (`build_pr120/phase_g_quality_full_build.log`, exit 0); latest full regression **103/103 PASS, 49.09 s** (`build_pr120/phase_g_quality_full_ctest.log`, exit 0), including the new Header empty-tail/theme/resize checks. Executable: `build_pr120/Debug/BasicS.exe`, 15,915,008 bytes. No additional code changes followed this regression. **UI VISUAL ACCEPTANCE: MANUAL PENDING**, not passed. Preserve these results as the current checkpoint; older results below are historical.

User runtime feedback explicitly rejects visual acceptance despite the preceding 103/103 regression. Scope is control quality only; existing Shell, Registry/COW/AREM and document transactions are preserved. The approved design image remains UI-G-REF-01. This turn contains textual descriptions of the latest runtime defects; no new runtime screenshot file was available among the supplied attachments/project design files, so no pixel-by-pixel comparison with that latest capture is claimed.

| Priority / issue | Root cause / correction | Evidence and remaining acceptance |
|---|---|---|
| P0 one-letter Header/tab labels | Wide structures were passed through generic ANSI/Wide common-control macros in a target without uniform UNICODE definitions. Replaced column insertion, tab insertion/readback and Header readback with explicit LVM/TCM/HDM W messages; native notifications explicitly use Unicode. | Native English/CJK column and existing tab round-trip tests. Registry/column metadata are not rewritten; no width-only workaround. Actual application capture pending. |
| P0 white Header tail | Native Header paints unused client area independently of item custom-draw. Shared Header subclass covers erase and paints the remaining area after native client paint/print, including no columns. | Offscreen native WM_PRINTCLIENT checks for populated and empty Header, Light/Dark and resized Header. Actual horizontal-scroll/resize flicker remains MANUAL PENDING. |
| P1 Explorer/theme | Owner-drawn native ListBox uses Selected/Panel/Text semantic tokens and native focus rectangle; search cue uses SecondaryText; shared menus retained. | Native keyboard/list selection is retained. Runtime contrast, focus and scrolling pending. |
| P1 Inspector | Replace large text EDIT areas with small structured two-column property lists and full-width section rows. Dataset and selected-column information, exact Float64/Int64/Boolean type names, units, source/provenance and asynchronous summary are separated. Missing/Invalid counts update from the accepted AREM result, not a selection-time scan. | Existing statistical path unchanged; focused statistics/draft tests pass. Inspector presentation and long values/scrollbars require visual acceptance. |
| P1 tabs/grid | Tab width is measured with actual font, bounded to 240 logical pixels; ellipsis and full-name native tooltip. Keyboard tab navigation enabled. Active selected cell has distinct semantic shading from selected row. | Owner-data grid and one reusable native edit control retained; no per-cell HWND. Tooltip/DPI/selection interaction pending. |
| P2 refinement | Global mode height reduced from 40 to 34 logical pixels. Inspector rows align values; visible toolbar/empty-state/property labels and task/clipboard messages have bilingual mappings; retained mode relocalizes on language changes. | Engine diagnostics may still contain original English text. Full bilingual/DPI/density runtime matrix remains MANUAL PENDING. Motion policies unchanged. |

Initial quality build caught an int/LONG mismatch in measured tab width; corrected with an explicit width conversion. Latest focused build succeeded (`phase_g_quality_latest_build.log`); StandaloneWorkspaceUITests, DatasetStatisticsTests and DatasetPipelineWorkspaceTests passed **3/3, 2.92 s** (`phase_g_quality_focused_ctest.log`). Full current build/regression results are recorded below after completion. Prior regression results must not be substituted for this build.

Acceptance checklist: full English/CJK Header/tab names; zero-column and final-column tail; resize and horizontal scroll; Light↔Dark; Explorer selected/unselected/focus; selected column/type/summary alignment; empty/loaded/multiple datasets; tooltip; native inline editing/IME; mode switch; Comfortable/Compact at 100/125/150/200% DPI. GUI and frame-pacing remain **MANUAL PENDING** under the existing wrong-window capture limitation; no repeated Computer Use attempt was made. No new dependency installation, data-engine change, external project upload or paid service.

### 2026-12-05 UI refinement checkpoint (supersedes resume notes below)

Latest verified checkpoint: full Debug build **PASS** (`build_pr120/phase_g_ui_refinement_full_build_retry.log`, exit 0), full regression **103/103 PASS, 117.01 s** (`build_pr120/phase_g_ui_refinement_full_ctest.log`, exit 0). Focused UI/draft/cleanup/executor tests passed 4/4 in 40.29 s beforehand. First full build hit LNK1236 on `BasicSCore.lib(DatasetStatistics.obj)`; deleting only that generated Debug object and rebuilding resolved it, without changing statistical source or build configuration. Preserve the failed `phase_g_ui_refinement_full_build.log` as evidence. Test assertion diagnostics now go to stderr rather than interactive CRT assertion dialogs.

Current executable: `build_pr120/Debug/BasicS.exe` (15,878,144 bytes at this checkpoint). This is a development acceptance candidate, **not a declaration of Phase G completion**. No valid new GUI captures or frame-pacing/resource measurements were obtained. The next code work starts with the remaining UI/interaction gaps below; do not rerun this full regression unless subsequent edits justify it.

Scope remains IN PROGRESS. Approved image UI-G-REF-01 is saved at `docs/design/BASIC_S_UNIFIED_WORKSPACE_REFERENCE.png`; see `docs/design/UNIFIED_WORKSPACE_UI.md`. No new design approval or external service is needed.

- Persistent six-mode Shell navigation now separates global modes from Visualization's internal pages (Data renamed Data Binding). Data/Visualization share the existing main window. Statistics is visibly unavailable; Workflow/Mind Map retain auxiliary entries; Dashboard uses the existing preview path.
- Data now has labelled Explorer/search, grouped central toolbar, dataset tabs, virtual grid, empty-state Create/Import actions, Inspector and asynchronous column summaries. Double-click/F2 uses a native inline editor, preserving exact typed parsing and per-dataset Draft/Apply/Discard. Project Save/Open/New/Close blocks unresolved drafts instead of silently dropping them. Advanced column, paste and unit operations remain available through the existing editor.
- Shell selection uses existing interruptible UIMotion. Native tabs receive semantic surfaces; toolbar buttons use shared rounded rendering. These are implementation facts, not screenshot acceptance.
- User reports unexpected white regions. Code review found reliance on stock Header theme and an unstyled Data context-menu call. Shared ListView header custom-draw now uses semantic colors (including sort marks); Data menus use the existing shared menu renderer. Retained workspace native themes refresh only when palette/DPI/density changes. White-region elimination is **MANUAL PENDING**, since the affected user viewport has not been reproduced.
- Added direct Inspector job document-revision checks, draft-aware cleanup publication guards and management guards. Bottom status distinguishes draft and selected-row count. Latest changes require the build/tests recorded after this checkpoint.
- Completed earlier evidence retained: BENCH-G02 production Draft/Apply/History measurement; three public fixtures now have numeric/Int64 statistics checked against independent Decimal references; text cleanup uses the production shared AREM executor; column add/remove/unit and atomic typed TSV paste tests exist. Older statements below describing these as absent are historical.

Verified builds before this checkpoint: `phase_g_visual_shell_build.log`, `phase_g_inline_inspector_build.log`, and `phase_g_theme_followup_build.log` linked BasicS.exe successfully. The latter predates final DataWorkspace lifecycle/status edits; do not treat it as the current full regression. `phase_g_theme_focused_build.log` records the next focused build. Historical 102/102 results are not latest-code acceptance.

Precise continuation: builds and regression above are complete. Remaining implementation/acceptance gaps include per-dataset viewport restoration across tab changes, richer central paste/column workflows, Inspector collapse/tab motion, complete new-label relocalization, typed-interchange/remaining G.5 contract coverage and resource-soak evidence. Actual reference-image comparison, dark/light/DPI/IME/focus, flicker and frame-pacing remain **MANUAL PENDING** due to the previously documented wrong-window screenshot/activation failure. Do not retry that tool without new evidence. Phase G is not complete.

### 2026-12-05 unified shell adjustment (current work)

User-approved direction: Main Editor is the shared shell; Data Workspace is a lazy reusable `WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS` content window with `WS_EX_CONTROLPARENT`. It is created with its correct parent/style, never reparented from a top-level window. The Workspace menu switches modes; the existing Dataset entry selects Data mode. Both use the same LiveDocument/Registry and project commands.

Main Editor controls are retained while hidden, with their prior visibility/focus restored on return. Data grid selection and scroll survive unchanged-revision switches because no controls or row counts are rebuilt. A changed document refreshes the read view. Hidden chart playback pauses and resumes only when the document revision has not changed; hidden main-editor painting skips chart rasterization. Native Tab navigation, F2 editing and Ctrl+S/O/Z/Y/C route within the mode; text edits retain native undo. Copy selected rows uses typed TSV serialization with a 16 MiB admission estimate. Modal tools use the main window as owner, preventing mode changes underneath a pending draft.

Integration/migration matrix:

| Workspace | Current location | Migration boundary |
|---|---|---|
| Main Editor / Visualization | Shared main window | Existing controls/preview preserved |
| Data Workspace | Shared main window child mode | Integrated; GUI acceptance pending |
| Dashboard | Existing Main Editor dashboard preview/timeline | Retained; dedicated mode navigation deferred |
| Statistics | Existing analysis pages and modal tools, including AREM summary | Separate content/controller extraction needed for a dedicated mode |
| Workflow | Existing auxiliary workspace window | Retain entry; canvas lifecycle, history and command routing require focused migration |
| Mind Map | Existing auxiliary workspace window | Retain entry; canvas rendering, page state and timers require focused migration |
| Modeling | Not implemented | Future content host; no framework added now |

GUI attempt: Computer Use launched the Debug executable and returned its accessibility tree, including Workspace menu. Screenshot content belonged to another window and foreground activation failed with `foreground window did not report a process id`. No switching/flicker/DPI claim follows from that observation. GUI matrix remains MANUAL PENDING; the test-launched process was closed before rebuilding. No repeated launch/debug loop was used.

BENCH-G02 now measures the production EditorStateSession Draft/Apply/History path (100K Int64 rows, cross-chunk edits, nine retained revisions), preserving exact >2^53 values. Warm median Apply 12.22935 ms; history commit 13.8318 ms; Undo 0.0073 ms; Redo 0.0050 ms. See benchmark README/raw data for P95, variance, memory limits and scope. Not a UI latency or full LiveDocument transaction measurement.

New numeric validation rejects descriptive results outside supported Float64 range instead of reporting Ready with NaN/Infinity; estimator formulas are unchanged. Cumulative operations now also have project-pipeline round-trip tests. Focused build/tests passed 4/4 (8.80 s) before the final shell lifecycle adjustments. Full Debug build/regression is running in `build_pr120/phase_g_shell_full_build.log` and `phase_g_shell_full_ctest.log`; do not count it as passed until its final exit/result is recorded. Final modal-owner changes require a fresh BasicSStandalone incremental link after that run.

### 2026-12-04 continuation checkpoint (supersedes older resume notes)

- **G.3 PARTIAL:** production Dataset Editor Summary/Cancel now uses `DataTaskExecutor`: bounded workers, queued-task count, estimated-memory reservations, priority, stop tokens, and joined shutdown. Worker owns an immutable snapshot and never touches HWND/Registry. Draft generation and cancellation suppress stale results. A 50 ms UI polling timer exists only while a job is active. Existing statistical formulas are retained; Invalid counts are separate. Dataset validation and `std::sort` remain non-interruptible internally. Budgeting is an admission estimate, not an OS memory cap. Background transforming/importing is not yet integrated.
- **G.4 PARTIAL:** `DataWorkspace.cpp` adds a production, nonmodal Registry-backed explorer, owner-data grid, inspector and command toolbar. Existing Dataset command opens it; Manage/Bind retains the prior manager. Chart-free creation/import/edit/rename/duplicate/delete, transform, export, history and Save/Open route through existing document services. Grid themes use shared tokens. Editing currently opens the existing editor; inline multi-cell editing, clipboard, richer column operations and full keyboard/DPI validation remain pending.
- **G.5 PARTIAL:** cumulative sum/product/reverse sum are available in production transformation preview/apply. Int64 calculations use checked integer arithmetic without Float64; overflow/non-finite/invalid/missing input fails with a diagnostic. Float64 cumulative sums use compensated accumulation. Transformation enum values are appended; serializer accepts them only for container schema 24, retaining old schema limits. New derived data remains inner schema 3. Typed interchange sidecars and the remaining cleaning/conditional operations are not complete.
- **G.6 PARTIAL:** new `PhaseGPublicDataTests` uses the existing DATA-F01/02/03 CSV extracts locally: 204 + 66 + 3267 rows. Complete imported-value CSV/TSV equality, multiple Registry datasets, chart-free Undo/Redo and project save/reopen equality pass. Explicit Textual import preserves original lexemes/status sidecars; this does not validate inferred numeric analytics or original website JSON reconstruction.
- G.1/G.2 existing exact types/COW remain intact. Added 64-version and concurrent-read snapshot isolation tests; see storage contract for 256-row rationale and projection allocation limits. No Phase F benchmark rerun.

Verification: incremental Debug `BasicSStandalone` build succeeded after cumulative-column correction. DatasetStatisticsTests, DataTaskExecutorTests and DataTransformationPipelineTests passed 3/3 (1.80 s). PhaseGPublicDataTests passed 1/1 (4.25 s). The initial cumulative test caught an incorrect overwrite of the input cell instead of appending the output cell; fixed and retested with integer boundaries, negative/zero products and Float64 reverse sum. CRT assertion failures now emit stderr instead of hanging on a dialog in that test.

Development executable: `build_pr120/Debug/BasicS.exe`. This is **not a final Phase G release**. GUI visual/DPI/IME/focus, actual frame pacing, resource soak and full regression remain **MANUAL PENDING / NOT RUN**, respectively. Existing focused success must not be represented as full acceptance.

Precise next steps: finish G.1 missing/empty and typed interoperability contracts; G.2 actual Apply/Undo cost and fallback decision; extend AREM from read-only summaries to cancellable production data mutations with revision-checked publication; finish grid/column/clipboard interaction and G.5 operations; then optimized production evidence and final full build/regression. Keep all prior changes. Use the saved public fixtures, not network downloads. New sources are tracked by CMake; no paid dependencies or external project uploads were used.

| Gate | Status | Actual scope |
|---|---|---|
| G.1 URDM | PARTIAL | Registry snapshots and identity safeguards retained. Exact Int64/Boolean/Invalid model, edit/import/persistence, formatting and exact filter/group keys added. Expanded metadata, complete downstream adapters and column-batch contracts remain pending. |
| G.2 HCD/COW | PARTIAL | 256-row COW, shared untouched chunks, escaped-reference safety, materialized column projection, optimized 10K/100K/1M and BENCH-G02 Draft/Apply/History evidence retained. Structural delete rebuilds storage; flat backend/fallback and allocator accounting remain limitations. |
| G.3 AREM | PARTIAL | Shared bounded executor runs summaries and cancellable text cleanup with owner-thread publication. General background import/transform, hard memory cap and resource-soak acceptance remain pending. |
| G.4 Pure Data Workspace | PARTIAL | Shared main Shell, Explorer, tabs, inline draft editing, asynchronous Inspector, advanced column/paste operations and project commands integrated. Reference-image fidelity and complete interaction/lifecycle acceptance remain pending. |
| G.5 Processing/interoperability | PARTIAL | Existing operations plus checked cumulative operations integrated; typed interchange and remaining operations pending. |
| G.6 Integration | PARTIAL | Three saved public datasets have text round-trip and independent numeric/statistical checks; focused tests pass. See latest verification checkpoint for build/regression. GUI and resource/performance acceptance remain pending. |

## Modified production boundaries

- `include/Application/DatasetRegistry.h`: `DatasetReadSnapshot`, `Capture`, snapshot-aware `Replace` overload. Capture must run on the Registry owner thread. Only detached const storage may cross threads; the Registry itself is not thread safe.
- `src/Application/DatasetRegistry.cpp`: capture/publication implementation; checked identity/revision exhaustion; no-pipeline Replace publishes the validated target via move, retaining other records.
- `tests/DatasetRegistryTests.cpp`: snapshot sharing/isolation/lifetime, bounds, stable column ID, stale revision, recreated-ID ABA, exhaustion, chart-free undo/redo and current-schema serialization.

The original snapshot was a deep-copy compatibility adapter. ADR-G03 supersedes that physical implementation with shared row chunks; it remains a detached read version, not another authority. Row spans stop at a chunk boundary. Typed column projections materialize separate const arrays and retain explicit build cost. No bounded background-memory claim is made before AREM integration.

Snapshot-aware publication additionally compares input data because Undo/delete/recreate can reuse an integer revision. This is a conservative content check until immutable version identities are integrated. It does not make background Registry mutation safe. Display-name changes already increment revision; stable Dataset/Column IDs do not depend on names.

Initial snapshot checkpoint made no persistence format change. The subsequent exact-type continuation adds inner TypedDataset schema 3 while retaining schema 1/2 readers and BSPJ container 24; see TYPED_DATASET_V3.md. No new dependency or statistical estimator formula change. Full downstream adapter acceptance remains pending; never store arbitrary int64 through double as a shortcut.

## Validation log

- Initial Debug focused build passed for snapshot access and lifetime tests.
- Subsequent chart-free serialization test initially used `vector<uint8_t>` rather than the serializer's `vector<byte>`; fixed. A test run against the older executable during that failed build is **not** evidence for the new source.
- Corrected Debug build and DatasetRegistryTests passed (1 test, 1.63 seconds) before the final snapshot-aware publication addition. Final source check recorded below when completed.
- Final checkpoint source: incremental Debug build succeeded; `DatasetRegistryTests` passed (1/1, 2.03 seconds), including snapshot-aware publication/ABA checks. `git diff --check` on the three edited C++ files passed (line-ending notices only).
- No complete application build/full regression/GUI acceptance yet. Do not distribute an old BasicS.exe as Phase G complete.

## Resume point

### Latest continuation — actual COW and compatibility (supersedes older resume notes)

IMPLEMENTED: `DatasetRowStorage.h` is now TypedDataset's actual row container. Snapshot/Draft/Registry/history copies share unborrowed 256-row chunks. `ReplaceRow` detaches a changed chunk without returning mutable references; exposed legacy Row& makes later copies conservatively clone that chunk. `DatasetColumnSnapshot.h` builds exact typed contiguous payload/status spans by row batches. Serializer field order is unchanged and writer copies one row at a time to avoid marking shared chunks borrowed. Structural erase remains an explicit rebuilding path.

G.1 follow-up: Schema 1/2/3 project round-trip and value-preserving migration; MAX/MIN int64 and >2^53 projection; Boolean, Invalid/Missing/NaN/infinity persistence; unknown-version rejection tests. Exact sorting, duplicate/relational keys, text conversion and plain CSV int64/Boolean output updated. Invalid plain CSV/TSV export is explicitly refused with a diagnostic; a typed interchange sidecar is not implemented. Large integer text-to-double conversion is refused.

VERIFIED: incremental Debug BasicSStandalone build and seven focused tests passed (9.60 s): ProjectSerializer, TypedDataset, DatasetStatistics, DataTransformationPipeline, DatasetRelationalTransform, DatasetRegistry, DatasetPipelineWorkspace. After the final extra int64 boundary fixture, DatasetRegistry and three registered boundary checks passed (2.31 s). Header comments were then corrected to describe COW; no semantic change followed the tests. The first attempted `ResolvedAnalysisDataTests` target did not exist; it was not counted as a test. Early compiler fixes (shared_ptr::unique unavailable; std::erase_if requires container adapter; SortRows test enum) are resolved.

BENCH-G01: [raw data and reproduction](benchmarks/phase_g/README.md), Release /O2 /fp:precise, 10K/100K/1M all completed. Eight warm samples, median/min/max/stdev; 1M legacy snapshot+edit 207.69935 ms, COW 0.12210 ms; row batch scan 12.14225 ms, contiguous column scan 1.07035 ms, projection build 19.13130 ms. Process lifetime peak is not a per-backend RAM comparison. No allocator-count/Apply/Undo latency claim.

Development executable: `build_pr120/Debug/BasicS.exe`, SHA-256 `E35AFE4D1D026BD6B4F5CFF5E826B310BBA02638A54D2DCA88E7EC4FD8B293A2`. This is not a completed Phase G release. Full regression, GUI matrix, production public datasets, AREM and Pure Data Workspace remain pending. See [storage contract/limits](PHASE_G_STORAGE_CONTRACT.md).

Precise continuation: complete G.1 remaining metadata, missing/empty import and date/time policies and downstream typed UI/Workflow compatibility; complete G.2 flat-backend/fallback decision, retained-history and actual Apply/Undo memory/latency evidence. Reuse the now-working COW implementation, do not rewrite it or rerun Phase F. Then implement G.3 bounded revision-aware jobs and G.4–G.6. No task/process is left running at this checkpoint.

### Latest continuation — exact typed values

Final continuation verification: incremental Debug builds of BasicSStandalone and all five affected test targets succeeded. DataImportModelTests, ProjectSerializerTests, TypedDatasetTests, DatasetStatisticsTests and DatasetRegistryTests passed 5/5 in 5.22 seconds. These include exact filter Row IDs and per-group values for adjacent integers above 2^53, excluding Invalid from ordinary inequality results. Development executable: `build_pr120/Debug/BasicS.exe`; this is **not** a complete Phase G release. GUI runtime, full regression and optimized production benchmark remain pending. No build process was left running.

IMPLEMENTED (G.1 still PARTIAL): TypedDataset schema 3 adds exact Int64, Boolean and explicit Invalid lexemes; schema 1/2 readers retained. The existing signed payload slot is reused without Float64 conversion or serialized field insertion. Draft edit, explicit typed import, conservative large-integer Auto inference, common cell formatting and import dialog overrides are wired. Numeric import rejects large integer lexemes rather than rounding. Group keys/labels preserve distinct Int64 values above 2^53. See `TYPED_DATASET_V3.md` and ADR-G02 for exact limits.

This continuation modifies `include/TypedDataset.h`, `include/DataImportModel.h`, `include/DatasetInspection.h`, `src/DataImportModel.cpp`, `src/DatasetStatistics.cpp`, `src/Application/DatasetRegistry.cpp`, `src/Application/ProjectSerializer.cpp`, `src/Application/PersistentValueRecords.cpp`, `src/Standalone/StandaloneImportDialog.cpp`, and the corresponding TypedDataset/DataImportModel/DatasetRegistry/DatasetStatistics tests. Previous modifications in these files remain intact.

Verification: before explicit Invalid status was added, Debug build and four focused tests passed (DataImportModelTests, ProjectSerializerTests, TypedDatasetTests, DatasetRegistryTests; 7.27 seconds). Final-source build/verification is recorded below when complete; do not count the earlier run as final coverage. No HCD/COW, AREM or Pure Data Workspace completion is implied.

Next precise step: finish G.1 downstream exact-type adapters (filter/sort/export/Workflow), metadata and column/batch contracts, with reject-or-lossless behavior for Float64-only consumers. Confirm old schema 1/2 project and Workflow resource round trips alongside schema 3. Missing-vs-empty CSV policy and date/time import remain pending. Then proceed to production COW pilot; detached snapshots remain deep-copy at capture.

1. Finish G.1 typed Int64/Boolean and metadata design with compatible persistence readers and fail-closed legacy adapters. Review current serializer typed-data layout rather than restarting Phase F research.
2. Implement/measure production COW pilot and continuous column-batch adapter; preserve legacy storage fallback. Test draft/Apply/history isolation and observable edits.
3. Continue G.3–G.6 in the user's order. Reuse saved public datasets; do not substitute the Phase F Python probe for production acceptance.
4. Complete final build/regression and report every required feature explicitly. This checkpoint is not authorization to reduce Phase G scope.

## 2026-12-12 • Phase G Final Integration 最新續作點

**CONDITIONAL，待使用者實機驗收。** 本節與 [跨工作區矩陣](PHASE_G_CROSS_WORKSPACE_AUDIT.md) 取代早期僅 Core 通過的狀態。原使用者測試結果 FAIL，尚未宣告結案。

- Gate A：現有資料集映射補充列順序、Series / group、Int64 額外數值、欄位單位、Y 型態診斷。統計區讀 Registry，可在沒有圖表時開啟。顯示物理型態、建議角色和映射標記，識別碼不預選為量化欄。Pearson、Spearman、共變異與既有迴歸輸入增加安全整數投影。無新推論方法或格式變更。
- Gate B：Data 交易和歷史變更同步更新候選圖表、綁定與 Dashboard，Registry 為唯一權威。Win32 probe 通過實際匯入、選欄、十萬筆 Y 與 Row ID、取消、Apply、Undo、Redo、失效提交拒絕、儲存重開。原生測試方法及例外詳矩陣。
- Gate C：[BENCH-G05](benchmarks/phase_g/NATIVE_PROBE.md) 同機 Release 長條圖，暖重繪 P50 3409.14 → 16.86 ms，P95 3556 → 20.78 ms。含兩次重建時 P95 303.67 ms。未量測 DWM 實際呈現，不承諾 FPS。保留完整分析輸入，限制只作用於長條像素包絡及可見文字量測。
- Gate D：focused 3/3、[128 欄與 DATA-G04 Core](benchmarks/phase_g/crossfinal.txt)、[原生操作](benchmarks/phase_g/native_history.csv) 通過。最終關閉 BASIC_S_NATIVE_PROBE，完整建置 [Release 103/103](benchmarks/phase_g/testgRelease.txt) 7.39 s、[Debug 103/103](benchmarks/phase_g/testgDebug.txt) 7.12 s。MSVC ExploratoryStatisticsTests 的 CL.command.1.tlog 已查到 /D NDEBUG 後接 /UNDEBUG。Release 為 build_pr120/Release/BasicS.exe，SHA-256 AF26ED85D893AC01C4CE17B8EC9009F3B3B7C16865E9B770E7682BE7B099AB17。勿交付 BasicSNativeProbe.exe。
- Gate E–H：[Dashboard 提案、圖片與互動原型](MULTIVARIATE_DASHBOARD.md) 待確認，未改造正式 Dashboard。追溯 ADR-G09、G10，G-D1–5、G-P1/2。外部支出 NT$0。
- 後續優先實機確認矩陣，尤其大型多系列與分組的 250000 對齊值限制、冷重建、映射視窗同步驗證、散點負荷、識別碼誤判、舊圖種相容性與動態切換。GUI 自動化尚未涵蓋所有組合；不以 103/103 代替。

## Gate C.3–C.5 • 2026-12-12 最新 Hotfix 續作位置

使用者驗收 **FAIL**，Phase G 未結案。此節取代先前執行檔與回應性結論。[完整矩陣及未驗證項目](PHASE_G_CROSS_WORKSPACE_AUDIT.md) • [BENCH-G06 原始數據說明](benchmarks/phase_g/NATIVE_PROBE.md) • ADR-G11。

- 48 次一般操作 P95 339.61 → 84.36 ms。折線與散點互動預覽降載，未更改資料或統計引擎。播放 Paint 開始間隔中位數 17.06 ms，未驗證 DWM。使用者實機需重新測試。
- [Focused 5/5](benchmarks/phase_g/focused_ui.txt)， [Release 103/103](benchmarks/phase_g/uiTestRelease.txt) 與 [Debug 103/103](benchmarks/phase_g/uiTestDebug.txt) 完整建置及回歸。BASIC_S_NATIVE_PROBE 已關閉。交付 build_pr120/Release/BasicS.exe，SHA-256 09D21032CEB5D1D5012E4EF83F06B9D164655B73D353D074F10F77A6EC0AD9AA。另用原生外部控制驅動此檔匯入及按鈕測試。
- 尚待改善：綁定對話框與交易驗證最長採樣排隊 887 ms，單格 Apply 433 ms。優先追查 StandaloneDatasetChartDialog::ReadCandidate 與 LiveDocumentController::CommitTransaction 的同步驗證，保留原子性與失效拒絕。繼續前先收集使用者實測。無新增外部依賴或付費支出。

## 2026-12-12 — Accepted with Known Limitations

User acceptance of the latest Release supersedes the earlier closure decision only. Preserve all measured outcomes and pending checks. Follow up separately on message queue latency during binding, large Apply latency, grid scrolling regression, large scatter rendering and long-run resource stability. No pending test promoted to PASS. These issues do not block H.
