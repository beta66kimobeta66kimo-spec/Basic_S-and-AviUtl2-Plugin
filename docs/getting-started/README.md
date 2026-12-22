# Quick start · Check an empirical CDF

[Build and launch BasicS.exe](../../BUILDING.md). Save the following synthetic data as `hfD1.csv`. The final measurement is missing. Keep the second column so the row survives import.

~~~csv
Measure,Keep
2,a
4,b
4,c
6,d
9,e
,f
~~~

1. In a new project, use **Data → Import**. Treat the first row as headers. Verify six rows and one missing Measure.
2. In **Statistics**, choose the dataset, **Descriptive statistics** and **Measure**. Select **Exclude** for missing values, enable **Fixed**, run and save. Expect five valid observations.
3. Switch from **Overview** to **Empirical CDF**. At 4, count both ties and the 2 to get 3/5. At 9, expect 1. Use F8 within the sample range. Return to Overview, export PNG and save a separate project.
4. In Data, change row five from 9 to 19 and select **Apply**. Run a second analysis, save and reopen. At 9 the original snapshot should show 1 and the new analysis 0.8. If they disagree, check the source revision and missing-value policy before citing either result.

## 繁體中文 · 第一個可重現的分析

使用上方合成資料建立 hfD1.csv，最後一列的 Measure 留空。

1. 啟動 BasicS.exe。使用新的測試專案，勿覆寫研究資料。到 Data 匯入 `hfD1.csv`，首列為欄名。確認 Measure 依序為 2、4、4、6、9 與一個缺失，Keep 保持文字。若有草稿先 Apply。
2. 前往 Statistics，選該資料集、Descriptive statistics 和 Measure。缺失策略選 Exclude，勾 Fixed，再執行並保存。確認有效 5、缺失 1、平均 5。
3. 切換 Overview 與 Empirical CDF。輸入 4 得 0.6，輸入 9 得 1。F8 可查樣本範圍內的階梯值。回到綜合圖匯出 PNG，另存專案以保留版本和表格。
4. 在 Data 將第五列 9 改成 19 並 Apply。建立第二筆分析。歷史結果為舊資料的快照，不應拿舊結果回答新版問題。重開專案，兩版 F(9) 應為 1 與 0.8。若版本不明，停止引用結果並檢查來源。

[更多方法與合成範例](../statistics/README.md) · [原生實驗](../research/PHASE_H_FINAL_ACCEPTANCE.md)

v2.0 · 2026-12-18 · 既有快速入口。安裝、儲存位置及後續操作見[使用者手冊](../user/README.md)與[練習](../user/TUTORIALS.md)。
