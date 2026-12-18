# Basic_S — Phase A UI/UX Audit

日期：2026-12-02。範圍：目前工作樹（含既有未提交變更），不是某個已發布版本。採 L 級跨工作空間盤點；本階段僅文件與本機唯讀檢查，未修改程式、建置設定或資料。

證據標記：**C**＝由目前原始碼確認；**H**＝歷史文件陳述，未在本次重驗；**I**＝設計推論／建議；**U**＝尚未驗證。C 不代表 GUI 已通過驗收。這是輕量架構與代表性實作抽查，不是逐個對話框的完整互動測試。

## 1. UI Architecture Overview

```text
Standalone BasicSMain（應用程式選單、Main Editor、Dashboard、播放／輸出）
  ├─ 原生 Win32 controls + owner-draw chrome + Inspector
  ├─ Dataset Manager → Table Editor / Import / Transform / Inference dialogs
  ├─ WorkflowWindow → canvas / Node Library / workspace tabs / hosted editors
  └─ MindMapWindow → toolbar / canvas / inspector / context menus

Application DocumentSession / EditorApplicationServices
  ├─ DatasetRegistry + TypedDataset / revision / dependencies
  ├─ EditorState / Dashboard state / Workflow instance state
  └─ Core 計算、chart geometry、共用 rendering contracts

AviUtl2 frontend：WindowClient / Workflow hosted editors → 明確 Apply → Host
Standalone frontend：既有 Core + 本機 rendering backend

交叉共用：WorkspaceUI palette/tokens、Win32Layout、UIStrings、布局模型
局部共用：UIMotion（目前搜尋到的產品使用者為 MindMapWindow）
```

**C**：這是一組原生桌面 UI 與共享 Core，不是單一 web component tree。主題、布局、資料語意已有共用基礎，但控制項建立／繪製／字型／在地化仍散落於 frontend。

**C**：`TypedDataset`／`DatasetRegistry`、Workflow store 與 editor draft 有既定權責；UI 改造不能引入第二套資料真實來源，不能把預覽、選取或畫面狀態直接視為正式 Apply。

規範：已檢查 `CONSTITUTION.md`、`Basic_S_Project_Guide.txt` 與架構筆記相關段落；本次及前次同 session 搜尋未發現適用的 `AGENTS.md`。保留 wrapper API、漸進式單一目標變更與 Core／Host 邊界。

## 2. Workspace Inventory

| 工作空間 | 資訊架構、布局及主要控制項（C） | 主要流程（程式碼路徑，未實機操作） | 設計檢查焦點（I/U） |
|---|---|---|---|
| Application Shell | BasicSMain；Project/Edit 選單、工作空間入口、狀態與播放／輸出控制 | 開啟專案 → 選工作空間／資料 → 編輯 → 儲存／輸出 | 全域與局部命令的層級、返回路徑、目前文件／工作空間辨識 |
| Main Editor | 主視覺預覽 + Data/Chart/Analysis/Animation/Presentation Inspector 分頁；固定 header/status/Apply 與可捲動內容 | 選資料與圖型 → 調整 draft → Preview → Apply | 高密度控制項、捲動可發現性、Apply 狀態；不能將舊 overlap 報告當成目前缺陷 |
| Dashboard | 整合於主 shell；卡片選取／多選、divider resize、Presentation editor 與 timeline chrome | 使用 Dataset → 卡片配置／樣式 → 預覽 → 個別／多選／整體輸出 | 卡片選取與全域設定的作用範圍、timeline 與 Main Editor 模式切換 |
| Dataset Manager | ListBox、名稱欄、9 個動作（匯入、啟用、三種 binding、改名、複製、刪除、編輯資料）、Apply/Cancel | 選 Dataset → 修改／binding → 巢狀編輯 → Apply | Active 與 Chart/Analysis/Inference binding 的差異是否清楚；巢狀 Apply 認知負擔 |
| Dataset Table Editor | owner-data ListView、欄位 ComboBox、值輸入、Set/Missing/Add/Delete/Rename、狀態與 Apply/Cancel | 選列與欄 → 輸入值／missing → 設定 → Apply draft | 表格式編輯與外部表單動作間的往返成本；鍵盤效率待測 |
| Workflow | Node Library、typed graph canvas、workspace tabs、hosted projection editors、Inspector execution/data preview | 建節點／連線 → 選節點／頁籤 → 檢查／編輯 → Output Apply | canvas 選取、Inspector、開啟分頁是否同一上下文；Failed/Blocked/Dirty 可辨識性 |
| Mind Map | 獨立 Win32 window；toolbar/overflow、canvas、可展開 Inspector、scope/section、owner-draw context menu | 建立／選取節點 → 結構／布局 → 屬性／樣式 → 檢視／輸出 | 已有較豐富 motion/control 實作，但不能直接等同全產品標準；選取／dirty patch 語意須保留 |
| Settings / dialogs | 語言在 Main Presentation；encoder path 有 ApplicationPreferences；另有 Style、Presentation、Import、Transform、Inference dialogs | 開啟局部設定 → 驗證 → 接受／取消 | 未確認統一 Settings 中心；不能把 chart theme 與 application theme 混為一談 |
| AviUtl2 / Legacy | WindowClient 與 Workflow hosted pages；Host 時間與正式輸出邊界 | 編輯 draft → Host Apply → Formal render | 與 Standalone 的樣式／行為一致性需另外實機驗收，不可僅測 Standalone |

