# Architecture and data flow

1. The Windows shell in `src/Standalone` handles controls and commands. The application layer in `src/Application` manages project transactions and serialization.
2. [TypedDataset](../../include/TypedDataset.h) carries types and row and column identities. The [registry](../../include/Application/DatasetRegistry.h) manages dataset identity. Record the source revision before interpreting saved results.
3. The [statistical engine](../../src/StatisticalEngine.cpp) consumes variable roles, parameters and a missing-value policy. It returns tables and named matrices. Check cancellation and source validity before publishing background results.
4. [Chart projection](../../src/ResolvedChartPresentation.cpp) maps results to views. A rendered sample can differ from the analysis population. Inspect the saved table for numerical verification.

Trace a change with the [two-revision example](../getting-started/README.md). Keep platform controls outside numerical code. See [build and test instructions](../../BUILDING.md).

## Developer guide

v2.0 · 2026-12-18 · PUBLIC REVIEW REQUIRED

從[建置](../../BUILDING.md)、[專案規範](../../CONSTITUTION.md)、[貢獻](../../CONTRIBUTING.md)、[行為準則](../../CODE_OF_CONDUCT.md)及[通報](../../SECURITY.md)開始。從工作樹外建立 x64 測試目錄，保持 DLL、測試資料和專案輸出相互獨立。請勿由日常測試部署宿主插件。

## 職責與資料流

- include 對應公開 C++ 型別，src 放實作，src/Application 管理文件、交易及序列化，src/Standalone 管理 Windows 控制項及命令。tests 保留 CTest 入口，tools 是本機維護及測量工具，研究用 benchmark 沿用原位置。
- [TypedDataset](../../include/TypedDataset.h) 持有型別、列及欄位識別。[DatasetRegistry](../../include/Application/DatasetRegistry.h) 為本機資料權責。背景只讀快照；以來源、修訂、文件世代及請求身分決定能否提交，失敗或取消不可產生新歷史。分析記錄透過不可變字串序列共享，還原時驗證版本。
- [StatisticalEngine](../../src/StatisticalEngine.cpp) 接收指定角色、參數和缺失政策，輸出結果表與具名矩陣。新增方法需固定 ID、方法和演算法版本，先驗證角色及定義域，再設定診斷、進度、取消、結果欄位、保存及讀回。不得以畫面預覽取代統計。更新原生方法選單、解讀與輸出，核對舊格式和拒絕未支援版本。
- [圖表投影](../../src/ResolvedChartPresentation.cpp) 由正式資料映射成視圖。FrameProcessor → Chart 的渲染邊界保留。Dashboard 限該次驗證借用來源，不跨修訂重用。資源的擁有者管理裝置、視窗、取消及回收。查詢與匯出要對同版正式資料。
- 維持既有命名及檔案編碼，小範圍修改。避免將 SDK 或 HWND 帶入純數值核心。捕獲背景資料使用有界生命週期，註明共享、借用和不可變條件。

## 測試與審查

在專案根目錄使用 python tools/check_docs.py。先測修改路徑，再依建置指南執行兩組完整回歸。已知值、錯誤狀態、缺失、極端尺度、獨立計算、過期、重開及撤銷都要留下案例。可重現驗收 提供原生腳本。新方法同步調整程式登錄、科學手冊、矩陣及證據清單。審查時說明實作、參考來源、使用權及未驗項；評估相容性與還原風險後再做個別整合。

## Ownership · 資料權責

TypedDataset and DatasetRegistry own values and revisions. A change invalidates dependent live views. Check the source before recomputing. The standalone shell owns interaction, while numerical services own formal results. Keep preview geometry separate. Review [testing](../../BUILDING.md) and [contributing](../../CONTRIBUTING.md).

資料集及其版本由登錄機制管理。變更後核對相依結果，預覽與正式運算分離。此候選預設關閉線上服務，不需要任何帳號。
