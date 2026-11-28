"""Generate original V glyph as a Windows BGRA DIB icon."""
from pathlib import Path
import struct
base=Path(__file__).resolve().parent
sizes=(16,32,48,64)
images=[]
for n in sizes:
    pix=bytearray()
    for y in reversed(range(n)):
        for x in range(n):
            u=(x+.5)/n; v=(y+.5)/n
            rgb=(22,17,20)
            if .08<u<.92 and .08<v<.92: rgb=(98,10,37)
            if .23<v<.78 and abs(abs(u-.5)-(.78-v)*.44)<.055: rgb=(233,199,109)
            pix.extend((*rgb[::-1],255))
    mask=bytes(((n+31)//32)*4*n)
    images.append(struct.pack("<IIIHHIIIIII",40,n,2*n,1,32,0,len(pix),0,0,0,0)+pix+mask)
offset=6+len(sizes)*16
with (base/"veta.ico").open("xb") as f:
    f.write(struct.pack("<HHH",0,1,len(sizes)))
    for n,data in zip(sizes,images):
        f.write(struct.pack("<BBBBHHII",n,n,0,0,1,32,len(data),offset))
        offset+=len(data)
    for data in images:f.write(data)
