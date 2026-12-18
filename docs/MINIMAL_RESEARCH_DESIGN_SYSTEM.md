# Basic_S — Minimal Research Design System v0.2

2026-12-02 · Phase B.2 · **Minimal Research 方向已確認；本輪完善原型待確認，未進入 Phase C**

承接 [Phase A audit](UI_UX_PHASE_A_AUDIT.md)。本規格中的色彩、尺寸及互動是設計提案，不是目前產品已具備的能力。沿用既有 Win32／Core 架構；不變更統計引擎、Dataset authority、持久化或工作空間業務功能。

## 1. 審閱入口與證據狀態

直接以現代瀏覽器開啟 [互動原型 index.html](design/minimal-research/index.html)，不需要伺服器、套件安裝、網路資產或訂閱。HTML/CSS/JS 放在同一目錄；資料只存在頁面記憶體，重整即重置。

- 五個工作空間：Main Editor、Dataset、Dashboard、Workflow、Mind Map；另有 Shell 結構說明與共用元件審閱頁。頂部可切換 Light/Dark、Comfortable/Compact、Normal/Reduced/Disabled motion。
- **審閱工具只位於外層頂列**；左側改為產品內工作空間導航，文件列與狀態列固定，內容區捲動。Components 與 Shell 說明不列為正式工作空間。
- Main 可改標題、line/scatter 呈現、格線／觀測點、線寬，模擬 Draft→Apply／還原。其他 Inspector 類別保留名稱與範圍說明，尚未完整展開；不代表移除其功能。
- Dataset 可用上下鍵選列、Enter／按鈕編輯，驗證有限值與 Missing、取消／Escape 不提交、套用僅更新合成資料。新增兩個合成資料集、欄位 Inspector、Auto／原始／Scientific 顯示與匯入／匯出入口佔位。主圖與資料表是**獨立視覺示例**，未做數學／資料同步。
- Components 展示完整狀態、sliding tab indicator、fields、menu、可中斷面板與 dialog。Dashboard／Workflow／Mind Map 新增代表性布局與選取回饋，不實作其完整運算、canvas engine 或存檔功能。Settings 仍只有延伸規則。

**B1 GUI baseline**：本輪只重新列出本機視窗，仍無 Basic_S。沿用 Phase A 一次既有執行檔啟動逾時的證據，不重複啟動、不除錯、不重建。Main、Dashboard、Dataset、Workflow、Mind Map、Settings／dialogs、AviUtl2 截圖均未取得；本原型不是 baseline screenshot。

**Figma**：唯讀 `whoami` 回報 OAuth UNAUTHORIZED。未建立檔案、未執行生成、未新增訂閱。依使用者授權改用本機 HTML/CSS/SVG。

**原型檢查限制**：Phase B 的 Chrome 操作曾被使用者輸入保護阻擋；B.2 重新確認 DOM 存取 host 仍不可用，Chrome 原生視窗最小化，工具無法擷取。B.2 已作 JavaScript 語法、實際函式的隔離行為測試及靜態引用檢查，尚未宣稱瀏覽器整頁互動、視覺 render、screen reader 或跨 DPI 實機驗收通過。詳見 [驗證紀錄](design/minimal-research/VALIDATION.md)。

## 2. 視覺原則

以帶灰紫色溫的中性色作背景，以小面積 accent 表示動作與選取。資訊階層主要靠文字、留白與分組，不以厚重框線堆疊每個區塊。背景不使用純黑或純白；數據內容保持清楚。

常用控制項直接可見，進階內容才折疊。保留專業工作所需密度與鍵盤路徑；不能以「極簡」刪除統計選項、hide errors、截斷關鍵值，或把 missing／undefined 變為 0。Chrome 的紫色系不強制覆寫使用者的圖表色盤。

## 3. Semantic Color Tokens

HEX 是 sRGB；原型 CSS 為本輪可執行值。正式實作須經既有色彩轉換 helper，避免將 CSS RGB 直接誤當 Win32 COLORREF 或 canonical `0x00RRGGBB`。

