"""Generate original V glyph as a Windows BGRA DIB icon."""
from pathlib import Path
import struct
base=Path(__file__).resolve().parent
sizes=(16,20,24,32,40,48,64,128,256)
images=[]
for n in sizes:
    pix=bytearray()
    for y in reversed(range(n)):
        for x in range(n):
            u=(x+.5)/n; v=(y+.5)/n
            alpha=255 if (max(abs(u-.5)-.34,0)**2+max(abs(v-.5)-.34,0)**2)<.15**2 else 0
            rgb=(88+int(32*(1-v)),12,43)
            if .67<u<.83 and .62<v<.69: rgb=(238,201,122)
            if .23<v<.78 and abs(abs(u-.5)-(.78-v)*.44)<.055: rgb=(233,199,109)
            pix.extend((*rgb[::-1],alpha))
    mask=bytes(((n+31)//32)*4*n)
    images.append(struct.pack("<IIIHHIIIIII",40,n,2*n,1,32,0,len(pix),0,0,0,0)+pix+mask)
offset=6+len(sizes)*16
with (base/"veta-window.ico").open("wb") as f:
    f.write(struct.pack("<HHH",0,1,len(sizes)))
    for n,data in zip(sizes,images):
        f.write(struct.pack("<BBBBHHII",n%256,n%256,0,0,1,32,len(data),offset))
        offset+=len(data)
    for data in images:f.write(data)
