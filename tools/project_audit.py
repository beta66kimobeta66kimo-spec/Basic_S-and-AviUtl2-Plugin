"""Windows local audit. No mutation of either tree. Outputs contain private paths."""
import argparse, collections, csv, ctypes as ct, hashlib, json, os, re, shutil, subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ARCH = ROOT.parent / 'Basic_S_Archive'
ROOTS = {'project': ROOT, 'archive': ARCH}
FIXTURE = b'A,B,C,D,E,F,G,H,I,J,K,L\r\n' + b'1,2,3,4,5,6,7,8,9,10,11,12\r\n'*100000
FIXHASH = hashlib.sha256(FIXTURE).hexdigest()
INPUTS = ROOT/'docs/validation/rc47/final/inputs.csv'
MANIFEST = ARCH/'manifests/pr118f-h47r.csv'
RC = 'dist/Basic_S_v2.0_Windows_RC47b/'
BUILD = {'build','build_pr120','build-pr118f'}
OLD = 'historical_builds/pr118f-h47r/'

def plain(path):
    for p in [path,*path.parents]:
        if p.lstat().st_file_attributes & 1024:
            raise ValueError(f'Reparse point {p}')

def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()

def git(*args):
    return subprocess.check_output(['git','--no-optional-locks','-C',ROOT,*args]).decode('utf8')

def read(path):
    with path.open(encoding='utf-8-sig',newline='') as f:
        return list(csv.DictReader(f))

def write(path,fields,rows):
    with path.open('x',encoding='utf-8-sig',newline='') as f:
        w = csv.writer(f)
        w.writerow(fields.split())
        w.writerows(rows)

# GetCompressedFileSizeW can return logical length for ordinary streams.
# FileStandardInfo reports actual allocated bytes, including resident files.
from ctypes import wintypes as wt
class Standard(ct.Structure):
    _fields_=[('allocation',ct.c_longlong),('size',ct.c_longlong),('links',wt.DWORD),
              ('pending',ct.c_byte),('directory',ct.c_byte)]
kernel=ct.WinDLL('kernel32',use_last_error=True)
kernel.CreateFileW.restype=wt.HANDLE
kernel.CreateFileW.argtypes=[wt.LPCWSTR,wt.DWORD,wt.DWORD,wt.LPVOID,wt.DWORD,wt.DWORD,wt.HANDLE]
kernel.GetFileInformationByHandleEx.argtypes=[wt.HANDLE,ct.c_int,wt.LPVOID,wt.DWORD]
kernel.CloseHandle.argtypes=[wt.HANDLE]
def allocation(p):
    h=kernel.CreateFileW(str(p),0,7,None,3,0x00200000,None)
    if h==wt.HANDLE(-1).value:
        raise ct.WinError(ct.get_last_error())
    s=Standard()
    try:
        if not kernel.GetFileInformationByHandleEx(h,1,ct.byref(s),ct.sizeof(s)):
            raise ct.WinError(ct.get_last_error())
        return s.allocation,s.links
    finally:
        kernel.CloseHandle(h)

def classify(area,p,g,h,inputs,archived):
    top=p.split('/')[0]
    if area=='archive':
        if p in archived:
            return 'KEEP-HISTORY','archived-build','PR118 restore manifest'
        return 'PRIVATE','audit','local records, preserve'
    if p in inputs:
        return 'KEEP-CORE','test-data' if 'public_data/' in p else 'source','verified RC input'
    if p.startswith(RC):
        return 'KEEP-RELEASE','current-kit','release baseline'
    if top=='dist':
        return 'KEEP-HISTORY','prior-kit','distinct build identity'
    if top in ('.git','.vscode'):
        return 'PRIVATE','metadata','local history or settings'
    if top in BUILD or top=='Testing':
        if re.fullmatch(r'build_pr120/batch-d0[1-4]\.csv',p) and g=='untracked' and h==FIXHASH:
            return 'DUPLICATE','test-data','D47 generated copy, retain batch-h8-100000-r1.csv'
        if '/batch-' in p and h==FIXHASH:
            return 'REGENERABLE','test-data','synthetic control'
        if p.endswith(('.png','.csv','.bspj','.log','.json','.tsv')):
            return 'KEEP-RESEARCH','evidence','possible raw evidence'
        if p.endswith(('.obj','.lib','.ilk','.exe','.dll','.pdb','.pch','.idb','.tlog','.vcxproj')):
            return 'KEEP-HISTORY','dev-build' if top=='build_pr120' else 'legacy-build','exact historical source not established'
        return 'UNKNOWN','build-other','mixed tree'
    if 'benchmarks/' in p or 'validation/' in p or top=='research':
        return 'KEEP-RESEARCH','evidence','research or validation'
    if top=='docs' or p.endswith(('.txt','.md','.cff')):
        return 'KEEP-CORE','documentation','documentation'
    if top=='tools' or g=='tracked':
        return 'KEEP-CORE','development','tool or tracked'
    return 'UNKNOWN','unknown','review before changing'

