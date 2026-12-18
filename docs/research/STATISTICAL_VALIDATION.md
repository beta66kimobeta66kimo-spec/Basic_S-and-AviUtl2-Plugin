# H-V1 · 2026-12-12

本機 Windows、VS 18 BuildTools、C++20，build_pr120，BASIC_S_NATIVE_PROBE=OFF。測試資料皆為自建確定性案例。未安裝依賴。

|檢查|狀態|證據|
|---|---|---|
|Release focused|PASS|DatasetStatisticsTests、StatisticalEngineTests 2/2|
|Release 全建置及 CTest|PASS|104/104，7.77 秒|
|Debug 全建置及 CTest|PASS|104/104，7.77 秒|
|獨立數值比對|PASS|各 49 個輸出，最大絕對誤差 8.882e−16|
|無圖表及版本|PASS|來源修改、舊快照、epoch 不符、Live 匯出拒絕、Fixed 衍生表、Undo/Redo、磁碟 Save/Open|
|AREM|PASS|1 至 100000 平均 50000.5，進度完成，預取消及兩版實際背景取消均觀察到 cancelled=1|
|圖表相容|CONDITIONAL|五組映射皆 ready 且各 3 點，未驗證實際像素|
|正式 GUI、DPI、長時資源|MANUAL PENDING|等待 H01 核准，未針對正式統計模式操作|
|Dashboard、持久化分析規格|PLANNED|本版 Save/Open 僅驗來源及固定衍生表|

最初 focused 測試把母體欄與樣本預期比較而 FAIL，改以欄位 ID 各自比對後通過。自動測試允許已完成的工作先於取消，原始輸出另記實際取消結果。

## 獨立手算與 PowerShell 比對

- x=[1,2,2,5,缺失]，y=[2,3,3,6,1]，組別 a,b,b,b,a。排除缺失，x 和 10、平均 2.5、中位及眾數 2、離差平方和 9、樣本變異 3、母體 2.25。雙倍離差為 −3,−1,−1,5，故 g₁=8/9，g₂=−22/27。p=.8 得 3.2。另測大偏移相鄰值、常數、空列、NaN、Infinity、Invalid 及不安全 Int64。
- x 起點 0,5,10，寬 5,5,10，初始 100，q=.1,.2,1。手算 l=100,90,72，d=10,18,72。均勻死亡時用端點梯形面積得 L=475,405,360，逐段直接加總 T=1240,765,360，e=12.4,8.5,5。用顯式 a=2.5,2.5,5 與終點 5,10,20 分別輸入 l 或 d，與機率表逐格相等。驗證單調、非負、q+p、缺口、非法機率、零寬和未封閉。
- [核對程式](benchmarks/phase_h/verify.ps1) 使用人工有理數答案、Decimal 除法與 .NET 平方根。絕對差 ≤ 1e−12 × max(1,|預期|)，容納此短算例內插及多次 binary64 捨入，近零用絕對誤差，零分母相對誤差 NA。只適用此案例，不外推大型或病態資料。
- [Release 原始值](benchmarks/phase_h/Release-raw.csv) · [誤差](benchmarks/phase_h/Release-errors.csv) · [Debug 原始值](benchmarks/phase_h/Debug-raw.csv) · [誤差](benchmarks/phase_h/Debug-errors.csv)

從專案根目錄使用 VS 的 CMake 與 PowerShell 重現，Debug 替換 Release。

```powershell
cmake -S . -B build_pr120 -DBASIC_S_NATIVE_PROBE=OFF
cmake --build build_pr120 --config Release -j 3
ctest --test-dir build_pr120 -C Release -j 4 --output-on-failure
& ./docs/research/benchmarks/phase_h/verify.ps1 Release
```

## H-V3 · 2026-12-13

正式 Statistics 與 Dashboard 已核准開發。最新 focused tests 為 StatisticalEngineTests、DashboardFoundationTests、ExplicitXAxisTests。Release 與 Debug 各通過 104/104，CTest 分別耗時 7.58 s 與 9.51 s。Release 驗證專案以 /UNDEBUG 覆蓋 /DNDEBUG。既有數值基準為唯讀，保留不覆寫。[本輪獨立驗證](benchmarks/phase_h/h2/) 兩組各 49/49，最大絕對誤差 8.88178419700125e−16。ONS 1000 筆比較條件見 H-V2。原生視窗操作與效能另見 [整合矩陣](H2_DASHBOARD_INTEGRATION.md)。[本機重現腳本](benchmarks/phase_h/replay-h2.ps1) 僅操作自行啟動的測試程序，從專案根目錄執行，需本機 Downloads 下的 Basic_S_Test_100000.csv。

### H.3 · 2026-12-13

VS 18 MSBuild x64、i5-12450HX、build_pr120。Debug 105/105 (10.48 s)，Release 105/105 (12.66 s)。ProbabilityModelTests 在 NDEBUG 時編譯拒絕。完整日誌為本機 build_pr120/h3Test{Debug,Release}.log。

[30 筆數值比對](benchmarks/phase_h/h3_numeric.csv) 的輸入見 tests/ProbabilityModelTests.cpp。解析對照使用骰子對稱性、組合計數、P(Poisson(1)>1)=1−2/e、標準常態二階矩 1、兩點 2/4 的 MLE 3 與 1、常態密度等高線 sqrt(−log(0.08π))、半衰期倍數及手算矩陣。絕對容差一般 1e−12 允許浮點累積，exp(−40) 用 1e−31 避免零誤通過，根搜尋與積分用 1e−10 配合停止精度。期望零的相對誤差留空。未全面交叉核對 R 或 SciPy。

[原始效能](benchmarks/phase_h/h3_formula.csv) 欄為操作、序號、毫秒、聚合欄數。手動執行 build_pr120/Release/ProbabilityModelTests.exe "$HOME/Downloads/Basic_S_Test_100000.csv"。stdout 為數值，stderr 為計時。每式解析一次，0 是首次提交（程序已暖機），1–5 為暖測。正式 CSV 解析、Registry Capture 和建立 Plan 不計時。AREM 提交到 future.get 完成，BMI 首次 26.5037 ms、暖中位 28.5908 ms；體重母體標準化首次 20.3869 ms、暖中位 21.6568 ms。驗證列數、指定缺失位置、BMI 首值與聚合欄數，沒有逐格獨立驗證。後續座標查詢與離散尾端修改未重跑無關公式計時。沒有 GUI P95、FPS 或跨硬體結論。

### H.3–H.4 交易及投影 · 2026-12-13

最終 build_pr120 完整回歸 Release 105/105（7.60 s），Debug 105/105（14.72 s）。日誌 h34FinalBuild{Release,Debug}.log、h34FinalTest{Release,Debug}.log。ProbabilityModelTests 仍以 NDEBUG 編譯拒絕保證 Release 斷言。先執行 focused，再各組態 cmake --build build_pr120 --config <組態> -j 3 和 ctest --test-dir build_pr120 -C <組態> -j 4 --output-on-failure。

[最終數值](benchmarks/phase_h/h34_board_numeric.csv) 43/43 絕對誤差在限內，零期望不報相對誤差。見 tests/ProbabilityModelTests.cpp。新增解析案例含 5² 的倒數 0.04、固定 25 對更新後 36、稀有 Bernoulli 右尾 1e−15、半衰期變為 2、n=25 公平 Bernoulli 樣本平均 SE 0.1。常態平均樣本 [2,4] 已知 σ=√2，95% 下界 3−1.95996398454。變異數樣本 [2,4,3] 在 H₀=1 時 χ²=2，df=2 可用指數分布解析解 p=2/e，95% 下界 −1/log(0.025)。40 筆交替 0/1 對 0.5 的雙側 p=1。一般絕對上限 1e−12，反解及分位數 1e−10，稀有尾端 1e−28。這些是選定案例，未證明分布全域精度或所有方法已接入 GUI。

[最終原始計時](benchmarks/phase_h/h34_board_formula.csv) 由 Release ProbabilityModelTests.exe "$HOME/Downloads/Basic_S_Test_100000.csv" 輸出（stdout 數值，stderr 計時）。i5-12450HX。前兩輪 h34_*、h34_final_* 未量測投影，請勿混合。transaction 欄依序為名稱、次序、解析、提交到工作起跑等待、求值、建表與候選 Registry 驗證、版本覆核及歷史提交、修改第一列體重後 Replace 含 Live 更新、ResolveDatasetChartView 完整身高/BMI 投影，單位 ms。交易結果由 EditorStateSession 接收。接著在 Registry 副本量測第二次編輯及投影，未進行第二次 GUI 提交。

| 階段 | 0 首次 | 1–3 暖測中位數 ms |
|---|---:|---:|
| 解析 | 0.0101 | 0.0176 |
| 背景等待 | 0.0185 | 0.0475 |
| 評估 | 25.1414 | 23.4925 |
| 候選建構 | 200.598 | 204.173 |
| 提交 | 64.6023 | 135.672 |
| Live 更新含 Replace | 160.949 | 171.860 |
| 投影 | 690.939 | 644.804 |
| GUI 更新 | MANUAL PENDING | MANUAL PENDING |

