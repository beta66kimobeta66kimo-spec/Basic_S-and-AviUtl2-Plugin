# Basic_S 展示圖來源

2026-12-18 · Windows x64 · Basic_S v2.0 RC47b · 英文介面、淺色主題。顯示用合成案例，沒有患者資料。

原生截圖均由 RC47b 獨立測試程序的 PrintWindow 取得，視窗 1510 × 940。使用原始 PNG，未重繪、拼接或修改像素。執行檔 SHA-256 為 `c41ec3909dc609f07339e2835dd46df74fc613db8b4d1ae5f878d712d713358f`。[版本驗收](../../../validation/RC47.md)與本次展示分開記錄。

## 重現畫面

1. 在 Data 匯入 [Study.csv](Study.csv)。Week 為第 1 至 48 週，Systolic 和 Diastolic 為合成血壓（mmHg），Pulse 為合成脈搏（次／分鐘）。每列均有完整數值。
2. 在 Statistics 選 PCA · covariance，僅選後三欄，拒絕缺失值，PC count 設 0，執行後切換 Results 和 Biplot。表格欄寬在原生檢視中調整。NumPy 對相同三欄的樣本共變異數矩陣計算特徵值，約為 75.73346、18.43691、4.63592。此例保留原始尺度，量綱會影響結果，若要等權比較標準化變數可改用相關矩陣。
3. 在 Dashboard 使用 Study r1，選 Week × Systolic 與 Week × Diastolic，建立並自動排列，將第一張圖改為折線。左右清單顯示配對，每圖只有一個序列。圖卡本身未額外顯示圖例，請對照首頁圖說。此處直接映射來源欄位，並未將 PCA 得分當作血壓。
4. 在 Mind Map 新建「血壓追蹤研究」，依次加入研究設計、資料整理和統計分析，每支兩個子節點。套用樹狀布局、開啟屬性面板、適應畫布。心智圖是手動整理的研究提綱。

## 圖檔與來源

| 檔案 | 原件識別 | 位元組 |
| --- | --- | ---: |
| [Basic_S_Data_Lifecycle.png](Basic_S_Data_Lifecycle.png) | Basic_S_Data_Lifecycle.png | 523659 |
| [dashboard.png](dashboard.png) | board1/sample-line.png | 68582 |
| [mindmap.png](mindmap.png) | map1/sample-map2.png | 53644 |
| [results.png](results.png) | stats6/sample-stats0.png | 63256 |
| [statistics.png](statistics.png) | stats6/sample-stats6.png | 56653 |
| [Study.csv](Study.csv) | Study.csv | 694 |

架構圖由專案作者提供，沿用 H.3–H.4 概念圖的原始解析度及圖例。原件識別用於核對本機擷取紀錄，讀取圖片不需要本機路徑。

### SHA-256

下列清冊使用原檔。Study.csv 在 Windows 使用 CRLF（694 位元組），Git 儲存的 LF 版本為 645 位元組，SHA-256 為 `7d4c96ec3fcf92dfbe759f0e9e54b47d86fcfc0a8b4652b4fb21ba135153f364`。兩版僅換行不同。

~~~text
ebb0051bb24fd006fc9007dfedfb41d71a61f0bbb7d069d8bf41be6b032cbd5f  Basic_S_Data_Lifecycle.png
9ae5b4f5fbe1f6537940d92e0561635cf4785113d628d93613bc71b75909559d  dashboard.png
8a850fa656188364223c7d5c2bdcae660de3846cc50fb7bf4f75a554ae9ff3d0  mindmap.png
c645276dd8d4d49366b97ab830da6ef47ef518d933c94a2c5e551c2acc59c59e  results.png
ede894beb0901f4647569f75fe8bb570de7e5386a84eaa9f8f9940fa6ec0982c  statistics.png
f76b10c4d022f0852e88b33b8cd225daa3bdbaaf146cf3900118ca2f6ff3afe2  Study.csv
~~~
