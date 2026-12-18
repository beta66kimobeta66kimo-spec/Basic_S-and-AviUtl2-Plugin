# H.3–H.4 · 數學基礎及續作矩陣（2026-12-13）

Phase G 維持 Accepted with Known Limitations。綁定訊息排隊、Apply、捲動、散點及長時間資源使用維持原紀錄。H.2 仍以 [H2 Dashboard](H2_DASHBOARD_INTEGRATION.md) 為準。

## Batch 1 · Gate A / B.0 · CONDITIONAL

Release 既有 FunctionExpressionTests、StatisticalEngineTests、StatisticalInferenceTests 3/3，CTest 合計 0.44 秒。這是測試基線，未建立原生 GUI 延遲基線。
FunctionEditorCore 提供 Math Pad 指令、編輯與布局。FunctionExpression 提供 x/y/z/t、解析、AST、求值及變數收集。保留原本 Piecewise 與取樣流程，本輪沒有替換。StatisticalInference 已有四種連續分布、平均數區間、Wilson、單樣本/配對/Welch/合併變異數 t 與兩類卡方檢定。StatisticalEngine 既有分析生命週期與本輪新增模型尚未接通。

include/ProbabilityModel.h 將實體型別留在 TypedDataset。Variable 另記角色、性質、量尺、觀測方式、實體種類及上下界。Binding 以變數 ID、資料集 ID、版本和欄 ID 連結。必須明示 Quantitative、RandomVariable 且排除 Mixed/NotApplicable。整數型態不推論性質。顯式指定角色仍需使用者確認，尚無角色編輯 UI。上下界是觀測值檢查，不會截斷理論分布。

## Batch 2 · B.1–B.3 · CONDITIONAL

CMakeLists.txt、include/ProbabilityModel.h、src/ProbabilityModel.cpp、tests/ProbabilityModelTests.cpp。以 Probability::Model 使用下列參數，PMF/PDF 不相互代用。CDF 含 x，右尾為嚴格大於。離散分位取最小使 CDF ≥ p 的支撐值，p=0 取下界。無界非退化分布 p=1 回傳正無窮。抽樣用 mt19937_64 高 52 位開區間中點及逆轉換，測試種子 123，同一工具鏈重播。

- Bernoulli(p)、Binomial(n,p)、Hypergeometric(N,K,n) 以相鄰質量比的對數累積、移峰後正規化，雙向累積。支撐跨度上限 100000。
- Geometric(p) 從零次失敗起算。Poisson(λ) 以卡方尾部查詢，現限 0..100，避免超出既有 Gamma 迭代預算。此範圍 x>2000 的質量與右尾低於 double 可表示範圍。
- Uniform(low,high)、Exponential(rate)、Normal(μ,σ)、StudentT(df)、ChiSquare(df)、FisherF(df1,df2)。後四者沿用 StatisticalInference。不存在的動差用空 optional。尚未窮盡既有特殊函數極端參數、密度端點及極端分位誤差。
- Bind 讀 Registry 快照，Live 與 Fixed 均核對來源版本，不自動重綁。Empirical 是離散原子，Frequency 合併次數，Explicit 驗證機率，Theoretical 保留參數，FitNormal 以原始連續測量平均與分母 n 的變異數做常態 MLE，假定獨立同分布，不構成適合度證據。零變異拒絕。最多 100 萬列。排除 Missing 會記錄筆數，非法或非精確投影拒絕。
- Weighted 計算 Σwx/Σw。Equal 不收額外權重，Frequency 限非負整數，Probability 每筆在 [0,1] 且總和誤差 ≤1e-14，只有明示 normalize 才除以原總和並保留紀錄。僅 Probability 回傳 Σp(x−μ)²。其餘權重只提供描述性平均，不推導標準誤。Bound::expectation 用 Σp g(x)。
- Integrate 用有限區間複合 Simpson，32 到 262144 子區間，兩次差除 15 作平滑函數誤差估計，無尾部補償。窄峰、跳躍與振盪可漏算，不是保證誤差界。非有限值或超預算拒絕。

## Batch 3 · B.4–B.7 · CONDITIONAL

include/ResearchFormula.h、src/ResearchFormula.cpp。Plan 持有不可變 AST，共用四個變數槽。BMI 用 x/(y/100)^2；標準化用 (x-y)/z，y、z 綁定同一欄的平均與母體或樣本 SD。以 incremental mean/M2 共掃描，同欄一次聚合。每欄排除 Missing，逐列缺失保留原 Row ID 與空值。單一快照杜絕跨資料集位置配對，指定單位不合即拒絕，未指定有警告旗標。AREM 接收估計預算、取消及 shutdown。只回傳結果，不提交。Apply 前須再核對版本及處理 Undo。
Multiply 計算 XW；Affine 用 aμ+b、a²σ²；Combine 要求明給共變異數並加入 2abCov。未提供任意名稱聚合語法、依賴圖、循環檢查、持久化、跨資料集鍵對齊或整數運算模式。

## Batch 4 · B.8 · MANUAL PENDING

[參考圖](../design/MATH_PAD_REVIEW.png) 與 [互動原型](../design/MATH_PAD_REVIEW.html)。先切換四模式、點選範本、插入變數或按鍵、切換主題。自訂輸入立即清空舊結果。預覽僅為示例。按鈕回饋 140 ms，可反向，Reduced Motion 移除過渡。待確認後沿用 FunctionEditorCore 串接真實求值與取消。原型未驗證 IME、DPI 及雙語。

## Batch 5 · C/D · CONDITIONAL

include/CoordinateQuery.h。原始點雙向精確查詢、明示分段線性內插、水平重合區間、分位數與有限區間異號二分。搜尋回傳範圍、殘差、未解區段數；可能漏掉切點或同格多根。輸入必須由原始模型提供。半衰期 100·2^(−t) 的 50、25、12.5 已驗證。取樣點 (0,100)、(1,50) 查 75 的線性解為 0.5，不能冒充精確函數解。標記、投影線、Live 追蹤、最近點、階梯、多系列與原生互動尚未完成。

## Batch 6–8 · E–J