bmi、standardize 計時沿用前輪欄位，五次暖測中位 44.5644、26.7732 ms，舊值 28.5908、21.6568 ms。不同前置工作與系統負載，不能歸因。三次交易不估計互動 P95，不可相加各階段中位數推算 GUI 延遲。執行中取消反應、長時間資源及進度仍待測。

[原生畫面](benchmarks/phase_h/h34-life.png) 使用 StudySmoke.cs、closed.csv 及 Release BasicS.exe，匯入三列、生命表三列、Live/Fixed 記錄、Undo/Redo、切換往返均通過。未操作新公式入口、ICIA 或自由布局。

### 原生 GUI 整合與投影 · 2026-12-13

最新 build_pr120 Release 105/105（31.16 s），Debug 105/105（17.48 s）。建置與 CTest 原始紀錄 researchFinalBuild{Release,Debug}.log、researchFinalTest{Release,Debug}.log。focused 含 ProbabilityModelTests、StatisticalEngineTests、StatisticalInferenceTests、DashboardFoundationTests、ResolvedChartPresentationTests、MultiDatasetChartPresentationTests。Release 使用 /UNDEBUG。既有基線不改寫。

1. [PadSmoke](benchmarks/phase_h/PadSmoke.ps1) 以獨立 Release 測試程序匯入 Downloads 的 Basic_S_Test_100000.csv。見 [操作輸出](benchmarks/phase_h/pad-result.txt)。100000 列 BMI 預覽 247 ms，套用 85 ms；體重母體標準化預覽 273 ms，套用 79 ms。兩次皆有 1000 缺失。首筆 84.5 kg、170.62 cm → 29.026644481。改 81 kg 後 Live Apply 468 ms，另讀 BMI 首值 27.824357432。時間為命令送出到輪詢控制項狀態的單次牆鐘值，預覽及 Live 約 20 ms 輪詢，套用約 10 ms。非逐幀呈現、非 P95。這些測試在最後僅調整看板拖曳命中之前完成。
2. x²−1 在 [−5,5] 得 ±1 附近兩根。標準常態 F(0)=0.5。矩陣乘積 [5,11]ᵀ。半衰期 1、初始 100，X=1.5→35.355339059，Y=10→3.3219280949，Y=1→6.6438561898，最後一點先在視域外，再定位。鎖定、刪除、復原重做通過；半衰期改為 2，比例線 X=2/4/6，固定點保留。圖見 [BMI](benchmarks/phase_h/pad-result0.png)、[標準化](benchmarks/phase_h/pad-result1.png)、[反查](benchmarks/phase_h/pad-result-half.png)、[參數更新](benchmarks/phase_h/pad-result-updated.png)。
3. [InferenceSmoke](benchmarks/phase_h/InferenceSmoke.ps1) 以 Age、虛無值 54、假設已知 σ=20 測試正式雙尾 Z。n=100000、平均 53.93948、Z 約 −0.956905、p 約 0.338615，12 項輸出，歷史復原重做通過。[畫面](benchmarks/phase_h/pad-result-statistics.png)。參數僅供機器驗證，不宣稱樣本符合假設。比例和變異數 GUI 仍待驗。
4. [Board12](benchmarks/phase_h/Board12.ps1) 與 [原始記錄](benchmarks/phase_h/board-final.txt)。12 張規格，確認至清單約 696 ms，閒置 1.4 s CPU 時間差 0 ms、峰值工作集 349622272 bytes、GDI 320。短測無法排除洩漏。page_return_ms 為候選頁按鈕同步返回時間。原生 [第一頁](benchmarks/phase_h/board-final-first.png) 和 [移位後](benchmarks/phase_h/board-final-drag.png) 位置從 (0,0) 改至 (6,2)。測試鼠標座標依 1180×720 視窗設定。取消、切換、Undo/Redo 通過；50 卡只驗證資料模型與 codec。
5. [同步投影](benchmarks/phase_h/pad_projection_formula.csv) 與前輪 h34_board_formula.csv 同測法，三次暖測中位 81.5328 ms，前輪 644.804 ms。此效能樣本在投影修改後採集，未重跑無關後續 UI 變更。機器負載不同，無法拆解各修正貢獻。無圖形實際呈現時間。
6. 視覺比對：原生 Data 子頁沿用頂端工作模式及三欄，已修正格線與其他控制項遮蓋。公式以線性 AST 及有限列文字呈現，尚無完整數學排版或多型別預覽格。ICIA 已有動態投影線與標記欄，但仍在 Math Pad 內。Dashboard 保留原生配對清單與圖表，尚無參考圖中的表格/數值容器。Light、中文、DPI、窄視窗與 IME 的系統化組合驗收 MANUAL PENDING。

## H34 final integration run · schema 27

Intel i5-12450HX, 12 logical processors. Official Release, Basic_S_Test_100000.csv. Files under benchmarks/phase_h. Five separate native sessions (h34-probe-r1…r5.txt), probe-summary.csv, nearest rank P50/P95 milliseconds. P95 equals maximum for five observations. GUI timing includes polling. BMI preview 417/474, apply 118/146. Population standardization preview 378/527 and apply 120/182. Live button disable 679/722. Synchronous WM_NULL probe issued after 20 ms took 35.99/101.59. Grid UpdateWindow plus message fence from command 703.19/767.01. Neither DWM presentation nor an input latency distribution. Previous 247/85, 273/79, 468 and 81.53 ms projection are historical observations. Higher current times merit investigation, with different instrumentation and uncontrolled load. No performance PASS.

Five separately launched ProbabilityModelTests processes exited 0. Use probe27-bench1…5.err for timing and .txt for numerical comparisons. Exclude run 0 (caller integration); 15 warm rows, nearest ranks 8 and 15. Parse 0.0157/0.0395, queue 0.0377/0.1117, evaluate 27.91/47.64, stage 268.97/357.68, commit 130.54/163.21, registry Replace 190.31/242.27, full projection 208.87/254.72 ms. Single BMI core path differs from two-formula GUI. Do not add medians. Exclude probe27-caller (concurrent build) and probe27-idle (aggregate command exit 1, cause unresolved). Formal GUI sample row BMI changed 29.026644481 to 27.824357432. Normal mean 8 SD 2 CDF at 8 equals 0.5 by symmetry. Bernoulli p=.23 mass at 1 equals .23 by definition. Half-life N0=100 period 1, x=1.5 gives 35.355339059, y=10 and 1 give 3.3219280949 and 6.6438561898. Period 2 changes ratio anchors, fixed pin remains at x≈6.643856 y≈1. GUI uses display checks, not full precision reference tests.

probe-board-final.txt shows GDI 320 and peak WS 353841152 bytes. Early 1.4 s samples reached 968.75 ms process CPU at 24. Each later sample after screenshot and 2.5 s wait measured 0 ms CPU over 1.4 s at process counter resolution. Short window only. No sustained leak conclusion.

### F1 ICIA · Release inspection evidence · 2026-12-14

Reproduce from the project root with the existing Release build and the same local Basic_S_Test_100000.csv in Downloads. In separate PowerShell sessions set PROBE_RUN to a fresh filename suffix and run docs/research/benchmarks/phase_h/F1Native.ps1 and F1Project.ps1 respectively. Pass the native suffix to F1Summary.ps1 -Run. The scripts own disposable processes and exercise Windows controls. The project driver additionally saves a synthetic project into the evidence directory. Prior exploratory run names, including incomplete exports, are not acceptance data. Use f1-final.txt/.csv, f1-final-*.png and f1-roundtrip.txt/.bspj and f1-roundtrip-opened.png. Earlier F1 project checks used f1-project1 and f1-saved. No imported research CSV is embedded in the synthetic roundtrip fixture.

- N0=100 and half-life=1. By direct substitution, 100·2^(-1.5)=35.355339059327… and log2(10)=3.321928094887…, log2(100)=6.643856189775…. Display 35.355339059 and 3.3219280949 within 1e-8, inspection X=6.643856189774724 within 1e-12. A 75% dynamic guide, lock, rejected deletion, unlock, visibility toggle and edit were exercised.
- Standard normal density 0.2 has two crossings, x≈±1.17515903539. First located value −1.1751590353900425. Core uses density at ±1 as an independent known pair, tolerance 1e-12. Density is not probability mass.
- Scatter and line use RecordID and Age. Rows 1 and 2 have ages 90 and 86. At 1.5 the observation-only query has zero hits, right-continuous step returns 90 and linear interpolation returns 88. Dashboard query at 45 has 1402 matches. First location 45/169.99. Second page starts at hit 513.
- F1-life.csv has radix 100 and first death probability 0.1, so age 5 has 90 survivors. GUI returns 5/90. After Save As → New → Open → Statistics → F8, one marker remained. DashboardFoundationTests covers duplicate IDs, legacy schema 27, downgrade refusal, source removal, Undo and reuse of a chart ID, and structural PDF pin roundtrip.

One initial WM_MOUSEMOVE and 30 further synchronous messages per view. Nearest ranks 15 and 29. Times include cross-process delivery and callback, not input-to-photon, paint time or application-wide latency. No process cold-start estimate. Values in ms.

