# H.Final 整合與重現 · 2026-12-18

工作基準 34e0fffe 加未提交檔案，從 hExplorer47Step 接續。採用完整本機工作樹的白名單快照，原始碼及證據均未移除。其他工作區活動與實際額度 UNKNOWN。額外支出 NT$0。Phase H CONDITIONAL，公開發行與 Phase I HOLD。

## 工作順序及邊界

1. [整理前盤點](../development/INVENTORY.md) 先於本次工作樹寫入。執行各層 CSV、Git 及重複內容比對。保留研究目錄與五份共用文件的引用。
2. [正式工作區](../../src/Standalone/StatisticsWorkspace.inl) 的 Poll 只接受目前 Job 的 completed 物件，stop 未請求、目標 ID 一致、來源與文件版本有效。提交點依然檢查 live document 及 Publish。PCA 匯出有獨立輸出身分及 epoch 檢查，未替換成一般分析檢查。
3. [受控逆序測試](../../tests/FinalStudyChecks.inl) 讓舊工作等候閂鎖，在來源修改、新 AREM 工作完成及發布後才讓它計算完。舊分析成功但拒收，亦確認來源單獨過期、錯誤目標、錯誤 epoch、完成才取消均不能通過。驗證 Registry 記錄數、當前表格、來源更正、Undo、Redo 與 BSPJ 編解碼後重投影。此處是正式運算加受控工作者與工作階段，非在 GUI 同時啟動兩個分析。
4. [方法手冊](../statistics/README.md) 與 [方法驗收矩陣](../research/H_FINAL_METHOD_MATRIX.md) 分開維護。以 [檢查工具](../../tools/check_docs.py) 核對 47 個 ID、原生畫面與輸出。原有 47 組歷史證據不重新命名，不當作新版每個方法都重新操作過。

## 重現

依 [建置指南](../../BUILDING.md) 設定路徑，使用有互動桌面的本機 PowerShell。請先結束其他 BasicS 執行個體，每次提供全新外部目錄。只在自有測試副本操作。驗收驅動使用現有 C# 及 Windows PowerShell，過程中不要操作自動化視窗。效能測試應避開其他編譯和測試。

```powershell
$run = Join-Path $env:TEMP ('basic-review-' + (Get-Date -Format yyyyMMddHHmmss))
python tools/verify_clean.py $run
if ($LASTEXITCODE) { throw 'build or tests failed' }
$exe = Join-Path $run 'out/Release/BasicS.exe'
$m = 'docs/research/benchmarks/phase_h/maturity'
& "$run/out/Release/StatisticalEngineTests.exe" --completion-order
& ./tools/run_h47.ps1 -Executable $exe -Destination "$run/native" -Suite Acceptance
python tools/check_h47_native.py $exe "$run/native"
python "$m/h9fixtures.py" "$run/fixtures"
& ./tools/run_h47.ps1 -Executable $exe -Destination "$run/perf" -Suite Performance -LargeCsv "$run/fixtures/pca100000x32.csv"
python tools/h47_metrics.py "$run/perf" ([Diagnostics.Stopwatch]::Frequency)
python tools/check_docs.py
```

完整建置試驗使用原始本機工具鏈及新的 source 和 build 目錄。此流程未測試僅取 Git 已追蹤內容的建置，亦未在無 SDK 的另一台電腦驗證。效能驅動的 cold 表示該程序第一次操作，未清空 OS 快取。視圖時間由派送起算，paint 與 DWM 為不同終點。Dashboard ready 須看到當前版準備與繪製完成記錄。資源取程序值，CPU 單位 ms，工作集與 private bytes 分開，不將包含快取的總峰值誤報為洩漏。

## 原生驗收 · hConsolidate47

Windows x64 Release 由全新建置輸出複製到 `build/verified-h47/Release/BasicS.exe`，SHA256 `3db7bed5b432d1798fb903319680bbb0819dfaa603772eec8f042c75dd171a59`。未覆寫舊的 build_pr120/Release/BasicS.exe。兩組驗收使用完全相同的二進位檔，在編譯 Debug 期間執行，其時間不併入獨立效能樣本。

