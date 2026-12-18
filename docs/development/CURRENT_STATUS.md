# h47Closure · 2026-12-18 · RC47b

## h47Hygiene · 2026-12-18

Phase H Core Closure PASS，Phase I READY FOR USER AUTHORIZATION，公開 HOLD。RC47b 仍為基準。建置輸入 732 筆相符。還原預檢 3,551 檔、104 個目錄。維護紀錄與本輪驗收見下方連結。 [維護紀錄](INVENTORY.md)


**Phase H Core Closure — PASS**。**Phase I — READY FOR USER AUTHORIZATION**。尚未正式啟動。對外發布 HOLD。此節優先於下方歷史紀錄。

[最終驗收與重現](../validation/RC47.md) · [方法矩陣](../research/H_FINAL_METHOD_MATRIX.md) · [技術債](../research/PHASE_H_FINAL_ACCEPTANCE.md) · [效能研究](../research/H47_RESOURCE_STUDY.md) · [啟動審查](../research/PHASE_I_READINESS.md)。

dist/Basic_S_v2.0_Windows_RC47b/BasicS.exe。本輪 Debug、Release 各 105/105。47/47 單案例 GUI 及指定 PNG。分群 3 × 188。長測 RC47 3656.947 秒，RC47b 短測 354.791 秒，正常退出。Dashboard 無編譯負載 revision 30 次首回應 P95 88.44 ms、完整同步 P95 414.25 ms。混合 Data → Dashboard 126.95 ms，未達 100。千節點滾輪間隔 P95 35.39 ms，未達 60 Hz。

精確續作 h47Closure：停於授權前。保留 [人工驗收 M01–M11](../validation/MANUAL_ACCEPTANCE.md)，其中 M08、異機 M09、最終版長時媒體與取消循環優先。若另獲 Phase I 授權，先核對 732 個輸入與使用者確認範圍，再按 Roadmap 比較候選；不自動導入依賴。

### 歷史 h47Portable · 2026-12-18

Phase H CONDITIONAL。最新為 [h47Portable](../validation/RESTRUCTURE.md) 與[量測](../research/H47_RESOURCE_STUDY.md)，優先於下列舊時間線。Debug、Release 各 105/105。實際工作樹為建置依據，僅 checkout HEAD 不足以重現。接續先核對 732 筆快照清單、候選包及是否有平行變更。按未完成矩陣優先複驗外部引用、不同機器、反覆背景取消與跨小時資源。保留 47 方法與 H.3–H.9 原有技術債。等待使用者核准 Phase I。

# h6LinearNative · 2026-12-15

**H.5 CONDITIONAL · H.6 controlled initiation ACTIVE · H.7 NOT STARTED · public release HOLD.** Baseline h5MatrixGroup → h5DesignQR → h6LinearNative. Local Windows master 34e0fffe35ed47b8995b8ba539f948a54562bbfe. No staging or publication. Changes remain in the working tree. [Source delta](../research/benchmarks/phase_h/h5DesignQR/changes.csv) compares ten implementation/test paths with prior SHA inventory. 91 modified / 74 untracked short-status entries including pre-existing work and collapsed directories.

[Methods](../research/STATISTICAL_METHODS_REGISTER.md) · [Validation](../research/STATISTICAL_VALIDATION.md) · [ADR](../research/ARCHITECTURE_DECISIONS.md) · [Evidence](../research/benchmarks/phase_h/h5DesignQR/) · [Replay](../research/benchmarks/phase_h/h6Replay/)

| Scope | Status | Boundary |
|---|---|---|
| H.5 entry to H.6 | PASS within restricted scope | Before H.6 both configurations passed 105/105. New methods and full-rank QR checked independently, typed numeric roles and source/revision retained, round trips on new methods. No known blocking persistence issue on tested sizes. |
| H.5 numerical fixtures | PASS | 76 QR, 106 range/post-hoc. Existing 42, 207 and 207 checks replayed. No claim for every tail or rank boundary. |
| H.5 multiple controls / factorial | CONDITIONAL | 1–16 controls, independent complete factorial cells, sequential A→B, Type II/III. No unestimable contrasts or automatic alias recovery. |
| H.5 post-hoc | CONDITIONAL | Tukey, Kramer, Games–Howell, simultaneous intervals. 2–12 groups, effective df 2–1e6. Below validated p floor withheld. |
| Native plots and output | CONDITIONAL | Heat, scatter, box, mean, QR factorial interaction and comparison plots. PNG tested for interaction. Optional plots require fresh results. No shared-scale scatter or legacy balanced interaction view. |
| Data / Statistics | PASS for native sample | Synthetic import, analysis, history, Undo/Redo. Current-epoch publication and rejection are covered by tests. |
| Visualization, Dashboard, ICIA | MANUAL PENDING | Existing result binding not end-to-end verified for every output. New plot-specific Dashboard/ICIA adapters NOT STARTED. |
| Math Pad / Workflow / Mind Map / AI | MANUAL PENDING | No new requirements to duplicate statistics. Explicit consumption, recovery and reproducibility scenarios remain open. |
| H.6 linear models | CONDITIONAL | Simple and multiple OLS, SE, tests, central CI, F and model table, fitted values and residuals, named prediction API. 240/240 independent fields. No native prediction input or advanced influence measures. |
| Final Debug / Release | PASS | Each 105/105. Assertions enabled. See modelTest logs. |
| Performance | CONDITIONAL | 48 synthetic timed calls, 300 native switches, cancellation. Group plot summary overhead and maximum-width runtime open. |
| GUI / compatibility | MANUAL PENDING | English dark sample only. Other locales, IME, DPI, light, long names, historical files, full display latency and prolonged stability still pending. |
| FAIL | No outstanding failed final test in executed suites | Initial numerical discrepancy corrected without widening tolerance. Not a blanket acceptance. |

