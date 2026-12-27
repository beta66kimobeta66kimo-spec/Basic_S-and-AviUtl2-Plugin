# Public dataset register — Phase F

> Historical attribution only. External datasets and extracts are excluded from this source candidate.

Access: 2026-12-03–04 Asia/Taipei. Intermediary: [政府公開資料查詢入口](https://data.suhwanjan.com/). The website states that it reorganizes public NHI/FDA government snapshots under Taiwan's Government Open Data License; it explicitly says it is not an official service. This study does not independently authenticate every snapshot against original government records.

Attribution: 衛生福利部中央健康保險署／食品藥物管理署公開資料；經 data.suhwanjan.com 整理之快照；研究用 CSV 由 Basic_S Phase F 測試程式轉換。依網站標示及 [DATA-LICENSE-TW](https://data.gov.tw/license) 保留來源／版本與顯名，不宣稱政府認可本研究。資料真實性、醫療意義及即時性不由 round-trip 測試保證。

| ID | Retrieved object / scope | Data observations / test |
|---|---|---|
| DATA-SITE-01 | `https://data.suhwanjan.com/`, local `research/data_engine_phase_f/raw/site.html` | UTF-8 Traditional Chinese HTML; loads JavaScript JSON literals, exposes BOM UTF-8 CSV export; snapshots, official redirects and pending cards coexist. Not a uniform downloadable database/API |
| DATA-F01 | `data.js?v=20260621`, SNAP.slowscript; dataset label 18598; chronic prescription ratio, Taoyuan hospital snapshots; period labels 24Q4–26Q1 | 204 hospital-period observations, 5 missing values. Hospital names strings, quarter labels preserved verbatim, numeric lexemes parsed with Decimal, explicit valid/missing status |
| DATA-F02 | Same file, SNAP.nurse | 66 hospital-period observations, no missing entries in selected snapshot. Same independent CSV/SQLite verification |
| DATA-F03 | Same file, PRICE.selfpay; dataset label 127335 | All 3,267 source rows; hospital/category/product name/fee; quotes and Chinese text; 2 empty fields. Preserve fee string rather than guessing all entries are simple decimal prices; per-column missing sidecars distinguish absent values from empty strings |
| DATA-PENDING-DRUG | `data_drug.js?v=20260621` (site labels NHI drug dataset 23715) | Download aborted by explicit 15 MB cap, curl exit 63; no fabricated substitute or partial-file measurements. Actual file contents/row count/encoding unverified |

`data.js` actual downloaded bytes: **933,307**. SHA-256 `b17c64f3169ec8e161e96f3a3c339f95ca48f5a73cf37366bf09b5bfa54ed164`. Its version query is a website version hint, not proof that every observation was updated that day. Inventory found SNAP (4 series), KPI (11 groups), PRICE (2 groups), CANCER (row records) and KPI_ORDER. No external JS was executed; `json.JSONDecoder.raw_decode` parsed only literals after declarations.

## Compatibility evidence

Run `python docs/research/dataset_probe.py`. Results/hashes: benchmarks/public_data/report.json (historical reference); full selected CSVs and SQLite probe database in the same directory. SQLite 3.50.4 is preinstalled via Python, source ID recorded in JSON, no new dependency installed.

- Complete selected tables exported and reimported through Python's standard CSV reader/writer; exact field/string/status equality checked, including Chinese/quoting.
- Three independent tables stored in one SQLite file; close/reopen checks every cell, not just counts. Native database transaction edit/rollback verified.
- JSON numbers parsed as Decimal; quarter labels are not guessed dates, percentages retain metadata context. This probe deliberately retains lexical values and missing sidecars; it is **not** proof that Basic_S already supports arbitrary decimal/identifier types.
- Hospital names are potential linking labels, **not verified stable foreign keys**. Future multi-table import needs official institution IDs and explicit relationship validation. Price records are not linked to clinical outcomes.
- Pure-data management is demonstrated independently of charts in the probe. No claim that production DatasetRegistry/ProjectSerializer/UI imported these records. Formal Basic_S CSV import, typed editing, project save/open and exact export remain integration acceptance cases.
- Not evaluated: source API pagination, 15 MB+ drug files, malformed encodings, medical interpretation, full temporal normalization, every site's dataset/license lineage. Synthetic performance fixtures are BENCH-F01/F02 and are never labeled as website observations.

## DATA-G04 — user-supplied local import acceptance file

`Basic_S_Test_100000.csv`, located in the user's Downloads directory; 6,697,147 bytes, 100,000 records × 12 columns. SHA256 `1DD3FA4B622DFDFA1391F6D477CB68436C045DEEF0F7FD8E888296FBC7DF5B5F`. Used locally for BENCH-G03 on 2026-12-05/06. Origin beyond user supply and redistribution license are not established; do not describe it as a public clinical dataset or redistribute it. No external upload or source-control copy was made. See `benchmarks/phase_g/IMPORT_README.md` for measured scope, exact-type policy and limitations.

## H-ONS-24 · National life tables, UK

UK Office for National Statistics. 2026-12-10 edition, retrieved 2026-12-12. [Landing page](https://www.ons.gov.uk/peoplepopulationandcommunity/birthsdeathsandmarriages/lifeexpectancies/datasets/nationallifetablesunitedkingdomreferencetables) · [XLSX](https://www.ons.gov.uk/file?uri=/peoplepopulationandcommunity/birthsdeathsandmarriages/lifeexpectancies/datasets/nationallifetablesunitedkingdomreferencetables/current/nltuk198020233.xlsx). Contains public sector information licensed under the [Open Government Licence v3.0](https://www.nationalarchives.gov.uk/doc/open-government-licence/version/3/). SHA256 C4C4446248F4F38C3F9C8B2D0E46E6DC394E1C26F7748D270FC38ACC4B068787. Local workbook build_pr120/ons.xlsx. Current URL may rotate. Preserved source cells (historical reference) and [extraction script](benchmarks/phase_h/extract-ons.ps1), sheet5 UK males 2022–2024 A7:F107 XML values, ASCII space-separated, no header or imputation. Order age (years), mx (deaths/person-year), qx (conditional probability), lx and dx (persons), ex (years). No private records.

H8-EPI2 · 2026-12-15. Local synthetic fixtures in benchmarks/phase_h/h8Epi. epi.csv 120 artificial rows repeating binary outcomes in two arms. standard.csv 120 artificial distinct strata with counts, time and external weights or rates. GUI fixtures differ from the 40-row deliberately heterogeneous fixture in StatisticalEngineTests. No patient observations. No independent clinical validation. Check project and PNG metadata before publication.

2026-12-16 · hConsolidatedBoard · H-MAT-01 fixtures in benchmarks/phase_h/maturity. A.csv synthetic 120-row model exercise with unique whitespace notes. B.csv synthetic 120-row regression/survival exercise. C.csv synthetic 120-row stratified binary exercise. board.csv synthetic 100000 by 12 stress input. No clinical origin. cases.R, A/B/C.ps1 and README.md describe roles and limits. No public release rights inferred.