|範圍|判定|可複驗的觀察|
|---|---|---|
|Fixed 與探查|PASS|[D1 紀錄](h47/hchxStep.txt) 將 9 改為 19，保存重開。4 與 5 均為 0.6，5 顯示階梯。9 在 [r1](h47/hchxStep-probe-0.png) 為 1，在 [r2](h47/hchxStep-probe-1.png) 為 0.8。|
|Live 與取消|PASS 限本例|[中止後保留一筆](h47/hchxStepLive.txt)，改值再分析得到兩筆。重開舊版標示 Historical result，傳遞時拒絕 Missing or stale analysis，新版 Row ID 5 對應 19。|
|分群跨工作區|PASS 限合成資料|[24 列、四組連結](h47/hchxTransfer.txt)，[重開樹狀圖](h47/hchxTransfer-restored.png)，選最後一筆 Ward 經對應視窗轉至 Visualization，[實際 PNG](h47/hchxTransfer-viz-export.png) 549 × 504。|
|舊專案與歷史|PASS 限兩份樣本|[依序開啟](h47/hchcReopen.txt) hxFinalTree、hxStepCheck、hxFinalTree，分別看到 4、2、4 筆。最後另存、[重開](h47/hchcReopen-copy.png) 仍四筆。|
|Dashboard 與 ICIA|PASS 限指定對應|從舊專案選 Hierarchy - analysis.4 → Cluster × Y，新增一張卡，查 X=1，另存重開再查。[前後各兩筆](h47/hchcBoardTree.txt)，[圖卡](h47/hchcBoardTree-card1.png) 與 [探查](h47/hchcBoardTree-probe1.png) 對應 Y=2、6。群號是此固定結果的鍵，不能當作可連續內插的值。|
|全部 47 方法|證據核對 PASS，最新全視圖 MANUAL PENDING|程式方法表、手冊、矩陣、既有畫面、日誌與 PNG 雜湊核對。未對每種語言、縮放及互動模式重新操作。|

使用 [NumPy 比對程式](../research/benchmarks/phase_h/maturity/hxNativeOracle.py) 2.3.5 環境。三份 BSPJ 包含[重新運算](h47/hchxTransfer.oracle.csv)、[歷史另存](h47/hchcReopen-copy.oracle.csv)及[含圖卡](h47/hchcBoardTree-board.oracle.csv)各 188 筆數值檢查。每步核對所選與可達最小合併距離，驗證成員集合、列 ID、群大小及 PCA 得分 Gram 矩陣。允許同距離的不同合併順序及座標軸反號。容差為 1e−11 × (1 + |參考值|)，最大絕對誤差 4.264e−13 以內，非零參考最大相對誤差 4.222e−16 以內。三份 CSV SHA256 相同，不能計為三組獨立資料集。

初跑兩支開檔驅動因換行組裝失敗，修正後又遇到匯入暫存資料觸發未儲存提示。改由空白文件直接開啟副本後重跑這兩項，其餘三項取自首次成功執行。使用 [驗證工具](../../tools/check_h47_native.py) 的 --reopen 指定第二份驗收目錄可重現合併核對。保留原始失敗紀錄在本機，不將其當作產品匯出失敗。所有畫面為原生程序，測試未使用系統剪貼簿。

## 成本邊界及資源歸因