| 語意 / CSS | Light | Dark | 用途／既有映射 |
|---|---|---|---|
| windowBackground / bg | #EEEDF2 | #24232B | 工作區底層 |
| canvasBackground / canvas | #F7F6F9 | #292730 | 內容／預覽承載面，不覆寫圖表本身背景 |
| panelSurface / panel | #F3F2F6 | #302D38 | Inspector、導航、toolbar |
| elevatedSurface / elevated | #FAF9FC | #37333F | Dialog、context menu |
| inputSurface / input | #F8F7FA | #2B2833 | 可編輯輸入區 |
| primaryText / text | #302D39 | #E8E4ED | 正文與資料 |
| secondaryText / secondary | #686372 | #B8B0C3 | 標籤、輔助資訊 |
| disabledText / disabled | #78727F | #A39AAA | 不可操作狀態；另有文字理由 |
| border / separator | #D4D0DC | #48424F | 非互動分隔，不承擔唯一控制項辨識 |
| controlBorder / control-border | #8A8496 | #85798F | 需要可辨識的 input/button 邊界，1 DIP |
| accent | #685780 | #BDABD2 | 主要動作、指示線、選取文字 |
| onAccent / on-accent | #FAF8FF | #292233 | accent 上的文字，不能假設總是白色 |
| hover | #E7E3EE | #40394B | 可操作 hover surface |
| pressed | #D8D1E2 | #50445D | 按下 surface，不位移周圍布局 |
| selected | #E0D8ED | #4B3E5A | 保持選取，搭配指示線／狀態文字 |
| focus | #77608F | #C5AFE0 | 2 DIP 外框，2–3 DIP offset，不只靠色差 |
| error | #A13F50 | #EF9BAA | 錯誤文字／邊界 + 訊息 |
| warning | #805E26 | #D7B778 | 警示 + 文字，不誤當失敗 |
| success | #416954 | #9BC3AB | 成功確認 + 文字 |

設計驗收目標：一般文字 4.5:1、重要互動邊界／focus 3:1；裝飾 separator 不作為必要狀態訊號。這是本專案採用的設計門檻，不宣稱整體 accessibility 認證。實際 token 組合、native popup、hover filter 與 OS forced colors 必須另外驗證。

## 4. Typography、中英文與幾何

字型：英文優先 Segoe UI；繁中 fallback Microsoft JhengHei UI／Microsoft JhengHei，最後系統 sans-serif。不得下載字型。字型不足時使用可用的系統中文字型，不以缺字方塊當驗收通過。數據可用 tabular numerals，純數值／程式碼用 Consolas fallback；中文內容不強制 monospace。

| 角色 | 96-DPI DIP 字級 / 行高 | weight | 規則 |
|---|---|---|---|
| 頁面標題 | 21 / 29 | 600 | B.2 改為桌面標題；避免大面積 hero 佔用編輯面積 |
| 區段標題 | 18 / 26 | 600 | 可掃讀，非每個 label 都加粗 |
| 正文／control | 14 / 22 | 400–500 | 中英同一行不裁切 ascender／descender |
| Data Grid | 13 / 21 | 400 | 數值右對齊、文字左對齊、表頭不改 canonical 名稱 |
| Label／輔助 | 12 / 18 | 400–500 | 永久 label；placeholder 不可作唯一名稱 |
| 非關鍵 metadata | 10–11 / 16 | 400 | 僅審閱標記／次要徽章；重要結果不縮到此級別 |

布局先測量文字，再決定控制項寬度；繁中與英文分別測長標題、長欄名、單位與多行錯誤。避免按字元數估算中文字寬；tooltip 可補全，但不得是取得重要數值的唯一方法。語言選擇的正式實作仍沿用 UIStrings／Localization；原型採中英並列 specimen，未實作完整語系切換。

Spacing：4/8/12/16/24/32 DIP；label→field 4–6、群內 8、群間 16–24。Radius：field/button 6、panel 8–10、dialog 12，資料格不逐格圓角。非互動分隔線 1 DIP；陰影只用於浮層，禁用 glow/glass 作主要階層。

Icons：16／20／24 DIP，線寬 1.5–1.75 DIP、round caps、同一 optical box。原型 SVG 為自行繪製的簡單幾何符號；沒有外部 icon/font 依賴。功能不明的圖示附文字；icon-only 必須有可存取名稱與 tooltip，不能以 emoji 代替統一圖示系統。

## 5. Comfortable / Compact 可行性

