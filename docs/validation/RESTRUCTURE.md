# h47Portable · 專案重整與驗收矩陣

2026-12-18 · 續 hConsolidate47 · Windows 11 Home 10.0.26300，i5-12450HX，8 核 12 執行緒，系統可見 RAM 16,494,456 KiB。master 34e0fffe 加現有工作樹。其他工作區活動與配額 UNKNOWN。NT$0。證據僅供內部核對。

## 目錄和可逆遷移

整理前整棵樹含 .git 共 26,556 檔，28,252,419,251 bytes。逐檔 SHA-256 無跳過；669 tracked、5,101 untracked、17,240 ignored，餘為 Git 中繼資料。736 個相同內容群組，額外邏輯量 63,479,638 bytes。307 個啟發式旗標，不等於 307 個洩漏。未合併、刪除或修改 Git 史。

- **PASS** 同磁碟遷移 build-pr118f 的 104 個產生目錄（Debug、RelWithDebInfo、x64、目標 .dir），3,551 檔共 7,349,541,850 bytes。逐檔核對相對路徑、長度、SHA-256 及目錄檔數。計畫、執行後驗證、反向 dry run 成功。只縮小工作樹，沒有釋放同磁碟容量。原始唯一紀錄、測試結果和設定仍在，實際反向搬回並未執行。
- **保留** build 的 10,375,772,716 bytes 含編輯器設定路徑、舊驗收圖及 verified-h47。build_pr120 是現行增量建置。保留 src、include、tests、tools 和研究資料的既有邊界，避免為改名造成大面積引用變更。未對外發布任何資產。
- 以專案父目錄為基準，Basic_S_Archive/historical_builds/pr118f-h47r 為封存，Basic_S_Archive/manifests/pr118f-h47r.csv 是實際 from、to、bytes、sha256；.csv.events 為已驗目錄事件。原始內部路徑清冊留在同層 manifests/h47R-review。此區不隨版。
- [封存工具](../../tools/archive_pr118.ps1) 在正式工作樹 PowerShell 7 執行 `./tools/archive_pr118.ps1 -Action Check`，再用 `-Action Restore` 預覽。只有決定復原、關閉相關建置、核准範圍及衝突檢查通過後才加 `-Apply`。不重設工作樹。若已有重建同名目錄，先停下比對，勿覆寫。中途中斷後依兩側清冊和事件重新核對。
- [全量盤點](../../tools/inventory.py) 外部空目錄各跑一次；[補充分類](../../tools/inventory_context.py) 依次傳入整理前、後目錄、封存 CSV 和新輸出目錄。before/after-tree.csv 以路徑重建檔案樹，directories 為遞迴統計。dependencies.csv 為本輪末文字檔 basename 關聯候選，含同名歧義，並非歷史精確依賴圖。跳過建置、Git、封裝、二進位與 >8 MiB 引用來源。原始 no-name-reference 只是查無檔名線索。靜態結果與正式測試搭配使用。

## 路徑與建置

|邊界|證據及限制|
|---|---|
|原始專案|原路徑 build_pr120 Release 增量 [2/2](h47R/focused.txt)。不覆蓋前版主程式。|
|異地乾淨建置|[重建指令](CONSOLIDATION.md) 同一台、有既有 SDK 與執行階段。TEMP 下重定位至多層繁中含空格目錄，白名單只帶 CMake、src、include、tests 及必要測試素材。無舊快取。配置後調整兩份輸入，MindMapWindow.cpp 與 StatisticalEngineTests.cpp 在各自編譯前同步，最終 [732 個雜湊](h47R/effective-inputs.csv) 逐筆與工作樹相符。保留初始清單與更新記錄。不是從乾淨 Git HEAD 取得的完整發行源。|
|工具與資源|CMake 根目錄決定 include 與測試資料。工具從專案根執行，工作資料與暫存放到新目錄，原生測試只開自己的合成副本。外部開發規範不進執行檔。發布包由 EXE、操作文件、範例與清單組成，未攜帶 SDK、開發紀錄或原始碼。使用者專案相對資源以 BSPJ 父目錄解析。設定及外部絕對引用不能假設隨程式移動。|
|本機候選版|[生成器](../../tools/local_package.py) 執行 `python tools/local_package.py <新目錄> --exe <Release/BasicS.exe>`，再以 `python tools/local_package.py <目錄> --verify`。dist 與外部中文路徑各 19 檔，清單 SHA-256 571c4557352725405805a63da99f4afc521f58c98ca30681831cc967d7c8f99b，EXE ca3f48ccb771b9abf97c3074a5672e36b0cc58a786e1ad84b41052a1c78b70cb。清單本身不自簽，不能證明發行人。|
|異機環境|MANUAL PENDING。另一台無本專案與開發工具的 Windows x64 先驗雜湊及 C++ runtime，換不同工作目錄，以標準帳號、唯讀安裝資料夾依手冊開範例、另存、關閉重開，測試字型、外部圖片、移動與遺失。此機唯讀檔案屬性無法取代整目錄 ACL。|
## 原生與相容性

