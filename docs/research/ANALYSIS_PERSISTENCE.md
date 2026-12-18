# H.2 分析保存契約 · 2026-12-13

## 資料權責

一次成功分析對應一筆 Registry 衍生表。分析 ID 同時作為結果 Dataset ID。表內保留 TypedDataset、stableId、lineage。DatasetRecord.analysis 為空即一般資料表，非空時採 H1 有序字串欄位。沒有第二份結果表，也不持久化畫面、投影、工作、計時器或指標。

H1 由 Statistics::Publish / Restore 編解碼。順序為格式、分析 ID、方法 ID、方法與演算法版本、來源 ID、來源 revision、計算時 epoch、缺失及更新策略、可選種子，再接方法專屬欄位角色與參數。最後為警告及按鍵排序的額外輸出。數值使用 to_chars / from_chars 回讀，陣列帶長度，矩陣驗證維數。支援 scalar、vector、矩陣與一份主表，額外獨立表需另建衍生結果。失敗及取消不覆蓋上次成功結果。未識別方法版本保留原始紀錄，Restore 回報錯誤。完整失敗歷程不入檔。

## 版本與交易

- 在 UI 執行緒 Capture，將唯讀快照交給 AREM。完成時核對 pending ID、LiveDocument revision、來源 ID 與 revision。取消、替換文件、Undo 或切換期間若版本不一致則不提交。控制項銷毀請求停止，工作無 HWND。
- Run and save 建立新 ID。Refresh live result 按原規格從目前來源重算，維持原結果 ID，增加結果 revision，並更新綁定快照及相依管線。只允許同一來源及方法。手動重算期間禁止另一個工作，無自動重算。來源更新後開啟或刷新統計檢視會標記舊結果。其他消費端仍可顯示最後一次成功的值。
- Fixed 保存輸出與參數，不保存完整歷史來源。可檢視原結果且可還原規格。來源版本消失後無法重新產生該輸入，拒絕原位重算。舊 epoch 僅供追溯，不當成跨程序身分。
- 綁定使用結果的穩定 ID，刪圖不刪表。直接編輯結果由 Replace 拒絕。來源有已保存分析或結果有消費者時先解除相依。獨立副本沿用 Duplicate，保留表及 lineage、移除 H1，後續修改互不連動。固定表亦可經 Data 匯出。
- 新增、重算及刪除採 LiveDocument 交易，正式結果與 History 一起變更。ProjectSerializer 25 增加 H1，26 增加卡片來源及兩個篩選。舊版使用空值，不追溯捏造分析。含新資料時拒絕有損降版。未提高檔案大小或欄位限制。大型多眾數輸出會增加檔案大小，尚未完成上限壓測。

測試入口 tests/StatisticalEngineTests.cpp。包含 Save/Open、未知版本、25 → 26、拒絕有損降版、舊工作、來源保護及篩選交集。
