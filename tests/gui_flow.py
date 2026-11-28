"""End-to-end checks using only windows owned by our local test executable."""
import ctypes as C
from ctypes import wintypes as W
import json, os, pathlib, shutil, statistics, subprocess, sys, time
from PIL import ImageGrab

exe = pathlib.Path(sys.argv[1]).resolve()
folder = exe.parent
assert exe.name == "fixture-ui.exe" and folder.parent == pathlib.Path(__file__).resolve().parents[1]/"build"
run=folder.parent/("gui-"+str(time.time_ns()))
run.mkdir()
shutil.copyfile(exe,run/exe.name)
os.link(folder/"sparse-test.img",run/"sparse-test.img")
folder,exe=run,run/exe.name
source, peer, dump = (folder / n for n in ("ui-save.bin","ui-compare.bin","ui-dump.bin"))
original = b"\x11\x11\x21\x11\x44"
with source.open("xb") as f: f.write(original)
with peer.open("xb") as f: f.write(b"\x42\x99\x43\x77\x44\xef")
p = subprocess.Popen([str(exe),str(source)],cwd=folder)
u = C.WinDLL("user32",use_last_error=True)
u.SetProcessDPIAware()
u.SendMessageW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM]
u.PostMessageW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM]
u.GetDlgItem.argtypes=[W.HWND,C.c_int];u.GetDlgItem.restype=W.HWND
u.SetWindowTextW.argtypes=[W.HWND,W.LPCWSTR]
cb=C.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)
def owned(cls):
    matches=[]
    @cb
    def each(h,_):
        pid=W.DWORD();u.GetWindowThreadProcessId(h,C.byref(pid))
        if pid.value==p.pid and u.IsWindowVisible(h):
            name=C.create_unicode_buffer(80);u.GetClassNameW(h,name,80)
            if name.value==cls:matches.append(h)
        return True
    u.EnumWindows(each,0)
    return matches
def until(func):
    until_time=time.monotonic()+8
    while time.monotonic()<until_time:
        try: result=func()
        except (PermissionError,FileNotFoundError): result=False
        if result:return result
        assert p.poll() is None
        time.sleep(.025)
    raise RuntimeError("Timed out: "+str(func))
w=until(lambda:owned("Veta.HexEditor"))[0]
def click(x,y):
    u.PostMessageW(w,0x201,1,(y<<16)|x);u.PostMessageW(w,0x202,0,(y<<16)|x)
def menu(index,row):
    time.sleep(.35)  # allow the previously completed worker to notify the UI
    left=sum(len(k)*8+22 for k in ["Archivo","Edición","Buscar","Ver","Análisis","Herramientas","Ayuda"][:index])
    click(left+5,12);time.sleep(.08);click(min(left+5,945),28+row*26+10)
def modal(value=None):
    h=until(lambda:owned("Veta.Dialog"))[0]
    title=C.create_unicode_buffer(128);u.GetWindowTextW(h,title,128);print("dialog",title.value, file=sys.stderr,flush=True)
    if value is not None:
        field=u.GetDlgItem(h,200);buf=C.create_unicode_buffer(str(value));assert field and u.SendMessageW(field,0x000c,0,C.addressof(buf))
        assert u.SendMessageW(field,0x000e,0,0)==len(str(value))
    u.PostMessageW(h,0x111,1,0)
    until(lambda:h not in owned("Veta.Dialog"))
def save():
    before=set(folder.glob("ui-save.bin*.bak"))
    menu(0,3);modal()
    # Wait for the backup name to appear, without opening the destination while
    # ReplaceFileW needs delete sharing. Python's ordinary open lacks that flag.
    until(lambda:set(folder.glob("ui-save.bin*.bak"))-before)
    time.sleep(.15)
time.sleep(.6)
menu(5,2)  # enable backups for the synthetic originals
u.PostMessageW(w,0x102,ord('4'),0);u.PostMessageW(w,0x102,ord('2'),0)
save()
until(lambda:source.read_bytes()==b"\x42"+original[1:])
assert any(f.read_bytes()==original for f in folder.glob("ui-save.bin*.bak"))
menu(2,9);modal("11");modal("43");modal()
time.sleep(.3);save();until(lambda:source.read_bytes()==b"\x42\x43\x21\x43\x44")
def clipboard_roundtrip():
    # This optional test replaces the interactive clipboard; it requires --clipboard.
    kernel=C.WinDLL("kernel32",use_last_error=True)
    u.GetClipboardData.argtypes=[W.UINT];u.GetClipboardData.restype=w_handle=W.HANDLE
    u.SetClipboardData.argtypes=[W.UINT,w_handle];u.SetClipboardData.restype=w_handle
    kernel.GlobalLock.argtypes=[w_handle];kernel.GlobalLock.restype=C.c_void_p
    kernel.GlobalUnlock.argtypes=[w_handle]
    kernel.GlobalAlloc.argtypes=[W.UINT,C.c_size_t];kernel.GlobalAlloc.restype=w_handle
    u.OpenClipboard.argtypes=[W.HWND]
    # Use a window owned by this Python process for emptying/publishing formats.
    u.CreateWindowExW.restype=W.HWND
    owner=u.CreateWindowExW(0,"STATIC","Veta interchange fixture",0x80000000,0,0,5,5,0,0,0,0)
    assert owner
    def text_from_clipboard():
        if u.GetClipboardOwner()!=w or not u.OpenClipboard(owner):return None
        try:
            data=u.GetClipboardData(13)
            if not data:return None
            ptr=kernel.GlobalLock(data);assert ptr
            try:return C.wstring_at(ptr)
            finally:kernel.GlobalUnlock(data)
        finally:u.CloseClipboard()
    menu(1,6);modal("0 2")
    menu(1,2)  # cut selected bytes
    until(lambda:text_from_clipboard()=="42 43")
    menu(1,0)  # undo restores the file
    assert u.OpenClipboard(owner)
    try:
        assert u.EmptyClipboard()
        byte_text="BE 00".encode("utf-16-le")+bytes(2)
        block=kernel.GlobalAlloc(2,len(byte_text));ptr=kernel.GlobalLock(block)
        C.memmove(ptr,byte_text,len(byte_text));kernel.GlobalUnlock(block);assert u.SetClipboardData(13,block)
    finally:u.CloseClipboard()
    menu(1,6);modal("0 2");menu(1,5)  # paste hex from external CF_UNICODETEXT
    menu(1,6);modal("0 2");menu(1,3)
    until(lambda:text_from_clipboard()=="BE 00")
    menu(1,0)  # restore original document state
    u.DestroyWindow(owner)
