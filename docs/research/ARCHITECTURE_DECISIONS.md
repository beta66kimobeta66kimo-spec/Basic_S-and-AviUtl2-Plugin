# Phase F architecture decisions — proposals awaiting user confirmation

Evidence hierarchy: [AUDIT-F01](EXISTING_ARCHITECTURE.md), local BENCH-F01/F02 raw results, [DATA-F01–03](DATASET_REGISTER.md), then external references. Theory is not a substitute for Basic_S measurements. No production engine or persistent schema adopted by this document.

## ADR-F01 — URDM: preserve logical authority, separate read access

- **Problem:** heterogeneous values/statuses/identity already exist, but consumers traverse row/cell storage and snapshots copy owned data. A new engine must not create a second writable truth.
- **References:** REF-CODD-1970 (data independence); DOC-ARROW (physical typed buffers); AUDIT-F01 (Registry revision/draft/Workflow authority).
- **Candidates:** replace Registry with an external database; extend existing model; keep Registry with storage adapter/read cursors.
- **Proposed choice:** retain DatasetId, row/column stable IDs, revisions, lineage, category ordering, units and richer status enum in Basic_S. Introduce a read-only column/batch view under that authority in a future approved implementation. Mutation remains an optimistic revision-checked transaction. Keep source lexemes/provenance when type conversion is ambiguous.
- **Evidence:** BENCH-F01 at 1M: TypedDataset physical snapshot+edit median 351.616 ms versus 1.830 ms for the minimal shared-chunk candidate. This identifies copy pressure, not proof an entire Registry transaction will achieve that speed.
- **Rejected now:** external SQL NULL as a universal missing/error representation; arbitrary int64 IDs or decimal prices silently converted to double; wholesale schema replacement.
- **Local contribution:** defining the adapter boundary against Basic_S's existing contracts and measuring candidates. Logical/physical separation is established prior art, not original invention.
- **Limits:** benchmark statuses only valid/missing; no full Registry/Workflow adapter prototype, concurrency proof, or schema migration. UI owner-data virtualization alone does not resolve memory use.

## ADR-F02 — HCD: evaluate shared column chunks, retain flat scan path

- **Problem:** scan locality conflicts with cheap edits/history; chunking can add overhead.
- **References:** REF-CSTORE-2005 (read/write tradeoff), REF-ROWCOL-2008 (layout vs execution), REF-X100-2005 (batch inspiration), DOC-ARROW. REF-COLUMN-2013 is background metadata only, not technical implementation evidence.
- **Candidates:** keep row/cell structure; compact rows; flat columns; deep-copied chunks; COW column chunks; Arrow buffers; DuckDB storage/query engine.
- **Measured evidence:** at 1M rows, compact row numeric scan 3.728 ms, flat column 2.399 ms; chunks 4096/65536/262144: 6.617/4.353/3.924 ms. **Chunking alone was slower** in this accessor-heavy harness. COW 65536 snapshot+edit requested ~2.164 MB versus ~384 MB for baseline deep copy. The mixed representation is not fully feature-equivalent to production.
- **Proposed choice:** next prototype shared immutable chunks (initial 64K rows, tunable, not universal optimum), with contiguous spans inside each chunk so the scan kernel avoids per-cell division/lookup. Copy only touched chunks; snapshot ownership and history retention remain explicit. Use flat column staging for analysis if measured materialization cost is worthwhile. Retain compact row/delta editing as a candidate for write-heavy workloads.
- **Do not yet select:** an Arrow/DuckDB dependency solely from these local layout timings. External library adapter/build/semantic tests are a separate selection gate. No need to implement a full database, compressor, join optimizer or novel storage engine from scratch.
- **Local design:** small COW benchmark with std::shared_ptr and ordinary vectors; no claim that its implementation comes from C-Store or Arrow. No external code copied.
- **Limits:** dictionary-friendly short text; no high-cardinality strings, sparse edits over many chunks, concurrent history eviction, compression, index maintenance, crash recovery or spill measured. Chunk sizes are **row counts**, not byte budgets; wide columns need byte-aware chunk caps.

## ADR-F03 — AREM: bounded cooperative scheduling, application-owned budgets

- **Problem:** UI needs responsiveness; unbounded analyses/nested pools can consume all memory/threads. Hardware has heterogeneous cores; logical CPU count is not a performance guarantee.
- **References:** REF-AMDAHL-1967; DOC-TBB arena concurrency/priority; DOC-DUCKDB-MEM; REF-CHAN-1983 abstract numerical warning.
- **Candidates:** synchronous only; fresh threads per operation; bounded shared pool; oneTBB; independent library pools; full custom resource framework.
- **Evidence:** BENCH-F02 1M fixed-chunk reductions: 2/4/8/12-worker speedups 1.899/4.095/3.450/3.566 relative to pool-1. 10K has one 64K chunk: adding workers cannot create useful work, and 8 workers was slower. Observed efficiencies above 1 reflect cache/frequency/noise/baseline effects; they are not proof of superlinear algorithms. Active hardware/background load was not controlled.
- **Proposed choice:** initially 2–4 analysis workers with an explicit per-session budget and serial fast path for small workloads; this is a conservative **policy proposal**, not a universal tuned threshold. Each task reserves input/output/scratch estimates before admission, batches report progress and check cancellation, and results commit only if source revisions still match. One shared scheduler must coordinate library worker counts; nested calls inherit budget rather than spawning another full pool.
- **Library decision:** prefer evaluating oneTBB over building a general production scheduler if adapter costs/behavior are acceptable; local std::thread pool only demonstrates bounded execution, not a TBB performance comparison.
- **Memory policy proposal:** retain an OS/UI reserve, cap simultaneous working sets and temporary disk use, reject or queue work lacking a credible bound. Spill only through an engine with explicit supported operators (e.g. DuckDB) or narrowly scoped streaming transforms; do not pretend chunking alone makes global sort/join out-of-core.
- **Cancellation/cleanup:** cooperative stop with bounded chunks; temporary outputs owned by task; canceled work never replaces Registry contents. Use generation/revision tokens for latest-request handling. Crash cleanup needs a manifest and quotas, not wildcard deletion.
- **Limits:** only pre-requested cancellation measured; mid-task latency, UI event latency, task priorities, competing analyses, affinity, NUMA, false-sharing ablation and hardware bandwidth counters remain unverified. Explicit SIMD not enabled/verified; compiler optimization does not prove vectorization. General float variance needs independent error tests before parallelization.

## ADR-F04 — external technologies are optional, role-specific

Sources: OSS register plus REF-DUCKDB-2019. Arrow: candidate interchange/buffer layer; DuckDB: optional analytical join/group/sort backend; SQLite: candidate catalog/transaction metadata (probe only); oneTBB: scheduler candidate; HDF5: later scientific tensor interchange; Eigen: later numeric kernels; Polars: independent research comparison/FFI option. None is a universal replacement for TypedDataset. Actual Windows build times, dependency sizes and engine performance must be measured for a pinned selected subset before adoption. Exclude broad dependency installation now because it provides no decision-specific evidence and increases packaging scope.

## Pure Data Workspace minimum viable implementation plan

### Phase G checkpoint — ADR-G01 immutable compatibility snapshot

**Subsequent ADR-G03:** [production row-COW contract](PHASE_G_STORAGE_CONTRACT.md) supersedes the initial unconditional deep-copy capture below. It records actual sharing, escaped-reference protection, 256-row copy granularity, continuous column projection, serialization compatibility, measured evidence and remaining fallback/resource limitations. No new external dependency or unread literature is claimed.

ADR-G02 (incremental, not full gate acceptance): exact Int64/Boolean and explicit Invalid status use TypedDataset schema 3, retaining schema 1/2 readers and the existing signed payload slot. See [typed schema contract](TYPED_DATASET_V3.md) for compatibility, parsing rules and limitations. Rejected approach: storing all numbers through Float64, which loses integer identity above 2^53. No dependency or mathematical estimator change. Evidence is in TypedDatasetTests, DataImportModelTests and DatasetRegistryTests; remaining adapters must be verified before full adoption. This is local design/implementation, not attributed to an unread paper.