- [ABI 探針](../../tools/h47_storage.cpp) 以 MSVC x64 /std:c++20 /O2 /MD /DNDEBUG、相同快照 include 目錄單獨編譯。sizeof(DatasetCell)=64，sizeof(DatasetRow)=128。100,000 × 32 的列及儲存格物件最少 217,600,000 bytes (207.52 MiB)，未含配置器、容量餘量、COW 區塊與外部字串。這是邏輯成本。
- [Describe](../../src/StatisticalEngine.cpp) 有列識別的完整排序資料每個有效值存 3 個 double（值與 Row ID 高低位），全部有效時 76,800,000 bytes (73.24 MiB)。Publish 另建立每塊至多 256 KiB 的 H1 二進位字串，已發布版本要能獨立保存。GUI 在 Commit 後 Refresh，舊的 completed 物件這時仍可能存活。排序索引、數值暫存及還原結果另有短期成本。已證實存在多種表示，尚未用 heap trace 將峰值逐塊歸因。不能以總工作集減去估計本體大小便宣稱差額全為洩漏。
- 下一步以同一份 CSV 分別只選 1 欄與 32 欄，對 Publish、Restore、切換專案後記錄分配堆疊與存活量，確認是否能安全重用剛完成且版本相符的不可變結果。不得捨棄排序值或原始 Row ID 壓低數字。
- Mind Map 使用新 Release 的 MindMapWindowRuntimeTests，設定 BASICS_MAP_BENCH=1、BASICS_MAP_CONTINUOUS=1，將標準輸出存為 map.csv 後用 [分位數工具](../../tools/h47_map_metrics.py) 讀取。每種操作第 0 筆暖身，後續 60 筆。interval 為前一個 DwmFlush 返回到此次返回，非面板實際掃描時間。

## 獨立建置結果

|組態|CTest|其中 StatisticalEngineTests|
|---|---|---|
|[Release](h47/testRelease.txt)|105/105，211.56 s|第 78 項，9.02 s|
|[Debug](h47/testDebug.txt)|105/105，184.99 s|第 78 項，15.56 s|

兩種組態另以 --completion-order 單跑均返回 0，輸出 tree.race,old-rejected,late-cancel,undo,redo,board-reopened,4。Release 測試目標 /UNDEBUG 生效。總時間受新路徑程序首次啟動影響，不能推論 Debug 比 Release 快。編譯有 MSB8029 暫存目錄、C4819 目前字碼頁 950，以及 D9025 旗標覆寫等警告。CTest 紀錄中本機審查目錄以 <review> 取代。快照中 731 個輸入與正式工作樹相符，不含發行包、安裝程式或已審核授權。

## 操作效能矩陣

i5-12450HX，12 個邏輯處理器，Windows 本機 Release。完成 CTest 後單獨依序執行。沿用原生 CrossFinal.cs、Lifecycle.cs、hfViews.ps1 路徑及相同合成檔。board.csv 為 100,000 × 12，pca100000x32.csv 為 34,470,480 bytes，SHA256 EE5656E726D96908D8B0CA8A0F0C359A4E4B6CC958CB729C60C8BDF1870A6238。統計驅動增設程序記憶體檢查點。無法保證歷史負載及桌面排程相同，差值不證明特定程式修改加速。本輪未改渲染及資料引擎。

|測點 ms|n|歷史同口徑|本輪|判讀|
|---|---:|---:|---:|---|
|Dashboard 冷頁初始同步 P50|3|9.33|6.72|小樣本|
|冷頁 ready + paint P50|3|419.92|447.62|仍慢，最慢 462.35|
|暖頁 DWM P95|30|21.55|21.26|本次低於 50|
|Revision 2 初始同步|1|105.44|87.05|CONDITIONAL，未證實穩定低於 100|
|Revision 2 ready + paint|1|460.96|525.44|首回應不代表圖表已完成|
|Data → Dashboard DWM P95|40|165.77|89.64|最慢 101.48|
|Data → Math Pad DWM P95|40|88.13|53.34|最慢 64.38|
|連續調整大小 P95|30|111.83|41.64|最終尺寸另外耗時 145.15|
|間隔調整大小 P50|20|78.15|51.12|最慢 212.15|
|綜合圖、ECDF、表格 DWM P95|各 30|49.05 / 41.42 / 28.26|50.43 / 35.36 / 28.22|暖機循環，非首次分析|

