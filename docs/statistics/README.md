# 統計方法手冊 · Statistics

[文件總覽](../README.md) / [原生證據矩陣](../research/H_FINAL_METHOD_MATRIX.md) / [公式及實作限制](../research/STATISTICAL_METHODS_REGISTER.md)

先以研究問題決定設計和分析單位，再指定變數。以下分組涵蓋 Methods() 的 47 個入口。機率分布是推論的計算基礎，樣本數試算另見文末，不算第 48 個方法。英文名依正式登錄，中文作檢索。每節的「示例」是單獨可照做的合成資料練習，與所連結的歷史畫面不一定同一組參數。

## 操作及符號

量測、時間與計數為數值，事件為 0/1，分組用原鍵。各節另列例外與缺失處理。

1. 在 Data 匯入各節的 UTF-8 CSV，第一列為欄名，確認數字、二元值與分組鍵。先 Apply，記錄 Dataset ID、Revision，不要以工作表反白列當作分析樣本。
2. 在 Statistics 選來源及列出的英文方法。選取量測欄，在右方指定其餘角色與參數。練習預設採拒絕缺失，若個別範例指定排除則改選 Exclude。其餘參數保留畫面預設，記下版本與設定。合成角色只用於練習，並非臨床證據。
3. 選 Fixed 並執行保存。先核對表格、警告與有效 n，再從結果選單切換圖形。比較時應用相同案例與排除政策。保留結果 ID、算法版本、輸入角色、種子及原始表格；PNG 只能說明所選視圖。
4. 缺失不是零。非法值、NaN、無限值和有損整數投影不可當成缺失而略去。空白區間可能表示條件不足，請查閱警告。Live 來源改動後需重新運算，歷史值不可作為最新值。

x、y 為觀測，n 為有效樣本數，k 為組或條件數，Σ 為加總，SS 為平方和，SSE 為殘差平方和。β 為迴歸係數，SE 為標準誤，df 為自由度。CI 為依重複抽樣程序構造的信賴區間。p 值是在虛無假設及模型條件下觀察到同等或更極端統計量的機率，不能單獨決定實質重要性。統計輸出完整欄位與警告依方法登錄及結果表，以下選列關鍵欄位。

## 方法與文件完成度

每列提供操作、定義、條件、限制、原生證據與參考索引。文件覆蓋和實際驗收分開判定。方法 ID 為主鍵，序號僅對應這一版介面。獨立數值證據依連結內相應方法段落，未列案例為待驗。