Problem: raw Registry record pointers cannot survive replacement/deletion, and revision numbers alone can be reused by Undo or delete/recreate. Basic_S-specific implementation adds a detached `DatasetReadSnapshot`, with one legacy deep copy on capture and const shared ownership on handle copies. Snapshot-aware publication checks ID, revision and input content on the Registry owner thread before using existing transactional Replace. No worker may mutate Registry directly.

Alternatives: retaining borrowed pointers was rejected for lifetime safety; changing all canonical storage immediately was rejected before a tested COW adapter exists. This incremental adapter does not eliminate initial capture cost. No external library or external algorithm implementation was added; architectural context remains ADR-F01/F02 and the existing reference register. No new literature is claimed read for this checkpoint.

Evidence: `DatasetRegistryTests` covers lifetime, alias-safe const sharing, cell/row bounds, stable column lookup, stale/reused revisions, chart-free history and serializer round-trip. The no-pipeline Replace path avoids copying unrelated records; no speedup magnitude is claimed before a production benchmark. Pipeline candidate rollback remains in place. Limits: no chunk COW, memory budgeting, scheduler or full Pure Data Workspace yet. See `PHASE_G_INTEGRATION_REPORT.md` for current verification state.

1. **Authority/read seam:** expose Registry-backed dataset listing and read-only row/column/batch access; preserve stable IDs and revisions. Acceptance: chart-free open/list/read, stale-reference rejection, existing chart/Workflow regression.
2. **Import plan:** encoding, column type/unit/status mapping, source/raw lexeme retention and preview before atomic commit. Acceptance: DATA-F01–03 complete row/cell equality; ambiguous quarter labels stay labels; invalid/unsupported conversions fail visibly. Decimal/int64 extensions require a separate schema decision; do not silently round them for MVP.
3. **Independent Dataset Workspace:** reuse owner-data grid and draft/apply, column inspector, multiple dataset list; no chart required. Acceptance: keyboard/IME, missing status, undo/redo, revision conflict and large-table viewport behavior.
4. **Storage pilot:** implement one batch-read adapter and one chunk-backed candidate behind existing authority, only after approval. Compare actual Registry draft/Apply/history peak RAM and operation parity, not only this microbenchmark. Keep fallback until equivalent.
5. **Background operations:** bounded filter/transform first; cancellation/progress and revision-checked publication. Sort/join may use a selected mature backend after adapter/spill tests. Acceptance includes allocation-failure/cancel atomicity and UI latency.
6. **Persistence/export:** retain current .bspj schema initially; verify current save/open exact supported types. Any large-data persistent backend/new format requires a separately approved compatibility/migration design. Export schema+status/provenance alongside formats that cannot encode them alone.

Future biostatistics: explicit observation units, category/ordinal semantics, missingness reasons, stable cohort lineage and reproducible statistical settings; no automatic imputation. Multidimensional/biomathematical work: typed tensor views and units linked to Dataset IDs, optional HDF5/Eigen adapters, sparse/dense cost models and independent numerical validation. These are extension directions, not implemented features or new mathematical results.

## ADR-G04 - Bounded background analysis and data workspace (2026-12-04)

Problem: pure data editing needs independent navigation and cancellable analysis without transferring Registry authority to workers. Decision: reuse the existing document transactions, owner-data ListView and statistical implementation; a small bounded executor owns immutable read snapshots, with owner-thread generation checks before displaying results. Workers never receive HWND or mutable Registry. No external library was introduced, and no new numerical estimator is claimed.

Alternatives: detached per-click threads were rejected for unbounded resources/lifetime; a new independent data model was rejected because it duplicates canonical authority. A full AREM scheduler or third-party execution backend is deferred pending actual operation evidence. The existing compensated-sum/variance implementation is reused, not newly attributed to an unread source. This implementation is Basic_S integration of conventional scheduling/snapshot techniques, not a claim to invent them.

Evidence: DataTaskExecutorTests (priority, admission budget, cancellation, shutdown and exceptions), DatasetStatisticsTests (high-offset variance, cancellation, invalid/missing counts), TypedDatasetTests (multiple readers and retained versions), PhaseGPublicDataTests (production chart-free round trip of DATA-F01/02/03). See PHASE_G_INTEGRATION_REPORT.md for exact runs. Limits: estimated memory, non-interruptible validation/sort, no background transformation publication yet, GUI acceptance and long-duration performance pending. This decision does not close G.3 or G.4.

## ADR-G05 - Unified main-window workspace host (2026-12-05)

User approved a shared main window with independent workspace modules. The Data content is now a correctly created child window, lazily retained across mode switches; no SetParent conversion and no docking framework. Main Editor remains the host and owns project/menu/appearance commands. Data content retains its Registry presentation snapshot and delegates all writes through the shared LiveDocument. Native modal tools are owned by the main window so pending drafts cannot be bypassed by changing modes.

Why: reuse verified Data controls and transactions, avoid separate top-level workspace lifecycles, and preserve selection/scroll/focus without rebuilding controls. Main Editor visible-control state is restored after switching; hidden chart playback pauses rather than consuming idle presentation wakeups. Return resumes playback only if the document revision is unchanged. Existing Workflow and Mind Map auxiliary windows remain because their canvas/controller and timer ownership need dedicated migration; Dashboard already uses the main preview. Statistics remains existing pages/dialogs. See the integration report for migration matrix.

Evidence: current C++ integration and incremental build; actual GUI switching, IME/DPI, handle/GDI soak and frame pacing remain MANUAL PENDING due to Computer Use foreground failure. No external library or algorithm was used. This is Basic_S-specific integration of conventional child-window hosting, not a new architecture research claim. It does not imply all Phase G gates are complete.

## ADR-G06 - Research workspace information architecture (2026-12-05)

Problem: child-window hosting alone left Visualization as the apparent global hierarchy, Data commands undifferentiated, and drafts/analysis hidden behind modal tools. Baseline: user-confirmed UI-G-REF-01 (`docs/design/UNIFIED_WORKSPACE_UI.md`), together with UI-G1–UI-G7 functional requirements. This is user-supplied design direction, not an external academic source or a claim of wholly original visual design.

Decision: keep existing Win32/Core authority and add persistent global mode navigation, contextual Visualization navigation, and Explorer / table / Inspector roles. Use native inline editing for IME and focus, existing DatasetTableDraft parsing, snapshot-checked Registry publication and explicit Apply/Discard. Keep advanced operations in the established editor while central interaction is incrementally extended. Per-dataset drafts survive mode/tab changes; unresolved drafts block project lifecycle commands. Worker results require matching selection generation and document revision before display. Cleanup candidates require unchanged document state and no pending drafts before review/publication.

Rejected alternatives: another UI framework, duplicate canonical datasets, fake ready Statistics mode, forced SetParent migration, or a new full prototype application. Workflow/Mind Map remain auxiliary pending independent lifecycle migration. Existing shared native component rendering owns dark/light header and menu surfaces; native input/navigation behavior is retained.

Evidence: production source and focused build/tests recorded in PHASE_G_INTEGRATION_REPORT.md. No benchmark is used to imply visual fidelity; no additional dependency or externally researched algorithm was adopted. Limitations: exact image parity, actual white-region reproduction, tab/Inspector animation completeness, DPI/IME interaction and resource soak are pending. User-reported white regions supersede any earlier implied visual acceptance.

## ADR-G07 — Bounded import and exact content-based inference (2026-12-06)

