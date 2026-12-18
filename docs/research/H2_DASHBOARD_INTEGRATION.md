# H.2 Final / D.1–D.2 續作與驗收 · 2026-12-13

整體 CONDITIONAL。Phase G 技術債保留。使用者確認兩個原型方向後進入正式整合，未進 H.3。

|Gate|結果|範圍及差異|
|---|---|---|
|A|PASS（已測契約）|[H1](ANALYSIS_PERSISTENCE.md) 分析主表只存一次。規格、參數、輸出、版本、未知版本拒讀、來源保護、Live 原位重算、磁碟 Save/Open 與 History。Fixed 無歷史原始資料重建。|
|B|CONDITIONAL|主視窗 Statistics、AREM、取消、警告、歷史、虛擬表。未完成中央結果分頁、完整在地化及跨 DPI 驗收。|
|C|CONDITIONAL|結果表可用 Visualization 綁定，五種生命表 XY 投影通過核心測試，內嵌 lx 使用實際結果。完整 GUI 映射及失效提示 MANUAL PENDING。|
|D|CONDITIONAL|[H-V2](LIFE_TABLE_METHODOLOGY.md) 逐歲部分外部驗證。無官方直接 Lx，未比較完整 ex。|
|E|CONDITIONAL|主窗三區、卡片選取、批次類型、單卡樣式、刪除、格線自動布局、Timeline、展示及退出。自由座標、對齊等距、研究主題頁籤、獨立數值／表格／文字容器仍 PLANNED。|
|F|CONDITIONAL|[配對規格](MULTIVARIATE_DASHBOARD.md) 自動配對、鎖 X、手選配對、分頁、確認、取消、批次交易及同來源全域與個別篩選。完整系列／分組角色、頻數及分布候選、跨卡片聯動未完成。|
|G|CONDITIONAL|受限投影與共用工作、檢查取消及失效。批次確認仍同步驗證。每圖像素快取、同鍵命中率及長時負載未完成。|
|H|CONDITIONAL|最新測試見下表。未執行的視覺與硬體組合維持 MANUAL PENDING。|

## 最新建置

- 本機 Visual Studio BuildTools、Windows、Core i5-12450HX。Release focused 3/3，完整 Release 104/104（7.58 s）、Debug 104/104（9.51 s）。發生過 Debug LNK1168 檔案使用中，後續成功重建，不沿用失敗那一輪的測試。日誌 build_pr120/hFinalBuild{Release,Debug}.log 與 hFinalTest{Release,Debug}.log。
- build_pr120/Release/BasicS.exe · SHA256 F18FC6BE2DE795D89BE4F3F390B757345666CFCAB4B20B0D1BBD3C8E766CFD2B
- [H-V3](STATISTICAL_VALIDATION.md) 的 49 項獨立數值比對兩版通過。原生 GUI 以 Win32 訊息、BM_CLICK、視窗及項目數核對、PrintWindow 擷取，未檢查所有儲存格。未使用 HTML 作為實際驗收。

## 原生 UI 及效能

- [生命表](benchmarks/phase_h/life-ui.png) · [描述統計](benchmarks/phase_h/desc-ui.png) · [操作紀錄](benchmarks/phase_h/native.log)。官方應用程式使用自建 closed.csv，qx、lx、dx 各保存一份結果，固定版重算停用，Undo/Redo 與模式往返通過。Basic_S_Test_100000.csv 兩個量化欄位得到兩列，分組後六列。與 H01 相較已保留三區、狀態及結果表，左側原生藍色選取、長名稱、英文方法內容及縮小後曲線仍需精修。
- [兩卡](benchmarks/phase_h/dashboard-ui.png) · [五卡](benchmarks/phase_h/dashboard-ui-five.png) · [容量提示](benchmarks/phase_h/dashboard-ui-limit.png)。十萬列，6 個合適欄位共 15 組，首批 12，鎖定後 5。取消不改文件，兩卡及五卡批次、Undo/Redo、模式返回時數量正確。展示及退出有送出操作，未逐像素驗證。最初驅動誤送 Delete，修正控制項編號後重跑。畫布小圖已縮減固定外距，窄卡及密集點列仍不易讀，需捲動長名稱。與 DB-G-01 相比仍為固定格線，缺少主題頁及摘要卡。
- 100000 × 6 與 × 12 已在原生預覽選取並安全拒絕。此來源僅有 15 組合適配對，24、50 僅以容量判斷，未執行 GUI 負載。現有 DashboardLayoutCapacity、ValidateDashboardState、ResolveDashboardLayout、分隔線與匯出共同依賴最多五個 slot。不可僅調高上限。

|每程序一輪，20 次翻頁|修正前 P50 / P95 ms|修正後 P50 / P95 ms|確認到清單 ms|峰值工作集 bytes|GDI|
|---|---:|---:|---:|---:|---:|
|2 卡|20.50 / 31.14|15.57 / 28.17|525.06|261951488|319|
|5 卡|100.14 / 109.09|14.97 / 23.07|1187.28|342282240|319|

P50 為中間兩值平均，P95 取排序第 19 值。BM_CLICK 返回只反映同步控制項處理。清單更新以 20 ms 輪詢，不能當成首屏完成。兩組閒置 1.4 s 期間程序 CPU 記錄增量皆為 0 ms，僅此短樣本。修正前五卡翻頁 P95 超過 100 ms，FAIL。調整列表重繪合併、局部繪製及小圖外距後降至 23.07 ms。Phase G 長條圖暖重繪 P50 16.86、P95 20.78 ms 與此數據測量不同，不計算倍數。未證實單圖與資料編輯無退化。

[兩卡前](benchmarks/phase_h/before-dashboard-native.log) · [兩卡後](benchmarks/phase_h/dashboard-native.log) · [五卡前](benchmarks/phase_h/before-five-native.log) · [五卡後](benchmarks/phase_h/five-native.log) · [重現](benchmarks/phase_h/replay-h2.ps1)

[資源測試](benchmarks/phase_h/pressure.csv) 為本輪中途核心實測。Release StatisticalEngineTests.exe --pressure 加上 CSV 路徑。4 workers，已解析表的再次建構與統計、取消、5 次投影及版本替換合併約 885 ms，取消觀察 12.62 ms（含輪詢），取樣峰值工作集 329035776 bytes。沒有 GUI 或磁碟解析同時負載保證。另有超過 512 MiB 估算的工作拒絕測試。非硬性 RSS 上限。

## 精確續作

1. src/Standalone/DashboardPanel.inl 的 Panel::Save 仍進入同步 CommitDocument 與完整 ValidateDashboardState。先量測確認階段投影，再考慮與 PreviewProjection 共用不可變驗證結果。不可略過驗證。
2. 擴充 Application/DashboardState、ProjectSerializer、DashboardRenderer 與輸出共用分頁布局契約，先確立可見頁與 timeline card IDs，再處理 6/12/24/50、自由拖曳對齊與非圖表容器。避免僅擴充 UI。現有拖曳為 slot 及分隔線，並非自由布局。
3. 原生手測資料修改後的連動、傳送 Visualization、篩選對話框與交集、重新開啟、失效來源、長標籤、鍵盤、焦點、淺色、密度、100/125/150/200% DPI、閃爍與長時資源。未取得輸入至實際畫面、首屏、完整批次、Frame Interval、Paint Duration、快取命中、互動 CPU 及 UI 阻塞分布。勿以核心測試替代。
