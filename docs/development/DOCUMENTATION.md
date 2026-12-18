# 文件權責與可復原遷移

採邏輯索引，原路徑繼續存在。以下為入口對照，不是已搬移清單。

|原路徑或主題|權威入口|相依與處理|
|---|---|---|
|PROJECT_ARCHITECTURE_AND_DEBUG_NOTES.md|[歷史筆記](../../PROJECT_ARCHITECTURE_AND_DEBUG_NOTES.md) 與 [現行決策](../research/ARCHITECTURE_DECISIONS.md)|本機 Skill 依名稱搜尋，維持原名。歷史判斷由較新 ADR 與實測取代|
|docs/research/STATISTICAL_METHODS_REGISTER.md|[計算規格](../research/STATISTICAL_METHODS_REGISTER.md) → [操作手冊](../statistics/README.md)|使用者說明不取代演算法版本與限制|
|docs/research/H_FINAL_METHOD_MATRIX.md|[同址](../research/H_FINAL_METHOD_MATRIX.md)|由 hfRegister.py 產生，改生成器後重驗|
|docs/research/benchmarks/|[同址](../research/benchmarks/)|CMake、原生驅動與歷史證據依賴相對位置，不搬動|
|docs/development 五份同步文件|[同址](./)|每批追加交接，舊節點供稽核，不作最新狀態|
|根目錄 PR 與原型筆記|[專案歷程](../PROJECT_HISTORY.md)|待確認外部連結後才評估 archive，原稿保留|

先查 CMake、測試、工具、技能與跨文件連結；移動前登錄舊新路徑、SHA-256、呼叫點、還原副本與負責人。採小批複製驗證，原路徑留索引。若建置、連結或證據核對失敗，從已驗證副本復原原址與受影響呼叫點，不重設工作樹。未取得外部引用清單前不批次搬移。

新增方法以穩定 ID 更新登錄、驗證、矩陣與手冊，原始紀錄用新標籤。提交前從根目錄執行 `python tools/check_docs.py`。此工具驗 Markdown 常見本機連結、簡單標題與明示錨點，不執行網路檢查或渲染 HTML。忽略的證據檔只在完整本機資料包可驗。
## h47Portable · 2026-12-18 · Windows v2.0

[總索引](../README.md) 採五條路徑。產品維護者負責 user 與既有快速入口，方法維護者負責 scientific 指向的 47 筆方法及版本，建置維護者負責 developer，研究者維護 research 的實驗與引用，internal 只保留去識別模板。正式個人記錄另存私人區。修改介面或方法時同步日期、適用版本、截圖及示例預期值。繁中 Markdown 為主稿，英文逐頁對照校閱後另列版本，未齊不可標示雙語完備。HTML 以相對路徑靜態轉換，PDF 另測中文字型授權與換頁，內建說明以方法 ID 對應相同錨點，三者均為候選輸出。現有本機套件由 [local_package.py](../../tools/local_package.py) 篩選並重寫 Markdown 連結。

清冊 document_scope.csv 的 PUBLIC READY 必須完成人工內容、來源、授權與隱私簽核，本次無自動核准。PUBLIC REVIEW REQUIRED 待審，INTERNAL ONLY 不隨版，PRIVATE 限制存取，ARCHIVED 只留復原。分類本身沒有權限保護作用。旗標可能只是程式範例，按保守分類複核。舊連結保留，不挪動有腳本依賴的歷史證據。
