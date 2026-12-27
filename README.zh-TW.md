# Basic_S — 整合式統計研究平台

*From Mathematics to Life.*

[English](README.md) · [快速開始](docs/getting-started/README.md) · [Windows 建置](BUILDING.md) · [科學驗證](docs/scientific/README.md)

Basic_S 是通用統計研究平台，整合資料處理、統計分析、數學建模、科學視覺化與可重現的研究工作流。生物統計與生物數學是應用方向之一。

**AI 研究助手 — 目前無法使用**

ChatGPT 線上服務整合仍在開發中，目前尚未完成正式授權。統計分析、數學建模、科學視覺化及本機研究工具仍可離線使用。

## 從一個可驗算的問題開始

匯入[六列範例](docs/getting-started/README.md)，排除缺失後，五筆量測有三筆不大於四，經驗分布函數應為 0.6。儲存固定版本再修改資料，核對兩次分析的來源與差異。

## 哪些量測一起變化？

在[每週合成資料](docs/user/images/showcase/Study.csv)中保留 Week 作為識別碼，使用 Systolic、Diastolic 和 Pulse 執行共變異數 PCA。前兩個主成分約解釋 95.31% 變異。單位會影響結果。

![RC47b 主成分雙標圖](docs/user/images/showcase/statistics.png)

分別閱讀樣本分數和變數載荷。比較[完整數值表](docs/user/images/showcase/results.png)與[儀表板](docs/user/images/showcase/dashboard.png)，留意兩項血壓的縱軸量尺不同。用[心智圖](docs/user/images/showcase/mindmap.png)組織假設，用工作流執行已支援的資料與分析步驟。[圖像來源](docs/user/images/showcase/README.md)為 RC47b 舊版介面。[資料生命週期圖](docs/user/images/showcase/Basic_S_Data_Lifecycle.png)呈現早期設計。

## 建模、驗證與輸出

用 Math Pad 定義方程式，再以合成資料配適指數衰減模型。檢查逐筆殘差和參數誤差曲面，局部解未必唯一。存活分析須先核對設限資料，單一 Michaelis–Menten 酵素模型只比較相同無抑制條件。

支援二維圖表、部分三維切片、PNG 及 BSPJ。特定動畫可匯出 GIF，MP4 須另設編碼器。請先另存專案，核對來源版本及採樣方式。[功能矩陣](docs/FEATURES.md)與[版本說明](RELEASE_NOTES.md)列出限制。

## 開發狀態

Windows x64 原始碼候選版，歷史 AviUtl2 外掛已停止維護。設計用於研究及教學，未經臨床效用驗證。完整 CFD、FEM 及分子動力學求解器不在目前範圍內。

[發展方向](docs/development/ROADMAP.md) · [架構](docs/developer/README.md) · [GPLv3](LICENSE.txt) · [引用](CITATION.cff) · [貢獻](CONTRIBUTING.md) · [安全](SECURITY.md) · [第三方聲明](THIRD_PARTY_NOTICES.md)