## Exact continuation

Start at h6LinearNative. Do not reset, republish or recreate previously verified work. Preserve both benchmark series. First exercise large OLS Save/Open and cancellation through StatisticalEngineTests and ProjectSerializer limits, inspect allocations from per-row identity/fitted output. Fit constant and numerically exact datasets with inference explicitly withheld. Then exercise saved result transfer and stale/live refresh through StatisticsWorkspace.inl Bind, Visualization, ICIA and Dashboard, compare category ordering and exported annotation under long names. Retest new PNG surfaces at multiple DPI. Profile the group summary pass in GroupInference.inl and rank reuse for wide matrices without changing pairwise subsets. Complete H.5 tied exact/permutation calibration and outstanding consumers. Revisit H.6 model diagnostics and prediction UI only within approved scope. Keep inherited H.3–4 project compatibility, ordering dialog, original chart PNG picker, IME/DPI and long-session debt. No H.7.

Local binary build_pr120/Release/BasicS.exe, SHA-256 77901EC8E78E8A32835F4C30B3297C1CB265D9027788597BB8E83DDC4EE9A450. Extra cost NT$0. Actual quota UNKNOWN.

## 2026-12-15 · h7KMNative · latest handoff, supersedes h6LinearNative

[Evidence](../research/benchmarks/phase_h/h6Model/) · [Validation](../research/STATISTICAL_VALIDATION.md) · [Methods](../research/STATISTICAL_METHODS_REGISTER.md) · [Decisions](../research/ARCHITECTURE_DECISIONS.md)

|Scope|Acceptance|Evidence or limit|
|---|---|---|
|Shared design and OLS|PASS within supported design|Centered pivoted QR, residual df, coefficient tests and intervals, ANOVA, VIF, influence, predictive intervals. Reject rank loss. No alias subset estimation.|
|Category, interactions, polynomial|CONDITIONAL|One factor with explicit reference, dummy or sum, first interaction and first square, up to 16 expanded predictors. Prediction takes design coordinates. No raw-case encoding wizard.|
|Logistic and Poisson|PASS on tested core|Wald, ratios, LR, deviance, information criteria, dispersion, offsets and exposure. No result for failed convergence, separation examples or invalid roles. No proof of exhaustive separation detection.|
|Numerical reference|PASS|linear-reference.csv 521, glm-reference.csv 826, km-reference.csv 52. Independent implementations, not separate CTest entries.|
|Persistence and history|PASS for fixtures|RoundTrip, large model actual save/load, cancellation, native undo/redo. New packed matrix payload may not open in older builds.|
|Native views and exports|CONDITIONAL|design-h702, 27 captures plus QQ and KM exports. Dark English. Long coefficient terms ellipsized, technical IDs visible. No new ICIA or Dashboard chart-type guarantees.|
|H.7 launch|PASS to start only|Pre-KM modelTestRelease and modelTestDebug both 105/105. No known blocker for right-censored core. H.6 remains conditional.|
|H.7 first slice|PASS on fixtures|KM, Greenwood, pointwise intervals, median, risk, two-group log-rank, step view with PNG. No delayed entry or competing risks. Cox PLANNED. H.8 excluded.|
|Latest regressions|PASS|Focused 4/4, kmTestRelease 105/105 12.25 s, kmTestDebug 105/105 24.64 s. Release StatisticalEngineTests uses /UNDEBUG.|
|Resource and UI endurance|MANUAL PENDING|Long-run, actual frame latency, light/Chinese, DPI, IME, focus, density and independent workspace transfer still open.|

### Measurements and replay

Use build_pr120 Release StatisticalEngineTests.exe --large-model and --widths separately. H.6 checkpoint final-large.csv 100k OLS background completion 61.83 ms, publish 5.88 ms, history and roundtrip 301.13 ms, 143 analysis fields. Peak working set observed 157872128 bytes. Width sweep 1k/10k/100k, 3/5/10/20/32, peak 276729856 bytes. At 100k × 32 Pearson/Spearman/Kendall 3153.92/3462.23/11331.7 ms vs prior h5DesignQR 7708.77/23726/20073.6 ms. Single observations under uncontrolled load. No speedup attribution or percentile claims. No new parallel scheduling. Retain earlier baselines.

Run linear.py, glm.py and km.py from repo root with local Python and NumPy after build. For native replay use Model6.ps1 from root with fresh PROBE_RUN suffix and UTF-8 script reading. design-h702.txt records method submit/publish polling 143–270 ms including automation and potential concurrent Debug build. Resource fields are tag, process CPU ms cumulative, working set, peak working set bytes, handles, GDI. Short-run peak 85950464 bytes. Final history samples 687 handles / 377 GDI. No leak conclusion.

Manual replay with model.csv in Statistics. Use X predictor and Count response for OLS, view diagnostics and predict 1. For expanded linear select Arm, reference A, sum and both terms. For logit select Event, X, Arm A dummy and interaction. For Poisson use Count instead with Exposure checked and selected. For KM choose Exposure as synthetic follow-up time, Event indicator and Arm. Check steps and PNG, Undo then Redo. The fixture is synthetic, not a study.

### Exact continuation · h7KMNative

Preserve current results. Next verify a separate reopened project through StatisticsWorkspace Bind → Visualization / ICIA / Dashboard and source edits, including categorical level removal. Do not connect KM steps by linear interpolation. Recheck bilingual, DPI, theme, long design labels, export and extended idle resources. H.5 debt includes tied exact/permutation calibration, category order and consumer propagation, ANOVA summary separation, wide Kendall preprocessing. H.6 follow-up includes raw prediction term encoding, alias diagnostics, scale/rare GLM stress and HC0–3 validation. H.7 follow-up includes independent larger censored datasets, risk display at explicit horizons, and Cox research before any implementation. Carry H.3–4 project compatibility, ordering, chart PNG picker, frame and idle debt. No H.8.