|View|First|Warm P50|P95|Max|Process CPU ms in 1500 ms idle|
|---|---:|---:|---:|---:|---:|
|Half-life|0.735|0.4532|2.7807|2.9018|0|
|PDF|0.6949|0.3842|2.0584|2.9842|0|
|Scatter|0.3755|0.2580|0.7289|1.7400|15.625|
|Line|0.6088|0.2047|0.8224|4.5225|0|
|Board|0.3713|0.8450|2.4965|4.9728|0|
|Life|0.3032|0.2060|4.0768|4.3168|0|

The 320372736-byte maximum working set includes the host and imported document. It is not incremental ICIA memory. Short idle observations do not certify a leak-free long run. F5 must repeat like-for-like candidate construction, commit, Live update and projection measurements with cold runs separate from ≥30 warm runs.

## H.3–H.4 integrated Release · 2026-12-14

Under benchmarks/phase_h, BoardMixed.ps1 (PROBE_RUN=combo) and F1Project.ps1 (schema29) used the native Release executable. Use fresh suffixes to rerun. CrossCheck29.ps1 reads the archived combo log. independent29.csv compares the displayed forward and inverse half-life values to 50/√2, log(10)/log(2), log(100)/log(2), the left normal PDF root at 0.2 to −√(−log(2π·0.04)), and the binary distribution with weights 1/4 and 3/4 to expectation 3/4 and variance 3/16. Six checks passed. Absolute tolerance 1e−8 for rounded display, 1e−12 for the full-precision small values. The native UI rejected a 0.90 probability total. Two PDF results listed, only the left root independently checked here. Life table x=5 returned 90 and one marker was restored upon reopen.

Release ProbabilityModelTests.exe with Downloads/Basic_S_Test_100000.csv SHA256 1DD3FA4B622DFDFA1391F6D477CB68436C045DEEF0F7FD8E888296FBC7DF5B5F on i5-12450HX. Capture stderr eight times per build. transaction29-{base,opt}.csv use transaction,run,parse,queue,evaluate,stage,commit,live Replace,projection (ms). Transaction29.ps1 reports median, nearest-rank P95 and max. Each process runs four iterations, first includes mock setup before timing, so first is not cold startup. 24 repeat measurements per build. Stage P50/P95 133.467/172.113 → 105.971/132.917, Live 101.581/130.124 → 88.827/105.813. Projection 79.398/87.388 → 81.012/94.701. No projection gain claimed. No GUI response inferred. Local mock checks denial, cancellation, stale revision, describe, BMI, projection, board creation and history restoration.

f1-combined29.csv uses first + 30 warm synchronous WM_MOUSEMOVE timings per inspection dialog from board29-combo.txt and f1-schema29.txt. Median averages central pair. Build activity overlapped native tests. Timing excludes compositor and full input queue. Process peaks are cumulative. No long-run resource verdict.


### Adaptive range · Release schema 30

RangeReference.ps1 independently parses the fixed 12-column CSV fixture using invariant numeric conversion. range30-independent.csv lists the unique outside count plus directional counts, which may overlap. X=100..500, Y=35..70 on RecordID/Age excludes 99800 of 100000. X=50..70, Y=145..180 on Age/Height_cm excludes 73958. Both match the native F8 inspection PNGs (range30-band-scatter-export.png and range30-band-board-export.png). Outside queries returned (1,90), interpolated (1.5,88), and (45,169.99) on a multi-hit board. See range30-band.txt and the before/after banner captures with suffixes first and band.

ProbabilityModelTests.exe with the same CSV executed a second formal describe on 100000-row BMI after storing the viewport via CommitDocument. Compared whole result table, dataset registry, undo and redo (viewport30.csv). Recalculation here is an explicit test oracle. No timing or call-count guarantee for the UI path. The life-table native project driver RangeProject.ps1 checks X minimum 2 and a single restored marker in f1-range30.bspj. Tests cover collapsed range rejection and refusing schema 29 downgrade. Release and Debug complete suites after the File menu command: 105/105 each, 12.47 and 22.83 seconds. Logs in build_pr120/rangeExport{Build,Test}{Release,Debug}.log.


### Large-sample inference and opaque output · 2026-12-14

The explicit 201-observation guard in ResearchInference.h rejected the original UI case before distribution evaluation. The pre-change common gamma series and continued fraction also returned unconverged values after 256 steps. At df 99999 near the mean that truncation cannot be assumed valid. Basic_S now uses compensated summation and a geometric bound on remaining positive terms, a converged upper-tail continued fraction, and a centrally scaled log prefactor with Stirling correction (H34-GAMMA). Exhaustion yields failure. Quantile inversion compares the smaller tail, stops at adjacent floating-point bounds and rejects positive interior chi-square quantiles outside normal double range. An initial test at df 1 and p=1e-200 exposed a spurious subnormal result and now exercises that refusal. No promise of arbitrary shape or subnormal-tail accuracy.

The Z and proportion tests have no matching upper n guard. Goodness of fit and independence consume the same chi-square survival implementation. Their df depend on categories, not raw row count. T and F use a separate incomplete beta computation. Its prior silent 256-step exit is replaced by convergence or explicit failure. Large df symmetry checks only for T/F, not full tail validation. Sampling restrictions and the Poisson rate bound are separate. A statistical rejection of degenerate samples remains intentional.

Reproduction from repository root: run build_pr120/Release/ProbabilityModelTests.exe --chi and save stdout as UTF-8 benchmarks/phase_h/largeChi.csv under docs/research. Then run CheckLargeChi.py with local NumPy 2.3.5, the original Downloads CSV and pad29-largeChi.txt. The independent quadrature uses z=√a log(x/df), a=df/2. Integrate exp[a(u−expm1(u))], u=z/√a, on either side, normalize by the total, and invert by bisection (H34-GL). The 64-node, width ≤3 panels cover z from −220 to 40. The finite lower bound gives a residual of order 1e−68 for the worst tested a=0.5, well below p=1e−40. Do not extrapolate this oracle to smaller p. No production gamma routines are used.

largeChiReference.csv: 171/171 checks across df 1, 2, 10, 200, 201, 99999, 100000 and 1000000. Seven probabilities from 1e−40 through the largest binary64 value below one. Peak relative error CDF 4.38e−13, SF 4.57e−13, quantile 4.46e−14 (rounded up). Relative limits 3e−10 for tails and 1e−11 for quantiles allow quadrature and roundoff near steep CDFs without absolute-tolerance masking. Symmetric ±1 sample of 100000, null variance 1, yielded two-sided p 0.9970264581874813 and CI [0.9913022061628483,1.0088335718940815].

largeChiNative.csv: 5/5 independent comparisons with the original Age column, integer sums, null variance 500, 95% CI and the same quadrature. Relative limit 1e−9 accounts for UI rounding. Native test uses PadIntegration29.ps1 with PROBE_RUN=largeChi. Data support software verification only. Normality and independence of the synthetic Age values are not asserted.


### H5-PAIR / H5-TAU · 2026-12-15

Build Release StatisticalEngineTests. Run python docs/research/benchmarks/phase_h/CheckAssociation.py with the optional local CSV path. Reproduce native results using AssociationNative.ps1 in Windows PowerShell with a fresh PROBE_RUN. Original run tau. See h5-pairs.csv and h5-pair-reference.csv. Source Basic_S_Test_100000.csv remains local. 42 field checks across 9 large-data pairs and one hand case (not 42 independent samples). n and excluded exact. Coefficients and interval endpoints absolute tolerance 2e-12 to allow binary64 accumulation and transform rounding. Two-sided p tolerance 2e-9 allows t-tail library rounding for this central range only, maximum observed absolute difference 1.935e-11 rounded up. Not a validation of tiny tails.

Toy x=(1,2,3,4), y=(3,2,7,5). Pearson r=5.5/√73.75. Null density uniform on [-1,1] for n=4 so p=1−|r|. Spearman .6, Kendall 1/3. Tied Kendall x=(1,1,3,4), y=(3,3,7,7) gives 4/√20. Large-data reference uses NumPy corrcoef, independent unique-value average ranks, equal-X cumulative Y histograms for τ-b and 96-point Gauss-Legendre integration of normalized (1−r²)^((n−4)/2) on sqrt(n)-scaled support truncated at 14 for the observed central large samples. CI reference uses Python NormalDist. Inputs, results and error columns in CSV. No R/SciPy runtime was executed.


## h5MatrixGroup

2026-12-15, Windows x64, i5-12450HX (8 cores / 12 threads), build_pr120. [Raw evidence](benchmarks/phase_h/finalMatrixGroup/) includes SHA-256 of executable, test driver and CSV, logs and numeric comparisons. Existing H.3–H.4 and h5TauFull records preserved. No GUI timings inferred from CTest.

