# Third-party software and data

[GPLv3](LICENSE.txt) covers Basic_S. Review each component separately before redistribution.

- Verify the AviUtl ExEdit2 SDK version and header redistribution terms for `include/filter2.h`, `include/plugin2.h` and `include/module2.h`. Review Microsoft runtime redistribution against the actual DLL list. These checks remain open.
- Distinguish Python, NumPy and R validation tools from shipped code. The [open-source register](docs/research/OPEN_SOURCE_REGISTER.md) includes research candidates. Confirm actual inclusion, transitive licenses, notices and source obligations for each package.
- [Study.csv](docs/user/images/showcase/Study.csv) is synthetic. Review screenshot contents, fonts, icons and any models separately. Unknown rights block inclusion.
- The [dataset register](docs/research/DATASET_REGISTER.md) credits Taiwan's National Health Insurance Administration and Food and Drug Administration. Phase F converted snapshots via data.suhwanjan.com into nurse.csv, selfpay.csv and slowscript.csv. Preserve attribution and versions. Verify against original sources and the Taiwan Government Open Data License before redistribution. No government endorsement or clinical accuracy is implied.

## 第三方授權與著作權聲明 · Third-Party Notices

Basic_S 自身採用 [GNU GPL v3.0](LICENSE.txt) 授權。

第三方程式碼、SDK、函式庫、字型、圖示及資料仍依各自適用的授權條款處理。

主專案採用 GPLv3 不代表所有第三方元件均已完成授權相容性及再散布審查。

|項目|範圍與版本依據|狀態及發行前動作|
|---|---|---|
|AviUtl ExEdit2 SDK|include/filter2.h、plugin2.h、module2.h 及外掛目標。版本 UNKNOWN|查原始 SDK 發行條款、標頭再散布與聲明；獨立版與外掛分別核對|
|Windows SDK、MSVC 與系統元件|CMake 中 GDI、WIC、Direct2D、DirectWrite、DWM 等平台連結|登記實際工具版本、依賴 DLL 與執行階段散布條件，不打包任意系統 DLL|
|測試及研究工具|本機 Python、NumPy、R survival 等，依 [數值紀錄](docs/research/STATISTICAL_VALIDATION.md)|研究驗證與應用程式依賴分列；散布工具、套件或資料前另核授權|
|參考開源程式|[版本與來源](docs/research/OPEN_SOURCE_REGISTER.md)|候選不等同採用。若採用再查鎖定 SHA、LICENSE、NOTICE、間接依賴及專利條款|
|圖片、字型、圖示|逐檔資產登錄 (`docs/development/inventory/assets.csv`, unavailable in this snapshot)，範圍見[盤點](docs/development/INVENTORY.md)|UNKNOWN 表示暫不列入公開包。另查程式內嵌圖示、系統字型與截圖內容，逐檔補作者、版本、權利來源、署名及再散布決定|
|資料與案例|[資料登錄](docs/research/DATASET_REGISTER.md) 及本機合成驗收案例|合成資料與公開網站資料分開審核，核對來源、隱私、原始授權及再利用條件|

[專利登錄](docs/research/PATENT_REVIEW_REGISTER.md) 仍需權利要求、家族與地區審查。未作 FTO 結論。
## h47Portable · 本機審查 · 2026-12-18

候選包逐檔與直接匯入表 (`docs/validation/h47R/kit_review.csv`, unavailable in this snapshot) 列出雜湊、來源和處置。執行檔由 MSVC x64 在本機產生，工具未打包 SDK、字型、額外 DLL 或第三方繪圖資產。仍須查間接元件、執行階段供應及散布條件、嵌入資源、原始碼權利鏈、三張截圖的可見內容，以及兩份合成練習之公開授權。完整盤點分開記錄於[清冊說明](docs/validation/RESTRUCTURE.md)，未簽核前僅供本機。