- E/F 新增推論及抽樣登錄 PLANNED。現有方法保留，未建立全套假設檢定規格與拒絕域。
- G/H Dashboard 自由布局、批次與跨圖連動 PLANNED，仍受五圖限制。
- I 專案整合 PLANNED。未修改 ProjectSerializer，勿將公式或模型視為已可儲存。
- J 數值子集、完整建置與既有回歸 PASS，見 [驗證](STATISTICAL_VALIDATION.md)。十萬列背景計算 CONDITIONAL。正式程式操作、快取、可見範圍、長期資源、取消延遲、跨工作區同步、原生截圖與流暢度 MANUAL PENDING。

下一個程式切入點為 Research::Plan 與既有資料轉換交易之間的版本覆核及原子發布。加入編輯期間過期、執行中取消、Undo/Redo 測試，再處理公式依賴及存檔。Math Pad 正式布局等待設計審查，其他核心工作可獨立繼續。

## H.3–H.4 續作點 · 2026-12-13（本節優先）

| Gate | 狀態 | 已驗證及界線 |
|---|---|---|
| 1 | CONDITIONAL | Application/FormulaTransaction.h 和 .cpp、DatasetRegistry.cpp、DataWorkspace.cpp。AREM 隔離預覽、權限與版本覆核、同表新增 Float64 或新建單欄表、Row ID、Missing、Undo/Redo、取消、失效拒絕、運算失敗整筆回退。Data Workspace 有公式時 Apply 草稿走既有 TransformJob 背景副本，回到 owner thread 覆核草稿與文件。尚無已確認的公式建立 GUI，原生跨工作區公式驗收待做。 |
| 2 | CONDITIONAL | Live 拓撲更新及 Fixed 快照、循環與缺欄拒絕、Save/Open 後連鎖更新、降版拒絕已測。見 H34-ADR-02。無多來源對齊及正式模型庫。需要補跨版本 fixture、舊版 26 寫回風險、來源型別變更、公式複製及直接修改衍生欄防護的更多測試。 |
| 3 | CONDITIONAL | 已記錄 AI Readiness，ProbabilityModelTests 充當本地呼叫端。無 LLM、額外相依及對外資料流。 |
| 4 | MANUAL PENDING | Math Pad 原型不變，主要布局待確認。 |
| 5 | CONDITIONAL | Application/ResearchBoard.h 的比例標記重算已測，依 CoordinateQuery 原始函數求交。滑鼠探查、輸入、拖曳、標記復原僅見下方原型；正式 Overlay、快捷鍵、持久化及匯出 PLANNED。 |
| 6 | CONDITIONAL | ResearchInference.h 及新方法數值測試。ResearchBoard.h 重用 PairPlan，確認變數角色、限制候選頁、聚合成員與版本檢查、2/5/12/24/50 個矩形可見性測試。尚無正式新增推論 UI、拒絕域、自由布局渲染或 50 圖壓力測試。正式 Dashboard 舊上限維持。 |
| 7 | CONDITIONAL | [完整回歸、數值、效能和 GUI 證據](STATISTICAL_VALIDATION.md)。操作 P95、畫面更新、不同 DPI、資源及取消延遲 MANUAL PENDING。 |

[ICIA 與研究板提案](../design/ICIA_BOARD_REVIEW.png) · [本機互動原型](../design/ICIA_BOARD_REVIEW.html)。用解析式 N₀·2^(−t/h) 演示 X/Y、十字線、固定點、比例輔助線與 t½ 刻度。改 h 後檢查固定點保持、比例重定位，M 僅限圖表焦點。拖標題吸附，右下角調整大小，140 ms 按鈕回饋尊重 Reduced Motion。未串專案與原生渲染，並非正式截圖。

下一個獨立工作為以正式 LiveDocument 測試草稿 Apply、切頁中取消及同步主圖，區分 CommitDocument 內的驗證與歷史成本，確認投影能否重用既有 PreviewProjection。接續把新推論登錄到 StatisticalEngine 的規格、還原與診斷機制。待設計確認後再進行主要 UI 改造。

## H.3–H.4 · 原生整合續作紀錄（2026-12-13，取代前段設計等待狀態）

MATH_PAD_REVIEW、ICIA_BOARD_REVIEW 皆已獲確認。保留原始參考圖。以下 PASS 僅指指定子案例。

| Gate | 狀態 | 證據與缺口 |
|---|---|---|
| A | CONDITIONAL | 原生子頁使用統一 Shell、Native 樣式、語意色、DPI 比例與密度。左右按鈕收合，空隙拖動調寬。深色英文實測。完整雙語、淺色、高 DPI、窄視窗、IME、動態切換 MANUAL PENDING。 |
| B | CONDITIONAL | Data → Math Pad。X/Y/Z/T 對穩定欄 ID，BMI 的 x=kg、y=cm；標準化用 x，內部 y/z 綁平均與 SD。標準化可選樣本或母體。AREM 預覽與 LiveDocument Apply 已測。AST 純文字、部分函數完成提示、純量、正規分布及 Bernoulli 子集、矩陣乘積。性質僅綁輸出欄，不會全域覆寫。仍缺完整個別輸入性質、可調分布參數、完整工具分類與排版，矩陣僅接受有限文字輸入。 |
| C | CONDITIONAL | Math Pad → Half-life · ICIA。十字線、雙向查詢、超出視域定位、三個比例線、固定點、鎖定、隱藏、移動、刪除、刻度與局部 Undo/Redo。函數模式另有界搜尋多根。固定點及刻度目前限子頁記憶體，關閉即失去。跨圖共用 Overlay、完整區間顯示、專案保存與匯出 PLANNED。 |
| D | CONDITIONAL | Dashboard 選 6–50 張配對後建立研究分頁，選右側其他頁的卡片換頁。拖曳研究圖移位，Shift 拖曳調整尺寸，格線為 2%。舊版 1–4 張可 Shift 拖曳進入研究布局，5 張仍使用預設。已測 12 卡原生拖曳、切頁、復原、重做及切模式，50 卡 codec。Shift 縮放實機待驗。未完成多類型容器、任意命名頁、對齊工具、畫布平移縮放及長期資源驗收。卡片可重疊。 |
| E | CONDITIONAL | 投影調整、正式三種檢定登錄、背景執行與 H1 結果追溯。沿用 H34-ADR-02、03。需再量測欄位失效、共用快取與提交驗證成本。 |
| F | CONDITIONAL | 見 [驗證](STATISTICAL_VALIDATION.md)。已取得原生截圖與單次操作時間，不足以代表所有互動 P95 或 FPS。 |

