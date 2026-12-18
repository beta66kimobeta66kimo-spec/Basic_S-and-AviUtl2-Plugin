"""Windows. Dry-run by default. Reversible NTFS compression without renames."""
import argparse, ctypes as ct, hashlib, json, msvcrt, os, re, shutil
from datetime import datetime, timezone
from pathlib import Path
from project_audit import (ROOT, ROOTS, OLD, MANIFEST, allocation, digest,
                           git, kernel, plain, read, wt)

kernel.DeviceIoControl.argtypes=[wt.HANDLE,wt.DWORD,wt.LPVOID,wt.DWORD,
                                wt.LPVOID,wt.DWORD,wt.LPVOID,wt.LPVOID]

def selected(area,p):
    prefix='build/' if area=='project' else OLD
    return p.startswith(prefix) and re.fullmatch(
        r'(?:[\w-]+\.dir/)?(?:Debug|RelWithDebInfo)/[\w.-]+\.(?:pdb|obj|ilk|lib)',p[len(prefix):])

def plan(args):
    if git('ls-files','--','build').strip():
        raise ValueError('Tracked files under build')
    rows=read(args.files)
    archived={r['to']:r['sha256'].lower() for r in read(MANIFEST)}
    ignored=set(git('ls-files','--others','-i','--exclude-standard','-z').split('\0'))
    seen=set()
    for r in rows:
        area,p=r['root_directory'],r['relative_path']
        if area!=args.area or not selected(area,p) or r['compressed']!='0' or int(r['file_size'])<1048576:
            continue
        base=ROOTS[area]
        file=base/p
        plain(file)
        if file.resolve()!=file or not file.is_relative_to(base) or file in seen:
            raise ValueError(file)
        seen.add(file)
        if area=='project' and p not in ignored:
            raise ValueError(p)
        if area=='archive' and archived.get(base.name+'/'+p)!=r['sha256']:
            raise ValueError(p)
        s=file.stat()
        if s.st_nlink!=1 or s.st_file_attributes & (1|512|16384) or s.st_size!=int(r['file_size']):
            raise ValueError(file)
        if bool(s.st_file_attributes & 2048)==(args.mode!='restore'):
            continue
        yield file,r['sha256']

def record(log,path,kind,size):
    print(json.dumps([datetime.now(timezone.utc).isoformat(),str(path),kind,size]),file=log,flush=True)
    os.fsync(log.fileno())

def change(path,expected,restore,log):
    plain(path)
    before=allocation(path)[0]
    if restore and shutil.disk_usage(path.parent).free<path.stat().st_size+2**30:
        raise RuntimeError('Not enough free space')
    h=kernel.CreateFileW(str(path),0xc0000000,0,None,3,0x00200000,None)
    if h==wt.HANDLE(-1).value:
        raise ct.WinError(ct.get_last_error())
    try:
        fd=msvcrt.open_osfhandle(h,os.O_RDWR|os.O_BINARY)
    except Exception:
        kernel.CloseHandle(h)
        raise
    with os.fdopen(fd,'r+b',buffering=0) as f:
        def verify():
            f.seek(0)
            if os.fstat(fd).st_nlink!=1 or hashlib.file_digest(f,'sha256').hexdigest()!=expected:
                raise ValueError(path)
        verify()
        record(log,path,'restore-start' if restore else 'compress-start',before)
        fmt=ct.c_ushort(0 if restore else 1)
        done=wt.DWORD()
        if not kernel.DeviceIoControl(h,0x9c040,ct.byref(fmt),2,None,0,ct.byref(done),None):
            raise ct.WinError(ct.get_last_error())
        verify()
    after=allocation(path)[0]
    if bool(path.stat().st_file_attributes & 2048)==restore:
        raise ValueError(f'Unexpected NTFS flag {path}')
    record(log,path,'verified',after)
    return before-after

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('files',type=Path)
    parser.add_argument('area',choices=ROOTS)
    parser.add_argument('--mode',choices=['preview','compress','restore'],default='preview')
    parser.add_argument('--apply-hash')
    parser.add_argument('--log',type=Path)
    parser.add_argument('--limit',type=int)
    args=parser.parse_args()
    items=list(plan(args))
    if args.limit is not None:
        items=items[:args.limit]
    token=digest(args.files)
    print(len(items),sum(p.stat().st_size for p,_ in items),token,flush=True)
    if args.mode=='preview' or not args.apply_hash:
        for file,_ in items:
            print(file)
    else:
        if args.apply_hash!=token or not args.log:
            raise ValueError('Require baseline digest and new event log')
        with args.log.open('x',encoding='utf8') as log:
            print('saved',sum(change(p,h,args.mode=='restore',log) for p,h in items))