if "--clipboard" in sys.argv[2:]:clipboard_roundtrip()
prefix=folder/"parts"
menu(5,0);modal("2");modal(prefix)
parts=[folder/f"parts.{i}" for i in (1,2,3)]
until(lambda:all(f.exists() for f in parts))
until(lambda:[f.read_bytes() for f in parts]==[bytes([0x42,0x43]),bytes([0x21,0x43]),bytes([0x44])])
menu(5,1);modal("|".join(map(str,parts)));modal(folder/"merged.bin")
until(lambda:(folder/"merged.bin").read_bytes()==source.read_bytes())
menu(4,0);modal(peer);time.sleep(.4)
u.PostMessageW(w,0x100,0x76,0);time.sleep(.25)
ImageGrab.grab(window=w).save(folder/"comparison-ui.png")
menu(4,8)
sample=C.create_string_buffer(b"Veta\x00prueba");size=11
menu(5,4);modal(f"{os.getpid()} {C.addressof(sample):x} {size:x}");modal();time.sleep(.35)
menu(0,4);modal(dump);until(lambda:dump.exists() and dump.read_bytes()==sample.raw[:size])
menu(0,1);modal(folder/"sparse-test.img");time.sleep(.5)
# Force real invalidated WM_PAINTs on the UI thread and wait for composition.
# This includes SendMessage round trips and DWM synchronisation.
lat=[]
for i in range(150):
    start=time.perf_counter()
    u.SendMessageW(w,0x20a,((-120)&0xffff)<<16,0)
    u.SendMessageW(w,0x0f,0,0)
    assert C.windll.dwmapi.DwmFlush()==0
    if i>=10:lat.append((time.perf_counter()-start)*1000)
# A second pass waits for actual paint completion but has no compositor barrier
# per frame. Do not interpret this rate as unique frames shown on the monitor.
direct=[]
for _ in range(140):
    started=time.perf_counter()
    u.SendMessageW(w,0x20a,((-120)&0xffff)<<16,0)
    u.SendMessageW(w,0x0f,0,0)
    direct.append((time.perf_counter()-started)*1000)
C.windll.dwmapi.DwmFlush()
for dpi in (120,144,96):
    u.SendMessageW(w,0x8000+212,dpi,0)
    time.sleep(.2)
    im=ImageGrab.grab(window=w).convert("RGB")
    assert len(im.getcolors(im.width*im.height))>16
    im.save(folder/f"dpi-{dpi}.png")
menu(3,5)
theme=until(lambda:owned("Veta.Themes"))[0]
lst=u.GetDlgItem(theme,101)
u.SendMessageW(lst,0x186,4,0)
u.SendMessageW(theme,0x111,(1<<16)|101,lst)
def theme_text(control,value):
    buf=C.create_unicode_buffer(value)
    assert u.SendMessageW(u.GetDlgItem(theme,control),0x000c,0,C.addressof(buf))
theme_text(200,"102030");theme_text(102,"Oceano de prueba")
u.SendMessageW(theme,0x111,105,0)
assert (folder/"themes"/"Veta-Oceano de prueba.vtheme").is_file()
time.sleep(.5)
ImageGrab.grab(window=theme).save(folder/"temas.png")
u.PostMessageW(theme,0x111,1,0)
until(lambda:not owned("Veta.Themes"))
def themed_bg():
    im=ImageGrab.grab(window=w).convert("RGB")
    return any(color==(16,32,48) and count>im.width*im.height//4 for count,color in im.getcolors(im.width*im.height))
until(themed_bg)
u.PostMessageW(w,0x10,0,0);p.wait(10)
p=subprocess.Popen([str(exe)],cwd=folder)
w=until(lambda:owned("Veta.HexEditor"))[0]
until(themed_bg)
ImageGrab.grab(window=w).save(folder/"tema-aplicado.png")
u.PostMessageW(w,0x10,0,0);p.wait(10)

print(json.dumps(dict(folder=str(folder),clipboard=("--clipboard" in sys.argv[2:]),named_theme_restart=True,split_join=True,gui_save=True, backup=True, replace_all=True, process_dump=True,
    sparse_scroll_frames=len(lat),paint_mean_ms=round(statistics.mean(direct),2),paint_p95_ms=round(sorted(direct)[133],2),
    mean_ms=round(statistics.mean(lat),2),
    p95_ms=round(sorted(lat)[int(len(lat)*.95)],2),frames_per_second=round(1000/statistics.mean(lat),1))))