Problem: DATA-G04 took 66 s in the user's Debug GUI; IDs/integers became Float64 and dates became Category. BENCH-G03 initial Core evidence places most cost in parsing, inference and construction, while COW snapshot cost is below 1 ms. Evidence scope and instrumentation limitations are recorded in `benchmarks/phase_g/IMPORT_README.md`; this is not a reproduced GUI end-to-end result.

Decision: reuse the existing parser, typed model, shared AREM executor and owner-thread transaction. Remove duplicate candidate building and parsed-table copies; avoid per-character vector-bearing temporaries; use hashed category lookup while retaining deterministic source-order category IDs. Workers perform bounded I/O/parse/candidate building with cancellation, never Registry/UI mutation. A changed selection cancels the old job and waits before constructing the newest candidate. No new scheduler/library or ownership authority is introduced.

Auto types follow token content, never header names. Integral tokens use Int64; true/false use Boolean; leading zeros and unsafe integer/decimal mixtures remain Text. ISO-looking date/time values stay Text until calendar/timezone semantics are implemented. Existing statistical extraction/group aggregation accepts Int64 only through the established exact Float64 analytical bound (±2^53); outside that range it fails visibly without changing canonical integers. Estimator formulas are unchanged. The known alternative—silently treating all identifiers as Float64—was rejected for precision and identifier loss. Manual overrides remain explicit.

Persistence acceptance found the old generic 10K collection bound applied to Dataset rows. Use a Dataset-specific 1M bound, retaining the 64 MiB project limit, existing wire fields/schema and a pre-allocation minimum-bytes check. Larger projects may be safely rejected by older readers with the former bound. This is a capacity-policy correction, not a new persistence format or out-of-core engine.

Attribution: Basic_S-specific integration and local measurements, using existing C++/Win32 facilities and prior AREM/COW decisions. No external algorithm/library or new paper was adopted in this correction. Limits: admission budgets are estimates, validation is not internally cancellable, Date/DateTime import and some chart-only Int64 consumers remain incomplete; actual GUI elapsed time, responsiveness and frame-pacing require runtime acceptance.

## ADR-G08 — Registry consumer snapshots and exact analytical projection (2026-12-06)

2026-12-12 binding flow. Explorer passes the selected stable Dataset ID directly to chart settings. Visualization can also open project Dataset management directly. Both paths stage mapping before starting the document transaction and reject a stale document revision. Cancelling the mapping discards the entire pending manager transaction. A different source starts with fresh chart state to avoid carrying filters, labels or operations across unrelated schemas. Same-source settings reuse the existing mapping. The DATA-G04 Release check in `benchmarks/phase_g/chart_binding_verified.txt` verified the edited chart value, undo/redo binding IDs, disk-restored mapping and 100,000 aligned source rows.

Problem: newly inferred Int64/Boolean exposed Float64-only consumers; Transform preview showed blank values and first-letter headers. Registry changes from another workspace could leave a main-chart presentation snapshot stale. Default mapping repair could silently choose a different column after removal.

Decision: retain the existing LiveDocument history/revision mechanism and DatasetRegistry authority. Refresh bound main-chart snapshots from Registry at the shared commit boundary. Keep stable Dataset/Column IDs; reject invalid mappings rather than implicitly selecting another column. Explicit Dataset switching may choose an initial mapping. Unbound import/derived creation never requires a chart. Reuse the existing Dataset manager and shared transformation route instead of introducing another data controller.

Use shared `ExactNumericProjection` only for analytical/rendering consumers (Float64 or Int64 within ±2^53). Keep canonical integers and identifier/group text exact. Reuse `FormatDatasetCell` and the editor's `ParseDatasetCellText` for display/filter inputs. Adaptations do not change estimator formulas, category IDs, rows or source column types. Unsupported projection fails visibly. Shared chart presentation enforces a 250,000 projected-value admission policy, including grouped matrix expansion; this is a conservative Basic_S policy, not a measured hardware-independent performance threshold.

Transformation preview and Data Workspace publication use the existing AREM executor with COW snapshots, a bounded admission estimate and owner-thread revision/draft guards. Cancellation discards publication; current evaluator loops are not universally preemptible. The synchronous prefix-schema path and actual GUI response time remain limitations. Preserve strict persistence validation: broken chart bindings are not persisted as new placeholder records in this change.

Alternatives rejected: Float64 coercion of all data, per-workspace authoritative datasets, silent column remapping, automatically creating charts on transform/import, or another event bus/framework. Evidence: `PHASE_G_CROSS_WORKSPACE_AUDIT.md`, focused tests, and DATA-G04 Core integration runner (`cross_workspace_evidence.cpp`); final build/run verdicts are in `PHASE_G_INTEGRATION_REPORT.md`. Attribution is local Basic_S integration using existing C++/Win32 and earlier COW/AREM decisions. No external research/dependency was newly adopted; no academic originality claim or invented citation.

2026-12-12 verification amendment: the full DATA-G04 source + derived Dataset + chart snapshot exceeded the former 64 MiB project cap at 67,108,871 bytes. With a synchronized 128 MiB reader/writer cap, the complete encoded record measured 122,605,661 bytes and round-tripped. Preserve project schema 24 / Dataset schema 3; this is capacity policy, not a new format. Older readers may safely reject these larger files. Keep the bounded limit and malformed/count checks; duplicated snapshot storage remains a documented limitation rather than being silently optimized through a format change. A >128 MiB decode regression verifies pre-parse rejection. This amendment supersedes ADR-G07's 64 MiB capacity statement for the new build.

## ADR-G09 — Chart mapping, role hints and render-only reduction (2026-12-12)

Problem: complete mixed-type imports were not consistently selectable for analysis or additional series. A repeated paint still measured 100,000 category strings. DATA-G04 evidence and limitations are recorded in PHASE_G_CROSS_WORKSPACE_AUDIT.md.

Decision: keep Registry and stable IDs, update the candidate chart, bindings and dashboard on Workspace history changes. Existing dialog selects axes, additional measures and an optional partition. Invalid selections stay visible for repair. Derive role hints from existing metadata and conservative naming conventions. Physical type remains authoritative for exact conversion. A name alone never changes storage. Reject unsafe analytical Int64 projections. No schema change. Automatic role recognition can be wrong, and user-defined persistent roles would require a separate migration decision.

A/B evidence: reducing bar primitives alone left the median above 3 seconds. Measure exactly the category labels that can be drawn. When there are over four bars per pixel, at rest only, retain signed extrema in each screen column for a single unstacked non-histogram series. This changes overdraw/alpha appearance and cannot convey within-pixel distribution. Full data determine axes, row selection and statistics. Multi-series, active partial reveal and histogram geometry retain their original precision. Reject raising the projection cap or sampling analytical inputs. No new dependency. Limits: cold projection remains synchronous, scatter still draws each point, dense grouped layouts may exceed the aligned-value budget.

## ADR-G10 — Proposed multivariate Dashboard (PLANNED, 2026-12-12)

Problem: fixed card layouts alone cannot guide bounded exploration. Compare eagerly duplicating full chart data, embedding a separate dashboard engine, and generating lightweight specifications over shared Registry snapshots. Prefer the last for stable identity, cancellation and reusable projections. G-D1–5 and G-P1/2 inform layout, linked filters and partial specifications. The budget and transaction rules are local proposals. See [design and H1–H4 trials](MULTIVARIATE_DASHBOARD.md). Single-chart DATA-G04 timings justify explicit budgets, but do not predict 50-panel performance. No production Dashboard redesign or persistence changes until design approval.


## ADR-G11 — Versioned interactive preview and validated publication (2026-12-12)

BENCH-G06 reproduces redundant full projection on style/resize/navigation, despite the earlier warm bar benchmark. Keep Registry authoritative, retain one interactive projection slot per main window and reuse the bounded AREM executor. The key includes session revision, bound dataset ID and revision, source, mapping, grouping, filter and operations. A worker only touches its COW input and private result. Timer 44 polls only pending work, is stopped on hide or destruction, and never passes HWNDs into the worker. New demand supersedes older work. Cancellation invalidates delivery, it cannot interrupt every inner loop. A running projection must drain before the next is admitted. The chart is cleared while pending to avoid stale values. This can briefly show an empty preview.

