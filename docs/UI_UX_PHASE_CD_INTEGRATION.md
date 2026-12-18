# Phase C+D production UI integration

2026-12-03 · Minimal Research · L 級整合 · NT$0

## Scope and invariants

沿用既有 Win32、WorkspaceUI、Layout helpers、UIMotion 與原生控制項。資料集、統計演算法、Workflow 執行語意、Apply、Undo/Redo、專案 schema 不因外觀設定改變。原工作樹已有大量未提交修改；本次沒有 reset、checkout、commit 或部署。

## Gate status — integrated; manual acceptance pending

| Gate | 已實作範圍 | 驗收邊界 |
|---|---|---|
| A | Light/Dark semantic tokens；UI-thread presentation settings；Comfortable/Compact metrics；對比測試 | 全組合實際 DPI／字型裁切 MANUAL PENDING |
| B | native button、checkbox、input/list 字型、focus/hover/disabled、popup menu；Dialog 淡入；motion policy | 輔助技術／完整 modal keyboard MANUAL PENDING |
| C | Main 導航指示器、Inspector 收合、字型／密度；Dataset typed headers、單位、缺失狀態、選取、owner-data rows | Main／Dataset 完整操作與視覺 MANUAL PENDING |
| D | Dashboard Timeline 可反向過渡；Workflow chrome／editor scene tokens、滑動 tabs、Reduced sections | live preview 與焦點 MANUAL PENDING |
| E | Mind Map 共用 theme/density/motion、既有路徑／glow／pages 保留；Appearance 選單 | 中文、最小尺寸、全部 dialogs 人工抽驗 |
| F | 有界 timer、完成／destroy 清除；字型、row image-list、menu 資源釋放；原生資源循環測試 | 長時間 soak、硬體比較 MANUAL PENDING |
| G | focused checks、Debug 全目標建置通過；完整集合 100/100 通過（98 + 修正後 2 項重驗） | 不以 build/static tests 宣稱視覺驗收完成 |

## Shared integration

- WorkflowWorkspaceUI.h 保留 constexpr dark aliases 與 ResolveDesignTokens；新增 controlBorder/onAccent/success、密度解析與 Current tokens。只在 UI thread 使用，不加入專案或 preferences schema。
- WorkspaceAppearance.h 在既有 native control 上 subclass，保留 HWND、原生命令、check state、鍵盤及 accessibility owner。字型隨 DPI 更新並於 HWND 銷毀釋放；表格列高 image list 明確由本層擁有。
- Popup 使用原生 modal menu loop，只暫時設定 owner-draw，返回後還原 item data/type 再派發命令；既有 owner-draw 不覆寫。Normal 使用 OS popup 動畫，Reduced/Disabled 使用 TPM_NOANIMATION，不修改 Windows 設定。
- Dialog 使用有界淡入，Reduced 最多 80 ms；關閉沿用原生 commit/cancel lifecycle，沒有延遲提交或關閉動畫。
- UIMotion 區分 Spatial／Feedback。Reduced 幾何動畫直接到終點，Feedback 最多 80 ms；Disabled 立即完成。Windows client-area animation 偏好可覆蓋應用設定。
- Main／Workflow 指示器使用 Value::Retarget，最後輸入優先。Timeline／Inspector 無活動時停止 timer；Main layout 不再逐個 MoveWindow 同步重繪。
- Workflow editor scene 明確接收 tokens；Export 忽略 editor tokens，保留原配色。儲存的圖表／節點樣式不被 chrome 主題重寫。

## Workspaces

Main 各 Inspector 頁及既有 workspace 入口保留。Appearance 新增 theme、density、motion、Inspector 顯示設定。原有 page-local draft 處理規則不變。Dataset Manager／Table Editor 仍由既有 registry／draft 管理，列表選取不創造新 binding。

Dashboard 保留卡片／Timeline 業務操作，接入色票與有界展收。Workflow 保留 Output Apply 與 graph 語意。Mind Map 保留文字編輯、路徑高亮、glow、畫布與分頁動畫；Comfortable 工具列保留 36 DIP icon hit area，Compact 32 DIP；基本 fields 分別 32/28 DIP。

## Verification evidence

