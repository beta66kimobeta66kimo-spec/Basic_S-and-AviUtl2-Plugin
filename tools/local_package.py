"""Generate or check a local Windows review kit. No network, overwrites or publishing."""
import argparse, hashlib, re, subprocess
from pathlib import Path
import ntpath, shutil, os

root = Path(__file__).resolve().parents[1]
p = argparse.ArgumentParser()
p.add_argument('dest', type=Path)
p.add_argument('--exe', type=Path)
p.add_argument('--verify',action='store_true')
args=p.parse_args()
out=args.dest.resolve()
m=root/'docs/research/benchmarks/phase_h/maturity'
images=['hchxStep-probe-0.png','hchxTransfer-restored.png','hchcBoardTree-probe1.png']
guide=['README.md','TUTORIALS.md','PRIVACY.md','KNOWN_LIMITATIONS.md','USAGE_GUIDELINES.md']
samples=['hx.csv','hfD1.csv','hxStepCheck.bspj']
allowed={'BasicS.exe','README.txt','VERSION.txt','THIRD_PARTY_NOTICES.txt','DEPENDENCIES.txt',
         'CHANGELOG.txt','CITATION.cff','Documentation/Methods.md',
         *('Documentation/'+x for x in guide), *('Documentation/images/'+x for x in images),
         *('Examples/'+x for x in samples)}
def ensure(x,reason):
    if not x:raise SystemExit(reason)
def sha(b):return hashlib.sha256(b).hexdigest()
def write(name,data):
    ensure(name in allowed,'Unexpected file')
    path=out/name
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open('xb') as f:f.write(data if isinstance(data,bytes) else data.encode('utf8'))
def text(path):return (root/path).read_text(encoding='utf-8-sig')
def inspect(name,b):
    ensure(len(b)>0,name)
    pat=rb'(?i)(?:[a-z]:[\\/](?!/)|/home/|/users/|gh[pousr]_[a-z0-9]{24,}|-----BEGIN \w+ PRIVATE KEY|[\w.+-]{1,70}@[\w.-]+\.[a-z]{2,})'
    streams=[b]
    if name.endswith(('.exe','.png')):
        # Arbitrary opcodes can contain a drive prefix. Inspect actual strings.
        streams=[b'\n'.join(re.findall(rb'[ -~]{6,}',b)),
                 b'\n'.join(re.findall(rb'(?:[ -~]\x00){6,}',b)).replace(b'\x00',b'')]
    for raw in streams:
        ensure(not re.search(pat,raw),'Review private path or identifier in '+name)
    if name.endswith('.md'):
        for href in re.findall(r'\]\(([^)]+)\)',b.decode()):
            if href.startswith(('https://','#')):continue
            target=ntpath.normpath(ntpath.join(ntpath.dirname(name),href.partition('#')[0])).replace('\\','/')
            ensure(target in allowed,'Broken link '+href)
if not args.verify:
    ensure(args.exe and args.exe.name=='BasicS.exe','Select BasicS.exe')
    exe=args.exe.read_bytes()
    ensure(exe[:2]==b'MZ','Not a Windows executable')
    inspect('BasicS.exe',exe)
    dump=shutil.which('dumpbin.exe')
    if not dump:
        candidates=[p for var in ('ProgramFiles(x86)','ProgramW6432','ProgramFiles')
                    if os.environ.get(var)
                    for p in (Path(os.environ[var])/'Microsoft Visual Studio').glob(
                       '*/*/VC/Tools/MSVC/*/bin/Hostx64/x64/dumpbin.exe')]
        ensure(candidates,'Use a Visual Studio x64 developer command prompt with dumpbin')
        dump=max(candidates,key=lambda p:p.stat().st_mtime_ns)
    raw=subprocess.check_output([dump,'/dependents',args.exe])
    dlls=sorted(set(re.findall(rb'(?im)^\s*([a-z0-9_.-]+\.dll)\s*$',raw)))
    ensure(len(dlls)>4,'Check PE imports')
    out.mkdir(exist_ok=False,parents=True)
    write('BasicS.exe',exe)
    write('VERSION.txt','Basic_S v2.0 · local candidate h47Closure · 2026-12-18\nSHA-256 '+sha(exe)+'\n')
    write('README.txt','Basic_S v2.0 · 本機審查用，未授權公開散布\n啟動 BasicS.exe，請先以文字編輯器或 Markdown 閱讀器開啟 Documentation/README.md。\n操作範例在 Documentation/TUTORIALS.md，方法索引在 Documentation/Methods.md。請將專案另存到自己的工作目錄。\nWindows x64，需系統及相容的 Microsoft C++ x64 執行階段。請核對 DEPENDENCIES.txt。軟體授權待定。\n')
    write('CITATION.cff',(root/'CITATION.cff').read_bytes())
    write('DEPENDENCIES.txt','Direct EXE imports only. System components and Microsoft runtime not bundled.\n'+'\n'.join(x.decode('ascii') for x in dlls)+'\n')
    write('THIRD_PARTY_NOTICES.txt','Local evaluation only. Distribution review pending. No license granted by this notice.\nWindows components and Visual C++ runtime remain external. No separate SDK, third-party fonts, libraries or clip art included.\nThe examples are synthetic. Screens are internal application captures. No clinical data.\n')
    write('CHANGELOG.txt','2026-12-18 · 本機候選版\n改善統計結果快照記憶體使用、儀表板單頁驗證和心智圖連線繪製。保留原專案格式。附繁中指南及合成案例。\n')
    for name in samples:write('Examples/'+name,(m/name).read_bytes())
    for name in images:write('Documentation/images/'+name,(root/'docs/validation/h47'/name).read_bytes())
    for name in guide:
        md=text('docs/user/'+name).replace('../research/benchmarks/phase_h/maturity/','../Examples/').replace('../validation/h47/','images/')
        write('Documentation/'+name,md)
    sections=text('docs/statistics/README.md').split('## 實作與再驗證')[0].split('<a id="m0"></a>')
    ensure(len(sections)==2,'Manual structure changed')
    lines=['# 方法參考 · Basic_S v2.0 · 2026-12-18','[操作指南](README.md) · [合成案例](TUTORIALS.md)','n 為有效樣本數，df 為自由度，CI 為信賴區間。檢定須核對設計、缺失與估計條件。']
    for line in sections[1].splitlines():
        if line.startswith(('**查核**','<a ')):continue
        if line.startswith('**示例**') and not any(s in line for s in samples):continue
        lines.append(line.replace('../research/benchmarks/phase_h/maturity/','../Examples/'))
    ensure(sum(line.startswith('### ') for line in lines)==47,'Method count')
    write('Documentation/Methods.md','\n'.join(lines))
def verify():
    names=set()
    for file in out.rglob('*'):
        ensure(not file.is_symlink() and not file.lstat().st_file_attributes & 1024,'Unexpected link')
        if file.is_file():names.add(file.relative_to(out).as_posix())
    ensure(names-{'SHA256SUMS.txt'}==allowed,'File list mismatch')
    manifest=[]
    for name in sorted(allowed):
        data=(out/name).read_bytes()
        inspect(name,data)
        manifest.append(sha(data)+'  '+name)
    payload=('\n'.join(manifest)+'\n').encode('utf8')
    sums=out/'SHA256SUMS.txt'
    if args.verify:ensure(sums.read_bytes()==payload,'Checksum mismatch')
    else:
        with sums.open('xb') as f:f.write(payload)
    print('files',len(allowed)+1,'manifest_sha256',sha(payload),'exe',sha((out/'BasicS.exe').read_bytes()))
verify()
