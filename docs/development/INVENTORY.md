# 整理前盤點及保留策略

hExplorer47Step 工作樹，單位為檔案邏輯 bytes，非 NTFS 配置空間。包含 .git。26,490 檔、28,243,908,987 bytes。三個建置樹合計 27,997,649,025 bytes，與上次約 27.95 GB 同一量級。Testing 另 147 bytes。C/C++ 相關檔 726 份、196,933 實體行，含研究工具。Markdown 79 份，其他指定文件格式 195 份。測試 EXE 候選 504 個，檔名規則並非 CTest 註冊數。

|位置|檔數|bytes|處置|
|---|---:|---:|---|
|build|6489|10369787948|歷史候選，先核對工具及舊版專案|
|build-pr118f|3830|7356073557|歷史候選，先確認 PR 重現情境|
|build_pr120|7247|10271787520|保留，原生腳本仍指向此處|
|docs|4636|193098290|含唯一實驗證據，禁止整批排除|
|src / include / tests|717|9212674|正式來源與測試，含未追蹤部分|

[依層級](inventory/directories.csv) · [用途及 Git 狀態](inventory/baseline.csv) · [程式行數](inventory/code.csv) · [重複群組](inventory/duplicates.csv) · [未見名稱引用](inventory/no-name-reference.csv) · [敏感候選](inventory/review.csv) · [歷史](inventory/history.csv) · [資產](inventory/assets.csv)

## 分類與上限

- A 保留原始碼、測試、規格。B 保留研究、截圖與重現資料。C 為建置路徑候選。D 為可評估封存的 PR 歷史。E 與 F 分別由重複及敏感表覆蓋，可與 A–D 共存。G 為用途未確認或版本庫內部資料，一律不處置。
- 移出兩個歷史候選樹的理論上限 17,725,861,505 bytes，須先排除唯一證據與仍在使用者。實際核准清除量 0。SHA-256 共 733 組相同內容，保留每組一份的邏輯差額 63,352,701 bytes，不能再與建置量相加。空檔、相同圖像和不同實驗版本均有保存意義。名稱未命中只代表文本掃描未找到檔名，大小寫、動態組合、相對路徑、外部腳本均可造成誤判。
- Git 基準 669 tracked、5036 untracked、17239 ignored、3546 metadata。建置樹當時無追蹤檔，但 build_pr120 有 952 個未忽略項目。先逐一分類再決定是否針對產物改 .gitignore。保留 *.log 忽略規則，公開證據需另製審核版清單，避免直接排除 tests 或 docs。所有 3171 個圖片候選均屬未追蹤，未發現指定副檔名字型。未證明可公開，亦未證明無內嵌素材。
- 本機路徑規則 299 檔、電子郵件規則 7 檔，合計 305 個不同檔案。跳過建置、Git、非列舉格式與 ≥16 MB 文本，未 OCR。可達三份 Git 樹以文字模式逐 blob 檢查無所列模式命中，不能排除其他憑證、提交者 metadata、二進位檔或隱私。完整本機逐檔表在 TEMP/basicHInv47-before/files.csv，含私人檔名勿上傳。

## 重現與復原

在根目錄執行 `python tools/inventory.py <全新外部目錄>`。只寫該輸出目錄，跳過連結，先查 skipped.csv。預設重新雜湊，選用舊 files.csv 作第二參數只對有相同大小及 mtime_ns 的檔案重用，不可用於最終封存核驗。此次基準早於時間戳欄位新增。tools/release_review.py 從基準產生附件，為防覆寫，目的資料夾已存在時停止。

封存方案尚未執行。逐路徑比對呼叫者、建置快取、Git 狀態及檔案用途，列出核准白名單。排除連結及作用中資料。於獨立儲存複製，保存相對路徑、版本、時間、檔數、大小及逐檔 SHA-256。在空資料夾試還原，核對每筆及啟動舊版測試，再取得處置同意。復原至原路徑前拒絕覆蓋現存變更。工具不提供刪除功能。

### 候選覆核

