# Open source release readiness · HOLD

## h47Hygiene · 2026-12-18

RC47b 20 個檔案清冊及 47 方法既有證據保留。私人清單與機器路徑不隨版。專案授權、第三方資產、歷史私密資訊、其他機器與可公開案例審查仍未解除。公開 HOLD。 [維護紀錄](INVENTORY.md)


## h47Closure · 2026-12-18 · 僅本機候選

- 本機已驗 RC47b 20 檔、雜湊、[文件及專案案例](../validation/RC47.md)、獨立建置及雙組態回歸。保留先前盤點，未授權公開。候選包刻意未含完整開發紀錄、暫存截圖及未核定資產。
- RELEASE GATE 仍有正式開源授權選擇、第三方素材與字型來源、Microsoft runtime 再散布、相依及 NOTICE、[專利初審](../research/PATENT_REVIEW_REGISTER.md)、歷史 blob 與私人路徑、合成案例公開權利、乾淨異機與 CI 驗收。每項由維護者審核、記錄範圍與同意後才可解除。局部掃描不能取代正式審查。
- 歷史建置按既有清單核對備份與復原後再另案決定，不清除。含使用者路徑之圖片留在本機，勿把整個證據目錄當作發布資產。實機流程從 [M01–M11](../validation/MANUAL_ACCEPTANCE.md) 開始。


Local snapshot 2026-12-15. [Inventory](../research/benchmarks/phase_h/h5DesignQR/inventory.csv) uses mutually exclusive buckets. Build directories include generated intermediates. Images and data candidates need provenance review. 169 extra equal-content occurrences sampled by SHA-256 for same-sized non-build files 4 KiB–8 MiB. No deletion implied. 49 small text files match local user paths. A limited token pattern check and historical filename check found no matches. Historical blobs, binaries, images, ignored files and all secrets are NOT cleared for publication.

- [ ] Owner chooses license and confirms rights. No root license found. Review AviUtl SDK redistribution, fonts, assets and dependencies separately from research citations.
- [ ] Allowlist synthetic fixtures with documentation. Hold user CSV, captures, paths, project files and logs for review. Audit full Git history before public visibility.
- [ ] Restore test on an isolated clone after authorized source commits. CMake ≥3.20, C++20, Windows SDK/MSVC, host SDK and encoding checks. Eliminate assumptions about machine-specific plugin destination. Do not deploy during verification.
- [ ] Root README in English and Traditional Chinese, BUILD, CONTRIBUTING, SECURITY, CI and signed/checksummed release packaging require work. No official artifact published.
- [ ] Freeze file hashes, separate reproducible builds from evidence, then only with approval copy archival candidates to dated storage, verify checksums, test restore and keep originals until approved. Keep build_pr120 active. No moves or cleanup now.
- [ ] Preserve previous work by reviewing path-level and hunk-level deltas against h5MatrixGroup. Separate numerical code and tests, native UI, sanitized evidence and release documentation. No blanket staging.

## 2026-12-15 · h6Model · HOLD

Read-only inventory delta via git ls-files and git ls-files --others --exclude-standard. During the build 669 tracked files, none beginning build, 2014 untracked including 944 beginning build. Counts vary as evidence is generated. Reviewed .md/.rst/.bib for Windows Users paths and email-like patterns. 0 of 36 tracked documents matched either. 2 of 35 untracked matched paths (PHASE_G_CROSS_WORKSPACE_AUDIT.md and phase_g/IMPORT_README.md). Sanitize publication copies only. 13 untracked docs reference build_pr120. No tracked file named LICENSE or NOTICE in scan. Seven untracked candidate license snapshots under docs/research/sources are research inputs, not proof of redistribution rights. Compare actual linked DLLs, fonts, assets and test data to permissions before packaging. Full history, screenshots, binary metadata and secrets not cleared.

