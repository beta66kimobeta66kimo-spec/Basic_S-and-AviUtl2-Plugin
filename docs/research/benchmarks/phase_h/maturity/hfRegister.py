"""Generate the coverage index from the real method registry and native driver logs."""
import re, csv
from pathlib import Path
d=Path(__file__).resolve().parent
root=d.parents[4]
src=(root/'src/StatisticalEngine.cpp').read_text(encoding='utf-8-sig')
items=re.findall(r'\{"([^"]+)","([^"]+)","([^"]+)","([^"]+)",(\w+)\}',src.split('static const std::vector<Method> methods{')[1].split('return methods;')[0])
assert len(items)==len({m[0] for m in items}) and len(items)>=45
views={
'TreeCluster':('完整列群號、群大小、樹狀圖、散點、PCA 投影','2–512 來源列，歐氏，依高度或群數','所有模式跨工作區及高 DPI'),
'Describe':('綜合圖、直方、盒鬚、常態 QQ、ECDF 查值、缺失、序位、ID 檢查','排序快照或分組次數','分頁匯出、敏感角色人工核對'),
'LifeTable':('表格與壽命線、逐列判讀','封閉區間','事件及人年獨立圖'),
'Inference':('估計、虛無值、CI、常態尾端及拒絕域','正式推論輸出','臨界值標籤與極端尾端'),
'Association':('係數、N、p、Holm、散點','v2 同一配對集合，散點 ≤10 變數','配對放大、秩圖、BH 顯示'),
'Partial':('偏相關、t、df 逐列摘要','共同有效列','殘差散點'),
'PartialMulti':('偏相關、秩與條件數摘要','共同有效列、QR','殘差散點'),
'OneWay':('分組箱形與平均 CI','groups.display','診斷與多組分頁'),
'Factorial':('效果表與條件式交互作用圖','cell.means 可用時','非可估計效果、分頁'),
'TwoWay':('效果表與交互作用','完整設計','標記組別與診斷'),
'RankGroups':('秩統計量、效果量摘要','正式秩分析','需配對鍵的連線圖與差值'),
'Linear':('係數 CI、擬合、殘差、QQ、尺度位置、預測','有效設計矩陣','槓桿、Cook、預測帶'),
'ExpandedLinear':('係數 CI、預測、殘差、QQ','儲存的設計映射','別名、VIF 視覺化'),
'Generalized':('係數 CI、擬合與殘差、比值表','GLM 收斂結果','校準、暴露量圖、模型 ROC'),
'KaplanMeier':('存活階梯、設限、信賴帶、風險集、組間比較','有效事件與設限','多時點對齊及極端標籤'),
'Cox':('log HR、基準風險、個別預測、Schoenfeld','模型 baseline 可用','其他殘差圖與長名稱'),
'Epidemiology':('可估計區間、適用的 2×2、研究設計摘要','依設計及分母','參考線與分層標示逐圖覆核'),
'Lloyd':('前兩變數分群、各群中心、群大小、收斂、手肘、輪廓係數與 PCA 投影','標記及原始列識別','大型資料不自動試算手肘曲線'),
'PrincipalComponents':('陡坡、累積比例、得分、載荷、雙尺度圖、未保留變異比例','同一完整樣本，雙標需兩成分','重根及一維長標籤、個別殘差')}
evidence={}
for case in ['design-hfVerifiedA','interaction/design-hfVerifiedB','design-hfVerifiedC']:
    for m in re.findall('^method,(\\d+),rows,', (d/(case+'.txt')).read_text(encoding='utf-8-sig'),re.M):
        evidence[int(m)]=case+'.txt'
run=(d/'hxFull.log').read_text(encoding='utf-8-sig')
for i in re.findall(r'^method,(\d+),modes,',run,re.M):
    f=d/f'hxFull-{i}-export.png'
    if f.is_file() and f.read_bytes()[:8]==b'\x89PNG\r\n\x1a\n':
        evidence[int(i)]=f'[hxFull · PNG](benchmarks/phase_h/maturity/{f.name})'
if 'reopened,4' in (d/'hxH.log').read_text(encoding='utf-8-sig'):
    evidence[46]='[hxH · 樹圖](benchmarks/phase_h/maturity/hxH-3-tree.png)'
with (d/'hxExports.csv').open(encoding='utf-8') as f:
    current={int(item['index']):item for item in csv.DictReader(f)}
lines=['# Statistics 方法 × 顯示模式 · H.Final','',
'由 hfRegister.py 解析 Methods()，依序對照原生驅動 method 索引。每列均保留 Statistics → 結果表格與方法／來源頁。附加模式讀取同一 Result 的 table、outputs、provenance。表格使用完整分析樣本，點選與繪圖不回寫分析。每列 CONDITIONAL 代表尚有補驗。證據檔位於 [maturity](benchmarks/phase_h/maturity)，原生紀錄僅代表方法執行，並未覆蓋每個模式或語系。','',
'|ID|正式方法 / 來源|附加顯示或判讀|可用條件|原生執行證據（每方法一例）|待補 / CONDITIONAL|',
'|---|---|---|---|---|---|']
for i,(mid,name,cat,ref,fn) in enumerate(items):
    v,c,t=views.get(fn,('逐列摘要','有效結果','專用圖及判讀'))
    if mid=='variance.chi2.v1':v='中央 CI、虛無值及摘要';t='非對稱 χ² 尾區'
    if mid in ['anova.games','anova.tukey']:v='差值與同時 CI';c='適用事後比較'
    if mid in ['epi.diagnostic','epi.low']:v='ROC、門檻預覽、混淆矩陣';t='雙向還原及區間標籤'
    if mid in ['epi.mh','epi.mhcc']:v='分層森林圖與 MH 摘要'
    ev=evidence.get(i,'MANUAL PENDING')
    if mid=='describe':ev='hxD1.log'
    if mid=='pca.cor':ev='hfVerifiedPCA.log'
    if i in [2,33,5,44,43]:ev='hfVerifiedStudy.log'
    if i in current:
        row=current[i]
        ev=' · '.join(f'[{label}](benchmarks/phase_h/maturity/{row[key]})' for key,label in [('screen','原生'),('png','PNG'),('log','紀錄')])
    if mid.startswith('partial.') or mid.startswith('rank.'): v+='、效果量'
    if mid=='model.cox': v+='、鞅與離差殘差';t='殘差判讀與高 DPI 長名稱'
    if mid in ('model.ols','model.linear'):v+='、適用時 Cook D、VIF'
    if mid=='life':v+='、死亡人數與區間人年';t='大年齡範圍及雙語檢視'
    lines.append(f'|{i} {mid}|{name} · {ref}|{v}|{c}|{ev}|{t}|')
lines+=['','登錄之外的既有功能另列。樣本數試算有原生參數與估算，檢定力曲線 NOT STARTED。Fisher 精確、χ² 列聯、t、F 及抽樣功能不因底層計算支援即視為已在此 Statistics 清單登錄。階層分群為第 47 個入口。以 hxExports.csv 對應本次原生與 PNG 檔案。解碼、非單色及原生執行不等於所有視圖的標籤、統計語意、主題與互動通過。']
(d.parents[2]/'H_FINAL_METHOD_MATRIX.md').write_text('\n'.join(lines)+'\n',encoding='utf-8')
print(len(items),set(m[4] for m in items)-views.keys())
