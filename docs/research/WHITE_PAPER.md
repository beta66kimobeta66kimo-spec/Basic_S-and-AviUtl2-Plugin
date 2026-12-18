# Basic_S 技術白皮書 · 初版

**From Mathematics to Life**<br>
Phase H.Final 本機驗證版，2026-12-18。本文面向希望重現運算及核對研究輸出的使用者與維護者。

## 1　摘要

Basic_S 將資料編輯、統計運算與圖表探索放在同一份研究專案中。核心問題是如何證明畫面、分析樣本與對外報告來自同一個版本。本文用經驗累積分布與階層式分群展示從原始觀測到可重查結果的路徑，並列出資料一致性、效能和發布的證據邊界。

## 2　動機

假設研究者更正一個極端值。中位數可能不變，累積分布尾端卻已改變。如果介面只比對平均或筆數來重用舊結果，就可能錯誤回答另一版本的問題。因此分析規格、樣本與結果必須能回溯到同一份輸入。

## 3　產品定位

核心是通用統計分析及資料視覺化。生物統計、流行病學是需要明確研究設計的專業方向。生物數學屬於未來規劃。本軟體沒有臨床決策或醫療有效性認證主張。

## 4　使用者與需求

資料整理者需要可復原的批量交易。分析者需要可檢查的排除策略、退化診斷和公式。報告作者需要可匯出圖形及完整數值表。三者共同需要辨識曾經成立的歷史結果，以及當前版本仍有效的結論。

## 5　系統架構

```mermaid
flowchart TD
  Shell[Win32 主視窗] --> Data[Data 草稿]
  Shell --> Study[Statistics 分析規格]
  Data --> Live[LiveDocument 與 History]
  Live --> Registry[DatasetRegistry]
  Registry --> Input[唯讀輸入]
  Input --> Work[AREM 背景工作]
  Study --> Work
  Work --> Check{提交覆核}
  Check -->|有效| Live
  Check -->|取消或過期| Discard[保留既有結果]
```

圖示為邏輯邊界。背景工作持有唯讀輸入，不持有可任意改寫目前文件的權限。原生事件與交易控制詳見 [工作區](../../src/Standalone/StatisticsWorkspace.inl)。

## 6　資料與版本

TypedDataset 保留欄位型別及穩定識別。資料列以區塊共享，寫入受影響區塊時分離。缺失、無效值及不可精確投影的大整數需依方法處理。畫面選取只表達互動意圖，不能偷偷改變分析母集。

```mermaid
flowchart LR
  File[CSV 或 TSV] --> Draft[草稿與驗證] --> Revision[來源 ID 與 Revision]
  Revision --> Sample[指定角色與有效樣本]
  Sample --> Saved[保存結果與追溯資料]
  Saved --> Table[完整表格]
  Saved --> Projection[圖形投影] --> View[可見範圍] --> PNG[PNG]
```

[儲存契約](PHASE_G_STORAGE_CONTRACT.md) 和 [分析持久化](ANALYSIS_PERSISTENCE.md) 是兩種不同層次的保證。COW 不保證模型輸出或序列化緩衝區沒有配置。

## 7　統計引擎

```mermaid
sequenceDiagram
  participant UI as Statistics
  participant Job as AREM
  participant Doc as LiveDocument
  UI->>Job: 送出規格與輸入快照
  Job-->>UI: 完成物、數值與警告
  UI->>UI: 檢查工作身分、取消與版本
  UI->>Doc: 只提交仍有效結果
  Doc-->>UI: 更新歷史及資料來源
```

固定結果可留作歷史；連動結果在來源改動後需重算。對新完成物重新核對版本與目標，防止舊工作覆蓋新結果。原生單一工作輪詢和測試中的逆序工作應分別評估。詳見 [提交檢查](../../include/StatisticalEngine.h)。

## 8　數值穩定性

描述統計使用中心化、尺度調整及補償累加。多控制偏相關以共同完整列作 QR 殘差化。小奇異值、常數或資料跨度極端時應檢查診斷，不能以掩藏失敗替代驗證。對 PCA 檢查重建及投影，避免把符號或重根子空間內的基底旋轉當作錯誤。

## 9　互動視覺化

```mermaid
flowchart LR
  Result[保存的分析結果] --> Stats[Statistics 專用視圖]
  Result --> Mapping[資料映射]
  Mapping --> Viz[Visualization]
  Mapping --> Board[Dashboard 圖卡]
  Stats --> Probe[ICIA 依來源語意查詢]
  Viz --> Probe
  Board --> Probe
```

