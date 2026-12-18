# Phase H.Final 驗收與續作 · hConsolidate47 · 2026-12-18

## h47Closure · RC47b · 2026-12-18

**Phase H Core Closure — PASS**，適用此候選的核心契約。對外散布仍 HOLD，Phase I 待使用者授權。下方 h47Portable 及更早內容作歷史紀錄。沒有新增方法、H.10 或 3D 實作。

|門檻|本次判定與證據|邊界|
|---|---|---|
|統計核心|PASS · [47 方法逐列](H_FINAL_METHOD_MATRIX.md) 與 [三份獨立數值核對](../validation/RC47.md)|無本輪已知重大數值錯誤。歷史驗證與新實測分開|
|資料完整性、Fixed／Live|PASS · [D1](../validation/rc47/final/hchxStep.txt)、[過期](../validation/rc47/final/hchxStepLive.txt)|穩定列 5、階梯、版本隔離；未將畫面採樣作分析|
|Save／Open、Undo／Redo|PASS · [舊檔](../validation/rc47/final/hchcReopen.txt)、[圖卡](../validation/rc47/final/hchcBoardTree.txt)、[圖片歷史](../validation/rc47/final/verifyB.txt)|舊混合媒體仍需抽驗|
|背景分析|PASS · [取消](../validation/rc47/final/hchxStepLive.txt) 與 DataTaskExecutorTests、StatisticalEngineTests|長時間反覆取消列為擴充測試|
|外部參照|PASS · 重定位、絕對／相對、遺失、無法解碼、只讀副本、取消及重開|未自動重綁來源。網路與多資源逐筆選擇待驗|
|長路徑與字元|PASS 限已測中文與空格路徑、非原目錄|不宣稱任意長度的 Win32 路徑通過|
|記憶體與生命週期|PASS 限無已知重大資源問題 · [配對、跨小時與對照](H47_RESOURCE_STUDY.md)|跨小時為 RC47。RC47b 變更圖像快取，長時媒體循環未驗|
|完整回歸|PASS · [Release](../validation/rc47/final/testRelease.txt) 及 [Debug](../validation/rc47/final/testDebug.txt) 各 105/105|相同 732 筆輸入，不代表 210 個不同測試|
|文件、可攜候選|PASS 限本機 · [指南](../user/README.md)、[套件](../validation/rc47/final/SHA256SUMS.txt)、[案例](../validation/rc47/final/examplesB.csv)|不同 Windows、實體鍵鼠及 DPI 見[人工清單](../validation/MANUAL_ACCEPTANCE.md)|

### 必要後續與重開條件

|分類／嚴重度|影響、觸發及證據|修正與驗收|資料與階段|
|---|---|---|---|
|BLOCKING／P0 監測|若 D1 兩版本交叉、遺失參照覆寫、非有限值被接受或資源持續失控|凍結候選並按上表重播，修正後重跑受影響測試與完整回歸|可損及資料或數值，立即重開核心，現無已證實未解項|
|PARALLEL／P1|Dashboard revision、混合切換、縮放延遲及大結果暫存成本見資源研究|拆 Layout 子階段、檢查失效範圍，重測同序列至少 30 次|互動，無觀察到版本污染，與後續研究並行|
|PARALLEL／P1|多張超大背景、同路徑同大小同時間替換、斷線共享磁碟及媒體長測|追蹤每圖解碼預算及快取回收，以不同圖片批次重連、取消、重開和比對|可能延遲或顯示舊圖，不更改資料權責。破壞結果即升 P0|
|LONG-TERM／P2|千節點縮放未達 60 Hz，完整翻譯及個別模式深度不足|分離幾何、文字與端點成本，增加不同語言可讀性驗收|視覺可讀性；誤導結論即升 P0|
|MANUAL PENDING／P1|M01–M11 及異機、舊版媒體、長時取消與跨螢幕|按人工清單保留實際檔案和截圖，資料操作使用副本|未知輸入風險，散布前驗|
|RELEASE GATE／P0|授權、第三方素材、私人資訊、歷史、乾淨機與測試資料|按[發布清單](../development/RELEASE_CHECKLIST.md)逐件核可，禁止自動公開|對外散布 HOLD，不阻擋前置研究|

