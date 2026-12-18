# Phase F — Data Engine Research & Benchmark

研究日期：2026-12-03 至 2026-12-04（Asia/Taipei）。狀態：研究交付、架構提案待確認；部分效能與數值驗收尚未完成。未整合或替換正式資料引擎，未修改正式統計演算法或專案格式。本次新增研究程式與文件，並更新個人 basic-s-development Skill 的按需引用規範；保留工作目錄既有修改。

## Gate 狀態與交付索引

| Gate | 實際狀態 | 證據與限制 |
|---|---|---|
| A 既有架構 | 完成針對性原始碼盤點 | [架構盤點](EXISTING_ARCHITECTURE.md)：TypedDataset、Registry、draft、匯入、Workflow、歷史與持久化複製路徑；不是全專案執行緒稽核。 |
| B 開源與文獻 | 完成候選比較及來源登錄 | [開源比較與版本](OPEN_SOURCE_REGISTER.md)、[文獻及實際閱讀範圍](REFERENCES.md)、[BibTeX](references.bib)。未把僅查閱摘要的論文列為全文閱讀；未把候選函式庫裝進正式專案。 |
| C 儲存效能 | 部分完成 | 35 個案例中 23 個成功、12 個資源安全跳過；單格修改效能排除，其他操作也有下述語意限制。 |
| D 並行效能 | 部分完成 | 固定分塊 pool、1/2/4/8/12 workers、精確整數矩與預先取消測試完成；一般浮點誤差、執行中取消及競爭壓力仍待驗證。 |
| E 資源管理 | 研究與安全防護完成，正式能力未實作 | 記錄硬體、記憶體預檢、時間與記憶體 watchdog；out-of-core、UI 回應性及同時多任務僅為提案。 |
| F 公開資料 | 完成三個代表資料集的獨立往返測試 | [資料登錄](DATASET_REGISTER.md)、[逐欄位驗證結果](benchmarks/public_data/report.json)；不是正式 Basic_S 匯入與 .bspj 相容性證明。 |
| G 架構決策 | 提案完成、待使用者確認 | [ADR 與純資料模式分階段規劃](ARCHITECTURE_DECISIONS.md)。未授權進入正式資料引擎整合。 |

## 執行環境與重現

Intel Core i5-12450HX，8 個實體核心／12 個邏輯處理器，約 15.73 GiB 可用於 OS 的實體記憶體，Windows 11 Home。MSVC 19.51、x64 Release、C++20、/O2、/fp:precise。精確環境在 [CPU](benchmarks/cpu.json) 與 [OS／記憶體](benchmarks/os_memory.json)。背景工作負載未隔離，結果僅代表這台機器及本次條件。

[重現指令、量測定義與限制](benchmarks/README.md)；獨立程式 [storage_bench.cpp](benchmarks/storage_bench.cpp)、[runner](benchmarks/run.py)。固定 seed 20261203，每操作一次 first_call 與五次 warm；沒有清除 OS cache，因此 first_call 不等於冷磁碟測試。P95 採 nearest rank，在五次 warm 下等於最大值。

[原始案例命令及退出狀態](benchmarks/raw/manifest.json)、[原始 CSV 目錄](benchmarks/raw/)、[彙整 Median／P95／標準差／CV](benchmarks/summary.csv)、[並行速度與效率](benchmarks/parallel.json)、[驗證與 SHA-256](benchmarks/verification.json)。研究用執行檔：`docs/research/benchmarks/build/Release/storage_bench.exe`，不是新版 Basic_S 應用程式。

資源上限為 min(1.5 GiB, 當時可用 RAM − 2 GiB)，每案例最多 180 秒；watchdog 每 50 ms 檢查程序與系統記憶體，系統可用低於 1.5 GiB 時停止。這不是 OS 強制記憶體配額。沒有為完成 100M 測試而逼近記憶體耗盡。

| 列數 | 實際完成 |
|---|---|
| 10K、100K、1M | 各 7 種布局／chunk 組合皆完成，共 21 案例 |
| 10M | flat column、4096-row chunk 完成；其他 5 案例資源預檢跳過 |
| 100M | 7 案例全部預檢跳過，沒有配置測試資料 |

## 實測重點

1M rows，單位 ms；以下是 warm median（括號為 P95）。

| 實體表示 | 掃描＋平均／變異數 | 快照後修改一格 | 快照修改 ordinary new 請求量 |
|---|---:|---:|---:|
| Basic_S 現有型別 | 19.122（20.846） | 351.616（498.490） | 384,000,615 bytes |
| compact row | 3.728（4.160） | 20.393（27.714） | 40,000,039 bytes |
| flat column | 2.399（3.136） | 15.343（17.214） | 33,000,234 bytes |
| column chunk 65536 | 4.353（4.876） | 28.416（73.456） | 33,007,600 bytes |
| shared chunk + COW 65536 | 3.685（3.690） | 1.830（2.013） | 2,164,018 bytes |