- 首輪 Release BasicSStandalone／StandaloneWorkspaceUITests 建置成功。
- 首批 Core public-header boundary、Standalone boundary、StandaloneWorkspaceUITests：3/3 通過；UI assertions 在 Release 亦啟用。
- 巨集順序修正後，MatrixEditor 明確 include commdlg.h；未變更 CMake 架構或安裝依賴。
- Computer Use launch_app 逾時，曾短暫列出 Basic_S 主視窗，取得截圖前消失。未反覆啟動；只清除本次 launcher 留下、無視窗且鎖住 Release exe 的程序，保留先前 session 程序。
- 原生 Mind Map 測試曾抓到 toolbar overflow 尺寸契約變動；保留既有 Comfortable hit area 後重驗。失敗執行的 timing 不當作最終通過證據。
- 最終結果與性能數據見下方。

## Manual acceptance

MANUAL PENDING：Light/Dark × Comfortable/Compact × 100/125/150/200% DPI × 中英文；跨螢幕 DPI；縮放／裁切；各 workspace／dialog 鍵盤與 screen reader；Main／Dataset 完整 Apply/cancel；閃爍與快速操作手感；真實大型專案 frame pacing、CPU、記憶體與長時間 soak；AviUtl2 Host 實機回歸。Native tests 只覆蓋其明確測試情境。

## Future data workspace

保留 DatasetRegistry／TypedDataset authority、穩定 ID／revision、Dataset Manager 與 owner-data ListView。型態與單位從 metadata 呈現，cell status 沿用 typed formatter。未新增純資料 engine、第二套 owner、多資料集 workspace 業務功能或儲存格式；未聲稱完成大型資料虛擬化／新欄位 Inspector。

## Artifacts

驗收候選為 build_pr120/Debug/BasicS.exe，已完成建置及自動化驗證。完整日誌位於 build_pr120/phase_cd_*.log。本階段不部署 Host。

## Final automated verification — 2026-12-03

Debug 全目標 build PASS，包含 BasicSStandalone、Core、Host plugin/UI 及測試目標；未執行 DeployDataVisualization。首批 focused 3/3 PASS。完整 Debug CTest 已執行全部 100 項：首輪 98 PASS、2 FAIL；更新兩個過時 UI 斷言後僅重建／重跑受影響 2 項，2/2 PASS。最終集合 100/100 已通過，並非一次全套零失敗；其餘 98 項通過後沒有修改正式程式。git diff --check PASS。

兩個修正：action height 的 30 DIP 舊預期改為共用 Comfortable 32 DIP；ControlBorder 不再等於裝飾 Border。FunctionEditor 首輪 assertion 導致 timeout，並非計算或效能逾時，修正後 0.81 s 通過。

新驗證包含文字／邊框對比、Reduced spatial/feedback、密度/DPI 數值邊界、Workflow editor theme 不改 export color，以及主題／密度循環 GDI 生命週期。

### Native performance sample

MindMapWindowRuntimeTests，Debug，Windows，既有場景；非全軟體／長時間硬體基準。

| 指標 | 實測 |
|---|---:|
| 24 次 theme/density 循環 GDI objects | 77 → 77 |
| 循環前後 working set | 22,941,696 → 22,941,696 bytes |
| 250 ms 閒置樣本 CPU time | 0 ms |
| section timer／paint／layout 次數 | 25／26／28 |
| timer interval avg／p95／max | 22.509／32.033／35.509 ms |
| paint interval avg／p95／max | 22.069／38.664／47.443 ms |
| paint duration avg／p95／max | 1.510／2.696／3.177 ms |
| selection timer／paint／layout 次數 | 9／8／1 |

短期未觀察到 GDI／working set 累積。Paint interval 包含測試 message pump／排程，不能保證 60 FPS；仍需實機量測 Main／Dashboard／Workflow、大資料及長時間場景。未為通過測試停用 Normal 動畫。

### Testable executable

[Debug BasicS.exe](../build_pr120/Debug/BasicS.exe)

SHA-256: 3D52CFB2B95606C5A5F43DFDB5D6702B8EF5DADEF3A4BC885C607A58AB7413F8

請使用此 Debug 候選驗收。Release 路徑是較早增量版本，不是最後版本。Debug 用於功能驗收，不能等同 Release 效能基準。

- [Final build](../build_pr120/phase_cd_final_build.log)
- [Full regression summary](../build_pr120/phase_cd_full_tests.log)
- [Full regression details / native metrics](../build_pr120/phase_cd_full_test_details.log)
- [Affected test rechecks](../build_pr120/phase_cd_regression_recheck.log)

本輪整合與自動化驗證停止，等待使用者實機驗收。MANUAL PENDING 項目尚未通過驗收，目前沒有 GUI 截圖。