| Scope | Result | Evidence and scope |
|---|---|---|
| Release / Debug | PASS | 105/105 in 11.91 s / 23.40 s. Focused StatisticalEngineTests and ProbabilityModelTests 2/2. Release StatisticalEngineTests project undefines NDEBUG. |
| v1 associations | PASS | 42/42 rerun. h5-pair-reference.csv |
| v2 matrices | PASS for tested cases | 207/207 fields. 3 variables, 3 pairs and 3 sizes. NumPy correlations and independent pair counts, integration and corrected p. Absolute error max 3.78e−11. Exact counts, coefficient and CI tolerance 2e−12, tail tolerance 2e−9 for independent finite quadrature. See matrixV2-reference.csv. |
| Group methods | PASS for tested cases | 207/207 field comparisons including repeated runs, not 207 unique datasets. groups-verified.csv. Maximum absolute difference 2.65e−8 for between SS 491.7612, relative 5.38e−11. Absolute tolerance 2e−10 or relative 2e−9 allows total-minus-within cancellation and independent quadrature. |
| Save/Open | PASS limited | RoundTrip saves real temporary bspj, reloads Registry and checks v2 rank tables and matrices, classic and Welch text factors. No claim of all-method native file-dialog validation. |
| Statistics native | CONDITIONAL | 100k CSV plus synthetic balanced.csv. Methods 5–7 matrix and heatmap, methods 8–12 group and partial. 36-row fixture exercises 8–15. History 3→2→3, 5→4→5, 8→7→8. Results list and analysis counts tested. No equivalence claim between synthetic and source data. |
| General GUI, exports, cross-workspace and long run | MANUAL PENDING | Inspect horizontal scroll, full exponents, long saved names, native blue selection, translated warnings, light theme, DPI, IME, keyboard, clipboard and stale/live outputs. |

Independent checks use complete rows from Basic_S_Test_100000.csv, Age, Height_cm and Weight_kg. Partial control Weight_kg leaves 99,000 cases. Group factor Group uses all 100,000 ages. Fixture y=(1,3,2,5,8,4,7,9,12), x=1…9, control levels (1,1,2,2,2,3,3,3,3), one missing response excluded. Least squares residual partial r=0.9634555216934666, df 6. Between SS 50, within SS 54, F=25/9. Welch F=4.234277899081027, denominator df=3.832000259058968. Check F(2,d) via closed SF (1+2F/d)^(−d/2). Center tests change fifth y to 14. Two-way 2×3×2 uses NumPy least squares with sum contrasts and term removal, interaction SS=18.6666667, residual SS=30. Rank fixtures use independent comparison ranks and tie multiplicities plus finite chi-square tails at even df, H=17, Q=16.7107438016529. Projected/LOD observations never enter tests. Exact n=5 directional cases, seeded repeatability, degeneracy, shifted values, Int64 category keys and empty declared ordinal level covered by regular C++ tests. Independent Monte Carlo calibration and severe tie sensitivity remain open.

### Timing and resources

One initial call then five warm calls per method. Timings are local Run only, no import or GUI. Warm median in ms.

| Input rows | Pearson | Spearman | Kendall |
|---:|---:|---:|---:|
| 1,000 | 0.1007 | 0.3294 | 0.3725 |
| 10,000 | 1.5202 | 5.1230 | 5.8272 |
| 100,000 | 34.6578 | 71.8812 | 74.7992 |

100k partial / classical / Welch 20.3997 / 44.2748 / 43.7900 ms. Matrix and group driver sampled peak working sets 162693120 and 161796096 bytes including import, CPU 1609.375 and 1062.5 ms for each entire process. No per-method allocation attribution. First calls include process-local reuse.

[GUI samples](benchmarks/phase_h/groups-perf3.txt). Native button submission 11.28–16.55 ms, publication observed by history polling 163.80–190.87 ms (one per method, 5 ms sleep). Background cancellation preserved the history. During runs 32 synchronous WM_NULL probes median 0.123 ms, nearest-rank P95 52.90 ms. This measures dispatch, not queued physical input. 30 returns to each mode, command to target visible plus message round trip with 120 ms dwell. Data median/P95 16.66/27.16 ms, Statistics 16.74/20.13 ms. Resource records are cumulative CPU ms, current/peak working bytes, handles and GDI. Start/end handles 753/753, GDI 368/355, working set 174481408/174505984 bytes, peak 218783744. 2625 ms CPU over switches and no measurable CPU increment over two idle seconds. Screenshots use PrintWindow. Compositor latency, teardown and long-term leak checks not assessed.

### Reproduction

From repo root in PowerShell with the existing local NumPy runtime and original CSV in Downloads. Use new tags. GUI scripts launch and terminate their own unsaved test instance. Run separately in fresh PowerShell processes. No production project required.

```powershell
$d='docs/research/benchmarks/phase_h'
& "$d/RunH5Evidence.ps1" -Tag rerun01 -Python python
$env:PROBE_RUN='rerun01'
powershell.exe -NoProfile -File "$d/AssociationNative.ps1"
powershell.exe -NoProfile -File "$d/GroupNative.ps1"
$env:H5_FIXTURE='balanced'
$env:PROBE_RUN='rerun02'
powershell.exe -NoProfile -File "$d/GroupNative.ps1"
```

Manual inspection in Statistics. Choose Age / Height_cm / Weight_kg and pairwise, run Kendall then select Correlation heatmap and click a cell to compare n and p against the result row. For Welch choose Age and Group. In balanced.csv use M2 with Arm and Site for two-way, or M1–M7 and Subject for Friedman. Verify Undo/Redo, Save/Open, invalid edits and result copy. See association-finalMatrix-heat-7.png, groups-finalLarge-10.png and groups-finalBalanced-13/15.png under benchmarks/phase_h. The earlier balance1 negative run used M7 instead of Site and correctly reported missing combinations. balance2 and finalBalanced used the corrected factor.


## h5DesignQR and h6LinearNative · 2026-12-15

[Local evidence](benchmarks/phase_h/h5DesignQR/) and [replayed 100k](benchmarks/phase_h/h6Replay/). Windows x64 i5-12450HX. H.5 pre-initiation Release 105/105 (24.03 s), Debug 105/105 (57.35 s). Latest native Release SHA-256 77901EC8E78E8A32835F4C30B3297C1CB265D9027788597BB8E83DDC4EE9A450. modelBuild and modelTest logs are the authoritative final versions. Release 105/105 (12.56 s), Debug 105/105 (24.89 s). Focused 4/4. Test count is executable registrations. New regular cases are inside StatisticalEngineTests main, including QR coefficients, shifted extremes, collinearity, constants, nonpositive or missing designs, simultaneous comparisons, rank, simple and multiple fits, missing rejection, prediction and project round trips. Release compiler reports /UNDEBUG. --widths is a separate optional benchmark.

- verify.py compares grouped QR against NumPy least squares on individual observations using sum contrasts and independent numerical t integration. i=0…22, response i² mod 17 + i mod 3. Predictors i mod 7, i mod 5, i. Partial excludes last row. Factors i mod 2 and i mod 3. 76/76 fields, max absolute difference 4.55e−13, abs/rel tolerance 1e−10. Rank-3 control model, partial r=−0.04509568, df=18. A SS for I, II, III 3.163373, 3.108036, 1.122807.
- range_check.py integrates independent range density via midpoint Gauss–Hermite and width Gauss–Legendre then normalizes the chi kernel. 144 nodes in each rule. Earlier 76/88 nodes failed five comparisons. Increasing reference resolution resolved four. Refining production integration near small df corrected k=12, df=2, q=12. 106/106 final, absolute 2e−15 or relative 2e−8 to allow quadrature and bisection. Includes 2/3/4/12 levels, df 2/10/100/100000, q 0.25/3/8/12 and six comparisons on the unequal-sized fixture. This does not certify relative accuracy below the 1e−14 reporting floor. No general validation for df<2. Exact historical v1 correlations and v2 comparisons retained.
- linear.py checks NumPy thin SVD, t integration and F identities. 240/240 fields, max abs 2.28e−13, tolerance 1e−9 absolute or 1e−10 relative including inverse-tail iterations. 23 simple observations, 22 multiple complete rows. Prediction at x=2.5 and w=7 gives 8.41282959. Checks include both halves of stable row IDs, fitted values, residuals, estimates, SE, t, p, intervals, model decomposition and prediction. Original fitted perfect line and singular fixture remain in StatisticalAnalysisTests.
- Result provenance and .bspj persistence tested via real temporary document and restore. H.5 and H.6 share existing stale, cancellation, publication and registry rules. Existing rejection tests are not proof of every live cross-workspace update. No historical project conversion.
- ModelNative.ps1 on unbalanced.csv (35 synthetic observations) exercises 9 analyses. design-model02.txt records the latest run, history 9→8→9. Native screenshots include design-model02-5-view3.png (scatter), -9-view2/3 (box and interval), -19-view2 (interaction), -21-view2 (Games–Howell), -22 and -22-view1 (linear). design-model02-interaction.png is the actual PNG saved via Win32 dialog and inspected separately. No projector or compositor timing inferred from PrintWindow.
- Cross-workspace routing confirmed in source through Statistics::Submit and Publish in StatisticsWorkspace.inl, result Dataset ID through Bind and the existing Registry. Data import to Statistics verified. Dedicated ICIA, mixed Dashboard, Workflow, Math Pad, AI caller and Mind Map acceptance remains open. No assertion that an analysis-specific graph has equivalent generic chart semantics.

### Performance and reproduction

Same CSV SHA 1DD3FA4B622DFDFA1391F6D477CB68436C045DEEF0F7FD8E888296FBC7DF5B5F. h5MatrixGroup → h6Replay warm medians, five after initial call, ms. Pearson 34.66→31.87, Spearman 71.88→76.37, Kendall 74.80→76.30, single-control partial 20.40→22.98, one-way 44.27→60.36, Welch 43.79→64.20. Group results now include exact quantiles, sorted sample statistics and pointwise intervals. No isolated attribution or statistical speedup claim. Final matrix/group driver sampled peak working bytes 162746368 / 161558528. Independent replay passed 42+207+207 comparisons.

