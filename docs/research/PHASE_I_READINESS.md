# Phase I 啟動條件 · 2026-12-17

**h47Closure · 2026-12-18 · Phase I — READY FOR USER AUTHORIZATION**。僅評估，未啟動。

[核心驗收](PHASE_H_FINAL_ACCEPTANCE.md) 的必要條件具備。47 方法原生樣本、完整回歸、版本失效、列映射與背景取消提供統計與交易基線。[RC47b](../validation/RC47.md) 驗證資源搬移與相容性，保留舊媒體人工項目。[量測](H47_RESOURCE_STUDY.md) 記載大型結果邊界及長測限制。文件與套件有可重現入口。下方共用架構、技術比較及 IP 登錄是前置研究，沒有選定後端或授權。既有 QR、PCA、SVD、Float64 參數為數值權威，Eigen 僅按 [OSS-EIGEN](OPEN_SOURCE_REGISTER.md) 比較同值誤差、峰值記憶體與建置成本。下階段若獲授權，先小規模對照既有 2D 與候選 Win32 路徑，不引入未審查的演算法。專利與發布清單仍獨立管制。以下保留先前狀態及前置設計。

歷史狀態 HOLD，僅做前置評估。第一項為 3D Scientific Visualization Infrastructure。沒有 H.10，不改動現行 Win32、2D 或專案格式。須由使用者另行確認。

|條件|目前證據|啟動前核對|
|---|---|---|
|H.Final|CONDITIONAL，見 [驗收表](PHASE_H_FINAL_ACCEPTANCE.md)|重核大快照上限、標記、版本與長時穩定|
|呈現邊界|已有 Win32 子視窗、共用調色、畫布、GDI DIB 匯出與 Dashboard 頁面快取|保留 FrameProcessor → Chart 封裝與原生標籤，將圖元準備與視窗生命週期分離|
|幾何契約|PLANNED|輸入含 dataset ID、revision、分析 ID、變數、單位、樣本、原始列 ID、座標原點、尺度及缺失遮罩。索引檢查範圍與乘法溢位。世界座標為 Float64，局部座標供顯示。反查回正式值|
|PCA|有 T、V、原列及排除數|PC1–3 需三個有效維度。載荷、樣本不可共用未標示尺度|
|K-means|原列可對應群號與中心|在同一版前處理上投影中心，顯示採樣不改指派及 WCSS|
|Math Pad|公式與參數是正式來源|保留公式版本與定義域，不跨間斷點建面片。取消後不發布|
|IP|[R3D-001～008 與 P1～P4](PATENT_REVIEW_REGISTER.md) 均沿用原紀錄|REVIEW REQUIRED。既有國別、家族、延續案、權利要求及有效性仍待確認。未執行新法律狀態查核，不能作為 FTO|
|授權|[候選專案登錄](OPEN_SOURCE_REGISTER.md)|具體版本的 LICENSE、NOTICE、第三方相依、資產及專利條款逐項核對。沒有導入許可|

## 後端比較計畫