## Visual fidelity follow-up — 2026-12-03 (修正版；實機驗收未完成)

使用者實機驗收未通過：方角、原型落差、頁面切換閃爍及更新率問題。此前 100/100 是功能測試集合結果，不是 UI 驗收。維持本機 NT$0；無 Data Engine Research 修改。

### UI-1 fidelity audit

對照 Minimal Research 規格、B.2 prototype.css／prototype.js、Phase A 及本報告；使用者僅提供文字回饋，未提供實機截圖。參考 https://lucianlabs.dev/uxui-prompt/ 與 https://motion-reference.takayustudio.jp/ 作互動方向核對，未複製資產或引入套件。

| 項目 | 修正前確認事實 | 本輪處理／剩餘邊界 |
|---|---|---|
| 灰紫雙主題、密度 | 已接入 shared tokens/metrics；並非完整視覺落實 | 保留；跨 DPI、語言實機仍待驗收 |
| Main owner-drawn 按鈕 | 明確呼叫 Rectangle | 共用真正填色圓角，6 DIP radius、焦點 accent border |
| 共用標準按鈕 | 先填滿矩形，再畫 diameter 6 的空心 RoundRect，角落仍為矩形填色 | 改為 parent surface 外側與 diameter 12 的完整填色 |
| Checkbox／Radio | DrawFrameControl 原生 glyph 可能出現白色區塊 | 改用共用主題填色、線性勾選與 indeterminate／disabled；保持原生 BM state／操作 |
| 單行輸入框 | 原生外框 | 僅 bordered single-line edit 接入 nonclient 圓角；不接管 native text/caret/IME；多行、捲軸、in-place 保留原生 |
| ComboBox | 原生 closed-face，主題不可保證完整覆蓋 | drop-down-list 接入共用圓角、線條箭頭、文字與焦點；editable combo 保留原生；popup 保留 native loop |
| Icons、容器、Inspector | 局部統一，仍有文字按鈕、原生 group boxes、分組層級差異 | 新增共用 8 種線性 icon，接入 Main 五個 Inspector 導航及 Workflow/Mind Map/Dashboard 入口；全域容器及 Inspector 層級仍部分實作 |
| Context Menu | owner-draw rows，外框及動態由 Windows 控制 | 外框圓角受 OS 限制；尚非 B.2 自訂 popup 效果 |
| Motion | indicator、Inspector、Timeline 等有 Value retarget；hover 主要即時回饋 | 保留 Normal/Reduced/Disabled；hover 插值及全工作空間過渡仍屬部分實作 |

### UI-3 source findings and changes

- Main 與 Workflow 每次 WM_PAINT 建立／銷毀相容 DC、bitmap，改為按尺寸重用、有明確析構清理的共用 PaintBuffer；配置失敗退回 target DC。
- Main 原 WS_OVERLAPPEDWINDOW 未帶 WS_CLIPCHILDREN，父層繪製可能覆蓋 HWND 子控制項；加入裁切。這是已確認程式路徑及疑似閃爍成因，尚非實機根因驗證。
- Main navigation-only timer 原本 invalidates 全主視窗並觸發 chart rasterization，現在僅 invalidates navigation HWND；Inspector/Timeline 仍透過 layout 提交重繪。
- Move helper 跳過位置尺寸不變的 HWND；UpdateContext 不再先同步 Dashboard layout 後又重複 LayoutControls。
- Main/Workflow BitBlt 限制至 paint invalid region；仍會繪製其離屏場景，未宣稱完全消除離屏全幅繪製成本。
- UIMotion 新增 NowMilliseconds，Main／Workflow／Mind Map／Dialog 的 start、retarget、sample 使用同一 steady_clock 時基，減少 GetTickCount64 的粗粒度取樣；不改系統計時器解析度、不宣稱提高實際 FPS。
- Main shutdown profiler 新增 chrome_animation_update_interval；既有 paint duration/interval 及 ChromeBitBlt 分開保留。BitBlt 完成不是桌面 compositor 呈現時間，actual presentation interval 明確 unavailable。沒有新增固定常駐 Timer。

### UI-4 validation boundary

Computer Use 曾取得 Main accessibility tree，但當時兩張截圖實際顯示 Avast 正在掃描 BasicS.exe；保存在 build_pr120/ui_followup_evidence/before-0.jpg 與 before-1.jpg，僅作啟動受阻證據，不是 UI baseline。後續擷取回報 foreground window did not report a process id。未變更安全軟體設定、未反覆啟動。無可用修正前後 GUI 截圖；不得把 native harness 結果外推為使用者硬體畫面。

