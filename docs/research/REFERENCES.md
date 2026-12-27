# Research references — Phase F

Access date: 2026-12-03 (Asia/Taipei). IDs are stable. This register distinguishes inspected material from candidate reading. No paid articles/books were acquired. No professional book was consulted in this phase; none is claimed as a source. Repository revisions/licenses are in [OPEN_SOURCE_REGISTER.md](OPEN_SOURCE_REGISTER.md). Bibliographic export: [references.bib](references.bib).

| ID | Bibliography and primary/stable source | Reading scope / actual use |
|---|---|---|
| REF-CODD-1970 | E. F. Codd (1970), *A Relational Model of Data for Large Shared Data Banks*, Communications of the ACM 13(6), 377–387. [DOI](https://doi.org/10.1145/362384.362685), [paper](https://sfu-db.github.io/dbsystems/Papers/p377-codd.pdf) | Abstract and §1 introduction/data independence. Theory: separate logical authority from physical layout; not an implementation of Codd's relational algebra. |
| REF-AMDAHL-1967 | Gene M. Amdahl (1967), *Validity of the Single Processor Approach to Achieving Large Scale Computing Capabilities*, AFIPS Spring Joint Computer Conference, 483–485. [paper](https://www.cs.cmu.edu/~18742/papers/Amdahl1967.pdf) | Introduction and sequential housekeeping argument. Theory for measuring speedup/efficiency, not assuming more threads always help. DOI omitted rather than inferred from secondary metadata. |
| REF-X100-2005 | Peter Boncz, Marcin Zukowski, Niels Nes (2005), *MonetDB/X100: Hyper-Pipelining Query Execution*, CIDR. [CWI record](https://ir.cwi.nl/pub/16497), [author manuscript](https://ir.cwi.nl/pub/16497/16497B.pdf) | CWI abstract read; PDF retrieved by web tool but subsequent section extraction failed. Architecture inspiration for batch execution only; no code/algorithm copied, no claim to have read entire paper. |
| REF-CSTORE-2005 | Mike Stonebraker, Daniel J. Abadi, Adam Batkin, Xuedong Chen, Mitch Cherniack, Miguel Ferreira, Edmond Lau, Amerson Lin, Sam Madden, Elizabeth O'Neil, Pat O'Neil, Alex Rasin, Nga Tran, Stan Zdonik (2005), *C-Store: A Column-oriented DBMS*, VLDB, 553–564. [author-hosted paper](https://www.cs.umd.edu/~abadi/vldb.pdf) | Abstract and introduction: read-oriented layout, compact encoding, separate write/read concerns. No C-Store implementation or published performance number used as Basic_S evidence. |
| REF-ROWCOL-2008 | Daniel J. Abadi, Samuel R. Madden, Nabil Hachem (2008), *Column-Stores vs. Row-Stores: How Different Are They Really?*, ACM SIGMOD. [paper](https://www.cse.iitb.ac.in/infolab/Data/Courses/CS632/2009/Papers/sigmod08-columstore-abadi.pdf) | Abstract and introduction; distinguishes layout from executor effects. Motivates controlling encoding and chunk size; not a replication of SSB experiments. |
| REF-COLUMN-2013 | Daniel Abadi, Peter Boncz, Stratos Idreos, Stavros Harizopoulos, Samuel Madden (2013 per CWI record), *The Design and Implementation of Modern Column-Oriented Database Systems*, Foundations and Trends in Databases 5(3), 197–280. [DOI](https://doi.org/10.1561/1900000024), [CWI](https://ir.cwi.nl/pub/21772) | Bibliographic record checked; PDF opened but targeted extraction failed. Candidate background, not used for uninspected technical claims. Some PDF mastheads list 2012; retain CWI publication date explicitly. |
| REF-DUCKDB-2019 | Mark Raasveldt, Hannes Mühleisen (2019), *DuckDB: an Embeddable Analytical Database*, ACM SIGMOD, 1981–1984. [DOI](https://doi.org/10.1145/3299869.3320212), [CWI record](https://ir.cwi.nl/pub/28800/) | Official abstract inspected; full PDF obtained by web tool but targeted extraction failed. Embedded analytics motivation, not benchmark evidence for current releases. |
| REF-WELFORD-1962 | B. P. Welford (1962), *Note on a Method for Calculating Corrected Sums of Squares and Products*, Technometrics 4(3), 419–420. [publisher](https://doi.org/10.1080/00401706.1962.10490022) | Publisher metadata only; paywalled full text not read. Candidate for future general floating-point implementation; current benchmark does not implement Welford. |
| REF-CHAN-1983 | Tony F. Chan, Gene H. Golub, Randall J. LeVeque (1983), *Algorithms for Computing the Sample Variance: Analysis and Recommendations*, The American Statistician 37(3), 242–247. [publisher/abstract](https://doi.org/10.1080/00031305.1983.10483115), [Yale report](https://engineering.yale.edu/application/files/3817/3714/7395/tr222.pdf) | Publisher abstract read; scanned Yale PDF not text-extractable. Numerical caution about large N/small variance. No attribution of the local bounded integer-moment kernel to this paper. |

## Official technical sources

| ID | Source | Inspected scope |
|---|---|---|
| DOC-ARROW | [Columnar format](https://arrow.apache.org/docs/format/Columnar.html) | Physical buffers, validity/null representation, adjacency, random access versus mutation tradeoff; rolling page reports format 1.5 / docs 26.0.1. |
| DOC-DUCKDB-MEM | Mark Raasveldt (2024), [Memory Management in DuckDB](https://duckdb.org/2024/07/09/memory-management) | Streaming intermediates, spill and buffer manager; historical document, not measured adoption. |
| DOC-POLARS | [Streaming user guide](https://docs.pola.rs/user-guide/concepts/streaming/) | Batch execution and fallback to in-memory operators; Rust/Python integration surfaces. |
| DOC-SQLITE | [Architecture](https://www.sqlite.org/arch.html), [copyright](https://www.sqlite.org/copyright.html) | Embedded C API, bytecode execution, primary SQLite source public-domain status. Ancillary repository files need separate license checks. |
| DOC-TBB | [task_arena](https://uxlfoundation.github.io/oneTBB/main/reference/source/task_scheduler/task_arena/task_arena_cls.html), [source](https://github.com/uxlfoundation/oneTBB/blob/master/include/oneapi/tbb/task_arena.h) | Concurrency limits and arena priority; local benchmark uses std::thread, not oneTBB. |
| DOC-HDF5 | [Dataset storage](https://support.hdfgroup.org/documentation/hdf5/latest/_h5_d__u_g.html), [chunking](https://support.hdfgroup.org/documentation/hdf5/latest/hdf5_chunking.html) | Contiguous versus chunked physical storage; extendible datasets and multidimensional data. |
| DOC-EIGEN | [Official FAQ](https://libeigen.gitlab.io/pages/faq/) | Dense/sparse matrices, SIMD/temporary-expression considerations, MPL-2.0. Not a heterogeneous table engine. |
| DATA-LICENSE-TW | [Government Open Data License v1.0](https://data.gov.tw/license) | Attribution and reuse terms; does not independently authenticate the intermediary site's dataset contents. |

## Evidence labels

- Theory: REF-CODD / REF-AMDAHL; architecture inspiration: REF-CSTORE / REF-X100 / REF-ROWCOL and official docs.
- Local design: compact row/column/chunk/COW comparison harness and bounded worker pool; these are ordinary research implementations, not claims of a new storage algorithm.
- Local algorithm: exact integer moments on a restricted binary-rational fixture. No production statistical algorithm modified; no general numerical-stability claim.
- External runtime: only preinstalled Python sqlite3 used for a public-data compatibility probe; no Arrow/DuckDB/Polars/TBB/HDF5/Eigen dependency added.
- Local empirical evidence: BENCH-F01 storage, BENCH-F02 parallel, DATA-F01/F02 public snapshots. Raw logs are authoritative over prose conclusions.

## Multivariate Dashboard · 2026-12-12

Design only. See OPEN_SOURCE_REGISTER for revisions. G-D1 [Grafana variables](https://grafana.com/docs/grafana/latest/dashboards/variables/) for shared parameters. G-D2 [Observable Framework](https://observablehq.com/framework/) for pairing explanations with data views. G-D3 [Concat](https://vega.github.io/vega-lite/docs/concat.html) and [Repeat](https://vega.github.io/vega-lite/docs/repeat.html) for small multiples and scatterplot matrices (repeat documentation excerpt). G-D5 [Tableau filter actions](https://help.tableau.com/current/pro/desktop/en-us/actions_filter.htm) for target selection and matching field types.
- G-P1 Kanit Wongsuphasawat, Dominik Moritz, Anushka Anand, Jock Mackinlay, Bill Howe, Jeffrey Heer (2016). Voyager: Exploratory Analysis via Faceted Browsing of Visualization Recommendations. IEEE TVCG 22(1). [IEEE abstract](https://ieeexplore.ieee.org/abstract/document/7192728), [DOI](https://doi.org/10.1109/TVCG.2015.2467191). Abstract excerpt & Crossref metadata. Faceted candidate exploration.
- G-P2 Kanit Wongsuphasawat, Zening Qu, Dominik Moritz, Riley Chang, Felix Ouk, Anushka Anand, Jock Mackinlay, Bill Howe, Jeffrey Heer (2017). Voyager 2: Augmenting Visual Analysis with Partial View Specifications. CHI 2017. [CMU abstract](https://dig.cmu.edu/publications/2017-voyager-2.html), [DOI](https://doi.org/10.1145/3025453.3025768). Abstract excerpt & Crossref metadata. User fixes part of a view before exploring alternatives. Neither paper's ranking algorithm implemented.


## H · 2026-12-12

以下為實際查閱之書目及官方頁面節錄。未核實出版年者標 n.d.。未以軟體原始碼作為依賴或獨立運算器。

- H-CDC · Arias, Elizabeth and Xu, Jiaquan and Kochanek, Kenneth (2025). [United States Life Tables, 2022](https://cdc.gov/nchs/data/nvsr/nvsr74/nvsr74-02.pdf#page=1). National Vital Statistics Reports 74(2), NCHS。摘要及引言節錄，完整及簡略表。

- H-WHO · Lopez, Alan D. and others (2002). [World Mortality in 2000: Life Tables for 191 Countries](https://iris.who.int/bitstream/10665/42454/1/9241562048-eng-fre-spa-HR.pdf#page=111). World Health Organization。書目及 Definitions 節錄，區間、人年與餘命定義。

- H-ONS · Office for National Statistics (n.d.). [Guide to interpreting past and projected period and cohort life tables](https://www.ons.gov.uk/peoplepopulationandcommunity/healthandsocialcare/healthandlifeexpectancies/methodologies/guidetointerpretingpastandprojectedperiodandcohortlifetables). ONS。官方網頁節錄，時期與世代。

- H-ACT · Fink, Scott A. and Brown, Jr., Robert S. (2006). [Survival Analysis](https://pmc.ncbi.nlm.nih.gov/articles/PMC5338193/). Gastroenterology and Hepatology 2(5), 380–383。PubMed 28289343 書目與 PMC 精算表節錄，失訪及退出，全文頁有驗證限制。

- H-MOM · NIST/SEMATECH (n.d.). [Measures of Skewness and Kurtosis](https://itl.nist.gov/div898/handbook/eda/section3/eda35b.htm). e-Handbook of Statistical Methods 1.3.5.11。公式節錄，偏度與峰度慣例。

- H-Q7 · R Core Team (n.d.). [Sample Quantiles](https://www.stat.ethz.ch/R-manual/R-patched/RHOME/library/stats/help/quantile.html). R stats manual。Type 7 文件節錄，未執行 R。

- H-UI1 · Goss-Sampson, Mark A. (n.d.). [Statistical Analysis in JASP: A Guide for Students](https://jasp-stats.org/wp-content/uploads/2019/06/Statistical-Analysis-in-JASP-v0.9.2-A-Students-Guide.pdf#page=11). JASP v0.9.2 guide。指南節錄，結果註記與匯出。

- H-UI2 · jamovi (n.d.). [Descriptives (descriptives)](https://docs.jamovi.org/jmv/jmv_descriptives.html). jamovi documentation。角色、splitBy 及結果表文件節錄。

- H-UI3 · IBM (n.d.). [Running the Analysis to Display Descriptive Statistics](https://www.ibm.com/docs/en/spss-statistics/32.0.0?topic=analysis-running-display-descriptive-statistics). SPSS Statistics 32.0.0 documentation。對話框及缺失值選項節錄。


## H.2 external · 2026-12-12

- H-ONS-24 · Office for National Statistics (2026). [National life tables, UK](https://www.ons.gov.uk/peoplepopulationandcommunity/birthsdeathsandmarriages/lifeexpectancies/datasets/nationallifetablesunitedkingdomreferencetables). Actual workbook, UK males 2022–2024. Dataset register has version, terms and checksum.
- H-ONS-M · Office for National Statistics (2026). [Guide to calculating national life tables](https://www.ons.gov.uk/peoplepopulationandcommunity/healthandsocialcare/healthandlifeexpectancies/methodologies/guidetocalculatingnationallifetables). Methodology excerpts on deaths and infant age at death.

### H.3 · 2026-12-13 · 官方線上文件
- H3-R-GEO · R Core Team [The Geometric Distribution](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/Geometric.html) · stats 4.7.0，成功前失敗次數
- H3-R-HYP · R Core Team [The Hypergeometric Distribution](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/Hypergeometric.html) · stats 4.7.0，不放回抽樣、廣義反函數
- H3-BOOST · Boost Math [Binomial Distribution](https://www.boost.org/doc/libs/1_88_0/libs/math/doc/html/math_toolkit/dist_ref/dists/binomial_dist.html) · 1.88.0 文件候選，未採用程式碼

### H.3–H.4 推論 · 2026-12-13 查閱
- H34-NIST-22 · NIST/SEMATECH [e-Handbook of Statistical Methods §7.2.2](https://www.itl.nist.gov/div898/handbook/prc/section2/prc22.htm) · 單一母體平均檢定。線上版，方法參考，未移植外部程式碼。
- H34-NIST-24 · NIST/SEMATECH [e-Handbook of Statistical Methods §7.2.4](https://www.itl.nist.gov/div898/handbook/prc/section2/prc24.htm) · 母體比例要求與檢定。線上版，方法參考，未移植外部程式碼。
- H34-NIST-358 · NIST/SEMATECH [e-Handbook of Statistical Methods §1.3.5.8](https://www.itl.nist.gov/div898/handbook/eda/section3/eda358.htm) · 卡方變異數檢定與區間。線上版，方法參考，未移植外部程式碼。

- H34-GAMMA · NIST Digital Library of Mathematical Functions, online edition consulted 2026-12-14. [§8.7 Series Expansions](https://dlmf.nist.gov/8.7), [§8.9 Continued Fractions](https://dlmf.nist.gov/8.9), [§5.11 Asymptotic Expansions](https://dlmf.nist.gov/5.11). Mathematical background for the existing gamma branches and Stirling correction. Basic_S chooses the central prefactor, convergence checks and error policy.
- H34-NIST-358 · Rechecked [NIST/SEMATECH e-Handbook §1.3.5.8](https://www.itl.nist.gov/div898/handbook/eda/section3/eda358.htm) on 2026-12-14 for the variance statistic and critical regions.
- H34-GL · NumPy Developers, [leggauss API](https://numpy.org/doc/stable/reference/generated/numpy.polynomial.legendre.leggauss.html), accessed 2026-12-14. Independent validation only. Log-coordinate integral, interval partition, fixtures and test measurements are local work.


H34-SCIPY-R · SciPy Developers, [scipy.stats.pearsonr](https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.pearsonr.html), SciPy 1.18.0 Manual, consulted 2026-12-15. Pearson coefficient definition and constant / near-constant input warnings. Independent numerical oracle uses Python decimal, not SciPy.


### Association methods · official documentation accessed 2026-12-15

- H5-R · R Core Team, [cor.test](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/cor.test.html)
- H5-S · SciPy Developers, [spearmanr](https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.spearmanr.html)
- H5-TAU · SciPy Developers, [kendalltau](https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.kendalltau.html)
- H5-SM · statsmodels Developers, [multipletests](https://www.statsmodels.org/stable/generated/statsmodels.stats.multitest.multipletests.html)
- H5-JASP · JASP Team, [Features](https://jasp-stats.org/features/)
- H5-JMV · jamovi project, [Correlation Matrix options](https://github.com/jamovi/jmv/blob/767da4924d408dc42710e5a610273b936a6b917e/jamovi/corrmatrix.a.yaml)

## H.5 matrix and group analyses · 2026-12-15

Technical documentation and formula references, accessed online. Undated rolling manuals use access dates in the bibliography. No journal full-text claim.

* H5-PERM · SciPy Developers, [Permutation test](https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.permutation_test.html) — randomized plus-one convention.
* H5-ADJ · R Core Team, [Adjust P-values for Multiple Comparisons](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/p.adjust.html) — family size and adjustment procedures.
* H5-PART · Pennsylvania State University, [STAT 505 Lesson 6 · Partial Correlation](https://online.stat.psu.edu/stat505/Lesson06) — conditional correlation and degrees of freedom.
* H5-ONE · NIST and SEMATECH, [One-way ANOVA](https://www.itl.nist.gov/div898/handbook/prc/section4/prc433.htm) — variance decomposition.
* H5-WELCH · R Core Team, [oneway.test.R](https://github.com/wch/r-source/blob/ef05b50e1f4129adc95fffb3105acc5f27b7d830/src/library/stats/R/oneway.test.R) — Welch weights, denominator correction and df.
* H5-VAR · NIST and SEMATECH, [Levene Test for Equality of Variances](https://www.itl.nist.gov/div898/handbook/eda/section3/eda35a.htm) — mean vs median centering.
* H5-TWO · NIST and SEMATECH, [The two-way ANOVA](https://www.itl.nist.gov/div898/handbook/prc/section4/prc437.htm) — replicated factorial model.
* H5-SS · SAS Institute, [Unbalanced ANOVA for Two-Way Design with Interaction](https://www.sfu.ca/sasdoc/sashtml/stat/chap30/sect52.htm) — unbalanced design example.
* H5-SS2 · car package authors, [Anova · Analysis of Variance Tables](https://rdrr.io/cran/car/man/Anova.html) — marginality, contrast and aliasing restrictions.
* H5-KW · SciPy Developers, [Kruskal-Wallis H-test](https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.kruskal.html) — small group caution.
* H5-FR · SciPy Developers, [Friedman test](https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.friedmanchisquare.html) — chi-square approximation limits.
* H5-W · rstatix authors, [Friedman effect size](https://rpkgs.datanovia.com/rstatix/reference/friedman_effsize.html) — concordance.
* H5-EPS · rstatix authors, [Kruskal-Wallis effect size](https://rpkgs.datanovia.com/rstatix/reference/kruskal_effsize.html) — rank epsilon squared.
* H5-EFF · effectsize authors, [effectsize manual](https://stat.ethz.ch/CRAN/web/packages/effectsize/refman/effectsize.html) — ANOVA effect size definitions.

## h5DesignQR · web documentation read 2026-12-15

- H5-QR · Anderson et al., LAPACK Users’ Guide, [least squares](https://www.netlib.org/lapack/lug/node27.html) and [QR with column pivoting](https://www.netlib.org/lapack/lug/node42.html). Design reference only. Existing H5-PART, H5-SS and H5-SS2 cover df, marginality, aliases and contrasts.
- H5-RANGE · SciPy developers, [studentized range density](https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.studentized_range.html) and [Tukey / Games–Howell assumptions](https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.tukey_hsd.html). H5-S version register applies. Independent implementation and NumPy verification. No SciPy execution.

H6-OLS · R Core Team, [summary.lm](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/summary.lm.html) and [predict.lm](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/predict.lm.html), method output and prediction distinction. NumPy developers, [lstsq](https://numpy.org/doc/stable/reference/generated/numpy.linalg.lstsq.html), least-squares reference semantics. Consulted online 2026-12-15. No R runtime used.

## H6-MODEL · accessed 2026-12-15

* H6-INFL · R Core Team, [Influence Measures](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/influence.measures.html), and statsmodels developers, [OLSResults](https://www.statsmodels.org/stable/generated/statsmodels.regression.linear_model.OLSResults.html), [VIF](https://www.statsmodels.org/stable/generated/statsmodels.stats.outliers_influence.variance_inflation_factor.html), [HC3](https://www.statsmodels.org/stable/generated/statsmodels.regression.linear_model.OLSResults.HC3_se.html). Diagnostics conventions and candidate robustness corrections.
* H6-LINK · R Core Team, [Fitting Generalized Linear Models](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/glm.html), statsmodels developers, [Generalized Linear Models](https://www.statsmodels.org/stable/glm.html) and [Contrasts](https://www.statsmodels.org/stable/examples/notebooks/generated/contrasts.html). Families, link, IRLS, offset and factor conventions. Online documentation, no publication year inferred. See H6-OLS for prediction.

## H7-KM · 2026-12-15

* R survival documentation, [survfit.formula](https://stat.ethz.ch/R-manual/R-devel/library/survival/html/survfit.formula.html) and [survdiff](https://stat.ethz.ch/R-manual/R-devel/library/survival/html/survdiff.html). Single event, log-log bands convention, rho zero log-rank.
* statsmodels developers, [survfunc module](https://www.statsmodels.org/stable/_modules/statsmodels/duration/survfunc.html). Reviewed published risk-set and Greenwood logic, not copied or linked.
* R survival [coxph](https://stat.ethz.ch/R-manual/R-devel/library/survival/html/coxph.html) and [cox.zph](https://stat.ethz.ch/R-manual/R-devel/library/survival/html/cox.zph.html). Planning only. Compare partial likelihood tie approximations, hazard ratios under proportionality and time trends in scaled Schoenfeld residuals before implementation. No Cox calculations in this version.

## H7-COX and H6-HC · manuals accessed 2026-12-15

* [R survival, coxph](https://stat.ethz.ch/R-manual/R-devel/library/survival/html/coxph.html) and [statsmodels PHReg](https://www.statsmodels.org/stable/generated/statsmodels.duration.hazard_regression.PHReg.html). Partial likelihood, censor/event roles, no identifiable intercept, ties, numerical convergence hazards. Documentation only. No package installed or invoked.
* [statsmodels HC3 standard error](https://www.statsmodels.org/stable/generated/statsmodels.regression.linear_model.OLSResults.HC3_se.html) and H6-INFL previously recorded. Robust residual weights. No copied solver. References describe the methods, not verification of this implementation.

## H7-SURV · accessed 2026-12-15

* R survival maintainers, [cox.zph](https://stat.ethz.ch/R-manual/R-devel/library/survival/html/cox.zph.html), [residuals.coxph](https://stat.ethz.ch/R-manual/R-devel/library/survival/html/residuals.coxph.html) and [basehaz](https://stat.ethz.ch/R-manual/R-devel/library/survival/html/basehaz.html). Manual sections on transformed time, residual types, prediction reference and numerical centering.
* Selected source sections [coxmart.c](https://github.com/therneau/survival/blob/master/src/coxmart.c), [residuals.coxph.R](https://github.com/therneau/survival/blob/master/R/residuals.coxph.R) for tied-event weights and residual conventions. Original implementation here uses event midranks and centered scaled residuals, not an assertion of identical defaults with R. No paper cited solely from another manual as read.
* Microsoft [Window Stations](https://learn.microsoft.com/en-us/windows/win32/winstation/window-stations), isolation scope. The display desktop alone cannot guarantee clipboard isolation.

## H8-EPI · reviewed 2026-12-15

CDC, Principles of Epidemiology in Public Health Practice, Lesson 3 [morbidity frequency](https://archive.cdc.gov/www_cdc_gov/csels/dsepd/ss1978/lesson3/section2.html) and [association](https://archive.cdc.gov/www_cdc_gov/csels/dsepd/ss1978/lesson3/section5.html). Denominators and case-control restrictions. R stats [poisson.test](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/poisson.test.html), exact rate inference. Official documentation excerpts for [statsmodels independent proportions](https://www.statsmodels.org/stable/generated/statsmodels.stats.proportion.confint_proportions_2indep.html) and [scikit-learn ROC](https://scikit-learn.org/stable/modules/generated/sklearn.metrics.roc_curve.html), interval options and threshold convention. No external software execution implied. Independent numerical implementation and fixture values documented under STATISTICAL_VALIDATION.

## H8-EPI2 and H9-PRE · consulted 2026-12-15

* H8-DELONG. E. R. DeLong, D. M. DeLong and D. L. Clarke-Pearson (1988). Comparing the areas under two or more correlated receiver operating characteristic curves: a nonparametric approach. Biometrics 44(3), 837–845. [PubMed 3203132](https://pubmed.ncbi.nlm.nih.gov/3203132/), abstract and metadata only. Nonparametric placement variance motivation. Single empirical AUC implementation, checked by direct pair enumeration.
* H8-FISH and H8-BD. R stats [Fisher test manual](https://www.stat.ethz.ch/R-manual/R-devel/library/stats/help/fisher.test.html) fixed margins. statsmodels [StratifiedTable.test_equal_odds](https://www.statsmodels.org/devel/generated/statsmodels.stats.contingency_tables.StratifiedTable.test_equal_odds.html), Breslow–Day and Tarone options. Documentation excerpts only. Basic_S uses a bracketed root and an independent quadratic reference.
* H8-CAUSE. CDC [Field Epidemiology Manual](https://www.cdc.gov/field-epi-manual/php/chapters/analyze-interpret-data.html) study design and measures. Cochrane [Handbook archive 4.2.6](https://www.cochrane.org/authors/handbooks-and-manuals/handbook/archive/v4.2.6), NNT and risk difference excerpts. Causal gates and interval reporting are project choices.
* H8-STD. Michael P. Fay and Eric J. Feuer (1997), Confidence intervals for directly standardized rates: a method based on the gamma distribution, Statistics in Medicine 16, 791–801. [CDC-hosted article](https://wonder.cdc.gov/controller/pdf/FayFeuerConfidenceIntervals.pdf), selected excerpt only. Candidate for sparse direct rates. Gamma limits not implemented.
* H8-PLAN. [R stats reference manual](https://stat.ethz.ch/CRAN/doc/manuals/r-patched/fullrefman.pdf#page=1731) t-test planning and [statsmodels NormalIndPower](https://www.statsmodels.org/stable/generated/statsmodels.stats.power.NormalIndPower.power.html) allocation convention, documentation excerpts only. Local normal approximations independently checked via integer search.
* H9-PRE. R stats [prcomp](https://stat.ethz.ch/R-manual/R-devel/RHOME/library/stats/html/prcomp.html) and [hclust](https://www.stat.ethz.ch/R-manual/R-devel/library/stats/help/plot%2B2ehclust.html) documentation excerpts on SVD and Ward variants. No implementation.

2026-12-16 · hConsolidatedBoard · H-MAT-01. R Core Team, R 4.6.2 Windows binary with recommended survival 3.8.12, independent offline comparison via coxph, cox.zph, survfit, survdiff and stats. https://cran.r-project.org/bin/windows/base/ and https://cran.r-project.org/package=survival . Local cases.R and R-current.log record usage. innoextract https://constexpr.org/innoextract/ used only for offline extraction.

## H9-PCA · 2026-12-16

- H9-R-PC. R Core Team, stats, [prcomp](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/prcomp.html), online R-devel documentation, date unspecified. Details and value sections consulted for centered/scaled SVD, sample covariance convention and sign ambiguity. R was not run for PCA.
- H9-R-COR. R Core Team, stats, [cor](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/cor.html), R-devel, date unspecified. Missing value section consulted for the non-PSD risk with pairwise complete observations.
- H9-J. LAPACK project, [DGESVJ documentation](https://www.netlib.org/lapack/explore-html/d1/d5e/dgesvj_8f_source.html), online documentation excerpt only. One-sided Jacobi SVD reference. Basic_S uses its own bounded cyclic rotations, without copying routines or claiming DGESVJ accuracy guarantees.

### h9ClusterBridge · 2026-12-16
- H9-KPP. David Arthur & Sergei Vassilvitskii (2007), k-means++ The Advantages of Careful Seeding, Proceedings of the Eighteenth Annual ACM-SIAM Symposium on Discrete Algorithms, pp. 1027–1035. [Author PDF](https://theory.stanford.edu/~sergei/papers/kMeansPP-soda.pdf). Consulted initialization sections for squared-distance sampling. No guarantees of a global optimum for a particular run.
- H9-RKM. R Core Team, stats [kmeans](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/kmeans.html), algorithm distinctions and within/between summaries. Reference documentation only.
- H9-DIST and H9-LINK. SciPy contributors, [cdist](https://docs.scipy.org/doc/scipy/reference/generated/scipy.spatial.distance.cdist.html) and [linkage](https://docs.scipy.org/doc/scipy/reference/generated/scipy.cluster.hierarchy.linkage.html). Metric definitions, linkage update rules, Ward compatibility and memory assessment. Online documentation consulted on the date above. No source incorporation.

### H.Final references · 2026-12-17

- REF-HF-HC · SciPy community, [scipy.cluster.hierarchy.linkage, SciPy 1.18.0 Manual](https://docs.scipy.org/doc/scipy/reference/generated/scipy.cluster.hierarchy.linkage.html). Consulted method definitions and Ward Euclidean restriction. Basic_S uses its own bounded centroid update. NumPy verification uses brute force inter-point distances and changes in within-cluster SSE. No SciPy runtime or source imported.
- REF-HF-D3D · Microsoft, [How to use dynamic resources](https://learn.microsoft.com/en-us/windows/win32/direct3d11/how-to--use-dynamic-resources). Planning only.
- REF-HF-PV · ParaView documentation, [Displaying data](https://docs.paraview.org/en/latest/UsersGuide/displayingData.html), coordinate shift and scale. Planning only. See existing patent and third-party registers for review limitations.

## Method references · 研究來源

[Metadata and dates](references.bib) · Method and validation references only. No third-party solver is bundled.

- [An Algorithm for Least-Squares Estimation of Nonlinear Parameters](https://doi.org/10.1137/0111030)
- [Non-linear Least Squares Solving](https://ceres-solver.readthedocs.io/latest/nnls_solving.html)
- [scipy.optimize.curve_fit](https://docs.scipy.org/doc/scipy/reference/generated/scipy.optimize.curve_fit.html)
- [Bootstrap Methods: Another Look at the Jackknife](https://doi.org/10.1214/aos/1176344552)
- [scipy.stats.bootstrap](https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.bootstrap.html)
- [Uncertainty of a single response](https://www.itl.nist.gov/div898/handbook/pmd/section5/pmd512.htm)
- [Generator.multivariate_normal](https://numpy.org/doc/stable/reference/random/generated/numpy.random.Generator.multivariate_normal.html)
