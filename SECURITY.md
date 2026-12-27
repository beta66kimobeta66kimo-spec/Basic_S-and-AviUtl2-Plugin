# Report a security issue

Basic_S is in development with no promised support window. The discontinued AviUtl2 plug-ins are outside active maintenance.

Use [GitHub Security Advisories](https://github.com/beta66kimobeta66kimo-spec/Basic_S-and-AviUtl2-Plugin/security/advisories) if private reporting is enabled. Otherwise ask a verified maintainer for a private channel before sending details. Keep exploit details, personal data, research records and memory dumps out of public issues.

Privately include the commit or version, OS, impact, minimal sanitized steps and expected and observed behavior. Include file handling, unauthorized access and data integrity issues such as stale results presented as current. Reserve public issues for ordinary non-sensitive defects.

## Basic_S 安全政策 · Security Policy

## 1. 支援狀態

Basic_S 目前仍處於開發階段，尚未承諾長期支援版本或固定安全更新期限。

已停止維護的 AviUtl2 外掛不屬於目前主要維護範圍。

相關版本資訊請參考[版本紀錄](CHANGELOG.md)。

## 2. 安全問題範圍

本專案關注以下類型的安全及完整性問題：

- 記憶體安全漏洞。
- 惡意檔案及資料輸入。
- 未經授權的資料存取。
- 個人資料與研究資料外洩。
- 專案檔案損毀。
- 統計計算與數值運算重大錯誤。
- 資料版本錯置或過期結果被誤認為最新結果。
- 可能造成重大錯誤研究結論的程式缺陷。

## 3. 漏洞通報

若已啟用 GitHub 私密漏洞通報功能，請優先透過 [GitHub Security Advisories](https://github.com/beta66kimobeta66kimo-spec/Basic_S-and-AviUtl2-Plugin/security/advisories) 進行通報。

若尚未啟用，請透過已確認的維護者聯絡管道詢問安全通報方式。

請勿於公開 Issues 中提交未修復漏洞的敏感細節、真實個人資料、研究機密或完整記憶體傾印。

一般非敏感程式錯誤可透過 [GitHub Issues](https://github.com/beta66kimobeta66kimo-spec/Basic_S-and-AviUtl2-Plugin/issues) 回報。

## 4. 通報內容

建議提供：

- Basic_S 版本或 Commit SHA。
- 作業系統及執行環境。
- 問題描述及重現步驟。
- 最小化且去識別的測試資料。
- 預期結果與實際結果。
- 可能造成的影響。

## 5. 科學數值錯誤

若發現可能影響研究結果的重大統計或數值錯誤，應保留原始資料及分析紀錄，並停止將受影響結果作為已驗證結論使用。

修正時應提供獨立驗證、回歸測試及受影響版本說明。

相關驗證方式請參考[統計數值驗證紀錄](docs/scientific/README.md)。

## 6. 安全修復

維護者將依問題嚴重程度、影響範圍及可重現性安排修復。

安全修復應盡可能記錄受影響版本、修正內容及必要的資料恢復建議。

目前不保證固定回應時間或修復期限。

## 7. 免責聲明

Basic_S 依 [GPLv3](LICENSE.txt) 提供，不附帶任何超出適用法律或明確書面承諾的擔保。

本政策不構成額外的軟體授權限制。

## 8. 相關文件

- [資料與隱私](docs/user/PRIVACY.md)
- [已知限制](RELEASE_NOTES.md)
- [使用及研究指引](docs/user/USAGE_GUIDELINES.md)
- [貢獻規範](CONTRIBUTING.md)
- [授權全文](LICENSE.txt)

## Source candidate

Online authorization and model inference are disabled in this candidate. Use synthetic examples for issue reports. Never attach login responses, browser URLs, research projects or unredacted crash reports.