### 先前批次


**最新 h47Portable** · [驗收總表及續作](../validation/RESTRUCTURE.md) · [資源實驗](H47_RESOURCE_STUDY.md)。H.Final CONDITIONAL，Phase I 及對外發布 HOLD。以下保留歷史批次。

**Phase H CONDITIONAL，正式發行和 Phase I HOLD。** 最新執行檔為 build/verified-h47/Release/BasicS.exe。[本輪驗收、數值及資源](../validation/CONSOLIDATION.md) 優先於下列舊版執行檔、測試時間與續作點。[逐法矩陣](H_FINAL_METHOD_MATRIX.md) 保留既有 47 方法原生證據。

|領域|本輪判斷|證據範圍|
|---|---|---|
|H.3–H.8|回歸 PASS，全面操作 CONDITIONAL|新目錄 Debug、Release 各 105/105，既有數學方法未變更。沒有重跑所有外部數值工具與桌面設定。|
|H.9|指定分群案例 PASS|四種連結、24 列、三份檔案 NumPy 交叉驗證、歷史與圖卡另存、ICIA 兩筆命中、Visualization PNG。未推廣至所有大型資料。|
|結果生命週期|指定情境 PASS|舊工作延後完成，取消與來源過期、分群歷史復原、Fixed 及 Live 實際重開。GUI 保留單工作限制，未宣稱已實機並發壓測。|
|效能與相容|CONDITIONAL|以本輪報告為準。大型結果長時間循環、多螢幕 DPI、IME、實體鍵盤仍 MANUAL PENDING。|
|發行|HOLD|[清單](../development/RELEASE_CHECKLIST.md) 仍有授權、私密資訊、乾淨機器及封裝阻塞。|

## 歷史基準 · hExplorer47Step · 2026-12-17

**Phase H CONDITIONAL，公開發布及 Phase I HOLD**。本節與[最新方法矩陣](H_FINAL_METHOD_MATRIX.md)優先於下方歷史狀態。[完整工作範圍](../development/H_FINAL_SCOPE.md)仍有效。保留 H.3–H.8 技術債與歷史 R survival 28/28，未將該結果計入本次重跑。

## 版本及證據邊界

- 最新 hExplorer47Step 在 hExplorer47 上只增補正式 ChartProbe.inl 的 ECDF 探查及驗收腳本。build_pr120/Release/BasicS.exe SHA256 60E770E232B29F17EF2583F321FBDBBE7675CA6D515BAFEF8992C0E22E48EAAF。[Release 105/105](benchmarks/phase_h/maturity/hxStepTestsRelease.log) 19.15 s，[Debug 105/105](benchmarks/phase_h/maturity/hxStepTestsDebug.log) 32.17 s。原生 [hxStepCheck](benchmarks/phase_h/maturity/hxStepCheck.log) 於本版重開 Fixed r1、r2，ECDF 頁開啟 ICIA。X=4 同值兩筆合併後兩版均得 0.6，X=5 為階梯 0.6，X=9 為 [r1 的 1](benchmarks/phase_h/maturity/hxStepCheck-probe-0.png) 及 [r2 的 0.8](benchmarks/phase_h/maturity/hxStepCheck-probe-1.png)。限定觀察範圍的唯讀檢視，不寫標記或軸設定，樣本外的有限 x 請使用 Statistics 內建 F(x)。其餘方法圖、效能及以下 47 方法矩陣沿用同輪前一增量版，未全數再拍。
- 前一增量版 master 34e0fffe 加上工作樹，非乾淨 checkout。build_pr120/Release/BasicS.exe SHA256 888138494225C120B12CFE9F7D62B8AF98FCAC2331F2CBAA896085CDB92820A2。增量完整建置及 CTest [Release](benchmarks/phase_h/maturity/hxFinalTestsRelease.log) 105/105，17.69 s，[Debug](benchmarks/phase_h/maturity/hxFinalTestsDebug.log) 105/105，30.89 s。新案例置於原統計測試入口，105 是測試入口數。
- 以下檔名相對於 [maturity](benchmarks/phase_h/maturity/)。[匯出與畫面清單](benchmarks/phase_h/maturity/hxExports.csv)每個方法一例，原有 46 加 cluster.tree。驗證 47 個索引、畫面檔存在、真實匯出 PNG 可解碼且非常色及 SHA256。未逐像素核對，未逐視圖驗完所有組合。hxFinal26 補 26，hxFinalStudy、hxFinalTree 與 design-hxCaseA、interaction/design-hxCaseB、design-hxCaseC 等保留完整紀錄。人口 AF 早期 hxTwo 非法缺失政策被拒，後以完整樣本及嚴格政策重測。
- Statistics 結果選單依保存的 table、outputs、provenance 提供適用視圖及雙語判讀。生命表死亡數、人年、迴歸影響值與槓桿、VIF、Cox Martingale／Deviance 等為本次補強項。診斷繪圖可限點，完整表格及模型樣本不做此縮減。圖文摘要不證明因果、臨床意義或模型假設成立。