|Class|Policy before any change|
|---|---|
|Active Build|Keep build_pr120 in place. Probe scripts depend on this name.|
|Historical Build|Review earlier ~27.6 GB combined build inventory against active targets. Snapshot relative paths and SHA-256, copy eligible inactive builds to private archive and test restore first.|
|Required Test Evidence|Preserve all original CSV, logs, fixtures, mathematical references and screenshots with producing revision and scripts.|
|Generated Artifacts|Identify reproducible intermediates through a clean build. Compare 169 prior duplicate candidates by content and consumer paths, never auto-deduplicate.|
|Public Documentation|Prepare reviewed bilingual guides, build, contribution and security policy in separate release tree only after license decision.|
|Internal Development Records|Keep local sync, machine paths and raw captures private. Prior broader scan found 49 path-bearing text files.|
|Unknown Dependencies|Hold in place until owner, rights, clean CI build, test replay and restore are verified.|

No archival, deletion, staging or release performed.

**h47Portable · 2026-12-18 · HOLD** · [套件驗證與發布門檻](../validation/RESTRUCTURE.md)。候選包只限本機評估。待定正式授權、歷史 Git 物件和私人資訊、圖像與字型權利、C++ 執行階段、繁英文件對齊、範例授權、異機安裝及最終簽署。不得以檔名掃描取代內容審核。

h7CoxBatch · HOLD. Include new local model sources in eventual reviewed manifest. Retain synthetic .bspj, raw CSV, logs and images privately for replay. Check paths and GUI captures before any public packaging. No licensing decision or cleanup performed.

2026-12-15 · h8EpiNative · HOLD. See CURRENT_STATUS for tested binary and required untracked sources. Synthetic epi.csv and generated fixtures are candidates for separate public test packs. Review screenshots, .bspj records, embedded file paths, logs and earlier history for privacy before distribution. Keep prior builds in place. License decision, third-party inventory, clean checkout build, bilingual contributor and security documentation, publication and archive approval remain open. No repository publication.

2026-12-15 · h8EpiConsolidated · HOLD. [Read-only sample](../research/benchmarks/phase_h/h8Epi/inventory.json) during incremental builds, 27,954,608,759 bytes across three build trees. 295 duplicate occurrences among same-size nonbuild 4 KiB–8 MiB files hashed, 90 local path matches in selected text files, 1034 image/font candidates. Historical object name screen only, zero hits, no historical content clearance. Preserve active build_pr120. After approval, copy inactive build and private evidence to dated external storage with relative paths and SHA256 manifest, verify full restore before considering separate removal. Audit third-party license and provenance, scrub private paths from export copies, inspect historical blobs and archive contents, check clean Windows build from reviewed source manifest including new inl files. Confirm synthetic fixtures separately from CSV downloads. No moves, deletes, published repository or license decision.

2026-12-16 · hConsolidatedBoard · HOLD. Read-only inventory.py and release-review.csv in ../research/benchmarks/phase_h/maturity classify 669 tracked and 2857 other nonignored files at snapshot. 1301 image/font candidates by extension, zero tracked and zero separate image/font files inside build_pr120/Release. Seven research license snapshots and 38 private-path candidates all untracked (selected text extensions below 4 MB, not comparable with earlier broader count). 117 build outputs do not constitute a release manifest. Explicit public asset allowlist empty pending approval. Candidate public fixtures A/B/C.csv synthetic only. Keep local logs, projects, screenshots and binary metadata private until reviewed. linked.txt lists Windows, UCRT and MSVC imports. Verify VC runtime availability and redistribution, SDK and font rights, dynamically loaded and embedded content, historical blobs, sensitive paths, contributor and security documents and bilingual instructions. R, survival and innoextract are verification tools only. Preserve active build. After authorization copy inactive builds to separate dated archive, compare SHA256 plus relative paths and verify restoration. Rebuild on a clean Windows host from reviewed tracking manifest including all inl/test sources, Windows SDK, MSVC C++20 and CMake, CTest both configurations and run an isolated startup/roundtrip before any publication. No license selected or repository changes for release.