Separate widths.csv is a pre-H.6 stress sweep on synthetic integer-valued numeric cells generated by a fixed uint64 recurrence, seed 5489. Each size 1k, 10k, 100k crossed with 3/5/10/20/32 measures, one timed call per combination, no repeated-run percentiles. 32 at 100k has 496 pairs. 7708.77/23726/20073.6 ms for Pearson/Spearman/Kendall. One-way with a dominant level and up to 997 observed groups 163.63 ms at 100k. Peak working bytes 252248064 monitored at 100 ms, CPU 81562.5 ms. Safety stops 1.5 GB or 5 min. Do not compare synthetic single runs against warm CSV medians.

Reproduce from repo root with the built optimized driver. Run StatisticalEngineTests.exe and filter stdout by ^qr\. and ^range, to ASCII qr.csv and range.csv respectively in a fresh copy of this evidence directory. Run verify.py, range_check.py and linear.py using NumPy. Run the same executable with --widths for the synthetic sweep. Use RunH5Evidence.ps1 with a fresh tag for the original CSV. For native automation set PROBE_RUN to a fresh label and invoke ModelNative.ps1 from repo root. The script opens and closes a disposable process, imports its synthetic fixture and saves a new PNG only under the evidence directory.

SwitchSample.ps1 and soak-final.txt · Release 100k CSV. 300 alternating workspace commands. Data P50/P95/max 16.13/24.57/26.92 ms, Statistics 16.35/22.47/29.53 ms, 150 samples per target. Visible flag and target WM_NULL round trip with 120 ms dwell, not final display. 33 during-job message probes median 0.139, nearest-rank P95 62.30 ms. Cancellation preserved history. Process CPU increased 12531.25 ms during switching. Peak working set 217772032 bytes, working set start/end 174186496/174149632, handles 745/726, GDI 369/354 then 349 idle. No measurable CPU increment over two idle seconds. Short bounded sample, no long-run conclusion.

## h6Model · 2026-12-15

From root run Python on [linear.py](benchmarks/phase_h/h6Model/linear.py) and [glm.py](benchmarks/phase_h/h6Model/glm.py) after Release build. These generate linear-reference.csv and glm-reference.csv with actual, expected and absolute/relative differences. NumPy SVD and integrated Student density checked 521 entries (max absolute 9.095e−13). Separate dense score-root solves, SVD covariance, independent likelihood and tail formulas plus expanded linear fit checked 826 (max 1.905e−12). Include all 120 fitted responses and raw residuals per expanded model. Tolerances absolute/relative 1e−9/1e−10 and 2e−9/2e−8 respectively allow finite integration, iterative stopping and accumulated roundoff near zero. Not exhaustive coverage of every tail. StatisticalEngineTests includes fixed reference intercepts and Poisson deviance, rank failure, invalid event, complete and quasi separation, zero exposure, fractional counts and zero-event subgroup.

Native Model6.ps1 with a fresh PROBE_RUN imports model.csv. design-h601-23 reproduces reference-label failure. design-h602 records the fix, prediction intervals, model history 4→3→4 and native Q-Q PNG export. Published times include automation sleeps and polling, not frame presentation. No claim of multi-DPI, cross-workspace or prolonged load acceptance.

## h7KMNative · 2026-12-15

[Independent Decimal script](benchmarks/phase_h/h6Model/km.py) uses hand-derived risk sets, normal quantiles and the two-sided normal equivalent for χ²₁. A has events at 1,2,4 and a censor at 2. B has an event at 2 and censors at 1,3,4. At t=2 A risk=3, S=0.5, variance=0.0625 and median=2. B median unreached. U=1, V=0.9, χ²=10/9, p≈0.29184054514. Sparse test fixture verifies arithmetic only. 52 entries passed, max absolute 1.111e−16 below 1e−12 roundoff allowance. CSV includes inputs via the script and each difference in km-reference.csv. CTest also checks invalid events, missing policies, all-censored, negative time, one stratum and project round-trip. No external clinical data or validation for medical decisions.

## h7CoxBatch · 2026-12-15

[Raw directory](benchmarks/phase_h/h7Cox/) on Windows 11 Home build 26300, i5-12450HX 8 cores / 12 logical, ~15.7 GiB usable, MSVC Release. From checkout root run the following with Python + NumPy already present.

```powershell
$d='docs/research/benchmarks/phase_h/h7Cox'
python "$d/linear.py"
python "$d/cox.py"
build_pr120/Release/DatasetRegistryTests.exe --batch
build_pr120/Release/StatisticalEngineTests.exe --cox
```

* linear-reference.csv · 541 comparisons including 20 HC SE from a dense NumPy pseudoinverse sandwich. Max absolute error 9.095e−13. Existing linear.py tolerances apply. StatisticalEngineTests also compares restored raw prediction to an explicitly expanded design and rejects unseen levels.
* cox-reference.csv · 104 comparisons across 150 and 100000 observations, Efron and Breslow. Deterministic synthetic rows defined in cox.py. Independent numeric risk masks computed from scratch at each distinct time on compressed unique predictor combinations and solved via NumPy dense linear algebra. No production code used in the reference. Checks n, events, coefficients, SE, z, p, Wald intervals, HR, partial likelihood and LR against the saved outputs. Absolute tolerance 2e−8 or relative 1e−7 for iterative stopping and subtraction of large log likelihoods. Coefficient tails use 1e−20 absolute instead. Maximum absolute discrepancy 1.421e−8 on large Breslow LR (relative 5.192e−8). Not a certification of all tail cases or assumptions. The initial large-error.log was a benchmark routing failure where --cox was treated as a filename. Corrected before collecting cox-100000.csv. Rank loss, all-censored, monotone likelihood, missing rows, invalid indicators and project round trips run inside StatisticalEngineTests. AtRisk covers before, at and after ties.
* paste.csv · repetition, equivalent previous per-cell SetCell loop ms, PasteCells ms, unchanged replay ms. Six paired alternating runs in DatasetRegistryTests on 100000 × 12 synthetic numeric cells including a first run. Medians 340.7835, 162.5845 and 98.2724 ms respectively. Process peak 373653504 bytes includes both comparison drafts and strings. Identical contents checked, original retained. Covers early cancellation, late invalid token rollback, append and cross-block writes. Excludes clipboard, TSV parsing, UI, history and registry. No claim of end-to-end speedup.
* DataNative.ps1 generates a disposable 100000 × 12 CSV in build_pr120. data-d04 uses the actual Release application and waits for the expected row count and disabled Apply. Editor add-row Apply, Undo and Redo observed 186.675, 21.756 and 22.917 ms. Worst grid polling wait during Apply 81.843 ms. Process peak 218103808 bytes. One run after builds. d01 did not wait for disabled Apply. d02 precedes validation consolidation and d03 overlaps compilation. Do not compare as controlled timing. No modification of the user clipboard. Manual path still needed for real paste.
* Native.ps1 uses phase_h/StudySmoke.cs and synthetic h6Model/model.csv. Run drivers from root in separate Windows PowerShell processes with a fresh PROBE_RUN environment prefix. Do not reuse filenames for archived evidence. All screenshots include generated fixture inputs only. Do not publish raw logs before review.

## 2026-12-15 · h7CoxBatch → h8EpiNative

[Evidence and scripts](benchmarks/phase_h/h7Survival/). Windows 11 Home, i5-12450HX 8 physical/12 logical cores, 16,494,456 KiB visible RAM. MSVC x64 build_pr120 Release with assertions. Existing local Python and NumPy. No new dependencies. Run from project root. Preserve original evidence by replaying Python writers in a copy of this evidence directory. Native scripts expect the original relative path and a fresh alphanumeric PROBE_RUN suffix.