Release build_pr120/Release/BasicS.exe SHA-256 9B950940940F6DD8EEC0E576FD88EDBBCC64866925393BDA14E6FB3A0D770FDD. NT$0. Actual quota UNKNOWN.

## 2026-12-15 · h7CoxBatch · supersedes h7KMNative

[Evidence directory](../research/benchmarks/phase_h/h7Cox/) · [Validation and replay](../research/STATISTICAL_VALIDATION.md) · [Methods](../research/STATISTICAL_METHODS_REGISTER.md) · [ADR](../research/ARCHITECTURE_DECISIONS.md)

|Scope|Status|Boundary|
|---|---|---|
|H.6 OLS HC0–HC3 and raw prediction|PASS on fixtures|541 linear fields verified. Restored raw:2\|A agrees with explicit expanded coordinates on test data. Native c04 uses raw:1\|category.1. Classical table SE unchanged.|
|H.6 overall|CONDITIONAL|Prior GLM checks retained. Do not infer coverage for rare extreme GLMs or rank-deficient subsets. Full-rank only. Long terms can be shortened on screen.|
|H.7 KM|PASS on fixtures|Prior KM tests plus arbitrary nonnegative risk horizons. c04 native t=2 gives 40 and 40 on the synthetic 120 rows. No new large KM reference this cycle.|
|H.7 model.cox|PASS on supported fixtures|Efron default and Breslow alternative. 104 independent fields, valid and invalid inputs. Numeric, single categorical factor, interactions. No PH diagnostic, absolute prediction, delayed entry or recurrent events.|
|Cross-workspace|PASS for c04|Save/Open six analyses, Undo/Redo 6→5→6, Visualization binding, Cox estimate × SE Dashboard card, selected dataset preserved and discrete ICIA one hit (0.28849343991707904, ~0.14928572). c03 exhibited a selector reset. Card created after reopen. No claim of second save with that card.|
|Pure Data batch|PASS core, CONDITIONAL GUI|Single-row replacement per changed row, no-op replay, background TSV parse + draft, cancellation, revision guards, Ctrl+V and context menu from grid, background Apply over 50k cells. d04 verifies large-data editor add/Apply and Undo/Redo. Real clipboard and mid-operation cancellation still manual.|
|Performance|Measured samples|100k × 12 draft median 340.78 → 162.58 ms (52.3% less), unchanged replay 98.27 ms. Separate 100k two-predictor Cox cohort.csv Efron 89.14 ms / Breslow 90.92 ms, process sampled peak 59142144 bytes. Individual samples, not end-to-end latency.|
|Release and Debug|PASS|Focused 5/5. After selector fix finalTestRelease.log 105/105 12.12 s, finalTestDebug.log 105/105 22.72 s. Tests extended inside existing entries.|
|Native GUI|CONDITIONAL|design-c04* English dark and light/compact, PNG exports KM and QQ. Across 50 Data/Statistics/Visualization cycles GDI 365→365, handles 710→709, peak working set 88268800 bytes through the switching series. 10s idle cumulative CPU 13140.625→13140.625 ms. Not an endurance test.|
|Manual|MANUAL PENDING|Chinese, IME, DPI matrix, long sessions, true clipboard throughput, cancellation while worker active and all long terms. H.5 calibration, wide Kendall, summary separation and H.3–4 technical debt retained.|

### Exact continuation · h7CoxBatch

Use the current dirty working tree, not HEAD alone. Confirm central grid Ctrl+V with a user-prepared TSV, no sensitive clipboard capture. Choose a start cell, test missing policy, cancel via second Paste click mid-parse, verify no draft change. Test last-cell invalid input, append across block boundaries, Apply/Undo/Redo and cancel Apply with a live formula consumer. Confirm retained draft and reapply. Compare data-d04 against repeated no-build runs, not against draft-only paste. Check stale factor deletion through live refresh and rank-deficiency diagnostics. Continue H.7 with larger independent KM, Cox proportionality diagnostics and external reference fixtures before generalizing. Do not enter H.8.

Release build_pr120/Release/BasicS.exe SHA-256 CBF0F5A627A76130488A46CEE0E83A8E89616C37A234528819431605F450A9E2. NT$0 additional cost, actual quota UNKNOWN.

## 2026-12-15 · h8EpiNative · supersedes h7CoxBatch

[Raw evidence](../research/benchmarks/phase_h/h7Survival/) · [Validation and reproduction](../research/STATISTICAL_VALIDATION.md) · [Method definitions](../research/STATISTICAL_METHODS_REGISTER.md) · [Decisions](../research/ARCHITECTURE_DECISIONS.md)