## 2026-12-16 · hGridBoardTrace

Local builds and regressions passed. Distribution still blocked. Verify the source manifest includes include/Application/GridSelection.h and src/Standalone/GridSelection.inl (untracked), run a clean checkout build before packaging. Keep interaction logs, native captures, synthetic projects and personal paths out of public bundles pending review. Opt-in BASICS_BOARD_TRACE must be unset for normal distribution. Prior license choice, third-party rights, history/private paths, bilingual instructions, public case clearance and reversible build archive work remain open. No license or public release authorization inferred. Recheck selection integrity and unresolved [performance matrix](../research/benchmarks/phase_h/maturity/interaction/README.md).

## 2026-12-16 · hPageLifecycle

Keep release HOLD. ResearchPageJob.h and previously untracked dependencies including DashboardPanel.inl, ResearchPad.inl, GridSelection.inl and range tests require source inclusion review before clean builds. Verify release manifest, transitive asset rights, formal license decision, bilingual guidance, local and historical private paths, isolated clean machine, public fixtures and reversible archive. Do not package local traces, synthetic session files or screenshots by default. No Git history rewrite, public release, license assignment or asset removal. Local build success cannot establish clean-build or distribution readiness.

## 2026-12-16 · hMapRail

Release HOLD. Verify inclusion of currently untracked map sources, inlines, tests, build inputs and existing shared modules in an isolated checkout before packaging. Confirm reference-image redistribution rights before publication. Keep machine-local paths, logs and private assets out of public artifacts. Maintain license, third-party inventory, Git history privacy, clean build, public fixtures and archive/recovery blockers. Physical keyboard and input methods, multi-DPI, focus, existing projects, long-term stability and final visual sign-off pending. No license or publication action.

[Map review](../design/MIND_MAP_FLOATING.md) · [Native evidence](../research/benchmarks/phase_h/maturity/mindmap/README.md) · [Retained performance issues](../research/benchmarks/phase_h/maturity/interaction/README.md)


## 2026-12-16 · hMapFlow

hMapFlow release HOLD. Local Release SHA-256 A633379E2E0C50C18183C77BBFEC2DE53C14C996089596FBED13588BD2163E72. Both regression configurations passed in the working tree only.
- Confirm project license with owner. No tracked LICENSE filename identified. Verify redistribution notices for embedded assets, fonts, dependencies and design references. Zero matching standalone image/font paths among 669 tracked entries does not clear untracked or packaged resources.
- Narrow tracked Windows user-path scan returned no matches. Audit history, ignored/untracked evidence, logs containing local paths and screenshots separately before sharing. Retain the wider inventory and quarantine private evidence from distribution.
- Identify required untracked headers/tests, reproduce from clean source on Windows, compare packaged resources, verify public fixture permissions and restore a build archive before any cleanup. No publication or archive move.

## 2026-12-16 · h9PcaSample

Release HOLD. New local build SHA-256 32177881B75BA12113E991FE8F3DD4FCE4111D2D0B000AC86B4058841642C200. No production numerical library added. Ensure untracked .inl, headers, sources, fixtures and test runners are in a future authorized clean build manifest. Recreate synthetic CSVs with h9fixtures.py rather than shipping local paths or raw screenshots. Existing license choice, third-party assets, privacy and history inspection, historical build archive/restore rehearsal, public examples and pristine build verification remain pending. No release or license action.

### h9ClusterBridge · 2026-12-16 · HOLD
Candidate public scope includes verified PCA operations and experimental Lloyd subject to native checks. Exclude hierarchy and Phase I. Confirm owner license decision, third-party artwork/fonts and redistribution terms, personal paths in logs, Git history review, historical build archive with restore drill, full tracked source manifest including new headers/inls, bilingual clean-checkout instructions and CI build, reproducible public synthetic cases. Keep machine-specific logs local pending privacy review. Document 128 MiB import limit, 256 MiB project limit and older-reader risk above 128 MiB. No release authorization.

