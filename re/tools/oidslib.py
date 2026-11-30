import struct,sys
def load(path):
    b=open(path,'rb').read(); n=struct.unpack_from('>H',b,0)[0]
    sizes=struct.unpack_from('>%dH'%n,b,2); off=[(n+1)*2]
    for s in sizes: off.append(off[-1]+s)
    return b,off
def decode(item):
    w,h=struct.unpack_from('>HH',item,0); stride=(w+15)&~15
    px=[0]*(stride*h); p=4; o=0
    while o<stride*h:
        c=item[p]; p+=1; lo=c&0xf
        if not c&0x80:
            for _ in range((c>>4)+1): px[o]=lo^0xf; o+=1
        else:
            if c&0x40: n=struct.unpack_from('>H',item,p)[0]; p+=2
            else: n=item[p]; p+=1
            n+=1; m=c&0x30
            if m==0x00:
                for _ in range(n): px[o]=lo^0xf; o+=1
            elif m==0x10:
                if n&1: px[o]=lo^0xf; o+=1; n-=1
                while n:
                    v=item[p]; p+=1; px[o]=(v>>4)^0xf; px[o+1]=(v&0xf)^0xf; o+=2; n-=2
            elif m==0x30:
                for _ in range(n): px[o]=px[o-stride]; o+=1
                px[o]=lo^0xf; o+=1
            else: raise ValueError('mode 0x20')
    return w,h,stride,px
if __name__=='__main__':
    b,off=load(sys.argv[1])
    for k in range(56,88):
        w,h,stride,px=decode(b[off[k]:off[k+1]])
        prof=[]
        for x in range(0,32,2):
            r=0
            while px[r*stride+x]!=0xe: r+=1
            prof.append(r>>1)
        print(k,w,h,prof)