|Area|Decision|Evidence and boundary|
|---|---|---|
|H.6 models|CONDITIONAL|Native linear, expanded terms, logistic and Poisson, project reopen and default regression. Current source labels in model table, plot and details. Horizontal width measured up to 480 DIP. No comprehensive resolution of quasi-separation, aliases, unseen categories, extreme GLM or long names. Historical/stale IDs and generated analysis names may remain.|
|H.7 prerequisites|PASS within supported scope|Independent single-event right censoring with common entry. KM, log-rank, Cox, ties, diagnostics and rejection tests. gateTestRelease/Debug 105/105 (12.20 / 23.92 s) before H.8. No known blocker in this contract. No competing risks, time-dependent effects model, left truncation, intervals, recurrent or clustered data.|
|H.7 integration|CONDITIONAL|design-s03, KM PNG, Cox prediction and diagnostics, coefficient Dashboard/ICIA smoke. Median output when reached, pointwise limits, horizon risk query. No complete multi-time risk panel or survival-specific Math Pad, Workflow, Mind Map or AI scenario verification. PH check is one test, not a model guarantee.|
|Bulk|CONDITIONAL|Core transfer through history verified through 100k × 12. System clipboard E2E MANUAL PENDING. Dedicated station access denied. Do not overwrite existing user clipboard.|
|H.8|STARTED|Six methods in Statistics and formal tests. design-e03, six published results, 6→5→6 history and project reopen. No causal inference, design inference, adjusted methods, survey weights or AUC intervals. No H.9.|
|Latest binary|PASS automated|5/5 focused, acceptTestRelease.log 105/105 11.88 s, acceptTestDebug.log 105/105 22.93 s. Assertions active. build_pr120/Release/BasicS.exe SHA256 652BA006FA1B1BB447C3C475AD490F151F6EEA697461B8E1A03098C49B98BF57.|
|UX|MANUAL PENDING|English desktop short native runs. Check small-size event label clipping, long bilingual terms, IME, multi-DPI, colors and focus. Switch loop is not an endurance test.|

### Exact continuation · h8EpiNative

Preserve this dirty tree and review sync before editing. Start with safe disposable Windows session for central-grid Ctrl+C/V, missing and literal values, late failure, mid-parse cancellation and Apply cancellation under live formula updates. Capture GUI latency separately. Verify current and stale labels with factor deletion, quasi-separated GLM and raw category prediction. Check longitudinal resource cost of large saved residual matrices. For H.8 check representative sampling restrictions, wider diagnostic score/threshold, rate edge cases and persisted ROC across consumers. Maintain outstanding H.3–H.6 work, wide Kendall, ANOVA summary and scroll debt. Use fresh PROBE_RUN for Native.ps1 or Epi.ps1. No H.9 or release authorization.

## 2026-12-15 · h8EpiConsolidated

[Validation and replay](../research/STATISTICAL_VALIDATION.md) · [Method assumptions](../research/STATISTICAL_METHODS_REGISTER.md) · [Evidence](../research/benchmarks/phase_h/h8Epi/) · [ADR and H.9 research](../research/ARCHITECTURE_DECISIONS.md)

|H.8 acceptance|State|Boundary|
|---|---|---|
|Original six designs|PASS on repeated numeric fixtures|54 independent checks. Existing project format retained.|
|Trial adverse endpoint, population AF, rates|CONDITIONAL|Implemented and native replay. Design assumptions require external review. Sparse contrast limits withheld.|
|Stratified cohort and case-control|PASS on tested fixtures|Pearson, Fisher, expected matrix, per-layer effects and counts, MH OR, cohort MH RR, CMH and Tarone BD. Heterogeneity test in regression. Wider calibration pending.|
|Diagnostic|PASS on tested fixtures|Both directions, tied ROC, DeLong, accuracy, Youden, threshold view, confusion matrix, 100k rank check. No clinical validation.|
|Direct standardization, SMR, SIR|CONDITIONAL|Tested pre-aligned input and rejection paths. No independent standard population join.|
|Power|CONDITIONAL|PlanStudy normal approximations for five designs, no GUI. Survival and correlation planned.|
|Native|CONDITIONAL|Nine additional entries, 6+3 history groups, native undo, redo and reopen. Not all languages, resolutions or consumers.|
|Batch|CONDITIONAL|Core TSV and native Apply history tiers. Real system clipboard MANUAL PENDING.|
|Regression|PASS|5/5 focused then 105/105 Release and 105/105 Debug. H.8 extended existing test entry.|
|Public release|HOLD|See release checklist.|

### H.3–H.8 consolidated debt by impact

|Class|Priority and next check|
|---|---|
|Release blocker|P0 approval for licensing, sensitive history, dependency and fixture rights, reproducible clean build including untracked sources.|
|Statistical correctness|P1 independent H.6 quasi-separation/alias and raw factor checks, run H.7 R comparison, expand sparse MH and direct limits, unequal allocations and rare event simulations. No evidence of design validity from numeric input alone.|
|Data integrity|P1 old project replay, stale factor/removal, failed and cancelled Apply with live formulas, explicit stratum roster, large threshold/residual persistence and downstream revision invalidation.|
|Performance|P1 UI stalls, original H.3–4 Live transaction and projection, H.5 wide Kendall and ANOVA, high-cardinality ROC plotting, large-grid scrolling.|
|UX|P2 clipped method label at narrow widths, generated history identifiers, untranslated warnings, long coefficients, chart legend and heterogeneous layers.|
|Manual verification|P1 isolated system clipboard. P2 IME, focus, Chinese, all DPI, endurance, physical presentation timing, per-consumer Visualization/Dashboard/ICIA, Workflow, Math Pad, Mind Map and local operation-contract flows.|
|Post-release enhancement|Planning interface, exact methods, correlation/survival sizing, additional population standards. H.9 research only.|

### Exact continuation · h8EpiConsolidated

Preserve uncommitted work. Verify stale and legacy results under new publication paths, review field-level study assumptions and sparse intervals, then dedicated cross-consumer acceptance and clipboard in a disposable Windows session. Reuse reference.py, base_check.py and survival_reference.R when R is available. Do not overwrite evidence suffixes a02/s01 or data-h8-*-r1. No H.9 implementation. Latest build_pr120/Release/BasicS.exe SHA256 38A1323E060EB69F5F87169272D311EFBFDE61D7AC82E667442B3B0D7C67179F.

## 2026-12-16 · hConsolidatedBoard · Phase H CONDITIONAL