下次接續先從 src/Standalone/ResearchPad.inl 的 Marks 分離持久標記模型，與圖表來源、版本及軸範圍對接，讓 Preview、正式匯出與載入共用。再處理 Research 布局的容器類型與可見範圍、圖表共享，最後補 UI 驗收矩陣。不要重做已核准的設計。

## H.3–H.4 integration checkpoint · schema 27 · CONDITIONAL

Design approval remains in force. Do not treat 105 CTest cases as complete GUI coverage.

|Gate|Evidence|Remaining acceptance|
|---|---|---|
|A CONDITIONAL|HalfLifeBinding in shared document bindings, document transactions, history, project codec 27. DashboardFoundationTests checks old 26 defaults, downgrade rejection, duplicate IDs and round trip. ProbeSmoke verifies pin/lock/remove/undo/redo, mode restore and inverse outside viewport.|Next start at ResearchPad.inl draw/query. Extract common chart transform and versioned source resolver for Visualization, Statistics and Dashboard, distinguish aggregated samples, fail closed on missing sources, integrate formal export. GUI file reopening and external undo while pane stays open pending.|
|B CONDITIONAL|ProbeBoard repeated XY pairs to reach 2/5/12/24/36/48/50 specs from the same first candidate page. Each step verifies list count after undo and redo. Last page has two visible charts, inspect probe-board-final-50.png.|Not 50 distinct pairs. Heterogeneous containers, align, pan/zoom, cross-selection propagation and full page state checks pending.|
|C CONDITIONAL|Normal and Bernoulli parameters now editable and evaluated via shared model. Existing AST text, matrix and formula flow retained.|Full math typography, per-variable semantics, probability binding, weighting, alignment UI, error locations and dependency management pending.|
|D CONDITIONAL|Existing single and two-sample and chi-square routes reviewed. Known sigma mean and probability smoke verified.|Full GUI sampling, sampling distributions and all inference paths not certified.|
|E CONDITIONAL|See STATISTICAL_VALIDATION.md. Candidate staging and replacement remain expensive. Refresh checks existing formula outputs then scans argument values for changes. No cache or validation bypass.|Profile stage/Replace and GUI notifications separately before optimization.|
|F CONDITIONAL|ProbabilityModelTests with CSV uses real registry, Statistics::Run, Preview permission denial/cancellation/stale checks, BMI, chart projection, Research card commit and Undo/Redo.|In-process test caller uses EditorStateSession. No general permission enforcement for board actions, standalone saved chart or durable operation replay.|
|G MANUAL PENDING|Release 105/105, Debug 105/105. Release /UNDEBUG and compile-time NDEBUG guard in ProbabilityModelTests. Initial Debug LNK1163 did not recur after targeted relink and complete builds. Native dark English captured.|Light, Chinese, IME/focus, densities, 100/125/150/200% DPI, small windows, long labels, long-duration stability and production Save/Open still pending.|

Reproduction from repo root: build_pr120 Release, ProbabilityModelTests.exe with downloaded Basic_S_Test_100000.csv as sole argument. In docs/research/benchmarks/phase_h, ProbeSmoke.ps1 and ProbeBoard.ps1 reuse StudySmoke.cs and DashboardSmoke.cs. Run drivers from root with PROBE_RUN set to r1 through r5 for Smoke and final for Board. ProbeSummary.ps1 aggregates five smoke logs. Build/test logs in build_pr120/probeFinal{Build,Test}{Release,Debug}.log.

## F1 checkpoint · ICIA · CONDITIONAL · 2026-12-14

Use Workspace → ICIA coordinate probe (F8) after Apply in Visualization, with a saved life table selected in Statistics, with a selected visible card in Dashboard, or with Math Pad on Half-life / Normal PDF. This opens a shared native inspection dialog. Use X → Y or Y → X, select a hit to locate it, choose fixed XY or a live condition, enter a tick, and Pin. To edit, select a marker first. PNG saves this inspection view. Escape returns to the owner. For linear or step queries select a line with strictly increasing X, complete numeric pairs and the requested semantics. Click in the plot to populate coordinates. A cursor position without a matching observation is labelled Cursor.

|Scope|State|Evidence and remaining work|
|---|---|---|
|F1.1|CONDITIONAL|Three workspaces invoke a shared inspector with applied document data. Math Pad decay evaluation and inverse use the same functions. Existing schema 27 pins remain managed by Math Pad, mirrored in inspection. No inline overlays on original canvases.|
|F1.2|CONDITIONAL|Discrete, explicitly linear and step, half-life and normal PDF, life-table age/lx. Grouped, filtered and aggregate mappings report unsupported. General analytic AST probe and other distributions not yet routed.|
|F1.3|CONDITIONAL|Crosshair, hit paging, locate, custom ticks, fixed and live XY/ratio conditions, edit, lock, visibility, delete and history. F8/Escape verified at entry/exit via driver commands. Dense lines remain visually congested.|
|F1.4|CONDITIONAL|Schema 28, 27 compatibility and downgrade guard. Dedicated PNG includes visible markers and excludes pointer state. Synthetic life project reopened via UI. Ordinary main-chart and board-wide export backends do not yet composite these guides. Other source types need full GUI save/reopen, duplicate-card and rebind verification.|
|F1.5|CONDITIONAL|Local caller in DashboardFoundationTests invokes inspect/edit, including permission, revision, missing-pair, two-root density, fixed/ratio and lock/history cases. The caller supplies trusted permission context. No external model.|
|F1.6–7|CONDITIONAL|See STATISTICAL_VALIDATION.md. Snapshot extraction and GDI chart cache construction are synchronous on open. Mouse timing excludes UI presentation. Long-duration resources and independent counts of paint, projection and stats remain unverified.|

Continue F1 before F2. Start with shared resolution and marker drawing in src/Standalone/ChartProbe.inl and the actual axis geometry in src/Standalone/BasicSMain.cpp preview and still-export paths. Preserve separation between the inspection viewport and original axes. Do not reuse ICIA bitmap pixels as original plot coordinates. The previous F5 candidate construction, commit, Live and full projection measurement backlog is unchanged.