- 4,546 個重複群組成員中 3,202 個位於建置路徑，1,342 個屬實驗，正式 A 類僅 include/ValueLabel.h 與 src/ValueLabel.cpp 兩個空檔。刪除後沒有邏輯容量收益。跨版本相同 PNG 保留各自實驗身分。
- 未命中文件名的 3,039 個候選主要是證據與文件。11 個程式候選包括 src/OfficialTest 測試片段、SDK 標頭及空檔。可能供外部範例與原型使用，暫不變更。
- 3,171 個圖片候選中 3,163 個在 phase_h 研究目錄，其他 8 個在設計目錄。未發現 CMake 直接將這批圖複製到獨立程式。發布明細須另檢二進位資源與承載內容。
- 敏感模式候選分布為 254 ignored、50 untracked、1 tracked。追蹤項 include/DebugLog.h 使用固定磁碟暫存路徑，未含人名；後續需核對寫入權限、日志內容與儲存期限。其他項須逐一審查，不可根據模式斷言個資或密鑰外洩。Git 歷史掃描只檢查家目錄、郵件及列舉 token 模式，與工作樹固定磁碟路徑規則不同。

### 整理後

[根目錄分項快照](inventory/after.csv) 使用 [唯讀計量工具](../../tools/size_snapshot.py)，含 Git 內部檔，排除工作樹外的驗證目錄與產生快照本身。資料夾用途與保留策略沿用上表。新增的 build/verified-h47/Release/BasicS.exe 是本輪指定驗收程式，須排除於任何歷史封存規則之外。增加量包含增量測試產物與新文件及證據，未執行清理。
### h47Portable · 2026-12-18

本輪前後完整清冊和差異保存在專案父目錄 Basic_S_Archive/manifests/h47R-review，以 before-tree.csv、after-tree.csv、changes.csv、dependencies.csv、document_scope.csv、path_boundaries.csv 查閱。容量與分類見 before-summary.json、after-summary.json。原始舊資料保留，請依[重整矩陣](../validation/RESTRUCTURE.md)決定復原。相同內容不代表可刪除。

## h47Hygiene · 保存政策與操作手冊

在 Phase 結案、產生候選版、完成大型建置、容量異常增長及公開前做輕量盤點。一般提交不做全樹清理。開發沿用 build_pr120 的 Debug / Release，另有 .vscode 指向 build。先協調 IDE 及測試驅動再合併，不能將同名工具視為相同版本。乾淨驗收在新目錄產生，留存輸入清單、環境、建置及測試日誌、原始量測、失敗案例、版本化截圖和候選套件。只在除錯有需要時保留整棵驗收建置。生成資料共用一份加生成器、版本及種子，彙總報告不能取代原始資料。

|保留標籤|規則|
|---|---|
|KEEP-CORE、KEEP-RELEASE|來源、測試、必要資源、文件、RC47b 套件與雜湊不可自動清除|
|KEEP-RESEARCH、KEEP-HISTORY|保留實驗原件、失敗樣本、還原清冊與無法精確重現的歷史版本|
|PRIVATE|Git、IDE、本機清單與私人路徑不隨版，另依發布清單審查原始檔內容|
|REGENERABLE、DUPLICATE|驗證生成或逐位元還原，不因內容相同直接刪除|
|OBSOLETE、TEMPORARY|須有取代證據或能證明為本輪純暫存，未確認則轉 UNKNOWN|
|UNKNOWN|保留並查明依賴、授權、研究價值與所有人|

### 操作順序

Windows、PowerShell 7、Python 3.12，在根目錄使用。先關閉可能寫入目標的編輯器和建置，確認其他工作區活動。以下 $audit 為工作樹與封存區外的全新本機私人目錄。不得將內含絕對路徑、Git 與研究資訊的原始清單加入發布包。

~~~powershell
python -B tools/project_audit.py "$audit/before"
$list = "$audit/before/files.csv"
python -B tools/build_storage.py $list project
python -B tools/build_storage.py $list archive
./tools/archive_pr118.ps1 -Action Restore
./tools/fixture_batch.ps1 -Action Verify
python -B tools/project_audit.py "$audit/after"
python -B tools/hygiene_verify.py "$audit/before" "$audit/after" "$audit/changes.csv"
~~~