同編碼的 row／column 比較支持欄掃描使用連續欄位；分塊本身沒有帶來掃描加速。COW 對此快照後只修改一格的工作負載有價值，尚不能代表大量散佈修改或完整 Undo 歷史成本。Basic_S baseline 使用真實 Cell／Row 型別，但 compact 候選另用了整數字典碼且沒有完整 metadata／來源內容；兩者差異不能全部歸因於欄式布局。Baseline 不是完整有效 Registry Dataset 的端到端測試。

1M rows 的 pool reduction，2／4／8／12 workers 相對同 pool 的單 worker 為 1.90／4.10／3.45／3.57 倍；10M 為 2.61／4.89／5.77／5.96 倍。小資料並非越多 workers 越好。超線性觀察值可能受快取、頻率或噪音影響，未直接量測其原因，不能當成普遍加速保證。

圖表：[儲存掃描比較](benchmarks/storage.svg)、[並行 speedup](benchmarks/parallel.svg)。RAM 為程序生命週期 PeakWorkingSet，並非各操作獨立增量；ordinary new 計數不包含所有 CRT／OS 或 aligned allocation。快照案例 Basic_S 的程序 peak 約 769 MiB，COW 約 53 MiB，但表示與配置生命週期不同，不是完整應用程式節省量。

## 正確性、量測缺口與排除

保存 2,172 筆原始量測，362 個操作／worker 組合均有六次記錄；64 組按列數與操作分組的回傳 scalar 結果跨布局、重複與 workers 一致。C++ 另驗證精確矩、部分不變量、快照隔離與 binary import 每欄資料。這些檢查不等於所有 filter／sort／group 輸出向量逐項相等。

事後核對發現 `single_cell_edit_restore` 有三筆 0 ms／無限吞吐量。其修改立即還原，可能被最佳化消去，亦可能低於計時解析度；**整個操作的效能結果排除於決策**。保留原始數據，不修飾成零成本；後續需 observable edit batch 與獨立讀回的專門測試。

其他尚未驗證項目：

- 任意 double、高偏移微小變異、nonfinite、all-missing 的數值誤差與可重現性。目前僅是有界 1/16 倍數的 exact int64 moments，未實作／驗證 Welford 或 Chan 通用算法。
- 長字串／高基數／完整狀態與 metadata；一般多對多 Join、大量編輯、實際 Registry draft／Apply／Undo 成本。現有 Join 是 32-key dimension lookup。
- 真正冷啟動、耐久磁碟吞吐、CSV 端到端效能。binary import 是逐欄讀取驗證，未重建完整資料表；export 未 fsync。
- 動態取消延遲、UI thread 回應、任務競爭、nested parallelism、affinity、SIMD、cache misses、false-sharing 對照、長時間壓力及真正 spill／out-of-core。未以理論代替實測。
- 10M 完整比較與 100M 需在更充裕且受控的環境補測。未跑這些測試不是通過。

## 公開資料與建議

實際讀取指定網站及其 data.js：slowscript 204 列、nurse 66 列、selfpay 3,267 列；保留中文、缺失標記、季度文字與費用原字串。三組 UTF-8 CSV 往返、SQLite 關閉重開逐格比較及交易 rollback 均通過。drug 檔案超過此次 15 MB 下載上限而中止，未拿合成資料替代。公開可讀與網站標示授權不構成醫療資料正確性的獨立認證，來源／雜湊／授權範圍見資料登錄。

建議 URDM 保留 Registry authority、穩定 IDs、revision、typed status 與來源；先增加批次讀取介面。HCD 先做可回退的 immutable chunk／COW adapter pilot，65536 是候選而非最佳值，熱掃描直接使用欄位 spans。AREM 先採有界 worker、記憶體預算、取消與 revision-checked publication；成熟函式庫按角色試接，不能以本次自製 storage 測試宣稱 Arrow／DuckDB／Polars 的效能。完整選擇與排除理由、引用 ID 及純資料 MVP 驗收順序見 ADR。

本次獨立 Release 建置與上述案例驗證已執行；正式程式碼未因本研究修改，因此未重跑無關 UI／全產品回歸。沒有購買、安裝新依賴或向外部服務上傳專案原始碼。後續先確認架構提案與待補證據，再開始正式整合。

Skill Creator 的 quick_validate 因環境缺少 PyYAML 未能執行，未為此安裝依賴；改以本機檢查 frontmatter 與所有條件式 reference 路徑，結果通過。研究 Python 腳本語法檢查通過。此替代檢查不等同完整 Skill validator。