Final F1 checkpoint evidence: build_pr120/f1currentBuild{Release,Debug}.log and f1currentTest{Release,Debug}.log. Serial Release 105/105 (10.94 s) and Debug 105/105 (20.59 s). Focused ProjectSerializerTests, ProbabilityModelTests and DashboardFoundationTests 3/3. A prior concurrent GUI test run aborted in MindMapWindowRuntimeTests. Standalone recheck and serial suites passed, root cause not established. Native smoke suffix final, project suffix roundtrip. No F2 changes. The normal PDF title currently includes machine-readable parameter identity, and marker editing remains modal. See H34-ADR-05 and STATISTICAL_VALIDATION.md.

## H.3–H.4 Consolidated Final Integration · 2026-12-14 · CONDITIONAL

Supersedes F1-first sequencing above. Keep the original acceptance criteria across all workstreams. Evidence below relative to benchmarks/phase_h. H34-ADR-06 and H34-ADR-07 record storage and display decisions.

|Checklist|Status|Evidence and remaining work|
|---|---|---|
|ICIA, identity and markers|CONDITIONAL|F8 shared inspection covers life, normal PDF, decay, original numeric scatter and line, unfiltered board XY. Original chart axes now drive Ctrl hover and guide composition. board29-combo-board-marked.png. Still modal for editing. Verify stale sources, duplicates, all render paths, ticks and drag.|
|Adaptive range|CONDITIONAL|Schema 30. In sampled F8 enter X− X+ Y− Y+, Range or Full. Select an outside result to restore full extent. No bar cropping or auto outlier removal. range30-band.txt checks history, locate, reset and inspection PNG on 100k. f1-range30.txt restores lower X=2 and one life marker. Extreme values, zero, negative, crossing, legacy and collapsed bounds tested in DashboardFoundationTests. Unsupported grouped/filtered series, regression and mean overlays, analytic windows, SVG and video parity remain limited.|
|Dashboard|CONDITIONAL|board29-combo-{mixed,undo,redo,present,zoom}.png. Four visible slots, 50 saved specs. Content menu, multi-select alignment, presentation, Ctrl wheel and middle pan. Table is a preview. Value uses first row identity. Notes and math are text. Pending arbitrary row picker, direct analysis/model cards, filter propagation, zoomed gestures and mixed export coverage.|
|Math Pad|CONDITIONAL|PadIntegration29 and BoardMixed. Typed weight vectors in vector/matrix tools support frequency, probability, time and custom. Existing formula preview and Live apply retained. Remaining richer AST layout, variable metadata, completion, probability binding and explicit multi-source join UI. No implicit row-index join.|
|Inference|CONDITIONAL / FAIL at large n|Native mean Z works. pad29-native.txt and variance screenshot show the 100k variance test cannot run under the existing n=2..201 guard. Preserve the guard until tails and inverse accuracy are verified. Sampling, goodness-of-fit, independence, one/two-sample coverage and formal method UI require further checks.|
|Shared operations|CONDITIONAL|viewport30.csv covers local caller permission, cancellation, stale result, summary, BMI, chart, board, restoration. Marker contracts tested separately. Pending consolidated durable audit log and permission context across consumers. No LLM.|
|Performance|CONDITIONAL|STATISTICAL_VALIDATION.md, transaction29-summary.csv. Full candidate swap instead of per-row detach. GUI single observations in pad29-native.txt preview/apply BMI 243/50 ms, Z 304/67 ms, Live 532 ms. Different boundaries than core. More warm runs, projection, UI queue, presentation and sustained resources pending.|
|Native acceptance|MANUAL PENDING|Verify Light/Dark, EN/zh-TW, both densities, DPI 100/125/150/200%, IME, focus, narrow windows and long labels. Review export annotation visibility on small cards.|
|Optional range extensions|PLANNED|Presets and robust flags, nonlinear and broken axes, insets, synchronized viewports.|


Latest exact checkpoint · 2026-12-14 · build_pr120/Release/BasicS.exe SHA256 ED0D05DC464B1D363029F51147930D79E0A4D0DD45A04E9DFCBFB9B3FCC6007C. Full rangeExportTestRelease.log 105/105 in 12.47s, rangeExportTestDebug.log 105/105 in 22.83s. viewport30.csv confirms unchanged full typed summary and registry on 100k. These do not supersede UI acceptance.

**Resume here**: ExportViewport.ps1 (new PROBE_RUN suffix) drives File command 40980, reaching the native save picker. Automated Save failed to produce the main PNG using both absolute fixture and temporary paths. Dashboard PNG step not reached. No claim of a renderer failure or of export parity. Do not repeat picker-only retries. Separate export-to-path from file selection at BasicSMain.cpp ExportPreviewPng, exercise the same RenderPreviewSurface and encoding through the existing native probe configuration, and verify actual images against range30-band-original.png and range30-band-dashboard.png. Inspect main and board annotation counts, visibility, alpha, X labels, small widths and marker placement. F8 PNG evidence is separate. Verify by hand using File → Export current chart or dashboard PNG. Previous native picker attempts are retained as troubleshooting data. Continue variance large-n verification and the open matrix above. Preserve old logs and user edits.


## H.3–H.4 Consolidated Final Integration · latest verified state · 2026-12-14

Supersedes the earlier “Resume here” and the old variance failure. No change to schema 30. Full checklist above remains open except where updated here.

