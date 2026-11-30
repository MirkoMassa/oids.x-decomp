import sys,struct,hashlib
src,dst=sys.argv[1],sys.argv[2]
b=bytearray(open(src,'rb').read()); BASE=0x1000
def rd(a): return struct.unpack_from('>I',b,a-BASE)[0]
def rc4(key,data):
    S=list(range(256)); j=0
    for i in range(256):
        j=(j+S[i]+key[i%len(key)])&255; S[i],S[j]=S[j],S[i]
    i=j=0; out=bytearray(data)
    for k in range(len(out)):
        i=(i+1)&255; j=(j+S[i])&255; S[i],S[j]=S[j],S[i]; out[k]^=S[(S[i]+S[j])&255]
    return out
def score(a,e):
    w=[rd(x) for x in range(a,e,4)]
    return sum(x==0x7c0802a6 for x in w), sum(x==0x4e800020 for x in w), len(w)
def md5(a,e): return hashlib.md5(bytes(b[a-BASE:e-BASE])).digest()
# main block
m=[a for a in range(0x3b10,0x421b0,4) if rd(a)==0x38004696][:4]
m1,m2,m3,m4=m[0],m[1],m[2]+4,m[3]
key=md5(m2,m3); print('main',[hex(x) for x in (m1,m2,m3,m4)],key.hex(),'before',score(m3,m4))
b[m3-BASE:m4-BASE]=rc4(key,b[m3-BASE:m4-BASE]); print('after',score(m3,m4))
def region(id_):
    s=e=s2=e2=0
    for a in range(0x5018,0x41db0,4):
        w=rd(a)
        if w==(0x38000000|id_):
            if not s: s=a+4
            else: e=a
        if w==(0x38000000|(id_-1)):
            if not s2: s2=a+4
            else: e2=a
    return s,e,s2,e2
done=set()
for rnd in range(4):
  ids=sorted({rd(a)&0xffff for a in range(0x5018,0x41db0,4) if rd(a)>>16==0x3800 and 0x1200<=(rd(a)&0xffff)<0x1300})
  for i in ids:
    if i==0x1210 or i in done: continue
    s,e,s2,e2=region(i)
    if not (s and e): continue
    k=md5(s2,e2) if e2>s2 else hashlib.md5(b'').digest()
    trial=rc4(k,b[s-BASE:e-BASE]); w=[struct.unpack_from('>I',trial,x)[0] for x in range(0,len(trial),4)]
    good=sum(x in (0x7c0802a6,0x4e800020) for x in w)
    print(hex(i),hex(s),hex(e),'key from',hex(s2),hex(e2),'mflr/blr',good,'/',len(w))
    if good>=1:
        b[s-BASE:e-BASE]=trial; done.add(i)
open(dst,'wb').write(b)