|範圍|本輪判定及依據|
|---|---|
|Debug / Release|PASS [105/105 · 236.68 s](h47R/testDebug.txt) 與 [105/105 · 194.16 s](h47R/testRelease.txt)。VS 18 x64，C4819 各 37 次、暫存目錄 MSB8029 各 110 次、Release D9025 共 122 次（抽查測試 /UNDEBUG 覆寫 /DNDEBUG）。非零警告。Debug 與中程 GUI 重疊，不作效能基準。|
|正式分析方法|CONDITIONAL [47 法矩陣](../research/H_FINAL_METHOD_MATRIX.md) 沿用 47 組原生畫面及正式輸出雜湊。這次重播下列五條原生路徑，沒有將其外推成 47 種方法全部重新操作。描述統計可重播及重算，其他方法依各列限制。|
|Fixed／Live、ICIA、取消|PASS [六列 CSV](h47R/hchxStep.txt) 將 9 改 19 並 Apply，保存重開。兩版 F(4)=F(5)=0.6，[舊 F(9)=1](h47R/hchxStep-probe-0.png) 和 [新 F(9)=0.8](h47R/hchxStep-probe-1.png)。[Live](h47R/hchxStepLive.txt) 取消保留前筆，過期分析警示，重算後為 0.8。受控逆序與正式交易由 StatisticalEngineTests 覆蓋，並非原生競態的所有排列。|
|舊 BSPJ、圖卡與 ICIA|PASS 指定舊樣本 [hxFinalTree 與 hxStepCheck 交替開啟](h47R/hchcReopen.txt)，歷史 4 和 2 筆，另存後再開保留 4。Ward 圖卡存前後 [兩次兩個命中](h47R/hchcBoardTree.txt) 及 [原生結果](h47R/hchcBoardTree-probe1.png)。其餘歷代版本、混合媒體及外部磁碟配置未窮舉。|
|PCA／階層分群|PASS 限 24 列四種連結與投影 Gram 檢查。[原生轉送](h47R/hchxTransfer.txt)、[重開](h47R/hchxTransfer-restored.png)、[正式 PNG](h47R/hchxTransfer-viz-export.png)。NumPy 2.3.5 對三個保存物 [圖卡](h47R/hchcBoardTree-board.oracle.csv)、[重開副本](h47R/hchcReopen-copy.oracle.csv)、[跨區](h47R/hchxTransfer.oracle.csv) 各 188 值，逐項容差見 limit，與前版三份驗證 CSV 逐檔相同。大 PCA 與 K-means 延用歷史限制，沒有據此宣告全規模通過。|
|Shell 與工作區|PASS 指定啟動及截圖。[英文深色](h47R/theme0.png)、[繁中淺色](h47R/theme1.png)、[心智圖深色](h47R/map0.png)／[淺色](h47R/map1.png)、[Workflow](h47R/workflow.png)。核對可見標題、圖示及文字。Workflow 本輪只驗開關，未全測執行鏈。多螢幕、各種 DPI、IME 及實體快捷鍵 MANUAL PENDING。|
|套件獨立執行|PASS 同機。外部副本檔案設唯讀，另設空工作目錄。[TSV 畫面](h47R/tsv.png) 至 [重開](h47R/reopened.png)，[行數 3→0→3→3](h47R/portable.txt)，包含 Undo、Redo、另存、開啟及正常結束。未用剪貼簿。退出後重新驗 19 檔。|
|連續操作|CONDITIONAL [原始 945 筆](h47R/resources.csv)。明確以 490 開啟及 500 關閉 Math Pad，每輪核對面板可見性。另有早期 [無效序列](h47R/invalidSequence.csv) 誤派 40979 開啟 ICIA 對話框，等待關閉不能當作切換耗時。最初一次指令碼政策阻擋，第二次 TSV 選檔未完成，改以正常化絕對路徑重跑，未調整執行原則。|

## 重現原生測試

使用 Windows PowerShell 5.1、.NET 及互動桌面。關閉其他 BasicS。從專案根目錄以本機既有方式載入 [測試工具](../../tools/portable_smoke.ps1)，傳入 EXE 絕對路徑、全新外部紀錄目錄、秒數與 -WithData。只用拋棄式副本，失敗時關閉自己啟動的程序。另依 [原生重播說明](CONSOLIDATION.md) 執行 Acceptance 與 Performance。臨時目錄不得含先前產物。獨立核對由 [check_h47_native.py](../../tools/check_h47_native.py) 檢查 EXE 雜湊、既有案例和 NumPy 重算。

## 開源與下階段