|Area|Evidence and acceptance|
|---|---|
|Large-sample variance|PASS for tested cases. StatisticalInference.cpp now checks convergence, stabilizes the gamma factor and rejects unrepresentable small quantiles. ProbabilityModelTests --chi and CheckLargeChi.py passed 171 comparisons. PadIntegration29.ps1 on the 100000-row Age column passed 5 independent checks. See largeChiNative.csv and pad29-largeChi-variance.png. Age distribution assumptions are not inferred from passing the fixture.|
|PNG renderer and persistence|PASS for main and whole two-card board in the Release harness. Actual production defect in BGRX→BGRA alpha conversion fixed. White-on-white default labels and missing local X ticks fixed. Before/after project Save As → New → Open, range30-ticks and range30-reopen exports match byte-for-byte. Both have alpha 255, the R1 guide and label, axis numbers and outside banner. See png-reopen.csv.|
|Windows save picker|MANUAL PENDING. File command 40980 opens the standard chooser, scripted acceptance failed. PngPathProbe.cpp supplies only the two PNG paths in a separately linked test build. Ordinary Save/Open, renderer and WIC encoding remain in use. Cannot certify the actual Save button from this test.|
|ICIA and Dashboard|Shift+click on an unfiltered, original numeric XY card selects exact row IDs in a six-DIP radius. Highlight only visible compatible cards from the same dataset revision. Esc clears. Filtered/aggregate paths excluded. Transient GDI overlay after raster blit, not serialized or exported. Display capped at 2048 candidate marks per target, selection retains all contributors. No automatic downstream filter or recursive document update.|
|Performance and robustness|CONDITIONAL. IntegrationRepeat.ps1, transaction29-current.csv and current-summary.csv contain 10 first and 30 repeat measurements. Repeat stage/commit/Live/projection P50 212.78/107.90/183.06/185.27 ms, P95 262.71/126.38/229.95/214.02 ms. Slower than historical recordings. Different process conditions and added checks preclude causal attribution. No claim of speedup.|
|Shell stability|SwitchResources.ps1 before brush, switch-h34.txt. 36 cycles Data→Visualization→Dashboard over 75.85 s. Last 30 command P50/P95 ms 48.47/62.18, 27.72/35.82, 28.82/45.08. First/last board GDI 325/325, USER 259/256, handles 750/725. Five seconds idle process CPU delta 0 ms. Synchronous command dispatch excludes paint and presentation. Long soak, current UI DPI/IME and frame pacing remain pending.|

### Reproduction and manual review

From the repo root build BasicSStandalone Release, then run benchmarks/phase_h/BuildPngPathProbe.ps1 under docs/research. In fresh Windows PowerShell processes use PngPathCheck.ps1 with a new PROBE_RUN per run, CHECK_REOPEN absent for baseline and 1 for a full project round trip. VerifyExport.py reopen compares the archived decoded pixels to ticks. The test-only generated vcxproj in build_pr120 reuses the Release objects except the main translation unit. No application build configuration change.

In BasicS.exe import Basic_S_Test_100000.csv, bind RecordID/Age to scatter and press F8. Pin (1,90) with tick R1. Set X [−50,500], Y [35,95]. Close F8. Use File → Export current chart or dashboard PNG, select a new file and click Save. Check 99608/100000 outside, R1, X and Y numbers and opaque plot. Repeat for an Age/Height_cm and Age/Weight_kg board, selecting the first card with (45,169.99) pinned, X [40,70], Y [145,180]. Check 61477/100000 outside on that card only. Reopen project, repeat, and check transient hover and linked selections are absent from exported output.


### Consolidated integration checkpoint · 2026-12-14 · linkedAst

Release BasicS.exe SHA-256 92E3C9EA1C96873BC1ED15DF733BFBAEF72D7D501ADD34625919511E585958A2. Evidence names below are relative to benchmarks/phase_h. Retain the preceding schema 30, independent chi-square and PNG evidence.

| Scope | Evidence and acceptance boundary |
|---|---|
| Dashboard linked selection | CONDITIONAL. In two visible original XY cards using the same unfiltered source, Shift+click a point, then Esc. ResearchBoard::Brush uses source row IDs and the document epoch. BoardBrush.inl composites transient marks over cached frames, with a display cap of 2048 marks per card. No change to the underlying selected IDs or exported image. LinkedBoard.ps1, brush-final-{baseline,linked,clear}.png show highlight counts 0/0 → 244/379 → 0/0. First command pair 16.7647 ms, 30 repeats median 12.2593, P95 21.4243, max 28.597 ms during a concurrent build. Not click-to-display latency. Aggregate or filtered sources and general scoped filtering remain open. |
| Math Pad | PASS for the tested expressions only. PadIntegration29.ps1 with fresh PROBE_RUN, pad29-ast.txt and pad29-ast-{ast,syntax,variance}.png. Type sqrt(x^2)+abs(x) with x=1, check (√(x²) + \|x\|) and 2. Type x+*5 and check position 3. Complete sq in the middle of an expression and check the suffix. 100k single-run BMI preview/apply 179/53 ms, standardization 182/51 ms and Live 337 ms. Not comparative medians. Probability bindings, full variable semantics and multi-source alignment UI remain conditional. |
| Inference | PASS for the covered large variance path. PAD_TEST_RUN=ast CheckLargeChi.py, 171 independent distribution checks and 5 native Age checks. No claim of comprehensive T/F or sampling UI coverage. |
| Regression | Release 105/105 in 16.41 s. Initial Debug 104/105 during concurrent GUI soak. MindMapWindowRuntimeTests.cpp:459 connector selection assertion followed by 120 s timeout. See build_pr120/linkedAstTest{Release,Debug}.log. |


SwitchResources.ps1 with SWITCH_SOAK=1, PROBE_RUN=ast-soak, then python SwitchSummary.py ast-soak. See switch-ast-soak.txt and .csv. 100k rows, two charts, 150 cycles, 450 switches in 344.301 s with 650 ms settling per command. First six cycles excluded per mode. P50 / nearest-rank P95 / max synchronous WM_COMMAND in ms (144 each), Data 108.73 / 145.50 / 214.89, Visualization 53.66 / 92.76 / 213.28, Dashboard 111.17 / 247.29 / 284.93. Early overlap with Debug build/tests. No inference about compositor frame intervals or causal regressions. GDI 325 → 325, peak 331, handles 710 → 673, peak working set 299929600 bytes and private 251666432 bytes. Same-mode Data private grew 172011520 → 194818048 bytes. Final 5 s CPU delta 0 ms at process timer precision. CONDITIONAL for longer stability and responsiveness. No assertion of zero leaks.


**Latest resume point · linkedLocale, 2026-12-14.** The linkedAst Debug isolated test passed in 13.65 s, serial 105/105 in 46.68 s. Cause of intermittent connector assertion unresolved. Do not overlap desktop automation with GUI regressions.

