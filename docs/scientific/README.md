# Methods and validation

Start with the estimand and sampling unit. Record units, exclusions, group structure, source revision, parameters and software version. The [method index](../statistics/README.md) gives inputs and examples. Use the [definitions](../research/MATHEMATICAL_FOUNDATION.md) to check conventions.

| Question | Analysis and interpretation |
| --- | --- |
| What fraction is at most x? | The empirical CDF divides the count at or below x by the valid sample size. Include ties. See the [worked example](../getting-started/README.md). |
| Do group means differ? | Check pairing, independence and variance assumptions before ANOVA. Account for multiple comparisons. |
| How do variables relate? | Examine regression diagnostics. Association alone cannot establish causality. |
| How long until an event? | Kaplan–Meier estimates survival from risk sets and event counts. Distinguish right censoring from an event. Population life tables use different inputs. |
| Which dimensions carry variation? | For covariance PCA, divide each eigenvalue by the sum of all eigenvalues. Use the same valid rows across variables. See the [weekly example](../../README.md). |

## Evidence and limits

[H-V1](../research/STATISTICAL_VALIDATION.md) reports 49 outputs per comparison with maximum absolute error 8.882 × 10⁻¹⁶ for deterministic fixtures. This bound applies only to those comparisons. The later [RC47 record](../validation/RC47.md) and [method matrix](../research/H_FINAL_METHOD_MATRIX.md) describe separate execution and display checks. One native example per method leaves other inputs, views and locales unverified. No clinical conclusions follow.

## Scientific reference · 科學方法

v2.0 · 2026-12-18 · PUBLIC REVIEW REQUIRED

從[四十七項方法索引](../statistics/README.md)找中英文方法、輸入、公式和示例。分布及樣本數工具另列，勿將按鈕數量當作方法數。

|問題|先看|避免|
|---|---|---|
|資料如何分布|[描述統計](../statistics/README.md#m0)與[數學定義](../research/MATHEMATICAL_FOUNDATION.md)|把缺失當零或用圖形抽樣數當有效 n|
|如何比較組別|[單因子](../statistics/README.md#m9)、[多重比較](../statistics/README.md#m20)|忽略變異數假設、配對、群集結構與多重檢定|
|如何解釋關聯|[相關](../statistics/README.md#m5)、[迴歸](../statistics/README.md#m22)|把關聯或擬合指標當因果證據|
|生命表或右設限|[生命表](../statistics/README.md#m1)、[KM](../statistics/README.md#m26)|把人口生命表和個別右設限資料當作同一輸入|
|如何選擇分母|[流行病學](../statistics/README.md#m28)|以病例對照樣本直接估計人口風險|
|如何降維、分群|[K-means](../statistics/README.md#m43)、[PCA](../statistics/README.md#m44)、[階層分群](../statistics/README.md#m46)|對不同有效樣本的成對相關直接做 PCA，或以分群編號推論順序|

[方法規格與限制](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [參考資料](../research/REFERENCES.md)。引用時保留方法版本、樣本、幸存或排除規則及計算環境。