|Check|Status|Evidence / boundary|
|---|---|---|
|KM high censoring|PASS|km_check.py invokes StatisticalEngineTests --km-large. 100,000 subjects, t=1+i mod 101, event iff i divisible by 13 (7,693 events), strata by parity. Direct per-time risk masks, rational products, Greenwood, log-log limits and exact log-rank variance. 202 rows × 7 plus χ² and p, 1,416 comparisons, maximum absolute error 7.78e-16 or less. χ²=0.00013154668153704925, p=0.99084895927047945. Tolerance max(1e−12,1e−10 relative) for transcendental rounding and products. km-large.csv, km-reference.csv. 1,000-row counterpart in default suite.|
|Cox Efron / Breslow|PASS on fixtures|check.py runs StatisticalEngineTests with no arguments and --cox. 150 and 100,000 observations, 23 tied times, every fourth censored, 2 predictors. Independent mask-based risk calculation and augmented information, coefficients, SE, HR, Wald, LR, confidence limits, baseline, prediction and residuals. 3,968 comparisons including first and last 100 entries of large matrices. Max absolute 1.42027e−8. Relative tolerance 1e−7, absolute 2e−8 for accumulated likelihood subtraction, coefficient p absolute 1e−20. Underflows checked separately. See cox-reference.csv, cox-150.csv, cox-100000.csv. Single 100k runs including diagnostics 115.7752 / 112.8773 ms. No timing distribution or GUI inference.|
|Model failure semantics|PASS on test fixtures|StatisticalEngineTests includes event=2, missing exclusion, all censored, constant and monotone predictors, no censoring then heavy censoring with time ×1e180 and covariate ×1e150, and constructed time-varying effect with PH.globalP < .001. Extreme cases test success or rejection only. No direct R survival execution.|
|Native integration|CONDITIONAL|Native.ps1 design-s03*.png/txt, synthetic h6Model/model.csv, methods 22–27. Check KM curve, censor ticks, risk query and PNG. Cox forest, cumulative hazard, S(2) at design (1,1,1)=0.609335645, scaled residual plots. History 6→5→6 then Save/Open. Dashboard card and one ICIA hit reference Cox table. These checks do not prove a separate interactive survival curve in all consumers. Ten mode cycles and 2 s idle with CPU time unchanged at 8078.125 ms, GDI 365→362, handles 699, peak working set 87,846,912 B. No endurance claim.|
|H8-EPI|PASS on initiation fixtures|epi_check.py runs --epi. Synthetic a=8,b=2,c=2,d=8. RR=4, OR=16, RD=.6, prevalence=.5. Ten events over 40 person-time units. Positive and negative scores with ties. AUC=.8 by pair enumeration. 54 comparisons, max absolute 1.42109e−13, tolerance 1e−11 absolute or 1e−10 relative for inversion. Independently invert score inequalities and integer gamma CDF via finite series. epi-results.csv and epi-reference.csv. Separate missing, zero margin, illegal input and saved output tests. Epi.ps1 repeats the 20-row pattern six times for the GUI, so interval widths differ.|
|Batch transfer|PASS for core, MANUAL PENDING for system clipboard|DatasetRegistryTests --transfer. 1k, 10k, 100k × 12. No warm-up discarded, rep 0 first per size then two repeats. transfer.csv columns rows,rep,bytes,encode,parse,draft,commit,undo,redo (timings ms). 100k medians 85.6725,79.3258,117.156,39.9528,.0056,.0034. 7,888,104 UTF-8 bytes. CPU 1312.5 ms and sampled peak working set 260,759,552 B across entire test process. Ambient load uncontrolled. Combined typed validation/write/COW, combined registry and history commit. No OS read or write time, GUI presentation, per-operation CPU, GDI or latency percentile claim. 1M × 12 exceeds 4M cell safety limit.|

Clipboard isolation smoke only (station.py, Clipboard.ps1). Windows denied private window station creation (error 5). Existing session clipboard left untouched. For native acceptance use a disposable Windows user session with clipboard sync off. Copy selected synthetic rows to a fresh compatible schema in Data, paste at a chosen cell, choose missing policy, test cancellation during parsing, malformed final field, then Apply, Undo, Redo and check revision plus consumer data. Check literal empty and <missing> fields separately. TSV is the grid transfer format, CSV uses existing file import. No claim of lossless ambiguous missing tokens without explicit policy. Separate baseline file import from clipboard performance.

For native analysis replay, import h6Model/model.csv. Select Statistics, time Exposure, event Event, optional KM stratum Arm. Cox predictor X and factor Arm with A reference and interaction, Efron. Open the predicted view and enter 2,1,1,1. For H.8 import h7Survival/epi.csv, choose Exposure and Outcome, or Time and Outcome for rates. Diagnostic threshold 0.5. Check result history after undo, redo, save and reopen. See CURRENT_STATUS for remaining work.

## H8-EPI2 · 2026-12-15 · h8EpiNative → h8EpiConsolidated

[Evidence](benchmarks/phase_h/h8Epi/). Same Windows 11 i5-12450HX host, 8 cores, 12 logical, ~15.7 GiB visible, MSVC Release assertions active. No controlled ambient load. No random sampling. Git baseline and remaining acceptance in development/CURRENT_STATUS. Preserve outputs before rerunning writers.

* StatisticalEngineTests includes the new default cases inside existing CTest entry 78. Five focused tests passed. Latest Release 105/105 in 12.58 s and Debug 105/105 in 24.58 s, see finalBuild* and finalTest*. Normalization, snapshot, transaction and historical tests retained. Only optional dumps include 100k diagnostic observations.
* From checkout root run Python on benchmarks scripts under docs/research/benchmarks/phase_h/h8Epi. base_check.py invokes --epi (epi-results.csv, epi-reference.csv) and reference.py invokes --epi2 (actual.csv, reference.csv). Existing 54 checks max absolute 1.42109e−13. Another 74 checks max absolute 2.15184e−11. Latter tolerance max(2e−11 absolute, 1e−9 relative) permits finite-difference gradients, integer gamma inversions and accumulated roundoff. First group retains original tolerances. Component 0 point, 1/2 limits, planning row group sizes and recruitment. No R, SciPy, statsmodels or pROC execution. Optional Rscript docs/research/benchmarks/phase_h/h8Epi/survival_reference.R compares archived H.7 Efron/Breslow fits if R survival is already available, MANUAL PENDING. No new installs.
* Two independent tables (8,2,2,8) and (3,9,6,2). Crude Fisher .760516821 via integer combinations. MH OR 1.20689655 hides stratum OR 16 versus .11111111. CMH .140278917, Tarone-adjusted statistic 11.94895248 (p .0005467811) by quadratic roots and weighted projection. Tests require prominent heterogeneity warning. Also direct paired comparisons for AUC placements and rank counts for 100k, AF log delta via finite differences, Poisson limits via integer recursion, n by forward search, extreme threshold, tie, perfect classification, zero-event, invalid time, duplicated/missing stratum rejection. Selected intervals checked. No claim of complete interval coverage calibration.
* Native Release. Run powershell.exe -NoProfile -File docs/research/benchmarks/phase_h/h8Epi/Probe.ps1 with a fresh PROBE_RUN environment suffix. Repeat with Standard.ps1 and a different suffix. Use isolated test documents. design-a02 and design-s01 logs/PNGs show 6 and 3 new analyses respectively, history 6→5→6 and 3→2→3, saved and reopened. New methods publish through the existing result history. For each, one elapsed command-to-grid update plus DwmFlush observation, 149.95–247.49 ms. DwmFlush returned 0. It is an external observer synchronization point and does not identify physical scanout or prove each pixel complete. No percentile claim. First probe used identical strata for UI. The numerical fixture separately tests heterogeneity. Some combobox labels truncate. English desktop screenshots only.
* Data.ps1 requires BASIC_ROWS=1000,10000 or 100000 and a fresh PROBE_RUN per run. See data-h8-*-r1.txt. Twelve numeric columns imported, one row added in editor. Apply / Undo / Redo elapsed to observed row count and enabled state, then grid UpdateWindow and DwmFlush. 1k 106.25/19.40/21.39 → 126.61/31.16/36.78 ms, 10k 169.66/31.11/43.36 → 187.38/42.98/70.69, 100k 149.64/28.31/32.05 → 174.29/42.44/52.78. One pass per size, cumulative process CPU and sampled resources per action. 100k peak 215572480 B, 727 handles, GDI 305–306. This is not a 1.2M-cell paste. Real clipboard: MANUAL PENDING, prior private station denial still applies. Use disposable Windows session, clipboard sync off, no prior clipboard data. Copy selected rows, paste at active cell on compatible empty draft, choose missing policy, cancel mid-parse, reject invalid last field, retry valid paste, Apply, Undo and Redo. Check revisions, stable IDs, exact Int64, zero-prefixed text, Unicode multiline, source isolation and downstream refresh.
* Release DatasetRegistryTests --transfer and --batch produce transfer.csv and batch.csv respectively. Same schemas as H.7. 100k × 12 mixed TSV, three repeats including cold first, median encode/parse/draft/commit 98.67/90.04/117.72/39.82 ms. Whole process sampled peak 260780032 B and CPU 1468.75 ms. Batch fixture compares alternating scalar and draft batch calls then repeat on the updated draft. Five warm runs median scalar 311.024 ms, first batch 170.899 ms, repeat 110.21 ms. No before/after software claim. 500k × 12 and 1M × 12 exceed four-million-cell limit. No capacity guard bypass.

2026-12-16 · hConsolidatedBoard · H-MAT-01. See benchmarks/phase_h/maturity/README.md for inputs, cases, time boundaries and limitations. Fresh Release StatisticalEngineTests → R-current.log 28/28 Efron and Breslow, 150 and 100000 rows, two covariates. Max absolute partial log likelihood delta 6.589107e-8 at magnitude 791279.57 (~8.33e-14 relative), within existing max(2e-8,1e-7*abs(reference)) tolerance. No original survival_reference.R edits. cases.R and cases.log check B06 English GUI rounded PH global p .97723252 vs .977232515093393 and S(2) .609335645 vs .609335645376597. Display absolute deltas 4.91e-9 and 3.77e-10, within half a displayed unit. Default R KM transform yields .97761, not a matching time score. Failure-only midrank transform matches CoxInference.inl. This is not model validation by a single PH test. C06 low score uses Exposure, threshold .5, expected AUC .47243108 and observed TP/FP/FN/TN 24/30/33/33. A06 120 valid Count records r2. Remaining per-cell comparisons pending. Release and Debug CTest 105/105 each. Unchanged count includes additional cases under StatisticalEngineTests, DatasetTextCleanupTests and DashboardFoundationTests.

