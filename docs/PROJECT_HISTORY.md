# Basic_S 開發歷程

本機可見三個 Git 提交。日期取提交的作者日期，只證明該快照已有指定檔案。PR 編號來自本機筆記，遠端合併時間、最初開發日及未發行版本號均為 UNKNOWN。

|證據|里程碑、問題與方案|可核對結果|
|---|---|---|
|2026-08-23 · 5521035|AviUtl2 外掛基線。圖表繪製須隔離宿主，AviUtlRenderBackend 承接宿主路徑。圖表與動畫的演進另由[動畫架構](AnimationArchitecture.md)追蹤|git show --stat 5521035，宿主標頭與渲染後端|
|2026-09-06 · c23737f|Workflow、矩陣編輯與視覺過渡。將可執行分析流程與編輯介面分工|WorkflowWindow、工作流程與矩陣測試|
|2026-10-25 · 34e0fff|獨立桌面應用、Visualization 與 Dashboard。多卡片需可保存狀態與獨立渲染|BasicSMain、DashboardState、DashboardRenderer、DashboardFoundationTests|
|後續本機工作樹 · 首日 UNKNOWN|Mind Map 負責研究知識及連線，Workflow 保留執行語意。Mind Map 以外框處理媒體裁切與容納|[驗收紀錄](research/STATISTICAL_VALIDATION.md)與 MindMapDocumentTests|
|Phase F／G|將資料入口自圖表分離。Registry 管理正式版本，COW 與背景任務減少複製，保留 Apply 與歷史|[Phase G](research/PHASE_G_INTEGRATION_REPORT.md)、[資料契約](research/PHASE_G_STORAGE_CONTRACT.md)|
|H.0 至 H.4|無圖表分析、生命表、Math Pad 公式及 ICIA。區分函數、離散觀測與階梯，避免以顯示採樣代替計算|[引擎](research/PHASE_H_STATISTICAL_ENGINE.md)、[數學基礎](research/MATHEMATICAL_FOUNDATION.md)|
|H.5 至 H.8|相關、ANOVA、迴歸、生物統計、流行病學。以秩診斷、設限語意及研究設計限制避免錯誤推論|[方法與驗證](research/STATISTICAL_VALIDATION.md)|
|H.9 與 H.Final|PCA、K-means、階層分群及跨版本結果。共同樣本、受限距離空間與版本覆核處理退化及過期問題|[47 項矩陣](research/H_FINAL_METHOD_MATRIX.md)、[驗收](research/PHASE_H_FINAL_ACCEPTANCE.md)|
|未來|Phase I 首項為 3D 科學視覺化，尚未啟動|[啟動條件](research/PHASE_I_READINESS.md)|

查證方式為 `git log --all --date=short --format="%ad %h %s"` 及 `git show --stat <提交>`，再與目前來源對照。未提交的資料不回填為既有 Git 成果。