[Native replay, cases, timing protocol and manual checklist](../research/benchmarks/phase_h/maturity/README.md). Local build_pr120/Release/BasicS.exe SHA256 424442DAF0FE54A0554332BE7EA4B7BBD35F98135AF31305669BCAEAB225019F. Incremental Release focused 7/7 then full Release 105/105 (12.41 s), Debug 105/105 (24.47 s). Assertions enabled in StatisticalEngineTests. No H.9. No distribution clearance.

|Area and class|Status / impact|Reproduce → action and verification|Public release block|
|---|---|---|---|
|H.3–4 statistical correctness|CONDITIONAL P1|Run extreme tails, small df, CI, invalid/overflow suite. Existing probability regression green. Refresh independent extreme grids for all methods before claiming uniform accuracy.|Unsupported claims|
|H.3–4 performance|CONDITIONAL P1|100k formula Apply with Live and chart. Separate stale invalidation, candidate copies, projection, response and final paint. Preserve prior debt.|No|
|H.5 statistical correctness|CONDITIONAL P1|A06 Pearson/ANOVA and suite pass scoped checks. Recheck missing multi-control, empty cells, rank, unbalanced contrasts, post-hoc adjustments and studentized range tails against independent fixtures.|Unverified methods|
|H.5 performance|CONDITIONAL P1|100k × 32 Kendall 11110.3 ms. Profile ranking, cancellation and queued UI before optimizing. Compare identical inputs.|No|
|H.6 correctness / UX|CONDITIONAL P1|A06/B06 model and persistence smoke. Exercise quasi-separation, alias/offset/exposure, raw categorical prediction, HC0–3, long coefficients and stale coding levels. Require diagnostics and independent predictions.|Ambiguous results|
|H.7 statistical correctness|PASS scoped / CONDITIONAL P1|R 28 tied Cox checks and paired native prediction and PH midrank checks passed. Reconfirm all-censored rejection, heavy censoring, divergence, extreme covariates and residual plots in large projects.|Unverified claims|
|H.8 statistical correctness|CONDITIONAL P1|Absent trial arm rejected. NNH unbounded interval checked. C06 layered cohort, case-control, AF/PAF constraints, degenerate AUC and duplicate standard labels covered in part. Expand sparse strata, roster, SMR/SIR and rare-event CI checks. Do not pool incompatible strata.|Unverified claims|
|H.8 functional integration|PASS scoped / CONDITIONAL|Native standalone sample-size calculator, five design screenshots C06-plan0–4. One-sided direction, allocation and loss tests. No persistent analysis for design planning. Rare outcomes require alternatives.|No|
|Data integrity / compatibility|CONDITIONAL P1|A/B/C06 Undo/Redo and reopen history. Test live source edit, delete, schema replay, stale fixed results and large thresholds through every consumer. Require rejection or explicit historical status.|Yes until checked|
|Bulk operations|CONDITIONAL P1|Text cleanup, sparse selection, cancellation, precision and transaction tests passed. Isolated clipboard MANUAL PENDING. Verify cancellation during real paste, failed final cell and live formulas. Audit find/replace, sort/filter and type conversion separately.|Real clipboard claims|
|Dashboard performance|FAIL P1 interactive target|boardFinal.log index 5,17,29 and Data return exceed 100 ms. Instrument visible pair completion, card draw and workspace layout. Verify repeated P95 plus final visible frames.|No perf claim|
|Cross-workspace functional integration|CONDITIONAL P1|B06 Statistics → Dashboard → ICIA query. Replay result updates/export through Visualization and Math Pad, Workflow execution, Mind Map references and local structured operations. No implied shared execution role.|Unsupported flows|
|UX / manual verification|MANUAL PENDING P2|Narrow method name and dashboard internal IDs visible. Retest bilingual labels, IME, keyboard, focus, resize, high contrast, both densities, light/dark at 100/125/150/200%, extended GDI/CPU/handle soak.|No|
|Release blocker|HOLD P0|See RELEASE_CHECKLIST. Untracked sources/evidence, paths, third-party rights, public fixture approval, history and clean build.|Yes|
|Post-release enhancement|PLANNED|Further sizing designs, exact alternatives, H.9 evaluation after correctness and integrity review.|No|

### Exact continuation · hConsolidatedBoard

Start with BasicSMain.cpp interactive prepared projection map, Board::slots and renderCard plus DashboardPanel.inl EnterBoard. Instrument first post-switch paint at i%12==5 using maturity/Board.cs and await last projection without blocking the UI. Keep page-only validation invalidated by all other revisions. Then replay A06 live/fixed mutation and legacy cases, clipboard protocol in isolation, followed by outstanding matrix cells. Preserve A06/B06/C06, boardFinal, selection2 and core-m1. Use fresh prefixes. Another clone still unconfirmed.


## 2026-12-16 · hGridBoardTrace

Supersedes hConsolidatedBoard for interaction work. Phase H CONDITIONAL, H.9 not started. [Acceptance matrix, reproduction and manual checks](../research/benchmarks/phase_h/maturity/interaction/README.md) · [measurements](../research/benchmarks/phase_h/maturity/interaction/metrics.csv). Release build_pr120/Release/BasicS.exe SHA256 1E102ACBA39E82E92F2699A0CBADABC23E5EE9A39FF6BDFABF3BD8C4FB8DA8F8. Focused 8/8, Debug and Release 105/105 each.

