"""Read only recorded samples, preserve historical hfMeasured.csv."""
import csv, re, hashlib
from pathlib import Path
from math import ceil
from PIL import Image
d=Path(__file__).parent
def rows(name):
    f=d/(name+'.log')
    return list(csv.reader(f.read_text('utf-8-sig').splitlines())) if f.is_file() else []
def digest(file):
    return hashlib.sha256(file.read_bytes()).hexdigest()
def summary(tag,key,values):
    x=sorted(map(float,values))
    n=len(x)
    if n:out.writerow([tag,key,n,x[ceil(n/2)-1],x[ceil(.95*n)-1] if n>=20 else '',x[-1]])
with open(d/'hxPerformance.csv','w',newline='') as f:
    out=csv.writer(f)
    out.writerow(['tag','boundary_ms','n','p50','p95','max'])
    for tag in ['hxFinalD','hxLarge']:
        sample=[r for r in rows(tag) if r and r[0]=='mode']
        if len(sample)<97:continue
        assert [r[1] for r in sample[7:97]]==['2','6' if tag=='hxFinalD' else '7','0']*30
        for j,stage in enumerate(['dispatch','paint','dwm'],2):
            summary(tag,'cold.overview.'+stage,[sample[0][j]])
            for offset,name in enumerate(['overview','ecdf','table']):
                summary(tag,'warm.'+name+'.'+stage,[r[j] for r in sample[7+offset:97:3]])
    for tag in ['hfLatestCross','hxBoard']:
        cross=[r for r in rows(tag) if r and r[0]=='cross']
        first=[r for r in rows(tag) if r and r[0]=='initial']
        if len(cross)!=34 or len(first)!=34:continue
        for name,region in [('cold',slice(3)),('warm',slice(3,33)),('updated',slice(33,None))]:
            summary(tag,name+'.first',[r[2] for r in first[region]])
            for i,boundary in enumerate(['dispatch','ready.paint','dwm'],4):
                summary(tag,name+'.'+boundary,[r[i] for r in cross[region]])
    for tag in ['hfLatestLife','hxLife']:
        for name in ['data-pad','pad-data','board-vis','vis-data','data-board']:
            a=[r for r in rows(tag) if r[:2]==['extra',name]]
            summary(tag,name+'.dwm',[r[3] for r in a[1:]])
        for name in ['sizing','resize']:
            summary(tag,name,[r[2] for r in rows(tag) if r and r[0]==name])
evidence={}
for tag in ['design-hxCaseA','interaction/design-hxCaseB','design-hxCaseC']:
    log=d/(tag+'.txt')
    if not log.is_file():continue
    text=log.read_text('utf-8-sig')
    if 'reopenBoard,1' not in text:continue
    for m in re.findall(r'^method,(\d+),rows,\d+',text,re.M):
        evidence[int(m)]=(tag+'.txt',f'{tag}-{m}-export.png',f'{tag}-{m}-view2.png')
for tag in ['hxFinalStudy','hxFinal26']:
    for r in rows(tag):
        if r and r[0]=='method':
            m=int(r[1])
            base=f'{tag}-{m}'
            evidence[m]=(tag+'.log',base+('-2' if tag=='hxFinalStudy' else '')+'-export.png',base+'-2.png')
if ['reopened','4'] in rows('hxFinalTree'):
    evidence[46]=('hxFinalTree.log','hxFinalTree-3-tree.png','hxFinalTree-restored.png')
with open(d/'hxExports.csv','w',newline='') as f:
    out=csv.writer(f)
    out.writerow(['index','log','png','screen','width','height','sha256'])
    for i,(log,png,screen) in sorted(evidence.items()):
        a=d/png
        if not a.exists() or not (d/screen).exists():
            print('pending',i,png,screen)
            continue
        with Image.open(a) as im:
            im.load()
            assert im.format=='PNG' and min(im.size)>50 and any(lo<hi for lo,hi in im.convert('RGB').getextrema()),a
            out.writerow([i,log,png,screen,*im.size,digest(a)])
print('PNG + native screenshot pairs',len((d/'hxExports.csv').read_text().splitlines())-1)