A separate synchronous validation remains mandatory on Apply. LiveDocumentController promotes only the exact normalized private record validated in the editor probe, after Workflow validation. Retain fresh live history IDs and observers. Never publish a mutable unvalidated draft or preview surface. Verify stale chart normalization, deleted binding rejection, Undo/Redo and file round trip. Avoid new schema, alternate storage or bypass flags.

Basic_S local rendering decisions: reduce large interactive animated line segments by first, ordered min/max and last per consecutive X pixel run. For dense opaque scatter markers, share a bounded grid cell within a series. This can hide overlapping points and does not encode frequency. Both are preview-only; do not infer counts from marker density. Existing full projections, histograms, formal analyses and export detail are unchanged. The 60 Hz playback path uses the elapsed clock with a shorter timer wakeup because a 17 ms timer frequently waited two scheduler ticks. The extra wakes cost CPU. See BENCH-G06 for actual intervals and remaining stalls. No external dependency or new statistical algorithm.


## ADR-H01 · 2026-12-12 · 無圖表分析與封閉生命表

分析需脫離圖表 LOD，並能核對資料來源。沿用 Registry 快照、AREM、TypedDataset 與實體衍生表，排除重新建立資料庫、以圖表點列運算、在專案格式內提前加入自動分析圖。H-Q7、H-MOM 提供估計慣例，H-CDC、H-WHO、H-ONS、H-ACT 界定人口表與設限分析差異。Basic_S 自行實作角色契約、數值核、版本檢查與匯出。H-V1 支持已測的三種輸入與五組映射，尚無公開人口表複驗或跨硬體效能結論。未確知尾端人年時拒絕完整餘命。H-UI1–3 僅借鑑流程。正式模式等 H01 設計審查，分析規格持久化及跨面板篩選另議。見 [架構及限制](PHASE_H_STATISTICAL_ENGINE.md)。

## ADR-H02 · 2026-12-13

為避免各工作區複製相同分析表，選擇 Registry 結果表加版本化附加欄位，排除並列分析資料庫與每圖重算。H-V1、H-V2、H1 保存測試見 [契約](ANALYSIS_PERSISTENCE.md)。即時分析採明確手動重算，保留最後成功版。Fixed 缺歷史輸入時只保證原結果與規格可還原。使用者確認的 H01 布局保留單一主窗。

## ADR-D02 · 2026-12-13

沿用既有 DashboardState、slot、timeline、CommitDocument 及 PreviewProjection。依 G-D1、G-D3 的共享條件及配對概念，自行設計規則式分頁，明確確認測量角色後建立。原布局、輸出及驗證器共用固定容量與分割線，最多五張。若只提高容量會令卡片重疊或無法匯出，保留拒絕路徑。自由座標及研究分頁需同步更動投影可見性、命中、匯出、動畫、歷史與格式。詳見 [D.1–D.2](H2_DASHBOARD_INTEGRATION.md)。

### H3-MATH-01 · 2026-12-13 · CONDITIONAL

為避免影像簡化資料流入統計，模型只讀 Registry 版本快照，公式共用 FunctionExpression 與 AREM。H3-R-GEO、H3-R-HYP 提供機率語意。H3-BOOST 是特殊函數候選，只查閱文件，未驗證安裝、散布及建置成本，因此未加入依賴。有限離散支撐選雙向累積換取反覆查詢成本，限制見 [數學基礎](MATHEMATICAL_FOUNDATION.md)。留待實測決定是否替換既有極端尾端計算。

### H34-ADR-02 · AI Readiness 與正式公式交易 · 2026-12-13 · CONDITIONAL

問題：未來 GUI、Workflow 與自動呼叫端須共享版本、估計方法與寫入邊界。決策為保留 Statistics::Specification / Result、Research::Definition / Preview / Report、Hypothesis / TestResult 的型別契約，避免另建 Registry、GUI 專用求值器或以提示文字執行任意命令。此為專案設計，沒有 LLM、網路或 API 依賴。

- basic.formula.v1 以 Dataset ID、Revision、穩定 Column ID、x/y/z/t 槽位、型態及單位、缺失規則、輸出 ID 與數學性質重建。既有非公式 lineage 不遷移。沿用 schema 26 的 lineage 配對，以版本化 transformationId 編碼，使用經典 locale、17 位精度、寬字元碼元與帶引號的 ID。低於 26 的相容寫入拒絕。舊版 26 應用不認識這些語意，不能保證舊程式重新寫入仍可同步。正式發布前需補相容性標記或升版。
- 呼叫端傳入 Registry 副本與規格，Prepare 透過 AREM 產生隔離候選，回傳 Ready/Invalid/Budget/Stale/Cancelled、列數、缺失、單位未核對及時間。output 只讀。預覽不具寫權。apply 必須由 owner thread 在權限判定後明確指定 allowWrite，副作用為 AppendColumn 或 CreateDataset。Denied、Conflict 與 Applied 可機讀。這個布林值只是一道呼叫端契約，不構成身分驗證。提交前覆核整份 Registry（包含版本重用及無關變更，可能保守拒絕）。以 CommitDatasetRegistry 接續圖表綁定及 Undo/Redo。取消可阻擋發布，並非所有資料建構迴圈都可立即中止。
- 操作紀錄為來源 lineage、文件歷史與呼叫端 Report，尚無持久執行稽核、跨程序規格、角色授權或全域診斷字典。無法解析模型 ID 時拒絕。任何未來 AI 呼叫必須走同一預覽及提交路徑，外部資料傳送與額外費用仍需獨立授權。
- Live 依公式欄位拓撲順序更新，最多 256 個節點，拒絕缺欄、型別異動與循環。比較相關欄值及 Row ID，未變更略過求值，仍有線性比較成本。Fixed 保留輸出及計算時來源版本，不承諾保留原始樣本歷史。跨資料集僅支援單一來源投影成獨立表，未提供多來源隱式配對。Live 不接受既有分析表或轉換管線輸出為來源。
- 本地驗證入口 tests/ProbabilityModelTests.cpp，數據見 [H.3–H.4 驗證](STATISTICAL_VALIDATION.md)。

### H34-ADR-03 · 2026-12-13 · 已確認設計後的原生整合

- DataWorkspace 的 ResearchPad.inl 是 WS_CHILD 子頁，進入時隱藏原 Data 控制項，離開後還原。公式繼續採 basic.formula.v1。Preview::stage 移交隔離候選，LiveDocumentController 的 Prepare/Commit 仍是正式文件發布點。stage 成功本身不代表交易成功。沿用 AREM、停止權杖、版本與完整內容覆核。不把分析或公式傳給外部服務。
- Statistics::Methods 同時提供 mean.z.v1、proportion.score.v1、variance.chi2.v1。使用 H1 既有帶方法 ID 的資料欄編碼，加入變數、虛無值、σ、信賴水準、方向，未支援方法的讀取端應拒絕或明示不可還原。單欄分析由 ResearchInference.h 執行，未將顯示投影當樣本。詳見 H34-INF-01。
- DashboardLayout::Research 延用既有 placement 整數欄位，單位為畫布百分之一。每頁四張、最多五十張已保存圖表。用 slot/4 決定頁面，目前頁面可見性隨文件保存並進入歷史。舊五圖預設保持原比例。新增研究布局需要本版 schema 26，低版本拒絕降存。過去同號版本並不保證理解新列舉或公式語意，仍需版本遷移決策。
- ResolvedChartPresentation 對數值 X 改以列序位置對應已建立的類別，保留 Row ID 與數值欄位身份。數值文字以 to_chars general 17 處理，顯式 mapping 由原驗證器一次驗證正常資料，錯誤時仍區分非法資料。無直方圖直接返回，避免完整物件副本。沒有更動原始樣本或精度，亦未建立第二份資料權威。