- [盤點](../../tools/project_audit.py) 遇連結、讀取失敗、歷史基準差異即停止。files.csv 為完整檔案樹，tree.csv 含各層遞迴統計。不同深度不可相加。FileStandardInfo.AllocationSize 統計檔案串流配置，未計 MFT、目錄、其他資料流或檔案系統日誌。links 大於一須另查硬連結。磁碟可用量同時受分頁、編譯、其他應用程式影響。references.csv 僅供追查同名線索，不能排除動態載入或舊專案引用。
- [NTFS 壓縮](../../tools/build_storage.py) 預設預覽。只接受此工作樹 build 或原封存清冊內 Debug、RelWithDebInfo 的指定大型編譯產物。比對清冊與實際清單、確認空間及停止並行寫入後，明確加上 `--mode compress --apply-hash <基準清冊SHA256> --log <全新事件檔>`。回復同一份 before 清單使用 restore 及另一個新事件檔。回復前要有足夠空間。中斷時查最後 start 與 verified，重新比對內容和壓縮旗標，不盲目重試。封存還原另用 [PR118 工具](../../tools/archive_pr118.ps1) 的 Archive、Restore 與 Check，先預覽，確認無同名檔案且有明確授權才 Apply，原始清冊不得重建或覆寫。
- [D47](../../tools/fixture_batch.ps1) 僅限 batch-d01.csv 至 batch-d04.csv，依 H7 / H8 生成器固定 ASCII、CRLF、無 BOM。原件 SHA-256 為 `7b607a550e492151e5c0f6fd9d8e2b5b334bb1fca8382bffece0152eb1b9b760`。僅允許該批已確認操作。預設 DryRun，復原用 `-Action Restore -Approval Restore-D47-<原件SHA256> -Log "$env:TEMP/D47-restore-01.jsonl"`，逐檔 CreateNew，已有正確內容跳過。Cleanup 另需明確當批確認，操作名與批准字首一致。若將來重建不可沿用舊批准。清單內 ARCHIVED / RESTORABLE 與 REMOVED / REGENERABLE 分開記錄，勿將可生成當作仍在封存。
- [差異核對](../../tools/hygiene_verify.py) 檢查兩棵樹與 RC47b、文件、方法證據。此次已刪的四份合成副本需要額外指定 `--d47-journal "$audit/D47.jsonl"`。未來基準升版時先獨立核准更新清單及雜湊，不能為求通過忽略新差異。再依 [RC47](../validation/RC47.md) 驗證隔離建置、測試、數值與原生案例。
- .gitignore 已覆蓋主建置、VS 快取、暫存與指定套件。build_pr120、build-pr118f 混有未追蹤的驗收資料，不整棵忽略。保留既有追蹤檔，不新增泛用 CSV、PNG、BSPJ、工具或研究目錄排除。*.log 已廣泛排除，重要日誌另存有版本的研究目錄並核查實際追蹤狀態。未發現足以授權移除舊 SDK、範例或素材的證據。


### h47HygieneVerified · 2026-12-18 實測與交接

本輪採用 NTFS 逐檔可逆壓縮，無跨目錄搬移。工作樹首掃已含盤點工具，掃描期間新增的兩個工具當時 Git 分類 UNKNOWN，後掃為 untracked。以下為兩次掃描截點，含 .git，不含本節事後追加文字、外部驗證及私人日誌。

|範圍|檔數 前→後|邏輯 bytes 前→後|配置 bytes 前→後|重複群組 前→後|
|---|---|---|---|---|
|主專案|25,476 → 25,473|21,012,938,027 → 21,001,747,878|21,058,112,288 → 15,234,349,856|674 → 673|
|Archive|3,577 → 3,577|7,378,968,497 → 7,378,968,497|7,384,976,896 → 3,066,084,864|21 → 21|
|合計含跨區去重統計|29,053 → 29,050|28,391,906,524 → 28,380,716,375|28,443,089,184 → 18,300,434,720|817 → 816|

