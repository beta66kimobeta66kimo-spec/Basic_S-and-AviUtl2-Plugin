# Basic_S
<img width="550" height="276" alt="LOGO設計初稿2" src="https://github.com/user-attachments/assets/6fccdd0b-357f-430b-bac1-55d67370f89f" />

[English](README.md) · **整合式統計研究平台**

統計為核心，數學為理論基礎，資料為研究媒介。重視可重現性、嚴謹性與跨領域整合，外部工具輔助統計研究。

公式預覽與部分互動查詢仍需逐項驗證。長時間穩定性、雙語版面與異機部署待驗收。[後續方向](docs/development/ROADMAP.md)不列入本輪發布條件。

*From Mathematics to Life.*

Basic_S 是一款 Windows 統計分析與科學資料視覺化軟體，整合資料處理、統計分析、圖表製作與研究工作空間，協助使用者將資料轉化為可解讀、可驗證的研究成果。

同一個專案可以管理多個資料集。你可以先做統計，核對樣本和資料版本，再決定哪些結果值得畫成圖。生物統計與流行病學是其中兩個應用方向。

開發中 · Windows x64 · GNU GPL v3.0　核心統計功能已完成階段性驗證。原始碼已採用 GNU GPL v3.0 授權，目前尚未提供正式穩定版下載。

[快速開始](docs/getting-started/README.md) · [使用者手冊](docs/user/README.md) · [操作教學](docs/user/TUTORIALS.md) · [科學方法](docs/scientific/README.md) · [開發者指南](docs/developer/README.md) · [已知限制](docs/user/KNOWN_LIMITATIONS.md) · [專案歷程](docs/PROJECT_HISTORY.md)

## 快速開始 · Quick start

**量測值不超過 4 的比例是多少？** 用[六筆合成資料](docs/getting-started/README.md)就能核對答案。

1. 依[建置指南](BUILDING.md)啟動獨立版 `BasicS.exe`，到 **Data → Import** 匯入 `hfD1.csv`。
2. 在 **Statistics** 選 **Descriptive statistics** 和 `Measure`，排除缺失值，勾選 **Fixed** 後執行並保存。
3. 切換到 **Empirical CDF**，輸入 `4`。五筆有效量測中有三筆不超過 4，因此 **F(4) = 0.6**。第六筆是缺失值，不計入分母。

**English quick start.** Basic_S is a Windows desktop application for statistical analysis and visualization. [Build the standalone app](BUILDING.md), then import the [sample CSV](docs/getting-started/README.md) in Data. Run Descriptive statistics on Measure, exclude missing values and save a fixed result. In the empirical CDF view, enter 4 to verify that 3 of 5 valid observations are at or below 4. Check the sample and revision before exporting. The source code is licensed under the GNU General Public License version 3 (GPLv3). A stable binary release is not yet available.
## 軟體展示 · Software showcase

以下是 Basic_S v2.0 RC47b 的 Windows 原生畫面。案例採用[合成的 48 週量測資料](docs/user/images/showcase/Study.csv)，僅供操作練習，不代表臨床研究結果。

### Statistics · 哪些量測一起變化？

在[主成分分析](docs/user/TUTORIALS.md)中選取收縮壓、舒張壓與脈搏，週次只用來辨識觀測。以共變異數矩陣計算，前兩個主成分合計解釋約 **95.31%** 的變異。雙標圖中的點代表每週觀測的得分，線段表示變數載荷，兩者使用不同尺度。

![Statistics 的 PCA 雙標圖，左側為分析歷史，中央呈現 48 筆觀測，右側為三個選取變數](docs/user/images/showcase/statistics.png)

[查看同一次分析的完整視窗與數值表](docs/user/images/showcase/results.png) · [查閱統計方法手冊](docs/statistics/README.md)

### Dashboard · 對照兩種血壓量測

用[儀表板](docs/user/README.md)對照同一資料集的兩個欄位。橫軸都是週次，上圖用折線呈現收縮壓，下圖用散點呈現舒張壓，縱軸單位皆為 mmHg。兩圖的縱軸範圍不同。

![Dashboard 上下排列收縮壓折線圖與舒張壓散點圖，右側列出兩張圖卡的欄位配對](docs/user/images/showcase/dashboard.png)

### Mind Map · 整理研究問題

用[心智圖](docs/user/README.md)把血壓追蹤研究拆成研究設計、資料整理與統計分析，再逐層列出量測時程、缺失值檢查和分析問題。

![血壓追蹤研究的三層心智圖，含懸浮工具列及選取節點的屬性面板](docs/user/images/showcase/mindmap.png)

[截圖來源、重現步驟與圖檔清冊](docs/user/images/showcase/README.md)

## 產品架構 · Product architecture

Basic_S 以統一資料模型連結資料輸入、統計運算、視覺化與研究工作空間。

[![資料生命週期，從 CSV、手動輸入或函數取樣，經資料引擎與統計分析，送往圖表、儀表板、專案保存及資料輸出](docs/user/images/showcase/Basic_S_Data_Lifecycle.png)](docs/user/images/showcase/Basic_S_Data_Lifecycle.png)

[開啟原圖（3600 × 2430）](docs/user/images/showcase/Basic_S_Data_Lifecycle.png) · [架構與資料流](docs/developer/README.md)

這張圖記錄 H.3–H.4 的設計。實線表示當時已有功能基礎，虛線表示當時仍在規劃或尚未完成。後續版本已支援部分數學推論與 ICIA 查詢，實際適用範圍請查閱[方法驗收矩陣](docs/research/H_FINAL_METHOD_MATRIX.md)。

## 核心功能 · Core features