[完整分位數](h47/metrics.csv) 採 nearest rank，n<30 不列 P95，不推估 P99。[舊版摘要](../research/benchmarks/phase_h/maturity/hxPerformance.csv) 的 hxLarge、hxBoard、hxLife 原始日誌經相同工具重算可對上表格口徑。原生 [跨頁](h47/hchfCross.txt)、[工作區及縮放](h47/hchfLife.txt)、[綜合圖](h47/hchcMemory.txt)、[更新後畫面](h47/hchfCross-settled.png)、[32 欄畫面](h47/hchcMemory-2.png)。

在[追蹤原檔](h47/hchfCross.csv)用 Stopwatch 每秒 10,000,000 ticks 對齊 j=33，見[更新分段](h47/updated.csv)。進 Dashboard 67.14 ms 內含布局 39.62 ms。58.19 ms 時啟動頁面驗證及投影，經 302.06 ms 結束。可見四圖均命中本次驗證結果，boardRaster 141.68 ms，首個 ready 後 paint 至約 512.32 ms，外部觀測 525.44 ms，下一個 DWM 同步點 530.04 ms。重疊時間不可直接相加。後續 25 次快速切換保留最後選取。優先拆解 pageValidateProject 各欄映射和投影成本，再判定能否共用，禁止重用跨版本結果。

[心智圖原始紀錄](h47/map.csv)與[摘要](h47/mapMetrics.csv)涵蓋 10、100、500、1,000 節點。平移 interval P95 依序為 13.69、21.23、35.07、48.55 ms。千節點拖曳、滾輪、工具切換為 41.20、41.63、7.81 ms。前三種畫布互動各 60/60 次超過 16.67 ms，60 Hz 目標 FAIL。千節點最大工作集 24,469,504 bytes、77 GDI、176 Handles。比較[歷史結果](../research/benchmarks/phase_h/maturity/mindmap/continuous.csv)應先核對 client 大小及系統負載，本次 1184 × 781，不以單次改善或退步推論原因。

工作區混合短測的 Data → Dashboard 第一次與最後一次工作集 287,916,032 → 289,812,480 bytes，GDI 386 → 386，Handles 734 → 736。獨立跨頁程序由 j=0 至 33，峰值工作集 409,731,072 → 594,886,656 bytes，GDI 325 → 325，Handles 723 → 724。峰值不可當成結束時的保留量。多小時循環仍 MANUAL PENDING。

### 同一來源、不同分析欄數

在 Performance 指令加 -OneMeasure 並換新目錄即可重跑[單欄對照](h47/oneMeasure.txt)。該驅動 shape 的第二個數字是預期結果列數，兩次都匯入相同 32 欄、十萬列，分別選首欄與全部。結果表完成至 DWM 同步分別 256.98 與 2,255.93 ms（自送出開始，排除匯入）。樣本各一個程序。

|選取|進入 Statistics 私有 bytes|表格完成私有 bytes|私有增量 MiB|程序峰值工作集 MiB|
|---|---:|---:|---:|---:|
|1|256872448|265826304|8.54|439.43|
|32|253730816|560570368|292.63|747.50|

32 欄結果建立時工作集 598.45 MiB。第 5 至 30 輪畫面循環每 5 輪讀值，工作集固定 627,576,832 bytes，私有 bytes 固定 560,570,368，Handles 731，GDI 411 降至 399，閒置三秒後 392。閒置 CPU 累積時間增加 0 ms（程序計時解析度內）。歷史峰值約 732 MiB，這次高約 15.6 MiB。兩次匯入私有成本接近，主要差異形成於運算至結果表格完成，並未隨後續視圖次數線性增長。

32 欄私有增量約為一份排序三元組的四倍，這個比例無法單獨證明副本數。[DatasetRecord](../../include/Application/DatasetRegistry.h) 的 analysis 是按值存放的字串向量，與資料列 COW 不同。[Refresh 與選歷史](../../src/Standalone/StatisticsWorkspace.inl) 會擷取 registry 並還原輸出。應先驗證 registry、文件歷史、還原矩陣各自存活量，再評估共用不可變 payload，保留取消、Undo 及過期檢查。