## 研究案例及保護條件

|測試範圍|判定與可重現觀察|
|---|---|
|D1 Fixed 與 Live|[hxVersionFinal](benchmarks/phase_h/maturity/hxVersionFinal.log) 在前一增量版驗 Fixed。hfD1.csv 將 Row ID 5 的 9 改 19 並 Apply，保留 r1 與 r2，存檔後重開歷史，ECDF 輸入 4 得 3/5、3/5，9 得 5/5、4/5。hxLiveRun 在最終版原生取消保留一筆，重算後 r1 標 Historical result，r2 為目前結果，重開 r2 的 F(9)=0.8。此為 Statistics 內建查詢，未宣稱通用 ICIA 支援 ECDF。晚到任務核心防護有測試，原生競態強制注入待驗。|
|ECDF Live 與正式輸出|[hxLivePng](benchmarks/phase_h/maturity/hxLivePng.log) 最新版取消後維持原紀錄，重新開啟 r1 為歷史，[ICIA 明確拒絕](benchmarks/phase_h/maturity/hxLivePng-stale.png)，r2 命中 0.6、0.6、0.8。早期 hxStepLiveRun 驅動未找到儲存對話框 Edit，改用 WM_CLOSE 關閉警告並確認消失後完整重跑成功。[核對紀錄](benchmarks/phase_h/maturity/hxPolicyCompare.txt) 三張 1122×825 綜合圖，Fixed r1 與 r2 像素不同，r2 Fixed 與 Live 完全一致。這只驗證本案例，未證明所有方法的跨版本輸出。|
|跨版本 ICIA|[hxProbe](benchmarks/phase_h/maturity/hxProbe.log) 使用 hxSurv.csv，生命表基數 100000，Q 首列 0.2 改 0.4。兩次 Fixed 分析，選歷史後 F8 查 X=1，存檔前後均依序命中 80000、60000。僅限離散生命表。|
|D3|hxRoles 在重開前後保留四筆分析。類別 001 與 1 分別 2 與 1 次，缺失 1。識別碼模式只輸出完整性及重複概況，來源仍含原鍵。單值與常數見原生圖，空、序位、Int64 精度防護見 FinalStudyChecks。高基數、罕見值揭露風險與長標籤仍需審查。|
|A／B／C|合成研究，三個 design 紀錄均 reopenBoard,1。B 含 Cox 與查詢。此為同程序重開指定圖卡，尚未逐圖驗證跨程序、撤銷、更新及所有版本組合。|
|多變量案例|hx.csv 前三變數 24 筆，hxFinalTree.bspj 重開四分析。Single、Average 切三群，Complete、Ward 高度 8 各十群。[獨立重算](benchmarks/phase_h/maturity/hxFinalTree.oracle.csv) 184 個合併高度誤差最大約 1.07e−14，四個 PCA 投影 Gram 最大差約 4.27e−13，另驗切群集合及來源。2–512 來源列、2–32 欄，歐氏 Ward，最多 2 MiB 距離空間，合併掃描仍有立方成本。|
|K-means 及 PCA|hxFinalStudy 的 43、44、45 含群集、共變異數與相關 PCA。輪廓係數限 2≤k<n≤1500，單一成員取 0。Elbow 限小型案例並用獨立擬合，不能當作最佳 k 的證明。hxRef 記 NumPy PCA 121+20、分群 17+8。hxPca 1000×5 存檔後三次重開，Visualization PNG 549×504、Dashboard PNG 1200×700 及 ICIA 一命中。大型持久化沿用先前核心證據。|
|階層分群傳遞|hxTransfer 重開 Ward 後在 Visualization 以第 4 份結果的 Cluster 與 X 綁定 24 列，5 欄預覽，輸出 549×504 的一般長條圖。樹狀圖 PNG 由 Statistics 輸出，非在主圖重新計算或重現樹形。|