| 度量 | Comfortable | Compact |
|---|---:|---:|
| Button/Input/ComboBox 高 | 32 DIP | 28 DIP |
| Data Grid row 高 | 36 DIP | 28 DIP |
| Panel padding | 16 DIP | 12 DIP |
| 群組間距 | 12 DIP | 8 DIP |
| Workspace padding | 18 DIP | 12 DIP |
| Toolbar 高 | 44 DIP | 36 DIP |
| Inspector 寬 | 280 DIP | 250 DIP |
| Navigation row 高 | 36 DIP | 30 DIP |
| 正文／grid 字級 | 14 / 13 DIP | 相同，不縮字 |
| 圖示 | 16–20 DIP | 16 DIP |

**評估：可行，但不是單純全域 scale。** 現有 DesignMetrics、布局模型及 HWND layout transaction 可接密度參數；需要逐類控制項處理 native minimum、popup row height、scroll range、focus ring、hit test。Compact 以滑鼠／鍵盤使用為主，不宣稱滿足觸控需求。最小 hit area 保留 24 DIP；緊湊模式仍不得剪裁字體。B.2 密度延伸至導航、文件列、toolbar、table、Inspector、menu 與 dialog；審閱頂列保持獨立。受內容與 native minimum 約束時高度可增長，不能硬裁至 token 高度。

不在本階段新增 preferences schema。日後若需要記憶密度，另提儲存策略；初期可使用現有會話狀態。Dashboard／Workflow／Mind Map 的 canvas zoom 與 UI density 是不同層級。

## 6. 基礎元件與狀態契約

| 元件 | Default / Hover / Pressed / Selected | Focus / Disabled / Error 與鍵盤 |
|---|---|---|
| Button | Primary=accent/onAccent；secondary=panel/controlBorder；hover/pressed 只換 surface；toggle selected 有持續標示 | Tab focus ring；Space/Enter 啟用一次；disabled 不呼叫；error action 有文字，危險行為遵循既有確認流程 |
| Input | inputSurface、永久 label、1 DIP controlBorder；hover 不移動文字；selected text 保留 OS 行為 | focus 外框與 error 邊界可同時存在；錯誤保留輸入，訊息關聯 field；readonly 可選取複製，disabled 不可編輯 |
| ComboBox | closed row 和 popup height 分開；選中項保留文字；hover/pressed 使用對應 token | Alt+Down／方向鍵／Enter／Escape 遵循原生語意；popup 可捲動，不能縮成一列 |
| Slider | 4 DIP track、accent filled track、12–16 DIP thumb、至少 24 DIP hit area；數值持續可見 | Left/Right 小步、PageUp/Down 大步、Home/End；單位與步幅由既有業務定義；disabled 不拖曳；非法範圍顯示錯誤 |
| Toggle/checkbox | 選中有 check/形狀而非只變色；native 或 owner-draw 都消費 typed value | Space 啟用，mixed 狀態明示；disabled 說明原因；不以 HWND paint state 當 canonical |
| Tabs | selected 有 2 DIP underline／背景；hover 不等於切換 | 同群 roving focus，Left/Right/Home/End；focus 與 selected 可區分；內容名稱正確關聯 |

狀態優先：Disabled 阻止動作；Focus 獨立疊加；Error 保留明確訊息；Selected 持續存在；Pressed 是短暫輸入回饋。不能用 hover 覆蓋 error 或 selected 的唯一標記。顯示 loading 時保留名稱，避免按鈕寬度變動；長操作可取消性沿用既有能力，不捏造新功能。

## 7. 複合元件與工作空間延伸

