"""Launch only the local synthetic probe in an isolated, noninteractive window station."""
import ctypes as c,uuid,os,sys,subprocess
from pathlib import Path
from ctypes import wintypes as w
u=c.WinDLL('user32',use_last_error=True)
k=c.WinDLL('kernel32',use_last_error=True)
H=w.HANDLE
def api(lib,f,r,*a):
    fn=getattr(lib,f);fn.argtypes=a;fn.restype=r
    def checked(*args):
        v=fn(*args)
        if not v:raise c.WinError(c.get_last_error())
        return v
    return checked
name='BasicSProbe'+uuid.uuid4().hex
old=api(u,'GetProcessWindowStation',H)()
station=api(u,'CreateWindowStationW',H,w.LPCWSTR,w.DWORD,w.DWORD,H)(name,0,0x02000000,None)
switch=api(u,'SetProcessWindowStation',w.BOOL,H)
switch(station)
try:
    desk=api(u,'CreateDesktopW',H,w.LPCWSTR,H,H,w.DWORD,w.DWORD,H)('Private',None,None,0,0x02000000,None)
finally:switch(old)
class Start(c.Structure):
    _fields_=[('cb',w.DWORD),('reserved',H),('desktop',w.LPWSTR),('title',H)]+[(f'd{i}',w.DWORD) for i in range(8)]+[('show',w.WORD),('unused',w.WORD),('buffer',H),('stdin',H),('stdout',H),('stderr',H)]
class Proc(c.Structure):
    _fields_=[('process',H),('thread',H),('pid',w.DWORD),('tid',w.DWORD)]
si=Start();si.cb=c.sizeof(si);si.desktop=name+'\\Private';si.d7=1
pi=Proc()
tag=sys.argv[1]
assert tag.isalnum()
d=Path(__file__).resolve().parent
log=d/(tag+'.txt')
if log.exists():raise Exception("Choose new tag")
os.environ['BASIC_STATION']=name
os.environ['BASIC_RUN']=tag
script="& ([scriptblock]::Create([IO.File]::ReadAllText((Resolve-Path docs/research/benchmarks/phase_h/h7Survival/Clipboard.ps1))))"
exe=os.environ['SystemRoot']+r'\System32\WindowsPowerShell\v1.0\powershell.exe'
cmd=c.create_unicode_buffer(subprocess.list2cmdline([exe,'-STA','-NoProfile','-NonInteractive','-Command',script]))
api(k,'CreateProcessW',w.BOOL,w.LPCWSTR,w.LPWSTR,H,H,w.BOOL,w.DWORD,H,H,c.POINTER(Start),c.POINTER(Proc))(exe,cmd,None,None,False,0x08000000,None,None,c.byref(si),c.byref(pi))
k.WaitForSingleObject.argtypes=[H,w.DWORD]
if k.WaitForSingleObject(pi.process,180000)!=0:raise TimeoutError("Private UI still running")
if not log.exists():raise Exception('Private station not available')
print(log.read_text(encoding='utf-8-sig')[-500:])
if 'ISOLATED' not in log.read_text(encoding='utf-8-sig'):sys.exit(1)