## 操作量測

[原始摘要](benchmarks/phase_h/maturity/hxPerformance.csv)由 hxEvidence.py 從同目錄各 tag.log 取次序統計量。以下均為 ms。主機與系統負載未固定，不推斷微小差距有統計意義。命令、繪製及 DWM 為同一起點的不同終點，不相加，不等同實體顯示或 FPS。樣本不足不報 P99。

- hxLarge 使用 h9fixtures.py 的 pca100000x32.csv，34470480 bytes。單次不含匯入的表格觀測 2592.17，首次綜合圖至 DWM 32.33。各 30 次暖測 P50/P95，綜合圖 34.70/49.05、ECDF 27.57/41.42、表格 20.93/28.26。峰值工作集 767397888 bytes，累積 CPU 10062.5 ms，末次 GDI 398、Handles 752。舊綜合圖 34.78/47.95，無改善證據。
- hxBoard 三頁冷測首回應中位 9.33、就緒繪製 419.92、DWM 422.47。30 次暖測就緒繪製 8.94/14.94、DWM 15.78/21.55。Revision 2 單次命令 87.98，首回應 105.44（舊單次 104.80，未達 <100），就緒繪製 460.96、DWM 465.51。峰值工作集觀察 598388736 bytes，末次 324 GDI、759 Handles。不得以暖樣本推定失效後延遲。
- hxLife 去除每方向首次後各 40 次，DWM P95 Data → Math Pad 88.13、反向 101.26、Data → Dashboard 165.77、Dashboard → Visualization 126.56、Visualization → Data 120.62。resize 20 次 P95 289.77，sizing 30 次 111.83。1.4 秒 idle CPU 0 ms 僅短觀測。千節點 Mind Map、批量拖曳、實體鍵盤、IME、長時間資源與 100/125/150/200% DPI 及雙語深淺主題矩陣 MANUAL PENDING。

## 重現與中斷點

在專案根目錄使用下方命令，每個原生驅動單獨啟動 Windows PowerShell，獨占測試桌面，使用新標籤保存記錄。若腳本受執行原則限制，先按本機規範確認，勿變更系統設定。合成測試專案及紀錄含本機路徑，未核准公開。

```powershell
$m = (Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$id = 'check' + (Get-Date -Format yyyyMMddHHmmss)
foreach ($job in 'hxVersion','hxStep','hxStepLive','hxLive','hxLifeProbe','hxTree','hxTransfer','hxRoles','hfCross','hfLife') {
    powershell.exe -NoProfile -File "$m/$job.ps1" "$id$job" *> "$m/$id$job.log"
    if ($LASTEXITCODE) { throw $job }
}
python "$m/hxNativeOracle.py" "$($id)hxTree.bspj"
$fixtures = Join-Path $env:TEMP $id
python "$m/h9fixtures.py" $fixtures
powershell.exe -NoProfile -File "$m/hfViews.ps1" "$($id)Large" "$fixtures/pca100000x32.csv" 100000 32
```

