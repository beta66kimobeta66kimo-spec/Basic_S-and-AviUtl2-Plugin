# 智慧財產權初審登錄

查詢日期 2026-12-16。僅供工程風險分流，不能作為正式 FTO、權利有效性、侵權或必須授權之法律意見。下列編號依使用者提供的對照，未啟動 Phase I。未導入任何候選技術。未發現資料不等於無專利。

## 審查方式

每列研究與所列 P 編號合併為一筆可追溯紀錄。共同欄位適用所有列。無 P 編號者的專利號、權人、優先權、申請、核准、家族、地域、效期及獨立項均 UNKNOWN。全表授權狀態為未確認，無授權購買。機構欄為研究線索，與專利權人分開。日期只列可核對精度。連結是定位依據，未完整審查論文、申請歷史或各國家族。

|ID 與論文或演算法|作者及研究機構線索|出版日期與來源|專利關聯及預定使用風險|候選替代技術|狀態|
|---|---|---|---|---|---|
|R3D-001 The Visualization Toolkit (VTK) — Rewriting the rendering code for modern graphics cards|M. D. Hanwell、K. M. Martin、A. Chaudhary、L. S. Avila，Kitware 等，逐人機構待核|[SoftwareX 2015-09](https://doi.org/10.1016/j.softx.2015.04.001)|通用渲染架構，未比對特定管線，另查 VTK 程式授權|既有原生繪製|REVIEW REQUIRED|
|R3D-002 Layered Point Clouds|Enrico Gobbetti、Fabio Marton，CRS4|[Computers & Graphics 2004-12](https://doi.org/10.1016/j.cag.2004.08.010)|若另加入分層視錐載入及重投影需對照 P2、P3|固定解析度分塊直接繪製|REVIEW REQUIRED|
|R3D-003 Rendering Point Clouds with Compute Shaders and Vertex Order Optimization|Markus Schütz、Bernhard Kerbl、Michael Wimmer，TU Wien|[CGF 2021-07](https://doi.org/10.1111/cgf.14345)|計算著色器與點排序需另查，P2/P3 僅在組合重投影時相關|標準頂點管線|REVIEW REQUIRED|
|R3D-004 Software Rasterization of 2 Billion Points in Real Time|同 003，TU Wien 團隊，逐人機構待核|[arXiv 2022-04-04](https://arxiv.org/abs/2204.01287)|特殊光柵化、壓縮與剔除組合未逐項核對|一般硬體光柵化|REVIEW REQUIRED|
|R3D-005 GPU-Accelerated LOD Generation for Point Clouds|Markus Schütz、Bernhard Kerbl、Philip Klaus、Michael Wimmer，TU Wien|[CGF 2023-08-04](https://doi.org/10.1111/cgf.14877)|生成階層與繪製分開查，特別檢查 P3 第 12 項|離線固定層級、明示手動切換|REVIEW REQUIRED|
|R3D-006 Virtualized Point Cloud Rendering|José Antonio Collado、Alfonso López、Juan Manuel Jurado、Juan Roberto Jiménez，University of Jaén|[IEEE TVCG 2025-10](https://pubmed.ncbi.nlm.nih.gov/40257869/)|P2、P3 的視角更新、快取及多解析度顯示需先比對，未認定論文落入權利範圍|僅當前視角直接重畫，不重投影|REVIEW REQUIRED|
|R3D-007 Progressive Meshes|Hugues Hoppe，Microsoft Research|[SIGGRAPH 1996](https://hhoppe.com/proj/pm/)|P4 網格簡化及漸進編碼線索，若含外觀誤差另查 P1|獨立完整網格層級|REVIEW REQUIRED|
|R3D-008 Surface Simplification Using Quadric Error Metrics|Michael Garland、Paul S. Heckbert，Carnegie Mellon University|[SIGGRAPH 1997](https://www.cs.cmu.edu/~garland/quadrics/)|P1 涉及外觀屬性，不能等同所有幾何 QEM|保留原網格或評估純幾何簡化|REVIEW REQUIRED|

## 美國專利線索

Google Patents 書目、權利要求及事件初讀。日期順序為最早優先權、申請、核准、預計屆期。現列受讓人須另查權利移轉。P1–P3 的家族頁列美國，其他地域及分案未完成排查。狀態欄區分資料庫標示與內部審查結論。

|ID 與來源|受讓人線索及申請號|日期|家族、地域與來源狀態|內部狀態|
|---|---|---|---|---|
|P1 [US6362820B1](https://patents.google.com/patent/US6362820B1/en#claims) Quadric metric for simplifying meshes with appearance attributes|Microsoft Technology Licensing LLC，09/339,640|1999-06-24 / 1999-06-24 / 2002-03-26 / 2019-06-24|23329963，US，Expired – Lifetime|REVIEW REQUIRED，待官方核實|
|P2 [US10803561B2](https://patents.google.com/patent/US10803561B2/en#claims) Systems, methods, and media for hierarchical progressive point cloud rendering|Wisconsin Alumni Research Foundation，15/996,096|2017-06-02 / 2018-06-01 / 2020-10-13 / 2038-11-07|64458929，US，Active，列 2024-03-18 維持費事件|REVIEW REQUIRED，按可能有效處理|
|P3 [US11676253B2](https://patents.google.com/patent/US11676253B2/en#claims) 同名延續案|Wisconsin Alumni Research Foundation，17/020,371|2017-06-02 / 2020-09-14 / 2023-06-13 / 2039-06-06|64458929，US，Active，列 2026-11-19 維持費事件|REVIEW REQUIRED，按可能有效處理|
|P4 [US5929860A](https://patents.google.com/patent/US5929860A/en) Mesh simplification and construction of progressive meshes|Microsoft Technology Licensing LLC，08/797,502|1996-01-11 / 1997-02-07 / 1999-07-27 / 2016-01-11|US，家族待查，Expired – Lifetime|REVIEW REQUIRED，僅線索|

### 獨立權利要求初篩

- P1 第 1、10 項涉及方法與系統，重點為邊摺疊時同時考量面投影幾何誤差及投影位置的插值屬性偏差。第 20 項另查記憶體內的資料結構。第 19 項引用第 1 項，另列追查。
- P2 第 1 項查視錐變更、合成點雲請求、跨解析度重投影與補洞。第 4 項另查八分區快取、更新替換與補洞的硬體組合。第 13 項查兩組合成點雲、GPU 與多個緩衝區替換補點的順序。
- P3 第 1 項查重投影、覆寫與填滿條件。第 12 項須獨立查階層分區、投影點數判斷及選取，不可只排除重投影就放行。第 17 項查 CPU 快取、GPU、多解析度緩衝與再繪條件。P4 獨立項尚未核對。
- 以上為檢索索引，尚無逐要件對照表。以 Kitware/VTK、layered point clouds、GPU point cloud LOD、virtualized rendering、progressive mesh/Hoppe、quadric attribute error 等組合初查，未全面涵蓋同義詞、分類碼及申請中案件。技術關聯並不表示專利涵蓋該論文。

### 官方交叉核實與下一步

本次可查 [USPTO 期限說明](https://www.uspto.gov/patents/laws/patent-term-calculator.html)、[維持費入口](https://fees.uspto.gov/MaintenanceFees)與 [TIPO 檢索指引](https://www.tipo.gov.tw/tw/patents/546-6622.html)。Patent Center 三案直連與 Espacenet 個案未取得可讀紀錄，PATENTSCOPE 站點搜尋未核實家族。不可用摘要或付款事件取代官方法律狀態。下次按申請號查 [USPTO](https://patentcenter.uspto.gov/)、[EPO](https://worldwide.espacenet.com/)、[WIPO](https://patentscope.wipo.int/)、[TIPO](https://twpat.tipo.gov.tw/)，保存案件時點、續案、異議、維持、期限調整與終期限制，再依預定散布地域逐項對照。特殊點雲光柵、虛擬化、多解析度重投影暫緩正式導入。替代方案也須複審。

## 狀態與治理

UNREVIEWED 未查。PRELIMINARY LOW RISK 有範圍和依據的初步低風險。REVIEW REQUIRED 需複查。ACTIVE PATENT IDENTIFIED 已核實相關有效專利。LICENSE REQUIRED 已確認需要授權。DESIGN ALTERNATIVE REQUIRED 需評估替代。EXPIRED 已核實指定專利屆期。LICENSE VERIFIED 已核實特定授權與範圍。狀態僅適用指定版本、權利、地域與日期。

分列數學原理、通用演算法、特定工程步驟、著作權程式碼、專利技術與第三方素材。自行撰寫不自動排除專利風險。優先成熟通用方法。若有可能落入有效請求項，停止該技術導入，記錄替代方案或取得適用授權後複審。版本、步驟、資產、發布地域或授權變更時重開審查。
### h47Closure · 2026-12-18 複查

[US6362820B1](https://patents.google.com/patent/US6362820B1/en) 的索引顯示 Expired – Lifetime，[US10803561B2](https://patents.google.com/patent/US10803561B2/en) 顯示 Active。這是 Google Patents 索引標籤。檢視 [USPTO 維持費入口](https://www.uspto.gov/patents/maintain) 未取得兩案逐件有效性證明。維持 REVIEW REQUIRED。家族各國登記、權利移轉、繳費與獨立項逐要素對照未結案，R3D-001～008 沿用前表。特殊分層漸進點雲、外觀屬性簡化與重投影暫緩，先以一般緩衝、精確索引與可見範圍裁切比較。

[meshoptimizer 倉庫](https://github.com/zeux/meshoptimizer) 標示 MIT，[Potree 開發分支條款](https://github.com/potree/potree/blob/develop/LICENSE) 包含原始碼與二進位再散布通知。兩者均未選定版本。VTK 授權頁本次未取得，ParaView 操作文件不能替代授權。正式採用前鎖定 SHA、查核 LICENSE/NOTICE、依賴、資產、再散布及專利條款。沒有授權核准或 FTO 結論。
