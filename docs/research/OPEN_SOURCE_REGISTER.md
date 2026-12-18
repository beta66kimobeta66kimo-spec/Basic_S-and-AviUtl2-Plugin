# Open-source register

Metadata/license retrieval: 2026-12-03 Asia/Taipei; documentation review continued 2026-12-04. Machine-readable responses and actual license text: [sources/](sources/). `collect_sources.py` makes public read-only requests. No candidate library was installed or added to Basic_S. Release labels below were discovered separately; the inspected HEAD SHA is **not claimed to be that release**. References concern official docs and license files, not a source-code audit of each engine.

| ID / repository | Inspected version / full commit SHA | Release metadata observed | License verified / actual reference |
|---|---|---|---|
| OSS-ARROW [apache/arrow](https://github.com/apache/arrow) | HEAD `b46313940c4160f5c088cbcd2ae4518ab6ce9ab5` | apache-arrow-26.0.1 | Apache-2.0, LICENSE.txt; DOC-ARROW memory format. |
| OSS-DUCKDB [duckdb/duckdb](https://github.com/duckdb/duckdb) | HEAD `f1e6482546937191881508a375a387ef3d2899ba` | v2.0.1 | MIT, LICENSE; DOC-DUCKDB-MEM and REF-DUCKDB-2019. |
| OSS-POLARS [pola-rs/polars](https://github.com/pola-rs/polars) | HEAD `e230da69cb07d8cdafd3af0ef4a5e07f229030c0` | py-2.2.0 | MIT, LICENSE; DOC-POLARS streaming/fallback. Python package version is not a C++ ABI promise. |
| OSS-SQLITE [sqlite/sqlite](https://github.com/sqlite/sqlite) | official GitHub mirror HEAD `bdb1d84eef6e21c4c736c1ef3138b843a267b234` | release API 404; no invented version | LICENSE.md says core source public domain; some ancillary files have other terms. DOC-SQLITE. Actual Python probe uses preinstalled SQLite 3.50.4, **not this checkout**. |
| OSS-TBB [uxlfoundation/oneTBB](https://github.com/uxlfoundation/oneTBB) | HEAD `fa888ba9c64e8986a1bae98d97042e3dde505d1b` | v2023.2.0 | Apache-2.0, LICENSE.txt; DOC-TBB task_arena docs and public header excerpt. |
| OSS-HDF5 [HDFGroup/hdf5](https://github.com/HDFGroup/hdf5) | HEAD `77c856b333c6e80ae7fde36983a9176ff682569f` | 2.3.0 | Actual LICENSE explicitly BSD-3-Clause (API classifier returned NOASSERTION). DOC-HDF5 chunk layout. |
| OSS-EIGEN [libeigen/eigen](https://gitlab.com/libeigen/eigen) | HEAD `486a718ce6d0d34e3febf8b94bd8a0dbfbc8c7cd` | no release selected | COPYING.MPL2 and official FAQ: MPL-2.0. DOC-EIGEN typed linear algebra/SIMD scope. |

## Integration comparison (assessment, not measured library benchmarks)

| Candidate | Data/layout and processing | Budget/disk/parallel | C++ Windows / cost assessment | Numerical/authority fit |
|---|---|---|---|---|
| Arrow | Typed buffers, validity, dictionary/string offsets; exchange batches | Format is not a scheduler or spill manager | Native C++ available; dependency/build surface potentially substantial; actual build time/binary size **not measured** | Best exchange/analytical-buffer candidate; Basic_S richer status enum needs sidecar/extension mapping; immutable buffer ownership must be explicit |
| DuckDB | Embedded SQL analytics; batch intermediates | Streaming, memory limit, temporary spill; control thread budget | C interface preferred boundary over internal C++ APIs; measured integration cost **pending** | Candidate optional query backend for join/group/sort; never silently replaces Registry or maps all statuses to SQL NULL |
| Polars | Typed column expressions and lazy/streaming execution | Some operations fall back to in-memory execution | Main APIs Rust/Python; C++ boundary requires an adapter/FFI, extra runtime/build review | Useful independent research oracle; less direct primary C++ integration; no performance comparison run |
| SQLite | Embedded transactional row-oriented SQL engine | File-backed pages; not an assumed parallel column scan engine | Small C amalgamation boundary in principle; Python copy already installed for probe; C++ integration unmeasured | Strong metadata/catalog/transaction candidate; typing, integer/decimal/date conversion must be explicit; not adopted as project format |
| oneTBB | Task scheduler, not storage | Arena concurrency/priority; budget coordinated at application level | C++ runtime/library dependency; verify distribution and cancellation contracts | Candidate reusable pool; avoid nesting with DuckDB/Eigen/OpenMP pools; local std::thread benchmark does not measure TBB |
| HDF5 | Multidimensional typed datasets; contiguous/chunked disk layout | Chunk cache and partial I/O; parallel configuration is a separate build choice | C/C++ APIs; optional filters/MPI increase packaging surface | Later scientific tensors/images; not a general relational editor or automatic schema/version manager |
| Eigen | Dense/sparse typed numeric matrices | SIMD and expression templates; parallel behavior depends on operation/build | Header-heavy templates may increase compile time; runtime/binary effect unmeasured | Future model fitting/biomathematics kernels; missing-value/status and units remain application responsibilities |

Distribution review: MIT/BSD require preservation of applicable notices; Apache-2.0 includes license/notice and patent terms; MPL-2.0 is file-level and requires checking modified covered files when distributing. This is a shortlist review of retrieved licenses, not an audit of all transitive dependencies. Do not infer dependency size or numerical reproducibility from a license or project reputation.

## Dashboard design review · 2026-12-12 Asia/Taipei

No runtime, source or asset imported. Repository snapshots identified by branch + GitHub API HEAD SHA, not a claim that live documentation corresponds to a release tag. License inspection via repository /license API. Design concepts only.

| ID | Repository & inspected revision | License evidence | Scope |
|---|---|---|---|
|G-D1|[grafana/grafana](https://github.com/grafana/grafana/tree/d7c37f0bb06361a4834cdbdea0fdc27f4cad8cf7) main d7c37f0bb06361a4834cdbdea0fdc27f4cad8cf7|AGPL-3.0 root|shared dashboard parameters|
|G-D2|[observablehq/framework](https://github.com/observablehq/framework/tree/85e843e6acfa3dbe93129c125156352c9c50b697) main 85e843e6acfa3dbe93129c125156352c9c50b697|ISC|explanatory text alongside views|
|G-D3|[vega/vega-lite](https://github.com/vega/vega-lite/tree/3b5f5d4c3f084420d8abbbfc7a8dd5bdbf7b1adc) main 3b5f5d4c3f084420d8abbbfc7a8dd5bdbf7b1adc|BSD-3-Clause|repeat, concat, independent axes|
|G-D4|[vega/voyager](https://github.com/vega/voyager/tree/25da4e265db5fd37ffb6e652ac394f1c9a387a38) master 25da4e265db5fd37ffb6e652ac394f1c9a387a38|GitHub NOASSERTION. UW license text inspected for source/binary notice and non-endorsement clauses. No SPDX assigned here.|project identity and license only. Recommendation concepts from G-P1/2|
|G-D5|Tableau Desktop current online help, proprietary product|[License agreement index](https://www.tableau.com/legal) only, no redistribution assumed|source/target filtering. No code access or repository SHA|


### H.0–H.2 · 2026-12-12
H-Q7、H-UI1、H-UI2 僅查閱手冊或官方設計流程，未取用外部原始碼、二進位套件或新增依賴。沒有本輪採用的外部 commit 或散布授權變更。來源見 REFERENCES.md。

H34-GL · [NumPy](https://github.com/numpy/numpy/tree/v2.3.5) 2.3.5 preinstalled, BSD-3-Clause, consulted 2026-12-14. Binary distribution, numpy.version.git_revision c3d60fc8393f3ca3306b8ce8b6453d43737e3d90. Used polynomial.legendre.leggauss, arrays and elementwise exponential in CheckLargeChi.py only. No runtime link or redistribution.


H34-SCIPY-R · [SciPy v1.18.0](https://github.com/scipy/scipy/tree/v1.18.0), peeled tag 54ef5423f2e4376230ec3bfda6912a07a50958e3 via git ls-remote, [BSD-3-Clause](https://github.com/scipy/scipy/blob/v1.18.0/LICENSE.txt). Consulted 2026-12-15, pearsonr documentation and license only. No code copied, no new runtime or test dependency.


### H.5 source check · 2026-12-15
Documentation and design comparison only. No external code incorporated or runtime dependency added. Git refs obtained with git ls-remote. HEAD snapshots are distinct from published manuals.

| ID | Project and revision | License evidence | Scope |
|---|---|---|---|
| H5-R | [R source mirror](https://github.com/wch/r-source/tree/ef05b50e1f4129adc95fffb3105acc5f27b7d830) 4.7.0 development, ef05b50e1f4129adc95fffb3105acc5f27b7d830 | [GPL-2 or GPL-3 with file-specific terms](https://www.r-project.org/Licenses/) | R-devel cor.test, t null and Fisher interval conditions, stats DESCRIPTION.in and VERSION |
| H5-S | SciPy 1.18.0, see H34-SCIPY-R above | BSD-3-Clause | spearmanr small-sample limitations and kendalltau tie denominator. Basic_S counts inversions by merging, no copied implementation. |
| H5-SM | [statsmodels](https://github.com/statsmodels/statsmodels/tree/180d4f2ca07456ab42f7a0021e16ba8df15031af) HEAD 180d4f2ca07456ab42f7a0021e16ba8df15031af, manual 0.15.0 | LICENSE.txt BSD-3-Clause | multipletests explicit correction names, Holm planning only |
| H5-JASP | [jaspRegression](https://github.com/jasp-stats/jaspRegression/tree/d668992267288ea7fbf68e4f14b683886b30a1ab) 0.96.5 d668992267288ea7fbf68e4f14b683886b30a1ab | DESCRIPTION GPL >=2 | JASP Features classical correlation navigation and module metadata only |
| H5-JMV | [jamovi/jmv](https://github.com/jamovi/jmv/tree/767da4924d408dc42710e5a610273b936a6b917e) 2.8.0 767da4924d408dc42710e5a610273b936a6b917e | DESCRIPTION GPL >=2 | jamovi/corrmatrix.a.yaml method and CI options. Web manual unavailable. |


## h5MatrixGroup · 2026-12-15

* H5-S / H34-SCIPY-R, same v1.18.0 and SHA/license as above. [Tagged stats source](https://raw.githubusercontent.com/scipy/scipy/v1.18.0/scipy/stats/_stats_py.py) Kendall score variance. Online references H5-PERM, H5-KW, H5-FR provide permutation conventions and small-sample cautions.
* H5-R, same 4.7.0 development snapshot and license. H5-WELCH source consulted for equations. H5-ADJ manual supplies family conventions. H5-SM [oneway documentation](https://www.statsmodels.org/stable/generated/statsmodels.stats.oneway.anova_oneway.html) consulted for variance-model distinctions. H5-EFF, H5-SS2, H5-W and H5-EPS are documentation-only citations, no library checkout or claimed runtime verification.
* Basic_S implements scaled centered accumulation, role validation and dispatch. No external implementation linked or copied. Python / NumPy 2.3.5 used locally for independent reference calculations only. No R or SciPy execution. No paid service.

h5DesignQR · 2026-12-15. H5-S reused for published statistical definitions. LAPACK user guide consulted for solver design, no repository checkout, linkage or code reuse. NumPy used only by offline checks. No new runtime dependencies.

H6-OLS · 2026-12-15. Online R stats summaries and prediction documentation only, see H5-R and REFERENCES. NumPy 2.3.5 used locally for independent SVD validation. No new redistributable library.

H6-MODEL · 2026-12-15. R stats and statsmodels (H5-R, H5-SM) online documentation only for H6-INFL and H6-LINK. Mutable stable/R-devel URLs, no corresponding source checkout or verified page SHA. Prior pins do not establish current manual revisions. NumPy 2.3.5 for offline reference only. No external solver or new runtime dependency.

H7-KM · 2026-12-15. survival package web manuals only, no repository checkout, binary, code or redistribution. statsmodels published survfunc module page (stable page reported 0.15.0, repository https://github.com/statsmodels/statsmodels, see H5-SM). Page SHA unverified. No external dependency added. Python standard library Decimal and NormalDist used by independent checks.

H7-COX / H6-HC · 2026-12-15. R survival coxph, statsmodels PHReg and HC3 official manuals used for scope and equations only, see REFERENCES and previous H7-KM register. No source checkout or newly verified version, SHA or distribution license for these mutable pages. Offline Python/NumPy 2.3.5 reference, no new runtime dependency, no R or statsmodels execution.

2026-12-15 · H7-SURV. [therneau/survival](https://github.com/therneau/survival/tree/6bc670d2faa0dc97c17df2b3f468495e2de53e58) master 6bc670d2faa0dc97c17df2b3f468495e2de53e58, DESCRIPTION 3.8-14, LGPL (>=2). Consulted src/coxmart.c and R/residuals.coxph.R for Efron and residual conventions. No vendoring, linking or R binary comparison. Independent Python/NumPy and standard library checks only.

H8-EPI. Documentation references only, no new linked package. [statsmodels](https://github.com/statsmodels/statsmodels) stable documentation labelled 0.15.0 (two-proportion method options) and [scikit-learn](https://github.com/scikit-learn/scikit-learn) stable ROC API documentation labelled 1.10.0. Documentation SHA and license for these specific web builds unverified. No redistribution.

H8-EPI2 / H9-PRE · 2026-12-15. R stats manual snapshots (R-devel / R-patched, https://svn.r-project.org/R/), statsmodels docs (https://github.com/statsmodels/statsmodels, development 0.15.1 +1118 and stable 0.15.0 labels). Consulted documentation only for topics in REFERENCES. Snapshot commit and distribution license not verified, no dependency adoption, code copying, binary execution or redistribution. Python standard library independent reference. H7 survival_reference.R prepared against existing H7-SURV record, unexecuted.

2026-12-16 · hConsolidatedBoard · H-MAT-01 verification only. Official CRAN R 4.6.2 Windows installer MD5 d01b7413cce5540a35eaf8295ef32197 with survival 3.8.12. Extraction utility innoextract 1.9 Windows. Temporary local execution only, no production linking, bundling or source checkout. Upstream source commits not verified for binary packages. See REFERENCES H-MAT-01 and local package metadata, not cleared for redistribution.

H-MAT-01 local survival package DESCRIPTION declares LGPL (>= 2). Reference endpoints https://github.com/therneau/survival and https://github.com/dscharrer/innoextract . No SHA inferred from package metadata. No verification binaries intended for distribution.

## H9-PCA · 2026-12-16

NumPy [repository](https://github.com/numpy/numpy), local 2.3.5, numpy.version.git_revision c3d60fc8393f3ca3306b8ce8b6453d43737e3d90, BSD-3-Clause, verification only. numpy.linalg.svd, matrix_rank and eigh through h9check.py and h9large.py. No wheel redistribution. H9-J [LAPACK](https://github.com/Reference-LAPACK/lapack) documentation only, no checkout, SHA/version and redistribution clearance not established. H9-R-PC and H9-R-COR are documentation references. No runtime dependency or vendored source.

### h9ClusterBridge · 2026-12-16
NumPy 2.3.5 (https://github.com/numpy/numpy, c3d60fc8393f3ca3306b8ce8b6453d43737e3d90, BSD-3-Clause core) is a local validation tool only. See clusterCheck.py. H9-RKM, H9-DIST and H9-LINK are web documentation only. No R or SciPy source checkout, binary dependency, pinned repository revision or bundled license introduced for this work.

### Patent and redistribution screening · 2026-12-16
Actual adopted version for all four candidates is NONE IDENTIFIED in the local build definition, src or include. REVIEW REQUIRED. These are upstream tree snapshots for IP research only. Commit links identify examined root license files, not approved distribution versions. No standalone root NOTICE appeared in these trees. Nested notices and transitive obligations remain open. No express patent grant identified in the four root texts. Do not infer complete patent permission from BSD, MIT or Creative Commons terms.

|Project / examined revision|Root license and distribution obligations|Separate review before reuse|
|---|---|---|
|VTK [4da48db7a6e136f85c2bc061d8f25878cf8713d1](https://github.com/Kitware/VTK/blob/4da48db7a6e136f85c2bc061d8f25878cf8713d1/Copyright.txt)|BSD 3-clause style. Keep copyright, conditions and disclaimer in source and accompanying binary materials. No unauthorized endorsement.|ThirdParty modules, external test data and enabled backends|
|ParaView [0e98771dbc820927e16395a833161b3cb459eef1](https://github.com/Kitware/ParaView/blob/0e98771dbc820927e16395a833161b3cb459eef1/Copyright.txt)|BSD 3-clause style. Same source/binary preservation and name restrictions.|VTK revision, ThirdParty, Plugins, UI libraries and bundled data|
|meshoptimizer [67a14bf4845963b35b67f857234ab3baf62260d9](https://github.com/zeux/meshoptimizer/blob/67a14bf4845963b35b67f857234ab3baf62260d9/LICENSE.md)|MIT. Include copyright and permission notice in copies and substantial portions. Preserve disclaimer.|extern, tools, sample meshes and generated distribution contents|
|Potree [b58a590ed6f1d2d19378f381149539b57f88416f](https://github.com/potree/potree/blob/b58a590ed6f1d2d19378f381149539b57f88416f/LICENSE)|BSD 2-clause style. Preserve copyright, conditions and disclaimer in source and binary accompanying materials.|libs, package-lock.json, resources, point clouds, icons and fonts|

For any new dependency log exact tag and SHA, origin, copied files, compilation options, shipped binaries, nested LICENSE/NOTICE, data and asset grant evidence, patent grants and termination clauses, attribution location and reviewer. Check the final package separately. See [IP register](PATENT_REVIEW_REGISTER.md).