上圖為適用來源的關係，不保證每種圖形都可反查。合成 D1 使用 2、4、4、6、9 與一筆缺失。排除缺失後 F(t) 為不大於 t 的有效筆數除以 5。9 改為 19 時 F(4) 同為 0.6，F(9) 從 1 變為 0.8。ICIA 對經驗分布採右連續階梯，在觀察範圍內查詢。

![原生歷史重開後的新版階梯探查](benchmarks/phase_h/maturity/hxStepCheck-probe-1.png)

## 10　生物統計與流行病學

[案例 B](benchmarks/phase_h/maturity/B.csv) 是合成資料。將正時間欄 Exposure 指定為追蹤時間，Event 指定為事件，先查風險集再看 Cox 診斷。比例風險檢查不是模型適用性的唯一證據。[案例 C](benchmarks/phase_h/maturity/C.csv) 演練不同設計。病例對照研究不從抽樣比例直接估計絕對發病風險，率的分母須為可比較的人時。

## 11　多變量分析

[合成資料](benchmarks/phase_h/maturity/hx.csv) 選 X、Y、Z，24 列、未標準化，Ward 高度 8 切為十群。合併高度對應歐氏群內平方和增量的兩倍平方根。完整距離空間隨列數平方增加，來源上限為 512 列。PCA 投影僅用來解讀，不能以圖上的距離重算原群集。

![原生專案重新開啟後的 Ward 樹](benchmarks/phase_h/maturity/hxFinalTree-restored.png)

## 12　工作流程及可重現性

Workflow 描述可執行操作，Mind Map 組織研究假設與關係，Math Pad 表達公式與參數。它們不各自維護一套權威統計結果。重現時保存來源雜湊、欄列對應、分析規格與版本、有效 n、缺失政策、種子及警告。保持 [原始專案](benchmarks/phase_h/maturity/hxFinalTree.bspj) 與圖像分開。

## 13　正確性

[獨立 NumPy 比較](benchmarks/phase_h/maturity/hxFinalTree.oracle.csv) 在每步核對全域最小值與合併距離，並對照切群成員與得分 Gram 矩陣。184 個高度誤差最大約 1.07×10⁻¹⁴，四個投影誤差最大約 4.27×10⁻¹³。容許值及其他方法範圍見 [驗證報告](STATISTICAL_VALIDATION.md)。這些資料沒有估計真實族群的預測誤差。

## 14　效能量測

[既有原生紀錄](benchmarks/phase_h/maturity/hxPerformance.csv)，單位 ms。相同驅動的兩輪紀錄供觀察，系統負載未固定，不據此推論因果。

|操作與邊界|較早 hfLatest|hExplorer47|樣本|
|---|---:|---:|---|
|Data → Dashboard 至桌面合成同步 P95|109.90|165.77|每輪 40|
|Data → Math Pad 同步 P95|55.80|88.13|每輪 40|
|Dashboard 來源變動首回應|104.80|105.44|每輪 1|
|當前頁就緒繪製|501.82|460.96|每輪 1|

十萬列 × 32 變數描述統計在 hxLarge 的峰值工作集 767397888 bytes，含 UI、資料、暫存與分析結果。合成同步不能推導實際螢幕幀率。新版驗證邊界見 [本輪記錄](../validation/CONSOLIDATION.md)。

## 15　限制

[逐法矩陣](H_FINAL_METHOD_MATRIX.md) 提供 47 個入口的歷史原生案例。匯出檔可讀不保證每一標籤正確。長時間資源、IME、多螢幕 DPI、外部綁定及高基數資料仍需分開驗證。

## 16　開源規劃

[授權清單](../../THIRD_PARTY_NOTICES.md) 逐項核對 SDK、圖像、研究資料與驗證依賴。未選定正式授權。乾淨建置與可公開來源包是不同的檢查項目。

## 17　後續方向

Phase I 保留 3D Scientific Visualization Infrastructure 作第一項，待核准。優先保護 CPU 端正式數值、GPU 表示的可追溯性與資源生命週期。From Mathematics to Life 是長期方向，不表示已實作生物數學。

## 18　參考文獻

以 [研究來源登錄](REFERENCES.md) 追溯 Welford（1962，REF-WELFORD-1962）、LAPACK Users’ Guide（H5-QR）、R survival 文件（H7-COX）、R stats 主成分分析文件（H9-PRE）及 SciPy linkage 文件（REF-HF-HC）。完整引用、查閱深度與日期以原登錄為準。本文整理既有研究，未將參考實作列作產品依賴。