- P0 Data integrity CONDITIONAL. Disjoint rectangle editing, preview rejection, confirmed clear, fill, Undo/Redo and unchanged gaps exercised on 100k × 12. Stable-ID COW fixture passed. Verify actual sorted/filtered rebinding, physical Shift keys, horizontal edge, concurrent stale publication and isolated clipboard before signing off. Default CSV content verified, chosen path pending. No implicit analysis subset.
- Performance PASS for cached selection only (P95 15.45 ms). FAIL mixed pages 584.02 ms vs 411.85 and grid all/multi 47.40/83.55 ms vs 30. Switches conditional across load. Short idle only. B07 post-card reopen and 1/6/12/24 tiers on intermediate build, not all interactions.
- Exact continuation hGridBoardTrace. Trace steadyMix indices 4/8 in DashboardPanel.inl → CommitResearchPage → ValidateDashboardState → ResolveDatasetChartView. Move first-use validation off the UI thread with immutable revision, exact mapping and latest request checks. Never skip validation. Then profile per-band custom draw and Inspector updates in GridSelection.inl, repeat Actions.cs and Steady.cs with independent load controls. Recheck cold/edit/reopen tiers, missing workspace directions, long soak, earlier A06 lifecycle, clipboard isolation and release blockers. Existing H.3–H.8 debt remains open.

Release addendum at hGridBoardTrace. Extra.cs returned with 12 specifications in all 31 cycles. Timeline and resize smoke recorded. Also profile ResearchPad.inl creation on every Data → Math Pad switch (warmed P95 234.85 ms), resize (264.05 ms) and rapid mixed Data → Dashboard (113.52 ms). [Details](../research/benchmarks/phase_h/maturity/interaction/README.md).

## 2026-12-16 · hPageLifecycle

Phase H CONDITIONAL. No H.9. [Global performance matrix, benchmark protocol and limitations](../research/benchmarks/phase_h/maturity/interaction/README.md) · [measurements](../research/benchmarks/phase_h/maturity/interaction/metrics.csv). Release build_pr120/Release/BasicS.exe SHA256 730EB927183C87B4807AAE142EE746FE6D62F0DC74A7493D603DF594A6E8F60A. Latest Debug 105/105 (25.10 s), Release 105/105 (20.31 s). R survival 28/28 historical only. B08 synthetic one-card Dashboard saved and reopened in a separate process. See caseRestore-opened.png.

- PASS for measured warm same-page P95 10.01 ms, 30 completed revisits 22.07, retained Math Pad 75.23, two-rectangle gesture 23.46. First page initial 7.87–11.07, completed 510–654 ms in lcCross. Initial fast mixed requests are frequently superseded. Do not count their initial fence as completed charts.
- FAIL for edited-source return (156 ms initial, 933 ms finished, one sample), some single directions, alternating resize tail 341.12 ms, select-all 57.21 and deselect 43.85 ms. Cold Pad creation 327 ms. Additional WS retained. No guarantee of long-run stability.
- Selection integrity CONDITIONAL. lcGrid checked exact replace → magnitude → two undos, rejected and confirmed clear, fill, history and two-axis scrolling. Real keyboard/IME, independent clipboard, physical sorted/filtered interaction, appearance changes, real drag and long session MANUAL PENDING. No analysis subset introduced. Release HOLD continues per RELEASE_CHECKLIST.

### Exact continuation · hPageLifecycle

Start from lcCross.log index 33 and corresponding QPC span in lcCross.csv. Unlike a page-only request, Data revision changes currently fall back to four serial PreviewProjection jobs in BasicSMain.cpp. Profile SwitchWorkspace, binding refresh and revalidation, then reuse the same canonical checks on an immutable current-page snapshot, never creating a new history item solely to render. Keep lcCross indices 0–32 and the burst as regression controls. Next split native layout vs backbuffer costs in WM_SIZE and Paint. Check lcGrid selections at the scrolled offset vs origin and preserve native accessibility. Recheck labels on B08, mixed load, IME and clipboard isolation. Retain previous H.3–H.8 work. Use fresh prefixes, do not stage or publish.


## 2026-12-16 · hMapRail

Latest local baseline **hMapRail · CONDITIONAL**. Release 105/105 (13.34 s), Debug 105/105 (24.23 s). Logs in ../research/benchmarks/phase_h/maturity/interaction/rail{Build,Tests}{Release,Debug}.log. The first full build caught a stale standalone assertion for 17 commands, updated to all 25. Final checked.csv has 744 samples including warm-ups. 1,000 nodes P95 through first fence 41.47 ms pan, 62.78 drag, 83.04 select-all. Desktop screenshots are not final visual sign-off. R survival 28/28 remains historical. No statistical or sample changes. H.9 inactive.

Resume at hMapRail. Compare 1,000-node drag and high-degree connector traces in MeasureMap against checked.csv, verify physical IME, focus return, Escape, dual DPI, held drags and long-run history growth. Retain hPageLifecycle, including lcCross index 33 (edited-source refresh 155.96/932.92 ms), alternating resize 341.12 ms P95, scrolled select-all/clear 57.21/43.85 ms vs origin 16.65/16.08 ms. Continue mixed workspace switch, native sorted/filtered edits, clipboard isolation, B08 labels and earlier H.3–H.8 work.

[Map review](../design/MIND_MAP_FLOATING.md) · [Native evidence](../research/benchmarks/phase_h/maturity/mindmap/README.md) · [Retained performance issues](../research/benchmarks/phase_h/maturity/interaction/README.md)


## 2026-12-16 · hMapFlow

**Resume hMapFlow** after hMapRail. Full Debug 105/105 (25.29 s) and Release 105/105 (13.07 s). Native automation is scoped. [Map](../research/benchmarks/phase_h/maturity/mindmap/README.md) · [Performance and grid](../research/benchmarks/phase_h/maturity/interaction/README.md). Earlier H.3–H.8 matrix remains in force.

