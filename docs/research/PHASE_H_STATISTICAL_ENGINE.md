# H.0–H.2 · Statistical Engine　2026-12-12

Phase G 已由使用者接受，保留五項技術債與原始量測。H 本輪止於核心及設計審查。

## 資料流及審查

- Application::DatasetRegistry 是專案資料權責所在。由擁有者 Capture 取得不可變 DatasetReadSnapshot，TypedDataset 以既有 COW 分享資料。不要從畫布、Dashboard、動畫或取樣後的點列回推統計。未提交 Draft 不會隱式混入。
- src/DatasetStatistics.cpp 保留既有描述統計與舊消費者。共用 ExactNumericProjection 及抽出的 QuantileType7，以 C++20 lerp 避免兩端直接相減溢位。原欄位摘要未提供本輪完整的分組結果、嚴格拒絕策略及三四階矩，故新增獨立摘要核。既有 Transformation Pipeline 負責轉換，不把統計當成原資料的就地修改。
- include/StatisticalEngine.h 與 src/StatisticalEngine.cpp 加入 BasicSCore。Methods 以方法 ID 路由至運算函數及[契約](STATISTICAL_METHODS_REGISTER.md)。每個 Specification 含分析、方法、資料集 ID，來源 revision、文件 epoch、穩定欄位 ID 角色、參數、缺失策略、更新策略、版本及選用 seed。兩方法皆確定性，無隨機抽樣。
- Run 用於同步驗證，Submit 委派 SharedDataTaskExecutor。工作持有輸入與取消旗標，不持有 HWND。空工作指標代表預算或排程拒絕。progress 是階段估計，100 代表成功。掃描、分組、排序比較與反向加總有檢查點，輸出 IsValid 無中途取消。按列數及變數數預估工作記憶體，受共用佇列與 512 MiB 上限約束。可變長字串、配置器及外部已保留結果不在硬上限保證內。
- completed 發布 shared_ptr<const Result>。provenance 保留規格，table 為 TypedDataset，outputs 可放 scalar、vector、matrix 或額外表。警告及錯誤分開，取消或失敗不留部分表。呼叫端須以專案生命週期唯一且在替換、Undo、Redo 時前進的 epoch 核對 Current，並只接納目前工作。不要跨文件重用 epoch。Live 過期拒絕 Export，Fixed 可帶固定版本名稱匯出。自動重算、最新工作切換由未來 Workspace 負責。
- Export 將帶來源 ID、分析 ID、方法及 revision 的衍生表建立在候選 Registry，由 session.CommitDatasetRegistry 一次提交。Undo/Redo 和 ProjectSerializer 保存的是實體結果表。規格、警告、動態連動與額外 outputs 目前僅在記憶體，包括多眾數向量。匯出後若需完整重現，另保留規格及來源版本。無專案格式變更。
- 消費端可用 ResolveDatasetChartView 明確映射結果欄位。保留 MULTIVARIATE_DASHBOARD.md，未新增 Dashboard、Workflow 節點或正式 Statistics UI。未來卡片讀取表格或 scalar，矩陣面板共用同一結果與來源版本，篩選變更建立新規格及工作。

## Gate 狀態

|Gate|狀態|證據或邊界|
|---|---|---|
|A|PASS|無圖表規格、版本、結果與衍生表提交|
|B|CONDITIONAL|方法註冊、背景執行與取消已測，預算為估算，未實測爭用上限|
|C|PASS|限定契約內之數值與分組案例|
|D|PASS|限定封閉表，三種輸入、五組 XY 映射|
|E|MANUAL PENDING|[參考圖](../design/STATISTICS_REVIEW.png) 與[互動原型](../design/STATISTICS_REVIEW.html) 待確認|
|F|CONDITIONAL|[數值及整合報告](STATISTICAL_VALIDATION.md)，正式 GUI 尚未接入|
|G|PLANNED|保留共用結果消費設計，不改 Dashboard|

## H01 設計審查

沿用 Minimal Research，左 19% 資料與方法、中央結果頁籤及共享表圖、右 23% 角色參數，底部顯示來源版本與任務。H-UI1 至 H-UI3 啟發變數分組、結果分離及缺失提示。審查圖為本機 Edge 1500×920 HTML 畫面。可切換兩組固定教材案例、深淺色、密度、中英文與連動／固定。使用「模擬資料變更」觀察版本，再執行或取消。2.4 秒是示意計時，150 ms 淡入服從減少動態設定。選擇器為單一示例，匯出與視覺化按鈕停用。未來確認後接正式共用控制項、AREM 與鍵盤焦點，驗收 100–200% DPI、雙語、窄窗、錯誤、取消、過期及傳送結果。

## H.2 Final 續作 · 2026-12-13

使用者已確認 H01 及 Dashboard 方向。以下取代上方原型等待、僅記憶體保存的舊狀態。

Statistics 使用主視窗 WS_CHILD，延用 WorkspaceUI Native、owner-data ListView、AREM。由資料集、方法及歷史清單切換。結果檢視包括表格、生命表起點存活曲線、方法診斷與來源。Run and save、取消、複製、固定及連動版本、原位重算、獨立副本、刪除、Visualization 欄位映射已接入。僅啟用 describe 與 life。多個結果透過左側歷史選擇，中央使用檢視下拉。視覺化以結果表綁定，按 age 配對 lx、Sx、qx、ex 或 dx。只有 lx 內嵌預覽，其他需手動映射。HTML 示意曲線亦改由示例陣列推導。歷史結果不會自動將舊參數寫回編輯控制項。

[保存契約](ANALYSIS_PERSISTENCE.md) · [驗收矩陣](H2_DASHBOARD_INTEGRATION.md) · [正式生命表](benchmarks/phase_h/life-ui.png) · [正式描述統計](benchmarks/phase_h/desc-ui.png)
