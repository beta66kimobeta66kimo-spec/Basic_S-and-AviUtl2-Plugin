# 原始碼健檢 · H.Final

[基準資料](inventory/code.csv) 為實體行及詞彙次數，不能從靜態數量推算每幀成本。以下按風險排程，無大型拆分。

|範圍|觀察與風險|建議與驗證|
|---|---|---|
|UIPlugin/WindowClient.cpp|15478 行、121 個 include、154 處 CreateWindowEx、53 處 Layout。宿主命令、控制項及配置耦合|先追蹤命令與控制項 ID，抽取無狀態布局計算。核對外掛生命周期和焦點，禁止讓 standalone 依賴宿主|
|UIPlugin/WorkflowProjectionPageWindow.cpp|10618 行、41 處失效呼叫。選取與投影成本可能混雜|以預覽版本作界線，比較同版重繪次數；維持 Workflow 和 Mind Map 職責|
|Standalone/BasicSMain.cpp|7199 行、86 個 include，模式切換、訊息及 Dashboard 共享狀態|先分離可測的頁面快取鍵和版本判定，按現有 trace 分離首回應、準備、繪製及合成|
|Standalone/MindMapWindow.cpp|3949 行、40 處失效。拖曳與命中依賴當前動畫幾何|比較路徑端點及拖曳後命中，工具列不跟隨畫布重建|
|StatisticsWorkspace.inl|1284 行。方法編號、角色控制與選單順序耦合，Poll、Commit 需保持原子|本輪只共用完成檢查，加入逆序測試。下次以方法 ID 對照欄位，先保留舊順序及 47 個畫面|
|StatisticalEngine.cpp|1229 行及 31 個直接 include，另有多個 inl。模型及繪圖可能各自重算摘要|先比對公式、樣本與誤差；限抽取完全相同定義。不要把有缺失及分組差異的計算合併。測試數值、序列化和 ABI|
|結果生命週期|Refresh 捕獲 Registry，探查 ECDF 還原已保存排序陣列。COW 僅保證部分儲存共享，向量與輸出不可假定零複製|記錄程序記憶體分段，追蹤存檔、圖形及清除後的保留量。無分配堆疊不能定性為外洩|

全域狀態審查先從共享執行器、主題、當前文件版本與回呼著手。避免從任意工作區改寫同一權威值。傳遞明確版本與不可變輸入後才拆分。檔案引用數不等於不必要的編譯依賴，須以乾淨建置及標頭變更重編範圍確認。

Phase I 仍 HOLD。現行 Win32、DPI、GDI 或 D2D 的裝置生命週期與輸出路徑不可直接當成未來三維幾何資料模型。保留 FrameProcessor → Chart 邊界、正式 Float64、來源 ID、分析樣本、版本鍵與輸出一致性。拆分前建立基準，分批在獨立目錄驗證，失敗只回復該小批明確改動。