正式對外 **HOLD**。[第三方清單](../../THIRD_PARTY_NOTICES.md)、[授權及個資阻塞](../development/RELEASE_CHECKLIST.md)、[歷史初掃](../development/inventory/history.csv)、[專利紀錄](../research/PATENT_REVIEW_REGISTER.md)。三個可達歷史樹模式檢查未見已列路徑、信箱或 token，未完成作者資料、歷史物件及二進位人工複核。新素材不可因屬於合成案例或截圖直接公開。完整安裝、原始碼發行與個人備審資料分開。Phase H **CONDITIONAL**，無證據支持跳過剩餘風險。[Phase I 啟動](../research/PHASE_I_READINESS.md) **HOLD**，僅就三維科學視覺化提出前置條件。
## 人工驗收及重測

1. 每次記錄 SHA、Windows、RAM、顯示卡驅動、螢幕縮放、語言、密度和視窗大小。使用標準使用者在不同電腦從無原始碼的路徑啟動，核對套件文件與 [19 檔範圍](h47R/kit_review.csv)。DLL 缺少時記錄系統訊息，勿自行下載散裝 DLL。
2. 繁中與英文各切換深淺及兩種密度。100%、125%、150%、200% 下測視窗縮放、跨螢幕、標籤及長名稱；以實體鍵盤 Tab 移動焦點，在 Inspector、公式和心智圖輸入中文，檢查選字時 Enter、Esc、Space 不觸發畫布命令。關閉 F1 回到原焦點。
3. 複製舊 BSPJ 及同層相對圖片到新目錄。分別驗證完整及缺圖副本，核對 Workflow 的路徑、圖卡、資料集、心智圖內嵌媒體及公式。外部絕對引用仍需原檔，缺少時手動重選並另存新檔。開啟失敗時原文件、草稿及 Undo 應完整，絕不對原檔測試覆寫。
4. 依[十個案例](../user/TUTORIALS.md) 逐題操作。已用 [獨立參考計算](../../tools/check_portable_examples.py) 核對[合成輸入的預期值](h47R/examples.csv)，教學逐步操作仍待非開發者試用。實機剪貼簿僅在可拋棄的隔離帳號測試。
5. 至少一小時輪流匯入、取消、重開、分群、查詢、更新圖卡、拖曳心智圖，記錄每分鐘及閒置後私有量、工作集、GDI、USER、Handles、執行緒及 CPU。若舊結果被當成新版本、取消仍提交或資料不一致，立即停止該案例、保存副本、列為阻塞。長測與異機皆 MANUAL PENDING。
## 跨目錄外部圖片與失敗回復

[合成專案產生器](../../tools/relative_resource_case.cpp) 用本輪核心與[實驗](../research/H47_RESOURCE_STUDY.md)相同編譯方式，在空目錄建立 relative.bspj。使用 [原生測試](../../tools/relocation_probe.ps1)，依序傳入外部套件 EXE、新目錄及該檔。以不同工作目錄開啟兩份同雜湊的副本，再試無效檔。兩份合法檔重驗 SHA-256 均為 7fd76de7c3edf3ba2476b70dbabf863a23e2197d0b07180eb9c2f04f95d2f8e8，與輸入相同。

- PASS [路徑紀錄](h47R/relocated.txt) 與 [完整副本](h47R/found.png)。以每 4 像素取樣確認位於專案下 assets/reference.png 的測試洋紅背景有 6,970 個命中。工作目錄及 EXE 目錄均沒有該圖。
- CONDITIONAL [缺少可選背景](h47R/missing.png) 時命中為零，未誤用上份專案的圖片，仍可繼續操作。本次未見明確缺圖警告，發布前應補提示及重新選取指引。封存未移動專案引用資產。
- PASS [檔頭損壞](h47R/invalid-error.png) 有可讀錯誤，[關閉後](h47R/invalid.png) 主視窗可操作，正常退出。首輪測試送出對話框命令後仍停在視窗，改用確認按鈕並等候恢復後通過。
- 路徑清冊 path_boundaries.csv 依檔案、行號標示動態載入、工作目錄、暫存、專案、建置、直接路徑及封存名稱候選。未檢出引用不是不存在動態依賴的證明。

## 續作 h47Portable

[研究紀錄](../research/H47_RESOURCE_STUDY.md) 包含原始值與重播。Dashboard 首回應穩定 <100 ms FAIL，第三輪 toBoard 116.11 ms 含 layout 72.00 ms。先查資料更新同步路徑，勿只延後呈現。[Mind Map](h47R/mapMetrics.csv) 千節點 60 Hz FAIL，長程研究不阻塞使用者審查。統計結果共享減少保留量，但還原仍須建立數值向量。可優先補背景遺失提示、不同機器驗收及長時間混合操作。未授權正式公開或啟動 Phase I。