### H34-ADR-04 · Project ICIA binding (schema 27)

Half-life has one project source, independent of imported rows. Keep its parameters, time unit, three ordinal ratio labels and ordered pins in DatasetConsumerBindings, which travels with EditorStateSession history and document snapshots. This avoids making an HWND the owner or adding another registry. A pin holds absolute XY, visibility, lock and an increasing ID scoped to the saved model. Ratio locations are derived from current parameters. History rewinds the ID allocator too, so external references across abandoned history branches are unsupported. No implicit rebinding to Dataset columns. Reject invalid models and downgrades that would discard changes. Older projects open with default model and no pins. Probe Undo/Redo now operate on the document. This binding is specific to the analytic half-life view. Other charts still need explicit source and version references before sharing markers.

### H34-ADR-05 · ICIA shared source and project annotation boundary

Schema 27 represents a single half-life model, three label ordinals and fixed pins. It cannot distinguish a card ID, XY columns, result identity, semantics or a dynamic condition. Schema 28 adds a bounded ProbeCollection to the existing document consumer bindings, leaving the typed dataset schema and old half-life binding intact. Read 27 as empty chart annotations. Refuse downgrade if it would discard the new collection or allocator. A chart key is main, card:<stableId>, life:<analysisId>, normal (parameter bits in source ID) or decay. Fixed anchors carry absolute coordinates, conditional X/Y and ratios re-evaluate on inspection. Ratios refer to the positive maximum, not a probability. User ticks annotate markers rather than changing model units. IDs are scoped to a document history branch. Changes use LiveDocumentController, never a Registry mutation. PrepareTransaction detaches prior references on source loss, incompatible type/unit, XY rebind or card removal. Undo restores prior references. No inheritance to another chart ID. Remove and recreate inside a single transaction without a change of ID, type or unit cannot be distinguished by this check.

ChartProbe.h implements a host-independent query and edit contract. ChartProbe.inl resolves canonical sources for a shared modal inspection of applied charts. This avoids using screen LOD for numeric results. The existing chart renderer and its general-purpose exports are unchanged. Explicit line-only interpolation and right-continuous steps require complete, strictly increasing X. Discrete data, life-table ages and scatter points never extrapolate. An unresolved filter, aggregation, multi-series or multi-dataset view is refused rather than probing the wrong population. Normal density uses the existing Probability::Model. Inverse PDF solves |x−μ| = σ sqrt(2 log(f(μ)/y)), with two roots below the peak and one at the peak. Half-life inversion follows the existing Math Pad model. No new dependency or external service.

The inspection surface holds complete numeric XY pairs, a per-pixel index into those pairs for mouse snap and one BGRA chart cache. Pixel collisions may choose one representative for hover only. Typed queries return every match in pages of 512. Dynamic guides are bounded to 128 hits and project markers to 512. WM_MOUSEMOVE uses only local state, plus a bounded 13×13 neighborhood for observations. Paint blits the surface and draws transient guides. PNG uses the cached surface and the existing EncodePngBgra. Marker changes can rebuild the surface and perform document validation. No persistent timer is added.

## H34-ADR-06 · Research board content and formula materialization (2026-12-14)

Accepted for integration testing. Schema 28 stores probes but lacks typed board content, annotation and stable row references. Reuse each card's existing mapping and DatasetRegistry binding. Schema 29 adds a content discriminator, Unicode annotation and optional stable row ID. Earlier cards default to Chart. Reject lossy downgrade, invalid row ownership and filters on non-chart content. The shared validator runs in both IO directions and Dashboard state validation. Note and Math display text only. Numeric cards pin a source row and follow its live value. Canvas zoom and pan are view state. Mixed-board SVG is refused to avoid silently exporting substitute charts. PNG composition and SVG parity require separate acceptance.

FormulaTransaction replaces every output row during full column materialization. Construct a fresh row store with reserved cell capacity, preserving provenance and identity, then swap after success. Retain COW for sparse edits. No alternate dataset authority or new dependency. See transaction29-summary.csv for the tradeoff. Full column output still scales with row width and count.


## H34-ADR-07 · Adaptive display bounds (2026-12-14)

The registry owns Source Data. Existing statistical specifications, inclusion and missing-value rules determine the Analysis Domain. Chart mapping and existing filters determine the Visualization Domain. Viewport bounds affect display and hit geometry only. Bounds never become filter predicates or an analysis input. No automatic outlier exclusion. Counts use inclusive limits on valid XY pairs. A corner counts once outside and in both corresponding directions. Missing pairs have separate diagnostics. Fixed numeric limits follow the source identity across revisions. Edits use a document transaction. Remove stale ranges upon incompatible source changes rather than rebinding to a replacement column.

Schema 29 cannot distinguish bounds from marker anchors. Schema 30 adds up to 128 source-keyed numeric rectangles to the existing probe collection. No sampled data saved. Legacy files default to full extent, downgrade with active bounds is rejected. Original line, linear and step queries share one viewport. Selecting an outside hit restores full extent through history. Bar charts retain their zero baseline and cannot opt into cropped ranges. Unsupported presentation variants and overlays require additional validation. No library or research algorithm added. Quantile presets, outlier suggestions, log/symlog, discontinuous axes, insets and linked ranges remain planned. Require reversible transforms, domain checks, hit-test and export parity before enabling.


### H34-ROLE · 2026-12-15 · shared measure and ordered comparison checks

A storage tag alone admitted identifier columns into formulas and probability fits. Use IsMeasureCandidate for explicit measurements, including direct callers and confirmed Dashboard candidates. Changing role alone invalidates a Live input. Opening an old definition does not rewrite its references. Fixed results remain historical. An incompatible Live recalculation fails transactionally. SuggestRole remains a suggestion, not a name-based cast. No new persisted type hierarchy.

DatasetRowPredicate is shared by FilterDatasetRows and FilterRows. Ordinal IDs compare by declared category order. Nominal equality compares known IDs only. Previous lexical ordering could change selected observations when category IDs were renamed. A legacy nominal inequality now returns an incompatible comparison diagnostic when evaluated. Existing saved results are not rewritten on load. Review and explicitly recalculate historic ordinal filters before relying on them. Dashboard viewports do not enter this predicate. See H34-PAIR and roleFiniteFull evidence.


### H5-ORDER / H5-PAIR · 2026-12-15

Supersedes the materialized-pipeline replay behavior in H34-ROLE. Opening a document previously called UpsertPipeline and could replace historical results before review. RestorePipeline registers saved definitions, checks references, output ownership and graph consistency, and respects saved output revisions. The application treats valid materialized outputs as snapshots on load and does not prove that saved values equal a fresh evaluation. Unmarked ordered category predicates require review before upstream revision changes. The existing lineage records carry the applied comparison policy. No new project schema. New files containing H.5 methods require a reader with corresponding method IDs to interpret their analyses.

Existing correlation functions and Statistics::Methods reused instead of a second engine. H5-JASP and H5-JMV informed discoverability and pairing options. Long-form output preserves pair-specific n and warnings rather than dropping unavailable pairs from a square display. H5-R and H5-S informed inference boundaries. H5-SM informs future explicit family correction. H5-TAU uses local merge counting. No foreign source incorporated. AREM admission estimates and pair-boundary cancellation remain active. Sorting within a pair is not preemptible.


## h5MatrixGroup · 2026-12-15 · statistical results and contrast scope

