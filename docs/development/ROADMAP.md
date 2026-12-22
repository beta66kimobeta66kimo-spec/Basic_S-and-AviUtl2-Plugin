# Roadmap · From Mathematics to Life.

Statistics remains the core. Mathematics supplies the theoretical foundation and data connects disciplines. External scientific tools should complement reproducible statistical work.

- **Current baseline.** Phase H core closure passed for the recorded candidate. See [status](CURRENT_STATUS.md) and the [release checklist](RELEASE_CHECKLIST.md) for separate acceptance gates.
- **Awaiting authorization.** Phase I would begin with an evaluation of 3D scientific visualization infrastructure. No backend or dependency is selected here.
- **Longer-term research.** Retain biomathematics, chemistry, protein science, materials, fluid dynamics, Lean and AI as possible directions. None is required for this release or scheduled for implementation here.

The historical planning notes below describe earlier milestones.

## Release initiative · 2026-12-15 to 2026-12-28

## h47Hygiene · 2026-12-18

獨立維護不改 Phase H 結案或 Phase I 啟動條件。無 H.10。候選版及主要建置後做輕量盤點，跨歷史版本去重須先具備對應來源與還原證據。 [維護紀錄](INVENTORY.md)


## h47Closure · 2026-12-18

[Phase H 核心](../research/PHASE_H_FINAL_ACCEPTANCE.md) PASS。非核心效能、資源與人工驗收按表分流。沒有 H.10。[Phase I 啟動評估](../research/PHASE_I_READINESS.md) READY FOR USER AUTHORIZATION，尚未啟動，等待明確確認。首題為 3D Scientific Visualization Infrastructure，未定渲染後端，不預先採用特殊點雲技術或引入依賴。對外發布獨立 HOLD。


1. H.5 quantitative baseline and shared projection, including unbalanced factorial and simultaneous comparisons. Validate numeric roles, rank, missing cases, current project history and both build configurations.
2. Open H.6 only when core conditions in [status](CURRENT_STATUS.md) hold. Preserve H.5 visual and workspace debt. Reuse FitLinearModel contracts where applicable. Require independent simple and multiple model references, diagnostics and prediction before polynomial, categorical/interaction models, influence, prediction intervals or GLMs. No H.7.
3. Prepare a reviewed clean release candidate with explicit license decision, third-party inventory, source sanitization, reproducible builds and bilingual instructions. No publication authorized.

## Vision roadmap · From Mathematics to Life · 2026-12-15

The product core is general-purpose statistics, data analysis and visualization. Mathematical modeling, scientific computing and multidimensional data processing are technical objectives. Mathematical medicine and interdisciplinary science are academic applications of this common foundation.

Extend the Data Lifecycle into a Data & Model Lifecycle. Support both data-driven and model-driven research. Keep dataset authority, model definitions and versions, formal numerical execution and visualization separate. Workflow owns executable research flows. Mind Map owns conceptual organization. Neither is a second source of authoritative observations. Future scientific visualization and multidimensional data must retain provenance. Prefer interoperating with external specialists first for biomechanics, FEM and CFD.

## Engineering roadmap · current handoff

This section supersedes the prior H.7 hold only if H.6 acceptance passes. Continue h6LinearNative, validate persistence and linear diagnostics, then shared GLMs. Require independent logistic and Poisson checks, reliable failure handling, role stability and full regressions before survival analysis. H.8, ODE/PDE, 3D, signals and medical imaging are outside this release task.

2026-12-15 · Engineering update. H.6 controlled initiation criteria passed for H.7. Right-censored KM and two-sample log-rank now have initial test and native coverage. Follow CURRENT_STATUS h7KMNative for limitations. Keep Cox research separate from H.8. No expansion of the long-term vision into current implementation.

2026-12-15 · h7CoxBatch. H.6 robust SE and raw predictions and H.7 Cox PH initial integration delivered within stated limits. Validate proportionality and larger censored cohorts before broader claims. Pure data batch performance work prioritizes cost per row, atomicity and safe cancellation. No H.8.

2026-12-15 · h8EpiNative. H.7 prerequisites met for narrow supported designs. H.8 controlled initiation active for frequency, crude 2×2 and diagnostic methods. Validate representative samples, external cases and limits before extensions. Keep H.6/7 and bulk acceptance debt in CURRENT_STATUS. Mantel–Haenszel, standardization, sample size and power remain future work. H.9 excluded.

2026-12-15 · h8EpiConsolidated. H.8 independent numerical fixtures and nine new native methods integrated. Closure conditional. See CURRENT_STATUS prioritized H.3–H.8 debt and ADR H9-PRE. Research only for PCA/SVD and clustering. No H.9 development authorized.

2026-12-16 · hConsolidatedBoard · H.8 consolidation continues. Trial missing-arm guard, native design planning, selective text cleanup, validated dashboard page reuse and scoped R survival checks landed locally. Next instrument slow post-switch selections and board returns, replay historical and stale outputs, isolated clipboard, statistical boundaries and clean release build. H.9 HOLD pending evidence. No new multivariate implementation.