## 3. Shared Component Inventory

| 基礎設施 | 已確認內容／主要來源 | 可重用評估 |
|---|---|---|
| 色彩與狀態 | `WorkflowWorkspaceUI.h`：深色常數、Dark/Light DesignTokens、hover/pressed/selected/focus/error/warning、contrast helpers | **高**：應沿用語意名稱；明暗切換的全產品接線尚未確認 |
| 密度／尺寸 | 同檔 DesignMetrics：4/8/12 spacing、28/24 control height、16 icon size、6 radius | **中高**：tokens 已有；各視窗仍有局部尺寸，需選擇性對齊 |
| 語意 toggle | 同檔 typed toggle activation、Standalone dark text role 與 native checkbox theme policy | **高**：保留鍵盤與 typed state，不以畫面 check state 取代權威 |
| 原生布局交易 | `WorkflowWin32Layout.h`：完整 final placement、DeferWindowPos failure fallback、ComboBox popup/row 分離 | **高**：已處理細微 HWND 問題，不宜再建平行 layout engine |
| Inspector／布局模型 | `StandaloneWorkspaceUI.h`、`InspectorLayoutState.h`、`DatasetManagerPresentation.h`、`TransformationDialogLayout.h` | **中高**：共用原則可延伸；工作空間專用幾何應保留 |
| 資料顯示 | DatasetInspection formatter、Table Editor typed status、WorkflowInspectorPresentation | **高**：類別名稱、missing/nonfinite 與 truncated preview 不應被視覺簡化破壞 |
| 在地化 | UIStrings / Localization 與 `GetString`；同時存在局部 `Tr`、條件式和英文 literal | **中**：共用資源可沿用，遷移缺漏而非另建系統 |
| Typography | Table/Import/Inference 使用 DEFAULT_GUI_FONT；Mind Map 建立 9pt DPI font；Transformation 建立 Segoe UI header font | **中低**：需統一 UI 字型角色／DPI lifecycle；圖表內容字型不可與 chrome 一律合併 |
| Buttons / menus / icons | native controls、Main owner-draw、Mind Map `DrawModernButton`／`DrawMenuVisual`；已定義 icon size | **中**：繪製策略分散；尚未確認完整共用 icon catalog，不能宣稱完全沒有 icons |
| Motion | `Standalone/UIMotion.h` Value、easing、duration presets、Retarget、Normal/Reduced/Disabled | **中高**：核心可重用，產品整合目前局部；不能用它取代資料／圖表動畫引擎 |
| Rendering diagnostics | FramePerformanceProfiler：各階段平均/p95/worst、request/coalescing/paint counters；Mind Map test diagnostics | **高**：先利用現有證據收集能力，再決定優化 |

## 4. UI/UX Problem Matrix

優先級表示後續處理順序，不表示本次已證實使用者遭遇故障。