|Area|Status and next verification|
|---|---|
|Statistical correctness|CONDITIONAL. H.3–4 tails and invalid inputs, H.5 singular designs and studentized range, H.6 separation, offsets and factor coding, H.7 heavy censoring and convergence, H.8 sparse strata, degenerate ROC and standard labels. Historical R survival 28/28 retained. No statistical change or new R run.|
|Data integrity|CONDITIONAL. Confirm visible to stable row-ID mapping after native reorder/filter and mixed-axis drag. Block release for any unintended writes. Repeat edit/undo while page refresh is pending and reopen Case B.|
|Release|HOLD. See RELEASE_CHECKLIST.|
|Performance|FAIL 60 Hz at high node counts and edited-source initial response. Follow flowReturn index 33 through dispatch and page refresh. Recheck maximum mixed-switch and final resize latency.|
|UX|CONDITIONAL. Rail focus, symbols and viewport drawing refined. Inspect B08 labels, long names and high DPI.|
|Manual|MANUAL PENDING. Physical shortcuts, composition, isolated clipboard, monitor transitions, old files and sustained resource trends.|
|Post-release|Optional branch accents, overview map and persistent note/resource tabs. No change to Workflow.|

H.9 readiness is conditional only. Hold initiation pending independent checks on shared sample masks, numerical rank, degenerate covariance inputs and stale result handling. No H.9 implementation.

## 2026-12-16 · h9PcaSample

H.9 initiation PASS within controlled scope. h9gate4Test 3/3, complete Release and Debug 105/105 each. PCA covariance and correlation via SVD in Statistics, with k selection, component table, diagnostics, five native views, analytical scores and loadings, row reconstruction API, Undo/Redo and automatic Save/Open round trips. NumPy checks 121/121 small and 20/20 large. [Methods](../research/STATISTICAL_METHODS_REGISTER.md) · [Validation](../research/STATISTICAL_VALIDATION.md) · [Evidence](../research/benchmarks/phase_h/maturity/).

|Area|Decision|
|---|---|
|Samples / numerical rank|PASS scoped. One complete-case mask, exact row and column mapping, constants and degeneracy diagnosed. No pairwise matrix ingestion. Existing QR remains full-rank-only.|
|Transactions|PASS scoped. Real native filter and sort, all, blocked direct write, duplicate and edit 10 cells, Undo/Redo. Shared pipeline overlap and rollback tests.|
|Analysis lifecycle|CONDITIONAL. Existing registry and H1 packed history. Cover mid-run cancellation, changed source refresh, archive corruption and large round trips further.|
|Plots / handoff|CONDITIONAL. Statistics draws all five views. Existing Visualization command addresses component table. Native PNG dialog, score/loading handoff to Dashboard and ICIA, dense labels, long-run resources and IME remain pending.|
|Performance|CONDITIONAL. 100k × 32 synthetic compact fixture table fence 1597.59 ms, one trial. 34.47 MB import blocked by 16 MiB limit. Prior Dashboard and grid timings remain historical.|
|Release|HOLD pending release checklist. No work on other multivariate methods.|

Resume h9PcaSample at StatisticsWorkspace.inl Bind → component table. Verify current-source handoff and exported metadata. Keep the retained hMapFlow debt.

### 2026-12-16 · h9ClusterBridge plus Mind Map media frames
|Area|Evidence / remaining work|
|---|---|
|PCA|PASS scoped to 121 small and 20 large independent comparisons, 3.2M score equality, saved analysis and derivative, live rejection and native history.|
|Workspace bridge|Native export → Visualization mapping and explicit PCA scores → Dashboard card. ICIA discrete core query passed. MANUAL PENDING native ICIA, saved board reopen, full theme and DPI checks. Workflow can read a fixed dataset by ID.|
|Import|PASS fixture suite through 128 MiB including 34,470,480 bytes, 100k × 32. Bounded staging. No 256 MiB import.|
|K-means|Controlled native launch. NumPy 17/17 on the duplicate collinear fixture. Further adversarial validation, resource runs and automated elbow remain open. Hierarchy PLANNED.|
|Mind Map|Image and table context sizing, shape-aware fitting and explicit Crop. See latest media addendum in STATISTICAL_VALIDATION.md.|
|Release|HOLD. Other workspace UNKNOWN. Retain prior debt and public-release blockers.|

Resume h9ClusterBridge at the native Dashboard card from scoreBind.ps1. Reopen the saved board, confirm fixed Scores lineage after a source edit, check ICIA and PNG, then profile repeated reopen/close. Preserve hMapFlow and h9PcaSample evidence.

Final h9ClusterBridge / h9MediaFrame · 2026-12-16. frameInputTestsDebug and frameInputTestsRelease each 105/105. Final native screenshots finalFrames-*.png. Keep intermittent connector and real-input debt. IP initial review logged. Phase I roadmap and technical register explicitly deferred by user. Await review after this H checkpoint.

### hFinalOrdered · 2026-12-17
工作樹 master 34e0fffe，另一工作區 UNKNOWN。完整未結案需求見 [H_FINAL_SCOPE](H_FINAL_SCOPE.md)。保留 h9ClusterBridge / h9MediaFrame。原始證據在 docs/research/benchmarks/phase_h/maturity。hfBoard5 完成 PCA Dashboard 三次重開、一次 ICIA 及兩份 PNG，早期 hfBoard4 主圖查詢失敗保留。hfMemory-out 四次 320 萬得分核對，hfClusterErrors 8/8。階層分群為有界研究核心，hfMerges 經 hfTree.py 核對。hfMap 連跑三輪。hfDescTestsRelease 通過 D1。接續 StatisticsSummary / StatisticsReadout 原生驗證，執行 hfViews.ps1 新檔名，核對模式、歷史、PNG 和重開，並補方法矩陣。Release 可用於測試，發布 HOLD。