## 2026-12-16 · hGridBoardTrace

Before H.9, prioritize selection safety under version changes and real keyboard/filter workflows, then unseen-page latency and visible row paint. Repeat 1/6/12/24 specs after edits and reopen, test timeline and full workspace direction coverage. Require explicit stable row mapping before a nonmaterialized sort/filter view. Range replace, type conversion, conditional selection and subset analysis remain planned. Do not silently promote rectangular selection to an analysis sample. See [evidence](../research/benchmarks/phase_h/maturity/interaction/README.md).

## 2026-12-16 · hPageLifecycle

Stay in Phase H. Follow the new source-edit trace through the first Data → Dashboard return. Test per-source invalidation without weakening numerical or stale checks. Profile first raster and native control movement on unseen sizes. Continue materialized sort/filter, background cancellation, keyboard and IME tests and long-duration resource runs. Retain other H.3–H.8 debt. No speculative page fetching until memory and real navigation traces justify it.

## 2026-12-16 · hMapRail

Continue Phase H. Verify map interaction on physical displays before changing map structure or adding resource features. Prioritize large gesture latency, history memory and high-degree edges. Retain edited Dashboard return, window sizing, scrolled selection, long-run stress, first Math Pad activation and cross-workspace debt. No new H.9 work.

[Map review](../design/MIND_MAP_FLOATING.md) · [Native evidence](../research/benchmarks/phase_h/maturity/mindmap/README.md) · [Retained performance issues](../research/benchmarks/phase_h/maturity/interaction/README.md)


## 2026-12-16 · hMapFlow

hMapFlow follows hMapRail. Continue Phase H. Prioritize revision-to-first-response profiling, held wheel and high-degree connector paint, stable IDs after sorting/filtering, then long mixed interaction and hardware verification. Preserve Math Pad reuse and existing grid intervals. H.9 HOLD per CURRENT_STATUS. No new phase.

## 2026-12-16 · h9PcaSample

H.9 controlled PCA initiation supersedes the previous initiation hold only. Continue version-aware PCA derived views and export verification, large Save/Open, cancellation and numerical adversarial cases before expanding methods. Keep H.3–8 correctness debt, filtered grid, edited-source Dashboard response, first page and rectangle drags. Thousand-node map pacing deferred. No new major layout.

### h9ClusterBridge · 2026-12-16
H.9 PCA exports and bounded dataset import implemented. Controlled Lloyd initiation after PCA persistence, sample and distance checks. Next native chart handoff, sustained memory checks, broader independent clustering fixtures and elbow automation. Hierarchy feasibility only. Preserve Dashboard cold page, grid, Math Pad, Mind Map and H.3–8 debt. No Phase I.

### hFinalViewsVerified · 2026-12-17
Phase H.Final 仍為 CONDITIONAL，優先版本隔離串接、D3、方法專圖與判讀、整頁輸出。階層式分群僅有界核心。無 H.10。Phase I 以 3D Scientific Visualization Infrastructure 起步，僅[啟動審查](../research/PHASE_I_READINESS.md)，等待明示授權。 [驗收表](../research/PHASE_H_FINAL_ACCEPTANCE.md)

### hExplorer47 · 2026-12-17

已登錄 cluster.tree，沿用現有 H.9，不新增 H.10。剩餘順序為跨版本 ECDF 與競態、分群跨工作區和歷史、逐方法深度及雙語高 DPI、Dashboard 失效及切換延遲、長測。Phase I 僅評估，待使用者另行確認。 [驗收與續作](../research/PHASE_H_FINAL_ACCEPTANCE.md)。Phase H CONDITIONAL，公開發布及 Phase I HOLD。

### hExplorer47Step · 2026-12-17

ECDF 已有唯讀 ICIA 階梯查詢，限樣本範圍。下一項為晚到提交及圖卡關聯，保留方法矩陣各列未驗項。 [驗收](../research/PHASE_H_FINAL_ACCEPTANCE.md)。Phase I 及公開發布 HOLD。

### hConsolidate47 · 2026-12-18

現有 Phase H 維持 CONDITIONAL。優先複驗大型結果反覆還原的工作集、Dashboard 更新和原生取消競態，再收斂長時間、雙語、IME、多 DPI 矩陣。[整合證據](../validation/CONSOLIDATION.md) 與 [方法手冊](../statistics/README.md) 已分離。Phase I 保留使用者核准點，從三維科學視覺化基礎開始，沒有 H.10。

### h47Portable · 2026-12-18

維持 H.Final。沿用[公開方法手冊](../scientific/README.md)及[分層文件](../README.md)。下一步為獨立 Windows 安裝與路徑、長時間互動、未覆蓋舊檔與公開權利審查。千節點縮放及全量還原成本保留。Phase I 按[啟動審查](../research/PHASE_I_READINESS.md) 等待決策，沒有 H.10。