hExplorer47Step 下一步從 StatisticsWorkspace.inl 背景完成回呼與正式提交入口強制注入跨版本晚到完成，驗證拒絕後歷史與圖卡不變。再補分群圖卡保存重開、撤銷、原生交互、逐方法剩餘項目與上述性能及人工矩陣。不得用 47 入口及兩組 105 取代完整功能驗收。

---

## 歷史快照，以下狀態僅適用當時版本

# Phase H.Final 驗收與續作 · hFinalViewsVerified · 2026-12-17

**Phase H CONDITIONAL，未結案。公開發布 HOLD。Phase I HOLD。** [原規格](../development/H_FINAL_SCOPE.md)與 [46 個正式入口逐項矩陣](H_FINAL_METHOD_MATRIX.md)共同界定未完成範圍。[Phase I 條件](PHASE_I_READINESS.md)只作評估。[下列原始證據](benchmarks/phase_h/maturity/)含本機路徑，未核准公開。方法索引為本次 GUI 順序，不取代穩定 ID。

## 最終組態

master 34e0fffe35ed47b8995b8ba539f948a54562bbfe 加未提交修改。另一工作區即時活動 UNKNOWN。Windows、Core i5-12450HX、12 邏輯處理器，既有 build_pr120。Release/BasicS.exe SHA256 697F6441813E76298D0C7991A3D133BC225F8F4DEA040AA9692E4351ED187A80。hfVerifiedBuild{Debug,Release}.log 與 hfVerifiedTests{Debug,Release}.log 分別為最終建置與全回歸。Debug 105/105 67.85 s，Release 105/105 20.88 s，PASS。新增案例在 StatisticalEngineTests 等原入口，不能用總數推論 GUI 覆蓋率。保留前期 hfFinalTestsDebug、hfMapDebug、hfIsolatedDebug 的失敗，不能據此宣稱長時間穩定。

## 驗收矩陣