| ID / 分類 | 證據與問題 | 影響／推論 | 優先級與驗證 |
|---|---|---|---|
| DS-01 共用 | **C** tokens 有 Light/Dark；抽查 Main、dialogs 使用 dark constants/theme hints，Mind Map 直接取 DarkDesignTokens | **I** 主題契約存在但採用不一致，切換與狀態對比可能不一致 | P1；逐元件 token mapping + 兩主題狀態截圖 |
| DS-02 共用 | **C** DEFAULT_GUI_FONT 與局部 CreateFont 並存 | **I** 字級／基線／DPI 一致性風險，非已確認模糊或裁切 | P1；100/150/200% 及跨螢幕測試 |
| DS-03 共用 | **C** 共用字串與 inline translations 並存；Main Edit/Undo/Redo、chart choices 的 Area 等為固定英文 | **C** 存在未完全資源化路徑；**I** 語言混雜與字長適配風險 | P1；繁中／英文全工作空間抽查，含錯誤訊息 |
| DS-04 共用 | **C** 多個 Add/CreateControl wrapper 各自設定 font/theme/style；native 與 owner-draw menus 共存 | **I** hover/focus/disabled/spacing 漂移與重複維護 | P1；先定義狀態契約，再逐個收斂，不直接大重構 |
| DS-05 共用 | **C** 多種獨立 window timer 與 presentation path | **U** 掉幀／耗電／延遲未量測；timer 週期不同不是缺陷證據 | P1 測量，依結果決定修正優先級 |
| WS-01 Shell | **C** 工作空間入口、Project/Edit、局部 toolbar/dialog 混合 | **I** 全域／局部命令層級及工作空間定位可能不清楚 | P2；以「匯入→分析→圖表→Dashboard→輸出」走查 |
| WS-02 Dataset | **C** Active 與三類 binding 是分開動作，管理員與表格各有 Apply | **I** 多重作用範圍與提交層級增加理解成本 | P1；設計 selected/active/bound/draft 明確標示，不合併權威 |
| WS-03 Table | **C** 選取 + 欄位 selector + 值欄 + Set；最小視窗 720×480（DPI-scaled） | **I** 批次修正可能較慢；**U** 實際任務耗時、鍵盤連續編輯能力 | P2；先觀察現有操作，不在 Phase A 新增 inline editing |
| WS-04 Workflow | **C** graph、tabs、projection 與 Inspector execution 有不同責任 | **I** 選取與編輯目標需有清楚對應，Blocked/Failed 應可追因 | P1；missing/invalid/dirty/success 各狀態走查 |
| WS-05 Main / Dashboard | **H** PR116 記錄 Inspector 修正，GUI acceptance pending；**C** 現有固定 footer/scroll helpers | **U** 不能認定舊 overlap 仍存在；Dashboard timeline 模式切換也待驗 | P0 驗收基線；縮放／短視窗／分頁切換錄證 |
| WS-06 Mind Map | **C** 自有 button/menu drawing、motion、inspector interaction | **I** 可做共用元件候選，但直接複製到其他工作空間會延續重複實作 | P2；先比對語意與鍵盤行為再提取 |
| AX-01 共用 | **C** 有 WS_TABSTOP/native controls 與自繪 surfaces | **U** screen reader name/role/state、focus ring、tab order、contrast 實測未完成 | P1；在視覺驗收中加入鍵盤與輔助技術，不以 owner-draw 推定不可存取 |

## 5. Motion & Rendering Assessment

**C：可保留的基礎**

- UIMotion duration 為 140/200/260/300/340ms；elapsed-time sampling、retarget continuity、out-of-order time guard，Disabled 直接到終點，Reduced 使用 0.35 時長。
- Mind Map 使用單一 motion timer、活動結束停止；要求 15ms wake interval，原始碼明言 Windows 可能 clamp。系統 client-area animation preference 目前映射 Normal/Disabled；Reduced 類型存在不代表已有全域使用者入口。
- Main preview 有 Auto/30/60/120 選項；Auto request=8ms；另有 dataset tab transition timer=8ms。Workflow Node Library 動畫使用 16ms timer 並於不活動時停止。
- Main/Workflow/Mind Map 均有 GDI/BitBlt 呈現路徑；Main 有 chrome/render 分階段 profiler，Mind Map 使用 paint damage 範圍 blit。不能從這些呼叫推定 GPU 加速或垂直同步品質。

**I：推薦方向**：共用 motion 詞彙、preference、完成／取消／重定向規則；保留每個 workspace 的局部 scheduler。先統一行為契約，不建立全域永動 timer，也不把 UIMotion、圖表動畫及 Host Progress 合併。

**U：後續測量**：idle/active CPU、request→paint coalescing、p50/p95/worst frame interval、輸入→可見回饋、resize/drag/scroll、最小化／背景視窗、長資料與高節點數。在同一機器、相同資料與視窗尺寸下比較；8ms request 不能作為 120 FPS 驗收證明。本次無效能數字、無新增 instrumentation、未跑 benchmarks。

## 6. Design System 建議（僅提案）

1. **以現有 WorkspaceUI 為基底**：整理 surface/text/border/action/selection/focus/validation tokens，建立採用表；不新建第二套色彩 authority，不換框架。
2. **明確 UI typography 與 density**：body/label/section/title/data mono 角色，DPI-aware font lifecycle，沿用 4/8/12 spacing 起點；chart typography 保留獨立內容設定。避免為視覺統一強迫所有工作空間同一布局。
3. **先規範 8 類元件**：button、field/combobox、semantic toggle、tabs、Inspector section、status/validation、table、context menu。每類包含 default/hover/pressed/focus/disabled/error，以及鍵盤、tooltip、縮放與在地化規則。
4. **資訊架構契約**：全域文件／工作空間導航；工作空間 toolbar；selection/context Inspector；清楚的 draft/dirty/applied 狀態。Dataset Active、binding、選取分開命名；Dashboard 卡片設定與全域設定分層。
5. **Icon 契約**：先盤點現有 icon/glyph 用法，規範尺寸、stroke、baseline、語意名稱、accessible label；功能不明確的 icon 保留文字。不為 icon library 引入新依賴。
6. **Motion 契約**：沿用 presets，補產品層 preference 設計與靜態替代；motion 不延遲語意操作完成、不靠動畫傳遞唯一狀態。是否新增設定入口留待後續授權。
7. **驗收保護資料語意**：missing/nonfinite、類別／ordinal、統計 p 值與有效位數、truncation、單位與錯誤不可因美化而被隱藏。保留既有 presentation formatter 與 canonical state。

