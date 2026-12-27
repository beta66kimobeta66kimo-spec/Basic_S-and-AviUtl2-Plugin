# Contributing to Basic_S

Start with a small reproducible example and search existing issues. Discuss changes to method definitions, compatibility, architecture or dependencies before implementation. Send sensitive findings through [private reporting](SECURITY.md).

1. Work on a separate branch. Keep edits focused and preserve file encoding. Follow the [governance policy](GOVERNANCE.md) and [code of conduct](CODE_OF_CONDUCT.md).
2. Use synthetic inputs with documented provenance. For numerical changes, specify assumptions, missing-value policy, an independent reference, tolerance and failure cases. Follow the [scientific integrity policy](SCIENTIFIC_INTEGRITY.md).
3. Check affected paths. For code, include [Debug and Release results](BUILDING.md). For documentation, verify links and examples. For translations, identify the locale, window, DPI and original text.
4. In your pull request explain the impact, reproduction steps, checks performed, remaining gaps and rights to contributed material. Include sources and update affected documentation. Maintainers review compatibility, evidence and licensing before merging.

## Basic_S 貢獻規範 · Contributing Guidelines

## 1. 專案宗旨

Basic_S 是以統計分析、資料處理與科學視覺化為核心的開源軟體，致力於提供可靠、可維護、可擴充且具備研究可重現性的科學研究工具。

歡迎程式開發者、研究人員、學生及其他使用者參與專案。

## 2. 貢獻方式

- 回報程式錯誤與統計方法錯誤。
- 提出功能及架構改善建議。
- 改善使用者介面及操作體驗。
- 提供數值驗證、測試案例及研究資料。
- 改善文件、翻譯及操作教學。
- 提交原始碼修改。

## 3. 開發原則

- 遵守 [專案規約](CONSTITUTION.md) 及既有架構決策。
- 修改前確認目前版本、工作樹及[開發狀態](docs/FEATURES.md)。
- 採用漸進式開發，避免不必要的重構。
- 每個 Pull Request 應具有明確且獨立的目標。
- 不得任意破壞既有功能及資料相容性。
- 不得覆蓋其他貢獻者尚未整合的修改。
- 新增功能應同步更新相關文件。

## 4. 測試與驗證

提交程式修改前，應依變更範圍完成：

- 依照[建置指南](BUILDING.md)進行 Debug 與 Release 建置測試。
- 相關單元測試及回歸測試。
- 數值運算與統計結果驗證。
- 資料版本、缺失值及例外情況檢查。
- 專案保存、重開及相容性測試。
- UI 修改應提供實際執行畫面及操作驗證。

無法完成的測試須明確標記，不得將未驗證結果宣稱為已通過。

## 5. 科學研究品質

涉及統計方法、數學模型及科學演算法的修改，應說明：

- 理論來源及參考文獻。
- 方法假設與適用範圍。
- 數值精確性與已知限制。
- 獨立驗證方式及測試結果。

不得捏造實驗數據、測試結果或學術引用。

相關資料請參考：

- [科學方法參考文件](docs/scientific/README.md)
- [統計方法手冊](docs/statistics/README.md)
- [統計數值驗證紀錄](docs/scientific/README.md)

## 6. AI 輔助開發

本專案允許使用生成式 AI 輔助程式開發、文件撰寫、測試及研究。

貢獻者仍須對提交內容的正確性、安全性、授權相容性及品質負責。

具有實質影響的 AI 生成內容應於 Pull Request 中適當揭露。

不得直接提交未經審查的大量生成內容，亦不得將 AI 生成結果視為獨立的科學驗證。

## 7. 授權及著作權

提交至本專案的貢獻，原則上依專案適用的 [GNU GPL v3.0](LICENSE.txt) 授權提供。

貢獻者應確認其有權提交相關內容，並保留適用的第三方著作權及授權聲明。

除非另有明確協議，提交貢獻不代表將著作權移轉予專案維護者。

不得將無權再散布的程式碼、素材、個人資料或機密資訊提交至儲存庫。

新增第三方依賴前，應參考[第三方授權聲明](THIRD_PARTY_NOTICES.md)。

## 8. 審查及合併

維護者得依專案方向、技術品質、安全性、授權相容性及維護成本決定是否接受貢獻。

提出貢獻不代表保證合併。

本文件規範官方儲存庫的貢獻及審查程序，不限制使用者依 GPLv3 取得的權利。

## 9. 相關文件

- [專案首頁](README.md)
- [專案規約](CONSTITUTION.md)
- [社群行為準則](CODE_OF_CONDUCT.md)
- [安全通報](SECURITY.md)
- [建置指南](BUILDING.md)
- [開發者指南](docs/developer/README.md)
- [架構決策紀錄](docs/developer/README.md)
- [同步狀態](docs/FEATURES.md)
- [文件維護規範](README.md)
- [第三方授權聲明](THIRD_PARTY_NOTICES.md)
- [使用及研究指引](docs/user/USAGE_GUIDELINES.md)
- [授權全文](LICENSE.txt)

## Source candidate

For a source review, use the [checklist](docs/development/RELEASE_CHECKLIST.md). Report external fixture tests separately from the default suite.