| 元件／工作空間 | 規格 |
|---|---|
| Toolbar | 主要任務直接可見；次要群組可 overflow，常用命令不能只剩右鍵；有清楚的目前作用範圍 |
| Inspector | 固定 header／status／Apply footer；內容獨立捲動；保持分頁 scroll state；選取與 upstream owner 不混淆；錯誤先定位到 field |
| Data Grid | B.2 原型已有 sticky header 與局部捲動。重要欄可橫向捲動，不裁掉值；row selection 有 accent marker；missing、undefined、infinity、invalid 保留 typed label；不要自動加不受支援的排序／過濾 |
| Dialog | 單一清楚標題與操作目標；小型 editor 480 DIP 起，依內容調整；取消在左、主要確認在右；focus containment、Escape 取消、關閉返回觸發者；錯誤不關窗 |
| Context menu | 與 toolbar 同一命令語意；可由按鈕／鍵盤開啟；方向鍵、Escape、focus restore；disabled 命令原因可取得；不隱藏所有核心操作 |
| Shell | 文件／workspace／local editor 三層；保留 Project/Edit 的現有命令與快捷鍵；原型入口卡片只作布局提案 |
| Main | preview 與 Inspector 有穩定比例；draft/applied 可見；Data/Chart/Analysis/Animation/Presentation 不刪減，後續逐頁對映 |
| Dashboard | card selection 與全域設定分層；timeline 是局部面板，不占用 shell 全域導航；沿用 card/store authority |
| Workflow | Node Library、canvas、tabs、Inspector 共用 tokens；typed port、錯誤與 Output Apply 保留；presentation selected ≠ runtime succeeded |
| Mind Map | 重用 icon/button/menu 狀態與 motion 詞彙；保留 canvas geometry、dirty patches、selection scope 與局部 scheduler |
| Settings | 語言、theme、density、motion 的層級規劃可共用，但不在本輪新增正式 Settings workspace 或儲存格式；chart theme 與 application theme 分開 |

## 8. DPI、鍵盤、可存取性

所有尺寸是 DIP；正式 Win32 用現有 Scale/MulDiv helpers，在 `WM_DPICHANGED` 更新 font、測量與 layout snapshot。不可同時 scale 字體與已縮放矩形而造成 double scaling。至少以 100/125/150/200% 與跨螢幕、英文／繁中、短視窗測驗；Preview 圖表縮放不等於 UI 字體縮放。

邏輯順序：導航→workspace toolbar→內容→Inspector→提交。不能把整個 canvas 每個可見元素都塞入 Tab chain；採現有選取模型並提供可存取名稱／role／state。保留原有 Ctrl+S 等快捷鍵，避免新增與文字編輯衝突的全域鍵。

Focus 不被 footer/scroll 裁切，不能只有低對比填色；操作結果使用可讀狀態訊息，錯誤不是只閃紅。正式 owner-draw 元件須確認 UI Automation 支援，原型 HTML 的 ARIA 不代表 Win32 已完成。尊重系統高對比與 reduced motion；應提供無動畫／無顏色依賴的等價操作。

## 9. Motion Design

| 類型 | Normal | easing / 用途 | Reduced / Disabled |
|---|---:|---|---|
| Feedback | 140ms | EaseOut；hover、按鈕、狀態色 | Reduced≤80ms 淡化；Disabled 0 |
| Selection | 200ms | EaseInOut；scope／tab indicator | 不做位移，直接選取；可選≤80ms 淡化 |
| Section | 260ms | EaseInOut；section 展收 | 高度立即更新；焦點仍可預測 |
| Panel | 300ms | EaseInOut；Inspector 展收 | 幾何立即更新，最多80ms淡化 |
| Layout | 340ms | EaseInOut；既有布局變更的 presentation | 直接到終點；不播放路徑／縮放 |

沿用現有 UIMotion durations 與 `Value::Retarget`，Normal 不新增 spring/bounce。原生定義：EaseOut=1−(1−t)^3；EaseInOut=t<0.5 時 4t³，否則 1−(−2t+2)³/2。原型 CSS cubic-bezier 僅為視覺近似，不宣稱等同數值曲線。

任何重複操作都從目前 presentation 值 retarget，不排隊、不先跳回起點。語意狀態立即更新，動畫不得延遲資料提交、阻擋輸入或隱藏錯誤。關閉／切換頁面須取消無用動畫；idle 無持續 timer。

**相容性差異必須明示**：目前 UIMotion 的 Reduced 只有 0.35 duration scale；本提案額外要求消除幾何位移，因此需要未來呼叫端選擇靜態結果，不能假設現有列舉已滿足新規格。系統 reduced motion 優先於 Normal；Disabled 關閉所有非必要 transition。

Prototype 的 panel 以 CSS grid row transition 示範連續反向；theme/density 切換直接更新，不對整個應用畫面做縮放。圖表動畫／Host Progress／Preview clock 與 UI chrome motion 完全分離。

使用 FramePerformanceProfiler 比較相同資料／視窗的 idle CPU、request/paint coalescing、p95/worst frame interval、input-to-visible；只在量測指出瓶頸後優化。timer 8/15/16ms 不是實際 FPS 承諾；不在設計階段更換 renderer。