AppearanceNative.ps1 reproduced stale English status and summary hints on switching to Traditional Chinese (appearance-ast-1-40100.png). DataWorkspace.cpp now renders canonical placeholder keys through PropertyRows and refreshes selection status only when that status is current, preserving progress and error messages. Rechecked 100000 rows at 120 DPI (125%), appearance-locale-{0,1,2,3}-{40100,40101}.png, in order dark English comfortable, dark Chinese compact, light English compact, light Chinese comfortable. Verified localized hints and status in the four Data captures. Visualization captures are smoke evidence only. No OS DPI change. PASS scoped to observed labels.

Latest Release SHA256 03FEEBA3C93D5B4A3C7D43E3D02AE323FD7E5BA874B9D496FA36A1BBA5CC3D7B. Debug and Release builds PASS. linkedLocaleTestRelease.log 105/105 (11.83 s), linkedLocaleTestDebug.log 105/105 (42.19 s). Prior performance and numerical evidence retains its original run IDs.

Next work remains in the same checklist. Profile mode 40104 and 40100 dispatch without concurrent builds, isolating reactivation, projection and layout before changing caches. Extend source-scoped selection beyond BoardBrush.inl's same-source XY subset. Retain open ICIA, Dashboard, Math Pad, inference GUI and local operation log coverage above. MANUAL PENDING for real PNG picker confirmation per prior instructions, 100/150/200% DPI, IME, sustained resource stability and end-to-end presentation latency. No full milestone acceptance.


### H.3–H.4 closure check · 2026-12-14 · semFinal

Baseline master and locally tracked origin/master both 34e0fffe35ed47b8995b8ba539f948a54562bbfe. 90 modified and 63 untracked entries on entry. Existing work preserved without staging or committing. GitHub open PR metadata returned HTTP 404, no matching pull head found for HEAD, PR status unverified. CONSTITUTION §9 ends at v1.00, no pre-existing H.5 method roadmap located in the Markdown search. Requested H.5 scope remains provisional. No H.6 work.

| Check | Status | Evidence |
|---|---|---|
| Grouping semantics | PASS for observed cases | Physical payload remains separate from DatasetValueType, column role and per-analysis group/measure. No name inference. Numeric group codes remain exact. Text keys 001 and 1 count 3 and 2 in frequency-sem1.png. Run FrequencyNative.ps1 with a fresh PROBE_RUN. Native history 1 → 0 → 1. See H-DESC-1. StatisticalEngineTests covers registry publish/restore, two distinct adjacent Int64 keys over 2^53, invalid group, missing policy, ID role rejection. No schema migration. |
| Cross-consumer semantics | CONDITIONAL | Numeric measure selection excludes explicit RelationId/BranchId in statistics and Pad selectors. Other consumers and direct formula APIs still require audit. Measurement scale is not universally encoded by existing column roles. Explicit nominal vs ordinal vs continuous choices and round trip of new group-only results through a file still require verification. |
| Mind Map connector | CONDITIONAL | Runtime HitConnector uses PresentationNode, while test used midpoint of final document anchors immediately after RouteStraight. Wait up to 3 s pumping real motion before using final coordinates, retain the selection assertion. Plausible race, no proof this caused every earlier failure. |
| Regression before deferred exit | PASS | semFinalTestRelease.log 105/105 12.16 s, semFinalTestDebug.log 105/105 23.64 s. Earlier focused 2/2. Release Mind Map test binary predated the added motion wait. |
| H.5.1–H.5.6 | NOT STARTED | Shared scale/role compatibility across consumers and persistence not yet established. No assumption that core regression alone establishes readiness. All other linkedLocale items remain open unless explicitly retested. |


### Follow-up evidence · semDeferred and semSaved

Release SHA-256 7DAA968911DC82E4A2524E73B5FC6E7BC59C3F165E7D6FB7AF3633359829E4E3. GitHub connector also returned UNAUTHORIZED. No remote change, no new commit. No new dependency or expense.

SwitchWorkspace previously called LeaveBoard, restored all editor HWNDs, ran editor layout and requested a new preview before immediately hiding the editor and clearing board projection slots. DashboardPanel.inl now defers that work on entry into Data or Statistics. The editor restore list survives the hidden period, preview resumes on return. Same 100k CSV, two visible cards, 36 cycles, one process per build, no concurrent GUI tests or builds. SwitchResources.ps1 with PROBE_RUN=semBefore then semAfter, SwitchSummary.py using each suffix. Raw switch-sem{Before,After}.txt and .csv. First 6 cycles excluded. WM_COMMAND milliseconds only.

| Destination | P50 before → after | P95 before → after | Max before → after |
|---|---:|---:|---:|
| Data | 49.41 → 28.33 | 57.27 → 37.80 | 71.15 → 41.90 |
| Visualization | 28.75 → 27.46 | 35.02 → 36.00 | 37.69 → 38.52 |
| Dashboard | 29.58 → 30.35 | 38.01 → 42.10 | 55.26 → 43.67 |

CONDITIONAL. Data entry improved on this machine. Do not claim a uniform gain or infer frame intervals. Post-run GDI 325→325, handles 753→725, peak working set 285503488 bytes, private 233664512 bytes. Both idle samples recorded 0 CPU ms over 5 seconds. Three end captures match below title bar except the Visualization navigation focus indicator. Verify keyboard focus and longer sessions manually. semDeferred full Release 105/105 12.09 s and Debug 105/105 22.11 s include the connector wait.

PASS for new independent rerun. Release ProbabilityModelTests --chi and PadIntegration29.ps1 with PROBE_RUN=semFinal, CheckLargeChi.py using the semFinal evidence directory and PAD_TEST_RUN=semFinal. 171/171 and 5/5, native p relative error 6.2323e-11. semFinal/largeChi{,Reference,Native}.csv and pad29-semFinal-variance.png. No new statistical estimator or external reference introduced.


**Resume semSaved.** PASS for group-only source, counts and grouping column restored from a temporary .bspj via ProjectSerializer Save/Load. StatisticalEngineTests covers the real file round trip. semSavedTestRelease.log 105/105 in 11.65 s and semSavedTestDebug.log 105/105 in 22.34 s. Native count/undo screenshot predates only the deferred board exit and additional test changes.

