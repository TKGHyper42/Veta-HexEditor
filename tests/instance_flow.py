"""Run on a fresh instance-test-* fixture. --uac explicitly enables the Windows prompt."""
import ctypes as c
from ctypes import wintypes as w
import pathlib, subprocess, sys, time
exe=pathlib.Path(sys.argv[1]).resolve()
assert exe.name=="fixture-ui.exe" and exe.parent.name.startswith("instance-test-")
assert exe.parent.parent==pathlib.Path(__file__).resolve().parents[1]/"build"
u=c.WinDLL("user32",use_last_error=True)
u.GetPropW.argtypes=[w.HWND,w.LPCWSTR];u.GetPropW.restype=w.HANDLE
u.SendMessageW.argtypes=[w.HWND,w.UINT,w.WPARAM,w.LPARAM]
u.PostMessageW.argtypes=u.SendMessageW.argtypes
cb=c.WINFUNCTYPE(w.BOOL,w.HWND,w.LPARAM)
def windows():
    result=[]
    @cb
    def collect(h,_):
        if u.GetPropW(h,"Veta.Fixture.Primary"):result.append(h)
        return True
    u.EnumWindows(collect,0)
    return result
def wait(f,seconds=12):
    end=time.monotonic()+seconds
    while time.monotonic()<end:
        v=f()
        if v:return v
        time.sleep(.05)
    raise AssertionError(str(f))
def count(h):
    u.SendMessageW(h,0x8000+213,0,0)
    return u.GetPropW(h,"Veta.Test.Tabs")
assert not windows()
files=[]
for n,name in enumerate(["ui-save.bin","ui-compare.bin","ui-dump.bin"],1):
    path=exe.parent/name
    with path.open("xb") as f:f.write(bytes(n))
    files.append(path)
p=subprocess.Popen([str(exe),str(files[0])],cwd=exe.parent)
h=wait(windows)[0]
try:
    children=[subprocess.Popen([str(exe),str(f)],cwd=exe.parent) for f in files[1:]]
    assert all(child.wait(10)==0 for child in children)
    wait(lambda:count(h)==3)
    assert windows()==[h]
    assert subprocess.run([str(exe)],timeout=10).returncode==0 and count(h)==3
    print("PASS concurrent launches: one primary window, three tabs; reopening without a file retained three",flush=True)
    u.SendMessageW(h,0x8000+214,0,0)
    wait(lambda:count(h)==5)
    assert windows()==[h]
    print("PASS native HDROP with two files opened two tabs in the same window",flush=True)
    if "--uac" in sys.argv:
        def click(x,y):
            dpi=u.GetDpiForWindow(h) or 96
            pos=(round(y*dpi/96)<<16)|round(x*dpi/96)
            u.PostMessageW(h,0x201,1,pos);u.PostMessageW(h,0x202,0,pos)
        left=sum(len(k)*8+22 for k in ["Archivo","Edición","Buscar","Ver","Análisis"])
        click(left+5,12);time.sleep(.15);click(left+5,28+5*26+10)
        assert p.wait(100)==0
        report=exe.parent/"elevated-result.txt"
        wait(lambda:report.exists() and report.stat().st_size>0,25)
        data=list(map(int,report.read_text().split()))
        assert data[:2]==[1,5] and sorted(data[2:])==[1,1,2,2,3],data
        wait(lambda:not windows())
        print("PASS UAC: elevated token, all tabs preserved, test window closed")
finally:
    if p.poll() is None:u.PostMessageW(h,0x10,0,0)
