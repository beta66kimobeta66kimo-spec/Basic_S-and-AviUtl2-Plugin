"""Verify two project_audit snapshots, allowing only explicit maintenance edits."""
import argparse, collections, json, subprocess, sys
from pathlib import Path
from project_audit import ROOT, RC, read, write, digest, INPUTS, MANIFEST, FIXHASH
from build_storage import selected

def require(ok,msg):
    if not ok:
        raise ValueError(msg)

def snapshot(directory):
    rows=read(directory/'files.csv')
    index={(r['root_directory'],r['relative_path']):r for r in rows}
    require(len(index)==len(rows),'Ambiguous path')
    return index

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before',type=Path)
    parser.add_argument('after',type=Path)
    parser.add_argument('report',type=Path)
    parser.add_argument('--d47-journal',type=Path)
    args=parser.parse_args()
    initial=snapshot(args.before)
    final=snapshot(args.after)
    allow={'tools/'+n for n in ['build_storage.py','project_audit.py','fixture_batch.ps1','hygiene_verify.py']}
    allow.update('docs/development/'+n+'.md' for n in
                 ('DEVELOPMENT_SYNC','CURRENT_STATUS','QUOTA_BUDGET','RELEASE_CHECKLIST','ROADMAP','INVENTORY'))
    changes=[]
    saved=collections.defaultdict(int)
    counts=collections.Counter()
    removed=set()
    if args.d47_journal:
        events=[json.loads(line) for line in args.d47_journal.read_text(encoding='utf-8-sig').splitlines()]
        removed={Path(e['path']).relative_to(ROOT).as_posix() for e in events
                 if e['status']=='REMOVED' and e['action']=='Cleanup' and e['sha256']==FIXHASH}
        require(removed=={f'build_pr120/batch-d0{i}.csv' for i in range(1,5)},'Incomplete D47')
        require(final['project','build_pr120/batch-h8-100000-r1.csv']['sha256']==FIXHASH,'Missing control')
    for key in sorted(initial.keys()|final.keys()):
        area,p=key
        a,b=initial.get(key),final.get(key)
        if area=='project' and p in removed:
            require(a and a['sha256']==FIXHASH and a['git_status']=='untracked' and not b,p)
            changes.append([area,p,'D47',FIXHASH,'-',a['allocated_size']])
            continue
        require(b is not None,'Missing '+p)
        if not a or a['sha256']!=b['sha256']:
            require(area=='project' and p in allow,'Unexpected change '+p)
            changes.append([area,p,'maintenance',a['sha256'] if a else '-',b['sha256'],0])
        elif a['compressed']!=b['compressed'] or a['allocated_size']!=b['allocated_size']:
            require(selected(area,p) and a['compressed']!=b['compressed'],'Unexpected allocation '+p)
            diff=int(a['allocated_size'])-int(b['allocated_size'])
            counts[area]+=1
            saved[area]+=diff
            changes.append([area,p,'NTFS',a['sha256'],b['sha256'],diff])
    require(len(read(INPUTS))==732 and len(read(MANIFEST))==3551,'Review updated manifest')
    require(digest(ROOT/RC/'SHA256SUMS.txt')=='0f2578dbc01916a060d1f4b006fa92958a206ce8cf89c9c1a869ac627f192508','RC47b manifest')
    for cmd in [['local_package.py',RC,'--verify'],['check_docs.py']]:
        subprocess.run([sys.executable,'-B','tools/'+cmd[0],*cmd[1:]],cwd=ROOT,check=True)
    write(args.report,'area path operation before_sha256 after_sha256 saved_bytes',changes)
    print(json.dumps(dict(compressed=counts,allocation_saved=saved,total=sum(saved.values()),changes=len(changes))))
if __name__=='__main__':
    main()