H.5 prerequisites 1 and 3 CONDITIONAL for broader inference and result compatibility, 2 CONDITIONAL for numeric-coded roles, 4 PASS, 5 CONDITIONAL pending cross-consumer role validation, 6 local baseline identified but PR visibility MANUAL PENDING. H.5 remains NOT STARTED. Continue at ResearchFormula.cpp numeric binding vs ResearchPad.inl selector and DashboardPairs.h eligibility. Verify role-aware counts, category filters, exact Int64 keys and ordinal order through chart consumers and formula replay before broadening scope. Preserve existing stored formula behavior or provide explicit compatibility diagnostics. Continue linkedLocale open checklist including native picker, IME and DPI. No user acceptance implied.


### Resume roleFinite · 2026-12-15 · H.3–H.4 CONDITIONAL

Same master HEAD 34e0fffe35ed47b8995b8ba539f948a54562bbfe, no new commit, no staging. Release BasicS.exe SHA-256 90DB6AD95B6BC77EA780958E7578DB784741E08B537F410A2CC91D0420615399. NT$0. See ADR H34-ROLE and method H34-PAIR.

| Check | Result | Evidence |
|---|---|---|
| Role eligibility | PASS scoped | ProbabilityModelTests rejects declared relation/branch identifiers in formula plans and probability binding. Confirmed quantitative Dashboard candidates cannot override an ID. Role-only incompatible Live transaction preserves dataset and revision. |
| Scope and order | PASS scoped | DataTransformationPipelineTests and DatasetStatisticsTests. Declared z Low before a High. Greater than z selects rows 2 and 4 in both paths. Nominal ordered comparison and unknown level rejected. Equality works. No automatic reinterpretation of all integers as continuous. |
| Pearson and covariance | PASS scoped | Before correction build_pr120/pearsonBefore.txt and intermediate semRole Debug had 7 failed checks. Independent Python Decimal 100-digit raw moment identity vs actual scaled C++ values, 8/8, max absolute 6.99e-17. Absolute tolerance 1e-13 for bounded coefficients allows accumulation rounding. Run python docs/research/benchmarks/phase_h/CheckPearsonScale.py after building Release ExploratoryStatisticsTests. Raw pearsonScale.csv. Covariance alternating ±1e300 with ±1e-300 population 1 and sample 1.2. Overflow and underflow rejected. Invalid, NaN and infinity rejected by dataset correlation methods. |
| Latest full regression | PASS | build_pr120/roleFiniteFullTestRelease.log 105/105 12.83 s, roleFiniteFullTestDebug.log 105/105 24.97 s. |
| Native | PASS scoped | FrequencyNative.ps1, PadIntegration29.ps1 with PROBE_RUN=roleFinite. frequency-roleFinite.txt two groups, history 0 → 1. pad29-roleFinite.txt. roleFinite/largeChiReference.csv 171/171 and largeChiNative.csv 5/5 via CheckLargeChi.py and new --chi output. |
| H.5 prerequisites | CONDITIONAL | Regression and local traceability PASS. Replaying pre-change lexical ordinal filters may change the sample. An existing nominal inequality can fail on recompute. Schema does not identify predicate semantics. Before admitting such derived inputs to H.5, test old saved pipeline load, source edit, replay and undo, distinguish frozen vs recomputed membership and provide explicit diagnostics. Do not silently rewrite saved samples. |
| H.5.1–H.5.6 | NOT STARTED | Existing exploratory Pearson/Spearman are pre-existing functions. No new correlation inference, ANOVA or post-hoc methods claimed. |
| Outstanding | MANUAL PENDING | Native PNG picker, IME, multi-DPI and prolonged stability remain open. Earlier conditional Dashboard, ICIA, Math Pad, inference GUI and AI contract checklist retained. |

Next inspect src/Application/DatasetRegistry.cpp pipeline evaluation vs persisted outputs and tests/DataTransformationPipelineTests.cpp registry fixtures. Keep existing graph and file format unless migration is justified. Do not equate per-column roles with a fully persisted measurement scale.


### orderReplay · 2026-12-15 · Schema 30 retained

Root cause: PersistentValueRecords replayed UpsertPipeline while loading saved materializations. DatasetRegistry::RestorePipeline now checks structural constraints and retains the stored table and revision. No historical sample is recomputed on Open. DataTransformationPipelineTests constructs a Schema 30 fixture matching historical lexical behavior. This is a generated compatibility fixture, not a recovered user project. Empty output r9 survives encode/decode, a dependent source write rolls back, explicit Apply yields rows 20/40 r10, Undo/Redo restores the two historical states, second round trip and edit produce three rows r11. Focused tests 2/2 including ProjectSerializerTests. Revision overflow now rejects publication.

Manual: choose a saved output with an unmarked ordered category filter in Data, click Transform. Cancel leaves the document alone. No starts a separate transformation. Yes loads existing steps. Inspect the declared order, change nominal inequalities to meaningful comparisons and preview before Apply. Only reviewed valid output receives basic.filter.ordinal.v1.<pipeline ID> lineage. If linked pipelines need review, resolve downstream dependencies before editing upstream data. Explicitly review any order-sensitive view filters separately. The marker concerns materialized transformation outputs. Native review prompt MANUAL PENDING.

Release 096A969A52D7418A96D4C3CABC2A4A9F86F8A2CD33FCB857E4D8013C6E1D8C2D. master 34e0fffe35ed47b8995b8ba539f948a54562bbfe plus benchmarks/phase_h/orderReplay-baseline.csv (685 files in include/src/tests and top CMakeLists). No commit or staging. Release 105/105 in 11.81 s. Historical H.3–H.4 GUI checklist remains CONDITIONAL.


### H.5 controlled start · 2026-12-15 · resume h5TauFull

orderReplay Debug 105/105 23.41 s, Release 105/105 11.81 s. Entry approved for numeric pairs. No unresolved blocker in tested measurement, pair, save/load or transaction contracts. Explicit selection only, nominal/ordinal not silently treated as numeric. Materialized historical sample guard verified on generated Schema 30 fixture. Remaining nonblocking H.3–H.4 work includes real archived files, native category review prompt, general Dashboard filters, ICIA/PNG picker, IME, multiple DPI and long-duration resource tests. No full H.3–H.4 visual signoff.