def audit(out):
    for base in ROOTS.values():
        plain(base)
        if out.is_relative_to(base):
            raise ValueError('Use new external output')
    out.mkdir(parents=True,exist_ok=False)
    start=shutil.disk_usage(ROOT).free
    tracked=set(git('ls-files','-z').split('\0'))
    other=set(git('ls-files','--others','--exclude-standard','-z').split('\0'))
    ignored=set(git('ls-files','--others','-i','--exclude-standard','-z').split('\0'))
    inputs={r['path']:r['sha256'] for r in read(INPUTS)}
    archived={r['to'].removeprefix(ARCH.name+'/'):r['sha256'].lower() for r in read(MANIFEST)}
    files=[]
    dirs=collections.defaultdict(lambda:[0,0,0])
    groups=collections.defaultdict(list)
    refs=collections.defaultdict(set)
    counts=collections.defaultdict(lambda:[0,0,0])
    def fail(e):
        raise e
    for area,base in ROOTS.items():
        for folder,sub,names in os.walk(base,onerror=fail):
            d=Path(folder).relative_to(base)
            dirs[area,d.as_posix()]
            for name in sub:
                plain(Path(folder,name))
            for name in names:
                path=Path(folder,name)
                p=(d/name).as_posix()
                s=path.lstat()
                if s.st_file_attributes & 1024:
                    raise ValueError(path)
                h=digest(path)
                a,links=allocation(path)
                if (s.st_size,s.st_mtime_ns)!=(path.stat().st_size,path.stat().st_mtime_ns):
                    raise ValueError(f'Changed during scan {path}')
                g=('external' if area=='archive' else 'metadata' if p.startswith('.git/') else
                   'tracked' if p in tracked else 'untracked' if p in other else 'ignored' if p in ignored else 'UNKNOWN')
                kind,scope,reason=classify(area,p,g,h,inputs,archived)
                ext=path.suffix.lower() or 'none'
                if area=='project' and p.split('/')[0] not in BUILD|{'.git','dist'} and ext in (
                        '.cpp','.h','.rc','.inl','.py','.ps1','.cs','.md','.txt','.json','.cmake','.bspj','.xml','.html'):
                    content=path.read_bytes().lower().replace(b'\0',b'')
                    for ref in set(re.findall(rb'(?<![\w.-])[\w.-]{1,240}\.[a-z0-9]{1,10}\b',content)):
                        refs[ref.decode('ascii')].add(p)
                for parent in [d,*d.parents]:
                    v=dirs[area,parent.as_posix()]
                    v[0]+=1
                    v[1]+=s.st_size
                    v[2]+=a
                for label,key in [('class',kind),('scope',scope),('git',g),('extension',ext)]:
                    v=counts[area,label,key]
                    v[0]+=1
                    v[1]+=s.st_size
                    v[2]+=a
                groups[h].append((area,p,s.st_size,a,kind))
                files.append([p,area,s.st_size,a,h,ext,g,'UNKNOWN',
                              'verified' if h==FIXHASH else 'UNKNOWN',
                              'preserve' if kind=='KEEP-RESEARCH' else 'none' if kind=='DUPLICATE' else 'UNKNOWN',
                              'yes' if p in inputs or p.startswith(RC) else 'UNKNOWN',kind,
                              'approval required' if kind=='DUPLICATE' else 'retain',
                              'low' if kind=='DUPLICATE' else 'protected' if kind.startswith('KEEP') else 'UNKNOWN',
                              reason,scope,links,int(bool(s.st_file_attributes&2048))])
        print(area,dirs[area,'.'],flush=True)
    fields='relative_path root_directory file_size allocated_size sha256 file_type git_status reference_status reproducibility research_value release_dependency retention_class recommended_action risk_level reason scope links compressed'
    index={(r[1],r[0]):r[4] for r in files}
    for row in files:
        n=len(refs[Path(row[0]).name.lower()])
        if n:
            row[7]=f'{n} basename matches'
    write(out/'files.csv',fields,files)
    write(out/'references.csv','basename possible_consumer',((k,x) for k in sorted(refs) for x in sorted(refs[k])))
    write(out/'largest100.csv',fields,sorted(files,key=lambda x:-x[2])[:100])
    write(out/'D47.csv',fields,[r for r in files if r[11]=='DUPLICATE'])
    write(out/'duplicates.csv','sha256 root path bytes allocated retention',((h,*r) for h,v in groups.items() if len(v)>1 for r in v))
    tree=[(*k,*v) for k,v in sorted(dirs.items())]
    header='root path files bytes allocated'
    write(out/'tree.csv',header,tree)
    write(out/'largest50.csv',header,sorted([r for r in tree if r[1]!='.'],key=lambda x:-x[3])[:50])
    for area in ROOTS:
        own=[r for r in files if r[1]==area]
        write(out/(area+'-100.csv'),fields,sorted(own,key=lambda x:-x[2])[:100])
        subdirs=[r for r in tree if r[0]==area and r[1]!='.']
        write(out/(area+'-50.csv'),header,sorted(subdirs,key=lambda x:-x[3])[:50])
        write(out/(area+'-levels.csv'),header,(r for r in subdirs if r[1].count('/')<2))
        print(area,'duplicate groups',sum(n>1 for n in collections.Counter(r[4] for r in own).values()))
    write(out/'categories.csv','root grouping key files bytes allocated',((*k,*v) for k,v in sorted(counts.items())))
    for area,expected in [('project',inputs),('archive',archived)]:
        bad=[p for p,h in expected.items() if index.get((area,p))!=h]
        if bad:
            raise ValueError(bad[:5])
    report=dict(head=git('rev-parse','HEAD').strip(),free_start=start,free_end=shutil.disk_usage(ROOT).free,
                inputs=len(inputs),archived=len(archived),links=sum(r[16]>1 for r in files),
                duplicate_groups=sum(len(v)>1 for v in groups.values()),
                redundant_logical=sum((len(v)-1)*v[0][2] for v in groups.values()),
                totals={k:dirs[k,'.'] for k in ROOTS})
    print(report)
    (out/'summary.json').write_text(json.dumps(report,indent=2),encoding='utf8')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output',type=Path)
    audit(parser.parse_args().output.resolve())
