# 產品定位以及專案架構圖
Basic_S 是一款 Windows 統計分析與科學資料視覺化軟體，整合資料處理、統計分析、圖表製作與研究工作空間，協助使用者將資料轉化為可解讀、可驗證的研究成果。

<img width="3600" height="2430" alt="Basic_S_Data_Lifecycle" src="https://github.com/user-attachments/assets/2815b2cc-4e68-4619-a634-5b3c2f5e4e97" />

# Basic_S · From Mathematics to Life

Basic_S 是 Windows 桌面統計分析與資料視覺化軟體。可直接管理多個資料集，在沒有圖表的情況下執行分析，再將保存結果映射到圖表。生物統計與流行病學為專業應用方向。合成範例只供功能驗證，沒有臨床有效性主張。

**開發中** · Phase H 有條件驗收。Phase I 與公開發行均暫緩。尚未選定正式授權，本目錄不構成可自由再散布的發行包。

- [第一次操作](docs/getting-started/README.md) · [統計方法手冊](docs/statistics/README.md) · [文件總索引](docs/README.md)
- [從原始碼建置](BUILDING.md) · [開發規範](CONTRIBUTING.md) · [安全通報](SECURITY.md)
- [版本紀錄](CHANGELOG.md) · [第三方聲明](THIRD_PARTY_NOTICES.md) · [驗收限制](docs/research/PHASE_H_FINAL_ACCEPTANCE.md)

## English quick start

Basic_S is a Windows desktop application for statistical analysis and visualization. Build the standalone target using the [Windows build guide](BUILDING.md). Import the [synthetic CSV](docs/research/benchmarks/phase_h/maturity/hfD1.csv) in Data. Open Statistics, select Descriptive statistics, choose Measure, exclude missing values and save a fixed result. In the empirical CDF view enter 4. The expected proportion is 3/5. Check the sample and revision before exporting. The public release and licensing decision are pending.

[使用者手冊](docs/user/README.md) · [操作練習](docs/user/TUTORIALS.md) · [使用規範](docs/user/USAGE_GUIDELINES.md) · [科學方法](docs/scientific/README.md) · [開發者指南](docs/developer/README.md) · [本機候選版驗收](docs/validation/RESTRUCTURE.md)