Light/Dark、Comfortable/Compact、100/125/150/200% DPI、中英文、IME／screen reader、快速切頁、反向動畫、焦點、長時間 CPU/RAM/GDI、Settings/Dialog 全面視覺：MANUAL PENDING。使用者實機回報問題尚未宣告解決。

本輪變更限共用 UI appearance、Main/Workflow/Mind Map 繪製與 motion clock、對應 runtime tests／文件；既有資料引擎、統計與專案儲存變更維持原狀。

### Mind Map icon background correction

工具列 17 個圖示是 GDI 線條，沒有 PNG／bitmap 去背資產。確認兩個繪製缺陷：Ellipse／Rectangle 圖示繼承呼叫端畫刷，可能形成白色內填；圓形按鈕外側未重畫，可能殘留舊背景。現在每次 owner-draw 先以當前 Header 填滿工具列按鈕範圍，圖示明確選取 NULL_BRUSH，結束後還原 DC 畫刷。Inspector 圓角按鈕外側亦填上 Panel。正常、按下、焦點、停用狀態保留各自主題色。

新增測試直接呼叫正式 WM_DRAWITEM，刻意預置 WHITE_BRUSH 與洋紅舊底，逐像素確認沒有白色內填或舊底殘留、四角等於當前 Header、畫刷有還原。這驗證繪製輸出，不替代全螢幕、不同 DPI 的實機視覺驗收；也不適用使用者匯入心智圖節點的圖片背景。

### Follow-up gate status

| Gate | 狀態 | 尚未完成 |
|---|---|---|
| UI-1 | 程式／規格差異盤點完成 | 使用者實機截圖對照未取得 |
| UI-2 | 優先元件修正已實作 | 全域容器／Inspector 層級、部分原生控制項、hover 插值與原型仍有差距 |
| UI-3 | 共用繪製及時間取樣修正、診斷已實作 | 真實呈現間隔不可取得；穩定接近 60 FPS、閃爍根因消除尚未驗收 |
| UI-4 | 原生 runtime 與功能回歸；實機 MANUAL PENDING | 全工作空間主題／DPI／IME／焦點／長時間負載的視覺驗收 |

完整 Debug 建置通過（ui_followup_full_build.log）。完整回歸為 99/100；新增中文輸入測試因來源檔 code page 解讀造成字串錯位，改用 Unicode escape 後該項重驗通過（ui_followup_runtime.log）。屬 99 + 1 重驗，並非一次完整 100/100。正式程式未因該測試修正而改動。Mind Map 圖示後續修正另增量建置與 focused runtime 驗證。

最新可測試程式：build_pr120/Debug/BasicS.exe；不要使用舊 Release 執行檔。測試日誌均保存在 build_pr120/ui_followup_*，未部署至其他產品目錄。

最終 Mind Map focused runtime 通過（21.17 秒，ui_followup_icon_test_details.log），含 17 × 2 主題 × 4 狀態 = 136 組圖示背景像素檢查。新增原生 edit/Undo、ComboBox selection、checkbox state 檢查通過。

| 原生測試量測 | 平均 / p95 / 最大或前後值 | 邊界 |
|---|---|---|
| 動畫更新間隔 | 20.600 / 30.705 / 31.420 ms | 非實際呈現 FPS |
| Paint interval | 19.566 / 32.303 / 39.272 ms | 含排程與測試環境變動 |
| Paint duration | 1.732 / 3.187 / 3.495 ms | 不等同完整顯示延遲 |
| Framebuffer GDI | 1 → 1 | 暖機後反覆 resize／釋放 |
| 24 次外觀循環 GDI | 77 → 77 | 不代表長時間 soak 完成 |
| Working set | 23,265,280 → 23,265,280 bytes | 短期測試範圍 |
| 閒置 CPU | 250 ms 樣本內 0 ms | 不代表全場景零 CPU |
| Actual presentation interval / UI thread blocking | 未量測 | MANUAL PENDING |

最終執行檔 SHA-256：D72E4E9FE31E025D8DA4F8793B1FE5DC70F7460137BC63AE9C978AEE40006402。穩定接近 60 FPS 的目標尚未驗收；不可由此表換算宣稱顯示 FPS 達標。