|範圍|結論|可重現證據及邊界|
|---|---|---|
|結果顯示契約|CONDITIONAL|StatisticsWorkspace、StatisticsSummary、StatisticsReadout、StatisticsPlots 以同一結果提供表格、方法與來源、條件式圖形及查詢。完整數值表保留。缺少可用快照時不可借用新來源冒充原樣本。未涵蓋所有偏好持久化、敏感角色、逐方法整頁輸出。|
|D1|PASS 指定小例|hfLatestD1.log、hfLatestD1-reopened.png，綜合圖點 ECDF 放大，x=4、F=0.6、Row ID 3，返回、兩圖 PNG 及 Fixed 重開。有效 5，缺失 1/6，平均 5、中位 4、樣本變異數 7。|
|D2、D3|CONDITIONAL|hfNumeric.csv 驗平均相同、變異 0.5/12.5。完整分組同尺度圖、序位與隱私政策、相鄰大整數及全缺失角色 GUI 尚待覆核。|
|H.3–4 推論 T1|CONDITIONAL|hfVerifiedStudy-2-* 常態 6 模式，左尾與雙尾手算通過。非對稱尾區、未登錄方法、所有圖文方向切換仍待補。|
|H.5 C1|CONDITIONAL|hfVerifiedStudy-5-* 7 模式，pairwise 5/4/3、listwise 3/3/3 及樣本列 ID 核心驗證。熱圖所有格點與多重比較逐項核查未完。|
|H.6 模型|CONDITIONAL|A 的迴歸結果、診斷及圖表重開。尚需逐模型影響量、校準、名稱與警告檢查。|
|H.7 S1|CONDITIONAL|風險集 4/3/1、KM .75/.5/0、同時設限核對，B 原生 Cox → Dashboard → ICIA。S1 專用設限點與標籤尚待人工驗。R survival 28/28 沿用歷史證據。|
|H.8 E1|CONDITIONAL|hfVerifiedStudy-33-4.png 顯示門檻 .75，TP/FP/FN/TN 2/0/2/6，靈敏度 .5、特異度 1。基準 .5 為 3/1/1/5。ROC 返回、區間及所有研究設計限制未全面驗。|
|V1|PASS 雙版本重開及 PNG，整案 CONDITIONAL|hfVersion.ps1 操作 Data 第五筆 9 → 19、Apply，再建 Fixed。hfV2.log 兩輪 history=2，hfV2.bspj 重開後 hfV2-1-0-0.png 標 r1 歷史，hfV2-1-1-0.png 為 r2。hfV2-1-{0,1}-2-export.png 各自平均 5/7，最大 9/19，旗標 0/1。hfVersions.log 額外重開點選 ECDF，兩版 x=4、F=0.6、Row ID 2，與 D1 點到另一同值列相容。兩版 ICIA、取消與重開串接未驗。|
|一般／存活／流行病學原生研究流程|PASS 加卡後重開，其他細項 CONDITIONAL|design-hfVerifiedA.txt、interaction/design-hfVerifiedB.txt、design-hfVerifiedC.txt 均 reopenBoard,1，配套 -with-board.bspj、-board-open.png。只驗一張卡存在，不代表逐像素、逐欄或跨程序一致性。|
|H.9 PCA|CONDITIONAL|hfVerifiedStudy-44-* 一成分及殘餘變異，hfVerifiedPCA.log 1000×5，轉 Scores，PC1/PC2 卡，三次 Open，Dashboard ICIA 一個交點，PC1 −.59675507317542076 對應 PC2 −1.2998588272，正式主圖 549×504 和 Dashboard 1200×700 PNG。主圖獨立 ICIA 尚未驗成。視圖殘餘變異非逐列誤差。|
|大型 PCA|PASS 指定核心測試|PcaChecks.inl，hfMemory-out.log 100000×32 四輪及 3200000 得分精確比對、四種衍生結果及識別、過期與取消。hfMemory.log 峰值 WS 1280638976 bytes。非四輪 GUI 冷啟動。|
|K-means K1|CONDITIONAL|ClusterChecks.inl、hfVerifiedStudy-43-* 5 模式，含多次初始化收斂圖。K1 群大小各 2、WCSS≈4，指定起始中心未注入。大樣本有效 99999、重複、失衡、極端值、固定種子、空群修復及錯誤路徑。手肘和輪廓圖未完成。|
|階層式分群|核心限定 PASS，正式入口 NOT STARTED|HierarchicalClustering.h，Single、Complete、Average、Ward，歐氏 Ward、Cut(k)，最多 512×32，距離約 2 MiB，hfMerges.csv。未登錄正式方法或樹圖。|
|批量交易|CONDITIONAL|hfRunGrid.log 篩選排序 50391×12，選 10 格，只讀衍生拒寫，複製後修訂 1→2→1→2。未逐格檢查 GUI 所有隱藏列，隔離剪貼簿 MANUAL PENDING。|
|Mind Map|CONDITIONAL|hfRunMap.log、hfRunMapRelease-{fit,crop,ellipse,ellipseFit,tableExtended,tableFit,tableCrop}.png。曾有 Ctrl 選取、群拖曳及額外繪製間歇失敗。MindMapWindowRuntimeTests 在 Inspector Undo 後等布局並記錄狀態，未放寬斷言。後續完整回歸通過，不排除間歇性風險。|
|跨工作區及無障礙|MANUAL PENDING|真實剪貼簿、鍵盤、IME、多螢幕 DPI 100/125/150/200%、深淺主題與雙語全組合、長時間穩定性。Workflow 和 Mind Map 未新增統計執行職責。|

[數值驗證](STATISTICAL_VALIDATION.md)記載獨立參考方法、誤差及未驗範圍。未將歷史 R 結果併入本次重跑。


## 實測界線