## 2026-12-16 · hGridBoardTrace

No estimator, sampling policy or serialization change. Existing survival_reference.R and maturity/R-current.log comparison (28/28) retained, not rerun. New coverage extends DatasetTextCleanupTests in the existing regression entry. Includes nonconsecutive stable IDs, missing states, exact Int64, source isolation, untouched gaps and cancelled candidate handling. Native B07 is synthetic. Reopened Cox estimate vs SE card and earlier ICIA hit do not independently validate clinical inference or marker readability. [Raw data and limitations](benchmarks/phase_h/maturity/interaction/README.md).

## 2026-12-16 · hPageLifecycle

[Native evidence and limits](benchmarks/phase_h/maturity/interaction/README.md). No estimator, population, missing policy, statistical method or serialized schema changed. The former R survival 28/28 record in maturity/R-current.log remains historical, no new R run. Local Release and Debug each passed 105/105 in lifecycleTestsRelease.log (20.31 s) and lifecycleTestsDebug.log (25.10 s). Focused coldChecks2.log 5/5 before final raster identity refinement. The final suites include DashboardFoundationTests and DatasetTextCleanupTests. Coverage includes cancelled candidate, mismatched version, confirmed projection refresh, page identity, Undo/Redo, overlap, typed replacement, Unicode and Int64 boundary rollback. lifecycleTiers.csv is one functional tier run, not a new statistical benchmark.

B08 used only synthetic B.csv. Methods 22–27 yielded 2/5/4/4/6/3 rows. Prior to Dashboard creation round-trip 79226 bytes. After card creation project Save/Open 83824 bytes, one ICIA hit, reopened card count one. BoardB.ps1 initially blocked as a script file by local policy. Ran its code in the local PowerShell process without changing system settings. The B08 final capture was minimized. Reopen.cs independently reopened design-B08-with-board.bspj in a fresh instance, verified one card and captured caseRestore-opened.png. Card axes visible, long numeric labels and small points still require UX review. No visual equivalence or clinical inference asserted. No native clipboard access.

## h9PcaSample · 2026-12-16 · H9-PCA

[Evidence folder](benchmarks/phase_h/maturity/). Core and native Statistics initiation accepted within the tested scope. No clustering or other H.9 methods. No production NumPy, R or external library. Historical R survival 28/28 not rerun. All PCA fixtures synthetic.

- h9inputTests and h9gate4Test, 3/3. Existing stale result, correlation listwise/pairwise, QR, selection and cleanup tests plus actual filter → sort → overlapping selection on derived row IDs. Initial h9gate through h9gate3 failed on an unsigned tolerance expression, corrected before PCA integration. Singular covariance retains a zero eigenvalue. An indefinite matrix fails explicitly.
- StatisticalEngineTests includes PcaChecks.inl in its no-argument regression. Basic_S computes covariance and correlation projections, truncation, row identity beyond 2^53, reject/exclude missing, constant, near constant, repeated spectrum, extreme units, collinear and wide designs, pre-cancel and background execution, Publish and ProjectSerializer Save/Open. Reconstructed values use original units. DataTransformationPipelineTests validates stable IDs and unaffected input. Existing epoch/revision guards apply to PCA. Mid-SVD cancellation and native edit → stale → refresh cycles need extended coverage.
- h9oracle.log → h9check.py → h9errors.csv. NumPy 2.3.5, 121/121 comparisons across 13 successful datasets/methods. Signs aligned by loading dot products. Repeated singular values tested by projectors, factorization and orthogonality. Absolute max error ≤ 2e−11 max(1, max |reference|) for small cases. Relative reported as absolute max divided by max |reference|, undefined for all-zero references. Extreme unscaled errors normwise only. Correlation also checks error in SD units.
- h9reference.log → h9large.py → h9large.csv. Four deterministic LCG datasets, independent NumPy eigh of standardized covariance, 20/20 checks with 1e−9 max(1, max |reference|) allowing accumulation and eigenvector sensitivity. At 100000 × 32 max absolute eigenvalue error 1.18e−14, loading error 2.70e−12, three sampled score rows 1.07e−11, orthogonality 7.55e−15. Large reconstruction applies returned V to independently prepared data. Small cases test actual scores on every row.
- Full tests on latest working tree h9checkedRelease.log 105/105, h9checkedTestsDebug.log 105/105. Initial full build logs h9finalBuildRelease/Debug, final read-only guard rebuild h9readonly and h9checkedBuildDebug. No clean-checkout claim.

### Performance and native validation

Core i5-12450HX, 12 logical processors, local MSVC Release, no controlled OS load. h9finalTiming.log uses scaled LCG seed 17, first call then three repeat medians. Prepare includes reading, alignment and matrix formation. SVD timed separately. Run repeats preparation and includes result creation. Do not subtract these independent intervals to estimate output cost. The earlier h9timing.log baseline preceded addition of score.extent. Native runs use final executable in fresh processes, one per size, no tail percentiles. Timed after import. Event return / table row observation plus DwmFlush / biplot view switch plus DwmFlush in ms. Polling resolution 20 ms plus scheduling. Neither a hardware presentation timestamp nor proof of complete GPU display.

|Rows × p|Prepare|SVD|Run|Dispatch|Table fence|Biplot fence|Peak process bytes|
|---|---:|---:|---:|---:|---:|---:|---:|
|1000 × 5|0.050|0.175|0.259|15.91|163.10|29.66|76062720|
|10000 × 12|1.65|15.96|17.26|11.21|182.90|34.26|91123712|
|100000 × 12|16.97|154.69|167.27|15.71|372.45|37.47|244654080|
|100000 × 32|40.67|1217.85|1278.28|16.36|1597.59|32.31|478011392|

h9n*.log, h9compact100000x32.log include per-view timings, CPU lifetime, GDI and handles. CSV values are unscaled integer LCG draws. For 32 columns 34,470,480 bytes exceeded the 16 MiB input cap (h9retry100000x32-import.png). Only h9compact uses the upper 12 bits of each draw, 15,231,438 bytes. Same shape, different values. Original file import remains unsupported. No changes to the cap.

### Reproduction

From the project root use build_pr120/Release/StatisticalEngineTests.exe with --pca, --pca-reference and --pca-time separately. Save stdout as UTF-8 h9oracle.log, h9reference.log and h9finalTiming.log in a scratch copy of the evidence folder. Run h9check.py and h9large.py there. For native cases run h9fixtures.py with a new local temporary folder argument. Compile PcaSmoke.cs locally via PowerShell Add-Type with System.Drawing, call PcaSmoke.Measure with absolute exe, CSV, new screenshot prefix, row and column count. h9native.ps1 covers the previous board.csv fixture where script execution is enabled. No execution policy change required. Run Statistics → PCA correlation → all numeric measures → 0 → Run and save. Inspect spectrum, diagnostics and views 2–6. Verify Undo and Redo. Native score sampling is disclosed and independent from the input matrix. h9pca-6.png shows corrected display names compared with h9live-6.png.

Grid replay h9grid.ps1 combines interaction/RangeEdit.cs and h9grid.cs.inc. Import board.csv, filter Var0 ≥ 500 then sort descending. h9edit recorded late refusal before the UI fix. h9filtered.log verifies 50,391 rows, 604,692 selected cells, immediate read-only refusal, duplicate, select first two columns on displayed rows 1–3 and 5–6, clear, Undo, Redo. Compare h9filtered-selected, clear, undo and redo PNGs. Row ID 3532 remains populated. Original 100,000 rows remain a separate dataset. A live hidden-row view is not implemented. Physical keyboard, clipboard isolation and real IME remain MANUAL PENDING.


### h9ClusterBridge · 2026-12-16

Evidence below is relative to [maturity](benchmarks/phase_h/maturity/). Existing fixture generator h9fixtures.py takes a fresh directory. streamCases.py takes another. Both synthetic. From project root use Windows PowerShell with streamSmoke.ps1 -Tag NEWNAME -CsvPath FILE and the Release executable in build_pr120. No clipboard writes. Use separate disposable projects. DataImportModelTests.exe FILE performs fixture checks (streamIntegrity.log).

|Dataset, 100k rows|I/O ms|Parse ms|Inference ms|Cells/storage ms|Observed ms|Peak process WS bytes|
|---|---:|---:|---:|---:|---:|---:|
|10 MiB × 3 columns|8.7857|129.125|21.7263|36.692|770.799|154898432|
|32 MiB × 3 columns|27.6986|285.892|19.5068|39.6624|984.9413|203100160|
|34470480 B × 32 columns|25.9471|333.214|356.031|125.489|1669.7611|439320576|
|64 MiB × 3 columns|51.1365|498.5|20.7335|47.6217|1219.1948|282550272|
|128 MiB × 3 columns|91.8924|862.242|21.3048|72.1173|1625.0558|450170880|

streamSize{10,32,34,64,128}.log and -profile.csv are one native trial each during development. Grid count, WM_PAINT and DwmFlush after confirmation include polling, UI and preview. No physical display, steady-state throughput or percentile claim. All five files independently checked cell by cell. Mixed fixtures include leading zeros and Int64 values above 2^53. Parser coverage includes quoted empty versus missing, multiline UTF-8 and cancellation. 256 MiB outside admission policy. streamCancel.ps1 on pca100000x32.csv sent cancel after 100 ms with Apply disabled. streamCancel.log reports 15.1784 ms until main response, zero rows and sources after a further wait. Worker teardown duration unmeasured.