Latest Release SHA-256 3A85AFDBE0588942E254C1488C552F62374E5B199637AEF5393153A108AD14C4. h5TauFullTestRelease.log 105/105 12.22 s, h5TauFullTestDebug.log 105/105 22.90 s. Focused 2/2. master HEAD unchanged, uncommitted. NT$0.

| Scope | Status | Evidence or remaining work |
|---|---|---|
| H.5.1 pairwise coefficients | PASS scoped | association-tau-{5,6,7}.png, association-tau.txt. Native 100k Age, Height_cm, Weight_kg. 3 rows per method, Undo 3→2, Redo 2→3. H5-PAIR / H5-TAU independent 42/42 field checks. Pearson serialization tested. |
| H.5.1 inference and matrix | CONDITIONAL | Pearson two-sided zero-null and approximate 95% CI for eligible samples. Rank tests and intervals NOT STARTED. Existing matrix core only, GUI returns pair rows. Rank file round-trip and general cancellation latency unverified. |
| H.5.2 partial correlation and matrix displays | NOT STARTED | No new visual design or heatmap. |
| H.5.3–5 ANOVA, nonparametric, diagnostics, corrections | NOT STARTED | Unadjusted p only. |
| H.5.6 workspaces | CONDITIONAL | Statistics UI and shared method contract integrated. Other consumers require explicit acceptance. |

Next continue in StatisticalEngine.cpp Association and StatisticalEngineTests.cpp. Preserve the existing method semantics and saved results. Validate rank inference including ties and small samples before exposing rank p-values, define family for adjusted inference and verify rank persistence. No H.6.


## h5MatrixGroup · Phase H.5 continuation · 2026-12-15

**CONDITIONAL**. Supersedes the h5TauFull next action only. No H.6. [Methods](STATISTICAL_METHODS_REGISTER.md), [validation](STATISTICAL_VALIDATION.md#h5matrixgroup), [raw evidence](benchmarks/phase_h/finalMatrixGroup/), [decisions](ARCHITECTURE_DECISIONS.md). Latest build_pr120/Release/BasicS.exe SHA-256 377B00C743A81EDDCEF62A9831259AEDE368FC0F168D9DDBFEB364BA9D207679. Extra spending NT$0.

| Checklist | Status | Evidence / remaining |
|---|---|---|
| Baseline and regressions | PASS | master 34e0fffe35ed47b8995b8ba539f948a54562bbfe. Release/Debug 105 each. v1 reference 42/42. No Schema or H.3–4 history rewrite. |
| Rank inference and matrices | CONDITIONAL | v2 native heatmap, directions, masks, pairwise/listwise, planned-family Holm/Bonferroni/BH, seeded permutation and asymptotic paths. 207/207 numerical fields. Further exact tied cases, MC calibration, extreme tails, 32-column UI and matrix-specific export remain. |
| Group methods | CONDITIONAL | 207/207 reference comparisons including repeated samples. Single-control partial, classical/Welch, mean/median deviation tests, balanced two-way, independent and repeated rank tests. GUI automation and negative checks in validation. No arbitrary multivariate control solver. |
| Unbalanced factorial, Tukey HSD, Games–Howell | NOT STARTED in production | Current two-way rejects unsupported layouts. No simultaneous post-hoc interval claims. |
| Scatterplot matrix, grouped box, means with intervals and interaction plots | NOT STARTED for H.5 | Heatmap does not replace these views. |
| Data / Statistics | CONDITIONAL | Registry, history and selected round trips verified. Full UI Save/Open, copy/export and revision invalidation matrix pending. |
| Visualization, Dashboard, ICIA, Math Pad, Workflow, Mind Map, AI Readiness | MANUAL PENDING for inherited routes | Bespoke H.5 adapters NOT STARTED. No new AI service. |
| Light/dark, bilingual, DPI and stability | MANUAL PENDING | Dark English native samples. Long names and native selection still need review. Pending presentation latency, true input latency, prolonged CPU/GDI/handle checks. |
| FAIL | No failing latest CTest case | Does not clear older limitations or unsupported cases. |

Carry H.3–H.4 legacy project fixtures, ordering dialog, PNG picker automation, IME/DPI and long-session checks forward. Do not reclassify as passed.

### Traceability and resumption

[Git snapshot](benchmarks/phase_h/h5MatrixGroup-status.txt) and [SHA inventory](benchmarks/phase_h/h5MatrixGroup-sources.csv). 90 modified and 69 untracked status entries including collapsed directories, no staging. Across include/src/tests and CMakeLists, 88 modified and 53 untracked paths byte-identical to orderReplay. Four paths new and five changed since then. This is a content delta, not evidence of authorship. No remote PR status verified (connector authentication and unauthenticated 404). No commit, push or cleanup.

Proposed review sequence after authorization and hunk-level attribution: preserve H.3/4 baseline separately. Isolate AverageRanks.h and ExploratoryStatistics.cpp extraction. Review MultipleComparisons.h, RankInference.inl and matching StatisticalEngine.h/.cpp, codec and tests together. Then GroupInference.inl, its method entries and tests. Then StatisticsWorkspace.inl, native scripts and sanitized documentation. Exclude private CSV, local paths and unrelated artifacts from PRs. Verify each candidate independently on a separate authorized baseline.

Resume from h5MatrixGroup. Start with the unverified tails and ties in src/RankInference.inl and tests/StatisticalEngineTests.cpp, supplement CheckMatrix.py with independent exact permutations. Next validate a studentized-range SF and quantile against independent values before connecting classical pooled and Welch unequal-variance post-hoc paths in src/GroupInference.inl. Keep simultaneous intervals and family IDs distinct. Continue the outstanding plots, detailed diagnostics, workspace transfers and export checks in src/Standalone/StatisticsWorkspace.inl. Use fresh evidence tags, preserve existing logs and user changes. No H.6.

## h6LinearNative · 2026-12-15

Supersedes the h5MatrixGroup resumption instruction. h5DesignQR passed restricted H.6 entry and numeric linear model integration began. H.5 remains CONDITIONAL. Use [current status and exact continuation](../development/CURRENT_STATUS.md) and [validation](STATISTICAL_VALIDATION.md) for the acceptance matrix. No H.7.
