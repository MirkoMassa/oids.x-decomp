# bmpcrop.py in.bmp out.bmp x y w h [scale]  (24-bit BMP, crop + nearest upscale)
import sys,struct
f,o,x,y,w,h=sys.argv[1],sys.argv[2],*map(int,sys.argv[3:7]); sc=int(sys.argv[7]) if len(sys.argv)>7 else 1
b=open(f,'rb').read(); off=struct.unpack_from('<I',b,10)[0]; W,H=struct.unpack_from('<ii',b,18); bpp=struct.unpack_from('<H',b,28)[0]//8
stride=(W*bpp+3)&~3; td=H>0; H=abs(H)
def px(cx,cy):
    r=(H-1-cy) if td else cy; i=off+r*stride+cx*bpp; return b[i:i+3]
ow,oh=w*sc,h*sc; ostride=(ow*3+3)&~3; data=bytearray()
for oy in range(oh-1,-1,-1):
    row=bytearray()
    for ox in range(ow): row+=px(min(W-1,x+ox//sc),min(H-1,y+oy//sc))
    row+=b'\0'*(ostride-len(row)); data+=row
hdr=struct.pack('<2sIHHI',b'BM',54+len(data),0,0,54)+struct.pack('<IiiHHIIiiII',40,ow,oh,1,24,0,len(data),2835,2835,0,0)
open(o,'wb').write(hdr+data)