## 10. 與既有基礎設施對應

| 現有來源 | 設計對映 | 未來最小變更／保護 |
|---|---|---|
| `WorkflowWorkspaceUI.h` DesignTokens / Metrics | 本規格 colors、spacing、states | 補 controlBorder/onAccent 等必要語意，逐個 consumer 採用；不整批替換所有 RGB |
| `WorkflowWin32Layout.h` | density、DPI、ComboBox geometry | 沿用 transaction/fallback；改參數與測量，不建第二套 layout engine |
| `StandaloneWorkspaceUI.h` / InspectorLayoutState | header/content/status/footer | 保留 clipping、scroll 與角色邊界 |
| DatasetInspection / typed formatter | Grid、status、特殊值 | 只改呈現；不轉換 canonical payload、類別 ID、單位與數值精度 |
| UIStrings / Localization | label/error/tooltip | 逐步移入字串資源；不要把原型並列文案直接硬編碼進產品 |
| UIMotion | durations/easing/retarget | 先採用 Normal，再補 Reduced 呼叫策略；保留局部 timer |
| FramePerformanceProfiler | 動態品質驗收 | 重用 existing phase samples；不新增常駐 profiler service |
| DatasetRegistry / Workflow store / EditorState | Selected/Active/Bound/Draft/Applied | UI 只呈現各自責任；保持 optimistic revision、atomic Apply、fail closed |

## 11. 後續正式實作順序與批准界線

1. **本輪停點**：使用者審閱 B.2 五個代表性工作空間、共用 Shell／元件、兩主題與密度、字體與 motion。未確認前不進入 Phase C。
2. **補基線**：取得對應 source 的可運行 build 與各 workspace 截圖，逐個記錄尺寸/DPI/狀態；不以此原型冒充前後對照。
3. **Tokens + 共用元件**：一個小 PR 對齊 palette/type/focus/基本 control；保留 existing runtime semantics，驗證兩主題。
4. **Main Inspector + Dataset dialogs**：先試行內容、密度、鍵盤、錯誤與 Apply；跑既有 UI/layout/data regression，再做 runtime acceptance。
5. **Shell + Dashboard + Workflow**：只映射現有導航／選取與布局；大幅 IA 變更另行確認，維持 Output 與 Host 邊界。
6. **Mind Map / 其餘 dialogs + motion**：收斂視覺元件，不複製平行 UI framework；量測後決定必要 rendering 改善。

每步保留所有現有功能清單與快捷鍵對照；不能把 prototype 未展示的控制項當作可刪項。未來 acceptance 需包含 typed state、統計顯示、兩語言、兩主題、兩密度、DPI、鍵盤及 affected frontend runtime。

## 12. 參考與原創界線

僅查看公開頁面的元件／動態分類，用來核對狀態與 motion 詞彙，沒有下載程式、安裝 skills、複製素材或宣稱已觀看所有動態示例：