### 2026-12-16 · Intellectual property gate · HOLD
- [ ] Review each shipped implementation against [PATENT_REVIEW_REGISTER](../research/PATENT_REVIEW_REGISTER.md) in target territories. Capture family, current claims, maintenance, term, design comparison, reviewer, date and disposition. Exclude unresolved high-risk implementations from public artifacts, including compiled optional features. Hold only affected integration pending documented clearance, applicable license or reviewed alternative.
- [ ] Check [OPEN_SOURCE_REGISTER](../research/OPEN_SOURCE_REGISTER.md) against the package manifest including exact versions, third-party notices, copied code, shader, font and asset rights. Verify redistribution and patent scope independently. Recheck on version, territory, feature or packaging changes. No license selection or publication authorized.
- [ ] Verify backward reader behavior for Crop and large projects. Recheck physical IME, prolonged interaction and connector selection reliability before making UI stability claims.

### hFinalViewsVerified · 2026-12-17
HOLD。Release 屬本機驗收產物。正式授權待權利人決定，逐版本第三方 NOTICE、圖像與字型、R3D 家族獨立請求項與地域狀態仍 REVIEW REQUIRED。排除私人路徑及測試紀錄，另查 Git 歷史、公開合成案例清單、歷史建置雜湊與復原演練、乾淨環境及 CI。現有增量建置不作乾淨建置證據。未發布。 [驗收表](../research/PHASE_H_FINAL_ACCEPTANCE.md)

### hExplorer47 · 2026-12-17

本機 build_pr120 兩組 105/105 僅為增量工作樹驗證。待確認正式授權、資產與第三方再散布、專利與來源、Git 歷史及私人資訊、獨立乾淨建置與 CI、公開案例及封存復原。hx 系列含個人路徑、電腦畫面及本機專案，未核准散布。不得將本機 Release 當作公開發行。 [驗收與續作](../research/PHASE_H_FINAL_ACCEPTANCE.md)。Phase H CONDITIONAL，公開發布及 Phase I HOLD。

### hExplorer47Step · 2026-12-17

hxStepTestsRelease 105/105、hxStepTestsDebug 105/105。47 入口截圖與效能為前一增量版，最終版補驗 ICIA。*.log 依 .gitignore 僅留本機，對外散布前須另行審查。 [驗收](../research/PHASE_H_FINAL_ACCEPTANCE.md)。Phase I 及公開發布 HOLD。

### hConsolidate47 · 2026-12-18

[本機核查](INVENTORY.md) 已完成工作樹首次完整內容盤點與相同內容分組。[重建](../../BUILDING.md) 使用含未提交檔的 731 個建置及測試輸入，逐檔比對與快照相符。已完成同機新目錄 x64 驗證，仍須以整理後的受控來源清單在另一台乾淨電腦驗證。既有 Git HEAD 不代表本次驗收內容。C4819、MSB8029 與編譯器覆寫旗標警告皆需在乾淨建置時再檢查。見 [測試](../validation/CONSOLIDATION.md)。

發布 HOLD。仍缺正式授權決定、[第三方及資產逐項許可](../../THIRD_PARTY_NOTICES.md)、專利及家族覆核、圖檔與二進位私密內容、歷史完整敏感資訊審查、可公開研究資料清單、Git 未追蹤來源整理、封存還原演練與發行封裝清單。新測試原生截圖含檔案和視窗資訊，先作內部證據。保留 build/verified-h47/Release 及正在使用的 build_pr120。禁止依歷史候選目錄整批清除。

### h47Portable · 2026-12-18

[逐檔來源與相依性](../validation/h47R/kit_review.csv)。本機 19 檔候選版、同機重定位及兩種 105/105 完成。封存 SHA 與 Restore 預演完成。授權、專利家族、間接依賴、第三方資產與截圖、歷史敏感資訊、異機乾淨建置、未追蹤必要檔、實際對外版本範圍及發布核准仍未完成。見[發布矩陣](../validation/RESTRUCTURE.md)。