|序號|方法|ID|原生及匯出|仍需驗證|
|---|---|---|---|---|
|0|[描述統計](#m0)|describe|[原生](../research/benchmarks/phase_h/maturity/design-hxCaseA-0-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/design-hxCaseA-0-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/design-hxCaseA.txt)|分頁匯出、敏感角色人工核對|
|1|[封閉簡略生命表](#m1)|life|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-1-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-1-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|大年齡範圍及雙語檢視|
|2|[已知母體標準差 Z 檢定](#m2)|mean.z.v1|[原生](../research/benchmarks/phase_h/maturity/hxFinalStudy-2-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinalStudy-2-2-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinalStudy.log)|臨界值標籤與極端尾端|
|3|[單一比例分數檢定](#m3)|proportion.score.v1|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-3-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-3-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|臨界值標籤與極端尾端|
|4|[常態母體變異數檢定](#m4)|variance.chi2.v1|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-4-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-4-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|非對稱 χ² 尾區|
|5|[皮爾森相關](#m5)|pearson.v1|[原生](../research/benchmarks/phase_h/maturity/hxFinalStudy-5-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinalStudy-5-2-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinalStudy.log)|配對放大、秩圖、BH 顯示|
|6|[斯皮爾曼相關](#m6)|spearman.v1|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-6-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-6-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|配對放大、秩圖、BH 顯示|
|7|[肯德爾同秩相關](#m7)|kendall.b.v1|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-7-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-7-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|配對放大、秩圖、BH 顯示|
|8|[單控制偏相關](#m8)|partial.r1|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-8-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-8-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|殘差散點|
|9|[單因子變異數分析](#m9)|anova.one|[原生](../research/benchmarks/phase_h/maturity/design-hxCaseA-9-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/design-hxCaseA-9-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/design-hxCaseA.txt)|診斷與多組分頁|
|10|[韋爾奇變異數分析](#m10)|anova.welch|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-10-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-10-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|診斷與多組分頁|
|11|[Levene 等變異檢定](#m11)|anova.levene|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-11-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-11-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|診斷與多組分頁|
|12|[Brown–Forsythe 等變異檢定](#m12)|anova.bf|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-12-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-12-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|診斷與多組分頁|
|13|[平衡雙因子變異數分析](#m13)|anova.two|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-13-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-13-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|標記組別與診斷|
|14|[Kruskal–Wallis 檢定](#m14)|rank.kw|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-14-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-14-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|需配對鍵的連線圖與差值|
|15|[Friedman 檢定](#m15)|rank.friedman|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-15-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-15-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|需配對鍵的連線圖與差值|
|16|[多控制偏相關](#m16)|partial.multi|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-16-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-16-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|殘差散點|
|17|[序列平方和雙因子分析](#m17)|anova.seq|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-17-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-17-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|非可估計效果、分頁|
|18|[邊際平方和雙因子分析](#m18)|anova.marginal|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-18-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-18-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|非可估計效果、分頁|
|19|[調整平方和雙因子分析](#m19)|anova.adjusted|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-19-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-19-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|非可估計效果、分頁|
|20|[Tukey 全對比較](#m20)|anova.tukey|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-20-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-20-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|診斷與多組分頁|
|21|[Games–Howell 比較](#m21)|anova.games|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-21-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-21-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|診斷與多組分頁|
|22|[普通最小平方法迴歸](#m22)|model.ols|[原生](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB-22-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB-22-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB.txt)|槓桿、Cook、預測帶|
|23|[含展開項線性模型](#m23)|model.linear|[原生](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB-23-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB-23-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB.txt)|別名、VIF 視覺化|
|24|[二元邏輯斯迴歸](#m24)|model.logit|[原生](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB-24-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB-24-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB.txt)|校準、暴露量圖、模型 ROC|
|25|[Poisson 迴歸](#m25)|model.poisson|[原生](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB-25-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB-25-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB.txt)|校準、暴露量圖、模型 ROC|
|26|[Kaplan–Meier 存活估計](#m26)|survival.km|[原生](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB-26-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB-26-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB.txt)|多時點對齊及極端標籤|
|27|[Cox 比例風險模型](#m27)|model.cox|[原生](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB-27-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB-27-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/interaction/design-hxCaseB.txt)|殘差判讀與高 DPI 長名稱|
|28|[世代風險比較](#m28)|epi.cohort|[原生](../research/benchmarks/phase_h/maturity/design-hxCaseC-28-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/design-hxCaseC-28-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/design-hxCaseC.txt)|參考線與分層標示逐圖覆核|
|29|[橫斷盛行比較](#m29)|epi.cross|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-29-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-29-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|參考線與分層標示逐圖覆核|
|30|[病例對照勝算比](#m30)|epi.casecontrol|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-30-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-30-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|參考線與分層標示逐圖覆核|
|31|[人時發生率](#m31)|epi.incidence|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-31-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-31-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|參考線與分層標示逐圖覆核|
|32|[人時死亡率](#m32)|epi.mortality|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-32-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-32-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|參考線與分層標示逐圖覆核|
|33|[高分陽性診斷評估](#m33)|epi.diagnostic|[原生](../research/benchmarks/phase_h/maturity/hxFinalStudy-33-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinalStudy-33-2-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinalStudy.log)|雙向還原及區間標籤|
|34|[試驗不良事件比較](#m34)|epi.trial|[原生](../research/benchmarks/phase_h/maturity/design-hxCaseC-34-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/design-hxCaseC-34-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/design-hxCaseC.txt)|參考線與分層標示逐圖覆核|
|35|[族群歸因分率](#m35)|epi.population|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-35-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-35-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|參考線與分層標示逐圖覆核|
|36|[兩組人時率比較](#m36)|epi.rates|[原生](../research/benchmarks/phase_h/maturity/design-hxCaseC-36-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/design-hxCaseC-36-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/design-hxCaseC.txt)|參考線與分層標示逐圖覆核|
|37|[分層世代分析](#m37)|epi.mh|[原生](../research/benchmarks/phase_h/maturity/design-hxCaseC-37-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/design-hxCaseC-37-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/design-hxCaseC.txt)|參考線與分層標示逐圖覆核|
|38|[分層病例對照](#m38)|epi.mhcc|[原生](../research/benchmarks/phase_h/maturity/design-hxCaseC-38-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/design-hxCaseC-38-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/design-hxCaseC.txt)|參考線與分層標示逐圖覆核|
|39|[直接標準化](#m39)|epi.direct|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-39-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-39-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|參考線與分層標示逐圖覆核|
|40|[標準化死亡比](#m40)|epi.smr|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-40-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-40-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|參考線與分層標示逐圖覆核|
|41|[標準化發生比](#m41)|epi.sir|[原生](../research/benchmarks/phase_h/maturity/hxFinal26-41-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinal26-41-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinal26.log)|參考線與分層標示逐圖覆核|
|42|[低分陽性診斷評估](#m42)|epi.low|[原生](../research/benchmarks/phase_h/maturity/design-hxCaseC-42-view2.png) · [PNG](../research/benchmarks/phase_h/maturity/design-hxCaseC-42-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/design-hxCaseC.txt)|雙向還原及區間標籤|
|43|[K 平均分群](#m43)|cluster.lloyd|[原生](../research/benchmarks/phase_h/maturity/hxFinalStudy-43-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinalStudy-43-2-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinalStudy.log)|大型資料不自動試算手肘曲線|
|44|[共變異數主成分](#m44)|pca.cov|[原生](../research/benchmarks/phase_h/maturity/hxFinalStudy-44-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinalStudy-44-2-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinalStudy.log)|重根及一維長標籤、個別殘差|
|45|[相關主成分](#m45)|pca.cor|[原生](../research/benchmarks/phase_h/maturity/hxFinalStudy-45-2.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinalStudy-45-2-export.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinalStudy.log)|重根及一維長標籤、個別殘差|
|46|[階層式分群](#m46)|cluster.tree|[原生](../research/benchmarks/phase_h/maturity/hxFinalTree-restored.png) · [PNG](../research/benchmarks/phase_h/maturity/hxFinalTree-3-tree.png) · [紀錄](../research/benchmarks/phase_h/maturity/hxFinalTree.log)|所有模式跨工作區及高 DPI|

## 描述統計


<a id="m0"></a>
### 描述統計 · Descriptive statistics

**研究問題**　樣本中心、離散程度與缺失分布如何？

**示例**　匯入 [hfD1.csv](../research/benchmarks/phase_h/maturity/hfD1.csv)，選 Descriptive statistics。選 Measure，排除缺失；或 hx.csv 只選 A 為分組鍵。數值逐變數排除，分組另核對鍵缺失。

**計算**　平均 Σx/n，樣本變異 Σ(x−平均)²/(n−1)，F(t)=count(x≤t)/n。

**圖表與欄位**　綜合圖、直方、盒鬚、常態 QQ、ECDF 查值、缺失、序位、ID 檢查。有效 n=5、缺失 1、最大值 9，F(4)=0.6。看 ECDF 跳幅與箱鬚，離群點先核對來源，勿直接剔除。適用條件另見「排序快照或分組次數」。

**查核**　describe · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H-DESC-1](../research/REFERENCES.md)。


## 生命表


<a id="m1"></a>
### 封閉簡略生命表 · Closed abridged life table

**研究問題**　封閉人口各年齡剩餘人年多少？

**示例**　匯入 [hxSurv.csv](../research/benchmarks/phase_h/maturity/hxSurv.csv)，選 Closed abridged life table。Age 起點、Width 寬、Q 死亡機率，基數 100000，封閉。所有角色完整且合法，遇缺失拒絕。

**計算**　d=lq，l′=l−d，L=寬×l′+ad，e=T/l；a 為死亡者平均存活年，T 為反向累加 L。

**圖表與欄位**　表格與壽命線、逐列判讀、死亡人數與區間人年。看 l 存活人數與 e 餘命，第二列 l=80000。末段 q=1，區間內均勻死亡才用半寬，不能用個體設限資料代替。適用條件另見「封閉區間」。

**查核**　life · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H-LIFE-1](../research/REFERENCES.md)。


## 機率分布與統計推論


<a id="m2"></a>
### 已知母體標準差 Z 檢定 · Known sigma Z

**研究問題**　平均數偏離事先指定的 μ₀ 嗎？

**示例**　匯入 [hfStudy.csv](../research/benchmarks/phase_h/maturity/hfStudy.csv)，選 Known sigma Z。Sample，μ₀=0，已知 σ=1，雙尾。只檢查本方法所用欄位，若有缺失選排除，核對有效 n。

**計算**　Z=(平均−μ₀)√n/σ。

**圖表與欄位**　估計、虛無值、CI、常態尾端及拒絕域。看 Z 方向與尾機率。獨立常態或適用大樣本近似，不能把樣本標準差當成已知 σ。適用條件另見「正式推論輸出」。

**查核**　mean.z.v1 · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H34-NIST-22](../research/REFERENCES.md)。


<a id="m3"></a>
### 單一比例分數檢定 · Proportion score

**研究問題**　事件比例是否偏離 p₀？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Proportion score。Event，p₀=0.5。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　Z=(p̂−p₀)√[n/(p₀(1−p₀))]，p̂ 為成功比例。

**圖表與欄位**　估計、虛無值、CI、常態尾端及拒絕域。看比例和區間。獨立二元試驗，p₀ 必在 0 與 1 之間，預期次數小慎用常態近似。適用條件另見「正式推論輸出」。

**查核**　proportion.score.v1 · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H34-NIST-24](../research/REFERENCES.md)。


<a id="m4"></a>
### 常態母體變異數檢定 · Normal variance

**研究問題**　離散是否符合指定母體變異數？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Normal variance。X，虛無變異數 1。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　χ²=(n−1)s²/σ₀²，s² 為樣本變異，df=n−1。

**圖表與欄位**　中央 CI、虛無值及摘要。看上下尾與區間。須獨立常態且 σ₀²>0，對離群值敏感。適用條件另見「正式推論輸出」。

**查核**　variance.chi2.v1 · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H34-NIST-358](../research/REFERENCES.md)。


## 相關分析


<a id="m5"></a>
### 皮爾森相關 · Pearson correlation

**研究問題**　兩個量測的線性關係多強？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Pearson correlation。X、Y。須記錄 pairwise 或 listwise 及每一對的 n；成對矩陣不可直接代入 PCA。

**計算**　r=Σ(x−平均x)(y−平均y)/√(SSx SSy)，SS 為中心平方和。

**圖表與欄位**　係數、N、p、Holm、散點。看矩陣符號、樣本數與散點。零變異無定義，線性推論需檢查離群點與二元常態。適用條件另見「v2 同一配對集合，散點 ≤10 變數」。

**查核**　pearson.v1 · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-PAIR](../research/REFERENCES.md)。


<a id="m6"></a>
### 斯皮爾曼相關 · Spearman correlation

**研究問題**　是否有單調關係？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Spearman correlation。X、Y。須記錄 pairwise 或 listwise 及每一對的 n；成對矩陣不可直接代入 PCA。

**計算**　ρ=cor(rank X,rank Y)，同值取平均秩。

**圖表與欄位**　係數、N、p、Holm、散點。看排序一致方向。同秩會減少資訊，係數不代表原尺度斜率。適用條件另見「v2 同一配對集合，散點 ≤10 變數」。

**查核**　spearman.v1 · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-PAIR](../research/REFERENCES.md)。


<a id="m7"></a>
### 肯德爾同秩相關 · Kendall tau-b

**研究問題**　觀測對的方向是否一致？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Kendall tau-b。X、Y。須記錄 pairwise 或 listwise 及每一對的 n；成對矩陣不可直接代入 PCA。

**計算**　τb=(C−D)/√[(C+D+Tx)(C+D+Ty)]，C、D 為同向與反向對，T 為單側同秩。

**圖表與欄位**　係數、N、p、Holm、散點。比較方向及有效對數。全同秩導致分母為零。適用條件另見「v2 同一配對集合，散點 ≤10 變數」。

**查核**　kendall.b.v1 · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-TAU](../research/REFERENCES.md)。


<a id="m8"></a>
### 單控制偏相關 · Partial Pearson

**研究問題**　控制 Z 後 X 與 Y 是否仍線性相關？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Partial Pearson。X、Y，控制 Z。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　r=cor(X−X̂,Y−Ŷ)，兩個擬合均含截距與 Z，檢定 df=n−3。

**圖表與欄位**　偏相關、t、df 逐列摘要、效果量。讀殘差相關。控制項不能為常數，殘差為零無法估計，不能排除未測混雜。適用條件另見「共同有效列」。

**查核**　partial.r1 · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-PART](../research/REFERENCES.md)。


## 變異數分析


<a id="m9"></a>
### 單因子變異數分析 · One-way ANOVA

**研究問題**　各組平均數是否相同？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 One-way ANOVA。X，因子 A。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　F=(SS組間/(k−1))/(SS組內/(n−k))，k 為群數。

**圖表與欄位**　分組箱形與平均 CI。比較均數與組內變異。以獨立、等變異與近常態誤差推論，整體檢定不指出哪兩組不同。適用條件另見「groups.display」。

**查核**　anova.one · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-ONE](../research/REFERENCES.md)。


<a id="m10"></a>
### 韋爾奇變異數分析 · Welch ANOVA

**研究問題**　變異不等時比較組均數？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Welch ANOVA。X，因子 A。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　wᵢ=nᵢ/sᵢ²，B=Σ(1−wᵢ/Σw)²/(nᵢ−1)，F=Σwᵢ(平均ᵢ−加權平均)²/[(k−1)(1+2(k−2)B/(k²−1))]。

**圖表與欄位**　分組箱形與平均 CI。看修正 F 與分母自由度。獨立組且每組可估正變異，不套等變異事後比較。適用條件另見「groups.display」。

**查核**　anova.welch · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-ONE](../research/REFERENCES.md)。


<a id="m11"></a>
### Levene 等變異檢定 · Levene

**研究問題**　不同組別的變異是否一致？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Levene。X，因子 A。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　對 z=abs(x−組平均) 做單因子 F。

**圖表與欄位**　分組箱形與平均 CI。組摘要代表絕對偏差。獨立樣本且組內有變動，平均中心易受極端值影響。適用條件另見「groups.display」。

**查核**　anova.levene · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-VAR](../research/REFERENCES.md)。


<a id="m12"></a>
### Brown–Forsythe 等變異檢定 · Brown-Forsythe

**研究問題**　離群值存在時組間離散是否不同？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Brown-Forsythe。X，因子 A。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　對 z=abs(x−組中位數) 做單因子 F。

**圖表與欄位**　分組箱形與平均 CI。比較中位中心偏差。小組或大量同值會退化，這裡不檢定組別平均。適用條件另見「groups.display」。

**查核**　anova.bf · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-VAR](../research/REFERENCES.md)。


<a id="m13"></a>
### 平衡雙因子變異數分析 · Balanced two-way ANOVA

**研究問題**　兩因子及交互作用是否解釋平均變化？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Balanced two-way ANOVA。X，因子 A 與 B。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　F項=(SS項/df項)/MSE，MSE 為格內殘差均方。

**圖表與欄位**　效果表與交互作用。先看交互與各格均數。需要等量重複、獨立同方差常態誤差，不接受空格。適用條件另見「完整設計」。

**查核**　anova.two · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-TWO](../research/REFERENCES.md)。


## 非參數統計


<a id="m14"></a>
### Kruskal–Wallis 檢定 · Kruskal-Wallis

**研究問題**　獨立組的分布是否不同？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Kruskal-Wallis。X，因子 A。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　H=(n−1)SS秩組間/SS秩總，ε²=H/(n−1)。

**圖表與欄位**　秩統計量、效果量摘要、效果量。看平均秩與 H。合併同秩，形狀不同不能只解作中位數差。適用條件另見「正式秩分析」。

**查核**　rank.kw · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-NP](../research/REFERENCES.md)。


<a id="m15"></a>
### Friedman 檢定 · Friedman

**研究問題**　同一個體多次測量是否不同？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Friedman。X、Y、Z，受試者 ID。以完整受試區塊為單位，ID 不可空白或重複。

**計算**　無同秩時 Q=12ΣRⱼ²/[n k(k+1)]−3n(k+1)，R 為區塊內秩和，同秩另校正。

**圖表與欄位**　秩統計量、效果量摘要、效果量。看各條件秩。每人一列、至少三次可比量測，排除須整個區塊，重複 ID 不可用。適用條件另見「正式秩分析」。

**查核**　rank.friedman · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-NP](../research/REFERENCES.md)。


## 偏相關與設計矩陣


<a id="m16"></a>
### 多控制偏相關 · Partial Pearson QR

**研究問題**　調整多個控制變數後關聯如何？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Partial Pearson QR。X、Y 作兩目標，Z 和 W 作控制量。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　X、Y 各投影至含截距控制矩陣 D 的正交補後求相關，df=n−rank(D)−1。

**圖表與欄位**　偏相關、秩與條件數摘要、效果量。同一完整列樣本，檢查秩與有效自由度。共線或零殘差時不得強行解讀。適用條件另見「共同有效列、QR」。

**查核**　partial.multi · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-QR](../research/REFERENCES.md)。


<a id="m17"></a>
### 序列平方和雙因子分析 · Type I ANOVA

**研究問題**　依序加入因子能解釋多少殘差？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Type I ANOVA。X，A 然後 B。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　SSⅠ=SSE前−SSE後，依 A、B、A×B 逐步加入。

**圖表與欄位**　效果表與條件式交互作用圖。比較各項 F。不平衡資料下順序影響答案，須註明順序。適用條件另見「cell.means 可用時」。

**查核**　anova.seq · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-QR](../research/REFERENCES.md)。


<a id="m18"></a>
### 邊際平方和雙因子分析 · Type II ANOVA

**研究問題**　控制另一主效應後是否有額外解釋力？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Type II ANOVA。X，A 與 B。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　SSⅡ(A)=SSE(B)−SSE(A+B)，B 對稱。

**圖表與欄位**　效果表與條件式交互作用圖。檢視交互作用與殘差。主效應比較不調整含該項的交互，交互強時優先看各格。適用條件另見「cell.means 可用時」。

**查核**　anova.marginal · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-QR](../research/REFERENCES.md)。


<a id="m19"></a>
### 調整平方和雙因子分析 · Type III ANOVA

**研究問題**　其他項保留時指定效果可估嗎？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Type III ANOVA。X，A 與 B。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　SSⅢ=SSE(移除指定項但保留交互)−SSE完整，依總和對比。

**圖表與欄位**　效果表與條件式交互作用圖。核對編碼、秩及各格樣本。空格或不可估效果不補值，不能套用參考組係數直接作邊際解釋。適用條件另見「cell.means 可用時」。

**查核**　anova.adjusted · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-QR](../research/REFERENCES.md)。


## 事後比較


<a id="m20"></a>
### Tukey 全對比較 · Tukey HSD / Kramer

**研究問題**　等變異組別哪些均數有差？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Tukey HSD / Kramer。X，因子 A。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　q=abs(平均ᵢ−平均ⱼ)/√[MSE(1/nᵢ+1/nⱼ)/2]。

**圖表與欄位**　差值與同時 CI。看調整 p 與同時區間是否跨 0。獨立等變異，組數不等用 Kramer，勿重複校正。適用條件另見「適用事後比較」。

**查核**　anova.tukey · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-RANGE](../research/REFERENCES.md)。


<a id="m21"></a>
### Games–Howell 比較 · Games-Howell

**研究問題**　異變異組別哪些均數有差？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Games-Howell。X，因子 A。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　vᵢ=sᵢ²/nᵢ，q=abs(差)/√[(vᵢ+vⱼ)/2]，自由度依 Welch 配對。

**圖表與欄位**　差值與同時 CI。看逐對差與調整 p。各組需可估變異，小樣本近似有限。適用條件另見「適用事後比較」。

**查核**　anova.games · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H5-RANGE](../research/REFERENCES.md)。


## 迴歸模型


<a id="m22"></a>
### 普通最小平方法迴歸 · Linear regression

**研究問題**　X 能解釋連續結果的平均變化嗎？

**示例**　匯入 [B.csv](../research/benchmarks/phase_h/maturity/B.csv)，選 Linear regression。Count 作示範反應、X 作預測量。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　最小化 Σ(y−Xβ)²，殘差 e=y−ŷ，R²=1−SSE/SST。

**圖表與欄位**　係數 CI、擬合、殘差、QQ、尺度位置、預測、適用時 Cook D、VIF。讀斜率及區間，檢查殘差、槓桿及 Cook。此處 Count 僅示範，計數建模應另檢查 Poisson，常規推論要求獨立同方差誤差。適用條件另見「有效設計矩陣」。

**查核**　model.ols · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H6-OLS](../research/REFERENCES.md)。


<a id="m23"></a>
### 含展開項線性模型 · Linear with terms

**研究問題**　組別是否改變斜率？

**示例**　匯入 [B.csv](../research/benchmarks/phase_h/maturity/B.csv)，選 Linear with terms。Count、X，Arm 分類，使用有效參考水準與交互項。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　ŷ=β₀+β₁x+β₂g+β₃xg，g 為示例二元指示，更多水準需更多欄。

**圖表與欄位**　係數 CI、預測、殘差、QQ、適用時 Cook D、VIF。β₃ 是斜率差，β₁ 依編碼而定。確認參考組與秩，不外推未見類別。適用條件另見「儲存的設計映射」。

**查核**　model.linear · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H6-TERMS](../research/REFERENCES.md)。


<a id="m24"></a>
### 二元邏輯斯迴歸 · Binary logistic

**研究問題**　共變數與事件勝算如何相關？

**示例**　匯入 [B.csv](../research/benchmarks/phase_h/maturity/B.csv)，選 Binary logistic。Event 為結果，X 作預測量。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　log[p/(1−p)]=Xβ，OR=exp(βⱼ)。

**圖表與欄位**　係數 CI、擬合與殘差、比值表。看係數、勝算比與 CI。獨立二元結果、避免分離與共線，OR 不等於風險比。適用條件另見「GLM 收斂結果」。

**查核**　model.logit · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H6-GLM](../research/REFERENCES.md)。


<a id="m25"></a>
### Poisson 迴歸 · Poisson

**研究問題**　曝露量不同時事件率如何變化？

**示例**　匯入 [B.csv](../research/benchmarks/phase_h/maturity/B.csv)，選 Poisson。Count、X，Exposure 作正曝露量。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　log μ=Xβ+log T，T 為正曝露量，exp βⱼ 為率比。

**圖表與欄位**　係數 CI、擬合與殘差、比值表。檢查偏差與離散程度。整數計數、獨立、條件均值等於變異，已取 log 的 offset 不可再當曝光量。適用條件另見「GLM 收斂結果」。

**查核**　model.poisson · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H6-GLM](../research/REFERENCES.md)。


## 存活分析


<a id="m26"></a>
### Kaplan–Meier 存活估計 · Kaplan-Meier

**研究問題**　追蹤中存活機率如何變化？

**示例**　匯入 [B.csv](../research/benchmarks/phase_h/maturity/B.csv)，選 Kaplan-Meier。時間 Exposure，Event=1 事件、0 右設限，Arm 可分組。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　S(t)=Π(1−dᵢ/nᵢ)，乘入不晚於 t 的事件，d 為事件數，n 為當時風險集。

**圖表與欄位**　存活階梯、設限、信賴帶、風險集、組間比較。讀階梯、設限、在險人數與中位存活。需非資訊性設限，曲線未達一半不報有限中位數。適用條件另見「有效事件與設限」。

**查核**　survival.km · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H7-KM](../research/REFERENCES.md)。


<a id="m27"></a>
### Cox 比例風險模型 · Cox proportional hazards

**研究問題**　調整共變數後瞬時危險率如何變化？

**示例**　匯入 [B.csv](../research/benchmarks/phase_h/maturity/B.csv)，選 Cox proportional hazards。時間 Exposure，Event 指標，X 共變數。練習採完整列，若選排除，模型須在共同有效列上估計。

**計算**　h(t)=h₀(t)exp(Xβ)，HR=exp(βⱼ)，同時事件須記 Efron 或 Breslow。

**圖表與欄位**　log HR、基準風險、個別預測、Schoenfeld、鞅與離差殘差。看 HR、區間與 Schoenfeld 殘差的時間趨勢。假定比例風險、獨立右設限；不以單一檢定判定模型有效。適用條件另見「模型 baseline 可用」。

**查核**　model.cox · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H7-COX](../research/REFERENCES.md)。


## 流行病學與診斷試驗


<a id="m28"></a>
### 世代風險比較 · Cohort - risk

**研究問題**　同一追蹤期內兩組發病風險差多少？

**示例**　匯入 [C.csv](../research/benchmarks/phase_h/maturity/C.csv)，選 Cohort - risk。Exposure 曝露、Outcome 事件。所有角色完整且合法，遇缺失拒絕。

**計算**　RR=u/v，RD=u−v，u、v 為曝露與對照組事件比例。

**圖表與欄位**　可估計區間、適用的 2×2、研究設計摘要。看相對與絕對差及區間，需起初有風險、完整共同追蹤，不可用病例對照比例估風險。適用條件另見「依設計及分母」。

**查核**　epi.cohort · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI](../research/REFERENCES.md)。


<a id="m29"></a>
### 橫斷盛行比較 · Cross-section - prevalence

**研究問題**　同一時點盛行比例是否不同？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Cross-section - prevalence。Exposure、Event。所有角色完整且合法，遇缺失拒絕。

**計算**　PR=u/v，PD=u−v，u、v 為兩組當時盛行比例。

**圖表與欄位**　可估計區間、適用的 2×2、研究設計摘要。讀盛行比與差，須具代表性，時間先後未知不可稱發生率。適用條件另見「依設計及分母」。

**查核**　epi.cross · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI](../research/REFERENCES.md)。


<a id="m30"></a>
### 病例對照勝算比 · Case-control - OR

**研究問題**　病例與對照的曝露勝算如何比較？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Case-control - OR。Exposure、Event，按疾病抽樣。所有角色完整且合法，遇缺失拒絕。

**計算**　OR=ad/(bc)，a、b 為曝露病例與非病例，c、d 為未曝露病例與非病例。

**圖表與欄位**　可估計區間、適用的 2×2、研究設計摘要。檢查四格及區間。非配對且對照具代表性，零格可能不可估，不推算 RR 或 RD。適用條件另見「依設計及分母」。

**查核**　epi.casecontrol · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI](../research/REFERENCES.md)。


<a id="m31"></a>
### 人時發生率 · Incidence per person-time

**研究問題**　每單位在險追蹤時間有多少事件？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Incidence per person-time。Time 為正人時、Event 為事件。所有角色完整且合法，遇缺失拒絕。

**計算**　率=ΣEvent/ΣTime，計數以 Poisson 建立區間。

**圖表與欄位**　可估計區間、適用的 2×2、研究設計摘要。看率與時間單位。統一人時尺度、追蹤至首次事件或截止，不能解讀成機率。適用條件另見「依設計及分母」。

**查核**　epi.incidence · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI](../research/REFERENCES.md)。


<a id="m32"></a>
### 人時死亡率 · Mortality per person-time

**研究問題**　每單位人時死亡數為何？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Mortality per person-time。Time、Event，將 1 定義為死亡。所有角色完整且合法，遇缺失拒絕。

**計算**　死亡率=D/T，D 為死亡總數、T 為總人時。

**圖表與欄位**　可估計區間、適用的 2×2、研究設計摘要。看計數、總人時與 Poisson 區間。死亡定義與觀察窗須一致，不能當作累積死亡風險。適用條件另見「依設計及分母」。

**查核**　epi.mortality · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI](../research/REFERENCES.md)。


<a id="m33"></a>
### 高分陽性診斷評估 · Diagnostic - ROC

**研究問題**　提高門檻對辨識能力有何影響？

**示例**　匯入 [hfStudy.csv](../research/benchmarks/phase_h/maturity/hfStudy.csv)，選 Diagnostic - ROC。Score、Event，閾值 0.5。只檢查本方法所用欄位，若有缺失選排除，核對有效 n。

**計算**　分數≥閾值為陽，敏感度=TP/(TP+FN)，特異度=TN/(TN+FP)，AUC=P(陽例分數較高)+0.5P(同分)。

**圖表與欄位**　ROC、門檻預覽、混淆矩陣。看 ROC 橫軸假陽性率、縱軸敏感度。需可信參考標準與兩類，退化資料不強報精確區間。適用條件另見「依設計及分母」。

**查核**　epi.diagnostic · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI](../research/REFERENCES.md)。


<a id="m34"></a>
### 試驗不良事件比較 · Trial - adverse event

**研究問題**　每多一個或少一個不良事件需多少人？

**示例**　匯入 [C.csv](../research/benchmarks/phase_h/maturity/C.csv)，選 Trial - adverse event。Exposure 當隨機分派、Outcome 當不良事件。所有角色完整且合法，遇缺失拒絕。

**計算**　以不良事件為例，u 為介入組風險、v 為比較組風險，RD=u−v。若 RD>0，NNH=1/RD。若 RD<0，NNT=−1/RD。風險差為零時無有限倒數。若區間跨零，分別報告有利及有害方向延伸至無窮的區間，不連成單一有限區間。

**圖表與欄位**　可估計區間、適用的 2×2、研究設計摘要。共同期限與完整追蹤，報告方向，整人上取整。差值區間跨零不可報單一有限區間。適用條件另見「依設計及分母」。

**查核**　epi.trial · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI2](../research/REFERENCES.md)。


<a id="m35"></a>
### 族群歸因分率 · Cohort - population AF

**研究問題**　假定移除曝露可減少多少事件？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Cohort - population AF。Exposure、Event，全資料嚴格缺失政策。所有角色完整且合法，遇缺失拒絕。

**計算**　AF=1−v/u，PAF=1−v/p，p 是整體風險。

**圖表與欄位**　可估計區間、適用的 2×2、研究設計摘要。分清曝露組與族群分母。需代表性與一致性、正值性、無未測混雜，否則只作比較。適用條件另見「依設計及分母」。

**查核**　epi.population · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI2](../research/REFERENCES.md)。


<a id="m36"></a>
### 兩組人時率比較 · Incidence by exposure

**研究問題**　發生率相對及絕對差多少？

**示例**　匯入 [C.csv](../research/benchmarks/phase_h/maturity/C.csv)，選 Incidence by exposure。Time 人時、Outcome 事件、Exposure 分組。所有角色完整且合法，遇缺失拒絕。

**計算**　rᵢ=Kᵢ/Tᵢ，IRR=r₁/r₀，差=r₁−r₀。

**圖表與欄位**　可估計區間、適用的 2×2、研究設計摘要。看各組人時、事件數、率比與可估區間。獨立計數、同單位，小事件數不強推常態區間。適用條件另見「依設計及分母」。

**查核**　epi.rates · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI2](../research/REFERENCES.md)。


<a id="m37"></a>
### 分層世代分析 · Stratified cohort

**研究問題**　調整分層後共同風險比為何？

**示例**　匯入 [C.csv](../research/benchmarks/phase_h/maturity/C.csv)，選 Stratified cohort。Exposure、Outcome、Arm 分層。所有角色完整且合法，遇缺失拒絕。

**計算**　RRmh=Σ(a n₀/n)/Σ(c n₁/n)，a、c 是組內事件，n₁、n₀ 是兩組人數。

**圖表與欄位**　分層森林圖與 MH 摘要。看分層方向及共同估計，須各層可比較。勝算同質性不等同風險比同質性。適用條件另見「依設計及分母」。

**查核**　epi.mh · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI2](../research/REFERENCES.md)。


<a id="m38"></a>
### 分層病例對照 · Stratified case-control

**研究問題**　各層曝露勝算關聯是否一致？

**示例**　匯入 [C.csv](../research/benchmarks/phase_h/maturity/C.csv)，選 Stratified case-control。Exposure、Outcome、Arm 分層。所有角色完整且合法，遇缺失拒絕。

**計算**　ORmh=Σ(ad/n)/Σ(bc/n)，四格依病例對照定義，n 為層大小。

**圖表與欄位**　分層森林圖與 MH 摘要。看共同 OR、CMH 與異質性警告。稀疏格限制近似，不能以共同 OR 隱藏反向效果。適用條件另見「依設計及分母」。

**查核**　epi.mhcc · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI2](../research/REFERENCES.md)。


<a id="m39"></a>
### 直接標準化 · Direct standardization

**研究問題**　調整標準族群組成後的率為何？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Direct standardization。Event 為計數、ID 唯一層、Time 人時、Reference 標準權重。所有角色完整且合法，遇缺失拒絕。

**計算**　R=Σ(wᵢDᵢ/Tᵢ)/Σwᵢ。

**圖表與欄位**　可估計區間、適用的 2×2、研究設計摘要。看分層貢獻與加權率。預先對齊層別，標準權重總和必須為正，不補缺層。適用條件另見「依設計及分母」。

**查核**　epi.direct · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI2](../research/REFERENCES.md)。


<a id="m40"></a>
### 標準化死亡比 · Mortality - SMR

**研究問題**　死亡觀察數相對預期數多寡？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Mortality - SMR。Event 為死亡數、ID 層、Time、Reference 外部死亡率。所有角色完整且合法，遇缺失拒絕。

**計算**　SMR=ΣDᵢ/Σ(Tᵢrᵢ)，r 為外部率。

**圖表與欄位**　可估計區間、適用的 2×2、研究設計摘要。比較觀察與預期及比值 1。單位一致、預期數正，不把間接標準化當族群絕對率。適用條件另見「依設計及分母」。

**查核**　epi.smr · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI2](../research/REFERENCES.md)。


<a id="m41"></a>
### 標準化發生比 · Incidence - SIR

**研究問題**　發生觀察數是否高於預期？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Incidence - SIR。Event 為新發數、ID 層、Time、Reference 外部發生率。所有角色完整且合法，遇缺失拒絕。

**計算**　SIR=ΣKᵢ/Σ(Tᵢrᵢ)，K 為新發事件。

**圖表與欄位**　可估計區間、適用的 2×2、研究設計摘要。看比值與區間。人時與參考率尺度一致，避免比較不同參考系統。適用條件另見「依設計及分母」。

**查核**　epi.sir · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI2](../research/REFERENCES.md)。


<a id="m42"></a>
### 低分陽性診斷評估 · Diagnostic - low positive

**研究問題**　分數愈低愈可能陽性時如何判讀？

**示例**　匯入 [C.csv](../research/benchmarks/phase_h/maturity/C.csv)，選 Diagnostic - low positive。Exposure 作示意分數、Outcome 參考，閾值 0.5。所有角色完整且合法，遇缺失拒絕。

**計算**　分數≤閾值判陽，AUC=P(陽例分數較低)+0.5P(同分)。

**圖表與欄位**　ROC、門檻預覽、混淆矩陣。須事先指定方向。看閾值與混淆矩陣，二元分數只有有限切點，預測值受盛行率影響。適用條件另見「依設計及分母」。

**查核**　epi.low · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H8-EPI2](../research/REFERENCES.md)。


## 多變量分析與分群


<a id="m43"></a>
### K 平均分群 · K-means++

**研究問題**　如何在平方歐氏尺度劃分群集？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 K-means++。X、Y、Z，k=3，種子 17，記錄起點數。整列排除或遇缺失失敗；保留來源列 ID。

**計算**　最小化 W=Σ‖xᵢ−中心ᵍ‖²，中心為群平均；輪廓=(b−a)/max(a,b)，a 為群內平均距離，b 為最近他群平均距離。

**圖表與欄位**　前兩變數分群、各群中心、群大小、收斂、手肘、輪廓係數與 PCA 投影。看 W、群大小與收斂，標籤可置換，局部最優不保證全域。手肘與輪廓受規模限制。適用條件另見「標記及原始列識別」。

**查核**　cluster.lloyd · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H9-KM](../research/REFERENCES.md)。


<a id="m44"></a>
### 共變異數主成分 · PCA covariance

**研究問題**　原尺度變異集中在哪些方向？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 PCA covariance。X、Y、Z，以完整列，保留兩成分。整列排除或遇缺失失敗；保留來源列 ID。

**計算**　中心化 X=UΣVᵀ，得分 XV，載荷 V，λ=σ²/(n−1)。

**圖表與欄位**　陡坡、累積比例、得分、載荷、雙尺度圖、未保留變異比例。讀陡坡及累積比例。量綱影響方向，近重根比較子空間，符號可翻轉。適用條件另見「同一完整樣本，雙標需兩成分」。

**查核**　pca.cov · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H9-PCA](../research/REFERENCES.md)。


<a id="m45"></a>
### 相關主成分 · PCA correlation

**研究問題**　標準化後哪些變數共同變動？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 PCA correlation。X、Y、Z，以完整列，保留兩成分。整列排除或遇缺失失敗；保留來源列 ID。

**計算**　Z 為逐欄中心化除樣本標準差，得分 ZV，λ/Σλ 為解釋比例。

**圖表與欄位**　陡坡、累積比例、得分、載荷、雙尺度圖、未保留變異比例。讀得分與載荷的不同尺度。常數不能標準化，成對缺失相關矩陣不可直接替代完整列。適用條件另見「同一完整樣本，雙標需兩成分」。

**查核**　pca.cor · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H9-PCA](../research/REFERENCES.md)。


<a id="m46"></a>
### 階層式分群 · Hierarchical clustering

**研究問題**　依相異度如何逐步合併樣本？

**示例**　匯入 [hx.csv](../research/benchmarks/phase_h/maturity/hx.csv)，選 Hierarchical clustering。X、Y、Z，Ward，高度 8，關閉標準化。整列排除或遇缺失失敗；保留來源列 ID。

**計算**　Ward 高度=√[2n₁n₂/(n₁+n₂)]×中心距離，n 為兩群大小。

**圖表與欄位**　完整列群號、群大小、樹狀圖、散點、PCA 投影。看合併高度與成員，例得 10 群。Ward 須歐氏，來源限 512 列、32 欄，樹枝順序不唯一。適用條件另見「2–512 來源列，歐氏，依高度或群數」。

**查核**　cluster.tree · [方法與假設](../research/STATISTICAL_METHODS_REGISTER.md) · [數值驗證](../research/STATISTICAL_VALIDATION.md) · [文獻 H9-TREE](../research/REFERENCES.md)。

## 樣本數與檢定力

Statistics 清單末端的試算與保存的研究結果分開。先選單一平均、配對差、獨立兩平均或單一／兩比例，設定效果、標準差或基線比例、α、目標檢定力、尾側、適用的組別比例及流失率。單平均雙尾常態近似 n=ceil(((z₁₋α/₂+z₁₋β)σ/差值)²)。例如 α=.05、power=.8、σ=1、差值=.5，基礎樣本約 32；流失率 10% 時再向上取整到 36。配對設計用差值的標準差。這是設計假設下的試算，不能保證實際達到指定檢定力。未提供檢定力曲線操作。

## 實作與再驗證

[方法登錄與派送](../../src/StatisticalEngine.cpp)、[原生變數角色](../../src/Standalone/StatisticsWorkspace.inl)、[核心測試](../../tests/StatisticalEngineTests.cpp)、[結果持久化](../research/ANALYSIS_PERSISTENCE.md) 分層維護。讀者應先看當前方法及數值紀錄，再用來源 ID 查原始文獻。方法登錄的識別碼可能對應一組共同來源，並非每一列均有同名論文。