* Reuse the H1 specification codec, typed result table, AREM and immutable Registry source. Pair methods keep stable IDs. Algorithm v2 adds tail, deletion policy, masks and matrix outputs without changing Schema 30. Preserve v1 results. A plot-only heatmap would lose effective n and validity. Dense O(k²) storage at k≤32 avoids duplicating source rows. Use one correction family per saved analysis. No implicit positive-semidefinite repair.
* Group comparisons use the existing method registry. Factor identity stays typed. Response and control must pass exact numeric projection. The two-way contract stores factor A in group and [response,B] in ordered arguments. Friedman stores block ID in group and repeated fields in declared order. Independent samples cannot silently substitute for blocks.
* H5-TWO, H5-SS and H5-SS2. Sequential Type I depends on term order for unbalanced data. Type II adjusts for terms other than higher-order relatives, problematic when interpreting main effects under interaction. Type III adjusts also for interactions and needs defined contrasts and estimability checks. With balanced complete replicated cells use orthogonal marginal contrasts. Do not silently assign an SS type to unbalanced data. Defer a reusable rank-revealing solver, estimable contrasts and diagnostics. No regression engine introduced.
* H5-VAR and H5-WELCH are separate explicit choices. Do not infer post-hoc p from independent t tests. Tukey and Games–Howell require a validated studentized range and simultaneous intervals. No fallback disguised as those tests.
* Evidence and conditions in [validation](STATISTICAL_VALIDATION.md#h5matrixgroup). No document ownership change.

## h5DesignQR · 2026-12-15

Use independent, column-equilibrated Householder QR with column pivoting and implicit Q. Preserve prior method IDs and Schema 30. Numerical rank guard n·ε on unit columns and conservative κ₁(R)<10⁸, computed from triangular solves. κ₁(R) is a scaled diagnostic, not the SVD condition number of the raw design. SVD is a useful reference for rank-deficient or least-norm solutions. No verified SVD backend is linked, so non-estimable designs fail closed. No normal-equation inverse. Retain the pre-existing regression API and share the new design contract for incremental integration.

Range adjustments are model-specific and do not use AdjustFamily. Its Bonferroni/Holm/BH procedures remain reusable by explicitly specified marginal p families. Stable input roles use ordered ID vectors, revision and snapshot ownership. No new external dependency. See H5-QR / H5-RANGE and [numeric fixtures](benchmarks/phase_h/h5DesignQR/).

## H6-OLS · controlled initiation · 2026-12-15

H.5 boot evidence before H.6: 105/105 each configuration, 76 independent QR fields, 106 range/post-hoc comparisons, new method project round trips, native results and Undo/Redo. Existing h5MatrixGroup checks retained. No identified numerical or serialization blocker for a bounded numeric linear model. Unverified presentations do not count as accepted.

Reuse LinearModelResult and FitLinearModel, delegate to cancellable FitLinearModelChecked using the shared QR. The registered model.ols runs on the AREM input version. The history record uses existing fields, including matrices for identity-safe row results. Memory estimate includes the serialized per-row output burden. No project schema revision or replacement dataset authority. PredictLinear has no side effects. Native model details show the model ANOVA decomposition. GUI prediction entry and cross-workspace model routing remain pending. H.6 is limited to this initiation.

## 2026-12-15 · H6-MODEL · h6Model

Extend the H5 design QR and existing analysis registry. Reuse immutable inputs, stable column IDs, single complete-row mask, AREM admission, result tables, revision checks and document history. Explicit reference maps a unique imported label to its category ID once before submission. Text factors use exact values. Limit expansion to 16 predictors, one factor, first numeric squared, and first numeric × factor (or first two numeric). Reject aliased designs rather than select an arbitrary estimable subset. Center numeric design columns and recover raw intercept uncertainty via the triangular map. Avoid normal-equation inversion. For canonical GLMs use weighted QR with safeguarded likelihood steps, not independent model engines. H6-INFL and H6-LINK motivate definitions, local implementation and tests are independent.

Large fitted matrices used one field per number, exceeding the serializer collection limit at only a few thousand rows. Store large matrices as checked binary64 blocks within result payloads. Preserve old matrix reads and the project envelope. Older readers cannot be assumed to accept the new tag. Keep the 128 MiB file ceiling. A 100k-row run is not an unlimited history guarantee. Display projections read saved results without refitting. Reuse Spearman ranks within one immutable call only when all retained rows participate, otherwise recompute ranks for that exact pair. Reserve cache memory in the task estimate. No cross-revision cache or nested worker pool.

## h7KMNative · 2026-12-15

H.6 model-only Release and Debug 105/105 plus independent checks and failure tests enabled controlled H.7 initiation. This does not close all H.6 UX work. Reuse analysis fields by method ID. For survival.km, measures[0] is time, optional measures[1] a text/category stratum ID and group the event indicator column ID. They must be distinct. Event coding is explicit, never inferred from label ordering. Store step rows, risk counts, intervals, median, log-rank and diagnostics separately from population life tables. Retain analysis-time stratum labels and category identities in result metadata. The native view uses the saved steps for display and PNG. No linear interpolation. No generic chart semantics implied by a downstream dataset copy.

## 2026-12-15 · h7CoxBatch · H7-COX, H6-HC and bulk drafts

Cox reuses role parsing, design validation, complete-case selection, factor coding, expansion, QR and analysis history. For model.cox only, group identifies follow-up time, terms.event carries the indicator ID and terms.breslow selects ties. Preserve both in the method-specific record. No format changes for preexisting methods. Do not route Cox through the fitted-mean plots. Return log-coefficient intervals and hazard ratios in ordinary analysis tables. Descending order and risk moments avoid reconstructing the risk set per event. Model fitting remains O(n log n + iterations × n p²) with p bounded. HC uses already computed QR coordinates, no n-by-n hat matrix. Raw predictions use retained design terms, never current row ordering. Dashboard source selection now follows stable Dataset ID on revision changes. Lost source clears selection.

Pure Data Workspace Ctrl+V and context menu reuse the draft editor. Keep clipboard access on the UI thread. Worker owns text, a COW draft, cancellation and a generation number, never a window or registry. The old per-cell path copied a complete row for each target cell. Parse with the same strict cell rules, replace changed rows once, append populated rows, skip unchanged payloads including a signed-zero check. Only swap a fully validated rectangle. Suppress cancelled/stale publication. Large workspace Apply (>50,000 cells) and formula-backed edits reuse the existing background candidate transaction. Draft identity token plus live revision protect publication. Validate via DatasetRegistry::Replace before official commit, avoid a duplicate synchronous validation in this workspace. Other editor clients keep their original validation. Editing, parsing and committing have distinct boundaries. Cancellation of a running Registry replacement suppresses delivery but may not interrupt an internal validation loop immediately. The draft stays available after a failed background Apply. No changes to storage schema, history authority or project visibility.

## 2026-12-15 · H7-SURV / H8-EPI / batch editing

* Extend the existing fitted result with packed matrices, row keys and centering information. This avoids refitting per plot, uses existing model version and history, and leaves older fits without optional diagnostics readable. Prediction takes expanded covariates, rejects unsupported extrapolation, and has no prediction interval. Raw coefficient IDs remain stable. Current-source labels are resolved on result display and stale sources fall back to stored IDs. Derived results may occupy substantial project space.
* Reuse the method registry, two distinct column roles, serialized threshold, AREM, registry publication and history. Separate design-specific method IDs prevent case-control output from inheriting cohort measures. Same H1 fields, no project schema change. Native views consume saved outputs. Unsupported designs require a different model. ROC coordinates are stored in full, display merges identical pixels only. See STATISTICAL_METHODS_REGISTER H8-EPI.
* Reuse dataset draft and registry replacement. Serialize selected indices directly to bounded quoted TSV, no selected row dataset clone. Bound actual UTF-8 bytes instead of estimating from in-memory cells. Match UTF-16 transfer capacity. Copy encoding is still synchronous. Clipboard ownership is external and cannot be rolled back by document Undo. No second editor or global clipboard interception. See STATISTICAL_VALIDATION for limitations.

## H8-EPI2 · 2026-12-15

Use distinct registered designs rather than guessing causal or sampling assumptions. Reuse Descriptive ordered role IDs, threshold, existing AREM publication and persisted output matrices. No serializer change. Legacy diagnostic results may lack threshold matrices and remain readable. Stable category IDs identify strata. Presentation resolves current labels where possible without replacing identities. Native plots read saved result tables, not current rows. Show no forest when too many rows fit poorly. High-cardinality ROC sorting remains O(n log n) with O(n) stored cutoffs. Use a separate pure planning function because planning need not consume an observed dataset. No new binary dependencies.

### H.9 research only

R stats prcomp and hclust documentation excerpts (REFERENCES H9-PRE). Reuse complete-row selection and stable column identities. A pairwise-deletion correlation matrix can be indefinite. For centered X use XᵀX/(n−1) conceptually, optionally standardize nonconstant columns for correlation PCA. Prefer thin SVD on X with λᵢ=sᵢ²/(n−1), scores UΣ, loadings V. Compare signs up to reflection and repeated eigenspaces by subspace. Check symmetric eigensolve on small well-conditioned data independently. Never assume a general-purpose SVD from the existing QR. Euclidean versus Manhattan distances require explicit scaling and missing policy. Ward.D2 requires Euclidean input, no distance double squaring. At 100,000 samples a packed double distance triangle alone needs 39,999,600,000 bytes. Require resource preflight, cancellation and algorithm-specific memory limits. No H.9 implementation or numeric acceptance.

2026-12-16 · hConsolidatedBoard · Local decision H-MAT-01. Selective cleanup captures sorted unique source-row indices against one immutable registry snapshot, validates bounds, charges touched COW blocks and reuses cancellation, revision guard and existing transaction. This requires identity grid ordering. Any future sorted view must translate visible rows to source identities. Research page validation can be reused only for an exact four-slot page grouping in an uninterrupted sequence of canonical page transactions. Every other revision, including undo and redo, invalidates eligibility. No caller-supplied replacement data uses the shortcut. Preserve history. A same-document direct board return skips temporary editor layout when no playback/transition needs restoration. No schema change or new statistical authority.

## 2026-12-16 · hGridBoardTrace

Keep the owner-data grid. Disjoint half-open rectangles plus symmetric difference bound storage by fragmentation rather than cell count. Stop at 1024 pieces. Coordinates expire with the materialized view. Apply to the verified snapshot only via a cancellable COW candidate and version-checked document transaction. No statistics sample change. A future virtual permutation needs a stable row identity mapping. Unsupported disconnected writes must fail explicitly.

A single reusable completed nonanimated board raster with matching axes avoids rebuilding unrelated geometry for selection outlines. Require identical session version, geometry and presentation settings. Recompose overlays separately, bypass for exports and active motion. Hide pending stale results. The cache does not solve cold validation. [Decision evidence and limits](benchmarks/phase_h/maturity/interaction/README.md).

## 2026-12-16 · hPageLifecycle · projection ownership and page presentation

**Problem.** hGridBoardTrace showed two expensive resolutions per visible pair on a new research page. The list delay and first raster had different causes. A synchronous page transaction retained correctness but blocked the shell. Unrestricted adjacent-page prefetch would compete with the current page and Data edits.

**Choice.** The opt-in ResearchPageJob captures the session's canonical research page and COW registry. ValidateBoundPage is the existing bound validation loop with optional collection of successful presentations for the narrowly eligible original pair route. It still validates structure and visible mappings. No GUI candidate may supply a prevalidated document. Only owner-thread publication changes visibility/history after revision checks. The initial UI shows loading. Coalesce same target and cancel superseded work at card boundaries. Keep one active set and at most two recent sets with memory headroom. No speculative work. Invalid and unsupported sources continue through ordinary validation. This is local implementation based on existing Basic_S contracts, no external library or numerical method.

**Evidence and refinement.** [Interaction matrix](benchmarks/phase_h/maturity/interaction/README.md), flowCross and pageCross showed that eliminating repeat projections still left raster work on every return. A page identity can pass through an uninterrupted sequence of validated visibility-only changes. The raster cache holds weak references to that identity, includes exact dimensions, DPI, density, appearance, language and frame progress, and retains a maximum of three completed surfaces. A scaled sizing preview never supplies final axes. Dataset changes, project load, Undo/Redo or another transaction break validation continuity. No change to chart exports, sample selection or serialized format. Retaining projections costs RAM, so monitor peak WS and consider a lower budget on small machines.

**Related decisions.** Keep inactive Math Pad controls for compatible revisions only. Cancel previews, drop futures and kill the polling timer before hiding, with separate inactive HWND identity to keep hidden tools out of ICIA lookup. Preserve in-progress expressions on compatible re-entry. Grid rectangle intersection now bounds invalidation by columns and visible row bands. Exact selected-value replacement and absolute value reuse typed parsing, transaction preview, budget and COW. Reject incompatible type sets and Int64 overflow instead of changing schema. No new analysis method or sample source. See DashboardFoundationTests and DatasetTextCleanupTests for failure and revision boundaries.

## 2026-12-16 · hMapRail · canvas-scoped command dispatch

[Approved reference and comparison](../design/MIND_MAP_FLOATING.md) · [Native run](benchmarks/phase_h/maturity/mindmap/README.md)

The horizontal toolbar competed with canvas width and reused generic icons. The previous window accelerator captured child edits and interpreted Space as collapse. Keep native buttons, existing document commands, history and serialization. Anchor grouped controls to the client viewport, retain overflow, use a single shortcut table for canvas dispatch, tooltips and the modal overview. Limit command handling to the map, preserve local text input, and separate Space pan from Ctrl+Space branch collapse. Selection, hover, dock state and help visibility remain ephemeral. Reference edges use AddReferenceLink/RemoveReferenceLink and live transactions. Workflow semantics stay unchanged.

Move gesture cancellation for pans to a viewport checkpoint. Use frame-local visible geometry, membership and highlighted ancestry sets, font reuse and halo-aware clipping. This avoids persistent invalidation dependencies, retains connector paths crossing the viewport and keeps model-backed node colors. Check visibility semantics again if container collapse rules evolve. Large star-shaped graphs still visit many links. DWM fence timings cannot establish continuous frame pacing. No schema change, new icon pack or third-party library.


## hMapFlow · 2026-12-16 · View reuse and input validity

Repeated raster work survived projection hits when leaving Dashboard. Retain only a matching committed base surface across mode changes. Invalidate eligibility on document or display changes and local edits. Never substitute this cache for current export or sample data. Process changed-source refresh via ResearchPageJob under the existing budget, reject cancelled, stale, duplicate and wrong-owner completion. Read-only refresh cannot create a document transaction. See DashboardFoundationTests and [timings](benchmarks/phase_h/maturity/interaction/README.md).

Reject grid gestures when their pending edit cannot be committed. Preserve rectangle semantics and existing data authority. Cull only invisible map geometry conservatively, preserving endpoint and dash semantics. No stored schema, model or statistical change.

## h9PcaSample · 2026-12-16 · H9-PCA

Existing Design::PivotQR provides a full-rank solve and equilibrates columns. That changes covariance weighting and cannot serve as the PCA decomposition. Reuse Design::Columns and Statistics::Matrix. A bounded sample preparation reads the immutable registry snapshot, never the clipboard, highlighted cells, render projection or pairwise correlation outputs. A filtered dataset is an explicit separate source. Include stable row IDs as exact high/low words. Reject duplicate measures and unsafe integers. No automatic removal of variables.

Use one-sided Jacobi directly on centered observations to retain rank information. Avoid normal equations and new binary dependencies. Cross computes A-transpose times B without a transpose allocation. Symmetric Jacobi is a separate small PSD diagnostic, never a repair path. H9-R-PC, H9-R-COR, H9-J inform these choices. Unit tests caught unsigned arithmetic in the initial PSD tolerance. h9gate4 confirms the floating-point fix.

The existing H1 analysis packet stores component count only under new pca.cov and pca.cor method IDs, plus the standard metadata and packed arrays. A legacy reader lacking these methods cannot recompute this new result. Validate dimensions before using restored results. Use existing revision/epoch checks, AREM progress, stop and publication checks. No schema change for old methods. Data edits on a materialized transformation are rejected before the cleanup job. Duplicate first to obtain a separate editable authority. See STATISTICAL_VALIDATION.md for remaining gaps.

### h9ClusterBridge · 2026-12-16
- Preserve PCA packets and source revisions. SubmitPcaDataset materializes a requested derivative on a worker. The UI checks document epoch and source before creating a separate registry entry through history. Lineage includes analysis, revision, retained PCs and exclusion count. Workflow may consume the resulting dataset by ID. No new workflow node or automatic refresh of a fixed export.
- A 16 MiB whole-input guard limited large dataset intake. Keep legacy string/XY protections. Feed dataset files as 256 KiB chunks, preserving quoted records and BOM handling. Retain parsed cells for inference and remapping. Reject beyond 128 MiB, 8 MiB per record or estimated 480 MiB working data, alongside field/shape limits. This is bounded staging with additional process overhead. No disk-backed import. Saving source, analysis matrices and independent Scores together can exceed 128 MiB. Permit up to 256 MiB serialized projects with single-buffer reading and checked growth. Schema unchanged. Older builds may refuse larger files.
- ResearchDistance evaluates one finite pair at a time. Reject invalid dimensions, zero cosine norms and invalid p. Cosine returns 1 minus cosine similarity. No implicit imputation. Shared preprocessing owns standardization. Only squared Euclidean loss is admitted to Lloyd. No n by n allocation.
- H9-LINK feasibility only. Single uses nearest pairs and may exploit MST. Complete uses farthest pair. Average weights by cluster sizes. Ward minimizes incremental within-cluster SSE and needs Euclidean geometry. Feed ordinary Euclidean distances to a Ward implementation that squares internally. A future dendrogram should persist child IDs, heights, counts and deterministic tie order, then allow k or height cuts. At 100k, dense float64 distances cost 80 GB and compact upper triangle 39,999,600,000 bytes before workspace. Reject that strategy on 16 GB. Require memory admission, cancellation and method-specific alternatives before enabling hierarchy.

### h9MediaFrame · 2026-12-16
Mind Map only. Use the existing persisted node size slot and document transaction. Append Crop as value 3. Preserve AutoFitContent, Manual and Minimum values 0–2. Older builds may reject the newly added enum value. Use fit before transferring to them. AutoFitContent sizes the frame and inscribes media using a 1/2 factor for diamond and 1/√2 for ellipse or capsule. Round corners have a radius inset. Manual resize preserves Crop, otherwise selects Manual with fitted media. Clip only the paint DC to the shape. Center-crop the source image by aspect and use halftone reduction. Table geometry is shared by rendering and in-place editing. Cropping anchors the grid at the top left. Shape corners can clip labels. Large grids and long text still respect geometry limits and cell ellipsis. No source pixels or cells are discarded. No Workflow or statistical contract changes.

### hFinalViews · 2026-12-17 · 版本安全的結果視圖

1. Statistics 的 Views 在既有索引後以 CB_SETITEMDATA 表示額外視圖。Pane 持有焦點列及診斷門檻預覽，切換不寫入歷史。表格及既有方法仍由 Result 持有。來源不同版本禁止回查新數值。現有 PNG 使用同一 renderer，新增模式提供最小輸出畫面。未持久化 UI 偏好。
2. 描述統計選擇有界排序快照。候選為重讀 Dataset、只存直方圖、保存有效排序觀測。前兩者不能同時滿足 Fixed 跨修訂與同值 ECDF。以 Result.outputs 的 H1 二進位矩陣記錄值、穩定 ID 高低各 32 位，最多 4M 格 × 24 bytes。這是有成本的選擇，不保證多份歷史落在專案 256 MiB 限制內。重用原 Type 7 及 Quantile。保留舊結果表，不依現行資料補造舊圖。pair observed 只記原散點顯示樣本的座標與 ID，不進入正式統計。
3. Revision 變更的 Data → 研究 Dashboard，已有延後離開狀態且無待續播放或轉場時直接返回，清除 slots 和活動頁，保留 Refresh 與新版本排程。避免重顯整個 Visualization 再隱藏。hfBoardTrace 與 hfReturn2、hfLatestCross 保存主線程及實際繪製邊界。
4. H9-HC 屬受限研究核心，重用完整樣本、已決定的標準化及歐氏距離。只允許 2–512 × 2–32，先檢查再配置。一般稠密 O(n²) 最多 2 MiB 距離表，逐輪找最小值 O(n³)，不可當作大型方案。後續需通過設計、效能、取消和持久化驗收才進正式清單。

### hExplorerTree · H.Final 原生結果檢視與階層分群 · 2026-12-17

- 結果擁有者仍為 Statistics::Result。描述統計 F(x) 以該結果的 ordered.<row> 做 upper bound，不以滑鼠最近點代替任意門檻，不取新來源補舊樣本。點查觀測與輸入門檻回答不同問題。Live 過期後要另行計算，Fixed 保留歷史值。結果讀取、繪圖及 PNG 共用檢視判定。
- 識別碼檢查是 describe 演算法版本 3，僅處理指定分組欄，不把 ID 當連續量。RelationId / BranchId 作分組時走此限制路徑。保留舊版本，不更改 Dataset 儲存格式。輸出包含有效、缺失、不同鍵數、唯一出現鍵數、重複鍵數和超額列數，不含鍵值。來源資料、舊結果及其他檢視仍可能包含原始值，不能據此宣稱專案已匿名化。
- 新增 cluster.tree，Methods() 追加於既有 46 項之後，抽樣規劃仍依清單末尾定位。H1 依方法記錄 linkage、k、標準化及選填高度，還原核對樹節點、群大小、原始列 ID、群號和繪圖對應。限制來源 512 列和 32 欄，避免先配置大距離矩陣。選用既有中心化與歐氏方法、逐次最小距離合併，時間最壞為立方階。樹圖沿子樹順序排葉，點查原列與合併高度，成員表可獨立供其他工作區引用。舊應用程式不保證能開啟新方法。
- K-means 已有的平均輪廓改保留逐筆值。手肘圖限定來源 ≤512、起點 ≤8、迭代上限 ≤200，k 從 1 至 min(8,n−1)，相同種子和預處理，各次獨立求解，不自動選 k。來源 ≤512 且有效秩 ≥2 才附共用 SVD 的 PC1/PC2 分群投影。聚類使用所有選定維度，圖只表示投影。計算在背景工作完成，Paint 不重算。
- 結果頁保留現有下拉選單。Cook 與 Cox 殘差圖最多顯示 2048 筆，標明顯示筆數，不改模型估計。抽樣可能未顯示最高影響點，完整數值判斷仍以原結果為準。方法解讀採本機雙語固定規則及實際結果欄位，無外部服務。

## h47Portable · 2026-12-18 · 不可變結果和短期資料驗證

問題為相同封存內容隨歷史副本多次配置。以 Registry 記錄的不可變字串序列共享負載，Registry 複本仍各有版本與元資料。反序列化完成才凍結，寫出沿用原序列順序，Restore 借用內容再建立獨立運算結果。禁止借用跨越持有者生命週期。保留語意相等而非位址相等。沒有省略輸出或壓低精度。替代方案如延遲解碼全部向量牽涉查詢壽命與例外處理，暫緩。見[實驗](H47_RESOURCE_STUDY.md)。

同一頁投影工作在不可變來源內重用資料層驗證，各卡仍檢查各自的欄位與映射。避免跨工作快取借用指標，重綁、版本或參數改變仍需重驗。單純序號軸不建立沒有消費者的分類表。Mind Map 只在無轉場時借用穩定端點。維持原動畫和命中路徑。