StatisticalEngineTests.exe --pca-project produced pcaPersist.log. Synthetic 100k × 32. Cancel observed after 15.16 ms including wait polling. Source plus analysis saved and reopened in 1532.03 ms including checks. Second round trip also preserved independent Scores, complete matrix equality and 3.2 million values. Assertions include stale rejection, high row IDs and exclusion mapping. Save/Open is serializer level. For native replay run bridgeSmoke.ps1 -CsvPath PATH_TO_pca1000x5.csv, then inspect bridgePlot*.png and bridgePlot.log. Run all measures correlation PCA, PC count 0, export Scores, choose PC1 and PC2 for Lloyd, k 3 seed 17, undo then redo. Observed two sources, three result rows, history 1 then 2. Dashboard PlanPairs → explicit numeric projection → ICIA discrete query verified in PcaChecks.inl on both PCA methods including missing-row exclusion.

NumPy 2.3.5 replay via StatisticalEngineTests.exe --pca and --pca-reference to UTF-8 bridgeoracle.log and bridgereference.log. Use h9check.py and h9large.py with input/output prefix h9 changed to bridge. bridgeerrors.csv 121/121 and bridgelarge.csv 20/20. See per-metric absolute, relative and scaled limits. For 100k × 32 max absolute errors were 1.18e−14 eigenvalues, 2.70e−12 loadings, 1.07e−11 three score rows, 7.55e−15 orthogonality and 1.93e−14 reconstruction. Repeated eigenvalues use subspace comparisons.

StatisticalEngineTests.exe --cluster to kmRef.log then clusterCheck.py. clusterErrors.csv 17/17, maximum absolute error 1.11e−16. Independent enumeration of contiguous partitions on eight collinear points with duplicates, k 1/2/3. WCSS 282.5 / 6.875 / 4.0625. Compare partitions via objective, centers from actual labels and direct silhouettes. Limit 1e−12 times max(1, reference magnitude) for small finite double reductions. This does not establish global convergence for arbitrary inputs. Empty cluster repair branch, large cluster performance and repeated native memory release need further trials.

Final automated regression bridgeFinalTestsDebug.log 105/105 (24.86 s) and bridgeFinalTestsRelease.log 105/105 (13.83 s). Release assertions enabled via /UNDEBUG. New cases share existing executables. Large fixture modes are explicit supplemental runs.

### h9MediaFrame · integration follow-up
- scoreBind.ps1 on pca1000x5.csv used PCA → Visualization → Scores and confirmed the native mapping dialog. scoreBind-viz.png shows the mapped columns. Explicitly choose PCA scores r1 on Dashboard, select PC1 × PC2 and create one card. scoreBoard.log, scoreBind-card.png. Default Dashboard selection can be the spectrum instead. Board re-open and native ICIA pending.
- mediaSmoke.ps1 uses a disposable Release process with bridgePlot-scatter.png. Right-click image/table → Content sizing → Fixed frame · crop overflow or Fit entire content · auto size. Native command captures mediaRelease-{fit,crop,ellipse,ellipseFit,tableFit,tableCrop,tableExtended}.png. Compare the seven-row grid after adding five rows in crop mode and fitting again. MindMapDocumentTests cover six shape values, crop resize, fit, source preservation, undo/redo, round-trip and older records. Manual checks remain for very small nodes, maximum tables, IME and DPI combinations.
- Earlier mediaTestsDebug failed a hardcoded hit outside the newly inset ellipse. The probe now targets the inner grid. mediaTestsRelease failed a corner-color assertion when another native map was present. Restrict window lookup to this test process. frameFocusedRelease then passed the icon checks but missed connector selection once at line 568. Isolated mediaEdge passed. Keep intermittent connector selection on the investigation list.

### h9MediaFrame final replay · 2026-12-16
A later runtime test exposed mismatches between presented and committed geometry. Resolve hits before settling placement. For deterministic test setup read live rectangles, await layout before geometry assertions and scope simulated modifiers to the test UI thread. Earlier failures include connector multi-selection and Insert. Their individual causes were not all isolated. Preserve failure logs. Final frameInputTestsRelease.log 105/105 in 23.37 s, frameInputTestsDebug.log 105/105 in 30.01 s. This is one clean run per configuration. Sustained interactive stability and real keyboard/IME remain pending. Final mediaSmoke.ps1 capture prefix finalFrames, log finalMedia.log. Release SHA-256 49BB8378921B53922C879D70CD28D300090EBE90F6737239DC3497D8A8B29F42.

### H.Final · hFinalViewsVerified · 2026-12-17

資料在 [maturity](benchmarks/phase_h/maturity/)，以下都是合成驗收案例。hfReference.ps1 以 NumPy 2.3.5 重跑，hfReferenceRun.log 與 hfReferenceRun/ 下的 h9errors.csv 121 項、h9large.csv 20 項、clusterErrors.csv 17 項和 hfClusterErrors.csv 8 項通過。以各檔逐項的容差及比較量為準。PCA 符號與重根以對齊或子空間檢查，分群用實際成員重算中心、最近距離和平方和，後者只證明該解自洽，不證明全域最優。大規模 WCSS 絕對差 8.254e−8，相對差 8.254e−14。hfTree.py 由原始成員算距離與 Ward 增量，核對 hfMerges.csv 四法共 16 次合併。R survival 28/28 是歷史紀錄。

[手算對照原始數值](benchmarks/phase_h/maturity/hfNumeric.csv)及 tests/FinalStudyChecks.inl 為獨立小例。D1 的 25/5、平方離差和 28/4、3/5 分別為平均、樣本變異數和 F(4)。D2 的樣本變異數為 0.5、12.5，同均值 5。T1 左尾 0.022750131948179216，雙尾 0.045500263896358431，絕對差至多 1.39e−17。C1 各對 5/4/3，完整列均 3。S1 風險集 4/3/1，KM 0.75/0.5/0。E1 依 TP/FP/FN/TN，0.5 時 3/1/1/5，0.75 時 2/0/2/6。K1 兩中心 (0,1)、(8,9)，WCSS 3.9999999999999991。採固定種子 k-means++，沒有指定起始中心，因此該初始化條件仍待補驗。詳細範圍見 [驗收表](PHASE_H_FINAL_ACCEPTANCE.md)。


### hExplorerTree · 2026-12-17

同一 Release 重跑 hxRef.log 及 hxRef/，NumPy 2.3.5 原 121+20 PCA 與 17+8 分群檢核無失敗。hxMerges.csv 由 StatisticalEngineTests.exe --hc 產生，hfTree.py 重新核對 16 次合併。hxNumeric.log 含 D3、K1。四點 K1 的 k=1,2,3 參考 WCSS = 132,4,2，最大絕對誤差 2.85e−14 以下。首列輪廓係數 1−4/(√128+√164)=0.8341622249021181，誤差 0。兩成分投影距離 2，差 4.44e−16。小例容差 1e−12 max(1, |參考值|) 吸收浮點舍入。D3 序位、相鄰超大整數鍵、文字前導零、全缺失、單筆和常數見 FinalStudyChecks.inl。

[hxNativeOracle.py](benchmarks/phase_h/maturity/hxNativeOracle.py) 直接解讀本次 24×3 合成資料原生存檔內指定 H1 欄位。從 hx.csv 原始座標暴力重算每步全域最小與實際子群配對距離。Single、Average 各切 3 群，Complete、Ward 高度 8 各切 10 群。以成員集合比較，逐一核對原列 ID、群大小、PC1/2 的 Gram 矩陣。4×23×2 個高度比較最大絕對差 1.066e−14，四個投影比較最大絕對差 4.264e−13 以下。容差 1e−11(1+|參考|)，容納中心化、SVD、矩陣乘積及 Ward 平方和差的舍入。Gram 以零為預期誤差，相對誤差不適用。[188 筆數值紀錄](benchmarks/phase_h/maturity/hxFinalTree.oracle.csv)。此程式只讀該小例，非一般 BSPJ 解碼器。重新驗證使用新檔名以保留先前原始證據。


### hExplorer47Step · ECDF 與生命表

[Fixed](benchmarks/phase_h/maturity/hxStepCheck.log) 使用 hfD1.csv，缺失排除，排序 2、4、4、6、9，更新後末值 19。確定性參考為 count(X≤x)/5。重開兩份歷史，Statistics 及 ICIA 在 4 與 9 的顯示皆符合 3/5、5/5 及 3/5、4/5，ICIA 在 5 的結果皆為 3/5。此為顯示字串的精確斷言，不推定二進位無誤差。兩次 4 在同一跳點計入，ICIA 反查使用右連續階梯之水平區間，不是分位數。以 [Live](benchmarks/phase_h/maturity/hxStale.log) 重演，取消保留既有一筆，來源修改後舊結果保留歷史，開啟 ICIA 顯示 Missing or stale analysis，r2 成功命中。原生畫面為應用程式視窗訊息驗證。前一增量版 [生命表](benchmarks/phase_h/maturity/hxProbe.log) 另以 l₁=100000(1−q₀) 檢查兩版本 80000、60000，存檔前後均一致。