### hFinalViews · 2026-12-17
增量變更位於 StatisticalEngine.cpp、StatisticsWorkspace/StatisticsSummary/StatisticsReadout/StatisticsPlots.inl、FinalStudyChecks.inl。hfS2 畫面過矮只剩圖名，已修正。hfCheck 實機 Fixed D1 綜合圖 → ECDF 放大 → x=4 F=0.6 ID 3 → 返回 → 匯出 → 重新開啟，hfNumeric.csv 36 項及 C1 row ID 通過。A/B/C 使用 design-hfRunA、interaction/design-hfRunB、design-hfRunC，B 加卡後另存重開。hfRunGrid、hfRunMapRelease 留存。接續 hfCrossFinal 和 hfWarm* 分級量測，檢查最終兩組回歸與全方法矩陣。保留 H_FINAL_SCOPE 未完成列。

### hFinalViewsVerified · 2026-12-17

master 34e0fffe35ed47b8995b8ba539f948a54562bbfe 加現有工作樹，92 修改、98 未追蹤項（Git 簡表合併目錄），索引無變動。另一工作區 UNKNOWN。Phase H CONDITIONAL。以 [驗收與重現](../research/PHASE_H_FINAL_ACCEPTANCE.md)、[46 入口](../research/H_FINAL_METHOD_MATRIX.md)、[附件原規格](H_FINAL_SCOPE.md)續作。build_pr120/Release/BasicS.exe。hfVerifiedTestsDebug/Release 各 105/105。hfVerifiedStudy、hfVerifiedPCA、design-hfVerifiedA/C、interaction/design-hfVerifiedB、hfVersions.log 在 docs/research/benchmarks/phase_h/maturity。三案均 reopenBoard=1。Fixed r1 與 r2 匯出平均 5/7，共同 ECDF 4→.6。PCA/分群 NumPy 141+25。保留 MindMapWindowRuntimeTests 間歇性失敗紀錄及 Dashboard 更新初始 104.80 ms 超標。

接續 hfVersion.ps1 的 history 迴圈，hfMaxima.log 已斷言兩版最右端 9/19 均為 Row ID 5，下一步加入取消與延遲提交、ICIA，再比對 hFinal.ps1 主圖和 Dashboard 查詢。執行新 Tag，禁止覆寫。其後在 StatisticsSummary/StatisticsReadout/StatisticsPlots 與 FinalStudyChecks 補 D3 角色、缺失、專圖及解讀，重跑 hfRegister.py、focused tests 和最終回歸。Phase I 及公開發布維持 HOLD。

### hExplorerTree · 2026-12-17

接續 hFinalViewsVerified。master 34e0fffe，另一工作區 UNKNOWN，保留原工作樹，未暫存。maturity/hxFull.log + hxFull-{index}-export.png 補齊 26 方法原生執行及各一張 PNG。hxTwo 的人口 AF 缺失政策錯誤已依完整樣本重跑。hfRegister.py 現涵蓋 47 入口。hxD1.log 驗重開 F(4)=3/5 及 F(9)=5/5、4/5。hxH.log 驗 4 種連結切割及原生重開。新增 src/ClusterTree.inl、StatisticalEngine.cpp、KMeans.inl、StatisticsWorkspace/Readout/Summary/Plots、FinalStudyChecks 與 StatisticalEngineTests。核心與主要模式通過不等於 H 結案。下一步核對 hxBuildRelease/Debug 與 hxTestsRelease/Debug，重跑帶品質視圖的 hxTree、hfStudy，續補方法圖、取消晚到、儀表板及效能驗收。發布、Phase I HOLD。

### hExplorer47 · 2026-12-17

從 hExplorerTree 完成最新建置與原生驗收。47 入口有畫面與 PNG，單項語意仍依方法矩陣。hxVersionFinal、hxLiveRun、hxProbe 覆蓋固定與歷史、取消、重開及生命表跨版本查詢。hxFinalTree 四種連結及 hxTransfer 重開傳遞，hxPca 三次重開。Release / Debug 各 105/105。下一步先依驗收文件重現 hxProbe 與 hxVersion，檢查 ChartProbe.inl study 及 include/Application/ChartProbe.h 來源規則，補 ECDF 階梯查詢與強制晚到競態。 [驗收與續作](../research/PHASE_H_FINAL_ACCEPTANCE.md)。Phase H CONDITIONAL，公開發布及 Phase I HOLD。

### hExplorer47Step · 2026-12-17

接續點在 StatisticsWorkspace.inl Poll／Commit。以受控 AREM 完成順序測試來源先更新、結果後抵達，對照歷史筆數、資料版本及圖卡。hxStepCheck 已通過兩版 ECDF 原生 ICIA，hxStale 已確認取消保留、舊 Live 被拒、目前版本可查。 [驗收](../research/PHASE_H_FINAL_ACCEPTANCE.md)。Phase I 及公開發布 HOLD。

### hConsolidate47 · 2026-12-18

由 hExplorer47Step 經 hConsolidateRace 到此。Phase H CONDITIONAL，公開發布及 Phase I HOLD。[最新驗收及執行檔雜湊](../validation/CONSOLIDATION.md)，[文件索引](../README.md)。新建置 Debug、Release 各 105/105。舊工作逆序、Fixed／Live、Ward 跨工作區與另存重開已驗指定案例。Dashboard 更新首回應一次 87.05 ms，完整 525.44 ms。32 欄工作集峰值 747.50 MiB。下一步優先為 Statistics::Publish → Commit → Refresh → Restore 分段測量 Registry 與歷史副本存活量，再對 Dashboard pageValidateProject 做相同版本及更新版多次驗證。保留長時、DPI 與輸入法驗收。