- [Lucian UX/UI Prompt](https://lucianlabs.dev/uxui-prompt/)：參考 field states、tabs、menus、dark/light 類型的覆蓋面。
- [Motion Reference](https://motion-reference.takayustudio.jp/)：參考以 duration/easing/reduced-motion 描述動態的方式。

實際色票、布局、SVG、程式與本文為本次建立。外部讀取只送出上述公開 URL，沒有傳送 Basic_S 原始碼或資料；無額外付費操作。

## 13. B.2 集中完善與正式實作交接

本輪只沿用本機 HTML/CSS/JS/SVG，未使用外部服務、安裝依賴或更改產品程式。前節外部參考是 Phase B 歷史紀錄，B.2 沒有重新研究或呼叫 Figma。

### 桌面布局

審閱列 → 產品文件 header／document strip → 工作空間 toolbar → 內容＋Inspector → 狀態列。移除大型行銷式標題與大面積留白。900px 以下原型採堆疊 fallback 保持可讀；這不是承諾正式桌面支援手機模式。正式最小尺寸及窄視窗策略應以 native control 測量驗收決定。

Dashboard 展示卡片選取、共用資料來源與局部 timeline；Workflow 展示 Library／typed graph／execution Inspector；Mind Map 展示結構、selection scope 與屬性 Inspector。圖形為靜態 SVG／CSS 示意，沒有執行、拖放或自動布局引擎。

### 全域動態覆蓋

| 互動 | Normal | 連續操作／Reduced／Disabled | 未來對映 |
|---|---|---|---|
| Workspace switch | 新內容 200ms、5 DIP 淡入 | 上一頁 animation cancel，立即切語意；Reduced 僅80ms淡化，Disabled 即時 | Selection preset，局部 presentation，不變更 document |
| Sliding Tab Indicator | 200ms 位移／寬度 | CSS 從目前位置反向；Reduced/Disabled 直接到定位 | UIMotion Selection + elapsed-time retarget |
| Inspector | 300ms grid 寬度／opacity | CSS 可反向；收合內容 inert；Reduced 幾何立即、短淡化；Disabled 即時 | Panel preset + 現有 layout transaction |
| Context Menu | 140ms、4 DIP／opacity | 每目標最多一個動畫，重開取消舊關閉 callback；關閉即停止互動 | Feedback preset，浮層 lifecycle 不延長 command |
| Dialog | 開啟200ms／關閉140ms、5 DIP淡化 | 關閉時 inert 防重複提交；focus 歸還；Reduced 只80ms opacity，Disabled 即時 | 局部 Window lifecycle，沿用既有 modal 語意 |
| Section | 260ms 高度＋140ms淡化 | 反向不排隊，收合內容 inert；Reduced 高度即時／80ms淡化 | Section preset，不隱藏核心功能 |
| Hover/Pressed/Selection/Focus | surface 140ms；focus 立即可見 | 不延遲語意、不循環；Reduced≤80ms；Disabled無transition | 共享 semantic state，不以 paint state 為 authority |

WAAPI helper 是**原型限定**，不新增正式動畫 framework。它讀取目前 computed presentation、取消前次動畫與 callback，再導向新目標；沒有 requestAnimationFrame 永久迴圈或 frame timer。CSS 負責布局反向。系統 Reduced 優先，Disabled 最優先；任何模式切換均 settle 正在進行的 WAAPI 動畫，保留完成 callback 的必要清理。

正式實作先重用 UIMotion 的 Value/Retarget、既有局部 timer 與 Frame Profiler；依工作空間記錄 active/idle、p95/worst、request-to-paint 合併與 input latency，不以 CSS 視覺效果推定 Win32 性能。

### 六項修正

| 問題 | B.2 變更 | 驗證層級 |
|---|---|---|
| Missing selector | 新增 `td.missing`，匹配 renderer 寫在 td 本身的 class | 靜態 CSS／DOM class 對應；畫面待驗 |
| Draft 比較 | normalized numeric width + state equality；改回 applied 值即恢復 Applied，無變更 Apply disabled | 隔離執行實際 renderChart 函式通過 |
| Scatter marker | Scatter 強制顯示 points，停用 line-only controls；回 Line 恢復原顯示偏好 | 隔離函式測試通過 |
| 固定小數 | 移除 toFixed(2)；Auto 6 significant digits、Raw、Scientific；tiny nonzero 不顯示為零，原值可查看 | 零／微小／負值／raw precision／Missing 測試通過；不是正式 formatter 替代 |
| Compact 一致性 | 共用密度尺寸涵蓋導航、工具列、欄位、表格、Inspector、menu/dialog | 靜態規格；實際 font/native metrics 待驗 |
| Context Menu motion | open/close transition、取消舊完成 callback、inert 與 focus restore | 共用 transition 反向／取消測試通過；實際選單整合待驗 |

### Future Data Workspace 邊界

下一階段優先資料處理模式。設計預留：左側多資料集列表、中間高密度 grid、右側欄位 Inspector、匯入／匯出入口、Type/Unit/Source/Missing 顯示。選取資料集不要求圖表存在，也不自動建立 binding。原型只有兩組合成資料與記憶體編輯，所有匯入／匯出按鈕只顯示說明；不讀寫檔案，不變更引擎、統計模型或 schema。

Phase C 建議依序：共用 tokens／metrics／states → Main 與 Dataset dialogs → Shell／Dashboard／Workflow／Mind Map 對齊 → motion 與 profiling 驗收。完成統一 UI 後，再另開純資料模式需求與 canonical Dataset／dependency／commit 契約審查；不能將此原型直接轉成另一套完整軟體。