- hfIntegrity.log，10、32、64、128 MiB 各 100000×3 及 34470480 bytes 的 100000×32 通過指定 exact 檢查。hfImport34-1～3、hfImport128-1～3 原生匯入中位 1552.36、1553.28 ms，觀察峰值工作集 441171968、451137536 bytes。分塊讀取上限仍 128 MiB。hfCancel.log 主窗探測 53.49 ms，未見半成品，不是清理完畢時間。
- [hfMeasured.csv](benchmarks/phase_h/maturity/hfMeasured.csv) 只取 hfWarmFinal 組。早期大表缺少有效圖形快照，排除。依序 1000×5、10000×12、100000×12、100000×32。每組新程序單次表格觀測 168.69、217.87、803.66、2214.97 ms，含輪詢不含匯入。各 30 次暖綜合圖至 DwmFlush，P50/P95 分別 34.54/48.51、35.28/42.19、41.94/55.53、34.78/47.95 ms。最後一組命令 P95 35.38、繪製同步 41.46、ECDF 同步至 DWM 28.43 ms，峰值工作集 766574592 bytes。未測實體顯示器，無 P99 或持續 FPS 結論。這組在最後 PCA 與分群圖示調整前量測。
- DashboardPanel.inl 的研究頁返回路徑避免再跑編輯器往返布局，版本變更先取消舊頁及清理圖槽，播放和轉場保留原路徑。hfBoardTrace.csv 顯示往編輯器 63.43 ms，回 Dashboard 217.43 ms 中布局 153.19 ms。12 卡、十萬列版本更新單次初始／可見卡完成及繪製從 268.08/1091.79 到 hfReturn2 的 89.95/482.93，再測 hfLatestCross 的 104.80/501.82 ms。初始 <100 仍 FAIL。首次跨頁三筆完成中位 848.25→449.21 ms。暖 30 次完成 P95 45.70→16.10，含 DWM 51.84→22.38 ms。這些是各批觀測，不外推到其他硬體。
- hfLatestLife.log 暖 40 次 Math Pad 控制項、公式、選取重用，Data → Pad P95 55.80 ms，Data → Dashboard 109.90 ms 未達標。30 次縮放 P95 62.97 ms，最終一次 166.16 ms。長時間 GDI、Handles、CPU 增長 MANUAL PENDING。

## 重現與下一步

在專案根目錄用已配置的 Visual Studio CMake 依序執行，GUI 探測需互動桌面，勿並行，Tag 必須是新名稱。保留合成輸入，勿以私人資料替代。Python 指向具 NumPy 的本機直譯器。

```powershell
foreach ($cfg in 'Release','Debug') {
  cmake --build build_pr120 --config $cfg --parallel 4
  if ($LASTEXITCODE) { throw 'build' }
  ctest --test-dir build_pr120 -C $cfg --output-on-failure
  if ($LASTEXITCODE) { throw 'tests' }
}
$m = (Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$id = 'check' + (Get-Date -Format yyyyMMddHHmmss)
& "$m/hfReference.ps1" (Get-Command python.exe).Source "$($id)Ref"
powershell.exe -NoProfile -File "$m/hfVersion.ps1" "$($id)V"
powershell.exe -NoProfile -File "$m/hfViews.ps1" "$($id)D"
powershell.exe -NoProfile -File "$m/hfStudy.ps1" "$($id)Study"
foreach ($c in 'A','B','C') { powershell.exe -NoProfile -File "$m/hfCases.ps1" $c "$id$c" }
powershell.exe -NoProfile -File "$m/hFinal.ps1" "$env:TEMP/BasicS-h9-native-20261216/pca1000x5.csv" "$($id)PCA"
```

各原生驅動定義同名 C# 類別，以上每次呼叫需使用獨立 PowerShell 程序。若暫存 PCA 輸入已清除，需復原同一合成檔，不可用替代資料直接對比座標。

續作 hFinalViewsVerified。先在 hfVersion.ps1 的 history 迴圈核對取消晚到任務（hfMaxima.log 已驗最大值 9/19 均為 Row ID 5、F=1，hfVersions 已驗共同點 4），另查主圖 hfBoard4 與已成功的 hfVerifiedPCA-board-hits 差異。再依 D3 與逐方法矩陣補角色判定、專用圖、判讀與複合輸出。保留對照失敗記錄。不可用新樣本補舊快照。發布風險見 [清單](../development/RELEASE_CHECKLIST.md)。