| 工作區或工具 | 適合的工作 |
| --- | --- |
| Data | 匯入 CSV／TSV，管理多個資料集，編輯欄位與處理缺失值。 |
| Statistics | 執行描述統計、推論、迴歸、存活分析與多變量分析，查看結果與警告。 |
| Visualization | 將欄位映射到二維圖表，設定圖表樣式及動畫。 |
| Dashboard | 並列多張圖卡，比較不同變數或分析輸出。 |
| Mind Map | 組織研究假設、筆記與概念關係。 |
| Workflow | 以節點及連線組合可執行的資料處理流程。 |
| Math Pad | 預覽公式計算、資料轉換、機率與矩陣運算。 |
| ICIA | 在支援的圖表上查詢座標與結果，區分實際觀測、內插與階梯值。 |

## 專案演進 · From AviUtl2 Plugin to Standalone Scientific Software

Basic_S 起源於 AviUtl2 資料視覺化外掛，早期包含 `DataVisualization.auf2` 及 `DataVisualizationUI.aux2`。隨著資料管理與統計分析需求增加，開發重心移至獨立的 Windows 軟體。AviUtl2 外掛已停止維護。

[專案發展紀錄](docs/PROJECT_HISTORY.md) · [版本紀錄](CHANGELOG.md)

## 科學驗證 · Scientific validation

**2026-12-18 · Basic_S v2.0 RC47b · Windows x64**。下列結果僅適用於該次測試環境及案例。

- 47 個正式統計方法均有原生執行紀錄，47 張指定 PNG 與基準逐像素一致。對應原始碼的 Debug 與 Release 回歸各通過 105/105。
- 階層式分群以 NumPy 獨立核對合併距離、成員與投影，並檢查結果傳遞及專案重開。
- 將範例最大值由 9 改為 19，舊版 **F(9) = 1**，重算後 **F(9) = 0.8**。Fixed 保留舊結果，Live 會檢查來源版本。引用前請確認結果未過期。

[RC47 驗收報告](docs/validation/RC47.md) · [數值驗證](docs/research/STATISTICAL_VALIDATION.md) · [驗收範圍與限制](docs/research/PHASE_H_FINAL_ACCEPTANCE.md)

## 文件導覽 · Documentation

- **使用軟體**　[使用者手冊](docs/user/README.md) · [快速開始](docs/getting-started/README.md) · [十個操作練習](docs/user/TUTORIALS.md) · [已知限制](docs/user/KNOWN_LIMITATIONS.md)
- **核對方法**　[科學參考](docs/scientific/README.md) · [統計方法手冊](docs/statistics/README.md) · [技術白皮書](docs/research/WHITE_PAPER.md)
- **參與開發**　[開發者指南](docs/developer/README.md) · [架構決策](docs/research/ARCHITECTURE_DECISIONS.md) · [開發規範](CONTRIBUTING.md) · [安全通報](SECURITY.md)
- **追溯版本**　[專案歷程](docs/PROJECT_HISTORY.md) · [本機候選版驗收](docs/validation/RESTRUCTURE.md) · [文件總索引](docs/README.md)

## 專案治理與規範 · Governance and Policies

| 文件 | 說明 |
| --- | --- |
| [License](LICENSE.txt) | GNU GPL v3.0 授權全文 |
| [Governance](GOVERNANCE.md) | 專案治理及維護者權責 |
| [Constitution](CONSTITUTION.md) | 核心開發規約與架構原則 |
| [Contributing](CONTRIBUTING.md) | 開發及貢獻規範 |
| [Code of Conduct](CODE_OF_CONDUCT.md) | 社群行為準則 |
| [Scientific Integrity](SCIENTIFIC_INTEGRITY.md) | 科學研究誠信與數值驗證 |
| [Security](SECURITY.md) | 安全政策及漏洞通報 |
| [Privacy](docs/user/PRIVACY.md) | 資料與隱私保護 |
| [Usage Guidelines](docs/user/USAGE_GUIDELINES.md) | 使用及研究指引 |
| [Third-Party Notices](THIRD_PARTY_NOTICES.md) | 第三方授權與著作權聲明 |
| [Citation](CITATION.cff) | 學術引用資訊 |

## 後續方向 · Roadmap

核心統計驗證與專案整理已完成。下一階段預計先評估三維科學視覺化，目前尚未啟動。科學數值運算與生物數學是長期研究方向。

## 授權與限制 · License and limitations

Basic_S 採用 [GNU General Public License version 3 (GPLv3)](LICENSE.txt) 授權。

使用者得依 GPLv3 條款使用、研究、修改及再散布本軟體，包括商業及非商業用途。

本軟體依現狀提供，不附帶任何明示或默示之擔保，詳細條件以授權原文為準。

Basic_S 定位為通用統計分析與科學資料視覺化工具。目前不應視為經臨床驗證或主管機關核准的醫療軟體。

使用於學術研究時，建議保留軟體版本、資料來源、分析參數及驗證紀錄，以確保研究結果的可重現性。

第三方程式碼、函式庫及其他資產依其各自適用的授權條款處理。

[授權全文](LICENSE.txt) · [使用規範](docs/user/USAGE_GUIDELINES.md) · [第三方聲明](THIRD_PARTY_NOTICES.md) · [隱私說明](docs/user/PRIVACY.md)

English

Basic_S is licensed under the GNU General Public License version 3 (GPLv3). You may use, study, modify, and redistribute the software under the terms of the license.

The software is provided without warranty. Basic_S is intended for statistical analysis and scientific visualization and is not represented as a clinically validated or regulatory-approved medical device.

Third-party components remain subject to their respective licenses.