* D3D11 候選。先量 Win32 swap chain、動態緩衝重用、裝置遺失恢復、貼圖讀回及文字合成。依 [Microsoft 動態資源說明](https://learn.microsoft.com/en-us/windows/win32/direct3d11/how-to--use-dynamic-resources) 驗證寫入與 GPU 讀取區段相容。
* OpenGL 候選。測 WGL context、內顯版本、跨視窗共享及 fence 等待。Khronos 串流頁本輪存取失敗，規格待核。
* VTK 候選。量視窗接合、相機共用、渲染執行緒、打包成本與外部模組。參考 [ParaView 座標 shift/scale](https://docs.paraview.org/en/latest/UsersGuide/displayingData.html) 評估大座標誤差，不代表已採用。
* 現有 2D 路徑提供文字、DPI、離線 PNG 與互動延遲對照。尚無後端評分或選型結論。

CPU 背景只準備不可變幾何，交付前核對修訂、取消、裝置代次。GPU 所有者管理上傳、繪製、完成訊號及延後回收。相機移動只更新矩陣及可見集合，隱藏頁取消未開始工作。依裝置可用預算設定全頁面共用上限，先撤出不可見快取，超額明示降階或拒絕。LOD 保留極值與來源，不回寫分析。特殊光柵、虛擬化與重投影暫緩。

## 可重現量測計畫 · NOT STARTED

種子 17，固定視角序列與視口 1280×720、1920×1080。1 萬、10 萬、100 萬點雲，規則曲面 128²、512²、1024²，1/4/12 視景，固定資料、改相機、更新單一資料來源、取消及重新建立裝置。記錄作業系統、驅動、GPU、RAM、DPI、電源及背景負荷。冷啟動分開，每案預熱 5 秒後量 3 × 60 秒，另跑 30 分鐘切頁。原始序列保存 CPU/GPU frame、上傳時間與 bytes、Present/輸入延遲、draw calls、RAM/VRAM、GDI/Handles、取消與回收。P50/P95/P99 加樣本數與最大值。雙精度基準比對投影、選取、PNG 與來源不變。60 Hz 僅是目標。

### hExplorer47 · 2026-12-17

H.Final 的 [47 方法矩陣](H_FINAL_METHOD_MATRIX.md) 已有每入口原生執行及匯出證據，尚缺完整語意、跨版本、互動及環境覆蓋。正式分析資料與顯示樣本保持分離。Phase I 首項仍為 3D Scientific Visualization Infrastructure，無 H.10。R3D-001～008、專利家族、第三方授權及候選後端沿用原評估，未補做法律確認或採用。啟動與對外發布分別維持 HOLD，未導入 3D。

### hConsolidate47 · 2026-12-18

HOLD。已補充 [Win32 與計算邊界健檢](../development/CODEBASE_HEALTH.md)、[白皮書](WHITE_PAPER.md)、[驗收紀錄](../validation/CONSOLIDATION.md)。本次未更改正式數值方法、二進位專案格式或三維選型。來源追溯及呈現版本隔離可作先決條件之一，未驗證 GPU 與多場景硬體預算。專利、外部資產及重散布審查尚未完成。仍需使用者另行授權啟動。
## h47Portable · 2026-12-18 · 僅評估

- 啟動阻塞：仍待使用者確認及界定後端、裝置失效回復、資源上限和可用技術範圍。未審技術不能進入正式實作。沿用 [R3D 與專利狀態](PATENT_REVIEW_REGISTER.md)，無授權推定。
- 可並行：現有 Registry 的 Dataset ID、Revision、分析規格、有效列 ID、不可變結果及取消檢查可重用。科學層保留 Float64，映射層將 PCA 分數、群集成員或函數參數連回原始樣本。幾何層另存原點與尺度，視口或相機更新只改投影。選取與 ICIA 以反向座標及來源識別核對正式值，近似顯示須在 PNG 留下說明。禁止用畫面樣本回算。
- 尚無三維實證：二維 HWND、GDI 位圖與二維命中不可直接當 GPU 資源。背景生成須帶修訂、映射及裝置世代，完成前再驗版本。可見優先，超預算回收不可見資源，失去裝置時丟棄舊世代呈現資源並可由授權資料重建。正式值和歷史不跟著釋放。候選後端沿用上表，不指定勝方。
- 長期：千節點 60 Hz、更多場景和極端視口。公開發布前另需完成[發布清單](../development/RELEASE_CHECKLIST.md)。H.10 不設立。
## h47Closure · 2026-12-18 技術比較與量測設計

僅前置評估，沒有引入函式庫、移植程式碼或指定後端。下列成本、選擇與上限是待驗證的工程判斷。既有 Win32 2D 維持文字、統計表與 PNG 比對基線。

|候選及查閱範圍|可驗證的用途|主要代價與淘汰測試|
|---|---|---|
|[D3D11 動態資源](https://learn.microsoft.com/en-us/windows/win32/direct3d11/how-to--use-dynamic-resources)|Windows 首輪候選，靜態頂點與逐幀常數分開，輪替動態緩衝。DISCARD 全段更新，NO_OVERWRITE 不碰未消費區間|需自管 HLSL、裝置重建與讀回。驗證內顯阻塞、縮放後文字及離線匯出|
|[Windows OpenGL context](https://learn.microsoft.com/en-us/windows/win32/opengl/rendering-contexts)|比較 GLSL、VBO、FBO。每個 context 同時僅一執行緒 current|測試驅動版本、跨視窗共享、DPI 與讀回。Khronos 串流 wiki 未取得，未引用其細節|
|[Vulkan 同步](https://docs.vulkan.org/guide/latest/synchronization.html)|若大量場景確有 CPU 提交瓶頸再比較明確同步|須維護屏障、配置、佇列與失效處理。先驗證同步層無誤及收益足以抵銷維護成本|
|[VTK](https://docs.vtk.org/en/latest/about.html) 與 [ParaView](https://docs.paraview.org/en/latest/UsersGuide/displayingData.html)|以既有科學視圖驗證曲面、色標、相機、座標精度與互動簡化|先計模組閉包、授權、封裝尺寸與 HWND 事件整合成本，ParaView 作工作流比較|
|[meshoptimizer](https://github.com/zeux/meshoptimizer)、[Potree](https://github.com/potree/potree)|前者評估靜態網格索引順序，後者參考大型點雲分層可見性|不直接嵌入瀏覽器或複製專用演算法。先查專利、版本及素材|

### 2D、3D 共用邊界

- 唯讀結果以文件世代、Dataset ID、Revision、分析 ID、變數與樣本映射識別。PCA 軸保留成分順序與解釋率，群集保留原始列 ID 及指派，Math Pad 保留公式、參數、定義域與不連續邊界。正式 Float64 不回寫。每個渲染點攜來源索引或明確的聚合成員範圍，ICIA 回到原值確認。離群、極值、奇異點需保留並標示近似。
- CPU 背景產生局部原點、比例及相對座標，取消後丟棄過期工作。靜態幾何按版本快取。相機移動只更新矩陣與視錐，可見子集變化才上傳差異。時間軸只更新變動屬性。共用色階、標籤避讓、拾取語意及匯出標記。GPU 只由渲染擁有者建立，完成訊號後才能回收。裝置遺失重建可見頁，隱藏頁先淘汰。
- 小資料直接批次繪製。規則分區點雲比較八叉樹，稀疏近鄰比較 KD 樹，三角面候選拾取比較 BVH。以建樹及更新成本、查詢延遲與卸載量決定，不同時建立三份。內顯先以可用預算一小部分試跑，動態查詢不足則縮小分塊、限制預載、優先可見圖卡並保留 2D 路徑。不得自動縮小正式樣本。
- 固定 seed 4701，合成 1k／10k／100k／1M 散點、同級向量場、32²～1024² 曲面、索引網格及動態更新。1／4／12 場景，1080p、150% DPI、整合與獨立 GPU 分報。腳本重播旋轉、點選、框選、極端縮放、頁面切換、時間軸、PNG 及裝置復原。冷載入獨立記錄，暖機 120 幀後每組 3 × 600 幀，另做一小時循環。記錄硬體驅動、CPU/GPU timestamp（排除 disjoint）、上傳、draw calls、Present 與輸入可見延遲、RAM/VRAM、P50/95/99、超過 16.67 ms 比例、錯選率與讀回誤差。缺儀器留空。60 Hz 是目標。未執行。
