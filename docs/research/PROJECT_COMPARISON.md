# 桌面統計專案如何分離開發、教學和發行

2026-12-18 · H.Final · PUBLIC REVIEW REQUIRED · 比較目錄、官方文件入口及下載方式，未採用程式、資產或新依賴。下表版本是查閱頁標籤，和 Git 分支不一定對應。線上根目錄未指定固定 commit，SHA 均 UNKNOWN。沒有取得的授權細節、安裝包內部與 CI 執行結果均未推定通過。沿用[第三方登錄](OPEN_SOURCE_REGISTER.md)。

|ID / 查閱範圍|可觀察的安排|Basic_S 採用與捨棄|
|---|---|---|
|OSR-01 [JASP](https://github.com/jasp-stats/jasp-desktop) · [教學](https://jasp-stats.org/how-to-use-jasp/) 0.19.3 · [下載](https://jasp-stats.org/download/) 0.99.0|Desktop、Modules、Resources、Tests、security 分立，教學按問題選路，Windows MSIX 及 MSI 分列|以研究問題、輸入、判讀寫教學，附相容版本。現階段無簽章及安裝維護流程，保留本機攜帶版。|
|OSR-02 [jamovi](https://github.com/jamovi/jamovi) · [使用說明](https://docs.jamovi.org/) · [產品](https://www.jamovi.org/) 版本 UNKNOWN|client、server、docker、SECURITY.md，操作文件另連模組開發與翻譯|讀者分流及繁中優先，保留本機程式及交易，不為此拆伺服器。|
|OSR-03 [SciPy](https://github.com/scipy/scipy) · [1.18.0](https://docs.scipy.org/doc/scipy/)|benchmarks、doc、tools、LICENSES 分離，指南、參考和貢獻不同入口，Sphinx 生成|性能原始樣本與正確性測試分開，公式集中登錄。不增加 Python 科學套件作正式依賴。|
|OSR-04 [NumPy](https://github.com/numpy/numpy) · [2.5](https://numpy.org/doc/stable/)|benchmarks、doc、tools，使用者與 API 文件分立，另列建置指引|保留獨立數值比對與輸出慣例，暫不搬動原有可追溯測試資料或引入 Meson。|
|OSR-05 [R](https://www.r-project.org/) · [官方手冊](https://cran.r-project.org/manuals.html) · [R-devel 引用](https://stat.ethz.ch/R-manual/R-devel/library/utils/html/citation.html) · [非官方唯讀鏡像](https://github.com/wch/r-source)|分開教學、安裝、擴充與語言規格，引用包含實際版本。鏡像 doc、src、tests，官方 SVN 本次無法讀取|軟體引用和演算法文獻並存，不替尚未公開的版本虛構 DOI。|
|OSR-06 [ParaView 鏡像](https://github.com/Kitware/ParaView) · [6.2.0](https://docs.paraview.org/en/latest/)|Clients、Plugins、Qt、Remoting、Testing，從載入資料到視圖、選取與儲存，另有記憶體檢查|先教完整操作流，再講機制。未採用遠端、插件及 Qt 架構。|
|OSR-07 [VTK 鏡像](https://github.com/Kitware/VTK) · [文件](https://docs.vtk.org/en/latest/) 含 9.7 條目|Common、Rendering、Testing、ThirdParty、CMake 及文件建置與發行程序|保留計算與繪製邊界，隔離建置樹。尚未選定三維後端。兩個 Kitware GitLab 頁未能讀取。|
|OSR-08 [Blender 官方鏡像](https://github.com/blender/blender) 版本 UNKNOWN|build_files、release、source、tests、tools 與 doc，連到獨立手冊。手冊本文本次未取回|區分維護工具與交付內容，授權逐檔審。未搬動編譯單元或仿製手冊。|
|OSR-09 [LibreOffice 鏡像](https://github.com/LibreOffice/core) · [指南](https://books.libreoffice.org/en/) · [下載](https://www.libreoffice.org/download/) 26.8.3 Windows x64|desktop、helpcompiler、helpcontent2，工具別手冊與平台發行入口|單獨產出使用者目錄與本機說明，無需引入多倉庫編譯器。|

## 採用決策

保留 src、include、tests 與現有 CMake 邊界。tools 放維護工具，docs/research/benchmarks 保留資料與實驗脈絡，避免破壞命令與路徑。以 [使用者](../user/README.md)、[科學](../scientific/README.md)、[開發](../developer/README.md)、[研究](README.md)、[內部](../internal/README.md) 分流。發布以清單生成，排除 Git 與研究紀錄。手冊的每個範例都有機器可讀輸入。檢查時比對方法 ID、相對連結、範例雜湊和套件實際內容，再由使用者核准公開權利。Markdown 為主，英文採相同路徑加語言前綴、同步版本及截圖狀態，缺譯回到繁中。HTML 可從同一來源產生，PDF 需檢查中文字型、換頁與公式。內建說明日後只連固定主題，現階段不加新的網站或瀏覽器依賴。
