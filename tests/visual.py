"""Regression test the application window only. All screenshots are new project files."""
import ctypes as C
from ctypes import wintypes as W
import json, os, pathlib, subprocess, sys, time
from PIL import ImageGrab, ImageDraw, Image
exe=pathlib.Path(sys.argv[1]).resolve()
out=exe.parent/("visual-"+str(time.time_ns()))
out.mkdir()
p=subprocess.Popen([str(exe)],cwd=str(exe.parent))
u=C.WinDLL("user32",use_last_error=True)
u.SetProcessDPIAware()
u.PostMessageW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM]
u.IsWindowVisible.argtypes=[W.HWND]
u.GetClassNameW.argtypes=[W.HWND,W.LPWSTR,C.c_int]
u.GetWindowThreadProcessId.argtypes=[W.HWND,C.POINTER(W.DWORD)]
u.GetWindowTextW.argtypes=[W.HWND,W.LPWSTR,C.c_int]
callback=C.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)
def windows():
    found={}
    @callback
    def each(hwnd,_):
        pid=W.DWORD()
        u.GetWindowThreadProcessId(hwnd,C.byref(pid))
        if pid.value==p.pid and u.IsWindowVisible(hwnd):
            s=C.create_unicode_buffer(160);u.GetClassNameW(hwnd,s,len(s));found[s.value]=hwnd
        return True
    u.EnumWindows(each,0)
    return found
def wait(cls):
    for i in range(150):
        if p.poll() is not None:raise RuntimeError("Application exited")
        w=windows().get(cls)
        if w:return w
        time.sleep(.03)
    raise RuntimeError("Missing "+cls)
def post(w,m,a=0,b=0):
    assert u.PostMessageW(w,m,a,b)
def click(w,x,y):
    post(w,0x201,1,(y<<16)|x);post(w,0x202,0,(y<<16)|x)
def shot(w,name):
    time.sleep(.16);im=ImageGrab.grab(window=w).convert("RGB"); im.save(out/(name+".png"))
    histogram=im.getcolors(im.width*im.height)
    assert len(histogram)>12,(name,"blank window")
    colors=dict((color,count) for count,color in histogram)
    white=colors.get((255,255,255),0)/float(im.width*im.height)
    if white>.04:raise AssertionError((name,"unexpected white surface",white))
    return im
started=time.perf_counter();win=wait("Veta.HexEditor");launch=time.perf_counter()-started
for c in "89504E470D0A1A0A0001020304050607":post(win,0x102,ord(c))
post(win,0x100,36)
post(win,0x100,38)
time.sleep(1.3)
shots=[]
shots.append(shot(win,"editor"))
head=["Archivo","Edición","Buscar","Ver","Análisis","Herramientas","Ayuda"]
positions=[];x=0
for i,h in enumerate(head):
    positions.append(x+5);click(win,x+5,12);shots.append(shot(win,"menu-"+str(i)))
    post(win,0x100,27);x+=len(h)*8+22
def command(menu,row):
    click(win,positions[menu],12);time.sleep(.07);click(win,positions[menu]+4,28+row*26+10)
for menu,row,label in [(0,1,"abrir"),(0,3,"guardar"),(0,5,"importar"),(0,6,"exportar"),(1,6,"seleccion"),(1,9,"entero"),(2,0,"buscar-hex"),(2,1,"buscar-texto"),(2,2,"buscar-numero"),(2,6,"ir-a"),(3,3,"filas"),(3,4,"grupo"),(3,5,"tema"),(3,6,"colores"),(3,7,"historial"),(3,8,"preferencias"),(4,0,"comparar"),(4,1,"regiones"),(4,2,"estadisticas"),(4,3,"hash"),(4,4,"cadenas"),(5,0,"dividir"),(5,1,"combinar"),(5,3,"disco"),(5,4,"proceso"),(2,9,"reemplazar-todas"),(6,0,"acerca")]:
    command(menu,row);dialog=wait("Veta.Themes" if label in ("tema","colores") else "Veta.Dialog");shots.append(shot(dialog,"dialogo-"+label))
    post(dialog,0x111,2)
    for _ in range(150):
        if dialog not in windows().values(): break
        time.sleep(.025)
    assert dialog not in windows().values(), label
post(win,0x7b,win,-1);shots.append(shot(win,"contextual"));post(win,0x100,27)
command(3,1);shots.append(shot(win,"inspector-izquierda"));command(3,1)
command(3,9);floating=wait("Veta.Inspector");shots.append(shot(floating,"inspector-flotante"));post(floating,0x10)
sheet=Image.new("RGB",(840,((len(shots)+3)//4)*132),(38,38,38))
for i,im in enumerate(shots):
    im.thumbnail((205,122));sheet.paste(im,((i%4)*210,(i//4)*132))
sheet.save(out/"contacto.png")
post(win,0x10);dlg=wait("Veta.Dialog");post(dlg,0x111,1);p.wait(10)
print(json.dumps({"launch_to_window_ms":round(launch*1000,1),"screens":len(shots),"folder":str(out)},ensure_ascii=True))