## 7. 後續改造優先順序

| 階段 | 產出與範圍 | 完成條件 |
|---|---|---|
| P0 補齊視覺基線 | 用已確認對應 source 的可執行檔擷取各 workspace/default/empty/error/selection 狀態；建立實機版本與尺寸紀錄 | 每項證據可追到 build；Main、Dashboard、Workflow、Dataset、Mind Map 與 Host 驗收缺口有清單 |
| P1 Design System v0 | token adoption、type/density、controls states、語言／鍵盤／DPI、motion 契約；先指定少量代表畫面 | 可比較規格與驗收案例；不改資料或執行權威 |
| P1 第一批改造提案 | Main Inspector + Dataset dialogs 作共用元件驗證，優先文字／focus／狀態／縮放；同步量測 frame pacing | 小範圍 PR、對應現有 tests + runtime 截圖；無統計/Apply 回歸 |
| P2 全域整合 | Shell 導航與狀態、Dashboard context、Workflow tabs/Inspector、Mind Map 元件對齊 | 跨工作空間流程一致，仍保留各自任務效率；需要的功能變更另行界定 |
| P3 品質收斂 | 長資料／高節點數、低／高 DPI、背景／idle、鍵盤／accessibility、Host parity | 基準量測無回歸；所有必要 runtime acceptance 完成 |

不預先承諾新 Settings center、inline table editing、新 renderer 或新 UI framework；這些若需要，應由後續設計證據與明確範圍決定。

## 8. GUI 截圖與驗證狀態

- 已使用本機 Computer Use 列出視窗；當時沒有 Basic_S 視窗。
- 找到既有 `build_pr120/RelWithDebInfo/BasicS.exe`（檔案時間顯示 2026-11-29），對它發出一次啟動請求，工具回報 `computer-use request timed out: launch_app`；隨後重新列窗仍無 Basic_S。
- **未取得截圖**。這不證明產品必然 crash，也不證明執行檔對應目前 dirty source。未嘗試重建、部署、安裝或載入使用者資料；AviUtl2 也未啟動。
- 未跑 build/CTest（本次無程式修改）；既有 PR116 的 96/96 是歷史報告，不是本次測試結果。跨 DPI、screen reader、實際流暢度、所有 dialogs/menu 視覺均待驗。
- 僅使用本機工具，未呼叫 Figma/MagicPath/其他外部服務，未上傳原始碼或資料、未執行額外付費操作。

## 9. 原始碼證據索引

以下連結均相對 repository；查核以目前檔案為準。

- [Shell / Main / Dashboard / menu / timers / profiler](../src/Standalone/BasicSMain.cpp)
- [共用 palette、DesignTokens、metrics、toggle](../include/Workflow/WorkflowWorkspaceUI.h)
- [Standalone Inspector / Mind Map layout 與 dark-control policy](../include/Standalone/StandaloneWorkspaceUI.h)
- [Win32 layout transactions](../include/Workflow/WorkflowWin32Layout.h)
- [Dataset Manager](../src/Standalone/StandaloneDatasetManagerDialog.cpp) · [Table Editor](../src/Standalone/StandaloneDatasetTableEditorDialog.cpp) · [Import](../src/Standalone/StandaloneImportDialog.cpp) · [Inference](../src/Standalone/StandaloneInferenceDialog.cpp)
- [Transformation](../src/Standalone/StandaloneTransformationDialog.cpp) · [Presentation pages](../include/Standalone/StandalonePresentationLayout.h)
- [Workflow window](../src/UIPlugin/WorkflowWindow.cpp) · [Inspector presentation](../include/Workflow/WorkflowInspectorPresentation.h) · [Legacy/Host UI](../src/UIPlugin/WindowClient.cpp)
- [Mind Map window/menu/motion/rendering](../src/Standalone/MindMapWindow.cpp) · [UIMotion](../include/Standalone/UIMotion.h)
- [Preview wake policy](../include/Application/AnimationFrameExport.h) · [Frame profiler](../include/Application/EditorApplicationServices.h) · [Preferences](../include/Application/ApplicationPreferences.h)
- [UI strings](../include/UIStrings.h) · [Localization](../src/UIPlugin/Localization.cpp)
- [PR116 歷史驗收報告](PR116_MAIN_EDITOR_RELIABILITY_REPORT.md) · [架構筆記](../PROJECT_ARCHITECTURE_AND_DEBUG_NOTES.md)
