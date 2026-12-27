# Source review checklist · 原始碼審查

This checklist is a review aid. A check requires evidence for the exact proposed tree.

- [ ] Match all repository paths and content hashes against the approved list. Check tracked files, Git metadata and automated publishing jobs.
- [ ] Exclude credentials, personal data, local diagnostics and external datasets without redistribution rights. Inspect images and embedded metadata.
- [ ] Preserve [GPLv3](../../LICENSE.txt) and [third-party notices](../../THIRD_PARTY_NOTICES.md). Review each included dependency, asset and fixture.
- [ ] Follow the [build guide](../../BUILDING.md) from a new directory. Record Debug and Release test counts, missing fixtures and intermittent failures separately.
- [ ] Reproduce the [worked example](../getting-started/README.md) and confirm offline operation, saved project reopening and unavailable online actions.
- [ ] Review the [feature matrix](../FEATURES.md) and [limitations](../../RELEASE_NOTES.md). Obtain separate authorization before publication or any binary distribution.

維護者須核對核准的路徑與雜湊、既有追蹤內容、歷史及自動部署設定。個資、授權未定的素材及外部資料均應排除。保留原授權與第三方聲明。分組驗證乾淨建置、離線操作、專案重開及科學算例，另記間歇性失敗。合併和正式發行須分開審查。