- 主樹 1,231 檔減少 5,812,563,968 配置 bytes，封存 816 檔減少 4,318,892,032。試點壓縮、解壓各差 4,931,584，內容一致。每個處理檔使用獨占控制代碼核對前後 SHA-256。D47 在使用者後續條件授權下清掉四份副本，邏輯 11,200,100、配置 11,206,656 bytes。H7 Cox DataNative 與 H8 Epi Data 依 PROBE_RUN **產生**該輸入，原檔存在反而會拒絕覆寫。已在隔離區生成相同雜湊。控制檔 batch-h8-100000-r1.csv 仍在。歷史 duplicates.csv 為當時快照。未刪其他既有檔案，待批准批次 0。未實際回寫四份原件。
- 合計配置淨減 10,142,654,464 bytes，邏輯淨減 11,190,149。C 槽可用量首掃開始 23,785,295,872、後掃結束 33,160,957,952、本輪隔離建置暫存回收後 35,272,417,280 bytes。最後一項含系統及同時工作負載變動，不能當成清理收益。本輪另回收新產生的 2,766 份暫存編譯檔，邏輯 6,956,726,876 bytes，不併入既有檔案收益。無檔案搬到另一棵樹。
- 後掃保留主樹核心 17,030,369、研究 223,207,981、RC47b 6,152,221、歷史 20,553,033,234、私人 122,614,826、未知 76,909,222、可生成控制檔 2,800,025 bytes。Archive 歷史 7,349,541,850、清冊 29,426,647。重複邏輯額外量 55,946,004，包含 411 組 PNG、不同輪次的專案快照、必要套件副本，不能視為可直接收回。第三方 SDK 及必要資源在原始碼、測試與套件內按原路徑記帳，未另加總。三棵根層建置目錄、兩棵研究 benchmark 快取及一組封存均未移除。兩個舊候選包有不同 EXE 雜湊，保留。
- 原始紀錄位於本機私人維護目錄 BasicS-Hygiene47，查 before、after、changes.csv、D47.jsonl、main.jsonl、archive.jsonl、restore-preview.txt、methods/matrix.csv、Acceptance、Relocate、Standalone、testRelease.log、testDebug.log 及 own-temporary.csv。before/files.csv SHA-256 為 `14f7c4f90d5b7d91893da6a6a1e7bad6b68d7c69c2b94aec325090161b997534`。復原壓縮務必使用此清冊。Archive 3,551 檔、104 目錄反向預覽一致，未實際搬回。清冊本身不公開。
- 隔離建置與盤點交錯，首次受限 MSBuild 在 ZERO_CHECK 中止，另開全新外部目錄用 VS18 x64 成功。732 個輸入與閉包基準及處理後工作樹相符。Release 105/105（256.52 秒）、Debug 105/105（201.83 秒）均在處理後執行。兩者含 Mind Map、Workflow、Statistics、Dashboard、數學相關測試。無正式程式碼變更。全新套件 20 檔自驗，EXE 雜湊與舊版本不同，不替換 RC47b。空工作目錄及外部快照、建置配置與來源掃描、套件生成、實機重定位均未見依賴 Archive，未封鎖其 ACL 或作逐檔系統呼叫追蹤。
- 原 RC47b 清冊通過，原生 47 方法執行與指定 PNG 比對各 47/47。首次方法 16 在等待期限內未產生 PNG，保留失敗紀錄；原驅動另起 hxAll 重跑後通過，其他案例使用首輪。五項原生驗證通過，含歷史重開、Dashboard、Fixed、Live、取消、過期提示、ICIA 的 F(9) 舊 1 新 0.8。三份專案各 188 個 NumPy 對照，最大絕對誤差 4.27e-13 以下。未重跑全部歷史 R 或長時間研究。外部背景找到、缺檔、取消、重連、Undo、Redo、重開之洋紅取樣依序 6970、0、0、6970、0、6970、6970，另驗絕對路徑、多缺檔及損壞。新套件原生 TSV 列數 3→0→3→3，含心智圖、Workflow、主題切換及正常退出，165 筆短測峰值工作集 98,590,720 bytes，非長時間驗收。文件 110 份、1,332 個本機連結零問題。
- 下次從 h47HygieneVerified 讀取本節，先核對 RC47b 與原始清冊。編譯會替換壓縮檔，遇雜湊變化重新盤點，不可強制回復。現用 build_pr120 未壓縮。未解項為歷史建置精確來源、其他機器、私人路徑與發布權利審查。Phase I 尚待明確授權。
