# Third-party software and data

[GPLv3](LICENSE.txt) covers Basic_S. Review each component separately before redistribution.

- See the SDK notices below for the archived AviUtl ExEdit2 headers. Check the source and notices of each legacy binary separately. Verify Microsoft runtime redistribution against the actual package.
- Distinguish Python, NumPy and R validation tools from shipped code. The [open-source register](docs/research/OPEN_SOURCE_REGISTER.md) includes research candidates. Confirm actual inclusion, transitive licenses, notices and source obligations for each package.
- [Study.csv](docs/user/images/showcase/Study.csv) is synthetic. Review screenshot contents, fonts, icons and any models separately. Unknown rights block inclusion.
- The [dataset register](docs/research/DATASET_REGISTER.md) credits Taiwan's National Health Insurance Administration and Food and Drug Administration. Phase F converted snapshots via data.suhwanjan.com into nurse.csv, selfpay.csv and slowscript.csv. Preserve attribution and versions. Verify against original sources and the Taiwan Government Open Data License before redistribution. No government endorsement or clinical accuracy is implied.

## 第三方授權與著作權聲明 · Third-Party Notices

Basic_S 自身採用 [GNU GPL v3.0](LICENSE.txt) 授權。

第三方程式碼、SDK、函式庫、字型、圖示及資料仍依各自適用的授權條款處理。

主專案採用 GPLv3 不代表所有第三方元件均已完成授權相容性及再散布審查。

|項目|範圍與版本依據|狀態及發行前動作|
|---|---|---|
|AviUtl ExEdit2 SDK|include/filter2.h、include/plugin2.h、include/module2.h。依 2026-06-28 封存版比對|下附 MIT 原文。三份標頭依 SDK 條款散布，外掛成品及其他程式另核。|
|Windows SDK、MSVC 與系統元件|CMake 中 GDI、WIC、Direct2D、DirectWrite、DWM 等平台連結|登記實際工具版本、依賴 DLL 與執行階段散布條件，不打包任意系統 DLL|
|測試及研究工具|本機 Python、NumPy、R survival 等，依 [數值紀錄](docs/research/STATISTICAL_VALIDATION.md)|研究驗證與應用程式依賴分列；散布工具、套件或資料前另核授權|
|參考開源程式|[版本與來源](docs/research/OPEN_SOURCE_REGISTER.md)|候選不等同採用。若採用再查鎖定 SHA、LICENSE、NOTICE、間接依賴及專利條款|
|圖片、字型、圖示|逐檔資產登錄 (`docs/development/inventory/assets.csv`, unavailable in this snapshot)，範圍見[盤點](docs/development/INVENTORY.md)|UNKNOWN 表示暫不列入公開包。另查程式內嵌圖示、系統字型與截圖內容，逐檔補作者、版本、權利來源、署名及再散布決定|
|資料與案例|[資料登錄](docs/research/DATASET_REGISTER.md) 及本機合成驗收案例|合成資料與公開網站資料分開審核，核對來源、隱私、原始授權及再利用條件|

[專利登錄](docs/research/PATENT_REVIEW_REGISTER.md) 仍需權利要求、家族與地區審查。未作 FTO 結論。
## h47Portable · 本機審查 · 2026-12-18

候選包逐檔與直接匯入表 (`docs/validation/h47R/kit_review.csv`, unavailable in this snapshot) 列出雜湊、來源和處置。執行檔由 MSVC x64 在本機產生，工具未打包 SDK、字型、額外 DLL 或第三方繪圖資產。仍須查間接元件、執行階段供應及散布條件、嵌入資源、原始碼權利鏈、三張截圖的可見內容，以及兩份合成練習之公開授權。完整盤點分開記錄於[清冊說明](docs/validation/RESTRUCTURE.md)，未簽核前僅供本機。

## Distribution and source access · 散布及原始碼

Keep this file with source copies. Include the applicable notices below with each binary containing substantial portions of the SDK or DirectXMath, including separately downloaded plug-ins. Provide the [GPLv3 text](LICENSE.txt) with GPL-covered copies and identify the corresponding source and build instructions for each binary at its download location.

For the Windows standalone BasicS.exe with SHA-256 `c41ec3909dc609f07339e2835dd46df74fc613db8b4d1ae5f878d712d713358f`, see the [source tree at 1f296d5](https://github.com/beta66kimobeta66kimo-spec/Basic_S-and-AviUtl2-Plugin/tree/1f296d5da44bd1d04ed66f2c8dec9f7fc4ca8ce8) and [build instructions](https://github.com/beta66kimobeta66kimo-spec/Basic_S-and-AviUtl2-Plugin/blob/1f296d5da44bd1d04ed66f2c8dec9f7fc4ca8ce8/BUILDING.md) for the BasicSStandalone target. This reference applies only to that executable, not to the two legacy plug-in binaries.

散布原始碼時請保留本文件。含 SDK 或 DirectXMath 實質內容的二進位副本，包括分開下載的外掛，須隨附各自適用的聲明。GPL 涵蓋的副本應隨附授權全文，並於下載處明示各自的對應原始碼及建置方式。上列來源僅對應指定雜湊的獨立版。

## Nursing workforce data · 護理人力資料顯名

衛生福利部中央健康保險署 [2026] [近5年特約醫院執業登記及報備支援護理人員人數](https://data.gov.tw/dataset/174661)（174661，民國115年10月桃園市快照）。此開放資料依政府資料開放授權條款 (Open Government Data License) 進行公眾釋出，使用者於遵守本條款各項規定之前提下，得利用之。[政府資料開放授權條款第1版](https://data.gov.tw/license)。

Basic_S converted the October 2026 Taoyuan snapshot of National Health Insurance Administration dataset 174661 from the [intermediary](https://data.suhwanjan.com/) (`data.js?v=20260621`, SNAP.nurse) to [nurse.csv](docs/research/benchmarks/public_data/nurse.csv). The 66 rows are two counts for each of 33 hospitals. The query string is a resource identifier, not an observation date. The government license covers the underlying open data. No additional rights in third-party material or endorsement are implied.

## AviUtl ExEdit2 SDK and DirectXMath notices

The following notices accompany the legacy plug-in sources. The three headers above match the [author’s SDK](https://spring-fragrance.mints.ne.jp/aviutl/) archive dated 2026-06-28 after accounting for line endings, an added cstdint include in filter2.h and comment encoding changes in module2.h. The date identifies the archive used for comparison. It is not an upstream release number. Preserve these notices with copies or substantial portions of the respective software. The host application is separate.

以下保留舊外掛所用 SDK 的授權及 SDK 隨附的 DirectXMath 聲明。日期為比對用封存版日期，未涵蓋宿主程式，也未將第三方檔案改授 GPLv3。

~~~text
---------------------------------
AviUtl ExEdit2 Plugin SDK License
---------------------------------

The MIT License

Copyright (c) 2025 Kenkun

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
~~~

~~~text
- DirectXMathのライセンス -

        MIT License

        Copyright (c) Microsoft Corporation.

        Permission is hereby granted, free of charge, to any person obtaining a copy
        of this software and associated documentation files (the "Software"), to deal
        in the Software without restriction, including without limitation the rights
        to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
        copies of the Software, and to permit persons to whom the Software is
        furnished to do so, subject to the following conditions:

        The above copyright notice and this permission notice shall be included in all
        copies or substantial portions of the Software.

        THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
        IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
        FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
        AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
        LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
        OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
        SOFTWARE
~~~
